# Blast Doors 2.01: changelog

What changed from 1.1b, and how the reconstruction differs from the original exe. [PATCH-NOTES.md](../PATCH-NOTES.md#201-blast-doors-may-1999) has the full list, including the bugs. For other versions, see [../CHANGELOG.md](../CHANGELOG.md).

## 2.01 (13 May 1999)

A new program, written from scratch in C++ for DirectX 5. This build shows "Network v2.01" but was released as 2.02: see [2.01 or 2.02?](../CHANGELOG.md#201-or-202). Its `ReadMe.txt` is headed "p2.02", and 2.03 and 2.04 ship it unchanged.

New:

- Network play for up to eight tanks over DirectPlay (IPX, TCP/IP, modem, serial) and through the Blast Net lobby server, with chat. If the host leaves, another player takes over.
- Hot seat: any slot can be a human or the computer.
- 51 weapons instead of 20, including landmines, mud, decoys, Doomsday and eight Weapon Designer slots for weapons of your own. 20 supplies instead of 12. The 6 upgrades became 36 devices.
- The bunker, where you raise your tank's stats yourself.
- Prestige can be bought and sold, and it decides what the store stocks.
- Critical hits, radiation and gravity.
- 13 terrain styles, with crates, mines and villages.
- Auto-shop modes for human players.
- Computer players use supplies, jump, and offer and accept truces.
- A random song from `Music\*.mid`, so you can add your own.

Changed:

- Tanks start weaker, and every shot rolls against the tank's computer stat, so shots can miss.
- Scoring was reworked, and prices are computed from each weapon's stats.
- The folders are now `Art`, `Music`, `Quips`, `Text` and `Waves`, and `blast.cfg` became `Blast.ini`.

The ReadMe admits two problems: "The help function does not operate" and "Warehouse has bugs related to designer weapons". The code shows more. Settings are never saved, the store forgets your order, the music stops after one song, and the entry screen quits without asking. Warehouse Baffles does nothing, three critical hits only print their message, and saved games contain memory pointers.

## The reconstruction

Every module is written. A full single-player game plays on Windows 11. The network code is written, but it couldn't be tested. `build.bat` links the modules in the original order, because otherwise some widgets get a different font.

The differences from the original exe are marked `WIN11:`, and `build.bat original` leaves them out:

- It opens in a window. The work surfaces get the game palette, so text drawn on them has the right colours.
- Several overflows are fixed. Label text gets room for the cursor that the original wrote past its end. A tank can't be pushed past the edge of the map. Defences no longer reads past the pen table. Three `sprintf` calls no longer write into their own source buffer.
- Settings and saves: `Home=` no longer overwrites the ini path. `BlastNet=` and the callsign have room for longer values. The save-name buffers are big enough for what the dialog copies. A loaded save keeps this build's vtable pointer.
- DirectPlay is looked up at run time, so the game starts without it. Network input is bounds-checked. The server connection no longer leaks its event handles.

About 125 original bugs are kept on purpose and marked `QUIRK:`.
