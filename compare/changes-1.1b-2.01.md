# Blast Doors 1.1b → Blast Doors 2.01

This is a player-facing list of changes, taken from the two reconstructions, `1.1b/src` and `2.01/src`. Each claim cites a source file and an original exe address. "QUIRK" refers to a note in the reconstructed source. **(uncertain)** marks things that were read from the code but not confirmed in play.

Version 2.01 is a ground-up C++ rewrite. It moves from DirectX 3 to DirectX 5 (IDirectDraw2) and adds DirectPlay networking. Very little 1.1b code carries over unchanged, so treat every system below as reimplemented.

---

## 1. Weapons, supplies, upgrades

### Weapons
- **The arsenal grows from 20 entries to 51.** 1.1b has 12 warheads, 3 napalm-type weapons, Rocket Jumper, HoloJumper I-III and Truce Sparkler (1.1b `gamedata.cpp` `g_Weapons` 0x42aeb0). 2.01 has 41 stock weapons, 8 player-designed slots (Design 1-8, slots 41-48), Truce Sparkler (49) and Doomsday (50) (2.01 `weapons.cpp` InitWeapons 0x40d7d0).
- **New weapons in 2.01:**
  - Shells: Hammer, 60" Shell
  - Single warheads: Mayday, Mini Driver, Fog Cutter, Hail Mary, Trump
  - Multi-warhead: Tricorn, Rolling Stones
  - Landmines (new): Brick, Brick Layer, Brick Yard
  - Mud: Mud Ball, Baba Booey, Mud Ring
  - Napalm: Mini Napalm, Hop'N'Skip, Pop'N'Fresh, TriPalm
  - Jumpers and decoys: Wobble Hopper, Mark I Decoy, Hide'n'Seek, Scatter, Super Scatter, The Great Escape
- **Removed:** HoloJumper I, II and III. The decoy and scatter weapons take their place.
- **New weapon stats:**
  - Each weapon has an accuracy ("speed") that adds to or subtracts from the tank's aim.
  - Each weapon has a critical-hit chance (0-10).
  - "Blast" and "burn" are now called Power and EMP (2.01 `weapons.cpp` 0x40d7d0).
- **Prices and fame are calculated, not listed.**
  - In 1.1b, each weapon has a fixed cost and prestige requirement.
  - In 2.01, PriceOf (0x40ed50) and FameOf (0x40efe0) compute both from power, EMP, size, crit, accuracy and warhead count, multiplied by a per-type factor:
    - Price factors {1, 1, .6, 2, 1.5, 1, 60, 150, 1, 1}
    - Fame factors {1, 1, .1, 2, 1, 1, 80, 200, 1, 1}
  - The results match the 2.01 manual Appendix A, with two exceptions: the manual lists Wobble Hopper at 31 and Hide'n'Seek at 55, but the code gives 32 and 56.
- **Most familiar weapons cost more in 2.01:**

| Weapon | 1.1b cost / prestige (gamedata.cpp 0x42aeb0) | 2.01 cost / fame (manual App. A = PriceOf/FameOf) |
|---|---|---|
| Tracer | 1 / 0 | 1 / 1 |
| Little Boy | 60 / 20 (radius 60, blast 90, burn 30) | 240 / 213 (power 120, EMP 60, size 65, crit 3) |
| Fatman | 70 / 0 (radius 80, blast 50, burn 25) | 184 / 162 (power 90, EMP 22, size 90, crit 2) |
| Napalm | 40 / 0 | 75 / 17 |
| Mega Napalm | 80 / 120 | 220 / 57 |
| Blues Bomb | 85 / 160 (blast 10, burn 150) | 109 / 109 (power 105, EMP 135, size 30, crit 5) |

  In 1.1b, the manual's sizes for Little Boy (70) and Fatman (110) don't match its own code, which uses radius 60 and 80.
- **Weapon Designer (new):** a store tab where you build a weapon in one of 8 slots (2.01 `weapons.cpp` setters 0x40f430-0x40f7b0).
  - Accuracy −99..99, size 5..99, power and EMP 0..999 (limited by weapon class), crit 0..10.
  - Warhead offsets ±50.
  - Saving a design sells back any copies you already hold (`store.cpp` SaveDesign 0x42dbb0).
  - Bugs are listed in section 8.
