# 2.03 -> 2.04 changes: the game itself

Area:
- Game rules, 0x4065c0-0x41831f: shots, fire, shopping, ai, items, weapons, tank, objects,
  world, round, present, effects, render, terrain.
- The store, 0x427910-0x42f35f, including the new bank.
- The battle screen, 0x4356e0-0x43c76f: panels and battle.

All addresses are 2.04 addresses. "2.03" means Blast Doors 2.03
(June 1999); "2.04" means the July 1999 build, whose ReadMe still says p2.02.

## Player-visible

### New features

1. **Militech Banking Service (the bank).**
   - Each tank has a bank balance. It is a new field: `Tank::bank` at +0x7c. The Tank grew
     from 0x90 to 0x94 bytes.
   - The store's last tab (prestige / auto-buy page) has a new middle section, "Militech
     Banking Service", with two buttons:
     - **+500** (`BankDepositClick` 0x42ea00 -> `Tank::BankDeposit` 0x40db80) moves $500 from
       cash to the bank. Nothing happens if you have less than $500 cash.
     - **-500** (`BankWithdrawClick` 0x42ea10 -> `Tank::BankWithdraw` 0x40dbb0) moves $500
       back to cash. If the bank holds less than $500, it moves everything that's left.
   - The help text reads "Bank your cash.  Earn 1% each season. Save up for the REALLY BIG
     STUFF."
   - Interest: after every round the bank pays 1%, rounded to the nearest dollar
     (`bank += (bank + 50) / 100`), with no cap. That code is in `ScoreRound` 0x427580 on the
     results screen; see changes-A.
   - The store header shows the balance as "Bank N" under the round countdown position, next
     to Cash (`HeaderPoll`, 0x42b3f0 area).
   - (tested: deposit twice, then withdraw once, from $5000 gives Cash $4000 / Bank 1000,
     then Cash $4500 / Bank 500, the same as the original 2.04 exe.)
2. **The auto-buy systems and the bunker page are no longer shareware-locked.** In 2.03 the
   four auto-buy buttons (Waco, Wasp, Whip, Wood) and the bunker page carried a
   registered-version check. 2.04 builds and draws them unconditionally (`BuildStore`,
   `BunkerPoll`, `AutoShopPoll`). The auto-shops (0x40dd40-0x40de60) also always buy
   improvements now; 2.03 skipped that step in the unregistered build.
3. **Store header rearranged** (`HeaderPoll`):
   - Left column: Cash, Round, Storage.
   - Right column: Bank, Prestige, Devices.
   - The network countdown moves to x=200 on the first line.
   - (tested against the original: identical layout.)
4. **Prestige / bank / auto-buy page redesigned** (`AutoShopPoll`, `s_pAutoBtns` and
   `s_pszShopHelp` 0x456ddc):
   - Three section headings: "Raise/Lower Prestige", "Militech Banking Service",
     "Automated Purchase Systems".
   - The three green divider lines are gone.
   - New, shorter help texts, for example "Earn prestige by donating to worthwhile charites"
     (2.03: "Increase your prestige by donating to diverse worthwhile charites"). The
     spelling mistakes ("charites", "You cash") are in the original.
   - The buttons moved to make room for the bank section.
   - (tested: pixel layout matches the original.)

### AI changes

5. **Computer players now shoot at decoys and crates** (`AiPickTarget`, ai.cpp 0x40a860 area).
   - 2.03 picked only among living tanks.
   - 2.04 draws a random object from the whole object list (`NthObject` 0x410110):
     - A crate is a valid target.
     - A decoy counts as its owner's tank. The AI is fooled by decoys, except its own, which
       it skips.
     - Wrecks, mines and other objects are skipped, as are dead tanks and the AI itself.
     - Team odds are unchanged (`s_nTeamOdds` 0x452720: 1, 1, 1, 3, 10).
   - Before 2.04 the Mark I Decoy, Hide'n'Seek, Scatter and Super Scatter did nothing against
     computer players, apart from silencing the firing tank's quips. Now they draw fire.
   - `AiChooseWeapon`: against a crate the AI simply fires its biggest blast
     (`AiBiggestBlast`). Against a decoy it chooses as if facing the owner's real tank.

