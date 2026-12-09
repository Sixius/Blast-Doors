// shot.cpp - shots in flight, blasts, craters, napalm and damage (original module
// 0x409430-0x40d09f). See shot.h.

#include <string.h>
#include <math.h>
#include "shot.h"
#include "battle.h"
#include "player.h"
#include "gamedata.h"
#include "entry.h"
#include "store.h"
#include "world.h"
#include "infopanel.h"
#include "panel.h"
#include "sound.h"
#include "surface.h"
#include "pen.h"
#include "present.h"
#include "clock.h"

Shot    g_Shots[NUM_SHOTS];             // 0x43a9b0
int     g_nShotsFlying;                 // 0x43b9c4  shots and blasts in g_Shots
int     g_nSparklers;                   // 0x43b9c8
int     g_nShotPause;                   // 0x43b9cc
static int s_nCrackle;                  // 0x43b9d0  frames to the next napalm crackle
static HGLOBAL s_hBigDome;              // 0x43b9d8  256x256 dome (BuildBigDome)
BYTE    g_byShieldDepth[400];           // 0x43b9e0
static HGLOBAL s_hRamps;                // 0x43bb70
static int s_nNapalmX;                  // 0x43bb78  where the napalm flows from
static int s_nNapalmY;                  // 0x43bb7c
static short* s_pRamp[128];             // 0x43bb80  ramp n: 2n values from 0x7f down and 0x80 up
BYTE    g_byBlastColor[64];             // 0x43bd80
static BYTE* s_pBigBombRow[256];        // 0x43bdc0  rows of "bigbomb"
static BYTE s_byDome[128][128];         // 0x43c1c0  quarter of a dome: height at [row][col]
static BYTE* s_pBigBombBits;            // 0x4401c0
static int  s_nClamp[1024];             // 0x4401c8  n for n < 256, else 255
static int  s_nWobbleA[512];            // 0x4411c8  shade-table row offsets, a sine wave
static int  s_nWobbleB[512];            // 0x4419c8
static BYTE* s_pSphere;                 // 0x4421ec  256x256: brightness of a lit sphere
static View* s_pBigBomb;                // 0x439a24  "bigbomb": fireball texture (grey ramp)
int     g_n489200;                      // 0x489200

// Blast colours by Weapon::color >> 4: the base colour, and whether it is a flame ramp.
static const BYTE s_byBlastBase[16] = {                         // 0x42d600
    0x00, 0x10, 0x20, 0x20, 0x40, 0x40, 0x60, 0x60, 0x80, 0x80, 0xa0, 0xa0, 0xc0, 0xd0, 0xe0, 0xf0,
};
static const int s_bBlastFlame[16] = {                          // 0x42d610
    0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0,
};
// Cluster bomb: the six bomblets' change of velocity.
static const short s_nClusterVX[8] = { 4, -4, 2, -2, 2, -2, 0, 0 };        // 0x42d5e0
static const short s_nClusterVY[8] = { 0, 0, 3, 3, -3, -3, 0, 0 };         // 0x42d5f0
// Napalm flows to the lowest of these neighbours (four in a row from a random start).
static const short s_nFlowX[8] = { 1, -1, 0, 0, 1, -1, 0, 0 };             // 0x42d650
static const short s_nFlowY[8] = { 0, 0, 1, -1, 0, 0, 1, -1 };             // 0x42d660

static int RandMod(int n)
{
    return (int)((__int64)(bd_rand() & 0xffff) % (__int64)n);
}

// 0x409430
// Player i fires the armed weapon. A poor computer (stat) throws the aim off at random.
// Returns 0 if it cannot fire.
int FireShot(int i)
{
    Player* p = &g_Players[i];
    unsigned short w = (unsigned short)p->weapon;
    if (w > 19)
        return 0;
    // With the human out, napalm and the jumpers are not used.
    if (g_bHumanOut && (w == 13 || w == 14 || ((short)w > 14 && (short)w < 19)))
        return 0;
    int wi = (short)w;
    BYTE n = p->ammo[wi];
    if (n != 0xff) {
        p->ammo[wi] = n - 1;
        p->ammoCost -= g_Weapons[wi].cost;
    }
    if (p->ammo[wi] == 0)
        p->weapon = (w != 0) ? 0 : W_SPARKLER;
    PlaySfx(&g_sndFire[wi]);

    short comp = (short)p->stat[STAT_COMPUTER];
    short bearing = (short)p->bearing;
    if (comp < 100)
        bearing = (short)((comp + bearing + 0x103 + RandMod(100 - comp) * 2) % 360);
    int power = p->power;
    if (comp < 80)
        power += RandMod(80 - comp) - (81 - comp) / 2;
    if (p->stat[STAT_STRUCTURE] < power)
        power = p->stat[STAT_STRUCTURE];
    else if (power < 0)
        power = 0;
    short elev = (short)p->elevation;
    if (comp < 60)
        elev += (short)RandMod(60 - comp) - (short)((61 - comp) / 2);
    if (elev < 91) {
        if (elev < 0)
            elev = 0;
    } else {
        elev = 90;
    }
    int db = bearing - p->bearing;
    int dp = power - p->power;
    int de = elev - p->elevation;
    if (i == g_nProfile && 100 < db * db + dp * dp + de * de) {
        g_n489200 = 0x30;
        PlaySfx(&g_sndUI[8]);
    }

    // WIN11: the original leaves sx..lastSy and blastTime as stack garbage; they are written
    // before they are read.
    Shot s;
    memset(&s, 0, sizeof s);
    s.vz = g_nSin1024[elev] * power * 5 >> 10;
    int h = g_nCos1024[elev] * power >> 10;
    s.vy = g_nSin1024[bearing] * h >> 10;
    s.vx = -(g_nCos1024[bearing] * h) >> 10;
    s.x = p->x * 20;
    s.cell = &g_Map[p->x][p->y];
    s.y = p->y * 20;
    s.owner = (BYTE)i;
    s.state = SS_FLYING;
    s.weapon = (BYTE)w;
    s.z = s.cell->height * 20;
    s.color = g_Weapons[wi].color;
    s.launch = Clock_Elapsed(g_pClock);
    s.x0 = s.x;
    s.vx0 = s.vx;
    s.ticks = 0;
    s.tick = 0;
    s.y0 = s.y;
    s.z0 = s.z;
    s.vy0 = s.vy;
    s.vz0 = s.vz;
    ProjectShot(&s);
    LaunchShot(&s);
    // The anti-missile lasers are recharged by firing.
    if (p->upgrades & 0x10)
        p->flags |= 2;
    if (p->upgrades & 0x20)
        p->flags |= 4;
    if (g_nPanelPage == 2)
        DrawInfoPanel(1);
    return 1;
}

// 0x4097a0
// A full-size blast: napalm burns out, other blasts shrink (or vanish when not animated).
void FadeBlast(Shot* s)
{
    if (s->weapon == W_NAPALM || s->weapon == W_MEGANAPALM) {
        if (CoolNapalm())
            goto done;
    } else if (g_bAnimate && 10 < s->radius) {
        ShrinkBlast(s);
        g_nWorldDirty |= 2;
        return;
    }
    RemoveShot(s);
done:
    g_nWorldDirty |= 2;
}

