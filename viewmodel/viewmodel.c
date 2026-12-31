#include <raylib.h>
#include <raymath.h>
#include <player/rig.h>
#include <viewmodel/viewmodel.h>

#define ARMS_PATH     "assets/player/mc_body.glb"
#define SHOT_PATH     "assets/sounds/gunshot.wav"
#define SHOT_VOLUME   0.7f      // 0 to 1
#define RELOAD_VOLUME 0.8f
#define SHOT_COUNT    4         // how many shots can sound at the same time

// Everything here is seen from the camera: x = left, y = up, z = forward
#define GUN_POS       (Vector3){ -0.115f, -0.185f, 0.52f }
#define GUN_SCALE     1.15f     // the pistol model is in meters
#define SHOULDER_X    0.20f
#define SHOULDER_Y    -0.36f
#define SHOULDER_Z    -0.06f

#define CLIP_SIZE     8         // shots in one clip
#define START_RESERVE 32        // extra bullets at the start of a game
#define LOW_AMMO      2         // the counter turns red from here

#define EQUIP_TIME    0.35f
#define FIRE_TIME     0.16f     // the shortest time between two shots
#define RELOAD_TIME   2.4f
#define KICK_BACK     0.055f    // recoil
#define KICK_UP       0.16f     // in radians
#define KICK_FADE     12.0f
#define SLIDE_BACK    0.024f    // how far the slide moves with each shot, in meters

#define FLASH_TIME    0.06f     // seconds, keep it short
#define FLASH_SIZE    0.25f
#define MUZZLE        (Vector3){ 0.0f, 0.071f, 0.168f }   // the end of the barrel, in meters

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

// How one hand holds the gun, measured from the middle of the grip
typedef struct {
    Vector3 wrist;
    Vector3 fingers;       // where the back of the hand points to
    Vector3 up;            // from the little finger to the index finger
    float   bend[4][3];    // index, middle, ring, little finger: how far each joint is bent, in radians
    float   thumb[3];      // toward the palm, up or down, and its outer joint
} Grip;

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

static Rig   arms;
static Texture2D flashTexture;
static Sound shots[SHOT_COUNT];         // the first one is the sound, the others share it
static int   nextShot;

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
static float flashAngle, flashSize;   // different for every shot
static Model gun;                // three pieces: frame, clip and slide
static int   clipMesh = -1, slideMesh = -1;
static bool  ready;
static bool  fired;             // a shot nobody has asked about yet

static int   inClip    = CLIP_SIZE;
static int   reserve   = START_RESERVE;
static bool  reloading;         // the new clip isn't in yet
static bool  wasEmpty;          // the reload started with an empty gun, so the slide is open

static float equipTime  = 10.0f;
static float fireTime   = 10.0f;
static float reloadTime = 10.0f;
static float kick;              // 1 right after a shot, then back to 0
static float swayTime;
static float moving;            // 0 = standing, 1 = walking

// ---------- Loading ----------

// A bright ball with uneven spikes: white in the middle, orange at the edges. Small, so it looks pixelated.
Texture2D MakeFlashTexture()
{
    const int size = 40;
    Image img = GenImageColor(size, size, (Color){ 255, 130, 20, 0 });
    for (int y = 0; y < size; y++) {
        for (int x = 0; x < size; x++) {
            float dx = (x + 0.5f) / size * 2 - 1, dy = (y + 0.5f) / size * 2 - 1;
            float r = sqrtf(dx * dx + dy * dy), a = atan2f(dy, dx);
            float spike = powf(fabsf(cosf(a * 2.5f)), 9.0f) * (0.70f + 0.30f * sinf(a * 2.0f + 0.7f));
            float light = 1.0f - r / (0.42f + 0.56f * spike);      // 1 in the middle, 0 at the edge
            if (light <= 0.0f) continue;

            Color c = { 255, 140, 30, 235 };                       // orange
            if (light > 0.22f) c = (Color){ 255, 205, 90, 255 };   // yellow
            if (light > 0.42f) c = (Color){ 255, 250, 225, 255 };  // white
            ImageDrawPixel(&img, x, y, c);
        }
    }
    Texture2D tex = LoadTextureFromImage(img);
    UnloadImage(img);
    return tex;
}

// Call after InitAudioDevice
void LoadShotSound()
{
    shots[0] = LoadSound(SHOT_PATH);
    if (!IsSoundValid(shots[0])) {
        TraceLog(LOG_WARNING, "Could not load sound: %s", SHOT_PATH);
        return;
    }
    for (int i = 1; i < SHOT_COUNT; i++) shots[i] = LoadSoundAlias(shots[0]);
    for (int i = 0; i < SHOT_COUNT; i++) SetSoundVolume(shots[i], SHOT_VOLUME);
}

