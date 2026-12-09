// pixbutton.cpp - picture buttons (original 0x414670-0x414c8f).
//
// A PixButton is a transparent child window used only for input. It paints by drawing its
// picture into the work surface (g_pScreen); the parent's WM_PAINT presents the screen.

#include "surface.h"
#include "pixbutton.h"

int  g_bPixButtonClass;                                     // 0x48868c
char g_szPixButtonText[4];                                  // 0x488690
static const char* s_pszPixButtonClass = "PixButtonClass";  // 0x430aa0 -> 0x430aa4

// 0x414670
PixButton::PixButton(HWND parent, HINSTANCE hInst, int x, int y, int w, int h,
                     View* sheet, int sx, int sy, int nId, int style)
{
    if (!g_bPixButtonClass)
        RegisterPixButtonClass(hInst);
    hInstance = hInst;
    hWnd = NULL;
    View* pic;
    if (sheet == NULL)
        pic = NULL;
    else
        pic = new View(sheet, sx, sy, w, h);
    unknown14 = 0;
    down = NULL;
    rc.top = y;
    id = nId;
    rc.left = x;
    rc.right = x + w;
    up = pic;
    rc.bottom = y + h;
    pressed = 0;
    tracking = 0;
    enabled = 0;
    if (pic != NULL) {
        switch (style) {
        case DOWN_RIGHT: down = new View(sheet, sx + w, sy, w, h); break;
        case DOWN_LEFT:  down = new View(sheet, sx - w, sy, w, h); break;
        case DOWN_BELOW: down = new View(sheet, sx, sy + h, w, h); break;
        case DOWN_ABOVE: down = new View(sheet, sx, sy - h, w, h); break;
        default:         down = NULL; break;
        }
    }
    // WS_DISABLED: buttons start disabled; the screens enable the ones they show.
    CreateWindowExA(0, s_pszPixButtonClass, g_szPixButtonText,
                    WS_CHILD | WS_VISIBLE | WS_DISABLED, x, y,
                    rc.right - rc.left, rc.bottom - rc.top,
                    parent, (HMENU)this, hInstance, NULL);
}

// 0x4148c0
// The pressed picture is not freed (original leak).
PixButton::~PixButton()
{
    enabled = 0;
    EnableWindow(hWnd, FALSE);
    if (up != NULL)
        delete up;
    if (hWnd != NULL)
        DestroyWindow(hWnd);
}

// 0x414900
void RegisterPixButtonClass(HINSTANCE hInst)
{
    WNDCLASSEXA wc;
    wc.cbSize = sizeof(WNDCLASSEXA);
    wc.style = 0;
    wc.cbClsExtra = 0;
    wc.hIcon = NULL;
    wc.hCursor = NULL;
    wc.hbrBackground = NULL;
    wc.lpszMenuName = NULL;
    wc.hIconSm = NULL;
    wc.lpfnWndProc = PixButtonWndProc;
    wc.cbWndExtra = 4;
    wc.hInstance = hInst;
    wc.lpszClassName = s_pszPixButtonClass;
    if (RegisterClassExA(&wc))
        g_bPixButtonClass = 1;
}

// 0x414970
void PixButton::Draw(int present)
{
    if (!enabled)
        return;
    if (up != NULL) {
        if (!pressed)
            up->DrawTo(g_pScreen, rc.left, rc.top);
        else if (down != NULL)
            down->DrawTo(g_pScreen, rc.left, rc.top);
        else {
            View* v = new View(g_pScreen, &rc);
            v->Fill(0);
            up->DrawPartTo(0, 0, rc.right - rc.left - 2, rc.bottom - rc.top - 2, v, 1, 1);
            if (v != NULL)
                delete v;
        }
    }
    if (present)
        PresentArea(rc.left, rc.top, rc.right, rc.bottom);
}

// 0x414aa0 (not made a function by Ghidra: reached only through the window class)
LRESULT CALLBACK PixButtonWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    PixButton* b = (PixButton*)GetWindowLongA(hWnd, 0);
    switch (msg) {
    case WM_PAINT:
        ValidateRect(b->hWnd, NULL);
        b->Draw(0);
        return 0;

    case WM_CREATE:
        SetWindowLongA(hWnd, 0, (LONG)(LONG_PTR)((CREATESTRUCTA*)lParam)->hMenu);
        b = (PixButton*)GetWindowLongA(hWnd, 0);
        b->hWnd = hWnd;
        return 0;

    case WM_MOUSEMOVE:
        if (!b->tracking)
            return 0;
        // Unsigned 16-bit coordinates: left of or above the button counts as outside.
        if ((int)(lParam & 0xffff) < b->rc.right - b->rc.left &&
            (int)((DWORD)lParam >> 16) < b->rc.bottom - b->rc.top) {
            if (!b->pressed) {
                b->pressed = 1;
                b->Draw(1);
                return 0;
            }
            return 0;
        }
        if (!b->pressed)
            return 0;
        break;

    case WM_LBUTTONDOWN:
        b->tracking = 1;
        b->pressed = 1;
        SetCapture(b->hWnd);
        b->Draw(1);
        return 0;

    case WM_LBUTTONUP:
        if (b->tracking) {
            if ((int)(lParam & 0xffff) < b->rc.right - b->rc.left &&
                (int)((DWORD)lParam >> 16) < b->rc.bottom - b->rc.top)
                PostMessageA(GetParent(b->hWnd), WM_COMMAND, b->id, 0);
            b->tracking = 0;
            ReleaseCapture();
            b->pressed = 0;
            b->Draw(1);
            return 0;
        }
        break;

    case WM_CAPTURECHANGED:
        b->tracking = 0;
        b->pressed = 0;
        b->Draw(1);
        return 0;

    default:
        return DefWindowProcA(hWnd, msg, wParam, lParam);
    }
    b->pressed = 0;
    b->Draw(1);
    return 0;
}
