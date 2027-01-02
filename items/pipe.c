#include <raylib.h>
#include <raymath.h>
#include <items/item.h>
#include <inventory/bag.h>
#include <viewmodel/viewmodel.h>

// The steel pipe: everything about it. Key 3. Every second swing comes from the other side.

// On the ground
#define PIPE_PATH "assets/items/pipe.glb"
#define PIPE_SIZE 1.1f      // length in world units

// In her hands
#define PIPE_VOLUME   0.8f      // 0 to 1
#define PIPE_SCALE    1.0f      // the model is in meters
#define RIGHT_SHOULDER (Vector3){ -0.24f, -0.28f, -0.08f }   // where her arm starts
#define RIGHT_ELBOW    (Vector3){ -1.00f, -0.35f,  0.00f }   // where the elbow points to

#define SWING_TIME    0.68f     // one swing, with the way back
#define HIT_MOMENT    0.40f     // from 0 to 1, when it hits
#define WHOOSH        0.24f     // and when you hear it
#define NEXT_SWING    0.80f     // from here you can already swing again

static const Attack SWING = { .melee = true, .range = 3.2f, .damage = 2, .stagger = 0.55f };

// Her right hand around the pipe
static const Grip PIPE = {
    { -0.029f, 0.000f, -0.094f }, { -0.005f, 0.156f, 0.988f }, { -0.008f, 1.000f, -0.013f },
    { { 0.400f, 1.200f, 0.700f }, { 0.668f, 1.184f, 0.887f }, { 0.568f, 1.239f, 0.892f }, { 0.300f, 0.900f, 0.898f } },
    { 0.167f, -0.063f, 0.110f }
};
// Her left hand isn't needed
static const Vector3 LEFT_AWAY = { 0.10f, -0.50f, -0.25f };

// The swing goes through these one after the other
typedef struct {
    float   moment;     // from 0 to 1
    Vector3 hand;       // where her hand is: x = left, y = up, z = forward
    Vector3 pipe;       // where the pipe points to
    Vector3 knuckles;   // where her knuckles point to. In line with her forearm, or the wrist looks broken
} Key;

#define KEYS 6
#define IDLE_HAND  { -0.18f, -0.26f, 0.50f }, { 0.13f, 0.95f, 0.18f }, { 0.45f, -0.08f, 0.89f }

static const Key SWINGS[2][KEYS] = {
    {   // from the right to the left
        { 0.00f, IDLE_HAND },
        { 0.24f, { -0.27f, -0.08f, 0.32f }, { -0.45f, 0.80f, -0.40f }, { 0.47f, 0.59f, 0.66f } },
        { 0.40f, { -0.04f, -0.13f, 0.47f }, {  0.62f, 0.72f,  0.30f }, { 0.14f, -0.48f, 0.87f } },
        { 0.52f, {  0.10f, -0.20f, 0.41f }, {  0.90f, 0.25f, -0.25f }, { 0.23f, 0.15f, 0.96f } },
        { 0.66f, {  0.12f, -0.25f, 0.38f }, {  0.85f, 0.10f, -0.45f }, { 0.43f, 0.26f, 0.86f } },
        { 1.00f, IDLE_HAND },
    },
    {   // from the top to the bottom
        { 0.00f, IDLE_HAND },
        { 0.26f, { -0.17f,  0.02f, 0.34f }, { -0.05f, 0.65f, -0.75f }, { 0.58f, 0.63f, 0.51f } },
        { 0.40f, { -0.11f, -0.12f, 0.48f }, {  0.16f, 0.88f,  0.44f }, { 0.53f, -0.45f, 0.71f } },
        { 0.52f, { -0.07f, -0.29f, 0.48f }, {  0.25f, 0.62f,  0.74f }, { 0.59f, -0.71f, 0.39f } },
        { 0.64f, { -0.06f, -0.33f, 0.46f }, {  0.28f, 0.58f,  0.76f }, { 0.63f, -0.71f, 0.31f } },
        { 1.00f, IDLE_HAND },
    },
};

static Model pipeModel;
static WeaponSound swingSound, hitSound, wallSound;
static float swingTime = SWING_TIME;
static int   swingKind;

// ---------- Loading ----------

bool LoadPipe()
{
    pipeModel = LoadModel(PIPE_PATH);
    LoadWeaponSound(&swingSound, "assets/sounds/pipe_swing.wav", PIPE_VOLUME);
    LoadWeaponSound(&hitSound,   "assets/sounds/pipe_hit.wav",   PIPE_VOLUME);
    LoadWeaponSound(&wallSound,  "assets/sounds/pipe_wall.wav",  PIPE_VOLUME);
    return pipeModel.meshCount > 0;
}

