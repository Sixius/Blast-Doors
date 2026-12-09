// entry.cpp - the entry screen of Blast Doors (original module 0x41f2f0-0x4253cf): the main
// menu, the game set-up pages, the network connection pages, the player slots and the chat.
//
// The screen is one root container (s_pEntry) holding 36 "pages" (g_pEntryPage). A page is a
// container with a picture cut from Art/entry.bmp or Art/plates.bmp; every page belongs to one
// of 8 screen areas (s_nPageGroup) and EntrySetPage shows a page in place of the one its area had.
// The menus below are sequences of EntrySetPage calls.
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

// ---------------------------------------------------------------------------
// Static initialisers 0x41f2f0-0x41f3e9

TurnQueue g_Turns;                  // 0x49c630  (0x41f2f0: inline constructor -> Reset)

// 0x41f320  game settings (the set-up page edits them)
int g_nTanks      = 4;              // 0x49c560  tanks in the game, 2-8
int g_nHumans     = 1;              // 0x49c564  of which human
int g_nStartCash  = 5000;           // 0x49c568
int g_nGravity    = 10;             // 0x49c56c  1-21
int g_nRadLimit   = 600;            // 0x49c570  75-600
int g_nMaxPlayers = 4;              // 0x49c574  network players, 2-tanks
int g_nEdge       = 4;              // 0x49c578  EDGE_*: Void, Rock, Bounce, Wrap, Random
int g_nRounds     = 10;             // 0x49c57c  -1: unlimited
int g_nBrains     = 2;              // 0x49c580  computer skill: Mouse, Cat, Pig, Human, Computer
int g_nTeams      = 2;              // 0x49c584  Comp++, Comp, Even, Human, Human++

// 0x41f390  the round state; NewGame (0x412460) resets it the same way
RoundState g_Round = {
    0, 0, 0, 0, 0, 0, 0, 0,
    { 1, 1, 1, 1, 1, 1, 1, 1 },
    { -1, -1, -1, -1, -1, -1, -1, -1 },
    -1,
    { -1, -1, -1, -1, -1, -1, -1, -1 },
};

int         g_nLocalTank;           // 0x49c68c  the tank of this computer's player
int         g_nScreenMode;          // 0x49c690  SCREEN_*
bool        g_bNetRegistered;       // 0x49c694  the network game is the full version (net.cpp)
const char* g_szAiNames[8] = {      // 0x453760  computer players' names
    "Ai Gene", "ai Bert", "ai Eddy", "ai Phil", "ai Sam", "ai Tor", "ai Hank", "ai Fred",
};

// ---------------------------------------------------------------------------
// Globals

IDirectDrawSurface* g_lpDDSPlates;   // 0x49c588  Art/plates.bmp: the set-up pages
static IDirectDrawSurface* s_lpDDSEntry;    // 0x49c58c  Art/entry.bmp: the menu screen
HWND       g_hWndEntry;              // 0x49c620  the window, saved by EntryWndProc
static Container* s_pEntry;                 // 0x49c688  the root container
DWORD             g_dwEntryBusyUntil;       // 0x49c698  wait cursor until this tick
static int        s_nShownTanks;            // 0x49c69c  slots shown by SlotsPoll
static int        s_nPageOf[7];             // 0x49c790  the page each area shows; 0x24 none
char              g_szChat[0x400];          // 0x49c7b0  the chat log
char              g_szChatIn[0x80];         // 0x49cc68  the line being typed
static char       s_szInfo[0x400];          // 0x49cce8  session / player information
static char       s_szGravityText[8];       // 0x49d0e8  "%100" (gravity in per cent)
static char       s_szTcpAddr[0x40];        // 0x49d2a8
static char       s_szPhone[0x40];          // 0x49d2e8
static int        s_nRoundsIdx = 2;         // 0x453edc  index into s_nRoundsTable
static const char* s_pszVersion = "Network v2.01";      // 0x453ed8

static const int   s_nRoundsTable[8] = { 1, 5, 10, 25, 50, 100, 250, -1 };     // 0x453ee0
static const char* s_szEdgeNames[5]  = { "Void", "Rock", "Bounce", "Wrap", "Random" };     // 0x453f00
static const char* s_szBrainNames[5] = { "Mouse", "Cat", "Pig", "Human", "Computer" };    // 0x453f18
static const char* s_szTeamNames[5]  = { "Comp++", "Comp", "Even", "Human", "Human++" };  // 0x453f30
const char* g_szPlaces[12] = {       // 0x454118  "<callsign>'s <place>" names a session
    "Kingdom", "Territory", "Arena", "House", "Station", "Square",
    "Circle", "Campground", "Barroom", "Desktop", "Court", "Stadium",
};

extern Container* g_pEntryPage[36];         // 0x49d218  defined with the pages below
static void BuildEntry(void);               // 0x424570
static void InitPages(bool keep);           // 0x424e60
void EntrySetPage(int page);              // 0x424de0
static void SetupMenu(void);                // 0x424eb0
static void NetMenu(void);                  // 0x424ef0
static void SlotsMenu(void);                // 0x424f40
static void ProtocolMenu(void);             // 0x424f90
void HostMenu(void);                 // 0x424fe0
void SessionMenu(void);              // 0x4250a0
void JoinedMenu(void);               // 0x4250f0
static void ConnectMenu(void);              // 0x425170
static void ChatMenu(void);                 // 0x425060
static int  SetSlotHuman(int slot, int v);  // 0x420a10
static void InitSlotNames(void);            // 0x4208d0

// ===========================================================================
// The screen

