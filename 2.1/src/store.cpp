// store.cpp - the store screen of Blast Doors (original module 0x427910-0x42f35f).
//
// Between rounds every human player shops here: weapons, supplies, devices (upgrades), bunker
// improvements (the six stats), a weapon designer (single-player only) and prestige plus the
// four auto-shop strategies.
//
// The screen: the garage picture slides in behind a clipboard ("board") that drops from the top;
// the ordering form is a Panel (its own surface, faded in) holding a header, the page tabs and
// six pages, one of which is shown. All widgets are static initialisers, defined here in the
// original's order (0x429c70-0x42d39f); BuildStore (0x42d870) puts them together each time the
// store opens.
//
// What the store sells is g_Loadout (0x49fe80): LoadTankLoadout copies the tank's own loadout
// there and adds stock that grows with the tank's prestige; "Avail" is that minus what is held.

#include <stdio.h>
#include <string.h>
#include <time.h>
#include "blast.h"
#include "widget.h"
#include "sound.h"

// ---------------------------------------------------------------------------
// Globals

Tank*                       g_pStoreTank;           // 0x49fe78  the tank shopping
static IDirectDrawSurface*  s_lpDDSGarage;          // 0x4a0008  Art/garage.bmp: the background
static IDirectDrawSurface*  s_lpDDSBoard;           // 0x4a000c  Art/board.bmp: the clipboard
static IDirectDrawSurface*  s_lpDDSStore;           // 0x4a0010  Art/store.bmp: buttons and tabs
static IDirectDrawSurface*  s_lpDDSShop;            // 0x4a0014  Art/shop.bmp: bunker pictures
static IDirectDrawSurface*  s_lpDDSPanel;           // 0x4a0018  the ordering form (0x1e8 x 0x16d)
static UINT                 s_nCloseMsg;            // 0x4a0038  posted when the board has gone
bool                        g_bHideSupply[NUM_SUPPLIES];    // 0x4a0050  hidden by the player
bool                        g_bHideUpgrade[NUM_UPGRADES];   // 0x4a0180
bool                        g_bHideWeapon[NUM_WEAPONS];     // 0x4a01b0
static Container*           s_pStore;               // 0x4a01ec  the root container
static int                  s_nPage;                // 0x4a01f0  page shown, 0-5
bool                        g_bAllWeapons;          // 0x4a01f4  list everything, hidden or not
bool                        g_bAllSupplies;         // 0x4a01f8
bool                        g_bAllUpgrades;         // 0x4a01fc
static int                  s_nWeapon  = -1;        // 0x457634  selected weapon
static int                  s_nSupply  = -1;        // 0x457638
static int                  s_nUpgrade = -1;        // 0x45763c
static int                  s_nDesign  = 0x29;      // 0x457640  designer slot, weapon 41-48
static int                  s_nWarhead = -1;        // 0x457644  designer: warhead 0-8

#define FIRST_DESIGN 0x29       // the eight designer weapons are g_pWeapon[41..48]
#define NUM_DESIGNS  8

// The designer's class descriptions (0x456db0), by weapon type; [10] is WT_NONE.
// FAN: entries 3 and 4 put in type order (2.01-2.04 had them swapped: type 3 is Earth and
// type 4 Landmine).
static const char* s_pszClassHelp[11] = {
    "Blast - this class will destroy terrain.  The EMP value cannot exceed the POWER value.",
    "EMP - this attacks computer systems.  The POWER value of cannot exceed the EMP value.",
    "Fire - Napalm weapons hug the ground filling depressions.  The POWER value of cannot exceed HALF the EMP value.",
    "Dirt - dirt weapons create terrain. EMP value cannot exceed POWER value.",
    "Mine - land mines are triggered by proximity and explosions.  EMP value cannot exceed POWER value.",
    "Peace - this signals your peaceful intentions.",
    "Decoy - this fires a device that resembles your tank.",
    "Jumper - this will move your tank to a new location.",
    "MIRV - fires multiple warheads on launch.  ",
    "Burst - release multiple warheads on impact.",
    "EMPTY - select a class to begin weapon design.",
};
// The texts of the prestige, bank and auto-shop page (0x456ddc). 2.04 rewrote them all and
// added the bank's (2).
static const char* s_pszShopHelp[7] = {
    "Earn prestige by donating\nto worthwhile charites\n",
    "Trade prestige for cash by\nappearing in sleazy ads.\n",
    "Bank your cash.  Earn 1% each season.\nSave up for the REALLY BIG STUFF.\n",
    "Spend your cash in a completely random fashion.\nEquipment is unbalanced, resources uncertain.\n",
    "Spend your cash in a conservative fashion.  Even\ndistribution of weapons, supplies, and devices.\n",
    "Your cash is mostly spent to buy weapons,\ntargetting and offensive enhancements.\n",
    "You cash is mostly deployed for structure,\nshields and defensive enhancements.\n",
};

// Designer layout (0x44d5a8)
static RECT s_rcClassHelp = { 0x10e, 0xfa, 0x1ea, 0x140 };  // 0x44d5a8
static RECT s_rcEmptyHelp = { 0xbe, 0x96, 0x1ea, 0x140 };   // 0x44d5b8
static RECT s_rcOffsets   = { 0x140, 0x10c, 0x19a, 0x166 }; // 0x44d5c8  warhead offset map
static RECT s_rcRandom    = { 0x1a4, 0x10c, 0x1f4, 0x166 }; // 0x44d5d8  "Rand:" list

// The original appends to a line with sprintf(buf, "%s...", buf, ...): the same buffer as
// destination and argument. That happens to work with MSVC 5; here it is done with strcat.
static void Append(char* buf, const char* s) { strcat(buf, s); }

// ---------------------------------------------------------------------------
// Functions used by the static initialisers

static bool StorePoll(Container*);          // 0x427e80
static bool PanelPoll(Container*);          // 0x427ef0
static bool HeaderPoll(Container*);         // 0x428070
static bool WeaponsPoll(Container*);        // 0x428320
static bool SuppliesPoll(Container*);       // 0x4285b0
static bool DevicesPoll(Container*);        // 0x4287b0
static bool BunkerPoll(Container*);         // 0x428930
static bool DesignerPoll(Container*);       // 0x428b10
static bool DesignSpeedPoll(Container*);    // 0x428f30
static bool DesignSizePoll(Container*);     // 0x4290b0
static bool DesignCritPoll(Container*);     // 0x429200
static bool DesignPowerPoll(Container*);    // 0x4292f0
static bool DesignEmpPoll(Container*);      // 0x429480
static bool DesignHorzPoll(Container*);     // 0x429610
static bool DesignVertPoll(Container*);     // 0x4297f0
static bool AutoShopPoll(Container*);       // 0x429980
static int  WeaponText(int i, char* buf);   // 0x42df90
static int  SupplyText(int i, char* buf);   // 0x42e1f0
static int  UpgradeText(int i, char* buf);  // 0x42e3a0
static int  DesignText(int i, char* buf);   // 0x42eb00
static int  WarheadText(int i, char* buf);  // 0x42eb70
static int  SubText(int i, char* buf);      // 0x42ec70
static int  DesignTypeSelect(int i);        // 0x42ea60
static int  DesignSelect(int i);            // 0x42ea90
static int  WarheadSelect(int i);           // 0x42eb40
static int  SubSelect(int i);               // 0x42ebe0
static int  OffsetKindSelect(int i);        // 0x42ecb0
static void UpdateDesigner(void);           // 0x42ed40
static void QuitClick(Button*);             // 0x42e5a0
static void DoneClick(Button*);             // 0x42e5c0
static void BuyWeapon25(Button*);           // 0x42e5f0
static void SellWeapon25(Button*);          // 0x42e610
static void BuyWeapon5(Button*);            // 0x42e630
static void SellWeapon5(Button*);           // 0x42e650
static void BuyWeapon1(Button*);            // 0x42e670
static void SellWeapon1(Button*);           // 0x42e690
static void AllWeapons(Button*);            // 0x42e6b0
static void AvailWeapons(Button*);          // 0x42e6d0
static void HideWeapon(Button*);            // 0x42e6f0
static void UnhideWeapons(Button*);         // 0x42e710
static void BuySupply25(Button*);           // 0x42e730
static void SellSupply25(Button*);          // 0x42e750
static void BuySupply5(Button*);            // 0x42e770
static void SellSupply5(Button*);           // 0x42e790
static void BuySupply1(Button*);            // 0x42e7b0
static void SellSupply1(Button*);           // 0x42e7d0
static void AllSupplies(Button*);           // 0x42e7f0
static void AvailSupplies(Button*);         // 0x42e810
static void HideSupply(Button*);            // 0x42e830
static void UnhideSupplies(Button*);        // 0x42e850
static void InstallUpgrade(Button*);        // 0x42e870
static void AllUpgrades(Button*);           // 0x42e8a0
static void AvailUpgrades(Button*);         // 0x42e8c0
static void HideUpgrade(Button*);           // 0x42e8e0
static void UnhideUpgrades(Button*);        // 0x42e900
static void BuyStat0(Button*);              // 0x42e920
static void BuyStat1(Button*);              // 0x42e930
static void BuyStat2(Button*);              // 0x42e940
static void BuyStat3(Button*);              // 0x42e950
static void BuyStat4(Button*);              // 0x42e960
static void BuyStat5(Button*);              // 0x42e970
static void SellStat0(Button*);             // 0x42e980
static void SellStat1(Button*);             // 0x42e990
static void SellStat2(Button*);             // 0x42e9a0
static void SellStat3(Button*);             // 0x42e9b0
static void SellStat4(Button*);             // 0x42e9c0
static void SellStat5(Button*);             // 0x42e9d0
static void BuyPrestigeClick(Button*);      // 0x42e9e0
static void SellPrestigeClick(Button*);     // 0x42e9f0
static void BankDepositClick(Button*);      // 0x42ea00
static void BankWithdrawClick(Button*);     // 0x42ea10
static void AutoRandomClick(Button*);       // 0x42ea20
static void AutoConservativeClick(Button*); // 0x42ea30
static void AutoOffensiveClick(Button*);    // 0x42ea40
static void AutoDefensiveClick(Button*);    // 0x42ea50
static void SpeedUp10(Button*);             // 0x42ee60
static void SpeedUp1(Button*);              // 0x42ee80
static void SpeedDown10(Button*);           // 0x42eea0
static void SpeedDown1(Button*);            // 0x42eec0
static void SizeUp10(Button*);              // 0x42eee0
static void SizeUp1(Button*);               // 0x42ef00
static void SizeDown10(Button*);            // 0x42ef20
static void SizeDown1(Button*);             // 0x42ef40
static void CritUp(Button*);                // 0x42ef60
static void CritDown(Button*);              // 0x42ef80
static void PowerUp100(Button*);            // 0x42efa0
static void PowerUp10(Button*);             // 0x42efc0
static void PowerUp1(Button*);              // 0x42efe0
static void PowerDown100(Button*);          // 0x42f000
static void PowerDown10(Button*);           // 0x42f020
static void PowerDown1(Button*);            // 0x42f040
static void EmpUp100(Button*);              // 0x42f060
static void EmpUp10(Button*);               // 0x42f080
static void EmpUp1(Button*);                // 0x42f0a0
static void EmpDown100(Button*);            // 0x42f0c0
static void EmpDown10(Button*);             // 0x42f0e0
static void EmpDown1(Button*);              // 0x42f100
static void HorzUp(Button*);                // 0x42f120
static void HorzDown(Button*);              // 0x42f160
static void VertUp(Button*);                // 0x42f1a0
static void VertDown(Button*);              // 0x42f1e0
static void SaveDesign(Button*);            // 0x42f220
static void RevertDesign(Button*);          // 0x42f320

// ---------------------------------------------------------------------------
// Static initialisers 0x429c70-0x42d39f, in the original's order

// 0x429c70  the designer's working copy (atexit 0x429ca0 does nothing)
static Weapon s_Design;                     // 0x4a0080

#define SSPR(x, y, w, h) new Sprite(&s_lpDDSStore, x, y, w, h)

// 0x429cb0, 0x429d40  NEW in 2.04: the bank's Deposit and Withdraw buttons
static Sprite* s_sprDeposit  = SSPR(0x30, 0xde, 0x41, 0x1b);   // 0x4a006c
static Sprite* s_sprWithdraw = SSPR(0x71, 0xde, 0x41, 0x1b);   // 0x4a0044

