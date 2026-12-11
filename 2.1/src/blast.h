// blast.h - shared declarations for the Blast Doors 2.01 reconstruction.
//
// Every function and global carries the address it occupies in the original Blast.exe
// (MD5 e8b834ef...ff, "Network v2.01", May 1999, MSVC 5.0). Names are mine; addresses are facts.
// Changes made only so the game runs on Windows 11 are marked "WIN11:" and sit behind
// #ifndef BD_ORIGINAL. Original oddities that are kept are marked "QUIRK:".

#ifndef BLAST_H
#define BLAST_H

#define DIRECTDRAW_VERSION 0x0500   // DirectX 5: IDirectDraw2 through QueryInterface
#define DIRECTSOUND_VERSION 0x0500
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <mmsystem.h>
#include <ddraw.h>
#include <dsound.h>

#define SCREEN_WIDTH   640
#define SCREEN_HEIGHT  480

// ---------------------------------------------------------------------------
// blast.cpp - fonts, start-up, shut-down, main window (0x43cee0-0x43d70f)

extern HFONT g_hfArial8, g_hfArial10, g_hfArial12, g_hfArial15, g_hfCourier15,
             g_hfTimes18, g_hfTimes20, g_hfTimes24, g_hfTimes36, g_hfFixedsys9, g_hfSystem12;

extern HINSTANCE            g_hInstance;          // 0x4a0d58
extern HWND                 g_hWnd;               // 0x4a11a8
extern bool                 g_bFullScreen;        // 0x458840  (1 in the original; 0 unless BD_ORIGINAL)
extern RECT                 g_rcScreen;           // 0x458af0  0,0,640,480
extern HCURSOR              g_hCurArrow;          // 0x4a11ac
extern HCURSOR              g_hCurDrag;           // 0x4a11b0
extern HCURSOR              g_hCurScan;           // 0x4a11b4
extern HCURSOR              g_hCurWait;           // 0x4a11b8
extern bool                 g_bSound;             // 0x4a10a8  DirectSound available
extern bool                 g_bInactive;          // 0x4a0f1c  minimised: the message loop waits (battle.cpp)

class Sound;
extern Sound*               g_sndStrike[17];      // 0x4a10b0  Waves/strike*.wav
extern Sound*               g_sndFire[17];        // 0x4a10f8  Waves/fire*.wav
extern Sound*               g_sndUI[15];          // 0x4a1148  Waves/click.wav ...

bool    Startup(void);                                          // 0x43d1a0
void    Shutdown(void);                                         // 0x43d270
bool    ErrorBox(const char* msg);                              // 0x43d2b0  always false
bool    CreateMainWindow(void);                                 // 0x43d2f0
void    LoadCursors(void);                                      // 0x43d430
void    LoadSounds(void);                                       // 0x43d490
void    FreeSounds(void);                                       // 0x43d680
void    F1Pressed(void);                                        // 0x4313e0  empty (net.cpp in 2.04)

// ---------------------------------------------------------------------------
// ddraw.cpp - DirectDraw environment and sprites (0x41a720-0x41c14f)

extern IDirectDraw2*        g_lpDD;               // 0x49e8e4
extern IDirectDrawSurface*  g_lpDDSPrimary;       // 0x49e8e8
extern IDirectDrawClipper*  g_lpDDClipper;        // 0x49e8ec
extern DDSURFACEDESC        g_ddsdPrimary;        // 0x49e878
extern IDirectDrawSurface*  g_lpDDSBack;          // 0x4a10a4  back buffer (full screen) or 640x480 work surface
extern IDirectDrawSurface*  g_lpDDSBlend;         // 0x4a1140  640x480 scratch for translucent sprites
extern BITMAPINFO*          g_lpScreenBmi;        // 0x49e8f4  640x480x8 top-down DIB header + palette
extern RECT                 g_rcClip;             // 0x49e8f8  sprites are clipped to this (640x480)
extern BYTE*                g_pLockBits;          // 0x49e91c  bits of the surface a bitmap is loading into
extern int                  g_nLockPitch;         // 0x49e920  its pitch in pixels
// 16-bit pixel format of the back buffer (0x41a8a0): shift and number of levels per channel
extern int g_nRedShift, g_nRedLevels;             // 0x49e918, 0x49e910
extern int g_nGreenShift, g_nGreenLevels;         // 0x49e914, 0x49e924
extern int g_nBlueShift, g_nBlueLevels;           // 0x49e90c, 0x49e908

