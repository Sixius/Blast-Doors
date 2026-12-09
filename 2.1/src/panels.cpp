// panels.cpp - the battle screen's panels, toolbar and frame (original 0x4356e0-0x4394af).
//
// The panel under the view has eight pages (battle.cpp's s_pPage, chosen by g_nPanelMode):
//   1 SCAN: a target button for each tank, then what the scanners make of the chosen one
//     (name, score, the four stat bars and the resources), with an error that the right
//     devices bring down (ScanError).
//   2 ARM: the armed weapon's description, type, size, damage and accuracy.
//   3 AIM: bearing dial with radar blips, elevation and charge on seven-segment digits.
//   4-7 the four stats (structure, shields, computer, coolant) with the supply chosen for each.
// The toolbar on the left (battle.cpp's g_lpDDSToolbar) carries the damage icons, stat bars,
// turn timer, radiation gauge and the status box; the turn order runs across the top.
// BattleFrame is the battle's frame: it draws, shows the DEAD / RAD banner and steps the turn
// through its phases (g_nPhase): 0 waiting for the shot, 1 launching, 2 shots in flight, 3 turn
// over, 4 round over.
//
// The panel functions draw on battle.cpp's g_lpDDSPanel through GDI and return false (a poll that
// returns true would ask the widget to redraw).

#include <stdio.h>
#include <string.h>
#include <time.h>
#include "blast.h"
#include "widget.h"
#include "sound.h"
#include "render.h"

// 0x4356e0  the panel's background (every page draws over it)
bool PanelPoll(Container*)
{
    RECT rc = { 0, 0, 0x200, 0x7e };
    HDC hdc;
    g_lpDDSPanel->GetDC(&hdc);
    FillRect(hdc, &rc, g_hbrDarkGreen);
    SelectObject(hdc, g_hpenGreen3);
    MoveToEx(hdc, 0, 0, NULL);
    LineTo(hdc, 0x1fe, 0);
    LineTo(hdc, 0x1fe, 0x2e);
    LineTo(hdc, 0x1ae, 0x7c);
    LineTo(hdc, 0x50, 0x7c);
    LineTo(hdc, 0, 0x2e);
    LineTo(hdc, 0, 0);
    g_lpDDSPanel->ReleaseDC(hdc);
    return false;
}

// --- page 1: SCAN ------------------------------------------------------------------------

static HBRUSH s_hbrTank[8] = {          // 0x4a0c88  (0x4357d0) by Tank::color
    CreateSolidBrush(0x808080), CreateSolidBrush(0x00ff00), CreateSolidBrush(0x204080),
    CreateSolidBrush(0xffff00), CreateSolidBrush(0x0080ff), CreateSolidBrush(0x0000ff),
    CreateSolidBrush(0xff0000), CreateSolidBrush(0xff00ff)
};
static WRect* s_pTankBox[8] = {         // 0x4a0ca8  (0x435850) the target buttons
    new WRect{ 0x69, 5, 0x11, 0x11 }, new WRect{ 0x7d, 5, 0x11, 0x11 },
    new WRect{ 0x91, 5, 0x11, 0x11 }, new WRect{ 0xa5, 5, 0x11, 0x11 },
    new WRect{ 0xb9, 5, 0x11, 0x11 }, new WRect{ 0xcd, 5, 0x11, 0x11 },
    new WRect{ 0xe1, 5, 0x11, 0x11 }, new WRect{ 0xf5, 5, 0x11, 0x11 }
};
int g_nInfoTank = -1;                   // 0x457fb8  the tank the scan page shows
int g_nScanLevel;                       // 0x4a0c84  its scan error (x3 = the percentage shown)

static const char* s_pszStatShort[4] = { "Strc:", "Shld:", "Comp:", "Cool:" };  // 0x457fc0
static const char* s_pszResource[3] = { "Weapons: ", "Supplies: ", "Devices: " };  // 0x457fd0

static int  ScanError(Tank* me, Tank* t);
static void DrawScanName(HDC hdc, Tank* t);
static void DrawScanStats(HDC hdc, Tank* t);
static void DrawScanResources(HDC hdc, Tank* me, Tank* t);

// 0x4359a0  a click on the scan page: chooses the target under it
bool InfoDown(int x, int y)
{
    int i;
    for (i = 0; i < g_nTanks; i++) {
        WRect* r = s_pTankBox[i];
        if (x >= r->x && y >= r->y && x < r->x + r->w && y < r->y + r->h)
            break;
    }
    if (i == g_nTanks)
        return false;
    if (i == g_nInfoTank)
        return false;
    g_nInfoTank = i;
    return true;
}

// 0x435a30
bool InfoPoll(Container*)
{
    Tank* me = GetTank(g_nLocalTank);
    HDC hdc;
    char sz[256];
    RECT rc;
    g_lpDDSPanel->GetDC(&hdc);
    SelectObject(hdc, g_hfArial15);
    SetTextColor(hdc, g_crBlack);
    SetTextAlign(hdc, 0);
    SetBkMode(hdc, TRANSPARENT);
    for (int i = 0; i < g_nTanks; i++) {
        Tank* t = GetTank(i);
        if (t == NULL)
            continue;
        WRect* r = s_pTankBox[i];
        rc.left = r->x;
        rc.top = r->y;
        rc.right = r->x + r->w;
        rc.bottom = r->y + r->h;
        FillRect(hdc, &rc, s_hbrTank[t->color]);
        FrameRect(hdc, &rc, g_hbrBlack);
        sprintf(sz, "%d", i + 1);
        DrawPlainText(hdc, rc.left + 5, rc.top + 3, sz);
        if (!(t->flags & TANK_ALIVE)) {         // crossed out
            MoveToEx(hdc, rc.left, rc.top, NULL);
            LineTo(hdc, rc.right, rc.bottom);
            MoveToEx(hdc, rc.right, rc.top, NULL);
            LineTo(hdc, rc.left, rc.bottom);
        }
    }
    if (g_nInfoTank >= 0 && g_nInfoTank < g_nTanks) {
        WRect* r = s_pTankBox[g_nInfoTank];
        rc.left = r->x - 1;
        rc.top = r->y - 1;
        rc.right = r->x + r->w + 1;
        rc.bottom = r->y + r->h + 1;
        FrameRect(hdc, &rc, g_hbrWhite);
    }
    SelectObject(hdc, g_hfFixedsys9);
    SetTextColor(hdc, g_crWhite);
    Tank* t = GetTank(g_nInfoTank);
    if (t == NULL) {
        WRect* r = s_pTankBox[g_nTanks - 1];
        DrawPlainText(hdc, r->x + r->w + 5, 10, "Please Select A Target");
        g_lpDDSPanel->ReleaseDC(hdc);
        return false;
    }
    g_nScanLevel = ScanError(me, t);
    DrawScanName(hdc, t);
    DrawScanStats(hdc, t);
    DrawScanResources(hdc, me, t);
    DrawShadowText(hdc, 0x11d, 10, "Devices", g_crGrey, 0);    // battle.cpp's list goes under it
    g_lpDDSPanel->ReleaseDC(hdc);
    return false;
}

// 0x435d40
static void DrawScanName(HDC hdc, Tank* t)
{
    char sz[256];
    const char* psz;
    SelectObject(hdc, g_hfTimes36);
    DrawShadowText(hdc, 5, 5, "SCAN", g_crGrey, 0);
    SelectObject(hdc, g_hfSystem12);
    DrawShadowText(hdc, 0x78, 0x19, t->name, g_crGrey, TA_CENTER);
    sprintf(sz, "Score[%d] Kills[%d]", t->damage, t->kills);
    DrawShadowText(hdc, 0x4b, 100, sz, g_crGrey, 0);
    if (!(t->flags & TANK_ALIVE)) {
        psz = "**DEAD**";
    } else {
        sprintf(sz, "Error %%%d", g_nScanLevel * 3);
        psz = sz;
    }
    DrawShadowText(hdc, 10, 0x23, psz, g_crGrey, 0);
}

