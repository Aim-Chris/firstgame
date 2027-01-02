#include <raylib.h>
#include <raymath.h>
#include <stddef.h>
#include <world/world.h>
#include <net/net.h>
#include <viewmodel/viewmodel.h>
#include <story/story.h>
#include <player/health.h>
#include <enemies/enemy.h>

extern Shader fogShader;   // from fog.c

// Where they stand when the game starts: x, z
static const Vector2 SPAWNS[] = {
    {   3.0f,  62.0f },
    {  -4.0f, 112.0f },
    {  68.0f,   3.0f },
    { -66.0f,  -4.0f },
    {   4.0f, -70.0f },
};
#define ENEMY_COUNT ((int)(sizeof(SPAWNS) / sizeof(SPAWNS[0])))

#define ENEMY_HEALTH    4        // the damage of each weapon is at the top of the weapon files in items/
#define ENEMY_RADIUS    0.5f
#define ENEMY_HEIGHT    2.6f
#define REACH_UP        4.0f     // it can't hit you when your head is this far above its feet
#define SEE_RANGE       26.0f    // starts following you from here
#define LOSE_RANGE      50.0f    // gives up when you get this far away
#define ENEMY_SPEED     4.5f     // the player runs at 10
#define HIT_DAMAGE      34.0f    // health you lose from one swing, 3 hits kill you
#define ATTACK_RANGE    2.2f     // starts to swing
#define HIT_RANGE       2.8f     // you must be farther than this when the swing lands
#define WINDUP_TIME     0.55f    // time to dodge
#define ATTACK_TIME     1.4f     // the whole attack, with the rest after it
#define DEATH_TIME      1.6f
#define SWING_ANGLE     50.0f    // a swing hits up to this many degrees left and right of where you look
#define WALL_REACH      2.2f     // a swing that hits nothing else hits a wall this close
#define HARD_HIT        0.5f     // a stagger this long also stops its own swing
#define HURT_TIME       0.6f

#define HEAD_RADIUS     0.34f
#define SKIN            (Color){ 176, 168, 160, 255 }
#define DARK_SKIN       (Color){ 104,  96,  94, 255 }
#define HOLE            (Color){   8,   6,   8, 255 }
#define HIT_COLOR       (Color){ 150,  40,  36, 255 }

typedef enum { ENEMY_IDLE, ENEMY_CHASE, ENEMY_ATTACK, ENEMY_DYING, ENEMY_GONE } EnemyState;

typedef struct {
    EnemyState state;
    Vector3 pos;         // on the ground
    float   yaw;         // radians, 0 looks along +z
    int     health;
    float   stateTime;
    float   stagger;
    float   walk;        // walk cycle
    float   life;        // for the twitching, different for each one
    float   sidestep;    // seconds left walking around something
    float   sideDir;
    bool    hasHit;      // this swing already landed
} Enemy;

static Enemy     enemies[ENEMY_COUNT];
static bool      active;
static float     hurtTimer;
static Mesh      limbMesh;
static Mesh      ballMesh;
static Material  skin;
static Texture2D skinTexture;

// ---------- Loading ----------

// Blotchy skin with one dark side, since the fog shader has no lighting
Texture2D MakeSkinTexture()
{
    Image img = GenImagePerlinNoise(64, 64, 0, 0, 6.0f);
    for (int y = 0; y < img.height; y++) {
        for (int x = 0; x < img.width; x++) {
            float noise = GetImageColor(img, x, y).r / 255.0f;
            float side  = 0.62f + 0.38f * cosf(x / 64.0f * 2 * PI);
            float vein  = (GetRandomValue(0, 100) < 6) ? 0.6f : 1.0f;
            unsigned char c = (unsigned char)(255 * Clamp((0.55f + noise * 0.6f) * side * vein, 0.0f, 1.0f));
            ImageDrawPixel(&img, x, y, (Color){ c, c, c, 255 });
        }
    }
    Texture2D tex = LoadTextureFromImage(img);
    UnloadImage(img);
    return tex;
}

