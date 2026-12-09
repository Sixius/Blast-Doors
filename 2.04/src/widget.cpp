// widget.cpp - the widget class library (original 0x401000-0x40563f) and the GDI text helpers
// (0x4060a0-0x4061ef, linked between file.cpp and strutil.cpp). The classes are described in
// widget.h. In 2.03 the module starts with Button and ends with the Container, WNode and
// Panel code; 2.01 had it the other way round.

#include <stdlib.h>
#include <string.h>
#include "widget.h"
#include "sound.h"

// ---------------------------------------------------------------------------
// Button

// 0x401000
Button::Button(Sprite* s, ButtonFn fn) : Widget(s)
{
    onClick = fn;
    pressed = NULL;
    bstate = BUTTON_UP;
    text = NULL;
    color = g_crWhite;
    font = g_hfArial15;
    flags = sprite != NULL ? 0 : BUTTON_ONDOWN;
}

// 0x401070
Button::Button(Sprite* s, int x_, int y_, ButtonFn fn) : Widget(s, x_, y_)
{
    onClick = fn;
    pressed = NULL;
    bstate = BUTTON_UP;
    text = NULL;
    color = g_crWhite;
    font = g_hfArial15;
    flags = sprite != NULL ? 0 : BUTTON_ONDOWN;
}

// 0x4010d0
Button::Button(int x_, int y_, int w_, int h_, ButtonFn fn) : Widget(x_, y_, w_, h_)
{
    onClick = fn;
    pressed = NULL;
    bstate = BUTTON_UP;
    text = NULL;
    color = g_crWhite;
    font = g_hfArial15;
    flags = sprite != NULL ? 0 : BUTTON_ONDOWN;
}

// 0x401140
Button::Button(Sprite* s, Sprite* p, int x_, int y_, ButtonFn fn) : Widget(s, x_, y_)
{
    onClick = fn;
    pressed = p;
    bstate = BUTTON_UP;
    text = NULL;
    color = g_crWhite;
    font = g_hfArial15;
    flags = sprite != NULL ? 0 : BUTTON_ONDOWN;
}

// 0x4011b0 (0x401050 is the scalar deleting destructor)
Button::~Button()
{
    if ((flags & BUTTON_OWNTEXT) && text != NULL)
        free(text);
}

// 0x4011e0
void Button::SetTextCopy(const char* s)
{
    if ((flags & BUTTON_OWNTEXT) && text != NULL)
        free(text);
    text = StrDup(s);
    flags |= BUTTON_OWNTEXT;
}

// 0x401220
void Button::SetText(char* s)
{
    if (flags & BUTTON_OWNTEXT) {
        if (text != NULL)
            free(text);
        flags ^= BUTTON_OWNTEXT;
    }
    text = s;
}

// 0x401250  the text is centred in the button (less 5 pixels each side) and moves with it
// when pressed. A pressed button without a pressed image gets a black edge top and left.
void Button::Draw(IDirectDrawSurface* dst, BYTE f)
{
    if (f & 2)
        dirty = 1;
    if (dirty && sprite != NULL) {
        if (bstate != BUTTON_DOWN)
            sprite->Draw(dst, x, y);
        else if (pressed == NULL)
            sprite->Draw(dst, x + 1, y + 1);
        else
            pressed->Draw(dst, x, y);
        HDC hdc;
        dst->GetDC(&hdc);
        if (text != NULL) {
            SelectObject(hdc, font);
            SetTextColor(hdc, color);
            SetBkMode(hdc, TRANSPARENT);
            RECT rc;
            SetRect(&rc, x + 5, y, x + w - 5, y + h);
            if (bstate == BUTTON_DOWN)
                OffsetRect(&rc, 1, 1);
            UINT fmt = (~flags & 1) | DT_WORDBREAK;
            DrawTextA(hdc, text, -1, &rc, fmt | DT_CALCRECT);
            OffsetRect(&rc, (w - rc.right + rc.left - 10) / 2, (h - rc.bottom + rc.top) / 2);
            DrawTextA(hdc, text, -1, &rc, fmt);
        }
        if (pressed == NULL && bstate == BUTTON_DOWN) {
            SelectObject(hdc, g_hpenBlack1);
            MoveToEx(hdc, x, y, NULL);
            LineTo(hdc, x + w, y);
            MoveToEx(hdc, x, y, NULL);
            LineTo(hdc, x, y + h);
        }
        dst->ReleaseDC(hdc);
    }
    dirty = 0;
}

// 0x401450
int Button::LButtonDown(int px, int py)
{
    if (!Inside(px, py))
        return 0;
    if (sprite != NULL)
        PlayClick();
    bstate = BUTTON_DOWN;
    dirty = 1;
    if ((flags & BUTTON_ONDOWN) && onClick != NULL)
        onClick(this);
    return 1;
}

// 0x4014d0  fires when released over the button
int Button::LButtonUp(int px, int py)
{
    if (bstate == BUTTON_DOWN || bstate == BUTTON_DOWN_OUTSIDE) {
        dirty = bstate == BUTTON_DOWN;
        bstate = BUTTON_UP;
        if (Inside(px, py) && !(flags & BUTTON_ONDOWN) && onClick != NULL)
            onClick(this);
    }
    return 2;
}

// 0x401550
int Button::MouseMove(int px, int py)
{
    if (bstate != BUTTON_DOWN && bstate != BUTTON_DOWN_OUTSIDE)
        return 1;
    int s = Inside(px, py) ? BUTTON_DOWN : BUTTON_DOWN_OUTSIDE;
    if (bstate != s) {
        dirty = 1;
        bstate = s;
        if (s == BUTTON_DOWN && sprite != NULL)
            PlayClick();
    }
    return 1;
}

// ---------------------------------------------------------------------------
// The Widget defaults

// 0x4015d0  was 0xe in 2.01
int Widget::Type(void)
{
    return 0x10;
}

// 0x4015e0
bool Widget::Contains(int px, int py)
{
    return false;
}

// 0x4015f0
int Widget::LButtonDown(int px, int py)
{
    return 0;
}

// 0x401600  (slots 10 and 11)
int Widget::LButtonUp(int px, int py)
{
    return 2;
}

int Widget::MouseMove(int px, int py)
{
    return 2;
}

// 0x401610
int Widget::Key(char c)
{
    return 0;
}

// 0x401620  was 4 in 2.01
int Button::Type(void)
{
    return 5;
}

// 0x401630
void Button::Reset(void)
{
    bstate = BUTTON_UP;
    dirty = 1;
}

// ---------------------------------------------------------------------------
// List

// 0x401640
List::List(Sprite* s, int x_, int y_, Widget** it, SelectFn fn) : Widget(s, x_, y_)
{
    items = it;
    select = fn;
    count = 0;
    if (it != NULL)
        while (it[count] != NULL)
            count++;
}

// 0x401690  the background, then the selected item
void List::Draw(IDirectDrawSurface* dst, BYTE flags)
{
    if (state != 1)
        return;
    if (flags & 2)
        dirty = 1;
    if (dirty && sprite != NULL && items != NULL) {
        sprite->Draw(dst, x, y);
        if (select != NULL) {
            int i = select(-1);
            if (i >= 0)
                items[i]->Draw(dst, 2);
        }
    }
    dirty = 0;
}

// The item under the point, or count. Expanded in the original.
int List::ItemAt(int px, int py)
{
    int i;
    for (i = 0; i < count; i++)
        if (items[i]->Inside(px, py))
            break;
    return i;
}

// 0x401710
int List::LButtonDown(int px, int py)
{
    if (state != 1)
        return 0;
    if (select == NULL)
        return 0;
    int i = ItemAt(px, py);
    if (i >= count)
        return 0;
    if (i != select(-1)) {
        PlayClick();
        dirty = 1;
        select(i);
        return 1;
    }
    return 2;
}

// 0x4017f0  dragging over the items selects them
int List::MouseMove(int px, int py)
{
    if (select == NULL)
        return 2;
    int i = ItemAt(px, py);
    int old = select(-1);
    if (i < count && i != old) {
        PlayClick();
        dirty = 1;
        select(i);
    }
    return 1;
}

// 0x4018a0  was 5 in 2.01
int List::Type(void)
{
    return 6;
}

// ---------------------------------------------------------------------------
// Mover

// 0x4018b0
Mover::Mover(Sprite* s, int x_, int y_) : Widget(s, x_, y_)
{
    onDone = NULL;
    speed = 0;
    toX = x;
    duration = 0;
    toY = y;
}

