// objects.cpp - the object table and the small battlefield objects (original module
// 0x40ff20-0x410b5f). See objects.h.

#include "blast.h"
#include <stddef.h>

static_assert(sizeof(Tank) == 0x94, "Tank size");
static_assert(sizeof(RoundState) == 0x84, "RoundState size");
static_assert(offsetof(Tank, cash) == 0x78 && offsetof(Tank, bank) == 0x7c && offsetof(Tank, kills) == 0x84, "Tank results fields");
static_assert(offsetof(Tank, name) == 0x14 && offsetof(Tank, quip) == 0x28 && offsetof(Tank, quipState) == 0x68 &&
              offsetof(Tank, flags) == 0x6c, "Tank layout");

Object* g_pObject[NUM_OBJECTS];         // 0x463b60
HPEN    g_hpenObj[9];                   // 0x463f48

// 0x40ff30 (static initializer, stub 0x40ff20): the three pens this module makes
static struct ObjectPensInit {
    ObjectPensInit()
    {
        g_hpenObj[6] = CreatePen(PS_DOT, 1, RGB(0, 0, 0x80));
        g_hpenObj[7] = CreatePen(PS_SOLID, 2, RGB(0xff, 0, 0));
        g_hpenObj[8] = CreatePen(PS_SOLID, 3, RGB(0xff, 0xf4, 0));
    }
} s_objectPensInit;

// 0x410360
Object::Object(int cx, int cy)
{
    x = y = z = 0;
    PlaceAtCell(cx, cy);
    index = 0xff;
}

// 0x4103c0 (0x4103a0 is the deleting destructor)
Object::~Object() {}

// 0x4103d0  stands the object on the ground of cell (cx, cy)
// QUIRK: (cx * 20) / 20 and back again: the original does the round trip too.
void Object::PlaceAtCell(int cx, int cy)
{
    y = cy * CELL_UNITS;
    x = cx * CELL_UNITS;
    z = g_Map[x / CELL_UNITS][y / CELL_UNITS].height * CELL_UNITS;
}

// 0x410440
void Object::SetPos(int nx, int ny, int nz)
{
    x = nx;
    y = ny;
    z = nz;
}

int Object::ScreenX(void) { return CellAt(x, y).sx; }
int Object::ScreenY(void) { return CellAt(x, y).sy - ((z / CELL_UNITS) * g_nTiltZ >> 10); }

// 0x40ff70  the eight tanks, in slots 0-7
void CreateTanks(void)
{
    memset(g_pObject, 0, sizeof g_pObject);
    for (int i = 0; i < 8; i++) {
        Tank* t = new Tank;
        g_pObject[i] = t;
        t->index = i;
    }
}

// 0x40fff0  at shut-down
// QUIRK: deleting an object clears its own slot, so the loop sees NULL afterwards; the tanks'
// destructor does not, and their slots are left pointing at freed memory.
void DeleteAllObjects(void)
{
    for (int i = 0; i < NUM_OBJECTS; i++)
        if (g_pObject[i] != NULL)
            delete g_pObject[i];
}

// 0x410010  everything but the tanks
void ClearObjects(void)
{
    for (int i = 8; i < NUM_OBJECTS; i++)
        if (g_pObject[i] != NULL) {
            delete g_pObject[i];
            g_pObject[i] = NULL;
        }
}

// 0x410040  puts o in the first free slot. When the table is full the oldest decoy makes room;
// with no decoy either, nothing is added and 0xff comes back.
// QUIRK: the first-free search stops at the first empty slot, so the decoy search only ever
// covers the slots before it.
int AddObject(Object* o)
{
    DWORD oldest = 0xffffffff;
    int victim = 0xff;
    int i;
    for (i = 0; i < NUM_OBJECTS; i++) {
        if (g_pObject[i] == NULL)
            break;
        if (g_pObject[i]->Type() == OT_DECOY && ((Decoy*)g_pObject[i])->made <= oldest) {
            oldest = ((Decoy*)g_pObject[i])->made;
            victim = i;
        }
    }
    if (i == NUM_OBJECTS) {
        if (victim == 0xff)
            return 0xff;
        i = victim;
        if (g_pObject[victim] != NULL)
            delete g_pObject[victim];
    }
    o->index = i;
    g_pObject[i] = o;
    return i;
}

// 0x4100c0
int CountObjects(void)
{
    int n = 0;
    for (int i = 0; i < NUM_OBJECTS; i++)
        if (g_pObject[i] != NULL)
            n++;
    return n;
}

