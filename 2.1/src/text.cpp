// text.cpp - the line lists in Text/ and the voice quips in Quips/ (original module
// 0x41fb70-0x4200df). The 2.x version of 1.1b's text.cpp: a quip is either a line of
// quip.txt or a wave file in Quips/ whose name is the text ("~" stands for "?"); the wave is
// played as it is shown. New in 2.x: the quip goes into the tank's own record, the local
// player can type one, and in a network game it is sent to the others.

#include <stdio.h>
#include <string.h>
#include <io.h>
#include <fcntl.h>
#include "blast.h"
#include "sound.h"

static char** s_ppDeathText;        // 0x49ee9c
static int    s_nDeathLines;        // 0x49eea4
char**        g_ppNewsText;         // 0x49eea0
int           g_nNewsLines;         // 0x49ee7c
static char** s_ppQuipText;         // 0x49eea8
static int    s_nQuipLines;         // 0x49ee98
static int    s_nQuipWaves;         // 0x49ee78

// 0x41fb70
void LoadTextLists(void)
{
    s_ppDeathText = LoadTextLines("Text/death.txt", &s_nDeathLines);
    g_ppNewsText = LoadTextLines("Text/news.txt", &g_nNewsLines);
    s_ppQuipText = LoadTextLines("Text/quip.txt", &s_nQuipLines);
    s_nQuipWaves = CountQuipWaves();
}

// 0x41fbc0  entry 0 of a list is also the start of its text block.
// QUIRK: the pointers are not cleared (nothing reads them afterwards).
void FreeTextLists(void)
{
    if (s_ppDeathText != NULL) {
        if ((HGLOBAL)*s_ppDeathText != NULL)
            GlobalFree((HGLOBAL)*s_ppDeathText);
        GlobalFree(s_ppDeathText);
    }
    if (g_ppNewsText != NULL) {
        if ((HGLOBAL)*g_ppNewsText != NULL)
            GlobalFree((HGLOBAL)*g_ppNewsText);
        GlobalFree(g_ppNewsText);
    }
    if (s_ppQuipText != NULL) {
        if ((HGLOBAL)*s_ppQuipText != NULL)
            GlobalFree((HGLOBAL)*s_ppQuipText);
        GlobalFree(s_ppQuipText);
    }
}

// 0x41fc20  a random line of quip.txt.
// QUIRK: divides by zero (and crashes) if quip.txt is missing or empty.
char* RandomQuipLine(void)
{
    int n = s_nQuipLines;
    if (n == 0)
        return (char*)"";           // FAN: no crash without quip.txt
    return s_ppQuipText[(bd_rand() & 0x7fffffff) % n];
}

// 0x41fc40  a dying tank's last words (2.04 dropped the two Trace calls).
// QUIRK: strncpy leaves a line of 64 characters or more unterminated; the string then runs
// on into quipState (1 = "\x01", so it ends there).
void PickLastWords(Tank* t)
{
    int n = s_nDeathLines;
    if (n == 0)
        return;
    int i = (bd_rand() & 0x7fffffff) % n;
    strncpy(t->quip, s_ppDeathText[i], 0x40);
    t->quipState = QUIP_SHOWN;
}

// 0x41fc80  reads a CR LF text file into one block and returns a list of pointers to its
// lines. Characters outside ' '..'z' (the LFs among them) become '-'.
char** LoadTextLines(LPCSTR name, int* count)
{
    *count = 0;
    int fd = _open(name, _O_BINARY);
    if (fd == -1)
        return NULL;
    int len = _filelength(fd);
    char* buf = (char*)GlobalAlloc(0, len + 1);
    if (buf == NULL) {
        _close(fd);
        return NULL;
    }
    _read(fd, buf, len);
    _close(fd);

    int lines = 1;
    for (int i = 0; i < len; i++) {
        char c = buf[i];
        if (c == '\r')
            lines++;
        else if (c < ' ' || c > 'z')
            buf[i] = '-';
    }
    char** list = (char**)GlobalAlloc(0, lines * 4);
    int n = 1;
    list[0] = buf;
    int i = 0;
    for (; i < len; i++) {
        if (buf[i] == '\r') {
            buf[i] = '\0';
            if (len < i + 2)
                break;
            list[n] = buf + i + 2;      // skips the LF
            n++;
        }
    }
    *count = n;
    buf[i] = '\0';
    return list;
}

