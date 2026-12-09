// input.cpp - battle screen mouse and keyboard handling, and the toolbar buttons (original module
// 0x408120-0x40942f).
//
// The aim being set is always g_Players[g_nProfile]'s. Clicks and drags on the panel work with
// the mouse position minus the panel's top left (PANEL_X, PANEL_Y).

#include "input.h"
#include "battle.h"
#include "options.h"
#include "infopanel.h"
#include "panel.h"
#include "player.h"
#include "entry.h"
#include "store.h"
#include "world.h"
#include "sound.h"
#include "surface.h"
#include "pen.h"
#include "present.h"
#include "clock.h"

RECT g_rcAimCtl[12] = {                                         // 0x430328
    { 33, 33, 51, 51 }, { 13, 33, 31, 51 }, { 50, 33, 175, 118 }, { 279, 29, 297, 47 },
    { 297, 47, 315, 65 }, { 226, 36, 309, 118 }, { 196, 29, 208, 119 }, { 341, 39, 352, 113 },
    { 378, 33, 396, 51 }, { 358, 33, 376, 51 }, { 378, 86, 396, 104 }, { 358, 86, 376, 104 },
};
RECT g_rcWeaponCtl[6] = {                                       // 0x4303e8
    { 15, 32, 73, 50 }, { 192, 33, 220, 51 }, { 192, 53, 210, 71 }, { 192, 73, 210, 91 },
    { 192, 93, 210, 111 }, { 82, 32, 190, 122 },
};
RECT g_rcItemCtl[3] = {                                         // 0x430458
    { 240, 71, 430, 86 }, { 240, 88, 430, 103 }, { 240, 106, 430, 121 },
};
RECT g_rcSeeCtl[8] = {                                          // 0x430488
    { 428, 22, 446, 40 }, { 448, 22, 465, 40 }, { 468, 22, 486, 40 }, { 428, 42, 446, 60 },
    { 448, 42, 466, 60 }, { 468, 42, 486, 60 }, { 428, 62, 446, 80 }, { 448, 62, 466, 80 },
};
RECT g_rcPickCtl[8] = {                                         // 0x430508
    { 105, 5, 122, 22 }, { 125, 5, 142, 22 }, { 145, 5, 162, 22 }, { 165, 5, 182, 22 },
    { 185, 5, 202, 22 }, { 205, 5, 222, 22 }, { 225, 5, 242, 22 }, { 245, 5, 262, 22 },
};
RECT g_rcTool[21] = {                                           // 0x430ae0
    { -1, -1, -1, -1 }, { -1, -1, -1, -1 }, { 15, 160, 49, 192 }, { 15, 211, 49, 243 },
    { 15, 262, 49, 294 }, { 15, 313, 49, 345 }, { -1, -1, -1, -1 }, { -1, -1, -1, -1 },
    { 593, 433, 632, 472 }, { -1, -1, -1, -1 }, { 119, 24, 158, 63 }, { 15, 370, 58, 419 },
    { 66, 370, 109, 419 }, { 43, 429, 76, 462 }, { 119, 433, 158, 472 }, { -1, -1, -1, -1 },
    { 593, 25, 632, 64 }, { -1, -1, -1, -1 }, { -1, -1, -1, -1 }, { -1, -1, -1, -1 },
    { 13, 421, 113, 479 },
};

// Sprite of each toolbar button up and pressed; 0xff: the button is inverted instead.
static const BYTE s_byToolUp[21] = {                            // 0x42d588
    0xff, 0xff, 0x1d, 0x1d, 0x1d, 0x1d, 0xff, 0xff, 0x19, 0xff, 0x11, 0x00, 0x02, 0x0f, 0x17,
    0x19, 0x1b, 0x12, 0x14, 0x16, 0xff,
};
static const BYTE s_byToolDown[21] = {                          // 0x42d5a0
    0xff, 0xff, 0x1e, 0x1e, 0x1e, 0x1e, 0xff, 0xff, 0x1a, 0xff, 0x12, 0x01, 0x03, 0x10, 0x18,
    0x1a, 0x1c, 0x11, 0x13, 0x15, 0xff,
};
// The buttons DrawTools draws.
static const int s_nTools[10] = { 2, 3, 4, 5, 8, 10, 11, 12, 14, 16 };      // 0x42d5b8

