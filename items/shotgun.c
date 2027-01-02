#include <raylib.h>
#include <raymath.h>
#include <items/item.h>
#include <inventory/bag.h>
#include <viewmodel/viewmodel.h>

// The shotgun: everything about it. Key 1.
// The model has three animations: Fire (with the pump), ReloadStep (one shell) and ReloadEnd (only the pump).

#define SHOTGUN_PATH  "assets/items/shotgun.glb"

// On the ground
#define SHOTGUN_SIZE  1.6f      // length in world units
#define SHOTGUN_LIFT  0.0f

// In her hands
#define VOLUME        0.8f      // 0 to 1
#define TUBE_SIZE     6         // how many shells fit in it
#define LOW_SHELLS    1         // the counter turns red from here

#define GUN_POS       (Vector3){ -0.120f, -0.190f, 0.28f }   // x = left, y = up, z = forward
#define GUN_SCALE     1.15f     // the model is in meters
#define GUN_YAW       0.040f    // the barrel points at the middle of the screen

// Her arms: where the shoulder is, and where the elbow points to
#define RIGHT_SHOULDER (Vector3){ -0.24f, -0.34f, -0.26f }
#define RIGHT_ELBOW    (Vector3){ -1.00f, -0.60f,  0.00f }
#define LEFT_SHOULDER  (Vector3){  0.20f, -0.36f,  0.10f }   // leaning forward, so she reaches the pump
#define LEFT_ELBOW     (Vector3){  0.40f, -1.00f,  0.00f }
#define LOAD_SHOULDER  (Vector3){  0.20f, -0.38f, -0.14f }   // and back again while she loads

#define KICK_BACK     0.100f    // recoil
#define KICK_UP       0.24f     // in radians
#define FLASH_SIZE    0.42f
#define MUZZLE        (Vector3){ 0.0f, 0.051f, 0.700f }      // the end of the barrel, in meters

// Seconds. The moments inside an animation have to fit to the model.
#define ANIM_FRAME    0.017f    // raylib loads animations with this time between two frames
#define FIRE_TIME     0.78f     // until she can shoot again
#define FIRE_PUMP     0.37f     // the pump starts to move back
#define TILT_TIME     0.40f     // she turns the gun before and after loading
#define SHELL_TIME    0.70f     // for one shell
#define SHELL_READY   0.20f     // it is right under the gun
#define SHELL_IN      0.38f     // and now it's in
#define END_START     0.20f     // where ReloadEnd starts, there is nothing to see before that
#define END_TIME      0.45f

#define PUMP_HAND     (Vector3){ 0.0f, 0.0245f, 0.350f }     // where she holds the pump, in meters
#define HAND_UNDER    -0.014f
#define HAND_FRONT    0.265f
#define OUT_OF_SIGHT  (Vector3){ 0.12f, -0.30f, -0.14f }     // where she takes the shells from

static const Attack BLAST = { .pellets = 8, .spread = 7.0f, .range = 40.0f, .damage = 1, .headDamage = 2, .stagger = 0.6f };

// These numbers were fitted to the shape of the gun, so the fingers lie on it and don't go through it
static const Grip RIGHT = {
    { -0.035f, 0.033f, -0.080f }, { -0.039f, -0.292f, 0.956f }, { 0.006f, 0.911f, 0.411f },
    { { 0.001f, 0.476f, 0.110f }, { 0.654f, 1.124f, 0.244f }, { 0.907f, 1.006f, 0.569f }, { 0.505f, 0.863f, 0.721f } },
    { 0.495f, -0.024f, 0.266f }
};
// Her left hand around something that stands up straight, TurnUnder lays it under the gun
static const Grip PUMP = {
    { 0.059f, -0.051f, -0.063f }, { -0.209f, 0.534f, 0.819f }, { 0.005f, 0.840f, -0.543f },
    { { 0.437f, 0.624f, 0.570f }, { 0.269f, 0.903f, 0.650f }, { 0.483f, 0.709f, 0.586f }, { 0.460f, 1.059f, 0.349f } },
    { 0.396f, 0.265f, 0.154f }
};
// The shell lies on her fingers, palm up, with her thumb behind it. Measured from the middle of the shell.
static const Grip SHELL = {
    { 0.006f, -0.066f, -0.118f }, { -0.050f, 0.350f, 0.935f }, { 1.000f, 0.000f, 0.050f },
    { { 0.250f, 0.450f, 0.350f }, { 0.300f, 0.550f, 0.400f }, { 0.550f, 0.800f, 0.600f }, { 0.700f, 0.950f, 0.700f } },
    { 0.500f, 0.200f, 0.300f }
};

