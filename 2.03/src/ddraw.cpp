// ddraw.cpp - the DirectDraw environment, bitmap loading and sprites (original 0x41a6e0-0x41c10f).
//
// 2.01 keeps every picture in an 8-bit system-memory DirectDraw surface and draws with Blt; a
// Sprite names a rectangle of such a surface. In full screen the game flips a primary chain; in
// a window it draws into a 640x480 off-screen surface that present.cpp copies out with GDI.

#include "blast.h"
#include <string.h>

IDirectDraw2*        g_lpDD;                // 0x49e234
IDirectDrawSurface*  g_lpDDSPrimary;        // 0x49e238
IDirectDrawClipper*  g_lpDDClipper;         // 0x49e23c
DDSURFACEDESC        g_ddsdPrimary;         // 0x49e1c8
IDirectDrawSurface*  g_lpDDSBack;           // 0x4a09d4
IDirectDrawSurface*  g_lpDDSBlend;          // 0x4a0a70
BITMAPINFO*          g_lpScreenBmi;         // 0x49e244
BYTE*                g_pLockBits;           // 0x49e26c
int                  g_nLockPitch;          // 0x49e270
int g_nRedShift, g_nRedLevels;              // 0x49e268, 0x49e260
int g_nGreenShift, g_nGreenLevels;          // 0x49e264, 0x49e274
int g_nBlueShift, g_nBlueLevels;            // 0x49e25c, 0x49e258

static const GUID s_IID_IDirectDraw2 =      // 0x44d688
    { 0xB3A6F3E0, 0x2B43, 0x11CF, { 0xA2, 0xDE, 0x00, 0xAA, 0x00, 0xB9, 0x33, 0x56 } };

// 0x41a6e0
bool InitDirectDraw(void)
{
    IDirectDraw* lpDD1;
    if (DirectDrawCreate(NULL, &lpDD1, NULL) != DD_OK)
        return false;
    // QUIRK: the IDirectDraw interface is never released.
    return lpDD1->QueryInterface(s_IID_IDirectDraw2, (void**)&g_lpDD) == DD_OK;
}

// 0x41a720
void FreeDirectDraw(void)
{
    if (g_lpDD != NULL) {
        g_lpDD->Release();
        g_lpDD = NULL;
    }
    if (g_lpScreenBmi != NULL) {
        free(g_lpScreenBmi);
        g_lpScreenBmi = NULL;
    }
    FreePaletteTables();
}

// 0x41a760
bool InitDDEnvironment(void)
{
    if (!g_bFullScreen) {
        g_lpDD->SetCooperativeLevel(g_hWnd, DDSCL_NORMAL);
    } else {
        int cx = GetSystemMetrics(SM_CXSCREEN);
        int cy = GetSystemMetrics(SM_CYSCREEN);
        MoveWindow(g_hWnd, 0, 0, cx, cy, TRUE);
        g_lpDD->SetCooperativeLevel(g_hWnd, DDSCL_EXCLUSIVE | DDSCL_FULLSCREEN);
        g_lpDD->SetDisplayMode(SCREEN_WIDTH, SCREEN_HEIGHT, 8, 0, 0);
    }
    if (!CreatePrimarySurface())
        return false;
    if (CreateOffscreen(&g_lpDDSBlend, SCREEN_WIDTH, SCREEN_HEIGHT) != DD_OK)
        return false;
    LoadGamePalette();              // its result is not checked
    SelectGamePalette();
#ifndef BD_ORIGINAL
    // WIN11: GDI text drawn through IDirectDrawSurface::GetDC on an 8-bit surface is mapped
    // through the surface's palette. Full screen at 8 bits that is the system palette,
    // which is the game's; on a true-colour desktop a surface without a palette gets the
    // default one, and the text colours come out wrong. Give the work surfaces the game palette.
    if (!g_bFullScreen) {
        g_lpDDSBack->SetPalette(g_lpDDPalette);
        g_lpDDSBlend->SetPalette(g_lpDDPalette);
    }
#endif
    ReadPixelFormat();
    SetActiveWindow(g_hWnd);
    return true;
}

// 0x41a830  after DDERR_SURFACELOST
void RestorePrimarySurface(void)
{
    Trace("RestorePrimarySurface");
    g_lpDDSPrimary->Restore();
    g_lpDDSBack->Restore();
    g_lpDDSPrimary->SetPalette(g_lpDDPalette);
}

