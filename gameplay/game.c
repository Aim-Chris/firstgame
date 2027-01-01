#include <raylib.h>
#include <world/world.h>
#include <player/player.h>
#include <music/music.h>
#include <window/window.h>
#include <items/item.h>
#include <inventory/inventory.h>
#include <net/net.h>
#include <net/remote.h>
#include <settings/settings.h>
#include <pause_menu/pause.h>
#include <story/story.h>
#include <player/health.h>
#include <player/dev.h>
#include <player/body.h>
#include <viewmodel/viewmodel.h>
#include <enemies/enemy.h>
#include <cutscene/cutscene.h>
#include <gameplay/game.h>

typedef struct {
    Player player;
    Music  music;
    bool   paused;
    int    settleFrames;   // frames to wait after closing the pause menu, so the mouse doesn't jump
} Game;

// ---------- Start and end ----------

// Everything back to the beginning, also used by "Try again"
void ResetGame(Game *g)
{
    ResetItems();               // every item back on the ground
    ResetAmmo();
    g->player = InitPlayer();
    StartHealth();
    StartStory();
    if (!DevMode()) StartEnemies();
}

void StartGame(Game *g)
{
    ResetGame(g);
    DisableCursor();
    SetTargetFPS(500);
    SetExitKey(KEY_NULL);       // ESC opens the pause menu, it must not close the window

    g->music        = InitMusic(MUSIC_PATH);
    g->paused       = false;
    g->settleFrames = 0;

    if (!DevMode()) StartCutscene(&g->player);
}

void EndGame(Game *g)
{
    CloseInventory(&g->player);
    StopCutscene();
    StopEnemies();
    EndStory();
    StopHealth();
    NetShutdown();              // leaves the multiplayer game, if there was one
    UnloadMusicStream(g->music);
    SaveSettings();
    EnableCursor();
}

// ---------- Pausing ----------

void PauseGame(Game *g)
{
    g->paused = true;
    OpenPauseMenu();
    EnableCursor();             // you need the mouse for the menu
}

void ResumeGame(Game *g)
{
    g->paused       = false;
    g->settleFrames = 1;        // skip one frame, the cursor jumps when it gets locked again
    DisableCursor();
}

// ---------- Inventory ----------

void ShowInventory()
{
    OpenInventory();
    EnableCursor();
}

// TAB or ESC closes it again. The same little wait as after the pause menu, because of the mouse.
void RunInventory(Game *g, float dt)
{
    if (IsKeyPressed(KEY_TAB) || IsKeyPressed(KEY_ESCAPE)) {
        CloseInventory(&g->player);
        ResumeGame(g);
        return;
    }
    UpdateInventory(&g->player, dt);
}

// Not while you switch to another window with ALT + TAB
bool InventoryKey()
{
    return IsKeyPressed(KEY_TAB) && !IsKeyDown(KEY_LEFT_ALT) && !CutscenePlaying() && !IsDead();
}

// ---------- One frame ----------

// Returns PAUSE_MAIN_MENU or PAUSE_QUIT when the player picked one of them in the pause menu
PauseResult UpdateGame(Game *g, float dt)
{
    UpdateFullscreen();
    UpdateMusic(g->music);
    SetMusicVolume(g->music, CutscenePlaying() ? MUSIC_VOLUME * CutsceneMusic() : MUSIC_VOLUME);
    if (!CutscenePlaying()) g->player.camera.fovy = settings.fov;   // so the FOV slider works while paused too

    PauseResult result = PAUSE_NONE;

    if (InventoryOpen()) {
        RunInventory(g, dt);
    } else if (!g->paused && IsKeyPressed(KEY_ESCAPE)) {
        PauseGame(g);
    } else if (g->paused) {
        result = UpdatePauseMenu();
        if (result == PAUSE_RESUME) { ResumeGame(g); result = PAUSE_NONE; }
    } else if (g->settleFrames > 0) {
        g->settleFrames--;
    } else if (InventoryKey()) {
        ShowInventory();
    } else if (CutscenePlaying()) {
        UpdateCutscene(&g->player, dt);
    } else if (IsDead()) {
        UpdateDeath(&g->player, dt);
        if (IsKeyPressed(KEY_ENTER)) ResetGame(g);
    } else if (IsKeyPressed(KEY_F1)) {
        ToggleDevMode(&g->player);
    } else if (DevMode()) {
        UpdateDevMode(&g->player, dt);
        UpdateHealth(dt);
    } else {
        UpdatePlayer(&g->player, dt);
        UpdatePlayerBody(&g->player, dt);
        UpdateHealth(dt);
        UpdateStory(dt);
        UpdateEnemies(&g->player, dt);
    }

    UpdateMultiplayer(g->player.camera, dt);   // keeps running while paused, so you stay connected
    return result;
}

bool RunGame()
{
    Game game;
    StartGame(&game);

    bool backToMenu = false;
    while (!WindowShouldClose()) {
        PauseResult result = UpdateGame(&game, GetFrameTime());

        if (result == PAUSE_MAIN_MENU) { backToMenu = true; break; }
        if (result == PAUSE_QUIT)      break;

        DrawFrame(&game.player, game.paused || InventoryOpen() || game.settleFrames > 0);
    }

    // One empty frame, so the click or Enter that picked "Back to Main Menu"
    // is over before the main menu opens. Without it, the menu starts a new game right away.
    BeginDrawing();
    EndDrawing();

    EndGame(&game);
    return backToMenu;
}