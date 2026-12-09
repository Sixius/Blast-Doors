// title.cpp - the title sequence: logo, then the bunker doors opening on the wasteland,
// then the credits (original 0x42f360-0x42fa4f; the sprites are static initializers).

#include "blast.h"
#include "sound.h"

// ---------------------------------------------------------------------------
// Globals. The four sprites are made by static initializers (0x42f360, 0x42f3f0,
// 0x42f480, 0x42f510) over surfaces that are loaded later.

IDirectDrawSurface* g_lpTitleDoors;     // 0x4a041c  Art/title.bmp: the two door halves
IDirectDrawSurface* g_lpTitleBunker;    // 0x4a0420  Art/bunker.bmp: the bunker, keyed over the doors
IDirectDrawSurface* g_lpTitleBack;      // 0x4a0424  Art/logo.bmp, then Art/waste.bmp

Sprite* g_pTitleDoorLeft  = new Sprite(&g_lpTitleDoors, 0, 0, 320, 480);       // 0x4a0404
Sprite* g_pTitleDoorRight = new Sprite(&g_lpTitleDoors, 320, 0, 320, 480);     // 0x4a040c
Sprite* g_pTitleBunker    = new Sprite(&g_lpTitleBunker, 0, 0, 640, 480);      // 0x4a0408
Sprite* g_pTitleBack      = new Sprite(&g_lpTitleBack, 0, 0, 640, 480);        // 0x4a0418

static int s_nTitleStep;    // 0x4a0410  door opening, 0-40 (8 pixels a step)
static int s_nTitleStage;   // 0x4a0414  0 logo, 1 pause, 2 doors closing, 3 credits

// FAN: the doors close by the clock, in the 2 s 2.04 meant (40 steps of 50 ms), drawn every
// refresh to the pixel. 2.04 moved them 8 pixels a timer tick, and Windows 10/11 fire a 50 ms
// timer late, so they took longer and moved in visible jumps.
#define DOOR_MS 2000
static DWORD s_dwDoorStart;
static int   s_nDoorX;      // how far the doors have come, 0-320

// Credits (0x4576d0, colours 0x4576c0): three groups, drawn centred on x = 120
static const char* s_szCredits[8] = {
    "Artwork:", "Ted Galaday", "Ami Witt",
    "Coding & Design:", "Elden Bishop", "Fred Haslam",
    "Music:", "Mike Clemmons",
};
static const COLORREF s_crCredits[3] = { 0xe8e800, 0x00ccff, 0x00e800 };
static const COLORREF s_crShareware = 0xffffff;     // 0x4576cc
static const char* s_szShareware[5] = {             // 0x4576f0
    "Support Shareware!", "Register Now for", "enhanced Network Play!",
    "Find out how at:", "www.FFIends.com",
};

// 0x42f590
bool ShowTitle(void)
{
    SetScreenMode(SCREEN_TITLE);
    PlayMusic("tiger3.mid");
    g_lpTitleBack = LoadBitmapFile("Art/logo.bmp");
    FadeOut(1);
    g_pTitleBack->Draw(g_lpDDSBack, 0, 0);
    FanTitleImages();                   // FAN: ArtFilter
    FanTitleText();
    PresentScreen();
    g_pTitleBack->Draw(g_lpDDSBack, 0, 0);
    FadeIn(600);
    SetTimer(g_hWnd, 1, 5000, NULL);
    s_nTitleStage = 0;
    s_nTitleStep = 0;
    s_nDoorX = 0;
    return true;
}

// 0x42f630
void LoadTitleArt(void)
{
    if (g_lpTitleBack != NULL) {
        g_lpTitleBack->Release();
        g_lpTitleBack = NULL;
    }
    g_lpTitleBack = LoadBitmapFile("Art/waste.bmp");
    g_lpTitleDoors = LoadBitmapFile("Art/title.bmp");
    g_lpTitleBunker = LoadBitmapFile("Art/bunker.bmp");
    g_pTitleBunker->key = 5;
}

// 0x42f690
void FreeTitleArt(void)
{
    if (g_lpTitleDoors != NULL) {
        g_lpTitleDoors->Release();
        g_lpTitleDoors = NULL;
    }
    if (g_lpTitleBunker != NULL) {
        g_lpTitleBunker->Release();
        g_lpTitleBunker = NULL;
    }
    if (g_lpTitleBack != NULL) {
        g_lpTitleBack->Release();
        g_lpTitleBack = NULL;
    }
    KillTimer(g_hWnd, 1);
}

