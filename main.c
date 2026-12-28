#include <raylib.h>
#include <math.h>
#include <world/world.h>
#include <player/player.h>
#include <music/music.h>
#include <window/window.h>
#include <main_menu/menu.h>
#include <net/net.h>
#include <net/remote.h>
#include <settings/settings.h>

int main(int argc, char *argv[])
{
    InitWindow(1920, 1080, "Silent Road");
    InitAudioDevice();
    LoadSettings();
    ApplySettings();

    // Quick "Loading" frame, since InitWorld takes a moment
    BeginDrawing();
        ClearBackground(BLACK);
        DrawText("Loading...", 40, 40, 30, RAYWHITE);
    EndDrawing();

    InitWorld();                // loaded before the menu, because the menu draws the world behind it

    if (!ShowMainMenu()) {      // window was closed from the menu
        UnloadWorld();
        CloseWindow();
        return 0;
    }

    DisableCursor();
    SetTargetFPS(500);

    Player player = InitPlayer();
    Music music = InitMusic(MUSIC_PATH);

    while (!WindowShouldClose()) {
        UpdateFullscreen();
        UpdateMusic(music);
        UpdatePlayer(&player, GetFrameTime());
        UpdateMultiplayer(player.camera, GetFrameTime());   // sends your position, gets everyone else's
        DrawFrame(&player);
    }

    NetShutdown();
    UnloadWorld();
    UnloadMusicStream(music);
    CloseAudioDevice();
    CloseWindow();
    return 0;
}