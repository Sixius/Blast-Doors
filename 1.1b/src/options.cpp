// options.cpp - the options dialog (original module 0x404300-0x4050df): Esc, or Options on the
// entry screen. A borderless modal dialog that paints a picture (OPTPRS / OPTPRS2) and handles the
// mouse itself: three volume sliders (effects, voices, music) with off and full buttons at either
// end, Done, in a game "Quit to start", and a drag anywhere else to move the dialog.

#include "surface.h"
#include "sound.h"
#include "music.h"
#include "text.h"
#include "entry.h"
#include "store.h"
#include "title.h"
#include "battle.h"
#include "results.h"
#include "options.h"

// A hot area of the dialog, in dialog pixels.
struct OptArea {
    int id;                         // OA_*; 0: none
    int x, y, w, h;
};

enum {
    OA_CLOSE = 1,                   // the X in the corner
    OA_SOUND_OFF, OA_SOUND, OA_SOUND_FULL,
    OA_VOICE_OFF, OA_VOICE, OA_VOICE_FULL,
    OA_MUSIC_OFF, OA_MUSIC, OA_MUSIC_FULL,
    OA_QUIT,                        // back to the entry screen (in a game)
    OA_DONE,
    OA_DRAG                         // anywhere else: moves the dialog
};

static OptArea s_Areas[14] = {      // 0x42d308  [13] is the whole dialog, sized at WM_INITDIALOG
    { 0, 0, 0, 0, 0 },
    { OA_CLOSE,      296,   8,  16, 16 },
    { OA_SOUND_OFF,   90,  45,  36, 20 },
    { OA_SOUND,      125,  45, 140, 20 },
    { OA_SOUND_FULL, 265,  45,  36, 20 },
    { OA_VOICE_OFF,   90,  68,  36, 20 },
    { OA_VOICE,      125,  68, 140, 20 },
    { OA_VOICE_FULL, 265,  68,  36, 20 },
    { OA_MUSIC_OFF,   90,  91,  36, 20 },
    { OA_MUSIC,      125,  91, 140, 20 },
    { OA_MUSIC_FULL, 265,  91,  36, 20 },
    { OA_QUIT,       150, 129, 160, 32 },   // id set at WM_INITDIALOG
    { OA_DONE,       150, 163, 160, 32 },   // id set at WM_INITDIALOG
    { OA_DRAG,         0,   0,   0,  0 },
};

static int         s_bInGame;       // 0x43a1c8  opened from a game, not from the entry screen
static View*       s_pOptUp;        // 0x43a1cc  the dialog picture
static View*       s_pOptDown;      // 0x43a1d0  the same with everything pressed / full
static POINT       s_ptMouse;       // 0x43a1d8  mouse position at the last WM_MOUSEMOVE
static OptArea     s_Hit;           // the area pressed: its x, y, w, h are at 0x43a1e0 in the
                                    // original and its id at 0x43a1f0
static View*       s_pOptBack;      // 0x43a1f4  what is painted: the picture plus pressed parts
static POINT       s_ptGrab;        // 0x43a1f8  where a drag of the dialog started
static BITMAPINFO* s_pBmi;          // 0x43a200  DIB header for painting s_pOptBack

// 0x404300
// Opens the options dialog. In the entry screen it is always the short form (no Quit).
INT_PTR ShowOptions(int inGame)
{
    if (g_nScreenMode == 2)         // not during the title
        return 0;
    if (g_nScreenMode == 1)
        inGame = 0;
    s_bInGame = inGame;
    return DialogBoxParamA(g_hInstance, "ENTRYDLOG", g_hWnd, OptionsDlgProc, 0);
}

