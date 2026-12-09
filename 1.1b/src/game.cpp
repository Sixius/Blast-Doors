// game.cpp - resetting a battle, saving and loading a game, and the shot log (original module
// 0x402610-0x402c1f).

#include <windows.h>
#include <commdlg.h>
#include <stdio.h>
#include "blast.h"
#include "battle.h"
#include "infopanel.h"
#include "input.h"
#include "player.h"
#include "entry.h"
#include "store.h"
#include "shot.h"
#include "gamedata.h"
#include "clock.h"
#include "present.h"

int     g_bNewTurn = 1;             // 0x432030  the human's turn timer restarts on the next frame
static char s_szFile[0x108];        // 0x439a28
static char s_szFileTitle[0x110];   // 0x439b30
int     g_n4885e8;                  // 0x4885e8  cleared for each battle, never read by known code
int     g_n4885ec;                  // 0x4885ec  likewise

// 0x402610  sets everything up for a new battle (round)
void ResetBattle(void)
{
    g_nPanelPage = -1;
    g_nPanelTarget = -1;
    g_nPanelSlide = 0;
    g_bPanelUp = 0;
    g_nWeaponScroll = 0;
    g_nWeaponMark = 0;
    g_nWeaponScrollMax = 0;
    g_nGravity = 10;
    g_n4885e8 = 0;
    g_n4885ec = 0;
    int edge = g_nTerrainEdge;
    if (edge == 4)                  // surprise me
        edge = (int)bd_rand() % 4;
    g_nEdgeType = edge;
    g_nViewAngle = 0;
    g_nViewTilt = 45;
    g_n489268 = 0;
    g_bFireCover = 0;
    g_bNewTurn = 1;
    g_n489200 = 0;
    HumanBackIn();
    g_nShotsFlying = 0;
    g_nSparklers = 0;
    g_nViewCosA = g_nCos1024[g_nViewAngle];
    g_nViewSinA = g_nSin1024[g_nViewAngle];
    g_nViewCosT = g_nCos1024[g_nViewTilt];
    g_nViewSinT = g_nSin1024[g_nViewTilt];
    memset(g_Shots, 0, 0x401 * 4);  // QUIRK: 0x1004 bytes, the shots and 4 bytes past them
}

// 0x402710
void StartTicks(void)
{
    g_dwLastTick = Clock_Elapsed(g_pClock);
}

// 0x402730
BOOL WriteBytes(HANDLE h, LPCVOID p, DWORD n)
{
    DWORD want = n;
    WriteFile(h, p, n, &n, NULL);
    return n == want;
}

// 0x402760
BOOL ReadBytes(HANDLE h, LPVOID p, DWORD n)
{
    DWORD want = n;
    ReadFile(h, p, n, &n, NULL);
    return n == want;
}

// 0x402790  a save game: the game settings and the players
int SaveGameData(HANDLE h)
{
    WriteBytes(h, &g_nProfile, 4);
    WriteBytes(h, &g_nOpponents, 4);
    WriteBytes(h, &g_nHumans, 4);
    WriteBytes(h, &g_nPlayers, 4);
    WriteBytes(h, &g_nStartMoney, 4);
    WriteBytes(h, &g_nTerrainEdge, 4);
    WriteBytes(h, &g_nRoundsChoice, 4);
    WriteBytes(h, &g_nBrains, 4);
    WriteBytes(h, &g_nTeamwork, 4);
    WriteBytes(h, &g_nRound, 4);
    WriteBytes(h, g_szPlayerName, 0x20);
    WriteBytes(h, g_Players, 0x650);
    return 0;
}

// 0x402860
int LoadGameData(HANDLE h)
{
    ReadBytes(h, &g_nProfile, 4);
    ReadBytes(h, &g_nOpponents, 4);
    ReadBytes(h, &g_nHumans, 4);
    ReadBytes(h, &g_nPlayers, 4);
    ReadBytes(h, &g_nStartMoney, 4);
    ReadBytes(h, &g_nTerrainEdge, 4);
    ReadBytes(h, &g_nRoundsChoice, 4);
    ReadBytes(h, &g_nBrains, 4);
    ReadBytes(h, &g_nTeamwork, 4);
    ReadBytes(h, &g_nRound, 4);
    ReadBytes(h, g_szPlayerName, 0x20);
    ReadBytes(h, g_Players, 0x650);
    return 0;
}

