// widget.cpp - the widget class library and GDI text helpers (original 0x401a70-0x405bcf).
// The classes are described in widget.h.

#include <stdlib.h>
#include <string.h>
#include "widget.h"
#include "sound.h"

// 0x401a70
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

// 0x401b00  the size comes from the sprite, the position from the arguments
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

// 0x401ba0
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

// 0x401bf0
void Widget::Detach(void)
{
    Container* p = parent;
    if (p != NULL) {
        p->children.Remove(this);
        if (p->capture == this)
            p->capture = NULL;
    }
}

// 0x401c20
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

// 0x401c50
void WNode::InitHead(void)
{
    data = NULL;
    prev = this;
    next = this;
}

// 0x401c60
WNode::WNode(void* d)
{
    data = d;
    prev = this;
    next = this;
}

// 0x401c80  on the head node this empties the whole list
void WNode::Unlink(void)
{
    if (data == NULL) {
        Clear();
        return;
    }
    next->prev = prev;
    prev->next = next;
}

// 0x401ca0  at the end, which is drawn last and hit-tested first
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

// 0x401d10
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

// 0x401d40
void WNode::Clear(void)
{
    WNode* n = next;
    while (n != this) {
        n->Unlink();
        delete n;
        n = next;
    }
}

// 0x401d70
WNode* WNode::Next(void)
{
    return next->data != NULL ? next : NULL;
}

// 0x401d80
WNode* WNode::Prev(void)
{
    return prev->data != NULL ? prev : NULL;
}

// ---------------------------------------------------------------------------
// Container

// 0x401d90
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

// 0x401e00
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

// 0x401e80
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

// 0x401f10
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

// 0x401fb0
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

// 0x402060  a top-level container: it is given the surface to draw on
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

// 0x402100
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

// 0x402130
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

// 0x402170  forgets the children without deleting them (or telling them)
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

// 0x4021b0  deletes the children, then itself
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

// 0x402220  is a modal dialog open in this container?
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

// 0x402270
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

// 0x4022b0  shows a hidden container or hides a shown one, with its animation. Containers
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

// 0x402310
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

// 0x4023f0
WRect Sprite::GetRect(void)
{
    WRect r;
    r.x = x;
    r.y = y;
    r.w = w;
    r.h = h;
    return r;
}

// 0x402420  the background grows from the top or left edge (along its shorter side) when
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

// 0x4025b0  true if a child contains the point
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

// 0x402640  the children are asked from the top down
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

// 0x402720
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

// 0x4027c0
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

// 0x402830  the captured child first, then the children from the top down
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

// 0x4028d0
void Container::Detach(void)
{
    Container* p = parent;
    if (p != NULL) {
        p->children.Remove(this);
        if (p->capture == this)
            p->capture = NULL;
    }
}

// ---------------------------------------------------------------------------
// Dialog

// 0x402900  shows the dialog and pumps messages until it has closed, then deletes it.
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

// 0x402990
void Dialog::Draw(IDirectDrawSurface* dst, BYTE flags)
{
    if (state == 1 && timeout > 0 && (DWORD)(animStart + timeout) < GetTickCount())
        StartShowHide(NULL);
    Container::Draw(dst, flags);
}