- **Launch power** = weapon accuracy + the tank's maximum power. The Windsock and Wind Meter each add another +10 (`weapons.cpp` Weapon::LaunchPower 0x40ea00).

### Supplies (1.1b "items")
- **12 supplies become 20**, five of each kind (2.01 `items.cpp` InitSupplies 0x40b2f0). The new ones are Enriched Lead, Durratanium, NASA Coil, Bohr Coil, Pipeline, Shadow Chips, Krypton and Bucky Balls.
- **Restore amounts changed.** In 1.1b (`gamedata.cpp` `g_Items` 0x42b148), Steel/Titanium/Durralloy restore 15/40/60. In 2.01 they restore 10/20/40, and Enriched Lead and Durratanium restore 75 and 150. Other 2.01 values:
  - Coils: Holding 15, Battle 30, Tesla 60
  - Chips: Silicon 8, Synaptic 30, HyperNeural 60
  - Coolants: Freon 5, Nitrogen 10, SuperFluid 100
- **Supplies are much more expensive.** Price = tier[value/20] × value / divisor[kind] (`items.cpp` 0x40c2b0). For example:
  - Steel: 8 → 17
  - Silicon: 1 → 18
  - SuperFluid: 9 → 200
- **No more prestige locks on supplies.** 1.1b locked Durralloy at 90 prestige, HyperNeural at 50, and so on. In 2.01 supplies instead have a fame value (`items.cpp` 0x40c2f0) and the store only stocks a limited number of each (section 2).

### Upgrades → "Devices"
- **6 upgrades become 36 devices** (2.01 `items.cpp` InitUpgrades 0x40b810; 1.1b `gamedata.cpp` `g_Upgrades` 0x42b388).
- **Price and prestige changes for the devices 1.1b already had:**

| Device | 1.1b cost / prestige | 2.01 cost / prestige |
|---|---|---|
| Subterra Radar | 500 / 0 | 250 / 10 |
| Neutrino Scan | 800 / 40 | 800 / 20 |
| EMC Upgrade | 500 / 0 | 300 / 30 |
| Neutrino Armor | 200 / 40 | 1000 / 60 |
| ABLaser 20 | 1500 / 100 | 1500 / 100 |
| ABLaser 50 | 4000 / 200 | 3000 / 200 |

- **New devices (cost/prestige):**
  - Optical Ranging 80/0, Shimmer 100/20
  - AAG 750/0
  - Barrel Stabalizer 200/50 (spelled that way in the game), Segmented Armor 1500/180
  - Windsock 80/20, Wind Meter 240/50
  - Warehouse Baffles 250/60
  - Land Anchor 400/100, Gravity Field 1200/200
  - Shields: Rotating 700, MultiPhasic 1500, Ablative 3000
  - Circuit Breakers 500, EMP Shunt 1000, Voodoo 2000
  - Flame Retardant 400, Structural Cooling 800, Hyper Asbestos 1600
  - Analyzers: Radiation 600, Finance 1000, Gossip 800
  - Handyman I/II/III 1000/2000/3000
  - Broadcast: Combat Camera 250/0, Radio Broadcast 600/60, 3V Broadcast 1500/150
  - Doomsday Bomb 5000/250, Device Hardpoint 500/50
- **Device effects** (2.01 `tank.cpp` / `fire.cpp`):
  - **Damage reduction sets** (shields, EMP, fire): the first device in a set cuts damage to 90%, the second takes off another 15 points, the third another 25 (`tank.cpp` DamagePercent 0x40d4a0).
  - **Handyman I/II/III:** repairs 5/10/15 points of all four stats each turn (`tank.cpp` NewTurn 0x40cd10).
  - **Land Anchor, Gravity Field:** each cuts push damage by 25. **Barrel Stabalizer:** stops the jolt and the angle reset on reboot (`fire.cpp` PushTank 0x408b10, JoltTank 0x4091a0).
  - **Combat Camera, Radio, 3V:** +10/+15/+25% score from damage you deal (`fire.cpp` DamageTank 0x408df0).
  - **Doomsday Bomb:** a dying tank fires weapon 50 (`ai.cpp`/tank DyingTurn 0x4099c0).
  - **Device Hardpoint:** takes the "Hardware Malfunction" crit in place of another device.
  - **Anti-missile defences** (`fire.cpp` 0x407d70):
    - Ranges (squared, in cells): AAG 300, ABL20 50, ABL50 150.
    - A shot is stopped when rand%200 (AAG), rand%300 (ABL20) or rand%500 (ABL50) ≤ the defending tank's max computer.
    - 1.1b had only the two ABLasers.

