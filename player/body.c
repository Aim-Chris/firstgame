#include <raylib.h>
#include <raymath.h>
#include <string.h>
#include <world/world.h>
#include <items/item.h>
#include <cutscene/cutscene.h>
#include <player/health.h>
#include <player/dev.h>
#include <player/body.h>

#define ARM_SWING      0.25f    // how much her arms swing when she moves, 0 = not at all
#define BODY_PATH      "assets/player/mc_body.glb"
#define BODY_SIZE      1.3f     // how big she is
#define BODY_BACK      0.22f    // how far she stands behind the camera, so her chest isn't in the way
#define BODY_BACK_DOWN 0.14f    // and this much more when you look straight down
#define BODY_BACK_RUN  0.16f    // and this much more at full speed, because she leans forward
#define STRIDE         0.30f    // step size standing still, grows with the speed
#define STRIDE_SPEED   0.045f
#define STEP_LIFT      0.38f    // how high the feet come up
#define FULL_RUN       10.0f    // speed at which she really runs
#define CROUCH_DEPTH   0.90f    // how far the camera drops when you crouch
#define CROUCH_HIPS    0.58f    // how far her hips go down
#define CROUCH_FORWARD 0.07f    // moves all of her forward, so you still see her knees
#define CROUCH_BACK    0.38f    // and back
#define CROUCH_LEAN    1.00f    // how far she leans forward, in radians
#define BLEND_SPEED    12.0f    // how fast one pose turns into another
#define HIP_BOUNCE     0.01f    // how much her hips go up and down when she runs, 0 = not at all

// One moved part of the skeleton: turned around "from", then moved so "from" lands on "to"
typedef struct {
    Quaternion turn;
    Vector3    from, to;
} Joint;

static Model          body;
static ModelAnimation pose;        // one frame, written new every time
static Joint         *joints;      // one for every bone
static int            armsMesh;    // the arms are their own mesh, hidden while you hold a gun

static Vector3 step;               // smoothed ground speed, seen from her: x = left, z = forward
static float   air;                // 0 = on the ground, 1 = jumping
static float   phase;              // walk cycle

// ---------- Loading ----------

int FindBone(const char *name)
{
    for (int i = 0; i < body.boneCount; i++)
        if (strcmp(body.bones[i].name, name) == 0) return i;
    return 0;
}

int SideBone(int side, const char *name)
{
    return FindBone(TextFormat("%s%s", side > 0 ? "Left" : "Right", name));
}

void InitPlayerBody()
{
    body = LoadModel(BODY_PATH);
    if (body.boneCount == 0) {
        TraceLog(LOG_WARNING, "Could not load the player body: %s", BODY_PATH);
        return;
    }
    ApplyFog(&body);

    pose.boneCount     = body.boneCount;
    pose.frameCount    = 1;
    pose.bones         = body.bones;
    pose.framePoses    = MemAlloc(sizeof(Transform *));
    pose.framePoses[0] = MemAlloc(body.boneCount * sizeof(Transform));
    joints             = MemAlloc(body.boneCount * sizeof(Joint));

    for (int i = 1; i < body.meshCount; i++)
        if (body.meshes[i].vertexCount < body.meshes[armsMesh].vertexCount) armsMesh = i;
}

void UnloadPlayerBody()
{
    if (body.boneCount > 0) {
        MemFree(pose.framePoses[0]);
        MemFree(pose.framePoses);
        MemFree(joints);
    }
    UnloadModel(body);
    body = (Model){ 0 };
}

// ---------- Moving bones ----------

Vector3 BindPos(int bone)
{
    return body.bindPose[bone].translation;
}

Vector3 Moved(Joint j, Vector3 point)
{
    return Vector3Add(Vector3RotateByQuaternion(Vector3Subtract(point, j.from), j.turn), j.to);
}

// Every bone under this one follows along
void SetJoint(int bone, Joint j)
{
    joints[bone] = j;
    for (int i = bone + 1; i < body.boneCount; i++) {
        for (int up = body.bones[i].parent; up >= 0; up = body.bones[up].parent) {
            if (up == bone) { joints[i] = j; break; }
        }
    }
}

// Turns a bone so that the next joint, "child", ends up in the direction "dir"
void PointBone(int bone, int child, Vector3 start, Vector3 dir)
{
    Vector3 bindDir = Vector3Normalize(Vector3Subtract(BindPos(child), BindPos(bone)));
    SetJoint(bone, (Joint){ QuaternionFromVector3ToVector3(bindDir, Vector3Normalize(dir)), BindPos(bone), start });
}