bool    InitDirectDraw(void);                                   // 0x41a720
void    FreeDirectDraw(void);                                   // 0x41a760
bool    InitDDEnvironment(void);                                // 0x41a7a0
void    RestorePrimarySurface(void);                            // 0x41a870
void    ReadPixelFormat(void);                                  // 0x41a8a0
bool    CreatePrimarySurface(void);                             // 0x41a970
HRESULT CreateOffscreen(IDirectDrawSurface** pp, int w, int h); // 0x41ab60
HRESULT LockSurface(IDirectDrawSurface* s, DDSURFACEDESC* d);   // 0x41ac10  whole surface
HRESULT LockRect(IDirectDrawSurface* s, DDSURFACEDESC* d, RECT rc); // 0x41ac80
IDirectDrawSurface* LoadBitmapFile(LPCSTR name);                // 0x41b620
IDirectDrawSurface* LoadBitmapIdentity(LPCSTR name, int identity); // 0x41b640
IDirectDrawSurface* LoadBitmapInto(LPCSTR name, IDirectDrawSurface* s); // 0x41b660
IDirectDrawSurface* LoadBitmapSurface(LPCSTR name, IDirectDrawSurface* s, int identity); // 0x41b680

struct WRect;

// A rectangle of a surface that is drawn somewhere else (0x18 bytes).
class Sprite {
public:
    IDirectDrawSurface** surface;   // +0x00  the surface lives in a global, so it can be reloaded
    int x, y;                       // +0x04  rectangle in the surface
    int w, h;                       // +0x0c
    DWORD key;                      // +0x14  colour key for the keyed draws (5)

    Sprite(IDirectDrawSurface** s, int x, int y, int w, int h);              // 0x41ad00
    HRESULT Draw(IDirectDrawSurface* dst, int dx, int dy);                     // 0x41ad40  clipped
    HRESULT DrawStretch(IDirectDrawSurface* dst, RECT rc);                     // 0x41ae40
    HRESULT DrawSized(IDirectDrawSurface* dst, int dx, int dy, int dw, int dh);// 0x41aec0
    HRESULT DrawPart(IDirectDrawSurface* dst, RECT src, int dx, int dy);       // 0x41afa0
    HRESULT DrawKeyed(IDirectDrawSurface* dst, int dx, int dy);                // 0x41b040  clipped
    HRESULT DrawKeyedCentred(IDirectDrawSurface* dst, int cx, int cy);         // 0x41b180
    HRESULT DrawTranslucent(IDirectDrawSurface* dst, int dx, int dy);          // 0x41b260
    HRESULT DrawTranslucentImpl(IDirectDrawSurface* dst, int dx, int dy, int firstRow); // 0x41b280
    HRESULT DrawSwapped(IDirectDrawSurface* dst, int dx, int dy);              // 0x41b480
    WRect   GetRect(void);                                                     // 0x405250  (widget.cpp)
};

// ---------------------------------------------------------------------------
// palette.cpp - palette, colour tables, GDI brushes and pens (0x41c150-0x41c9ff)

extern HPALETTE             g_hPalette;           // 0x49e968
extern IDirectDrawPalette*  g_lpDDPalette;        // 0x49e94c
extern PALETTEENTRY         g_Palette[256];       // 0x49e978
extern BYTE*                g_pShadeTable;        // 0x49ed88  [colour][32 levels], 0x2000 bytes
extern BYTE*                g_pBlendTable;        // 0x49ed84  [over][under], 0x10000 bytes

extern COLORREF g_crGrey;             // 0x456598  PALETTEINDEX(7): the store's text
extern COLORREF g_crYellow;           // 0x4565ac
extern COLORREF g_crBlue;             // 0x4565b4
extern COLORREF g_crGreen2;           // 0x4565b0
extern HBRUSH g_hbrBlack, g_hbrWhite, g_hbrGrey, g_hbrDarkGreen, g_hbrGreen, g_hbrRed,
              g_hbrOrange, g_hbrYellow, g_hbrGreen2, g_hbrBlue, g_hbrCyan;
extern HPEN   g_hpenBlack1, g_hpenBlack2, g_hpenRed1, g_hpenGrey1, g_hpenGrey2, g_hpenGrey3,
              g_hpenDarkGreen1, g_hpenGreen1, g_hpenGreen3;

