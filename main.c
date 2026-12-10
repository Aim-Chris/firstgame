#include <raylib.h>
#include <math.h>
#include <world/world.h>
#include <player/player.h>
#include <music/music.h>
#include <window/window.h>
#include <main_menu/menu.h>
#include <net/net.h>
#include <net/remote.h>

int main(int argc, char *argv[])
{
    InitWindow(1920, 1080, "Silent Road");
    InitAudioDevice();

    if (!ShowMainMenu()) {      // window was closed from the menu
        CloseWindow();
        return 0;
    }

    // Quick "Loading" frame, since InitWorld takes a moment
    BeginDrawing();
        ClearBackground(BLACK);
        DrawText("Loading...", 40, 40, 30, RAYWHITE);
    EndDrawing();

    InitWorld();
    DisableCursor();
    SetTargetFPS(500);

    TraceLog(LOG_INFO, "MAIN: before InitPlayer");
Player player = InitPlayer();
TraceLog(LOG_INFO, "MAIN: before InitMusic");
Music music = InitMusic(MUSIC_PATH);
TraceLog(LOG_INFO, "MAIN: entering game loop");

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