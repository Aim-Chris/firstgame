#pragma once
#include <raylib.h>

#define EYE_HEIGHT 2.0f   // standing eye height above the feet

typedef struct {
    Camera3D camera;
    Vector3 velocity;     // x and z = ground speed, y = vertical speed
    float yaw;
    float pitch;
    float feetY;          // height of the player's feet
    float eyeHeight;      // current eye height (shrinks while crouching)
    bool crouching;
    bool isGrounded;
} Player;

Player InitPlayer(void);
void UpdatePlayer(Player *p, float dt);
void DrawPlayerCoords(Player *p);