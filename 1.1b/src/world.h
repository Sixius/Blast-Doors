// world.h - the battlefield: a 128x128 grid of cells, and the terrain generator that fills it
// (original module 0x410570-0x4110cf).

#ifndef WORLD_H
#define WORLD_H

#include "blast.h"

#define MAP_SIZE    128
#define NO_PLAYER   8               // Cell::occupant when no tank stands on the cell

#pragma pack(push, 1)

// One cell, 0x11 bytes. The grid is indexed [x][y].
struct Cell {
    BYTE  shade;                    // +0x00  100 + slope brightness (MakeShading)
    BYTE  occupant;                 // +0x01  player standing here, NO_PLAYER if none
    BYTE  type;                     // +0x02  ground kind: 0 land, 1 water (height 0), 2 scorched,
                                    //        3 burning, 4/5 two kinds of growth, 6 town, 7 road
    BYTE  depth;                    // +0x03  depth of the cell in the view (the depth buffer value
                                    //        of its pixels); Smooth uses it as scratch
    BYTE  height;                   // +0x04  0..127
    BYTE  drawHeight;               // +0x05  height as drawn: height scaled by the view tilt
    BYTE  newHeight;                // +0x06  height once the blasts in flight land (craters are
                                    //        dug here first, then copied to height)
    BYTE  burn;                     // +0x07  napalm on the cell, 0..60
    BYTE  burnHeight;               // +0x08  napalm as drawn
    int   outside;                  // +0x09  1 outside the round arena (radius 63)
    short sx;                       // +0x0d  screen position of the cell in the world view
    short sy;                       // +0x0f
};

#pragma pack(pop)

extern Cell  g_Map[MAP_SIZE][MAP_SIZE];         // 0x443310
extern int   g_nAlive;                          // 0x487310  players not dead (follows the grid)

void    NewWorld(void);                                             // 0x410570
void    MakeHeights(void);                                          // 0x4105a0
void    DiamondStep(int step, short stride, short range);           // 0x410740
void    SquareStep(short step, int stride, short range);            // 0x410880
void    Roughen(void);                                              // 0x4109a0
void    Smooth(void);                                               // 0x410a00
void    MarkArena(void);                                            // 0x410af0
void    PlantGrowth(void);                                          // 0x410bc0
void    BuildTown(void);                                            // 0x410cd0
void    BuildRoad(short x, short y, short dirA, short dirB);        // 0x410f10
void    MakeShading(void);                                          // 0x411020

#endif
