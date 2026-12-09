// render.cpp - the battlefield renderer (original module 0x414630-0x41831f; the C part,
// 0x414650-0x41627f, is here, the hand-written assembly is in terrain.cpp).
//
// Four views of 0x20c x 0x1e0 pixels are drawn into (battle.cpp makes and locks them):
//   g_ddsdTerrain  the terrain, with crates, wrecks and mines baked in
//   g_ddsdDepth    per pixel, how far from the viewer it is (0 near the top of the screen,
//                  bigger toward the viewer); a pixel is drawn only over a farther one
//   g_ddsdWorld    the frame: the terrain copied in, then tanks, shots and effects
//   g_ddsdSprites  Art/sprites.bmp, the source of every small image
// The view turns in whole degrees (g_nViewAngle) and tilts 0-90 degrees (g_nTilt). Map cells
// are drawn back to front from the far corner, which depends on the quadrant of the angle.
//
// The effects (0x4139d0-0x41462f) of this module are in effects.cpp; the shot drawing
// (0x416280-0x416aef) is at the end of this file.

#include <stdio.h>
#include <string.h>
#include "blast.h"
#include "widget.h"
#include "terrain.h"

int   g_nViewCos;                   // 0x45d140  1024 * cos(g_nViewAngle)
int   g_nTiltCos;                   // 0x45d144  1024 * cos(g_nTilt)
int   g_nViewSin;                   // 0x45d148
int   g_nTiltZ;                     // 0x45d14c  1024 * sin(g_nTilt): heights to screen rows
int   g_nTilt = 45;                 // 0x4561f8  0-90 degrees
int   g_nViewAngle;                 // 0x49e2d4  0-359 degrees
int   g_nHorizonY;                  // 0x49dea4  screen row of the map's middle
int   g_nBattleDirty;               // 0x49dea0  DIRTY_*
RECT  g_rcSelect = { 0, 0, -1, 0 }; // 0x49e2d8  framed in red when right >= 0

BYTE  s_bySkyDepth[0x1e0];          // 0x49d070  depth of each screen row before any cell
short s_wHorizonInit[VIEW_W];       // 0x49d258  lowest row of each column, the arena's edge
int   s_nArenaDepth[VIEW_W];        // 0x49d670  half-depth of the round arena per column
short g_nHorizon[VIEW_W];           // 0x49dea8  lowest row drawn so far in each column
int   g_nViewPitch;                 // 0x49d250  row length of the terrain view
int   g_nPitchLess1;                // 0x465068
int   g_nPitchPlus1;                // 0x46506c
BYTE* g_pDepthBits;                 // 0x49e2c0
BYTE* g_pTerrainBits;               // 0x49e2c4

// 0x456200  shade by slope: [height here - height of the neighbour] + 127. Cells facing the
// light are bright, slopes away from it dark. The last entry (a slope of +127) is the 0 after
// the table.
static const BYTE s_byShadeOfSlope[255] = {
    0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
    1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
    1, 1, 1, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 3, 3, 3, 3, 3, 3, 3, 3, 3,
    3, 3, 4, 4, 4, 4, 4, 4, 4, 5, 5, 5, 5, 6, 6, 6, 7, 7, 7, 8, 8, 9, 9, 10, 10, 11, 11, 12, 13,
    14, 15, 16, 17, 18, 19, 20, 20, 21, 21, 22, 22, 23, 23, 22, 22, 22, 21, 21, 21, 20, 20, 20, 20,
    19, 19, 19, 19, 19, 19, 19, 18, 18, 18, 18, 18, 18, 18, 18, 18, 18, 18, 17, 17, 17, 17, 17, 17,
    17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16,
    16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16,
    16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16,
    16, 16, 16, 16, 15, 15, 15, 15, 15, 0
};

// 0x455fb8  the base palette index of each tank colour (a 32-shade ramp from there), 4 bytes apart
const BYTE g_byTankColor[8][4] = {
    { 52 }, { 80 }, { 104 }, { 144 }, { 176 }, { 24 }, { 200 }, { 216 }
};

