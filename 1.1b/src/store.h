// store.h - the warehouse (store) screen, where the human shops before each game
// (original 0x419940-0x41b37f).

#ifndef STORE_H
#define STORE_H

#include "player.h"

extern DWORD  g_dwGameSeed;             // 0x487578  timeGetTime() when the game started
extern int    g_nBoardFrame;            // 0x48890c  order board slide: 0 down .. 10 up
extern RECT   g_rcStoreRow[12];         // 0x488910  click areas of the rows on the page
extern Player g_StorePlayer;            // 0x488840  the order being written
extern int    g_nStoreSel;              // 0x488a50  row last clicked (its description shown), -1 none
extern int    g_nStorePage;             // 0x488a54  1 ammo, 2 other, 3 gear, 4 extras; 0 board down
extern int    g_nStoreRows;             // 0x488a58  rows on the page
extern int    g_bBoardUp;               // 0x488a60
extern View*  g_pStore;                 // 0x488a64  "store": the warehouse
extern View*  g_pBoard;                 // 0x488a68  "board": the order board, written on
extern int    g_nTurnOrder[8];          // 0x489220
extern int    g_n489268;                // 0x489268  cleared when a game starts
extern int    g_nEdgeType;              // 0x4885f0  terrain edge for this game (0-3)

int     StartGame(void);                                        // 0x419940
int     OrderDone(void);                                        // 0x419cb0
void    FreeStore(void);                                        // 0x419dd0
LRESULT StoreWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);    // 0x419e30
int     StoreClick(int x, int y, int add);                      // 0x419f60
void    DrawStore(void);                                        // 0x41a2e0
void    PresentStore(void);                                     // 0x41b0d0
void    LoadOrder(Player* p);                                   // 0x41b280  from blast.cfg
void    SaveOrder(Player* p);                                   // 0x41b2e0  to blast.cfg

#endif
