// ai.h - the computer players (original 0x40a100-0x40b2df). ComputerTurn, DyingTurn and
// ThinkIdle in fire.cpp are the glue that calls these.
//
// A computer's turn: use supplies to fill its stats, pick a plan (g_nAiMode: 0 aim at a target,
// 1 fire a Truce Sparkler straight up, 2 jump to higher ground), a target and a weapon, then aim.
// Aiming flies test shots (AiFly) without drawing them.

#ifndef AI_H
#define AI_H

struct Tank;
struct Shot;

void  AiUseSupplies(Tank* t);                                   // 0x40a100
Tank* AiPickTarget(Tank* t);                                    // 0x40a200
void  AiPickWeapon(Tank* t);                                    // 0x40a2a0  the first weapon it has
void  AiChooseWeapon(Tank* t, Tank* target);                    // 0x40a2d0
int   AiRandomJumper(Tank* t);                                  // 0x40a3c0
int   AiRandomOther(Tank* t);                                   // 0x40a420
int   AiBestWeapon(Tank* t);                                    // 0x40a480
int   AiBestNapalm(Tank* t);                                    // 0x40a560
int   AiBiggestBlast(Tank* t);                                  // 0x40a640
void  AiAimJump(Tank* t);                                       // 0x40a6b0
void  AiAimAt(Tank* t, Tank* target);                           // 0x40a8d0
bool  AiFly(Shot* s);                                           // 0x40aca0
bool  AiWantsPeace(Tank* t);                                    // 0x40ae00
bool  AiWantsJump(Tank* t);                                     // 0x40af90
bool  AiInValley(Tank* t);                                      // 0x40aff0
bool  AiCrowded(Tank* t);                                       // 0x40b030
int   AiValley(Tank* t);                                        // 0x40b060
int   ValleyDepth(int x, int y);                                // 0x40b0a0
int   AiCrowd(Tank* t);                                         // 0x40b1b0
int   Neighbours(int x, int y, int z, Tank* self);              // 0x40b200

#endif
