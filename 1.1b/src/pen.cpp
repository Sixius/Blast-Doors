// pen.cpp - the Pen drawing class (original 0x414c90-0x415f69).
//
// Lines step one pixel at a time with two error terms. A step can move in x and then in y
// in the same iteration, and each move uses up one of the dx + dy steps.

#include <string.h>
#include "pen.h"

RECT g_rcEmpty;                                                         // 0x443300
BYTE g_byRampBase[8] = { 0x34, 0x50, 0x68, 0x90, 0xb0, 0x18, 0xc8, 0xd8 }; // 0x42d500
WORD g_wDigitSegments[10] = {                                           // 0x430ab8
    0x77, 0x24, 0x5d, 0x6d, 0x2e, 0x6b, 0x7b, 0x25, 0x7f, 0x2f
};

// 0x414c90
RECT ClipRect(int left, int top, int right, int bottom,
              int clipLeft, int clipTop, int clipRight, int clipBottom)
{
    RECT rc;
    if (left < clipLeft)
        left = clipLeft;
    if (top < clipTop)
        top = clipTop;
    if (right > clipRight)
        right = clipRight;
    if (bottom > clipBottom)
        bottom = clipBottom;
    if (right <= left || bottom <= top) {
        top = g_rcEmpty.top;
        right = g_rcEmpty.right;
        bottom = g_rcEmpty.bottom;
        left = g_rcEmpty.left;
    }
    rc.left = left;
    rc.top = top;
    rc.right = right;
    rc.bottom = bottom;
    return rc;
}

// 0x414d00
void Pen::Init()
{
    shadow = 0;
    color = 0xff;
    unknown02 = 0;
    font = 0;
    bShadow = 0;
    MoveTo(0, 0);
    bits = NULL;
    width = 0;
    height = 0;
    SetRect(&clip, 0, 0, 0, 0);
}

// 0x414d40
Pen::Pen()
{
    Init();
}

// 0x414d50
Pen::Pen(BYTE* lpBits, int w, int h)
{
    Init();
    bits = lpBits;
    height = h;
    width = w;
    SetRect(&clip, 0, 0, w, h);
}

// 0x414d90
void Pen::MoveRel(int dx, int dy)
{
    x += dx;
    y += dy;
}

// 0x414db0
void Pen::MoveTo(int nx, int ny)
{
    x = nx;
    y = ny;
}

// 0x414dd0
void Pen::LineTo(int nx, int ny)
{
    LineRel(nx - x, ny - y);
}

// 0x414df0
void Pen::LineRel(int dx, int dy)
{
    if (dx == 0 && dy == 0)
        return;
    int px = x;
    int py = y;
    y = py + dy;
    x = px + dx;
    int sx, sy;
    if (dx < 0) {
        dx = -dx;
        sx = -1;
    } else
        sx = 1;
    if (dy < 0) {
        dy = -dy;
        sy = -1;
    } else
        sy = 1;
    int pitch = width;
    int n = dy + dx;
    BYTE c = color;
    int ex = dy;
    int ey = dx;

    // Skip the part of the line outside the clip rectangle.
    while (n != 0) {
        if (clip.left <= px && px < clip.right && clip.top <= py && py < clip.bottom)
            break;
        if (ey < ex) {
            py += sy; ey += dx; n--;
        } else {
            px += sx; ex += dy; n--;
            if (ey <= ex) {
                py += sy; ey += dx; n--;
            }
        }
    }

    BYTE* p = bits + py * width + px;
    if (clip.left <= px) {
        while (px < clip.right && clip.top <= py && py < clip.bottom) {
            *p = c;
            if (ey < ex) {
                py += sy; ey += dx; n--; p += sy * pitch;
            } else {
                ex += dy; px += sx; n--; p += sx;
                if (ey <= ex) {
                    py += sy; ey += dx; n--; p += sy * pitch;
                }
            }
            if (n == 0)
                return;
            if (px < clip.left)
                return;
        }
    }
}

// 0x414f40
void Pen::LineTo2(int nx, int ny)
{
    LineRel2(nx - x, ny - y);
}

