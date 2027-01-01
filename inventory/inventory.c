#include <raylib.h>
#include <raymath.h>
#include <items/item.h>
#include <player/health.h>
#include <viewmodel/viewmodel.h>
#include <inventory/case.h>
#include <inventory/inventory.h>

// All sizes are for a 1920 x 1080 window and scale with it
#define SCREEN_W      1920.0f
#define SCREEN_H      1080.0f
#define CELL          84.0f       // one square
#define CASE_X        170.0f      // the first square
#define CASE_Y        330.0f
#define PANEL_X       1115.0f     // the text on the right
#define PANEL_Y       330.0f
#define PANEL_W       640.0f
#define MENU_W        220.0f
#define MENU_ROW      46.0f

// How the picture of the case lies around the squares, in squares
#define PICTURE_LEFT  0.8f
#define PICTURE_TOP   2.0f
#define PICTURE_W     11.6f
#define PICTURE_H     9.0f

#define TEXT_COLOR    (Color){ 205, 207, 202, 255 }   // same as TITLE_COLOR in menu.c
#define TEXT_SHADOW   (Color){ 90, 12, 12, 255 }
#define GOOD_COLOR    (Color){ 96, 170, 92, 255 }
#define BAD_COLOR     (Color){ 190, 50, 40, 255 }
#define WARN_COLOR    (Color){ 206, 160, 60, 255 }
#define NOTE_TIME     2.5f
#define OPEN_TIME     0.18f

typedef enum { DO_HOLD, DO_USE, DO_COMBINE, DO_DROP } Action;
#define MAX_ACTIONS 4

typedef enum { SOUND_OPEN, SOUND_CLOSE, SOUND_TAKE, SOUND_PUT, SOUND_USE, SOUND_NO, SOUND_COUNT } CaseSound;
static const char *SOUND_PATHS[SOUND_COUNT] = {
    "assets/sounds/case_open.wav", "assets/sounds/case_close.wav", "assets/sounds/case_take.wav",
    "assets/sounds/case_put.wav",  "assets/sounds/case_use.wav",   "assets/sounds/case_no.wav",
};

static bool      open;
static float     openTime;
static Texture2D picture;
static Sound     sounds[SOUND_COUNT];

static bool      carrying;        // an item hangs on the mouse
static bool      dragging;        // and the button that took it is still down
static CaseItem  carried;         // x and y are where it came from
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
    picture = LoadTexture("assets/inventory/case.png");
    SetTextureFilter(picture, TEXTURE_FILTER_BILINEAR);
    if (!IsAudioDeviceReady()) return;
    for (int i = 0; i < SOUND_COUNT; i++) sounds[i] = LoadSound(SOUND_PATHS[i]);
}

void UnloadInventory()
{
    UnloadTexture(picture);
    for (int i = 0; i < SOUND_COUNT; i++) {
        if (IsSoundValid(sounds[i])) UnloadSound(sounds[i]);
        sounds[i] = (Sound){ 0 };
    }
    open = false;
}

// ---------- Small helpers ----------

void Play(CaseSound sound)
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
    Vector2 zero = ToScreen(CASE_X, CASE_Y), mouse = GetMousePosition();
    float   size = CELL * Scale();
    return (Vector2){ (mouse.x - zero.x) / size, (mouse.y - zero.y) / size };
}

Rectangle SquareRect(float x, float y, int width, int height)
{
    Vector2 at   = ToScreen(CASE_X + x * CELL, CASE_Y + y * CELL);
    float   size = CELL * Scale();
    return (Rectangle){ at.x, at.y, width * size, height * size };
}

int HoveredItem()
{
    Vector2 m = MouseSquare();
    return CaseItemAt((int)floorf(m.x), (int)floorf(m.y));
}

// ---------- Carrying ----------

