// ai.cpp - the computer players (original 0x40a860-0x40baef). See ai.h.
//
// Brains (g_nBrains 0-4: Mouse, Cat, Pig, Human, Computer) weigh most choices: how often a
// computer takes its best option instead of a random one, how hard it searches when aiming, and
// how readily it calls a truce or jumps.

#include "blast.h"

#define NO_WEAPON   49              // Truce Sparkler: what a computer fires when it has nothing

// 0x452720  draws before AiPickTarget settles, by g_nTeams (Comp++, Comp, Even, Human, Human++):
// it stops at the [g_nTeams]th computer or the [4 - g_nTeams]th human drawn. (2.03 kept these
// as shorts; the values are the same.)
static const int s_nTeamOdds[5] = { 1, 1, 1, 3, 10 };

// 0x40a860  fill armour, shields, chips and coolant from the supplies it carries, the biggest
// first, while one more would not overfill the stat
void AiUseSupplies(Tank* t)
{
    for (int kind = 0; kind < 4; kind++) {
        int need = t->loadout->max[kind] - t->loadout->Stat(kind);
        int i;
        for (i = NUM_SUPPLIES - 1; i >= 0; i--)
            if (t->loadout->supplies[i] != 0 && g_pSupply[i]->kind == kind)
                break;
        for (; i >= 0; i--) {
            if (g_pSupply[i]->kind != kind)
                break;
            int v = g_pSupply[i]->value;
            while (v < need && t->loadout->supplies[i] > 0) {
                NetUseSupply(t->index, i);
                need -= v;
            }
        }
    }
}

// 0x40a960  draw random objects off the battlefield until enough computers or enough humans have
// come up (s_nTeamOdds); the last one drawn is the target. Itself when it is the last standing.
// 2.04 rewrote this: 2.03 drew only tanks. Now a decoy counts as its owner's tank (so the computer
// shoots at the decoy, not at the tank behind it) and a supply crate counts against both limits
// at once, so a crate drawn early is often the target. Any other object is drawn again.
Object* AiPickTarget(Tank* t)
{
    if (g_nTanks - g_Round.dead < 2)
        return t;
    int vsComputer = s_nTeamOdds[g_nTeams];
    int vsHuman = s_nTeamOdds[4 - g_nTeams];
    int n = CountObjects();
    Object* o = (Object*)(INT_PTR)n;        // QUIRK: the original's register starts as the count;
                                            // never returned that way, both limits start above 0
    while (vsComputer > 0 && vsHuman > 0) {
        o = NthObject((bd_rand() & 0x7fffffff) % n);
        if (o == t)
            continue;
        int type = o->Type();
        if (type == OT_CRATE) {
            vsHuman--;
            vsComputer--;
            continue;
        }
        Tank* p;
        if (type == OT_DECOY)
            p = GetTank(((Decoy*)o)->owner);
        else if (type == OT_TANK)
            p = (Tank*)o;
        else
            continue;
        if (p == t || !(p->flags & TANK_ALIVE))
            continue;
        if (!(p->flags & TANK_HUMAN))
            vsComputer--;
        else
            vsHuman--;
    }
    return o;
}

// 0x40aa40  the first weapon it has any of (after firing its last of one)
void AiPickWeapon(Tank* t)
{
    int* n = t->loadout->weapons;
    for (int i = 0; i < NUM_STOCK; i++, n++) {
        if (*n != 0) {
            t->aim->_14 = i;
            return;
        }
    }
    t->aim->_14 = NO_WEAPON;
}

