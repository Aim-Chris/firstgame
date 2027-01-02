#include <raylib.h>
#include <raymath.h>
#include <items/item.h>
#include <inventory/bag.h>
#include <viewmodel/viewmodel.h>

// The pistol: everything about it. Key 2.

// On the ground
#define PISTOL_PATH "assets/items/pistol_world.glb"
#define PISTOL_SIZE 0.4f    // length in world units
#define PISTOL_LIFT 0.04f   // small numbers only, like 0.1 to 0.5

// In her hands
#define PISTOL_HAND_PATH "assets/items/pistol_parts.glb"   // with a clip that comes out
#define SHOT_PATH     "assets/sounds/gunshot.wav"
#define SHOT_VOLUME   0.7f      // 0 to 1
#define RELOAD_VOLUME 0.8f

// Seen from the camera: x = left, y = up, z = forward
#define GUN_POS       (Vector3){ -0.115f, -0.185f, 0.52f }
#define GUN_SCALE     1.15f     // the pistol model is in meters

#define CLIP_SIZE     8         // shots in one clip
#define LOW_AMMO      2         // the counter turns red from here

#define FIRE_TIME     0.16f     // the shortest time between two shots
#define RELOAD_TIME   2.4f
#define KICK_BACK     0.055f    // recoil
#define KICK_UP       0.16f     // in radians
#define SLIDE_BACK    0.024f    // how far the slide moves with each shot, in meters
#define FLASH_SIZE    0.25f
#define MUZZLE        (Vector3){ 0.0f, 0.071f, 0.168f }   // the end of the barrel, in meters

static const Attack SHOT = { .pellets = 1, .range = 60.0f, .damage = 1, .headDamage = 2, .stagger = 0.25f };

// The reload, from 0 (start) to 1 (done)
#define CLIP_OUT      0.08f     // the old clip slides out
#define CLIP_FALLS    0.15f     // and falls
#define HAND_DOWN     0.24f     // her left hand is out of sight, grabbing a new clip
#define HAND_UP       0.34f     // and comes back up holding it
#define CLIP_UNDER    0.54f     // the new clip is right under the gun
#define CLIP_HALF     0.64f     // it goes in as far as her fingers let it
#define PALM_UNDER    0.73f     // she moves her palm under the clip
#define CLIP_IN       0.80f     // and pushes it all the way in
#define HAND_BACK     0.85f     // the hand goes back to the grip
#define SLIDE_PULL    0.875f    // the slide goes back
#define SLIDE_SHUT    0.942f    // and snaps shut, now it's ready to fire
#define HALF_LEFT     0.075f    // how much of the clip still sticks out at CLIP_HALF, in meters
#define CLIP_LENGTH   0.115f    // how far a clip has to move to be all the way out, in meters
#define CLIP_AXIS     (Vector3){ 0.0f, 0.988f, 0.155f }   // the way it slides into the grip

