// items.h - what a tank can own: supplies, upgrades and weapons, and the Loadout that counts them.
//   items.cpp    0x40ba60-0x40cf4f  supply and upgrade tables, the aim settings, Loadout
//   weapons.cpp  0x40de70-0x40fecf  the weapon table and the weapon class (prices, the designer's setters)
// The tables are arrays of pointers that start-up code fills with `new` (the original's static
// initializers), so the entries are heap objects that are never freed.

#ifndef ITEMS_H
#define ITEMS_H

#include <windows.h>

struct Tank;

#pragma pack(push, 1)

// The part every item starts with (0x40c9b0 fills it).
struct ItemBase {
    char name[20];                  // +0x00
    char desc[150];                 // +0x14  store description
    void SetText(const char* pszName, const char* pszDesc);    // 0x40c9b0
};

// Supplies (store page 2): armour, shield coils, computer chips and coolant, 0xb2 bytes.
#define NUM_SUPPLIES 20
struct Supply : ItemBase {
    int kind;                       // +0xaa  0 armour, 1 coil, 2 chip, 3 coolant (index into g_pszStatName)
    int value;                      // +0xae
    Supply(const char* pszName, int nKind, int nValue, const char* pszDesc);  // 0x40ca00
    int Price(void);                                            // 0x40ca30
    int Fame(void);                                          // 0x40ca70  the manual's "FAME" column
};

// Upgrades (store page 3), 0xb4 bytes; owned or not (Loadout::upgrades).
#define NUM_UPGRADES 36
struct Upgrade : ItemBase {
    int  cost;                      // +0xaa
    int  prestige;                  // +0xae  prestige needed to buy it
    BYTE mask;                      // +0xb2
    BYTE limit;                     // +0xb3
    Upgrade(const char* pszName, int nCost, int nPrestige, BYTE bMask, BYTE bLimit, const char* pszDesc); // 0x40caa0
    bool Allowed(BYTE bMask, int nLevel);                       // 0x40caf0  computer players' shopping
};

// Weapon types (+0xaa). 8 and 9 launch a list of other weapons ("warheads"); 10 is an empty design slot.
enum {
    WT_BLAST, WT_EMP, WT_NAPALM, WT_EARTH, WT_LANDMINE, WT_PEACE, WT_DECOY, WT_JUMPER,
    WT_MULTILAUNCH, WT_MULTISTRIKE, WT_NONE
};

// Weapons (store page 1 and the designer), 0xdd bytes.
#define NUM_WEAPONS     51          // 0-48 for sale (41-48 are the eight designs), 49 Truce Sparkler, 50 Doomsday
#define NUM_STOCK       49          // the ones Loadout::Stat(4) and WeaponValue count
#define NUM_WARHEADS    9
#define NO_WARHEAD      0x33        // an unused warhead slot
#define WARHEAD(w, dx, dy) ((int)(((w) << 16) | ((BYTE)(signed char)(dx) << 8) | (BYTE)(signed char)(dy)))
struct Weapon : ItemBase {
    int type;                       // +0xaa  WT_*
    int speed;                      // +0xae  -100..100; added to the launch power (0x40f0d0)
    int price;                      // +0xb2  set by CalcPrice
    int fame;                     // +0xb6  set by CalcFame; the manual's "FAME" column
    union {
        struct {                    // types 0-7
            int radius;             // +0xba
            int damage;             // +0xbe
            int emp;                // +0xc2
            int crit;               // +0xc6  0-10
        };
        struct {                    // types 8 and 9
            BYTE        sub[NUM_WARHEADS];  // +0xba  weapon index, NO_WARHEAD ends the list
            signed char dx[NUM_WARHEADS];   // +0xc3  offset; 100 and -100 are markers
            signed char dy[NUM_WARHEADS];   // +0xcc
        };
    };
    int look;                       // +0xd5
    int sound;                      // +0xd9

