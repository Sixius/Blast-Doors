// music.cpp - MIDI file streaming player (original 0x418320-0x419abf). See music.h.
//
// Ported from 1.1b (1.1b 0x402b80-0x4042df): the converter is unchanged. 2.01 changes the player:
// the channel volume cache starts at the music level, the callback applies channel volume
// changes itself (1.1b posted them to the window) and no longer reports the end of a song,
// starting a song no longer sets the channel volumes, and the random song is any Music\*.mid.

#include <stdlib.h>
#include <string.h>
#include <io.h>
#include "music.h"

// ---------------------------------------------------------------------------
// Data

static HANDLE       hInFile = INVALID_HANDLE_VALUE;     // 0x456308
static UINT         uMIDIDeviceID = (UINT)MIDI_MAPPER;  // 0x456464
static DWORD        dwTempoMultiplier = 100;            // 0x456468
int                 g_nMusicLevel = 100;               // 0x456450

static DWORD        tkCurrentTime;                      // 0x49e2e8
static InFileState  ifs;                                // 0x49e2f0
static DWORD        tkNext;                             // 0x49e304
static TrackState*  ptsFound;                           // 0x49e308
static char         szTemp[256];                        // 0x49e310
static TempEvent    teTemp;                             // 0x49e410
static TrackState*  ptsTrack;                           // 0x49e420
static DWORD        dwStatus;                           // 0x49e424
static BOOL         bInsertTempo;                       // 0x49e428  never set: the tempo insert is dead code
static DWORD        dwMallocBlocks;                     // 0x49e42c
static int          nCurrentBuffer;                     // 0x49e430
static UINT         uCallbackStatus;                    // 0x49e434
DWORD               g_dwProgressBytes;                  // 0x49e438
static DWORD        dwCurrentTempo;                     // 0x49e648
static char         szFileBuffer[264];                  // 0x49e650
static DWORD        dwBufferTickLength;                 // 0x49e758
static ConvertInfo  ciStreamBuffers[NUM_STREAM_BUFFERS];// 0x49e760
int                 g_nEmptyBuffers;                    // 0x49e804
static DWORD        dwVolCache[16];                     // 0x49e808
static HMIDISTRM    hStream;                            // 0x49e848
static BOOL         bFileOpen;                          // 0x49e850
bool                g_bMusicPlaying;                    // 0x49e854
static BOOL         bBuffersPrepared;                   // 0x49e858
int                 g_bMusicPaused;                     // 0x49e85c
static BOOL         bLooping;                           // 0x49e860  never set: songs play once
static HANDLE       hBufferReturnEvent;                 // 0x49e864
MMRESULT            g_mmrMusic;                         // 0x49e868
static BOOL         bReachedEnd;                        // 0x49e86c  written (at 0x41957d), never read

static DWORD SwapDWord(DWORD x)
{
    return ((x & 0xff) << 24) | ((x & 0xff00) << 8) | ((x >> 8) & 0xff00) | (x >> 24);
}

static WORD SwapWord(WORD x)
{
    return (WORD)(((x & 0xff) << 8) | (x >> 8));
}

static void MusicError(const char* text)
{
    MessageBoxA(GetActiveWindow(), text, "Blast Doors", MB_ICONEXCLAMATION);
}

// ---------------------------------------------------------------------------
// Converter: reads a standard MIDI file track by track and merges the tracks into
// MIDIEVENT stream buffers.