---

## 2. Game rules

### Set-up (entry screen)
| | 1.1b (`entry.cpp` EnterEntryScreen 0x4174d0, EntryClick 0x418ac0) | 2.01 (`entry.cpp` defaults 0x41f320) |
|---|---|---|
| Players | 1-7 opponents, default 1 | 2-8 tanks, default 4 |
| Human players | 1 | Any slot can be human or computer: hot seat (SetSlotHuman 0x420a10, PlayHostClick 0x424ac0) |
| Starting cash | 1000-10000, default 3000 | 1000-10000, default 5000 |
| Edges | Void / Rock / Wrap / Bounce / Surprise | Void / Rock / Bounce / Wrap / Random |
| Rounds | 1, 5, 10, 25, 50, 100, 250, forever; default 1 | Same table (−1 = unlimited); default 10 |
| AI skill | Brains 0-4, default 2 | Mouse / Cat / Pig / Human / Computer |
| Teamwork | 0-4, default 2 | Comp++ / Comp / Even / Human / Human++ |
| Gravity | none | 1-21, default 10, shown as a % |
| Radiation limit | none | 75-600 in steps of 75. The initial value is 600, but NewGame resets it to 300 (`round.cpp`/`entry.cpp` NewGame 0x412460) |

### Map generation
- **1.1b has one terrain style** (`world.cpp` NewWorld 0x410570): a midpoint-displacement height field, a round arena, growth, a town and four roads. The map is reseeded every round from timeGetTime (`store.cpp` StartGame 0x419940).
- **2.01 has 13 terrain styles** (`world.cpp` CreateMap 0x410390, BuildMap):
  - Foothills (most common), Highlands, Lowlands, Jungle, Desert, Buttes, Gopher, Goons, Mound, Bowl and Cross.
- **New map contents in 2.01:**
  - Crates: one for every $2000 of starting cash (0x411cb0).
  - 0-4 unowned landmines (0x411db0).
  - Villages of radius 3-8 with roads that are sometimes missing (0x411940).
- **Shared maps:** the seed is round start time + round number, so every computer in a network game builds the same map.
- **"Random" edge** picks the edge style at random each round (`world.cpp` 0x410390). 1.1b's "Surprise" picked one per order with rand&3 (`store.cpp` OrderDone 0x419cb0).

### Tank stats
- **Starting stats are lower.**

| | Structure | Shields | Computer | Coolant |
|---|---|---|---|---|
| 1.1b (`gamedata.cpp` 0x42ae90) | 75 | 150 | 120 | 80 |
| 2.01 (`tank.cpp` g_nStatInit 0x44c350) | 50 | 50 | 80 | 20 |

  - 2.01 also starts every tank with warehouse capacity 100 and 5 device slots.
  - 1.1b scales its stats by (round+49)/50 each round (`store.cpp` StartGame 0x419940).
  - 2.01 doesn't scale stats. You raise them yourself in the new **Bunker** tab:
    - Step sizes {5, 5, 5, 5, 10, 1}, prices per point {10, 5, 6, 4, 3, 100}.
    - An upgrade costs (cap+step)×price and sells back for (cap−step)×price, with a maximum of 990 (`tank.cpp` BuyStat 0x40d290, StatCost 0x40d370).
- **Maximum power** = (structure+1)×90/(cap+1) (`fire.cpp`/tank FullPower 0x409810). In 1.1b, power was capped at structure (`shot.cpp` FireShot 0x409430).

### Aiming accuracy (player-visible: 2.01 tanks miss)
- **1.1b:** shots only go astray when the computer stat is below 100 (bearing), 80 (power) or 60 (elevation). Base computer is 120, so shots fly true (`shot.cpp` FireShot 0x409430).
- **2.01:** e = rand%100 − (weapon accuracy + current computer + wind devices). A positive e adds angle error e, power error e−15 and tilt error e−30 (`fire.cpp` LaunchShot 0x4071f0). Base computer is 80, so a weapon with accuracy 0 misses about one shot in five.