bool    LoadGamePalette(void);                                  // 0x41c150
void    SelectGamePalette(void);                                // 0x41c1b0
void    FreePaletteTables(void);                                // 0x41c210
BYTE*   LoadPaletteResource(LPCSTR name, DWORD* size);          // 0x41c250
bool    CreateGamePalette(LPCSTR name);                         // 0x41c2d0
int     NearestColorRef(COLORREF c);                            // 0x41c480
int     NearestColor(int r, int g, int b);                      // 0x41c4b0
void    BuildShadeTable(void);                                  // 0x41c520
void    BuildBlendTable(void);                                  // 0x41c650
void    BuildScreenBmi(void);                                   // 0x41c920

// ---------------------------------------------------------------------------
// present.cpp - screen output and fades (part of 0x4132e0-0x4146f0)

extern int  g_nSin[361];      // 0x464ac0  1024 * sin(degrees), [360] = [0]
extern int  g_nCos[361];      // 0x463f70
extern int  g_nTan[361];      // 0x464518
void    BuildTrigTables(void);                                  // 0x4132e0
void    PresentScreen(void);                                    // 0x4133a0
void    PresentRect(int x, int y, int w, int h, int sx, int sy);// 0x4134a0
void    ShakeScreen(void);                                      // 0x413680
void    PresentBox(int l, int t, int r, int b);                 // 0x413790
void    FadeOut(int ms);                                        // 0x413850
void    FadeIn(int ms);                                         // 0x413910

// ---------------------------------------------------------------------------
// file.cpp - Win32 file wrappers (0x405e50-0x4060af)

HANDLE  FileOpenRead(LPCSTR name);                              // 0x405e50  QUIRK: OPEN_ALWAYS
HANDLE  FileCreate(LPCSTR name);                                // 0x405e90
void    FileDelete(LPCSTR name);                                // 0x405ed0
bool    MakeDirectory(LPCSTR name);                             // 0x405f00
void    FileClose(HANDLE h);                                    // 0x405f20
DWORD   FileSize(HANDLE h);                                     // 0x405f30
void    FileSeek(HANDLE h, LONG pos);                           // 0x405f40
DWORD   FileRead(HANDLE h, LPVOID buf, DWORD n);                // 0x405f60
DWORD   FileWrite(HANDLE h, LPCVOID buf, DWORD n);              // 0x405f90
char*   LoadTextFile(LPCSTR name);                              // 0x405fc0
void    FileWriteString(HANDLE h, const char* s);               // 0x406030
void    FilePrintf(HANDLE h, const char* fmt, ...);             // 0x406060

// ---------------------------------------------------------------------------
// widget.cpp - widget classes (0x401000-0x40563f) and GDI text helpers (0x4060b0-0x4061ff)

void    DrawShadowTextRect(HDC hdc, LPCSTR text, RECT* rc, COLORREF color, UINT format); // 0x4060b0  rc = x, y, w, h
void    DrawShadowText(HDC hdc, int x, int y, LPCSTR text, COLORREF color, UINT align);   // 0x406160
void    DrawPlainText(HDC hdc, int x, int y, LPCSTR text);                                // 0x4061d0

// ---------------------------------------------------------------------------
// title.cpp - title sequence (0x42f360-0x4356df)

bool    ShowTitle(void);                                        // 0x42f590
void    LoadTitleArt(void);                                     // 0x42f630
void    FreeTitleArt(void);                                     // 0x42f690
void    TitleTimer(void);                                       // 0x42f6f0
LRESULT CALLBACK TitleWndProc(HWND, UINT, WPARAM, LPARAM);      // 0x42f7f0
void    DrawTitle(void);                                        // 0x42f8a0

// ---------------------------------------------------------------------------
// battle.cpp - WinMain, main window procedure, battle screen (0x4394b0-0x43c76f)

LRESULT CALLBACK MainWndProc(HWND, UINT, WPARAM, LPARAM);       // 0x439870

// Screen modes (g_nScreenMode, 0x49f080)
enum { SCREEN_TITLE, SCREEN_ENTRY, SCREEN_STORE, SCREEN_BATTLE, SCREEN_RESULTS };

