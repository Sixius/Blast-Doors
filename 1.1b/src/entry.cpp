// entry.cpp - the entry screen (original 0x4174d0-0x418cea).
//
// The screen is a set of panels cut from "entry1" (main menu) and "entry2" (new game).
// g_dwEntryPanels says which are shown. A button flips a group of bits (SwitchPanels), and
// over 10 frames each disappearing panel is squashed while the panel replacing it grows in
// its place. The new-game panels hold the settings, chosen by clicking (or dragging over)
// hotspots: number of opponents, money, terrain edge, rounds, AI brains and teamwork, and
// the player's name, typed in.
//
// Begin calls LeaveEntryScreen, which frees the screen and starts the game (0x419940).

#include "surface.h"
#include "sound.h"
#include "pen.h"
#include "pixbutton.h"
#include "entry.h"
#include "battle.h"
#include "options.h"
#include "panel.h"
#include "store.h"

int        g_nRoundsChoice;             // 0x4886f0
int        g_nPanelAnim[15];            // 0x4886f8
int        g_nEntryDrag;                // 0x488734
int        g_nBrains;                   // 0x488738
int        g_nTerrainEdge;              // 0x48873c
int        g_nPlayers;                  // 0x488740
int        g_nRound;                  // 0x488744
int        g_nOpponents;                // 0x488748
PixButton* g_apEntryButtons[14];        // 0x488750
int        g_nHumans;                   // 0x488788
int        g_nTeamwork;                 // 0x488790
HFONT      g_hfontArial;                // 0x488798
int        g_nProfile;                  // 0x48879c
View*      g_pEntry1;                   // 0x4887a0
View*      g_pEntry2;                   // 0x4887a4
View*      g_pEntryButtonSheet;         // 0x4887a8
int        g_nEntryAnim;                // 0x4887ac
int        g_bCursorBlink;              // 0x4887b0
int        g_nStartMoney;               // 0x488a5c

char  g_szPlayerName[32] = "The Human"; // 0x431500
DWORD g_dwEntryPanels = 0x7f;           // 0x431520

