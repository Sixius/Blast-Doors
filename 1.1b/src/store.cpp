// store.cpp - the warehouse (store) screen (original 0x419940-0x41b37f).
//
// Begin on the entry screen starts a game here. The warehouse picture fills the screen and
// the order board slides up over it (10 steps of 48 rows, board colour 0 showing the
// warehouse through). The board is written on in place: four pages - ammunition, other
// supplies, gear and extras - each a list of rows to left-click (buy one) or right-click
// (sell one back). Items above the player's prestige show as "n/a". "Default" and "Random"
// write a whole order the way the computer players shop. "Next Page" past the last page
// lowers the board; a click anywhere raises it again. "Order Done" (or any key) checks the
// order, saves it to blast.cfg and starts the battle.

#include <string.h>
#include <io.h>
#include <fcntl.h>
#include <sys/stat.h>
#include "surface.h"
#include "sound.h"
#include "pen.h"
#include "gamedata.h"
#include "store.h"
#include "battle.h"
#include "world.h"
#include "player.h"

DWORD  g_dwGameSeed;                    // 0x487578
Player g_StorePlayer;                   // 0x488840
int    g_nBoardFrame;                   // 0x48890c
RECT   g_rcStoreRow[12];                // 0x488910
int    g_nStoreSel;                     // 0x488a50
int    g_nStorePage;                    // 0x488a54
int    g_nStoreRows;                    // 0x488a58
int    g_bBoardUp;                      // 0x488a60
View*  g_pStore;                        // 0x488a64
View*  g_pBoard;                        // 0x488a68
int    g_nTurnOrder[8];                 // 0x489220
int    g_n489268;                       // 0x489268
int    g_nEdgeType;                     // 0x4885f0

// Help, Order Done, Default, Random, Next Page, Last Page
static RECT s_rcStoreButton[6] = {                                      // 0x431c88
    { 405, 439, 495, 455 }, { 405, 459, 495, 475 },
    { 310, 439, 400, 455 }, { 310, 459, 400, 475 },
    { 155, 339, 245, 355 }, { 155, 359, 245, 375 }
};
static const char* s_pszStoreButton[6] = {                              // 0x431ce8
    "HELP!!!", "Order Done", "Default", "Random", "Next Page", "Last Page"
};
// The parts of the board written on, wiped before each redraw.
static RECT s_rcBoardClear[5] = {                                       // 0x431d00
    { 140, 125, 500, 300 }, { 140, 300, 470, 338 }, { 140, 338, 435, 360 },
    { 140, 360, 480, 390 }, { 140, 390, 500, 480 }
};
static const char* s_pszStoreTotal[5] = {                               // 0x431d50
    "TOTAL=====", "AMMO-----", "OTHER----", "GEAR-----", "EXTRA----"
};

#define STORE_TIMER  1
#define BOARD_CLEAR  0x3f   // board colour under the writing

