# Blast Doors 2.04: changelog

What changed from 2.03, and how the reconstruction differs from the original exe. [PATCH-NOTES.md](../PATCH-NOTES.md#204-july-1999) has the full list, and `notes/changes-*.md` the details by address.

## 2.04 (22 July 1999)

The last official release. The `ReadMe.txt` is the same as 2.01's.

New:

- The Militech Banking Service, on the store's last tab. You move money in and out in steps of 500, and the bank pays 1% interest a round.
- "Are you SURE you want to QUIT?" in Options, the store and the results screen, while rounds remain.
- The auto-buy systems and the bunker are no longer locked in the shareware version.
- Computer players shoot at crates, and decoys finally fool them.
- Cheat codes can be typed on the results screen.
- Scanner bars jitter according to the scan error.
- 19 weapon descriptions were written, replacing placeholders like "Working...".
- The store header shows the bank, and the prestige and auto-buy page was redesigned.

Balance: Brick Yard is now one shell that splits into nine mines where it lands, and it costs a little less. Mud Ring spreads its mud in an even, tighter ring.

Fixed:

- The 2.03 crash at the end of single-player and hot-seat rounds.
- The rankings show the right numbers.
- `BlastNet=` is no longer written back to the ini.
- A dying tank can't be killed a second time for extra credit.
- The round ends right after the last death. 2.03 played one more turn.
- Network clients count deaths and radiation.
- A crash on the ARM page between rounds.
- The `sbullock` cheat switches back to normal speed.

Known problems:

- Saved games contain memory pointers. On Windows 11, a save crashes the game when it's loaded after a restart.
- The shipped `Saves/Default.sav` was written by 2.01 and crashes the game. Saves from 2.03 don't load either, because the tank record grew for the bank.
- The rankings heading reads past the end of its table.
- Still there from 2.01: F1 does nothing, the store forgets your order, the music stops after a song, Warehouse Baffles does nothing, and the Weapon Designer bugs. Still there from 2.03: the GDI leaks, designer names, hot-seat names, the missing Help frame, and the chat format string.

## The reconstruction

Built from the 2.03 reconstruction. It was compared side by side with the original in a window, including the bank, the Quit prompts and the save crashes. All of 2.03's `WIN11:` changes carry over. New ones:

- Loading a save keeps this session's pointers, so a save no longer crashes after a restart.
- A save whose size doesn't fit its tank count is refused, so the shipped `Default.sav` doesn't crash.
- The rankings heading checks for NULL.
- The end-of-round score report keeps its NULL check, in case the server goes away mid-game.

About 140 original bugs are kept and marked `QUIRK:`.

The [2.1 fan patch](../2.1/CHANGELOG.md) is built from this source.
