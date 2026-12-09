// widget.h - the widget class library of Blast Doors (original module 0x401000-0x40563f).
//
// The front end (entry screen, store, results, options and the network dialogs) is built from
// these classes. They are packed (#pragma pack(1)): fields sit at odd offsets such as +0x21.
// The virtual functions are declared in vtable order; the slot number is given with each.
//
// 2.03 rebuilt the library: the editable/read-only Label of 2.01 became two classes, Text
// (FText: read-only, word-wrapped, clipped, scrollable) and TextField (FTextField: editable),
// there is a stand-alone ScrollBar (FScrollbar), ScrollList got its own colours, and the
// Type() numbers were renumbered to index a table of class names at 0x452350:
//   0 FPanel (Container)   1 FDialog (Dialog)      2 FImage (Mover)      3 FText (Text)
//   4 FTextField           5 FButton (Button)      6 FButtonGroup (List) 7 FSlider (Slider)
//   8 FSelect (RectList)   9 FList (unused)        10 FScrollbar         11 GPanel (Panel)
//   12 GButton (ImageButton) 13 GButtonGroup (ImageList) 14 GList (ScrollList, ScrollBox)
//   15 GSlider (Gauge)     16 UNKNOWN (Widget)
// Nothing in 2.03 reads the name table (a debug leftover).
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

    void   InitHead(void);                                  // 0x405110
    WNode() {}                                              // the head: see InitHead
    WNode(void* d);                                         // 0x405120
    void   Unlink(void);                                    // 0x405140  head: clears the list
    void   Append(void* d);                                 // 0x405160
    void   Remove(void* d);                                 // 0x4051d0  first node with d
    void   Clear(void);                                     // 0x405200
    WNode* Next(void);                                      // 0x405230  NULL at the head
    WNode* Prev(void);                                      // 0x405240  NULL at the head
};

// ---------------------------------------------------------------------------
// Widget, vtable 0x44d038 (0x25 bytes)

class Widget {
public:
    Container*           parent;    // +0x04
    int                  state;     // +0x08  0 hidden, 1 shown, 2 opening, 3 closing
    Sprite*              sprite;    // +0x0c  background image, may be NULL
    int                  x, y;      // +0x10
    int                  w, h;      // +0x18
    BYTE                 dirty;     // +0x20
    IDirectDrawSurface** target;    // +0x21  the surface the widget draws on (from the parent)

    Widget(Sprite* s);                                      // 0x404f30
    Widget(Sprite* s, int x, int y);                        // 0x404fc0
    Widget(int x, int y, int w, int h);                     // 0x405060

    bool Inside(int px, int py) { return px >= x && py >= y && px < x + w && py < y + h; }

    virtual ~Widget();                                      // 0  0x402a90 / 0x4034e0
    virtual int  Type(void);                                // 1  0x4015d0  16 UNKNOWN
    virtual void Detach(void);                              // 2  0x4050b0
    virtual void Clear(void) {}                             // 3  0x403e90
    virtual void Destroy(void);                             // 4  0x4050e0  detach and delete
    virtual void Reset(void) = 0;                           // 5
    virtual void Draw(IDirectDrawSurface* dst, BYTE flags) = 0; // 6
    virtual void Redraw(BYTE flags);                        // 7  0x401b80
    virtual bool Contains(int px, int py);                  // 8  0x4015e0
    virtual int  LButtonDown(int px, int py);               // 9  0x4015f0
    virtual int  LButtonUp(int px, int py);                 // 10 0x401600
    virtual int  MouseMove(int px, int py);                 // 11 0x401600
    virtual int  Key(char c);                               // 12 0x401610
};