// 0x414f60
// As LineRel with a 2x2 pen. The drawing loop tests the clip rectangle inclusively, so it can
// draw one pixel past the right and bottom edges (original behaviour).
void Pen::LineRel2(int dx, int dy)
{
    if (dx == 0 && dy == 0)
        return;
    int px = x;
    int py = y;
    x = px + dx;
    y = py + dy;
    int stepRow = -1;
    int sx, sy;
    if (dx < 0) {
        dx = -dx;
        sx = -1;
    } else
        sx = 1;
    if (dy < 0) {
        dy = -dy;
        sy = -1;
    } else {
        stepRow = 1;
        sy = 1;
    }
    int pitch = width;
    int n = dy + dx;
    BYTE c = color;
    int ex = dy;
    int ey = dx;

    while (n != 0) {
        if (clip.left <= px && px < clip.right && clip.top <= py && py < clip.bottom)
            break;
        if (ey < ex) {
            py += sy; ey += dx; n--;
        } else {
            px += sx; ex += dy; n--;
            if (ey <= ex) {
                py += sy; ey += dx; n--;
            }
        }
    }

    BYTE* p = bits + py * width + px;
    if (clip.left <= px) {
        while (px <= clip.right && clip.top <= py && py <= clip.bottom) {
            p[width + 1] = c;
            p[width] = c;
            p[1] = c;
            p[0] = c;
            if (ey < ex) {
                py += sy; ey += dx; n--; p += stepRow * pitch;
            } else {
                px += sx; p += sx; ex += dy; n--;
                if (ey <= ex) {
                    py += sy; ey += dx; n--; p += stepRow * pitch;
                }
            }
            if (n == 0)
                return;
            if (px < clip.left)
                return;
        }
    }
}

// 0x4150c0
void Pen::LineTo3(int nx, int ny)
{
    LineRel3(nx - x, ny - y);
}

// 0x4150e0
// As LineRel with a 3x3 pen. To keep the pen inside, the clip rectangle is shrunk by one
// pixel on each side, and it is never restored: every call shrinks it again (original bug).
void Pen::LineRel3(int dx, int dy)
{
    if (dx == 0 && dy == 0)
        return;
    int px = x;
    int py = y;
    y = py + dy;
    x = px + dx;
    int sx, sy;
    if (dx < 0) {
        dx = -dx;
        sx = -1;
    } else
        sx = 1;
    if (dy < 0) {
        dy = -dy;
        sy = -1;
    } else
        sy = 1;
    int pitch = width;
    BYTE c = color;
    int n = dy + dx;
    clip.left++;
    clip.right--;
    clip.top++;
    clip.bottom--;
    int ex = dy;
    int ey = dx;

    while (n != 0) {
        if (clip.left <= px && px < clip.right && clip.top <= py && py < clip.bottom)
            break;
        if (ey < ex) {
            py += sy; ey += dx; n--;
        } else {
            px += sx; ex += dy; n--;
            if (ey <= ex) {
                py += sy; ey += dx; n--;
            }
        }
    }

    BYTE* p = bits + py * width + px;
    if (clip.left <= px) {
        while (px < clip.right && clip.top <= py && py < clip.bottom) {
            BYTE* q = p - width - 1;
            q[0] = c; q[1] = c; q[2] = c;
            q += width;
            q[0] = c; q[1] = c; q[2] = c;
            q += width;
            q[0] = c; q[1] = c; q[2] = c;
            if (ey < ex) {
                py += sy; ey += dx; n--; p += sy * pitch;
            } else {
                px += sx; ex += dy; p += sx; n--;
                if (ey <= ex) {
                    py += sy; ey += dx; n--; p += sy * pitch;
                }
            }
            if (n == 0)
                return;
            if (px < clip.left)
                return;
        }
    }
}

// 0x4152d0
void Pen::FillRect(int left, int top, int right, int bottom, int c)
{
    RECT rc = ClipRect(left, top, right, bottom, clip.left, clip.top, clip.right, clip.bottom);
    BYTE* p = bits + rc.top * width + rc.left;
    int w = rc.right - rc.left;
    for (int rows = rc.bottom - rc.top; rows > 0; rows--) {
        memset(p, (BYTE)c, w);
        p += width;
    }
}

// 0x4153a0
void Pen::FrameRect(int left, int top, int right, int bottom)
{
    MoveTo(left, top);
    LineTo(right - 1, top);
    LineTo(right - 1, bottom - 1);
    LineTo(left, bottom - 1);
    LineTo(left, top);
}

// 0x415400
// Not clipped: colour 0 becomes white and everything else 0.
void Pen::InvertMono(int left, int top, int right, int bottom)
{
    BYTE* row = bits + top * width;
    for (int rows = bottom - top; rows > 0; rows--) {
        for (int i = left; i < right; i++)
            row[i] = (row[i] == 0) ? g_clrWhite : 0;
        row += width;
    }
}

// 0x415460
void Pen::FrameRect2(int left, int top, int right, int bottom)
{
    FrameRect(left, top, right, bottom);
    FrameRect(left + 1, top + 1, right - 1, bottom - 1);
}