// 0x435e40  the four stat bars on the scan page. 2.04 rewrote this (2.03's was 0x435cf0): the level
// is now off by up to the scan error too (it was exact), the outline of the maximum by only a
// third of it, and both are kept within the 80-pixel bar. New random numbers every frame, so
// both jitter.
static void DrawScanStats(HDC hdc, Tank* t)
{
    int err = g_nScanLevel * 3 + 1;
    RECT rc;
    for (int i = 0, y = 0x34; y < 0x62; y += 0xf, i++) {
        DrawShadowText(hdc, 0x50, y - 0xc, s_pszStatShort[i], g_crGrey, 0);
        int r1 = bd_rand() & 0x7fffffff;
        int r2 = bd_rand() & 0x7fffffff;
        int cap = t->loadout->cap[i];
        int w = t->loadout->Stat(i) * (((r2 % err - r1 % err) + 100) * 0x50 / 100 + 1) / (cap + 1);
        if (w < 0)
            w = 0;
        if (w > 0x50)
            w = 0x50;
        rc.right = w + 0x78;
        rc.top = y - 8;
        rc.left = 0x78;
        HBRUSH hbr;
        if (w >= 0x35)
            hbr = g_hbrWhite;
        else if (w >= 0x1b)
            hbr = g_hbrYellow;
        else
            hbr = g_hbrRed;
        rc.bottom = y;
        FillRect(hdc, &rc, hbr);
        FrameRect(hdc, &rc, g_hbrBlack);
        r1 = bd_rand() & 0x7fffffff;
        r2 = bd_rand() & 0x7fffffff;
        int m = t->loadout->max[i] * (((r2 % err - r1 % err) + 300) * 0x50 / 300 + 1)
                / (t->loadout->cap[i] + 1);
        if (m < 0)
            m = 0;
        if (m > 0x50)
            m = 0x50;
        rc.right = m + 0x78;
        rc.top = y - 8;
        rc.left = 0x78;
        rc.bottom = y;
        FrameRect(hdc, &rc, g_hbrBlack);
    }
}

static void AmountText(char* buf, const char* label, int value);

// 0x436040  what the target owns. Device 0x19-0x1b shows the value of each kind in dollars
// (off by up to the scan error), device 4/2/0 a word for it; without either it is "???".
static void DrawScanResources(HDC hdc, Tank* me, Tank* t)
{
    char sz[256];
    int err = g_nScanLevel * 3 + 1;
    DrawShadowText(hdc, 0x177, 5, "Resources:", g_crGrey, 0);

    Loadout* lo = t->loadout;
    int r1 = bd_rand();
    int r2 = bd_rand();
    int v = lo->WeaponValue() * ((r1 % err - r2 % err) + 100) / 100;
    if (me->loadout->upgrades[0x19])
        sprintf(sz, "%s$%d", s_pszResource[0], v);
    else if (me->loadout->upgrades[4])
        AmountText(sz, s_pszResource[0], v);
    else
        sprintf(sz, "%s???", s_pszResource[0]);
    DrawShadowText(hdc, 0x177, 0x14, sz, g_crGrey, 0);

    lo = t->loadout;
    r1 = bd_rand();
    r2 = bd_rand();
    v = lo->SupplyValue() * ((r1 % err - r2 % err) + 100) / 100;
    if (me->loadout->upgrades[0x1a])
        sprintf(sz, "%s$%d", s_pszResource[1], v);
    else if (me->loadout->upgrades[2])
        AmountText(sz, s_pszResource[1], v);
    else
        sprintf(sz, "%s???", s_pszResource[1]);
    DrawShadowText(hdc, 0x177, 0x23, sz, g_crGrey, 0);

    lo = t->loadout;
    r1 = bd_rand();
    r2 = bd_rand();
    v = lo->UpgradeValue() * ((r1 % err - r2 % err) + 100) / 100;
    if (me->loadout->upgrades[0x1b])
        sprintf(sz, "%s$%d", s_pszResource[2], v);
    else if (me->loadout->upgrades[0])
        AmountText(sz, s_pszResource[2], v);
    else
        sprintf(sz, "%s???", s_pszResource[2]);
    DrawShadowText(hdc, 0x177, 0x32, sz, g_crGrey, 0);
}

// 0x436310
// QUIRK: the label is used as the format, and it has no %s, so the word ("Dregs", "Some",
// "Lots", "Tons") is never shown: these lines read just "Weapons: " etc.
// FAN: the word is put after the label.
static void AmountText(char* buf, const char* label, int value)
{
    const char* word = value < 100 ? "Dregs" : value < 500 ? "Some" : value < 2500 ? "Lots" : "Tons";
    sprintf(buf, "%s%s", label, word);
}

// --- page 2: ARM -------------------------------------------------------------------------

// 0x436390  2.04 looks up the tank and the weapon first and draws nothing if either is missing
bool ArmPoll(Container*)
{
    HDC hdc;
    char sz[256];
    RECT rc;
    Tank* me = GetTank(g_nLocalTank);
    if (me == NULL)
        return false;
    Weapon* w = g_pWeapon[me->aim->_14];
    if (w == NULL)
        return false;
    g_lpDDSPanel->GetDC(&hdc);
    SelectObject(hdc, g_hfFixedsys9);
    SetTextColor(hdc, g_crGrey);
    SetBkMode(hdc, TRANSPARENT);
    SetTextAlign(hdc, 0);
    sprintf(sz, "Type: %s   Size: %d", g_pszWeaponType[w->type], w->price);  // the store price as "Size"
    DrawPlainText(hdc, 0xe1, 0x58, sz);
    w->DamageText(sz);
    DrawPlainText(hdc, 0xe1, 0x67, sz);
    SetRect(&rc, 0xe1, 5, 0x1fb, 0x58);
    DrawTextA(hdc, w->desc, -1, &rc, DT_WORDBREAK);
    sprintf(sz, "Accuracy (%%%d)", w->LaunchPower(me));
    DrawShadowText(hdc, 0x4b, 5, sz, g_crGrey, 0);
    SelectObject(hdc, g_hfTimes24);
    DrawShadowText(hdc, 10, 5, "Ammo", g_crGrey, 0);
    g_lpDDSPanel->ReleaseDC(hdc);
    return false;
}

// --- page 3: AIM -------------------------------------------------------------------------

static void DrawBearing(HDC hdc, Tank* me);
static void DrawElevation(HDC hdc, Tank* me);
static void DrawCharge(HDC hdc, Tank* me);
static void DrawBlip(HDC hdc, int err, int dx, int dy);
static void DrawDigit(HDC hdc, int x, int y, int w, int h, int n);

// 0x436540
bool AimPoll(Container*)
{
    Tank* me = GetTank(g_nLocalTank);
    HDC hdc;
    g_lpDDSPanel->GetDC(&hdc);
    SelectObject(hdc, g_hfTimes20);
    SetTextColor(hdc, g_crGrey);
    SetBkMode(hdc, TRANSPARENT);
    SetTextAlign(hdc, TA_RIGHT);
    DrawBearing(hdc, me);
    DrawElevation(hdc, me);
    DrawCharge(hdc, me);
    g_lpDDSPanel->ReleaseDC(hdc);
    return false;
}

