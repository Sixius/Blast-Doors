// blast.cpp - start-up, DirectDraw environment, main window, fonts and shut-down
// and the help dialog (original 0x401000-0x4025ff).

#include <stdio.h>
#include <string.h>
#include <io.h>
#include <fcntl.h>
#include "surface.h"
#include "sound.h"
#include "music.h"
#include "panel.h"
#include "battle.h"
#include "clock.h"
#include "shot.h"
#include "text.h"
#include "pen.h"

// ---------------------------------------------------------------------------
// Globals

HINSTANCE           g_hInstance;                    // 0x489208
HWND                g_hWnd;                         // 0x438cc8
#ifdef BD_ORIGINAL
int                 g_bFullScreen = 1;              // 0x432028
#else
// WIN11: windowed by default (requested for the reconstruction; the original is 1, full-screen).
// The original already supports a window: when the primary surface is not 8-bit, PresentRect
// (0x40ead0) draws with GDI StretchDIBits, and the palette fades are skipped.
int                 g_bFullScreen = 0;              // 0x432028
#endif
int                 g_nWindowWidth = -1;            // 0x42b698
int                 g_nWindowHeight = -1;           // 0x42b69c

LPDIRECTDRAW        g_lpDD;                         // 0x434f64
LPDIRECTDRAWSURFACE g_lpDDSPrimary;                 // 0x434f68
LPDIRECTDRAWCLIPPER g_lpDDClipper;                  // 0x434f6c
DDSURFACEDESC       g_ddsdPrimary;                  // 0x434ef8
BITMAPINFO*         g_lpScreenBmi;                  // 0x438cd0

Palette*            g_pPalette;                     // 0x4885f8
Palette*            g_pGrayPalette;                 // 0x4885fc
View*               g_pScreen;                      // 0x439a00
View*               g_pStuff;                       // 0x439a14
View*               g_pSprites;                     // 0x439a18
View*               g_pDamage;                      // 0x439a1c

HCURSOR             g_hCurArrow;                    // 0x4399fc
HCURSOR             g_hCurDrag;                     // 0x438ccc
HCURSOR             g_hCurScan;                     // 0x436100

int                 g_bSound;                       // 0x438cd4
int                 g_nScreenMode;                  // 0x489250

BYTE*               g_lpFonts[5];                   // 0x488698

Sound               g_sndStrike[20];                // 0x436108
Sound               g_sndFire[20];                  // 0x4376e8
Sound               g_sndUI[12];                    // 0x438cd8

// Sound names (0x42b6a0, 0x42b6f0, 0x42b740). Weapons 16-19 share one sound except the last.
static const char* const s_fireNames[20] = {
    "fire1", "fire2", "fire3", "fire4", "fire5", "fire6", "fire7", "fire8", "fire9", "fire10",
    "fire11", "fire12", "fire13", "fire14", "fire15", "fire16", "fire16", "fire16", "fire16", "fire17",
};
static const char* const s_strikeNames[20] = {
    "strike1", "strike2", "strike3", "strike4", "strike5", "strike6", "strike7", "strike8",
    "strike9", "strike10", "strike11", "strike12", "strike13", "strike14", "strike15",
    "strike16", "strike16", "strike16", "strike16", "strike17",
};
static const char* const s_uiNames[12] = {
    "click", "laser20", "laser50", "tech1", "tech2", "tech3", "tech4", "tech5", "tech6",
    "tech9", "tech10", "tech11",
};

// ---------------------------------------------------------------------------
// DirectDraw

// 0x401000
BOOL InitDirectDraw(void)
{
    return DirectDrawCreate(NULL, &g_lpDD, NULL) == DD_OK;
}

// 0x401020
void ReleaseDirectDraw(void)
{
    if (g_lpDD != NULL) {
        g_lpDD->Release();
        g_lpDD = NULL;
    }
}