### Damage, critical hits, radiation
- **Damage** (`fire.cpp` DamageTank 0x408df0):
  - Power hits shields first, then structure.
  - EMP hits coolant, then computer, then structure.
  - Every hit also lowers the maximum of each stat it damages by the weapon's crit value.
  - Damaging yourself scores negative points.
  - Hits jolt the tank with n = damage/10 + 2.
- **Critical hits are new in 2.01.** The chance is weapon crit/25 (`fire.cpp` CriticalHit 0x4092f0; table 0x450480, odds {2,2,2,5,1,1,1,1,4,5,1}/25). Possible results:
  - Reactor Meltdown, Power Couplings, Defenses Penetrated. These three show their text and do nothing (QUIRK, see section 8).
  - Computer Reboot.
  - Half of max structure, shields, computer or coolant.
  - Weapon Stocks.
  - Vital Supplies.
  - Hardware Malfunction (lose a device).
- **Radiation is new.**
  - Every death adds 50 radiation (`tank.cpp` Tank::Die 0x40cdd0).
  - Once radiation reaches the limit, survivors get no survival bonus; the results screen shows "*RAD*" (`results.cpp` ScoreRound 0x425fe0).
  - A RAD/DEAD banner shows in battle (`panels.cpp` ShowBanner 0x431df0).
- **Edges** (`fire.cpp` PushTank 0x408b10):
  - Void: falling tanks die with a scream, and the kill is credited.
  - Rock: halves your stats.
  - Wrap.
  - Bounce: makes a "boing" sound.
- **Napalm** damages anything standing in it: 3× burn damage and 12× burn EMP, crit 8 (`fire.cpp` BurnObjects 0x408860).
- **Crates** give one of: $100 × number of tanks, +1 prestige per tank, or a Rocket Jumper blast (`fire.cpp` CrateBonus 0x4096e0).

### Turn flow
- 2.01 rounds have a turn timer of 0xc000 (`round.cpp` StartRound 0x412510).
- The first round resets loadouts and cash, shuffles colours and gives everyone unlimited Truce Sparklers (`round.cpp` FirstRound 0x412610).
- When no humans are left, the game speeds up: speed 10, or 4 in a network game (`tank.cpp` Tank::Die 0x40cdd0).
- In network games, destroyed tanks stay on the map as wrecks.

### Scoring and prestige
- **1.1b** (`results.cpp` ScoreRound 0x419200):
  - Points = battle score + kills×500 + 1500/survivors.
  - Cash bonus = start/10 + start×points/10000.
  - Prestige = rank table {0,0,1,2,3,4,6,8,10,0}[players beaten+1] × length scale {50,25,21,18,15,12,10,10}/10. Short games give more prestige per round.
  - The results table is sorted by prestige.
- **2.01** (`results.cpp` ScoreRound 0x425fe0):
  - Survival bonus 1500 per surviving tank, unless radiation has hit the limit.
  - Kills ×500, plus damage points.
  - Everyone gets a cash bonus of (round+49)×20, plus a share by place (players below you × bonus/(n−1)).
  - Prestige +(players below you)×10/(n−1), so 0-10 per round with no game-length scaling.
  - The table is sorted by total.
- **Prestige can be bought and sold in 2.01:**
  - Buy +10 prestige for (prestige+10)×50.
  - Sell 10 prestige for (prestige−10)×50 (`tank.cpp` BuyPrestige 0x40d3d0).

### Store economy
- **Full refunds:** selling a weapon or supply returns its full price (`tank.cpp` 0x40d020, 0x40d150).
- **Warehouse limit:** total stock is capped by the warehouse stat (default 100), and devices by the device-slot stat (`tank.cpp` BuyWeapon 0x40cf40). 1.1b's cap was 250 of each item.
- **Limited stock** (`store.cpp` LoadTankLoadout 0x426590):
  - Weapons: (prestige+25)/(fame+prestige/35) of each.
  - Supplies: (prestige+15)/(fame+prestige/25) of each.
  - A weapon shows "Need Prestige" when its fame > prestige+25 (`store.cpp` WeaponText 0x42c940).
  - Devices still need prestige to buy (`tank.cpp` BuyUpgrade 0x40d1c0).
