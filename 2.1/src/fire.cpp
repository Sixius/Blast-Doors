// fire.cpp - firing, warheads, the frame step, landing and bursting, defences, damage, critical
// hits, crates, the fireball tables, and the computer's turn (original 0x407940-0x40a18f).
// See shots.h.

#include <stdio.h>
#include <string.h>
#include <math.h>
#include "blast.h"
#include "sound.h"

DWORD  g_dwShotFrame;                   // 0x45d150
Aim g_aimFired;                         // 0x45d158  the aim of the last shot, before the error
                                        //           (static initialiser 0x407940/0x407950)
static int s_nCrackle;                  // 0x45d174  steps to the next napalm crackle
bool   g_bPeaceShot;                    // 0x45d178
static HGLOBAL s_hBigDome;              // 0x45d180  256x256 dome (BuildBigDome)
BYTE   g_byShieldMask[20 * 20];         // 0x45d188
static HGLOBAL s_hRamps;                // 0x45d318
DDSURFACEDESC g_ddsdBigBomb;            // 0x45d320
int    g_nClamp[1024];                  // 0x45d390
int    g_nWobbleA[512];                 // 0x45e390
static short* s_pRamp[128];             // 0x45eb90  ramp n: 2n values from 0x7f down and 0x80 up
static BYTE* s_pBigBombRow[256];        // 0x45ed90  rows of bigbomb
static BYTE  s_byDome[128][128];        // 0x45f190  quarter of a dome: height at [row][col]
int    g_nWobbleB[512];                 // 0x463190
BYTE*  g_pSphere;                       // 0x463990
static IDirectDrawSurface* s_lpDDSBigBomb;  // 0x463994
static DWORD s_dwNextThink;             // 0x4639a0  ThinkIdle's next GetTickCount()
int    g_nAiMode = 3;                   // 0x452718

// QUIRK: in 2.01 nothing reads the ramps, the big dome or the bigbomb row pointers; they are
// built (as in 1.1b, where the blast drawers used them) and freed.

// 0x4524d0  the critical hits; CriticalHit picks one by s_nCritOdds (out of 25)
static const char* const s_pszCrit[11] = {
    "Reactor Meltdown!\nDouble Damage!",
    "Power Couplings Blow!\nDouble EMP Damage!",
    "Defenses Penetrated!",
    "Computer Reboot!\nTargetting Reset",
    "Stuctural Collapse!",
    "Shield Couplings Meltdown!",
    "Massive Computer Failure!",
    "Coolant System Vaporized!",
    "Weapon Stocks Destroyed!",
    "Vital Supplies Destroyed!",
    "Hardware Malfunction!",
};
static const int s_nCritOdds[11] = { 2, 2, 2, 5, 1, 1, 1, 1, 4, 5, 1 };    // 0x44d390

// Defences (0x4084d0): the three devices, as stack tables. The pens are indexed by the tank's
// slot. QUIRK: the table has three; tanks 3-7 read on into the masks and ranges after it.
static const int s_nDefPenAndAfter[15] = {
    8, 7, 6,                            // pens of tanks 0-2
    0x40, 0x20, 0x10,                   // device flags (TANK_UPG8, 7, 6)
    300, 0x32, 0x96,                    // range squared, in cells
    2, 1, 0xc,                          // sound (g_sndUI)
    200, 300, 500,                      // the shot is stopped if rand() % this <= the target's maxPower
};
static const int* const s_nDefMask  = s_nDefPenAndAfter + 3;
static const int* const s_nDefRange = s_nDefPenAndAfter + 6;
static const int* const s_nDefSound = s_nDefPenAndAfter + 9;
static const int* const s_nDefOdds  = s_nDefPenAndAfter + 12;

// 0x407960  the active tank fires. Its computer misses by up to (100 - accuracy) degrees of
// angle, 15 less of power and 30 less of tilt. Every number comes from the tank's aim seed, so
// all the computers in a network game fire the same shot.
bool LaunchShot(void)
{
    Shot s;
    int tank = ActiveTank();
    Tank* t = GetTank(tank);
    Aim* aim = t->aim;
    g_aimFired = *aim;
    int nWeapon = aim->_14;
    Weapon* w = g_pWeapon[nWeapon];
    g_bPeaceShot = w->type == WT_PEACE;
    Trace("Launch=%s", w->name);
    bd_srand(aim->_00);
    int power, tilt, angle;
    if (!(t->flags & TANK_ALIVE) || (t->flags & TANK_DYING)) {
        tilt = 0;
        power = 0;
        angle = 0;
    } else {
        int acc = w->LaunchPower(t);
        angle = aim->angle;
        tilt = aim->tilt;
        power = aim->power;
        int e = (int)((bd_rand() & 0x7fffffff) % 100) - acc;
        if (e > 0) {
            int d = (bd_rand() & 1) == 0 ? e : 360 - e;
            angle = (d + angle) % 360;
        }
        int e2 = e - 15;
        if (e2 > 0) {
            if (bd_rand() & 1)
                e2 = -e2;
            power += e2;
            if (power < 0)
                power = 0;
        }
        int e3 = e - 30;
        if (e3 > 0) {
            if (bd_rand() & 1)
                e3 = -e3;
            tilt += e3;
            if (tilt > 90)
                tilt = 90;
            else if (tilt < 0)
                tilt = 0;
        }
    }
    if ((tilt - aim->tilt) * (tilt - aim->tilt) + (angle - aim->angle) * (angle - aim->angle) +
        (power - aim->power) * (power - aim->power) > 0) {
        if (!t->IsLocal())
            g_sndUI[8]->Play(g_nSoundLevel / 4, false);
        else
            ShowFireError();
    }
    s.LaunchFrom(t, power, tilt, angle);
    LaunchWarheads(&s);
    int n = t->loadout->weapons[nWeapon];
    if (n >= 0)
        t->loadout->weapons[nWeapon] = n - 1 < 0 ? 0 : n - 1;
    if (tank == g_nLocalTank && t->loadout->weapons[nWeapon] == 0)
        AiPickWeapon(t);
    g_dwShotFrame = g_nFrame;
    if (g_nPanelMode == 2)
        g_nBattleDirty |= 0x100;
    t->aim->_18 = 0;
    return true;
}