// 0x418320  returns 0 on success
int ConverterInit(LPCSTR szInFile)
{
    BOOL fRet = TRUE;
    DWORD dwID, cbHeader, cbRead;
    WORD hdr[3];        // MIDIFILEHDR: format, tracks, division
    const char* msg;

    ifs.dwTimeDivision = 0;
    ifs.dwFormat = 0;
    ifs.dwTrackCount = 0;
    tkCurrentTime = 0;
    ifs.cbFileLength = 0;
    ifs.pTracks = NULL;

    hInFile = CreateFileA(szInFile, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (hInFile == INVALID_HANDLE_VALUE) {
        wsprintfA(szTemp, "Could not open \"%s\" for read.\n", szInFile);
        msg = szTemp;
        goto Error;
    }
    ifs.cbFileLength = GetFileSize(hInFile, NULL);
    if (ifs.cbFileLength == 0xffffffff) {
        msg = "File system error on input file.\n";
        goto Error;
    }

    // As in the original, the whole header chunk is read into the 6-byte header.
    if (ReadFileExact(&dwID, 4) || dwID != mmioFOURCC('M', 'T', 'h', 'd')
        || ReadFileExact(&cbHeader, 4)
        || (cbHeader = SwapDWord(cbHeader)) < 6
        || ReadFileExact(hdr, cbHeader))
        goto ReadError;

    ifs.dwFormat = SwapWord(hdr[0]);
    ifs.dwTrackCount = SwapWord(hdr[1]);
    ifs.dwTimeDivision = SwapWord(hdr[2]);

    ifs.pTracks = (TrackState*)GlobalLock(GlobalAlloc(GPTR, ifs.dwTrackCount * sizeof(TrackState)));
    if (ifs.pTracks == NULL) {
        msg = "Out of memory.\n";
        goto Error;
    }
    {
        TrackState* pts = ifs.pTracks;
        for (DWORD idx = 0; idx < ifs.dwTrackCount; idx++, pts++) {
            pts->pTrackStart = (BYTE*)GlobalLock(GlobalAlloc(GMEM_MOVEABLE | GMEM_ZEROINIT, TRACK_BUFFER_SIZE));
            if (pts->pTrackStart == NULL) {
                msg = "Insufficient memory for track buffer allocation\n";
                goto Error;
            }
            DWORD cbTrack;
            if (ReadFileExact(&dwID, 4) || dwID != mmioFOURCC('M', 'T', 'r', 'k')
                || ReadFileExact(&cbTrack, 4))
                goto ReadError;
            pts->dwTrackLength = SwapDWord(cbTrack);
            pts->foTrackStart = SetFilePointer(hInFile, 0, NULL, FILE_CURRENT);

            DWORD cbToRead = pts->dwTrackLength > TRACK_BUFFER_SIZE ? TRACK_BUFFER_SIZE : pts->dwTrackLength;
            if (!ReadFile(hInFile, pts->pTrackStart, cbToRead, &cbRead, NULL) || cbRead != cbToRead)
                goto ReadError;
            pts->dwLeftOnDisk = pts->dwTrackLength - cbRead;
            pts->dwLeftInBuffer = cbRead;
            pts->foNextReadStart = SetFilePointer(hInFile, 0, NULL, FILE_CURRENT);
            pts->pTrackCurrent = pts->pTrackStart;
            pts->fdwTrack = 0;
            pts->byRunningStatus = 0;
            pts->tkNextEventDue = 0;
            if (pts->dwLeftInBuffer == 0 && pts->dwLeftOnDisk == 0) {
                pts->fdwTrack = ITS_F_ENDOFTRK;
            } else {
                if (GetTrackVDWord(pts, &pts->tkNextEventDue))
                    goto ReadError;
                SetFilePointer(hInFile, pts->dwTrackLength + pts->foTrackStart, NULL, FILE_BEGIN);
            }
        }
    }
    fRet = FALSE;
    goto Done;

ReadError:
    msg = "Read error on input file or file is corrupt.\n";
Error:
    MusicError(msg);
Done:
    if (fRet)
        ConverterCleanup();
    return fRet;
}

// 0x418670  returns 0 when exactly count bytes were read
int ReadFileExact(void* buf, DWORD count)
{
    DWORD nRead;
    if (!ReadFile(hInFile, buf, count, &nRead, NULL) || nRead != count)
        return 1;
    return 0;
}

// 0x4186b0
void ConverterCleanup(void)
{
    if (hInFile != INVALID_HANDLE_VALUE) {
        CloseHandle(hInFile);
        hInFile = INVALID_HANDLE_VALUE;
    }
    if (ifs.pTracks != NULL) {
        for (DWORD idx = 0; idx < ifs.dwTrackCount; idx++) {
            if (ifs.pTracks[idx].pTrackStart != NULL) {
                GlobalUnlock(GlobalHandle(ifs.pTracks[idx].pTrackStart));
                GlobalFree(GlobalHandle(ifs.pTracks[idx].pTrackStart));
            }
        }
        GlobalUnlock(GlobalHandle(ifs.pTracks));
        GlobalFree(GlobalHandle(ifs.pTracks));
        ifs.pTracks = NULL;
    }
}

static void FreeLongData(void)
{
    if (dwMallocBlocks) {
        free(teTemp.pLongData);
        dwMallocBlocks--;
    }
}

static BOOL IsEndOfTrack(const TempEvent* pte)
{
    return pte->byShortData[0] == 0xff && pte->byShortData[1] == 0x2f;
}

// 0x418760  fill one stream buffer. Returns 0, a CONVERTERR_ code, or 1 on a bad event.
int ConvertToBuffer(DWORD dwFlags, ConvertInfo* lpciInfo)
{
    int nChkErr;

    lpciInfo->dwBytesRecorded = 0;
    if (dwFlags & CONVERTF_RESET) {
        g_dwProgressBytes = 0;
        dwStatus = 0;
        memset(&teTemp, 0, sizeof(teTemp));
        ptsFound = NULL;
        ptsTrack = NULL;
    }

    if (dwStatus & CONVERTF_STATUS_DONE) {
        if (!bLooping)
            return CONVERTERR_DONE;
        RewindConverter();
        g_dwProgressBytes = 0;
        dwStatus = 0;
    } else {
        if (dwStatus & CONVERTF_STATUS_STUCK)
            return CONVERTERR_STUCK;
        if (dwStatus & CONVERTF_STATUS_GOTEVENT) {
            // An event left over from the last buffer.
            dwStatus ^= CONVERTF_STATUS_GOTEVENT;
            if (IsEndOfTrack(&teTemp)) {
                FreeLongData();
            } else if ((nChkErr = AddEventToStreamBuffer(&teTemp, lpciInfo)) != CONVERTERR_NOERROR) {
                if (nChkErr == CONVERTERR_BUFFERFULL) {
                    dwStatus |= CONVERTF_STATUS_GOTEVENT;
                    return CONVERTERR_NOERROR;
                }
                if (nChkErr != CONVERTERR_METASKIP)
                    goto Fail;
            }
        }
    }

    for (;;) {
        // The track whose next event is due first.
        ptsFound = NULL;
        tkNext = 0xffffffff;
        ptsTrack = ifs.pTracks;
        for (DWORD idx = ifs.dwTrackCount; idx != 0; idx--) {
            if (!(ptsTrack->fdwTrack & ITS_F_ENDOFTRK) && ptsTrack->tkNextEventDue < tkNext) {
                tkNext = ptsTrack->tkNextEventDue;
                ptsFound = ptsTrack;
            }
            ptsTrack++;
        }
        if (ptsFound == NULL) {
            dwStatus |= CONVERTF_STATUS_DONE;
            return CONVERTERR_NOERROR;
        }

        if (GetTrackEvent(ptsFound, &teTemp)) {
            dwStatus |= CONVERTF_STATUS_STUCK;
            return CONVERTERR_CORRUPT;
        }

        if (IsEndOfTrack(&teTemp)) {
            FreeLongData();
            continue;
        }

        nChkErr = AddEventToStreamBuffer(&teTemp, lpciInfo);
        if (nChkErr == CONVERTERR_NOERROR)
            continue;
        if (nChkErr == CONVERTERR_BUFFERFULL) {
            dwStatus |= CONVERTF_STATUS_GOTEVENT;
            return CONVERTERR_NOERROR;
        }
        if (nChkErr == CONVERTERR_METASKIP)
            continue;
        break;
    }

Fail:
    FreeLongData();
    return 1;
}

// 0x4189a0  back to the start of every track
BOOL RewindConverter(void)
{
    DWORD cbRead;
    DWORD idx = 0;
    TrackState* pts = ifs.pTracks;

    tkCurrentTime = 0;
    for (; idx < ifs.dwTrackCount; idx++, pts++) {
        SetFilePointer(hInFile, pts->foTrackStart, NULL, FILE_BEGIN);
        DWORD cbToRead = pts->dwTrackLength > TRACK_BUFFER_SIZE ? TRACK_BUFFER_SIZE : pts->dwTrackLength;
        if (!ReadFile(hInFile, pts->pTrackStart, cbToRead, &cbRead, NULL) || cbRead != cbToRead)
            goto ReadError;
        pts->dwLeftOnDisk = pts->dwTrackLength - cbRead;
        pts->dwLeftInBuffer = cbRead;
        pts->foNextReadStart = SetFilePointer(hInFile, 0, NULL, FILE_CURRENT);
        pts->pTrackCurrent = pts->pTrackStart;
        pts->fdwTrack = 0;
        pts->byRunningStatus = 0;
        pts->tkNextEventDue = 0;
        if (pts->dwLeftInBuffer == 0 && pts->dwLeftOnDisk == 0) {
            pts->fdwTrack = ITS_F_ENDOFTRK;
        } else {
            if (GetTrackVDWord(pts, &pts->tkNextEventDue))
                goto ReadError;
            SetFilePointer(hInFile, pts->dwTrackLength + pts->foTrackStart, NULL, FILE_BEGIN);
        }
    }
    return FALSE;

ReadError:
    MusicError("Read error on input file or file is corrupt.\n");
    return idx != 0;
}

// 0x418ae0  read a variable-length quantity
int GetTrackVDWord(TrackState* pts, DWORD* lpdw)
{
    BYTE b;
    DWORD dw = 0;

    if (pts->fdwTrack & ITS_F_ENDOFTRK)
        return 1;
    do {
        if (pts->dwLeftInBuffer == 0 && pts->dwLeftOnDisk == 0) {
            pts->fdwTrack |= ITS_F_ENDOFTRK;
            return 1;
        }
        if (GetTrackByte(pts, &b))
            return 1;
        dw = (dw << 7) | (b & 0x7f);
    } while (b & 0x80);
    *lpdw = dw;
    return 0;
}

// 0x418b50  read the next event of a track and the delta time that follows it
int GetTrackEvent(TrackState* pts, TempEvent* pteTemp)
{
    BYTE byByte;
    DWORD idx, dwEventLength;
    DWORD tkDelta;

    memset(pteTemp, 0, sizeof(TempEvent));

    if (pts->fdwTrack & ITS_F_ENDOFTRK)
        return 1;
    if (pts->dwLeftInBuffer == 0 && pts->dwLeftOnDisk == 0)
        return 1;
    if (GetTrackByte(pts, &byByte))
        return 1;

    if (!(byByte & 0x80)) {
        // Running status
        if (pts->byRunningStatus == 0)
            return 1;
        pteTemp->byShortData[1] = byByte;
        pteTemp->byShortData[0] = pts->byRunningStatus;
        pteTemp->dwEventLength = 2;
        BYTE type = pts->byRunningStatus & 0xf0;
        if (type != 0xc0 && type != 0xd0) {
            if (pts->dwLeftInBuffer == 0 && pts->dwLeftOnDisk == 0) {
                pts->fdwTrack |= ITS_F_ENDOFTRK;
                return 1;
            }
            if (GetTrackByte(pts, &pteTemp->byShortData[2]))
                return 1;
            pteTemp->dwEventLength++;
        }
    } else if ((byByte & 0xf0) != 0xf0) {
        // Channel message with a new status byte
        pteTemp->byShortData[0] = byByte;
        pts->byRunningStatus = byByte;
        BYTE type = byByte & 0xf0;
        dwEventLength = (type == 0xc0 || type == 0xd0) ? 1 : 2;
        pteTemp->dwEventLength = dwEventLength + 1;
        if (pts->dwLeftOnDisk + pts->dwLeftInBuffer < dwEventLength) {
            pts->fdwTrack |= ITS_F_ENDOFTRK;
            return 1;
        }
        if (GetTrackByte(pts, &pteTemp->byShortData[1]))
            return 1;
        if (dwEventLength == 2 && GetTrackByte(pts, &pteTemp->byShortData[2]))
            return 1;
    } else if (byByte == 0xf0 || byByte == 0xf7) {
        // SysEx: read and kept, but never sent (AddEventToStreamBuffer drops it)
        pteTemp->byShortData[0] = byByte;
        if (GetTrackVDWord(pts, &pteTemp->dwEventLength))
            return 1;
        if (pts->dwLeftOnDisk + pts->dwLeftInBuffer < pteTemp->dwEventLength) {
            pts->fdwTrack |= ITS_F_ENDOFTRK;
            return 1;
        }
        pteTemp->pLongData = (BYTE*)malloc(pteTemp->dwEventLength);
        if (pteTemp->pLongData == NULL)
            return 1;
        for (idx = 0; idx < pteTemp->dwEventLength; idx++)
            if (GetTrackByte(pts, pteTemp->pLongData + idx))
                return 1;
        dwMallocBlocks++;
    } else if (byByte == 0xff) {
        // Meta event
        pteTemp->byShortData[0] = 0xff;
        if (pts->dwLeftInBuffer == 0 && pts->dwLeftOnDisk == 0) {
            pts->fdwTrack |= ITS_F_ENDOFTRK;
            return 1;
        }
        if (GetTrackByte(pts, &pteTemp->byShortData[1]))
            return 1;
        if (GetTrackVDWord(pts, &pteTemp->dwEventLength))
            return 1;
        if (pteTemp->dwEventLength != 0) {
            if (pts->dwLeftOnDisk + pts->dwLeftInBuffer < pteTemp->dwEventLength) {
                pts->fdwTrack |= ITS_F_ENDOFTRK;
                return 1;
            }
            pteTemp->pLongData = (BYTE*)malloc(pteTemp->dwEventLength);
            if (pteTemp->pLongData == NULL)
                return 1;
            for (idx = 0; idx < pteTemp->dwEventLength; idx++)
                if (GetTrackByte(pts, pteTemp->pLongData + idx))
                    return 1;
            dwMallocBlocks++;
        }
        if (pteTemp->byShortData[1] == 0x2f)
            pts->fdwTrack |= ITS_F_ENDOFTRK;
    } else {
        return 1;
    }

    pteTemp->tkEvent = pts->tkNextEventDue;
    if (!(pts->fdwTrack & ITS_F_ENDOFTRK)) {
        if (GetTrackVDWord(pts, &tkDelta))
            return 1;
        pts->tkNextEventDue += tkDelta;
    }
    return 0;
}

// 0x418e10
int GetTrackByte(TrackState* pts, BYTE* lpbyByte)
{
    if (pts->dwLeftInBuffer == 0) {
        if (RefillTrackBuffer(pts))
            return 1;
    }
    *lpbyByte = *pts->pTrackCurrent++;
    pts->dwLeftInBuffer--;
    return 0;
}

// 0x418e50
int RefillTrackBuffer(TrackState* pts)
{
    DWORD cbRead;
    if (pts->dwLeftOnDisk == 0)
        return 1;
    pts->pTrackCurrent = pts->pTrackStart;
    DWORD pos = SetFilePointer(hInFile, pts->foNextReadStart, NULL, FILE_BEGIN);
    if (pos == 0xffffffff) {
        MusicError("Unable to seek to track buffer location in RefillTrackBuffer()!!");
        return 1;
    }
    pts->dwLeftInBuffer = pts->dwLeftOnDisk > TRACK_BUFFER_SIZE ? TRACK_BUFFER_SIZE : pts->dwLeftOnDisk;
    BOOL ok = ReadFile(hInFile, pts->pTrackStart, pts->dwLeftInBuffer, &cbRead, NULL);
    pts->dwLeftOnDisk -= cbRead;
    pts->foNextReadStart = pos + cbRead;
    pts->dwLeftInBuffer = cbRead;
    if (ok && cbRead != 0)
        return 0;
    MusicError("Read operation failed prematurely!!");
    pts->dwLeftInBuffer = cbRead;
    return 1;
}

// 0x418f20  append one event to the stream buffer as a 12-byte MIDIEVENT
int AddEventToStreamBuffer(TempEvent* pteTemp, ConvertInfo* lpciInfo)
{
    MIDIEVENT* pmeEvent = (MIDIEVENT*)(lpciInfo->mhBuffer.lpData + lpciInfo->dwStartOffset
                                       + lpciInfo->dwBytesRecorded);

    // A buffer covers about dwBufferTickLength ticks; the event after that ends it.
    if (lpciInfo->dwBytesRecorded == 0)
        lpciInfo->tkStart = tkCurrentTime;
    if (tkCurrentTime - lpciInfo->tkStart > dwBufferTickLength) {
        if (lpciInfo->bTimesUp) {
            lpciInfo->bTimesUp = FALSE;
            return CONVERTERR_BUFFERFULL;
        }
        lpciInfo->bTimesUp = TRUE;
    }

    DWORD tkNow = tkCurrentTime;
    tkCurrentTime = pteTemp->tkEvent;
    DWORD tkDelta = tkCurrentTime - tkNow;

    if (bInsertTempo) {
        bInsertTempo = FALSE;
        if (lpciInfo->dwMaxLength - lpciInfo->dwBytesRecorded < 3 * sizeof(DWORD))
            return CONVERTERR_BUFFERFULL;
        if (dwCurrentTempo) {
            pmeEvent->dwDeltaTime = 0;
            pmeEvent->dwStreamID = 0;
            pmeEvent->dwEvent = (dwCurrentTempo * 100) / dwTempoMultiplier | ((DWORD)MEVT_TEMPO << 24);
            // sic: advances by 12 MIDIEVENTs, not 12 bytes. Unreachable (bInsertTempo is never set).
            pmeEvent += 3 * sizeof(DWORD);
            lpciInfo->dwBytesRecorded += 3 * sizeof(DWORD);
        }
    }

    if (pteTemp->byShortData[0] < 0xf0) {
        if (lpciInfo->dwMaxLength - lpciInfo->dwBytesRecorded < 3 * sizeof(DWORD))
            return CONVERTERR_BUFFERFULL;
        pmeEvent->dwDeltaTime = tkDelta;
        pmeEvent->dwStreamID = 0;
        pmeEvent->dwEvent = pteTemp->byShortData[0] | (pteTemp->byShortData[1] << 8)
                          | (pteTemp->byShortData[2] << 16) | ((DWORD)MEVT_SHORTMSG << 24);
        // Volume controller changes ask for a callback, so the volume cache follows the song.
        if ((pteTemp->byShortData[0] & 0xf0) == 0xb0 && pteTemp->byShortData[1] == 7) {
            pmeEvent->dwEvent |= MEVT_F_CALLBACK;
            lpciInfo->dwBytesRecorded += 3 * sizeof(DWORD);
            return CONVERTERR_NOERROR;
        }
    } else if (pteTemp->byShortData[0] == 0xf0 || pteTemp->byShortData[0] == 0xf7) {
        // SysEx is dropped.
        FreeLongData();
        return CONVERTERR_NOERROR;
    } else {
        if (pteTemp->byShortData[1] != 0x51) {     // only tempo meta events are kept
            FreeLongData();
            return CONVERTERR_METASKIP;
        }
        if (lpciInfo->dwMaxLength - lpciInfo->dwBytesRecorded < 3 * sizeof(DWORD)) {
            FreeLongData();
            return CONVERTERR_BUFFERFULL;
        }
        pmeEvent->dwDeltaTime = tkDelta;
        pmeEvent->dwStreamID = 0;
        dwCurrentTempo = (pteTemp->pLongData[0] << 16) | (pteTemp->pLongData[1] << 8) | pteTemp->pLongData[2];
        pmeEvent->dwEvent = dwCurrentTempo;
        pmeEvent->dwEvent = (pmeEvent->dwEvent * 100) / dwTempoMultiplier | ((DWORD)MEVT_TEMPO << 24);
        dwBufferTickLength = (ifs.dwTimeDivision * 60000) / dwCurrentTempo;
        wsprintfA(szTemp, "dwBufferTickLength = %lu", dwBufferTickLength);
        FreeLongData();
    }
    lpciInfo->dwBytesRecorded += 3 * sizeof(DWORD);
    return CONVERTERR_NOERROR;
}

// ---------------------------------------------------------------------------
// Player

// 0x419190
BOOL Music_NoError(void)
{
    return g_mmrMusic == MMSYSERR_NOERROR;
}

// 0x4191a0
void StreamBufferCleanup(void)
{
    int idx;
    if (bBuffersPrepared) {
        for (idx = 0; idx < NUM_STREAM_BUFFERS; idx++) {
            MMRESULT mmr = midiOutUnprepareHeader((HMIDIOUT)hStream, &ciStreamBuffers[idx].mhBuffer, sizeof(MIDIHDR));
            if (mmr != MMSYSERR_NOERROR)
                g_mmrMusic = mmr;
        }
        bBuffersPrepared = FALSE;
    }
    for (idx = 0; idx < NUM_STREAM_BUFFERS; idx++) {
        if (ciStreamBuffers[idx].mhBuffer.lpData != NULL) {
            GlobalUnlock(GlobalHandle(ciStreamBuffers[idx].mhBuffer.lpData));
            GlobalFree(GlobalHandle(ciStreamBuffers[idx].mhBuffer.lpData));
            ciStreamBuffers[idx].mhBuffer.lpData = NULL;
        }
    }
}

// 0x419220  open the stream, load szFileBuffer and queue the first two buffers.
// Returns 0 on success.
int StreamBufferSetup(void)
{
    BOOL bFoundEnd = FALSE;
    MMRESULT mmr;
    int idx, nChkErr;
    DWORD dwConvertFlag;
    MIDIPROPTIMEDIV mptd;

    if (hStream == NULL) {
        mmr = midiStreamOpen(&hStream, &uMIDIDeviceID, 1, (DWORD_PTR)MidiProc, 0, CALLBACK_FUNCTION);
        if (mmr != MMSYSERR_NOERROR) {
            g_mmrMusic = mmr;
            return 1;
        }
    }

    for (idx = 0; idx < NUM_STREAM_BUFFERS; idx++) {
        ciStreamBuffers[idx].mhBuffer.dwBufferLength = OUT_BUFFER_SIZE;
        ciStreamBuffers[idx].mhBuffer.lpData =
            (LPSTR)GlobalLock(GlobalAlloc(GMEM_MOVEABLE | GMEM_ZEROINIT, OUT_BUFFER_SIZE));
        if (ciStreamBuffers[idx].mhBuffer.lpData == NULL)
            return -1;
    }

    if (ConverterInit(szFileBuffer))
        return 1;

    for (idx = 0; idx < 16; idx++)
        dwVolCache[idx] = g_nMusicLevel;

    mptd.cbStruct = sizeof(mptd);
    mptd.dwTimeDiv = ifs.dwTimeDivision;
    mmr = midiStreamProperty(hStream, (LPBYTE)&mptd, MIDIPROP_SET | MIDIPROP_TIMEDIV);
    if (mmr != MMSYSERR_NOERROR) {
        g_mmrMusic = mmr;
        ConverterCleanup();
        return 1;
    }

    g_nEmptyBuffers = 0;
    dwConvertFlag = CONVERTF_RESET;
    for (nCurrentBuffer = 0;; ) {
        ConvertInfo* ci = &ciStreamBuffers[nCurrentBuffer];
        ci->dwStartOffset = 0;
        ci->dwMaxLength = OUT_BUFFER_SIZE;
        ci->tkStart = 0;
        ci->bTimesUp = FALSE;

        if ((nChkErr = ConvertToBuffer(dwConvertFlag, ci)) != CONVERTERR_NOERROR) {
            if (nChkErr != CONVERTERR_DONE) {
                ConverterCleanup();
                return 1;
            }
            bFoundEnd = TRUE;
        }
        ci->mhBuffer.dwBytesRecorded = ci->dwBytesRecorded;

        if (!bBuffersPrepared) {
            mmr = midiOutPrepareHeader((HMIDIOUT)hStream, &ci->mhBuffer, sizeof(MIDIHDR));
            if (mmr != MMSYSERR_NOERROR) {
                g_mmrMusic = mmr;
                ConverterCleanup();
                return 1;
            }
        }
        mmr = midiStreamOut(hStream, &ci->mhBuffer, sizeof(MIDIHDR));
        if (mmr != MMSYSERR_NOERROR) {
            g_mmrMusic = mmr;
            break;
        }
        dwConvertFlag = 0;
        if (bFoundEnd)
            break;
        if (++nCurrentBuffer >= NUM_STREAM_BUFFERS)
            break;
    }
    nCurrentBuffer = 0;
    bBuffersPrepared = TRUE;
    return 0;
}

// 0x419410  stream callback: refills each buffer as it comes back, and follows
// channel volume changes. Runs on the multimedia thread, as in the original.
void CALLBACK MidiProc(HMIDIOUT hMidi, UINT uMsg, DWORD_PTR dwInstance, DWORD_PTR dwParam1, DWORD_PTR dwParam2)
{
    if (uMsg == MOM_DONE) {
        if (uCallbackStatus == STATUS_CALLBACKDEAD)
            return;
        g_nEmptyBuffers++;
        if (uCallbackStatus == STATUS_WAITINGFOREND) {
            if (g_nEmptyBuffers > 1) {
                // Both buffers are back: the song has finished. Nothing is told (1.1b posted
                // IDM_MUSIC_STOPPED); a click on the battle screen now and then starts another
                // song when none is playing.
                uCallbackStatus = STATUS_CALLBACKDEAD;
                SetEvent(hBufferReturnEvent);
                g_bMusicPlaying = false;
                // FAN: tell the window, which starts another song (MusicContinues=1)
                PostMessageA(g_hWnd, WM_FAN_MUSICDONE, 0, 0);
            }
            return;
        }
        if (uCallbackStatus == STATUS_KILLCALLBACK) {
            if (g_nEmptyBuffers > 1) {
                uCallbackStatus = STATUS_CALLBACKDEAD;
                g_bMusicPlaying = false;
                SetEvent(hBufferReturnEvent);
            }
            return;
        }

        g_dwProgressBytes += ciStreamBuffers[nCurrentBuffer].mhBuffer.dwBytesRecorded;
        if (g_bMusicPlaying && g_nEmptyBuffers) {
            ConvertInfo* ci = &ciStreamBuffers[nCurrentBuffer];
            ci->dwStartOffset = 0;
            ci->dwMaxLength = OUT_BUFFER_SIZE;
            ci->tkStart = 0;
            ci->dwBytesRecorded = 0;
            ci->bTimesUp = FALSE;
            int nChkErr = ConvertToBuffer(0, ci);
            if (nChkErr == CONVERTERR_NOERROR) {
                ci->mhBuffer.dwBytesRecorded = ci->dwBytesRecorded;
                MMRESULT mmr = midiStreamOut(hStream, &ci->mhBuffer, sizeof(MIDIHDR));
                if (mmr == MMSYSERR_NOERROR) {
                    nCurrentBuffer = (nCurrentBuffer + 1) % NUM_STREAM_BUFFERS;
                    g_nEmptyBuffers--;
                    return;
                }
                g_mmrMusic = mmr;
            } else if (nChkErr == CONVERTERR_DONE) {
                bReachedEnd = TRUE;
                uCallbackStatus = STATUS_WAITINGFOREND;
                return;
            }
            ConverterCleanup();
        }
    } else if (uMsg == MOM_POSITIONCB) {
        MIDIHDR* pmh = (MIDIHDR*)dwParam1;
        MIDIEVENT* pme = (MIDIEVENT*)(pmh->lpData + pmh->dwOffset);
        DWORD ev = pme->dwEvent;
        if ((ev & 0xf0) == 0xb0 && (ev & 0xff00) != 0x2700 && (ev & 0xff00) == 0x0700) {
            dwVolCache[ev & 0x0f] = (ev >> 16) & 0x7f;
            SetChannelVolume(pme->dwEvent & 0x0f, g_nMusicLevel * 10);
        }
    }
}

// 0x419600  dwVolume is per mille of each channel's own volume
void SetAllChannelVolumes(DWORD dwVolume)
{
    if (!g_bMusicPlaying)
        return;
    for (DWORD ch = 0; ch < 16; ch++) {
        MMRESULT mmr = midiOutShortMsg((HMIDIOUT)hStream,
                                       ((dwVolume * dwVolCache[ch]) / 1000) << 16 | (0xb0 + ch) | 0x0700);
        if (mmr != MMSYSERR_NOERROR) {
            g_mmrMusic = mmr;
            return;
        }
    }
}

// 0x419670
void SetChannelVolume(DWORD dwChannel, DWORD dwVolume)
{
    if (!g_bMusicPlaying)
        return;
    MMRESULT mmr = midiOutShortMsg((HMIDIOUT)hStream,
                                   ((dwVolCache[dwChannel] * dwVolume) / 1000) << 16 | dwChannel | 0x07b0);
    if (mmr != MMSYSERR_NOERROR)
        g_mmrMusic = mmr;
}

// 0x4196c0
void CreateBufferEvent(void)
{
    hBufferReturnEvent = CreateEventA(NULL, FALSE, FALSE, "Wait For Buffer Return");
}

// 0x4196e0
void Music_Start(void)
{
    if (!g_nMusicLevel)
        return;
    if (g_bMusicPaused) {
        Music_Resume();
        return;
    }
    if (g_bMusicPlaying) {
        Music_Stop();
        g_bMusicPlaying = false;
    }
    int ret = StreamBufferSetup();
    if (ret != 0)
        return;
    bFileOpen = TRUE;
    uCallbackStatus = STATUS_CALLBACKALIVE;
    MMRESULT mmr = midiStreamRestart(hStream);
    if (mmr != MMSYSERR_NOERROR) {
        g_mmrMusic = mmr;
        return;
    }
    g_bMusicPlaying = true;
}

// 0x419750
void Music_Stop(void)
{
    MMRESULT mmr;
    if (bFileOpen || g_bMusicPlaying || uCallbackStatus != STATUS_CALLBACKDEAD) {
        g_bMusicPaused = FALSE;
        g_bMusicPlaying = false;
        if (uCallbackStatus != STATUS_CALLBACKDEAD && uCallbackStatus != STATUS_WAITINGFOREND)
            uCallbackStatus = STATUS_KILLCALLBACK;
        mmr = midiStreamStop(hStream);
        if (mmr != MMSYSERR_NOERROR) {
            g_mmrMusic = mmr;
            return;
        }
        mmr = midiOutReset((HMIDIOUT)hStream);
        if (mmr != MMSYSERR_NOERROR) {
            g_mmrMusic = mmr;
            return;
        }
        if (WaitForSingleObject(hBufferReturnEvent, 2000) == WAIT_TIMEOUT)
            uCallbackStatus = STATUS_CALLBACKDEAD;
        if (uCallbackStatus != STATUS_CALLBACKDEAD)
            return;
    }
    uCallbackStatus = STATUS_CALLBACKALIVE;
    if (bFileOpen) {
        ConverterCleanup();
        StreamBufferCleanup();
        if (hStream != NULL) {
            mmr = midiStreamClose(hStream);
            if (mmr != MMSYSERR_NOERROR)
                g_mmrMusic = mmr;
            hStream = NULL;
        }
        bFileOpen = FALSE;
    }
}

// 0x419840
void Music_Resume(void)
{
    midiStreamRestart(hStream);
    g_bMusicPaused = FALSE;
}

// 0x419860  any file in Music\*.mid
void PlayRandomMusic(void)
{
    char name[260];
    RandomFile("Music\\*.mid", name);
    PlayMusic(name);
}

// 0x419890  Music/<name>
void PlayMusic(LPCSTR name)
{
    Trace("StreamPlay");
    if (hBufferReturnEvent == NULL)
        CreateBufferEvent();
    if (bFileOpen)
        Music_Stop();
    wsprintfA(szFileBuffer, "Music/%s", name);
    Music_Start();
}

// 0x4198e0
void MusicShutdown(void)
{
    if (hStream != NULL)
        Music_Stop();
    StreamBufferCleanup();
    if (hStream != NULL) {
        MMRESULT mmr = midiStreamClose(hStream);
        if (mmr != MMSYSERR_NOERROR)
            g_mmrMusic = mmr;
        hStream = NULL;
    }
    CloseHandle(hBufferReturnEvent);
}

// 0x419930
void SetMusicLevel(int volume)
{
    if (!Music_NoError())
        return;
    if (volume < 0)
        volume = 0;
    else if (volume > 100)
        volume = 100;
    SetAllChannelVolumes(volume * 10);
    g_nMusicLevel = volume;
}


// 0x419970  how many files (not folders) match the pattern
int CountFiles(LPCSTR pattern)
{
    struct _finddata_t fd;
    int n = 0;
    intptr_t h = _findfirst(pattern, &fd);
    if (h == -1)
        return 0;
    do {
        if (!(fd.attrib & _A_SUBDIR))
            n++;
    } while (_findnext(h, &fd) == 0);
    _findclose(h);
    return n;
}

// 0x4199d0  the name (without the folder) of the i-th file matching the pattern; "" if none
bool NthFile(LPCSTR pattern, int i, char* name)
{
    struct _finddata_t fd;
    int n = 0;
    intptr_t h = _findfirst(pattern, &fd);
    if (h != -1) {
        do {
            if (!(fd.attrib & _A_SUBDIR)) {
                if (n == i) {
                    strcpy(name, fd.name);
                    _findclose(h);
                    return true;
                }
                n++;
            }
        } while (_findnext(h, &fd) == 0);
        _findclose(h);
        *name = 0;
    }
    return false;
}

// 0x419a80  a random file matching the pattern; "" if none
bool RandomFile(LPCSTR pattern, char* name)
{
    int n = CountFiles(pattern);
    if (n == 0) {
        *name = 0;
        return false;
    }
    return NthFile(pattern, bd_rand() % n, name);
}
