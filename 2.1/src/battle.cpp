// battle.cpp - WinMain, the main window procedure and the battle screen
// (original 0x4394b0-0x43c76f).
//
// The battle screen is the 3D view of the map (the world container, drawn by render.cpp), the
// toolbar around it, and a panel under the view that slides in one of seven pages: tank info,
// turn order, aiming, and the four supply lists. The pages' own drawing is in panels.cpp.
//
// g_nBattleDirty says what the next frame redraws: 1 view moved, 2 terrain, 4 objects
// (DIRTY_*), 8/4/0x10/0x40/0x80/0x20 parts of the toolbar, 0x100 the panel, 0x200 the fire
// button's cover is moving.

#include <stdio.h>
#include <string.h>
#include "blast.h"
#include "widget.h"
#include "sound.h"

bool    g_bInactive;            // 0x4a0f1c

// 0x4394b0
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow)
{
    MSG msg;
    FanInitProcess();       // FAN: DPI awareness
    g_hInstance = hInstance;
    if (!Startup())
        return 0;
    for (;;) {
        // the game runs from timer, MIDI and network messages; it only sleeps when minimised
        for (;;) {
            if (g_bInactive)
                WaitMessage();
            FanFramePump();     // FAN: evenly paced frames
            if (PeekMessageA(&msg, NULL, 0, 0, PM_REMOVE))
                break;
            FanIdleWait();      // FAN: sleep instead of spinning
        }
        if (msg.message == WM_QUIT)
            break;
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }
    Shutdown();
    return (int)msg.wParam;
}

// 0x439870
LRESULT CALLBACK MainWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    // FAN: window scaling, full screen and hotkeys; mouse positions to 640x480
    LRESULT fanResult;
    if (FanWindowMessage(hWnd, msg, wParam, lParam, &fanResult))
        return fanResult;
    FanMapMouse(msg, &lParam);
    switch (msg) {
    case WM_ACTIVATE:
        if (LOWORD(wParam) != WA_INACTIVE && g_lpDDSPrimary != NULL) {
            HDC hdc = GetDC(NULL);
            SelectPalette(hdc, g_hPalette, FALSE);
            RealizePalette(hdc);
            ReleaseDC(NULL, hdc);
            g_lpDDSPrimary->SetPalette(g_lpDDPalette);
        }
        g_bInactive = HIWORD(wParam) != 0;      // minimised
        return DefWindowProcA(hWnd, WM_ACTIVATE, wParam, lParam);

    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;

    case WM_CLOSE:
        g_lpDD->RestoreDisplayMode();
        DestroyWindow(hWnd);
        return 0;

    case WM_KEYDOWN:
        if (wParam == VK_ESCAPE) {
            // Quit is offered except on the entry screen and in a network game's store
            bool canQuit = g_nScreenMode != SCREEN_ENTRY;
            if (g_nScreenMode == SCREEN_STORE && g_bNetGame)
                canQuit = false;
            ShowOptions(canQuit);
            return 0;
        }
        if (wParam == VK_F1)
            FanF1();            // FAN: the Help dialog (F1Pressed is empty)
        break;

    // posted by the DirectPlay threads
    case WM_NET_LOBBY_SYSTEM:       // 0x508
        NetLobbySystemMessage(wParam, lParam);
        break;
    case WM_NET_LOBBY_MESSAGE:      // 0x509
        NetLobbyMessage(wParam, lParam);
        break;
    case WM_NET_SERVER_SYSTEM:      // 0x50a
        NetServerSystemMessage(wParam, lParam);
        break;
    case WM_NET_SERVER_MESSAGE:     // 0x50b
        NetServerMessage(wParam, lParam);
        break;
    }

    switch (g_nScreenMode) {
    case SCREEN_TITLE:   return TitleWndProc(hWnd, msg, wParam, lParam);
    case SCREEN_ENTRY:   return EntryWndProc(hWnd, msg, wParam, lParam);
    case SCREEN_STORE:   return StoreWndProc(hWnd, msg, wParam, lParam);
    case SCREEN_BATTLE:  return BattleWndProc(hWnd, msg, wParam, lParam);
    case SCREEN_RESULTS: return ResultsWndProc(hWnd, msg, wParam, lParam);
    }
    return DefWindowProcA(hWnd, msg, wParam, lParam);
}

// ---------------------------------------------------------------------------
// The battle screen's surfaces and widgets

bool                 g_bBattleReady;        // 0x4a0f20  the opening is over: the fire button works
bool                 g_bShakeScreen;        // 0x4a0f24  the next frame is presented shaken (shots)
IDirectDrawSurface* g_lpDDSPanel;           // 0x4a0f28  the panel under the view (0x200 x 0x7e)
IDirectDrawSurface*  g_lpDDSToolbar;        // 0x4a0f2c  Art/toolbar.bmp: the frame and its buttons
static IDirectDrawSurface* s_lpDDSWorld;    // 0x4a0f30  the finished view (g_ddsdWorld)
static IDirectDrawSurface* s_lpDDSBackdrop; // 0x4a0f34  Art/back1-4.bmp, by map style
static IDirectDrawSurface* s_lpDDSTerrain;  // 0x4a0f38  backdrop + terrain (g_ddsdTerrain)
static IDirectDrawSurface* s_lpDDSDepth;    // 0x4a0f3c  depth per pixel, locked while shown (g_ddsdDepth)
IDirectDrawSurface*  g_lpDDSSprites;        // 0x4a0f40  Art/sprites.bmp (g_ddsdSprites)
IDirectDrawSurface*  g_lpDDSDamage;         // 0x4a0f44  Art/damage.bmp
IDirectDrawSurface*  g_lpDDSGmain;          // 0x4a0f48  Art/gmain.bmp
IDirectDrawSurface*  g_lpDDSPeace;          // 0x4a0f4c  Art/peace.bmp
IDirectDrawSurface*  g_lpDDSSkull;          // 0x4a0f50  Art/skull.bmp
static int           s_nCoverFrame;         // 0x4a0f5c  0 closed - 4 open
static bool          s_bCoverOpen;          // 0x4a0f60  the fire button is out
static int           s_nDragX, s_nDragY;    // 0x4a0f6c  where a drag of the view started
static int           s_nDragTilt;           // 0x4a0f7c  ... and the tilt and angle then
static int           s_nDragAngle;          // 0x4a0fa0
static int           s_nCoverStart;         // 0x4a0f80  g_nFrame when the cover started moving
static int           s_nNextPage;           // 0x4a0f90  page to show after the current one
int                  g_nPanelMode;          // 0x4a0f94  page shown, 1-7; 8 none
Container*    g_pBattle;                    // 0x4a0fa4  the root container