// 0x414650  the outline of the round arena: for each screen column, half its depth
// (32 * sqrt(0x2010^2 - (32 * column from the middle)^2) * 254 / 256, by stepping the circle).
void BuildArenaTable(void)
{
    int x2 = 0, r = 0x2020, r2 = 0x4080400, x = 0;
    int* lo = &s_nArenaDepth[0x105];
    int* hi = &s_nArenaDepth[0x106];
    do {
        while (0x4040100 - x2 * 0x400 < r2) {
            r2 -= r;
            r--;
            r2 -= r;
        }
        x2 += x;
        int v = r * 0xfe >> 8;
        *lo-- = v;
        x++;
        *hi++ = v;
        x2 += x;
    } while (lo > &s_nArenaDepth[5]);
    for (int k = x; k < 0x106; k++) {
        s_nArenaDepth[0x105 - k] = 0;
        s_nArenaDepth[0x106 + k] = 0;
    }
}

// 0x4146f0  screen position, depth and drawn height of every cell for the current angle and
// tilt; the sky's depth per row; the arena's lower edge per column
void SetupView(void)
{
    g_nHorizonY = g_nTilt + 250;
    int dSin = g_nViewSin * 4, dCos = g_nViewCos * 4;
    int c = g_nViewSin * -0xfe;
    int rowCos = g_nViewCos * -0xfe;
    Cell* p = &g_Map[0][0];
    for (int x = 0; x < MAP_SIZE; x++) {
        int v = rowCos + g_nViewSin * -0xfe;
        int u = g_nViewCos * -0xfe;
        for (int y = 0; y < MAP_SIZE; y++, p++) {
            if (!p->outside) {
                int d = ((v >> 10) * g_nTiltZ >> 11) + 0x80;
                p->depth = d < 0 ? 0 : d < 0x100 ? (BYTE)d : 0xff;
                p->sx = (short)((u - c) >> 10) + 0x103;
                p->sy = (short)(((v >> 10) * g_nTiltCos) >> 10) + (short)g_nHorizonY;
                p->drawHeight = (BYTE)((int)(p->height * g_nTiltZ) >> 10);
            }
            u += dCos;
            v += dSin;
        }
        c += dSin;
        rowCos += dCos;
    }

    int top = 0;
    int h = g_nHorizonY;
    if (h > 0) {
        memset(s_bySkyDepth, 0, h);
        top = h;
    }
    if (g_nTilt == 90) {
        if (top < 0x1e0)
            memset(s_bySkyDepth + top, 0xff, 0x1e0 - top);
    } else {
        int t = g_nTan[g_nTilt];
        if (top < 0x1e0) {
            int acc = t * top;
            for (BYTE* q = s_bySkyDepth + top; q < s_bySkyDepth + 0x1e0; q++, acc += t) {
                int d = ((acc - t * h) >> 11) + 0x80;
                *q = d < 0x100 ? (BYTE)d : 0xff;
            }
        }
    }
    for (int i = 0; i < VIEW_W; i++) {
        short y = (short)(g_nTiltCos * s_nArenaDepth[i] >> 15) + (short)h;
        s_wHorizonInit[i] = y > 0x1d8 ? 0x1d8 : y;
    }
}

// 0x414900  the terrain view: sky depth first, then every cell from the back, then the
// objects that lie on the ground
// QUIRK: the depth view's rows are stepped with the terrain view's pitch.
void DrawTerrain(void)
{
    g_pDepthBits = (BYTE*)g_ddsdDepth.lpSurface;
    g_nViewPitch = g_ddsdTerrain.lPitch;
    g_nPitchLess1 = g_nViewPitch - 1;
    g_nPitchPlus1 = g_nViewPitch + 1;
    g_pTerrainBits = (BYTE*)g_ddsdTerrain.lpSurface;
    for (int r = 0; r < 0x1e0; r++)
        memset(g_pDepthBits + r * g_nViewPitch, s_bySkyDepth[r], 0x20c);
    memcpy(g_nHorizon, s_wHorizonInit, sizeof g_nHorizon);
    switch (g_nViewAngle / 90) {
    case 0:
        for (int x = MAP_SIZE - 1; x >= 0; x--)
            for (int y = MAP_SIZE - 1; y >= 0; y--)
                DRAW_CELL(&g_Map[x][y]);
        break;
    case 1:
        for (int y = MAP_SIZE - 1; y >= 0; y--)
            for (int x = 0; x < MAP_SIZE; x++)
                DRAW_CELL(&g_Map[x][y]);
        break;
    case 2:
        for (int x = 0; x < MAP_SIZE; x++)
            for (int y = 0; y < MAP_SIZE; y++)
                DRAW_CELL(&g_Map[x][y]);
        break;
    case 3:
        for (int y = 0; y < MAP_SIZE; y++)
            for (int x = MAP_SIZE - 1; x >= 0; x--)
                DRAW_CELL(&g_Map[x][y]);
        break;
    }
    DrawGroundObjects();
}