// 0x407c10
void LaunchWarheads(Shot* s)
{
    SpawnWarheads(s, 0, 0);
}

// 0x407c30  a Multi Launch weapon fires each of its warheads (recursively); anything else one
// shot. Jumpers hide their tank; decoys silence it.
void SpawnWarheads(Shot* s, int dx, int dy)
{
    Weapon* w = g_pWeapon[s->weapon];
    if (w->type == WT_MULTILAUNCH) {
        for (int i = 0; i < NUM_WARHEADS; i++) {
            BYTE b = (BYTE)w->Sub(i);
            if (b > NO_WARHEAD - 1)
                break;
            s->weapon = b;
            int wy = w->Dy(i);
            int wx = w->Dx(i);
            SpawnWarheads(s, wx, wy);
        }
    } else {
        SpawnShot(*s, dx, dy);
    }
    if (w->UsesType(WT_JUMPER)) {
        Tank* t = GetTank(s->owner);
        if (t != NULL)
            t->flags |= TANK_HIDDEN;
    }
    if (w->UsesType(WT_DECOY)) {
        Tank* t = GetTank(s->owner);
        if (t != NULL) {
            t->flags |= TANK_NOQUIP;
            if (t->quipState == QUIP_SHOWN)
                t->quip[0] = 0;
        }
    }
}

// 0x407d10  one shot into the list, turned by the warhead's offset (percent of the velocity;
// -100 drops it where it is, 100 scatters it)
void SpawnShot(Shot s, int dx, int dy)
{
    Shot* p = new Shot(s);
    if (dx == -100) {
        p->vel.x = 0;
        p->vel.y = 0;
        p->vel.z = 0;
    } else if (dx == 100) {
        p->vel.x += (bd_rand() & 0x1f) * 2 - 31;
        p->vel.y += (bd_rand() & 0x1f) * 2 - 31;
    } else if (dx != 0 || dy != 0) {
        int vx = p->vel.x, vy = p->vel.y;
        p->vel.x = (dy * vy + dx * vx) / 100 + vx;
        p->vel.y = (dx * vy - dy * vx) / 100 + vy;
    }
    p->color = g_pWeapon[p->weapon]->Color();
    p->age += bd_rand() & 3;
    AddShot(p);
}

// 0x407e50
bool SplitShot(Shot* s)
{
    return SplitWarheads(s);
}

// 0x407e70  a Multi Strike weapon lands: its warheads fly on from here, and it is gone
bool SplitWarheads(Shot* s)
{
    int orig = s->weapon;
    Weapon* w = g_pWeapon[orig];
    if (w->type != WT_MULTISTRIKE)
        return false;
    for (int i = 0; i < NUM_WARHEADS; i++) {
        BYTE b = (BYTE)w->Sub(i);
        if (b > NO_WARHEAD - 1)
            break;
        s->weapon = b;
        int c = orig == 0x14 ? bd_rand() : w->Color();     // 0x14: a random colour each
        int wy = w->Dy(i);
        int wx = w->Dx(i);
        SpawnSplit(*s, wx, wy, c);
    }
    delete s;
    return true;
}

// 0x407f50  2.04: a split with its own direction (dx, dy not 0, not +-100; only Mud Ring's
// balls use one) now reverses the vertical speed and keeps half of it. 2.03 kept a third,
// in the same direction.
// QUIRK: the copy is launched as warheads (which copy it again) and never freed;
// and SpawnShot sets the colour again from the weapon, so the colour given here is lost.
void SpawnSplit(Shot s, int dx, int dy, int color)
{
    Shot* p = new Shot(s);
    if (dx == -100) {
        p->vel.x = 0;
        p->vel.y = 0;
        p->vel.z = 0;
    } else if (dx == 100) {
        p->vel.x = (bd_rand() & 0xf) * 2 - 15;
        p->vel.y = (bd_rand() & 0xf) * 2 - 15;
        p->vel.z = (int)((bd_rand() & 0x7fffffff) % 80) + 80;
    } else if (dx != 0 || dy != 0) {
        int vx = p->vel.x;
        p->vel.x = dx * vx / 100 + dy * p->vel.y / 100;
        p->vel.y = dx * p->vel.y / 100 + dy * vx / -100;
        p->vel.z = -(p->vel.z / 2);         // 2.04; 2.03 kept a third of the speed, same sign
    }
    p->color = color;
    p->age += bd_rand() & 3;
    LaunchWarheads(p);
}

