// entry.cpp - the entry screen of Blast Doors (original module 0x4200d0-0x42694f): the main
// menu, the game set-up pages, the network connection pages, the player slots, the chat and
// (new in 2.03) the Blast Net "Online Demolition League" page with its rankings and chat region.
//
// The screen is one root container (s_pEntry) holding 41 "pages" (g_pEntryPage; 36 in 2.01).
// A page is a container with a picture cut from Art/entry.bmp, Art/plates.bmp or (new in 2.03)
// Art/netplay.bmp; every page belongs to one of 8 screen areas (s_nPageGroup) and EntrySetPage
// shows a page in place of the one its area had. The menus below are sequences of EntrySetPage
// calls.
//
// All the widgets are static initialisers, defined here in the original's order. Their
// constructors capture sprite pointers, so the sprites come first. Sprite surfaces are held by
// address and loaded when the screen opens (ShowEntryScreen).

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "blast.h"
#include "widget.h"
#include "sound.h"
#include "dplay.h"
#include "net.h"

// ---------------------------------------------------------------------------
// Static initialisers 0x4200d0-0x4201cf

TurnQueue g_Turns;                  // 0x49e970  (0x4200d0: inline constructor -> Reset)

// 0x4200f0  game settings (the set-up page edits them)
int g_nTanks      = 4;              // 0x49e800  tanks in the game, 2-8
int g_nHumans     = 1;              // 0x49e804  of which human
int g_nStartCash  = 5000;           // 0x49e808
int g_nGravity    = 10;             // 0x49e80c  1-21
int g_nRadLimit   = 600;            // 0x49e810  75-600
int g_nMaxPlayers = 4;              // 0x49e814  network players, 2-tanks
int g_nEdge       = 4;              // 0x49e818  EDGE_*: Void, Rock, Bounce, Wrap, Random
int g_nRounds     = 10;             // 0x49e81c  -1: unlimited
int g_nBrains     = 2;              // 0x49e820  computer skill: Mouse, Cat, Pig, Human, Computer
int g_nTeams      = 2;              // 0x49e824  Comp++, Comp, Even, Human, Human++

// 0x420160  the round state; NewGame (0x412c10) resets it the same way
RoundState g_Round = {
    0, 0, 0, 0, 0, 0, 0, 0,
    { 1, 1, 1, 1, 1, 1, 1, 1 },
    { -1, -1, -1, -1, -1, -1, -1, -1 },
    -1,
    { -1, -1, -1, -1, -1, -1, -1, -1 },
};

int         g_nLocalTank;           // 0x49e9cc  the tank of this computer's player
int         g_nScreenMode;          // 0x49e9d0  SCREEN_*
bool        g_bNetRegistered;       // 0x49e9d4  the network game is the full version (net.cpp)
const char* g_szAiNames[8] = {      // 0x4557c0  computer players' names
    "Ai Gene", "ai Bert", "ai Eddy", "ai Phil", "ai Sam", "ai Tor", "ai Hank", "ai Fred",
};

// ---------------------------------------------------------------------------
// Globals

IDirectDrawSurface* g_lpDDSPlates;   // 0x49e828  Art/plates.bmp: the set-up pages
static char       s_szSlotName[8][0x14];    // 0x49e830  2.03: the slot name fields' own buffers
static IDirectDrawSurface* s_lpDDSEntry;    // 0x49e8d0  Art/entry.bmp: the menu screen
HWND       g_hWndEntry;              // 0x49e960  the window, saved by EntryWndProc
static IDirectDrawSurface* s_lpDDSNetplay;  // 0x49e968  Art/netplay.bmp (new in 2.03)
static Container* s_pEntry;                 // 0x49e9c8  the root container
DWORD             g_dwEntryBusyUntil;       // 0x49e9d8  wait cursor until this tick
static int        s_nShownTanks;            // 0x49e9dc  slots shown by SlotsPoll
static int        s_nPageOf[7];             // 0x49eaa0  the page each area shows; 0x29 none
char              g_szChat[0x400];          // 0x49eac0  the chat log
char              g_szChatIn[0x80];         // 0x49ef78  the line being typed
static char       s_szInfo[0x400];          // 0x49eff8  session / player information
static char       s_szGravityText[8];       // 0x49f3f8  "%100" (gravity in per cent)
static char       s_szTcpAddr[0x40];        // 0x49f400
static char       s_szPhone[0x40];          // 0x49f440
static int        s_nRankScore;             // 0x49f480  league list: 0 most kills, 1 top score
static int        s_nRankPeriod;            // 0x49f484  0 today, 1 week, 2 month, 3 year
static const char* s_pszVersion = "Network v2.03";      // 0x455fa8
static int        s_nRoundsIdx = 2;         // 0x455fac  index into s_nRoundsTable

static const int   s_nRoundsTable[8] = { 1, 5, 10, 25, 50, 100, 250, -1 };     // 0x455fb0
static const char* s_szEdgeNames[5]  = { "Void", "Rock", "Bounce", "Wrap", "Random" };     // 0x455fd0
static const char* s_szBrainNames[5] = { "Mouse", "Cat", "Pig", "Human", "Computer" };    // 0x455fe8
static const char* s_szTeamNames[5]  = { "Comp++", "Comp", "Even", "Human", "Human++" };  // 0x456000
const char* g_szPlaces[12] = {       // 0x456200  "<callsign>'s <place>" names a session
    "Kingdom", "Territory", "Arena", "House", "Station", "Square",
    "Circle", "Campground", "Barroom", "Desktop", "Court", "Stadium",
};
// 0x4562d8  the league list's headings (g_nRankMode, net.cpp)
static const char* s_szRankHeadings[10] = {
    "---Players In Chat Region",
    "---Most Kills Today", "---Most Kills This Week", "---Most Kills This Month", "---Most Kills This Year",
    "---Top Score Today", "---Top Score This Week", "---Top Score This Month", "---Top Score This Year",
    "Waiting For Server...",
};

#define NPAGES 41

extern Container* g_pEntryPage[NPAGES];     // 0x49f638  defined with the pages below
static void BuildEntry(void);               // 0x4218c0
void InitPages(bool keep);                  // 0x4223e0  (net.cpp too)
static void SetupMenu(void);                // 0x422430
static void NetMenu(void);                  // 0x422470
static void SlotsMenu(void);                // 0x4224c0
static void ProtocolMenu(void);             // 0x422510
static void ChatMenu(void);                 // 0x422600
static void ConnectMenu(void);              // 0x422740
static int  SetSlotHuman(int slot, int v);  // 0x421830
static void InitSlotNames(void);            // 0x4216c0

// ===========================================================================
// The screen

// 0x4201d0
bool ShowEntryScreen(void)
{
    SetScreenMode(SCREEN_ENTRY);
    NewGame();
    s_lpDDSEntry = LoadBitmapFile("Art/entry.bmp");
    g_lpDDSPlates = LoadBitmapFile("Art/plates.bmp");
    s_lpDDSNetplay = LoadBitmapFile("Art/netplay.bmp");
    DrawVersion();
    BuildEntry();
    FadeOut(800);
    g_lpDDSBack->Blt(&g_rcScreen, s_lpDDSEntry, &g_rcScreen, DDBLT_WAIT, NULL);
    s_pEntry->Redraw(2);
    PresentScreen();
    s_pEntry->Redraw(2);
    FadeIn(800);
    SetTimer(g_hWnd, 1, 50, NULL);          // redraw
    SetTimer(g_hWnd, 2, 1000, NULL);        // distant battle noises
    return true;
}

// 0x4202b0
// QUIRK: no NULL tests; a missing picture crashes here (as in 2.01 for entry/plates).
void CloseEntryScreen(void)
{
    KillTimer(g_hWnd, 1);
    KillTimer(g_hWnd, 2);
    s_lpDDSEntry->Release();
    g_lpDDSPlates->Release();
    s_lpDDSNetplay->Release();
}