// 0x4018f0
Mover::Mover(Sprite* s, int sp) : Widget(s)
{
    onDone = NULL;
    speed = sp;
    toX = x;
    duration = 0;
    toY = y;
}

// 0x401930
Mover::Mover(Sprite* s, int x_, int y_, int sp) : Widget(s, x_, y_)
{
    onDone = NULL;
    speed = sp;
    toX = x;
    duration = 0;
    toY = y;
}

// 0x401970
void Mover::MoveTo(int tx, int ty)
{
    MoveTo(tx, ty, NULL);
}

// 0x401990  a move under way is stopped where it has got to, and the new one starts there
void Mover::MoveTo(int tx, int ty, MoverDoneFn done)
{
    onDone = done;
    if (duration != 0) {
        DWORD t = timeGetTime() - start;
        if (duration < t)
            t = duration;
        x += (int)((toX - x) * t) / (int)duration;
        y += (int)((toY - y) * t) / (int)duration;
    }
    toX = tx;
    toY = ty;
    if (speed < 1) {
        duration = 0;
        start = timeGetTime();
        return;
    }
    int dx = x < tx ? tx - x : x - tx;
    int dy = y < ty ? ty - y : y - ty;
    if (dy < dx)
        dy = dx;
    duration = dy * 1000 / speed;
    start = timeGetTime();
}

// 0x401a50
void Mover::Draw(IDirectDrawSurface* dst, BYTE flags)
{
    if ((flags & 2) || duration != 0)
        dirty = 1;
    if (dirty && sprite != NULL) {
        DWORD t;
        if (duration == 0) {
            duration = 1;
            t = 1;
        } else {
            t = timeGetTime() - start;
            if (duration < t)
                t = duration;
        }
        int nx = (int)((toX - x) * t) / (int)duration + x;
        int ny = (int)((toY - y) * t) / (int)duration + y;
        sprite->DrawKeyed(dst, nx, ny);
        if (nx == toX && ny == toY) {
            x = nx;
            y = ny;
            MoverDoneFn fn = onDone;
            duration = 0;
            if (fn != NULL) {
                onDone = NULL;
                fn();
            }
        }
    }
    dirty = 0;
}

// 0x401b60
int Mover::Type(void)
{
    return 2;
}

// 0x401b70
void Mover::Reset(void)
{
    dirty = 1;
}

// 0x401b80  draws on the surface it was given
void Widget::Redraw(BYTE flags)
{
    Draw(*target, flags);
}

// ---------------------------------------------------------------------------
// ScrollList

// 0x401ba0
ScrollList::ScrollList(Sprite* s, int x_, int y_, ListTextFn t, SelectFn fn) : Widget(s, x_, y_)
{
    top = 0;
    text = t;
    select = fn;
    lineH = 15;
    font = g_hfFixedsys9;
    color = g_crBlack;
    selColor = g_crWhite;
}

// QUIRK: ScrollBox's constructor leaves color and selColor unset (ScrollBox::Draw does not
// use them).
ScrollList::ScrollList(int x_, int y_, int w_, int h_, ListTextFn t, SelectFn fn)
    : Widget(x_, y_, w_, h_)
{
    top = 0;
    text = t;
    select = fn;
    lineH = 15;
    font = g_hfFixedsys9;
}

// The scroll bar of the scroll lists and of ScrollBar: a line down the right, up and down
// arrows in 16-pixel boxes at its ends, and a round thumb between them. Expanded three times
// in the original.
static void DrawScrollBar(HDC hdc, const RECT& r, int top, int range, int x, int y, int w, int h)
{
    SelectObject(hdc, g_hpenBlack1);
    MoveToEx(hdc, r.right - 16, r.top, NULL);
    LineTo(hdc, r.right - 16, r.bottom);
    MoveToEx(hdc, r.right - 16, r.top + 16, NULL);
    LineTo(hdc, r.right, r.top + 16);
    MoveToEx(hdc, r.right - 16, r.bottom - 16, NULL);
    LineTo(hdc, r.right, r.bottom - 16);
    SelectObject(hdc, g_hpenBlack2);
    MoveToEx(hdc, r.right - 14, r.top + 8, NULL);
    LineTo(hdc, r.right - 8, r.top + 2);
    LineTo(hdc, r.right - 2, r.top + 8);
    MoveToEx(hdc, r.right - 14, r.top + 14, NULL);
    LineTo(hdc, r.right - 8, r.top + 8);
    LineTo(hdc, r.right - 2, r.top + 14);
    SelectObject(hdc, g_hpenBlack2);
    MoveToEx(hdc, r.right - 14, r.bottom - 8, NULL);
    LineTo(hdc, r.right - 8, r.bottom - 2);
    LineTo(hdc, r.right - 2, r.bottom - 8);
    MoveToEx(hdc, r.right - 14, r.bottom - 14, NULL);
    LineTo(hdc, r.right - 8, r.bottom - 8);
    LineTo(hdc, r.right - 2, r.bottom - 14);
    if (range > 0) {
        RECT t;
        t.right = x + w;
        t.left = t.right - 16;
        t.top = (h - 48) * top / range + y + 16;
        t.bottom = t.top + 16;
        SelectObject(hdc, g_hbrBlack);
        Ellipse(hdc, t.left + 2, t.top + 2, t.right - 1, t.bottom - 1);
    }
}

// The lines of the two scroll lists; the selected one on selBg in selColor. Expanded twice.
static void DrawScrollLines(HDC hdc, ListTextFn text, int top, int count, int visible, int sel,
                            int lineH, int x, int y, int w,
                            COLORREF color, HBRUSH selBg, COLORREF selColor)
{
    char buf[80];
    RECT rc;
    SetTextColor(hdc, color);
    SetBkMode(hdc, TRANSPARENT);
    rc.left = x;
    rc.right = w + x - 16;
    for (int i = 0; top + i < count && i < visible; i++) {
        text(top + i, buf);
        rc.top = i * lineH + y;
        rc.bottom = rc.top + lineH;
        DrawTextA(hdc, buf, -1, &rc, DT_SINGLELINE);
    }
    int row = sel - top;
    if (row >= 0 && row < visible) {
        rc.top = row * lineH + y;
        rc.bottom = rc.top + lineH;
        FillRect(hdc, &rc, selBg);
        SetTextColor(hdc, selColor);
        text(top + row, buf);
        DrawTextA(hdc, buf, -1, &rc, 0);
    }
}

// 0x401c00  QUIRK: the sprite is stretched onto the surface while its DC is held. QUIRK: a
// selection past the end is meant to be re-read, but the result is thrown away. New in 2.03:
// the list's own font (2.01 always used Fixedsys) and colours; the selected line is filled
// with a brush made from the text colour each time. QUIRK: that brush is never deleted.
void ScrollList::Draw(IDirectDrawSurface* dst, BYTE flags)
{
    if (state != 1)
        return;
    if (flags & 2)
        dirty = 1;
    if (!dirty)
        return;
    HDC hdc;
    TEXTMETRICA tm;
    char buf[80];
    dirty = 0;
    dst->GetDC(&hdc);
    SelectObject(hdc, font);
    GetTextMetricsA(hdc, &tm);
    lineH = tm.tmHeight;
    int count = text != NULL ? text(-1, buf) : 0;
    int visible = h / lineH;
    if (top + visible >= count) {
        top = count - visible;
        if (top < 0)
            top = 0;
    }
    int sel;
    if (select == NULL) {
        sel = -1;
    } else {
        sel = select(-1);
        if (sel >= count)
            select(-1);
    }
    SelectObject(hdc, g_hpenGrey1);
    RECT r;
    r.left = x;
    r.top = y;
    r.right = x + w;
    r.bottom = y + h;
    sprite->DrawStretch(dst, r);
    FrameRect(hdc, &r, g_hbrBlack);
    DrawScrollBar(hdc, r, top, count - visible, x, y, w, h);
    int row = sel - top;
    HBRUSH selBg = NULL;
    if (row >= 0 && row < visible)
        selBg = CreateSolidBrush(color);   // made only when there is a selected line to fill
    DrawScrollLines(hdc, text, top, count, visible, sel, lineH, x, y, w, color, selBg, selColor);
#ifndef BD_ORIGINAL
    // WIN11: free the brush; one leaked per redraw would use up the GDI objects in time
    if (selBg != NULL)
        DeleteObject(selBg);
#endif
    dst->ReleaseDC(hdc);
}

