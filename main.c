#include <raylib.h>
#include <math.h>
#include <world/world.h>
#include <player/player.h>
#include <music/music.h>
#include <window/window.h>
//#include <main_menu/menu.h>

int main(int argc, char *argv[])
{
    InitWindow(1920, 1080, "Silent Hill");
    InitWorld();
    DisableCursor();
    SetTargetFPS(500);

    Player player = InitPlayer();
    Music music = InitMusic(MUSIC_PATH);

    while (!WindowShouldClose()) {
        UpdateFullscreen();
        UpdateMusic(music);
        UpdatePlayer(&player, GetFrameTime());
        DrawFrame(&player);
    }

    UnloadWorld();
    UnloadMusicStream(music);
    CloseAudioDevice();
    CloseWindow();
    return 0;
}