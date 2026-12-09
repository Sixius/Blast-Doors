// palette.cpp - the game palette, its shade and blend tables, and the GDI brushes and pens
// (original 0x41bd90-0x41c9ef; the brush and pen globals are static initialisers).

#include "blast.h"
#include <string.h>

HPALETTE             g_hPalette;            // 0x49e968
IDirectDrawPalette*  g_lpDDPalette;         // 0x49e94c
PALETTEENTRY         g_Palette[256];        // 0x49e978
BYTE*                g_pShadeTable;         // 0x49ed88
BYTE*                g_pBlendTable;         // 0x49ed84

// 0x456590  colours of the brushes and pens below
COLORREF        g_crBlack     = PALETTEINDEX(0);        // 0x456590  (also used by the widgets)
COLORREF        g_crWhite     = RGB(255, 255, 255);     // 0x456594
COLORREF        g_crGrey      = PALETTEINDEX(7);        // 0x456598
static COLORREF s_crDarkGreen = RGB(0, 128, 0);         // 0x45659c
static COLORREF s_crGreen     = RGB(0, 255, 0);         // 0x4565a0
static COLORREF s_crRed       = RGB(255, 0, 0);         // 0x4565a4
static COLORREF s_crOrange    = RGB(255, 128, 0);       // 0x4565a8
COLORREF        g_crYellow    = RGB(255, 255, 0);       // 0x4565ac
COLORREF g_crGreen2           = RGB(0, 255, 0);         // 0x4565b0
COLORREF        g_crBlue      = RGB(0, 0, 255);         // 0x4565b4
static COLORREF s_crCyan      = RGB(0, 255, 255);       // 0x4565b8

// Static initialisers 0x41bd90-0x41c14f, in this order.
HBRUSH g_hbrBlack      = CreateSolidBrush(g_crBlack);      // 0x49e960
HBRUSH g_hbrWhite      = CreateSolidBrush(g_crWhite);      // 0x49e930
HBRUSH g_hbrGrey       = CreateSolidBrush(g_crGrey);       // 0x49e92c
HBRUSH g_hbrDarkGreen  = CreateSolidBrush(s_crDarkGreen);  // 0x49ed80
HBRUSH g_hbrGreen      = CreateSolidBrush(s_crGreen);      // 0x49e928
HBRUSH g_hbrRed        = CreateSolidBrush(s_crRed);        // 0x49e940
HBRUSH g_hbrOrange     = CreateSolidBrush(s_crOrange);     // 0x49e950
HBRUSH g_hbrYellow     = CreateSolidBrush(g_crYellow);     // 0x49e95c
HBRUSH g_hbrGreen2     = CreateSolidBrush(g_crGreen2);     // 0x49e944
HBRUSH g_hbrBlue       = CreateSolidBrush(g_crBlue);       // 0x49e96c
HBRUSH g_hbrCyan       = CreateSolidBrush(s_crCyan);       // 0x49e970
HPEN   g_hpenBlack1     = CreatePen(PS_SOLID, 1, g_crBlack);     // 0x49ed78
HPEN   g_hpenBlack2     = CreatePen(PS_SOLID, 2, g_crBlack);     // 0x49ed7c
HPEN   g_hpenRed1       = CreatePen(PS_SOLID, 1, s_crRed);       // 0x49e948
HPEN   g_hpenGrey1      = CreatePen(PS_SOLID, 1, g_crGrey);      // 0x49e934
HPEN   g_hpenGrey2      = CreatePen(PS_SOLID, 2, g_crGrey);      // 0x49e938
HPEN   g_hpenGrey3      = CreatePen(PS_SOLID, 3, g_crGrey);      // 0x49e93c
HPEN   g_hpenDarkGreen1 = CreatePen(PS_SOLID, 1, s_crDarkGreen); // 0x49e964
HPEN   g_hpenGreen1     = CreatePen(PS_SOLID, 1, s_crGreen);     // 0x49e954
HPEN   g_hpenGreen3     = CreatePen(PS_SOLID, 3, s_crGreen);     // 0x49e958

// 0x41c150
bool LoadGamePalette(void)
{
    if (!CreateGamePalette("BLASTCOLORS"))
        return false;
    g_pShadeTable = (BYTE*)malloc(0x2000);
    if (g_pShadeTable == NULL)
        return false;
    BuildShadeTable();
    g_pBlendTable = (BYTE*)malloc(0x10000);
    if (g_pBlendTable == NULL)
        return false;
    BuildBlendTable();
    BuildScreenBmi();
    return true;
}

// 0x41c1b0
void SelectGamePalette(void)
{
    if (g_lpDDSPrimary == NULL)
        return;
    HDC hdc;
    g_lpDDSPrimary->GetDC(&hdc);
    SelectPalette(hdc, g_hPalette, FALSE);
    RealizePalette(hdc);
    g_lpDDSPrimary->ReleaseDC(hdc);
    g_lpDDSPrimary->SetPalette(g_lpDDPalette);
}

