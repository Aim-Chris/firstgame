#include <raylib.h>
#include <math.h>
//#include <main_menu/menu.h>
typedef struct {
    Camera3D camera;
    Vector3 velocity;
    float yaw;
    float pitch;
    bool isGrounded;
} Player;

#define SPEED             5.0f
#define MOUSE_SENS        0.003f
#define GRAVITY          -20.0f
#define JUMP_FORCE        8.0f
#define EYE_HEIGHT        2.0f
#define MUSIC_PATH   "assets/music/The Day Of Night.mp3"   // put your own file here
#define MUSIC_VOLUME 0.1f

Player InitPlayer()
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

void UpdateMovement(Player *p, Vector3 forward, float dt)
{
    Vector3 move = { 0 };

    if (IsKeyDown(KEY_W)) { move.x += forward.x; move.z += forward.z; }
    if (IsKeyDown(KEY_S)) { move.x -= forward.x; move.z -= forward.z; }
    if (IsKeyDown(KEY_A)) { move.x += forward.z; move.z -= forward.x; } // left
    if (IsKeyDown(KEY_D)) { move.x -= forward.z; move.z += forward.x; } // right

    float length = sqrtf(move.x*move.x + move.z*move.z);
    if (length > 0.0f) {
        move.x = (move.x / length) * SPEED;
        move.z = (move.z / length) * SPEED;
    }

    p->camera.position.x += move.x * dt;
    p->camera.position.z += move.z * dt;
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


void DrawWorld()
{
    const float EDGE = 25.0f;     // half of the grid size (50 / 2)
    const float LEN  = 100.0f;    // how far the lines extend past the grid
    const float MID  = EDGE + LEN / 2;   // center of each line = 75

    DrawPlane((Vector3){ 0.0f, 0.0f, 0.0f }, (Vector2){ 50.0f, 50.0f }, DARKGRAY);

    for (int side = -1; side <= 1; side += 2) {
        for (int i = 0; i < 2; i++) {
            float off = i * 0.5f;

            // Front/back: run along z, from the grid edge outward
            DrawCube((Vector3){ off, 0.02f, side * MID }, 0.3f, 0.02f, LEN, YELLOW);

            // Left/right: run along x, from the grid edge outward
            DrawCube((Vector3){ side * MID, 0.02f, off }, LEN, 0.02f, 0.3f, YELLOW);
        }
    }
    //DrawCubeWires((Vector3){ 0.0f, 1.0f, 0.0f }, 2.0f, 2.0f, 2.0f, MAROON);
    //DrawCube((Vector3){ 5.0f, 1.0f, 3.0f }, 2.0f, 2.0f, 2.0f, BLUE);
    //DrawCube((Vector3){ -4.0f, 1.0f, -2.0f }, 2.0f, 2.0f, 2.0f, GREEN);
}



void DrawFrame(Player *p)
{
    BeginDrawing();
        ClearBackground(BLACK);
        BeginMode3D(p->camera);
            DrawWorld();
        EndMode3D();
        DrawText("WASD - Move | Mouse - Look | Space - Jump | ESC - Quit", 10, 10, 20, DARKGRAY);
        DrawFPS(10, 40);
    EndDrawing();
}

Music InitMusic(char *path)
{
    InitAudioDevice();

    Music music = LoadMusicStream(path);
    if (IsMusicValid(music)) {   // use IsMusicReady() on raylib < 5.5
        music.looping = true;
        SetMusicVolume(music, MUSIC_VOLUME);
        PlayMusicStream(music);
    } else {
        TraceLog(LOG_WARNING, "Could not load music: %s", path);
    }
    return music;
}

void UpdateMusic(Music music)
{
    UpdateMusicStream(music);   // must be called every frame

    // Optional: M to pause/resume
    if (IsKeyPressed(KEY_M)) {
        if (IsMusicStreamPlaying(music)) PauseMusicStream(music);
        else                             ResumeMusicStream(music);
    }
}
void UpdateFullscreen()
{
    if (IsKeyPressed(KEY_F11)) {
        if (!IsWindowFullscreen()) {
            int monitor = GetCurrentMonitor();
            SetWindowSize(GetMonitorWidth(monitor), GetMonitorHeight(monitor));
            ToggleFullscreen();
        } else {
            ToggleFullscreen();
            SetWindowSize(1920, 1080);
        }
    }
}

int main(int argc, char *argv[])
{
    InitWindow(1920, 1080, "Silent Hill");
    DisableCursor();
    SetTargetFPS(500);

    Player player = InitPlayer();
    Music music = InitMusic(MUSIC_PATH);

    while (!WindowShouldClose()) {
        UpdateFullscreen();
        UpdateMusic(music);
        UpdatePlayer(&player, GetFrameTime());
        DrawFrame(&player);
    }

    UnloadMusicStream(music);
    CloseAudioDevice();
    CloseWindow();
    return 0;
}