// 0x42f6f0  timer 1 (and any key or click) moves the sequence on
void TitleTimer(void)
{
    switch (s_nTitleStage) {
    case 0:
        s_nTitleStage++;
        SetTimer(g_hWnd, 1, 1500, NULL);
        LoadTitleArt();
        FadeOut(800);
        DrawTitle();
        FadeIn(800);
        return;
    case 1:
        s_nTitleStage++;
        SetTimer(g_hWnd, 1, 50, NULL);
        // tech10: the doors grinding. FAN: looped until they shut, as in 1.1b. 2.01-2.04
        // played the 1.4 s sound once, so it stopped well before the doors closed.
        g_sndUI[10]->Play(g_nSoundLevel, true);
        s_dwDoorStart = timeGetTime();                  // FAN
        FanFrameTimer(true);                            // FAN: a frame per refresh
        break;
    case 2:
        if (s_nTitleStep < 40) {                        // FAN: by the clock (2.04: step++)
            DWORD t = timeGetTime() - s_dwDoorStart;
            s_nDoorX = t >= DOOR_MS ? 320 : (int)(t * 320 / DOOR_MS);
            s_nTitleStep = s_nDoorX / 8;
        }
        if (s_nTitleStep >= 40) {
            s_nTitleStep = 40;
            s_nDoorX = 320;
            FanFrameTimer(false);                       // FAN
            SetTimer(g_hWnd, 1, 30000, NULL);
            g_sndUI[11]->Play(g_nSoundLevel, false);    // tech11: the doors stopping
            g_sndUI[10]->StopAll();
            s_nTitleStage++;
        }
        break;
    case 3:
        FreeTitleArt();
        ShowEntryScreen();
        break;
    }
    DrawTitle();
}

// 0x42f7f0
LRESULT CALLBACK TitleWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg) {
    case WM_SETCURSOR:
        SetCursor(g_hCurArrow);
        return 0;
    case WM_PAINT:
        ValidateRect(hWnd, NULL);
        DrawTitle();
        return 0;
    case WM_TIMER:
        if (wParam == 1)
            TitleTimer();
        return 0;
    case WM_CHAR:
    case WM_LBUTTONDOWN:
    case WM_RBUTTONDOWN:
        if (s_nTitleStage == 2)
            s_nTitleStep = 40;      // skip the doors
        TitleTimer();
        return 0;
    }
    return DefWindowProcA(hWnd, msg, wParam, lParam);
}

// 0x42f8a0
void DrawTitle(void)
{
    if (g_nScreenMode != SCREEN_TITLE)
        return;
    if (s_nTitleStage == 0) {
        g_pTitleBack->Draw(g_lpDDSBack, 0, 0);
        FanTitleImages();               // FAN: ArtFilter
        FanTitleText();
        PresentScreen();
        return;
    }
    short step = (short)s_nTitleStep;
    // the doors shake while they close. FAN: a new shake each step, as at 2.04's rate, not
    // each of the many more frames drawn now
    static unsigned short s_nShake;
    static int s_nShakeStep = -1;
    if (s_nTitleStep != s_nShakeStep) {
        s_nShake = (s_nTitleStep < 40) ? (unsigned short)(bd_rand() & 1) : 0;
        s_nShakeStep = s_nTitleStep;
    }
    unsigned short shake = s_nShake;
    if (g_pTitleBack->Draw(g_lpDDSBack, 0, 0) != DD_OK)
        return;
    int x = s_nDoorX;                   // FAN: to the pixel (2.04: step * 8)
    int y = (short)(24 - (s_nTitleStep & 3) - shake);
    g_pTitleDoorLeft->Draw(g_lpDDSBack, x - 320, y);
    g_pTitleDoorRight->Draw(g_lpDDSBack, 640 - x, y);
    g_pTitleBunker->DrawKeyed(g_lpDDSBack, 0, 0);
    FanTitleImages();                   // FAN: ArtFilter, before the credits
    if (s_nTitleStep >= 40) {
        HDC hdc;
        g_lpDDSBack->GetDC(&hdc);
        SelectObject(hdc, g_hfFixedsys9);
        for (int i = 0; i < 8; i++)
            DrawShadowText(hdc, 120, (42 + 3 * i + i / 3) * 5, s_szCredits[i], s_crCredits[i / 3], TA_CENTER);
        for (int i = 0; i < 5; i++)
            DrawShadowText(hdc, 100 + 5 * i, 390 + 15 * i, s_szShareware[i], s_crShareware, TA_LEFT);
        g_lpDDSBack->ReleaseDC(hdc);
    }
    FanTitleText();                     // FAN
    PresentScreen();
}