// 0x4020d0  the arrows scroll by a line, a click on the bar jumps there (and captures the
// mouse to drag the thumb), a click on a line selects it
int ScrollList::LButtonDown(int px, int py)
{
    if (state != 1 || !Inside(px, py))
        return 0;
    int ry = py - y;
    if (px - x > w - 16) {
        int hh = h;
        int maxTop = text(-1, NULL) - hh / lineH;
        if (ry < 16) {
            int old = top;
            if (--top < 0) {
                top = old;
                return 2;
            }
        } else if (ry <= h - 16) {
            top = (maxTop + 1) * (ry - 16) / (h - 32);
            if (top < 0)
                top = 0;
            if (maxTop < top)
                top = maxTop;
            dirty = 1;
            return 1;
        } else {
            int old = top;
            if (maxTop < ++top) {
                top = old;
                return 2;
            }
        }
    } else {
        if (select == NULL)
            return 2;
        select(ry / lineH + top);
    }
    dirty = 1;
    return 2;
}

// 0x402200
int ScrollList::MouseMove(int px, int py)
{
    int hh = h;
    int maxTop = text(-1, NULL) - hh / lineH;
    int t = (maxTop + 1) * (py - y - 16) / (h - 32);
    if (t < 0)
        t = 0;
    if (maxTop < t)
        t = maxTop;
    if (t != top) {
        top = t;
        dirty = 1;
    }
    return 1;
}

// ---------------------------------------------------------------------------
// ScrollBar (new in 2.03)

// 0x402260
ScrollBar::ScrollBar(Sprite* s, int x_, int y_, SelectFn f) : Widget(s, x_, y_)
{
    fn = f;
}

// 0x402290  the bar of the scroll lists, on the stretched sprite. QUIRK: the sprite is
// stretched while the DC is held, and a ScrollBar without a sprite crashes.
void ScrollBar::Draw(IDirectDrawSurface* dst, BYTE flags)
{
    if (state != 1)
        return;
    if (flags & 2)
        dirty = 1;
    if (!dirty)
        return;
    HDC hdc;
    dirty = 0;
    dst->GetDC(&hdc);
    int pos, range;
    if (fn == NULL) {
        pos = 0;
        range = 0;
    } else {
        pos = fn(-1);
        range = fn(-2);
    }
    SelectObject(hdc, g_hpenGrey1);
    RECT r;
    r.left = x;
    r.top = y;
    r.right = x + w;
    r.bottom = y + h;
    sprite->DrawStretch(dst, r);
    FrameRect(hdc, &r, g_hbrBlack);
    DrawScrollBar(hdc, r, pos, range, x, y, w, h);
    dst->ReleaseDC(hdc);
}

// 0x4025d0  the arrows move by a hundredth of the range (at least 1), a click on the bar
// jumps there and captures the mouse to drag. Only the right-hand 16 pixels react; the
// rest of the widget swallows the click.
int ScrollBar::LButtonDown(int px, int py)
{
    if (state != 1)
        return 0;
    if (!Inside(px, py))
        return 0;
    int ry = py - y;
    if (px - x > w - 16) {
        int pos = fn(-1);
        int range = fn(-2);
        if (ry < 16) {
            if (pos > 0) {
                fn(pos - (range + 99) / 100);
                dirty = 1;
                return 2;
            }
        } else if (ry <= h - 16) {
            fn((range + 1) * (ry - 16) / (h - 32));
            dirty = 1;
            return 1;
        } else if (pos < range - 1) {
            fn((range + 99) / 100 + pos);
            dirty = 1;
            return 2;
        }
    }
    return 2;
}

// 0x402700  dragging the thumb (no clamping: fn gets whatever the mouse gives)
int ScrollBar::MouseMove(int px, int py)
{
    int range = fn(-2);
    fn((range + 1) * (py - y - 16) / (h - 32));
    dirty = 1;
    return 1;
}

// 0x402740
int ScrollBar::Type(void)
{
    return 0xa;
}

// ---------------------------------------------------------------------------
// RectList

// 0x402750
RectList::RectList(Sprite* s, int x_, int y_, WRect** it, SelectFn fn) : Widget(s, x_, y_)
{
    items = it;
    select = fn;
    count = 0;
    if (it != NULL)
        while (it[count] != NULL)
            count++;
}

// 0x4027a0 / 0x4027b0 and 0x4027d0 / 0x4027e0  static initialisers: the two frame colours
static HBRUSH s_hbrFrameOuter = CreateSolidBrush(RGB(0xff, 0xbc, 0x00));  // 0x45b620
static HBRUSH s_hbrFrameInner = CreateSolidBrush(RGB(0xf8, 0x7c, 0x00));  // 0x45b624

// 0x402800  QUIRK: no check for "nothing selected": select(-1) returning -1 reads items[-1].
void RectList::Draw(IDirectDrawSurface* dst, BYTE flags)
{
    if (flags & 2)
        dirty = 1;
    if (dirty && sprite != NULL && items != NULL) {
        sprite->Draw(dst, x, y);
        if (select != NULL) {
            WRect* r = items[select(-1)];
            RECT rc;
            rc.left = r->x;
            rc.top = r->y;
            rc.right = r->x + r->w;
            rc.bottom = r->y + r->h;
            HDC hdc;
            dst->GetDC(&hdc);
            rc.right--;
            rc.bottom--;
            FrameRect(hdc, &rc, s_hbrFrameOuter);
            rc.left++;
            rc.top++;
            rc.right++;
            rc.bottom++;
            FrameRect(hdc, &rc, s_hbrFrameInner);
            dst->ReleaseDC(hdc);
        }
    }
    dirty = 0;
}

int RectList::ItemAt(int px, int py)
{
    int i;
    for (i = 0; i < count; i++) {
        WRect* r = items[i];
        if (px >= r->x && py >= r->y && px < r->x + r->w && py < r->y + r->h)
            break;
    }
    return i;
}

// 0x402910
int RectList::LButtonDown(int px, int py)
{
    if (select == NULL)
        return 0;
    int i = ItemAt(px, py);
    if (i == count)
        return 0;
    if (i != select(-1)) {
        PlayClick();
        dirty = 1;
        select(i);
        return 1;
    }
    return 2;
}

// 0x4029d0
int RectList::MouseMove(int px, int py)
{
    if (select == NULL)
        return 2;
    int i = ItemAt(px, py);
    int old = select(-1);
    if (i < count && i != old) {
        PlayClick();
        dirty = 1;
        select(i);
    }
    return 1;
}

// 0x402a80  was 7 in 2.01
int RectList::Type(void)
{
    return 8;
}

// 0x4034e0 (0x402a90 is the scalar deleting destructor)
Widget::~Widget()
{
}

// ---------------------------------------------------------------------------
// Slider

// 0x402ab0
Slider::Slider(Sprite* s, int x_, int y_, Sprite* k, SelectFn f, int m) : Widget(s, x_, y_)
{
    knob = k;
    max = m;
    fn = f;
}

// 0x402af0  the knob sits in the middle of its step
void Slider::Draw(IDirectDrawSurface* dst, BYTE flags)
{
    if (flags & 2)
        dirty = 1;
    if (dirty && sprite != NULL && knob != NULL) {
        sprite->Draw(dst, x, y);
        if (fn != NULL) {
            int v = fn(-1);
            if (w > h)
                knob->DrawKeyedCentred(dst, (2 * v + 1) * w / (2 * max) + x, h / 2 + y);
            else
                knob->DrawKeyedCentred(dst, w / 2 + x, (2 * v + 1) * h / (2 * max) + y);
        }
    }
    dirty = 0;
}

// 0x402ba0
int Slider::LButtonDown(int px, int py)
{
    if (fn == NULL || !Inside(px, py))
        return 0;
    int v;
    if (h < w)
        v = (px - x) * max / w;
    else
        v = (py - y) * max / h;
    if (v != fn(-1)) {
        PlayClick();
        dirty = 1;
        fn(v);
    }
    return 1;
}

// 0x402c40  (slot 10 of the lists, scroll bar, slider and gauge)
int List::LButtonUp(int px, int py)
{
    return 2;
}

int RectList::LButtonUp(int px, int py)
{
    return 2;
}

int ScrollList::LButtonUp(int px, int py)
{
    return 2;
}

int ScrollBar::LButtonUp(int px, int py)
{
    return 2;
}

int Slider::LButtonUp(int px, int py)
{
    return 2;
}

int Gauge::LButtonUp(int px, int py)
{
    return 2;
}

// 0x402c50  clicks quietly when the value changes; quieter still for fine sliders
int Slider::MouseMove(int px, int py)
{
    if (fn != NULL && Inside(px, py)) {
        int v;
        if (h < w)
            v = (px - x) * max / w;
        else
            v = (py - y) * max / h;
        int old = fn(-1);
        if (v != old && fn(v) != old) {
            PlayClickScaled(max > 9 ? 30 : 100);
            dirty = 1;
        }
    }
    return 1;
}

