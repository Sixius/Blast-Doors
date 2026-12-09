// objects.h - things on the battlefield (original module 0x40fed0-0x410b1f, plus the tank's own
// part of tank.cpp, 0x40cf50-0x40d60f).
//
// Every object sits in one table of 255 slots (0x4634b0). Slots 0-7 are the tanks, made once at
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

    Object(int cx, int cy);                                     // 0x4102e0
    virtual ~Object();                                          // 0x410320 / 0x410340
    virtual int  Type(void) = 0;
    virtual bool HitTest(int sx, int sy) = 0;   // screen point on the object
    virtual bool DrawGround(void) = 0;          // with the terrain (0x410220, from 0x4148c0)
    virtual bool DrawLines(HDC hdc) = 0;        // GDI pass (0x4102a0)
    virtual bool Draw(void) = 0;                // into the world view (0x410260)

    void PlaceAtCell(int cx, int cy);                           // 0x410350  on the ground
    void SetPos(int nx, int ny, int nz);                        // 0x4103c0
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

// vtable 0x44d408, 0x90 bytes, made by 0x40cf50 (eight of them, by CreateTanks).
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

    Tank(void);                                                 // 0x40cf50
    virtual ~Tank();                                            // 0x40d020 / 0x40d040
    virtual int  Type(void);                                    // 0x40de60
    virtual bool HitTest(int sx, int sy);                       // 0x410480
    virtual bool DrawGround(void);                                  // 0x410520
    virtual bool DrawLines(HDC hdc);                            // 0x410b00
    virtual bool Draw(void);                                    // 0x40d0d0

    bool UseSupply(int i);                                      // 0x40d250  for its turn
    void StartTurn(void);                                       // 0x40d360
    void NewTurn(bool fired);                                   // 0x40d3e0
    void Die(void);                                             // 0x40d4a0

    // shop side (tank.cpp)
    int  BuyWeapon(int i, int n);                               // 0x40d610
    void SellWeapon(int i, int n);                              // 0x40d6f0
    int  BuySupply(int i, int n);                               // 0x40d760
    void SellSupply(int i, int n);                              // 0x40d820
    bool BuyUpgrade(int i);                                     // 0x40d890
    void SellUpgrade(int i);                                    // 0x40d910
    bool BuyStat(int i);                                        // 0x40d960
    void SellStat(int i);                                       // 0x40d9d0
    int  StatCost(int i);                                       // 0x40da40
    int  StatRefund(int i);                                     // 0x40da70
    bool BuyPrestige(void);                                     // 0x40daa0
    void SellPrestige(void);                                    // 0x40dad0
    int  PrestigeCost(void);                                    // 0x40db00
    int  PrestigeRefund(void);                                  // 0x40db10
    void ApplyUpgradeFlags(void);                               // 0x40db30
    int  DamagePercent(int nType);                              // 0x40db70
    bool IsLocal(void);                                         // 0x40dc40
    void AutoShopRandom(void);                                  // 0x40dc60
    void AutoShopConservative(void);                            // 0x40dd00
    void AutoShopOffensive(void);                               // 0x40dd70
    void AutoShopDefensive(void);                               // 0x40dde0
};

// vtable 0x44d4d0, 0x1c bytes: a Decoy shot's fake tank. Drawn as its owner's tank.
struct Decoy : Object {
    int   owner;                    // +0x14  tank slot
    DWORD made;                     // +0x18  GetTickCount(): the oldest goes when the table is full
    Decoy(int cx, int cy, int nOwner);                          // 0x4103e0
    virtual ~Decoy();                                           // 0x410440 / 0x410460
    virtual int  Type(void);                                    // 0x410ad0
    virtual bool HitTest(int sx, int sy);                       // 0x410480 (the tank's)
    virtual bool DrawGround(void);                                  // 0x410520
    virtual bool DrawLines(HDC hdc);                            // 0x410b00
    virtual bool Draw(void);                                    // 0x410530
};