// 0x40aa70  the weapon for the plan: a Truce Sparkler for a truce; a jumper to jump (brains in
// four); else at a target: a random weapon (the less brains, the likelier), napalm into a valley,
// the biggest blast into a crowd, or the best one.
// 2.04: the target can be a crate (the biggest blast, and no jump) or a decoy (judged as its
// owner's tank). Any other kind of object leaves the Truce Sparkler.
void AiChooseWeapon(Tank* t, Object* o)
{
    t->aim->_14 = NO_WEAPON;
    if (g_nAiMode == 1)
        return;
    Tank* target;
    int type = o->Type();
    if (type == OT_CRATE) {
        t->aim->_14 = AiBiggestBlast(t);
        return;
    }
    if (type == OT_DECOY)
        target = GetTank(((Decoy*)o)->owner);
    else if (type == OT_TANK)
        target = (Tank*)o;
    else
        return;
    if (g_nAiMode == 2 && (int)(bd_rand() & 3) <= g_nBrains) {
        int w = AiRandomJumper(t);
        if (w != NO_WEAPON) {
            t->aim->_14 = w;
            return;
        }
    }
    if (target == t)
        return;
    if (g_nBrains <= (int)(bd_rand() & 3)) {
        t->aim->_14 = AiRandomOther(t);
        return;
    }
    if (AiInValley(target)) {
        t->aim->_14 = AiBestNapalm(t);
        return;
    }
    if (AiCrowded(target)) {
        t->aim->_14 = AiBiggestBlast(t);
        return;
    }
    t->aim->_14 = AiBestWeapon(t);
}

// 0x40aba0  a random weapon it has that carries a jumper
int AiRandomJumper(Tank* t)
{
    unsigned r = bd_rand();
    for (int i = 0; i < NUM_STOCK; i++) {
        int w = (int)(i + (r & 0x7fffffff) % NUM_STOCK) % NUM_STOCK;
        if (t->loadout->weapons[w] > 0 && g_pWeapon[w]->UsesType(WT_JUMPER))
            return w;
    }
    return NO_WEAPON;
}

// 0x40ac00  a random weapon it has that carries no jumper
int AiRandomOther(Tank* t)
{
    unsigned r = bd_rand();
    for (int i = 0; i < NUM_STOCK; i++) {
        int w = (int)(i + (r & 0x7fffffff) % NUM_STOCK) % NUM_STOCK;
        if (t->loadout->weapons[w] > 0 && !g_pWeapon[w]->UsesType(WT_JUMPER))
            return w;
    }
    return NO_WEAPON;
}

// 0x40ac60  the blast, EMP or earth weapon with the most (shots + crit) x (EMP + damage) x
// reach, where reach is its speed plus the tank's full power, halved when short, at most 100
int AiBestWeapon(Tank* t)
{
    int pick = NO_WEAPON;
    int best = 0;
    for (int i = 0; i < NUM_STOCK; i++) {
        if (t->loadout->weapons[i] <= 0)
            continue;
        Weapon* w = g_pWeapon[i];
        if (!w->UsesType(WT_BLAST) && !w->UsesType(WT_EMP) && !w->UsesType(WT_EARTH))
            continue;
        int reach = w->speed + t->aim->maxPower;
        if (reach < (g_nBrains + 3) * 10)
            reach /= 2;
        if (reach > 100)
            reach = 100;
        int emp = w->Emp();
        int dmg = w->Damage();
        int shots = w->Shots();
        int crit = w->Crit();
        int score = (shots + crit) * (emp + dmg) * reach;
        if (best < score) {
            best = score;
            pick = i;
        }
    }
    return pick;
}

// 0x40ad50  the same for napalm weapons; the best other weapon if it has none
int AiBestNapalm(Tank* t)
{
    int pick = NO_WEAPON;
    int best = 0;
    for (int i = 0; i < NUM_STOCK; i++) {
        if (t->loadout->weapons[i] <= 0)
            continue;
        Weapon* w = g_pWeapon[i];
        if (!w->UsesType(WT_NAPALM))
            continue;
        int reach = w->speed + t->aim->maxPower;
        if (reach < (g_nBrains + 3) * 10)
            reach /= 2;
        if (reach > 100)
            reach = 100;
        int emp = w->Emp();
        int dmg = w->Damage();
        int crit = w->Crit();
        int shots = w->Shots();
        int score = (crit + shots) * (emp + dmg) * reach;
        if (best < score) {
            best = score;
            pick = i;
        }
    }
    if (pick == NO_WEAPON)
        return AiBestWeapon(t);
    return pick;
}

