// render.h - the battlefield renderer (render.cpp, terrain.cpp; original 0x4145f0-0x4182df).

#ifndef RENDER_H
#define RENDER_H

#define VIEW_W 0x20c                // the views are VIEW_W x 0x1e0 pixels
#define VIEW_H 0x1e0

enum { DIRTY_VIEW = 0x001, DIRTY_TANKS = 0x002, DIRTY_SUPPLIES = 0x008 };   // g_nBattleDirty

extern int   g_nViewCos;            // 0x45ca90  1024 * cos(g_nViewAngle)
extern int   g_nTiltCos;            // 0x45ca94  1024 * cos(g_nTilt)
extern int   g_nViewSin;            // 0x45ca98
extern int   g_nTilt;               // 0x455a50  0-90 degrees
extern int   g_nViewAngle;          // 0x49dc24  0-359 degrees
extern int   g_nHorizonY;           // 0x49d7f4  screen row of the map's middle
extern int   g_nBattleDirty;        // 0x49d7f0  DIRTY_*: what the next frame redraws
extern RECT  g_rcSelect;            // 0x49dc28  framed in red when right >= 0
extern short g_nHorizon[VIEW_W];    // 0x49d7f8  lowest row drawn so far in each column
extern int   g_nViewPitch;          // 0x49cba0
extern int   g_nPitchLess1;         // 0x4649b8
extern int   g_nPitchPlus1;         // 0x4649bc
extern BYTE* g_pDepthBits;          // 0x49dc10
extern BYTE* g_pTerrainBits;        // 0x49dc14
extern const BYTE g_byTankColor[8][4];  // 0x4557e0  palette base of each tank colour

void    BuildArenaTable(void);                                  // 0x414610
void    SetupView(void);                                        // 0x4146b0
void    DrawTerrain(void);                                      // 0x4148c0
void    DrawSpeech(HDC hdc);                                    // 0x414a40
void    MakeShading(void);                                      // 0x414bf0
void    SetViewAngle(int deg);                                  // 0x414ca0
void    SetTilt(int deg);                                       // 0x414d20  0-90
void    DrawShield(int sx, int sy, int depth, int tank);        // 0x415500
void    DrawFlicker(int sx, int sy, int depth);                 // 0x4156e0
void    DrawPip(int sx, int sy, int depth);                     // 0x415810
void    DrawTurnMarker(int sx, int sy, int depth);              // 0x415930
void    DrawCrate(int sx, int sy, int depth);                   // 0x415a90
void    DrawWreck(int sx, int sy, int depth);                   // 0x415c00
void    DrawMine(int sx, int sy, int depth);                    // 0x415d70
void    DrawTankBody(DDSURFACEDESC dd, int sx, int sy, int depth, int tank); // 0x415ee0
void    DrawShotImage(int sx, int sy, BYTE depth, int frame);   // 0x416150

#endif
