// infopanel.cpp - the control panel that slides up from the bottom of the battle screen
// (original module 0x412190-0x413cf0).
//
// The pages are drawn into g_pStripView (512x126). Pieces of the panel art come from
// BDbitmap\stuff.bmp (g_pStuff, see s_rcStuff). Page 0 (see) has no drawing of its own here.
//
// QUIRK: PanelBackground and the radar's centre mark address the strip with a fixed row length
// of 0x200 bytes, whatever the surface's pitch.

#include <windows.h>
#include <stdio.h>
#include "infopanel.h"
#include "input.h"
#include "battle.h"
#include "player.h"
#include "entry.h"
#include "store.h"
#include "gamedata.h"
#include "sound.h"
#include "surface.h"
#include "pen.h"
#include "present.h"

int     g_nPanelPage = -1;          // 0x430608
int     g_nPanelTarget = -1;        // 0x43060c

// 0x430610  stat names (page 1)
static const char* s_pszStatName[4] = { "Cannon: ", "Shield: ", "Computer: ", "Coolant: " };

DWORD   g_dwSeeMask = 0xff;         // 0x430648

// 0x430650  four lines about each stat (pages 4-7)
static const char* s_pszStatText[4][4] = {
    { "Your Ferro-Concrete bunker is the final barrier",
      "protecting your delicate skin from the enemies",
      "radioactive attentions.  Pay close attention.",
      "Max Value is 75 centimeters of armor." },
    { "Magnetic Shields Deflect the Majority of",
      "Ionized Particles.   Once the Shields are",
      "Reduced, your Structure Begins to Melt.",
      "Max Value is 150 teslas of field energy." },
    { "Your Computer Allows Accurate Targetting.",
      "If EMP Destroys the Computer, Excess Energy",
      "is Goes to your Structure.  Max Value is",
      "120% accuracy (corrects for wind)" },
    { "Coolant Protects your Computer from Heating",
      "due to EMP.   Once the Coolant Vaporizes",
      "your Computer Performance will Degrade.",
      "Max Value is 80 joules of heat dissipation." },
};
static RECT s_rcStatDigit[3] = {                                // 0x430690
    { 165, 40, 177, 60 }, { 180, 40, 192, 60 }, { 195, 40, 207, 60 },
};
static const char* s_pszStatUnit[4] = { "centimeters", "teslas", "percent", "joules" }; // 0x4306c0
static RECT s_rcStatBar = { 75, 90, 215, 100 };                 // 0x4306d0

// 0x4300e8  pieces of stuff.bmp
static RECT s_rcStuff[36] = {
    { 50, 0, 175, 25 }, { 50, 25, 175, 50 }, { 50, 50, 175, 75 }, { 0, 0, 18, 18 },
    { 25, 0, 43, 18 }, { 0, 25, 18, 43 }, { 25, 25, 43, 43 }, { 0, 50, 18, 68 },
    { 25, 50, 43, 68 }, { 0, 75, 18, 91 }, { 25, 75, 45, 81 }, { 175, 0, 247, 19 },
    { 175, 25, 227, 43 }, { 250, 0, 313, 19 }, { 250, 25, 291, 44 }, { 250, 50, 281, 69 },
    { 175, 50, 242, 70 }, { 175, 75, 233, 93 }, { 175, 100, 248, 112 }, { 175, 125, 268, 141 },
    { 250, 75, 270, 95 }, { 275, 75, 295, 95 }, { 250, 100, 270, 120 }, { 275, 100, 295, 120 },
    { 50, 75, 90, 91 }, { 50, 100, 114, 112 }, { 0, 125, 115, 144 }, { 0, 150, 75, 169 },
    { 0, 175, 125, 198 }, { 0, 200, 96, 219 }, { 150, 150, 232, 169 }, { 200, 200, 231, 219 },
    { 150, 175, 220, 195 }, { 150, 200, 189, 239 }, { 250, 150, 305, 208 }, { 250, 0, 305, 58 },
};

static RECT s_rcWeaponInfo = { 214, 28, 450, 118 };             // 0x430448  page 2: the description