// ---------------------------------------------------------------------------
// Container (FPanel), vtable 0x44d310 (0x4d bytes)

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

    Container(Sprite* s, WidgetPollFn poll);                                    // 0x4043a0
    Container(Sprite* s, int x, int y, WidgetPollFn poll);                      // 0x404410
    Container(Sprite* s, int x, int y, WidgetPollFn poll,
              WidgetMouseFn down, WidgetMouseFn up, WidgetMouseFn move);        // 0x404490
    Container(int x, int y, int w, int h, WidgetPollFn poll);                   // 0x404520
    Container(int x, int y, int w, int h, WidgetPollFn poll,
              WidgetMouseFn down, WidgetMouseFn up, WidgetMouseFn move);        // 0x4045c0
    Container(IDirectDrawSurface** target, int x, int y, int w, int h,
              WidgetPollFn poll);                                               // 0x404670

    void AddChild(Widget* c);                               // 0x404710
    void AddChild(Widget* c, int cx, int cy);               // 0x404740
    bool HasModalChild(void);                               // 0x404830
    void StartShowHide(WidgetDoneFn done);                  // 0x4048c0

    virtual ~Container();                                   // 0  0x404eb0 / 0x404ed0
    virtual int  Type(void) { return 0; }                   // 1  0x40de60  (shared code)
    virtual void Detach(void);                              // 2  0x404e70
    virtual void Clear(void);                               // 3  0x404780
    virtual void Destroy(void);                             // 4  0x4047c0
    virtual void Reset(void);                               // 5  0x404880
    virtual void Draw(IDirectDrawSurface* dst, BYTE flags); // 6  0x404920
    virtual bool Contains(int px, int py);                  // 8  0x404b80
    virtual int  LButtonDown(int px, int py);               // 9  0x404c10
    virtual int  LButtonUp(int px, int py);                 // 10 0x404cf0
    virtual int  MouseMove(int px, int py);                 // 11 0x404d60
    virtual int  Key(char c);                               // 12 0x404dd0
    virtual void OnShowHideStart(void);                     // 13 0x42dc20
    virtual void OnShowHideEnd(void);                       // 14 0x404ea0
    virtual void Animate(IDirectDrawSurface* dst);          // 15 0x404a00  slide, 800 ms
};

// ---------------------------------------------------------------------------
// Dialog (FDialog), vtable 0x44d568 (0x5a bytes). A container that can be dragged, brought to
// the front, run modally and closed after a timeout. The constructor and destructor are
// inline: they are expanded where dialogs are made (0x41cda0-0x41f2d2).

class Dialog : public Container {
public:
    int   dragX, dragY;     // +0x4d  mouse position of the last drag step
    bool  modal;            // +0x55
    int   timeout;          // +0x56  ms after which it closes itself; 0 never

    Dialog(Sprite* s, int x, int y, WidgetPollFn poll)
        : Container(s, x, y, poll) { modal = false; state = 0; timeout = 0; }

    void RunModal(void);                                    // 0x403ea0

    virtual int  Type(void) { return 1; }                   // 1  0x410ad0
    virtual void Draw(IDirectDrawSurface* dst, BYTE flags); // 6  0x403f30
    virtual bool Contains(int px, int py) { return Inside(px, py); } // 8  0x41f470
    virtual int  LButtonDown(int px, int py);               // 9  0x4041a0
    virtual int  MouseMove(int px, int py);                 // 11 0x4042b0
    virtual void OnShowHideStart(void) {}                   // 13 0x403e90
    virtual void OnShowHideEnd(void) {}                     // 14 0x403e90
    virtual void Animate(IDirectDrawSurface* dst);          // 15 0x403f70  zoom, 500 ms
};

// ---------------------------------------------------------------------------
// Panel (GPanel), vtable 0x44d5e8 (0x4d bytes). A container whose sprite is its own surface:
// the children draw onto it and the panel is blended onto the screen. Made with an inline
// constructor (destructor 0x42dc30).

class Panel : public Container {
public:
    Panel(Sprite* s, int x, int y, WidgetPollFn poll) : Container(s, x, y, poll) {}

    void AddChild(Widget* c);                               // 0x405280