// 0x4154c0
void Pen::XorRect(int left, int top, int right, int bottom)
{
    RECT rc = ClipRect(left, top, right, bottom, clip.left, clip.top, clip.right, clip.bottom);
    BYTE* row = bits + rc.top * width;
    for (int rows = rc.bottom - rc.top; rows > 0; rows--) {
        for (int i = rc.left; i < rc.right; i++)
            row[i] ^= 0x1f;
        row += width;
    }
}

// 0x415550
// Diagonal bands of a palette ramp (12 shades for ramps 0-4, 6 for ramps 5-7). Not clipped.
// The band index uses the absolute row, not the row within the rectangle.
void Pen::GradientRect(int left, int top, int right, int bottom, BYTE ramp)
{
    int shades = (ramp > 4) ? 6 : 12;
    BYTE* row = bits + top * width;
    char base = (char)g_byRampBase[ramp];
    for (; top < bottom; top++) {
        for (int i = left; i < right; i++)
            row[i] = (BYTE)(base + (char)(((i - left) - top) / ((shades - left - 1 + right) / shades)));
        row += width;
    }
}

// 0x4155f0
// Filled from the top and bottom rows towards the middle.
void Pen::FillEllipse(int left, int top, int right, int bottom, BYTE c)
{
    short ry = (short)((bottom - top + 1) / 2);
    int k = ry;
    int rx = (short)((right - left + 1) / 2);
    int count = k + 1;
    int ry2 = count * k;            // (ry + 1) * ry
    int rx2 = (rx + 1) * rx;
    short w = 0;
    int cx = (right + 1 + left) / 2;
    BYTE* upper = bits + top * width + cx;
    BYTE* lower = bits + bottom * width + cx;
    if (ry >= 0) {
        int acc = rx2 * k;
        do {
            while (ry2 * w * (int)w < rx2 * ry2 - acc * k)
                w++;
            if (w >= 0) {
                int m = w + 1;
                int d = (int)(upper - lower);
                BYTE* pl = lower;
                BYTE* pr = lower;
                do {
                    pl[d] = c;
                    pr[d] = c;
                    *pl = c;
                    *pr = c;
                    pl--;
                    pr++;
                } while (--m != 0);
            }
            upper += width;
            lower -= width;
            k--;
            acc -= rx2;
        } while (--count != 0);
    }
}

// 0x415740
// A quarter ellipse filled leftwards from the right edge, from the top row down.
void Pen::QuarterRight(int left, int top, int right, int bottom, BYTE c)
{
    int k = bottom - top;
    int rx2 = (right - left) * (right - left);
    int ry2 = k * k;
    BYTE* row = bits + top * width + right;
    int w = 0;
    if (k >= 0) {
        int acc = rx2 * k;
        do {
            while (w * w * ry2 < rx2 * ry2 - k * acc)
                w++;
            if (w >= 0) {
                int m = w + 1;
                BYTE* p = row;
                do {
                    *p-- = c;
                } while (--m != 0);
            }
            row += width;
            k--;
            acc -= rx2;
        } while (k >= 0);
    }
}

// 0x415800
// A quarter ellipse filled rightwards from the left edge, from the top row down.
void Pen::QuarterDown(int left, int top, int right, int bottom, BYTE c)
{
    int ry = bottom - top;
    int rx2 = (right - left) * (right - left);
    BYTE* row = bits + top * width + left;
    unsigned w = 0;
    if (ry >= 0) {
        int acc = rx2 * ry;
        int k = ry;
        do {
            while ((int)(w * w) * ry * ry < rx2 * ry * ry - k * acc)
                w++;
            memset(row, c, w);
            row += width;
            k--;
            acc -= rx2;
        } while (k >= 0);
    }
}

// 0x4158e0
// As QuarterDown, from the bottom row up.
void Pen::QuarterUp(int left, int top, int right, int bottom, BYTE c)
{
    int ry = bottom - top;
    int rx2 = (right - left) * (right - left);
    BYTE* row = bits + bottom * width + left;
    unsigned w = 0;
    if (ry >= 0) {
        int acc = rx2 * ry;
        int k = ry;
        do {
            while ((int)(w * w) * ry * ry < rx2 * ry * ry - k * acc)
                w++;
            memset(row, c, w);
            row -= width;
            k--;
            acc -= rx2;
        } while (k >= 0);
    }
}

// 0x4159c0
void Pen::DrawString(const char* s)
{
    short i = 0;
    char c = s[0];
    while (c != '\0') {
        DrawChar(c);
        i++;
        c = s[i];
    }
}

// 0x4159f0
// The compiler turned the negative case's recursion into a loop.
void Pen::DrawNumber(int n)
{
    if (n < 0) {
        DrawChar('-');
        DrawNumber(-n);
        return;
    }
    if (n > 9)
        DrawNumber(n / 10);
    DrawChar((char)(n % 10) + '0');
}