// These numbers were fitted to the shape of the handle, so the fingers lie on it and don't go through it
static const Grip RIGHT = {
    { -0.016f, -0.001f, -0.080f }, { -0.217f, 0.121f, 0.969f }, { 0.080f, 0.996f, -0.030f },
    { { 0.120f, 0.570f, 0.379f }, { 0.520f, 0.937f, 0.615f }, { 0.528f, 0.895f, 0.463f }, { 0.118f, 0.565f, 0.378f } },
    { 0.407f, -0.227f, -0.294f }
};
static const Grip LEFT = {
    { 0.046f, -0.029f, -0.064f }, { -0.057f, 0.019f, 0.998f }, { 0.023f, 0.998f, -0.055f },
    { { 0.191f, 0.840f, 0.301f }, { 0.255f, 0.766f, 0.641f }, { 0.197f, 0.707f, 0.560f }, { 0.239f, 0.849f, 0.611f } },
    { -0.323f, -0.091f, -0.038f }
};
// Her left hand on a clip, measured from the bottom of the clip:
// closed around it, and flat under it to push it in
static const Grip HOLD = {
    { 0.035f, -0.015f, -0.076f }, { -0.079f, 0.282f, 0.956f }, { 0.109f, 0.990f, 0.093f },
    { { 0.256f, 0.962f, 0.814f }, { 0.498f, 1.184f, 1.191f }, { 0.474f, 1.038f, 0.939f }, { 0.316f, 1.181f, 0.941f } },
    { -0.062f, -0.366f, -0.234f }
};
static const Grip PUSH = {
    { 0.012f, -0.036f, -0.090f }, { -0.100f, 0.120f, 1.000f }, { 1.000f, 0.350f, 0.000f },
    { { 0.10f, 0.20f, 0.15f }, { 0.15f, 0.25f, 0.20f }, { 0.15f, 0.25f, 0.20f }, { 0.15f, 0.25f, 0.20f } },
    { 0.0f, 0.0f, 0.0f }
};
#define CLIP_BOTTOM   (Vector3){ 0.0f, -0.057f, -0.008f }   // in meters

// A sound that belongs to one moment of the reload
typedef struct {
    const char *path;
    float       moment;    // from 0 to 1
    float       early;     // seconds it starts before that, so the loud part is right on time
    Sound       sound;
} ReloadSound;

static ReloadSound reloadSounds[] = {
    { .path = "assets/sounds/clip_out.wav", .moment = CLIP_OUT,   .early = 0.16f },
    { .path = "assets/sounds/clip_in.wav",  .moment = CLIP_IN,    .early = 0.10f },
    { .path = "assets/sounds/slide.wav",    .moment = SLIDE_PULL, .early = 0.04f },
};
#define RELOAD_SOUNDS ((int)(sizeof(reloadSounds) / sizeof(reloadSounds[0])))

static WeaponSound shotSound;
static Model gun;                // three pieces: frame, clip and slide
static int   clipMesh = -1, slideMesh = -1;

static int   inClip    = CLIP_SIZE;
static bool  reloading;         // the new clip isn't in yet
static bool  wasEmpty;          // the reload started with an empty gun, so the slide is open
static float fireTime   = 10.0f;
static float reloadTime = 10.0f;

// ---------- Loading ----------

void LoadReloadSounds()
{
    for (int i = 0; i < RELOAD_SOUNDS; i++) {
        ReloadSound *r = &reloadSounds[i];
        r->sound = LoadSound(r->path);
        if (IsSoundValid(r->sound)) SetSoundVolume(r->sound, RELOAD_VOLUME);
        else TraceLog(LOG_WARNING, "Could not load sound: %s", r->path);
    }
}

void UnloadReloadSounds()
{
    for (int i = 0; i < RELOAD_SOUNDS; i++) {
        if (IsSoundValid(reloadSounds[i].sound)) UnloadSound(reloadSounds[i].sound);
        reloadSounds[i].sound = (Sound){ 0 };
    }
}

// Plays every sound whose moment came between the last frame and this one
void PlayReloadSounds(float before, float now)
{
    for (int i = 0; i < RELOAD_SOUNDS; i++) {
        ReloadSound *r = &reloadSounds[i];
        float start = r->moment * RELOAD_TIME - r->early;
        if (before < start && now >= start && IsSoundValid(r->sound)) PlaySound(r->sound);
    }
}

// The clip ends below the slide, and the slide starts above the grip
void FindGunPieces()
{
    clipMesh = slideMesh = -1;
    for (int i = 0; i < gun.meshCount; i++) {
        BoundingBox box = GetMeshBoundingBox(gun.meshes[i]);
        if (box.max.y < 0.045f)      clipMesh  = i;
        else if (box.min.y > 0.050f) slideMesh = i;
    }
}

