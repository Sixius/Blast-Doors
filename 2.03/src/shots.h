// shots.h - shots in flight and what they do when they land.
//   shots.cpp    0x4065b0-0x4078bf  the shot list, flight, the edge of the map, screen positions,
//                                   the craters (with a log a joining player replays)
//   fire.cpp     0x407940-0x40a19f  firing, warheads, the frame step, landing and bursting,
//                                   defences, damage, critical hits, crates, the fireball tables,
//                                   and the computer's turn (glue to the AI module)
//   effects.cpp  0x4139a0-0x4145ef  napalm flow and the blast drawers
// The shot drawing (0x416240-0x416aaf) belongs to the renderer and is at the end of render.cpp.
//
// A shot is a heap object in one list of 100 (g_pShot). It flies (SS_FLYING) one step per
// g_nFrame tick, lands, grows its blast by 2 a step up to the weapon's radius (SS_GROWING),
// bursts (the damage), and fades out (SS_FADING). Each step seeds the random numbers from the
// shot's own seed and age, so every computer in a network game sees the same flight.

#ifndef SHOTS_H
#define SHOTS_H

#include <windows.h>

struct Object;
struct Tank;
struct Mine;
struct Weapon;
struct Cell;

// A world position or velocity (0x4084d0 is its constructor).
struct Vec3 {
    int x, y, z;
    Vec3() { z = 0; y = 0; x = 0; }
};

#define NUM_SHOTS   100
#define TRAIL_LEN   35
#define NUM_BLASTS  600             // the log's room; QUIRK: nothing checks it

enum { SS_FLYING, SS_GROWING, SS_FADING };     // Shot::state

// 0x1d4 bytes
struct Shot {
    int  weapon;                    // +0x00  index into g_pWeapon
    int  color;                     // +0x04  Weapon::Color(): trail and blast colour
    int  owner;                     // +0x08  tank slot of the shooter
    int  state;                     // +0x0c  SS_*
    int  age;                       // +0x10  steps flown; once landed, the blast's radius
    int  seed;                      // +0x14  random numbers for this shot
    Vec3 pos;                       // +0x18  world units
    Vec3 vel;                       // +0x24
    Vec3 trail[TRAIL_LEN];          // +0x30  where it was, newest first

    Shot() {}
    Shot(Object* o, int nWeapon, int nOwner);                   // 0x4065b0  a blast where o is
    ~Shot();                                                    // 0x406650  leaves the list
    void LaunchFrom(Tank* t, int power, int tilt, int angle);   // 0x406690
};

// One crater or mound, for ReplayDamage (and the network: 0x432430 sends the log). 8 bytes.
struct BlastLog {
    short x, y, z;                  // world units / 5
    BYTE  radius;                   // Weapon::Radius()
    BYTE  type;                     // WT_BLAST or WT_EARTH (others are logged and skipped)
};

typedef void (*CellFn)(Cell* c, int a);

// shots.cpp
extern Shot*    g_pShot[NUM_SHOTS];     // 0x45b628
extern int      g_nShots;               // 0x45b7b8  shots in the list
extern BlastLog g_Blasts[NUM_BLASTS];   // 0x45b7c0
extern int      g_nBlasts;              // 0x45ca80
extern int      g_nGameSpeed;           // 0x452460  shot steps per tick: 1, 10 (4 in a network game)
                                        //           once no human is left alive (Tank::Die)
void    AddShot(Shot* s);                                       // 0x406780
void    ClearShots(void);                                       // 0x4067e0
void    DrawShots(void);                                        // 0x406800
bool    OtherNapalm(Shot* s);                                   // 0x406820
bool    StepShot(Shot* s);                                      // 0x406860
bool    HitWall(Shot* s);                                       // 0x406aa0
void    BounceShot(Shot* s);                                    // 0x406b40
int     WrapShot(Shot* s);                                      // 0x406c10
void    WorldToScreen(int x, int y, int z, POINT* out);         // 0x406c80
void    WorldToScreenDepth(int x, int y, int z, POINT* out, int* depth); // 0x406d20
void    WorldToScreenGround(int x, int y, int z, int* out);     // 0x406de0  x, y, ground y
void    ClearBlastLog(void);                                    // 0x406f00
void    LogBlast(Shot* s);                                      // 0x406f10
void    BlastArea(int x, int y, int r, CellFn fn);              // 0x406fc0
void    PlanBlast(Shot* s);                                     // 0x407360
void    EmpBlast(Shot* s);                                      // 0x4073f0
void    CraterBlast(Shot* s);                                   // 0x407470
void    MoundBlast(Shot* s);                                    // 0x4074f0
void    PlanMoundBlast(Shot* s);                                // 0x407580
void    MakeMine(Shot* s);                                      // 0x407660
void    MineBlast(Mine* m);                                     // 0x407720
void    ReplayDamage(void);                                     // 0x4078b0