    virtual int  Type(void) { return 0xb; }                 // 1  0x42dc10
    virtual void Draw(IDirectDrawSurface* dst, BYTE flags); // 6  0x4052c0
    virtual int  LButtonDown(int px, int py);               // 9  0x4054a0
    virtual int  LButtonUp(int px, int py);                 // 10 0x405580
    virtual int  MouseMove(int px, int py);                 // 11 0x4055e0
    virtual void OnShowHideEnd(void) {}                     // 14 0x403e90
    virtual void Animate(IDirectDrawSurface* dst);          // 15 0x405390  fade, 600 ms
};

// ---------------------------------------------------------------------------
// Text (FText), vtable 0x44d1c0 (0x41 bytes): read-only text, word-wrapped and clipped to
// its rectangle, which can be scrolled up by scrollY pixels. New in 2.03 (2.01: a Label
// with LABEL_READONLY).

enum {
    TEXT_CENTRE  = 0x01,        // DT_CENTER
    TEXT_OWNTEXT = 0x02         // text was allocated by SetTextCopy
};

class Text : public Widget {
public:
    char*    text;      // +0x25
    COLORREF color;     // +0x29
    COLORREF color2;    // +0x2d  (set, never used)
    int      textH;     // +0x31  height of the whole text at the last draw (DrawText's result)
    int      scrollY;   // +0x35  pixels the text is moved up; not set by the constructors
    int      flags;     // +0x39  TEXT_*
    HFONT    font;      // +0x3d

    Text(Sprite* s, char* text);                                            // 0x402d10
    Text(Sprite* s, int x, int y, char* text);                              // 0x402d80
    Text(int x, int y, int w, int h, char* text);                           // 0x402dd0

    void SetText(char* s);                                  // 0x402e60
    void SetTextCopy(const char* s);                        // 0x402e90
    void SetStyle(HFONT font, COLORREF color, COLORREF color2, int flags);  // 0x402ed0  font 0: kept

    virtual ~Text();                                        // 0  0x402d60 / 0x402e30
    virtual int  Type(void) { return 3; }                   // 1  0x410ae0  (shared code)
    virtual void Reset(void) {}                             // 5  0x403e90
    virtual void Draw(IDirectDrawSurface* dst, BYTE flags); // 6  0x402f00
    virtual int  LButtonDown(int px, int py);               // 9  0x403020
    virtual int  LButtonUp(int px, int py);                 // 10 0x403320
    virtual int  MouseMove(int px, int py);                 // 11 0x403320
    virtual int  Key(char c);                               // 12 0x403070
};

// ---------------------------------------------------------------------------
// TextField (FTextField), vtable 0x44d1f8 (0x3e bytes): an editable line (or lines) of text
// in a caller's buffer. New in 2.03 (2.01: a Label without LABEL_READONLY).

class TextField;
typedef int (*TextEnterFn)(TextField*);

class TextField : public Widget {
public:
    char*       text;       // +0x25  the caller's buffer
    int         maxLen;     // +0x29  its size
    COLORREF    color;      // +0x2d
    COLORREF    color2;     // +0x31  (set, never used)
    BYTE        multiline;  // +0x35  DT_WORDBREAK instead of DT_SINGLELINE
    HFONT       font;       // +0x36
    TextEnterFn onEnter;    // +0x3a

    TextField(Sprite* s, char* buf, int maxLen);                            // 0x403080
    TextField(Sprite* s, int x, int y, char* buf, int maxLen);              // 0x4030f0

    void SetStyle(HFONT font, COLORREF color, COLORREF color2, BYTE multiline,
                  TextEnterFn onEnter);                     // 0x403160  font/onEnter 0: kept

