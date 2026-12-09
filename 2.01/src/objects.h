// objects.h - things on the battlefield (original module 0x40f800-0x41038f, plus the tank's own
// part of tank.cpp, 0x40c7d0-0x40cf3f).
//
// Every object sits in one table of 255 slots (0x461230). Slots 0-7 are the tanks, made once at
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

// vtable 0x44c448, 0x14 bytes
struct Object {
    int x, y, z;                    // +0x04  world units (CELL_UNITS a cell)
    int index;                      // +0x10  slot in the table, 0xff until added

    Object(int cx, int cy);                                     // 0x40fc10
    virtual ~Object();                                          // 0x40fc50 / 0x40fc70
    virtual int  Type(void) = 0;
    virtual bool HitTest(int sx, int sy) = 0;   // screen point on the object
    virtual bool DrawGround(void) = 0;          // with the terrain (0x40fb50, from 0x414100)
    virtual bool DrawLines(HDC hdc) = 0;        // GDI pass (0x40fbd0)
    virtual bool Draw(void) = 0;                // into the world view (0x40fb90)

    void PlaceAtCell(int cx, int cy);                           // 0x40fc80  on the ground
    void SetPos(int nx, int ny, int nz);                        // 0x40fcf0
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

// vtable 0x44c398, 0x90 bytes, made by 0x40c7d0 (eight of them, by CreateTanks).
struct Tank : Object {
    char   name[20];                // +0x14  callsign
    char   quip[64];                // +0x28  speech text
    int    quipState;               // +0x68  QUIP_*
    DWORD  flags;                   // +0x6c  TANK_*
    int    color;                   // +0x70  0-7, shuffled at the first round
    int    prestige;                // +0x74  standing over the whole game ("Prestige")
    int    cash;                    // +0x78
    int    damage;                  // +0x7c  damage dealt this round, in $ ("Damage")
    int    kills;                   // +0x80  this round ($500 each)
    Aim*     aim;                   // +0x84
    Loadout* loadout;               // +0x88
    void*  extra;                   // +0x8c  freed by the destructor; nothing sets it

    Tank(void);                                                 // 0x40c7d0
    virtual ~Tank();                                            // 0x40c8a0 / 0x40c8c0
    virtual int  Type(void);                                    // 0x40d790
    virtual bool HitTest(int sx, int sy);                       // 0x40c950
    virtual bool DrawGround(void);                                  // 0x40c9f0
    virtual bool DrawLines(HDC hdc);                            // 0x410380
    virtual bool Draw(void);                                    // 0x40ca00

    bool UseSupply(int i);                                      // 0x40cb80  for its turn
    void StartTurn(void);                                       // 0x40cc90
    void NewTurn(bool fired);                                   // 0x40cd10
    void Die(void);                                             // 0x40cdd0

