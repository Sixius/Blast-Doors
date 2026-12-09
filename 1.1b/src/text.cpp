// text.cpp - the line lists in BDtext and the voice quips in BDquips (original module
// 0x4050e0-0x40550f). A quip is either a line of quip.txt or a wave file in BDquips whose name
// is the text ("~" stands for "?"); the wave is played as it is shown.

#include <stdio.h>
#include <io.h>
#include <fcntl.h>
#include "blast.h"
#include "text.h"
#include "sound.h"
#include "battle.h"

int    g_nVoiceVolume = 100;                // 0x42d2fc
int    g_nNewsLines;                        // 0x43a208
Sound  g_sndQuip;                           // 0x43a210
int    g_nQuipLines;                        // 0x43a328
char** g_ppDeathText;                       // 0x43a32c
char** g_ppNewsText;                        // 0x43a330
char** g_ppQuipText;                        // 0x43a334
int    g_nQuipWaves;                        // 0x43a338
int    g_nDeathLines;                       // 0x43a33c

// 0x4050e0
void LoadTexts(void)
{
    g_ppDeathText = LoadTextLines("BDtext\\death.txt", &g_nDeathLines);
    g_ppNewsText = LoadTextLines("BDtext\\news.txt", &g_nNewsLines);
    g_ppQuipText = LoadTextLines("BDtext\\quip.txt", &g_nQuipLines);
    g_nQuipWaves = CountQuipWaves();
}

// Entry 0 of a list is also the start of the text block.
static void FreeLines(char*** ppp)
{
    if (*ppp != NULL) {
        if ((HGLOBAL)**ppp != NULL)
            GlobalFree((HGLOBAL)**ppp);
        GlobalFree(*ppp);
        *ppp = NULL;
    }
}

// 0x405130
void FreeTexts(void)
{
    FreeLines(&g_ppDeathText);
    FreeLines(&g_ppNewsText);
    FreeLines(&g_ppQuipText);
}

// 0x4051b0
// A dying tank's last words, at most 63 characters.
void PickLastWords(char* dst)
{
    if (g_nDeathLines == 0)
        return;
    const char* s = g_ppDeathText[(int)((__int64)(bd_rand() & 0xffff) % (__int64)g_nDeathLines)];
    int i = 0;
    for (; i < 0x3f && s[i] != '\0'; i++)
        dst[i] = s[i];
    dst[i] = '\0';
}

// 0x405200
// Reads a CR LF text file into one block and returns a list of pointers to its lines.
// Characters outside ' '..'z' (the LFs among them) become '-'.
char** LoadTextLines(LPCSTR name, int* count)
{
    *count = 0;
    short fd = (short)_open(name, _O_BINARY);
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

    short lines = 1;
    for (int i = 0; i < len; i++) {
        char c = buf[i];
        if (c == '\r')
            lines++;
        else if (c < ' ' || c > 'z')
            buf[i] = '-';
    }
    char** list = (char**)GlobalAlloc(0, lines * 4);
    short n = 1;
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

// 0x405350
// A quip for a computer tank. Picks among the quip.txt lines and the BDquips waves (only
// the lines when g_bHumanOut is set: the human is out and the computers fight on); a wave is also played.
void PickQuip(char* dst)
{
    int n = g_nQuipLines + g_nQuipWaves;
    if (n == 0)
        return;
    if (g_bHumanOut == 0)
        n = (int)((__int64)(bd_rand() & 0xffff) % (__int64)n);
    else
        n = (int)((__int64)(bd_rand() & 0xffff) % (__int64)g_nQuipLines);
    if (n < g_nQuipLines) {
        const char* s = g_ppQuipText[n];
        int i = 0;
        for (; i < 0x3f && s[i] != '\0'; i++)
            dst[i] = s[i];
        dst[i] = '\0';
        return;
    }
    n -= g_nQuipLines;
    *dst = '\0';
    WIN32_FIND_DATAA fd;
    HANDLE h = FindFirstFileA("BDquips\\*.wav", &fd);    // never closed (as in the original)
    if (h == INVALID_HANDLE_VALUE)
        return;
    while (0 < n && FindNextFileA(h, &fd))
        n--;
    int i = 0;
    for (; i < 0x3f; i++) {
        char c = fd.cFileName[i];
        if (c == '\0')
            break;
        dst[i] = (c == '~') ? '?' : c;
    }
    dst[i - 4] = '\0';                  // drops ".wav"
    if (g_bSound != 0) {
        char path[80];
        Sound_Free(&g_sndQuip);
        sprintf(path, "BDquips\\%s", fd.cFileName);
        if (g_sndQuip.Load(path, NULL))
            g_sndQuip.Play(g_nVoiceVolume, 0);
    }
}

// 0x4054b0
int CountQuipWaves(void)
{
    WIN32_FIND_DATAA fd;
    HANDLE h = FindFirstFileA("BDquips\\*.wav", &fd);    // never closed (as in the original)
    if (h == INVALID_HANDLE_VALUE)
        return 0;
    int n = 1;
    while (FindNextFileA(h, &fd))
        n++;
    return n;
}