// 0x4202f0  writes the version under the menu, into the picture itself
void DrawVersion(void)
{
    if (s_lpDDSEntry != NULL) {
        HDC hdc;
        s_lpDDSEntry->GetDC(&hdc);
        SelectObject(hdc, g_hfArial15);
        DrawShadowText(hdc, 0x110, 0x1b3, s_pszVersion, g_crWhite, 2);
        s_lpDDSEntry->ReleaseDC(hdc);
    }
}

// 0x420350
LRESULT CALLBACK EntryWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    g_hWndEntry = hWnd;
    switch (msg) {
    case WM_SETCURSOR:
        if (GetTickCount() > g_dwEntryBusyUntil)
            SetCursor(g_hCurArrow);
        else
            SetCursor(g_hCurWait);
        return 0;
    case WM_PAINT:
        ValidateRect(hWnd, NULL);
        return 0;
    case WM_TIMER:
        if (wParam == 1)
            break;
        if (wParam == 2) {
            SetTimer(hWnd, 2, bd_rand() % 8000 + 2000, NULL);
            if ((bd_rand() & 1) == 0)
                g_sndStrike[bd_rand() % 17]->Play(g_nSoundLevel, false);
            else
                g_sndFire[bd_rand() % 17]->Play(g_nSoundLevel, false);
        }
        return 0;
    case WM_CHAR:
        s_pEntry->Key((char)wParam);
        break;
    case WM_MOUSEMOVE:
        s_pEntry->MouseMove(LOWORD(lParam), HIWORD(lParam));
        break;
    case WM_LBUTTONDOWN:
        s_pEntry->LButtonDown(LOWORD(lParam), HIWORD(lParam));
        break;
    case WM_LBUTTONUP:
        s_pEntry->LButtonUp(LOWORD(lParam), HIWORD(lParam));
        break;
    case WM_BD_STORE: {
        // Leave for the store. wParam is subtracted from g_tScreenChange.
        Trace("PREPARE STORE");
        if (g_bNetGame && g_bHost) {
            // close the gaps in the slot list, find the local slot, mark who controls what
            for (int i = 0; i < 8; i++) {
                if (g_Round.slotId[i] != -1) {
                    while (i > 0 && g_Round.slotId[i - 1] == -1) {
                        i--;
                        g_Round.slotId[i] = g_Round.slotId[i + 1];
                        g_Round.slotId[i + 1] = -1;
                    }
                    if (g_Round.slotId[i] == g_Round.localId)
                        g_Round.localSlot = i;
                }
            }
            for (int i = 0; i < 8; i++)
                g_Round.control[i] = (i == g_Round.localSlot) + 1;
        }
        Trace("playerIndex=%d", g_nLocalTank);
        CloseEntryScreen();
        StartRound();
        ShowStore();
        Trace("playerIndex=%d", g_nLocalTank);
        g_tScreenChange -= (int)wParam;
        Trace("PREPARE STORE-done");
        return 0;
    }
    case WM_BD_BATTLE:
        CloseEntryScreen();
        ShowBattle();
        return 0;
    case WM_BD_RESULTS:
        CloseEntryScreen();
        ShowResults();
        return 0;
    default:
        return DefWindowProcA(hWnd, msg, wParam, lParam);
    }
    s_pEntry->Redraw(2);
    PresentScreen();
    return 0;
}

// 0x420650  DirectPlay player enumeration: adds the player's name to s_szInfo
// (2.01 used sprintf with s_szInfo as its own first argument; 2.03 appends with StrCatf)
static BOOL PASCAL EnumPlayersCb(DPID id, DWORD type, LPCDPNAME name, DWORD flags, LPVOID ctx)
{
    if (type != DPPLAYERTYPE_PLAYER)
        return FALSE;
    StrCatf(s_szInfo, 0x400, "   %s\n", name->lpszShortNameA);
    return TRUE;
}

// 0x420690  poll of the host's session page: once a second, the players and the settings
static bool HostInfoPoll(Container* c)
{
    DWORD now = timeGetTime();
    if (now - c->animStart < 1000)
        return false;
    c->animStart = now;
    strcpy(s_szInfo, "Players:\n");
    g_lpDP->EnumPlayers(&g_guidApp, EnumPlayersCb, NULL, 0);
    StrCatf(s_szInfo, 0x400, "\n Humans %d\n Comps %d\n Cash $%d\n",
            g_nHumans, g_nTanks - g_nHumans, g_nStartCash);
    StrCatf(s_szInfo, 0x400, " \n RadLimit %dm\n Gravity %dm/s\n", g_nRadLimit, g_nGravity);
    StrCatf(s_szInfo, 0x400, " \n Edge %s\n Rounds %d\n", s_szEdgeNames[g_nEdge], g_nRounds);
    if (g_nTanks - g_nHumans > 0)
        StrCatf(s_szInfo, 0x400, " Brains %s\n Teams %s\n",
                s_szBrainNames[g_nBrains], s_szTeamNames[g_nTeams]);
    int i;
    for (i = 0; i < 8; i++)
        if (g_Round.slotId[i] == (int)g_idLocalPlayer)
            break;
    g_nLocalTank = i < 8 ? i : -1;
    return true;
}

// 0x4207e0  poll of the joined player's page: the players and the chat log
// QUIRK: the text is rebuilt on every call, not once a second like the network poll.
static bool JoinInfoPoll(Container* c)
{
    DWORD now = timeGetTime();
    if (now - c->animStart >= 1000) {
        NetSendSettings();
        c->animStart = now;
    }
    strcpy(s_szInfo, "Players:\n");
    g_lpDP->EnumPlayers(&g_guidApp, EnumPlayersCb, NULL, 0);
    StrCatf(s_szInfo, 0x400, "========\n%s", g_szChat);
    sprintf(s_szGravityText, "%%%d", g_nGravity * 10);
    return true;
}

// 0x420880-0x4208f0  the human / computer choice of slots 0-7
static int Slot0Select(int v) { return SetSlotHuman(0, v); }   // 0x420880
static int Slot1Select(int v) { return SetSlotHuman(1, v); }   // 0x420890
static int Slot2Select(int v) { return SetSlotHuman(2, v); }   // 0x4208a0
static int Slot3Select(int v) { return SetSlotHuman(3, v); }   // 0x4208b0
static int Slot4Select(int v) { return SetSlotHuman(4, v); }   // 0x4208c0
static int Slot5Select(int v) { return SetSlotHuman(5, v); }   // 0x4208d0
static int Slot6Select(int v) { return SetSlotHuman(6, v); }   // 0x4208e0
static int Slot7Select(int v) { return SetSlotHuman(7, v); }   // 0x4208f0

// ===========================================================================
// Player slots (static initialisers 0x420900-0x4216bf)

static Sprite* s_sprNameBg   = new Sprite(&g_lpDDSPlates, 0x118, 0x221, 0x7a, 0x14);   // 0x49e8d4  (0x420900)
static Sprite* s_sprSlotList = new Sprite(&g_lpDDSPlates, 0x166, 0x1d1, 0x34, 0x1a);   // 0x49e96c  (0x420990)
static Sprite* s_sprBtnHuman = new Sprite(&g_lpDDSPlates, 0x166, 0x1b8, 0x1a, 0x1a);   // 0x49e964  (0x420a20)
static Sprite* s_sprBtnComp  = new Sprite(&g_lpDDSPlates, 0x180, 0x1b8, 0x1a, 0x1a);   // 0x49e95c  (0x420ab0)

// 0x420b50  the two choices of each slot's list
#define SLOT_ITEMS(y) { new Button(s_sprBtnHuman, 0x188, y, NULL), \
                        new Button(s_sprBtnComp, 0x1a2, y, NULL), NULL }
static Widget* s_pSlotItems[8][3] = {       // 0x49e9e0
    SLOT_ITEMS(0x26),  SLOT_ITEMS(0x59),  SLOT_ITEMS(0x8c),  SLOT_ITEMS(0xbf),
    SLOT_ITEMS(0xf2),  SLOT_ITEMS(0x125), SLOT_ITEMS(0x158), SLOT_ITEMS(0x18b),
};
#undef SLOT_ITEMS