// 0x414a80  each tank's speech over it (over its wreck once dead), and the selection frame
void DrawSpeech(HDC hdc)
{
    char s[68];
    SelectObject(hdc, g_hfFixedsys9);
    for (int i = 0; i < g_nTanks; i++) {
        Tank* t = GetTank(i);
        Object* at = t;
        if (!(t->flags & TANK_ALIVE)) {
            at = FindWreck(i);
            if (at == NULL)
                continue;
        }
        Cell& c = CellAt(at->x, at->y);
        int h = (at->z / CELL_UNITS) * g_nTiltZ;
        if (t->quipState == QUIP_TYPING)
            sprintf(s, "%s*", t->quip);
        else
            strcpy(s, t->quip);
        DrawShadowText(hdc, c.sx, c.sy - (h >> 10) - 20, s, g_crWhite, TA_CENTER);
    }
    if (g_rcSelect.right >= 0)
        FrameRect(hdc, &g_rcSelect, g_hbrRed);
}

// 0x414c30  the light on each cell, from its slope toward the next row and column (wrapping)
void MakeShading(void)
{
    for (int x = 0; x < MAP_SIZE; x++)
        for (int y = 0; y < MAP_SIZE; y++)
            g_Map[x][y].shade = s_byShadeOfSlope[g_Map[x][(y + 1) & 0x7f].height -
                                                 g_Map[(x + 1) & 0x7f][y].height + 127] + 100;
}

// 0x414ce0
void SetViewAngle(int deg)
{
    g_nViewAngle = deg;
    if (deg >= 360)
        g_nViewAngle = deg % 360;
    else if (deg < 0)
        g_nViewAngle = deg + ((359u - deg) / 360) * 360;
    g_nViewSin = g_nSin[g_nViewAngle];
    g_nViewCos = g_nCos[g_nViewAngle];
    g_nBattleDirty |= DIRTY_VIEW;
}

// 0x414d60
void SetTilt(int deg)
{
    g_nTilt = deg > 90 ? 90 : deg < 0 ? 0 : deg;
    g_nTiltZ = g_nSin[g_nTilt];
    g_nTiltCos = g_nCos[g_nTilt];
    g_nBattleDirty |= DIRTY_VIEW;
}

// --- sprites -----------------------------------------------------------------------------
// Each copies a piece of the sprite sheet where its pixels are not colour 5 (transparent)
// and the depth view says nothing nearer is there.

#define SPRITES     ((BYTE*)g_ddsdSprites.lpSurface)
#define SPRITE_P    g_ddsdSprites.lPitch
#define WORLD       ((BYTE*)g_ddsdWorld.lpSurface)
#define WORLD_P     g_ddsdWorld.lPitch
#define DEPTH       ((BYTE*)g_ddsdDepth.lpSurface)
#define DEPTH_P     g_ddsdDepth.lPitch
#define TERRAIN     ((BYTE*)g_ddsdTerrain.lpSurface)
#define TERRAIN_P   g_ddsdTerrain.lPitch

// 0x415540  a tank's shield: darkens the frame under a 20x20 sphere (g_byShieldMask) where
// the sprite sheet's animated shield pattern is 0. Weaker shields darken less.
void DrawShield(int sx, int sy, int depth, int tank)
{
    int y0 = sy - (g_nTilt / 35) * 3 - 10;
    int x0 = sx - 10;
    if (x0 < 0 || x0 >= 0x1f8 || y0 < 0 || y0 >= 0x1cc)
        return;
    Loadout* lo = GetTank(tank)->loadout;
    int cap = lo->cap[1];
    int shield = lo->Stat(1);
    int level = 3 - lo->Stat(1) * 4 / (lo->cap[1] + 1);
    if (level < 0)
        return;
    const BYTE* m = g_byShieldMask;
    BYTE* src = SPRITES + (level * SPRITE_P + 4 + (g_nFrame / 5) % 6) * 20;
    BYTE* dst = WORLD + WORLD_P * y0 + x0;
    BYTE* dep = DEPTH + DEPTH_P * y0 + x0;
    for (int r = 0; r < 20; r++) {
        for (int i = 0; i < 20; i++) {
            if (m[i] != 0xff && src[i] == 0 && dep[i] <= depth + m[i]) {
                int v = (dst[i] & 0x1f) * (0x20 - shield * 0x1e / (cap + 1));
                dst[i] = (BYTE)(v / 32) | 0x80;
            }
        }
        dst += WORLD_P;
        dep += DEPTH_P;
        src += SPRITE_P;
        m += 20;
    }
}

