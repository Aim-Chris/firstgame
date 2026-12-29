#include <raylib.h>
#include <raymath.h>
#include <world/world.h>
#include <items/item.h>
#include <viewmodel/viewmodel.h>

#define MAX_ITEM_TYPES   16
#define MAX_WORLD_ITEMS  32
#define MAX_SLOTS         5      // number keys 1 to 5
#define PICKUP_RANGE      2.5f   // how close you have to be to pick something up
#define MESSAGE_TIME      2.0f   // how long "Picked up ..." stays on screen

typedef struct {
    const char *name;
    Model       model;
    float       scale;
    float       restHeight;     // half the item's height while lying on its side
    float       lift;           // extra height on the ground, set with SetItemLift
    int         slot;           // number key, set with SetItemSlot
} ItemType;

typedef struct {
    int     type;
    Vector3 pos;      // on the ground: x, z, and the height of the surface
    float   yaw;      // which way it points, in degrees
    bool    active;   // false once picked up
} WorldItem;

static ItemType  types[MAX_ITEM_TYPES];
static int       typeCount;
static bool      owned[MAX_ITEM_TYPES];

static WorldItem items[MAX_WORLD_ITEMS];
static int       itemCount;

// Inventory: slots 1 to MAX_SLOTS (index 0 is unused)
static bool slotFull[MAX_SLOTS + 1];
static int  slotItem[MAX_SLOTS + 1];
static int  selectedSlot;   // 0 = hands empty
static int  lastHeld = -1;  // what was in your hand last frame, to spot a new equip

static int         nearest = -1;   // index of the item you can pick up right now
static float       messageTimer;
static const char *messageName;
static int         messageSlot;

// ---------- Registering and spawning ----------

// Loads a model and returns its id. Call after InitFog, since this applies the fog shader.
int RegisterItem(const char *name, const char *path, float size)
{
    if (typeCount >= MAX_ITEM_TYPES) return -1;

    ItemType *t = &types[typeCount];
    t->model = LoadModel(path);
    if (t->model.meshCount == 0) {
        TraceLog(LOG_WARNING, "Could not load model: %s", path);
        return -1;
    }

    BoundingBox b = GetModelBoundingBox(t->model);
    float sizeX = b.max.x - b.min.x;
    float sizeY = b.max.y - b.min.y;
    float sizeZ = b.max.z - b.min.z;
    float biggest = fmaxf(sizeX, fmaxf(sizeY, sizeZ));

    t->name  = name;
    t->scale = size / biggest;
    t->slot  = 1;

    // Lay it on its side: roll it 90 degrees around its longest horizontal axis.
    // After the roll, its old front-to-back thickness is what points up.
    bool lengthAlongX = (sizeX >= sizeZ);
    Vector3 rollAxis  = lengthAlongX ? (Vector3){ 1, 0, 0 } : (Vector3){ 0, 0, 1 };
    float thickness   = lengthAlongX ? sizeZ : sizeX;

    Matrix center = MatrixTranslate(-(b.min.x + b.max.x) / 2,
                                    -(b.min.y + b.max.y) / 2,
                                    -(b.min.z + b.max.z) / 2);
    t->model.transform = MatrixMultiply(center, MatrixRotate(rollAxis, 90.0f * DEG2RAD));
    t->restHeight = thickness * t->scale / 2;

    ApplyFog(&t->model);
    return typeCount++;
}

void SetItemLift(int id, float lift)
{
    if (id >= 0 && id < typeCount) types[id].lift = lift;
}

void SetItemSlot(int id, int slot)
{
    if (id < 0 || id >= typeCount) return;
    if (slot < 1) slot = 1;
    if (slot > MAX_SLOTS) slot = MAX_SLOTS;
    types[id].slot = slot;
}

void SpawnItem(int id, float x, float z, float yaw)
{
    if (id < 0 || id >= typeCount || itemCount >= MAX_WORLD_ITEMS) return;

    float groundY = 0.0f;   // sidewalk height, the item's lift is added when it's drawn
    items[itemCount++] = (WorldItem){ id, (Vector3){ x, groundY, z }, yaw, true };
}

// ---------- Picking up and selecting ----------

static void PickUp(int index)
{
    WorldItem *it = &items[index];
    int slot = types[it->type].slot;

    it->active = false;
    owned[it->type] = true;
    slotFull[slot]  = true;
    slotItem[slot]  = it->type;

    messageName  = types[it->type].name;
    messageSlot  = slot;
    messageTimer = MESSAGE_TIME;
}

// The closest item within pickup range, or -1
static int FindNearest(Vector3 playerPos)
{
    int   found = -1;
    float best  = PICKUP_RANGE;

    for (int i = 0; i < itemCount; i++) {
        if (!items[i].active) continue;

        float dx = items[i].pos.x - playerPos.x;
        float dz = items[i].pos.z - playerPos.z;
        float d  = sqrtf(dx * dx + dz * dz);
        if (d < best) { best = d; found = i; }
    }
    return found;
}

