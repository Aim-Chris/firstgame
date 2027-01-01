#include <raylib.h>
#include <raymath.h>
#include <world/world.h>
#include <world/her_car.h>
#include <net/net.h>
#include <story/dialogue.h>
#include <cutscene/stage.h>
#include <cutscene/drive.h>
#include <cutscene/cutscene.h>

#define SHOT_FOV     45.0f    // narrower than the game, looks more like a film
#define BAR_HEIGHT   0.11f    // black bars, as a part of the screen height
#define SKIP_DELAY   0.5f     // ignores the Enter that started the game
#define TITLE        "SILENT ROAD"
#define TITLE_SIZE   90       // at 1080p
#define GAUGE_SIZE   0.21f    // the fuel gauge, as a part of the screen height
#define GAUGE_EMPTY  2.2f     // seconds until the needle is down
#define LONGEST_STEP 0.1f     // one slow frame, like the loading at the start, can't skip a part of it

#define LIP_SIZE     1.0f     // how far the mouths open when somebody talks
#define EYE          2.3f     // her eyes in the town, for the last shot
#define FOG_THIN     0.024f
#define FOG_THICK    0.085f

// The camera glides from one view to the other during a shot
typedef struct {
    Vector3 pos;
    Vector3 target;    // what it looks at
    float   fog;       // only in the town
} View;

typedef struct {
    float       seconds;
    Place       place;
    Act         act;        // what happens in it, see stage.c
    View        from, to;
    bool        onCar;      // the camera rides on the car: the views are in the space of the car
    float       fov;        // 0 = SHOT_FOV
    float       faceLight;  // a soft light next to the camera
    const char *line;       // what somebody says, or NULL
    float       lineAt;     // seconds into the shot
    float       lineTime;
    bool        friendTalks;  // her friend says the line, not Lumina
    float       fadeIn;     // seconds from black at the start, 0 = straight cut
    float       fadeOut;    // seconds to black at the end
    bool        inside;     // in the car, no snow
    bool        gauge;      // the fuel gauge, drawn over everything
    bool        title;
} Shot;

