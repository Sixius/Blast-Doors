# 2.03 -> 2.04 changes: settings, network, start-up

Area: settings.cpp (0x42fa50-0x430a1f and 0x43c770-0x43cedf), net.cpp (0x430a20-0x4356df) and
blast.cpp (0x43cee0-0x43d70f). All addresses are 2.04 ones.

How this was checked: every function in the work list for these files was diffed. In addition,
the whole range was disassembled in both versions and compared instruction by instruction, with
addresses masked out. That comparison also covers the code Ghidra did not turn into functions,
such as EnumConnectionsCb, EnumSessionsCb, the click handlers and ServerListPoll. Every
difference it found is listed below, or is a jump table or a field offset.

Some claims were tested against a windowed copy of the original 2.04 exe. That copy is the
shipped exe with only the full-screen flag patched. Those claims are marked "(tested)".

## Player-visible

- **The Blast Net round report no longer crashes single-player games.**
  - NetReportResults 0x434950 now runs only when both `g_bHost` and `g_bLobby` are set, that
    is, in a game that came through Blast Net.
  - 2.03 tested only `g_bHost`. That flag is also 1 with no network at all. So at the end of
    every single-player or hot-seat round, 2.03 called the server object through a NULL
    pointer: an access violation on NT systems.
  - 2.04 fixes this 2.03 regression. The reconstruction keeps its WIN11 NULL check as a guard,
    because a server that is lost mid-game leaves `g_bLobby` set.
