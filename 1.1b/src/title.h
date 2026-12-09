// title.h - the title sequence: logo, bunker doors closing on the title, credits
// (original 0x41b380-0x41bc1f).

#ifndef TITLE_H
#define TITLE_H

extern short g_nDoorRight[480];     // 0x488a70  per row: width of the bunker to the right of the opening
extern int   g_nTitleFrame;         // 0x488e30  doors closed by 8 pixels per frame; 40 = shut
extern short g_nDoorLeft[480];      // 0x488e38  per row: x where the opening starts
extern int   g_nTitleState;         // 0x4891f8  0 logo, 1 doors closing, 2 credits shown
extern View* g_pTitleView;          // 0x4891fc  "bunker" while the doors are measured, then "title"
extern int   g_bMciBusy;            // 0x48925c  cleared on MM_MCINOTIFY

int     ShowTitle(void);                                            // 0x41b380
void    StartTitleDoors(void);                                      // 0x41b400
void    FreeTitleView(void);                                        // 0x41b5c0
LRESULT TitleWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);    // 0x41b600
void    DrawTitleFrame(void);                                       // 0x41b7e0
void    FadeOut(int steps);                                         // 0x41bac0
void    FadeIn(int steps);                                          // 0x41bb70

#endif
