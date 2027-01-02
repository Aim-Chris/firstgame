#include <stddef.h>
#include <raylib.h>
#include <raymath.h>
#include <items/item.h>
#include <player/health.h>
#include <viewmodel/viewmodel.h>
#include <inventory/bag.h>
#include <inventory/inventory.h>

// All sizes are for a 1920 x 1080 window and scale with it
#define SCREEN_W      1920.0f
#define SCREEN_H      1080.0f
#define CELL          80.0f       // one square
#define BAG_X         690.0f      // the first square
#define BAG_Y         300.0f
#define SLOT_X        110.0f      // the three weapons on the left
#define SLOT_Y        262.0f
#define SLOT_NEXT     212.0f      // from one to the next
#define SLOT_CELL     72.0f
#define SLOT_W        6           // in squares
#define SLOT_H        2
#define PANEL_X       1400.0f     // the text on the right
#define PANEL_Y       300.0f
#define PANEL_W       440.0f
#define MENU_W        220.0f
#define MENU_ROW      46.0f

// How the picture of the bag lies around the squares, in squares
#define PICTURE_LEFT  1.1f
#define PICTURE_TOP   2.1f
#define PICTURE_W     9.2f
#define PICTURE_H     9.7f
// And the picture behind a weapon
#define STRAP_LEFT    0.3f
#define STRAP_TOP     0.25f
#define STRAP_W       6.6f
#define STRAP_H       2.5f

#define TEXT_COLOR    (Color){ 205, 207, 202, 255 }   // same as TITLE_COLOR in menu.c
#define TEXT_SHADOW   (Color){ 90, 12, 12, 255 }
#define GOOD_COLOR    (Color){ 96, 170, 92, 255 }
#define BAD_COLOR     (Color){ 190, 50, 40, 255 }
#define WARN_COLOR    (Color){ 206, 160, 60, 255 }
#define NOTE_TIME     2.5f
#define BAG_VOLUME    0.8f        // all sounds of the bag, 0 to 1
#define OPEN_TIME     0.18f

typedef enum { DO_HOLD, DO_UNEQUIP, DO_USE, DO_COMBINE, DO_DROP } Action;
#define MAX_ACTIONS 5

typedef enum { SOUND_OPEN, SOUND_CLOSE, SOUND_TAKE, SOUND_PUT, SOUND_USE, SOUND_NO, SOUND_COUNT } BagSound;
static const char *SOUND_PATHS[SOUND_COUNT] = {
    "assets/sounds/bag_open.wav", "assets/sounds/bag_close.wav", "assets/sounds/bag_take.wav",
    "assets/sounds/bag_put.wav",  "assets/sounds/bag_use.wav",   "assets/sounds/bag_no.wav",
};

static bool      open;
static float     openTime;
static Texture2D picture, strap;
static Sound     sounds[SOUND_COUNT];

static bool      carrying;        // an item hangs on the mouse
static bool      dragging;        // and the button that took it is still down
static BagItem   carried;         // x and y are where it came from
static Vector2   liftedAt;        // where the mouse was when it took the item, in squares
static Vector2   grab;            // where the mouse holds it, in squares from its top left corner

static int       menuItem = -1;   // right click: the item the menu belongs to
static Vector2   menuPos;
static Action    menuActions[MAX_ACTIONS];
static int       menuCount;

static int       combining = -1;  // waiting for a click on the second item
static int       shown = -1;      // the item the text on the right is about

static char      note[96];
static float     noteTimer;
static Color     noteColor;

// ---------- Loading ----------

void InitInventory()
{
    picture = LoadTexture("assets/inventory/bag.png");
    strap   = LoadTexture("assets/inventory/strap.png");
    SetTextureFilter(picture, TEXTURE_FILTER_BILINEAR);
    SetTextureFilter(strap, TEXTURE_FILTER_BILINEAR);
    if (!IsAudioDeviceReady()) return;
    for (int i = 0; i < SOUND_COUNT; i++) {
        sounds[i] = LoadSound(SOUND_PATHS[i]);
        if (IsSoundValid(sounds[i])) SetSoundVolume(sounds[i], BAG_VOLUME);
    }
}

void UnloadInventory()
{
    UnloadTexture(picture);
    UnloadTexture(strap);
    for (int i = 0; i < SOUND_COUNT; i++) {
        if (IsSoundValid(sounds[i])) UnloadSound(sounds[i]);
        sounds[i] = (Sound){ 0 };
    }
    open = false;
}