// 0x40ae30  the blast, EMP or earth weapon with the biggest radius (the last of equals); also a
// dying tank's last shot
int AiBiggestBlast(Tank* t)
{
    int best = 0;
    int pick = NO_WEAPON;
    for (int i = 0; i < NUM_STOCK; i++) {
        if (t->loadout->weapons[i] <= 0)
            continue;
        Weapon* w = g_pWeapon[i];
        if (!w->UsesType(WT_BLAST) && !w->UsesType(WT_EMP) && !w->UsesType(WT_EARTH))
            continue;
        if (best <= w->Radius()) {
            best = w->Radius();
            pick = i;
        }
    }
    return pick;
}

// 0x40aeb0  a jump: try 2 + brains * 2 random shots (tilt 0-90, the two halves added, any angle,
// any power up to the armour-scaled maximum) and keep the one that lands highest, no lower than
// the tank stands. Straight up at full power if none does.
void AiAimJump(Tank* t)
{
    Shot s;
    int power = (int)((t->loadout->Stat(0) + 1) * 90) / (t->loadout->cap[0] + 1);
    int best = t->z / CELL_UNITS;
    t->aim->tilt = 90;
    Aim* aim = t->aim;
    unsigned a = (bd_rand() & 0x7fffffff) % 360;
    if (a < 360)
        aim->angle = a;
    t->aim->SetPower(power, power);
    for (int n = g_nBrains * 2 + 2; n > 0; n--) {
        unsigned r1 = bd_rand();
        unsigned r2 = bd_rand();
        unsigned tilt = (r2 & 0x7fffffff) % 46 + (r1 & 0x7fffffff) % 46;
        unsigned angle = (bd_rand() & 0x7fffffff) % 360;
        int pw = (int)((bd_rand() & 0x7fffffff) % (unsigned)(power + 1));
        s.LaunchFrom(t, pw, tilt, angle);
        if (AiFly(&s)) {
            int h = g_Map[s.pos.x / CELL_UNITS][s.pos.y / CELL_UNITS].height;
            if (best <= h) {
                if (tilt < 91)
                    t->aim->tilt = tilt;
                t->aim->SetPower(power, pw);
                best = h;
                if (angle < 360)
                    t->aim->angle = angle;
            }
        }
    }
}