int  g_nDrag = -1;                      // 0x43203c
int  g_nToolDown;                       // 0x43a9a4
int  g_n43a9a0;                         // 0x43a9a0
int  g_bFireCover;                      // 0x43a9a8
int  g_nDragAngle;                      // 0x489204
int  g_nDragX;                          // 0x489210
int  g_nDragY;                          // 0x489214
int  g_nDragPower;                      // 0x489218
int  g_nDragTilt;                       // 0x489240
int  g_nDragBearing;                    // 0x489244
int  g_nDragElevation;                  // 0x489248

static int InRect(const RECT* rc, int x, int y)
{
    POINT pt;
    pt.x = x;
    pt.y = y;
    return PtInRect(rc, pt);
}

// 0x408120
// A click on the control panel (button is nonzero for a button press).
int PanelClick(int x, int y, int button)
{
    if (!g_bPanelUp || !button || y < PANEL_Y)
        return 0;
    x -= PANEL_X;
    y -= PANEL_Y;
    switch (g_nPanelPage) {
    case 0:
        return SeeClick(x, y);
    case 1:
        return PickClick(x, y);
    case 2:
        return WeaponClick(x, y);
    case 3:
        return AimClick(x, y);
    case 4:
    case 5:
    case 6:
    case 7:
        return ItemClick(x, y);
    default:
        return 1;
    }
}

// 0x4081c0
// Page 0: turns a player's aim line on or off.
int SeeClick(int x, int y)
{
    short i = 0;
    do {
        if (InRect(&g_rcSeeCtl[i], x, y))
            break;
        i++;
    } while (i < 8);
    if (i == 8 || g_nPlayers <= i)
        return 0;
    PlaySfx(&g_sndUI[0]);
    g_dwSeeMask ^= 1 << (i & 0x1f);
    DrawInfoPanel(1);
    return 1;
}

// 0x408240
// Page 1: picks the player to show.
int PickClick(int x, int y)
{
    short i = 0;
    while (i < g_nPlayers) {
        if (InRect(&g_rcPickCtl[i], x, y))
            break;
        i++;
    }
    if (i == g_nPlayers)
        return 0;
    PlaySfx(&g_sndUI[0]);
    g_nPanelPlayer = i;
    DrawInfoPanel(1);
    return 1;
}

// 0x4082c0
// Page 3: the aim controls. The dials and bars start a drag (PanelDrag).
int AimClick(int x, int y)
{
    short i = 0;
    do {
        if (InRect(&g_rcAimCtl[i], x, y))
            break;
        i++;
    } while (i < 12);
    if (i == 12)
        return 0;

    Player* p = &g_Players[g_nProfile];
    short s;
    switch (i) {
    case 0:
        p->bearing = (p->bearing + 1) % 360;
        break;
    case 1:
        p->bearing = (p->bearing + 359) % 360;
        break;
    case 2:
        p->bearing = (((short)Angle(x - 0x72, ((0x4a - y) * 3) / 2) - g_nViewAngle) + 360) % 360;
        g_nDrag = 0x102;
        break;
    case 3:
        if (p->elevation < 90)
            p->elevation++;
        break;
    case 4:
        if (0 < p->elevation)
            p->elevation--;
        break;
    case 5:
        p->elevation = (short)Angle(0x73 - y, x - 0xe2);
        g_nDrag = 0x105;
        break;
    case 6:
        p->elevation = (short)((short)g_rcAimCtl[6].bottom - (short)y);
        g_nDrag = 0x106;
        break;
    case 7:
        s = (short)g_rcAimCtl[7].bottom - (short)y;
        if ((short)p->stat[STAT_STRUCTURE] < s)
            s = (short)p->stat[STAT_STRUCTURE];
        p->power = s;
        g_nDrag = 0x107;
        break;
    case 8:
        p->power += 10;
        if (p->power > p->stat[STAT_STRUCTURE])
            p->power = p->stat[STAT_STRUCTURE];
        break;
    case 9:
        if (p->power < 10)
            p->power = 0;
        else
            p->power -= 10;
        break;
    case 10:
        if (p->power < p->stat[STAT_STRUCTURE])
            p->power++;
        break;
    case 11:
        if (p->power >= 1)
            p->power--;
        break;
    }
    if (g_nToolMode == 2)
        DrawToolPanel(4);
    DrawInfoPanel(1);
    return 1;
}

