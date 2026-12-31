#include <raylib.h>
#include <raymath.h>
#include <world/world.h>
#include <items/item.h>
#include <cutscene/cutscene.h>
#include <player/health.h>
#include <player/dev.h>
#include <player/rig.h>
#include <player/body.h>

#define BODY_PATH      "assets/player/mc_body.glb"
#define BODY_SIZE      1.3f     // how big she is
#define BODY_BACK      0.22f    // how far she stands behind the camera, so her chest isn't in the way
#define BODY_BACK_DOWN 0.14f    // and this much more when you look straight down
#define BODY_BACK_RUN  0.16f    // and this much more at full speed, because she leans forward
#define STRIDE         0.30f    // step size standing still, grows with the speed
#define STRIDE_SPEED   0.045f
#define STEP_LIFT      0.38f    // how high the feet come up
#define HIP_BOUNCE     0.0f     // how much her hips go up and down when she runs, 0 = not at all
#define HIP_SWAY       1.0f     // the way her hips swing from side to side, 0 = off, 1.5 = a lot
#define SWAY_SIDE      0.040f   // how far they move over the leg she stands on
#define SWAY_TILT      0.11f    // how much that hip goes up, in radians
#define SWAY_TURN      0.14f    // how much they turn with each step, in radians
#define ARM_SWING      0.0f     // how much her arms swing when she moves, 0 = not at all
#define ARM_BEND       0.10f    // how much she lifts her forearms when she runs, 0 = arms hang down, 1 = like a sprinter
#define FULL_RUN       10.0f    // speed at which she really runs
#define CROUCH_DEPTH   0.90f    // how far the camera drops when you crouch
#define CROUCH_HIPS    0.58f    // how far her hips go down
#define CROUCH_FORWARD 0.07f    // moves all of her forward, so you still see her knees
#define CROUCH_BACK    0.38f    // and back
#define CROUCH_LEAN    1.00f    // how far she leans forward, in radians
#define BLEND_SPEED    12.0f    // how fast one pose turns into another

static Rig     body;
static Vector3 step;               // smoothed ground speed, seen from her: x = left, z = forward
static float   air;                // 0 = on the ground, 1 = jumping
static float   phase;              // walk cycle

// ---------- Loading ----------

void InitPlayerBody()
{
    if (LoadRig(&body, BODY_PATH)) ApplyFog(&body.model);
}

void UnloadPlayerBody()
{
    UnloadRig(&body);
}

// ---------- The pose ----------

// 0 = standing, 1 = all the way down
float CrouchAmount(Player *p)
{
    return Clamp((EYE_HEIGHT - p->eyeHeight) / CROUCH_DEPTH, 0.0f, 1.0f);
}

// How far a foot goes to the front and to the back. Smaller steps while crouching.
float StrideSize(float speed, float crouch)
{
    return (STRIDE + STRIDE_SPEED * speed) * (1.0f - 0.35f * crouch);
}

// 0 = standing still, 1 = walking. A bit less when she runs, crouches or jumps.
float SwayAmount(float speed, float crouch, float run)
{
    return HIP_SWAY * Clamp(speed / 2.0f, 0.0f, 1.0f) * (1.0f - 0.35f * run) * (1.0f - 0.6f * crouch) * (1.0f - air);
}

// crouch and run go from 0 to 1
void PoseTorso(float crouch, float run, float sway)
{
    int hips = RigBone(&body, "Hips"), spine = RigBone(&body, "Spine");
    float down = crouch * CROUCH_HIPS + run * 0.10f + run * sinf(phase) * sinf(phase) * HIP_BOUNCE;
    float lean = crouch * CROUCH_LEAN + run * 0.10f;
    Vector3 xAxis = { 1, 0, 0 }, yAxis = { 0, 1, 0 }, zAxis = { 0, 0, 1 };

    // Above 0 she stands on her left leg, below 0 on her right leg
    float weight = -cosf(phase) * sway;
    float turn   = -sinf(phase) * sway * SWAY_TURN;     // the hip goes forward together with its leg

    // The hips only lean a little, the back bends the rest of the way
    Quaternion hipTurn = QuaternionFromAxisAngle(xAxis, lean * 0.45f);
    hipTurn = QuaternionMultiply(QuaternionFromAxisAngle(zAxis, weight * SWAY_TILT), hipTurn);
    hipTurn = QuaternionMultiply(QuaternionFromAxisAngle(yAxis, turn), hipTurn);
    Vector3 to = Vector3Add(BindPos(&body, hips), (Vector3){ weight * SWAY_SIDE, -down, -crouch * CROUCH_BACK });
    SetJoint(&body, hips, (Joint){ hipTurn, BindPos(&body, hips), to });

    // Her upper body stays calm and only turns a little the other way
    Quaternion backTurn = QuaternionMultiply(QuaternionFromAxisAngle(yAxis, turn * -0.4f), QuaternionFromAxisAngle(xAxis, lean));
    Vector3 waist = Moved(body.joints[hips], BindPos(&body, spine));
    SetJoint(&body, spine, (Joint){ backTurn, BindPos(&body, spine), waist });
}