// 0x4080c0  every g_nFrame tick (times the game speed) each shot takes a step
void MoveShots(void)
{
    if ((int)(g_nFrame - g_dwShotFrame) > 0) {
        int late = (int)(g_nFrame - g_dwShotFrame);
#ifndef BD_ORIGINAL
        // WIN11: after the computer slept, or the game stood still for long, the shots took
        // every step they had missed at once: hours of steps, a hang of seconds or more. At
        // most a second's worth now; the steps (and so the hits) are the same, only later.
        if (late > 17)
            late = 17;
#endif
        int n = late * FanShotSpeed();     // FAN: was g_nGameSpeed
        g_dwShotFrame = g_nFrame;
        for (; n > 0; n--) {
            for (int i = 0; i < NUM_SHOTS; i++) {
                Shot* s = g_pShot[i];
                if (s == NULL)
                    continue;
                bd_srand(s->age + s->seed);
                if (s->state == SS_FLYING) {
                    if (!Defences(s) && !StepShot(s))
                        LandShot(s);
                } else if (s->state == SS_GROWING) {
                    GrowShot(s);
                } else if (s->state == SS_FADING) {
                    FadeShot(s);
                }
            }
        }
    }
}

// 0x408160  the blast grows by 2 to the weapon's radius, then bursts; napalm spreads meanwhile
void GrowShot(Shot* s)
{
    Weapon* w = g_pWeapon[s->weapon];
    if (w->Radius() <= s->age) {
        BurstShot(s);
        return;
    }
    s->age += 2;
    if (w->type == WT_NAPALM) {
        if (--s_nCrackle < 0) {
            g_sndStrike[w->sound]->Play(g_nSoundLevel, false);
            s_nCrackle = (bd_rand() & 7) + 4;
        }
        FlowNapalm(s);
        g_nBattleDirty |= DIRTY_TANKS;
    }
}

// 0x4081f0  the damage
void BurstShot(Shot* s)
{
    Weapon* w = g_pWeapon[s->weapon];
    s->state = SS_FADING;
    switch (w->type) {
    case WT_EMP:
        EmpBlast(s);
        HitObjects(s, false);
        g_nBattleDirty |= DIRTY_VIEW;
        return;
    case WT_NAPALM:                     // the last napalm to burst burns for all of them
        if (!OtherNapalm(s))
            BurnObjects(s);
        else
            delete s;
        g_nBattleDirty |= DIRTY_VIEW;
        return;
    case WT_EARTH:
        MoundBlast(s);
        HitObjects(s, false);
        break;
    case WT_PEACE:
        return;
    default:
        CraterBlast(s);
        HitObjects(s, true);
        break;
    }
    MakeShading();
    g_nBattleDirty |= DIRTY_VIEW;
}

// 0x4082d0  the blast shrinks by 10 a step; napalm burns down
void FadeShot(Shot* s)
{
    if (g_pWeapon[s->weapon]->type == WT_NAPALM) {
        if (!CoolNapalm())
            delete s;
    } else if (s->age > 10) {
        s->age -= 10;
    } else {
        delete s;
    }
    g_nBattleDirty |= DIRTY_TANKS;
}

// 0x408340
void LandShot(Shot* s)
{
    int type = g_pWeapon[s->weapon]->type;
    g_sndStrike[g_pWeapon[s->weapon]->sound]->Play(g_nSoundLevel, false);
    if (SplitShot(s))
        return;
    s->state = SS_GROWING;
    s->age = 4;
    switch (type) {
    case WT_BLAST:
        PlanBlast(s);
        return;
    case WT_NAPALM:                     // from here on the napalm's position is a cell
        s->pos.x /= CELL_UNITS;
        s->pos.y /= CELL_UNITS;
        s->pos.z /= CELL_UNITS;
        return;
    case WT_EARTH:
        PlanMoundBlast(s);
        return;
    case WT_LANDMINE:
        MakeMine(s);
        break;
    case WT_DECOY:
        MakeDecoy(s);
        return;
    case WT_JUMPER:
        JumpTank(s);
        return;
    }
}

// 0x408450  a blast the local tank is inside shakes the screen
void ShakeIfNear(Shot* s)
{
    int r = s->age;
    Tank* t = GetTank(g_nLocalTank);
    int dx = (t->x - s->pos.x) / 5;
    int dy = (t->y - s->pos.y) / 5;
    if (dx * dx + dy * dy < r * r)
        g_bShakeScreen = true;
}

