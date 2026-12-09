// player.cpp - the players (original module 0x4060e0-0x407f7f): the computer players'
// aiming, target choice and shopping, setting the tanks out on the map, and drawing the tanks
// and the effects around them into the world views.

#include <string.h>
#include <math.h>
#include "player.h"
#include "gamedata.h"
#include "entry.h"
#include "world.h"
#include "battle.h"
#include "text.h"
#include "surface.h"
#include "pen.h"
#include "present.h"
#include "clock.h"
#include "infopanel.h"

Player g_Players[8];                            // 0x43a348
int*   g_pFlameFrames;                          // 0x43a998

static const char* s_pszComputerNames[8] = {    // 0x42d4e0
    "The Human", "ai Bert", "ai Eddy", "ai Phil", "ai Sam", "ai Tor", "ai Hank", "ai Fred"
};

// How many times a computer must pick a computer (s_nTeamOdds[teamwork]) or a human
// (s_nTeamOdds[4 - teamwork]) before it settles on one.
static const short s_nTeamOdds[5] = { 1, 1, 1, 2, 5 };     // 0x42d508

// Halving steps when finding the power for a shot, by brains (plus 0-3).
static const int s_nAimSteps[5] = { 1, 2, 3, 5, 8 };       // 0x42d518

// 0x4060e0
// A computer's turn: one chance in eight each frame (always once the human is out) to use up
// its gear, pick a weapon, aim, say a quip and fire. Sparklers when it is the last one
// standing or short of ammunition money.
void ComputerTurn(int i)
{
    if (g_nShotsFlying != 0 && g_bHumanOut == 0)
        return;
    Player* p = &g_Players[i];
    if (p->state == PS_DEAD || ((p->flags & 1) != 0 && g_bHumanOut == 0) || p->bHuman != 0)
        return;
    unsigned w = (g_bHumanOut == 0) ? (bd_rand() & 7) : 0;
    if (w != 0)
        return;
    for (int item = 11; item >= 0; item--)
        UseItem(i, item);
    int alive = 0;
    for (int n = 0; n < g_nPlayers; n++)
        if (g_Players[n].state == PS_ALIVE)
            alive++;
    int money = p->ammoCost;
    if (g_bHumanOut != 0)
        money -= p->ammo[18] + p->ammo[14] + p->ammo[15] + p->ammo[16] + p->ammo[17] + p->ammo[13];
    if (alive < 2 || money < (int)(bd_rand() & 0x3f)) {
        w = 19;
    } else {
        for (;;) {
            w = (bd_rand() & 0xffff) % 20;
            if (g_bHumanOut != 0 && (w == 13 || w == 14 || (14 < w && w < 19)))
                continue;
            if (p->ammo[w] != 0)
                break;
        }
    }
    p->weapon = (short)w;
    switch (w) {
    case 12:
        p->power = 0;
        break;
    default:
        AimAt(p, &g_Players[(short)PickTarget(p, i)]);
        break;
    case 15:
    case 16:
    case 17:
    case 18:
        AimAnywhere(p);
        break;
    case 19:
        p->elevation = 90;
        p->power = p->stat[STAT_STRUCTURE];
        break;
    }
    PickQuip(p->message);
    p->flags |= 1;
}

// 0x4062c0
// A hit tank's last shot: a random weapon it still has (not 15-18), straight up at no power,
// with last words.
void LastShot(int i)
{
    Player* p = &g_Players[i];
    p->state = PS_DYING;
    for (;;) {
        unsigned w = (bd_rand() & 0xffff) % 20;
        BYTE b = (BYTE)w;
        if (g_bHumanOut != 0 && (b == 13 || b == 14))
            continue;
        if ((b < 15 || 18 < b) && p->ammo[w] != 0) {
            p->power = 0;
            p->weapon = w;
            p->elevation = 90;
            PickLastWords(p->message);
            p->flags |= 1;
            return;
        }
    }
}

// 0x406360
// Uses one of an item if the stat it refills is not full.
int UseItem(int i, int item)
{
    Player* p = &g_Players[i];
    if (p->state == PS_ALIVE && p->items[item] != 0) {
        int kind = g_Items[item].kind;
        int max = g_nTankStat[kind];
        int v = p->stat[kind];
        if (v < max) {
            v += g_Items[item].value;
            if (max < v)
                v = max;
            p->stat[kind] = v;
            p->items[item]--;
            // The refund steps through the item table 0x18 bytes at a time, half an entry
            // (original).
            p->itemCost -= *(int*)((BYTE*)&g_Items[0].cost + item * 0x18);
            return 1;
        }
    }
    return 0;
}