// 0x41fd90 static initialiser (0x41fda0 constructs, 0x41fdb0 registers 0x41fdc0 with atexit)
Sound g_sndQuip;                    // 0x49ee80

// 0x41fdd0  a new quip for tank t, unless its player is typing one. Picks among the
// quip.txt lines and the Quips/ waves; a wave is played as well (at the voice level).
void PickQuip(Tank* t)
{
    if (t->quipState == QUIP_TYPING)
        return;
    if (t->flags & TANK_NOQUIP) {
        t->quip[0] = '\0';
        t->quipState = QUIP_SHOWN;
        return;
    }
    int n = s_nQuipWaves + s_nQuipLines;
    if (n == 0)
        return;
    n = (bd_rand() & 0x7fffffff) % n;
    if (n < s_nQuipLines) {
        strncpy(t->quip, s_ppQuipText[n], 0x40);
        t->quipState = QUIP_SHOWN;
        return;
    }
    n -= s_nQuipLines;
    strncpy(t->quip, "", 0x40);
    t->quipState = QUIP_NONE;
    WIN32_FIND_DATAA fd;
    HANDLE h = FindFirstFileA("Quips/*.wav", &fd);
    if (h == INVALID_HANDLE_VALUE)
        return;
    while (0 < n && FindNextFileA(h, &fd))
        n--;
    FindClose(h);                   // (1.1b left it open)
    char text[64];
    int i = 0;
    for (; i < 0x3f; i++) {
        char c = fd.cFileName[i];
        if (c == '\0')
            break;
        if (c == '~')
            c = '?';
        text[i] = c;
    }
    text[i - 4] = '\0';             // drops ".wav"
    strncpy(t->quip, text, 0x40);
    t->quipState = QUIP_SHOWN;
    if (g_bSound) {
        Sound_Free(&g_sndQuip);
        sprintf(text, "Quips/%s", fd.cFileName);
        if (g_sndQuip.Load(text, NULL))
            g_sndQuip.Play(g_nVoiceLevel, false);
    }
}

// 0x41ff60  the number of waves in Quips/
int CountQuipWaves(void)
{
    WIN32_FIND_DATAA fd;
    HANDLE h = FindFirstFileA("Quips/*.wav", &fd);
    if (h == INVALID_HANDLE_VALUE)
        return 0;
    int n = 1;
    while (FindNextFileA(h, &fd))
        n++;
    FindClose(h);
    return n;
}

// 0x41ffd0  a key typed into the local player's quip. Enter sends it (it may be a cheat
// code); Backspace deletes; ' '..'z' are added up to 63 characters.
void QuipKey(char c)
{
    Tank* t = GetTank(g_nLocalTank);
    char* s = t->quip;
    if (t->quipState != QUIP_TYPING)
        *s = '\0';
    t->quipState = QUIP_TYPING;
    int len = (int)strlen(s);
    if (c == '\r') {
        CheckCheatCode(s);
        t->quipState = QUIP_TYPED;
        NetSendQuip(t->index);
        return;
    }
    if (c == '\b' && 0 < len) {     // (2.03 tests both at once; the same result)
        s[len - 1] = '\0';
        return;
    }
    if (c > 0x1f && c < '{' && len < 0x3f) {
        s[len] = c;
        s[len + 1] = '\0';
    }
}

// 0x420060  tank t speaks: its quip (or last words if it is dying). Any other tank's quip on
// show is cleared, and in a network game every shown quip is sent.
void TankSpeaks(Tank* t)
{
    int self = t->index;
    if (!(t->flags & TANK_DYING))
        PickQuip(t);
    else
        PickLastWords(t);
    for (int i = 0; i < g_nTanks; i++) {
        Tank* o = GetTank(i);
        if (o != NULL && o->quipState == QUIP_SHOWN) {
            if (i != self) {
                strncpy(o->quip, "", 0x40);
                o->quipState = QUIP_NONE;
            }
            NetSendQuip(o->index);
        }
    }
}
