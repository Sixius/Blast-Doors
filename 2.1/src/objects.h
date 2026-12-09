// objects.h - things on the battlefield (original module 0x40ff20-0x410b5f, plus the tank's own
// part of tank.cpp, 0x40cfe0-0x40d68f).
//
// Every object sits in one table of 255 slots (0x463b60). Slots 0-7 are the tanks, made once at
// start-up; the rest are made during a round and deleted at the next. Each class answers Type()
// and has three draw hooks; a hook that returns true asks its walker to delete the object
// (none of the originals ever does).

#ifndef OBJECTS_H
#define OBJECTS_H

#include <windows.h>

struct Aim;
struct Loadout;

#define NUM_OBJECTS 255

// Object::Type()
enum { OT_TANK, OT_DECOY, OT_LINE, OT_CRATE, OT_WRECK, OT_MINE };

// vtable 0x44d4b8, 0x14 bytes
struct Object {
    int x, y, z;                    // +0x04  world units (CELL_UNITS a cell)
    int index;                      // +0x10  slot in the table, 0xff until added

    Object(int cx, int cy);                                     // 0x410360
    virtual ~Object();                                          // 0x4103a0 / 0x4103c0
    virtual int  Type(void) = 0;
    virtual bool HitTest(int sx, int sy) = 0;   // screen point on the object
    virtual bool DrawGround(void) = 0;          // with the terrain (0x4102a0, from 0x414900)
    virtual bool DrawLines(HDC hdc) = 0;        // GDI pass (0x410320)
    virtual bool Draw(void) = 0;                // into the world view (0x4102e0)

    void PlaceAtCell(int cx, int cy);                           // 0x4103d0  on the ground
    void SetPos(int nx, int ny, int nz);                        // 0x410440
    int  ScreenX(void);                         // the cell's sx (inlined everywhere)
    int  ScreenY(void);                         // the cell's sy, raised by z
};

// What the tank flags mean.
enum {
    TANK_HUMAN   = 0x001,           // played by a person (else the computer)
    TANK_ALIVE   = 0x002,           // in the round (survivors get the survival bonus)
    TANK_DYING   = 0x004,           // last words instead of a quip
    TANK_HIDDEN  = 0x008,           // not drawn (until ReadyForRound)
    TANK_UPG6    = 0x010,           // owns device 6 (set by ApplyUpgradeFlags)
    TANK_UPG7    = 0x020,           // owns device 7
    TANK_UPG8    = 0x040,           // owns device 8
    TANK_PEACE   = 0x080,           // its last shot was a Peace weapon (cleared when its turn starts)
    TANK_BURIED  = 0x200,           // below the ground: drawn at the ground's height
    TANK_NOQUIP  = 0x400            // says nothing (cleared when hit)
};
enum { QUIP_NONE, QUIP_SHOWN, QUIP_TYPED, QUIP_TYPING };   // Tank::quipState

// vtable 0x44d408, 0x94 bytes (2.03: 0x90; the bank was added), made by 0x40cfe0 (eight of them, by CreateTanks).
struct Tank : Object {
    char   name[20];                // +0x14  callsign
    char   quip[64];                // +0x28  speech text
    int    quipState;               // +0x68  QUIP_*
    DWORD  flags;                   // +0x6c  TANK_*
    int    color;                   // +0x70  0-7, shuffled at the first round
    int    prestige;                // +0x74  standing over the whole game ("Prestige")
    int    cash;                    // +0x78
    int    bank;                    // +0x7c  NEW in 2.04: Militech Banking Service, 1% a round
    int    damage;                  // +0x80  damage dealt this round, in $ ("Damage")
    int    kills;                   // +0x84  this round ($500 each)
    Aim*     aim;                   // +0x88
    Loadout* loadout;               // +0x8c
    void*  extra;                   // +0x90  freed by the destructor; nothing sets it

    Tank(void);                                                 // 0x40cfe0
    virtual ~Tank();                                            // 0x40d0b0 / 0x40d0d0
    virtual int  Type(void);                                    // 0x404e50
    virtual bool HitTest(int sx, int sy);                       // 0x410500
    virtual bool DrawGround(void);                              // 0x4105a0
    virtual bool DrawLines(HDC hdc);                            // 0x410b50
    virtual bool Draw(void);                                    // 0x40d160

    bool UseSupply(int i);                                      // 0x40d2e0  for its turn
    void StartTurn(void);                                       // 0x40d3f0
    void NewTurn(bool fired);                                   // 0x40d470
    void Die(void);                                             // 0x40d530

    // shop side (tank.cpp)
    int  BuyWeapon(int i, int n);                               // 0x40d690
    void SellWeapon(int i, int n);                              // 0x40d770
    int  BuySupply(int i, int n);                               // 0x40d7e0
    void SellSupply(int i, int n);                              // 0x40d8a0
    bool BuyUpgrade(int i);                                     // 0x40d910
    void SellUpgrade(int i);                                    // 0x40d990
    bool BuyStat(int i);                                        // 0x40d9e0
    void SellStat(int i);                                       // 0x40da50
    int  StatCost(int i);                                       // 0x40dac0
    int  StatRefund(int i);                                     // 0x40daf0
    bool BuyPrestige(void);                                     // 0x40db20
    void SellPrestige(void);                                    // 0x40db50
    bool BankDeposit(void);                                     // 0x40db80  NEW in 2.04
    void BankWithdraw(void);                                    // 0x40dbb0  NEW in 2.04
    int  PrestigeCost(void);                                    // 0x40dbe0
    int  PrestigeRefund(void);                                  // 0x40dbf0
    void ApplyUpgradeFlags(void);                               // 0x40dc10
    int  DamagePercent(int nType);                              // 0x40dc50
    bool IsLocal(void);                                         // 0x40dd20
    void AutoShopRandom(void);                                  // 0x40dd40
    void AutoShopConservative(void);                            // 0x40ddc0
    void AutoShopOffensive(void);                               // 0x40de10
    void AutoShopDefensive(void);                               // 0x40de60
};