// Click areas. Each is live while its panel (s_dwHotspotPanel, a bit number in the data,
// made a mask on the first visit) is shown.
static RECT s_rcHotspot[37] = {                                         // 0x431528
    { 473,  33, 607,  93 }, { 473, 100, 607, 160 }, { 473, 167, 607, 227 },
    { 473, 253, 607, 313 }, { 473, 320, 607, 380 }, { 473, 387, 607, 447 },
    { 326, 419, 436, 449 }, { 478, 172, 604, 226 }, { 460, 240, 620, 620 },
    { 473, 100, 607, 160 }, { 473, 167, 607, 227 },
    {  66,  45, 255,  90 },                                             // 11 opponents
    {  23, 110, 293, 155 },                                             // 12 money
    {  31, 199,  98, 254 }, {  98, 199, 163, 254 }, { 163, 199, 227, 254 },
    { 227, 199, 290, 254 }, { 159, 175, 290, 197 },                     // 13-17 terrain edge
    { 172, 287, 198, 313 }, { 202, 287, 228, 313 }, { 232, 287, 258, 313 },
    { 262, 287, 288, 313 }, { 172, 315, 198, 341 }, { 202, 315, 228, 341 },
    { 232, 315, 258, 341 }, { 262, 315, 288, 341 },                     // 18-25 rounds
    {  40, 317, 167, 331 },                                             // 26 name
    { 133, 376, 159, 402 }, { 163, 376, 189, 402 }, { 193, 376, 219, 402 },
    { 223, 376, 249, 402 }, { 253, 376, 279, 402 },                     // 27-31 brains
    { 133, 424, 159, 450 }, { 163, 424, 189, 450 }, { 193, 424, 219, 450 },
    { 224, 423, 249, 450 }, { 253, 424, 279, 450 }                      // 32-36 teamwork
};
static DWORD s_dwHotspotPanel[37] = {                                   // 0x431778
    0, 0, 0, 1, 1, 1, 2, 8, 9, 10, 10, 11, 11, 12, 12, 12, 12, 12,
    13, 13, 13, 13, 13, 13, 13, 13, 13, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14
};
static RECT s_rcPanelDst[15] = {                                        // 0x431810
    { 460,  20, 620, 240 }, { 460, 240, 620, 460 }, { 300,  20, 460, 460 },
    {  20,  20, 300, 165 }, {  20, 165, 300, 265 }, {  20, 265, 300, 350 },
    {  20, 350, 300, 460 }, { 300,  20, 460, 240 }, { 460,  20, 620, 240 },
    { 460, 240, 620, 460 }, { 460,  20, 620, 240 }, {  20,  20, 300, 165 },
    {  20, 165, 300, 265 }, {  20, 265, 300, 350 }, {  20, 350, 300, 460 }
};
static RECT s_rcPanelSrc[15] = {                                        // 0x431900
    { 460,  20, 620, 240 }, { 460, 240, 620, 460 }, { 300,  20, 460, 460 },
    {  20,  20, 300, 165 }, {  20, 165, 300, 265 }, {  20, 265, 300, 350 },
    {  20, 350, 300, 460 }, { 300,  20, 460, 240 }, { 460,  20, 620, 240 },
    { 300, 240, 460, 460 }, { 460, 240, 620, 460 }, {  20,  20, 300, 165 },
    {  20, 165, 300, 265 }, {  20, 265, 300, 350 }, {  20, 350, 300, 460 }
};
static int   s_bEntryFirstTime = 1;                                     // 0x4319f0
static POINT s_ptButton[12] = {                                         // 0x4319f8
    { 478,  38 }, { 478, 103 }, { 478, 168 }, { 478, 258 }, { 478, 323 }, { 478, 388 },
    { 478, 172 }, { 478, 115 }, { 478, 174 }, {   0,   0 }, {   0,   0 }, {   0,   0 }
};
// Per panel: the panels that can take its place in a transition.
static DWORD s_dwPanelReplacedBy[15] = {                                // 0x431a68
    0x500, 0x200, 0, 0x800, 0x1000, 0x2000, 0x4000, 0, 1, 2, 1, 8, 0x10, 0x20, 0x40
};
static RECT s_rcMarker = { 260, 80, 285, 105 };                         // 0x431aa8  in "sprites"
static RECT s_rcOpponents = { 66, 45, 255, 90 };                        // 0x4315d8
static RECT s_rcMoney = { 23, 110, 293, 155 };                          // 0x4315e8
static RECT s_rcTerrain[5] = {                                          // 0x4315f8
    { 31, 199, 98, 254 }, { 98, 199, 163, 254 }, { 163, 199, 227, 254 },
    { 227, 199, 290, 254 }, { 159, 175, 290, 197 }
};
static RECT s_rcRounds[8] = {                                           // 0x431648
    { 172, 287, 198, 313 }, { 202, 287, 228, 313 }, { 232, 287, 258, 313 },
    { 262, 287, 288, 313 }, { 172, 315, 198, 341 }, { 202, 315, 228, 341 },
    { 232, 315, 258, 341 }, { 262, 315, 288, 341 }
};
static RECT s_rcName = { 40, 317, 167, 331 };                           // 0x4316c8

#define ENTRY_ANIM_TIMER   1
#define ENTRY_BLINK_TIMER  2
#define ENTRY_SOUND_TIMER  3

// 0x4174d0
int EnterEntryScreen(void)
{
    g_nScreenMode = 1;
    g_dwEntryPanels = 0x7f;
    g_nEntryAnim = 0;
    g_nEntryDrag = 0;
    g_pPalette->LoadView(&g_pEntryButtonSheet, "Entrybut", NULL);
    g_pPalette->LoadView(&g_pEntry2, "entry2", NULL);
    g_pPalette->LoadView(&g_pEntry1, "entry1", NULL);
    DrawVersion();
    CreateEntryButtons();
    EnableEntryButtons();
    g_pEntry1->DrawTo(g_pScreen, 0, 0);
    if (s_bEntryFirstTime) {
        s_bEntryFirstTime = 0;
        for (int i = 0; i < 37; i++)
            s_dwHotspotPanel[i] = 1 << s_dwHotspotPanel[i];
        g_nProfile = 0;
        g_nOpponents = 1;
        g_nHumans = 1;
        g_nPlayers = 2;
        g_nStartMoney = 3000;
        g_nTerrainEdge = 4;
        g_nRoundsChoice = 0;
        g_nBrains = 2;
        g_nTeamwork = 2;
        g_hfontArial = CreateFontA(15, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, "Arial");
    }
    SetTimer(g_hWnd, ENTRY_BLINK_TIMER, 250, NULL);
    SetTimer(g_hWnd, ENTRY_SOUND_TIMER, 1000, NULL);
    InvalidateRect(g_hWnd, NULL, FALSE);
    return 1;
}