// 0x4084d0  the defence devices of the tanks near the shot (each fires once a turn). A shot they
// stop is gone; a jumper they stop costs its owner damage instead. True when the shot is gone.
bool Defences(Shot* s)
{
    int x = s->pos.x, y = s->pos.y, z = s->pos.z;
    for (int k = 0; k < 3; k++) {
        for (int i = 0; i < g_nTanks; i++) {
            if (i == s->owner)
                continue;
            Tank* t = GetTank(i);
            if (!(t->flags & TANK_ALIVE))
                continue;
            DWORD mask = s_nDefMask[k];
            if (!(t->flags & mask))
                continue;
            int dx = t->x / CELL_UNITS - x / CELL_UNITS;
            int dy = t->y / CELL_UNITS - y / CELL_UNITS;
            int dz = t->z / CELL_UNITS - z / CELL_UNITS;
            if (dx * dx + dy * dy + dz * dz > s_nDefRange[k])
                continue;
            AddObject(new LineObj(t->x / CELL_UNITS, t->y / CELL_UNITS, s->pos.x, s->pos.y,
                                  s->pos.z, s_nDefPenAndAfter[i]));
            g_sndUI[s_nDefSound[k]]->Play(g_nSoundLevel, false);
            t->flags &= ~mask;
            int skill = t->aim->maxPower;
            if ((int)((bd_rand() & 0x7fffffff) % s_nDefOdds[k]) <= skill) {
                if (s->weapon != 0x23 && s->weapon != 0x22) {
                    delete s;
                    return true;
                }
                Tank* p = GetTank(s->owner);
                if (k == 0)
                    DamageTank(i, p, 75, 75, 10, WT_NAPALM);
                else if (k == 1)
                    DamageTank(i, p, 30, 30, 3, WT_NAPALM);
                else if (k == 2)
                    DamageTank(i, p, 100, 0, 6, WT_BLAST);
            }
        }
    }
    return false;
}

// 0x408810  Art/bigbomb.bmp, the fireball texture (it stays locked), and the tables
bool LoadBigBomb(void)
{
    s_lpDDSBigBomb = LoadBitmapIdentity("art/bigbomb.bmp", 1);
    if (s_lpDDSBigBomb == NULL)
        return false;
    LockSurface(s_lpDDSBigBomb, &g_ddsdBigBomb);
    BYTE* p = (BYTE*)g_ddsdBigBomb.lpSurface;
    for (int i = 0; i < 256; i++) {
        s_pBigBombRow[i] = p;
        p += g_ddsdBigBomb.lPitch;
    }
    BuildSphere();
    BuildDome();
    BuildShieldMask();
    BuildBigDome();
    BuildRamps();
    return true;
}

// 0x408880  QUIRK: the sphere is never freed.
void FreeBigBomb(void)
{
    if (s_lpDDSBigBomb != NULL) {
        DDSURFACEDESC dd = g_ddsdBigBomb;
        s_lpDDSBigBomb->Unlock(dd.lpSurface);
        s_lpDDSBigBomb->Release();
        s_lpDDSBigBomb = NULL;
    }
    if (s_hBigDome != NULL)
        GlobalFree(s_hBigDome);
    if (s_hRamps != NULL)
        GlobalFree(s_hRamps);
}

// 0x4088f0  (1.1b's 0x40b390)
void BuildWobble(void)
{
    for (int i = 0; i < 0x200; i++) {
        int v = (int)((sin((double)(i & 0xff) * 0.024543671875) - -1.0) * 63.5);
        g_nWobbleA[i] = (v / 5 + 4) << 8;
        g_nWobbleB[i] = (v / 7 + 7) << 8;
    }
}

// 0x408970  the sphere: g_pSphere[x + y * 256] is 256 cos(asin(r / 127.5)) at distance r from
// the middle, 0 outside. Also the wobble and clamp tables. (1.1b's 0x40b410)
void BuildSphere(void)
{
    g_pSphere = (BYTE*)GlobalAlloc(GMEM_ZEROINIT, 0x10000);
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
                g_pSphere[a + b * 0x100] = (BYTE)v;
            } else {
                g_pSphere[a + b * 0x100] = 0;
            }
        }
    }
    BuildWobble();
    for (int i = 0; i < 1024; i++)
        g_nClamp[i] = (i < 256) ? i : 0xff;
}

// 0x408a80  a quarter dome, 0x40 high in the corner: s_byDome[row][col], 0xff outside it
// (1.1b's 0x40ab0f)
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

// 0x408b40  the dome mirrored into a whole one, 256x256 (1.1b's 0x40abbe)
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

// 0x408bd0  (1.1b's 0x40abe0)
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

// 0x408c90  the 20x20 bulge of a shield bubble, from the dome (1.1b's BuildShieldDepth 0x40aca0)
void BuildShieldMask(void)
{
    short s[10];
    for (int i = 0; i < 10; i++)
        s[i] = (short)((i * 0x7f) / 9);
    for (int a = 0; a < 10; a++) {
        for (int b = 0; b < 10; b++) {
            BYTE v = s_byDome[s[b]][s[a]];
            if (v != 0xff)
                v = (BYTE)((short)v * 30 / 128);
            g_byShieldMask[(9 - b) * 20 + 9 - a] = v;
            g_byShieldMask[(9 - b) * 20 + 10 + a] = v;
            g_byShieldMask[(10 + b) * 20 + 9 - a] = v;
            g_byShieldMask[(10 + b) * 20 + 10 + a] = v;
        }
    }
}

