// fan.cpp - Blast Doors 2.1 fan patch: display scaling, window handling and options.
//
// New code (see fan.h). The game still draws a 640x480, 8-bit frame into its DirectDraw back
// buffer exactly as 2.04 did. In a window, 2.04 copied that frame 1:1 to the window's corner
// with StretchDIBits; the fan patch copies it to a scaled rectangle instead and maps mouse
// positions back, so every screen keeps working in 640x480 coordinates.

#include "blast.h"
#include "fan.h"
#include "sound.h"
#include "battle.h"
#include "net.h"
#include "render.h"
#include "widget.h"
#include <stdio.h>
#include <math.h>
#include <windowsx.h>

FanOptions g_Fan = {
    FAN_SCALE_INTEGER,  // scale
    false,              // smooth
    false,              // fullscreen
    false,              // sidebarRight
    false,              // pauseInactive
    true,               // musicNext
    false,              // originalRules
    true,               // rememberOrder
    1,                  // aiSpeed
    true,               // storeSounds
    true,               // artFilter
    true,               // smoothBattle
    CW_USEDEFAULT, CW_USEDEFAULT, 0, 0,
};

static const char s_szSection[] = "FanPatch";
static RECT s_rcRestore;            // the window rectangle to go back to from full screen
static bool s_bHaveRestore;

// ---------------------------------------------------------------------------
// Options

// The game uses the ANSI ("A") Windows calls throughout. A folder whose name the ANSI code
// page can't spell (Chinese letters on a western Windows, say) comes back from them with "?"
// in it, and nothing opens. Relative paths are fine (the current folder is kept in Unicode),
// so only the full paths built from the exe's own path need care.
static bool ToAnsi(const WCHAR* w, char* out, int size)
{
    BOOL lossy = FALSE;
    int n = WideCharToMultiByte(CP_ACP, WC_NO_BEST_FIT_CHARS, w, -1, out, size, NULL, &lossy);
    return n > 0 && !lossy;
}

static bool ExeFolderW(WCHAR* out)          // MAX_PATH, with the final backslash
{
    DWORD n = GetModuleFileNameW(NULL, out, MAX_PATH);
    if (n == 0 || n >= MAX_PATH)
        return false;
    WCHAR* slash = wcsrchr(out, L'\\');
    if (slash != NULL)
        slash[1] = 0;
    else
        out[0] = 0;
    return true;
}

// A file beside Blast.exe. FAN: 2.04 found Blast.ini by cutting the command line at ".exe"
// (losing the first character of an unquoted command line, and missing "BLAST.EXE"); the fan
// patch asks Windows where the exe is. A folder the ANSI code page can't spell is given by
// its short (8.3) name, or failing that as ".\\", the current folder, which the start-up made
// the exe's own (FanInitProcess).
void FanExeFile(const char* name, char* out, int size)
{
    WCHAR wexe[MAX_PATH];
    char exe[MAX_PATH];
    if (!ExeFolderW(wexe)) {
        lstrcpynA(out, name, size);
        return;
    }
    if (!ToAnsi(wexe, exe, sizeof exe)) {
        WCHAR wshort[MAX_PATH];
        DWORD m = GetShortPathNameW(wexe, wshort, MAX_PATH);
        if (m == 0 || m >= MAX_PATH || !ToAnsi(wshort, exe, sizeof exe))
            lstrcpyA(exe, ".\\");
    }
    if (lstrlenA(exe) + lstrlenA(name) >= size) {
        lstrcpynA(out, name, size);
        return;
    }
    lstrcpyA(out, exe);
    lstrcatA(out, name);
}

static void IniFullPath(char* out, int size)
{
    FanExeFile("Blast.ini", out, size);
}

static int IniInt(const char* path, const char* key, int def)
{
    return (int)GetPrivateProfileIntA(s_szSection, key, def, path);
}

static void IniString(const char* path, const char* key, const char* def, char* out, int size)
{
    GetPrivateProfileStringA(s_szSection, key, def, out, size, path);
}

// Free-form [FanPatch] values (the remembered order). They are kept in memory and written
// with the other options by FanSaveSettings, because SaveSettings rewrites Blast.ini from
// scratch when the game ends.
static const char* const s_pszKeep[] = { "OrderWeapons", "OrderSupplies", "OrderDevices" };
enum { NUM_KEEP = sizeof s_pszKeep / sizeof s_pszKeep[0] };
static char s_szKeep[NUM_KEEP][512];

static int KeepIndex(const char* key)
{
    for (int i = 0; i < NUM_KEEP; i++)
        if (!lstrcmpiA(key, s_pszKeep[i]))
            return i;
    return -1;
}

void FanIniGet(const char* key, char* out, int size)
{
    int k = KeepIndex(key);
    lstrcpynA(out, k >= 0 ? s_szKeep[k] : "", size);
}

void FanIniPut(const char* key, const char* value)
{
    int k = KeepIndex(key);
    if (k >= 0)
        lstrcpynA(s_szKeep[k], value, sizeof s_szKeep[k]);
}

void FanLoadSettings(void)
{
    char path[MAX_PATH], s[32];
    IniFullPath(path, sizeof path);
    IniString(path, "Scale", "integer", s, sizeof s);
    g_Fan.scale = !lstrcmpiA(s, "fit") ? FAN_SCALE_FIT
                : !lstrcmpiA(s, "stretch") ? FAN_SCALE_STRETCH : FAN_SCALE_INTEGER;
    IniString(path, "Filter", "sharp", s, sizeof s);
    g_Fan.smooth = !lstrcmpiA(s, "smooth");
    IniString(path, "Sidebar", "left", s, sizeof s);
    g_Fan.sidebarRight = !lstrcmpiA(s, "right");
    g_Fan.fullscreen = IniInt(path, "Fullscreen", 0) != 0;
    g_Fan.pauseInactive = IniInt(path, "PauseWhenInactive", 0) != 0;
    g_Fan.musicNext = IniInt(path, "MusicContinues", 1) != 0;
    g_Fan.originalRules = IniInt(path, "OriginalRules", 0) != 0;
    g_Fan.rememberOrder = IniInt(path, "RememberOrder", 1) != 0;
    g_Fan.aiSpeed = max(1, min(10, IniInt(path, "AiSpeed", 1)));
    g_Fan.storeSounds = IniInt(path, "StoreSounds", 1) != 0;
    g_Fan.smoothBattle = IniInt(path, "SmoothBattle", 1) != 0;
    g_Fan.artFilter = IniInt(path, "ArtFilter", 1) != 0;
    g_Fan.winX = IniInt(path, "WindowX", CW_USEDEFAULT);
    g_Fan.winY = IniInt(path, "WindowY", CW_USEDEFAULT);
    g_Fan.winW = IniInt(path, "WindowWidth", 0);
    g_Fan.winH = IniInt(path, "WindowHeight", 0);
    for (int i = 0; i < NUM_KEEP; i++)
        IniString(path, s_pszKeep[i], "", s_szKeep[i], sizeof s_szKeep[i]);
}

static void IniPutInt(const char* path, const char* key, int v)
{
    char s[16];
    wsprintfA(s, "%d", v);
    WritePrivateProfileStringA(s_szSection, key, s, path);
}

// Copies the window's normal (not full-screen, not minimised) client rectangle into g_Fan.
static void RememberWindow(void)
{
    if (g_hWnd == NULL || g_bFullScreen || !IsWindow(g_hWnd))
        return;
    RECT rc;
    if (g_Fan.fullscreen && s_bHaveRestore) {
        rc = s_rcRestore;
    } else {
        WINDOWPLACEMENT wp = { sizeof wp };
        if (!GetWindowPlacement(g_hWnd, &wp))
            return;
        rc = wp.rcNormalPosition;   // QUIRK of Windows: work-area coordinates (the same on
                                    // a monitor without a top or left taskbar)
    }
    RECT adj = { 0, 0, 0, 0 };
    AdjustWindowRectEx(&adj, WS_OVERLAPPEDWINDOW, FALSE, 0);
    g_Fan.winX = rc.left - adj.left;
    g_Fan.winY = rc.top - adj.top;
    g_Fan.winW = (rc.right - rc.left) - (adj.right - adj.left);
    g_Fan.winH = (rc.bottom - rc.top) - (adj.bottom - adj.top);
}