    // shop side (tank.cpp)
    int  BuyWeapon(int i, int n);                               // 0x40cf40
    void SellWeapon(int i, int n);                              // 0x40d020
    int  BuySupply(int i, int n);                               // 0x40d090
    void SellSupply(int i, int n);                              // 0x40d150
    bool BuyUpgrade(int i);                                     // 0x40d1c0
    void SellUpgrade(int i);                                    // 0x40d240
    bool BuyStat(int i);                                        // 0x40d290
    void SellStat(int i);                                       // 0x40d300
    int  StatCost(int i);                                       // 0x40d370
    int  StatRefund(int i);                                     // 0x40d3a0
    bool BuyPrestige(void);                                     // 0x40d3d0
    void SellPrestige(void);                                    // 0x40d400
    int  PrestigeCost(void);                                    // 0x40d430
    int  PrestigeRefund(void);                                  // 0x40d440
    void ApplyUpgradeFlags(void);                               // 0x40d460
    int  DamagePercent(int nType);                              // 0x40d4a0
    bool IsLocal(void);                                         // 0x40d570
    void AutoShopRandom(void);                                  // 0x40d590
    void AutoShopConservative(void);                            // 0x40d630
    void AutoShopOffensive(void);                               // 0x40d6a0
    void AutoShopDefensive(void);                               // 0x40d710
};

// vtable 0x44c460, 0x1c bytes: a Decoy shot's fake tank. Drawn as its owner's tank.
struct Decoy : Object {
    int   owner;                    // +0x14  tank slot
    DWORD made;                     // +0x18  GetTickCount(): the oldest goes when the table is full
    Decoy(int cx, int cy, int nOwner);                          // 0x40fd10
    virtual ~Decoy();                                           // 0x40fd70 / 0x40fd90
    virtual int  Type(void);                                    // 0x410350
    virtual bool HitTest(int sx, int sy);                       // 0x40c950 (the tank's)
    virtual bool DrawGround(void);                                  // 0x40c9f0
    virtual bool DrawLines(HDC hdc);                            // 0x410380
    virtual bool Draw(void);                                    // 0x40fdb0
};

// vtable 0x44c478, 0x24 bytes: a GDI line from the object to a world point.
struct LineObj : Object {
    int   tx, ty, tz;               // +0x14  the other end
    int   pen;                      // +0x20  index into g_hpenObj
    LineObj(int cx, int cy, int x2, int y2, int z2, int nPen); // 0x40ff30
    virtual ~LineObj();                                         // 0x40ff80 / 0x40ffa0
    virtual int  Type(void);                                    // 0x403410
    virtual bool HitTest(int sx, int sy);                       // 0x410360
    virtual bool DrawGround(void);                                  // 0x410370
    virtual bool DrawLines(HDC hdc);                            // 0x40ffc0
    virtual bool Draw(void);                                    // 0x410370
};

// vtable 0x44c490, 0x14 bytes: a supply crate; shooting it pays out (0x4096e0).
struct Crate : Object {
    Crate(int cx, int cy);                                      // 0x410090
    virtual ~Crate();                                           // 0x4100b0 / 0x4100d0
    virtual int  Type(void);                                    // 0x4030a0
    virtual bool HitTest(int sx, int sy);                       // 0x410360
    virtual bool DrawGround(void);                                  // 0x4100f0  
    virtual bool DrawLines(HDC hdc);                            // 0x410380
    virtual bool Draw(void);                                    // 0x410370
};

// vtable 0x44c4a8, 0x18 bytes: what is left of a dead tank in a network game.
struct Wreck : Object {
    int   owner;                    // +0x14
    Wreck(int cx, int cy, int nOwner);                          // 0x410170
    virtual ~Wreck();                                           // 0x4101a0 / 0x4101c0
    virtual int  Type(void);                                    // 0x4048d0
    virtual bool HitTest(int sx, int sy);                       // 0x410360
    virtual bool DrawGround(void);                                  // 0x4101e0  
    virtual bool DrawLines(HDC hdc);                            // 0x410380
    virtual bool Draw(void);                                    // 0x410370
};

// vtable 0x44c4c0, 0x1c bytes: a landmine; it blows up with its weapon when hit (0x406fb0).
struct Mine : Object {
    int   owner;                    // +0x14  8 for the ones the map comes with
    int   weapon;                   // +0x18
    Mine(int cx, int cy, int nOwner, int nWeapon);              // 0x410260
    virtual ~Mine();                                            // 0x410290 / 0x4102b0
    virtual int  Type(void);                                    // 0x4048f0
    virtual bool HitTest(int sx, int sy);                       // 0x410360
    virtual bool DrawGround(void);                                  // 0x4102d0  
    virtual bool DrawLines(HDC hdc);                            // 0x410380
    virtual bool Draw(void);                                    // 0x410370
};

extern Object* g_pObject[NUM_OBJECTS];          // 0x461230
extern HPEN    g_hpenObj[9];                    // 0x461618  pens of LineObj (6-8 made here)

void    CreateTanks(void);                                      // 0x40f850
void    DeleteAllObjects(void);                                 // 0x40f8d0
void    ClearObjects(void);                                     // 0x40f8f0  all but the tanks
int     AddObject(Object* o);                                   // 0x40f920
int     CountObjects(void);                                     // 0x40f9a0
int     NextObject(int i);                                      // 0x40f9c0  -1 at the end
Object* GetObject(int i);                                       // 0x40f9f0
Tank*   GetTank(int i);                                         // 0x40fa10  0-7; NULL if not a tank
Wreck*  FindWreck(int owner);                                   // 0x40fa40
Object* ObjectAtCell(int cx, int cy);                           // 0x40fa90
Object* ObjectNear(int x, int y, int z);                        // 0x40fac0
void    DrawGroundObjects(void);                                // 0x40fb50
void    DrawObjects(void);                                      // 0x40fb90
void    DrawObjectLines(HDC hdc);                               // 0x40fbd0

#endif
