// settings.cpp - Blast.ini, the registration key, saved games, hot-seat player switching and
// the cheat codes. As in 2.03 this is two blocks: 0x42fa50-0x430a1f (between title and net) and
// the cheat codes 0x43c770-0x43cecf (after the battle, before blast.cpp).

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "blast.h"
#include "widget.h"
#include "sound.h"

char    g_szOwnerName[0x80];                    // 0x4a0428
bool    g_bSharedCopy;                          // 0x4a04a8  (2.03) started by a path beginning
                                                //   with '/' or '\' (a network share): the
                                                //   callsign is the computer's name, no saving
char    g_szOwnerCallsign[sizeof(g_szOwnerCallsign)];   // 0x4a04b0
char    g_szBlastNet[sizeof(g_szBlastNet)];     // 0x4a04c8
char    g_szOwnerRegkey[0x80];                  // 0x4a04d8
char    g_szOwnerAddr1[0x80];                   // 0x4a0558
char    g_szOwnerAddr2[0x80];                   // 0x4a05d8
#ifdef BD_ORIGINAL
static char g_szIniBuf[0x100];
#else
static char g_szIniBuf[MAX_PATH];
#endif
char*   g_szIniPath = g_szIniBuf;               // 0x4a0658  Blast.ini beside the exe (an array in the original)
NetPlayer g_NetPlayers[8];                      // 0x4a0758  each player's store and view
static char s_szCheat[0x50];                    // 0x4a1048  keys typed in the store
static int  s_nCheat;                           // 0x4a1098

// 2.03: "Home=" (0x457824) is still in the table but nothing reads or writes it
static const char* s_pszDefaultBlastNet = "www.FFIends.com";   // 0x457808
static const char* s_pszOwnerName     = "OwnerName=";          // 0x457810
static const char* s_pszOwnerAddr1    = "OwnerAddr1=";         // 0x457814
static const char* s_pszOwnerAddr2    = "OwnerAddr2=";         // 0x457818
static const char* s_pszOwnerRegkey   = "OwnerRegkey=";        // 0x45781c
static const char* s_pszOwnerCallsign = "OwnerCallsign=";      // 0x457820
static const char* s_pszSoundLevel    = "SoundLevel=";         // 0x457828
static const char* s_pszVoiceLevel    = "VoiceLevel=";         // 0x45782c
static const char* s_pszMusicLevel    = "MusicLevel=";         // 0x457830
static const char* s_pszBlastNet      = "BlastNet=";           // 0x457834
static const char  s_szKeyDigits[]    = "ABCDEFGHJKLMNPQRSTUVWXYZ23456789";   // 0x457838

static bool IniPath(const char* cmd, char* out);
static bool FindSection(const char* text, const char* name, int* start, int* end);
static bool GetKey(const char* key, char* out, const char* text, int len);
static void WriteSave(HANDLE h);
static void ReadSave(HANDLE h);
static bool SaveFits(HANDLE h);
static void FanWriteSave(HANDLE h);     // FAN
static bool FanReadSave(HANDLE h);      // FAN
static void WriteNetPlayers(HANDLE h);
static void ReadNetPlayers(HANDLE h);
static void DebugDumpShots(void);

