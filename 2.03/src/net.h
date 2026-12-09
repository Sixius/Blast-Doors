// net.h - network play (original module 0x430920-0x43558f): the game session between the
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

extern bool   g_bNetGame;           // 0x4a02b0  a DirectPlay session object is open
extern IDirectPlay3A* g_lpDP;       // 0x4a01fc  the game session
extern GUID   g_guidApp;            // 0x44d8c8  {2B203B20-350B-11D1-A40F-008029E741B1}
extern DWORD  g_idLocalPlayer;      // 0x4a02ac  DirectPlay id of this computer's player, -1
extern bool   g_bHost;              // 0x4575d8  this computer runs the game (1 when not networked)
extern void*  g_pConn[4];           // 0x4a02c8  DirectPlay connection blobs (EnumConnections): IPX, TCP/IP, modem, serial
extern bool   g_bLobby;             // 0x4a02b4  the session came through the Blast Net server
extern Aim    g_aimFired;           // 0x45caa8  (fire.cpp) the aim of the last shot

// session and players
void    NetLobbyHost(void);                                     // 0x430920  host a game listed by Blast Net
void    NetLeaveLobby(void);                                    // 0x430970  back to the server's list
void    NetLobbyJoin(char* addr);                               // 0x4309a0  join the game the server named
void    NetLeaveGame(void);                                     // 0x430a00
void    NetStartGame(void);                                     // 0x430a30
void    NetUpdateSettings(void);                                // 0x430a60  the player limit to the session
void    SetScreenMode(int mode);                                // 0x4314e0
void    NetSendHostState(bool changed);                         // 0x4312f0
void    NetSendEject(DWORD to, const char* text);               // 0x431680
void    NetSendHostUpdate(void);                                // 0x431760
void    NetGlobalText(const char* text);                        // 0x431850  shown here and everywhere
void    NetSendSettings(void);                                  // 0x431920
void    NetSendChat(void);                                      // 0x4319c0  sends g_szChatIn
void    NetSendTurns(void);                                     // 0x431ae0  the turn queue to the players
void    NetSendTurnsTo(DWORD to);                               // 0x431af0
void    NetSendTurnDone(void);                                  // 0x431b90
void    NetSendQuip(int tank);                                  // 0x431c80
void    NetSendLoadout(int tank);                               // 0x431db0
void    NetSendLoadoutTo(int tank, DWORD to);                   // 0x431dc0
void    NetSendStatus(int tank);                                // 0x431ea0
void    NetSendStatusTo(int tank, DWORD to);                    // 0x431eb0
void    NetSendName(int tank);                                  // 0x431fc0
void    NetSendNameTo(int tank, DWORD to);                      // 0x431fd0
void    NetSendFire(int tank);                                  // 0x4320b0  the tank's aim as it fires
void    NetSendFireTo(int tank, Aim* aim, DWORD to);            // 0x4320e0
void    NetUseSupply(int tank, int supply);                     // 0x4321b0
void    NetSendKill(int tank);                                  // 0x432280
void    NetSendDamage(int tank, int kills, int damage);         // 0x432330
void    NetSendMap(DWORD to);                                   // 0x432430  the crater log
void    NetSendObjects(DWORD to);                               // 0x432590

// DirectPlay
bool    NetInitCom(void);                                       // 0x4328c0
void    NetFreeCom(void);                                       // 0x4328f0
bool    NetOpen(void);                                          // 0x432910
void    NetClose(void);                                         // 0x4329b0
void    NetLobbySystemMessage(WPARAM, LPARAM);                  // 0x432b80  WM_NET_LOBBY_SYSTEM
void    NetLobbyMessage(WPARAM, LPARAM);                        // 0x432be0  WM_NET_LOBBY_MESSAGE
bool    NetConnectTcp(char* addr);                              // 0x432ec0  NULL or "" hosts
bool    NetConnectModem(char* phone);                           // 0x432f60
void    NetMenuInit(void);                                      // 0x433090
bool    NetMenuPoll(Container*);                                // 0x433260  page 28
void    SessionListInit(void);                                  // 0x433860
bool    SessionListPoll(Container*);                            // 0x4338a0  page 29
bool    NetCreateSession(char* name, int lobby);                // 0x433ab0
bool    NetOpenServer(void);                                    // 0x433e30
void    NetCloseServer(void);                                   // 0x433f00
void    NetServerSystemMessage(WPARAM, LPARAM);                 // 0x4340c0  WM_NET_SERVER_SYSTEM
void    NetServerMessage(WPARAM, LPARAM);                       // 0x434100  WM_NET_SERVER_MESSAGE
bool    NetServerHost(void);                                    // 0x434700  ask Blast Net to list our game
void    ServerMenuInit(void);                                   // 0x435320
bool    ServerListPoll(Container*);                             // 0x4353b0  page 31

// 2.03: Blast Net chat region, rankings and round scores
void    NetReportResults(void);                                 // 0x434820  results screen opens
void    ServerSendChat(void);                                   // 0x4348e0  chat region input line
void    ServerAskRanking(int list);                             // 0x434950  0-8
extern int  g_nRankMode;            // 0x4578a8  heading index (0x4562d8): 0-8, 9 "Waiting For Server..."
extern int  g_nRanks;               // 0x4a058c  entries in the list
extern int  g_nRankNumber[20];      // 0x4a0338  (QUIRK: read from the name's first 4 bytes)
extern int  g_nRankValue[20];       // 0x4a0390
extern char g_szRankName[20][20];   // 0x4a03e0
// entry.cpp widgets used by net.cpp (2.03; defined in entry.cpp, initialisers 0x425150/0x4254a0)
extern Text*      g_pEntryText[7];  // 0x49f5f8  [3] chat log 0x49f604, [4] chat region log 0x49f608
extern TextField* g_pEntryField[8]; // 0x49f618  [6] chat input 0x49f630, [7] chat region input 0x49f634

#endif