// 0x429de0-0x42a500  shared button images
static Sprite* s_sprBuy25    = SSPR(0x30, 0x6c, 0x27, 0x1b);   // 0x4a0160
static Sprite* s_sprSell25   = SSPR(0x30, 0x87, 0x27, 0x1b);   // 0x4a0070
static Sprite* s_sprBuy10    = SSPR(0x57, 0x6c, 0x27, 0x1b);   // 0x4a0164
static Sprite* s_sprSell10   = SSPR(0x57, 0x87, 0x27, 0x1b);   // 0x4a0068
static Sprite* s_sprBuy5     = SSPR(0x7e, 0x6c, 0x27, 0x1b);   // 0x4a0030
static Sprite* s_sprSell5    = SSPR(0x7e, 0x87, 0x27, 0x1b);   // 0x4a016c
static Sprite* s_sprBuy1     = SSPR(0xa5, 0x6c, 0x27, 0x1b);   // 0x4a002c
static Sprite* s_sprSell1    = SSPR(0xa5, 0x87, 0x27, 0x1b);   // 0x4a0168
static Sprite* s_sprAll      = SSPR(0xcc, 0x6c, 0x41, 0x1b);   // 0x4a017c
static Sprite* s_sprAvail    = SSPR(0xcc, 0x87, 0x41, 0x1b);   // 0x4a01e4
static Sprite* s_sprHide     = SSPR(0x30, 0xa2, 0x41, 0x1b);   // 0x4a0034
static Sprite* s_sprUnhide   = SSPR(0x71, 0xa2, 0x41, 0x1b);   // 0x4a0074
static Sprite* s_sprUp       = SSPR(0xa5, 0, 0xe, 0xd);        // 0x4a0024
static Sprite* s_sprDown     = SSPR(0xa5, 0xd, 0xe, 0xd);      // 0x4a0064

// 0x42a590  the moving pictures
static Mover* s_pGarage   = new Mover(new Sprite(&s_lpDDSGarage, 0, 0, 0x2d0, 0x21c), -40, -30, 200);  // 0x4a0200
static Mover* s_pClip     = new Mover(new Sprite(&s_lpDDSBoard, 0, 0, 0x18, 0x1ac), 0x41, 0x1e0, 500);   // 0x4a0204
static Mover* s_pBoard    = new Mover(new Sprite(&s_lpDDSBoard, 0, 0, 0x1fe, 0x38), 0x41, 0x1e0, 500);   // 0x4a0208
static Mover* s_pDesk     = new Mover(new Sprite(&s_lpDDSBoard, 0x18, 0x170, 0x23f, 0x70), 0, 0x1ec, 500); // 0x4a020c
static Mover* s_pLamp     = new Mover(new Sprite(&s_lpDDSBoard, 0x1b8, 0x38, 200, 0xbe), 500, 0x1e0, 100); // 0x4a0210
static Mover* s_pBunkerPic[6] = {           // 0x4a0214
    new Mover(new Sprite(&s_lpDDSShop, 0, 0, 0x6a, 0x4c), 0x37, 0x5e, 0),
    new Mover(new Sprite(&s_lpDDSShop, 0, 0x4c, 0x6a, 0x4c), 0x10e, 0x5e, 0),
    new Mover(new Sprite(&s_lpDDSShop, 0x6a, 0, 0x6a, 0x4c), 0x37, 0xbe, 0),
    new Mover(new Sprite(&s_lpDDSShop, 0x6a, 0x4c, 0x6a, 0x4c), 0x10e, 0xbe, 0),
    new Mover(new Sprite(&s_lpDDSShop, 0, 0x98, 0x6a, 0x4c), 0x37, 0x11e, 0),
    new Mover(new Sprite(&s_lpDDSShop, 0x6a, 0x98, 0x6a, 0x4c), 0x10e, 0x11e, 0),
};

// 0x42ab40  the buttons
static ImageButton* s_pQuitBtn    = new ImageButton(SSPR(0x30, 0x51, 0x3d, 0x1b), 0xdb, 0x26, QuitClick);       // 0x4a0230
static ImageButton* s_pHelpBtn    = new ImageButton(SSPR(0x30, 0x36, 0x3d, 0x1b), 0x11d, 0x26, HelpClick);          // 0x4a0234
static ImageButton* s_pDoneBtn    = new ImageButton(SSPR(0x30, 0, 0x75, 0x1b), 0x13d, 7, DoneClick);            // 0x4a0238
static ImageButton* s_pOptionsBtn = new ImageButton(SSPR(0x30, 0x1b, 0x55, 0x1b), 0x15d, 0x26, OptionsClick);   // 0x4a023c
static ImageButton* s_pWeaponBtns[10] = {   // 0x4a0240
    new ImageButton(s_sprBuy25, 0x4b, 0x122, BuyWeapon25),
    new ImageButton(s_sprSell25, 0x4b, 0x145, SellWeapon25),
    new ImageButton(s_sprBuy5, 0x7d, 0x122, BuyWeapon5),
    new ImageButton(s_sprSell5, 0x7d, 0x145, SellWeapon5),
    new ImageButton(s_sprBuy1, 0xaf, 0x122, BuyWeapon1),
    new ImageButton(s_sprSell1, 0xaf, 0x145, SellWeapon1),
    new ImageButton(s_sprAll, 0x140, 0xd7, AllWeapons),
    new ImageButton(s_sprAvail, 0x181, 0xd7, AvailWeapons),
    new ImageButton(s_sprHide, 0x14a, 0xf2, HideWeapon),
    new ImageButton(s_sprUnhide, 0x18b, 0xf2, UnhideWeapons),
};
static ImageButton* s_pSupplyBtns[10] = {   // 0x4a0268
    new ImageButton(s_sprBuy25, 0x4b, 0x122, BuySupply25),
    new ImageButton(s_sprSell25, 0x4b, 0x145, SellSupply25),
    new ImageButton(s_sprBuy5, 0x7d, 0x122, BuySupply5),
    new ImageButton(s_sprSell5, 0x7d, 0x145, SellSupply5),
    new ImageButton(s_sprBuy1, 0xaf, 0x122, BuySupply1),
    new ImageButton(s_sprSell1, 0xaf, 0x145, SellSupply1),
    new ImageButton(s_sprAll, 0x140, 0xd7, AllSupplies),
    new ImageButton(s_sprAvail, 0x181, 0xd7, AvailSupplies),
    new ImageButton(s_sprHide, 0x14a, 0xf2, HideSupply),
    new ImageButton(s_sprUnhide, 0x18b, 0xf2, UnhideSupplies),
};
static ImageButton* s_pUpgradeBtns[5] = {   // 0x4a0290
    new ImageButton(SSPR(0x6d, 0x51, 0x5f, 0x1b), 0x5a, 0x136, InstallUpgrade),
    new ImageButton(s_sprAll, 0x140, 0xd7, AllUpgrades),
    new ImageButton(s_sprAvail, 0x181, 0xd7, AvailUpgrades),
    new ImageButton(s_sprHide, 0x14a, 0xf2, HideUpgrade),
    new ImageButton(s_sprUnhide, 0x18b, 0xf2, UnhideUpgrades),
};
static ImageButton* s_pBunkerBtns[12] = {   // 0x4a02a4
    new ImageButton(s_sprBuy5, 0xa5, 0x67, BuyStat0),
    new ImageButton(s_sprBuy5, 0x17c, 0x67, BuyStat1),
    new ImageButton(s_sprBuy5, 0xa5, 199, BuyStat2),
    new ImageButton(s_sprBuy5, 0x17c, 199, BuyStat3),
    new ImageButton(s_sprBuy10, 0xa5, 0x127, BuyStat4),
    new ImageButton(s_sprBuy1, 0x17c, 0x127, BuyStat5),
    new ImageButton(s_sprSell5, 0xa5, 0x85, SellStat0),
    new ImageButton(s_sprSell5, 0x17c, 0x85, SellStat1),
    new ImageButton(s_sprSell5, 0xa5, 0xe5, SellStat2),
    new ImageButton(s_sprSell5, 0x17c, 0xe5, SellStat3),
    new ImageButton(s_sprSell10, 0xa5, 0x145, SellStat4),
    new ImageButton(s_sprSell1, 0x17c, 0x145, SellStat5),
};
// 2.04 laid the page out again: prestige buttons further apart, the bank's two buttons under
// them, and the four strategies staggered in two columns.
static ImageButton* s_pAutoBtns[8] = {      // 0x4a02d4
    new ImageButton(s_sprBuy10, 0x46, 100, BuyPrestigeClick),
    new ImageButton(s_sprSell10, 0x1a8, 100, SellPrestigeClick),
    new ImageButton(s_sprDeposit, 0x55, 0x9b, BankDepositClick),
    new ImageButton(s_sprWithdraw, 0x181, 0x9b, BankWithdrawClick),
    new ImageButton(SSPR(0xcc, 0, 0x41, 0x1b), 0x50, 0xde, AutoRandomClick),
    new ImageButton(SSPR(0xcc, 0x1b, 0x41, 0x1b), 0x82, 0x101, AutoConservativeClick),
    new ImageButton(SSPR(0xcc, 0x36, 0x41, 0x1b), 0x50, 0x124, AutoOffensiveClick),
    new ImageButton(SSPR(0xcc, 0x51, 0x41, 0x1b), 0x82, 0x147, AutoDefensiveClick),
};
// the designer's arrows
static ImageButton* s_pSpeedBtns[4] = {     // 0x4a02f4
    new ImageButton(s_sprUp, 0xff, 0x93, SpeedUp10),
    new ImageButton(s_sprUp, 0x10e, 0x93, SpeedUp1),
    new ImageButton(s_sprDown, 0xff, 0xb1, SpeedDown10),
    new ImageButton(s_sprDown, 0x10e, 0xb1, SpeedDown1),
};
static ImageButton* s_pSizeBtns[4] = {      // 0x4a0304
    new ImageButton(s_sprUp, 0x14f, 0x93, SizeUp10),
    new ImageButton(s_sprUp, 0x15e, 0x93, SizeUp1),
    new ImageButton(s_sprDown, 0x14f, 0xb1, SizeDown10),
    new ImageButton(s_sprDown, 0x15e, 0xb1, SizeDown1),
};
static ImageButton* s_pCritBtns[2] = {      // 0x4a0314
    new ImageButton(s_sprUp, 0x1a9, 0x93, CritUp),
    new ImageButton(s_sprDown, 0x1a9, 0xb1, CritDown),
};
static ImageButton* s_pPowerBtns[6] = {     // 0x4a031c
    new ImageButton(s_sprUp, 0x118, 0xc5, PowerUp100),
    new ImageButton(s_sprUp, 0x127, 0xc5, PowerUp10),
    new ImageButton(s_sprUp, 0x136, 0xc5, PowerUp1),
    new ImageButton(s_sprDown, 0x118, 0xe3, PowerDown100),
    new ImageButton(s_sprDown, 0x127, 0xe3, PowerDown10),
    new ImageButton(s_sprDown, 0x136, 0xe3, PowerDown1),
};
static ImageButton* s_pEmpBtns[6] = {       // 0x4a0334
    new ImageButton(s_sprUp, 0x17c, 0xc5, EmpUp100),
    new ImageButton(s_sprUp, 0x18b, 0xc5, EmpUp10),
    new ImageButton(s_sprUp, 0x19a, 0xc5, EmpUp1),
    new ImageButton(s_sprDown, 0x17c, 0xe3, EmpDown100),
    new ImageButton(s_sprDown, 0x18b, 0xe3, EmpDown10),
    new ImageButton(s_sprDown, 0x19a, 0xe3, EmpDown1),
};
static ImageButton* s_pHorzBtns[2] = {      // 0x4a034c
    new ImageButton(s_sprUp, 0x1b8, 0x98, HorzUp),
    new ImageButton(s_sprDown, 0x1b8, 0xa7, HorzDown),
};
static ImageButton* s_pVertBtns[2] = {      // 0x4a0354
    new ImageButton(s_sprUp, 0x1b8, 0xc6, VertUp),
    new ImageButton(s_sprDown, 0x1b8, 0xd5, VertDown),
};
static ImageButton* s_pSaveBtn   = new ImageButton(SSPR(0x30, 0xcc, 0x34, 0x12), 0x136, 0x4a, SaveDesign);   // 0x4a035c
static ImageButton* s_pRevertBtn = new ImageButton(SSPR(100, 0xcc, 0x34, 0x12), 0x16d, 0x4a, RevertDesign);  // 0x4a0360

