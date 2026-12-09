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
// Nothing in 2.03 or 2.04 reads the name table (a debug leftover).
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

    virtual ~Widget();                                      // 0  0x403bf0 / 0x403c10
    virtual int  Type(void);                                // 1  0x4015d0  16 UNKNOWN
    virtual void Detach(void);                              // 2  0x4050b0
    virtual void Clear(void) {}                             // 3  0x403ba0
    virtual void Destroy(void);                             // 4  0x4050e0  detach and delete
    virtual void Reset(void) = 0;                           // 5
    virtual void Draw(IDirectDrawSurface* dst, BYTE flags) = 0; // 6
    virtual void Redraw(BYTE flags);                        // 7  0x4034d0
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

    Container(Sprite* s, WidgetPollFn poll);                                    // 0x404380
    Container(Sprite* s, int x, int y, WidgetPollFn poll);                      // 0x4043f0
    Container(Sprite* s, int x, int y, WidgetPollFn poll,
              WidgetMouseFn down, WidgetMouseFn up, WidgetMouseFn move);        // 0x404470
    Container(int x, int y, int w, int h, WidgetPollFn poll);                   // 0x404500
    Container(int x, int y, int w, int h, WidgetPollFn poll,
              WidgetMouseFn down, WidgetMouseFn up, WidgetMouseFn move);        // 0x4045a0
    Container(IDirectDrawSurface** target, int x, int y, int w, int h,
              WidgetPollFn poll);                                               // 0x404650

    void AddChild(Widget* c);                               // 0x4046f0
    void AddChild(Widget* c, int cx, int cy);               // 0x404720
    bool HasModalChild(void);                               // 0x404810
    void StartShowHide(WidgetDoneFn done);                  // 0x4048a0

    virtual ~Container();                                   // 0  0x404eb0 / 0x404ed0
    virtual int  Type(void) { return 0; }                   // 1  0x404e50  (shared code)
    virtual void Detach(void);                              // 2  0x404e60
    virtual void Clear(void);                               // 3  0x404760
    virtual void Destroy(void);                             // 4  0x4047a0
    virtual void Reset(void);                               // 5  0x404860
    virtual void Draw(IDirectDrawSurface* dst, BYTE flags); // 6  0x404900
    virtual bool Contains(int px, int py);                  // 8  0x404b60
    virtual int  LButtonDown(int px, int py);               // 9  0x404bf0
    virtual int  LButtonUp(int px, int py);                 // 10 0x404cd0
    virtual int  MouseMove(int px, int py);                 // 11 0x404d40
    virtual int  Key(char c);                               // 12 0x404db0
    virtual void OnShowHideStart(void);                     // 13 0x404e90
    virtual void OnShowHideEnd(void);                       // 14 0x404ea0
    virtual void Animate(IDirectDrawSurface* dst);          // 15 0x4049e0  slide, 800 ms
};

// ---------------------------------------------------------------------------
// Dialog (FDialog), vtable 0x44d568 (0x5a bytes). A container that can be dragged, brought to
// the front, run modally and closed after a timeout. The constructor and destructor are
// inline: they are expanded where dialogs are made (0x41cde0-0x41f2f2).

extern int g_nFanDialogs;   // FAN: dialogs alive (fan.cpp): no sidebar flip while one is up

class Dialog : public Container {
public:
    int   dragX, dragY;     // +0x4d  mouse position of the last drag step
    bool  modal;            // +0x55
    int   timeout;          // +0x56  ms after which it closes itself; 0 never

    Dialog(Sprite* s, int x, int y, WidgetPollFn poll)
        : Container(s, x, y, poll) { modal = false; state = 0; timeout = 0; g_nFanDialogs++; }
    virtual ~Dialog() { g_nFanDialogs--; }                  // FAN

    void RunModal(void);                                    // 0x403e80

