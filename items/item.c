#include <stddef.h>
#include <raylib.h>
#include <raymath.h>
#include <rlgl.h>
#include <world/world.h>
#include <items/item.h>
#include <inventory/case.h>
#include <viewmodel/viewmodel.h>

#define MAX_ITEM_TYPES   16
#define MAX_WORLD_ITEMS  96
#define MAX_SLOTS         5      // number keys 1 to 5
#define PICKUP_RANGE      2.5f   // how close you have to be to pick something up
#define PICKUP_HEIGHT     3.5f   // and how far above or below it
#define MESSAGE_TIME      2.5f   // how long "Picked up ..." stays on screen
#define DROP_DISTANCE     1.3f   // dropped things land this far in front of her

#define GLINT_RANGE       22.0f  // you see the glint from here
#define GLINT_TIME        2.2f   // seconds between two glints
#define GLINT_SIZE        0.55f

typedef struct {
    ItemInfo info;
    Model    model;
    Matrix   standing;       // in the middle, the way it was modeled
    Vector3  size;           // of the model
    float    scale;
    float    restHeight;     // half its height on the ground
    float    lift;           // extra height on the ground, set with SetItemLift
} ItemType;

typedef struct {
    int     type;
    int     count;
    int     startCount;      // for the next game
    Vector3 pos;             // on the ground: x, z, and the height of the surface
    float   yaw;             // which way it points, in degrees
    bool    active;          // false once picked up
} WorldItem;

static ItemType  types[MAX_ITEM_TYPES];
static int       typeCount;

static WorldItem items[MAX_WORLD_ITEMS];
static int       itemCount;
static int       startItems;     // the first ones belong to the world, the ones after that were dropped

static int   selectedSlot;       // 0 = hands empty
static int   lastHeld = -1;      // what was in your hand last frame, to spot a new equip

static int   nearest = -1;       // index of the item you can pick up right now
static float messageTimer;
static char  message[96];
static Color messageColor;

static Texture2D glint;

// ---------- Registering ----------

bool ItemExists(int id)
{
    return id >= 0 && id < typeCount;
}

// Loads a model and returns its id. Call after InitFog, since this applies the fog shader.
int RegisterItem(const char *name, const char *path, float size)
{
    if (typeCount >= MAX_ITEM_TYPES) return -1;

    ItemType *t = &types[typeCount];
    *t = (ItemType){ 0 };
    t->model = LoadModel(path);
    if (t->model.meshCount == 0) {
        TraceLog(LOG_WARNING, "Could not load model: %s", path);
        return -1;
    }

    BoundingBox b = GetModelBoundingBox(t->model);
    t->size  = Vector3Subtract(b.max, b.min);
    t->scale = size / fmaxf(t->size.x, fmaxf(t->size.y, t->size.z));
    t->restHeight = t->size.y * t->scale / 2;
    t->standing   = MatrixTranslate(-(b.min.x + b.max.x) / 2, -(b.min.y + b.max.y) / 2, -(b.min.z + b.max.z) / 2);
    t->model.transform = t->standing;

    t->info = (ItemInfo){ .name = name, .text = "", .width = 1, .height = 1, .stack = 1 };
    ApplyFog(&t->model);
    return typeCount++;
}

// Rolls it 90 degrees around its longest horizontal side, so its thickness is what points up
void LayItemDown(int id)
{
    if (!ItemExists(id)) return;

    ItemType *t = &types[id];
    bool    alongX = (t->size.x >= t->size.z);
    Vector3 axis   = alongX ? (Vector3){ 1, 0, 0 } : (Vector3){ 0, 0, 1 };
    t->model.transform = MatrixMultiply(t->standing, MatrixRotate(axis, 90.0f * DEG2RAD));
    t->restHeight = (alongX ? t->size.z : t->size.x) * t->scale / 2;
}

void SetItemCase(int id, int width, int height, const char *iconPath, const char *text)
{
    if (!ItemExists(id)) return;

    ItemInfo *info = &types[id].info;
    info->width  = width;
    info->height = height;
    info->text   = text;
    info->icon   = LoadTexture(iconPath);
    SetTextureFilter(info->icon, TEXTURE_FILTER_BILINEAR);
}