// 0x402d00  was 6 in 2.01
int Slider::Type(void)
{
    return 7;
}

// ---------------------------------------------------------------------------
// Text (new in 2.03)

// 0x402d10
Text::Text(Sprite* s, char* t) : Widget(s)
{
    text = t;
    font = g_hfArial12;
    color = g_crBlack;
    color2 = g_crWhite;
    flags = 0;
#ifndef BD_ORIGINAL
    // WIN11: the original leaves these to whatever the heap held (zero on a fresh Win95
    // heap); a stale scrollY would draw the text out of sight
    textH = 0;
    scrollY = 0;
#endif
}

// 0x402d80
Text::Text(Sprite* s, int x_, int y_, char* t) : Widget(s, x_, y_)
{
    text = t;
    font = g_hfArial12;
    color = g_crBlack;
    color2 = g_crWhite;
    flags = 0;
#ifndef BD_ORIGINAL
    textH = 0;          // WIN11: see above
    scrollY = 0;
#endif
}

// 0x402dd0
Text::Text(int x_, int y_, int w_, int h_, char* t) : Widget((Sprite*)NULL)
{
    text = t;
    font = g_hfArial12;
    color = g_crBlack;
    color2 = g_crWhite;
    x = x_;
    y = y_;
    w = w_;
    h = h_;
    flags = 0;
#ifndef BD_ORIGINAL
    textH = 0;          // WIN11: see above
    scrollY = 0;
#endif
}

// 0x402e30 (0x402d60 is the scalar deleting destructor)
Text::~Text()
{
    if (flags & TEXT_OWNTEXT)
        free(text);
}

// 0x402e60
void Text::SetText(char* s)
{
    if (flags & TEXT_OWNTEXT) {
        free(text);
        flags ^= TEXT_OWNTEXT;
    }
    text = s;
}

// 0x402e90
void Text::SetTextCopy(const char* s)
{
    if (flags & TEXT_OWNTEXT)
        free(text);
    flags |= TEXT_OWNTEXT;
    text = StrDup(s);
}

// 0x402ed0  QUIRK: flags replaces TEXT_OWNTEXT too, so a copied text can leak or be freed
// when it is not owned
void Text::SetStyle(HFONT f, COLORREF c, COLORREF c2, int fl)
{
    if (f != NULL)
        font = f;
    color = c;
    color2 = c2;
    flags = fl;
}

// 0x402f00  always word-wrapped, clipped to the widget and moved up by scrollY; the height
// of the whole text is kept in textH for a scroll bar. Without a sprite it redraws every
// frame. QUIRK: the clipping region is never deleted (one GDI object leaked per draw).
void Text::Draw(IDirectDrawSurface* dst, BYTE f)
{
    if ((f & 2) || sprite == NULL)
        dirty = 1;
    if (!dirty || text == NULL)
        return;
    dirty = 0;
    if (sprite != NULL)
        sprite->Draw(dst, x, y);
    HDC hdc;
    dst->GetDC(&hdc);
    SelectObject(hdc, font);
    SetTextColor(hdc, color);
    SetBkMode(hdc, TRANSPARENT);
    RECT rc;
    rc.left = x;
    rc.top = y;
    rc.right = x + w;
    rc.bottom = y + h;
    HRGN rgn = CreateRectRgn(rc.left, rc.top, rc.right, rc.bottom);
    SelectClipRgn(hdc, rgn);
#ifndef BD_ORIGINAL
    // WIN11: SelectClipRgn copies the region; without this a sprite-less Text uses up the
    // process's 10000 GDI objects after a few minutes on the screen
    DeleteObject(rgn);
#endif
    rc.top -= scrollY;
    rc.bottom = 0x7fffffff;
    textH = DrawTextA(hdc, text, -1, &rc, (flags & TEXT_CENTRE) | DT_WORDBREAK);
    SelectClipRgn(hdc, NULL);
    dst->ReleaseDC(hdc);
}

// 0x403020  takes the click (so nothing under it gets it) but wants nothing more
int Text::LButtonDown(int px, int py)
{
    return Inside(px, py) ? 2 : 0;
}

// 0x403070
int Text::Key(char c)
{
    return 2;
}

// ---------------------------------------------------------------------------
// TextField (new in 2.03)

// 0x403080
TextField::TextField(Sprite* s, char* buf, int n) : Widget(s)
{
    text = buf;
    maxLen = n;
    onEnter = NULL;
    multiline = 0;
    font = g_hfArial12;
    color = g_crBlack;
    color2 = g_crWhite;
}

// 0x4030f0
TextField::TextField(Sprite* s, int x_, int y_, char* buf, int n) : Widget(s, x_, y_)
{
    text = buf;
    maxLen = n;
    onEnter = NULL;
    multiline = 0;
    font = g_hfArial12;
    color = g_crBlack;
    color2 = g_crWhite;
}

// 0x403160
void TextField::SetStyle(HFONT f, COLORREF c, COLORREF c2, BYTE ml, TextEnterFn enter)
{
    if (f != NULL)
        font = f;
    color = c;
    multiline = ml;
    color2 = c2;
    if (enter != NULL)
        onEnter = enter;
}

// 0x403190  with the capture, a '*' cursor is shown in every other 500 ms of the clock.
// QUIRK (2.03): the blink no longer marks the field dirty, so the cursor only changes when
// something else redraws the field (always without a sprite), and a '*' drawn while it had
// the capture stays on screen after it loses it.
void TextField::Draw(IDirectDrawSurface* dst, BYTE f)
{
    if ((f & 2) || sprite == NULL)
        dirty = 1;
    bool cursor = (f & 4) ? ((timeGetTime() / 500) & 1) != 0 : false;
    if (!dirty || text == NULL)
        return;
    dirty = 0;
    if (sprite != NULL)
        sprite->Draw(dst, x, y);
    HDC hdc;
    dst->GetDC(&hdc);
    SelectObject(hdc, font);
    SetTextColor(hdc, color);
    SetBkMode(hdc, TRANSPARENT);
    int len = 0;
    if (cursor) {
        // QUIRK: needs two spare bytes in the buffer: a full field writes past its end
        len = (int)strlen(text);
        text[len] = '*';
        text[len + 1] = 0;
    }
    RECT rc;
    rc.left = x;
    rc.top = y;
    rc.right = x + w;
    rc.bottom = y + h;
    DrawTextA(hdc, text, -1, &rc, multiline ? DT_WORDBREAK : DT_SINGLELINE);
    if (cursor)
        text[len] = 0;
    dst->ReleaseDC(hdc);
}

// 0x4032d0  (2.01's read-only labels returned 2 here; a TextField is always editable)
int TextField::LButtonDown(int px, int py)
{
    if (!Inside(px, py))
        return 0;
    PlayClickIfQuiet();
    return 1;
}

// 0x403320  (slots 10 and 11 of Text and TextField)
int Text::LButtonUp(int px, int py)
{
    return 1;
}

int Text::MouseMove(int px, int py)
{
    return 1;
}

int TextField::LButtonUp(int px, int py)
{
    return 1;
}

int TextField::MouseMove(int px, int py)
{
    return 1;
}

// 0x403330  backspace, Enter (onEnter), or a character from ' ' to 'z'
int TextField::Key(char c)
{
    int len = (int)strlen(text);
    dirty = 1;
    if (c == 8) {
        if (len > 0)
            text[len - 1] = 0;
        return 1;
    }
    if (c == 13) {
        if (onEnter != NULL)
            return onEnter(this);
        return 2;
    }
    if (len < maxLen - 1 && c >= 0x20 && c <= 0x7a) {
        text[len] = c;
        text[len + 1] = 0;
    }
    return 1;
}

// ---------------------------------------------------------------------------
// ImageButton, ImageList

// 0x4033e0
ImageButton::ImageButton(Sprite* s, int x_, int y_, ButtonFn fn) : Button(s, x_, y_, fn)
{
}

// 0x403410
void ImageButton::Draw(IDirectDrawSurface* dst, BYTE flags)
{
    if (flags & 2)
        dirty = 1;
    if (dirty && sprite != NULL) {
        if (bstate == BUTTON_DOWN || (flags & 8))
            sprite->DrawSwapped(dst, x, y);
        else
            sprite->Draw(dst, x, y);
    }
    dirty = 0;
}

// 0x4034c0  was 10 in 2.01
int ImageButton::Type(void)
{
    return 0xc;
}

// 0x4034d0
void ImageButton::Reset(void)
{
    bstate = BUTTON_UP;
}