// 0x419940
int StartGame(void)
{
    g_dwGameSeed = timeGetTime();
    for (int i = 0; i < g_nPlayers; i++)
        g_nTurnOrder[i] = i;
    int scale = g_nRound + 49;
    for (int i = 0; i < 4; i++)
        g_nTankStat[i] = g_nTankStatBase[i] * scale / 50;
    NewWorld();
    InitPlayers();
    g_n489268 = 0;
    g_nScreenMode = 3;
    g_pPalette->LoadView(&g_pStore, "store", NULL);
    g_pPalette->LoadView(&g_pBoard, "board", NULL);
    g_StorePlayer = g_Players[g_nProfile];
    if (g_nRound == 1) {
        // Start from the last order (blast.cfg), less what the player may not buy yet,
        // scaled to the starting money if it costs more, or over 1000 less.
        LoadOrder(&g_StorePlayer);
        g_StorePlayer.prestige = g_Players[g_nProfile].prestige;
        strcpy(g_StorePlayer.name, g_szPlayerName);
        g_StorePlayer.ammoCost = 0;
        for (int i = 0; i < NUM_AMMO; i++) {
            if (g_StorePlayer.prestige < (int)g_Weapons[i].prestige)
                g_StorePlayer.ammo[i] = 0;
            g_StorePlayer.ammoCost += g_StorePlayer.ammo[i] * g_Weapons[i].cost;
        }
        g_StorePlayer.itemCost = 0;
        for (int i = 0; i < NUM_ITEMS; i++) {
            if (g_StorePlayer.prestige < g_Items[i].prestige)
                g_StorePlayer.items[i] = 0;
            g_StorePlayer.itemCost += g_StorePlayer.items[i] * g_Items[i].cost;
        }
        int money = g_nStartMoney;
        g_StorePlayer.upgradeCost = 0;
        for (int b = 0; b < NUM_UPGRADES; b++) {
            if (g_StorePlayer.upgrades & (1 << b)) {
                if (g_StorePlayer.prestige < g_Upgrades[b].prestige)
                    g_StorePlayer.upgrades ^= (BYTE)(1 << b);
                else
                    g_StorePlayer.upgradeCost += g_Upgrades[b].cost;
            }
        }
        int total = g_StorePlayer.upgradeCost + g_StorePlayer.ammoCost + g_StorePlayer.itemCost;
        if (total != 0 && (money < total || total < money - 1000)) {
            g_StorePlayer.upgradeCost = 0;
            g_StorePlayer.ammoCost = 0;
            for (int i = 0; i < NUM_AMMO; i++) {
                int n = (int)(money * g_StorePlayer.ammo[i]) / total;
                if (n > 250)
                    n = 250;
                g_StorePlayer.ammo[i] = (BYTE)n;
                g_StorePlayer.ammoCost += n * g_Weapons[i].cost;
            }
            g_StorePlayer.itemCost = 0;
            for (int i = 0; i < NUM_ITEMS; i++) {
                int n = (int)(money * g_StorePlayer.items[i]) / total;
                if (n > 250)
                    n = 250;
                g_StorePlayer.items[i] = (BYTE)n;
                g_StorePlayer.itemCost += n * g_Items[i].cost;
            }
            for (int b = 0; b < NUM_UPGRADES; b++) {
                if (g_StorePlayer.upgrades & (1 << b)) {
                    if (money * money / total < g_Upgrades[b].cost)
                        g_StorePlayer.upgrades += (BYTE)(-1 << b);  // sic: clears the (set) bit
                    else
                        g_StorePlayer.upgradeCost += g_Upgrades[b].cost;
                }
            }
            total = g_StorePlayer.ammoCost + g_StorePlayer.upgradeCost + g_StorePlayer.itemCost;
        }
        g_StorePlayer.cash = money - total;
    }
    g_nStoreRows = 0;
    g_nBoardFrame = 0;
    g_nStoreSel = -1;
    g_bBoardUp = 1;
    g_nStorePage = 1;
    DrawStore();
    return 1;
}

// 0x419cb0
// Returns 0 if the player chose to stay in the warehouse.
int OrderDone(void)
{
    Player* p = &g_Players[g_nProfile];
    *p = g_StorePlayer;
    if (p->ammoCost == 0 &&
        MessageBoxA(g_hWnd, "You Have Not Bought Any Weapons\nExit the Warehouse?",
                    "'Blast Doors' Alert", MB_YESNO | MB_ICONQUESTION) != IDYES)
        return 0;
    if (p->itemCost == 0 &&
        MessageBoxA(g_hWnd, "You Have Not Bought Any Supplies\nExit the Warehouse?",
                    "'Blast Doors' Alert", MB_YESNO | MB_ICONQUESTION) != IDYES)
        return 0;
    if (p->cash > 499 &&
        MessageBoxA(g_hWnd, "You Still Have Money to Spend\nExit the Warehouse?",
                    "'Blast Doors' Alert", MB_YESNO | MB_ICONQUESTION) != IDYES)
        return 0;
    p->flags = 0;
    if (p->upgrades & 0x10)
        p->flags = 2;
    if (p->upgrades & 0x20)
        p->flags |= 4;
    p->ammo[19] = 0xff;
    if (g_nRound == 1)
        SaveOrder(p);
    FreeStore();
    int edge = g_nTerrainEdge;
    if (edge == 4)
        edge = bd_rand() & 3;           // "Surprise me"
    g_nEdgeType = edge;
    StartBattle();
    return 1;
}

