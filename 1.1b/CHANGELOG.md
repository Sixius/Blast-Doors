# Blast Doors 1.1b: changelog

Fred's Friends published no change list for the 1.x versions. The notes below come from the `ReadMe.txt` and `Manual.rtf` that shipped with them, and from comparing the three releases in [`../original`](../original/). 1.0 and 1.1a have no reconstructed source, so their programs were only compared as decompiled code. For later versions, see [../CHANGELOG.md](../CHANGELOG.md).

## 1.1b (9 September 1997)

The last of the 1.x releases, distributed as shareware by Sticksoft Corporation for Windows 95 and DirectX 3.

A small update of 1.1a. Of its 565 functions, C runtime included, 537 are the same, 5 differ only in constants, 20 changed and 3 are new; 2 from 1.1a are gone. Many of the changes just move text or buttons on the screen. The exe now contains the text "Release v1.1b". The other files that changed are the entry screen picture `entry2.bmp`, the song `TIGER3.MID` and the ReadMe. The printed registration form, `Register.txt`, is gone.

The ReadMe promises the network version, which became 2.01, to anyone who registered before 1 January 1998.

## 1.1a (1 July 1997)

A fix release, two weeks after 1.0. The ReadMe says it "killed about a dozen nasty crashing, locking and halting bugs that were in 1.0", without naming them. One known problem remained: a player reported a crash on quit that the developers couldn't reproduce. The ReadMe thanks five players, who were given a set of cheat codes.

What else changed:

- The help is complete. 1.0 listed "The Help Functions are incomplete" as its one known problem. 1.1a explains the number of opponents, starting funds, rounds, AI Brains, AI Teamwork, the repair panels and the volume dialog.
- Loading and saving now remember the game's own folder. Windows' file dialogs can change the current folder, and 1.0 didn't change it back.
- It includes the palettes `blast.pal` and `CDBLAST.PAL`, which were missing from 1.0 although its `VENDOR.DOC` lists them. `sprites.bmp` and `SKELETON.BMP` changed too.

## 1.0 (16 June 1997)

The first release. Its manual is the one 1.1a and 1.1b also ship, and it describes most of the game:

- One human against up to seven computer tanks, on a 3D landscape you can drag to rotate and tilt. The edges can be Void, Rock, Wrap or Bounce.
- Campaigns of several rounds, where prestige carries over. Little Boy, Blues Bomb and Penetrator only unlock in campaigns.
- Two settings for the computer players: AI Brains (skill) and AI Teamwork (how much they gang up on you).
- A warehouse with four pages, holding 20 weapons, 12 supplies and 6 upgrades. Default and Random buy for you, and your last order is remembered.
- In battle: ARM, AIM and FIRE panels, four repair panels, and a scanner for checking enemy damage.
- If every player fires a Peace Sparkler, the round ends and the survivors share a 1500-point bonus.
- Help pages with pictures, voice taunts (any `.wav` in `BDquips\`, named after its text), news and advert tickers, saved games, and a finale at the end of a campaign.

## The reconstruction

All 374 functions of the game are rewritten in `src/`. The differences from the original exe are marked `WIN11:`, and `build.bat original` leaves them out:

- It opens in a window, and the window allows for the thicker borders of Windows 11.
- The palette no longer depends on the desktop being in 256 colours.
- Three values the original left uninitialised now get a starting value: a bitmap handle, and a new shot's screen position and blast time.
- Drawing the backdrop no longer reads one row past the picture.

About 30 original bugs are kept on purpose and marked `QUIRK:`.
