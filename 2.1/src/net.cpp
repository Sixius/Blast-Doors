// net.cpp - network play (original module 0x430a20-0x4356df). See net.h.
//
// Two DirectPlay 3 objects. g_lpDP is the game session ("lobby" in the original's names): the
// host creates it (NetCreateSession), the others join it, and every game message goes through
// it. The second one talks to the Blast Net server, which keeps a list of games: it is opened
// by the Blast Net button of the network page (NetOpenServer). A thread per object waits for
// DirectPlay's event and posts each received message to the main window, which hands it back
// to this module (WM_NET_*).
//
// The protocol has no versioning beyond the Version message to the server. Receivers check
// the size against the fixed part and trust the rest (QUIRK: a count in a message is not
// checked against its size; WIN11: the crater log and object table are bounded).

#include <string.h>
#include <stdio.h>
#include <time.h>
#include "blast.h"
#include <objbase.h>
#include "widget.h"
#include "dplay.h"
#include "sound.h"

int        g_tScreenChange;         // 0x4a001c  time() when the entry or battle screen was last left (SetScreenMode)
Container* g_pScreen;               // 0x4a0fa8  root container of the current screen (set by each screen)

// game messages (the first int of each)
enum {
    NET_HOSTSTATE, NET_CLIENTSCREEN, NET_EJECT, NET_HOSTUPDATE, NET_GLOBALTEXT, NET_5,
    NET_SETTINGS, NET_CHAT, NET_QUEUE, NET_FIRE, NET_TURNDONE, NET_QUIP, NET_LOADOUT,
    NET_STATUS, NET_NAME, NET_SUPPLY, NET_KILL, NET_DAMAGE, NET_MAP, NET_OBJECTS
};
// Blast Net server messages: to the server, and from it
enum {
    SRV_VERSION = 0x2000, SRV_CHAT = 0x2008, SRV_RANKING = 0x2009, SRV_PICK = 0x2010,
    SRV_LIST = 0x2011, SRV_HOST = 0x2012, SRV_ISHOST = 0x2020, SRV_MAXPLAYERS = 0x2021,
    SRV_SCORES = 0x2023, SRV_PLAYERID = 0x2024,
    SRV_TEXT = 0x1000, SRV_CLOSE = 0x1001, SRV_CHATLINE = 0x1008, SRV_RANKLIST = 0x1009,
    SRV_LISTBEGIN = 0x1010, SRV_LISTITEM = 0x1011, SRV_JOIN = 0x1020
};
// 2.03: SRV_CHAT..SRV_SCORES and SRV_CLOSE..SRV_RANKLIST are new (Blast Net chat region,
// rankings, the scores of each finished round). 2.04: SRV_PLAYERID is new.

// Entry-screen widgets this module marks for redrawing (entry.cpp)
#define CHAT_LOG         g_pEntryText[3]    // 0x49fcbc  the session's chat log (Text)
#define CHAT_EDIT        g_pEntryField[6]   // 0x49fce8  the line being typed, g_szChatIn (TextField)
#define SERVER_CHAT_LOG  g_pEntryText[4]    // 0x49fcc0  the Blast Net chat region's log (Text)
#define SERVER_CHAT_EDIT g_pEntryField[7]   // 0x49fcec  its input line, also g_szChatIn (TextField)

static const GUID CLSID_DirectPlay_ = { 0xd1eb6d20, 0x8923, 0x11d0, { 0x9d, 0x97, 0x00, 0xa0, 0xc9, 0x0a, 0x43, 0xcb } };   // 0x44d788
static const GUID IID_IDirectPlay3A_ = { 0x133efe41, 0x32dc, 0x11d0, { 0x9c, 0xfb, 0x00, 0xa0, 0xc9, 0x0a, 0x43, 0xcb } };  // 0x44d758
static const GUID IID_IDirectPlayLobby2A_ = { 0x1bb4af80, 0xa303, 0x11d0, { 0x9c, 0x4f, 0x00, 0xa0, 0xc9, 0x05, 0x42, 0x5e } }; // 0x44d818
static const GUID DPAID_ServiceProvider_ = { 0x07d916c0, 0xe0af, 0x11cf, { 0x9c, 0x4e, 0x00, 0xa0, 0xc9, 0x05, 0x42, 0x5e } }; // 0x44d8a8
static const GUID DPAID_INet_ = { 0xc4a54da0, 0xe0af, 0x11cf, { 0x9c, 0x4e, 0x00, 0xa0, 0xc9, 0x05, 0x42, 0x5e } };            // 0x44d908
static const GUID DPAID_Phone_ = { 0x78ec89a0, 0xe0af, 0x11cf, { 0x9c, 0x4e, 0x00, 0xa0, 0xc9, 0x05, 0x42, 0x5e } };           // 0x44d8c8
static const GUID DPSPGUID_TCPIP_ = { 0x36e95ee0, 0x8577, 0x11cf, { 0x96, 0x0c, 0x00, 0x80, 0xc7, 0x53, 0x4e, 0x82 } };        // 0x44d7a8
static const GUID DPSPGUID_MODEM_ = { 0x44eaa760, 0xcb68, 0x11cf, { 0x9c, 0x4e, 0x00, 0xa0, 0xc9, 0x05, 0x42, 0x5e } };        // 0x44d7c8
static const GUID s_guidBlastNet = { 0x5d1258e0, 0x2826, 0x11d2, { 0x9e, 0xc0, 0x00, 0x80, 0x5f, 0xbd, 0x9b, 0xe5 } };         // 0x44d958  the server's application
static const GUID s_guidNull = { 0 };                                                                                           // 0x44d978

static const int s_nVersion = 2004;     // 0x458844  sent to the server (2003 in 2.03, 2001 in 2.01)

GUID    g_guidApp = { 0x2b203b20, 0x350b, 0x11d1, { 0xa4, 0x0f, 0x00, 0x80, 0x29, 0xe7, 0x41, 0xb1 } };    // 0x44d948
bool    g_bHost = true;                 // 0x457cc8
IDirectPlay3A* g_lpDP;                  // 0x4a08cc
DWORD   g_idLocalPlayer;                // 0x4a097c
bool    g_bNetGame;                     // 0x4a0980
bool    g_bLobby;                       // 0x4a0984
void*   g_pConn[4];                     // 0x4a0998  IPX, TCP/IP, modem, serial

static IClassFactory* s_pFactory;       // 0x4a0994  makes the DirectPlay objects
static HANDLE s_hLobbyEvent[2];         // 0x4a0988  [0] a message is waiting, [1] stop
static HANDLE s_hLobbyThread;           // 0x4a0990
static DWORD  s_idLobbyThread;          // 0x4a08d0
static int    s_nMenuY;                 // 0x4a0978  where the network page's next button goes
static GUID   s_guidSession[7];         // 0x4a08d8  the games listed on page 29
static GUID   s_guidLobby;              // 0x4a0948  the "Lobby Session" found by JoinLobbySession
static int    s_bSessionStale[7];       // 0x4a0958  not seen by the running enumeration
static bool   s_bSessionsDone = true;   // 0x457cf8  the enumeration has timed out: start another
static IDirectPlay3A* s_lpServer;       // 0x4a09e4  the Blast Net connection
static HANDLE s_hServerEvent[2];        // 0x4a09e8
static HANDLE s_hServerThread;          // 0x4a09f0
static DWORD  s_idServerThread;         // 0x4a09e0
static DPID   s_idServerLocal;          // 0x4a09c8  our player in the server's session
static DPID   s_idServer;               // 0x4a09cc  the server's player
static GUID   s_guidServer;             // 0x4a09d0  the server's session
static char*  s_szServerText;           // 0x4a0c40  heading of the server's list
static char** s_ppszServerGame;         // 0x4a0c44  the list
static int    s_nServerGames;           // 0x4a0c48
static int    s_nServerRoom;            // 0x4a0c4c
static int*   s_pidServerGame;          // 0x4a0c50  the server's id of each
// 2.03: the list's kind is only kept as "not 0" (2.01 kept the int: 0 no buttons, 1 refresh,
// 2 games to join).
static bool   s_bServerRefresh;         // 0x4a0c54  Refresh button and page 19 (else page 20)
static bool   s_bServerDirty;           // 0x4a0c58  ServerListPoll rebuilds the page
static int    s_nServerPage;            // 0x4a0c60  5 games a page

// The rankings (2.03), shown by entry.cpp's list on page 40 (ServerRankLine 0x422930)
// QUIRK (2.04): the start value 10 is one past the 10 headings (whose table ends in a NULL)
int     g_nRankMode = 10;               // 0x457f7c  which list (headings 0-9; 2.03 started at 9)
int     g_nRanks;                       // 0x4a0c5c  entries
int     g_nRankNumber[20];              // 0x4a0a08  the record's second int (2.04)
int     g_nRankValue[20];               // 0x4a0a60  the record's first int
char    g_szRankName[20][20];           // 0x4a0ab0

// The round score of each slot (results.cpp's ScoreRound fills it; NetReportResults sends it).
extern int g_nRoundTotal[8];            // 0x49fdf0

// inlined in the original wherever a posted message is done with
static void FreeMessage(void* p)
{
    GlobalUnlock(GlobalHandle(p));
    GlobalFree(GlobalHandle(p));
}

// ===========================================================================
// The session and its players (host side)

static bool PlayerJoins(DPID id, char* name);
static int  JoinEntry(DPID id);
static bool JoinStore(DPID id, char* name);
static bool TakeOverSlot(DPID id, char* name);
static int  JoinBattle(DPID id, char* name);
static void PlayerDrops(DPID id, char* name);
static void DropEntry(int slot);
static void DropStore(int slot, char* name);
static void DropBattle(int slot, char* name);
static void AiTakesOver(int slot, char* name);
static void BecomeHostEntry(int oldSlot);
static bool ConnectAddress(DPCOMPOUNDADDRESSELEMENT* el, DWORD count);
static bool JoinLobbySession(void);
static bool JoinSession(GUID guid);
static void SessionJoin(GUID guid);
static bool ConnectServer(void);
static bool JoinServer(void);
static bool FindServer(void);
static void ServerSendVersion(void);
static void ServerSendList(void);
static void ServerSendHost(void);
static void ServerSendMaxPlayers(int n);
static void ServerListFree(void);
static void ServerSendPlayerId(void);
void InitPages(bool keep);          // 0x422370 (entry.cpp; must not be static there)

// 0x430a20  the Blast Net server asked us to host: a TCP/IP session for the others to join.
// 2.04: no trace, and our DirectPlay id goes to the server (ServerSendPlayerId).
void NetLobbyHost(void)
{
    g_bLobby = true;
    if (NetOpen() && NetConnectTcp(NULL) && NetCreateSession((char*)"Lobby Session", 1)) {
        ServerSendPlayerId();
        JoinedMenu();
    }
}

// 0x430a60  leave the game for the server's list (quits when there is no server)
void NetLeaveLobby(void)
{
    g_bLobby = false;
    NetClose();
    if (s_lpServer == NULL) {
        PostQuitMessage(0);
        return;
    }
    SessionMenu();
    ServerSendList();
}

// 0x430a90  the server named the game to join. 2.04: no trace; our id goes to the server.
void NetLobbyJoin(char* addr)
{
    g_bLobby = true;
    SetCursor(g_hCurWait);
    if (NetOpen() && NetConnectTcp(addr) && JoinLobbySession()) {
        ServerSendPlayerId();
        SetCursor(g_hCurArrow);
        g_dwEntryBusyUntil = 0;
        LobbyClientMenu();
    }
}

