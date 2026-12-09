// results.cpp - the round results of Blast Doors (original module 0x426950-0x4278cf): the
// scores of the round that just ended, the bonuses, and the buttons Save, Next round and Quit.
//
// ScoreRound runs when a battle ends (from 0x439b46) and hands out the bonuses; ShowResults
// then draws the table over Art/waste.bmp, revealing the screen in a spiral.

#include <stdio.h>
#include <time.h>
#include "blast.h"
#include "widget.h"
#include "sound.h"

static IDirectDrawSurface* s_lpDDSWaste;    // 0x49f7a0  Art/waste.bmp
static IDirectDrawSurface* s_lpDDSFinal;    // 0x49f7a4  Art/final.bmp: header and buttons
static Container* s_pResults;               // 0x49f7a8  the root container
static HWND       s_hWndResults;            // 0x49f70c  the window, saved by ResultsWndProc

// Results of the round, by tank index (s_nOrder: tank indices by place)
static int  s_nSurvival[8];                 // 0x49f6e8  survival bonus; -1 the radiation won
static int  s_nDamage[8];                    // 0x49f758  Tank::damage
static int  s_nCashBefore;                  // 0x49f730  the local player's cash before the bonus
static int  s_nTotal[8];                    // 0x49f738  score + survival + kill bonus
static int  s_nKillBonus[8];                // 0x49f710  kills * 500
static int  s_nOrder[8];                    // 0x49f780

// The colours of the tank names (0x4565d8), by Tank::color
static const COLORREF s_crTank[8] = {
    0xe4e4e4, 0x48ff48, 0xa6c4e2, 0xffff48, 0x00fcff, 0x9090ff, 0xff9090, 0xff90ff,
};

void NetReportResults(void);                // 0x434820 (net.cpp): message 0x2023 when in a Blast Net game
static bool ResultsDraw(Container* c);      // 0x427040
static void SaveClick(Button* b);           // 0x427830
static void NextClick(Button* b);           // 0x427850
static void QuitClick(Button* b);           // 0x427870

// ---------------------------------------------------------------------------
// Static initialisers 0x426950-0x426d2f (0x426950 the text layer, 0x4269e0 the back, 0x426aa0 the title, 0x426b60 the buttons)

static Container* s_pResultsText = new Container(&g_lpDDSBack, 0, 0, 640, 480, ResultsDraw); // 0x49f778
static Mover* s_pResultsBack  = new Mover(new Sprite(&s_lpDDSWaste, 0, 0, 640, 480), 0);       // 0x49f708
static Mover* s_pResultsTitle = new Mover(new Sprite(&s_lpDDSFinal, 0, 0x50, 0x1e0, 0x1e),
                                          0x50, 0x82, 0);                                   // 0x49f6e0
static Button* s_pSaveBtn = new Button(new Sprite(&s_lpDDSFinal, 0, 0, 0xa0, 0x50),
                                       0x28, 0x168, SaveClick);                             // 0x49f7b0
static Button* s_pNextBtn = new Button(new Sprite(&s_lpDDSFinal, 0xa0, 0, 0xa0, 0x50),
                                       0xf0, 0x168, NextClick);                             // 0x49f7b4
static Button* s_pQuitBtn = new Button(new Sprite(&s_lpDDSFinal, 0x140, 0, 0xa0, 0x50),
                                       0x1b8, 0x168, QuitClick);                            // 0x49f7b8

// ---------------------------------------------------------------------------

// 0x426d30
bool ShowResults(void)
{
    Trace("Prepare Final");
    SetScreenMode(SCREEN_RESULTS);
    s_lpDDSFinal = LoadBitmapFile("Art/final.bmp");
    s_lpDDSWaste = LoadBitmapFile("Art/waste.bmp");
    NetReportResults();         // new in 2.03: the round's scores to the Blast Net server
    BuildResults();
    ClearBackBuffer();
    SpiralReveal();             // a black spiral over the old screen
    s_pResults->Redraw(2);
    SpiralReveal();             // the results, revealed the same way
    SetTimer(g_hWnd, 1, 50, NULL);
    SetTimer(g_hWnd, 2, 1000, NULL);
    return true;
}

// 0x426dc0
void CloseResults(void)
{
    KillTimer(g_hWnd, 1);
    KillTimer(g_hWnd, 2);
    if (s_lpDDSFinal != NULL) {
        s_lpDDSFinal->Release();
        s_lpDDSFinal = NULL;
    }
    if (s_lpDDSWaste != NULL) {
        s_lpDDSWaste->Release();
        s_lpDDSWaste = NULL;
    }
}

