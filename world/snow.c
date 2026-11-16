#include <raylib.h>
#include <raymath.h>
#include <rlgl.h>
#include <math.h>
#include <world/world.h>

#define SNOW_COUNT   2500
#define SNOW_RANGE   35.0f   // half-width of the snow box around the camera
#define SNOW_HEIGHT  20.0f   // how high flakes spawn above the ground
#define SNOW_FADE    35.0f   // distance at which flakes fully fade out
#define FLAKE_SIZE   0.10f

typedef struct {
    Vector3 pos;
    float   speed;   // fall speed
    float   phase;   // offsets the sideways sway
} Flake;

static Flake     flakes[SNOW_COUNT];
static Texture2D flakeTex;
static float     snowTime;

static float RandRange(float min, float max)
{
    return min + (max - min) * (GetRandomValue(0, 10000) / 10000.0f);
}

static void CreateFlakeTexture(void)
{
    Image img = GenImageGradientRadial(32, 32, 0.0f, WHITE, (Color){ 255, 255, 255, 0 });
    flakeTex = LoadTextureFromImage(img);
    UnloadImage(img);
}

static void RespawnFlake(Flake *f, Vector3 center, bool anywhereVertically)
{
    f->pos.x = center.x + RandRange(-SNOW_RANGE, SNOW_RANGE);
    f->pos.z = center.z + RandRange(-SNOW_RANGE, SNOW_RANGE);
    f->pos.y = anywhereVertically ? RandRange(0.0f, SNOW_HEIGHT) : SNOW_HEIGHT;
    f->speed = RandRange(0.8f, 1.8f);
    f->phase = RandRange(0.0f, 6.28f);
}

// Keeps a flake inside the box around the camera by wrapping it to the other side
static float WrapAround(float value, float center)
{
    if (value - center >  SNOW_RANGE) return value - 2 * SNOW_RANGE;
    if (value - center < -SNOW_RANGE) return value + 2 * SNOW_RANGE;
    return value;
}

void InitSnow(void)
{
    CreateFlakeTexture();
    for (int i = 0; i < SNOW_COUNT; i++)
        RespawnFlake(&flakes[i], (Vector3){ 0, 0, 0 }, true);
}

void UpdateSnow(Vector3 center, float dt)
{
    snowTime += dt;

    for (int i = 0; i < SNOW_COUNT; i++) {
        Flake *f = &flakes[i];

        f->pos.y -= f->speed * dt;
        f->pos.x += (0.4f + 0.3f * sinf(snowTime + f->phase)) * dt;  // wind + sway
        f->pos.z += 0.2f * cosf(snowTime * 0.7f + f->phase) * dt;

        f->pos.x = WrapAround(f->pos.x, center.x);
        f->pos.z = WrapAround(f->pos.z, center.z);

        if (f->pos.y < 0.0f)
            f->pos.y = SNOW_HEIGHT;
    }
}

void DrawSnow(Camera3D camera)
{
    // Transparent billboards shouldn't write depth, or they cut holes in each other
    rlDisableDepthMask();

    for (int i = 0; i < SNOW_COUNT; i++) {
        float d = Vector3Distance(flakes[i].pos, camera.position);
        float fade = 1.0f - Clamp(d / SNOW_FADE, 0.0f, 1.0f);   // blends into the fog
        if (fade <= 0.0f) continue;

        DrawBillboard(camera, flakeTex, flakes[i].pos, FLAKE_SIZE,
                      Fade(WHITE, fade));
    }

    rlEnableDepthMask();
}

void UnloadSnow(void)
{
    UnloadTexture(flakeTex);
}