// 0x42c250  the page tabs
static Widget* s_pTabItems[7] = {           // 0x4a0368
    new ImageButton(SSPR(0, 0, 0x30, 0x30), 3, 0x4a, NULL),
    new ImageButton(SSPR(0, 0x30, 0x30, 0x30), 3, 0x7a, NULL),
    new ImageButton(SSPR(0, 0x60, 0x30, 0x30), 3, 0xaa, NULL),
    new ImageButton(SSPR(0, 0x90, 0x30, 0x30), 3, 0xda, NULL),
    new ImageButton(SSPR(0, 0xc0, 0x30, 0x30), 3, 0x10a, NULL),
    new ImageButton(SSPR(0, 0xf0, 0x30, 0x30), 3, 0x13a, NULL),
    NULL,
};
// 0x42c560
static ImageList* s_pTabs = new ImageList(SSPR(0, 0, 0x30, 0x120), 3, 0x4a, s_pTabItems, TabSelect);    // 0x4a0078

// 0x42c620  the designer's weapon classes
static Widget* s_pTypeItems[12] = {         // 0x4a0388
    new ImageButton(SSPR(0, 0x120, 0x2d, 0x10), 0xbe, 0x6e, NULL),
    new ImageButton(SSPR(0x2d, 0x120, 0x2d, 0x10), 0xeb, 0x6e, NULL),
    new ImageButton(SSPR(0x5a, 0x120, 0x2d, 0x10), 0x118, 0x6e, NULL),
    new ImageButton(SSPR(0x87, 0x120, 0x2d, 0x10), 0x145, 0x6e, NULL),
    new ImageButton(SSPR(0xb4, 0x120, 0x2d, 0x10), 0x172, 0x6e, NULL),
    new ImageButton(SSPR(0xe1, 0x120, 0x2d, 0x10), 0x19f, 0x6e, NULL),
    new ImageButton(SSPR(0x14, 0x130, 0x2d, 0x10), 0xd2, 0x7e, NULL),
    new ImageButton(SSPR(0x41, 0x130, 0x2d, 0x10), 0xff, 0x7e, NULL),
    new ImageButton(SSPR(0x6e, 0x130, 0x2d, 0x10), 300, 0x7e, NULL),
    new ImageButton(SSPR(0x9b, 0x130, 0x2d, 0x10), 0x159, 0x7e, NULL),
    new ImageButton(SSPR(200, 0x130, 0x2d, 0x10), 0x186, 0x7e, NULL),
    NULL,
};
// 0x42cbc0
static ImageList* s_pTypeList = new ImageList(SSPR(0, 0x120, 0x10e, 0x20), 0xbe, 0x6e, s_pTypeItems, DesignTypeSelect); // 0x4a0020

// 0x42cc90  where a warhead goes: fixed offset, random, at the launch point
static Widget* s_pOffsetItems[4] = {        // 0x4a03b8
    new ImageButton(SSPR(0x30, 0xbd, 0x2d, 0xf), 0x122, 0xeb, NULL),
    new ImageButton(SSPR(0x5d, 0xbd, 0x2d, 0xf), 0x14f, 0xeb, NULL),
    new ImageButton(SSPR(0x8a, 0xbd, 0x2d, 0xf), 0x17c, 0xeb, NULL),
    NULL,
};
// 0x42ce50
static ImageList* s_pOffsetList = new ImageList(SSPR(0x30, 0xbd, 0x87, 0xf), 0x122, 0xeb, s_pOffsetItems, OffsetKindSelect); // 0x4a01e8

// 0x42cf20-0x42d1f0  the lists
static ScrollBox* s_pWeaponList  = new ScrollBox(0x37, 0x7d, 0xfa, 0xa0, WeaponText, WeaponSelect);   // 0x4a0028
static ScrollBox* s_pSupplyList  = new ScrollBox(0x37, 0x7d, 0xfa, 0xa0, SupplyText, SupplySelect);   // 0x4a01a8
// FAN: the device list has the same place and size as the others (2.04: y 0x6e, 0xc0 high, so
// the page title "Install Devices" ran into its top edge, and the box ran over the text below)
static ScrollBox* s_pUpgradeList = new ScrollBox(0x37, 0x7d, 0xfa, 0xa0, UpgradeText, UpgradeSelect); // 0x4a003c
static ScrollBox* s_pDesignList  = new ScrollBox(0x37, 0x6b, 0x78, 0x80, DesignText, DesignSelect);   // 0x4a0174
static ScrollBox* s_pWarheadList = new ScrollBox(0xb9, 0xc3, 100, 0x30, WarheadText, WarheadSelect);  // 0x4a0170
static ScrollBox* s_pSubList     = new ScrollBox(0x122, 0x96, 0x55, 0x48, SubText, SubSelect);        // 0x4a0178

// 0x42d280, 0x42d310  the design's name and description. 2.03: read-only Text (2.01: Labels
// that SetText made editable), so a design's name and description can no longer be typed.
// FAN: editable again. 2.03 made these read-only Texts (2.01's labels could be typed in), so
// a design kept the name and description of the slot ("Design 1"). Click one and type; the
// text goes straight into the design (Save keeps it, Revert takes it back).
static TextField* FanDesignField(int x, int y, int w, int h, char* buf, int n, BYTE multiline)
{
    TextField* f = new TextField((Sprite*)NULL, buf, n);
    f->x = x;
    f->y = y;
    f->w = w;
    f->h = h;
    f->multiline = multiline;
    return f;
}
static TextField* s_pNameLabel = FanDesignField(0x3c, 0xf9, 200, 0x12, s_Design.name, sizeof s_Design.name, 0);    // 0x4a0048
static TextField* s_pDescLabel = FanDesignField(0x3c, 0x10f, 200, 0x5a, s_Design.desc, sizeof s_Design.desc, 1);   // 0x4a01a4

// 0x42d3a0  the ordering form
static Panel* s_pPanel = new Panel(new Sprite(&s_lpDDSPanel, 0, 0, 0x1e5, 0x16d), 0x59, 0x23, PanelPoll); // 0x4a0040

// 0x42d480  the header, the tab column, the six pages and the designer's value boxes
static Container* s_pPage[15];              // 0x4a03c8
enum { PG_HEADER, PG_TABS, PG_WEAPONS, PG_SUPPLIES, PG_DEVICES, PG_BUNKER, PG_DESIGNER, PG_AUTO,
       PG_SPEED, PG_SIZE, PG_CRIT, PG_POWER, PG_EMP, PG_HORZ, PG_VERT };
static struct StorePagesInit {
    StorePagesInit() {
        s_pPage[PG_HEADER]   = new Container(0, 0, 0x1e5, 0x4a, HeaderPoll);
        s_pPage[PG_TABS]     = new Container(0, 0x4a, 0x33, 0x123, NULL);
        s_pPage[PG_WEAPONS]  = new Container(0x33, 0x4a, 0x1b2, 0x123, WeaponsPoll);
        s_pPage[PG_SUPPLIES] = new Container(0x33, 0x4a, 0x1b2, 0x123, SuppliesPoll);
        s_pPage[PG_DEVICES]  = new Container(0x33, 0x4a, 0x1b2, 0x123, DevicesPoll);
        s_pPage[PG_BUNKER]   = new Container(0x33, 0x4a, 0x1b2, 0x123, BunkerPoll);
        s_pPage[PG_DESIGNER] = new Container(0x33, 0x4a, 0x1b2, 0x123, DesignerPoll);
        s_pPage[PG_AUTO]     = new Container(0x33, 0x4a, 0x1b2, 0x123, AutoShopPoll);
        s_pPage[PG_SPEED]    = new Container(0xbe, 0x93, 100, 0x2d, DesignSpeedPoll);
        s_pPage[PG_SIZE]     = new Container(300, 0x93, 0x50, 0x2d, DesignSizePoll);
        s_pPage[PG_CRIT]     = new Container(0x181, 0x93, 0x50, 0x2d, DesignCritPoll);
        s_pPage[PG_POWER]    = new Container(0xe6, 0xc5, 100, 0x2d, DesignPowerPoll);
        s_pPage[PG_EMP]      = new Container(0x14a, 0xc5, 100, 0x2d, DesignEmpPoll);
        s_pPage[PG_HORZ]     = new Container(0x17c, 0x93, 0x50, 0x28, DesignHorzPoll);
        s_pPage[PG_VERT]     = new Container(0x17c, 0xc0, 0x50, 0x28, DesignVertPoll);
    }
} s_StorePagesInit;

// ---------------------------------------------------------------------------
// Opening and closing

static void BuildStore(void);               // 0x42d870
static void StartStoreAnim(void);           // 0x42ddb0

// ---------------------------------------------------------------------------
// FAN: the remembered order (RememberOrder=1). 1.1b kept the last order in blast.cfg and
// started each new game's first store from it; 2.01 dropped that. 2.1 keeps what the local
// player held when leaving the first store of a game (weapons, supplies, devices) in
// Blast.ini, and buys it again in the first store of the next new game, as far as stock,
// room, cash and prestige allow. Selling gives the full price back, so nothing is lost by
// changing it. The designs (41-48) are left out: they belong to one game.

static const int FAN_FIRST_DESIGN = 41;

static void FanRecordOrder(Tank* t)
{
    char w[NUM_WEAPONS * 8 + 1] = "", s[NUM_SUPPLIES * 8 + 1] = "", d[NUM_UPGRADES * 4 + 1] = "";
    char item[16];
    for (int i = 0; i < FAN_FIRST_DESIGN; i++)
        if (t->loadout->weapons[i] > 0) {
            sprintf(item, "%dx%d ", i, t->loadout->weapons[i]);
            strcat(w, item);
        }
    for (int i = 0; i < NUM_SUPPLIES; i++)
        if (t->loadout->supplies[i] > 0) {
            sprintf(item, "%dx%d ", i, t->loadout->supplies[i]);
            strcat(s, item);
        }
    for (int i = 0; i < NUM_UPGRADES; i++)
        if (t->loadout->upgrades[i]) {
            sprintf(item, "%d ", i);
            strcat(d, item);
        }
    FanIniPut("OrderWeapons", w);
    FanIniPut("OrderSupplies", s);
    FanIniPut("OrderDevices", d);
}

static void FanRepeatOrder(Tank* t)
{
    char buf[1024];
    const char* p;
    int i, n, used;
    FanIniGet("OrderDevices", buf, sizeof buf);     // devices first: they may add room
    for (p = buf; sscanf(p, "%d%n", &i, &used) == 1; p += used)
        if (i >= 0 && i < NUM_UPGRADES && !t->loadout->upgrades[i])
            t->BuyUpgrade(i);
    FanIniGet("OrderWeapons", buf, sizeof buf);
    for (p = buf; sscanf(p, "%dx%d%n", &i, &n, &used) == 2; p += used)
        if (i >= 0 && i < FAN_FIRST_DESIGN && n > t->loadout->weapons[i])
            t->BuyWeapon(i, n - t->loadout->weapons[i]);
    FanIniGet("OrderSupplies", buf, sizeof buf);
    for (p = buf; sscanf(p, "%dx%d%n", &i, &n, &used) == 2; p += used)
        if (i >= 0 && i < NUM_SUPPLIES && n > t->loadout->supplies[i])
            t->BuySupply(i, n - t->loadout->supplies[i]);
}

static bool FanFirstStore(void)
{
    return g_Fan.rememberOrder && g_Round.round == 1 && !g_bNetGame;
}

// 0x427910
bool ShowStore(void)
{
    SetScreenMode(SCREEN_STORE);
    LoadTankLoadout(g_nLocalTank);
    if (FanFirstStore())
        FanRepeatOrder(GetTank(g_nLocalTank));     // FAN: the remembered order
    s_lpDDSGarage = LoadBitmapFile("Art/garage.bmp");
    FanFilterArt(s_lpDDSGarage);       // FAN: ArtFilter
    s_lpDDSBoard = LoadBitmapFile("Art/board.bmp");
    s_lpDDSStore = LoadBitmapIdentity("Art/store.bmp", 1);
    s_lpDDSShop = LoadBitmapIdentity("Art/shop.bmp", 1);
    CreateOffscreen(&s_lpDDSPanel, 0x1e8, 0x16d);
    FadeOut(800);
    BuildStore();
    s_pStore->Redraw(2);
    PresentScreen();
    FadeIn(800);
    SwitchStorePlayer(s_pStore, g_nLocalTank);
    StartStoreAnim();
    SetTimer(g_hWnd, 1, 50, NULL);
    FanFrameTimer(true);                // FAN: a frame per refresh instead (FanFramePump)
    return true;
}