// ---------- Small helpers ----------

void Play(BagSound sound)
{
    if (IsSoundValid(sounds[sound])) PlaySound(sounds[sound]);
}

void ShowNote(const char *text, Color color)
{
    TextCopy(note, text);
    noteColor = color;
    noteTimer = NOTE_TIME;
}

void Refuse(const char *text)
{
    ShowNote(text, BAD_COLOR);
    Play(SOUND_NO);
}

float Scale()
{
    return fminf(GetScreenWidth() / SCREEN_W, GetScreenHeight() / SCREEN_H);
}

// From the 1920 x 1080 layout to the real window, always in the middle
Vector2 ToScreen(float x, float y)
{
    float s = Scale();
    return (Vector2){ (GetScreenWidth() - SCREEN_W * s) / 2 + x * s, (GetScreenHeight() - SCREEN_H * s) / 2 + y * s };
}

// The mouse in squares: 0, 0 is the top left corner of the first one
Vector2 MouseSquare()
{
    Vector2 zero = ToScreen(BAG_X, BAG_Y), mouse = GetMousePosition();
    float   size = CELL * Scale();
    return (Vector2){ (mouse.x - zero.x) / size, (mouse.y - zero.y) / size };
}

Rectangle SquareRect(float x, float y, int width, int height)
{
    Vector2 at   = ToScreen(BAG_X + x * CELL, BAG_Y + y * CELL);
    float   size = CELL * Scale();
    return (Rectangle){ at.x, at.y, width * size, height * size };
}

Rectangle SlotRect(int slot)
{
    Vector2 at   = ToScreen(SLOT_X, SLOT_Y + (slot - 1) * SLOT_NEXT);
    float   size = SLOT_CELL * Scale();
    return (Rectangle){ at.x, at.y, SLOT_W * size, SLOT_H * size };
}

// The weapon slot under the mouse, or 0
int HoveredSlot()
{
    for (int s = 1; s <= SLOT_COUNT; s++)
        if (CheckCollisionPointRec(GetMousePosition(), SlotRect(s))) return s;
    return 0;
}

// In a square, or the weapon that is equipped in a slot. -1 when there is nothing
int HoveredItem()
{
    int slot = HoveredSlot();
    if (slot > 0) return SlotIndex(slot);

    Vector2 m = MouseSquare();
    return BagItemAt((int)floorf(m.x), (int)floorf(m.y));
}

// ---------- Carrying ----------

// Where the carried item would land. Close to the edge it snaps to the inside.
BagItem LandingSpot()
{
    Vector2  m    = MouseSquare();
    BagItem spot = carried;
    float x = m.x - grab.x, y = m.y - grab.y;
    float right = BAG_WIDTH - ItemWidth(carried), bottom = BAG_HEIGHT - ItemHeight(carried);
    if (x > -1.0f && x < right + 1.0f)  x = Clamp(x, 0.0f, right);
    if (y > -1.0f && y < bottom + 1.0f) y = Clamp(y, 0.0f, bottom);
    spot.x = (int)roundf(x);
    spot.y = (int)roundf(y);
    return spot;
}

void Lift(int index, Vector2 mouse)
{
    carried  = TakeOut(index);
    carrying = dragging = true;
    grab     = (Vector2){ mouse.x - carried.x, mouse.y - carried.y };
    liftedAt = mouse;
    Play(SOUND_TAKE);
}

// The mouse keeps holding the same spot of the item
void TurnCarried()
{
    float w = ItemWidth(carried), h = ItemHeight(carried);
    grab = carried.turned ? (Vector2){ grab.y, w - grab.x } : (Vector2){ h - grab.y, grab.x };
    carried.turned = !carried.turned;
    Play(SOUND_TAKE);
}

// Two kinds that make something new, or the same kind on one pile
bool DropOnto(int index)
{
    BagItem *under = GetBagItem(index);

    if (MixResult(under->type, carried.type) >= 0) {
        int result = MixResult(under->type, carried.type);
        if (!MixInBag(index, &carried)) { Refuse("No room for that."); return true; }
        carrying = false;
        ShowNote(TextFormat("Made a %s.", GetItemInfo(result)->name), GOOD_COLOR);
        Play(SOUND_USE);
        return true;
    }

    int left = StackOnto(index, carried.type, carried.count);
    if (left == carried.count) return false;
    carried.count = left;
    carrying = left > 0;
    Play(SOUND_PUT);
    return true;
}

