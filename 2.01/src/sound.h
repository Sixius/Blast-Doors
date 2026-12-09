// sound.h - DirectSound wave effects (original 0x4192c0-0x419f2f).
//
// The same code as 1.1b's sound.cpp (0x405510-0x4060d7), recompiled: the Sound object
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

    DiskFile();                                                // 0x419cb0
    ~DiskFile();                                               // 0x419cf0
    DWORD Open();                                              // 0x419d10
    DWORD Open(const char* path, DWORD access, int openNow);   // 0x419db0
    BOOL  Close();                                             // 0x419e30
    void  Read(void* buf, DWORD count);                        // 0x419e60
};

HANDLE  DiskFile_CreateRead(LPCSTR path);                      // 0x419eb0
HANDLE  DiskFile_CreateWrite(LPCSTR path);                     // 0x419ed0
HANDLE  DiskFile_CreateReadWrite(LPCSTR path);                 // 0x419ef0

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

    Sound();                                                   // 0x419350
    Sound(LPCSTR name, LPCSTR module);                         // 0x419370
    ~Sound();                                                  // 0x4193a0  (calls Free)
    bool  IsLoaded();                                          // 0x4193b0  also false for a NULL Sound
    bool  Load(LPCSTR name, LPCSTR module);                    // 0x4193d0
    bool  CreateBuffers();                                     // 0x419680
    bool  Fill();                                              // 0x419750
    HRESULT Play(int volume, bool loop);                       // 0x4197c0  volume 1-100
    int   StopAll();                                           // 0x4198f0
    bool  IsPlaying();                                         // 0x419950
    bool  Restore();                                           // 0x4199a0
    bool  GetFormat(WAVEFORMATEX* lpwfx);                      // 0x4199d0
    DWORD GetDataSize();                                       // 0x419a90
    DWORD ReadData(BYTE** lplpData, DWORD maxSize);            // 0x419b30
    bool  Free();                                              // 0x419c10
};
#pragma pack(pop)

void    Sound_Free(Sound* s);                                  // 0x419ca0

extern LPDIRECTSOUND        g_lpDS;             // 0x49bf40
extern bool                 g_bDSoundOK;        // 0x49bf44
extern int                  g_nSoundLevel;      // 0x453d44  effects volume, 0-100 ([Blast] SoundLevel)
extern int                  g_nVoiceLevel;      // 0x453d48  quip volume, 0-100 ([Blast] VoiceLevel)

bool    Sound_Init(HWND hWnd);                  // 0x4192c0
bool    Sound_Release(void);                    // 0x419310
bool    Sound_Shutdown(void);                   // 0x419340  (a copy of Sound_Release)

// Effect helpers in blast.cpp
void    PlayClickScaled(int percent);           // 0x43bba0
void    PlayClick(void);                        // 0x43bbd0
void    PlayTech9IfQuiet(void);                 // 0x43bbf0
void    PlayClickIfQuiet(void);                 // 0x43bc20
void    PlayStrike10(void);                     // 0x43bc50
void    PlayBoing(void);                        // 0x43bc70

#endif