// 0x430af0  the game is over or abandoned. QUIRK: a game that came through Blast Net and
// lost the server quits the program.
void NetLeaveGame(void)
{
    if (g_bNetGame)
        NetClose();
    if (g_bLobby) {
        if (s_lpServer != NULL) {
            NetCloseServer();
            return;
        }
        PostQuitMessage(0);
    }
}

// 0x430b20  the host starts the game
void NetStartGame(void)
{
    if (g_lpDP == NULL)
        return;
    Trace("Netplay Game Start");
    g_Round.startTime = timeGetTime();
    NetSendSettings();
}

// 0x430b50  the player limit: to the server, and into the session's description
void NetUpdateSettings(void)
{
    if (g_lpDP == NULL)
        return;
    if (s_lpServer != NULL)
        ServerSendMaxPlayers(g_nMaxPlayers);
    DWORD size = 0;
    if (g_lpDP->GetSessionDesc(NULL, &size) != DPERR_BUFFERTOOSMALL || size < sizeof(DPSESSIONDESC2))
        return;
    DPSESSIONDESC2* desc = (DPSESSIONDESC2*)malloc(size);
    if (desc == NULL)
        return;
    if (g_lpDP->GetSessionDesc(desc, &size) == 0) {
        desc->dwMaxPlayers = g_nMaxPlayers;
        g_lpDP->SetSessionDesc(desc, 0);
    }
    free(desc);
}

// 0x430be0  DPSYS_CREATEPLAYERORGROUP: id at +8, short name at +0x20
static void OnCreatePlayer(BYTE* msg)
{
    PlayerJoins(*(DPID*)(msg + 8), *(char**)(msg + 0x20));
}

// 0x430c00  a player has joined the session: give them a slot, or send them away
static bool PlayerJoins(DPID id, char* name)
{
    Trace("JOINS-->%d", id);
    if (!g_bHost)
        return false;
    // QUIRK: on another screen the original keeps the name pointer as the result, which is
    // neither 1 nor 2: the player is counted in without a slot. 2 never happens.
    int result = 0;
    switch (g_nScreenMode) {
    case SCREEN_ENTRY:   result = JoinEntry(id); break;
    case SCREEN_STORE:   result = JoinStore(id, name); break;
    case SCREEN_BATTLE:  result = JoinBattle(id, name); break;
    case SCREEN_RESULTS: result = JoinStore(id, name); break;
    }
    if (result == 1) {
        NetSendEject(id, "Sorry, Game Full");
        return false;
    }
    if (result == 2) {
        NetSendEject(id, "Game Closed During Combat");
        return false;
    }
    g_nHumans++;
    time(NULL);         // QUIRK: the result is thrown away
    NetSendSettings();
    NetSendHostState(true);
    return true;
}

// 0x430cd0  set-up: the first empty slot; 1 if there is none
static int JoinEntry(DPID id)
{
    for (int i = 0; i < 8; i++) {
        if (g_Round.slotId[i] == -1) {
            g_Round.slotId[i] = id;
            return 0;
        }
    }
    return 1;
}

// 0x430d10  store or results: a computer's tank is taken over
static bool JoinStore(DPID id, char* name)
{
    return !TakeOverSlot(id, name);
}

// 0x430d30  the newcomer takes over a random computer tank and gets everybody's tank
static bool TakeOverSlot(DPID id, char* name)
{
    char buf[256];
    int slot = -1;
    for (int i = 0; i < g_nTanks; i++) {
        if (g_Round.slotId[i] == -1) {
            if (slot >= 0 && (bd_rand() & 1) == 0)
                continue;
            slot = i;
        }
    }
    if (slot < 0)
        return false;
    Tank* t = GetTank(slot);
    if (t == NULL)
        return false;
    sprintf(buf, "%s joins the game.\n%s is retired.", name, t->name);
    NetGlobalText(buf);
    g_Round.slotId[slot] = id;
    strncpy(t->name, name, sizeof t->name);
    t->flags |= TANK_HUMAN;
    NetSendName(slot);
    NetSendStatus(slot);
    for (int i = 0; i < g_nTanks; i++) {
        NetSendStatusTo(i, id);
        NetSendLoadoutTo(i, id);
        NetSendNameTo(i, id);
    }
    return true;
}

// 0x430e50  joining a battle: as TakeOverSlot, then the map, the objects, the queue, and
// the shot in the air
static int JoinBattle(DPID id, char* name)
{
    char buf[256];
    int slot = -1;
    for (int i = 0; i < g_nTanks; i++) {
        if (g_Round.slotId[i] == -1) {
            if (slot >= 0 && (bd_rand() & 1) == 0)
                continue;
            slot = i;
        }
    }
    if (slot < 0)
        return 1;
    Tank* t = GetTank(slot);
    if (t == NULL)
        return 1;
    sprintf(buf, "%s joins the game.\n%s is retired.", name, t->name);
    NetGlobalText(buf);
    g_Round.slotId[slot] = id;
    strncpy(t->name, name, sizeof t->name);
    t->flags |= TANK_HUMAN;
    NetSendStatus(slot);
    NetSendName(slot);
    for (int i = 0; i < g_nTanks; i++) {
        NetSendStatusTo(i, id);
        NetSendLoadoutTo(i, id);
        NetSendNameTo(i, id);
    }
    NetSendMap(id);
    NetSendObjects(id);
    NetSendTurnsTo(id);
    if (g_nShots < 1) {
        g_Round._40[slot] = g_Round._40[g_nLocalTank];
        return 0;
    }
    if (g_Turns.count <= 0)
        NetSendFireTo(-1, &g_aimFired, id);
    else
        NetSendFireTo(g_Turns.slot[0], &g_aimFired, id);
    return 0;
}

// 0x431020  DPSYS_DESTROYPLAYERORGROUP: id at +8, short name at +0x24
static void OnDestroyPlayer(BYTE* msg)
{
    PlayerDrops(*(DPID*)(msg + 8), *(char**)(msg + 0x24));
}

// 0x431040  a player has left: free the slot, and a computer takes the tank over
static void PlayerDrops(DPID id, char* name)
{
    Trace("DROPS-->%d", id);
    if (!g_bHost)
        return;
    int slot;
    for (slot = 0; slot < 8; slot++)
        if (g_Round.slotId[slot] == (int)id)
            break;
    if (slot == 8)
        return;
    g_Round.slotId[slot] = -1;
    g_nHumans--;
    switch (g_Round.control[slot]) {
    case SCREEN_ENTRY:   DropEntry(slot); break;
    case SCREEN_STORE:   DropStore(slot, name); break;
    case SCREEN_BATTLE:
    case SCREEN_RESULTS: DropBattle(slot, name); break;
    }
    NetSendSettings();
    NetSendHostState(false);
}

// 0x431150  they were still setting up
static void DropEntry(int slot)
{
    if (g_nScreenMode != SCREEN_ENTRY)
        g_Round.control[slot] = g_nScreenMode;
}

// 0x431170  they were shopping: if the battle waits for nobody else, it starts
static void DropStore(int slot, char* name)
{
    AiTakesOver(slot, name);
    if (g_nScreenMode == SCREEN_BATTLE) {
        int n = 0;
        for (int i = 0; i < g_nTanks; i++)
            if (g_Round.slotId[i] != -1 && g_Round.control[i] == SCREEN_STORE)
                n++;
        if (n == 0)
            QueueNetPlayer(-1);
    }
}

// 0x4311d0
static void DropBattle(int slot, char* name)
{
    AiTakesOver(slot, name);
}

// 0x4311f0  the tank becomes a computer's, named "AI <name>"
static void AiTakesOver(int slot, char* name)
{
    char buf[256];
    g_Round.slotId[slot] = -1;
    sprintf(buf, "%s has left the game.\nAI %s takes over.", name, name);
    NetGlobalText(buf);
    Tank* t = GetTank(slot);
    if (t != NULL) {
        t->flags &= ~TANK_HUMAN;
        for (int i = sizeof t->name - 1; i >= 3; i--)
            t->name[i] = t->name[i - 3];
        t->name[sizeof t->name - 1] = 0;
        t->name[0] = 'A';
        t->name[1] = 'I';
        t->name[2] = ' ';
    }
    NetSendStatus(slot);
    NetSendName(slot);
}

// 0x431290  DPSYS_HOST: the host has gone and DirectPlay picked this computer
static void BecomeHost(void)
{
    Trace("Player-->HOST");
    int oldId = g_Round.localId;
    int oldSlot = g_Round.localSlot;
    g_Round.localId = g_idLocalPlayer;
    g_Round.localSlot = g_nLocalTank;
    g_bHost = true;
    switch (g_nScreenMode) {
    case SCREEN_ENTRY:   BecomeHostEntry(oldSlot); break;
    case SCREEN_STORE:   F1Pressed(); break;   // empty functions, folded into F1Pressed
    case SCREEN_BATTLE:  F1Pressed(); break;
    case SCREEN_RESULTS: F1Pressed(); break;
    }
    Tank* t = GetTank(oldSlot);
    PlayerDrops(oldId, t != NULL ? t->name : (char*)"'Host'");
    if (s_lpServer != NULL)
        ServerSendHost();
    NetSendHostState(true);
    NetSendHostUpdate();
}

// 0x431350  on the set-up pages: the host's pages
static void BecomeHostEntry(int oldSlot)
{
    char buf[256];
    if (!g_bLobby)
        HostMenu();
    else
        JoinedMenu();
    Tank* t = GetTank(oldSlot);
    strcpy(buf, t != NULL ? t->name : "'Host'");
#ifdef BD_ORIGINAL
    sprintf(buf, "%s has left the game.\nYou are now the Host.", buf);    // QUIRK: the buffer is its own argument
#else
    char name[sizeof buf];
    strcpy(name, buf);
    sprintf(buf, "%s has left the game.\nYou are now the Host.", name);   // WIN11: no overlapping sprintf
#endif
    ShowMessageFor(buf, 60);
}

// 0x4313e0  F1 does nothing in this version (battle.cpp's key handler). 2.04 links this empty
// function here, among the network code; the linker folds BecomeHost's empty store, battle
// and results cases into it. (2.03 used a bare RET in the runtime, past blast.cpp.)
void F1Pressed(void)
{
}

// 0x4313f0  the round state to everybody. changed: they move on with the host's screen.
void NetSendHostState(bool changed)
{
    struct { int type, changed, time; RoundState round; } msg;
    if (!g_bNetGame || !g_bHost)
        return;
    Trace("<net>HostState");
    msg.type = NET_HOSTSTATE;
    msg.changed = changed;
    if (g_nScreenMode == SCREEN_BATTLE)
        msg.time = g_nPhase;
    else
        msg.time = (int)time(NULL) - g_tScreenChange;
    msg.round = g_Round;
    g_lpDP->Send(g_idLocalPlayer, DPID_ALLPLAYERS, DPSEND_GUARANTEED, &msg, 0x90);
    if (g_nScreenMode == SCREEN_BATTLE)
        g_nBattleDirty |= 0x3ff;
}

// 0x4314c0
static void RecvHostState(int* msg, DWORD size)
{
    if (size < 0x90)
        return;
    Trace(">net<HostState");
    memcpy(&g_Round, msg + 3, sizeof g_Round);
    if (msg[1] != 0 && g_nScreenMode == SCREEN_BATTLE && g_Round.control[g_Round.localSlot] == SCREEN_RESULTS)
        PostMessageA(g_hWnd, WM_BD_RESULTS, 0, 0);
    if (msg[1] != 0 && g_nScreenMode == SCREEN_ENTRY && g_Round.control[g_Round.localSlot] != SCREEN_ENTRY) {
        for (g_nLocalTank = 0; g_nLocalTank < 8; g_nLocalTank++)
            if (g_Round.slotId[g_nLocalTank] == (int)g_idLocalPlayer)
                break;
        if (g_nLocalTank == 8) {
            g_nLocalTank = -1;
            return;
        }
        if (g_Round.control[g_Round.localSlot] == SCREEN_BATTLE) {
            PostMessageA(g_hWnd, WM_BD_BATTLE, 0, 0);
            g_nPhase = msg[2] == 3 ? 3 : 0;
        } else {
            PostMessageA(g_hWnd, WM_BD_STORE, msg[2], 0);
        }
    }
    if (g_nScreenMode == SCREEN_BATTLE)
        g_nBattleDirty |= 0x3ff;
}

