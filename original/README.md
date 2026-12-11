# The original game files

Every release of Blast Doors we have, as Fred's Friends shipped it: the original `Blast.exe`, the art, music, sounds, quips and texts, and the manuals.

| Folder | Release | Files |
|---|---|---|
| `1.0/` | June 1997 | `BDbitmap`, `BDmusic`, `BDquips`, `BDtext`, `BDwaves` |
| `1.1a/` | July 1997 | the same folders |
| `1.1b/` | September 1997 | the same folders |
| `2.01/` | May 1999, [released as 2.02](../CHANGELOG.md#201-or-202) | `Art`, `Music`, `Quips`, `Text`, `Waves` |
| `2.03/` | June 1999 | the same folders as 2.01 |
| `2.04/` | July 1999 | the same folders as 2.01. The 2.1 fan patch uses this data too. |

There's no reconstructed source for 1.0 and 1.1a. They're here as released, for the record.

The builds take their game data from here: each `build.bat` makes a `play` folder with a copy of it. Please don't play inside these folders or change the files. They're an archive. [`MANIFEST.tsv`](MANIFEST.tsv) lists every file with its SHA-256, size and original date, and `python tools/make_release.py --check` compares the folders with it.

## Where they came from

Every file here was compared with the packages the developers released, and they're identical, byte for byte. The dates in the manifest are the ones in those packages.

| Release | Package | Found at |
|---|---|---|
| 1.0 | `blastse1.exe` | The UHOG 2000 shareware CD, on [DiscMaster](https://discmaster.textfiles.com/browse/17374/UHOG2000.iso/Games/Arcade/blastd/). A second CD has the same files. |
| 1.1a | `blastse2.exe`, July 1997 | The [Score 45](https://archive.org/details/score45cd) magazine CD, September 1997. A second CD has the same files. |
| 1.1b | `blastse2.exe`, September 1997 | [The developer's site](https://web.archive.org/web/20040218130456/http://www.ffiends.com:80/Download/blastse2.exe), archived in 2004 |
| 2.01 | `BD2_5-13-99.exe` | [The developer's site](https://web.archive.org/web/20030802045901/http://www.ffiends.com:80/Download/BD2_5-13-99.exe), archived in 2003 |
| 2.03 | 2.01 with `BD2_fix6.exe` | [The developer's site](https://web.archive.org/web/20031004021601/http://www.ffiends.com:80/Download/BD2_fix6.exe), archived in 2003 |
| 2.04 | 2.03 with `BD2_fix7.exe` | [The developer's site](https://web.archive.org/web/20031004022017/http://www.ffiends.com:80/Download/BD2_fix7.exe), archived in 2003 |

Both 1.1a and 1.1b were released as `blastse2.exe`, so the name alone doesn't tell you which one you have. The ReadMe inside does.

1.0 and 1.1a came from shareware CDs rather than from the developers, so they were also checked for anything that doesn't belong. A virus scan found nothing. The programs use the same system functions as 1.1b, with nothing for the network, the registry or starting other programs, and there's no sign that code was added to them later. Neither has been run as part of this project.

## What's missing

We'd love to have these. If you have one, please open an issue.

- The real 2.01 of October 1998 (`BD2_10-07-98.exe`), and fixes 1 to 5. Fix 4 (`BD2_fix4.exe`, 27 October 1998) updated the real 2.01, and fix 5 turned it into 2.02, the version we have as 2.01. We know of fixes 1 to 3 only from the numbering.
- The network test versions from December 1997 to July 1998: `NBD1216full.exe`, `NBD0212full.exe`, `NBD0223full.exe`, `NBD0527full.exe` and `nbd0701full.exe`. The first three also came as smaller upgrades, with names ending in `ugd.exe`.
- `Art/HelpDlg.bmp`, the frame of the Help dialog. 2.03 and 2.04 ask for this picture, but the developers' packages don't contain it, so it was most likely left out by mistake.

## Terms

These files aren't covered by the repository's Apache License. They're copyright Fred's Friends, Inc. (FFIends.com); the 1.x versions were distributed by StickSoft. Each folder has the `VENDOR.DOC` it was released with, which lets anyone pass the shareware on, unmodified and free of charge. The 1.x versions share one `VENDOR.DOC`. Its file list describes an earlier build, so it doesn't quite match any of them. See also [NOTICE](../NOTICE).