// 0x41f3f0
bool ShowEntryScreen(void)
{
    SetScreenMode(SCREEN_ENTRY);
    NewGame();
    s_lpDDSEntry = LoadBitmapFile("Art/entry.bmp");
    g_lpDDSPlates = LoadBitmapFile("Art/plates.bmp");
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

// 0x41f4c0
void CloseEntryScreen(void)
{
    KillTimer(g_hWnd, 1);
    KillTimer(g_hWnd, 2);
    s_lpDDSEntry->Release();
    g_lpDDSPlates->Release();
}

// 0x41f500  writes the version under the menu, into the picture itself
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

// 0x41f560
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

// 0x41f860  DirectPlay player enumeration: adds the player's name to s_szInfo
// QUIRK: sprintf with the destination as its own first argument (works with MSVC's sprintf).
static BOOL PASCAL EnumPlayersCb(DPID id, DWORD type, LPCDPNAME name, DWORD flags, LPVOID ctx)
{
    if (type != DPPLAYERTYPE_PLAYER)
        return FALSE;
    sprintf(s_szInfo, "%s   %s\n", s_szInfo, name->lpszShortNameA);
    return TRUE;
}

// 0x41f8a0  poll of the host's session page: once a second, the players and the settings
static bool HostInfoPoll(Container* c)
{
    DWORD now = timeGetTime();
    if (now - c->animStart < 1000)
        return false;
    c->animStart = now;
    strcpy(s_szInfo, "Players:\n");
    g_lpDP->EnumPlayers(&g_guidApp, EnumPlayersCb, NULL, 0);
    sprintf(s_szInfo, "%s\n Humans %d\n Comps %d\n Cash $%d\n", s_szInfo,
            g_nHumans, g_nTanks - g_nHumans, g_nStartCash);
    sprintf(s_szInfo, "%s \n RadLimit %dm\n Gravity %dm/s\n", s_szInfo, g_nRadLimit, g_nGravity);
    sprintf(s_szInfo, "%s \n Edge %s\n Rounds %d\n", s_szInfo, s_szEdgeNames[g_nEdge], g_nRounds);
    if (g_nTanks - g_nHumans > 0)
        sprintf(s_szInfo, "%s Brains %s\n Teams %s\n", s_szInfo,
                s_szBrainNames[g_nBrains], s_szTeamNames[g_nTeams]);
    int i;
    for (i = 0; i < 8; i++)
        if (g_Round.slotId[i] == (int)g_idLocalPlayer)
            break;
    g_nLocalTank = i < 8 ? i : -1;
    return true;
}

// 0x41f9f0  poll of the joined player's page: the players and the chat log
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
    sprintf(s_szInfo, "%s========\n%s", s_szInfo, g_szChat);
    sprintf(s_szGravityText, "%%%d", g_nGravity * 10);
    return true;
}

// 0x41fa90-0x41fb00  the human / computer choice of slots 0-7
static int Slot0Select(int v) { return SetSlotHuman(0, v); }   // 0x41fa90
static int Slot1Select(int v) { return SetSlotHuman(1, v); }   // 0x41faa0
static int Slot2Select(int v) { return SetSlotHuman(2, v); }   // 0x41fab0
static int Slot3Select(int v) { return SetSlotHuman(3, v); }   // 0x41fac0
static int Slot4Select(int v) { return SetSlotHuman(4, v); }   // 0x41fad0
static int Slot5Select(int v) { return SetSlotHuman(5, v); }   // 0x41fae0
static int Slot6Select(int v) { return SetSlotHuman(6, v); }   // 0x41faf0
static int Slot7Select(int v) { return SetSlotHuman(7, v); }   // 0x41fb00

// ===========================================================================
// Player slots (0x41fb10-0x420a8f)

static Sprite* s_sprNameBg   = new Sprite(&g_lpDDSPlates, 0x240, 0x1ef, 0x7a, 0x14);   // 0x49c590
static Sprite* s_sprSlotList = new Sprite(&g_lpDDSPlates, 0x240, 0x203, 0x34, 0x1a);   // 0x49c628
static Sprite* s_sprBtnHuman = new Sprite(&g_lpDDSPlates, 0x30c, 0x226, 0x1a, 0x1a);   // 0x49c624
static Sprite* s_sprBtnComp  = new Sprite(&g_lpDDSPlates, 0x326, 0x226, 0x1a, 0x1a);   // 0x49c61c

// 0x41fd60  the two choices of each slot's list
#define SLOT_ITEMS(y) { new Button(s_sprBtnHuman, 0x188, y, NULL), \
                        new Button(s_sprBtnComp, 0x1a2, y, NULL), NULL }
static Widget* s_pSlotItems[8][3] = {       // 0x49c6a0
    SLOT_ITEMS(0x26),  SLOT_ITEMS(0x59),  SLOT_ITEMS(0x8c),  SLOT_ITEMS(0xbf),
    SLOT_ITEMS(0xf2),  SLOT_ITEMS(0x125), SLOT_ITEMS(0x158), SLOT_ITEMS(0x18b),
};
#undef SLOT_ITEMS

// 0x4201c0
static Label* s_pSlotTitle[8] = {           // 0x49c700
    new Label(0x13c, 0x24,  100, 0x19, (char*)"Player #1"),
    new Label(0x13c, 0x57,  100, 0x19, (char*)"Player #2"),
    new Label(0x13c, 0x8a,  100, 0x19, (char*)"Player #3"),
    new Label(0x13c, 0xbd,  100, 0x19, (char*)"Player #4"),
    new Label(0x13c, 0xf0,  100, 0x19, (char*)"Player #5"),
    new Label(0x13c, 0x123, 100, 0x19, (char*)"Player #6"),
    new Label(0x13c, 0x156, 100, 0x19, (char*)"Player #7"),
    new Label(0x13c, 0x189, 100, 0x19, (char*)"Player #8"),
};

// 0x420400
static Label* s_pSlotName[8] = {            // 0x49c720
    new Label(s_sprNameBg, 0x142, 0x41,  NULL, 0x14, LABEL_CENTRE),
    new Label(s_sprNameBg, 0x142, 0x74,  NULL, 0x14, LABEL_CENTRE),
    new Label(s_sprNameBg, 0x142, 0xa7,  NULL, 0x14, LABEL_CENTRE),
    new Label(s_sprNameBg, 0x142, 0xda,  NULL, 0x14, LABEL_CENTRE),
    new Label(s_sprNameBg, 0x142, 0x10d, NULL, 0x14, LABEL_CENTRE),
    new Label(s_sprNameBg, 0x142, 0x140, NULL, 0x14, LABEL_CENTRE),
    new Label(s_sprNameBg, 0x142, 0x173, NULL, 0x14, LABEL_CENTRE),
    new Label(s_sprNameBg, 0x142, 0x1a6, NULL, 0x14, LABEL_CENTRE),
};

