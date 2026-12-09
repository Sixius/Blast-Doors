# 2.01 -> 2.03: the game itself

Area: 0x4065b0-0x4182e0 (shots, fire, shopping, ai, items, weapons, tank, objects, world, round,
present, effects, render, terrain), 0x4278d0-0x42f270 (store) and 0x435590-0x43c580 (panels,
battle).

## Summary

The game rules did not change in 2.03. No balance number, AI rule, weapon, supply or upgrade
value, map generator setting or battle rule differs from 2.01. The only player-visible changes
here are in the store and the battle toolbar, and they come from the new widget library and
Help dialog:

1. **Help buttons work.** The Help button in the store (0x49fb6c) and on the battle toolbar
   (0x43a6f8 in the battle's static initialiser) now call `HelpClick` (0x42e4e0, new), which
   opens the new Help dialog (`ShowHelpDialog` 0x41f7b0, `Art/HelpDlg.bmp`, dialogs.cpp). The
   entry screen's Help button uses the same function (0x42339e). In 2.01 all three called the
   empty `F1Pressed` and did nothing. The F1 key itself still calls the empty `F1Pressed`
   (MainWndProc 0x439690), so **F1 still does nothing** in 2.03.
2. **Regression: weapon designer names can't be typed any more.** In 2.01 the designer's
   "Name+Description" boxes were `Label`s that `SetText(buf, 0x14)` / `SetText(buf, 0x96)` made
   editable, so a player could rename a design and write its description. 2.03 builds them as
   read-only `Text` widgets (0x42d180, 0x42d210: 0x41-byte objects, constructor 0x402dd0, `Key`
   ignores input), and `BuildStore` (0x42d760) and `DesignSelect` (0x42e9a0) only point them at
   the design's name and description (`Text::SetText` 0x402e60). The stats of a design can still
   be changed and saved; its name and description stay as they are (the defaults from the weapon
   table, or what a 2.01 save stored).
3. The ordering-form `Panel` reports widget type 0xb instead of 9 (0x42dc10). No effect seen in
   the store: nothing in the game tests for this panel's type.

## How this was checked

- Every 2.03 function in the area was paired with its 2.01 function and compared twice: as
  Ghidra pseudocode (`notes/diffs`) and as disassembly with addresses normalised (a script in the
  D scratch folder: functions Ghidra missed are covered too). Every difference was read. Apart
  from the items above they are compiler noise: other register allocation, reordered operands of
  `+` and `*`, swapped evaluation order of independent calls (`AiPickWeapon` 0x40abf0/0x40acd0
  multiply the same four stats), different typing of the map array (`0x4649c4`), moved jump
  tables, relocated globals and vtables.
- Identical-code folding moved some tiny functions: the tank's `HitTest`/`DrawGround`/`DrawLines`
  code now sits in the objects module (0x410480, 0x410520, 0x410b00), and the objects' `Type()`
  methods share code with widget methods (0x401b60, 0x401620, 0x410ae0, 0x410b10). Same values
  (OT_TANK 0 ... OT_MINE 5).
- Static tables: the weapon (0x40dea0), supply (0x40ba70) and upgrade (0x40bf90) initialisers and
  the object table (0x40ff20) are textually identical to 2.01, numbers included. The initialised
  data that the area's source tags (critical-hit table, bunker prices 0x44d3d8/0x44d3f0, team odds,
  terrain and render tables, store layout rectangles, panel brushes and texts) is byte-identical
  apart from pointers.

## Fixed bugs / new bugs

- No 2.01 bug in the area is fixed in 2.03. All the 2.01 QUIRKs in these files still apply
  (Defences' pen index past the table, SpawnSplit's leak, the supply loops over 51 entries,
  AiPickTarget's uninitialised result, and so on).
- New: the read-only designer name above (2).
