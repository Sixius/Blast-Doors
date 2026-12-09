// surface.h - the game's small DirectDraw wrapper classes (palette, surface, view).
// Layouts are exact: offsets are those used by the original code.

#ifndef SURFACE_H
#define SURFACE_H

#include "blast.h"

// ---------------------------------------------------------------------------
// Palette (0x10 bytes). Methods 0x411130-0x411a50.

class Palette {
public:
    LPDIRECTDRAWPALETTE lpDDPal;      // +0x00
    HPALETTE            hPal;         // +0x04
    PALETTEENTRY*       entries;      // +0x08  256 entries (operator new 0x400)
    DWORD               unknown0c;    // +0x0c  never written by known code

    Palette();                                                         // 0x411160
    int   Load(LPCSTR name, LPCSTR module);                            // 0x411180
    BYTE  NearestColor(COLORREF rgb);                                  // 0x411870
    void  Attach(LPDIRECTDRAWSURFACE lpDDS);                           // 0x411920
    LPDIRECTDRAWSURFACE LoadBitmapSurface(LPCSTR name, LPCSTR module); // 0x411490
    int   LoadView(View** lplpView, LPCSTR name, LPCSTR module);       // 0x411930
    int   LoadViewLocked(View** lplpView, void** lplpBits, LPCSTR name, LPCSTR module); // 0x4119b0
    int   LoadInto(View* dst, LPCSTR name, LPCSTR module);             // 0x411a50
};

int  CreatePaletteObject(Palette** lplpPal);                           // 0x4110d0
int  SameRGB(const PALETTEENTRY* a, const PALETTEENTRY* b);            // 0x411130

// ---------------------------------------------------------------------------
// Surface (0xf8 bytes, reference counted). Methods 0x413e00-0x414040.

class Surface {
public:
    int                 refCount;     // +0x00
    DDSURFACEDESC       desc;         // +0x04  creation description
    DDSURFACEDESC       lockDesc;     // +0x70  filled by GetSurfaceDesc / Lock
    LPDIRECTDRAWSURFACE lpDDS;        // +0xdc
    int                 owned;        // +0xe0  1 if Create() made lpDDS (released in the destructor)
    int                 locked;       // +0xe4
    void**              lplpBits;     // +0xe8  optional: receives lockDesc.lpSurface on Lock
    Palette*            palette;      // +0xec
    DWORD               unknownf0;    // +0xf0
    DWORD               unknownf4;    // +0xf4

    void  Clear();                                                     // 0x413e00
    int   Create(const DDSURFACEDESC* lpDesc);                         // 0x413e20
    Surface(LPDIRECTDRAWSURFACE lpDDS);                                // 0x413e60
    Surface(int width, int height);                                    // 0x413eb0
    ~Surface();                                                        // 0x413f40
    int   Release();                                                   // 0x413f90
    void  GetDesc(DDSURFACEDESC* lpDesc);                              // 0x413fb0
    void  SetBitsPointer(void** lplpBits);                             // 0x413fd0
    int   Lock();                                                      // 0x414000
    int   Unlock();                                                    // 0x414040
};

// ---------------------------------------------------------------------------
// View (0x1c bytes): a rectangle of a Surface. Methods 0x414090-0x414640.

class View {
public:
    Surface*  surface;                // +0x00
    RECT      rc;                     // +0x04  area of the surface this view covers
    int       width;                  // +0x14
    int       height;                 // +0x18

    View(LPDIRECTDRAWSURFACE lpDDS);                                   // 0x414090
    View(int width, int height);                                       // 0x4140c0
    View(int width, int height, int unused, void** lplpBits);          // 0x4140f0
    View(View* parent, int x, int y, int w, int h);                    // 0x414140
    View(View* parent, const RECT* lprc);                              // 0x414180
    int   InitFromDDS(LPDIRECTDRAWSURFACE lpDDS);                      // 0x4141c0
    int   InitNew(int width, int height);                              // 0x414250
    int   InitSub(View* parent, int x, int y, int w, int h);           // 0x4142e0
    void  Reset();                                                     // 0x414340
    ~View();                                                           // 0x414360
    void  BltTo(RECT* lprcSrc, View* dst, RECT* lprcDst, DWORD flags, LPDDBLTFX lpFx); // 0x414380
    void  DrawTo(View* dst, int x, int y);                             // 0x4144a0
    void  DrawPartTo(int sx, int sy, int w, int h, View* dst, int dx, int dy); // 0x414510
    int   Fill(BYTE color);                                            // 0x414580
    void  BltFrom(RECT* lprcDst, View* src, RECT* lprcSrc, DWORD flags, LPDDBLTFX lpFx); // 0x414640

    // Inlined everywhere in the original: lock the surface if it is not locked yet and return
    // the address of the view's top-left pixel, and the row length.
    BYTE* Bits()
    {
        if (!surface->locked)
            surface->Lock();
        return (BYTE*)surface->lockDesc.lpSurface + surface->lockDesc.lPitch * rc.top + rc.left;
    }
    int   Pitch() { return surface->lockDesc.lPitch; }
};

#endif
