// render.h - the battlefield renderer (render.cpp, terrain.cpp; original 0x413e40-0x417b1f).

#ifndef RENDER_H
#define RENDER_H

#define VIEW_W 0x20c                // the views are VIEW_W x 0x1e0 pixels
#define VIEW_H 0x1e0

enum { DIRTY_VIEW = 0x001, DIRTY_TANKS = 0x002, DIRTY_SUPPLIES = 0x008 };   // g_nBattleDirty

extern int   g_nViewCos;            // 0x45a810  1024 * cos(g_nViewAngle)
extern int   g_nTiltCos;            // 0x45a814  1024 * cos(g_nTilt)
extern int   g_nViewSin;            // 0x45a818
extern int   g_nTilt;               // 0x4539f0  0-90 degrees
extern int   g_nViewAngle;          // 0x49b9a4  0-359 degrees
extern int   g_nHorizonY;           // 0x49b574  screen row of the map's middle
extern int   g_nBattleDirty;        // 0x49b570  DIRTY_*: what the next frame redraws
extern RECT  g_rcSelect;            // 0x49b9a8  framed in red when right >= 0
extern short g_nHorizon[VIEW_W];    // 0x49b578  lowest row drawn so far in each column
extern int   g_nViewPitch;          // 0x49a920
extern int   g_nPitchLess1;         // 0x462738
extern int   g_nPitchPlus1;         // 0x46273c
extern BYTE* g_pDepthBits;          // 0x49b990
extern BYTE* g_pTerrainBits;        // 0x49b994
extern const BYTE g_byTankColor[8][4];  // 0x453780  palette base of each tank colour

void    BuildArenaTable(void);                                  // 0x413e50
void    SetupView(void);                                        // 0x413ef0
void    DrawTerrain(void);                                      // 0x414100
void    DrawSpeech(HDC hdc);                                    // 0x414280
void    MakeShading(void);                                      // 0x414430
void    SetViewAngle(int deg);                                  // 0x4144e0
void    SetTilt(int deg);                                       // 0x414560  0-90
void    DrawShield(int sx, int sy, int depth, int tank);        // 0x414d40
void    DrawFlicker(int sx, int sy, int depth);                 // 0x414f20
void    DrawPip(int sx, int sy, int depth);                     // 0x415050
void    DrawTurnMarker(int sx, int sy, int depth);              // 0x415170
void    DrawCrate(int sx, int sy, int depth);                   // 0x4152d0
void    DrawWreck(int sx, int sy, int depth);                   // 0x415440
void    DrawMine(int sx, int sy, int depth);                    // 0x4155b0
void    DrawTankBody(DDSURFACEDESC dd, int sx, int sy, int depth, int tank); // 0x415720
void    DrawShotImage(int sx, int sy, BYTE depth, int frame);   // 0x415990

#endif
