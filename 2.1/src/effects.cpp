// effects.cpp - napalm flow and the blast drawers (original 0x4139d0-0x41462f, part of the
// renderer's module). See shots.h.
//
// The three ball drawers share their framing: a 2r x 2r square round the blast's screen point,
// clipped to the view, the sphere scaled to it as depth over the cell's own (depth-tested, and
// written to the depth buffer), coloured from Art/bigbomb.bmp through a wobble table as shades
// of the shot's colour. QUIRK: the texture is indexed as 256 bytes a row, whatever its pitch.

#include "blast.h"

#define WORLD       ((BYTE*)g_ddsdWorld.lpSurface)
#define WORLD_P     g_ddsdWorld.lPitch
#define DEPTH       ((BYTE*)g_ddsdDepth.lpSurface)
#define DEPTH_P     g_ddsdDepth.lPitch
#define BIGBOMB     ((BYTE*)g_ddsdBigBomb.lpSurface)

// 0x4139d0  napalm runs downhill: 100 times, the cell it is on fills by one (to 60) and it moves
// to the lowest of four neighbours (from a random one of the four directions) that is lower
// still, counting the napalm on it. Its position is a cell (LandShot divided it).
void FlowNapalm(Shot* s)
{
    int dx[8] = { 1, 0, -1, 0, 1, 0, -1, 0 };
    int dy[8] = { 0, 1, 0, -1, 0, 1, 0, -1 };
    int y = s->pos.y;
    int x = s->pos.x;
    int nx = x, ny = y;
    for (int n = 100; n > 0; n--) {
        Cell* c = &g_Map[x][y];
        BYTE b = c->burn;
        if (b < 60) {
            b++;
            c->type = CT_BURNING;
            c->burn = b;
            c->burnHeight = (BYTE)(((int)(g_nTiltZ * b) >> 9) + 4);
        }
        unsigned short low = (unsigned short)(c->height + c->burn * 2);
        unsigned short r = (unsigned short)(bd_rand() & 3);
        nx = x;
        ny = y;
        for (short i = (short)r; i < (short)(r + 4); i++) {
            int tx = (short)(dx[i] + (short)x);
            int ty = (short)(dy[i] + (short)y);
            Cell* t = &((Cell*)g_Map)[tx * MAP_SIZE + ty];
            if (t->outside == 0) {
                unsigned short v = (unsigned short)(t->height + t->burn * 2);
                if (v < low) {
                    nx = tx;
                    ny = ty;
                    low = v;
                }
            }
        }
        x = nx;
        y = ny;
    }
    s->pos.x = nx;
    s->pos.y = ny;
}

// 0x413b50  napalm burns down one step everywhere. True while any is left. (1.1b's 0x40b2e0)
bool CoolNapalm(void)
{
    bool left = false;
    for (int x = 0; x < MAP_SIZE; x++) {
        for (int y = 0; y < MAP_SIZE; y++) {
            if (g_Map[x][y].burn != 0) {
                left = true;
                g_Map[x][y].burn--;
            }
        }
    }
    return left;
}

// 0x413b80
void DrawFireballB(Shot* s)
{
    DrawFireball(s, g_nWobbleB);
}

// 0x413ba0
void DrawFireballA(Shot* s)
{
    DrawFireball(s, g_nWobbleA);
}