// 0x420660  QUIRK: the last two lists sit a pixel above their buttons
static List* s_pSlotList[8] = {             // 0x49c740
    new List(s_sprSlotList, 0x188, 0x26,  s_pSlotItems[0], Slot0Select),
    new List(s_sprSlotList, 0x188, 0x59,  s_pSlotItems[1], Slot1Select),
    new List(s_sprSlotList, 0x188, 0x8c,  s_pSlotItems[2], Slot2Select),
    new List(s_sprSlotList, 0x188, 0xbf,  s_pSlotItems[3], Slot3Select),
    new List(s_sprSlotList, 0x188, 0xf2,  s_pSlotItems[4], Slot4Select),
    new List(s_sprSlotList, 0x188, 0x125, s_pSlotItems[5], Slot5Select),
    new List(s_sprSlotList, 0x188, 0x157, s_pSlotItems[6], Slot6Select),
    new List(s_sprSlotList, 0x188, 0x18a, s_pSlotItems[7], Slot7Select),
};

// 0x4208d0  slot 0 is this player; the others show their human's name or the AI's name
static void InitSlotNames(void)
{
    Tank* t = GetTank(0);
    t->flags |= TANK_HUMAN;
    strncpy(t->name, g_szOwnerCallsign, 0x14);
    s_pSlotName[0]->SetText(t->name, 0x14);
    g_nHumans = 0;
    for (int i = 1; i < 8; i++) {
        t = GetTank(i);
        if (t == NULL)
            continue;
        if ((t->flags & TANK_HUMAN) == 0)
            s_pSlotName[i]->SetText((char*)g_szAiNames[i]);
        else
            s_pSlotName[i]->SetText(t->name, 0x14);
    }
}

