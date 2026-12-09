// input.h - battle screen mouse and keyboard handling, and the toolbar buttons (original module
// 0x408120-0x40942f).

#ifndef INPUT_H
#define INPUT_H

#include "blast.h"

// Click areas of the control panel pages, relative to the panel (PANEL_X, PANEL_Y).
extern RECT g_rcAimCtl[12];         // 0x430328  page 3: bearing +/-, bearing dial, elevation +/-,
                                    //           elevation dial, elevation bar, power bar,
                                    //           power +10/-10/+1/-1
extern RECT g_rcWeaponCtl[6];       // 0x4303e8  page 2: select, scroll -5/-1/+1/+5, the list
extern RECT g_rcItemCtl[3];         // 0x430458  pages 4-7: the three items of the group
extern RECT g_rcSeeCtl[8];          // 0x430488  page 0: a box per player
extern RECT g_rcPickCtl[8];         // 0x430508  page 1: a box per player
// Toolbar buttons on the screen; {-1,-1,-1,-1} where there is none.
extern RECT g_rcTool[21];           // 0x430ae0  2-5 item pages, 8 help, 10-12 pages 1-3, 13 fire,
                                    //           14 panel down, 16 options, 20 the fire cover

extern int  g_nDrag;                // 0x43203c  what the mouse drags: 0 the camera, 0x102 bearing
                                    //           dial, 0x105 elevation dial, 0x106 elevation bar,
                                    //           0x107 power bar, 0x200 aim in the world,
                                    //           other 0x2xx power in the world; -1 nothing
extern int  g_nToolDown;            // 0x43a9a4  toolbar button drawn pressed, 0 none
extern int  g_n43a9a0;              // 0x43a9a0  cleared with g_nToolDown
extern int  g_bFireCover;           // 0x43a9a8  the cover over the fire button is open
extern int  g_nDragAngle;           // 0x489204  view angle when the camera drag began
extern int  g_nDragX;               // 0x489210  mouse position when the drag began
extern int  g_nDragY;               // 0x489214
extern int  g_nDragPower;           // 0x489218  power when the drag began
extern int  g_nDragTilt;            // 0x489240  view tilt when the camera drag began
extern int  g_nDragBearing;         // 0x489244  bearing when the drag began
extern int  g_nDragElevation;       // 0x489248  elevation when the drag began

int     PanelClick(int x, int y, int button);                       // 0x408120
int     SeeClick(int x, int y);                                     // 0x4081c0
int     PickClick(int x, int y);                                    // 0x408240
int     AimClick(int x, int y);                                     // 0x4082c0
int     WeaponClick(int x, int y);                                  // 0x408510
int     ItemClick(int x, int y);                                    // 0x408700
int     PlayerBarClick(int x, int y);                               // 0x4087a0
int     ToolClick(int x, int y);                                    // 0x408880
int     WorldClick(int x, int y);                                   // 0x408bd0
void    PanelDrag(int x, int y);                                    // 0x408ca0
void    CameraDrag(int x, int y);                                   // 0x408e00
void    AimDrag(int x, int y);                                      // 0x408f10
void    BattleKey(unsigned key);                                    // 0x409020
void    PresentTool(int i);                                         // 0x409150
void    PressTool(short i);                                         // 0x409180
void    ReleaseTool(void);                                          // 0x4092e0
void    DrawTools(void);                                            // 0x409400

#endif