// 0x420fb0
static Text* s_pSlotTitle[8] = {            // 0x49ea40
    new Text(0x13c, 0x24,  100, 0x19, (char*)"Player #1"),
    new Text(0x13c, 0x57,  100, 0x19, (char*)"Player #2"),
    new Text(0x13c, 0x8a,  100, 0x19, (char*)"Player #3"),
    new Text(0x13c, 0xbd,  100, 0x19, (char*)"Player #4"),
    new Text(0x13c, 0xf0,  100, 0x19, (char*)"Player #5"),
    new Text(0x13c, 0x123, 100, 0x19, (char*)"Player #6"),
    new Text(0x13c, 0x156, 100, 0x19, (char*)"Player #7"),
    new Text(0x13c, 0x189, 100, 0x19, (char*)"Player #8"),
};

// 0x4211f0  2.03: editable fields on buffers of their own (2.01: labels pointed at the tanks'
// names, centred). QUIRK: what is typed here is never copied back to the tank.
static TextField* s_pSlotName[8] = {        // 0x49ea60
    new TextField(s_sprNameBg, 0x142, 0x41,  s_szSlotName[0], 0x14),
    new TextField(s_sprNameBg, 0x142, 0x74,  s_szSlotName[1], 0x14),
    new TextField(s_sprNameBg, 0x142, 0xa7,  s_szSlotName[2], 0x14),
    new TextField(s_sprNameBg, 0x142, 0xda,  s_szSlotName[3], 0x14),
    new TextField(s_sprNameBg, 0x142, 0x10d, s_szSlotName[4], 0x14),
    new TextField(s_sprNameBg, 0x142, 0x140, s_szSlotName[5], 0x14),
    new TextField(s_sprNameBg, 0x142, 0x173, s_szSlotName[6], 0x14),
    new TextField(s_sprNameBg, 0x142, 0x1a6, s_szSlotName[7], 0x14),
};

// 0x421450  QUIRK: the last two lists sit a pixel above their buttons
static List* s_pSlotList[8] = {             // 0x49ea80
    new List(s_sprSlotList, 0x188, 0x26,  s_pSlotItems[0], Slot0Select),
    new List(s_sprSlotList, 0x188, 0x59,  s_pSlotItems[1], Slot1Select),
    new List(s_sprSlotList, 0x188, 0x8c,  s_pSlotItems[2], Slot2Select),
    new List(s_sprSlotList, 0x188, 0xbf,  s_pSlotItems[3], Slot3Select),
    new List(s_sprSlotList, 0x188, 0xf2,  s_pSlotItems[4], Slot4Select),
    new List(s_sprSlotList, 0x188, 0x125, s_pSlotItems[5], Slot5Select),
    new List(s_sprSlotList, 0x188, 0x157, s_pSlotItems[6], Slot6Select),
    new List(s_sprSlotList, 0x188, 0x18a, s_pSlotItems[7], Slot7Select),
};

// 0x4216c0  slot 0 is this player; the others show their human's name or the AI's name
// (2.03: copied into the fields' buffers; strncpy, so a 20-char name has no NUL)
static void InitSlotNames(void)
{
    Tank* t = GetTank(0);
    t->flags |= TANK_HUMAN;
    strncpy(t->name, g_szOwnerCallsign, 0x14);
    strncpy(s_pSlotName[0]->text, t->name, s_pSlotName[0]->maxLen);
    g_nHumans = 0;
    for (int i = 1; i < 8; i++) {
        t = GetTank(i);
        if (t == NULL)
            continue;
        if ((t->flags & TANK_HUMAN) == 0)
            strncpy(s_pSlotName[i]->text, g_szAiNames[i], s_pSlotName[i]->maxLen);
        else
            strncpy(s_pSlotName[i]->text, t->name, s_pSlotName[i]->maxLen);
    }
}

// 0x421760  poll of the slots page: once a second, rebuild it if the number of tanks changed
static bool SlotsPoll(Container* c)
{
    DWORD now = timeGetTime();
    Trace("HOTSEAT-UPDATE %d/%d", g_nTanks, s_nShownTanks);
    if (now - c->animStart < 1000)
        return false;
    c->animStart = now;
    if (g_nTanks != s_nShownTanks) {
        Container* page = g_pEntryPage[32];
        s_nShownTanks = g_nTanks;
        g_nHumans = 0;
        page->Clear();
        for (int i = 0; i < g_nTanks; i++) {
            s_pSlotTitle[i]->color = g_crWhite;
            page->AddChild(s_pSlotTitle[i]);
            if (i > 0)
                page->AddChild(s_pSlotList[i]);     // slot 0 is always this player
            page->AddChild(s_pSlotName[i]);
        }
    }
    return true;
}

// 0x421830  v: 0 human, 1 computer, < 0 only asks. Returns the slot's choice.
static int SetSlotHuman(int slot, int v)
{
    Tank* t = GetTank(slot);
    if (t == NULL)
        return 0;
    int cur = ~t->flags & TANK_HUMAN;
    if (v >= 0 && v != cur) {
        if (v == 1) {
            t->flags &= ~TANK_HUMAN;
            strncpy(s_pSlotName[slot]->text, g_szAiNames[slot], s_pSlotName[slot]->maxLen);
            return 1;
        }
        t->flags |= TANK_HUMAN;
        strncpy(s_pSlotName[slot]->text, t->name, s_pSlotName[slot]->maxLen);
        cur = v;
    }
    return cur;
}

// ===========================================================================
// Callbacks used by the static initialisers below (defined further down, in address order)

static void NewGameClick(Button*);          // 0x421e90
static void LoadClick(Button*);             // 0x421ea0
static void QuitClick(Button*);             // 0x421ec0
static void LogoClick(Button*);             // 0x421ed0
static void PlayLocalClick(Button*);        // 0x421ef0
static void PlayHostClick(Button*);         // 0x421f20
static void HostClick(Button*);             // 0x421f40
static void JoinClick(Button*);             // 0x421fb0
static void ChatClick(Button*);             // 0x421fd0
static void ConnectClick(Button*);          // 0x421fe0
static void StartClick(Button*);            // 0x421ff0
static void BackClick(Button*);             // 0x422010
static void NetworkClick(Button*);          // 0x422020
static void NetBackClick(Button*);          // 0x422030
static void SessionBackClick(Button*);      // 0x422050
static void HostBackClick(Button*);         // 0x422070
static void JoinedClick(Button*);           // 0x422080
static void NetDoneClick(Button*);          // 0x422090
static void CloseClick(Button*);            // 0x4220b0
static void LeaveLobbyClick(Button*);       // 0x4220c0
static void SlotsClick(Button*);            // 0x422100
static void LobbyClick(Button*);            // 0x422110
static void IpxClick(Button*);              // 0x422170
static void TcpClick(Button*);              // 0x4221a0
static void ModemClick(Button*);            // 0x4221e0
static void SerialClick(Button*);           // 0x422220
static void RankChatClick(Button*);         // 0x422250
static void RankKillsClick(Button*);        // 0x422260
static void RankScoreClick(Button*);        // 0x422280
static void RankTodayClick(Button*);        // 0x4222a0
static void RankWeekClick(Button*);         // 0x4222d0
static void RankMonthClick(Button*);        // 0x422300
static void RankYearClick(Button*);         // 0x422330
static int  EdgeSelect(int v);              // 0x422780
static int  RoundsSelect(int v);            // 0x4227a0
static int  BrainsSelect(int v);            // 0x4227d0
static int  TeamsSelect(int v);             // 0x4227f0
static int  TanksSelect(int v);             // 0x422810
static int  CashSelect(int v);              // 0x422870
static int  RadSelect(int v);               // 0x4228d0
static int  MaxPlayersSelect(int v);        // 0x422930
static int  GravitySelect(int v);           // 0x422970
static int  ServerRankLine(int i, char* out); // 0x4229a0

