// infopanel.h - the control panel that slides up from the bottom of the battle screen
// (original module 0x412190-0x413cf0). Its pages: 0 see, 1 players, 2 weapons, 3 aim,
// 4-7 items (one page per item group).

#ifndef INFOPANEL_H
#define INFOPANEL_H

#include "blast.h"

// The panel's top left on the screen; clicks are passed on relative to it.
#define PANEL_X     0x78
#define PANEL_Y     0x15a

extern int   g_nPanelPage;          // 0x430608  page shown, -1 none
extern int   g_nPanelTarget;        // 0x43060c  page wanted, -1 to slide down
extern DWORD g_dwSeeMask;           // 0x430648  bit per player: draw its aim line (page 0)
extern int   g_nPanelSlide;         // 0x488674  slide position, 0 down .. 0x7e up
extern int   g_nWeaponScroll;       // 0x48867c  first weapon row shown (page 2)
extern int   g_nWeaponMark;         // 0x488680  weapon row highlighted (page 2)
extern int   g_nWeaponScrollMax;    // 0x488684
extern short g_nPanelPlayer;        // 0x488688  turn-order slot shown on page 1
extern int   g_bPanelUp;            // 0x489260  the panel is up (it covers y >= PANEL_Y)

void    DrawInfoPanel(int full);                                    // 0x412190  full 0: aim page bearing only
void    HidePanel(void);                                            // 0x413c70
void    ShowPanelPage(int page);                                    // 0x413ca0

#endif
