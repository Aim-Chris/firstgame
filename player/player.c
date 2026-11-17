#include <math.h>
#include "player.h"
#include <world/world.h>

#define SPEED       10.0f
#define MOUSE_SENS  0.003f
#define GRAVITY    -20.0f
#define JUMP_FORCE  8.0f
#define PLAYER_RADIUS 0.5f


Player InitPlayer(void)
{
    Player p = { 0 };
    p.camera.position   = (Vector3){ 0.0f, EYE_HEIGHT, 4.0f };
    p.camera.target     = (Vector3){ 0.0f, EYE_HEIGHT, 0.0f };
    p.camera.up         = (Vector3){ 0.0f, 1.0f, 0.0f };
    p.camera.fovy       = 60.0f;
    p.camera.projection = CAMERA_PERSPECTIVE;
    p.isGrounded = true;
    return p;
}

void UpdateLook(Player *p)
{
    Vector2 mouseDelta = GetMouseDelta();
    p->yaw   -= mouseDelta.x * MOUSE_SENS;
    p->pitch -= mouseDelta.y * MOUSE_SENS;

    if (p->pitch >  1.5f) p->pitch =  1.5f;
    if (p->pitch < -1.5f) p->pitch = -1.5f;
}

Vector3 GetForward(Player *p)
{
    return (Vector3){
        cosf(p->pitch) * sinf(p->yaw),
        sinf(p->pitch),
        cosf(p->pitch) * cosf(p->yaw)
    };
}

static bool IsBlocked(float x, float z)
{
    return BuildingBlocks(x, z, PLAYER_RADIUS) || CarBlocks(x, z, PLAYER_RADIUS);
}

void UpdateMovement(Player *p, Vector3 forward, float dt)
{
    Vector3 move = { 0 };

    if (IsKeyDown(KEY_W)) { move.x += forward.x; move.z += forward.z; }
    if (IsKeyDown(KEY_S)) { move.x -= forward.x; move.z -= forward.z; }
    if (IsKeyDown(KEY_A)) { move.x += forward.z; move.z -= forward.x; }
    if (IsKeyDown(KEY_D)) { move.x -= forward.z; move.z += forward.x; }

    float length = sqrtf(move.x*move.x + move.z*move.z);
    if (length > 0.0f) {
        move.x = (move.x / length) * SPEED;
        move.z = (move.z / length) * SPEED;
    }

    float nextX = p->camera.position.x + move.x * dt;
    if (!IsBlocked(nextX, p->camera.position.z))
        p->camera.position.x = nextX;

    float nextZ = p->camera.position.z + move.z * dt;
    if (!IsBlocked(p->camera.position.x, nextZ))
        p->camera.position.z = nextZ;
    
}

void UpdateVertical(Player *p, float dt)
{
    if (IsKeyPressed(KEY_SPACE) && p->isGrounded) {
        p->velocity.y = JUMP_FORCE;
        p->isGrounded = false;
    }

    p->velocity.y += GRAVITY * dt;
    p->camera.position.y += p->velocity.y * dt;

    if (p->camera.position.y < EYE_HEIGHT) {
        p->camera.position.y = EYE_HEIGHT;
        p->velocity.y = 0.0f;
        p->isGrounded = true;
    }
}

void UpdateCameraTarget(Player *p, Vector3 forward)
{
    p->camera.target = (Vector3){
        p->camera.position.x + forward.x,
        p->camera.position.y + forward.y,
        p->camera.position.z + forward.z
    };
}

void UpdatePlayer(Player *p, float dt)
{
    UpdateLook(p);
    Vector3 forward = GetForward(p);
    UpdateMovement(p, forward, dt);
    UpdateVertical(p, dt);
    UpdateCameraTarget(p, forward);
}

#define HUD_FONT    20
#define HUD_PAD     10
#define HUD_MARGIN  10
#define HUD_LINE    26

void DrawPlayerCoords(Player *p)
{
    const char *labels[3] = { "X", "Y", "Z" };
    float       values[3] = { p->camera.position.x,
                              p->camera.position.y - EYE_HEIGHT,   // feet, not eyes
                              p->camera.position.z };
    Color       colors[3] = { RED, GREEN, SKYBLUE };

    // Fixed width from the widest possible line, so the box doesn't jitter
    int w = MeasureText("X: -000.0", HUD_FONT) + HUD_PAD * 2;
    int h = HUD_LINE * 3 + HUD_PAD * 2 - (HUD_LINE - HUD_FONT);
    int x = GetScreenWidth() - w - HUD_MARGIN;
    int y = HUD_MARGIN;

    DrawRectangle(x, y, w, h, Fade(BLACK, 0.55f));
    DrawRectangleLines(x, y, w, h, Fade(WHITE, 0.4f));

    for (int i = 0; i < 3; i++)
        DrawText(TextFormat("%s: %.1f", labels[i], values[i]),
                 x + HUD_PAD, y + HUD_PAD + i * HUD_LINE, HUD_FONT, colors[i]);
}