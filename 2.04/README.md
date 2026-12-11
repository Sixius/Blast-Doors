# Blast Doors 2.04

The source of Blast Doors 2.04 (July 1999, "Network v2.04"), the last official release, rebuilt from the shipped `Blast.exe`. Its ReadMe still has "p2.02" in the header. Every module is written. Side by side with the original in a window, the two look and play the same.

The 2.1 fan patch in [`../2.1`](../2.1) is built from this source.

## The original exe

- `Blast.exe`, 442,880 bytes, MD5 `48167ae13c9abb1dbf4c204aa0a1fe27`. PE32, i386, GUI.
- It's 2.03 changed and relinked. 920 functions are unchanged and 91 differ only in constants. 170 changed, 15 are new and 5 are gone.
- The resources are byte for byte the same as 2.03's.
- The only data file that changed since 2.03 is `Art/Store.bmp`. The surviving copy also had a `Saves/Default.sav` from 2008 and an empty `Art/HelpDlg.bmp`, which aren't part of the release; see [../original/README.md](../original/README.md).

## How this source was made

As for 2.03: it began as the finished 2.03 source. The functions were paired with 2.03's (`../compare/match_203_204.tsv`), and the source was moved to the new addresses through an address map (`../compare/addrmap_203_204.tsv`, 76,733 addresses). The changed functions were then rewritten. The findings are in `notes/`: `changes-A.md` (widgets, front end, results), `changes-C.md` (network, settings, saves) and `changes-D.md` (game rules, store, battle).

## The source

| File | Range |
|---|---|
| widget.cpp | 0x401000–0x40563f |
| bignum.cpp, file.cpp, strutil.cpp | 0x405640–0x4065bf |
| shots.cpp … terrain.cpp (the game) | 0x4065c0–0x41831f |
| music.cpp, sound.cpp, ddraw.cpp, palette.cpp | 0x418320–0x41c9ef |
| dialogs.cpp | 0x41c9f0–0x41fb6f |
| text.cpp | 0x41fb70–0x4200df |
| entry.cpp | 0x4200e0–0x42696f |
| results.cpp | 0x426970–0x42790f |
| store.cpp | 0x427910–0x42f35f |
| title.cpp | 0x42f360–0x42fa4f |
| settings.cpp | 0x42fa50–0x430a1f, 0x43c770–0x43cedf |
| net.cpp | 0x430a20–0x4356df |
| panels.cpp | 0x4356e0–0x4394af |
| battle.cpp | 0x4394b0–0x43c76f |
| blast.cpp | 0x43cee0–0x43d70f |

As in 2.01 and 2.03, `build.bat` links the modules in the original order, because the order of the static initialisers decides which widgets get a font.

## Differences from the original

All of the 2.03 `WIN11:` changes carry over (see [../2.03/README.md](../2.03/README.md)). New in 2.04:

- Loading a save keeps this session's pointers for aim, loadout and the rest, not just the vtable. The original wrote raw heap pointers into its saves, so on Windows 11 a save crashes the game when it's loaded after a restart.
- A save whose size doesn't match its tank count is refused. That covers saves from 2.01, which have a smaller tank record and crash the original.
- The rankings heading checks for a NULL entry.
- The end-of-round score report keeps its NULL check, in case the server goes away mid-game.

About 140 original bugs are kept and marked `QUIRK:`.

## Tested

Against the original 2.04 exe on Windows 11, with the original's full-screen flag (0x458840) patched off so both ran in a window, and without a network. These are the same in both: the entry menu; the Help, Options, Load and Quit dialogs; every store tab, including the bank, where deposits, withdrawals and interest give the same numbers; and battles of 30 turns and more. The only visible difference is some text colour where the original draws GDI text onto 8-bit surfaces without a palette. The crashes loading saves were reproduced with the original and are gone in the reconstruction.

See [CHANGELOG.md](CHANGELOG.md) and [../PATCH-NOTES.md](../PATCH-NOTES.md#204-july-1999) for what 2.04 changed as a game.