DDSURFACEDESC        g_ddsdWorld;           // 0x4a0d60
DDSURFACEDESC        g_ddsdDepth;           // 0x4a0dd0
DDSURFACEDESC        g_ddsdTerrain;         // 0x4a0e40
DDSURFACEDESC        g_ddsdSprites;         // 0x4a0eb0

static RECT s_rcView  = { 0, 0, VIEW_W, VIEW_H };   // 0x458860

static const char* s_pszBackdrop[4] = {             // 0x458850
    "Art/back1.bmp", "Art/back2.bmp", "Art/back3.bmp", "Art/back4.bmp"
};

static int s_nWeaponSel = -1;                       // 0x458920  row of the weapon list
int g_nSupplySel[4] = { -1, -1, -1, -1 };    // 0x458928  supply chosen in each list
static int s_nDialDrag = 2;                         // 0x458958  0 angle dial, 1 tilt dial, 2 none

static bool BattlePoll(Container*);         // 0x439d40
static bool WorldPoll(Container*);          // 0x439df0
static bool WorldDown(int x, int y);        // 0x43bdc0
static bool WorldMove(int x, int y);        // 0x43be80
static bool AimDown(int x, int y);          // 0x43bfd0
static bool AimUp(int x, int y);            // 0x43c140
static bool AimMove(int x, int y);          // 0x43c150
static int  WeaponText(int i, char* buf);   // 0x43b730
static int  WeaponSelect(int i);            // 0x43b810
static int  SupplyText(int i, char* buf);   // 0x43b890
static int  SupplySelect(int i);            // 0x43b930
static int  UpgradeText(int i, char* buf);  // 0x43b9f0
static int  TiltSelect(int i);              // 0x43bb30
static int  PowerSelect(int i);             // 0x43bb60
static void SetPage(int page);              // 0x43c280
static void PageShown(Container*);          // 0x43c210
static void PageHidden(Container*);         // 0x43c230
static void SupplyPage1(Button*);           // 0x43c3d0
static void SupplyPage2(Button*);           // 0x43c3e0
static void SupplyPage3(Button*);           // 0x43c3f0
static void SupplyPage4(Button*);           // 0x43c400
static void InfoPage(Button*);              // 0x43c410
static void ArmPage(Button*);             // 0x43c420
static void AimPage(Button*);               // 0x43c430
static void NoPage(Button*);                // 0x43c440
static void MenuClick(Button*);             // 0x43c460
static void FireClick(Button*);             // 0x43c470
static void CoverClick(Button*);            // 0x43c4b0
static bool FanAimKey(WPARAM vk);           // FAN
static bool FanBattleKey(WPARAM vk);        // FAN
static bool FanEnterFires(void);            // FAN
static void AngleLess(Button*);             // 0x43c500
static void AngleMore(Button*);             // 0x43c520
static void TiltLess(Button*);              // 0x43c540
static void TiltMore(Button*);              // 0x43c560
static void PowerLess10(Button*);           // 0x43c580
static void PowerMore10(Button*);           // 0x43c5d0
static void PowerLess1(Button*);            // 0x43c620
static void PowerMore1(Button*);            // 0x43c670
static void MoveCover(void);                // 0x43c6c0

// Static initialisers 0x43a020-0x43bf90, in the original's order
#define TSPR(x, y, w, h) new Sprite(&g_lpDDSToolbar, x, y, w, h)
#define GSPR(x, y, w, h) new Sprite(&g_lpDDSGmain, x, y, w, h)
#define SPR(x, y, w, h)  new Sprite(&g_lpDDSSprites, x, y, w, h)