    Weapon(void);                                               // 0x40ef10  an empty design
    Weapon(const char* pszName, int nType, int nSpeed, int nRadius, int nDamage, int nEmp, int nCrit,
           int nLook, int nSound, const char* pszDesc);         // 0x40ef30
    static Weapon* NewMulti(const char* pszName, int nType, int nSpeed, int nLook, int nSound,
                            const char* pszDesc, ...);          // 0x40efe0  warheads, then g_nWarheadEnd
    void   Recalc(void);                                        // 0x40f0b0
    int    LaunchPower(Tank* pTank);                            // 0x40f0d0
    int    Shots(void);                                         // 0x40f110
    int    Radius(void);                                        // 0x40f180  first plain warhead's
    int    Damage(void);                                        // 0x40f1e0
    int    Emp(void);                                           // 0x40f240
    int    Crit(void);                                          // 0x40f2a0
    int    Sub(int i);                                          // 0x40f300
    int    Dx(int i);                                           // 0x40f350
    int    Dy(int i);                                           // 0x40f3a0
    void   CalcPrice(void);                                     // 0x40f3f0
    double PriceOf(int nSpeed);                                 // 0x40f420
    void   CalcFame(void);                                    // 0x40f680
    double FameOf(int nSpeed);                                // 0x40f6b0
    int    Color(void);                                         // 0x40f910
    int    Size(void);                                          // 0x40f9c0
    void   DamageText(char* psz);                               // 0x40fa30
    bool   HasDecoyOrJumper(void);                              // 0x40fa90
    void   SetType(int n);                                      // 0x40fb00  the designer
    void   SetSpeed(int n);                                     // 0x40fbc0
    void   SetRadius(int n);                                    // 0x40fbe0
    void   SetDamage(int n);                                    // 0x40fc10
    void   SetEmp(int n);                                       // 0x40fca0
    void   SetCrit(int n);                                      // 0x40fd20
    bool   Uses(int nWeapon);                                   // 0x40fd50
    bool   UsesType(int nType);                                 // 0x40fdc0
    void   SetSub(int i, int nWeapon);                          // 0x40fe40
    void   SetOffset(int i, int x, int y);                      // 0x40fe80
};

// A tank's aim (Tank+0x84), 0x19 bytes.
struct Aim {
    int  _00;                       // +0x00
    int  power;                     // +0x04
    int  maxPower;                  // +0x08
    int  angle;                     // +0x0c  0-360
    int  tilt;                      // +0x10  0-90
    int  _14;                       // +0x14
    BYTE _18;                       // +0x18
    Aim(void);                                                  // 0x40cb20
    void SetPower(int nMax, int n);                             // 0x40cb50
    void AddTilt(int n);                                        // 0x40cb80
    void AddAngle(int n);                                       // 0x40cbb0
};

#pragma pack(pop)

// What a tank owns (Tank+0x88), 0x188 bytes. Stats 0-3 are armour, shields, computer, coolant;
// 4 is the warehouse (items carried), 5 devices (upgrades owned).
#define NUM_STATS 6
struct Loadout {
    int  weapons[NUM_WEAPONS];      // +0x000  count of each
    int  supplies[NUM_SUPPLIES];    // +0x0cc
    char upgrades[NUM_UPGRADES];    // +0x11c  owned
    int  cur[NUM_STATS];            // +0x140
    int  max[NUM_STATS];            // +0x158
    int  cap[NUM_STATS];            // +0x170

    Loadout(void);                                              // 0x40cbf0
    void Repair(void);                                          // 0x40cc40  cur and max back to cap
    int  RandomWeapon(void);                                    // 0x40cc60  NUM_WEAPONS if none
    int  RandomSupply(void);                                    // 0x40cca0  NUM_SUPPLIES if none
    int  RandomUpgrade(void);                                   // 0x40ccf0  NUM_UPGRADES if none
    int  Stat(int i);                                           // 0x40cd40
    void SetCur(int i, int n);                                  // 0x40cd80
    int  ItemCount(void);                                       // 0x40cdb0
    int  UpgradeCount(void);                                    // 0x40cde0
    void SetMax(int i, int n);                                  // 0x40ce00
    void AddMax(int i, int n);                                  // 0x40ce60
    void SetCap(int i, int n);                                  // 0x40ce90
    int  WeaponValue(void);                                     // 0x40cec0
    int  SupplyValue(void);                                     // 0x40cef0
    int  UpgradeValue(void);                                    // 0x40cf20
};

extern Supply*     g_pSupply[NUM_SUPPLIES];         // 0x4632f8
extern Upgrade*    g_pUpgrade[NUM_UPGRADES];        // 0x463348
extern int         g_nWarheadEnd;                   // 0x4633d8  0x330000
extern Weapon*     g_pWeapon[NUM_WEAPONS];          // 0x4633e0
extern const char* g_pszStatName[NUM_STATS];        // 0x4527a0  "Structure" ... "Devices"
extern int         g_nSupplyDivisor[NUM_STATS];     // 0x4527b8
extern int         g_nSupplyPriceTier[16];          // 0x4527d0  by value / 20
extern const char* g_pszWeaponType[WT_NONE];        // 0x454178  "Blast" ... "Multi Strike"
extern const int   g_nStatInit[NUM_STATS];          // 0x44d3c0

#endif