// 0x415720  a 10-pixel flicker (one of eight) standing on (sx, sy), shorter as the view tilts
void DrawFlicker(int sx, int sy, int depth)
{
    int x0 = sx - 5;
    if (sy < 0 || sy >= 0x1cd || x0 < 0 || x0 >= 0x202)
        return;
    int h = 10 - g_nTilt / 9;
    BYTE* src = SPRITES + (0x3c - h) * SPRITE_P + (bd_rand() & 7) * 10;
    BYTE* dst = WORLD + WORLD_P * sy + x0;
    BYTE* dep = DEPTH + DEPTH_P * sy + x0;
    for (int r = h; r < 20; r++) {
        for (int i = 0; i < 10; i++)
            if (dep[i] <= depth && src[i] != 5)
                dst[i] = src[i];
        dst += WORLD_P;
        dep += DEPTH_P;
        src += SPRITE_P;
    }
}

// 0x415850  smoke rising from a damaged tank, drawn upward from row sy
void DrawPip(int sx, int sy, int depth)
{
    int x0 = sx - 5;
    if (sy <= 0x13 || sy >= 0x1e0 || x0 < 0 || x0 >= 0x202)
        return;
    BYTE* src = SPRITES + SPRITE_P * 0x3b + (bd_rand() & 7) * 10;
    BYTE* dst = WORLD + WORLD_P * sy + x0;
    BYTE* dep = DEPTH + DEPTH_P * sy + x0;
    for (int r = g_nTilt / 6 + 5; r > 0; r--) {
        for (int i = 0; i < 10; i++)
            if (dep[i] <= depth && src[i] != 5)
                dst[i] = src[i];
        dep -= DEPTH_P;
        dst -= WORLD_P;
        src -= SPRITE_P;
    }
}

// 0x415970  the bobbing marker over the tank whose turn it is
void DrawTurnMarker(int sx, int sy, int depth)
{
    int x0 = sx - 10;
    int y0 = (2 - g_nTilt / 35) * 3 + sy;
    if (x0 < 0 || x0 >= 0x1f9 || y0 < 0 || y0 >= 0x1cc)
        return;
    unsigned bob = g_nFrame % 14;
    if (bob > 6)
        bob = 14 - bob;
    y0 = y0 - 0x44 + bob * 4;
    if (y0 < 0 || y0 >= 500)
        return;
    BYTE* src = SPRITES + ((g_nFrame & 7) + SPRITE_P * 14) * 20;
    BYTE* dst = WORLD + WORLD_P * y0 + x0;
    BYTE* dep = DEPTH + DEPTH_P * y0 + x0;
    for (int r = 0; r < 20; r++) {
        for (int i = 0; i < 20; i++)
            if (dep[i] <= depth && src[i] != 5)
                dst[i] = src[i];
        dep += DEPTH_P;
        dst += WORLD_P;
        src += SPRITE_P;
    }
}

// Crates, wrecks and mines are baked into the terrain view (and the depth view), seen from
// one of eight sides; row and col find the images in the sprite sheet.
static void DrawGroundSprite(int sx, int sy, BYTE depth, int row, int col)
{
    int k = 3 - g_nTilt / 23;
    int x0 = sx - 7;
    int y0 = k * 3 + sy - 13;
    if (x0 < 0 || x0 >= 0x1fe || y0 < 0 || y0 >= 0x1d2)
        return;
    BYTE d = depth;
    BYTE* src = SPRITES + (k * 14 + row) * SPRITE_P + col +
                ((g_nViewAngle / 45 + 4) % 8) * 14;
    BYTE* dst = TERRAIN + TERRAIN_P * y0 + x0;
    BYTE* dep = DEPTH + DEPTH_P * y0 + x0;
    for (int r = 0; r < 14; r++) {
        for (int i = 0; i < 14; i++) {
            if (dep[i] <= d && src[i] != 5) {
                dst[i] = src[i];
                dep[i] = d;
            }
        }
        src += SPRITE_P;
        dst += TERRAIN_P;
        dep += DEPTH_P;
        if (r & 1)
            d++;
    }
}