void FanSaveSettings(void)
{
    if (g_bSharedCopy)
        return;
    RememberWindow();
    char path[MAX_PATH];
    IniFullPath(path, sizeof path);
    for (int i = 0; i < NUM_KEEP; i++)
        WritePrivateProfileStringA(s_szSection, s_pszKeep[i], s_szKeep[i], path);
    static const char* const scales[] = { "integer", "fit", "stretch" };
    WritePrivateProfileStringA(s_szSection, "Scale", scales[g_Fan.scale], path);
    WritePrivateProfileStringA(s_szSection, "Filter", g_Fan.smooth ? "smooth" : "sharp", path);
    WritePrivateProfileStringA(s_szSection, "Sidebar", g_Fan.sidebarRight ? "right" : "left", path);
    IniPutInt(path, "Fullscreen", g_Fan.fullscreen);
    IniPutInt(path, "PauseWhenInactive", g_Fan.pauseInactive);
    IniPutInt(path, "MusicContinues", g_Fan.musicNext);
    IniPutInt(path, "RememberOrder", g_Fan.rememberOrder);
    IniPutInt(path, "AiSpeed", g_Fan.aiSpeed);
    IniPutInt(path, "StoreSounds", g_Fan.storeSounds);
    IniPutInt(path, "SmoothBattle", g_Fan.smoothBattle);
    IniPutInt(path, "ArtFilter", g_Fan.artFilter);
    IniPutInt(path, "OriginalRules", g_Fan.originalRules);
    IniPutInt(path, "WindowX", g_Fan.winX);
    IniPutInt(path, "WindowY", g_Fan.winY);
    IniPutInt(path, "WindowWidth", g_Fan.winW);
    IniPutInt(path, "WindowHeight", g_Fan.winH);
}

// ---------------------------------------------------------------------------
// Process and window

void FanInitProcess(void)
{
    // Per-monitor DPI awareness, so Windows does not blur the window by stretching it; the
    // fan patch does its own (sharp) scaling. Looked up at run time: Windows 10 1703+.
    typedef BOOL (WINAPI* SetCtxFn)(HANDLE);
    HMODULE user = GetModuleHandleA("user32.dll");
    SetCtxFn setCtx = (SetCtxFn)GetProcAddress(user, "SetProcessDpiAwarenessContext");
    if (setCtx == NULL || !setCtx((HANDLE)-4)) {    // DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2
        typedef BOOL (WINAPI* SetAwareFn)(void);
        SetAwareFn setAware = (SetAwareFn)GetProcAddress(user, "SetProcessDPIAware");
        if (setAware != NULL)
            setAware();
    }
    // A 1 ms tick for timeGetTime and Sleep; Windows drops the request when the process ends.
    // (The store, entry and results frames come from FanFramePump, not from the timer.)
    timeBeginPeriod(1);
    // The game opens its data as Art\..., Waves\... from the current folder. Started from a
    // shortcut without a "Start in" folder, or from another folder's command line, 2.04 found
    // nothing; the fan patch then uses the exe's own folder.
    // (In Unicode, so that any folder name works.)
    if (GetFileAttributesA("Art") == INVALID_FILE_ATTRIBUTES) {
        WCHAR dir[MAX_PATH + 4];
        if (ExeFolderW(dir) && GetFileAttributesW(lstrcatW(dir, L"Art")) != INVALID_FILE_ATTRIBUTES) {
            dir[lstrlenW(dir) - 3] = 0;
            SetCurrentDirectoryW(dir);
        }
    }
    // No game files at all (such as build\Blast.exe run where it was built): 2.04 said only
    // "Unable to Load Bomb Images". Say what is missing instead.
    if (GetFileAttributesA("Art\\bigbomb.bmp") == INVALID_FILE_ATTRIBUTES) {
        MessageBoxA(NULL,
                    "Blast Doors can't find its game files.\n\n"
                    "Blast.exe must be in the Blast Doors folder, next to the Art, Music, "
                    "Quips, Text and Waves folders and Blast.ini.",
                    "Blast Doors 2.1", MB_OK | MB_ICONERROR);
        ExitProcess(1);
    }
}

static void MonitorRectOf(HWND hWnd, const POINT* pt, RECT* rc, bool work)
{
    HMONITOR mon = hWnd != NULL ? MonitorFromWindow(hWnd, MONITOR_DEFAULTTONEAREST)
                                : MonitorFromPoint(*pt, MONITOR_DEFAULTTOPRIMARY);
    MONITORINFO mi = { sizeof mi };
    GetMonitorInfoA(mon, &mi);
    *rc = work ? mi.rcWork : mi.rcMonitor;
}

void FanCreateWindowRect(DWORD* style, int* x, int* y, int* w, int* h)
{
    POINT pt = { g_Fan.winX == CW_USEDEFAULT ? 0 : g_Fan.winX,
                 g_Fan.winY == CW_USEDEFAULT ? 0 : g_Fan.winY };
    RECT work;
    MonitorRectOf(NULL, &pt, &work, true);
    int cw = g_Fan.winW, ch = g_Fan.winH;
    if (cw < 320 || ch < 240) {
        // largest whole multiple of 640x480 that fits the desktop, with room for the frame
        int s = min((work.right - work.left - 64) / SCREEN_WIDTH,
                    (work.bottom - work.top - 96) / SCREEN_HEIGHT);
        if (s < 1)
            s = 1;
        cw = SCREEN_WIDTH * s;
        ch = SCREEN_HEIGHT * s;
    }
    RECT rc = { 0, 0, cw, ch };
    AdjustWindowRectEx(&rc, WS_OVERLAPPEDWINDOW, FALSE, 0);
    *style = WS_OVERLAPPEDWINDOW;
    *w = rc.right - rc.left;
    *h = rc.bottom - rc.top;
    if (g_Fan.winX == CW_USEDEFAULT || g_Fan.winY == CW_USEDEFAULT) {
        *x = work.left + ((work.right - work.left) - *w) / 2;
        *y = work.top + ((work.bottom - work.top) - *h) / 2;
    } else {
        *x = g_Fan.winX + rc.left;
        *y = g_Fan.winY + rc.top;
    }
    // keep the title bar reachable if the saved position is off every monitor now
    POINT tl = { *x + 40, *y + 10 };
    if (MonitorFromPoint(tl, MONITOR_DEFAULTTONULL) == NULL) {
        *x = work.left + 40;
        *y = work.top + 40;
    }
}

static void SetFullscreen(bool on)
{
    if (g_bFullScreen || g_hWnd == NULL)
        return;
    if (on) {
        GetWindowRect(g_hWnd, &s_rcRestore);
        s_bHaveRestore = true;
        RECT mon;
        MonitorRectOf(g_hWnd, NULL, &mon, false);
        SetWindowLongA(g_hWnd, GWL_STYLE, WS_POPUP | WS_VISIBLE);
        SetWindowPos(g_hWnd, HWND_TOP, mon.left, mon.top, mon.right - mon.left,
                     mon.bottom - mon.top, SWP_FRAMECHANGED | SWP_SHOWWINDOW);
    } else {
        SetWindowLongA(g_hWnd, GWL_STYLE, WS_OVERLAPPEDWINDOW | WS_VISIBLE);
        if (s_bHaveRestore)
            SetWindowPos(g_hWnd, HWND_NOTOPMOST, s_rcRestore.left, s_rcRestore.top,
                         s_rcRestore.right - s_rcRestore.left,
                         s_rcRestore.bottom - s_rcRestore.top, SWP_FRAMECHANGED | SWP_SHOWWINDOW);
        else
            SetWindowPos(g_hWnd, NULL, 0, 0, 0, 0,
                         SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_FRAMECHANGED);
    }
    g_Fan.fullscreen = on;
    InvalidateRect(g_hWnd, NULL, FALSE);
}