// Messages the DirectPlay threads post to the main window
// Posted by Quit in the options dialog (dialogs.cpp 0x41e170): leave the game
#define WM_BD_STORE             0x503   // entry -> store (wParam is subtracted from g_tScreenChange)
#define WM_BD_QUITGAME          0x504
#define WM_BD_BATTLE            0x505   // entry -> battle
#define WM_BD_RESULTS           0x506   // entry -> results; battle: the round is decided
#define WM_BD_CRITICAL          0x507   // battle: a tank lost an item (wParam tank << 16 | item)

#define WM_NET_LOBBY_SYSTEM     0x508   // from the game session's thread: a DirectPlay system message
#define WM_NET_LOBBY_MESSAGE    0x509   //   a message from a player
#define WM_NET_SERVER_SYSTEM    0x50a   // from the Blast Net server's thread
#define WM_NET_SERVER_MESSAGE   0x50b

// ---------------------------------------------------------------------------
// crt.cpp - the parts of the MSVC 5.0 runtime whose exact behaviour matters

int     bd_rand(void);                                          // 0x43dcc0
void    bd_srand(unsigned int seed);                            // 0x43dcb0
void    Trace(const char* fmt, ...);                            // 0x403ba0  empty in the release build

// ---------------------------------------------------------------------------
// strutil.cpp - string helpers (0x406200-0x4065bf)

char*   StrDup(const char* s);                                  // 0x406200  NULL stays NULL
bool    StrSame(const char* a, const char* b);                  // 0x4063a0  NULL-safe strcmp == 0
bool    StrSameNoCase(const char* a, const char* b);            // 0x406400
bool    StrStartsNoCase(const char* s, const char* prefix);     // 0x406480
int     StrFind(const char* s, const char* find);               // 0x4064f0  index past the match, -1
int     StrCopyUntil(const char* s, char* out, char stop);      // 0x406570
// 2.03 (strutil.cpp; used by settings.cpp and net.cpp):
int     StrCopyN(char* dst, const char* src, int size);         // 0x406250  at most size-1 chars, NUL; returns the count
int     StrInsertf(char* buf, int size, const char* fmt, ...);  // 0x406300  vsprintf, then put it at the front of buf (the end falls off)
int     StrCatf(char* buf, int size, const char* fmt, ...);     // 0x406290  vsprintf (1 KB), then StrCopyN it onto the end of buf

// ---------------------------------------------------------------------------
// music.cpp - MIDI streaming (0x418320-0x419abf; internals in music.h)

void    PlayRandomMusic(void);                                  // 0x419860  Music\*.mid
void    PlayMusic(const char* name);                            // 0x419890  Music/<name>
void    MusicShutdown(void);                                    // 0x4198e0
void    SetMusicLevel(int level);                               // 0x419930  0-100, sets the MIDI volume
extern int  g_nMusicLevel;                                      // 0x456450
extern bool g_bMusicPlaying;                                    // 0x49e854

// ---------------------------------------------------------------------------
// dialogs.cpp - load / save, options, message boxes, Yes / No, address (0x41c9f0-0x41fb6f)

class Container;
bool    LoadGameDialog(char* name);                             // 0x41cde0
bool    SaveGameDialog(char* name);                             // 0x41d0d0
void    ScanSaveFiles(void);                                    // 0x41d3c0
void    ShowOptions(bool canQuit);                              // 0x41dc70
void    ShowMessage(const char* text);                          // 0x41e8c0  closes after 15 s
void    ShowMessageFor(const char* text, int secs);             // 0x41e8d0
void    ShowMessageModal(const char* text);                     // 0x41ea70
bool    ConfirmQuit(void);                                      // 0x41ebf0  new in 2.04
bool    AskYesNo(const char* text);                             // 0x41ec00
void    AddOkayRef(void);                                       // 0x41ee00
void    ReleaseOkayRef(Container*);                             // 0x41ee30
bool    AskAddress(char* title, char* buf, int maxLen);         // 0x41f1b0

// ---------------------------------------------------------------------------
// text.cpp - Text/ line lists and Quips/ (0x41fb70-0x4200df)

struct Tank;
extern char** g_ppNewsText;         // 0x49eea0
extern int    g_nNewsLines;         // 0x49ee7c
void    LoadTextLists(void);                                    // 0x41fb70
void    FreeTextLists(void);                                    // 0x41fbc0
char*   RandomQuipLine(void);                                   // 0x41fc20
void    PickLastWords(Tank* t);                                 // 0x41fc40
char**  LoadTextLines(LPCSTR name, int* count);                 // 0x41fc80
void    PickQuip(Tank* t);                                      // 0x41fdd0
int     CountQuipWaves(void);                                   // 0x41ff60
void    QuipKey(char c);                                        // 0x41ffd0
void    TankSpeaks(Tank* t);                                    // 0x420060