void InitEnemies()
{
    limbMesh    = GenMeshCylinder(1.0f, 1.0f, 7);
    ballMesh    = GenMeshSphere(1.0f, 7, 9);
    skinTexture = MakeSkinTexture();

    skin = LoadMaterialDefault();
    skin.shader = fogShader;
    skin.maps[MATERIAL_MAP_DIFFUSE].texture = skinTexture;
}

void UnloadEnemies()
{
    UnloadMesh(limbMesh);
    UnloadMesh(ballMesh);
    UnloadTexture(skinTexture);
    MemFree(skin.maps);
}

void StartEnemies()
{
    active    = !NetActive();
    hurtTimer = 0.0f;
    Attack old;
    TakeAttack(&old);   // forget a shot from the last game

    for (int i = 0; i < ENEMY_COUNT; i++) {
        enemies[i] = (Enemy){ 0 };
        enemies[i].pos    = (Vector3){ SPAWNS[i].x, GroundAt(SPAWNS[i].x, SPAWNS[i].y, 2.0f), SPAWNS[i].y };
        enemies[i].yaw    = GetRandomValue(0, 628) / 100.0f;
        enemies[i].life   = i * 13.7f;
        enemies[i].health = ENEMY_HEALTH;
    }
}

void StopEnemies()
{
    active = false;
}

// ---------- Moving ----------

void SetEnemyState(Enemy *e, EnemyState state)
{
    e->state     = state;
    e->stateTime = 0.0f;
    e->hasHit    = false;
}

float DistanceTo(const Enemy *e, Vector3 point)
{
    return Vector2Distance((Vector2){ e->pos.x, e->pos.z }, (Vector2){ point.x, point.z });
}

void TurnToward(Enemy *e, Vector3 point, float dt)
{
    float want = atan2f(point.x - e->pos.x, point.z - e->pos.z);
    float diff = remainderf(want - e->yaw, 2 * PI);
    e->yaw += diff * Clamp(5.0f * dt, 0.0f, 1.0f);
}

// Slides along walls and uses stairs like the player. Returns false when stuck.
bool MoveEnemy(Enemy *e, float dx, float dz)
{
    float oldX = e->pos.x, oldZ = e->pos.z;
    MoveBody(&e->pos, dx, dz, ENEMY_RADIUS, ENEMY_HEIGHT, true);
    e->pos.y = GroundAt(e->pos.x, e->pos.z, e->pos.y + STEP_HEIGHT);

    float moved = Vector2Distance((Vector2){ e->pos.x, e->pos.z }, (Vector2){ oldX, oldZ });
    return moved > 0.4f * sqrtf(dx * dx + dz * dz);
}

void WalkToPlayer(Enemy *e, Vector3 player, float dt)
{
    TurnToward(e, player, dt);

    float speed = ENEMY_SPEED;
    float angle = atan2f(player.x - e->pos.x, player.z - e->pos.z);
    if (e->sidestep > 0.0f) {
        e->sidestep -= dt;
        angle += e->sideDir * PI / 2;
    }

    bool moved = MoveEnemy(e, sinf(angle) * speed * dt, cosf(angle) * speed * dt);
    if (!moved) {
        // Stuck: walk sideways for a bit, and try the other side if that is blocked too
        e->sideDir  = (e->sidestep > 0.0f || e->sideDir == 0.0f) ? (e->sideDir > 0.0f ? -1.0f : 1.0f) : e->sideDir;
        e->sidestep = 0.8f;
    }
    e->walk += speed * dt * 1.5f;
}