static Mover* s_pToolbar = new Mover(TSPR(0, 0, 0x280, 0x1e0), 0);                      // 0x4a0f64
static Sprite* s_pCoverFrame[6] = {                                                      // 0x4a0fb0
    SPR(0, 0x50, 0x5c, 0x28), SPR(0, 0x78, 0x5c, 0x28), SPR(0, 0xa0, 0x5c, 0x28),
    SPR(0, 200, 0x5c, 0x28), SPR(0, 0xf0, 0x5c, 0x28), NULL
};
static Mover* s_pCover = new Mover(NULL, 0xf, 0x1b0);                                    // 0x4a0f58
static Mover* s_pTurnArrow = new Mover(GSPR(0x95, 0, 0x28, 0x28), 0xf, 0x1e);            // 0x4a0f88
static Button* s_pToolBtn[12] = {                                                        // 0x4a0fc8
    new Button(TSPR(0xe, 0x9e, 0x22, 0x1f), SupplyPage1),
    new Button(TSPR(0xe, 0xd2, 0x22, 0x1f), SupplyPage2),
    new Button(TSPR(0xe, 0x106, 0x22, 0x1f), SupplyPage3),
    new Button(TSPR(0xe, 0x139, 0x22, 0x20), SupplyPage4),
    new Button(TSPR(0xe, 0x172, 0x2b, 0x31), ArmPage),
    new Button(TSPR(0x41, 0x172, 0x2b, 0x31), AimPage),
    new Button(0xf, 0x1b0, 0x5c, 0x28, CoverClick),                                     // 0x4a0fe0
    new Button(SPR(0, 0, 0x28, 0x28), SPR(0x28, 0, 0x28, 0x28), 0x29, 0x1b0, FireClick), // 0x4a0fe4
    new Button(TSPR(0x73, 0x19, 0x27, 0x27), InfoPage),
    new Button(TSPR(0x73, 0x1b1, 0x27, 0x27), NoPage),
    new Button(TSPR(0x24d, 0x1b1, 0x27, 0x27), HelpClick),         // 2.03: the help dialog (2.01: empty F1Pressed)
    new Button(TSPR(0x24d, 0x19, 0x27, 0x27), MenuClick)
};
#define s_pFireBtn s_pToolBtn[7]
static ImageButton* s_pAimBtn[8] = {                                                     // 0x4a0ff8
    new ImageButton(GSPR(0, 0x24, 0x12, 0x12), 0x48, 5, AngleLess),
    new ImageButton(GSPR(0x12, 0x24, 0x12, 0x12), 0xaa, 5, AngleMore),
    new ImageButton(GSPR(0, 0x12, 0x12, 0x12), 0x131, 5, TiltMore),
    new ImageButton(GSPR(0x12, 0x12, 0x12, 0x12), 0x14f, 0x23, TiltLess),
    new ImageButton(GSPR(0, 0, 0x12, 0x12), 0x1ae, 0x23, PowerLess10),
    new ImageButton(GSPR(0x12, 0, 0x12, 0x12), 0x1c2, 0x23, PowerMore10),
    new ImageButton(GSPR(0, 0, 0x12, 0x12), 0x1ae, 0x37, PowerLess1),
    new ImageButton(GSPR(0x12, 0, 0x12, 0x12), 0x1c2, 0x37, PowerMore1)
};
static ScrollBox* s_pWeaponList = new ScrollBox(0x4b, 0x17, 0x91, 0x61, WeaponText, WeaponSelect); // 0x4a0f9c
static ScrollBox* s_pSupplyList[4] = {                                                   // 0x4a1018
    new ScrollBox(0x50, 0x1e, 0x96, 0x5a, SupplyText, SupplySelect),
    new ScrollBox(0x50, 0x1e, 0x96, 0x5a, SupplyText, SupplySelect),
    new ScrollBox(0x50, 0x1e, 0x96, 0x5a, SupplyText, SupplySelect),
    new ScrollBox(0x50, 0x1e, 0x96, 0x5a, SupplyText, SupplySelect)
};
static ScrollBox* s_pUpgradeList = new ScrollBox(0xd2, 0x1e, 0x96, 0x5a, UpgradeText, NULL);  // 0x4a0f68
static Gauge* s_pTiltGauge = new Gauge(200, 0x1e, 10, 0x5a, TiltSelect, 0x5a);          // 0x4a0f78
static Gauge* s_pPowerGauge = new Gauge(0x17c, 0x1e, 10, 0x5a, PowerSelect, 0x5a);      // 0x4a0f84
static Panel* s_pPanel = new Panel(new Sprite(&g_lpDDSPanel, 0, 0, 0x200, 0x7e), 0x73, 0x15a,
                                   PanelPoll);                                           // 0x4a0f8c
// [0] is the view; [1]-[7] the panel's pages (g_nPanelMode)
static Container* s_pPage[8] = {                                                         // 0x4a1028
    new Container(new Sprite(&s_lpDDSWorld, 6, 0x19, 0x206, 0x1bf), 0x73, 0x19, WorldPoll,
                  WorldDown, NULL, WorldMove),
    new Container(0, 0, 0x200, 0x7e, InfoPoll, InfoDown, NULL, NULL),
    new Container(0, 0, 0x200, 0x7e, ArmPoll),
    new Container(0, 0, 0x200, 0x7e, AimPoll, AimDown, AimUp, AimMove),
    new Container(0, 0, 0x200, 0x7e, SupplyPoll1),
    new Container(0, 0, 0x200, 0x7e, SupplyPoll2),
    new Container(0, 0, 0x200, 0x7e, SupplyPoll3),
    new Container(0, 0, 0x200, 0x7e, SupplyPoll4)
};
static WRect* s_pAngleDial = new WRect{ 0x48, 5, 0x74, 0x74 };      // 0x4a0f74  (0x43bf30)
static WRect* s_pTiltDial = new WRect{ 0x104, 10, 0x50, 0x50 };     // 0x4a0f98  (0x43bf80)

// ---------------------------------------------------------------------------
// Opening and closing

static bool LoadBattle(void);               // 0x439720
static void BuildBattle(void);              // 0x43b4c0

// 0x439540
void ShowBattle(void)
{
    SetScreenMode(SCREEN_BATTLE);
    g_bBattleReady = false;
    LoadBattle();
    BuildBattle();
    FadeOut(800);
    g_nBattleDirty = 0x1ff;
    g_pBattle->Redraw(2);
    PresentScreen();
    FadeIn(800);
    // FAN: a match starts a song if none is playing (MusicContinues=1); the next one follows
    // when it ends (fan.cpp, WM_FAN_MUSICDONE)
    if (g_Fan.musicNext && g_nMusicLevel > 0 && !g_bMusicPlaying)
        PlayRandomMusic();
    SetTimer(g_hWnd, 1, 50, NULL);
    if (g_Turns.count == 0 || g_Turns.count < 0)
        SwitchBattlePlayer(g_pBattle, -1);
    else
        SwitchBattlePlayer(g_pBattle, g_Turns.slot[0]);
}

static void ReleaseSurface(IDirectDrawSurface*& s)
{
    if (s != NULL) {
        s->Release();
        s = NULL;
    }
}

// 0x4395f0
void StopBattle(void)
{
    KillTimer(g_hWnd, 1);
    if (s_lpDDSDepth != NULL) {
        DDSURFACEDESC dd = g_ddsdDepth;
        s_lpDDSDepth->Unlock(dd.lpSurface);
        s_lpDDSDepth->Release();
        s_lpDDSDepth = NULL;
    }
    ReleaseSurface(s_lpDDSBackdrop);
    ReleaseSurface(s_lpDDSTerrain);
    ReleaseSurface(s_lpDDSWorld);
    ReleaseSurface(g_lpDDSPanel);
    ReleaseSurface(g_lpDDSPeace);
    ReleaseSurface(g_lpDDSSkull);
    ReleaseSurface(g_lpDDSToolbar);
    ReleaseSurface(g_lpDDSSprites);
    ReleaseSurface(g_lpDDSDamage);
    ReleaseSurface(g_lpDDSGmain);
}