// 0x419dd0
void FreeStore(void)
{
    if (g_pBoard != NULL)
        delete g_pBoard;
    g_pBoard = NULL;
    if (g_pStore != NULL)
        delete g_pStore;
    g_pStore = NULL;
    KillTimer(g_hWnd, STORE_TIMER);
}

// 0x419e30
// Each paint moves the board one step towards where it is going and paints again.
LRESULT StoreWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg) {
    case WM_SETCURSOR:
        SetCursor(g_hCurArrow);
        return 0;

    case WM_PAINT:
        PresentStore();
        ValidateRect(hWnd, NULL);
        if (g_bBoardUp && g_nBoardFrame <= 9)
            g_nBoardFrame++;
        else if (!g_bBoardUp && g_nBoardFrame >= 1)
            g_nBoardFrame--;
        else
            return 0;
        InvalidateRect(hWnd, NULL, FALSE);
        return 0;

    case WM_TIMER:
        SetTimer(g_hWnd, STORE_TIMER, 50, NULL);
        InvalidateRect(g_hWnd, NULL, FALSE);
        return 0;

    case WM_KEYDOWN:
        return OrderDone();

    case WM_LBUTTONDOWN:
    case WM_RBUTTONDOWN:
        StoreClick(lParam & 0xffff, (DWORD)lParam >> 16, msg == WM_LBUTTONDOWN);
        return 0;

    case MM_MCINOTIFY:
        g_bMciBusy = 0;
        return 0;
    }
    return DefWindowProcA(hWnd, msg, wParam, lParam);
}

// 0x419f60
// add: left button (buy one) rather than right (sell one back).
int StoreClick(int x, int y, int add)
{
    if (!g_bBoardUp) {
        g_bBoardUp = 1;
        g_nStorePage = 1;
        DrawStore();
        SetTimer(g_hWnd, STORE_TIMER, 50, NULL);
        return 1;
    }
    for (short b = 0; b < 6; b++) {
        POINT pt;
        pt.y = y;
        pt.x = x;
        if (!PtInRect(&s_rcStoreButton[b], pt))
            continue;
        PlaySfx(&g_sndUI[0]);
        switch (b) {
        case 0:
            ShowHelpDialog(g_hWnd);
            return 1;
        case 1:
            return OrderDone();
        case 2:
            DefaultOrder(&g_StorePlayer);
            DrawStore();
            return 1;
        case 3:
            RandomOrder(&g_StorePlayer);
            DrawStore();
            return 1;
        case 4:
        case 5: {
            int page = (b == 4) ? g_nStorePage + 1 : g_nStorePage + 4;
            g_nStoreSel = -1;
            g_nStorePage = page % 5;
            if (g_nStorePage == 0) {
                g_bBoardUp = 0;
                SetTimer(g_hWnd, STORE_TIMER, 50, NULL);
                return 1;
            }
            DrawStore();
            return 1;
        }
        }
        return 1;
    }

    short row = 0;
    for (; row < g_nStoreRows; row++) {
        POINT pt;
        pt.y = y;
        pt.x = x;
        if (PtInRect(&g_rcStoreRow[row], pt))
            break;
    }
    if (row == g_nStoreRows)
        return 0;
    PlaySfx(&g_sndUI[0]);
    int page = g_nStorePage;
    g_nStoreSel = row;
    Player* p = &g_StorePlayer;
    if (page == 1 || page == 2) {
        int i = (page == 2) ? row + NUM_WEAPONS : row;
        int cost = g_Weapons[i].cost;
        if (add) {
            if (p->ammo[i] < 250 && cost <= p->cash) {
                p->ammo[i]++;
                p->ammoCost += cost;
                p->cash -= cost;
            }
        } else if (p->ammo[i] != 0) {
            p->ammo[i]--;
            p->ammoCost -= cost;
            p->cash += cost;
        }
    }
    if (page == 3) {
        int cost = g_Items[row].cost;
        if (add) {
            if (p->items[row] < 250 && cost <= p->cash) {
                p->items[row]++;
                p->itemCost += cost;
                p->cash -= cost;
            }
        } else if (p->items[row] != 0) {
            p->items[row]--;
            p->itemCost -= cost;
            p->cash += cost;
        }
    }
    if (page == 4) {
        int cost = g_Upgrades[row].cost;
        BYTE bit = (BYTE)(1 << row);
        if (add) {
            if ((p->upgrades & bit) == 0 && cost <= p->cash) {
                p->upgrades ^= bit;
                p->upgradeCost += cost;
                p->cash -= cost;
            }
        } else if (p->upgrades & bit) {
            p->upgrades ^= bit;
            p->upgradeCost -= cost;
            p->cash += cost;
        }
    }
    DrawStore();
    return 1;
}