// Two of them never stand inside each other
void PushApart(int index)
{
    Enemy *e = &enemies[index];
    for (int i = 0; i < ENEMY_COUNT; i++) {
        if (i == index || enemies[i].state >= ENEMY_DYING) continue;

        float dx = e->pos.x - enemies[i].pos.x;
        float dz = e->pos.z - enemies[i].pos.z;
        float d  = sqrtf(dx * dx + dz * dz);
        float overlap = ENEMY_RADIUS * 2.5f - d;
        if (overlap > 0.0f && d > 0.001f) MoveEnemy(e, dx / d * overlap * 0.5f, dz / d * overlap * 0.5f);
    }
}

void UpdateAttack(Enemy *e, Vector3 player, float dt)
{
    if (e->stateTime < WINDUP_TIME) {
        TurnToward(e, player, dt);
    } else if (!e->hasHit) {
        e->hasHit = true;       // the swing lands on this frame, and only once
        bool sameHeight = player.y - e->pos.y < REACH_UP && player.y > e->pos.y;
        if (sameHeight && DistanceTo(e, player) < HIT_RANGE) {
            hurtTimer = HURT_TIME;
            HurtPlayer(HIT_DAMAGE);
            StoryHurt();
        }
    }
    if (e->stateTime >= ATTACK_TIME) SetEnemyState(e, ENEMY_CHASE);
}

void UpdateEnemy(Enemy *e, Vector3 player, float dt)
{
    e->life      += dt;
    e->stateTime += dt;

    if (e->state == ENEMY_DYING && e->stateTime >= DEATH_TIME) SetEnemyState(e, ENEMY_GONE);
    if (e->state >= ENEMY_DYING) return;

    if (e->stagger > 0.0f) {
        e->stagger -= dt;
        return;
    }

    float dist = DistanceTo(e, player);
    switch (e->state) {
        case ENEMY_IDLE:
            if (dist < SEE_RANGE) { SetEnemyState(e, ENEMY_CHASE); StoryEnemySeen(); }
            break;
        case ENEMY_CHASE:
            if (dist > LOSE_RANGE)        SetEnemyState(e, ENEMY_IDLE);
            else if (dist < ATTACK_RANGE) SetEnemyState(e, ENEMY_ATTACK);
            else                          WalkToPlayer(e, player, dt);
            break;
        case ENEMY_ATTACK:
            UpdateAttack(e, player, dt);
            break;
        default:
            break;
    }
}

// ---------- Body ----------

// Turns a point on the body (x = its left, y = up, z = forward) into a world position
Vector3 BodyPoint(const Enemy *e, float x, float y, float z)
{
    if (e->state == ENEMY_DYING) {          // folds down into the snow
        float k = Clamp(e->stateTime / DEATH_TIME, 0.0f, 1.0f);
        z += y * 0.35f * k;
        y *= 1.0f - k * k;
        y -= 0.3f * k * k;
    }
    float s = sinf(e->yaw), c = cosf(e->yaw);
    return (Vector3){ e->pos.x + x * c + z * s, e->pos.y + y, e->pos.z - x * s + z * c };
}

// Short sudden jerks with stillness between them
float Twitch(const Enemy *e, float offset)
{
    float t = e->life + offset;
    float when = sinf(t * 1.7f) * sinf(t * 2.9f);
    return (when > 0.55f) ? sinf(t * 45.0f) * 0.10f : 0.0f;
}

Vector3 HeadPoint(const Enemy *e)
{
    return BodyPoint(e, Twitch(e, 0.0f), 2.80f, 0.42f);
}

void DrawLimb(Vector3 a, Vector3 b, float radius)
{
    Vector3 dir = Vector3Subtract(b, a);
    float length = Vector3Length(dir);
    if (length < 0.001f) return;

    Matrix m = MatrixScale(radius, length, radius);   // the cylinder mesh points up
    m = MatrixMultiply(m, QuaternionToMatrix(QuaternionFromVector3ToVector3((Vector3){ 0, 1, 0 },
                                                                            Vector3Scale(dir, 1.0f / length))));
    m = MatrixMultiply(m, MatrixTranslate(a.x, a.y, a.z));
    DrawMesh(limbMesh, skin, m);
}

