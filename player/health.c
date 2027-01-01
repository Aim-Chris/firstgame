#include <raylib.h>
#include <raymath.h>
#include <net/net.h>
#include <world/world.h>
#include <player/health.h>

#define MAX_HEALTH   100.0f
#define HEAL_DELAY   6.0f     // seconds without getting hit before she heals
#define HEAL_SPEED   0.0f     // health per second. 0 = she only heals with things from the case, it was 8 before
#define FOG_SPEED    1.5f     // how fast the fog follows her health

#define BAR_WIDTH    320      // sizes at 1080p, they scale with the window
#define BAR_HEIGHT   22
#define BAR_MARGIN   40
#define LOW_HEALTH   35.0f    // the bar turns red and blinks below this

// What the world looks like at one amount of health
typedef struct {
    Vector3 fog;         // 0 to 255
    float   density;     // higher = you see less far
    float   color;       // 1 = full color, 0 = black and white
} Look;

static const Look LOOK_FULL = { { 150, 152, 149 }, 0.024f, 1.00f };   // 100 health
static const Look LOOK_HALF = { { 150, 152, 149 }, 0.032f, 0.75f };   // 50
static const Look LOOK_ZERO = { {  98, 102, 108 }, 0.060f, 0.10f };   // 0

static bool  active;
static float health = MAX_HEALTH;
static float shownHealth = MAX_HEALTH;   // follows health slowly, so nothing snaps
static float sinceHit;
static float deathTime;

// ---------- Fog ----------

Look MixLook(Look a, Look b, float t)
{
    return (Look){ Vector3Lerp(a.fog, b.fog, t), Lerp(a.density, b.density, t), Lerp(a.color, b.color, t) };
}

Look CurrentLook()
{
    float half = MAX_HEALTH / 2;
    if (shownHealth >= half) return MixLook(LOOK_HALF, LOOK_FULL, (shownHealth - half) / half);
    return MixLook(LOOK_ZERO, LOOK_HALF, shownHealth / half);
}

Color HealthSky()
{
    if (!active) return SKY_COLOR;
    Vector3 fog = CurrentLook().fog;
    return (Color){ (unsigned char)fog.x, (unsigned char)fog.y, (unsigned char)fog.z, 255 };
}

void UpdateHealthFog(float dt)
{
    shownHealth += (health - shownHealth) * Clamp(FOG_SPEED * dt, 0.0f, 1.0f);
    SetFog(HealthSky(), CurrentLook().density, CurrentLook().color);
}

// ---------- Health ----------

void StartHealth()
{
    active = !NetActive();
    if (!active) return;

    health      = MAX_HEALTH;
    shownHealth = MAX_HEALTH;
    sinceHit    = 0.0f;
    deathTime   = 0.0f;
    UpdateHealthFog(0.0f);
}

void StopHealth()
{
    if (active) ResetFog();
    active = false;
}

void HurtPlayer(float amount)
{
    health   = Clamp(health - amount, 0.0f, MAX_HEALTH);
    sinceHit = 0.0f;
}

void HealPlayer(float amount)
{
    health = Clamp(health + amount, 0.0f, MAX_HEALTH);
}

float GetHealth()
{
    return health;
}

bool IsDead()
{
    return active && health <= 0.0f;
}

void UpdateHealth(float dt)
{
    if (!active) return;

    sinceHit += dt;
    if (sinceHit > HEAL_DELAY && !IsDead()) health = fminf(MAX_HEALTH, health + HEAL_SPEED * dt);
    UpdateHealthFog(dt);
}

void UpdateDeath(Player *p, float dt)
{
    deathTime += dt;
    UpdateHealthFog(dt);

    // The camera drops to the ground and tips over
    float t = Clamp(deathTime / 1.2f, 0.0f, 1.0f);
    t = t * t;
    float drop = Lerp(p->feetY + p->eyeHeight, p->feetY + 0.35f, t) - p->camera.position.y;
    p->camera.position.y += drop;
    p->camera.target.y   += drop;

    Vector3 forward = Vector3Normalize(Vector3Subtract(p->camera.target, p->camera.position));
    p->camera.up = Vector3RotateByAxisAngle((Vector3){ 0, 1, 0 }, forward, 70.0f * DEG2RAD * t);
}

// ---------- Drawing ----------

void DrawHealthBar()
{
    if (!active) return;

    float scale = GetScreenHeight() / 1080.0f;
    Rectangle back = { BAR_MARGIN * scale, GetScreenHeight() - (BAR_MARGIN + BAR_HEIGHT) * scale,
                       BAR_WIDTH * scale, BAR_HEIGHT * scale };
    Rectangle fill = back;
    fill.width *= health / MAX_HEALTH;

    Color color = { 196, 190, 178, 255 };
    if (health < LOW_HEALTH) color = Fade((Color){ 176, 34, 28, 255 }, 0.75f + 0.25f * sinf((float)GetTime() * 6.0f));

    DrawRectangleRec(back, Fade(BLACK, 0.6f));
    DrawRectangleRec(fill, color);
    DrawRectangleLinesEx(back, 2.0f, Fade(BLACK, 0.8f));
}

void DrawDeathText(const char *text, int percent, int size, Color color)
{
    size = size * GetScreenHeight() / 1080;
    DrawText(text, (GetScreenWidth() - MeasureText(text, size)) / 2,
             GetScreenHeight() * percent / 100, size, color);
}

void DrawDeathScreen()
{
    float alpha = Clamp(deathTime - 0.8f, 0.0f, 1.0f);
    DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), Fade(BLACK, 0.8f * alpha));
    DrawDeathText("YOU DIED", 38, 100, Fade((Color){ 170, 24, 18, 255 }, alpha));
    DrawDeathText("ENTER - Try again      ESC - Menu", 56, 28, Fade(GRAY, alpha));
}