// 0x417630
void LeaveEntryScreen(void)
{
    DestroyEntryButtons();
    if (g_pEntryButtonSheet != NULL)
        delete g_pEntryButtonSheet;
    g_pEntryButtonSheet = NULL;
    if (g_pEntry1 != NULL)
        delete g_pEntry1;
    g_pEntry1 = NULL;
    if (g_pEntry2 != NULL)
        delete g_pEntry2;
    g_pEntry2 = NULL;
    KillTimer(g_hWnd, ENTRY_ANIM_TIMER);
    KillTimer(g_hWnd, ENTRY_BLINK_TIMER);
    KillTimer(g_hWnd, ENTRY_SOUND_TIMER);
    StartGame();
}

// 0x4176d0
// Writes the version into the "entry1" picture itself, under the Blast Doors column.
void DrawVersion(void)
{
    View* v = g_pEntry1;
    if (!v->surface->locked) {
        v->surface->Lock();
        v = g_pEntry1;
    }
    Surface* s = v->surface;
    if (!s->locked)
        s->Lock();
    Pen pen((BYTE*)s->lockDesc.lpSurface + s->lockDesc.lPitch * v->rc.top + v->rc.left,
            SCREEN_WIDTH, SCREEN_HEIGHT);
    short w = pen.StringWidth("Release v1.1b");
    pen.MoveTo(0x112 - w, 0x1b4);
    pen.font = 0;
    pen.color = 0xff;
    pen.shadow = 0;
    pen.bShadow = 1;
    pen.DrawString("Release v1.1b");
    if (g_pEntry1->surface->locked)
        g_pEntry1->surface->Unlock();
}

// 0x4177e0
void CreateEntryButtons(void)
{
    int id = 0;
    int sy = 0;
    for (int i = 0; i < 12; i++) {
        g_apEntryButtons[i] = new PixButton(g_hWnd, g_hInstance, s_ptButton[i].x, s_ptButton[i].y,
                                            126, 55, g_pEntryButtonSheet, 0, sy, id, PixButton::DOWN_NONE);
        id++;
        sy += 55;
    }
    g_apEntryButtons[12] = new PixButton(g_hWnd, g_hInstance, 326, 419, 110, 30,
                                         g_pEntryButtonSheet, 0, 660, IDB_FEEDME, PixButton::DOWN_BELOW);
    // No picture: the whole shareware panel is a button.
    g_apEntryButtons[13] = new PixButton(g_hWnd, g_hInstance, 460, 240, 160, 220,
                                         NULL, 0, 0, IDB_FEEDMEPANEL, PixButton::DOWN_NONE);
}

// 0x417940
void DestroyEntryButtons(void)
{
    for (int i = 0; i < 14; i++)
        if (g_apEntryButtons[i] != NULL)
            delete g_apEntryButtons[i];
}

