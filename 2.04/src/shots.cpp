// shots.cpp - the shot list, flight, the edge of the map, screen positions, and the craters
// (original 0x4065b0-0x40793f). See shots.h.
//
// Craters are made in two passes over the cells a blast covers (BlastArea): a plan pass when the
// shot lands works out each cell's newHeight, and the burst pass copies it into height (and
// scorches the cells). Every crater and mound is also written to a log (g_Blasts), so a player who
// joins a network game can rebuild the same ground (ReplayDamage).

#include "blast.h"
#include "sound.h"

Shot*    g_pShot[NUM_SHOTS];            // 0x45b628
int      g_nShots;                      // 0x45b7b8
BlastLog g_Blasts[NUM_BLASTS];          // 0x45b7c0
int      g_nBlasts;                     // 0x45ca80
int      g_nGameSpeed = 1;              // 0x452460

// What the cell callbacks of BlastArea work with.
static int s_nAreaOwner;                // 0x45ca84  set, never read
static int s_nAreaRadius;               // 0x45ca88  the weapon's radius
static int s_nAreaBase;                 // 0x45ca8c  the blast's height in cells

static const char s_szBuildDamage[] = "Build Damage";          // 0x452450

// 0x4065b0  a blast where o is (mines, crates); it does not fly
Shot::Shot(Object* o, int nWeapon, int nOwner)
{
    owner = nOwner;
    seed = bd_rand() & 0x7fffffff;
    vel.x = 0;
    vel.y = 0;
    vel.z = 0;
    pos.x = o->x;
    pos.y = o->y;
    pos.z = o->z;
    weapon = nWeapon;
    color = g_pWeapon[nWeapon]->Color();
    trail[0] = pos;
    state = SS_FLYING;
    age = 0;
}

// 0x406650  QUIRK: every Shot leaves the list when it is destroyed, the copies on the stack too
// (LaunchShot's and DrawTrail's), which are never in it and find nothing.
Shot::~Shot()
{
    int i;
    for (i = 0; i < NUM_SHOTS; i++)
        if (g_pShot[i] == this)
            break;
    if (i < NUM_SHOTS) {
        g_pShot[i] = NULL;
        g_nShots--;
    }
}

// 0x406690  out of t's barrel
void Shot::LaunchFrom(Tank* t, int power, int tilt, int angle)
{
    owner = t->index;
    seed = t->aim->_00;
    vel.z = g_nSin[tilt] * power * 5 / 1024;
    int h = g_nCos[tilt] * power / 1024;
    vel.y = g_nSin[angle] * h / 1024;
    vel.x = -(g_nCos[angle] * h / 1024);
    pos.x = t->x;
    pos.y = t->y;
    pos.z = t->z;
    weapon = t->aim->_14;
    color = g_pWeapon[weapon]->Color();
    trail[0] = pos;
    state = SS_FLYING;
    age = 0;
}

// 0x406780  QUIRK: with the list full the shot is neither added nor freed.
void AddShot(Shot* s)
{
    int i;
    for (i = 0; i < NUM_SHOTS; i++)
        if (g_pShot[i] == NULL)
            break;
    if (i != NUM_SHOTS) {
        g_sndFire[g_pWeapon[s->weapon]->look]->Play(g_nSoundLevel, false);
        g_pShot[i] = s;
        g_nShots++;
    }
}

// 0x4067e0  QUIRK: forgets the shots without freeing them.
void ClearShots(void)
{
    for (int i = 0; i < NUM_SHOTS; i++)
        g_pShot[i] = NULL;
    g_nShots = 0;
}

// 0x406800
void DrawShots(void)
{
    for (int i = 0; i < NUM_SHOTS; i++)
        DrawShot(g_pShot[i]);
}

// 0x406820  is another napalm shot in the list? (only the last one to burst burns the tanks)
bool OtherNapalm(Shot* s)
{
    for (int i = 0; i < NUM_SHOTS; i++) {
        Shot* p = g_pShot[i];
        if (p != NULL && p != s && g_pWeapon[p->weapon]->type == WT_NAPALM)
            return true;
    }
    return false;
}

