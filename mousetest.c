#include <raylib.h>

int main(void)
{
    InitWindow(800, 450, "mouse test");
    SetTargetFPS(60);
    DisableCursor();

    int frames = 0;
    while (!WindowShouldClose()) {
      if (frames = 0) DisableCursor();
      frames++;
        Vector2 d = GetMouseDelta();
        Vector2 p = GetMousePosition();

        BeginDrawing();
            ClearBackground(RAYWHITE);
            DrawText(TextFormat("delta: %.1f, %.1f", d.x, d.y), 20, 20, 30, BLACK);
            DrawText(TextFormat("pos:   %.1f, %.1f", p.x, p.y), 20, 60, 30, BLACK);
        EndDrawing();
    }

    CloseWindow();
    return 0;
}