    virtual int  Type(void) { return 1; }                   // 1  0x41f490
    virtual void Draw(IDirectDrawSurface* dst, BYTE flags); // 6  0x403f10
    virtual bool Contains(int px, int py) { return Inside(px, py); } // 8  0x41f4a0
    virtual int  LButtonDown(int px, int py);               // 9  0x404180
    virtual int  MouseMove(int px, int py);                 // 11 0x404290
    virtual void OnShowHideStart(void) {}                   // 13 0x403ba0
    virtual void OnShowHideEnd(void) {}                     // 14 0x403ba0
    virtual void Animate(IDirectDrawSurface* dst);          // 15 0x403f50  zoom, 500 ms
};

// ---------------------------------------------------------------------------
// Panel (GPanel), vtable 0x44d5e8 (0x4d bytes). A container whose sprite is its own surface:
// the children draw onto it and the panel is blended onto the screen. Made with an inline
// constructor (destructor 0x42dd10).

class Panel : public Container {
public:
    Panel(Sprite* s, int x, int y, WidgetPollFn poll) : Container(s, x, y, poll) {}

    void AddChild(Widget* c);                               // 0x405280

    virtual int  Type(void) { return 0xb; }                 // 1  0x42d460
    virtual void Draw(IDirectDrawSurface* dst, BYTE flags); // 6  0x4052c0
    virtual int  LButtonDown(int px, int py);               // 9  0x4054a0
    virtual int  LButtonUp(int px, int py);                 // 10 0x405580
    virtual int  MouseMove(int px, int py);                 // 11 0x4055e0
    virtual void OnShowHideEnd(void) {}                     // 14 0x403ba0
    virtual void Animate(IDirectDrawSurface* dst);          // 15 0x405390  fade, 600 ms
};

// ---------------------------------------------------------------------------
// Text (FText), vtable 0x44d1c0 (0x3d bytes; 0x41 in 2.03): read-only text, word-wrapped and
// clipped to its rectangle, which can be scrolled up by scrollY pixels. New in 2.03 (2.01: a
// Label with LABEL_READONLY). 2.04 dropped the unused color2 field, so the fields after color
// moved down 4 bytes, and the constructors now clear scrollY.

enum {
    TEXT_CENTRE  = 0x01,        // DT_CENTER
    TEXT_OWNTEXT = 0x02         // text was allocated by SetTextCopy
};

class Text : public Widget {
public:
    char*    text;      // +0x25
    COLORREF color;     // +0x29
    int      textH;     // +0x2d  height of the whole text at the last draw (DrawText's result)
    int      scrollY;   // +0x31  pixels the text is moved up; 0 from the constructors (2.04)
    int      flags;     // +0x35  TEXT_*
    HFONT    font;      // +0x39

    Text(Sprite* s, char* text);                                            // 0x402c60
    Text(Sprite* s, int x, int y, char* text);                              // 0x402cc0
    Text(int x, int y, int w, int h, char* text);                           // 0x402d10

    void SetText(char* s);                                  // 0x402da0
    void SetTextCopy(const char* s);                        // 0x402dd0
    void SetStyle(HFONT font, COLORREF color, int flags);   // 0x402e10  font 0: kept

    virtual ~Text();                                        // 0  0x402ca0 / 0x402d70
    virtual int  Type(void) { return 3; }                   // 1  0x402fb0  (shared code)
    virtual void Reset(void) {}                             // 5  0x403ba0
    virtual void Draw(IDirectDrawSurface* dst, BYTE flags); // 6  0x402e30
    virtual int  LButtonDown(int px, int py);               // 9  0x402f50
    virtual int  LButtonUp(int px, int py);                 // 10 0x403240
    virtual int  MouseMove(int px, int py);                 // 11 0x403240
    virtual int  Key(char c);                               // 12 0x402fa0
};

// ---------------------------------------------------------------------------
// TextField (FTextField), vtable 0x44d1f8 (0x3a bytes; 0x3e in 2.03): an editable line (or
// lines) of text in a caller's buffer. New in 2.03 (2.01: a Label without LABEL_READONLY).
// 2.04 dropped the unused color2 field.

class TextField;
typedef int (*TextEnterFn)(TextField*);

