// pixbutton.h - picture buttons: child windows that draw themselves into the work surface
// (original 0x414670-0x414c8f).

#ifndef PIXBUTTON_H
#define PIXBUTTON_H

#include "blast.h"

// The button posts WM_COMMAND (wParam = id) to its parent when clicked. Its window's control
// id is the PixButton pointer itself, which WM_CREATE stores in the window's extra long.
class PixButton {
public:
    HWND      hWnd;                 // +0x00
    DWORD     unknown04;            // +0x04  never written by known code
    HINSTANCE hInstance;            // +0x08
    int       id;                   // +0x0c  WM_COMMAND id
    View*     up;                   // +0x10  picture (NULL: an invisible button)
    DWORD     unknown14;            // +0x14  set to 0
    View*     down;                 // +0x18  pressed picture (NULL: the picture moved 1 pixel on black)
    RECT      rc;                   // +0x1c  position in the parent
    int       tracking;             // +0x2c  mouse went down on the button, capture held
    int       pressed;              // +0x30  drawn pressed
    int       enabled;              // +0x34  drawn at all

    // style: where the pressed picture is on the sheet relative to the normal one.
    enum { DOWN_NONE, DOWN_RIGHT, DOWN_LEFT, DOWN_BELOW, DOWN_ABOVE };

    PixButton(HWND parent, HINSTANCE hInst, int x, int y, int w, int h,
              View* sheet, int sx, int sy, int id, int style);         // 0x414670
    ~PixButton();                                                      // 0x4148c0
    void Draw(int present);                                            // 0x414970

    // Written out inline wherever the original enables or disables a button.
    void Enable(int b) { enabled = b; EnableWindow(hWnd, b); }
};

extern int  g_bPixButtonClass;      // 0x48868c  window class registered
extern char g_szPixButtonText[];    // 0x488690  window text (empty)

void    RegisterPixButtonClass(HINSTANCE hInst);                      // 0x414900
LRESULT CALLBACK PixButtonWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);    // 0x414aa0

#endif
