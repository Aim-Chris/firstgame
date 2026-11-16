#include <raylib.h>
#include <raymath.h>
#include "world.h"

#define ROAD_PATH "assets/road/road_1_junction.glb"
#define STRAIGHT_PATH "assets/road/road_1_straight1.glb"
#define BUILDING_PATH "assets/buildings/flat_square_concrete.glb"

#define ROAD_SIZE 30.0f
#define BUILDING_SIZE 23.0f   // footprint of the building in world units
#define BUILDING_GAP  0.0f    // space between the road edge and the building
#define ROAD_SEGMENTS 4   // straight pieces per side

#define CAR_PATH   "assets/cars/Car4.glb"
#define CAR_SIZE 6.5f    // length of the car in world units
#define CAR_SIDE   9.0f    // distance from the road's center line to the car
#define CAR_Y -0.25f // lowers the car onto the road surface (negative = down)

#define SKY_COLOR (Color){ 150, 152, 149, 255 }   // light fog grey

Model   buildingModel;
float   buildingScale = 1.0f;
Vector3 buildingOffset;   // centers the model and sets its bottom at y = 0
Model   roadModel;
Vector3 roadPos;
float   roadScale = 1.0f;
Model straightModel;
float straightLen;        // length in world units, after scaling
bool  straightAlongX;     // true if the raw model runs along X
Model car;
float carScale = 1.0f;
bool  carAlongX;           // true if the raw model's long side runs along X

void LoadCar()
{
    car = LoadModel(CAR_PATH);
    if (car.meshCount == 0) {
        TraceLog(LOG_WARNING, "Could not load model: %s", CAR_PATH);
        return;
    }

    BoundingBox b = GetModelBoundingBox(car);
    float sizeX = b.max.x - b.min.x;
    float sizeZ = b.max.z - b.min.z;

    carAlongX = (sizeX >= sizeZ);
    carScale  = CAR_SIZE / (carAlongX ? sizeX : sizeZ);

    // Center the car on its origin with its wheels at y = 0
    car.transform = MatrixTranslate(-(b.min.x + b.max.x) / 2,
                                    -b.min.y,
                                    -(b.min.z + b.max.z) / 2);
}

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
        
        LoadStraight();
        LoadBuilding();
        LoadCar();

        InitFog(SKY_COLOR);
        ApplyFog(&roadModel);
        ApplyFog(&straightModel);
        ApplyFog(&buildingModel);
        ApplyFog(&car);

        InitSnow();
}

void UnloadWorld(void)
{
    if (roadModel.meshCount > 0) UnloadModel(roadModel);
    if (straightModel.meshCount > 0) UnloadModel(straightModel);
    if (buildingModel.meshCount > 0) UnloadModel(buildingModel);
    if (car.meshCount > 0) UnloadModel(car);
    UnloadFog();
    UnloadSnow();
}

void DrawStraight(Vector3 pos, float yaw)
{
    DrawModelEx(straightModel, pos, (Vector3){ 0, 1, 0 }, yaw,
                (Vector3){ roadScale, roadScale, roadScale }, WHITE);
}

void DrawStraightRow(float dirX, float dirZ, float yaw)
{
    for (int i = 0; i < ROAD_SEGMENTS; i++) {
        float dist = ROAD_SIZE / 2 + straightLen / 2 + i * straightLen;
        DrawStraight((Vector3){ dirX * dist, 0, dirZ * dist }, yaw);
    }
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

    DrawStraightRow( 1,  0, 90.0f);   // east
    DrawStraightRow(-1,  0, 90.0f);   // west
    DrawStraightRow( 0,  1,  0.0f);   // south
    DrawStraightRow( 0, -1,  0.0f);   // north
}

// yaw = 0 points the car along +z, yaw = 180 flips it the other way
void DrawCar(Vector3 pos, float yaw)
{
    if (car.meshCount == 0) return;

    float fix = carAlongX ? 90.0f : 0.0f;   // line the car's long side up with z
    DrawModelEx(car, pos, (Vector3){ 0, 1, 0 }, yaw + fix,
                (Vector3){ carScale, carScale, carScale }, WHITE);
}

void DrawWorld()
{
    DrawRoadPieces();
    DrawBuilding();
    DrawCar((Vector3){ CAR_SIDE, CAR_Y, ROAD_SIZE / 2 + 4.0f }, 0.0f);
}

void DrawFrame(Player *p)
{
    UpdateFog(p->camera.position);
    UpdateSnow(p->camera.position, GetFrameTime());

    BeginDrawing();
        ClearBackground(SKY_COLOR);
        BeginMode3D(p->camera);
            DrawWorld();
            DrawSnow(p->camera);   // after the world so it blends over it
        EndMode3D();
        DrawText("WASD - Move | Mouse - Look | Space - Jump | F11 - Fullscreen | ESC - Quit", 10, 10, 20, DARKGRAY);
        DrawFPS(10, 40);
    EndDrawing();
}