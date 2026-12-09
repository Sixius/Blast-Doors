// world.cpp - the battlefield grid and the terrain generator (original module
// 0x410570-0x4110cf). Each game seeds rand with g_dwGameSeed, so the same seed gives the same
// map: a midpoint-displacement height field, smoothed, cut to a round arena, with growth,
// a town and four roads leaving it.

#include "blast.h"
#include "world.h"
#include "store.h"

Cell  g_Map[MAP_SIZE][MAP_SIZE];                // 0x443310
int   g_nAlive;                                 // 0x487310

// Step to the next cell in each of the four directions (+x, +y, -x, -y).
static const short s_nDirX[4] = { 1, 0, -1, 0 };   // 0x42ff90
static const short s_nDirY[4] = { 0, 1, 0, -1 };   // 0x42ff98

// Slope shading: indexed by the height difference across a cell, -127..127.
static const BYTE s_byShade[255] = {               // 0x42ffa0 (the code indexes 0x43001f)
    0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
    1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
    1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
    1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
    1, 1, 1, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2,
    2, 2, 2, 2, 2, 2, 2, 3, 3, 3, 3, 3, 3, 3, 3, 3,
    3, 3, 4, 4, 4, 4, 4, 4, 4, 5, 5, 5, 5, 6, 6, 6,
    7, 7, 7, 8, 8, 9, 9, 10, 10, 11, 11, 12, 13, 14, 15, 16,
    17, 18, 19, 20, 20, 21, 21, 22, 22, 23, 23, 22, 22, 22, 21, 21,
    21, 20, 20, 20, 20, 19, 19, 19, 19, 19, 19, 19, 18, 18, 18, 18,
    18, 18, 18, 18, 18, 18, 18, 17, 17, 17, 17, 17, 17, 17, 17, 17,
    17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 16, 16, 16, 16, 16,
    16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16,
    16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16,
    16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16,
    16, 16, 16, 16, 16, 16, 16, 16, 16, 15, 15, 15, 15, 15, 0
};

// Clamps a new height to 0..127, the way every generator step does.
static inline void SetHeight(BYTE* h, int v)
{
    short s = (short)v;
    if (s < 0)
        *h = 0;
    else if (s < 0x80)
        *h = (BYTE)v;
    else
        *h = 0x7f;
}

// 0x410570
void NewWorld(void)
{
    bd_srand(g_dwGameSeed);
    MakeHeights();
    MarkArena();
    PlantGrowth();
    BuildTown();
    MakeShading();
}

// 0x4105a0
void MakeHeights(void)
{
    short range;
    char  base;
    if (bd_rand() & 1) {
        base = 0;
        range = 0x80;
    } else {
        base = (char)((bd_rand() & 1) << 6);   // low ground (0..63) or high ground (64..127)
        range = 0x40;
    }
    for (int x = 0; x < 4; x++)                 // seed every 32nd cell
        for (int y = 0; y < 4; y++)
            g_Map[x * 32][y * 32].height = (BYTE)((bd_rand() & 0xffff) % range) + base;

    DiamondStep(0x20, 0x20, 0x40);
    SquareStep(0x10, 0x20, 0x40);
    DiamondStep(0x10, 0x10, 0x20);
    SquareStep(8, 0x10, 0x20);
    DiamondStep(8, 8, 0x10);
    SquareStep(4, 8, 0x10);
    DiamondStep(4, 4, 8);
    SquareStep(2, 4, 8);
    DiamondStep(2, 2, 4);
    SquareStep(1, 2, 4);

    switch ((bd_rand() & 0xffff) % 6) {         // falls through: 0 roughens three times, 5 least
    case 0: Roughen();
    case 1: Smooth();
    case 2: Roughen();
    case 3: Smooth();
    case 4: Roughen();
    case 5:
        if (bd_rand() & 1)
            Smooth();
    default:
        for (int x = 0; x < MAP_SIZE; x++)
            for (int y = 0; y < MAP_SIZE; y++) {
                Cell* c = &g_Map[x][y];
                c->burnHeight = 0;
                c->newHeight = c->height;
                c->burn = 0;
            }
    }
}