// 0x404340
INT_PTR CALLBACK OptionsDlgProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg) {
    case WM_DESTROY:
        delete s_pOptBack;
        s_pOptBack = NULL;
        delete s_pOptDown;
        s_pOptDown = NULL;
        delete s_pOptUp;
        s_pOptUp = NULL;
        GlobalFree(s_pBmi);
        s_pBmi = NULL;
        return 1;

    case WM_PAINT: {
        PAINTSTRUCT ps;
        PaintOptions(BeginPaint(hDlg, &ps));
        EndPaint(hDlg, &ps);
        return 1;
    }

    case WM_CLOSE:
    case WM_KEYDOWN:
        EndDialog(hDlg, 7);
        return 1;

    case WM_SETCURSOR:
        SetCursor(g_hCurArrow);
        return 1;

    case WM_INITDIALOG: {
        s_Hit.id = 0;
        s_ptMouse.x = -1;
        s_ptMouse.y = -1;
        if (!g_bSound) {
            g_nVoiceVolume = 0;
            g_nSoundVolume = 0;
        }
        if (s_bInGame) {
            g_pPalette->LoadView(&s_pOptUp, "OPTDPRS", NULL);
            g_pPalette->LoadView(&s_pOptDown, "OPTPRS", NULL);
            s_Areas[11].id = OA_QUIT;
            s_Areas[12].id = OA_DONE;
        } else {
            g_pPalette->LoadView(&s_pOptUp, "OPTDPRS2", NULL);
            g_pPalette->LoadView(&s_pOptDown, "OPTPRS2", NULL);
            s_Areas[11].id = OA_DONE;           // the short form has Done where Quit would be
            s_Areas[12].id = 0;
        }
        // The original passes the surface's bit depth as a third, unused argument.
        s_pOptBack = new View(s_pOptUp->width, s_pOptUp->height);
        s_Areas[13].w = s_pOptUp->width;
        s_Areas[13].h = s_pOptUp->height;
        s_pBmi = (BITMAPINFO*)GlobalAlloc(GPTR, 0x428);
        memcpy(s_pBmi, g_lpScreenBmi, 0x428);
        s_pBmi->bmiHeader.biWidth = s_pOptUp->width;
        s_pBmi->bmiHeader.biHeight = -s_pOptUp->height;
        POINT pt = { 0, 0 };
        ClientToScreen(g_hWnd, &pt);
        int w = s_pOptUp->width + 2;
        int h = s_pOptUp->height + 2;
        SetWindowPos(hDlg, NULL, (640 - w) / 2 + pt.x, (480 - h) / 2 + pt.y, w, h, SWP_SHOWWINDOW);
        DrawOptions();
        return 1;
    }

    case WM_COMMAND:
        if ((wParam & 0xffff) > 0 && (wParam & 0xffff) <= 2) {
            EndDialog(hDlg, 7);
            return 1;
        }
        return 0;

    case WM_MOUSEMOVE: {
        int x = lParam & 0xffff;
        int y = (DWORD)lParam >> 16;
        if (s_Hit.id != 0)
            OptionsDrag(hDlg, x, y);
        s_ptMouse.x = x;
        s_ptMouse.y = y;
        return 1;
    }

    case WM_LBUTTONDOWN:
        s_Hit.id = 0;
        SetCapture(hDlg);
        OptionsPress(hDlg, lParam & 0xffff, (DWORD)lParam >> 16);
        return 1;

    case WM_LBUTTONUP:
        ReleaseCapture();
        OptionsRelease(hDlg, lParam & 0xffff, (DWORD)lParam >> 16);
        s_Hit.id = 0;
        return 1;
    }
    return 0;
}

// 0x4048f0
// Rebuilds the painted picture: the plain dialog, then each slider filled to its volume.
// Sliders for sound that is not there are left empty.
void DrawOptions(void)
{
    s_pOptUp->DrawTo(s_pOptBack, 0, 0);
    if (g_bSound) {
        DrawSlider(&s_Areas[OA_SOUND], g_nSoundVolume);
        DrawSlider(&s_Areas[OA_VOICE], g_nVoiceVolume);
    }
    if (Music_NoError())
        DrawSlider(&s_Areas[OA_MUSIC], g_nMusicVolume);
}

