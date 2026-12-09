// sound.cpp - DirectSound wave effects (original 0x4192c0-0x419f2f).

#include <string.h>
#include "sound.h"

LPDIRECTSOUND   g_lpDS;                 // 0x49bf40
bool            g_bDSoundOK;            // 0x49bf44
int             g_nSoundLevel = 100;    // 0x453d44
int             g_nVoiceLevel = 100;    // 0x453d48

// 0x4192c0
bool Sound_Init(HWND hWnd)
{
    if (DirectSoundCreate(NULL, &g_lpDS, NULL) != DS_OK) {
        Sound_Release();
        return false;
    }
    if (g_lpDS->SetCooperativeLevel(hWnd, DSSCL_NORMAL) == DS_OK) {
        g_bDSoundOK = true;
        return true;
    }
    Sound_Release();
    return false;
}

// 0x419310
bool Sound_Release(void)
{
    if (g_lpDS != NULL) {
        g_lpDS->Release();
        g_lpDS = NULL;
    }
    g_bDSoundOK = false;
    return true;
}

// 0x419340  the compiler kept a second copy of Sound_Release
bool Sound_Shutdown(void)
{
    if (g_lpDS != NULL) {
        g_lpDS->Release();
        g_lpDS = NULL;
    }
    g_bDSoundOK = false;
    return true;
}

// 0x419350
Sound::Sound()
{
    data = NULL;
    size = 0;
    fromResource = false;
    buffers = NULL;
    unused0d = 0;
    current = 0;
}

// 0x419370
Sound::Sound(LPCSTR name, LPCSTR module)
{
    data = NULL;
    size = 0;
    fromResource = false;
    buffers = NULL;
    unused0d = 0;
    current = 0;
    Load(name, module);
}

// 0x4193a0  QUIRK: Free releases the data or the buffers, not both (see Free), so the
// DirectSound buffers of a loaded effect are never released.
Sound::~Sound()
{
    Free();
}

// 0x4193b0
bool Sound::IsLoaded()
{
    if (this == NULL)
        return false;
    return data != NULL;
}

// 0x4193d0  load a wave and create its DirectSound buffers. A name without an extension
// is looked for as Waves/<name>.wav, then ../Waves/<name>.wav; a name with one as
// <name>, then ../<name>. Failing both, a WAVE resource of that name is used.
// Without DirectSound the data is still loaded and the call succeeds.
bool Sound::Load(LPCSTR lpName, LPCSTR module)
{
    char path[256];
    char exePath[256];

    Free();
    DiskFile file;

    int len = (int)strlen(lpName);
    bool noExtension = (len < 4) ? true : (lpName[len - 4] != '.');
    if (noExtension) {
        wsprintfA(path, "Waves/%s.wav", lpName);
        file.Open(path, GENERIC_READ, 1);
        if (file.isOpen)
            goto readFile;
        wsprintfA(path, "../Waves/%s.wav", lpName);
    } else {
        wsprintfA(path, "%s", lpName);
        file.Open(path, GENERIC_READ, 1);
        if (file.isOpen)
            goto readFile;
        wsprintfA(path, "../%s", lpName);
    }
    file.Open(path, GENERIC_READ, 1);
    if (!file.isOpen) {
        if (module == NULL) {
            GetModuleFileNameA(NULL, exePath, sizeof(exePath));
            module = exePath;
        }
        HMODULE hMod = LoadLibraryA(module);
        if (hMod == NULL)
            return false;
        HRSRC hRes = FindResourceA(hMod, lpName, "WAVE");
        if (hRes == NULL)
            return false;
        HGLOBAL hData = LoadResource(hMod, hRes);
        if (hData == NULL)
            return false;
        data = (BYTE*)LockResource(hData);
        size = SizeofResource(hMod, hRes);
        FreeLibrary(hMod);
        fromResource = true;
        goto haveData;
    }

readFile:
    size = file.size;
    data = (BYTE*)GlobalLock(GlobalAlloc(GMEM_MOVEABLE | GMEM_SHARE, size));
    if (data == NULL)
        return false;
    file.Read(data, size);
    fromResource = false;
    file.Close();

haveData:
    if (!g_bDSoundOK)
        return true;
    return CreateBuffers();
}