// 0x410740
// Fills the cells between two rows of known heights: each is the mean of the cells half a
// step above and below (the row above wraps) plus a random offset in -range+1..range-1.
void DiamondStep(int step, short stride, short range)
{
    int   i = (short)step / 2;
    short half = (short)i;
    if (half >= 0x80)
        return;
    do {
        short x = (short)i;
        short y = 0;
        do {
            BYTE a = g_Map[(half + x) & 0x7f][y].height;
            BYTE b = g_Map[x - half][y].height;
            int r1 = (bd_rand() & 0xffff) % range;
            int r2 = (bd_rand() & 0xffff) % range;
            SetHeight(&g_Map[x][y].height, ((r1 - r2) + 1 + (short)(a + b)) / 2);
            y += stride;
        } while (y < 0x80);
        i += step;
    } while ((short)i < 0x80);
}

// 0x410880
// The same along each row: the mean of the cells half a stride left and right.
void SquareStep(short step, int stride, short range)
{
    short x = 0;
    do {
        short half = (short)((short)stride / 2);
        if (half < 0x80) {
            int i = (short)stride / 2;
            do {
                short y = (short)i;
                BYTE a = g_Map[x][(y + half) & 0x7f].height;
                BYTE b = g_Map[x][y - half].height;
                int r1 = (bd_rand() & 0xffff) % range;
                int r2 = (bd_rand() & 0xffff) % range;
                SetHeight(&g_Map[x][y].height, ((r1 - r2) + 1 + (short)(a + b)) / 2);
                i += stride;
            } while ((short)i < 0x80);
        }
        x += step;
    } while (x < 0x80);
}

// 0x4109a0
// Moves every height up or down by one at random.
void Roughen(void)
{
    for (int x = 0; x < MAP_SIZE; x++)
        for (int y = 0; y < MAP_SIZE; y++) {
            BYTE h = g_Map[x][y].height;
            int a = bd_rand() & 1;
            int b = bd_rand() & 1;
            SetHeight(&g_Map[x][y].height, h + (a - b));
        }
}

// 0x410a00
// Weighted mean of each cell and its four neighbours (wrapping), via Cell::depth.
void Smooth(void)
{
    for (unsigned x = 0; x < MAP_SIZE; x++)
        for (unsigned y = 0; y < MAP_SIZE; y++)
            g_Map[x][y].depth = (BYTE)((g_Map[x][(y + 1) & 0x7f].height +
                                          g_Map[x][(y - 1) & 0x7f].height +
                                          g_Map[x][y].height * 2 +
                                          g_Map[(x - 1) & 0x7f][y].height + 3 +
                                          g_Map[(x + 1) & 0x7f][y].height) / 6);
    Cell* c = &g_Map[0][0];
    for (int n = 0; n < MAP_SIZE * MAP_SIZE; n++, c++)
        c->height = c->depth;
}

// 0x410af0
// Everything further than ~63 cells from the centre is outside the arena, set in all four
// quadrants at once.
void MarkArena(void)
{
    for (unsigned short dx = 0x3f, k = 0; dx < 0x8000; dx--, k++)
        for (unsigned short dy = 0x3f, j = 0; dy < 0x8000; dy--, j++) {
            int out = 0xf80 < (int)(short)(dy * dy) + (int)(short)(dx * dx);
            g_Map[k][j].outside = out;
            g_Map[127 - k][j].outside = out;
            g_Map[k][127 - j].outside = out;
            g_Map[127 - k][127 - j].outside = out;
        }
}

