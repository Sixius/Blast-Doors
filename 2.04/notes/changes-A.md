# 2.03 -> 2.04 changes: widgets and front end

Area:
- The widget library and helpers, 0x401000-0x4065bf: widget.cpp/widget.h, bignum.cpp,
  file.cpp, strutil.cpp and the GDI text helpers.
- The front end, 0x418320-0x42790f: music.cpp, sound.cpp, ddraw.cpp, palette.cpp,
  dialogs.cpp, text.cpp, entry.cpp and results.cpp.
- title.cpp, 0x42f360-0x42fa4f.
- crt.cpp.

All addresses are 2.04 addresses.

How this was checked:
- Every function in the work list for these files was diffed against 2.03.
- Vtable-only functions were matched by comparing the 2.03 and 2.04 vtables slot by slot.
- Data tables (sprite rectangles, colour tables, strings) were compared byte for byte.
- Most functions that the work list calls "changed" differ only in addresses, register choice
  or instruction order. These are listed under "Not visible" only where that helps.
- Screens were compared pixel by pixel against a windowed copy of the original 2.04 exe. That
  copy is the shipped exe with only the full-screen flag (0x458840) patched. Claims checked
  that way are marked "(tested)". The method and its limits are described at the end.

## Player-visible

1. **New Quit confirmation.**
   - `ConfirmQuit` (0x41ebf0, new) asks "Are you SURE / you want to QUIT?" in the Yes/No box.
   - It is used by:
     - the Options dialog's Quit button (`OptsQuitClick` 0x41e170);
     - the results screen's Quit button (`QuitClick` 0x4278c0);
     - the store's Quit button (0x42e5a0, store.cpp).
   - In 2.03 all three quit at once.
   - On the results screen it asks only while rounds remain. After the last round, and with
     unlimited rounds (-1), it still quits without asking.
   - (tested: the results screen with rounds left shows the box, identical to the original.)
2. **The bank pays interest.**
   - `ScoreRound` (0x427580) adds 1% of each tank's bank balance after every round:
     `bank += (bank + 50) / 100`, that is, 1% rounded to the nearest dollar.
   - The bank field (+0x7c in the Tank, which grew to 0x94 bytes) is new in 2.04. See
     changes-D for the store's Militech Banking Service.
   - The interest is paid in the place loop, after the round bonus. There is no cap.
3. **Cheat codes work on the results screen.** `ResultsWndProc` (0x426e20) passes WM_CHAR to
   `CheatKey`, as the battle screen does. In 2.03 typing there did nothing.
4. **Blast Net round report moved.**
   - `ShowResults` (0x426d50) no longer calls `NetReportResults`. `ScoreRound` calls it
     instead, as its last step.
   - The report now carries each slot's round total (`g_nRoundTotal`, 0x49fdf0, the results
     screen's "Total" column). Before 2.04 that was a static of results.cpp.
   - Together with net.cpp's new `g_bHost && g_bLobby` test (changes-C), this fixes the 2.03
     regression in which single-player and hot-seat games called the Blast Net server.
5. **Message boxes:** the text area of the OK and Yes/No boxes (`s_sprOkayText`, 0x49ee10)
   starts 3 pixels higher and is 100 pixels tall (2.03: 125). Long messages wrap into a
   shorter box. (tested: the Quit confirmation matches the original.)
6. **Title and menu version string:** "Network v2.04" (0x456718). 2.03 showed "Network v2.03".
7. **League rankings page (Blast Net):**
   - The list is drawn in Fixedsys 9 (2.03: Arial 12).
   - `ServerRankLine` (0x422930) reads all three fields of entry i-1. 2.03 took the first
     number from entry i, which is the wrong player and, on the last line, past the received
     ones. 2.04 fixed this together with RecvRankList (net.cpp).
   - The short "n - name" form is used for list 8. In 2.03 it was used for list 0, the chat
     region's players.
   - QUIRK: `g_nRankMode` starts at 10. The heading table (0x4569f8) has entries 0-9 and then a
     NULL, so drawing the list before any request would `strcpy` from address 0. The WIN11 build
     shows an empty heading instead.
8. **Network menus:**
   - The lower buttons of the network menus (buttons 25-27) use a new netplay.bmp sprite
     (`s_sprNetBtnBottom`, 0x49fb90, at (0x1ca, 0x9a)). They are drawn 2 pixels lower (y 0xae;
     2.03: 0xac, from plates.bmp).
   - Join (button 11) is 1 pixel higher (y 0x73).
9. **Join page sliders moved and resized** (on the unchanged netplay.bmp):
   - Radiation: sprite (0x122, 0x41, 0x1e, 0x80) at (0x136, 0x55).
   - Max players: (0x16d, 0x3f, 0x1e, 0x70) at (0x181, 0x53).
   - Gravity: (0x12a, 0xe3, 0x7e, 0x19) at (0x13e, 0xf7).
10. **Text boxes start scrolled to the top.** All three `Text` constructors (0x402c60, 0x402cc0, 0x402d10)
    now clear `scrollY`. In 2.03 it was left to whatever the heap held.
11. **Text search fix.** `StrFind` (0x4064f0) handles a '\r' inside a partial match: it backs
    up by the number of characters really matched. 2.03 backed up one character too few after
    a '\r', so it could miss a match. The old quirk that "aab" does not find "ab" (no back-up
    after a partial match) is kept, except where a '\r' came just before the partial match.
