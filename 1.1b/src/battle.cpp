// battle.cpp - the battle screen (original module 0x41bca0-0x41d0bf): screen mode 4. Sets up
// the world views, runs one frame per WM_PAINT (BattleFrame), routes the mouse and keyboard,
// and reads typed chat, including the cheat codes (ChatCommand).

#include <string.h>
#include "surface.h"
#include "pen.h"
#include "sound.h"
#include "music.h"
#include "clock.h"
#include "entry.h"
#include "store.h"
#include "player.h"
#include "gamedata.h"
#include "world.h"
#include "shot.h"
#include "input.h"
#include "panel.h"
#include "infopanel.h"
#include "present.h"
#include "battle.h"
#include "results.h"

View*  g_pTerrainView;              // 0x439a04
View*  g_pWorldView;                // 0x439a08
View*  g_pStripView;                // 0x439a0c
View*  g_pBackdrop;                 // 0x439a10
View*  g_pDepthView;                // 0x439a20
int    g_nFrame;                    // 0x489254
DWORD  g_dwTurnStart;               // 0x489258
int    g_bHumanOut;                 // 0x489264
DWORD  g_dwLastTick;                // 0x48920c
int    g_bMusicOn;                  // 0x48924c
int    g_n48926c;                   // 0x48926c
int    g_nWorldDirty;               // 0x489270
int    g_nShake;                    // 0x489274
int    g_nToolDirty;                // 0x48927c
int    g_bAnimate = 1;              // 0x432034
int    g_nTurnLength = 62464;       // 0x43202c  61 lights of 1024

static const char* const s_pszBackdrop[4] = {   // 0x432060
    "back1", "back2", "back3", "back4",
};

// Also read by Music_PlayRandom (music.cpp).
const char* const g_pszSongs[10] = {            // 0x432070
    "tiger1.mid", "tiger2.mid", "tiger3.mid", "tiger4.mid", "tiger5.mid",
    "nuke1.mid", "nuke2.mid", "nuke3.mid", "nuke4.mid", "nuke5.mid",
};

static void ChatCommand(char* s);

// 0x41bca0
// Enters screen mode 4: a fresh battle on the current map.
void StartBattle(void)
{
    g_nScreenMode = 4;
    ResetBattle();
    g_pPalette->LoadInto(g_pScreen, "fulltool", NULL);
    if (g_pBackdrop == NULL)
        g_pBackdrop = new View(VIEW_W, VIEW_H);
    if (g_pWorldView == NULL)
        g_pWorldView = new View(VIEW_W, VIEW_H);
    if (g_pDepthView == NULL)
        g_pDepthView = new View(VIEW_W, VIEW_H, 8, (void**)&g_pDepthBits);
    if (g_pTerrainView == NULL)
        g_pTerrainView = new View(VIEW_W, VIEW_H, 8, (void**)&g_pTerrainBits);
    if (g_pStripView == NULL)
        g_pStripView = new View(0x200, 0x7e);
    g_pPalette->LoadInto(g_pBackdrop, s_pszBackdrop[g_nEdgeType], NULL);
    DrawWorld(0xf);
    DrawToolPanel(0xf);
    DrawTools();
    Clock_Reset(g_pClock);
    StartTicks();
    InvalidateRect(g_hWnd, NULL, FALSE);
}

// 0x41beb0
void FreeBattleViews(void)
{
    delete g_pBackdrop;
    g_pBackdrop = NULL;
    delete g_pWorldView;
    g_pWorldView = NULL;
    delete g_pDepthView;
    g_pDepthView = NULL;
    delete g_pTerrainView;
    g_pTerrainView = NULL;
    delete g_pStripView;
    g_pStripView = NULL;
}

