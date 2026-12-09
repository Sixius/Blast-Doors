// shopping.cpp - how computer players shop (0x40a190-0x40a82f).
//
// The same helpers drive the store's auto-shop buttons (Tank::AutoShop*, tank.cpp).
// 0x40a860 (use supplies), 0x40a960 (pick a target) and 0x40aa40 (pick a weapon) are in the
// same part of the binary but belong to the battle; they come with the battle module.

#include "blast.h"

// 0x40a190  a computer player at the store: 500 random purchases, more prestige when smarter
void ShopRandom(Tank* t)
{
    LoadTankLoadout(t->index);
    for (int i = 500; i; i--) {
        switch ((bd_rand() & 0x7fffffff) % 12) {
        case 0: case 1: case 2: case 3: case 4: BuyRandomWeapon(t); break;
        case 5: case 6: case 7: case 8:         BuyRandomSupply(t); break;
        case 9:                                 MaybeBuyUpgrade(t); break;
        case 10:                                BuyRandomStat(t); break;
        case 11:                                MaybeBuyPrestige(t, g_nBrains); break;
        }
    }
}

// 0x40a250  a computer player at the store: a planned budget
void ShopBalanced(Tank* t)
{
    LoadTankLoadout(t->index);
    BuyPrestigeUpTo(t, t->cash / 5);
    BuyCheapUpgrades(t, t->cash / 4);
    BuyStats(t, t->cash / 3);
    BuyBestSupplies(t);
    BuyWeapons(t, t->cash);
}

// 0x40a2d0  random weapons until no more than $10 of the budget is left.
// QUIRK: the cash beyond the budget is put aside and given back afterwards; a budget larger
// than the cash lets the tank spend money it does not have.
void BuyRandomWeapons(Tank* t, int nBudget)
{
    int nAside = t->cash - nBudget;
    t->cash -= nAside;
    while (t->cash > 10 && BuyRandomWeapon(t))
        ;
    t->cash += nAside;
}

// 0x40a320  one weapon, the first in stock from a random start
// QUIRK: the start is drawn from 0-50 but the index wraps at 49, so weapons 0 and 1 are
// tried first more often.
bool BuyRandomWeapon(Tank* t)
{
    unsigned r = bd_rand() & 0x7fffffff;
    for (int i = 0; i < NUM_STOCK; i++)
        if (t->BuyWeapon((int)(i + r % NUM_WEAPONS) % NUM_STOCK, 1) > 0)
            return true;
    return false;
}

// 0x40a370  one of every weapon the budget allows, over and over; adds warehouse room when
// it is 90% full
void BuyWeapons(Tank* t, int nBudget)
{
    bool bBought;
    do {
        bBought = false;
        if (t->loadout->ItemCount() >= t->loadout->cap[4] * 9 / 10) {
            if (!t->BuyStat(4))
                return;
            nBudget -= t->StatCost(4);
        }
        for (int i = 0; i < NUM_STOCK; i++) {
            int price = g_pWeapon[i]->price;
            if (price <= nBudget && t->BuyWeapon(i, 1) > 0) {
                bBought = true;
                nBudget -= price;
            }
        }
    } while (bBought);
}

// 0x40a420  one supply, the first in stock from a random start
bool BuyRandomSupply(Tank* t)
{
    unsigned r = bd_rand() & 0x7fffffff;
    for (int i = 0; i < NUM_SUPPLIES; i++)
        if (t->BuySupply((int)(i + r % NUM_SUPPLIES) % NUM_SUPPLIES, 1) > 0)
            return true;
    return false;
}

// 0x40a470  the best (last-listed) supply of each of the four kinds, until nothing more fits
void BuyBestSupplies(Tank* t)
{
    for (;;) {
        bool bBought = false;
        if (t->loadout->ItemCount() >= t->loadout->cap[4] * 9 / 10) {
            if (!t->BuyStat(4))
                return;
            t->StatCost(4);                 // QUIRK: computed and thrown away
        }
        for (int kind = 0; kind < 4; kind++) {
            for (int i = NUM_SUPPLIES - 1; i >= 0; i--) {
                if (g_pSupply[i]->kind == kind && t->BuySupply(i, 1) > 0) {
                    g_pSupply[i]->Price();  // QUIRK: computed and thrown away
                    bBought = true;
                    break;
                }
            }
        }
        if (!bBought)
            return;
    }
}

// 0x40a550  a random device, if it costs no more than a tenth of the cash
void MaybeBuyUpgrade(Tank* t)
{
    int i = (bd_rand() & 0x7fffffff) % NUM_UPGRADES;
    if (g_pUpgrade[i]->cost <= t->cash / 10)
        t->BuyUpgrade(i);
}

// 0x40a5a0  the cheapest devices the budget allows; adds device slots when 90% full.
// The budget goes down by the price even when the purchase fails (not enough prestige).
void BuyCheapUpgrades(Tank* t, int nBudget)
{
    for (;;) {
        int best = NUM_UPGRADES;
        int bestCost = 0x7fffffff;
        if (t->loadout->UpgradeCount() >= t->loadout->cap[5] * 9 / 10) {
            if (!t->BuyStat(5))
                return;
            nBudget -= t->StatCost(5);
        }
        for (int i = 0; i < NUM_UPGRADES; i++) {
            int cost = g_pUpgrade[i]->cost;
            if (!t->loadout->upgrades[i] && cost <= nBudget && cost < bestCost) {
                best = i;
                bestCost = cost;
            }
        }
        if (best == NUM_UPGRADES)
            break;
        nBudget -= bestCost;
        t->BuyUpgrade(best);
    }
}

// 0x40a660  20 random improvements within the budget (cash put aside as in 0x40a2d0)
void BuyRandomStats(Tank* t, int nBudget)
{
    int nAside = t->cash - nBudget;
    t->cash -= nAside;
    for (int i = 20; i; i--)
        BuyRandomStat(t);
    t->cash += nAside;
}

// 0x40a6a0  one random improvement; coolant and shields twice as likely as structure or computer
void BuyRandomStat(Tank* t)
{
    int pick[9] = { 0, 1, 1, 2, 3, 3, 5, 4, 4 };
    t->BuyStat(pick[(bd_rand() & 0x7fffffff) % 9]);
}

// 0x40a710  structure, shields, computer and coolant in turn while the budget allows.
// The budget goes down even when BuyStat fails, so this always ends.
void BuyStats(Tank* t, int nBudget)
{
    bool bBought;
    do {
        bBought = false;
        for (int i = 0; i < 4; i++) {
            int cost = t->StatCost(i);
            if (cost <= nBudget) {
                // (an empty switch on i was left here in the original)
                t->BuyStat(i);
                bBought = true;
                nBudget -= cost;
            }
        }
    } while (bBought);
}

// 0x40a7e0  prestige, with a chance that grows with n (0-4), if it costs no more than a
// quarter of the cash
void MaybeBuyPrestige(Tank* t, int n)
{
    if ((int)(bd_rand() & 3) < n && (int)(bd_rand() & 3) < n && t->PrestigeCost() <= t->cash / 4)
        t->BuyPrestige();
}

// 0x40a830  prestige while the budget allows
void BuyPrestigeUpTo(Tank* t, int nBudget)
{
    for (;;) {
        int cost = t->PrestigeCost();
        if (nBudget < cost)
            break;
        nBudget -= cost;
        t->BuyPrestige();
    }
}