// 0x406400
// Picks a target among the others still standing: keeps drawing until it has drawn enough
// computers or enough humans (see s_nTeamOdds).
int PickTarget(Player* p, int self)
{
    int vsComputer = (int)((__int64)(bd_rand() & 0xffff) % (__int64)s_nTeamOdds[g_nTeamwork]) + 1;
    int vsHuman = (int)((__int64)(bd_rand() & 0xffff) % (__int64)s_nTeamOdds[4 - g_nTeamwork]) + 1;
    int t = self;
    if ((short)vsComputer == 0)
        return t;
    while ((short)vsHuman != 0) {
        int k = (int)((__int64)(bd_rand() & 0xffff) % (__int64)(g_nAlive - 1));
        for (t = 0; (short)t < 8; t++) {
            if ((short)t != self && g_Players[(short)t].state != PS_DEAD) {
                k--;
                if ((short)k < 0)
                    break;
            }
        }
        if (g_Players[(short)t].bHuman == 0)
            vsComputer--;
        else
            vsHuman--;
        if ((short)vsComputer == 0)
            return t;
    }
    return t;
}

// 0x4064d0
// Aims at a tank: the bearing to it and 45 degrees, both off by up to (4 - brains) * 2 and
// * 10; then halves the power range a few times to land at its distance. Returns 0 if even
// full power falls short (it fires at full power).
int AimAt(Player* p, Player* t)
{
    short err = 4 - (short)g_nBrains;
    int bearing = (short)Angle(-(p->y - t->y), p->x - t->x);
    int elevation = 0x2d;
    if (err != 0) {
        int e = err;
        bearing = bearing + (int)((__int64)(bd_rand() & 0xffff) % (__int64)(e * 4 + 1)) - e * 2;
        elevation = (int)((__int64)(bd_rand() & 0xffff) % (__int64)(e * 0x14 + 1)) - e * 10 + 0x2d;
    }
    int dx = (p->x - t->x) * 0x14;
    int dy = (p->y - t->y) * 0x14;
    int dist = (int)sqrt((double)(dx * dx + dy * dy));
    int hi = p->stat[STAT_STRUCTURE];
    int lo = 0;
    int landing[2];
    if (TraceShot(p, bearing, elevation, hi, landing) - dist < 1) {
        p->elevation = (short)elevation;
        p->bearing = (short)bearing;
        p->power = (short)hi;
        return 0;
    }
    int steps = (bd_rand() & 3) + s_nAimSteps[g_nBrains];
    int m;
    for (;;) {
        m = hi;
        if (steps < 0)
            break;
        m = (hi + 1 + lo) / 2;
        int d = TraceShot(p, bearing, elevation, m, landing) - dist;
        if (d < 0) {
            lo = m;
        } else {
            hi = m;
            if (d < 1) {
                lo = m;
                break;
            }
        }
        steps--;
    }
    p->bearing = (short)bearing;
    p->elevation = (short)elevation;
    p->power = (short)((short)m + 1 + (short)lo) / 2;
    return 1;
}

// 0x4066a0
// For the weapons that need no target: tries 1 + brains*2 random shots and keeps the one that
// lands highest.
void AimAnywhere(Player* p)
{
    unsigned a = bd_rand();
    unsigned b = bd_rand();
    p->elevation = (a & 0xffff) % 0x2e + (b & 0xffff) % 0x2e;
    p->power = (int)((__int64)(bd_rand() & 0xffff) % (__int64)(p->stat[STAT_STRUCTURE] + 1));
    unsigned bearing = (bd_rand() & 0xffff) % 0x168;
    p->bearing = bearing;
    int landing[2];
    TraceShot(p, bearing, p->elevation, p->power, landing);
    int best;
    if (landing[0] < 0 || landing[1] < 0 || 0x7f < landing[0] || 0x7f < landing[1])
        best = -1;
    else
        best = g_Map[landing[0]][landing[1]].height;
    short n = (short)g_nBrains * 2;
    for (int k = n; 0 < k; k--) {
        unsigned r1 = bd_rand();
        unsigned r2 = bd_rand();
        unsigned r3 = bd_rand();
        int max = p->stat[STAT_STRUCTURE];
        unsigned r4 = bd_rand();
        int power = (short)((__int64)(r3 & 0xffff) % (__int64)(max + 1));
        int elevation = (short)((short)((r1 & 0xffff) % 0x2e) + (short)((r2 & 0xffff) % 0x2e));
        int brg = (short)((r4 & 0xffff) % 0x168);
        TraceShot(p, brg, elevation, power, landing);
        if (-1 < landing[0] && -1 < landing[1] && landing[0] < 0x80 && landing[1] < 0x80) {
            BYTE h = g_Map[landing[0]][landing[1]].height;
            if ((short)best < (short)(unsigned short)h) {
                p->elevation = elevation;
                p->power = power;
                p->bearing = brg;
                best = h;
            }
        }
    }
}