// 0x40b0d0  aim at a tank: face it, then walk the (tilt, power) plane with test shots, keeping
// the one that lands nearest. From tilt 0 at full power it drops the power while the misses
// shrink and raises the tilt when they grow (each turn of the trend flips which); from tilt 45
// up it raises the power instead. Multi Launch weapons only search the low half.
void AiAimAt(Tank* t, Object* target)
{
    Shot s;
    int maxp = (int)((t->loadout->Stat(0) + 1) * 90) / (t->loadout->cap[0] + 1);
    int tx = target->x / CELL_UNITS;
    int ty = target->y / CELL_UNITS;
    int tz = target->z / CELL_UNITS;
    int angle = Angle(ty - t->y / CELL_UNITS, t->x / CELL_UNITS - tx);
    int bestD = 0x30000;
    int bestTilt = -1;
#ifdef BD_ORIGINAL
    int bestPow;                            // QUIRK: never set if the first test shot is lost
#else
    int bestPow = maxp;                     // WIN11: defined instead of stack garbage
#endif
    int lastD = 0x30000;
    bool raise = true;
    int tilt = 0;
    int type = g_pWeapon[t->aim->_14]->type;
    int pw = maxp;
    do {
        s.LaunchFrom(t, pw, tilt, angle);
        if (!AiFly(&s))
            break;
        int dy = s.pos.y / CELL_UNITS - ty;
        int dx = s.pos.x / CELL_UNITS - tx;
        int dz = g_Map[s.pos.x / CELL_UNITS][s.pos.y / CELL_UNITS].height - tz;
        int d = dx * dx + dy * dy + dz * dz;
        if (d < bestD) {
            bestTilt = tilt;
            bestPow = pw;
            bestD = d;
        }
        if (lastD < d)
            raise = !raise;
        if (raise || pw < 1)
            tilt++;
        else
            pw--;
        lastD = d;
    } while (tilt < 46);
    if (type != WT_MULTILAUNCH) {
        tilt = 45;
        do {
            s.LaunchFrom(t, pw, tilt, angle);
            if (!AiFly(&s))
                break;
            int dy = s.pos.y / CELL_UNITS - ty;
            int dx = s.pos.x / CELL_UNITS - tx;
            int dz = g_Map[s.pos.x / CELL_UNITS][s.pos.y / CELL_UNITS].height - tz;
            int d = dx * dx + dy * dy + dz * dz;
            if (d < bestD) {
                bestTilt = tilt;
                bestPow = pw;
                bestD = d;
            }
            if (lastD < d)
                raise = !raise;
            if (raise || maxp <= pw)
                tilt++;
            else
                pw++;
            lastD = d;
        } while (tilt < 91);
    }
    if (bestTilt < 0)
        bestTilt = 45;
    if (bestTilt >= 0 && bestTilt < 91)
        t->aim->tilt = bestTilt;
    if (angle >= 0 && angle < 360)
        t->aim->angle = angle;
    t->aim->SetPower(bestPow, maxp);
}

// 0x40b4a0  fly a test shot (no wind, no defences, nothing hit) until it comes down. False if
// it leaves a Void map. QUIRK: on a Rock map it counts as landed where it hit the wall, without
// moving there; on the other edges it wraps or bounces as a real shot would.
bool AiFly(Shot* s)
{
    for (;;) {
        int oldz = s->pos.z;
        int nx = s->pos.x + s->vel.x;
        int ny = s->pos.y + s->vel.y;
        int cx = nx / CELL_UNITS;
        int cy = ny / CELL_UNITS;
        s->pos.z = oldz + s->vel.z;
        s->vel.z -= g_nGravity;
        bool out = cx < 0 || cx > MAP_SIZE - 1 || cy < 0 || cy > MAP_SIZE - 1;
        if (out || g_Map[cx][cy].outside) {
            switch (g_Round.mapStyle) {
            case 0:
                return false;
            case 1:
                return true;
            case 2:
                WrapShot(s);
                continue;
            case 3:
                BounceShot(s);
                continue;
            }
        } else {
            s->pos.x = nx;
            s->pos.y = ny;
        }
        int g = g_Map[s->pos.x / CELL_UNITS][s->pos.y / CELL_UNITS].newHeight * CELL_UNITS;
        if (s->pos.z < g) {
            if (g <= oldz)
                s->pos.z = g;
            else
                s->pos.z = oldz;
            return true;
        }
    }
}