// 0x439720  the depth view stays locked while the battle is shown: the renderer and the shots
// use it directly.
static bool LoadBattle(void)
{
    CreateOffscreen(&s_lpDDSDepth, VIEW_W, VIEW_H);
    if (LockRect(s_lpDDSDepth, &g_ddsdDepth, s_rcView) != DD_OK)
        return false;
    CreateOffscreen(&s_lpDDSBackdrop, VIEW_W, VIEW_H);
    s_lpDDSBackdrop = LoadBitmapInto(s_pszBackdrop[g_Round.mapStyle], s_lpDDSBackdrop);
    FanFilterArt(s_lpDDSBackdrop);      // FAN: ArtFilter
    CreateOffscreen(&s_lpDDSTerrain, VIEW_W, VIEW_H);
    CreateOffscreen(&s_lpDDSWorld, VIEW_W, VIEW_H);
    CreateOffscreen(&g_lpDDSPanel, 0x200, 0x7e);
    g_lpDDSSprites = LoadBitmapFile("Art/sprites.bmp");
    g_lpDDSToolbar = LoadBitmapFile("Art/toolbar.bmp");
    g_lpDDSDamage = LoadBitmapFile("Art/damage.bmp");
    g_lpDDSGmain = LoadBitmapIdentity("Art/gmain.bmp", 1);
    g_lpDDSPeace = LoadBitmapFile("Art/peace.bmp");
    g_lpDDSSkull = LoadBitmapIdentity("Art/skull.bmp", 1);
    return true;
}
// 0x439a80
LRESULT CALLBACK BattleWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    POINT pt;
    switch (msg) {
    case WM_SETCURSOR:
        // arrow over the toolbar and the panel, the scan cursor over a tank, else drag arrows
        FanCursorPos(&pt, false);      // FAN: game coordinates
        if (g_pBattle->Contains(pt.x, pt.y)) {
            SetCursor(g_hCurArrow);
            return 0;
        }
        if (!InView(pt.x, pt.y)) {
            SetCursor(g_hCurArrow);
            return 0;
        }
        if (PickObject(pt.x, pt.y) == NULL) {
            SetCursor(g_hCurDrag);
            return 0;
        }
        SetCursor(g_hCurScan);
        return 0;
    case WM_PAINT:
        ValidateRect(hWnd, NULL);
        return 0;
    case WM_TIMER:
        if (wParam == 1)
            BattleFrame();
        return 0;
    case WM_CHAR:
        if (wParam == '\r' && FanEnterFires()) {   // FAN: Enter with no taunt typed
            BattleFrame();
            return 0;
        }
        QuipKey((char)wParam);
        return 0;
    case WM_KEYDOWN:                                // FAN
        if (FanAimKey(wParam) || FanBattleKey(wParam))
            BattleFrame();
        return 0;
    case WM_BD_QUITGAME:
        NetLeaveGame();
        StopBattle();
        ShowEntryScreen();
        return 0;
    case WM_MOUSEMOVE:
        if (!(wParam & MK_LBUTTON))
            return 0;
        g_pBattle->MouseMove(LOWORD(lParam), HIWORD(lParam));
        BattleFrame();
        return 0;
    case WM_LBUTTONDOWN:
        // now and then a click starts a new song, if none is playing
        if (!g_bMusicPlaying && (bd_rand() & 0x1f) == 0)
            PlayRandomMusic();
        g_pBattle->LButtonDown(LOWORD(lParam), HIWORD(lParam));
        BattleFrame();
        return 0;
    case WM_LBUTTONUP:
        g_pBattle->LButtonUp(LOWORD(lParam), HIWORD(lParam));
        BattleFrame();
        return 0;
    case WM_BD_RESULTS:
        // the round is decided; waits for the battle to settle first
        if (BannerShowing()) {
            BattleFrame();
            PostMessageA(hWnd, WM_BD_RESULTS, 0, 0);
            return 0;
        }
        StopBattle();
        ScoreRound();
        StartRound();
        ShowResults();
        return 0;
    case WM_BD_CRITICAL:
        ShowCriticalDamage(HIWORD(wParam), LOWORD(wParam), HIWORD(lParam), LOWORD(lParam));
        return 0;
    }
    return DefWindowProcA(hWnd, msg, wParam, lParam);
}

// ---------------------------------------------------------------------------
// Drawing

// 0x439d40  the toolbar's parts
static bool BattlePoll(Container*)
{
    if (g_lpDDSToolbar == NULL)
        return false;
    if (g_nBattleDirty & 0x08) DrawStatBars(g_lpDDSToolbar);
    if (g_nBattleDirty & 0x04) DrawDamageIcons(g_lpDDSToolbar);
    if (g_nBattleDirty & 0x10) DrawTurnBar(g_lpDDSToolbar);
    if (g_nBattleDirty & 0x40) DrawTurnTimer(g_lpDDSToolbar);
    if (g_nBattleDirty & 0x80) DrawRadGauge(g_lpDDSToolbar);
    if (g_nBattleDirty & 0x20) DrawStatus(g_lpDDSToolbar);
    int moving = g_nBattleDirty & 0x200;
    g_nBattleDirty &= 0x307;
    if (moving)
        MoveCover();
    return true;
}

