// terrain.cpp - the terrain renderer's hand-written assembly (original 0x4145b0-0x414d3f and
// 0x4162f0-0x417b1f, in the module of render.cpp).
//
// The function bodies were generated from the disassembly with tools/asm2inline.py
// (asm/terrain.asm + asm/terrain.json); only FillColumn is written by hand. The code is 1.1b's
// terrain.asm with two more cell types (paved, peak) and the views' real pitch
// (g_nViewPitch) in place of the fixed row length; the views are top-down now.
//
// Register use inside the module:
//   eax  the Cell, then the offset of the pixel in the two views
//   esi  g_pTerrainBits          edi  g_pDepthBits
//   ebp  &g_nHorizon[sx]         ebx  top row of the cell (sy - drawHeight)
//   ecx  sx, then the row count  dh   colour (Cell.shade)   dl  depth (Cell.depth)
//
// QUIRK: DrawCell reads Cell.drawHeight with movsx, so a drawn height over 127 would wrap
// negative (heights stop at 127, so it cannot happen).
//
// The routines per cell type draw a small diamond of columns (the type decides its shape and
// colouring); DrawBurning adds flames whose colour cycles with g_nFrame. DrawClipped draws a
// cell whose top is above row 0x18 as a flat cell at row 0x18.

#include "blast.h"
#include "terrain.h"

extern "C" {
void DrawClipped(void);     void DrawLand(void);        void DrawWater(void);
void DrawScorched(void);    void DrawBurning(void);     void DrawGrowth(void);
void DrawGrowth2(void);     void DrawTown(void);        void DrawRoad(void);
void DrawPaved(void);       void DrawPeak(void);        void FillColumn(void);
}

// 0x4539c8  drawing routine per Cell.type
static void (*s_pfnDrawType[10])(void) = {
    DrawLand, DrawWater, DrawScorched, DrawBurning, DrawGrowth, DrawGrowth2, DrawTown, DrawRoad,
    DrawPaved, DrawPeak,
};

// Flame state of DrawBurning, swapped in and out of registers with xchg.
static BYTE  s_byFlameColor;        // 0x49b998
static short s_wFlameTop;           // 0x49b99c
static int   s_nFlameRow;           // 0x49b9a0

