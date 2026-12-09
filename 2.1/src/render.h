// render.h - the battlefield renderer (render.cpp, terrain.cpp; original 0x414630-0x41831f).

#ifndef RENDER_H
#define RENDER_H

#define VIEW_W 0x20c                // the views are VIEW_W x 0x1e0 pixels
#define VIEW_H 0x1e0

enum { DIRTY_VIEW = 0x001, DIRTY_TANKS = 0x002, DIRTY_SUPPLIES = 0x008 };   // g_nBattleDirty

extern int   g_nViewCos;            // 0x45d140  1024 * cos(g_nViewAngle)
extern int   g_nTiltCos;            // 0x45d144  1024 * cos(g_nTilt)
extern int   g_nViewSin;            // 0x45d148
extern int   g_nTilt;               // 0x4561f8  0-90 degrees
extern int   g_nViewAngle;          // 0x49e2d4  0-359 degrees
extern int   g_nHorizonY;           // 0x49dea4  screen row of the map's middle
extern int   g_nBattleDirty;        // 0x49dea0  DIRTY_*: what the next frame redraws
extern RECT  g_rcSelect;            // 0x49e2d8  framed in red when right >= 0
extern short g_nHorizon[VIEW_W];    // 0x49dea8  lowest row drawn so far in each column
extern int   g_nViewPitch;          // 0x49d250
extern int   g_nPitchLess1;         // 0x465068
extern int   g_nPitchPlus1;         // 0x46506c
extern BYTE* g_pDepthBits;          // 0x49e2c0
extern BYTE* g_pTerrainBits;        // 0x49e2c4
extern const BYTE g_byTankColor[8][4];  // 0x455fb8  palette base of each tank colour

void    BuildArenaTable(void);                                  // 0x414650
void    SetupView(void);                                        // 0x4146f0
void    DrawTerrain(void);                                      // 0x414900
void    DrawSpeech(HDC hdc);                                    // 0x414a80
void    MakeShading(void);                                      // 0x414c30
void    SetViewAngle(int deg);                                  // 0x414ce0
void    SetTilt(int deg);                                       // 0x414d60  0-90
void    DrawShield(int sx, int sy, int depth, int tank);        // 0x415540
void    DrawFlicker(int sx, int sy, int depth);                 // 0x415720
void    DrawPip(int sx, int sy, int depth);                     // 0x415850
void    DrawTurnMarker(int sx, int sy, int depth);              // 0x415970
void    DrawCrate(int sx, int sy, int depth);                   // 0x415ad0
void    DrawWreck(int sx, int sy, int depth);                   // 0x415c40
void    DrawMine(int sx, int sy, int depth);                    // 0x415db0
void    DrawTankBody(DDSURFACEDESC dd, int sx, int sy, int depth, int tank); // 0x415f20
void    DrawShotImage(int sx, int sy, BYTE depth, int frame);   // 0x416190

#endif
