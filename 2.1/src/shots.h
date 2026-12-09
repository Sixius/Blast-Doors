// shots.h - shots in flight and what they do when they land.
//   shots.cpp    0x4065c0-0x40793f  the shot list, flight, the edge of the map, screen positions,
//                                   the craters (with a log a joining player replays)
//   fire.cpp     0x407940-0x40a18f  firing, warheads, the frame step, landing and bursting,
//                                   defences, damage, critical hits, crates, the fireball tables,
//                                   and the computer's turn (glue to the AI module)
//   effects.cpp  0x4139d0-0x41462f  napalm flow and the blast drawers
// The shot drawing (0x416280-0x416aef) belongs to the renderer and is at the end of render.cpp.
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

// A world position or velocity (0x4084c0 is its constructor).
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
    Shot(Object* o, int nWeapon, int nOwner);                   // 0x4065c0  a blast where o is
    ~Shot();                                                    // 0x406660  leaves the list
    void LaunchFrom(Tank* t, int power, int tilt, int angle);   // 0x4066a0
};

// One crater or mound, for ReplayDamage (and the network: 0x432550 sends the log). 8 bytes.
struct BlastLog {
    short x, y, z;                  // world units / 5
    BYTE  radius;                   // Weapon::Radius()
    BYTE  type;                     // WT_BLAST or WT_EARTH (others are logged and skipped)
};

typedef void (*CellFn)(Cell* c, int a);

// shots.cpp
extern Shot*    g_pShot[NUM_SHOTS];     // 0x45bcd8
extern int      g_nShots;               // 0x45be68  shots in the list
extern BlastLog g_Blasts[NUM_BLASTS];   // 0x45be70
extern int      g_nBlasts;              // 0x45d130
extern int      g_nGameSpeed;           // 0x452450  shot steps per tick: 1, 10 (4 in a network game)
                                        //           once no human is left alive (Tank::Die)
void    AddShot(Shot* s);                                       // 0x406790
void    ClearShots(void);                                       // 0x4067f0
void    DrawShots(void);                                        // 0x406810
bool    OtherNapalm(Shot* s);                                   // 0x406830
bool    StepShot(Shot* s);                                      // 0x406870
bool    HitWall(Shot* s);                                       // 0x406ab0
void    BounceShot(Shot* s);                                    // 0x406b50
int     WrapShot(Shot* s);                                      // 0x406c20
void    WorldToScreen(int x, int y, int z, POINT* out);         // 0x406c90
void    WorldToScreenDepth(int x, int y, int z, POINT* out, int* depth); // 0x406d30
void    WorldToScreenGround(int x, int y, int z, int* out);     // 0x406df0  x, y, ground y
void    ClearBlastLog(void);                                    // 0x406f10
void    LogBlast(Shot* s);                                      // 0x406f20
void    BlastArea(int x, int y, int r, CellFn fn);              // 0x406fd0
void    PlanBlast(Shot* s);                                     // 0x407370
void    EmpBlast(Shot* s);                                      // 0x407400
void    CraterBlast(Shot* s);                                   // 0x407480
void    MoundBlast(Shot* s);                                    // 0x407500
void    PlanMoundBlast(Shot* s);                                // 0x407590
void    MakeMine(Shot* s);                                      // 0x407670
void    MineBlast(Mine* m);                                     // 0x407730
void    ReplayDamage(void);                                     // 0x4078c5