void FanToggleFullscreen(void)
{
    SetFullscreen(!g_Fan.fullscreen);
}

int g_nFanDialogs;      // widget.h: Dialogs alive

// ---------------------------------------------------------------------------
// Layout: where the 640x480 picture goes in the client area

static bool Flipped(void);

static RECT GameRect(void)
{
    RECT rc = { 0, 0, SCREEN_WIDTH, SCREEN_HEIGHT };
    if (g_bFullScreen || g_hWnd == NULL)
        return rc;
    RECT cl;
    GetClientRect(g_hWnd, &cl);
    int cw = cl.right, ch = cl.bottom;
    if (cw < 1 || ch < 1)
        return rc;
    int w, h;
    int s = min(cw / SCREEN_WIDTH, ch / SCREEN_HEIGHT);
    if (g_Fan.scale == FAN_SCALE_STRETCH) {
        w = cw;
        h = ch;
    } else if (g_Fan.scale == FAN_SCALE_INTEGER && s >= 1) {
        w = SCREEN_WIDTH * s;
        h = SCREEN_HEIGHT * s;
    } else {                                    // fit, keeping 4:3
        if (cw * SCREEN_HEIGHT <= ch * SCREEN_WIDTH) {
            w = cw;
            h = cw * SCREEN_HEIGHT / SCREEN_WIDTH;
        } else {
            h = ch;
            w = ch * SCREEN_WIDTH / SCREEN_HEIGHT;
        }
    }
    rc.left = (cw - w) / 2;
    rc.top = (ch - h) / 2;
    rc.right = rc.left + w;
    rc.bottom = rc.top + h;
    return rc;
}

bool FanScaling(void)
{
    RECT g = GameRect();
    return g.left != 0 || g.top != 0 || g.right != SCREEN_WIDTH || g.bottom != SCREEN_HEIGHT
        || Flipped();
}

static int ToClientX(const RECT& g, int x) { return g.left + MulDiv(x, g.right - g.left, SCREEN_WIDTH); }
static int ToClientY(const RECT& g, int y) { return g.top + MulDiv(y, g.bottom - g.top, SCREEN_HEIGHT); }

static void ToGame(const RECT& g, int cx, int cy, int* gx, int* gy)
{
    int w = g.right - g.left, h = g.bottom - g.top;
    // floor division, so positions left of or above the picture stay negative
    int dx = cx - g.left, dy = cy - g.top;
    *gx = dx >= 0 ? dx * SCREEN_WIDTH / w : -((-dx * SCREEN_WIDTH + w - 1) / w);
    *gy = dy >= 0 ? dy * SCREEN_HEIGHT / h : -((-dy * SCREEN_HEIGHT + h - 1) / h);
}

// ---------------------------------------------------------------------------
// The flipped battle sidebar. Below the name bar (rows 21 and down) the battle screen is three
// strips: the toolbar x 0-114, the view and its frame x 115-626 and the RAD gutter x 627-639.
// With Sidebar=right they are shown in the opposite order (gutter, view, toolbar). The game
// still draws them where it always did; only presenting and the mouse are mapped. While a
// dialog is up (they sit across the strips) the screen is shown as drawn.

enum { FLIP_TOP = 21, FLIP_BAR = 115, FLIP_GUTTER = 627 };

static bool Flipped(void)
{
    return g_Fan.sidebarRight && g_nScreenMode == SCREEN_BATTLE && g_nFanDialogs == 0
        && !g_bFullScreen;
}

// where game column x (x >= 0, below the name bar) is shown, and the other way round
static int FlipX(int x)
{
    if (x < FLIP_BAR)    return x + (SCREEN_WIDTH - FLIP_BAR);              // toolbar -> right
    if (x < FLIP_GUTTER) return x - FLIP_BAR + (SCREEN_WIDTH - FLIP_GUTTER); // view -> after gutter
    return x - FLIP_GUTTER;                                                  // gutter -> left
}

static int UnflipX(int x)
{
    if (x < SCREEN_WIDTH - FLIP_GUTTER) return x + FLIP_GUTTER;
    if (x < SCREEN_WIDTH - FLIP_BAR)    return x - (SCREEN_WIDTH - FLIP_GUTTER) + FLIP_BAR;
    return x - (SCREEN_WIDTH - FLIP_BAR);
}

static void UnflipPoint(int* x, int y)
{
    if (Flipped() && y >= FLIP_TOP && *x >= 0 && *x < SCREEN_WIDTH)
        *x = UnflipX(*x);
}

void FanMapMouse(UINT msg, LPARAM* lParam)
{
    if (msg < WM_MOUSEFIRST || msg > WM_MBUTTONDBLCLK || g_bFullScreen)
        return;
    RECT g = GameRect();
    int x, y;
    ToGame(g, GET_X_LPARAM(*lParam), GET_Y_LPARAM(*lParam), &x, &y);
    // The screens were written for a full-screen 640x480 display, where the mouse can't leave
    // the picture: keep it inside.
    x = max(0, min(SCREEN_WIDTH - 1, x));
    y = max(0, min(SCREEN_HEIGHT - 1, y));
    UnflipPoint(&x, y);
    *lParam = MAKELPARAM(x, y);
}

void FanCursorPos(POINT* pt, bool clamp)
{
    GetCursorPos(pt);
    if (g_bFullScreen) {
        // exclusive full screen: the screen is the game (but a second monitor is not)
    } else {
        ScreenToClient(g_hWnd, pt);
        RECT g = GameRect();
        int x, y;
        ToGame(g, pt->x, pt->y, &x, &y);
        UnflipPoint(&x, y);
        pt->x = x;
        pt->y = y;
    }
    if (clamp) {
        pt->x = max(0, min(SCREEN_WIDTH - 1, (int)pt->x));
        pt->y = max(0, min(SCREEN_HEIGHT - 1, (int)pt->y));
    }
}

// ---------------------------------------------------------------------------
// Presenting

static void PresentPart(HDC hdc, const void* bits, const BITMAPINFO* bmi,
                        int gx, int gy, int w, int h, int sx, int sy)
{
    RECT g = GameRect();
    int x0 = ToClientX(g, gx), x1 = ToClientX(g, gx + w);
    int y0 = ToClientY(g, gy), y1 = ToClientY(g, gy + h);
    if (x1 <= x0 || y1 <= y0)
        return;
    SetStretchBltMode(hdc, g_Fan.smooth ? HALFTONE : COLORONCOLOR);
    if (g_Fan.smooth)
        SetBrushOrgEx(hdc, 0, 0, NULL);
    // The DIB is top-down, so StretchDIBits counts the source rows from the bottom.
    StretchDIBits(hdc, x0, y0, x1 - x0, y1 - y0, sx, (SCREEN_HEIGHT - h) - sy, w, h,
                  bits, bmi, DIB_RGB_COLORS, SRCCOPY);
}

