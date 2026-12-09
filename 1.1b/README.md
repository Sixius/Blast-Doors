# Blast Doors 1.1b

The source of Blast Doors 1.1b (September 1997), rebuilt from the shipped `Blast.exe`. All 374 functions of the game are reconstructed, and every screen works on Windows 11: title, entry, store, battle, results, options and help.

## The original exe

- `Blast.exe`, SHA-256 `31fa94b658a05f82d49705c7ad978a58e50ef294b87f25329ae4be21576ae683`. PE32, i386, GUI, image base 0x400000.
- Built on 9 September 1997 with Microsoft Visual C++ 5.0. The C runtime is linked in statically.
- Mostly C, with a few small C++ classes (a DirectDraw surface wrapper, a sub-rectangle view, a font class) and no RTTI. See `notes/classes.md`.
- It uses DirectDraw and DirectSound from DirectX 3, MIDI streaming through winmm, GDI, and the common file dialogs. No DirectInput, no DirectPlay.

| Range | What |
|---|---|
| 0x401000–0x41d0bf | The game: 374 functions, about 100 KB of code |
| 0x41d0c0–0x41d0d7 | Import stubs |
| 0x41d0d8–0x426fff | The MSVC 5.0 runtime (199 functions). Not reconstructed; the modern runtime replaces it, apart from `rand`/`srand`, which are copied exactly so the random sequences match. |

The MIDI player is Microsoft's MSTRCONV sample from the Win32 SDK, almost unchanged.

## The source

One `.cpp` per module of the original, in address order:

| File | Range | Contents |
|---|---|---|
| blast.cpp | 0x401000–0x4025ff | start-up, DirectDraw, window, fonts, sound banks, shut-down, the help dialog |
| game.cpp | 0x402610–0x402c1f | battle reset, save and load, the shot log |
| music.cpp | 0x402c20–0x4042f0 | MIDI file converter and stream player |
| options.cpp | 0x404300–0x4050df | the Options dialog |
| text.cpp | 0x4050e0–0x40550f | quip, death, news and advert lists; voice quips |
| sound.cpp | 0x405510–0x4060d7 | DirectSound, four buffers per effect |
| player.cpp | 0x4060e0–0x407f7f | computer aiming and shopping, tank placement, tanks, shots, shields |
| clock.cpp | 0x407f80–0x40811f | battle clock, vector angle |
| input.cpp | 0x408120–0x40942f | battle mouse and keyboard, toolbar |
| shot.cpp | 0x409430–0x40d09f | shots in flight, blasts, craters, napalm, damage |
| terrain.cpp | 0x40d0a0–0x40ea0f | the terrain renderer (see below) |
| present.cpp | 0x40ea10–0x40ef19 | work surface to screen, screen shake, trig tables |
| view.cpp | 0x40ef20–0x41056f | the 3D view: projection, backdrop, terrain, tanks, trails |
| world.cpp | 0x410570–0x4110cf | battlefield grid, terrain generator |
| palette.cpp | 0x4110d0–0x411af0 | palette, bitmaps, colour tables |
| infopanel.cpp | 0x412190–0x413cf0 | the sliding control panel |
| surface.cpp | 0x413e00–0x414640 | Surface, View |
| pixbutton.cpp | 0x414670–0x414c8f | picture buttons |
| pen.cpp | 0x414c90–0x415f69 | lines, shapes, text, seven-segment digits |
| panel.cpp | 0x415f70–0x4174cf | tool panel, gauges, turn lights, game-over letters |
| entry.cpp | 0x4174d0–0x418cea | main menu and game settings |
| results.cpp | 0x418d30–0x41993f | round results, scoring, the spiral wipe |
| store.cpp | 0x419940–0x41b37f | the warehouse |
| title.cpp | 0x41b380–0x41bc1f | logo, bunker doors, credits |
| main.cpp | 0x41bc20, 0x41bf60 | WinMain, MainWndProc |
| battle.cpp | 0x41bca0–0x41d0bf | the battle screen, turns, chat and cheat codes |
| gamedata.cpp | data 0x42ae90–0x42b6c0 | weapon, item and upgrade tables |
| crt.cpp | | `rand` and `srand` |

The terrain renderer was hand-written assembly in the original, with its own register conventions and no C behind it. It's kept as inline assembly, generated from the disassembly by `tools/asm2inline.py` (the spec is `asm/terrain.json`). The help pages (`helpdata.h`) and the item tables are generated from the exe by `tools/gen_helpdata.py` and `tools/gen_gamedata.py`.

## Differences from the original

Each is marked `WIN11:`. `build.bat original` builds without them.

- **Windowed by default.** 1.1b has a windowed mode in its code, but nothing ever turns it on. The reconstruction starts with it on.
- **Palette.** The Windows 11 desktop is never in 256 colours, so the 20 system colours came back black. `Palette::Load` falls back to the game's own.
- **Help dialog size.** Its fixed size assumed Windows 95's thin caption and borders, and Windows 11 cut off the bottom. It's now sized from the page.
- **Uninitialised values:** a bitmap handle in `LoadFonts`, and a new shot's screen position and blast time in `FireShot`. They were whatever was on the stack.
- **Backdrop.** `DrawWorld` read one row past the backdrop picture.

About 30 original bugs are left in and marked `QUIRK:` (`grep -n QUIRK src/*.cpp`). Some examples: drawing code that steps rows by a fixed 640 bytes instead of the surface pitch, surfaces left locked, `Pen::LineRel3` shrinking its clip rectangle on every call, cheat codes that charge or grant the wrong thing, and a `memset` that runs 4 bytes past the shot table. The music player also has two flags that are never set, so songs never loop and its tempo bug never runs.

## Tested

All on Windows 11, windowed. These all behave like the original: the title sequence; the entry screen and settings; the store (buying, selling, prestige locks, Random, the order remembered in `blast.cfg`); battle (firing, computer turns, craters, the `killme99` code); round results with cash and prestige; saving and loading; Options and Help. The full-screen `original` build starts and runs the title sequence.

## Files

- `src/`: the source. `build.bat` builds it.
- `tools/`: the scripts used along the way. `fnmap.py` makes the function map, `peek.py` reads data from the exe, `disasm.py` disassembles a range, `names.py` shows pseudocode with the recovered names, and `extract_rsrc.py` pulls out the resources.
- `notes/`: `function-map.md` (every function with its size, callers, callees, API calls and strings), `symbols.json` (the recovered names) and `classes.md`.
