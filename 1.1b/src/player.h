// player.h - the players: records, the computer players' aiming and shopping, and drawing the
// tanks and the effects around them (original module 0x4060e0-0x407f7f).

#ifndef PLAYER_H
#define PLAYER_H

#include "blast.h"

class Pen;

#pragma pack(push, 1)

// One player, 0xca bytes. Eight live at 0x43a348; the store works on a copy (g_StorePlayer).
struct Player {
    char  name[32];         // +0x00
    char  message[64];      // +0x20  the speech balloon: a quip, last words or typed chat
    BYTE  bHuman;           // +0x60
    BYTE  color;            // +0x61  tank colour (GradientRect ramp); shuffled by InitPlayers
    BYTE  ammo[20];         // +0x62  count per Weapon (250 at most); [19] is 0xff: unlimited sparklers
    BYTE  items[12];        // +0x76  count per Item
    BYTE  flags;            // +0x82  1: has aimed and fires this frame, 2: has upgrade 4,
                            //        4: has upgrade 5 (set when the order is done)
    BYTE  upgrades;         // +0x83  bit per Upgrade
    BYTE  state;            // +0x84  PS_ALIVE, PS_DEAD or PS_DYING
    BYTE  unknown85;        // +0x85
    int   unknown86;        // +0x86
    int   prestige;         // +0x8a
    int   cash;             // +0x8e  money left to spend
    int   unknown92;        // +0x92
    int   ammoCost;         // +0x96  money in ammo[]
    int   itemCost;         // +0x9a  money in items[]
    int   upgradeCost;      // +0x9e  money in upgrades
    int   bearing;          // +0xa2  degrees, 360 at the start of a game
    int   elevation;        // +0xa6  degrees, 45 at the start (90 straight up)
    int   power;            // +0xaa  firing charge, 50 at the start; the structure left caps it
    int   weapon;           // +0xae  index into g_Weapons
    int   stat[4];          // +0xb2  structure, shield, computer, coolant (STAT_*), from
                            //        g_nTankStat; refilled by items (Item::kind selects the stat)
    int   x;                // +0xc2  position on the 128x128 map
    int   y;                // +0xc6
};

#pragma pack(pop)

#define PS_ALIVE    0
#define PS_DEAD     1
#define PS_DYING    2               // hit: fires one last shot, then dies

#define STAT_STRUCTURE  0
#define STAT_SHIELD     1
#define STAT_COMPUTER   2
#define STAT_COOLANT    3

extern Player g_Players[8];                     // 0x43a348

extern int*   g_pFlameFrames;                   // 0x43a998  32 random flame frames (DrawFlame)
extern BYTE   g_byShieldDepth[400];             // 0x43b9e0  20x20 depth bulge of the shield bubble (built by
                                                //           BuildShieldDepth)

void    ComputerTurn(int i);                                        // 0x4060e0
void    LastShot(int i);                                            // 0x4062c0
int     UseItem(int i, int item);                                   // 0x406360
int     PickTarget(Player* p, int self);                            // 0x406400
int     AimAt(Player* p, Player* target);                           // 0x4064d0
void    AimAnywhere(Player* p);                                     // 0x4066a0
int     TraceShot(Player* p, int bearing, int elevation, int power, int* landing); // 0x406850
void    InitPlayers(void);                                          // 0x4069f0
void    RandomOrder(Player* p);                                     // 0x406c90  random shopping
void    DefaultOrder(Player* p);                                    // 0x406ee0  balanced shopping
void    DrawTank(Pen* pen, int x, int y, BYTE z, int i);            // 0x407100
void    DrawShot(int x, int y, BYTE z, int frame);                  // 0x407550
void    DrawShield(int x, int y, int z, int i);                     // 0x4076e0
void    DrawSpark(int x, int y, int z);                             // 0x407960
void    DrawFlame(int x, int y, int z, int seed);                   // 0x407b60
void    DrawBlast(int x, int y, int z, unsigned frame);             // 0x407da0

#endif