### Balance

6. **Brick Yard is a Multi Strike instead of a Multi Launch** (weapon 23, type 8 -> 9,
   `InitWeapons` 0x40def0).
   - In 2.03 the nine mines were launched from the tank as nine separate shells.
   - In 2.04 one shell flies and splits into the nine mines where it lands, like the Brick
     Layer.
   - The store price and prestige value are computed from the warheads. A Multi Strike prices
     its warheads at speed 0 instead of the weapon's speed (10), so Brick Yard is slightly
     cheaper. The AI also aims it differently: it test-flies non-Multi-Launch weapons.
   - The description still says "Fires 9 Landmines".
7. **Mud Ring spreads its six mud balls evenly** (weapon 27).
   - 2.04 warhead offsets: (30, 20), (30, -20), (0, 40), (0, -40), (-30, 20), (-30, -20).
   - 2.03: the uneven (36, 24), (36, -20), (0, 48), (0, -48), (-36, 20), (-36, -24).
   - The ring is tighter and symmetrical. Its price and prestige change with it, because the
     spread is part of the formula.
8. **Split warheads that have their own direction now bounce up** (`SpawnSplit` 0x407f50).
   - When a Multi Strike shell splits into warheads with a direction offset, each piece now
     gets the shell's vertical speed reversed and halved (`vz = -(vz / 2)`).
   - 2.03 kept a third of it, still pointing down.
   - Only Mud Ring has such warheads, so its mud balls now pop up and outward from the impact
     instead of being driven into the ground next to it.
9. No other weapon, supply, upgrade, bunker price, team odds or map table number changed. The
   supply (0x40baf0) and upgrade (0x40c010) tables are textually identical to 2.03.

### Text

10. **New weapon descriptions for 19 weapons** (`InitWeapons` 0x40def0). Most replace 2.03
    placeholders:
    - Hammer, Mini Driver: were "Working" / "Working...".
    - Brick, Brick Layer: were "Fires One Landmine" / "Fires 3 Landmines".
    - Baba Booey: was "Mega Dirt Bomb".
    - Hop'N'Skip, Pop'N'Fresh, TriPalm: were short one-liners.
    - Mark I Decoy, Hide'n'Seek, Scatter, Super Scatter, The Great Escape: were "Decoy",
      "Scatter" and similar.
    - 60" Shell, Fog Cutter, Hail Mary, Trump, Mini Napalm: rewritten.
    - Mud Ring: new.
    - The texts keep the original typos and run-together words ("proficiencyat",
      "Republi"). They are reproduced byte for byte.

### Fixed bugs

11. **No second kill on a dying tank** (`DamageTank`, fire.cpp 0x40a18f area). A hit that
    leaves a tank at 0 structure only counts as a kill (and sends `NetSendKill`) if the tank
    is not already dying. In 2.03 every further hit on a tank in its dying turn scored
    another kill for the attacker.
12. **The round ends right after the last tank dies** (`EndTurn` 0x437e60). A tank that has
    just had its dying turn now dies before the round-over test. 2.03 tested first, so the
    round went on for one extra turn after the last tank's final shot. 2.04 also checks the
    active-tank pointer for NULL.
13. **Network clients count deaths** (`Tank::Die` 0x40d530). The dead counter and the
    +50 radiation per death are updated on every computer. In 2.03 only the host did it, so
    a client's radiation gauge and "dead" count stayed at their start-of-round values until
    the next sync.
14. **ARM page null check** (`ArmPoll` 0x436390). It returns before drawing if there is no
    active tank or weapon. 2.03 dereferenced both, which could crash between rounds.