// 0x4034f0
ImageList::ImageList(Sprite* s, int x_, int y_, Widget** it, SelectFn fn)
    : List(s, x_, y_, it, fn)
{
}

// 0x403520
void ImageList::Draw(IDirectDrawSurface* dst, BYTE flags)
{
    if (state != 1)
        return;
    if (flags & 2)
        dirty = 1;
    if (dirty && sprite != NULL && items != NULL) {
        sprite->Draw(dst, x, y);
        if (select != NULL) {
            int i = select(-1);
            if (i >= 0)
                items[i]->Draw(dst, 2 | 8);
        }
    }
    dirty = 0;
}

// 0x4035a0  was 0xb in 2.01
int ImageList::Type(void)
{
    return 0xd;
}

// ---------------------------------------------------------------------------
// ScrollBox

// 0x4035b0
ScrollBox::ScrollBox(int x_, int y_, int w_, int h_, ListTextFn t, SelectFn fn)
    : ScrollList(x_, y_, w_, h_, t, fn)
{
}

// 0x403600  as ScrollList::Draw, on a white box, black text, white on black when selected
void ScrollBox::Draw(IDirectDrawSurface* dst, BYTE flags)
{
    if (state != 1)
        return;
    if (flags & 2)
        dirty = 1;
    if (!dirty)
        return;
    HDC hdc;
    TEXTMETRICA tm;
    char buf[80];
    dirty = 0;
    dst->GetDC(&hdc);
    SelectObject(hdc, font);
    GetTextMetricsA(hdc, &tm);
    lineH = tm.tmHeight;
    int count = text != NULL ? text(-1, buf) : 0;
    int visible = h / lineH;
    if (top + visible >= count) {
        top = count - visible;
        if (top < 0)
            top = 0;
    }
    int sel;
    if (select == NULL) {
        sel = -1;
    } else {
        sel = select(-1);
        if (sel >= count)
            select(-1);
    }
    SelectObject(hdc, g_hpenGrey1);
    RECT r;
    r.left = x;
    r.top = y;
    r.right = x + w;
    r.bottom = y + h;
    FillRect(hdc, &r, g_hbrWhite);
    FrameRect(hdc, &r, g_hbrBlack);
    DrawScrollBar(hdc, r, top, count - visible, x, y, w, h);
    DrawScrollLines(hdc, text, top, count, visible, sel, lineH, x, y, w,
                    g_crBlack, g_hbrBlack, g_crWhite);
    dst->ReleaseDC(hdc);
}

// 0x403ac0  as ScrollList::LButtonDown, except that a click on a line redraws even when
// there is no selection function
int ScrollBox::LButtonDown(int px, int py)
{
    if (state != 1 || !Inside(px, py))
        return 0;
    int ry = py - y;
    if (px - x > w - 16) {
        int hh = h;
        int maxTop = text(-1, NULL) - hh / lineH;
        if (ry < 16) {
            int old = top;
            if (--top < 0) {
                top = old;
                return 2;
            }
        } else if (ry <= h - 16) {
            top = (maxTop + 1) * (ry - 16) / (h - 32);
            if (top < 0)
                top = 0;
            if (maxTop < top)
                top = maxTop;
            dirty = 1;
            return 1;
        } else {
            int old = top;
            if (maxTop < ++top) {
                top = old;
                return 2;
            }
        }
    } else if (select != NULL) {
        select(ry / lineH + top);
    }
    dirty = 1;
    return 2;
}

// 0x403bf0  (ScrollList and ScrollBox) was 0xc in 2.01
int ScrollList::Type(void)
{
    return 0xe;
}

// ---------------------------------------------------------------------------
// Gauge

// 0x403c00
Gauge::Gauge(int x_, int y_, int w_, int h_, SelectFn f, int m) : Widget(x_, y_, w_, h_)
{
    max = m;
    fn = f;
    brush = NULL;
}

// 0x403c40  dark green, filled with the brush to the middle of the value's step (from the
// left, or from the bottom), in a grey frame
void Gauge::Draw(IDirectDrawSurface* dst, BYTE flags)
{
    if (flags & 2)
        dirty = 1;
    if (dirty) {
        HDC hdc;
        RECT rc;
        dst->GetDC(&hdc);
        if (fn != NULL) {
            int v = fn(-1);
            rc.left = x;
            rc.top = y;
            rc.right = x + w;
            rc.bottom = y + h;
            FillRect(hdc, &rc, g_hbrDarkGreen);
            if (w > h)
                rc.right = (2 * v + 1) * w / (2 * max) + rc.left;
            else
                rc.top = rc.bottom - (2 * v + 1) * h / (2 * max);
            if (brush != NULL)
                FillRect(hdc, &rc, brush);
        }
        rc.left = x;
        rc.top = y;
        rc.right = x + w;
        rc.bottom = y + h;
        FrameRect(hdc, &rc, g_hbrGrey);
        dst->ReleaseDC(hdc);
    }
    dirty = 0;
}

// 0x403d60
int Gauge::LButtonDown(int px, int py)
{
    if (fn == NULL || !Inside(px, py))
        return 0;
    int v;
    if (h < w)
        v = (px - x) * max / w;
    else
        v = (y + h - py) * max / h;
    if (v != fn(-1)) {
        dirty = 1;
        fn(v);
    }
    return 1;
}

// 0x403e00
int Gauge::MouseMove(int px, int py)
{
    if (fn == NULL)
        return 2;
    int v;
    if (h < w)
        v = (px - x) * max / w;
    else
        v = (y + h - py) * max / h;
    if (v != fn(-1)) {
        dirty = 1;
        fn(v);
    }
    return 1;
}

// 0x403e70  (slot 12 of the buttons, lists, scroll bar, slider and gauge)
int Button::Key(char c)
{
    return 1;
}

int List::Key(char c)
{
    return 1;
}

int RectList::Key(char c)
{
    return 1;
}

int ScrollList::Key(char c)
{
    return 1;
}

int ScrollBar::Key(char c)
{
    return 1;
}

int Slider::Key(char c)
{
    return 1;
}

int Gauge::Key(char c)
{
    return 1;
}

// 0x403e80  was 0xd in 2.01
int Gauge::Type(void)
{
    return 0xf;
}

// 0x403e90 is the empty function (Trace in crt.cpp; the empty virtuals in widget.h)

// ---------------------------------------------------------------------------
// Dialog

// 0x403ea0  shows the dialog and pumps messages until it has closed, then deletes it.
// QUIRK: on WM_QUIT it returns at once and leaves the message (and the dialog) in place.
void Dialog::RunModal(void)
{
    MSG msg;
    modal = true;
    if (state == 0)
        StartShowHide(NULL);
    while (state != 0) {
        if (PeekMessageA(&msg, NULL, 0, 0, PM_NOREMOVE) && msg.message == WM_QUIT)
            return;
        if (PeekMessageA(&msg, NULL, 0, 0, PM_REMOVE)) {
            TranslateMessage(&msg);
            DispatchMessageA(&msg);
        }
    }
    Destroy();
}

// 0x403f30
void Dialog::Draw(IDirectDrawSurface* dst, BYTE flags)
{
    if (state == 1 && timeout > 0 && (DWORD)(animStart + timeout) < GetTickCount())
        StartShowHide(NULL);
    Container::Draw(dst, flags);
}

// 0x403f70  the background zooms out from (or into) its centre. A dialog that is not modal
// deletes itself once it has closed.
void Dialog::Animate(IDirectDrawSurface* dst)
{
    WRect r = { 0, 0, 0, 0 };   // 0x404380
    r.x = x;
    r.y = y;
    r.w = w;
    r.h = h;
    int t = (int)(timeGetTime() - animStart);
    bool done = t > 499;
    if (done)
        t = 500;
    if (state == 2) {
        int d = r.w * t / 1000;
        int c = r.w / 2 + r.x;
        r.x = c - d;
        r.w = (c - r.x) + d;
        d = r.h * t / 1000;
        c = r.h / 2 + r.y;
        r.y = c - d;
        r.h = (c - r.y) + d;
        if (done)
            state = 1;
    } else if (state == 3) {
        int d = r.w * (500 - t) / 1000;
        int c = r.w / 2 + r.x;
        r.x = c - d;
        r.w = (c - r.x) + d;
        d = r.h * (500 - t) / 1000;
        c = r.h / 2 + r.y;
        r.y = c - d;
        r.h = (c - r.y) + d;
        if (done) {
            state = 0;
            dirty = 0;
        }
    }
    sprite->DrawSized(dst, r.x, r.y, r.w, r.h);
    if (done) {
        WidgetDoneFn fn = onShown;
        onShown = NULL;
        if (fn != NULL)
            fn(this);
        OnShowHideEnd();
        if (!modal && state == 0)
            Destroy();
    }
}