// ---------------------------------------------------------------------------
// entry.cpp - entry screen: menu, game set-up, network pages, slots, chat (0x4200e0-0x42696f)

// Game settings (static initialiser 0x420100)
extern int g_nTanks;                // 0x49eeb0  tanks in the game, 2-8 (4)
extern int g_nHumans;               // 0x49eeb4  of which human (1)
extern int g_nStartCash;            // 0x49eeb8  (5000)
extern int g_nGravity;              // 0x49eebc  1-21 (10)
extern int g_nRadLimit;             // 0x49eec0  75-600 (600)
extern int g_nMaxPlayers;           // 0x49eec4  network players (4)
extern int g_nEdge;                 // 0x49eec8  0 Void, 1 Rock, 2 Bounce, 3 Wrap, 4 Random
extern int g_nRounds;               // 0x49eecc  -1 unlimited (10)
extern int g_nBrains;               // 0x49eed0  computer skill 0-4 (2)
extern int g_nTeams;                // 0x49eed4  0-4 (2)

// The round state (0x49ef88, 0x84 bytes; static initialiser 0x420170, reset by NewGame)
struct RoundState {
    int   type;                     // +0x00  0 one human, 1 several humans at this computer,
                                    //        2/3 network session (0x433bd0)
    int   localSlot;                // +0x04  slot of the host's player (network); 0
    int   streak;                   // +0x08  Peace shots in a row (Tank::NewTurn, host); RoundOver ends the round when it reaches the living count
    int   dead;                     // +0x0c  tanks killed this round
    int   radiation;                // +0x10  radiation reached; at g_nRadLimit no survival bonus
    int   round;                    // +0x14  counted up by StartRound on the host
    int   mapStyle;                 // +0x18  backdrop and edge of this round's map, 0-3 (CreateMap)
    DWORD startTime;                // +0x1c  timeGetTime() when the session was made
    int   control[8];               // +0x20  1 remote / computer, 2 this computer
    int   _40[8];                   // +0x40  the last turn each slot has finished (network), -1
    int   localId;                  // +0x60  DirectPlay id of the host, -1
    int   slotId[8];                // +0x64  DirectPlay id in each slot, -1 empty
};
extern RoundState g_Round;          // 0x49ef88

extern char  g_szChat[0x400];       // 0x49f170
extern char  g_szChatIn[0x80];      // 0x49f628
extern DWORD g_dwEntryBusyUntil;    // 0x49f088
extern class Container* g_pEntryPage[41];   // 0x49fcf0

bool    ShowEntryScreen(void);                                  // 0x4201e0
void    CloseEntryScreen(void);                                 // 0x4202c0
void    DrawVersion(void);                                      // 0x420300
LRESULT CALLBACK EntryWndProc(HWND, UINT, WPARAM, LPARAM);      // 0x420360
void    EntrySetPage(int page);                                 // 0x4222f0
void    HostMenu(void);                                         // 0x4224f0
void    ClientMenu(void);                                       // 0x422540  joined a game
void    SessionMenu(void);                                      // 0x4225d0  the Blast Net server and league
void    JoinedMenu(void);                                       // 0x422630  hosting through Blast Net
void    LobbyClientMenu(void);                                  // 0x422680
void    InitPages(bool keep);                                   // 0x422370  back to the main menu  joined through Blast Net
class Button;
class Label;
extern IDirectDrawSurface* g_lpDDSPlates;   // 0x49eed8  Art/plates.bmp
extern HWND         g_hWndEntry;            // 0x49f010
extern const char*  g_szPlaces[12];         // 0x456920
extern Button*      g_pEntryBtn[41];        // 0x49fb98
void    OptionsClick(Button*);                                  // 0x42e5e0  also the store's

// ---------------------------------------------------------------------------
// results.cpp - round results (0x426970-0x42790f)

