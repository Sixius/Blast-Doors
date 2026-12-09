// results.cpp - the round results screen (original module 0x418d30-0x41993f): screen mode 5.
// Scores the round (survival, kills and battle score make the points; the points give cash, the
// placing gives prestige), shows the table on the "waste" picture with a spiral wipe, and offers
// Save, Next Round and Quit. Distant battle sounds play at random while it is up.

#include <string.h>
#include "surface.h"
#include "sound.h"
#include "pen.h"
#include "pixbutton.h"
#include "entry.h"
#include "store.h"
#include "player.h"
#include "title.h"
#include "present.h"
#include "battle.h"
#include "results.h"

static int        s_nPrestigeRow[8];    // 0x4887b8  row of each player: by prestige, best first
static PixButton* s_pQuitButton;        // 0x4887d8  id 2: back to the entry screen
static PixButton* s_pSaveButton;        // 0x4887dc  id 0: save the game
static int        s_nOldCash;           // 0x4887e0  the human's cash before the round bonus
static int        s_nPoints[8];         // 0x4887e8  this round's points per player
static PixButton* s_pNextButton;        // 0x488808  id 1: next round (to the store)
static int        s_nSurvivors;         // 0x48880c  players alive at the end of the round
static int        s_n488810;            // 0x488810  cleared at the end of a round, never read
static int        s_nRank[8];           // 0x488818  placing of each player by points, 0 best
static View*      s_pFinButtons;        // 0x488838  fin_btns.bmp: the three buttons and the header
static View*      s_pWaste;             // 0x48883c  waste.bmp: the background

static const int  s_nRankPrestige[10] = { 0, 0, 1, 2, 3, 4, 6, 8, 10, 0 };   // 0x431b10  by
                                        // players beaten + 1
static const int  s_nPrestigeScale[8] = { 50, 25, 21, 18, 15, 12, 10, 10 };  // 0x431b38  tenths,
                                        // by g_nRoundsChoice: short games give more
static RECT       s_rcHeader = { 80, 130, 560, 160 };       // 0x431b88
static RECT       s_rcHeaderSrc = { 0, 160, 480, 190 };     // 0x431bf8  in fin_btns
static const BYTE s_byNameColor[8] = { 60, 84, 120, 148, 180, 28, 204, 220 };  // 0x431c08  by
                                        // Player::color
static RECT       s_rcScreen = { 0, 0, 640, 480 };          // 0x431c10
static const int  s_nRoundCount[8] = { 1, 5, 10, 25, 50, 100, 250, 0 };      // 0x4314e0  by
                                        // g_nRoundsChoice; 0: no end

// 0x418d30
// The round is over: score it and show the results (screen mode 5).
void EndRound(void)
{
    g_nRound++;
    g_nScreenMode = 5;
    s_n488810 = 0;
    ScoreRound();
    int size = g_pScreen->height * g_pScreen->Pitch();
    memset(g_pScreen->Bits(), 0, size);
    SpiralWipe();                       // to black
    g_pPalette->LoadView(&s_pFinButtons, "fin_btns", NULL);
    g_pPalette->LoadView(&s_pWaste, "waste", NULL);
    CreateResultsButtons();
    if (g_nRoundsChoice == 7 || g_nRound <= s_nRoundCount[g_nRoundsChoice]) {
        s_pNextButton->Enable(1);
        s_pSaveButton->Enable(1);
    }
    s_pQuitButton->Enable(1);
    DrawResults();
    SpiralWipe();                       // to the results
    SetTimer(g_hWnd, 1, 1000, NULL);
}

// 0x418e70
void CreateResultsButtons(void)
{
    s_pSaveButton = new PixButton(g_hWnd, g_hInstance, 0x28, 0x168, 0xa0, 0x50, s_pFinButtons,
                                  0, 0, 0, 0);
    s_pNextButton = new PixButton(g_hWnd, g_hInstance, 0xf0, 0x168, 0xa0, 0x50, s_pFinButtons,
                                  0xa0, 0, 1, 0);
    s_pQuitButton = new PixButton(g_hWnd, g_hInstance, 0x1b8, 0x168, 0xa0, 0x50, s_pFinButtons,
                                  0x140, 0, 2, 0);
}

