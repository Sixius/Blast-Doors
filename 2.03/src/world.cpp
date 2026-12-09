// world.cpp - the terrain generator (original 0x410b20-0x412c0f; the module starts with the
// objects at 0x40fed0).
//
// Each round seeds rand with g_Round.startTime + g_Round.round, so every computer in a network
// game builds the same map. A map is a midpoint-displacement height field (or a shape), with
// growth, a village and roads, cut to a round arena. The generator names are the original
// trace strings.

#include "blast.h"

Cell g_Map[MAP_SIZE][MAP_SIZE];         // 0x4649c0

static int Rnd(int n) { return (bd_rand() & 0x7fffffff) % n; }

// Four directions: +x, +y, -x, -y.
static const int s_nDX[4] = { 1, 0, -1, 0 };
static const int s_nDY[4] = { 0, 1, 0, -1 };

static void BuildMap(void);

// 0x410b20
void CreateMap(void)
{
    Trace("CreateMap");
    bd_srand(g_Round.startTime + g_Round.round);
    int style = g_nEdge;
    if (style == 4)
        style = bd_rand() & 3;
    g_Round.mapStyle = style;
    Trace("Seed=%d", g_Round.startTime + g_Round.round);
    memset(g_Map, 0, sizeof g_Map);
    BuildMap();
    MakeShading();
    PlaceCrates();
    PlaceMines();
    Trace("CreateMap-done");
}

// 0x410c50  the same map from a given seed, then the damage done to it so far
void BuildDamage(DWORD seed, int style)
{
    bd_srand(seed);
    if (style == 4)
        style = bd_rand() & 3;
    g_Round.mapStyle = style;
    memset(g_Map, 0, sizeof g_Map);
    BuildMap();
    MakeShading();
    Trace("BuildDamage");
    ReplayDamage();
}

// The part CreateMap and BuildDamage share (inlined in both).
static void BuildMap(void)
{
    MarkArena();
    switch (bd_rand() & 0xf) {
    case 0: case 1: BuildHighlands(); break;
    case 2: case 3: BuildLowlands(); break;
    case 4: case 5: BuildJungle(); break;
    case 6:  BuildDesert(); break;
    case 7:  BuildButtes(); break;
    case 8:  BuildGopher(); break;
    case 9:  BuildGoons(); break;
    case 10: BuildMound(); break;
    case 11: BuildBowl(); break;
    case 12: BuildCross(); break;
    default: BuildFoothills(); break;
    }
    SaveHeights();
}

// Roads out of the village in each direction, most of the time.
static void Village(int x, int y)
{
    for (int d = 0; d < 4; d++)
        if (bd_rand() & 7)
            MakeRoad(x, y, d);
    AddVillage(x, y);
}

// The three height fields with a village somewhere (0x410d50, 0x410dd0, 0x410e50).
static void HeightsAndVillage(int base, int range)
{
    MakeHeights(base, range);
    PlantGrowth();
    int x = Rnd(0x60) + 0x10;
    int y = Rnd(0x60) + 0x10;
    Village(x, y);
}

// 0x410d50
void BuildFoothills(void)
{
    Trace("Build Foothils");
    HeightsAndVillage(0x20, 0x40);
}

// 0x410dd0
void BuildHighlands(void)
{
    Trace("Build Highlands");
    HeightsAndVillage(0, 0x80);
}

// 0x410e50
void BuildLowlands(void)
{
    Trace("Build Lowlands");
    HeightsAndVillage(0, 0x40);
}

// 0x410ed0  flat, a village and seven peaks
void BuildDesert(void)
{
    static const int s_nPeak[7] = { 100, 0x55, 0x55, 0x46, 0x46, 0x46, 0x46 };
    Trace("Build Desert");
    MakeHeights(0x2a, 0x10);
    int x = Rnd(0x60) + 0x10;
    int y = Rnd(0x60) + 0x10;
    AddVillage(x, y);
    for (int i = 0; i < 7; i++) {
        x = Rnd(0x60) + 0x10;
        y = Rnd(0x60) + 0x10;
        MakePeak(x, y, s_nPeak[i]);
    }
}