void UnloadShotSound()
{
    if (!IsSoundValid(shots[0])) return;
    for (int i = 1; i < SHOT_COUNT; i++) UnloadSoundAlias(shots[i]);
    UnloadSound(shots[0]);
    shots[0] = (Sound){ 0 };
}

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

// Takes turns, so a new shot doesn't cut off the one before it
void PlayShotSound()
{
    if (!IsSoundValid(shots[0])) return;
    SetSoundPitch(shots[nextShot], GetRandomValue(95, 105) / 100.0f);   // no two shots sound exactly the same
    PlaySound(shots[nextShot]);
    nextShot = (nextShot + 1) % SHOT_COUNT;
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

bool InitViewmodel(const char *gunPath)
{
    gun   = LoadModel(gunPath);
    FindGunPieces();
    flashTexture = MakeFlashTexture();
    LoadShotSound();
    LoadReloadSounds();
    ready = LoadRig(&arms, ARMS_PATH) && gun.meshCount > 0;
    return ready;
}

void UnloadViewmodel()
{
    UnloadRig(&arms);
    if (gun.meshCount > 0) UnloadModel(gun);
    if (flashTexture.id > 0) UnloadTexture(flashTexture);
    flashTexture = (Texture2D){ 0 };
    UnloadShotSound();
    UnloadReloadSounds();
    gun   = (Model){ 0 };
    ready = false;
}

bool ViewmodelReady()
{
    return ready;
}

// ---------- Shooting ----------

void ViewmodelEquip()
{
    equipTime  = 0.0f;
    reloading  = false;         // putting the gun away stops a reload
    reloadTime = RELOAD_TIME;
}

bool ViewmodelFired()
{
    bool result = fired;
    fired = false;
    return result;
}

void ResetAmmo()
{
    inClip     = CLIP_SIZE;
    reserve    = START_RESERVE;
    reloading  = false;
    reloadTime = RELOAD_TIME;
}

void StartReload()
{
    if (inClip == CLIP_SIZE || reserve == 0) return;
    reloading  = true;
    wasEmpty   = (inClip == 0);
    reloadTime = 0.0f;
}

// The bullets count from the moment the new clip is in the gun
void FinishReload()
{
    if (!reloading || reloadTime < RELOAD_TIME * CLIP_IN) return;

    int missing = CLIP_SIZE - inClip;
    int taken   = (missing < reserve) ? missing : reserve;
    inClip   += taken;
    reserve  -= taken;
    reloading = false;
}

void Fire()
{
    inClip--;
    fireTime = 0.0f;
    kick     = 1.0f;
    fired    = true;

    PlayShotSound();
    flashAngle = GetRandomValue(0, 359);
    flashSize  = FLASH_SIZE * GetRandomValue(80, 120) / 100.0f;
}

void UpdateTriggers()
{
    bool busy = equipTime < EQUIP_TIME || reloadTime < RELOAD_TIME || fireTime < FIRE_TIME;
    if (busy) return;

    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        if (inClip > 0) Fire();    // empty: nothing happens until you press R
    } else if (IsKeyPressed(KEY_R)) {
        StartReload();
    }
}

// ---------- The pose ----------

// 0 before "from", 1 after "to", and smooth in between
float Ease(float t, float from, float to)
{
    float x = Clamp((t - from) / (to - from), 0.0f, 1.0f);
    return x * x * (3.0f - 2.0f * x);
}

float ReloadProgress()
{
    return Clamp(reloadTime / RELOAD_TIME, 0.0f, 1.0f);
}

// Where the gun is right now
Matrix GunPlace()
{
    float t      = ReloadProgress();
    float reload = Ease(t, 0.0f, 0.14f) - Ease(t, 0.86f, 1.0f);     // tilted while she reloads
    float push   = Ease(t, CLIP_IN - 0.04f, CLIP_IN) - Ease(t, CLIP_IN, CLIP_IN + 0.08f);
    float down   = 1.0f - Clamp(equipTime / EQUIP_TIME, 0.0f, 1.0f);
    down *= down;

    float pitch = -kick * KICK_UP + down * 0.9f - reload * 0.40f;    // above 0 points it down
    float roll  = reload * 0.45f;
    float bobX  = sinf(swayTime * 5.0f) * 0.010f * moving + sinf(swayTime * 0.9f) * 0.002f;
    float bobY  = fabsf(sinf(swayTime * 5.0f)) * -0.010f * moving + sinf(swayTime * 1.6f) * 0.003f;

    Vector3 pos = GUN_POS;
    pos.x += bobX + reload * 0.050f;
    pos.y += bobY - down * 0.35f + reload * 0.085f + push * 0.018f + kick * 0.012f;
    pos.z += -kick * KICK_BACK + reload * 0.02f;

    Matrix turn = MatrixMultiply(MatrixRotateZ(roll), MatrixRotateX(pitch));
    return MatrixMultiply(turn, MatrixTranslate(pos.x, pos.y, pos.z));
}

