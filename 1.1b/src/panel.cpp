// panel.cpp - the battle screen's tool panel (original module 0x415f70-0x4174cf).

#include <windows.h>
#include <string.h>
#include "surface.h"
#include "panel.h"
#include "battle.h"
#include "infopanel.h"
#include "player.h"
#include "entry.h"
#include "store.h"
#include "shot.h"
#include "gamedata.h"
#include "sound.h"
#include "pen.h"
#include "present.h"

SpriteRect g_rcSprites[63] = {                                      // 0x430c30
    { 100, 198,  44,  50 }, { 144, 198,  44,  50 }, { 188, 198,  44,  50 }, { 232, 198,  44,  50 },
    {   0,   0,   0,   0 }, {   0,   0,   0,   0 }, {   0,   0,   0,   0 }, {   0,   0,   0,   0 },
    { 240,  40,  35,  37 }, { 280,  40,  35,  37 },
    {   0, 200, 100,  58 }, {   0,  80, 100,  58 }, { 100,  80, 100,  58 }, {   0, 140, 100,  58 },
    { 100, 140, 100,  58 },
    {   0,   0,  40,  40 }, {  40,   0,  40,  40 }, {  80,   0,  40,  40 }, { 120,   0,  40,  40 },
    { 100,   0,  20,  20 }, { 140,   0,  20,  20 }, {  80,  20,  20,  20 }, { 120,  20,  20,  20 },
    {   0,  40,  39,  39 }, {  40,  40,  39,  39 }, {  80,  40,  39,  39 }, { 120,  40,  39,  39 },
    { 160,  40,  39,  39 }, { 200,  40,  39,  39 },
    { 241,  41,  35,  33 }, { 281,  41,  35,  33 },
    { 320,   0,  90, 108 }, { 320, 108,  90, 108 },
    { 320, 216,  46,  18 }, { 366, 216,  46,  18 }, { 320, 234,  46,  18 }, { 366, 234,  46,  18 },
    { 320, 252,  32,  13 }, { 352, 252,  32,  13 }, { 320, 265,  32,  13 }, { 352, 265,  32,  13 },
    { 100, 280,  20,  20 }, { 120, 280,  20,  20 }, { 140, 280,  20,  20 }, { 160, 280,  20,  20 },
    { 180, 280,  20,  20 }, { 200, 280,  20,  20 }, { 220, 280,  20,  20 }, { 240, 280,  20,  20 },
    { 200,  80,  35,  33 }, { 235,  80,  35,  33 }, { 200, 113,  35,  33 }, { 235, 113,  35,  33 },
    { 100, 248,  26,  26 }, { 126, 248,  26,  26 }, { 152, 248,  26,  26 }, { 178, 248,  26,  26 },
    { 204, 248,  26,  26 },
    { 100, 274,  26,  26 }, { 126, 274,  26,  26 }, { 152, 274,  26,  26 }, { 178, 274,  26,  26 },
    { 204, 274,  26,  26 }
};

// 0x4169e0
// Copies a sprite frame, opaque, onto the work surface. The screen's row step is taken as
// 640, not its pitch.
void DrawSprite(int index, int x, int y)
{
    int sx = g_rcSprites[index].x;
    int sy = g_rcSprites[index].y;
    unsigned w = g_rcSprites[index].w;
    int h = g_rcSprites[index].h;

    Surface* ds = g_pScreen->surface;
    int dtop = g_pScreen->rc.top;
    int dleft = g_pScreen->rc.left;
    if (!ds->locked)
        ds->Lock();
    int stop = g_pSprites->rc.top;
    int sleft = g_pSprites->rc.left;
    BYTE* dst = (BYTE*)ds->lockDesc.lpSurface + ds->lockDesc.lPitch * (dtop + y) + dleft + x;
    Surface* ss = g_pSprites->surface;
    if (!ss->locked)
        ss->Lock();
    BYTE* src = (BYTE*)ss->lockDesc.lpSurface + ss->lockDesc.lPitch * (stop + sy) + sleft + sx;
    for (; h > 0; h--) {
        memcpy(dst, src, w);
        dst += SCREEN_WIDTH;
        src += g_pSprites->surface->lockDesc.lPitch;
    }
}

