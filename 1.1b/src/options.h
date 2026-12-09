// options.h - the options dialog (original module 0x404300-0x4050df).

#ifndef OPTIONS_H
#define OPTIONS_H

#include "blast.h"

struct OptArea;

INT_PTR ShowOptions(int inGame);                                    // 0x404300  Esc / Options
INT_PTR CALLBACK OptionsDlgProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam); // 0x404340
void    DrawOptions(void);                                          // 0x4048f0
void    DrawSlider(const OptArea* a, int volume);                   // 0x404960
void    OptionsPress(HWND hDlg, int x, int y);                      // 0x4049e0
int     InArea(const POINT* pt, const int* rc);                     // 0x404b40  rc: x, y, w, h
int     SliderValue(int dx);                                        // 0x404b80
void    SetVolume(HWND hDlg, int slider, int volume);               // 0x404bc0
void    OptionsRelease(HWND hDlg, int x, int y);                    // 0x404c80
void    OptionsDrag(HWND hDlg, int x, int y);                       // 0x404e70
void    PaintOptions(HDC hdc);                                      // 0x405020

#endif