- **Leaving the store with money left:** the warning shows above $999 in 2.01 (`store.cpp` CheckLeaveStore 0x426690) and above $499 in 1.1b.

---

## 3. AI

- **Choosing a target:** weights by skill are {1,1,1,2,5} in 1.1b (`player.cpp` PickTarget 0x406400) and {1,1,1,3,10} in 2.01 (`ai.cpp` 0x4506d0). Smart 2.01 AIs focus on one target much more.
- **Choosing a weapon:**
  - 1.1b picks at random (`player.cpp` ComputerTurn 0x4060e0). It uses a sparkler when alone or when money < rand&63.
  - 2.01 (`ai.cpp` AiChooseWeapon 0x40a2d0): if brains ≤ rand&3, it picks at random. Otherwise:
    - napalm into a valley
    - the biggest blast into a crowd
    - or its best weapon
  - For the last shot, 1.1b picks at random (`player.cpp` LastShot 0x4062c0). 2.01 uses its biggest blast, or Doomsday.
- **Aiming:**
  - 1.1b (`player.cpp` AimAt 0x4064d0) adds a deliberate error of (4−brains)×2 to bearing and ×10 to elevation, then homes in by bisection in s_nAimSteps{1,2,3,5,8}+rand&3 steps.
  - 2.01 (`ai.cpp` AiAimAt 0x40a8d0) walks through tilt and power with trial shots. It has no skill-based error; its misses come only from the computer-stat accuracy roll (section 2).
- **New 2.01 AI behaviour:**
  - Uses supplies when needed (AiUseSupplies 0x40a100).
  - Aims jumper weapons (AiAimJump 0x40a6b0) and decides when to jump (AiWantsJump 0x40af90).
  - Offers and accepts truces (AiWantsPeace 0x40ae00, has QUIRKs).
  - Fires Doomsday when dying (DyingTurn 0x4099c0).
- **Shopping:**
  - 1.1b AIs buy a RandomOrder every round (`store.cpp` 0x406c90).
  - 2.01 AIs pick between ShopRandom and ShopBalanced with `(rand&3) < brains` (`round.cpp` ReadyForRound 0x412960). As written, smarter AIs use ShopRandom more often. ShopRandom (`shopping.cpp` 0x40a1a0 in 2.03) makes 500 random purchases and buys more prestige the smarter the AI is, so this is probably intended, not inverted.
  - Auto-shop modes are also offered to humans (section 4).
- **1.1b AI timing:** acts on a 1-in-8 chance per frame and uses all its items at once (`player.cpp` ComputerTurn 0x4060e0).

---

## 4. Screens and UI

- **New and redrawn art:**
  - Redrawn: title, logo, store, board, bunker, damage, sprites, back1/3/4 and the palette.
  - New: entry, final, garage, gmain, peace, plates, shop, skull and toolbar screens, dialog bitmaps (AddrDlg, LoadDlg, OkayDlg, OptsDlg), and a second palette, blast2.pal.
  - Unchanged: back2, bigbomb, waste.
  - Dropped from 1.1b: help0-13, Entrybut, Fin_btns, fulltool, toolanim, opt*, SKELETON, CDBLAST.PAL, stuff, entry1/2.
- **Help is gone.**
  - 1.1b has a 14-page help viewer (help*.bmp and BDtext/help.txt).
  - In 2.01, the Help button and F1 call an empty F1Pressed (`blast.cpp` 0x43bd20) and help.txt is not shipped. The 2.01 ReadMe admits "The help function does not operate", but manual section 1 still describes the help viewer.
- **Store:**
  - 1.1b (`store.cpp`) has 4 pages. Left-click buys 1, right-click sells 1. Items you can't use yet show "n/a need Prestige". Any key means "Order Done" (StoreWndProc 0x419e30).
  - 2.01 has 6 tabs: Weapons, Supplies, Devices, Bunker, Designer, and Prestige/Auto-shop.
    - Buy/sell buttons for 1, 5 or 25.
    - Each page has filters: All, Avail, Hide and Unhide.
    - Auto-shop modes: Random, Conservative, Offensive, Defensive (`tank.cpp` 0x40d590/0x40d630/0x40d6a0/0x40d710).
