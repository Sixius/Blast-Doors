// blast.cpp - fonts, start-up, shut-down, error box, main window, cursors and the effect
// banks (original module 0x43cee0-0x43d70f; the fonts are static initializers, 0x43cee0-0x43d19f).

#include <stdio.h>
#include "blast.h"
#include "sound.h"

// ---------------------------------------------------------------------------
// Fonts: one static initializer each (0x43cee0 + 0x40*n), all CreateFontA(h, 0, ..., 0, face)

#define BD_FONT(h, face) CreateFontA(h, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, face)
HFONT g_hfArial8        = BD_FONT(8, "Arial");              // 0x4a11a0
HFONT g_hfArial10       = BD_FONT(10, "Arial");             // 0x4a1198
HFONT g_hfArial12       = BD_FONT(12, "Arial");             // 0x4a119c
HFONT g_hfArial15       = BD_FONT(15, "Arial");             // 0x4a11a4
HFONT g_hfCourier15     = BD_FONT(15, "Courier");           // 0x4a1184
HFONT g_hfTimes18       = BD_FONT(18, "Times New Roman");   // 0x4a1194
HFONT g_hfTimes20       = BD_FONT(20, "Times New Roman");   // 0x4a118c
HFONT g_hfTimes24       = BD_FONT(24, "Times New Roman");   // 0x4a1190
HFONT g_hfTimes36       = BD_FONT(36, "Times New Roman");   // 0x4a1188
HFONT g_hfFixedsys9     = BD_FONT(9, "FixedSys");           // 0x4a113c  (2.03: "Fixedsys"; face names ignore case)
HFONT g_hfSystem12      = BD_FONT(12, "System");            // 0x4a10a0

// ---------------------------------------------------------------------------
// Globals

HINSTANCE   g_hInstance;                    // 0x4a0d58
HWND        g_hWnd;                         // 0x4a11a8
#ifdef BD_ORIGINAL
bool        g_bFullScreen = true;           // 0x458840
#else
// WIN11: windowed by default (requested for the reconstruction; the original is fixed at 1,
// full-screen, with no switch to change it). The original already has a windowed path:
// PresentScreen copies the back buffer with StretchDIBits when g_bFullScreen is 0.
bool        g_bFullScreen = false;          // 0x458840
#endif
RECT        g_rcScreen = { 0, 0, SCREEN_WIDTH, SCREEN_HEIGHT };    // 0x458af0

HCURSOR     g_hCurArrow;                    // 0x4a11ac
HCURSOR     g_hCurDrag;                     // 0x4a11b0
HCURSOR     g_hCurScan;                     // 0x4a11b4
HCURSOR     g_hCurWait;                     // 0x4a11b8

bool        g_bSound;                       // 0x4a10a8
Sound*      g_sndStrike[17];                // 0x4a10b0
Sound*      g_sndFire[17];                  // 0x4a10f8
Sound*      g_sndUI[15];                    // 0x4a1148

// Sound names (0x458b00, 0x458b48, 0x458b90)
static const char* s_szFire[17] = {
    "fire1", "fire2", "fire3", "fire4", "fire5", "fire6", "fire7", "fire8", "fire9",
    "fire10", "fire11", "fire12", "fire13", "fire14", "fire15", "fire16", "fire17",
};
static const char* s_szStrike[17] = {
    "strike1", "strike2", "strike3", "strike4", "strike5", "strike6", "strike7", "strike8",
    "strike9", "strike10", "strike11", "strike12", "strike13", "strike14", "strike15",
    "strike16", "strike17",
};
static const char* s_szUI[15] = {
    "click", "laser20", "laser50", "tech1", "tech2", "tech3", "tech4", "tech5", "tech6",
    "tech9", "tech10", "tech11", "AAG33", "Scream", "Boing",
};

// 0x43d1a0
bool Startup(void)
{
    if (!InitDirectDraw())
        return ErrorBox("Unable to Install DirectDraw");
    if (!CreateMainWindow())
        return ErrorBox("Unable to Create Window");
    if (!InitDDEnvironment())
        return ErrorBox("Unable to Prepare DDraw Environ");
    g_bSound = Sound_Init(g_hWnd);
    bd_srand(timeGetTime());
    LoadSounds();
    BuildTrigTables();
    LoadCursors();
    NetInitCom();
    if (!LoadBigBomb())
        return ErrorBox("Unable to Load Bomb Images");
    BuildArenaTable();
    LoadTextLists();
    CreateTanks();
    InitNetPlayers();
    LoadSettings();
    SetActiveWindow(g_hWnd);
    SetCursor(g_hCurArrow);
    ShowTitle();
    return true;
}

