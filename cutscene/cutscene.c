#include <raylib.h>
#include <raymath.h>
#include <world/world.h>
#include <net/net.h>
#include <story/dialogue.h>
#include <cutscene/cutscene.h>

#define SHOT_FOV     50.0f    // narrower than the game, looks more like a film
#define BAR_HEIGHT   0.11f    // black bars, as a part of the screen height
#define SKIP_DELAY   0.5f     // ignores the Enter that started the game
#define TITLE        "SILENT ROAD"
#define TITLE_SIZE   90       // at 1080p

#define EYE          2.0f     // her eyes, for the shots through them
#define FOG_THIN     0.024f
#define FOG_THICK    0.085f

// The camera glides from one view to the other during a shot
typedef struct {
    Vector3 pos;
    float   yaw;      // degrees: 0 looks along +z, 180 along -z, 90 along +x
    float   pitch;    // degrees: below 0 looks down
    float   fog;
} View;

typedef struct {
    float       seconds;
    View        from, to;
    const char *line;       // what she says when the shot starts, or NULL
    float       lineTime;
    float       fadeIn;     // seconds from black at the start, 0 = straight cut
    float       fadeOut;    // seconds to black at the end
    bool        walking;    // head bob and tipsy tilt
    bool        black;      // nothing but black
    bool        title;
} Shot;

static const Shot SHOTS[] = {
    // Black: you only hear her say goodbye
    { .seconds = 3.6f, .black = true, .line = "Byeee! Love you guys! Text me!", .lineTime = 3.0f },

    // The empty city from above
    { .seconds = 7.0f, .fadeIn = 1.5f, .fadeOut = 0.8f,
      .from = { { 0.0f, 17.0f, -40.0f }, 0.0f, -28.0f, FOG_THIN },
      .to   = { { 0.0f,  7.0f, -16.0f }, 0.0f,  -8.0f, FOG_THIN },
      .line = "Okay. Home. Shortcut. I'm a genius.", .lineTime = 3.5f },

    // Through her eyes, walking down the road
    { .seconds = 6.0f, .fadeIn = 0.8f, .walking = true,
      .from = { { 0.0f, EYE, -56.0f }, -12.0f, -6.0f, FOG_THIN },
      .to   = { { 0.0f, EYE, -40.0f },  14.0f,  2.0f, FOG_THIN },
      .line = "La la la... how does that song go again?", .lineTime = 3.5f },

    // She hears something and turns around
    { .seconds = 1.6f,
      .from = { { 0.0f, EYE, -40.0f },  14.0f, 2.0f, FOG_THIN },
      .to   = { { 0.0f, EYE, -40.0f }, 172.0f, 0.0f, FOG_THIN } },

    // Something is standing there, and then the fog takes it
    { .seconds = 6.0f, .fadeOut = 1.0f,
      .from = { { 0.0f, EYE, -40.0f }, 172.0f, 0.0f, FOG_THIN },
      .to   = { { 0.0f, EYE, -41.5f }, 172.0f, 1.0f, FOG_THICK },
      .line = "...Hello? Was it this foggy before?", .lineTime = 3.5f },

    { .seconds = 4.0f, .black = true, .title = true },

    // Where you start playing
    { .seconds = 2.0f, .fadeIn = 1.8f,
      .from = { { 0.0f, EYE, 4.0f }, 0.0f, 0.0f, FOG_THIN },
      .to   = { { 0.0f, EYE, 4.0f }, 0.0f, 0.0f, FOG_THIN } },
};
#define SHOT_COUNT ((int)(sizeof(SHOTS) / sizeof(SHOTS[0])))

static bool     playing;
static int      shot;
static float    shotTime;
static float    totalTime;
static Camera3D gameCamera;    // the player's own camera, put back at the end

// ---------- Start and end ----------

void StartShot(int index)
{
    shot     = index;
    shotTime = 0.0f;
    if (SHOTS[shot].line) Say(SHOTS[shot].line, SHOTS[shot].lineTime);
}

void StartCutscene(Player *p)
{
    playing = !NetActive();
    if (!playing) return;

    gameCamera = p->camera;
    totalTime  = 0.0f;
    ClearLines();
    StartShot(0);
    UpdateCutscene(p, 0.0f);
}

void StopCutscene()
{
    playing = false;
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

View MixView(View a, View b, float t)
{
    return (View){ Vector3Lerp(a.pos, b.pos, t), Lerp(a.yaw, b.yaw, t),
                   Lerp(a.pitch, b.pitch, t), Lerp(a.fog, b.fog, t) };
}

// Starts and stops softly
float Smooth(float t)
{
    return t * t * (3.0f - 2.0f * t);
}

void AimCamera(Camera3D *camera, View v, float roll)
{
    float yaw = v.yaw * DEG2RAD, pitch = v.pitch * DEG2RAD;
    Vector3 forward = { cosf(pitch) * sinf(yaw), sinf(pitch), cosf(pitch) * cosf(yaw) };

    camera->position = v.pos;
    camera->target   = Vector3Add(v.pos, forward);
    camera->up       = Vector3RotateByAxisAngle((Vector3){ 0, 1, 0 }, forward, roll * DEG2RAD);
    camera->fovy     = SHOT_FOV;
}

void UpdateShotCamera(Camera3D *camera)
{
    const Shot *s = &SHOTS[shot];
    float t = Clamp(shotTime / s->seconds, 0.0f, 1.0f);
    View  v = MixView(s->from, s->to, s->walking ? t : Smooth(t));   // she walks at a steady speed
    float roll = 0.0f;

    if (s->walking) {
        v.pos.y += fabsf(sinf(shotTime * 4.5f)) * 0.10f;
        v.pos.x += sinf(shotTime * 1.3f) * 0.6f;      // not quite a straight line
        roll     = sinf(shotTime * 1.6f) * 4.0f;
    }

    AimCamera(camera, v, roll);
    SetFog(SKY_COLOR, v.fog, 1.0f);
}

// ---------- Every frame ----------

bool SkipPressed()
{
    return totalTime > SKIP_DELAY && (IsKeyPressed(KEY_SPACE) || IsKeyPressed(KEY_ENTER));
}

void UpdateCutscene(Player *p, float dt)
{
    if (!playing) return;

    totalTime += dt;
    shotTime  += dt;
    UpdateDialogue(dt);

    if (SkipPressed()) { FinishCutscene(p); return; }
    if (shotTime >= SHOTS[shot].seconds) {
        if (shot + 1 >= SHOT_COUNT) { FinishCutscene(p); return; }
        StartShot(shot + 1);
    }
    UpdateShotCamera(&p->camera);
}

// ---------- Drawing ----------

// 0 = the picture, 1 = black
float BlackAmount()
{
    const Shot *s = &SHOTS[shot];
    if (s->black) return 1.0f;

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

    DrawRectangle(0, 0, w, h, Fade(BLACK, BlackAmount()));
    DrawRectangle(0, 0, w, bar, BLACK);
    DrawRectangle(0, h - bar, w, bar, BLACK);
    if (SHOTS[shot].title) DrawCutsceneTitle();
    DrawDialogue();
    DrawSkipHint();
}