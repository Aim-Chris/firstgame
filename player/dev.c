#include <raylib.h>
#include <raymath.h>
#include <enemies/enemy.h>
#include <player/dev.h>

#define FLY_SPEED       40.0f    // the player normally runs at 10
#define FLY_FAST_SPEED  120.0f   // hold Left Shift

// From player.c
void    UpdateLook(Player *p);
Vector3 GetForward(Player *p);

static bool devMode;

bool DevMode()
{
    return devMode;
}

void ToggleDevMode(Player *p)
{
    devMode = !devMode;
    p->velocity   = (Vector3){ 0 };
    p->isGrounded = false;          // when it's turned off, you fall back down

    if (devMode) StopEnemies();
    else         StartEnemies();    // all of them, back in their places
}

// WASD moves flat, Space goes up and Ctrl goes down
Vector3 FlyDirection(Player *p)
{
    float   s = sinf(p->yaw), c = cosf(p->yaw);
    Vector3 dir = { 0 };

    if (IsKeyDown(KEY_W)) { dir.x += s; dir.z += c; }
    if (IsKeyDown(KEY_S)) { dir.x -= s; dir.z -= c; }
    if (IsKeyDown(KEY_A)) { dir.x += c; dir.z -= s; }
    if (IsKeyDown(KEY_D)) { dir.x -= c; dir.z += s; }
    if (IsKeyDown(KEY_SPACE))        dir.y += 1.0f;
    if (IsKeyDown(KEY_LEFT_CONTROL)) dir.y -= 1.0f;
    return Vector3Normalize(dir);
}

void UpdateDevMode(Player *p, float dt)
{
    UpdateLook(p);

    float   speed = IsKeyDown(KEY_LEFT_SHIFT) ? FLY_FAST_SPEED : FLY_SPEED;
    Vector3 move  = Vector3Scale(FlyDirection(p), speed * dt);

    p->eyeHeight = EYE_HEIGHT;
    p->feetY     = fmaxf(0.0f, p->feetY + move.y);   // not below the ground
    p->camera.position.x += move.x;
    p->camera.position.z += move.z;
    p->camera.position.y  = p->feetY + p->eyeHeight;
    p->camera.target      = Vector3Add(p->camera.position, GetForward(p));
}

void DrawDevMode()
{
    if (devMode) DrawText("DEV MODE - F1 to turn off", 10, 70, 20, ORANGE);
}