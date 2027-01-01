#pragma once
#include <raylib.h>
#include <world/her_car.h>

// Moves her car along a line of points, and the sounds it makes.

// Puts the car "distance" meters along the road that goes through the points
void DriveAlong(CarPose *car, const Vector2 *points, int count, float distance, float ground);

Vector2 PointOnRoad(const Vector2 *points, int count, float distance);      // also good for people

void LoadCarSounds();
void UnloadCarSounds();
void StopCarSounds();
void UpdateCarSounds();                      // every frame, or the engine goes quiet
void SetEngine(float volume, float pitch);   // volume 0 = off
void SetParty(float volume);                 // the music from inside the house
void SetRadio(float volume);                 // the song in the car. Starts when the volume goes above 0
void PlayCarStart();
void PlayCarStall();
void PlayCarDoor(bool open);