// ---------------------------------------------------------------------------
// The rest of the module: the battle screen's tool panel (gauges, player bar, turn lights,
// status box), the game-over letters, the slid-up control panel and the screenshot.
//
// QUIRK: the screen is addressed with a fixed row length of 640 (and the strip with 512, the
// world view with 524) throughout, whatever the surfaces' pitch.

int     g_nTurnTime = 48;           // 0x4310f0  time left in the human's turn, 1024 per light
static const char* s_pszGauge[4] = { "Structure", "Shields", "Computer", "Coolant" }; // 0x4310e0
static RECT s_rcGaugeBar[4] = {                                 // 0x431128
    { 14, 197, 110, 204 }, { 14, 248, 111, 255 }, { 14, 299, 111, 306 }, { 14, 350, 111, 357 },
};
static RECT s_rcGaugeAnim[4] = {                                // 0x431168
    { 54, 160, 109, 192 }, { 54, 211, 109, 243 }, { 54, 262, 109, 294 }, { 54, 313, 109, 345 },
};
static RECT s_rcStatus = { 15, 32, 105, 140 };                  // 0x4311e8
static RECT s_rcPlayerBar = { 4, 4, 636, 21 };                  // 0x4311f8
static const int s_nGaugeStat[4] = { 0, 1, 2, 3 };              // 0x431210
static const char* s_pszTurn[3] = { "YOUR TURN!", "Waiting...", "---DEAD---" }; // 0x431230
// 0x431248  status box animation: the tank (frames 0..15, 0x26,100) and the cannon (16..31)
static const int s_nStatusAnim[16] = {
    33, 34, 35, 36, 36, 35, 34, 33, 37, 38, 39, 40, 40, 39, 38, 37,
};

#pragma pack(push, 1)
struct LetterPart {                 // 0x11 bytes
    RECT rc;
    BYTE kind;                      // 0 rectangle, 1 QuarterRight, 2 QuarterDown, 3 QuarterUp
};
#pragma pack(pop)
// 0x4312a8  the four letters of the game-over screen; s_nLetterEnd[i] ends letter i
static const LetterPart s_Letters[22] = {
    { { 20, 140, 100, 180 }, 0 }, { { 20, 300, 100, 340 }, 0 }, { { 20, 180, 60, 300 }, 0 },
    { { 100, 180, 140, 300 }, 0 }, { { 100, 140, 140, 180 }, 2 }, { { 100, 300, 140, 340 }, 3 },
    { { 180, 140, 300, 180 }, 0 }, { { 180, 300, 300, 340 }, 0 }, { { 180, 180, 220, 300 }, 0 },
    { { 220, 220, 260, 260 }, 0 }, { { 340, 140, 380, 180 }, 1 }, { { 420, 140, 460, 180 }, 2 },
    { { 380, 140, 420, 180 }, 0 }, { { 380, 220, 420, 260 }, 0 }, { { 340, 180, 380, 340 }, 0 },
    { { 420, 180, 460, 340 }, 0 }, { { 500, 140, 580, 180 }, 0 }, { { 500, 300, 580, 340 }, 0 },
    { { 500, 180, 540, 300 }, 0 }, { { 580, 180, 620, 300 }, 0 }, { { 580, 140, 620, 180 }, 2 },
    { { 580, 300, 620, 340 }, 3 },
};
static const short s_nLetterEnd[4] = { 6, 10, 16, 22 };          // 0x431420

int     g_nToolAnim = -1;           // 0x432044  status box animation frame, -1 none
View*   g_pToolAnim;                // 0x4886b0  BDbitmap\toolanim.bmp: the gauge animations
int     g_nToolMode;                // 0x4886c0
static int s_nGaugeFrame[4];        // 0x4886d0

void DrawGauges(Pen* pen);
void DrawPlayerBar(Pen* pen);
void DrawTurnLights(Pen* pen);
void DrawStatus(Pen* pen);
void DrawGaugeAnim(int i, int level);
void DrawWarning(Pen* pen);
void PanelOverlay(void);