void SetItemStack(int id, int stack)
{
    if (ItemExists(id)) types[id].info.stack = stack;
}

void SetItemHeal(int id, float heal)
{
    if (ItemExists(id)) types[id].info.heal = heal;
}

void SetItemSlot(int id, int slot)
{
    if (ItemExists(id)) types[id].info.slot = (int)Clamp(slot, 0, MAX_SLOTS);
}

void SetItemLift(int id, float lift)
{
    if (ItemExists(id)) types[id].lift = lift;
}

const ItemInfo *GetItemInfo(int id)
{
    return ItemExists(id) ? &types[id].info : NULL;
}

// ---------- On the ground ----------

WorldItem OnGround(int id, int count, Vector3 pos, float yaw)
{
    return (WorldItem){ .type = id, .count = count, .startCount = count, .pos = pos, .yaw = yaw, .active = true };
}

// Call after the buildings are loaded, so it lands on top of the ground that is there
void SpawnItem(int id, int count, float x, float z, float yaw)
{
    if (!ItemExists(id) || itemCount >= MAX_WORLD_ITEMS) return;

    items[itemCount++] = OnGround(id, count, (Vector3){ x, GroundAt(x, z, 2.0f), z }, yaw);
    startItems = itemCount;
}

// The place of a dropped item that was picked up again, or a new one. -1 when everything is full.
int FreeWorldItem()
{
    for (int i = startItems; i < itemCount; i++)
        if (!items[i].active) return i;
    return itemCount < MAX_WORLD_ITEMS ? itemCount++ : -1;
}

// yaw is where she looks, in radians. It lands in front of her, or at her feet when there is a wall.
bool DropItem(int id, int count, Vector3 feet, float yaw)
{
    int i = ItemExists(id) ? FreeWorldItem() : -1;
    if (i < 0) return false;

    Vector3 pos = feet;
    MoveBody(&pos, sinf(yaw) * DROP_DISTANCE, cosf(yaw) * DROP_DISTANCE, 0.2f, 0.4f, false);
    pos.y = GroundAt(pos.x, pos.z, feet.y + 0.6f);
    items[i] = OnGround(id, count, pos, yaw * RAD2DEG + 90.0f);
    return true;
}

// Puts every item back where it was and empties the case, for a new game
void ResetItems()
{
    itemCount = startItems;
    for (int i = 0; i < itemCount; i++) {
        items[i].active = true;
        items[i].count  = items[i].startCount;
    }
    ClearCase();

    selectedSlot = 0;
    lastHeld     = -1;
    nearest      = -1;
    messageTimer = 0.0f;
}

// ---------- Picking up ----------

void ShowItemMessage(const char *text, Color color)
{
    TextCopy(message, text);
    messageColor = color;
    messageTimer = MESSAGE_TIME;
}

// "Pistol Ammo x10", or just the name when there is one of it
const char *CountedName(const ItemInfo *info, int count)
{
    return count > 1 ? TextFormat("%s x%d", info->name, count) : info->name;
}

void PickUp(WorldItem *it)
{
    const ItemInfo *info = &types[it->type].info;
    int left  = AddToCase(it->type, it->count);
    int taken = it->count - left;
    it->count  = left;
    it->active = left > 0;

    if (taken == 0)          ShowItemMessage(TextFormat("No room for %s. Press TAB and make some space.", info->name), (Color){ 220, 90, 70, 255 });
    else if (info->slot > 0) ShowItemMessage(TextFormat("Picked up %s - press %d to equip", info->name, info->slot), YELLOW);
    else                     ShowItemMessage(TextFormat("Picked up %s", CountedName(info, taken)), YELLOW);
}

