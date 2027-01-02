#include <stddef.h>
#include <raylib.h>
#include <raymath.h>
#include <player/rig.h>
#include <inventory/bag.h>
#include <viewmodel/viewmodel.h>

#define ARMS_PATH     "assets/player/mc_body.glb"
#define SHOULDER_X    0.20f
#define SHOULDER_Y    -0.36f
#define SHOULDER_Z    -0.06f
#define FOREARM_TWIST 1.0f      // how much of the hand's turn the forearm follows, 0 to 1

#define EQUIP_TIME    0.35f
#define KICK_FADE     12.0f
#define FLASH_TIME    0.06f     // seconds, keep it short
#define MAX_WEAPONS   8

static Rig   arms;
static bool  armsReady;
static Vector3 shoulders[2], elbows[2];     // 0 = right, 1 = left

static Attack    attack;
static bool      attacked;            // an attack nobody has asked about yet

static float     equipTime = 10.0f;
static float     kick;
static float     swayTime;
static float     moving;              // 0 = standing, 1 = walking

static Texture2D flashTexture;
static float     flashTime = 10.0f;
static float     flashAngle, flashSize;     // different for every shot

static const Weapon *weapons[MAX_WEAPONS];
static int           weaponCount;
static const Weapon *current;          // the one in her hands, or NULL

// ---------- Her arms ----------

bool LoadArms()
{
    if (!armsReady) armsReady = LoadRig(&arms, ARMS_PATH);
    return armsReady;
}

void UnloadArms()
{
    if (armsReady) UnloadRig(&arms);
    armsReady = false;
}

void MoveArm(int side, Vector3 shoulder, Vector3 elbow)
{
    shoulders[side > 0] = shoulder;
    elbows[side > 0]    = elbow;
}

void MoveShoulders(float forward)
{
    for (int side = -1; side <= 1; side += 2)
        MoveArm(side, (Vector3){ side * SHOULDER_X, SHOULDER_Y, SHOULDER_Z + forward }, (Vector3){ side * 0.6f, -1.0f, 0.0f });
}

