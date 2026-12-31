#include <math.h>
#include <world/world.h>
#include "player.h"
#include <settings/settings.h>

// Speeds, in world units per second
#define RUN_SPEED       10.0f
#define WALK_SPEED       4.0f   // hold Left Shift
#define CROUCH_SPEED     3.4f   // hold Left Ctrl

// Source-engine style feel
#define ACCELERATE      30.0f   // how fast you reach full speed on the ground
#define AIR_ACCELERATE  10.0f
#define AIR_CAP          1.4f   // how fast you can steer from a standstill in the air
#define FRICTION         20.0f   // how fast you slow down on the ground
#define STOP_SPEED       3.4f   // below this speed, friction stops you faster

#define MOUSE_SENS       0.003f
#define GRAVITY         -20.0f
#define JUMP_FORCE       8.0f

#define CROUCH_EYE_HEIGHT 1.1f
#define EYE_ANIM_SPEED   14.0f  // how fast the camera moves between standing and crouching

#define PLAYER_RADIUS    0.5f
#define STAND_BODY       (EYE_HEIGHT + 0.2f)          // how tall you are for the collision
#define CROUCH_BODY      (CROUCH_EYE_HEIGHT + 0.2f)
#define STAIR_SMOOTH     12.0f  // how fast the camera catches up on stairs

#define HUD_FONT    20
#define HUD_PAD     10
#define HUD_MARGIN  10
#define HUD_LINE    26

static float stairLag;   // how far the camera is still behind the feet after a step

Player InitPlayer()
{
    stairLag = 0.0f;
    Player p = { 0 };
    p.feetY      = 0.0f;
    p.eyeHeight  = EYE_HEIGHT;
    p.camera.position   = (Vector3){ 0.0f, EYE_HEIGHT, 4.0f };
    p.camera.target     = (Vector3){ 0.0f, EYE_HEIGHT, 0.0f };
    p.camera.up         = (Vector3){ 0.0f, 1.0f, 0.0f };
    p.camera.fovy = settings.fov;
    p.camera.projection = CAMERA_PERSPECTIVE;
    p.isGrounded = true;
    return p;
}

// ---------- Looking ----------