// 0x419680  one static buffer holding the wave, plus three duplicates sharing its memory
bool Sound::CreateBuffers()
{
    BYTE wfx[20];       // WAVEFORMATEX; GetFormat reads 18 bytes
    DSBUFFERDESC dsbd;

    buffers = (LPDIRECTSOUNDBUFFER*)operator new(4 * sizeof(LPDIRECTSOUNDBUFFER));
    DWORD bytes = GetDataSize();
    GetFormat((WAVEFORMATEX*)wfx);
    dsbd.dwSize = 0x14;     // the DirectX 3 layout, without guid3DAlgorithm
    dsbd.dwFlags = DSBCAPS_STATIC | DSBCAPS_CTRLFREQUENCY | DSBCAPS_CTRLPAN | DSBCAPS_CTRLVOLUME;
    dsbd.dwBufferBytes = bytes;
    dsbd.dwReserved = 0;
    dsbd.lpwfxFormat = (WAVEFORMATEX*)wfx;
    if (g_lpDS->CreateSoundBuffer(&dsbd, &buffers[0], NULL) != DS_OK)
        return false;
    if (!Fill())
        return false;
    for (int i = 1; i < 4; i++) {
        if (g_lpDS->DuplicateSoundBuffer(buffers[0], &buffers[i]) != DS_OK)
            return false;
    }
    return true;
}

// 0x419750  copy the wave's sample data into the first buffer
bool Sound::Fill()
{
    DWORD bytes = GetDataSize();
    void* p1;
    DWORD n1 = bytes;
    if (buffers[0]->Lock(0, bytes, &p1, &n1, NULL, NULL, 0) != DS_OK)
        return false;
    n1 = ReadData((BYTE**)&p1, n1);
    return buffers[0]->Unlock(p1, n1, NULL, 0) == DS_OK;
}

// 0x4197c0  play on the next of the four buffers, skipping ones that are looping.
// volume 1-100 maps to -20 dB .. 0 dB; 0 or less plays nothing.
HRESULT Sound::Play(int volume, bool loop)
{
    if (this == NULL || !g_bDSoundOK || !IsLoaded() || volume < 1)
        return 0;
    int vol = volume;
    if (vol > 100)
        vol = 100;

    DWORD status;
    int i;
    do {
        i = (current + 1) & 3;
        current = i;
        buffers[i]->GetStatus(&status);
    } while ((status & DSBSTATUS_LOOPING) && (status & DSBSTATUS_PLAYING));

    if (status & DSBSTATUS_BUFFERLOST) {
        Restore();
        // the original re-reads the status byte here; it is unchanged
    }
    if (status & DSBSTATUS_PLAYING) {
        buffers[i]->Stop();
        buffers[i]->SetCurrentPosition(0);
    }
    buffers[i]->SetPan(0);
    buffers[i]->SetVolume(vol * 2000 / 100 - 2000);
    if (loop)
        return buffers[i]->Play(0, 0, DSBPLAY_LOOPING);
    return buffers[i]->Play(0, 0, 0);
}

// 0x4198f0
int Sound::StopAll()
{
    if (this != NULL && IsLoaded() && g_bDSoundOK) {
        for (int i = 0; i < 4; i++) {
            DWORD status;
            buffers[i]->GetStatus(&status);
            if (status & DSBSTATUS_PLAYING) {
                buffers[i]->Stop();
                buffers[i]->SetCurrentPosition(0);
            }
        }
    }
    return 0;
}

// 0x419950  true while any of the four buffers is playing
bool Sound::IsPlaying()
{
    if (!IsLoaded() || !g_bDSoundOK)
        return false;
    for (int i = 0; i < 4; i++) {
        DWORD status;
        buffers[i]->GetStatus(&status);
        if (status & DSBSTATUS_PLAYING)
            return true;
    }
    return false;
}

// 0x4199a0
bool Sound::Restore()
{
    if (buffers[current]->Restore() == DS_OK)
        return Fill();
    return false;
}

// Opens the in-memory wave for mmio (0x419f10, a one-member wrapper class).
// QUIRK: the original never closes these handles.
static HMMIO OpenMemoryWave(BYTE* data, DWORD size)
{
    MMIOINFO mmioinfo;
    memset(&mmioinfo, 0, sizeof(mmioinfo));
    mmioinfo.cchBuffer = size;
    mmioinfo.pchBuffer = (HPSTR)data;
    mmioinfo.pIOProc = NULL;
    mmioinfo.fccIOProc = FOURCC_MEM;
    mmioinfo.adwInfo[0] = 0;
    return mmioOpenA(NULL, &mmioinfo, MMIO_READWRITE);
}

// 0x4199d0
bool Sound::GetFormat(WAVEFORMATEX* lpwfx)
{
    if (!IsLoaded())
        return false;
    HMMIO hmmio = OpenMemoryWave(data, size);
    MMCKINFO ckRiff, ckFmt;
    ckRiff.fccType = mmioFOURCC('W', 'A', 'V', 'E');
    mmioDescend(hmmio, &ckRiff, NULL, MMIO_FINDRIFF);
    ckFmt.ckid = mmioFOURCC('f', 'm', 't', ' ');
    mmioDescend(hmmio, &ckFmt, &ckRiff, MMIO_FINDCHUNK);
    mmioRead(hmmio, (HPSTR)lpwfx, 18);
    mmioAscend(hmmio, &ckFmt, 0);
    return true;
}

