// sound.cpp - DirectSound wave effects (original 0x405510-0x4060d7).

#include <string.h>
#include "sound.h"

LPDIRECTSOUND   g_lpDS;                 // 0x43a340
int             g_bDSoundOK;            // 0x43a344
int             g_nSoundVolume = 100;   // 0x42d2f8  effects volume, 1-100

// 0x405510
int Sound_Init(HWND hWnd)
{
    if (DirectSoundCreate(NULL, &g_lpDS, NULL) != DS_OK) {
        Sound_Release();
        return 0;
    }
    if (g_lpDS->SetCooperativeLevel(hWnd, DSSCL_NORMAL) == DS_OK) {
        g_bDSoundOK = 1;
        return 1;
    }
    Sound_Release();
    return 0;
}

// 0x405560
int Sound_Release(void)
{
    if (g_lpDS != NULL) {
        g_lpDS->Release();
        g_lpDS = NULL;
    }
    g_bDSoundOK = 0;
    return 1;
}

// 0x405590
int Sound_Shutdown(void)
{
    return Sound_Release();
}

// 0x4055d0  load a wave and create its DirectSound buffers. A name without an extension
// is looked for as BDwaves\<name>.wav, then ..\BDwaves\<name>.wav; a name with one as
// <name>, then ..\<name>. Failing both, a WAVE resource of that name is used.
int Sound::Load(LPCSTR lpName, LPCSTR module)
{
    char path[256];
    char exePath[256];

    Free();
    strcpy(name, lpName);
    DiskFile file;

    int len = (int)strlen(lpName);
    BOOL noExtension = (len < 4) ? TRUE : (lpName[len - 4] != '.');
    if (noExtension) {
        wsprintfA(path, "BDwaves\\%s.wav", lpName);
        file.Open(path, GENERIC_READ, 1);
        if (file.isOpen)
            goto readFile;
        wsprintfA(path, "..\\BDwaves\\%s.wav", lpName);
    } else {
        wsprintfA(path, "%s", lpName);
        file.Open(path, GENERIC_READ, 1);
        if (file.isOpen)
            goto readFile;
        wsprintfA(path, "..\\%s", lpName);
    }
    file.Open(path, GENERIC_READ, 1);
    if (!file.isOpen) {
        if (module == NULL) {
            GetModuleFileNameA(NULL, exePath, sizeof(exePath));
            module = exePath;
        }
        HMODULE hMod = LoadLibraryA(module);
        if (hMod == NULL)
            return 0;
        HRSRC hRes = FindResourceA(hMod, lpName, "WAVE");
        if (hRes == NULL)
            return 0;
        HGLOBAL hData = LoadResource(hMod, hRes);
        if (hData == NULL)
            return 0;
        data = (BYTE*)LockResource(hData);
        size = SizeofResource(hMod, hRes);
        FreeLibrary(hMod);
        fromResource = 1;
        goto haveData;
    }

readFile:
    size = file.size;
    data = (BYTE*)GlobalLock(GlobalAlloc(GMEM_MOVEABLE | GMEM_SHARE, size));
    if (data == NULL)
        return 0;
    file.Read(data, size);
    fromResource = 0;
    file.Close();

haveData:
    if (!g_bDSoundOK)
        return 1;
    return CreateBuffers();
}

// 0x4058b0  one static buffer holding the wave, plus three duplicates sharing its memory
int Sound::CreateBuffers()
{
    BYTE wfx[20];       // WAVEFORMATEX; GetFormat reads 18 bytes
    DSBUFFERDESC dsbd;

    buffers = (LPDIRECTSOUNDBUFFER*)operator new(4 * sizeof(LPDIRECTSOUNDBUFFER));
    DWORD bytes = GetDataSize();
    GetFormat((WAVEFORMATEX*)wfx);
    dsbd.dwSize = sizeof(DSBUFFERDESC);     // 0x14: the DirectX 3 layout
    dsbd.dwFlags = DSBCAPS_STATIC | DSBCAPS_CTRLFREQUENCY | DSBCAPS_CTRLPAN | DSBCAPS_CTRLVOLUME;
    dsbd.dwBufferBytes = bytes;
    dsbd.dwReserved = 0;
    dsbd.lpwfxFormat = (WAVEFORMATEX*)wfx;
    if (g_lpDS->CreateSoundBuffer(&dsbd, &buffers[0], NULL) != DS_OK)
        return 0;
    if (Fill() != true)
        return 0;
    for (int i = 1; i < 4; i++) {
        if (g_lpDS->DuplicateSoundBuffer(buffers[0], &buffers[i]) != DS_OK)
            return 0;
    }
    return 1;
}