// The closest item within pickup range, or -1
int FindNearest(Vector3 playerPos)
{
    int   found = -1;
    float best  = PICKUP_RANGE;

    for (int i = 0; i < itemCount; i++) {
        if (!items[i].active || fabsf(playerPos.y - items[i].pos.y) > PICKUP_HEIGHT) continue;

        float d = Vector2Distance((Vector2){ items[i].pos.x, items[i].pos.z }, (Vector2){ playerPos.x, playerPos.z });
        if (d < best) { best = d; found = i; }
    }
    return found;
}

// ---------- In her hands ----------

bool HasItem(int id)
{
    return CountInCase(id) > 0;
}

// What a number key takes out, or -1
int SlotItem(int slot)
{
    for (int id = 0; id < typeCount; id++)
        if (slot > 0 && types[id].info.slot == slot && HasItem(id)) return id;
    return -1;
}

int HeldItem()
{
    return SlotItem(selectedSlot);
}

void HoldItem(int id)
{
    int slot = ItemExists(id) ? types[id].info.slot : 0;
    selectedSlot = (selectedSlot == slot) ? 0 : slot;
}

// Number keys 1 to 5 pick a slot. Pressing the selected slot again puts the gun away.
void UpdateSlotKeys()
{
    for (int s = 1; s <= MAX_SLOTS; s++)
        if (IsKeyPressed(KEY_ONE + s - 1) && SlotItem(s) >= 0) HoldItem(SlotItem(s));

    if (SlotItem(selectedSlot) < 0) selectedSlot = 0;     // she dropped it
}

void UpdateItems(Vector3 playerPos, float dt)
{
    if (messageTimer > 0.0f) messageTimer -= dt;

    nearest = FindNearest(playerPos);
    if (nearest >= 0 && IsKeyPressed(KEY_E)) {
        PickUp(&items[nearest]);
        nearest = -1;
    }

    UpdateSlotKeys();

    // Play the draw animation when a gun comes out, then let it run
    int held = HeldItem();
    if (held >= 0 && held != lastHeld) ViewmodelEquip();
    lastHeld = held;
    if (held >= 0) UpdateViewmodel(dt);
}

// ---------- Drawing ----------

// Items lying on the ground
void DrawItems()
{
    for (int i = 0; i < itemCount; i++) {
        if (!items[i].active) continue;

        const ItemType *t = &types[items[i].type];
        Vector3 pos = items[i].pos;
        pos.y += t->restHeight + t->lift;       // rests on the surface
        DrawModelEx(t->model, pos, (Vector3){ 0, 1, 0 }, items[i].yaw, (Vector3){ t->scale, t->scale, t->scale }, WHITE);
    }
}

// A star with four thin points
Texture2D MakeGlintTexture()
{
    const int size = 32;
    Image img = GenImageColor(size, size, BLANK);
    for (int y = 0; y < size; y++) {
        for (int x = 0; x < size; x++) {
            float dx = fabsf((x + 0.5f) / size * 2 - 1), dy = fabsf((y + 0.5f) / size * 2 - 1);
            float star = Clamp(1.0f - (sqrtf(dx) + sqrtf(dy)), 0.0f, 1.0f);
            ImageDrawPixel(&img, x, y, Fade(WHITE, Clamp(star * 2.2f, 0.0f, 1.0f)));
        }
    }
    Texture2D texture = LoadTextureFromImage(img);
    UnloadImage(img);
    return texture;
}

void DrawItemGlints(Camera3D camera)
{
    if (glint.id == 0) glint = MakeGlintTexture();

    BeginBlendMode(BLEND_ADDITIVE);
    rlDisableDepthMask();
    for (int i = 0; i < itemCount; i++) {
        if (!items[i].active) continue;

        Vector3 pos  = items[i].pos;
        float   away = Vector3Distance(pos, camera.position);
        float   time = fmodf((float)GetTime() + i * 0.7f, GLINT_TIME) / 0.6f;      // each one at its own moment
        if (away > GLINT_RANGE || time > 1.0f) continue;

        pos.y += types[items[i].type].restHeight * 2.0f + 0.08f;
        float shine = sinf(time * PI);
        DrawBillboard(camera, glint, pos, GLINT_SIZE * shine, Fade(WHITE, shine * (1.0f - away / GLINT_RANGE)));
    }
    EndBlendMode();
    rlEnableDepthMask();
}

