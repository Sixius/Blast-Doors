# Blast Doors 2.03

The source of Blast Doors 2.03 (June 1999, "Network v2.03"), rebuilt from the shipped `Blast.exe`. Every module is written, and a single-player game plays on Windows 11.

## The original exe

- `Blast.exe`, 440,832 bytes, MD5 `49290bbb2a3842128076c115060c3778`. PE32, i386, GUI.
- It's 2.01 changed and relinked. Of 2.01's functions, 899 are unchanged, 13 differ only in constants, and 190 changed. 50 were removed and 84 are new.
- Nearly every address moved. The widget library now comes first, at 0x401000–0x40563f.
- Settings are still in `Blast.ini`, but the `Home` key is gone and the settings are now saved when you quit. The only new art file is `Art/netplay.bmp`. The Help dialog wants `Art/HelpDlg.bmp`, which 2.03 doesn't ship.

## How this source was made

It started as the 2.01 source. `../compare/funcmatch.py` paired each 2.03 function with its 2.01 counterpart (`../compare/match_201_203.tsv`). `../compare/addrmap.py` aligned the disassembly of the two exes into a map of 71,426 addresses (`../compare/addrmap_201_203.tsv`). `../compare/retag.py` then moved every address in the source to its 2.03 value. The changed and new functions were rewritten, and the addresses the map couldn't place (`notes/retag-unmapped.txt`) were fixed afterwards.

The findings are written up by area in `notes/`, with addresses:

- `changes-A.md`: widgets and helpers
- `changes-B.md`: screens, dialogs, sound, music and the entry screen
- `changes-C.md`: settings, network and start-up
- `changes-D.md`: the game itself

## The source

| File | Range | Notes |
|---|---|---|
| widget.cpp | 0x401000–0x40563f | new widgets: `Text`, `TextField` and `ScrollBar` replace 2.01's `Label` |
| bignum.cpp | 0x405640–0x405e4f | unchanged |
| file.cpp | 0x405e50–0x4061ef | file wrappers, `LoadTextFile`, GDI text helpers |
| strutil.cpp | 0x4061f0–0x4065af | adds `StrCopyN`, `StrCatf`, `StrInsertf` |
| shots.cpp … world.cpp | 0x4065b0–0x412c0f | the game rules, unchanged |
| round.cpp | 0x412c10–0x4132af | |
| present.cpp, effects.cpp, render.cpp, terrain.cpp | 0x4132b0–0x4182df | |
| music.cpp, sound.cpp, ddraw.cpp, palette.cpp | 0x4182e0–0x41c9af | only the addresses changed |
| dialogs.cpp | 0x41c9b0–0x41fb3f | the new Help dialog (`ShowHelpDialog` 0x41f7b0) |
| text.cpp | 0x41fb40–0x4200cf | |
| entry.cpp | 0x4200d0–0x42694f | 41 pages, the Online Demolition League |
| results.cpp | 0x426950–0x4278cf | reports the score to Blast Net |
| store.cpp | 0x4278d0–0x42f26f | |
| title.cpp | 0x42f270–0x42f95f | |
| settings.cpp | 0x42f960–0x43091f, 0x43c580–0x43ccef | in two parts; the cheat codes come after the battle in the link order |
| net.cpp | 0x430920–0x43558f | Blast Net version 2003: chat, rankings, score reports |
| panels.cpp | 0x435590–0x4392cf | |
| battle.cpp | 0x4392d0–0x43c57f | |
| blast.cpp | 0x43ccf0–0x43d51f | |

`OptionsClick` (0x42e510) stays in entry.cpp, where it was in 2.01, even though its address now falls inside the store. As in 2.01, `build.bat` links the modules in the original order.

## Differences from the original

All of 2.01's `WIN11:` changes carry over (see [../2.01/README.md](../2.01/README.md)). New in 2.03:

- Text boxes delete their clip region and scroll lists delete their brush. In the original, both leaked on every draw.
- The text height and scroll position of a text box start at 0.
- `LoadTextFile` checks its allocation and closes its file.
- The score report at the end of a round is skipped when there's no server. The original crashed there at the end of every single-player round.
- Server chat is printed with `"%s"` instead of being used as the format string. The rankings list is limited to 20 entries, and the ranking line's index is checked.

About 140 original bugs are kept and marked `QUIRK:`.

## Tested

On Windows 11, windowed, without a network: the title, the entry menu and its settings, network and hot-seat pages, the Help dialog, the store, and battles with computer players. Blast Net, IPX, TCP and modem play are untested, and so is the League page, which needs the old server.

See [CHANGELOG.md](CHANGELOG.md) and [../PATCH-NOTES.md](../PATCH-NOTES.md#203-june-1999) for what 2.03 changed as a game.
