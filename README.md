# Blast Doors: source reconstruction

Blast Doors is an artillery game for Windows 95 by Fred's Friends, Inc., released between 1997 and 1999. You buy weapons in a warehouse and then lob them at up to seven other tanks on a 3D landscape. The source code was never published. The last version came out in July 1999, and the developer's site and the Blast Net lobby server have been gone for a long time.

This is a game preservation project. Old Windows games quietly stop working as the system changes under them. Without source code, there's nobody left to fix them. So this repository rebuilds the source of Blast Doors from the shipped executables, so the game can be studied, kept running and passed on. It also keeps every original release I could find, from 1.0 to 2.04. And it contains an unofficial update, 2.1, which makes 2.04 pleasant to play on a current PC.

It's an unofficial fan effort, not affiliated with Fred's Friends, and made for love of the game rather than profit. Blast Doors was made by Elden Bishop and Fred Haslam (coding and design), Ted Galaday and Ami Witt (artwork) and Mike Clemmons (music), and published by Fred's Friends, Inc. See [Credits](#credits).

<p align="center">
  <img src="docs/order.png" width="49%" alt="The Ordering Form, where you buy weapons between rounds">
  <img src="docs/battle.png" width="49%" alt="A battle: four tanks on a cratered 3D landscape, with the aiming panel below">
</p>

<p align="center"><em>The Ordering Form, and a battle in progress (2.1 fan patch)</em></p>

| Folder | What it is |
|---|---|
| [`1.1b/`](1.1b/) | Blast Doors 1.1b, September 1997. The last version of the original shareware game, DirectX 3. |
| [`2.01/`](2.01/) | Blast Doors 2.01, May 1999. A rewrite in C++ with network play, DirectX 5. Released as 2.02, although the program says 2.01: [why](CHANGELOG.md#201-or-202). |
| [`2.03/`](2.03/) | Blast Doors 2.03, June 1999. |
| [`2.04/`](2.04/) | Blast Doors 2.04, July 1999. The last official release. |
| [`2.1/`](2.1/) | **The 2.1 fan patch**, built on 2.04. |
| [`original/`](original/) | The original releases themselves, with their art, music, sounds and texts. This includes 1.0 and 1.1a from summer 1997, which have no reconstructed source. |
| [`website/`](website/) | The game's old web page on Fiends.com, saved from the Wayback Machine. |
| [`docs/bugs.doc`](docs/bugs.doc) | The developers' own list of bugs and ideas from 1997 and 1998, while they were making the network version. A Word file from [their site](https://web.archive.org/web/19991008142252/http://www.ffiends.com:80/blast/bugs.doc). |

The first four folders are faithful reconstructions. They keep the original behaviour, bugs included, and change only what has to change for the game to run on Windows 10 and 11. All new work goes into 2.1.

## Nearly lost

Parts of Blast Doors are close to being lost media. The only copies of 2.02 and 2.03 I could find online are in the Wayback Machine, and 1.0 turned up on just two old shareware CDs. Some versions seem to be gone: the real 2.01 from October 1998, five small updates, and the network test versions from 1997 and 1998.

If you have an old CD, hard drive or download folder with any of these, please open an issue. The full list is [here](original/README.md#whats-missing).

## Just want to play?

Download **`BlastDoors-2.1.zip`** from the [Releases page](https://github.com/Sixius/Blast-Doors/releases), unzip it and double-click `Blast.exe`. It's the whole game, and there's nothing to install. The [2.1 README](2.1/README.md#installing) has the details.

The original 1.0, 1.1a, 1.1b, 2.01, 2.03 and 2.04 are on the same page, exactly as they were released. They're there for the record: they were made for Windows 95 and don't run well on a modern PC.

## How it was done

Each version was decompiled with Ghidra. Then every function was rewritten as readable C++ and tested against the original exe until the two behaved the same. Most of that work was done with an AI model; see [AI disclosure](#ai-disclosure) below. One function in the source matches one function in the exe, in the same order. Each carries its original address as a comment, `// 0x41bc20`, so you can always find the machine code it came from.

Versions 2.03 and 2.04 started as copies of the previous version's source. Their functions were matched against the older exe (see [`compare/`](compare/)), and only the changed ones were rewritten. That comparison also gave the first real list of what changed in each release, because the developers only ever published a few lines: see [PATCH-NOTES.md](PATCH-NOTES.md).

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

Each build also makes a `play` folder next to the exe (`build\play`), with the game data from [`original/`](original/) and the new `Blast.exe`. Run the game from there. Your saves and settings in it survive the next build.

If you only want to check that the code compiles, `set BD_COMPILE_ONLY=1` skips the resources and the link.

`python tools\make_release.py` packs the downloads on the Releases page into `dist\`. Build 2.1 first.

## Network play

Network play needs DirectPlay, which Windows 10 and 11 still include as an optional feature. Direct TCP/IP games work. Blast Net doesn't, because its server no longer exists.

## A letter from Fred

In 2015 Fred Haslam, one of the game's two programmers, wrote on Fiends.com that he could no longer maintain the site. Among the things he wanted to do instead:

> Provide all game source code under the apache 2.0 license ( free with attribution )

The letter is about all of the Fred's Friends games and doesn't name Blast Doors. It's a wish rather than a licence, but it's the spirit this project is made in, and the reason its own code uses the same licence. Read the [whole letter](docs/letter-from-fred.txt), or see it on the [archived page](https://web.archive.org/web/20191028041951/http://www.fiends.com/).

## The old website

Blast Doors had its own page on Fiends.com, the later home of Fred's Friends. The site is gone, so I saved the page from the Wayback Machine, with its screenshots, the registration page and the page for the network version's testers. They're in [`website/`](website/), and its [README](website/README.md) says where every file came from.

<p align="center">
  <a href="docs/website-full.png"><img src="docs/website.png" width="600" alt="The top of the old Blast Doors web page, with the title picture, a note from Fred and the story of the game"></a>
</p>

<p align="center"><em>The top of the page as it was in 2013. Click it to see the whole page.</em></p>

To see the page as it was, download the repository and open `website/index.html`, or look at the [archived copy](https://web.archive.org/web/20130928132607/http://www.fiends.com/Index/Blast.jsp) from 2013.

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

The 1.x versions were distributed as shareware by Sticksoft Corporation. The ReadMe of 1.1a and 1.1b thanks the players AramYs, Bobby, Dave Knapik, Matt Phillips and Lawrence Wegner.

Every function in this repository exists because they wrote it first. The reconstruction only puts their design back into readable form. All the gameplay, the weapons, the jokes in the news ticker and the taunts are theirs.

Also used: [Ghidra](https://ghidra-sre.org/) for decompiling, and the music player in the game is based on Microsoft's MSTRCONV sample from the Win32 SDK.

## Licence

The code in this repository is released under the [Apache License 2.0](LICENSE). See [NOTICE](NOTICE).

The licence doesn't cover Blast Doors itself. Its name, the original files in `original/` and the `src/res` folders, the old web page in `website/`, `docs/bugs.doc` and Fred's letter belong to Fred's Friends, Inc. (FFIends.com) and their authors. The original releases are passed on unmodified under the `VENDOR.DOC` that came with them. [NOTICE](NOTICE) has the details. If you hold rights to Blast Doors and want something changed or taken down, please open an issue.
