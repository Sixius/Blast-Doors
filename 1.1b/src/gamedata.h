// gamedata.h - the weapon, supply, item and upgrade tables (original .data 0x42ae90-0x42b697).
// Shared by the store, the computer players' shopping and (later) the battle.

#ifndef GAMEDATA_H
#define GAMEDATA_H

#pragma pack(push, 1)

// Ammunition: 12 weapons (store page 1) then 8 supplies (page 2), 0x21 bytes each.
struct Weapon {
    char name[21];          // +0x00
    BYTE cost;              // +0x15
    BYTE radius;            // +0x16  blast radius
    BYTE blast;             // +0x17  damage to a tank in the blast (shield, then structure)
    BYTE burn;              // +0x18  heat damage (coolant, then computer, then structure)
    BYTE count;             // +0x19  shots in a salvo (store description; not read in battle)
    BYTE color;             // +0x1a  shade-table column of the shot; the high nibble picks the
                            //        blast colours (SetBlastColors)
    BYTE prestige;          // +0x1b  prestige needed to buy it
    BYTE kind;              // +0x1c  4: sparkler colours
    int  duration;          // +0x1d  ms for the blast to grow
};

// Gear (store page 3), 0x30 bytes each: three grades of each of four kinds.
struct Item {
    char name[32];          // +0x00
    int  cost;              // +0x20
    int  kind;              // +0x24  0 armour, 1 shield coil, 2 computer, 3 coolant
    int  value;             // +0x28
    int  prestige;          // +0x2c
};

// Extras (store page 4), 0x1d bytes each; owned or not (a bit in Player::upgrades).
struct Upgrade {
    char name[21];          // +0x00
    int  cost;              // +0x15
    int  prestige;          // +0x19
};

#pragma pack(pop)

#define NUM_WEAPONS   12
#define NUM_AMMO      20    // weapons and supplies
#define NUM_ITEMS     12
#define NUM_UPGRADES  6

extern int         g_nTankStatBase[4];             // 0x42ae90
extern int         g_nTankStat[4];                 // 0x42aea0  scaled from g_nTankStatBase when a game starts
extern Weapon      g_Weapons[NUM_AMMO];        // 0x42aeb0
extern Item        g_Items[NUM_ITEMS];         // 0x42b148
extern Upgrade     g_Upgrades[NUM_UPGRADES];   // 0x42b388
extern const char* g_pszWeaponText[12][4];     // 0x42b438  store descriptions, four lines each
extern const char* g_pszSupplyText[8][4];      // 0x42b4f8
extern const char* g_pszItemText[12][4];       // 0x42b578
extern const char* g_pszUpgradeText[6][4];     // 0x42b638

#endif
