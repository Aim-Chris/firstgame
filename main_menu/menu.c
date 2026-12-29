#include <raylib.h>
#include <string.h>
#include <window/window.h>
#include <math.h>
#include <net/net.h>
#include <world/world.h>
#include <main_menu/menu.h>
#include <main_menu/options.h>
#include <settings/settings.h>

#define GAME_TITLE     "SILENT ROAD"
#define TITLE_COLOR    (Color){ 205, 207, 202, 255 }
#define TITLE_SHADOW   (Color){ 90, 12, 12, 255 }
#define MESSAGE_TIME   2.5f
#define MAX_ITEMS      4
#define IP_MAX_LENGTH  15          // "255.255.255.255"
#define MENU_SONG     "assets/music/White Noiz.mp3"
#define MENU_VOLUME   0.6f
#define SPIN_SECONDS  90.0f        // time for one full 360 degree turn
#define CAM_X         0.0f         // where the menu camera stands
#define CAM_Y         3.0f
#define CAM_Z         0.0f
#define CAM_PITCH     -0.04f       // slight look down
#define MENU_SKY      (Color){ 150, 152, 149, 255 }   // same fog grey as the game sky
#define MENU_DIM      (Color){ 0, 0, 0, 90 }   // darkens the world so the text stays readable
#define IP_FILE        "last_ip.txt"   // the last IP you connected to, saved next to game.exe

typedef enum { 
    SCREEN_MAIN, SCREEN_MULTI, SCREEN_JOIN, SCREEN_OPTIONS 
} Screen;

static Screen screen;
static const char *labels[MAX_ITEMS];
static int itemCount;
static int rowOffset;      // empty rows above the buttons (the Join screen puts the IP box there)
static int selected;

static char ipText[IP_MAX_LENGTH + 1] = "127.0.0.1";
static float messageTimer;
static bool wantsQuit;      // "Close Game" was pressed
static const char *message = "";

static float spinAngle;      // radians, 0 to 2*PI

static Music menuSong;
static bool songLoaded;

// ---------- Screens ----------

void ShowMessage(const char *text)
{
    message = text;
    messageTimer = MESSAGE_TIME;
}

void SetScreen(Screen s)
{
    screen    = s;
    selected  = 0;
    rowOffset = 0;

    switch (s) {
    case SCREEN_MAIN:
        labels[0] = "Single Player"; labels[1] = "Multiplayer"; labels[2] = "Options"; labels[3] = "Close Game";
        itemCount = 4;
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
    case SCREEN_OPTIONS:
        itemCount = 0;   // options.c draws and handles its own rows
        OpenOptions();
        break;
    }
}

// ---------- Layout ----------

Rectangle RowRect(int row)
{
    float w = GetScreenWidth(), h = GetScreenHeight();
    float bw = w * 0.26f, bh = h * 0.07f, gap = h * 0.02f;
    float top = h * 0.46f;
    return (Rectangle){ (w - bw) / 2, top + row * (bh + gap), bw, bh };
}

Rectangle ButtonRect(int i) { return RowRect(i + rowOffset); }

// ---------- Drawing ----------

void DrawTitle()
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
void DrawCenteredLabel(Rectangle r, const char *text, Color color)
{
    Font  font    = GetFontDefault();
    float fs      = r.height * 0.5f;
    float spacing = fs * 0.12f;

    Vector2 dim = MeasureTextEx(font, text, fs, spacing);
    DrawTextEx(font, text, (Vector2){ r.x + (r.width - dim.x) / 2, r.y + (r.height - dim.y) / 2 },
               fs, spacing, color);
}

void DrawButtons()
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
void DrawIpBox()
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

void DrawMessage()
{
    if (messageTimer <= 0.0f) return;

    int fs = GetScreenHeight() / 36;
    Rectangle last = ButtonRect(itemCount - 1);
    DrawText(message, (GetScreenWidth() - MeasureText(message, fs)) / 2,
             (int)(last.y + last.height + GetScreenHeight() * 0.04f), fs,
             Fade(YELLOW, messageTimer < 0.5f ? messageTimer / 0.5f : 1.0f));
}

// ---------- Remembering the last IP ----------

void LoadSavedIp()
{
    if (!FileExists(IP_FILE)) return;

    char *text = LoadFileText(IP_FILE);
    if (text == NULL) return;

    // Keep only digits and dots, so a damaged file can't put junk in the box
    int len = 0;
    for (int i = 0; text[i] != '\0' && len < IP_MAX_LENGTH; i++)
        if ((text[i] >= '0' && text[i] <= '9') || text[i] == '.') ipText[len++] = text[i];

    if (len > 0) ipText[len] = '\0';
    UnloadFileText(text);
}

void SaveIp()
{
    SaveFileText(IP_FILE, ipText);
}