// 0x404960
// A slider is 20 notches of 7 pixels; volume in steps of 5.
void DrawSlider(const OptArea* a, int volume)
{
    int v = volume / 5 * 5;
    if (v < 0)
        v = 0;
    else if (v > 100)
        v = 100;
    if (v != 0)
        s_pOptDown->DrawPartTo(a->x, a->y, v * 20 / 100 * 7, 20, s_pOptBack, a->x, a->y);
}

// The area under a point. The last area covers the whole dialog, so only a point outside the
// dialog misses them all.
static const OptArea* AreaAt(POINT pt)
{
    for (int i = 1; i < 14; i++)
        if (InArea(&pt, &s_Areas[i].x) && s_Areas[i].id != 0)
            return &s_Areas[i];
    // QUIRK: with no area hit the original reads the "ENTRYDLOG" string after the table as
    // an area; its id matches no case, so nothing happens.
    return NULL;
}

// 0x4049e0
// Mouse down: a button is drawn pressed, a slider jumps to the mouse, the background starts a
// drag of the dialog.
void OptionsPress(HWND hDlg, int x, int y)
{
    POINT pt = { x, y };
    const OptArea* a = AreaAt(pt);
    if (a == NULL)
        return;
    switch (a->id) {
    case OA_CLOSE:
    case OA_SOUND_OFF: case OA_SOUND_FULL:
    case OA_VOICE_OFF: case OA_VOICE_FULL:
    case OA_MUSIC_OFF: case OA_MUSIC_FULL:
    case OA_QUIT:
    case OA_DONE:
        s_Hit = *a;
        s_pOptDown->DrawPartTo(a->x, a->y, a->w, a->h, s_pOptBack, a->x, a->y);
        InvalidateRect(hDlg, NULL, FALSE);
        return;
    case OA_SOUND:
    case OA_VOICE:
    case OA_MUSIC:
        s_Hit = *a;
        SetVolume(hDlg, a->id, SliderValue(x - a->x));
        return;
    case OA_DRAG:
        s_ptGrab.x = x;
        s_ptGrab.y = y;
        s_Hit = *a;
        return;
    }
}

// 0x404b40
// Is the point in the rectangle given as x, y, w, h?
int InArea(const POINT* pt, const int* rc)
{
    if (rc[0] <= pt->x && rc[1] <= pt->y && pt->x < rc[2] + rc[0] && pt->y < rc[3] + rc[1])
        return 1;
    return 0;
}

// 0x404b80
// Volume for a slider position, rounded up to the next notch: 5 per notch.
int SliderValue(int dx)
{
    return (dx + 7) / 7 * 100 / 20;
}

// 0x404bc0
// Sets the volume of a slider (OA_SOUND, OA_VOICE or OA_MUSIC). Music turned down to 0 stops,
// turned up again resumes or starts a random song.
void SetVolume(HWND hDlg, int slider, int volume)
{
    int* var;
    if (slider == OA_SOUND)
        var = &g_nSoundVolume;
    else if (slider == OA_VOICE)
        var = &g_nVoiceVolume;
    else
        var = &g_nMusicVolume;
    if (volume < 0)
        volume = 0;
    else if (volume > 100)
        volume = 100;
    if (*var != volume) {
        *var = volume;
        DrawOptions();
        InvalidateRect(hDlg, NULL, FALSE);
    }
    if (slider != OA_MUSIC)
        return;
    if (g_nMusicVolume == 0 && g_bMusicPlaying) {
        Music_Stop();
    } else if (g_nMusicVolume > 0) {
        if (g_bMusicPaused) {
            Music_Resume();
        } else if (g_nMusicVolume > 0 && !g_bMusicPlaying) {
            Music_PlayRandom();
        }
    }
    Music_SetVolume(g_nMusicVolume);
}