static const Shot SHOTS[] = {
    // The party, from across the street
    { .seconds = 6.0f, .place = AT_PARTY, .act = ActParty, .fadeIn = 0.8f,
      .from = { { 13.0f, 4.6f, 28.0f }, { 1.0f, 2.6f, 0.0f } },
      .to   = { {  8.0f, 2.4f, 19.0f }, { 1.5f, 2.0f, 2.0f } } },

    // Lumina says goodbye
    { .seconds = 4.0f, .place = AT_PARTY, .act = ActLuminaTalks, .fov = 30.0f, .faceLight = 1.0f,
      .from = { { 3.95f, 1.50f, 5.95f }, { 2.40f, 1.34f, 5.0f } },
      .to   = { { 3.85f, 1.50f, 5.95f }, { 2.36f, 1.36f, 5.0f } },
      .line = "Bye! Love you guys! I'm going home now.", .lineAt = 0.4f, .lineTime = 3.4f },

    // and her friend too
    { .seconds = 3.5f, .place = AT_PARTY, .act = ActFriendTalks, .friendTalks = true, .fov = 30.0f, .faceLight = 1.0f,
      .from = { { 1.40f, 1.50f, 5.95f }, { 2.95f, 1.34f, 5.0f } },
      .to   = { { 1.50f, 1.50f, 5.95f }, { 2.99f, 1.36f, 5.0f } },
      .line = "Bye, Lumina! Text me when you get home!", .lineAt = 0.3f, .lineTime = 3.0f },

    // She walks to her car
    { .seconds = 2.3f, .place = AT_PARTY, .act = ActWalkToCar, .faceLight = 0.9f,
      .from = { { 2.1f, 1.75f, 1.0f }, { 1.7f, 0.95f, 6.0f } },
      .to   = { { 1.9f, 1.70f, 1.3f }, { 0.9f, 0.90f, 6.0f } } },

    // and gets in
    { .seconds = 5.6f, .place = AT_PARTY, .act = ActGetIn, .faceLight = 0.9f,
      .from = { { 1.95f, 1.55f, 4.65f }, { -1.0f, 0.62f, 6.45f } },
      .to   = { { 1.35f, 1.35f, 5.05f }, { -1.2f, 0.72f, 6.60f } } },

    // and starts it
    { .seconds = 5.2f, .place = AT_PARTY, .act = ActStartCar, .inside = true, .onCar = true, .fov = 50.0f, .faceLight = 0.45f,
      .from = { { -0.42f, 0.98f, 1.22f }, { 0.52f, 0.76f, 0.50f } },
      .to   = { { -0.36f, 0.96f, 1.16f }, { 0.52f, 0.78f, 0.52f } },
      .line = "Oh my god, that party was so fun!", .lineAt = 1.7f, .lineTime = 3.0f },

    // Her friend waves until the car is off the driveway, then she walks away
    { .seconds = 7.2f, .place = AT_PARTY, .act = ActLeave, .fadeOut = 0.8f, .faceLight = 0.3f,
      .from = { { 5.6f, 1.9f, 1.9f }, { 0.0f, 0.9f, 9.0f } },
      .to   = { { 5.2f, 1.9f, 1.9f }, { -7.0f, 0.9f, 22.0f } } },

    // Alone on the road through the forest
    { .seconds = 6.0f, .place = AT_FOREST, .act = ActForest, .onCar = true, .fadeIn = 1.0f,
      .from = { { 3.6f, 2.9f, -8.0f }, { 0.3f, 0.7f, 4.0f } },
      .to   = { { 0.6f, 1.9f, -7.0f }, { 0.0f, 0.7f, 6.0f } } },

    // Through her eyes: a sign
    { .seconds = 4.6f, .place = AT_FOREST, .act = ActSign, .inside = true, .onCar = true, .fov = 52.0f,
      .from = { { 0.48f, 1.00f, 0.55f }, {  0.35f, 0.93f, 3.0f } },
      .to   = { { 0.48f, 1.00f, 0.55f }, { -0.30f, 0.99f, 3.0f } },
      .line = "Oh, nice! A shortcut!", .lineAt = 2.0f, .lineTime = 2.3f },

    // She takes it
    { .seconds = 5.2f, .place = AT_FOREST, .act = ActTurnOff, .fadeOut = 0.8f,
      .from = { { 4.0f, 1.7f, 204.0f }, { -4.0f, 0.9f, 192.0f } },
      .to   = { { 3.0f, 1.9f, 203.0f }, { -22.0f, 1.2f, 226.0f } } },

    // The fog gets thicker and thicker
    { .seconds = 5.2f, .place = AT_FOREST, .act = ActFoggy, .inside = true, .onCar = true, .fov = 50.0f, .faceLight = 0.30f, .fadeIn = 0.6f,
      .from = { { -0.42f, 0.98f, 1.22f }, { 0.52f, 0.76f, 0.50f } },
      .to   = { { -0.34f, 0.95f, 1.14f }, { 0.52f, 0.78f, 0.52f } },
      .line = "Why is it so foggy? I can barely see.", .lineAt = 1.0f, .lineTime = 3.2f },

    // No gas
    { .seconds = 3.6f, .place = AT_FOREST, .act = ActNoGas, .inside = true, .onCar = true, .gauge = true, .fov = 52.0f,
      .from = { { 0.48f, 1.00f, 0.55f }, { 0.40f, 0.93f, 3.0f } },
      .to   = { { 0.48f, 1.00f, 0.70f }, { 0.40f, 0.80f, 3.0f } } },

    // The car rolls out of the fog, into the town
    { .seconds = 9.6f, .place = AT_TOWN, .act = ActStop, .fadeIn = 0.5f, .fadeOut = 0.6f,
      .from = { { 1.6f, 1.3f, 4.5f }, { -3.6f, 1.6f, -14.0f }, FOG_THIN },
      .to   = { { 0.6f, 1.2f, 3.4f }, { -4.0f, 1.4f,  -5.0f }, FOG_THIN },
      .line = "No, no, no! I'm out of gas! Fuck!", .lineAt = 5.2f, .lineTime = 3.4f },

    // Something is standing on the road behind her, and then the fog takes it
    { .seconds = 5.5f, .place = AT_TOWN, .act = ActSilence, .fadeIn = 0.6f, .fadeOut = 1.0f, .fov = 32.0f,
      .from = { { -1.0f, 2.4f, -26.0f }, { 3.2f, 1.7f, -70.0f }, 0.018f },
      .to   = { {  0.5f, 2.3f, -33.0f }, { 3.6f, 1.7f, -70.0f }, FOG_THICK } },

    { .seconds = 4.0f, .place = AT_NOTHING, .title = true },

    // Where you start playing
    { .seconds = 2.0f, .place = AT_TOWN, .act = ActSilence, .fadeIn = 1.8f,
      .from = { { 0.0f, EYE, 4.0f }, { 0.0f, EYE, 10.0f }, FOG_THIN },
      .to   = { { 0.0f, EYE, 4.0f }, { 0.0f, EYE, 10.0f }, FOG_THIN } },
};
#define SHOT_COUNT ((int)(sizeof(SHOTS) / sizeof(SHOTS[0])))

