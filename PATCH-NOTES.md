# Blast Doors: patch notes, 1.1b → 2.01 → 2.03 → 2.04

Fred's Friends never published full patch notes, so these were worked out from the code. Each release's `Blast.exe` was rebuilt as source and compared, function by function, with the one before it. The details, with addresses, are in `compare/changes-1.1b-2.01.md`, `2.03/notes/changes-*.md` and `2.04/notes/changes-*.md`.

Most of this was read from the code. Items marked **(tested)** were also checked by playing: the reconstruction, and for 2.04 the original exe as well. The network features couldn't be tried, because the Blast Net server is gone.

| Version | Date | In one line |
|---|---|---|
| 1.1b | Sep 1997 | The original game (DirectX 3) |
| 2.01 | May 1999 | a full C++ rewrite with networking, 51 weapons and a new economy |
| 2.03 | Jun 1999 | Online Demolition League, a Help dialog, settings that save, and a rebuilt UI toolkit |
| 2.04 | Jul 1999 | Bank, Quit confirmations, AI targeting of decoys and crates, bug fixes |

The build called 2.01 here shows that number on screen but was released as 2.02: see [2.01 or 2.02?](CHANGELOG.md#201-or-202).

The earlier steps, 1.0 → 1.1a → 1.1b, were small. They're in the [1.1b changelog](1.1b/CHANGELOG.md).

---

## 2.01: Blast Doors (May 1999)

A ground-up rewrite. Almost every system was reimplemented, so treat this as a sequel rather than a patch.

### New
- **Network play** over DirectPlay: IPX, TCP/IP, modem, serial, and the **Blast Net** lobby server at www.FFIends.com.
  - Up to 8 tanks, with chat and host migration.
- **Hot seat:** several humans at one computer. Any slot can be human or computer.
- **Arsenal grows from 20 weapons to 51:**
  - landmines (Brick, Brick Layer, Brick Yard);
  - mud weapons;
  - more napalms;
  - decoys and scatter jumpers;
  - Doomsday;
  - 8 **Weapon Designer** slots, where you build your own weapon.

  HoloJumpers are gone.
- **Supplies:** 12 become 20.
- **Upgrades:** 6 become 36 "devices" with real effects: shield, EMP and fire damage-reduction sets, Handyman repair, anti-missile defences (AAG, ABL), score-boosting broadcast devices, and more.
- **Bunker:** you raise your tank's stats yourself. They no longer grow each round.
- **Prestige** can be bought and sold, and the store's stock is limited by prestige.
- **Critical hits, radiation** (+50 per death; at the limit, survivors lose their bonus), **gravity** (1-21).
- **13 terrain styles** with crates, unowned mines and villages. 1.1b had one style.
- **Auto-shop** modes for humans: Random, Conservative, Offensive, Defensive.
- **The AI:**
  - uses supplies;
  - jumps;
  - offers and accepts truces;
  - drops napalm into valleys and big blasts into crowds;
  - gangs up harder on one target.
- **Music:** a random song from `Music\*.mid`, so you can add your own.
- **Cheats:** typed in the store too, free, and case-insensitive. There are many new codes. They are off in network games.

### Changed
- **Tanks start weaker:** stats 50/50/80/20 instead of 75/150/120/80.
- **Tanks now miss.** Each shot rolls against the computer stat, which makes about 1 miss in 5 at the start. 1.1b tanks were effectively perfect.
- **Scoring reworked:** prestige is 0-10 per round, with no bonus for shorter games.
- **Prices are computed** from each weapon's stats. Most familiar weapons cost more; Little Boy goes from 60 to 240.
- Folders renamed: `BD*` → `Art`, `Music`, `Quips`, `Text`, `Waves`. Settings move from `blast.cfg` to `Blast.ini`.

### Regressions (worked in 1.1b, broken or gone in 2.01)
- **Help doesn't work.** The Help button and F1 call an empty function, and the 14-page help viewer and its files were dropped. The ReadMe admits it.
- **Settings are never saved.** 2.01 comes without a `Blast.ini`, and the game only writes one when its `Home=` key matches the computer name. When it does write, it writes `Home==` and `BlastNet==`.
- **The store no longer remembers your order.** 1.1b kept it in `blast.cfg`.
- **Quit on the entry screen doesn't ask for confirmation.** 1.1b asked "Really Quit?".
- **Unlimited-round games:** the results screen loses its round and cash line, and Quit there doesn't ask.
- **Music stops after each song.** Nothing starts the next one, except a 1-in-32 chance on each mouse click in battle.
- **The radiation-limit default (600) is reset to 300** when a game starts.
- Cheats crash666/777/888 (move a shot in flight) and music808 were removed.

### New bugs in 2.01
- **Warehouse Baffles does nothing.** The warehouse damage check tests Segmented Armor instead, so Segmented Armor gives both protections. This lasts until 2.04.
- **Three critical hits only print text:** Reactor Meltdown, Power Couplings and Defenses Penetrated.
- **Weapon Designer:**
  - only available with a single local human;
  - the ones-digit down arrow for Power and EMP sets the value to 0;
  - the carry-limit check compares a weapon with itself;
  - the help text for classes 3 and 4 is swapped.
- **Divide-by-zero crashes:** a missing or empty `Text\quip.txt`, or an item with zero fame.
- **Saves store memory pointers,** so they only load in the same build (see 2.04).
- **The Load dialog's Delete button** deletes without asking.
- **The store leaks memory** on every update.
- **Blast.ini overflows:** a long `Home=` value overwrites the ini path.

---

## 2.03 (June 1999)

### New
- **Online Demolition League** (Blast Net page):
  - a chat region;
  - ranking lists: Most Kills or Top Score, for today, this week, this month or this year;
  - a list of players online.
- **Round scores are reported** to the Blast Net server. The server can also close a session.
- **Help dialog:** the Help buttons in the menu, store and battle open `Manual.htm` as scrollable text. F1 still does nothing.
- **Settings are saved** on exit. The `Home=` key is gone. A "shared copy" mode applies when the exe is started from a network share.
- **Network pages redrawn** on a new `netplay.bmp`.
- **New UI toolkit:** word-wrapped scrollable text boxes, multi-line entry fields and a scroll bar.

### Fixed
- 2.01's owner-callsign field overflow.
- The doubled `=` in saved ini keys.

### Unchanged
- No balance, AI, weapon or map changes. The cheat list is unchanged.

### Regressions and new bugs in 2.03
- **Crash at the end of every single-player or hot-seat round.** The new Blast Net score report runs even with no server and calls through a NULL pointer. Fixed in 2.04.
- **Help has no picture.** `Art/HelpDlg.bmp` isn't in the developers' 2.03 and 2.04 packages, so the dialog never gets its frame or a visible close button. **(tested)**
- **Graphics resource leaks:**
  - Text boxes leak a GDI region every time they are drawn. Screens that redraw every frame, such as Help, the network info and the store designer, can exhaust Windows 9x's GDI resources within minutes.
  - Scroll lists leak a brush.
  - Both are still in 2.04.
- **Weapon Designer names and descriptions can't be typed any more.** The boxes became read-only. Still in 2.04.
- **Hot-seat names typed on the slots page are thrown away.** Still in 2.04.
- **Rankings are wrong:** each line shows the next player's number, and a garbage second number. Fixed in 2.04.
- **Server chat text is used as a format string,** so a `%` can crash or garble the text. Still in 2.04.
- **An empty `BlastNet=` empties the server name,** and the game then saves it that way. The saving part is fixed in 2.04.
- The text cursor blink is unreliable.
- The teams list highlight is offset from its buttons.

---

## 2.04 (July 1999)

### New
- **Militech Banking Service** (store, last tab):
  - +500 and −500 buttons move money between cash and the bank.
  - The bank pays **1% interest per round**, with no cap. **(tested)**
- **Quit asks "Are you SURE you want to QUIT?"** in Options, the store and the results screen, while rounds remain. **(tested)**
- **The auto-buy systems and the Bunker are no longer shareware-locked.**
- **Computer players target crates, and are fooled by decoys:**
  - Before 2.04, Mark I Decoy, Hide'n'Seek, Scatter and Super Scatter had no effect on the AI.
  - Against a crate, the AI fires its biggest blast.
- **Cheat codes can be typed on the results screen.**
- **Scanner bars jitter** according to the scan error.
- **19 rewritten weapon descriptions,** replacing placeholders such as "Working...".
- The store header shows a Bank line, and the prestige/bank/auto-buy page was redesigned. **(tested)**

### Balance
- **Brick Yard** is now a Multi Strike: one shell that splits into 9 mines where it lands, slightly cheaper. In 2.03 it fired 9 separate shells.
- **Mud Ring** spreads its six mud balls in an even, tighter ring, and they pop up instead of being driven into the ground.

### Fixed
- The 2.03 single-player round-end crash.
- Rankings: correct numbers, and no more off-by-one.
- `BlastNet=` is no longer written back to the ini.
- **A dying tank can't be "killed" again** for extra kill credit.
- **The round ends right after the last death.** 2.03 played one extra turn.
- Network clients now count deaths and radiation.
- A crash on the ARM page between rounds.
- `sbullock` toggles back to normal speed.

### Regressions and bugs in 2.04
- **Loading a saved game crashes on modern Windows.** Saves store memory pointers that are only valid in the session that wrote them. On Windows 11, the original 2.04 crashes loading its own save after a restart. **(tested)**
- **Saves from 2.01 crash the game.** 2.01 uses a different tank size. **(tested)**
- **Saves from 2.03 are incompatible:** the tank grew by 4 bytes for the bank.
- **The rankings heading reads past its table.** It starts at an entry that doesn't exist, which is a likely crash on NT systems before the server's first answer. Not tested, because it needs Blast Net.
- Rankings no longer redraw when a list arrives.
- **Still present:**
  - from 2.01: no Help on F1, no remembered order, music stops after each song, Warehouse Baffles does nothing, and the Weapon Designer bugs;
  - from 2.03: GDI leaks, read-only designer names, lost hot-seat names, no Help picture, and the chat format-string bug.

---

## Regression tracker

| Problem | Introduced | 2.01 | 2.03 | 2.04 | Fan patch 2.1 |
|---|---|---|---|---|---|
| Help button does nothing | 2.01 | broken | fixed | fixed | — |
| F1 does nothing | 2.01 | broken | broken | broken | fixed |
| Help dialog has no picture or close button | 2.03 | — | broken | broken | fixed (drawn in code) |
| Settings never saved | 2.01 | broken | fixed | fixed | — |
| Store doesn't remember your order | 2.01 | gone | gone | gone | fixed (option) |
| Entry-screen Quit doesn't confirm | 2.01 | broken | broken | broken (Options Quit confirms) | fixed |
| Music stops after each song | 2.01 | broken | broken | broken | fixed (option) |
| Radiation default reset to 300 | 2.01 | broken | broken | broken | fixed (rules option) |
| Warehouse Baffles has no effect | 2.01 | broken | broken | broken | fixed (rules option) |
| Three critical hits do nothing | 2.01 | broken | broken | broken | fixed (rules option) |
| Weapon Designer arrow and limit bugs | 2.01 | broken | broken | broken | fixed |
| Saves hold memory pointers | 2.01 | broken | broken | broken (crashes on Win11) | fixed (new format) |
| Round-end crash without a server | 2.03 | — | broken | fixed | — |
| GDI leaks in text boxes and lists | 2.03 | — | broken | broken | fixed |
| Designer names can't be typed | 2.03 | — | broken | broken | fixed |
| Hot-seat names lost | 2.03 | — | broken | broken | fixed |
| Rankings off by one | 2.03 | — | broken | fixed | — |
| Chat format-string bug | 2.03 | — | broken | broken | fixed |
| Rankings heading past its table | 2.04 | — | — | broken | fixed |
| Saves from 2.01 crash | 2.04 | — | — | broken | fixed (refused with a message) |
| Loaded games skip a round | 2.01 | broken | broken | broken | fixed |