// Row y of a page: its click area (or none when not for sale) and frame.
static void StoreRow(Pen* pen, int row, int y, int forSale)
{
    if (forSale)
        SetRect(&g_rcStoreRow[row], 0x91, y - 2, 0x1c7, y + 14);
    else
        SetRect(&g_rcStoreRow[row], -10, -10, -5, -5);
    pen->color = 0x38;
    pen->FrameRect(0x91, y - 2, 0x1c7, y + 14);
}

// A row the player has not the prestige for. The caller writes the prestige needed.
static void StoreRowNA(Pen* pen, int row, int y, const char* name)
{
    StoreRow(pen, row, y, 0);
    pen->color = 0xca;
    pen->MoveTo(0x96, y);
    pen->DrawString("n/a");
    pen->MoveTo(0xd2, y);
    pen->DrawString(name);
    pen->MoveTo(0x14a, y);
    pen->DrawString("need Prestige ");
}

// One row for sale: count, name, unit cost (green if affordable, else red) and cost of all.
static void StoreRowItem(Pen* pen, int row, int y, int count, const char* name, int cost)
{
    StoreRow(pen, row, y, 1);
    pen->color = (cost <= g_StorePlayer.cash) ? 0x30 : 0x18;
    pen->MoveTo(0x96, y);
    pen->DrawNumber(count);
    pen->MoveTo(0xd2, y);
    pen->DrawString(name);
    pen->MoveTo(0x14a, y);
    pen->DrawNumber(cost);
    pen->MoveTo(0x186, y);
    pen->DrawNumber(cost * count);
}