typedef enum { READY, FIRING, TILTING, LOADING, TURNING_BACK, LAST_PUMP } Step;

static Model           gun;
static ModelAnimation *anims;
static int             animCount;
static int             fireAnim, stepAnim, endAnim;
static int             pumpBone, shellBone;
static Vector3         shellMiddle;      // in meters
static WeaponSound     blastSound, pumpSound, shellSound;

static int   inTube = TUBE_SIZE;
static Step  step;
static float stepTime;
static bool  wasEmpty;              // she has to pump after loading
static bool  stopLoading;           // you clicked while she was loading
static bool  soundPlayed;           // the one that belongs to this step

// ---------- Loading the files ----------

int FindAnim(const char *name)
{
    for (int i = 0; i < animCount; i++)
        if (TextIsEqual(anims[i].name, name)) return i;
    TraceLog(LOG_WARNING, "The shotgun has no animation: %s", name);
    return -1;
}

int FindGunBone(const char *name)
{
    for (int i = 0; i < gun.boneCount; i++)
        if (TextIsEqual(gun.bones[i].name, name)) return i;
    return 0;
}

// Every piece of the gun hangs on exactly one bone
int PieceBone(int mesh)
{
    return gun.meshes[mesh].boneIds ? gun.meshes[mesh].boneIds[0] : 0;
}

void FindShell()
{
    for (int i = 0; i < gun.meshCount; i++) {
        if (PieceBone(i) != shellBone) continue;
        BoundingBox box = GetMeshBoundingBox(gun.meshes[i]);
        shellMiddle = Vector3Scale(Vector3Add(box.min, box.max), 0.5f);
    }
}

bool LoadShotgun()
{
    gun       = LoadModel(SHOTGUN_PATH);
    anims     = LoadModelAnimations(SHOTGUN_PATH, &animCount);
    fireAnim  = FindAnim("Fire");
    stepAnim  = FindAnim("ReloadStep");
    endAnim   = FindAnim("ReloadEnd");
    pumpBone  = FindGunBone("Forearm");
    shellBone = FindGunBone("BulletInChamber");
    FindShell();

    LoadWeaponSound(&blastSound, "assets/sounds/shotgun.wav", VOLUME);
    LoadWeaponSound(&pumpSound,  "assets/sounds/pump.wav",    VOLUME);
    LoadWeaponSound(&shellSound, "assets/sounds/shell.wav",   VOLUME);
    return gun.meshCount > 0;
}

void UnloadShotgun()
{
    UnloadModelAnimations(anims, animCount);
    UnloadModel(gun);
    UnloadWeaponSound(&blastSound);
    UnloadWeaponSound(&pumpSound);
    UnloadWeaponSound(&shellSound);
}

// ---------- Shooting and loading ----------

void StartStep(Step next)
{
    step        = next;
    stepTime    = 0.0f;
    soundPlayed = false;
}

void EquipShotgun()
{
    StartStep(READY);           // putting the gun away stops everything
}

void ResetShotgun()
{
    inTube = TUBE_SIZE;
    EquipShotgun();
}

int ShotgunLoaded()
{
    return inTube;
}

void FireShotgun()
{
    inTube--;
    StartStep(FIRING);
    KickWeapon();
    StartFlash(FLASH_SIZE);
    PlayWeaponSound(&blastSound);
    StartAttack(BLAST);
}

bool CanLoadShell()
{
    return inTube < TUBE_SIZE && CountInBag(shotgunAmmoId) > 0;
}

void UpdateReady()
{
    if (Raising()) return;

    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        if (inTube > 0) FireShotgun();
    } else if (IsKeyPressed(KEY_R) && CanLoadShell()) {
        wasEmpty    = (inTube == 0);
        stopLoading = false;
        StartStep(TILTING);
    }
}

