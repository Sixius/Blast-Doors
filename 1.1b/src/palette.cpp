// palette.cpp - Palette class, bitmap loading and colour tables (original 0x4110d0-0x411af0).

#include <string.h>
#include "surface.h"

// Colour tables (BuildColorTables)
BYTE* g_lpInvertTable;                      // 0x488600
BYTE* g_lpBlendTable;                       // 0x488604
BYTE* g_lpShadeTable;                       // 0x488608
BYTE g_clrYellow1, g_clrYellow2, g_clrYellow3, g_clrYellow4;
BYTE g_clrOrange1, g_clrOrange2, g_clrOrange3, g_clrOrange4;
BYTE g_clrRed1,    g_clrRed2,    g_clrRed3,    g_clrRed4;
BYTE g_clrGreen1,  g_clrGreen2,  g_clrGreen3,  g_clrGreen4;
BYTE g_clrBlue1,   g_clrBlue2,   g_clrBlue3,   g_clrBlue4;
BYTE g_clr48865c;
BYTE g_clrWhite;
BYTE g_clr488664;
BYTE g_clr488668;

// 0x4110d0
int CreatePaletteObject(Palette** lplpPal)
{
    *lplpPal = new Palette;
    return 0;
}

// 0x411130
int SameRGB(const PALETTEENTRY* a, const PALETTEENTRY* b)
{
    if (a->peRed == b->peRed && a->peGreen == b->peGreen && a->peBlue == b->peBlue)
        return 1;
    return 0;
}

// 0x411160
Palette::Palette()
{
    lpDDPal = NULL;
    entries = (PALETTEENTRY*)operator new(256 * sizeof(PALETTEENTRY));
}

// 0x411180  load a RIFF "PAL " palette from a file (module == NULL and the file exists) or
// from a "Palette" resource, build the GDI and DirectDraw palettes from it.
int Palette::Load(LPCSTR name, LPCSTR module)
{
    char* data;
    DWORD size;
    HANDLE hFile = INVALID_HANDLE_VALUE;

    if (module == NULL)
        hFile = CreateFileA(name, GENERIC_READ, 0, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);

    if (hFile == INVALID_HANDLE_VALUE) {
        HMODULE hMod;
        if (module == NULL) {
            char* path = new char[256];
            GetModuleFileNameA(NULL, path, 255);
            hMod = LoadLibraryA(path);
            delete[] path;
        } else {
            hMod = LoadLibraryA(module);
        }
        HRSRC hRes = FindResourceA(hMod, name, "Palette");
        size = SizeofResource(hMod, hRes);
        HGLOBAL hData = LoadResource(hMod, hRes);
        char* src = (char*)LockResource(hData);
        data = new char[size];
        memcpy(data, src, size);
        FreeLibrary(hMod);
    } else {
        DWORD nRead;
        size = GetFileSize(hFile, NULL);
        data = new char[size];
        ReadFile(hFile, data, size, &nRead, NULL);
        // the original never closes hFile
    }

    // Format checks; the results are not used.
    strncmp(data, "RIFF", 4);
    strncmp(data + 8, "PAL ", 4);
    strncmp(data + 12, "data", 4);

    int count = *(WORD*)(data + 0x16);
    const BYTE* p = (const BYTE*)(data + 0x18);
    int i;
    for (i = 0; i < count; i++, p += 4) {
        entries[i].peRed   = p[0];
        entries[i].peGreen = p[1];
        entries[i].peBlue  = p[2];
        entries[i].peFlags = 0;
    }
    delete[] data;

    // Finds the last distinct entry; the result is not used.
    i = count - 1;
    while (SameRGB(&entries[i], &entries[i - 1]) && i > 0)
        i--;

    LOGPALETTE* lpPal = (LOGPALETTE*)GlobalAlloc(GPTR, sizeof(LOGPALETTE) + 255 * sizeof(PALETTEENTRY));
    lpPal->palVersion = 0x300;
    lpPal->palNumEntries = 256;
    HDC hdc = GetDC(NULL);
    UINT nSys = GetSystemPaletteEntries(hdc, 0, 256, lpPal->palPalEntry);
    ReleaseDC(NULL, hdc);
#ifndef BD_ORIGINAL
    // WIN11: the desktop is never palettized, so GetSystemPaletteEntries returns nothing and
    // the 20 static colours would all be black. Win95 in 640x480x8 gave the default static
    // colours, so put those in their place.
    if (nSys == 0) {
        HPALETTE hDef = (HPALETTE)GetStockObject(DEFAULT_PALETTE);
        GetPaletteEntries(hDef, 0, 10, &lpPal->palPalEntry[0]);
        GetPaletteEntries(hDef, 10, 10, &lpPal->palPalEntry[246]);
    }
#else
    (void)nSys;
#endif

    for (i = 0; i < 10; i++) {
        lpPal->palPalEntry[i].peFlags = 0;
        lpPal->palPalEntry[246 + i].peFlags = 0;
    }
    for (i = 10; i < 246; i++) {
        PALETTEENTRY* e = &lpPal->palPalEntry[i];
        e->peFlags = PC_NOCOLLAPSE;
        e->peRed   = entries[i].peRed;
        e->peGreen = entries[i].peGreen;
        e->peBlue  = entries[i].peBlue;
        for (int j = 246; j < 256; j++) {
            if (lpPal->palPalEntry[j].peRed   == entries[i].peRed &&
                lpPal->palPalEntry[j].peGreen == entries[i].peGreen &&
                lpPal->palPalEntry[j].peBlue  == entries[i].peBlue) {
                e->peFlags = PC_RESERVED;
                break;
            }
        }
    }

    hPal = CreatePalette(lpPal);
    for (i = 0; i < 256; i++)
        entries[i] = lpPal->palPalEntry[i];

    g_lpDD->CreatePalette(DDPCAPS_8BIT, entries, &lpDDPal, NULL);
    lpDDPal->GetEntries(0, 0, 256, entries);
    GlobalFree(lpPal);
    return 0;
}

