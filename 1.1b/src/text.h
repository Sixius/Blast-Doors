// text.h - the line lists in BDtext and the voice quips in BDquips (original module
// 0x4050e0-0x40550f).

#ifndef TEXT_H
#define TEXT_H

#include "blast.h"
#include "sound.h"

extern int    g_nNewsLines;                 // 0x43a208
extern Sound  g_sndQuip;                    // 0x43a210  the quip being spoken
extern int    g_nQuipLines;                 // 0x43a328
extern char** g_ppDeathText;                // 0x43a32c  BDtext\death.txt, one entry per line
extern char** g_ppNewsText;                 // 0x43a330  BDtext\news.txt
extern char** g_ppQuipText;                 // 0x43a334  BDtext\quip.txt
extern int    g_nQuipWaves;                 // 0x43a338  files in BDquips
extern int    g_nDeathLines;                // 0x43a33c
extern int    g_nVoiceVolume;               // 0x42d2fc  quip volume, 100

void    LoadTexts(void);                                    // 0x4050e0
void    FreeTexts(void);                                    // 0x405130
void    PickLastWords(char* dst);                           // 0x4051b0
char**  LoadTextLines(LPCSTR name, int* count);             // 0x405200
void    PickQuip(char* dst);                                // 0x405350
int     CountQuipWaves(void);                               // 0x4054b0

#endif