#define ESPR(x, y, w, h) new Sprite(&s_lpDDSEntry, x, y, w, h)
#define PSPR(x, y, w, h) new Sprite(&g_lpDDSPlates, x, y, w, h)
#define NSPR(x, y, w, h) new Sprite(&s_lpDDSNetplay, x, y, w, h)

// ===========================================================================
// Shared sprites (static initialisers 0x422a70-0x42312f)

static Sprite* s_sprInfo       = PSPR(0x118, 0, 0xa0, 0x1b8);      // 0x49f4bc  the information pages
static Sprite* s_sprBtnTop     = PSPR(0x1ca, 0x13b, 0x7e, 0x37);   // 0x49f4b4  upper menu button
static Sprite* s_sprNetBtnTop  = NSPR(0x1ca, 0x13b, 0x7e, 0x37);   // 0x49f49c
static Sprite* s_sprBtnBottom  = PSPR(0x1ca, 0x176, 0x7e, 0x37);   // 0x49f490  lower menu button
static Sprite* s_sprMenu       = PSPR(0x1b8, 0xdc, 0xa0, 0xdc);    // 0x49f4b0  menu plates
static Sprite* s_sprNetMenu    = NSPR(0x1b8, 0xdc, 0xa0, 0xdc);    // 0x49f4ac
static Sprite* s_sprNetMenu2   = NSPR(0x1b8, 0, 0xa0, 0xdc);       // 0x49f4c8
static Sprite* s_sprNetRow0    = NSPR(0, 0, 0x118, 0x91);          // 0x49f4a4  (never used)
static Sprite* s_sprNetRow1    = NSPR(0, 0x91, 0x118, 100);        // 0x49f4d8  (never used)
static Sprite* s_sprKnobRound  = PSPR(0x196, 0x204, 0x19, 0x19);   // 0x49f4dc  slider knobs
static Sprite* s_sprKnobHorz   = PSPR(0x1b0, 0x204, 0x13, 0xe);    // 0x49f4d4
static Sprite* s_sprKnobVert   = PSPR(0x1b0, 0x212, 0xe, 0x13);    // 0x49f494

// ===========================================================================
// Buttons (0x423140). The menu buttons of entry.bmp, then the buttons of the set-up plates,
// positioned by hand, then (2.03) the network menu and the league page on netplay.bmp.

Button* g_pEntryBtn[NPAGES] = {             // 0x49f4e0
    new Button(ESPR(0x1de, 0x26,  0x7d, 0x36), NewGameClick),                  // 0
    new Button(ESPR(0x1de, 0x67,  0x7d, 0x36), LoadClick),                     // 1
    new Button(ESPR(0x1de, 0xa8,  0x7d, 0x36), NetworkClick),                  // 2
    new Button(ESPR(0x1de, 0x102, 0x7d, 0x36), OptionsClick),                  // 3
    new Button(ESPR(0x1de, 0x143, 0x7d, 0x36), HelpClick),                     // 4  2.03 (2.01: empty F1Pressed)
    new Button(ESPR(0x1de, 0x184, 0x7d, 0x36), QuitClick),                     // 5
    new Button(ESPR(0x146, 0x1a3, 0x6d, 0x1d), LogoClick),                     // 6
    new Button(PSPR(0x1c4, 0xe,   0x88, 0x6e), 0x1d8, 0xfe, LogoClick),        // 7
    new Button(s_sprBtnTop,    0x1de, 0x73, PlayLocalClick),                   // 8
    new Button(s_sprBtnTop,    0x1de, 0x73, PlayHostClick),                    // 9
    new Button(s_sprNetBtnTop, 0x1de, 0x73, HostClick),                        // 10
    new Button(s_sprNetBtnTop, 0x1de, 0x74, JoinClick),                        // 11
    new Button(s_sprBtnTop,    0x1de, 0x73, ChatClick),                        // 12
    new Button(s_sprBtnTop,    0x1de, 0x73, StartClick),                       // 13
    new Button(s_sprBtnTop,    0x1de, 0x73, ConnectClick),                     // 14
    new Button(s_sprBtnTop,    0x1de, 0x73, StartClick),                       // 15
    new Button(s_sprBtnBottom, 0x1de, 0xae, BackClick),                        // 16
    new Button(s_sprBtnBottom, 0x1de, 0xae, NetworkClick),                     // 17
    new Button(s_sprBtnBottom, 0x1de, 0xae, NetBackClick),                     // 18
    new Button(s_sprBtnBottom, 0x1de, 0xae, SessionBackClick),                 // 19
    new Button(s_sprBtnBottom, 0x1de, 0xae, SessionBackClick),                 // 20
    new Button(s_sprBtnBottom, 0x1de, 0xae, CloseClick),                       // 21
    new Button(s_sprBtnBottom, 0x1de, 0xae, HostBackClick),                    // 22
    new Button(s_sprBtnBottom, 0x1de, 0xae, LeaveLobbyClick),                  // 23
    new Button(s_sprBtnBottom, 0x1de, 0xae, JoinedClick),                      // 24
    new Button(s_sprBtnBottom, 0x1de, 0xac, NetDoneClick),                     // 25
    new Button(s_sprBtnBottom, 0x1de, 0xac, CloseClick),                       // 26
    new Button(s_sprBtnBottom, 0x1de, 0xac, LeaveLobbyClick),                  // 27
    new Button(NSPR(600, 0x37,  0x7d, 0x36), SlotsClick),                      // 28
    new Button(NSPR(600, 0x6e,  0x7d, 0x36), LobbyClick),                      // 29
    new Button(NSPR(600, 0xa5,  0x7d, 0x36), IpxClick),                        // 30
    new Button(NSPR(600, 0xdc,  0x7d, 0x36), TcpClick),                        // 31
    new Button(NSPR(600, 0x113, 0x7d, 0x36), ModemClick),                      // 32
    new Button(NSPR(600, 0x14a, 0x7d, 0x36), SerialClick),                     // 33
    new Button(NSPR(0x26, 0x106, 0x3e, 0x17), 0x3a, 0x11a, RankChatClick),     // 34  league page
    new Button(NSPR(0x6c, 0x106, 0x3e, 0x17), 0x80, 0x11a, RankKillsClick),    // 35
    new Button(NSPR(0xb2, 0x106, 0x3e, 0x17), 0xc6, 0x11a, RankScoreClick),    // 36
    new Button(NSPR(0xd,  0x122, 0x3e, 0x17), 0x21, 0x136, RankTodayClick),    // 37
    new Button(NSPR(0x4d, 0x122, 0x3e, 0x17), 0x61, 0x136, RankWeekClick),     // 38
    new Button(NSPR(0x8d, 0x122, 0x3e, 0x17), 0xa1, 0x136, RankMonthClick),    // 39
    new Button(NSPR(0xcd, 0x122, 0x3e, 0x17), 0xe1, 0x136, RankYearClick),     // 40
};

// ===========================================================================
// Set-up choices (static initialisers 0x424100-0x42514f)

static WRect* NewWRect(int x, int y, int w, int h)
{
    WRect* r = new WRect;
    r->x = x; r->y = y; r->w = w; r->h = h;
    return r;
}

// 0x424110  the edge pictures (2.03 moved the first four)
static WRect* s_pEdgeRects[6] = {           // 0x49f588
    NewWRect(0x1d, 199, 0x42, 0x37), NewWRect(0x5f, 199, 0x42, 0x37),
    NewWRect(0xa1, 199, 0x40, 0x37), NewWRect(0xe1, 199, 0x40, 0x37),
    NewWRect(0x9f, 0xaf, 0x83, 0x16), NULL,
};
// 0x424220
static RectList* s_pEdgeList = new RectList(PSPR(8, 0x9a, 0x108, 0x52), 0x1c, 0xae,
                                            s_pEdgeRects, EdgeSelect);     // 0x49f4c0