// 0x401040
void GetPrimaryDesc(void)
{
    g_ddsdPrimary.dwSize = sizeof(DDSURFACEDESC);
    g_lpDDSPrimary->GetSurfaceDesc(&g_ddsdPrimary);
}

// 0x401060
HRESULT CreatePrimaryFullScreen(HWND hWnd)
{
    DDSURFACEDESC ddsd;
    memset(&ddsd, 0, sizeof(ddsd));     // the original sets only these three fields
    ddsd.dwSize = sizeof(ddsd);
    ddsd.dwFlags = DDSD_CAPS;
    ddsd.ddsCaps.dwCaps = DDSCAPS_PRIMARYSURFACE;
    HRESULT hr = g_lpDD->CreateSurface(&ddsd, &g_lpDDSPrimary, NULL);
    if (hr != DD_OK)
        return hr;
    GetPrimaryDesc();
    return DD_OK;
}

// 0x4010b0
HRESULT CreatePrimaryWindowed(HWND hWnd)
{
    DDSURFACEDESC ddsd;
    memset(&ddsd, 0, sizeof(ddsd));
    ddsd.dwSize = sizeof(ddsd);
    ddsd.dwFlags = DDSD_CAPS;
    ddsd.ddsCaps.dwCaps = DDSCAPS_PRIMARYSURFACE;
    HRESULT hr = g_lpDD->CreateSurface(&ddsd, &g_lpDDSPrimary, NULL);
    if (hr != DD_OK)
        return hr;
    hr = g_lpDD->CreateClipper(0, &g_lpDDClipper, NULL);
    if (hr != DD_OK)
        return hr;
    hr = g_lpDDClipper->SetHWnd(0, hWnd);
    if (hr != DD_OK)
        return hr;
    hr = g_lpDDSPrimary->SetClipper(g_lpDDClipper);
    if (hr != DD_OK)
        return hr;
    GetPrimaryDesc();
    return DD_OK;
}

// 0x401140  (re)create the primary surface. Note: mode 0 is the clipped variant.
HRESULT CreatePrimary(HWND hWnd, int fullScreen)
{
    if (g_lpDDClipper != NULL) {
        g_lpDDClipper->Release();
        g_lpDDClipper = NULL;
    }
    if (g_lpDDSPrimary != NULL) {
        g_lpDDSPrimary->Release();
        g_lpDDSPrimary = NULL;
    }
    if (fullScreen == 0)
        return CreatePrimaryWindowed(hWnd);
    return CreatePrimaryFullScreen(hWnd);
}

// 0x4011a0  8-bit system-memory surface with source colour key 0
HRESULT CreateOffscreenSurface(LPDIRECTDRAWSURFACE* lplpDDS, int width, int height)
{
    DDSURFACEDESC ddsd;
    memset(&ddsd, 0, sizeof(ddsd));     // the original leaves the unused fields uninitialised
    ddsd.dwSize = sizeof(ddsd);
    ddsd.dwFlags = DDSD_CAPS | DDSD_HEIGHT | DDSD_WIDTH | DDSD_PIXELFORMAT;
    ddsd.dwHeight = height;
    ddsd.dwWidth = width;
    ddsd.ddsCaps.dwCaps = DDSCAPS_OFFSCREENPLAIN | DDSCAPS_SYSTEMMEMORY;
    ddsd.ddpfPixelFormat.dwSize = sizeof(DDPIXELFORMAT);
    ddsd.ddpfPixelFormat.dwFlags = DDPF_PALETTEINDEXED8 | DDPF_RGB;
    ddsd.ddpfPixelFormat.dwRGBBitCount = 8;
    HRESULT hr = g_lpDD->CreateSurface(&ddsd, lplpDDS, NULL);
    DDCOLORKEY ck;
    ck.dwColorSpaceLowValue = 0;
    ck.dwColorSpaceHighValue = 0;
    (*lplpDDS)->SetColorKey(DDCKEY_SRCBLT, &ck);
    return hr;
}

