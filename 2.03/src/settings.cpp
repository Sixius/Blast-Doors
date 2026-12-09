// settings.cpp - Blast.ini, the registration key, saved games, hot-seat player switching and
// the cheat codes (original module 0x439d90-0x43b4ef).

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "blast.h"
#include "widget.h"
#include "sound.h"

char    g_szOwnerName[0x80];                    // 0x49dee8
char    g_szOwnerCallsign[sizeof(g_szOwnerCallsign)];   // 0x49df68
char    g_szBlastNet[sizeof(g_szBlastNet)];     // 0x49df80
char    g_szOwnerRegkey[0x80];                  // 0x49df90
char    g_szOwnerAddr1[0x80];                   // 0x49e010
char    g_szOwnerAddr2[0x80];                   // 0x49e090
#ifdef BD_ORIGINAL
// QUIRK: LoadSettings copies 20 bytes of computer name into the 16-byte Home, so the last 4
// land on the start of the ini path. The two are kept together here to do the same.
static struct { char home[0x10]; char ini[0x100]; } s_Paths;   // 0x49e110
#define g_szHomeBuf s_Paths.home
#define g_szIniBuf  s_Paths.ini
#else
static char g_szHomeBuf[0x14];                  // WIN11: room for the 20 bytes copied in
static char g_szIniBuf[MAX_PATH];
#endif
char*   g_szHome = g_szHomeBuf;                 // 0x49e110  the computer the settings belong to
char*   g_szIniPath = g_szIniBuf;               // 0x49e120  Blast.ini beside the exe
NetPlayer g_NetPlayers[8];                      // 0x49e220  each player's store and view
static char s_szCheat[0x50];                    // 0x49e390  keys typed in the store
static int  s_nCheat;                           // 0x49e3e0

static const char* s_pszDefaultBlastNet = "www.FFIends.com";   // 0x455ed8
static const char* s_pszOwnerName     = "OwnerName=";          // 0x455ee0
static const char* s_pszOwnerAddr1    = "OwnerAddr1=";         // 0x455ee4
static const char* s_pszOwnerAddr2    = "OwnerAddr2=";         // 0x455ee8
static const char* s_pszOwnerRegkey   = "OwnerRegkey=";        // 0x455eec
static const char* s_pszOwnerCallsign = "OwnerCallsign=";      // 0x455ef0
static const char* s_pszHome          = "Home=";               // 0x455ef4
static const char* s_pszSoundLevel    = "SoundLevel=";         // 0x455ef8
static const char* s_pszVoiceLevel    = "VoiceLevel=";         // 0x455efc
static const char* s_pszMusicLevel    = "MusicLevel=";         // 0x455f00
static const char* s_pszBlastNet      = "BlastNet=";           // 0x455f04
static const char  s_szKeyDigits[]    = "ABCDEFGHJKLMNPQRSTUVWXYZ23456789";   // 0x455f08

static bool IniPath(const char* cmd, char* out);
static bool FindSection(const char* text, const char* name, int* start, int* end);
static bool GetKey(const char* key, char* out, const char* text, int len);
static void WriteSave(HANDLE h);
static void ReadSave(HANDLE h);
static void WriteNetPlayers(HANDLE h);
static void ReadNetPlayers(HANDLE h);
static void DebugDumpShots(void);

// 0x439d90  defaults, then the [Blast] section of the ini.
// The shipped 2.01 Blast.ini is empty, so Home stays empty and SaveSettings never writes.
void LoadSettings(void)
{
    char computer[20];
    char value[256];
    int start, end;

    g_szOwnerName[0] = 0;
    strcpy(g_szOwnerCallsign, "Player");
    g_szOwnerAddr1[0] = 0;
    g_szOwnerAddr2[0] = 0;
    g_szOwnerRegkey[0] = 0;
    g_szHome[0] = 0;
    DWORD n = sizeof(computer);
    GetComputerNameA(computer, &n);
    strcpy(g_szBlastNet, s_pszDefaultBlastNet);
    g_nMusicLevel = 100;
    g_nVoiceLevel = 100;
    g_nSoundLevel = 100;
    // QUIRK: +1 skips the quote around the exe path; an unquoted command line loses its
    // first character, and "BLAST.EXE" in capitals is not found (no settings then).
    IniPath(GetCommandLineA() + 1, g_szIniPath);
    char* text = LoadTextFile(g_szIniPath);
    if (text == NULL || *text == 0)
        return;     // QUIRK: the text is not freed
    if (FindSection(text, "Blast", &start, &end)) {
        GetKey(s_pszOwnerName, g_szOwnerName, text + start, end);
        GetKey(s_pszOwnerAddr1, g_szOwnerAddr1, text + start, end);
        GetKey(s_pszOwnerAddr2, g_szOwnerAddr2, text + start, end);
        GetKey(s_pszOwnerRegkey, g_szOwnerRegkey, text + start, end);
        GetKey(s_pszOwnerCallsign, g_szOwnerCallsign, text + start, end);
        GetKey(s_pszHome, g_szHome, text + start, end);
        GetKey(s_pszBlastNet, g_szBlastNet, text + start, end);
        if (GetKey(s_pszSoundLevel, value, text + start, end))
            sscanf(value, "%d", &g_nSoundLevel);
        if (GetKey(s_pszVoiceLevel, value, text + start, end))
            sscanf(value, "%d", &g_nVoiceLevel);
        if (GetKey(s_pszMusicLevel, value, text + start, end))
            sscanf(value, "%d", &g_nMusicLevel);
        if (g_szHome[0] == 0)
            memcpy(g_szHome, computer, 20);
        // Another computer's settings: its callsign is not used.
        if (g_szOwnerCallsign[0] == 0 || !StrSame(g_szHome, computer))
            memcpy(g_szOwnerCallsign, computer, 20);
    }
    free(text);
}

