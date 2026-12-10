#include <raylib.h>
#include <string.h>
#include <window/window.h>
#include <net/net.h>
#include <main_menu/menu.h>

#define GAME_TITLE     "SILENT ROAD"
#define MENU_BG        (Color){ 22, 24, 24, 255 }
#define TITLE_COLOR    (Color){ 205, 207, 202, 255 }
#define TITLE_SHADOW   (Color){ 90, 12, 12, 255 }
#define SNOW_COUNT     140
#define MESSAGE_TIME   2.5f
#define MAX_ITEMS      3
#define IP_MAX_LENGTH  15          // "255.255.255.255"

typedef enum { SCREEN_MAIN, SCREEN_MULTI, SCREEN_JOIN } Screen;

typedef struct { float x, y, speed, drift, size; } Flake;   // x and y are 0 to 1 of the screen

static Screen      screen;
static const char *labels[MAX_ITEMS];
static int         itemCount;
static int         rowOffset;      // empty rows above the buttons (the Join screen puts the IP box there)
static int         selected;

static char        ipText[IP_MAX_LENGTH + 1] = "127.0.0.1";
static float       messageTimer;
static const char *message = "";

static Flake flakes[SNOW_COUNT];

// ---------- Snow behind the menu ----------

static void InitMenuSnow(void)
{
    for (int i = 0; i < SNOW_COUNT; i++) {
        flakes[i].x     = GetRandomValue(0, 1000) / 1000.0f;
        flakes[i].y     = GetRandomValue(0, 1000) / 1000.0f;
        flakes[i].speed = 0.04f + GetRandomValue(0, 100) / 1000.0f;
        flakes[i].drift = (GetRandomValue(0, 100) - 50) / 3000.0f;
        flakes[i].size  = 1.0f + GetRandomValue(0, 20) / 10.0f;
    }
}

static void UpdateMenuSnow(float dt)
{
    for (int i = 0; i < SNOW_COUNT; i++) {
        flakes[i].y += flakes[i].speed * dt;
        flakes[i].x += flakes[i].drift * dt;
        if (flakes[i].y > 1.0f) { flakes[i].y = 0.0f; flakes[i].x = GetRandomValue(0, 1000) / 1000.0f; }
        if (flakes[i].x < 0.0f) flakes[i].x += 1.0f;
        if (flakes[i].x > 1.0f) flakes[i].x -= 1.0f;
    }
}

static void DrawMenuSnow(void)
{
    int w = GetScreenWidth(), h = GetScreenHeight();
    for (int i = 0; i < SNOW_COUNT; i++)
        DrawCircleV((Vector2){ flakes[i].x * w, flakes[i].y * h }, flakes[i].size, Fade(WHITE, 0.35f));
}

// ---------- Screens ----------

static void ShowMessage(const char *text)
{
    message = text;
    messageTimer = MESSAGE_TIME;
}

static void SetScreen(Screen s)
{
    screen    = s;
    selected  = 0;
    rowOffset = 0;

    switch (s) {
    case SCREEN_MAIN:
        labels[0] = "Single Player"; labels[1] = "Multiplayer"; labels[2] = "Options";
        itemCount = 3;
        break;
    case SCREEN_MULTI:
        labels[0] = "Host Game"; labels[1] = "Join Game"; labels[2] = "Back";
        itemCount = 3;
        break;
    case SCREEN_JOIN:
        labels[0] = "Connect"; labels[1] = "Back";
        itemCount = 2;
        rowOffset = 1;   // row 0 is the IP box
        break;
    }
}

// ---------- Layout ----------

static Rectangle RowRect(int row)
{
    float w = GetScreenWidth(), h = GetScreenHeight();
    float bw = w * 0.26f, bh = h * 0.07f, gap = h * 0.02f;
    float top = h * 0.46f;
    return (Rectangle){ (w - bw) / 2, top + row * (bh + gap), bw, bh };
}

static Rectangle ButtonRect(int i) { return RowRect(i + rowOffset); }

// ---------- Drawing ----------

static void DrawTitle(void)
{
    float size    = GetScreenHeight() * 0.13f;
    float spacing = size * 0.12f;
    Font  font    = GetFontDefault();

    Vector2 dim = MeasureTextEx(font, GAME_TITLE, size, spacing);
    Vector2 pos = { (GetScreenWidth() - dim.x) / 2, GetScreenHeight() * 0.16f };

    DrawTextEx(font, GAME_TITLE, (Vector2){ pos.x + size * 0.04f, pos.y + size * 0.04f }, size, spacing, TITLE_SHADOW);
    DrawTextEx(font, GAME_TITLE, pos, size, spacing, TITLE_COLOR);
}

// Text centered inside a rectangle, in the same font and spacing as the title
static void DrawCenteredLabel(Rectangle r, const char *text, Color color)
{
    Font  font    = GetFontDefault();
    float fs      = r.height * 0.5f;
    float spacing = fs * 0.12f;

    Vector2 dim = MeasureTextEx(font, text, fs, spacing);
    DrawTextEx(font, text, (Vector2){ r.x + (r.width - dim.x) / 2, r.y + (r.height - dim.y) / 2 },
               fs, spacing, color);
}

static void DrawButtons(void)
{
    for (int i = 0; i < itemCount; i++) {
        Rectangle r = ButtonRect(i);
        bool on = (i == selected);

        DrawRectangleRec(r, Fade(BLACK, on ? 0.65f : 0.35f));
        DrawRectangleLinesEx(r, on ? 3 : 1, on ? TITLE_COLOR : Fade(TITLE_COLOR, 0.3f));
        DrawCenteredLabel(r, labels[i], TITLE_COLOR);
    }
}

