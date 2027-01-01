#pragma once
#include <raylib.h>
#include <player/rig.h>
#include <world/her_car.h>

// The people in the cutscene. A pose only says where the hips, hands and feet are,
// the arms and legs follow. Two poses can be mixed, so she can go from one to the other.
// Everything is in the person's own space: x = left, y = up, z = forward.

#define PERSON_SIZE 0.77f     // makes them 1.68 m tall

typedef struct {
    Vector3 hips;
    float   face;             // the whole body turned to the left, in radians
    float   lean;             // forward, in radians
    float   turn;             // the upper body to the left, in radians
    float   tilt;             // the upper body leans over to the right, in radians
    Vector3 hand[2], foot[2]; // 0 = left, 1 = right
    Vector3 elbow[2];         // where the elbows point
    Vector3 knee[2];
    float   footTurn[2];      // to the left, in radians
    float   headTurn;         // to the left, in radians
    float   headDown;
    float   handsIn;          // bends the wrists so the hands point to each other, in radians
} Pose;

Pose StandPose(float time);                          // breathes a little
Pose TalkPose(float time, float loud);               // small movements with the hands and the head
Pose WavePose(Pose p, float time);                   // waves with her right hand, the rest of her does what p says
Pose MovePose(Pose p, Vector3 by, float face);       // turns the whole pose around her feet, then moves it
Pose GetInPose(float time, CarPose car);             // opens the door, sits down and closes it. Use SeatMatrix
float GetInDoor(float time);                         // how far the door is open during that
#define GET_IN_TIME 5.4f
Pose WalkPose(float distance);                       // how far she has walked, in meters
Pose DrivePose(float time, float steer);             // to be placed with SeatMatrix
Pose MixPose(Pose a, Pose b, float t);

Matrix PersonMatrix(Vector3 feet, float yaw, float size);
Matrix SeatMatrix(CarPose car);                      // for somebody who sits behind the wheel
Matrix MixMatrix(Matrix a, Matrix b, float t);

void SetPose(Rig *r, Pose p);
void DrawPerson(Rig *r, Matrix place, Shader shader);