void DrawBall(Vector3 pos, Vector3 size, float yaw)
{
    Matrix m = MatrixMultiply(MatrixScale(size.x, size.y, size.z), MatrixRotateY(yaw));
    DrawMesh(ballMesh, skin, MatrixMultiply(m, MatrixTranslate(pos.x, pos.y, pos.z)));
}

void SetSkin(const Enemy *e, Color color)
{
    skin.maps[MATERIAL_MAP_DIFFUSE].color = (e->stagger > 0.0f) ? HIT_COLOR : color;
}

void DrawLeg(const Enemy *e, float side)
{
    float swing = sinf(e->walk + (side > 0 ? 0.0f : PI));
    float lift  = fmaxf(0.0f, cosf(e->walk + (side > 0 ? 0.0f : PI))) * 0.18f;

    Vector3 hip  = BodyPoint(e, side * 0.15f, 1.55f, 0.0f);
    Vector3 knee = BodyPoint(e, side * 0.22f, 0.82f + lift, 0.18f + swing * 0.22f);
    Vector3 foot = BodyPoint(e, side * 0.20f, 0.04f + lift, swing * 0.45f);
    Vector3 toes = BodyPoint(e, side * 0.24f, 0.02f + lift, swing * 0.45f + 0.30f);

    DrawLimb(hip, knee, 0.085f);
    DrawLimb(knee, foot, 0.055f);
    DrawLimb(foot, toes, 0.045f);
    DrawBall(knee, (Vector3){ 0.09f, 0.09f, 0.09f }, 0.0f);
}

// 0 = arms hang down, 1 = raised over its head, below 0 = swung through
float ArmRaise(const Enemy *e)
{
    if (e->state != ENEMY_ATTACK) return 0.0f;
    float t = e->stateTime;
    if (t < WINDUP_TIME)         return t / WINDUP_TIME;
    if (t < WINDUP_TIME + 0.15f) return 1.0f - (t - WINDUP_TIME) / 0.15f * 1.3f;
    return -0.3f * (1.0f - (t - WINDUP_TIME - 0.15f) / (ATTACK_TIME - WINDUP_TIME - 0.15f));
}

void DrawArm(const Enemy *e, float side)
{
    float raise = ArmRaise(e);
    float swing = sinf(e->walk + (side > 0 ? PI : 0.0f)) * 0.20f + Twitch(e, side * 5.0f);

    // Elbow and hand turn around the shoulder: 0 hangs down, PI points up
    float angle = 0.25f + raise * 2.2f + swing * (1.0f - fabsf(raise));
    float sy = 2.38f, sz = 0.22f, upper = 0.85f, lower = 0.95f;
    float ey = sy - cosf(angle) * upper;
    float ez = sz + sinf(angle) * upper;
    float hy = ey - cosf(angle + 0.35f) * lower;
    float hz = ez + sinf(angle + 0.35f) * lower;

    Vector3 shoulder = BodyPoint(e, side * 0.34f, sy, sz);
    Vector3 elbow    = BodyPoint(e, side * 0.50f, ey, ez);
    Vector3 hand     = BodyPoint(e, side * 0.44f, hy, hz);

    DrawLimb(shoulder, elbow, 0.060f);
    DrawLimb(elbow, hand, 0.045f);
    DrawBall(shoulder, (Vector3){ 0.10f, 0.10f, 0.10f }, 0.0f);
    DrawBall(elbow, (Vector3){ 0.07f, 0.07f, 0.07f }, 0.0f);

    for (int f = -1; f <= 1; f++) {
        Vector3 tip = BodyPoint(e, side * 0.44f + f * 0.10f,
                                hy - cosf(angle + 0.6f) * 0.34f, hz + sinf(angle + 0.6f) * 0.34f);
        DrawLimb(hand, tip, 0.018f);
    }
}