// 0x419a90
DWORD Sound::GetDataSize()
{
    if (!IsLoaded())
        return 0;
    HMMIO hmmio = OpenMemoryWave(data, size);
    MMCKINFO ckRiff, ckData;
    ckRiff.fccType = mmioFOURCC('W', 'A', 'V', 'E');
    mmioDescend(hmmio, &ckRiff, NULL, MMIO_FINDRIFF);
    ckData.ckid = mmioFOURCC('d', 'a', 't', 'a');
    mmioDescend(hmmio, &ckData, &ckRiff, MMIO_FINDCHUNK);
    return ckData.cksize;
}

// 0x419b30  read the sample data into *lplpData (allocated if NULL, else at most maxSize bytes)
DWORD Sound::ReadData(BYTE** lplpData, DWORD maxSize)
{
    if (!IsLoaded())
        return 0;
    HMMIO hmmio = OpenMemoryWave(data, size);
    MMCKINFO ckRiff, ckData;
    ckRiff.fccType = mmioFOURCC('W', 'A', 'V', 'E');
    mmioDescend(hmmio, &ckRiff, NULL, MMIO_FINDRIFF);
    ckData.ckid = mmioFOURCC('d', 'a', 't', 'a');
    mmioDescend(hmmio, &ckData, &ckRiff, MMIO_FINDCHUNK);
    if (*lplpData == NULL)
        *lplpData = (BYTE*)GlobalLock(GlobalAlloc(GMEM_MOVEABLE, ckData.cksize));
    else if (maxSize < ckData.cksize)
        ckData.cksize = maxSize;
    if (*lplpData != NULL)
        mmioRead(hmmio, (HPSTR)*lplpData, ckData.cksize);
    return ckData.cksize;
}

// 0x419c10  QUIRK: when the wave data is freed the buffers are not released
bool Sound::Free()
{
    if (data != NULL) {
        HGLOBAL h = GlobalHandle(data);
        if (h != NULL) {
            if (!fromResource) {
                GlobalUnlock(h);
                GlobalFree(h);
            } else {
                FreeResource(h);
            }
            data = NULL;
            size = 0;
            return true;
        }
    }
    if (g_bDSoundOK && buffers != NULL) {
        for (int i = 0; i < 4; i++)
            buffers[i]->Release();
        buffers = NULL;
    }
    return false;
}

// 0x419ca0
void Sound_Free(Sound* s)
{
    s->Free();
}

// ===========================================================================
// DiskFile

// 0x419cb0
DiskFile::DiskFile()
{
    name[0] = 0;
    access = 0;
    lastOp = 0;
    hFile = INVALID_HANDLE_VALUE;
    size = 0;
    isOpen = 0;
    status = DISKFILE_NOTOPENED;
}

// 0x419cf0
DiskFile::~DiskFile()
{
    if (isOpen)
        Close();
}

// 0x419d10
DWORD DiskFile::Open()
{
    if (isOpen || status != 0)
        return status;
    if ((access & GENERIC_READ) && (access & GENERIC_WRITE))
        hFile = DiskFile_CreateReadWrite(name);
    else if (access & GENERIC_READ)
        hFile = DiskFile_CreateRead(name);
    else if (access & GENERIC_WRITE)
        hFile = DiskFile_CreateWrite(name);
    if (hFile == INVALID_HANDLE_VALUE) {
        status |= DISKFILE_OPENFAILED;
        return status;
    }
    isOpen = 1;
    size = GetFileSize(hFile, NULL);
    return status;
}

// 0x419db0
DWORD DiskFile::Open(const char* path, DWORD acc, int openNow)
{
    strcpy(name, path);
    lastOp = 0;
    access = acc;
    hFile = INVALID_HANDLE_VALUE;
    size = 0;
    isOpen = 0;
    status = 0;
    if (!openNow)
        return 1;
    return Open();
}

// 0x419e30
BOOL DiskFile::Close()
{
    if (!isOpen || hFile == INVALID_HANDLE_VALUE)
        return -1;
    isOpen = 0;
    status = 0;
    return CloseHandle(hFile);
}

// 0x419d00  an empty function, called when switching from writing to reading
static int DiskFile_Sync(void)
{
    return 0;
}

// 0x419e60
void DiskFile::Read(void* buf, DWORD count)
{
    DWORD nRead;
    if (lastOp == 2)
        DiskFile_Sync();
    lastOp = 1;
    ReadFile(hFile, buf, count, &nRead, NULL);
    if (nRead < count)
        status |= DISKFILE_SHORTREAD;
}

// 0x419eb0
HANDLE DiskFile_CreateRead(LPCSTR path)
{
    return CreateFileA(path, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
}

// 0x419ed0
HANDLE DiskFile_CreateWrite(LPCSTR path)
{
    return CreateFileA(path, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
}

// 0x419ef0
HANDLE DiskFile_CreateReadWrite(LPCSTR path)
{
    return CreateFileA(path, GENERIC_READ | GENERIC_WRITE, 0, NULL, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
}