// 0x415f70  F12: writes the screen to saveshot\sd<time>.bmp
void SaveScreenshot(void)
{
#pragma pack(push, 2)
    struct {
        WORD  bfType;
        DWORD bfSize;
        WORD  bfReserved1, bfReserved2;
        DWORD bfOffBits;
    } bf = { 0x4d42, 0x4b436, 0, 0, 0x436 };
#pragma pack(pop)
    BITMAPINFOHEADER bi = { 0x28, 0x280, 0x1e0, 1, 8, 0, 0, 0, 0, 0, 0 };
    BYTE* pal = (BYTE*)operator new(0x400);
    for (int i = 0; i < 0x100; i++) {
        pal[i * 4 + 2] = g_pPalette->entries[i].peRed;
        pal[i * 4 + 1] = g_pPalette->entries[i].peGreen;
        pal[i * 4 + 0] = g_pPalette->entries[i].peBlue;
        pal[i * 4 + 3] = 0;
    }
    char* name = (char*)operator new(0x100);
    wsprintfA(name, "saveshot\\sd%u.bmp", timeGetTime());
    HANDLE h = CreateFileA(name, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (h == INVALID_HANDLE_VALUE) {
        operator delete(name);
        operator delete(pal);
        return;
    }
    DWORD n;
    WriteFile(h, &bf, 0xe, &n, NULL);
    WriteFile(h, &bi, 0x28, &n, NULL);
    WriteFile(h, pal, 0x400, &n, NULL);
    BYTE* row = g_pScreen->Bits() + 479 * SCREEN_WIDTH;
    for (int y = 0x1e0; y != 0; y--) {
        WriteFile(h, row, 0x280, &n, NULL);
        row -= 0x280;
    }
    CloseHandle(h);
    operator delete(name);
    operator delete(pal);
}

// 0x416160  what: 1 gauges, 2 player bar, 4 status box, 8 turn lights
void DrawToolPanel(BYTE what)
{
    Pen pen(g_pScreen->Bits(), SCREEN_WIDTH, SCREEN_HEIGHT);
    if (what & 1)
        DrawGauges(&pen);
    if (what & 2)
        DrawPlayerBar(&pen);
    if (what & 8)
        DrawTurnLights(&pen);
    if (what & 4)
        DrawStatus(&pen);
}

// 0x416240  the human's four stats: animation and bar
void DrawGauges(Pen* pen)
{
    BYTE colors[4];
    colors[0] = g_clrRed3;
    colors[1] = g_clrOrange3;
    colors[3] = g_clrGreen3;
    colors[2] = g_clrYellow3;
    Player* me = &g_Players[g_nProfile];
    if (me->state == PS_DEAD)
        return;
    int level[4];
    pen->color = 0x3f;
    pen->shadow = 0x20;
    pen->font = 2;
    pen->bShadow = 1;
    for (int i = 0; i < 4; i++) {
        int v = (me->stat[s_nGaugeStat[i]] << 8) / g_nTankStat[i];
        if (v < 0)
            v = 0;
        else if (v > 0xff)
            v = 0xff;
        level[i] = v;
        DrawGaugeAnim(i, v);
    }
    pen->font = 3;
    pen->bShadow = 0;
    pen->color = 0x20;
    for (int i = 0; i < 4; i++) {
        RECT* r = &s_rcGaugeBar[i];
        pen->FillRect(r->left, r->top, r->right, r->bottom, g_clrWhite);
        int x = ((r->right - r->left) * level[i]) / 0xff + r->left;
        pen->FillRect(r->left, r->top, x, r->bottom, colors[(level[i] * 4) / 256]);
        // QUIRK: the line is drawn in the colour left from the gauge before (0x14), but
        // 0x20 for the first.
        pen->MoveTo(x, r->top);
        pen->LineTo(x, r->bottom);
        pen->color = 0;
        pen->FrameRect(r->left, r->top, r->right, r->bottom);
        pen->font = 4;
        pen->color = 0x14;
        short w = pen->StringWidth(s_pszGauge[i]);
        pen->MoveTo((r->left - w + r->right) / 2, r->top + 1);
        pen->DrawString(s_pszGauge[i]);
    }
    if ((BYTE)g_n489200 % 16 > 7)
        DrawWarning(pen);
}

// 0x4164a0  the players still in, in turn order, across the top; the one whose turn it is
// framed
void DrawPlayerBar(Pen* pen)
{
    int width = s_rcPlayerBar.right - s_rcPlayerBar.left;
    pen->color = 0x20;
    pen->font = 2;
    int alive = 0;
    for (int i = 0; i < g_nPlayers; i++)
        if (g_nTurnOrder[i] != 8 && g_Players[g_nTurnOrder[i]].state != PS_DEAD)
            alive++;
    if (alive <= 0)
        return;
    int acc = 0;
    for (int i = 0; i < g_nPlayers; i++) {
        int top = s_rcPlayerBar.top;
        int bottom = s_rcPlayerBar.bottom;
        if (g_nTurnOrder[i] == 8)
            continue;
        Player* p = &g_Players[g_nTurnOrder[i]];
        if (p->state == PS_DEAD)
            continue;
        int left = acc / alive + 4;
        acc += width;
        int right = acc / alive + 4;
        pen->GradientRect(left, top, right, bottom, p->color);
        short w = pen->StringWidth(p->name) + pen->NumberWidth(i + 1) + pen->CharWidth(' ');
        pen->MoveTo((left - w + right) / 2, top + 2);
        pen->DrawNumber(i + 1);
        pen->DrawChar(' ');
        pen->DrawString(p->name);
        if (i == g_n489268) {
            pen->color = 0x3f;
            pen->FrameRect2(left, top, right, bottom);
            pen->color = 0x20;
        }
    }
}

// 0x416690  the column of 61 lights showing the time left in the human's turn
void DrawTurnLights(Pen* pen)
{
    static const BYTE spent[4][4] = {
        { 0x28, 0x32, 0x32, 0x28 }, { 0x32, 0x1e, 0x1e, 0x32 },
        { 0x32, 0x32, 0x1e, 0x32 }, { 0x28, 0x32, 0x32, 0x28 },
    };
    static const BYTE left[4][4] = {
        { 0x12, 0x18, 0x18, 0x12 }, { 0x18, 0x1c, 0x1c, 0x18 },
        { 0x18, 0x18, 0x18, 0x18 }, { 0x12, 0x18, 0x18, 0x12 },
    };
    int t = g_nTurnTime / 1024;
    if (g_nProfile != g_nTurnOrder[g_n489268])
        return;
    BYTE* p = pen->bits + pen->width * 0xa1 + 8;
    for (int i = 0x3d; i > 0; i--) {
        const BYTE (*c)[4] = t < i ? spent : left;
        for (int r = 0; r < 4; r++)
            for (int x = 0; x < 4; x++)
                p[r * 0x280 + x] = c[r][x];
        p += 0xc80;
    }
}

// 0x4167b0  the status box: the human's state, name, kills and score
void DrawStatus(Pen* pen)
{
    pen->color = 0x5c;
    pen->font = 2;
    int x = s_rcStatus.left;
    int y = s_rcStatus.top;
    Player* me = &g_Players[g_nProfile];
    BYTE state = me->state;
    DrawSprite(0x20 - (me->state == PS_ALIVE), x, y);
    const char* s;
    if (me->state != PS_ALIVE)
        s = s_pszTurn[2];
    else if (g_nTurnOrder[g_n489268] == g_nProfile)
        s = s_pszTurn[0];
    else
        s = s_pszTurn[1];
    short w = pen->StringWidth(s);
    pen->MoveTo((0x6c - w) / 2 + x, y + 5);
    pen->DrawString(s);
    w = pen->StringWidth(me->name);
    pen->MoveTo((0x6c - w) / 2 + x, y + 0x10);
    pen->DrawString(me->name);
    w = pen->StringWidth("Kills: ");
    short nw = pen->NumberWidth(me->unknown85);
    pen->MoveTo((0x6c - (short)(w + nw)) / 2 + x, y + 0x1b);
    pen->DrawString("Kills: ");
    pen->DrawNumber(me->unknown85);
    w = pen->StringWidth("Score: ");
    nw = pen->NumberWidth(me->unknown92);
    pen->MoveTo((0x6c - (short)(w + nw)) / 2 + x, y + 0x25);
    pen->DrawString("Score: ");
    pen->DrawNumber(me->unknown92);
    if (state != PS_ALIVE)
        return;
    if (g_nToolAnim > 15)
        DrawSprite(s_nStatusAnim[g_nToolAnim / 2], 0x43, 0x7f);
    else if (g_nToolAnim >= 0)
        DrawSprite(s_nStatusAnim[g_nToolAnim / 2], 0x26, 100);
}

// 0x416ad0  a sprite frame less its top row and left column, one pixel down and right: a
// pressed button
void DrawSpritePressed(int index, int x, int y)
{
    SpriteRect* r = &g_rcSprites[index];
    BYTE* dst = g_pScreen->Bits() + g_pScreen->Pitch() * (y + 1) + x + 1;
    BYTE* src = g_pSprites->Bits() + g_pSprites->Pitch() * r->y + r->x;
    for (int h = r->h - 1; h > 0; h--) {
        memcpy(dst, src, r->w - 1);
        dst += SCREEN_WIDTH;
        src += g_pSprites->Pitch();
    }
}

// 0x416bd0  the next frame of gauge i's animation; level 0..255 picks one of four rows
void DrawGaugeAnim(int i, int level)
{
    if (level < 0)
        level = 0;
    else if (level > 0xff)
        level = 0xff;
    int row = (i * 4 - (level * 4) / 256 + 3) * 0x21;
    BYTE* src = g_pToolAnim->Bits() + g_pToolAnim->Pitch() * row + s_nGaugeFrame[i] * 0x38;
    BYTE* dst = g_pScreen->Bits() + g_pScreen->Pitch() * s_rcGaugeAnim[i].top +
                s_rcGaugeAnim[i].left;
    for (int h = 0x21; h != 0; h--) {
        memcpy(dst, src, 0x38);
        src += g_pToolAnim->Pitch();
        dst += g_pScreen->Pitch();
    }
    s_nGaugeFrame[i] = (s_nGaugeFrame[i] + 1) % 8;
}

// 0x416d20  the human is out: "GAME" (or whatever the four letters are) in big blocks, one
// letter every 750 ms, then the FULLTOOL panel with the letters small in the status box.
void ShowGameOver(void)
{
    Pen pen(g_pScreen->Bits(), SCREEN_WIDTH, SCREEN_HEIGHT);
    pen.color = 0x18;
    short k = 0;
    DWORD t;
    for (int letter = 0; letter < 4; letter++) {
        t = GetTickCount();
        for (; k < s_nLetterEnd[letter]; k++) {
            const RECT* r = &s_Letters[k].rc;
            switch (s_Letters[k].kind) {
            case 0: pen.FillRect(r->left, r->top, r->right, r->bottom, 0x18); break;
            case 1: pen.QuarterRight(r->left, r->top, r->right, r->bottom, 0x18); break;
            case 2: pen.QuarterDown(r->left, r->top, r->right, r->bottom, 0x18); break;
            case 3: pen.QuarterUp(r->left, r->top, r->right, r->bottom, 0x18); break;
            }
        }
        PlaySfx(&g_sndUI[11]);
        PresentScreen();
        while (GetTickCount() <= t + 750)
            ;
    }
    g_pPalette->LoadInto(g_pScreen, "FULLTOOL", NULL);
    DrawWorld(0xf);
    DrawToolPanel(0xf);
    while (GetTickCount() <= t + 750)
        ;
    t = GetTickCount();
    int bx = s_rcStatus.left;
    int by = s_rcStatus.top;
    while (GetTickCount() <= t + 1250)
        ;
    k = 0;
    for (int letter = 0; letter < 4; letter++) {
        for (; k < s_nLetterEnd[letter]; k++) {
            const RECT* r = &s_Letters[k].rc;
            RECT rc;
            rc.left = r->left / 7 + bx;
            rc.right = r->right / 7 + bx;
            rc.top = r->top / 7 + by;
            rc.bottom = r->bottom / 7 + by;
            switch (s_Letters[k].kind) {
            case 0: pen.FillRect(rc.left, rc.top, rc.right, rc.bottom, 0x18); break;
            case 1: pen.QuarterRight(rc.left, rc.top, rc.right, rc.bottom, 0x18); break;
            case 2: pen.QuarterDown(rc.left, rc.top, rc.right, rc.bottom, 0x18); break;
            case 3: pen.QuarterUp(rc.left, rc.top, rc.right, rc.bottom, 0x18); break;
            }
        }
    }
    PlaySfx(&g_sndUI[11]);
    RECT rc;
    SetRect(&rc, 0, 0, 800, 0x1e0);     // QUIRK: 800 wide; PresentArea clips it to 640
    PresentArea(rc.left, rc.top, rc.right, rc.bottom);
    HumanOut();
}

// 0x417160  blinks over the computer gauge (g_n489200): a piece of stuff.bmp, white clear
void DrawWarning(Pen* pen)
{
    BYTE* dst = pen->bits + (s_rcGaugeAnim[2].top + 7) * pen->width + 2 + s_rcGaugeAnim[2].left;
    BYTE* src = g_pStuff->Bits() + g_pStuff->Pitch() * 0xd2 + 0xf0;
    for (int y = 0x12; y != 0; y--) {
        for (int x = 0; x < 0x34; x++)
            if (src[x] != g_clrWhite)
                dst[x] = src[x];
        dst += pen->width;
        src += g_pStuff->Pitch();
    }
}

// 0x417200
int LoadToolAnim(void)
{
    g_pPalette->LoadView(&g_pToolAnim, "toolanim", NULL);
    g_pToolAnim->Bits();                // locks it
    return 1;
}

// 0x417240  blends the control panel (g_pStripView), slid up by g_nPanelSlide, over the screen
// at x 0x78. Its lower part narrows by a pixel each side per row, like the world view's edge.
void PanelOverlay(void)
{
    int slide = g_nPanelSlide;
    if (slide <= 0)
        return;
    if (slide >= 0x7e)
        slide = 0x7e;
    int top = 0x1d8 - slide;
    int width = 0x200;
    int full = 0x187 - top;
    int slant = 0x1d8 - (top > 0x187 ? top : 0x187);
    BYTE* src = g_pStripView->Bits();
    BYTE* dst = g_pScreen->Bits() + top * 0x280 + 0x78;
    if (top > 0x187) {
        int cut = top - 0x187;
        src += cut;
        dst += cut;
        width = (0x100 - cut) * 2;
    }
    const BYTE* blend = g_lpBlendTable;
    for (; full > 0; full--) {
        for (int x = 0; x < 0x200; x++, src++, dst++)
            *dst = blend[(*dst << 8) | *src];
        dst += 0x80;
    }
    do {
        for (int x = 0; x < width; x++, src++, dst++)
            *dst = blend[(*dst << 8) | *src];
        dst += 0x281 - width;
        src += 0x201 - width;
        width -= 2;
    } while (--slant != 0);
}

// 0x4173b0  copies the world view to the screen, cut to an octagon, and the panel over it
void PresentWorld(void)
{
    BYTE* dst = g_pScreen->Bits() + 0x3f48;            // (200, 25)
    BYTE* src = g_pWorldView->Bits() + 0x3380;
    int w = 0x160;
    for (int y = 0x50; y != 0; y--) {
        memcpy(dst, src, w);
        w += 2;
        dst += 0x27f;
        src += 0x20b;
    }
    for (int y = 0x11e; y != 0; y--) {
        memcpy(dst, src, w);
        dst += 0x280;
        src += 0x20c;
    }
    for (int y = 0x51; y != 0; y--) {
        memcpy(dst, src, w);
        w -= 2;
        dst += 0x281;
        src += 0x20d;
    }
    PanelOverlay();
}
