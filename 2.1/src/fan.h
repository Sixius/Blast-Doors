// fan.h - Blast Doors 2.1 fan patch: display scaling, window handling and options.
//
// This is new code; it does not correspond to anything in the original exe.
// Everything else in src/ is the 2.04 reconstruction, with the fan patch's changes marked
// "FAN:".

#pragma once
#include <windows.h>

enum { FAN_SCALE_INTEGER, FAN_SCALE_FIT, FAN_SCALE_STRETCH };

struct FanOptions {
    int  scale;         // FAN_SCALE_*                                    Scale=integer|fit|stretch
    bool smooth;        // smooth (halftone) instead of sharp pixels      Filter=sharp|smooth
    bool fullscreen;    // borderless full screen on the current monitor  Fullscreen=0|1
    bool sidebarRight;  // battle toolbar on the right                    Sidebar=left|right
    bool pauseInactive; // pause the game while the window is inactive    PauseWhenInactive=0|1
    bool musicNext;     // play the next song when one ends               MusicContinues=0|1
    bool originalRules; // 2.04's game rules (for network games with 2.04)  OriginalRules=0|1
                        //   off: Warehouse Baffles works, critical hits 0-2 work, radiation 600
    bool rememberOrder; // round 1 starts from the last game's round-1 order  RememberOrder=0|1
    int  aiSpeed;       // computer players' shots fly this many times faster AiSpeed=1..10
    bool storeSounds;   // a sound when something is bought in the store  StoreSounds=0|1
    bool artFilter;     // the title, garage and backdrops without dither specks  ArtFilter=0|1
    bool smoothBattle;  // battle frames per refresh while shots fly; shells between steps  SmoothBattle=0|1
    int  winX, winY;    // window position (client area), CW_USEDEFAULT = centred
    int  winW, winH;    // client size; 0 = pick from the desktop size
};
extern FanOptions g_Fan;

void FanExeFile(const char* name, char* out, int size);    // name beside Blast.exe
void FanLoadSettings(void);         // [FanPatch] section of Blast.ini; before the window
void FanSaveSettings(void);         // after SaveSettings (which rewrites the file)
int  FanShotSpeed(void);            // the steps a shot takes per tick: g_nGameSpeed or AiSpeed
bool FanAiHurry(void);              // a computer player's turn in a local game with AiSpeed > 1
class Panel;
void FanPanelBlended(Panel* p, IDirectDrawSurface* dst);   // store.cpp: solid pictures on the form
bool FanBattleWheel(int x, int y, int notches);            // battle.cpp: the wheel over the panel
void FanSetSidebar(bool right);
void FanFilterArt(IDirectDrawSurface* s);   // a just-loaded background: ArtFilter
void FanTitleImages(void);          // title.cpp: the back buffer holds the pictures: filter them
void FanTitleText(void);            // title.cpp: the text is drawn: lay it over, unfiltered
void FanTitleFrame(const void** bits, const BITMAPINFO** bmi);   // present.cpp
void FanFrameTimer(bool on);        // store, entry, results: frames from FanFramePump
void FanFramePump(void);            // the message loops call it between messages
void FanIdleWait(void);
DWORD FanBattleClock(void);         // ms for the battle's step clock (g_nFrame = this / 60)
struct Shot;
struct Vec3;
void FanShotDrawPos(const Shot* s, Vec3* out);  // render.cpp: where to draw a flying shell
bool FanFrameUnchanged(const void* bits, int pitch);  // present.cpp: the window already shows it
void FanFrameStale(void);           // the window may differ from the last frame             // and this when no message is waiting
bool FanBattleInterFrame(void);     // battle.cpp: a drawn-only frame while the panel slides     // the battle sidebar left or right (F9, Options)
void FanIniGet(const char* key, char* out, int size);     // [FanPatch] key, "" if none
void FanIniPut(const char* key, const char* value);
void FanInitProcess(void);          // DPI awareness; call first thing in WinMain

// The window: style and size at creation, and the messages the fan patch handles itself.
void FanCreateWindowRect(DWORD* style, int* x, int* y, int* w, int* h);
bool FanWindowMessage(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam, LRESULT* result);
void FanToggleFullscreen(void);
#define WM_FAN_MUSICDONE (WM_APP + 0x21)    // posted by the MIDI callback when a song ends

// Game <-> window coordinates.
void FanMapMouse(UINT msg, LPARAM* lParam);     // rewrites a mouse message's client position
void FanCursorPos(POINT* pt, bool clamp);       // the cursor in game (640x480) coordinates
bool FanScaling(void);                          // false when the frame is drawn 1:1 at 0,0

// Presenting: copy the w x h block at (sx, sy) of the 640x480 back buffer to game position
// (gx, gy) of the window, scaled. bits/bmi describe the locked back buffer.
void FanPresentBlock(HDC hdc, const void* bits, const BITMAPINFO* bmi,
                     int gx, int gy, int w, int h, int sx, int sy);
void FanPaintBorders(HDC hdc);                  // black outside the game picture

void FanScreenshot(void);                       // F12: Screenshots\blastNNNN.bmp
struct IDirectDrawSurface;
IDirectDrawSurface* FanMakeHelpPicture(void);   // a drawn Help frame (HelpDlg.bmp is empty)
void FanHelpOpened(bool open);                  // the Help dialog opened / closed
void FanF1(void);                               // F1: the Help dialog