// 0x413bc0  a fireball: bigbomb through the wobble table, as shades of the shot's colour
void DrawFireball(Shot* s, int* wobble)
{
    int* wob = wobble + s->age % 256;
    ShakeIfNear(s);
    POINT pt;
    WorldToScreen(s->pos.x, s->pos.y, s->pos.z, &pt);
    int r = s->age;
    int left = pt.x - r;
    int d = r * 2;
    int top = pt.y - r;
    BYTE base = CellAt(s->pos.x, s->pos.y).depth;
    int u0, w;
    if (left < 0) {
        u0 = -left;
        w = d + left;
        left = 0;
    } else {
        u0 = 0;
        w = d;
    }
    int v0, h;
    if (top < 0) {
        v0 = -top;
        h = d + top;
        top = 0;
    } else {
        v0 = 0;
        h = d;
    }
    if (VIEW_W < w + left)
        w = VIEW_W - left;
    if (VIEW_H < h + top)
        h = VIEW_H - top;
    if (w < 0 || h < 0)
        return;
    int step = (int)(0x10000 / (__int64)d);
    int ustart = step * u0;
    BYTE* zrow = DEPTH + DEPTH_P * top + left;
    BYTE* shade = g_pShadeTable + s->color;
    unsigned v = step * v0;
    BYTE* drow = WORLD + WORLD_P * top + left;
    for (int row = h; row > 0; row--) {
        BYTE* sph = g_pSphere + (v & 0xffffff00);
        BYTE* zb = zrow;
        BYTE* dst = drow;
        int u = ustart;
        for (int col = w; col > 0; col--) {
            int a = (int)(sph[u >> 8] * r * 0x80) >> 16;
            if (a != 0 && (a = g_nClamp[a + base], (int)*zb <= a)) {
                *dst = shade[wob[BIGBOMB[(v & 0xffffff00) + (u >> 8)]]];
                *zb = (BYTE)a;
            }
            u += step;
            zb++;
            dst++;
        }
        drow += WORLD_P;
        zrow += DEPTH_P;
        v += step;
    }
}

// 0x413e50
void DrawGlowballB(Shot* s)
{
    DrawGlowball(s, g_nWobbleB);
}

// 0x413e70
void DrawGlowballA(Shot* s)
{
    DrawGlowball(s, g_nWobbleA);
}

// 0x413e90  a glowball: the fireball blended over the frame
void DrawGlowball(Shot* s, int* wobble)
{
    int* wob = wobble + s->age % 256;
    ShakeIfNear(s);
    POINT pt;
    WorldToScreen(s->pos.x, s->pos.y, s->pos.z, &pt);
    int r = s->age;
    int left = pt.x - r;
    int d = r * 2;
    int top = pt.y - r;
    BYTE base = CellAt(s->pos.x, s->pos.y).depth;
    int u0, w;
    if (left < 0) {
        u0 = -left;
        w = d + left;
        left = 0;
    } else {
        u0 = 0;
        w = d;
    }
    int v0, h;
    if (top < 0) {
        v0 = -top;
        h = d + top;
        top = 0;
    } else {
        v0 = 0;
        h = d;
    }
    if (VIEW_W < w + left)
        w = VIEW_W - left;
    if (VIEW_H < h + top)
        h = VIEW_H - top;
    if (w < 0 || h < 0)
        return;
    int step = (int)(0x10000 / (__int64)d);
    int ustart = step * u0;
    BYTE* zrow = DEPTH + DEPTH_P * top + left;
    BYTE* shade = g_pShadeTable + s->color;
    unsigned v = step * v0;
    BYTE* drow = WORLD + WORLD_P * top + left;
    for (int row = h; row > 0; row--) {
        BYTE* sph = g_pSphere + (v & 0xffffff00);
        BYTE* zb = zrow;
        BYTE* dst = drow;
        int u = ustart;
        for (int col = w; col > 0; col--) {
            int a = (int)(sph[u >> 8] * r * 0x80) >> 16;
            if (a != 0 && (a = g_nClamp[a + base], (int)*zb <= a)) {
                *dst = g_pBlendTable[*dst * 0x100 +
                                     shade[wob[BIGBOMB[(v & 0xffffff00) + (u >> 8)]]]];
                *zb = (BYTE)a;
            }
            u += step;
            zb++;
            dst++;
        }
        drow += WORLD_P;
        zrow += DEPTH_P;
        v += step;
    }
}