// 0x430588  page 3 digit boxes: bearing (3), elevation (2), power (2)
static RECT s_rcAimDigit[7] = {
    { 111, 5, 125, 25 }, { 129, 5, 143, 25 }, { 147, 5, 161, 25 }, { 307, 5, 321, 25 },
    { 325, 5, 339, 25 }, { 459, 5, 473, 25 }, { 477, 5, 491, 25 },
};

static int s_nRadarCos;             // 0x48866c
static int s_nRadarSin;             // 0x488670
int     g_nPanelSlide;              // 0x488674
int     g_nWeaponScroll;            // 0x48867c
int     g_nWeaponMark;              // 0x488680
int     g_nWeaponScrollMax;         // 0x488684
short   g_nPanelPlayer;             // 0x488688
int     g_bPanelUp;                 // 0x489260

void PanelBackground(void);
void PlayersPage(Pen* pen);
void WeaponsPage(Pen* pen, int full);
void AimPage(Pen* pen, int full);
void RadarDot(Pen* pen, int dx, int dy, int noise);
void StructurePage(Pen* pen, int full);
void ShieldPage(Pen* pen, int full);
void ComputerPage(Pen* pen, int full);
void CoolantPage(Pen* pen, int full);
void StatPage(Pen* pen, int stat);
void BlitStuff(int piece, int x, int y);

static int RandMod(int n)
{
    return (int)((__int64)(bd_rand() & 0xffff) % (__int64)n);
}

// 0x412190  draws the page shown; full 0 redraws only what changes on the aim page.
void DrawInfoPanel(int full)
{
    Pen pen(g_pStripView->Bits(), 0x200, 0x7e);
    pen.color = 0;
    switch (g_nPanelPage) {
    case 1: PlayersPage(&pen); break;
    case 2: WeaponsPage(&pen, full); break;
    case 3: AimPage(&pen, full); break;
    case 4: StructurePage(&pen, full); break;
    case 5: ShieldPage(&pen, full); break;
    case 6: ComputerPage(&pen, full); break;
    case 7: CoolantPage(&pen, full); break;
    }
}

// 0x4122d0  dark panel with a light border; its lower sides slant inwards.
void PanelBackground(void)
{
    BYTE* bits = g_pStripView->Bits();
    memset(bits, 0x02, 0x200 * 0x7e);
    memset(bits, 0xfa, 0x200 * 3);
    BYTE* p = bits + 0x200 * 3;
    for (int r = 0; r < 0x2b; r++, p += 0x200) {
        p[0] = p[1] = p[2] = 0xfa;
        p[0x1fd] = p[0x1fe] = p[0x1ff] = 0xfa;
    }
    for (int r = 0; r < 0x4d; r++, p += 0x200) {
        for (int i = 0; i < 4; i++) {
            p[r + i] = 0xfa;
            p[0x1fc - r + i] = 0xfa;
        }
    }
    memset(p, 0xfa, 0x200 * 3);
}

