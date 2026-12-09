# Blast Doors 2.1: changelog

[CHANGES.md](CHANGES.md) describes every difference from 2.04 in detail. This file is the short version, in the order the work was done.

## 2.1 (not released yet)

First build:

- A scaled, resizable window (integer, fit or stretch; sharp or smooth), borderless full screen, DPI awareness, and the window remembers where it was. F12 screenshots. The battle sidebar can go on the right.
- F1 opens Help. The mouse wheel scrolls lists. Aiming from the keyboard. The Cancel corner of every message box works. Optional pause when the window loses focus, and optional faster computer turns.
- Restored: the store remembers your first order (as in 1.1b), the music carries on, the entry and results screens ask before quitting, deleting a save asks first, the Help dialog has its frame, Weapon Designer names can be typed, and hot-seat names are kept.
- Rule fixes, which `OriginalRules=1` turns off for games with 2.04 players: Warehouse Baffles works, three critical hits do what they say, and the radiation limit defaults to 600 again.
- Weapon Designer fixes: the swapped help texts, the down arrows that set a value to 0, and the check that stops a design from carrying itself.
- A new save format that keeps stock and designs. 2.04 saves still load. Saves from other versions, including the shipped `Default.sav`, are refused with a message instead of crashing. Loaded games no longer skip a round.
- No more division by zero on an empty `quip.txt` or an item with zero fame. All the reconstruction's `WIN11:` fixes are on.
- The game finds its files when started from somewhere else, and says clearly when they're missing. It has a manifest and a version resource.

After playtesting:

- The store no longer stutters. The device list no longer runs into the page title. The bunker pictures are drawn solid. Buying makes a sound, and double-clicking an item orders one.
- The mouse wheel works on the battle's arm list and aim dials, and scrolling glides.
- The Options dialog has a sidebar setting.
- The store, entry and results screens are drawn once per monitor refresh. 2.04 drew them 20 times a second from a timer, which runs unevenly on Windows 10 and 11. The ARM and AIM panels slide smoothly.
- The dither specks are filtered out of the title screens, the garage and the battle backdrops (`ArtFilter`).
- Much lighter on the processor: the game sleeps between frames (2–3% of a core on most screens, where 2.04 used all of it), doesn't resend unchanged frames, and doesn't wait for vertical blank in a window.
- The title doors close smoothly in two seconds, and the rumble lasts until they shut, as in 1.1b.
- The garage and the hand in the store move evenly. 2.04 rounded their positions to whole pixels on every frame.
- The device list in the store now has the same size and place as the other lists. Before, it covered the text under it.
- Music moves on to the next song in battle only. Elsewhere, a song that ends is left to end, as in 2.04.

Modernising:

- Smooth battles (`SmoothBattle`): while shells are in the air, the battle is drawn every refresh, with each shell drawn between its steps. The game's own steps are timed by a millisecond clock now, so they come evenly.
- More keys: Tab, Enter (fire), F6 and F4 in battle, and Tab and Shift+Tab in the store.
- The game works from a folder with any name, doesn't hang after the computer wakes from sleep with a shell in the air, restores its frame buffer if Windows drops it, and shells no longer jump ahead after a pause.
- The README explains the "Windows protected your PC" warning.
