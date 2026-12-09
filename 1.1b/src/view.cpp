// view.cpp - drawing the world view (original module 0x40ef20-0x41056f).
//
// The world is drawn in three stages, picked by the bits of DrawWorld's argument (g_nWorldDirty):
//   1  project every map cell to the screen and work out the sky's depth and the arena rim
//   2  redraw the terrain view: sky backdrop, then every cell, back to front (terrain.cpp)
//   4  collect the tanks into s_Tanks
//   8  copy the terrain view to the world view and draw tanks, shots, blasts and names on it
//
// QUIRK: the terrain and depth views are stored bottom-up (screen row r at row 0x1df - r) and,
// like the world view, are addressed with a fixed row length of VIEW_W bytes whatever the
// surface's real pitch; only the view's top-left pixel comes from the pitch.

#include <windows.h>
#include "battle.h"
#include "terrain.h"
#include "world.h"
#include "player.h"
#include "entry.h"
#include "store.h"
#include "shot.h"
#include "gamedata.h"
#include "infopanel.h"
#include "panel.h"
#include "surface.h"
#include "pen.h"
#include "present.h"

#pragma pack(push, 1)
// A tank as drawn in the world view, 10 bytes.
struct TankMark {
    short sx;                       // +0  screen position (the top of its cell)
    short sy;                       // +2
    short depth;                    // +4  Cell.depth
    short player;                   // +6  8 ends the list
    BYTE  flags;                    // +8  1 its turn (marker above it), 2 shield up, 4 under the
                                    //     mouse (frame round it, set by TankAt)
    BYTE  damage;                   // +9  structure / 16: 0..2 draw flames
};
#pragma pack(pop)

int     g_nViewCosA;                // 0x43b9b4
int     g_nViewCosT;                // 0x43b9b8
int     g_nViewSinA;                // 0x43b9bc
int     g_nViewSinT;                // 0x43b9c0
int     g_nViewY;                   // 0x4881c8

static TankMark s_Tanks[9] = { { 0, 0, 0, 8 } };               // 0x42d870
RECT    g_rcWorld = { 120, 25, 632, 472 };                      // 0x42ff80  world view on the screen
static BYTE  s_byRowDepth[VIEW_H];  // 0x487318  depth of the sky in each screen row
RECT    g_rcTankName[8];            // 0x4874f8  where each tank's name was drawn
static short s_nRim[VIEW_W];        // 0x487580  screen row of the arena's front edge per column
short   g_nHorizon[VIEW_W];         // 0x4881d0

void DrawFrame(void);
void DrawTankName(Pen* pen, short i);
void DrawShotFrame(Shot* s);

