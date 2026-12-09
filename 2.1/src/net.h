// net.h - network play (original module 0x430a20-0x4356df): the game session between the
// players (DirectPlay "lobby" object g_lpDP), and the Blast Net server (a second DirectPlay
// object that lists games and hands out the address of the one to join).
//
// Every message starts with an int id (NET_*). The host owns the game: it sends the round
// state, the queue and the tanks; the clients send what their player does.

#ifndef BD_NET_H
#define BD_NET_H

struct IDirectPlay3A;
struct Aim;
class Container;
class Text;
class TextField;

extern bool   g_bNetGame;           // 0x4a0980  a DirectPlay session object is open
extern IDirectPlay3A* g_lpDP;       // 0x4a08cc  the game session
extern GUID   g_guidApp;            // 0x44d948  {2B203B20-350B-11D1-A40F-008029E741B1}
extern DWORD  g_idLocalPlayer;      // 0x4a097c  DirectPlay id of this computer's player, -1
extern bool   g_bHost;              // 0x457cc8  this computer runs the game (1 when not networked)
extern void*  g_pConn[4];           // 0x4a0998  DirectPlay connection blobs (EnumConnections): IPX, TCP/IP, modem, serial
extern bool   g_bLobby;             // 0x4a0984  the session came through the Blast Net server
extern Aim    g_aimFired;           // 0x45d158  (fire.cpp) the aim of the last shot

// session and players
void    NetLobbyHost(void);                                     // 0x430a20  host a game listed by Blast Net
void    NetLeaveLobby(void);                                    // 0x430a60  back to the server's list
void    NetLobbyJoin(char* addr);                               // 0x430a90  join the game the server named
void    NetLeaveGame(void);                                     // 0x430af0
void    NetStartGame(void);                                     // 0x430b20
void    NetUpdateSettings(void);                                // 0x430b50  the player limit to the session
void    SetScreenMode(int mode);                                // 0x4315e0
void    NetSendHostState(bool changed);                         // 0x4313f0
void    NetSendEject(DWORD to, const char* text);               // 0x431780
void    NetSendHostUpdate(void);                                // 0x431860
void    NetGlobalText(const char* text);                        // 0x431950  shown here and everywhere
void    NetSendSettings(void);                                  // 0x431a20
void    NetSendChat(void);                                      // 0x431ac0  sends g_szChatIn
void    NetSendTurns(void);                                     // 0x431be0  the turn queue to the players
void    NetSendTurnsTo(DWORD to);                               // 0x431bf0
void    NetSendTurnDone(void);                                  // 0x431c90
void    NetSendQuip(int tank);                                  // 0x431d80
void    NetSendLoadout(int tank);                               // 0x431eb0
void    NetSendLoadoutTo(int tank, DWORD to);                   // 0x431ec0
void    NetSendStatus(int tank);                                // 0x431fa0
void    NetSendStatusTo(int tank, DWORD to);                    // 0x431fb0
void    NetSendName(int tank);                                  // 0x4320d0
void    NetSendNameTo(int tank, DWORD to);                      // 0x4320e0
void    NetSendFire(int tank);                                  // 0x4321c0  the tank's aim as it fires
void    NetSendFireTo(int tank, Aim* aim, DWORD to);            // 0x4321f0
void    NetUseSupply(int tank, int supply);                     // 0x4322c0
void    NetSendKill(int tank);                                  // 0x432390
void    NetSendDamage(int tank, int kills, int damage);         // 0x432440
void    NetSendMap(DWORD to);                                   // 0x432550  the crater log
void    NetSendObjects(DWORD to);                               // 0x4326b0

// DirectPlay
bool    NetInitCom(void);                                       // 0x4329e0
void    NetFreeCom(void);                                       // 0x432a10
bool    NetOpen(void);                                          // 0x432a30
void    NetClose(void);                                         // 0x432ad0
void    NetLobbySystemMessage(WPARAM, LPARAM);                  // 0x432ca0  WM_NET_LOBBY_SYSTEM
void    NetLobbyMessage(WPARAM, LPARAM);                        // 0x432d00  WM_NET_LOBBY_MESSAGE
bool    NetConnectTcp(char* addr);                              // 0x432fe0  NULL or "" hosts
bool    NetConnectModem(char* phone);                           // 0x433080
void    NetMenuInit(void);                                      // 0x4331b0
bool    NetMenuPoll(Container*);                                // 0x433380  page 28
void    SessionListInit(void);                                  // 0x433980
bool    SessionListPoll(Container*);                            // 0x4339c0  page 29
bool    NetCreateSession(char* name, int lobby);                // 0x433bd0
bool    NetOpenServer(void);                                    // 0x433f50
void    NetCloseServer(void);                                   // 0x434020
void    NetServerSystemMessage(WPARAM, LPARAM);                 // 0x4341d0  WM_NET_SERVER_SYSTEM
void    NetServerMessage(WPARAM, LPARAM);                       // 0x434210  WM_NET_SERVER_MESSAGE
bool    NetServerHost(void);                                    // 0x434830  ask Blast Net to list our game
void    ServerMenuInit(void);                                   // 0x435490
bool    ServerListPoll(Container*);                             // 0x435510  page 31

// 2.03: Blast Net chat region, rankings and round scores
void    NetReportResults(void);                                 // 0x434950  results screen opens
void    ServerSendChat(void);                                   // 0x434a60  chat region input line
void    ServerAskRanking(int list);                             // 0x434ad0  0-9 (2.03: 0-8)
extern int  g_nRankMode;            // 0x457f7c  heading index (0x4569f8): 0-8, 9 "Waiting For Server...", starts at 10 (QUIRK: past the table)
extern int  g_nRanks;               // 0x4a0c5c  entries in the list
extern int  g_nRankNumber[20];      // 0x4a0a08
extern int  g_nRankValue[20];       // 0x4a0a60
extern char g_szRankName[20][20];   // 0x4a0ab0
extern int  g_nRoundTotal[8];       // 0x49fdf0  results.cpp: each slot's round total (2.04)
// entry.cpp widgets used by net.cpp (2.03; defined in entry.cpp, initialisers 0x425170/0x4254c0)
extern Text*      g_pEntryText[7];  // 0x49fcb0  [3] chat log 0x49fcbc, [4] chat region log 0x49fcc0
extern TextField* g_pEntryField[8]; // 0x49fcd0  [6] chat input 0x49fce8, [7] chat region input 0x49fcec

#endif