// 0x415a50
short Pen::StringWidth(const char* s)
{
    short w = 0;
    short i = 0;
    char c = s[0];
    while (c != '\0') {
        w = (short)(w + CharWidth(c));
        i++;
        c = s[i];
    }
    return w;
}

// 0x415a90
short Pen::NumberWidth(int n)
{
    if (n < 0)
        return (short)(NumberWidth(-n) + CharWidth('-'));
    if (n < 10)
        return CharWidth((char)(n % 10) + '0');
    return (short)(NumberWidth(n / 10) + CharWidth((char)(n % 10) + '0'));
}

// 0x415b20
// Font layout: byte 0 is the height h; then one record of 1 + 2h bytes per character from
// ' ': the width, then h rows of 16 bits, high byte first, leftmost pixel in bit 15.
short Pen::CharWidth(char c)
{
    if (c < ' ' || c > 'z')
        return 0;
    const BYTE* f = g_lpFonts[font];
    return f[(c - ' ') * (f[0] * 2 + 1) + 1];
}

// 0x415b60
// The pen advances before drawing, and the clip test uses the advanced x. Characters
// outside ' '..'z' are not checked here.
void Pen::DrawChar(char c)
{
    int py = y;
    BYTE* p = bits + width * py + x;
    const BYTE* f = g_lpFonts[font];
    BYTE h = f[0];
    short idx = (short)((c - ' ') * (h * 2 + 1));
    WORD w = f[(short)(idx + 1)];
    x += (short)w;
    if (clip.left <= x && x < clip.right && clip.top <= py) {
        int rows = (short)h;
        if (py + rows <= clip.bottom && h != 0) {
            do {
                BYTE hi = f[(short)(idx + 2)];
                BYTE lo = f[(short)(idx + 3)];
                if (w != 0) {
                    int n = (short)w;
                    int i = 0;
                    do {
                        if ((((hi << 8) | lo) & (0x8000 >> (i & 0x1f))) != 0) {
                            p[i] = color;
                            if (bShadow == 1)
                                p[width + 1 + i] = shadow;
                        }
                        i++;
                    } while (--n != 0);
                }
                p += width;
                idx += 2;
            } while (--rows != 0);
        }
    }
}

// 0x415c60
// A seven-segment digit, each segment three pixels thick with bevelled ends.
// Segment bits: 1 top, 2 upper left, 4 upper right, 8 middle, 0x10 lower left,
// 0x20 lower right, 0x40 bottom.
void Pen::DrawDigit(int left, int top, int right, int bottom, int digit)
{
    WORD seg = g_wDigitSegments[digit];
    if (seg & 1) {
        MoveTo(left + 1, top);      LineTo(right - 1, top);
        MoveTo(left + 2, top + 1);  LineTo(right - 2, top + 1);
        MoveTo(left + 3, top + 2);  LineTo(right - 3, top + 2);
    }
    short mid = (short)((top + bottom) / 2);
    if (seg & 2) {
        MoveTo(left, top + 1);      LineTo(left, mid - 1);
        MoveTo(left + 1, top + 2);  LineTo(left + 1, mid - 1);
        MoveTo(left + 2, top + 3);  LineTo(left + 2, mid - 2);
    }
    if (seg & 4) {
        MoveTo(right - 1, top + 1); LineTo(right - 1, mid - 1);
        MoveTo(right - 2, top + 2); LineTo(right - 2, mid - 1);
        MoveTo(right - 3, top + 3); LineTo(right - 3, mid - 2);
    }
    if (seg & 8) {
        MoveTo(left + 3, mid - 2);  LineTo(right - 3, mid - 2);
        MoveTo(left + 2, mid - 1);  LineTo(right - 2, mid - 1);
        MoveTo(left + 3, mid);      LineTo(right - 3, mid);
    }
    if (seg & 0x10) {
        MoveTo(left, mid);          LineTo(left, bottom - 1);
        MoveTo(left + 1, mid);      LineTo(left + 1, bottom - 2);
        MoveTo(left + 2, mid + 1);  LineTo(left + 2, bottom - 3);
    }
    if (seg & 0x20) {
        MoveTo(right - 1, mid);     LineTo(right - 1, bottom - 1);
        MoveTo(right - 2, mid);     LineTo(right - 2, bottom - 2);
        MoveTo(right - 3, mid + 1); LineTo(right - 3, bottom - 3);
    }
    if (seg & 0x40) {
        MoveTo(left + 3, bottom - 3); LineTo(right - 3, bottom - 3);
        MoveTo(left + 2, bottom - 2); LineTo(right - 2, bottom - 2);
        MoveTo(left + 1, bottom - 1); LineTo(right - 1, bottom - 1);
    }
}
