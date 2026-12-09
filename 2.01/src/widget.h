// widget.h - the widget class library of Blast Doors (original module 0x401a70-0x405bcf).
//
// The front end (entry screen, store, results, options and the network dialogs) is built from
// these classes. They are packed (#pragma pack(1)): fields sit at odd offsets such as +0x21.
// The virtual functions are declared in vtable order; the slot number is given with each.
//
// Coordinates are screen coordinates, except inside a Panel, whose children are positioned
// relative to the panel and draw onto the panel's own surface.
//
// Mouse and key handlers return 0 when the event is not theirs, 1 when they take it and want
// the following events (the parent "captures" them), 2 when they take it but need no more.
//
// Draw flags: 2 redraw even if not dirty, 4 this widget has the capture (text cursor),
// 8 draw the alternate image (ImageButton).

#ifndef WIDGET_H
#define WIDGET_H

#include "blast.h"

#pragma pack(push, 1)

class Container;

// The rectangle Sprite::GetRect returns.
struct WRect { int x, y, w, h; };

// The child list of a Container: a circular doubly linked list with a head node whose data is
// NULL. The head lives inside the Container.
struct WNode {
    void*  data;        // +0
    WNode* next;        // +4
    WNode* prev;        // +8

    void   InitHead(void);                                  // 0x401c50
    WNode() {}                                              // the head: see InitHead
    WNode(void* d);                                         // 0x401c60
    void   Unlink(void);                                    // 0x401c80  head: clears the list
    void   Append(void* d);                                 // 0x401ca0
    void   Remove(void* d);                                 // 0x401d10  first node with d
    void   Clear(void);                                     // 0x401d40
    WNode* Next(void);                                      // 0x401d70  NULL at the head
    WNode* Prev(void);                                      // 0x401d80  NULL at the head
};

// ---------------------------------------------------------------------------
// Widget, vtable 0x44c000 (0x25 bytes)

class Widget {
public:
    Container*           parent;    // +0x04
    int                  state;     // +0x08  0 hidden, 1 shown, 2 opening, 3 closing
    Sprite*              sprite;    // +0x0c  background image, may be NULL
    int                  x, y;      // +0x10
    int                  w, h;      // +0x18
    BYTE                 dirty;     // +0x20
    IDirectDrawSurface** target;    // +0x21  the surface the widget draws on (from the parent)

    Widget(Sprite* s);                                      // 0x401a70
    Widget(Sprite* s, int x, int y);                        // 0x401b00
    Widget(int x, int y, int w, int h);                     // 0x401ba0

    bool Inside(int px, int py) { return px >= x && py >= y && px < x + w && py < y + h; }

    virtual ~Widget();                                      // 0  0x404930 / 0x405800
    virtual int  Type(void) { return 0xe; }                 // 1  0x4025a0
    virtual void Detach(void);                              // 2  0x401bf0
    virtual void Clear(void) {}                             // 3  0x404900
    virtual void Destroy(void);                             // 4  0x401c20  detach and delete
    virtual void Reset(void) = 0;                           // 5
    virtual void Draw(IDirectDrawSurface* dst, BYTE flags) = 0; // 6
    virtual void Redraw(BYTE flags);                        // 7  0x403430
    virtual bool Contains(int px, int py) { return false; } // 8  0x410360
    virtual int  LButtonDown(int px, int py) { return 0; }  // 9  0x402790
    virtual int  LButtonUp(int px, int py) { return 2; }    // 10 0x4027a0
    virtual int  MouseMove(int px, int py) { return 2; }    // 11 0x4027a0
    virtual int  Key(char c) { return 0; }                  // 12 0x4027b0
};

// ---------------------------------------------------------------------------
// Container, vtable 0x44c038 (0x4d bytes)

typedef bool (*WidgetPollFn)(Container*);       // return true to force a redraw
typedef bool (*WidgetMouseFn)(int x, int y);    // relative to the container
typedef void (*WidgetDoneFn)(Container*);

class Container : public Widget {
public:
    WNode         children;     // +0x25
    Widget*       capture;      // +0x31  child that gets the mouse until it lets go
    WidgetPollFn  poll;         // +0x35
    WidgetMouseFn onDown;       // +0x39
    WidgetMouseFn onUp;         // +0x3d
    WidgetMouseFn onMove;       // +0x41
    WidgetDoneFn  onShown;      // +0x45  called once when a show/hide animation ends
    DWORD         animStart;    // +0x49