// 0x4279f0
void CloseStore(void)
{
    KillTimer(g_hWnd, 1);
    FanFrameTimer(false);
    if (s_lpDDSGarage != NULL) {
        s_lpDDSGarage->Release();
        s_lpDDSGarage = NULL;
    }
    if (s_lpDDSBoard != NULL) {
        s_lpDDSBoard->Release();
        s_lpDDSBoard = NULL;
    }
    if (s_lpDDSShop != NULL) {
        s_lpDDSShop->Release();
        s_lpDDSShop = NULL;
    }
    if (s_lpDDSStore != NULL) {
        s_lpDDSStore->Release();
        s_lpDDSStore = NULL;
    }
    if (s_lpDDSPanel != NULL) {
        s_lpDDSPanel->Release();
        s_lpDDSPanel = NULL;
    }
}

// 0x427a70  several humans at one computer: the next one shops. False when there is none.
static bool NextHuman(void)
{
    if (g_Round.type != 1)
        return false;
    int i;
    for (i = 0; i < g_nTanks; i++)
        if (GetTank(i) == g_pStoreTank)
            break;
    if (i == g_nTanks)
        return false;
    Tank* t = NULL;
    for (i++; i < g_nTanks; i++) {
        t = GetTank(i);
        if (t->flags & TANK_HUMAN)
            break;
    }
    if (i == g_nTanks)
        return false;
    g_pStoreTank = t;
    LoadTankLoadout(i);
    s_pStore->Redraw(2);
    PresentScreen();
    SwitchStorePlayer(s_pStore, i);
    StartStoreAnim();
    return true;
}

static int FanAtLeast1(int n) { return n < 1 ? 1 : n; }    // FAN

// 0x427b40  the tank's loadout becomes the store's, plus stock for its prestige.
// QUIRK: a weapon or supply with no fame divides by zero while prestige is under 35 (25).
void LoadTankLoadout(int tank)
{
    Tank* t = GetTank(tank);
    g_pStoreTank = t;
    g_Loadout = *t->loadout;
    int prestige = t->prestige;
    for (int i = 0; i < NUM_WEAPONS; i++) {
        int n;
        if (g_pWeapon[i]->type == WT_NONE)
            n = 0;
        else
            n = (prestige + 25) / FanAtLeast1(g_pWeapon[i]->fame + prestige / 35);    // FAN: not 0
        if (g_Loadout.weapons[i] >= 0) {
            n += g_Loadout.weapons[i];
            g_Loadout.weapons[i] = n < 0 ? 0 : n;
        }
    }
    prestige = t->prestige;
    for (int i = 0; i < NUM_SUPPLIES; i++) {
        int n = (prestige + 15) / FanAtLeast1(g_pSupply[i]->Fame() + prestige / 25) + g_Loadout.supplies[i];
        g_Loadout.supplies[i] = n < 0 ? 0 : n;
    }
}

// 0x427c40  "Done": warns about leaving with no weapons, no supplies or lots of cash
static bool CheckLeaveStore(void)
{
    Tank* t = GetTank(g_nLocalTank);
    if (t->loadout->WeaponValue() == 0
        && !AskYesNo("You don't have any Weapons.\nAre you sure you are Finished?"))
        return false;
    if (t->loadout->SupplyValue() == 0
        && !AskYesNo("You don't have Any Supplies.\nAre you sure you are Finished?"))
        return false;
    if (t->cash > 999
        && !AskYesNo("You still have loads of Cash.\nAre you sure you are Finished?"))
        return false;
    return true;
}

// ---------------------------------------------------------------------------
// FAN: store comforts.
//
// StoreSounds=1: a short zap whenever a click spends money (a purchase on any page, the
// auto-shop strategies). The buttons already clicked when pressed, as in 2.04; 1.1b also made
// a sound for every purchase. Bank deposits are left quiet.
struct FanCash {
    Tank* tank;
    int   cash, bank;
    FanCash() : tank(g_pStoreTank), cash(g_pStoreTank ? g_pStoreTank->cash : 0),
                bank(g_pStoreTank ? g_pStoreTank->bank : 0) {}
};

static void FanBuySound(const FanCash& before)
{
    Tank* t = g_pStoreTank;
    if (!g_Fan.storeSounds || t == NULL || t != before.tank || g_sndUI[1] == NULL)
        return;
    if (t->cash < before.cash && t->bank == before.bank)
        g_sndUI[1]->Play(g_nSoundLevel * 3 / 4, false);     // laser20
}

// Double-clicking an item in the weapon, supply or device list orders one (installs a device
// that isn't installed). The window class has no CS_DBLCLKS, so the two presses are matched
// here: the same row of the same list, within the system's double-click time.
static void FanDoubleClick(int x, int y)
{
    static DWORD s_dwLast;
    static int   s_nLastPage = -1, s_nLastSel = -1, s_nLastX, s_nLastY;
    ScrollBox* list = NULL;
    int sel = -1;
    switch (s_nPage) {
    case 0: list = s_pWeaponList;  sel = s_nWeapon;  break;
    case 1: list = s_pSupplyList;  sel = s_nSupply;  break;
    case 2: list = s_pUpgradeList; sel = s_nUpgrade; break;
    }
    int px = x - s_pPanel->x, py = y - s_pPanel->y;
    if (list == NULL || s_pPanel->state != 1 || sel < 0 || !list->Inside(px, py) ||
        px - list->x > list->w - 16) {                      // not on a row (or on the bar)
        s_dwLast = 0;
        return;
    }
    DWORD now = GetTickCount();
    if (s_dwLast != 0 && now - s_dwLast <= GetDoubleClickTime() && s_nLastPage == s_nPage &&
        s_nLastSel == sel && abs(x - s_nLastX) <= 4 && abs(y - s_nLastY) <= 4) {
        s_dwLast = 0;                       // a third press starts a new pair
        if (s_nPage == 0)
            BuyWeapon1(NULL);
        else if (s_nPage == 1)
            BuySupply1(NULL);
        else if (!g_pStoreTank->loadout->upgrades[sel])
            InstallUpgrade(NULL);
        return;
    }
    s_dwLast = now;
    s_nLastPage = s_nPage;
    s_nLastSel = sel;
    s_nLastX = x;
    s_nLastY = y;
}

// The form is blended into the garage behind it (Panel::Draw), and the bunker page's six
// pictures with it: in 2.04 they were see-through, and the blend table, which is made for
// the form's greens, gave their colours stray purple, blue and white specks. 2.1 copies them
// over again, solid, from the form's own picture.
void FanPanelBlended(Panel* p, IDirectDrawSurface* dst)
{
    if (p != s_pPanel || s_pPage[PG_BUNKER]->state != 1 || s_lpDDSPanel == NULL)
        return;
    for (int i = 0; i < 6; i++) {
        Mover* m = s_pBunkerPic[i];
        int w = m->sprite->w, h = m->sprite->h;
        RECT src = { m->x, m->y, m->x + w, m->y + h };
        RECT to = { p->x + m->x, p->y + m->y, p->x + m->x + w, p->y + m->y + h };
        dst->Blt(&to, s_lpDDSPanel, &src, DDBLT_WAIT, NULL);
    }
}

// 0x427cc0
LRESULT CALLBACK StoreWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg) {
    case WM_SETCURSOR:
        SetCursor(g_hCurArrow);
        return 0;
    case WM_PAINT:
        ValidateRect(hWnd, NULL);
        return 0;
    case WM_TIMER:
        if (wParam == 1) {
            s_pStore->Redraw(0);
            PresentScreen();
        }
        return 0;
    case WM_KEYDOWN:                    // FAN: Tab, Shift+Tab: the next or the previous tab
        if (wParam == VK_TAB && g_nFanDialogs == 0 && !s_pStore->HasModalChild()) {
            int p = (TabSelect(-1) + (GetKeyState(VK_SHIFT) < 0 ? 5 : 1)) % 6;
            PlayClick();
            TabSelect(p);
            s_pTabs->dirty = 1;
            return 0;
        }
        break;
    case WM_CHAR:
        if (wParam == '\t')             // FAN: Tab switches tabs; kept out of the cheat codes
            return 0;
        s_pStore->Key((char)wParam);
        s_pStore->Redraw(0);
        CheatKey((char)wParam);
        return 0;
    case WM_BD_QUITGAME:
        NetLeaveGame();
        CloseStore();
        ShowEntryScreen();
        return 0;
    case WM_MOUSEMOVE:
        s_pStore->MouseMove(LOWORD(lParam), HIWORD(lParam));
        s_pStore->Redraw(0);
        PresentScreen();
        return 0;
    case WM_LBUTTONDOWN: {
        FanCash before;                     // FAN
        s_pStore->LButtonDown(LOWORD(lParam), HIWORD(lParam));
        FanDoubleClick(LOWORD(lParam), HIWORD(lParam));     // FAN
        FanBuySound(before);                // FAN
        s_pStore->Redraw(0);
        PresentScreen();
        return 0;
    }
    case WM_LBUTTONUP: {
        FanCash before;                     // FAN
        s_pStore->LButtonUp(LOWORD(lParam), HIWORD(lParam));
        FanBuySound(before);                // FAN
        s_pStore->Redraw(0);
        PresentScreen();
        return 0;
    }
    case WM_BD_BATTLE:                  // 2.04 dropped the traces 2.03 had between these steps
        ReadyTank(g_pStoreTank);
        if (NextHuman())
            return 0;
        if (g_bNetGame) {
            NetSendLoadout(g_nLocalTank);
            NetSendStatus(g_nLocalTank);
        }
        CloseStore();
        ShowBattle();
        return 1;
    }
    return DefWindowProcA(hWnd, msg, wParam, lParam);
}

// ---------------------------------------------------------------------------
// Drawing

// 0x427e80  the garage follows the mouse a little; the lamp follows it up and down
static bool StorePoll(Container*)
{
    POINT pt;
    RECT rc;
    // FAN: the cursor in game coordinates, kept on the screen. 2.04 used the raw cursor, so
    // with the mouse outside the game (a window, or a second monitor) the garage picture slid
    // past its edge and showed bare black.
    FanCursorPos(&pt, true);
    rc.left = 0;
    rc.top = 0;
    s_pLamp->MoveTo(500, (pt.y - rc.top) - 0x78);
    s_pGarage->MoveTo((pt.x - rc.left) / 8 - 0x50, -0x1e);
    return true;
}

// 0x4297a0  a widget's rectangle: its sprite's if it has one, else its own
static WRect WidgetRect(Widget* w)
{
    if (w->sprite != NULL)
        return w->sprite->GetRect();
    WRect r = { w->x, w->y, w->w, w->h };
    return r;
}

// 0x427ef0  the form: dark green with a bevelled green frame and a triple line under the header
static bool PanelPoll(Container*)
{
    if (s_lpDDSPanel == NULL)
        return false;
    HDC hdc;
    s_lpDDSPanel->GetDC(&hdc);
    WRect r = WidgetRect(s_pPanel);
    RECT rc = { r.x, r.y, r.x + r.w, r.y + r.h };
    FillRect(hdc, &rc, g_hbrDarkGreen);
    SelectObject(hdc, g_hpenGreen3);
    MoveToEx(hdc, 0x20, 0, NULL);
    LineTo(hdc, 0x1c5, 0);
    LineTo(hdc, 0x1e2, 0x20);
    LineTo(hdc, 0x1e2, 0x14d);
    LineTo(hdc, 0x1c5, 0x16a);
    LineTo(hdc, 0x20, 0x16a);
    LineTo(hdc, 0, 0x14d);
    LineTo(hdc, 0, 0x20);
    LineTo(hdc, 0x20, 0);
    SelectObject(hdc, g_hpenGreen1);
    MoveToEx(hdc, 0, 0x45, NULL);
    LineTo(hdc, rc.right, 0x45);
    MoveToEx(hdc, 0, 0x47, NULL);
    LineTo(hdc, rc.right, 0x47);
    MoveToEx(hdc, 0, 0x49, NULL);
    LineTo(hdc, rc.right, 0x49);
    s_lpDDSPanel->ReleaseDC(hdc);
    return true;
}