// 0x41a2e0
// Writes the current page on the board and shows it. (The row helpers above are written
// out in each page's loop in the original.)
void DrawStore(void)
{
    Player* p = &g_StorePlayer;
    View* v = g_pBoard;
    Surface* s = v->surface;
    if (!s->locked)
        s->Lock();
    Pen pen((BYTE*)s->lockDesc.lpSurface + s->lockDesc.lPitch * v->rc.top + v->rc.left,
            SCREEN_WIDTH, SCREEN_HEIGHT);
    for (int i = 0; i < 5; i++)
        pen.FillRect(s_rcBoardClear[i].left, s_rcBoardClear[i].top,
                     s_rcBoardClear[i].right, s_rcBoardClear[i].bottom, BOARD_CLEAR);
    pen.bShadow = 0;
    pen.color = 0x30;
    pen.font = 0;
    for (short b = 0; b < 6; b++) {
        RECT rc = s_rcStoreButton[b];
        if (b == 1)
            pen.FrameRect2(rc.left, rc.top, rc.right, rc.bottom);
        else
            pen.FrameRect(rc.left, rc.top, rc.right, rc.bottom);
        const char* label = s_pszStoreButton[b];
        short w = pen.StringWidth(label);
        pen.MoveTo((rc.left + rc.right - w) / 2, rc.top + 1);
        pen.DrawString(label);
    }
    pen.MoveTo(0x1c7, 0x73);
    pen.DrawString("page");
    pen.MoveTo(0x1c7, 0x82);
    pen.DrawChar((char)g_nStorePage + '0');
    pen.DrawChar('/');
    pen.DrawChar('4');
    pen.MoveTo(0x91, 0x1c0);
    pen.DrawString("Left Click to Add");
    pen.MoveTo(0x91, 0x1cf);
    pen.DrawString("Right Click to Sub");
    pen.MoveTo(0x96, 0x82);
    pen.DrawString("Count");
    pen.MoveTo(0xd2, 0x82);
    pen.DrawString("Item");
    pen.MoveTo(0x14a, 0x82);
    pen.DrawString("$Cost");
    pen.MoveTo(0x186, 0x82);
    pen.DrawString("$Total");
    pen.font = 1;

    int y = 0;                  // undefined in the original on page 0, which is never drawn
    int sum = 0;
    const char* const* text = NULL;
    if (g_nStorePage == 1 || g_nStorePage == 2) {
        int first = (g_nStorePage == 1) ? 0 : NUM_WEAPONS;
        g_nStoreRows = (g_nStorePage == 1) ? 12 : 7;
        y = 0x96;
        for (int row = 0; row < g_nStoreRows; row++, y += 15) {
            Weapon* w = &g_Weapons[first + row];
            if (p->prestige < (int)w->prestige) {
                StoreRowNA(&pen, row, y, w->name);
                pen.DrawNumber(w->prestige);
            } else {
                StoreRowItem(&pen, row, y, p->ammo[first + row], w->name, w->cost);
                sum += w->cost * p->ammo[first + row];
            }
        }
        text = (g_nStorePage == 1) ? g_pszWeaponText[g_nStoreSel] : g_pszSupplyText[g_nStoreSel];
    }
    if (g_nStorePage == 3) {
        g_nStoreRows = 12;
        y = 0x96;
        for (int row = 0; row < g_nStoreRows; row++, y += 15) {
            Item* it = &g_Items[row];
            if (p->prestige < it->prestige) {
                StoreRowNA(&pen, row, y, it->name);
                pen.DrawNumber(it->prestige);
            } else {
                StoreRowItem(&pen, row, y, p->items[row], it->name, it->cost);
            }
        }
        text = g_pszItemText[g_nStoreSel];
        sum = p->itemCost;
    }
    if (g_nStorePage == 4) {
        g_nStoreRows = 6;
        y = 0x96;
        for (int row = 0; row < g_nStoreRows; row++, y += 15) {
            Upgrade* u = &g_Upgrades[row];
            if (p->prestige < u->prestige) {
                StoreRowNA(&pen, row, y, u->name);
                pen.DrawNumber(u->prestige);
            } else {
                short owned = (p->upgrades & (1 << row)) != 0;
                StoreRowItem(&pen, row, y, owned, u->name, u->cost);
            }
        }
        text = g_pszUpgradeText[g_nStoreSel];
        sum = p->upgradeCost;
    }

    pen.font = 0;
    pen.color = 0x30;
    pen.MoveTo(0x122, y + 3);
    pen.DrawString(s_pszStoreTotal[g_nStorePage]);
    pen.MoveTo(0x181, y + 3);
    pen.DrawChar('$');
    pen.DrawNumber(sum);
    pen.color = 0x30;
    pen.MoveTo(0x122, y + 0x12);
    pen.DrawString(s_pszStoreTotal[0]);
    pen.MoveTo(0x181, y + 0x12);
    pen.DrawChar('$');
    pen.DrawNumber(p->itemCost + p->upgradeCost + p->ammoCost);
    pen.color = 0x30;
    pen.MoveTo(0x122, y + 0x21);
    pen.DrawString("CASH LEFT");
    pen.MoveTo(0x181, y + 0x21);
    pen.DrawChar('$');
    pen.DrawNumber(p->cash);

    // Column rules
    pen.color = 0x38;
    pen.MoveTo(0xcd, 0x94);
    pen.LineRel(0, y - 0x96);
    pen.MoveTo(0x145, 0x94);
    pen.LineRel(0, y - 0x96);
    pen.MoveTo(0x181, 0x94);
    pen.LineRel(0, y - 0x96);

    pen.color = 0x34;
    if (g_nStoreSel >= 0) {
        pen.font = 1;
        pen.MoveTo(0xa0, 0x17c);
        pen.DrawString(text[0]);
        pen.MoveTo(0xa0, 0x18b);
        pen.DrawString(text[1]);
        pen.MoveTo(0xa0, 0x19a);
        pen.DrawString(text[2]);
        pen.MoveTo(0xa0, 0x1a9);
        pen.DrawString(text[3]);
    }
    PresentStore();
    InvalidateRect(g_hWnd, NULL, FALSE);
}