// 0x43d270
void Shutdown(void)
{
    FadeOut(400);
    NetCloseServer();
    NetClose();
    SaveSettings();
    MusicShutdown();
    DeleteAllObjects();
    FreeTextLists();
    FreeBigBomb();
    NetFreeCom();
    FreeSounds();
    FreeDirectDraw();
}

// 0x43d2b0
bool ErrorBox(const char* msg)
{
    char buf[256];
    sprintf(buf, "ERROR: %s", msg);
    MessageBoxA(g_hWnd, buf, "ERROR - EXIT", MB_OK);
    return false;
}

// 0x43d2f0
bool CreateMainWindow(void)
{
    WNDCLASSA wc;
    wc.style = 0;
    wc.lpfnWndProc = MainWndProc;
    wc.cbClsExtra = 0;
    wc.cbWndExtra = 0;
    wc.hInstance = g_hInstance;
    wc.hIcon = LoadIconA(NULL, IDI_APPLICATION);
    wc.hCursor = NULL;
    wc.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH);
    wc.lpszMenuName = NULL;
    wc.lpszClassName = "MAIN CLASS";
    if (!RegisterClassA(&wc))
        return false;

    RECT rc = g_rcScreen;
    DWORD style = g_bFullScreen ? WS_POPUP : WS_OVERLAPPEDWINDOW;
    AdjustWindowRectEx(&rc, style, FALSE, 0);
    int x = g_bFullScreen ? 0 : 150, y = g_bFullScreen ? 0 : 40;
    int w = rc.right - rc.left, h = rc.bottom - rc.top;
    // FAN: the window's options are read now (LoadSettings comes later); a scaled window,
    // sized to the desktop or as it was left
    FanLoadSettings();
    if (!g_bFullScreen)
        FanCreateWindowRect(&style, &x, &y, &w, &h);
    g_hWnd = CreateWindowExA(0, "MAIN CLASS", "Blast Doors 2.1", style, x, y, w, h,
                             NULL, NULL, g_hInstance, NULL);
    if (g_hWnd == NULL)
        return false;
    ShowWindow(g_hWnd, SW_SHOWNORMAL);
    SetFocus(g_hWnd);
    if (g_Fan.fullscreen && !g_bFullScreen) {   // FAN: borderless full screen
        g_Fan.fullscreen = false;
        FanToggleFullscreen();
    }
    return true;
}

// 0x43d430
void LoadCursors(void)
{
    g_hCurArrow = LoadCursorA(g_hInstance, "BD_ARROW");
    g_hCurDrag = LoadCursorA(g_hInstance, "BD_DRAG");
    g_hCurScan = LoadCursorA(g_hInstance, "BD_SCAN");
    g_hCurWait = LoadCursorA(g_hInstance, "BD_WAIT");
}

// 0x43d490
void LoadSounds(void)
{
    if (!g_bSound)
        return;
    for (int i = 0; i < 17; i++)
        g_sndFire[i] = new Sound(s_szFire[i], NULL);
    for (int i = 0; i < 17; i++)
        g_sndStrike[i] = new Sound(s_szStrike[i], NULL);
    for (int i = 0; i < 15; i++)
        g_sndUI[i] = new Sound(s_szUI[i], NULL);
}

// 0x43d590
void PlayClickScaled(int percent)
{
    g_sndUI[0]->Play(percent * g_nSoundLevel / 100, false);
}

// 0x43d5c0
void PlayClick(void)
{
    g_sndUI[0]->Play(g_nSoundLevel, false);
}

// 0x43d5e0  (Ghidra did not make a function here)
void PlayTech9IfQuiet(void)
{
    if (!g_sndUI[9]->IsPlaying())
        g_sndUI[9]->Play(g_nSoundLevel, false);
}

// 0x43d610
void PlayClickIfQuiet(void)
{
    if (!g_sndUI[0]->IsPlaying())
        g_sndUI[0]->Play(g_nSoundLevel, false);
}

// 0x43d640
void PlayStrike10(void)
{
    g_sndStrike[9]->Play(g_nSoundLevel, false);
}

// 0x43d660
void PlayBoing(void)
{
    g_sndUI[14]->Play(g_nSoundLevel, false);
}

// 0x43d680
void FreeSounds(void)
{
    if (g_bSound) {
        for (int i = 0; i < 17; i++)
            if (g_sndFire[i] != NULL)
                delete g_sndFire[i];
        for (int i = 0; i < 17; i++)
            if (g_sndStrike[i] != NULL)
                delete g_sndStrike[i];
        for (int i = 0; i < 15; i++)
            if (g_sndUI[i] != NULL)
                delete g_sndUI[i];
    }
    Sound_Shutdown();
}
