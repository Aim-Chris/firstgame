#include <raylib.h>
#include <raymath.h>
#include <string.h>
#include <player/rig.h>

// ---------- Loading ----------

bool LoadRig(Rig *r, const char *path)
{
    *r = (Rig){ 0 };
    r->model = LoadModel(path);
    int bones = r->model.boneCount;
    if (bones == 0) {
        TraceLog(LOG_WARNING, "Could not load a skeleton from: %s", path);
        return false;
    }

    r->pose.boneCount     = bones;
    r->pose.frameCount    = 1;
    r->pose.bones         = r->model.bones;
    r->pose.framePoses    = MemAlloc(sizeof(Transform *));
    r->pose.framePoses[0] = MemAlloc(bones * sizeof(Transform));
    r->joints             = MemAlloc(bones * sizeof(Joint));
    for (int i = 0; i < bones; i++) r->joints[i].turn = QuaternionIdentity();

    for (int i = 1; i < r->model.meshCount; i++)
        if (r->model.meshes[i].vertexCount < r->model.meshes[r->armsMesh].vertexCount) r->armsMesh = i;
    return true;
}

void UnloadRig(Rig *r)
{
    if (r->joints) {
        MemFree(r->pose.framePoses[0]);
        MemFree(r->pose.framePoses);
        MemFree(r->joints);
    }
    if (r->model.meshCount > 0) UnloadModel(r->model);
    *r = (Rig){ 0 };
}

// ---------- Bones ----------

int RigBone(Rig *r, const char *name)
{
    for (int i = 0; i < r->model.boneCount; i++)
        if (strcmp(r->model.bones[i].name, name) == 0) return i;
    return 0;
}

int SideBone(Rig *r, int side, const char *name)
{
    return RigBone(r, TextFormat("%s%s", side > 0 ? "Left" : "Right", name));
}

Vector3 BindPos(Rig *r, int bone)
{
    return r->model.bindPose[bone].translation;
}

Vector3 Moved(Joint j, Vector3 point)
{
    return Vector3Add(Vector3RotateByQuaternion(Vector3Subtract(point, j.from), j.turn), j.to);
}

void SetJoint(Rig *r, int bone, Joint j)
{
    r->joints[bone] = j;
    for (int i = bone + 1; i < r->model.boneCount; i++) {
        for (int up = r->model.bones[i].parent; up >= 0; up = r->model.bones[up].parent) {
            if (up == bone) { r->joints[i] = j; break; }
        }
    }
}

// Turns a bone so that the next joint, "child", ends up in the direction "dir"
void PointBone(Rig *r, int bone, int child, Vector3 start, Vector3 dir)
{
    Vector3 bindDir = Vector3Normalize(Vector3Subtract(BindPos(r, child), BindPos(r, bone)));
    SetJoint(r, bone, (Joint){ QuaternionFromVector3ToVector3(bindDir, Vector3Normalize(dir)), BindPos(r, bone), start });
}

void PlaceLimb(Rig *r, int upper, int lower, int end, Vector3 start, Vector3 target, Vector3 bendTo, Quaternion endTurn)
{
    float a = Vector3Distance(BindPos(r, upper), BindPos(r, lower));
    float b = Vector3Distance(BindPos(r, lower), BindPos(r, end));
    Vector3 dir = Vector3Subtract(target, start);
    float   len = Clamp(Vector3Length(dir), 0.1f, (a + b) * 0.995f);
    dir = Vector3Normalize(dir);

    // Law of cosines: how far down the line the knee or elbow is, and how far it sticks out
    float along = (a * a - b * b + len * len) / (2 * len);
    float out   = sqrtf(fmaxf(0.0f, a * a - along * along));
    bendTo = Vector3Normalize(Vector3Subtract(bendTo, Vector3Scale(dir, Vector3DotProduct(bendTo, dir))));

    Vector3 middle = Vector3Add(start, Vector3Add(Vector3Scale(dir, along), Vector3Scale(bendTo, out)));
    target = Vector3Add(start, Vector3Scale(dir, len));

    PointBone(r, upper, lower, start, Vector3Subtract(middle, start));
    PointBone(r, lower, end, middle, Vector3Subtract(target, middle));
    SetJoint(r, end, (Joint){ endTurn, BindPos(r, end), target });
}

void ApplyRig(Rig *r)
{
    for (int i = 0; i < r->model.boneCount; i++) {
        Transform *t = &r->pose.framePoses[0][i];
        t->translation = Moved(r->joints[i], BindPos(r, i));
        t->rotation    = QuaternionMultiply(r->joints[i].turn, r->model.bindPose[i].rotation);
        t->scale       = r->model.bindPose[i].scale;
    }
    UpdateModelAnimation(r->model, r->pose, 0);
}