// fire.cpp
extern DWORD  g_dwShotFrame;            // 0x45caa0  g_nFrame when the shots last moved
extern bool   g_bPeaceShot;             // 0x45cac8  LaunchShot: the shot is a Peace weapon
extern BYTE   g_byShieldMask[20 * 20];  // 0x45cad8  depth of a shield bubble (render.cpp)
extern DDSURFACEDESC g_ddsdBigBomb;     // 0x45cc70  Art/bigbomb.bmp, locked while loaded
extern int    g_nClamp[1024];           // 0x45cce0  n below 256, else 255
extern int    g_nWobbleA[512];          // 0x45dce0  bigbomb grey to shade, a slow sine
extern int    g_nWobbleB[512];          // 0x462ae0  the same, flatter
extern BYTE*  g_pSphere;                // 0x4632e0  256x256: height of a ball, 0 outside
extern int    g_nAiMode;                // 0x452728  ComputerTurn's plan (the AI module reads it)
bool    LaunchShot(void);                                       // 0x407960
void    LaunchWarheads(Shot* s);                                // 0x407c10
void    SpawnWarheads(Shot* s, int dx, int dy);                 // 0x407c30
void    SpawnShot(Shot s, int dx, int dy);                      // 0x407d10
bool    SplitShot(Shot* s);                                     // 0x407e50
bool    SplitWarheads(Shot* s);                                 // 0x407e70
void    SpawnSplit(Shot s, int dx, int dy, int color);          // 0x407f50
void    MoveShots(void);                                        // 0x4080d0
void    GrowShot(Shot* s);                                      // 0x408170
void    BurstShot(Shot* s);                                     // 0x408200
void    FadeShot(Shot* s);                                      // 0x4082e0
void    LandShot(Shot* s);                                      // 0x408350
void    ShakeIfNear(Shot* s);                                   // 0x408460
bool    Defences(Shot* s);                                      // 0x4084e0
bool    LoadBigBomb(void);                                      // 0x408820
void    FreeBigBomb(void);                                      // 0x408890
void    BuildWobble(void);                                      // 0x408900
void    BuildSphere(void);                                      // 0x408980
void    BuildDome(void);                                        // 0x408a90
void    BuildBigDome(void);                                     // 0x408b50
void    BuildRamps(void);                                       // 0x408be0
void    BuildShieldMask(void);                                  // 0x408ca0
void    HitObjects(Shot* s, bool push);                         // 0x408da0
void    BurnObjects(Shot* s);                                   // 0x408fd0
void    JumpTank(Shot* s);                                      // 0x409130
void    MakeDecoy(Shot* s);                                     // 0x409190
void    MoveTank(int tank, int cx, int cy);                     // 0x409250
void    PushTank(int attacker, Tank* t, int cx, int cy, Weapon* w); // 0x409280
void    DamageByWeapon(int attacker, Tank* t, Weapon* w);       // 0x409520
void    DamageTank(int attacker, Tank* t, int dmg, int emp, int crit, int type); // 0x409560
int     HitShields(Tank* t, int dmg, int crit);                 // 0x409700
int     HitCoolant(Tank* t, int emp, int crit);                 // 0x4097d0
void    JoltTank(Tank* t, int n);                               // 0x409910
void    CriticalHit(Tank* t);                                   // 0x409a60
void    ShowCriticalDamage(int tank, int kind, int item, int amount); // 0x409cd0
void    CrateBonus(int tank, Object* crate);                    // 0x409e50
int     FullPower(Tank* t);                                     // 0x409f80
void    ThinkIdle(void);                                        // 0x409fb0
void    ComputerTurn(Tank* t);                                  // 0x40a040
void    DyingTurn(Tank* t);                                     // 0x40a130

// effects.cpp
void    FlowNapalm(Shot* s);                                    // 0x4139a0
bool    CoolNapalm(void);                                       // 0x413b10
void    DrawFireballB(Shot* s);                                 // 0x413b40
void    DrawFireballA(Shot* s);                                 // 0x413b60
void    DrawFireball(Shot* s, int* wobble);                     // 0x413b80
void    DrawGlowballB(Shot* s);                                 // 0x413e10
void    DrawGlowballA(Shot* s);                                 // 0x413e30
void    DrawGlowball(Shot* s, int* wobble);                     // 0x413e50
void    DrawMudball(Shot* s);                                   // 0x414100
void    DrawPeace(Shot* s, IDirectDrawSurface* surf);           // 0x414350

// render.cpp (the shot part)
void    DrawShot(Shot* s);                                      // 0x416240
void    DrawTrail(Shot* ps);                                    // 0x4162a0
void    DrawBlast(Shot* s);                                     // 0x416430
void    DrawShotHead(Shot* s);                                  // 0x4164b0
void    DrawJumperShot(Shot* s);                                // 0x416670
void    DrawDot(int x, int y, int depth, int color, int size);  // 0x4166f0
void    BlendPixel(BYTE* dst, BYTE* zb, int depth, int off, int color); // 0x416a70

#endif