// The box where you type the host's IP address
static void DrawIpBox(void)
{
    Rectangle r = RowRect(0);
    bool blink = ((int)(GetTime() * 2.0) % 2) == 0;

    DrawRectangleRec(r, Fade(BLACK, 0.75f));
    DrawRectangleLinesEx(r, 2, TITLE_COLOR);
    DrawCenteredLabel(r, TextFormat("%s%s", ipText, blink ? "_" : " "), TITLE_COLOR);

    int fs = GetScreenHeight() / 40;
    const char *hint = "Host IP address";
    DrawText(hint, (int)(r.x + (r.width - MeasureText(hint, fs)) / 2), (int)(r.y - fs * 1.6f), fs, Fade(TITLE_COLOR, 0.6f));
}

static void DrawMessage(void)
{
    if (messageTimer <= 0.0f) return;

    int fs = GetScreenHeight() / 36;
    Rectangle last = ButtonRect(itemCount - 1);
    DrawText(message, (GetScreenWidth() - MeasureText(message, fs)) / 2,
             (int)(last.y + last.height + GetScreenHeight() * 0.04f), fs,
             Fade(YELLOW, messageTimer < 0.5f ? messageTimer / 0.5f : 1.0f));
}

// ---------- Choosing things ----------

// Returns true when a game should start (single player, host or join)
static bool Activate(int item)
{
    switch (screen) {
    case SCREEN_MAIN:
        if (item == 0) return true;
        if (item == 1) SetScreen(SCREEN_MULTI);
        else           ShowMessage("Options are coming soon");
        break;

    case SCREEN_MULTI:
        if (item == 0) {
            if (NetHost(NET_DEFAULT_PORT)) return true;
            ShowMessage("Could not host. Is the port already in use?");
        } else if (item == 1) {
            SetScreen(SCREEN_JOIN);
        } else {
            SetScreen(SCREEN_MAIN);
        }
        break;

    case SCREEN_JOIN:
        if (item == 0) {
            if (NetJoin(ipText, NET_DEFAULT_PORT)) return true;
            ShowMessage("That is not a valid IP address");
        } else {
            SetScreen(SCREEN_MULTI);
        }
        break;
    }
    return false;
}

// ---------- Input ----------

// Typing into the IP box: digits and dots only
static void HandleIpTyping(void)
{
    int len = (int)strlen(ipText);

    for (int c = GetCharPressed(); c != 0; c = GetCharPressed()) {
        bool allowed = (c >= '0' && c <= '9') || c == '.';
        if (allowed && len < IP_MAX_LENGTH) {
            ipText[len++] = (char)c;
            ipText[len]   = '\0';
        }
    }

    if ((IsKeyPressed(KEY_BACKSPACE) || IsKeyPressedRepeat(KEY_BACKSPACE)) && len > 0)
        ipText[len - 1] = '\0';
}

// ESC goes back one screen. It returns true if ESC was pressed on the main screen (quit).
static bool HandleEscape(void)
{
    if (!IsKeyPressed(KEY_ESCAPE)) return false;

    if (screen == SCREEN_MAIN)  return true;
    if (screen == SCREEN_JOIN)  SetScreen(SCREEN_MULTI);
    else                        SetScreen(SCREEN_MAIN);
    return false;
}

static bool HandleInput(void)
{
    if (screen == SCREEN_JOIN) HandleIpTyping();

    if (IsKeyPressed(KEY_DOWN) || (IsKeyPressed(KEY_S) && screen != SCREEN_JOIN)) selected = (selected + 1) % itemCount;
    if (IsKeyPressed(KEY_UP)   || (IsKeyPressed(KEY_W) && screen != SCREEN_JOIN)) selected = (selected + itemCount - 1) % itemCount;

    // The mouse picks a button when it moves over one, and left click presses it
    Vector2 mouse = GetMousePosition();
    Vector2 move  = GetMouseDelta();
    for (int i = 0; i < itemCount; i++) {
        if (CheckCollisionPointRec(mouse, ButtonRect(i))) {
            if (move.x != 0 || move.y != 0) selected = i;
            if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) return Activate(i);
        }
    }

    if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER)) return Activate(selected);
    if (IsKeyPressed(KEY_SPACE) && screen != SCREEN_JOIN)      return Activate(selected);
    return false;
}

// ---------- The menu loop ----------

bool ShowMainMenu(void)
{
    EnableCursor();            // the menu needs a visible, moving mouse
    SetExitKey(KEY_NULL);      // ESC means "back" here, so it must not close the window
    SetTargetFPS(60);
    InitMenuSnow();
    SetScreen(SCREEN_MAIN);
    messageTimer = 0.0f;

    bool start = false;
    while (!WindowShouldClose()) {
        UpdateFullscreen();
        UpdateMenuSnow(GetFrameTime());
        if (messageTimer > 0.0f) messageTimer -= GetFrameTime();

        if (HandleEscape()) break;
        if (HandleInput()) { start = true; break; }

        BeginDrawing();
            ClearBackground(MENU_BG);
            DrawMenuSnow();
            DrawTitle();
            if (screen == SCREEN_JOIN) DrawIpBox();
            DrawButtons();
            DrawMessage();
        EndDrawing();
    }

    SetExitKey(KEY_ESCAPE);    // back to normal for the game
    return start;
}