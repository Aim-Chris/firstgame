#include <raylib.h>
#include <raymath.h>
#include <math.h>
#include <settings/settings.h>
#include <window/window.h>
#include <main_menu/options.h>

#define OPT_COLOR (Color){ 205, 207, 202, 255 }   // same as TITLE_COLOR in menu.c

#define SLIDER_COUNT   3
#define ROW_FULLSCREEN 3
#define ROW_BACK       4
#define ROW_COUNT      5

// These two live in menu.c, so the Options rows look exactly like the menu buttons
Rectangle RowRect(int row);
void DrawCenteredLabel(Rectangle r, const char *text, Color color);

typedef struct {
    const char *name;
    float      *value;     // the setting this slider changes
    float       min, max, step;
    float       shown;     // what the player sees = value * shown (volume 0 to 1 is shown as 0 to 100)
    const char *format;    // how to print the shown number
} Slider;

static Slider sliders[SLIDER_COUNT] = {
    { "FOV",         &settings.fov,         FOV_MIN,  FOV_MAX,  1.0f,  1.0f,   "%.0f"   },
    { "Sensitivity", &settings.sensitivity, SENS_MIN, SENS_MAX, 0.05f, 1.0f,   "%.2fx"  },
    { "Volume",      &settings.volume,      0.0f,     1.0f,     0.05f, 100.0f, "%.0f%%" },
};

static int optSelected;       // the highlighted row
static int dragRow = -1;      // the slider being dragged with the mouse, or -1

// ---------- Changing a setting ----------

float SliderFraction(Slider *s)
{
    return (*s->value - s->min) / (s->max - s->min);
}

void SetSlider(Slider *s, float value)
{
    value = s->min + roundf((value - s->min) / s->step) * s->step;   // snap to the step
    *s->value = Clamp(value, s->min, s->max);
    ApplyVolume();                                                    // the volume changes while you drag
}

void SetSliderFromMouse(Slider *s, Rectangle r)
{
    float t = Clamp((GetMousePosition().x - r.x) / r.width, 0.0f, 1.0f);
    SetSlider(s, s->min + t * (s->max - s->min));
}

// Left and right (or A and D) on the selected row
void AdjustRow(int row, int direction)
{
    if (row < SLIDER_COUNT) SetSlider(&sliders[row], *sliders[row].value + direction * sliders[row].step);
    else if (row == ROW_FULLSCREEN) ToggleFullscreenMode();
}

// ---------- Input ----------

void OpenOptions()
{
    optSelected = 0;
    dragRow = -1;
}

bool UpdateOptions()
{
    if (IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S)) optSelected = (optSelected + 1) % ROW_COUNT;
    if (IsKeyPressed(KEY_UP)   || IsKeyPressed(KEY_W)) optSelected = (optSelected + ROW_COUNT - 1) % ROW_COUNT;

    if (IsKeyPressed(KEY_RIGHT) || IsKeyPressedRepeat(KEY_RIGHT) || IsKeyPressed(KEY_D) || IsKeyPressedRepeat(KEY_D))
        AdjustRow(optSelected, 1);
    if (IsKeyPressed(KEY_LEFT)  || IsKeyPressedRepeat(KEY_LEFT)  || IsKeyPressed(KEY_A) || IsKeyPressedRepeat(KEY_A))
        AdjustRow(optSelected, -1);

    if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER) || IsKeyPressed(KEY_SPACE)) {
        if (optSelected == ROW_BACK) return true;
        if (optSelected == ROW_FULLSCREEN) ToggleFullscreenMode();
    }

    // The mouse picks a row when it moves over it. Left click presses a button or grabs a slider
    Vector2 mouse = GetMousePosition();
    Vector2 move  = GetMouseDelta();
    for (int i = 0; i < ROW_COUNT; i++) {
        if (!CheckCollisionPointRec(mouse, RowRect(i))) continue;

        if (move.x != 0 || move.y != 0) optSelected = i;
        if (!IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) continue;

        if (i < SLIDER_COUNT)           dragRow = i;
        else if (i == ROW_FULLSCREEN)   ToggleFullscreenMode();
        else                            return true;
    }

    // A grabbed slider follows the mouse, even if it leaves the row while you drag
    if (dragRow >= 0) {
        if (IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
            optSelected = dragRow;
            SetSliderFromMouse(&sliders[dragRow], RowRect(dragRow));
        } else {
            dragRow = -1;
        }
    }
    return false;
}

// ---------- Drawing ----------

const char *RowText(int row)
{
    if (row < SLIDER_COUNT) {
        Slider *s = &sliders[row];
        const char *number = TextFormat(s->format, *s->value * s->shown);
        return TextFormat("%s: %s", s->name, number);
    }
    if (row == ROW_FULLSCREEN) return IsWindowFullscreen() ? "Display: Fullscreen" : "Display: Windowed";
    return "Back";
}

void DrawOptions()
{
    for (int i = 0; i < ROW_COUNT; i++) {
        Rectangle r = RowRect(i);
        bool on = (i == optSelected);

        DrawRectangleRec(r, Fade(BLACK, on ? 0.65f : 0.35f));

        if (i < SLIDER_COUNT) {   // the filled part shows where the slider is
            Rectangle fill = r;
            fill.width = r.width * SliderFraction(&sliders[i]);
            DrawRectangleRec(fill, Fade(OPT_COLOR, 0.22f));
        }

        DrawRectangleLinesEx(r, on ? 3 : 1, on ? OPT_COLOR : Fade(OPT_COLOR, 0.3f));
        DrawCenteredLabel(r, RowText(i), OPT_COLOR);
    }

    int fs = GetScreenHeight() / 40;
    const char *hint = "Drag a slider, or use A and D";
    DrawText(hint, (GetScreenWidth() - MeasureText(hint, fs)) / 2, (int)(GetScreenHeight() * 0.925f), fs, Fade(OPT_COLOR, 0.6f));
}