// Number keys 1 to 5 pick a slot. Pressing the selected slot again puts the gun away.
static void UpdateSlotKeys(void)
{
    for (int s = 1; s <= MAX_SLOTS; s++) {
        if (IsKeyPressed(KEY_ONE + s - 1) && slotFull[s])
            selectedSlot = (selectedSlot == s) ? 0 : s;
    }
}

bool HasItem(int id)
{
    return id >= 0 && id < typeCount && owned[id];
}

int HeldItem(void)
{
    return (selectedSlot > 0 && slotFull[selectedSlot]) ? slotItem[selectedSlot] : -1;
}

void UpdateItems(Vector3 playerPos, float dt)
{
    if (messageTimer > 0.0f) messageTimer -= dt;

    nearest = FindNearest(playerPos);
    if (nearest >= 0 && IsKeyPressed(KEY_E) && !slotFull[types[items[nearest].type].slot]) {
        PickUp(nearest);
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
void DrawItems(void)
{
    for (int i = 0; i < itemCount; i++) {
        if (!items[i].active) continue;

        const ItemType *t = &types[items[i].type];
        Vector3 pos = { items[i].pos.x,
                        items[i].pos.y + t->restHeight + t->lift,   // rests on the surface
                        items[i].pos.z };

        DrawModelEx(t->model, pos, (Vector3){ 0, 1, 0 }, items[i].yaw,
                    (Vector3){ t->scale, t->scale, t->scale }, WHITE);
    }
}

static RenderTexture2D gunTarget;

// Same size as the screen, rebuilt when the window size changes (F11)
static void EnsureGunTarget(void)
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
void DrawHeldItem(void)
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
void DrawWeaponHud(void)
{
    const int w = 230, h = 40, gap = 6, margin = 30, bottomMargin = 80;

    int rows = 0;
    for (int s = 1; s <= MAX_SLOTS; s++) if (slotFull[s]) rows++;
    if (rows == 0) return;

    int x = GetScreenWidth() - w - margin;
    int y = GetScreenHeight() - bottomMargin - rows * (h + gap) + gap;

    for (int s = 1; s <= MAX_SLOTS; s++) {
        if (!slotFull[s]) continue;

        bool selected = (s == selectedSlot);
        Color text = selected ? ORANGE : Fade(WHITE, 0.8f);

        DrawRectangle(x, y, w, h, Fade(BLACK, selected ? 0.75f : 0.45f));
        DrawRectangleLinesEx((Rectangle){ x, y, w, h }, selected ? 3 : 1,
                             selected ? ORANGE : Fade(WHITE, 0.35f));
        DrawText(TextFormat("%d", s), x + 12, y + 10, 20, text);
        DrawText(types[slotItem[s]].name, x + 46, y + 10, 20, text);

        y += h + gap;
    }
}

void DrawItemPrompt(void)
{
    int cx = GetScreenWidth() / 2;
    int cy = GetScreenHeight() * 62 / 100;

    if (nearest >= 0) {
        const ItemType *t = &types[items[nearest].type];
        const char *text = slotFull[t->slot]
            ? TextFormat("Slot %d is full", t->slot)
            : TextFormat("[E] Pick up %s", t->name);
        DrawText(text, cx - MeasureText(text, 24) / 2, cy, 24,
                 slotFull[t->slot] ? GRAY : WHITE);
    }

    if (messageTimer > 0.0f) {
        const char *text = TextFormat("Picked up %s - press %d to equip", messageName, messageSlot);
        float fade = (messageTimer < 0.5f) ? messageTimer / 0.5f : 1.0f;
        DrawText(text, cx - MeasureText(text, 24) / 2, cy + 36, 24, Fade(YELLOW, fade));
    }
}

void UnloadItems(void)
{
    for (int i = 0; i < typeCount; i++)
        UnloadModel(types[i].model);

    UnloadViewmodel();
    if (gunTarget.id != 0) { UnloadRenderTexture(gunTarget); gunTarget.id = 0; }

    typeCount = 0;
    itemCount = 0;
    selectedSlot = 0;
}
// Puts every item back on the ground and empties the player's hands, for a new game
void ResetItems()
{
    for (int i = 0; i < itemCount; i++) items[i].active = true;
    for (int t = 0; t < MAX_ITEM_TYPES; t++) owned[t] = false;
    for (int s = 0; s <= MAX_SLOTS; s++) { slotFull[s] = false; slotItem[s] = 0; }

    selectedSlot = 0;
    lastHeld     = -1;
    nearest      = -1;
    messageTimer = 0.0f;
}