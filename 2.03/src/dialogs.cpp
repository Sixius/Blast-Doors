// dialogs.cpp - the small dialogs of Blast Doors (original module 0x41c210-0x41ed5f):
// load / save game, options (volumes, Quit), message boxes, Yes / No and the address prompt.
//
// They are widget Dialogs (widget.h) shown on the current screen's root container. Each
// dialog has its own picture in Art/ that is loaded when it opens and released when it
// closes. Its parts are Sprites cut from that picture; they are static initialisers, defined
// here in the original's order, between the functions that use them.
//
// The Dialog constructor is inline, so every "new Dialog(...)" below is expanded in place in
// the original, just as written.

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "blast.h"
#include "widget.h"
#include "sound.h"

// ===========================================================================
// Load / save game (Art/LoadDlg.bmp)

static IDirectDrawSurface* s_lpDDSLoad;     // 0x49c4f4
static Dialog*  s_pLoadDlg;                 // 0x49c4f8
static bool     s_bLoadOk;                  // 0x49c478  Load / Save pressed (not Cancel)
static char*    s_pSaveNames;               // 0x49c494  s_nSaves names of 32 chars
static int      s_nSaves;                   // 0x49c488
static int      s_nSaveSel = -1;            // 0x49c4dc  selected line of the list
static char     s_szSaveName[32] = "Default.sav";   // 0x453de0  the name being edited

static Sprite* s_sprLoadBack   = new Sprite(&s_lpDDSLoad, 0, 0, 300, 0x118);          // 0x49c47c
static Sprite* s_sprLoadCancel = new Sprite(&s_lpDDSLoad, 0xd2, 0x118, 0x59, 0x13);   // 0x49c470
static Sprite* s_sprLoadSave   = new Sprite(&s_lpDDSLoad, 0x96, 0x118, 0x3b, 0x13);   // 0x49c4d0
static Sprite* s_sprLoadLoad   = new Sprite(&s_lpDDSLoad, 0x5a, 0x118, 0x3b, 0x13);   // 0x49c4bc
static Sprite* s_sprLoadDelete = new Sprite(&s_lpDDSLoad, 0, 0x118, 0x59, 0x13);      // 0x49c4a4
static Sprite* s_sprLoadList   = new Sprite(&s_lpDDSLoad, 10, 10, 0x118, 0xd7);       // 0x49c498
static Sprite* s_sprLoadName   = new Sprite(&s_lpDDSLoad, 10, 0xe6, 0xd2, 0x14);      // 0x49c45c

static void LoadCancelClick(Button* b);     // 0x41cd50
static void LoadOkClick(Button* b);         // 0x41cd70
static void LoadDeleteClick(Button* b);     // 0x41cd90
static int  SaveListText(int i, char* out); // 0x41cdd0
static int  SaveListSelect(int i);          // 0x41ce30

// 0x41c600  asks for a saved game to load. Copies the name into name (at least 32 chars) and
// returns true for Load, false for Cancel or if a dialog is already open.
// QUIRK: the name is copied out even after Cancel; the callers ignore it then.
bool LoadGameDialog(char* name)
{
    if (g_pScreen == NULL || s_pLoadDlg != NULL)
        return false;
    s_bLoadOk = false;
    s_pLoadDlg = new Dialog(s_sprLoadBack, 0xaa, 0x5a, NULL);
    Widget* w = new Button(s_sprLoadCancel, 200, 0xff, LoadCancelClick);
    s_pLoadDlg->AddChild(w, w->x + s_pLoadDlg->x, w->y + s_pLoadDlg->y);
    w = new Button(s_sprLoadLoad, 0xe6, 0xe6, LoadOkClick);
    s_pLoadDlg->AddChild(w, w->x + s_pLoadDlg->x, w->y + s_pLoadDlg->y);
    w = new Button(s_sprLoadDelete, 10, 0xff, LoadDeleteClick);
    s_pLoadDlg->AddChild(w, s_pLoadDlg->x + w->x, s_pLoadDlg->y + w->y);
    w = new ScrollList(s_sprLoadList, 10, 10, SaveListText, SaveListSelect);
    s_pLoadDlg->AddChild(w, s_pLoadDlg->x + w->x, s_pLoadDlg->y + w->y);
    Label* l = new Label(s_sprLoadName, 10, 0xe6, s_szSaveName, 0x20, 0);
    l->font = g_hfFixedsys9;
    s_pLoadDlg->AddChild(l, s_pLoadDlg->x + l->x, s_pLoadDlg->y + l->y);
    if (s_lpDDSLoad == NULL)
        s_lpDDSLoad = LoadBitmapFile("Art/LoadDlg.bmp");
    ScanSaveFiles();
    g_pScreen->AddChild(s_pLoadDlg);
    s_pLoadDlg->RunModal();
    strcpy(name, s_szSaveName);
    return s_bLoadOk;
}