// 0x41a870
// For a 16-bit back buffer: where each channel sits and how many levels it has. Used when a
// bitmap is loaded into such a surface. (The game's own surfaces are always 8-bit.)
void ReadPixelFormat(void)
{
    DDSURFACEDESC ddsd;
    memset(&ddsd, 0, sizeof ddsd);
    ddsd.dwSize = sizeof ddsd;
    g_lpDDSBack->GetSurfaceDesc(&ddsd);
    if (ddsd.ddpfPixelFormat.dwRGBBitCount != 16 || !(ddsd.dwFlags & DDSD_PIXELFORMAT))
        return;
    DWORD r = ddsd.ddpfPixelFormat.dwRBitMask;
    DWORD g = ddsd.ddpfPixelFormat.dwGBitMask;
    DWORD b = ddsd.ddpfPixelFormat.dwBBitMask;
    int i = 0;
    g_nRedShift = 0;
    if (!(r & 1)) {
        do i++; while (!((r >> i) & 1));
        g_nRedShift = i;
    }
    g_nRedLevels = (r >> g_nRedShift) + 1;
    i = 0;
    g_nGreenShift = 0;
    if (!(g & 1)) {
        do i++; while (!((g >> i) & 1));
        g_nGreenShift = i;
    }
    g_nGreenLevels = (g >> g_nGreenShift) + 1;
    i = 0;
    g_nBlueShift = 0;
    if (!(b & 1)) {
        do i++; while (!((b >> i) & 1));
        g_nBlueShift = i;
    }
    g_nBlueLevels = (b >> g_nBlueShift) + 1;
}

// 0x41a940
bool CreatePrimarySurface(void)
{
    DDSURFACEDESC ddsd;
    if (g_lpDDClipper != NULL) {
        g_lpDDClipper->Release();
        g_lpDDClipper = NULL;
    }
    if (g_lpDDSPrimary != NULL) {
        g_lpDDSPrimary->Release();
        g_lpDDSPrimary = NULL;
    }
    if (g_bFullScreen) {
        memset(&ddsd, 0, sizeof ddsd);
        ddsd.dwSize = sizeof ddsd;
        ddsd.dwFlags = DDSD_CAPS | DDSD_BACKBUFFERCOUNT;
        ddsd.ddsCaps.dwCaps = DDSCAPS_PRIMARYSURFACE | DDSCAPS_FLIP | DDSCAPS_COMPLEX;
        ddsd.dwBackBufferCount = 1;
        if (g_lpDD->CreateSurface(&ddsd, &g_lpDDSPrimary, NULL) != DD_OK)
            return false;
        DDSCAPS caps;
        caps.dwCaps = DDSCAPS_BACKBUFFER;
        if (g_lpDDSPrimary->GetAttachedSurface(&caps, &g_lpDDSBack) != DD_OK)
            return false;
        memset(&g_ddsdPrimary, 0, sizeof g_ddsdPrimary);
        g_ddsdPrimary.dwSize = sizeof g_ddsdPrimary;
        g_lpDDSPrimary->GetSurfaceDesc(&g_ddsdPrimary);
        return true;
    }
    memset(&ddsd, 0, sizeof ddsd);
    ddsd.dwSize = sizeof ddsd;
    ddsd.dwFlags = DDSD_CAPS;
    ddsd.ddsCaps.dwCaps = DDSCAPS_PRIMARYSURFACE;
    if (g_lpDD->CreateSurface(&ddsd, &g_lpDDSPrimary, NULL) != DD_OK)
        return false;
    if (g_lpDD->CreateClipper(0, &g_lpDDClipper, NULL) != DD_OK)
        return false;
    if (g_lpDDClipper->SetHWnd(0, g_hWnd) != DD_OK)
        return false;
    if (g_lpDDSPrimary->SetClipper(g_lpDDClipper) != DD_OK)
        return false;
    CreateOffscreen(&g_lpDDSBack, SCREEN_WIDTH, SCREEN_HEIGHT);
    memset(&g_ddsdPrimary, 0, sizeof g_ddsdPrimary);
    g_ddsdPrimary.dwSize = sizeof g_ddsdPrimary;
    g_lpDDSPrimary->GetSurfaceDesc(&g_ddsdPrimary);
    return true;
}

