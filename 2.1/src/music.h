// music.h - MIDI file streaming player (original 0x418320-0x419abf; 1.1b's player, see music.cpp).
//
// The code follows the structure of the MSTRCONV/MIDIPLYR streaming sample from the
// Win32 SDK of the time (converter + double-buffered midiStream playback), adapted by the
// game: files come from Music\, the master volume is g_nMusicLevel, and the callback applies
// channel volume changes itself.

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

struct InFileState {                        // (the one instance: ifs, 0x49e2f0)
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
int     ConverterInit(LPCSTR szInFile);                         // 0x418320
int     ReadFileExact(void* buf, DWORD count);                  // 0x418670
void    ConverterCleanup(void);                                 // 0x4186b0
int     ConvertToBuffer(DWORD dwFlags, ConvertInfo* lpciInfo);  // 0x418760
BOOL    RewindConverter(void);                                  // 0x4189a0
int     GetTrackVDWord(TrackState* pts, DWORD* lpdw);           // 0x418ae0
int     GetTrackEvent(TrackState* pts, TempEvent* pteTemp);     // 0x418b50
int     GetTrackByte(TrackState* pts, BYTE* lpbyByte);          // 0x418e10
int     RefillTrackBuffer(TrackState* pts);                     // 0x418e50
int     AddEventToStreamBuffer(TempEvent* pteTemp, ConvertInfo* lpciInfo); // 0x418f20

// Player
BOOL    Music_NoError(void);                                    // 0x419190
void    StreamBufferCleanup(void);                              // 0x4191a0
int     StreamBufferSetup(void);                                // 0x419220
void CALLBACK MidiProc(HMIDIOUT hMidi, UINT uMsg, DWORD_PTR dwInstance, DWORD_PTR dwParam1, DWORD_PTR dwParam2); // 0x419410
void    SetAllChannelVolumes(DWORD dwVolume);                   // 0x419600  per mille
void    SetChannelVolume(DWORD dwChannel, DWORD dwVolume);      // 0x419670  per mille
void    CreateBufferEvent(void);                                // 0x4196c0
void    Music_Start(void);                                      // 0x4196e0
void    Music_Stop(void);                                       // 0x419750
void    Music_Resume(void);                                     // 0x419840
void    PlayRandomMusic(void);                                  // 0x419860  Music\*.mid
void    PlayMusic(const char* name);                                // 0x419890  name of a file in Music
void    MusicShutdown(void);                                   // 0x4198e0
void    SetMusicLevel(int volume);                            // 0x419930  0-100

extern int      g_nMusicLevel;             // 0x456450  0-100, 0 = music off
extern bool     g_bMusicPlaying;            // 0x49e854
extern int      g_bMusicPaused;             // 0x49e85c
extern MMRESULT g_mmrMusic;                 // 0x49e868  last MIDI error
extern DWORD    g_dwProgressBytes;          // 0x49e438
extern int      g_nEmptyBuffers;            // 0x49e804

int     CountFiles(LPCSTR pattern);                             // 0x419970
bool    NthFile(LPCSTR pattern, int i, char* name);             // 0x4199d0
bool    RandomFile(LPCSTR pattern, char* name);                 // 0x419a80

#endif