// Dropped on a slot: it goes back into the bag, but now it's the equipped one
void PutDownInSlot(int slot)
{
    if (ItemSlot(carried.type) != slot) { Refuse("That doesn't go there."); return; }

    int index = PutInBag(carried);              // where it came from
    if (index < 0 && FindRoom(&carried)) index = PutInBag(carried);
    if (index < 0) { Refuse("No room in the bag."); return; }

    EquipItem(index);
    carrying = false;
    Play(SOUND_PUT);
}

void PutDown()
{
    if (HoveredSlot() > 0) { PutDownInSlot(HoveredSlot()); return; }

    BagItem spot = LandingSpot();
    int under = -1;
    int count = ItemsUnder(spot, &under);

    if (!InsideBag(spot) || count > 1) { Play(SOUND_NO); return; }
    if (count == 1) {
        if (DropOnto(under)) return;

        // One thing in the way: they swap places
        BagItem other = TakeOut(under);
        PutInBag(spot);
        carried = other;
        grab    = (Vector2){ ItemWidth(other) / 2.0f, ItemHeight(other) / 2.0f };
        Play(SOUND_PUT);
        return;
    }
    PutInBag(spot);
    carrying = false;
    Play(SOUND_PUT);
}

// Closing the bag with something on the mouse: back to where it was, or anywhere, or on the ground
void StopCarrying(Player *p)
{
    if (!carrying) return;
    carrying = false;
    if (PutInBag(carried) >= 0) return;
    if (FindRoom(&carried) && PutInBag(carried) >= 0) return;

    Vector3 feet = { p->camera.position.x, p->feetY, p->camera.position.z };
    DropItem(carried.type, carried.count, feet, p->yaw);
}

// ---------- The right click menu ----------

// Is this the weapon she holds right now?
bool InHerHand(int index)
{
    BagItem *it = GetBagItem(index);
    return it && it->equipped && it->type == HeldItem();
}

const char *ActionName(Action action, int index)
{
    switch (action) {
    case DO_HOLD:    return InHerHand(index) ? "Put away" : "Equip";
    case DO_UNEQUIP: return "Unequip";
    case DO_USE:     return "Use";
    case DO_COMBINE: return "Combine";
    default:         return "Drop";
    }
}

void OpenMenu(int index)
{
    int type = GetBagItem(index)->type;
    const ItemInfo *info = GetItemInfo(type);

    menuItem  = index;
    menuPos   = GetMousePosition();
    menuCount = 0;
    if (info->slot > 0)   menuActions[menuCount++] = DO_HOLD;
    if (GetBagItem(index)->equipped) menuActions[menuCount++] = DO_UNEQUIP;
    if (info->heal > 0)   menuActions[menuCount++] = DO_USE;
    if (HasRecipe(type))  menuActions[menuCount++] = DO_COMBINE;
    menuActions[menuCount++] = DO_DROP;

    // Not past the edge of the window
    menuPos.x = fminf(menuPos.x, GetScreenWidth()  - MENU_W * Scale());
    menuPos.y = fminf(menuPos.y, GetScreenHeight() - menuCount * MENU_ROW * Scale());
    Play(SOUND_TAKE);
}

Rectangle MenuRow(int i)
{
    float s = Scale();
    return (Rectangle){ menuPos.x, menuPos.y + i * MENU_ROW * s, MENU_W * s, MENU_ROW * s };
}

// Into its slot and in her hands. When she already holds it, she puts it away.
void Equip(int index)
{
    int slot = ItemSlot(GetBagItem(index)->type);
    if (InHerHand(index)) {
        HoldSlot(slot);
    } else {
        EquipItem(index);
        if (HeldItem() < 0 || ItemSlot(HeldItem()) != slot) HoldSlot(slot);
    }
    Play(SOUND_PUT);
}

// It stays in the bag, but its number key doesn't take it out anymore
void Unequip(int index)
{
    BagItem *it = GetBagItem(index);
    if (InHerHand(index)) HoldSlot(ItemSlot(it->type));     // out of her hands first
    it->equipped = false;
    Play(SOUND_PUT);
}