    virtual ~TextField() {}                                 // 0  0x4030d0 / 0x403150
    virtual int  Type(void) { return 4; }                   // 1  0x410b10  (shared code)
    virtual void Reset(void) {}                             // 5  0x403e90
    virtual void Draw(IDirectDrawSurface* dst, BYTE flags); // 6  0x403190
    virtual int  LButtonDown(int px, int py);               // 9  0x4032d0
    virtual int  LButtonUp(int px, int py);                 // 10 0x403320
    virtual int  MouseMove(int px, int py);                 // 11 0x403320
    virtual int  Key(char c);                               // 12 0x403330
};

// ---------------------------------------------------------------------------
// Mover (FImage), vtable 0x44d0a8 (0x3d bytes): a keyed sprite that glides to a target.

typedef void (*MoverDoneFn)(void);

class Mover : public Widget {
public:
    int         toX, toY;   // +0x25
    int         speed;      // +0x2d  pixels per second; < 1 jumps
    MoverDoneFn onDone;     // +0x31
    DWORD       start;      // +0x35
    DWORD       duration;   // +0x39  ms, 0 when still

    Mover(Sprite* s, int x, int y);                         // 0x4018b0
    Mover(Sprite* s, int speed);                            // 0x4018f0
    Mover(Sprite* s, int x, int y, int speed);              // 0x401930

    void MoveTo(int tx, int ty);                            // 0x401970
    void MoveTo(int tx, int ty, MoverDoneFn done);          // 0x401990

    virtual int  Type(void);                                // 1  0x401b60
    virtual void Reset(void);                               // 5  0x401b70
    virtual void Draw(IDirectDrawSurface* dst, BYTE flags); // 6  0x401a50
};

// ---------------------------------------------------------------------------
// Button (FButton), vtable 0x44d000 (0x41 bytes)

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

    Button(Sprite* s, ButtonFn fn);                                         // 0x401000
    Button(Sprite* s, int x, int y, ButtonFn fn);                           // 0x401070
    Button(int x, int y, int w, int h, ButtonFn fn);                        // 0x4010d0
    Button(Sprite* s, Sprite* pressed, int x, int y, ButtonFn fn);          // 0x401140

    void SetTextCopy(const char* s);                        // 0x4011e0
    void SetText(char* s);                                  // 0x401220

    virtual ~Button();                                      // 0  0x401050 / 0x4011b0
    virtual int  Type(void);                                // 1  0x401620
    virtual void Reset(void);                               // 5  0x401630
    virtual void Draw(IDirectDrawSurface* dst, BYTE flags); // 6  0x401250
    virtual int  LButtonDown(int px, int py);               // 9  0x401450
    virtual int  LButtonUp(int px, int py);                 // 10 0x4014d0
    virtual int  MouseMove(int px, int py);                 // 11 0x401550
    virtual int  Key(char c);                               // 12 0x403e70
};

// ImageButton (GButton), vtable 0x44d230: a Button drawn with the colour-swapped image when
// pressed.
class ImageButton : public Button {
public:
    ImageButton(Sprite* s, int x, int y, ButtonFn fn);      // 0x4033e0

    virtual ~ImageButton() {}                               // 0  0x4033b0 / 0x4033d0
    virtual int  Type(void);                                // 1  0x4034c0
    virtual void Reset(void);                               // 5  0x4034d0
    virtual void Draw(IDirectDrawSurface* dst, BYTE flags); // 6  0x403410
};

// ---------------------------------------------------------------------------
// Choice lists. selFn(-1) returns the selection; selFn(i) selects item i.

typedef int (*SelectFn)(int index);

// List (FButtonGroup), vtable 0x44d070 (0x31 bytes): a NULL-terminated array of widgets, one
// of which is selected; only the selected one is drawn.
class List : public Widget {
public:
    Widget** items;     // +0x25
    int      count;     // +0x29
    SelectFn select;    // +0x2d

    List(Sprite* s, int x, int y, Widget** items, SelectFn fn);              // 0x401640

    int  ItemAt(int px, int py);    // inline in the original (0x401710, 0x4017f0)

