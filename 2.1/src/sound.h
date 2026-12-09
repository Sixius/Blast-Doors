// sound.h - DirectSound wave effects (original 0x419ac0-0x41a71f).
//
// The same code as 1.1b's sound.cpp (1.1b 0x405510-0x406857), recompiled: the Sound object
// lost its name buffer and is packed to 0x15 bytes, the paths use '/', and Sound objects
// are now made with new.

#ifndef SOUND_H
#define SOUND_H

#include "blast.h"

// ---------------------------------------------------------------------------
// DiskFile (0x118 bytes): a small Win32 file wrapper, used only to read .wav files.

#define DISKFILE_OPENFAILED  1      // status bits
#define DISKFILE_NOTOPENED   2
#define DISKFILE_SHORTREAD   4

class DiskFile {
public:
    char    name[256];      // +0x000
    DWORD   access;         // +0x100  GENERIC_READ and/or GENERIC_WRITE
    int     lastOp;         // +0x104  1 = read
    HANDLE  hFile;          // +0x108
    DWORD   size;           // +0x10c
    int     isOpen;         // +0x110
    DWORD   status;         // +0x114

    DiskFile();                                                // 0x41a4b0
    ~DiskFile();                                               // 0x41a4f0
    DWORD Open();                                              // 0x41a500
    DWORD Open(const char* path, DWORD access, int openNow);   // 0x41a5a0
    BOOL  Close();                                             // 0x41a620
    void  Read(void* buf, DWORD count);                        // 0x41a650
};

HANDLE  DiskFile_CreateRead(LPCSTR path);                      // 0x41a6a0
HANDLE  DiskFile_CreateWrite(LPCSTR path);                     // 0x41a6c0
HANDLE  DiskFile_CreateReadWrite(LPCSTR path);                 // 0x41a6e0

// ---------------------------------------------------------------------------
// Sound (0x15 bytes, packed): one wave held in memory and in four DirectSound buffers,
// so the same effect can overlap itself up to four times.

#pragma pack(push, 1)
class Sound {
public:
    BYTE*                   data;           // +0x00  whole .wav image (RIFF)
    DWORD                   size;           // +0x04
    bool                    fromResource;   // +0x08
    LPDIRECTSOUNDBUFFER*    buffers;        // +0x09  4 buffers (operator new 0x10)
    DWORD                   unused0d;       // +0x0d  zeroed, never used
    int                     current;        // +0x11  buffer used last

    Sound();                                                   // 0x419b50
    Sound(LPCSTR name, LPCSTR module);                         // 0x419b70
    ~Sound();                                                  // 0x419ba0  (calls Free)
    bool  IsLoaded();                                          // 0x419bb0  also false for a NULL Sound
    bool  Load(LPCSTR name, LPCSTR module);                    // 0x419bd0
    bool  CreateBuffers();                                     // 0x419e80
    bool  Fill();                                              // 0x419f50
    HRESULT Play(int volume, bool loop);                       // 0x419fc0  volume 1-100
    int   StopAll();                                           // 0x41a0f0
    bool  IsPlaying();                                         // 0x41a150
    bool  Restore();                                           // 0x41a1a0
    bool  GetFormat(WAVEFORMATEX* lpwfx);                      // 0x41a1d0
    DWORD GetDataSize();                                       // 0x41a290
    DWORD ReadData(BYTE** lplpData, DWORD maxSize);            // 0x41a330
    bool  Free();                                              // 0x41a410
};
#pragma pack(pop)

void    Sound_Free(Sound* s);                                  // 0x41a4a0

extern LPDIRECTSOUND        g_lpDS;             // 0x49e870
extern bool                 g_bDSoundOK;        // 0x49e874
extern int                  g_nSoundLevel;      // 0x45654c  effects volume, 0-100 ([Blast] SoundLevel)
extern int                  g_nVoiceLevel;      // 0x456550  quip volume, 0-100 ([Blast] VoiceLevel)

bool    Sound_Init(HWND hWnd);                  // 0x419ac0
bool    Sound_Release(void);                    // 0x419b10
bool    Sound_Shutdown(void);                   // 0x419b40  (a copy of Sound_Release)

// Effect helpers in blast.cpp
void    PlayClickScaled(int percent);           // 0x43d590
void    PlayClick(void);                        // 0x43d5c0
void    PlayTech9IfQuiet(void);                 // 0x43d5e0  defined in blast.cpp
void    PlayClickIfQuiet(void);                 // 0x43d610
void    PlayStrike10(void);                     // 0x43d640
void    PlayBoing(void);                        // 0x43d660

#endif