// 0x4242f0  the rounds digits
static WRect* s_pRoundsRects[9] = {         // 0x49f5a0
    NewWRect(0xac, 0x11f, 0x1a, 0x1a), NewWRect(0xca, 0x11f, 0x1a, 0x1a),
    NewWRect(0xe8, 0x11f, 0x1a, 0x1a), NewWRect(0x106, 0x11f, 0x1a, 0x1a),
    NewWRect(0xac, 0x13b, 0x1a, 0x1a), NewWRect(0xca, 0x13b, 0x1a, 0x1a),
    NewWRect(0xe8, 0x13b, 0x1a, 0x1a), NewWRect(0x106, 0x13b, 0x1a, 0x1a), NULL,
};
// 0x424460
static RectList* s_pRoundsList = new RectList(PSPR(0x98, 0x10b, 0x78, 0x3c), 0xac, 0x11f,
                                              s_pRoundsRects, RoundsSelect);   // 0x49f4c4

// 0x424530
static Widget* s_pBrainsItems[6] = {        // 0x49f5c8
    new Button(PSPR(0x118, 0x1b8, 0x1a, 0x1a), 0x88,  0x188, NULL),
    new Button(PSPR(0x132, 0x1b8, 0x1a, 0x1a), 0xa6,  0x188, NULL),
    new Button(PSPR(0x14c, 0x1b8, 0x1a, 0x1a), 0xc4,  0x188, NULL),
    new Button(PSPR(0x166, 0x1b8, 0x1a, 0x1a), 0xe2,  0x188, NULL),
    new Button(PSPR(0x180, 0x1b8, 0x1a, 0x1a), 0x100, 0x188, NULL),
    NULL,
};
// 0x424800
static List* s_pBrainsList = new List(PSPR(0x74, 0x174, 0x92, 0x1a), 0x88, 0x188,
                                      s_pBrainsItems, BrainsSelect);      // 0x49f48c

// 0x4248d0
static Widget* s_pTeamsItems[6] = {         // 0x49f5e0
    new Button(PSPR(0x19a, 0x1b8, 0x1a, 0x1a), 0x88,  0x1a6, NULL),
    new Button(PSPR(0x1b4, 0x1b8, 0x1a, 0x1a), 0xa6,  0x1a6, NULL),
    new Button(PSPR(0x1ce, 0x1b8, 0x1a, 0x1a), 0xc4,  0x1a6, NULL),
    new Button(PSPR(0x1e8, 0x1b8, 0x1a, 0x1a), 0xe2,  0x1a6, NULL),
    new Button(PSPR(0x202, 0x1b8, 0x1a, 0x1a), 0x100, 0x1a6, NULL),
    NULL,
};
// 0x424ba0  QUIRK: the list keeps 2.01's place (0x85, 0x1a8) while 2.03 moved its items to
// (0x88.., 0x1a6); the brains list was moved with its items.
static List* s_pTeamsList = new List(PSPR(0x71, 0x194, 0x92, 0x1a), 0x85, 0x1a8,
                                     s_pTeamsItems, TeamsSelect);         // 0x49f4cc

static Slider* s_pTanksSlider = new Slider(PSPR(0x2c, 0x1d, 0xbd, 0x19), 0x40, 0x31,
                                           s_sprKnobRound, TanksSelect, 7);        // 0x49f498  (0x424c70)
static Slider* s_pCashSlider  = new Slider(PSPR(2, 0x5d, 0x10e, 0x19), 0x16, 0x71,
                                           s_sprKnobRound, CashSelect, 10);        // 0x49f488  (0x424d40)
static Slider* s_pRadSlider   = new Slider(NSPR(0x124, 0x48, 0x1e, 0x78), 0x138, 0x5c,
                                           s_sprKnobHorz, RadSelect, 8);           // 0x49f4a8  (0x424e10)
static Slider* s_pMaxPlayersSlider = new Slider(NSPR(0x16f, 0x47, 0x1e, 0x69), 0x183, 0x5b,
                                           s_sprKnobHorz, MaxPlayersSelect, 7);    // 0x49f4b8  (0x424ee0)
static Slider* s_pGravitySlider = new Slider(NSPR(300, 0xe6, 0x7e, 0x19), 0x140, 0xfa,
                                           s_sprKnobVert, GravitySelect, 0x15);    // 0x49f4a0  (0x424fb0)

// 0x425080  the league page's rankings list (new in 2.03)
static ScrollList* s_pRankList = new ScrollList(NSPR(0xc, 0x152, 0x101, 0x5e), 0x20, 0x166,
                                                ServerRankLine, NULL);       // 0x49f4d0

// ===========================================================================
// Texts (0x425150) and edit fields (0x4254a0). 2.01 had one Label array (g_pEntryLabel).
// net.cpp uses g_pEntryText[3]/[4] and g_pEntryField[6]/[7] (the chat widgets).

Text* g_pEntryText[7] = {                   // 0x49f5f8
    new Text(PSPR(0x129, 0x10, 0x80, 0x19b), 0x13d, 0x24, s_szInfo),       // 0 host info
    new Text(NSPR(0x129, 0x10d, 0x7f, 0x9b), 0x13e, 0x122, s_szInfo),      // 1 join info
    new Text(NSPR(0x174, 200, 0x34, 0x11), 0x188, 0xdc, s_szGravityText),  // 2 gravity per cent
    new Text(NSPR(0xc, 0xc, 0x100, 0x7b), 0x20, 0x20, g_szChat),           // 3 chat log
    new Text(NSPR(0xc, 0xc, 0x100, 0x7b), 0x20, 0x20, g_szChat),           // 4 league chat log
    new Text(0x1c, 0xb2, 0x108, 0x26, NULL),                               // 5 chat title
    new Text(0x1c, 0xb2, 0x108, 0x26, NULL),                               // 6 league chat title
};

// 2.03: the owner page's callsign field allows 0x14 chars (2.01: 0x20 in the 0x18-byte buffer)
TextField* g_pEntryField[8] = {             // 0x49f618
    new TextField(PSPR(0x11, 0x127, 0x7f, 0x14), 0x25, 0x13b, g_szOwnerCallsign, 0x14),  // 0 set-up callsign
    new TextField(PSPR(0x42, 0x1c5, 0xca, 0x10), 0x56, 0x21, g_szOwnerName, 0x80),       // 1-5 owner page
    new TextField(PSPR(0x42, 0x1df, 0xca, 0x10), 0x56, 0x3b, g_szOwnerAddr1, 0x80),
    new TextField(PSPR(0x42, 0x1f9, 0xca, 0x10), 0x56, 0x55, g_szOwnerAddr2, 0x80),
    new TextField(PSPR(0x42, 0x213, 0xca, 0x10), 0x56, 0x6f, g_szOwnerRegkey, 0x80),
    new TextField(PSPR(0x88, 0x22d, 0x84, 0x10), 0x9c, 0x89, g_szOwnerCallsign, 0x14),
    new TextField(NSPR(0xc, 0xc1, 0x100, 0x28), 0x20, 0xd5, g_szChatIn, 0x80),           // 6 chat input
    new TextField(NSPR(0xc, 0xc1, 0x100, 0x28), 0x20, 0xd5, g_szChatIn, 0x80),           // 7 league chat input
};

#define s_pHostInfo         g_pEntryText[0]
#define s_pJoinInfo         g_pEntryText[1]
#define s_pGravityPc        g_pEntryText[2]
#define s_pChatLog          g_pEntryText[3]
#define s_pServerChatLog    g_pEntryText[4]
#define s_pChatTitle        g_pEntryText[5]
#define s_pServerChatTitle  g_pEntryText[6]
#define s_pCallsignEdit     g_pEntryField[0]
#define s_pChatEdit         g_pEntryField[6]
#define s_pServerChatEdit   g_pEntryField[7]

// ===========================================================================
// Pages (0x425910). Areas: 0 menu top, 1 menu bottom, 2 right column, 3-6 set-up rows,
// 7 the frame.