// 0x4315e0  every screen change. Alone: the battle's queue. On the network the host keeps
// each player's screen in g_Round.control and tells everybody; a client tells the host.
void SetScreenMode(int mode)
{
    int old = g_nScreenMode;
    if (old == mode)
        return;
    g_nScreenMode = mode;
    if (old == SCREEN_ENTRY || old == SCREEN_BATTLE)
        g_tScreenChange = (int)time(NULL);
    if (!g_bNetGame) {
        if (mode == SCREEN_BATTLE) {
            if (g_Round.type == 0)
                QueueSolo();
            if (g_Round.type == 1) {
                QueueHotSeat();
                return;
            }
        }
        return;
    }
    if (g_bHost) {
        if (mode == SCREEN_BATTLE)
            QueueNetPlayer(g_nLocalTank);
        g_Round.control[g_nLocalTank] = mode;
        NetSendHostState(true);
        return;
    }
    Trace("<net>ClientScreen");
    int msg[4] = { NET_CLIENTSCREEN, (int)g_idLocalPlayer, g_nScreenMode, old };
    g_lpDP->Send(g_idLocalPlayer, g_Round.localId, DPSEND_GUARANTEED, msg, 0x10);
    NetSendStatus(g_nLocalTank);
    NetSendLoadout(g_nLocalTank);
}

// 0x431710  a client changed screens. QUIRK: an unknown id writes control[-1].
static void RecvClientScreen(int* msg, DWORD size)
{
    if (size < 0x10)
        return;
    Trace(">net<ClientScreen");
    int slot;
    for (slot = 0; slot < 8; slot++)
        if (g_Round.slotId[slot] == msg[1])
            break;
    if (slot == 8)
        slot = -1;
    if (msg[3] == SCREEN_STORE && msg[2] == SCREEN_BATTLE)
        QueueNetPlayer(slot);
    g_Round.control[slot] = msg[2];
    NetSendHostState(false);
}

// 0x431780  send a player away with a message
void NetSendEject(DWORD to, const char* text)
{
    struct { int type; char text[252]; } msg;
    if (!g_bNetGame || !g_bHost)
        return;
    Trace("<net>Eject");
    msg.type = NET_EJECT;
    size_t n = strlen(text) + 1;
    memcpy(msg.text, text, n);
    g_lpDP->Send(g_idLocalPlayer, to, DPSEND_GUARANTEED, &msg, (DWORD)n + 4);
}

// 0x431810
static void RecvEject(int* msg, DWORD size)
{
    if ((int)size < 4) {
        Trace("netBadSize=%d", size);
        return;
    }
    Trace(">net<Eject");
    ShowMessageModal((char*)(msg + 1));
    PostMessageA(g_hWnd, WM_BD_QUITGAME, 0, 0);
}

// 0x431860  ask the clients for their tanks (after a change of host)
void NetSendHostUpdate(void)
{
    int msg[64];
    if (!g_bNetGame || !g_bHost)
        return;
    Trace("<net>HostUpdate");
    msg[0] = NET_HOSTUPDATE;
    g_lpDP->Send(g_idLocalPlayer, DPID_ALLPLAYERS, DPSEND_GUARANTEED, msg, 4);
}

// 0x4318c0
static void RecvHostUpdate(int* msg, DWORD size)
{
    (void)msg;
    if (size < 4) {
        Trace("netBadSize=%d", size);
        return;
    }
    Trace(">net<HostUpdate");
    NetSendLoadout(g_nLocalTank);
    NetSendStatus(g_nLocalTank);
    if (g_Round.control[g_nLocalTank] != g_nScreenMode)
        SetScreenMode(g_nScreenMode);       // QUIRK: the same mode: does nothing
    if (g_Round._40[g_nLocalTank] < g_Turns.turn && g_nPhase == 3)
        NetSendTurnDone();
}

// 0x431950  a message for everybody (shown here too). Only in a network game.
void NetGlobalText(const char* text)
{
    struct { int type; char text[0x3fc]; } msg;
    if (!g_bNetGame)
        return;
    Trace("<net>GlobalText");
    size_t n = strlen(text) + 1;
    msg.type = NET_GLOBALTEXT;
    memcpy(msg.text, text, n);
    g_lpDP->Send(g_idLocalPlayer, DPID_ALLPLAYERS, DPSEND_GUARANTEED, &msg, (DWORD)n + 4);
    ShowMessageFor(text, 30);
}

// 0x4319e0
static void RecvGlobalText(int* msg, DWORD size)
{
    Trace(">net<GlobalText");
    if ((int)size < 5) {
        Trace("netBadSize=%d", size);
        return;
    }
    ShowMessageFor((char*)(msg + 1), 30);
}

// 0x431a20  the game set-up (the ten ints from g_nTanks on)
void NetSendSettings(void)
{
    int msg[64];
    if (!g_bNetGame || !g_bHost)
        return;
    Trace("<net>GameSettings");
    msg[0] = NET_SETTINGS;
    msg[1] = g_nTanks;
    msg[2] = g_nHumans;
    msg[3] = g_nStartCash;
    msg[4] = g_nGravity;
    msg[5] = g_nRadLimit;
    msg[6] = g_nMaxPlayers;
    msg[7] = g_nEdge;
    msg[8] = g_nRounds;
    msg[9] = g_nBrains;
    msg[10] = g_nTeams;
    g_lpDP->Send(g_idLocalPlayer, DPID_ALLPLAYERS, DPSEND_GUARANTEED, msg, 0x2c);
}

// 0x431a90
static void RecvSettings(int* msg, DWORD size)
{
    if (size < 0x2c)
        return;
    Trace(">net<GameSettings");
    g_nTanks = msg[1];
    g_nHumans = msg[2];
    g_nStartCash = msg[3];
    g_nGravity = msg[4];
    g_nRadLimit = msg[5];
    g_nMaxPlayers = msg[6];
    g_nEdge = msg[7];
    g_nRounds = msg[8];
    g_nBrains = msg[9];
    g_nTeams = msg[10];
}

static void AddChat(int* msg, int size);

// 0x431ac0  the chat line, as "<callsign>text", to everybody and into our own log
void NetSendChat(void)
{
    struct { int type; char text[252]; } msg;
    if (!g_bNetGame)
        return;
    Trace("<net>EntryChat");
    if (g_szChatIn[0] == 0)
        return;
    msg.type = NET_CHAT;
    sprintf(msg.text, "<%s>%s", g_szOwnerCallsign, g_szChatIn);
    int size = (int)strlen(msg.text) + 1 + 4;
    g_szChatIn[0] = 0;
    CHAT_EDIT->dirty = 1;
    AddChat((int*)&msg, size);
    g_lpDP->Send(g_idLocalPlayer, DPID_ALLPLAYERS, DPSEND_GUARANTEED, &msg, size);
}

// 0x431b70  a chat line goes on top of the log; the oldest text falls off the end
static void AddChat(int* msg, int size)
{
    Trace(">net<EntryChat");
    if (size <= 5)
        return;
    int n = size - 5;               // the text's length
    for (int i = 0x3ff; n < i; i--)
        g_szChat[i] = g_szChat[i - n - 1];
    g_szChat[0x3ff] = 0;
    memcpy(g_szChat, msg + 1, n);
    g_szChat[n] = '\n';
    CHAT_LOG->dirty = 1;
}

// 0x431be0
void NetSendTurns(void)
{
    NetSendTurnsTo(DPID_ALLPLAYERS);
}

// 0x431bf0  the turn queue
void NetSendTurnsTo(DWORD to)
{
    int msg[64];
    if (!g_bNetGame || !g_bHost)
        return;
    Trace("<net>Queue");
    msg[0] = NET_QUEUE;
    memcpy(msg + 1, &g_Turns, 0x58);
    g_lpDP->Send(g_idLocalPlayer, to, DPSEND_GUARANTEED, msg, 0x5c);
}

// 0x431c60
static void RecvTurns(int* msg, DWORD size)
{
    Trace(">net<Queue");
    if (size < 0x5c)
        return;
    memcpy(&g_Turns, msg + 1, 0x58);
}

// 0x431c90  this computer has seen the turn through (the host waits for everybody)
void NetSendTurnDone(void)
{
    if (!g_bNetGame)
        return;
    Trace("<net>EventDone=%d", g_Turns.turn);
    if (g_bHost) {
        g_Round._40[g_nLocalTank] = g_Turns.turn;
        NetSendHostState(false);
        return;
    }
    int msg[3] = { NET_TURNDONE, g_nLocalTank, g_Turns.turn };
    g_lpDP->Send(g_idLocalPlayer, g_Round.localId, DPSEND_GUARANTEED, msg, 0xc);
}

// 0x431d30
static void RecvTurnDone(int* msg, DWORD size)
{
    Trace(">net<EventDone=%d", size >= 0xc ? msg[2] : 0);
    if (size < 0xc) {
        Trace("netBadSize=%d", size);
        return;
    }
    g_Round._40[msg[1]] = msg[2];
    NetSendHostState(false);
}

// 0x431d80  what a tank says. A quip that starts with a slot digit ("1".."8") goes to that
// slot's player only.
void NetSendQuip(int tank)
{
    struct { int type, tank, state; char text[244]; } msg;
    if (!g_bNetGame)
        return;
    Trace("<net>Quip");
    Tank* t = GetTank(tank);
    if (t == NULL)
        return;
    msg.type = NET_QUIP;
    msg.tank = t->index;
    msg.state = t->quipState;
    strcpy(msg.text, t->quip);
    int slot = msg.text[0] - '1';
    DWORD to = (slot < 0 || slot >= g_nTanks) ? DPID_ALLPLAYERS : (DWORD)g_Round.slotId[slot];
    g_lpDP->Send(g_idLocalPlayer, to, DPSEND_GUARANTEED, &msg, (DWORD)strlen(msg.text) + 1 + 0xc);
}

// 0x431e50
static void RecvQuip(int* msg, DWORD size)
{
    if ((int)size < 0xd) {
        Trace("netBadSize=%d", size);
        return;
    }
    Trace(">net<Quip");
    Tank* t = GetTank(msg[1]);
    if (t != NULL) {
        strncpy(t->quip, (char*)(msg + 3), sizeof t->quip);
        t->quipState = msg[2];
    }
}

// 0x431eb0
void NetSendLoadout(int tank)
{
    NetSendLoadoutTo(tank, DPID_ALLPLAYERS);
}

// 0x431ec0  what a tank owns
void NetSendLoadoutTo(int tank, DWORD to)
{
    int msg[256];
    if (!g_bNetGame)
        return;
    Tank* t = GetTank(tank);
    if (t == NULL)
        return;
    Trace("<net>TankBody");
    msg[0] = NET_LOADOUT;
    msg[1] = t->index;
    memcpy(msg + 2, t->loadout, 0x188);
    g_lpDP->Send(g_idLocalPlayer, to, DPSEND_GUARANTEED, msg, 400);
}

