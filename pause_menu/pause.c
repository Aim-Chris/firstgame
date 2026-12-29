#include <raylib.h>
#include <settings/settings.h>
#include <main_menu/options.h>
#include <pause_menu/pause.h>

#define PAUSE_TITLE    "PAUSED"
#define PAUSE_COLOR    (Color){ 205, 207, 202, 255 }   // same as TITLE_COLOR in menu.c
#define PAUSE_SHADOW   (Color){ 90, 12, 12, 255 }      // same as TITLE_SHADOW in menu.c
#define PAUSE_DIM      (Color){ 0, 0, 0, 150 }         // darkens the frozen game behind the menu
#define PAUSE_ITEMS    4

// These two live in menu.c, so the pause buttons look exactly like the main menu buttons
Rectangle RowRect(int row);
void DrawCenteredLabel(Rectangle r, const char *text, Color color);

typedef enum { PAUSE_SCREEN_LIST, PAUSE_SCREEN_OPTIONS } PauseScreen;

static const char *pauseLabels[PAUSE_ITEMS] = { "Back to Game", "Back to Main Menu", "Options", "Close Game" };

static PauseScreen pauseScreen;
static int         pauseSelected;

void OpenPauseMenu()
{
    pauseScreen   = PAUSE_SCREEN_LIST;
    pauseSelected = 0;
}

// What happens when a button is pressed
PauseResult ActivatePauseItem(int item)
{
    switch (item) {
    case 0:  return PAUSE_RESUME;
    case 1:  return PAUSE_MAIN_MENU;
    case 2:  pauseScreen = PAUSE_SCREEN_OPTIONS; OpenOptions(); return PAUSE_NONE;
    default: return PAUSE_QUIT;
    }
}

PauseResult UpdatePauseList()
{
    if (IsKeyPressed(KEY_ESCAPE)) return PAUSE_RESUME;   // ESC again closes the menu

    if (IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S)) pauseSelected = (pauseSelected + 1) % PAUSE_ITEMS;
    if (IsKeyPressed(KEY_UP)   || IsKeyPressed(KEY_W)) pauseSelected = (pauseSelected + PAUSE_ITEMS - 1) % PAUSE_ITEMS;

    // The mouse picks a button when it moves over one, and left click presses it
    Vector2 mouse = GetMousePosition();
    Vector2 move  = GetMouseDelta();
    for (int i = 0; i < PAUSE_ITEMS; i++) {
        if (!CheckCollisionPointRec(mouse, RowRect(i))) continue;

        if (move.x != 0 || move.y != 0) pauseSelected = i;
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) return ActivatePauseItem(i);
    }

    if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER) || IsKeyPressed(KEY_SPACE))
        return ActivatePauseItem(pauseSelected);
    return PAUSE_NONE;
}

PauseResult UpdatePauseMenu()
{
    if (pauseScreen == PAUSE_SCREEN_LIST) return UpdatePauseList();

    // Options: the same screen as in the main menu
    if (IsKeyPressed(KEY_ESCAPE) || UpdateOptions()) {
        SaveSettings();
        pauseScreen = PAUSE_SCREEN_LIST;
    }
    return PAUSE_NONE;
}

// ---------- Drawing ----------

void DrawPauseTitle()
{
    float size    = GetScreenHeight() * 0.13f;
    float spacing = size * 0.12f;
    Font  font    = GetFontDefault();

    Vector2 dim = MeasureTextEx(font, PAUSE_TITLE, size, spacing);
    Vector2 pos = { (GetScreenWidth() - dim.x) / 2, GetScreenHeight() * 0.16f };

    DrawTextEx(font, PAUSE_TITLE, (Vector2){ pos.x + size * 0.04f, pos.y + size * 0.04f }, size, spacing, PAUSE_SHADOW);
    DrawTextEx(font, PAUSE_TITLE, pos, size, spacing, PAUSE_COLOR);
}

void DrawPauseButtons()
{
    for (int i = 0; i < PAUSE_ITEMS; i++) {
        Rectangle r = RowRect(i);
        bool on = (i == pauseSelected);

        DrawRectangleRec(r, Fade(BLACK, on ? 0.65f : 0.35f));
        DrawRectangleLinesEx(r, on ? 3 : 1, on ? PAUSE_COLOR : Fade(PAUSE_COLOR, 0.3f));
        DrawCenteredLabel(r, pauseLabels[i], PAUSE_COLOR);
    }
}

void DrawPauseMenu()
{
    DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), PAUSE_DIM);
    DrawPauseTitle();

    if (pauseScreen == PAUSE_SCREEN_LIST) DrawPauseButtons();
    else                                  DrawOptions();
}