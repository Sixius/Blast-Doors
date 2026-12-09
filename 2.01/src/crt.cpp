// crt.cpp - parts of the statically linked MSVC 5.0 runtime whose exact behaviour matters.
// Everything else the game takes from the C runtime is used through the modern CRT.

#include "blast.h"

static unsigned long s_randSeed = 1;        // 0x45653c

// 0x43be00
void bd_srand(unsigned int seed)
{
    s_randSeed = seed;
}

// 0x43be10  MSVC rand(): the sequence the game sees for a given seed is part of its behaviour.
int bd_rand(void)
{
    s_randSeed = s_randSeed * 214013L + 2531011L;
    return (int)((s_randSeed >> 16) & 0x7fff);
}

// 0x404900  a bare RET in the release build: a debug trace compiled out. It is also used as an
// empty virtual function in several vtables.
void Trace(const char* /*fmt*/, ...)
{
}