12. **LoadTextFile checks its allocation again.** `LoadTextFile` (0x405fc0) returns NULL when
    malloc fails, as 2.01 did. 2.03 wrote through NULL. The file is still left open. The WIN11
    build closes it.
13. **Shipped data:** `Art/HelpDlg.bmp` still isn't shipped in 2.04 (my copy had a 0-byte file, added later). So the Help dialog
    still opens with no picture: only the text and an invisible close button (tested: identical
    to the original). `store.bmp` changed. `netplay.bmp`, `plates.bmp`, `entry.bmp`,
    `OkayDlg.bmp` and `final.bmp` did not.

### 2.03 regressions in this area

| 2.03 regression | 2.04 |
|---|---|
| Text::Draw leaks a clip region per draw (0x402e30) | **kept**; WIN11 deletes it |
| ScrollList::Draw leaks the selection brush (0x401be0) | **kept**; WIN11 deletes it |
| TextField cursor blink does not mark the field dirty (0x4030b0) | **kept** |
| LoadTextFile writes through NULL on a failed malloc (0x405fc0) | **fixed** (the handle still leaks) |
| Text constructors leave scrollY unset | **fixed**; textH is still unset (WIN11 clears it) |
| StrFind '\r' back-up | **fixed** |
| Single-player results call the Blast Net server | **fixed** (with changes-C) |
| Hot-seat names typed on the slots page are never copied back to the tanks | **kept** (the buffers 0x49eee0 are referenced only by their initialiser) |
| AskAddress copies the title without TEXT_OWNTEXT (a small leak) | **kept** |
| Teams list highlight at the 2.01 position (0x85, 0x1a8) | **kept** |

## Not visible

- **Widget layout:** the base `Widget` is still 0x25 bytes. `Text` and `TextField` lost their
  unused second colour, so they shrank by 4 bytes:
  - Text: text +0x25, color +0x29, textH +0x2d, scrollY +0x31, flags +0x35, font +0x39; size
    0x3d.
  - TextField: text +0x25, maxLen +0x29, color +0x2d, multiline +0x31, font +0x32, onEnter
    +0x36; size 0x3a.
  - `Text::SetStyle` (0x402e10) and `TextField::SetStyle` (0x403080) lost their colour2
    parameter.
- **Debug traces removed.** `Trace` (0x403ba0) is empty in every version. The calls removed
  in 2.04:
  - ddraw: RestorePrimarySurface (0x41a870).
  - dialogs: "AlertDialog" (ShowMessageModal).
  - text: the two PickLastWords traces (0x41fc40).
  - entry: PREPARE STORE (twice), playerIndex (twice) and HOTSEAT-UPDATE.
  - results: "Prepare Final".
- **Code moved by the linker:**
  - Several widget functions now come in a different order.
  - Callbacks moved within dialogs.cpp: OptsQuitDone 0x41e1b0, CloseLoadDialog 0x41d4f0,
    YesNoDone 0x41ee60, CloseAddrDialog 0x41f460, HelpClosed 0x41f9d0.
  - The sources follow the 2.04 address order.
- **Entry start of a round.** The set-up's Begin and the results screen's store message now
  call two new round.cpp functions: 0x412d00, a wrapper, and 0x412d10, the round reset. 2.03
  had one StartRound. See changes-D.
- **Codegen-only differences:** ddraw 0x41b680, 0x41bb40, 0x41bc60; dialogs 0x41cde0,
  0x41d0d0, 0x41dc70, 0x41f1b0, 0x41f7e0 (offsets and sizes only).
- **Unchanged apart from addresses:** bignum.cpp, crt.cpp, music.cpp, sound.cpp, title.cpp
  and palette.cpp. `PlayTech9IfQuiet` is at 0x43d5e0 (blast.cpp). Music's write-only
  "reached the end" flag is at 0x49e86c.

## Screen comparison with the original 2.04

Method:
- Both exes ran windowed from copies of the game folder.
- They were driven only with messages posted to the game's own window, and captured with
  PrintWindow.

Results:
- Identical: the entry menu, the Help dialog, the Options dialog, and the Load dialog (apart
  from the title bar, which shows window focus).
- Results screen and Quit confirmation: same layout, text and box. Two kinds of difference:
  - **GDI colours.** The windowed original draws GDI text and frames onto 8-bit surfaces that
    have no palette attached, so Windows maps those colours to the wrong palette entries. The
    names on the results screen come out yellow instead of light grey, and list highlight
    frames come out magenta or white instead of orange.
  - The reconstruction gives its work surfaces the game palette (a WIN11 change, since 2.01).
    So these colour differences are expected, and they are not reconstruction errors.
- **Set-up page callsign font: a real difference.**
  - The original draws the "HELLO MY NAME IS" callsign field in the DC's default (System)
    font. The reconstruction uses Arial 12.
  - Cause: static initialisation order. In the original, the fonts are created by blast.cpp's
    initialisers (around 0x43cf96), which run after entry.cpp's (0x4200e0-0x42696f), because
    the CRT runs initialisers in link (address) order. So every widget constructed statically
    captured `g_hfArial12 == NULL`. `SelectObject(hdc, NULL)` fails and the text keeps the
    default font. Widgets that get a font later through SetStyle are not affected.
  - The reconstruction's build.bat links blast.cpp second, so its fonts exist first.
  - A test build with blast.cpp moved to the end of the link line drew the callsign exactly as
    the original did.
  - This affects every statically built Text/TextField/Button that never gets a font
    assigned, in any module, not only the set-up page.