// 0x409800
void GrowBlast(Shot* s)
{
    unsigned t = (unsigned)Clock_Since(g_pClock, s->blastTime);
    const Weapon* w = &g_Weapons[s->weapon];
    s->radius = (short)((t * w->radius) / (unsigned)w->duration);
    if (s->radius < 1)
        s->radius = 1;
    if ((short)w->radius < s->radius)
        s->radius = w->radius;
}

// 0x409860
// Shrinks four times as fast as GrowBlast grows.
void ShrinkBlast(Shot* s)
{
    unsigned t = (unsigned)Clock_Since(g_pClock, s->blastTime);
    const Weapon* w = &g_Weapons[s->weapon];
    s->radius = (short)(w->radius - (short)((t * w->radius * 4) / (unsigned)w->duration));
    if (s->radius < 1)
        s->radius = 1;
    if ((short)w->radius < s->radius)
        s->radius = w->radius;
}

// 0x4098d0
// One frame of every shot and blast. When none is left (or the human is out) the turn passes
// to the next player.
void MoveShots(void)
{
    Pen pen(g_pWorldView->Bits(), VIEW_W, VIEW_H);
    int n = 0;
    if (g_nShotPause != 0)
        g_nShotPause--;
    Shot* s = g_Shots;
    for (int k = NUM_SHOTS; k != 0; k--, s++) {
        BYTE st = s->state;
        if (st != SS_FREE)
            n++;
        if (st == SS_FLYING) {
            if (g_nShotPause == 0) {
                s->lastSx = s->sx;
                s->lastSy = s->sy;
                if (!LaserDefence(s) && !CatchUpShot(s))
                    Explode(s);
            }
            continue;
        }
        if (st != SS_BLAST) {
            if (st == SS_FADE)
                FadeBlast(s);
            continue;
        }
        BYTE w = s->weapon;
        if (s->radius < (short)g_Weapons[w].radius) {
            if (w == W_NAPALM || w == W_MEGANAPALM) {
                s_nCrackle--;
                s->radius += 2;
                if (s_nCrackle < 0) {
                    PlaySfx(&g_sndStrike[w]);
                    s_nCrackle = (bd_rand() & 7) + 4;
                }
                FlowNapalm();
                g_nWorldDirty |= 2;
                continue;
            }
            if (g_bAnimate) {
                GrowBlast(s);
                continue;
            }
            s->radius = g_Weapons[w].radius;
            s->state = SS_FADE;
        } else {
            s->state = SS_FADE;
            s->blastTime = Clock_Elapsed(g_pClock);
        }
        switch (w) {
        case W_MUD:
            RaiseMud(s);
            break;
        case W_NAPALM:
        case W_MEGANAPALM:
            BurnTanks(s);
            g_nWorldDirty |= 5;
            continue;
        case W_SPARKLER:
            g_nWorldDirty |= 5;
            continue;
        default:
            ApplyCrater(s);
            break;
        }
        MakeShading();
        g_nWorldDirty |= 5;
    }
    g_nShotsFlying = n;
    if (n < 1 || g_bHumanOut) {
        Player* p = &g_Players[g_nTurnOrder[g_n489268]];
        p->flags &= ~1;
        if (!p->bHuman)
            p->message[0] = 0;
        g_n489268 = (g_n489268 + 1) % g_nPlayers;
        DrawToolPanel(0xf);
        DrawInfoPanel(1);
        g_nWorldDirty = 0xf;
    }
}

// 0x409bd0
// A shot lands.
void Explode(Shot* s)
{
    PlaySfx(&g_sndStrike[s->weapon]);
    s->blastTime = Clock_Elapsed(g_pClock);
    BYTE w = s->weapon;
    if (w > 14 && w < 19) {
        LandJumper(s);
        RemoveShot(s);
        g_nWorldDirty |= 6;
        return;
    }
    if (w == W_CROWD)
        CrowdPleaser(s);
    s->launch = bd_rand() % 0x500;
    if (!g_bHumanOut)
        g_nShotPause = (bd_rand() & 3) + 2;
    else
        g_nShotPause = 0;
    w = s->weapon;
    s->state = SS_BLAST;
    s->radius = 4;
    if (w == W_MUD) {
        DigMud(s);
    } else {
        if (w > 12 && w < 15) {
            StartNapalm(s->x / 20, s->y / 20);
            return;
        }
        DigCrater(s);
        // A 20" shell keeps the blast colours of the blast before it.
        if (s->weapon != W_SHELL20)
            SetBlastColors(s->weapon);
    }
}

// 0x409ce0
// A blast within a quarter of its radius of the human's tank shakes the screen.
void ShakeIfNear(Shot* s)
{
    Player* p = &g_Players[g_nProfile];
    int dx = p->x - s->x / 20;
    int dy = p->y - s->y / 20;
    int d = (int)sqrt((double)(dx * dx + dy * dy));
    if (d < s->radius / 4)
        g_nShake++;
}

// 0x409d70
// Projects a flying shot and draws it with the sprite for its direction on screen.
void DrawFlyingShot(Shot* s)
{
    int y = s->y / 5 - 0xfe;
    int x = s->x / 5 - 0xfe;
    Cell* c = s->cell;
    BYTE depth = c->depth;
    short sy = (short)(((x * g_nViewCosA + y * g_nViewSinA) >> 10) * g_nViewCosT >> 10) -
               (short)((s->z * g_nViewSinT) / 0x5000) + (short)g_nViewY;
    s->sy = sy;
    short sx = (short)((y * g_nViewCosA - x * g_nViewSinA) >> 10) + 0x103;
    s->sx = sx;
    s->sz = (short)(c->sy - c->drawHeight - 2);
    int dx = sx - s->lastSx;
    int dy = sy - s->lastSy;
    int frame;
    if (dx == 0) {
        frame = (dy < 1) ? 4 : 0;
    } else if (dx < 1) {
        int q = (dy * -2) / dx;
        if (q < -3)
            frame = 0;
        else if (q >= 0)
            frame = (q < 1) ? 6 : (q < 4) + 4;
        else
            frame = 7;
    } else {
        int q = (dy * 2) / dx;
        if (q < -3)
            frame = 0;
        else if (q >= 0)
            frame = (q < 1) ? 2 : (3 < q) + 3;
        else
            frame = 1;
    }
    DrawShot(s->sx, sy, (BYTE)(depth + 2), frame);
}

// 0x409ee0
// A rocket jumper in flight: the tank itself, with a spark under it.
void DrawJumper(Shot* s)
{
    int y = s->y / 5 - 0xfe;
    int x = s->x / 5 - 0xfe;
    int zz = s->z * g_nViewSinT;
    int t = (x * g_nViewCosA + y * g_nViewSinA) >> 10;
    int ty = t * g_nViewCosT;
    int tz = t * g_nViewSinT;
    short top = (short)g_nViewY;
    s->sx = (short)((y * g_nViewCosA - x * g_nViewSinA) >> 10) + 0x103;
    s->sy = (short)(ty >> 10) - (short)(zz / 0x5000) + top;
    s->sz = (short)(tz >> 11) + 0x82;
    Pen pen(g_pWorldView->Bits(), VIEW_W, VIEW_H);
    DrawSpark(s->sx, s->sy, (BYTE)s->sz);
    DrawTank(&pen, s->sx, s->sy, (BYTE)s->sz, s->owner);
}