// 0x40b600  call a truce (fire a Truce Sparkler straight up)? Near the radiation limit (by
// brains); when no human is left and the round has run 8 turns a tank; when most living tanks
// and at least every human have; when the last tank in the queue did and dealt less damage
// than this one; when there is too little to fight with; or when someone else has dealt more.
// QUIRK: "too little to fight with" sums damage and EMP over the whole weapon table, not over
// the tank's weapons, so it never changes; and the last test reads the damage of the last tank
// the loop fetched, not this one's.
bool AiWantsPeace(Tank* t)
{
    if (g_nRadLimit - g_Round.radiation <= 50 && (int)(bd_rand() & 3) <= g_nBrains)
        return true;
    int alive = 0, humans = 0, peace = 0, peaceHumans = 0;
    Tank* p;
    for (int i = 0; i < g_nTanks; i++) {
        p = GetTank(i);
        if (p->flags & TANK_ALIVE) {
            alive++;
            if (p->flags & TANK_HUMAN)
                humans++;
            if ((p->flags & TANK_PEACE) && (peace++, (p->flags & TANK_HUMAN)))
                peaceHumans++;
        }
    }
    if (humans == 0 && g_nTanks * 8 < g_Turns.turn)
        return true;
    if (alive * 3 < peace * 5 && g_nHumans <= peaceHumans)
        return true;
    Tank* last = GetTank(g_Turns.LastTank());
    if (last != NULL && last != t && (last->flags & TANK_PEACE) && last->damage < t->damage)
        return true;
    int sum = 0;
    for (int i = 0; i < NUM_STOCK; i++) {
        Weapon* w = g_pWeapon[i];
        int dmg = w->Damage();
        int emp = w->Emp();
        sum = emp + sum + dmg;
    }
    int e = (4 - g_nBrains) * (4 - g_nBrains);
    if (sum < e * 25)
        return true;
    int most = 0;
    for (int i = 0; i < g_nTanks; i++) {
        p = GetTank(i);
        if ((p->flags & TANK_ALIVE) && most < p->damage)
            most = p->damage;
    }
    return p->damage + sum < most;
}

// 0x40b7a0  jump? When buried, in a valley deeper than (5 - brains) * 4, or crowded
bool AiWantsJump(Tank* t)
{
    if (t->flags & TANK_BURIED)
        return true;
    if (5 - g_nBrains < AiValley(t) / 4)
        return true;
    return 5 - g_nBrains < AiCrowd(t);
}

// 0x40b800  the target sits in a valley (napalm will pool there); not when buried
bool AiInValley(Tank* t)
{
    if (t->flags & TANK_BURIED)
        return false;
    return 5 - g_nBrains < AiValley(t) / 4;
}

// 0x40b840  the target has others close by
bool AiCrowded(Tank* t)
{
    return 5 - g_nBrains < AiCrowd(t);
}

// 0x40b870
int AiValley(Tank* t)
{
    return ValleyDepth(t->x / CELL_UNITS, t->y / CELL_UNITS);
}

// 0x40b8b0  how far the ground rises around a cell: on each of six rings (2-7 cells out), the
// lowest of eight points round it, less the cell's height; the most of those
int ValleyDepth(int x, int y)
{
    int dx[8] = { 0, 2, 3, 2, 0, -2, -3, -2 };
    int dy[8] = { -3, -2, 0, 2, 3, 2, 0, -2 };
    int deepest = 0;
    for (int r = 2; r < 8; r++) {
        unsigned low = 0x80;
        for (int k = 0; k < 8; k++) {
            int cx = dx[k] * r + x;
            if (cx < 0 || cx >= MAP_SIZE)
                continue;
            int cy = dy[k] * r + y;
            if (cy < 0 || cy >= MAP_SIZE || g_Map[cx][cy].outside)
                continue;
            if (g_Map[cx][cy].height < low)
                low = g_Map[cx][cy].height;
        }
        int d = (int)(low - g_Map[x][y].height);
        if (deepest < d)
            deepest = d;
    }
    Trace(">>>ValleyTest=%d", deepest);
    return deepest;
}

// 0x40b9c0
int AiCrowd(Tank* t)
{
    return Neighbours(t->x / CELL_UNITS, t->y / CELL_UNITS, t->z / CELL_UNITS, t);
}

// 0x40ba10  objects near a point, in cells: 2 for each within 20, 1 for each within 40
int Neighbours(int x, int y, int z, Tank* self)
{
    int n = 0;
    for (int i = 0; i < NUM_OBJECTS; i++) {
        Object* o = GetObject(i);
        if (o == NULL || o == self)
            continue;
        int dx = x - o->x / CELL_UNITS;
        int dy = y - o->y / CELL_UNITS;
        int dz = z - o->z / CELL_UNITS;
        int d = dx * dx + dy * dy + dz * dz;
        if (d < 400)
            n++;
        if (d < 1600)
            n++;
    }
    Trace(">>>ProxTest=%d", n);
    return n;
}