// 0x420960  poll of the slots page: once a second, rebuild it if the number of tanks changed
static bool SlotsPoll(Container* c)
{
    DWORD now = timeGetTime();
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

// 0x420a10  v: 0 human, 1 computer, < 0 only asks. Returns the slot's choice.
static int SetSlotHuman(int slot, int v)
{
    Tank* t = GetTank(slot);
    if (t == NULL)
        return 0;
    int cur = ~t->flags & TANK_HUMAN;
    if (v >= 0 && v != cur) {
        if (v == 1) {
            t->flags &= ~TANK_HUMAN;
            s_pSlotName[slot]->SetText((char*)g_szAiNames[slot]);
            return 1;
        }
        t->flags |= TANK_HUMAN;
        s_pSlotName[slot]->SetText(t->name, 0x14);
        cur = v;
    }
    return cur;
}

// ===========================================================================
// Buttons (0x420aa0)

static void NewGameClick(Button*);          // 0x424a10
static void LoadClick(Button*);             // 0x424a20
static void NetworkClick(Button*);          // 0x424a40
static void QuitClick(Button*);             // 0x424a60
static void LogoClick(Button*);             // 0x424a70
static void PlayLocalClick(Button*);        // 0x424a90
static void PlayHostClick(Button*);         // 0x424ac0
static void HostClick(Button*);             // 0x424ae0
static void JoinClick(Button*);             // 0x424b50
static void ChatClick(Button*);             // 0x424b70
static void StartClick(Button*);            // 0x424b80
static void ConnectClick(Button*);          // 0x424ba0
static void BackClick(Button*);             // 0x424bb0
static void NetBackClick(Button*);          // 0x424bc0
static void SessionBackClick(Button*);      // 0x424be0
static void HostBackClick(Button*);         // 0x424c00
static void Click424c10(Button*);           // 0x424c10
static void JoinedClick(Button*);           // 0x424c20
static void NetDoneClick(Button*);          // 0x424c30
static void CloseClick(Button*);            // 0x424c50
static void SlotsClick(Button*);            // 0x424c90
static void LobbyClick(Button*);            // 0x424ca0
static void IpxClick(Button*);              // 0x424d00
static void TcpClick(Button*);              // 0x424d30
static void ModemClick(Button*);            // 0x424d70
static void SerialClick(Button*);           // 0x424db0

#define ESPR(x, y, w, h) new Sprite(&s_lpDDSEntry, x, y, w, h)
#define PSPR(x, y, w, h) new Sprite(&g_lpDDSPlates, x, y, w, h)

// The menu buttons of entry.bmp, then the buttons of the set-up plates, positioned by hand.
Button* g_pEntryBtn[34] = {          // 0x49d0f0
    new Button(ESPR(0x1de, 0x26,  0x7d, 0x36), NewGameClick),                  // d0f0
    new Button(ESPR(0x1de, 0x67,  0x7d, 0x36), LoadClick),                     // d0f4
    new Button(ESPR(0x1de, 0xa8,  0x7d, 0x36), NetworkClick),                  // d0f8
    new Button(ESPR(0x1de, 0x102, 0x7d, 0x36), OptionsClick),                  // d0fc
    new Button(ESPR(0x1de, 0x143, 0x7d, 0x36), (ButtonFn)F1Pressed),           // d100  (empty)
    new Button(ESPR(0x1de, 0x184, 0x7d, 0x36), QuitClick),                     // d104
    new Button(ESPR(0x146, 0x1a3, 0x6d, 0x1d), LogoClick),                     // d108
    new Button(PSPR(0x1c5, 0xd,   0x86, 0x6d), 0x1d9, 0xfd, LogoClick),        // d10c
    new Button(PSPR(0x12a, 0x13b, 0x7d, 0x36), 0x1de, 0x73, PlayLocalClick),   // d110
    new Button(PSPR(0x12a, 0x13b, 0x7d, 0x36), 0x1de, 0x73, PlayHostClick),    // d114
    new Button(PSPR(0x1ca, 0x13b, 0x7d, 0x36), 0x1de, 0x73, HostClick),        // d118
    new Button(PSPR(0x1ca, 0x13c, 0x7d, 0x36), 0x1de, 0x74, JoinClick),        // d11c
    new Button(PSPR(0x12a, 0x13b, 0x7d, 0x36), 0x1de, 0x73, ChatClick),        // d120
    new Button(PSPR(0x12a, 0x13b, 0x7d, 0x36), 0x1de, 0x73, StartClick),       // d124
    new Button(PSPR(0x12a, 0x13b, 0x7d, 0x36), 0x1de, 0x73, ConnectClick),     // d128
    new Button(PSPR(0x12a, 0x13b, 0x7d, 0x36), 0x1de, 0x73, StartClick),       // d12c
    new Button(PSPR(0x12a, 0x176, 0x7d, 0x36), 0x1de, 0xae, BackClick),        // d130
    new Button(PSPR(0x12a, 0x176, 0x7d, 0x36), 0x1de, 0xae, NetworkClick),     // d134
    new Button(PSPR(0x1ca, 0x176, 0x7d, 0x36), 0x1de, 0xae, NetBackClick),     // d138
    new Button(PSPR(0x1ca, 0x177, 0x7d, 0x36), 0x1de, 0xaf, SessionBackClick), // d13c
    new Button(PSPR(0x1ca, 0x177, 0x7d, 0x36), 0x1de, 0xab, SessionBackClick), // d140
    new Button(PSPR(0x12a, 0x176, 0x7d, 0x36), 0x1de, 0xae, CloseClick),       // d144
    new Button(PSPR(0x12a, 0x176, 0x7d, 0x36), 0x1de, 0xae, HostBackClick),    // d148
    new Button(PSPR(0x12a, 0x176, 0x7d, 0x36), 0x1de, 0xae, Click424c10),      // d14c
    new Button(PSPR(0x12a, 0x176, 0x7d, 0x36), 0x1de, 0xae, JoinedClick),      // d150
    new Button(PSPR(0x12a, 0x98,  0x7d, 0x36), 0x1de, 0xac, NetDoneClick),     // d154
    new Button(PSPR(0x12a, 0x98,  0x7d, 0x36), 0x1de, 0xac, CloseClick),       // d158
    new Button(PSPR(0x12a, 0x98,  0x7d, 0x36), 0x1de, 0xac, Click424c10),      // d15c
    new Button(PSPR(0x398, 0x78,  0x7d, 0x36), SlotsClick),                    // d160
    new Button(PSPR(0x398, 0xaf,  0x7d, 0x36), LobbyClick),                    // d164
    new Button(PSPR(0x398, 0xe6,  0x7d, 0x36), IpxClick),                      // d168
    new Button(PSPR(0x398, 0x11d, 0x7d, 0x36), TcpClick),                      // d16c
    new Button(PSPR(0x398, 0x154, 0x7d, 0x36), ModemClick),                    // d170
    new Button(PSPR(0x398, 0x18b, 0x7d, 0x36), SerialClick),                   // d174
};

// ===========================================================================
// Set-up choices (0x421c20-0x422d3f)

static int EdgeSelect(int v);               // 0x4251b0
static int RoundsSelect(int v);             // 0x4251d0
static int BrainsSelect(int v);             // 0x425200
static int TeamsSelect(int v);              // 0x425220
static int TanksSelect(int v);              // 0x425240
static int CashSelect(int v);               // 0x4252a0
static int RadSelect(int v);                // 0x425300
static int MaxPlayersSelect(int v);         // 0x425360
static int GravitySelect(int v);            // 0x4253a0

static WRect* NewWRect(int x, int y, int w, int h)
{
    WRect* r = new WRect;
    r->x = x; r->y = y; r->w = w; r->h = h;
    return r;
}

// 0x421c20  the edge pictures
static WRect* s_pEdgeRects[6] = {           // 0x49d178
    NewWRect(0x1f, 199, 0x41, 0x37), NewWRect(0x62, 199, 0x41, 0x37),
    NewWRect(0xa3, 199, 0x41, 0x37), NewWRect(0xe3, 199, 0x41, 0x37),
    NewWRect(0x9f, 0xaf, 0x83, 0x16), NULL,
};
// 0x421d30
static RectList* s_pEdgeList = new RectList(PSPR(8, 0x9a, 0x108, 0x52), 0x1c, 0xae,
                                            s_pEdgeRects, EdgeSelect);     // 0x49c788

// 0x421e00  the rounds digits
static WRect* s_pRoundsRects[9] = {         // 0x49d190
    NewWRect(0xac, 0x11f, 0x1a, 0x1a), NewWRect(0xca, 0x11f, 0x1a, 0x1a),
    NewWRect(0xe8, 0x11f, 0x1a, 0x1a), NewWRect(0x106, 0x11f, 0x1a, 0x1a),
    NewWRect(0xac, 0x13b, 0x1a, 0x1a), NewWRect(0xca, 0x13b, 0x1a, 0x1a),
    NewWRect(0xe8, 0x13b, 0x1a, 0x1a), NewWRect(0x106, 0x13b, 0x1a, 0x1a), NULL,
};
// 0x421f70
static RectList* s_pRoundsList = new RectList(PSPR(0x98, 0x10b, 0x78, 0x3c), 0xac, 0x11f,
                                              s_pRoundsRects, RoundsSelect);   // 0x49c78c

// 0x422040
static Widget* s_pBrainsItems[6] = {        // 0x49d1b8
    new Button(PSPR(0x2be, 0x226, 0x1a, 0x1a), 0x85, 0x178, NULL),
    new Button(PSPR(0x2d8, 0x226, 0x1a, 0x1a), 0xa3, 0x178, NULL),
    new Button(PSPR(0x2f2, 0x226, 0x1a, 0x1a), 0xc1, 0x178, NULL),
    new Button(PSPR(0x30c, 0x226, 0x1a, 0x1a), 0xdf, 0x178, NULL),
    new Button(PSPR(0x326, 0x226, 0x1a, 0x1a), 0xfd, 0x178, NULL),
    NULL,
};
// 0x422310
static List* s_pBrainsList = new List(PSPR(0x71, 0x164, 0x92, 0x1a), 0x85, 0x178,
                                      s_pBrainsItems, BrainsSelect);      // 0x49c768

// 0x4223e0
static Widget* s_pTeamsItems[6] = {         // 0x49d1d0
    new Button(PSPR(0x340, 0x226, 0x1a, 0x1a), 0x85, 0x1a8, NULL),
    new Button(PSPR(0x35a, 0x226, 0x1a, 0x1a), 0xa3, 0x1a8, NULL),
    new Button(PSPR(0x374, 0x226, 0x1a, 0x1a), 0xc1, 0x1a8, NULL),
    new Button(PSPR(0x38e, 0x226, 0x1a, 0x1a), 0xdf, 0x1a8, NULL),
    new Button(PSPR(0x3a8, 0x226, 0x1a, 0x1a), 0xfd, 0x1a8, NULL),
    NULL,
};
// 0x4226b0
static List* s_pTeamsList = new List(PSPR(0x71, 0x194, 0x92, 0x1a), 0x85, 0x1a8,
                                     s_pTeamsItems, TeamsSelect);         // 0x49c7ac

// slider knobs
static Sprite* s_sprKnobRound = PSPR(0x3de, 0x55, 0x19, 0x19);      // 0x49c77c
static Sprite* s_sprKnobHorz  = PSPR(0x3fc, 0x55, 0x13, 0xe);       // 0x49c770
static Sprite* s_sprKnobVert  = PSPR(0x3fc, 99,   0xe,  0x13);      // 0x49c760

static Slider* s_pTanksSlider = new Slider(PSPR(0x2c, 0x1d, 0xbd, 0x19), 0x40, 0x31,
                                           s_sprKnobRound, TanksSelect, 7);        // 0x49c76c
static Slider* s_pCashSlider  = new Slider(PSPR(2, 0x5d, 0x10e, 0x19), 0x16, 0x71,
                                           s_sprKnobRound, CashSelect, 10);        // 0x49c764
static Slider* s_pRadSlider   = new Slider(PSPR(0x308, 0x2f, 0x1e, 0x78), 0x13c, 0x43,
                                           s_sprKnobHorz, RadSelect, 8);           // 0x49c778
static Slider* s_pMaxPlayersSlider = new Slider(PSPR(0x357, 0x34, 0x1e, 0x69), 0x18b, 0x48,
                                           s_sprKnobHorz, MaxPlayersSelect, 7);    // 0x49c780
static Slider* s_pGravitySlider = new Slider(PSPR(0x308, 0xc3, 0x7e, 0x19), 0x13c, 0xd7,
                                           s_sprKnobVert, GravitySelect, 0x15);    // 0x49c774

// 0x422d40  labels. QUIRK: the callsign label of the owner page (d208) allows 0x20 chars in
// the 0x18-byte g_szOwnerCallsign; the rest runs into the next setting.
Label* g_pEntryLabel[11] = {              // 0x49d1e8
    new Label(PSPR(0x14, 0x129, 0x7f, 0xf),   0x28,  0x13f, g_szOwnerCallsign, 0x14, LABEL_CENTRE), // d1e8
    new Label(PSPR(0x268, 0x10, 0x82, 0x198), 0x13c, 0x24,  s_szInfo, 0, LABEL_WORDBREAK | LABEL_READONLY), // d1ec
    new Label(PSPR(0x30a, 0xe6, 0x80, 0xc2),  0x13e, 0xfa,  s_szInfo, 0, LABEL_WORDBREAK | LABEL_READONLY), // d1f0
    new Label(PSPR(0x34d, 0xab, 0x34, 0x11),  0x181, 0xbf,  s_szGravityText, 0, LABEL_WORDBREAK | LABEL_READONLY | LABEL_CENTRE), // d1f4
    new Label(PSPR(0x40, 0x1c7, 0xca, 0xf),   0x54,  0x23,  g_szOwnerName, 0x80, 0),       // d1f8
    new Label(PSPR(0x40, 0x1e1, 0xca, 0xf),   0x54,  0x3d,  g_szOwnerAddr1, 0x80, 0),      // d1fc
    new Label(PSPR(0x40, 0x1fb, 0xca, 0xf),   0x54,  0x57,  g_szOwnerAddr2, 0x80, 0),      // d200
    new Label(PSPR(0x40, 0x215, 0xca, 0xf),   0x54,  0x71,  g_szOwnerRegkey, 0x80, 0),     // d204
    new Label(PSPR(0x86, 0x22f, 0x84, 0xf),   0x9a,  0x8b,  g_szOwnerCallsign, 0x20, 0),   // d208
    new Label(PSPR(0x124, 0x1c4, 0x100, 100), 0x20,  0x20,  g_szChat, 0x400, LABEL_WORDBREAK | LABEL_READONLY), // d20c
    new Label(PSPR(0x124, 0x22d, 0x100, 0x11), 0x20, 0x89,  g_szChatIn, 0x80, 0),          // d210
};

// 0x423370  the background of the information pages
static Sprite* s_sprInfo = PSPR(600, 0, 0xa0, 0x1b8);              // 0x49c784

// ===========================================================================
// Pages (0x423400). Areas: 0 menu top, 1 menu bottom, 2 right column, 3-6 set-up rows,
// 7 the frame.

static const int s_nPageGroup[36] = {       // 0x454148
    7, 7, 7, 7,  0, 1, 2, 3, 4, 5, 6,  1, 3, 4, 5, 6,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,  2, 2, 2, 2, 2, 2,  3, 3,
};

Container* g_pEntryPage[36] = {             // 0x49d218
    new Container(ESPR(0, 0, 0x280, 0x14),       0, 0, NULL),  // 0
    new Container(ESPR(0, 0x1cc, 0x280, 0x14),   0, 0x1cc, NULL),  // 1
    new Container(ESPR(0, 0x14, 0x14, 0x1b8),    0, 0x14, NULL),  // 2
    new Container(ESPR(0x26c, 0x14, 0x14, 0x1b8), 0x26c, 0x14, NULL),  // 3
    new Container(ESPR(0x1cc, 0x14, 0xa0, 0xdc), NULL),  // 4
    new Container(ESPR(0x1cc, 0xf0, 0xa0, 0xdc), NULL),  // 5
    new Container(ESPR(300, 0x14, 0xa0, 0x1b8),  NULL),  // 6
    new Container(ESPR(0x14, 0x14, 0x118, 0x91), NULL),  // 7
    new Container(ESPR(0x14, 0xa5, 0x118, 100),  NULL),  // 8
    new Container(ESPR(0x14, 0x109, 0x118, 0x55), NULL),  // 9
    new Container(ESPR(0x14, 0x15e, 0x118, 0x6e), NULL),  // 10
    new Container(PSPR(0x1b8, 0, 0xa0, 0xdc),    0x1cc, 0xf0, NULL),  // 11
    new Container(PSPR(0, 0, 0x118, 0x91),       0x14, 0x14, NULL),  // 12
    new Container(PSPR(0, 0x91, 0x118, 100),     0x14, 0xa5, NULL),  // 13
    new Container(PSPR(0, 0xf5, 0x118, 0x55),    0x14, 0x109, NULL),  // 14
    new Container(PSPR(0, 0x14a, 0x118, 0x6e),   0x14, 0x15e, NULL),  // 15
    new Container(PSPR(0x118, 0xdc, 0xa0, 0xdc), 0x1cc, 0x14, NULL),  // 16
    new Container(PSPR(0x118, 0xdc, 0xa0, 0xdc), 0x1cc, 0x14, NULL),  // 17
    new Container(PSPR(0x1b8, 0xdc, 0xa0, 0xdc), 0x1cc, 0x14, NULL),  // 18
    new Container(PSPR(0x118, 0, 0xa0, 0xdc),    0x1cc, 0x14, NULL),  // 19
    new Container(PSPR(0x1b8, 0xdc, 0xa0, 0xdc), 0x1cc, 0x14, NULL),  // 20
    new Container(PSPR(0x118, 0xdc, 0xa0, 0xdc), 0x1cc, 0x14, NULL),  // 21
    new Container(PSPR(0x118, 0xdc, 0xa0, 0xdc), 0x1cc, 0x14, NULL),  // 22
    new Container(PSPR(0x118, 0xdc, 0xa0, 0xdc), 0x1cc, 0x14, NULL),  // 23
    new Container(PSPR(0x118, 0xdc, 0xa0, 0xdc), 0x1cc, 0x14, NULL),  // 24
    new Container(PSPR(0x118, 0, 0xa0, 0xdc),    0x1cc, 0x14, NULL),  // 25
    new Container(PSPR(0x118, 0, 0xa0, 0xdc),    0x1cc, 0x14, NULL),  // 26
    new Container(PSPR(0x118, 0, 0xa0, 0xdc),    0x1cc, 0x14, NULL),      // 27
    new Container(s_sprInfo, 300, 0x14, NetMenuPoll),  // 28
    new Container(s_sprInfo, 300, 0x14, SessionListPoll),  // 29
    new Container(s_sprInfo, 300, 0x14, HostInfoPoll),  // 30
    new Container(s_sprInfo, 300, 0x14, ServerListPoll),  // 31
    new Container(PSPR(600, 0, 0xa0, 0x1b8),     300, 0x14, SlotsPoll),  // 32
    new Container(PSPR(0x2f8, 0, 0xa0, 0x1b8),   300, 0x14, JoinInfoPoll),  // 33
    new Container(PSPR(0, 0x1b8, 0x118, 0x91),   0x14, 0x14, NULL),  // 34
    new Container(PSPR(0x118, 0x1b8, 0x118, 0x91), 0x14, 0x14, NULL),  // 35
};

#undef ESPR
#undef PSPR

// ===========================================================================
// Building and navigation

static int ChatEnter(Label* l);             // 0x4249f0

// 0x424570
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
    for (int i = 0; i < 36; i++)
        s_pEntry->AddChild(g_pEntryPage[i]);
    Button** b = g_pEntryBtn;
    Label** l = g_pEntryLabel;
    g_pEntryPage[4]->AddChild(b[0]);
    g_pEntryPage[4]->AddChild(b[1]);
    g_pEntryPage[4]->AddChild(b[2]);
    g_pEntryPage[5]->AddChild(b[3]);
    g_pEntryPage[5]->AddChild(b[4]);
    g_pEntryPage[5]->AddChild(b[5]);
    g_pEntryPage[6]->AddChild(b[6]);
    g_pEntryPage[11]->AddChild(b[7]);
    g_pEntryPage[13]->AddChild(s_pEdgeList);
    g_pEntryPage[14]->AddChild(s_pRoundsList);
    g_pEntryPage[14]->AddChild(l[0]);
    l[0]->color = g_crGreen2;
    g_pEntryPage[15]->AddChild(s_pBrainsList);
    g_pEntryPage[15]->AddChild(s_pTeamsList);
    g_pEntryPage[12]->AddChild(s_pTanksSlider);
    g_pEntryPage[12]->AddChild(s_pCashSlider);
    g_pEntryPage[16]->AddChild(b[8]);
    g_pEntryPage[16]->AddChild(b[16]);
    g_pEntryPage[17]->AddChild(b[9]);
    g_pEntryPage[17]->AddChild(b[17]);
    g_pEntryPage[18]->AddChild(b[10]);
    g_pEntryPage[18]->AddChild(b[18]);
    g_pEntryPage[19]->AddChild(b[20]);
    g_pEntryPage[20]->AddChild(b[11]);
    g_pEntryPage[20]->AddChild(b[19]);
    g_pEntryPage[21]->AddChild(b[12]);
    g_pEntryPage[21]->AddChild(b[21]);
    g_pEntryPage[22]->AddChild(b[13]);
    g_pEntryPage[22]->AddChild(b[22]);
    g_pEntryPage[23]->AddChild(b[14]);
    g_pEntryPage[23]->AddChild(b[23]);
    g_pEntryPage[24]->AddChild(b[15]);
    g_pEntryPage[24]->AddChild(b[24]);
    g_pEntryPage[34]->AddChild(l[4]);
    g_pEntryPage[34]->AddChild(l[5]);
    g_pEntryPage[34]->AddChild(l[6]);
    g_pEntryPage[34]->AddChild(l[7]);
    g_pEntryPage[34]->AddChild(l[8]);
    g_pEntryPage[33]->AddChild(s_pRadSlider);
    g_pEntryPage[33]->AddChild(s_pMaxPlayersSlider);
    g_pEntryPage[33]->AddChild(s_pGravitySlider);
    g_pEntryPage[33]->AddChild(l[2]);
    l[2]->font = g_hfArial12;
    l[2]->color = g_crWhite;
    g_pEntryPage[33]->AddChild(l[3]);
    l[3]->font = g_hfArial15;
    l[3]->color = g_crWhite;
    g_pEntryPage[25]->AddChild(b[25]);
    g_pEntryPage[26]->AddChild(b[26]);
    g_pEntryPage[27]->AddChild(b[27]);
    g_pEntryPage[35]->AddChild(l[9]);
    l[9]->color = g_crWhite;
    l[9]->font = g_hfArial12;
    g_pEntryPage[35]->AddChild(l[10]);
    l[10]->color = g_crWhite;
    l[10]->font = g_hfArial15;
    l[10]->onEnter = ChatEnter;
    g_pEntryPage[30]->AddChild(l[1]);
    l[1]->color = g_crWhite;
}

