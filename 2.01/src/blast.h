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
// blast.cpp - fonts, start-up, shut-down, main window (0x43b4f0-0x43bd2f)

extern HFONT g_hfArial8, g_hfArial10, g_hfArial12, g_hfArial15, g_hfCourier15,
             g_hfTimes18, g_hfTimes20, g_hfTimes24, g_hfTimes36, g_hfFixedsys9, g_hfSystem12;

extern HINSTANCE            g_hInstance;          // 0x49da78
extern HWND                 g_hWnd;               // 0x49e4f0
extern bool                 g_bFullScreen;        // 0x4556d0  (1 in the original; 0 unless BD_ORIGINAL)
extern RECT                 g_rcScreen;           // 0x4561b8  0,0,640,480
extern HCURSOR              g_hCurArrow;          // 0x49e4f4
extern HCURSOR              g_hCurDrag;           // 0x49e4f8
extern HCURSOR              g_hCurScan;           // 0x49e4fc
extern HCURSOR              g_hCurWait;           // 0x49e500
extern bool                 g_bSound;             // 0x49e3f0  DirectSound available
extern bool                 g_bInactive;          // 0x49dc3c  minimised: the message loop waits (battle.cpp)

class Sound;
extern Sound*               g_sndStrike[17];      // 0x49e3f8  Waves/strike*.wav
extern Sound*               g_sndFire[17];        // 0x49e440  Waves/fire*.wav
extern Sound*               g_sndUI[15];          // 0x49e490  Waves/click.wav ...

bool    Startup(void);                                          // 0x43b7b0
void    Shutdown(void);                                         // 0x43b880
bool    ErrorBox(const char* msg);                              // 0x43b8c0  always false
bool    CreateMainWindow(void);                                 // 0x43b900
void    LoadCursors(void);                                      // 0x43ba40
void    LoadSounds(void);                                       // 0x43baa0
void    FreeSounds(void);                                       // 0x43bc90
void    F1Pressed(void);                                        // 0x43bd20  empty

// ---------------------------------------------------------------------------
// ddraw.cpp - DirectDraw environment and sprites (0x419f30-0x41b96f)

extern IDirectDraw2*        g_lpDD;               // 0x49bfb4
extern IDirectDrawSurface*  g_lpDDSPrimary;       // 0x49bfb8
extern IDirectDrawClipper*  g_lpDDClipper;        // 0x49bfbc
extern DDSURFACEDESC        g_ddsdPrimary;        // 0x49bf48
extern IDirectDrawSurface*  g_lpDDSBack;          // 0x49e3ec  back buffer (full screen) or 640x480 work surface
extern IDirectDrawSurface*  g_lpDDSBlend;         // 0x49e488  640x480 scratch for translucent sprites
extern BITMAPINFO*          g_lpScreenBmi;        // 0x49bfc4  640x480x8 top-down DIB header + palette
extern RECT                 g_rcClip;             // 0x49bfc8  sprites are clipped to this (640x480)
extern BYTE*                g_pLockBits;          // 0x49bfec  bits of the surface a bitmap is loading into
extern int                  g_nLockPitch;         // 0x49bff0  its pitch in pixels
// 16-bit pixel format of the back buffer (0x41a0c0): shift and number of levels per channel
extern int g_nRedShift, g_nRedLevels;             // 0x49bfe8, 0x49bfe0
extern int g_nGreenShift, g_nGreenLevels;         // 0x49bfe4, 0x49bff4
extern int g_nBlueShift, g_nBlueLevels;           // 0x49bfdc, 0x49bfd8

bool    InitDirectDraw(void);                                   // 0x419f30
void    FreeDirectDraw(void);                                   // 0x419f70
bool    InitDDEnvironment(void);                                // 0x419fb0
void    RestorePrimarySurface(void);                            // 0x41a080
void    ReadPixelFormat(void);                                  // 0x41a0c0
bool    CreatePrimarySurface(void);                             // 0x41a190
HRESULT CreateOffscreen(IDirectDrawSurface** pp, int w, int h); // 0x41a380
HRESULT LockSurface(IDirectDrawSurface* s, DDSURFACEDESC* d);   // 0x41a430  whole surface
HRESULT LockRect(IDirectDrawSurface* s, DDSURFACEDESC* d, RECT rc); // 0x41a4a0
IDirectDrawSurface* LoadBitmapFile(LPCSTR name);                // 0x41ae50
IDirectDrawSurface* LoadBitmapIdentity(LPCSTR name, int identity); // 0x41ae70
IDirectDrawSurface* LoadBitmapInto(LPCSTR name, IDirectDrawSurface* s); // 0x41ae90
IDirectDrawSurface* LoadBitmapSurface(LPCSTR name, IDirectDrawSurface* s, int identity); // 0x41aeb0