// 0x40a060
void ProjectShot(Shot* s)
{
    int y = s->y / 5 - 0xfe;
    int x = s->x / 5 - 0xfe;
    int zz = s->z * g_nViewSinT;
    int ty = ((y * g_nViewSinA + x * g_nViewCosA) >> 10) * g_nViewCosT;
    short top = (short)g_nViewY;
    s->sx = (short)((y * g_nViewCosA - x * g_nViewSinA) >> 10) + 0x103;
    s->sy = (short)(ty >> 10) - (short)(zz / 0x5000) + top;
}

// 0x40a100
// Back to the launch values.
void RewindShot(Shot* s)
{
    s->vx = s->vx0;
    s->vy = s->vy0;
    s->z = s->z0;
    s->vz = s->vz0;
    s->y = s->y0;
    s->x = s->x0;
    s->tick = 0;
    s->cell = &g_Map[s->x0 / 20][s->y0 / 20];
    ProjectShot(s);
}

// 0x40a180
// One 75 ms step. Returns 0 when the shot hits something (and should explode). At the edge of
// the arena the terrain edge type decides: 0 void (lost), 1 rock (hit), 2 wrap, 3 boing.
int StepShot(Shot* s)
{
    int z = s->z;
    int nz = z + s->vz;
    int nx = (s->x + s->vx) / 20;
    int ny = (s->y + s->vy) / 20;
    s->tick++;
    s->vz -= g_nGravity;
    int out;
    if (nx < 0 || 0x7f < nx || ny < 0 || 0x7f < ny)
        out = 1;
    else
        out = g_Map[nx][ny].outside;

    if (out == 0) {
        s->x += s->vx;
        s->y += s->vy;
        s->z = nz;
        s->cell = &g_Map[nx][ny];
        // A sparkler goes off at the top of its climb.
        if (s->vz < 0 && s->weapon == W_SPARKLER)
            return 0;
        int h = s->cell->height * 20;
        if (nz < h) {
            if (h < z) {
                s->z = h;
                return 0;
            }
            if (nz < 0) {
                s->z = 0;
                return 0;
            }
            return 0;
        }
        return 1;
    }

    BYTE w = s->weapon;
    if (w < 15 || w == W_SPARKLER) {
        switch (g_nEdgeType) {
        case 0:
            RemoveShot(s);
            return 1;
        case 1:
            return 0;
        case 2:
            s->x = 0x9ff - s->x;
            s->y = 0x9ff - s->y;
            break;
        case 3:
            BounceShot(s);
            return 1;
        }
        return 1;
    }
    switch (g_nEdgeType) {
    case 0:
        // A rocket jumper into the void takes its tank with it.
        if (w == W_ROCKETJUMP) {
            if (s->owner == g_nProfile && !g_bHumanOut)
                ShowGameOver();
            KillPlayer(s->owner);
            RemoveShot(s);
            return 1;
        }
        RemoveShot(s);
        return 1;
    case 1:
        // Into the rock wall: stops dead, and the tank loses half of everything (once).
        s->vx = 0;
        s->vy = 0;
        if (w == W_ROCKETJUMP && s->ticks < s->tick) {
            for (int k = 0; k < 4; k++)
                g_Players[s->owner].stat[k] /= 2;
            return 1;
        }
        break;
    case 2:
        s->x = 0x9ff - s->x;
        s->y = 0x9ff - s->y;
        return 1;
    case 3:
        BounceShot(s);
        return 1;
    }
    return 1;
}

// 0x40a3f0
// Replays the shot from its launch up to now. Returns StepShot's last result: 0 if it hit.
// With the human out the whole flight is replayed at once.
int CatchUpShot(Shot* s)
{
    unsigned t;
    if (!g_bHumanOut)
        t = (unsigned)Clock_Since(g_pClock, s->launch);
    else
        t = 100000;
    RewindShot(s);
    int k = 0;
    t /= 75;
    int r = 1;
    if (t != 0) {
        do {
            if (r != 1)
                break;
            r = StepShot(s);
            k++;
        } while (k < (int)t);
    }
    s->ticks = t;
    ProjectShot(s);
    return r;
}

// 0x40a470
// Boing edge: reflects the velocity off the circle round the middle of the map.
void BounceShot(Shot* s)
{
    float vx = (float)s->vx;
    float vy = (float)s->vy;
    float dx = (float)(s->x - 0x4f6);
    float dy = (float)(s->y - 0x4f6);
    if (dx == 0.0f) {
        s->vy = (int)-vy;
        return;
    }
    if (dy == 0.0f) {
        s->vx = (int)-vx;
        return;
    }
    float sum = dy / dx + dx / dy;
    s->vx = (int)(vx - (dx * vx / dy + vy) * 2 / sum);
    s->vy = (int)(vy - (dy * vy / dx + vx) * 2 / sum);
}

// 0x40a550
// Puts a fired shot in flight, with the extra shots some weapons make.
void LaunchShot(Shot* s)
{
    Shot a = *s;
    Shot b;
    switch (s->weapon) {
    case W_CLUSTER:
        AddShot(s);
        for (int k = 0; k < 6; k++) {
            b = a;
            b.vx = s_nClusterVX[k] + a.vx;
            b.vy += s_nClusterVY[k];
            b.vx0 = b.vx;
            b.vy0 = b.vy;
            AddShot(&b);
        }
        return;
    default:
        AddShot(s);
        break;
    case W_ZIGZAG: {
        // Five shots at 0.8 to 1.2 times the speed (not the one fired).
        int f = 8;
        int vx = a.vx * 8;
        for (int k = 5; k != 0; k--) {
            b = a;
            b.vy = (b.vy * f) / 10;
            b.vx = vx / 10;
            b.vx0 = vx / 10;
            b.vy0 = b.vy;
            AddShot(&b);
            vx += a.vx;
            f++;
        }
        return;
    }
    case W_PENETRATOR:
        AddShot(s);
        for (short k = 1; k < 4; k++) {
            BYTE c = a.color;
            b = a;
            b.color = (BYTE)(k * 2 + c);
            AddShot(&b);
        }
        return;
    case 0xf:
    case 0x10:
    case 0x11:
    case 0x12: {
        // Jumpers: the tank leaves its cell; HoloJumpers add decoys.
        int n = s->weapon - 0xe;
        s->cell->occupant = NO_PLAYER;
        g_nWorldDirty |= 6;
        Cell* c = s->cell;
        s->weapon = W_ROCKETJUMP;
        s->sx = c->sx;
        s->sy = c->sy - c->drawHeight;
        a = *s;
        AddShot(s);
        for (short k = 1; k < n; k++) {
            b = a;
            unsigned r = bd_rand();
            b.vx = b.vx - 0x1f + (r & 0x1f) * 2;
            r = bd_rand();
            b.vx0 = b.vx;
            b.weapon = W_HOLOJUMP;
            b.vy = b.vy - 0x1f + (r & 0x1f) * 2;
            b.vy0 = b.vy;
            AddShot(&b);
        }
        return;
    }
    }
}