// 0x40ef20
void DrawWorld(BYTE what)
{
    if (what & 1) {
        Cell* c = &g_Map[0][0];
        g_nViewY = g_nViewTilt + 0xfa;
        int startX = g_nViewCosA * -0xfe;
        int rowSin = g_nViewSinA * -0xfe;
        int stepCos = g_nViewCosA * 4;
        int rowCos = startX;
        for (int row = 0x80; row != 0; row--) {
            int across = startX;
            int along = rowCos + g_nViewSinA * -0xfe;
            for (int col = 0x80; col != 0; col--) {
                if (c->outside == 0) {
                    c->sx = (short)((across - rowSin) >> 10) + 0x103;
                    c->sy = (short)(((along >> 10) * g_nViewCosT) >> 10) + (short)g_nViewY;
                    c->depth = (BYTE)((((along >> 10) * g_nViewSinT) >> 11) - 0x80);
                    c->drawHeight = (BYTE)((c->height * g_nViewSinT) >> 10);
                }
                across += stepCos;
                along += g_nViewSinA * 4;
                c++;
            }
            rowSin += g_nViewSinA * 4;
            rowCos += stepCos;
        }

        // Sky depth: 0 above the middle of the map, then rising with the distance at which a
        // flat ground would be seen in that row.
        int y = 0;
        if (g_nViewY > 0) {
            memset(s_byRowDepth, 0, g_nViewY);
            y = g_nViewY;
        }
        if (g_nViewTilt == 90) {
            if (y < VIEW_H)
                memset(s_byRowDepth + y, 0xff, VIEW_H - y);
        } else {
            int tan = g_nTan1024[g_nViewTilt];
            if (y < VIEW_H) {
                int t = tan * y;
                for (; y < VIEW_H; y++) {
                    int d = ((t - tan * g_nViewY) >> 11) + 0x80;
                    s_byRowDepth[y] = d < 0x100 ? (BYTE)d : 0xff;
                    t += tan;
                }
            }
        }

        for (int i = 0; i < VIEW_W; i++) {
            s_nRim[i] = (short)((g_nViewCosT * g_nCircle[i]) >> 15) + (short)g_nViewY;
            if (s_nRim[i] > 0x1d8)
                s_nRim[i] = 0x1d8;
        }
    }

    if (what & 4) {
        TankMark* t = s_Tanks;
        int turn = g_nTurnOrder[g_n489268];
        Cell* c = &g_Map[0][0];
        for (int row = 0; row < MAP_SIZE; row++) {
            for (int col = 0; col < MAP_SIZE; col++, c++) {
                t->player = c->occupant;
                if (c->occupant == NO_PLAYER)
                    continue;
                t->sx = c->sx;
                t->depth = c->depth;
                t->sy = c->sy - c->drawHeight;
                t->flags &= ~3;
                Player* p = &g_Players[c->occupant];
                // The human's tank is marked only on its real cell (the map can show it twice
                // while it moves).
                if (t->player == turn &&
                    (t->player != g_nProfile || (p->x == row && p->y == col)))
                    t->flags |= 1;
                if (p->stat[STAT_SHIELD] != 0)
                    t->flags |= 2;
                t->damage = (BYTE)(p->stat[STAT_STRUCTURE] / 16);
                t++;
            }
        }
        t->player = 8;
    }

    if (what & 3) {
        BYTE* dst = g_pDepthView->Bits();
        for (int r = VIEW_H - 1; r >= 0; r--) {
            memset(dst, s_byRowDepth[r], VIEW_W);
            dst += VIEW_W;
        }

        dst = g_pTerrainView->Bits();
        BYTE* src = g_pBackdrop->Bits();
        for (int k = 0; ; ) {
            int r = g_pBackdrop->height - k;
#ifndef BD_ORIGINAL
            // WIN11: the original's first row is one past the backdrop (row height); on a
            // surface of exactly that size it reads beyond the end, so take the last row.
            if (r >= g_pBackdrop->height)
                r = g_pBackdrop->height - 1;
#endif
            k++;
            memcpy(dst, src + r * g_pBackdrop->Pitch(), VIEW_W);
            if (k > VIEW_H - 1)
                break;
            dst += VIEW_W;
        }

        memcpy(g_nHorizon, s_nRim, sizeof(g_nHorizon));

        // Back to front: the far corner of the map first, depending on the view angle.
        switch (g_nViewAngle / 90) {
        case 0:
            for (int i = MAP_SIZE * MAP_SIZE - 1; i >= 0; i--)
                DRAW_CELL(&g_Map[0][0] + i);
            break;
        case 1:
            for (int col = MAP_SIZE - 1; col >= 0; col--)
                for (int row = 0; row < MAP_SIZE; row++)
                    DRAW_CELL(&g_Map[row][col]);
            break;
        case 2:
            for (int i = 0; i < MAP_SIZE * MAP_SIZE; i++)
                DRAW_CELL(&g_Map[0][0] + i);
            break;
        case 3:
            for (int col = 0; col < MAP_SIZE; col++)
                for (int row = MAP_SIZE - 1; row >= 0; row--)
                    DRAW_CELL(&g_Map[row][col]);
            break;
        }

        Pen pen(g_pTerrainView->Bits(), VIEW_W, VIEW_H);
        for (TankMark* t = s_Tanks; t->player != 8; t++)
            DrawTank(&pen, t->sx, t->sy, (BYTE)t->depth, (BYTE)t->player);
    }

    if (what & 8) {
        BYTE* dst = g_pWorldView->Bits();
        BYTE* src = g_pTerrainView->Bits() + (VIEW_H - 1) * VIEW_W;
        for (int r = VIEW_H; r != 0; r--) {
            memcpy(dst, src, VIEW_W);
            src -= VIEW_W;
            dst += VIEW_W;
        }
        DrawFrame();
    }
}

