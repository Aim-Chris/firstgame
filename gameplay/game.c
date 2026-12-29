#include <raylib.h>
#include <world/world.h>
#include <player/player.h>
#include <music/music.h>
#include <window/window.h>
#include <items/item.h>
#include <net/net.h>
#include <net/remote.h>
#include <settings/settings.h>
#include <pause_menu/pause.h>
#include <gameplay/game.h>

typedef struct {
    Player player;
    Music  music;
    bool   paused;
    int    settleFrames;   // frames to wait after closing the pause menu, so the mouse doesn't jump
} Game;

// ---------- Start and end ----------

void StartGame(Game *g)
{
    ResetItems();               // a new game starts with every item back on the ground
    DisableCursor();
    SetTargetFPS(500);
    SetExitKey(KEY_NULL);       // ESC opens the pause menu, it must not close the window

    g->player       = InitPlayer();
    g->music        = InitMusic(MUSIC_PATH);
    g->paused       = false;
    g->settleFrames = 0;
}

void EndGame(Game *g)
{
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

// ---------- One frame ----------

// Returns PAUSE_MAIN_MENU or PAUSE_QUIT when the player picked one of them in the pause menu
PauseResult UpdateGame(Game *g, float dt)
{
    UpdateFullscreen();
    UpdateMusic(g->music);
    g->player.camera.fovy = settings.fov;   // so the FOV slider works while paused too

    PauseResult result = PAUSE_NONE;

    if (!g->paused && IsKeyPressed(KEY_ESCAPE)) {
        PauseGame(g);
    } else if (g->paused) {
        result = UpdatePauseMenu();
        if (result == PAUSE_RESUME) { ResumeGame(g); result = PAUSE_NONE; }
    } else if (g->settleFrames > 0) {
        g->settleFrames--;
    } else {
        UpdatePlayer(&g->player, dt);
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

        DrawFrame(&game.player, game.paused || game.settleFrames > 0);
    }

    // The click or Enter that picked the menu item must not reach the main menu too.
    // One empty frame makes raylib forget it.
    BeginDrawing();
    EndDrawing();

    EndGame(&game);
    return backToMenu;
}