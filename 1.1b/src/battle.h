// battle.h - the battle screen (original module 0x41bca0-0x41d0bf) and the globals the battle
// modules share. Each global is defined in the module named in its comment.

#ifndef BATTLE_H
#define BATTLE_H

#include "blast.h"

class Sound;
class View;
class Pen;

// The world views are 524x480 (VIEW_W x VIEW_H) and are addressed with a fixed row length of
// VIEW_W bytes. The depth buffer is stored bottom-up.
#define VIEW_W      0x20c
#define VIEW_H      0x1e0

// Clock (0x0c bytes, clock module 0x407f80-0x40805f): timeGetTime() at the start, now, and at
// the frame before.
struct Clock {
    DWORD start;                    // +0x00
    DWORD now;                      // +0x04
    DWORD last;                     // +0x08
};

// battle.cpp
extern View*  g_pTerrainView;       // 0x439a04  terrain and tanks; bits also in g_pTerrainBits
extern View*  g_pWorldView;         // 0x439a08  the frame: terrain plus shots and blasts
extern View*  g_pStripView;         // 0x439a0c  512x126
extern View*  g_pBackdrop;          // 0x439a10  sky behind the terrain (back1..back4)
extern View*  g_pDepthView;         // 0x439a20  depth of each terrain pixel; bits in g_pDepthBits
extern BYTE*  g_pDepthBits;         // 0x4421f0
extern BYTE*  g_pTerrainBits;       // 0x4421f4
extern int    g_nFrame;             // 0x489254  battle time in 75 ms ticks
extern int    g_bHumanOut;          // 0x489264  the human is out: the computers fight on unhindered
extern DWORD  g_dwLastTick;         // 0x48920c  clock time of the last 75 ms tick
extern int    g_bMusicOn;           // 0x48924c  play music in battle (toggled by a chat code)
extern int    g_n48926c;            // 0x48926c  nonzero: a click in the world does not start a
                                    //           camera drag
extern int    g_nWorldDirty;        // 0x489270  world redraw: 1|2 terrain, 4 tanks, 8 frame
extern int    g_nShake;             // 0x489274  screen shake (a blast near the human)
extern int    g_bAnimate;           // 0x432034  animate blasts (0 once the human is out)
extern int    g_nToolDirty;         // 0x48927c  tool panel redraw (DrawToolPanel bits)
extern DWORD  g_dwTurnStart;        // 0x489258  clock time the human's turn began
extern int    g_nTurnLength;        // 0x43202c  length of the human's turn, 62464 (0x200 after
                                    //           the "sbullock" code)
void    StartBattle(void);                                          // 0x41bca0  screen mode 4
void    FreeBattleViews(void);                                      // 0x41beb0
LRESULT BattleWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam); // 0x41c140
void    SlidePanel(void);                                           // 0x41c300
void    HumanBackIn(void);                                          // 0x41c3a0
void    HumanOut(void);                                             // 0x41c3c0  the human is out: the
                                                                    // computers play on, unanimated
void    KillPlayer(int i);                                          // 0x41c3e0
void    BattleFrame(void);                                          // 0x41c470
int     BattleClick(int x, int y, int left);                        // 0x41c910
void    BattleMouseMove(int x, int y, int button);                  // 0x41c9c0
void    ChatChar(BYTE ch);                                          // 0x41ca50

// game.cpp (0x402610-0x402c1f)
extern int    g_bNewTurn;           // 0x432030  the human's turn timer restarts on the next frame
void    ResetBattle(void);                                          // 0x402610
void    StartTicks(void);                                           // 0x402710
int     SaveGameDialog(void);                                       // 0x402970
int     LoadGameDialog(void);                                       // 0x402a40
void    Debug_LogShot(void);                                        // 0x402b10

// clock.cpp
extern Clock* g_pClock;             // 0x43a99c
extern int    g_nGravity;           // 0x42d848  10
extern int    g_nViewTilt;          // 0x42d84c  view elevation in degrees, 45 (90 = from above)
extern int    g_nViewAngle;         // 0x4885f4  view rotation in degrees

// view.cpp (world view, 0x40ef20-0x41056f)
extern int    g_nViewCosA;          // 0x43b9b4  g_nCos1024[g_nViewAngle]
extern int    g_nViewCosT;          // 0x43b9b8  g_nCos1024[g_nViewTilt]
extern int    g_nViewSinA;          // 0x43b9bc  g_nSin1024[g_nViewAngle]
extern int    g_nViewSinT;          // 0x43b9c0  g_nSin1024[g_nViewTilt]
extern int    g_nViewY;             // 0x4881c8  screen y of the middle of the map
extern RECT   g_rcWorld;            // 0x42ff80  the world view on the screen
extern RECT   g_rcTankName[8];      // 0x4874f8  where each tank's name was last drawn
void    DrawWorld(BYTE what);                                       // 0x40ef20  what: g_nWorldDirty bits
void    DrawFrame(void);                                            // 0x40f540
short   TankAt(int x, int y);                                       // 0x410440  player under the
                                                                    // screen point, 8 none
bool    InWorldView(int x, int y);                                  // 0x4104e0

// shot.cpp
extern int    g_nShotsFlying;       // 0x43b9c4

void    PlaySfx(Sound* s);                                          // 0x41ca30

#endif
