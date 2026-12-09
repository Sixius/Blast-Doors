// present.cpp - copying the 640x480 work surface (g_pScreen) to the screen, plus two lookup
// tables built at start-up. Original addresses 0x40ea10-0x40ef19.
//
// Full-screen (8-bit primary) the work surface is blitted with DirectDraw. In a window on a
// desktop that is not 8-bit, it is drawn with GDI StretchDIBits through g_lpScreenBmi. Both
// paths are original.

#include <math.h>
#include "surface.h"

int g_nCos1024[361];                // 0x442208
int g_nTan1024[361];                // 0x4427b0
int g_nSin1024[361];                // 0x442d58
int g_nCircle[524];                 // 0x487998

// 0x40ea10
// One entry per degree. The expression is the one the code computes: (1 + 2048 f) / 2,
// truncated, which is 1024 f rounded for positive f. Degrees use pi = 3.14159.
void BuildTrigTables(void)
{
    for (int i = 0; i < 360; i++) {
        double a = i * (3.14159 / 180);
        g_nSin1024[i] = (int)((1.0 - sin(a) * -2048.0) * 0.5);
        g_nCos1024[i] = (int)((1.0 - cos(a) * -2048.0) * 0.5);
        g_nTan1024[i] = (int)((1.0 - tan(a) * -2048.0) * 0.5);
    }
    g_nSin1024[360] = g_nSin1024[0];
    g_nCos1024[360] = g_nCos1024[0];
    g_nTan1024[360] = g_nTan1024[0];
}

// 0x40ead0
// Copy the w x h area at (sx, sy) of the work surface to (x, y) on the screen.
void PresentRect(int x, int y, int w, int h, int sx, int sy)
{
    RECT rcSrc;
    RECT rcDst;
    rcSrc.left = sx;
    rcSrc.right = sx + w;
    rcDst.bottom = h + y;
    rcSrc.top = sy;
    rcSrc.bottom = sy + h;
    rcDst.right = w + x;
    rcDst.left = x;
    rcDst.top = y;

    if (g_ddsdPrimary.ddpfPixelFormat.dwRGBBitCount == 8) {
        int wasLocked = g_pScreen->surface->locked;
        if (wasLocked)
            g_pScreen->surface->Unlock();
        HRESULT hr = g_lpDDSPrimary->Blt(&rcDst, g_pScreen->surface->lpDDS, &rcSrc, DDBLT_WAIT, NULL);
        if (hr == DDERR_SURFACELOST)
            RestorePrimary();
        else if (hr != DD_OK)
            DDTrace(hr);
        if (wasLocked && !g_pScreen->surface->locked) {
            g_pScreen->surface->Lock();
            return;
        }
    } else {
        POINT pt;
        pt.x = 0;
        pt.y = 0;
        ClientToScreen(g_hWnd, &pt);
        HDC hdc = GetDC(g_hWnd);
        SelectPalette(hdc, g_pPalette->hPal, FALSE);
        RealizePalette(hdc);
        View* v = g_pScreen;
        Surface* s = v->surface;
        if (!s->locked)
            s->Lock();      // left locked
        StretchDIBits(hdc, x - pt.x, y - pt.y, w, h, sx, SCREEN_HEIGHT - sy - h, w, h,
                      (BYTE*)s->lockDesc.lpSurface + s->lockDesc.lPitch * v->rc.top + v->rc.left,
                      g_lpScreenBmi, DIB_RGB_COLORS, SRCCOPY);
        ReleaseDC(g_hWnd, hdc);
    }
}

// 0x40ec90
// The whole screen, after waiting for the vertical blank. 0x40ecf0 is a 5-byte jump to this
// function; the title code calls it through the jump.
void PresentScreen(void)
{
    POINT pt;
    pt.x = 0;
    pt.y = 0;
    ClientToScreen(g_hWnd, &pt);
    g_lpDD->WaitForVerticalBlank(DDWAITVB_BLOCKBEGIN, NULL);
    PresentRect(pt.x, pt.y, SCREEN_WIDTH, SCREEN_HEIGHT, 0, 0);
}

// 0x40ed00
// The whole screen, displaced by up to 4 pixels each way: the screen shake.
void PresentShake(void)
{
    int sx = 0;
    int sy = 0;
    int x = (bd_rand() & 0xffff) % 9 - 4;
    int y = (bd_rand() & 0xffff) % 9 - 4;
    int right = x + SCREEN_WIDTH;
    int bottom = y + SCREEN_HEIGHT;
    if (x < 0) {
        sx = -x;
        x = 0;
    }
    if (right > SCREEN_WIDTH)
        right = SCREEN_WIDTH;
    if (y < 0) {
        sy = -y;
        y = 0;
    }
    if (bottom > SCREEN_HEIGHT)
        bottom = SCREEN_HEIGHT;
    int h = bottom - y;
    int w = right - x;
    if (h >= 1 && w >= 1) {
        POINT pt;
        pt.x = 0;
        pt.y = 0;
        ClientToScreen(g_hWnd, &pt);
        g_lpDD->WaitForVerticalBlank(DDWAITVB_BLOCKBEGIN, NULL);
        PresentRect(pt.x + x, pt.y + y, w, h, sx, sy);
    }
}

// 0x40edf0
// One rectangle of the screen, clipped to it. No vertical-blank wait.
void PresentArea(int left, int top, int right, int bottom)
{
    int l = left;
    if (left < 0)
        l = 0;
    int r = right;
    if (right > SCREEN_WIDTH)
        r = SCREEN_WIDTH;
    int t = top;
    if (top < 0)
        t = 0;
    int b = bottom;
    if (bottom > SCREEN_HEIGHT)
        b = SCREEN_HEIGHT;
    if (r - l > 0 && b - t > 0) {
        POINT pt;
        pt.x = 0;
        pt.y = 0;
        ClientToScreen(g_hWnd, &pt);
        PresentRect(pt.x + l, pt.y + t, r - l, b - t, l, t);
    }
}

// 0x40ee80
// g_nCircle[261 - i] = g_nCircle[262 + i] = 254/256 * sqrt(8208^2 - (32 i)^2), for i < 256,
// found by stepping an integer square root down; entries 256-261 from the centre are 0.
void BuildCircleTable(void)
{
    int sq = 0;                     // i * i
    int r = 0x2020;
    int rsq = 0x4080400;            // r * r
    int i = 0;
    int* lo = &g_nCircle[261];
    int* hi = &g_nCircle[262];
    do {
        while (rsq > 0x4040100 - (sq << 10)) {
            rsq -= r;
            r--;
            rsq -= r;
        }
        int v = (r * 254) >> 8;
        sq += i;
        *lo = v;
        i++;
        *hi = v;
        lo--;
        hi++;
        sq += i;
    } while (lo > &g_nCircle[5]);
    for (; i < 262; i++) {
        g_nCircle[261 - i] = 0;
        g_nCircle[262 + i] = 0;
    }
}
