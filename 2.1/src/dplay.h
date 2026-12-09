// dplay.h - the parts of DirectPlay 3 (DirectX 5) that Blast Doors uses.
//
// WIN11: the Windows SDK no longer ships dplay.h or dplobby.h, so the interfaces are declared
// here: only the method order matters (it fixes the vtable offsets), and only the methods the
// game calls have their real parameters. dplayx.dll itself is still part of Windows 11 (the
// "DirectPlay" optional feature).

#ifndef BD_DPLAY_H
#define BD_DPLAY_H

#include <windows.h>

typedef DWORD DPID, *LPDPID;

#define DPID_SYSMSG             0           // Receive: from the system
#define DPID_ALLPLAYERS         0           // Send: to everybody

#define DPPLAYERTYPE_GROUP      0x00000000
#define DPPLAYERTYPE_PLAYER     0x00000001

#define DPERR_BUFFERTOOSMALL    ((HRESULT)0x8877001e)

#define DPSEND_GUARANTEED       0x00000001
#define DPRECEIVE_ALL           0x00000001

#define DPOPEN_JOIN             0x00000001
#define DPOPEN_CREATE           0x00000002

#define DPSESSION_KEEPALIVE     0x00000004
#define DPSESSION_MIGRATEHOST   0x00000040

#define DPENUMSESSIONS_AVAILABLE    0x00000001
#define DPENUMSESSIONS_ASYNC        0x00000010
#define DPENUMSESSIONS_RETURNSTATUS 0x00000080
#define DPESC_TIMEDOUT              0x00000001

#define DPENUMPLAYERS_SERVERPLAYER  0x00000100

// system messages (DPMSG_GENERIC::dwType)
#define DPSYS_CREATEPLAYERORGROUP   0x0003
#define DPSYS_DESTROYPLAYERORGROUP  0x0005
#define DPSYS_HOST                  0x0101

typedef struct DPNAME {
    DWORD dwSize;
    DWORD dwFlags;
    union { LPWSTR lpszShortName; LPSTR lpszShortNameA; };
    union { LPWSTR lpszLongName;  LPSTR lpszLongNameA; };
} DPNAME, *LPDPNAME;
typedef const DPNAME* LPCDPNAME;

// 0x50 bytes
typedef struct DPSESSIONDESC2 {
    DWORD dwSize;                   // +0x00
    DWORD dwFlags;                  // +0x04
    GUID  guidInstance;             // +0x08
    GUID  guidApplication;          // +0x18
    DWORD dwMaxPlayers;             // +0x28
    DWORD dwCurrentPlayers;         // +0x2c
    union { LPWSTR lpszSessionName; LPSTR lpszSessionNameA; };  // +0x30
    union { LPWSTR lpszPassword;    LPSTR lpszPasswordA; };     // +0x34
    DWORD dwReserved1, dwReserved2; // +0x38
    DWORD dwUser1, dwUser2, dwUser3, dwUser4;   // +0x40
} DPSESSIONDESC2, *LPDPSESSIONDESC2;
typedef const DPSESSIONDESC2* LPCDPSESSIONDESC2;

// One part of a DirectPlay address (IDirectPlayLobby2::CreateCompoundAddress), 0x18 bytes.
typedef struct DPCOMPOUNDADDRESSELEMENT {
    GUID   guidDataType;
    DWORD  dwDataSize;
    LPVOID lpData;
} DPCOMPOUNDADDRESSELEMENT, *LPDPCOMPOUNDADDRESSELEMENT;

typedef BOOL (FAR PASCAL* LPDPENUMPLAYERSCALLBACK2)(DPID dpId, DWORD dwPlayerType,
    LPCDPNAME lpName, DWORD dwFlags, LPVOID lpContext);
typedef BOOL (FAR PASCAL* LPDPENUMSESSIONSCALLBACK2)(LPCDPSESSIONDESC2 lpThisSD,
    LPDWORD lpdwTimeOut, DWORD dwFlags, LPVOID lpContext);
typedef BOOL (FAR PASCAL* LPDPENUMCONNECTIONSCALLBACK)(const GUID* lpguidSP, LPVOID lpConnection,
    DWORD dwConnectionSize, LPCDPNAME lpName, DWORD dwFlags, LPVOID lpContext);

