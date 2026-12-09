// terrain.cpp - the terrain renderer (original module 0x40d0a0-0x40ea0f).
//
// The original is hand-written assembly with register arguments, so it is kept as assembly.
// The function bodies were generated from the disassembly with tools/asm2inline.py
// (asm/terrain.asm + asm/terrain.json); only FillColumn is written by hand.
//
// Register use inside the module:
//   eax  the Cell, then the offset of the pixel in the two views
//   esi  g_pTerrainBits          edi  g_pDepthBits
//   ebp  &g_nHorizon[sx]         ebx  top row of the cell (sy - drawHeight)
//   ecx  sx, then the row count  dh   colour (Cell.shade)   dl  depth (Cell.depth)
//
// QUIRK: both views are addressed with a fixed row length of VIEW_W bytes and are stored
// bottom-up: row r of the screen is at (0x1df - r) * VIEW_W. The real surface pitch is ignored.
// QUIRK: DrawCell reads Cell.drawHeight with movsx, so a drawn height over 127 wraps negative.
//
// The routines per cell type draw a small diamond of columns (the type decides its shape and
// colouring); DrawBurning adds flames whose colour cycles with g_nFrame. DrawClipped draws a
// cell whose top is above row 0x18 as a flat cell at row 0x18.

#include <windows.h>
#include "terrain.h"
#include "world.h"

extern "C" {
void DrawLand(void);        void DrawClipped(void);     void DrawWater(void);
void DrawScorched(void);    void DrawBurning(void);     void DrawGrowth(void);
void DrawGrowth2(void);     void DrawTown(void);        void DrawRoad(void);
void FillColumn(void);
}

// 0x42d678  drawing routine per Cell.type
static void (*s_pfnDrawType[8])(void) = {
    DrawLand, DrawWater, DrawScorched, DrawBurning, DrawGrowth, DrawGrowth2, DrawTown, DrawRoad,
};

BYTE*        g_pDepthBits;          // 0x4421f0  locked bits of g_pDepthView
BYTE*        g_pTerrainBits;        // 0x4421f4  locked bits of g_pTerrainView

// Flame state of DrawBurning, swapped in and out of registers with xchg.
static BYTE  s_byFlameColor;        // 0x4421f8
static short s_wFlameTop;           // 0x4421fc
static int   s_nFlameRow;           // 0x442200