// 0x439df0  the view: backdrop + terrain when the view moved (1) or the ground changed (2),
// then the shots, the objects and the GDI pass (speech, lines) when anything changed (4).
static bool WorldPoll(Container*)
{
    if (s_lpDDSWorld == NULL)
        return false;
    if ((g_nBattleDirty & 7) == 0)
        return false;
    if (g_nBattleDirty & 1)
        SetupView();
    if (g_nBattleDirty & 3) {
        s_lpDDSTerrain->Blt(&s_rcView, s_lpDDSBackdrop, &s_rcView, DDBLT_WAIT, NULL);
        LockRect(s_lpDDSTerrain, &g_ddsdTerrain, s_rcView);
        LockSurface(g_lpDDSSprites, &g_ddsdSprites);
        DrawTerrain();
        DDSURFACEDESC dd = g_ddsdTerrain;
        s_lpDDSTerrain->Unlock(dd.lpSurface);
        dd = g_ddsdSprites;
        g_lpDDSSprites->Unlock(dd.lpSurface);
    }
    if (g_nBattleDirty & 7) {
        s_lpDDSWorld->Blt(&s_rcView, s_lpDDSTerrain, &s_rcView, DDBLT_WAIT, NULL);
        LockRect(s_lpDDSWorld, &g_ddsdWorld, s_rcView);
        LockSurface(g_lpDDSSprites, &g_ddsdSprites);
        DrawShots();
        DrawObjects();
        DDSURFACEDESC dd = g_ddsdWorld;
        s_lpDDSWorld->Unlock(dd.lpSurface);
        dd = g_ddsdSprites;
        g_lpDDSSprites->Unlock(dd.lpSurface);
        HDC hdc;
        s_lpDDSWorld->GetDC(&hdc);
        DrawSpeech(hdc);
        DrawObjectLines(hdc);
        s_lpDDSWorld->ReleaseDC(hdc);
    }
    g_nBattleDirty &= 0x3f8;
    return true;
}

// ---------------------------------------------------------------------------
// The screen

// 0x43b4c0  made the first time; later battles reset it
static void BuildBattle(void)
{
    if (g_pBattle != NULL) {
        g_pBattle->Reset();
        g_pScreen = g_pBattle;
        return;
    }
    g_pBattle = new Container(&g_lpDDSBack, 0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, BattlePoll);
    g_pScreen = g_pBattle;
    g_pBattle->AddChild(s_pPage[0]);
    g_pBattle->AddChild(s_pToolbar);
    for (int i = 0; i < 12; i++)
        g_pBattle->AddChild(s_pToolBtn[i]);
    // the fire button fires on the press, and waits under its cover
    if ((s_pFireBtn->flags & BUTTON_ONDOWN) != BUTTON_ONDOWN)
        s_pFireBtn->flags ^= BUTTON_ONDOWN;
    g_pBattle->children.Remove(s_pFireBtn);
    if (g_pBattle->capture == s_pFireBtn)
        g_pBattle->capture = NULL;
    g_pBattle->AddChild(s_pCover);
    s_nCoverFrame = 0;
    s_pCover->sprite = s_pCoverFrame[0];
    s_bCoverOpen = false;

    s_pPage[0]->AddChild(s_pPanel);
    s_pPanel->state = 0;
    s_pPanel->target = &s_lpDDSWorld;
    for (int i = 1; i < 8; i++) {
        s_pPanel->AddChild(s_pPage[i]);
        s_pPage[i]->state = 0;
    }
    s_nNextPage = 8;
    g_nPanelMode = 8;

    s_pPage[2]->AddChild(s_pWeaponList);
    s_pPage[2]->AddChild(s_pTurnArrow);
    s_pPage[3]->AddChild(s_pTiltGauge);
    s_pTiltGauge->brush = g_hbrCyan;
    s_pPage[3]->AddChild(s_pPowerGauge);
    s_pPowerGauge->brush = g_hbrCyan;
    for (int i = 0; i < 8; i++)
        s_pPage[3]->AddChild(s_pAimBtn[i]);
    for (int i = 0; i < 4; i++)
        s_pPage[4 + i]->AddChild(s_pSupplyList[i]);
    s_pPage[1]->AddChild(s_pUpgradeList);
}

// ---------------------------------------------------------------------------
// The lists of the panel pages

// 0x43b730  "[n]Name", "=[n]Name" for the weapon armed, "[**]Name" for an unlimited one
static int WeaponText(int i, char* buf)
{
    Tank* t = GetTank(g_nLocalTank);
    int armed = t->aim->_14;
    int k, n = 0;
    for (k = 0; k < NUM_WEAPONS; k++)
        if (t->loadout->weapons[k] != 0) {
            if (n == i)
                break;
            n++;
        }
    if (i < 0 || buf == NULL)
        return n;
    if (k == NUM_WEAPONS)
        return -1;
    Weapon* w = g_pWeapon[k];
    sprintf(buf, k == armed ? "=[" : "[");
    int count = t->loadout->weapons[k];
#ifdef BD_ORIGINAL
    if (count < 0)
        sprintf(buf, "%s**]", buf);
    else
        sprintf(buf, "%s%d]", buf, count);
    sprintf(buf, "%s%s", buf, w->name);
#else
    // WIN11: the original prints buf into itself, which the modern CRT does not promise to do
    if (count < 0)
        strcat(buf, "**]");
    else
        sprintf(buf + strlen(buf), "%d]", count);
    strcat(buf, w->name);
#endif
    return i;
}

// 0x43b810  a click on the row already chosen arms that weapon
static int WeaponSelect(int i)
{
    if (i < 0)
        return s_nWeaponSel;
    Tank* t = GetTank(g_nLocalTank);
    int k, n = 0;
    for (k = 0; k < NUM_WEAPONS; k++)
        if (t->loadout->weapons[k] != 0) {
            if (n == i)
                break;
            n++;
        }
    if (k != t->aim->_14 && s_nWeaponSel == n) {
        t->aim->_14 = k;
        g_sndUI[7]->Play(g_nSoundLevel, false);
    }
    s_nWeaponSel = n;
    return i;
}

// 0x43b890  "[n]Name" for the supplies of the page's kind (pages 4-7: armour, coils, chips,
// coolant).
// QUIRK: the loop runs over 51 entries (NUM_WEAPONS), past the 20 supplies into the upgrade
// table; no upgrade's cost (read as the kind) is 0-3, so the extra entries never show. This
// loop stops at NUM_SUPPLIES.
static int SupplyText(int i, char* buf)
{
    Tank* t = GetTank(g_nLocalTank);
    int k, n = 0;
    for (k = 0; k < NUM_SUPPLIES; k++)
        if (t->loadout->supplies[k] > 0 && g_pSupply[k]->kind == g_nPanelMode - 4) {
            if (n == i)
                break;
            n++;
        }
    if (i < 0 || buf == NULL)
        return n;
    if (k == NUM_SUPPLIES)
        return -1;
    sprintf(buf, "[%d]%s", t->loadout->supplies[k], g_pSupply[k]->name);
    return i;
}