// 0x410bc0
// Water where the ground is at 0; then 1000 seeds of growth, grown twice into a random
// neighbour; half of it becomes the second kind.
void PlantGrowth(void)
{
    for (int x = 0; x < MAP_SIZE; x++)
        for (int y = 0; y < MAP_SIZE; y++)
            g_Map[x][y].type = g_Map[x][y].height == 0;
    for (int n = 1000; n != 0; n--) {
        int x = bd_rand() & 0x7f;
        int y = bd_rand() & 0x7f;
        g_Map[x][y].type = 4;
    }
    for (int pass = 2; pass != 0; pass--) {
        // The neighbour reads are not bounded, but every edge cell is outside the arena and
        // skipped, so they stay inside the grid.
        Cell* c = &g_Map[0][0];
        for (int x = 0; x < MAP_SIZE; x++)
            for (int y = 0; y < MAP_SIZE; y++, c++) {
                if (c->outside != 0)
                    continue;
                BYTE t;
                switch (bd_rand() & 3) {
                case 0: t = (c - MAP_SIZE)->type; break;
                case 1: t = (c + MAP_SIZE)->type; break;
                case 2: t = (c - 1)->type; break;
                case 3: t = (c + 1)->type; break;
                default: t = 4; break;          // unreachable; the original's default plants
                }
                if (t == 4)
                    c->type = 4;
            }
    }
    for (int x = 0; x < MAP_SIZE; x++)
        for (int y = 0; y < MAP_SIZE; y++)
            if (g_Map[x][y].type == 4 && (bd_rand() & 1))
                g_Map[x][y].type = 5;
}

// 0x410cd0
// 20 lone buildings, then a town of radius 3-8 around a random centre with a cross of road
// through it, and a road leaving each end of the cross.
void BuildTown(void)
{
    unsigned short r = (unsigned short)((short)((bd_rand() & 0xffff) % 6) + 3);
    for (int n = 0x14; n != 0; n--) {
        int x = bd_rand() & 0x7f;
        int y = bd_rand() & 0x7f;
        g_Map[x][y].type = 6;
    }
    short cx = (short)((bd_rand() & 0x3f) + 0x20);
    short cy = (short)((bd_rand() & 0x3f) + 0x20);
    for (int i = (short)-r; i <= (short)r; i++) {
        g_Map[cx + i][cy].type = 7;
        g_Map[cx][cy + i].type = 7;
    }
    int span = (short)(r * 2);
    if (1 < r) {
        for (int i = 1; i < (short)r; i++)
            for (int j = 1; j < (short)r; j++) {
                // denser towards the middle
                if (i + j <= (int)((bd_rand() & 0xffff) % span))
                    g_Map[cx + i][cy + j].type = 6;
                if (i + j <= (int)((bd_rand() & 0xffff) % span))
                    g_Map[cx - i][cy + j].type = 6;
                if (i + j <= (int)((bd_rand() & 0xffff) % span))
                    g_Map[cx + i][cy - j].type = 6;
                if (i + j <= (int)((bd_rand() & 0xffff) % span))
                    g_Map[cx - i][cy - j].type = 6;
            }
    }
    BuildRoad(r + cx, cy, 0, 1);
    BuildRoad(cx, r + cy, 1, 2);
    BuildRoad(cx - r, cy, 2, 3);
    BuildRoad(cx, cy - r, 3, 0);
}

// 0x410f10
// Lays road from (x,y) to the arena edge, each step going in whichever of the two
// directions changes height least (dirA on a tie).
void BuildRoad(short x0, short y0, short dirA, short dirB)
{
    int x = x0, y = y0;
    if (g_Map[x][y].outside != 0)
        return;
    do {
        g_Map[x][y].type = 7;
        int ax = x + s_nDirX[dirA];
        int ay = y + s_nDirY[dirA];
        int bx = x + s_nDirX[dirB];
        int by = y + s_nDirY[dirB];
        short da = (short)(g_Map[x][y].height - g_Map[ax][ay].height);
        if (da < 0)
            da = -da;
        short db = (short)(g_Map[x][y].height - g_Map[bx][by].height);
        if (db < 0)
            db = -db;
        x = bx;
        y = by;
        if (db <= da) {
            x = ax;
            y = ay;
        }
    } while (g_Map[x][y].outside == 0);
}

// 0x411020
// Shade from the slope: the drop from the cell to the right (+y) to the cell below (+x).
void MakeShading(void)
{
    for (unsigned x = 0; x < MAP_SIZE; x++)
        for (unsigned y = 0; y < MAP_SIZE; y++)
            g_Map[x][y].shade = s_byShade[127 + (g_Map[x][(y + 1) & 0x7f].height -
                                                 g_Map[(x + 1) & 0x7f][y].height)] + 100;
}