// 0x41c8f0  the same dialog with a Save button in place of Load.
bool SaveGameDialog(char* name)
{
    if (g_pScreen == NULL || s_pLoadDlg != NULL)
        return false;
    s_bLoadOk = false;
    s_pLoadDlg = new Dialog(s_sprLoadBack, 0xaa, 0x5a, NULL);
    Widget* w = new Button(s_sprLoadCancel, 200, 0xff, LoadCancelClick);
    s_pLoadDlg->AddChild(w, s_pLoadDlg->x + w->x, s_pLoadDlg->y + w->y);
    w = new Button(s_sprLoadSave, 0xe6, 0xe6, LoadOkClick);
    s_pLoadDlg->AddChild(w, s_pLoadDlg->x + w->x, s_pLoadDlg->y + w->y);
    w = new Button(s_sprLoadDelete, 10, 0xff, LoadDeleteClick);
    s_pLoadDlg->AddChild(w, s_pLoadDlg->x + w->x, s_pLoadDlg->y + w->y);
    w = new ScrollList(s_sprLoadList, 10, 10, SaveListText, SaveListSelect);
    s_pLoadDlg->AddChild(w, s_pLoadDlg->x + w->x, s_pLoadDlg->y + w->y);
    Label* l = new Label(s_sprLoadName, 10, 0xe6, s_szSaveName, 0x20, 0);
    l->font = g_hfFixedsys9;
    s_pLoadDlg->AddChild(l, s_pLoadDlg->x + l->x, s_pLoadDlg->y + l->y);
    if (s_lpDDSLoad == NULL)
        s_lpDDSLoad = LoadBitmapFile("Art/LoadDlg.bmp");
    ScanSaveFiles();
    g_pScreen->AddChild(s_pLoadDlg);
    s_pLoadDlg->RunModal();
    strcpy(name, s_szSaveName);
    return s_bLoadOk;
}

// 0x41cbe0  lists Saves/*.sav: counts the files, then reads their names (up to 31 chars).
void ScanSaveFiles(void)
{
    WIN32_FIND_DATAA fd;
    if (s_pSaveNames != NULL) {
        free(s_pSaveNames);
        s_pSaveNames = NULL;
    }
    s_nSaves = 0;
    s_nSaveSel = -1;
    HANDLE h = FindFirstFileA("Saves/*.sav", &fd);
    if (h == INVALID_HANDLE_VALUE)
        return;
    s_nSaves = 1;
    while (FindNextFileA(h, &fd))
        s_nSaves++;
    FindClose(h);
    s_pSaveNames = (char*)malloc(s_nSaves * 32);
    memset(s_pSaveNames, 0, s_nSaves * 32);
    h = FindFirstFileA("Saves/*.sav", &fd);
    if (h == INVALID_HANDLE_VALUE)
        return;
    for (int i = 0; i < s_nSaves; i++) {
        char* dst = s_pSaveNames + i * 32;
        strncpy(dst, fd.cFileName, 31);
        dst[31] = '\0';
        if (!FindNextFileA(h, &fd))
            break;
    }
    FindClose(h);
}

// 0x41cd10  the dialog has closed: free its picture and the list.
static void CloseLoadDialog(Container*)
{
    if (s_lpDDSLoad != NULL) {
        s_lpDDSLoad->Release();
        s_lpDDSLoad = NULL;
    }
    if (s_pSaveNames != NULL) {
        free(s_pSaveNames);
        s_pSaveNames = NULL;
    }
    s_nSaves = 0;
    s_pLoadDlg = NULL;
}

// 0x41cd50
static void LoadCancelClick(Button* b)
{
    s_bLoadOk = false;
    b->parent->StartShowHide(CloseLoadDialog);
}

// 0x41cd70
static void LoadOkClick(Button* b)
{
    s_bLoadOk = true;
    b->parent->StartShowHide(CloseLoadDialog);
}

