#include <raylib.h>
#include <raymath.h>
#include <player/player.h>
#include <rlgl.h>
#include <world/world.h>
#include <items/item.h>
#include <net/remote.h>
#include <crosshair/crosshair.h>
#include <pause_menu/pause.h>

#define SKY_COLOR (Color){ 150, 152, 149, 255 }   // light fog grey

void InitWorld()
{
    InitFog(SKY_COLOR);   // must come first, the others apply the fog shader
    ClearCollisionBoxes();   // the buildings add their boxes as they load
    InitRoadsideSet();
    InitRoad();
    InitBuilding();
    InitRealEstate();
    InitSchool();
    InitPlayground();
    InitCornerBuilding();
    InitPanelApartment();
    InitGarageBuilding();
    InitGasStation();
    InitChurch();
    InitCar();
    InitSnow();
    InitPistol();
}

void UnloadWorld()
{
    UnloadRoad();
    UnloadBuilding();
    UnloadRealEstate();
    UnloadCar();
    UnloadSnow();
    UnloadFog();
    UnloadSchool();
    UnloadPlayground();
    UnloadRoadsideSet();
    UnloadPanelApartment();
    UnloadCornerBuilding();
    UnloadGarageBuilding();
    UnloadGasStation();
    UnloadChurch();
    UnloadItems();
    ClearCollisionBoxes();
}


void DrawWorld()
{
    DrawRoadPieces();
    DrawBuilding();
    DrawRealEstate();
    DrawRoadsideSet();
    DrawRemotePlayers();
    DrawPlayground();
    DrawCars();
    DrawSchool();
    DrawPanelApartment();
    DrawCornerBuilding();
    DrawGarageBuilding();
    DrawGasStation();
    DrawChurch();
    DrawItems();
}

static bool showBoxes = false;   // toggled with G

static void DrawCollisionBoxes()
{
    rlDrawRenderBatchActive();    // flush, so the depth setting only affects the boxes
    rlDisableDepthTest();         // draw through walls
    DrawBuildingBox();
    DrawCarBox();
    DrawBoxes();
    rlDrawRenderBatchActive();
    rlEnableDepthTest();
}

void DrawFrame(Player *p, bool paused)
{
    if (IsKeyPressed(KEY_G)) showBoxes = !showBoxes;

    UpdateFog(p->camera.position);
    UpdateSnow(p->camera.position, GetFrameTime());
    if (!paused) UpdateItems(p->camera.position, GetFrameTime());
        if (IsKeyPressed(KEY_P))
        TraceLog(LOG_INFO, "POS: x = %.1f  z = %.1f",
                 p->camera.position.x, p->camera.position.z);

    BeginDrawing();
        ClearBackground(SKY_COLOR);
        BeginMode3D(p->camera);
            DrawWorld();
            DrawSnow(p->camera);   // after the world so it blends over it
            if (showBoxes) DrawCollisionBoxes();
        EndMode3D();
        DrawHeldItem();
        if (!paused) DrawCrosshair(HeldItem() >= 0);   // crosshair with a gun
        DrawWeaponHud();
        if (!paused) DrawItemPrompt();
        DrawPlayerCoords(p);
        DrawText("WASD - Move | Mouse - Look | Space - Jump | F11 - Fullscreen | ESC - Menu", 10, 10, 20, DARKGRAY);
        DrawFPS(10, 40);
        if (paused) DrawPauseMenu();
    EndDrawing();
}