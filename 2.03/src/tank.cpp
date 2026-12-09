// tank.cpp - the Tank class (0x40c7d0-0x40d79f).
//
// The battle side (0x40c7d0-0x40cf3f) comes first, then the shop side.
//
// A tank buys from the store's stock (g_Loadout): a weapon or supply count there is how many
// the store has. A negative count in a tank's own loadout means "unlimited" and never changes.

#include "blast.h"
#include "sound.h"

// Bunker improvements: points bought at a time (0x44c368) and price per point (0x44c380)
static const int s_nStatStep[NUM_STATS]  = { 5, 5, 5, 5, 10, 1 };
static const int s_nStatPrice[NUM_STATS] = { 10, 5, 6, 4, 3, 100 };

// Clamp below at 0, as the original does with ((x < 0) - 1) & x
static inline int NotNegative(int n) { return n < 0 ? 0 : n; }

// 0x40c7d0
Tank::Tank(void) : Object(0, 0)
{
    memset(name, 0, (BYTE*)&aim - (BYTE*)name);
    aim = new Aim;
    loadout = new Loadout;
    extra = NULL;
}

// 0x40c8c0 (0x40c8a0 is the deleting destructor)
Tank::~Tank()
{
    delete aim;
    delete loadout;
    if (extra != NULL)
        operator delete(extra);
}

// 0x40d790
int Tank::Type(void) { return OT_TANK; }

// 0x40c950  the screen point is within 10 pixels of the tank (Decoy shares it)
bool Tank::HitTest(int px, int py)
{
    int sx = ScreenX(), sy = ScreenY();
    return sx - 10 < px && px < sx + 10 && sy - 10 < py && py < sy + 10;
}

// 0x40c9f0
bool Tank::DrawGround(void) { return false; }

// 0x410380
bool Tank::DrawLines(HDC) { return false; }

// Damage pips over a tank: three when structure is under a quarter, none from three quarters.
static void DrawPips(Loadout* lo, int sx, int sy, int depth)
{
    switch (lo->Stat(0) * 4 / (lo->cap[0] + 1)) {
    case 0: DrawPip(sx - 4, sy - 2, depth);     // falls through
    case 1: DrawPip(sx + 4, sy - 2, depth);     // falls through
    case 2: DrawPip(sx, sy - 5, depth);
    }
}

// 0x40ca00  body, turret, damage pips and, on its turn, the marker
bool Tank::Draw(void)
{
    int active = ActiveTank();
    Cell& c = CellAt(x, y);
    int sx = c.sx;
    int sy = ScreenY();
    int depth = c.depth;
    if (!(flags & TANK_ALIVE) || (flags & TANK_HIDDEN))
        return false;
    if (!(flags & TANK_BURIED))
        DrawTankBody(g_ddsdWorld, sx, sy, depth, index);
    else
        sy = c.sy - c.drawHeight;
    DrawShield(sx, sy, depth, index);
    DrawPips(loadout, sx, sy, depth);
    if (index == active)
        DrawTurnMarker(sx, sy, depth);
    return false;
}

// 0x40cb80  uses one of supply i if the stat it fills is below its maximum
bool Tank::UseSupply(int i)
{
    if (!(flags & TANK_ALIVE) || loadout->supplies[i] <= 0)
        return false;
    Supply* s = g_pSupply[i];
    int kind = s->kind;
    if (loadout->Stat(kind) >= loadout->max[kind])
        return false;
    loadout->SetCur(kind, loadout->cur[kind] + s->value);
    loadout->supplies[i] = NotNegative(loadout->supplies[i] - 1);
    if (IsLocal()) {
        g_sndUI[3 + kind]->Play(g_nSoundLevel, false);
        g_nBattleDirty |= DIRTY_SUPPLIES;
        return true;
    }
    g_sndUI[3 + kind]->Play(g_nSoundLevel / 4, false);
    if (g_nPanelMode == 1)
        g_nBattleDirty |= 0x100;
    return true;
}

// 0x40cc90  its turn starts ("fixFireState")
void Tank::StartTurn(void)
{
    Trace("fixFireState");
    flags &= ~TANK_PEACE;
    aim->_18 = 1;
    aim->_00 = GetTickCount() + (bd_rand() & 0x7fffffff);
    aim->maxPower = NotNegative(loadout->cur[2]);
    NetSendFire(index);
    TankSpeaks(this);
}

// 0x40cd10  ready for the next turn: devices 0x1c-0x1e repair 5, 10 and 15 points of every stat.
void Tank::NewTurn(bool peace)
{
    ApplyUpgradeFlags();
    if (g_bHost)
        g_Round.streak = peace ? g_Round.streak + 1 : 0;
    if (peace)
        flags |= TANK_PEACE;
    flags &= ~TANK_HIDDEN;
    for (int u = 0x1c, n = 5; u <= 0x1e; u++, n += 5)
        if (loadout->upgrades[u])
            for (int i = 0; i < 4; i++)
                loadout->SetCur(i, loadout->cur[i] + n);
}