// 0x414140  earth: the sphere itself as shades of the colour (no texture)
void DrawMudball(Shot* s)
{
    ShakeIfNear(s);
    POINT pt;
    WorldToScreen(s->pos.x, s->pos.y, s->pos.z, &pt);
    int r = s->age;
    int left = pt.x - r;
    int d = r * 2;
    int top = pt.y - r;
    BYTE base = CellAt(s->pos.x, s->pos.y).depth;
    int u0, w;
    if (left < 0) {
        u0 = -left;
        w = d + left;
        left = 0;
    } else {
        u0 = 0;
        w = d;
    }
    int v0, h;
    if (top < 0) {
        v0 = -top;
        h = d + top;
        top = 0;
    } else {
        v0 = 0;
        h = d;
    }
    if (VIEW_W < w + left)
        w = VIEW_W - left;
    if (VIEW_H < h + top)
        h = VIEW_H - top;
    if (w < 0 || h < 0)
        return;
    int step = (int)(0x10000 / (__int64)d);
    int ustart = step * u0;
    BYTE* zrow = DEPTH + DEPTH_P * top + left;
    BYTE* shade = g_pShadeTable + s->color;
    unsigned v = step * v0;
    BYTE* drow = WORLD + WORLD_P * top + left;
    for (int row = h; row > 0; row--) {
        BYTE* sph = g_pSphere + (v & 0xffffff00);
        BYTE* zb = zrow;
        BYTE* dst = drow;
        int u = ustart;
        for (int col = w; col > 0; col--) {
            unsigned b = sph[u >> 8];
            int a = (int)(b * r * 0x80) >> 16;
            if (a != 0 && (a = g_nClamp[a + base], (int)*zb <= a)) {
                *dst = shade[(b & 0xfffffff8) * 0x20];
                *zb = (BYTE)a;
            }
            u += step;
            zb++;
            dst++;
        }
        drow += WORLD_P;
        zrow += DEPTH_P;
        v += step;
    }
}

// 0x414390  a Peace weapon: the picture (Art/peace) stretched to 2 x the blast's radius and
// blended in one random colour over whatever is farther than the cell
void DrawPeace(Shot* s, IDirectDrawSurface* surf)
{
    BYTE base = CellAt(s->pos.x, s->pos.y).depth;
    unsigned d = s->age * 2;
    POINT pt;
    WorldToScreen(s->pos.x, s->pos.y, s->pos.z, &pt);
    int left = pt.x - (int)d / 2;
    int top = pt.y - (int)d / 2;
    int u0, v0;
    unsigned w, h;
    if (left < 0) {
        w = left + d;
        u0 = -left;
        left = 0;
    } else {
        u0 = 0;
        w = d;
    }
    if (top < 0) {
        h = top + d;
        v0 = -top;
        top = 0;
    } else {
        v0 = 0;
        h = d;
    }
    if (VIEW_W < (int)(left + w))
        w = VIEW_W - left;
    if (VIEW_H < (int)(top + h))
        h = VIEW_H - top;
    if ((int)w <= 0 || (int)h <= 0)
        return;
    DDSURFACEDESC dd;
    if (LockSurface(surf, &dd) != 0)
        return;
    BYTE* src = (BYTE*)dd.lpSurface;
    unsigned ustep = (dd.dwWidth << 8) / d;
    unsigned vstep = (dd.dwHeight << 8) / d;
    BYTE* zrow = DEPTH + DEPTH_P * top + left;
    BYTE* drow = WORLD + WORLD_P * top + left;
    // FAN: one colour per game step (g_nFrame), as at 2.04's 20 frames a second; at a frame
    // per refresh (SmoothBattle) a new colour every frame flickered like noise
    static int s_nPeaceFrame = -1;
    static BYTE s_bPeaceColor;
    if (s_nPeaceFrame != g_nFrame) {
        s_nPeaceFrame = g_nFrame;
        s_bPeaceColor = (BYTE)((bd_rand() * 0x10 + 8) % 256);
    }
    BYTE color = s_bPeaceColor;
    int v = vstep * v0;
    for (int row = (int)h; row > 0; row--) {
        BYTE* dst = drow;
        BYTE* zb = zrow;
        int u = ustep * u0;
        for (int col = (int)w; col > 0; col--) {
            if (src[(u >> 8) + (v >> 8) * dd.lPitch] != 0 && *zb < base)
                *dst = g_pBlendTable[*dst * 0x100 + color];
            u += ustep;
            dst++;
            zb++;
        }
        drow += WORLD_P;
        zrow += DEPTH_P;
        v += vstep;
    }
    surf->Unlock(dd.lpSurface);
}
