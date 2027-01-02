#include <raylib.h>
#include <raymath.h>
#include <player/player.h>
#include <rlgl.h>
#include <world/world.h>
#include <world/her_car.h>
#include <items/item.h>
#include <inventory/inventory.h>
#include <net/remote.h>
#include <crosshair/crosshair.h>
#include <pause_menu/pause.h>
#include <story/story.h>
#include <player/health.h>
#include <enemies/enemy.h>
#include <cutscene/cutscene.h>
#include <cutscene/stage.h>
#include <player/dev.h>
#include <player/body.h>
#include <viewmodel/viewmodel.h>

void InitWorld()
{
    InitFog(SKY_COLOR);   // must come first, the others apply the fog shader
    ClearCollision();     // every model adds its shape as it loads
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
    InitHerCar();
    InitSnow();
    InitViewmodel();      // her arms, before the weapons
    InitPistol();
    InitShotgun();
    InitPipe();
    InitSupplies();
    InitInventory();
    InitEnemies();
    InitPlayerBody();
    LoadStage();          // the cutscene, so it starts right away when you click on single player
}

void UnloadWorld()
{
    UnloadRoad();
    UnloadBuilding();
    UnloadRealEstate();
    UnloadCar();
    UnloadHerCar();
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
    UnloadInventory();
    ClearCollision();
    UnloadEnemies();
    UnloadPlayerBody();
    UnloadStage();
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
    DrawHerCar();
    DrawSchool();
    DrawPanelApartment();
    DrawCornerBuilding();
    DrawGarageBuilding();
    DrawGasStation();
    DrawChurch();
    DrawItems();
    DrawEnemies();
}

static bool showCollision = false;   // toggled with G

void DrawCollisionLines(Vector3 center)
{
    rlDrawRenderBatchActive();    // flush, so the depth setting only affects the lines
    rlDisableDepthTest();         // draw through walls
    DrawCollision(center);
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
    if (!paused) DrawCrosshair(HoldingGun());   // crosshair with a gun
    DrawWeaponHud();
    DrawAmmo();
    if (!paused) DrawItemPrompt();
    DrawPlayerCoords(p);
    DrawText("WASD - Move | Mouse - Look | Space - Jump | TAB - Inventory | F11 - Fullscreen | ESC - Menu", 10, 10, 20, DARKGRAY);
    DrawFPS(10, 40);
    DrawDevMode();
    DrawHealthBar();
    DrawEnemyHurt();
    if (!paused) DrawStory();
}

void DrawFrame(Player *p, bool paused)
{
    if (IsKeyPressed(KEY_G)) showCollision = !showCollision;

    UpdateFog(p->camera.position);
    UpdateSnow(p->camera.position, GetFrameTime());
    if (!paused && !CutscenePlaying() && !IsDead()) UpdateItems(p->camera.position, GetFrameTime());
    if (IsKeyPressed(KEY_P))
        TraceLog(LOG_INFO, "POS: x = %.1f  z = %.1f",
                 p->camera.position.x, p->camera.position.z);

    BeginDrawing();
        ClearBackground(CutscenePlaying() ? CutsceneSky() : HealthSky());
            BeginMode3D(p->camera);
            if (CutsceneHasWorld()) DrawCutsceneWorld(p->camera);
            else                    DrawWorld();
            DrawCutsceneTown(p->camera);
            DrawPlayerBody(p);
            if (!CutscenePlaying()) DrawItemGlints(p->camera);
            if (!CutsceneInCar()) DrawSnow(p->camera);   // after the world so it blends over it
            if (showCollision) DrawCollisionLines(p->camera.position);
        EndMode3D();
        if (CutscenePlaying()) DrawCutscene();
        else if (!InventoryOpen()) DrawHud(p, paused);
        if (InventoryOpen())   DrawInventory();
        else if (paused)       DrawPauseMenu();
    EndDrawing();
}