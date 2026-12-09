# 2.01 -> 2.03 changes: settings, network, start-up

Area: settings.cpp (0x42f960-0x43091f and 0x43c580-0x43ccdf), net.cpp (0x430920-0x43558f),
blast.cpp (0x43ccf0-0x43d51f). Addresses are 2.03 ones.

## Player-visible

- **Settings are saved now.** SaveSettings 0x42fc50 writes `Blast.ini` on every normal exit.
  2.01 only wrote it on the computer named by its `Home=` key. The shipped 2.01 ini was empty,
  so 2.01 never saved anything: callsign, volumes and the Blast Net server were lost at exit.
  2.03 drops `Home` completely. It still writes a level only when it is below 100, and
  `BlastNet` only when it differs from `www.FFIends.com` (compared ignoring case).
- **The 2.01 ini bug is cleaned up.** 2.01 wrote `Home==...` and `BlastNet==...` (a doubled
  `=`). LoadSettings 0x42f960 resets a server name that starts with `=` to `www.FFIends.com`.
  `Home=` is ignored, and the next save leaves it out.
- **New "shared copy" mode.** If the command line starts with `/` or `\` (an unquoted UNC path,
  i.e. the exe run from a network share), the flag `g_bSharedCopy` (0x49fdd8) is set. The
  callsign then always becomes the computer name, and nothing is saved. A quoted command line,
  which is how Explorer starts programs, never sets the flag.
- **Callsign rule changed.** 2.01 replaced the ini callsign with the computer name when `Home`
  named another computer. 2.03 does so only when the callsign is empty or the copy is shared.
- **Keys are read only from inside `[Blast]`.** GetKey now gets the section's length. 2.01
  passed the section's end offset, so a key in a later section could still be found.
- **Blast Net server version is 2003** (0x458194; it was 2001). The Version message 0x4345c0
  grows from 0x1c to 0x30 bytes and now carries the callsign (20 bytes) after the registration
  key. Both are copied with StrCopyN, so only the first 19 characters of the 20-character key
  are sent. The 20th is a dash that is never checked.
- **Blast Net chat region (new).** ServerSendChat 0x4348e0 sends the chat region's input line
  (`g_szChatIn`) to the server as message 0x2008 and clears it. The server answers with 0x1008
  lines, which RecvServerChat 0x434b70 puts at the top of the chat log.
- **Blast Net rankings (new).** ServerAskRanking 0x434950 sends message 0x2009 with a list
  number from 0 to 8:
  - 0: players in the chat region.
  - 1-4: most kills today / this week / this month / this year.
  - 5-8: top score today / this week / this month / this year.

  The answer is message 0x1009, handled by RecvRankList 0x434bf0. It fills `g_nRankMode`,
  `g_nRanks`, `g_szRankName[20][20]`, `g_nRankValue[20]` and `g_nRankNumber[20]`, which the
  entry screen's page 40 shows. Until a list arrives the heading reads "Waiting For
  Server..." (mode 9).
- **Round scores go to Blast Net (new).** NetReportResults 0x434820 runs when the results
  screen opens. For each occupied slot the host sends message 0x2023 with the DirectPlay id, a
  dead flag, kills and damage.
- **The server can close the session (new).** Message 0x1001 (RecvServerClose 0x434b50) calls
  NetClose and, on the set-up screen, goes back to the main menu.
- **Server game list:**
  - Picking any listed game (ServerPick 0x434630) now shows the wait cursor for up to 20 s. In
    2.01 this happened only for lists of games to join.
  - NetServerHost 0x434700 now always sends the Host offer. 2.01 sent it only while the server
    listed games to join.
  - The list's kind is now kept only as "not zero" (0x4a0584). ServerListPoll 0x4353b0 shows
    the Refresh button and page 19 for a list of any non-zero kind, and page 20 otherwise. In
    2.01 kind 2 (games to join) showed page 20 and the other kinds page 19, so the page choice
    for kind 2 lists is reversed.
- **Cheat code entry:** CheatKey 0x43c580 now stores a Backspace typed into an empty buffer as
  a character (2.01 ignored it). The code list (CheckCheatCode 0x43c5e0) and shot1111's
  `shotfile.txt` dump are unchanged.

## Regressions / new bugs

- **NULL server object at every round end without Blast Net.** NetReportResults 0x434820 only
  checks `g_bHost`. That flag is also 1 in single-player and hot-seat games. The function
  then calls `s_lpServer->Send` through a NULL pointer. That is an access violation on NT
  systems; on Win9x it reads the low arena and calls a garbage address. 2.04 adds a
  "connected to server" test at this spot. The reconstruction skips the send when there is no
  server (WIN11). ServerSendChat and ServerAskRanking have no NULL check either, but they are
  reached only from the Blast Net pages.
- **Rankings show a garbage number.** RecvRankList reads the second number of each record from
  record+4, which holds the first 4 bytes of the player's name. The entry screen's row
  formatter (0x4229a0, entry.cpp) prints that number off by one row: `g_nRankNumber[row]`
  next to `g_nRankValue[row-1]` and `g_szRankName[row-1]`. The count is not checked against
  the 20 slots, so a longer list overflows into the next globals (WIN11: clamped to 20).
- **Format-string hole:** RecvServerChat passes the server's text to StrInsertf as the format,
  so a `%` in a chat line is treated as a conversion (WIN11: passed as `"%s"`).
- **An empty or missing `BlastNet=` empties the server name.** GetKey clears the buffer before
  it searches, so an ini without a `BlastNet` line, or with `BlastNet=` (the shipped 2.03 ini
  has exactly that), leaves the name empty. SaveSettings then writes `BlastNet=` back, because
  "" differs from the default. 2.01 had the same reading, but never wrote the ini.

## Internal (no visible effect)

- Several debug Trace calls were removed: NPSM in NetLobbySystemMessage, and the
  InitServer/JoinServer/FindServer/Version steps in NetOpenServer. "Cleanup Server" was added in
  NetCloseServer. Trace is an empty function in the release build.
- 2.01's Label class is gone. The net info box, the server info box and the server page number
  (s_pNetInfo 0x4a01f8, s_pServerInfo 0x4a0388, s_pServerPage 0x4a0330) are now `Text`, built
  with Text(x,y,w,h,NULL) at 0x433010, 0x434d10 and 0x434da0. The call sites no longer set
  centring (NetMenuInit, NetMenuPoll, ServerMenuInit 0x435320).
- The chat widgets are entry.cpp's. Their arrays are set up by the static initialisers 0x425150
  and 0x4254a0: the session chat log is Text g_pEntryText[3] (0x49f604), the Blast Net chat log
  is g_pEntryText[4] (0x49f608), the session chat input is TextField g_pEntryField[6]
  (0x49f630), and the Blast Net chat input is g_pEntryField[7] (0x49f634). net.cpp reaches them
  through the CHAT_LOG/CHAT_EDIT/SERVER_CHAT_LOG/SERVER_CHAT_EDIT macros. net.h declares the
  arrays; entry.cpp has to define them.
- RecvServerClose calls entry's InitPages(true) (0x4223e0), which is static in entry.cpp for now.
- The settings module is now split by the link order. LoadSettings to ReadNetPlayers sit at
  0x42f960-0x43091f, between title and net. The cheat codes and the shot dump sit at
  0x43c580-0x43ccdf, after the battle module.
- F1Pressed: 2.01's empty function (0x43bd20) is gone. Its callers use a bare RET in the
  runtime at 0x43dc00.