class TextField : public Widget {
public:
    char*       text;       // +0x25  the caller's buffer
    int         maxLen;     // +0x29  its size
    COLORREF    color;      // +0x2d
    BYTE        multiline;  // +0x31  DT_WORDBREAK instead of DT_SINGLELINE
    HFONT       font;       // +0x32
    TextEnterFn onEnter;    // +0x36

    TextField(Sprite* s, char* buf, int maxLen);                            // 0x402fc0
    TextField(Sprite* s, int x, int y, char* buf, int maxLen);              // 0x403020

    void SetStyle(HFONT font, COLORREF color, BYTE multiline,
                  TextEnterFn onEnter);                     // 0x403080  font/onEnter 0: kept

    virtual ~TextField() {}                                 // 0  0x403000 / 0x403070
    virtual int  Type(void) { return 4; }                   // 1  0x4032d0  (shared code)
    virtual void Reset(void) {}                             // 5  0x403ba0
    virtual void Draw(IDirectDrawSurface* dst, BYTE flags); // 6  0x4030b0
    virtual int  LButtonDown(int px, int py);               // 9  0x4031f0
    virtual int  LButtonUp(int px, int py);                 // 10 0x403240
    virtual int  MouseMove(int px, int py);                 // 11 0x403240
    virtual int  Key(char c);                               // 12 0x403250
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
    double      fx, fy;     // FAN: where the move started, to a fraction of a pixel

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
    virtual int  Key(char c);                               // 12 0x403e60
};

// ImageButton (GButton), vtable 0x44d230: a Button drawn with the colour-swapped image when
// pressed.
class ImageButton : public Button {
public:
    ImageButton(Sprite* s, int x, int y, ButtonFn fn);      // 0x403310

    virtual ~ImageButton() {}                               // 0  0x4032e0 / 0x403300
    virtual int  Type(void);                                // 1  0x4033f0
    virtual void Reset(void);                               // 5  0x403400
    virtual void Draw(IDirectDrawSurface* dst, BYTE flags); // 6  0x403340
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
    virtual void Reset(void) {}                             // 5  0x403ba0
    virtual void Draw(IDirectDrawSurface* dst, BYTE flags); // 6  0x401690
    virtual int  LButtonDown(int px, int py);               // 9  0x401710
    virtual int  LButtonUp(int px, int py);                 // 10 0x403de0
    virtual int  MouseMove(int px, int py);                 // 11 0x4017f0
    virtual int  Key(char c);                               // 12 0x403e60
};

// ImageList (GButtonGroup), vtable 0x44d268: a List whose selected item is drawn with flag 8.
class ImageList : public List {
public:
    ImageList(Sprite* s, int x, int y, Widget** items, SelectFn fn);         // 0x403410

    virtual int  Type(void);                                // 1  0x4034c0
    virtual void Draw(IDirectDrawSurface* dst, BYTE flags); // 6  0x403440
};

// RectList (FSelect), vtable 0x44d150 (0x31 bytes): the items are rectangles on the
// background; the selected one gets an orange frame.
class RectList : public Widget {
public:
    WRect**  items;     // +0x25
    int      count;     // +0x29
    SelectFn select;    // +0x2d

    RectList(Sprite* s, int x, int y, WRect** items, SelectFn fn);           // 0x4026d0

    int  ItemAt(int px, int py);    // inline in the original

    virtual int  Type(void);                                // 1  0x402a00
    virtual void Reset(void) {}                             // 5  0x403ba0
    virtual void Draw(IDirectDrawSurface* dst, BYTE flags); // 6  0x402780
    virtual int  LButtonDown(int px, int py);               // 9  0x402890
    virtual int  LButtonUp(int px, int py);                 // 10 0x403de0
    virtual int  MouseMove(int px, int py);                 // 11 0x402950
    virtual int  Key(char c);                               // 12 0x403e60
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

    ScrollList(Sprite* s, int x, int y, ListTextFn text, SelectFn fn);       // 0x401b80
    // The base part of ScrollBox's constructor (expanded inline at 0x4034f0).
    ScrollList(int x, int y, int w, int h, ListTextFn text, SelectFn fn);