// fire.cpp
extern DWORD  g_dwShotFrame;            // 0x45d150  g_nFrame when the shots last moved
extern bool   g_bPeaceShot;             // 0x45d178  LaunchShot: the shot is a Peace weapon
extern BYTE   g_byShieldMask[20 * 20];  // 0x45d188  depth of a shield bubble (render.cpp)
extern DDSURFACEDESC g_ddsdBigBomb;     // 0x45d320  Art/bigbomb.bmp, locked while loaded
extern int    g_nClamp[1024];           // 0x45d390  n below 256, else 255
extern int    g_nWobbleA[512];          // 0x45e390  bigbomb grey to shade, a slow sine
extern int    g_nWobbleB[512];          // 0x463190  the same, flatter
extern BYTE*  g_pSphere;                // 0x463990  256x256: height of a ball, 0 outside
extern int    g_nAiMode;                // 0x452718  ComputerTurn's plan (the AI module reads it)
bool    LaunchShot(void);                                       // 0x407960
void    LaunchWarheads(Shot* s);                                // 0x407c10
void    SpawnWarheads(Shot* s, int dx, int dy);                 // 0x407c30
void    SpawnShot(Shot s, int dx, int dy);                      // 0x407d10
bool    SplitShot(Shot* s);                                     // 0x407e50
bool    SplitWarheads(Shot* s);                                 // 0x407e70
void    SpawnSplit(Shot s, int dx, int dy, int color);          // 0x407f50
void    MoveShots(void);                                        // 0x4080c0
void    GrowShot(Shot* s);                                      // 0x408160
void    BurstShot(Shot* s);                                     // 0x4081f0
void    FadeShot(Shot* s);                                      // 0x4082d0
void    LandShot(Shot* s);                                      // 0x408340
void    ShakeIfNear(Shot* s);                                   // 0x408450
bool    Defences(Shot* s);                                      // 0x4084d0
bool    LoadBigBomb(void);                                      // 0x408810
void    FreeBigBomb(void);                                      // 0x408880
void    BuildWobble(void);                                      // 0x4088f0
void    BuildSphere(void);                                      // 0x408970
void    BuildDome(void);                                        // 0x408a80
void    BuildBigDome(void);                                     // 0x408b40
void    BuildRamps(void);                                       // 0x408bd0
void    BuildShieldMask(void);                                  // 0x408c90
void    HitObjects(Shot* s, bool push);                         // 0x408d90
void    BurnObjects(Shot* s);                                   // 0x408fc0
void    JumpTank(Shot* s);                                      // 0x409120
void    MakeDecoy(Shot* s);                                     // 0x409180
void    MoveTank(int tank, int cx, int cy);                     // 0x409240
void    PushTank(int attacker, Tank* t, int cx, int cy, Weapon* w); // 0x409270
void    DamageByWeapon(int attacker, Tank* t, Weapon* w);       // 0x409510
void    DamageTank(int attacker, Tank* t, int dmg, int emp, int crit, int type); // 0x409550
int     HitShields(Tank* t, int dmg, int crit);                 // 0x4096f0
int     HitCoolant(Tank* t, int emp, int crit);                 // 0x4097c0
void    JoltTank(Tank* t, int n);                               // 0x409900
int     CriticalHit(Tank* t);                                   // 0x409a50  FAN: returns the kind, -1 for none
void    ShowCriticalDamage(int tank, int kind, int item, int amount); // 0x409cc0
void    CrateBonus(int tank, Object* crate);                    // 0x409e40
int     FullPower(Tank* t);                                     // 0x409f70
void    ThinkIdle(void);                                        // 0x409fa0
void    ComputerTurn(Tank* t);                                  // 0x40a030
void    DyingTurn(Tank* t);                                     // 0x40a120

// effects.cpp
void    FlowNapalm(Shot* s);                                    // 0x4139d0
bool    CoolNapalm(void);                                       // 0x413b50
void    DrawFireballB(Shot* s);                                 // 0x413b80
void    DrawFireballA(Shot* s);                                 // 0x413ba0
void    DrawFireball(Shot* s, int* wobble);                     // 0x413bc0
void    DrawGlowballB(Shot* s);                                 // 0x413e50
void    DrawGlowballA(Shot* s);                                 // 0x413e70
void    DrawGlowball(Shot* s, int* wobble);                     // 0x413e90
void    DrawMudball(Shot* s);                                   // 0x414140
void    DrawPeace(Shot* s, IDirectDrawSurface* surf);           // 0x414390

// render.cpp (the shot part)
void    DrawShot(Shot* s);                                      // 0x416280
void    DrawTrail(Shot* ps);                                    // 0x4162e0
void    DrawBlast(Shot* s);                                     // 0x416470
void    DrawShotHead(Shot* s);                                  // 0x4164f0
void    DrawJumperShot(Shot* s);                                // 0x4166b0
void    DrawDot(int x, int y, int depth, int color, int size);  // 0x416730
void    BlendPixel(BYTE* dst, BYTE* zb, int depth, int off, int color); // 0x416ab0

#endif