// 0x4365e0  the dial, centred on (0x82, 0x3f): the other tanks as blips, the turret's bearing
// as a line, long towards the front
static void DrawBearing(HDC hdc, Tank* me)
{
    SelectObject(hdc, g_hpenBlack1);
    SelectObject(hdc, g_hbrGrey);
    Ellipse(hdc, 0x48, 5, 0xbc, 0x79);
    SelectObject(hdc, g_hbrDarkGreen);
    Ellipse(hdc, 0x4b, 8, 0xb9, 0x76);
    SelectObject(hdc, g_hbrGrey);
    Ellipse(hdc, 0x7f, 0x3c, 0x85, 0x42);
    SelectObject(hdc, g_hpenGrey1);
    // the cross-hair's ticks, longer towards the edge
    int lo = 0x40, left = 0x73, right = 0x91, hi = 0x3e;
    int n;
    do {
        MoveToEx(hdc, hi + 0x43, left - 0x43, NULL);
        LineTo(hdc, lo + 0x43, left - 0x43);
        MoveToEx(hdc, hi + 0x43, right - 0x43, NULL);
        LineTo(hdc, lo + 0x43, right - 0x43);
        MoveToEx(hdc, left, hi, NULL);
        LineTo(hdc, left, lo);
        MoveToEx(hdc, right, hi, NULL);
        LineTo(hdc, right, lo);
        lo++;
        left -= 4;
        n = hi - 0x35;
        right += 4;
        hi--;
    } while (n > 0);
    for (int i = 0; i < g_nTanks; i++) {
        if (i == g_nLocalTank)
            continue;
        Tank* t = GetTank(i);
        if (t->flags & TANK_ALIVE)
            DrawBlip(hdc, ScanError(me, t), me->x / CELL_UNITS - t->x / CELL_UNITS,
                     me->y / CELL_UNITS - t->y / CELL_UNITS);
    }
    int a = (me->aim->angle + g_nViewAngle) % 360;
    int dx = g_nSin[a] * 0x37 >> 10;
    int dy = g_nCos[a] * -0x37 >> 10;
    SelectObject(hdc, g_hpenGrey3);
    MoveToEx(hdc, 0x82, 0x3f, NULL);
    LineTo(hdc, dx + 0x82, dy + 0x3f);
    SelectObject(hdc, g_hpenGrey1);
    MoveToEx(hdc, 0x82, 0x3f, NULL);
    LineTo(hdc, 0x82 - dx, 0x3f - dy);
    DrawShadowText(hdc, 5, 3, "Bearing:", g_crGrey, 0);
    DrawDigit(hdc, 6, 0x19, 10, 0x12, a / 100);
    DrawDigit(hdc, 0x12, 0x19, 10, 0x12, (a / 10) % 10);
    DrawDigit(hdc, 0x1e, 0x19, 10, 0x12, a % 10);
}

// 0x4368f0  the tank from the side with its barrel at the elevation
static void DrawElevation(HDC hdc, Tank* me)
{
    SelectObject(hdc, g_hpenGrey1);
    SelectObject(hdc, g_hbrDarkGreen);
    MoveToEx(hdc, 0x104, 0x5a, NULL);
    LineTo(hdc, 0xf4, 0x4a);
    LineTo(hdc, 0xdc, 0x4a);
    LineTo(hdc, 0xdc, 0x78);
    LineTo(hdc, 0x118, 0x78);
    LineTo(hdc, 0x118, 0x6e);
    LineTo(hdc, 0x104, 0x5a);
    // eight points: the barrel's two sides, each from the hub through the middle to the end,
    // pushed apart by 12, 10, 8 and 6 along the normal
    int pt[16];
    int tilt = me->aim->tilt;
    int c = g_nCos[tilt], s = g_nSin[tilt];
    int ex = c * 0x50 >> 10;
    int ey = s * 0x50 >> 10;
    pt[0] = 0x104;          pt[1] = 0x5a;
    pt[2] = ex / 2 + 0x104; pt[3] = 0x5a - ey / 2;
    pt[4] = pt[2];          pt[5] = pt[3];
    pt[6] = ex + 0x104;     pt[7] = 0x5a - ey;
    for (int i = 0; i < 8; i++)
        pt[8 + i] = pt[i];
    int ns = s * 12, nc = c * 12;
    for (int k = 0; k < 4; k++) {
        pt[2 * k] -= ns >> 10;
        pt[2 * k + 1] -= nc >> 10;
        pt[2 * k + 8] += ns >> 10;
        pt[2 * k + 9] += nc >> 10;
        nc += -2 * c;
        ns += -2 * s;
    }
    MoveToEx(hdc, pt[0], pt[1], NULL);
    LineTo(hdc, pt[2], pt[3]);
    LineTo(hdc, pt[10], pt[11]);
    LineTo(hdc, pt[8], pt[9]);
    MoveToEx(hdc, pt[4], pt[5], NULL);
    LineTo(hdc, pt[6], pt[7]);
    LineTo(hdc, pt[14], pt[15]);
    LineTo(hdc, pt[12], pt[13]);
    Ellipse(hdc, 0xf0, 0x46, 0x118, 0x6e);
    Ellipse(hdc, 0xfa, 0x50, 0x10e, 100);
    DrawShadowText(hdc, 200, 3, "Elevation: ", g_crGrey, 0);
    DrawDigit(hdc, 0xdc, 0x19, 10, 0x12, tilt / 10);
    DrawDigit(hdc, 0xe8, 0x19, 10, 0x12, tilt % 10);
}

// 0x436ba0
static void DrawCharge(HDC hdc, Tank* me)
{
    DrawShadowText(hdc, 400, 3, "Charge: ", g_crGrey, 0);
    DrawDigit(hdc, 400, 0x19, 10, 0x12, me->aim->power / 10);
    DrawDigit(hdc, 0x19c, 0x19, 10, 0x12, me->aim->power % 10);
}

// 0x436c20  how badly me's scanners see t, 0 (exactly) to 30. Devices 0, 2 and 4 each give a
// figure; each is 0 unless the target owns the matching counter device (1, 3, 5), which makes
// it shields / 5, computer / 10 or the distance in cells / 8. The best figure counts.
static int ScanError(Tank* me, Tank* t)
{
    if (me == t || !(t->flags & TANK_ALIVE))
        return 0;
    Loadout* mine = me->loadout;
    int err = 30;
    int e;
    if (mine->upgrades[0]) {
        if (!t->loadout->upgrades[1]) {
            e = 0;
        } else {
            int n = t->loadout->cur[0];
            e = (n < 0 ? 0 : n) / 5;
        }
        if (e < 30)
            err = e;
    }
    if (mine->upgrades[2]) {
        if (!t->loadout->upgrades[3]) {
            e = 0;
        } else {
            int n = t->loadout->cur[1];
            e = (n < 0 ? 0 : n) / 10;
        }
        if (e < err)
            err = e;
    }
    if (mine->upgrades[4]) {
        if (!t->loadout->upgrades[5]) {
            e = 0;
        } else {
            int dx = me->x / CELL_UNITS - t->x / CELL_UNITS;
            if (dx < 0)
                dx = -dx;
            int dy = me->y / CELL_UNITS - t->y / CELL_UNITS;
            if (dy < 0)
                dy = -dy;
            int d = dy + dx * 2;
            if (dx <= dy)
                d = dx + dy * 2;
            e = d / 8;
        }
        if (e < err)
            err = e;
    }
    return err;
}

// 0x436d90  a tank on the radar, (dx, dy) cells from the viewer, moved at random by up to the
// error; the worse the error, the vaguer the mark (none from 26)
static void DrawBlip(HDC hdc, int err, int dx, int dy)
{
    if (err >= 30)
        return;
    if (err > 0) {
        int n = bd_rand();
        int s = bd_rand();
        dx += ((s & 1) ? -1 : 1) * (n % (err + 1));
        n = bd_rand();
        s = bd_rand();
        dy += ((s & 1) ? -1 : 1) * (n % (err + 1));
    }
    int ax = dx < 0 ? -dx : dx;
    int ay = dy < 0 ? -dy : dy;
    int d = ay < ax ? ay / 2 + ax : ax / 2 + ay;
    if (d >= 0x80)
        return;
    int sx = -(((dy * g_nViewCos - dx * g_nViewSin) >> 10) * 0x37 / 128);
    int x = sx + 0x82;
    int sy = -(((dx * g_nViewCos + dy * g_nViewSin) >> 10) * 0x37 / 128);
    int y = sy + 0x3f;
    switch ((err + 6) / 8) {
    case 0:                                 // a bold cross
        SelectObject(hdc, g_hpenGrey2);
        MoveToEx(hdc, sx + 0x80, y, NULL);
        LineTo(hdc, sx + 0x84, y);
        MoveToEx(hdc, x, sy + 0x3d, NULL);
        LineTo(hdc, x, sy + 0x41);
        return;
    case 1:                                 // a cross
        SelectObject(hdc, g_hpenGrey1);
        MoveToEx(hdc, sx + 0x80, y, NULL);
        LineTo(hdc, sx + 0x85, y);
        MoveToEx(hdc, x, sy + 0x3d, NULL);
        LineTo(hdc, x, sy + 0x42);
        return;
    case 2:                                 // a diamond
        SelectObject(hdc, g_hpenGrey1);
        MoveToEx(hdc, sx + 0x81, y, NULL);
        LineTo(hdc, x, sy + 0x40);
        LineTo(hdc, sx + 0x83, y);
        LineTo(hdc, x, sy + 0x3e);
        return;
    case 3:                                 // a dot
        SelectObject(hdc, g_hpenGrey1);
        MoveToEx(hdc, x, y, NULL);
        LineTo(hdc, sx + 0x83, sy + 0x40);
    }
}

