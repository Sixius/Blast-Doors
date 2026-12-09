// shots.h - shots in flight and what they do when they land.
//   shots.cpp    0x405e40-0x40714f  the shot list, flight, the edge of the map, screen positions,
//                                   the craters (with a log a joining player replays)
//   fire.cpp     0x4071d0-0x409a2f  firing, warheads, the frame step, landing and bursting,
//                                   defences, damage, critical hits, crates, the fireball tables,
//                                   and the computer's turn (glue to the AI module)
//   effects.cpp  0x4131f0-0x413e3f  napalm flow and the blast drawers
// The shot drawing (0x415a80-0x4162ef) belongs to the renderer and is at the end of render.cpp.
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

// A world position or velocity (0x407d60 is its constructor).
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
    Shot(Object* o, int nWeapon, int nOwner);                   // 0x405e40  a blast where o is
    ~Shot();                                                    // 0x405ee0  leaves the list
    void LaunchFrom(Tank* t, int power, int tilt, int angle);   // 0x405f20
};

// One crater or mound, for ReplayDamage (and the network: 0x436ed0 sends the log). 8 bytes.
struct BlastLog {
    short x, y, z;                  // world units / 5
    BYTE  radius;                   // Weapon::Radius()
    BYTE  type;                     // WT_BLAST or WT_EARTH (others are logged and skipped)
};

typedef void (*CellFn)(Cell* c, int a);

// shots.cpp
extern Shot*    g_pShot[NUM_SHOTS];     // 0x4593a8
extern int      g_nShots;               // 0x459538  shots in the list
extern BlastLog g_Blasts[NUM_BLASTS];   // 0x459540
extern int      g_nBlasts;              // 0x45a800
extern int      g_nGameSpeed;           // 0x450400  shot steps per tick: 1, 10 (4 in a network game)
                                        //           once no human is left alive (Tank::Die)
void    AddShot(Shot* s);                                       // 0x406010
void    ClearShots(void);                                       // 0x406070
void    DrawShots(void);                                        // 0x406090
bool    OtherNapalm(Shot* s);                                   // 0x4060b0
bool    StepShot(Shot* s);                                      // 0x4060f0
bool    HitWall(Shot* s);                                       // 0x406330
void    BounceShot(Shot* s);                                    // 0x4063d0
int     WrapShot(Shot* s);                                      // 0x4064a0
void    WorldToScreen(int x, int y, int z, POINT* out);         // 0x406510
void    WorldToScreenDepth(int x, int y, int z, POINT* out, int* depth); // 0x4065b0
void    WorldToScreenGround(int x, int y, int z, int* out);     // 0x406670  x, y, ground y
void    ClearBlastLog(void);                                    // 0x406790
void    LogBlast(Shot* s);                                      // 0x4067a0
void    BlastArea(int x, int y, int r, CellFn fn);              // 0x406850
void    PlanBlast(Shot* s);                                     // 0x406bf0
void    EmpBlast(Shot* s);                                      // 0x406c80
void    CraterBlast(Shot* s);                                   // 0x406d00
void    MoundBlast(Shot* s);                                    // 0x406d80
void    PlanMoundBlast(Shot* s);                                // 0x406e10
void    MakeMine(Shot* s);                                      // 0x406ef0
void    MineBlast(Mine* m);                                     // 0x406fb0
void    ReplayDamage(void);                                     // 0x407140