// 0x426e10
// QUIRK: keys and mouse redraw the back buffer but do not present it; timer 1 does that.
LRESULT CALLBACK ResultsWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    s_hWndResults = hWnd;
    switch (msg) {
    case WM_SETCURSOR:
        SetCursor(g_hCurArrow);
        return 0;
    case WM_PAINT:
        ValidateRect(hWnd, NULL);
        return 0;
    case WM_TIMER:
        if (wParam == 1) {
            s_pResults->Redraw(2);
            PresentScreen();
            return 0;
        }
        if (wParam != 2)
            return 0;
        SetTimer(g_hWnd, 2, bd_rand() % 8000 + 2000, NULL);
        if ((bd_rand() & 1) == 0)
            g_sndStrike[bd_rand() % 17]->Play(g_nSoundLevel, false);
        else
            g_sndFire[bd_rand() % 17]->Play(g_nSoundLevel, false);
        return 0;
    case WM_CHAR:
        s_pResults->Key((char)wParam);
        s_pResults->Redraw(2);
        return 0;
    case WM_BD_STORE:
        CloseResults();
        ShowStore();
        return 0;
    case WM_MOUSEMOVE:
        s_pResults->MouseMove(LOWORD(lParam), HIWORD(lParam));
        s_pResults->Redraw(2);
        return 0;
    case WM_LBUTTONDOWN:
        s_pResults->LButtonDown(LOWORD(lParam), HIWORD(lParam));
        s_pResults->Redraw(2);
        return 0;
    case WM_LBUTTONUP:
        s_pResults->LButtonUp(LOWORD(lParam), HIWORD(lParam));
        s_pResults->Redraw(2);
        return 0;
    case WM_BD_QUITGAME:
        NetLeaveGame();
        CloseResults();
        ShowEntryScreen();
        return 0;
    }
    return DefWindowProcA(hWnd, msg, wParam, lParam);
}

// 0x427040  poll of the text layer: draws the table straight onto the back buffer
// QUIRK: with unlimited rounds (g_nRounds = -1) or a single round, neither the round counter
// nor the cash line is drawn.
// QUIRK: in a network game it posts WM_BD_STORE on every poll once the countdown is under
// 250 s, so the store gets the extra ones.
static bool ResultsDraw(Container* c)
{
    char buf[256];
    HDC hdc;
    g_lpDDSBack->GetDC(&hdc);
    SelectObject(hdc, g_hfFixedsys9);
    if (g_nRounds > 1) {
        if (g_Round.round - 1 == g_nRounds)
            sprintf(buf, "ROUND: FINAL");
        else
            sprintf(buf, "ROUNDS: %d/%d", g_Round.round - 1, g_nRounds);
        DrawShadowText(hdc, 0x3c, 100, buf, g_crWhite, 0);
        int cash = GetTank(g_nLocalTank)->cash;
        sprintf(buf, "Current Cash $%d + Round Bonus $%d = Total Cash $%d",
                s_nCashBefore, cash - s_nCashBefore, cash);
        DrawShadowText(hdc, 0x3c, 0x140, buf, g_crWhite, 0);
    }
    int y = 0xb4;
    for (int place = 0; place < g_nTanks; place++, y += 0xf) {
        int i = s_nOrder[place];
        Tank* t = GetTank(i);
        COLORREF cr = s_crTank[t->color];
        DrawShadowText(hdc, 100, y, t->name, cr, 6);
        if (s_nSurvival[i] < 0)
            sprintf(buf, "*RAD*");
        else
            sprintf(buf, "%d", s_nSurvival[i]);
        DrawShadowText(hdc, 0xd2, y, buf, cr, 6);
        sprintf(buf, "%d", s_nKillBonus[i]);
        DrawShadowText(hdc, 0x118, y, buf, cr, 6);
        sprintf(buf, "%d", s_nDamage[i]);
        DrawShadowText(hdc, 0x15e, y, buf, cr, 6);
        sprintf(buf, "%d", s_nTotal[i]);
        DrawShadowText(hdc, 0x1b3, y, buf, cr, 6);
        sprintf(buf, "+%d[%d]", (g_nTanks - place - 1) * 10 / (g_nTanks - 1), t->prestige);
        DrawShadowText(hdc, 0x1fe, y, buf, cr, 6);
    }
    if (g_bNetGame) {
        int elapsed = (int)time(NULL) - g_tScreenChange;
        int left = elapsed > 300 ? 0 : 300 - elapsed;
        if (left < 250)
            PostMessageA(g_hWnd, WM_BD_STORE, 0, 0);
        sprintf(buf, "Countdown %d:%d%d", left / 60, left / 10 % 6, left % 10);
        DrawShadowText(hdc, 0x1cc, 100, buf, g_crWhite, 0);
    }
    g_lpDDSBack->ReleaseDC(hdc);
    return false;
}