// 0x4249f0  Enter in the chat line
static int ChatEnter(Label* l)
{
    Trace("Send Chat");
    NetSendChat();
    return 1;
}

static void NewGameClick(Button*)   { SetupMenu(); }                        // 0x424a10

static void LoadClick(Button*)                                              // 0x424a20
{
    if (LoadGame())
        PostMessageA(g_hWndEntry, WM_BD_STORE, 0, 0);
}

static void NetworkClick(Button*)                                           // 0x424a40
{
    NetOpen();
    NetMenuInit();
    NetMenu();
}

void OptionsClick(Button*)          { ShowOptions(false); }                 // 0x424a50
static void QuitClick(Button*)      { PostQuitMessage(0); }                 // 0x424a60

static void LogoClick(Button*)                                              // 0x424a70
{
    g_pEntryPage[5]->StartShowHide(NULL);
    g_pEntryPage[11]->StartShowHide(NULL);
}

static void PlayLocalClick(Button*)                                         // 0x424a90
{
    g_Round.type = 0;
    g_nHumans = 1;
    PostMessageA(g_hWnd, WM_BD_STORE, 0, 0);
}

static void PlayHostClick(Button*)                                          // 0x424ac0
{
    g_Round.type = 1;
    PostMessageA(g_hWnd, WM_BD_STORE, 0, 0);
}

