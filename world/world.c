#include <raylib.h>
#include <raymath.h>
#include <player/player.h>
#include <rlgl.h>
#include <world/world.h>
#include <items/item.h>
#include <net/remote.h>
#include <crosshair/crosshair.h>
#include <pause_menu/pause.h>
#include <story/story.h>
#include <player/health.h>
#include <enemies/enemy.h>
#include <cutscene/cutscene.h>
#include <player/dev.h>
#include <player/body.h>
#include <viewmodel/viewmodel.h>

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
    InitEnemies();
    InitPlayerBody();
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
    UnloadEnemies();
    UnloadPlayerBody();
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
    DrawEnemies();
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

// Everything flat on top of the world while you play
void DrawHud(Player *p, bool paused)
{
    if (IsDead()) {             // no gun, no crosshair
        if (!paused) DrawDeathScreen();
        return;
    }
    DrawHeldItem();
    if (!paused) DrawCrosshair(HeldItem() >= 0);   // crosshair with a gun
    DrawWeaponHud();
    if (HeldItem() >= 0) DrawAmmo();
    if (!paused) DrawItemPrompt();
    DrawPlayerCoords(p);
    DrawText("WASD - Move | Mouse - Look | Space - Jump | F11 - Fullscreen | ESC - Menu", 10, 10, 20, DARKGRAY);
    DrawFPS(10, 40);
    DrawDevMode();
    DrawHealthBar();
    DrawEnemyHurt();
    if (!paused) DrawStory();
}

void DrawFrame(Player *p, bool paused)
{
    if (IsKeyPressed(KEY_G)) showBoxes = !showBoxes;

    UpdateFog(p->camera.position);
    UpdateSnow(p->camera.position, GetFrameTime());
    if (!paused && !CutscenePlaying() && !IsDead()) UpdateItems(p->camera.position, GetFrameTime());
    if (IsKeyPressed(KEY_P))
        TraceLog(LOG_INFO, "POS: x = %.1f  z = %.1f",
                 p->camera.position.x, p->camera.position.z);

    BeginDrawing();
        ClearBackground(HealthSky());
            BeginMode3D(p->camera);
            DrawWorld();
            DrawPlayerBody(p);
            DrawSnow(p->camera);   // after the world so it blends over it
            if (showBoxes) DrawCollisionBoxes();
        EndMode3D();
        if (CutscenePlaying()) DrawCutscene();
        else                   DrawHud(p, paused);
        if (paused) DrawPauseMenu();
    EndDrawing();
}