// battle.h - the battle screen and its panels (original 0x42f8a0-0x43c76f).

#ifndef BATTLE_H
#define BATTLE_H

struct Tank;

// Whose turn is next (0x49f020, 0x58 bytes; made by entry.cpp's static initialiser 0x4200e0).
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
    void Reset(void);                                           // 0x437780
    void Remove(int who);                                       // 0x437790
    void MoveTo(int who, int pos);                              // 0x4377b0
    void Next(void);                                            // 0x4377e0
    const char* NameAt(int i);                                  // 0x437830
    int  ColorAt(int i);                                        // 0x437870
    int  LastTank(void);                                        // 0x4378a0  8 if none
    void RemoveAt(int i);                                       // 0x4378d0
    bool InsertAt(int i);                                       // 0x437910  makes room at i
    int  Find(int who);                                         // 0x437950  -1 if not queued
};
extern TurnQueue g_Turns;           // 0x49f020
extern const char* g_pszTurnEvent[6];   // 0x458348  "Dust Storm" ... "Reporters"

int     Angle(int x, int y);                                    // 0x43c320  0-359 clockwise from up (battle.cpp)
int     ActiveTank(void);                                       // 0x437980  -1 between turns
Tank*   ActiveTankPtr(void);                                    // 0x4379a0
void    QueueSolo(void);                                        // 0x4379b0
void    QueueHotSeat(void);                                     // 0x437a60
void    QueueNetPlayer(int slot);                               // 0x437aa0

// battle.cpp
class Container;
struct Object;
extern bool  g_bBattleReady;        // 0x4a0f20  the opening is over: the fire button works
extern bool  g_bShakeScreen;        // 0x4a0f24  the next frame is presented shaken (shots)
extern IDirectDrawSurface* g_lpDDSPanel;    // 0x4a0f28  the panel under the view (0x200 x 0x7e)
extern Container* g_pBattle;        // 0x4a0fa4  the root container
extern int   g_nSupplySel[4];       // 0x458928  supply chosen in each stat page's list, -1 none
extern int   g_nPanelMode;          // 0x4a0f94  page under the view, 1-7; 8 none
extern IDirectDrawSurface* g_lpDDSToolbar;  // 0x4a0f2c
extern IDirectDrawSurface* g_lpDDSSprites;  // 0x4a0f40
extern IDirectDrawSurface* g_lpDDSDamage;   // 0x4a0f44
extern IDirectDrawSurface* g_lpDDSGmain;    // 0x4a0f48
extern IDirectDrawSurface* g_lpDDSPeace;    // 0x4a0f4c
extern IDirectDrawSurface* g_lpDDSSkull;    // 0x4a0f50
extern DDSURFACEDESC g_ddsdWorld;   // 0x4a0d60  the frame
extern DDSURFACEDESC g_ddsdDepth;   // 0x4a0dd0  depth per pixel
extern DDSURFACEDESC g_ddsdTerrain; // 0x4a0e40  the terrain
extern DDSURFACEDESC g_ddsdSprites; // 0x4a0eb0  Art/sprites.bmp
void    ShowBattle(void);                                       // 0x439540
void    StopBattle(void);                                       // 0x4395f0
LRESULT CALLBACK BattleWndProc(HWND, UINT, WPARAM, LPARAM);     // 0x439a80
Object* PickObject(int x, int y);                               // 0x43bbc0
bool    InView(int x, int y);                                   // 0x43bd30

// panels.cpp
extern int   g_nInfoTank;           // 0x457fb8  the tank the scan page shows, -1 none
extern int   g_nScanLevel;          // 0x4a0c84  its scan error (x3 = the percentage shown)
extern int   g_nFrame;              // 0x4a0cdc  GetTickCount() / 60 (animations)
extern DWORD g_dwTurnStart;         // 0x4a0cd8  GetTickCount() at the start of the turn
extern int   g_nPhase;              // 0x4a0ce0  battle frame state
extern bool  g_bNewRound;           // 0x458848  first frame of a round
extern DWORD g_dwTurnTime;          // 0x4583f8  ms a human has for a turn
bool    PanelPoll(Container*);                                  // 0x4356e0
bool    InfoDown(int x, int y);                                 // 0x4359a0
bool    InfoPoll(Container*);                                   // 0x435a30
bool    ArmPoll(Container*);                                    // 0x436390
bool    AimPoll(Container*);                                    // 0x436540
bool    SupplyPoll1(Container*);                                // 0x437050
bool    SupplyPoll2(Container*);                                // 0x437060
bool    SupplyPoll3(Container*);                                // 0x437070
bool    SupplyPoll4(Container*);                                // 0x437080
void    BattleFrame(void);                                      // 0x437c00
void    EndTurn(void);                                          // 0x437e60  phase 3: the next turn or the results
void    DrawDamageIcons(IDirectDrawSurface* s);                 // 0x438520
void    ShowFireError(void);                                    // 0x438700
void    DrawStatBars(IDirectDrawSurface* s);                    // 0x438720
void    DrawTurnBar(IDirectDrawSurface* s);                     // 0x438930
void    DrawTurnTimer(IDirectDrawSurface* s);                   // 0x438c40
void    DrawRadGauge(IDirectDrawSurface* s);                    // 0x438d90
void    DrawStatus(IDirectDrawSurface* s);                      // 0x438e90
void    ShowBanner(bool rad);                                   // 0x439190  false DEAD, true RAD
bool    BannerShowing(void);                                    // 0x4391c0

#endif