// 0x417970
LRESULT EntryWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    int drag;
    switch (msg) {
    case WM_SETCURSOR:
        SetCursor(g_hCurArrow);
        return 0;

    case WM_PAINT:
        DrawEntryScreen();
        ValidateRect(hWnd, NULL);
        PresentScreen();
        return 0;

    case WM_CHAR:
        TypeNameChar((char)wParam);
        return 0;

    case WM_COMMAND:
        switch (wParam) {
        case IDB_NEW:
        case IDB_BEGINCANCEL:
            SwitchPanels(g_dwEntryPanels ^ 0x7c79);
            return 0;
        case IDB_LOAD:
            if (LoadGameDialog()) {
                LeaveEntryScreen();
                return 0;
            }
            break;
        case IDB_NETPLAY:
        case IDB_NETCANCEL:
            SwitchPanels(g_dwEntryPanels ^ 0x101);
            return 0;
        case IDB_OPTIONS:
            ShowOptions(1);
            return 0;
        case IDB_HELP:
            ShowHelpDialog(hWnd);
            return 0;
        case IDB_QUIT:
            if (MessageBoxA(hWnd, "Really Quit?", "Blast Doors - Exit", MB_YESNO | MB_ICONQUESTION) == IDYES) {
                PostQuitMessage(0);
                return 0;
            }
            break;
        case IDB_BEGIN:
            g_nRound = 1;
            LeaveEntryScreen();
            return 0;
        case IDB_FEEDME:
        case IDB_FEEDMEPANEL:
            SwitchPanels(g_dwEntryPanels ^ 0x202);
            return 0;
        }
        return 0;

    case WM_TIMER:
        if (wParam == ENTRY_ANIM_TIMER) {
            if (g_nEntryAnim == 0) {
                KillTimer(hWnd, ENTRY_ANIM_TIMER);
                return 0;
            }
            g_nEntryAnim--;
            if (g_nEntryAnim == 0)
                EnableEntryButtons();
            SetTimer(g_hWnd, ENTRY_ANIM_TIMER, 30, NULL);
            InvalidateRect(hWnd, NULL, FALSE);
            if (g_nEntryAnim == 0) {
                PlaySfx(&g_sndUI[0]);
                return 0;
            }
            return 0;
        }
        if (wParam == ENTRY_BLINK_TIMER) {
            DrawPlayerName(1);
            SetTimer(g_hWnd, ENTRY_BLINK_TIMER, 250, NULL);
            return 0;
        }
        if (wParam != ENTRY_SOUND_TIMER)
            return 0;
        {
            // Distant battle: a random strike or shot every 2 to 10 seconds.
            Sound* s;
            if ((bd_rand() & 1) == 0)
                s = &g_sndStrike[(bd_rand() & 0xffff) % 20];
            else
                s = &g_sndFire[(bd_rand() & 0xffff) % 20];
            PlaySfx(s);
            SetTimer(g_hWnd, ENTRY_SOUND_TIMER, (bd_rand() & 0xffff) % 8000 + 2000, NULL);
        }
        return 0;

    case WM_MOUSEMOVE:
        if ((wParam & MK_LBUTTON) == 0)
            return 0;
        drag = 1;
        break;

    case WM_LBUTTONDOWN:
        drag = 0;
        break;

    case WM_LBUTTONUP:
        g_nEntryDrag = 0;
        return 0;

    default:
        return DefWindowProcA(hWnd, msg, wParam, lParam);
    }
    EntryClick(lParam & 0xffff, (DWORD)lParam >> 16, msg == WM_LBUTTONDOWN, hWnd, drag);
    return 0;
}

// 0x417dd0
// Backspace deletes, Enter clears a non-empty name, and ' '..'z' are added while the name
// stays under 32 characters and 128 pixels.
void TypeNameChar(char c)
{
    Pen pen;
    if (g_dwEntryPanels & (1 << PANEL_CAMPAIGN)) {
        short len = 0;
        while (g_szPlayerName[len] != '\0')
            len++;
        if (c == '\b') {
            if (len != 0)
                g_szPlayerName[len - 1] = '\0';
        } else if (c == '\r') {
            if (len == 0)
                return;
            g_szPlayerName[0] = '\0';
        } else if (c >= ' ' && c <= 'z') {
            if (len == 31)
                return;
            pen.font = 0;
            g_szPlayerName[len] = c;
            g_szPlayerName[len + 1] = '\0';
            if (pen.StringWidth(g_szPlayerName) > 127)
                g_szPlayerName[len] = '\0';
        }
        DrawPlayerName(1);
    }
}