void DrawBody(const Enemy *e)
{
    Vector3 hips  = BodyPoint(e, 0.0f, 1.55f, 0.0f);
    Vector3 waist = BodyPoint(e, 0.0f, 1.90f, 0.02f);
    Vector3 chest = BodyPoint(e, 0.0f, 2.30f, 0.16f);

    DrawLimb(hips, waist, 0.12f);
    DrawLimb(waist, chest, 0.14f);
    DrawBall(hips, (Vector3){ 0.22f, 0.15f, 0.15f }, e->yaw);
    DrawBall(chest, (Vector3){ 0.36f, 0.30f, 0.22f }, e->yaw);
}

// No face, only a hole where it should be
void DrawHead(const Enemy *e)
{
    Vector3 head = HeadPoint(e);
    DrawLimb(BodyPoint(e, 0.0f, 2.45f, 0.20f), head, 0.07f);
    DrawBall(head, (Vector3){ 0.21f, HEAD_RADIUS, 0.24f }, e->yaw);

    float open = (e->state == ENEMY_ATTACK) ? 1.35f : 1.0f;
    Vector3 forward = { sinf(e->yaw), 0.0f, cosf(e->yaw) };
    skin.maps[MATERIAL_MAP_DIFFUSE].color = HOLE;   // stays black, even when shot
    DrawBall(Vector3Add(head, Vector3Scale(forward, 0.16f)),
             (Vector3){ 0.12f, 0.19f * open, 0.11f }, e->yaw);
}

void DrawEnemies()
{
    if (!active) return;
    for (int i = 0; i < ENEMY_COUNT; i++) {
        const Enemy *e = &enemies[i];
        if (e->state == ENEMY_GONE) continue;

        SetSkin(e, DARK_SKIN);
        DrawLeg(e, -1.0f);
        DrawLeg(e, 1.0f);
        DrawArm(e, -1.0f);
        DrawArm(e, 1.0f);
        SetSkin(e, SKIN);
        DrawBody(e);
        DrawHead(e);
    }
}

// ---------- Getting hurt ----------

void DamageEnemy(Enemy *e, int damage, float stagger)
{
    e->health -= damage;
    e->stagger = stagger;
    if (e->health <= 0) {
        e->stagger = 0.0f;
        SetEnemyState(e, ENEMY_DYING);
        StoryKill();
    } else if (e->state == ENEMY_IDLE) {
        SetEnemyState(e, ENEMY_CHASE);   // now it knows where you are
    } else if (e->state == ENEMY_ATTACK && stagger >= HARD_HIT) {
        SetEnemyState(e, ENEMY_CHASE);   // it has to start its swing again
    }
}

// The closest enemy this bullet hits, or -1. "head" tells where.
int EnemyInLine(Ray ray, float range, bool *head)
{
    float best  = RayHitsWorld(ray, range);
    int   found = -1;

    for (int i = 0; i < ENEMY_COUNT; i++) {
        const Enemy *e = &enemies[i];
        if (e->state >= ENEMY_DYING) continue;

        BoundingBox box = { { e->pos.x - 0.42f, e->pos.y, e->pos.z - 0.42f },
                            { e->pos.x + 0.42f, e->pos.y + 2.55f, e->pos.z + 0.42f } };
        RayCollision skull = GetRayCollisionSphere(ray, HeadPoint(e), HEAD_RADIUS);
        RayCollision torso = GetRayCollisionBox(ray, box);

        if (skull.hit && skull.distance < best) {
            best = skull.distance; found = i; *head = true;
        } else if (torso.hit && torso.distance < best) {
            best = torso.distance; found = i; *head = false;
        }
    }
    return found;
}

// A little to the side, the way pellets fly apart. Most of them stay close to the middle.
Vector3 SpreadOut(Vector3 look, float degrees)
{
    Vector3 right = Vector3Normalize(Vector3CrossProduct(look, (Vector3){ 0, 1, 0 }));
    Vector3 up    = Vector3CrossProduct(right, look);
    float   turn  = GetRandomValue(0, 359) * DEG2RAD;
    float   away  = tanf(degrees * DEG2RAD) * GetRandomValue(0, 100) / 100.0f;
    look = Vector3Add(look, Vector3Scale(right, cosf(turn) * away));
    look = Vector3Add(look, Vector3Scale(up, sinf(turn) * away));
    return Vector3Normalize(look);
}