// 0x41cd90  deletes the named file, without asking, and clears the name.
static void LoadDeleteClick(Button*)
{
    char path[256];
    sprintf(path, "Saves/%s", s_szSaveName);
    FileDelete(path);
    ScanSaveFiles();
    s_szSaveName[0] = '\0';
}

// 0x41cdd0  the list's text: line i into out; returns i, -1 past the end, or the number of
// lines when asked with i < 0 or no buffer.
static int SaveListText(int i, char* out)
{
    if (i < 0 || out == NULL)
        return s_nSaves;
    out[0] = '\0';
    if (i >= s_nSaves)
        return -1;
    strcpy(out, s_pSaveNames + i * 32);
    return i;
}

// 0x41ce30  a click on line i puts its name in the edit field. Returns the selected line.
static int SaveListSelect(int i)
{
    if (i < 0)
        return s_nSaveSel;
    if (i >= s_nSaves)
        return s_nSaveSel;
    strcpy(s_szSaveName, s_pSaveNames + i * 32);
    s_nSaveSel = i;
    return i;
}

// ===========================================================================
// Options (Art/OptsDlg.bmp). The picture has two versions of the dialog: the top one with
// Quit and Done (in a game), the bottom one with Done only.

static IDirectDrawSurface* s_lpDDSOpts;     // 0x49c4fc
static Dialog*  s_pOptsDlg;                 // 0x49c500
static bool     s_bOptsCanQuit;             // 0x49c4a0
static int*     s_pVolumeDrag;              // 0x49c50c  the level being dragged; NULL: none

static Sprite* s_sprOptsQuitBack = new Sprite(&s_lpDDSOpts, 0, 0, 0x140, 0xd0);       // 0x49c4d4
static Sprite* s_sprOptsBack     = new Sprite(&s_lpDDSOpts, 0, 0xd0, 0x140, 0xb4);    // 0x49c4d8
static Sprite* s_sprOptsQuit     = new Sprite(&s_lpDDSOpts, 0x96, 0x81, 0x9f, 0x1e);  // 0x49c4e4
static Sprite* s_sprOptsQuitDone = new Sprite(&s_lpDDSOpts, 0x96, 0xa3, 0x9f, 0x1e);  // 0x49c4e8
static Sprite* s_sprOptsDone     = new Sprite(&s_lpDDSOpts, 0x96, 0x152, 0x9f, 0x1e); // 0x49c460
static Sprite* s_sprSoundOff     = new Sprite(&s_lpDDSOpts, 0x5a, 0x2d, 0x22, 0x12);  // 0x49c490
static Sprite* s_sprSoundFull    = new Sprite(&s_lpDDSOpts, 0x109, 0x2d, 0x22, 0x12); // 0x49c468
static Sprite* s_sprVoiceOff     = new Sprite(&s_lpDDSOpts, 0x5a, 0x44, 0x22, 0x12);  // 0x49c46c
static Sprite* s_sprVoiceFull    = new Sprite(&s_lpDDSOpts, 0x109, 0x44, 0x22, 0x12); // 0x49c4b4
static Sprite* s_sprMusicOff     = new Sprite(&s_lpDDSOpts, 0x5a, 0x5b, 0x22, 0x12);  // 0x49c464
static Sprite* s_sprMusicFull    = new Sprite(&s_lpDDSOpts, 0x109, 0x5b, 0x22, 0x12); // 0x49c4cc

static void OptsQuitClick(Button* b);       // 0x41d990
static void OptsDoneClick(Button* b);       // 0x41d9c0
static void SoundOffClick(Button*);         // 0x41da10
static void SoundFullClick(Button*);        // 0x41da20
static void VoiceOffClick(Button*);         // 0x41da30
static void VoiceFullClick(Button*);        // 0x41da40
static void MusicOffClick(Button*);         // 0x41da50
static void MusicFullClick(Button*);        // 0x41da60
static bool DrawVolumeBars(Container*);     // 0x41dc20
static bool VolumeDown(int x, int y);       // 0x41dd60
static bool VolumeUp(int x, int y);         // 0x41ddb0
static bool VolumeMove(int x, int y);       // 0x41ddc0