// 0x418fd0
void FreeResults(void)
{
    DestroyResultsButtons();
    delete s_pFinButtons;
    s_pFinButtons = NULL;
    delete s_pWaste;
    s_pWaste = NULL;
    KillTimer(g_hWnd, 1);
}

// 0x419030
// QUIRK: the pointers are left dangling.
void DestroyResultsButtons(void)
{
    delete s_pSaveButton;
    delete s_pNextButton;
    delete s_pQuitButton;
}

// 0x419090
// Shows the work surface through two squares that spiral out from the centre, growing as they
// go, one frame per vertical blank.
void SpiralWipe(void)
{
    int r = 0;
    int wasLocked = g_pScreen->surface->locked;
    if (wasLocked)
        g_pScreen->surface->Unlock();
    int k = 0;
    int angle = 0;
    do {
        int half = k / 2;
        int x = g_nSin1024[angle % 360] * r >> 10;
        int y = g_nCos1024[angle % 360] * r >> 10;
        int h = half + 9;
        g_lpDD->WaitForVerticalBlank(DDWAITVB_BLOCKBEGIN, NULL);
        RECT rc;
        SetRect(&rc, x - h + 320, y - h + 240, half + 329 + x, half + 249 + y);
        PresentArea(rc.left, rc.top, rc.right, rc.bottom);
        SetRect(&rc, -h - x + 320, -h - y + 240, h - x + 320, h - y + 240);
        PresentArea(rc.left, rc.top, rc.right, rc.bottom);
        r += 3;
        k++;
        angle += 20;
    } while (r < 0x175);
    if (wasLocked && !g_pScreen->surface->locked)
        g_pScreen->surface->Lock();
}

// Sorts order[0..n-1] so that key[order[]] runs from highest to lowest, the way the original
// does it (for each slot from the last down, swap in anything before it that is smaller).
static void SortDescending(int* order, int n, const int* key, int stride)
{
    for (int i = n - 1; i >= 0; i--)
        for (int j = 0; j < i; j++) {
            int a = order[i];
            if (*(const int*)((const BYTE*)key + order[j] * stride) <
                *(const int*)((const BYTE*)key + a * stride)) {
                order[i] = order[j];
                order[j] = a;
            }
        }
}

// 0x419200
// Points: 500 a kill plus the battle score, and the survivors share 1500. Each player gets a
// tenth of the starting money plus their points in hundredths of a percent of it, and prestige
// by how many players they beat on points.
void ScoreRound(void)
{
    int order[8];
    int n = g_nPlayers;

    s_nSurvivors = 0;
    for (int i = 0; i < g_nPlayers; i++)
        if (g_Players[i].state == PS_ALIVE)
            s_nSurvivors++;

    for (int i = 0; i < n; i++) {
        Player* p = &g_Players[i];
        int pts = p->unknown92 + p->unknown85 * 500;
        s_nPoints[i] = pts;
        if (p->state == PS_ALIVE)
            s_nPoints[i] = 1500 / s_nSurvivors + pts;
        order[i] = i;
    }
    SortDescending(order, n, s_nPoints, sizeof(int));
    for (int i = 0; i < n; i++)
        s_nRank[order[i]] = i;

    s_nOldCash = g_Players[g_nProfile].cash;
    int scale = s_nPrestigeScale[g_nRoundsChoice];
    int base = g_nStartMoney / 10;
    for (int i = 0; i < g_nPlayers; i++) {
        Player* p = &g_Players[i];
        int pts = s_nPoints[i];
        p->prestige += s_nRankPrestige[g_nPlayers - s_nRank[i]] * scale / 10;
        int bonus = base;
        if (pts > 0)
            bonus = base + g_nStartMoney * pts / 10000;
        order[i] = i;
        p->cash += bonus;
    }
    SortDescending(order, g_nPlayers, &g_Players[0].prestige, sizeof(Player));
    for (int i = 0; i < g_nPlayers; i++)
        s_nPrestigeRow[order[i]] = i;
}