// Adds up what every pellet does first, so one blast counts as one hit
void ShootEnemies(Camera3D camera, Attack a)
{
    Vector3 look = Vector3Normalize(Vector3Subtract(camera.target, camera.position));
    int damage[ENEMY_COUNT] = { 0 };

    for (int i = 0; i < a.pellets; i++) {
        Ray  ray  = { camera.position, a.spread > 0.0f ? SpreadOut(look, a.spread) : look };
        bool head = false;
        int  hit  = EnemyInLine(ray, a.range, &head);
        if (hit >= 0) damage[hit] += head ? a.headDamage : a.damage;
    }
    for (int i = 0; i < ENEMY_COUNT; i++)
        if (damage[i] > 0) DamageEnemy(&enemies[i], damage[i], a.stagger);
}

// True when it is close enough, in front of you, and not behind a wall
bool CanSwingAt(const Enemy *e, Camera3D camera, float range)
{
    if (e->state >= ENEMY_DYING) return false;

    Vector3 look = Vector3Subtract(camera.target, camera.position);
    Vector3 to   = Vector3Subtract(e->pos, camera.position);
    float   away = sqrtf(to.x * to.x + to.z * to.z);
    if (away > range || to.y < -REACH_UP || to.y > 1.0f) return false;

    float angle = Vector2Angle((Vector2){ look.x, look.z }, (Vector2){ to.x, to.z }) * RAD2DEG;
    if (away > 0.5f && fabsf(angle) > SWING_ANGLE) return false;

    Ray ray = { camera.position, Vector3Normalize((Vector3){ to.x, 0.0f, to.z }) };
    return RayHitsWorld(ray, away) >= away - 0.3f;
}

// Hits everything in front of you
void SwingAtEnemies(Camera3D camera, Attack a)
{
    bool hit = false;
    for (int i = 0; i < ENEMY_COUNT; i++) {
        if (!CanSwingAt(&enemies[i], camera, a.range)) continue;
        DamageEnemy(&enemies[i], a.damage, a.stagger);
        hit = true;
    }
    if (hit) { AttackLanded(true); return; }

    Ray ray = { camera.position, Vector3Normalize(Vector3Subtract(camera.target, camera.position)) };
    if (RayHitsWorld(ray, WALL_REACH) < WALL_REACH) AttackLanded(false);
}

void HandleAttack(Camera3D camera)
{
    Attack a;
    if (!TakeAttack(&a)) return;
    if (a.melee) SwingAtEnemies(camera, a);
    else         ShootEnemies(camera, a);
}

// ---------- Every frame ----------

void UpdateEnemies(Player *p, float dt)
{
    if (!active) return;
    if (hurtTimer > 0.0f) hurtTimer -= dt;
    HandleAttack(p->camera);

    for (int i = 0; i < ENEMY_COUNT; i++) {
        UpdateEnemy(&enemies[i], p->camera.position, dt);
        if (enemies[i].state == ENEMY_CHASE) PushApart(i);
    }
}

void DrawEnemyHurt()
{
    if (!active || hurtTimer <= 0.0f) return;

    int w = GetScreenWidth(), h = GetScreenHeight(), edge = h / 3;
    Color dark  = Fade((Color){ 60, 0, 0, 255 }, 0.8f * hurtTimer / HURT_TIME);
    Color clear = Fade(dark, 0.0f);
    DrawRectangleGradientV(0, 0, w, edge, dark, clear);
    DrawRectangleGradientV(0, h - edge, w, edge, clear, dark);
    DrawRectangleGradientH(0, 0, edge, h, dark, clear);
    DrawRectangleGradientH(w - edge, 0, edge, h, clear, dark);
}