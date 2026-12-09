// entry.h - the entry screen: main menu and new-game settings (original 0x4174d0-0x418cea).

#ifndef ENTRY_H
#define ENTRY_H

class PixButton;
class Pen;

// Panels (bits of g_dwEntryPanels). 0-6 come from "entry1", 7-14 from "entry2".
enum {
    PANEL_MENU = 0,         // New / Load / Net Play
    PANEL_MENU2,            // Options / Help / Quit
    PANEL_TITLE,            // "Blast Doors" column
    PANEL_TANK,
    PANEL_COPYRIGHT,
    PANEL_WWW,
    PANEL_BOMBER,
    PANEL_NETMODE,          // Local / Online / Cancel (never shown in 1.1b)
    PANEL_NETWORK,          // "Coming soon: Network Blast Doors" + Cancel
    PANEL_FEEDME,           // shareware plea, replaces Options/Help/Quit
    PANEL_BEGIN,            // Begin / Cancel
    PANEL_PLAYERS,          // Opponents and Money
    PANEL_TERRAIN,          // Terrain edge
    PANEL_CAMPAIGN,         // player name and Rounds
    PANEL_AI                // Brains and Teamwork
};

// Command ids: the picture's row in "Entrybut" (55 pixels each)
enum {
    IDB_NEW, IDB_LOAD, IDB_NETPLAY, IDB_OPTIONS, IDB_HELP, IDB_QUIT,
    IDB_NETCANCEL, IDB_BEGIN, IDB_BEGINCANCEL, IDB_LOCAL, IDB_ONLINE, IDB_NETMODECANCEL,
    IDB_FEEDME, IDB_FEEDMEPANEL
};

extern int        g_nRoundsChoice;      // 0x4886f0  0-7: 1, 5, 10, 25, 50, 100, 250, unlimited
extern int        g_nPanelAnim[15];     // 0x4886f8  per panel during a transition: panel replacing it, or -1
extern int        g_nEntryDrag;         // 0x488734  hotspot being dragged over (0 none)
extern int        g_nBrains;            // 0x488738  AI brains 0-4
extern int        g_nTerrainEdge;       // 0x48873c  0 void, 1 rock, 2 wrap, 3 boing, 4 surprise me
extern int        g_nPlayers;           // 0x488740  opponents + humans
extern int        g_nRound;             // 0x488744  round number: 1 from Begin, +1 by EndRound
extern int        g_nOpponents;         // 0x488748  1-7
extern PixButton* g_apEntryButtons[14]; // 0x488750
extern int        g_nHumans;            // 0x488788  1
extern int        g_nTeamwork;          // 0x488790  AI teamwork 0-4
extern HFONT      g_hfontArial;         // 0x488798  Arial 15, created on the first visit
extern int        g_nProfile;           // 0x48879c  player record (0x43a348 + n * 0xca)
extern View*      g_pEntry1;            // 0x4887a0  "entry1": main menu panels
extern View*      g_pEntry2;            // 0x4887a4  "entry2": new-game panels
extern View*      g_pEntryButtonSheet;  // 0x4887a8  "Entrybut"
extern int        g_nEntryAnim;         // 0x4887ac  transition frames left (10 -> 0)
extern int        g_bCursorBlink;       // 0x4887b0
extern int        g_nStartMoney;        // 0x488a5c  1000-10000
extern char       g_szPlayerName[32];   // 0x431500  "The Human"
extern DWORD      g_dwEntryPanels;      // 0x431520  panels shown

int     EnterEntryScreen(void);                                     // 0x4174d0
void    LeaveEntryScreen(void);                                     // 0x417630
void    DrawVersion(void);                                          // 0x4176d0
void    CreateEntryButtons(void);                                   // 0x4177e0
void    DestroyEntryButtons(void);                                  // 0x417940
LRESULT EntryWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);    // 0x417970
void    TypeNameChar(char c);                                       // 0x417dd0
void    DrawEntryScreen(void);                                      // 0x417ec0
void    SwitchPanels(DWORD panels);                                 // 0x4181a0
void    EnableEntryButtons(void);                                   // 0x418250
void    Frame3D(Pen* pen, int left, int top, int right, int bottom);    // 0x418330
void    DrawMarker(int x, int y);                                   // 0x418390
void    DrawOpponents(int present);                                 // 0x418400
void    DrawMoney(int present);                                     // 0x418490
void    DrawTerrainEdge(int present);                               // 0x418530
void    DrawRounds(int present);                                    // 0x418670
void    DrawBrains(int present);                                    // 0x4187b0
void    DrawTeamwork(int present);                                  // 0x418850
void    DrawPlayerName(int present);                                // 0x4188f0
int     EntryClick(int x, int y, int down, HWND hWnd, int drag);    // 0x418ac0

#endif