// 0x401250
void RestorePrimary(void)
{
    g_lpDDSPrimary->Restore();
    g_pPalette->Attach(g_lpDDSPrimary);
}

// 0x401270  BITMAPINFO for a 640x480 top-down 8-bit DIB using the game palette
void CreateScreenBitmapInfo(void)
{
    g_lpScreenBmi = (BITMAPINFO*)GlobalAlloc(GMEM_FIXED, sizeof(BITMAPINFOHEADER) + 256 * sizeof(RGBQUAD));
    g_lpScreenBmi->bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    g_lpScreenBmi->bmiHeader.biWidth = SCREEN_WIDTH;
    g_lpScreenBmi->bmiHeader.biHeight = -SCREEN_HEIGHT;
    g_lpScreenBmi->bmiHeader.biPlanes = 1;
    g_lpScreenBmi->bmiHeader.biBitCount = 8;
    g_lpScreenBmi->bmiHeader.biCompression = 0;
    g_lpScreenBmi->bmiHeader.biSizeImage = 0;
    g_lpScreenBmi->bmiHeader.biXPelsPerMeter = 0;
    g_lpScreenBmi->bmiHeader.biYPelsPerMeter = 0;
    g_lpScreenBmi->bmiHeader.biClrUsed = 0;
    g_lpScreenBmi->bmiHeader.biClrImportant = 0;
    for (int i = 0; i < 256; i++) {
        g_lpScreenBmi->bmiColors[i].rgbRed   = g_pPalette->entries[i].peRed;
        g_lpScreenBmi->bmiColors[i].rgbGreen = g_pPalette->entries[i].peGreen;
        g_lpScreenBmi->bmiColors[i].rgbBlue  = g_pPalette->entries[i].peBlue;
        // rgbReserved is left as GlobalAlloc returned it
    }
}

// 0x401350  cooperative level, display mode, primary surface, palettes and colour tables
int PrepareDDrawEnviron(HWND hWnd, int fullScreen)
{
    if (fullScreen) {
        MoveWindow(hWnd, 0, 0, GetSystemMetrics(SM_CXSCREEN), GetSystemMetrics(SM_CYSCREEN), TRUE);
        g_lpDD->SetCooperativeLevel(hWnd, DDSCL_EXCLUSIVE | DDSCL_FULLSCREEN);
        g_lpDD->SetDisplayMode(SCREEN_WIDTH, SCREEN_HEIGHT, SCREEN_BPP);
    } else {
        g_lpDD->SetCooperativeLevel(hWnd, DDSCL_NORMAL);
    }

    // The original always asks for the clipped primary, even in full screen.
    if (CreatePrimary(hWnd, 0) != DD_OK)
        return 0;

    CreatePaletteObject(&g_pPalette);
    g_pPalette->Load("BLASTCOLORS", NULL);

    // Grey ramp. Entry i gets level i+1, so entry 255 wraps to 0.
    CreatePaletteObject(&g_pGrayPalette);
    for (int i = 1; i <= 256; i++) {
        g_pGrayPalette->entries[i - 1].peRed   = (BYTE)i;
        g_pGrayPalette->entries[i - 1].peGreen = (BYTE)i;
        g_pGrayPalette->entries[i - 1].peBlue  = (BYTE)i;
    }

    HDC hdc;
    g_lpDDSPrimary->GetDC(&hdc);
    SelectPalette(hdc, g_pPalette->hPal, FALSE);
    RealizePalette(hdc);
    g_lpDDSPrimary->ReleaseDC(hdc);

    g_pPalette->Attach(g_lpDDSPrimary);
    CreateScreenBitmapInfo();
    SetActiveWindow(hWnd);
    BuildColorTables();
    return 1;
}