    Container(Sprite* s, WidgetPollFn poll);                                    // 0x401d90
    Container(Sprite* s, int x, int y, WidgetPollFn poll);                      // 0x401e00
    Container(Sprite* s, int x, int y, WidgetPollFn poll,
              WidgetMouseFn down, WidgetMouseFn up, WidgetMouseFn move);        // 0x401e80
    Container(int x, int y, int w, int h, WidgetPollFn poll);                   // 0x401f10
    Container(int x, int y, int w, int h, WidgetPollFn poll,
              WidgetMouseFn down, WidgetMouseFn up, WidgetMouseFn move);        // 0x401fb0
    Container(IDirectDrawSurface** target, int x, int y, int w, int h,
              WidgetPollFn poll);                                               // 0x402060

    void AddChild(Widget* c);                               // 0x402100
    void AddChild(Widget* c, int cx, int cy);               // 0x402130
    bool HasModalChild(void);                               // 0x402220
    void StartShowHide(WidgetDoneFn done);                  // 0x4022b0

    virtual ~Container();                                   // 0  0x402c40 / 0x402c60
    virtual int  Type(void) { return 0; }                   // 1  0x40d790
    virtual void Detach(void);                              // 2  0x4028d0
    virtual void Clear(void);                               // 3  0x402170
    virtual void Destroy(void);                             // 4  0x4021b0
    virtual void Reset(void);                               // 5  0x402270
    virtual void Draw(IDirectDrawSurface* dst, BYTE flags); // 6  0x402310
    virtual bool Contains(int px, int py);                  // 8  0x4025b0
    virtual int  LButtonDown(int px, int py);               // 9  0x402640
    virtual int  LButtonUp(int px, int py);                 // 10 0x402720
    virtual int  MouseMove(int px, int py);                 // 11 0x4027c0
    virtual int  Key(char c);                               // 12 0x402830
    virtual void OnShowHideStart(void);                     // 13 0x402c20
    virtual void OnShowHideEnd(void);                       // 14 0x402c30
    virtual void Animate(IDirectDrawSurface* dst);          // 15 0x402420  slide, 800 ms
};

// ---------------------------------------------------------------------------
// Dialog, vtable 0x44c4f8 (0x5a bytes). A container that can be dragged, brought to the
// front, run modally and closed after a timeout. The constructor and destructor are inline:
// they are expanded where dialogs are made (0x41c600-0x41eb00).

class Dialog : public Container {
public:
    int   dragX, dragY;     // +0x4d  mouse position of the last drag step
    bool  modal;            // +0x55
    int   timeout;          // +0x56  ms after which it closes itself; 0 never

    Dialog(Sprite* s, int x, int y, WidgetPollFn poll)
        : Container(s, x, y, poll) { modal = false; state = 0; timeout = 0; }

    void RunModal(void);                                    // 0x402900

    virtual int  Type(void) { return 1; }                   // 1  0x410350
    virtual void Draw(IDirectDrawSurface* dst, BYTE flags); // 6  0x402990
    virtual bool Contains(int px, int py) { return Inside(px, py); } // 8  0x41eca0
    virtual int  LButtonDown(int px, int py);               // 9  0x402cc0
    virtual int  MouseMove(int px, int py);                 // 11 0x402dd0
    virtual void OnShowHideStart(void) {}                   // 13 0x404900
    virtual void OnShowHideEnd(void) {}                     // 14 0x404900
    virtual void Animate(IDirectDrawSurface* dst);          // 15 0x4029d0  zoom, 500 ms
};

// ---------------------------------------------------------------------------
// Panel, vtable 0x44c578 (0x4d bytes). A container whose sprite is its own surface: the
// children draw onto it and the panel is blended onto the screen. Made at 0x42bdc5 and
// 0x433e55 with an inline constructor.

class Panel : public Container {
public:
    Panel(Sprite* s, int x, int y, WidgetPollFn poll) : Container(s, x, y, poll) {}

    void AddChild(Widget* c);                               // 0x404ba0