// 0x428070  name, cash, round, storage; bank, prestige, devices; the countdown in a network game.
// 2.04 added the bank line and moved prestige and devices into a second column at x 0x6e.
static bool HeaderPoll(Container*)
{
    char buf[260];
    HDC hdc;
    s_lpDDSPanel->GetDC(&hdc);
    SelectObject(hdc, g_hfArial15);
    Tank* t = g_pStoreTank;
    sprintf(buf, "Ordering Form :: %s", t->name);
    DrawShadowText(hdc, 0x1e, 5, buf, g_crGrey, 0);
    sprintf(buf, "Cash $%d", t->cash);
    DrawShadowText(hdc, 0xf, 0x14, buf, g_crGrey, 0);
    sprintf(buf, "Round %d/%d", g_Round.round, g_nRounds);
    DrawShadowText(hdc, 0xf, 0x23, buf, g_crGrey, 0);
    sprintf(buf, "Storage %d/%d", t->loadout->ItemCount(), t->loadout->cap[4]);
    DrawShadowText(hdc, 0xf, 0x32, buf, g_crGrey, 0);
    sprintf(buf, "Bank %d", t->bank);
    DrawShadowText(hdc, 0x6e, 0x14, buf, g_crGrey, 0);
    sprintf(buf, "Prestige %d", t->prestige);
    DrawShadowText(hdc, 0x6e, 0x23, buf, g_crGrey, 0);
    sprintf(buf, "Devices %d/%d", t->loadout->UpgradeCount(), t->loadout->cap[5]);
    DrawShadowText(hdc, 0x6e, 0x32, buf, g_crGrey, 0);
    if (g_bNetGame) {
        // five minutes from when the store opened, then everyone goes to battle
        unsigned elapsed = (unsigned)((int)time(NULL) - g_tScreenChange);
        unsigned left = elapsed <= 300 ? 300 - elapsed : 0;
        if (left < 1)
            PostMessageA(g_hWnd, WM_BD_BATTLE, 0, 0);
        sprintf(buf, "Countdown %d:%d%d", left / 60, (left / 10) % 6, left % 10);
        DrawShadowText(hdc, 200, 0x14, buf, g_crGrey, 0);      // 2.04: y 0x14 (2.03: 5)
    }
    s_lpDDSPanel->ReleaseDC(hdc);
    return true;
}

// The page title, in Times 36, centred
static void PageTitle(HDC hdc, int x, int y, const char* s)
{
    SetBkMode(hdc, TRANSPARENT);
    SetTextColor(hdc, g_crGrey);
    SelectObject(hdc, g_hfTimes36);
    SetTextAlign(hdc, TA_CENTER);
    DrawPlainText(hdc, x, y, s);
}

// 0x428320
static bool WeaponsPoll(Container*)
{
    char buf[256];
    RECT rc;
    HDC hdc;
    s_lpDDSPanel->GetDC(&hdc);
    PageTitle(hdc, 0xb4, 0x4e, "Purchase Weapons");
    SelectObject(hdc, g_hfArial15);
    SetTextAlign(hdc, TA_LEFT);
    DrawPlainText(hdc, 0x37, 0x6e, "Held [Avail] Weapon");
    if (s_nWeapon >= 0 && s_nWeapon < NUM_STOCK) {
        Weapon* w = g_pWeapon[s_nWeapon];
        DrawPlainText(hdc, 0x136, 0x50, w->name);
        sprintf(buf, "cost: $%d", w->price);
        DrawPlainText(hdc, 0x136, 100, buf);
        sprintf(buf, "type: %s", g_pszWeaponType[w->type]);
        DrawPlainText(hdc, 0x17c, 100, buf);
        sprintf(buf, "prestige: %d", w->fame);
        DrawPlainText(hdc, 0x136, 0x78, buf);
        sprintf(buf, "size: %d", w->Radius());
        DrawPlainText(hdc, 0x136, 0x8c, buf);
        sprintf(buf, "shots: %d", w->Shots());
        DrawPlainText(hdc, 0x17c, 0x8c, buf);
        w->DamageText(buf);
        DrawPlainText(hdc, 0x136, 0xa0, buf);
        sprintf(buf, "accuracy = %%%d", w->speed);
        DrawPlainText(hdc, 0x136, 0xb4, buf);
        SetRect(&rc, 0xdc, 0x122, 0x1db, 0x16d);
        DrawTextA(hdc, w->desc, -1, &rc, DT_WORDBREAK);
    }
    s_lpDDSPanel->ReleaseDC(hdc);
    return true;
}

// 0x4285b0
// QUIRK: the column heading says "Weapon" here too.
static bool SuppliesPoll(Container*)
{
    char buf[256];
    RECT rc;
    HDC hdc;
    s_lpDDSPanel->GetDC(&hdc);
    PageTitle(hdc, 0xb4, 0x4e, "Purchase Supplies");
    SelectObject(hdc, g_hfArial15);
    SetTextAlign(hdc, TA_LEFT);
    DrawPlainText(hdc, 0x37, 0x6e, "Held [Avail] Weapon");
    if (s_nSupply >= 0 && s_nSupply < NUM_SUPPLIES) {
        Supply* s = g_pSupply[s_nSupply];
        DrawPlainText(hdc, 0x136, 0x50, s->name);
        sprintf(buf, "cost: $%d", s->Price());
        DrawPlainText(hdc, 0x136, 100, buf);
        sprintf(buf, "prestige: %d", s->Fame());
        DrawPlainText(hdc, 0x136, 0x78, buf);
        sprintf(buf, "repairs: %s", g_pszStatName[s->kind]);
        DrawPlainText(hdc, 0x136, 0x8c, buf);
        sprintf(buf, "value: %d", s->value);
        DrawPlainText(hdc, 0x136, 0xa0, buf);
        SetRect(&rc, 0xdc, 0x122, 0x1db, 0x16d);
        DrawTextA(hdc, s->desc, -1, &rc, DT_WORDBREAK);
    }
    s_lpDDSPanel->ReleaseDC(hdc);
    return false;
}

// 0x4287b0
static bool DevicesPoll(Container*)
{
    char buf[256];
    RECT rc;
    HDC hdc;
    s_lpDDSPanel->GetDC(&hdc);
    PageTitle(hdc, 0xb4, 0x4e, "Install Devices");
    if (s_nUpgrade >= 0 && s_nUpgrade < NUM_UPGRADES) {
        Upgrade* u = g_pUpgrade[s_nUpgrade];
        SelectObject(hdc, g_hfArial15);
        SetTextAlign(hdc, TA_LEFT);
        DrawPlainText(hdc, 0x136, 0x50, u->name);
        sprintf(buf, "cost: $%d", u->cost);
        DrawPlainText(hdc, 0x136, 100, buf);
        sprintf(buf, "prestige: %d", u->prestige);
        DrawPlainText(hdc, 0x136, 0x78, buf);
        SetRect(&rc, 0xdc, 0x122, 0x1db, 0x16d);
        DrawTextA(hdc, u->desc, -1, &rc, DT_WORDBREAK);
    }
    s_lpDDSPanel->ReleaseDC(hdc);
    return false;
}

// 0x428930  the six stats with the price of a step up and the refund of a step down. 2.04
// dropped 2.03's shareware page ("<<<Not Available for Shareware>>>" in an unregistered network
// game): the improvements are always for sale.
// QUIRK: allocates 16 bytes on every poll and never uses or frees them (kept in BD_ORIGINAL).
static bool BunkerPoll(Container*)
{
    char buf[264];
#ifdef BD_ORIGINAL
    int* leak = new int[4];
    leak[0] = leak[1] = leak[2] = leak[3] = 0;
#endif
    HDC hdc;
    s_lpDDSPanel->GetDC(&hdc);
    SelectObject(hdc, g_hfTimes24);
    for (int i = 0; i < NUM_STATS; i++) {
        int y = (i / 2) * 0x60 + 0x4a;
        int x = (i & 1) * 0xd7 + 0xa0;
        DrawShadowText(hdc, x, y, g_pszStatName[i], g_crGrey, 2);
        sprintf(buf, ": %d", g_pStoreTank->loadout->cap[i]);
        DrawShadowText(hdc, x, y, buf, g_crGrey, 0);
    }
    SelectObject(hdc, g_hfArial15);
    SetTextColor(hdc, g_crGrey);
    SetTextAlign(hdc, TA_LEFT);
    for (int i = 0; i < NUM_STATS; i++) {
        int y = (i / 2) * 0x60;
        int x = (i & 1) * 0xdc + 0xd2;
        sprintf(buf, "$%d", g_pStoreTank->StatCost(i));
        DrawPlainText(hdc, x, y + 0x6e, buf);
        sprintf(buf, "$%d", g_pStoreTank->StatRefund(i));
        DrawPlainText(hdc, x, y + 0x8c, buf);
    }
    s_lpDDSPanel->ReleaseDC(hdc);
    return false;
}

// 0x428b10  the designer: class help, cost, and for the multi-warhead classes the offset map
static bool DesignerPoll(Container*)
{
    char rnd[88];
    char buf[88];
    RECT rc;
    HDC hdc;
    s_lpDDSPanel->GetDC(&hdc);
    PageTitle(hdc, 0xb4, 0x46, "Designer Weapons");
    if (g_Round.type != 0) {
        SelectObject(hdc, g_hfTimes18);
        DrawPlainText(hdc, 200, 0x6e, "<<<Not Available for Multi-Player>>>");
        s_lpDDSPanel->ReleaseDC(hdc);
        return false;
    }
    SelectObject(hdc, g_hfArial15);
    SetTextAlign(hdc, TA_LEFT);
    DrawPlainText(hdc, s_pNameLabel->x, s_pNameLabel->y - 0xf, "Name+Description");
    SetRect(&rc, s_pNameLabel->x - 2, s_pNameLabel->y,
            s_pNameLabel->x + s_pNameLabel->w + 2, s_pNameLabel->y + s_pNameLabel->h);
    FrameRect(hdc, &rc, g_hbrGrey);
    SetRect(&rc, s_pDescLabel->x - 2, s_pDescLabel->y,
            s_pDescLabel->x + s_pDescLabel->w + 2, s_pDescLabel->y + s_pDescLabel->h);
    FrameRect(hdc, &rc, g_hbrGrey);
    if (s_Design.type == WT_NONE) {
        SelectObject(hdc, g_hfTimes24);
        SetTextAlign(hdc, TA_LEFT);
        DrawTextA(hdc, s_pszClassHelp[WT_NONE], -1, &s_rcEmptyHelp, DT_WORDBREAK);
        s_lpDDSPanel->ReleaseDC(hdc);
        return false;
    }
    SelectObject(hdc, g_hfArial15);
    SetTextAlign(hdc, TA_LEFT);
    DrawTextA(hdc, s_pszClassHelp[s_Design.type], -1, &s_rcClassHelp, DT_WORDBREAK);
    sprintf(buf, "Cost $%d     Prestige %d", s_Design.price, s_Design.fame);
    DrawPlainText(hdc, 0x136, 0x5c, buf);
    if (s_Design.type == WT_MULTILAUNCH || s_Design.type == WT_MULTISTRIKE) {
        FrameRect(hdc, &s_rcOffsets, g_hbrGrey);
        SelectObject(hdc, g_hpenGrey1);
        int cx = (s_rcOffsets.left + s_rcOffsets.right) / 2;
        int cy = (s_rcOffsets.top + s_rcOffsets.bottom) / 2;
        MoveToEx(hdc, cx - 4, cy, NULL);
        LineTo(hdc, cx + 4, cy);
        MoveToEx(hdc, cx, cy - 4, NULL);
        LineTo(hdc, cx, cy + 4);
        rnd[0] = 0;
        for (int i = 0; i < NUM_WARHEADS; i++) {
            if (s_Design.Sub(i) == NO_WARHEAD)
                continue;
            int dx = s_Design.Dx(i), dy;
            if (dx == 100) {            // random: listed beside the map
                sprintf(buf, " %d", i + 1);
                Append(rnd, buf);       // sprintf(rnd, "%s %d", rnd, i + 1)
                continue;
            }
            if (dx == -100)             // at the launch point: the centre
                dx = dy = 0;
            else
                dy = s_Design.Dy(i);
            sprintf(buf, "%d", i + 1);
            DrawPlainText(hdc, (dx * 4) / 5 - 3 + cx, (dy * 4) / 5 - 8 + cy, buf);
        }
        if (rnd[0] != 0) {
            sprintf(buf, "Rand:\n%s", rnd);
            DrawTextA(hdc, buf, -1, &s_rcRandom, DT_WORDBREAK);
        }
    }
    s_lpDDSPanel->ReleaseDC(hdc);
    return false;
}

// The value boxes: a right-aligned caption, then digits in the System font
static int ValueBoxY(Container* c) { return (c->h + c->y + c->y) / 2 - 9; }

static void ValueCaption(HDC hdc, int x, int y, const char* s)
{
    SetTextColor(hdc, g_crGrey);
    SetBkMode(hdc, TRANSPARENT);
    SelectObject(hdc, g_hfArial15);
    SetTextAlign(hdc, TA_RIGHT);
    DrawPlainText(hdc, x, y, s);
    SelectObject(hdc, g_hfSystem12);
}

static void Digit(HDC hdc, int x, int y, int d)
{
    char buf[8];
    sprintf(buf, "%d", d);
    DrawPlainText(hdc, x, y, buf);
}