// --- pages 4-7: the stats ----------------------------------------------------------------

static WRect* s_pStatText = new WRect{ 0xf0, 5, 0x104, 0x5a };      // 0x4a0c80  (0x436fd0)
static HBRUSH s_hbrLevel[4] = {         // 0x4a0cc8  (0x437020) by quarters of the stat
    g_hbrRed, g_hbrOrange, g_hbrYellow, g_hbrWhite
};
static const char* s_pszStatText[4] = {    // 0x457fe0
    "Your Ferro-Concrete bunker is the final barrier protecting your delicate skin from the "
    "enemies radioactive attentions.",
    "Magnetic Shields Deflect the Majority of Ionized Particles.   Once the Shields are Reduced, "
    "your Structure Begins to Melt. ",
    "Your Computer Allows Accurate Targetting. If EMP Destroys the Computer, Excess Energy Goes "
    "to your Structure.",
    "Coolant Protects your Computer EMP Damage. Once the Coolant Vaporizes your Computer will "
    "Begin to Degrade."
};
static const char* s_pszStatUnit[4] = { "centimeters", "teslas", "percent", "joules" };  // 0x457ff0, unused

static void DrawStatPage(int i);
static void DrawStatBar(HDC hdc, Tank* me, int i);

// 0x437050
bool SupplyPoll1(Container*)
{
    DrawStatPage(0);
    return false;
}

// 0x437060
bool SupplyPoll2(Container*)
{
    DrawStatPage(1);
    return false;
}

// 0x437070
bool SupplyPoll3(Container*)
{
    DrawStatPage(2);
    return false;
}

// 0x437080
bool SupplyPoll4(Container*)
{
    DrawStatPage(3);
    return false;
}

// 0x437090  the stat's text, damage, level on big digits, the bar and what the supply chosen
// in battle.cpp's list would heal
static void DrawStatPage(int i)
{
    HDC hdc;
    char sz[256];
    g_lpDDSPanel->GetDC(&hdc);
    SelectObject(hdc, g_hfFixedsys9);
    Tank* me = GetTank(g_nLocalTank);
    DrawShadowTextRect(hdc, s_pszStatText[i], (RECT*)s_pStatText, g_crGrey, DT_WORDBREAK);
    int cap = me->loadout->cap[i];
    sprintf(sz, "DamageLevels: %d%%", 100 - me->loadout->Stat(i) * 0x65 / (cap + 1));
    DrawShadowText(hdc, 0xf0, 0x6e, sz, g_crGrey, 0);
    int k = g_nSupplySel[i];
    if (k >= 0 && k < NUM_SUPPLIES) {
        sprintf(sz, "Heal+%d%%", g_pSupply[k]->value * 0x65
                / (me->loadout->cap[g_pSupply[k]->kind] + 1));
        DrawShadowText(hdc, 6, 0x1e, sz, g_crGrey, 0);
    }
    SelectObject(hdc, g_hfTimes24);
    DrawShadowText(hdc, 0x50, 2, g_pszStatName[i], g_crGrey, 0);
    int n = me->loadout->Stat(i);
    if (n / 100 != 0)
        DrawDigit(hdc, 10, 5, 0xc, 0x14, n / 100);
    DrawDigit(hdc, 0x19, 5, 0xc, 0x14, (n / 10) % 10);
    DrawDigit(hdc, 0x28, 5, 0xc, 0x14, n % 10);
    DrawStatBar(hdc, me, i);
    g_lpDDSPanel->ReleaseDC(hdc);
}

// 0x4372b0  green to the maximum, dark green beyond it, the level over it coloured by quarters
static void DrawStatBar(HDC hdc, Tank* me, int i)
{
    RECT rc;
    SetRect(&rc, 0xf0, 100, 400, 0x6e);
    FillRect(hdc, &rc, g_hbrGreen);
    int w = rc.right - rc.left;
    int m = me->loadout->max[i] * (w + 1) / (me->loadout->cap[i] + 1);
    rc.left += m;
    FillRect(hdc, &rc, g_hbrDarkGreen);
    rc.left -= m;
    if (me->loadout->Stat(i) > 0) {
        rc.right = me->loadout->Stat(i) * (w + 1) / (me->loadout->cap[i] + 1) + rc.left;
        int cap = me->loadout->cap[i];
        FillRect(hdc, &rc, s_hbrLevel[(me->loadout->Stat(i) << 2) / (cap + 1)]);
    }
    rc.right = rc.left + w;
    FrameRect(hdc, &rc, g_hbrGrey);
}

// --- seven-segment digits ----------------------------------------------------------------

// 0x458000  segments of 0-9: 1 top, 2 top left, 4 top right, 8 middle, 0x10 bottom left,
// 0x20 bottom right, 0x40 bottom
static const BYTE s_bySegments[10] = { 0x77, 0x24, 0x5d, 0x6d, 0x2e, 0x6b, 0x7b, 0x25, 0x7f, 0x2f };

static void DrawSegments(HDC hdc, int l, int t, int r, int b, int n);

// 0x4373e0
static void DrawDigit(HDC hdc, int x, int y, int w, int h, int n)
{
    RECT rc;
    SetRect(&rc, x, y, w + x, h + y);
    DrawSegments(hdc, rc.left, rc.top, rc.right, rc.bottom, n);
}

// 0x437440  each segment three lines thick, bevelled
static void DrawSegments(HDC hdc, int l, int t, int r, int b, int n)
{
    BYTE seg = s_bySegments[n];
    int m = (b + t) / 2;
    SelectObject(hdc, g_hpenGrey1);
    if (seg & 1) {
        MoveToEx(hdc, l + 1, t, NULL);
        LineTo(hdc, r - 1, t);
        MoveToEx(hdc, l + 2, t + 1, NULL);
        LineTo(hdc, r - 2, t + 1);
        MoveToEx(hdc, l + 3, t + 2, NULL);
        LineTo(hdc, r - 3, t + 2);
    }
    if (seg & 2) {
        MoveToEx(hdc, l, t + 1, NULL);
        LineTo(hdc, l, m - 1);
        MoveToEx(hdc, l + 1, t + 2, NULL);
        LineTo(hdc, l + 1, m - 1);
        MoveToEx(hdc, l + 2, t + 3, NULL);
        LineTo(hdc, l + 2, m - 2);
    }
    if (seg & 4) {
        MoveToEx(hdc, r - 1, t + 1, NULL);
        LineTo(hdc, r - 1, m - 1);
        MoveToEx(hdc, r - 2, t + 2, NULL);
        LineTo(hdc, r - 2, m - 1);
        MoveToEx(hdc, r - 3, t + 3, NULL);
        LineTo(hdc, r - 3, m - 2);
    }
    if (seg & 8) {
        MoveToEx(hdc, l + 3, m - 2, NULL);
        LineTo(hdc, r - 3, m - 2);
        MoveToEx(hdc, l + 2, m - 1, NULL);
        LineTo(hdc, r - 2, m - 1);
        MoveToEx(hdc, l + 3, m, NULL);
        LineTo(hdc, r - 3, m);
    }
    if (seg & 0x10) {
        MoveToEx(hdc, l, m, NULL);
        LineTo(hdc, l, b - 1);
        MoveToEx(hdc, l + 1, m, NULL);
        LineTo(hdc, l + 1, b - 2);
        MoveToEx(hdc, l + 2, m + 1, NULL);
        LineTo(hdc, l + 2, b - 3);
    }
    if (seg & 0x20) {
        MoveToEx(hdc, r - 1, m, NULL);
        LineTo(hdc, r - 1, b - 1);
        MoveToEx(hdc, r - 2, m, NULL);
        LineTo(hdc, r - 2, b - 2);
        MoveToEx(hdc, r - 3, m + 1, NULL);
        LineTo(hdc, r - 3, b - 3);
    }
    if (seg & 0x40) {
        MoveToEx(hdc, l + 3, b - 3, NULL);
        LineTo(hdc, r - 3, b - 3);
        MoveToEx(hdc, l + 2, b - 2, NULL);
        LineTo(hdc, r - 2, b - 2);
        MoveToEx(hdc, l + 1, b - 1, NULL);
        LineTo(hdc, r - 1, b - 1);
    }
}