// 0x40cdd0
void Tank::Die(void)
{
    Trace("<<<KILL TANK>>>");
    flags &= ~(TANK_ALIVE | TANK_DYING);
    if (g_bHost) {
        g_Round.dead++;
        g_Round.radiation += 50;
    }
    if (index == g_nLocalTank)
        ShowBanner(false);
    g_nBattleDirty |= DIRTY_TANKS;
    for (int i = 0; i < 4; i++) {
        loadout->SetCur(i, 0);
        loadout->SetMax(i, 0);
    }
    if (g_bNetGame)
        AddObject(new Wreck(x / CELL_UNITS, y / CELL_UNITS, index));
    for (int i = 0; i < g_nTanks; i++) {
        Tank* t = GetTank(i);
        if ((t->flags & TANK_HUMAN) && (t->flags & TANK_ALIVE))
            return;
    }
    // no person left: the round ends sooner
    g_nGameSpeed = g_bNetGame ? 4 : 10;
}

// 0x40cf40  buy up to n of weapon i; returns how many were bought
int Tank::BuyWeapon(int i, int n)
{
    if (g_pWeapon[i]->type == WT_NONE || i < 0 || i >= NUM_STOCK || n <= 0)
        return 0;
    int room = loadout->cap[4] - loadout->ItemCount();
    if (room < n)
        n = room;
    int stock = g_Loadout.weapons[i] - loadout->weapons[i];
    if (stock < n)
        n = stock;
    int price = g_pWeapon[i]->price;
    if (price * n > cash) {
        n = cash / price;
        if (n <= 0)
            return 0;
    }
    cash -= price * n;
    if (loadout->weapons[i] >= 0)
        loadout->weapons[i] = NotNegative(loadout->weapons[i] + n);
    return n;
}

// 0x40d020
void Tank::SellWeapon(int i, int n)
{
    if (i < 0 || i >= NUM_STOCK || n <= 0)
        return;
    if (loadout->weapons[i] < n)
        n = loadout->weapons[i];
    if (n <= 0)
        return;
    cash += g_pWeapon[i]->price * n;
    if (loadout->weapons[i] >= 0)
        loadout->weapons[i] = NotNegative(loadout->weapons[i] - n);
}

// 0x40d090  buy up to n of supply i; returns how many were bought
int Tank::BuySupply(int i, int n)
{
    if (i < 0 || i >= NUM_SUPPLIES || n <= 0)
        return 0;
    int room = loadout->cap[4] - loadout->ItemCount();
    if (room < n)
        n = room;
    int stock = g_Loadout.supplies[i] - loadout->supplies[i];
    if (stock < n)
        n = stock;
    int price = g_pSupply[i]->Price();
    if (price * n > cash)
        n = cash / price;
    if (n <= 0)
        return 0;
    cash -= price * n;
    loadout->supplies[i] = NotNegative(loadout->supplies[i] + n);
    return n;
}

// 0x40d150
void Tank::SellSupply(int i, int n)
{
    if (i < 0 || i >= NUM_SUPPLIES)
        return;
    if (loadout->supplies[i] < n)
        n = loadout->supplies[i];
    if (n <= 0)
        return;
    cash += g_pSupply[i]->Price() * n;
    loadout->supplies[i] = NotNegative(loadout->supplies[i] - n);
}

// 0x40d1c0  a device: needs the prestige, a free device slot and the cash
bool Tank::BuyUpgrade(int i)
{
    if (i < 0 || i >= NUM_UPGRADES || loadout->upgrades[i])
        return false;
    if (prestige < g_pUpgrade[i]->prestige)
        return false;
    if (loadout->UpgradeCount() >= loadout->cap[5])
        return false;
    if (cash < g_pUpgrade[i]->cost)
        return false;
    cash -= g_pUpgrade[i]->cost;
    loadout->upgrades[i] = 1;
    return true;
}

// 0x40d240
void Tank::SellUpgrade(int i)
{
    if (i < 0 || i >= NUM_UPGRADES || !loadout->upgrades[i])
        return;
    cash += g_pUpgrade[i]->cost;
    loadout->upgrades[i] = 0;
}

// 0x40d290  a bunker improvement: one step more of stat i
bool Tank::BuyStat(int i)
{
    if (i < 0 || i >= NUM_STATS || loadout->cap[i] >= 990)
        return false;
    int cost = StatCost(i);
    if (cost > cash)
        return false;
    cash -= cost;
    loadout->SetCap(i, loadout->cap[i] + s_nStatStep[i]);
    return true;
}