// 0x4014a0
BYTE* LockSurfaceBits(LPDIRECTDRAWSURFACE lpDDS)
{
    DDSURFACEDESC ddsd;
    ddsd.dwSize = sizeof(ddsd);
    if (lpDDS->Lock(NULL, &ddsd, DDLOCK_WAIT, NULL) != DD_OK)
        return NULL;
    return (BYTE*)ddsd.lpSurface;
}

// ---------------------------------------------------------------------------
// The help dialog (Help on the entry screen, HELP!!! in the store, ? in battle): pages of
// pictures with labelled buttons that lead to other pages, and text from BDtext\help.txt.
// Left click on a button follows it, right click goes back.

#pragma pack(push, 1)
struct HelpPage {                   // 0x13c bytes
    const char* picture;            // +0x00  bitmap drawn first (its own rectangle), or NULL
    short       text;               // +0x04  block of help.txt to show, -1 none
    short       nButtons;           // +0x06
    int         textX, textY;       // +0x08
    RECT        button[10];         // +0x10
    const char* label[10];          // +0xb0
    POINT       lineTo[10];         // +0xd8  each button has a line from its centre to here
    short       target[10];         // +0x128 page the button leads to
};
#pragma pack(pop)

#include "helpdata.h"

BYTE*       g_pHelpBits;            // 0x434f78  locked bits of the help page (320x240)
static char* s_pHelpLines[1000];    // 0x434f80  each line of help.txt (in s_pHelpText)
static short s_nHistory;            // 0x435f20  pages visited, for the right click
BITMAPINFO* g_pHelpBmi;             // 0x435f24  DIB header for painting the page
static short s_nBackPage[24];       // 0x435f28
static int   s_nHelpX, s_nHelpY;    // 0x435f50  where the dialog is (WM_MOVE); never read
static short s_nBlockLines[100];    // 0x435f58  lines in each block of help.txt
static short s_nHelpPage;           // 0x436020
static short s_nBlockFirst[100];    // 0x436028  first line of each block
static HWND  s_hHelpDlg;            // 0x4360f0
static char* s_pHelpText;           // 0x4360f4  help.txt, lines ended in place
static View* s_pHelpView;           // 0x4360f8  the page being shown
static View* s_pHelpPicture;        // 0x4360fc  the page's picture

static INT_PTR CALLBACK HelpDlgProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam);
static void DrawHelpPage(int unused);
static void HelpClick(int x, int y);
static int  LoadHelpText(LPCSTR path);

// 0x4014d0
int ShowHelpDialog(HWND hWnd)
{
    s_pHelpView = new View(320, 240);
    s_pHelpView->surface->SetBitsPointer((void**)&g_pHelpBits);
    if (!s_pHelpView->surface->locked)
        s_pHelpView->surface->Lock();
    g_pHelpBmi = (BITMAPINFO*)GlobalAlloc(GMEM_FIXED, 0x428);
    memcpy(g_pHelpBmi, g_lpScreenBmi, 0x428);
    g_pHelpBmi->bmiHeader.biWidth = 320;
    g_pHelpBmi->bmiHeader.biHeight = -240;
    if (!LoadHelpText("BDtext\\help.txt"))
        return 0;                   // QUIRK: the view and the header are not freed
    s_nHistory = 0;
    DialogBoxParamA(g_hInstance, "helpDlog", hWnd, HelpDlgProc, 0);
    GlobalFree(s_pHelpText);
    GlobalFree(g_pHelpBmi);
    delete s_pHelpView;             // QUIRK: the last picture is kept until the next time
    return 1;
}