// 0x42fa50  defaults, then the [Blast] section of the ini. Rewritten in 2.03: no Home key
// (2.01 ignored another computer's callsign by it), a "BlastNet==..." left by 2.01's
// SaveSettings is reset to the default, and the keys are looked for only inside [Blast].
void LoadSettings(void)
{
    char computer[20];
    char value[256];
    int start, end;
    DWORD n;

    char* cmd = GetCommandLineA();
    // QUIRK: a quoted command line (as Explorer starts it) never counts as shared.
    g_bSharedCopy = (*cmd == '/' || *cmd == '\\');
    strcpy(g_szOwnerCallsign, "Player");
    g_szOwnerName[0] = 0;
    g_szOwnerAddr1[0] = 0;
    g_szOwnerAddr2[0] = 0;
    g_szOwnerRegkey[0] = 0;
    n = sizeof(computer);
    GetComputerNameA(computer, &n);     // QUIRK: not used any more
    strcpy(g_szBlastNet, s_pszDefaultBlastNet);
    g_nMusicLevel = 100;
    g_nVoiceLevel = 100;
    g_nSoundLevel = 100;
    // QUIRK: +1 skips the quote around the exe path; an unquoted command line loses its
    // first character, and "BLAST.EXE" in capitals is not found (no settings then).
    // FAN: Blast.ini beside the exe, wherever it was started from (see FanExeFile)
    FanExeFile("Blast.ini", g_szIniPath, MAX_PATH);
    char* text = LoadTextFile(g_szIniPath);
    if (text == NULL || *text == 0)
        return;     // QUIRK: an empty text is not freed
    if (FindSection(text, "Blast", &start, &end)) {
        // 2.03 passes the section's length (2.01 passed its end, so a key further down, in
        // a later section, could still be found)
        int len = end - start;
        GetKey(s_pszOwnerName, g_szOwnerName, text + start, len);
        GetKey(s_pszOwnerAddr1, g_szOwnerAddr1, text + start, len);
        GetKey(s_pszOwnerAddr2, g_szOwnerAddr2, text + start, len);
        GetKey(s_pszOwnerRegkey, g_szOwnerRegkey, text + start, len);
        GetKey(s_pszOwnerCallsign, g_szOwnerCallsign, text + start, len);
        // QUIRK: GetKey empties the buffer first, so an ini without a BlastNet line (or with
        // "BlastNet=") leaves the server name empty.
        GetKey(s_pszBlastNet, g_szBlastNet, text + start, len);
        if (g_szBlastNet[0] == '=')
            StrCopyN(g_szBlastNet, s_pszDefaultBlastNet, 0x10);
        if (GetKey(s_pszSoundLevel, value, text + start, len))
            sscanf(value, "%d", &g_nSoundLevel);
        if (GetKey(s_pszVoiceLevel, value, text + start, len))
            sscanf(value, "%d", &g_nVoiceLevel);
        if (GetKey(s_pszMusicLevel, value, text + start, len))
            sscanf(value, "%d", &g_nMusicLevel);
        if (g_szOwnerCallsign[0] == 0 || g_bSharedCopy) {
            n = 0x14;
            GetComputerNameA(g_szOwnerCallsign, &n);
        }
    }
    free(text);
}

// 0x42fd40  writes the ini, unless started from a share. 2.03: always (2.01 only on the
// computer named by Home, which its own empty Blast.ini never set, so it never wrote);
// BlastNet only when it is not empty and not the default (compared ignoring case).
// 2.04 added the "not empty" test: 2.03 wrote "BlastNet=" back for an empty name.
void SaveSettings(void)
{
    if (g_bSharedCopy)
        return;
    HANDLE h = FileCreate(g_szIniPath);
    if (h == INVALID_HANDLE_VALUE)
        return;
    FileWriteString(h, "[Blast]\r\n");
    if (g_szOwnerName[0] != 0)     FilePrintf(h, "%s%s\r\n", s_pszOwnerName, g_szOwnerName);
    if (g_szOwnerAddr1[0] != 0)    FilePrintf(h, "%s%s\r\n", s_pszOwnerAddr1, g_szOwnerAddr1);
    if (g_szOwnerAddr2[0] != 0)    FilePrintf(h, "%s%s\r\n", s_pszOwnerAddr2, g_szOwnerAddr2);
    if (g_szOwnerRegkey[0] != 0)   FilePrintf(h, "%s%s\r\n", s_pszOwnerRegkey, g_szOwnerRegkey);
    if (g_szOwnerCallsign[0] != 0) FilePrintf(h, "%s%s\r\n", s_pszOwnerCallsign, g_szOwnerCallsign);
    if (g_szBlastNet[0] != 0 && !StrSameNoCase(g_szBlastNet, s_pszDefaultBlastNet))
        FilePrintf(h, "%s%s\r\n", s_pszBlastNet, g_szBlastNet);
    // QUIRK: a level of 100 (the default) is never written.
    if (g_nSoundLevel >= 0 && g_nSoundLevel < 100) FilePrintf(h, "%s%d\r\n", s_pszSoundLevel, g_nSoundLevel);
    if (g_nVoiceLevel >= 0 && g_nVoiceLevel < 100) FilePrintf(h, "%s%d\r\n", s_pszVoiceLevel, g_nVoiceLevel);
    if (g_nMusicLevel >= 0 && g_nMusicLevel < 100) FilePrintf(h, "%s%d\r\n", s_pszMusicLevel, g_nMusicLevel);
    FileClose(h);
    FanSaveSettings();      // FAN: the [FanPatch] section, after the file is rewritten
}

