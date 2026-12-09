// terrain.h - the terrain renderer (original module 0x40d0a0-0x40ea0f), hand-written assembly.

#ifndef TERRAIN_H
#define TERRAIN_H

#include "battle.h"

struct Cell;

// Lowest screen row drawn so far in each column of the terrain view (view.cpp). Cells are
// drawn front to back; each draws only the part of its column above this, then raises it.
extern short g_nHorizon[VIEW_W];    // 0x4881d0

// Draws one map cell into g_pTerrainBits and g_pDepthBits. Cells outside the arena, or whose
// screen y is above row 0x18, are skipped. Takes its argument on the stack (cdecl).
extern "C" void DrawCell(void);                                     // 0x40d0a0
#define DRAW_CELL(c)    ((void (__cdecl*)(Cell*))DrawCell)(c)

#endif