// 0x4110b0  covered in growth, trails, a village, paved strips and maybe a peak
void BuildJungle(void)
{
    Trace("Build Jungle");
    MakeHeights(0x40, 0x10);
    for (int x = 0; x < MAP_SIZE; x++)
        for (int y = 0; y < MAP_SIZE; y++)
            g_Map[x][y].type = (bd_rand() & 3) ? CT_GROWTH : CT_GROWTH2;
    int x = Rnd(0x60) + 0x10;
    int y = Rnd(0x60) + 0x10;
    int skip = bd_rand() & 3;
    for (int d = 0; d < 4; d++)
        if (d != skip)
            MakeTrail(x, y, d);
    AddVillage(x, y);
    int sx = (bd_rand() & 0x3f) + 0x20;
    int sy = (bd_rand() & 0x3f) + 0x20;
    skip = bd_rand() & 3;
    for (int d = 0; d < 4; d++)
        if (d != skip)
            MakeStrip(sx, sy, d, 0x40);
    if ((bd_rand() & 3) == 0) {
        x = Rnd(0x60) + 0x10;
        y = Rnd(0x60) + 0x10;
        MakePeak(x, y, 100);
    }
}

// 0x4111f0  paved strips and seven craters in a ring
void BuildGoons(void)
{
    static const int s_nCrater[7][2] = {
        { 0x40, 0x40 }, { 0x68, 0x40 }, { 0x58, 0x60 }, { 0x28, 0x60 },
        { 0x18, 0x40 }, { 0x28, 0x20 }, { 0x58, 0x20 },
    };
    Trace("Build Goons");
    MakeHeights(0x10, 4);
    PlantGrowth();
    int sx = (bd_rand() & 0x3f) + 0x20;
    int sy = (bd_rand() & 0x3f) + 0x20;
    for (int d = 0; d < 4; d++)
        MakeStrip(sx, sy, d, 0x10);
    for (int i = 0; i < 7; i++) {
        int a = bd_rand(), b = bd_rand(), c = bd_rand(), e = bd_rand();
        DigCrater(s_nCrater[i][0] + (b & 3) - (a & 3), s_nCrater[i][1] + (e & 3) - (c & 3));
    }
}

// 0x411350  low ground with eight flat-topped hills
void BuildButtes(void)
{
    Trace("Build Buttes");
    MakeHeights(0x10, 4);
    int x = Rnd(0x60) + 0x10;
    int y = Rnd(0x60) + 0x10;
    Village(x, y);
    for (int h = 0x78, r = 12; h > 0x38; h -= 8, r--) {
        int cx = Rnd(0x70) + 8;
        int cy = Rnd(0x70) + 8;
        FlattenDisc(cx, cy, h, r);
    }
    Roughen(); Smooth();
    Roughen(); Smooth();
}

// 0x411430  high ground with eight round pits
void BuildGopher(void)
{
    Trace("Build Gopher");
    MakeHeights(0x70, 4);
    PlantGrowth();
    int x = Rnd(0x60) + 0x10;
    int y = Rnd(0x60) + 0x10;
    Village(x, y);
    for (int h = 0, r = 0x18; r > 8; r -= 2, h += 12) {
        int cx = Rnd(0x70) + 8;
        int cy = Rnd(0x70) + 8;
        FlattenDisc(cx, cy, h, r);
    }
    Roughen(); Smooth();
    Roughen(); Smooth();
    Roughen(); Smooth();
    Roughen(); Smooth();
    Roughen();
}

// Writes h at the four mirror images of (64 + i, 64 + j).
static void SetMirrored(int i, int j, int h)
{
    BYTE v = h < 0 ? 0 : h < 0x80 ? (BYTE)h : 0x7f;
    g_Map[64 + i][64 + j].height = v;
    g_Map[64 - i][64 + j].height = v;
    g_Map[64 + i][64 - j].height = v;
    g_Map[64 - i][64 - j].height = v;
}