static void HostClick(Button*)                                              // 0x424ae0
{
    char name[256];
    g_Round.startTime = timeGetTime();
    sprintf(name, "%s's %s", g_szOwnerCallsign, g_szPlaces[bd_rand() % 12]);
    if (NetCreateSession(name, 0))
        HostMenu();
}

static void JoinClick(Button*)                                              // 0x424b50
{
    if (NetServerHost())
        NetLobbyHost();
    else
        PlayBoing();
}

static void ChatClick(Button*)      { ChatMenu(); }                         // 0x424b70

static void StartClick(Button*)                                             // 0x424b80
{
    NetStartGame();
    PostMessageA(g_hWnd, WM_BD_STORE, 0, 0);
}

static void ConnectClick(Button*)   { ConnectMenu(); }                      // 0x424ba0
static void BackClick(Button*)      { InitPages(true); }                    // 0x424bb0

static void NetBackClick(Button*)                                           // 0x424bc0
{
    KillTimer(g_hWnd, 2);
    NetOpen();
    NetMenuInit();
    NetMenu();
}

static void SessionBackClick(Button*)                                       // 0x424be0
{
    NetCloseServer();
    NetOpen();
    NetMenuInit();
    NetMenu();
}

static void HostBackClick(Button*)  { HostMenu(); }                         // 0x424c00
static void Click424c10(Button*)    { NetLeaveLobby(); }                       // 0x424c10
static void JoinedClick(Button*)    { JoinedMenu(); }                       // 0x424c20