    virtual int  Type(void);                                // 1  0x4018a0
    virtual void Reset(void) {}                             // 5  0x403e90
    virtual void Draw(IDirectDrawSurface* dst, BYTE flags); // 6  0x401690
    virtual int  LButtonDown(int px, int py);               // 9  0x401710
    virtual int  LButtonUp(int px, int py);                 // 10 0x402c40
    virtual int  MouseMove(int px, int py);                 // 11 0x4017f0
    virtual int  Key(char c);                               // 12 0x403e70
};

// ImageList (GButtonGroup), vtable 0x44d268: a List whose selected item is drawn with flag 8.
class ImageList : public List {
public:
    ImageList(Sprite* s, int x, int y, Widget** items, SelectFn fn);         // 0x4034f0

    virtual int  Type(void);                                // 1  0x4035a0
    virtual void Draw(IDirectDrawSurface* dst, BYTE flags); // 6  0x403520
};

// RectList (FSelect), vtable 0x44d150 (0x31 bytes): the items are rectangles on the
// background; the selected one gets an orange frame.
class RectList : public Widget {
public:
    WRect**  items;     // +0x25
    int      count;     // +0x29
    SelectFn select;    // +0x2d

    RectList(Sprite* s, int x, int y, WRect** items, SelectFn fn);           // 0x402750

    int  ItemAt(int px, int py);    // inline in the original

    virtual int  Type(void);                                // 1  0x402a80
    virtual void Reset(void) {}                             // 5  0x403e90
    virtual void Draw(IDirectDrawSurface* dst, BYTE flags); // 6  0x402800
    virtual int  LButtonDown(int px, int py);               // 9  0x402910
    virtual int  LButtonUp(int px, int py);                 // 10 0x402c40
    virtual int  MouseMove(int px, int py);                 // 11 0x4029d0
    virtual int  Key(char c);                               // 12 0x403e70
};

// ScrollList (GList), vtable 0x44d0e0 (0x41 bytes; 0x39 in 2.01): lines of text with a
// scroll bar on the right. textFn(-1, buf) returns the number of lines; textFn(i, buf) writes
// line i to buf (80 bytes).
typedef int (*ListTextFn)(int index, char* buf);

class ScrollList : public Widget {
public:
    int        top;         // +0x25  first line shown
    ListTextFn text;        // +0x29
    SelectFn   select;      // +0x2d
    HFONT      font;        // +0x31
    int        lineH;       // +0x35
    COLORREF   color;       // +0x39  the text, and the selected line's background (new in 2.03)
    COLORREF   selColor;    // +0x3d  the selected line's text (new in 2.03)

    ScrollList(Sprite* s, int x, int y, ListTextFn text, SelectFn fn);       // 0x401ba0
    // The base part of ScrollBox's constructor (expanded inline at 0x4035b0).
    ScrollList(int x, int y, int w, int h, ListTextFn text, SelectFn fn);

    virtual int  Type(void);                                // 1  0x403bf0
    virtual void Reset(void) {}                             // 5  0x403e90
    virtual void Draw(IDirectDrawSurface* dst, BYTE flags); // 6  0x401c00
    virtual int  LButtonDown(int px, int py);               // 9  0x4020d0
    virtual int  LButtonUp(int px, int py);                 // 10 0x402c40
    virtual int  MouseMove(int px, int py);                 // 11 0x402200  drag the thumb
    virtual int  Key(char c);                               // 12 0x403e70
};

// ScrollBox (GList), vtable 0x44d2a0: a ScrollList on a white box instead of a sprite.
class ScrollBox : public ScrollList {
public:
    ScrollBox(int x, int y, int w, int h, ListTextFn text, SelectFn fn);     // 0x4035b0

    virtual void Draw(IDirectDrawSurface* dst, BYTE flags); // 6  0x403600
    virtual int  LButtonDown(int px, int py);               // 9  0x403ac0
};

// ScrollBar (FScrollbar), vtable 0x44d118 (0x29 bytes): a bare scroll bar for something else
// (a Text). New in 2.03. fn(-1) returns the position, fn(-2) the range, fn(v) sets it.
class ScrollBar : public Widget {
public:
    SelectFn fn;        // +0x25

