// sound.h - DirectSound wave effects (original 0x405510-0x4060d7).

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

    DiskFile();                                                // 0x405e70
    ~DiskFile();                                               // 0x405eb0
    DWORD Open();                                              // 0x405ec0
    DWORD Open(const char* path, DWORD access, int openNow);   // 0x405f60
    BOOL  Close();                                             // 0x405fe0
    void  Read(void* buf, DWORD count);                        // 0x406010
};

HANDLE  DiskFile_CreateRead(LPCSTR path);                      // 0x406060
HANDLE  DiskFile_CreateWrite(LPCSTR path);                     // 0x406080
HANDLE  DiskFile_CreateReadWrite(LPCSTR path);                 // 0x4060a0

// ---------------------------------------------------------------------------
// Sound (0x118 bytes): one wave held in memory and in four DirectSound buffers, so the
// same effect can overlap itself up to four times.

class Sound {
public:
    BYTE*                   data;           // +0x00  whole .wav image (RIFF)
    DWORD                   size;           // +0x04
    int                     fromResource;   // +0x08
    LPDIRECTSOUNDBUFFER*    buffers;        // +0x0c  4 buffers (operator new 0x10)
    DWORD                   unknown10;      // +0x10
    int                     current;        // +0x14  buffer used last
    char                    name[256];      // +0x18

    int   Load(LPCSTR name, LPCSTR module);                    // 0x4055d0
    int   CreateBuffers();                                     // 0x4058b0
    bool  Fill();                                              // 0x405980
    HRESULT Play(int volume, int loop);                        // 0x4059f0  volume 1-100
    int   StopAll();                                           // 0x405b10
    bool  Restore();                                           // 0x405b70
    int   GetFormat(WAVEFORMATEX* lpwfx);                      // 0x405ba0
    DWORD GetDataSize();                                       // 0x405c60
    DWORD ReadData(BYTE** lplpData, DWORD maxSize);            // 0x405d00
    int   Free();                                              // 0x405de0
};

void    Sound_Free(Sound* s);                                  // 0x405e60

extern LPDIRECTSOUND        g_lpDS;             // 0x43a340
extern int                  g_bDSoundOK;        // 0x43a344
extern int                  g_nSoundVolume;     // 0x42d2f8  effects volume, 1-100 (initialised to 100)

int     Sound_Init(HWND hWnd);                  // 0x405510
int     Sound_Release(void);                    // 0x405560
int     Sound_Shutdown(void);                   // 0x405590  (calls Sound_Release)

// Effect banks loaded by LoadSounds (blast.cpp)
extern Sound g_sndStrike[20];                   // 0x436108  strike1..strike17
extern Sound g_sndFire[20];                     // 0x4376e8  fire1..fire17
extern Sound g_sndUI[12];                       // 0x438cd8  click, laser20, laser50, tech*

#endif
