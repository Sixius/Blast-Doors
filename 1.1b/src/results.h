// results.h - the round results screen (original module 0x418d30-0x41993f): screen mode 5.

#ifndef RESULTS_H
#define RESULTS_H

#include "blast.h"

void    EndRound(void);                                             // 0x418d30  screen mode 5
void    CreateResultsButtons(void);                                 // 0x418e70
void    FreeResults(void);                                          // 0x418fd0
void    DestroyResultsButtons(void);                                // 0x419030
void    SpiralWipe(void);                                           // 0x419090
void    ScoreRound(void);                                           // 0x419200
LRESULT ResultsWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam); // 0x419430
void    DrawResults(void);                                          // 0x4195b0

#endif