    virtual int  Type(void) { return 9; }                   // 1  0x42bdf0
    virtual void Draw(IDirectDrawSurface* dst, BYTE flags); // 6  0x404be0
    virtual int  LButtonDown(int px, int py);               // 9  0x404dc0
    virtual int  LButtonUp(int px, int py);                 // 10 0x404ea0
    virtual int  MouseMove(int px, int py);                 // 11 0x404f00
    virtual void OnShowHideEnd(void) {}                     // 14 0x404900
    virtual void Animate(IDirectDrawSurface* dst);          // 15 0x404cb0  fade, 600 ms
};

// ---------------------------------------------------------------------------
// Label, vtable 0x44c078 (0x45 bytes): text, optionally editable.

enum {
    LABEL_WORDBREAK = 0x01,     // several lines (else one line)
    LABEL_READONLY  = 0x02,
    LABEL_CENTRE    = 0x04,
    LABEL_OWNTEXT   = 0x08,     // text was allocated by SetTextCopy
    LABEL_CURSOR    = 0x80      // the blinking '*' is showing
};

class Label;
typedef int (*LabelEnterFn)(Label*);

class Label : public Widget {
public:
    char*        text;      // +0x25
    int          maxLen;    // +0x29  size of the text buffer
    int          flags;     // +0x2d  LABEL_*
    COLORREF     color;     // +0x31
    COLORREF     color2;    // +0x35  (set, never used)
    HFONT        font;      // +0x39
    DWORD        blink;     // +0x3d  cursor blink start
    LabelEnterFn onEnter;   // +0x41

    Label(Sprite* s, char* text, int maxLen, int flags);                    // 0x402ea0
    Label(Sprite* s, int x, int y, char* text, int maxLen, int flags);      // 0x402f50
    Label(int x, int y, int w, int h, char* text);                          // 0x402ff0

    void SetTextCopy(const char* s);                        // 0x4030e0
    void SetText(char* buf);                                // 0x403130
    void SetText(char* buf, int maxLen);                    // 0x403140

    virtual ~Label();                                       // 0  0x402f30 / 0x4030b0
    virtual int  Type(void);                                // 1  0x4030a0
    virtual void Reset(void) {}                             // 5  0x404900
    virtual void Draw(IDirectDrawSurface* dst, BYTE flags); // 6  0x403190
    virtual int  LButtonDown(int px, int py);               // 9  0x403310
    virtual int  LButtonUp(int px, int py);                 // 10 0x403370
    virtual int  MouseMove(int px, int py);                 // 11 0x403370
    virtual int  Key(char c);                               // 12 0x403380
};

// ---------------------------------------------------------------------------
// Mover, vtable 0x44c0b0 (0x3d bytes): a keyed sprite that glides to a target.

typedef void (*MoverDoneFn)(void);

class Mover : public Widget {
public:
    int         toX, toY;   // +0x25
    int         speed;      // +0x2d  pixels per second; < 1 jumps
    MoverDoneFn onDone;     // +0x31
    DWORD       start;      // +0x35
    DWORD       duration;   // +0x39  ms, 0 when still

    Mover(Sprite* s, int x, int y);                         // 0x403450
    Mover(Sprite* s, int speed);                            // 0x403490
    Mover(Sprite* s, int x, int y, int speed);              // 0x4034d0

    void MoveTo(int tx, int ty);                            // 0x403510
    void MoveTo(int tx, int ty, MoverDoneFn done);          // 0x403530

    virtual int  Type(void);                                // 1  0x403410
    virtual void Reset(void);                               // 5  0x403420
    virtual void Draw(IDirectDrawSurface* dst, BYTE flags); // 6  0x4035f0
};

// ---------------------------------------------------------------------------
// Button, vtable 0x44c0e8 (0x41 bytes)

enum {
    BUTTON_LEFT    = 0x01,      // text not centred
    BUTTON_OWNTEXT = 0x02,
    BUTTON_ONDOWN  = 0x04       // no sprite: an invisible hot spot that fires on the press
};
enum { BUTTON_UP = 2, BUTTON_DOWN = 3, BUTTON_DOWN_OUTSIDE = 4 };

class Button;
typedef void (*ButtonFn)(Button*);