// 0x417ec0
void DrawEntryScreen(void)
{
    if (g_nEntryAnim == 0) {
        for (int i = 0; i < 15; i++)
            if (g_dwEntryPanels & (1 << i))
                g_pScreen->BltFrom(&s_rcPanelDst[i], i >= 7 ? g_pEntry2 : g_pEntry1,
                                   &s_rcPanelSrc[i], DDBLT_WAIT, NULL);
        for (int i = 0; i < 15; i++) {
            if (g_dwEntryPanels & (1 << i)) {
                switch (i) {
                case PANEL_PLAYERS:
                    DrawOpponents(0);
                    DrawMoney(0);
                    break;
                case PANEL_TERRAIN:
                    DrawTerrainEdge(0);
                    break;
                case PANEL_CAMPAIGN:
                    DrawPlayerName(0);
                    DrawRounds(0);
                    break;
                case PANEL_AI:
                    DrawBrains(0);
                    DrawTeamwork(0);
                    break;
                }
            }
        }
        for (int i = 0; i < 12; i++)
            g_apEntryButtons[i]->Draw(0);
        return;
    }

    // Transition: the old panel squeezed into the first frame/10 of its place (across if it
    // is taller than wide, else down), the new one stretched into the rest.
    int frame = g_nEntryAnim;
    for (int i = 0; i < 15; i++) {
        int next = g_nPanelAnim[i];
        if (next != -1 && frame >= 0 && frame < 11) {
            RECT dst = s_rcPanelDst[i];
            int w = dst.right - dst.left;
            int h = dst.bottom - dst.top;
            int across = (w <= h);
            if (across) {
                w = w * frame / 10;
                dst.right = dst.left + w;
            } else {
                h = h * frame / 10;
                dst.bottom = dst.top + h;
            }
            RECT src = s_rcPanelSrc[i];
            g_pScreen->BltFrom(&dst, i >= 7 ? g_pEntry2 : g_pEntry1, &src, DDBLT_WAIT, NULL);

            dst = s_rcPanelDst[i];
            if (across)
                dst.left += w;
            else
                dst.top += h;
            src = s_rcPanelSrc[next];
            g_pScreen->BltFrom(&dst, next > 6 ? g_pEntry2 : g_pEntry1, &src, DDBLT_WAIT, NULL);
            frame = g_nEntryAnim;
        }
    }
    for (int i = 0; i < 12; i++)
        g_apEntryButtons[i]->Draw(0);
}

// 0x4181a0
void SwitchPanels(DWORD panels)
{
    for (int i = 0; i < 14; i++)
        g_apEntryButtons[i]->Enable(FALSE);
    for (unsigned i = 0; i < 15; i++) {
        DWORD bit = 1 << i;
        if ((g_dwEntryPanels & bit) == 0 || (panels & bit) != 0)
            g_nPanelAnim[i] = -1;
        else {
            int n = 0;
            for (DWORD m = s_dwPanelReplacedBy[i] & panels; m != 0; m >>= 1)
                n++;
            g_nPanelAnim[i] = n - 1;        // the highest of the panels that can replace it
        }
    }
    g_dwEntryPanels = panels;
    g_nEntryAnim = 10;
    SetTimer(g_hWnd, ENTRY_ANIM_TIMER, 30, NULL);
    PlaySfx(&g_sndUI[9]);
}

// 0x418250
void EnableEntryButtons(void)
{
    if (g_dwEntryPanels & (1 << PANEL_MENU)) {
        g_apEntryButtons[IDB_NEW]->Enable(TRUE);
        g_apEntryButtons[IDB_LOAD]->Enable(TRUE);
        g_apEntryButtons[IDB_NETPLAY]->Enable(TRUE);
    } else if (g_dwEntryPanels & (1 << PANEL_BEGIN)) {
        g_apEntryButtons[IDB_BEGIN]->Enable(TRUE);
        g_apEntryButtons[IDB_BEGINCANCEL]->Enable(TRUE);
    } else if (g_dwEntryPanels & (1 << PANEL_NETWORK)) {
        g_apEntryButtons[IDB_NETCANCEL]->Enable(TRUE);
    }
    if (g_dwEntryPanels & (1 << PANEL_MENU2)) {
        g_apEntryButtons[IDB_OPTIONS]->Enable(TRUE);
        g_apEntryButtons[IDB_HELP]->Enable(TRUE);
        g_apEntryButtons[IDB_QUIT]->Enable(TRUE);
        g_apEntryButtons[IDB_FEEDME]->Enable(TRUE);
        return;
    }
    if (g_dwEntryPanels & (1 << PANEL_FEEDME))
        g_apEntryButtons[IDB_FEEDMEPANEL]->Enable(TRUE);
    g_apEntryButtons[IDB_FEEDME]->Enable(TRUE);
}

