// clock.cpp - the battle clock and the angle of a vector (original 0x407f80-0x40811f).

#include "blast.h"
#include "battle.h"
#include "clock.h"
#include "present.h"

Clock* g_pClock;                    // 0x43a99c
int    g_nGravity = 10;             // 0x42d848
int    g_nViewTilt = 0x2d;          // 0x42d84c
int    g_nViewAngle;                // 0x4885f4

// 0x407f80
// Called once at start-up with &g_pClock.
int CreateClock(Clock** pp)
{
    Clock* c = (Clock*)operator new(0xc);
    if (c == NULL)
        c = NULL;
    else
        c = Clock_Init(c);
    *pp = c;
    return 0;
}

// 0x407fe0
Clock* Clock_Init(Clock* c)
{
    Clock_Reset(c);
    return c;
}

// 0x407ff0
int Clock_Elapsed(Clock* c)
{
    return c->now - c->start;
}

// 0x408000
int Clock_FrameTime(Clock* c)
{
    return c->now - c->last;
}

// 0x408010
int Clock_Since(Clock* c, int t)
{
    return Clock_Elapsed(c) - t;
}

// 0x408020
void Clock_Tick(Clock* c)
{
    c->last = c->now;
    c->now = timeGetTime();
    Clock_Elapsed(c);
}

// 0x408040
int Clock_Reset(Clock* c)
{
    DWORD t = timeGetTime();
    c->start = t;
    c->now = t;
    c->last = t;
    return 0;
}

// 0x408060
// The angle in degrees (0-360) whose tangent is a/b, by searching the quadrant in the tangent
// table.
unsigned short Angle(int a, int b)
{
    if (a == 0)
        return (b >= 0) ? 0 : 0xb4;
    if (b == 0)
        return (a >= 0) ? 0x5a : 0x10e;
    unsigned short base;
    if (a < 1)
        base = (b < 1) ? 0xb4 : 0x10e;
    else
        base = (b < 1) ? 0x5a : 0;
    int ratio = (a << 10) / b;
    int best = g_nTan1024[(short)base] - ratio;
    if (best < 0)
        best = -best;
    unsigned short result = base;
    short last = base + 0x5a;
    for (unsigned short k = base + 1; (short)k <= last; k++) {
        int d = g_nTan1024[(short)k] - ratio;
        if (d < 0)
            d = -d;
        if (d < best) {
            best = d;
            result = k;
        }
    }
    return result;
}