// 0x4123e0  page 1: a button per player in turn order, and the chosen player's state.
void PlayersPage(Pen* pen)
{
    PanelBackground();
    BlitStuff(0x20, 5, 5);
    BlitStuff(0x21, 0x19, 0x1e);
    pen->font = 1;
    for (short i = 0; i < g_nPlayers; i++) {
        RECT* r = &g_rcPickCtl[i];
        Player* p = &g_Players[g_nTurnOrder[i]];
        pen->FillRect(r->left, r->top, r->right, r->bottom, g_byRampBase[p->color]);
        pen->FrameRect(r->left, r->top, r->right, r->bottom);
        pen->MoveTo(r->left + 5, r->top + 3);
        pen->DrawNumber(i + 1);
        if (p->state != PS_ALIVE) {
            pen->MoveTo(r->left, r->top);
            pen->LineTo2(r->right, r->bottom);
            pen->MoveTo(r->right, r->top);
            pen->LineTo2(r->left, r->bottom);
        }
    }
    pen->color = 7;
    RECT* r = &g_rcPickCtl[g_nPanelPlayer];
    pen->FrameRect(r->left - 1, r->top - 1, r->right + 1, r->bottom + 1);
    pen->font = 0;
    pen->bShadow = 1;

    Player* p = &g_Players[g_nTurnOrder[g_nPanelPlayer]];
    pen->MoveTo(g_rcPickCtl[g_nPlayers - 1].right + 5, 10);
    pen->DrawString(p->name);
    if (p->state == PS_DEAD) {
        // QUIRK: returns with the pen's shadow still on (the pen is the caller's, and dropped).
        pen->DrawString("  DEAD");
        return;
    }
    pen->MoveTo(0x168, 10);
    pen->DrawString("Score: ");
    pen->DrawNumber(p->unknown92);

    pen->MoveTo(0x46, 0x1e);
    pen->DrawString("Primary Gear:");
    for (short y = 0x2d, s = 0; y < 0x69; y += 0xf, s++) {
        pen->MoveTo(0x46, y);
        pen->color = 7;
        pen->DrawString(s_pszStatName[s]);
        int w = (p->stat[s] * 0x50) / g_nTankStat[s];
        BYTE color;
        if (w >= 0x35)
            color = 10;
        else if (w >= 0x1b)
            color = g_clrYellow3;
        else
            color = g_clrRed3;
        RECT rc;
        SetRect(&rc, 0x91, y + 4, 0xe1, y + 0xc);
        rc.right = rc.left + w;
        pen->FillRect(rc.left, rc.top, rc.right, rc.bottom, color);
        pen->color = 0;
        pen->FrameRect(rc.left, rc.top, rc.right, rc.bottom);
        SetRect(&rc, 0x91, y + 4, 0xe1, y + 0xc);
        pen->FrameRect(rc.left, rc.top, rc.right, rc.bottom);
    }

    pen->MoveTo(0xe6, 0x1e);
    pen->color = 7;
    pen->DrawString("Extra Gear:");
    if (p->upgrades == 0) {
        pen->MoveTo(0xe6, 0x2d);
        pen->DrawString("None");
    } else {
        short y = 0x1e;
        for (BYTE u = 0; u < 6; u++) {
            if (p->upgrades & (1 << u)) {
                y += 0xd;
                pen->MoveTo(0xe6, y);
                pen->DrawString(g_Upgrades[u].name);
            }
        }
    }

    pen->MoveTo(0x168, 0x1e);
    pen->DrawString("Supplies:");
    pen->MoveTo(0x168, 0x2d);
    pen->DrawString("Weapon: $");
    pen->DrawNumber(p->ammoCost);
    pen->MoveTo(0x168, 0x3c);
    pen->DrawString("Supply: $");
    pen->DrawNumber(p->itemCost);
    pen->MoveTo(0x168, 0x4b);
    pen->DrawString("Extras: $");
    pen->DrawNumber(p->upgradeCost);
    pen->bShadow = 0;
}