// 0x4041a0  a click brings the dialog to the front; one that no child takes starts a drag.
// A modal dialog swallows clicks outside it.
int Dialog::LButtonDown(int px, int py)
{
    capture = NULL;
    if (state != 1)
        return 0;
    if (!Inside(px, py))
        return modal ? 2 : 0;
    if (parent != NULL) {
        parent->children.Remove(this);
        parent->children.Append(this);
    }
    for (WNode* n = children.Prev(); n != NULL; ) {
        WNode* prev = n->Prev();
        Widget* c = (Widget*)n->data;
        int r = c->LButtonDown(px, py);
        if (r == 1) {
            capture = c;
            return 1;
        }
        if (r == 2)
            return 2;
        n = prev;
    }
    if (onDown != NULL)
        onDown(px - x, py - y);
    dragX = px;
    dragY = py;
    return 1;
}

// 0x4042b0  with no captured child, the mouse drags the dialog and its children
int Dialog::MouseMove(int px, int py)
{
    if (state != 1)
        return 2;
    if (capture == NULL) {
        if (onMove != NULL)
            onMove(px - x, py - y);
        for (WNode* n = children.Next(); n != NULL; ) {
            WNode* next = n->Next();
            Widget* c = (Widget*)n->data;
            c->x += px - dragX;
            c->y += py - dragY;
            n = next;
        }
        x += px - dragX;
        y += py - dragY;
        dragX = px;
        dragY = py;
    } else {
        int r = capture->MouseMove(px, py);
        if (r != 1) {
            capture = NULL;
            return r;
        }
    }
    return 1;
}

// ---------------------------------------------------------------------------
// Container

// 0x4043a0
Container::Container(Sprite* s, WidgetPollFn p) : Widget(s)
{
    children.InitHead();
    capture = NULL;
    poll = p;
    onMove = NULL;
    onUp = NULL;
    onDown = NULL;
    onShown = NULL;
    state = 1;
}

// 0x404410
Container::Container(Sprite* s, int x_, int y_, WidgetPollFn p) : Widget(s, x_, y_)
{
    children.InitHead();
    capture = NULL;
    poll = p;
    onMove = NULL;
    onUp = NULL;
    onDown = NULL;
    onShown = NULL;
    state = 1;
}

// 0x404490
Container::Container(Sprite* s, int x_, int y_, WidgetPollFn p,
                     WidgetMouseFn down, WidgetMouseFn up, WidgetMouseFn move)
    : Widget(s, x_, y_)
{
    children.InitHead();
    poll = p;
    onDown = down;
    onMove = move;
    state = 1;
    capture = NULL;
    onUp = up;
    onShown = NULL;
}

// 0x404520
Container::Container(int x_, int y_, int w_, int h_, WidgetPollFn p) : Widget(x_, y_, w_, h_)
{
    children.InitHead();
    state = 1;
    capture = NULL;
    poll = p;
    onMove = NULL;
    onUp = NULL;
    onDown = NULL;
    onShown = NULL;
    x = x_;
    y = y_;
    w = w_;
    h = h_;
}

// 0x4045c0
Container::Container(int x_, int y_, int w_, int h_, WidgetPollFn p,
                     WidgetMouseFn down, WidgetMouseFn up, WidgetMouseFn move)
    : Widget(x_, y_, w_, h_)
{
    children.InitHead();
    poll = p;
    onDown = down;
    capture = NULL;
    onShown = NULL;
    state = 1;
    onUp = up;
    onMove = move;
    x = x_;
    h = h_;
    y = y_;
    w = w_;
}

// 0x404670  a top-level container: it is given the surface to draw on
Container::Container(IDirectDrawSurface** t, int x_, int y_, int w_, int h_, WidgetPollFn p)
    : Widget(x_, y_, w_, h_)
{
    children.InitHead();
    poll = p;
    state = 1;
    capture = NULL;
    onMove = NULL;
    onUp = NULL;
    onDown = NULL;
    onShown = NULL;
    x = x_;
    y = y_;
    w = w_;
    h = h_;
    target = t;
}

// 0x404710
void Container::AddChild(Widget* c)
{
    if (c != NULL) {
        c->Detach();
        children.Append(c);
        c->parent = this;
        c->target = target;
        dirty = 1;
    }
}

// 0x404740
void Container::AddChild(Widget* c, int cx, int cy)
{
    if (c != NULL) {
        c->Detach();
        children.Append(c);
        c->parent = this;
        c->x = cx;
        c->y = cy;
        c->target = target;
        dirty = 1;
    }
}

// 0x404780  forgets the children without deleting them (or telling them)
void Container::Clear(void)
{
    WNode* n = children.Next();
    while (n != NULL) {
        WNode* next = n->Next();
        ((Widget*)n->data)->Clear();
        n->Unlink();
        delete n;
        n = next;
    }
}

// 0x4047c0  deletes the children, then itself
void Container::Destroy(void)
{
    WNode* n = children.Next();
    while (n != NULL) {
        WNode* next = n->Next();
        Widget* c = (Widget*)n->data;
        n->Unlink();
        delete n;
        c->parent = NULL;
        c->Destroy();
        n = next;
    }
    Detach();
    delete this;
}

// 0x404830  is a modal dialog open in this container?
bool Container::HasModalChild(void)
{
    WNode* n = children.Next();
    if (n == NULL)
        return false;
    for (;;) {
        Widget* c = (Widget*)n->data;
        if (c->Type() == 1 && ((Dialog*)c)->modal)
            return true;
        n = n->Next();
        if (n == NULL)
            return false;
    }
}

// 0x404880
void Container::Reset(void)
{
    WNode* n = children.Next();
    while (n != NULL) {
        WNode* next = n->Next();
        ((Widget*)n->data)->Reset();
        n = next;
    }
    capture = NULL;
}

// 0x4048c0  shows a hidden container or hides a shown one, with its animation. Containers
// without a sprite do nothing.
void Container::StartShowHide(WidgetDoneFn done)
{
    if (sprite == NULL)
        return;
    OnShowHideStart();
    switch (state) {
    case 0:
    case 3:
        state = 2;
        break;
    case 1:
    case 2:
        state = 3;
        break;
    default:
        return;
    }
    onShown = done;
    animStart = timeGetTime();
    dirty = 1;
    capture = NULL;
}

// 0x404920
void Container::Draw(IDirectDrawSurface* dst, BYTE flags)
{
    if (state == 0)
        return;
    if (state == 1 && poll != NULL && poll(this))
        dirty = 1;
    if (state != 1) {
        Animate(dst);
        return;
    }
    if (flags & 2)
        dirty = 1;
    if (dirty && sprite != NULL)
        sprite->DrawSized(dst, x, y, w, h);
    BYTE cf = dirty ? 2 : 0;
    WNode* n = children.Next();
    while (n != NULL) {
        WNode* next = n->Next();
        Widget* c = (Widget*)n->data;
        c->Draw(dst, c == capture ? (BYTE)(cf | 4) : cf);
        n = next;
    }
    dirty = 0;
}

// 0x404a00  the background grows from the top or left edge (along its shorter side) when
// opening, and shrinks towards the bottom or right when closing. The children are not drawn.
void Container::Animate(IDirectDrawSurface* dst)
{
    int ax = x, ay = y, aw = w, ah = h;
    int t = (int)(timeGetTime() - animStart);
    bool done = t > 799;
    if (done)
        t = 800;
    if (state == 2) {
        if (ah < aw)
            ah = ah * t / 800;
        else
            aw = aw * t / 800;
        if (done)
            state = 1;
    } else if (state == 3) {
        if (ah < aw) {
            int d = ah * t / 800;
            ah -= d;
            ay += d;
        } else {
            int d = aw * t / 800;
            aw -= d;
            ax += d;
        }
        if (done) {
            state = 0;
            dirty = 0;
        }
    }
    sprite->DrawSized(dst, ax, ay, aw, ah);
    if (done) {
        WidgetDoneFn fn = onShown;
        onShown = NULL;
        if (fn != NULL)
            fn(this);
        OnShowHideEnd();
    }
}

// 0x404b80  true if a child contains the point
bool Container::Contains(int px, int py)
{
    if (state != 1 || !Inside(px, py))
        return false;
    for (WNode* n = children.Prev(); n != NULL; ) {
        WNode* prev = n->Prev();
        if (((Widget*)n->data)->Contains(px, py))
            return true;
        n = prev;
    }
    return false;
}