// 0x40d300  sells one step, never below the starting value
void Tank::SellStat(int i)
{
    if (i < 0 || i >= NUM_STATS || loadout->cap[i] < g_nStatInit[i] + s_nStatStep[i])
        return;
    cash += StatRefund(i);
    loadout->SetCap(i, loadout->cap[i] - s_nStatStep[i]);
}

// 0x40d370
int Tank::StatCost(int i)
{
    return (loadout->cap[i] + s_nStatStep[i]) * s_nStatPrice[i];
}

// 0x40d3a0
int Tank::StatRefund(int i)
{
    return (loadout->cap[i] - s_nStatStep[i]) * s_nStatPrice[i];
}

// 0x40d3d0  10 points of prestige
bool Tank::BuyPrestige(void)
{
    int cost = PrestigeCost();
    if (cash < cost)
        return false;
    cash -= cost;
    prestige += 10;
    return true;
}

// 0x40d400
void Tank::SellPrestige(void)
{
    if (prestige < 10)
        return;
    cash += PrestigeRefund();
    prestige -= 10;
}

// 0x40d430
int Tank::PrestigeCost(void)
{
    return (prestige + 10) * 50;
}

// 0x40d440
int Tank::PrestigeRefund(void)
{
    return NotNegative((prestige - 10) * 50);
}

// 0x40d460  devices 6-8 switch on tank flags
void Tank::ApplyUpgradeFlags(void)
{
    if (loadout->upgrades[6]) flags |= TANK_UPG6;
    if (loadout->upgrades[7]) flags |= TANK_UPG7;
    if (loadout->upgrades[8]) flags |= TANK_UPG8;
}

// 0x40d4a0  percent of the damage a weapon type does to this tank, after the protection devices:
// devices 16-18 against blast, earth and landmines, 19-21 against EMP, 22-24 against napalm.
// The first of a set takes 10%, the second 15%, the third 25%.
int Tank::DamagePercent(int nType)
{
    int n = 100;
    int d;
    switch (nType) {
    case WT_BLAST: case WT_EARTH: case WT_LANDMINE: d = 16; break;
    case WT_EMP:    d = 19; break;
    case WT_NAPALM: d = 22; break;
    default: return n;
    }
    if (loadout->upgrades[d])     n = 90;
    if (loadout->upgrades[d + 1]) n -= 15;
    if (loadout->upgrades[d + 2]) n -= 25;
    return n;
}

// 0x40d570  is this tank played at this computer?
bool Tank::IsLocal(void)
{
    if (!g_bNetGame)
        return (flags & TANK_HUMAN) != 0;
    return index == g_nLocalTank;
}

// In a shareware network game the bunker improvements cannot be bought (see the store)
static bool NoStats(void)
{
    return g_bNetGame && !g_bNetRegistered;
}

// 0x40d590  "completely random" auto-shop: 500 random purchases
void Tank::AutoShopRandom(void)
{
    bool bNoStats = NoStats();
    for (int i = 500; i; i--) {
        switch ((bd_rand() & 0x7fffffff) % 12) {
        default:                       BuyRandomWeapon(this); break;
        case 5: case 6: case 7: case 8: BuyRandomSupply(this); break;
        case 9: case 10:
            if (!bNoStats)
                BuyRandomStat(this);
            break;
        case 11:                       MaybeBuyPrestige(this, 5); break;
        }
    }
}

// 0x40d630  "conservative, distributed": a quarter on improvements, a third on prestige, supplies, then weapons
void Tank::AutoShopConservative(void)
{
    bool bNoStats = NoStats();
    if (!bNoStats)
        BuyStats(this, cash / 4);
    BuyPrestigeUpTo(this, cash / 3);
    BuyBestSupplies(this);
    BuyWeapons(this, cash);
}

// 0x40d6a0  "mostly weapons, targetting and offensive": a quarter on prestige, a third on weapons, one supply, then improvements
void Tank::AutoShopOffensive(void)
{
    bool bNoStats = NoStats();
    BuyPrestigeUpTo(this, cash / 4);
    BuyWeapons(this, cash / 3);
    BuyRandomSupply(this);
    if (!bNoStats)
        BuyRandomStats(this, cash);
}

// 0x40d710  "structure, shields and defensive": a third on improvements, a quarter on prestige, random weapons, supplies
void Tank::AutoShopDefensive(void)
{
    bool bNoStats = NoStats();
    if (!bNoStats)
        BuyStats(this, cash / 3);
    BuyPrestigeUpTo(this, cash / 4);
    BuyRandomWeapons(this, cash / 3);
    BuyBestSupplies(this);
}

// 0x40d790: a vtable slot that returns 0 (with the objects module)
