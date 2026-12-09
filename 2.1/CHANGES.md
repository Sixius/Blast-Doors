# Blast Doors 2.1: changes from 2.04

Every change is marked `FAN:` in the source. Where a fix restores something an earlier version did, the version that broke it is named. For the history from 1.1b to 2.04, see [../PATCH-NOTES.md](../PATCH-NOTES.md).

## Display and window

- **Scaled window.** The game still draws its 640x480, 256-colour frame exactly as 2.04 did, and 2.1 stretches it to the window. 2.04 copied it 1:1 into the window's top-left corner.
  - Modes (`Scale=`, F8): `integer` (the largest whole multiple, with black borders), `fit` (fills the window and keeps 4:3) and `stretch`.
  - Filter (`Filter=`, F7): `sharp` (nearest neighbour) or `smooth`.
  - Mouse positions are mapped back to 640x480, so every screen works at any size.
- **First start:** the window opens at the largest whole multiple of 640x480 that fits the desktop, centred.
- **Borderless full screen** with Alt+Enter or F11 (`Fullscreen=`), on whichever monitor holds the window. 2.1 never switches the display to 8-bit exclusive mode.
- **The window's position and size are remembered** (`WindowX`, `WindowY`, `WindowWidth`, `WindowHeight`).
- **DPI aware** (per-monitor v2, through a manifest), so Windows doesn't blur the window on high-DPI screens.
- **Battle sidebar on the right** (`Sidebar=right`, F9). The toolbar, view and RAD gauge are shown in mirrored order, and clicks are mapped to match. The screen shows the normal layout while a dialog is open. The Options dialog has a "Battle sidebar: Left / Right" line for it.
- **Store background out of bounds:** the garage picture follows the mouse. 2.04 used the raw cursor position, so with the mouse outside the game (beside the window, or on a second monitor) the picture slid past its edge and showed bare black. 2.1 uses the cursor in game coordinates, kept on the screen.
- **F12 screenshot:** saves the 640x480 frame as an 8-bit BMP in `Screenshots\` in the game folder.

## Controls

- **F1 opens Help** on the entry, store and battle screens. F1 did nothing in 2.01–2.04: its handler was empty.
- **Mouse wheel** scrolls the list under the cursor (store lists, the battle arm and supply lists, saved games and others) and the Help text. 2.04 had no wheel support. Outside battle the scroll glides over a few frames instead of jumping, and the Help text moves 48 pixels a notch.
- **Mouse wheel on the aim page:** over the bearing dial, the elevation dial or the charge gauge it turns that setting one step a notch (Shift: 10).
- **Keyboard aiming in battle:**
  - Left/Right change the bearing.
  - Up/Down change the elevation.
  - Page Up/Page Down change the charge.
  - Shift moves in steps of 10.
- **Every message box's "Cancel" corner works.** `OkayDlg.bmp` draws a "Cancel →" box that never had a button on it. It now closes the box, like OK or No.
- **Pause when inactive** (`PauseWhenInactive=1`, off by default): a local battle stops while another window is active, and the turn timer doesn't run meanwhile. Network games never pause.
- **Faster computer turns** (`AiSpeed=2`–`10`, default 1, off). In a local game, a computer player's turn starts without the one-second wait, and its shots move at that speed or the game speed, whichever is higher. Human turns and network games are unchanged.

## Pictures

- **Pictures without dither specks** (`ArtFilter=1`, on by default). The art was reduced to 256 colours with dithering, which sprinkles blue, pink and orange dots over the grey logo letters, the sand, the garage shelves and the battle backdrops. 2.1 filters them: the colour comes from a smoothed 3x3 median, which removes the dots, and the brightness is half the pixel's own and half its median, which keeps the texture. The art files are unchanged.
  - **Title screens** (logo, doors, credits) hold nothing else, so they are shown in true colour, with the credits text laid over unfiltered. F12 screenshots keep the original pixels.
  - **The store's garage and the battle backdrops** have the interface drawn over them, so they are filtered as they load and put back into the game's palette by nearest colour, without dithering.
  - Sprite sheets, buttons and the entry screen are left alone: a median would blur their small shapes and lettering.

## Battle

- **Smooth shots** (`SmoothBattle=1`, on by default):
  - **Frames:** while shots are in the air, the battle is drawn once per refresh of the monitor. 2.04 drew it 20 times a second.
  - **Shells:** a shell is drawn between its last position and its next, by the time since its last step. In 2.04 it jumped from step to step.
  - **What doesn't change:** the steps themselves (one every 60 ms of real time, by the game's own clock), every hit, and the AI.
  - **Shaking:** a shaken frame stays up for one 50 ms tick, as before. At a frame per refresh it would last only a few milliseconds.
- **Even steps.** 2.04 took the step clock from `GetTickCount`, which moves in 15.6 ms jumps. Its 50 ms timer also missed one 60 ms step in six, so the shells hitched every 0.3 s. 2.1 uses a millisecond clock (`timeGetTime`) and, with `SmoothBattle`, checks it every refresh.
- **The Peace sparkler** picks its random colour once per game step, not once per drawn frame, so it doesn't flicker at high frame rates.
- **Keys:**
  - Tab switches between the ARM and AIM pages;
  - Enter fires when no taunt is typed: the first press opens the cover, the second fires, as with the mouse. With a taunt typed, Enter sends it, as in 2.04. (2.04 sent an empty taunt when Enter was pressed with nothing typed);
  - F6 opens the scan page;
  - F4 closes the page.

  Letters, digits and Space still type taunts and cheat codes.

## Store

- **The store remembers your first order** (`RememberOrder=1`, on by default). 1.1b kept the last order in `blast.cfg`. 2.01 dropped the feature. In 2.1, what you have when you leave the first store of a local game is written to `[FanPatch]` (`OrderWeapons`, `OrderSupplies`, `OrderDevices`). The first store of the next new game buys it again, devices first, as far as the cash goes. Later rounds and network games are not affected.
- **Double-clicking an item orders one** (weapons and supplies; a device is installed if it isn't yet).
- **Tab and Shift+Tab** move to the next or previous tab. A Tab is kept out of the cheat-code typing.
- **Purchase sound** (`StoreSounds=1`, on by default): buying something plays a short sound. 2.04 bought silently.
- **Smooth store, entry and results screens:** 2.04 redrew them from a 50 ms window timer, 20 frames a second, so the garage, the lamp and the form moved in visible steps as you moved the mouse. A window timer can't fix that: on Windows 10 and 11 even a 16 ms one fires unevenly, about every 25-30 ms. 2.1 draws these screens from the message loop instead, one frame per refresh of the monitor, lined up with the desktop compositor (`DwmFlush`). Drawing a frame takes about 3 ms. The animations were already timed by the clock, so they keep their speed. The garage and the hand follow the mouse by restarting their move every frame, and 2.04 rounded the position down to a whole pixel each time: harmless at 20 frames a second, but at a frame per refresh the hand hardly rose and the garage moved unevenly. 2.1 keeps their positions to a fraction of a pixel.
- **Smooth ARM/AIM panel slides in battle.** The battle keeps 2.04's 50 ms tick, which steps the game itself. While the panel slides in or out, 2.1 draws extra frames between the ticks without stepping the game.
- **Bunker pictures are solid.** The structure, shield and other pictures on the bunker page were drawn through the translucent panel, so the garage showed through them, with purple, white and black specks where the blend table ran off its colour ramps. 2.1 draws them opaque over the panel.
- **The device list matches the other lists.** In 2.04 it started higher and was taller than the weapon and supply lists, so the page title "Install Devices" ran into its top edge and the box covered the text below it. 2.1 gives it the same place and size as the others.

## Fixed features

- **Title doors: the rumble lasts until they shut.** 1.1b looped the rumble (`tech10.wav`, 1.4 s) while the doors closed in about a second. 2.01-2.04 played it once, but their doors take 40 steps of a 50 ms timer, 2 s or more (Windows 10 and 11 fire the timer late), so the sound stopped well before the doors closed. 2.1 loops it as 1.1b did. The doors also close by the clock, in 2.04's intended 2 s, drawn every refresh to the pixel instead of in 8-pixel jumps.
- **Help dialog frame.** 2.03 shipped no `Art/HelpDlg.bmp` and 2.04 a 0-byte one, so the Help dialog had no frame, no close button and no scroll bar picture. 2.1 draws them when the file is missing or empty.
- **Weapon Designer names and descriptions can be typed again.** 2.03 turned the fields into read-only labels.
- **Hot-seat names:** the names typed on the slots page now reach the tanks. 2.03 gave the fields their own buffers and never copied them back.
- **Music in battle moves on to the next song** (`MusicContinues=1`). 2.01–2.04 played one song and stopped. A new song only started on a 1-in-32 chance when you clicked in battle. In 2.1 a match starts a song if none is playing, and the next song follows when it ends. Outside a match (title, menus, store, results) a song that ends is left to end, as in 2.04.
- **Entry-screen Quit asks for confirmation**, as 1.1b's "Really Quit?" did. 2.01–2.04 quit at once.
- **Results screen with unlimited rounds:** shows the round and cash line, and Quit asks for confirmation. Both were lost in 2.01.
- **Deleting a saved game asks first**, and does nothing when no name is selected. 2.01–2.04 deleted at once.
- **Loaded games no longer skip a round** (2.01–2.04). A game is saved on the results screen, after the next round has already been counted. Loading counted it again, so a game saved after round 1 of 10 came back as round 3.

## Game rules

These fixes change results, so `OriginalRules=1` turns them off for network games with 2.04 players.

- **Warehouse Baffles works.** The manual says it halves the supplies lost to a critical hit. 2.01–2.04 tested the Segmented Armor device instead, so Baffles did nothing.
- **Three critical hits do what their messages say.** 2.01–2.04 only showed the message:
  - Reactor Meltdown doubles the damage.
  - Power Couplings doubles the EMP.
  - Defenses Penetrated puts the damage straight into the armour.
- **Radiation limit default is 600,** the setting's own default and 1.1b's value. 2.01–2.04 reset it to 300 at every new game.

## Weapon Designer

- The class help texts for Earth and Landmine were swapped (2.01–2.04).
- The single-step "power down" and "EMP down" arrows set the value to 0 instead of taking 1 off (2.01–2.04).
- The check meant to stop a design from carrying itself asked whether the design carries itself, which is never so (2.01–2.04). It now refuses a warhead weapon that already carries the design being edited, so the designs can't form a loop.

## Saved games

- **New save format** (`BD21SAVE`, version 1). It holds each tank's aim and stock and the eight weapon designs. 2.04 wrote the tanks byte for byte, memory pointers included, and not what the pointers pointed to. Its saves lost the bought stock and designs, and crashed when loaded in a new session.
- **2.04 saves still load.** A message says that their stock and designs were never saved in them.
- **Saves from other versions** are refused with a message instead of crashing. This includes the `Default.sav` shipped with 2.04, which comes from an older version.

## Stability

- **No crash with an empty or missing `quip.txt`** (division by zero).
- **No crash when an item has zero fame** in the store's stock formula (division by zero).
- **All the reconstruction's `WIN11:` fixes are always on.** They include:
  - GDI leaks in text boxes and lists (2.03–2.04);
  - the chat format-string bug (2.03–2.04);
  - the rankings heading read past its table (2.04);
  - buffer overruns, NULL dereferences and handle leaks.

  See the `WIN11:` comments in the source.

## Modern Windows

- **The game sleeps between frames.** 2.04's message loops never waited: with nothing to do they asked Windows again at once, keeping a processor core busy the whole time (measured at about 95% of a core on the title and in battle). Everything in the game runs from messages, so 2.1's loops sleep until a message comes or the next frame is due. Measured in a window: title 3%, entry 2%, battle 3%; the store about 20% while the garage follows the mouse.
- **Unchanged frames aren't sent again,** and after half a second with nothing moving (a blinking light doesn't count) the store, entry and results screens drop to 30 frames a second until input comes or something moves.
- **No vertical-blank wait in a window.** 2.04 waited for the monitor's vertical blank before every copy to the window. The desktop compositor already prevents tearing, and the frame pacing does the timing, so 2.1 skips it.
- **Started from another folder:** if `Art\` isn't in the current folder (for example a shortcut with no "Start in" folder), 2.1 uses the exe's own folder.
- **Any folder name.** The game uses the old ANSI Windows calls, which spell a folder name that the system's code page can't hold (Chinese letters on a western Windows, say) with question marks, so 2.04 couldn't find `Blast.ini` there. 2.1 gets the exe's folder in Unicode, and gives the ANSI calls its short (8.3) name or a relative path.
- **No hang after sleep.** 2.04's shots took every step they had missed at once, so a shot in the air while the computer slept (or the game stood still for a long time) cost hours' worth of steps on waking. 2.1 catches up at most a second's worth. The steps are the same, only later. The pause when inactive (`PauseWhenInactive`) also no longer lets a shot jump ahead when the game comes back.
- **Lost back buffer:** if Windows ever discards the frame buffer (a display change), 2.1 restores it instead of showing a frozen picture. All other surfaces are in system memory, which Windows doesn't discard.
- **No game files found:** 2.1 says that `Blast.exe` must be in the Blast Doors folder and names the folders it needs. 2.04 only said "Unable to Load Bomb Images".
- **A manifest:** asInvoker (no elevation), supported OS entries for Windows 7–11, and DPI awareness.
- **Version resource 2.1.0.0;** the entry screen shows "Network v2.1 fan".

## Not changed

- Network messages and the server version number are unchanged, so 2.1 and 2.04 can play together (with `OriginalRules=1` on the 2.1 side).
- Balance, AI and weapon data are 2.04's.