// 0x4273a0  presents the back buffer in a growing double spiral of squares from the centre
void SpiralReveal(void)
{
    int step = 0, angle = 0;
    for (int r = 0; r < 0x175; r += 3, step++, angle += 20) {
        int half = step / 2;
        int dx = g_nSin[angle % 360] * r >> 10;
        int dy = g_nCos[angle % 360] * r >> 10;
        int d = half + 9;
        g_lpDD->WaitForVerticalBlank(DDWAITVB_BLOCKBEGIN, NULL);
        RECT rc;
        SetRect(&rc, dx - d + 320, dy - d + 240, half + 0x149 + dx, half + 0xf9 + dy);
        PresentBox(rc.left, rc.top, rc.right, rc.bottom);
        SetRect(&rc, 320 - dx - d, 240 - dy - d, d - dx + 320, d - dy + 240);
        PresentBox(rc.left, rc.top, rc.right, rc.bottom);
    }
}

// 0x4274e0  fills the back buffer with colour 0
void ClearBackBuffer(void)
{
    DDSURFACEDESC ddsd;
    if (LockRect(g_lpDDSBack, &ddsd, g_rcScreen) == DD_OK) {
        memset(ddsd.lpSurface, 0, ddsd.lPitch * ddsd.dwHeight);
        g_lpDDSBack->Unlock(ddsd.lpSurface);
    }
}

// 0x427560  scores the round that ended: survival bonus (1500 shared by the survivors, unless
// the radiation limit was reached), $500 a kill, places by total, then everyone gets the
// round bonus (round + 49) * 20 plus a share of it by place, and up to 10 prestige.
// QUIRK: the survival bonus when nobody survived, and the round bonus when there is no local
// tank, are an uninitialised local (whatever ECX held at the call); 0 here.
void ScoreRound(void)
{
    int junk = 0;
    int survival;
    int alive = g_nTanks - g_Round.dead;
    if (alive > 0)
        survival = g_Round.radiation < g_nRadLimit ? 1500 / alive : -1;
    else
        survival = junk;
    for (int i = 0; i < g_nTanks; i++) {
        Tank* t = GetTank(i);
        if (t == NULL)
            continue;
        s_nDamage[i] = t->damage;
        s_nKillBonus[i] = t->kills * 500;
        s_nOrder[i] = i;
        s_nSurvival[i] = (t->flags & TANK_ALIVE) ? survival : 0;
        s_nTotal[i] = s_nDamage[i] + (s_nSurvival[i] > 0 ? s_nSurvival[i] : 0) + s_nKillBonus[i];
    }
    // sort the places, best first
    for (int j = g_nTanks - 1; j >= 0; j--) {
        for (int k = 0; k < j; k++) {
            if (s_nTotal[s_nOrder[j]] > s_nTotal[s_nOrder[k]]) {
                int tmp = s_nOrder[j];
                s_nOrder[j] = s_nOrder[k];
                s_nOrder[k] = tmp;
            }
        }
    }
    int bonus;
    Tank* t = GetTank(g_nLocalTank);
    if (t != NULL) {
        s_nCashBefore = t->cash;
        bonus = (g_Round.round + 0x31) * 20;
    } else {
        bonus = junk;
    }
    for (int place = 0; place < g_nTanks; place++) {
        t = GetTank(s_nOrder[place]);
        if (t == NULL)
            continue;
        int below = g_nTanks - place - 1;
        t->prestige += below * 10 / (g_nTanks - 1);
        t->cash += bonus;
        t->cash = below * bonus / (g_nTanks - 1) + t->cash;
    }
}

// 0x427710
void BuildResults(void)
{
    if (s_pResults == NULL) {
        s_pResults = new Container(&g_lpDDSBack, 0, 0, 640, 480, NULL);
    } else {
        s_pResults->Reset();
        s_pResults->Clear();
    }
    g_pScreen = s_pResults;
    s_pResults->AddChild(s_pResultsBack);
    s_pResults->AddChild(s_pResultsTitle);
    s_pResults->AddChild(s_pResultsText);
    s_pResults->AddChild(s_pQuitBtn);
    if (g_nRounds == -1 || g_Round.round <= g_nRounds) {
        s_pResults->AddChild(s_pNextBtn);
        if (!g_bNetGame)
            s_pResults->AddChild(s_pSaveBtn);
    }
}

// 0x427830  once saved, the button goes away
static void SaveClick(Button* b)
{
    if (SaveGame())
        b->Detach();
}

// 0x427850
static void NextClick(Button*)
{
    PostMessageA(s_hWndResults, WM_BD_STORE, 0, 0);
}

// 0x427870  QUIRK: with unlimited rounds (-1) it quits without asking
static void QuitClick(Button*)
{
    if (g_Round.round >= g_nRounds || AskYesNo("Are you SURE you want to Quit?"))
        PostMessageA(s_hWndResults, WM_BD_QUITGAME, 0, 0);
}

// 0x4278b0  static initialiser
Loadout g_Loadout;                          // 0x49f7c8