// 0x41d490  opens the options dialog; canQuit adds "Quit" (from a game). In a network game
// it is not modal, so the game goes on behind it; otherwise it waits for the dialog, and
// the time spent in it is added to the paused time so the game clock does not jump.
void ShowOptions(bool canQuit)
{
    if (g_pScreen == NULL || s_pOptsDlg != NULL)
        return;
    DWORD start = GetTickCount();
    s_bOptsCanQuit = canQuit;
    Widget* w;
    if (!canQuit) {
        s_pOptsDlg = new Dialog(s_sprOptsBack, 0xa0, 0x96, NULL);
        w = new Button(s_sprOptsDone, 0x96, 0x82, OptsDoneClick);
    } else {
        s_pOptsDlg = new Dialog(s_sprOptsQuitBack, 0xa0, 0x88, NULL);
        w = new Button(s_sprOptsQuit, OptsQuitClick);
        s_pOptsDlg->AddChild(w, w->x + s_pOptsDlg->x, w->y + s_pOptsDlg->y);
        w = new Button(s_sprOptsQuitDone, OptsDoneClick);
    }
    s_pOptsDlg->AddChild(w, s_pOptsDlg->x + w->x, s_pOptsDlg->y + w->y);
    w = new Button(s_sprSoundOff, SoundOffClick);
    s_pOptsDlg->AddChild(w, s_pOptsDlg->x + w->x, s_pOptsDlg->y + w->y);
    w = new Button(s_sprSoundFull, SoundFullClick);
    s_pOptsDlg->AddChild(w, s_pOptsDlg->x + w->x, s_pOptsDlg->y + w->y);
    w = new Button(s_sprVoiceOff, VoiceOffClick);
    s_pOptsDlg->AddChild(w, s_pOptsDlg->x + w->x, s_pOptsDlg->y + w->y);
    w = new Button(s_sprVoiceFull, VoiceFullClick);
    s_pOptsDlg->AddChild(w, s_pOptsDlg->x + w->x, s_pOptsDlg->y + w->y);
    w = new Button(s_sprMusicOff, MusicOffClick);
    s_pOptsDlg->AddChild(w, s_pOptsDlg->x + w->x, s_pOptsDlg->y + w->y);
    w = new Button(s_sprMusicFull, MusicFullClick);
    s_pOptsDlg->AddChild(w, s_pOptsDlg->x + w->x, s_pOptsDlg->y + w->y);
    // the three bars: an invisible container that takes the mouse
    w = new Container(0x7d, 0x2d, 0x8c, 0x42, DrawVolumeBars, VolumeDown, VolumeUp, VolumeMove);
    s_pOptsDlg->AddChild(w, s_pOptsDlg->x + w->x, s_pOptsDlg->y + w->y);
    if (s_lpDDSOpts == NULL)
        s_lpDDSOpts = LoadBitmapFile("Art/OptsDlg.bmp");
    DrawVolumeBars(NULL);
    g_pScreen->AddChild(s_pOptsDlg);
    if (g_bNetGame) {
        s_pOptsDlg->StartShowHide(NULL);
        return;
    }
    s_pOptsDlg->RunModal();
    DWORD now = GetTickCount();
    g_dwTurnStart += now - start;
    g_dwShotFrame = now / 60;
}

// 0x41d960  the dialog has closed
static void CloseOptions(Container*)
{
    if (s_lpDDSOpts != NULL) {
        s_lpDDSOpts->Release();
        s_lpDDSOpts = NULL;
    }
    s_pOptsDlg = NULL;
}

// 0x41d9e0  closed with Quit: tell the game window to leave the game
static void OptsQuitDone(Container* c)
{
    CloseOptions(c);
    PostMessageA(g_hWnd, WM_BD_QUITGAME, 0, 0);
}

// 0x41d990
static void OptsQuitClick(Button* b)
{
    if (AskYesNo("Are you SURE you want to Quit?"))
        b->parent->StartShowHide(OptsQuitDone);
}

// 0x41d9c0
static void OptsDoneClick(Button* b)
{
    b->parent->StartShowHide(CloseOptions);
}

// 0x41da10 - 0x41da60  the off and full buttons at either end of the bars
static void SoundOffClick(Button*)  { g_nSoundLevel = 0; }
static void SoundFullClick(Button*) { g_nSoundLevel = 100; }
static void VoiceOffClick(Button*)  { g_nVoiceLevel = 0; }
static void VoiceFullClick(Button*) { g_nVoiceLevel = 100; }
static void MusicOffClick(Button*)  { SetMusicLevel(0); }
static void MusicFullClick(Button*) { SetMusicLevel(100); }