#include "items.h"
extern Loadout g_Loadout;           // 0x49fe80  (store / battle)
bool    ShowResults(void);                                      // 0x426d50
void    CloseResults(void);                                     // 0x426dd0
LRESULT CALLBACK ResultsWndProc(HWND, UINT, WPARAM, LPARAM);    // 0x426e20
void    SpiralReveal(void);                                     // 0x4273c0
void    ClearBackBuffer(void);                                  // 0x427500
void    ScoreRound(void);                                       // 0x427580  battle end
void    BuildResults(void);                                     // 0x427760

// ---------------------------------------------------------------------------
// shopping.cpp - how computer players shop (0x40a190-0x40a82f)

struct Tank;
void    ShopRandom(Tank* t);                                    // 0x40a190
void    ShopBalanced(Tank* t);                                  // 0x40a250
void    BuyRandomWeapons(Tank* t, int nBudget);                 // 0x40a2d0
bool    BuyRandomWeapon(Tank* t);                               // 0x40a320
void    BuyWeapons(Tank* t, int nBudget);                       // 0x40a370
bool    BuyRandomSupply(Tank* t);                               // 0x40a420
void    BuyBestSupplies(Tank* t);                               // 0x40a470
void    MaybeBuyUpgrade(Tank* t);                               // 0x40a550
void    BuyCheapUpgrades(Tank* t, int nBudget);                 // 0x40a5a0
void    BuyRandomStats(Tank* t, int nBudget);                   // 0x40a660
void    BuyRandomStat(Tank* t);                                 // 0x40a6a0
void    BuyStats(Tank* t, int nBudget);                         // 0x40a710
void    MaybeBuyPrestige(Tank* t, int n);                       // 0x40a7e0
void    BuyPrestigeUpTo(Tank* t, int nBudget);                  // 0x40a830

// ---------------------------------------------------------------------------
// store.cpp - the store screen (0x427910-0x42f35f)

extern Tank* g_pStoreTank;          // 0x49fe78  the tank shopping
extern bool  g_bNetRegistered;      // 0x49f084  the network game is the full version (net module)
extern bool  g_bHideSupply[20];     // 0x4a0050  hidden from the list by the player
extern bool  g_bHideUpgrade[36];    // 0x4a0180
extern bool  g_bHideWeapon[51];     // 0x4a01b0
extern bool  g_bAllWeapons;         // 0x4a01f4  "All": list hidden items too
extern bool  g_bAllSupplies;        // 0x4a01f8
extern bool  g_bAllUpgrades;        // 0x4a01fc
bool    ShowStore(void);                                        // 0x427910
void    CloseStore(void);                                       // 0x4279f0
LRESULT CALLBACK StoreWndProc(HWND, UINT, WPARAM, LPARAM);      // 0x427cc0
void    LoadTankLoadout(int tank);                              // 0x427b40
int     TabSelect(int i);                                       // 0x42df10  page, -1 reads
int     WeaponSelect(int i);                                    // 0x42e0b0  list line, -1 reads
int     SupplySelect(int i);                                    // 0x42e2d0
int     UpgradeSelect(int i);                                   // 0x42e500
void    HelpClick(Button*);                                     // 0x43c450  Help buttons (entry, store, battle)
void    ShowHelpDialog(void);                                   // 0x41f7e0  dialogs.cpp: the new Help dialog

#include "world.h"
#include "objects.h"
#include "render.h"
#include "battle.h"
#include "shots.h"
#include "ai.h"

// round.cpp - game and round flow (0x412c60-0x4132df)
void    NewGame(void);                                          // 0x412c60
void    StartNewRound(void);                                    // 0x412d00  StartRound + ResetRoundState (2.04)
void    ResetRoundState(void);                                  // 0x412d10  per-round resets (2.04)
void    StartRound(void);                                       // 0x412d60
void    JoinRound(void);                                        // 0x412dd0
void    FirstRound(void);                                       // 0x412e10
void    PlaceTanks(void);                                       // 0x412fe0
void    ResetNames(void);                                       // 0x413100
void    ReadyForRound(void);                                    // 0x413160
void    ReadyTank(Tank* t);                                     // 0x413200  repair, aim, weapon

