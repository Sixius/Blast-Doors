// panel.h - the battle screen's tool panel (original module 0x415f70-0x4174cf).

#ifndef PANEL_H
#define PANEL_H

#include "blast.h"

// Sprite frames in "sprites": left, top, width, height.
struct SpriteRect { int x, y, w, h; };

extern SpriteRect g_rcSprites[63];                                  // 0x430c30
extern int   g_nTurnTime;           // 0x4310f0  time left in the human's turn (1024 per light)
extern int   g_nToolAnim;           // 0x432044  status box animation frame, -1 none
extern View* g_pToolAnim;           // 0x4886b0
extern int   g_nToolMode;           // 0x4886c0  2: the aim gauges are shown

void    SaveScreenshot(void);                                       // 0x415f70  F12
void    DrawToolPanel(BYTE what);                                   // 0x416160  1 gauges, 2 player
                                                                    // bar, 4 status, 8 turn lights
void    DrawSprite(int index, int x, int y);                        // 0x4169e0
void    DrawSpritePressed(int index, int x, int y);                 // 0x416ad0
void    ShowGameOver(void);                                         // 0x416d20  the human is out
int     LoadToolAnim(void);                                         // 0x417200  'toolanim'
void    PresentWorld(void);                                         // 0x4173b0  world view and
                                                                    // panel to the screen

#endif