extern "C" {

// 0x4145b0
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
        cmp    byte ptr [eax + 9], 0
        jne    L414605
        cmp    word ptr [eax + 0xc], 0x18
        jl     L414605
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
        movsx  ecx, word ptr [eax + 0xc]
        neg    ebx
        add    ebx, ecx
        movsx  ecx, word ptr [eax + 0xa]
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
L414605:
        pop    eax
        pop    edi
        pop    esi
        pop    ebx
        pop    ebp
        ret
    }
}
// 0x414610
__declspec(naked) void DrawClipped(void)
{
    __asm {
        mov    ebx, 0x18
        mov    dh, byte ptr [eax]
        mov    dl, byte ptr [eax + 3]
        mov    eax, ebx
        imul   eax, dword ptr [g_nViewPitch]
        add    eax, ecx
        movsx  ecx, word ptr [ebp]
        cmp    cx, bx
        jle    L41463c
        mov    word ptr [ebp], bx
        sub    cx, bx
        push   eax
        call   FillColumn
        pop    eax
L41463c:
        add    ebp, 2
        add    eax, 1
        movsx  ecx, word ptr [ebp]
        cmp    cx, bx
        jle    L414659
        mov    word ptr [ebp], bx
        sub    cx, bx
        push   eax
        call   FillColumn
        pop    eax
L414659:
        add    ebp, 2
        sub    ebx, 1
        sub    eax, dword ptr [g_nPitchLess1]
        movsx  ecx, word ptr [ebp]
        cmp    cx, bx
        jle    L41467c
        mov    word ptr [ebp], bx
        sub    cx, bx
        push   eax
        call   FillColumn
        pop    eax
L41467c:
        add    ebp, 2
        add    eax, 1
        movsx  ecx, word ptr [ebp]
        cmp    cx, bx
        jle    L414699
        mov    word ptr [ebp], bx
        sub    cx, bx
        push   eax
        call   FillColumn
        pop    eax
L414699:
        add    ebp, 2
        add    ebx, 1
        add    eax, dword ptr [g_nPitchPlus1]
        movsx  ecx, word ptr [ebp]
        cmp    cx, bx
        jle    L4146bc
        mov    word ptr [ebp], bx
        sub    cx, bx
        push   eax
        call   FillColumn
        pop    eax
L4146bc:
        add    ebp, 2
        add    eax, 1
        movsx  ecx, word ptr [ebp]
        cmp    cx, bx
        jle    L4146d9
        mov    word ptr [ebp], bx
        sub    cx, bx
        push   eax
        call   FillColumn
        pop    eax
L4146d9:
        ret
    }
}
// 0x4162f0
__declspec(naked) void DrawLand(void)
{
    __asm {
        sub    ebx, 4
        cmp    ebx, 0x18
        jge    L4162fd
        mov    ebx, 0x18
L4162fd:
        mov    dh, byte ptr [eax]
        mov    dl, byte ptr [eax + 3]
        mov    eax, ebx
        imul   eax, dword ptr [g_nViewPitch]
        add    eax, ecx
        movsx  ecx, word ptr [ebp]
        cmp    cx, bx
        jle    L416324
        mov    word ptr [ebp], bx
        sub    cx, bx
        push   eax
        call   FillColumn
        pop    eax
L416324:
        add    ebp, 2
        add    eax, 1
        movsx  ecx, word ptr [ebp]
        cmp    cx, bx
        jle    L416341
        mov    word ptr [ebp], bx
        sub    cx, bx
        push   eax
        call   FillColumn
        pop    eax
L416341:
        add    ebp, 2
        sub    ebx, 1
        sub    eax, dword ptr [g_nPitchLess1]
        movsx  ecx, word ptr [ebp]
        cmp    cx, bx
        jle    L416364
        mov    word ptr [ebp], bx
        sub    cx, bx
        push   eax
        call   FillColumn
        pop    eax
L416364:
        add    ebp, 2
        add    eax, 1
        movsx  ecx, word ptr [ebp]
        cmp    cx, bx
        jle    L416381
        mov    word ptr [ebp], bx
        sub    cx, bx
        push   eax
        call   FillColumn
        pop    eax
L416381:
        add    ebp, 2
        add    ebx, 1
        add    eax, dword ptr [g_nPitchPlus1]
        movsx  ecx, word ptr [ebp]
        cmp    cx, bx
        jle    L4163a4
        mov    word ptr [ebp], bx
        sub    cx, bx
        push   eax
        call   FillColumn
        pop    eax
L4163a4:
        add    ebp, 2
        add    eax, 1
        movsx  ecx, word ptr [ebp]
        cmp    cx, bx
        jle    L4163c1
        mov    word ptr [ebp], bx
        sub    cx, bx
        push   eax
        call   FillColumn
        pop    eax
L4163c1:
        ret
    }
}
// 0x4163d0
__declspec(naked) void DrawWater(void)
{
    __asm {
        sub    ebx, 4
        cmp    ebx, 0x18
        jge    L4163dd
        mov    ebx, 0x18
L4163dd:
        mov    dh, byte ptr [eax]
        mov    dl, byte ptr [eax + 3]
        mov    eax, ebx
        imul   eax, dword ptr [g_nViewPitch]
        add    eax, ecx
        movsx  ecx, word ptr [ebp]
        cmp    cx, bx
        jle    L416404
        mov    word ptr [ebp], bx
        sub    cx, bx
        push   eax
        call   FillColumn
        pop    eax
L416404:
        add    ebp, 2
        add    eax, 1
        movsx  ecx, word ptr [ebp]
        cmp    cx, bx
        jle    L416421
        mov    word ptr [ebp], bx
        sub    cx, bx
        push   eax
        call   FillColumn
        pop    eax
L416421:
        add    ebp, 2
        sub    ebx, 1
        sub    eax, dword ptr [g_nPitchLess1]
        movsx  ecx, word ptr [ebp]
        cmp    cx, bx
        jle    L416454
        mov    word ptr [ebp], bx
        sub    cx, bx
        push   eax
        mov    byte ptr [esi + eax], 0x20
        mov    byte ptr [edi + eax], dl
        dec    ecx
        je     L416453
        add    eax, dword ptr [g_nViewPitch]
        call   FillColumn
L416453:
        pop    eax
L416454:
        add    ebp, 2
        add    eax, 1
        movsx  ecx, word ptr [ebp]
        cmp    cx, bx
        jle    L416481
        mov    word ptr [ebp], bx
        sub    cx, bx
        push   eax
        mov    byte ptr [esi + eax], 0x20
        mov    byte ptr [edi + eax], dl
        dec    ecx
        je     L416480
        add    eax, dword ptr [g_nViewPitch]
        call   FillColumn
L416480:
        pop    eax
L416481:
        add    ebp, 2
        add    ebx, 1
        add    eax, dword ptr [g_nPitchPlus1]
        movsx  ecx, word ptr [ebp]
        cmp    cx, bx
        jle    L4164a4
        mov    word ptr [ebp], bx
        sub    cx, bx
        push   eax
        call   FillColumn
        pop    eax
L4164a4:
        add    ebp, 2
        add    eax, 1
        movsx  ecx, word ptr [ebp]
        cmp    cx, bx
        jle    L4164c1
        mov    word ptr [ebp], bx
        sub    cx, bx
        push   eax
        call   FillColumn
        pop    eax
L4164c1:
        ret
    }
}
// 0x4164d0
__declspec(naked) void DrawScorched(void)
{
    __asm {
        cmp    ebx, 0x18
        jge    L4164db
        call   DrawClipped
        ret
L4164db:
        sub    ebx, 4
        mov    dh, byte ptr [eax]
        mov    dl, byte ptr [eax + 3]
        mov    eax, ebx
        imul   eax, dword ptr [g_nViewPitch]
        add    eax, ecx
        push   dx
        and    dh, 0x1f
        shr    dh, 1
        or     dh, 0x60
        ror    edx, 0x10
        pop    dx
        movsx  ecx, word ptr [ebp]
        cmp    cx, bx
        jle    L41655c
        mov    word ptr [ebp], bx
        sub    cx, bx
        push   eax
        push   edx
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L41655a
        add    eax, dword ptr [g_nViewPitch]
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L41655a
        ror    edx, 0x10
        add    eax, dword ptr [g_nViewPitch]
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L41655a
        add    eax, dword ptr [g_nViewPitch]
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L41655a
        ror    edx, 0x10
        add    eax, dword ptr [g_nViewPitch]
        call   FillColumn
L41655a:
        pop    edx
        pop    eax
L41655c:
        add    ebp, 2
        add    eax, 1
        movsx  ecx, word ptr [ebp]
        cmp    cx, bx
        jle    L4165a1
        mov    word ptr [ebp], bx
        sub    cx, bx
        push   eax
        push   edx
        ror    edx, 0x10
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L41659f
        add    eax, dword ptr [g_nViewPitch]
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L41659f
        ror    edx, 0x10
        add    eax, dword ptr [g_nViewPitch]
        call   FillColumn
L41659f:
        pop    edx
        pop    eax
L4165a1:
        add    ebp, 2
        sub    ebx, 1
        sub    eax, dword ptr [g_nPitchLess1]
        movsx  ecx, word ptr [ebp]
        cmp    cx, bx
        jle    L41661c
        mov    word ptr [ebp], bx
        sub    cx, bx
        push   eax
        push   edx
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L41661a
        add    eax, dword ptr [g_nViewPitch]
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L41661a
        add    eax, dword ptr [g_nViewPitch]
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L41661a
        ror    edx, 0x10
        add    eax, dword ptr [g_nViewPitch]
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L41661a
        add    eax, dword ptr [g_nViewPitch]
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L41661a
        ror    edx, 0x10
        add    eax, dword ptr [g_nViewPitch]
        call   FillColumn
L41661a:
        pop    edx
        pop    eax
L41661c:
        add    ebp, 2
        add    eax, 1
        movsx  ecx, word ptr [ebp]
        cmp    cx, bx
        jle    L416671
        mov    word ptr [ebp], bx
        sub    cx, bx
        push   eax
        push   edx
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L41666f
        ror    edx, 0x10
        add    eax, dword ptr [g_nViewPitch]
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L41666f
        add    eax, dword ptr [g_nViewPitch]
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L41666f
        ror    edx, 0x10
        add    eax, dword ptr [g_nViewPitch]
        call   FillColumn
L41666f:
        pop    edx
        pop    eax
L416671:
        add    ebp, 2
        add    ebx, 1
        add    eax, dword ptr [g_nPitchPlus1]
        movsx  ecx, word ptr [ebp]
        cmp    cx, bx
        jle    L4166dc
        mov    word ptr [ebp], bx
        sub    cx, bx
        push   eax
        push   edx
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L4166da
        add    eax, dword ptr [g_nViewPitch]
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L4166da
        ror    edx, 0x10
        add    eax, dword ptr [g_nViewPitch]
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L4166da
        add    eax, dword ptr [g_nViewPitch]
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L4166da
        ror    edx, 0x10
        add    eax, dword ptr [g_nViewPitch]
        call   FillColumn
L4166da:
        pop    edx
        pop    eax
L4166dc:
        add    ebp, 2
        add    eax, 1
        movsx  ecx, word ptr [ebp]
        cmp    cx, bx
        jle    L416721
        mov    word ptr [ebp], bx
        sub    cx, bx
        push   eax
        push   edx
        ror    edx, 0x10
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L41671f
        add    eax, dword ptr [g_nViewPitch]
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L41671f
        ror    edx, 0x10
        add    eax, dword ptr [g_nViewPitch]
        call   FillColumn
L41671f:
        pop    edx
        pop    eax
L416721:
        ret
    }
}
// 0x416730
__declspec(naked) void DrawBurning(void)
{
    __asm {
        cmp    ebx, 0x18
        jge    L41673b
        call   DrawClipped
        ret
L41673b:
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
        jg     L416769
        mov    eax, 0x18
L416769:
        mov    word ptr [s_wFlameTop], ax
        imul   eax, dword ptr [g_nViewPitch]
        add    eax, ecx
        mov    dword ptr [s_nFlameRow], eax
        mov    eax, ebx
        imul   eax, dword ptr [g_nViewPitch]
        add    eax, ecx
        movsx  ecx, word ptr [ebp]
        cmp    cx, bx
        jle    L4167a1
        mov    word ptr [ebp], bx
        sub    cx, bx
        push   eax
        call   FillColumn
        pop    eax
        mov    ecx, ebx
L4167a1:
        cmp    cx, word ptr [s_wFlameTop]
        jle    L4167de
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
L4167de:
        add    ebp, 2
        add    eax, 1
        add    dword ptr [s_nFlameRow], 1
        movsx  ecx, word ptr [ebp]
        cmp    cx, bx
        jle    L416804
        mov    word ptr [ebp], bx
        sub    cx, bx
        push   eax
        call   FillColumn
        pop    eax
        mov    ecx, ebx
L416804:
        cmp    cx, word ptr [s_wFlameTop]
        jle    L416841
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
L416841:
        add    ebp, 2
        add    eax, 1
        xchg   dword ptr [s_nFlameRow], eax
        sub    eax, dword ptr [g_nPitchLess1]
        xchg   dword ptr [s_nFlameRow], eax
        sub    word ptr [s_wFlameTop], 1
        movsx  ecx, word ptr [ebp]
        cmp    cx, bx
        jle    L41687a
        mov    word ptr [ebp], bx
        sub    cx, bx
        push   eax
        call   FillColumn
        pop    eax
        mov    ecx, ebx
L41687a:
        cmp    cx, word ptr [s_wFlameTop]
        jle    L4168b7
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
L4168b7:
        add    ebp, 2
        add    eax, 1
        add    dword ptr [s_nFlameRow], 1
        movsx  ecx, word ptr [ebp]
        cmp    cx, bx
        jle    L4168dd
        mov    word ptr [ebp], bx
        sub    cx, bx
        push   eax
        call   FillColumn
        pop    eax
        mov    ecx, ebx
L4168dd:
        cmp    cx, word ptr [s_wFlameTop]
        jle    L41691a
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
L41691a:
        add    ebp, 2
        add    eax, 1
        xchg   dword ptr [s_nFlameRow], eax
        add    eax, dword ptr [g_nPitchPlus1]
        xchg   dword ptr [s_nFlameRow], eax
        add    word ptr [s_wFlameTop], 1
        movsx  ecx, word ptr [ebp]
        cmp    cx, bx
        jle    L416953
        mov    word ptr [ebp], bx
        sub    cx, bx
        push   eax
        call   FillColumn
        pop    eax
        mov    ecx, ebx
L416953:
        cmp    cx, word ptr [s_wFlameTop]
        jle    L416990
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
L416990:
        add    ebp, 2
        add    eax, 1
        add    dword ptr [s_nFlameRow], 1
        movsx  ecx, word ptr [ebp]
        cmp    cx, bx
        jle    L4169b6
        mov    word ptr [ebp], bx
        sub    cx, bx
        push   eax
        call   FillColumn
        pop    eax
        mov    ecx, ebx
L4169b6:
        cmp    cx, word ptr [s_wFlameTop]
        jle    L4169f3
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
L4169f3:
        ret
    }
}
// 0x416a00
__declspec(naked) void DrawGrowth(void)
{
    __asm {
        cmp    ebx, 0x18
        jge    L416a0b
        call   DrawClipped
        ret
L416a0b:
        sub    ebx, 6
        mov    dh, byte ptr [eax]
        mov    dl, byte ptr [eax + 3]
        mov    eax, ebx
        imul   eax, dword ptr [g_nViewPitch]
        add    eax, ecx
        push   dx
        ror    edx, 0x10
        pop    dx
        and    dh, 0x1f
        shr    dh, 2
        or     dh, 0x40
        movsx  ecx, word ptr [ebp]
        cmp    cx, bx
        jle    L416a83
        mov    word ptr [ebp], bx
        sub    cx, bx
        push   eax
        push   edx
        add    dh, 5
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L416a81
        sub    dh, 1
        add    eax, dword ptr [g_nViewPitch]
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L416a81
        sub    dh, 1
        add    eax, dword ptr [g_nViewPitch]
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L416a81
        ror    edx, 0x10
        add    eax, dword ptr [g_nViewPitch]
        call   FillColumn
L416a81:
        pop    edx
        pop    eax
L416a83:
        add    ebp, 2
        add    eax, 1
        movsx  ecx, word ptr [ebp]
        cmp    cx, bx
        jle    L416af1
        mov    word ptr [ebp], bx
        sub    cx, bx
        push   eax
        push   edx
        add    dh, 4
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L416aef
        sub    dh, 1
        add    eax, dword ptr [g_nViewPitch]
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L416aef
        sub    dh, 1
        add    eax, dword ptr [g_nViewPitch]
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L416aef
        sub    dh, 1
        add    eax, dword ptr [g_nViewPitch]
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L416aef
        ror    edx, 0x10
        add    eax, dword ptr [g_nViewPitch]
        call   FillColumn
L416aef:
        pop    edx
        pop    eax
L416af1:
        add    ebp, 2
        sub    ebx, 1
        sub    eax, dword ptr [g_nPitchLess1]
        movsx  ecx, word ptr [ebp]
        cmp    cx, bx
        jle    L416b78
        mov    word ptr [ebp], bx
        sub    cx, bx
        push   eax
        push   edx
        add    dh, 4
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L416b76
        sub    dh, 1
        add    eax, dword ptr [g_nViewPitch]
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L416b76
        sub    dh, 1
        add    eax, dword ptr [g_nViewPitch]
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L416b76
        sub    dh, 1
        add    eax, dword ptr [g_nViewPitch]
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L416b76
        sub    dh, 1
        add    eax, dword ptr [g_nViewPitch]
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L416b76
        ror    edx, 0x10
        add    eax, dword ptr [g_nViewPitch]
        call   FillColumn
L416b76:
        pop    edx
        pop    eax
L416b78:
        add    ebp, 2
        add    eax, 1
        movsx  ecx, word ptr [ebp]
        cmp    cx, bx
        jle    L416bf6
        mov    word ptr [ebp], bx
        sub    cx, bx
        push   eax
        push   edx
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L416bf4
        add    dh, 4
        add    eax, dword ptr [g_nViewPitch]
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L416bf4
        sub    dh, 1
        add    eax, dword ptr [g_nViewPitch]
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L416bf4
        sub    dh, 1
        add    eax, dword ptr [g_nViewPitch]
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L416bf4
        sub    dh, 1
        add    eax, dword ptr [g_nViewPitch]
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L416bf4
        ror    edx, 0x10
        add    eax, dword ptr [g_nViewPitch]
        call   FillColumn
L416bf4:
        pop    edx
        pop    eax
L416bf6:
        add    ebp, 2
        add    ebx, 1
        add    eax, dword ptr [g_nPitchPlus1]
        movsx  ecx, word ptr [ebp]
        cmp    cx, bx
        jle    L416c6a
        mov    word ptr [ebp], bx
        sub    cx, bx
        push   eax
        push   edx
        add    dh, 4
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L416c68
        sub    dh, 1
        add    eax, dword ptr [g_nViewPitch]
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L416c68
        sub    dh, 1
        add    eax, dword ptr [g_nViewPitch]
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L416c68
        sub    dh, 1
        add    eax, dword ptr [g_nViewPitch]
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L416c68
        ror    edx, 0x10
        add    eax, dword ptr [g_nViewPitch]
        call   FillColumn
L416c68:
        pop    edx
        pop    eax
L416c6a:
        add    ebp, 2
        add    eax, 1
        movsx  ecx, word ptr [ebp]
        cmp    cx, bx
        jle    L416cc5
        mov    word ptr [ebp], bx
        sub    cx, bx
        push   eax
        push   edx
        add    dh, 5
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L416cc3
        sub    dh, 1
        add    eax, dword ptr [g_nViewPitch]
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L416cc3
        sub    dh, 1
        add    eax, dword ptr [g_nViewPitch]
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L416cc3
        ror    edx, 0x10
        add    eax, dword ptr [g_nViewPitch]
        call   FillColumn
L416cc3:
        pop    edx
        pop    eax
L416cc5:
        ret
    }
}
// 0x416cd0
__declspec(naked) void DrawGrowth2(void)
{
    __asm {
        cmp    ebx, 0x18
        jge    L416cdb
        call   DrawClipped
        ret
L416cdb:
        sub    ebx, 4
        mov    dh, byte ptr [eax]
        mov    dl, byte ptr [eax + 3]
        mov    eax, ebx
        imul   eax, dword ptr [g_nViewPitch]
        add    eax, ecx
        push   dx
        ror    edx, 0x10
        pop    dx
        and    dh, 0x1f
        shr    dh, 2
        or     dh, 0x40
        movsx  ecx, word ptr [ebp]
        cmp    cx, bx
        jle    L416d66
        mov    word ptr [ebp], bx
        sub    cx, bx
        push   eax
        push   edx
        add    dh, 4
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L416d64
        sub    dh, 2
        add    eax, dword ptr [g_nViewPitch]
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L416d64
        add    dh, 2
        add    eax, dword ptr [g_nViewPitch]
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L416d64
        sub    dh, 2
        add    eax, dword ptr [g_nViewPitch]
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L416d64
        ror    edx, 0x10
        add    eax, dword ptr [g_nViewPitch]
        call   FillColumn
L416d64:
        pop    edx
        pop    eax
L416d66:
        add    ebp, 2
        add    eax, 1
        movsx  ecx, word ptr [ebp]
        cmp    cx, bx
        jle    L416dd4
        mov    word ptr [ebp], bx
        sub    cx, bx
        push   eax
        push   edx
        add    dh, 2
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L416dd2
        add    dh, 2
        add    eax, dword ptr [g_nViewPitch]
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L416dd2
        sub    dh, 2
        add    eax, dword ptr [g_nViewPitch]
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L416dd2
        add    dh, 2
        add    eax, dword ptr [g_nViewPitch]
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L416dd2
        ror    edx, 0x10
        add    eax, dword ptr [g_nViewPitch]
        call   FillColumn
L416dd2:
        pop    edx
        pop    eax
L416dd4:
        add    ebp, 2
        sub    ebx, 1
        sub    eax, dword ptr [g_nPitchLess1]
        movsx  ecx, word ptr [ebp]
        cmp    cx, bx
        jle    L416e5b
        mov    word ptr [ebp], bx
        sub    cx, bx
        push   eax
        push   edx
        add    dh, 2
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L416e59
        add    dh, 2
        add    eax, dword ptr [g_nViewPitch]
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L416e59
        sub    dh, 2
        add    eax, dword ptr [g_nViewPitch]
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L416e59
        add    dh, 2
        add    eax, dword ptr [g_nViewPitch]
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L416e59
        sub    dh, 2
        add    eax, dword ptr [g_nViewPitch]
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L416e59
        ror    edx, 0x10
        add    eax, dword ptr [g_nViewPitch]
        call   FillColumn
L416e59:
        pop    edx
        pop    eax
L416e5b:
        add    ebp, 2
        add    eax, 1
        movsx  ecx, word ptr [ebp]
        cmp    cx, bx
        jle    L416edc
        mov    word ptr [ebp], bx
        sub    cx, bx
        push   eax
        push   edx
        add    dh, 4
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L416eda
        sub    dh, 2
        add    eax, dword ptr [g_nViewPitch]
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L416eda
        add    dh, 2
        add    eax, dword ptr [g_nViewPitch]
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L416eda
        sub    dh, 2
        add    eax, dword ptr [g_nViewPitch]
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L416eda
        add    dh, 2
        add    eax, dword ptr [g_nViewPitch]
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L416eda
        ror    edx, 0x10
        add    eax, dword ptr [g_nViewPitch]
        call   FillColumn
L416eda:
        pop    edx
        pop    eax
L416edc:
        add    ebp, 2
        add    ebx, 1
        add    eax, dword ptr [g_nPitchPlus1]
        movsx  ecx, word ptr [ebp]
        cmp    cx, bx
        jle    L416f50
        mov    word ptr [ebp], bx
        sub    cx, bx
        push   eax
        push   edx
        add    dh, 4
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L416f4e
        sub    dh, 2
        add    eax, dword ptr [g_nViewPitch]
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L416f4e
        add    dh, 2
        add    eax, dword ptr [g_nViewPitch]
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L416f4e
        sub    dh, 2
        add    eax, dword ptr [g_nViewPitch]
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L416f4e
        ror    edx, 0x10
        add    eax, dword ptr [g_nViewPitch]
        call   FillColumn
L416f4e:
        pop    edx
        pop    eax
L416f50:
        add    ebp, 2
        add    eax, 1
        movsx  ecx, word ptr [ebp]
        cmp    cx, bx
        jle    L416fbe
        mov    word ptr [ebp], bx
        sub    cx, bx
        push   eax
        push   edx
        add    dh, 2
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L416fbc
        sub    dh, 2
        add    eax, dword ptr [g_nViewPitch]
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L416fbc
        add    dh, 2
        add    eax, dword ptr [g_nViewPitch]
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L416fbc
        sub    dh, 2
        add    eax, dword ptr [g_nViewPitch]
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L416fbc
        ror    edx, 0x10
        add    eax, dword ptr [g_nViewPitch]
        call   FillColumn
L416fbc:
        pop    edx
        pop    eax
L416fbe:
        ret
    }
}
// 0x416fc0
__declspec(naked) void DrawTown(void)
{
    __asm {
        cmp    ebx, 0x18
        jge    L416fcb
        call   DrawClipped
        ret
L416fcb:
        sub    ebx, 6
        mov    dh, byte ptr [eax]
        mov    dl, byte ptr [eax + 3]
        mov    eax, ebx
        imul   eax, dword ptr [g_nViewPitch]
        add    eax, ecx
        push   dx
        ror    edx, 0x10
        pop    dx
        and    dh, 0x1f
        shr    dh, 1
        or     dh, 0x30
        movsx  ecx, word ptr [ebp]
        cmp    cx, bx
        jle    L41704a
        mov    word ptr [ebp], bx
        sub    cx, bx
        push   eax
        push   edx
        mov    byte ptr [esi + eax], 0x14
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L417048
        add    eax, dword ptr [g_nViewPitch]
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L417048
        add    eax, dword ptr [g_nViewPitch]
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L417048
        add    eax, dword ptr [g_nViewPitch]
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L417048
        ror    edx, 0x10
        add    eax, dword ptr [g_nViewPitch]
        call   FillColumn
L417048:
        pop    edx
        pop    eax
L41704a:
        add    ebp, 2
        add    eax, 1
        movsx  ecx, word ptr [ebp]
        cmp    cx, bx
        jle    L4170ad
        mov    word ptr [ebp], bx
        sub    cx, bx
        push   eax
        push   edx
        mov    byte ptr [esi + eax], 0x14
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L4170ab
        add    eax, dword ptr [g_nViewPitch]
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L4170ab
        add    eax, dword ptr [g_nViewPitch]
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L4170ab
        add    eax, dword ptr [g_nViewPitch]
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L4170ab
        ror    edx, 0x10
        add    eax, dword ptr [g_nViewPitch]
        call   FillColumn
L4170ab:
        pop    edx
        pop    eax
L4170ad:
        add    ebp, 2
        sub    ebx, 1
        sub    eax, dword ptr [g_nPitchLess1]
        movsx  ecx, word ptr [ebp]
        cmp    cx, bx
        jle    L417128
        mov    word ptr [ebp], bx
        sub    cx, bx
        push   eax
        push   edx
        mov    byte ptr [esi + eax], 0x14
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L417126
        add    eax, dword ptr [g_nViewPitch]
        mov    byte ptr [esi + eax], 0x12
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L417126
        add    eax, dword ptr [g_nViewPitch]
        mov    byte ptr [esi + eax], 0x14
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L417126
        add    eax, dword ptr [g_nViewPitch]
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L417126
        add    eax, dword ptr [g_nViewPitch]
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L417126
        ror    edx, 0x10
        add    eax, dword ptr [g_nViewPitch]
        call   FillColumn
L417126:
        pop    edx
        pop    eax
L417128:
        add    ebp, 2
        add    eax, 1
        sub    dh, 8
        movsx  ecx, word ptr [ebp]
        cmp    cx, bx
        jle    L4171a0
        mov    word ptr [ebp], bx
        sub    cx, bx
        push   eax
        push   edx
        mov    byte ptr [esi + eax], 0x14
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L41719e
        add    eax, dword ptr [g_nViewPitch]
        mov    byte ptr [esi + eax], 0x12
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L41719e
        add    eax, dword ptr [g_nViewPitch]
        mov    byte ptr [esi + eax], 0x14
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L41719e
        add    eax, dword ptr [g_nViewPitch]
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L41719e
        add    eax, dword ptr [g_nViewPitch]
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L41719e
        ror    edx, 0x10
        add    eax, dword ptr [g_nViewPitch]
        call   FillColumn
L41719e:
        pop    edx
        pop    eax
L4171a0:
        add    ebp, 2
        add    ebx, 1
        add    eax, dword ptr [g_nPitchPlus1]
        movsx  ecx, word ptr [ebp]
        cmp    cx, bx
        jle    L417209
        mov    word ptr [ebp], bx
        sub    cx, bx
        push   eax
        push   edx
        mov    byte ptr [esi + eax], 0x14
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L417207
        add    eax, dword ptr [g_nViewPitch]
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L417207
        add    eax, dword ptr [g_nViewPitch]
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L417207
        add    eax, dword ptr [g_nViewPitch]
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L417207
        ror    edx, 0x10
        add    eax, dword ptr [g_nViewPitch]
        call   FillColumn
L417207:
        pop    edx
        pop    eax
L417209:
        add    ebp, 2
        add    eax, 1
        movsx  ecx, word ptr [ebp]
        cmp    cx, bx
        jle    L41726c
        mov    word ptr [ebp], bx
        sub    cx, bx
        push   eax
        push   edx
        mov    byte ptr [esi + eax], 0x14
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L41726a
        add    eax, dword ptr [g_nViewPitch]
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L41726a
        add    eax, dword ptr [g_nViewPitch]
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L41726a
        add    eax, dword ptr [g_nViewPitch]
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L41726a
        ror    edx, 0x10
        add    eax, dword ptr [g_nViewPitch]
        call   FillColumn
L41726a:
        pop    edx
        pop    eax
L41726c:
        ret
    }
}
// 0x417270
__declspec(naked) void DrawRoad(void)
{
    __asm {
        cmp    ebx, 0x18
        jge    L41727b
        call   DrawClipped
        ret
L41727b:
        sub    ebx, 5
        mov    dh, byte ptr [eax]
        mov    dl, byte ptr [eax + 3]
        mov    eax, ebx
        imul   eax, dword ptr [g_nViewPitch]
        add    eax, ecx
        push   dx
        ror    edx, 0x10
        pop    dx
        and    dh, 0x1f
        shr    dh, 1
        or     dh, 0x20
        movsx  ecx, word ptr [ebp]
        cmp    cx, bx
        jle    L417309
        mov    word ptr [ebp], bx
        sub    cx, bx
        push   eax
        push   edx
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L417307
        add    eax, dword ptr [g_nViewPitch]
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L417307
        add    eax, dword ptr [g_nViewPitch]
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L417307
        add    eax, dword ptr [g_nViewPitch]
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L417307
        add    eax, dword ptr [g_nViewPitch]
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L417307
        ror    edx, 0x10
        add    eax, dword ptr [g_nViewPitch]
        call   FillColumn
L417307:
        pop    edx
        pop    eax
L417309:
        add    ebp, 2
        add    eax, 1
        movsx  ecx, word ptr [ebp]
        cmp    cx, bx
        jle    L41737b
        mov    word ptr [ebp], bx
        sub    cx, bx
        push   eax
        push   edx
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L417379
        add    eax, dword ptr [g_nViewPitch]
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L417379
        add    eax, dword ptr [g_nViewPitch]
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L417379
        add    eax, dword ptr [g_nViewPitch]
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L417379
        add    eax, dword ptr [g_nViewPitch]
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L417379
        ror    edx, 0x10
        add    eax, dword ptr [g_nViewPitch]
        call   FillColumn
L417379:
        pop    edx
        pop    eax
L41737b:
        add    ebp, 2
        add    eax, 1
        movsx  ecx, word ptr [ebp]
        cmp    cx, bx
        jle    L4173ed
        mov    word ptr [ebp], bx
        sub    cx, bx
        push   eax
        push   edx
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L4173eb
        add    eax, dword ptr [g_nViewPitch]
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L4173eb
        add    eax, dword ptr [g_nViewPitch]
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L4173eb
        add    eax, dword ptr [g_nViewPitch]
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L4173eb
        add    eax, dword ptr [g_nViewPitch]
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L4173eb
        ror    edx, 0x10
        add    eax, dword ptr [g_nViewPitch]
        call   FillColumn
L4173eb:
        pop    edx
        pop    eax
L4173ed:
        add    ebp, 2
        add    eax, 1
        movsx  ecx, word ptr [ebp]
        cmp    cx, bx
        jle    L41745f
        mov    word ptr [ebp], bx
        sub    cx, bx
        push   eax
        push   edx
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L41745d
        add    eax, dword ptr [g_nViewPitch]
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L41745d
        add    eax, dword ptr [g_nViewPitch]
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L41745d
        add    eax, dword ptr [g_nViewPitch]
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L41745d
        add    eax, dword ptr [g_nViewPitch]
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L41745d
        ror    edx, 0x10
        add    eax, dword ptr [g_nViewPitch]
        call   FillColumn
L41745d:
        pop    edx
        pop    eax
L41745f:
        add    ebp, 2
        add    eax, 1
        movsx  ecx, word ptr [ebp]
        cmp    cx, bx
        jle    L4174d1
        mov    word ptr [ebp], bx
        sub    cx, bx
        push   eax
        push   edx
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L4174cf
        add    eax, dword ptr [g_nViewPitch]
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L4174cf
        add    eax, dword ptr [g_nViewPitch]
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L4174cf
        add    eax, dword ptr [g_nViewPitch]
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L4174cf
        add    eax, dword ptr [g_nViewPitch]
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L4174cf
        ror    edx, 0x10
        add    eax, dword ptr [g_nViewPitch]
        call   FillColumn
L4174cf:
        pop    edx
        pop    eax
L4174d1:
        add    ebp, 2
        add    eax, 1
        movsx  ecx, word ptr [ebp]
        cmp    cx, bx
        jle    L417543
        mov    word ptr [ebp], bx
        sub    cx, bx
        push   eax
        push   edx
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L417541
        add    eax, dword ptr [g_nViewPitch]
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L417541
        add    eax, dword ptr [g_nViewPitch]
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L417541
        add    eax, dword ptr [g_nViewPitch]
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L417541
        add    eax, dword ptr [g_nViewPitch]
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L417541
        ror    edx, 0x10
        add    eax, dword ptr [g_nViewPitch]
        call   FillColumn
L417541:
        pop    edx
        pop    eax
L417543:
        ret
    }
}
// 0x417550
__declspec(naked) void DrawPaved(void)
{
    __asm {
        cmp    ebx, 0x18
        jge    L41755b
        call   DrawClipped
        ret
L41755b:
        sub    ebx, 5
        mov    dh, byte ptr [eax]
        mov    dl, byte ptr [eax + 3]
        mov    eax, ebx
        imul   eax, dword ptr [g_nViewPitch]
        add    eax, ecx
        push   dx
        ror    edx, 0x10
        pop    dx
        and    dh, 0x1f
        shr    dh, 1
        or     dh, 0xc0
        movsx  ecx, word ptr [ebp]
        cmp    cx, bx
        jle    L4175ec
        mov    word ptr [ebp], bx
        sub    cx, bx
        push   eax
        push   edx
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L4175ea
        add    eax, dword ptr [g_nViewPitch]
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L4175ea
        sub    dh, 1
        add    eax, dword ptr [g_nViewPitch]
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L4175ea
        add    eax, dword ptr [g_nViewPitch]
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L4175ea
        add    eax, dword ptr [g_nViewPitch]
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L4175ea
        ror    edx, 0x10
        add    eax, dword ptr [g_nViewPitch]
        call   FillColumn
L4175ea:
        pop    edx
        pop    eax
L4175ec:
        add    ebp, 2
        add    eax, 1
        movsx  ecx, word ptr [ebp]
        cmp    cx, bx
        jle    L417664
        mov    word ptr [ebp], bx
        sub    cx, bx
        push   eax
        push   edx
        add    dh, 1
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L417662
        add    eax, dword ptr [g_nViewPitch]
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L417662
        sub    dh, 1
        add    eax, dword ptr [g_nViewPitch]
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L417662
        add    eax, dword ptr [g_nViewPitch]
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L417662
        add    eax, dword ptr [g_nViewPitch]
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L417662
        ror    edx, 0x10
        add    eax, dword ptr [g_nViewPitch]
        call   FillColumn
L417662:
        pop    edx
        pop    eax
L417664:
        add    ebp, 2
        add    eax, 1
        movsx  ecx, word ptr [ebp]
        cmp    cx, bx
        jle    L4176d9
        mov    word ptr [ebp], bx
        sub    cx, bx
        push   eax
        push   edx
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L4176d7
        add    eax, dword ptr [g_nViewPitch]
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L4176d7
        sub    dh, 1
        add    eax, dword ptr [g_nViewPitch]
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L4176d7
        add    eax, dword ptr [g_nViewPitch]
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L4176d7
        add    eax, dword ptr [g_nViewPitch]
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L4176d7
        ror    edx, 0x10
        add    eax, dword ptr [g_nViewPitch]
        call   FillColumn
L4176d7:
        pop    edx
        pop    eax
L4176d9:
        add    ebp, 2
        add    eax, 1
        movsx  ecx, word ptr [ebp]
        cmp    cx, bx
        jle    L417751
        mov    word ptr [ebp], bx
        sub    cx, bx
        push   eax
        push   edx
        add    dh, 1
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L41774f
        add    eax, dword ptr [g_nViewPitch]
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L41774f
        sub    dh, 1
        add    eax, dword ptr [g_nViewPitch]
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L41774f
        add    eax, dword ptr [g_nViewPitch]
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L41774f
        add    eax, dword ptr [g_nViewPitch]
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L41774f
        ror    edx, 0x10
        add    eax, dword ptr [g_nViewPitch]
        call   FillColumn
L41774f:
        pop    edx
        pop    eax
L417751:
        add    ebp, 2
        add    eax, 1
        movsx  ecx, word ptr [ebp]
        cmp    cx, bx
        jle    L4177c6
        mov    word ptr [ebp], bx
        sub    cx, bx
        push   eax
        push   edx
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L4177c4
        add    eax, dword ptr [g_nViewPitch]
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L4177c4
        sub    dh, 1
        add    eax, dword ptr [g_nViewPitch]
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L4177c4
        add    eax, dword ptr [g_nViewPitch]
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L4177c4
        add    eax, dword ptr [g_nViewPitch]
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L4177c4
        ror    edx, 0x10
        add    eax, dword ptr [g_nViewPitch]
        call   FillColumn
L4177c4:
        pop    edx
        pop    eax
L4177c6:
        add    ebp, 2
        add    eax, 1
        movsx  ecx, word ptr [ebp]
        cmp    cx, bx
        jle    L41783e
        mov    word ptr [ebp], bx
        sub    cx, bx
        push   eax
        push   edx
        add    dh, 1
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L41783c
        add    eax, dword ptr [g_nViewPitch]
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L41783c
        sub    dh, 1
        add    eax, dword ptr [g_nViewPitch]
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L41783c
        add    eax, dword ptr [g_nViewPitch]
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L41783c
        add    eax, dword ptr [g_nViewPitch]
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L41783c
        ror    edx, 0x10
        add    eax, dword ptr [g_nViewPitch]
        call   FillColumn
L41783c:
        pop    edx
        pop    eax
L41783e:
        ret
    }
}
// 0x417840
__declspec(naked) void DrawPeak(void)
{
    __asm {
        cmp    ebx, 0x18
        jge    L41784b
        call   DrawClipped
        ret
L41784b:
        sub    ebx, 5
        mov    dh, byte ptr [eax]
        mov    dl, byte ptr [eax + 3]
        mov    eax, ebx
        imul   eax, dword ptr [g_nViewPitch]
        add    eax, ecx
        push   dx
        ror    edx, 0x10
        pop    dx
        and    dh, 0x1f
        shr    dh, 1
        add    dh, 0x64
        movsx  ecx, word ptr [ebp]
        cmp    cx, bx
        jle    L4178cc
        mov    word ptr [ebp], bx
        sub    cx, bx
        push   eax
        push   edx
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L4178ca
        sub    dh, 2
        add    eax, dword ptr [g_nViewPitch]
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L4178ca
        add    eax, dword ptr [g_nViewPitch]
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L4178ca
        add    eax, dword ptr [g_nViewPitch]
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L4178ca
        ror    edx, 0x10
        add    eax, dword ptr [g_nViewPitch]
        call   FillColumn
L4178ca:
        pop    edx
        pop    eax
L4178cc:
        add    ebp, 2
        sub    ebx, 1
        sub    eax, dword ptr [g_nPitchLess1]
        movsx  ecx, word ptr [ebp]
        cmp    cx, bx
        jle    L417947
        mov    word ptr [ebp], bx
        sub    cx, bx
        push   eax
        push   edx
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L417945
        sub    dh, 2
        add    eax, dword ptr [g_nViewPitch]
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L417945
        add    eax, dword ptr [g_nViewPitch]
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L417945
        add    eax, dword ptr [g_nViewPitch]
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L417945
        add    eax, dword ptr [g_nViewPitch]
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L417945
        ror    edx, 0x10
        add    eax, dword ptr [g_nViewPitch]
        call   FillColumn
L417945:
        pop    edx
        pop    eax
L417947:
        add    ebp, 2
        add    eax, 1
        movsx  ecx, word ptr [ebp]
        cmp    cx, bx
        jle    L4179bc
        mov    word ptr [ebp], bx
        sub    cx, bx
        push   eax
        push   edx
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L4179ba
        add    eax, dword ptr [g_nViewPitch]
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L4179ba
        sub    dh, 2
        add    eax, dword ptr [g_nViewPitch]
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L4179ba
        add    eax, dword ptr [g_nViewPitch]
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L4179ba
        add    eax, dword ptr [g_nViewPitch]
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L4179ba
        ror    edx, 0x10
        add    eax, dword ptr [g_nViewPitch]
        call   FillColumn
L4179ba:
        pop    edx
        pop    eax
L4179bc:
        add    ebp, 2
        add    eax, 1
        movsx  ecx, word ptr [ebp]
        cmp    cx, bx
        jle    L417a31
        mov    word ptr [ebp], bx
        sub    cx, bx
        push   eax
        push   edx
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L417a2f
        add    eax, dword ptr [g_nViewPitch]
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L417a2f
        sub    dh, 4
        add    eax, dword ptr [g_nViewPitch]
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L417a2f
        add    eax, dword ptr [g_nViewPitch]
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L417a2f
        add    eax, dword ptr [g_nViewPitch]
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L417a2f
        ror    edx, 0x10
        add    eax, dword ptr [g_nViewPitch]
        call   FillColumn
L417a2f:
        pop    edx
        pop    eax
L417a31:
        add    ebp, 2
        add    eax, 1
        movsx  ecx, word ptr [ebp]
        cmp    cx, bx
        jle    L417aa6
        mov    word ptr [ebp], bx
        sub    cx, bx
        push   eax
        push   edx
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L417aa4
        sub    dh, 4
        add    eax, dword ptr [g_nViewPitch]
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L417aa4
        add    eax, dword ptr [g_nViewPitch]
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L417aa4
        add    eax, dword ptr [g_nViewPitch]
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L417aa4
        add    eax, dword ptr [g_nViewPitch]
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L417aa4
        ror    edx, 0x10
        add    eax, dword ptr [g_nViewPitch]
        call   FillColumn
L417aa4:
        pop    edx
        pop    eax
L417aa6:
        add    ebp, 2
        add    ebx, 1
        add    eax, dword ptr [g_nPitchPlus1]
        movsx  ecx, word ptr [ebp]
        cmp    cx, bx
        jle    L417b11
        mov    word ptr [ebp], bx
        sub    cx, bx
        push   eax
        push   edx
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L417b0f
        sub    dh, 4
        add    eax, dword ptr [g_nViewPitch]
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L417b0f
        add    eax, dword ptr [g_nViewPitch]
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L417b0f
        add    eax, dword ptr [g_nViewPitch]
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        dec    cx
        je     L417b0f
        ror    edx, 0x10
        add    eax, dword ptr [g_nViewPitch]
        call   FillColumn
L417b0f:
        pop    edx
        pop    eax
L417b11:
        ret
    }
}
// 0x4146e0  fills ecx rows of one column, going down the screen from offset eax: dh into the
// terrain view, dl into the depth view.
// The original is 200 unrolled steps entered with a computed jump at (200 - ecx) * 8 bytes in.
// QUIRK: with ecx over 200 it would jump in front of the steps, and with ecx below 0 past
// them, and run whatever code is there; this loop fills all the rows (or none). eax and ecx
// are not preserved by the original either (the callers save eax and reload ecx).
__declspec(naked) void FillColumn(void)
{
    __asm {
        push   ebx
        mov    ebx, dword ptr [g_nViewPitch]
        test   ecx, ecx
        jle    done
fill:
        mov    byte ptr [esi + eax], dh
        mov    byte ptr [edi + eax], dl
        add    eax, ebx
        dec    ecx
        jnz    fill
done:
        pop    ebx
        ret
    }
}

} // extern "C"