// 0x418330
void Frame3D(Pen* pen, int left, int top, int right, int bottom)
{
    pen->color = 0xb0;
    pen->FrameRect(left - 1, top - 1, right, bottom);
    pen->color = 0xac;
    pen->FrameRect(left, top, right + 1, bottom + 1);
}

// 0x418390
// The round marker from "sprites", centred on (x, y), colour-keyed.
void DrawMarker(int x, int y)
{
    RECT dst;
    dst.left = x - 12;
    dst.top = y - 12;
    dst.right = dst.left + s_rcMarker.right - s_rcMarker.left;
    dst.bottom = dst.top + s_rcMarker.bottom - s_rcMarker.top;
    g_pSprites->BltTo(&s_rcMarker, g_pScreen, &dst, DDBLT_WAIT | DDBLT_KEYSRC, NULL);
}

// 0x418400
void DrawOpponents(int present)
{
    g_pScreen->BltFrom(&s_rcOpponents, g_pEntry2, &s_rcOpponents, DDBLT_WAIT, NULL);
    DrawMarker(g_nOpponents * 27 - 14 + s_rcOpponents.left, s_rcOpponents.top + 16);
    if (present)
        PresentArea(s_rcOpponents.left, s_rcOpponents.top, s_rcOpponents.right, s_rcOpponents.bottom);
}

// 0x418490
void DrawMoney(int present)
{
    g_pScreen->BltFrom(&s_rcMoney, g_pEntry2, &s_rcMoney, DDBLT_WAIT, NULL);
    DrawMarker((g_nStartMoney / 1000) * 27 - 14 + s_rcMoney.left, s_rcMoney.top + 16);
    if (present)
        PresentArea(s_rcMoney.left, s_rcMoney.top, s_rcMoney.right, s_rcMoney.bottom);
}

// 0x418530
void DrawTerrainEdge(int present)
{
    RECT rc = { 0x1b, 0xad, 0x124, 0x100 };
    g_pScreen->BltFrom(&rc, g_pEntry2, &rc, DDBLT_WAIT, NULL);
    View* v = g_pScreen;
    Surface* s = v->surface;
    if (!s->locked)
        s->Lock();
    Pen pen((BYTE*)s->lockDesc.lpSurface + s->lockDesc.lPitch * v->rc.top + v->rc.left,
            SCREEN_WIDTH, SCREEN_HEIGHT);
    RECT* r = &s_rcTerrain[g_nTerrainEdge];
    Frame3D(&pen, r->left, r->top, r->right, r->bottom);
    if (present)
        PresentArea(rc.left, rc.top, rc.right, rc.bottom);
}

// 0x418670
void DrawRounds(int present)
{
    RECT rc = { 0xab, 0x11e, 0x122, 0x157 };
    g_pScreen->BltFrom(&rc, g_pEntry2, &rc, DDBLT_WAIT, NULL);
    View* v = g_pScreen;
    Surface* s = v->surface;
    if (!s->locked)
        s->Lock();
    Pen pen((BYTE*)s->lockDesc.lpSurface + s->lockDesc.lPitch * v->rc.top + v->rc.left,
            SCREEN_WIDTH, SCREEN_HEIGHT);
    RECT* r = &s_rcRounds[g_nRoundsChoice];
    Frame3D(&pen, r->left, r->top, r->right, r->bottom);
    if (present)
        PresentArea(rc.left, rc.top, rc.right, rc.bottom);
}

// 0x4187b0
// The five brains faces are sprites 0x35-0x39; the chosen one is drawn over the panel.
void DrawBrains(int present)
{
    RECT rc = { 0x85, 0x179, 0x117, 0x193 };
    g_pScreen->BltFrom(&rc, g_pEntry2, &rc, DDBLT_WAIT, NULL);
    DrawSprite(g_nBrains + 0x35, rc.left + g_nBrains * 30, rc.top);
    if (present)
        PresentArea(rc.left, rc.top, rc.right, rc.bottom);
}