// 0x412920  page 2: the weapon list (six rows, scrolled) and the marked weapon's details.
void WeaponsPage(Pen* pen, int full)
{
    if (!full)
        return;
    PanelBackground();
    pen->font = 0;
    pen->bShadow = 1;
    BlitStuff(0x10, 5, 5);
    BlitStuff(0x11, g_rcWeaponCtl[0].left, g_rcWeaponCtl[0].top);
    RECT* list = &g_rcWeaponCtl[5];
    pen->FillRect(list->left, list->top, list->right, list->bottom, 10);
    pen->FrameRect(list->left, list->top - 1, list->right, list->bottom + 1);
    Player* me = &g_Players[g_nProfile];
    short armed = (short)me->weapon;
    BlitStuff(0x12, list->left, 5);
    pen->color = 7;
    pen->MoveTo(list->left, 0x11);
    pen->DrawChar('(');
    pen->DrawString(g_Weapons[armed].name);
    pen->DrawChar(')');
    BlitStuff(0x13, s_rcWeaponInfo.left, 10);
    BlitStuff(0x14, g_rcWeaponCtl[1].left, g_rcWeaponCtl[1].top);
    BlitStuff(0x15, g_rcWeaponCtl[2].left, g_rcWeaponCtl[2].top);
    BlitStuff(0x17, g_rcWeaponCtl[3].left, g_rcWeaponCtl[3].top);
    BlitStuff(0x16, g_rcWeaponCtl[4].left, g_rcWeaponCtl[4].top);

    int x = s_rcWeaponInfo.left;
    int y = s_rcWeaponInfo.top;
    Weapon* w = &g_Weapons[g_nWeaponMark];
    pen->MoveTo(x, 0x58);
    pen->DrawString("Cost: $");
    pen->DrawNumber(w->cost);
    pen->MoveTo(x + 0x78, 0x58);
    pen->DrawString("Area: ");
    pen->DrawNumber(w->radius / 10);
    pen->DrawChar('.');
    pen->DrawNumber(w->radius % 10);
    pen->DrawString(" km");
    pen->MoveTo(x, 0x67);
    pen->DrawString("Power: ");
    pen->DrawNumber(w->blast);
    pen->DrawString(" mj");
    pen->MoveTo(x + 0x78, 0x67);
    pen->DrawString("EMP: ");
    pen->DrawNumber(w->burn);
    pen->DrawString(" mo");
    pen->font = 1;
    for (int i = 0; i < 4; i++) {
        pen->MoveTo(x, y);
        pen->DrawString(g_pszWeaponText[g_nWeaponMark][i]);
        y += 0xf;
    }

    pen->color = 0;
    pen->bShadow = 0;
    int markTop = list->top;
    int markLeft = list->left;
    int markRight = list->right;
    short tx = (short)list->left + 2;
    short ty = (short)list->top + 2;
    int row = -1 - g_nWeaponScroll;
    short shown = 0;
    for (short i = 0; i < NUM_AMMO; i++) {
        unsigned short n = me->ammo[i];
        if (n == 0)
            continue;
        row++;
        shown++;
        short r = (short)row;
        if (r < 0 || r >= 6)
            continue;
        pen->MoveTo(tx, ty + r * 0xf);
        if (i == armed)
            pen->DrawChar('=');
        if (n == 0xff)
            pen->DrawChar('*');
        else
            pen->DrawNumber((short)n);
        pen->DrawChar('-');
        pen->DrawString(g_Weapons[i].name);
        if (i == g_nWeaponMark) {
            markTop += r * 0xf;
            markLeft++;
            markRight--;
            pen->InvertMono(markLeft, markTop, markRight, markTop + 0xf);
        }
    }
    if ((short)(shown - 6) < 0)
        g_nWeaponScrollMax = 0;
    else
        g_nWeaponScrollMax = (short)(shown - 6);
}