// 0x406850
// Flies a shot in steps of 1/20 cell, without wind, until it is below the ground (the test
// compares the height in 1/20 cells with the ground height in cells, so it runs on well past
// the surface; original). Returns the distance it covered, in 1/20 cells, and the cell.
int TraceShot(Player* p, int bearing, int elevation, int power, int* landing)
{
    int vz = g_nSin1024[elevation] * power * 5 / 1024;
    int horiz = g_nCos1024[elevation] * power / 1024;
    int vy = g_nSin1024[bearing] * horiz / 1024;
    int vx = -(g_nCos1024[bearing] * horiz / 1024);
    int x0 = p->x * 0x14;
    int y0 = p->y * 0x14;
    int x = x0, y = y0;
    int z = g_Map[p->x][p->y].height * 0x14;
    for (;;) {
        int cx = x / 0x14;
        int cy = y / 0x14;
        int h;
        if (cx < 0 || 0x7f < cx || cy < 0 || 0x7f < cy)
            h = 0;
        else
            h = g_Map[cx][cy].height;
        if (z < h)
            break;
        x += vx;
        y += vy;
        z += vz;
        vz -= g_nGravity;
    }
    landing[0] = x / 0x14;
    landing[1] = y / 0x14;
    int dx = x0 - x;
    int dy = y0 - y;
    return (int)sqrt((double)(dx * dx + dy * dy));
}

// 0x4069f0
// Places the tanks on free cells inside the arena (not next to its edge), resets them, gives
// them their colours in random order, and names and equips the computers.
void InitPlayers(void)
{
    for (int x = 0; x < MAP_SIZE; x++)
        for (int y = 0; y < MAP_SIZE; y++)
            g_Map[x][y].occupant = NO_PLAYER;
    int newGame = g_nRound;
    for (short i = 0; i < 8; i++) {
        g_Players[i].color = (BYTE)i;
        g_Players[i].state = PS_DEAD;
        if (newGame == 1)
            g_Players[i].prestige = 0;
    }
    g_nAlive = g_nPlayers;
    for (short i = 0; i < g_nAlive; i++) {
        Player* p = &g_Players[i];
        short x, y;
        short k;
        do {
            do {
                do {
                    x = (short)((bd_rand() & 0xffff) % 0x7c) + 2;
                    y = (short)((bd_rand() & 0xffff) % 0x7c) + 2;
                } while (g_Map[x][y].outside != 0);
            } while (g_Map[x - 1][y].outside != 0 || g_Map[x][y - 1].outside != 0 ||
                     g_Map[x + 1][y].outside != 0 || g_Map[x][y + 1].outside != 0);
            for (k = 0; k < i; k++)
                if (g_Players[k].x == x && g_Players[k].y == y)
                    break;
        } while (k != i);
        p->x = x;
        p->y = y;
        p->power = 0x32;
        p->elevation = 0x2d;
        p->bearing = 0x168;
        g_Map[x][y].occupant = (BYTE)i;
        g_Map[x][y].type = 0;
        p->weapon = 0;
        p->stat[0] = g_nTankStat[0];
        p->stat[1] = g_nTankStat[1];
        p->stat[2] = g_nTankStat[2];
        p->stat[3] = g_nTankStat[3];
        short r = (short)(bd_rand() & 7);
        BYTE c = g_Players[r].color;
        g_Players[r].color = p->color;
        p->color = c;
        p->state = PS_ALIVE;
        p->bHuman = i < g_nHumans;
        p->unknown85 = 0;
        p->unknown92 = 0;
        p->flags = 0;
        p->message[0] = '\0';
        if (i >= g_nHumans) {
            strcpy(p->name, s_pszComputerNames[i]);
            RandomOrder(p);
        }
        if (p->upgrades & 0x10)
            p->flags |= 2;
        if (p->upgrades & 0x20)
            p->flags |= 4;
        p->ammo[19] = 0xff;             // sparklers never run out
    }
    g_nWeaponScrollMax = 0;
    g_nWeaponMark = 0;
    g_nWeaponScroll = 0;
}