// 0x4029d0  the background zooms out from (or into) its centre. A dialog that is not modal
// deletes itself once it has closed.
void Dialog::Animate(IDirectDrawSurface* dst)
{
    WRect r = { 0, 0, 0, 0 };   // 0x402c00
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

// 0x402c20
void Container::OnShowHideStart(void)
{
    PlayTech9IfQuiet();
}

// 0x402c30
void Container::OnShowHideEnd(void)
{
    PlayClickIfQuiet();
}

// 0x402c40 (scalar deleting) / 0x402c60
Container::~Container()
{
    Clear();
    children.Unlink();
}

// 0x402cc0  a click brings the dialog to the front; one that no child takes starts a drag.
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

// 0x402dd0  with no captured child, the mouse drags the dialog and its children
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
// Label

// 0x402ea0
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

// 0x402f30 (scalar deleting) / 0x4030b0
Label::~Label()
{
    if ((flags & LABEL_OWNTEXT) && text != NULL)
        free(text);
}

// 0x402f50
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

// 0x402ff0  read-only text in several lines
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

// 0x4030a0
int Label::Type(void)
{
    return 3;
}

// 0x4030e0  QUIRK: the copy is exactly as long as the text, so an editable label made this
// way has no room to type in, and its cursor ('*' and a 0) is written past the end.
void Label::SetTextCopy(const char* s)
{
    if ((flags & LABEL_OWNTEXT) && text != NULL) {
        free(text);
        text = NULL;
    }
#ifdef BD_ORIGINAL
    text = StrDup(s);
#else
    // WIN11: two spare bytes for the cursor, which would otherwise corrupt the heap
    text = NULL;
    if (s != NULL) {
        text = (char*)malloc(strlen(s) + 3);
        if (text != NULL)
            strcpy(text, s);
    }
#endif
    maxLen = (int)strlen(s);
    flags |= LABEL_OWNTEXT;
}

// 0x403130
void Label::SetText(char* buf)
{
    SetText(buf, 0);
}

// 0x403140  also makes the label editable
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

// 0x403190  an editable label with the capture shows a '*' cursor that blinks every 500 ms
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

// 0x403310
int Label::LButtonDown(int px, int py)
{
    if (!Inside(px, py))
        return 0;
    if (flags & LABEL_READONLY)
        return 2;
    PlayClickIfQuiet();
    return 1;
}

// 0x403370  (slots 10 and 11)
int Label::LButtonUp(int px, int py)
{
    return 1;
}

int Label::MouseMove(int px, int py)
{
    return 1;
}

// 0x403380  backspace, Enter (onEnter), or a character from ' ' to 'z'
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

// ---------------------------------------------------------------------------
// Mover

// 0x403410
int Mover::Type(void)
{
    return 2;
}

// 0x403420
void Mover::Reset(void)
{
    dirty = 1;
}

// 0x403430  draws on the surface it was given
void Widget::Redraw(BYTE flags)
{
    Draw(*target, flags);
}

// 0x403450
Mover::Mover(Sprite* s, int x_, int y_) : Widget(s, x_, y_)
{
    onDone = NULL;
    speed = 0;
    toX = x;
    duration = 0;
    toY = y;
}

// 0x403490
Mover::Mover(Sprite* s, int sp) : Widget(s)
{
    onDone = NULL;
    speed = sp;
    toX = x;
    duration = 0;
    toY = y;
}

// 0x4034d0
Mover::Mover(Sprite* s, int x_, int y_, int sp) : Widget(s, x_, y_)
{
    onDone = NULL;
    speed = sp;
    toX = x;
    duration = 0;
    toY = y;
}

// 0x403510
void Mover::MoveTo(int tx, int ty)
{
    MoveTo(tx, ty, NULL);
}

// 0x403530  a move under way is stopped where it has got to, and the new one starts there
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

// 0x4035f0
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

// ---------------------------------------------------------------------------
// Button

// 0x403700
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

// 0x403750 (scalar deleting) / 0x4038b0
Button::~Button()
{
    if ((flags & BUTTON_OWNTEXT) && text != NULL)
        free(text);
}

// 0x403770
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

// 0x4037d0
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

// 0x403840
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

// 0x4038e0
void Button::SetTextCopy(const char* s)
{
    if ((flags & BUTTON_OWNTEXT) && text != NULL)
        free(text);
    text = StrDup(s);
    flags |= BUTTON_OWNTEXT;
}

// 0x403920
void Button::SetText(char* s)
{
    if (flags & BUTTON_OWNTEXT) {
        if (text != NULL)
            free(text);
        flags ^= BUTTON_OWNTEXT;
    }
    text = s;
}

// 0x403950  the text is centred in the button (less 5 pixels each side) and moves with it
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

// 0x403b50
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

// 0x403bd0  fires when released over the button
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

// 0x403c50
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
// List

// 0x403cd0
List::List(Sprite* s, int x_, int y_, Widget** it, SelectFn fn) : Widget(s, x_, y_)
{
    items = it;
    select = fn;
    count = 0;
    if (it != NULL)
        while (it[count] != NULL)
            count++;
}

// 0x403d20  the background, then the selected item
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

// 0x403da0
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

// 0x403e80  dragging over the items selects them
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

// ---------------------------------------------------------------------------
// RectList

// 0x403f30
RectList::RectList(Sprite* s, int x_, int y_, WRect** it, SelectFn fn) : Widget(s, x_, y_)
{
    items = it;
    select = fn;
    count = 0;
    if (it != NULL)
        while (it[count] != NULL)
            count++;
}

// 0x403f80 / 0x403f90 and 0x403fb0 / 0x403fc0  static initialisers: the two frame colours
static HBRUSH s_hbrFrameOuter = CreateSolidBrush(RGB(0xff, 0xbc, 0x00));  // 0x4593a0
static HBRUSH s_hbrFrameInner = CreateSolidBrush(RGB(0xf8, 0x7c, 0x00));  // 0x4593a4

// 0x403fe0  QUIRK: no check for "nothing selected": select(-1) returning -1 reads items[-1].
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

// 0x4040f0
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

// 0x4041b0  (slot 10 of the lists, slider and gauge)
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

int Slider::LButtonUp(int px, int py)
{
    return 2;
}

int Gauge::LButtonUp(int px, int py)
{
    return 2;
}

// 0x4041c0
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

// 0x404270  (slot 12 of the buttons, lists, slider and gauge)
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

int Slider::Key(char c)
{
    return 1;
}

int Gauge::Key(char c)
{
    return 1;
}

// ---------------------------------------------------------------------------
// ScrollList

// 0x404280
ScrollList::ScrollList(Sprite* s, int x_, int y_, ListTextFn t, SelectFn fn) : Widget(s, x_, y_)
{
    top = 0;
    text = t;
    select = fn;
    lineH = 15;
    font = g_hfFixedsys9;
}

ScrollList::ScrollList(int x_, int y_, int w_, int h_, ListTextFn t, SelectFn fn)
    : Widget(x_, y_, w_, h_)
{
    top = 0;
    text = t;
    select = fn;
    lineH = 15;
    font = g_hfFixedsys9;
}

// The scroll bar of the two scroll lists: a line down the right, up and down arrows in
// 16-pixel boxes at its ends, and a round thumb between them. Expanded twice in the original.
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

// The lines of the two scroll lists, the selected one white on black.
static void DrawScrollLines(HDC hdc, ListTextFn text, int top, int count, int visible, int sel,
                            int lineH, int x, int y, int w)
{
    char buf[80];
    RECT rc;
    SetTextColor(hdc, g_crBlack);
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
        FillRect(hdc, &rc, g_hbrBlack);
        SetTextColor(hdc, g_crWhite);
        text(top + row, buf);
        DrawTextA(hdc, buf, -1, &rc, 0);
    }
}

