# Blast Doors 1.1b: changelog

Fred's Friends published no change list for 1.1b. The notes below come from the `ReadMe.txt` and `Manual.rtf` that shipped with it. For later versions, see [../CHANGELOG.md](../CHANGELOG.md).

## 1.1b (9 September 1997)

The oldest version that survives, distributed as shareware by Sticksoft Corporation for Windows 95 and DirectX 3.

According to the ReadMe, it fixes "about a dozen" crashing, locking and halting bugs from 1.0, without naming them. One known problem remained: a player reported a crash on quit that the developers couldn't reproduce. Anyone who registered before 1 January 1998 was promised the network version, which became 2.01. The ReadMe also thanks five players, who were given a set of cheat codes.

## 1.0 (1997)

No copy of 1.0 is known. 1.1b ships the 1.0 manual (dated 16 June 1997) unchanged, so 1.0 probably had most of what 1.1b has:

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