// ---------------------------------------------------------------------------
// bignum.cpp - 96-bit unsigned numbers for the key check (0x405640-0x405e4f)
struct BigNum {
    DWORD d[3];                     // low dword first; worked as six 16-bit limbs
    BigNum() {}
    BigNum(DWORD v) { d[0] = v; d[1] = 0; d[2] = 0; }
    void   FromHex(const char* s);                              // 0x405640  "0x..."
    BigNum Add(const BigNum& o) const;                          // 0x405710
    BigNum Sub(const BigNum& o) const;                          // 0x405780
    BigNum Mul(const BigNum& o) const;                          // 0x405800  low 96 bits
    BigNum Shl(int n) const;                                    // 0x4058d0
    bool   Equal(const BigNum& o) const;                        // 0x405980
    bool   Greater(const BigNum& o) const;                      // 0x4059b0  this > o
    bool   GreaterEq(const BigNum& o) const;                    // 0x4059f0
    bool   LessThan(int n) const;                               // 0x405a30
    BigNum Mod(const BigNum& m) const;                          // 0x405a70
    BigNum Div(const BigNum& m) const;                          // 0x405b60
    int    BitLength(void) const;                               // 0x405cf0
    bool   Bit(int i) const;                                    // 0x405d30
};
BigNum  ModPow(BigNum base, BigNum e, BigNum m);                // 0x405d70

// ---------------------------------------------------------------------------
// settings.cpp - Blast.ini, key check, saves, hot-seat switching, cheats (0x42fa50-0x430a1f, 0x43c770-0x43cedf)
#pragma pack(push, 1)
struct NetPlayer {                  // 0x2e bytes; one per tank slot
    int   page;                     // +0x00  store tab
    int   weapon;                   // +0x04  selected list lines, -1 none
    int   supply;                   // +0x08
    int   upgrade;                  // +0x0c
    bool  allWeapons;               // +0x10  g_bAll*
    bool  allSupplies;              // +0x11
    bool  allUpgrades;              // +0x12
    BYTE  hideWeapon[7];            // +0x13  bit sets of g_bHide*
    BYTE  hideSupply[3];            // +0x1a
    BYTE  hideUpgrade[5];           // +0x1d
    int   viewAngle;                // +0x22  battle view
    int   tilt;                     // +0x26
    BYTE  _2a[4];                   // +0x2a  unused
};
#pragma pack(pop)
extern NetPlayer g_NetPlayers[8];   // 0x4a0758
extern char g_szOwnerName[0x80];    // 0x4a0428
#ifdef BD_ORIGINAL
extern char g_szOwnerCallsign[0x18];    // 0x4a04b0
extern char g_szBlastNet[0x10];         // 0x4a04c8  "www.FFIends.com" (QUIRK: a longer ini value overflows)
#else
extern char g_szOwnerCallsign[0x20];    // WIN11: room for the 0x20 chars the owner page allows
extern char g_szBlastNet[0x80];         // WIN11: room for a longer server name
#endif
extern char g_szOwnerRegkey[0x80];  // 0x4a04d8
extern char g_szOwnerAddr1[0x80];   // 0x4a0558
extern char g_szOwnerAddr2[0x80];   // 0x4a05d8
extern bool g_bSharedCopy;          // 0x4a04a8  (2.03, replaces 2.01's Home) started from a '/' or '\' path: no saving
extern char* g_szIniPath;           // 0x4a0658
void    LoadSettings(void);                                     // 0x42fa50
void    SaveSettings(void);                                     // 0x42fd40
bool    CheckRegkey(void);                                      // 0x42fee0
bool    SaveGame(void);                                         // 0x430380  asks for a file, saves
bool    LoadGame(void);                                         // 0x430420  asks for a file, loads it
void    InitNetPlayers(void);                                   // 0x4305a0
void    SwitchStorePlayer(Container* c, int tank);              // 0x4305f0  hot seat: store state per player
void    SwitchBattlePlayer(Container* c, int tank);             // 0x4308e0  hot seat: view per player
void    CheatKey(char c);                                       // 0x43c770  collects typed keys for CheckCheatCode
void    CheckCheatCode(char* s);                                // 0x43c7d0

#include "net.h"
// shared state
extern int  g_nScreenMode;          // 0x49f080  SCREEN_* (entry.cpp)
extern int  g_nLocalTank;           // 0x49f07c  the tank of this computer's player (entry.cpp)
extern const char* g_szAiNames[8];  // 0x455f98  "Ai Gene", "ai Bert", ... (entry.cpp)
extern Container* g_pScreen;        // 0x4a0fa8  root container of the current screen (net.cpp)
extern int  g_tScreenChange;        // 0x4a001c  time() when the entry or battle screen was last left (net.cpp)

#include "fan.h"                    // FAN: the 2.1 fan patch

#endif