// 0x4042d0  QUIRK: the sprite is stretched onto the surface while its DC is held. QUIRK: a
// selection past the end is meant to be re-read, but the result is thrown away.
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
    SelectObject(hdc, g_hfFixedsys9);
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
    DrawScrollLines(hdc, text, top, count, visible, sel, lineH, x, y, w);
    dst->ReleaseDC(hdc);
}

// 0x4047a0  the arrows scroll by a line, a click on the bar jumps there (and captures the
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

// ---------------------------------------------------------------------------
// Types, and the empty function

// 0x4048d0
int Button::Type(void)
{
    return 4;
}

// 0x4048e0
void Button::Reset(void)
{
    bstate = BUTTON_UP;
    dirty = 1;
}

// 0x4048f0
int List::Type(void)
{
    return 5;
}

// 0x404900 is the empty function (Trace in crt.cpp; the empty virtuals in widget.h)

// 0x404910
int RectList::Type(void)
{
    return 7;
}

// 0x404920
int ScrollList::Type(void)
{
    return 0xc;
}

// 0x404930 (scalar deleting) / 0x405800
Widget::~Widget()
{
}

// ---------------------------------------------------------------------------
// Slider

// 0x404950
Slider::Slider(Sprite* s, int x_, int y_, Sprite* k, SelectFn f, int m) : Widget(s, x_, y_)
{
    knob = k;
    max = m;
    fn = f;
}

// 0x404990
int Slider::Type(void)
{
    return 6;
}