static Sprite* s_sprVolumeBar   = new Sprite(&s_lpDDSOpts, 0, 0x184, 0x8c, 0x14);     // 0x49c4c8
static Sprite* s_sprBarsTop     = new Sprite(&s_lpDDSOpts, 0x7d, 0x2d, 0x8c, 0x42);   // 0x49c4a8
static Sprite* s_sprBarsBottom  = new Sprite(&s_lpDDSOpts, 0x7d, 0xfd, 0x8c, 0x42);   // 0x49c480

// 0x41dc20  the bars' poll function: draws the three levels into the dialog's own picture.
// It first copies the empty bars over from the other half of the picture (both halves have
// the same bars), then draws the lit part of each, 7 pixels for every 5 points.
// Returns false: the dialog redraws itself anyway.
static bool DrawVolumeBars(Container*)
{
    int bx = s_sprVolumeBar->x;
    int by = s_sprVolumeBar->y;
    int bottom = s_sprVolumeBar->h + by;
    int base = s_bOptsCanQuit ? 0x2d : 0xfd;
    if (!s_bOptsCanQuit)
        s_sprBarsTop->Draw(s_lpDDSOpts, 0x7d, 0xfd);
    else
        s_sprBarsBottom->Draw(s_lpDDSOpts, 0x7d, 0x2d);
    RECT rc;
    SetRect(&rc, bx, by, g_nSoundLevel / 5 * 7 + bx, bottom);
    s_sprVolumeBar->DrawPart(s_lpDDSOpts, rc, 0x7d, base);
    SetRect(&rc, bx, by, g_nVoiceLevel / 5 * 7 + bx, bottom);
    s_sprVolumeBar->DrawPart(s_lpDDSOpts, rc, 0x7d, base + 0x17);
    SetRect(&rc, bx, by, g_nMusicLevel / 5 * 7 + bx, bottom);
    s_sprVolumeBar->DrawPart(s_lpDDSOpts, rc, 0x7d, base + 0x2e);
    return false;
}

// 0x41dd60  a press on a bar picks the level to drag (the gaps between bars pick none)
static bool VolumeDown(int, int y)
{
    if (y < 0x14) {
        s_pVolumeDrag = &g_nSoundLevel;
        return true;
    }
    if (y >= 0x17 && y < 0x2b) {
        s_pVolumeDrag = &g_nVoiceLevel;
        return true;
    }
    if (y >= 0x2e) {
        s_pVolumeDrag = &g_nMusicLevel;
        return true;
    }
    s_pVolumeDrag = NULL;
    return false;
}

// 0x41ddb0
static bool VolumeUp(int, int)
{
    s_pVolumeDrag = NULL;
    return false;
}

// 0x41ddc0  dragging sets the level from x, in steps of 5. The music level goes through
// SetMusicLevel so the MIDI volume follows.
static bool VolumeMove(int x, int)
{
    int* p = s_pVolumeDrag;
    if (p == NULL)
        return false;
    int level = (x + 3) / 7 * 5;
    if (level > 100)
        level = 100;
    else if (level < 0)
        level = 0;
    if (p == &g_nMusicLevel) {
        SetMusicLevel(level);
        return true;
    }
    *p = level;
    return true;
}

// ===========================================================================
// Message boxes and Yes / No (Art/OkayDlg.bmp). The picture is shared by any number of
// open boxes and counted.

static IDirectDrawSurface* s_lpDDSOkay;     // 0x49c510
static int      s_nOkayRefs;                // 0x49c514
static Dialog*  s_pYesNoDlg;                // 0x49c518
static bool     s_bYes;                     // 0x49c474

static Sprite* s_sprOkayBack = new Sprite(&s_lpDDSOkay, 0, 0, 0x140, 0x93);           // 0x49c4ac
static Sprite* s_sprOkayText = new Sprite(&s_lpDDSOkay, 0x14, 0x23, 0xe6, 0x7d);      // 0x49c4e0
static Sprite* s_sprOkayOk   = new Sprite(&s_lpDDSOkay, 0x140, 0, 0x2d, 0x2d);        // 0x49c49c
static Sprite* s_sprOkayYes  = new Sprite(&s_lpDDSOkay, 0x140, 0x2d, 0x2d, 0x2d);     // 0x49c4c0
static Sprite* s_sprOkayNo   = new Sprite(&s_lpDDSOkay, 0x140, 0x5a, 0x2d, 0x2d);     // 0x49c48c