// 0x41c140
// Window procedure for screen mode 4. Every WM_PAINT runs a frame and asks for the next one.
LRESULT BattleWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    POINT pt;
    PAINTSTRUCT ps;

    switch (msg) {
    case WM_SETCURSOR:
        GetCursorPos(&pt);
        ScreenToClient(hWnd, &pt);
        if (!InWorldView(pt.x, pt.y)) {
            SetCursor(g_hCurArrow);
            return 0;
        }
        if (TankAt(pt.x, pt.y) < 8) {
            SetCursor(g_hCurScan);
            return 0;
        }
        SetCursor(g_hCurDrag);
        return 0;

    case WM_PAINT:
        BeginPaint(hWnd, &ps);
        EndPaint(hWnd, &ps);
        BattleFrame();
        InvalidateRect(hWnd, NULL, FALSE);
        return 0;

    case WM_MOUSEMOVE:
        BattleMouseMove(lParam & 0xffff, (unsigned)lParam >> 16, wParam & MK_LBUTTON);
        return 0;

    case WM_KEYDOWN:
        BattleKey((unsigned)wParam);
        return 0;

    case WM_CHAR:
        ChatChar((BYTE)wParam);
        return 0;

    case WM_LBUTTONDOWN:
    case WM_RBUTTONDOWN:
        BattleClick(lParam & 0xffff, (unsigned)lParam >> 16, msg == WM_LBUTTONDOWN);
        return 0;
    }
    return DefWindowProcA(hWnd, msg, wParam, lParam);
}

// 0x41c300
// Moves the info panel: down out of sight when another page is wanted, then up with the new
// page. Speed: 252 pixels a second.
void SlidePanel(void)
{
    int step = Clock_FrameTime(g_pClock) * 252 / 1024;
    if (step < 1)
        step = 1;
    if (g_nPanelPage == g_nPanelTarget) {
        if (g_nPanelSlide < 0x7e && g_nPanelPage != -1) {
            g_nPanelSlide += step;
            if (g_nPanelSlide > 0x7d)
                g_nPanelSlide = 0x7e;
        }
    } else {
        g_nPanelSlide -= step;
        if (g_nPanelSlide < 1) {
            g_nPanelSlide = 0;
            g_nPanelPage = g_nPanelTarget;
            if (g_nPanelTarget == -1) {
                g_bPanelUp = 0;
                return;
            }
            g_bPanelUp = 1;
            DrawInfoPanel(1);
        }
    }
}

// 0x41c3a0
void HumanBackIn(void)
{
    g_bHumanOut = 0;
    g_bAnimate = 1;
}

// 0x41c3c0
void HumanOut(void)
{
    g_bHumanOut = 1;
    g_bAnimate = 0;
}

// 0x41c3e0
// Player i is dead: off the map, out of the count.
void KillPlayer(int i)
{
    if (i < 0 || i >= g_nPlayers)
        return;
    Player* p = &g_Players[i];
    p->state = PS_DEAD;
    Cell* c = &g_Map[p->x][p->y];
    if (c != NULL && c->occupant == (BYTE)i)
        c->occupant = NO_PLAYER;
    g_nAlive = 0;
    for (int k = 0; k < 8; k++)
        if (g_Players[k].state != PS_DEAD)
            g_nAlive++;
    g_nToolDirty |= 2;
}

// Restarts the human's turn timer.
static inline void RestartTurnTimer(void)
{
    g_dwTurnStart = Clock_Elapsed(g_pClock);
    g_nTurnTime = g_nTurnLength;
}