// 0x402930
void InitFileDialog(HWND hWnd, OPENFILENAMEA* ofn)
{
    memset(ofn, 0, 0x4c);
    ofn->lStructSize = 0x4c;        // the Windows 95 OPENFILENAME
    ofn->hwndOwner = hWnd;
    ofn->lpstrFilter = "Blast Doors save game\0*.sav\0";
    ofn->nMaxFile = 0x104;
    ofn->nMaxFileTitle = 0x200;     // QUIRK: the title buffer is 0x110 bytes
    ofn->lpstrDefExt = "*.sav";     // QUIRK: should be "sav"
}

// The dialogs' frame: the 0x4c-byte OPENFILENAME, then the current directory saved over the
// call (the dialogs can change it).
struct FileDialog {
    OPENFILENAMEA ofn;
    char dir[0x104];
};

// 0x402970
int SaveGameDialog(void)
{
    FileDialog d;
    InitFileDialog(g_hWnd, &d.ofn);
    d.ofn.lpstrFile = s_szFile;
    d.ofn.lpstrFileTitle = s_szFileTitle;
    GetCurrentDirectoryA(0x104, d.dir);
    BOOL ok = GetSaveFileNameA(&d.ofn);
    SetCurrentDirectoryA(d.dir);
    if (!ok)
        return 0;
    HANDLE h = CreateFileA(s_szFile, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL,
                           NULL);
    if (h == INVALID_HANDLE_VALUE) {
        MessageBoxA(g_hWnd, "Can't save game.", "FILE ERROR", 0);
        return 0;
    }
    SaveGameData(h);
    CloseHandle(h);
    return 1;
}

// 0x402a40
int LoadGameDialog(void)
{
    FileDialog d;
    InitFileDialog(g_hWnd, &d.ofn);
    d.ofn.lpstrFile = s_szFile;
    d.ofn.lpstrFileTitle = s_szFileTitle;
    d.ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST;    // 0x1004
    GetCurrentDirectoryA(0x104, d.dir);
    BOOL ok = GetOpenFileNameA(&d.ofn);
    SetCurrentDirectoryA(d.dir);
    if (!ok)
        return 0;
    HANDLE h = CreateFileA(s_szFile, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING,
                           FILE_ATTRIBUTE_NORMAL, NULL);
    if (h == INVALID_HANDLE_VALUE) {
        MessageBoxA(g_hWnd, "Can't load game.", "FILE ERROR", 0);
        return 0;
    }
    LoadGameData(h);
    CloseHandle(h);
    return 1;
}

// 0x402b10  chat code shot1111: writes the shots in flight (sparklers left out) to shotfile.txt
void Debug_LogShot(void)
{
    FILE* f = fopen("shotfile.txt", "w");
    for (Shot* s = g_Shots; s < g_Shots + NUM_SHOTS; s++) {
        if (s->state == SS_FREE || s->state == 4)
            continue;
        fprintf(f, "\n%s %d %s %d\n", g_Weapons[s->weapon].name, s->color,
                g_Players[s->owner].name, s->state);
        fprintf(f, "XYZ: %d %d %d\n", s->x, s->y, s->z);
        fprintf(f, "DXYZ: %d %d %d\n", s->vx, s->vy, s->vz);
        fprintf(f, "OXYZ: %d %d %d\n", s->x0, s->y0, s->z0);
        fprintf(f, "ODXYZ: %d %d %d\n", s->vx0, s->vy0, s->vz0);
        fprintf(f, "Ticks: %d %d %d %d\n", s->launch, s->blastTime, s->ticks, s->tick);
    }
    fclose(f);
}