void UpdateLook(Player *p)
{
    Vector2 mouseDelta = GetMouseDelta();
    p->yaw   -= mouseDelta.x * MOUSE_SENS * settings.sensitivity;
    p->pitch -= mouseDelta.y * MOUSE_SENS * settings.sensitivity;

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

// ---------- Crouch ----------

static void UpdateCrouch(Player *p, float dt)
{
    Vector3 feet = { p->camera.position.x, p->feetY, p->camera.position.z };
    bool noRoom = p->crouching && BodyHits(feet, PLAYER_RADIUS, STAND_BODY);   // something is above your head
    p->crouching = IsKeyDown(KEY_LEFT_CONTROL) || noRoom;

    float target = p->crouching ? CROUCH_EYE_HEIGHT : EYE_HEIGHT;
    float t = EYE_ANIM_SPEED * dt;
    if (t > 1.0f) t = 1.0f;
    p->eyeHeight += (target - p->eyeHeight) * t;   // smooth, not a snap
}

// ---------- Ground and air movement ----------

// The direction the keys are asking for, length 1 (or 0 with no keys)
static Vector3 GetWishDir(Vector3 forward)
{
    Vector3 move = { 0 };

    if (IsKeyDown(KEY_W)) { move.x += forward.x; move.z += forward.z; }
    if (IsKeyDown(KEY_S)) { move.x -= forward.x; move.z -= forward.z; }
    if (IsKeyDown(KEY_A)) { move.x += forward.z; move.z -= forward.x; }
    if (IsKeyDown(KEY_D)) { move.x -= forward.z; move.z += forward.x; }

    float length = sqrtf(move.x * move.x + move.z * move.z);
    if (length > 0.0f) {
        move.x /= length;
        move.z /= length;
    }
    return move;
}

static float GetWishSpeed(Player *p)
{
    if (p->crouching) return CROUCH_SPEED;
    if (IsKeyDown(KEY_LEFT_SHIFT))  return WALK_SPEED;
    return RUN_SPEED;
}

// Slows the player down while on the ground
static void ApplyFriction(Player *p, float dt)
{
    float speed = sqrtf(p->velocity.x * p->velocity.x + p->velocity.z * p->velocity.z);
    if (speed < 0.001f) {
        p->velocity.x = 0.0f;
        p->velocity.z = 0.0f;
        return;
    }

    float control = (speed < STOP_SPEED) ? STOP_SPEED : speed;
    float newSpeed = speed - control * FRICTION * dt;
    if (newSpeed < 0.0f) newSpeed = 0.0f;

    float scale = newSpeed / speed;
    p->velocity.x *= scale;
    p->velocity.z *= scale;
}

// Adds speed toward wishDir, but never past the target speed in that direction.
// "cap" limits the target (used in the air for the limited steering).
static void Accelerate(Player *p, Vector3 wishDir, float wishSpeed,
                       float cap, float accel, float dt)
{
    float target  = (wishSpeed < cap) ? wishSpeed : cap;
    float current = p->velocity.x * wishDir.x + p->velocity.z * wishDir.z;
    float add     = target - current;
    if (add <= 0.0f) return;

    float accelSpeed = accel * wishSpeed * dt;
    if (accelSpeed > add) accelSpeed = add;

    p->velocity.x += accelSpeed * wishDir.x;
    p->velocity.z += accelSpeed * wishDir.z;
}

static void UpdateVelocity(Player *p, Vector3 wishDir, float dt)
{
    float wishSpeed = GetWishSpeed(p);

    if (p->isGrounded) {
        ApplyFriction(p, dt);
        Accelerate(p, wishDir, wishSpeed, wishSpeed, ACCELERATE, dt);
    } else {
        Accelerate(p, wishDir, wishSpeed, AIR_CAP, AIR_ACCELERATE, dt);
    }
}

// ---------- Stairs ----------

// Moves the feet at once, but lets the camera follow smoothly
static void ChangeFeet(Player *p, float feetY)
{
    stairLag += feetY - p->feetY;
    if (stairLag >  1.0f) stairLag =  1.0f;
    if (stairLag < -1.0f) stairLag = -1.0f;
    p->feetY = feetY;
}

static void UpdateStairLag(float dt)
{
    float t = STAIR_SMOOTH * dt;
    stairLag -= stairLag * (t > 1.0f ? 1.0f : t);
}

// ---------- Collision and movement ----------

static float BodyHeight(Player *p)
{
    return p->crouching ? CROUCH_BODY : STAND_BODY;
}

// Slides along walls, and goes up and down stairs while you're on the ground
static void MoveHorizontal(Player *p, float dt)
{
    if (dt <= 0.0f) return;

    Vector3 old = { p->camera.position.x, p->feetY, p->camera.position.z }, pos = old;
    bool touched = MoveBody(&pos, p->velocity.x * dt, p->velocity.z * dt, PLAYER_RADIUS, BodyHeight(p), p->isGrounded);

    p->camera.position.x = pos.x;
    p->camera.position.z = pos.z;
    ChangeFeet(p, pos.y);

    if (touched) {     // keep only the speed along the wall
        float before = sqrtf(p->velocity.x * p->velocity.x + p->velocity.z * p->velocity.z);
        float vx = (pos.x - old.x) / dt, vz = (pos.z - old.z) / dt;
        float after = sqrtf(vx * vx + vz * vz);
        float scale = (after > before && after > 0.0f) ? before / after : 1.0f;
        p->velocity.x = vx * scale;
        p->velocity.z = vz * scale;
    }
}

// ---------- Jumping and gravity ----------

static void UpdateJump(Player *p)
{
    if (IsKeyPressed(KEY_SPACE) && p->isGrounded) {
        p->velocity.y = JUMP_FORCE;
        p->isGrounded = false;
    }
}

static void UpdateGravity(Player *p, float dt)
{
    float x = p->camera.position.x, z = p->camera.position.z;
    float ground = GroundAt(x, z, p->feetY + STEP_HEIGHT);

    // Walked off an edge: you're no longer grounded
    if (p->feetY > ground + 0.01f) p->isGrounded = false;

    p->velocity.y += GRAVITY * dt;
    float next = p->feetY + p->velocity.y * dt;

    if (p->velocity.y > 0.0f) {
        // Going up: stop when your head hits something
        if (BodyHits((Vector3){ x, next, z }, PLAYER_RADIUS * 0.8f, BodyHeight(p))) p->velocity.y = 0.0f;
        else p->feetY = next;
    } else if (next <= ground) {
        if (ground > p->feetY) ChangeFeet(p, ground);
        p->feetY = ground;
        p->velocity.y = 0.0f;
        p->isGrounded = true;
    } else {
        p->feetY = next;
    }
}

// ---------- Camera ----------

static void UpdatePlayerCamera(Player *p, Vector3 forward)
{
    p->camera.position.y = p->feetY + p->eyeHeight - stairLag;

    p->camera.target = (Vector3){
        p->camera.position.x + forward.x,
        p->camera.position.y + forward.y,
        p->camera.position.z + forward.z
    };
}

// ---------- Main update ----------

void UpdatePlayer(Player *p, float dt)
{
    UpdateLook(p);
    Vector3 forward = GetForward(p);

    UpdateCrouch(p, dt);
    UpdateJump(p);   // before friction, so the jump frame doesn't lose speed
    UpdateVelocity(p, GetWishDir(forward), dt);
    MoveHorizontal(p, dt);
    UpdateGravity(p, dt);
    UpdateStairLag(dt);
    UpdatePlayerCamera(p, forward);
}

// ---------- HUD ----------

void DrawPlayerCoords(Player *p)
{
    const char *labels[3] = { "X", "Y", "Z" };
    float       values[3] = { p->camera.position.x, p->feetY, p->camera.position.z };
    Color       colors[3] = { RED, GREEN, SKYBLUE };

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