void FanPresentBlock(HDC hdc, const void* bits, const BITMAPINFO* bmi,
                     int gx, int gy, int w, int h, int sx, int sy)
{
    static bool s_bWasFlipped;
    bool flip = Flipped();
    if (flip != s_bWasFlipped) {
        // the flip came or went (screen change, dialog): the rest of the picture is stale
        s_bWasFlipped = flip;
        InvalidateRect(g_hWnd, NULL, FALSE);
    }
    if (!flip || gy + h <= FLIP_TOP) {
        PresentPart(hdc, bits, bmi, gx, gy, w, h, sx, sy);
        return;
    }
    if (gy < FLIP_TOP) {                            // the name bar part as it is
        int top = FLIP_TOP - gy;
        PresentPart(hdc, bits, bmi, gx, gy, w, top, sx, sy);
        gy += top; sy += top; h -= top;
    }
    static const int edge[4] = { 0, FLIP_BAR, FLIP_GUTTER, SCREEN_WIDTH };
    for (int i = 0; i < 3; i++) {
        int a = max(gx, edge[i]), b = min(gx + w, edge[i + 1]);
        if (a < b)
            PresentPart(hdc, bits, bmi, FlipX(a), gy, b - a, h, sx + (a - gx), sy);
    }
}

void FanPaintBorders(HDC hdc)
{
    if (g_bFullScreen)
        return;
    RECT cl, g = GameRect();
    GetClientRect(g_hWnd, &cl);
    HBRUSH black = (HBRUSH)GetStockObject(BLACK_BRUSH);
    RECT r;
    SetRect(&r, 0, 0, cl.right, g.top);              FillRect(hdc, &r, black);
    SetRect(&r, 0, g.bottom, cl.right, cl.bottom);   FillRect(hdc, &r, black);
    SetRect(&r, 0, g.top, g.left, g.bottom);         FillRect(hdc, &r, black);
    SetRect(&r, g.right, g.top, cl.right, g.bottom); FillRect(hdc, &r, black);
}

// ---------------------------------------------------------------------------
// Messages

// ---------------------------------------------------------------------------
// The mouse wheel scrolls the list (or the Help text) under the cursor. 2.04 had no wheel
// support at all: the lists only moved with their arrow buttons and thumbs.

static bool Scrollable(Widget* w)
{
    int t = w->Type();
    return w->state == 1 && (t == 0xa || t == 0xe);     // ScrollBar, ScrollList/ScrollBox
}

// the deepest widget at (px, py), the children asked from the top down; a Panel's children
// are relative to it. While a dialog is up only dialogs are looked at.
static Widget* WidgetAt(Container* c, int px, int py, bool top)
{
    for (WNode* n = c->children.Prev(); n != NULL; n = n->Prev()) {
        Widget* w = (Widget*)n->data;
        int t = w->Type();
        if (top && g_nFanDialogs > 0 && t != 1)
            continue;
        // images take no input; battle's toolbar frame is one covering the whole screen
        if (t == 2 || w->state != 1 || !w->Inside(px, py))
            continue;
        if (t == 0 || t == 1 || t == 0xb) {
            int qx = px, qy = py;
            if (t == 0xb) {
                qx -= w->x;
                qy -= w->y;
            }
            Widget* in = WidgetAt((Container*)w, qx, qy, false);
            return in != NULL ? in : w;
        }
        return w;
    }
    return NULL;
}

// A notch moves a list 3 lines and the Help text 3 lines' worth of pixels (2.1 first moved
// the Help text a twentieth of its length, a jump of hundreds of pixels in the manual). The
// move is spread over the next few frames (FanSmoothTick, from the screen's redraw timer) so
// the text glides instead of jumping; in battle, whose timer runs the game at 20 ticks a
// second, a list moves at once.

static Widget* s_pSmooth;                           // the widget gliding, NULL: none
static int     s_nSmoothTarget;                     // its target: top line or bar position

static int ScrollPos(Widget* w)
{
    return w->Type() == 0xe ? ((ScrollList*)w)->top : ((ScrollBar*)w)->fn(-1);
}

static void SetScrollPos(Widget* w, int pos)
{
    if (w->Type() == 0xe)
        ((ScrollList*)w)->top = pos;
    else
        ((ScrollBar*)w)->fn(pos);
    for (Widget* p = w; p != NULL; p = p->parent)
        p->dirty = 1;
    if (g_nScreenMode == SCREEN_BATTLE)
        g_nBattleDirty |= 0x100;                    // the panel under the view
}

static bool InTree(Container* c, Widget* w)
{
    for (WNode* n = c->children.Next(); n != NULL; n = n->Next()) {
        Widget* k = (Widget*)n->data;
        if (k == w)
            return true;
        int t = k->Type();
        if ((t == 0 || t == 1 || t == 0xb) && InTree((Container*)k, w))
            return true;
    }
    return false;
}

static void WheelScroll(Widget* w, int notches)
{
    int maxPos, step;
    if (w->Type() == 0xe) {
        ScrollList* l = (ScrollList*)w;
        if (l->lineH <= 0)
            return;
        maxPos = l->text(-1, NULL) - l->h / l->lineH;
        step = 3;
    } else {
        int range = ((ScrollBar*)w)->fn(-2);
        if (range <= 0)
            return;
        maxPos = range - 1;
        step = range > 480 ? 48 : (range + 9) / 10;
    }
    int from = (w == s_pSmooth) ? s_nSmoothTarget : ScrollPos(w);
    int to = from - notches * step;
    if (to > maxPos) to = maxPos;
    if (to < 0) to = 0;
    if (g_nScreenMode == SCREEN_BATTLE && g_nFanDialogs == 0) {
        s_pSmooth = NULL;
        if (to != ScrollPos(w))
            SetScrollPos(w, to);
        return;
    }
    s_pSmooth = w;
    s_nSmoothTarget = to;
}

// one frame of the glide: a third of the way (a list: half), at least one step
static void FanSmoothTick(void)
{
    Widget* w = s_pSmooth;
    if (w == NULL)
        return;
    if (g_pScreen == NULL || !InTree(g_pScreen, w)) {    // closed meanwhile
        s_pSmooth = NULL;
        return;
    }
    int cur = ScrollPos(w), d = s_nSmoothTarget - cur;
    if (d == 0) {
        s_pSmooth = NULL;
        return;
    }
    int div = w->Type() == 0xe ? 2 : 3;
    int move = d > 0 ? (d + div - 1) / div : -((-d + div - 1) / div);
    SetScrollPos(w, cur + move);
}

// ---------------------------------------------------------------------------
// Art filter
//
// The game's pictures were reduced to 256 colours with dithering, so the grey letters of the
// logo, the sand of the wasteland, the store's garage and the battle backdrops are sprinkled
// with blue, pink and orange dots. With ArtFilter=1 they are cleaned: the colour is taken
// from a 3x3 median smoothed over 3x3 (which removes the dots), and the brightness is half
// the pixel's own and half its 3x3 median (which keeps the texture and softens the dither
// pattern). The art files are not changed.
//  - The title screens hold nothing else, so they are shown filtered in true colour, with
//    the credits text laid over unfiltered. The back buffer and F12 keep the original pixels.
//  - The garage and the backdrops have the interface drawn over them, so they are filtered
//    as they load and put back in the game palette by nearest colour, without dithering.

static short* s_pPlanes;            // working planes for Despeckle
static int    s_nPlanes;            // pixels they hold

static inline void Sort2(int& a, int& b) { if (a > b) { int t = a; a = b; b = t; } }

static int Median9(int p0, int p1, int p2, int p3, int p4, int p5, int p6, int p7, int p8)
{
    // the classic 19-exchange network
    Sort2(p1, p2); Sort2(p4, p5); Sort2(p7, p8); Sort2(p0, p1); Sort2(p3, p4); Sort2(p6, p7);
    Sort2(p1, p2); Sort2(p4, p5); Sort2(p7, p8); Sort2(p0, p3); Sort2(p5, p8); Sort2(p4, p7);
    Sort2(p3, p6); Sort2(p1, p4); Sort2(p2, p5); Sort2(p4, p7); Sort2(p4, p2); Sort2(p6, p4);
    Sort2(p4, p2);
    return p4;
}