void UseItem(int index)
{
    BagItem *it = GetBagItem(index);
    const ItemInfo *info = GetItemInfo(it->type);
    if (info->heal <= 0) return;
    if (GetHealth() >= 100.0f) { Refuse("You're not hurt."); return; }

    HealPlayer(info->heal);
    ShowNote(TextFormat("Used %s.", info->name), GOOD_COLOR);
    Play(SOUND_USE);
    if (--it->count == 0) TakeOut(index);
}

void ThrowAway(int index, Player *p)
{
    BagItem item = TakeOut(index);
    Vector3  feet = { p->camera.position.x, p->feetY, p->camera.position.z };
    if (!DropItem(item.type, item.count, feet, p->yaw)) {
        PutInBag(item);
        Refuse("You can't drop it here.");
        return;
    }
    ShowNote(TextFormat("Dropped %s.", GetItemInfo(item.type)->name), TEXT_COLOR);
    Play(SOUND_PUT);
}

void DoAction(Action action, int index, Player *p)
{
    switch (action) {
    case DO_HOLD:    Equip(index); break;
    case DO_UNEQUIP: Unequip(index); break;
    case DO_USE:     UseItem(index); break;
    case DO_COMBINE: combining = index; break;
    case DO_DROP:    ThrowAway(index, p); break;
    }
}

void UpdateMenu(Player *p)
{
    bool left = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
    if (!left && !IsMouseButtonPressed(MOUSE_BUTTON_RIGHT)) return;

    int index = menuItem;
    menuItem = -1;
    for (int i = 0; i < menuCount && left; i++)
        if (CheckCollisionPointRec(GetMousePosition(), MenuRow(i))) DoAction(menuActions[i], index, p);
}

// Combine was picked in the menu, this is the click on the other item
void UpdateCombine()
{
    if (IsMouseButtonPressed(MOUSE_BUTTON_RIGHT)) { combining = -1; return; }
    if (!IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) return;

    int other = HoveredItem(), first = combining;
    combining = -1;
    if (other < 0 || other == first) return;
    if (MixResult(GetBagItem(first)->type, GetBagItem(other)->type) < 0) { Refuse("Those don't go together."); return; }

    carried  = TakeOut(first);
    carrying = true;
    DropOnto(other);
    if (carrying) { carrying = false; PutInBag(carried); }      // it didn't fit
}

// ---------- Open and close ----------

bool InventoryOpen()
{
    return open;
}

void OpenInventory()
{
    open      = true;
    openTime  = 0.0f;
    noteTimer = 0.0f;
    carrying  = false;
    menuItem  = combining = shown = -1;
    Play(SOUND_OPEN);
}

void CloseInventory(Player *p)
{
    if (!open) return;
    StopCarrying(p);
    open = false;
    Play(SOUND_CLOSE);
}

// ---------- Every frame ----------

// Everything you can do with the mouse when no menu is open
void UpdateSquares()
{
    Vector2 mouse = MouseSquare();
    int     hover = HoveredItem();

    if (carrying) {
        shown = -1;
        if (IsMouseButtonPressed(MOUSE_BUTTON_RIGHT) || IsKeyPressed(KEY_R)) TurnCarried();

        // Click and click again, or hold the button and let go somewhere else
        bool letGo = dragging && IsMouseButtonReleased(MOUSE_BUTTON_LEFT);
        if (letGo) dragging = false;
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) || (letGo && Vector2Distance(mouse, liftedAt) > 0.5f)) PutDown();
        return;
    }

    if (hover >= 0) shown = hover;
    if (hover < 0) return;
    if (IsMouseButtonPressed(MOUSE_BUTTON_RIGHT)) OpenMenu(hover);
    else if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        if (HoveredSlot() > 0) Equip(hover);
        else                   Lift(hover, mouse);
    }
}

void UpdateInventory(Player *p, float dt)
{
    openTime  += dt;
    noteTimer -= dt;

    if (menuItem >= 0)       UpdateMenu(p);
    else if (combining >= 0) UpdateCombine();
    else                     UpdateSquares();

    if (!GetBagItem(shown)) shown = -1;
}

// ---------- Drawing ----------

void DrawLabel(const char *text, float x, float y, float size, Color color)
{
    Vector2 at = ToScreen(x, y);
    float   s  = Scale();
    DrawTextEx(GetFontDefault(), text, (Vector2){ at.x + 2 * s, at.y + 2 * s }, size * s, size * s / 10, Fade(BLACK, color.a / 255.0f * 0.8f));
    DrawTextEx(GetFontDefault(), text, at, size * s, size * s / 10, color);
}