bool LoadPistol()
{
    gun = LoadModel(PISTOL_HAND_PATH);
    FindGunPieces();
    LoadWeaponSound(&shotSound, SHOT_PATH, SHOT_VOLUME);
    LoadReloadSounds();
    return gun.meshCount > 0;
}

void UnloadPistol()
{
    UnloadModel(gun);
    UnloadWeaponSound(&shotSound);
    UnloadReloadSounds();
    gun = (Model){ 0 };
}

// ---------- Shooting ----------

void EquipPistol()
{
    reloading  = false;         // putting the gun away stops a reload
    reloadTime = RELOAD_TIME;
}

void ResetPistol()
{
    inClip = CLIP_SIZE;
    EquipPistol();
}

int PistolLoaded()
{
    return inClip;
}

void StartReload()
{
    if (inClip == CLIP_SIZE || CountInBag(pistolAmmoId) == 0) return;
    reloading  = true;
    wasEmpty   = (inClip == 0);
    reloadTime = 0.0f;
}

// The bullets come out of the bag at the moment the new clip is in the gun
void FinishReload()
{
    if (!reloading || reloadTime < RELOAD_TIME * CLIP_IN) return;

    inClip   += TakeFromBag(pistolAmmoId, CLIP_SIZE - inClip);
    reloading = false;
}

void FirePistol()
{
    inClip--;
    fireTime = 0.0f;
    KickWeapon();
    StartFlash(FLASH_SIZE);
    PlayWeaponSound(&shotSound);
    StartAttack(SHOT);
}

void UpdateTriggers()
{
    if (Raising() || reloadTime < RELOAD_TIME || fireTime < FIRE_TIME) return;

    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        if (inClip > 0) FirePistol();    // empty: nothing happens until you press R
    } else if (IsKeyPressed(KEY_R)) {
        StartReload();
    }
}

// ---------- The pose ----------

float ReloadProgress()
{
    return Clamp(reloadTime / RELOAD_TIME, 0.0f, 1.0f);
}

// Where the gun is right now
Matrix PistolPlace()
{
    float t      = ReloadProgress();
    float reload = Ease(t, 0.0f, 0.14f) - Ease(t, 0.86f, 1.0f);     // tilted while she reloads
    float push   = Ease(t, CLIP_IN - 0.04f, CLIP_IN) - Ease(t, CLIP_IN, CLIP_IN + 0.08f);

    Hold h  = { .pitch = -Kick() * KICK_UP - reload * 0.40f, .roll = reload * 0.45f };
    h.move.x = reload * 0.050f;
    h.move.y = reload * 0.085f + push * 0.018f + Kick() * 0.012f;
    h.move.z = -Kick() * KICK_BACK + reload * 0.02f;
    return WeaponPlace(GUN_POS, h);
}

// How far the new clip still is from being all the way in, in meters
float NewClipOut(float t)
{
    return CLIP_LENGTH - (CLIP_LENGTH - HALF_LEFT) * Ease(t, CLIP_UNDER, CLIP_HALF)
                       - HALF_LEFT * Ease(t, PALM_UNDER, CLIP_IN);
}

void PoseLeftHand(Matrix place)
{
    float t = ReloadProgress();

    // The hand moves together with the clip it holds
    Vector3 bottom = Vector3Subtract(CLIP_BOTTOM, Vector3Scale(CLIP_AXIS, NewClipOut(t)));
    Grip clip  = MixGrips(HOLD, PUSH, Ease(t, CLIP_HALF, PALM_UNDER));
    clip.wrist = Vector3Add(clip.wrist, Vector3Scale(bottom, GUN_SCALE));

    float onClip = Ease(t, 0.03f, HAND_DOWN) - Ease(t, HAND_BACK, 1.0f);
    float below  = Ease(t, 0.03f, HAND_DOWN) - Ease(t, HAND_UP, CLIP_UNDER);
    PoseHand(1, MixGrips(LEFT, clip, onClip), place, Vector3Scale((Vector3){ 0.08f, -0.34f, -0.10f }, below));
}