// 0x4100e0  the next used slot after i, -1 at the end
int NextObject(int i)
{
    for (i++; i < NUM_OBJECTS; i++)
        if (g_pObject[i] != NULL)
            return i;
    return -1;
}

// 0x410110  NEW in 2.04: the n-th object in the table (counting used slots only), NULL past the
// end. The AI uses it to pick a random target (AiPickTarget).
Object* NthObject(int n)
{
    for (int i = 0; i < NUM_OBJECTS; i++)
        if (g_pObject[i] != NULL) {
            if (n < 1)
                return g_pObject[i];
            n--;
        }
    return NULL;
}

// 0x410140
Object* GetObject(int i)
{
    if (i < 0 || i > NUM_OBJECTS - 1)
        return NULL;
    return g_pObject[i];
}

// 0x410160
Tank* GetTank(int i)
{
    if (i >= 0 && i < 8 && g_pObject[i] != NULL && g_pObject[i]->Type() == OT_TANK)
        return (Tank*)g_pObject[i];
    return NULL;
}

// 0x410190
Wreck* FindWreck(int owner)
{
    for (int i = 0; i < NUM_OBJECTS; i++) {
        Object* o = g_pObject[i];
        if (o != NULL && o->Type() == OT_WRECK && ((Wreck*)o)->owner == owner)
            return (Wreck*)o;
    }
    return NULL;
}

// 0x4101e0  a tank, crate or mine on cell (cx, cy)
Object* ObjectAtCell(int cx, int cy)
{
    return ObjectNear(cx, cy, g_Map[cx][cy].height);
}

// 0x410210  a tank, crate or mine within 10 units of (px, py, pz)
// QUIRK: ObjectAtCell passes cell coordinates, which are compared with world coordinates (20 a
// cell), so only an object near the corner of the map is ever found.
Object* ObjectNear(int px, int py, int pz)
{
    for (int i = 0; i < NUM_OBJECTS; i++) {
        Object* o = g_pObject[i];
        if (o == NULL)
            continue;
        int t = o->Type();
        if (t == OT_WRECK || t == OT_LINE || t == OT_DECOY)
            continue;
        if ((px - o->x) * (px - o->x) + (py - o->y) * (py - o->y) + (pz - o->z) * (pz - o->z) <= 100)
            return o;
    }
    return NULL;
}

// 0x4102a0
void DrawGroundObjects(void)
{
    for (int i = 0; i < NUM_OBJECTS; i++)
        if (g_pObject[i] != NULL && g_pObject[i]->DrawGround()) {
            delete g_pObject[i];
            g_pObject[i] = NULL;
        }
}

// 0x4102e0
void DrawObjects(void)
{
    for (int i = 0; i < NUM_OBJECTS; i++)
        if (g_pObject[i] != NULL && g_pObject[i]->Draw()) {
            delete g_pObject[i];
            g_pObject[i] = NULL;
        }
}

// 0x410320
void DrawObjectLines(HDC hdc)
{
    for (int i = 0; i < NUM_OBJECTS; i++)
        if (g_pObject[i] != NULL && g_pObject[i]->DrawLines(hdc)) {
            delete g_pObject[i];
            g_pObject[i] = NULL;
        }
}

// The destructors of everything made during a round free their slot.
static void FreeSlot(Object* o) { g_pObject[o->index] = NULL; }

// --- Decoy -------------------------------------------------------------------------------

// 0x410460
Decoy::Decoy(int cx, int cy, int nOwner) : Object(cx, cy)
{
    owner = nOwner;
    made = GetTickCount();
}

// 0x4104e0 (0x4104c0 is the deleting destructor)
Decoy::~Decoy() { FreeSlot(this); }

int  Decoy::Type(void) { return OT_DECOY; }                    // 0x41f490 (shared)

// 0x410500 (the tank's code; the vtable points at it)
bool Decoy::HitTest(int px, int py)
{
    int sx = ScreenX(), sy = ScreenY();
    return sx - 10 < px && px < sx + 10 && sy - 10 < py && py < sy + 10;
}

bool Decoy::DrawGround(void) { return false; }                 // 0x4105a0
bool Decoy::DrawLines(HDC) { return false; }                   // 0x410b50

