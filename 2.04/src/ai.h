// ai.h - the computer players (original 0x40a860-0x40baef). ComputerTurn, DyingTurn and
// ThinkIdle in fire.cpp are the glue that calls these.
//
// A computer's turn: use supplies to fill its stats, pick a plan (g_nAiMode: 0 aim at a target,
// 1 fire a Truce Sparkler straight up, 2 jump to higher ground), a target and a weapon, then aim.
// Aiming flies test shots (AiFly) without drawing them.

#ifndef AI_H
#define AI_H

struct Object;
struct Tank;
struct Shot;

void  AiUseSupplies(Tank* t);                                   // 0x40a860
Object* AiPickTarget(Tank* t);                                  // 0x40a960  a tank, a decoy or a crate
void  AiPickWeapon(Tank* t);                                    // 0x40aa40  the first weapon it has
void  AiChooseWeapon(Tank* t, Object* target);                  // 0x40aa70
int   AiRandomJumper(Tank* t);                                  // 0x40aba0
int   AiRandomOther(Tank* t);                                   // 0x40ac00
int   AiBestWeapon(Tank* t);                                    // 0x40ac60
int   AiBestNapalm(Tank* t);                                    // 0x40ad50
int   AiBiggestBlast(Tank* t);                                  // 0x40ae30
void  AiAimJump(Tank* t);                                       // 0x40aeb0
void  AiAimAt(Tank* t, Object* target);                         // 0x40b0d0
bool  AiFly(Shot* s);                                           // 0x40b4a0
bool  AiWantsPeace(Tank* t);                                    // 0x40b600
bool  AiWantsJump(Tank* t);                                     // 0x40b7a0
bool  AiInValley(Tank* t);                                      // 0x40b800
bool  AiCrowded(Tank* t);                                       // 0x40b840
int   AiValley(Tank* t);                                        // 0x40b870
int   ValleyDepth(int x, int y);                                // 0x40b8b0
int   AiCrowd(Tank* t);                                         // 0x40b9c0
int   Neighbours(int x, int y, int z, Tank* self);              // 0x40ba10

#endif