// 0x431f50  QUIRK: the tank is not checked
static void RecvLoadout(int* msg, DWORD size)
{
    Trace(">net<TankBody");
    if (size < 400) {
        Trace("netBadSize=%d", size);
        return;
    }
    Tank* t = GetTank(msg[1]);
    memcpy(t->loadout, msg + 2, 0x188);
}

// 0x431fa0
void NetSendStatus(int tank)
{
    NetSendStatusTo(tank, DPID_ALLPLAYERS);
}

// 0x431fb0  flags, colour, prestige, cash, damage, kills
void NetSendStatusTo(int tank, DWORD to)
{
    int msg[8];
    if (!g_bNetGame)
        return;
    Tank* t = GetTank(tank);
    if (t == NULL)
        return;
    Trace("<net>TankStatus");
    msg[0] = NET_STATUS;
    msg[1] = t->index;
    msg[2] = t->flags;
    msg[3] = t->color;
    msg[4] = t->prestige;
    msg[5] = t->cash;
    msg[6] = t->damage;
    msg[7] = t->kills;
    g_lpDP->Send(g_idLocalPlayer, to, DPSEND_GUARANTEED, msg, 0x20);
}

// 0x432060
static void RecvStatus(int* msg, DWORD size)
{
    Trace(">net<TankStatus");
    if (size < 0x20) {
        Trace("netBadSize=%d", size);
        return;
    }
    Tank* t = GetTank(msg[1]);
    if (t != NULL) {
        t->flags = msg[2];
        t->color = msg[3];
        t->prestige = msg[4];
        t->cash = msg[5];
        t->damage = msg[6];
        t->kills = msg[7];
    }
}

// 0x4320d0
void NetSendName(int tank)
{
    NetSendNameTo(tank, DPID_ALLPLAYERS);
}

// 0x4320e0  the tank's name (the host's say)
void NetSendNameTo(int tank, DWORD to)
{
    int msg[64];
    if (!g_bNetGame || !g_bHost)
        return;
    Trace("<net>TankStatus");
    Tank* t = GetTank(tank);
    if (t == NULL)
        return;
    msg[0] = NET_NAME;
    msg[1] = tank;
    memcpy(msg + 2, t->name, sizeof t->name);
    g_lpDP->Send(g_idLocalPlayer, to, DPSEND_GUARANTEED, msg, 0x1c);
}

// 0x432170
static void RecvName(int* msg, DWORD size)
{
    Trace(">net<TankStatus");
    if ((int)size < 0x1c) {
        Trace("netBadSize=%d", size);
        return;
    }
    Tank* t = GetTank(msg[1]);
    if (t != NULL)
        memcpy(t->name, msg + 2, sizeof t->name);
}

// 0x4321c0  a tank fires: its aim
void NetSendFire(int tank)
{
    Tank* t = GetTank(tank);
    if (t != NULL)
        NetSendFireTo(tank, t->aim, DPID_ALLPLAYERS);
}

// 0x4321f0
void NetSendFireTo(int tank, Aim* aim, DWORD to)
{
    struct { int type, tank; BYTE aim[0xf8]; } msg;
    if (!g_bNetGame)
        return;
    Trace("<net>TankFires");
    msg.type = NET_FIRE;
    msg.tank = tank;
    memcpy(msg.aim, aim, 0x19);
    g_lpDP->Send(g_idLocalPlayer, to, DPSEND_GUARANTEED, &msg, 0x21);
}

// 0x432260  only the aim is stored here: the battle fires it
static void RecvFire(int* msg, DWORD size)
{
    Trace(">net<TankFires");
    if (size < 0x21) {
        Trace("netBadSize=%d", size);
        return;
    }
    Tank* t = GetTank(msg[1]);
    if (t != NULL)
        memcpy(t->aim, msg + 2, 0x19);
}

// 0x4322c0  a tank uses a supply, here and everywhere
void NetUseSupply(int tank, int supply)
{
    Tank* t = GetTank(tank);
    if (t != NULL)
        t->UseSupply(supply);
    if (!g_bNetGame)
        return;
    Trace("<net>TankRepair");
    int msg[3] = { NET_SUPPLY, tank, supply };
    g_lpDP->Send(g_idLocalPlayer, DPID_ALLPLAYERS, DPSEND_GUARANTEED, msg, 0xc);
}

// 0x432340
static void RecvUseSupply(int* msg, DWORD size)
{
    Trace(">net<TankRepair");
    if (size < 0xc) {
        Trace("netBadSize=%d", size);
        return;
    }
    Tank* t = GetTank(msg[1]);
    if (t != NULL)
        t->UseSupply(msg[2]);
}

// 0x432390  a tank is killed: marked dying, and the host tells the players
void NetSendKill(int tank)
{
    Tank* t = GetTank(tank);
    if (t != NULL)
        t->flags |= TANK_DYING;
    if (!g_bNetGame || !g_bHost)
        return;
    Trace("<net>TankKilled***");     // 2.04: "***" added
    int msg[2] = { NET_KILL, tank };
    g_lpDP->Send(g_idLocalPlayer, DPID_ALLPLAYERS, DPSEND_GUARANTEED, msg, 8);
}

// 0x432400
static void RecvKill(int* msg, DWORD size)
{
    Trace(">net<TankKilled***");
    if ((int)size < 8) {
        Trace("netBadSize=%d", size);
        return;
    }
    Tank* t = GetTank(msg[1]);
    if (t != NULL)
        t->flags |= TANK_DYING;
}

// 0x432440  the attacker's score for a hit: kills and damage dealt
void NetSendDamage(int tank, int kills, int damage)
{
    Tank* t = GetTank(tank);
    if (t != NULL) {
        t->kills += kills;
        t->damage += damage;
    }
    if (!g_bNetGame || !g_bHost)
        return;
    Trace("<net>TankScore");
    int msg[4] = { NET_DAMAGE, tank, kills, damage };
    g_lpDP->Send(g_idLocalPlayer, DPID_ALLPLAYERS, DPSEND_GUARANTEED, msg, 0x10);
}

// 0x4324f0
static void RecvDamage(int* msg, DWORD size)
{
    Trace(">net<TankScore");
    if (size < 0x10) {
        Trace("netBadSize=%d", size);
        return;
    }
    Tank* t = GetTank(msg[1]);
    if (t != NULL) {
        t->kills += msg[2];
        t->damage += msg[3];
    }
}

// 0x432550  the map for a joining player: its seed and style, and the crater log
void NetSendMap(DWORD to)
{
    if (!g_bNetGame || !g_bHost)
        return;
    Trace("<net>MapBuild");
    DWORD size = g_nBlasts * 8 + 0x14;
    int* msg = (int*)malloc(size);
    if (msg == NULL)
        return;
    msg[0] = NET_MAP;
    msg[1] = g_Round.startTime + g_Round.round;
    msg[2] = g_nEdge;
    msg[3] = g_nBlasts;
    msg[4] = g_Round.radiation;
    if (g_nBlasts > 0)
        memcpy(msg + 5, g_Blasts, g_nBlasts * 8);
    g_lpDP->Send(g_idLocalPlayer, to, DPSEND_GUARANTEED, msg, size);
    free(msg);
}

// 0x432620  joining on the set-up pages: build the round's map as the host has it
static void RecvMap(int* msg, DWORD size)
{
    Trace(">net<MapBuild");
    if (g_nScreenMode != SCREEN_ENTRY)
        return;
    if (size < 0x14) {
        Trace("netBadSize=%d", size);
        return;
    }
    g_nBlasts = msg[3];
#ifndef BD_ORIGINAL
    // WIN11: the log has room for NUM_BLASTS, and the message must hold them
    if (g_nBlasts < 0 || g_nBlasts > NUM_BLASTS || (DWORD)g_nBlasts * 8 + 0x14 > size)
        g_nBlasts = 0;
#endif
    g_Round.radiation = msg[4];
    if (g_nBlasts > 0)
        memcpy(g_Blasts, msg + 5, g_nBlasts * 8);
    JoinRound();
    BuildDamage(msg[1], msg[2]);
}

#pragma pack(push, 1)
struct NetObject {                  // 10 bytes
    BYTE  type;                     // OT_*
    BYTE  slot;                     // index in g_pObject
    BYTE  a, b;                     // owner; a mine's weapon
    short x, y, z;
};
#pragma pack(pop)

// 0x4326b0  the object table. QUIRK: records it does not fill (an early end of the table,
// a and b of the other types) go out as they were in the fresh buffer.
void NetSendObjects(DWORD to)
{
    if (!g_bNetGame || !g_bHost)
        return;
    Trace("<net>MapObjects");
    int count = CountObjects();
    DWORD size = count * 10 + 4;
    BYTE* msg = (BYTE*)malloc(size);
    if (msg == NULL)
        return;
    *(int*)msg = NET_OBJECTS;
    NetObject* rec = (NetObject*)(msg + 4);
    int i = -1;
    for (int n = 0; n < count; n++, rec++) {
        i = NextObject(i);
        if (i < 0)
            break;
        Object* o = GetObject(i);
        rec->type = (BYTE)o->Type();
        rec->slot = (BYTE)i;
        if (o->Type() == OT_WRECK)
            rec->a = (BYTE)((Wreck*)o)->owner;
        if (o->Type() == OT_DECOY)
            rec->a = (BYTE)((Decoy*)o)->owner;
        if (o->Type() == OT_MINE) {
            rec->a = (BYTE)((Mine*)o)->owner;
            rec->b = (BYTE)((Mine*)o)->weapon;
        }
        rec->x = (short)o->x;
        rec->y = (short)o->y;
        rec->z = (short)o->z;
    }
    g_lpDP->Send(g_idLocalPlayer, to, DPSEND_GUARANTEED, msg, size);
    free(msg);
}

// 0x4327e0  joining on the set-up pages: make the objects. Tanks exist already and are
// only placed. QUIRK: a type it does not make (a line) reuses the previous record's object,
// and a failed new is written through.
static void RecvObjects(BYTE* msg, DWORD size)
{
    Trace(">net<MapObjects");
    if (g_nScreenMode != SCREEN_ENTRY)
        return;
    if (size < 4) {
        Trace("netBadSize=%d", size);
        return;
    }
    DWORD count = (size - 4) / 10;
    NetObject* rec = (NetObject*)(msg + 4);
    Object* o = NULL;
    for (; count != 0; count--, rec++) {
        switch (rec->type) {
        case OT_TANK:
            o = GetObject(rec->slot);
            if (o != NULL)
                o->SetPos(rec->x, rec->y, rec->z);
            continue;
        case OT_DECOY: o = new Decoy(0, 0, rec->a); break;
        case OT_CRATE: o = new Crate(0, 0); break;
        case OT_WRECK: o = new Wreck(0, 0, rec->a); break;
        case OT_MINE:  o = new Mine(0, 0, rec->a, rec->b); break;
        default:
#ifndef BD_ORIGINAL
            continue;   // WIN11: nothing to make
#else
            break;
#endif
        }
#ifndef BD_ORIGINAL
        if (o == NULL || rec->slot >= NUM_OBJECTS)
            continue;   // WIN11
#endif
        if (o != NULL)
            o->SetPos(rec->x, rec->y, rec->z);
        o->index = rec->slot;
        g_pObject[rec->slot] = o;
    }
}

// ===========================================================================
// DirectPlay: the game session

// 0x4329e0  start COM and get DirectPlay's class factory
bool NetInitCom(void)
{
    CoInitialize(NULL);
    return CoGetClassObject(CLSID_DirectPlay_, CLSCTX_INPROC_SERVER, NULL, IID_IClassFactory,
                            (LPVOID*)&s_pFactory) == 0;
}

