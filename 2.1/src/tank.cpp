// tank.cpp - the Tank class (0x40cfe0-0x40deef).
//
// The battle side (0x40cfe0-0x40d68f) comes first, then the shop side.
//
// A tank buys from the store's stock (g_Loadout): a weapon or supply count there is how many
// the store has. A negative count in a tank's own loadout means "unlimited" and never changes.

#include "blast.h"
#include "sound.h"

// Bunker improvements: points bought at a time (0x44d3d8) and price per point (0x44d3f0)
static const int s_nStatStep[NUM_STATS]  = { 5, 5, 5, 5, 10, 1 };
static const int s_nStatPrice[NUM_STATS] = { 10, 5, 6, 4, 3, 100 };

// Clamp below at 0, as the original does with ((x < 0) - 1) & x
static inline int NotNegative(int n) { return n < 0 ? 0 : n; }

// 0x40cfe0
Tank::Tank(void) : Object(0, 0)
{
    memset(name, 0, (BYTE*)&aim - (BYTE*)name);
    aim = new Aim;
    loadout = new Loadout;
    extra = NULL;
}

// 0x40d0d0 (0x40d0b0 is the deleting destructor)
Tank::~Tank()
{
    delete aim;
    delete loadout;
    if (extra != NULL)
        operator delete(extra);
}

// 0x404e50 (a shared 'return 0' in another module; 2.03 had its own copy at the end of this one)
int Tank::Type(void) { return OT_TANK; }

// 0x410500  the screen point is within 10 pixels of the tank (Decoy shares it). This code and
// 0x4105a0/0x410b50 sit in the objects module (identical-code folding).
bool Tank::HitTest(int px, int py)
{
    int sx = ScreenX(), sy = ScreenY();
    return sx - 10 < px && px < sx + 10 && sy - 10 < py && py < sy + 10;
}

// 0x4105a0
bool Tank::DrawGround(void) { return false; }

// 0x410b50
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

// 0x40d160  body, turret, damage pips and, on its turn, the marker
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

// 0x40d2e0  uses one of supply i if the stat it fills is below its maximum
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

// 0x40d3f0  its turn starts ("fixFireState")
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

// 0x40d470  ready for the next turn: devices 0x1c-0x1e repair 5, 10 and 15 points of every stat.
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

// 0x40d530  2.04: the dead count and the radiation go up on every computer. 2.03 counted them on
// the host only, so on a network client both stayed at their start-of-round values.
void Tank::Die(void)
{
    Trace("<<<KILL TANK>>>");
    flags &= ~(TANK_ALIVE | TANK_DYING);
    g_Round.dead++;
    g_Round.radiation += 50;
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

// 0x40d690  buy up to n of weapon i; returns how many were bought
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

// 0x40d770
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

// 0x40d7e0  buy up to n of supply i; returns how many were bought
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

// 0x40d8a0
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

// 0x40d910  a device: needs the prestige, a free device slot and the cash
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

// 0x40d990
void Tank::SellUpgrade(int i)
{
    if (i < 0 || i >= NUM_UPGRADES || !loadout->upgrades[i])
        return;
    cash += g_pUpgrade[i]->cost;
    loadout->upgrades[i] = 0;
}

// 0x40d9e0  a bunker improvement: one step more of stat i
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

// 0x40da50  sells one step, never below the starting value
void Tank::SellStat(int i)
{
    if (i < 0 || i >= NUM_STATS || loadout->cap[i] < g_nStatInit[i] + s_nStatStep[i])
        return;
    cash += StatRefund(i);
    loadout->SetCap(i, loadout->cap[i] - s_nStatStep[i]);
}

// 0x40dac0
int Tank::StatCost(int i)
{
    return (loadout->cap[i] + s_nStatStep[i]) * s_nStatPrice[i];
}

// 0x40daf0
int Tank::StatRefund(int i)
{
    return (loadout->cap[i] - s_nStatStep[i]) * s_nStatPrice[i];
}

// 0x40db20  10 points of prestige
bool Tank::BuyPrestige(void)
{
    int cost = PrestigeCost();
    if (cash < cost)
        return false;
    cash -= cost;
    prestige += 10;
    return true;
}

// 0x40db50
void Tank::SellPrestige(void)
{
    if (prestige < 10)
        return;
    cash += PrestigeRefund();
    prestige -= 10;
}

// 0x40db80  NEW in 2.04: puts $500 in the bank (the store's Deposit button). Needs $500 in cash.
bool Tank::BankDeposit(void)
{
    if (cash < 500)
        return false;
    cash -= 500;
    bank += 500;
    return true;
}

// 0x40dbb0  NEW in 2.04: takes $500 out of the bank, or everything when less is left.
void Tank::BankWithdraw(void)
{
    if (bank < 500) {
        cash += bank;
        bank = 0;
    } else {
        cash += 500;
        bank -= 500;
    }
}

// 0x40dbe0
int Tank::PrestigeCost(void)
{
    return (prestige + 10) * 50;
}

// 0x40dbf0
int Tank::PrestigeRefund(void)
{
    return NotNegative((prestige - 10) * 50);
}

// 0x40dc10  devices 6-8 switch on tank flags
void Tank::ApplyUpgradeFlags(void)
{
    if (loadout->upgrades[6]) flags |= TANK_UPG6;
    if (loadout->upgrades[7]) flags |= TANK_UPG7;
    if (loadout->upgrades[8]) flags |= TANK_UPG8;
}

// 0x40dc50  percent of the damage a weapon type does to this tank, after the protection devices:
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

// 0x40dd20  is this tank played at this computer?
bool Tank::IsLocal(void)
{
    if (!g_bNetGame)
        return (flags & TANK_HUMAN) != 0;
    return index == g_nLocalTank;
}

// 0x40dd40  "completely random" auto-shop: 500 random purchases. 2.04 dropped 2.03's shareware
// rule (no bunker improvements in an unregistered network game) from all four auto-shops.
void Tank::AutoShopRandom(void)
{
    for (int i = 500; i; i--) {
        switch ((bd_rand() & 0x7fffffff) % 12) {
        default:                       BuyRandomWeapon(this); break;
        case 5: case 6: case 7: case 8: BuyRandomSupply(this); break;
        case 9: case 10:               BuyRandomStat(this); break;
        case 11:                       MaybeBuyPrestige(this, 5); break;
        }
    }
}

// 0x40ddc0  "conservative, distributed": a quarter on improvements, a third on prestige, supplies, then weapons
void Tank::AutoShopConservative(void)
{
    BuyStats(this, cash / 4);
    BuyPrestigeUpTo(this, cash / 3);
    BuyBestSupplies(this);
    BuyWeapons(this, cash);
}

// 0x40de10  "mostly weapons, targetting and offensive": a quarter on prestige, a third on weapons, one supply, then improvements
void Tank::AutoShopOffensive(void)
{
    BuyPrestigeUpTo(this, cash / 4);
    BuyWeapons(this, cash / 3);
    BuyRandomSupply(this);
    BuyRandomStats(this, cash);
}

// 0x40de60  "structure, shields and defensive": a third on improvements, a quarter on prestige, random weapons, supplies
void Tank::AutoShopDefensive(void)
{
    BuyStats(this, cash / 3);
    BuyPrestigeUpTo(this, cash / 4);
    BuyRandomWeapons(this, cash / 3);
    BuyBestSupplies(this);
}

