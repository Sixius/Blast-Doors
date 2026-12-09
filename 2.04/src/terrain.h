// terrain.h - the terrain renderer's assembly (terrain.cpp).

#ifndef TERRAIN_H
#define TERRAIN_H

struct Cell;

// Draws one map cell into g_pTerrainBits and g_pDepthBits. Cells outside the arena, or whose
// screen y is above row 0x18, are skipped. Takes its argument on the stack (cdecl).
extern "C" void DrawCell(void);                                     // 0x414d70
#define DRAW_CELL(c)    ((void (__cdecl*)(Cell*))DrawCell)(c)

#endif