// 0x42fee0  the registration key: 20 characters, two groups of eight base-32 digits (at
// 0-3,5-8 and 10-13,15-18; the rest are dashes, never checked). Each group is raised to e
// mod m; the key is good if the second result is the first plus one.
bool CheckRegkey(void)
{
    BigNum e(0), m(0), a(0), b(0);
    e.FromHex("0x9e5cafa75d");
    m.FromHex("0xeeba8363a9");
    if (strlen(g_szOwnerRegkey) != 20)
        return false;
    for (int i = 1; i < 9; i++) {
        int k = (i > 4) ? i : i - 1;
        int v = 0;
        while (v < 32 && s_szKeyDigits[v] != g_szOwnerRegkey[k])
            v++;
        if (v == 32)
            return false;
        a = a.Shl(5).Add(BigNum(v));
        v = 0;
        while (v < 32 && s_szKeyDigits[v] != g_szOwnerRegkey[10 + k])
            v++;
        if (v == 32)
            return false;
        b = b.Shl(5).Add(BigNum(v));
    }
    a = ModPow(a, e, m);
    b = ModPow(b, e, m);
    if (a.LessThan(1))
        return false;
    return a.Add(BigNum(1)).Equal(b);
}

// 0x4301b0  "...\Blast.exe" to "...\Blast.ini" (cut at the first ".exe")
static bool IniPath(const char* cmd, char* out)
{
    if (cmd == NULL || out == NULL)
        return false;
    *out = 0;
    int n = StrFind(cmd, ".exe");
    if (n < 0)
        return false;
#ifndef BD_ORIGINAL
    if (n >= MAX_PATH)
        return false;   // WIN11: a path longer than the buffer
#endif
    strncpy(out, cmd, n);
    out[n - 4] = '.';
    out[n - 3] = 'i';
    out[n - 2] = 'n';
    out[n - 1] = 'i';
    out[n] = 0;
    return true;
}

// 0x430210  "[name]\n" and the next "\n[" (or the end of the text): start is the index
// just past the header, end the index of the next section, both from the start of the text.
static bool FindSection(const char* text, const char* name, int* start, int* end)
{
    char header[256];
    if (text == NULL || name == NULL)
        return false;
    sprintf(header, "[%s]\n", name);
    *start = StrFind(text, header);
    if (*start < 0)
        return false;
    int next = StrFind(text + *start, "\n[");
    if (next >= 0) {
        *end = *start + next;
        return true;
    }
    *end = (int)strlen(text);
    return true;
}

// 0x4302c0  the value of "key=" at the start of a line, up to the end of the line.
// QUIRK: the result says whether text is empty, not whether the value is.
static bool GetKey(const char* key, char* out, const char* text, int len)
{
    *out = 0;
    int i = StrFind(text, key);
    if (i >= 0 && i < len) {
        const char* p = text + i;
        char before = p[-(int)strlen(key) - 1];
        if (before == '\r' || before == '\n') {
            StrCopyUntil(p, out, '\n');
            return *text != 0;
        }
    }
    return false;
}

// 0x430330  "Saves\<name>", with ".sav" added unless it ends in it
static void SavePath(const char* name, char* out)
{
    sprintf(out, "Saves\\%s", name);
    int n = (int)strlen(out);
    if (!StrSame(out + n - 4, ".sav")) {
#ifdef BD_ORIGINAL
        sprintf(out, "%s.sav", out);    // QUIRK: prints into its own argument
#else
        strcat(out, ".sav");            // WIN11: same text without the overlap
#endif
    }
}