// Breaks the text into lines that are not wider than "width". Returns where the next line would be.
float DrawWrapped(const char *text, float x, float y, float width, float size, Color color)
{
    char line[160] = { 0 };
    int  length = 0, lastSpace = -1;

    for (const char *c = text; ; c++) {
        if (*c == ' ' || *c == 0) lastSpace = length;
        line[length] = 0;
        bool tooLong = MeasureTextEx(GetFontDefault(), line, size, size / 10).x > width || length > 150;
        if (tooLong && lastSpace > 0) {
            while (length > 0 && line[length - 1] != ' ') { length--; c--; }
            line[length] = 0;
        }
        if (*c == 0 || (tooLong && lastSpace > 0)) {
            DrawLabel(line, x, y, size, color);
            y += size * 1.35f;
            if (*c == 0) return y;
            length = 0;
            lastSpace = -1;
        }
        line[length++] = *c;
    }
}

void DrawBag()
{
    Vector2 at   = ToScreen(BAG_X - PICTURE_LEFT * CELL, BAG_Y - PICTURE_TOP * CELL);
    float   size = CELL * Scale();
    Rectangle from = { 0, 0, picture.width, picture.height };
    Rectangle to   = { at.x, at.y, PICTURE_W * size, PICTURE_H * size };
    DrawTexturePro(picture, from, to, (Vector2){ 0 }, 0.0f, WHITE);
}

// The picture of an item, turned on its side when it has to be
void DrawIcon(BagItem item, Rectangle to, float alpha)
{
    Texture2D icon = GetItemInfo(item.type)->icon;
    Rectangle from = { 0, 0, icon.width, icon.height };
    float     pad  = 0.04f * CELL * Scale();
    Rectangle fit  = { to.x + to.width / 2, to.y + to.height / 2, to.width - pad * 2, to.height - pad * 2 };
    if (item.turned) { float w = fit.width; fit.width = fit.height; fit.height = w; }

    Rectangle shadow = fit;
    shadow.x += 4 * Scale();
    shadow.y += 5 * Scale();
    Vector2 middle = { fit.width / 2, fit.height / 2 };
    DrawTexturePro(icon, from, shadow, middle, item.turned ? 90.0f : 0.0f, Fade(BLACK, 0.45f * alpha));
    DrawTexturePro(icon, from, fit, middle, item.turned ? 90.0f : 0.0f, Fade(WHITE, alpha));
}

// A small text in the corner of an item
void DrawCorner(const char *text, Rectangle r, bool right, Color color)
{
    float s = Scale(), size = 24 * s;
    Vector2 dim = MeasureTextEx(GetFontDefault(), text, size, size / 10);
    Vector2 at  = { right ? r.x + r.width - dim.x - 7 * s : r.x + 7 * s, right ? r.y + r.height - dim.y - 4 * s : r.y + 5 * s };
    DrawRectangleRec((Rectangle){ at.x - 4 * s, at.y - 1 * s, dim.x + 8 * s, dim.y + 2 * s }, Fade(BLACK, 0.65f));
    DrawTextEx(GetFontDefault(), text, at, size, size / 10, color);
}

void DrawItemIn(BagItem item, Rectangle r, float alpha)
{
    const Weapon *weapon = GetItemInfo(item.type)->weapon;
    DrawIcon(item, r, alpha);
    if (GetItemInfo(item.type)->stack > 1) DrawCorner(TextFormat("%d", item.count), r, true, TEXT_COLOR);
    if (weapon && weapon->loaded)          DrawCorner(TextFormat("%d", weapon->loaded()), r, true, TEXT_COLOR);
}

// A weapon that is equipped shows the number of its key
void DrawEquippedMark(BagItem item, Rectangle r)
{
    if (!item.equipped) return;
    DrawCorner(TextFormat("%d", ItemSlot(item.type)), r, false, item.type == HeldItem() ? ORANGE : TEXT_COLOR);
}