// --- the turn order ----------------------------------------------------------------------

const char* g_pszTurnEvent[6] = {   // 0x458348
    "Dust Storm", "Acid Rain", "Earthquake", "Development", "Taxes!!!", "Reporters"
};

// 0x437780
void TurnQueue::Reset(void)
{
    count = 0;
    turn = 1;
}

// 0x437790
void TurnQueue::Remove(int who)
{
    int i = Find(who);
    if (i >= 0)
        RemoveAt(i);
}

// 0x4377b0
void TurnQueue::MoveTo(int who, int pos)
{
    if (slot[pos] != who) {
        Remove(who);
        if (InsertAt(pos))
            slot[pos] = who;
    }
}

// 0x4377e0  the turn passes; a tank still alive goes to the back of the queue
void TurnQueue::Next(void)
{
    int who = slot[0];
    turn++;
    RemoveAt(0);
    if (who < 8) {
        Tank* t = GetTank(who);
        if (!(t->flags & TANK_DYING) && (t->flags & TANK_ALIVE) && count < TURN_SLOTS)
            slot[count++] = who;
    }
}

// 0x437830
const char* TurnQueue::NameAt(int i)
{
    if (i < 0 || i >= count)
        return NULL;
    int who = slot[i];
    if (who < 8)
        return GetTank(who)->name;
    return g_pszTurnEvent[who - 8];
}

// 0x437870
int TurnQueue::ColorAt(int i)
{
    if (i < 0 || i >= count || slot[i] > 7)
        return 0;
    return GetTank(slot[i])->color;
}

// 0x4378a0
int TurnQueue::LastTank(void)
{
    for (int i = count - 1; i >= 0; i--)
        if (slot[i] < 8)
            return slot[i];
    return 8;
}

// 0x4378d0
void TurnQueue::RemoveAt(int i)
{
    if (i < 0 || i >= TURN_SLOTS)
        return;
    for (; i < count - 1; i++)
        slot[i] = slot[i + 1];
    count--;
}

// 0x437910
bool TurnQueue::InsertAt(int i)
{
    if (count >= TURN_SLOTS)
        return false;
    for (int j = count; j > i; j--)
        slot[j] = slot[j - 1];
    count++;
    return true;
}

// 0x437950
int TurnQueue::Find(int who)
{
    for (int i = 0; i < count; i++)
        if (slot[i] == who)
            return i;
    return -1;
}

// 0x437980
int ActiveTank(void)
{
    if (g_Turns.count <= 0)
        return -1;
    return g_Turns.slot[0];
}

// 0x4379a0
Tank* ActiveTankPtr(void)
{
    return GetTank(ActiveTank());
}

// 0x4379b0  one player against the computer. The player goes first, unless they took their
// time in the store: every 300 / g_nTanks seconds there lets one more computer tank go first.
void QueueSolo(void)
{
    Trace("--prepSingQueue");
    unsigned now = (unsigned)time(NULL);
    int late = now > (unsigned)g_tScreenChange ? (int)((now - g_tScreenChange) * g_nTanks / 300) : 0;
    int i = 1;
    for (; i < g_nTanks && late > 0; i++, late--)
        if (g_Turns.count < TURN_SLOTS)
            g_Turns.slot[g_Turns.count++] = i;
    if (g_Turns.count < TURN_SLOTS)
        g_Turns.slot[g_Turns.count++] = 0;
    for (; i < g_nTanks; i++)
        if (g_Turns.count < TURN_SLOTS)
            g_Turns.slot[g_Turns.count++] = i;
}

// 0x437a60  several players at one computer: in slot order
void QueueHotSeat(void)
{
    Trace("--prepHotQueue");
    for (int i = 0; i < g_nTanks; i++)
        if (g_Turns.count < TURN_SLOTS)
            g_Turns.slot[g_Turns.count++] = i;
}

// 0x437aa0  network game, on the host: a player has reached the battle (slot < 0: start
// without waiting). The computer tanks are spread among the players as they arrive.
void QueueNetPlayer(int who)
{
    Trace("AddNPQ");
    if (!g_bNetGame || !g_bHost)
        return;
    int target;
    if (who < 0) {
        target = g_nTanks;
    } else {
        int queued = 0;
        for (int i = 0; i < g_nTanks; i++)
            if (g_Round.slotId[i] != -1 && g_Turns.Find(i) >= 0)
                queued++;
        target = (queued + 1) * g_nTanks / g_nHumans;
        if (g_Turns.count < TURN_SLOTS)
            g_Turns.slot[g_Turns.count++] = who;
    }
    Trace("AddNPQ=[n%d][t%d][o%d][h%d]", who, target, g_Turns.count, g_nHumans);
    // QUIRK: if every computer tank is queued already and the target is still not met, this
    // never ends. With target <= g_nTanks it cannot happen.
    while (g_Turns.count < target) {
        for (int i = 0; i < g_nTanks; i++) {
            if (g_Round.slotId[i] == -1 && g_Turns.Find(i) < 0) {
                if (g_Turns.count < TURN_SLOTS)
                    g_Turns.slot[g_Turns.count++] = i;
                break;
            }
        }
    }
    NetSendTurns();
    Trace("AddNPQ-done");
}

// --- the frame ---------------------------------------------------------------------------

int   g_nFrame;                         // 0x4a0cdc  GetTickCount() / 60 (animations)
DWORD g_dwTurnStart;                    // 0x4a0cd8  GetTickCount() at the start of the turn;
                                        //           pauses (dialogs.cpp) move it on
int   g_nPhase;                         // 0x4a0ce0  0-4, see the top of the file
bool  g_bNewRound = true;               // 0x458848  the round's first frame: the turn clock starts
DWORD g_dwTurnTime = 0xc000;           // 0x4583f8  ms a human has for a turn

static bool RoundOver(void);
static bool AllPlayersReady(void);
void EndTurn(void);
static void AwaitShots(void);
static bool AllPlayersAcked(void);
static void DrawBanner(void);

// 0x437c00
void BattleFrame(void)
{
    DWORD now = GetTickCount();
    g_nFrame = FanBattleClock() / 60;   // FAN: was now / 60 (see FanBattleClock)
    if (!g_bNetGame && g_pBattle->HasModalChild()) {
        // a dialog is up: the game stands still
        g_nBattleDirty |= 0xc;
        g_pBattle->Redraw(0);
        PresentScreen();
        return;
    }
    ThinkIdle();
    Tank* t = ActiveTankPtr();
    if (t == NULL)
        return;
    t->IsLocal();
    if (!g_bBattleReady) {
        g_bBattleReady = AllPlayersReady();
        g_nBattleDirty |= 0x20;
    }
    if (g_bBattleReady && g_bNewRound) {
        g_bNewRound = false;
        g_dwTurnStart = now;
    }
    g_nBattleDirty |= 0x4c;
    g_pBattle->Redraw(2);
    DrawBanner();
    if (!g_bShakeScreen)
        PresentScreen();
    else
        ShakeScreen();
    if (!g_bBattleReady)
        return;
    switch (g_nPhase) {
    case 0:     // the active tank aims
        if (g_nGameSpeed > 1 || FanAiHurry() || g_dwTurnStart + 1000 <= now) {    // FAN: AiSpeed
            if (!(t->flags & TANK_DYING)) {
                if (!(t->flags & TANK_HUMAN))
                    ComputerTurn(t);
                else if (t->IsLocal() && g_dwTurnTime + g_dwTurnStart < now)
                    t->StartTurn();         // out of time
            } else {
                DyingTurn(t);
            }
            if (t->aim->_18) {              // fired
                g_nPhase = 1;
                g_nBattleDirty |= 0x20;
                return;
            }
            g_nBattleDirty |= 0x20;
            return;
        }
        break;
    case 1:
        LaunchShot();
        g_nPhase = 2;
        g_nBattleDirty |= 0x20;
        return;
    case 2:
        AwaitShots();
        return;
    case 3:
        EndTurn();
    }
}

