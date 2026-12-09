// round.cpp - game and round flow (original 0x412c60-0x4132df, the end of the module that
// starts with the objects at 0x40ff20; see objects.cpp and world.cpp).
//
// NewGame resets the game; StartRound builds the next round's map and puts the tanks on it. The
// first round also shuffles the tank colours and names the computer players.
//
// 2.04 split 2.03's StartRound in two: the per-round resets (dead count, Peace streak, radiation,
// game speed, turn timer, view) moved to ResetRoundState, which runs when the store opens. The
// first round goes through StartNewRound (both); after a battle the results screen runs
// StartRound, and the resets follow when the player moves on to the store.

#include <stdio.h>
#include <string.h>
#include <new>
#include "blast.h"
#include "dplay.h"

static BOOL FAR PASCAL NameNetPlayer(DPID id, DWORD type, LPCDPNAME name, DWORD flags, LPVOID ctx);

// The DirectPlay slot (0-7) of a player id, -1 if none (inlined in three places).
static int SlotOfPlayer(DWORD id)
{
    for (int i = 0; i < 8; i++)
        if ((DWORD)g_Round.slotId[i] == id)
            return i;
    return -1;
}

// 0x412c60
void NewGame(void)
{
    g_nLocalTank = 0;
    ClearObjects();
    ResetNames();
    g_Turns.Reset();
    g_nHumans = 0;
    // FAN: 600, the setting's own default (as in 1.1b); 2.01-2.04 put it back to 300 here
    g_nRadLimit = g_Fan.originalRules ? 300 : 600;
    g_nGravity = 10;
    g_Round.type = 0;
    g_Round.localSlot = 0;
    g_Round.dead = 0;
    g_Round.streak = 0;
    g_Round.radiation = 0;
    g_Round.round = 0;
    g_Round.mapStyle = 0;
    g_Round.startTime = 0;
    g_Round.localId = -1;
    for (int i = 0; i < 8; i++) {
        g_Round.control[i] = 1;
        g_Round.slotId[i] = -1;
        g_Round._40[i] = -1;
    }
}

// 0x412d00  NEW in 2.04: the first round (from the entry screen): StartRound, then the resets
void StartNewRound(void)
{
    StartRound();
    ResetRoundState();
}

// 0x412d10  NEW in 2.04: the per-round resets 2.03 did inside StartRound
void ResetRoundState(void)
{
    g_Round.dead = 0;
    g_Round.streak = 0;
    g_Round.radiation = 0;
    g_bNewRound = true;
    g_nPhase = 0;
    g_nGameSpeed = 1;
    g_dwTurnTime = 0xc000;
    SetViewAngle(0);
    SetTilt(45);
}

// 0x412d60  the next round's map and tanks (without the resets, see ResetRoundState)
void StartRound(void)
{
    if (g_bHost)
        g_Round.round++;
    Trace("+++Final Round=[%d]+++", g_Round.round);
    g_Turns.Reset();
    ClearShots();
    ClearBlastLog();
    if (!g_bNetGame)
        g_Round.startTime = timeGetTime();
    ClearObjects();
    CreateMap();
    if (g_Round.round == 1)
        FirstRound();
    PlaceTanks();
    ReadyForRound();
}

// 0x412dd0  the same resets for a player joining a round in progress (from the network)
void JoinRound(void)
{
    g_nGameSpeed = 1;
    g_dwTurnTime = 0xc000;
    g_nPhase = 0;
    SetViewAngle(0);
    SetTilt(45);
    ClearObjects();
}

