// main.cpp - WinMain and the main window procedure (original 0x41bc20, 0x41bf60).

#include "surface.h"
#include "music.h"
#include "store.h"
#include "panel.h"
#include "battle.h"
#include "options.h"
#include "results.h"

// 0x41bc20
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow)
{
    MSG msg;
    g_hInstance = hInstance;
    if (!Game_Init())
        return 0;
    for (;;) {
        // The original polls without ever waiting; the game runs from timer and MIDI callbacks.
        while (!PeekMessageA(&msg, NULL, 0, 0, PM_REMOVE))
            ;
        if (msg.message == WM_QUIT)
            break;
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }
    Game_Shutdown();
    return (int)msg.wParam;
}

// 0x41bf60
LRESULT CALLBACK MainWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg) {
    case WM_ACTIVATE:
        if (LOWORD(wParam) != WA_INACTIVE && g_lpDDSPrimary != NULL) {
            HDC hdc = GetDC(NULL);
            SelectPalette(hdc, g_pPalette->hPal, FALSE);
            RealizePalette(hdc);
            ReleaseDC(NULL, hdc);
            g_pPalette->Attach(g_lpDDSPrimary);
        }
        return DefWindowProcA(hWnd, WM_ACTIVATE, wParam, lParam);

    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;

    case WM_KEYDOWN:
        if (wParam == VK_ESCAPE) {
            ShowOptions(1);
            return 0;
        }
        if (wParam == VK_F12) {
            SaveScreenshot();
            return 0;
        }
        break;

    case WM_CLOSE:
        g_lpDD->RestoreDisplayMode();
        ReleaseDirectDraw();
        DestroyWindow(hWnd);
        return 0;

    case WM_COMMAND:
        if (LOWORD(wParam) == IDM_MUSIC_STOPPED)
            Music_Stop();
        SetChannelVolume(wParam, g_nMusicVolume * 10);     // sic: also for every other command
        break;

    case MMSG_CHANNEL_VOLUME:   // posted by MidiProc when a song changes a channel's volume
        SetChannelVolume(wParam, g_nMusicVolume * 10);
        break;
    }

    switch (g_nScreenMode) {
    case 0:  return DefWindowProcA(hWnd, msg, wParam, lParam);
    case 1:  return EntryWndProc(hWnd, msg, wParam, lParam);
    case 2:  return TitleWndProc(hWnd, msg, wParam, lParam);
    case 3:  return StoreWndProc(hWnd, msg, wParam, lParam);
    case 4:  return BattleWndProc(hWnd, msg, wParam, lParam);
    case 5:  return ResultsWndProc(hWnd, msg, wParam, lParam);
    default: return (LRESULT)hWnd;
    }
}
