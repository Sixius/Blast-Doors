// net.h - network play (original module 0x4353c0-0x439d8f): the game session between the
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

extern bool   g_bNetGame;           // 0x49de20  a DirectPlay session object is open
extern IDirectPlay3A* g_lpDP;       // 0x49dd6c  the game session
extern GUID   g_guidApp;            // 0x44c858  {2B203B20-350B-11D1-A40F-008029E741B1}
extern DWORD  g_idLocalPlayer;      // 0x49de1c  DirectPlay id of this computer's player, -1
extern bool   g_bHost;              // 0x455b88  this computer runs the game (1 when not networked)
extern void*  g_pConn[4];           // 0x49de38  DirectPlay connection blobs (EnumConnections): IPX, TCP/IP, modem, serial
extern bool   g_bLobby;             // 0x49de24  the session came through the Blast Net server
extern Aim    g_aimFired;           // 0x45a828  (fire.cpp) the aim of the last shot

// session and players
void    NetLobbyHost(void);                                     // 0x4353c0  host a game listed by Blast Net
void    NetLeaveLobby(void);                                    // 0x435410  back to the server's list
void    NetLobbyJoin(char* addr);                               // 0x435440  join the game the server named
void    NetLeaveGame(void);                                     // 0x4354a0
void    NetStartGame(void);                                     // 0x4354d0
void    NetUpdateSettings(void);                                // 0x435500  the player limit to the session
void    SetScreenMode(int mode);                                // 0x435f80
void    NetSendHostState(bool changed);                         // 0x435d90
void    NetSendEject(DWORD to, const char* text);               // 0x436120
void    NetSendHostUpdate(void);                                // 0x436200
void    NetGlobalText(const char* text);                        // 0x4362f0  shown here and everywhere
void    NetSendSettings(void);                                  // 0x4363c0
void    NetSendChat(void);                                      // 0x436460  sends g_szChatIn
void    NetSendTurns(void);                                     // 0x436580  the turn queue to the players
void    NetSendTurnsTo(DWORD to);                               // 0x436590
void    NetSendTurnDone(void);                                  // 0x436630
void    NetSendQuip(int tank);                                  // 0x436720
void    NetSendLoadout(int tank);                               // 0x436850
void    NetSendLoadoutTo(int tank, DWORD to);                   // 0x436860
void    NetSendStatus(int tank);                                // 0x436940
void    NetSendStatusTo(int tank, DWORD to);                    // 0x436950
void    NetSendName(int tank);                                  // 0x436a60
void    NetSendNameTo(int tank, DWORD to);                      // 0x436a70
void    NetSendFire(int tank);                                  // 0x436b50  the tank's aim as it fires
void    NetSendFireTo(int tank, Aim* aim, DWORD to);            // 0x436b80
void    NetUseSupply(int tank, int supply);                     // 0x436c50
void    NetSendKill(int tank);                                  // 0x436d20
void    NetSendDamage(int tank, int kills, int damage);         // 0x436dd0
void    NetSendMap(DWORD to);                                   // 0x436ed0  the crater log
void    NetSendObjects(DWORD to);                               // 0x437030

// DirectPlay
bool    NetInitCom(void);                                       // 0x437360
void    NetFreeCom(void);                                       // 0x437390
bool    NetOpen(void);                                          // 0x4373b0
void    NetClose(void);                                         // 0x437450
void    NetLobbySystemMessage(WPARAM, LPARAM);                  // 0x437620  WM_NET_LOBBY_SYSTEM
void    NetLobbyMessage(WPARAM, LPARAM);                        // 0x437690  WM_NET_LOBBY_MESSAGE
bool    NetConnectTcp(char* addr);                              // 0x437970  NULL or "" hosts
bool    NetConnectModem(char* phone);                           // 0x437a10
void    NetMenuInit(void);                                      // 0x437b40
bool    NetMenuPoll(Container*);                                // 0x437d20  page 28
void    SessionListInit(void);                                  // 0x438330
bool    SessionListPoll(Container*);                            // 0x438370  page 29
bool    NetCreateSession(char* name, int lobby);                // 0x438580
bool    NetOpenServer(void);                                    // 0x438900
void    NetCloseServer(void);                                   // 0x438a10
void    NetServerSystemMessage(WPARAM, LPARAM);                 // 0x438bc0  WM_NET_SERVER_SYSTEM
void    NetServerMessage(WPARAM, LPARAM);                       // 0x438c00  WM_NET_SERVER_MESSAGE
bool    NetServerHost(void);                                    // 0x4391b0  ask Blast Net to list our game
void    ServerMenuInit(void);                                   // 0x439b00
bool    ServerListPoll(Container*);                             // 0x439bb0  page 31

#endif