// 0x404c10  the children are asked from the top down
int Container::LButtonDown(int px, int py)
{
    capture = NULL;
    if (state != 1 || !Inside(px, py))
        return 0;
    for (WNode* n = children.Prev(); n != NULL; ) {
        WNode* prev = n->Prev();
        Widget* c = (Widget*)n->data;
        int r = c->LButtonDown(px, py);
        if (r == 1) {
            capture = c;
            return 1;
        }
        if (r == 2)
            return 2;
        n = prev;
    }
    if (onDown != NULL && onDown(px - x, py - y))
        return 1;
    return 2;
}

// 0x404cf0
int Container::LButtonUp(int px, int py)
{
    if (state == 1) {
        if (capture != NULL) {
            int r = capture->LButtonUp(px, py);
            if (r == 1)
                return 1;
            capture = NULL;
            return r;
        }
        if (onUp != NULL && onUp(px - x, py - y))
            return 1;
    }
    return 2;
}

// 0x404d60
int Container::MouseMove(int px, int py)
{
    if (state == 1) {
        if (capture != NULL) {
            int r = capture->MouseMove(px, py);
            if (r == 1)
                return 1;
            capture = NULL;
            return r;
        }
        if (onMove != NULL && onMove(px - x, py - y))
            return 1;
    }
    return 2;
}

// 0x404dd0  the captured child first, then the children from the top down
int Container::Key(char c)
{
    if (state != 1)
        return 2;
    if (capture != NULL) {
        int r = capture->Key(c);
        if (r != 1)
            capture = NULL;
        if (r != 0)
            return r;
    }
    for (WNode* n = children.Prev(); n != NULL; ) {
        WNode* prev = n->Prev();
        Widget* cw = (Widget*)n->data;
        int r = cw->Key(c);
        if (r == 1) {
            capture = cw;
            return 1;
        }
        if (r == 2)
            return 2;
        n = prev;
    }
    return 0;
}

// 0x404e70
void Container::Detach(void)
{
    Container* p = parent;
    if (p != NULL) {
        p->children.Remove(this);
        if (p->capture == this)
            p->capture = NULL;
    }
}

// 0x42dc20  (placed by the linker among panels.cpp's code: shared with an identical function)
void Container::OnShowHideStart(void)
{
    PlayTech9IfQuiet();
}

// 0x404ea0
void Container::OnShowHideEnd(void)
{
    PlayClickIfQuiet();
}

// 0x404ed0 (0x404eb0 is the scalar deleting destructor)
Container::~Container()
{
    Clear();
    children.Unlink();
}

// ---------------------------------------------------------------------------
// Widget

// 0x404f30
Widget::Widget(Sprite* s)
{
    x = y = w = h = 0;
    parent = NULL;
    dirty = 1;
    target = NULL;
    sprite = s;
    if (s != NULL) {
        WRect r = s->GetRect();
        x = r.x;
        y = r.y;
        w = r.w;
        h = r.h;
    }
    state = 1;
}

// 0x404fc0  the size comes from the sprite, the position from the arguments
Widget::Widget(Sprite* s, int x_, int y_)
{
    x = y = w = h = 0;
    parent = NULL;
    dirty = 1;
    target = NULL;
    sprite = s;
    if (s != NULL) {
        WRect r = s->GetRect();
        x = r.x;
        y = r.y;
        w = r.w;
        h = r.h;
    }
    x = x_;
    y = y_;
    state = 1;
}

// 0x405060
Widget::Widget(int x_, int y_, int w_, int h_)
{
    parent = NULL;
    target = NULL;
    sprite = NULL;
    dirty = 1;
    x = x_;
    y = y_;
    w = w_;
    h = h_;
    state = 1;
}

// 0x4050b0
void Widget::Detach(void)
{
    Container* p = parent;
    if (p != NULL) {
        p->children.Remove(this);
        if (p->capture == this)
            p->capture = NULL;
    }
}

// 0x4050e0
void Widget::Destroy(void)
{
    Container* p = parent;
    if (p != NULL) {
        p->children.Remove(this);
        if (p->capture == this)
            p->capture = NULL;
    }
    delete this;
}

// ---------------------------------------------------------------------------
// The child list

// 0x405110
void WNode::InitHead(void)
{
    data = NULL;
    prev = this;
    next = this;
}

// 0x405120
WNode::WNode(void* d)
{
    data = d;
    prev = this;
    next = this;
}

// 0x405140  on the head node this empties the whole list
void WNode::Unlink(void)
{
    if (data == NULL) {
        Clear();
        return;
    }
    next->prev = prev;
    prev->next = next;
}

// 0x405160  at the end, which is drawn last and hit-tested first
void WNode::Append(void* d)
{
    if (d != NULL) {
        WNode* n = new WNode(d);
        n->next = this;
        n->prev = prev;
        prev->next = n;
        prev = n;
    }
}

// 0x4051d0
void WNode::Remove(void* d)
{
    WNode* n;
    for (n = next; n != this; n = n->next) {
        if (n->data == d) {
            n->Unlink();
            delete n;
            return;
        }
    }
}

// 0x405200
void WNode::Clear(void)
{
    WNode* n = next;
    while (n != this) {
        n->Unlink();
        delete n;
        n = next;
    }
}

// 0x405230
WNode* WNode::Next(void)
{
    return next->data != NULL ? next : NULL;
}

// 0x405240
WNode* WNode::Prev(void)
{
    return prev->data != NULL ? prev : NULL;
}

// 0x405250
WRect Sprite::GetRect(void)
{
    WRect r;
    r.x = x;
    r.y = y;
    r.w = w;
    r.h = h;
    return r;
}

// ---------------------------------------------------------------------------
// Panel

// 0x405280  QUIRK: the child is put in the list twice, so it is drawn and asked about the
// mouse twice, and Detach takes out only one of the two.
void Panel::AddChild(Widget* c)
{
    if (c != NULL) {
        c->Detach();
        children.Append(c);
        children.Append(c);
        c->parent = this;
        c->target = sprite->surface;
        dirty = 1;
    }
}

// 0x4052c0  the children draw onto the panel's surface, which is then blended onto dst
void Panel::Draw(IDirectDrawSurface* dst, BYTE flags)
{
    if (state == 0)
        return;
    if ((state == 1 || state == 2) && poll != NULL && poll(this))
        dirty = 1;
    if ((flags & 2) || capture != NULL)
        dirty = 1;
    BYTE cf = dirty ? 2 : 0;
    WNode* n = children.Next();
    while (n != NULL) {
        WNode* next = n->Next();
        Widget* c = (Widget*)n->data;
        c->Draw(*sprite->surface, c == capture ? (BYTE)(cf | 4) : cf);
        n = next;
    }
    if (state == 1) {
        if (dirty && sprite != NULL)
            sprite->DrawTranslucent(dst, x, y);
        dirty = 0;
        return;
    }
    Animate(dst);
}

// 0x405390  the panel is blended in from the bottom up, and out from the top down
void Panel::Animate(IDirectDrawSurface* dst)
{
    int ax = x, ay = y, ah = h;
    int t = (int)(timeGetTime() - animStart);
    bool done = t >= 600;
    if (done)
        t = 600;
    int row = t;
    if (state == 2) {
        row = ah - t * ah / 600;
        if (done)
            state = 1;
    } else if (state == 3) {
        row = t * ah / 600;
        if (done) {
            state = 0;
            dirty = 0;
        }
    }
    sprite->DrawTranslucentImpl(dst, ax, ay, row);
    if (done) {
        WidgetDoneFn fn = onShown;
        onShown = NULL;
        if (fn != NULL)
            fn(this);
        OnShowHideEnd();
    }
}

// 0x4054a0  as Container::LButtonDown, but the children get panel coordinates
int Panel::LButtonDown(int px, int py)
{
    capture = NULL;
    if (state != 1 || !Inside(px, py))
        return 0;
    px -= x;
    py -= y;
    for (WNode* n = children.Prev(); n != NULL; ) {
        WNode* prev = n->Prev();
        Widget* c = (Widget*)n->data;
        int r = c->LButtonDown(px, py);
        if (r == 1) {
            capture = c;
            return 1;
        }
        if (r == 2)
            return 2;
        n = prev;
    }
    if (onDown != NULL && onDown(px, py))
        return 1;
    return 2;
}

// 0x405580
int Panel::LButtonUp(int px, int py)
{
    if (state == 1) {
        int rx = px - x, ry = py - y;
        if (capture != NULL) {
            int r = capture->LButtonUp(rx, ry);
            if (r == 1)
                return 1;
            capture = NULL;
            return r;
        }
        if (onUp != NULL && onUp(rx, ry))
            return 1;
    }
    return 2;
}