// 0x406860  one step of flight. True while it flies on (or is gone); false when it has hit the
// ground, or a rock edge, and lands where it is.
bool StepShot(Shot* s)
{
    Weapon* w = g_pWeapon[s->weapon];
    for (int i = TRAIL_LEN - 1; i > 0; i--)
        s->trail[i] = s->trail[i - 1];
    s->age++;
    s->trail[0] = s->pos;
    int nx = (s->vel.x + s->pos.x) / CELL_UNITS;
    int ny = (s->vel.y + s->pos.y) / CELL_UNITS;
    int oldz = s->pos.z;
    s->pos.z += s->vel.z;
    s->vel.z -= g_nGravity;
    bool edge;
    if (nx < 0 || nx > MAP_SIZE - 1 || ny < 0 || ny > MAP_SIZE - 1)
        edge = true;
    else
        edge = g_Map[nx][ny].outside != 0;
    if (!edge) {
        s->pos.x += s->vel.x;
        s->pos.y += s->vel.y;
    } else {
        switch (g_Round.mapStyle) {
        case 0:                                 // the void: the shot is lost
            if (s->weapon == 0x23 || s->weapon == 0x22) {       // a jumper takes its tank with it
                g_sndUI[13]->Play(g_nSoundLevel, false);        // Scream
                GetTank(s->owner)->Die();
            }
            delete s;
            return true;
        case 1:                                 // rock
            return HitWall(s);
        case 2:                                 // wrap
            WrapShot(s);
            break;
        case 3:                                 // bounce
            BounceShot(s);
            g_sndUI[14]->Play(g_nSoundLevel, false);            // Boing
            break;
        }
    }
    // A Peace weapon on its way down bursts where it is.
    if (s->vel.z >= 0 || w->type != WT_PEACE) {
        int g = CellAt(s->pos.x, s->pos.y).newHeight * CELL_UNITS;
        if (g <= s->pos.z)
            return true;
        if (g <= oldz) {                        // came down onto the cell
            s->pos.z = g;
            return false;
        }
        s->pos.z = oldz;                        // flew into its side
        return false;
    }
    return false;                               // a Peace weapon bursts at the top of its flight
}

// 0x406aa0  a rock edge. The Mark I Decoy (0x24) and the two jumpers (0x22 Wobble Hopper, 0x23
// Rocket Jumper) stop moving across and fly on (down); a jumper's tank loses half of each stat.
// Anything else lands against the rock (false).
bool HitWall(Shot* s)
{
    if (s->weapon == 0x24) {
        s->vel.x = 0;
        s->vel.y = 0;
        PlayStrike10();
        return true;
    }
    if (s->weapon == 0x23 || s->weapon == 0x22) {
        s->vel.x = 0;
        s->vel.y = 0;
        PlayStrike10();
        Tank* t = GetTank(s->owner);
        for (int i = 0; i < 4; i++)
            t->loadout->SetCur(i, (t->loadout->Stat(i) + 1) / 2);
        return true;
    }
    return false;
}

// 0x406b40  off the round wall, about the middle of the map (0x4f6, 0x4f6)
void BounceShot(Shot* s)
{
    int vy = s->vel.y;
    int vx = s->vel.x;
    int a = s->pos.x - 0x4f6;
    int b = s->pos.y - 0x4f6;
    if (a == 0) {
        s->vel.y = -vy;
        return;
    }
    if (b == 0) {
        s->vel.x = -vx;
        return;
    }
    int k = (b * 0x2000) / a + (a * 0x2000) / b;
    int p = ((a * vx * 0x2000) / b + vy * 0x2000) * 2 / k;
    int q = ((b * vy * 0x2000) / a + vx * 0x2000) * 2 / k;
    if (p == 0 && q == 0) {
        s->vel.x = -vy;
        s->vel.y = vx;
        return;
    }
    s->vel.x = vx - p;
    s->vel.y = vy - q;
}