// The frame around an item, and how it looks when you point at it or combine it
void DrawPlacedItem(int index, Rectangle r, Rectangle icon, bool inBag)
{
    BagItem *it   = GetBagItem(index);
    bool    hover = !carrying && menuItem < 0 && index == HoveredItem();
    bool    fits  = combining >= 0 && index != combining && MixResult(it->type, GetBagItem(combining)->type) >= 0;
    bool    dark  = combining >= 0 && index != combining && !fits;
    bool    thick = hover || fits || index == combining || index == menuItem;

    if (inBag)      DrawRectangleRec(r, Fade((Color){ 20, 14, 24, 255 }, hover ? 0.20f : 0.38f));
    else if (hover) DrawRectangleRec(r, Fade(TEXT_COLOR, 0.10f));
    BagItem shownItem = *it;
    if (!inBag) shownItem.turned = false;           // in its slot it always lies the same way
    DrawItemIn(shownItem, icon, dark ? 0.35f : 1.0f);
    if (inBag) DrawEquippedMark(*it, r);

    Color edge = (fits || index == combining) ? GOOD_COLOR : Fade(TEXT_COLOR, thick ? 0.9f : 0.35f);
    if (thick || inBag) DrawRectangleLinesEx(r, thick ? 3 : 1, edge);
}

void DrawBagItems()
{
    for (int i = 0; i < BAG_MAX; i++) {
        BagItem *it = GetBagItem(i);
        if (!it) continue;
        Rectangle r = SquareRect(it->x, it->y, ItemWidth(*it), ItemHeight(*it));
        DrawPlacedItem(i, r, r, true);
    }
}

// In the middle of the slot, in its real proportions
Rectangle SlotIconRect(int slot, BagItem item)
{
    item.turned = false;
    Rectangle r    = SlotRect(slot);
    float     size = SLOT_CELL * Scale();
    float     w    = ItemWidth(item) * size, h = ItemHeight(item) * size;
    return (Rectangle){ r.x + (r.width - w) / 2, r.y + (r.height - h) / 2, w, h };
}

void DrawSlot(int slot)
{
    static const char *NAMES[SLOT_COUNT] = { "PRIMARY", "SECONDARY", "MELEE" };
    int       index = SlotIndex(slot);
    BagItem  *it    = GetBagItem(index);
    Rectangle r     = SlotRect(slot);
    float     size  = SLOT_CELL * Scale(), y = SLOT_Y + (slot - 1) * SLOT_NEXT;
    bool      held  = InHerHand(index);

    Rectangle from = { 0, 0, strap.width, strap.height };
    Rectangle to   = { r.x - STRAP_LEFT * size, r.y - STRAP_TOP * size, STRAP_W * size, STRAP_H * size };
    DrawTexturePro(strap, from, to, (Vector2){ 0 }, 0.0f, WHITE);

    DrawLabel(TextFormat("%d  %s", slot, NAMES[slot - 1]), SLOT_X - 8, y - 48, 24, held ? ORANGE : Fade(TEXT_COLOR, 0.8f));
    if (held) DrawLabel("IN HAND", SLOT_X + SLOT_W * SLOT_CELL - 104, y - 46, 20, ORANGE);
    if (it)   DrawPlacedItem(index, r, SlotIconRect(slot, *it), false);
    if (held) DrawRectangleLinesEx(r, 2, ORANGE);
}

// While you carry a weapon, its slot shows that it goes there
void DrawSlotHint()
{
    int slot = ItemSlot(carried.type);
    if (slot == 0) return;

    Color color = GOOD_COLOR;
    DrawRectangleRec(SlotRect(slot), Fade(color, HoveredSlot() == slot ? 0.35f : 0.12f));
    DrawRectangleLinesEx(SlotRect(slot), 3, color);
}

// Green squares where it can go, red where it can't, yellow when it swaps or combines
void DrawCarried()
{
    DrawSlotHint();
    BagItem  spot  = LandingSpot();
    int      under = -1, count = ItemsUnder(spot, &under);

    if (InsideBag(spot) && HoveredSlot() == 0) {
        Color color = count == 0 ? GOOD_COLOR : count == 1 ? WARN_COLOR : BAD_COLOR;
        Rectangle r = SquareRect(spot.x, spot.y, ItemWidth(spot), ItemHeight(spot));
        DrawRectangleRec(r, Fade(color, 0.35f));
        DrawRectangleLinesEx(r, 3, color);
    }

    Vector2 m = MouseSquare();
    DrawItemIn(carried, SquareRect(m.x - grab.x, m.y - grab.y, ItemWidth(carried), ItemHeight(carried)), 0.92f);
}