// 0x40a7d0
// Crowd Pleaser: eight sparks of random colours burst upwards from the blast. They fly as 20"
// shells, which keep the blast colours (Explode).
void CrowdPleaser(Shot* s)
{
    for (int k = 8; k != 0; k--) {
        Shot b = *s;
        unsigned r = bd_rand();
        b.weapon = W_SHELL20;
        b.y0 = b.y;
        b.z0 = b.z;
        b.color = (BYTE)((r & 0xffff) % 0xe * 0x10 + 0x18);
        b.x0 = b.x;
        b.vx = (bd_rand() & 0x1f) * 2 - 0x1f;
        b.vy = (bd_rand() & 0x1f) * 2 - 0x1f;
        b.vx0 = b.vx;
        b.vy0 = b.vy;
        b.state = SS_FLYING;
        b.vz = ((bd_rand() & 0xf) + 0x10) * 5;
        b.ticks = 0;
        b.vz0 = b.vz;
        b.launch = Clock_Elapsed(g_pClock);
        RewindShot(&b);
        AddShot(&b);
    }
}

// 0x40a8c0
// Copies a shot into a free slot (if there is one). With the human out it lands at once.
void AddShot(Shot* s)
{
    int out = g_bHumanOut;
    short i = 0;
    do {
        if (g_Shots[i].state == SS_FREE)
            break;
        i++;
    } while (i < NUM_SHOTS);
    if (i == NUM_SHOTS)
        return;
    Shot* d = &g_Shots[i];
    *d = *s;
    g_nShotsFlying++;
    if (out) {
        CatchUpShot(d);
        if (g_Shots[i].state != SS_FREE)
            Explode(d);
    }
}

// 0x40a940
void RemoveShot(Shot* s)
{
    if (s->state == SS_FREE)
        return;
    if (s->weapon == W_SPARKLER) {
        g_nSparklers++;
        s->state = SS_FREE;
        g_nShotsFlying--;
        return;
    }
    g_nSparklers = 0;
    s->state = SS_FREE;
    g_nShotsFlying--;
}

// 0x40a980
// Called once at startup (InitSubsystems).
void InitShots(void)
{
    g_pGrayPalette->LoadViewLocked(&s_pBigBomb, (void**)&s_pBigBombBits, "BIGBOMB", NULL);
    g_nViewCosA = g_nCos1024[g_nViewAngle];
    g_nViewSinA = g_nSin1024[g_nViewAngle];
    g_nViewCosT = g_nCos1024[g_nViewTilt];
    g_nViewSinT = g_nSin1024[g_nViewTilt];
    for (short i = 0; i < 16; i++) {
        g_byBlastColor[0x20 + i] = (BYTE)(i + 40);
        g_byBlastColor[0x30 + i] = (BYTE)(56 - i);
    }
    BYTE* row = s_pBigBombBits;
    for (int i = 0; i < 256; i++) {
        s_pBigBombRow[i] = row;
        row += 0x100;
    }
    for (int i = 0; i < NUM_SHOTS; i++)
        g_Shots[i].state = SS_FREE;
    g_nShotsFlying = 0;
    BuildSphere();
    BuildDome();
    BuildShieldDepth();
    BuildBigDome();
    BuildRamps();
}

// 0x40aa50
// QUIRK: the sphere table (s_pSphere) is never freed.
void FreeShots(void)
{
    View* v = s_pBigBomb;
    if (v != NULL)
        delete v;
    if (s_hBigDome != NULL)
        GlobalFree(s_hBigDome);
    if (s_hRamps != NULL)
        GlobalFree(s_hRamps);
}

// 0x40aa90
// A quarter dome, 0x40 high in the corner: s_byDome[row][col], 0xff outside it.
void BuildDome(void)
{
    memset(s_byDome, 0xff, sizeof s_byDome);
    int col = 0;
    int sq = 0;                         // col squared
    do {
        int lim = 0x3fff - sq;
        int r = 0x40;
        int acc = 0x1000;
        int k = 0;
        int j = 0;                      // k squared
        if (lim > 0) {
            BYTE* p = &s_byDome[0][col];
            do {
                int t = ((lim - j) * 2) / 12;
                while (acc > t) {
                    acc -= r;
                    r--;
                    acc -= r;
                }
                j += k;
                k++;
                *p = (BYTE)r;
                j += k;
                p += 0x80;
            } while (j < lim);
        }
        sq += col;
        col++;
        sq += col;
    } while (sq < 0x3fff);
}

// 0x40ab50
// The dome mirrored into a whole one, 256x256.
void BuildBigDome(void)
{
    s_hBigDome = GlobalAlloc(0, 0x10000);
    BYTE* big = (BYTE*)s_hBigDome;
    const BYTE* src = &s_byDome[0][0];
    for (int r = 0; src < &s_byDome[0][0] + sizeof s_byDome; r++) {
        for (int c = 0; c < 0x8000; c += 0x100) {
            BYTE v = *src++;
            big[0x7f7f - r - c] = v;
            big[0x7f80 + r - c] = v;
            big[0x807f - r + c] = v;
            big[0x8080 + r + c] = v;
        }
    }
}

// 0x40abe0
void BuildRamps(void)
{
    s_hRamps = GlobalAlloc(0, 0x10200);
    for (int n = 0; n < 128; n++) {
        s_pRamp[n] = (short*)((BYTE*)s_hRamps + n * (n + 1) * 2);
        // (The original tests both n >= 4 and n > 0.)
        if (n >= 4) {
            int acc = 0;
            for (int k = 0; k < n; k++) {
                short q = (short)(acc / (n - 1));
                acc += 0x7f;
                s_pRamp[n][n - 1 - k] = 0x7f - q;
                s_pRamp[n][n + k] = q + 0x80;
            }
        }
    }
}

// 0x40aca0
// The 20x20 bulge of a shield bubble, from the dome.
void BuildShieldDepth(void)
{
    short s[10];
    for (int i = 0; i < 10; i++)
        s[i] = (short)((i * 0x7f) / 9);
    for (int a = 0; a < 10; a++) {
        for (int b = 0; b < 10; b++) {
            BYTE v = s_byDome[s[b]][s[a]];
            if (v != 0xff)
                v = (BYTE)((short)v * 30 / 128);
            g_byShieldDepth[(9 - b) * 20 + 9 - a] = v;
            g_byShieldDepth[(9 - b) * 20 + 10 + a] = v;
            g_byShieldDepth[(10 + b) * 20 + 9 - a] = v;
            g_byShieldDepth[(10 + b) * 20 + 10 + a] = v;
        }
    }
}