// Bends the leg so the ankle reaches the target, with the knee to the front
void PlaceLeg(int side, Vector3 ankle, float footTilt)
{
    int thigh = SideBone(side, "UpLeg"), shin = SideBone(side, "Leg"), foot = SideBone(side, "Foot");
    Vector3 hip = Moved(joints[FindBone("Hips")], BindPos(thigh));

    float upper = Vector3Distance(BindPos(thigh), BindPos(shin));
    float lower = Vector3Distance(BindPos(shin), BindPos(foot));
    Vector3 dir = Vector3Subtract(ankle, hip);
    float   len = Clamp(Vector3Length(dir), 0.1f, (upper + lower) * 0.995f);
    dir = Vector3Normalize(dir);

    // Law of cosines: how far down the line the knee is, and how far it sticks out
    float along = (upper * upper - lower * lower + len * len) / (2 * len);
    float out   = sqrtf(fmaxf(0.0f, upper * upper - along * along));
    Vector3 front = { side * 0.12f, 0.0f, 1.0f };
    front = Vector3Normalize(Vector3Subtract(front, Vector3Scale(dir, Vector3DotProduct(front, dir))));

    Vector3 knee = Vector3Add(hip, Vector3Add(Vector3Scale(dir, along), Vector3Scale(front, out)));
    ankle = Vector3Add(hip, Vector3Scale(dir, len));

    PointBone(thigh, shin, hip, Vector3Subtract(knee, hip));
    PointBone(shin, foot, knee, Vector3Subtract(ankle, knee));
    SetJoint(foot, (Joint){ QuaternionFromAxisAngle((Vector3){ 1, 0, 0 }, footTilt), BindPos(foot), ankle });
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

// crouch and run go from 0 to 1
void PoseTorso(float crouch, float run)
{
    int hips = FindBone("Hips"), spine = FindBone("Spine");
    float down = crouch * CROUCH_HIPS + run * 0.10f + run * sinf(phase) * sinf(phase) * HIP_BOUNCE;
    float lean = crouch * CROUCH_LEAN + run * 0.10f;
    Vector3 side = { 1, 0, 0 };

    // The hips only tilt a little, the back bends the rest of the way
    Vector3 to = Vector3Add(BindPos(hips), (Vector3){ 0.0f, -down, -crouch * CROUCH_BACK });
    SetJoint(hips, (Joint){ QuaternionFromAxisAngle(side, lean * 0.45f), BindPos(hips), to });
    Vector3 waist = Moved(joints[hips], BindPos(spine));
    SetJoint(spine, (Joint){ QuaternionFromAxisAngle(side, lean), BindPos(spine), waist });
}

void PoseLeg(int side, float speed, float crouch)
{
    float cycle  = phase + (side > 0 ? 0.0f : PI);
    float moving = Clamp(speed / 2.0f, 0.0f, 1.0f) * (1.0f - air);
    float size   = StrideSize(speed, crouch) * moving;
    float lift   = fmaxf(0.0f, cosf(cycle)) * STEP_LIFT * moving * Clamp(0.4f + speed / FULL_RUN, 0.0f, 1.0f);
    lift *= 1.0f - 0.5f * crouch;

    Vector3 dir   = (speed > 0.01f) ? Vector3Scale(step, 1.0f / speed) : (Vector3){ 0 };
    Vector3 ankle = BindPos(SideBone(side, "Foot"));
    ankle.x *= 0.75f;                                                     // feet a bit closer together
    ankle    = Vector3Add(ankle, Vector3Scale(dir, sinf(cycle) * size));
    ankle.z += (1.0f - moving) * side * (0.06f + crouch * 0.12f) + air * side * 0.18f;
    ankle.z -= crouch * 0.10f;
    ankle.y += lift + air * (side > 0 ? 0.35f : 0.18f);

    PlaceLeg(side, ankle, lift * 1.6f + air * 0.5f);
}

void PoseArm(int side, float run)
{
    int arm = SideBone(side, "Arm"), forearm = SideBone(side, "ForeArm"), hand = SideBone(side, "Hand");
    float swing = -sinf(phase + (side > 0 ? 0.0f : PI)) * run * ARM_SWING;    // opposite to the leg

    Vector3 shoulder = Moved(joints[SideBone(side, "Shoulder")], BindPos(arm));
    Vector3 upperDir = { side * (0.22f + air * 0.35f), -1.0f, swing - run * 0.15f };
    Vector3 lowerDir = { side * 0.05f, -1.0f + run * 0.65f, 0.22f + run * 0.80f + swing * 0.5f };

    PointBone(arm, forearm, shoulder, upperDir);
    Vector3 elbow = Moved(joints[arm], BindPos(forearm));
    PointBone(forearm, hand, elbow, lowerDir);
}

void ApplyPose()
{
    for (int i = 0; i < body.boneCount; i++) {
        Transform *t = &pose.framePoses[0][i];
        t->translation = Moved(joints[i], BindPos(i));
        t->rotation    = QuaternionMultiply(joints[i].turn, body.bindPose[i].rotation);
        t->scale       = body.bindPose[i].scale;
    }
    UpdateModelAnimation(body, pose, 0);
}

void UpdatePlayerBody(Player *p, float dt)
{
    if (body.boneCount == 0) return;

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

    PoseTorso(crouch, run);
    for (int side = -1; side <= 1; side += 2) {
        PoseLeg(side, speed, crouch);
        PoseArm(side, run);
    }
    ApplyPose();
}

// ---------- Drawing ----------

void DrawPlayerBody(Player *p)
{
    if (body.boneCount == 0 || CutscenePlaying() || IsDead() || DevMode()) return;

    float down = Clamp(-p->pitch / 1.5f, 0.0f, 1.0f);
    float run  = Clamp(Vector3Length(step) / FULL_RUN, 0.0f, 1.0f);
    float back = BODY_BACK + BODY_BACK_DOWN * down + BODY_BACK_RUN * run - CROUCH_FORWARD * CrouchAmount(p);
    Vector3 pos = { p->camera.position.x - sinf(p->yaw) * back, p->feetY,
                    p->camera.position.z - cosf(p->yaw) * back };
    Matrix place = MatrixMultiply(MatrixScale(BODY_SIZE, BODY_SIZE, BODY_SIZE), MatrixRotateY(p->yaw));
    place = MatrixMultiply(place, MatrixTranslate(pos.x, pos.y, pos.z));

    for (int i = 0; i < body.meshCount; i++) {
        if (i == armsMesh && HeldItem() >= 0) continue;   // the gun has its own arms
        DrawMesh(body.meshes[i], body.materials[body.meshMaterial[i]], place);
    }
}