// 0x406c10  to the opposite side, keeping the place within the cell
int WrapShot(Shot* s)
{
    int y = s->pos.y;
    s->pos.x = s->pos.x % CELL_UNITS + (MAP_SIZE - 1 - s->pos.x / CELL_UNITS) * CELL_UNITS;
    s->pos.y = y % CELL_UNITS + (MAP_SIZE - 1 - y / CELL_UNITS) * CELL_UNITS;
    return y / CELL_UNITS;
}

// 0x406c80  a world point in the battle view
void WorldToScreen(int x, int y, int z, POINT* out)
{
    int a = y / 5 - 0xfe;
    int b = x / 5 - 0xfe;
    out->x = ((a * g_nViewCos - b * g_nViewSin) >> 10) + 0x103;
    out->y = (((b * g_nViewCos + a * g_nViewSin) >> 10) * g_nTiltCos >> 10) -
             z * g_nTiltZ / 0x5000 + g_nHorizonY;
}

// 0x406d20  and its depth-buffer value
void WorldToScreenDepth(int x, int y, int z, POINT* out, int* depth)
{
    int a = y / 5 - 0xfe;
    int b = x / 5 - 0xfe;
    out->x = ((a * g_nViewCos - b * g_nViewSin) >> 10) + 0x103;
    int r = (a * g_nViewSin + b * g_nViewCos) >> 10;
    *depth = (r * g_nTiltZ >> 11) + 0x82;
    out->y = (r * g_nTiltCos >> 10) - z * g_nTiltZ / 0x5000 + g_nHorizonY;
}

// 0x406de0  out[0], out[1] the point; out[2] the row of the ground under it (the trail's shadow)
void WorldToScreenGround(int x, int y, int z, int* out)
{
    int a = y / 5 - 0xfe;
    int b = x / 5 - 0xfe;
    out[0] = ((a * g_nViewCos - b * g_nViewSin) >> 10) + 0x103;
    int row = (((b * g_nViewCos + a * g_nViewSin) >> 10) * g_nTiltCos >> 10) + g_nHorizonY;
    out[1] = row - z * g_nTiltZ / 0x5000;
    out[2] = row - CellAt(x, y).drawHeight;
}

// 0x406f00
void ClearBlastLog(void)
{
    g_nBlasts = 0;
}

// 0x406f10  QUIRK: there is no check against NUM_BLASTS.
void LogBlast(Shot* s)
{
    Weapon* w = g_pWeapon[s->weapon];
    if (g_bHost)
        g_Round.radiation += 1 + w->Crit();
    BlastLog* b = &g_Blasts[g_nBlasts++];
    b->x = (short)(s->pos.x / 5);
    b->y = (short)(s->pos.y / 5);
    b->z = (short)(s->pos.z / 5);
    b->type = (BYTE)w->type;
    b->radius = (BYTE)w->Radius();
    g_nBattleDirty |= 0x80;
}

// 0x406fc0  calls fn for each cell under a ball of radius r round (x, y) (world units / 5;
// 4 of them a cell), with the ball's height over it, 1..r.
void BlastArea(int x, int y, int r, CellFn fn)
{
    int x0 = (x - r + 2) / 4;
    int x1 = (r + 2 + x) / 4;
    int y0 = (y - r + 2) / 4;
    int y1 = (r + 2 + y) / 4;
    if (x0 >= x1 || y0 >= y1)
        return;
    int xlo = x0 < 0 ? 0 : x0;
    int ylo = y0 < 0 ? 0 : y0;
    int xhi = x1 > MAP_SIZE - 1 ? MAP_SIZE - 1 : x1;
    int yhi = y1 > MAP_SIZE - 1 ? MAP_SIZE - 1 : y1;
    if (xlo >= xhi || ylo >= yhi)
        return;
    int sx = (int)(0xff00 / (__int64)(x1 - x0));
    int sy = (int)(0xff00 / (__int64)(y1 - y0));
    unsigned v = (ylo - y0) * sy;
    for (int cy = ylo; cy <= yhi; cy++) {
        if (xlo <= xhi) {
            int u = (xlo - x0) * sx;
            for (int cx = xlo; cx <= xhi; cx++) {
                int a = (int)(g_pSphere[(u >> 8) + (v & 0xff00)] * r) >> 8;
                if (a > 0)
                    fn(&g_Map[cx][cy], a);
                u += sx;
            }
        }
        v += sy;
    }
}