static void MedianPlane(const short* in, short* out, int W, int H)
{
    for (int y = 0; y < H; y++) {
        const short* a = in + (y > 0 ? y - 1 : 0) * W;
        const short* b = in + y * W;
        const short* c = in + (y < H - 1 ? y + 1 : y) * W;
        for (int x = 0; x < W; x++) {
            int l = x > 0 ? x - 1 : 0, r = x < W - 1 ? x + 1 : x;
            out[y * W + x] = (short)Median9(a[l], a[x], a[r], b[l], b[x], b[r], c[l], c[x], c[r]);
        }
    }
}

static void BoxPlane(const short* in, short* out, int W, int H)
{
    for (int y = 0; y < H; y++) {
        const short* a = in + (y > 0 ? y - 1 : 0) * W;
        const short* b = in + y * W;
        const short* c = in + (y < H - 1 ? y + 1 : y) * W;
        for (int x = 0; x < W; x++) {
            int l = x > 0 ? x - 1 : 0, r = x < W - 1 ? x + 1 : x;
            int s = a[l] + a[x] + a[r] + b[l] + b[x] + b[r] + c[l] + c[x] + c[r];
            out[y * W + x] = (short)((s + (s >= 0 ? 4 : -4)) / 9);
        }
    }
}

// 8-bit pixels (rows pitch bytes apart) through pal into out, filtered, 0x00RRGGBB
static bool Despeckle(const BYTE* src, int pitch, int W, int H, const RGBQUAD* pal, DWORD* out)
{
    int N = W * H;
    if (N > s_nPlanes) {
        free(s_pPlanes);
        s_pPlanes = (short*)malloc((size_t)N * 2 * 6);
        s_nPlanes = s_pPlanes != NULL ? N : 0;
        if (s_pPlanes == NULL)
            return false;
    }
    short *Y = s_pPlanes, *Cr = Y + N, *Cb = Cr + N, *mY = Cb + N, *mCr = mY + N, *mCb = mCr + N;
    for (int yy = 0; yy < H; yy++)
        for (int x = 0; x < W; x++) {
            int i = yy * W + x;
            const RGBQUAD& q = pal[src[yy * pitch + x]];
            int y = (77 * q.rgbRed + 150 * q.rgbGreen + 29 * q.rgbBlue) >> 8;
            Y[i] = (short)y;
            Cr[i] = (short)(q.rgbRed - y);
            Cb[i] = (short)(q.rgbBlue - y);
        }
    MedianPlane(Y, mY, W, H);
    MedianPlane(Cr, mCr, W, H);
    MedianPlane(Cb, mCb, W, H);
    BoxPlane(mCr, Cr, W, H);        // the planes are free again: reuse them
    BoxPlane(mCb, Cb, W, H);
    for (int i = 0; i < N; i++) {
        int y = (Y[i] + mY[i] + 1) >> 1;
        int r = y + Cr[i], b = y + Cb[i];
        int g = (y * 256 - 77 * r - 29 * b) / 150;
        r = max(0, min(255, r));
        g = max(0, min(255, g));
        b = max(0, min(255, b));
        out[i] = (DWORD)((r << 16) | (g << 8) | b);
    }
    return true;
}

// the game palette's nearest art colour (10-245) to an RGB, cached by 6 bits a channel
static BYTE NearestArt(DWORD rgb)
{
    static short* s_pCache;
    if (s_pCache == NULL) {
        s_pCache = (short*)malloc(64 * 64 * 64 * sizeof(short));
        if (s_pCache == NULL)
            return 0;
        memset(s_pCache, 0xff, 64 * 64 * 64 * sizeof(short));
    }
    int r = (rgb >> 16) & 0xff, g = (rgb >> 8) & 0xff, b = rgb & 0xff;
    int key = ((r >> 2) << 12) | ((g >> 2) << 6) | (b >> 2);
    if (s_pCache[key] >= 0)
        return (BYTE)s_pCache[key];
    int cr = (r & ~3) + 2, cg = (g & ~3) + 2, cb = (b & ~3) + 2;
    int best = 10, bestD = 0x7fffffff;
    for (int i = 10; i < 246; i++) {
        int dr = g_Palette[i].peRed - cr, dg = g_Palette[i].peGreen - cg, db = g_Palette[i].peBlue - cb;
        int d = dr * dr + dg * dg + db * db;
        if (d < bestD) {
            bestD = d;
            best = i;
        }
    }
    s_pCache[key] = (short)best;
    return (BYTE)best;
}

void FanFilterArt(IDirectDrawSurface* s)
{
    if (!g_Fan.artFilter || s == NULL || g_lpScreenBmi == NULL)
        return;
    DDSURFACEDESC d;
    ZeroMemory(&d, sizeof(d));
    d.dwSize = sizeof(d);
    if (s->GetSurfaceDesc(&d) != DD_OK)
        return;
    int W = (int)d.dwWidth, H = (int)d.dwHeight;
    RECT rc = { 0, 0, W, H };
    DWORD* rgb = (DWORD*)malloc((size_t)W * H * 4);
    if (rgb == NULL)
        return;
    if (LockRect(s, &d, rc) == DD_OK) {
        if (d.ddpfPixelFormat.dwRGBBitCount == 8 &&
            Despeckle((const BYTE*)d.lpSurface, d.lPitch, W, H, g_lpScreenBmi->bmiColors, rgb))
            for (int y = 0; y < H; y++) {
                BYTE* row = (BYTE*)d.lpSurface + y * d.lPitch;
                for (int x = 0; x < W; x++)
                    row[x] = NearestArt(rgb[y * W + x]);
            }
        s->Unlock(d.lpSurface);
    }
    free(rgb);
}

// The title screens

static DWORD* s_pTitleRGB;          // the filtered frame, 640x480, 0x00RRGGBB
static BYTE*  s_pTitleIdx;          // the back buffer it was made from
static bool   s_bTitleValid;
static BITMAPINFOHEADER s_bmiTitle;

void FanTitleImages(void)
{
    s_bTitleValid = false;
    if (!g_Fan.artFilter || g_bFullScreen || g_lpDDSBack == NULL || g_lpScreenBmi == NULL)
        return;
    const int N = SCREEN_WIDTH * SCREEN_HEIGHT;
    if (s_pTitleRGB == NULL) {
        s_pTitleRGB = (DWORD*)malloc(N * 4);
        s_pTitleIdx = (BYTE*)malloc(N);
        if (s_pTitleRGB == NULL || s_pTitleIdx == NULL) {
            free(s_pTitleRGB);
            free(s_pTitleIdx);
            s_pTitleRGB = NULL;
            s_pTitleIdx = NULL;
            return;
        }
    }
    DDSURFACEDESC d;
    if (LockRect(g_lpDDSBack, &d, g_rcScreen) != DD_OK)
        return;
    for (int y = 0; y < SCREEN_HEIGHT; y++)
        memcpy(s_pTitleIdx + y * SCREEN_WIDTH, (BYTE*)d.lpSurface + y * d.lPitch, SCREEN_WIDTH);
    g_lpDDSBack->Unlock(d.lpSurface);
    if (!Despeckle(s_pTitleIdx, SCREEN_WIDTH, SCREEN_WIDTH, SCREEN_HEIGHT, g_lpScreenBmi->bmiColors, s_pTitleRGB))
        return;
    s_bmiTitle.biSize = sizeof(s_bmiTitle);
    s_bmiTitle.biWidth = SCREEN_WIDTH;
    s_bmiTitle.biHeight = -SCREEN_HEIGHT;
    s_bmiTitle.biPlanes = 1;
    s_bmiTitle.biBitCount = 32;
    s_bmiTitle.biCompression = BI_RGB;
    s_bTitleValid = true;           // FanTitleText adds the text
}

