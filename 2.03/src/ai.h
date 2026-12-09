// ai.h - the computer players (original 0x40a870-0x40ba5f). ComputerTurn, DyingTurn and
// ThinkIdle in fire.cpp are the glue that calls these.
//
// A computer's turn: use supplies to fill its stats, pick a plan (g_nAiMode: 0 aim at a target,
// 1 fire a Truce Sparkler straight up, 2 jump to higher ground), a target and a weapon, then aim.
// Aiming flies test shots (AiFly) without drawing them.

#ifndef AI_H
#define AI_H

struct Tank;
struct Shot;

void  AiUseSupplies(Tank* t);                                   // 0x40a870
Tank* AiPickTarget(Tank* t);                                    // 0x40a970
void  AiPickWeapon(Tank* t);                                    // 0x40aa10  the first weapon it has
void  AiChooseWeapon(Tank* t, Tank* target);                    // 0x40aa40
int   AiRandomJumper(Tank* t);                                  // 0x40ab30
int   AiRandomOther(Tank* t);                                   // 0x40ab90
int   AiBestWeapon(Tank* t);                                    // 0x40abf0
int   AiBestNapalm(Tank* t);                                    // 0x40acd0
int   AiBiggestBlast(Tank* t);                                  // 0x40adb0
void  AiAimJump(Tank* t);                                       // 0x40ae20
void  AiAimAt(Tank* t, Tank* target);                           // 0x40b050
bool  AiFly(Shot* s);                                           // 0x40b420
bool  AiWantsPeace(Tank* t);                                    // 0x40b580
bool  AiWantsJump(Tank* t);                                     // 0x40b710
bool  AiInValley(Tank* t);                                      // 0x40b770
bool  AiCrowded(Tank* t);                                       // 0x40b7b0
int   AiValley(Tank* t);                                        // 0x40b7e0
int   ValleyDepth(int x, int y);                                // 0x40b820
int   AiCrowd(Tank* t);                                         // 0x40b930
int   Neighbours(int x, int y, int z, Tank* self);              // 0x40b980

#endif
