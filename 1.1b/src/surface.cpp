// surface.cpp - Surface and View classes (original 0x413e00-0x414640).

#include <string.h>
#include "surface.h"

// ===========================================================================
// Surface

// 0x413e00
void Surface::Clear()
{
    memset(this, 0, sizeof(Surface));
    desc.dwSize = sizeof(DDSURFACEDESC);
    lockDesc.dwSize = sizeof(DDSURFACEDESC);
}

// 0x413e20
int Surface::Create(const DDSURFACEDESC* lpDesc)
{
    desc = *lpDesc;
    g_lpDD->CreateSurface(&desc, &lpDDS, NULL);
    owned = 1;
    return 0;
}

// 0x413e60  wrap an existing DirectDraw surface (not released by the destructor)
Surface::Surface(LPDIRECTDRAWSURFACE lpSurface)
{
    Clear();
    lpDDS = lpSurface;
    lpSurface->GetSurfaceDesc(&desc);
    lpDDS->GetSurfaceDesc(&lockDesc);
    owned = 0;
    refCount++;
}

// 0x413eb0  new 8-bit system-memory surface with colour key 0
Surface::Surface(int width, int height)
{
    Clear();
    desc.dwWidth = width;
    desc.dwSize = sizeof(DDSURFACEDESC);
    desc.dwFlags = DDSD_CAPS | DDSD_HEIGHT | DDSD_WIDTH | DDSD_PIXELFORMAT;   // 0x1007
    desc.ddsCaps.dwCaps = DDSCAPS_OFFSCREENPLAIN | DDSCAPS_SYSTEMMEMORY;   // 0x840
    desc.dwHeight = height;
    desc.ddpfPixelFormat.dwSize = sizeof(DDPIXELFORMAT);
    desc.ddpfPixelFormat.dwFlags = DDPF_PALETTEINDEXED8 | DDPF_RGB;        // 0x60
    desc.ddpfPixelFormat.dwRGBBitCount = 8;
    Create(&desc);
    GetDesc(&lockDesc);
    DDCOLORKEY ck;
    ck.dwColorSpaceLowValue = 0;
    ck.dwColorSpaceHighValue = 0;
    lpDDS->SetColorKey(DDCKEY_SRCBLT, &ck);
    refCount++;
}

// 0x413f40
Surface::~Surface()
{
    if (lpDDS != NULL && owned) {
        if (locked)
            Unlock();
        lpDDS->Release();
        lpDDS = NULL;
    }
    Clear();
}

// 0x413f90
int Surface::Release()
{
    if (--refCount == 0 && this != NULL)
        delete this;
    return 0;
}

// 0x413fb0
void Surface::GetDesc(DDSURFACEDESC* lpDesc)
{
    lpDesc->dwSize = sizeof(DDSURFACEDESC);
    lpDDS->GetSurfaceDesc(lpDesc);
}

// 0x413fd0
void Surface::SetBitsPointer(void** p)
{
    lplpBits = p;
    if (p != NULL) {
        if (locked) {
            *p = lockDesc.lpSurface;
            return;
        }
        *p = NULL;
    }
}

// 0x414000
int Surface::Lock()
{
    if (lpDDS->Lock(NULL, &lockDesc, DDLOCK_WAIT, NULL) == DD_OK) {
        locked = 1;
        if (lplpBits != NULL)
            *lplpBits = lockDesc.lpSurface;
    }
    return 0;
}

// 0x414040
int Surface::Unlock()
{
    if (!locked)
        Lock();
    if (lpDDS->Unlock(lockDesc.lpSurface) == DD_OK) {
        locked = 0;
        lockDesc.lpSurface = NULL;
        if (lplpBits != NULL)
            *lplpBits = NULL;
    }
    return 0;
}

// ===========================================================================
// View

// 0x414090
View::View(LPDIRECTDRAWSURFACE lpDDS)
{
    memset(this, 0, sizeof(View));
    InitFromDDS(lpDDS);
}

// 0x4140c0
View::View(int w, int h)
{
    memset(this, 0, sizeof(View));
    InitNew(w, h);
}

// 0x4140f0
View::View(int w, int h, int /*unused*/, void** lplpBits)
{
    memset(this, 0, sizeof(View));
    InitNew(w, h);
    surface->SetBitsPointer(lplpBits);
    if (!surface->locked)
        surface->Lock();
}

// 0x414140
View::View(View* parent, int x, int y, int w, int h)
{
    memset(this, 0, sizeof(View));
    InitSub(parent, x, y, w, h);
}