static RenderTexture2D gunTarget;

// Same size as the screen, rebuilt when the window size changes (F11)
void EnsureGunTarget()
{
    int w = GetScreenWidth(), h = GetScreenHeight();
    if (gunTarget.id != 0 && gunTarget.texture.width == w && gunTarget.texture.height == h)
        return;

    if (gunTarget.id != 0) UnloadRenderTexture(gunTarget);
    gunTarget = LoadRenderTexture(w, h);
}

// The animated gun, drawn from a fixed camera into its own texture,
// then laid over the screen, so it never clips into walls.
// Call after EndMode3D.
void DrawHeldItem()
{
    if (HeldItem() < 0 || !ViewmodelReady()) return;

    EnsureGunTarget();

    Camera3D cam = { 0 };
    cam.position   = (Vector3){ 0, 0, 0 };
    cam.target     = (Vector3){ 0, 0, -1 };
    cam.up         = (Vector3){ 0, 1, 0 };
    cam.fovy       = 60.0f;
    cam.projection = CAMERA_PERSPECTIVE;

    BeginTextureMode(gunTarget);
        ClearBackground(BLANK);
        BeginMode3D(cam);
            DrawViewmodel();
        EndMode3D();
    EndTextureMode();

    // Render textures come out upside down, so flip it with a negative height
    DrawTextureRec(gunTarget.texture,
                   (Rectangle){ 0, 0, (float)gunTarget.texture.width,
                                     -(float)gunTarget.texture.height },
                   (Vector2){ 0, 0 }, WHITE);
}

// The slot list in the bottom right corner, stacked upward from the bottom edge
void DrawWeaponHud()
{
    const int w = 230, h = 40, gap = 6, margin = 30, bottomMargin = 80;

    int y = GetScreenHeight() - bottomMargin - h;
    for (int s = MAX_SLOTS; s >= 1; s--) {
        int id = SlotItem(s);
        if (id < 0) continue;

        int   x        = GetScreenWidth() - w - margin;
        bool  selected = (s == selectedSlot);
        Color text     = selected ? ORANGE : Fade(WHITE, 0.8f);

        DrawRectangle(x, y, w, h, Fade(BLACK, selected ? 0.75f : 0.45f));
        DrawRectangleLinesEx((Rectangle){ x, y, w, h }, selected ? 3 : 1, selected ? ORANGE : Fade(WHITE, 0.35f));
        DrawText(TextFormat("%d", s), x + 12, y + 10, 20, text);
        DrawText(types[id].info.name, x + 46, y + 10, 20, text);
        y -= h + gap;
    }
}

void DrawPromptLine(const char *text, int y, Color color)
{
    int x = (GetScreenWidth() - MeasureText(text, 24)) / 2;
    DrawText(text, x + 2, y + 2, 24, Fade(BLACK, color.a / 255.0f * 0.7f));
    DrawText(text, x, y, 24, color);
}

void DrawItemPrompt()
{
    int y = GetScreenHeight() * 62 / 100;

    if (nearest >= 0)
        DrawPromptLine(TextFormat("[E] Pick up %s", CountedName(&types[items[nearest].type].info, items[nearest].count)), y, WHITE);
    if (messageTimer > 0.0f)
        DrawPromptLine(message, y + 36, Fade(messageColor, fminf(1.0f, messageTimer / 0.5f)));
}

void UnloadItems()
{
    for (int i = 0; i < typeCount; i++) {
        UnloadModel(types[i].model);
        if (types[i].info.icon.id != 0) UnloadTexture(types[i].info.icon);
    }

    UnloadViewmodel();
    if (gunTarget.id != 0) { UnloadRenderTexture(gunTarget); gunTarget.id = 0; }
    if (glint.id != 0)     { UnloadTexture(glint); glint.id = 0; }

    typeCount = itemCount = startItems = 0;
    selectedSlot = 0;
}