void DrawMenu()
{
    float s = Scale();
    for (int i = 0; i < menuCount; i++) {
        Rectangle r  = MenuRow(i);
        bool      on = CheckCollisionPointRec(GetMousePosition(), r);
        DrawRectangleRec(r, on ? (Color){ 74, 24, 20, 255 } : (Color){ 20, 21, 20, 255 });
        DrawRectangleLinesEx(r, 1, Fade(TEXT_COLOR, 0.4f));
        DrawTextEx(GetFontDefault(), ActionName(menuActions[i], menuItem), (Vector2){ r.x + 16 * s, r.y + 11 * s }, 24 * s, 2.4f * s, TEXT_COLOR);
    }
}

// Her health in one word, like a doctor would say it
void DrawCondition(float y)
{
    float health = GetHealth();
    const char *word  = health > 66.0f ? "FINE" : health > 33.0f ? "HURT" : "DANGER";
    Color       color = health > 66.0f ? GOOD_COLOR : health > 33.0f ? WARN_COLOR : BAD_COLOR;

    DrawLabel("CONDITION", PANEL_X, y, 24, Fade(TEXT_COLOR, 0.7f));
    DrawLabel(word, PANEL_X, y + 32, 46, color);

    Vector2 at = ToScreen(PANEL_X, y + 92);
    float   s  = Scale();
    DrawRectangleRec((Rectangle){ at.x, at.y, 380 * s, 16 * s }, Fade(BLACK, 0.7f));
    DrawRectangleRec((Rectangle){ at.x, at.y, 380 * s * Clamp(health / 100.0f, 0.0f, 1.0f), 16 * s }, color);
}

void DrawItemText()
{
    int type = carrying ? carried.type : shown >= 0 ? GetBagItem(shown)->type : -1;
    if (type < 0) {
        DrawWrapped("Point at something to look at it.", PANEL_X, PANEL_Y, PANEL_W, 24, Fade(TEXT_COLOR, 0.6f));
        return;
    }

    const ItemInfo *info = GetItemInfo(type);
    DrawLabel(info->name, PANEL_X, PANEL_Y, 42, TEXT_COLOR);
    float y = DrawWrapped(info->text, PANEL_X, PANEL_Y + 64, PANEL_W, 26, Fade(TEXT_COLOR, 0.85f)) + 12;
    if (info->heal > 0)  DrawLabel(TextFormat("+%d health", (int)info->heal), PANEL_X, y, 26, GOOD_COLOR);
    if (info->stack > 1) DrawLabel(TextFormat("%d in the bag", CountInBag(type) + (carrying ? carried.count : 0)), PANEL_X, y, 26, WARN_COLOR);
}

void DrawHints()
{
    const char *text = "Left click - Move      Right click - Menu      TAB - Close";
    if (carrying)            text = "Left click - Put down      R or right click - Turn      TAB - Close";
    else if (combining >= 0) text = "Combine with what?      Right click - Cancel";
    else if (HoveredSlot() > 0) text = "Left click - Take it out or put it away      Right click - Menu      TAB - Close";
    DrawLabel(text, SLOT_X - 8, 985, 24, Fade(TEXT_COLOR, 0.75f));
}

void DrawInventoryTitle()
{
    DrawLabel("INVENTORY", SLOT_X - 8 + 4, 84 + 4, 76, TEXT_SHADOW);
    DrawLabel("INVENTORY", SLOT_X - 8, 84, 76, TEXT_COLOR);
}

void DrawInventory()
{
    if (!open) return;

    DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), Fade(BLACK, 0.78f * Clamp(openTime / OPEN_TIME, 0.0f, 1.0f)));
    DrawBag();
    DrawBagItems();
    for (int s = 1; s <= SLOT_COUNT; s++) DrawSlot(s);
    DrawInventoryTitle();
    DrawItemText();
    DrawCondition(BAG_Y + 4.6f * CELL);
    DrawHints();
    if (noteTimer > 0.0f) DrawWrapped(note, PANEL_X, BAG_Y + 3.6f * CELL, PANEL_W, 28, Fade(noteColor, Clamp(noteTimer * 2.0f, 0.0f, 1.0f)));
    if (carrying)      DrawCarried();
    if (menuItem >= 0) DrawMenu();
}