// 0x430380  asks for a name and saves; makes the Saves folder if needed
bool SaveGame(void)
{
#ifdef BD_ORIGINAL
    char name[20];      // QUIRK: the dialog copies up to 32 characters into it
#else
    char name[0x40];
#endif
    char path[260];
    if (!SaveGameDialog(name))
        return false;
    SavePath(name, path);
    HANDLE h = FileCreate(path);
    if (h == INVALID_HANDLE_VALUE) {
        MakeDirectory("Saves");
        h = FileCreate(path);
        if (h == INVALID_HANDLE_VALUE)
            return false;
    }
    FanWriteSave(h);        // FAN: the 2.1 format (WriteSave is the 2.04 one)
    FileClose(h);
    return true;
}

// 0x430420  asks for a saved game and loads it. No ".sav" is added here.
bool LoadGame(void)
{
#ifdef BD_ORIGINAL
    char name[20];
#else
    char name[0x40];
#endif
    char path[260];
    if (!LoadGameDialog(name))
        return false;
    sprintf(path, "Saves\\%s", name);
    HANDLE h = FileOpenRead(path);
    if (h == INVALID_HANDLE_VALUE)
        return false;
    // FAN: a 2.1 save holds everything; a 2.04 save loads as WIN11 made it (the bought stock
    // and the designs are not in it); anything else (such as the shipped Default.sav, from
    // 2.01) is refused with a message instead of crashing.
    if (FanReadSave(h)) {
        FileClose(h);
        return true;
    }
    if (!SaveFits(h)) {
        FileClose(h);
        ShowMessageModal("That saved game is from\nanother version of\nBlast Doors and can't\nbe loaded.");
        return false;
    }
    ReadSave(h);
    FileClose(h);
    ShowMessageModal("A 2.04 saved game:\nthe tanks' stock and\ndesigns were not saved\nin it.");
    return true;
}

// ---------------------------------------------------------------------------
// FAN: the 2.1 save format. 2.04 saved the tanks byte for byte, heap pointers included, and
// not what the pointers point to, so the bought stock was never saved and loading in a new
// session crashed. 2.1 writes a header, then the 2.04 layout (so the numbers stay where they
// were), then each tank's aim and loadout, then the eight designs.
//   "BD21SAVE" (8), version (4) = 1, size of the rest (4)
//   local tank (4), game settings (0x28), round (0x84)
//   tanks: 0x94 bytes each (the pointers are written as 0)
//   net players: 0x2e bytes each
//   per tank: Aim (0x19), Loadout (0x188)
//   designs 41-48: Weapon (0xdd) each
static const char s_szSaveMagic[8] = { 'B', 'D', '2', '1', 'S', 'A', 'V', 'E' };
enum { FAN_SAVE_VERSION = 1, FIRST_DESIGN = 41, NUM_DESIGNS = 8 };

static DWORD FanSaveBodySize(int tanks)
{
    return 4 + 0x28 + 0x84 + tanks * (0x94 + sizeof(NetPlayer) + sizeof(Aim) + sizeof(Loadout))
         + NUM_DESIGNS * sizeof(Weapon);
}

static void FanWriteSave(HANDLE h)
{
    DWORD version = FAN_SAVE_VERSION, size = FanSaveBodySize(g_nTanks);
    FileWrite(h, s_szSaveMagic, 8);
    FileWrite(h, &version, 4);
    FileWrite(h, &size, 4);
    FileWrite(h, &g_nLocalTank, 4);
    FileWrite(h, &g_nTanks, 0x28);
    FileWrite(h, &g_Round, 0x84);
    for (int i = 0; i < g_nTanks; i++) {
        BYTE copy[0x94];
        memcpy(copy, GetTank(i), 0x94);
        Tank* t = (Tank*)copy;
        *(void**)copy = NULL;
        t->aim = NULL;
        t->loadout = NULL;
        t->extra = NULL;
        FileWrite(h, copy, 0x94);
    }
    WriteNetPlayers(h);
    for (int i = 0; i < g_nTanks; i++) {
        Tank* t = GetTank(i);
        FileWrite(h, t->aim, sizeof(Aim));
        FileWrite(h, t->loadout, sizeof(Loadout));
    }
    for (int i = 0; i < NUM_DESIGNS; i++)
        FileWrite(h, g_pWeapon[FIRST_DESIGN + i], sizeof(Weapon));
}