// The rotation that turns the hand from the way it was modeled to the way the grip wants it
Quaternion HandTurn(int side, Vector3 fingers, Vector3 up)
{
    Vector3 wrist = BindPos(&arms, SideBone(&arms, side, "Hand"));
    Vector3 a = Vector3Normalize(Vector3Subtract(BindPos(&arms, SideBone(&arms, side, "HandMiddle1")), wrist));
    Vector3 b = Vector3Subtract(BindPos(&arms, SideBone(&arms, side, "HandIndex1")),
                                BindPos(&arms, SideBone(&arms, side, "HandPinky1")));
    b = Vector3Normalize(Vector3Subtract(b, Vector3Scale(a, Vector3DotProduct(a, b))));

    fingers = Vector3Normalize(fingers);
    up = Vector3Normalize(Vector3Subtract(up, Vector3Scale(fingers, Vector3DotProduct(fingers, up))));

    // First line up the fingers, then turn around them until "up" fits too
    Quaternion first = QuaternionFromVector3ToVector3(a, fingers);
    Vector3 now   = Vector3RotateByQuaternion(b, first);
    float   angle = atan2f(Vector3DotProduct(Vector3CrossProduct(now, up), fingers), Vector3DotProduct(now, up));
    return QuaternionMultiply(QuaternionFromAxisAngle(fingers, angle), first);
}

void BendFinger(int side, const char *finger, const float bend[3], Quaternion hand, Vector3 axis)
{
    float angle = 0.0f;
    for (int i = 0; i < 3; i++) {
        int bone = SideBone(&arms, side, TextFormat("Hand%s%d", finger, i + 1));
        Vector3 at = Moved(arms.joints[bone], BindPos(&arms, bone));   // follows the joint before it
        angle += bend[i];
        Quaternion turn = QuaternionMultiply(QuaternionFromAxisAngle(axis, side * -angle), hand);
        SetJoint(&arms, bone, (Joint){ turn, BindPos(&arms, bone), at });
    }
}

// The thumb moves in two directions, so it can lie along the gun
void BendThumb(int side, const float bend[3], Quaternion hand, Vector3 fingers, Vector3 up)
{
    Quaternion turn = QuaternionMultiply(QuaternionFromAxisAngle(up, side * -bend[0]), hand);
    turn = QuaternionMultiply(QuaternionFromAxisAngle(fingers, bend[1]), turn);

    for (int i = 0; i < 3; i++) {
        int bone = SideBone(&arms, side, TextFormat("HandThumb%d", i + 1));
        Vector3 at = Moved(arms.joints[bone], BindPos(&arms, bone));
        if (i == 1) turn = QuaternionMultiply(QuaternionFromAxisAngle(up, side * -bend[2]), turn);
        SetJoint(&arms, bone, (Joint){ turn, BindPos(&arms, bone), at });
    }
}

void PoseHand(int side, Grip g, Matrix place, Vector3 away)
{
    Matrix     spin    = place;
    spin.m12 = spin.m13 = spin.m14 = 0.0f;          // only the rotation
    Vector3    fingers = Vector3Transform(g.fingers, spin);
    Vector3    up      = Vector3Transform(g.up, spin);
    Vector3    wrist   = Vector3Add(Vector3Transform(g.wrist, place), away);
    Quaternion hand    = HandTurn(side, fingers, up);

    Vector3 shoulder = { side * SHOULDER_X, SHOULDER_Y, SHOULDER_Z };
    Vector3 elbowTo  = { side * 0.6f, -1.0f, 0.0f };
    PlaceLimb(&arms, SideBone(&arms, side, "Arm"), SideBone(&arms, side, "ForeArm"), SideBone(&arms, side, "Hand"),
              shoulder, wrist, elbowTo, hand);

    const char *names[4] = { "Index", "Middle", "Ring", "Pinky" };
    Vector3 axis = Vector3Normalize(up);
    for (int i = 0; i < 4; i++) BendFinger(side, names[i], g.bend[i], hand, axis);
    BendThumb(side, g.thumb, hand, Vector3Normalize(fingers), axis);
}