// 0x41c210
void FreePaletteTables(void)
{
    if (g_pShadeTable != NULL) {
        free(g_pShadeTable);
        g_pShadeTable = NULL;
    }
    // QUIRK: the test is the wrong way round, so the blend table is never freed.
    if (g_pBlendTable == NULL) {
        free(g_pBlendTable);
        g_pBlendTable = NULL;
    }
}

// 0x41c250
// A malloc'd copy of a PALETTE resource. QUIRK: *size is set before the copy can fail.
BYTE* LoadPaletteResource(LPCSTR name, DWORD* size)
{
    HRSRC hr = FindResourceA(NULL, name, "PALETTE");
    if (hr == NULL)
        return NULL;
    *size = SizeofResource(NULL, hr);
    if (*size == 0)
        return NULL;
    HGLOBAL hg = LoadResource(NULL, hr);
    if (hg == NULL)
        return NULL;
    void* p = LockResource(hg);
    if (p == NULL)
        return NULL;
    BYTE* copy = (BYTE*)malloc(*size);
    if (copy == NULL)
        return NULL;
    memcpy(copy, p, *size);
    return copy;
}

// 0x41c2d0
// Builds the logical palette from a RIFF .pal resource: the 20 Windows static colours stay,
// the 236 others are the game's (marked PC_RESERVED where they duplicate a static colour).
bool CreateGamePalette(LPCSTR name)
{
    DWORD size;
    BYTE* data = LoadPaletteResource(name, &size);
    if (data == NULL)
        return false;
    if (size < 0x418) {
        free(data);
        return false;
    }
    for (int i = 0; i < 256; i++) {
        g_Palette[i].peRed   = data[0x18 + i * 4];
        g_Palette[i].peGreen = data[0x19 + i * 4];
        g_Palette[i].peBlue  = data[0x1a + i * 4];
        g_Palette[i].peFlags = 0;
    }
    free(data);
    LOGPALETTE* lp = (LOGPALETTE*)malloc(0x408);
    lp->palVersion = 0x300;
    lp->palNumEntries = 256;
    HDC hdc = GetDC(NULL);
    UINT nSys = GetSystemPaletteEntries(hdc, 0, 256, lp->palPalEntry);
    ReleaseDC(NULL, hdc);
#ifndef BD_ORIGINAL
    // WIN11: the desktop is never palettized, so GetSystemPaletteEntries returns nothing and
    // the 20 static colours would be garbage. Put the default static colours in their place,
    // as Win95 in 640x480x8 gave them.
    if (nSys == 0) {
        HPALETTE hDef = (HPALETTE)GetStockObject(DEFAULT_PALETTE);
        GetPaletteEntries(hDef, 0, 10, &lp->palPalEntry[0]);
        GetPaletteEntries(hDef, 10, 10, &lp->palPalEntry[246]);
    }
#else
    (void)nSys;
#endif
    for (int i = 0; i < 10; i++) {
        lp->palPalEntry[i].peFlags = 0;
        lp->palPalEntry[246 + i].peFlags = 0;
    }
    for (int i = 10; i < 246; i++) {
        PALETTEENTRY* e = &lp->palPalEntry[i];
        e->peFlags = PC_NOCOLLAPSE;
        e->peRed   = g_Palette[i].peRed;
        e->peGreen = g_Palette[i].peGreen;
        e->peBlue  = g_Palette[i].peBlue;
        for (int j = 246; j < 256; j++) {
            if (lp->palPalEntry[j].peRed == g_Palette[i].peRed &&
                lp->palPalEntry[j].peGreen == g_Palette[i].peGreen &&
                lp->palPalEntry[j].peBlue == g_Palette[i].peBlue) {
                e->peFlags = PC_RESERVED;
                break;
            }
        }
    }
    g_hPalette = CreatePalette(lp);
    for (int i = 0; i < 256; i++)
        g_Palette[i] = lp->palPalEntry[i];
    HRESULT hr;
#ifndef BD_ORIGINAL
    hr = E_FAIL;                    // WIN11: the original leaves this uninitialised on failure
#endif
    if (g_lpDD->CreatePalette(DDPCAPS_8BIT, g_Palette, &g_lpDDPalette, NULL) == DD_OK)
        hr = g_lpDDPalette->GetEntries(0, 0, 256, g_Palette);
    free(lp);
    return hr == DD_OK;
}

// 0x41c480
int NearestColorRef(COLORREF c)
{
    return NearestColor(c & 0xff, (c >> 8) & 0xff, (c >> 16) & 0xff);
}