// 0x412e10  colours, names, money and stock for the whole game
void FirstRound(void)
{
    Trace("***Prep One=%d***", g_Round.type);
    g_nLocalTank = 0;
    if (g_bNetGame)
        g_nLocalTank = SlotOfPlayer(g_idLocalPlayer);
    for (int i = 0; i < g_nTanks; i++)
        GetTank(i)->color = i;
    if (!g_bNetGame) {
        if (g_Round.type == 1) {
            g_nHumans = 0;
            for (int i = 0; i < g_nTanks; i++) {
                Tank* t = GetTank(i);
                if (t != NULL && (t->flags & TANK_HUMAN))
                    g_nHumans++;
            }
        } else {
            Tank* t = GetTank(g_nLocalTank);
            strncpy(t->name, g_szOwnerCallsign, sizeof t->name);
            t->flags |= TANK_HUMAN;
        }
    } else {
        g_lpDP->EnumPlayers(&g_guidApp, NameNetPlayer, NULL, 0);
        g_nLocalTank = SlotOfPlayer(g_idLocalPlayer);
    }
    for (int i = 0; i < g_nTanks; i++) {
        Tank* t = GetTank(i);
        new (t->loadout) Loadout;           // the constructor again: back to nothing
        t->cash = g_nStartCash;
        if (i > 0) {                        // shuffle the colours
            Tank* o = GetTank((bd_rand() & 0x7fffffff) % i);
            int c = o->color;
            o->color = t->color;
            t->color = c;
        }
        t->prestige = 0;
        t->loadout->weapons[49] = -1;       // Truce Sparklers without end
        if (!(t->flags & TANK_HUMAN))
            strncpy(t->name, g_szAiNames[i], sizeof t->name);
    }
}

// 0x412fe0  each tank on a random cell inside the arena, away from the edge and the others
void PlaceTanks(void)
{
    bd_srand(g_Round.startTime + g_Round.round);
    for (int i = 0; i < g_nTanks; i++)
        GetTank(i)->PlaceAtCell(0, 0);
    for (int i = 0; i < g_nTanks; i++) {
        Tank* t = GetTank(i);
        int x, y;
        do {
            do {
                x = (bd_rand() & 0x7fffffff) % 0x7c + 2;
                y = (bd_rand() & 0x7fffffff) % 0x7c + 2;
            } while (g_Map[x][y].outside || g_Map[x - 1][y].outside || g_Map[x][y - 1].outside ||
                     g_Map[x + 1][y].outside || g_Map[x][y + 1].outside);
        } while (ObjectAtCell(x, y) != NULL);
        t->PlaceAtCell(x, y);
        g_Map[x][y].type = CT_LAND;
    }
}

// 0x413100
void ResetNames(void)
{
    char s[20];
    for (int i = 0; i < 8; i++) {
        Tank* t = GetTank(i);
        sprintf(s, "Player %d", i);
        strncpy(t->name, s, sizeof t->name);
        t->flags = 0;
    }
    g_nHumans = 0;
}

// 0x413160  scores cleared; the computer players shop and get ready
void ReadyForRound(void)
{
    Trace("resetTankValues");
    for (int i = 0; i < g_nTanks; i++) {
        Tank* t = GetTank(i);
        t->damage = 0;
        t->kills = 0;
        t->flags = (t->flags & ~0x7fc) | TANK_ALIVE;
        strncpy(t->quip, "", sizeof t->quip);
        t->quipState = QUIP_NONE;
        if (!(t->flags & TANK_HUMAN)) {
            if ((int)(bd_rand() & 3) < g_nBrains)
                ShopRandom(t);
            else
                ShopBalanced(t);
            ReadyTank(t);
        }
    }
}

// 0x413200  repaired, power to match its structure, barrel at 45 degrees, a weapon picked
void ReadyTank(Tank* t)
{
    t->ApplyUpgradeFlags();
    t->loadout->Repair();
    t->aim->SetPower((t->loadout->Stat(0) + 1) * 90 / (t->loadout->cap[0] + 1), 45);
    t->aim->tilt = 45;
    AiPickWeapon(t);
}

// 0x413270  EnumPlayers callback: a network player's name onto their tank
static BOOL FAR PASCAL NameNetPlayer(DPID id, DWORD type, LPCDPNAME name, DWORD, LPVOID)
{
    if (type != DPPLAYERTYPE_PLAYER)
        return FALSE;
    int slot = SlotOfPlayer(id);
    Tank* t = GetTank(slot);
    if (t != NULL) {
        strncpy(t->name, name->lpszShortNameA, sizeof t->name);
        t->flags |= TANK_HUMAN;
    }
    return TRUE;
}
