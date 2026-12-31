#include <raylib.h>
#include <raymath.h>
#include <story/dialogue.h>

#define MAX_LINES    16
#define LINE_GAP     0.4f     // silence between two lines
#define FADE_TIME    0.3f
#define TEXT_SIZE    34       // at 1080p, it scales with the window
#define TEXT_HEIGHT  0.80f    // how far down the screen

typedef struct {
    const char *text;
    float       seconds;
} Line;

static Line  lines[MAX_LINES];
static int   lineCount;
static float lineTime;        // how long the first line has been showing

void Say(const char *text, float seconds)
{
    if (lineCount < MAX_LINES) lines[lineCount++] = (Line){ text, seconds };
}

void ClearLines()
{
    lineCount = 0;
    lineTime  = 0.0f;
}

bool IsTalking()
{
    return lineCount > 0;
}

void NextLine()
{
    for (int i = 1; i < lineCount; i++) lines[i - 1] = lines[i];
    lineCount--;
    lineTime = 0.0f;
}

void UpdateDialogue(float dt)
{
    if (lineCount == 0) return;
    lineTime += dt;
    if (lineTime >= lines[0].seconds + LINE_GAP) NextLine();
}

void DrawDialogue()
{
    if (lineCount == 0 || lineTime >= lines[0].seconds) return;

    float fadeIn  = lineTime / FADE_TIME;
    float fadeOut = (lines[0].seconds - lineTime) / FADE_TIME;
    float alpha   = Clamp(fminf(fadeIn, fadeOut), 0.0f, 1.0f);

    int size = TEXT_SIZE * GetScreenHeight() / 1080;
    int w = MeasureText(lines[0].text, size);
    int x = (GetScreenWidth() - w) / 2;
    int y = (int)(GetScreenHeight() * TEXT_HEIGHT);
    int pad = size / 2;

    DrawRectangle(x - pad, y - pad / 2, w + pad * 2, size + pad, Fade(BLACK, 0.55f * alpha));
    DrawText(lines[0].text, x, y, size, Fade(RAYWHITE, alpha));
}