// 0x405980  copy the wave's sample data into the first buffer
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

// 0x4059f0  play on the next of the four buffers, skipping ones that are looping.
// volume 1-100 maps to -20 dB .. 0 dB.
HRESULT Sound::Play(int volume, int loop)
{
    if (data == NULL || !g_bDSoundOK || volume < 1)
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

// 0x405b10
int Sound::StopAll()
{
    if (data != NULL && g_bDSoundOK) {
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

// 0x405b70
bool Sound::Restore()
{
    if (buffers[current]->Restore() == DS_OK)
        return Fill();
    return false;
}

// Opens the in-memory wave for mmio. The original never closes these handles.
static HMMIO OpenMemoryWave(BYTE* data, DWORD size)
{
    MMIOINFO mmioinfo;
    memset(&mmioinfo, 0, sizeof(mmioinfo));
    mmioinfo.pIOProc = NULL;
    mmioinfo.cchBuffer = size;
    mmioinfo.fccIOProc = FOURCC_MEM;
    mmioinfo.adwInfo[0] = 0;
    mmioinfo.pchBuffer = (HPSTR)data;
    HMMIO hmmio;
    hmmio = mmioOpenA(NULL, &mmioinfo, MMIO_READWRITE);    // 0x4060c0
    return hmmio;
}

// 0x405ba0
int Sound::GetFormat(WAVEFORMATEX* lpwfx)
{
    if (data == NULL)
        return 0;
    HMMIO hmmio = OpenMemoryWave(data, size);
    MMCKINFO ckRiff, ckFmt;
    ckRiff.fccType = mmioFOURCC('W', 'A', 'V', 'E');
    mmioDescend(hmmio, &ckRiff, NULL, MMIO_FINDRIFF);
    ckFmt.ckid = mmioFOURCC('f', 'm', 't', ' ');
    mmioDescend(hmmio, &ckFmt, &ckRiff, MMIO_FINDCHUNK);
    mmioRead(hmmio, (HPSTR)lpwfx, 18);
    mmioAscend(hmmio, &ckFmt, 0);
    return 1;
}

// 0x405c60
DWORD Sound::GetDataSize()
{
    if (data == NULL)
        return 0;
    HMMIO hmmio = OpenMemoryWave(data, size);
    MMCKINFO ckRiff, ckData;
    ckRiff.fccType = mmioFOURCC('W', 'A', 'V', 'E');
    mmioDescend(hmmio, &ckRiff, NULL, MMIO_FINDRIFF);
    ckData.ckid = mmioFOURCC('d', 'a', 't', 'a');
    mmioDescend(hmmio, &ckData, &ckRiff, MMIO_FINDCHUNK);
    return ckData.cksize;
}

// 0x405d00  read the sample data into *lplpData (allocated if NULL, else at most maxSize bytes)
DWORD Sound::ReadData(BYTE** lplpData, DWORD maxSize)
{
    if (data == NULL)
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

// 0x405de0  note: when the wave data is freed the buffers are not released
int Sound::Free()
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
            return 1;
        }
    }
    if (g_bDSoundOK && buffers != NULL) {
        for (int i = 0; i < 4; i++)
            buffers[i]->Release();
        buffers = NULL;
    }
    return 0;
}

// 0x405e60
void Sound_Free(Sound* s)
{
    s->Free();
}

// ===========================================================================
// DiskFile

// 0x405e70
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

// 0x405eb0
DiskFile::~DiskFile()
{
    if (isOpen)
        Close();
}

// 0x405ec0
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

// 0x405f60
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

// 0x405fe0
BOOL DiskFile::Close()
{
    if (!isOpen || hFile == INVALID_HANDLE_VALUE)
        return -1;
    isOpen = 0;
    status = 0;
    return CloseHandle(hFile);
}

// 0x425b50  an empty function in the runtime area, called when switching from writing
// to reading.
static int DiskFile_Sync(void)
{
    return 0;
}

// 0x406010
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

// 0x406060
HANDLE DiskFile_CreateRead(LPCSTR path)
{
    return CreateFileA(path, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
}

// 0x406080
HANDLE DiskFile_CreateWrite(LPCSTR path)
{
    return CreateFileA(path, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
}

// 0x4060a0
HANDLE DiskFile_CreateReadWrite(LPCSTR path)
{
    return CreateFileA(path, GENERIC_READ | GENERIC_WRITE, 0, NULL, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
}