// 0x407180  plan a crater: lower newHeight to the bottom of the ball, by at most 2a
static void PlanCrater(Cell* c, int a)
{
    int h = c->newHeight;
    int t = a + s_nAreaBase;
    if (t < h) {
        if (a * 2 <= t)
            t = a * 2;
        h -= t;
    } else if (s_nAreaBase - a < h) {
        h = s_nAreaBase - a;
    }
    if (h < 0)
        h = 0;
    else if (h > 0x7f)
        h = 0x7f;
    SetHeight(&c->newHeight, h);
}

// 0x4071f0  make it: the cells the ball reaches take their planned height and are scorched
// (more often near the middle), or turn to water at height 0
static void MakeCrater(Cell* c, int a)
{
    int r = s_nAreaRadius;
    if (s_nAreaBase - a <= c->height) {
        if (a < (int)((bd_rand() & 0x7fffffff) % r))
            c->type = CT_SCORCHED;
        else if (c->height == 0)
            c->type = CT_WATER;
        else
            c->type = CT_LAND;
        c->height = c->newHeight;
        c->drawHeight = (BYTE)((int)(g_nTiltZ * c->newHeight) >> 10);
    }
}

// 0x407260  an EMP: scorches without digging, and leaves towns, roads, strips and peaks alone
static void EmpCell(Cell* c, int a)
{
    int r = s_nAreaRadius;
    if (s_nAreaBase - a <= c->height) {
        BYTE t = c->type;
        if (t != CT_ROAD && t != CT_PEAK && t != CT_TOWN && t != CT_PAVED) {
            if (a < (int)((bd_rand() & 0x7fffffff) % r))
                c->type = CT_SCORCHED;
            else
                c->type = c->height == 0;
        }
    }
}

// 0x4072e0  plan a mound: raise newHeight to the top of the ball, by 2a under it
static void PlanMound(Cell* c, int a)
{
    int h = c->newHeight;
    if (h < s_nAreaBase - a)
        h += a * 2;
    else if (h < a + s_nAreaBase)
        h = a + s_nAreaBase;
    SetHeight(&c->newHeight, h);
}

// 0x407330
static void MakeMound(Cell* c, int a)
{
    c->height = c->newHeight;
    c->type = CT_LAND;
    c->drawHeight = (BYTE)((int)(g_nTiltZ * c->newHeight) >> 10);
}

// 0x407360  a blast lands: log it and plan its crater
void PlanBlast(Shot* s)
{
    LogBlast(s);
    int x = s->pos.x, y = s->pos.y;
    s_nAreaOwner = s->owner;
    s_nAreaRadius = g_pWeapon[s->weapon]->Radius();
    s_nAreaBase = s->pos.z / CELL_UNITS;
    BlastArea(x / 5, y / 5, s_nAreaRadius, PlanCrater);
}

// 0x4073f0
void EmpBlast(Shot* s)
{
    int x = s->pos.x, y = s->pos.y;
    s_nAreaOwner = s->owner;
    s_nAreaRadius = g_pWeapon[s->weapon]->Radius();
    s_nAreaBase = s->pos.z / CELL_UNITS;
    BlastArea(x / 5, y / 5, s_nAreaRadius, EmpCell);
}

// 0x407470  the blast bursts
void CraterBlast(Shot* s)
{
    int x = s->pos.x, y = s->pos.y;
    s_nAreaOwner = s->owner;
    s_nAreaRadius = g_pWeapon[s->weapon]->Radius();
    s_nAreaBase = s->pos.z / CELL_UNITS;
    BlastArea(x / 5, y / 5, s_nAreaRadius, MakeCrater);
}