// 0x408d90  the blast reaches the objects within 5 x its radius (world units). Tanks take damage
// and are pushed (push) or buried; crates pay out, mines go off, the rest (decoys, lines,
// wrecks) are destroyed. Objects out of reach drop to the ground if it was blown from under them.
void HitObjects(Shot* s, bool push)
{
    Weapon* w = g_pWeapon[s->weapon];
    int r = w->Radius();
    int i = -1;
    for (;;) {
        do {
            i = NextObject(i);
            if (i < 0)
                return;
        } while (i >= g_nTanks && i < 8);
        Object* o = GetObject(i);
        if (o == NULL)
            return;
        int dx = o->x - s->pos.x, dy = o->y - s->pos.y, dz = o->z - s->pos.z;
        if (r * 5 * r * 5 < dx * dx + dy * dy + dz * dz) {
            int h = CellAt(o->x, o->y).height;
            if (h < o->z / CELL_UNITS)
                o->z = h * CELL_UNITS;
            continue;
        }
        int type = o->Type();
        if (type == OT_TANK) {
            Tank* t = (Tank*)o;
            t->flags &= ~TANK_NOQUIP;
            DamageByWeapon(s->owner, t, w);
            if (!push) {
                if (t->z / CELL_UNITS < CellAt(t->x, t->y).height)
                    t->flags |= TANK_BURIED;
            } else {
                PushTank(s->owner, t, s->pos.x / CELL_UNITS, s->pos.y / CELL_UNITS, w);
            }
        } else if (type == OT_CRATE) {
            CrateBonus(s->owner, o);
            delete o;
        } else if (type == OT_MINE) {
            MineBlast((Mine*)o);
            delete o;
        } else {
            delete o;
        }
    }
}

// 0x408fc0  napalm burns what stands in it (by how much is on its cell), then goes out
void BurnObjects(Shot* s)
{
    int i = -1;
    Weapon* w = g_pWeapon[s->weapon];
    for (;;) {
        i = NextObject(i);
        if (i < 0)
            break;
        if (i >= g_nTanks && i <= 7)
            continue;
        Object* o = GetObject(i);
        if (o == NULL)
            break;
        BYTE b = CellAt(o->x, o->y).burn;
        if (b == 0)
            continue;
        int type = o->Type();
        if (type == OT_TANK) {
            Tank* t = (Tank*)o;
            t->flags &= ~TANK_NOQUIP;
            if (!(t->flags & TANK_BURIED))
                DamageTank(s->owner, t, b * 3, b * 12, 8, w->type);
        } else if (type == OT_CRATE) {
            CrateBonus(s->owner, o);
            delete o;
        } else if (type == OT_MINE) {
            MineBlast((Mine*)o);
            delete o;
        } else {
            delete o;
        }
    }
    Cell* c = &g_Map[0][0];
    for (int n = 0; n < MAP_SIZE * MAP_SIZE; n++, c++) {
        if (c->burn != 0) {
            c->burn = 0;
            c->type = CT_SCORCHED;
        }
    }
}

// 0x409120  a jumper lands: its tank moves here
void JumpTank(Shot* s)
{
    MoveTank(s->owner, s->pos.x / CELL_UNITS, s->pos.y / CELL_UNITS);
    delete s;
}

// 0x409180
void MakeDecoy(Shot* s)
{
    int x = s->pos.x, y = s->pos.y;
    AddObject(new Decoy(x / CELL_UNITS, y / CELL_UNITS, s->owner));
    delete s;
    g_nBattleDirty |= DIRTY_TANKS;
}

// 0x409240
void MoveTank(int tank, int cx, int cy)
{
    Tank* t = GetTank(tank);
    t->PlaceAtCell(cx, cy);
    t->flags &= ~TANK_BURIED;
}