// 0x412d90  page 3: radar with the bearing, then (full redraw only) elevation and power.
void AimPage(Pen* pen, int full)
{
    if (full) {
        PanelBackground();
        BlitStuff(0, 5, 5);
        BlitStuff(3, g_rcAimCtl[0].left, g_rcAimCtl[0].top);
        BlitStuff(4, g_rcAimCtl[1].left, g_rcAimCtl[1].top);
        pen->FillEllipse(g_rcAimCtl[2].left, g_rcAimCtl[2].top, g_rcAimCtl[2].right,
                         g_rcAimCtl[2].bottom, 7);
    }
    pen->FillEllipse(g_rcAimCtl[2].left + 2, g_rcAimCtl[2].top + 2, g_rcAimCtl[2].right - 2,
                     g_rcAimCtl[2].bottom - 2, 2);

    Player* me = &g_Players[g_nProfile];
    s_nRadarSin = g_nSin1024[g_nViewAngle];
    s_nRadarCos = g_nCos1024[g_nViewAngle];
    pen->color = 7;
    for (int i = 0; i < 8; i++) {
        Player* p = &g_Players[i];
        if (i == g_nProfile || p->state != PS_ALIVE)
            continue;
        int dx = me->x - p->x;
        int dy = me->y - p->y;
        int ax = dx < 0 ? -dx : dx;
        int ay = dy < 0 ? -dy : dy;
        int dist = ay < ax ? ay + ax * 2 : ax + ay * 2;
        // Radar (upgrade 0) shows a tank fuzzed by its shield if it has upgrade 2; upgrade 1
        // shows it fuzzed by its distance if it has upgrade 3. Without either, nothing.
        int noise = 30;
        if (me->upgrades & 1) {
            int n = (p->upgrades & 4) ? p->stat[STAT_SHIELD] / 5 : 0;
            if (n < 30)
                noise = n;
        }
        if (me->upgrades & 2) {
            int n = (p->upgrades & 8) ? dist / 8 : 0;
            if (n < noise)
                noise = n;
        }
        RadarDot(pen, dx, dy, noise);
    }

    BYTE* m = g_pStripView->Bits() + 0x4b * 0x200 + 0x70;     // own tank in the middle
    m[1] = m[2] = m[3] = 7;
    m[0x200] = m[0x201] = m[0x202] = m[0x203] = m[0x204] = 7;
    m[0x400] = m[0x401] = m[0x403] = m[0x404] = 7;
    m[0x600] = m[0x601] = m[0x602] = m[0x603] = m[0x604] = 7;
    m[0x801] = m[0x802] = m[0x803] = 7;

    int bearing = (me->bearing + g_nViewAngle) % 360;
    int dx = (g_nSin1024[bearing] * 0x3e) >> 10;
    int dy = (g_nCos1024[bearing] * -0x2a) >> 10;
    pen->MoveTo(0x72, 0x4d);
    pen->LineRel3(dx, dy);
    pen->MoveTo(0x72, 0x4d);
    pen->LineRel(-dx, -dy);
    RECT* d = s_rcAimDigit;
    pen->FillRect(d[0].left, d[0].top, d[0].right, d[0].bottom, 2);
    pen->DrawDigit(d[0].left, d[0].top, d[0].right, d[0].bottom, bearing / 100);
    pen->FillRect(d[1].left, d[1].top, d[1].right, d[1].bottom, 2);
    pen->DrawDigit(d[1].left, d[1].top, d[1].right, d[1].bottom, (bearing / 10) % 10);
    pen->FillRect(d[2].left, d[2].top, d[2].right, d[2].bottom, 2);
    pen->DrawDigit(d[2].left, d[2].top, d[2].right, d[2].bottom, bearing % 10);

    // QUIRK: elevation and power are redrawn only on a full redraw.
    if (!full)
        return;
    BlitStuff(1, 0xb6, 5);
    BlitStuff(5, g_rcAimCtl[3].left, g_rcAimCtl[3].top);
    BlitStuff(6, g_rcAimCtl[4].left, g_rcAimCtl[4].top);
    RECT* q = &g_rcAimCtl[5];
    pen->QuarterDown(q->left, q->top, q->right, q->bottom, 7);
    pen->QuarterDown(q->left, q->top + 2, q->right - 2, q->bottom, 2);
    pen->MoveTo(q->left, q->top + 2);
    pen->LineTo2(q->left, q->bottom);
    pen->LineTo2(q->right - 2, q->bottom);
    int elev = me->elevation;
    pen->MoveTo(q->left + 2, q->bottom - 2);
    pen->LineRel3((g_nCos1024[elev] * 0x4e) >> 10, (g_nSin1024[elev] * -0x4e) >> 10);
    RECT* b = &g_rcAimCtl[6];
    pen->FrameRect(b->left, b->top, b->right, b->bottom);
    int top = b->bottom - me->elevation;
    pen->FillRect(b->left, top, b->right, b->bottom, g_clrBlue3);
    pen->color = 0;
    pen->FrameRect(b->left, top, b->right, b->bottom);
    pen->color = 7;
    pen->DrawDigit(d[3].left, d[3].top, d[3].right, d[3].bottom, elev / 10);
    pen->DrawDigit(d[4].left, d[4].top, d[4].right, d[4].bottom, elev % 10);

    BlitStuff(2, 0x166, 5);
    BlitStuff(3, g_rcAimCtl[8].left, g_rcAimCtl[8].top);
    BlitStuff(4, g_rcAimCtl[9].left, g_rcAimCtl[9].top);
    BlitStuff(0x18, 0x166, 0x35);
    BlitStuff(3, g_rcAimCtl[10].left, g_rcAimCtl[10].top);
    BlitStuff(4, g_rcAimCtl[11].left, g_rcAimCtl[11].top);
    BlitStuff(0x19, 0x166, 0x6a);
    b = &g_rcAimCtl[7];
    pen->FrameRect(b->left, b->top, b->right, b->bottom);
    top = b->bottom - me->power;
    pen->FillRect(b->left, top, b->right, b->bottom, g_clrRed3);
    pen->color = 0;
    pen->FrameRect(b->left, top, b->right, b->bottom);
    pen->color = 7;
    int tens = me->power / 10;
    pen->DrawDigit(d[5].left, d[5].top, d[5].right, d[5].bottom, tens);
    for (int i = 0; i < tens; i++)
        BlitStuff(9, (i & 3) * 0x12 + 0x192, (i / 4) * 0x10 + 0x21);
    int ones = me->power % 10;
    pen->DrawDigit(d[6].left, d[6].top, d[6].right, d[6].bottom, ones);
    for (int i = 0; i < ones; i++)
        BlitStuff(10, (i / 5) * 0x14 + 0x18e, (i % 5) * -6 + 0x62);
}