// 0x41ab30
// An 8-bit palettised system-memory surface with colour key 0.
HRESULT CreateOffscreen(IDirectDrawSurface** pp, int w, int h)
{
    DDSURFACEDESC ddsd;
    DDPIXELFORMAT pf;
    memset(&pf, 0, sizeof pf);
    pf.dwSize = sizeof pf;
    pf.dwFlags = DDPF_PALETTEINDEXED8 | DDPF_RGB;
    pf.dwRGBBitCount = 8;
    memset(&ddsd, 0, sizeof ddsd);
    ddsd.dwSize = sizeof ddsd;
    ddsd.dwFlags = DDSD_CAPS | DDSD_HEIGHT | DDSD_WIDTH | DDSD_PIXELFORMAT;
    ddsd.dwHeight = h;
    ddsd.dwWidth = w;
    ddsd.ddsCaps.dwCaps = DDSCAPS_OFFSCREENPLAIN | DDSCAPS_SYSTEMMEMORY;
    ddsd.ddpfPixelFormat = pf;
    HRESULT hr = g_lpDD->CreateSurface(&ddsd, pp, NULL);
    if (hr == DD_OK) {
        DDCOLORKEY ck = { 0, 0 };
        (*pp)->SetColorKey(DDCKEY_SRCBLT, &ck);
#ifndef BD_ORIGINAL
        // WIN11: see InitDDEnvironment; surfaces made once the palette exists get it here
        if (!g_bFullScreen && g_lpDDPalette != NULL)
            (*pp)->SetPalette(g_lpDDPalette);
#endif
        hr = DD_OK;
    }
    return hr;
}

// 0x41abe0
HRESULT LockSurface(IDirectDrawSurface* s, DDSURFACEDESC* d)
{
    memset(d, 0, sizeof *d);
    d->dwSize = sizeof *d;
    HRESULT hr = s->GetSurfaceDesc(d);
    if (hr != DD_OK)
        return hr;
    RECT rc;
    SetRect(&rc, 0, 0, d->dwWidth, d->dwHeight);
    return LockRect(s, d, rc);
}

// 0x41ac50
HRESULT LockRect(IDirectDrawSurface* s, DDSURFACEDESC* d, RECT rc)
{
    memset(d, 0, sizeof *d);
    d->dwSize = sizeof *d;
    return s->Lock(&rc, d, DDLOCK_WAIT | DDLOCK_WRITEONLY, NULL);
}

// 0x41ac80 (static initialiser: 0x41ac90 sets it, 0x41acc0 registers the empty destructor 0x414600 with atexit)
RECT g_rcClip = { 0, 0, SCREEN_WIDTH, SCREEN_HEIGHT };     // 0x49e248

// ---------------------------------------------------------------------------
// Sprite

// 0x41acd0
Sprite::Sprite(IDirectDrawSurface** s, int x_, int y_, int w_, int h_)
{
    surface = s;
    x = x_;
    y = y_;
    w = w_;
    h = h_;
    key = 5;
}

// 0x41ad10
// QUIRK: clipped only against the right and bottom of g_rcClip; the left and top are taken as 0.
HRESULT Sprite::Draw(IDirectDrawSurface* dst, int dx, int dy)
{
    if (*surface == NULL)
        return DD_OK;
    if (dst == NULL)
        return E_FAIL;
    int cw = w;
    int over = cw - g_rcClip.right + dx;
    if (over > 0)
        cw -= over;
    int sx = dx < 1 ? -dx : 0;
    int ch = h;
    over = ch - g_rcClip.bottom + dy;
    if (over > 0)
        ch -= over;
    int sy = dy < 1 ? -dy : 0;
    RECT rs, rd;
    SetRect(&rs, sx + x, y + sy, cw + x, y + ch);
    SetRect(&rd, sx + dx, sy + dy, cw + dx, ch + dy);
    return dst->Blt(&rd, *surface, &rs, DDBLT_WAIT | DDBLT_ASYNC, NULL);
}

// 0x41ae10
HRESULT Sprite::DrawStretch(IDirectDrawSurface* dst, RECT rc)
{
    if (*surface == NULL)
        return DD_OK;
    if (dst == NULL)
        return E_FAIL;
    RECT rs = { x, y, x + w, y + h };
    return dst->Blt(&rc, *surface, &rs, DDBLT_WAIT | DDBLT_ASYNC, NULL);
}

// 0x41ae90
HRESULT Sprite::DrawSized(IDirectDrawSurface* dst, int dx, int dy, int dw, int dh)
{
    if (*surface == NULL)
        return DD_OK;
    if (dst == NULL)
        return E_FAIL;
    RECT rs = { x, y, x + w, y + h };
    RECT rd = { dx, dy, dx + dw, dy + dh };
    return dst->Blt(&rd, *surface, &rs, DDBLT_WAIT | DDBLT_ASYNC, NULL);
}