void UnloadPipe()
{
    UnloadModel(pipeModel);
    UnloadWeaponSound(&swingSound);
    UnloadWeaponSound(&hitSound);
    UnloadWeaponSound(&wallSound);
}

void EquipPipe()
{
    swingTime = SWING_TIME;
}

void PipeLanded(bool alive)
{
    PlayWeaponSound(alive ? &hitSound : &wallSound);
}

// ---------- Swinging ----------

// True in the one frame in which the swing gets to this moment
bool Reached(float moment, float dt)
{
    float at = moment * SWING_TIME;
    return swingTime >= at && swingTime - dt < at;
}

void UpdateSwing(float dt)
{
    bool swinging = swingTime < SWING_TIME;
    swingTime += dt;

    if (swinging && Reached(WHOOSH, dt))     PlayWeaponSound(&swingSound);
    if (swinging && Reached(HIT_MOMENT, dt)) StartAttack(SWING);

    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && swingTime >= SWING_TIME * NEXT_SWING && !Raising()) {
        swingTime = 0.0f;
        swingKind = 1 - swingKind;
    }
}

// ---------- The pose ----------

Quaternion KeyTurn(const Key *k)
{
    Vector3 y = Vector3Normalize(k->pipe);
    Vector3 x = Vector3Normalize(Vector3CrossProduct(y, k->knuckles));
    Vector3 z = Vector3CrossProduct(x, y);
    return QuaternionFromMatrix((Matrix){ x.x, y.x, z.x, 0.0f,
                                          x.y, y.y, z.y, 0.0f,
                                          x.z, y.z, z.z, 0.0f,
                                          0.0f, 0.0f, 0.0f, 1.0f });
}

// Between the two keys around this moment
Matrix PipePlace()
{
    const Key *keys = SWINGS[swingKind];
    float t = Clamp(swingTime / SWING_TIME, 0.0f, 1.0f);
    int   i = 0;
    while (i < KEYS - 2 && t > keys[i + 1].moment) i++;

    const Key *a = &keys[i], *b = &keys[i + 1];
    float mix = (t - a->moment) / (b->moment - a->moment);
    if (i == 0 || i >= KEYS - 3) mix = Ease(mix, 0.0f, 1.0f);      // soft at both ends, fast in the middle

    Matrix turn = QuaternionToMatrix(QuaternionSlerp(KeyTurn(a), KeyTurn(b), mix));
    return MatrixMultiply(turn, WeaponPlace(Vector3Lerp(a->hand, b->hand, mix), (Hold){ 0 }));
}

void UpdatePipe(float dt)
{
    UpdateSwing(dt);

    Matrix place = PipePlace();
    MoveShoulders(0.0f);
    MoveArm(-1, RIGHT_SHOULDER, RIGHT_ELBOW);
    PoseHand(-1, PIPE, place, (Vector3){ 0 });
    PoseHand(1, MoveGrip(PIPE, MatrixTranslate(0.25f, -0.10f, 0.0f)), MatrixTranslate(0.0f, -0.30f, 0.30f), LEFT_AWAY);
}

void DrawPipe(Matrix view)
{
    Matrix place = MatrixMultiply(MatrixScale(PIPE_SCALE, PIPE_SCALE, PIPE_SCALE), MatrixMultiply(PipePlace(), view));
    for (int i = 0; i < pipeModel.meshCount; i++) DrawWeaponPiece(&pipeModel, i, (Vector3){ 0 }, place);
}

static const Weapon pipe = {
    .load = LoadPipe, .unload = UnloadPipe, .reset = EquipPipe, .equip = EquipPipe,
    .update = UpdatePipe, .draw = DrawPipe, .landed = PipeLanded,
};

// ---------- On the ground and in the inventory ----------

// Call after InitFog, InitViewmodel and after the buildings
void InitPipe()
{
    int id = RegisterItem("Steel Pipe", PIPE_PATH, PIPE_SIZE);
    LayItemDown(id);
    SetItemWeapon(id, SLOT_MELEE, &pipe);
    SetItemBag(id, 5, 1, "assets/inventory/pipe_icon.png",
               "A rusty water pipe. It never runs out of bullets, but you have to get close.");

    SpawnItem(id, 1, 4.0f, 12.0f, 40.0f);   // how many, x, z, rotation in degrees
}