// 0x415ad0
void DrawCrate(int sx, int sy, int depth) { DrawGroundSprite(sx, sy, (BYTE)depth, 0x50, 0xcc); }
// 0x415c40
void DrawWreck(int sx, int sy, int depth) { DrawGroundSprite(sx, sy, (BYTE)depth, 0xa0, 0x5c); }
// 0x415db0
void DrawMine(int sx, int sy, int depth)  { DrawGroundSprite(sx, sy, (BYTE)depth, 0xdc, 0x5c); }

// 0x415f20  a tank seen from one of eight sides (its barrel's direction against the view),
// recoloured to its owner's colour. The depth view is not written.
void DrawTankBody(DDSURFACEDESC dd, int sx, int sy, int depth, int tank)
{
    int k = 2 - g_nTilt / 35;
    int x0 = sx - 7;
    int y0 = k * 3 + sy - 13;
    if (x0 < 0 || x0 >= 0x1fe || y0 < 0 || y0 >= 0x1d2)
        return;
    Tank* t = GetTank(tank);
    BYTE d = (BYTE)depth;
    BYTE* dst = (BYTE*)dd.lpSurface + y0 * dd.lPitch + x0;
    BYTE* src = SPRITES + (k * 14 + 0x5a) * SPRITE_P + 0x5c +
                (((t->aim->angle + g_nViewAngle) % 360) / 45) * 14;
    BYTE* dep = DEPTH + DEPTH_P * y0 + x0;
    BYTE c = g_byTankColor[t->color][0];
    for (int r = 0; r < 14; r++) {
        for (int i = 0; i < 14; i++) {
            if (dep[i] <= d && src[i] != 5) {
                if (t->color > 4)
                    dst[i] = (BYTE)(((src[i] >> 1) & 0xf) + c - 8);
                else
                    dst[i] = (BYTE)((src[i] & 0x1f) + c - 12);
            }
        }
        if (r & 1)
            d++;
        dst += dd.lPitch;
        dep += DEPTH_P;
        src += SPRITE_P;
    }
}

// 0x416190  an 8x8 shot image (frame 0-n of row 10 of the sheet) centred on (sx, sy)
void DrawShotImage(int sx, int sy, BYTE depth, int frame)
{
    int x0 = sx - 4, y0 = sy - 4;
    if (x0 < 0 || x0 >= 0x204 || y0 < 0 || y0 >= 0x1d8)
        return;
    BYTE* src = SPRITES + 0x5c + (frame + SPRITE_P * 10) * 8;
    BYTE* dst = WORLD + WORLD_P * y0 + x0;
    BYTE* dep = DEPTH + DEPTH_P * y0 + x0;
    for (int r = 0; r < 8; r++) {
        for (int i = 0; i < 8; i++)
            if (dep[i] <= depth && src[i] != 5)
                dst[i] = src[i];
        dst += WORLD_P;
        dep += DEPTH_P;
        src += SPRITE_P;
    }
}

// --- Shots (0x416280-0x416aef) -----------------------------------------------------------

// 0x416280
void DrawShot(Shot* s)
{
    if (s == NULL)
        return;
    Weapon* w = g_pWeapon[s->weapon];
    if (s->state == SS_FLYING) {
        DrawTrail(s);
        if (w->HasDecoyOrJumper())
            DrawJumperShot(s);
        else
            DrawShotHead(s);
    } else if (s->state > 0 && s->state < 3) {
        DrawBlast(s);
    }
}

// 0x4162e0  the trail: its shadow on the ground, then the dots, smaller with age (8 a size).
// QUIRK: it works on a copy of the shot, whose destructor looks for it in the list.
void DrawTrail(Shot* ps)
{
    Shot s = *ps;
    Vec3 pts[TRAIL_LEN];                    // x, y, ground y
    int n = ps->age;
    int depth = CellAt(ps->pos.x, ps->pos.y).depth + 2;
    if (n > TRAIL_LEN - 1)
        n = TRAIL_LEN;
    if (n <= 0)
        return;
    for (int i = 0; i < n; i++)
        WorldToScreenGround(ps->trail[i].x, ps->trail[i].y, ps->trail[i].z, &pts[i].x);
    for (int i = 0; i < n; i++)
        DrawDot(pts[i].x, pts[i].z, depth, 0x24, i / 8);
    for (int i = 0; i < n; i++)
        DrawDot(pts[i].x, pts[i].y, depth, ps->color, i / 8);
}