// 0x40adb0
// Sets the blast colour ramps for a weapon.
// QUIRK: for kind 4 only the first byte of g_byBlastColor is set before the sparkle ramp.
void SetBlastColors(BYTE w)
{
    if (g_Weapons[w].kind == 4) {
        g_byBlastColor[0] = 0x3f;
        for (short i = 0; i < 0x20; i++)
            g_byBlastColor[0x20 + i] = (BYTE)(i * 7 + 0x12);
        return;
    }
    if (w >= 15)
        return;
    int k = g_Weapons[w].color >> 4;
    BYTE base = s_byBlastBase[k];
    if (s_bBlastFlame[k]) {
        for (short i = 0; i < 16; i++) {
            g_byBlastColor[0x10 + i] = base + 0x10;
            g_byBlastColor[i] = base + 0x10;
            g_byBlastColor[0x20 + i] = (BYTE)(i + base + 8);
            g_byBlastColor[0x30 + i] = (BYTE)(base - i + 0x18);
        }
        return;
    }
    for (int i = 0; i < 16; i++) {
        g_byBlastColor[0x10 + i] = base + 8;
        g_byBlastColor[i] = base + 8;
        g_byBlastColor[0x20 + i] = (BYTE)(base + i / 2 + 4);
        g_byBlastColor[0x30 + i] = (BYTE)(base - i / 2 + 0xc);
    }
}

// 0x40aec0
// QUIRK: not quite a rotation: the last two entries both get the old first one.
void CycleSparkle(void)
{
    g_byBlastColor[0x3f] = g_byBlastColor[0x20];
    for (int i = 0; i < 0x1f; i++)
        g_byBlastColor[0x20 + i] = g_byBlastColor[0x21 + i];
}

// 0x40aef0
// A puff of smoke, r pixels across each way from (x, y), blended in a random shade where the
// depth buffer is below depth. The shape is the 60x60 sprite at (200, 0x50) in "sprites".
void DrawPuff(int x, int y, int r, BYTE depth)
{
    int d = r * 2;
    int left = x - d / 2;
    int u0 = 0;
    int v0 = 0;
    int top = y - d / 2;
    int w = d;
    if (left < 0) {
        w = left + d;
        u0 = -left;
        left = 0;
    }
    int h = d;
    if (top < 0) {
        h = top + d;
        v0 = -top;
        top = 0;
    }
    if (VIEW_W < left + w)
        w = VIEW_W - left;
    if (VIEW_H < top + h)
        h = VIEW_H - top;
    if (w <= 0 || h <= 0)
        return;

    int step = (int)(0x3c00 / (__int64)d);
    int v = step * v0;
    BYTE* sprite = g_pSprites->Bits() + g_pSprites->Pitch() * 0x50 + 200;
    int spitch = g_pSprites->Pitch();
    BYTE color = (BYTE)((bd_rand() * 16 + 8) % 256);
    // (The first row is found with the surface pitch, the rest with VIEW_W.)
    BYTE* dst = g_pWorldView->Bits() + g_pWorldView->Pitch() * top + left;
    BYTE* zb = g_pDepthView->Bits() + (0x1df - top) * VIEW_W + left;
    for (int row = h; row != 0; row--) {
        BYTE* p = dst;
        int u = step * u0;
        for (int col = 0; col < w; col++) {
            if (sprite[(u >> 8) + (v >> 8) * spitch] != 0 && zb[p - dst] < depth)
                *p = g_lpBlendTable[*p * 0x100 + color];
            u += step;
            p++;
        }
        v += step;
        dst += VIEW_W;
        zb -= VIEW_W;
    }
}

// 0x40b190
// Napalm runs downhill: 100 cells of flow a frame, each adding to the burn where it passes.
void FlowNapalm(void)
{
    int x = s_nNapalmX;
    int y = s_nNapalmY;
    int nx = x, ny = y;
    for (int k = 100; k != 0; k--) {
        Cell* c = &g_Map[x][y];
        nx = x;
        ny = y;
        if (c->burn < 60) {
            BYTE b = c->burn + 1;
            c->type = 3;
            c->burn = b;
            c->burnHeight = (BYTE)((g_nViewSinT * b) >> 9) + 4;
        }
        short low = (short)(c->height + c->burn * 2);
        unsigned short r = (unsigned short)bd_rand() & 3;
        for (short i = r; i < (short)(r + 4); i++) {
            short tx = s_nFlowX[i] + (short)x;
            short ty = s_nFlowY[i] + (short)y;
            Cell* t = &g_Map[tx][ty];
            if (t->outside == 0) {
                short th = (short)(t->height + t->burn * 2);
                if (th < low) {
                    nx = tx;
                    ny = ty;
                    low = th;
                }
            }
        }
        x = nx;
        y = ny;
    }
    s_nNapalmX = nx;
    s_nNapalmY = ny;
}

// 0x40b2c0
void StartNapalm(int x, int y)
{
    s_nNapalmX = x;
    s_nNapalmY = y;
}

// 0x40b2e0
// Napalm burns down one step everywhere. Returns 1 while any is left.
int CoolNapalm(void)
{
    int left = 0;
    for (int x = 0; x < MAP_SIZE; x++) {
        for (int y = 0; y < MAP_SIZE; y++) {
            if (g_Map[x][y].burn != 0) {
                left = 1;
                g_Map[x][y].burn--;
            }
        }
    }
    return left;
}

// 0x40b310
void BuildWobble(void)
{
    for (int i = 0; i < 0x200; i++) {
        int v = (int)((sin((double)(i & 0xff) * 0.024543671875) - -1.0) * 63.5);
        s_nWobbleA[i] = (v / 5 + 4) << 8;
        s_nWobbleB[i] = (v / 7 + 7) << 8;
    }
}

// 0x40b390
// The sphere: s_pSphere[x + y * 256] is 256 cos(asin(r / 127.5)) at distance r from the
// middle, 0 outside. Also the wobble and clamp tables.
void BuildSphere(void)
{
    s_pSphere = (BYTE*)GlobalAlloc(GMEM_ZEROINIT, 0x10000);
    for (int a = 0; a < 0x100; a++) {
        double da = (double)a - 127.5;
        double aa = da * da;
        for (int b = 0; b < 0x100; b++) {
            double db = (double)b - 127.5;
            int r = (int)sqrt(db * db + aa);
            if ((double)r < 127.5) {
                int v = (int)(cos(asin((double)r * (1.0 / 127.5))) * 256.0);
                if (0xff < v)
                    v = 0xff;
                s_pSphere[a + b * 0x100] = (BYTE)v;
            } else {
                s_pSphere[a + b * 0x100] = 0;
            }
        }
    }
    BuildWobble();
    for (int i = 0; i < 1024; i++)
        s_nClamp[i] = (i < 256) ? i : 0xff;
}

// The four ball drawers below share their framing: a 2r x 2r square round (sx, sy), clipped
// to the view, the sphere scaled to it as depth above the cell's own (depth-tested), and the
// colour from the "bigbomb" texture.

