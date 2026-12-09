// title.cpp - the title sequence (original 0x41b380-0x41bc1f).
//
// 1. ShowTitle shows "logo" and starts tiger3.mid. After 5 s, or a key or click:
// 2. StartTitleDoors draws the "bunker" frame over "waste" and measures the opening in the
//    bunker on each row. Then every 30 ms DrawTitleFrame slides the two halves of "title" in
//    from the sides of the opening, 8 pixels a frame, with a looping rumble (tech10).
// 3. At frame 40 the doors are shut: the credits are drawn and tech11 plays. After 30 s, or a
//    key or click, the game moves on to the entry screen.
//
// The palette fades only run full-screen.

#include <string.h>
#include "surface.h"
#include "sound.h"
#include "music.h"
#include "pen.h"

short g_nDoorRight[480];            // 0x488a70
int   g_nTitleFrame;                // 0x488e30
short g_nDoorLeft[480];             // 0x488e38
int   g_nTitleState;                // 0x4891f8
View* g_pTitleView;                 // 0x4891fc
int   g_bMciBusy;                   // 0x48925c

static const char* s_credits[8] = {                                    // 0x431ee8
    "Artwork:", "Ted Galaday", "Ami Witt",
    "Coding & Design:", "Elden Bishop", "Fred Haslam",
    "Music:", "Mike Clemmons"
};
static const char* s_plug[5] = {                                       // 0x431f08
    "Support Shareware!", "Register Now and get", "Network Blast Doors!",
    "Find out how at:", "www.FFIends.com"
};
static const BYTE s_creditColors[8] = { 0x8e, 0x8e, 0x8e, 0xb1, 0xb1, 0xb1, 0x4e, 0x4e }; // 0x431f20
static const BYTE s_plugColors[5] = { 0xff, 0xff, 0xff, 0xff, 0xff };                 // 0x431f28

#define TITLE_TIMER 1

// 0x41b380
int ShowTitle(void)
{
    g_nScreenMode = 2;
    g_pPalette->LoadInto(g_pScreen, "logo", NULL);
    ShowWindow(g_hWnd, SW_SHOWNORMAL);
    Music_Play("tiger3.mid");
    FadeOut(1);
    PresentScreen();
    FadeIn(100);
    SetTimer(g_hWnd, TITLE_TIMER, 5000, NULL);
    g_nTitleState = 0;
    return 1;
}

// 0x41b400
void StartTitleDoors(void)
{
    FadeOut(100);
    g_nTitleState = 1;
    g_nTitleFrame = 0;
    g_pPalette->LoadInto(g_pScreen, "waste", NULL);
    g_pPalette->LoadView(&g_pTitleView, "bunker", NULL);

    View* bv = g_pTitleView;
    Surface* bs = bv->surface;
    if (!bs->locked)
        bs->Lock();
    View* sv = g_pScreen;
    Surface* ss = sv->surface;
    BYTE* src = (BYTE*)bs->lockDesc.lpSurface + bs->lockDesc.lPitch * bv->rc.top + bv->rc.left;
    if (!ss->locked)
        ss->Lock();
    // The opening's colour is the one at the centre of the bunker picture. This and the row
    // step below assume a pitch of 640, as the original does.
    BYTE key = src[240 * 640 + 320];
    BYTE* dst = (BYTE*)ss->lockDesc.lpSurface + ss->lockDesc.lPitch * sv->rc.top + sv->rc.left;

    for (int row = 0; row < SCREEN_HEIGHT; row++) {
        short x = 0;
        do {
            if (src[x] == key)
                break;
            x++;
        } while (x < 320);
        g_nDoorLeft[row] = x;
        memcpy(dst, src, x);

        x = 320;
        do {
            if (src[x] != key)
                break;
            x++;
        } while (x < 640);
        src += 640;
        dst += 640;
        short n = (short)(640 - x);
        g_nDoorRight[row] = n;
        memcpy(dst - n, src - n, n);
    }

    FreeTitleView();
    g_pPalette->LoadView(&g_pTitleView, "title", NULL);
    SetTimer(g_hWnd, TITLE_TIMER, 1500, NULL);
    InvalidateRect(g_hWnd, NULL, FALSE);
    DrawTitleFrame();
    FadeIn(100);
}

// 0x41b5c0
void FreeTitleView(void)
{
    View* v = g_pTitleView;
    if (g_pTitleView != NULL)
        delete v;
    g_pTitleView = NULL;
    KillTimer(g_hWnd, TITLE_TIMER);
}

// 0x41b600
LRESULT TitleWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg) {
    case WM_SETCURSOR:
        SetCursor(g_hCurArrow);
        return 0;

    case WM_PAINT:
        if (g_nTitleState != 0)
            DrawTitleFrame();
        ValidateRect(hWnd, NULL);
        return 0;

    case WM_TIMER:
        if (g_nTitleState == 0) {
            StartTitleDoors();
            return 0;
        }
        if (g_nTitleState == 2) {
            FreeTitleView();
            EnterEntryScreen();
            return 0;
        }
        g_nTitleFrame++;
        DrawTitleFrame();
        if (g_nTitleFrame == 40) {
            SetTimer(g_hWnd, TITLE_TIMER, 30000, NULL);
            g_sndUI[11].Play(g_nSoundVolume, 0);
            g_sndUI[10].StopAll();
            g_nTitleState = 2;
        } else
            SetTimer(g_hWnd, TITLE_TIMER, 30, NULL);
        if (g_nTitleFrame == 1) {
            // The first frame starts the rumble and skips frames 2-8.
            g_sndUI[10].Play(g_nSoundVolume, 1);
            g_nTitleFrame = 8;
            return 0;
        }
        return 0;

    case WM_CHAR:
    case WM_LBUTTONDOWN:
    case WM_RBUTTONDOWN:
        if (g_nTitleState == 0) {
            StartTitleDoors();
            return 0;
        }
        if (g_nTitleState == 2) {
            FreeTitleView();
            EnterEntryScreen();
            return 0;
        }
        g_nTitleFrame = 40;
        DrawTitleFrame();
        SetTimer(g_hWnd, TITLE_TIMER, 30000, NULL);
        g_sndUI[11].Play(g_nSoundVolume, 0);
        g_sndUI[10].StopAll();
        g_nTitleState = 2;
        return 0;

    case MM_MCINOTIFY:
        g_bMciBusy = 0;
        return 0;
    }
    return DefWindowProcA(hWnd, msg, wParam, lParam);
}