// Each shell leaves the bag at the moment it goes into the gun
void UpdateLoading()
{
    if (!soundPlayed && stepTime >= SHELL_IN) {
        inTube     += TakeFromBag(shotgunAmmoId, 1);
        soundPlayed = true;
        PlayWeaponSound(&shellSound);
    }
    if (stepTime < SHELL_TIME) return;
    StartStep(CanLoadShell() && !stopLoading ? LOADING : TURNING_BACK);
}

void PumpSoundAt(float moment)
{
    if (soundPlayed || stepTime < moment) return;
    soundPlayed = true;
    PlayWeaponSound(&pumpSound);
}

void UpdateSteps()
{
    bool loading = step == TILTING || step == LOADING;
    if (loading && inTube > 0 && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) stopLoading = true;

    switch (step) {
    case READY:        UpdateReady(); break;
    case FIRING:       PumpSoundAt(FIRE_PUMP); if (stepTime >= FIRE_TIME) StartStep(READY); break;
    case TILTING:      if (stepTime >= TILT_TIME) StartStep(LOADING); break;
    case LOADING:      UpdateLoading(); break;
    case TURNING_BACK: if (stepTime >= TILT_TIME) StartStep(wasEmpty ? LAST_PUMP : READY); break;
    case LAST_PUMP:    PumpSoundAt(0.0f); if (stepTime >= END_TIME) StartStep(READY); break;
    }
}

// ---------- The animations of the model ----------

// How far this bone moved away from where it was modeled, in meters
Matrix BoneMove(int bone)
{
    int   anim = step == FIRING ? fireAnim : step == LOADING ? stepAnim : step == LAST_PUMP ? endAnim : -1;
    float time = step == LAST_PUMP ? END_START + stepTime : stepTime;
    if (anim < 0 || bone >= anims[anim].boneCount) return MatrixIdentity();

    int       frame = (int)Clamp(time / ANIM_FRAME, 0.0f, anims[anim].frameCount - 1.0f);
    Transform from  = gun.bindPose[bone], to = anims[anim].framePoses[frame][bone];

    Matrix back = MatrixInvert(MatrixMultiply(QuaternionToMatrix(from.rotation),
                               MatrixTranslate(from.translation.x, from.translation.y, from.translation.z)));
    Matrix there = MatrixMultiply(QuaternionToMatrix(to.rotation), MatrixTranslate(to.translation.x, to.translation.y, to.translation.z));
    return MatrixMultiply(back, there);
}

// ---------- The pose ----------

// 1 while she loads it
float Tilt()
{
    if (step == TILTING)      return Ease(stepTime, 0.0f, TILT_TIME);
    if (step == LOADING)      return 1.0f;
    if (step == TURNING_BACK) return 1.0f - Ease(stepTime, 0.0f, TILT_TIME);
    return 0.0f;
}

Matrix ShotgunPlace()
{
    float tilt = Tilt();
    float pump = -BoneMove(pumpBone).m14 / 0.045f;       // 0 to 1
    float push = step == LOADING ? Ease(stepTime, SHELL_IN - 0.08f, SHELL_IN) - Ease(stepTime, SHELL_IN, SHELL_TIME) : 0.0f;

    Hold h   = { .pitch = -Kick() * KICK_UP - tilt * 0.34f - pump * 0.06f, .yaw = GUN_YAW + tilt * 0.20f, .roll = tilt * 0.75f + pump * 0.10f };
    h.move.x = tilt * 0.020f;
    h.move.y = Kick() * 0.010f + tilt * 0.050f + push * 0.008f - pump * 0.010f;
    h.move.z = -Kick() * KICK_BACK + tilt * 0.030f + push * 0.010f - pump * 0.010f;
    return WeaponPlace(GUN_POS, h);
}

// Lays a grip for something upright along the gun, with her palm under it
Grip TurnUnder(Grip g, Vector3 at)
{
    Matrix m = { 0.0f, 0.0f, -1.0f, at.x,      // x goes down, y goes forward, z goes to the right
                -1.0f, 0.0f,  0.0f, at.y,
                 0.0f, 1.0f,  0.0f, at.z,
                 0.0f, 0.0f,  0.0f, 1.0f };
    return MoveGrip(g, m);
}

