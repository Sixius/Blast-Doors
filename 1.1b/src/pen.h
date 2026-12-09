// pen.h - drawing into an 8-bit pixel buffer: lines, rectangles, ellipses, bitmap-font text
// and seven-segment digits. Original addresses 0x414c90-0x415f69.

#ifndef PEN_H
#define PEN_H

#include "blast.h"

#pragma pack(push, 1)               // the original layout is byte-packed (fields at +0x03, +0x07, ...)

class Pen {
public:
    BYTE   shadow;                  // +0x00  text shadow colour
    BYTE   color;                   // +0x01  drawing colour
    BYTE   unknown02;               // +0x02  set to 0, never read by known code
    int    font;                    // +0x03  index into g_lpFonts
    int    bShadow;                 // +0x07  1: text gets a shadow one pixel down and right
    int    x;                       // +0x0b  current position
    int    y;                       // +0x0f
    int    width;                   // +0x13  buffer width, used as the pitch
    int    height;                  // +0x17
    BYTE*  bits;                    // +0x1b
    RECT   clip;                    // +0x1f  lines and text are clipped to this

    void  Init();                                                       // 0x414d00
    Pen();                                                              // 0x414d40
    Pen(BYTE* bits, int width, int height);                             // 0x414d50
    ~Pen() {}                       // the original calls an empty function, 0x41dad0 (shared with DDTrace)
    void  MoveRel(int dx, int dy);                                      // 0x414d90
    void  MoveTo(int x, int y);                                         // 0x414db0
    void  LineTo(int x, int y);                                         // 0x414dd0
    void  LineRel(int dx, int dy);                                      // 0x414df0
    void  LineTo2(int x, int y);                                        // 0x414f40  2x2 pen
    void  LineRel2(int dx, int dy);                                     // 0x414f60
    void  LineTo3(int x, int y);                                        // 0x4150c0  3x3 pen
    void  LineRel3(int dx, int dy);                                     // 0x4150e0
    void  FillRect(int left, int top, int right, int bottom, int color);        // 0x4152d0
    void  FrameRect(int left, int top, int right, int bottom);                  // 0x4153a0
    void  InvertMono(int left, int top, int right, int bottom);                 // 0x415400
    void  FrameRect2(int left, int top, int right, int bottom);                 // 0x415460
    void  XorRect(int left, int top, int right, int bottom);                    // 0x4154c0
    void  GradientRect(int left, int top, int right, int bottom, BYTE ramp);    // 0x415550
    void  FillEllipse(int left, int top, int right, int bottom, BYTE color);    // 0x4155f0
    void  QuarterRight(int left, int top, int right, int bottom, BYTE color);   // 0x415740
    void  QuarterDown(int left, int top, int right, int bottom, BYTE color);    // 0x415800
    void  QuarterUp(int left, int top, int right, int bottom, BYTE color);      // 0x4158e0
    void  DrawString(const char* s);                                    // 0x4159c0
    void  DrawNumber(int n);                                            // 0x4159f0
    short StringWidth(const char* s);                                   // 0x415a50
    short NumberWidth(int n);                                           // 0x415a90
    short CharWidth(char c);                                            // 0x415b20
    void  DrawChar(char c);                                             // 0x415b60
    void  DrawDigit(int left, int top, int right, int bottom, int digit);       // 0x415c60
};

#pragma pack(pop)

RECT ClipRect(int left, int top, int right, int bottom,
              int clipLeft, int clipTop, int clipRight, int clipBottom); // 0x414c90

extern RECT g_rcEmpty;              // 0x443300  returned by ClipRect when nothing is left
extern BYTE g_byRampBase[8];        // 0x42d500  first palette index of each GradientRect ramp
extern WORD g_wDigitSegments[10];   // 0x430ab8  seven-segment patterns for 0-9

#endif
