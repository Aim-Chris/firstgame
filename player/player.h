#pragma once
#include <raylib.h>

typedef struct {
    Camera3D camera;
    Vector3 velocity;
    float yaw;
    float pitch;
    bool isGrounded;
} Player;

Player InitPlayer(void);
void UpdatePlayer(Player *p, float dt);