// 0x43b930  a click on the supply already chosen uses it
// QUIRK: selFn(-1) returns the chosen supply's table index, not a row, once it is used up
// (and the same 51-entry loop as SupplyText).
static int SupplySelect(int i)
{
    int kind = g_nPanelMode - 4;
    Tank* t = GetTank(g_nLocalTank);
    int k, n = 0;
    for (k = 0; k < NUM_SUPPLIES; k++)
        if (t->loadout->supplies[k] != 0 && g_pSupply[k]->kind == kind) {
            if (i < 0 && k == g_nSupplySel[kind])
                return n;
            if (n == i)
                goto found;
            n++;
        }
    if (n == i)
        goto found;
    if (n == 0)
        g_nSupplySel[kind] = -1;
    return g_nSupplySel[kind];
found:
    if (g_nSupplySel[kind] == k)
        NetUseSupply(g_nLocalTank, k);
    g_nSupplySel[kind] = k;
    return i;
}

// 0x43b9f0  the devices of the tank in the info page: all of them for your own tank, else
// those your scanners (devices 25-27) can see.
// QUIRK: the end test compares with 20, not NUM_UPGRADES; the list never asks past its end.
static int UpgradeText(int i, char* buf)
{
    Tank* t = GetTank(g_nInfoTank);
    if (t == NULL)
        return -1;
    BYTE mask;
    int level;
    if (g_nLocalTank == g_nInfoTank) {
        mask = 7;
        level = 0;
    } else {
        Loadout* l = GetTank(g_nLocalTank)->loadout;
        mask = (BYTE)((l->upgrades[25] != 0) + ((l->upgrades[26] != 0) ? 2 : 0) +
                      ((l->upgrades[27] != 0) ? 4 : 0));
        level = (BYTE)g_nScanLevel;
    }
    int k, n = 0;
    for (k = 0; k < NUM_UPGRADES; k++)
        if (t->loadout->upgrades[k] != 0 && g_pUpgrade[k]->Allowed(mask, level)) {
            if (n == i)
                break;
            n++;
        }
    if (i < 0 || buf == NULL)
        return n;
    if (k == 20)
        return -1;
    sprintf(buf, " %s", g_pUpgrade[k]->name);
    return i;
}

// 0x43bb30
static int TiltSelect(int i)
{
    Tank* t = GetTank(g_nLocalTank);
    if (i < 0)
        return t->aim->tilt;
    if (i < 0x5b)
        t->aim->tilt = i;
    return i;
}

// 0x43bb60
static int PowerSelect(int i)
{
    Tank* t = GetTank(g_nLocalTank);
    if (i < 0)
        return t->aim->power;
    t->aim->SetPower((t->loadout->Stat(0) + 1) * 90 / (t->loadout->cap[0] + 1), i);
    return i;
}

// ---------------------------------------------------------------------------
// The view

// 0x43bbc0  the tank or decoy under a window point; frames it in g_rcSelect
Object* PickObject(int x, int y)
{
    int up = g_nTilt / 35;
    g_rcSelect.right = -1;
    for (int i = 0; i < NUM_OBJECTS; i++) {
        Object* o = GetObject(i);
        if (o == NULL)
            continue;
        if (!o->HitTest(x - 0x6d, (2 - up) * 3 + y))
            continue;
        if (o->Type() != OT_TANK || (((Tank*)o)->flags & TANK_ALIVE)) {
            g_rcSelect.left = o->ScreenX() - 9;
            g_rcSelect.right = o->ScreenX() + 10;
            g_rcSelect.top = o->ScreenY() + (g_nTilt / 35 + 3) * -3;
            g_rcSelect.bottom = g_rcSelect.top + 0x13;
            return o;
        }
    }
    return NULL;
}

// 0x43bd30  is a window point on the map's diamond (and above the panel when one is shown)?
bool InView(int x, int y)
{
    if (x < 0x73 || x > 0x273 || y < 0x19 || y > 0x1d8)
        return false;
    if (g_nPanelMode != 8 && y > 0x159)
        return false;
    int d = x < 0x174 ? 0x173 - x : x - 0x173;
    if (y < 0xf9)
        return d + (0xf8 - y) < 400;
    return d - 0xf9 + y < 400;
}

// 0x43bdc0  a click on a tank shows it in the info page; elsewhere it starts dragging the view
// QUIRK: the point is moved by 0x78, though the view is at x 0x73.
static bool WorldDown(int x, int y)
{
    if (!InView(x + 0x78, y + 0x19))
        return false;
    Object* o = PickObject(x + 0x78, y + 0x19);
    if (o == NULL || (o->Type() != OT_TANK && o->Type() != OT_DECOY)) {
        s_nDragX = x;
        s_nDragY = y;
        s_nDragAngle = g_nViewAngle;
        s_nDragTilt = g_nTilt;
        return true;
    }
    if (o->Type() == OT_TANK)
        g_nInfoTank = o->index;
    else
        g_nInfoTank = ((Decoy*)o)->owner;
    if (g_nPanelMode == 1) {
        g_nBattleDirty |= 0x100;
        return false;
    }
    SetPage(1);
    return false;
}

// 0x43be80  dragging: up and down tilts, left and right turns
static bool WorldMove(int x, int y)
{
    int tilt = (s_nDragY - y) / 3 + s_nDragTilt;
    if (tilt < 0)
        tilt = 0;
    if (tilt > 90)
        tilt = 90;
    SetTilt(tilt);
    int angle = (s_nDragX - x) / 3 + s_nDragAngle;
    if (angle < 0)
        angle += ((359u - angle) / 360) * 360;
    SetViewAngle(angle);
    if (g_nPanelMode == 3)
        g_nBattleDirty |= 0x100;
    g_nBattleDirty |= 5;
    return true;
}

// ---------------------------------------------------------------------------
// The aim page's dials