void FanTitleText(void)
{
    if (!s_bTitleValid || g_lpDDSBack == NULL)
        return;
    DDSURFACEDESC d;
    if (LockRect(g_lpDDSBack, &d, g_rcScreen) != DD_OK)
        return;
    const RGBQUAD* pal = g_lpScreenBmi->bmiColors;
    for (int y = 0; y < SCREEN_HEIGHT; y++) {
        const BYTE* row = (const BYTE*)d.lpSurface + y * d.lPitch;
        const BYTE* was = s_pTitleIdx + y * SCREEN_WIDTH;
        DWORD* out = s_pTitleRGB + y * SCREEN_WIDTH;
        for (int x = 0; x < SCREEN_WIDTH; x++)
            if (row[x] != was[x]) {
                const RGBQUAD& q = pal[row[x]];
                out[x] = (DWORD)((q.rgbRed << 16) | (q.rgbGreen << 8) | q.rgbBlue);
            }
    }
    g_lpDDSBack->Unlock(d.lpSurface);
}

void FanTitleFrame(const void** bits, const BITMAPINFO** bmi)
{
    if (!s_bTitleValid || g_nScreenMode != SCREEN_TITLE || !g_Fan.artFilter)
        return;
    *bits = s_pTitleRGB;
    *bmi = (const BITMAPINFO*)&s_bmiTitle;
    FanFrameStale();
}

// ---------------------------------------------------------------------------
// Frame pacing
//
// 2.04 redrew the store, entry and results screens from a 50 ms WM_TIMER (20 a second). A
// window timer can't do better than about 30 a second on Windows 10 and 11, and its ticks
// come unevenly, so the moving garage judders. Those screens now get their frames from the
// message loops (WinMain and Dialog::RunModal call FanFramePump): one frame per refresh of
// the monitor, timed by the compositor (DwmFlush), and sent as the same WM_TIMER 1 so the
// screens' own code draws them. The real timer still runs, but its ticks are dropped.
// The battle keeps its 50 ms timer. Between its ticks the pump draws extra frames while the
// panel slides in or out, and (SmoothBattle=1) runs the battle's frame once per refresh while
// shots fly, which draws the shells between their steps (FanBattleInterFrame).

static bool Paused(void);                   // PauseWhenInactive, below

#define FAN_FRAME_LPARAM 0x46414e           // marks the pump's WM_TIMER

static bool  s_bFramePump;                  // a store, entry or results screen is up
static bool  s_bInPump;
static bool  s_bBattleDrew;              // the last battle pump drew (the panel is sliding)
static int   s_nStillFrames;             // frames in a row that changed nothing
static LARGE_INTEGER s_liNext, s_liFreq;
typedef HRESULT (WINAPI* DwmFlushFn)(void);
static DwmFlushFn s_pDwmFlush;

void FanFrameTimer(bool on)
{
    s_bFramePump = on;
    s_liNext.QuadPart = 0;
}

static double RefreshPeriod(void)           // in counter ticks
{
    int hz = 60;
    MONITORINFOEXA mi;
    mi.cbSize = sizeof(mi);
    if (g_hWnd != NULL && GetMonitorInfoA(MonitorFromWindow(g_hWnd, MONITOR_DEFAULTTONEAREST), &mi)) {
        DEVMODEA dm;
        ZeroMemory(&dm, sizeof(dm));
        dm.dmSize = sizeof(dm);
        if (EnumDisplaySettingsA(mi.szDevice, ENUM_CURRENT_SETTINGS, &dm) && dm.dmDisplayFrequency >= 50)
            hz = min(240, (int)dm.dmDisplayFrequency);
    }
    return (double)s_liFreq.QuadPart / hz;
}

void FanFramePump(void)
{
    if (g_hWnd == NULL || s_bInPump || IsIconic(g_hWnd))
        return;
    bool battle = !s_bFramePump && g_nScreenMode == SCREEN_BATTLE;
    if (!s_bFramePump && !battle)
        return;
    if (s_liFreq.QuadPart == 0) {
        QueryPerformanceFrequency(&s_liFreq);
        HMODULE dwm = LoadLibraryA("dwmapi.dll");
        if (dwm != NULL)
            s_pDwmFlush = (DwmFlushFn)GetProcAddress(dwm, "DwmFlush");
    }
    LARGE_INTEGER now;
    QueryPerformanceCounter(&now);
    if (now.QuadPart < s_liNext.QuadPart)
        return;                             // between frames: messages first
    s_bInPump = true;
    bool drew;
    if (battle) {
        drew = !Paused() && FanBattleInterFrame();
        s_bBattleDrew = drew;
    } else {
        SendMessageA(g_hWnd, WM_TIMER, 1, FAN_FRAME_LPARAM);
        drew = true;
    }
    s_bInPump = false;
    double period = RefreshPeriod();
    if (drew && s_pDwmFlush != NULL && !g_bFullScreen)
        s_pDwmFlush();                      // wait for the compositor's next pass
    QueryPerformanceCounter(&now);
    // the next frame half a refresh on: the loop handles input meanwhile, and DwmFlush then
    // lines the frame up with the refresh (if DwmFlush returned at once, a full period)
    s_liNext.QuadPart = now.QuadPart + (LONGLONG)(drew ? period / 2 : period / 4);
    // after half a second of frames that changed nothing, 30 a second until something
    // changes or input comes (FanWindowMessage)
    if (!battle && s_nStillFrames > 30)
        s_liNext.QuadPart = now.QuadPart + s_liFreq.QuadPart / 30;
}

// 2.04's loops never slept: with no message waiting they asked again at once, which kept a
// processor core busy (about 95% of one in battle and on the title, 50% in the menus with
// the pump's waits). Everything in the game runs from messages (timers, input, MIDI and
// network notices), so between messages the loops now sleep until the next message comes or
// the pump's next frame is due.
// A frame the same as the one on the window isn't sent again (the store, entry and results
// screens redraw every refresh, but mostly nothing has moved). Anything that may have changed
// the window by other means sends the next one whatever it holds: a repaint, a size change,
// a partial present (the battle's shaking), a frame from the title filter.
static BYTE* s_pLastFrame;
static bool  s_bFrameStale = true;

void FanFrameStale(void)
{
    s_bFrameStale = true;
}

bool FanFrameUnchanged(const void* bits, int pitch)
{
    const int N = SCREEN_WIDTH * SCREEN_HEIGHT;
    if (s_pLastFrame == NULL) {
        s_pLastFrame = (BYTE*)malloc(N);
        if (s_pLastFrame == NULL)
            return false;
        s_bFrameStale = true;
    }
    int changed = 0;
    const BYTE* src = (const BYTE*)bits;
    for (int y = 0; y < SCREEN_HEIGHT; y++, src += pitch) {
        BYTE* last = s_pLastFrame + y * SCREEN_WIDTH;
        if (memcmp(last, src, SCREEN_WIDTH) == 0)
            continue;
        changed++;
        memcpy(last, src, SCREEN_WIDTH);
    }
    bool same = changed == 0 && !s_bFrameStale;
    s_bFrameStale = false;
    // a small change (a blinking light, a text cursor) or a slow one (now and then) doesn't
    // need the full frame rate; a moving garage, a sliding page or a scrolling list, which
    // change frame after frame, do
    static bool s_bBigBefore;
    bool big = changed >= 40;
    s_nStillFrames = (big && s_bBigBefore) ? 0 : s_nStillFrames + 1;
    s_bBigBefore = big;
    return same;
}