// True if the file is a 2.1 save (and it was loaded); false leaves the file at its start.
static bool FanReadSave(HANDLE h)
{
    char magic[8];
    DWORD version = 0, size = 0;
    DWORD fileSize = GetFileSize(h, NULL);
    SetFilePointer(h, 0, NULL, FILE_BEGIN);
    if (FileRead(h, magic, 8) != 8 || memcmp(magic, s_szSaveMagic, 8) != 0
        || FileRead(h, &version, 4) != 4 || FileRead(h, &size, 4) != 4
        || version != FAN_SAVE_VERSION || size != fileSize - 16) {
        SetFilePointer(h, 0, NULL, FILE_BEGIN);
        return false;
    }
    // the tank count first, to check the size before anything is overwritten
    DWORD head[2];
    if (FileRead(h, head, 8) != 8 || head[1] < 1 || head[1] > 8
        || size != FanSaveBodySize((int)head[1])) {
        SetFilePointer(h, 0, NULL, FILE_BEGIN);
        return false;
    }
    SetFilePointer(h, 16, NULL, FILE_BEGIN);
    FileRead(h, &g_nLocalTank, 4);
    FileRead(h, &g_nTanks, 0x28);
    FileRead(h, &g_Round, 0x84);
    for (int i = 0; i < g_nTanks; i++) {
        Tank* t = GetTank(i);
        void* vt = *(void**)t;
        Aim* aim = t->aim;
        Loadout* loadout = t->loadout;
        void* extra = t->extra;
        FileRead(h, t, 0x94);
        *(void**)t = vt;
        t->aim = aim;
        t->loadout = loadout;
        t->extra = extra;
    }
    ReadNetPlayers(h);
    for (int i = 0; i < g_nTanks; i++) {
        Tank* t = GetTank(i);
        FileRead(h, t->aim, sizeof(Aim));
        FileRead(h, t->loadout, sizeof(Loadout));
    }
    for (int i = 0; i < NUM_DESIGNS; i++)
        FileRead(h, g_pWeapon[FIRST_DESIGN + i], sizeof(Weapon));
    return true;
}

// 0x4304a0  the local tank, the game settings, the round, each tank (vtable pointer
// included: 0x94 bytes in 2.04, where the tank grew by 4; 0x90 in 2.03, so the two versions'
// saves do not mix) and the players' store state
static void WriteSave(HANDLE h)
{
    FileWrite(h, &g_nLocalTank, 4);
    FileWrite(h, &g_nTanks, 0x28);
    FileWrite(h, &g_Round, 0x84);
    for (int i = 0; i < g_nTanks; i++)
        FileWrite(h, GetTank(i), 0x94);
    WriteNetPlayers(h);
}

#ifndef BD_ORIGINAL
// WIN11: not in the original. True when the file's size is what WriteSave makes for the tank
// count it holds (4 + 0x28 + 0x84 + count * (0x94 + 0x2e) bytes); leaves the file at its start.
static bool SaveFits(HANDLE h)
{
    DWORD head[2], got = 0;
    DWORD size = GetFileSize(h, NULL);
    bool ok = ReadFile(h, head, sizeof head, &got, NULL) && got == sizeof head;
    SetFilePointer(h, 0, NULL, FILE_BEGIN);
    if (!ok || head[1] < 1 || head[1] > 8)
        return false;
    return size == 4 + 0x28 + 0x84 + head[1] * (0x94 + sizeof(NetPlayer));
}
#endif