// 0x404c80
// Mouse up: acts if it is over the area it went down on, then draws a pressed button up again.
void OptionsRelease(HWND hDlg, int x, int y)
{
    POINT pt = { x, y };
    const OptArea* a = AreaAt(pt);
    int id = a ? a->id : -1;
    if (s_Hit.id == id) {
        int volume;
        switch (id) {
        case OA_CLOSE:
        case OA_DONE:
            EndDialog(hDlg, 7);
            break;
        case OA_SOUND_OFF:
        case OA_VOICE_OFF:
        case OA_MUSIC_OFF:
            SetVolume(hDlg, id + 1, 0);
            break;
        case OA_SOUND:
            volume = g_nSoundVolume;
            goto sample;
        case OA_SOUND_FULL:
            SetVolume(hDlg, OA_SOUND, 100);
            volume = g_nSoundVolume;
            goto sample;
        case OA_VOICE_FULL:
            SetVolume(hDlg, OA_VOICE, 100);
            // fall through
        case OA_VOICE:
            volume = g_nVoiceVolume;
        sample:
            // A blast at the new volume (strike2..strike8), for voices too.
            g_sndStrike[1 + bd_rand() % 7].Play(volume, 0);
            break;
        case OA_MUSIC_FULL:
            SetVolume(hDlg, OA_MUSIC, 100);
            break;
        case OA_QUIT:
            switch (g_nScreenMode) {
            case 1: LeaveEntryScreen(); break;
            case 2: FreeTitleView();    break;
            case 3: FreeStore();        break;
            case 4: FreeBattleViews();  break;
            case 5: FreeResults();      break;
            }
            EndDialog(hDlg, 7);
            EnterEntryScreen();
            break;
        }
    }
    switch (s_Hit.id) {
    case 0:
    case OA_SOUND:
    case OA_VOICE:
    case OA_MUSIC:
    case OA_DRAG:
        break;
    default:
        s_pOptUp->DrawPartTo(s_Hit.x, s_Hit.y, s_Hit.w, s_Hit.h, s_pOptBack, s_Hit.x, s_Hit.y);
        InvalidateRect(hDlg, NULL, FALSE);
    }
}

// 0x404e70
// Mouse moves with the button down: a slider follows the mouse while it is over the slider,
// a button pops up when the mouse leaves it and down when it comes back, a drag moves the
// dialog.
void OptionsDrag(HWND hDlg, int x, int y)
{
    POINT pt = { x, y };
    switch (s_Hit.id) {
    case 0:
        return;
    case OA_SOUND:
    case OA_VOICE:
    case OA_MUSIC:
        if (InArea(&pt, &s_Hit.x))
            SetVolume(hDlg, s_Hit.id, SliderValue(x - s_Hit.x));
        return;
    case OA_DRAG: {
        RECT rc;
        GetWindowRect(hDlg, &rc);
        MoveWindow(hDlg, rc.left - s_ptGrab.x + x, rc.top - s_ptGrab.y + y,
                   rc.right - rc.left, rc.bottom - rc.top, TRUE);
        return;
    }
    default: {
        int inNow = InArea(&pt, &s_Hit.x);
        int inBefore = InArea(&s_ptMouse, &s_Hit.x);
        View* v;
        if (inNow && !inBefore)
            v = s_pOptDown;
        else if (!inNow && inBefore)
            v = s_pOptUp;
        else
            return;
        v->DrawPartTo(s_Hit.x, s_Hit.y, s_Hit.w, s_Hit.h, s_pOptBack, s_Hit.x, s_Hit.y);
        InvalidateRect(hDlg, NULL, FALSE);
        return;
    }
    }
}

// 0x405020
void PaintOptions(HDC hdc)
{
    if (!s_pOptBack->surface->locked)
        s_pOptBack->surface->Lock();
    SelectPalette(hdc, g_pPalette->hPal, FALSE);
    RealizePalette(hdc);
    int w = s_pOptBack->width;
    int h = s_pOptBack->height;
    StretchDIBits(hdc, 0, 0, w, h, 0, 0, w, h, s_pOptBack->Bits(), s_pBmi, DIB_RGB_COLORS,
                  SRCCOPY);
    if (s_pOptBack->surface->locked)
        s_pOptBack->surface->Unlock();
}
