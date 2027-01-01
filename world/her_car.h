#pragma once
#include <raylib.h>

// Lumina's car. It ends up in the town, out of gas, and the cutscene drives it.

typedef struct {
    Vector3 pos;       // on the ground, between the wheels
    float   yaw;       // radians: 0 points along +z
    float   size;      // 1 = as big as a real car, in meters
    float   door;      // the driver's door: 0 = closed, 1 = open
    float   steer;     // how far the wheel is turned, in radians. Above 0 is left
    float   roll;      // how far the tires have turned, in radians
} CarPose;

extern CarPose herCar;      // where the car in the town is right now

void InitHerCar();
void ParkHerCar();          // back to its place in the town
void DrawHerCar();
void UnloadHerCar();

Vector3 DoorPoint(CarPose c, Vector3 point);             // where a point of the closed door is right now, in the car's space
Matrix CarMatrix(CarPose c);                             // from the car's own space to the world
void   DrawCarPose(CarPose c, Shader shader);            // everything but the windows
void   DrawCarGlass(CarPose c, Shader shader);           // draw this last, it's see-through