// 0x432a10
void NetFreeCom(void)
{
#ifndef BD_ORIGINAL
    if (s_pFactory != NULL)     // WIN11: no DirectPlay
#endif
    s_pFactory->Release();
    CoUninitialize();
}

static DWORD WINAPI LobbyThread(LPVOID);

// 0x432a30  a session object, its events and its receiving thread
bool NetOpen(void)
{
#ifndef BD_ORIGINAL
    if (s_pFactory == NULL)     // WIN11: no DirectPlay: the network page says so
        return false;
#endif
    if (s_pFactory->CreateInstance(NULL, IID_IDirectPlay3A_, (LPVOID*)&g_lpDP) != 0)
        return false;
    if ((s_hLobbyEvent[0] = CreateEventA(NULL, FALSE, FALSE, NULL)) == NULL)
        return false;
    if ((s_hLobbyEvent[1] = CreateEventA(NULL, FALSE, FALSE, NULL)) == NULL)
        return false;
    s_hLobbyThread = CreateThread(NULL, 0, LobbyThread, NULL, 0, &s_idLobbyThread);
    if (s_hLobbyThread == NULL)
        return false;
    g_idLocalPlayer = (DWORD)-1;
    g_bNetGame = true;
    g_bHost = false;
    return true;
}

// 0x432ad0  stop the thread, free the session
void NetClose(void)
{
    if (s_hLobbyThread != NULL) {
        SetEvent(s_hLobbyEvent[1]);
        WaitForSingleObject(s_hLobbyThread, INFINITE);
        CloseHandle(s_hLobbyThread);
        s_hLobbyThread = NULL;
    }
    for (int i = 0; i < 2; i++) {
        if (s_hLobbyEvent[i] != NULL) {
            CloseHandle(s_hLobbyEvent[i]);
            s_hLobbyEvent[i] = NULL;
        }
    }
    if (g_lpDP != NULL) {
        g_lpDP->Release();
        g_lpDP = NULL;
    }
    g_bNetGame = false;
    g_idLocalPlayer = (DWORD)-1;
    g_bHost = true;
}

// 0x432b70  each received message goes to the main window in a GlobalAlloc block, which
// the handler frees: from DPID_SYSMSG as WM_NET_LOBBY_SYSTEM, else WM_NET_LOBBY_MESSAGE
static DWORD WINAPI LobbyThread(LPVOID)
{
    void* buf = NULL;
    DWORD size = 0;
    Trace("Handle Netplay");
    while (WaitForMultipleObjects(2, s_hLobbyEvent, FALSE, INFINITE) == WAIT_OBJECT_0) {
        for (;;) {
            DPID from = 0, to = 0;
            HRESULT hr = g_lpDP->Receive(&from, &to, DPRECEIVE_ALL, buf, &size);
            if (hr == DPERR_BUFFERTOOSMALL) {
                if (buf != NULL)
                    FreeMessage(buf);
                buf = GlobalLock(GlobalAlloc(GHND, size));
                if (buf != NULL)
                    continue;
            }
            if (hr < 0)
                break;
            if (size > 3) {
                PostMessageA(g_hWnd, from == DPID_SYSMSG ? WM_NET_LOBBY_SYSTEM : WM_NET_LOBBY_MESSAGE,
                             (WPARAM)buf, size);
                buf = NULL;
            }
        }
    }
    if (buf != NULL)
        FreeMessage(buf);
    ExitThread(0);
}

// 0x432ca0  WM_NET_LOBBY_SYSTEM
void NetLobbySystemMessage(WPARAM wParam, LPARAM)
{
    BYTE* msg = (BYTE*)wParam;
    if (msg == NULL)
        return;
    // 2.03: no trace here (2.01: Trace("NPSM=%d"))
    switch (*(DWORD*)msg) {
    case DPSYS_CREATEPLAYERORGROUP:  OnCreatePlayer(msg); break;
    case DPSYS_DESTROYPLAYERORGROUP: OnDestroyPlayer(msg); break;
    case DPSYS_HOST:                 BecomeHost(); break;
    }
    FreeMessage(msg);
}

// 0x432d00  WM_NET_LOBBY_MESSAGE: a game message
void NetLobbyMessage(WPARAM wParam, LPARAM lParam)
{
    int* msg = (int*)wParam;
    DWORD size = (DWORD)lParam;
    if (msg == NULL || size <= 3)
        return;
    Trace("NetMsg=%d (%d)", msg[0], size);
    switch (msg[0]) {
    case NET_HOSTSTATE:    RecvHostState(msg, size); break;
    case NET_CLIENTSCREEN: RecvClientScreen(msg, size); break;
    case NET_EJECT:        RecvEject(msg, size); break;
    case NET_HOSTUPDATE:   RecvHostUpdate(msg, size); break;
    case NET_GLOBALTEXT:   RecvGlobalText(msg, size); break;
    default:               Trace("<<<UNKNOWN NETMSG>>>"); break;     // 2.04 (2.03 "***Unknown***")
    case NET_SETTINGS:     RecvSettings(msg, size); break;
    case NET_CHAT:         AddChat(msg, size); break;
    case NET_QUEUE:        RecvTurns(msg, size); break;
    case NET_FIRE:         RecvFire(msg, size); break;
    case NET_TURNDONE:     RecvTurnDone(msg, size); break;
    case NET_QUIP:         RecvQuip(msg, size); break;
    case NET_LOADOUT:      RecvLoadout(msg, size); break;
    case NET_STATUS:       RecvStatus(msg, size); break;
    case NET_NAME:         RecvName(msg, size); break;
    case NET_SUPPLY:       RecvUseSupply(msg, size); break;
    case NET_KILL:         RecvKill(msg, size); break;
    case NET_DAMAGE:       RecvDamage(msg, size); break;
    case NET_MAP:          RecvMap(msg, size); break;
    case NET_OBJECTS:      RecvObjects((BYTE*)msg, size); break;
    }
    FreeMessage(msg);
}

typedef HRESULT (WINAPI* DirectPlayLobbyCreateFn)(LPGUID, IDirectPlayLobbyA**, IUnknown*, LPVOID, DWORD);

// DPLAYX ordinal 4, imported by the original. WIN11: looked up at run time, because the SDK
// has no dplayx.lib; without it the call fails as DirectPlay would.
static HRESULT DirectPlayLobbyCreateA_(LPGUID g, IDirectPlayLobbyA** pp, IUnknown* u, LPVOID d, DWORD n)
{
    static DirectPlayLobbyCreateFn fn;
    if (fn == NULL) {
        HMODULE h = LoadLibraryA("dplayx.dll");
        if (h != NULL)
            fn = (DirectPlayLobbyCreateFn)GetProcAddress(h, "DirectPlayLobbyCreateA");
        if (fn == NULL)
            return E_FAIL;
    }
    return fn(g, pp, u, d, n);
}

// 0x432ec0  build a DirectPlay address and connect the session object with it. QUIRK: the
// address block is not freed after a success.
static bool ConnectAddress(DPCOMPOUNDADDRESSELEMENT* el, DWORD count)
{
    IDirectPlayLobbyA* lobby;
    IDirectPlayLobby2A* lobby2;
    DWORD size;
    if (DirectPlayLobbyCreateA_(NULL, &lobby, NULL, NULL, 0) != 0)
        return false;
    if (lobby->QueryInterface(IID_IDirectPlayLobby2A_, (LPVOID*)&lobby2) != 0) {
        lobby->Release();
        return false;
    }
    lobby->Release();
    if (lobby2->CreateCompoundAddress(el, count, NULL, &size) != DPERR_BUFFERTOOSMALL) {
        lobby2->Release();
        return false;
    }
    void* addr = malloc(size);
    if (addr == NULL) {
        lobby2->Release();
        return false;
    }
    if (lobby2->CreateCompoundAddress(el, count, addr, &size) != 0) {
        lobby2->Release();
        free(addr);
        return false;
    }
    lobby2->Release();
    if (g_lpDP->InitializeConnection(addr, 0) != 0) {
        free(addr);
        return false;
    }
    return true;
}

// 0x432fe0  TCP/IP; an address joins, none hosts. QUIRK: the address's size leaves out
// the terminating 0.
bool NetConnectTcp(char* addr)
{
    DPCOMPOUNDADDRESSELEMENT el[2];
    el[0].guidDataType = DPAID_ServiceProvider_;
    el[0].dwDataSize = sizeof(GUID);
    el[0].lpData = (LPVOID)&DPSPGUID_TCPIP_;
    if (addr != NULL) {
        el[1].guidDataType = DPAID_INet_;
        el[1].dwDataSize = (DWORD)strlen(addr);
        el[1].lpData = addr;
    }
    return ConnectAddress(el, (addr != NULL) + 1);
}

// 0x433080  the modem; a number dials, none answers
bool NetConnectModem(char* phone)
{
    DPCOMPOUNDADDRESSELEMENT el[2];
    el[0].guidDataType = DPAID_ServiceProvider_;
    el[0].dwDataSize = sizeof(GUID);
    el[0].lpData = (LPVOID)&DPSPGUID_MODEM_;
    if (phone != NULL) {
        el[1].guidDataType = DPAID_Phone_;
        el[1].dwDataSize = (DWORD)strlen(phone);
        el[1].lpData = phone;
    }
    return ConnectAddress(el, (phone != NULL) + 1);
}

// 0x433130  the text under the network page's buttons
static Text* s_pNetInfo = new Text(0x13c, 0x96, 0x80, 200, NULL);      // 0x4a08c8

static const char* s_szUnregistered =   // 0x457ccc
    "This unregistered copy of Blast Doors will not fully support Network play. Visit: "
    "www.FFIends.com for information on how to purchase a Registration Key.";
static const char* s_szNoDirectPlay =   // 0x457cd0
    "You need DirectPlay 5.0 to play Network Blast Doors.  Check the 'ReadMe.txt' for more "
    "detailed info on networking.";
static const char* s_szConnName[4] = {  // 0x457cd8  DirectPlay's service providers
    "IPX Connection For DirectPlay", "Internet TCP/IP Connection For DirectPlay",
    "Modem Connection For DirectPlay", "Serial Connection For DirectPlay",
};

// 0x4331b0  the network page (28) as for an unregistered copy: the poll redoes it within a
// second when the key is good
void NetMenuInit(void)
{
    g_bNetRegistered = false;
    Container* page = g_pEntryPage[28];
    page->Clear();
    s_nMenuY = 0x24;
    page->AddChild(g_pEntryBtn[28], 0x13c, 0x24);
    if (g_lpDP != NULL) {
        s_nMenuY += 0x37;
        page->AddChild(g_pEntryBtn[29], 0x13c, s_nMenuY);
        g_pEntryBtn[29]->SetText((char*)"Shareware\n\n");
        g_pEntryBtn[29]->color = g_crWhite;
    }
    page->AddChild(s_pNetInfo);
    s_pNetInfo->color = g_crGreen2;
    s_pNetInfo->SetText((char*)s_szUnregistered);   // 2.03: no longer sets LABEL_CENTRE itself
    s_pNetInfo->x = 0x13c;
    s_pNetInfo->y = s_nMenuY + 0x41;
}