extern "C" {

// 0x40d0a0
__declspec(naked) void DrawCell(void)
{
    __asm {
        push   ebp
        mov    ebp, esp
        push   ebx
        push   esi
        push   edi
        push   eax
        mov    eax, dword ptr [ebp + 8]
        cmp    dword ptr [eax + 9], 0
        jne    L40d0f5
        cmp    word ptr [eax + 0xf], 0x18
        jl     L40d0f5
        push   esi
        push   edi
        push   ebp
        push   edx
        push   ecx
        push   ebx
        push   eax
        mov    esi, dword ptr [g_pTerrainBits]
        mov    edi, dword ptr [g_pDepthBits]
        mov    ebp, offset g_nHorizon
        movsx  ebx, byte ptr [eax + 5]
        movsx  ecx, word ptr [eax + 0xf]
        neg    ebx
        add    ebx, ecx
        movsx  ecx, word ptr [eax + 0xd]
        add    ebp, ecx
        add    ebp, ecx
        movsx  edx, byte ptr [eax + 2]
        call   dword ptr [s_pfnDrawType + edx*4]
        pop    eax
        pop    ebx
        pop    ecx
        pop    edx
        pop    ebp
        pop    edi
        pop    esi
L40d0f5:
        pop    eax
        pop    edi
        pop    esi
        pop    ebx
        pop    ebp
        ret
    }
}
// 0x40d100
__declspec(naked) void DrawLand(void)
{
    __asm {
        sub    ebx, 4
        cmp    ebx, 0x18
        jge    L40d10d
        mov    ebx, 0x18
L40d10d:
        mov    dh, byte ptr [eax]
        mov    dl, byte ptr [eax + 3]
        mov    eax, 0x1df
        sub    eax, ebx
        imul   eax, eax, 0x20c
        add    eax, ecx
        movsx  ecx, word ptr [ebp]
        cmp    cx, bx
        jle    L40d138
        mov    word ptr [ebp], bx
        sub    cx, bx
        push   eax
        call   FillColumn
        pop    eax
L40d138:
        add    ebp, 2
        add    eax, 1
        movsx  ecx, word ptr [ebp]
        cmp    cx, bx
        jle    L40d155
        mov    word ptr [ebp], bx
        sub    cx, bx
        push   eax
        call   FillColumn
        pop    eax
L40d155:
        add    ebp, 2
        sub    ebx, 1
        add    eax, 0x20d
        movsx  ecx, word ptr [ebp]
        cmp    cx, bx
        jle    L40d177
        mov    word ptr [ebp], bx
        sub    cx, bx
        push   eax
        call   FillColumn
        pop    eax
L40d177:
        add    ebp, 2
        add    eax, 1
        movsx  ecx, word ptr [ebp]
        cmp    cx, bx
        jle    L40d194
        mov    word ptr [ebp], bx
        sub    cx, bx
        push   eax
        call   FillColumn
        pop    eax
L40d194:
        add    ebp, 2
        add    ebx, 1
        sub    eax, 0x20b
        movsx  ecx, word ptr [ebp]
        cmp    cx, bx
        jle    L40d1b6
        mov    word ptr [ebp], bx
        sub    cx, bx
        push   eax
        call   FillColumn
        pop    eax
L40d1b6:
        add    ebp, 2
        add    eax, 1
        movsx  ecx, word ptr [ebp]
        cmp    cx, bx
        jle    L40d1d3
        mov    word ptr [ebp], bx
        sub    cx, bx
        push   eax
        call   FillColumn
        pop    eax
L40d1d3:
        ret
    }
}
// 0x40d1e0
__declspec(naked) void DrawClipped(void)
{
    __asm {
        mov    ebx, 0x18
        mov    dh, byte ptr [eax]
        mov    dl, byte ptr [eax + 3]
        mov    eax, 0x1df
        sub    eax, ebx
        imul   eax, eax, 0x20c
        add    eax, ecx
        movsx  ecx, word ptr [ebp]
        cmp    cx, bx
        jle    L40d210
        mov    word ptr [ebp], bx
        sub    cx, bx
        push   eax
        call   FillColumn
        pop    eax
L40d210:
        add    ebp, 2
        add    eax, 1
        movsx  ecx, word ptr [ebp]
        cmp    cx, bx
        jle    L40d22d
        mov    word ptr [ebp], bx
        sub    cx, bx
        push   eax
        call   FillColumn
        pop    eax
L40d22d:
        add    ebp, 2
        sub    ebx, 1
        add    eax, 0x20d
        movsx  ecx, word ptr [ebp]
        cmp    cx, bx
        jle    L40d24f
        mov    word ptr [ebp], bx
        sub    cx, bx
        push   eax
        call   FillColumn
        pop    eax
L40d24f:
        add    ebp, 2
        add    eax, 1
        movsx  ecx, word ptr [ebp]
        cmp    cx, bx
        jle    L40d26c
        mov    word ptr [ebp], bx
        sub    cx, bx
        push   eax
        call   FillColumn
        pop    eax
L40d26c:
        add    ebp, 2
        add    ebx, 1
        sub    eax, 0x20b
        movsx  ecx, word ptr [ebp]
        cmp    cx, bx
        jle    L40d28e
        mov    word ptr [ebp], bx
        sub    cx, bx
        push   eax
        call   FillColumn
        pop    eax
L40d28e:
        add    ebp, 2
        add    eax, 1
        movsx  ecx, word ptr [ebp]
        cmp    cx, bx
        jle    L40d2ab
        mov    word ptr [ebp], bx
        sub    cx, bx
        push   eax
        call   FillColumn
        pop    eax
L40d2ab:
        ret
    }
}
// 0x40d2b0
__declspec(naked) void DrawWater(void)
{
    __asm {
        sub    ebx, 4
        cmp    ebx, 0x18
        jge    L40d2bd
        mov    ebx, 0x18
L40d2bd:
        mov    dh, byte ptr [eax]
        mov    dl, byte ptr [eax + 3]
        mov    eax, 0x1df
        sub    eax, ebx
        imul   eax, eax, 0x20c
        add    eax, ecx
        movsx  ecx, word ptr [ebp]
        cmp    cx, bx
        jle    L40d2e8
        mov    word ptr [ebp], bx
        sub    cx, bx
        push   eax
        call   FillColumn
        pop    eax
L40d2e8:
        add    ebp, 2
        add    eax, 1
        movsx  ecx, word ptr [ebp]
        cmp    cx, bx
        jle    L40d305
        mov    word ptr [ebp], bx
        sub    cx, bx
        push   eax
        call   FillColumn
        pop    eax
L40d305:
        add    ebp, 2
        sub    ebx, 1
        add    eax, 0x20d
        movsx  ecx, word ptr [ebp]
        cmp    cx, bx
        jle    L40d336
        mov    word ptr [ebp], bx
        sub    cx, bx
        push   eax
        mov    byte ptr [esi + eax], 0x20
        mov    byte ptr [edi + eax], dl
        dec    ecx
        je     L40d335
        sub    eax, 0x20c
        call   FillColumn
L40d335:
        pop    eax
L40d336:
        add    ebp, 2
        add    eax, 1
        movsx  ecx, word ptr [ebp]
        cmp    cx, bx
        jle    L40d362
        mov    word ptr [ebp], bx
        sub    cx, bx
        push   eax
        mov    byte ptr [esi + eax], 0x20
        mov    byte ptr [edi + eax], dl
        dec    ecx
        je     L40d361
        sub    eax, 0x20c
        call   FillColumn
L40d361:
        pop    eax
L40d362:
        add    ebp, 2
        add    ebx, 1
        sub    eax, 0x20b
        movsx  ecx, word ptr [ebp]
        cmp    cx, bx
        jle    L40d384
        mov    word ptr [ebp], bx
        sub    cx, bx
        push   eax
        call   FillColumn
        pop    eax
L40d384:
        add    ebp, 2
        add    eax, 1
        movsx  ecx, word ptr [ebp]
        cmp    cx, bx
        jle    L40d3a1
        mov    word ptr [ebp], bx
        sub    cx, bx
        push   eax
        call   FillColumn
        pop    eax
L40d3a1:
        ret
    }
}
// 0x40d3b0
__declspec(naked) void DrawScorched(void)
{
    __asm {
        cmp    ebx, 0x18
        jge    L40d3bb
        call   DrawClipped
        ret
L40d3bb:
        sub    ebx, 4
        mov    dh, byte ptr [eax]
        mov    dl, byte ptr [eax + 3]
        mov    eax, 0x1df
        sub    eax, ebx
        imul   eax, eax, 0x20c
        add    eax, ecx
        push   dx
        and    dh, 0x1f
        shr    dh, 1
        or     dh, 0x60
        ror    edx, 0x10
        pop    dx
        movsx  ecx, word ptr [ebp]
        cmp    cx, bx
        jle    L40d43c
        mov    word ptr [ebp], bx
        sub    cx, bx
        push   eax
        push   edx
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L40d43a
        sub    eax, 0x20c
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L40d43a
        ror    edx, 0x10
        sub    eax, 0x20c
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L40d43a
        sub    eax, 0x20c
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L40d43a
        ror    edx, 0x10
        sub    eax, 0x20c
        call   FillColumn
L40d43a:
        pop    edx
        pop    eax
L40d43c:
        add    ebp, 2
        add    eax, 1
        movsx  ecx, word ptr [ebp]
        cmp    cx, bx
        jle    L40d47f
        mov    word ptr [ebp], bx
        sub    cx, bx
        push   eax
        push   edx
        ror    edx, 0x10
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L40d47d
        sub    eax, 0x20c
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L40d47d
        ror    edx, 0x10
        sub    eax, 0x20c
        call   FillColumn
L40d47d:
        pop    edx
        pop    eax
L40d47f:
        add    ebp, 2
        sub    ebx, 1
        add    eax, 0x20d
        movsx  ecx, word ptr [ebp]
        cmp    cx, bx
        jle    L40d4f4
        mov    word ptr [ebp], bx
        sub    cx, bx
        push   eax
        push   edx
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L40d4f2
        sub    eax, 0x20c
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L40d4f2
        sub    eax, 0x20c
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L40d4f2
        ror    edx, 0x10
        sub    eax, 0x20c
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L40d4f2
        sub    eax, 0x20c
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L40d4f2
        ror    edx, 0x10
        sub    eax, 0x20c
        call   FillColumn
L40d4f2:
        pop    edx
        pop    eax
L40d4f4:
        add    ebp, 2
        add    eax, 1
        movsx  ecx, word ptr [ebp]
        cmp    cx, bx
        jle    L40d546
        mov    word ptr [ebp], bx
        sub    cx, bx
        push   eax
        push   edx
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L40d544
        ror    edx, 0x10
        sub    eax, 0x20c
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L40d544
        sub    eax, 0x20c
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L40d544
        ror    edx, 0x10
        sub    eax, 0x20c
        call   FillColumn
L40d544:
        pop    edx
        pop    eax
L40d546:
        add    ebp, 2
        add    ebx, 1
        sub    eax, 0x20b
        movsx  ecx, word ptr [ebp]
        cmp    cx, bx
        jle    L40d5ac
        mov    word ptr [ebp], bx
        sub    cx, bx
        push   eax
        push   edx
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L40d5aa
        sub    eax, 0x20c
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L40d5aa
        ror    edx, 0x10
        sub    eax, 0x20c
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L40d5aa
        sub    eax, 0x20c
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L40d5aa
        ror    edx, 0x10
        sub    eax, 0x20c
        call   FillColumn
L40d5aa:
        pop    edx
        pop    eax
L40d5ac:
        add    ebp, 2
        add    eax, 1
        movsx  ecx, word ptr [ebp]
        cmp    cx, bx
        jle    L40d5ef
        mov    word ptr [ebp], bx
        sub    cx, bx
        push   eax
        push   edx
        ror    edx, 0x10
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L40d5ed
        sub    eax, 0x20c
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L40d5ed
        ror    edx, 0x10
        sub    eax, 0x20c
        call   FillColumn
L40d5ed:
        pop    edx
        pop    eax
L40d5ef:
        ret
    }
}
// 0x40d5f0
__declspec(naked) void DrawBurning(void)
{
    __asm {
        cmp    ebx, 0x18
        jge    L40d5fb
        call   DrawClipped
        ret
L40d5fb:
        movsx  dx, byte ptr [eax + 4]
        add    edx, dword ptr [g_nFrame]
        and    dl, 7
        add    dl, 0x14
        mov    byte ptr [s_byFlameColor], dl
        mov    dh, byte ptr [eax]
        mov    dl, byte ptr [eax + 3]
        movsx  eax, byte ptr [eax + 8]
        neg    eax
        add    eax, ebx
        cmp    eax, 0x18
        jg     L40d629
        mov    eax, 0x18
L40d629:
        mov    word ptr [s_wFlameTop], ax
        neg    eax
        add    eax, 0x1df
        imul   eax, eax, 0x20c
        add    eax, ecx
        mov    dword ptr [s_nFlameRow], eax
        mov    eax, 0x1df
        sub    eax, ebx
        imul   eax, eax, 0x20c
        add    eax, ecx
        movsx  ecx, word ptr [ebp]
        cmp    cx, bx
        jle    L40d66b
        mov    word ptr [ebp], bx
        sub    cx, bx
        push   eax
        call   FillColumn
        pop    eax
        mov    ecx, ebx
L40d66b:
        cmp    cx, word ptr [s_wFlameTop]
        jle    L40d6a8
        xchg   dword ptr [s_nFlameRow], eax
        xchg   word ptr [s_wFlameTop], bx
        xchg   byte ptr [s_byFlameColor], dh
        mov    word ptr [ebp], bx
        sub    cx, bx
        push   eax
        call   FillColumn
        pop    eax
        xchg   dword ptr [s_nFlameRow], eax
        xchg   word ptr [s_wFlameTop], bx
        xchg   byte ptr [s_byFlameColor], dh
L40d6a8:
        add    ebp, 2
        add    eax, 1
        add    dword ptr [s_nFlameRow], 1
        movsx  ecx, word ptr [ebp]
        cmp    cx, bx
        jle    L40d6ce
        mov    word ptr [ebp], bx
        sub    cx, bx
        push   eax
        call   FillColumn
        pop    eax
        mov    ecx, ebx
L40d6ce:
        cmp    cx, word ptr [s_wFlameTop]
        jle    L40d70b
        xchg   dword ptr [s_nFlameRow], eax
        xchg   word ptr [s_wFlameTop], bx
        xchg   byte ptr [s_byFlameColor], dh
        mov    word ptr [ebp], bx
        sub    cx, bx
        push   eax
        call   FillColumn
        pop    eax
        xchg   dword ptr [s_nFlameRow], eax
        xchg   word ptr [s_wFlameTop], bx
        xchg   byte ptr [s_byFlameColor], dh
L40d70b:
        add    ebp, 2
        add    eax, 1
        add    dword ptr [s_nFlameRow], 0x20d
        sub    word ptr [s_wFlameTop], 1
        movsx  ecx, word ptr [ebp]
        cmp    cx, bx
        jle    L40d73c
        mov    word ptr [ebp], bx
        sub    cx, bx
        push   eax
        call   FillColumn
        pop    eax
        mov    ecx, ebx
L40d73c:
        cmp    cx, word ptr [s_wFlameTop]
        jle    L40d779
        xchg   dword ptr [s_nFlameRow], eax
        xchg   word ptr [s_wFlameTop], bx
        xchg   byte ptr [s_byFlameColor], dh
        mov    word ptr [ebp], bx
        sub    cx, bx
        push   eax
        call   FillColumn
        pop    eax
        xchg   dword ptr [s_nFlameRow], eax
        xchg   word ptr [s_wFlameTop], bx
        xchg   byte ptr [s_byFlameColor], dh
L40d779:
        add    ebp, 2
        add    eax, 1
        add    dword ptr [s_nFlameRow], 1
        movsx  ecx, word ptr [ebp]
        cmp    cx, bx
        jle    L40d79f
        mov    word ptr [ebp], bx
        sub    cx, bx
        push   eax
        call   FillColumn
        pop    eax
        mov    ecx, ebx
L40d79f:
        cmp    cx, word ptr [s_wFlameTop]
        jle    L40d7dc
        xchg   dword ptr [s_nFlameRow], eax
        xchg   word ptr [s_wFlameTop], bx
        xchg   byte ptr [s_byFlameColor], dh
        mov    word ptr [ebp], bx
        sub    cx, bx
        push   eax
        call   FillColumn
        pop    eax
        xchg   dword ptr [s_nFlameRow], eax
        xchg   word ptr [s_wFlameTop], bx
        xchg   byte ptr [s_byFlameColor], dh
L40d7dc:
        add    ebp, 2
        add    eax, 1
        add    word ptr [s_wFlameTop], 1
        sub    dword ptr [s_nFlameRow], 0x20b
        movsx  ecx, word ptr [ebp]
        cmp    cx, bx
        jle    L40d80d
        mov    word ptr [ebp], bx
        sub    cx, bx
        push   eax
        call   FillColumn
        pop    eax
        mov    ecx, ebx
L40d80d:
        cmp    cx, word ptr [s_wFlameTop]
        jle    L40d84a
        xchg   dword ptr [s_nFlameRow], eax
        xchg   word ptr [s_wFlameTop], bx
        xchg   byte ptr [s_byFlameColor], dh
        mov    word ptr [ebp], bx
        sub    cx, bx
        push   eax
        call   FillColumn
        pop    eax
        xchg   dword ptr [s_nFlameRow], eax
        xchg   word ptr [s_wFlameTop], bx
        xchg   byte ptr [s_byFlameColor], dh
L40d84a:
        add    ebp, 2
        add    eax, 1
        add    dword ptr [s_nFlameRow], 1
        movsx  ecx, word ptr [ebp]
        cmp    cx, bx
        jle    L40d870
        mov    word ptr [ebp], bx
        sub    cx, bx
        push   eax
        call   FillColumn
        pop    eax
        mov    ecx, ebx
L40d870:
        cmp    cx, word ptr [s_wFlameTop]
        jle    L40d8ad
        xchg   dword ptr [s_nFlameRow], eax
        xchg   word ptr [s_wFlameTop], bx
        xchg   byte ptr [s_byFlameColor], dh
        mov    word ptr [ebp], bx
        sub    cx, bx
        push   eax
        call   FillColumn
        pop    eax
        xchg   dword ptr [s_nFlameRow], eax
        xchg   word ptr [s_wFlameTop], bx
        xchg   byte ptr [s_byFlameColor], dh
L40d8ad:
        ret
    }
}
// 0x40d8b0
__declspec(naked) void DrawGrowth(void)
{
    __asm {
        cmp    ebx, 0x18
        jge    L40d8bb
        call   DrawClipped
        ret
L40d8bb:
        sub    ebx, 6
        mov    dh, byte ptr [eax]
        mov    dl, byte ptr [eax + 3]
        mov    eax, 0x1df
        sub    eax, ebx
        imul   eax, eax, 0x20c
        add    eax, ecx
        push   dx
        ror    edx, 0x10
        pop    dx
        and    dh, 0x1f
        shr    dh, 2
        or     dh, 0x40
        movsx  ecx, word ptr [ebp]
        cmp    cx, bx
        jle    L40d934
        mov    word ptr [ebp], bx
        sub    cx, bx
        push   eax
        push   edx
        add    dh, 5
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L40d932
        sub    dh, 1
        sub    eax, 0x20c
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L40d932
        sub    dh, 1
        sub    eax, 0x20c
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L40d932
        ror    edx, 0x10
        sub    eax, 0x20c
        call   FillColumn
L40d932:
        pop    edx
        pop    eax
L40d934:
        add    ebp, 2
        add    eax, 1
        movsx  ecx, word ptr [ebp]
        cmp    cx, bx
        jle    L40d99e
        mov    word ptr [ebp], bx
        sub    cx, bx
        push   eax
        push   edx
        add    dh, 4
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L40d99c
        sub    dh, 1
        sub    eax, 0x20c
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L40d99c
        sub    dh, 1
        sub    eax, 0x20c
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L40d99c
        sub    dh, 1
        sub    eax, 0x20c
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L40d99c
        ror    edx, 0x10
        sub    eax, 0x20c
        call   FillColumn
L40d99c:
        pop    edx
        pop    eax
L40d99e:
        add    ebp, 2
        sub    ebx, 1
        add    eax, 0x20d
        movsx  ecx, word ptr [ebp]
        cmp    cx, bx
        jle    L40da1f
        mov    word ptr [ebp], bx
        sub    cx, bx
        push   eax
        push   edx
        add    dh, 4
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L40da1d
        sub    dh, 1
        sub    eax, 0x20c
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L40da1d
        sub    dh, 1
        sub    eax, 0x20c
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L40da1d
        sub    dh, 1
        sub    eax, 0x20c
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L40da1d
        sub    dh, 1
        sub    eax, 0x20c
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L40da1d
        ror    edx, 0x10
        sub    eax, 0x20c
        call   FillColumn
L40da1d:
        pop    edx
        pop    eax
L40da1f:
        add    ebp, 2
        add    eax, 1
        movsx  ecx, word ptr [ebp]
        cmp    cx, bx
        jle    L40da98
        mov    word ptr [ebp], bx
        sub    cx, bx
        push   eax
        push   edx
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L40da96
        add    dh, 4
        sub    eax, 0x20c
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L40da96
        sub    dh, 1
        sub    eax, 0x20c
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L40da96
        sub    dh, 1
        sub    eax, 0x20c
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L40da96
        sub    dh, 1
        sub    eax, 0x20c
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L40da96
        ror    edx, 0x10
        sub    eax, 0x20c
        call   FillColumn
L40da96:
        pop    edx
        pop    eax
L40da98:
        add    ebp, 2
        add    ebx, 1
        sub    eax, 0x20b
        movsx  ecx, word ptr [ebp]
        cmp    cx, bx
        jle    L40db07
        mov    word ptr [ebp], bx
        sub    cx, bx
        push   eax
        push   edx
        add    dh, 4
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L40db05
        sub    dh, 1
        sub    eax, 0x20c
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L40db05
        sub    dh, 1
        sub    eax, 0x20c
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L40db05
        sub    dh, 1
        sub    eax, 0x20c
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L40db05
        ror    edx, 0x10
        sub    eax, 0x20c
        call   FillColumn
L40db05:
        pop    edx
        pop    eax
L40db07:
        add    ebp, 2
        add    eax, 1
        movsx  ecx, word ptr [ebp]
        cmp    cx, bx
        jle    L40db5f
        mov    word ptr [ebp], bx
        sub    cx, bx
        push   eax
        push   edx
        add    dh, 5
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L40db5d
        sub    dh, 1
        sub    eax, 0x20c
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L40db5d
        sub    dh, 1
        sub    eax, 0x20c
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L40db5d
        ror    edx, 0x10
        sub    eax, 0x20c
        call   FillColumn
L40db5d:
        pop    edx
        pop    eax
L40db5f:
        ret
    }
}
// 0x40db60
__declspec(naked) void DrawGrowth2(void)
{
    __asm {
        cmp    ebx, 0x18
        jge    L40db6b
        call   DrawClipped
        ret
L40db6b:
        sub    ebx, 4
        mov    dh, byte ptr [eax]
        mov    dl, byte ptr [eax + 3]
        mov    eax, 0x1df
        sub    eax, ebx
        imul   eax, eax, 0x20c
        add    eax, ecx
        push   dx
        ror    edx, 0x10
        pop    dx
        and    dh, 0x1f
        shr    dh, 2
        or     dh, 0x40
        movsx  ecx, word ptr [ebp]
        cmp    cx, bx
        jle    L40dbf6
        mov    word ptr [ebp], bx
        sub    cx, bx
        push   eax
        push   edx
        add    dh, 4
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L40dbf4
        sub    dh, 2
        sub    eax, 0x20c
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L40dbf4
        add    dh, 2
        sub    eax, 0x20c
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L40dbf4
        sub    dh, 2
        sub    eax, 0x20c
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L40dbf4
        ror    edx, 0x10
        sub    eax, 0x20c
        call   FillColumn
L40dbf4:
        pop    edx
        pop    eax
L40dbf6:
        add    ebp, 2
        add    eax, 1
        movsx  ecx, word ptr [ebp]
        cmp    cx, bx
        jle    L40dc60
        mov    word ptr [ebp], bx
        sub    cx, bx
        push   eax
        push   edx
        add    dh, 2
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L40dc5e
        add    dh, 2
        sub    eax, 0x20c
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L40dc5e
        sub    dh, 2
        sub    eax, 0x20c
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L40dc5e
        add    dh, 2
        sub    eax, 0x20c
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L40dc5e
        ror    edx, 0x10
        sub    eax, 0x20c
        call   FillColumn
L40dc5e:
        pop    edx
        pop    eax
L40dc60:
        add    ebp, 2
        sub    ebx, 1
        add    eax, 0x20d
        movsx  ecx, word ptr [ebp]
        cmp    cx, bx
        jle    L40dce1
        mov    word ptr [ebp], bx
        sub    cx, bx
        push   eax
        push   edx
        add    dh, 2
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L40dcdf
        add    dh, 2
        sub    eax, 0x20c
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L40dcdf
        sub    dh, 2
        sub    eax, 0x20c
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L40dcdf
        add    dh, 2
        sub    eax, 0x20c
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L40dcdf
        sub    dh, 2
        sub    eax, 0x20c
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L40dcdf
        ror    edx, 0x10
        sub    eax, 0x20c
        call   FillColumn
L40dcdf:
        pop    edx
        pop    eax
L40dce1:
        add    ebp, 2
        add    eax, 1
        movsx  ecx, word ptr [ebp]
        cmp    cx, bx
        jle    L40dd5d
        mov    word ptr [ebp], bx
        sub    cx, bx
        push   eax
        push   edx
        add    dh, 4
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L40dd5b
        sub    dh, 2
        sub    eax, 0x20c
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L40dd5b
        add    dh, 2
        sub    eax, 0x20c
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L40dd5b
        sub    dh, 2
        sub    eax, 0x20c
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L40dd5b
        add    dh, 2
        sub    eax, 0x20c
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L40dd5b
        ror    edx, 0x10
        sub    eax, 0x20c
        call   FillColumn
L40dd5b:
        pop    edx
        pop    eax
L40dd5d:
        add    ebp, 2
        add    ebx, 1
        sub    eax, 0x20b
        movsx  ecx, word ptr [ebp]
        cmp    cx, bx
        jle    L40ddcc
        mov    word ptr [ebp], bx
        sub    cx, bx
        push   eax
        push   edx
        add    dh, 4
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L40ddca
        sub    dh, 2
        sub    eax, 0x20c
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L40ddca
        add    dh, 2
        sub    eax, 0x20c
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L40ddca
        sub    dh, 2
        sub    eax, 0x20c
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L40ddca
        ror    edx, 0x10
        sub    eax, 0x20c
        call   FillColumn
L40ddca:
        pop    edx
        pop    eax
L40ddcc:
        add    ebp, 2
        add    eax, 1
        movsx  ecx, word ptr [ebp]
        cmp    cx, bx
        jle    L40de36
        mov    word ptr [ebp], bx
        sub    cx, bx
        push   eax
        push   edx
        add    dh, 2
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L40de34
        sub    dh, 2
        sub    eax, 0x20c
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L40de34
        add    dh, 2
        sub    eax, 0x20c
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L40de34
        sub    dh, 2
        sub    eax, 0x20c
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L40de34
        ror    edx, 0x10
        sub    eax, 0x20c
        call   FillColumn
L40de34:
        pop    edx
        pop    eax
L40de36:
        ret
    }
}
// 0x40de40
__declspec(naked) void DrawTown(void)
{
    __asm {
        cmp    ebx, 0x18
        jge    L40de4b
        call   DrawClipped
        ret
L40de4b:
        sub    ebx, 6
        mov    dh, byte ptr [eax]
        mov    dl, byte ptr [eax + 3]
        mov    eax, 0x1df
        sub    eax, ebx
        imul   eax, eax, 0x20c
        add    eax, ecx
        push   dx
        ror    edx, 0x10
        pop    dx
        and    dh, 0x1f
        shr    dh, 1
        or     dh, 0x30
        movsx  ecx, word ptr [ebp]
        cmp    cx, bx
        jle    L40deca
        mov    word ptr [ebp], bx
        sub    cx, bx
        push   eax
        push   edx
        mov    byte ptr [esi + eax], 0x14
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L40dec8
        sub    eax, 0x20c
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L40dec8
        sub    eax, 0x20c
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L40dec8
        sub    eax, 0x20c
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L40dec8
        ror    edx, 0x10
        sub    eax, 0x20c
        call   FillColumn
L40dec8:
        pop    edx
        pop    eax
L40deca:
        add    ebp, 2
        add    eax, 1
        movsx  ecx, word ptr [ebp]
        cmp    cx, bx
        jle    L40df29
        mov    word ptr [ebp], bx
        sub    cx, bx
        push   eax
        push   edx
        mov    byte ptr [esi + eax], 0x14
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L40df27
        sub    eax, 0x20c
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L40df27
        sub    eax, 0x20c
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L40df27
        sub    eax, 0x20c
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L40df27
        ror    edx, 0x10
        sub    eax, 0x20c
        call   FillColumn
L40df27:
        pop    edx
        pop    eax
L40df29:
        add    ebp, 2
        sub    ebx, 1
        add    eax, 0x20d
        movsx  ecx, word ptr [ebp]
        cmp    cx, bx
        jle    L40df9e
        mov    word ptr [ebp], bx
        sub    cx, bx
        push   eax
        push   edx
        mov    byte ptr [esi + eax], 0x14
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L40df9c
        sub    eax, 0x20c
        mov    byte ptr [esi + eax], 0x12
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L40df9c
        sub    eax, 0x20c
        mov    byte ptr [esi + eax], 0x14
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L40df9c
        sub    eax, 0x20c
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L40df9c
        sub    eax, 0x20c
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L40df9c
        ror    edx, 0x10
        sub    eax, 0x20c
        call   FillColumn
L40df9c:
        pop    edx
        pop    eax
L40df9e:
        add    ebp, 2
        add    eax, 1
        sub    dh, 8
        movsx  ecx, word ptr [ebp]
        cmp    cx, bx
        jle    L40e011
        mov    word ptr [ebp], bx
        sub    cx, bx
        push   eax
        push   edx
        mov    byte ptr [esi + eax], 0x14
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L40e00f
        sub    eax, 0x20c
        mov    byte ptr [esi + eax], 0x12
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L40e00f
        sub    eax, 0x20c
        mov    byte ptr [esi + eax], 0x14
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L40e00f
        sub    eax, 0x20c
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L40e00f
        sub    eax, 0x20c
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L40e00f
        ror    edx, 0x10
        sub    eax, 0x20c
        call   FillColumn
L40e00f:
        pop    edx
        pop    eax
L40e011:
        add    ebp, 2
        add    ebx, 1
        sub    eax, 0x20b
        movsx  ecx, word ptr [ebp]
        cmp    cx, bx
        jle    L40e075
        mov    word ptr [ebp], bx
        sub    cx, bx
        push   eax
        push   edx
        mov    byte ptr [esi + eax], 0x14
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L40e073
        sub    eax, 0x20c
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L40e073
        sub    eax, 0x20c
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L40e073
        sub    eax, 0x20c
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L40e073
        ror    edx, 0x10
        sub    eax, 0x20c
        call   FillColumn
L40e073:
        pop    edx
        pop    eax
L40e075:
        add    ebp, 2
        add    eax, 1
        movsx  ecx, word ptr [ebp]
        cmp    cx, bx
        jle    L40e0d4
        mov    word ptr [ebp], bx
        sub    cx, bx
        push   eax
        push   edx
        mov    byte ptr [esi + eax], 0x14
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L40e0d2
        sub    eax, 0x20c
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L40e0d2
        sub    eax, 0x20c
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L40e0d2
        sub    eax, 0x20c
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L40e0d2
        ror    edx, 0x10
        sub    eax, 0x20c
        call   FillColumn
L40e0d2:
        pop    edx
        pop    eax
L40e0d4:
        ret
    }
}
// 0x40e0e0
__declspec(naked) void DrawRoad(void)
{
    __asm {
        cmp    ebx, 0x18
        jge    L40e0eb
        call   DrawClipped
        ret
L40e0eb:
        sub    ebx, 5
        mov    dh, byte ptr [eax]
        mov    dl, byte ptr [eax + 3]
        mov    eax, 0x1df
        sub    eax, ebx
        imul   eax, eax, 0x20c
        add    eax, ecx
        push   dx
        ror    edx, 0x10
        pop    dx
        and    dh, 0x1f
        shr    dh, 1
        or     dh, 0x20
        movsx  ecx, word ptr [ebp]
        cmp    cx, bx
        jle    L40e178
        mov    word ptr [ebp], bx
        sub    cx, bx
        push   eax
        push   edx
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L40e176
        sub    eax, 0x20c
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L40e176
        sub    eax, 0x20c
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L40e176
        sub    eax, 0x20c
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L40e176
        sub    eax, 0x20c
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L40e176
        ror    edx, 0x10
        sub    eax, 0x20c
        call   FillColumn
L40e176:
        pop    edx
        pop    eax
L40e178:
        add    ebp, 2
        add    eax, 1
        movsx  ecx, word ptr [ebp]
        cmp    cx, bx
        jle    L40e1e5
        mov    word ptr [ebp], bx
        sub    cx, bx
        push   eax
        push   edx
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L40e1e3
        sub    eax, 0x20c
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L40e1e3
        sub    eax, 0x20c
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L40e1e3
        sub    eax, 0x20c
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L40e1e3
        sub    eax, 0x20c
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L40e1e3
        ror    edx, 0x10
        sub    eax, 0x20c
        call   FillColumn
L40e1e3:
        pop    edx
        pop    eax
L40e1e5:
        add    ebp, 2
        add    eax, 1
        movsx  ecx, word ptr [ebp]
        cmp    cx, bx
        jle    L40e252
        mov    word ptr [ebp], bx
        sub    cx, bx
        push   eax
        push   edx
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L40e250
        sub    eax, 0x20c
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L40e250
        sub    eax, 0x20c
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L40e250
        sub    eax, 0x20c
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L40e250
        sub    eax, 0x20c
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L40e250
        ror    edx, 0x10
        sub    eax, 0x20c
        call   FillColumn
L40e250:
        pop    edx
        pop    eax
L40e252:
        add    ebp, 2
        add    eax, 1
        movsx  ecx, word ptr [ebp]
        cmp    cx, bx
        jle    L40e2bf
        mov    word ptr [ebp], bx
        sub    cx, bx
        push   eax
        push   edx
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L40e2bd
        sub    eax, 0x20c
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L40e2bd
        sub    eax, 0x20c
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L40e2bd
        sub    eax, 0x20c
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L40e2bd
        sub    eax, 0x20c
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L40e2bd
        ror    edx, 0x10
        sub    eax, 0x20c
        call   FillColumn
L40e2bd:
        pop    edx
        pop    eax
L40e2bf:
        add    ebp, 2
        add    eax, 1
        movsx  ecx, word ptr [ebp]
        cmp    cx, bx
        jle    L40e32c
        mov    word ptr [ebp], bx
        sub    cx, bx
        push   eax
        push   edx
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L40e32a
        sub    eax, 0x20c
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L40e32a
        sub    eax, 0x20c
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L40e32a
        sub    eax, 0x20c
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L40e32a
        sub    eax, 0x20c
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L40e32a
        ror    edx, 0x10
        sub    eax, 0x20c
        call   FillColumn
L40e32a:
        pop    edx
        pop    eax
L40e32c:
        add    ebp, 2
        add    eax, 1
        movsx  ecx, word ptr [ebp]
        cmp    cx, bx
        jle    L40e399
        mov    word ptr [ebp], bx
        sub    cx, bx
        push   eax
        push   edx
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L40e397
        sub    eax, 0x20c
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L40e397
        sub    eax, 0x20c
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L40e397
        sub    eax, 0x20c
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L40e397
        sub    eax, 0x20c
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L40e397
        ror    edx, 0x10
        sub    eax, 0x20c
        call   FillColumn
L40e397:
        pop    edx
        pop    eax
L40e399:
        ret
    }
}
// 0x40e3a0  fills ecx rows of one column, going down the screen from offset eax: dh into the
// terrain view, dl into the depth view.
// The original is 0x94 unrolled steps entered with a computed jump at (0x94 - ecx) * 11 bytes
// in. QUIRK: with ecx over 0x94 it would jump in front of the steps and run whatever code is
// there; this loop simply fills all the rows. eax and ecx are not preserved by the original
// either (the callers save eax and reload ecx).
__declspec(naked) void FillColumn(void)
{
    __asm {
        test   ecx, ecx
        jle    done
fill:
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        sub    eax, 0x20c
        dec    ecx
        jnz    fill
done:
        ret
    }
}

} // extern "C"