- **Order presets:**
  - 1.1b offers Default and Random orders (`store.cpp` 0x406ee0, 0x406c90). It remembers your round-1 order in blast.cfg (33 bytes; LoadOrder 0x41b280, SaveOrder 0x41b2e0) and scales it to your cash.
  - **2.01 doesn't remember your order.**
- **Hot seat:** the store passes between human players with a "Waiting for <name>" screen (`store.cpp` NextHuman 0x4264c0, SwitchStorePlayer 0x43a950).
- **Battle screen:** 2.01 adds the radiation gauge, RAD/DEAD banners and multi-page info panels (`panels.cpp`) **(details not compared item by item)**.
- **Results screen:**
  - In 2.01 it adds a 300 s countdown in network games.
  - The Save button is hidden in network games (`results.cpp` BuildResults 0x4261a0).
  - In 1.1b, the round display shows "/forever" for an endless game.
- **Quit confirmations:**
  - On the entry screen, 1.1b asks "Really Quit?" (EntryWndProc 0x417970). 2.01 quits at once (`entry.cpp` QuitClick 0x424a60).
  - The 2.01 Options dialog has a Quit button with a Yes/No confirmation (`dialogs.cpp` ShowOptions 0x41d490).
- **Options:**
  - Both versions have sound, voice and music volume sliders (1.1b `options.cpp` 0x404300).
  - In 2.01 the Options dialog stays non-modal in network games and pauses the clock otherwise.
- **Save/Load:**
  - 1.1b uses the standard Windows file dialogs (`game.cpp` 0x402970/0x402a40).
  - 2.01 has its own Load dialog over Saves\*.sav, with a Delete button that deletes without asking (`dialogs.cpp` 0x41cd90). The default name is Default.sav (`settings.cpp` SaveGame 0x43a6e0, LoadGame 0x43a780).
- **Version text:** the entry screen shows "Network v2.01", but the ReadMe header says "p2.02".

---

## 5. Networking and registration

- **Network play is new.**
  - In 1.1b, Net Play said "Coming soon" (`entry.cpp`).
  - 2.01 uses DirectPlay 3/5 over IPX, TCP/IP, modem or serial, plus "Blast Net", a lobby server at www.FFIends.com (`net.cpp` 0x4353c0-0x439d8f).
  - It has 20 game messages, chat, a player limit and host migration ("You are now the Host").
  - Session names are "<callsign>'s <place>", from a list of 12 places.
  - A callsign is required: an empty one is rejected with "Blank names suck hard."
- **Network games turn some features off:** cheats, the Save button, and the modal Options pause.
- **Registration:**
  - 1.1b: a "Feed me" shareware panel on the entry screen. The ReadMe says registered users get the cheat codes.
  - 2.01 (`settings.cpp` CheckRegkey 0x43a240): an unregistered copy plays everything locally. In network games it can't use Bunker stat upgrades (`store.cpp` BunkerPoll 0x4273a0, NoStats in `tank.cpp`), and auto-shop skips them.
  - The 2.01 title screen shows "Support Shareware! Register Now for enhanced Network Play!" (`title.cpp` 0x454d30). The entry screen has a "Shareware" button and the text "will not fully support Network play".

---

## 6. Cheat codes

- **Where you type them:**
  - 1.1b: battle chat only, case-sensitive (`battle.cpp` ChatCommand 0x41cb20). Item cheats charge the normal price (Cheat100).
  - 2.01: typed in the store (CheatKey 0x43ad80 from StoreWndProc 0x426710) or in chat (`text.cpp`:197) (`settings.cpp` CheckCheatCode 0x43ade0).
    - Case doesn't matter, except for laser666 and laser999.
    - Cheats are free.
    - They are turned off in network games.