// 0x430520
// QUIRK: reads the vtable pointer and the aim, loadout and extra pointers back over the live
// ones, so the bought stock is not in the save at all (the loadout pointer is). That works
// only if the heap hands out the same addresses as in the session that saved (likely on Win9x).
// QUIRK: the shipped Saves/Default.sav was written by 2.01 (0x90-byte tanks, the 2.01 Tank
// vtable 0x44c398): 2.04 reads it 4 bytes out of step per tank and puts an unmapped vtable
// address into the tanks. Loading it crashes the original 2.04 (tested with a windowed copy:
// access violation right after Load). WIN11: LoadGame refuses it (SaveFits).
// WIN11: the live vtable and pointers are kept (the heap is randomised on Windows 11, and a
// save of the original exe holds the original's vtable address).
static void ReadSave(HANDLE h)
{
    FileRead(h, &g_nLocalTank, 4);
    FileRead(h, &g_nTanks, 0x28);
    FileRead(h, &g_Round, 0x84);
    for (int i = 0; i < g_nTanks; i++) {
        Object* o = GetObject(i);
#ifdef BD_ORIGINAL
        FileRead(h, o, 0x94);
#else
        Tank* t = (Tank*)o;
        void* vt = *(void**)o;
        Aim* aim = t->aim;
        Loadout* loadout = t->loadout;
        void* extra = t->extra;
        FileRead(h, o, 0x94);
        *(void**)o = vt;
        t->aim = aim;
        t->loadout = loadout;
        t->extra = extra;
#endif
    }
    ReadNetPlayers(h);
}

// 0x4305a0  every player starts on page 0, nothing selected, tilt 45
void InitNetPlayers(void)
{
    memset(&g_NetPlayers[0], 0, sizeof(NetPlayer));
    g_NetPlayers[0].tilt = 45;
    g_NetPlayers[0].weapon = -1;
    g_NetPlayers[0].supply = -1;
    g_NetPlayers[0].upgrade = -1;
    for (int i = 1; i < 8; i++)
        g_NetPlayers[i] = g_NetPlayers[0];
}

#define SETBIT(a, i)  ((a)[(i) / 8] |= (BYTE)(1 << ((i) % 8)))
#define GETBIT(a, i)  (((a)[(i) / 8] & (1 << ((i) % 8))) != 0)

// 0x4305f0  hot seat: the store's page, selections and hidden items follow the player.
// Stores the outgoing player's, restores tank's, and shows "Waiting for <name>".
void SwitchStorePlayer(Container*, int tank)
{
    char msg[256];
    Tank* t;
    if (g_Round.type != 1 || (t = GetTank(tank)) == NULL || !(t->flags & TANK_HUMAN))
        return;
    if (tank != g_nLocalTank) {
        NetPlayer* p = &g_NetPlayers[g_nLocalTank];
        p->page = TabSelect(-1);
        p->weapon = WeaponSelect(-1);
        p->supply = SupplySelect(-1);
        p->upgrade = UpgradeSelect(-1);
        p->allWeapons = g_bAllWeapons;
        p->allSupplies = g_bAllSupplies;
        p->allUpgrades = g_bAllUpgrades;
        memset(p->hideWeapon, 0, sizeof(p->hideWeapon) + sizeof(p->hideSupply) + sizeof(p->hideUpgrade));
        for (int i = 0; i < NUM_WEAPONS; i++)
            if (g_bHideWeapon[i])
                SETBIT(p->hideWeapon, i);
        for (int i = 0; i < NUM_SUPPLIES; i++)
            if (g_bHideSupply[i])
                SETBIT(p->hideSupply, i);
        for (int i = 0; i < NUM_UPGRADES; i++)
            if (g_bHideUpgrade[i])
                SETBIT(p->hideUpgrade, i);
    }
    NetPlayer* p = &g_NetPlayers[tank];
    TabSelect(p->page);
    WeaponSelect(p->weapon);
    SupplySelect(p->supply);
    UpgradeSelect(p->upgrade);
    g_bAllWeapons = p->allWeapons;
    g_bAllSupplies = p->allSupplies;
    g_bAllUpgrades = p->allUpgrades;
    for (int i = 0; i < NUM_WEAPONS; i++)
        g_bHideWeapon[i] = GETBIT(p->hideWeapon, i);
    for (int i = 0; i < NUM_SUPPLIES; i++)
        g_bHideSupply[i] = GETBIT(p->hideSupply, i);
    for (int i = 0; i < NUM_UPGRADES; i++)
        g_bHideUpgrade[i] = GETBIT(p->hideUpgrade, i);
    g_nLocalTank = tank;
    g_nBattleDirty |= 0x3ff;
    sprintf(msg, "Waiting for %s\n%s", t->name, RandomQuipLine());
    ShowMessageModal(msg);
}