struct WRect;

// A rectangle of a surface that is drawn somewhere else (0x18 bytes).
class Sprite {
public:
    IDirectDrawSurface** surface;   // +0x00  the surface lives in a global, so it can be reloaded
    int x, y;                       // +0x04  rectangle in the surface
    int w, h;                       // +0x0c
    DWORD key;                      // +0x14  colour key for the keyed draws (5)

    Sprite(IDirectDrawSurface** s, int x, int y, int w, int h);              // 0x41a530
    HRESULT Draw(IDirectDrawSurface* dst, int dx, int dy);                     // 0x41a570  clipped
    HRESULT DrawStretch(IDirectDrawSurface* dst, RECT rc);                     // 0x41a670
    HRESULT DrawSized(IDirectDrawSurface* dst, int dx, int dy, int dw, int dh);// 0x41a6f0
    HRESULT DrawPart(IDirectDrawSurface* dst, RECT src, int dx, int dy);       // 0x41a7d0
    HRESULT DrawKeyed(IDirectDrawSurface* dst, int dx, int dy);                // 0x41a870  clipped
    HRESULT DrawKeyedCentred(IDirectDrawSurface* dst, int cx, int cy);         // 0x41a9b0
    HRESULT DrawTranslucent(IDirectDrawSurface* dst, int dx, int dy);          // 0x41aa90
    HRESULT DrawTranslucentImpl(IDirectDrawSurface* dst, int dx, int dy, int firstRow); // 0x41aab0
    HRESULT DrawSwapped(IDirectDrawSurface* dst, int dx, int dy);              // 0x41acb0
    WRect   GetRect(void);                                                     // 0x4023f0  (widget.cpp)
};

// ---------------------------------------------------------------------------
// palette.cpp - palette, colour tables, GDI brushes and pens (0x41b970-0x41c21f)

extern HPALETTE             g_hPalette;           // 0x49c038
extern IDirectDrawPalette*  g_lpDDPalette;        // 0x49c01c
extern PALETTEENTRY         g_Palette[256];       // 0x49c048
extern BYTE*                g_pShadeTable;        // 0x49c458  [colour][32 levels], 0x2000 bytes
extern BYTE*                g_pBlendTable;        // 0x49c454  [over][under], 0x10000 bytes

extern COLORREF g_crGrey;             // 0x453da8  PALETTEINDEX(7): the store's text
extern COLORREF g_crYellow;           // 0x453dbc
extern COLORREF g_crBlue;             // 0x453dc4
extern COLORREF g_crGreen2;           // 0x453dc0
extern HBRUSH g_hbrBlack, g_hbrWhite, g_hbrGrey, g_hbrDarkGreen, g_hbrGreen, g_hbrRed,
              g_hbrOrange, g_hbrYellow, g_hbrGreen2, g_hbrBlue, g_hbrCyan;
extern HPEN   g_hpenBlack1, g_hpenBlack2, g_hpenRed1, g_hpenGrey1, g_hpenGrey2, g_hpenGrey3,
              g_hpenDarkGreen1, g_hpenGreen1, g_hpenGreen3;

bool    LoadGamePalette(void);                                  // 0x41b970
void    SelectGamePalette(void);                                // 0x41b9d0
void    FreePaletteTables(void);                                // 0x41ba30
BYTE*   LoadPaletteResource(LPCSTR name, DWORD* size);          // 0x41ba70
bool    CreateGamePalette(LPCSTR name);                         // 0x41baf0
int     NearestColorRef(COLORREF c);                            // 0x41bca0
int     NearestColor(int r, int g, int b);                      // 0x41bcd0
void    BuildShadeTable(void);                                  // 0x41bd40
void    BuildBlendTable(void);                                  // 0x41be70
void    BuildScreenBmi(void);                                   // 0x41c140