void PoseLeg(int side, float speed, float crouch, float sway)
{
    float cycle  = phase + (side > 0 ? 0.0f : PI);
    float moving = Clamp(speed / 2.0f, 0.0f, 1.0f) * (1.0f - air);
    float size   = StrideSize(speed, crouch) * moving;
    float lift   = fmaxf(0.0f, cosf(cycle)) * STEP_LIFT * moving * Clamp(0.4f + speed / FULL_RUN, 0.0f, 1.0f);
    lift *= 1.0f - 0.5f * crouch;

    Vector3 dir   = (speed > 0.01f) ? Vector3Scale(step, 1.0f / speed) : (Vector3){ 0 };
    Vector3 ankle = BindPos(&body, SideBone(&body, side, "Foot"));
    ankle.x *= 0.75f - 0.30f * Clamp(sway, 0.0f, 1.0f);                   // feet closer together, almost in one line when she walks
    ankle    = Vector3Add(ankle, Vector3Scale(dir, sinf(cycle) * size));
    ankle.z += (1.0f - moving) * side * (0.06f + crouch * 0.12f) + air * side * 0.18f;
    ankle.z -= crouch * 0.10f;
    ankle.y += lift + air * (side > 0 ? 0.35f : 0.18f);

    int thigh = SideBone(&body, side, "UpLeg");
    Vector3    hip    = Moved(body.joints[RigBone(&body, "Hips")], BindPos(&body, thigh));
    Vector3    kneeTo = { side * 0.12f, 0.0f, 1.0f };                      // knees bend to the front
    Quaternion foot   = QuaternionFromAxisAngle((Vector3){ 1, 0, 0 }, lift * 1.6f + air * 0.5f);
    PlaceLimb(&body, thigh, SideBone(&body, side, "Leg"), SideBone(&body, side, "Foot"), hip, ankle, kneeTo, foot);
}

void PoseArm(int side, float run)
{
    int arm = SideBone(&body, side, "Arm"), forearm = SideBone(&body, side, "ForeArm"), hand = SideBone(&body, side, "Hand");
    float swing = -sinf(phase + (side > 0 ? 0.0f : PI)) * run * ARM_SWING;    // opposite to the leg

    Vector3 shoulder = Moved(body.joints[SideBone(&body, side, "Shoulder")], BindPos(&body, arm));
    Vector3 upperDir = { side * (0.22f + air * 0.35f), -1.0f, swing - run * 0.15f * ARM_BEND };
    Vector3 lowerDir = { side * 0.16f, -1.0f + run * 0.65f * ARM_BEND, 0.22f + run * 0.80f * ARM_BEND + swing * 0.5f };

    PointBone(&body, arm, forearm, shoulder, upperDir);
    Vector3 elbow = Moved(body.joints[arm], BindPos(&body, forearm));
    PointBone(&body, forearm, hand, elbow, lowerDir);
}

void UpdatePlayerBody(Player *p, float dt)
{
    if (!body.joints) return;

    // Her speed, seen from her own direction
    float s = sinf(p->yaw), c = cosf(p->yaw);
    Vector3 want = { p->velocity.x * c - p->velocity.z * s, 0.0f, p->velocity.x * s + p->velocity.z * c };
    want = Vector3Scale(want, 1.0f / BODY_SIZE);   // bigger legs need fewer steps

    float blend = Clamp(BLEND_SPEED * dt, 0.0f, 1.0f);
    step = Vector3Lerp(step, want, blend);
    air  = Lerp(air, p->isGrounded ? 0.0f : 1.0f, blend);

    float speed  = Vector3Length(step);
    float run    = Clamp(speed / FULL_RUN, 0.0f, 1.0f);
    float crouch = CrouchAmount(p);
    phase = fmodf(phase + speed / StrideSize(speed, crouch) * dt, 2 * PI);

    float sway = SwayAmount(speed, crouch, run);
    PoseTorso(crouch, run, sway);
    for (int side = -1; side <= 1; side += 2) {
        PoseLeg(side, speed, crouch, sway);
        PoseArm(side, run);
    }
    ApplyRig(&body);
}

// ---------- Drawing ----------

void DrawPlayerBody(Player *p)
{
    if (!body.joints || CutscenePlaying() || IsDead() || DevMode()) return;

    float down = Clamp(-p->pitch / 1.5f, 0.0f, 1.0f);
    float run  = Clamp(Vector3Length(step) / FULL_RUN, 0.0f, 1.0f);
    float back = BODY_BACK + BODY_BACK_DOWN * down + BODY_BACK_RUN * run - CROUCH_FORWARD * CrouchAmount(p);
    Vector3 pos = { p->camera.position.x - sinf(p->yaw) * back, p->camera.position.y - p->eyeHeight,
                    p->camera.position.z - cosf(p->yaw) * back };
    Matrix place = MatrixMultiply(MatrixScale(BODY_SIZE, BODY_SIZE, BODY_SIZE), MatrixRotateY(p->yaw));
    place = MatrixMultiply(place, MatrixTranslate(pos.x, pos.y, pos.z));

    for (int i = 0; i < body.model.meshCount; i++) {
        if (i == body.armsMesh && HeldItem() >= 0) continue;   // the hands that hold the gun are drawn in viewmodel.c
        DrawMesh(body.model.meshes[i], body.model.materials[body.model.meshMaterial[i]], place);
    }
}