// 0x414180
View::View(View* parent, const RECT* lprc)
{
    memset(this, 0, sizeof(View));
    InitSub(parent, lprc->left, lprc->top, lprc->right - lprc->left, lprc->bottom - lprc->top);
}

// 0x4141c0
int View::InitFromDDS(LPDIRECTDRAWSURFACE lpDDS)
{
    Reset();
    surface = new Surface(lpDDS);
    width = surface->desc.dwWidth;
    height = surface->desc.dwHeight;
    SetRect(&rc, 0, 0, width, height);
    return 0;
}

// 0x414250
int View::InitNew(int w, int h)
{
    Reset();
    surface = new Surface(w, h);
    SetRect(&rc, 0, 0, w, h);
    height = h;
    width = w;
    return 0;
}

// 0x4142e0  sub-view sharing the parent's surface
int View::InitSub(View* parent, int x, int y, int w, int h)
{
    Reset();
    surface = parent->surface;
    surface->refCount++;
    SetRect(&rc, x + parent->rc.left, y + parent->rc.top,
            w + x + parent->rc.left, h + y + parent->rc.top);
    height = h;
    width = w;
    return 0;
}

// 0x414340
void View::Reset()
{
    if (surface != NULL) {
        surface->Release();
        surface = NULL;
    }
    memset(this, 0, sizeof(View));
}

// 0x414360
View::~View()
{
    if (surface != NULL)
        surface->Release();
    memset(this, 0, sizeof(View));
}

// 0x414380  blit part of this view to part of dst. Rectangles are view-relative and are
// converted to surface coordinates in place. Locked surfaces are unlocked around the Blt
// and locked again afterwards.
void View::BltTo(RECT* lprcSrc, View* dst, RECT* lprcDst, DWORD flags, LPDDBLTFX lpFx)
{
    int srcWasLocked = surface->locked;
    int dstWasLocked = dst->surface->locked;

    lprcSrc->left   += rc.left;
    lprcSrc->right  += rc.left;
    lprcSrc->top    += rc.top;
    lprcSrc->bottom += rc.top;
    lprcDst->left   += dst->rc.left;
    lprcDst->right  += dst->rc.left;
    lprcDst->top    += dst->rc.top;
    lprcDst->bottom += dst->rc.top;

    if (srcWasLocked && surface->locked)
        surface->Unlock();
    if (dstWasLocked && dst->surface->locked)
        dst->surface->Unlock();

    HRESULT hr = dst->surface->lpDDS->Blt(lprcDst, surface->lpDDS, lprcSrc, flags, lpFx);
    if (hr != DD_OK)
        DDTrace(hr);

    if (srcWasLocked && !surface->locked)
        surface->Lock();
    if (dstWasLocked && !dst->surface->locked)
        dst->surface->Lock();
}

// 0x4144a0
void View::DrawTo(View* dst, int x, int y)
{
    RECT rcDst;
    RECT rcSrc;
    rcSrc.right = width;
    rcSrc.bottom = height;
    rcDst.left = x;
    rcDst.right = x + rcSrc.right;
    rcDst.top = y;
    rcDst.bottom = y + rcSrc.bottom;
    rcSrc.left = 0;
    rcSrc.top = 0;
    BltTo(&rcSrc, dst, &rcDst, DDBLT_WAIT, NULL);
}

// 0x414510
void View::DrawPartTo(int sx, int sy, int w, int h, View* dst, int dx, int dy)
{
    RECT rcDst;
    RECT rcSrc;
    rcSrc.left = sx;
    rcSrc.right = sx + w;
    rcSrc.top = sy;
    rcSrc.bottom = sy + h;
    rcDst.left = dx;
    rcDst.top = dy;
    rcDst.right = dx + w;
    rcDst.bottom = dy + h;
    BltTo(&rcSrc, dst, &rcDst, DDBLT_WAIT, NULL);
}

// 0x414580  fill the view with one palette index (8-bit surfaces only). Leaves the surface locked.
int View::Fill(BYTE color)
{
    Surface* s = surface;
    if (s->lockDesc.ddpfPixelFormat.dwRGBBitCount != 8)
        return 0;
    int x = rc.left;
    int y = rc.top;
    if (!s->locked)
        s->Lock();
    BYTE* p = (BYTE*)s->lockDesc.lpSurface + s->lockDesc.lPitch * y + x;
    for (int row = 0; row < height; row++) {
        memset(p, color, width);
        p += surface->lockDesc.lPitch;
    }
    return 0;
}

// 0x414640
void View::BltFrom(RECT* lprcDst, View* src, RECT* lprcSrc, DWORD flags, LPDDBLTFX lpFx)
{
    src->BltTo(lprcSrc, this, lprcDst, flags, lpFx);
}