// 0x408510
// Page 2: the weapon list. A click on a row highlights it; a second click, or Select, arms it.
int WeaponClick(int x, int y)
{
    short i = 0;
    do {
        if (InRect(&g_rcWeaponCtl[i], x, y))
            break;
        i++;
    } while (i < 6);
    if (i == 6)
        return 0;

    Player* p = &g_Players[g_nProfile];
    switch (i) {
    case 0:
        if (g_nWeaponMark == p->weapon)
            break;
        p->weapon = g_nWeaponMark;
        PlaySfx(&g_sndUI[7]);
        break;
    case 1:
        g_nWeaponScroll -= 5;
        if (g_nWeaponScroll < 0) {
            g_nWeaponScroll = 0;
            DrawInfoPanel(1);
            return 1;
        }
        break;
    case 2:
        if (0 < g_nWeaponScroll) {
            g_nWeaponScroll--;
            DrawInfoPanel(1);
            return 1;
        }
        break;
    case 3:
        if (g_nWeaponScroll < g_nWeaponScrollMax) {
            g_nWeaponScroll++;
            DrawInfoPanel(1);
            return 1;
        }
        break;
    case 4:
        g_nWeaponScroll += 5;
        if (g_nWeaponScrollMax < g_nWeaponScroll) {
            g_nWeaponScroll = g_nWeaponScrollMax;
            DrawInfoPanel(1);
            return 1;
        }
        break;
    case 5: {
        // The list shows only the weapons the player has, 15 pixels a row.
        int row = -1 - g_nWeaponScroll;
        short w = 0;
        do {
            if (p->ammo[w] != 0) {
                row++;
                if ((short)row == (short)((y - g_rcWeaponCtl[5].top) / 15))
                    break;
            }
            w++;
        } while (w < 20);
        if (w > 19)
            break;
        if (g_nWeaponMark != w) {
            g_nWeaponMark = w;
            DrawInfoPanel(1);
            return 1;
        }
        if (g_nWeaponMark == p->weapon)
            break;
        p->weapon = g_nWeaponMark;
        PlaySfx(&g_sndUI[7]);
        break;
    }
    }
    DrawInfoPanel(1);
    return 1;
}

// 0x408700
// Pages 4-7: uses an item.
int ItemClick(int x, int y)
{
    int i = 0;
    const RECT* rc = g_rcItemCtl;
    do {
        if (InRect(rc, x, y))
            break;
        rc++;
        i++;
    } while (rc < g_rcItemCtl + 3);
    if (i == 3)
        return 0;
    int group = g_nPanelPage - 4;
    // QUIRK: the item is used by player 0, not g_nProfile.
    if (!UseItem(0, i + group * 3))
        return 0;
    PlaySfx(&g_sndUI[3 + group]);
    DrawToolPanel(1);
    DrawInfoPanel(1);
    return 1;
}