// vtable 0x44d4d0, 0x1c bytes: a Decoy shot's fake tank. Drawn as its owner's tank.
struct Decoy : Object {
    int   owner;                    // +0x14  tank slot
    DWORD made;                     // +0x18  GetTickCount(): the oldest goes when the table is full
    Decoy(int cx, int cy, int nOwner);                          // 0x410460
    virtual ~Decoy();                                           // 0x4104c0 / 0x4104e0
    virtual int  Type(void);                                    // 0x41f490
    virtual bool HitTest(int sx, int sy);                       // 0x410500 (the tank's)
    virtual bool DrawGround(void);                              // 0x4105a0
    virtual bool DrawLines(HDC hdc);                            // 0x410b50
    virtual bool Draw(void);                                    // 0x4105b0
};

// vtable 0x44d4e8, 0x24 bytes: a GDI line from the object to a world point.
struct LineObj : Object {
    int   tx, ty, tz;               // +0x14  the other end
    int   pen;                      // +0x20  index into g_hpenObj
    LineObj(int cx, int cy, int x2, int y2, int z2, int nPen); // 0x410720
    virtual ~LineObj();                                         // 0x410770 / 0x410790
    virtual int  Type(void);                                    // 0x401b60
    virtual bool HitTest(int sx, int sy);                       // 0x4015e0
    virtual bool DrawGround(void);                              // 0x410b40
    virtual bool DrawLines(HDC hdc);                            // 0x4107b0
    virtual bool Draw(void);                                    // 0x410b40
};

// vtable 0x44d500, 0x14 bytes: a supply crate; shooting it pays out (0x409e40).
struct Crate : Object {
    Crate(int cx, int cy);                                      // 0x410880
    virtual ~Crate();                                           // 0x4108a0 / 0x4108c0
    virtual int  Type(void);                                    // 0x402fb0
    virtual bool HitTest(int sx, int sy);                       // 0x4015e0
    virtual bool DrawGround(void);                              // 0x4108e0
    virtual bool DrawLines(HDC hdc);                            // 0x410b50
    virtual bool Draw(void);                                    // 0x410b40
};

// vtable 0x44d518, 0x18 bytes: what is left of a dead tank in a network game.
struct Wreck : Object {
    int   owner;                    // +0x14
    Wreck(int cx, int cy, int nOwner);                          // 0x410960
    virtual ~Wreck();                                           // 0x410990 / 0x4109b0
    virtual int  Type(void);                                    // 0x4032d0
    virtual bool HitTest(int sx, int sy);                       // 0x4015e0
    virtual bool DrawGround(void);                              // 0x4109d0
    virtual bool DrawLines(HDC hdc);                            // 0x410b50
    virtual bool Draw(void);                                    // 0x410b40
};

// vtable 0x44d530, 0x1c bytes: a landmine; it blows up with its weapon when hit (0x407730).
struct Mine : Object {
    int   owner;                    // +0x14  8 for the ones the map comes with
    int   weapon;                   // +0x18
    Mine(int cx, int cy, int nOwner, int nWeapon);              // 0x410a50
    virtual ~Mine();                                            // 0x410a80 / 0x410aa0
    virtual int  Type(void);                                    // 0x401620
    virtual bool HitTest(int sx, int sy);                       // 0x4015e0
    virtual bool DrawGround(void);                              // 0x410ac0
    virtual bool DrawLines(HDC hdc);                            // 0x410b50
    virtual bool Draw(void);                                    // 0x410b40
};

extern Object* g_pObject[NUM_OBJECTS];          // 0x463b60
extern HPEN    g_hpenObj[9];                    // 0x463f48  pens of LineObj (6-8 made here)

void    CreateTanks(void);                                      // 0x40ff70
void    DeleteAllObjects(void);                                 // 0x40fff0
void    ClearObjects(void);                                     // 0x410010  all but the tanks
int     AddObject(Object* o);                                   // 0x410040
int     CountObjects(void);                                     // 0x4100c0
int     NextObject(int i);                                      // 0x4100e0  -1 at the end
Object* NthObject(int n);                                       // 0x410110  NEW: the n-th object, NULL if none
Object* GetObject(int i);                                       // 0x410140
Tank*   GetTank(int i);                                         // 0x410160  0-7; NULL if not a tank
Wreck*  FindWreck(int owner);                                   // 0x410190
Object* ObjectAtCell(int cx, int cy);                           // 0x4101e0
Object* ObjectNear(int x, int y, int z);                        // 0x410210
void    DrawGroundObjects(void);                                // 0x4102a0
void    DrawObjects(void);                                      // 0x4102e0
void    DrawObjectLines(HDC hdc);                               // 0x410320

#endif