// 0x4055e0
int Panel::MouseMove(int px, int py)
{
    if (state == 1) {
        int rx = px - x, ry = py - y;
        if (capture != NULL) {
            int r = capture->MouseMove(rx, ry);
            if (r == 1)
                return 1;
            capture = NULL;
            return r;
        }
        if (onMove != NULL && onMove(rx, ry))
            return 1;
    }
    return 2;
}

// ---------------------------------------------------------------------------
// GDI text helpers (0x4060a0-0x4061ef: linked after file.cpp in 2.03)

// 0x4060a0  shadowed DrawText: black one pixel down-right, then the colour one pixel up-left
// of the original rectangle. QUIRK: the rectangle passed in is moved, and ends up where
// it started.
void DrawShadowTextRect(HDC hdc, LPCSTR text, RECT* rc, COLORREF color, UINT format)
{
    RECT r;
    SetBkMode(hdc, TRANSPARENT);
    SetTextColor(hdc, 0);
    // rc is { x, y, width, height }
    r.left = rc->left + 1;
    r.top = rc->top + 1;
    rc->left = r.left;
    r.right = rc->right + r.left;
    rc->top = r.top;
    r.bottom = rc->bottom + r.top;
    DrawTextA(hdc, text, -1, &r, format);
    SetTextColor(hdc, color);
    r.left = rc->left - 1;
    r.top = rc->top - 1;
    rc->left = r.left;
    r.right = rc->right + r.left;
    rc->top = r.top;
    r.bottom = rc->bottom + r.top;
    DrawTextA(hdc, text, -1, &r, format);
}

// 0x406150  shadowed TextOut: black at (x+1, y+1), then the colour at (x, y)
void DrawShadowText(HDC hdc, int x, int y, LPCSTR text, COLORREF color, UINT align)
{
    int len = (int)strlen(text);
    SetBkMode(hdc, TRANSPARENT);
    SetTextAlign(hdc, align);
    SetTextColor(hdc, 0);
    TextOutA(hdc, x + 1, y + 1, text, len);
    SetTextColor(hdc, color);
    TextOutA(hdc, x, y, text, len);
}

// 0x4061c0
void DrawPlainText(HDC hdc, int x, int y, LPCSTR text)
{
    TextOutA(hdc, x, y, text, (int)strlen(text));
}

// ---------------------------------------------------------------------------
// COMPAT: the 2.01 Label, unchanged (see widget.h). Not part of 2.03; delete this section
// once entry.cpp, dialogs.cpp and net.cpp use Text and TextField.

Label::Label(Sprite* s, char* t, int n, int f) : Widget(s)
{
    text = t;
    maxLen = n;
    flags = f;
    blink = timeGetTime();
    onEnter = NULL;
    font = g_hfArial12;
    color = g_crBlack;
    color2 = g_crWhite;
}

Label::~Label()
{
    if ((flags & LABEL_OWNTEXT) && text != NULL)
        free(text);
}

Label::Label(Sprite* s, int x_, int y_, char* t, int n, int f) : Widget(s, x_, y_)
{
    text = t;
    maxLen = n;
    flags = f;
    blink = timeGetTime();
    onEnter = NULL;
    font = g_hfArial12;
    color = g_crBlack;
    color2 = g_crWhite;
}

Label::Label(int x_, int y_, int w_, int h_, char* t) : Widget((Sprite*)NULL)
{
    text = t;
    maxLen = 0;
    flags = LABEL_WORDBREAK | LABEL_READONLY;
    blink = timeGetTime();
    onEnter = NULL;
    font = g_hfArial12;
    color = g_crBlack;
    color2 = g_crWhite;
    x = x_;
    h = h_;
    w = w_;
    y = y_;
}

void Label::SetTextCopy(const char* s)
{
    if ((flags & LABEL_OWNTEXT) && text != NULL) {
        free(text);
        text = NULL;
    }
    // two spare bytes for the cursor (2.01 WIN11 fix)
    text = NULL;
    if (s != NULL) {
        text = (char*)malloc(strlen(s) + 3);
        if (text != NULL)
            strcpy(text, s);
    }
    maxLen = (int)strlen(s);
    flags |= LABEL_OWNTEXT;
}

void Label::SetText(char* buf)
{
    SetText(buf, 0);
}

void Label::SetText(char* buf, int n)
{
    if ((flags & LABEL_OWNTEXT) && text != NULL) {
        free(text);
        text = NULL;
        flags &= 0xfff7;
    }
    text = buf;
    maxLen = n;
    flags &= 0xfffd;
}

void Label::Draw(IDirectDrawSurface* dst, BYTE f)
{
    if ((f & 2) || sprite == NULL)
        dirty = 1;
    if ((f & 4) && !(flags & LABEL_READONLY)) {
        DWORD t = timeGetTime() - blink;
        int want;
        if (t < 1000) {
            want = t < 500 ? 0 : LABEL_CURSOR;
        } else {
            blink = timeGetTime();
            want = 0;
        }
        if ((flags & LABEL_CURSOR) != want) {
            flags ^= LABEL_CURSOR;
            dirty = 1;
        }
    } else if (flags & LABEL_CURSOR) {
        flags &= 0xff7f;
        dirty = 1;
    }
    if (!dirty || text == NULL)
        return;
    dirty = 0;
    if (sprite != NULL)
        sprite->Draw(dst, x, y);
    HDC hdc;
    dst->GetDC(&hdc);
    SelectObject(hdc, font);
    SetTextColor(hdc, color);
    SetBkMode(hdc, TRANSPARENT);
    int len = 0;
    if (flags & LABEL_CURSOR) {
        len = (int)strlen(text);
        text[len] = '*';
        text[len + 1] = 0;
    }
    RECT rc;
    rc.left = x;
    rc.top = y;
    rc.right = x + w;
    rc.bottom = y + h;
    UINT fmt = ((flags & LABEL_WORDBREAK) ? DT_WORDBREAK : DT_SINGLELINE) | ((flags >> 2) & 1);
    DrawTextA(hdc, text, -1, &rc, fmt);
    if (flags & LABEL_CURSOR)
        text[len] = 0;
    dst->ReleaseDC(hdc);
}

int Label::LButtonDown(int px, int py)
{
    if (!Inside(px, py))
        return 0;
    if (flags & LABEL_READONLY)
        return 2;
    PlayClickIfQuiet();
    return 1;
}

int Label::Key(char c)
{
    int len = (int)strlen(text);
    if (flags & LABEL_READONLY)
        return 2;
    dirty = 1;
    if (c == 8) {
        if (len > 0)
            text[len - 1] = 0;
        return 1;
    }
    if (c == 13) {
        if (onEnter != NULL)
            return onEnter(this);
        return 2;
    }
    if (len < maxLen - 1 && c >= 0x20 && c <= 0x7a) {
        text[len] = c;
        text[len + 1] = 0;
    }
    return 1;
}

// The layouts must match the original's (the field offsets are used in the comments and by
// code that was written against them).
#include <stddef.h>
static_assert(sizeof(Widget) == 0x25, "Widget");
static_assert(offsetof(Widget, target) == 0x21, "Widget::target");
static_assert(offsetof(Container, children) == 0x25 && offsetof(Container, animStart) == 0x49, "Container");
static_assert(sizeof(Container) == 0x4d && sizeof(Panel) == 0x4d, "Container size");
static_assert(offsetof(Dialog, modal) == 0x55 && sizeof(Dialog) == 0x5a, "Dialog");
static_assert(offsetof(Text, font) == 0x3d && sizeof(Text) == 0x41, "Text");
static_assert(offsetof(TextField, font) == 0x36 && sizeof(TextField) == 0x3e, "TextField");
static_assert(offsetof(Mover, duration) == 0x39 && sizeof(Mover) == 0x3d, "Mover");
static_assert(offsetof(Button, font) == 0x3d && sizeof(Button) == 0x41, "Button");
static_assert(sizeof(List) == 0x31 && sizeof(RectList) == 0x31 && sizeof(Slider) == 0x31, "lists");
static_assert(offsetof(ScrollList, lineH) == 0x35 && sizeof(ScrollList) == 0x41, "ScrollList");
static_assert(sizeof(ScrollBar) == 0x29, "ScrollBar");
static_assert(offsetof(Gauge, brush) == 0x2d && sizeof(Gauge) == 0x31, "Gauge");
static_assert(offsetof(Label, onEnter) == 0x41 && sizeof(Label) == 0x45, "Label (compat)");