// 0x409270  a blast pushes a tank away from (cx, cy), damage / 20 + 1 cells (less 25 damage for
// each of devices 14 and 15). Off the arena it meets the edge of the map.
void PushTank(int attacker, Tank* t, int cx, int cy, Weapon* w)
{
    if (w->type != WT_BLAST)
        return;
    int dmg = w->Damage();
    int iy = t->y / CELL_UNITS;
    int ix = t->x / CELL_UNITS;
    int dx = ix - cx;
    int dy = iy - cy;
    t->z = g_Map[ix][iy].height * CELL_UNITS;
    if (dx == 0 && dy == 0)
        return;
    if (t->loadout->upgrades[14])
        dmg -= 25;
    if (t->loadout->upgrades[15])
        dmg -= 25;
    if (dmg < 1)
        return;
    int n = dmg / 20 + 1;
    int px, py;
    if (dx == 0) {
        px = 0;
        py = (dy >= 0 ? 1 : -1) * n;
    } else if (dy == 0) {
        py = 0;
        px = (dx >= 0 ? 1 : -1) * n;
    } else {
        px = (dx >= 0 ? 1 : -1) * n;
        int acc = px * dy;
        py = acc / dx;
        if (n * n < px * px + py * py) {
            int step = dx >= 0 ? -1 : 1;
            do {
                px += step;
                acc += dy * step;
                py = acc / dx;
            } while (n * n < px * px + py * py);
        }
    }
    int nx = px + ix;
    int ny = py + iy;
    bool edge;
    // QUIRK: 0x80 passes the test, and reads the cell past the end of the map.
#ifndef BD_ORIGINAL
    // WIN11: column 0x80 is outside the map; count it as the edge.
    if (nx < 0 || nx > 0x7f || ny < 0 || ny > 0x80)
#else
    if (nx < 0 || nx > 0x80 || ny < 0 || ny > 0x80)
#endif
        edge = true;
    else
        edge = ((Cell*)g_Map)[nx * MAP_SIZE + ny].outside != 0;
    if (edge) {
        switch (g_Round.mapStyle) {
        case 0: {                           // the void: it falls off
            g_sndUI[13]->Play(g_nSoundLevel, false);    // Scream
            t->Die();
            Tank* a = GetTank(attacker);
            if (a != NULL)
                a->kills++;
            return;
        }
        case 1:                             // rock: it is battered
            PlayStrike10();
            if (t->flags & TANK_ALIVE) {
                for (int i = 0; i < 4; i++)
                    t->loadout->SetCur(i, (t->loadout->Stat(i) + 1) / 2);
            }
            return;
        case 2:                             // wrap
            nx = 0x7f - nx;
            ny = 0x7f - ny;
            break;
        case 3:                             // bounce: it stays
            g_sndUI[14]->Play(g_nSoundLevel, false);    // Boing
            return;
        }
    }
    MoveTank(t->index, nx, ny);
}

static int FanHitArmour(Tank* t, int dmg, int crit);    // FAN

// 0x409510
void DamageByWeapon(int attacker, Tank* t, Weapon* w)
{
    DamageTank(attacker, t, w->Damage(), w->Emp(), w->Crit(), w->type);
}

// 0x409550  damage to the shields then the armour, EMP to the coolant, the computer then the
// armour; a chance of a critical hit (crit in 25); the aim is jolted. The attacker scores what
// was taken (more with devices 0x1f-0x21), or loses it for hitting itself.
// 2.04: a tank that is already dying (TANK_DYING) is not killed again, so a second hit in the
// same volley no longer sends a second kill and scores a second kill bonus.
void DamageTank(int attacker, Tank* t, int dmg, int emp, int crit, int type)
{
    if (!(t->flags & TANK_ALIVE))
        return;
    int killed = 0;
    int pct = t->DamagePercent(type);
    int critKind = -1;
    if ((int)((bd_rand() & 0x7fffffff) % 25) < crit)
        critKind = CriticalHit(t);
    // FAN: the first three critical hits do what their messages say (2.01-2.04 only showed
    // the message): Reactor Meltdown doubles the damage, Power Couplings the EMP, and
    // Defenses Penetrated puts the damage straight into the armour.
    if (!g_Fan.originalRules) {
        if (critKind == 0)
            dmg *= 2;
        else if (critKind == 1)
            emp *= 2;
    }
    int tot = (critKind == 2 && !g_Fan.originalRules) ? FanHitArmour(t, pct * dmg / 100, crit)
                                                     : HitShields(t, pct * dmg / 100, crit);
    tot += HitCoolant(t, pct * emp / 100, crit);
    JoltTank(t, dmg / 10 + 2);
    int armour = t->loadout->cur[0];
    if ((armour < 0 ? 0 : armour) < 1 && !(t->flags & TANK_DYING)) {    // 2.04: not when already dying
        killed = 1;
        if (g_bHost)
            NetSendKill(t->index);
    }
    Tank* p = GetTank(attacker);
    if (p != NULL) {
        int m = 100;
        if (p->loadout->upgrades[0x1f])
            m = 110;
        if (p->loadout->upgrades[0x20])
            m += 15;
        if (p->loadout->upgrades[0x21])
            m += 25;
        tot = tot * m / 100;
    }
    if (p == t) {
        tot = -tot;
        killed = 0;
    }
    if (g_bHost)
        NetSendDamage(attacker, killed, tot);
    if (t->index == g_nLocalTank)
        g_nBattleDirty |= DIRTY_SUPPLIES;
}

// 0x4096f0  shields, then armour; each also loses crit from its maximum. Returns what was taken.
int HitShields(Tank* t, int dmg, int crit)
{
    Loadout* l = t->loadout;
    int c1 = l->cur[1] < 0 ? 0 : l->cur[1];
    l->AddMax(1, -crit);
    if (dmg <= c1) {
        l->SetCur(1, l->cur[1] - dmg);
        return dmg;
    }
    l->SetCur(1, 0);
    int rest = dmg - c1;
    int c0 = l->cur[0] < 0 ? 0 : l->cur[0];
    l->AddMax(0, -crit);
    if (c0 < rest) {
        l->SetCur(0, 0);
        return c1 + c0;
    }
    l->SetCur(0, l->cur[0] - rest);
    return c1 + rest;
}