// 0x41af70
// Any rectangle of the sprite's surface (not relative to the sprite) to (dx, dy).
HRESULT Sprite::DrawPart(IDirectDrawSurface* dst, RECT src, int dx, int dy)
{
    if (*surface == NULL)
        return DD_OK;
    if (dst == NULL)
        return E_FAIL;
    RECT rd = { dx, dy, src.right + dx - src.left, src.bottom + dy - src.top };
    return dst->Blt(&rd, *surface, &src, DDBLT_WAIT | DDBLT_ASYNC, NULL);
}

// 0x41b010
HRESULT Sprite::DrawKeyed(IDirectDrawSurface* dst, int dx, int dy)
{
    if (*surface == NULL)
        return DD_OK;
    if (dst == NULL)
        return E_FAIL;
    int cw = w;
    int over = cw - g_rcClip.right + dx;
    if (over > 0)
        cw -= over;
    int sx = dx < 1 ? -dx : 0;
    int ch = h;
    over = ch - g_rcClip.bottom + dy;
    if (over > 0)
        ch -= over;
    int sy = dy < 1 ? -dy : 0;
    RECT rs, rd;
    SetRect(&rs, sx + x, y + sy, cw + x, y + ch);
    SetRect(&rd, sx + dx, sy + dy, cw + dx, ch + dy);
    DDBLTFX fx;
    memset(&fx, 0, sizeof fx);
    fx.dwSize = sizeof fx;
    fx.ddckSrcColorkey.dwColorSpaceLowValue = key;
    fx.ddckSrcColorkey.dwColorSpaceHighValue = key;
    return dst->Blt(&rd, *surface, &rs, DDBLT_WAIT | DDBLT_KEYSRCOVERRIDE | DDBLT_ASYNC, &fx);
}

// 0x41b150  (not clipped)
HRESULT Sprite::DrawKeyedCentred(IDirectDrawSurface* dst, int cx, int cy)
{
    if (*surface == NULL)
        return DD_OK;
    RECT rs = { x, y, x + w, y + h };
    RECT rd;
    rd.left = cx - w / 2;
    rd.top = cy - h / 2;
    rd.right = rd.left + w;
    rd.bottom = rd.top + h;
    DDBLTFX fx;
    memset(&fx, 0, sizeof fx);
    fx.dwSize = sizeof fx;
    fx.ddckSrcColorkey.dwColorSpaceLowValue = key;
    fx.ddckSrcColorkey.dwColorSpaceHighValue = key;
    return dst->Blt(&rd, *surface, &rs, DDBLT_WAIT | DDBLT_KEYSRCOVERRIDE | DDBLT_ASYNC, &fx);
}

// 0x41b230
HRESULT Sprite::DrawTranslucent(IDirectDrawSurface* dst, int dx, int dy)
{
    return DrawTranslucentImpl(dst, dx, dy, 0);
}

// 0x41b250
// Mixes the sprite into what is already at (dx, dy) through the blend table: the rectangle is
// copied to the scratch surface, blended there, and copied back. Rows above firstRow are left
// alone: Panel::Animate (0x405390) uses this to blend a panel in and out.
HRESULT Sprite::DrawTranslucentImpl(IDirectDrawSurface* dst, int dx, int dy, int firstRow)
{
    if (*surface == NULL)
        return DD_OK;
    RECT rc;
    SetRect(&rc, dx, dy, dx + w, dy + h);
    g_lpDDSBlend->Blt(&rc, dst, &rc, DDBLT_WAIT | DDBLT_ASYNC, NULL);
    IDirectDrawSurface* blend = g_lpDDSBlend;
    DDSURFACEDESC ds, db;
    HRESULT hr = LockSurface(*surface, &ds);
    if (hr != DD_OK)
        return hr;
    hr = LockSurface(blend, &db);
    if (hr != DD_OK) {
        (*surface)->Unlock(ds.lpSurface);
        return hr;
    }
    int spitch = (ds.lPitch * 8) / ds.ddpfPixelFormat.dwRGBBitCount;
    BYTE* s = (BYTE*)ds.lpSurface + (y + firstRow) * spitch + x;
    int bpitch = (db.lPitch * 8) / db.ddpfPixelFormat.dwRGBBitCount;
    BYTE* b = (BYTE*)db.lpSurface + (firstRow + dy) * bpitch + dx;
    for (int j = firstRow; j < h; j++) {
        for (int i = 0; i < w; i++)
            b[i] = g_pBlendTable[b[i] * 256 + s[i]];
        s += spitch;
        b += bpitch;
    }
    (*surface)->Unlock(ds.lpSurface);
    blend->Unlock(db.lpSurface);
    dst->Blt(&rc, g_lpDDSBlend, &rc, DDBLT_WAIT | DDBLT_ASYNC, NULL);
    return DD_OK;
}