// ---------------------------------------------------------------------------
// present.cpp - screen output and fades (part of 0x412b00-0x413ef0)

extern int  g_nSin[361];      // 0x462190  1024 * sin(degrees), [360] = [0]
extern int  g_nCos[361];      // 0x461640
extern int  g_nTan[361];      // 0x461be8
void    BuildTrigTables(void);                                  // 0x412b00
void    PresentScreen(void);                                    // 0x412bc0
void    PresentRect(int x, int y, int w, int h, int sx, int sy);// 0x412cc0
void    ShakeScreen(void);                                      // 0x412ea0
void    PresentBox(int l, int t, int r, int b);                 // 0x412fb0
void    FadeOut(int ms);                                        // 0x413070
void    FadeIn(int ms);                                         // 0x413130

// ---------------------------------------------------------------------------
// file.cpp - Win32 file wrappers (0x401810-0x401a6f)

HANDLE  FileOpenRead(LPCSTR name);                              // 0x401810  QUIRK: OPEN_ALWAYS
HANDLE  FileCreate(LPCSTR name);                                // 0x401850
void    FileDelete(LPCSTR name);                                // 0x401890
bool    MakeDirectory(LPCSTR name);                             // 0x4018c0
void    FileClose(HANDLE h);                                    // 0x4018e0
DWORD   FileSize(HANDLE h);                                     // 0x4018f0
void    FileSeek(HANDLE h, LONG pos);                           // 0x401900
DWORD   FileRead(HANDLE h, LPVOID buf, DWORD n);                // 0x401920
DWORD   FileWrite(HANDLE h, LPCVOID buf, DWORD n);              // 0x401950
char*   LoadTextFile(LPCSTR name);                              // 0x401980
void    FileWriteString(HANDLE h, const char* s);               // 0x4019f0
void    FilePrintf(HANDLE h, const char* fmt, ...);             // 0x401a20

// ---------------------------------------------------------------------------
// widget.cpp - widget classes and GDI text helpers (0x401a70-0x405bcf)

void    DrawShadowTextRect(HDC hdc, LPCSTR text, RECT* rc, COLORREF color, UINT format); // 0x405a80  rc = x, y, w, h
void    DrawShadowText(HDC hdc, int x, int y, LPCSTR text, COLORREF color, UINT align);   // 0x405b30
void    DrawPlainText(HDC hdc, int x, int y, LPCSTR text);                                // 0x405ba0

// ---------------------------------------------------------------------------
// title.cpp - title sequence (0x42dcf0-0x42e3df)

bool    ShowTitle(void);                                        // 0x42df20
void    LoadTitleArt(void);                                     // 0x42dfc0
void    FreeTitleArt(void);                                     // 0x42e020
void    TitleTimer(void);                                       // 0x42e080
LRESULT CALLBACK TitleWndProc(HWND, UINT, WPARAM, LPARAM);      // 0x42e180
void    DrawTitle(void);                                        // 0x42e230

// ---------------------------------------------------------------------------
// battle.cpp - WinMain, main window procedure, battle screen (0x432110-0x4353bf)

LRESULT CALLBACK MainWndProc(HWND, UINT, WPARAM, LPARAM);       // 0x4324d0

// Screen modes (g_nScreenMode, 0x49c690)
enum { SCREEN_TITLE, SCREEN_ENTRY, SCREEN_STORE, SCREEN_BATTLE, SCREEN_RESULTS };

// Messages the DirectPlay threads post to the main window
// Posted by Quit in the options dialog (dialogs.cpp 0x41d9e0): leave the game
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

int     bd_rand(void);                                          // 0x43be10
void    bd_srand(unsigned int seed);                            // 0x43be00
void    Trace(const char* fmt, ...);                            // 0x404900  empty in the release build

// ---------------------------------------------------------------------------
// strutil.cpp - string helpers (0x405bd0-...)

char*   StrDup(const char* s);                                  // 0x405bd0  NULL stays NULL
bool    StrSame(const char* a, const char* b);                  // 0x405c20  NULL-safe strcmp == 0
bool    StrSameNoCase(const char* a, const char* b);            // 0x405c80
bool    StrStartsNoCase(const char* s, const char* prefix);     // 0x405d00
int     StrFind(const char* s, const char* find);               // 0x405d70  index past the match, -1
int     StrCopyUntil(const char* s, char* out, char stop);      // 0x405df0