// Where the carried item would land. Close to the edge it snaps to the inside.
CaseItem LandingSpot()
{
    Vector2  m    = MouseSquare();
    CaseItem spot = carried;
    float x = m.x - grab.x, y = m.y - grab.y;
    float right = CASE_WIDTH - ItemWidth(carried), bottom = CASE_HEIGHT - ItemHeight(carried);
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
    CaseItem *under = GetCaseItem(index);

    if (MixResult(under->type, carried.type) >= 0) {
        int result = MixResult(under->type, carried.type);
        if (!MixInCase(index, &carried)) { Refuse("No room for that."); return true; }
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

void PutDown()
{
    CaseItem spot = LandingSpot();
    int under = -1;
    int count = ItemsUnder(spot, &under);

    if (!InsideCase(spot) || count > 1) { Play(SOUND_NO); return; }
    if (count == 1) {
        if (DropOnto(under)) return;

        // One thing in the way: they swap places
        CaseItem other = TakeOut(under);
        PutInCase(spot);
        carried = other;
        grab    = (Vector2){ ItemWidth(other) / 2.0f, ItemHeight(other) / 2.0f };
        Play(SOUND_PUT);
        return;
    }
    PutInCase(spot);
    carrying = false;
    Play(SOUND_PUT);
}

// Closing the case with something on the mouse: back to where it was, or anywhere, or on the ground
void StopCarrying(Player *p)
{
    if (!carrying) return;
    carrying = false;
    if (PutInCase(carried) >= 0) return;
    if (FindRoom(&carried) && PutInCase(carried) >= 0) return;

    Vector3 feet = { p->camera.position.x, p->feetY, p->camera.position.z };
    DropItem(carried.type, carried.count, feet, p->yaw);
}

// ---------- The right click menu ----------

const char *ActionName(Action action, int type)
{
    switch (action) {
    case DO_HOLD:    return HeldItem() == type ? "Put away" : "Equip";
    case DO_USE:     return "Use";
    case DO_COMBINE: return "Combine";
    default:         return "Drop";
    }
}

void OpenMenu(int index)
{
    int type = GetCaseItem(index)->type;
    const ItemInfo *info = GetItemInfo(type);

    menuItem  = index;
    menuPos   = GetMousePosition();
    menuCount = 0;
    if (info->slot > 0)   menuActions[menuCount++] = DO_HOLD;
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

void UseItem(int index)
{
    CaseItem *it = GetCaseItem(index);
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
    CaseItem item = TakeOut(index);
    Vector3  feet = { p->camera.position.x, p->feetY, p->camera.position.z };
    if (!DropItem(item.type, item.count, feet, p->yaw)) {
        PutInCase(item);
        Refuse("You can't drop it here.");
        return;
    }
    ShowNote(TextFormat("Dropped %s.", GetItemInfo(item.type)->name), TEXT_COLOR);
    Play(SOUND_PUT);
}

void DoAction(Action action, int index, Player *p)
{
    switch (action) {
    case DO_HOLD:    HoldItem(GetCaseItem(index)->type); Play(SOUND_PUT); break;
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
    if (MixResult(GetCaseItem(first)->type, GetCaseItem(other)->type) < 0) { Refuse("Those don't go together."); return; }

    carried  = TakeOut(first);
    carrying = true;
    DropOnto(other);
    if (carrying) { carrying = false; PutInCase(carried); }      // it didn't fit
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
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT))  Lift(hover, mouse);
    else if (IsMouseButtonPressed(MOUSE_BUTTON_RIGHT)) OpenMenu(hover);
}

void UpdateInventory(Player *p, float dt)
{
    openTime  += dt;
    noteTimer -= dt;

    if (menuItem >= 0)       UpdateMenu(p);
    else if (combining >= 0) UpdateCombine();
    else                     UpdateSquares();

    if (!GetCaseItem(shown)) shown = -1;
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

void DrawCase()
{
    Vector2 at   = ToScreen(CASE_X - PICTURE_LEFT * CELL, CASE_Y - PICTURE_TOP * CELL);
    float   size = CELL * Scale();
    Rectangle from = { 0, 0, picture.width, picture.height };
    Rectangle to   = { at.x, at.y, PICTURE_W * size, PICTURE_H * size };
    DrawTexturePro(picture, from, to, (Vector2){ 0 }, 0.0f, WHITE);

    for (int y = 0; y < CASE_HEIGHT; y++)
        for (int x = 0; x < CASE_WIDTH; x++) {
            DrawRectangleRec(SquareRect(x, y, 1, 1), Fade(BLACK, 0.12f));
            DrawRectangleLinesEx(SquareRect(x, y, 1, 1), 1.0f, Fade((Color){ 190, 195, 185, 255 }, 0.20f));
        }
}

// The picture of an item, turned on its side when it has to be
void DrawIcon(CaseItem item, Rectangle to, float alpha)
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

void DrawItemIn(CaseItem item, Rectangle r, float alpha)
{
    DrawIcon(item, r, alpha);
    if (GetItemInfo(item.type)->stack > 1) DrawCorner(TextFormat("%d", item.count), r, true, TEXT_COLOR);
    if (item.type == pistolId)             DrawCorner(TextFormat("%d", ClipAmmo()), r, true, TEXT_COLOR);
    if (item.type == HeldItem())           DrawCorner("E", r, false, ORANGE);
}

void DrawCaseItems()
{
    for (int i = 0; i < CASE_MAX; i++) {
        CaseItem *it = GetCaseItem(i);
        if (!it) continue;

        Rectangle r     = SquareRect(it->x, it->y, ItemWidth(*it), ItemHeight(*it));
        bool      hover = !carrying && menuItem < 0 && i == HoveredItem();
        bool      fits  = combining >= 0 && i != combining && MixResult(it->type, GetCaseItem(combining)->type) >= 0;
        bool      dark  = combining >= 0 && i != combining && !fits;

        DrawRectangleRec(r, Fade((Color){ 120, 128, 118, 255 }, hover ? 0.42f : 0.22f));
        DrawItemIn(*it, r, dark ? 0.35f : 1.0f);
        Color edge = (fits || i == combining) ? GOOD_COLOR : Fade(TEXT_COLOR, hover || i == menuItem ? 0.9f : 0.35f);
        DrawRectangleLinesEx(r, hover || fits || i == combining || i == menuItem ? 3 : 1, edge);
    }
}

// Green squares where it can go, red where it can't, yellow when it swaps or combines
void DrawCarried()
{
    CaseItem spot  = LandingSpot();
    int      under = -1, count = ItemsUnder(spot, &under);

    if (InsideCase(spot)) {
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
    int type = GetCaseItem(menuItem)->type;
    for (int i = 0; i < menuCount; i++) {
        Rectangle r  = MenuRow(i);
        bool      on = CheckCollisionPointRec(GetMousePosition(), r);
        DrawRectangleRec(r, on ? (Color){ 74, 24, 20, 255 } : (Color){ 20, 21, 20, 255 });
        DrawRectangleLinesEx(r, 1, Fade(TEXT_COLOR, 0.4f));
        DrawTextEx(GetFontDefault(), ActionName(menuActions[i], type), (Vector2){ r.x + 16 * s, r.y + 11 * s }, 24 * s, 2.4f * s, TEXT_COLOR);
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
    int type = carrying ? carried.type : shown >= 0 ? GetCaseItem(shown)->type : -1;
    if (type < 0) {
        DrawLabel(CountInCase(pistolId) || CountInCase(pistolAmmoId) ? "Point at something to read about it." : "It's empty.",
                  PANEL_X, PANEL_Y, 26, Fade(TEXT_COLOR, 0.6f));
        return;
    }

    const ItemInfo *info = GetItemInfo(type);
    DrawLabel(info->name, PANEL_X, PANEL_Y, 48, TEXT_COLOR);
    float y = DrawWrapped(info->text, PANEL_X, PANEL_Y + 70, PANEL_W, 28, Fade(TEXT_COLOR, 0.85f)) + 12;
    if (info->heal > 0)  DrawLabel(TextFormat("+%d health", (int)info->heal), PANEL_X, y, 26, GOOD_COLOR);
    if (info->stack > 1) DrawLabel(TextFormat("%d in the case", CountInCase(type) + (carrying ? carried.count : 0)), PANEL_X, y, 26, WARN_COLOR);
}

void DrawHints()
{
    const char *text = "Left click - Move      Right click - Menu      TAB - Close";
    if (carrying)            text = "Left click - Put down      R or right click - Turn      TAB - Close";
    else if (combining >= 0) text = "Combine with what?      Right click - Cancel";
    DrawLabel(text, CASE_X - 10, CASE_Y + (CASE_HEIGHT + 1.15f) * CELL, 24, Fade(TEXT_COLOR, 0.75f));
}

void DrawInventoryTitle()
{
    DrawLabel("INVENTORY", PANEL_X + 4, 190 + 4, 84, TEXT_SHADOW);
    DrawLabel("INVENTORY", PANEL_X, 190, 84, TEXT_COLOR);
}

void DrawInventory()
{
    if (!open) return;

    DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), Fade(BLACK, 0.78f * Clamp(openTime / OPEN_TIME, 0.0f, 1.0f)));
    DrawCase();
    DrawCaseItems();
    DrawInventoryTitle();
    DrawItemText();
    DrawCondition(CASE_Y + 4.0f * CELL);
    DrawHints();
    if (noteTimer > 0.0f) DrawLabel(note, PANEL_X, CASE_Y + 3.2f * CELL, 30, Fade(noteColor, Clamp(noteTimer * 2.0f, 0.0f, 1.0f)));
    if (carrying)      DrawCarried();
    if (menuItem >= 0) DrawMenu();
}