// 0x41c470
// One frame of the battle: clocks, the turn timer, deaths, the end of the round, drawing, and
// the shots.
void BattleFrame(void)
{
    Pen pen(g_pScreen->Bits(), 640, 480);       // unused

    Clock_Tick(g_pClock);
    g_nFrame = (unsigned)Clock_Elapsed(g_pClock) / 75;
    SlidePanel();

    if ((unsigned)Clock_Since(g_pClock, g_dwLastTick) > 75) {
        if (!g_bMusicPlaying && g_bMusicOn)
            Music_PlayRandom();
        if (g_nToolDown != 0 && ++g_n43a9a0 > 5)
            ReleaseTool();
        if (g_n489200 > 0)
            g_n489200--;

        // The idle animation over the tool panel: now and then, one of two loops.
        bool anim = true;
        if (g_nToolAnim == 16 || g_nToolAnim == 0)
            g_nToolAnim = -1;
        else if (g_nToolAnim > 0)
            g_nToolAnim--;
        else if ((bd_rand() & 0x3f) == 0)
            g_nToolAnim = ((~bd_rand() & 1) << 4) | 0xf;
        else
            anim = false;
        if (anim)
            g_nToolDirty |= 4;
        g_nToolDirty |= 1;
        g_dwLastTick = Clock_Elapsed(g_pClock);
    }

    // The human's turn timer.
    if (g_nProfile == g_nTurnOrder[g_n489268] && g_bNewTurn == 1) {
        g_bNewTurn = 0;
        RestartTurnTimer();
    }
    if (g_nProfile == g_nTurnOrder[g_n489268] && g_nTurnTime > 0) {
        int t = g_nTurnLength - (g_bHumanOut ? 100000 : Clock_Since(g_pClock, g_dwTurnStart));
        if (t / 48 * 61 / 1024 != g_nTurnTime / 48 * 61 / 1024)
            g_nToolDirty |= 8;
        g_nTurnTime = t;
        if (t < 1)
            g_Players[g_nProfile].flags |= 1;   // time's up: fire as aimed
    }

    if (g_Players[g_nProfile].state == PS_DYING) {
        if (!g_bHumanOut)
            ShowGameOver();
        KillPlayer(g_nProfile);
    }

    int turn = g_n489268;
    short cur = (short)g_nTurnOrder[turn];
    Player* p = &g_Players[cur];

    if (g_nAlive < 2 || g_nSparklers == g_nAlive) {
        FreeBattleViews();
        EndRound();
        return;
    }

    if (g_Players[cur].state == PS_DEAD) {
        // QUIRK: an empty slot (8) keeps the last player looked at, so it is skipped only
        // because that player is dead.
        do {
            turn = (turn + 1) % g_nPlayers;
            cur = (short)g_nTurnOrder[turn];
            if (cur != NO_PLAYER)
                p = &g_Players[cur];
        } while (p->state == PS_DEAD);
        g_n489268 = turn;
        RestartTurnTimer();
        g_nToolDirty |= 2;
    }

    DrawToolPanel((BYTE)g_nToolDirty);
    g_nWorldDirty |= 8;
    g_nToolDirty = 0;
    DrawWorld((BYTE)g_nWorldDirty);
    g_nWorldDirty = 0;
    if (g_nShake == 0) {
        PresentScreen();
    } else {
        PresentShake();
        g_nShake = 0;
    }

    if (p->state == PS_DYING)
        KillPlayer(cur);

    cur = (short)g_nTurnOrder[g_n489268];
    if (g_nShotsFlying == 0)
        ComputerTurn(cur);
    Player* q = &g_Players[cur];
    if (q->flags & 1) {
        if (g_nShotsFlying == 0 && FireShot(cur) == 0)
            g_n489268 = (g_n489268 + 1) % g_nPlayers;
    } else if (g_nShotsFlying == 0) {
        return;
    }
    if (g_nShotsFlying == 0) {
        q->flags &= ~1;
    } else {
        MoveShots();
        if (g_nProfile == g_nTurnOrder[g_n489268])
            RestartTurnTimer();
    }
}

// 0x41c910
// A click on the battle screen; now and then it starts a song if none is playing.
int BattleClick(int x, int y, int left)
{
    if (!g_bMusicPlaying && (bd_rand() & 0x1f) == 0 && g_nMusicVolume > 0)
        Music_Play(g_pszSongs[(bd_rand() & 0xffff) % 10]);
    if (PlayerBarClick(x, y))
        return 1;
    if (ToolClick(x, y))
        return 1;
    if (PanelClick(x, y, left))
        return 1;
    return WorldClick(x, y) != 0;
}

// 0x41c9c0
void BattleMouseMove(int x, int y, int button)
{
    if (!button)
        g_nDrag = -1;
    if (g_nDrag < 0)
        return;
    switch (g_nDrag & 0xff00) {
    case 0x000: CameraDrag(x, y); break;
    case 0x100: PanelDrag(x, y);  break;
    case 0x200: AimDrag(x, y);    break;
    }
}

// 0x41ca30
// A one-shot effect at the player's volume, if there is sound.
void PlaySfx(Sound* s)
{
    if (g_bSound)
        s->Play(g_nSoundVolume, 0);
}