// How far her left hand is out of sight, 0 to 1
float HandAway()
{
    if (step == TILTING)      return Ease(stepTime, 0.05f, TILT_TIME);
    if (step == LOADING)      return 1.0f - Ease(stepTime, 0.0f, SHELL_READY) + Ease(stepTime, SHELL_IN + 0.04f, SHELL_TIME);
    if (step == TURNING_BACK) return 1.0f - Ease(stepTime, 0.0f, TILT_TIME);
    return 0.0f;
}

// On the pump, or around the shell. Her hand goes wherever the animation moves them.
void PoseShotgunLeftHand(Matrix place)
{
    Vector3 pump = Vector3Transform(PUMP_HAND, BoneMove(pumpBone));
    Grip onPump  = TurnUnder(PUMP, Vector3Scale(pump, GUN_SCALE));

    Vector3 held = Vector3Scale(Vector3Transform(shellMiddle, BoneMove(shellBone)), GUN_SCALE);
    held.y = fminf(held.y, HAND_UNDER);        // her fingers stay under the gun,
    held.z = fminf(held.z, HAND_FRONT);        // and the shell slides off them into the tube
    Grip onShell  = SHELL;
    onShell.wrist = Vector3Add(SHELL.wrist, held);

    float mix = step == LOADING ? 1.0f : Tilt();
    PoseHand(1, MixGrips(onPump, onShell, mix), place, Vector3Scale(OUT_OF_SIGHT, HandAway()));
}

void UpdateShotgun(float dt)
{
    stepTime += dt;
    UpdateSteps();

    Matrix place = ShotgunPlace();
    MoveArm(-1, RIGHT_SHOULDER, RIGHT_ELBOW);
    MoveArm(1, Vector3Lerp(LEFT_SHOULDER, LOAD_SHOULDER, Tilt()), LEFT_ELBOW);
    PoseHand(-1, RIGHT, place, (Vector3){ 0 });
    PoseShotgunLeftHand(place);
}

// ---------- Drawing ----------

// You only see a shell while it's in her hand
void DrawShell(int mesh, Matrix place)
{
    if (step != LOADING || stepTime >= SHELL_IN) return;

    Vector3 away = Vector3Scale(OUT_OF_SIGHT, HandAway());
    place.m12 -= away.x;                       // the same way her hand moves, seen from the gun camera
    place.m13 += away.y;
    place.m14 -= away.z;
    DrawWeaponPiece(&gun, mesh, (Vector3){ 0 }, MatrixMultiply(BoneMove(shellBone), place));
}

void DrawShotgun(Matrix view)
{
    Matrix place = MatrixMultiply(MatrixScale(GUN_SCALE, GUN_SCALE, GUN_SCALE), MatrixMultiply(ShotgunPlace(), view));

    for (int i = 0; i < gun.meshCount; i++) {
        if (PieceBone(i) == shellBone) DrawShell(i, place);
        else DrawWeaponPiece(&gun, i, (Vector3){ 0 }, MatrixMultiply(BoneMove(PieceBone(i)), place));
    }
    DrawFlash(MUZZLE, place);
}

static const Weapon shotgun = {
    .load = LoadShotgun, .unload = UnloadShotgun, .reset = ResetShotgun, .equip = EquipShotgun,
    .update = UpdateShotgun, .draw = DrawShotgun, .loaded = ShotgunLoaded,
    .ammo = &shotgunAmmoId, .lowAmmo = LOW_SHELLS,
};

// ---------- On the ground and in the inventory ----------

// Call after InitFog, InitViewmodel and after the buildings
void InitShotgun()
{
    int id = RegisterItem("Shotgun", SHOTGUN_PATH, SHOTGUN_SIZE);
    LayItemDown(id);
    SetItemLift(id, SHOTGUN_LIFT);
    SetItemWeapon(id, SLOT_PRIMARY, &shotgun);
    SetItemBag(id, 6, 2, "assets/inventory/shotgun_icon.png",
               "A pump shotgun. Six shells. Loud, slow, and nothing gets up again when you are close enough.");

    SpawnItem(id, 1, -94.0f, -30.0f, 75.0f);   // in front of the church: how many, x, z, rotation in degrees
}