// 0x4074f0  QUIRK: earth is logged here and in PlanMoundBlast, so it adds radiation twice and
// a joining player raises its mound twice.
void MoundBlast(Shot* s)
{
    LogBlast(s);
    int x = s->pos.x, y = s->pos.y;
    s_nAreaOwner = s->owner;
    s_nAreaRadius = g_pWeapon[s->weapon]->Radius();
    s_nAreaBase = s->pos.z / CELL_UNITS;
    BlastArea(x / 5, y / 5, s_nAreaRadius, MakeMound);
}

// 0x407580  earth lands: from the shot or the ground under it, whichever is higher
void PlanMoundBlast(Shot* s)
{
    LogBlast(s);
    int x = s->pos.x, y = s->pos.y;
    s_nAreaOwner = s->owner;
    s_nAreaRadius = g_pWeapon[s->weapon]->Radius();
    int g = CellAt(s->pos.x, s->pos.y).newHeight;
    s_nAreaBase = s->pos.z / CELL_UNITS;
    if (s->pos.z / CELL_UNITS < g)
        s_nAreaBase = g;
    BlastArea(x / 5, y / 5, s_nAreaRadius, PlanMound);
}

// 0x407660  a landmine lands: it becomes a Mine object
void MakeMine(Shot* s)
{
    int x = s->pos.x, y = s->pos.y;
    AddObject(new Mine(x / CELL_UNITS, y / CELL_UNITS, s->owner, s->weapon));
    delete s;
    g_nBattleDirty |= DIRTY_TANKS;
}

// 0x407720  a mine is hit: a blast of its weapon where it lies
void MineBlast(Mine* m)
{
    Shot* s = new Shot(m, m->weapon, m->owner);
    AddShot(s);
    s->state = SS_GROWING;
    s->age = 4;
    PlanBlast(s);
}

// 0x4077a0  PlanCrater and MakeCrater in one
static void ReplayCrater(Cell* c, int a)
{
    int h = c->newHeight;
    int t = a + s_nAreaBase;
    if (t < h) {
        if (a * 2 <= t)
            t = a * 2;
        h -= t;
    } else if (s_nAreaBase - a < h) {
        h = s_nAreaBase - a;
    }
    if (h < 0)
        h = 0;
    else if (h > 0x7f)
        h = 0x7f;
    SetHeight(&c->newHeight, h);
    c->height = c->newHeight;
    c->drawHeight = (BYTE)((int)(g_nTiltZ * c->newHeight) >> 10);
    if ((int)((bd_rand() & 0x7fffffff) % s_nAreaRadius) > a)
        c->type = CT_SCORCHED;
    else if (c->height != 0)
        c->type = CT_LAND;
    else
        c->type = CT_WATER;
}

// 0x407850  PlanMound and MakeMound in one. QUIRK: unlike PlanMound it can lower a cell (to
// the top of the ball) when the cell is already higher.
static void ReplayMound(Cell* c, int a)
{
    int h = c->newHeight;
    int v = h + a * 2;
    if (s_nAreaBase <= h + a)
        v = a + s_nAreaBase;
    SetHeight(&c->newHeight, v);
    c->height = c->newHeight;
    c->drawHeight = (BYTE)((int)(g_nTiltZ * c->newHeight) >> 10);
    c->type = CT_LAND;
}

// 0x4078b0  the log again, for a player who joins a network game (after BuildDamage)
void ReplayDamage(void)
{
    Trace(s_szBuildDamage);
    for (int i = 0; i < g_nBlasts; i++) {
        BlastLog* b = &g_Blasts[i];
        s_nAreaBase = b->z / 4;
        s_nAreaRadius = b->radius;
        if (b->type == WT_BLAST)
            BlastArea(b->x, b->y, s_nAreaRadius, ReplayCrater);
        else if (b->type == WT_EARTH)
            BlastArea(b->x, b->y, s_nAreaRadius, ReplayMound);
    }
    MakeShading();
}