static void NetDoneClick(Button*)                                           // 0x424c30
{
    NetClose();
    InitPages(true);
    SaveSettings();
}

static void CloseClick(Button*)                                             // 0x424c50
{
    g_lpDP->Close();
    ProtocolMenu();
}

// 0x424c60  a network game needs a callsign
static bool CheckCallsign(void)
{
    if (strlen(g_szOwnerCallsign) == 0) {
        ShowMessage("Please set your Online Callsign.\nBlank names suck hard.");
        return false;
    }
    return true;
}

static void SlotsClick(Button*)                                             // 0x424c90
{
    NetClose();
    SlotsMenu();
}

static void LobbyClick(Button*)                                             // 0x424ca0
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

static void IpxClick(Button*)                                               // 0x424d00
{
    if (CheckCallsign() && g_lpDP->InitializeConnection(g_pConn[0], 0) == 0) {
        ProtocolMenu();
        SaveSettings();
    }
}

static void TcpClick(Button*)                                               // 0x424d30
{
    if (CheckCallsign() && AskAddress((char*)"Enter TCPIP Address: (Blank to Host)", s_szTcpAddr, 0x40)
        && NetConnectTcp(s_szTcpAddr)) {
        ProtocolMenu();
        SaveSettings();
    }
}

static void ModemClick(Button*)                                             // 0x424d70
{
    if (CheckCallsign() && AskAddress((char*)"Enter Phone Number: (Blank to Host)", s_szPhone, 0x40)
        && NetConnectModem(s_szPhone)) {
        ProtocolMenu();
        SaveSettings();
    }
}