// 0 before "from", 1 after "to", and smooth in between
float Ease(float t, float from, float to)
{
    float x = Clamp((t - from) / (to - from), 0.0f, 1.0f);
    return x * x * (3.0f - 2.0f * x);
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

Grip MoveGrip(Grip g, Matrix m)
{
    Matrix spin = m;
    spin.m12 = spin.m13 = spin.m14 = 0.0f;          // only the rotation
    g.wrist   = Vector3Transform(g.wrist, m);
    g.fingers = Vector3Transform(g.fingers, spin);
    g.up      = Vector3Transform(g.up, spin);
    return g;
}

// When you turn your hand, your whole forearm turns with it. Without this the skin at the wrist gets twisted
// like a candy wrapper.
void TwistForearm(int side)
{
    int     forearm = SideBone(&arms, side, "ForeArm"), hand = SideBone(&arms, side, "Hand");
    Joint   arm     = arms.joints[forearm], end = arms.joints[hand];
    Vector3 along   = Vector3Normalize(Vector3Subtract(end.to, arm.to));

    // How far the hand is turned around the forearm
    Quaternion turn  = QuaternionMultiply(end.turn, QuaternionInvert(arm.turn));
    float      angle = 2.0f * atan2f(turn.x * along.x + turn.y * along.y + turn.z * along.z, turn.w);
    angle = Wrap(angle, -PI, PI);

    arm.turn = QuaternionMultiply(QuaternionFromAxisAngle(along, angle * FOREARM_TWIST), arm.turn);
    SetJoint(&arms, forearm, arm);
    SetJoint(&arms, hand, end);
}

void PoseHand(int side, Grip g, Matrix place, Vector3 away)
{
    g = MoveGrip(g, place);
    Vector3    wrist = Vector3Add(g.wrist, away);
    Quaternion hand  = HandTurn(side, g.fingers, g.up);

    PlaceLimb(&arms, SideBone(&arms, side, "Arm"), SideBone(&arms, side, "ForeArm"), SideBone(&arms, side, "Hand"),
              shoulders[side > 0], wrist, elbows[side > 0], hand);
    TwistForearm(side);

    const char *names[4] = { "Index", "Middle", "Ring", "Pinky" };
    Vector3 axis = Vector3Normalize(g.up);
    for (int i = 0; i < 4; i++) BendFinger(side, names[i], g.bend[i], hand, axis);
    BendThumb(side, g.thumb, hand, Vector3Normalize(g.fingers), axis);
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

void ApplyArms()
{
    ApplyRig(&arms);
}

void DrawArms(Matrix view)
{
    int mesh = arms.armsMesh;
    DrawMesh(arms.model.meshes[mesh], arms.model.materials[arms.model.meshMaterial[mesh]], view);
}

// ---------- What it does to enemies ----------

void StartAttack(Attack a)
{
    attack   = a;
    attacked = true;
}

bool TakeAttack(Attack *a)
{
    bool result = attacked;
    *a = attack;
    attacked = false;
    return result;
}

// ---------- Sounds ----------

// Call after InitAudioDevice
void LoadWeaponSound(WeaponSound *s, const char *path, float volume)
{
    s->copies[0] = LoadSound(path);
    if (!IsSoundValid(s->copies[0])) {
        TraceLog(LOG_WARNING, "Could not load sound: %s", path);
        return;
    }
    for (int i = 1; i < SOUND_COPIES; i++) s->copies[i] = LoadSoundAlias(s->copies[0]);
    for (int i = 0; i < SOUND_COPIES; i++) SetSoundVolume(s->copies[i], volume);
}

void UnloadWeaponSound(WeaponSound *s)
{
    if (!IsSoundValid(s->copies[0])) return;
    for (int i = 1; i < SOUND_COPIES; i++) UnloadSoundAlias(s->copies[i]);
    UnloadSound(s->copies[0]);
    *s = (WeaponSound){ 0 };
}

// Takes turns, so a new sound doesn't cut off the one before it
void PlayWeaponSound(WeaponSound *s)
{
    if (!IsSoundValid(s->copies[0])) return;
    SetSoundPitch(s->copies[s->next], GetRandomValue(95, 105) / 100.0f);
    PlaySound(s->copies[s->next]);
    s->next = (s->next + 1) % SOUND_COPIES;
}

// ---------- Moving ----------

void RaiseWeapon()
{
    equipTime = 0.0f;
    kick      = 0.0f;
    flashTime = FLASH_TIME;
}

bool Raising()
{
    return equipTime < EQUIP_TIME;
}

void KickWeapon()
{
    kick = 1.0f;
}

float Kick()
{
    return kick;
}

void UpdateWeaponMotion(float dt)
{
    bool walking = IsKeyDown(KEY_W) || IsKeyDown(KEY_A) || IsKeyDown(KEY_S) || IsKeyDown(KEY_D);
    moving     = Lerp(moving, walking ? 1.0f : 0.0f, Clamp(8.0f * dt, 0.0f, 1.0f));
    kick       = Lerp(kick, 0.0f, Clamp(KICK_FADE * dt, 0.0f, 1.0f));
    swayTime  += dt;
    equipTime += dt;
    flashTime += dt;
}

Matrix WeaponPlace(Vector3 pos, Hold h)
{
    float down = 1.0f - Clamp(equipTime / EQUIP_TIME, 0.0f, 1.0f);
    down *= down;

    pos = Vector3Add(pos, h.move);
    pos.x += sinf(swayTime * 5.0f) * 0.010f * moving + sinf(swayTime * 0.9f) * 0.002f;
    pos.y += fabsf(sinf(swayTime * 5.0f)) * -0.010f * moving + sinf(swayTime * 1.6f) * 0.003f - down * 0.35f;

    Matrix turn = MatrixMultiply(MatrixRotateZ(h.roll), MatrixRotateX(h.pitch + down * 0.9f));
    turn = MatrixMultiply(turn, MatrixRotateY(h.yaw));
    return MatrixMultiply(turn, MatrixTranslate(pos.x, pos.y, pos.z));
}

void DrawWeaponPiece(Model *m, int mesh, Vector3 move, Matrix place)
{
    Matrix at = MatrixMultiply(MatrixTranslate(move.x, move.y, move.z), place);
    DrawMesh(m->meshes[mesh], m->materials[m->meshMaterial[mesh]], at);
}

// ---------- Muzzle flash ----------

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

void LoadFlash()
{
    flashTexture = MakeFlashTexture();
}

void UnloadFlash()
{
    if (flashTexture.id > 0) UnloadTexture(flashTexture);
    flashTexture = (Texture2D){ 0 };
}

void StartFlash(float size)
{
    flashTime  = 0.0f;
    flashAngle = GetRandomValue(0, 359);
    flashSize  = size * GetRandomValue(80, 120) / 100.0f;
}

void DrawFlash(Vector3 muzzle, Matrix place)
{
    if (flashTime >= FLASH_TIME) return;

    float   left  = 1.0f - flashTime / FLASH_TIME;
    float   size  = flashSize * (0.6f + 0.4f * left);
    Vector3 pos   = Vector3Transform(muzzle, place);
    Camera3D cam  = { { 0, 0, 0 }, { 0, 0, -1 }, { 0, 1, 0 }, 60.0f, CAMERA_PERSPECTIVE };   // the gun camera
    Rectangle all = { 0, 0, flashTexture.width, flashTexture.height };

    DrawBillboardPro(cam, flashTexture, all, pos, cam.up, (Vector2){ size, size },
                     (Vector2){ size / 2, size / 2 }, flashAngle, WHITE);
}

// ---------- The weapon she holds ----------

void InitViewmodel()
{
    if (!LoadArms()) TraceLog(LOG_WARNING, "Could not load her arms");
    LoadFlash();
}

void AddWeapon(const Weapon *w)
{
    if (weaponCount < MAX_WEAPONS && w->load()) weapons[weaponCount++] = w;
}

void UnloadViewmodel()
{
    for (int i = 0; i < weaponCount; i++) weapons[i]->unload();
    weaponCount = 0;
    current     = NULL;
    UnloadFlash();
    UnloadArms();
}

void ResetAmmo()
{
    for (int i = 0; i < weaponCount; i++) weapons[i]->reset();
}

// Only weapons that were loaded, so a missing model can't crash the game
bool WeaponLoaded(const Weapon *w)
{
    for (int i = 0; i < weaponCount; i++)
        if (weapons[i] == w) return true;
    return false;
}

void HoldWeapon(const Weapon *w)
{
    current = WeaponLoaded(w) ? w : NULL;
    if (!current) return;
    RaiseWeapon();
    current->equip();
}

bool HoldingGun()
{
    return current && current->loaded;
}

void UpdateViewmodel(float dt)
{
    if (!current) return;
    UpdateWeaponMotion(dt);
    current->update(dt);
    ApplyArms();
}

void AttackLanded(bool alive)
{
    if (current && current->landed) current->landed(alive);
}

void DrawViewmodel()
{
    if (!current) return;
    Matrix view = MatrixRotateY(PI);       // the gun camera looks along -z
    DrawArms(view);
    current->draw(view);
}

// "8 / 32" in the bottom right corner
void DrawAmmo()
{
    if (!HoldingGun()) return;

    int big = 40, small = 24, margin = 30;
    int inGun = current->loaded();
    const char *clip = TextFormat("%d", inGun);
    const char *rest = TextFormat("/ %d", CountInBag(*current->ammo));
    int restWidth = MeasureText(rest, small);
    int x = GetScreenWidth() - margin - restWidth;
    int y = GetScreenHeight() - 62;
    int clipX = x - 10 - MeasureText(clip, big);
    Color color = (inGun <= current->lowAmmo) ? (Color){ 210, 50, 40, 255 } : RAYWHITE;

    DrawText(clip, clipX + 2, y + 2, big, BLACK);
    DrawText(clip, clipX, y, big, color);
    DrawText(rest, x + 2, y + 16, small, BLACK);
    DrawText(rest, x, y + 14, small, LIGHTGRAY);
}