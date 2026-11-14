#include <raylib.h>
#include "world.h"

// Zebra crossing that spans a road of the given width.
// alongZ = true  -> road runs along z, stripes spaced out along x
// alongZ = false -> road runs along x, stripes spaced out along z
void DrawZebraCrossing(float cx, float cz, bool alongZ, float roadWidth)
{
    const float STRIPE_W = 0.5f;    // width of each stripe
    const float STRIPE_L = 3.0f;    // length of each stripe (depth of the crosswalk)
    const float GAP      = 0.5f;    // space between stripes
    const float LINE_W   = 0.4f;    // thickness of the two border lines
    const float LINE_GAP = 0.6f;    // space between the stripes and each border line
    const float Y        = 0.04f;   // above the floor and the yellow lines
    Color paint = (Color){ 230, 228, 220, 255 };   // off-white; use WHITE for pure white

    int   count = (int)((roadWidth + GAP) / (STRIPE_W + GAP));
    float span  = count * STRIPE_W + (count - 1) * GAP;
    float start = -span / 2 + STRIPE_W / 2;

    // Stripes
    for (int i = 0; i < count; i++) {
        float off = start + i * (STRIPE_W + GAP);

        if (alongZ)
            DrawCube((Vector3){ cx + off, Y, cz }, STRIPE_W, 0.02f, STRIPE_L, paint);
        else
            DrawCube((Vector3){ cx, Y, cz + off }, STRIPE_L, 0.02f, STRIPE_W, paint);
    }

    // Two border lines, one on each side of the stripes
    float lineOff = STRIPE_L / 2 + LINE_GAP + LINE_W / 2;
    for (int side = -1; side <= 1; side += 2) {
        if (alongZ)
            DrawCube((Vector3){ cx, Y, cz + side * lineOff }, span, 0.02f, LINE_W, paint);
        else
            DrawCube((Vector3){ cx + side * lineOff, Y, cz }, LINE_W, 0.02f, span, paint);
    }
}

void DrawWorld()
{
    const float EDGE = 25.0f;           // half of the floor size (50 / 2)
    const float LEN  = 100.0f;          // how far the yellow lines run
    const float CUT  = 30.5f;           // where the yellow starts (just past the crosswalk)
    const float MID  = CUT + LEN / 2;    // center of each yellow line

    DrawPlane((Vector3){ 0.0f, 0.0f, 0.0f }, (Vector2){ 50.0f, 50.0f }, DARKGRAY);

    for (int side = -1; side <= 1; side += 2) {
        for (int i = 0; i < 2; i++) {
            float off = i * 0.5f;

            DrawCube((Vector3){ off, 0.02f, side * MID }, 0.3f, 0.02f, LEN, YELLOW);   // front/back
            DrawCube((Vector3){ side * MID, 0.02f, off }, LEN, 0.02f, 0.3f, YELLOW);   // left/right
        }
    }

    // Crosswalks, just outside the intersection on each road
    const float ROAD_W  = 50.0f;               // road width (same as the floor)
    const float ROAD_C  = 0.25f;               // middle of the two yellow lines
    const float CROSS_D = EDGE + 1.0f + 1.5f;  // floor edge + 1 gap + half a stripe length

    DrawZebraCrossing(ROAD_C,  CROSS_D, true,  ROAD_W);   // front
    DrawZebraCrossing(ROAD_C, -CROSS_D, true,  ROAD_W);   // back
    DrawZebraCrossing( CROSS_D, ROAD_C, false, ROAD_W);   // right
    DrawZebraCrossing(-CROSS_D, ROAD_C, false, ROAD_W);   // left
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