Grip MixGrips(Grip a, Grip b, float t)
{
    Grip g;
    g.wrist   = Vector3Lerp(a.wrist, b.wrist, t);
    g.fingers = Vector3Lerp(a.fingers, b.fingers, t);
    g.up      = Vector3Lerp(a.up, b.up, t);
    for (int i = 0; i < 3; i++) {
        g.thumb[i] = Lerp(a.thumb[i], b.thumb[i], t);
        for (int f = 0; f < 4; f++) g.bend[f][i] = Lerp(a.bend[f][i], b.bend[f][i], t);
    }
    return g;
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

void PoseArms()
{
    Matrix place = GunPlace();
    PoseHand(-1, RIGHT, place, (Vector3){ 0 });
    PoseLeftHand(place);
    ApplyRig(&arms);
}

void UpdateViewmodel(float dt)
{
    if (!ready) return;

    bool walking = IsKeyDown(KEY_W) || IsKeyDown(KEY_A) || IsKeyDown(KEY_S) || IsKeyDown(KEY_D);
    moving      = Lerp(moving, walking ? 1.0f : 0.0f, Clamp(8.0f * dt, 0.0f, 1.0f));
    kick        = Lerp(kick, 0.0f, Clamp(KICK_FADE * dt, 0.0f, 1.0f));
    swayTime   += dt;
    equipTime  += dt;
    fireTime   += dt;
    reloadTime += dt;

    PlayReloadSounds(reloadTime - dt, reloadTime);
    FinishReload();
    UpdateTriggers();
    PoseArms();
}

// ---------- Drawing ----------

void DrawGunPiece(int mesh, Vector3 move, Matrix place)
{
    Matrix m = MatrixMultiply(MatrixTranslate(move.x, move.y, move.z), place);
    DrawMesh(gun.meshes[mesh], gun.materials[gun.meshMaterial[mesh]], m);
}

void DrawClip(Matrix place)
{
    float t = ReloadProgress();

    if (t < HAND_DOWN) {               // the old one: slides out of the grip, then falls
        float out  = Clamp((t - CLIP_OUT) / (CLIP_FALLS - CLIP_OUT), 0.0f, 1.0f);
        float fall = fmaxf(0.0f, t - CLIP_FALLS) * RELOAD_TIME;
        place.m13 -= 6.0f * fall * fall;
        DrawGunPiece(clipMesh, Vector3Scale(CLIP_AXIS, -CLIP_LENGTH * out * out), place);
    } else {                           // the new one, in her hand until it's in
        float below = 1.0f - Ease(t, HAND_UP, CLIP_UNDER);
        place.m12 -= 0.08f * below;    // the same way her hand moves, seen from the gun camera
        place.m13 -= 0.34f * below;
        place.m14 += 0.10f * below;
        DrawGunPiece(clipMesh, Vector3Scale(CLIP_AXIS, -NewClipOut(t)), place);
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

// Call last. The gun hides the part of it that is behind the slide.
void DrawFlash(Matrix place)
{
    if (fireTime >= FLASH_TIME) return;

    float   left  = 1.0f - fireTime / FLASH_TIME;
    float   size  = flashSize * (0.6f + 0.4f * left);
    Vector3 pos   = Vector3Transform(MUZZLE, place);
    Camera3D cam  = { { 0, 0, 0 }, { 0, 0, -1 }, { 0, 1, 0 }, 60.0f, CAMERA_PERSPECTIVE };   // the gun camera
    Rectangle all = { 0, 0, flashTexture.width, flashTexture.height };

    DrawBillboardPro(cam, flashTexture, all, pos, cam.up, (Vector2){ size, size },
                     (Vector2){ size / 2, size / 2 }, flashAngle, WHITE);
}

void DrawViewmodel()
{
    if (!ready) return;

    Matrix view = MatrixRotateY(PI);       // the gun camera looks along -z
    int    mesh = arms.armsMesh;
    DrawMesh(arms.model.meshes[mesh], arms.model.materials[arms.model.meshMaterial[mesh]], view);

    Matrix place = MatrixMultiply(MatrixScale(GUN_SCALE, GUN_SCALE, GUN_SCALE), MatrixMultiply(GunPlace(), view));
    float  slide = SlidePosition();

    for (int i = 0; i < gun.meshCount; i++) {
        if (i == clipMesh)       DrawClip(place);
        else if (i == slideMesh) DrawGunPiece(i, (Vector3){ 0.0f, 0.0f, -slide }, place);
        else                     DrawGunPiece(i, (Vector3){ 0 }, place);
    }
    DrawFlash(place);
}

// "8 / 32" in the bottom right corner
void DrawAmmo()
{
    if (!ready) return;

    int big = 40, small = 24, margin = 30;
    const char *clip = TextFormat("%d", inClip);
    const char *rest = TextFormat("/ %d", reserve);
    int restWidth = MeasureText(rest, small);
    int x = GetScreenWidth() - margin - restWidth;
    int y = GetScreenHeight() - 62;
    int clipX = x - 10 - MeasureText(clip, big);
    Color color = (inClip <= LOW_AMMO) ? (Color){ 210, 50, 40, 255 } : RAYWHITE;

    DrawText(clip, clipX + 2, y + 2, big, BLACK);
    DrawText(clip, clipX, y, big, color);
    DrawText(rest, x + 2, y + 16, small, BLACK);
    DrawText(rest, x, y + 14, small, LIGHTGRAY);
}