// 0x411520  one round hill in the middle
void BuildMound(void)
{
    Trace("Build Mound");
    for (int i = 0; i < 64; i++)
        for (int j = 0; j < 64; j++) {
            int h = 0x80 - (j * j + i * i) / 32;
            if (h >= 0)
                SetMirrored(i, j, h);
        }
    PlantGrowth();
    AddVillage(0x40, 0x40);
    for (int d = 0; d < 4; d++)
        if (bd_rand() & 7)
            MakeRoad(0x40, 0x40, d);
}

// 0x411640  rising from the middle to the edge
void BuildBowl(void)
{
    Trace("Build Bowl");
    for (int i = 0; i < 64; i++)
        for (int j = 0; j < 64; j++) {
            int h = (j * j + i * i) / 32;
            if (h > 0x80)
                h = 0x7f;
            SetMirrored(i, j, h);
        }
    PlantGrowth();
    AddVillage(0x40, 0x40);
    for (int d = 0; d < 4; d++)
        if (bd_rand() & 7)
            MakeRoad(0x40, 0x40, d);
}

// 0x4117b0  a stepped pyramid seen from above: a cross of high ground
void BuildCross(void)
{
    Trace("Build Cross");
    for (int i = 0; i < 64; i++)
        for (int j = 0; j < 64; j++) {
            int h = 0x7f - 4 * (j < i ? j : i);
            if (h >= 0)
                SetMirrored(i, j, h);
        }
    Roughen();
    Smooth();
    PlantGrowth();
    int x = Rnd(0x60) + 0x10;
    int y = Rnd(0x60) + 0x10;
    AddVillage(x, y);
    for (int d = 0; d < 4; d++)
        if (bd_rand() & 7)
            MakeRoad(x, y, d);
}

// One midpoint step: the points between two known ones along x get their mean plus noise.
static int Midpoint(int a, int b, int rough)
{
    int v = a + 1 + b;
    if (rough > 1) {
        int r1 = bd_rand(), r2 = bd_rand();
        v += (r2 & 0x7fffffff) % rough - (r1 & 0x7fffffff) % rough;
    }
    return v / 2;
}

// 0x411a50  fills the rows halfway between known rows (every span-th column)
static void MidpointX(int step, int span, int rough)
{
    int half = step / 2;
    for (int x = half; x < MAP_SIZE; x += step)
        for (int y = 0; y < MAP_SIZE; y += span)
            SetHeight(&g_Map[x][y].height,
                      Midpoint(g_Map[x - half][y].height, g_Map[(x + half) % MAP_SIZE][y].height, rough));
}

// 0x411bb0  fills the columns halfway between known columns (every step-th row)
static void MidpointY(int step, int span, int rough)
{
    int half = span / 2;
    for (int x = 0; x < MAP_SIZE; x += step)
        for (int y = half; y < MAP_SIZE; y += span)
            SetHeight(&g_Map[x][y].height,
                      Midpoint(g_Map[x][(y + half) % MAP_SIZE].height, g_Map[x][y - half].height, rough));
}

// 0x4118e0  a height field from base to base + range: corners every 32 cells, midpoints with
// noise halving at each level, then some roughening and smoothing.
void MakeHeights(int base, int range)
{
    for (int x = 0; x < MAP_SIZE; x += 32)
        for (int y = 0; y < MAP_SIZE; y += 32)
            SetHeight(&g_Map[x][y].height, Rnd(range) + base);
    MidpointX(0x20, 0x20, range / 2);  MidpointY(0x10, 0x20, range / 2);
    MidpointX(0x10, 0x10, range / 4);  MidpointY(8, 0x10, range / 4);
    MidpointX(8, 8, range / 8);        MidpointY(4, 8, range / 8);
    MidpointX(4, 4, range / 16);       MidpointY(2, 4, range / 16);
    MidpointX(2, 2, range / 32);       MidpointY(1, 2, range / 32);
    switch (Rnd(6)) {
    case 0: Roughen();                  // falls through
    case 1: Smooth();                   // falls through
    case 2: Roughen();                  // falls through
    case 3: Smooth();                   // falls through
    case 4: Roughen();                  // falls through
    case 5:
        if (bd_rand() & 1)
            Smooth();
    }
}