// ---------------------------------------------------------------------------
// music.cpp - MIDI streaming (0x417b20-0x4192bf; internals in music.h)

void    PlayRandomMusic(void);                                  // 0x419060  Music\*.mid
void    PlayMusic(const char* name);                            // 0x419090  Music/<name>
void    MusicShutdown(void);                                    // 0x4190e0
void    SetMusicLevel(int level);                               // 0x419130  0-100, sets the MIDI volume
extern int  g_nMusicLevel;                                      // 0x453c48
extern bool g_bMusicPlaying;                                    // 0x49bf24

// ---------------------------------------------------------------------------
// dialogs.cpp - load / save, options, message boxes, Yes / No, address (0x41c210-0x41ed5f)

class Container;
bool    LoadGameDialog(char* name);                             // 0x41c600
bool    SaveGameDialog(char* name);                             // 0x41c8f0
void    ScanSaveFiles(void);                                    // 0x41cbe0
void    ShowOptions(bool canQuit);                              // 0x41d490
void    ShowMessage(const char* text);                          // 0x41e0f0  closes after 15 s
void    ShowMessageFor(const char* text, int secs);             // 0x41e100
void    ShowMessageModal(const char* text);                     // 0x41e2a0
bool    AskYesNo(const char* text);                             // 0x41e410
void    AddOkayRef(void);                                       // 0x41e610
void    ReleaseOkayRef(Container*);                             // 0x41e640
bool    AskAddress(char* title, char* buf, int maxLen);         // 0x41e9c0

// ---------------------------------------------------------------------------
// text.cpp - Text/ line lists and Quips/ (0x41ed60-0x41f2ef)

struct Tank;
extern char** g_ppNewsText;         // 0x49c550
extern int    g_nNewsLines;         // 0x49c52c
void    LoadTextLists(void);                                    // 0x41ed60
void    FreeTextLists(void);                                    // 0x41edb0
char*   RandomQuipLine(void);                                   // 0x41ee10
void    PickLastWords(Tank* t);                                 // 0x41ee30
char**  LoadTextLines(LPCSTR name, int* count);                 // 0x41ee90
void    PickQuip(Tank* t);                                      // 0x41efe0
int     CountQuipWaves(void);                                   // 0x41f170
void    QuipKey(char c);                                        // 0x41f1e0
void    TankSpeaks(Tank* t);                                    // 0x41f270

// ---------------------------------------------------------------------------
// entry.cpp - entry screen: menu, game set-up, network pages, slots, chat (0x41f2f0-0x4253cf)

// Game settings (static initialiser 0x41f320)
extern int g_nTanks;                // 0x49c560  tanks in the game, 2-8 (4)
extern int g_nHumans;               // 0x49c564  of which human (1)
extern int g_nStartCash;            // 0x49c568  (5000)
extern int g_nGravity;              // 0x49c56c  1-21 (10)
extern int g_nRadLimit;             // 0x49c570  75-600 (600)
extern int g_nMaxPlayers;           // 0x49c574  network players (4)
extern int g_nEdge;                 // 0x49c578  0 Void, 1 Rock, 2 Bounce, 3 Wrap, 4 Random
extern int g_nRounds;               // 0x49c57c  -1 unlimited (10)
extern int g_nBrains;               // 0x49c580  computer skill 0-4 (2)
extern int g_nTeams;                // 0x49c584  0-4 (2)

