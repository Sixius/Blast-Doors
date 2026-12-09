// settings.cpp - Blast.ini, the registration key, saved games, hot-seat player switching and
// the cheat codes. In 2.03 this is two blocks: 0x42f960-0x43091f (between title and net) and
// the cheat codes 0x43c580-0x43ccdf (after the battle, before blast.cpp), as in 2.01's order.

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "blast.h"
#include "widget.h"
#include "sound.h"

char    g_szOwnerName[0x80];                    // 0x49fd58
bool    g_bSharedCopy;                          // 0x49fdd8  (2.03) started by a path beginning
                                                //   with '/' or '\' (a network share): the
                                                //   callsign is the computer's name, no saving
char    g_szOwnerCallsign[sizeof(g_szOwnerCallsign)];   // 0x49fde0
char    g_szBlastNet[sizeof(g_szBlastNet)];     // 0x49fdf8
char    g_szOwnerRegkey[0x80];                  // 0x49fe08
char    g_szOwnerAddr1[0x80];                   // 0x49fe88
char    g_szOwnerAddr2[0x80];                   // 0x49ff08
#ifdef BD_ORIGINAL
static char g_szIniBuf[0x100];
#else
static char g_szIniBuf[MAX_PATH];
#endif
char*   g_szIniPath = g_szIniBuf;               // 0x49ff88  Blast.ini beside the exe (an array in the original)
NetPlayer g_NetPlayers[8];                      // 0x4a0088  each player's store and view
static char s_szCheat[0x50];                    // 0x4a0978  keys typed in the store
static int  s_nCheat;                           // 0x4a09c8

// 2.03: "Home=" (0x457114) is still in the table but nothing reads or writes it
static const char* s_pszDefaultBlastNet = "www.FFIends.com";   // 0x4570f8
static const char* s_pszOwnerName     = "OwnerName=";          // 0x457100
static const char* s_pszOwnerAddr1    = "OwnerAddr1=";         // 0x457104
static const char* s_pszOwnerAddr2    = "OwnerAddr2=";         // 0x457108
static const char* s_pszOwnerRegkey   = "OwnerRegkey=";        // 0x45710c
static const char* s_pszOwnerCallsign = "OwnerCallsign=";      // 0x457110
static const char* s_pszSoundLevel    = "SoundLevel=";         // 0x457118
static const char* s_pszVoiceLevel    = "VoiceLevel=";         // 0x45711c
static const char* s_pszMusicLevel    = "MusicLevel=";         // 0x457120
static const char* s_pszBlastNet      = "BlastNet=";           // 0x457124
static const char  s_szKeyDigits[]    = "ABCDEFGHJKLMNPQRSTUVWXYZ23456789";   // 0x457128

static bool IniPath(const char* cmd, char* out);
static bool FindSection(const char* text, const char* name, int* start, int* end);
static bool GetKey(const char* key, char* out, const char* text, int len);
static void WriteSave(HANDLE h);
static void ReadSave(HANDLE h);
static void WriteNetPlayers(HANDLE h);
static void ReadNetPlayers(HANDLE h);
static void DebugDumpShots(void);

// 0x42f960  defaults, then the [Blast] section of the ini. Rewritten in 2.03: no Home key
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
    IniPath(cmd + 1, g_szIniPath);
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

// 0x42fc50  writes the ini, unless started from a share. 2.03: always (2.01 only on the
// computer named by Home, which its own empty Blast.ini never set, so it never wrote);
// BlastNet only when it is not the default (compared ignoring case), with one '='.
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
    // QUIRK: an empty server name differs from the default, so "BlastNet=" is written.
    if (!StrSameNoCase(g_szBlastNet, s_pszDefaultBlastNet))
        FilePrintf(h, "%s%s\r\n", s_pszBlastNet, g_szBlastNet);
    // QUIRK: a level of 100 (the default) is never written.
    if (g_nSoundLevel >= 0 && g_nSoundLevel < 100) FilePrintf(h, "%s%d\r\n", s_pszSoundLevel, g_nSoundLevel);
    if (g_nVoiceLevel >= 0 && g_nVoiceLevel < 100) FilePrintf(h, "%s%d\r\n", s_pszVoiceLevel, g_nVoiceLevel);
    if (g_nMusicLevel >= 0 && g_nMusicLevel < 100) FilePrintf(h, "%s%d\r\n", s_pszMusicLevel, g_nMusicLevel);
    FileClose(h);
}

// 0x42fde0  the registration key: 20 characters, two groups of eight base-32 digits (at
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

// 0x4300b0  "...\Blast.exe" to "...\Blast.ini" (cut at the first ".exe")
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

// 0x430110  "[name]\n" and the next "\n[" (or the end of the text): start is the index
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

// 0x4301c0  the value of "key=" at the start of a line, up to the end of the line.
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

// 0x430230  "Saves\<name>", with ".sav" added unless it ends in it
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

// 0x430280  asks for a name and saves; makes the Saves folder if needed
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
    WriteSave(h);
    FileClose(h);
    return true;
}

// 0x430320  asks for a saved game and loads it. No ".sav" is added here.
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
    ReadSave(h);
    FileClose(h);
    return true;
}

// 0x4303a0  the local tank, the game settings, the round, each tank (vtable pointer
// included, 0x90 bytes) and the players' store state
static void WriteSave(HANDLE h)
{
    FileWrite(h, &g_nLocalTank, 4);
    FileWrite(h, &g_nTanks, 0x28);
    FileWrite(h, &g_Round, 0x84);
    for (int i = 0; i < g_nTanks; i++)
        FileWrite(h, GetTank(i), 0x90);
    WriteNetPlayers(h);
}

// 0x430420
// QUIRK: reads the vtable pointer back over the live one: harmless only because the exe is
// the same one that wrote it. WIN11: kept, since this build writes its own saves too.
static void ReadSave(HANDLE h)
{
    FileRead(h, &g_nLocalTank, 4);
    FileRead(h, &g_nTanks, 0x28);
    FileRead(h, &g_Round, 0x84);
    for (int i = 0; i < g_nTanks; i++) {
        Object* o = GetObject(i);
#ifdef BD_ORIGINAL
        FileRead(h, o, 0x90);
#else
        void* vt = *(void**)o;          // WIN11: saves from the original exe hold its vtable
        FileRead(h, o, 0x90);           // address, which is wrong for this build
        *(void**)o = vt;
#endif
    }
    ReadNetPlayers(h);
}

// 0x4304a0  every player starts on page 0, nothing selected, tilt 45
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

// 0x4304f0  hot seat: the store's page, selections and hidden items follow the player.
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

// 0x4307e0  hot seat: the battle view's angle and tilt follow the player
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

// 0x4308c0  the first g_nTanks players' store state
static void WriteNetPlayers(HANDLE h)
{
    FileWrite(h, g_NetPlayers, g_nTanks * sizeof(NetPlayer));
}

// 0x4308f0
static void ReadNetPlayers(HANDLE h)
{
    FileRead(h, g_NetPlayers, g_nTanks * sizeof(NetPlayer));
}

// 0x43c580  keys typed in the store; Enter tries them as a cheat code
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

// 0x43c5e0  the developers' cheat codes (typed in the store or as chat; not in a network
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
    if (StrSameNoCase(s, "sbullock")) {             // fast shots and a short (or normal) fuse
        g_nGameSpeed = 10;
        g_dwTurnTime = (g_dwTurnTime != 0x200) ? 0x200 : 0xc000;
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

// 0x43cbb0  shot1111: the flying shots to shotfile.txt
// QUIRK: "Edge" tests the address of Cell::IsOutside (0x43cce0) instead of calling it, so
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
