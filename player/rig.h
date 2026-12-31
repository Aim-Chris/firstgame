#pragma once
#include <raylib.h>

// A model with a skeleton that is posed by code instead of by animation clips.
// x = left, y = up, z = forward.

// One moved part of the skeleton: turned around "from", then moved so "from" lands on "to"
typedef struct {
    Quaternion turn;
    Vector3    from, to;
} Joint;

typedef struct {
    Model          model;
    ModelAnimation pose;       // one frame, written new every time
    Joint         *joints;     // one for every bone
    int            armsMesh;   // the arms are their own mesh
} Rig;

bool    LoadRig(Rig *r, const char *path);
void    UnloadRig(Rig *r);
int     RigBone(Rig *r, const char *name);
int     SideBone(Rig *r, int side, const char *name);     // side: 1 = left, -1 = right
Vector3 BindPos(Rig *r, int bone);                        // where the joint is before any posing
Vector3 Moved(Joint j, Vector3 point);
void    SetJoint(Rig *r, int bone, Joint j);              // every bone under this one follows along
void    PlaceLimb(Rig *r, int upper, int lower, int end,  // bends an arm or a leg so the end reaches the target
                  Vector3 start, Vector3 target, Vector3 bendTo, Quaternion endTurn);
void    PointBone(Rig *r, int bone, int child, Vector3 start, Vector3 dir);
void    ApplyRig(Rig *r);                                 // call once when all joints are set