// 0x40b4a0
// A fireball: bigbomb through wobble table A, as shades of the shot's colour.
void DrawFireball(Shot* s)
{
    unsigned t = (unsigned)Clock_Since(g_pClock, s->launch);
    ShakeIfNear(s);
    int r = s->radius;
    int d = r * 2;
    int left = s->sx - r;
    int top = s->sy - r;
    int v0 = 0;
    BYTE base = s->cell->depth;
    unsigned u0 = 0;
    int w = d;
    if (left < 0) {
        u0 = -left;
        w = d + left;
        left = 0;
    }
    int h = d;
    if (top < 0) {
        v0 = -top;
        h = d + top;
        top = 0;
    }
    if (VIEW_W < w + left)
        w = VIEW_W - left;
    if (VIEW_H < h + top)
        h = VIEW_H - top;
    if (w < 0 || h < 0)
        return;
    int step = (int)(0x10000 / (__int64)d);
    int ustart = step * u0;
    unsigned v = step * v0;
    BYTE* zb = g_pDepthView->Bits() + (0x1df - top) * VIEW_W + left;
    BYTE* dst = g_pWorldView->Bits() + top * VIEW_W + left;
    BYTE* shade = g_lpShadeTable + s->color;
    BYTE* bomb = s_pBigBomb->Bits();
    for (int row = h; row > 0; row--) {
        BYTE* sph = s_pSphere + (v & 0xffffff00);
        int u = ustart;
        for (int col = w; col > 0; col--) {
            int a = (int)(sph[u >> 8] * ((r * 0x100) / 2)) >> 16;
            if (a != 0 && (a = s_nClamp[a + base], (int)*zb <= a)) {
                *dst = shade[s_nWobbleA[(t / 5 & 0xff) + bomb[(u >> 8) + (v & 0xffffff00)]]];
                *zb = (BYTE)a;
            }
            u += step;
            dst++;
            zb++;
        }
        dst += VIEW_W - w;
        zb += -VIEW_W - w;
        v += step;
    }
}

// 0x40b7b0
// As DrawFireball, blended with what is behind.
void DrawGlowball(Shot* s)
{
    unsigned t = (unsigned)Clock_Since(g_pClock, s->launch);
    ShakeIfNear(s);
    int r = s->radius;
    int d = r * 2;
    int left = s->sx - r;
    int top = s->sy - r;
    int v0 = 0;
    BYTE base = s->cell->depth;
    unsigned u0 = 0;
    int w = d;
    if (left < 0) {
        u0 = -left;
        w = d + left;
        left = 0;
    }
    int h = d;
    if (top < 0) {
        v0 = -top;
        h = d + top;
        top = 0;
    }
    if (VIEW_W < w + left)
        w = VIEW_W - left;
    if (VIEW_H < h + top)
        h = VIEW_H - top;
    if (w < 0 || h < 0)
        return;
    int step = (int)(0x10000 / (__int64)d);
    int ustart = step * u0;
    unsigned v = step * v0;
    BYTE* zb = g_pDepthView->Bits() + (0x1df - top) * VIEW_W + left;
    BYTE* dst = g_pWorldView->Bits() + top * VIEW_W + left;
    BYTE* shade = g_lpShadeTable + s->color;
    BYTE* bomb = s_pBigBomb->Bits();
    for (int row = h; row > 0; row--) {
        BYTE* sph = s_pSphere + (v & 0xffffff00);
        int u = ustart;
        for (int col = w; col > 0; col--) {
            int a = (int)(sph[u >> 8] * ((r * 0x100) / 2)) >> 16;
            if (a != 0 && (a = s_nClamp[a + base], (int)*zb <= a)) {
                BYTE c = shade[s_nWobbleA[(t / 5 & 0xff) + bomb[(u >> 8) + (v & 0xffffff00)]]];
                *dst = g_lpBlendTable[*dst * 0x100 + c];
                *zb = (BYTE)a;
            }
            u += step;
            dst++;
            zb++;
        }
        dst += VIEW_W - w;
        zb += -VIEW_W - w;
        v += step;
    }
}

// 0x40bb00
// A ball of mud: the sphere's own brightness, in steps of 8, as shades of the shot's colour.
// (It reads the clock and locks bigbomb without using either.)
void DrawMudball(Shot* s)
{
    Clock_Since(g_pClock, s->launch);
    ShakeIfNear(s);
    int r = s->radius;
    int d = r * 2;
    int left = s->sx - r;
    int top = s->sy - r;
    BYTE base = s->cell->depth;
    int u0 = 0;
    int v0 = 0;
    int w = d;
    if (left < 0) {
        u0 = -left;
        w = d + left;
        left = 0;
    }
    int h = d;
    if (top < 0) {
        v0 = -top;
        h = d + top;
        top = 0;
    }
    if (VIEW_W < w + left)
        w = VIEW_W - left;
    if (VIEW_H < h + top)
        h = VIEW_H - top;
    if (w < 0 || h < 0)
        return;
    int step = (int)(0x10000 / (__int64)d);
    BYTE* zb = g_pDepthView->Bits() + (0x1df - top) * VIEW_W + left;
    s_pBigBomb->Bits();
    BYTE* dst = g_pWorldView->Bits() + top * VIEW_W + left;
    BYTE* shade = g_lpShadeTable + s->color;
    s_pBigBomb->Bits();
    if (h > 0) {
        unsigned v = step * v0;
        for (int row = h; row != 0; row--) {
            BYTE* sph = s_pSphere + (v & 0xffffff00);
            int u = step * u0;
            for (int col = w; col > 0; col--) {
                BYTE b = sph[u >> 8];
                int a = (int)(b * ((r * 0x100) / 2)) >> 16;
                if (a != 0 && (a = s_nClamp[a + base], (int)*zb <= a)) {
                    *dst = shade[(b & 0xf8) * 0x20];
                    *zb = (BYTE)a;
                }
                u += step;
                dst++;
                zb++;
            }
            dst += VIEW_W - w;
            zb += -VIEW_W - w;
            v += step;
        }
    }
}

// 0x40bda0
// As DrawFireball, through wobble table B.
void DrawFireball2(Shot* s)
{
    unsigned t = (unsigned)Clock_Since(g_pClock, s->launch);
    ShakeIfNear(s);
    int r = s->radius;
    int d = r * 2;
    int left = s->sx - r;
    int top = s->sy - r;
    int v0 = 0;
    BYTE base = s->cell->depth;
    unsigned u0 = 0;
    int w = d;
    if (left < 0) {
        u0 = -left;
        w = d + left;
        left = 0;
    }
    int h = d;
    if (top < 0) {
        v0 = -top;
        h = d + top;
        top = 0;
    }
    if (VIEW_W < w + left)
        w = VIEW_W - left;
    if (VIEW_H < h + top)
        h = VIEW_H - top;
    if (w < 0 || h < 0)
        return;
    int step = (int)(0x10000 / (__int64)d);
    int ustart = step * u0;
    unsigned v = step * v0;
    BYTE* zb = g_pDepthView->Bits() + (0x1df - top) * VIEW_W + left;
    BYTE* dst = g_pWorldView->Bits() + top * VIEW_W + left;
    BYTE* shade = g_lpShadeTable + s->color;
    BYTE* bomb = s_pBigBomb->Bits();
    for (int row = h; row > 0; row--) {
        BYTE* sph = s_pSphere + (v & 0xffffff00);
        int u = ustart;
        for (int col = w; col > 0; col--) {
            int a = (int)(sph[u >> 8] * ((r * 0x100) / 2)) >> 16;
            if (a != 0 && (a = s_nClamp[a + base], (int)*zb <= a)) {
                *dst = shade[s_nWobbleB[(t / 5 & 0xff) + bomb[(u >> 8) + (v & 0xffffff00)]]];
                *zb = (BYTE)a;
            }
            u += step;
            dst++;
            zb++;
        }
        dst += VIEW_W - w;
        zb += -VIEW_W - w;
        v += step;
    }
}