// 0x4087a0
// The bar of players across the top of the screen: shows the one clicked on page 1. The bar is
// split evenly among the living players, in turn order.
int PlayerBarClick(int x, int y)
{
    RECT rc;
    rc.left = 4;
    rc.top = 4;
    rc.right = 0x27c;
    rc.bottom = 0x15;
    if (!InRect(&rc, x, y))
        return 0;
    int n = ((x - rc.left) * g_nAlive) / (rc.right - rc.left);
    if (g_nAlive <= n)
        return 0;
    int i = 0;
    int k = -1;
    int found = 8;
    const int* order = g_nTurnOrder;
    do {
        if (*order != NO_PLAYER && g_Players[*order].state != PS_DEAD) {
            k++;
            found = i;
        }
        i++;
        order++;
    } while (k < n && order < g_nTurnOrder + 8);
    if (found != 8) {
        g_nPanelPlayer = (short)found;
        ShowPanelPage(1);
        DrawInfoPanel(1);
    }
    return 1;
}

// 0x408880
// The toolbar around the world view.
int ToolClick(int x, int y)
{
    short i = 0;
    do {
        if (InRect(&g_rcTool[i], x, y))
            break;
        i++;
    } while (i < 21);
    if (i == 21)
        return 0;

    // The fire button is under its cover until the cover is opened.
    if (i == 13 && !g_bFireCover)
        i = 20;
    if (i > 1) {
        PlaySfx(&g_sndUI[0]);
        if (i > 1 && i < 17) {
            PressTool(i);
            PresentTool(i);
        }
    }

    int left = g_rcTool[20].left;
    int top = g_rcTool[20].top;
    int right = g_rcTool[20].right;
    int bottom = g_rcTool[20].bottom;
    int page = i;
    switch (page) {
    case 2:
    case 3:
    case 4:
    case 5:
        page += 2;
        goto pages;
    case 8:
        ShowHelpDialog(g_hWnd);
        return 1;
    case 9:
    case 10:
    case 11:
    case 12:
        if (i == 9)
            return 0;
        page -= 9;
    pages:
        if (page == g_nPanelPage && page == g_nPanelTarget) {
            HidePanel();
            return 1;
        }
        ShowPanelPage(page);
        return 1;
    case 13: {
        if (g_nShotsFlying != 0)
            return 0;
        if (g_nTurnOrder[g_n489268] != g_nProfile)
            return 0;
        Player* p = &g_Players[g_nProfile];
        if ((p->flags & 1) || p->state != PS_ALIVE)
            return 0;
        if (p->ammo[p->weapon] == 0)
            return 0;
        p->flags |= 1;
        return 1;
    }
    case 14:
        if (g_bPanelUp) {
            HidePanel();
            return 1;
        }
        break;
    case 16:
        ShowOptions(1);
        return 1;
    case 20: {
        // Opens or closes the cover in four frames, 80 ms each.
        g_bFireCover = (g_bFireCover == 0);
        g_nToolDown = 0;
        int sprite;
        int n;
        if (g_bFireCover) {
            sprite = 0xb;
            n = 4;
            do {
                DWORD t = GetTickCount();
                DrawSprite(sprite, left, top);
                PresentArea(left, top, right, bottom);
                while (GetTickCount() < t + 0x50)
                    ;
                sprite++;
            } while (--n != 0);
            return 1;
        }
        sprite = 0xd;
        n = 4;
        g_bFireCover = 0;
        do {
            DWORD t = GetTickCount();
            DrawSprite(sprite, left, top);
            PresentArea(left, top, right, bottom);
            while (GetTickCount() < t + 0x50)
                ;
            sprite--;
        } while (--n != 0);
        break;
    }
    }
    return 1;
}

