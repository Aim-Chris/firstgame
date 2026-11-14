#include <raylib.h>
#include "world.h"

void DrawWorld()
{
    const float EDGE = 25.0f;
    const float LEN  = 100.0f;
    const float MID  = EDGE + LEN / 2;

    DrawPlane((Vector3){ 0.0f, 0.0f, 0.0f }, (Vector2){ 50.0f, 50.0f }, DARKGRAY);

    for (int side = -1; side <= 1; side += 2) {
        for (int i = 0; i < 2; i++) {
            float off = i * 0.5f;

            DrawCube((Vector3){ off, 0.02f, side * MID }, 0.3f, 0.02f, LEN, YELLOW);
            DrawCube((Vector3){ side * MID, 0.02f, off }, LEN, 0.02f, 0.3f, YELLOW);
        }
    }
}

void DrawFrame(Player *p)
{
    BeginDrawing();
        ClearBackground(BLACK);
        BeginMode3D(p->camera);
            DrawWorld();
        EndMode3D();
        DrawText("WASD - Move | Mouse - Look | Space - Jump | F11 - Fullscreen | ESC - Quit", 10, 10, 20, DARKGRAY);
        DrawFPS(10, 40);
    EndDrawing();
}