static bool     playing;
static int      shot;
static float    shotTime;
static float    totalTime;
static bool     lineSaid;
static Camera3D gameCamera;    // the player's own camera, put back at the end

// ---------- Start and end ----------

void StartShot(int index)
{
    shot     = index;
    shotTime = 0.0f;
    lineSaid = false;
    if (SHOTS[shot].act) SHOTS[shot].act(0.0f, true);
}

void StartCutscene(Player *p)
{
    playing = !NetActive();
    if (!playing) return;

    ResetStage();
    gameCamera = p->camera;
    totalTime  = 0.0f;
    ClearLines();
    StartShot(0);
    UpdateCutscene(p, 0.0f);
}

void StopCutscene()
{
    playing = false;
    ResetStage();
    ParkHerCar();
}

void FinishCutscene(Player *p)
{
    p->camera = gameCamera;
    p->camera.target = Vector3Add(gameCamera.position, (Vector3){ sinf(p->yaw), 0.0f, cosf(p->yaw) });   // no flash of the wrong direction
    ClearLines();
    StopCutscene();
}

bool CutscenePlaying()
{
    return playing;
}

// ---------- Camera ----------

// Starts and stops softly
float Smooth(float t)
{
    return t * t * (3.0f - 2.0f * t);
}

void UpdateShotCamera(Camera3D *camera)
{
    const Shot *s = &SHOTS[shot];
    float   t      = Smooth(Clamp(shotTime / s->seconds, 0.0f, 1.0f));
    Vector3 pos    = Vector3Lerp(s->from.pos, s->to.pos, t);
    Vector3 target = Vector3Lerp(s->from.target, s->to.target, t);

    if (s->onCar) {
        pos    = FromCar(pos);
        target = FromCar(target);
        target.y += sinf(shotTime * 9.0f) * 0.004f;     // the road isn't perfect
    }

    camera->position = pos;
    camera->target   = target;
    camera->up       = (Vector3){ 0, 1, 0 };
    camera->fovy     = s->fov > 0.0f ? s->fov : SHOT_FOV;
    if (s->place == AT_TOWN) SetFog(SKY_COLOR, Lerp(s->from.fog, s->to.fog, t), 1.0f);
}

// ---------- Every frame ----------

bool SkipPressed()
{
    return totalTime > SKIP_DELAY && (IsKeyPressed(KEY_SPACE) || IsKeyPressed(KEY_ENTER));
}

void UpdateCutscene(Player *p, float dt)
{
    if (!playing) return;

    dt = fminf(dt, LONGEST_STEP);
    totalTime += dt;
    shotTime  += dt;
    UpdateDialogue(dt);
    UpdateCarSounds();

    if (SkipPressed()) { FinishCutscene(p); return; }
    if (shotTime >= SHOTS[shot].seconds) {
        if (shot + 1 >= SHOT_COUNT) { FinishCutscene(p); return; }
        StartShot(shot + 1);
    }

    const Shot *s = &SHOTS[shot];
    if (s->line && !lineSaid && shotTime >= s->lineAt) {
        lineSaid = true;
        ClearLines();
        Say(s->line, s->lineTime);
    }
    float open = powf(VoiceLoudness(), 0.6f) * LIP_SIZE;
    StageLips(s->friendTalks ? 0.0f : open, s->friendTalks ? open : 0.0f, dt);
    if (s->act) s->act(shotTime, false);
    UpdateShotCamera(&p->camera);
}

// ---------- The world of the cutscene ----------

bool CutsceneHasWorld()
{
    return playing && SHOTS[shot].place != AT_TOWN;
}

Color CutsceneSky()
{
    return CutsceneHasWorld() ? StageFog() : SKY_COLOR;
}

bool CutsceneInCar()
{
    return playing && SHOTS[shot].inside;
}

// The music of the game starts when she gets to the town
float CutsceneMusic()
{
    return CutsceneHasWorld() && !SHOTS[shot].title ? 0.0f : 1.0f;
}

void DrawCutsceneWorld(Camera3D camera)
{
    if (SHOTS[shot].place != AT_NOTHING) DrawStage(SHOTS[shot].place, camera, SHOTS[shot].faceLight);
}

void DrawCutsceneTown(Camera3D camera)
{
    if (playing && SHOTS[shot].place == AT_TOWN) DrawStageTown(camera);
}

// ---------- Drawing ----------