// 0x437dd0  one tank or none left, every one passed in a row, or the radiation at its limit
static bool RoundOver(void)
{
    int alive = g_nTanks - g_Round.dead;
    if (alive < 2)
        return true;
    if (alive == g_Round.streak)
        return true;
    if (g_Round.radiation < g_nRadLimit)
        return false;
    ShowBanner(true);
    return true;
}

// 0x437e10  in a network game: every player in the session has loaded the round
static bool AllPlayersReady(void)
{
    if (g_bNetGame) {
        for (int i = 0; i < g_nTanks; i++)
            if (g_Round.slotId[i] != -1 && g_Round.control[i] != 3)
                return false;
    }
    return true;
}

// 0x437e60  phase 3: the next tank's turn, or the results.
// 2.04: a tank that has just had its dying turn dies first, then the round-over test runs. 2.03
// tested first and let it die after the queue had moved on, so the round went on for one more
// turn after the last tank's final shot. 2.04 also checks the tank pointer for NULL.
void EndTurn(void)
{
    if (!AllPlayersAcked())
        return;
    Tank* t = GetTank(ActiveTank());
    if (t != NULL && (t->flags & TANK_DYING))
        t->Die();
    if (RoundOver()) {
        g_nPhase = 4;
        if (g_bHost)
            PostMessage(g_hWnd, WM_BD_RESULTS, 0, 0);
        return;
    }
    g_Turns.Next();
    if (g_nLocalTank != ActiveTank())
        SwitchBattlePlayer(g_pBattle, ActiveTank());
    // the dead leave the queue; the dying go to the front, to say their last words
    int front = 0;
    for (int i = 0; i < g_nTanks; i++) {
        Tank* p = GetTank(i);
        if (!(p->flags & TANK_ALIVE))
            g_Turns.Remove(i);
        else if (p->flags & TANK_DYING)
            g_Turns.MoveTo(i, front++);
    }
    // QUIRK: with nobody queued ActiveTankPtr is NULL and this crashes.
    Tank* a = ActiveTankPtr();
    g_dwTurnStart = GetTickCount();
    if (a->quipState == 2)
        a->quipState = 1;
    g_nPhase = 0;
    g_nBattleDirty |= 0x10;
}

// 0x437fc0  phase 2: the shots fly until none is left
static void AwaitShots(void)
{
    if (g_nShots < 1) {
        ActiveTankPtr()->NewTurn(g_bPeaceShot);
        NetSendTurnDone();
        g_nPhase = 3;
        return;
    }
    MoveShots();
}

// 0x438000  in a network game: every player has seen this turn
static bool AllPlayersAcked(void)
{
    if (g_bNetGame) {
        for (int i = 0; i < g_nTanks; i++)
            if (g_Round._40[i] < g_Turns.turn && g_Round.slotId[i] != -1)
                return false;
    }
    return true;
}

// --- the toolbar -------------------------------------------------------------------------

// Never drawn: the static initialisers make them, nothing uses them.
static Sprite* s_pUnusedA[4] = {        // 0x4a0d08  (0x438070)
    new Sprite(&g_lpDDSSprites, 300, 0xdc, 0x32, 0x14), new Sprite(&g_lpDDSSprites, 300, 0xf0, 0x32, 0x14),
    new Sprite(&g_lpDDSSprites, 300, 0x104, 0x32, 0x14), new Sprite(&g_lpDDSSprites, 300, 0x118, 0x32, 0x14)
};
static Sprite* s_pUnusedB[4] = {        // 0x4a0d18  (0x4381d0)
    new Sprite(&g_lpDDSSprites, 0x168, 0xf8, 0x24, 0xd), new Sprite(&g_lpDDSSprites, 0x168, 0x105, 0x24, 0xd),
    new Sprite(&g_lpDDSSprites, 0x168, 0x112, 0x24, 0xd), new Sprite(&g_lpDDSSprites, 0x168, 0x11f, 0x24, 0xd)
};
static Sprite* s_pStatusBack = new Sprite(&g_lpDDSSprites, 0x140, 0, 0x5a, 0x6c);  // 0x4a0d00  (0x438330)
static WRect s_rcRadGauge = { 0x278, 0x3a, 4, 0x19e };     // 0x4a0ce8  (0x4383c0; 0x4383f0 registers
                                                            // its empty destructor 0x414640 with atexit)
static HBRUSH s_hbrUnused[4] = {        // 0x4a0d28  (0x438410) unused
    CreateSolidBrush(0x0000ff), CreateSolidBrush(0x0080ff), CreateSolidBrush(0x00ffff),
    CreateSolidBrush(0x00ff00)
};
static WRect* s_pStatBar[4] = {         // 0x4a0d38  (0x438460)
    new WRect{ 0xe, 0xc3, 0x5f, 4 }, new WRect{ 0xe, 0xf7, 0x5f, 4 },
    new WRect{ 0xe, 299, 0x5f, 4 }, new WRect{ 0xe, 0x15f, 0x5f, 4 }
};
static const POINT s_ptDamageIcon[4] = {    // 0x44d628
    { 0x35, 0x9d }, { 0x35, 0xd1 }, { 0x35, 0x105 }, { 0x35, 0x139 }
};
static RECT s_rcTurnBar = { 4, 4, 0x27c, 0x15 };    // 0x44d648
// 0x458400  palette entries of the bars, one for each of their four rows: 0 lost (between the
// level and the maximum), 1 the radiation to come, 2-5 the level by quarters (5 worst)
static int s_nBarColor[6][4] = {
    { 0x3b, 0x3f, 0x3b, 0x37 }, { 0xca, 0xcc, 0xca, 0xc9 }, { 0x4d, 0x4f, 0x4d, 0x4c },
    { 0xb2, 0xb6, 0xb2, 0xae }, { 0xae, 0xb0, 0xae, 0xac }, { 0x16, 0x18, 0x16, 0x15 }
};
static int s_nErrorStart = -100;        // 0x458460  s_nIconFrame when the error went up
static const char* s_pszError = "Error!";   // 0x458464
static unsigned s_nIconFrame;           // 0x4a0d48  g_nFrame / 3 the icons were drawn at

// 0x438520  the four damage icons (animated, eight frames, the row by the stat's quarter) and
// the blinking "Error!" when the fire button was refused
void DrawDamageIcons(IDirectDrawSurface* s)
{
    Tank* me = GetTank(g_nLocalTank);
    unsigned f = (unsigned)g_nFrame / 3;
    if (f != s_nIconFrame) {
        s_nIconFrame = f;
        for (int i = 0; i < 4; i++) {
            int cap = me->loadout->cap[i];
            int n = me->loadout->Stat(i);
            Sprite* p = new Sprite(&g_lpDDSDamage, (f & 7) * 0x38,
                                   ((i * 4 - (n << 2) / (cap + 1)) + 3) * 0x21, 0x38, 0x21);
            p->Draw(s, s_ptDamageIcon[i].x, s_ptDamageIcon[i].y);
            if (p != NULL)
                delete p;
        }
    }
    int k = (int)(s_nIconFrame - s_nErrorStart) / 4;
    if (k == 0 || k == 2 || k == 4) {
        HDC hdc;
        s->GetDC(&hdc);
        SelectObject(hdc, g_hfTimes24);
        SetTextAlign(hdc, TA_CENTER);
        SetBkColor(hdc, RGB(255, 0, 0));      // palette.cpp's s_crRed (0x4565a4)
        SetTextColor(hdc, g_crWhite);
        DrawPlainText(hdc, 0x51, 0x10a, s_pszError);
        s->ReleaseDC(hdc);
    }
}

// 0x438700  the fire button refused (shots.cpp)
void ShowFireError(void)
{
    g_sndUI[8]->Play(g_nSoundLevel, false);
    s_nErrorStart = s_nIconFrame;
}