static const int s_nPageGroup[NPAGES] = {   // 0x456230
    7, 7, 7, 7,  0, 1, 2, 3, 4, 5, 6,  1, 3, 4, 5, 6,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,  2, 2, 2, 2, 2, 2,
    3, 3, 4, 3, 4, 5, 6,
};

Container* g_pEntryPage[NPAGES] = {         // 0x49f638
    new Container(ESPR(0, 0, 0x280, 0x14),        0, 0, NULL),          // 0
    new Container(ESPR(0, 0x1cc, 0x280, 0x14),    0, 0x1cc, NULL),      // 1
    new Container(ESPR(0, 0x14, 0x14, 0x1b8),     0, 0x14, NULL),       // 2
    new Container(ESPR(0x26c, 0x14, 0x14, 0x1b8), 0x26c, 0x14, NULL),   // 3
    new Container(ESPR(0x1cc, 0x14, 0xa0, 0xdc),  NULL),                // 4  main menu
    new Container(ESPR(0x1cc, 0xf0, 0xa0, 0xdc),  NULL),                // 5
    new Container(ESPR(300, 0x14, 0xa0, 0x1b8),   NULL),                // 6
    new Container(ESPR(0x14, 0x14, 0x118, 0x91),  NULL),                // 7
    new Container(ESPR(0x14, 0xa5, 0x118, 100),   NULL),                // 8
    new Container(ESPR(0x14, 0x109, 0x118, 0x55), NULL),                // 9
    new Container(ESPR(0x14, 0x15e, 0x118, 0x6e), NULL),                // 10
    new Container(PSPR(0x1b8, 0, 0xa0, 0xdc),     0x1cc, 0xf0, NULL),   // 11 logo plate
    new Container(PSPR(0, 0, 0x118, 0x91),        0x14, 0x14, NULL),    // 12 tanks, cash
    new Container(PSPR(0, 0x91, 0x118, 100),      0x14, 0xa5, NULL),    // 13 edge
    new Container(PSPR(0, 0xf5, 0x118, 0x55),     0x14, 0x109, NULL),   // 14 rounds, callsign
    new Container(PSPR(0, 0x14a, 0x118, 0x6e),    0x14, 0x15e, NULL),   // 15 brains, teams
    new Container(s_sprMenu,     0x1cc, 0x14, NULL),                    // 16
    new Container(s_sprMenu,     0x1cc, 0x14, NULL),                    // 17
    new Container(s_sprNetMenu,  0x1cc, 0x14, NULL),                    // 18
    new Container(s_sprMenu,     0x1cc, 0x14, NULL),                    // 19
    new Container(s_sprNetMenu,  0x1cc, 0x14, NULL),                    // 20
    new Container(s_sprMenu,     0x1cc, 0x14, NULL),                    // 21
    new Container(s_sprMenu,     0x1cc, 0x14, NULL),                    // 22
    new Container(s_sprMenu,     0x1cc, 0x14, NULL),                    // 23
    new Container(s_sprMenu,     0x1cc, 0x14, NULL),                    // 24
    new Container(s_sprNetMenu2, 0x1cc, 0x14, NULL),                    // 25
    new Container(s_sprNetMenu2, 0x1cc, 0x14, NULL),                    // 26
    new Container(s_sprNetMenu2, 0x1cc, 0x14, NULL),                    // 27
    new Container(s_sprInfo, 300, 0x14, NetMenuPoll),                   // 28
    new Container(s_sprInfo, 300, 0x14, SessionListPoll),               // 29
    new Container(s_sprInfo, 300, 0x14, HostInfoPoll),                  // 30
    new Container(s_sprInfo, 300, 0x14, ServerListPoll),                // 31
    new Container(s_sprInfo, 300, 0x14, SlotsPoll),                     // 32
    new Container(NSPR(0x118, 0, 0xa0, 0x1b8),    300, 0x14, JoinInfoPoll), // 33
    new Container(PSPR(0, 0x1b8, 0x118, 0x91),    0x14, 0x14, NULL),    // 34 owner page
    new Container(NSPR(0, 0, 0x118, 0x91),        0x14, 0x14, NULL),    // 35 chat log
    new Container(NSPR(0, 0x91, 0x118, 100),      0x14, 0xa5, NULL),    // 36 chat title, input
    new Container(NSPR(0, 0, 0x118, 0x91),        0x14, 0x14, NULL),    // 37 league chat log
    new Container(NSPR(0, 0x91, 0x118, 100),      0x14, 0xa5, NULL),    // 38 league chat input
    new Container(NSPR(0, 0xf5, 0x118, 0x55),     0x14, 0x109, NULL),   // 39 league buttons
    new Container(NSPR(0, 0x14a, 0x118, 0x6e),    0x14, 0x15e, NULL),   // 40 rankings list
};

#undef ESPR
#undef PSPR
#undef NSPR

// ===========================================================================
// Building and navigation

static int ChatEnter(TextField*);           // 0x421e50
static int ServerChatEnter(TextField*);     // 0x421e60

// 0x4218c0
static void BuildEntry(void)
{
    InitPages(false);
    if (s_pEntry != NULL) {
        s_pEntry->Reset();
        g_pScreen = s_pEntry;
        return;
    }
    s_pEntry = new Container(&g_lpDDSBack, 0, 0, 640, 480, NULL);
    g_pScreen = s_pEntry;
    for (int i = 0; i < NPAGES; i++)
        s_pEntry->AddChild(g_pEntryPage[i]);
    Button** b = g_pEntryBtn;
    Container** p = g_pEntryPage;
    p[4]->AddChild(b[0]);
    p[4]->AddChild(b[1]);
    p[4]->AddChild(b[2]);
    p[5]->AddChild(b[3]);
    p[5]->AddChild(b[4]);
    p[5]->AddChild(b[5]);
    p[6]->AddChild(b[6]);
    p[11]->AddChild(b[7]);
    p[13]->AddChild(s_pEdgeList);
    p[14]->AddChild(s_pRoundsList);
    p[14]->AddChild(s_pCallsignEdit);
    s_pCallsignEdit->color = g_crGreen2;
    p[15]->AddChild(s_pBrainsList);
    p[15]->AddChild(s_pTeamsList);
    p[12]->AddChild(s_pTanksSlider);
    p[12]->AddChild(s_pCashSlider);
    p[16]->AddChild(b[8]);
    p[16]->AddChild(b[16]);
    p[17]->AddChild(b[9]);
    p[17]->AddChild(b[17]);
    p[18]->AddChild(b[10]);
    p[18]->AddChild(b[18]);
    p[19]->AddChild(b[20]);
    p[20]->AddChild(b[11]);
    p[20]->AddChild(b[19]);
    p[21]->AddChild(b[12]);
    p[21]->AddChild(b[21]);
    p[22]->AddChild(b[13]);
    p[22]->AddChild(b[22]);
    p[23]->AddChild(b[14]);
    p[23]->AddChild(b[23]);
    p[24]->AddChild(b[15]);
    p[24]->AddChild(b[24]);
    for (int i = 1; i <= 5; i++)
        p[34]->AddChild(g_pEntryField[i]);
    p[33]->AddChild(s_pRadSlider);
    p[33]->AddChild(s_pMaxPlayersSlider);
    p[33]->AddChild(s_pGravitySlider);
    p[33]->AddChild(s_pJoinInfo);
    p[33]->AddChild(s_pGravityPc);
    s_pJoinInfo->font = g_hfArial12;
    s_pJoinInfo->color = g_crWhite;
    s_pGravityPc->font = g_hfArial15;
    s_pGravityPc->color = g_crWhite;
    p[25]->AddChild(b[25]);
    p[26]->AddChild(b[26]);
    p[27]->AddChild(b[27]);
    p[35]->AddChild(s_pChatLog);
    s_pChatLog->SetStyle(g_hfArial12, g_crWhite, 0, 0);
    p[36]->AddChild(s_pChatTitle);
    s_pChatTitle->SetStyle(g_hfSystem12, g_crYellow, 0, TEXT_CENTRE);
    p[36]->AddChild(s_pChatEdit);
    s_pChatEdit->SetStyle(g_hfArial15, g_crWhite, 0, 1, ChatEnter);
    p[37]->AddChild(s_pServerChatLog);
    s_pServerChatLog->SetStyle(g_hfArial12, g_crWhite, 0, 0);
    p[38]->AddChild(s_pServerChatTitle);
    s_pServerChatTitle->SetStyle(g_hfSystem12, g_crYellow, 0, TEXT_CENTRE);
    p[38]->AddChild(s_pServerChatEdit);
    s_pServerChatEdit->SetStyle(g_hfArial15, g_crWhite, 0, 1, ServerChatEnter);
    p[30]->AddChild(s_pHostInfo);
    s_pHostInfo->SetStyle(g_hfArial12, g_crWhite, 0, 0);
    for (int i = 34; i <= 40; i++)
        p[39]->AddChild(b[i]);
    p[40]->AddChild(s_pRankList);
    s_pRankList->selColor = g_crBlack;
    s_pRankList->font = g_hfArial12;
    s_pRankList->color = g_crGreen2;
}