// 0 = the picture, 1 = black
float BlackAmount()
{
    const Shot *s = &SHOTS[shot];
    if (s->place == AT_NOTHING) return 1.0f;

    float black = 0.0f;
    if (s->fadeIn  > 0.0f) black = fmaxf(black, 1.0f - shotTime / s->fadeIn);
    if (s->fadeOut > 0.0f) black = fmaxf(black, 1.0f - (s->seconds - shotTime) / s->fadeOut);
    return Clamp(black, 0.0f, 1.0f);
}

void DrawCutsceneTitle()
{
    float left  = SHOTS[shot].seconds - shotTime;
    float alpha = Clamp(fminf(shotTime, left), 0.0f, 1.0f);
    int size = TITLE_SIZE * GetScreenHeight() / 1080;
    int w = MeasureText(TITLE, size);
    DrawText(TITLE, (GetScreenWidth() - w) / 2, (GetScreenHeight() - size) / 2, size, Fade(RAYWHITE, alpha));
}

// A point on the gauge. part = 0 is empty, 1 is full
Vector2 GaugePoint(Vector2 center, float size, float part)
{
    float angle = (-60.0f + part * 120.0f) * DEG2RAD;
    return (Vector2){ center.x + sinf(angle) * size, center.y - cosf(angle) * size };
}

void DrawGaugeText(const char *text, Vector2 at, int size, Color color)
{
    DrawText(text, (int)at.x - MeasureText(text, size) / 2, (int)at.y - size / 2, size, color);
}

// The needle falls to E and a red light blinks
void DrawFuelGauge()
{
    float   h      = (float)GetScreenHeight(), size = h * GAUGE_SIZE;
    float   alpha  = Clamp(shotTime / 0.4f, 0.0f, 1.0f);
    Vector2 center = { GetScreenWidth() / 2.0f, h * 0.56f };
    Color   paint  = Fade((Color){ 225, 220, 200, 255 }, alpha), red = Fade((Color){ 235, 45, 30, 255 }, alpha);

    DrawCircleV(center, size * 1.25f, Fade((Color){ 14, 15, 17, 255 }, 0.94f * alpha));
    DrawRing(center, size * 1.21f, size * 1.25f, 0.0f, 360.0f, 64, Fade((Color){ 90, 90, 92, 255 }, alpha));

    for (int i = 0; i <= 8; i++) {
        float part = i / 8.0f, inner = (i % 4 == 0) ? 0.80f : 0.88f;
        DrawLineEx(GaugePoint(center, size * inner, part), GaugePoint(center, size, part), size * 0.035f, i < 2 ? red : paint);
    }
    DrawGaugeText("E", GaugePoint(center, size * 0.80f, -0.24f), (int)(size * 0.26f), red);
    DrawGaugeText("F", GaugePoint(center, size * 0.80f, 1.24f), (int)(size * 0.26f), paint);

    float shake = sinf(shotTime * 40.0f) * 0.006f;
    float part  = 0.11f * (1.0f - Smooth(Clamp(shotTime / GAUGE_EMPTY, 0.0f, 1.0f))) - 0.03f + shake;
    DrawLineEx(center, GaugePoint(center, size * 0.92f, part), size * 0.045f, Fade(ORANGE, alpha));
    DrawCircleV(center, size * 0.11f, Fade((Color){ 45, 45, 48, 255 }, alpha));

    bool on = fmodf(shotTime, 0.7f) < 0.42f;
    DrawGaugeText("LOW FUEL", (Vector2){ center.x, center.y + size * 0.55f }, (int)(size * 0.20f), on ? red : Fade((Color){ 70, 20, 16, 255 }, alpha));
}

void DrawSkipHint()
{
    const char *text = "SPACE - Skip";
    int size = 20 * GetScreenHeight() / 1080;
    if (size < 10) size = 10;
    DrawText(text, GetScreenWidth() - MeasureText(text, size) - 30,
             GetScreenHeight() - size - 30, size, Fade(WHITE, 0.4f));
}

void DrawCutscene()
{
    if (!playing) return;

    int w = GetScreenWidth(), h = GetScreenHeight();
    int bar = (int)(h * BAR_HEIGHT);

    if (SHOTS[shot].gauge) DrawFuelGauge();
    DrawRectangle(0, 0, w, h, Fade(BLACK, BlackAmount()));
    DrawRectangle(0, 0, w, bar, BLACK);
    DrawRectangle(0, h - bar, w, bar, BLACK);
    if (SHOTS[shot].title) DrawCutsceneTitle();
    DrawDialogue();
    DrawSkipHint();
}