// 0x43a070  writes the ini, only on the computer it belongs to
void SaveSettings(void)
{
    char computer[20];
    DWORD n = sizeof(computer);
    GetComputerNameA(computer, &n);
    if (!StrSame(g_szHome, computer))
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
    // QUIRK: the key names already end in '=', so these two are written "Home==..." and
    // "BlastNet==...", and read back with the extra '=' at the front of the value.
    if (g_szHome[0] != 0)          FilePrintf(h, "%s=%s\r\n", s_pszHome, g_szHome);
    if (g_szBlastNet[0] != 0)      FilePrintf(h, "%s=%s\r\n", s_pszBlastNet, g_szBlastNet);
    // QUIRK: a level of 100 (the default) is never written.
    if (g_nSoundLevel >= 0 && g_nSoundLevel < 100) FilePrintf(h, "%s%d\r\n", s_pszSoundLevel, g_nSoundLevel);
    if (g_nVoiceLevel >= 0 && g_nVoiceLevel < 100) FilePrintf(h, "%s%d\r\n", s_pszVoiceLevel, g_nVoiceLevel);
    if (g_nMusicLevel >= 0 && g_nMusicLevel < 100) FilePrintf(h, "%s%d\r\n", s_pszMusicLevel, g_nMusicLevel);
    FileClose(h);
}

// 0x43a240  the registration key: 20 characters, two groups of eight base-32 digits (at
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

// 0x43a510  "...\Blast.exe" to "...\Blast.ini" (cut at the first ".exe")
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

// 0x43a570  "[name]\n" and the next "\n[" (or the end of the text): start is the index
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

// 0x43a620  the value of "key=" at the start of a line, up to the end of the line.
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

// 0x43a690  "Saves\<name>", with ".sav" added unless it ends in it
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

// 0x43a6e0  asks for a name and saves; makes the Saves folder if needed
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

// 0x43a780  asks for a saved game and loads it. No ".sav" is added here.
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

// 0x43a800  the local tank, the game settings, the round, each tank (vtable pointer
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

// 0x43a880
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

// 0x43a900  every player starts on page 0, nothing selected, tilt 45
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

// 0x43a950  hot seat: the store's page, selections and hidden items follow the player.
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

// 0x43ac40  hot seat: the battle view's angle and tilt follow the player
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

// 0x43ad20  the first g_nTanks players' store state
static void WriteNetPlayers(HANDLE h)
{
    FileWrite(h, g_NetPlayers, g_nTanks * sizeof(NetPlayer));
}

// 0x43ad50
static void ReadNetPlayers(HANDLE h)
{
    FileRead(h, g_NetPlayers, g_nTanks * sizeof(NetPlayer));
}

// 0x43ad80  keys typed in the store; Enter tries them as a cheat code
void CheatKey(char c)
{
    if (c == '\r') {
        CheckCheatCode(s_szCheat);
        s_nCheat = 0;
        s_szCheat[0] = 0;
        return;
    }
    if (c == '\b') {
        if (s_nCheat > 0)
            s_szCheat[--s_nCheat] = 0;
    } else if (s_nCheat < 0x4f) {
        s_szCheat[s_nCheat] = c;
        s_szCheat[++s_nCheat] = 0;
    }
}

// 0x43ade0  the developers' cheat codes (typed in the store or as chat; not in a network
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

// 0x43b3b0  shot1111: the flying shots to shotfile.txt
// QUIRK: "Edge" tests the address of Cell::IsOutside (0x43b4e0) instead of calling it, so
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