// The round state (0x49c598, 0x84 bytes; static initialiser 0x41f390, reset by NewGame)
struct RoundState {
    int   type;                     // +0x00  0 one human, 1 several humans at this computer,
                                    //        2/3 network session (0x438580)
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
extern RoundState g_Round;          // 0x49c598

extern char  g_szChat[0x400];       // 0x49c7b0
extern char  g_szChatIn[0x80];      // 0x49cc68
extern DWORD g_dwEntryBusyUntil;    // 0x49c698
extern class Container* g_pEntryPage[36];   // 0x49d218

bool    ShowEntryScreen(void);                                  // 0x41f3f0
void    CloseEntryScreen(void);                                 // 0x41f4c0
void    DrawVersion(void);                                      // 0x41f500
LRESULT CALLBACK EntryWndProc(HWND, UINT, WPARAM, LPARAM);      // 0x41f560
void    EntrySetPage(int page);                                 // 0x424de0
void    HostMenu(void);                                         // 0x424fe0
void    ClientMenu(void);                                       // 0x425020  joined a game
void    SessionMenu(void);                                      // 0x4250a0  the Blast Net server
void    JoinedMenu(void);                                       // 0x4250f0  hosting through Blast Net
void    LobbyClientMenu(void);                                  // 0x425130  joined through Blast Net
class Button;
class Label;
extern IDirectDrawSurface* g_lpDDSPlates;   // 0x49c588  Art/plates.bmp
extern HWND         g_hWndEntry;            // 0x49c620
extern const char*  g_szPlaces[12];         // 0x454118
extern Button*      g_pEntryBtn[34];        // 0x49d0f0
extern Label*       g_pEntryLabel[11];      // 0x49d1e8
void    OptionsClick(Button*);                                  // 0x424a50  also the store's

// ---------------------------------------------------------------------------
// results.cpp - round results (0x4253d0-0x42635f)

#include "items.h"
extern Loadout g_Loadout;           // 0x49d410  (store / battle)
bool    ShowResults(void);                                      // 0x4257b0
void    CloseResults(void);                                     // 0x425840
LRESULT CALLBACK ResultsWndProc(HWND, UINT, WPARAM, LPARAM);    // 0x425890
void    SpiralReveal(void);                                     // 0x425e20
void    ClearBackBuffer(void);                                  // 0x425f60
void    ScoreRound(void);                                       // 0x425fe0  battle end
void    BuildResults(void);                                     // 0x4261a0

// ---------------------------------------------------------------------------
// shopping.cpp - how computer players shop (0x409a30-0x40a0cf)

struct Tank;
void    ShopRandom(Tank* t);                                    // 0x409a30
void    ShopBalanced(Tank* t);                                  // 0x409af0
void    BuyRandomWeapons(Tank* t, int nBudget);                 // 0x409b70
bool    BuyRandomWeapon(Tank* t);                               // 0x409bc0
void    BuyWeapons(Tank* t, int nBudget);                       // 0x409c10
bool    BuyRandomSupply(Tank* t);                               // 0x409cc0
void    BuyBestSupplies(Tank* t);                               // 0x409d10
void    MaybeBuyUpgrade(Tank* t);                               // 0x409df0
void    BuyCheapUpgrades(Tank* t, int nBudget);                 // 0x409e40
void    BuyRandomStats(Tank* t, int nBudget);                   // 0x409f00
void    BuyRandomStat(Tank* t);                                 // 0x409f40
void    BuyStats(Tank* t, int nBudget);                         // 0x409fb0
void    MaybeBuyPrestige(Tank* t, int n);                       // 0x40a080
void    BuyPrestigeUpTo(Tank* t, int nBudget);                  // 0x40a0d0

// ---------------------------------------------------------------------------
// store.cpp - the store screen (0x426360-0x42dcef)

extern Tank* g_pStoreTank;          // 0x49d408  the tank shopping
extern bool  g_bNetRegistered;      // 0x49c694  the network game is the full version (net module)
extern bool  g_bHideSupply[20];     // 0x49d5d8  hidden from the list by the player
extern bool  g_bHideUpgrade[36];    // 0x49d700
extern bool  g_bHideWeapon[51];     // 0x49d730
extern bool  g_bAllWeapons;         // 0x49d774  "All": list hidden items too
extern bool  g_bAllSupplies;        // 0x49d778
extern bool  g_bAllUpgrades;        // 0x49d77c
bool    ShowStore(void);                                        // 0x426360
void    CloseStore(void);                                       // 0x426440
LRESULT CALLBACK StoreWndProc(HWND, UINT, WPARAM, LPARAM);      // 0x426710
void    LoadTankLoadout(int tank);                              // 0x426590
int     TabSelect(int i);                                       // 0x42c8c0  page, -1 reads
int     WeaponSelect(int i);                                    // 0x42ca60  list line, -1 reads
int     SupplySelect(int i);                                    // 0x42cc80
int     UpgradeSelect(int i);                                   // 0x42ceb0

#include "world.h"
#include "objects.h"
#include "render.h"
#include "battle.h"
#include "shots.h"
#include "ai.h"

// round.cpp - game and round flow (0x412460-0x412abf)
void    NewGame(void);                                          // 0x412460
void    StartRound(void);                                       // 0x412510
void    JoinRound(void);                                        // 0x4125d0
void    FirstRound(void);                                       // 0x412610
void    PlaceTanks(void);                                       // 0x4127e0
void    ResetNames(void);                                       // 0x412900
void    ReadyForRound(void);                                    // 0x412960
void    ReadyTank(Tank* t);                                     // 0x412a00  repair, aim, weapon

// ---------------------------------------------------------------------------
// bignum.cpp - 96-bit unsigned numbers for the key check (0x401000-0x40180f)
struct BigNum {
    DWORD d[3];                     // low dword first; worked as six 16-bit limbs
    BigNum() {}
    BigNum(DWORD v) { d[0] = v; d[1] = 0; d[2] = 0; }
    void   FromHex(const char* s);                              // 0x401000  "0x..."
    BigNum Add(const BigNum& o) const;                          // 0x4010d0
    BigNum Sub(const BigNum& o) const;                          // 0x401140
    BigNum Mul(const BigNum& o) const;                          // 0x4011c0  low 96 bits
    BigNum Shl(int n) const;                                    // 0x401290
    bool   Equal(const BigNum& o) const;                        // 0x401340
    bool   Greater(const BigNum& o) const;                      // 0x401370  this > o
    bool   GreaterEq(const BigNum& o) const;                    // 0x4013b0
    bool   LessThan(int n) const;                               // 0x4013f0
    BigNum Mod(const BigNum& m) const;                          // 0x401430
    BigNum Div(const BigNum& m) const;                          // 0x401520
    int    BitLength(void) const;                               // 0x4016b0
    bool   Bit(int i) const;                                    // 0x4016f0
};
BigNum  ModPow(BigNum base, BigNum e, BigNum m);                // 0x401730

// ---------------------------------------------------------------------------
// settings.cpp - Blast.ini, key check, saves, hot-seat switching, cheats (0x439d90-0x43b4ef)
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
extern NetPlayer g_NetPlayers[8];   // 0x49e220
extern char g_szOwnerName[0x80];    // 0x49dee8
#ifdef BD_ORIGINAL
extern char g_szOwnerCallsign[0x18];    // 0x49df68
extern char g_szBlastNet[0x10];         // 0x49df80  "www.FFIends.com" (QUIRK: a longer ini value overflows)
#else
extern char g_szOwnerCallsign[0x20];    // WIN11: room for the 0x20 chars the owner page allows
extern char g_szBlastNet[0x80];         // WIN11: room for a longer server name
#endif
extern char g_szOwnerRegkey[0x80];  // 0x49df90
extern char g_szOwnerAddr1[0x80];   // 0x49e010
extern char g_szOwnerAddr2[0x80];   // 0x49e090
extern char* g_szHome;              // 0x49e110  computer name the settings belong to
extern char* g_szIniPath;           // 0x49e120
void    LoadSettings(void);                                     // 0x439d90
void    SaveSettings(void);                                     // 0x43a070
bool    CheckRegkey(void);                                      // 0x43a240
bool    SaveGame(void);                                         // 0x43a6e0  asks for a file, saves
bool    LoadGame(void);                                         // 0x43a780  asks for a file, loads it
void    InitNetPlayers(void);                                   // 0x43a900
void    SwitchStorePlayer(Container* c, int tank);              // 0x43a950  hot seat: store state per player
void    SwitchBattlePlayer(Container* c, int tank);             // 0x43ac40  hot seat: view per player
void    CheatKey(char c);                                       // 0x43ad80  collects typed keys for CheckCheatCode
void    CheckCheatCode(char* s);                                // 0x43ade0

#include "net.h"
// shared state
extern int  g_nScreenMode;          // 0x49c690  SCREEN_* (entry.cpp)
extern int  g_nLocalTank;           // 0x49c68c  the tank of this computer's player (entry.cpp)
extern const char* g_szAiNames[8];  // 0x453760  "Ai Gene", "ai Bert", ... (entry.cpp)
extern Container* g_pScreen;        // 0x49dcc8  root container of the current screen (net.cpp)
extern int  g_tScreenChange;        // 0x49d5ac  time() when the entry or battle screen was last left (net.cpp)

#endif