// 0x41b450
// Copies the sprite to (dx, dy) of dst with colours 2, 7 and 0xf7 rotated (2->7, 7->0xf7,
// 0xf7->2). Not clipped and not keyed.
HRESULT Sprite::DrawSwapped(IDirectDrawSurface* dst, int dx, int dy)
{
    if (*surface == NULL)
        return DD_OK;
    DDSURFACEDESC ds, dd;
    memset(&ds, 0, sizeof ds);
    ds.dwSize = sizeof ds;
    HRESULT hr = (*surface)->Lock(NULL, &ds, DDLOCK_WAIT | DDLOCK_READONLY, NULL);
    if (hr != DD_OK)
        return hr;
    int spitch = (ds.lPitch * 8) / ds.ddpfPixelFormat.dwRGBBitCount;
    BYTE* s = (BYTE*)ds.lpSurface + y * spitch + x;
    memset(&dd, 0, sizeof dd);
    dd.dwSize = sizeof dd;
    hr = dst->Lock(NULL, &dd, DDLOCK_WAIT | DDLOCK_WRITEONLY, NULL);
    if (hr != DD_OK)
        return hr;                  // QUIRK: the sprite's surface stays locked
    int dpitch = (dd.lPitch * 8) / dd.ddpfPixelFormat.dwRGBBitCount;
    BYTE* d = (BYTE*)dd.lpSurface + dpitch * dy + dx;
    for (int j = 0; j < h; j++) {
        for (int i = 0; i < w; i++) {
            BYTE c = s[i];
            switch (c) {
            case 2:    d[i] = 7;    break;
            case 7:    d[i] = 0xf7; break;
            case 0xf7: d[i] = 2;    break;
            default:   d[i] = c;    break;
            }
        }
        s += spitch;
        d += dpitch;
    }
    (*surface)->Unlock(ds.lpSurface);
    dst->Unlock(dd.lpSurface);
    return DD_OK;
}

// ---------------------------------------------------------------------------
// Bitmap files

// 0x41b5f0
IDirectDrawSurface* LoadBitmapFile(LPCSTR name)
{
    return LoadBitmapSurface(name, NULL, 0);
}

// 0x41b610
IDirectDrawSurface* LoadBitmapIdentity(LPCSTR name, int identity)
{
    return LoadBitmapSurface(name, NULL, identity);
}

// 0x41b630
IDirectDrawSurface* LoadBitmapInto(LPCSTR name, IDirectDrawSurface* s)
{
    return LoadBitmapSurface(name, s, 0);
}

static void Blit8To8(const BYTE* pal, const BYTE* bits, int w, int h, char identity);   // 0x41b980
static void Blit24To8(const BYTE* bits, int w, int h);                                 // 0x41ba40
static void Blit8To16(const DWORD* pal, const BYTE* bits, int w, int h);               // 0x41bb10
static void Blit24To16(const BYTE* bits, int w, int h);                                // 0x41bc30

