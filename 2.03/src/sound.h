// sound.h - DirectSound wave effects (original 0x419a80-0x41a6df).
//
// The same code as 1.1b's sound.cpp (1.1b 0x405510-0x406847), recompiled: the Sound object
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

    DiskFile();                                                // 0x41a470
    ~DiskFile();                                               // 0x41a4b0
    DWORD Open();                                              // 0x41a4c0
    DWORD Open(const char* path, DWORD access, int openNow);   // 0x41a560
    BOOL  Close();                                             // 0x41a5e0
    void  Read(void* buf, DWORD count);                        // 0x41a610
};

HANDLE  DiskFile_CreateRead(LPCSTR path);                      // 0x41a660
HANDLE  DiskFile_CreateWrite(LPCSTR path);                     // 0x41a680
HANDLE  DiskFile_CreateReadWrite(LPCSTR path);                 // 0x41a6a0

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

    Sound();                                                   // 0x419b10
    Sound(LPCSTR name, LPCSTR module);                         // 0x419b30
    ~Sound();                                                  // 0x419b60  (calls Free)
    bool  IsLoaded();                                          // 0x419b70  also false for a NULL Sound
    bool  Load(LPCSTR name, LPCSTR module);                    // 0x419b90
    bool  CreateBuffers();                                     // 0x419e40
    bool  Fill();                                              // 0x419f10
    HRESULT Play(int volume, bool loop);                       // 0x419f80  volume 1-100
    int   StopAll();                                           // 0x41a0b0
    bool  IsPlaying();                                         // 0x41a110
    bool  Restore();                                           // 0x41a160
    bool  GetFormat(WAVEFORMATEX* lpwfx);                      // 0x41a190
    DWORD GetDataSize();                                       // 0x41a250
    DWORD ReadData(BYTE** lplpData, DWORD maxSize);            // 0x41a2f0
    bool  Free();                                              // 0x41a3d0
};
#pragma pack(pop)

void    Sound_Free(Sound* s);                                  // 0x41a460

extern LPDIRECTSOUND        g_lpDS;             // 0x49e1c0
extern bool                 g_bDSoundOK;        // 0x49e1c4
extern int                  g_nSoundLevel;      // 0x455da4  effects volume, 0-100 ([Blast] SoundLevel)
extern int                  g_nVoiceLevel;      // 0x455da8  quip volume, 0-100 ([Blast] VoiceLevel)

bool    Sound_Init(HWND hWnd);                  // 0x419a80
bool    Sound_Release(void);                    // 0x419ad0
bool    Sound_Shutdown(void);                   // 0x419b00  (a copy of Sound_Release)

// Effect helpers in blast.cpp
void    PlayClickScaled(int percent);           // 0x43d3a0
void    PlayClick(void);                        // 0x43d3d0
void    PlayTech9IfQuiet(void);                 // 0x43d3f0
void    PlayClickIfQuiet(void);                 // 0x43d420
void    PlayStrike10(void);                     // 0x43d450
void    PlayBoing(void);                        // 0x43d470

#endif