// 0x421e50  Enter in the chat line (2.01 also traced "Send Chat")
static int ChatEnter(TextField*)
{
    NetSendChat();
    return 1;
}

// 0x421e60  Enter in the league's chat line: to the Blast Net server
static int ServerChatEnter(TextField*)
{
    ServerSendChat();
    return 1;
}

// 0x421e70  the session chat region is shown: its title, an empty log
static void ChatInit(void)
{
    s_pChatTitle->SetTextCopy("Blast Doors Network Game\ntype message, hit enter");
    g_szChat[0] = '\0';
}

static void NewGameClick(Button*)   { SetupMenu(); }                        // 0x421e90

static void LoadClick(Button*)                                              // 0x421ea0
{
    if (LoadGame())
        PostMessageA(g_hWndEntry, WM_BD_STORE, 0, 0);
}

// 0x42e510 lies in store.cpp's range (store.cpp's HelpClick 0x42e4e0 is next to it); it stays
// here as in the 2.01 reconstruction
void OptionsClick(Button*)          { ShowOptions(false); }                 // 0x42e510
static void QuitClick(Button*)      { PostQuitMessage(0); }                 // 0x421ec0

static void LogoClick(Button*)                                              // 0x421ed0
{
    g_pEntryPage[5]->StartShowHide(NULL);
    g_pEntryPage[11]->StartShowHide(NULL);
}

static void PlayLocalClick(Button*)                                         // 0x421ef0
{
    g_Round.type = 0;
    g_nHumans = 1;
    PostMessageA(g_hWnd, WM_BD_STORE, 0, 0);
}

static void PlayHostClick(Button*)                                          // 0x421f20
{
    g_Round.type = 1;
    PostMessageA(g_hWnd, WM_BD_STORE, 0, 0);
}

static void HostClick(Button*)                                              // 0x421f40
{
    char name[256];
    g_Round.startTime = timeGetTime();
    sprintf(name, "%s's %s", g_szOwnerCallsign, g_szPlaces[bd_rand() % 12]);
    if (NetCreateSession(name, 0))
        HostMenu();
}

static void JoinClick(Button*)                                              // 0x421fb0
{
    if (NetServerHost())
        NetLobbyHost();
    else
        PlayBoing();
}

static void ChatClick(Button*)      { ChatMenu(); }                         // 0x421fd0
static void ConnectClick(Button*)   { ConnectMenu(); }                      // 0x421fe0

static void StartClick(Button*)                                             // 0x421ff0
{
    NetStartGame();
    PostMessageA(g_hWnd, WM_BD_STORE, 0, 0);
}

static void BackClick(Button*)      { InitPages(true); }                    // 0x422010

static void NetworkClick(Button*)                                           // 0x422020
{
    NetOpen();
    NetMenuInit();
    NetMenu();
}

static void NetBackClick(Button*)                                           // 0x422030
{
    KillTimer(g_hWnd, 2);
    NetOpen();
    NetMenuInit();
    NetMenu();
}

static void SessionBackClick(Button*)                                       // 0x422050
{
    NetCloseServer();
    NetOpen();
    NetMenuInit();
    NetMenu();
}

static void HostBackClick(Button*)   { HostMenu(); }                        // 0x422070
static void JoinedClick(Button*)     { JoinedMenu(); }                      // 0x422080

static void NetDoneClick(Button*)                                           // 0x422090
{
    NetClose();
    InitPages(true);
    SaveSettings();
}

static void CloseClick(Button*)                                             // 0x4220b0
{
    g_lpDP->Close();
    ProtocolMenu();
}

static void LeaveLobbyClick(Button*) { NetLeaveLobby(); }                   // 0x4220c0

// 0x4220d0  a network game needs a callsign
static bool CheckCallsign(void)
{
    if (strlen(g_szOwnerCallsign) == 0) {
        ShowMessage("Please set your Online Callsign.\nBlank names suck hard.");
        return false;
    }
    return true;
}

static void SlotsClick(Button*)                                             // 0x422100
{
    NetClose();
    SlotsMenu();
}

// 0x422110  "Blast Net": three tries to reach the server, then the league page (2.03; 2.01
// went to the server's game list)
static void LobbyClick(Button*)
{
    if (!CheckCallsign())
        return;
    SetCursor(g_hCurWait);
    for (int i = 0; i < 3; i++) {
        if (NetOpenServer()) {
            SessionMenu();
            SetCursor(g_hCurArrow);
            return;
        }
        NetCloseServer();
    }
    SetCursor(g_hCurArrow);
    ShowMessage("Could Not Establish Connection.  Please Check Your Settings and Try Again.");
}

static void IpxClick(Button*)                                               // 0x422170
{
    if (CheckCallsign() && g_lpDP->InitializeConnection(g_pConn[0], 0) == 0) {
        ProtocolMenu();
        SaveSettings();
    }
}

static void TcpClick(Button*)                                               // 0x4221a0
{
    if (CheckCallsign() && AskAddress((char*)"Enter TCPIP Address: (Blank to Host)", s_szTcpAddr, 0x40)
        && NetConnectTcp(s_szTcpAddr)) {
        ProtocolMenu();
        SaveSettings();
    }
}

static void ModemClick(Button*)                                             // 0x4221e0
{
    if (CheckCallsign() && AskAddress((char*)"Enter Phone Number: (Blank to Host)", s_szPhone, 0x40)
        && NetConnectModem(s_szPhone)) {
        ProtocolMenu();
        SaveSettings();
    }
}

static void SerialClick(Button*)                                            // 0x422220
{
    if (CheckCallsign() && g_lpDP->InitializeConnection(g_pConn[3], 0) == 0) {
        ProtocolMenu();
        SaveSettings();
    }
}

// 0x422250-0x422330  the league page's buttons ask the server for a ranking list:
// 0 the players in the chat region, 1-4 most kills, 5-8 top score (today/week/month/year)
static void RankChatClick(Button*)  { ServerAskRanking(0); }                // 0x422250

static void RankKillsClick(Button*)                                         // 0x422260
{
    s_nRankScore = 0;
    ServerAskRanking(s_nRankPeriod + 1);
}

static void RankScoreClick(Button*)                                         // 0x422280
{
    s_nRankScore = 1;
    ServerAskRanking(s_nRankPeriod + 5);
}

static void RankTodayClick(Button*)                                         // 0x4222a0
{
    s_nRankPeriod = 0;
    ServerAskRanking((s_nRankScore ? 4 : 0) + 1);
}

static void RankWeekClick(Button*)                                          // 0x4222d0
{
    s_nRankPeriod = 1;
    ServerAskRanking((s_nRankScore ? 4 : 0) + 2);
}

static void RankMonthClick(Button*)                                         // 0x422300
{
    s_nRankPeriod = 2;
    ServerAskRanking((s_nRankScore ? 4 : 0) + 3);
}

static void RankYearClick(Button*)                                          // 0x422330
{
    s_nRankPeriod = 3;
    ServerAskRanking((s_nRankScore ? 4 : 0) + 4);
}