// 0x401620
static INT_PTR CALLBACK HelpDlgProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg) {
    case WM_MOVE:
        s_nHelpX = lParam & 0xffff;
        s_nHelpY = (DWORD)lParam >> 16;
        return 1;

    case WM_PAINT: {
        PAINTSTRUCT ps;
        DrawQuarterDIB(BeginPaint(hDlg, &ps));
        EndPaint(hDlg, &ps);
        return 1;
    }

    case WM_CLOSE:
        EndDialog(hDlg, 0);
        return 1;

    case WM_INITDIALOG: {
        s_hHelpDlg = hDlg;
        int cx = GetSystemMetrics(SM_CXSCREEN);
        int cy = GetSystemMetrics(SM_CYSCREEN);
        // QUIRK: centred on the screen, not on the game window.
#ifndef BD_ORIGINAL
        // WIN11: 0x144 x 0x108 fitted Windows 95's caption and borders round the 320x240
        // page; today's are bigger and cut off the bottom, so size the window from the page.
        RECT rw = { 0, 0, 320, 240 };
        AdjustWindowRectEx(&rw, GetWindowLongA(hDlg, GWL_STYLE), FALSE, GetWindowLongA(hDlg, GWL_EXSTYLE));
        SetWindowPos(hDlg, NULL, (cx - 0x144) / 2, (cy - 0xf4) / 2, rw.right - rw.left, rw.bottom - rw.top, SWP_SHOWWINDOW);
#else
        SetWindowPos(hDlg, NULL, (cx - 0x144) / 2, (cy - 0xf4) / 2, 0x144, 0x108, SWP_SHOWWINDOW);
#endif
        SetFocus(hDlg);
        ShowWindow(hDlg, SW_SHOWNORMAL);
        s_nHelpPage = 0;
        DrawHelpPage(1);
        return 1;
    }

    case WM_LBUTTONDOWN:
        HelpClick(lParam & 0xffff, (DWORD)lParam >> 16);
        return 1;

    case WM_RBUTTONDOWN:
        if (s_nHistory != 0) {
            s_nHistory--;
            s_nHelpPage = s_nBackPage[s_nHistory];
            DrawHelpPage(1);
        }
        return 1;
    }
    return 0;
}

// 0x4017c0
static void DrawHelpPage(int /*unused*/)
{
    Pen pen(g_pHelpBits, 320, 240);
    HelpPage* pg = &s_HelpPages[s_nHelpPage];
    pen.font = 2;
    s_pHelpView->Fill(0x3f);
    if (s_pHelpPicture != NULL) {
        delete s_pHelpPicture;
        s_pHelpPicture = NULL;
    }
    if (pg->picture != NULL) {
        g_pPalette->LoadView(&s_pHelpPicture, pg->picture, NULL);
        RECT rc = s_pHelpPicture->rc;
        s_pHelpView->BltFrom(&rc, s_pHelpPicture, &rc, DDBLT_WAIT, NULL);
    }
    pen.color = 0x18;
    for (short i = 0; i < pg->nButtons; i++) {
        RECT* r = &pg->button[i];
        pen.MoveTo((r->left + r->right) / 2, (r->top + r->bottom) / 2);
        pen.LineTo3(pg->lineTo[i].x, pg->lineTo[i].y);
    }
    pen.color = 0x2c;
    for (short i = 0; i < pg->nButtons; i++) {
        RECT* r = &pg->button[i];
        pen.FillRect(r->left, r->top, r->right, r->bottom, 0x3f);
        pen.FrameRect(r->left, r->top, r->right, r->bottom);
        short w = pen.StringWidth(pg->label[i]);
        pen.MoveTo((r->right + r->left - w) / 2, r->top + 1);
        pen.DrawString(pg->label[i]);
    }
    if (pg->text >= 0) {
        short n = s_nBlockLines[pg->text];
        short first = s_nBlockFirst[pg->text];
        int x = pg->textX;
        int y = pg->textY;
        for (short k = 0; k < n; k++) {
            if ((short)y > 0xe8)
                break;
            pen.MoveTo(x, (short)y);
            pen.DrawString(s_pHelpLines[k + first]);
            y += 12;
        }
    }
    InvalidateRect(s_hHelpDlg, NULL, FALSE);
}

