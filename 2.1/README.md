# Blast Doors 2.1

An unofficial update of Blast Doors 2.04, the last version Fred's Friends released, in 1999. It's built from the reconstructed 2.04 source in [`../2.04`](../2.04), as part of a project to preserve the game. Like the rest of the project, it was made with the help of AI; see the [AI disclosure](../README.md#ai-disclosure).

Blast Doors was made by Elden Bishop and Fred Haslam (coding and design), Ted Galaday and Ami Witt (artwork) and Mike Clemmons (music). This patch isn't affiliated with them or with Fred's Friends. It only tries to keep their game playable.

2.04 still runs on Windows 11, but not well. It wants an 8-bit full-screen mode that Windows can only emulate. In a window it's a small 640x480 box. It keeps a processor core busy the whole time, its saves crash when you load them, and several features broke between 1.1b and 2.04 and stayed broken. 2.1 fixes all of that and leaves the game itself alone: balance, weapons and the computer players are exactly as in 2.04, except where something was plainly a bug.

[CHANGES.md](CHANGES.md) lists every change in detail.

## What's different

The game runs in a normal, resizable window, scaled up in whole steps so the pixels stay sharp. Alt+Enter or F11 switches to borderless full screen. Menus and battles are drawn at your monitor's refresh rate, so the store's garage and the shells in flight move smoothly instead of in 20-a-second jumps. It uses about 3% of a core in battle; 2.04 used a whole one.

Things that broke along the way work again: the Weapon Designer's name and description boxes, hot-seat player names, Warehouse Baffles, three critical hits that only showed a message, the Help dialog's frame, and music in battle that stopped after one song. F1 opens Help, as it was always meant to. The store remembers what you bought at the start of your last game, as 1.1b did.

Saves now keep everything: your stock, and your weapon designs. 2.04 saves still load.

There's more if you want it: the mouse wheel works on lists and the aim dials, you can aim and fire from the keyboard, F12 takes screenshots, the battle sidebar can go on the right, and computer turns can be sped up. The dither specks in the 256-colour artwork are filtered out of the title screens, the garage and the battle backdrops. Every change to how the game looks or plays can be switched off in `Blast.ini`.

## Installing

You need your own copy of Blast Doors 2.04. The download contains only the new `Blast.exe`, not the game's pictures, sounds and music.

1. Download `BlastDoors-2.1.zip` from the [Releases page](https://github.com/Sixius/Blast-Doors/releases) and unzip it.
2. Copy your Blast Doors 2.04 folder somewhere you can easily find it, such as your Desktop or Documents. Avoid `C:\Program Files`, because the game saves into its own folder.
3. In that folder, rename the old `Blast.exe` to `Blast 2.04.exe` if you want to keep it.
4. Copy the new `Blast.exe` into the folder, and double-click it.

The zip also has a `How to play.txt` with the same steps and the main keys.

Everything the game writes stays in its folder: `Blast.ini`, `Saves` and `Screenshots`. To back up or move a game, copy the folder. The game finds its files even when started from a shortcut, and the folder can have any name.

### "Windows protected your PC"

The first time you start a `Blast.exe` you downloaded, Windows may show this warning. It shows it for any program that isn't signed with a paid certificate and isn't yet run by many people. It doesn't mean anything was found in the file. Click **More info**, then **Run anyway**, and Windows won't ask again.

Alternatively, unblock the file first: right-click `Blast.exe` (or the zip, before unzipping), choose **Properties**, tick **Unblock** and click **OK**. If you built `Blast.exe` yourself, you won't see the warning.

## Keys

| Key | Where | What it does |
|---|---|---|
| F1 | entry, store, battle | Help |
| Alt+Enter, F11 | anywhere | borderless full screen on or off |
| F12 | anywhere | screenshot to `Screenshots\blastNNNN.bmp` |
| F9 | anywhere | battle sidebar left or right |
| F8 | anywhere | scaling: integer, fit, stretch |
| F7 | anywhere | sharp or smooth filter |
| Left, Right | battle | turn the turret |
| Up, Down | battle | raise or lower the barrel |
| Page Up, Page Down | battle | charge |
| Shift + the above | battle | steps of 10 |
| Tab | battle | switch between the ARM and AIM pages |
| Enter | battle | FIRE: the first press opens the cover, the second fires. If you've typed a taunt, Enter sends it instead. |
| F6 | battle | scan page |
| F4 | battle | close the page |
| Tab, Shift+Tab | store | next or previous tab |
| Mouse wheel | lists, Help | scroll |
| Mouse wheel | battle, over a dial | turn the bearing, elevation or charge (Shift for steps of 10) |
| Double-click | store | order one |

Typing letters in battle still sends taunts, and typing in the store still enters cheat codes, as in 2.04. That's why the shortcuts stay off the letter keys.

## Options

2.1 keeps its settings in a `[FanPatch]` section of `Blast.ini`. Changes you make with the keys above are saved when you quit.

```ini
[FanPatch]
Scale=integer          ; integer (sharp, black borders) | fit (fill, keep 4:3) | stretch
Filter=sharp           ; sharp | smooth
Sidebar=left           ; left | right: where the battle toolbar sits
Fullscreen=0           ; 1: start in borderless full screen
PauseWhenInactive=0    ; 1: a local battle pauses while another window is active
MusicContinues=1       ; 0: battle music stops after one song, as in 2.01-2.04
OriginalRules=0        ; 1: 2.04's game rules (see Network play)
RememberOrder=1        ; 0: a new game's first store starts empty, as in 2.01-2.04
AiSpeed=1              ; 2-10: computer turns start at once and their shots fly faster
StoreSounds=1          ; 0: buying in the store is silent, as in 2.04
ArtFilter=1            ; 0: show the art exactly as stored, dither specks and all
SmoothBattle=1         ; 0: draw battles 20 times a second, as in 2.04
WindowX=...            ; window position and size, remembered on exit
WindowY=...
WindowWidth=...
WindowHeight=...
```

The game also writes `OrderWeapons`, `OrderSupplies` and `OrderDevices` there, for `RememberOrder`.

## Network play

The network protocol hasn't changed, so 2.1 and 2.04 can play together. But 2.1 fixes some rules (Warehouse Baffles, the three critical hits and the radiation default). If anyone in the game is on 2.04, set `OriginalRules=1` so that every computer works out the same results. If everyone has 2.1, leave it at 0.

Network play needs DirectPlay. On Windows 10 and 11 it's under *Turn Windows features on or off*, Legacy Components. Without it, the network page tells you so. Direct TCP/IP games work. The Blast Net lobby doesn't, because its server shut down long ago.

## Saved games

2.1 has its own save format, which keeps every tank's stock and aim and your eight weapon designs. 2.04 can't load these saves.

2.04 saves still load in 2.1, with a note that they never contained the stock or the designs. The `Default.sav` that came with 2.04 is from an older version and crashed 2.04. 2.1 just says it can't load it.

## Building

You need the Visual Studio Build Tools (C++ for x86) and a Windows SDK, and the resources from your 2.04 `Blast.exe` in `src\res` (see the [main README](../README.md#building)). Then, from this folder:

```
build.bat
```

That builds `build\Blast.exe` and packs the player download, `build\BlastDoors-2.1.zip`. If you keep a game folder for testing, it copies the exe there too. That's the folder named in `BD_GAME`, or else a folder called `Blast Doors 2.1` next to the repository. With `BD_OUT` set, it only builds the exe, into that folder.

The source is the 2.04 reconstruction plus the patch. Changes are marked `FAN:`. Most of the new code (window, scaling, options, screenshots, wheel, keys) is in `src/fan.cpp`. The reconstruction's `WIN11:` fixes are always on here. For the untouched 2.04, and for the original full-screen build, use [`../2.04`](../2.04).

## Licence

The fan patch's source is released under the [Apache License 2.0](../LICENSE); see [NOTICE](../NOTICE). Blast Doors and its art, music, sounds and text belong to their copyright holders, and the licence doesn't cover them. None of the original game files are included.