// 0x4308e0  hot seat: the battle view's angle and tilt follow the player
void SwitchBattlePlayer(Container*, int tank)
{
    char msg[256];
    if (g_Round.type != 1)
        return;
    Tank* t = GetTank(tank);
    if (t == NULL || !(t->flags & TANK_HUMAN))
        return;
    if (tank != g_nLocalTank) {
        g_NetPlayers[g_nLocalTank].viewAngle = g_nViewAngle;
        g_NetPlayers[g_nLocalTank].tilt = g_nTilt;
    }
    SetViewAngle(g_NetPlayers[tank].viewAngle);
    SetTilt(g_NetPlayers[tank].tilt);
    g_nBattleDirty |= 0x3ff;
    g_nLocalTank = tank;
    sprintf(msg, "Waiting for %s\n%s", t->name, RandomQuipLine());
    ShowMessageModal(msg);
}

// 0x4309c0  the first g_nTanks players' store state
static void WriteNetPlayers(HANDLE h)
{
    FileWrite(h, g_NetPlayers, g_nTanks * sizeof(NetPlayer));
}

// 0x4309f0
static void ReadNetPlayers(HANDLE h)
{
    FileRead(h, g_NetPlayers, g_nTanks * sizeof(NetPlayer));
}

// 0x43c770  keys typed in the store; Enter tries them as a cheat code
void CheatKey(char c)
{
    if (c == '\r') {
        CheckCheatCode(s_szCheat);
        s_nCheat = 0;
        s_szCheat[0] = 0;
        return;
    }
    if (c == '\b' && s_nCheat > 0) {
        s_szCheat[--s_nCheat] = 0;
        return;
    }
    // 2.03: a Backspace with nothing typed is stored as a character (2.01 ignored it)
    if (s_nCheat < 0x4f) {
        s_szCheat[s_nCheat] = c;
        s_szCheat[++s_nCheat] = 0;
    }
}