// 0x41c4b0  index of the closest palette colour; an exact match ends the search
int NearestColor(int r, int g, int b)
{
    int best = 0x30000;
    int found = 0;
    for (int i = 0; i < 256; i++) {
        int dr = g_Palette[i].peRed - r;
        int dg = g_Palette[i].peGreen - g;
        int db = g_Palette[i].peBlue - b;
        int d = dr * dr + dg * dg + db * db;
        if (d < best) {
            best = d;
            found = i;
            if (d <= 0)
                return i;
        }
    }
    return found;
}

// 0x41c520
// table[level * 256 + colour]: levels 0-15 fade the colour to black, 16-31 towards white.
void BuildShadeTable(void)
{
    for (int c = 0; c < 256; c++) {
        int r = g_Palette[c].peRed;
        int g = g_Palette[c].peGreen;
        int b = g_Palette[c].peBlue;
        int sr = 0, sg = 0, sb = 0;
        for (int k = 0; k < 32; k++) {
            int nr, ng, nb;
            if (k < 16) {
                nr = sr / 16;
                ng = sg / 16;
                nb = sb / 16;
            } else {
                int n = k - 16;
                nb = (256 - b) * n / 16 + b;
                ng = (256 - g) * n / 16 + g;
                nr = (256 - r) * n / 16 + r;
            }
            g_pShadeTable[k * 256 + c] = (BYTE)NearestColor(nr, ng, nb);
            sb += b;
            sg += g;
            sr += r;
        }
    }
}

// 0x41c650
// table[under * 256 + over] for translucent sprites. Over a mid-palette colour the result keeps
// the under colour's 32-entry (16-191) or 16-entry (192-239) ramp and takes the summed
// brightness; elsewhere it is the nearest colour to the average. Some over colours are special:
// 0 black, 2/10 grey ramps, 7/247 fixed greens, 246 see-through, 248/250/252 other ramps.
void BuildBlendTable(void)
{
    for (int u = 0; u < 256; u++) {
        int ug = g_Palette[u].peGreen;
        int ur = g_Palette[u].peRed;
        int ub = g_Palette[u].peBlue;
        for (int o = 0; o < 256; o++) {
            BYTE* t = &g_pBlendTable[u * 256 + o];
            const PALETTEENTRY* p = &g_Palette[o];
            if (u == 0 || u == 255) {
                *t = (BYTE)u;
            } else if (o < 16 || o >= 240) {
                *t = (BYTE)NearestColorRef(RGB((p->peRed + ur) / 2, (p->peGreen + ug) / 2,
                                               (p->peBlue + ub) / 2));
            } else {
                int lum = (p->peBlue * 11 + p->peRed * 30 + p->peGreen * 59) / 100 +
                          (ub * 11 + ur * 30 + ug * 59) / 100;
                if (o < 192)
                    *t = (BYTE)((o & 0xe0) + (char)(lum >> 4));
                else
                    *t = (BYTE)((o & 0xf0) + (char)(lum >> 5));
            }
        }
    }
    BYTE light = (BYTE)NearestColor(0xe8, 0xff, 0xe8);
    BYTE green = (BYTE)NearestColor(0, 0xa8, 0);
    for (int u = 0; u < 256; u++) {
        unsigned sum = g_Palette[u].peGreen + g_Palette[u].peRed + g_Palette[u].peBlue;
        BYTE* row = &g_pBlendTable[u * 256];
        row[0] = 0;
        row[2] = (BYTE)(sum / 48 + 0x40);
        row[7] = light;
        row[10] = (BYTE)(sum / 48 + 0x30);
        row[246] = (BYTE)u;
        row[247] = green;
        row[248] = (BYTE)(sum / 24 + 0x20);
        row[252] = (BYTE)(sum / 24 - 0x40);
        row[250] = (BYTE)(sum / 24 + 0x40);
    }
}

// 0x41c920  BITMAPINFO for drawing the 640x480 back buffer with StretchDIBits
void BuildScreenBmi(void)
{
    g_lpScreenBmi = (BITMAPINFO*)malloc(0x428);
    BITMAPINFOHEADER* h = &g_lpScreenBmi->bmiHeader;
    h->biSize = sizeof *h;
    h->biWidth = SCREEN_WIDTH;
    h->biHeight = -SCREEN_HEIGHT;
    h->biPlanes = 1;
    h->biBitCount = 8;
    h->biCompression = 0;
    h->biSizeImage = 0;
    h->biXPelsPerMeter = 0;
    h->biYPelsPerMeter = 0;
    h->biClrUsed = 0;
    h->biClrImportant = 0;
    for (int i = 0; i < 256; i++) {
        g_lpScreenBmi->bmiColors[i].rgbBlue  = g_Palette[i].peBlue;
        g_lpScreenBmi->bmiColors[i].rgbGreen = g_Palette[i].peGreen;
        g_lpScreenBmi->bmiColors[i].rgbRed   = g_Palette[i].peRed;
    }
}
