#include <raylib.h>
#include <raymath.h>
#include "world.h"

#define ROAD_PATH "assets/road/road_1_junction.glb"
#define STRAIGHT_PATH "assets/road/road_1_straight1.glb"
#define BUILDING_PATH "assets/buildings/flat_square_concrete.glb"

#define ROAD_SIZE 30.0f
#define BUILDING_SIZE 23.0f   // footprint of the building in world units
#define BUILDING_GAP  0.0f    // space between the road edge and the building

Model   buildingModel;
float   buildingScale = 1.0f;
Vector3 buildingOffset;   // centers the model and sets its bottom at y = 0
Model   roadModel;
Vector3 roadPos;
float   roadScale = 1.0f;
Model straightModel;
float straightLen;        // length in world units, after scaling
bool  straightAlongX;     // true if the raw model runs along X

void LoadStraight()  // call after roadScale is set
{
    straightModel = LoadModel(STRAIGHT_PATH);
    if (straightModel.meshCount == 0) {
        TraceLog(LOG_WARNING, "Could not load model: %s", STRAIGHT_PATH);
        return;
    }

    BoundingBox b = GetModelBoundingBox(straightModel);
    float sizeX = b.max.x - b.min.x;
    float sizeZ = b.max.z - b.min.z;

    straightAlongX = (sizeX >= sizeZ);
    straightLen    = (straightAlongX ? sizeX : sizeZ) * roadScale;

    // Center the mesh on its origin with its top at y = 0, so rotating it is safe
    straightModel.transform = MatrixTranslate(-(b.min.x + b.max.x) / 2,
                                              -b.max.y,
                                              -(b.min.z + b.max.z) / 2);
}

void LoadBuilding()
{
    buildingModel = LoadModel(BUILDING_PATH);
    if (buildingModel.meshCount == 0) {
        TraceLog(LOG_WARNING, "Could not load model: %s", BUILDING_PATH);
        return;
    }

    BoundingBox b = GetModelBoundingBox(buildingModel);
    float sizeX = b.max.x - b.min.x;
    float sizeZ = b.max.z - b.min.z;
    float biggest = (sizeX > sizeZ) ? sizeX : sizeZ;

    buildingScale  = BUILDING_SIZE / biggest;
    buildingOffset = (Vector3){
        -(b.min.x + b.max.x) / 2 * buildingScale,
        -b.min.y * buildingScale,                    // bottom sits on the ground
        -(b.min.z + b.max.z) / 2 * buildingScale
    };
}

void InitWorld()
{
    roadModel = LoadModel(ROAD_PATH);
    if (roadModel.meshCount == 0) {
        TraceLog(LOG_WARNING, "Could not load model: %s", ROAD_PATH);
        return;
    }

    // Scale the model to ROAD_SIZE and center it, with its top surface at y = 0
    BoundingBox box = GetModelBoundingBox(roadModel);
    float sizeX = box.max.x - box.min.x;
    float sizeZ = box.max.z - box.min.z;
    float biggest = (sizeX > sizeZ) ? sizeX : sizeZ;

    roadScale = ROAD_SIZE / biggest;
    roadPos = (Vector3){
        -(box.min.x + box.max.x) / 2 * roadScale,
        -box.max.y * roadScale,
        -(box.min.z + box.max.z) / 2 * roadScale
    };
        LoadStraight();
        LoadBuilding();
}

void UnloadWorld(void)
{
    if (roadModel.meshCount > 0) UnloadModel(roadModel);
    if (straightModel.meshCount > 0) UnloadModel(straightModel);
    if (buildingModel.meshCount > 0) UnloadModel(buildingModel);
}

void DrawStraight(Vector3 pos, float yaw)
{
    DrawModelEx(straightModel, pos, (Vector3){ 0, 1, 0 }, yaw,
                (Vector3){ roadScale, roadScale, roadScale }, WHITE);
}

void DrawBuilding()
{
    if (buildingModel.meshCount == 0) return;

    float c = ROAD_SIZE / 2 + BUILDING_GAP + BUILDING_SIZE / 2;  // corner center
    Vector3 pos = { c + buildingOffset.x, buildingOffset.y, c + buildingOffset.z };

    DrawModel(buildingModel, pos, buildingScale, WHITE);
}

void DrawRoadPieces()
{
    DrawModel(roadModel, roadPos, roadScale, WHITE);

    if (straightModel.meshCount == 0) return;

    float off   = ROAD_SIZE / 2 + straightLen / 2;
    float yawEW = 90.0f;   // east / west
    float yawNS = 0.0f;    // north / south

    DrawStraight((Vector3){  off, 0, 0 }, yawEW);
    DrawStraight((Vector3){ -off, 0, 0 }, yawEW);
    DrawStraight((Vector3){ 0, 0,  off }, yawNS);
    DrawStraight((Vector3){ 0, 0, -off }, yawNS);
}


void DrawWorld()
{
    DrawRoadPieces();
    DrawBuilding();
}

void DrawFrame(Player *p)
{
    BeginDrawing();
        ClearBackground(BLACK);
        BeginMode3D(p->camera);
            DrawWorld();
        EndMode3D();
        DrawText("WASD - Move | Mouse - Look | Space - Jump | F11 - Fullscreen | ESC - Quit", 10, 10, 20, DARKGRAY);
        DrawFPS(10, 40);
    EndDrawing();
}