// 0x408bd0
// A click in the world view: on a tank shows it on page 1, elsewhere starts dragging the camera.
int WorldClick(int x, int y)
{
    if (!InWorldView(x, y))
        return 0;
    short t = TankAt(x, y);
    if (t > 7) {
        if (g_n48926c == 0) {
            g_nDrag = 0;
            g_nDragX = x;
            g_nDragY = y;
            g_nDragAngle = g_nViewAngle;
            g_nDragTilt = g_nViewTilt;
        }
        return 1;
    }
    g_nPanelPlayer = 0;
    while (g_nPanelPlayer < g_nPlayers) {
        if (g_nTurnOrder[g_nPanelPlayer] == t)
            break;
        g_nPanelPlayer++;
    }
    if (g_nPanelPage == 1) {
        PlaySfx(&g_sndUI[0]);
        DrawInfoPanel(1);
        return 1;
    }
    ShowPanelPage(1);
    return 1;
}

// 0x408ca0
// Dragging a dial or bar on page 3 (g_nDrag 0x102-0x107). Takes screen coordinates.
// QUIRK: the dial centres differ by 3 pixels from the ones AimClick uses (0x4d and 0x76 here,
// 0x4a and 0x73 there).
void PanelDrag(int x, int y)
{
    int py = y - PANEL_Y;
    Player* p = &g_Players[g_nProfile];
    short s, t;
    switch (g_nDrag) {
    case 0x102:
        p->bearing = (((short)Angle(x - 0xea, ((0x4d - py) * 3) / 2) - g_nViewAngle) + 360) % 360;
        break;
    case 0x105:
        s = (short)Angle(0x76 - py, x - 0x15a);
        if (s < 0xe2) {
            if (90 < s)
                s = 90;
            p->elevation = s;
        } else {
            p->elevation = 0;
        }
        break;
    case 0x106:
        s = (short)g_rcAimCtl[6].bottom - (short)py;
        if (s < 0)
            s = 0;
        if (90 < s)
            s = 90;
        p->elevation = s;
        break;
    case 0x107:
        t = (short)g_rcAimCtl[7].bottom - (short)py;
        s = (short)p->stat[STAT_STRUCTURE];
        if (t <= s) {
            s = t;
            if (t < 0)
                s = 0;
        }
        p->power = s;
        break;
    }
    DrawInfoPanel(1);
    if (g_nToolMode == 2)
        DrawToolPanel(4);
    PresentWorld();
    PresentScreen();
}

// 0x408e00
// Dragging the camera: up and down tilts the view, sideways turns it.
void CameraDrag(int x, int y)
{
    short s = (short)((g_nDragY - y) / 3) + (short)g_nDragTilt;
    if (s < 0)
        s = 0;
    if (90 < s)
        s = 90;
    g_nViewTilt = s;
    s = (short)((g_nDragX - x) / 3) + (short)g_nDragAngle;
    if (s < 0)
        s += (short)((0x167u - (int)s) / 360) * 360;
    g_nViewAngle = s % 360;
    g_nViewCosA = g_nCos1024[g_nViewAngle];
    g_nViewSinA = g_nSin1024[g_nViewAngle];
    g_nViewCosT = g_nCos1024[g_nViewTilt];
    g_nViewSinT = g_nSin1024[g_nViewTilt];
    if (g_nToolMode == 2)
        DrawToolPanel(4);
    if (g_nPanelPage == 3)
        DrawInfoPanel(1);
    g_nWorldDirty = 0xf;
}

// 0x408f10
// Dragging the aim in the world view: g_nDrag 0x200 sets bearing and elevation, other values
// the power.
// QUIRK: the bearing is not reduced below 360 when it goes over.
void AimDrag(int x, int y)
{
    Player* p = &g_Players[g_nProfile];
    short s;
    if (g_nDrag == 0x200) {
        s = (short)((g_nDragY - y) / 2) + (short)g_nDragElevation;
        if (s < 0)
            s = 0;
        if (90 < s)
            s = 90;
        p->elevation = s;
        s = ((short)g_nDragX - (short)x) + (short)g_nDragBearing;
        if (s < 0)
            s += (short)((0x167u - (int)s) / 360) * 360;
        p->bearing = s;
    } else {
        s = (short)((x - g_nDragX) / 2) + (short)g_nDragPower;
        if (s < 0)
            s = 0;
        if (p->stat[STAT_STRUCTURE] < (int)s)
            s = (short)p->stat[STAT_STRUCTURE];
        p->power = s;
    }
    if (g_nToolMode == 2)
        DrawToolPanel(4);
    if (g_nPanelPage == 3)
        DrawInfoPanel(1);
}