// 0x419430
// Window procedure for screen mode 5.
LRESULT ResultsWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg) {
    case WM_SETCURSOR:
        SetCursor(g_hCurArrow);
        return 0;

    case WM_PAINT:
        ValidateRect(g_hWnd, NULL);
        DrawResults();
        PresentScreen();
        return 0;

    case WM_COMMAND:
        if (wParam == 0) {
            if (SaveGameDialog())
                s_pSaveButton->Enable(0);
            InvalidateRect(g_hWnd, NULL, FALSE);
        } else if (wParam == 1) {
            FreeResults();
            StartGame();
        } else if (wParam == 2) {
            FreeResults();
            EnterEntryScreen();
        }
        return 0;

    case WM_KEYDOWN:
        return 0;

    case WM_TIMER: {
        // A distant battle: a random shot or blast every 2-10 seconds.
        Sound* s;
        if ((bd_rand() & 1) == 0)
            s = &g_sndStrike[(bd_rand() & 0xffff) % 20];
        else
            s = &g_sndFire[(bd_rand() & 0xffff) % 20];
        PlaySfx(s);
        SetTimer(g_hWnd, 1, (bd_rand() & 0xffff) % 8000 + 2000, NULL);
        return 0;
    }

    case MM_MCINOTIFY:
        g_bMciBusy = 0;
        return 0;
    }
    return DefWindowProcA(hWnd, msg, wParam, lParam);
}

// 0x4195b0
// The results table: round, the human's cash, and per player (in prestige order) survival
// bonus, kill points, battle score, total points, prestige gained and prestige.
void DrawResults(void)
{
    int rounds = s_nRoundCount[g_nRoundsChoice];
    g_pScreen->BltFrom(&s_rcScreen, s_pWaste, &s_rcScreen, DDBLT_WAIT, NULL);
    s_pSaveButton->Draw(0);
    s_pNextButton->Draw(0);
    s_pQuitButton->Draw(0);
    g_pScreen->BltFrom(&s_rcHeader, s_pFinButtons, &s_rcHeaderSrc, DDBLT_WAIT, NULL);

    Pen pen(g_pScreen->Bits(), 640, 480);
    pen.color = 0xff;
    pen.font = 0;
    pen.bShadow = 1;
    if (rounds != 1) {
        pen.MoveTo(0x3c, 100);
        pen.DrawString("ROUND: ");
        if (g_nRound == rounds + 1) {
            pen.DrawString("FINAL");
        } else {
            pen.DrawNumber(g_nRound - 1);
            if (rounds != 0) {
                pen.DrawChar('/');
                pen.DrawNumber(rounds);
            } else {
                pen.DrawString("/forever");
            }
        }
    }
    if (g_nRoundsChoice != 0) {
        Player* me = &g_Players[g_nProfile];
        pen.MoveTo(0x3c, 0x140);
        pen.DrawString("Current Cash $");
        pen.DrawNumber(s_nOldCash);
        pen.DrawString("  +  Round Bonus $");
        pen.DrawNumber(me->cash - s_nOldCash);
        pen.DrawString("  =  Total Cash $");
        pen.DrawNumber(me->cash);
    }
    for (int i = 0; i < g_nPlayers; i++) {
        Player* p = &g_Players[i];
        pen.color = s_byNameColor[p->color];
        int y = (s_nPrestigeRow[i] + 12) * 15;
        pen.MoveTo(0x50, y);
        pen.DrawString(p->name);
        pen.MoveTo(0xb4, y);
        pen.DrawNumber(p->state == PS_ALIVE ? 1500 / s_nSurvivors : 0);
        pen.MoveTo(0xfa, y);
        pen.DrawNumber(p->unknown85 * 500);
        pen.MoveTo(0x14a, y);
        pen.DrawNumber(p->unknown92);
        pen.MoveTo(0x1a4, y);
        pen.DrawNumber(s_nPoints[i]);
        pen.MoveTo(0x1e0, y);
        pen.DrawChar('+');
        pen.DrawNumber(s_nRankPrestige[g_nPlayers - s_nRank[i]] * s_nPrestigeScale[g_nRoundsChoice] / 10);
        pen.DrawChar('[');
        pen.DrawNumber(p->prestige);
        pen.DrawChar(']');
    }
}
