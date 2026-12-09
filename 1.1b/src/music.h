// music.h - MIDI file streaming player (original 0x402c20-0x4042f0).
//
// The code follows the structure of the MSTRCONV/MIDIPLYR streaming sample from the
// Win32 SDK of the time (converter + double-buffered midiStream playback), adapted by the
// game: files come from BDMusic\, the master volume is g_nMusicVolume, and channel volume
// changes are posted to the main window (message 0x465).

#ifndef MUSIC_H
#define MUSIC_H

#include "blast.h"

#define CONVERTERR_NOERROR      0
#define CONVERTERR_CORRUPT      (-101)
#define CONVERTERR_STUCK        (-102)
#define CONVERTERR_DONE         (-103)
#define CONVERTERR_BUFFERFULL   (-104)
#define CONVERTERR_METASKIP     (-105)

#define CONVERTF_RESET          0x00000001

#define CONVERTF_STATUS_DONE        0x00000001
#define CONVERTF_STATUS_STUCK       0x00000002
#define CONVERTF_STATUS_GOTEVENT    0x00000004

#define ITS_F_ENDOFTRK          0x00000001

#define STATUS_CALLBACKALIVE    0
#define STATUS_KILLCALLBACK     100
#define STATUS_CALLBACKDEAD     200
#define STATUS_WAITINGFOREND    300

#define TRACK_BUFFER_SIZE       0x400
#define OUT_BUFFER_SIZE         0x400
#define NUM_STREAM_BUFFERS      2

#define IDM_MUSIC_STOPPED       0x66        // WM_COMMAND id posted when a song ends
#define MMSG_CHANNEL_VOLUME     0x465       // posted with the channel in wParam

#pragma pack(push, 1)
struct TrackState {                         // 0x25 bytes, packed
    DWORD   fdwTrack;           // +0x00
    DWORD   dwTrackLength;      // +0x04
    DWORD   dwLeftInBuffer;     // +0x08
    BYTE*   pTrackStart;        // +0x0c
    BYTE*   pTrackCurrent;      // +0x10
    DWORD   tkNextEventDue;     // +0x14
    BYTE    byRunningStatus;    // +0x18
    DWORD   foTrackStart;       // +0x19
    DWORD   foNextReadStart;    // +0x1d
    DWORD   dwLeftOnDisk;       // +0x21
};
#pragma pack(pop)

struct InFileState {                        // 0x439c40
    DWORD       cbFileLength;
    DWORD       dwTimeDivision;
    DWORD       dwFormat;
    DWORD       dwTrackCount;
    TrackState* pTracks;
};

struct TempEvent {                          // 0x10 bytes
    DWORD   tkEvent;
    BYTE    byShortData[4];
    DWORD   dwEventLength;
    BYTE*   pLongData;
};

struct ConvertInfo {                        // 0x54 bytes
    MIDIHDR mhBuffer;           // +0x00
    DWORD   dwStartOffset;      // +0x40
    DWORD   dwMaxLength;        // +0x44
    DWORD   dwBytesRecorded;    // +0x48
    DWORD   tkStart;            // +0x4c
    BOOL    bTimesUp;           // +0x50
};

// Converter
int     ConverterInit(LPCSTR szInFile);                         // 0x402c20
int     ReadFileExact(void* buf, DWORD count);                  // 0x402f80
void    ConverterCleanup(void);                                 // 0x402fc0
int     ConvertToBuffer(DWORD dwFlags, ConvertInfo* lpciInfo);  // 0x403070
BOOL    RewindConverter(void);                                  // 0x4032b0
int     GetTrackVDWord(TrackState* pts, DWORD* lpdw);           // 0x4033f0
int     GetTrackEvent(TrackState* pts, TempEvent* pteTemp);     // 0x403460
int     GetTrackByte(TrackState* pts, BYTE* lpbyByte);          // 0x403730
int     RefillTrackBuffer(TrackState* pts);                     // 0x403770
int     AddEventToStreamBuffer(TempEvent* pteTemp, ConvertInfo* lpciInfo); // 0x403840

// Player
BOOL    Music_NoError(void);                                    // 0x403ab0
void    StreamBufferCleanup(void);                              // 0x403ac0
int     StreamBufferSetup(void);                                // 0x403b50
void CALLBACK MidiProc(HMIDIOUT hMidi, UINT uMsg, DWORD_PTR dwInstance, DWORD_PTR dwParam1, DWORD_PTR dwParam2); // 0x403d80
void    SetAllChannelVolumes(DWORD dwVolume);                   // 0x403f90  per mille
void    SetChannelVolume(DWORD dwChannel, DWORD dwVolume);      // 0x404000  per mille
void    CreateBufferEvent(void);                                // 0x404050
void    Music_Start(void);                                      // 0x404070
void    Music_Stop(void);                                       // 0x4040f0
void    Music_Resume(void);                                     // 0x4041e0
void    Music_Play(LPCSTR name);                                // 0x404200  name of a file in BDMusic
void    Music_Shutdown(void);                                   // 0x404240
void    Music_SetVolume(int volume);                            // 0x404290  0-100
void    Music_PlayRandom(void);                                 // 0x4042d0
extern const char* const g_pszSongs[10];   // 0x432070  battle.cpp: tiger1-5.mid, nuke1-5.mid

extern int      g_nMusicVolume;             // 0x42d300  0-100, 0 = music off
extern int      g_bMusicPlaying;            // 0x43a1ac
extern int      g_bMusicPaused;             // 0x43a1b4
extern MMRESULT g_mmrMusic;                 // 0x43a1c0  last MIDI error
extern DWORD    g_dwProgressBytes;          // 0x439d88
extern int      g_nEmptyBuffers;            // 0x43a158

#endif