// FAN: HitShields without the shields (the Defenses Penetrated critical hit)
static int FanHitArmour(Tank* t, int dmg, int crit)
{
    Loadout* l = t->loadout;
    int c0 = l->cur[0] < 0 ? 0 : l->cur[0];
    l->AddMax(0, -crit);
    if (c0 < dmg) {
        l->SetCur(0, 0);
        return c0;
    }
    l->SetCur(0, l->cur[0] - dmg);
    return dmg;
}

// 0x4097c0  coolant, then the computer, then armour
int HitCoolant(Tank* t, int emp, int crit)
{
    Loadout* l = t->loadout;
    int c3 = l->cur[3] < 0 ? 0 : l->cur[3];
    l->AddMax(3, -crit);
    if (emp < c3) {
        l->SetCur(3, l->cur[3] - emp);
        return emp;
    }
    l->SetCur(3, 0);
    int rest = emp - c3;
    int c2 = l->cur[2] < 0 ? 0 : l->cur[2];
    l->AddMax(2, -crit);
    if (rest <= c2) {
        l->SetCur(2, l->cur[2] - rest);
        return c3 + rest;
    }
    l->SetCur(2, 0);
    rest -= c2;
    int c0 = l->cur[0] < 0 ? 0 : l->cur[0];
    l->AddMax(0, -crit);
    if (c0 < rest) {
        l->SetCur(0, 0);
        return c3 + c2 + c0;
    }
    l->SetCur(0, l->cur[0] - rest);
    return c3 + c2 + rest;
}

// 0x409900  a hit knocks the aim by up to n (not with device 9), and the view if it is ours
void JoltTank(Tank* t, int n)
{
    if (!t->loadout->upgrades[9]) {
        Aim* aim = t->aim;
        int r1 = bd_rand() & 0x7fffffff;
        int r2 = bd_rand() & 0x7fffffff;
        aim->AddAngle(r2 % n - r1 % n);
        r1 = bd_rand() & 0x7fffffff;
        r2 = bd_rand() & 0x7fffffff;
        aim->AddTilt(r2 % n - r1 % n);
        int power = aim->power;
        r1 = bd_rand() & 0x7fffffff;
        int cap = t->loadout->cap[0];
        int full = (t->loadout->Stat(0) + 1) * 90 / (cap + 1);
        r2 = bd_rand() & 0x7fffffff;
        aim->SetPower(full, (r2 % n - r1 % n) + power);
    }
    if (t->index == g_nLocalTank) {
        int r1 = bd_rand() & 0x7fffffff;
        int r2 = bd_rand() & 0x7fffffff;
        SetViewAngle((r2 % n - r1 % n) + g_nViewAngle);
        r1 = bd_rand() & 0x7fffffff;
        r2 = bd_rand() & 0x7fffffff;
        SetTilt((r2 % n - r1 % n) + g_nTilt);
    }
}

// 0x409a50  one of s_pszCrit. 0-2 only show (QUIRK: the doubled damage and the penetration are
// never applied); the rest cost the tank something. The message goes through the main window
// (WM_BD_CRITICAL) to ShowCriticalDamage.
// FAN: returns the kind (-1 if nothing happened), so DamageTank can apply kinds 0-2.
int CriticalHit(Tank* t)
{
    Trace("***CRITICAL***");
    int item = 0;
    int r = (int)((bd_rand() & 0x7fffffff) % 25);
    int k = 0;
    for (const int* p = s_nCritOdds; (r -= *p) >= 0; p++)
        k++;
    int amt = r;
    Loadout* l = t->loadout;
    switch (k) {
    case 0:
    case 1:
    case 2:
        break;
    case 3: {                               // computer reboot
        if (!l->upgrades[9])
            t->aim->angle = 0;
        t->aim->tilt = 45;
        Aim* aim = t->aim;
        aim->SetPower(FullPower(t), 45);
        break;
    }
    case 4:
    case 5:
    case 6:
    case 7:                                 // half of a stat's maximum
        amt = l->max[k - 4] / 2;
        l->AddMax(k - 4, -amt);
        break;
    case 8: {                               // weapons (half as many with device 10)
        item = l->RandomWeapon();
        if (item == NUM_WEAPONS)
            return -1;
        amt = l->weapons[item];
        // FAN: Warehouse Baffles (device 13) halves the loss, as the manual says; 2.01-2.04
        // tested Segmented Armor (10), so Baffles did nothing
        if (l->upgrades[g_Fan.originalRules ? 10 : 13])
            amt = (amt + 1) / 2;
        int n = l->weapons[item];
        if (n >= 0)
            l->weapons[item] = n - amt < 0 ? 0 : n - amt;
        break;
    }
    case 9: {                               // supplies
        item = l->RandomSupply();
        if (item == NUM_SUPPLIES)
            return -1;
        amt = l->supplies[item];
        if (l->upgrades[g_Fan.originalRules ? 10 : 13])     // FAN: as above
            amt = (amt + 1) / 2;
        int n = l->supplies[item] - amt;
        l->supplies[item] = n < 0 ? 0 : n;
        break;
    }
    case 10:                                // a device (device 0x23 goes first)
        item = l->RandomUpgrade();
        if (item == NUM_UPGRADES)
            return -1;
        if (l->upgrades[0x23])
            item = 0x23;
        l->upgrades[item] = 0;
        break;
    default:
        return -1;
    }
    PostMessage(g_hWnd, WM_BD_CRITICAL, (t->index << 16) | (k & 0xffff),
                (item << 16) | (amt & 0xffff));
    return k;
}