    virtual int  Type(void);                                // 1  0x403b90
    virtual void Reset(void) {}                             // 5  0x403ba0
    virtual void Draw(IDirectDrawSurface* dst, BYTE flags); // 6  0x401be0
    virtual int  LButtonDown(int px, int py);               // 9  0x4020b0
    virtual int  LButtonUp(int px, int py);                 // 10 0x403de0
    virtual int  MouseMove(int px, int py);                 // 11 0x403b30  drag the thumb
    virtual int  Key(char c);                               // 12 0x403e60
};

// ScrollBox (GList), vtable 0x44d2a0: a ScrollList on a white box instead of a sprite.
class ScrollBox : public ScrollList {
public:
    ScrollBox(int x, int y, int w, int h, ListTextFn text, SelectFn fn);     // 0x4034f0

    virtual void Draw(IDirectDrawSurface* dst, BYTE flags); // 6  0x403540
    virtual int  LButtonDown(int px, int py);               // 9  0x403a00
};

// ScrollBar (FScrollbar), vtable 0x44d118 (0x29 bytes): a bare scroll bar for something else
// (a Text). New in 2.03. fn(-1) returns the position, fn(-2) the range, fn(v) sets it.
class ScrollBar : public Widget {
public:
    SelectFn fn;        // +0x25

    ScrollBar(Sprite* s, int x, int y, SelectFn fn);                         // 0x4021e0

    virtual int  Type(void);                                // 1  0x4026c0
    virtual void Reset(void) {}                             // 5  0x403ba0
    virtual void Draw(IDirectDrawSurface* dst, BYTE flags); // 6  0x402210
    virtual int  LButtonDown(int px, int py);               // 9  0x402550
    virtual int  LButtonUp(int px, int py);                 // 10 0x403de0
    virtual int  MouseMove(int px, int py);                 // 11 0x402680
    virtual int  Key(char c);                               // 12 0x403e60
};

// Slider (FSlider), vtable 0x44d188 (0x31 bytes): a knob on a track; horizontal if wider
// than high. fn(-1) returns the value 0..max-1, fn(v) sets it and returns the value it took.
class Slider : public Widget {
public:
    Sprite*  knob;      // +0x25
    int      max;       // +0x29  number of positions
    SelectFn fn;        // +0x2d

    Slider(Sprite* s, int x, int y, Sprite* knob, SelectFn fn, int max);     // 0x402a10

    virtual int  Type(void);                                // 1  0x402c50
    virtual void Reset(void) {}                             // 5  0x403ba0
    virtual void Draw(IDirectDrawSurface* dst, BYTE flags); // 6  0x402a50
    virtual int  LButtonDown(int px, int py);               // 9  0x402b00
    virtual int  LButtonUp(int px, int py);                 // 10 0x403de0
    virtual int  MouseMove(int px, int py);                 // 11 0x402ba0
    virtual int  Key(char c);                               // 12 0x403e60
};

// Gauge (GSlider), vtable 0x44d2d8 (0x31 bytes): a filled bar; horizontal if wider than high.
class Gauge : public Widget {
public:
    int      max;       // +0x25
    SelectFn fn;        // +0x29
    HBRUSH   brush;     // +0x2d  fill colour; NULL: empty

    Gauge(int x, int y, int w, int h, SelectFn fn, int max);                 // 0x403bb0

    virtual int  Type(void);                                // 1  0x403e70
    virtual void Reset(void) {}                             // 5  0x403ba0
    virtual void Draw(IDirectDrawSurface* dst, BYTE flags); // 6  0x403c20
    virtual int  LButtonDown(int px, int py);               // 9  0x403d40
    virtual int  LButtonUp(int px, int py);                 // 10 0x403de0
    virtual int  MouseMove(int px, int py);                 // 11 0x403df0
    virtual int  Key(char c);                               // 12 0x403e60
};

#pragma pack(pop)

// Colours of the palette module that the widgets use.
extern COLORREF g_crBlack;      // 0x456590
extern COLORREF g_crWhite;      // 0x456594

#endif