// 0x4049a0  the knob sits in the middle of its step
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

// 0x404a50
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

// 0x404af0  clicks quietly when the value changes; quieter still for fine sliders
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

// ---------------------------------------------------------------------------
// Panel

// 0x404ba0  QUIRK: the child is put in the list twice, so it is drawn and asked about the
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

// 0x404be0  the children draw onto the panel's surface, which is then blended onto dst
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

// 0x404cb0  the panel is blended in from the bottom up, and out from the top down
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

// 0x404dc0  as Container::LButtonDown, but the children get panel coordinates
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

// 0x404ea0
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

// 0x404f00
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
// ImageButton, ImageList

// 0x404f90
ImageButton::ImageButton(Sprite* s, int x_, int y_, ButtonFn fn) : Button(s, x_, y_, fn)
{
}

// 0x404fc0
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

// 0x405070
ImageList::ImageList(Sprite* s, int x_, int y_, Widget** it, SelectFn fn)
    : List(s, x_, y_, it, fn)
{
}

// 0x4050a0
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

// ---------------------------------------------------------------------------
// ScrollBox

// 0x405120
ScrollBox::ScrollBox(int x_, int y_, int w_, int h_, ListTextFn t, SelectFn fn)
    : ScrollList(x_, y_, w_, h_, t, fn)
{
}

// 0x405170  as ScrollList::Draw, on a white box in the list's own font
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
    DrawScrollLines(hdc, text, top, count, visible, sel, lineH, x, y, w);
    dst->ReleaseDC(hdc);
}

// 0x405630  as ScrollList::LButtonDown, except that a click on a line redraws even when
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
            top = (ry - 16) * (maxTop + 1) / (h - 32);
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

// 0x405760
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
// Gauge

// 0x4057c0
Gauge::Gauge(int x_, int y_, int w_, int h_, SelectFn f, int m) : Widget(x_, y_, w_, h_)
{
    max = m;
    fn = f;
    brush = NULL;
}

// 0x405810  dark green, filled with the brush to the middle of the value's step (from the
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

// 0x405930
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

// 0x4059d0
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

// 0x405a40
int ImageButton::Type(void)
{
    return 10;
}

// 0x405a50
void ImageButton::Reset(void)
{
    bstate = BUTTON_UP;
}

// 0x405a60
int ImageList::Type(void)
{
    return 0xb;
}

// 0x405a70
int Gauge::Type(void)
{
    return 0xd;
}

// ---------------------------------------------------------------------------
// GDI text helpers

// 0x405a80  shadowed DrawText: black one pixel down-right, then the colour one pixel up-left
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

// 0x405b30  shadowed TextOut: black at (x+1, y+1), then the colour at (x, y)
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

// 0x405ba0
void DrawPlainText(HDC hdc, int x, int y, LPCSTR text)
{
    TextOutA(hdc, x, y, text, (int)strlen(text));
}

// The layouts must match the original's (the field offsets are used in the comments and by
// code that was written against them).
#include <stddef.h>
static_assert(sizeof(Widget) == 0x25, "Widget");
static_assert(offsetof(Widget, target) == 0x21, "Widget::target");
static_assert(offsetof(Container, children) == 0x25 && offsetof(Container, animStart) == 0x49, "Container");
static_assert(sizeof(Container) == 0x4d && sizeof(Panel) == 0x4d, "Container size");
static_assert(offsetof(Dialog, modal) == 0x55 && sizeof(Dialog) == 0x5a, "Dialog");
static_assert(offsetof(Label, onEnter) == 0x41 && sizeof(Label) == 0x45, "Label");
static_assert(offsetof(Mover, duration) == 0x39 && sizeof(Mover) == 0x3d, "Mover");
static_assert(offsetof(Button, font) == 0x3d && sizeof(Button) == 0x41, "Button");
static_assert(sizeof(List) == 0x31 && sizeof(RectList) == 0x31 && sizeof(Slider) == 0x31, "lists");
static_assert(offsetof(ScrollList, lineH) == 0x35 && sizeof(ScrollList) == 0x39, "ScrollList");
static_assert(offsetof(Gauge, brush) == 0x2d && sizeof(Gauge) == 0x31, "Gauge");