// 0x409020
// WM_KEYDOWN while the aim is on show: Shift/Ctrl power, arrows bearing and elevation.
// The original returns whatever was left in eax; no caller uses it.
void BattleKey(unsigned key)
{
    if (g_nToolMode != 2 && g_nPanelPage != 3)
        return;
    Player* p = &g_Players[g_nProfile];
    switch (key & 0xff) {
    case VK_SHIFT:
        if (p->power < p->stat[STAT_STRUCTURE])
            p->power++;
        break;
    case VK_CONTROL:
        if (0 < p->power)
            p->power--;
        break;
    case VK_LEFT:
        p->bearing = (p->bearing + 1) % 360;
        break;
    case VK_UP:
        if (p->elevation < 90)
            p->elevation++;
        break;
    case VK_RIGHT:
        p->bearing = (p->bearing + 359) % 360;
        break;
    case VK_DOWN:
        if (0 < p->elevation)
            p->elevation--;
        break;
    default:
        return;
    }
    if (g_nToolMode == 2)
        DrawToolPanel(4);
    if (g_nPanelPage == 3)
        DrawInfoPanel(1);
}

// 0x409150
void PresentTool(int i)
{
    PresentArea(g_rcTool[i].left, g_rcTool[i].top, g_rcTool[i].right, g_rcTool[i].bottom);
}

// 0x409180
// Draws a toolbar button pressed (releasing the one pressed before). Not presented.
void PressTool(short i)
{
    if (g_nToolDown != 0)
        ReleaseTool();
    g_nToolDown = i;
    int down = s_byToolDown[g_nToolDown];
    int left = g_rcTool[g_nToolDown].left;
    int top = g_rcTool[g_nToolDown].top;
    int right = g_rcTool[g_nToolDown].right;
    BYTE up = s_byToolUp[g_nToolDown];
    int bottom = g_rcTool[g_nToolDown].bottom;
    Pen pen(g_pScreen->Bits(), SCREEN_WIDTH, SCREEN_HEIGHT);
    if (down == 0xff) {
        pen.XorRect(left, top, right, bottom);
    } else if (up == down) {
        // Never taken: no button has the same sprite up and down.
        pen.color = 0;
        pen.MoveRel(left, bottom);
        pen.LineTo(left, top);
        pen.LineTo(right, top);
        DrawSpritePressed(down, left, top);
    } else {
        DrawSprite(down, left, top);
    }
}

// 0x4092e0
// Draws the pressed toolbar button up again. Not presented.
void ReleaseTool(void)
{
    int left = g_rcTool[g_nToolDown].left;
    int top = g_rcTool[g_nToolDown].top;
    int right = g_rcTool[g_nToolDown].right;
    BYTE up = s_byToolUp[g_nToolDown];
    int bottom = g_rcTool[g_nToolDown].bottom;
    Pen pen(g_pScreen->Bits(), SCREEN_WIDTH, SCREEN_HEIGHT);
    if (up == 0xff)
        pen.XorRect(left, top, right, bottom);
    else
        DrawSprite(up, left, top);
    g_nToolDown = 0;
    g_n43a9a0 = 0;
}

// 0x409400
// Draws every toolbar button up.
void DrawTools(void)
{
    int keep = g_nToolDown;
    const int* p = s_nTools;
    do {
        g_nToolDown = *p;
        ReleaseTool();
        p++;
    } while (p < s_nTools + 10);
    g_nToolDown = keep;
}