// 0x411d00  every height moves by -1, 0 or +1
void Roughen(void)
{
    for (int x = 0; x < MAP_SIZE; x++)
        for (int y = 0; y < MAP_SIZE; y++) {
            int r1 = bd_rand(), r2 = bd_rand();
            SetHeight(&g_Map[x][y].height, g_Map[x][y].height + (r2 & 1) - (r1 & 1));
        }
}

// 0x411d50  each height becomes a weighted mean with its four neighbours (wrapping round)
void Smooth(void)
{
    for (int x = 0; x < MAP_SIZE; x++)
        for (int y = 0; y < MAP_SIZE; y++) {
            unsigned v = (g_Map[x][(y + 127) % MAP_SIZE].height + g_Map[x][(y + 1) % MAP_SIZE].height
                          + g_Map[x][y].height * 2 + g_Map[(x + 127) % MAP_SIZE][y].height + 3
                          + g_Map[(x + 1) % MAP_SIZE][y].height) / 6;
            g_Map[x][y].newHeight = v < 0x80 ? (BYTE)v : 0x7f;
        }
    for (int x = 0; x < MAP_SIZE; x++)
        for (int y = 0; y < MAP_SIZE; y++)
            g_Map[x][y].height = g_Map[x][y].newHeight;
}

// 0x411e90
void SaveHeights(void)
{
    for (int x = 0; x < MAP_SIZE; x++)
        for (int y = 0; y < MAP_SIZE; y++) {
            BYTE h = g_Map[x][y].height;
            g_Map[x][y].newHeight = h < 0x80 ? h : 0x7f;
        }
}

// 0x411ec0  cells further than about 63 from the middle are outside the arena
void MarkArena(void)
{
    for (int i = 0; i < 64; i++)
        for (int j = 0; j < 64; j++) {
            int dx = 63 - j, dy = 63 - i;
            BYTE out = dx * dx + dy * dy > 0xf80;
            g_Map[i][j].outside = out;
            g_Map[127 - i][j].outside = out;
            g_Map[i][127 - j].outside = out;
            g_Map[127 - i][127 - j].outside = out;
        }
}

// 0x411f70  water where the height is 0, 1000 seeds of growth that spread twice, half of it the
// second kind.
void PlantGrowth(void)
{
    for (int x = 0; x < MAP_SIZE; x++)
        for (int y = 0; y < MAP_SIZE; y++)
            g_Map[x][y].type = g_Map[x][y].height == 0;
    for (int i = 0; i < 1000; i++) {
        int r1 = bd_rand(), r2 = bd_rand();
        g_Map[r2 & 0x7f][r1 & 0x7f].type = CT_GROWTH;
    }
    for (int pass = 0; pass < 2; pass++)
        for (int x = 1; x < 127; x++)
            for (int y = 1; y < 127; y++) {
                if (g_Map[x][y].outside)
                    continue;
                BYTE t;
                switch (bd_rand() & 3) {
                case 0: t = g_Map[x - 1][y].type; break;
                case 1: t = g_Map[x + 1][y].type; break;
                case 2: t = g_Map[x][y - 1].type; break;
                default: t = g_Map[x][y + 1].type; break;
                }
                if (t == CT_GROWTH)
                    g_Map[x][y].type = CT_GROWTH;
            }
    for (int x = 0; x < MAP_SIZE; x++)
        for (int y = 0; y < MAP_SIZE; y++)
            if (g_Map[x][y].type == CT_GROWTH && (bd_rand() & 1))
                g_Map[x][y].type = CT_GROWTH2;
}