// 0x41b650
// Reads an 8- or 24-bit .bmp (Windows or OS/2 header) into s, or into a new surface of its size.
// 8-bit pictures are mapped to the game palette by nearest colour, unless identity is set.
IDirectDrawSurface* LoadBitmapSurface(LPCSTR name, IDirectDrawSurface* s, int identity)
{
    Trace("BMP=%s", name);
    HANDLE f = FileOpenRead(name);
    if (f == INVALID_HANDLE_VALUE)
        return NULL;
    LONG offBits;
    DWORD hdrSize;
    int w, h;
    short bpp;
    BYTE pal[0x400];
    FileSeek(f, 10);
    FileRead(f, &offBits, 4);
    FileSeek(f, 14);
    FileRead(f, &hdrSize, 4);
    FileRead(f, &w, 4);
    FileRead(f, &h, 4);
    FileSeek(f, hdrSize == 40 ? 0x1c : 0x18);
    FileRead(f, &bpp, 2);
    if (s == NULL) {
        if (CreateOffscreen(&s, w, h) != DD_OK) {
            FileClose(f);
            return NULL;
        }
    }
    if (bpp < 24) {
        if (hdrSize == 40) {
            int used;
            FileSeek(f, 0x2e);
            FileRead(f, &used, 4);
            FileSeek(f, 0x36);
            FileRead(f, pal, used * 4);
        } else {
            // OS/2 header: RGBTRIPLEs, widened to RGBQUADs from the top down
            int n = 1 << bpp;
            FileSeek(f, 0x1a);
            FileRead(f, pal, n * 3);
            for (int i = n - 1; i != -1; i--) {
                pal[i * 4 + 2] = pal[i * 3 + 2];
                pal[i * 4 + 1] = pal[i * 3 + 1];
                pal[i * 4 + 0] = pal[i * 3 + 0];
            }
        }
    }
    DWORD size = (bpp / 8) * h * w;
    BYTE* bits = (BYTE*)malloc(size);
    if (bits == NULL)
        return NULL;                // QUIRK: the file stays open
    FileSeek(f, offBits);
    FileRead(f, bits, size);
    FileClose(f);
    DDSURFACEDESC ddsd;
    LockSurface(s, &ddsd);
    g_pLockBits = (BYTE*)ddsd.lpSurface;
    int depth = ddsd.ddpfPixelFormat.dwRGBBitCount;
    g_nLockPitch = (ddsd.lPitch * 8) / depth;
    if (depth == 8) {
        if (bpp == 8)
            Blit8To8(pal, bits, w, h, (char)identity);
        else if (bpp == 24)
            Blit24To8(bits, w, h);
    }
    if (depth == 16) {
        if (bpp == 8)
            Blit8To16((DWORD*)pal, bits, w, h);
        else if (bpp == 24)
            Blit24To16(bits, w, h);
    }
    s->Unlock(ddsd.lpSurface);
    free(bits);
    return s;
}

// 0x41b980
static void Blit8To8(const BYTE* pal, const BYTE* bits, int w, int h, char identity)
{
    BYTE map[256];
    if (identity == 0) {
        for (int i = 0; i < 256; i++)
            map[i] = (BYTE)NearestColor(pal[i * 4 + 2], pal[i * 4 + 1], pal[i * 4 + 0]);
    } else {
        for (int i = 0; i < 256; i++)
            map[i] = (BYTE)i;
    }
    BYTE* dst = g_pLockBits;
    int out = 0;
    for (int row = (h - 1) * w; row >= 0; row -= w) {      // bottom-up file, top-down surface
        for (int i = 0; i < w; i++)
            dst[i + out] = map[bits[i + row]];
        out += g_nLockPitch;
    }
}

// 0x41ba40
static void Blit24To8(const BYTE* bits, int w, int h)
{
    BYTE* dst = g_pLockBits;
    int out = 0;
    for (int row = (h - 1) * w; row >= 0; row -= w) {
        const BYTE* p = bits + row * 3;
        for (int i = 0; i < w; i++, p += 3)
            dst[i + out] = (BYTE)NearestColor(p[2], p[1], p[0]);
        out += g_nLockPitch;
    }
}

// 0x41bb10
static void Blit8To16(const DWORD* pal, const BYTE* bits, int w, int h)
{
    WORD map[256];
    for (int i = 0; i < 256; i++) {
        DWORD c = pal[i];
        int r = ((c >> 16) & 0xff) * g_nRedLevels;
        int b = (c & 0xff) * g_nBlueLevels;
        int g = ((c >> 8) & 0xff) * g_nGreenLevels;
        map[i] = (WORD)(((r / 256) << g_nRedShift) | ((b / 256) << g_nBlueShift) | ((g / 256) << g_nGreenShift));
    }
    WORD* dst = (WORD*)g_pLockBits;
    int out = 0;
    for (int row = (h - 1) * w; row >= 0; row -= w) {
        for (int i = 0; i < w; i++)
            dst[out + i] = map[bits[i + row]];
        out += g_nLockPitch;
    }
}

// 0x41bc30
static void Blit24To16(const BYTE* bits, int w, int h)
{
    WORD* dst = (WORD*)g_pLockBits;
    int out = 0;
    for (int row = (h - 1) * w; row >= 0; row -= w) {
        const BYTE* p = bits + row * 3;
        for (int i = 0; i < w; i++, p += 3) {
            dst[out + i] = (WORD)((((int)(p[1] * g_nGreenLevels) / 256) << g_nGreenShift) |
                                  (((int)(p[2] * g_nRedLevels) / 256) << g_nRedShift) |
                                  (((int)(g_nBlueLevels * p[0]) / 256) << g_nBlueShift));
        }
        out += g_nLockPitch;
    }
}