// 0x40f540  draws what moves on the world view: flames on damaged tanks, shields, the turn
// marker, the frame round the tank under the mouse, shots and blasts, and the tanks' names.
void DrawFrame(void)
{
    Pen pen(g_pWorldView->Bits(), VIEW_W, VIEW_H);
    for (TankMark* t = s_Tanks; t->player != 8; t++) {
        switch (t->damage) {
        case 0:
            DrawFlame(t->sx - 4, t->sy - 2, t->depth, 0);
            // fall through
        case 1:
            DrawFlame(t->sx + 4, t->sy - 2, t->depth, 5);
            // fall through
        case 2:
            DrawFlame(t->sx, t->sy - 5, t->depth, 7);
        }
        if (t->flags & 2)
            DrawShield(t->sx, t->sy, t->depth, t->player);
        if (t->flags & 1) {
            unsigned bob = (unsigned)g_nFrame % 14;
            if (bob > 6)
                bob = 14 - bob;
            DrawBlast(t->sx, t->sy - 0x1c + bob * 4, t->depth, g_nFrame & 7);
        }
        if (t->flags & 4) {
            pen.color = 0x18;
            int top = t->sy - (g_nViewTilt / 35 + 3) * 3;
            pen.FrameRect(t->sx - 9, top, t->sx + 10, top + 0x13);
        }
    }

    if (g_nShotsFlying != 0) {
        CycleSparkle();
        for (Shot* s = g_Shots; s < g_Shots + NUM_SHOTS; s++)
            DrawShotFrame(s);
    }

    for (int i = 0; i < g_nPlayers; i++)
        DrawTankName(&pen, (short)i);

    PresentWorld();
}

// 0x40f770
void DrawTankName(Pen* pen, short i)
{
    Pen p(pen->bits, pen->width, pen->height);
    Player* pl = &g_Players[i];
    if (pl->state == PS_DEAD)
        return;
    Cell* c = &g_Map[pl->x][pl->y];
    p.font = 0;
    p.bShadow = 1;
    p.color = 0x3f;
    p.shadow = 0x20;
    short w = p.StringWidth(pl->name);
    short x = c->sx - w / 2;
    if (x < 6)
        x = 6;
    if (x + w > 0x206)
        x = 0x206 - w;
    int y = (short)(c->sy - c->drawHeight - 0x14);
    SetRect(&g_rcTankName[i], x, y, x + w, y + 0xf);
    p.MoveTo(x, y);
    p.DrawString(pl->name);
}

// 0x40f8e0  draws one dot of a shot's trail: first its shadow on the ground (the full-size dot
// darkened), then the dot itself in the shot's colour, smaller the older it is. Pixels are
// drawn only where the terrain is not in front (depth up to the cell under the shot + 2).
void DrawTrailDot(Shot* s, int age)
{
    // Rows of each dot size: { dy, first dx, last dx }.
    static const signed char dot0[][3] = { {-2,-1,1}, {-1,-2,2}, {0,-2,2}, {1,-2,2}, {2,-1,1} };
    static const signed char dot1[][3] = { {-1,0,1}, {0,-1,2}, {1,-1,2}, {2,0,1} };
    static const signed char dot2[][3] = { {-1,-1,1}, {0,-1,1}, {1,-1,1} };
    static const signed char dot3[][3] = { {0,0,1}, {1,0,1} };
    static const signed char dot4[][3] = { {0,0,0} };

    unsigned limit = 0xff;
    int gy = s->y / 5 - 0x100;
    int gx = s->x / 5 - 0x100;
    int sx = ((gy * g_nViewCosA - gx * g_nViewSinA) >> 10) + 0x103;
    unsigned d = s->cell->depth + 2u;
    if (d < 0x100)
        limit = d;
    int sy = (((gx * g_nViewCosA + gy * g_nViewSinA) >> 10) * g_nViewCosT >> 10) + g_nViewY;
    int lift = (s->z * g_nViewSinT) / -20480;

    BYTE* world = g_pWorldView->Bits();
    BYTE* depth = g_pDepthView->Bits();
    unsigned color = 0x20;
    int size = 0;
    int dy = -s->cell->drawHeight;
    for (int pass = 0; pass < 2; pass++) {
        int y = sy + dy;
        if (y > 4 && y < 0x1cc) {
            BYTE* pix = world + y * VIEW_W + sx;
            BYTE* dep = depth + (0x1df - y) * VIEW_W + sx;
            const signed char (*rows)[3];
            int n;
            if (size < 8)       { rows = dot0; n = 5; }
            else if (size < 16) { rows = dot1; n = 4; }
            else if (size < 24) { rows = dot2; n = 3; }
            else if (size < 32) { rows = dot3; n = 2; }
            else                { rows = dot4; n = 1; }
            for (int r = 0; r < n; r++) {
                for (int x = rows[r][1]; x <= rows[r][2]; x++) {
                    int o = rows[r][0] * VIEW_W + x;
                    if (dep[x - rows[r][0] * VIEW_W] <= limit)
                        pix[o] = g_lpBlendTable[pix[o] * 0x100 + color];
                }
            }
        }
        color = s->color;
        size = age;
        dy = lift;
    }
}