void UpdatePistol(float dt)
{
    fireTime   += dt;
    reloadTime += dt;

    PlayReloadSounds(reloadTime - dt, reloadTime);
    FinishReload();
    UpdateTriggers();

    Matrix place = PistolPlace();
    MoveShoulders(0.0f);
    PoseHand(-1, RIGHT, place, (Vector3){ 0 });
    PoseLeftHand(place);
}

// ---------- Drawing ----------

void DrawClip(Matrix place)
{
    float t = ReloadProgress();

    if (t < HAND_DOWN) {               // the old one: slides out of the grip, then falls
        float out  = Clamp((t - CLIP_OUT) / (CLIP_FALLS - CLIP_OUT), 0.0f, 1.0f);
        float fall = fmaxf(0.0f, t - CLIP_FALLS) * RELOAD_TIME;
        place.m13 -= 6.0f * fall * fall;
        DrawWeaponPiece(&gun, clipMesh, Vector3Scale(CLIP_AXIS, -CLIP_LENGTH * out * out), place);
    } else {                           // the new one, in her hand until it's in
        float below = 1.0f - Ease(t, HAND_UP, CLIP_UNDER);
        place.m12 -= 0.08f * below;    // the same way her hand moves, seen from the gun camera
        place.m13 -= 0.34f * below;
        place.m14 += 0.10f * below;
        DrawWeaponPiece(&gun, clipMesh, Vector3Scale(CLIP_AXIS, -NewClipOut(t)), place);
    }
}

// How far back the slide is right now, in meters
float SlidePosition()
{
    float t = ReloadProgress();

    if (inClip == 0) return SLIDE_BACK;                             // stays open when the gun is empty
    if (t < SLIDE_SHUT) {
        if (wasEmpty) return SLIDE_BACK;
        return SLIDE_BACK * Ease(t, SLIDE_PULL - 0.02f, SLIDE_PULL + 0.02f);
    }
    float shut = Clamp((t - SLIDE_SHUT) * RELOAD_TIME / 0.04f, 0.0f, 1.0f);
    float shot = Clamp(1.0f - fireTime / 0.12f, 0.0f, 1.0f);
    return SLIDE_BACK * fmaxf(1.0f - shut, shot);
}

void DrawPistol(Matrix view)
{
    Matrix place = MatrixMultiply(MatrixScale(GUN_SCALE, GUN_SCALE, GUN_SCALE), MatrixMultiply(PistolPlace(), view));
    float  slide = SlidePosition();

    for (int i = 0; i < gun.meshCount; i++) {
        if (i == clipMesh)       DrawClip(place);
        else if (i == slideMesh) DrawWeaponPiece(&gun, i, (Vector3){ 0.0f, 0.0f, -slide }, place);
        else                     DrawWeaponPiece(&gun, i, (Vector3){ 0 }, place);
    }
    DrawFlash(MUZZLE, place);
}

static const Weapon pistol = {
    .load = LoadPistol, .unload = UnloadPistol, .reset = ResetPistol, .equip = EquipPistol,
    .update = UpdatePistol, .draw = DrawPistol, .loaded = PistolLoaded,
    .ammo = &pistolAmmoId, .lowAmmo = LOW_AMMO,
};

// ---------- On the ground and in the inventory ----------

// Call after InitFog, InitViewmodel and after the buildings
void InitPistol()
{
    int id = RegisterItem("Pistol", PISTOL_PATH, PISTOL_SIZE);
    LayItemDown(id);
    SetItemLift(id, PISTOL_LIFT);
    SetItemWeapon(id, SLOT_SECONDARY, &pistol);
    SetItemBag(id, 3, 2, "assets/inventory/pistol_icon.png",
               "A 9 mm pistol. Eight shots, then you have to reload. Somebody left it on the street.");

    SpawnItem(id, 1, 12.0f, 12.0f, 30.0f);   // how many, x, z, rotation in degrees
}