// Picks a random cell for AddVillage (x from the second rand).
static Cell& RandomCell(void)
{
    int r1 = bd_rand(), r2 = bd_rand();
    return g_Map[r2 & 0x7f][r1 & 0x7f];
}

// 0x4120d0  a village of 3-8 cells' radius, thinning out from the middle
// QUIRK: the 30 bits of growth and 20 houses land anywhere on the map, not near the village.
// QUIRK: a village too near y = 0 moves x instead of y.
void AddVillage(int x, int y)
{
    Trace("Add Village");
    int r = Rnd(6) + 3;
    if (x - r < 0)
        x = r;
    if (r + x > 0x7f)
        x = 0x7f - r;
    if (y - r < 0)
        x = r;
    if (y + r > 0x7f)
        y = 0x7f - r;
    for (int i = 0; i < 30; i++) {
        Cell& c = RandomCell();
        if (c.type != CT_ROAD && c.type != CT_PAVED)
            c.type = (~bd_rand() & 1) | CT_GROWTH;
    }
    for (int i = 0; i < 20; i++) {
        Cell& c = RandomCell();
        if (c.type != CT_ROAD && c.type != CT_PAVED)
            c.type = CT_TOWN;
    }
    int n = r * 2;
    for (int i = 1; i < r; i++)
        for (int j = 1; j < r; j++) {
            int d = i + j;
            if (d <= Rnd(n)) g_Map[x + i][y + j].type = CT_TOWN;
            if (d <= Rnd(n)) g_Map[x - i][y + j].type = CT_TOWN;
            if (d <= Rnd(n)) g_Map[x + i][y - j].type = CT_TOWN;
            if (d <= Rnd(n)) g_Map[x - i][y - j].type = CT_TOWN;
        }
}

// 0x412350  a stepped hill: squares of growing size, 4 lower at each step
void MakePeak(int x, int y, int h)
{
    for (int k = 0; k < h / 4; k++, h -= 4)
        for (int i = -k; i <= k; i++)
            for (int j = -k; j <= k; j++) {
                int cx = x + i, cy = y + j;
                if (cx < 0 || cx >= MAP_SIZE || cy < 0 || cy >= MAP_SIZE)
                    continue;
                Cell& c = g_Map[cx][cy];
                if (!c.outside && c.height < h) {
                    SetHeight(&c.height, h);
                    c.type = CT_PEAK;
                }
            }
}

// 0x412460  one crate for every $2000 of starting cash (the odd thousand a coin toss)
// QUIRK: a cell is only refused when it is outside the arena and taken, so crates can land
// outside the arena or on top of each other.
void PlaceCrates(void)
{
    int k = g_nStartCash / 1000;
    int n = k / 2 + ((k & 1) ? (bd_rand() & 1) : 0);
    for (; n > 0; n--) {
        int cx, cy;
        do {
            cx = Rnd(0x7c) + 2;
            cy = Rnd(0x7c) + 2;
        } while (g_Map[cx][cy].outside && ObjectAtCell(cx, cy) != NULL);
        AddObject(new Crate(cx, cy));
    }
}

// 0x412560  0-4 landmines (weapon 21) owned by nobody (8); the same QUIRK as PlaceCrates
void PlaceMines(void)
{
    for (int n = Rnd(5); n > 0; n--) {
        int cx, cy;
        do {
            cx = Rnd(0x7c) + 2;
            cy = Rnd(0x7c) + 2;
        } while (g_Map[cx][cy].outside && ObjectAtCell(cx, cy) != NULL);
        AddObject(new Mine(cx, cy, 8, 21));
    }
}