- **The round report carries the round score instead of the damage, and has a count.**
  - The message is now `{0x2023, count, count x {DirectPlay id, dead flag, kills, round score}}`.
    Its size is count*16+8. 2.03 sent `{0x2023, id, dead, kills, damage, ...}` with no count.
  - The round score is the "Total" column of the results screen: damage, plus the survival
    bonus, plus the kill bonus (results.cpp's 0x49fdf0, filled by ScoreRound 0x427580).
- **New server message 0x2024: "my player id".**
  - ServerSendPlayerId 0x434a10 sends `{0x2024, our DirectPlay id}` to Blast Net.
  - It runs right after a Blast Net game is hosted (NetLobbyHost 0x430a20) or joined
    (NetLobbyJoin 0x430a90).
  - This lets the server match the ids in the round report to its own players.
- **Rankings fixed.**
  - RecvRankList 0x434d70 now reads each 0x1c-byte record as `{int value, int number,
    char name[20]}`.
  - 2.03 read the name from record+4. That overlapped the number, which 2.03 took from the
    name's first 4 bytes, so a garbage number was shown.
  - The entry screen's row formatter (0x422930, entry.cpp) now reads all three fields from the
    same record, row-1. 2.03 printed the number of the next record. So the off-by-one row from
    2.03 is fixed as well.
  - The arrays moved to 0x4a0a08 (number), 0x4a0a60 (value) and 0x4a0ab0 (name).
  - The count is still not checked against the 20 slots. The WIN11 clamp is kept.
- **Ranking list 9 can be asked for.**
  - ServerAskRanking 0x434ad0 now accepts lists 0-9 (2.03: 0-8).
  - The heading table at 0x4569f8 has ten entries and then a NULL. Entry 9 is "Waiting For
    Server...".
- **When the server closes the session, its message is shown.** For message 0x1001,
  NetServerMessage 0x434210 now calls RecvServerClose and then shows the text that came with
  the message (if any) in a message box. 2.03 dropped that text.
- **The Blast Net version number is 2004** (0x458844; it was 2003).
- **"BlastNet=" is no longer written back.**
  - SaveSettings 0x42fd40 now writes the `BlastNet` key only when the name is non-empty and
    differs from `www.FFIends.com`.
  - 2.03 wrote `BlastNet=` for an empty name, and an ini without a BlastNet line always leaves
    the name empty.
  - Fixes a 2.03 regression (tested: with `BlastNet=` in the ini, the saved ini drops the line).
  - The reading side has not changed: an ini without a BlastNet line, or with `BlastNet=`,
    still leaves the server name empty. The shipped 2.04 ini has no BlastNet line, so the
    Blast Net button connects to an empty server name unless the player sets one.
- **Saves are not compatible with 2.03.**
  - The tank grew from 0x90 to 0x94 bytes, and WriteSave 0x4304a0 and ReadSave 0x430520 copy
    0x94 bytes per tank.
  - The rest of the format is unchanged: local tank, 0x28 bytes of settings, the 0x84-byte
    round, the tanks, and 0x2e bytes per player.
- **Network button pictures.**
  - The session list buttons on page 29 (s_sprSession 0x4336f0) and the Blast Net game buttons
    on page 31 (0x435040) now both use the plates picture at 0x118,0x1ea, 0x7d x 0x37.
  - In 2.03 they used 0x240,0x1b8 and 0x398,0 (0x82 wide).
  - The game buttons also moved from x 0x13b to x 0x13c (0x4350d0), in line with the rest of
    the page.
  - Not checked on screen: reaching these pages needs a network connection.
- **The cheat "sbullock" now switches back cleanly.**
  - The first use sets the turn time to 0x200 and the game speed to 10. A second use now sets
    the turn time back to 0xc000 and the game speed back to 1 (CheckCheatCode 0x43c7d0).
  - 2.03 left the speed at 10.
  - The cheat code list has not changed.

## Regressions / new bugs (and kept ones)

- **The shipped `Saves/Default.sav` cannot be loaded (tested: the original 2.04 crashes).**
  - It was written by 2.01: the tank vtable in it is 0x44c398, 2.01's.
  - It holds 2 tanks of 0x90 bytes, so 2.04 reads it 4 bytes out of step per tank. It also
    loads a vtable address that is unmapped in 2.04 and a wrong `index` field.
  - With Load and Default.sav, the original 2.04 dies with an access violation right after
    the dialog closes.
  - In the reconstruction, the same data makes ShopBalanced pass a garbage tank index, and
    LoadTankLoadout then dereferences NULL.
  - WIN11: LoadGame now refuses a file whose size does not match its tank count (SaveFits),
    so nothing happens.
- **On Windows 11, the original 2.04 cannot load even its own saves in a new session (tested).**
  - A save written by the windowed original, loaded into a newly started original, crashes in
    the same way.
  - The cause: ReadSave copies each tank whole, so the vtable and the heap pointers `aim`,
    `loadout` and `extra` are read back from the file. The bought stock itself is never saved;
    only the pointer to it is.
  - That works only if the heap returns the same addresses as in the session that saved. That
    was likely on Win9x, but it does not happen on Windows 11.
  - WIN11: ReadSave keeps the live vtable (as 2.03 did) and now also the live aim, loadout and
    extra pointers. A save written by this build loads into a newly started copy of this build
    and opens the store (tested).
- **The rankings heading starts one past its table.**
  - `g_nRankMode` starts at 10 (0x457f7c), and RecvRankList sets it to 10 while it checks a
    list's size. It stays 10 when the list is too short.
  - The heading table (0x4569f8) has entries 0-9 followed by a NULL. The formatter copies the
    heading with strcpy, so on NT systems, opening the rankings page before the server answers
    should crash. On Win9x it would show garbage. This was found in the code and not tested,
    because it needs Blast Net.
  - 2.03 started at 9, "Waiting For Server...", which worked.
  - The guard belongs in entry.cpp.
- **The rankings list is not redrawn when a list arrives.** RecvRankList no longer sets the
  rankings page's dirty flag (2.03 did). The new list appears at the next redraw. Kept as a
  QUIRK.
- **Still present from 2.03:**
  - the format-string hole in RecvServerChat (WIN11 `"%s"` kept);
  - the missing NULL checks in ServerSendChat and ServerAskRanking (WIN11 checks kept);
  - the empty-BlastNet reading described above.

## Internal (no visible effect)

- Trace calls (Trace is empty in the release build):
  - removed: `***LOBBY HOST***`, `***LOBBY JOIN***`, `Open Blast Net-done`, `Cleanup Server`
    (the one 2.03 added), `Prepare Server` and `Update Server`;
  - changed: `<net>TankKilled***` / `>net<TankKilled***` (with "***" added), and
    `<<<UNKNOWN NETMSG>>>` (was `***Unknown***`).
- F1Pressed is a real empty function again, at 0x4313e0, between BecomeHostEntry and
  NetSendHostState in net.cpp. BecomeHost's store, battle and results cases call it too: the
  linker folded identical empty functions. The definition moved from blast.cpp to net.cpp.
- The font face "Fixedsys" is now spelled "FixedSys" (0x458d8c). Face names ignore case.
- The tank grew by 4 bytes, so the tank field offsets changed in net.cpp's loadout, status,
  damage and fire messages. The code uses field names, so only objects.h changes.
- The `2.03:` tags in these files are all resolved:
  - net.cpp: g_pConn 0x4a0998, s_guidSession 0x4a08d8, s_szNoDirectPlay 0x457cd0, s_szConnName
    0x457cd8, EnumConnectionsCb 0x433280, EnumSessionsCb 0x433ac0, s_szServerWait 0x457f80;
  - blast.cpp: the font globals 0x4a11a0, 0x4a1198, 0x4a1194 and 0x4a118c, the font
    initialisers from 0x43cee0, and PlayTech9IfQuiet 0x43d5e0.
- The "You need DirectPlay 5.0" text (NetMenuPoll 0x433380) is the same check as in 2.03.
  It is shown on the network page when no DirectPlay object could be made. Neither the string
  nor the code changed.