// 0x410290  draws a flying shot's trail by replaying it from the launch, then the shot.
void DrawTrail(Shot* shot)
{
    Shot s = *shot;
    RewindShot(&s);
    int flying = 1;
    int left = s.ticks;
    for (int i = 0; i < s.ticks && flying == 1; i++) {
        DrawTrailDot(&s, g_bHumanOut == 0 ? left - 1 : 0);
        flying = StepShot(&s);
        left--;
    }
    ProjectShot(&s);
    DrawFlyingShot(&s);
}

// 0x410320
void DrawBlastShot(Shot* s)
{
    ProjectShot(s);
    switch (g_Weapons[s->weapon].kind) {
    case 0: DrawMudball(s); return;
    case 1: DrawFireball2(s); return;
    case 2: DrawFireball(s); break;
    case 3: DrawGlowball(s); return;
    case 4: DrawPuff(s->sx, s->sy, s->radius, s->cell->depth); return;
    }
}

// 0x4103b0
void DrawShotFrame(Shot* s)
{
    if (s->state == SS_FREE)
        return;
    if (g_bHumanOut) {
        // Nobody watches: the shot is drawn once where it ends, and removed.
        if (s->weapon < 15 || s->weapon == 19)
            DrawTrail(s);
        DrawBlastShot(s);
        RemoveShot(s);
        return;
    }
    switch (s->state) {
    case SS_FLYING:
        if (s->weapon < 15 || s->weapon == 19) {
            DrawTrail(s);
            return;
        }
        DrawJumper(s);
        return;
    case SS_BLAST:
    case SS_FADE:
        DrawBlastShot(s);
    }
}

// 0x410440  the tank whose marker is near the screen point (x, y relative to the screen);
// marks it for the frame and returns its player, or 8.
short TankAt(int x, int y)
{
    int ty = y + (short)((2 - (short)(g_nViewTilt / 35)) * 3);
    TankMark* t = s_Tanks;
    if (t->player == 8)
        return 8;
    for (;;) {
        t->flags &= ~4;
        if (!(x - 0x6e < t->sx || t->sx < x - 0x82 || ty + 10 < t->sy || t->sy < ty - 10))
            break;
        if (t[1].player == 8)
            return 8;
        t++;
    }
    t->flags |= 4;
    return t->player;
}

// 0x4104e0  inside the round world view (a diamond of "radius" 400 round 376,248 in fact)
bool InWorldView(int x, int y)
{
    POINT pt;
    pt.x = x;
    pt.y = y;
    if (!PtInRect(&g_rcWorld, pt))
        return false;
    if (g_bPanelUp && y > 0x159)
        return false;
    int dx = x < 0x179 ? 0x178 - x : x - 0x178;
    if (y < 0xf9)
        return dx + (0xf8 - y) < 400;
    return dx - 0xf9 + y < 400;
}