// 0x438720  the stat bars under the icons: the level, what is lost of the maximum, then black
void DrawStatBars(IDirectDrawSurface* s)
{
    DDSURFACEDESC dd;
    if (LockSurface(s, &dd) != DD_OK)
        return;
    Tank* me = GetTank(g_nLocalTank);
    for (int i = 0; i < 4; i++) {
        WRect* r = s_pStatBar[i];
        int w = r->w;
        BYTE* row = (BYTE*)dd.lpSurface + r->y * dd.lPitch + r->x;
        int cap = me->loadout->cap[i];
        int lvl = me->loadout->Stat(i) * (w + 1) / (cap + 1);
        Loadout* lo = me->loadout;
        cap = lo->cap[i];
        int max = lo->max[i] * (r->w + 1) / (cap + 1);
        int q = (lo->Stat(i) << 2) / (cap + 1);
        for (int j = 0; j < 4; j++) {
            if (lvl > 0)
                memset(row, s_nBarColor[5 - q][j], lvl);
            // QUIRK: a level above the maximum would make this count negative (a huge fill)
            if (max > 0)
                memset(row + lvl, s_nBarColor[0][j], max - lvl);
            if (w > 0)
                memset(row + max, 0, w - max);
            row += dd.lPitch;
        }
    }
    s->Unlock(dd.lpSurface);
}

static void FillShade(DDSURFACEDESC dd, RECT rc, BYTE color);

// 0x438930  the turn order across the top: a shaded box in each tank's colour with its name
void DrawTurnBar(IDirectDrawSurface* s)
{
    int n = g_Turns.count;
    DDSURFACEDESC dd;
    char sz[80];
    if (LockSurface(s, &dd) != DD_OK)
        return;
    int w = s_rcTurnBar.right - s_rcTurnBar.left;
    if (n < 1) {
        FillShade(dd, s_rcTurnBar, g_byTankColor[0][0]);
    } else {
        for (int i = 0, x = 0; i < n; i++, x += w) {
            BYTE c = (BYTE)g_Turns.ColorAt(i);
            RECT rc = { x / n + 4, s_rcTurnBar.top, (x + w) / n + 4, s_rcTurnBar.bottom };
            FillShade(dd, rc, c);
        }
    }
    s->Unlock(dd.lpSurface);
    HDC hdc;
    s->GetDC(&hdc);
    SelectObject(hdc, g_hfArial15);
    SetTextColor(hdc, g_crBlack);
    SetTextAlign(hdc, TA_CENTER);
    SetBkMode(hdc, TRANSPARENT);
    if (n < 1) {
        SetTextColor(hdc, g_crWhite);
        DrawPlainText(hdc, (s_rcTurnBar.right + s_rcTurnBar.left) / 2, s_rcTurnBar.top + 2,
                      "*** Empty ***");
    } else {
        for (int i = 0, x = 0; i < n; i++, x += w) {
            const char* psz = g_Turns.NameAt(i);
            int l = x / n + 4;
            int r = (x + w) / n + 4;
            // QUIRK: >= where > was meant (only matters past the end of the queue)
            int who = g_Turns.count >= i ? g_Turns.slot[i] : -1;
            if (g_bNetGame && g_Round.slotId[who] != -1) {
                sprintf(sz, "(%d) %s", who + 1, psz);
                psz = sz;
            }
            DrawPlainText(hdc, (l + r) / 2, s_rcTurnBar.top + 2, psz);
        }
    }
    s->ReleaseDC(hdc);
}

// 0x438c40  the turn's time as 63 lights down the toolbar, lit as it runs out (the local
// player's turn only)
void DrawTurnTimer(IDirectDrawSurface* s)
{
    if (!g_bBattleReady)
        return;
    Tank* t = ActiveTankPtr();
    if (t == NULL || !t->IsLocal())
        return;
    DDSURFACEDESC dd;
    if (LockSurface(s, &dd) != DD_OK)
        return;
    int p = dd.lPitch;
    BYTE* b = (BYTE*)dd.lpSurface + p * 0x9d + 5;
    int used = (int)((GetTickCount() * 0x3f - g_dwTurnStart * 0x3f) / g_dwTurnTime);
    for (int i = 0; i < 0x3f; i++) {
        if (used < i) {
            b[0] = 0x12;     b[1] = 0x18;         b[2] = 0x18;         b[3] = 0x12;
            b[p] = 0x18;     b[p + 1] = 0x1c;     b[p + 2] = 0x1c;     b[p + 3] = 0x18;
            b[2 * p] = 0x18; b[2 * p + 1] = 0x18; b[2 * p + 2] = 0x18; b[2 * p + 3] = 0x18;
            b[3 * p] = 0x12; b[3 * p + 1] = 0x18; b[3 * p + 2] = 0x18; b[3 * p + 3] = 0x12;
        } else {
            b[0] = 0x28;     b[1] = 0x32;         b[2] = 0x32;         b[3] = 0x28;
            b[p] = 0x32;     b[p + 1] = 0x1e;     b[p + 2] = 0x1e;     b[p + 3] = 0x32;
            b[2 * p] = 0x32; b[2 * p + 1] = 0x32; b[2 * p + 2] = 0x1e; b[2 * p + 3] = 0x32;
            b[3 * p] = 0x28; b[3 * p + 1] = 0x32; b[3 * p + 2] = 0x32; b[3 * p + 3] = 0x28;
        }
        b += p * 5;
    }
    s->Unlock(dd.lpSurface);
}

// 0x438d90  the radiation gauge on the right: the part still to come from the top, the
// radiation reached below it (red within 50 of the limit)
void DrawRadGauge(IDirectDrawSurface* s)
{
    DDSURFACEDESC dd;
    int h = s_rcRadGauge.h;
    if (LockSurface(s, &dd) != DD_OK)
        return;
    BYTE* b = (BYTE*)dd.lpSurface + s_rcRadGauge.y * dd.lPitch + s_rcRadGauge.x;
    int n = h * g_Round.radiation / g_nRadLimit;
    n = n > h ? 0 : h - n;
    int i = 0;
    if (n > 0) {
        for (int k = n; k != 0; k--) {
            b[0] = (BYTE)s_nBarColor[1][0];
            b[1] = (BYTE)s_nBarColor[1][1];
            b[2] = (BYTE)s_nBarColor[1][2];
            b[3] = (BYTE)s_nBarColor[1][3];
            b += dd.lPitch;
        }
        i = n;
    }
    if (i < h) {
        int c = g_nRadLimit - g_Round.radiation < 0x33 ? 5 : 3;
        for (int k = h - i; k != 0; k--) {
            b[0] = (BYTE)s_nBarColor[c][0];
            b[1] = (BYTE)s_nBarColor[c][1];
            b[2] = (BYTE)s_nBarColor[c][2];
            b[3] = (BYTE)s_nBarColor[c][3];
            b += dd.lPitch;
        }
    }
    s->Unlock(dd.lpSurface);
}

// 0x438e90  the status box: whose turn, the player's name, score and kills; in a network
// game before everyone is in, the time left to join. 2.04 moved the text 6 pixels left and up
// and put the score above the kills (2.03: kills, then score).
void DrawStatus(IDirectDrawSurface* s)
{
    char sz[256];
    int y;
    s_pStatusBack->Draw(s, 0xd, 0x20);
    Tank* me = GetTank(g_nLocalTank);
    GetTickCount();
    HDC hdc;
    s->GetDC(&hdc);
    SelectObject(hdc, g_hfArial12);
    SetTextColor(hdc, 0xe8ffe8);
    SetTextAlign(hdc, TA_CENTER);
    SetBkMode(hdc, TRANSPARENT);
    if (!g_bNetGame || g_bBattleReady) {
        const char* psz;
        if (!(me->flags & TANK_ALIVE))
            psz = "---DEAD---";
        else if (ActiveTank() == g_nLocalTank)
            psz = "YOUR TURN!";
        else
            psz = "Waiting...";
        DrawPlainText(hdc, 0x3f, 0x24, psz);
        if (!g_bNetGame) {
            psz = me->name;
        } else {
            sprintf(sz, "(%d) %s", g_nLocalTank + 1, me->name);
            psz = sz;
        }
        DrawPlainText(hdc, 0x3f, 0x2e, psz);
        sprintf(sz, "Score: %d", me->damage);
        DrawPlainText(hdc, 0x3f, 0x38, sz);
        sprintf(sz, "Kills: %d", me->kills);
        y = 0x42;
    } else {
        DrawPlainText(hdc, 0x3f, 0x24, "Waiting...");
        unsigned d = (unsigned)(time(NULL) - g_tScreenChange);
        unsigned left = d < 301 ? 300 - d : 0;
        sprintf(sz, "Time %d:%d%d", left / 60, (left / 10) % 6, left % 10);
        y = 0x2e;
    }
    DrawPlainText(hdc, 0x3f, y, sz);
    s->ReleaseDC(hdc);
}