void FanIdleWait(void)
{
    DWORD timeout = INFINITE;
    bool frames = s_bFramePump || (g_nScreenMode == SCREEN_BATTLE && s_bBattleDrew);
    if (frames && s_liFreq.QuadPart != 0 && g_hWnd != NULL && !IsIconic(g_hWnd)) {
        LARGE_INTEGER now;
        QueryPerformanceCounter(&now);
        LONGLONG left = s_liNext.QuadPart - now.QuadPart;
        // rounded up: a frame up to 1 ms late beats spinning through the last millisecond
        timeout = left <= 0 ? 0 : (DWORD)((left * 1000 + s_liFreq.QuadPart - 1) / s_liFreq.QuadPart);
    } else if (frames) {
        timeout = 0;                // the pump hasn't started yet
    }
    if (timeout == 0)
        return;
    MsgWaitForMultipleObjectsEx(0, NULL, timeout, QS_ALLINPUT, MWMO_INPUTAVAILABLE);
}

// The battle's step clock. 2.04 took g_nFrame (one step per 60 ms) from GetTickCount, which
// moves in 15.6 ms jumps: harmless at 20 frames a second, but at a frame per refresh the steps
// came unevenly. timeGetTime runs at the same rate to the millisecond (timeBeginPeriod(1)).
DWORD FanBattleClock(void)
{
    return timeGetTime();
}

// SmoothBattle=1: a flying shell is drawn where it would be between its last step (trail[0])
// and its next (pos), by the time since the step. The steps themselves, and so every hit,
// are unchanged. Not when shots take several steps a tick (AiSpeed, game speed), nor across a
// wrap or a bounce, where the shell jumps anyway.
void FanShotDrawPos(const Shot* s, Vec3* out)
{
    *out = s->pos;
    if (!g_Fan.smoothBattle || s->age < 1 || FanShotSpeed() != 1)
        return;
    int dx = s->pos.x - s->trail[0].x, dy = s->pos.y - s->trail[0].y;
    if (abs(dx - s->vel.x) > CELL_UNITS || abs(dy - s->vel.y) > CELL_UNITS)
        return;
    DWORD t = FanBattleClock();
    if (t / 60 != g_dwShotFrame)
        return;                             // the next step is due: it is drawn at pos
    double f = (t % 60) / 60.0;
    out->x = s->trail[0].x + (int)floor(dx * f + 0.5);
    out->y = s->trail[0].y + (int)floor(dy * f + 0.5);
    out->z = s->trail[0].z + (int)floor((s->pos.z - s->trail[0].z) * f + 0.5);
}

void FanSetSidebar(bool right)
{
    g_Fan.sidebarRight = right;
    if (g_hWnd != NULL)
        InvalidateRect(g_hWnd, NULL, FALSE);
}

static void MouseWheel(WPARAM wParam, LPARAM lParam)
{
    static int s_nRest;                             // part notches (smooth wheels, touch pads)
    if (g_pScreen == NULL)
        return;
    POINT pt = { GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) };     // screen coordinates
    ScreenToClient(g_hWnd, &pt);
    int x, y;
    ToGame(GameRect(), pt.x, pt.y, &x, &y);
    UnflipPoint(&x, y);
    s_nRest += GET_WHEEL_DELTA_WPARAM(wParam);
    int notches = s_nRest / WHEEL_DELTA;
    s_nRest -= notches * WHEEL_DELTA;
    if (notches == 0)
        return;
    if (g_nScreenMode == SCREEN_BATTLE && g_nFanDialogs == 0 && FanBattleWheel(x, y, notches))
        return;
    Widget* w = WidgetAt(g_pScreen, x, y, true);
    if (w == NULL)
        return;
    if (!Scrollable(w)) {
        // over a Text with its own bar beside it (the Help dialog): use that bar
        Widget* only = NULL;
        int count = 0;
        if (w->parent != NULL)
            for (WNode* n = w->parent->children.Next(); n != NULL; n = n->Next())
                if (Scrollable((Widget*)n->data)) {
                    only = (Widget*)n->data;
                    count++;
                }
        if (count != 1)
            return;
        w = only;
    }
    WheelScroll(w, notches);
}

// AiSpeed=2..10: a computer player's turn goes faster in a local game. Its shots take that
// many steps per tick (2.04 already went to 10 once no person was left alive) and it doesn't
// wait the second before aiming. A network game keeps 2.04's pace on every computer.

bool FanAiHurry(void)
{
    if (g_Fan.aiSpeed <= 1 || g_bNetGame)
        return false;
    Tank* t = ActiveTankPtr();
    return t != NULL && !(t->flags & TANK_HUMAN);
}

int FanShotSpeed(void)
{
    return FanAiHurry() ? max(g_nGameSpeed, g_Fan.aiSpeed) : g_nGameSpeed;
}

// PauseWhenInactive=1: a local battle stands still while another window is active. The
// battle runs from a 50 ms timer, so its ticks are dropped; the turn clock is moved on by the
// time away so a timed turn doesn't run out. A network game can't wait, so it never pauses.
static bool  s_bAppInactive;
static DWORD s_dwInactiveSince;

static bool Paused(void)
{
    return g_Fan.pauseInactive && s_bAppInactive && !g_bNetGame && g_nScreenMode == SCREEN_BATTLE;
}

bool FanWindowMessage(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam, LRESULT* result)
{
    if (msg == WM_ACTIVATEAPP) {
        bool wasPaused = Paused();
        s_bAppInactive = !wParam;
        if (s_bAppInactive)
            s_dwInactiveSince = GetTickCount();
        else if (wasPaused) {
            g_dwTurnStart += GetTickCount() - s_dwInactiveSince;
            g_dwShotFrame = FanBattleClock() / 60;  // the shots carry on where they stopped
        }
        return false;
    }
    if (msg == WM_TIMER && wParam == 1 && Paused()) {
        *result = 0;
        return true;
    }
    if (msg == WM_PAINT || msg == WM_SIZE || msg == WM_DISPLAYCHANGE || msg == WM_ACTIVATEAPP)
        FanFrameStale();
    if ((msg >= WM_MOUSEFIRST && msg <= WM_MOUSELAST) || msg == WM_KEYDOWN || msg == WM_CHAR) {
        if (s_nStillFrames > 30)
            s_liNext.QuadPart = 0;          // back to full speed at once
        s_nStillFrames = 0;
    }
    if (msg == WM_TIMER && wParam == 1 && s_bFramePump && lParam != FAN_FRAME_LPARAM && !s_bInPump) {
        *result = 0;                        // the pump draws these screens' frames
        return true;
    }
    if (msg == WM_TIMER && wParam == 1)
        FanSmoothTick();                    // then the screen redraws as usual
    if (msg == WM_MOUSEWHEEL) {
        MouseWheel(wParam, lParam);
        *result = 0;
        return true;
    }
    if (g_bFullScreen)
        return false;
    switch (msg) {
    case WM_ERASEBKGND:
        *result = 1;                        // WM_PAINT paints everything
        return true;
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hWnd, &ps);
        FanPaintBorders(hdc);
        EndPaint(hWnd, &ps);
        if (g_lpDDSBack != NULL)
            PresentScreen();                // the back buffer holds the last frame
        *result = 0;
        return true;
    }
    case WM_SIZE:
        InvalidateRect(hWnd, NULL, FALSE);
        return false;
    case WM_DESTROY:
        RememberWindow();                   // Shutdown saves the settings after this
        return false;
    case WM_GETMINMAXINFO: {
        RECT rc = { 0, 0, SCREEN_WIDTH / 2, SCREEN_HEIGHT / 2 };
        AdjustWindowRectEx(&rc, WS_OVERLAPPEDWINDOW, FALSE, 0);
        MINMAXINFO* mm = (MINMAXINFO*)lParam;
        mm->ptMinTrackSize.x = rc.right - rc.left;
        mm->ptMinTrackSize.y = rc.bottom - rc.top;
        *result = 0;
        return true;
    }
    case WM_SYSKEYDOWN:
        if (wParam == VK_RETURN && (lParam & (1 << 29))) {   // Alt+Enter
            FanToggleFullscreen();
            *result = 0;
            return true;
        }
        return false;
    case WM_SYSCHAR:
        if (wParam == VK_RETURN) {          // no beep for Alt+Enter
            *result = 0;
            return true;
        }
        return false;
    case WM_KEYDOWN:
        if (wParam == VK_F11) {
            FanToggleFullscreen();
            *result = 0;
            return true;
        }
        if (wParam == VK_F12) {
            FanScreenshot();
            *result = 0;
            return true;
        }
        if (wParam == VK_F9 || wParam == VK_F8 || wParam == VK_F7) {
            if (wParam == VK_F9)                    // sidebar left / right
                FanSetSidebar(!g_Fan.sidebarRight);
            else if (wParam == VK_F8)               // integer / fit / stretch
                g_Fan.scale = (g_Fan.scale + 1) % 3;
            else                                    // sharp / smooth
                g_Fan.smooth = !g_Fan.smooth;
            InvalidateRect(hWnd, NULL, FALSE);
            *result = 0;
            return true;
        }
        return false;
    case WM_FAN_MUSICDONE:
        // 2.01-2.04 played one song and stopped (only a 1-in-32 chance on a battle click
        // started another); 1.1b went on to the next. Only in a match: elsewhere the song
        // that ends is left to end
        if (g_Fan.musicNext && g_nMusicLevel > 0 && !g_bMusicPlaying && g_nScreenMode == SCREEN_BATTLE)
            PlayRandomMusic();
        *result = 0;
        return true;
    case WM_DPICHANGED: {
        // keep the client size in pixels; just take the suggested position
        RECT* r = (RECT*)lParam;
        SetWindowPos(hWnd, NULL, r->left, r->top, 0, 0, SWP_NOSIZE | SWP_NOZORDER);
        *result = 0;
        return true;
    }
    }
    return false;
}