// 0x433280  EnumConnections: a button for each known service provider. TCP/IP also brings
// the Blast Net button.
static BOOL PASCAL EnumConnectionsCb(const GUID*, LPVOID conn, DWORD size, LPCDPNAME name,
                                     DWORD, LPVOID)
{
    for (int i = 0; i < 4; i++) {
        if (strcmp(s_szConnName[i], name->lpszShortNameA) != 0)
            continue;
        if (g_pConn[i] != NULL)
            GlobalFree(g_pConn[i]);
        g_pConn[i] = GlobalAlloc(GMEM_FIXED, size);
        memcpy(g_pConn[i], conn, size);
        if (i == 1) {
            s_nMenuY += 0x37;
            g_pEntryPage[28]->AddChild(g_pEntryBtn[29], 0x13c, s_nMenuY);
            g_pEntryBtn[29]->SetText(NULL);
        }
        s_nMenuY += 0x37;
        g_pEntryPage[28]->AddChild(g_pEntryBtn[30 + i], 0x13c, s_nMenuY);
        return TRUE;
    }
    return TRUE;
}

// 0x433380  page 28: once a second, see whether the registration changed, and rebuild
bool NetMenuPoll(Container* c)
{
    DWORD now = timeGetTime();
    if (now - c->animStart < 1000)
        return false;
    c->animStart = now;
    if (CheckRegkey() == g_bNetRegistered)
        return false;
    g_bNetRegistered = !g_bNetRegistered;
    Trace("Update Connect");
    Container* page = g_pEntryPage[28];
    page->Clear();
    s_nMenuY = 0x24;
    page->AddChild(g_pEntryBtn[28], 0x13c, 0x24);
    if (!g_bNetRegistered) {
        if (g_lpDP != NULL) {
            s_nMenuY += 0x37;
            page->AddChild(g_pEntryBtn[29], 0x13c, s_nMenuY);
            g_pEntryBtn[29]->SetText((char*)"Shareware\n\n");
            g_pEntryBtn[29]->color = g_crWhite;
        }
        page->AddChild(s_pNetInfo);
        s_pNetInfo->color = g_crGreen2;
        s_pNetInfo->SetText((char*)s_szUnregistered);
        s_pNetInfo->x = 0x13c;
        s_pNetInfo->y = s_nMenuY + 0x41;
        return true;
    }
    if (g_lpDP == NULL) {
        page->AddChild(s_pNetInfo);
        s_pNetInfo->color = g_crGreen2;
        s_pNetInfo->SetText((char*)s_szNoDirectPlay);
        s_pNetInfo->x = 0x13c;
        s_pNetInfo->y = s_nMenuY + 0x3c;
        return true;
    }
    g_lpDP->EnumConnections(&g_guidApp, EnumConnectionsCb, g_hWndEntry, 0);
    page->Reset();
    return true;
}

// 0x433520-0x4336a0  the games of page 29
static void SessionClick0(Button*) { SessionJoin(s_guidSession[0]); }  // 0x433520
static void SessionClick1(Button*) { SessionJoin(s_guidSession[1]); }  // 0x433560
static void SessionClick2(Button*) { SessionJoin(s_guidSession[2]); }  // 0x4335a0
static void SessionClick3(Button*) { SessionJoin(s_guidSession[3]); }  // 0x4335e0
static void SessionClick4(Button*) { SessionJoin(s_guidSession[4]); }  // 0x433620
static void SessionClick5(Button*) { SessionJoin(s_guidSession[5]); }  // 0x433660
static void SessionClick6(Button*) { SessionJoin(s_guidSession[6]); }  // 0x4336a0

// 0x4336f0, 0x433780. 2.04: the button picture is cut from 0x118,0x1ea of the plates (2.03:
// 0x240,0x1b8), the same one as the server's game buttons now use.
static Sprite* s_sprSession = new Sprite(&g_lpDDSPlates, 0x118, 0x1ea, 0x7d, 0x37);   // 0x4a0974
static Button* s_pSessionBtn[7] = {     // 0x4a09a8
    new Button(s_sprSession, 0x13b, 0x23,  SessionClick0),
    new Button(s_sprSession, 0x13b, 0x5a,  SessionClick1),
    new Button(s_sprSession, 0x13b, 0x91,  SessionClick2),
    new Button(s_sprSession, 0x13b, 200,   SessionClick3),
    new Button(s_sprSession, 0x13b, 0xff,  SessionClick4),
    new Button(s_sprSession, 0x13b, 0x136, SessionClick5),
    new Button(s_sprSession, 0x13b, 0x16d, SessionClick6),
};

// 0x433980  page 29 is shown: forget the list
void SessionListInit(void)
{
    s_bSessionsDone = true;
    for (int i = 0; i < 7; i++) {
        s_bSessionStale[i] = 1;
        s_pSessionBtn[i]->color = g_crWhite;
        s_pSessionBtn[i]->font = g_hfFixedsys9;
    }
}

static BOOL PASCAL EnumSessionsCb(LPCDPSESSIONDESC2 sd, LPDWORD, DWORD flags, LPVOID);

// 0x4339c0  page 29: when an enumeration has run out, drop the games it did not see and
// start the next one
bool SessionListPoll(Container*)
{
    if (!s_bSessionsDone)
        return false;
    s_bSessionsDone = false;
    for (int i = 0; i < 7; i++) {
        if (s_bSessionStale[i]) {
            s_guidSession[i] = s_guidNull;
            s_pSessionBtn[i]->Detach();
        }
    }
    for (int i = 0; i < 7; i++)
        s_bSessionStale[i] = memcmp(&s_guidSession[i], &s_guidNull, sizeof(GUID)) != 0;
    DPSESSIONDESC2 desc;
    memset(&desc, 0, sizeof desc);
    desc.dwSize = sizeof desc;
    desc.guidApplication = g_guidApp;
    g_lpDP->EnumSessions(&desc, 0, EnumSessionsCb, NULL,
                         DPENUMSESSIONS_AVAILABLE | DPENUMSESSIONS_ASYNC | DPENUMSESSIONS_RETURNSTATUS);
    return true;
}

// 0x433ac0  a game: known, or a button in a free place
static BOOL PASCAL EnumSessionsCb(LPCDPSESSIONDESC2 sd, LPDWORD, DWORD flags, LPVOID)
{
    if (flags & DPESC_TIMEDOUT) {
        s_bSessionsDone = true;
        return FALSE;
    }
    GUID g = sd->guidInstance;
    int i;
    for (i = 0; i < 7; i++)
        if (memcmp(&s_guidSession[i], &g, sizeof g) == 0)
            break;
    if (i == 7) {
        for (i = 0; i < 7; i++)
            if (memcmp(&s_guidSession[i], &s_guidNull, sizeof(GUID)) == 0)
                break;
        if (i == 7)
            return FALSE;
        s_guidSession[i] = sd->guidInstance;
        g_pEntryPage[29]->AddChild(s_pSessionBtn[i]);
        s_pSessionBtn[i]->SetTextCopy(sd->lpszSessionNameA);
    }
    s_bSessionStale[i] = 0;
    return TRUE;
}

// 0x433bd0  host a game. lobby: it was asked for by the Blast Net server.
bool NetCreateSession(char* name, int lobby)
{
    if (g_lpDP == NULL)
        return false;
    DPSESSIONDESC2 desc;
    memset(&desc, 0, sizeof desc);
    desc.dwSize = sizeof desc;
    desc.dwFlags = DPSESSION_KEEPALIVE | DPSESSION_MIGRATEHOST;
    desc.guidApplication = g_guidApp;
    desc.dwMaxPlayers = g_nTanks;
    desc.lpszSessionNameA = name;
    if (g_lpDP->Open(&desc, DPOPEN_CREATE) != 0)
        return false;
    DPNAME pn = { sizeof(DPNAME), 0 };
    pn.lpszShortNameA = g_szOwnerCallsign;
    if (g_lpDP->CreatePlayer((LPDPID)&g_idLocalPlayer, &pn, s_hLobbyEvent[0], NULL, 0, 0) != 0)
        return false;
    g_nLocalTank = 0;
    g_Round.type = (lobby != 0) + 2;
    g_Round.localId = g_idLocalPlayer;
    g_Round.localSlot = 0;
    g_bHost = true;
    ResetNames();
    PlayerJoins(g_idLocalPlayer, g_szOwnerCallsign);
    return true;
}

static BOOL PASCAL FindLobbySessionCb(LPCDPSESSIONDESC2 sd, LPDWORD, DWORD flags, LPVOID);

// 0x433d00  join the "Lobby Session" at the address the server gave
static bool JoinLobbySession(void)
{
    DPSESSIONDESC2 desc;
    memset(&desc, 0, sizeof desc);
    desc.guidApplication = g_guidApp;
    s_guidLobby = s_guidNull;
    desc.dwSize = sizeof desc;
    if (g_lpDP->EnumSessions(&desc, 0, FindLobbySessionCb, NULL, DPENUMSESSIONS_AVAILABLE) != 0)
        return false;
    return JoinSession(s_guidLobby);
}

// 0x433dd0
static BOOL PASCAL FindLobbySessionCb(LPCDPSESSIONDESC2 sd, LPDWORD, DWORD flags, LPVOID)
{
    if (flags & DPESC_TIMEDOUT)
        return FALSE;
    if (StrSame(sd->lpszSessionNameA, "Lobby Session")) {
        s_guidLobby = sd->guidInstance;
        return FALSE;
    }
    return TRUE;
}

// 0x433e30  a game of page 29 was clicked
static void SessionJoin(GUID guid)
{
    if (JoinSession(guid))
        ClientMenu();
}

// 0x433e70
static bool JoinSession(GUID guid)
{
    if (memcmp(&guid, &s_guidNull, sizeof guid) == 0)
        return false;
    DPSESSIONDESC2 desc;
    memset(&desc, 0, sizeof desc);
    desc.guidInstance = guid;
    desc.dwSize = sizeof desc;
    if (g_lpDP->Open(&desc, DPOPEN_JOIN) != 0)
        return false;
    DPNAME pn = { sizeof(DPNAME), 0 };
    pn.lpszShortNameA = g_szOwnerCallsign;
    DPID id;
    if (g_lpDP->CreatePlayer(&id, &pn, s_hLobbyEvent[0], NULL, 0, 0) != 0)
        return false;
    g_idLocalPlayer = id;
    g_bHost = false;
    return true;
}

// ===========================================================================
// The Blast Net server

static DWORD WINAPI ServerThread(LPVOID);

// 0x433f50  connect to the server at g_szBlastNet and say who we are
bool NetOpenServer(void)
{
    Trace("Open Server");
#ifndef BD_ORIGINAL
    if (s_pFactory == NULL)     // WIN11: no DirectPlay
        return false;
#endif
    HRESULT hr = s_pFactory->CreateInstance(NULL, IID_IDirectPlay3A_, (LPVOID*)&s_lpServer);
    if (hr != 0) {
        Trace("NETPLAY ERR=%d", hr);
        return false;
    }
    if ((s_hServerEvent[0] = CreateEventA(NULL, FALSE, FALSE, NULL)) == NULL)
        return false;
    if ((s_hServerEvent[1] = CreateEventA(NULL, FALSE, FALSE, NULL)) == NULL)
        return false;
    s_hServerThread = CreateThread(NULL, 0, ServerThread, NULL, 0, &s_idServerThread);
    if (s_hServerThread == NULL)
        return false;
    // 2.03: the step traces of 2.01 (InitServer, JoinServer, FindServer, Version) are gone
    if (!ConnectServer())
        return false;
    if (!JoinServer())
        return false;
    if (!FindServer())
        return false;
    ServerSendVersion();    // 2.04: the "Open Blast Net-done" trace is gone
    return true;
}