static void SerialClick(Button*)                                            // 0x424db0
{
    if (CheckCallsign() && g_lpDP->InitializeConnection(g_pConn[3], 0) == 0) {
        ProtocolMenu();
        SaveSettings();
    }
}

// 0x424de0  shows page p in its area. If the page it replaces has the same picture, the
// switch is immediate; otherwise both slide.
void EntrySetPage(int p)
{
    if (p < 0 || p >= 36)
        return;
    int old = s_nPageOf[s_nPageGroup[p]];
    if (p == old)
        return;
    s_nPageOf[s_nPageGroup[p]] = p;
    Container* page = g_pEntryPage[p];
    if (old >= 0 && old < 36) {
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

// 0x424e60  the main menu; keep: leave the other pages as they are (they slide out)
static void InitPages(bool keep)
{
    if (!keep) {
        for (int i = 4; i < 36; i++)
            g_pEntryPage[i]->state = 0;
        for (int i = 0; i < 7; i++)
            s_nPageOf[i] = 36;
    }
    for (int i = 4; i < 11; i++)
        EntrySetPage(i);
}

static void SetupMenu(void)                                                 // 0x424eb0
{
    EntrySetPage(16); EntrySetPage(6); EntrySetPage(12); EntrySetPage(13); EntrySetPage(14); EntrySetPage(15);
}

static void NetMenu(void)                                                   // 0x424ef0
{
    NetMenuInit();
    EntrySetPage(25); EntrySetPage(28); EntrySetPage(34); EntrySetPage(8); EntrySetPage(9); EntrySetPage(10);
}

static void SlotsMenu(void)                                                 // 0x424f40
{
    InitSlotNames();
    EntrySetPage(17); EntrySetPage(32); EntrySetPage(12); EntrySetPage(13); EntrySetPage(14); EntrySetPage(15);
}

static void ProtocolMenu(void)                                              // 0x424f90
{
    SessionListInit();
    EntrySetPage(18); EntrySetPage(29); EntrySetPage(7); EntrySetPage(8); EntrySetPage(9); EntrySetPage(10);
}

void HostMenu(void)                                                  // 0x424fe0
{
    EntrySetPage(21); EntrySetPage(33); EntrySetPage(12); EntrySetPage(13); EntrySetPage(14); EntrySetPage(15);
}

void ClientMenu(void)                                                  // 0x425020
{
    EntrySetPage(26); EntrySetPage(30); EntrySetPage(35); EntrySetPage(8); EntrySetPage(9); EntrySetPage(10);
}

static void ChatMenu(void)                                                  // 0x425060
{
    EntrySetPage(22); EntrySetPage(30); EntrySetPage(35); EntrySetPage(8); EntrySetPage(9); EntrySetPage(10);
}

void SessionMenu(void)                                               // 0x4250a0
{
    ServerMenuInit();
    EntrySetPage(19); EntrySetPage(31); EntrySetPage(7); EntrySetPage(8); EntrySetPage(9); EntrySetPage(10);
}

void JoinedMenu(void)                                                // 0x4250f0
{
    EntrySetPage(23); EntrySetPage(33); EntrySetPage(12); EntrySetPage(13); EntrySetPage(14); EntrySetPage(15);
}

void LobbyClientMenu(void)                                                  // 0x425130
{
    EntrySetPage(27); EntrySetPage(30); EntrySetPage(35); EntrySetPage(8); EntrySetPage(9); EntrySetPage(10);
}

static void ConnectMenu(void)                                               // 0x425170
{
    EntrySetPage(24); EntrySetPage(30); EntrySetPage(35); EntrySetPage(8); EntrySetPage(9); EntrySetPage(10);
}

// ===========================================================================
// Set-up selections: v < 0 returns the current choice, otherwise sets it

static int EdgeSelect(int v)                                                // 0x4251b0
{
    if (v < 0)
        return g_nEdge;
    if (v > 4)
        v = 4;
    return g_nEdge = v;
}

static int RoundsSelect(int v)                                              // 0x4251d0
{
    if (v < 0)
        return s_nRoundsIdx;
    if (v > 7)
        v = 7;
    s_nRoundsIdx = v;
    g_nRounds = s_nRoundsTable[v];
    return v;
}

static int BrainsSelect(int v)                                              // 0x425200
{
    if (v < 0)
        return g_nBrains;
    if (v > 4)
        v = 4;
    return g_nBrains = v;
}

static int TeamsSelect(int v)                                               // 0x425220
{
    if (v < 0)
        return g_nTeams;
    if (v > 4)
        v = 4;
    return g_nTeams = v;
}

// 0x425240  2-8 tanks, never fewer than the humans; the network limit follows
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

static int CashSelect(int v)                                                // 0x4252a0
{
    if (v < 0)
        return g_nStartCash / 1000 - 1;
    g_nStartCash = v > 9 ? 10000 : (v + 1) * 1000;
    return g_nStartCash / 1000 - 1;
}

static int RadSelect(int v)                                                 // 0x425300
{
    if (v < 0)
        return g_nRadLimit / 75 - 1;
    g_nRadLimit = v > 7 ? 600 : (v + 1) * 75;
    return g_nRadLimit / 75 - 1;
}

static int MaxPlayersSelect(int v)                                          // 0x425360
{
    if (v < 0)
        return g_nMaxPlayers - 2;
    if (v > g_nTanks - 2)
        v = g_nTanks - 2;
    g_nMaxPlayers = v + 2;
    NetUpdateSettings();
    return g_nMaxPlayers - 2;
}

static int GravitySelect(int v)                                             // 0x4253a0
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