// 0x43c320  the angle (0-359, clockwise from up) of the direction (x, y), from the tangent table
int Angle(int x, int y)
{
    if (x == 0)
        return y < 0 ? 180 : 0;
    if (y == 0)
        return x < 0 ? 270 : 90;
    int a;
    if (x < 1)
        a = y < 1 ? 180 : 270;
    else
        a = y < 1 ? 90 : 0;
    int tan = (x << 10) / y;
    int best = g_nTan[a] - tan;
    if (best < 0)
        best = -best;
    for (int i = a + 1; i <= a + 90; i++) {
        int d = g_nTan[i] - tan;
        if (d < 0)
            d = -d;
        if (d < best) {
            a = i;
            best = d;
        }
    }
    return a;
}

static bool InRect(const WRect* r, int x, int y)
{
    return !(x < r->x || y < r->y || r->w + r->x <= x || r->h + r->y <= y);
}

// 0x43bfd0
static bool AimDown(int x, int y)
{
    if (InRect(s_pAngleDial, x, y)) {
        x -= 0x82;
        if (x * x + (y - 0x3f) * (y - 0x3f) < 0xd25) {
            s_nDialDrag = 0;
            Tank* t = GetTank(g_nLocalTank);
            int a = (Angle(x, 0x3f - y) - g_nViewAngle + 360) % 360;
            if (a < 0 || a > 359)
                return true;
            t->aim->angle = a;
            return true;
        }
    } else if (InRect(s_pTiltDial, x, y)) {
        x -= 0x104;
        if (x * x + (y - 0x5a) * (y - 0x5a) < 0x1901) {
            s_nDialDrag = 1;
            Tank* t = GetTank(g_nLocalTank);
            int a = Angle(0x5a - y, x);
            if (a < 0)
                return true;
            if (a < 0x5b)
                t->aim->tilt = a;
            return true;
        }
    } else {
        s_nDialDrag = 2;
    }
    return false;
}

// 0x43c140
static bool AimUp(int, int)
{
    s_nDialDrag = 2;
    return false;
}

// 0x43c150
static bool AimMove(int x, int y)
{
    if (s_nDialDrag == 0) {
        Tank* t = GetTank(g_nLocalTank);
        int a = (Angle(x - 0x82, 0x3f - y) - g_nViewAngle + 360) % 360;
        if (a >= 0 && a < 360) {
            t->aim->angle = a;
            return true;
        }
    } else {
        if (s_nDialDrag != 1)
            return false;
        Tank* t = GetTank(g_nLocalTank);
        int a = Angle(0x5a - y, x - 0x104);
        if (a >= 0 && a < 0x5b)
            t->aim->tilt = a;
    }
    return true;
}

// ---------------------------------------------------------------------------
// Changing pages: the panel fades out, the page changes, the panel fades in

// 0x43c210
static void PageShown(Container*)
{
    if (s_nNextPage != g_nPanelMode)
        s_pPanel->StartShowHide(PageHidden);
}

// 0x43c230
static void PageHidden(Container*)
{
    s_pPage[g_nPanelMode]->state = 0;
    g_nPanelMode = s_nNextPage;
    if (g_nPanelMode != 8) {
        s_pPage[g_nPanelMode]->state = 1;
        s_pPanel->StartShowHide(PageShown);
    }
}

// 0x43c280  the button of the page shown closes it
static void SetPage(int page)
{
    int st = s_pPanel->state;
    if (st == 2 || st == 3) {
        s_nNextPage = page;
    } else if (st == 1) {
        if (s_nNextPage == page)
            page = 8;
        s_nNextPage = page;
        s_pPanel->StartShowHide(PageHidden);
    } else if (st == 0 && page != 8) {
        s_nNextPage = page;
        g_nPanelMode = page;
        s_pPage[page]->state = 1;
        s_pPanel->StartShowHide(PageShown);
    }
}

// ---------------------------------------------------------------------------
// Buttons

static void SupplyPage1(Button*) { SetPage(4); }           // 0x43c3d0
static void SupplyPage2(Button*) { SetPage(5); }           // 0x43c3e0
static void SupplyPage3(Button*) { SetPage(6); }           // 0x43c3f0
static void SupplyPage4(Button*) { SetPage(7); }           // 0x43c400
static void InfoPage(Button*)    { SetPage(1); }           // 0x43c410
static void ArmPage(Button*)   { SetPage(2); }           // 0x43c420
static void AimPage(Button*)     { SetPage(3); }           // 0x43c430
static void NoPage(Button*)      { SetPage(8); }           // 0x43c440
static void MenuClick(Button*)   { ShowOptions(true); }    // 0x43c460

// 0x43c470
static void FireClick(Button*)
{
    if (g_bBattleReady && g_nPhase == 0) {
        Tank* t = ActiveTankPtr();
        if (t->IsLocal()) {
            t->StartTurn();
            g_nPhase = 1;
        }
    }
}

// 0x43c4b0  the cover opens (or closes) over the fire button
static void CoverClick(Button*)
{
    PlayClick();
    g_pBattle->children.Remove(s_pFireBtn);
    if (g_pBattle->capture == s_pFireBtn)
        g_pBattle->capture = NULL;
    s_nCoverStart = g_nFrame;
    g_nBattleDirty |= 0x200;
}

static void AngleLess(Button*) { GetTank(g_nLocalTank)->aim->AddAngle(-1); }  // 0x43c500
static void AngleMore(Button*) { GetTank(g_nLocalTank)->aim->AddAngle(1); }   // 0x43c520
static void TiltLess(Button*)  { GetTank(g_nLocalTank)->aim->AddTilt(-1); }   // 0x43c540
static void TiltMore(Button*)  { GetTank(g_nLocalTank)->aim->AddTilt(1); }    // 0x43c560

static void AddPower(int n)     // inline in each of the four
{
    Tank* t = GetTank(g_nLocalTank);
    Aim* a = t->aim;
    int power = a->power + n;
    a->SetPower((t->loadout->Stat(0) + 1) * 90 / (t->loadout->cap[0] + 1), power);
}
static void PowerLess10(Button*) { AddPower(-10); }        // 0x43c580
static void PowerMore10(Button*) { AddPower(10); }         // 0x43c5d0
static void PowerLess1(Button*)  { AddPower(-1); }         // 0x43c620
static void PowerMore1(Button*)  { AddPower(1); }          // 0x43c670