// 0x434020  (2.04: the "Cleanup Server" trace 2.03 added is gone again)
void NetCloseServer(void)
{
    if (s_hServerThread != NULL) {
        SetEvent(s_hServerEvent[1]);
        WaitForSingleObject(s_hServerThread, INFINITE);
        CloseHandle(s_hServerThread);
        s_hServerThread = NULL;
    }
    for (int i = 0; i < 2; i++) {
#ifdef BD_ORIGINAL
        if (s_hLobbyEvent[i] != NULL) {     // QUIRK: tests the session's events
#else
        if (s_hServerEvent[i] != NULL) {    // WIN11: its own (else they leak)
#endif
            CloseHandle(s_hServerEvent[i]);
            s_hServerEvent[i] = NULL;
        }
    }
    if (s_lpServer != NULL) {
        s_lpServer->Release();
        s_lpServer = NULL;
    }
    s_idServer = (DPID)-1;
    s_idServerLocal = (DPID)-1;
}

// 0x4340b0  as LobbyThread, for the server: WM_NET_SERVER_SYSTEM / WM_NET_SERVER_MESSAGE
static DWORD WINAPI ServerThread(LPVOID)
{
    void* buf = NULL;
    DWORD size = 0;
    while (WaitForMultipleObjects(2, s_hServerEvent, FALSE, INFINITE) == WAIT_OBJECT_0) {
        for (;;) {
            DPID from = 0, to = 0;
            HRESULT hr = s_lpServer->Receive(&from, &to, DPRECEIVE_ALL, buf, &size);
            if (hr == DPERR_BUFFERTOOSMALL) {
                if (buf != NULL)
                    FreeMessage(buf);
                buf = GlobalLock(GlobalAlloc(GHND, size));
                if (buf != NULL)
                    continue;
            }
            if (hr < 0)
                break;
            if (size > 3) {
                PostMessageA(g_hWnd, from == DPID_SYSMSG ? WM_NET_SERVER_SYSTEM : WM_NET_SERVER_MESSAGE,
                             (WPARAM)buf, size);
                buf = NULL;
            }
        }
    }
    if (buf != NULL)
        FreeMessage(buf);
    ExitThread(0);
}

// 0x4341d0  WM_NET_SERVER_SYSTEM: ignored
void NetServerSystemMessage(WPARAM wParam, LPARAM)
{
    void* msg = (void*)wParam;
    if (msg == NULL)
        return;
    Trace("BNSM=%d", *(DWORD*)msg);
    FreeMessage(msg);
}

static void ServerListBegin(int n, int mode, char* text);
static void ServerListAdd(int id, char* text);
static void RecvServerClose(void);
static void RecvServerChat(char* text);
static void RecvRankList(int* msg, int size);

// 0x434210  WM_NET_SERVER_MESSAGE
void NetServerMessage(WPARAM wParam, LPARAM lParam)
{
    int* msg = (int*)wParam;
    DWORD size = (DWORD)lParam;
    if (msg == NULL || size <= 3)
        return;
    Trace("serverMsg = %d <%d>", msg[0], size);
    switch (msg[0]) {
    case SRV_TEXT:
        if (size > 4)
            ShowMessageModal((char*)(msg + 1));
        break;
    case SRV_CLOSE:                 // 2.03; 2.04 shows the text that comes with it
        RecvServerClose();
        if (size > 4)
            ShowMessageModal((char*)(msg + 1));
        break;
    case SRV_CHATLINE:              // 2.03
        if (size > 4)
            RecvServerChat((char*)(msg + 1));
        break;
    case SRV_RANKLIST:              // 2.03
        if (size > 4)
            RecvRankList(msg + 1, (int)size - 4);
        break;
    case SRV_LISTBEGIN:
        if (size > 0xc)
            ServerListBegin(msg[1], msg[2], (char*)(msg + 3));
        break;
    case SRV_LISTITEM:
        if (size > 8)
            ServerListAdd(msg[1], (char*)(msg + 2));
        break;
    case SRV_JOIN:
        if (size > 4)
            NetLobbyJoin((char*)(msg + 1));
        break;
    }
    FreeMessage(msg);
}

// 0x434360  the server's object over TCP/IP to g_szBlastNet. QUIRK: a failed malloc keeps
// the lobby object; the address block is not freed after a success.
static bool ConnectServer(void)
{
    IDirectPlayLobbyA* lobby;
    IDirectPlayLobby2A* lobby2;
    DWORD size;
    if (DirectPlayLobbyCreateA_(NULL, &lobby, NULL, NULL, 0) != 0)
        return false;
    HRESULT hr = lobby->QueryInterface(IID_IDirectPlayLobby2A_, (LPVOID*)&lobby2);
    lobby->Release();
    if (hr != 0)
        return false;
    DPCOMPOUNDADDRESSELEMENT el[2];
    el[0].guidDataType = DPAID_ServiceProvider_;
    el[0].dwDataSize = sizeof(GUID);
    el[0].lpData = (LPVOID)&DPSPGUID_TCPIP_;
    el[1].guidDataType = DPAID_INet_;
    el[1].dwDataSize = (DWORD)strlen(g_szBlastNet);
    el[1].lpData = g_szBlastNet;
    if (lobby2->CreateCompoundAddress(el, 2, NULL, &size) != DPERR_BUFFERTOOSMALL) {
        lobby2->Release();
        return false;
    }
    void* addr = malloc(size);
    if (addr == NULL)
        return false;
    hr = lobby2->CreateCompoundAddress(el, 2, addr, &size);
    if (hr == 0)
        hr = s_lpServer->InitializeConnection(addr, 0);
    lobby2->Release();
    if (hr != 0) {
        free(addr);
        return false;
    }
    return true;
}

static BOOL PASCAL FindServerSessionCb(LPCDPSESSIONDESC2 sd, LPDWORD, DWORD flags, LPVOID);

// 0x4344d0  find the server's session and join it with our callsign
static bool JoinServer(void)
{
    DPSESSIONDESC2 desc;
    memset(&desc, 0, sizeof desc);
    desc.guidApplication = s_guidBlastNet;
    s_guidServer = s_guidNull;
    desc.dwSize = sizeof desc;
    if (s_lpServer->EnumSessions(&desc, 0, FindServerSessionCb, g_hWnd,
                                 DPENUMSESSIONS_AVAILABLE | DPENUMSESSIONS_RETURNSTATUS) != 0)
        return false;
    if (memcmp(&s_guidServer, &s_guidNull, sizeof(GUID)) == 0)
        return false;
    memset(&desc, 0, sizeof desc);
    desc.guidInstance = s_guidServer;
    desc.dwSize = sizeof desc;
    if (s_lpServer->Open(&desc, DPOPEN_JOIN) != 0)
        return false;
    DPNAME pn = { sizeof(DPNAME), 0 };
    pn.lpszShortNameA = g_szOwnerCallsign;
    s_idServerLocal = (DPID)-1;
    return s_lpServer->CreatePlayer(&s_idServerLocal, &pn, s_hServerEvent[0], NULL, 0, 0) == 0;
}

// 0x434640  the first session found
static BOOL PASCAL FindServerSessionCb(LPCDPSESSIONDESC2 sd, LPDWORD, DWORD flags, LPVOID)
{
    if (!(flags & DPESC_TIMEDOUT))
        s_guidServer = sd->guidInstance;
    return FALSE;
}

static BOOL PASCAL FindServerPlayerCb(DPID id, DWORD type, LPCDPNAME, DWORD flags, LPVOID);

// 0x434680  the server's player in that session. QUIRK: g_guidApp is passed as the session
// instance (DirectPlay ignores it without DPENUMPLAYERS_SESSION).
static bool FindServer(void)
{
    s_idServer = (DPID)-1;
    s_lpServer->EnumPlayers(&g_guidApp, FindServerPlayerCb, NULL, DPENUMPLAYERS_SERVERPLAYER);
    return s_idServer != (DPID)-1;
}

// 0x4346c0
static BOOL PASCAL FindServerPlayerCb(DPID id, DWORD type, LPCDPNAME, DWORD flags, LPVOID)
{
    if (type == DPPLAYERTYPE_PLAYER && (flags & DPENUMPLAYERS_SERVERPLAYER)) {
        s_idServer = id;
        return FALSE;
    }
    return TRUE;
}

// 0x4346f0  the game's version, the registration key and (2.03) the callsign. 2.03 copies
// each with StrCopyN, so only 19 characters of the 20-character key go (the last is a dash).
static void ServerSendVersion(void)
{
    struct { int type, version; char key[20]; char callsign[20]; BYTE pad[0xd0]; } msg;
    msg.type = SRV_VERSION;
    msg.version = s_nVersion;
    StrCopyN(msg.key, g_szOwnerRegkey, 0x14);
    StrCopyN(msg.callsign, g_szOwnerCallsign, 0x14);
    s_lpServer->Send(s_idServerLocal, s_idServer, DPSEND_GUARANTEED, &msg, 0x30);
}

// 0x434760  a game of the list was picked: wait up to 20 s for the server's answer (2.01
// only waited for lists of games to join).
static void ServerPick(int i)
{
    if (i < 0 || i >= s_nServerGames) {
        PlayBoing();
        return;
    }
    SetCursor(g_hCurWait);
    g_dwEntryBusyUntil = GetTickCount() + 20000;
    int msg[64];
    msg[0] = SRV_PICK;
    msg[1] = s_pidServerGame[i];
    s_lpServer->Send(s_idServerLocal, s_idServer, DPSEND_GUARANTEED, msg, 8);
}

// 0x4347f0  ask for the list again
static void ServerSendList(void)
{
    int msg[64];
    msg[0] = SRV_LIST;
    s_lpServer->Send(s_idServerLocal, s_idServer, DPSEND_GUARANTEED, msg, 4);
}

// 0x434830  offer a game, named as HostClick names one. 2.03 always sends it (2.01 only while
// the server listed games to join).
bool NetServerHost(void)
{
    struct { int type, tanks; char name[0xf8]; } msg;
    msg.type = SRV_HOST;
    msg.tanks = g_nTanks;
    sprintf(msg.name, "%s's %s", g_szOwnerCallsign, g_szPlaces[(bd_rand() & 0x7fffffff) % 12]);
    return s_lpServer->Send(s_idServerLocal, s_idServer, DPSEND_GUARANTEED, &msg,
                            (DWORD)strlen(msg.name) + 1 + 8) == 0;
}

// 0x4348c0  we host the game now
static void ServerSendHost(void)
{
    int msg[64];
    msg[0] = SRV_ISHOST;
    s_lpServer->Send(s_idServerLocal, s_idServer, DPSEND_GUARANTEED, msg, 4);
}

// 0x434900
static void ServerSendMaxPlayers(int n)
{
    int msg[2] = { SRV_MAXPLAYERS, n };
    s_lpServer->Send(s_idServerLocal, s_idServer, DPSEND_GUARANTEED, msg, 8);
}

// 0x434950  (2.03) the round is over (the results screen opens): the host of a game that came
// through Blast Net sends the server { SRV_SCORES, count, count records of { DirectPlay id,
// dead flag, kills, round score } }, for its rankings.
// 2.04: the g_bLobby test is new (2.03 tested only g_bHost, which is also 1 without any
// network, and called the NULL server object at every single-player or hot-seat round end);
// the count is new, and the round score from the results screen (damage + survival bonus +
// kill bonus) replaces the damage.
void NetReportResults(void)
{
    struct { int type, count; int rec[8][4]; } msg;
    if (!g_bHost || !g_bLobby)
        return;
    msg.type = SRV_SCORES;
    int n = 0;
    for (int i = 0; i < g_nTanks; i++) {
        if (g_Round.slotId[i] == -1)
            continue;
        Tank* t = GetTank(i);
        msg.rec[n][0] = g_Round.slotId[i];
        msg.rec[n][1] = !(t->flags & TANK_ALIVE);
        msg.rec[n][2] = t->kills;
        msg.rec[n][3] = g_nRoundTotal[i];
        n++;
    }
    msg.count = n;
#ifndef BD_ORIGINAL
    if (s_lpServer == NULL)     // WIN11: kept from 2.03 (a lost server leaves g_bLobby set)
        return;
#endif
    s_lpServer->Send(s_idServerLocal, s_idServer, DPSEND_GUARANTEED, &msg, n * 0x10 + 8);
}

// 0x434a10  (2.04) a Blast Net game was hosted or joined: our DirectPlay id in it goes to the
// server, which can then match the ids of NetReportResults to its players
static void ServerSendPlayerId(void)
{
    int msg[64];
    if (!g_bLobby)
        return;
    msg[0] = SRV_PLAYERID;
    msg[1] = (int)g_idLocalPlayer;
#ifndef BD_ORIGINAL
    if (s_lpServer == NULL)     // WIN11: no server (the original does not test)
        return;
#endif
    s_lpServer->Send(s_idServerLocal, s_idServer, DPSEND_GUARANTEED, msg, 8);
}

// 0x434a60  (2.03) the chat region's input line (g_szChatIn) to the server, which sends it
// back to everybody in the region as SRV_CHATLINE; the line is cleared.
void ServerSendChat(void)
{
    struct { int type; char text[0xfc]; } msg;
    if (g_szChatIn[0] == 0)
        return;
    msg.type = SRV_CHAT;
    int n = StrCopyN(msg.text, g_szChatIn, 0xfc);
    g_szChatIn[0] = 0;
    SERVER_CHAT_EDIT->dirty = 1;
#ifndef BD_ORIGINAL
    if (s_lpServer == NULL)     // WIN11: no server (the original does not test)
        return;
#endif
    s_lpServer->Send(s_idServerLocal, s_idServer, DPSEND_GUARANTEED, &msg, n + 5);
}

// 0x434ad0  (2.03) ask for a ranking list: 0 players in the chat region, 1-4 most kills
// today/week/month/year, 5-8 top score today/week/month/year (headings at 0x4569f8).
// 2.04 also lets 9 through, whose heading is "Waiting For Server..."
void ServerAskRanking(int list)
{
    int msg[64];
    if (list < 0 || list >= 10)
        return;
    msg[0] = SRV_RANKING;
    msg[1] = list;
#ifndef BD_ORIGINAL
    if (s_lpServer == NULL)     // WIN11: no server (the original does not test)
        return;
#endif
    s_lpServer->Send(s_idServerLocal, s_idServer, DPSEND_GUARANTEED, msg, 8);
}

// 0x434b20  room for n games
static void ServerListAlloc(int n)
{
    ServerListFree();
    s_pidServerGame = (int*)malloc(n * 4);
    s_ppszServerGame = (char**)malloc(n * 4);
    if (s_pidServerGame == NULL || s_ppszServerGame == NULL) {
        ServerListFree();
        return;
    }
    s_nServerRoom = n;
    s_nServerGames = 0;
    memset(s_pidServerGame, 0, n * 4);
    memset(s_ppszServerGame, 0, n * 4);
}

// 0x434bb0
static void ServerListFree(void)
{
    if (s_szServerText != NULL) {
        free(s_szServerText);
        s_szServerText = NULL;
    }
    if (s_ppszServerGame != NULL) {
        for (int i = 0; i < s_nServerRoom; i++)
            if (s_ppszServerGame[i] != NULL)
                free(s_ppszServerGame[i]);
        free(s_ppszServerGame);
        s_ppszServerGame = NULL;
    }
    if (s_pidServerGame != NULL) {
        free(s_pidServerGame);
        s_pidServerGame = NULL;
    }
    s_nServerRoom = 0;
    s_nServerGames = 0;
}

// 0x434c40  a new list: its size, kind and heading
static void ServerListBegin(int n, int mode, char* text)
{
    ServerListAlloc(n);
    s_szServerText = StrDup(text);
    s_bServerDirty = true;
    s_bServerRefresh = mode != 0;
    g_dwEntryBusyUntil = 0;
}

// 0x434c80
static void ServerListAdd(int id, char* text)
{
    if (s_nServerGames < s_nServerRoom) {
        s_pidServerGame[s_nServerGames] = id;
        s_ppszServerGame[s_nServerGames] = StrDup(text);
        s_nServerGames++;
        s_bServerDirty = true;
    }
}

// 0x434cd0  (2.03) SRV_CLOSE: the server closes our game session; on the set-up screen
// back to the main menu
static void RecvServerClose(void)
{
    NetClose();
    if (g_nScreenMode == SCREEN_ENTRY)
        InitPages(true);
}

// 0x434cf0  (2.03) SRV_CHATLINE: a line for the chat region's log, on top
// QUIRK: the line is used as the format of StrInsertf, so a '%' in it is a conversion.
static void RecvServerChat(char* text)
{
    char line[256];
    if (text == NULL || *text == 0)
        return;
    int n = StrCopyN(line, text, 0x100);
    if (n > 0xfe)
        n = 0xfe;
    line[n] = '\n';
    line[n + 1] = 0;
#ifdef BD_ORIGINAL
    StrInsertf(g_szChat, 0x400, line);
#else
    StrInsertf(g_szChat, 0x400, "%s", line);    // WIN11: a '%' from the network is not a format
#endif
    SERVER_CHAT_LOG->dirty = 1;
}

// 0x434d70  (2.03) SRV_RANKLIST: { list, count, count records of 0x1c bytes: int value,
// int number, char name[20] }. 2.04 reads the name from record+8 (2.03 read it from +4, over
// the number, which it took from the name's first 4 bytes).
// QUIRK: the heading becomes 10 (past the table) while the size is checked, and stays so for a
// short list. QUIRK: the count is not checked against the 20 entries (WIN11: bounded).
// QUIRK (2.04): the list is no longer marked for redrawing (2.03 set RANK_PAGE dirty).
static void RecvRankList(int* msg, int size)
{
    if (size < 8)
        return;
    g_nRankMode = 10;
    int n = msg[1];
    if (n * 0x1c + 8 > size)
        return;
    g_nRankMode = msg[0];
    g_nRanks = n;
#ifndef BD_ORIGINAL
    if (n > 20)
        n = g_nRanks = 20;
#endif
    BYTE* rec = (BYTE*)(msg + 2);
    for (int i = 0; i < n; i++, rec += 0x1c) {
        g_nRankValue[i] = *(int*)rec;
        g_nRankNumber[i] = *(int*)(rec + 4);
        memcpy(g_szRankName[i], rec + 8, 20);
    }
}

static void RefreshClick(Button*)  { ServerSendList(); }                       // 0x434e20
static void PrevPageClick(Button*) { s_bServerDirty = true; s_nServerPage--; }  // 0x434e30
static void NextPageClick(Button*) { s_bServerDirty = true; s_nServerPage++; }  // 0x434e50

// 0x434e80, 0x434f10  the heading, and "page/pages"
static Text* s_pServerInfo = new Text(0x13c, 0x23, 0x80, 0x4b, NULL);      // 0x4a0a58
static Text* s_pServerPage = new Text(0x15f, 0x16d, 0x3a, 0x19, NULL);     // 0x4a0a00

static void GameClick0(Button*) { ServerPick(s_nServerPage * 5); }       // 0x434f90
static void GameClick1(Button*) { ServerPick(s_nServerPage * 5 + 1); }   // 0x434fb0
static void GameClick2(Button*) { ServerPick(s_nServerPage * 5 + 2); }   // 0x434fd0
static void GameClick3(Button*) { ServerPick(s_nServerPage * 5 + 3); }   // 0x434ff0
static void GameClick4(Button*) { ServerPick(s_nServerPage * 5 + 4); }   // 0x435010

// 0x435040, 0x4350d0, 0x435260, 0x435320, 0x4353e0. 2.04: the game buttons use the session
// buttons' picture (0x118,0x1ea, 0x7d wide; 2.03: 0x398,0, 0x82 wide) and sit at x 0x13c
// (2.03: 0x13b), in line with the other buttons of the page.
static Sprite* s_sprServerGame = new Sprite(&g_lpDDSPlates, 0x118, 0x1ea, 0x7d, 0x37);   // 0x4a0a5c
static Button* s_pServerBtn[5] = {      // 0x4a0c68
    new Button(s_sprServerGame, 0x13c, 0x50, GameClick0),
    new Button(s_sprServerGame, 0x13c, 0x87, GameClick1),
    new Button(s_sprServerGame, 0x13c, 0xbe, GameClick2),
    new Button(s_sprServerGame, 0x13c, 0xf5, GameClick3),
    new Button(s_sprServerGame, 0x13c, 300,  GameClick4),
};
static Button* s_pRefreshBtn = new Button(new Sprite(&g_lpDDSPlates, 0x3d9, 0x37, 0x41, 0x1e), RefreshClick);   // 0x4a09f8
static Button* s_pPrevBtn = new Button(new Sprite(&g_lpDDSPlates, 0x398, 0x55, 0x23, 0x23), PrevPageClick);     // 0x4a0a04
static Button* s_pNextBtn = new Button(new Sprite(&g_lpDDSPlates, 0x3bb, 0x55, 0x23, 0x23), NextPageClick);     // 0x4a09fc

static const char* s_szServerWait = "Waiting for Blast Net Server to Respond.";   // 0x457f80

// 0x435490  the server's page (31) is shown (2.04: no "Prepare Server" trace)
void ServerMenuInit(void)
{
    g_pEntryPage[31]->Clear();
    for (int i = 0; i < 5; i++) {
        s_pServerBtn[i]->font = g_hfFixedsys9;
        s_pServerBtn[i]->color = g_crWhite;
    }
    s_pServerInfo->color = g_crGreen2;
    s_pServerInfo->font = g_hfFixedsys9;      // 2.03: no LABEL_CENTRE set here any more
    s_pServerPage->color = g_crGreen2;
    s_pServerPage->font = g_hfFixedsys9;
    s_bServerDirty = true;
    s_nServerPage = 0;
}

// 0x435510  page 31: rebuild after a change. 2.03: a list with a Refresh button (kind not 0)
// shows page 19's buttons, any other page 20's (2.01: kind 2, games to join, showed page 20).
bool ServerListPoll(Container*)
{
    char buf[32];
    if (!s_bServerDirty)
        return false;
    s_bServerDirty = false;     // 2.04: no "Update Server" trace
    Container* page = g_pEntryPage[31];
    page->Clear();
    page->AddChild(s_pServerInfo);
    s_pServerInfo->SetText(s_szServerText != NULL ? s_szServerText : (char*)s_szServerWait);
    if (s_nServerGames > 5) {
        page->AddChild(s_pServerPage);
        sprintf(buf, "%d/%d", s_nServerPage + 1, (s_nServerGames + 4) / 5);
        s_pServerPage->SetTextCopy(buf);
    }
    if (s_nServerGames <= s_nServerPage * 5)
        s_nServerPage = 0;
    for (int i = 0; i < 5; i++) {
        if (s_nServerGames <= i + s_nServerPage * 5)
            break;
        page->AddChild(s_pServerBtn[i]);
        s_pServerBtn[i]->SetTextCopy(s_ppszServerGame[i + s_nServerPage * 5]);
    }
    if (s_nServerPage > 0)
        page->AddChild(s_pPrevBtn, 0x13c, 0x163);
    if (s_nServerPage < (s_nServerGames - 1) / 5)
        page->AddChild(s_pNextBtn, 0x199, 0x163);
    if (s_bServerRefresh) {
        page->AddChild(s_pRefreshBtn, 0x156, 0x19a);
        EntrySetPage(19);
        return true;
    }
    EntrySetPage(20);
    return true;
}
