#pragma once
#include <raylib.h>

// Collision with the real shape of every model: walls, floors, roofs, fences and stairs.

#define STEP_HEIGHT 0.55f   // ledges up to this height are walked up like stairs

// Building the world
void ClearCollision();
void AddModelCollision(const char *path, Model model, Vector3 pos, float yaw, float scale);

// Moving around. pos is at the feet, and the body is a cylinder.
// Slides along walls, and walks up and down stairs when it's on the ground.
// Returns true if something was in the way.
bool  MoveBody(Vector3 *pos, float dx, float dz, float radius, float height, bool onGround);
bool  BodyHits(Vector3 pos, float radius, float height);     // is there room for a body here?
float GroundAt(float x, float z, float highest);             // the highest floor that isn't above "highest"

float RayHitsWorld(Ray ray, float range);                    // how far until it hits something
void  DrawCollision(Vector3 center);                         // debug view (G key)

// Where the points of a drawn model end up in the world
Matrix ModelWorldMatrix(Model model, Vector3 pos, float yaw, float scale);