// 0x413640  a tank on the radar: a cross, thin if fuzzed by noise, moved at random by up to
// noise in each direction. noise 30 or more: not shown.
void RadarDot(Pen* pen, int dx, int dy, int noise)
{
    if (noise >= 30)
        return;
    if (noise > 0) {
        int n = RandMod(noise + 1);
        dx += n * ((bd_rand() & 1) ? -1 : 1);
        n = RandMod(noise + 1);
        dy += n * ((bd_rand() & 1) ? -1 : 1);
    }
    int ax = dx < 0 ? -dx : dx;
    int ay = dy < 0 ? -dy : dy;
    int dist = ay < ax ? ay / 2 + ax : ax / 2 + ay;
    if (dist >= 0x80)
        return;
    int x = -((((dy * s_nRadarCos - dx * s_nRadarSin) >> 10) * 0x3c) / 128);
    int y = -((((dy * s_nRadarSin + dx * s_nRadarCos) >> 10) * 0x28) / 128);
    if (noise != 0) {
        pen->MoveTo(x + 0x70, y + 0x4d);
        pen->LineRel(5, 0);
        pen->MoveTo(x + 0x72, y + 0x4b);
        pen->LineRel(0, 5);
        return;
    }
    pen->MoveTo(x + 0x70, y + 0x4d);
    pen->LineRel2(5, 0);
    pen->MoveTo(x + 0x72, y + 0x4b);
    pen->LineRel2(0, 5);
}

// Pages 4-7, drawn only on a full redraw.
// 0x4137b0
void StructurePage(Pen* pen, int full) { if (full) StatPage(pen, STAT_STRUCTURE); }
// 0x4137d0
void ShieldPage(Pen* pen, int full)    { if (full) StatPage(pen, STAT_SHIELD); }
// 0x4137f0
void ComputerPage(Pen* pen, int full)  { if (full) StatPage(pen, STAT_COMPUTER); }
// 0x413810
void CoolantPage(Pen* pen, int full)   { if (full) StatPage(pen, STAT_COOLANT); }