// ---------- Choosing things ----------

// Returns true when a game should start (single player, host or join)
bool Activate(int item)
{
    switch (screen) {
    case SCREEN_MAIN:
        if (item == 0) return true;
        if (item == 1) SetScreen(SCREEN_MULTI);
        else if (item == 2) SetScreen(SCREEN_OPTIONS);
        else wantsQuit = true;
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

    case SCREEN_OPTIONS: 
        break;

    case SCREEN_JOIN:
        if (item == 0) {
            if (NetJoin(ipText, NET_DEFAULT_PORT)) { SaveIp(); return true; }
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
void HandleIpTyping()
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
bool HandleEscape()
{
    if (!IsKeyPressed(KEY_ESCAPE)) return false;

    if (screen == SCREEN_MAIN)  return true;
    if (screen == SCREEN_JOIN)  SetScreen(SCREEN_MULTI);
    else                        SetScreen(SCREEN_MAIN);
    return false;
}

bool HandleInput()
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

// ---------- The spinning world behind the menu ----------

Camera3D MenuCamera()
{
    Camera3D camera = { 0 };
    camera.position   = (Vector3){ CAM_X, CAM_Y, CAM_Z };
    camera.target     = (Vector3){ CAM_X + sinf(spinAngle), CAM_Y + CAM_PITCH, CAM_Z + cosf(spinAngle) };
    camera.up         = (Vector3){ 0.0f, 1.0f, 0.0f };
    camera.fovy       = settings.fov;
    camera.projection = CAMERA_PERSPECTIVE;
    return camera;
}

void UpdateMenuWorld(float dt)
{
    spinAngle += (2.0f * PI / SPIN_SECONDS) * dt;
    if (spinAngle > 2.0f * PI) spinAngle -= 2.0f * PI;

    Camera3D camera = MenuCamera();
    UpdateFog(camera.position);               // same fog and snow updates as DrawFrame
    UpdateSnow(camera.position, dt);
}

void DrawMenuWorld()
{
    Camera3D camera = MenuCamera();

    BeginMode3D(camera);
        DrawWorld();
        DrawSnow(camera);                     // after the world so it blends over it
    EndMode3D();

    DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), MENU_DIM);
}

// ---------- Menu music ----------

void StartMenuSong()
{
    songLoaded = false;

    if (!IsAudioDeviceReady()) {
        TraceLog(LOG_WARNING, "MENU: audio device is not ready, call InitAudioDevice() before ShowMainMenu()");
        return;
    }

    if (!FileExists(MENU_SONG)) {
        TraceLog(LOG_WARNING, "MENU: song not found: %s (working dir: %s)", MENU_SONG, GetWorkingDirectory());
        return;
    }

    menuSong = LoadMusicStream(MENU_SONG);
    if (!IsMusicValid(menuSong)) {
        TraceLog(LOG_WARNING, "MENU: could not load song: %s", MENU_SONG);
        return;
    }

    menuSong.looping = true;
    SetMusicVolume(menuSong, MENU_VOLUME);
    PlayMusicStream(menuSong);
    songLoaded = true;
}

void StopMenuSong()
{
    if (!songLoaded) return;
    songLoaded = false;
    StopMusicStream(menuSong);
    UnloadMusicStream(menuSong);
}

// ---------- The menu loop ----------

bool ShowMainMenu()
{
    EnableCursor();            // the menu needs a visible, moving mouse
    SetExitKey(KEY_NULL);      // ESC means "back" here, so it must not close the window
    SetTargetFPS(60);
    LoadSavedIp();
    StartMenuSong();
    spinAngle = 0.0f;
    SetScreen(SCREEN_MAIN);
    messageTimer = 0.0f;
    wantsQuit = false;

    bool start = false;
    while (!WindowShouldClose()) {
        UpdateFullscreen();
        if (songLoaded) UpdateMusicStream(menuSong);
        UpdateMenuWorld(GetFrameTime());
        if (messageTimer > 0.0f) messageTimer -= GetFrameTime();

        if (HandleEscape()) break;
        if (screen == SCREEN_OPTIONS) { 
            if (UpdateOptions()) SetScreen(SCREEN_MAIN); 
        }
        else if (HandleInput()){ 
            start = true; 
            break; 
        }
        if (wantsQuit) break;

        BeginDrawing();
            ClearBackground(MENU_SKY);
            DrawMenuWorld();
            DrawTitle();
            if (screen == SCREEN_JOIN) DrawIpBox();
            if (screen == SCREEN_OPTIONS) DrawOptions();
            else { DrawButtons(); DrawMessage(); }
        EndDrawing();
    }
    SaveSettings();
    StopMenuSong();            // the game has its own music
    SetExitKey(KEY_ESCAPE);    // back to normal for the game
    return start;
}