// ---------------------------------------------------------------------------
// Screenshots: the 640x480 frame as an 8-bit BMP, numbered, in Screenshots\ beside the ini

void FanScreenshot(void)
{
    if (g_lpDDSBack == NULL || g_lpScreenBmi == NULL)
        return;
    char dir[MAX_PATH], path[MAX_PATH];
    IniFullPath(dir, sizeof dir);
    char* slash = strrchr(dir, '\\');
    if (slash != NULL)
        slash[1] = 0;
    else
        dir[0] = 0;
    lstrcatA(dir, "Screenshots");
    CreateDirectoryA(dir, NULL);
    int n;
    for (n = 1; n < 10000; n++) {
        wsprintfA(path, "%s\\blast%04d.bmp", dir, n);
        if (GetFileAttributesA(path) == INVALID_FILE_ATTRIBUTES)
            break;
    }
    DDSURFACEDESC ddsd;
    if (LockRect(g_lpDDSBack, &ddsd, g_rcScreen) != DD_OK)
        return;
    FILE* f = fopen(path, "wb");
    if (f != NULL) {
        BITMAPINFOHEADER bih = g_lpScreenBmi->bmiHeader;
        bih.biHeight = SCREEN_HEIGHT;               // bottom-up for every viewer
        bih.biClrUsed = 256;
        BITMAPFILEHEADER bfh = { 0x4d42 };
        bfh.bfOffBits = sizeof bfh + sizeof bih + 256 * sizeof(RGBQUAD);
        bfh.bfSize = bfh.bfOffBits + SCREEN_WIDTH * SCREEN_HEIGHT;
        fwrite(&bfh, sizeof bfh, 1, f);
        fwrite(&bih, sizeof bih, 1, f);
        fwrite(g_lpScreenBmi->bmiColors, sizeof(RGBQUAD), 256, f);
        const BYTE* bits = (const BYTE*)ddsd.lpSurface;
        for (int y = SCREEN_HEIGHT - 1; y >= 0; y--)
            fwrite(bits + y * ddsd.lPitch, 1, SCREEN_WIDTH, f);
        fclose(f);
        PlayClickScaled(100);
    }
    g_lpDDSBack->Unlock(ddsd.lpSurface);
}

// ---------------------------------------------------------------------------
// The Help dialog's picture. 2.03 shipped no Art/HelpDlg.bmp and 2.04 an empty one, so the
// Help dialog (and its close button) had no picture: the manual's text floated over the
// screen. If the file is missing or empty, the fan patch draws a plain 400x240 frame with
// the same layout: text box at (6, 6) 0x172 x 0xe4, close box at (0x17c, 4) 16 x 16, scroll
// bar at (0x178, 0x18) 16 x 0xd2.

static void FillBox(HDC hdc, int x, int y, int w, int h, COLORREF c)
{
    RECT r = { x, y, x + w, y + h };
    HBRUSH b = CreateSolidBrush(c);
    FillRect(hdc, &r, b);
    DeleteObject(b);
}

static void Bevel(HDC hdc, int x, int y, int w, int h, COLORREF light, COLORREF dark)
{
    FillBox(hdc, x, y, w, 1, light);
    FillBox(hdc, x, y, 1, h, light);
    FillBox(hdc, x, y + h - 1, w, 1, dark);
    FillBox(hdc, x + w - 1, y, 1, h, dark);
}

IDirectDrawSurface* FanMakeHelpPicture(void)
{
    IDirectDrawSurface* s = NULL;
    if (CreateOffscreen(&s, 400, 0xf0) != DD_OK || s == NULL)
        return NULL;
    HDC hdc;
    if (s->GetDC(&hdc) != DD_OK)
        return s;
    // (colour index 0 is transparent: every colour here is lighter than black)
    const COLORREF metal = RGB(112, 112, 120), light = RGB(176, 176, 184), dark = RGB(56, 56, 64);
    FillBox(hdc, 0, 0, 400, 0xf0, metal);
    Bevel(hdc, 0, 0, 400, 0xf0, light, dark);
    Bevel(hdc, 1, 1, 398, 0xee, light, dark);
    FillBox(hdc, 6, 6, 0x172, 0xe4, RGB(236, 232, 212));            // the text's page
    Bevel(hdc, 5, 5, 0x174, 0xe6, dark, light);
    FillBox(hdc, 0x178, 0x18, 0x10, 0xd2, RGB(200, 200, 200));      // under the scroll bar
    // the close box: red, a white X
    FillBox(hdc, 0x17c, 4, 0x10, 0x10, RGB(200, 32, 32));
    Bevel(hdc, 0x17c, 4, 0x10, 0x10, RGB(255, 120, 120), RGB(120, 0, 0));
    HPEN pen = CreatePen(PS_SOLID, 2, RGB(255, 255, 255));
    HGDIOBJ old = SelectObject(hdc, pen);
    MoveToEx(hdc, 0x17c + 4, 4 + 4, NULL);  LineTo(hdc, 0x17c + 12, 4 + 12);
    MoveToEx(hdc, 0x17c + 12, 4 + 4, NULL); LineTo(hdc, 0x17c + 4, 4 + 12);
    SelectObject(hdc, old);
    DeleteObject(pen);
    s->ReleaseDC(hdc);
    return s;
}

// F1 (2.01-2.04: F1Pressed did nothing): the Help dialog, once at a time.
static bool s_bHelpOpen;
void FanHelpOpened(bool open) { s_bHelpOpen = open; }
void FanF1(void)
{
    if (s_bHelpOpen || g_pScreen == NULL)
        return;
    if (g_nScreenMode != SCREEN_ENTRY && g_nScreenMode != SCREEN_STORE
        && g_nScreenMode != SCREEN_BATTLE)
        return;
    ShowHelpDialog();
}