static void Sign(HDC hdc, int x, int y, int n)
{
    char buf[8];
    sprintf(buf, "%c", n < 0 ? '-' : '+');
    DrawPlainText(hdc, x, y, buf);
}

// 0x428f30  accuracy, -99..99
static bool DesignSpeedPoll(Container* c)
{
    int n = s_Design.speed;
    HDC hdc;
    s_lpDDSPanel->GetDC(&hdc);
    int x = c->x, y = ValueBoxY(c);
    ValueCaption(hdc, x + 0x32, y, "Accuracy");
    SetTextAlign(hdc, TA_LEFT);
    Sign(hdc, x + 0x35, y, n);
    if (n < 0)
        n = -n;
    Digit(hdc, x + 0x44, y, (n / 10) % 10);
    Digit(hdc, x + 0x53, y, n % 10);
    s_lpDDSPanel->ReleaseDC(hdc);
    return true;
}

// 0x4290b0  size (radius), 0..99
static bool DesignSizePoll(Container* c)
{
    int n = s_Design.Radius();
    HDC hdc;
    s_lpDDSPanel->GetDC(&hdc);
    int x = c->x, y = ValueBoxY(c);
    ValueCaption(hdc, x + 0x1e, y, "Size");
    SetTextAlign(hdc, TA_LEFT);
    Digit(hdc, x + 0x26, y, (n / 10) % 10);
    Digit(hdc, x + 0x35, y, n % 10);
    s_lpDDSPanel->ReleaseDC(hdc);
    return true;
}

// 0x429200  critical-hit chance, 0..10
// QUIRK: the text alignment is left at TA_RIGHT, so the number ends at x+0x32.
static bool DesignCritPoll(Container* c)
{
    int n = s_Design.Crit();
    HDC hdc;
    s_lpDDSPanel->GetDC(&hdc);
    int x = c->x, y = ValueBoxY(c);
    ValueCaption(hdc, x + 0x1e, y, "Crit%");
    Digit(hdc, x + 0x32, y, n);
    s_lpDDSPanel->ReleaseDC(hdc);
    return true;
}

// 0x4292f0  power (damage), 0..999
static bool DesignPowerPoll(Container* c)
{
    int n = s_Design.Damage();
    HDC hdc;
    s_lpDDSPanel->GetDC(&hdc);
    int x = c->x, y = ValueBoxY(c);
    ValueCaption(hdc, x + 0x32, y, "Power");
    SetTextAlign(hdc, TA_LEFT);
    Digit(hdc, x + 0x35, y, (n / 100) % 10);
    Digit(hdc, x + 0x44, y, (n / 10) % 10);
    Digit(hdc, x + 0x53, y, n % 10);
    s_lpDDSPanel->ReleaseDC(hdc);
    return true;
}

// 0x429480  EMP, 0..999
static bool DesignEmpPoll(Container* c)
{
    int n = s_Design.Emp();
    HDC hdc;
    s_lpDDSPanel->GetDC(&hdc);
    int x = c->x, y = ValueBoxY(c);
    ValueCaption(hdc, x + 0x32, y, "EMP");
    SetTextAlign(hdc, TA_LEFT);
    Digit(hdc, x + 0x35, y, (n / 100) % 10);
    Digit(hdc, x + 0x44, y, (n / 10) % 10);
    Digit(hdc, x + 0x53, y, n % 10);
    s_lpDDSPanel->ReleaseDC(hdc);
    return true;
}

// 0x429610, 0x4297f0  the selected warhead's offset
static void DrawOffset(Container* c, const char* caption, int n)
{
    HDC hdc;
    s_lpDDSPanel->GetDC(&hdc);
    int x = c->x, y = ValueBoxY(c);
    ValueCaption(hdc, x + 0x16, y, caption);
    SetTextAlign(hdc, TA_LEFT);
    Sign(hdc, x + 0x19, y, n);
    if (n < 0)
        n = -n;
    Digit(hdc, x + 0x24, y, (n / 10) % 10);
    Digit(hdc, x + 0x2f, y, n % 10);
    s_lpDDSPanel->ReleaseDC(hdc);
}

static bool DesignHorzPoll(Container* c)
{
    DrawOffset(c, "Horz", s_Design.Dx(s_nWarhead));
    return true;
}

static bool DesignVertPoll(Container* c)
{
    DrawOffset(c, "Vert", s_Design.Dy(s_nWarhead));
    return true;
}

// 0x429980  prestige, the bank and the auto-shop strategies. 2.04: three headings instead of
// one, the bank's text, a new layout, and no green triple line.
// QUIRK: allocates its text rectangle on every poll and never frees it (kept in BD_ORIGINAL).
static bool AutoShopPoll(Container*)
{
    char buf[260];
#ifdef BD_ORIGINAL
    RECT* rc = (RECT*)new int[4];
    memset(rc, 0, sizeof(RECT));
#else
    RECT rcBuf;
    RECT* rc = &rcBuf;
#endif
    HDC hdc;
    s_lpDDSPanel->GetDC(&hdc);
    SelectObject(hdc, g_hfTimes24);
    DrawShadowText(hdc, 0x10a, 0x4b, "Raise/Lower Prestige", g_crGrey, 6);
    DrawShadowText(hdc, 0x10a, 0x87, "Militech Banking Service", g_crGrey, 6);
    DrawShadowText(hdc, 0x10a, 0xc3, "Automated Purchase Systems", g_crGrey, 6);
    SelectObject(hdc, g_hfArial15);
    SetTextAlign(hdc, TA_CENTER);
    SetTextColor(hdc, g_crGrey);
    SetBkMode(hdc, TRANSPARENT);
    sprintf(buf, "$%d", g_pStoreTank->PrestigeCost());
    DrawPlainText(hdc, 0x5a, 0x53, buf);
    sprintf(buf, "$%d", g_pStoreTank->PrestigeRefund());
    DrawPlainText(hdc, 0x1bc, 0x53, buf);
    SetTextAlign(hdc, TA_LEFT);
    static const int box[7][5] = {      // x, y, w, h, format
        { 0x76, 0x62, 200, 0x32, 0 }, { 0xd8, 0x62, 200, 0x32, 2 }, { 0x88, 0x9d, 0x104, 0x32, 1 },
        { 0x9b, 0xdc, 0x118, 0x28, 0 }, { 0xcd, 0xff, 0x118, 0x28, 0 },
        { 0x9b, 0x122, 0x118, 0x28, 0 }, { 0xcd, 0x145, 0x118, 0x28, 0 },
    };
    for (int i = 0; i < 7; i++) {
        rc->left = box[i][0];
        rc->top = box[i][1];
        rc->right = box[i][2];
        rc->bottom = box[i][3];
        DrawShadowTextRect(hdc, s_pszShopHelp[i], rc, g_crGrey, box[i][4]);
    }
    s_lpDDSPanel->ReleaseDC(hdc);
    return false;
}

// ---------------------------------------------------------------------------
// Building the screen

static void ResetHidden(void);              // 0x42dd90

// 0x42d870
static void BuildStore(void)
{
    if (s_pStore == NULL)
        s_pStore = new Container(&g_lpDDSBack, 0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, StorePoll);
    s_pStore->Reset();
    g_pScreen = s_pStore;
    ResetHidden();
    s_pStore->AddChild(s_pGarage);
    s_pStore->AddChild(s_pPanel);
    s_pStore->AddChild(s_pClip);
    s_pStore->AddChild(s_pBoard);
    s_pStore->AddChild(s_pDesk);
    s_pStore->AddChild(s_pLamp);
    s_pPanel->state = 0;
    for (int i = PG_HEADER; i <= PG_AUTO; i++) {
        s_pPanel->AddChild(s_pPage[i]);
        s_pPage[i]->state = 0;
    }
    s_pPage[PG_HEADER]->state = 1;
    s_pPage[PG_TABS]->state = 1;
    s_pPage[PG_WEAPONS + s_nPage]->state = 1;

    Container* p = s_pPage[PG_HEADER];
    p->AddChild(s_pHelpBtn);
    p->AddChild(s_pDoneBtn);
    p->AddChild(s_pOptionsBtn);
    if (!g_bNetGame)
        p->AddChild(s_pQuitBtn);
    s_pPage[PG_TABS]->AddChild(s_pTabs);

    for (int i = 0; i < 10; i++)
        s_pPage[PG_WEAPONS]->AddChild(s_pWeaponBtns[i]);
    s_pPage[PG_WEAPONS]->AddChild(s_pWeaponList);
    for (int i = 0; i < 10; i++)
        s_pPage[PG_SUPPLIES]->AddChild(s_pSupplyBtns[i]);
    s_pPage[PG_SUPPLIES]->AddChild(s_pSupplyList);
    for (int i = 0; i < 5; i++)
        s_pPage[PG_DEVICES]->AddChild(s_pUpgradeBtns[i]);
    s_pPage[PG_DEVICES]->AddChild(s_pUpgradeList);
    // 2.04: always (2.03 left the bunker page empty in an unregistered network game)
    for (int i = 0; i < 6; i++)
        s_pPage[PG_BUNKER]->AddChild(s_pBunkerPic[i]);
    for (int i = 0; i < 12; i++)
        s_pPage[PG_BUNKER]->AddChild(s_pBunkerBtns[i]);

    if (g_Round.type == 0) {
        p = s_pPage[PG_DESIGNER];
        p->AddChild(s_pDesignList);
        memcpy(&s_Design, g_pWeapon[s_nDesign], sizeof(Weapon));
        p->AddChild(s_pNameLabel);
        s_pNameLabel->color = g_crGrey;
        s_pNameLabel->dirty = 1;        // FAN: a TextField on s_Design.name (was SetText)
        p->AddChild(s_pDescLabel);
        s_pDescLabel->color = g_crGrey;
        s_pDescLabel->dirty = 1;
        p->AddChild(s_pTypeList);
        p->AddChild(s_pOffsetList);
        p->AddChild(s_pWarheadList);
        s_pWarheadList->font = g_hfArial12;
        p->AddChild(s_pSubList);
        s_pSubList->font = g_hfArial12;
        p->AddChild(s_pSaveBtn);
        p->AddChild(s_pRevertBtn);
        p->AddChild(s_pSubList);                // QUIRK: a second time (it moves to the end)
        for (int i = PG_SPEED; i <= PG_VERT; i++)
            p->AddChild(s_pPage[i]);
        for (int i = 0; i < 2; i++)
            s_pPage[PG_CRIT]->AddChild(s_pCritBtns[i]);
        for (int i = 0; i < 4; i++) {
            s_pPage[PG_SPEED]->AddChild(s_pSpeedBtns[i]);
            s_pPage[PG_SIZE]->AddChild(s_pSizeBtns[i]);
        }
        for (int i = 0; i < 6; i++) {
            s_pPage[PG_POWER]->AddChild(s_pPowerBtns[i]);
            s_pPage[PG_EMP]->AddChild(s_pEmpBtns[i]);
        }
        for (int i = 0; i < 2; i++) {
            s_pPage[PG_HORZ]->AddChild(s_pHorzBtns[i]);
            s_pPage[PG_VERT]->AddChild(s_pVertBtns[i]);
        }
        UpdateDesigner();
    } else {
        s_pPage[PG_DESIGNER]->Clear();
    }

    for (int i = 0; i < 8; i++)
        s_pPage[PG_AUTO]->AddChild(s_pAutoBtns[i]);
}

// 0x42dd90
static void ResetHidden(void)
{
    UnhideWeapons(NULL);
    UnhideSupplies(NULL);
    UnhideUpgrades(NULL);
}

// The board animation: drops in, then the form fades in; on leaving the form fades out, the
// board goes down and away, then s_nCloseMsg is posted.
static void BoardDown(void);                // 0x42de30
static void ShowForm(void);                 // 0x42de60
static void BoardUp(Container*);            // 0x42de70
static void BoardAway(void);                // 0x42deb0
static void BoardGone(void);                // 0x42def0

// 0x42ddb0
static void StartStoreAnim(void)
{
    s_pClip->MoveTo(0x41, -0xf);
    s_pBoard->MoveTo(0x41, -0xf, BoardDown);
    s_pDesk->MoveTo(0, 0x170);
    s_pLamp->MoveTo(500, 200);
    s_pPanel->state = 0;
}

// 0x42de10
static void LeaveStore(UINT msg)
{
    s_nCloseMsg = msg;
    s_pPanel->StartShowHide(BoardUp);
}

// 0x42de30
static void BoardDown(void)
{
    s_pClip->MoveTo(0x41, 0xb);
    s_pBoard->MoveTo(0x41, 0xb, ShowForm);
}

