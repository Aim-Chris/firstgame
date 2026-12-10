#include <raylib.h>
#include <crosshair/crosshair.h>

#define LINE_LEN    10    // length of each crosshair arm
#define LINE_GAP    6     // empty space between the center and each arm
#define LINE_THICK  2     // thickness of the arms

static void DrawBox(int x, int y, int w, int h)
{
    DrawRectangle(x - 1, y - 1, w + 2, h + 2, (Color){ 0, 0, 0, 160 });   // dark outline so it shows on the grey fog
    DrawRectangle(x, y, w, h, WHITE);
}

void DrawCrosshair(bool holdingGun)
{
    int cx = GetScreenWidth() / 2;
    int cy = GetScreenHeight() / 2;

    if (!holdingGun) {
        return;
    }

    DrawBox(cx - LINE_GAP - LINE_LEN, cy - LINE_THICK / 2, LINE_LEN, LINE_THICK);   // left
    DrawBox(cx + LINE_GAP,            cy - LINE_THICK / 2, LINE_LEN, LINE_THICK);   // right
    DrawBox(cx - LINE_THICK / 2, cy - LINE_GAP - LINE_LEN, LINE_THICK, LINE_LEN);   // top
    DrawBox(cx - LINE_THICK / 2, cy + LINE_GAP,            LINE_THICK, LINE_LEN);   // bottom
}