class Button : public Widget {
public:
    Sprite*  pressed;   // +0x25  image while pressed; NULL: the normal one moved 1 pixel
    int      bstate;    // +0x29  BUTTON_UP/DOWN/DOWN_OUTSIDE
    int      flags;     // +0x2d  BUTTON_*
    COLORREF color;     // +0x31
    ButtonFn onClick;   // +0x35
    char*    text;      // +0x39
    HFONT    font;      // +0x3d

    Button(Sprite* s, ButtonFn fn);                                         // 0x403700
    Button(Sprite* s, int x, int y, ButtonFn fn);                           // 0x403770
    Button(int x, int y, int w, int h, ButtonFn fn);                        // 0x4037d0
    Button(Sprite* s, Sprite* pressed, int x, int y, ButtonFn fn);          // 0x403840

    void SetTextCopy(const char* s);                        // 0x4038e0
    void SetText(char* s);                                  // 0x403920

    virtual ~Button();                                      // 0  0x403750 / 0x4038b0
    virtual int  Type(void);                                // 1  0x4048d0
    virtual void Reset(void);                               // 5  0x4048e0
    virtual void Draw(IDirectDrawSurface* dst, BYTE flags); // 6  0x403950
    virtual int  LButtonDown(int px, int py);               // 9  0x403b50
    virtual int  LButtonUp(int px, int py);                 // 10 0x403bd0
    virtual int  MouseMove(int px, int py);                 // 11 0x403c50
    virtual int  Key(char c);                               // 12 0x404270
};

// ImageButton, vtable 0x44c200: a Button drawn with the colour-swapped image when pressed.
class ImageButton : public Button {
public:
    ImageButton(Sprite* s, int x, int y, ButtonFn fn);      // 0x404f90

    virtual ~ImageButton() {}                               // 0  0x404f60 / 0x404f80
    virtual int  Type(void);                                // 1  0x405a40
    virtual void Reset(void);                               // 5  0x405a50
    virtual void Draw(IDirectDrawSurface* dst, BYTE flags); // 6  0x404fc0
};

// ---------------------------------------------------------------------------
// Choice lists. selFn(-1) returns the selection; selFn(i) selects item i.

typedef int (*SelectFn)(int index);

// List, vtable 0x44c120 (0x31 bytes): a NULL-terminated array of widgets, one of which is
// selected; only the selected one is drawn.
class List : public Widget {
public:
    Widget** items;     // +0x25
    int      count;     // +0x29
    SelectFn select;    // +0x2d

    List(Sprite* s, int x, int y, Widget** items, SelectFn fn);              // 0x403cd0

    int  ItemAt(int px, int py);    // inline in the original (0x403da0, 0x403e80)

    virtual int  Type(void);                                // 1  0x4048f0
    virtual void Reset(void) {}                             // 5  0x404900
    virtual void Draw(IDirectDrawSurface* dst, BYTE flags); // 6  0x403d20
    virtual int  LButtonDown(int px, int py);               // 9  0x403da0
    virtual int  LButtonUp(int px, int py);                 // 10 0x4041b0
    virtual int  MouseMove(int px, int py);                 // 11 0x403e80
    virtual int  Key(char c);                               // 12 0x404270
};

// ImageList, vtable 0x44c238: a List whose selected item is drawn with flag 8.
class ImageList : public List {
public:
    ImageList(Sprite* s, int x, int y, Widget** items, SelectFn fn);         // 0x405070

    virtual int  Type(void);                                // 1  0x405a60
    virtual void Draw(IDirectDrawSurface* dst, BYTE flags); // 6  0x4050a0
};

// RectList, vtable 0x44c158 (0x31 bytes): the items are rectangles on the background; the
// selected one gets an orange frame.
class RectList : public Widget {
public:
    WRect**  items;     // +0x25
    int      count;     // +0x29
    SelectFn select;    // +0x2d

    RectList(Sprite* s, int x, int y, WRect** items, SelectFn fn);           // 0x403f30

    int  ItemAt(int px, int py);    // inline in the original