// 0x40c0c0
// The anti-missile lasers of the other living tanks shoot at a shot that comes near: the big
// laser (flag 4) within sqrt(250) cells, then the small one (flag 2) within 10. Each fires
// once until its owner fires again. A hit needs the computer stat to beat 39 twice; it removes
// the shot, or damages a rocket jumper's tank. Returns 1 if the shot was removed.
int LaserDefence(Shot* s)
{
    Pen pen(g_pWorldView->Bits(), VIEW_W, VIEW_H);
    int x = s->x;
    int y = s->y;
    int z = s->z;
    int i;
    for (i = 0; i < g_nPlayers; i++) {
        Player* p = &g_Players[i];
        if (i == s->owner || p->state != PS_ALIVE || !(p->flags & 4))
            continue;
        int dx = p->x - x / 20;
        int dy = p->y - y / 20;
        Cell* c = &g_Map[p->x][p->y];
        int dz = c->height - z / 20;
        if (dx * dx + dy * dy + dz * dz >= 0xfb)
            continue;
        pen.color = 0xb2;
        pen.MoveTo(c->sx, c->sy - c->drawHeight);
        pen.LineTo3(s->sx, s->sy);
        PresentWorld();
        PlaySfx(&g_sndUI[2]);
        PresentScreen();
        int comp = p->stat[STAT_COMPUTER];
        p->flags &= ~4;
        if (comp != 0 && 0x27 < RandMod(comp) && 0x27 < RandMod(comp)) {
            if (s->weapon != W_ROCKETJUMP) {
                RemoveShot(s);
                return 1;
            }
            Damage(s->owner, (BYTE)i, 0x96, 0);
            return 0;
        }
    }
    for (i = 0; i < g_nPlayers; i++) {
        Player* p = &g_Players[i];
        if (i == s->owner || p->state != PS_ALIVE || !(p->flags & 2))
            continue;
        int dx = p->x - x / 20;
        int dy = p->y - y / 20;
        Cell* c = &g_Map[p->x][p->y];
        int dz = c->height - z / 20;
        if (dx * dx + dy * dy + dz * dz >= 0x65)
            continue;
        pen.color = 0x16;
        pen.MoveTo(c->sx, c->sy - c->drawHeight);
        pen.LineTo2(s->sx, s->sy);
        PresentWorld();
        PlaySfx(&g_sndUI[1]);
        PresentScreen();
        int comp = p->stat[STAT_COMPUTER];
        p->flags &= ~2;
        if (comp != 0 && 0x27 < RandMod(comp) && 0x27 < RandMod(comp)) {
            if (s->weapon != W_ROCKETJUMP) {
                RemoveShot(s);
                return 1;
            }
            Damage(s->owner, (BYTE)i, 0x3c, 0);
            return 0;
        }
    }
    return 0;
}

// Cell bounds of a blast: the radius is in pixels (1/4 cell) round the shot's x/5, y/5.
#define BLAST_BOUNDS(s, R)                                  \
    int x0 = ((s)->x / 5 - (R) + 2) / 4;                    \
    int x1 = ((s)->x / 5 + 2 + (R)) / 4;                    \
    int y0 = ((s)->y / 5 - (R) + 2) / 4;                    \
    int y1 = ((s)->y / 5 + 2 + (R)) / 4;                    \
    int cx0 = x0 < 0 ? 0 : x0;                              \
    int cy0 = y0 < 0 ? 0 : y0;                              \
    int cx1 = 0x7f < x1 ? 0x7f : x1;                        \
    int cy1 = 0x7f < y1 ? 0x7f : y1

// 0x40c440
// The blast lands: cells under the sphere take their crater depth (newHeight) and become
// scorched, water or land; tanks under it are damaged.
void ApplyCrater(Shot* s)
{
    const Weapon* wp = &g_Weapons[s->weapon];
    unsigned R = wp->radius;
    int z = s->z;
    BLAST_BOUNDS(s, (int)R);
    if (!(x0 < x1 && y0 < y1 && cx0 <= cx1 && cy0 <= cy1))
        return;
    int sx = (int)(0xff00 / (__int64)(x1 - x0));
    int sy = (int)(0xff00 / (__int64)(y1 - y0));
    unsigned v = (cy0 - y0) * sy;
    for (int y = cy0; y <= cy1; y++) {
        if (cx0 <= cx1) {
            Cell* c = &g_Map[cx0][y];
            int x = cx0;
            int u = (cx0 - x0) * sx;
            do {
                BYTE b = s_pSphere[(u >> 8) + (v & 0xff00)];
                if (b != 0) {
                    int dh = (int)(b * R) >> 8;
                    int zz = z / 20 - dh;
                    if (zz <= (int)c->height) {
                        if (dh < bd_rand() % (int)R)
                            c->type = 2;
                        else if (c->height == 0)
                            c->type = 1;
                        else
                            c->type = 0;
                        BYTE o = c->occupant;
                        if (o != NO_PLAYER && zz <= (int)c->height) {
                            if (g_Players[o].x == x && g_Players[o].y == y) {
                                Damage(o, s->owner, wp->blast, wp->burn);
                            } else {
                                c->occupant = NO_PLAYER;
                                g_nWorldDirty |= 4;
                            }
                        }
                        c->height = c->newHeight;
                        c->drawHeight = (BYTE)((int)(g_nViewSinT * c->newHeight) >> 10);
                    }
                }
                x++;
                c += MAP_SIZE;
                u += sx;
            } while (x <= cx1);
        }
        v += sy;
    }
}

// 0x40c730
// Digs the crater of a shot that has landed into newHeight (applied by ApplyCrater).
void DigCrater(Shot* s)
{
    unsigned R = g_Weapons[s->weapon].radius;
    int z = s->z;
    BLAST_BOUNDS(s, (int)R);
    if (!(x0 < x1 && y0 < y1 && cx0 <= cx1 && cy0 <= cy1))
        return;
    int sx = (int)(0xff00 / (__int64)(x1 - x0));
    int sy = (int)(0xff00 / (__int64)(y1 - y0));
    unsigned v = (cy0 - y0) * sy;
    for (int y = cy0; y <= cy1; y++) {
        if (cx0 <= cx1) {
            int n = cx1 - cx0 + 1;
            BYTE* nh = &g_Map[cx0][y].newHeight;
            int u = (cx0 - x0) * sx;
            do {
                BYTE b = s_pSphere[(u >> 8) + (v & 0xff00)];
                if (b != 0) {
                    int h = *nh;
                    int dh = (int)(b * R) >> 8;
                    int top = dh + z / 20;
                    if (top < h) {
                        if (dh * 2 <= top)
                            top = dh * 2;
                        h -= top;
                    } else {
                        int lo = z / 20 - dh;
                        if (lo < h)
                            h = lo;
                    }
                    if (h < 0)
                        h = 0;
                    else if (0x7f < h)
                        h = 0x7f;
                    *nh = (BYTE)h;
                }
                nh += MAP_SIZE * sizeof(Cell);
                u += sx;
            } while (--n != 0);
        }
        v += sy;
    }
}