// 0x411490  load a 256-colour bitmap into a new offscreen surface, remapping its colours
// to the nearest entries of this palette. Tries BDbitmap\<name>.bmp, then
// ..\BDbitmap\<name>.bmp, then a BITMAP resource.
LPDIRECTDRAWSURFACE Palette::LoadBitmapSurface(LPCSTR name, LPCSTR module)
{
    char buf[256];      // file name, then the colour remap table
    LPDIRECTDRAWSURFACE lpDDS;
    DDSURFACEDESC ddsd;
    int i;
    HANDLE hFile = INVALID_HANDLE_VALUE;

    if (module == NULL) {
        wsprintfA(buf, "BDbitmap\\%s.bmp", name);
        hFile = CreateFileA(buf, GENERIC_READ, 0, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
        if (hFile == INVALID_HANDLE_VALUE) {
            wsprintfA(buf, "..\\BDbitmap\\%s.bmp", name);
            hFile = CreateFileA(buf, GENERIC_READ, 0, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
        }
    }

    if (hFile != INVALID_HANDLE_VALUE) {
        BITMAPFILEHEADER bfh;
        BITMAPINFOHEADER bih;
        DWORD nRead;
        ReadFile(hFile, &bfh, sizeof(bfh), &nRead, NULL);
        ReadFile(hFile, &bih, sizeof(bih), &nRead, NULL);
        int nColors = bih.biClrUsed ? (int)bih.biClrUsed : 256;
        RGBQUAD* rgbq = (RGBQUAD*)operator new(nColors * sizeof(RGBQUAD));   // never freed
        ReadFile(hFile, rgbq, nColors * sizeof(RGBQUAD), &nRead, NULL);
        for (i = 0; i < nColors; i++)
            buf[i] = NearestColor(RGB(rgbq[i].rgbRed, rgbq[i].rgbGreen, rgbq[i].rgbBlue));

        CreateOffscreenSurface(&lpDDS, bih.biWidth, bih.biHeight);
        ddsd.dwSize = sizeof(ddsd);
        lpDDS->GetSurfaceDesc(&ddsd);
        int width = bih.biWidth;
        int total = bih.biWidth * bih.biHeight;
        BYTE* bits = LockSurfaceBits(lpDDS);
        // Rows are read bottom-up, biWidth bytes each; row padding in the file is not skipped.
        for (int row = bih.biHeight; row > 0; row--)
            ReadFile(hFile, bits + row * ddsd.lPitch - ddsd.lPitch, width, &nRead, NULL);
        for (i = 0; i < total; i++)
            bits[i] = (BYTE)buf[(BYTE)bits[i]];
        lpDDS->Unlock(bits);
        CloseHandle(hFile);
        return lpDDS;
    }

    HMODULE hMod;
    if (module == NULL) {
        char* path = new char[256];
        GetModuleFileNameA(NULL, path, 255);
        hMod = LoadLibraryA(path);
        delete[] path;
    } else {
        hMod = LoadLibraryA(module);
    }
    HRSRC hRes = FindResourceA(hMod, name, RT_BITMAP);
    SizeofResource(hMod, hRes);
    HGLOBAL hData = LoadResource(hMod, hRes);
    BITMAPINFOHEADER* lpbih = (BITMAPINFOHEADER*)LockResource(hData);
    int nColors = lpbih->biClrUsed ? (int)lpbih->biClrUsed : 256;
    RGBQUAD* rgbq = (RGBQUAD*)operator new(nColors * sizeof(RGBQUAD));       // never freed
    memcpy(rgbq, (BYTE*)lpbih + sizeof(BITMAPINFOHEADER), nColors * sizeof(RGBQUAD));
    for (i = 0; i < nColors; i++)
        buf[i] = NearestColor(RGB(rgbq[i].rgbRed, rgbq[i].rgbGreen, rgbq[i].rgbBlue));

    int width = lpbih->biWidth;
    int stride = (width + 3) & ~3;
    int height = lpbih->biHeight < 0 ? -lpbih->biHeight : lpbih->biHeight;
    CreateOffscreenSurface(&lpDDS, width, height);
    ddsd.dwSize = sizeof(ddsd);
    lpDDS->Lock(NULL, &ddsd, 0, NULL);
    const BYTE* src = (const BYTE*)lpbih + sizeof(BITMAPINFOHEADER) + nColors * sizeof(RGBQUAD);
    int total = ddsd.lPitch * height;
    for (int row = height - 1; row >= 0; row--) {
        memcpy((BYTE*)ddsd.lpSurface + row * ddsd.lPitch, src, width);
        src += stride;
    }
    BYTE* bits = (BYTE*)ddsd.lpSurface;
    for (i = 0; i < total; i++)
        bits[i] = (BYTE)buf[(BYTE)bits[i]];
    lpDDS->Unlock(ddsd.lpSurface);
    FreeLibrary(hMod);
    return lpDDS;
}

// 0x411870  index of the palette entry closest to rgb (squared RGB distance)
BYTE Palette::NearestColor(COLORREF rgb)
{
    int r = GetRValue(rgb);
    int g = GetGValue(rgb);
    int b = GetBValue(rgb);
    int best = 0x30000;
    BYTE index = 0;
    const PALETTEENTRY* e = entries;
    for (int i = 0; i < 256; i++, e++) {
        int dr = e->peRed - r;
        int dg = e->peGreen - g;
        int db = e->peBlue - b;
        int d = dr * dr + dg * dg + db * db;
        if (d < best) {
            index = (BYTE)i;
            best = d;
            if (d < 1)
                break;
        }
    }
    return index;
}

// 0x411920
void Palette::Attach(LPDIRECTDRAWSURFACE lpDDS)
{
    lpDDS->SetPalette(lpDDPal);
}

// 0x411930
int Palette::LoadView(View** lplpView, LPCSTR name, LPCSTR module)
{
    LPDIRECTDRAWSURFACE lpDDS = LoadBitmapSurface(name, module);
    *lplpView = new View(lpDDS);
    (*lplpView)->surface->palette = this;
    return 0;
}

// 0x4119b0
int Palette::LoadViewLocked(View** lplpView, void** lplpBits, LPCSTR name, LPCSTR module)
{
    LPDIRECTDRAWSURFACE lpDDS = LoadBitmapSurface(name, module);
    *lplpView = new View(lpDDS);
    (*lplpView)->surface->palette = this;
    (*lplpView)->surface->SetBitsPointer(lplpBits);
    if (!(*lplpView)->surface->locked)
        (*lplpView)->surface->Lock();
    return 0;
}

// 0x411a50  load a bitmap and blit it over the whole of dst
int Palette::LoadInto(View* dst, LPCSTR name, LPCSTR module)
{
    View* tmp;
    LoadView(&tmp, name, module);
    int wasLocked = dst->surface->locked;
    if (wasLocked)
        dst->surface->Unlock();
    dst->surface->lpDDS->Blt(&dst->rc, tmp->surface->lpDDS, &tmp->rc, DDBLT_WAIT, NULL);
    if (wasLocked)
        dst->surface->Lock();
    delete tmp;
    return 0;
}

// 0x411af0  named colours and the invert, shade and blend lookup tables
void BuildColorTables(void)
{
    Palette* pal = g_pPalette;
    g_clrWhite   = pal->NearestColor(0xffffff);
    g_clr48865c  = 0x20;
    g_clr488668  = 0xff;
    g_clr488664  = 0;
    g_clrYellow1 = pal->NearestColor(0x004040);
    g_clrYellow2 = pal->NearestColor(0x008080);
    g_clrYellow3 = pal->NearestColor(0x00ffff);
    g_clrYellow4 = pal->NearestColor(0x80ffff);
    g_clrOrange1 = pal->NearestColor(0x002040);
    g_clrOrange2 = pal->NearestColor(0x004080);
    g_clrOrange3 = pal->NearestColor(0x0080ff);
    g_clrOrange4 = pal->NearestColor(0x80c0ff);
    g_clrRed1    = pal->NearestColor(0x000040);
    g_clrRed2    = pal->NearestColor(0x000080);
    g_clrRed3    = pal->NearestColor(0x0000ff);
    g_clrRed4    = pal->NearestColor(0x8080ff);
    g_clrGreen1  = pal->NearestColor(0x004000);
    g_clrGreen2  = pal->NearestColor(0x008000);
    g_clrGreen3  = pal->NearestColor(0x00ff00);
    g_clrGreen4  = pal->NearestColor(0x80ff80);
    g_clrBlue1   = pal->NearestColor(0x400000);
    g_clrBlue2   = pal->NearestColor(0x800000);
    g_clrBlue3   = pal->NearestColor(0xff0000);
    g_clrBlue4   = pal->NearestColor(0xff8080);

    const PALETTEENTRY* e = pal->entries;
    g_lpInvertTable = (BYTE*)GlobalAlloc(GPTR, 0x100);
    g_lpShadeTable  = (BYTE*)GlobalAlloc(GPTR, 0x2000);

    int c, l, a, b;
    for (c = 0; c < 256; c++)
        g_lpInvertTable[c] = pal->NearestColor(RGB(255 - e[c].peRed, 255 - e[c].peGreen, 255 - e[c].peBlue));

    // Shade: levels 0-15 scale towards black, 16-31 towards white.
    for (c = 0; c < 256; c++) {
        int R = e[c].peRed, G = e[c].peGreen, B = e[c].peBlue;
        for (l = 0; l < 32; l++) {
            if (l < 16) {
                g_lpShadeTable[l * 256 + c] = pal->NearestColor(RGB(R * l / 16, G * l / 16, B * l / 16));
            } else {
                int k = l - 16;
                g_lpShadeTable[l * 256 + c] = pal->NearestColor(RGB(
                    (BYTE)((256 - R) * k / 16 + R),
                    (BYTE)((256 - G) * k / 16 + G),
                    (BYTE)((256 - B) * k / 16 + B)));
            }
        }
    }

    // Blend: row a = overlay colour, column b = colour underneath.
    g_lpBlendTable = (BYTE*)GlobalAlloc(GPTR, 0x10000);
    for (a = 0; a < 256; a++) {
        int Ra = e[a].peRed, Ga = e[a].peGreen, Ba = e[a].peBlue;
        BYTE* row = g_lpBlendTable + a * 256;
        for (b = 0; b < 256; b++) {
            if (a == 0 || a == 255) {
                row[b] = (BYTE)a;
            } else if (b < 16 || b > 239) {
                row[b] = pal->NearestColor(RGB((Ra + e[b].peRed) / 2,
                                               (Ga + e[b].peGreen) / 2,
                                               (Ba + e[b].peBlue) / 2));
            } else {
                int lum = ((unsigned)(e[b].peRed * 30 + e[b].peBlue * 11 + e[b].peGreen * 59)) / 100
                        + ((unsigned)(Ba * 11 + Ga * 59 + Ra * 30)) / 100;
                if (b < 192 && b > 31)
                    row[b] = (BYTE)((b & 0xe0) + (lum >> 4));
                else
                    row[b] = (BYTE)((b & 0xf0) + (lum >> 5));
            }
        }
    }

    for (a = 0; a < 256; a++)
        g_lpBlendTable[a * 256 + 2] = (BYTE)((unsigned)(e[a].peGreen + e[a].peRed + e[a].peBlue) / 48 + 64);
    for (a = 0; a < 256; a++)
        g_lpBlendTable[a * 256 + 0xfa] = (BYTE)((unsigned)(e[a].peGreen + e[a].peRed + e[a].peBlue) / 24 + 64);
    for (a = 0; a < 256; a++)
        g_lpBlendTable[a * 256 + 7] = 0x5e;
    for (a = 0; a < 256; a++)
        g_lpBlendTable[a * 256 + 0] = 0;
    for (a = 0; a < 256; a++)
        g_lpBlendTable[a * 256 + 10] = (BYTE)((unsigned)(e[a].peRed + e[a].peGreen + e[a].peBlue) / 48 + 48);
}