static void OkayClick(Button* b);           // 0x41e690
static void YesClick(Button* b);            // 0x41e6b0
static void NoClick(Button* b);             // 0x41e6d0

// 0x41e0f0  a message that closes itself after 15 seconds
void ShowMessage(const char* text)
{
    ShowMessageFor(text, 15);
}

// 0x41e100  a message box that does not wait: it opens at a random place, so several can be
// seen at once, and closes itself after secs seconds or at OK.
// QUIRK: when it times out it closes without OkayDone, so the picture's count never drops
// and Art/OkayDlg.bmp stays loaded from then on.
void ShowMessageFor(const char* text, int secs)
{
    if (g_pScreen == NULL)
        return;
    int rx = bd_rand() & 0xff;
    int ry = bd_rand() & 0xff;
    Dialog* d = new Dialog(s_sprOkayBack, rx + 0x20, ry + 0x26, NULL);
    d->timeout = secs * 1000;
    Widget* w = new Button(s_sprOkayOk, 0x109, 0x5c, OkayClick);
    d->AddChild(w, w->x + d->x, w->y + d->y);
    Label* l = new Label(s_sprOkayText, StrDup(text), 0, LABEL_WORDBREAK | LABEL_READONLY | LABEL_OWNTEXT);
    l->color = g_crWhite;
    l->font = g_hfFixedsys9;
    d->AddChild(l, l->x + d->x, l->y + d->y);
    AddOkayRef();
    g_pScreen->AddChild(d);
    d->StartShowHide(NULL);
}

// 0x41e2a0  a message box that waits for OK, in yellow, in the middle of the screen
void ShowMessageModal(const char* text)
{
    if (g_pScreen == NULL)
        return;
    Dialog* d = new Dialog(s_sprOkayBack, 0xa0, 0xa6, NULL);
    Widget* w = new Button(s_sprOkayOk, 0x109, 0x5c, OkayClick);
    d->AddChild(w, w->x + d->x, w->y + d->y);
    Label* l = new Label(s_sprOkayText, StrDup(text), 0, LABEL_WORDBREAK | LABEL_READONLY | LABEL_OWNTEXT);
    l->color = g_crYellow;
    l->font = g_hfFixedsys9;
    d->AddChild(l, l->x + d->x, l->y + d->y);
    AddOkayRef();
    g_pScreen->AddChild(d);
    d->RunModal();
}

// 0x41e410  asks a Yes / No question and waits. Returns true for Yes; false for No or if a
// question is already open.
bool AskYesNo(const char* text)
{
    if (g_pScreen == NULL || s_pYesNoDlg != NULL)
        return false;
    s_pYesNoDlg = new Dialog(s_sprOkayBack, 0xa0, 0xa6, NULL);
    Widget* w = new Button(s_sprOkayYes, 0x109, 0x2a, YesClick);
    s_pYesNoDlg->AddChild(w, w->x + s_pYesNoDlg->x, w->y + s_pYesNoDlg->y);
    w = new Button(s_sprOkayNo, 0x109, 0x5c, NoClick);
    s_pYesNoDlg->AddChild(w, w->x + s_pYesNoDlg->x, w->y + s_pYesNoDlg->y);
    Label* l = new Label(s_sprOkayText, StrDup(text), 0, LABEL_WORDBREAK | LABEL_READONLY | LABEL_OWNTEXT);
    l->color = g_crYellow;
    l->font = g_hfFixedsys9;
    s_pYesNoDlg->AddChild(l, s_pYesNoDlg->x + l->x, s_pYesNoDlg->y + l->y);
    AddOkayRef();
    g_pScreen->AddChild(s_pYesNoDlg);
    s_pYesNoDlg->RunModal();
    return s_bYes;
}

// 0x41e610  loads the picture for the first box, counts the others
void AddOkayRef(void)
{
    if (s_lpDDSOkay == NULL) {
        s_lpDDSOkay = LoadBitmapFile("Art/OkayDlg.bmp");
        s_nOkayRefs = 1;
        return;
    }
    s_nOkayRefs++;
}

// 0x41e640  a box has closed: release the picture after the last one
void ReleaseOkayRef(Container*)
{
    s_nOkayRefs--;
    if (s_nOkayRefs < 1 && s_lpDDSOkay != NULL) {
        s_lpDDSOkay->Release();
        s_lpDDSOkay = NULL;
    }
}