// 0x418850
void DrawTeamwork(int present)
{
    RECT rc = { 0x85, 0x1a9, 0x117, 0x1c3 };
    g_pScreen->BltFrom(&rc, g_pEntry2, &rc, DDBLT_WAIT, NULL);
    DrawSprite(g_nTeamwork + 0x3a, rc.left + g_nTeamwork * 30, rc.top);
    if (present)
        PresentArea(rc.left, rc.top, rc.right, rc.bottom);
}

// 0x4188f0
// The name, centred, with a blinking block cursor after it.
void DrawPlayerName(int present)
{
    if (g_dwEntryPanels & (1 << PANEL_CAMPAIGN)) {
        if (!g_pScreen->surface->locked)
            g_pScreen->surface->Lock();
        View* v = g_pScreen;
        Surface* s = v->surface;
        if (!s->locked)
            s->Lock();
        Pen pen((BYTE*)s->lockDesc.lpSurface + s->lockDesc.lPitch * v->rc.top + v->rc.left,
                SCREEN_WIDTH, SCREEN_HEIGHT);
        int left = s_rcName.left;
        int top = s_rcName.top;
        int right = s_rcName.right;
        int bottom = s_rcName.bottom;
        pen.FillRect(left, top, right, bottom, 0);
        short w = pen.StringWidth(g_szPlayerName);
        pen.MoveTo((right + left - w) / 2, top);
        pen.font = 0;
        pen.color = 0x8c;
        pen.DrawString(g_szPlayerName);
        int mid = (top + bottom) / 2;
        pen.FillRect(pen.x, mid - 4, pen.x + 8, mid + 4, g_bCursorBlink ? 0 : 0x8c);
        if (g_pScreen->surface->locked)
            g_pScreen->surface->Unlock();
        if (present)
            PresentArea(left, top, right, bottom);
        g_bCursorBlink = (g_bCursorBlink == 0);
    }
}

// 0x418ac0
// A click, or a drag with the button down, on a settings hotspot. A drag only changes the
// setting it started on (g_nEntryDrag).
int EntryClick(int x, int y, int down, HWND hWnd, int drag)
{
    if (!drag)
        g_nEntryDrag = 0;
    if (g_nEntryAnim != 0)
        return 0;
    int i;
    for (i = 0; i < 37; i++) {
        if (s_dwHotspotPanel[i] & g_dwEntryPanels) {
            POINT pt;
            pt.y = y;
            pt.x = x;
            if (PtInRect(&s_rcHotspot[i], pt))
                break;
        }
    }
    if (i == 37)
        return 0;
    if (!drag)
        PlaySfx(&g_sndUI[0]);
    switch (i) {
    case 11:
        if (!drag || g_nEntryDrag == 11) {
            g_nEntryDrag = 11;
            g_nOpponents = (x - s_rcHotspot[i].left) / 27 + 1;
            g_nPlayers = g_nOpponents + g_nHumans;
            DrawOpponents(1);
            return 1;
        }
        break;
    case 12:
        if (!drag || g_nEntryDrag == 12) {
            g_nEntryDrag = 12;
            g_nStartMoney = ((x - s_rcHotspot[i].left) / 27 + 1) * 1000;
            DrawMoney(1);
            return 1;
        }
        break;
    case 13: case 14: case 15: case 16: case 17:
        if (!drag || g_nEntryDrag == 13) {
            g_nTerrainEdge = i - 13;
            g_nEntryDrag = 13;
            DrawTerrainEdge(1);
            return 1;
        }
        break;
    case 18: case 19: case 20: case 21: case 22: case 23: case 24: case 25:
        if (!drag || g_nEntryDrag == 18) {
            g_nRoundsChoice = i - 18;
            g_nEntryDrag = 18;
            DrawRounds(1);
            return 1;
        }
        break;
    case 27: case 28: case 29: case 30: case 31:
        if (!drag || g_nEntryDrag == 27) {
            g_nBrains = i - 27;
            g_nEntryDrag = 27;
            DrawBrains(1);
            return 1;
        }
        break;
    case 32: case 33: case 34: case 35: case 36:
        if (!drag || g_nEntryDrag == 32) {
            g_nTeamwork = i - 32;
            g_nEntryDrag = 32;
            DrawTeamwork(1);
        }
        break;
    }
    return 1;
}
