// present.cpp - trig tables, putting the back buffer on the screen, palette fades
// (original 0x4132e0-0x4139cf).

#include "blast.h"
#include <math.h>

int g_nSin[361];        // 0x464ac0
int g_nCos[361];        // 0x463f70
int g_nTan[361];        // 0x464518

// 0x4132e0
// 1024 * sin/cos/tan of each whole degree, rounded by adding a half and truncating.
// QUIRK: degrees are converted with 0.0174532777..., which is 3.14159/180, not pi/180.
void BuildTrigTables(void)
{
    for (int i = 0; i < 360; i++) {
        double a = (double)i * 0.01745327777777778;
        g_nSin[i] = (int)((1.0 - sin(a) * -2048.0) * 0.5);
        g_nCos[i] = (int)((1.0 - cos(a) * -2048.0) * 0.5);
        g_nTan[i] = (int)((1.0 - tan(a) * -2048.0) * 0.5);
    }
    g_nSin[360] = g_nSin[0];
    g_nCos[360] = g_nCos[0];
    g_nTan[360] = g_nTan[0];
}

// 0x4133a0
// Full screen: flip. Window: wait for the vertical blank and copy the back buffer with GDI.
void PresentScreen(void)
{
    if (g_bFullScreen) {
        if (g_lpDDSPrimary->Flip(NULL, DDFLIP_WAIT) == DDERR_SURFACELOST)
            RestorePrimarySurface();
        return;
    }
    // FAN: no WaitForVerticalBlank here. In a window the desktop compositor already keeps the
    // picture from tearing, and FanFramePump paces the frames; the wait only cost time.
    DDSURFACEDESC ddsd;
    HRESULT hr = LockRect(g_lpDDSBack, &ddsd, g_rcScreen);
    if (hr == DDERR_SURFACELOST && g_lpDDSBack->Restore() == DD_OK)
        hr = LockRect(g_lpDDSBack, &ddsd, g_rcScreen);  // FAN: lost (a display change)
    if (hr != DD_OK)
        return;
    const void* bits = ddsd.lpSurface;
    const BITMAPINFO* bmi = g_lpScreenBmi;
    FanTitleFrame(&bits, &bmi);         // FAN: the title pictures, filtered
    if (bits == ddsd.lpSurface && FanFrameUnchanged(bits, ddsd.lPitch)) {
        g_lpDDSBack->Unlock(ddsd.lpSurface);    // FAN: the window shows it already
        return;
    }
    HDC hdc = GetDC(g_hWnd);
    SelectPalette(hdc, g_hPalette, FALSE);
    RealizePalette(hdc);
    // FAN: scaled to the window (2.04 copied it 1:1 to the corner)
    FanPresentBlock(hdc, bits, bmi, 0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, 0, 0);
    ReleaseDC(g_hWnd, hdc);
    g_lpDDSBack->Unlock(ddsd.lpSurface);
}

// 0x4134a0
// Copies one rectangle of the back buffer (sx, sy, w, h) to (x, y) on the screen.
void PresentRect(int x, int y, int w, int h, int sx, int sy)
{
    POINT pt = { 0, 0 };
    FanFrameStale();                    // FAN: the window no longer matches a whole frame
    if (w == SCREEN_WIDTH && h == SCREEN_HEIGHT && sx == 0 && sy == 0) {
        PresentScreen();
        return;
    }
    RECT rs, rd;
    SetRect(&rs, sx, sy, w + sx, sy + h);
    SetRect(&rd, x, y, w + x, h + y);
    // FAN: the 8-bit desktop blit only when the window shows the frame 1:1
    if (g_ddsdPrimary.ddpfPixelFormat.dwRGBBitCount == 8 && (g_bFullScreen || !FanScaling())) {
        if (g_lpDDSPrimary->Blt(&rd, g_lpDDSBack, &rs, DDBLT_WAIT, NULL) == DDERR_SURFACELOST)
            RestorePrimarySurface();
        return;
    }
    DDSURFACEDESC ddsd;
    if (LockRect(g_lpDDSBack, &ddsd, g_rcScreen) != DD_OK)
        return;
    ClientToScreen(g_hWnd, &pt);
    HDC hdc = GetDC(g_hWnd);
    SelectPalette(hdc, g_hPalette, FALSE);
    RealizePalette(hdc);
    // FAN: scaled; (x - pt.x, y - pt.y) is the game position
    const void* bits = ddsd.lpSurface;
    const BITMAPINFO* bmi = g_lpScreenBmi;
    FanTitleFrame(&bits, &bmi);         // FAN: the title pictures, filtered
    FanPresentBlock(hdc, bits, bmi, x - pt.x, y - pt.y, w, h, sx, sy);
    ReleaseDC(g_hWnd, hdc);
    g_lpDDSBack->Unlock(ddsd.lpSurface);
}