// 0x41e670
static void YesNoDone(Container* c)
{
    ReleaseOkayRef(c);
    s_pYesNoDlg = NULL;
}

// 0x41e690
static void OkayClick(Button* b)
{
    b->parent->StartShowHide(ReleaseOkayRef);
}

// 0x41e6b0
static void YesClick(Button* b)
{
    s_bYes = true;
    b->parent->StartShowHide(YesNoDone);
}

// 0x41e6d0
static void NoClick(Button* b)
{
    s_bYes = false;
    b->parent->StartShowHide(YesNoDone);
}

// ===========================================================================
// Address prompt (Art/AddrDlg.bmp): a title and one edit line, for the network address.

static IDirectDrawSurface* s_lpDDSAddr;     // 0x49c51c
static Dialog*  s_pAddrDlg;                 // 0x49c520
static bool     s_bAddrOk;                  // 0x49c4b0

static Sprite* s_sprAddrBack   = new Sprite(&s_lpDDSAddr, 0, 0, 0x140, 100);          // 0x49c4c4
static Sprite* s_sprAddrOk     = new Sprite(&s_lpDDSAddr, 0xfe, 0x24, 0x2c, 0x2c);    // 0x49c484
static Sprite* s_sprAddrCancel = new Sprite(&s_lpDDSAddr, 0x12d, 3, 0xf, 0xf);        // 0x49c4ec
static Sprite* s_sprAddrTitle  = new Sprite(&s_lpDDSAddr, 4, 4, 0xf0, 0xe);           // 0x49c4f0
static Sprite* s_sprAddrEdit   = new Sprite(&s_lpDDSAddr, 0x20, 0x31, 0xca, 0x10);    // 0x49c4b8

static void AddrOkClick(Button* b);         // 0x41ec30
static void AddrCancelClick(Button* b);     // 0x41ec50

// 0x41e9c0  shows title and lets the player edit buf (maxLen chars) in place. Returns true
// for OK, false for the X or if the prompt is already open.
bool AskAddress(char* title, char* buf, int maxLen)
{
    if (g_pScreen == NULL || s_pAddrDlg != NULL)
        return false;
    s_bAddrOk = true;
    s_pAddrDlg = new Dialog(s_sprAddrBack, 0xa0, 0xbe, NULL);
    Widget* w = new Button(s_sprAddrOk, AddrOkClick);
    s_pAddrDlg->AddChild(w, w->x + s_pAddrDlg->x, w->y + s_pAddrDlg->y);
    w = new Button(s_sprAddrCancel, AddrCancelClick);
    s_pAddrDlg->AddChild(w, w->x + s_pAddrDlg->x, w->y + s_pAddrDlg->y);
    Label* l = new Label(s_sprAddrTitle, title, 0, LABEL_READONLY);
    l->font = g_hfArial15;
    l->color = g_crBlue;
    s_pAddrDlg->AddChild(l, l->x + s_pAddrDlg->x, l->y + s_pAddrDlg->y);
    l = new Label(s_sprAddrEdit, buf, maxLen, 0);
    l->color = RGB(0xff, 0, 0xff);
    l->font = g_hfArial15;
    s_pAddrDlg->AddChild(l, l->x + s_pAddrDlg->x, l->y + s_pAddrDlg->y);
    if (s_lpDDSAddr == NULL)
        s_lpDDSAddr = LoadBitmapFile("Art/AddrDlg.bmp");
    g_pScreen->AddChild(s_pAddrDlg);
    s_pAddrDlg->RunModal();
    return s_bAddrOk;
}

// 0x41ec70  the prompt has closed
static void CloseAddrDialog(Container*)
{
    if (s_lpDDSAddr != NULL) {
        s_lpDDSAddr->Release();
        s_lpDDSAddr = NULL;
    }
    s_pAddrDlg = NULL;
}

// 0x41ec30
static void AddrOkClick(Button* b)
{
    s_bAddrOk = true;
    b->parent->StartShowHide(CloseAddrDialog);
}

// 0x41ec50
static void AddrCancelClick(Button* b)
{
    s_bAddrOk = false;
    b->parent->StartShowHide(CloseAddrDialog);
}

// 0x41eca0 (Dialog::Contains), 0x41ece0 / 0x41ed00 (Dialog's destructor) are the inline
// members of Dialog, emitted here; they are in widget.h.