// 0x4105b0  drawn exactly like its owner's tank; the turn marker shows on it for everyone but
// the owner's player.
bool Decoy::Draw(void)
{
    int active = ActiveTank();
    Tank* t = GetTank(owner);
    Cell& c = CellAt(x, y);
    int sx = c.sx;
    int sy = ScreenY();
    int depth = c.depth;
    if (!(t->flags & TANK_ALIVE))
        return false;
    DrawTankBody(g_ddsdWorld, sx, sy, depth, owner);
    DrawShield(sx, sy, depth, owner);
    switch (t->loadout->Stat(0) * 4 / (t->loadout->cap[0] + 1)) {
    case 0: DrawPip(sx - 4, sy - 2, depth);     // falls through
    case 1: DrawPip(sx + 4, sy - 2, depth);     // falls through
    case 2: DrawPip(sx, sy - 5, depth);
    }
    if (owner == active && active != g_nLocalTank)
        DrawTurnMarker(sx, sy, depth);
    return false;
}

// --- LineObj -----------------------------------------------------------------------------

// 0x410720
LineObj::LineObj(int cx, int cy, int x2, int y2, int z2, int nPen) : Object(cx, cy)
{
    tx = x2;
    ty = y2;
    tz = z2;
    pen = nPen;
}

// 0x410790
LineObj::~LineObj() { FreeSlot(this); }

int  LineObj::Type(void) { return OT_LINE; }                   // 0x401b60
bool LineObj::HitTest(int, int) { return false; }              // 0x4015e0
bool LineObj::DrawGround(void) { return false; }               // 0x410b40
bool LineObj::Draw(void) { return false; }                     // 0x410b40

// 0x4107b0
// QUIRK: returns true, so the walker deletes it after one drawing (the line lasts a frame).
bool LineObj::DrawLines(HDC hdc)
{
    POINT p;
#ifndef BD_ORIGINAL
    // WIN11: Defences gives tanks 3-7 pens past the table (QUIRK there); the original selected
    // whatever lay after it, which fails, so the line kept the pen already selected.
    if ((unsigned)pen < 9)
        SelectObject(hdc, g_hpenObj[pen]);
#else
    SelectObject(hdc, g_hpenObj[pen]);
#endif
    WorldToScreen(tx, ty, tz, &p);
    MoveToEx(hdc, ScreenX(), ScreenY(), NULL);
    LineTo(hdc, p.x, p.y);
    return true;
}

// --- Crate, Wreck, Mine ------------------------------------------------------------------

// 0x410880
Crate::Crate(int cx, int cy) : Object(cx, cy) {}
// 0x4108c0
Crate::~Crate() { FreeSlot(this); }
int  Crate::Type(void) { return OT_CRATE; }                    // 0x402fb0
bool Crate::HitTest(int, int) { return false; }                // 0x4015e0
bool Crate::DrawLines(HDC) { return false; }                   // 0x410b50
bool Crate::Draw(void) { return false; }                       // 0x410b40
// 0x4108e0
bool Crate::DrawGround(void)
{
    Cell& c = CellAt(x, y);
    DrawCrate(c.sx, ScreenY(), c.depth);
    return false;
}

// 0x410960
Wreck::Wreck(int cx, int cy, int nOwner) : Object(cx, cy) { owner = nOwner; }
// 0x4109b0
Wreck::~Wreck() { FreeSlot(this); }
int  Wreck::Type(void) { return OT_WRECK; }                    // 0x4032d0
bool Wreck::HitTest(int, int) { return false; }                // 0x4015e0
bool Wreck::DrawLines(HDC) { return false; }                   // 0x410b50
bool Wreck::Draw(void) { return false; }                       // 0x410b40
// 0x4109d0
bool Wreck::DrawGround(void)
{
    Cell& c = CellAt(x, y);
    DrawWreck(c.sx, ScreenY(), c.depth);
    return false;
}

// 0x410a50
Mine::Mine(int cx, int cy, int nOwner, int nWeapon) : Object(cx, cy)
{
    weapon = nWeapon;
    owner = nOwner;
}
// 0x410aa0
Mine::~Mine() { FreeSlot(this); }
int  Mine::Type(void) { return OT_MINE; }                      // 0x401620
bool Mine::HitTest(int, int) { return false; }                 // 0x4015e0
bool Mine::DrawLines(HDC) { return false; }                    // 0x410b50
bool Mine::Draw(void) { return false; }                        // 0x410b40
// 0x410ac0
bool Mine::DrawGround(void)
{
    Cell& c = CellAt(x, y);
    DrawMine(c.sx, ScreenY(), c.depth);
    return false;
}