// 0x43c7d0  the developers' cheat codes (typed in the store or as chat; not in a network
// game). Case is ignored except for laser666 and laser999.
void CheckCheatCode(char* s)
{
    Tank* t = GetTank(g_nLocalTank);
    if (g_bNetGame)
        return;
    if (StrSameNoCase(s, "prestige0")) {            // +100 prestige, and the stock that buys
        t->prestige += 100;
        LoadTankLoadout(g_nLocalTank);
        return;
    }
    if (StrSameNoCase(s, "auto4444")) {             // every tank plays itself
        for (int i = 0; i < g_nTanks; i++)
            GetTank(i)->flags &= ~TANK_HUMAN;
        return;
    }
    if (StrSameNoCase(s, "jump8888")) {             // bounce edges, only jumpers, unlimited
        g_Round.mapStyle = 3;
        for (int i = 0; i < g_nTanks; i++) {
            Tank* u = GetTank(i);
            for (int w = 0; w < NUM_STOCK; w++)
                u->loadout->weapons[w] = (g_pWeapon[w]->type == WT_JUMPER) ? -1 : 0;
        }
        return;
    }
    if (StrSameNoCase(s, "killme99")) {
        NetSendKill(g_nLocalTank);
        EndTurn();
        g_nBattleDirty |= 0x10;                     // the turn bar
        return;
    }
    if (StrSameNoCase(s, "shot1111")) {
        DebugDumpShots();
        return;
    }
    if (StrSameNoCase(s, "oneman22")) {             // only this tank's turns from now on
        g_Turns.Reset();
        if (g_Turns.count < TURN_SLOTS)
            g_Turns.slot[g_Turns.count++] = g_nLocalTank;
        return;
    }
    if (StrSameNoCase(s, "laser911")) {             // devices 6, 7 and 8 for every tank
        for (int i = 0; i < g_nTanks; i++) {
            Loadout* l = GetTank(i)->loadout;
            l->upgrades[7] = 1;
            l->upgrades[8] = 1;
            l->upgrades[6] = 1;
        }
        return;
    }
    if (StrSameNoCase(s, "laser333")) {
        for (int i = 0; i < g_nTanks; i++)
            GetTank(i)->loadout->upgrades[7] = 1;
        return;
    }
    if (strcmp(s, "laser666") == 0) {
        for (int i = 0; i < g_nTanks; i++)
            GetTank(i)->loadout->upgrades[6] = 1;
        return;
    }
    if (strcmp(s, "laser999") == 0) {
        for (int i = 0; i < g_nTanks; i++)
            GetTank(i)->loadout->upgrades[8] = 1;
        return;
    }
    if (StrSameNoCase(s, "sbullock")) {             // fast shots and a short fuse, or back
        // 2.04: typed again it also puts the game speed back to 1 (2.03 left it at 10)
        if (g_dwTurnTime == 0x200) {
            g_dwTurnTime = 0xc000;
            g_nGameSpeed = 1;
            return;
        }
        g_dwTurnTime = 0x200;
        g_nGameSpeed = 10;
        return;
    }
    Loadout* l = t->loadout;
    if (StrSameNoCase(s, "Comodore")) {             // coolant 200
        l->SetCap(2, 200);
        l->SetMax(2, 200);
        l->SetCur(2, 200);
        return;
    }
    // QUIRK: the one code without a return; "setrad..." then goes on through the rest.
    if (StrStartsNoCase(s, "setrad"))
        sscanf(s + 6, "%d", &g_nRadLimit);
    if (StrSameNoCase(s, "Hercules")) { l->supplies[7] = 100; return; }
    if (StrSameNoCase(s, "Superman")) { l->weapons[39] = 100; return; }
    if (StrSameNoCase(s, "Oddyseus")) { l->weapons[17] = 100; return; }
    if (StrSameNoCase(s, "Gilligan")) { l->weapons[7] = 100; return; }
    if (StrSameNoCase(s, "XenaZone")) { l->weapons[27] = 100; return; }
    if (StrSameNoCase(s, "Poseidon")) { l->weapons[14] = 100; return; }
    if (StrSameNoCase(s, "Tripper4")) { l->weapons[33] = 100; return; }
    if (StrSameNoCase(s, "ZeusHera")) {             // devices 6-8 for this tank
        l->upgrades[8] = 1;
        l->upgrades[7] = 1;
        l->upgrades[6] = 1;
        return;
    }
    if (StrSameNoCase(s, "peekaboo")) {             // six more device slots and six devices
        l->SetCap(5, l->cap[5] + 6);
        l->upgrades[25] = 1;
        l->upgrades[26] = 1;
        l->upgrades[27] = 1;
        l->upgrades[4] = 1;
        l->upgrades[2] = 1;
        l->upgrades[0] = 1;
        return;
    }
    if (StrSameNoCase(s, "Doomsday"))
        l->upgrades[34] = 1;
}

// 0x43cda0  shot1111: the flying shots to shotfile.txt
// QUIRK: "Edge" tests the address of Cell::IsOutside (0x43ced0) instead of calling it, so
// it always says True. QUIRK: fopen is not checked.
static void DebugDumpShots(void)
{
    FILE* f = fopen("shotfile.txt", "w");
    for (int i = 0; i < NUM_SHOTS; i++) {
        Shot* sh = g_pShot[i];
        if (sh == NULL || sh->state == 3)
            continue;
        Tank* t = GetTank(sh->owner);
        fprintf(f, "\n%s %d %s %d\n", g_pWeapon[sh->weapon]->name, sh->color, t->name, sh->state);
        fprintf(f, "XYZ: %d %d %d\n", sh->pos.x, sh->pos.y, sh->pos.z);
        fprintf(f, "DXYZ: %d %d %d\n", sh->vel.x, sh->vel.y, sh->vel.z);
        int cx = sh->pos.x / CELL_UNITS, cy = sh->pos.y / CELL_UNITS;
        fprintf(f, "MXYZ: %d %d %d", cx, cy, g_Map[cx][cy].height);
        fprintf(f, "Edge: %s", "True");
    }
    fclose(f);
}