// 0x42de60
static void ShowForm(void)
{
    s_pPanel->StartShowHide(NULL);
}

// 0x42de70
static void BoardUp(Container*)
{
    s_pClip->MoveTo(0x41, 0x15e);
    s_pBoard->MoveTo(0x41, 0x15e, BoardAway);
    s_pLamp->MoveTo(500, 0x1e0);
}

// 0x42deb0
static void BoardAway(void)
{
    s_pClip->MoveTo(0x41, 0x1e0);
    s_pBoard->MoveTo(0x41, 0x1e0, BoardGone);
    s_pDesk->MoveTo(0, 0x1ec);
}

// 0x42def0
static void BoardGone(void)
{
    PostMessageA(g_hWnd, s_nCloseMsg, 0, 0);
}

// ---------------------------------------------------------------------------
// The lists. TextFn(-1) gives the number of lines; SelectFn(-1) the selected line.

// 0x42df10
int TabSelect(int i)
{
    if (i >= 0) {
        s_nPage = i < 6 ? i : 5;
        for (int p = PG_WEAPONS; p <= PG_AUTO; p++)
            s_pPage[p]->state = 0;
        s_pPage[PG_WEAPONS + s_nPage]->state = 1;
    }
    return s_nPage;
}

// 0x42df60  not listed (unless "All"): none held and none for sale, or hidden by the player
static bool WeaponHidden(int i)
{
    if (g_pStoreTank->loadout->weapons[i] == 0 && g_Loadout.weapons[i] == 0)
        return true;
    return g_bHideWeapon[i];
}

// 0x42df90
static int WeaponText(int i, char* buf)
{
    if (i < 0 || buf == NULL) {
        int n = 0;
        for (int j = 0; j < NUM_WEAPONS; j++)
            if ((g_bAllWeapons || !WeaponHidden(j)) && g_pWeapon[j]->type != WT_NONE)
                n++;
        return n;
    }
    int j, n = 0;
    for (j = 0; j < NUM_WEAPONS; j++)
        if ((g_bAllWeapons || !WeaponHidden(j)) && g_pWeapon[j]->type != WT_NONE && i < ++n)
            break;
    if (j >= NUM_STOCK)
        return -1;
    int held = g_pStoreTank->loadout->weapons[j];
    sprintf(buf, "%3d [%d] %s", held, g_Loadout.weapons[j] - held, g_pWeapon[j]->name);
    if (g_pWeapon[j]->fame > g_pStoreTank->prestige + 25)
        Append(buf, " - Need Prestige");
    return i;
}

// 0x42e0b0
int WeaponSelect(int i)
{
    if (g_bAllWeapons) {
        if (i < 0 || g_pWeapon[i]->type == WT_NONE)
            return s_nWeapon;
        s_nWeapon = i < NUM_STOCK ? i : NO_WARHEAD;
        return i;
    }
    if (i >= 0) {
        int j, n = 0;
        for (j = 0; j < NUM_WEAPONS; j++)
            if (!WeaponHidden(j) && g_pWeapon[j]->type != WT_NONE && i < ++n)
                break;
        if (j < NUM_STOCK)
            s_nWeapon = j;
        return i;
    }
    if (s_nWeapon < 0)
        return -1;
    int n = 0;
    for (int j = 0; j < s_nWeapon; j++)
        if (!WeaponHidden(j) && g_pWeapon[j]->type != WT_NONE)
            n++;
    return n;
}

// 0x42e1c0
static bool SupplyHidden(int i)
{
    if (g_pStoreTank->loadout->supplies[i] == 0 && g_Loadout.supplies[i] == 0)
        return true;
    return g_bHideSupply[i];
}

// 0x42e1f0
static int SupplyText(int i, char* buf)
{
    if (i < 0 || buf == NULL) {
        int n = 0;
        for (int j = 0; j < NUM_SUPPLIES; j++)
            if (g_bAllSupplies || !SupplyHidden(j))
                n++;
        return n;
    }
    int j, n = 0;
    for (j = 0; j < NUM_SUPPLIES; j++)
        if ((g_bAllSupplies || !SupplyHidden(j)) && i < ++n)
            break;
    if (j >= NUM_SUPPLIES)
        return -1;
    int held = g_pStoreTank->loadout->supplies[j];
    sprintf(buf, "%3d [%d] %s", held, g_Loadout.supplies[j] - held, g_pSupply[j]->name);
    if (g_pSupply[j]->Fame() > g_pStoreTank->prestige + 15)
        Append(buf, " - Need Prestige");
    return i;
}

// 0x42e2d0
int SupplySelect(int i)
{
    if (g_bAllSupplies) {
        if (i < 0)
            return s_nSupply;
        s_nSupply = i < NUM_SUPPLIES ? i : NUM_SUPPLIES;
        return i;
    }
    if (i >= 0) {
        int j, n = 0;
        for (j = 0; j < NUM_SUPPLIES; j++)
            if (!SupplyHidden(j) && i < ++n)
                break;
        if (j < NUM_SUPPLIES)
            s_nSupply = j;
        return i;
    }
    if (s_nSupply < 0)
        return -1;
    int n = 0;
    for (int j = 0; j < s_nSupply; j++)
        if (!SupplyHidden(j))
            n++;
    return n;
}

// 0x42e370  not listed (unless "All"): not enough prestige, or hidden by the player
static bool UpgradeHidden(int i)
{
    if (g_pStoreTank->prestige < g_pUpgrade[i]->prestige)
        return true;
    return g_bHideUpgrade[i];
}

// 0x42e3a0  "Yes"/" No" (owned), the name, "*" if hidden in the "All" list
static int UpgradeText(int i, char* buf)
{
    if (i < 0 || buf == NULL) {
        if (g_bAllUpgrades)
            return NUM_UPGRADES;
        int n = 0;
        for (int j = 0; j < NUM_UPGRADES; j++)
            if (!UpgradeHidden(j))
                n++;
        return n;
    }
    Upgrade* u;
    if (!g_bAllUpgrades) {
        int j, n = 0;
        for (j = 0; j < NUM_UPGRADES; j++)
            if (!UpgradeHidden(j) && i < ++n)
                break;
        if (j >= NUM_UPGRADES)
            return -1;
        sprintf(buf, "%s %s", g_pStoreTank->loadout->upgrades[j] ? "Yes" : " No",
                g_pUpgrade[j]->name);
        u = g_pUpgrade[j];
    } else {
        if (i >= NUM_UPGRADES)
            return -1;
        strcpy(buf, g_pStoreTank->loadout->upgrades[i] ? "Yes " : " No ");
        if (g_bHideUpgrade[i])
            Append(buf, "*");
        Append(buf, g_pUpgrade[i]->name);
        u = g_pUpgrade[i];
    }
    if (u->prestige > g_pStoreTank->prestige)
        Append(buf, " - need prestige");
    return i;
}

// 0x42e500
int UpgradeSelect(int i)
{
    if (g_bAllUpgrades) {
        if (i < 0)
            return s_nUpgrade;
        s_nUpgrade = i < NUM_UPGRADES ? i : NUM_UPGRADES;
        return i;
    }
    if (i >= 0) {
        int j, n = 0;
        for (j = 0; j < NUM_UPGRADES; j++)
            if (!UpgradeHidden(j) && i < ++n)
                break;
        if (j < NUM_UPGRADES)
            s_nUpgrade = j;
        return i;
    }
    if (s_nUpgrade < 0)
        return -1;
    int n = 0;
    for (int j = 0; j < s_nUpgrade; j++)
        if (!UpgradeHidden(j))
            n++;
    return n;
}

// ---------------------------------------------------------------------------
// The buttons

// 0x42e5a0
static void QuitClick(Button*)
{
    if (ConfirmQuit())                  // 2.04: the shared Quit question (dialogs.cpp)
        LeaveStore(WM_BD_QUITGAME);
}

// 0x43c450  the Help buttons of the entry screen, the store and the battle (new in 2.03; 2.01's
// called the empty F1Pressed): the help dialog
void HelpClick(Button*)
{
    ShowHelpDialog();
}

// 0x42e5c0
static void DoneClick(Button*)
{
    if (CheckLeaveStore()) {
        if (FanFirstStore() && g_pStoreTank == GetTank(g_nLocalTank))
            FanRecordOrder(g_pStoreTank);           // FAN: the remembered order
        LeaveStore(WM_BD_BATTLE);
    }
}

static void BuyWeapon25(Button*)  { g_pStoreTank->BuyWeapon(s_nWeapon, 25); }      // 0x42e5f0
static void SellWeapon25(Button*) { g_pStoreTank->SellWeapon(s_nWeapon, 25); }     // 0x42e610
static void BuyWeapon5(Button*)   { g_pStoreTank->BuyWeapon(s_nWeapon, 5); }       // 0x42e630
static void SellWeapon5(Button*)  { g_pStoreTank->SellWeapon(s_nWeapon, 5); }      // 0x42e650
static void BuyWeapon1(Button*)   { g_pStoreTank->BuyWeapon(s_nWeapon, 1); }       // 0x42e670
static void SellWeapon1(Button*)  { g_pStoreTank->SellWeapon(s_nWeapon, 1); }      // 0x42e690
static void AllWeapons(Button*)   { g_bAllWeapons = true;  s_nWeapon = -1; }       // 0x42e6b0
static void AvailWeapons(Button*) { g_bAllWeapons = false; s_nWeapon = -1; }       // 0x42e6d0

// 0x42e6f0
static void HideWeapon(Button*)
{
    if (s_nWeapon >= 0)
        g_bHideWeapon[s_nWeapon] = !g_bHideWeapon[s_nWeapon];
}

// 0x42e710
static void UnhideWeapons(Button*)
{
    memset(g_bHideWeapon, 0, sizeof g_bHideWeapon);
}

static void BuySupply25(Button*)  { g_pStoreTank->BuySupply(s_nSupply, 25); }      // 0x42e730
static void SellSupply25(Button*) { g_pStoreTank->SellSupply(s_nSupply, 25); }     // 0x42e750
static void BuySupply5(Button*)   { g_pStoreTank->BuySupply(s_nSupply, 5); }       // 0x42e770
static void SellSupply5(Button*)  { g_pStoreTank->SellSupply(s_nSupply, 5); }      // 0x42e790
static void BuySupply1(Button*)   { g_pStoreTank->BuySupply(s_nSupply, 1); }       // 0x42e7b0
static void SellSupply1(Button*)  { g_pStoreTank->SellSupply(s_nSupply, 1); }      // 0x42e7d0
static void AllSupplies(Button*)  { g_bAllSupplies = true;  s_nSupply = -1; }      // 0x42e7f0
static void AvailSupplies(Button*){ g_bAllSupplies = false; s_nSupply = -1; }      // 0x42e810

// 0x42e830
static void HideSupply(Button*)
{
    if (s_nSupply >= 0)
        g_bHideSupply[s_nSupply] = !g_bHideSupply[s_nSupply];
}

// 0x42e850
static void UnhideSupplies(Button*)
{
    memset(g_bHideSupply, 0, sizeof g_bHideSupply);
}

// 0x42e870  install the selected device, or remove it if it is installed
static void InstallUpgrade(Button*)
{
    if (!g_pStoreTank->loadout->upgrades[s_nUpgrade])
        g_pStoreTank->BuyUpgrade(s_nUpgrade);
    else
        g_pStoreTank->SellUpgrade(s_nUpgrade);
}

static void AllUpgrades(Button*)  { g_bAllUpgrades = true;  s_nUpgrade = -1; }     // 0x42e8a0
static void AvailUpgrades(Button*){ g_bAllUpgrades = false; s_nUpgrade = -1; }     // 0x42e8c0

// 0x42e8e0
static void HideUpgrade(Button*)
{
    if (s_nUpgrade >= 0)
        g_bHideUpgrade[s_nUpgrade] = !g_bHideUpgrade[s_nUpgrade];
}

// 0x42e900
static void UnhideUpgrades(Button*)
{
    memset(g_bHideUpgrade, 0, sizeof g_bHideUpgrade);
}