// 0x412640  a crater with a rim: inside, the ground is cut down to a dome of radius 13
void DigCrater(int x, int y)
{
    static const int s_nQuad[4][2] = { { 1, 1 }, { 1, -1 }, { -1, -1 }, { -1, 1 } };
    for (int i = 0; i < 13; i++)
        for (int j = 0; j < 13; j++) {
            int h = 0x7f - i * i - j * j;
            for (int q = 0; q < 4; q++) {
                Cell& c = g_Map[x + s_nQuad[q][0] * i][y + s_nQuad[q][1] * j];
                if (h < c.height) {
                    if (h > 0)
                        c.type = CT_ROAD;
                } else {
                    SetHeight(&c.height, h);
                    if (h < 0x71)
                        c.type = (i == 0 || j == 0) ? CT_TOWN : CT_LAND;
                    else
                        c.type = CT_GROWTH;
                }
            }
        }
}

// 0x412740  a flat disc of land at height h
void FlattenDisc(int x, int y, int h, int r)
{
    for (int i = -r; i <= r; i++)
        for (int j = -r; j <= r; j++) {
            int cx = x + i, cy = y + j;
            if (j * j + i * i <= (r - 1) * r && cx >= 0 && cx < MAP_SIZE && cy >= 0 && cy < MAP_SIZE) {
                SetHeight(&g_Map[cx][cy].height, h);
                g_Map[cx][cy].type = CT_LAND;
            }
        }
}

// The walk of MakeRoad and MakeTrail: from (x, y) towards dir or the next direction round,
// taking dir when the next direction's step changes the height less (a coin toss when equal).
// QUIRK: that is the step with the larger climb that wins, the reverse of what a road wants.
template <class F> static void Walk(int x, int y, int dir, F mark)
{
    int d2 = (dir + 1) % 4;
    do {
        Cell& c = g_Map[x][y];
        mark(c);
        int ax = x + s_nDX[dir], ay = y + s_nDY[dir];
        int bx = x + s_nDX[d2], by = y + s_nDY[d2];
        int h = c.height;
        int da = abs(h - g_Map[ax][ay].height);
        int db = abs(h - g_Map[bx][by].height);
        if (db < da || (db <= da && (bd_rand() & 1))) {
            x = ax;
            y = ay;
        } else {
            x = bx;
            y = by;
        }
    } while (x > 0 && y > 0 && x < 0x7f && y < 0x7f);
}

// 0x412820
void MakeRoad(int x, int y, int dir)
{
    Walk(x, y, dir, [](Cell& c) { c.type = CT_ROAD; });
}

// 0x412950  a road through growth only: it clears growth to land
void MakeTrail(int x, int y, int dir)
{
    Walk(x, y, dir, [](Cell& c) { if (c.type == CT_GROWTH || c.type == CT_GROWTH2) c.type = CT_LAND; });
}

// 0x412aa0  a strip 7 cells wide, set across the walk at height h, wandering towards dir and
// the next direction round until it leaves the map.
void MakeStrip(int x, int y, int dir, int h)
{
    static const int s_nStep[4][2]   = { { 1, 0 }, { 0, 1 }, { -1, 0 }, { 0, -1 } };
    static const int s_nAcross[4][2] = { { -1, 1 }, { -1, -1 }, { 1, -1 }, { 1, 1 } };
    RECT rc = { 0, 0, MAP_SIZE, MAP_SIZE };
    int ax = s_nAcross[dir][0], ay = s_nAcross[dir][1];
    POINT p;
    do {
        int px = x - 3 * ax, py = y - 3 * ay;
        for (int k = 0; k < 7; k++, px += ax, py += ay) {
            POINT q = { px, py };
            if (PtInRect(&rc, q)) {
                g_Map[px][py].type = CT_PAVED;
                SetHeight(&g_Map[px][py].height, h);
            }
        }
        int d = (dir + 1) % 4;
        if (bd_rand() & 1)
            d = dir;
        y += s_nStep[d][1];
        x += s_nStep[d][0];
        p.x = x;
        p.y = y;
    } while (PtInRect(&rc, p));
}