// FAN: aiming from the keyboard, as the aim page's arrow buttons do: Left/Right the bearing,
// Up/Down the elevation, Page Up/Page Down the charge; with Shift ten at a time.
// FAN: Enter is the FIRE button when no taunt is being typed: the first press opens the cover,
// the second fires, as with the mouse. With a taunt typed, Enter sends it, as in 2.04 (and
// checks it for a cheat code). An Enter with nothing typed sent an empty taunt in 2.04.
static bool FanEnterFires(void)
{
    if (g_nFanDialogs > 0 || g_pBattle->HasModalChild())
        return false;
    Tank* t = GetTank(g_nLocalTank);
    if (t != NULL && t->quipState == QUIP_TYPING && t->quip[0] != '\0')
        return false;
    if (!s_bCoverOpen) {
        if (s_nCoverFrame == 0)             // not already opening
            CoverClick(NULL);
    } else {
        PlayClick();
        FireClick(NULL);
    }
    return true;
}

// FAN: the toolbar from the keyboard. Letters, digits and Space type a taunt (and the cheat
// codes), so these are keys the typing ignores: Tab between the ARM and AIM pages, F4 closes
// the page, F6 the scan page. Enter fires (FanEnterFires).
static bool FanBattleKey(WPARAM vk)
{
    if (g_nFanDialogs > 0 || g_pBattle->HasModalChild())
        return false;
    switch (vk) {
    case VK_TAB:
        PlayClick();
        SetPage(g_nPanelMode == 2 ? 3 : 2);
        return true;
    case VK_F4:
        PlayClick();
        SetPage(8);
        return true;
    case VK_F6:
        PlayClick();
        SetPage(1);
        return true;
    }
    return false;
}

static bool FanAimKey(WPARAM vk)
{
    if (g_nFanDialogs > 0)
        return false;
    Tank* t = GetTank(g_nLocalTank);
    if (t == NULL || t->aim == NULL || t->loadout == NULL)
        return false;
    int n = GetKeyState(VK_SHIFT) < 0 ? 10 : 1;
    switch (vk) {
    case VK_LEFT:  t->aim->AddAngle(-n); break;
    case VK_RIGHT: t->aim->AddAngle(n);  break;
    case VK_DOWN:  t->aim->AddTilt(-n);  break;
    case VK_UP:    t->aim->AddTilt(n);   break;
    case VK_NEXT:  AddPower(-n);         break;
    case VK_PRIOR: AddPower(n);          break;
    default:       return false;
    }
    g_nBattleDirty |= 0x100;
    return true;
}

// FAN: the mouse wheel over the aim page's dials turns them: the bearing dial, the elevation
// dial, and the charge gauge and its buttons on the right. A notch is one step, ten with
// Shift; wheel up turns clockwise, raises and charges. (x, y): game coordinates, unflipped.
// Elsewhere (the arm and supply lists) the general wheel code scrolls the list.
// FAN: between the game's 50 ms ticks.
// SmoothBattle=1, while shots fly or a shaken frame is due: the battle's own frame, as a
// mouse move in a drag already ran it. The game steps by the clock (g_nFrame), so extra frames
// only draw, the shells between their steps (FanShotDrawPos). A shaken frame is held for a
// tick, as at 20 frames a second, instead of one refresh.
// While the panel slides in or out (an 800 ms animation): a frame without stepping the game,
// as BattleFrame does under a dialog.
void FanDrawBanner(void);   // panels.cpp
bool FanBattleInterFrame(void)
{
    static DWORD s_dwShakeHold;
    if (g_pBattle == NULL || g_pScreen != g_pBattle)
        return false;
    if (!g_bNetGame && g_pBattle->HasModalChild())
        return false;
    DWORD now = FanBattleClock();
    if ((int)(s_dwShakeHold - now) > 0)
        return false;                           // keep the shaken frame up
    if (g_Fan.smoothBattle && (g_nShots > 0 || g_bShakeScreen)) {
        bool shake = g_bShakeScreen;
        BattleFrame();
        if (shake)
            s_dwShakeHold = now + 50;
        return true;
    }
    if (g_bShakeScreen || (s_pPanel->state != 2 && s_pPanel->state != 3))
        return false;
    g_nBattleDirty |= 0x4c;                     // the view under the panel, as BattleFrame
    g_pBattle->Redraw(2);
    FanDrawBanner();
    PresentScreen();
    return true;
}

bool FanBattleWheel(int x, int y, int notches)
{
    if (g_nPanelMode != 3 || s_pPanel->state != 1)
        return false;
    int px = x - s_pPanel->x, py = y - s_pPanel->y;
    if (px < 0 || py < 0 || px >= 0x200 || py >= 0x7e)
        return false;
    Tank* t = GetTank(g_nLocalTank);
    if (t == NULL || t->aim == NULL || t->loadout == NULL)
        return false;
    int n = notches * (GetKeyState(VK_SHIFT) < 0 ? 10 : 1);
    if (InRect(s_pAngleDial, px, py))
        t->aim->AddAngle(n);
    else if (InRect(s_pTiltDial, px, py))
        t->aim->AddTilt(n);
    else if (px >= 0x168)
        AddPower(n);
    else
        return false;
    g_nBattleDirty |= 0x100;
    return true;
}

// 0x43c6c0  one frame of the cover; when it is open the fire button goes on top
static void MoveCover(void)
{
    int n = g_nFrame - s_nCoverStart;
    if (!s_bCoverOpen) {
        if (n <= s_nCoverFrame)
            return;
        s_nCoverFrame = n;
        if (n > 3) {
            g_nBattleDirty &= 0x1ff;
            s_nCoverFrame = 4;
            g_pBattle->AddChild(s_pFireBtn);
            s_bCoverOpen = true;
        }
    } else {
        n = 4 - n;
        if (s_nCoverFrame <= n)
            return;
        s_nCoverFrame = n;
        if (n < 1) {
            s_nCoverFrame = 0;
            g_nBattleDirty &= 0x1ff;
            s_bCoverOpen = false;
        }
    }
    s_pCover->sprite = s_pCoverFrame[s_nCoverFrame];
}