| Code | 1.1b | 2.01 |
|---|---|---|
| jump8888 | Bounce edge, only rocket jumpers | Bounce edge, unlimited jumper weapons |
| killme99 | yes | yes |
| shot1111 | yes | yes (shotfile.txt; QUIRK: the Edge field is always True) |
| laser911 | All 6 upgrades for everyone | AAG + ABL20 + ABL50 for everyone |
| sbullock | Turn fuse 0x200 / 0xf400 | Speed 10, fuse 0x200 / 0xc000 |
| Hercules | 100 Tesla Coils | 100 Tesla Coils |
| Superman | 100 HoloJumper III (QUIRK: charges the wrong item) | 100 Super Scatter |
| Oddyseus | Penetrators | 100 Penetrator |
| Poseidon | Blues Bombs | 100 Blues Bomb |
| ZeusHera | ABL20 (QUIRK: checks one upgrade, gives another) | AAG + ABL20 + ABL50 |
| crash666/777/888 | Moves the shot in flight | **removed** |
| music808 | Toggles music | **removed** |
| prestige0 | — | +100 prestige |
| auto4444 | — | All tanks become AI |
| oneman22 | — | Only your turns |
| laser333 / laser666 / laser999 | — | ABL20 / AAG / ABL50 for everyone |
| Comodore | — | Computer stat 200 (the source comment says coolant, but the code sets index 2 = Computer) |
| setrad<N> | — | Sets the radiation limit (QUIRK: no return) |
| Gilligan / XenaZone / Tripper4 | — | 100 Fatman / 100 Mud Ring / 100 TriPalm |
| peekaboo | — | +6 device slots, the three Analyzers, Neutrino Scan, Subterra and Optical Ranging |
| Doomsday | — | The Doomsday device |

---

## 7. Settings, data files, music, sound, quips

- **Folders renamed:** BDbitmap/BDmusic/BDquips/BDtext/BDwaves became Art/Music/Quips/Text/Waves. The 2.01 manual still says "BDtext/quip.txt" and "BDquips".
- **Settings:**
  - 1.1b keeps a binary blast.cfg (the remembered order).
  - 2.01 reads Blast.ini, which ships empty (0 bytes) (`settings.cpp` LoadSettings 0x439d90, SaveSettings 0x43a070). SaveSettings only writes if the ini's `Home` matches the computer name, so the shipped install never saves volumes or callsign (section 8).
- **Text files** (advert 32 lines, death 29, news 62, quip 97) are identical in both versions. help.txt is dropped.
- **Music:**
  - Added: Blast1-6.mid and Tiger6.mid. Dropped: TIGER2_1.MID. The other .mid files are byte-identical.
  - 2.01 picks a random song from Music\*.mid, so you can add your own MIDI files (manual 12.3; `music.cpp` CountFiles 0x419170, NthFile 0x4191d0, RandomFile 0x419280).
  - 1.1b moved on when a song ended by posting WM_COMMAND 0x66. 2.01 just clears g_bMusicPlaying in MidiProc, so the next song does not start by itself. In battle, a click starts one with a 1-in-32 chance (section 8).
- **Sound effects added:** AAG33.WAV (the AAG defence), BOING.WAV (bounce edge) and SCREAM.WAV (falling into the void).
- **Quips:**
  - The set is the same, except "Mr. Reagan. NO!" was renamed "Mr. Reagan. STOP!".
  - Every quip .wav differs at the byte level. They were probably re-encoded **(uncertain)**.
- **Saves:** Saves\<name>.sav (2.01). The file stores raw C++ vtable pointers, so saves only load in the exact same exe (section 8).

---

## 8. Bugs: fixed, new, and regressions

### 1.1b bugs that 2.01 no longer has (the code was rewritten, not patched)
- **Superman cheat:** charged the wrong item byte. 2.01 cheats are free and give the right item.
- **ZeusHera cheat:** checked bit 2 and granted bit 4. In 2.01 it gives AAG, ABL20 and ABL50 correctly.
- **Help history index:** never range-checked. 2.01 has no help at all.
- **Save dialog:** used a *.sav DefExt in the common dialog. 2.01 uses its own dialog.
- **Item refunds:** 1.1b's UseItem refund moved by half a table entry. 2.01 refunds full price from a computed value.
- **Shot buffers:** 1.1b memset past the end of its shot buffers. 2.01 rewrote the shot list.
- **Manual mismatch:** 1.1b's code used radius 60/80 for Little Boy/Fatman while its manual said 70/110. 2.01's manual and code agree on size, apart from the price/fame differences in section 1.