// IDirectPlay3A. Unused methods take a placeholder parameter list.
#define BD_DP_UNUSED(name) virtual HRESULT __stdcall name(void) = 0
struct IDirectPlay3A {
    virtual HRESULT __stdcall QueryInterface(REFIID, LPVOID*) = 0;      // 0x00
    virtual ULONG   __stdcall AddRef(void) = 0;                         // 0x04
    virtual ULONG   __stdcall Release(void) = 0;                        // 0x08
    BD_DP_UNUSED(AddPlayerToGroup);                                     // 0x0c
    virtual HRESULT __stdcall Close(void) = 0;                          // 0x10
    BD_DP_UNUSED(CreateGroup);                                          // 0x14
    virtual HRESULT __stdcall CreatePlayer(LPDPID lpidPlayer, LPDPNAME lpPlayerName,
        HANDLE hEvent, LPVOID lpData, DWORD dwDataSize, DWORD dwFlags) = 0; // 0x18
    BD_DP_UNUSED(DeletePlayerFromGroup);                                // 0x1c
    BD_DP_UNUSED(DestroyGroup);                                         // 0x20
    BD_DP_UNUSED(DestroyPlayer);                                        // 0x24
    BD_DP_UNUSED(EnumGroupPlayers);                                     // 0x28
    BD_DP_UNUSED(EnumGroups);                                           // 0x2c
    virtual HRESULT __stdcall EnumPlayers(LPGUID lpguidInstance,
        LPDPENUMPLAYERSCALLBACK2 cb, LPVOID ctx, DWORD flags) = 0;      // 0x30
    virtual HRESULT __stdcall EnumSessions(LPDPSESSIONDESC2 lpsd, DWORD dwTimeout,
        LPDPENUMSESSIONSCALLBACK2 cb, LPVOID ctx, DWORD flags) = 0;     // 0x34
    BD_DP_UNUSED(GetCaps);                                              // 0x38
    BD_DP_UNUSED(GetGroupData);                                         // 0x3c
    BD_DP_UNUSED(GetGroupName);                                         // 0x40
    BD_DP_UNUSED(GetMessageCount);                                      // 0x44
    BD_DP_UNUSED(GetPlayerAddress);                                     // 0x48
    BD_DP_UNUSED(GetPlayerCaps);                                        // 0x4c
    BD_DP_UNUSED(GetPlayerData);                                        // 0x50
    BD_DP_UNUSED(GetPlayerName);                                        // 0x54
    virtual HRESULT __stdcall GetSessionDesc(LPVOID lpData, LPDWORD lpdwDataSize) = 0; // 0x58
    BD_DP_UNUSED(Initialize);                                           // 0x5c
    virtual HRESULT __stdcall Open(LPDPSESSIONDESC2 lpsd, DWORD dwFlags) = 0;   // 0x60
    virtual HRESULT __stdcall Receive(LPDPID lpidFrom, LPDPID lpidTo, DWORD dwFlags,
        LPVOID lpData, LPDWORD lpdwDataSize) = 0;                       // 0x64
    virtual HRESULT __stdcall Send(DWORD idFrom, DWORD idTo, DWORD dwFlags, LPVOID lpData,
        DWORD dwDataSize) = 0;                                          // 0x68
    BD_DP_UNUSED(SetGroupData);                                         // 0x6c
    BD_DP_UNUSED(SetGroupName);                                         // 0x70
    BD_DP_UNUSED(SetPlayerData);                                        // 0x74
    BD_DP_UNUSED(SetPlayerName);                                        // 0x78
    virtual HRESULT __stdcall SetSessionDesc(LPDPSESSIONDESC2 lpsd, DWORD dwFlags) = 0; // 0x7c
    BD_DP_UNUSED(AddGroupToGroup);                                      // 0x80
    BD_DP_UNUSED(CreateGroupInGroup);                                   // 0x84
    BD_DP_UNUSED(DeleteGroupFromGroup);                                 // 0x88
    virtual HRESULT __stdcall EnumConnections(const GUID* lpguidApplication,
        LPDPENUMCONNECTIONSCALLBACK cb, LPVOID ctx, DWORD flags) = 0;   // 0x8c
    BD_DP_UNUSED(EnumGroupsInGroup);                                    // 0x90
    BD_DP_UNUSED(GetGroupConnectionSettings);                           // 0x94
    virtual HRESULT __stdcall InitializeConnection(LPVOID lpConnection,
        DWORD flags) = 0;                                               // 0x98
    BD_DP_UNUSED(SecureOpen);                                           // 0x9c
    BD_DP_UNUSED(SendChatMessage);                                      // 0xa0
    BD_DP_UNUSED(SetGroupConnectionSettings);                           // 0xa4
    BD_DP_UNUSED(StartSession);                                         // 0xa8
    BD_DP_UNUSED(GetGroupFlags);                                        // 0xac
    BD_DP_UNUSED(GetGroupParent);                                       // 0xb0
    BD_DP_UNUSED(GetPlayerAccount);                                     // 0xb4
    BD_DP_UNUSED(GetPlayerFlags);                                       // 0xb8
};

// IDirectPlayLobbyA / IDirectPlayLobby2A (dplobby.h). The game only builds addresses with it.
struct IDirectPlayLobby2A {
    virtual HRESULT __stdcall QueryInterface(REFIID, LPVOID*) = 0;      // 0x00
    virtual ULONG   __stdcall AddRef(void) = 0;                         // 0x04
    virtual ULONG   __stdcall Release(void) = 0;                        // 0x08
    BD_DP_UNUSED(Connect);                                              // 0x0c
    BD_DP_UNUSED(CreateAddress);                                        // 0x10
    BD_DP_UNUSED(EnumAddress);                                          // 0x14
    BD_DP_UNUSED(EnumAddressTypes);                                     // 0x18
    BD_DP_UNUSED(EnumLocalApplications);                                // 0x1c
    BD_DP_UNUSED(GetConnectionSettings);                                // 0x20
    BD_DP_UNUSED(ReceiveLobbyMessage);                                  // 0x24
    BD_DP_UNUSED(RunApplication);                                       // 0x28
    BD_DP_UNUSED(SendLobbyMessage);                                     // 0x2c
    BD_DP_UNUSED(SetConnectionSettings);                                // 0x30
    BD_DP_UNUSED(SetLobbyMessageEvent);                                 // 0x34
    virtual HRESULT __stdcall CreateCompoundAddress(const DPCOMPOUNDADDRESSELEMENT* lpElements,
        DWORD dwElementCount, LPVOID lpAddress, LPDWORD lpdwAddressSize) = 0;   // 0x38
};
typedef IDirectPlayLobby2A IDirectPlayLobbyA;   // the 2A methods are a superset
#undef BD_DP_UNUSED

#endif
