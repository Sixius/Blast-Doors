// battle.h - the battle screen and its panels (original 0x42f7b0-0x43c57f).

#ifndef BATTLE_H
#define BATTLE_H

struct Tank;

// Whose turn is next (0x49e970, 0x58 bytes; made by entry.cpp's static initialiser 0x4200d0).
// Entries 0-7 are tanks; 8-13 are events that take a turn of their own.
enum {
    TURN_DUST_STORM = 8, TURN_ACID_RAIN, TURN_EARTHQUAKE, TURN_DEVELOPMENT, TURN_TAXES,
    TURN_REPORTERS
};
#define TURN_SLOTS 20
struct TurnQueue {
    int slot[TURN_SLOTS];           // +0x00  slot[0] has the turn
    int count;                      // +0x50
    int turn;                       // +0x54  turns played this round, from 1

    TurnQueue() { Reset(); }
    void Reset(void);                                           // 0x4375b0
    void Remove(int who);                                       // 0x4375c0
    void MoveTo(int who, int pos);                              // 0x4375e0
    void Next(void);                                            // 0x437610
    const char* NameAt(int i);                                  // 0x437660
    int  ColorAt(int i);                                        // 0x4376a0
    int  LastTank(void);                                        // 0x4376d0  8 if none
    void RemoveAt(int i);                                       // 0x437700
    bool InsertAt(int i);                                       // 0x437740  makes room at i
    int  Find(int who);                                         // 0x437780  -1 if not queued
};
extern TurnQueue g_Turns;           // 0x49e970
extern const char* g_pszTurnEvent[6];   // 0x457c98  "Dust Storm" ... "Reporters"

int     Angle(int x, int y);                                    // 0x43c140  0-359 clockwise from up (battle.cpp)
int     ActiveTank(void);                                       // 0x4377b0  -1 between turns
Tank*   ActiveTankPtr(void);                                    // 0x4377d0
void    QueueSolo(void);                                        // 0x4377e0
void    QueueHotSeat(void);                                     // 0x437890
void    QueueNetPlayer(int slot);                               // 0x4378d0

// battle.cpp
class Container;
struct Object;
extern bool  g_bBattleReady;        // 0x4a0850  the opening is over: the fire button works
extern bool  g_bShakeScreen;        // 0x4a0854  the next frame is presented shaken (shots)
extern IDirectDrawSurface* g_lpDDSPanel;    // 0x4a0858  the panel under the view (0x200 x 0x7e)
extern Container* g_pBattle;        // 0x4a08d4  the root container
extern int   g_nSupplySel[4];       // 0x458278  supply chosen in each stat page's list, -1 none
extern int   g_nPanelMode;          // 0x4a08c4  page under the view, 1-7; 8 none
extern IDirectDrawSurface* g_lpDDSToolbar;  // 0x4a085c
extern IDirectDrawSurface* g_lpDDSSprites;  // 0x4a0870
extern IDirectDrawSurface* g_lpDDSDamage;   // 0x4a0874
extern IDirectDrawSurface* g_lpDDSGmain;    // 0x4a0878
extern IDirectDrawSurface* g_lpDDSPeace;    // 0x4a087c
extern IDirectDrawSurface* g_lpDDSSkull;    // 0x4a0880
extern DDSURFACEDESC g_ddsdWorld;   // 0x4a0690  the frame
extern DDSURFACEDESC g_ddsdDepth;   // 0x4a0700  depth per pixel
extern DDSURFACEDESC g_ddsdTerrain; // 0x4a0770  the terrain
extern DDSURFACEDESC g_ddsdSprites; // 0x4a07e0  Art/sprites.bmp
void    ShowBattle(void);                                       // 0x439360
void    StopBattle(void);                                       // 0x439410
LRESULT CALLBACK BattleWndProc(HWND, UINT, WPARAM, LPARAM);     // 0x4398a0
Object* PickObject(int x, int y);                               // 0x43b9e0
bool    InView(int x, int y);                                   // 0x43bb50

// panels.cpp
extern int   g_nInfoTank;           // 0x457908  the tank the scan page shows, -1 none
extern int   g_nScanLevel;          // 0x4a05b4  its scan error (x3 = the percentage shown)
extern int   g_nFrame;              // 0x4a060c  GetTickCount() / 60 (animations)
extern DWORD g_dwTurnStart;         // 0x4a0608  GetTickCount() at the start of the turn
extern int   g_nPhase;              // 0x4a0610  battle frame state
extern bool  g_bNewRound;           // 0x458198  first frame of a round
extern DWORD g_dwTurnTime;          // 0x457d48  ms a human has for a turn
bool    PanelPoll(Container*);                                  // 0x435590
bool    InfoDown(int x, int y);                                 // 0x435850
bool    InfoPoll(Container*);                                   // 0x4358e0
bool    ArmPoll(Container*);                                    // 0x4361d0
bool    AimPoll(Container*);                                    // 0x436370
bool    SupplyPoll1(Container*);                                // 0x436e80
bool    SupplyPoll2(Container*);                                // 0x436e90
bool    SupplyPoll3(Container*);                                // 0x436ea0
bool    SupplyPoll4(Container*);                                // 0x436eb0
void    BattleFrame(void);                                      // 0x437a30
void    EndTurn(void);                                          // 0x437c90  phase 3: the next turn or the results
void    DrawDamageIcons(IDirectDrawSurface* s);                 // 0x438350
void    ShowFireError(void);                                    // 0x438530
void    DrawStatBars(IDirectDrawSurface* s);                    // 0x438550
void    DrawTurnBar(IDirectDrawSurface* s);                     // 0x438760
void    DrawTurnTimer(IDirectDrawSurface* s);                   // 0x438a70
void    DrawRadGauge(IDirectDrawSurface* s);                    // 0x438bc0
void    DrawStatus(IDirectDrawSurface* s);                      // 0x438cc0
void    ShowBanner(bool rad);                                   // 0x438fb0  false DEAD, true RAD
bool    BannerShowing(void);                                    // 0x438fe0

#endif