### Regressions: things that worked in 1.1b and are broken or gone in 2.01
1. **Help doesn't work.** F1 and the Help button call an empty function (`blast.cpp` F1Pressed 0x43bd20), and help.txt and the help bitmaps are gone. The ReadMe confirms it.
2. **Settings are never saved** in the shipped install. Blast.ini is empty and SaveSettings only writes when `Home` equals the computer name (`settings.cpp` 0x43a070). Related QUIRKs:
   - It writes keys as "Home==" and "BlastNet==" (doubled `=`).
   - Volume 100 is never written.
   - The command-line parser skips one character for an opening quote, so an unquoted or upper-case BLAST.EXE path finds no ini.
   - A Home value longer than 20 characters overflows a 16-byte buffer.
3. **No remembered order.** 1.1b saved your order in blast.cfg (`store.cpp` 0x41b280/0x41b2e0). 2.01 has nothing like it; auto-shop is the nearest thing.
4. **The entry-screen Quit button doesn't ask for confirmation** (`entry.cpp` QuitClick 0x424a60). 1.1b asked "Really Quit?".
5. **Unlimited-rounds games:**
   - The results screen shows no round or cash line (`results.cpp` ResultsDraw 0x425ac0).
   - Quit from the results screen exits without asking (`results.cpp` 0x426300).
6. **Music doesn't continue on its own.** After a song ends, MidiProc only clears g_bMusicPlaying (`music.cpp`) and no end-of-song message is posted. The only restart is in the battle window: each left click has a 1-in-32 chance of starting a random song while none is playing (`battle.cpp` WM_LBUTTONDOWN, 2.03 0x4392d0 module; same in 2.01). Other screens stay silent until a screen change plays music again. Confirmed in code for 2.01 and 2.03.
7. **Two cheat groups removed:** crash666/777/888 and music808.
8. **Tanks are weaker and less accurate:** base computer 80 versus 120, and stats no longer grow each round (section 2). This is a design change, but 1.1b players will notice it at once.
9. **The radiation-limit default is overwritten:** the entry screen initialises it to 600, and NewGame resets it to 300 (`round.cpp` NewGame 0x412460).

### New bugs in 2.01
- **Three critical hits do nothing.** Reactor Meltdown, Power Couplings and Defenses Penetrated only print their text (`fire.cpp` CriticalHit 0x4092f0).
- **Weapon Designer** (the ReadMe admits "Warehouse has bugs related to designer weapons"):
  - Only available when g_Round.type == 0, i.e. a single local human. It isn't available in hot-seat or network games (`store.cpp` BuildStore 0x42c280).
  - The ones-digit "down" arrow for Power and EMP sets the value to 0 instead of lowering it by one (`store.cpp`:1713).
  - The carry-limit check compares the weapon against itself (`store.cpp`:1624).
  - The help text for designer classes 3 and 4 is swapped (`weapons.cpp` 0x4543f0).
  - SetSub refuses any weapon above 0x30.
- **Possible wrong device:** the Warehouse Baffles effect (halving weapon and supply crit losses) checks device index 10, which is Segmented Armor; Baffles is index 13. Confirmed in code (2.03 `fire.cpp` CriticalHit cases 8/9; `items.cpp` table). Buying Baffles has no effect, and Segmented Armor gives both protections. Still present in 2.03.
- **Crashes from division by zero:**
  - A missing or empty Text\quip.txt (`text.cpp`:53).
  - Store stock for an item with zero fame (`store.cpp` LoadTankLoadout 0x426590).
- **Save files** store raw vtable pointers and use a 20-byte name buffer (`settings.cpp` 0x43a6e0/0x43a780). They won't load in another build, and long names can overflow.
- **The Delete button in the Load dialog** deletes without asking (`dialogs.cpp` 0x41cd90).
- **The store leaks 16 bytes on every poll** (`store.cpp`:791, :1037).
- **Networking QUIRKs** (`net.cpp`):
  - RecvClientScreen reads control[-1].
  - "Game Closed During Combat" is never sent.
  - Several leaks.
- **AI QUIRKs:**
  - The truce logic has QUIRKs (`ai.cpp` AiWantsPeace 0x40ae00).
  - The AI shopping choice looks inverted at first sight (`round.cpp` 0x412960), but is probably intended (section 3).
- **Cheat QUIRKs:**
  - setrad<N> doesn't return after setting the limit.
  - shot1111 always sets Edge to True.
- **Manual errors:**
  - Wobble Hopper and Hide'n'Seek prices are off by one.
  - Truce Sparkler is listed as 0/0.
  - The old BD* folder names are still used.
  - The help viewer is still described.
