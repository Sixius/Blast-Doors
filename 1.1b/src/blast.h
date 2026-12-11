// blast.h - shared declarations for the Blast Doors 1.1b reconstruction.
//
// Every function and global carries the address it occupies in the original Blast.exe
// (SHA-256 31fa94b6...6ae683, MSVC 5.0, 1997-09-09). Names are mine; addresses are facts.
// Changes made only so the game runs on Windows 11 are marked "WIN11:".

#ifndef BLAST_H
#define BLAST_H

#define DIRECTDRAW_VERSION 0x0300   // the game was built against DirectX 3 (IDirectDraw, IDirectDrawSurface v1)
#define DIRECTSOUND_VERSION 0x0300
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <mmsystem.h>
#include <ddraw.h>
#include <dsound.h>

class Palette;
class Surface;
class View;

// ---------------------------------------------------------------------------
// Screen geometry

#define SCREEN_WIDTH   640
#define SCREEN_HEIGHT  480
#define SCREEN_BPP     8

// ---------------------------------------------------------------------------
// Globals (address in the original image)

extern HINSTANCE            g_hInstance;          // 0x489208
extern HWND                 g_hWnd;               // 0x438cc8
extern int                  g_bFullScreen;        // 0x432028  (1 in the original; 0 unless BD_ORIGINAL)
extern int                  g_nWindowWidth;       // 0x42b698  (initialised to -1)
extern int                  g_nWindowHeight;      // 0x42b69c  (initialised to -1)

extern LPDIRECTDRAW         g_lpDD;               // 0x434f64
extern LPDIRECTDRAWSURFACE  g_lpDDSPrimary;       // 0x434f68
extern LPDIRECTDRAWCLIPPER  g_lpDDClipper;        // 0x434f6c
extern DDSURFACEDESC        g_ddsdPrimary;        // 0x434ef8
extern BITMAPINFO*          g_lpScreenBmi;        // 0x438cd0  640x480x8 top-down DIB header + palette

extern Palette*             g_pPalette;           // 0x4885f8  game palette (BLASTCOLORS)
extern Palette*             g_pGrayPalette;       // 0x4885fc  grey ramp
extern View*                g_pScreen;            // 0x439a00  640x480 work surface
extern View*                g_pStuff;             // 0x439a14  BDbitmap\stuff.bmp
extern View*                g_pSprites;           // 0x439a18  BDbitmap\sprites.bmp
extern View*                g_pDamage;            // 0x439a1c  BDbitmap\damage.bmp

extern HCURSOR              g_hCurArrow;          // 0x4399fc
extern HCURSOR              g_hCurDrag;           // 0x438ccc
extern HCURSOR              g_hCurScan;           // 0x436100

extern int                  g_bSound;             // 0x438cd4  DirectSound available
extern int                  g_nScreenMode;        // 0x489250  selects the per-screen window procedure

extern BYTE*                g_lpFonts[5];         // 0x488698  five bitmap fonts (see LoadFonts)

// Colour tables built from the palette (BuildColorTables, 0x411af0)
extern BYTE*                g_lpInvertTable;      // 0x488600  256: nearest colour to the RGB complement
extern BYTE*                g_lpBlendTable;       // 0x488604  256x256 blend
extern BYTE*                g_lpShadeTable;       // 0x488608  32x256: 0-15 towards black, 16-31 towards white
extern BYTE g_clrYellow1, g_clrYellow2, g_clrYellow3, g_clrYellow4;  // 0x48860c..0x488618
extern BYTE g_clrOrange1, g_clrOrange2, g_clrOrange3, g_clrOrange4;  // 0x48861c..0x488628
extern BYTE g_clrRed1,    g_clrRed2,    g_clrRed3,    g_clrRed4;     // 0x48862c..0x488638
extern BYTE g_clrGreen1,  g_clrGreen2,  g_clrGreen3,  g_clrGreen4;   // 0x48863c..0x488648
extern BYTE g_clrBlue1,   g_clrBlue2,   g_clrBlue3,   g_clrBlue4;    // 0x48864c..0x488658
extern BYTE g_clr48865c;                          // 0x48865c  set to 0x20
extern BYTE g_clrWhite;                           // 0x488660
extern BYTE g_clr488664;                          // 0x488664  set to 0
extern BYTE g_clr488668;                          // 0x488668  set to 0xff

// ---------------------------------------------------------------------------
// blast.cpp - start-up, DirectDraw environment, window, fonts, shut-down

BOOL    InitDirectDraw(void);                                   // 0x401000
void    ReleaseDirectDraw(void);                                // 0x401020
void    GetPrimaryDesc(void);                                   // 0x401040
HRESULT CreatePrimaryFullScreen(HWND hWnd);                     // 0x401060
HRESULT CreatePrimaryWindowed(HWND hWnd);                       // 0x4010b0
HRESULT CreatePrimary(HWND hWnd, int fullScreen);               // 0x401140
HRESULT CreateOffscreenSurface(LPDIRECTDRAWSURFACE* lplpDDS, int width, int height); // 0x4011a0
void    RestorePrimary(void);                                   // 0x401250
void    CreateScreenBitmapInfo(void);                           // 0x401270
int     PrepareDDrawEnviron(HWND hWnd, int fullScreen);         // 0x401350
BYTE*   LockSurfaceBits(LPDIRECTDRAWSURFACE lpDDS);             // 0x4014a0
void    DrawQuarterDIB(HDC hdc);                                // 0x401a70
int     InitEnvironment(void);                                  // 0x401d70
int     Game_Init(void);                                        // 0x401e80
void    Game_Shutdown(void);                                    // 0x401f90
int     FatalError(const char* msg);                            // 0x401fb0
int     CreateMainWindow(void);                                 // 0x401ff0
void    LoadCursors(void);                                      // 0x402130
int     LoadBitmapBits(HGLOBAL* lphBits, LPCSTR name);          // 0x402180
int     LoadFonts(LPCSTR name);                                 // 0x402270
WORD    GetBit(const BYTE* row, short x);                       // 0x4024a0
void    FreeScreenBitmapInfo(void);                             // 0x402560
void    LoadSounds(void);                                       // 0x4024d0
void    InitSubsystems(void);                                   // 0x402550
void    FreeSounds(void);                                       // 0x402580
void    FreeFonts(void);                                        // 0x4025e0

// main.cpp
LRESULT CALLBACK MainWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam); // 0x41bf60

// palette.cpp
void    BuildColorTables(void);                                 // 0x411af0

// crt.cpp - behaviour of the MSVC 5.0 runtime the game depends on
int     bd_rand(void);                                          // 0x41d800
void    bd_srand(unsigned int seed);                            // 0x41d7f0
void    DDTrace(HRESULT hr);                                    // 0x41dad0  empty in the release build

// ---------------------------------------------------------------------------
// Help dialog (blast.cpp)

extern BYTE* g_pHelpBits;                                       // 0x434f78  help page bits
extern BITMAPINFO* g_pHelpBmi;                                  // 0x435f24  help page DIB header
int     ShowHelpDialog(HWND hWnd);                              // 0x4014d0  help dialog (BDtext\help.txt)

#include "present.h"
#include "title.h"
#include "entry.h"

#endif