// 0x41ca50
// Typing in battle edits the human's speech balloon; Enter sends it (to ChatCommand).
void ChatChar(BYTE ch)
{
    Pen pen;                        // unused
    pen.font = 1;

    char* msg = g_Players[g_nProfile].message;
    short n = 0;
    while (msg[n] != 0)
        n++;
    if (ch == '\b') {
        if (n != 0)
            msg[n - 1] = 0;
    } else if (ch == '\r') {
        ChatCommand(msg);
        if (n != 0)
            msg[0] = 0;
    } else if ((char)ch > 0x1f && (char)ch < 0x7b && n != 0x3f) {
        msg[n] = ch;
        msg[n + 1] = 0;
    }
}

// Buys n more of something for player p by setting the count to 100, the way the store would
// have charged it.
static void Cheat100(BYTE* count, int* spent, int oldCount, int cost)
{
    *count = 100;
    *spent += (100 - oldCount) * cost;
}

// 0x41cb20
// The developers' cheat codes, typed as chat. Every code is tested in turn.
static void ChatCommand(char* s)
{
    if (strcmp(s, "jump8888") == 0) {             // rocket jumps for everyone, nothing else
        g_nEdgeType = 3;
        for (int i = 0; i < 8; i++) {
            BYTE* a = g_Players[i].ammo;
            memset(a, 0, 19);
            a[W_ROCKETJUMP] = 0xff;
        }
    }
    if (strcmp(s, "killme99") == 0)
        g_Players[g_nProfile].state = PS_DYING;
    if (strcmp(s, "shot1111") == 0)
        Debug_LogShot();
    if (strcmp(s, "laser911") == 0)               // every upgrade for everyone
        for (int i = 0; i < 8; i++)
            g_Players[i].upgrades = 0x3f;
    if (strcmp(s, "sbullock") == 0)               // a short fuse ("Speed")
        g_nTurnLength = (g_nTurnLength != 0x200) ? 0x200 : 0xf400;

    Shot* sh = &g_Shots[0];
    if (strcmp(s, "crash666") == 0 && g_nShotsFlying == 1) {
        sh->x = sh->x0 = 0x500;
        sh->z = sh->z0 = 0xa00;
        g_nEdgeType = 2;
        sh->y = sh->y0 = 0x14;
        sh->vx = sh->vx0 = -20;
        sh->vy = sh->vy0 = 0;
        sh->vz = sh->vz0 = 20;
    }
    if (strcmp(s, "music808") == 0)
        g_bMusicOn = !g_bMusicOn;
    if (strcmp(s, "crash777") == 0 && g_nShotsFlying == 1) {
        g_nEdgeType = 3;
        sh->x = sh->x0 = 0x28;
        sh->z = sh->z0 = 4000;
        sh->y = sh->y0 = 0x618;
        sh->vx = sh->vx0 = -1;
        sh->vz = sh->vz0 = 0;
        sh->vy = sh->vy0 = -3;
    }
    if (strcmp(s, "crash888") == 0 && g_nShotsFlying == 1) {  // drop it on player 1
        sh->z = sh->z0 = 4000;
        sh->vx = sh->vx0 = 0;
        sh->x = g_Players[1].x * 20;
        sh->vy = sh->vy0 = 0;
        sh->vz = sh->vz0 = 0;
        sh->y = g_Players[1].y * 20;
        sh->x0 = sh->x;
        sh->y0 = sh->y;
    }

    Player* p = &g_Players[g_nProfile];
    if (strcmp(s, "Hercules") == 0)
        Cheat100(&p->items[5], &p->itemCost, p->items[5], g_Items[5].cost);
    if (strcmp(s, "Superman") == 0)
        // QUIRK: charges for the byte at +0x88 (inside unknown86), not for ammo[18].
        Cheat100(&p->ammo[18], &p->ammoCost, ((BYTE*)p)[0x88], g_Weapons[18].cost);
    if (strcmp(s, "Oddyseus") == 0)
        Cheat100(&p->ammo[9], &p->ammoCost, p->ammo[9], g_Weapons[9].cost);
    if (strcmp(s, "Poseidon") == 0)
        Cheat100(&p->ammo[11], &p->ammoCost, p->ammo[11], g_Weapons[11].cost);
    if (strcmp(s, "ZeusHera") == 0 && (p->upgrades & 4) == 0) {
        // QUIRK: tests upgrade 2 but grants upgrade 4.
        p->upgrades |= 0x10;
        p->flags |= 2;
        p->upgradeCost += g_Upgrades[4].cost;
    }
}