// Money to shop with: the starting money in a new game, else everything the player has,
// spent or not.
static int OrderBudget(Player* p)
{
    if (g_nRound == 1)
        return g_nStartMoney;
    return p->cash + p->ammoCost + p->upgradeCost + p->itemCost;
}

// 0x406c90
// Each affordable extra with a chance that falls as its cost rises, ten tracers, then random
// ammunition and gear until little money is left (less the cleverer the computer: 25 per
// brains step below 5). Gear counts are not capped (original).
void RandomOrder(Player* p)
{
    p->cash = OrderBudget(p);
    p->upgrades = 0;
    memset(p->ammo, 0, sizeof(p->ammo));
    memset(p->items, 0, sizeof(p->items));
    p->upgradeCost = 0;
    p->itemCost = 0;
    p->ammoCost = 0;
    for (int b = 0; b < NUM_UPGRADES; b++) {
        if (g_Upgrades[b].prestige <= p->prestige) {
            int cash = p->cash;
            int cost = (short)g_Upgrades[b].cost;
            // Divides by the money left: no money, no game (original).
            if (cost * 2 < (int)((__int64)(bd_rand() & 0xffff) % (__int64)cash)) {
                p->cash = cash - cost;
                p->upgrades |= (BYTE)(1 << b);
                p->upgradeCost += cost;
            }
        }
    }
    int tracers = (short)(g_Weapons[0].cost * 10);
    if (tracers <= p->cash) {
        int cash = p->cash - tracers;
        p->cash = cash;
        p->ammoCost += tracers;
        p->ammo[0] = 10;
        if ((5 - g_nBrains) * 25 < cash) {
            do {
                if ((bd_rand() & 1) == 0) {
                    int i = (short)((bd_rand() & 0xffff) % 19);
                    if ((int)g_Weapons[i].prestige <= p->prestige && p->ammo[i] != 250) {
                        int cost = (short)g_Weapons[i].cost;
                        if (cost <= p->cash) {
                            p->cash -= cost;
                            p->ammoCost += cost;
                            p->ammo[i]++;
                        }
                    }
                } else {
                    int i = (short)((bd_rand() & 0xffff) % 12);
                    if (g_Items[i].prestige <= p->prestige) {
                        int cost = (short)g_Items[i].cost;
                        if (cost <= p->cash) {
                            p->cash -= cost;
                            p->itemCost += cost;
                            p->items[i]++;
                        }
                    }
                }
            } while ((5 - g_nBrains) * 25 < p->cash);
        }
    }
}

// 0x406ee0
// One more of every gear item than thousands of money, five tracers per that, each extra
// costing under a tenth of what is left, then a round of every weapon at a time until little
// money is left.
void DefaultOrder(Player* p)
{
    p->cash = OrderBudget(p);
    p->upgrades = 0;
    memset(p->ammo, 0, sizeof(p->ammo));
    memset(p->items, 0, sizeof(p->items));
    p->upgradeCost = 0;
    p->itemCost = 0;
    p->ammoCost = 0;
    int n = (p->cash + 999) / 1000 + 1;
    for (int i = 0; i < NUM_ITEMS; i++) {
        if (g_Items[i].prestige <= p->prestige) {
            p->items[i] = (BYTE)n;
            p->itemCost += n * (short)g_Items[i].cost;
        }
    }
    int cash = p->cash - p->itemCost;
    p->cash = cash;
    int tracers = (short)((short)(n * 5) * (WORD)g_Weapons[0].cost);
    if (tracers <= cash) {
        p->ammo[0] = (BYTE)(n * 5);
        p->ammoCost += tracers;
        p->cash = cash - tracers;
        for (int b = 0; b < NUM_UPGRADES; b++) {
            int cost = (short)g_Upgrades[b].cost;
            if (g_Upgrades[b].prestige <= p->prestige && cost <= (cash - tracers) / 10) {
                p->upgrades |= (BYTE)(1 << b);
                p->upgradeCost += cost;
            }
        }
        p->cash -= p->upgradeCost;
        if ((5 - g_nBrains) * 25 < p->cash) {
            do {
                for (int i = 0; i < 19; i++) {
                    if ((int)g_Weapons[i].prestige <= p->prestige && p->ammo[i] != 250) {
                        int cost = (short)(WORD)g_Weapons[i].cost;
                        if (cost <= p->cash) {
                            p->cash -= cost;
                            p->ammoCost += cost;
                            p->ammo[i]++;
                        }
                    }
                }
            } while ((5 - g_nBrains) * 25 < p->cash);
        }
    }
}