// 0x401a70  draw the help page (320x240) through GDI
void DrawQuarterDIB(HDC hdc)
{
    SelectPalette(hdc, g_pPalette->hPal, FALSE);
    RealizePalette(hdc);
    StretchDIBits(hdc, 0, 0, 320, 240, 0, 0, 320, 240, g_pHelpBits, g_pHelpBmi, DIB_RGB_COLORS, SRCCOPY);
}

// 0x401ad0
// A click on a button that leads to another page goes there, remembering this one.
static void HelpClick(int x, int y)
{
    HelpPage* pg = &s_HelpPages[s_nHelpPage];
    short n = pg->nButtons;
    short i;
    for (i = 0; i < n; i++) {
        POINT pt = { x, y };
        if (PtInRect(&pg->button[i], pt))
            break;
    }
    if (i == n)
        return;
    short to = pg->target[i];
    if (to == s_nHelpPage)
        return;
    PlaySfx(&g_sndUI[0]);
    s_nBackPage[s_nHistory++] = s_nHelpPage;    // QUIRK: no check against the 24 entries
    s_nHelpPage = to;
    DrawHelpPage(1);
}

// 0x401b90
// Reads help.txt and splits it into lines (ended at CR LF) and blocks (ended by a line that
// starts with '~'). QUIRK: no limit on the 100 blocks or 1000 lines.
static int LoadHelpText(LPCSTR path)
{
    int fd = _open(path, _O_RDONLY | _O_BINARY);
    if (fd == -1) {
        memset(s_nBlockLines, 0, sizeof s_nBlockLines);
        return 0;
    }
    long size = _filelength(fd);
    if (size < 0) {
        _close(fd);
        return 0;
    }
    s_pHelpText = (char*)GlobalAlloc(GMEM_FIXED, size);
    if (s_pHelpText == NULL) {
        _close(fd);
        return 0;
    }
    _read(fd, s_pHelpText, size);
    _close(fd);

    int i = 0;
    int line = 0;
    int block = 0;
    while (i < size) {
        short n = 0;
        s_nBlockFirst[block] = (short)line;
        while (i < size) {
            s_pHelpLines[line] = s_pHelpText + i;
            char c = s_pHelpText[i];
            if (c == '~')
                break;
            // QUIRK: reads one byte past the end when the last line has no CR.
            do {
                if (c == '\r')
                    break;
                c = s_pHelpText[i + 1];
                i++;
            } while (i < size);
            if (i < size) {
                s_pHelpText[i] = 0;
                i += 2;
            }
            n++;
            line++;
        }
        i += 3;                     // past "~\r\n"
        s_nBlockLines[block] = n;
        block++;
    }
    return 1;
}

// ---------------------------------------------------------------------------
// Start-up and shut-down

// 0x401d70
int InitEnvironment(void)
{
    if (!InitDirectDraw())
        return FatalError("Unable to Install DirectDraw");
    if (!CreateMainWindow())
        return FatalError("Unable to Create Window");
    if (!PrepareDDrawEnviron(g_hWnd, g_bFullScreen))
        return FatalError("Unable to Prepare DDraw Environ");
    g_bSound = Sound_Init(g_hWnd);
    g_pScreen = new View(SCREEN_WIDTH, SCREEN_HEIGHT);
    CreateClock(&g_pClock);
    return 1;
}

// 0x401e80
int Game_Init(void)
{
    if (!InitEnvironment())
        return 0;
    if (!LoadFonts("fonts"))
        return FatalError("Unable to Load Fonts");

    g_pPalette->LoadView(&g_pStuff, "stuff", NULL);
    if (!g_pStuff->surface->locked)
        g_pStuff->surface->Lock();
    g_pPalette->LoadView(&g_pSprites, "sprites", NULL);
    if (!g_pSprites->surface->locked)
        g_pSprites->surface->Lock();
    g_pPalette->LoadView(&g_pDamage, "damage", NULL);
    if (!g_pDamage->surface->locked)
        g_pDamage->surface->Lock();

    LoadToolAnim();
    bd_srand(timeGetTime());
    LoadSounds();
    BuildTrigTables();
    LoadCursors();
    InitSubsystems();
    SetActiveWindow(g_hWnd);
    SetCursor(g_hCurArrow);
    if (!ShowTitle())
        return FatalError("Unable to Prepare Title");
    return 1;
}

