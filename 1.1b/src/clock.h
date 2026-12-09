// clock.h - the battle clock and the angle of a vector (original 0x407f80-0x40811f).
// The Clock methods are __thiscall in the original; here they take the clock first.

#ifndef CLOCK_H
#define CLOCK_H

#include "battle.h"

int     CreateClock(Clock** pp);                    // 0x407f80
Clock*  Clock_Init(Clock* c);                       // 0x407fe0
int     Clock_Elapsed(Clock* c);                    // 0x407ff0  ms since the reset
int     Clock_FrameTime(Clock* c);                  // 0x408000  ms between the last two ticks
int     Clock_Since(Clock* c, int t);               // 0x408010  Elapsed() - t
void    Clock_Tick(Clock* c);                       // 0x408020
int     Clock_Reset(Clock* c);                      // 0x408040
unsigned short Angle(int a, int b);                 // 0x408060

#endif