// 0x416470  by Weapon::Size(); 6 (napalm, drawn as burning cells) and up draw nothing here
void DrawBlast(Shot* s)
{
    switch (g_pWeapon[s->weapon]->Size()) {
    case 0:
        DrawMudball(s);
        return;
    case 1:
        DrawFireballB(s);
        return;
    case 2:
        DrawFireballA(s);
        return;
    case 3:
        DrawGlowballB(s);
        return;
    case 4:
        DrawGlowballA(s);
        return;
    case 5:
        DrawPeace(s, g_lpDDSPeace);
        return;
    }
}

// 0x4164f0  the shell, one of 8 frames by its direction on the screen
void DrawShotHead(Shot* s)
{
    POINT p, q, at;
    WorldToScreen(s->pos.x, s->pos.y, s->pos.z, &p);
    WorldToScreen(s->trail[0].x, s->trail[0].y, s->trail[0].z, &q);
    Vec3 v;                                 // FAN: SmoothBattle, between steps
    FanShotDrawPos(s, &v);
    WorldToScreen(v.x, v.y, v.z, &at);
    int dx = p.x - q.x;
    BYTE depth = (BYTE)(CellAt(s->pos.x, s->pos.y).depth + 2);
    int dy = p.y - q.y;
    int frame;
    if (dx == 0) {
        frame = dy < 1 ? 4 : 0;
    } else if (dx > 0) {
        int k = dy * 2 / dx;
        if (k < -3)
            frame = 0;
        else if (k < 0)
            frame = 1;
        else if (k < 1)
            frame = 2;
        else
            frame = (k > 3) + 3;
    } else {
        int k = dy * -2 / dx;
        if (k < -3)
            frame = 0;
        else if (k < 0)
            frame = 7;
        else if (k < 1)
            frame = 6;
        else
            frame = (k < 4) + 4;
    }
    DrawShotImage(at.x, at.y, depth, frame);   // FAN: was p
}

// 0x4166b0  a jumper or decoy in flight: its owner's tank, flickering
void DrawJumperShot(Shot* s)
{
    POINT pt;
    int depth;
    Vec3 v;                                 // FAN: SmoothBattle, between steps
    FanShotDrawPos(s, &v);
    WorldToScreenDepth(v.x, v.y, v.z, &pt, &depth);
    DrawFlicker(pt.x, pt.y, depth);
    DrawTankBody(g_ddsdWorld, pt.x, pt.y, depth, s->owner);
}

// 0x416730  a dot of the trail, blended in, size 0 (13 pixels) to 4 (1). QUIRK: the depth
// buffer is stepped by the frame's pitch; size 2 blends two pixels twice, size 0 one.
void DrawDot(int x, int y, int depth, int color, int size)
{
    int P = WORLD_P;
    if (x <= 1 || x >= 0x20a || y <= 1 || y >= 0x1de)
        return;
    BYTE* zb = DEPTH + DEPTH_P * y + x;
    BYTE* dst = WORLD + WORLD_P * y + x;
#define DOT(off) if ((int)zb[off] <= depth) dst[off] = g_pBlendTable[dst[off] * 0x100 + color]
    DOT(0);
    if (size < 4) {
        DOT(1);
        DOT(P);
        DOT(P + 1);
    }
    if (size < 3) {
        DOT(-1 - P);
        DOT(-1);
        DOT(P - 1);
        DOT(P);
        DOT(P + 1);
    }
    if (size < 2) {
        DOT(2);
        DOT(P + 2);
        DOT(P * 2);
        DOT(P * 2 + 1);
    }
    if (size < 1) {
        DOT(P * -2 - 1);
        DOT(P * -2);
        DOT(P * -2 + 1);
        DOT(-2 - P);
        DOT(-2);
        DOT(P - 2);
        DOT(P + 2);
        BlendPixel(dst, zb, depth, P * 2 - 1, color);
    }
#undef DOT
}

// 0x416ab0
void BlendPixel(BYTE* dst, BYTE* zb, int depth, int off, int color)
{
    if ((int)zb[off] <= depth)
        dst[off] = g_pBlendTable[dst[off] * 0x100 + color];
}
