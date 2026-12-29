#include <raylib.h>
#include <world/world.h>
#include <main_menu/menu.h>
#include <settings/settings.h>
#include <gameplay/game.h>

int main(int argc, char *argv[])
{
    InitWindow(1920, 1080, "Silent Road");
    InitAudioDevice();
    LoadSettings();             // reads settings.txt
    ApplySettings();            // volume and fullscreen

    // Quick "Loading" frame, since InitWorld takes a moment
    BeginDrawing();
        ClearBackground(BLACK);
        DrawText("Loading...", 40, 40, 30, RAYWHITE);
    EndDrawing();

    InitWorld();                // loaded once, the menu draws the world behind it too

    // Menu, game, menu, game... until the player closes the game
    while (ShowMainMenu() && RunGame()) { }

    UnloadWorld();
    CloseAudioDevice();
    CloseWindow();
    return 0;
}