static void BuyStat0(Button*)  { g_pStoreTank->BuyStat(0); }       // 0x42e920
static void BuyStat1(Button*)  { g_pStoreTank->BuyStat(1); }       // 0x42e930
static void BuyStat2(Button*)  { g_pStoreTank->BuyStat(2); }       // 0x42e940
static void BuyStat3(Button*)  { g_pStoreTank->BuyStat(3); }       // 0x42e950
static void BuyStat4(Button*)  { g_pStoreTank->BuyStat(4); }       // 0x42e960
static void BuyStat5(Button*)  { g_pStoreTank->BuyStat(5); }       // 0x42e970
static void SellStat0(Button*) { g_pStoreTank->SellStat(0); }      // 0x42e980
static void SellStat1(Button*) { g_pStoreTank->SellStat(1); }      // 0x42e990
static void SellStat2(Button*) { g_pStoreTank->SellStat(2); }      // 0x42e9a0
static void SellStat3(Button*) { g_pStoreTank->SellStat(3); }      // 0x42e9b0
static void SellStat4(Button*) { g_pStoreTank->SellStat(4); }      // 0x42e9c0
static void SellStat5(Button*) { g_pStoreTank->SellStat(5); }      // 0x42e9d0
static void BuyPrestigeClick(Button*)      { g_pStoreTank->BuyPrestige(); }        // 0x42e9e0
static void SellPrestigeClick(Button*)     { g_pStoreTank->SellPrestige(); }       // 0x42e9f0
static void BankDepositClick(Button*)      { g_pStoreTank->BankDeposit(); }        // 0x42ea00  NEW in 2.04
static void BankWithdrawClick(Button*)     { g_pStoreTank->BankWithdraw(); }       // 0x42ea10  NEW in 2.04
static void AutoRandomClick(Button*)       { g_pStoreTank->AutoShopRandom(); }     // 0x42ea20
static void AutoConservativeClick(Button*) { g_pStoreTank->AutoShopConservative(); } // 0x42ea30
static void AutoOffensiveClick(Button*)    { g_pStoreTank->AutoShopOffensive(); }  // 0x42ea40
static void AutoDefensiveClick(Button*)    { g_pStoreTank->AutoShopDefensive(); }  // 0x42ea50

// ---------------------------------------------------------------------------
// The designer

// 0x42ea60  the weapon class
static int DesignTypeSelect(int i)
{
    if (i < 0)
        return s_Design.type;
    s_Design.SetType(i);
    int r = s_Design.type;
    UpdateDesigner();
    return r;
}

// 0x42ea90  which of the eight designer weapons is edited
static int DesignSelect(int i)
{
    if (i < 0)
        return s_nDesign - FIRST_DESIGN;
    if (i > NUM_DESIGNS - 1)
        i = NUM_DESIGNS - 1;
    s_nDesign = i + FIRST_DESIGN;
    memcpy(&s_Design, g_pWeapon[FIRST_DESIGN + i], sizeof(Weapon));
    s_pNameLabel->dirty = 1;            // FAN: the fields edit s_Design itself
    s_pDescLabel->dirty = 1;
    UpdateDesigner();
    return s_nDesign - FIRST_DESIGN;
}

// 0x42eb00
static int DesignText(int i, char* buf)
{
    if (i < 0 || buf == NULL)
        return NUM_DESIGNS;
    *buf = 0;
    if (i < NUM_DESIGNS) {
        sprintf(buf, " %s", g_pWeapon[FIRST_DESIGN + i]->name);
        return i;
    }
    return -1;
}

// 0x42eb40  which warhead of a multi-warhead design is edited
static int WarheadSelect(int i)
{
    if (i >= 0) {
        s_nWarhead = i < NUM_WARHEADS - 1 ? i : NUM_WARHEADS - 1;
        UpdateDesigner();
    }
    return s_nWarhead;
}

// 0x42eb70
static int WarheadText(int i, char* buf)
{
    if (i < 0 || buf == NULL)
        return NUM_WARHEADS;
    *buf = 0;
    if (i > NUM_WARHEADS - 1)
        return -1;
    int w = s_Design.Sub(i);
    if (w == NO_WARHEAD)
        sprintf(buf, " #%d-**EMPTY**", i + 1);
    else
        sprintf(buf, " %d-%s", i + 1, g_pWeapon[w]->name);
    return i;
}

// 0x42ebe0  the weapon a warhead carries; choosing it again empties the warhead.
// QUIRK: meant to stop a design carrying itself, it asks whether the design being edited
// uses itself (s_Design.Uses(s_nDesign)), which is never so.
// FAN: asks whether the chosen weapon carries the design being edited (a loop).
static int SubSelect(int i)
{
    unsigned cur = (unsigned)s_Design.Sub(s_nWarhead);
    if (i < 0)
        return cur < NUM_STOCK ? (int)cur : -1;
    if ((unsigned)i == cur) {
        s_Design.SetSub(s_nWarhead, NO_WARHEAD);
        UpdateDesigner();
        return -1;
    }
    if (s_nDesign != i && !g_pWeapon[i]->Uses(s_nDesign)) {
        s_Design.SetSub(s_nWarhead, i);
        UpdateDesigner();
        cur = (unsigned)i;
    }
    return cur < NUM_STOCK ? i : -1;
}

// 0x42ec70
static int SubText(int i, char* buf)
{
    if (i < 0 || buf == NULL)
        return NUM_STOCK;
    *buf = 0;
    if (i < NUM_STOCK) {
        sprintf(buf, " %s", g_pWeapon[i]->name);
        return i;
    }
    return -1;
}

// 0x42ecb0  where the warhead goes: 0 at an offset, 1 random (dx 100), 2 at the launch point
// (dx -100)
static int OffsetKindSelect(int i)
{
    if (i >= 0) {
        if (i == 0)
            s_Design.SetOffset(s_nWarhead, 0, 0);
        if (i == 1)
            s_Design.SetOffset(s_nWarhead, 100, 0);
        if (i == 2)
            s_Design.SetOffset(s_nWarhead, -100, 0);
        return i;
    }
    int dx = s_Design.Dx(s_nWarhead);
    if (dx == 100)
        return 1;
    return dx == -100 ? 2 : 0;
}

// 0x42ed40  shows the controls the design's class uses
static void UpdateDesigner(void)
{
    int type = s_Design.type;
    s_pPage[PG_SPEED]->state = type != WT_NONE;
    bool plain = type < WT_PEACE;
    s_pPage[PG_SIZE]->state = plain;
    bool power = plain && type != WT_NAPALM;
    s_pPage[PG_POWER]->state = power;
    s_pPage[PG_EMP]->state = power;
    s_pPage[PG_CRIT]->state = power;
    bool multi = type == WT_MULTILAUNCH || type == WT_MULTISTRIKE;
    s_pWarheadList->state = multi;
    bool sel = s_nWarhead >= 0;
    s_pSubList->state = sel && multi;
    bool full = s_Design.Sub(s_nWarhead) != NO_WARHEAD && sel && multi;
    s_pOffsetList->state = full;
    int dx = s_Design.Dx(s_nWarhead);
    if (dx == 100 || dx == -100)
        full = false;
    s_pPage[PG_HORZ]->state = full;
    s_pPage[PG_VERT]->state = full;
}

static void SpeedUp10(Button*)   { if (s_Design.speed < 90)  s_Design.SetSpeed(s_Design.speed + 10); }  // 0x42ee60
static void SpeedUp1(Button*)    { if (s_Design.speed < 99)  s_Design.SetSpeed(s_Design.speed + 1); }   // 0x42ee80
static void SpeedDown10(Button*) { if (s_Design.speed > -90) s_Design.SetSpeed(s_Design.speed - 10); }  // 0x42eea0
static void SpeedDown1(Button*)  { if (s_Design.speed > -99) s_Design.SetSpeed(s_Design.speed - 1); }   // 0x42eec0

static void SizeUp10(Button*)   { int n = s_Design.Radius(); if (n < 90) s_Design.SetRadius(n + 10); }  // 0x42eee0
static void SizeUp1(Button*)    { int n = s_Design.Radius(); if (n < 99) s_Design.SetRadius(n + 1); }   // 0x42ef00
static void SizeDown10(Button*) { int n = s_Design.Radius(); if (n > 9)  s_Design.SetRadius(n - 10); }  // 0x42ef20
static void SizeDown1(Button*)  { int n = s_Design.Radius(); if (n > 0)  s_Design.SetRadius(n - 1); }   // 0x42ef40

static void CritUp(Button*)   { int n = s_Design.Crit(); if (n < 10) s_Design.SetCrit(n + 1); }         // 0x42ef60
static void CritDown(Button*) { int n = s_Design.Crit(); if (n > 0)  s_Design.SetCrit(n - 1); }         // 0x42ef80

// QUIRK: the ones "down" arrow of Power and EMP sets the value to 0 instead of taking 1 off.
// FAN: takes 1 off.
static void PowerUp100(Button*)   { int n = s_Design.Damage(); if (n < 900) s_Design.SetDamage(n + 100); } // 0x42efa0
static void PowerUp10(Button*)    { int n = s_Design.Damage(); if (n < 990) s_Design.SetDamage(n + 10); }  // 0x42efc0
static void PowerUp1(Button*)     { int n = s_Design.Damage(); if (n < 999) s_Design.SetDamage(n + 1); }   // 0x42efe0
static void PowerDown100(Button*) { int n = s_Design.Damage(); if (n >= 100) s_Design.SetDamage(n - 100); } // 0x42f000
static void PowerDown10(Button*)  { int n = s_Design.Damage(); if (n >= 10) s_Design.SetDamage(n - 10); }  // 0x42f020
static void PowerDown1(Button*)   { int n = s_Design.Damage(); if (n >= 1) s_Design.SetDamage(n - 1); }   // 0x42f040  FAN: was SetDamage(0)

static void EmpUp100(Button*)   { int n = s_Design.Emp(); if (n < 900) s_Design.SetEmp(n + 100); }     // 0x42f060
static void EmpUp10(Button*)    { int n = s_Design.Emp(); if (n < 990) s_Design.SetEmp(n + 10); }      // 0x42f080
static void EmpUp1(Button*)     { int n = s_Design.Emp(); if (n < 999) s_Design.SetEmp(n + 1); }       // 0x42f0a0
static void EmpDown100(Button*) { int n = s_Design.Emp(); if (n >= 100) s_Design.SetEmp(n - 100); }    // 0x42f0c0
static void EmpDown10(Button*)  { int n = s_Design.Emp(); if (n >= 10) s_Design.SetEmp(n - 10); }      // 0x42f0e0
static void EmpDown1(Button*)   { int n = s_Design.Emp(); if (n >= 1) s_Design.SetEmp(n - 1); }       // 0x42f100  FAN: was SetEmp(0)

static void HorzUp(Button*)   { int x = s_Design.Dx(s_nWarhead), y = s_Design.Dy(s_nWarhead); s_Design.SetOffset(s_nWarhead, x + 5, y); } // 0x42f120
static void HorzDown(Button*) { int x = s_Design.Dx(s_nWarhead), y = s_Design.Dy(s_nWarhead); s_Design.SetOffset(s_nWarhead, x - 5, y); } // 0x42f160
static void VertUp(Button*)   { int x = s_Design.Dx(s_nWarhead), y = s_Design.Dy(s_nWarhead); s_Design.SetOffset(s_nWarhead, x, y + 5); } // 0x42f1a0
static void VertDown(Button*) { int x = s_Design.Dx(s_nWarhead), y = s_Design.Dy(s_nWarhead); s_Design.SetOffset(s_nWarhead, x, y - 5); } // 0x42f1e0

// 0x42f220  "Save": the design replaces its slot. Every held copy of it, and of any designer
// weapon that carries it, is sold back and their stock emptied; then the designer weapons
// are recalculated and the empty ones restocked for the tank's prestige.
static void SaveDesign(Button*)
{
    for (int i = FIRST_DESIGN; i < FIRST_DESIGN + NUM_DESIGNS; i++) {
        if (i == s_nDesign || g_pWeapon[i]->Uses(s_nDesign)) {
            g_pStoreTank->SellWeapon(i, g_pStoreTank->loadout->weapons[i]);
            g_Loadout.weapons[i] = 0;
        }
    }
    memcpy(g_pWeapon[s_nDesign], &s_Design, sizeof(Weapon));
    for (int i = FIRST_DESIGN; i < FIRST_DESIGN + NUM_DESIGNS; i++)
        g_pWeapon[i]->Recalc();
    int prestige = g_pStoreTank->prestige;
    for (int i = FIRST_DESIGN; i < FIRST_DESIGN + NUM_DESIGNS; i++) {
        if (g_Loadout.weapons[i] == 0) {
            int n;
            if (g_pWeapon[i]->type == WT_NONE)
                n = 0;
            else
                n = (prestige + 25) / FanAtLeast1(g_pWeapon[i]->fame + prestige / 35);    // FAN: not 0
            g_Loadout.weapons[i] = n < 0 ? 0 : n;
        }
    }
}

// 0x42f320  "Revert": back to the saved design
static void RevertDesign(Button*)
{
    memcpy(&s_Design, g_pWeapon[s_nDesign], sizeof(Weapon));
    UpdateDesigner();
}