// 0x422360  shows page p in its area. If the page it replaces has the same picture, the
// switch is immediate; otherwise both slide.
void EntrySetPage(int p)
{
    if (p < 0 || p >= NPAGES)
        return;
    int old = s_nPageOf[s_nPageGroup[p]];
    if (p == old)
        return;
    s_nPageOf[s_nPageGroup[p]] = p;
    Container* page = g_pEntryPage[p];
    if (old >= 0 && old < NPAGES) {
        Container* oldPage = g_pEntryPage[old];
        if (oldPage->sprite == page->sprite) {
            page->state = 1;
            oldPage->state = 0;
            return;
        }
        page->StartShowHide(NULL);
        oldPage->StartShowHide(NULL);
        return;
    }
    page->state = 1;
}

// 0x4223e0  the main menu; keep: leave the other pages as they are (they slide out)
void InitPages(bool keep)
{
    if (!keep) {
        for (int i = 4; i < NPAGES; i++)
            g_pEntryPage[i]->state = 0;
        for (int i = 0; i < 7; i++)
            s_nPageOf[i] = NPAGES;
    }
    for (int i = 4; i < 11; i++)
        EntrySetPage(i);
}

static void SetupMenu(void)                                                 // 0x422430
{
    EntrySetPage(16); EntrySetPage(6); EntrySetPage(12); EntrySetPage(13); EntrySetPage(14); EntrySetPage(15);
}

static void NetMenu(void)                                                   // 0x422470
{
    NetMenuInit();
    EntrySetPage(25); EntrySetPage(28); EntrySetPage(34); EntrySetPage(8); EntrySetPage(9); EntrySetPage(10);
}

static void SlotsMenu(void)                                                 // 0x4224c0
{
    InitSlotNames();
    EntrySetPage(17); EntrySetPage(32); EntrySetPage(12); EntrySetPage(13); EntrySetPage(14); EntrySetPage(15);
}

static void ProtocolMenu(void)                                              // 0x422510
{
    SessionListInit();
    EntrySetPage(18); EntrySetPage(29); EntrySetPage(7); EntrySetPage(8); EntrySetPage(9); EntrySetPage(10);
}

void HostMenu(void)                                                         // 0x422560
{
    ChatInit();
    EntrySetPage(21); EntrySetPage(33); EntrySetPage(12); EntrySetPage(13); EntrySetPage(14); EntrySetPage(15);
}

// 0x4225b0  joined a game: 2.03 shows the chat on the left (2.01: pages 35, 8)
void ClientMenu(void)
{
    ChatInit();
    EntrySetPage(26); EntrySetPage(30); EntrySetPage(35); EntrySetPage(36); EntrySetPage(9); EntrySetPage(10);
}

static void ChatMenu(void)                                                  // 0x422600
{
    EntrySetPage(22); EntrySetPage(30); EntrySetPage(35); EntrySetPage(36); EntrySetPage(9); EntrySetPage(10);
}

// 0x422640  the Blast Net page: the server's game list on the right, the Online Demolition
// League (chat region and rankings) on the left (2.01: the game list over the menu art)
void SessionMenu(void)
{
    ServerMenuInit();
    s_pServerChatTitle->SetTextCopy("Blast Doors Online Demolition League\ntype message, hit enter");
    g_szChat[0] = '\0';
    EntrySetPage(19); EntrySetPage(31); EntrySetPage(37); EntrySetPage(38); EntrySetPage(39); EntrySetPage(40);
}

void JoinedMenu(void)                                                       // 0x4226a0
{
    ChatInit();
    EntrySetPage(23); EntrySetPage(33); EntrySetPage(12); EntrySetPage(13); EntrySetPage(14); EntrySetPage(15);
}

void LobbyClientMenu(void)                                                  // 0x4226f0
{
    ChatInit();
    EntrySetPage(27); EntrySetPage(30); EntrySetPage(35); EntrySetPage(36); EntrySetPage(9); EntrySetPage(10);
}

static void ConnectMenu(void)                                               // 0x422740
{
    EntrySetPage(24); EntrySetPage(30); EntrySetPage(35); EntrySetPage(36); EntrySetPage(9); EntrySetPage(10);
}

// ===========================================================================
// Set-up selections: v < 0 returns the current choice, otherwise sets it

static int EdgeSelect(int v)                                                // 0x422780
{
    if (v < 0)
        return g_nEdge;
    if (v > 4)
        v = 4;
    return g_nEdge = v;
}

static int RoundsSelect(int v)                                              // 0x4227a0
{
    if (v < 0)
        return s_nRoundsIdx;
    if (v > 7)
        v = 7;
    s_nRoundsIdx = v;
    g_nRounds = s_nRoundsTable[v];
    return v;
}

static int BrainsSelect(int v)                                              // 0x4227d0
{
    if (v < 0)
        return g_nBrains;
    if (v > 4)
        v = 4;
    return g_nBrains = v;
}

static int TeamsSelect(int v)                                               // 0x4227f0
{
    if (v < 0)
        return g_nTeams;
    if (v > 4)
        v = 4;
    return g_nTeams = v;
}

// 0x422810  2-8 tanks, never fewer than the humans; the network limit follows
static int TanksSelect(int v)
{
    if (v < 0)
        return g_nTanks - 2;
    if (v < g_nHumans - 2)
        v = g_nHumans - 2;
    g_nTanks = v > 6 ? 8 : v + 2;
    if (g_nTanks != g_nMaxPlayers)
        g_nMaxPlayers = g_nTanks;
    NetUpdateSettings();
    return g_nTanks - 2;
}

static int CashSelect(int v)                                                // 0x422870
{
    if (v < 0)
        return g_nStartCash / 1000 - 1;
    g_nStartCash = v > 9 ? 10000 : (v + 1) * 1000;
    return g_nStartCash / 1000 - 1;
}

static int RadSelect(int v)                                                 // 0x4228d0
{
    if (v < 0)
        return g_nRadLimit / 75 - 1;
    g_nRadLimit = v > 7 ? 600 : (v + 1) * 75;
    return g_nRadLimit / 75 - 1;
}

static int MaxPlayersSelect(int v)                                          // 0x422930
{
    if (v < 0)
        return g_nMaxPlayers - 2;
    if (v > g_nTanks - 2)
        v = g_nTanks - 2;
    g_nMaxPlayers = v + 2;
    NetUpdateSettings();
    return g_nMaxPlayers - 2;
}

static int GravitySelect(int v)                                             // 0x422970
{
    if (v < 0)
        return g_nGravity - 1;
    if (v > 0x15) {
        g_nGravity = 0x15;
        return g_nGravity - 1;
    }
    g_nGravity = v + 1;
    return g_nGravity - 1;
}

// 0x4229a0  the rankings list's text (new in 2.03): line 0 is the heading, lines 1.. the
// entries; at least 2 lines ("List Currently Empty").
// QUIRK: the bracketed number is taken from the next entry's g_nRankNumber (index i, where
// the name and value use i - 1); for the last entry that is past the received ones.
static int ServerRankLine(int i, char* out)
{
    if (i == -1)
        return g_nRanks < 2 ? 2 : g_nRanks + 1;
    if (out == NULL)
        return 0;
    if (i == 0) {
        strcpy(out, s_szRankHeadings[g_nRankMode]);
        return 0;
    }
    if (i == 1 && g_nRanks == 0) {
        sprintf(out, "List Currently Empty");
        return 0;
    }
    if (g_nRankMode == 0) {
        sprintf(out, "%d - %s", i, g_szRankName[i - 1]);
        return 0;
    }
#ifdef BD_ORIGINAL
    int number = g_nRankNumber[i];
#else
    int number = i < 20 ? g_nRankNumber[i] : 0;     // WIN11: the original reads past the array
#endif
    sprintf(out, "%d [%d] - %s", number, g_nRankValue[i - 1], g_szRankName[i - 1]);
    return 0;
}
