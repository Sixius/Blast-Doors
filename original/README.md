# The original game files

The four surviving releases of Blast Doors, as Fred's Friends shipped them: the original `Blast.exe`, the art, music, sounds, quips and texts, and the manuals.

| Folder | Release | Files |
|---|---|---|
| `1.1b/` | September 1997 | `BDbitmap`, `BDmusic`, `BDquips`, `BDtext`, `BDwaves` |
| `2.01/` | May 1999, [released as 2.02](../CHANGELOG.md#201-or-202) | `Art`, `Music`, `Quips`, `Text`, `Waves` |
| `2.03/` | June 1999 | the same folders |
| `2.04/` | July 1999 | the same folders. The 2.1 fan patch uses this data too. |

The builds take their game data from here: each `build.bat` makes a `play` folder with a copy of it. Please don't play inside these folders or change the files. They're an archive. [`MANIFEST.tsv`](MANIFEST.tsv) lists every file with its SHA-256, size and original date, and `python tools/make_release.py --check` compares the folders with it.

## What was left out

The copies these came from had been played with, so a few later files aren't here:

- `blast.cfg` (1.1b, 2019) and `Blast.ini` (2.x, 2026), the players' settings. The games write new ones.
- `Saves/Default.sav` and `Thumbs.db` (2.04), both from April 2008.
- `Art/HelpDlg.bmp` (2.04), a 0-byte file dated 2026. The game asks for this picture, but no copy of it is known. If you have one, please open an issue.
- The `Blast/` folder inside 2.04. It held second copies of `Blast.exe`, `entry.bmp`, `NetPlay.bmp`, `plates.bmp` and `Store.bmp`, identical to the files in the main folder. Apart from `NetPlay.bmp`, which is new, those are exactly the files that changed between 2.01 and 2.04, so it was probably the 2.04 update, unpacked in place.

Every file listed in the 2.x `VENDOR.DOC` is present, although some changed after that list was written. The list in 1.1b's `VENDOR.DOC` describes an earlier build and doesn't match 1.1b.

## Terms

These files aren't covered by the repository's Apache License. They're copyright Fred's Friends, Inc. (FFIends.com); 1.1b was distributed by StickSoft. Each folder has the `VENDOR.DOC` it was released with, which lets anyone pass the shareware on, unmodified and free of charge. See also [NOTICE](../NOTICE).