// vtable 0x44d4e8, 0x24 bytes: a GDI line from the object to a world point.
struct LineObj : Object {
    int   tx, ty, tz;               // +0x14  the other end
    int   pen;                      // +0x20  index into g_hpenObj
    LineObj(int cx, int cy, int x2, int y2, int z2, int nPen); // 0x4106b0
    virtual ~LineObj();                                         // 0x410700 / 0x410720
    virtual int  Type(void);                                    // 0x401b60
    virtual bool HitTest(int sx, int sy);                       // 0x4015e0
    virtual bool DrawGround(void);                                  // 0x410af0
    virtual bool DrawLines(HDC hdc);                            // 0x410740
    virtual bool Draw(void);                                    // 0x410af0
};

// vtable 0x44d500, 0x14 bytes: a supply crate; shooting it pays out (0x409e50).
struct Crate : Object {
    Crate(int cx, int cy);                                      // 0x410810
    virtual ~Crate();                                           // 0x410830 / 0x410850
    virtual int  Type(void);                                    // 0x410ae0
    virtual bool HitTest(int sx, int sy);                       // 0x4015e0
    virtual bool DrawGround(void);                                  // 0x410870  
    virtual bool DrawLines(HDC hdc);                            // 0x410b00
    virtual bool Draw(void);                                    // 0x410af0
};

// vtable 0x44d518, 0x18 bytes: what is left of a dead tank in a network game.
struct Wreck : Object {
    int   owner;                    // +0x14
    Wreck(int cx, int cy, int nOwner);                          // 0x4108f0
    virtual ~Wreck();                                           // 0x410920 / 0x410940
    virtual int  Type(void);                                    // 0x410b10
    virtual bool HitTest(int sx, int sy);                       // 0x4015e0
    virtual bool DrawGround(void);                                  // 0x410960  
    virtual bool DrawLines(HDC hdc);                            // 0x410b00
    virtual bool Draw(void);                                    // 0x410af0
};

// vtable 0x44d530, 0x1c bytes: a landmine; it blows up with its weapon when hit (0x407720).
struct Mine : Object {
    int   owner;                    // +0x14  8 for the ones the map comes with
    int   weapon;                   // +0x18
    Mine(int cx, int cy, int nOwner, int nWeapon);              // 0x4109e0
    virtual ~Mine();                                            // 0x410a10 / 0x410a30
    virtual int  Type(void);                                    // 0x401620
    virtual bool HitTest(int sx, int sy);                       // 0x4015e0
    virtual bool DrawGround(void);                                  // 0x410a50  
    virtual bool DrawLines(HDC hdc);                            // 0x410b00
    virtual bool Draw(void);                                    // 0x410af0
};

extern Object* g_pObject[NUM_OBJECTS];          // 0x4634b0
extern HPEN    g_hpenObj[9];                    // 0x463898  pens of LineObj (6-8 made here)

void    CreateTanks(void);                                      // 0x40ff20
void    DeleteAllObjects(void);                                 // 0x40ffa0
void    ClearObjects(void);                                     // 0x40ffc0  all but the tanks
int     AddObject(Object* o);                                   // 0x40fff0
int     CountObjects(void);                                     // 0x410070
int     NextObject(int i);                                      // 0x410090  -1 at the end
Object* GetObject(int i);                                       // 0x4100c0
Tank*   GetTank(int i);                                         // 0x4100e0  0-7; NULL if not a tank
Wreck*  FindWreck(int owner);                                   // 0x410110
Object* ObjectAtCell(int cx, int cy);                           // 0x410160
Object* ObjectNear(int x, int y, int z);                        // 0x410190
void    DrawGroundObjects(void);                                // 0x410220
void    DrawObjects(void);                                      // 0x410260
void    DrawObjectLines(HDC hdc);                               // 0x4102a0

#endif