// 0x4390e0  fills rc with the colour's shades in diagonal bands (12 bands, 6 for colours past
// 4). QUIRK: the band is counted from the absolute row, not from rc.top.
static void FillShade(DDSURFACEDESC dd, RECT rc, BYTE color)
{
    BYTE* row = (BYTE*)dd.lpSurface + rc.top * dd.lPitch;
    int bands = color > 4 ? 6 : 12;
    BYTE base = g_byTankColor[color][0];
    for (; rc.top < rc.bottom; rc.top++) {
        for (int x = rc.left; x < rc.right; x++)
            row[x] = base + (BYTE)(((x - rc.left) - rc.top) / ((bands + rc.right - rc.left - 1) / bands));
        row += dd.lPitch;
    }
}

// --- the banner --------------------------------------------------------------------------

// DEAD when the local player's tank dies, RAD when the radiation ends the round: the letters
// appear one by one, every 750 ms, with a sound, in red boxes and quarter circles over the view.
struct BannerPart { int x, y, w, h, shape; };      // shape: 0 box, 1-3 quarter circles

static const BannerPart s_BannerDead[22] = {        // 0x458468
    { 20, 140, 80, 40, 0 },   { 20, 300, 80, 40, 0 },   { 20, 180, 40, 120, 0 },
    { 100, 180, 40, 120, 0 }, { 100, 140, 40, 40, 2 },  { 100, 300, 40, 40, 3 },
    { 180, 140, 120, 40, 0 }, { 180, 300, 120, 40, 0 }, { 180, 180, 40, 120, 0 },
    { 220, 220, 40, 40, 0 },
    { 340, 140, 40, 40, 1 },  { 420, 140, 40, 40, 2 },  { 380, 140, 40, 40, 0 },
    { 380, 220, 40, 40, 0 },  { 340, 180, 40, 160, 0 }, { 420, 180, 40, 160, 0 },
    { 500, 140, 80, 40, 0 },  { 500, 300, 80, 40, 0 },  { 500, 180, 40, 120, 0 },
    { 580, 180, 40, 120, 0 }, { 580, 140, 40, 40, 2 },  { 580, 300, 40, 40, 3 },
};
static const int s_nDeadParts[4] = { 6, 10, 16, 22 };     // 0x458620  D, DE, DEA, DEAD
static const BannerPart s_BannerRad[20] = {         // 0x458630
    { 100, 140, 80, 40, 0 },  { 100, 180, 40, 160, 0 }, { 180, 140, 40, 40, 2 },
    { 140, 220, 60, 40, 0 },  { 180, 260, 40, 80, 0 },  { 180, 180, 40, 40, 0 },
    { 200, 220, 20, 20, 3 },  { 200, 240, 20, 20, 2 },
    { 260, 140, 40, 40, 1 },  { 340, 140, 40, 40, 2 },  { 300, 140, 40, 40, 0 },
    { 300, 220, 40, 40, 0 },  { 260, 180, 40, 160, 0 }, { 340, 180, 40, 160, 0 },
    { 420, 140, 80, 40, 0 },  { 420, 300, 80, 40, 0 },  { 420, 180, 40, 120, 0 },
    { 500, 180, 40, 120, 0 }, { 500, 140, 40, 40, 2 },  { 500, 300, 40, 40, 3 },
};
// 0x4587c0  R, RA, RAD. QUIRK: DrawBanner reads five counts; the last two are s_nBannerStep and
// s_nBannerSteps, which follow in memory. With three steps for RAD they are never reached.
static const int s_nRadParts[3] = { 8, 14, 20 };
static DWORD s_dwBannerStart;           // 0x4a0cfc
static bool  s_bBannerRad;              // 0x4a0cf8
static int   s_nBannerStep = 1;         // 0x4587cc  letters shown - 1
static int   s_nBannerSteps = 1;        // 0x4587d0  letters in the word

static void QuarterTopLeft(HDC hdc, LONG* rc);
static void QuarterTopRight(HDC hdc, LONG* rc);
static void QuarterBottomRight(HDC hdc, LONG* rc);

// 0x439190
void ShowBanner(bool rad)
{
    s_dwBannerStart = GetTickCount();
    s_bBannerRad = rad;
    s_nBannerStep = -1;
    s_nBannerSteps = 4 - (rad != false);
}

// 0x4391c0  the banner is still being spelled out
bool BannerShowing(void)
{
    return s_nBannerStep < s_nBannerSteps;
}

// 0x4391e0
static void DrawBanner(void)
{
    if (s_nBannerStep >= s_nBannerSteps)
        return;
    DWORD dt = GetTickCount() - s_dwBannerStart;
    unsigned want;
    if (dt < (unsigned)s_nBannerSteps * 750) {
        want = dt / 750;
    } else {
        want = s_nBannerSteps - 1;
        if ((unsigned)(s_nBannerSteps + 2) * 750 <= dt)
            want = s_nBannerSteps;
    }
    if (s_nBannerStep < (int)want) {
        s_nBannerStep++;
        if (s_nBannerStep == s_nBannerSteps)
            return;
        g_sndUI[11]->Play(g_nSoundLevel, false);
    }
    HDC hdc;
    RECT rc;
    g_lpDDSBack->GetDC(&hdc);
    int step = s_nBannerStep;
    if (step > 3)
        step = 4;
    SelectObject(hdc, g_hbrRed);
    SelectObject(hdc, g_hpenRed1);
    const BannerPart* part = s_bBannerRad ? s_BannerRad : s_BannerDead;
    const int* count = s_bBannerRad ? s_nRadParts : s_nDeadParts;
    for (int i = 0; i < count[step]; i++, part++) {
        SetRect(&rc, part->x, part->y, part->x + part->w, part->h + part->y);
        if (s_nBannerStep == 4) {       // shrunk into the status box (never reached)
            rc.left = rc.left / 7 + 0xf;
            rc.right = rc.right / 7 + 0xf;
            rc.top = rc.top / 7 + 0x20;
            rc.bottom = rc.bottom / 7 + 0x20;
        }
        switch (part->shape) {
        case 0:
            FillRect(hdc, &rc, g_hbrRed);
            break;
        case 1:
            QuarterTopLeft(hdc, &rc.left);
            break;
        case 2:
            QuarterTopRight(hdc, &rc.left);
            break;
        case 3:
            QuarterBottomRight(hdc, &rc.left);
        }
    }
    g_lpDDSBack->ReleaseDC(hdc);
}

// FAN: for FanBattleInterFrame (battle.cpp)
void FanDrawBanner(void)
{
    DrawBanner();
}

// 0x439420  the quarter circle filling rc, round at the top left
static void QuarterTopLeft(HDC hdc, LONG* rc)
{
    int l = rc[0], t = rc[1];
    Pie(hdc, l, t, rc[2] * 2 - l, rc[3] * 2 - t, rc[2], t, l, rc[3]);
}

// 0x439450  round at the top right
static void QuarterTopRight(HDC hdc, LONG* rc)
{
    int t = rc[1], r = rc[2];
    Pie(hdc, rc[0] * 2 - r, t, r, rc[3] * 2 - t, r, rc[3], rc[0], t);
}

// 0x439480  round at the bottom right
static void QuarterBottomRight(HDC hdc, LONG* rc)
{
    int r = rc[2], b = rc[3];
    Pie(hdc, rc[0] * 2 - r, rc[1] * 2 - b, r, b, rc[0], b, r, rc[1]);
}