// 0x401f90
void Game_Shutdown(void)
{
    Music_Shutdown();
    FreeFonts();
    FreeScreenBitmapInfo();
    FreeSounds();
    FreeTexts();
    FreeShots();
}

// 0x401fb0
int FatalError(const char* msg)
{
    char buf[256];
    sprintf(buf, "ERROR: %s", msg);
    MessageBoxA(g_hWnd, buf, "ERROR - EXIT", MB_OK);
    return 0;
}

// 0x401ff0
int CreateMainWindow(void)
{
    WNDCLASSA wc;
    wc.style = 0;
    wc.lpfnWndProc = MainWndProc;
    wc.cbClsExtra = 0;
    wc.cbWndExtra = 0;
    wc.hInstance = g_hInstance;
    wc.hIcon = LoadIconA(NULL, IDI_APPLICATION);
    wc.hCursor = NULL;
    wc.hbrBackground = NULL;
    wc.lpszMenuName = NULL;
    wc.lpszClassName = "MAIN CLASS";
    if (!RegisterClassA(&wc))
        return 0;

    DWORD style = g_bFullScreen ? WS_POPUP : (WS_CAPTION | WS_SYSMENU);
    RECT rc;
    rc.left = 0;
    rc.top = 0;
    rc.right = SCREEN_WIDTH;
    rc.bottom = SCREEN_HEIGHT;
    AdjustWindowRectEx(&rc, style, FALSE, 0);
    g_nWindowWidth = rc.right - rc.left;
    g_nWindowHeight = rc.bottom - rc.top;
    g_hWnd = CreateWindowExA(0, "MAIN CLASS", "Blast Doors", style,
                             g_bFullScreen ? 0 : 160, g_bFullScreen ? 0 : 16,
                             g_nWindowWidth, g_nWindowHeight,
                             NULL, NULL, g_hInstance, NULL);
    if (g_hWnd == NULL)
        return 0;
    ShowWindow(g_hWnd, SW_SHOWNORMAL);
    InvalidateRect(g_hWnd, NULL, FALSE);
    SetFocus(g_hWnd);
    return 1;
}

// 0x402130
void LoadCursors(void)
{
    g_hCurArrow = LoadCursorA(g_hInstance, "BD_ARROW");
    g_hCurDrag  = LoadCursorA(g_hInstance, "BD_DRAG");
    g_hCurScan  = LoadCursorA(g_hInstance, "BD_SCAN");
}

// 0x402180  copy the pixel bits of a BITMAP resource into a new global block
int LoadBitmapBits(HGLOBAL* lphBits, LPCSTR name)
{
    char path[256];
    GetModuleFileNameA(NULL, path, sizeof(path));
    HMODULE hMod = LoadLibraryA(path);
    if (hMod == NULL)
        return 0;
    HRSRC hRes = FindResourceA(hMod, name, RT_BITMAP);
    if (hRes == NULL)
        return 0;
    HGLOBAL hData = LoadResource(hMod, hRes);
    if (hData == NULL)
        return 0;
    const BITMAPINFOHEADER* bih = (const BITMAPINFOHEADER*)LockResource(hData);
    int nColors = bih->biClrUsed;
    int size = bih->biBitCount * bih->biWidth * bih->biHeight / 8;
    if (*lphBits != NULL)
        GlobalFree((HGLOBAL)lphBits);   // sic: frees the pointer, not the block it holds
    *lphBits = GlobalAlloc(GPTR, size);
    if (*lphBits == NULL)
        return 0;
    memcpy(*lphBits, (const BYTE*)bih + nColors * 4 + sizeof(BITMAPINFOHEADER), size);
    return 1;   // the module is never freed
}

