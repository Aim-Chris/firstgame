#pragma once
#include <raylib.h>

#define EYE_HEIGHT 2.0f

typedef struct {
    Camera3D camera;
    Vector3 velocity;
    float yaw;
    float pitch;
    bool isGrounded;
} Player;

Player InitPlayer(void);
void UpdatePlayer(Player *p, float dt);
void DrawPlayerCoords(Player *p);