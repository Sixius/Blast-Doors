// shot.h - shots in flight, blasts, craters, napalm and damage (original module
// 0x409430-0x40d09f).
//
// A shot is not stepped forward frame by frame: every frame it is replayed from its launch
// values, one step per 75 ms since the launch (CatchUpShot), so its path does not depend on the
// frame rate. Positions are in 1/20 of a map cell; z is in 1/20 of a height unit.

#ifndef SHOT_H
#define SHOT_H

#include "blast.h"

struct Cell;

#pragma pack(push, 1)

// One shot or blast, 0x52 bytes. 50 live at 0x43a9b0.
struct Shot {
    BYTE  weapon;                   // +0x00  index into g_Weapons
    BYTE  color;                    // +0x01  colour column in g_lpShadeTable (Weapon::color)
    BYTE  owner;                    // +0x02  player who fired it
    BYTE  state;                    // +0x03  SS_*
    int   x;                        // +0x04
    int   y;                        // +0x08
    int   z;                        // +0x0c
    int   vx;                       // +0x10  per 75 ms step
    int   vy;                       // +0x14
    int   vz;                       // +0x18  less g_nGravity each step
    short sx;                       // +0x1c  position in the world view
    short sz;                       // +0x1e  depth (DrawJumper), or the screen y of the ground
                                    //        under the shot less 2 (DrawFlyingShot)
    short sy;                       // +0x20
    union {
        short lastSx;               // +0x22  flying: sx a frame ago (for the direction sprite)
        short radius;               //        blast: radius in pixels
    };
    short lastSy;                   // +0x24
    Cell* cell;                     // +0x26  cell under the shot
    int   x0;                       // +0x2a  launch values
    int   y0;                       // +0x2e
    int   z0;                       // +0x32
    int   vx0;                      // +0x36
    int   vy0;                      // +0x3a
    int   vz0;                      // +0x3e
    int   launch;                   // +0x42  flying: clock time at the launch; blast: a random
                                    //        phase for the flicker, 0..0x4ff
    int   blastTime;                // +0x46  clock time the blast began (or began to fade)
    int   ticks;                    // +0x4a  steps replayed by the last CatchUpShot
    int   tick;                     // +0x4e  steps replayed so far
};

#pragma pack(pop)

#define SS_FREE     0
#define SS_FLYING   1
#define SS_BLAST    2               // growing
#define SS_FADE     3               // full size, fading (or napalm burning out)

#define NUM_SHOTS   50

#define W_SHELL20       1
#define W_CLUSTER       3
#define W_ZIGZAG        8
#define W_PENETRATOR    9
#define W_CROWD         10
#define W_MUD           12
#define W_NAPALM        13
#define W_MEGANAPALM    14
#define W_ROCKETJUMP    15
#define W_HOLOJUMP      16          // a decoy jumper (HoloJumper I-III fire one or more)
#define W_SPARKLER      19

extern Shot   g_Shots[NUM_SHOTS];       // 0x43a9b0
extern int    g_nSparklers;             // 0x43b9c8  sparklers spent in a row (any other shot
                                        //           resets it): all of them means a truce
extern int    g_nShotPause;             // 0x43b9cc  frames the shots hold still after a blast
extern BYTE   g_byBlastColor[64];       // 0x43bd80
extern int    g_n489200;                // 0x489200  set to 0x30 when the human's aim was
                                        //           thrown off by a poor computer

int     FireShot(int i);                                            // 0x409430
void    FadeBlast(Shot* s);                                         // 0x4097a0
void    GrowBlast(Shot* s);                                         // 0x409800
void    ShrinkBlast(Shot* s);                                       // 0x409860
void    MoveShots(void);                                            // 0x4098d0
void    Explode(Shot* s);                                           // 0x409bd0
void    ShakeIfNear(Shot* s);                                       // 0x409ce0
void    DrawFlyingShot(Shot* s);                                    // 0x409d70
void    DrawJumper(Shot* s);                                        // 0x409ee0
void    ProjectShot(Shot* s);                                       // 0x40a060
void    RewindShot(Shot* s);                                        // 0x40a100
int     StepShot(Shot* s);                                          // 0x40a180
int     CatchUpShot(Shot* s);                                       // 0x40a3f0
void    BounceShot(Shot* s);                                        // 0x40a470
void    LaunchShot(Shot* s);                                        // 0x40a550
void    CrowdPleaser(Shot* s);                                      // 0x40a7d0
void    AddShot(Shot* s);                                           // 0x40a8c0
void    RemoveShot(Shot* s);                                        // 0x40a940
void    InitShots(void);                                            // 0x40a980
void    FreeShots(void);                                            // 0x40aa50
void    BuildDome(void);                                            // 0x40aa90
void    BuildBigDome(void);                                         // 0x40ab50
void    BuildRamps(void);                                           // 0x40abe0
void    BuildShieldDepth(void);                                     // 0x40aca0
void    SetBlastColors(BYTE w);                                     // 0x40adb0
void    CycleSparkle(void);                                         // 0x40aec0
void    DrawPuff(int x, int y, int r, BYTE depth);                  // 0x40aef0
void    FlowNapalm(void);                                           // 0x40b190
void    StartNapalm(int x, int y);                                  // 0x40b2c0
int     CoolNapalm(void);                                           // 0x40b2e0
void    BuildWobble(void);                                          // 0x40b310
void    BuildSphere(void);                                          // 0x40b390
void    DrawFireball(Shot* s);                                      // 0x40b4a0
void    DrawGlowball(Shot* s);                                      // 0x40b7b0
void    DrawMudball(Shot* s);                                       // 0x40bb00
void    DrawFireball2(Shot* s);                                     // 0x40bda0
int     LaserDefence(Shot* s);                                      // 0x40c0c0
void    ApplyCrater(Shot* s);                                       // 0x40c440
void    DigCrater(Shot* s);                                         // 0x40c730
void    RaiseMud(Shot* s);                                          // 0x40c970
void    DigMud(Shot* s);                                            // 0x40caf0
void    BurnTanks(Shot* s);                                         // 0x40cc70
void    Damage(BYTE victim, BYTE by, short blast, short burn);      // 0x40cd50
void    LandJumper(Shot* s);                                        // 0x40cf10

#endif