// The drawing routines below address the 524-wide world views with fixed row lengths
// (VIEW_W), as the original does; the depth buffer runs bottom-up, so a step down the screen
// is a step back in it. Each sprite pixel is drawn only where the depth already there is not
// above the sprite's.

// 0x407100
// A tank: one of eight 14x14 frames for the direction it faces as seen from the camera, in
// one of three tilts, recoloured to its colour (colours 5-7 at half brightness). Drawn into
// the terrain view (pen there) it also writes its depth, rising one step every second row;
// elsewhere it is only tested against the depth.
void DrawTank(Pen* pen, int x, int y, BYTE z, int i)
{
    if (!(0 < x && x < 0x20b && 0x11 < y && y < 0x1df))
        return;
    bool other = pen->bits != g_pTerrainView->Bits();
    int  facing = g_Players[i].bearing + 0x125 + g_nViewAngle;
    int  tilt = (short)(2 - (short)(g_nViewTilt / 0x23));
    BYTE* spr = g_pSprites->Bits() + g_pSprites->Pitch() * (0x96 + tilt * 0xe) + 200 +
                (short)((facing % 0x168) / 0x2d) * 0xe;
    int di, si = 0;
    if (other) {
        int t = y + tilt * 3;
        si = x + t * -VIEW_W + 0x3ef09;
        di = x - 0x1aa3 + t * VIEW_W;
    } else {
        di = x + (y + tilt * 3) * -VIEW_W + 0x3ef09;
    }
    BYTE* dst = pen->bits;
    BYTE* depth = g_pDepthView->Bits();
    BYTE  color = g_Players[i].color;
    BYTE  ramp = g_byRampBase[color];
    for (short row = 0; row < 0xe; row++) {
        if (di < 1)
            return;
        for (int k = 0; k < 0xe; k++) {
            BYTE s = spr[k];
            BYTE c = (color < 5) ? (BYTE)((s & 0x1f) + ramp - 0xc) : (BYTE)((s >> 1 & 0xf) + ramp - 8);
            if (other) {
                if (depth[si + k] <= z && s != 0)
                    dst[di + k] = c;
            } else if (depth[di + k] <= z && s != 0) {
                dst[di + k] = c;
                depth[di + k] = z;
            }
        }
        if (row & 1)
            z++;
        if (other) {
            si -= VIEW_W;
            di += VIEW_W;
        } else {
            di -= VIEW_W;
        }
        spr += g_pSprites->Pitch();
    }
}

// 0x407550
// An 8x8 shot sprite into the world view.
void DrawShot(int x, int y, BYTE z, int frame)
{
    if (!(0x14 < y && y < 0x1dc))
        return;
    BYTE* spr = g_pSprites->Bits() + g_pSprites->Pitch() * 0x8c + 200 + frame * 8;
    int di = x - 0x834 + y * VIEW_W;
    int si = x + y * -VIEW_W + 0x3dca0;
    BYTE* world = g_pWorldView->Bits();
    BYTE* depth = g_pDepthView->Bits();
    for (short row = 0; row < 8; row++) {
        if (di < 1 || si < 1)
            return;
        for (int k = 0; k < 8; k++)
            if (depth[si + k] <= z && spr[k] != 0)
                world[di + k] = spr[k];
        si -= VIEW_W;
        di += VIEW_W;
        spr += g_pSprites->Pitch();
    }
}