15. **Quit asks first.** The store's Quit button (`QuitClick` 0x42e5a0) now goes through
    `ConfirmQuit` ("Are you SURE / you want to QUIT?", dialogs.cpp, see changes-A).
    2.03 quit at once.

### Battle screen

16. **Scanner bars jitter** (`DrawScanStats` 0x435e40, rewritten).
    - On the scan page each enemy stat bar is now off by a random amount that depends on the
      scan error (`g_nScanLevel * 3 + 1` percent).
    - The outline of the maximum is off by a third of that.
    - Both are redrawn with new random numbers every frame, so they flicker, and both are
      clamped to the 80-pixel bar. 2.03 drew the level exactly.
17. **Status box rearranged** (`DrawStatus` 0x438e90). The text moved 6 pixels left and
    up, and "Score:" now comes before "Kills:" (2.03: kills, then score). (tested against
    the original: identical.)

## The 2.03 regressions

From `2.03/notes/changes-D.md`:
- **F1 still does nothing.** Kept. `BattleWndProc` and the other screens still call the
  empty `F1Pressed` for VK_F1. The Help buttons work, as they did in 2.03.
- **Weapon designer names can't be typed.** Kept. The designer's name and description
  boxes are still read-only `Text` widgets (`s_pNameLabel` 0x4a0048, `s_pDescLabel`
  0x4a01a4).
- **Ordering-form Panel type 0xb.** Unchanged and harmless.
- **2.01 quirks** (SpawnSplit's leak, AiPickTarget's uninitialised start value, the supply
  loops over 51 entries, Defences' pen index) are all kept. AiPickTarget was rewritten, but
  its result still starts as the object count cast to a pointer. If every draw is skipped,
  that garbage value is returned (QUIRK comment in ai.cpp).

## Not visible

- **Round start split in two** (round.cpp):
  - `StartNewRound` 0x412d00 = `StartRound` + `ResetRoundState`.
  - `ResetRoundState` 0x412d10 clears the dead count, the kill streak and the radiation, sets
    `g_bNewRound`, phase 0, speed 1, turn time 0xc000, view angle 0 and tilt 45.
  - `StartRound` 0x412d60 keeps the rest: the round counter, turns, shots, blast log,
    objects, map and tank placement.
  - The new-game path calls `StartNewRound`. Between rounds, the results screen calls
    `ResetRoundState` when it switches to the store, and the battle screen calls only
    `StartRound`.
  - The net effect is the same as 2.03, except that the round's radiation and dead count are
    cleared before the store instead of after it.
- The `Trace` lines in `NewGame`, `NameNetPlayer`, the store's battle transition and the
  shot replay's build-damage string were removed. They only wrote to the debug log.
- `Object* NthObject(int n)` (0x410110) is new: the n-th used object slot, used by the AI.
- Everything else that the work list flagged in world, effects, render and terrain was
  checked and is compiler noise, or comes from the Tank's 4-byte growth (field offsets
  +0x7c..+0x90 moved up by 4).

## How this was checked

- Each function in the work list for these files was compared with its 2.03 counterpart.
  The disassembly was compared with addresses normalised, and every remaining difference was
  read. The weapon table was regenerated from the 2.04 exe and diffed line by line against
  the 2.03 source.
- The reconstruction was built in both configurations (windowed test build and the
  BD_ORIGINAL full-screen build; the second was compile-only, never run).
- Tests drove a windowed copy of the reconstruction and a windowed copy of the original 2.04
  exe (only its full-screen flag patched). Window messages were posted to each copy and the
  screens captured with PrintWindow. Screens compared:
  - every store tab;
  - the bank page before and after deposits and a withdrawal;
  - the bunker page;
  - a battle run of about 30 turns.
- Limits: the store's garage background and the weapon list's look (font, translucency) are
  drawn by widget code (changes-A). Network play was not tested; the client-side `Die`
  change was read from the code only.
