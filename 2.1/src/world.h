// world.h - the battlefield: a 128x128 grid of cells (0x465070) and its generator.
//   world.cpp   0x410b60-0x412c5f  the terrain generator (13 kinds of map)
//
// The grid is the same as 1.1b's, with the cell packed into 14 bytes. World coordinates are
// CELL_UNITS per cell; a cell's screen position (sx, sy) is filled in by the view code each time
// the view turns.

#ifndef WORLD_H
#define WORLD_H

#include <windows.h>

#define MAP_SIZE    128
#define CELL_UNITS  20              // world units per cell (x, y and z)

// Cell.type
enum {
    CT_LAND, CT_WATER, CT_SCORCHED, CT_BURNING, CT_GROWTH, CT_GROWTH2, CT_TOWN, CT_ROAD,
    CT_PAVED,                       // 8: the straight strips of 0x412af0
    CT_PEAK                         // 9: the stepped hills of 0x4123a0
};

#pragma pack(push, 1)
struct Cell {
    BYTE  shade;                    // +0x00  slope brightness
    BYTE  occupant;                 // +0x01
    BYTE  type;                     // +0x02  CT_*
    BYTE  depth;                    // +0x03  depth-buffer value of the cell's pixels
    BYTE  height;                   // +0x04  0..127
    BYTE  drawHeight;               // +0x05  height scaled by the view tilt
    BYTE  newHeight;                // +0x06  height once the blasts land; the generator's scratch
    BYTE  burn;                     // +0x07  napalm, 0..60
    BYTE  burnHeight;               // +0x08  napalm as drawn
    BYTE  outside;                  // +0x09  1 outside the round arena (radius 63)
    short sx;                       // +0x0a  screen position in the world view
    short sy;                       // +0x0c
};
#pragma pack(pop)

extern Cell g_Map[MAP_SIZE][MAP_SIZE];          // 0x465070  [x][y]
extern int  g_nTiltZ;                           // 0x45d14c  height-to-screen scale, 10-bit fixed

inline Cell& CellAt(int x, int y) { return g_Map[x / CELL_UNITS][y / CELL_UNITS]; }

// Clamps a height to 0..127, the way every generator step stores one.
inline void SetHeight(BYTE* h, int v) { *h = v < 0 ? 0 : v < 0x80 ? (BYTE)v : 0x7f; }

void CreateMap(void);                                           // 0x410b60
void BuildDamage(DWORD seed, int style);                        // 0x410c90  the map again, for a joining player
void BuildFoothills(void);                                      // 0x410d90  heights 32-95
void BuildHighlands(void);                                      // 0x410e10  heights 0-127
void BuildLowlands(void);                                       // 0x410e90  heights 0-63
void BuildDesert(void);                                           // 0x410f10
void BuildJungle(void);                                          // 0x4110f0
void BuildGoons(void);                                           // 0x411230
void BuildButtes(void);                                          // 0x411390
void BuildGopher(void);                                         // 0x411470
void BuildMound(void);                                           // 0x411560
void BuildBowl(void);                                            // 0x411680
void BuildCross(void);                                          // 0x4117f0
void MakeHeights(int base, int range);                          // 0x411920
void Roughen(void);                                             // 0x411d50
void Smooth(void);                                              // 0x411da0
void SaveHeights(void);                                         // 0x411ee0
void MarkArena(void);                                           // 0x411f10
void PlantGrowth(void);                                         // 0x411fc0
void AddVillage(int x, int y);                                   // 0x412120
void MakePeak(int x, int y, int h);                             // 0x4123a0
void PlaceCrates(void);                                         // 0x4124b0
void PlaceMines(void);                                          // 0x4125b0
void DigCrater(int x, int y);                                   // 0x412690
void FlattenDisc(int x, int y, int h, int r);                   // 0x412790
void MakeRoad(int x, int y, int dir);                           // 0x412870
void MakeTrail(int x, int y, int dir);                          // 0x4129a0
void MakeStrip(int x, int y, int dir, int h);                   // 0x412af0

#endif