// fire.cpp
extern DWORD  g_dwShotFrame;            // 0x45a820  g_nFrame when the shots last moved
extern bool   g_bPeaceShot;             // 0x45a848  LaunchShot: the shot is a Peace weapon
extern BYTE   g_byShieldMask[20 * 20];  // 0x45a858  depth of a shield bubble (render.cpp)
extern DDSURFACEDESC g_ddsdBigBomb;     // 0x45a9f0  Art/bigbomb.bmp, locked while loaded
extern int    g_nClamp[1024];           // 0x45aa60  n below 256, else 255
extern int    g_nWobbleA[512];          // 0x45ba60  bigbomb grey to shade, a slow sine
extern int    g_nWobbleB[512];          // 0x460860  the same, flatter
extern BYTE*  g_pSphere;                // 0x461060  256x256: height of a ball, 0 outside
extern int    g_nAiMode;                // 0x4506c8  ComputerTurn's plan (the AI module reads it)
bool    LaunchShot(void);                                       // 0x4071f0
void    LaunchWarheads(Shot* s);                                // 0x4074a0
void    SpawnWarheads(Shot* s, int dx, int dy);                 // 0x4074c0
void    SpawnShot(Shot s, int dx, int dy);                      // 0x4075a0
bool    SplitShot(Shot* s);                                     // 0x4076e0
bool    SplitWarheads(Shot* s);                                 // 0x407700
void    SpawnSplit(Shot s, int dx, int dy, int color);          // 0x4077e0
void    MoveShots(void);                                        // 0x407960
void    GrowShot(Shot* s);                                      // 0x407a00
void    BurstShot(Shot* s);                                     // 0x407a90
void    FadeShot(Shot* s);                                      // 0x407b70
void    LandShot(Shot* s);                                      // 0x407be0
void    ShakeIfNear(Shot* s);                                   // 0x407cf0
bool    Defences(Shot* s);                                      // 0x407d70
bool    LoadBigBomb(void);                                      // 0x4080b0
void    FreeBigBomb(void);                                      // 0x408120
void    BuildWobble(void);                                      // 0x408190
void    BuildSphere(void);                                      // 0x408210
void    BuildDome(void);                                        // 0x408320
void    BuildBigDome(void);                                     // 0x4083e0
void    BuildRamps(void);                                       // 0x408470
void    BuildShieldMask(void);                                  // 0x408530
void    HitObjects(Shot* s, bool push);                         // 0x408630
void    BurnObjects(Shot* s);                                   // 0x408860
void    JumpTank(Shot* s);                                      // 0x4089c0
void    MakeDecoy(Shot* s);                                     // 0x408a20
void    MoveTank(int tank, int cx, int cy);                     // 0x408ae0
void    PushTank(int attacker, Tank* t, int cx, int cy, Weapon* w); // 0x408b10
void    DamageByWeapon(int attacker, Tank* t, Weapon* w);       // 0x408db0
void    DamageTank(int attacker, Tank* t, int dmg, int emp, int crit, int type); // 0x408df0
int     HitShields(Tank* t, int dmg, int crit);                 // 0x408f90
int     HitCoolant(Tank* t, int emp, int crit);                 // 0x409060
void    JoltTank(Tank* t, int n);                               // 0x4091a0
void    CriticalHit(Tank* t);                                   // 0x4092f0
void    ShowCriticalDamage(int tank, int kind, int item, int amount); // 0x409560
void    CrateBonus(int tank, Object* crate);                    // 0x4096e0
int     FullPower(Tank* t);                                     // 0x409810
void    ThinkIdle(void);                                        // 0x409840
void    ComputerTurn(Tank* t);                                  // 0x4098d0
void    DyingTurn(Tank* t);                                     // 0x4099c0

// effects.cpp
void    FlowNapalm(Shot* s);                                    // 0x4131f0
bool    CoolNapalm(void);                                       // 0x413360
void    DrawFireballB(Shot* s);                                 // 0x413390
void    DrawFireballA(Shot* s);                                 // 0x4133b0
void    DrawFireball(Shot* s, int* wobble);                     // 0x4133d0
void    DrawGlowballB(Shot* s);                                 // 0x413660
void    DrawGlowballA(Shot* s);                                 // 0x413680
void    DrawGlowball(Shot* s, int* wobble);                     // 0x4136a0
void    DrawMudball(Shot* s);                                   // 0x413950
void    DrawPeace(Shot* s, IDirectDrawSurface* surf);           // 0x413ba0

// render.cpp (the shot part)
void    DrawShot(Shot* s);                                      // 0x415a80
void    DrawTrail(Shot* ps);                                    // 0x415ae0
void    DrawBlast(Shot* s);                                     // 0x415c70
void    DrawShotHead(Shot* s);                                  // 0x415cf0
void    DrawJumperShot(Shot* s);                                // 0x415eb0
void    DrawDot(int x, int y, int depth, int color, int size);  // 0x415f30
void    BlendPixel(BYTE* dst, BYTE* zb, int depth, int off, int color); // 0x4162b0

#endif