    ScrollBar(Sprite* s, int x, int y, SelectFn fn);                         // 0x402260

    virtual int  Type(void);                                // 1  0x402740
    virtual void Reset(void) {}                             // 5  0x403e90
    virtual void Draw(IDirectDrawSurface* dst, BYTE flags); // 6  0x402290
    virtual int  LButtonDown(int px, int py);               // 9  0x4025d0
    virtual int  LButtonUp(int px, int py);                 // 10 0x402c40
    virtual int  MouseMove(int px, int py);                 // 11 0x402700
    virtual int  Key(char c);                               // 12 0x403e70
};

// Slider (FSlider), vtable 0x44d188 (0x31 bytes): a knob on a track; horizontal if wider
// than high. fn(-1) returns the value 0..max-1, fn(v) sets it and returns the value it took.
class Slider : public Widget {
public:
    Sprite*  knob;      // +0x25
    int      max;       // +0x29  number of positions
    SelectFn fn;        // +0x2d

    Slider(Sprite* s, int x, int y, Sprite* knob, SelectFn fn, int max);     // 0x402ab0

    virtual int  Type(void);                                // 1  0x402d00
    virtual void Reset(void) {}                             // 5  0x403e90
    virtual void Draw(IDirectDrawSurface* dst, BYTE flags); // 6  0x402af0
    virtual int  LButtonDown(int px, int py);               // 9  0x402ba0
    virtual int  LButtonUp(int px, int py);                 // 10 0x402c40
    virtual int  MouseMove(int px, int py);                 // 11 0x402c50
    virtual int  Key(char c);                               // 12 0x403e70
};

// Gauge (GSlider), vtable 0x44d2d8 (0x31 bytes): a filled bar; horizontal if wider than high.
class Gauge : public Widget {
public:
    int      max;       // +0x25
    SelectFn fn;        // +0x29
    HBRUSH   brush;     // +0x2d  fill colour; NULL: empty

    Gauge(int x, int y, int w, int h, SelectFn fn, int max);                 // 0x403c00

    virtual int  Type(void);                                // 1  0x403e80
    virtual void Reset(void) {}                             // 5  0x403e90
    virtual void Draw(IDirectDrawSurface* dst, BYTE flags); // 6  0x403c40
    virtual int  LButtonDown(int px, int py);               // 9  0x403d60
    virtual int  LButtonUp(int px, int py);                 // 10 0x402c40
    virtual int  MouseMove(int px, int py);                 // 11 0x403e00
    virtual int  Key(char c);                               // 12 0x403e70
};

// ---------------------------------------------------------------------------
// COMPAT: the 2.01 Label (vtable 2.01:0x44c078, 0x45 bytes). 2.03 has no such class: its
// uses became Text (read-only) or TextField (editable). It is kept, unchanged from 2.01, only
// so that callers not yet ported still compile and work. Remove it once no file uses it.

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

    Label(Sprite* s, char* text, int maxLen, int flags);
    Label(Sprite* s, int x, int y, char* text, int maxLen, int flags);
    Label(int x, int y, int w, int h, char* text);

    void SetTextCopy(const char* s);
    void SetText(char* buf);
    void SetText(char* buf, int maxLen);

    virtual ~Label();
    virtual int  Type(void) { return 3; }
    virtual void Reset(void) {}
    virtual void Draw(IDirectDrawSurface* dst, BYTE flags);
    virtual int  LButtonDown(int px, int py);
    virtual int  LButtonUp(int px, int py) { return 1; }
    virtual int  MouseMove(int px, int py) { return 1; }
    virtual int  Key(char c);
};

#pragma pack(pop)

// Colours of the palette module that the widgets use.
extern COLORREF g_crBlack;      // 0x455e00
extern COLORREF g_crWhite;      // 0x455e04

#endif
