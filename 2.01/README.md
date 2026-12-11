# Blast Doors 2.01

The source of Blast Doors 2.01 (May 1999, "Network v2.01"), rebuilt from the shipped `Blast.exe`. The developer released this build as 2.02, but the program still says 2.01, and so do I: see [2.01 or 2.02?](../CHANGELOG.md#201-or-202). Every module is written. A whole single-player game plays on Windows 11: entry, store, battle, computer turns, results. The network code is complete but untested, because that needs a second machine, and Blast Net no longer exists.

2.01 isn't 1.1b with additions. It's a new program in C++, with a widget library, classes for tanks and weapons, and DirectPlay. Only a few pieces carried over from 1.1b, such as the MIDI player and the sound code.

## The original exe

- `Blast.exe`, 432,640 bytes, MD5 `e8b834efb7995b4457745c10cff117ff`. PE32, i386, GUI.
- The game code runs from 0x401000 to 0x43bd2f: 930 functions according to Ghidra, 1469 counting what it missed. The import stubs (`DirectDrawCreate`, `DirectSoundCreate`, `DirectPlayLobbyCreateA`) sit at 0x43bd30, and the MSVC runtime follows.
- 14 widget classes, with their vtables at 0x44c000–0x44c2a8. More classes for windows, dialogs, screens and weapons. `tools/vtables.py` lists them.
- DirectDraw through `IDirectDraw2`. The full-screen flag (0x4556d0) starts at 1, and nothing can change it.
- Settings in `Blast.ini`, section `[Blast]`: owner name, address and registration key, callsign, `Home`, `BlastNet`, and the three volume levels. There's a registration-key check at 0x43a240 using 96-bit arithmetic (`bignum.cpp`).
- Data comes from `Art`, `Music`, `Quips`, `Text`, `Waves` and `Saves`, and also from the parent folder (`../Waves/%s.wav`, `../%s`).

## The source

| File | Range | Contents |
|---|---|---|
| bignum.cpp | 0x401000–0x40180f | 96-bit numbers for the registration key |
| file.cpp | 0x401810–0x401a6f | file wrappers |
| widget.cpp | 0x401a70–0x405bcf | the 14 widget classes; their layouts are checked by `static_assert` |
| strutil.cpp | 0x405bd0–0x405e3f | string helpers |
| shots.cpp | 0x405e40–0x4071cf | shot list, flight, walls, wrap, craters, mines, the blast log |
| fire.cpp | 0x4071d0–0x409a2f | launching, warheads, landing, defences, damage, critical hits, crates |
| shopping.cpp | 0x409a30–0x40a0ff | computer shopping |
| ai.cpp | 0x40a100–0x40b2df | computer players: supplies, targets, weapons, aiming by trial shots |
| items.cpp | 0x40b2e0–0x40c7cf | supply and device tables, aim settings, loadouts |
| tank.cpp | 0x40c7d0–0x40d79f | the Tank class: battle side, then buying, selling and auto-shop |
| weapons.cpp | 0x40d7a0–0x40f7ff | the 51 weapons, prices, fame, the Weapon Designer |
| objects.cpp | 0x40f800–0x41038f | the object table and small battlefield objects |
| world.cpp | 0x410390–0x41245f | the terrain generator |
| round.cpp | 0x412460–0x412abf | game and round flow |
| present.cpp | 0x412b00–0x4131ef | trig tables, presenting to the screen, fades |
| effects.cpp | 0x4131f0–0x413e3f | napalm, fireballs, mud, the Peace sparkler |
| render.cpp | 0x413e40–0x417b1f | the battlefield renderer (C part) |
| terrain.cpp | in render's range | the terrain renderer, hand-written assembly kept as inline asm |
| music.cpp | 0x417b20–0x4192bf | the MIDI player, carried over from 1.1b |
| sound.cpp | 0x4192c0–0x419f2f | DirectSound |
| ddraw.cpp | 0x419f30–0x41b5af | DirectDraw and surfaces |
| palette.cpp | 0x41b5b0–0x41c20f | palette |
| dialogs.cpp | 0x41c210–0x41ed5f | Load, Save, Options, message boxes, address |
| text.cpp | 0x41ed60–0x41f2ef | text lists and voice quips |
| entry.cpp | 0x41f2f0–0x4253cf | the entry screen and its pages: settings, slots, network, chat |
| results.cpp | 0x4253d0–0x42635f | round results and scoring |
| store.cpp | 0x426360–0x42dcef | the store's six pages |
| title.cpp | 0x42dcf0–0x42e3df | title |
| panels.cpp | 0x42e3e0–0x4320ff | the battle's eight pages, the toolbar and the turn machine |
| battle.cpp | 0x432110–0x4353bf | WinMain and the battle screen |
| net.cpp | 0x4353c0–0x439d8f | network sessions, the 20 game messages, DirectPlay threads, Blast Net |
| settings.cpp | 0x439d90–0x43b4ef | `Blast.ini`, the registration key, saves, hot seat, cheat codes |
| blast.cpp | 0x43b4f0–0x43bd2f | start-up, shut-down, main window, cursors |
| crt.cpp | | `rand`, `srand` |

### Link order matters

`build.bat` lists the sources in the original's module order, because static initialisers run in link order. The original creates its fonts (in blast.cpp) last. So statically built widgets that are never given a font draw in the system font, the store's weapon list for one. Link in a different order and those widgets look different.

### Functions Ghidra missed

Ghidra didn't find about 300 functions: vtable entries, static initialisers and small callbacks. `tools/allfuncs.py` finds every function start (`notes/all-functions.txt`), and `tools/decomp_missed.sh` decompiles the missing ones with Ghidra headless. MSVC places a global's initialiser in the module where the global is defined, so the initialisers (`tools/initializers.py`, `notes/initializers.txt`) mark where modules begin.

## Differences from the original

Each is marked `WIN11:`. `build.bat original` builds without them.

- Windowed by default.
- The work surfaces get the game palette, so GDI text on them has the right colours.
- `Label::SetTextCopy` allocates 2 spare bytes for the cursor it writes past the end of the text.
- A tank can't be pushed one column past the edge of the map.
- `LineObj::DrawLines` skips a pen index past its 9-entry table (Defences passes a bad one).
- No `sprintf` into its own buffer, which the original did in three places (the critical-hit message, the save path, and the become-host entry).
- Settings: `Home=` gets its own buffer (the original copied 20 bytes into 16, over the ini path); `BlastNet=` and the callsign have room for longer values; the ini path is limited to `MAX_PATH`.
- Saves: the name buffers hold all 32 characters the dialog copies, and a loaded save keeps this build's vtable pointer instead of the one in the file.
- DirectPlay is looked up at run time, so the game starts without it. Received maps, objects, news and slots are bounds-checked. The server connection closes its own event handles, which the original leaked.

About 125 original bugs are kept and marked `QUIRK:`.

## Files

- `notes/`: the function map, the full list of function starts, the imports, vtables and initialisers, a survey of strings and APIs, and `symbols.json` with the recovered names.
- `tools/`: as in 1.1b, plus the tools for missed functions (`allfuncs.py`, `decomp_missed.sh`, `ghidra/`), `iat.py` for imports, `vtables.py`, and the generators for the item tables and initialisers.