// 0x409cc0  the critical hit's message (heard and shown for 10 s, 20 s if it is ours; nothing
// once we are dead)
void ShowCriticalDamage(int tank, int kind, int item, int amount)
{
    char buf[256];
    Trace("***CRIT MESSAGE***");
    int level;
    if (tank == g_nLocalTank) {
        level = g_nSoundLevel;
    } else {
        if (!(GetTank(g_nLocalTank)->flags & TANK_ALIVE))
            return;
        level = g_nSoundLevel / 4;
    }
    g_sndUI[8]->Play(level, false);
    Tank* t = GetTank(tank);
    if (t == NULL)
        return;
    sprintf(buf, "%s suffers Critical Damage!", t->name);
#ifndef BD_ORIGINAL
    // WIN11: the original printed buf into itself; print from a copy.
    char first[256];
    strcpy(first, buf);
#else
    char* first = buf;
#endif
    if (kind == 8)
        sprintf(buf, "%s\n%s\n%d %s Gone!", first, s_pszCrit[8], amount, g_pWeapon[item]->name);
    else if (kind == 9)
        sprintf(buf, "%s\n%s\n%d %s Vaporized!", first, s_pszCrit[9], amount,
                g_pSupply[item]->name);
    else if (kind == 10)
        sprintf(buf, "%s\n%s\n%s Destroyed!", first, s_pszCrit[10], g_pUpgrade[item]->name);
    else
        sprintf(buf, "%s\n%s\n", first, s_pszCrit[kind]);
    ShowMessageFor(buf, tank == g_nLocalTank ? 20 : 10);
}

// 0x409e40  a crate is hit: cash, prestige, or a Rocket Jumper (7, a blast) where it was
void CrateBonus(int tank, Object* crate)
{
    char buf[256];
    Tank* t = GetTank(tank);
    if (t == NULL)
        return;
    switch (bd_rand() & 3) {
    case 1:
        t->cash += g_nTanks * 100;
        sprintf(buf, "Militech Credit Chit!\n%s Wins $%d", t->name, g_nTanks * 100);
        break;
    case 2:
        t->prestige += g_nTanks;
        sprintf(buf, "Militech Special Coverage!\n%s Prestige +%d", t->name, g_nTanks);
        break;
    case 3:
        AddShot(new Shot(crate, 7, t->index));
        return;
    default:
        return;
    }
    ShowMessage(buf);
}

// 0x409f70  the most power the armour left allows
int FullPower(Tank* t)
{
    return (t->loadout->Stat(0) + 1) * 90 / (t->loadout->cap[0] + 1);
}

// 0x409fa0  once a second, the computer players fidget with their aim (on the host; less often
// at the lower skills)
void ThinkIdle(void)
{
    DWORD now = GetTickCount();
    if (!g_bHost || now < s_dwNextThink)
        return;
    s_dwNextThink = now + 1000;
    if (g_nBrains <= 1)
        return;
    for (int i = 0; i < g_nTanks; i++) {
        Tank* t = GetTank(i);
        if (t->flags & TANK_HUMAN)
            continue;
        if (g_nBrains == 2) {
            if (bd_rand() & 0x7f)
                continue;
        } else if (g_nBrains == 3) {
            if (bd_rand() & 0x1f)
                continue;
        }
        AiUseSupplies(t);
    }
}

// 0x40a030  a computer player's turn (on the host): pick a plan, a target and a weapon, aim, fire
void ComputerTurn(Tank* t)
{
    if (!g_bHost || (t->flags & TANK_HUMAN))
        return;
    Trace("AutoPlay");
    AiUseSupplies(t);
    if (AiWantsPeace(t))
        g_nAiMode = 1;
    else
        g_nAiMode = AiWantsJump(t) ? 2 : 0;
    Object* target = AiPickTarget(t);
    AiChooseWeapon(t, target);
    if (g_nAiMode == 1) {                   // straight up
        t->aim->tilt = 90;
        Aim* aim = t->aim;
        int cap = t->loadout->cap[0];
        aim->SetPower((t->loadout->Stat(0) + 1) * 90 / (cap + 1), 30);
    } else if (g_nAiMode == 2) {
        AiAimJump(t);
    } else {
        AiAimAt(t, target);
    }
    t->StartTurn();
    Trace("AutoPlay-done");
}

// 0x40a120  a dying tank's last shot, straight up (Doomsday with device 0x22)
void DyingTurn(Tank* t)
{
    if (!g_bHost)
        return;
    Trace("FinalShot");
    t->aim->_14 = t->loadout->upgrades[0x22] ? 50 : AiBiggestBlast(t);
    t->aim->tilt = 90;
    t->aim->SetPower(0, 0);
    t->StartTurn();
}