// 0x41b7e0
// Copy the doors into the bunker's opening: on each row the left half of "title" (ending at
// x 320) slides in from the left of the opening, and the right half (from x 320) from its
// right. The title is drawn 20-24 rows lower, and shakes by a row while it moves.
void DrawTitleFrame(void)
{
    short reach = (short)(g_nTitleFrame * 8);
    int jitter;
    if (g_nTitleFrame < 40)
        jitter = bd_rand() & 1;
    else
        jitter = 0;
    short yoff = (short)((g_nTitleFrame & 3) + jitter - 24);

    View* sv = g_pScreen;
    Surface* ss = sv->surface;
    if (!ss->locked)
        ss->Lock();
    BYTE* dst = (BYTE*)ss->lockDesc.lpSurface + ss->lockDesc.lPitch * sv->rc.top + sv->rc.left;
    View* tv = g_pTitleView;
    Surface* ts = tv->surface;
    if (!ts->locked)
        ts->Lock();
    BYTE* src = (BYTE*)ts->lockDesc.lpSurface + ts->lockDesc.lPitch * tv->rc.top + tv->rc.left
              + g_pTitleView->surface->lockDesc.lPitch * yoff;

    for (int row = 0; row < SCREEN_HEIGHT; row++) {
        short left = g_nDoorLeft[row];
        if (reach > left) {
            int n = (short)(reach - left);
            memcpy(dst + left, src - n + 320, n);
        }
        // Both pointers move to the next row before the right-hand copy, which so takes the
        // title's next row and writes the end of this screen row.
        dst += g_pScreen->surface->lockDesc.lPitch;
        src += g_pTitleView->surface->lockDesc.lPitch;
        short right = g_nDoorRight[row];
        if (reach > right) {
            int n = (short)(reach - right);
            memcpy(dst - reach, src + 320, n);
        }
    }

    if (g_nTitleFrame == 40) {
        sv = g_pScreen;
        ss = sv->surface;
        if (!ss->locked)
            ss->Lock();
        Pen pen((BYTE*)ss->lockDesc.lpSurface + ss->lockDesc.lPitch * sv->rc.top + sv->rc.left,
                SCREEN_WIDTH, SCREEN_HEIGHT);
        pen.font = 0;
        pen.bShadow = 1;
        pen.shadow = 0;
        int k = 42;
        for (int i = 0; i < 8; i++) {
            const char* s = s_credits[i];
            pen.color = s_creditColors[i];
            short w = pen.StringWidth(s);
            pen.MoveTo((220 - w) / 2, (i / 3 + k) * 5);
            pen.DrawString(s);
            k += 3;
        }
        int x = 100;
        int y = 390;
        for (int i = 0; i < 5; i++) {
            pen.color = s_plugColors[i];
            pen.MoveTo(x, y);
            pen.DrawString(s_plug[i]);
            y += 15;
            x += 5;
        }
    }
    PresentScreen();
}

// 0x41bac0
// Fade palette entries 1-254 from (steps-1)/steps of their colour down to black.
void FadeOut(int steps)
{
    PALETTEENTRY pe[256];
    if (!g_bFullScreen)
        return;
    int n = steps;
    if (steps < 1) {
        steps = 1;
        n = steps;
    }
    while (--steps >= 0) {
        for (int i = 0; i < 256; i++) {
            pe[i].peRed   = (BYTE)(g_pPalette->entries[i].peRed * steps / n);
            pe[i].peGreen = (BYTE)(g_pPalette->entries[i].peGreen * steps / n);
            pe[i].peBlue  = (BYTE)(g_pPalette->entries[i].peBlue * steps / n);
            pe[i].peFlags = 0;
        }
        g_pPalette->lpDDPal->SetEntries(0, 1, 254, &pe[1]);
    }
}

// 0x41bb70
// Fade palette entries 1-254 from black up to their colour, in steps + 1 settings.
void FadeIn(int steps)
{
    PALETTEENTRY pe[256];
    if (!g_bFullScreen)
        return;
    if (steps < 1)
        steps = 1;
    for (int k = 0; k <= steps; k++) {
        for (int i = 0; i < 256; i++) {
            pe[i].peRed   = (BYTE)(g_pPalette->entries[i].peRed * k / steps);
            pe[i].peGreen = (BYTE)(g_pPalette->entries[i].peGreen * k / steps);
            pe[i].peBlue  = (BYTE)(g_pPalette->entries[i].peBlue * k / steps);
            pe[i].peFlags = 0;
        }
        g_pPalette->lpDDPal->SetEntries(0, 1, 254, &pe[1]);
    }
}
