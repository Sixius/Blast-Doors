# Blast Doors: source reconstruction

Blast Doors is an artillery game for Windows 95 by Fred's Friends, Inc., released between 1997 and 1999. You buy weapons in a warehouse and then lob them at up to seven other tanks on a 3D landscape. The source code was never published. The last version came out in July 1999, and the developer's site and the Blast Net lobby server have been gone for a long time.

This is a game preservation project. Old Windows games quietly stop working as the system changes under them. Without source code, there's nobody left to fix them. So this repository rebuilds the source of every version of Blast Doors that survives, from the shipped executables, so the game can be studied, kept running and passed on. It also contains an unofficial update, 2.1, which makes 2.04 pleasant to play on a current PC.

It's an unofficial fan effort, not affiliated with Fred's Friends, and made for love of the game rather than profit. Blast Doors was made by Elden Bishop and Fred Haslam (coding and design), Ted Galaday and Ami Witt (artwork) and Mike Clemmons (music), and published by Fred's Friends, Inc. See [Credits](#credits).

<p align="center">
  <img src="docs/order.png" width="49%" alt="The Ordering Form, where you buy weapons between rounds">
  <img src="docs/battle.png" width="49%" alt="A battle: four tanks on a cratered 3D landscape, with the aiming panel below">
</p>

<p align="center"><em>The Ordering Form, and a battle in progress (2.1 fan patch)</em></p>

| Folder | What it is |
|---|---|
| [`1.1b/`](1.1b/) | Blast Doors 1.1b, September 1997. The original shareware game, DirectX 3. |
| [`2.01/`](2.01/) | Blast Doors 2.01, May 1999. A rewrite in C++ with network play, DirectX 5. |
| [`2.03/`](2.03/) | Blast Doors 2.03, June 1999. |
| [`2.04/`](2.04/) | Blast Doors 2.04, July 1999. The last official release. |
| [`2.1/`](2.1/) | **The 2.1 fan patch**, built on 2.04. |

The first four are faithful reconstructions. They keep the original behaviour, bugs included, and change only what has to change for the game to run on Windows 10 and 11. All new work goes into 2.1.

## Just want to play?

Download **`BlastDoors-2.1.zip`** from the [Releases page](https://github.com/Sixius/Blast-Doors/releases). It holds the new `Blast.exe` and a `How to play.txt`. Put `Blast.exe` in your Blast Doors 2.04 folder and double-click it. You need your own copy of Blast Doors 2.04, because the game's pictures, sounds and music aren't included. The [2.1 README](2.1/README.md#installing) has the details.

## How it was done

Each version was decompiled with Ghidra. Then every function was rewritten as readable C++ and tested against the original exe until the two behaved the same. Most of that work was done with an AI model; see [AI disclosure](#ai-disclosure) below. One function in the source matches one function in the exe, in the same order. Each carries its original address as a comment, `// 0x41bc20`, so you can always find the machine code it came from.

Versions 2.03 and 2.04 started as copies of the previous version's source. Their functions were matched against the older exe (see [`compare/`](compare/)), and only the changed ones were rewritten. That comparison also gave the first real list of what changed in each release, which the developers never published: see [PATCH-NOTES.md](PATCH-NOTES.md).

A few markers in the source:

- `// 0xADDR`: the function's address in the original exe.
- `QUIRK:` an original bug or oddity, kept on purpose.
- `WIN11:` a change from the original, for example a buffer overflow, a crash on a modern system, or a leak. Building with `BD_ORIGINAL` defined compiles the original code instead.
- `FAN:` a change in the 2.1 fan patch.

The reconstructions open in a window. The originals only ran full-screen in 256 colours, which works badly on modern Windows.

## Building

You need the Visual Studio Build Tools with the C++ x86 compiler and a Windows SDK. `vcenv.bat` finds them. Every folder has its own `build.bat`:

```
cd 2.04
build.bat            rem build\Blast.exe, windowed, with the WIN11 fixes
build.bat original   rem build\original\Blast.exe, full-screen, as the original
```

The resources inside the exe (cursors, the palette, colour tables) are part of the original game, so they aren't in this repository. Before your first build, extract them from your own copy of that version's `Blast.exe` (for 2.1, use 2.04's):

```
python -I tools\extract_rsrc.py <path>\Blast.exe build\rsrc\res
copy build\rsrc\res\* src\res\
```

Keep the repository's `src\blast.rc`, because the extractor writes its own copy next to the resources. If you only want to check that the code compiles, `set BD_COMPILE_ONLY=1` skips the resources and the link. The CI build does that.

## Playing

There's no game data here either. To play, put the built `Blast.exe` in a folder with the data files of the same version (`Art`, `Music`, `Quips`, `Text`, `Waves` and `Blast.ini`) from your own copy of the game. The [2.1 README](2.1/README.md) explains it step by step.

Network play needs DirectPlay, which Windows 10 and 11 still include as an optional feature. Direct TCP/IP games work. Blast Net doesn't, because its server no longer exists.

## More

- [CHANGELOG.md](CHANGELOG.md): the release history.
- [PATCH-NOTES.md](PATCH-NOTES.md): what every release changed and broke, worked out from the code.
- [CONTRIBUTING.md](CONTRIBUTING.md): how changes are kept apart per version.
- Each version folder has a README about its exe and its reconstruction, a CHANGELOG, and `notes/` with the findings by address.

## AI disclosure

This project was reverse engineered with the help of AI. Anthropic's Claude did most of the analysis and writing: reading the decompiled code and disassembly, naming functions and data, rewriting each function as C++, comparing versions, testing builds against the original exes, and drafting the documentation. A person directed the work, decided what the project should be and how faithful it should stay, playtested every version, and reviewed the results.

What that means for you:

- The source is a reconstruction, not the original code. It was checked against the original exes by testing and by comparing behaviour, but not every path could be tested. Network play in particular is untested. There will be mistakes.
- Names of functions, variables and structures are educated guesses. Only the addresses come from the exe.
- The patch notes and changelogs were worked out from the code, not from the developers. Where something was only read from the code and never seen in play, the docs try to say so.

If you find something wrong, please open an issue, ideally with the address (`// 0x...`) of the function involved.

## Credits

**Blast Doors** © 1997–1999 Fred's Friends, Inc. As the game's own credits screen puts it:

| | |
|---|---|
| Coding & Design | Elden Bishop, Fred Haslam |
| Artwork | Ted Galaday, Ami Witt |
| Music | Mike Clemmons |

Version 1.1b was distributed as shareware by Sticksoft Corporation. Its ReadMe thanks the players AramYs, Bobby, Dave Knapik, Matt Phillips and Lawrence Wegner.

Every function in this repository exists because they wrote it first. The reconstruction only puts their design back into readable form. All the gameplay, the weapons, the jokes in the news ticker and the taunts are theirs.

Also used: [Ghidra](https://ghidra-sre.org/) for decompiling, and the music player in the game is based on Microsoft's MSTRCONV sample from the Win32 SDK.

## Licence

The code in this repository is released under the [Apache License 2.0](LICENSE). See [NOTICE](NOTICE).

Blast Doors itself (its name, art, music, sounds and text) belongs to its copyright holders, and the licence doesn't cover it. This repository contains none of the original game files. If you hold rights to Blast Doors and want something changed or taken down, please open an issue.
