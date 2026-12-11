# Release history

Fred's Friends never published full change lists, only a few lines on their [playtest page](https://web.archive.org/web/19991008152155/http://www.ffiends.com:80/boards/BDtesters/chat.stm). What's below comes from those, from the ReadMe files and manuals that shipped with each version, and from comparing each exe with the one before it. [PATCH-NOTES.md](PATCH-NOTES.md) has the details, including the bugs each release introduced and when they were fixed.

Every version folder also has its own CHANGELOG, which says how the reconstruction differs from the original exe.

| Version | Released | |
|---|---|---|
| [2.1](2.1/CHANGELOG.md) | 11 Dec 2026 | Fan patch on 2.04: a scalable window, smooth frame pacing, low CPU use, lost features restored, old bugs fixed, saves that work. |
| [2.04](2.04/CHANGELOG.md) | 22 Jul 1999 | The last official release. Adds the bank and Quit confirmations. Computer players go for crates and fall for decoys. Fixes the 2.03 crash at the end of each round. |
| [2.03](2.03/CHANGELOG.md) | 27 Jun 1999 | The Online Demolition League on Blast Net, a working Help dialog, settings that are saved, a new set of UI controls. |
| [2.02, called 2.01 here](2.01/CHANGELOG.md) | 13 May 1999 | The program shows "Network v2.01", but it was released as 2.02. See below. Rewritten in C++. Network play and hot seat, 51 weapons and 36 devices, the bunker, prestige trading, critical hits, radiation, gravity. |
| The real 2.01 | 8 Oct 1998 | No copy is known. It was `BD2_10-07-98.exe` on the developer's site. The playtest page says it added designer weapons to single-player games. Fix #4 followed on 27 October. |
| Network test versions | Dec 1997–Jul 1998 | No copy is known. The [first one I know of](https://web.archive.org/web/19980525201306/http://www.ffiends.com:80/blast/testers/chat.stm) is dated 16 December 1997. Hot seat arrived in May 1998, and the first Blast Net server in July. |
| [1.1b](1.1b/CHANGELOG.md) | 9 Sep 1997 | The last of the shareware originals for DirectX 3, distributed by Sticksoft. A small update of 1.1a. |
| [1.1a](1.1b/CHANGELOG.md#11a-1-july-1997) | 1 Jul 1997 | Fixes about a dozen crashes and hangs from 1.0, and completes the help texts. |
| [1.0](1.1b/CHANGELOG.md#10-16-june-1997) | 16 Jun 1997 | The first release. |

1.0 and 1.1a are in [`original/`](original/) as released. Only 1.1b and later have reconstructed source.

## 2.01 or 2.02?

The build this project calls 2.01 is really release 2.02. Its entry screen says "Network v2.01", and that's where the name used here comes from. But its ReadMe is headed "p2.02", and the developer's own [playtest page](https://web.archive.org/web/19991008152155/http://www.ffiends.com:80/boards/BDtesters/chat.stm) lists the same download, `BD2_5-13-99.exe`, as "BlastDoors 2.02 Full".

Fred Haslam also said so himself. On 12 May 1999, the day before the release, he [wrote on the testers' forum](https://web.archive.org/web/19990824171244/http://www.ffiends.com:80/FFI-cgis/board3.exe?BDtester%3F1):

> Version 2.02 use the new keys. Fix #5 will convert the version 2.01 into version 2.02.

He went on to say that 2.02 also fixes the save game bug and has an updated manual that lists all the weapons, supplies and devices. Most likely nobody updated the version text in the program.

There was an earlier, real 2.01. An [older capture of that page](https://web.archive.org/web/19990508115927/http://www.ffiends.com:80/boards/BDtesters/chat.stm), from five days before the May release, lists "BlastDoors 2.01 Full", dated 8 October 1998, as `BD2_10-07-98.exe`. I haven't found a copy. If you have one, please open an issue.

The folders and the source keep the name 2.01, to match what the program shows. Wherever this project says 2.01, it means the May 1999 build.