// 0x402270  cut the five bitmap fonts out of the 800x100 1-bit FONTS bitmap.
//
// Column 0 of the bitmap marks each font's rows; the font's top row marks character
// boundaries. Each font is stored as: height h, then for 91 characters (from ' ') a width
// byte followed by h rows of 16 pixels (2 bytes, set bit = ink).
int LoadFonts(LPCSTR name)
{
    HGLOBAL hBits;
    const BYTE* rows[100];
#ifndef BD_ORIGINAL
    hBits = NULL;   // WIN11: uninitialised in the original (see LoadBitmapBits)
#endif
    LoadBitmapBits(&hBits, name);

    // The bitmap is bottom-up with 100-byte rows: rows[0] is the top row.
    const BYTE* p = (const BYTE*)hBits + 99 * 100;
    for (int i = 0; i < 100; i++, p -= 100)
        rows[i] = p;

    short top = 0;
    for (int f = 0; f < 5; f++) {
        short y = top + 1;
        while (GetBit(rows[y], 0))
            y++;
        short h = y - top - 1;

        BYTE* font = (BYTE*)GlobalAlloc(GMEM_FIXED, h * 0xb6 + 0x5c);
        g_lpFonts[f] = font;
        font[0] = (BYTE)h;
        int out = 1;

        short x = 0;
        for (int ch = 0; ch < 91; ch++) {
            short next = x + 1;
            while (GetBit(rows[top], next))
                next++;
            font[out++] = (BYTE)(next - x);
            if (h > 0) {
                int byteX = x / 8;
                int shift = x & 7;
                for (int r = 0; r < h; r++) {
                    const BYTE* row = rows[top + 1 + r];
                    DWORD v = ((DWORD)(BYTE)~row[(short)byteX] << 24)
                            | ((DWORD)(BYTE)~row[(short)(byteX + 1)] << 16)
                            | ((DWORD)(BYTE)~row[(short)(byteX + 2)] << 8)
                            |  (DWORD)(BYTE)~row[(short)(byteX + 3)];
                    v <<= shift;
                    font[out]     = (BYTE)(v >> 24);
                    font[out + 1] = (BYTE)(v >> 16);
                    out += 2;
                }
            }
            x = next;
        }
        top = top + 1 + h;
    }
    GlobalFree(hBits);
    return 1;
}

// 0x4024a0
WORD GetBit(const BYTE* row, short x)
{
    return (WORD)(row[(short)(x / 8)] & (0x80 >> (x & 7)));
}

// 0x4024d0
void LoadSounds(void)
{
    if (!g_bSound)
        return;
    int i;
    for (i = 0; i < 20; i++) {
        g_sndFire[i].Load(s_fireNames[i], NULL);
        g_sndStrike[i].Load(s_strikeNames[i], NULL);
    }
    for (i = 0; i < 12; i++)
        g_sndUI[i].Load(s_uiNames[i], NULL);
}

// 0x402550
void InitSubsystems(void)
{
    InitShots();
    BuildCircleTable();
    LoadTexts();
}

// 0x402560
void FreeScreenBitmapInfo(void)
{
    if (g_lpScreenBmi != NULL)
        GlobalFree(g_lpScreenBmi);
}

// 0x402580
void FreeSounds(void)
{
    if (g_bSound) {
        int i;
        for (i = 0; i < 20; i++) {
            Sound_Free(&g_sndFire[i]);
            Sound_Free(&g_sndStrike[i]);
        }
        for (i = 0; i < 12; i++)
            Sound_Free(&g_sndUI[i]);
    }
    Sound_Shutdown();
}

// 0x4025e0
void FreeFonts(void)
{
    for (int i = 0; i < 5; i++) {
        if (g_lpFonts[i] != NULL)
            GlobalFree(g_lpFonts[i]);
    }
}
