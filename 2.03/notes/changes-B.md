# 2.01 -> 2.03: screens, dialogs, sound, music, entry screen

Area: 0x4182e0-0x4278d0 and 0x42f270-0x42f960. Files: title.cpp, music.cpp, sound.cpp,
ddraw.cpp, palette.cpp, dialogs.cpp, text.cpp, entry.cpp, results.cpp.

title.cpp, music.cpp, sound.cpp, ddraw.cpp and palette.cpp are the 2.01 functions at new
addresses. They have been retagged only. text.cpp is the same apart from one cosmetic change
in QuipKey. All the real changes are in dialogs.cpp (Help, message boxes) and entry.cpp (the
new network and league pages).

## Player-visible

1. **Help button works, but the dialog has no picture (shipped data bug).** The menu's Help
   button, and the store's and battle's Help buttons (store.cpp HelpClick 0x42e4e0), call
   `ShowHelpDialog` (0x41f7b0). In 2.01 the menu button was an empty `F1Pressed`.
   - It loads `Art/HelpDlg.bmp` and `Manual.htm`. `LoadManual` (0x41fa20) turns Manual.htm into
     plain text: it strips the tags, `<br>` becomes one line break and `<p>` two, and the file's
     own line breaks are dropped outside `<pre>`. If Manual.htm is missing, the text reads
     "Unable to load 'Manual.htm'".
   - 2.03 does not ship `Art/HelpDlg.bmp`, so the dialog's frame and close button are not
     drawn. Tested: the manual text is drawn straight over the menu at (126,126), and the scroll
     bar's own arrows and knob show at x=500. The scroll bar and the arrows do scroll the text.
   - The close button is still there but invisible: a 16x16 spot at (500,124). Clicking it
     closes the dialog (tested). The dialog is modal, so nothing else responds until then.
   - changes-A.md notes that Text::Draw leaks a GDI region per frame (the original only), and this
     dialog redraws every frame.
2. **Network v2.03.** The version under the menu reads "Network v2.03" (0x4202f0, string
   0x456074).
3. **New Blast Net page: the Online Demolition League.** The Blast Net button (0x422110) now
   opens `SessionMenu` (0x422640). In 2.01 it opened the server's game list.
   - On the right is the game list (page 31) and its menu (page 19).
   - On the left:
     - A chat region: log on page 37, and on page 38 a yellow title "Blast Doors Online
       Demolition League / type message, hit enter" and an input line. Enter sends to the
       server (`ServerChatEnter` 0x421e60 -> ServerSendChat).
     - Seven buttons (page 39): Players / Kills / Score and Today / Week / Month / Year
       (0x422250-0x422330). They ask the server for list 0 (players in the chat region),
       1-4 (most kills) or 5-8 (top score) with `ServerAskRanking`. The Kills/Score choice and
       the period are remembered (0x49f480, 0x49f484).
     - The rankings list (page 40, ScrollList 0x49f4d0, text `ServerRankLine` 0x4229a0):
       - Line 0 is a heading ("---Most Kills This Week", ...; "Waiting For Server..." until
         the first answer).
       - It then shows "List Currently Empty", or "n - name" (players), or
         "number [value] - name".
       - Green on black, Arial 12.
   - QUIRK: the bracketed number comes from `g_nRankNumber[i]`, while the name and value use
     `[i - 1]`. So each line shows the next entry's number, and the last one reads past the
     received entries (past the 20-entry array when the list is full). The WIN11 build bounds
     the index. net.cpp also fills g_nRankNumber from the name's first 4 bytes; see changes-C.
4. **Network pages moved to Art/netplay.bmp (new file, loaded at 0x4201d0, released at
   0x4202b0).**
   - Moved: the network menu buttons (Hot Seat, Blast Net, IPX, TCP/IP, Modem, Serial), the
     Host/Join buttons and the Cancel plates (pages 18, 20, 25-27).
   - Also moved: the join page (page 33) with its sliders (RadLimit, Max Players, Gravity) and
     info texts, and the chat pages.
   - plates.bmp was reorganised to match: the brains/teams buttons, the edge pictures' hit
     rectangles and the slot list widgets have new source rectangles and positions.
   - CloseEntryScreen releases netplay.bmp without a NULL test, so a missing netplay.bmp
     crashes on leaving the entry screen. entry.bmp and plates.bmp already behaved that way.
