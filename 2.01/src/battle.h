// battle.h - the battle screen and its panels (original 0x42e230-0x4353bf).

#ifndef BATTLE_H
#define BATTLE_H

struct Tank;

// Whose turn is next (0x49c630, 0x58 bytes; made by entry.cpp's static initialiser 0x41f2f0).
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
    void Reset(void);                                           // 0x430400
    void Remove(int who);                                       // 0x430410
    void MoveTo(int who, int pos);                              // 0x430430
    void Next(void);                                            // 0x430460
    const char* NameAt(int i);                                  // 0x4304b0
    int  ColorAt(int i);                                        // 0x4304f0
    int  LastTank(void);                                        // 0x430520  8 if none
    void RemoveAt(int i);                                       // 0x430550
    bool InsertAt(int i);                                       // 0x430590  makes room at i
    int  Find(int who);                                         // 0x4305d0  -1 if not queued
};
extern TurnQueue g_Turns;           // 0x49c630
extern const char* g_pszTurnEvent[6];   // 0x4551d8  "Dust Storm" ... "Reporters"

int     Angle(int x, int y);                                    // 0x434f80  0-359 clockwise from up (battle.cpp)
int     ActiveTank(void);                                       // 0x430600  -1 between turns
Tank*   ActiveTankPtr(void);                                    // 0x430620
void    QueueSolo(void);                                        // 0x430630
void    QueueHotSeat(void);                                     // 0x4306e0
void    QueueNetPlayer(int slot);                               // 0x430720

// battle.cpp
class Container;
struct Object;
extern bool  g_bBattleReady;        // 0x49dc40  the opening is over: the fire button works
extern bool  g_bShakeScreen;        // 0x49dc44  the next frame is presented shaken (shots)
extern IDirectDrawSurface* g_lpDDSPanel;    // 0x49dc48  the panel under the view (0x200 x 0x7e)
extern Container* g_pBattle;        // 0x49dcc4  the root container
extern int   g_nSupplySel[4];       // 0x4557b8  supply chosen in each stat page's list, -1 none
extern int   g_nPanelMode;          // 0x49dcb4  page under the view, 1-7; 8 none
extern IDirectDrawSurface* g_lpDDSToolbar;  // 0x49dc4c
extern IDirectDrawSurface* g_lpDDSSprites;  // 0x49dc60
extern IDirectDrawSurface* g_lpDDSDamage;   // 0x49dc64
extern IDirectDrawSurface* g_lpDDSGmain;    // 0x49dc68
extern IDirectDrawSurface* g_lpDDSPeace;    // 0x49dc6c
extern IDirectDrawSurface* g_lpDDSSkull;    // 0x49dc70
extern DDSURFACEDESC g_ddsdWorld;   // 0x49da80  the frame
extern DDSURFACEDESC g_ddsdDepth;   // 0x49daf0  depth per pixel
extern DDSURFACEDESC g_ddsdTerrain; // 0x49db60  the terrain
extern DDSURFACEDESC g_ddsdSprites; // 0x49dbd0  Art/sprites.bmp
void    ShowBattle(void);                                       // 0x4321a0
void    StopBattle(void);                                       // 0x432250
LRESULT CALLBACK BattleWndProc(HWND, UINT, WPARAM, LPARAM);     // 0x4326e0
Object* PickObject(int x, int y);                               // 0x434820
bool    InView(int x, int y);                                   // 0x434990

// panels.cpp
extern int   g_nInfoTank;           // 0x454e48  the tank the scan page shows, -1 none
extern int   g_nScanLevel;          // 0x49d9a4  its scan error (x3 = the percentage shown)
extern int   g_nFrame;              // 0x49d9fc  GetTickCount() / 60 (animations)
extern DWORD g_dwTurnStart;         // 0x49d9f8  GetTickCount() at the start of the turn
extern int   g_nPhase;              // 0x49da00  battle frame state
extern bool  g_bNewRound;           // 0x4556d8  first frame of a round
extern DWORD g_dwTurnTime;          // 0x455288  ms a human has for a turn
bool    PanelPoll(Container*);                                  // 0x42e3e0
bool    InfoDown(int x, int y);                                 // 0x42e6a0
bool    InfoPoll(Container*);                                   // 0x42e730
bool    ArmPoll(Container*);                                    // 0x42f020
bool    AimPoll(Container*);                                    // 0x42f1c0
bool    SupplyPoll1(Container*);                                // 0x42fcd0
bool    SupplyPoll2(Container*);                                // 0x42fce0
bool    SupplyPoll3(Container*);                                // 0x42fcf0
bool    SupplyPoll4(Container*);                                // 0x42fd00
void    BattleFrame(void);                                      // 0x430880
void    EndTurn(void);                                          // 0x430ae0  phase 3: the next turn or the results
void    DrawDamageIcons(IDirectDrawSurface* s);                 // 0x4311a0
void    ShowFireError(void);                                    // 0x431380
void    DrawStatBars(IDirectDrawSurface* s);                    // 0x4313a0
void    DrawTurnBar(IDirectDrawSurface* s);                     // 0x4315b0
void    DrawTurnTimer(IDirectDrawSurface* s);                   // 0x4318c0
void    DrawRadGauge(IDirectDrawSurface* s);                    // 0x431a10
void    DrawStatus(IDirectDrawSurface* s);                      // 0x431b10
void    ShowBanner(bool rad);                                   // 0x431df0  false DEAD, true RAD
bool    BannerShowing(void);                                    // 0x431e20

#endif