// 0x4076e0
// The shield bubble round a tank: darkens the world inside one of eight 20x20 shapes, the
// more the weaker the shield (stat 1, out of 150).
void DrawShield(int x, int y, int z, int i)
{
    unsigned anim = g_nFrame & 7;
    if (!(3 < x && x < 0x208 && 0xe < y && y < 0x1e2))
        return;
    int t = y + (short)((2 - (short)(g_nViewTilt / 0x23)) * 3);
    int di = x + t * VIEW_W - 0x20ca;
    int si = x + t * -VIEW_W + 0x3f52a;
    BYTE* spr = g_pSprites->Bits() + g_pSprites->Pitch() * (((int)anim >> 2) * 0x14) +
                ((g_nFrame & 3) + 0xc) * 0x14;
    const BYTE* bulge = g_byShieldDepth;
    short dark = 0x20 - (short)((g_Players[i].stat[STAT_SHIELD] * 0x1c) / 0x96);
    BYTE* world = g_pWorldView->Bits();
    BYTE* depth = g_pDepthView->Bits();
    for (short row = 0; row < 0x14; row++) {
        if (di < 1 || si < 1)
            return;
        for (int k = 0; k < 0x14; k++) {
            if (spr[k] == 0 && (int)depth[si + k] <= z + bulge[k]) {
                int v = (world[di + k] & 0x1f) * dark;
                world[di + k] = (BYTE)(v / 0x20) | 0x80;
            }
        }
        di += VIEW_W;
        si -= VIEW_W;
        bulge += 0x14;
        spr += g_pSprites->Pitch();
    }
}

// 0x407960
// A spark: a random one of eight 10-wide frames, shorter the steeper the view.
void DrawSpark(int x, int y, int z)
{
    if (!(3 < y && y < 0x1cc && 4 < x && x < 0x208))
        return;
    short s = 10 - (short)(g_nViewTilt / 9);
    int si = x + y * -VIEW_W;
    int di = x - 5;
    unsigned r = bd_rand();
    BYTE* spr = g_pSprites->Bits() + g_pSprites->Pitch() * (0x14 + (int)s) + ((r & 7) + 0x10) * 10;
    BYTE* world = g_pWorldView->Bits();
    BYTE* depth = g_pDepthView->Bits();
    if (s < 0x14) {
        di += y * VIEW_W;
        si += 0x3d46f;
        for (int rows = 0x14 - s; rows != 0; rows--) {
            for (int k = 0; k < 10; k++)
                if ((int)depth[si + k] <= z && spr[k] != 0)
                    world[di + k] = spr[k];
            spr += g_pSprites->Pitch();
            di += VIEW_W;
            si -= VIEW_W;
        }
    }
}

// 0x407b60
// A flame, drawn upwards from (x,y); the frame flickers through a table of 32 made on first
// use.
void DrawFlame(int x, int y, int z, int seed)
{
    if (g_pFlameFrames == NULL) {
        g_pFlameFrames = (int*)operator new(0x80);
        for (int k = 0; k < 0x20; k++)
            g_pFlameFrames[k] = (int)bd_rand() % 4 + 2;
    }
    if (!(0x13 < y && y < 0x1e0 && 4 < x && x < 0x208))
        return;
    int si = x + y * -VIEW_W;
    int di = x - 5;
    short h = (short)(g_nViewTilt / 6) + 5;
    int f = g_pFlameFrames[(g_nFrame / 3 + seed) & 0x1f];
    BYTE* spr = g_pSprites->Bits() + g_pSprites->Pitch() * (-1 + (int)h) + (f + 0x10) * 10;
    BYTE* world = g_pWorldView->Bits();
    BYTE* depth = g_pDepthView->Bits();
    if (0 < h) {
        di += y * VIEW_W;
        si += 0x3d46f;
        for (int rows = h; rows != 0; rows--) {
            for (int k = 0; k < 10; k++)
                if ((int)depth[si + k] <= z && spr[k] != 0)
                    world[di + k] = spr[k];
            spr -= g_pSprites->Pitch();
            di -= VIEW_W;
            si += VIEW_W;
        }
    }
}

// 0x407da0
// One of eight 20x20 explosion frames.
void DrawBlast(int x, int y, int z, unsigned frame)
{
    if (!(1 < x && x < 0x209 && 0x2d < y && y < 500))
        return;
    int t = y + (short)((2 - (short)(g_nViewTilt / 0x23)) * 3);
    int di = x - 0x51ea + t * VIEW_W;
    int si = x + t * -VIEW_W + 0x4264a;
    BYTE* spr = g_pSprites->Bits() +
                g_pSprites->Pitch() * (((3 < (int)frame) ? 0 : -0x14) + 0x118) + (frame & 3) * 0x14;
    BYTE* world = g_pWorldView->Bits();
    BYTE* depth = g_pDepthView->Bits();
    for (short row = 0; row < 0x14; row++) {
        if (di < 1 || si < 1)
            return;
        for (int k = 0; k < 0x14; k++)
            if ((int)depth[si + k] <= z && spr[k] != 0)
                world[di + k] = spr[k];
        si -= VIEW_W;
        di += VIEW_W;
        spr += g_pSprites->Pitch();
    }
}