// 0x413830  an item page: what the stat does, its value and bar, and the three items for it.
void StatPage(Pen* pen, int stat)
{
    BYTE colors[4];
    colors[0] = g_clrRed3;
    colors[1] = g_clrOrange3;
    colors[2] = g_clrYellow3;
    colors[3] = 10;
    PanelBackground();
    Player* me = &g_Players[g_nProfile];
    BlitStuff(0x23, 0x16, 5);
    BlitStuff(stat + 0x1a, 0x55, 10);
    pen->font = 1;
    pen->color = 7;
    pen->bShadow = 1;
    int x = g_rcItemCtl[0].left;
    const char* const* line = s_pszStatText[stat];
    for (int y = 5; y < 0x41; y += 0xf) {
        pen->MoveTo(x, y);
        pen->DrawString(*line++);
    }
    BlitStuff(0x1e, 0x55, 0x28);
    int v = me->stat[stat];
    if (v / 100 != 0)
        pen->DrawDigit(s_rcStatDigit[0].left, s_rcStatDigit[0].top, s_rcStatDigit[0].right,
                       s_rcStatDigit[0].bottom, v / 100);
    pen->DrawDigit(s_rcStatDigit[1].left, s_rcStatDigit[1].top, s_rcStatDigit[1].right,
                   s_rcStatDigit[1].bottom, (v / 10) % 10);
    pen->DrawDigit(s_rcStatDigit[2].left, s_rcStatDigit[2].top, s_rcStatDigit[2].right,
                   s_rcStatDigit[2].bottom, v % 10);
    pen->font = 0;
    short w = pen->StringWidth(s_pszStatUnit[stat]);
    pen->MoveTo(0xcd - w, 0x41);
    pen->DrawString(s_pszStatUnit[stat]);

    RECT* b = &s_rcStatBar;
    pen->FrameRect(b->left, b->top, b->right, b->bottom);
    int right = ((b->right - b->left) * v) / g_nTankStat[stat] + b->left;
    if (b->left < right) {
        pen->FillRect(b->left, b->top, right, b->bottom, colors[(v * 4) / (g_nTankStat[stat] + 1)]);
        pen->color = 0;
        pen->FrameRect(b->left, b->top, right, b->bottom);
    }
    pen->color = 7;
    pen->MoveTo(b->left, b->bottom + 3);
    pen->DrawString("Damage Levels: ");
    pen->DrawNumber(100 - (v * 100) / g_nTankStat[stat]);
    pen->DrawChar('%');
    pen->bShadow = 0;
    pen->color = 0;

    BYTE* count = &me->items[stat * 3];
    Item* it = &g_Items[stat * 3];
    for (RECT* r = g_rcItemCtl; r < g_rcItemCtl + 3; r++, it++, count++) {
        pen->FillRect(r->left, r->top, r->right, r->bottom, 10);
        pen->FrameRect(r->left, r->top, r->right, r->bottom);
        int ty = r->top + 1;
        pen->MoveTo(r->left + 2, ty);
        pen->DrawNumber(*count);
        pen->DrawChar('-');
        pen->DrawString(it->name);
        char buf[80];
        sprintf(buf, "+%d(%%%d)", (short)it->value,
                (short)((it->value * 100) / g_nTankStat[stat]));
        short sw = pen->StringWidth(buf);
        pen->MoveTo(r->right - sw - 4, ty);
        pen->DrawString(buf);
    }
}

// 0x413c70
void HidePanel(void)
{
    PlaySfx(&g_sndUI[9]);
    g_nPanelTarget = -1;
    g_bPanelUp = 0;
}

// 0x413ca0  slides the panel to a page (-1 down); the sound plays only when it starts moving.
void ShowPanelPage(int page)
{
    if (g_nPanelTarget == page)
        return;
    if (page == -1) {
        HidePanel();
        return;
    }
    if (g_nPanelPage == -1 || g_nPanelSlide == 0x7e)
        PlaySfx(&g_sndUI[9]);
    g_nPanelTarget = page;
}

// 0x413cf0  copies a piece of stuff.bmp into the strip at (x, y)
void BlitStuff(int piece, int x, int y)
{
    RECT* r = &s_rcStuff[piece];
    BYTE* dst = g_pStripView->Bits() + g_pStripView->Pitch() * y + x;
    BYTE* src = g_pStuff->Bits() + g_pStuff->Pitch() * r->top + r->left;
    int w = r->right - r->left;
    for (int h = r->bottom - r->top; h > 0; h--) {
        memcpy(dst, src, w);
        dst += g_pStripView->Pitch();
        src += g_pStuff->Pitch();
    }
}