5. **Joined-game layout changed.** `ClientMenu` (0x4225b0), `ChatMenu` (0x422600),
   `LobbyClientMenu` (0x4226f0) and `ConnectMenu` (0x422740) now show the chat log and chat
   input on the left (pages 35, 36). 2.01 showed page 35 and the edge plate. The session chat
   title "Blast Doors Network Game / type message, hit enter" is set by `ChatInit` (0x421e70)
   with `Text::SetTextCopy`.
6. **Hot-seat player names can no longer be changed (regression).** On the Hot Seat slots page
   the names are now TextFields (0x4211f0) on their own buffers (s_szSlotName, 0x49e830).
   - `InitSlotNames` (0x4216c0) and `SetSlotHuman` (0x421830) copy the tank or AI name into
     those buffers.
   - Nothing copies them back. In 2.01 the label edited the tank's name in place.
   - The names are also no longer centred, and a 20-character name is not NUL-terminated
     (strncpy).
7. **Owner page callsign overflow fixed.** The second callsign field (0x49f62c) now allows
   0x14 characters. In 2.01 it allowed 0x20 into the 0x18-byte `g_szOwnerCallsign`.
8. **Message boxes use the new Text widget** (0x41e8a0, 0x41ea40, 0x41ebd0). They look the same:
   Fixedsys 9, white (timed boxes) or yellow (modal and Yes/No), word-wrapped.
9. **Address prompt title leaks (minor).** `AskAddress` (0x41f190) now copies the title with
   StrDup into a Text without `TEXT_OWNTEXT`, so the copy is never freed (a few bytes per
   prompt). The edit line is a TextField, magenta, Arial 15.
10. **Teams list highlight offset (QUIRK).** The teams' List (0x424ba0) kept 2.01's position
    (0x85, 0x1a8), but 2.03 moved its buttons to (0x88.., 0x1a6). The brains list moved with
    its buttons.
11. **Single-player results go through the Blast Net code (regression, crash risk).**
    ShowResults (results.cpp) calls `NetReportResults` (0x434820) on every round end. That
    function tests only `g_bHost` and calls the server interface without a NULL test. See
    changes-C. The WIN11 build skips it when there is no server.

## Not visible

- `ShowMessageModal` (0x41ea40) starts with `Trace("AlertDialog\n%s", text)` (Trace is empty).
- `ChatEnter` (0x421e50) lost 2.01's "Send Chat" trace.
- `SlotsPoll` (0x421760) traces "HOTSEAT-UPDATE %d/%d" on every call and sets each title's
  colour to white.
- Session info texts: `EnumPlayersCb` (0x420650), `HostInfoPoll` (0x420690) and `JoinInfoPoll`
  (0x4207e0) append with the new `StrCatf` (0x406280). 2.01 used sprintf with the buffer as its
  own argument. The text is the same.
- Load/Save dialogs (0x41cda0, 0x41d090): the name line is a TextField (Fixedsys 9, 0x20
  chars).
- The entry screen has 41 pages (`g_pEntryPage`, 0x49f638) and 41 buttons (`g_pEntryBtn`,
  0x49f4e0). 2.01 had 36 and 34.
- The 2.01 label array is split into `g_pEntryText[7]` (0x49f5f8) and `g_pEntryField[8]`
  (0x49f618). net.cpp uses Text[3]/[4] and Field[6]/[7] as the chat widgets.
- `InitPages` (0x4223e0) is no longer static; net.cpp calls it.
- Static-initialised sprites that are never used: two netplay.bmp rows (0x49f4a4, 0x49f4d8).