    virtual int  Type(void);                                // 1  0x404910
    virtual void Reset(void) {}                             // 5  0x404900
    virtual void Draw(IDirectDrawSurface* dst, BYTE flags); // 6  0x403fe0
    virtual int  LButtonDown(int px, int py);               // 9  0x4040f0
    virtual int  LButtonUp(int px, int py);                 // 10 0x4041b0
    virtual int  MouseMove(int px, int py);                 // 11 0x4041c0
    virtual int  Key(char c);                               // 12 0x404270
};

// ScrollList, vtable 0x44c190 (0x39 bytes): lines of text with a scroll bar on the right.
// textFn(-1, buf) returns the number of lines; textFn(i, buf) writes line i to buf (80 bytes).
typedef int (*ListTextFn)(int index, char* buf);

class ScrollList : public Widget {
public:
    int        top;         // +0x25  first line shown
    ListTextFn text;        // +0x29
    SelectFn   select;      // +0x2d
    HFONT      font;        // +0x31
    int        lineH;       // +0x35

    ScrollList(Sprite* s, int x, int y, ListTextFn text, SelectFn fn);       // 0x404280
    // The base part of ScrollBox's constructor (expanded inline at 0x405120).
    ScrollList(int x, int y, int w, int h, ListTextFn text, SelectFn fn);

    virtual int  Type(void);                                // 1  0x404920
    virtual void Reset(void) {}                             // 5  0x404900
    virtual void Draw(IDirectDrawSurface* dst, BYTE flags); // 6  0x4042d0
    virtual int  LButtonDown(int px, int py);               // 9  0x4047a0
    virtual int  LButtonUp(int px, int py);                 // 10 0x4041b0
    virtual int  MouseMove(int px, int py);                 // 11 0x405760  drag the thumb
    virtual int  Key(char c);                               // 12 0x404270
};

// ScrollBox, vtable 0x44c270: a ScrollList on a white box instead of a sprite.
class ScrollBox : public ScrollList {
public:
    ScrollBox(int x, int y, int w, int h, ListTextFn text, SelectFn fn);     // 0x405120

    virtual void Draw(IDirectDrawSurface* dst, BYTE flags); // 6  0x405170
    virtual int  LButtonDown(int px, int py);               // 9  0x405630
};

// Slider, vtable 0x44c1c8 (0x31 bytes): a knob on a track; horizontal if wider than high.
// fn(-1) returns the value 0..max-1, fn(v) sets it and returns the value it took.
class Slider : public Widget {
public:
    Sprite*  knob;      // +0x25
    int      max;       // +0x29  number of positions
    SelectFn fn;        // +0x2d

    Slider(Sprite* s, int x, int y, Sprite* knob, SelectFn fn, int max);     // 0x404950

    virtual int  Type(void);                                // 1  0x404990
    virtual void Reset(void) {}                             // 5  0x404900
    virtual void Draw(IDirectDrawSurface* dst, BYTE flags); // 6  0x4049a0
    virtual int  LButtonDown(int px, int py);               // 9  0x404a50
    virtual int  LButtonUp(int px, int py);                 // 10 0x4041b0
    virtual int  MouseMove(int px, int py);                 // 11 0x404af0
    virtual int  Key(char c);                               // 12 0x404270
};

// Gauge, vtable 0x44c2a8 (0x31 bytes): a filled bar; horizontal if wider than high.
class Gauge : public Widget {
public:
    int      max;       // +0x25
    SelectFn fn;        // +0x29
    HBRUSH   brush;     // +0x2d  fill colour; NULL: empty

    Gauge(int x, int y, int w, int h, SelectFn fn, int max);                 // 0x4057c0

    virtual int  Type(void);                                // 1  0x405a70
    virtual void Reset(void) {}                             // 5  0x404900
    virtual void Draw(IDirectDrawSurface* dst, BYTE flags); // 6  0x405810
    virtual int  LButtonDown(int px, int py);               // 9  0x405930
    virtual int  LButtonUp(int px, int py);                 // 10 0x4041b0
    virtual int  MouseMove(int px, int py);                 // 11 0x4059d0
    virtual int  Key(char c);                               // 12 0x404270
};

#pragma pack(pop)

// Colours of the palette module that the widgets use.
extern COLORREF g_crBlack;      // 0x453da0
extern COLORREF g_crWhite;      // 0x453da4

#endif