// 0x41b0d0
// The warehouse with the board risen frame * 48 rows from the bottom. Rows are taken as 640
// bytes on all three surfaces (original).
void PresentStore(void)
{
    int frame = g_nBoardFrame;
    int rows = frame * 48;

    Surface* ss = g_pStore->surface;
    if (!ss->locked)
        ss->Lock();
    BYTE* store = (BYTE*)ss->lockDesc.lpSurface + ss->lockDesc.lPitch * g_pStore->rc.top + g_pStore->rc.left;
    Surface* ds = g_pScreen->surface;
    if (!ds->locked)
        ds->Lock();
    BYTE* screen = (BYTE*)ds->lockDesc.lpSurface + ds->lockDesc.lPitch * g_pScreen->rc.top + g_pScreen->rc.left;
    unsigned top = (SCREEN_HEIGHT - rows) * SCREEN_WIDTH;
    memcpy(screen, store, top);

    if (rows > 0) {
        Surface* bs = g_pBoard->surface;
        if (!bs->locked)
            bs->Lock();
        BYTE* board = (BYTE*)bs->lockDesc.lpSurface + bs->lockDesc.lPitch * g_pBoard->rc.top + g_pBoard->rc.left;
        store += top;
        screen += top;
        for (int n = frame * 48 * SCREEN_WIDTH; n != 0; n--) {
            BYTE c = *board++;
            if (c == 0)
                c = *store;
            *screen++ = c;
            store++;
        }
    }
    PresentScreen();
}

// 0x41b280
// The last order: ammunition and supply counts, gear counts and extras.
void LoadOrder(Player* p)
{
    short fd = (short)_open("blast.cfg", _O_BINARY | _O_RDONLY);
    if (fd != -1) {
        _read(fd, p->ammo, 20);
        _read(fd, p->items, 12);
        _read(fd, &p->upgrades, 1);
        _close(fd);
    }
}

// 0x41b2e0
void SaveOrder(Player* p)
{
    short fd = (short)_open("blast.cfg", _O_BINARY | _O_WRONLY);
    if (fd == -1) {
        fd = (short)_creat("blast.cfg", _S_IWRITE);
        if (fd == -1)
            return;
        _close(fd);
        fd = (short)_open("blast.cfg", _O_BINARY | _O_WRONLY);
        if (fd == -1)
            return;
    }
    _write(fd, p->ammo, 20);
    _write(fd, p->items, 12);
    _write(fd, &p->upgrades, 1);
    _close(fd);
}