// 0x413680
// Presents the frame moved by up to 4 pixels each way at random (a shot's impact, through
// g_bShakeScreen), after waiting for the vertical blank.
void ShakeScreen(void)
{
    int sx = 0, sy = 0;
    int dx = bd_rand() % 9;
    int dy = bd_rand() % 9;
    RECT rc;
    SetRect(&rc, dx - 4, dy - 4, dx + 0x27c, dy + 0x1dc);
    if (rc.left < 0) {
        sx = -rc.left;
        rc.left = 0;
    }
    if (rc.right > SCREEN_WIDTH)
        rc.right = SCREEN_WIDTH;
    if (rc.top < 0) {
        sy = -rc.top;
        rc.top = 0;
    }
    if (rc.bottom > SCREEN_HEIGHT)
        rc.bottom = SCREEN_HEIGHT;
    int h = rc.bottom - rc.top;
    int w = rc.right - rc.left;
    if (h < 1 || w < 1)
        return;
    POINT pt = { 0, 0 };
    ClientToScreen(g_hWnd, &pt);
    g_lpDD->WaitForVerticalBlank(DDWAITVB_BLOCKBEGIN, NULL);
    PresentRect(rc.left + pt.x, rc.top + pt.y, w, h, sx, sy);
    g_bShakeScreen = false;
}

// 0x413790
// Presents the screen box (l, t)-(r, b) of the back buffer, clipped to the screen.
void PresentBox(int l, int t, int r, int b)
{
    if (l < 0)
        l = 0;
    if (r > SCREEN_WIDTH)
        r = SCREEN_WIDTH;
    if (t < 0)
        t = 0;
    if (b > SCREEN_HEIGHT)
        b = SCREEN_HEIGHT;
    int w = r - l, h = b - t;
    if (w < 1 || h < 1)
        return;
    POINT pt = { 0, 0 };
    ClientToScreen(g_hWnd, &pt);
    RECT rc;
    SetRect(&rc, pt.x + l, pt.y + t, pt.x + r, pt.y + b);
    PresentRect(rc.left, rc.top, w, h, l, t);
}

// 0x413850
// Fades entries 1-254 of the hardware palette to black over ms milliseconds (full screen only).
void FadeOut(int ms)
{
    if (!g_bFullScreen)
        return;
    PALETTEENTRY pe[256];
    DWORD t0 = timeGetTime();
    int level = ms;
    for (;;) {
        for (int i = 0; i < 256; i++) {
            pe[i].peRed   = (BYTE)((int)(g_Palette[i].peRed * level) / ms);
            pe[i].peGreen = (BYTE)((int)(g_Palette[i].peGreen * level) / ms);
            pe[i].peBlue  = (BYTE)((int)(g_Palette[i].peBlue * level) / ms);
            pe[i].peFlags = 0;
        }
        g_lpDD->WaitForVerticalBlank(DDWAITVB_BLOCKBEGIN, NULL);
        g_lpDDPalette->SetEntries(0, 1, 254, &pe[1]);
        if (level == 0)
            break;
        level = ms - (int)(timeGetTime() - t0);
        if (level < 0)
            level = 0;
    }
}

// 0x413910
void FadeIn(int ms)
{
    if (!g_bFullScreen)
        return;
    PALETTEENTRY pe[256];
    DWORD t0 = timeGetTime();
    int level = 0;
    for (;;) {
        for (int i = 0; i < 256; i++) {
            pe[i].peRed   = (BYTE)((int)(g_Palette[i].peRed * level) / ms);
            pe[i].peGreen = (BYTE)((int)(g_Palette[i].peGreen * level) / ms);
            pe[i].peBlue  = (BYTE)((int)(g_Palette[i].peBlue * level) / ms);
            pe[i].peFlags = 0;
        }
        g_lpDD->WaitForVerticalBlank(DDWAITVB_BLOCKBEGIN, NULL);
        g_lpDDPalette->SetEntries(0, 1, 254, &pe[1]);
        if (level == ms)
            break;
        level = (int)(timeGetTime() - t0);
        if (ms < level)
            level = ms;
    }
}