// 0x40c970
// A mud bomb lands: raises a mound of mud on the terrain itself.
void RaiseMud(Shot* s)
{
    int sx = s->x;
    int sy = s->y;
    int z = s->z / 20;
    BYTE R = g_Weapons[s->weapon].radius;
    for (int a = 0; a < 0x200; a += 4) {
        int dx = a + (sx / 20) * -4;
        int k = 0;
        for (int b = 0; b < 0x200; b += 4, k++) {
            int dy = b + (sy / 20) * -4;
            int q = R * R - dx * dx - dy * dy + 2;
            if (q < 0)
                continue;
            int m = 1;
            if (4 < q) {
                do {
                    m++;
                } while (m * m * 4 < q);
            }
            Cell* c = &g_Map[a / 4][k];
            int h = c->height;
            if (z + m < h)
                m = 0;
            else if (h < z - m)
                m *= 2;
            else
                m = z - h + m;
            if (0x7f < h + m)
                m = 0x7f - h;
            BYTE nh = (BYTE)(c->height + m);
            c->height = nh;
            c->type = (nh == 0);
        }
    }
}

// 0x40caf0
// As RaiseMud, into newHeight (when the mud bomb explodes; RaiseMud follows when it settles).
void DigMud(Shot* s)
{
    int sx = s->x;
    int sy = s->y;
    int z = s->z / 20;
    BYTE R = g_Weapons[s->weapon].radius;
    for (int a = 0; a < 0x200; a += 4) {
        int dx = a + (sx / 20) * -4;
        int k = 0;
        for (int b = 0; b < 0x200; b += 4, k++) {
            int dy = b + (sy / 20) * -4;
            int q = R * R - dx * dx - dy * dy + 2;
            if (q < 0)
                continue;
            int m = 1;
            if (4 < q) {
                do {
                    m++;
                } while (m * m * 4 < q);
            }
            Cell* c = &g_Map[a / 4][k];
            int h = c->newHeight;
            if (z + m < h)
                m = 0;
            else if (h < z - m)
                m *= 2;
            else
                m = z - h + m;
            if (0x7f < h + m)
                m = 0x7f - h;
            c->newHeight = (BYTE)(m + c->newHeight);
        }
    }
}

// 0x40cc70
// Napalm burns out: burnt cells are scorched, and tanks on them take the weapon's damage
// times the burn.
void BurnTanks(Shot* s)
{
    const Weapon* wp = &g_Weapons[s->weapon];
    for (int x = 0; x < MAP_SIZE; x++) {
        for (int y = 0; y < MAP_SIZE; y++) {
            Cell* c = &g_Map[x][y];
            BYTE b;
            if (c->outside != 0 || (b = c->burn) == 0)
                continue;
            BYTE o = c->occupant;
            c->type = 2;
            if (o == NO_PLAYER)
                continue;
            if (g_Players[o].x == x && g_Players[o].y == y)
                Damage(o, s->owner, (short)(wp->blast * b), (short)(wp->burn * b));
            else
                c->occupant = NO_PLAYER;
        }
    }
}

// 0x40cd50
// Damages a living tank: blast goes through the shield into the structure, burn through the
// coolant and the computer into the structure. A tank with no structure left fires its last
// shot (LastShot). The damage done is added to the attacker's score (taken off for hurting
// itself), and a kill counted if the tank is dying.
void Damage(BYTE victim, BYTE by, short blast, short burn)
{
    Player* p = &g_Players[victim];
    if (p->state != PS_ALIVE)
        return;
    short shield = (short)p->stat[STAT_SHIELD];
    short over;
    short total;
    if (shield < blast) {
        over = blast - shield;
        p->stat[STAT_SHIELD] = 0;
        if ((short)p->stat[STAT_STRUCTURE] < over) {
            blast = shield + (short)p->stat[STAT_STRUCTURE];
            p->stat[STAT_STRUCTURE] = 0;
            LastShot(victim);
        } else {
            blast = shield + over;
            p->stat[STAT_STRUCTURE] -= over;
        }
    } else {
        p->stat[STAT_SHIELD] -= blast;
    }
    short cool = (short)p->stat[STAT_COOLANT];
    if (burn < cool) {
        total = blast + burn;
        p->stat[STAT_COOLANT] -= burn;
    } else {
        over = burn - cool;
        short comp = (short)p->stat[STAT_COMPUTER];
        p->stat[STAT_COOLANT] = 0;
        if (comp < over) {
            over -= comp;
            total = blast + cool + comp;
            p->stat[STAT_COMPUTER] = 0;
            if ((short)p->stat[STAT_STRUCTURE] < over) {
                total += (short)p->stat[STAT_STRUCTURE];
                p->stat[STAT_STRUCTURE] = 0;
                LastShot(victim);
            } else {
                total += over;
                p->stat[STAT_STRUCTURE] -= over;
            }
        } else {
            total = blast + cool + over;
            p->stat[STAT_COMPUTER] -= over;
        }
    }
    if ((int)(short)p->stat[STAT_STRUCTURE] < p->power)
        p->power = (short)p->stat[STAT_STRUCTURE];
    Player* a = &g_Players[by];
    if (victim == by) {
        a->unknown92 -= total;
    } else {
        if (p->state == PS_DYING)
            a->unknown85++;
        a->unknown92 += total;
    }
    if (victim == g_nProfile)
        DrawToolPanel(1);
}

// 0x40cf10
// A jumper lands. The tank moves to the cell (a decoy does not); landing on another tank
// crushes both, each by the other's structure and shield, and the stronger keeps the cell.
void LandJumper(Shot* s)
{
    Player* o = &g_Players[s->owner];
    int x = s->x / 20;
    int y = s->y / 20;
    bool real = s->weapon != W_HOLOJUMP;
    if (real) {
        o->x = x;
        o->y = y;
    }
    Cell* c = &g_Map[x][y];
    BYTE occ = c->occupant;
    if (occ == NO_PLAYER) {
        c->occupant = s->owner;
        return;
    }
    Player* q = &g_Players[occ];
    if (!(q->x == x && q->y == y)) {
        c->occupant = real ? s->owner : NO_PLAYER;
        return;
    }
    if (!real)
        return;
    int a = o->stat[STAT_STRUCTURE] + o->stat[STAT_SHIELD];
    int b = q->stat[STAT_STRUCTURE] + q->stat[STAT_SHIELD];
    PlaySfx(&g_sndStrike[9]);
    Damage(occ, s->owner, (short)a, 0);
    if (q->state == PS_DYING)
        LastShot(occ);
    if (b < a)
        c->occupant = s->owner;
    Damage(s->owner, occ, (short)b, 0);
    if (o->state == PS_DYING)
        LastShot(s->owner);
}
