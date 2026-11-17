#include <raylib.h>
#include <raymath.h>
#include <world/world.h>

#define BUILDING_PATH "assets/buildings/flat_square_concrete.glb"
#define BUILDING_SIZE 23.0f   // footprint of the building in world units
#define BUILDING_GAP  0.0f    // space between the road edge and the building
#define CORNER_CENTER (ROAD_SIZE / 2 + BUILDING_GAP + BUILDING_SIZE / 2)

Model   buildingModel;
float   buildingScale = 1.0f;
Vector3 buildingOffset;   // centers the model and sets its bottom at y = 0
float boxMinX, boxMaxX, boxMinZ, boxMaxZ;
float boxHeight;   // real height of the building, for the debug outline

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

    float halfX = sizeX * buildingScale / 2;
    float halfZ = sizeZ * buildingScale / 2;
    boxMinX = CORNER_CENTER - halfX;
    boxMaxX = CORNER_CENTER + halfX;
    boxMinZ = CORNER_CENTER - halfZ;
    boxMaxZ = CORNER_CENTER + halfZ;
    boxHeight = (b.max.y - b.min.y) * buildingScale;
}

// Call after InitFog, since this applies the fog shader to the model
void InitBuilding()
{
    LoadBuilding();
    ApplyFog(&buildingModel);
}

void DrawBuilding()
{
    if (buildingModel.meshCount == 0) return;

    Vector3 pos = { CORNER_CENTER + buildingOffset.x, buildingOffset.y,
                    CORNER_CENTER + buildingOffset.z };

    DrawModel(buildingModel, pos, buildingScale, WHITE);
}

void UnloadBuilding()
{
    if (buildingModel.meshCount > 0) UnloadModel(buildingModel);
}

// True if a player of this radius standing at (x, z) would be inside the building
bool BuildingBlocks(float x, float z, float radius)
{
    if (buildingModel.meshCount == 0) return false;

    return x > boxMinX - radius && x < boxMaxX + radius &&
           z > boxMinZ - radius && z < boxMaxZ + radius;
}

void DrawBuildingBox(void)
{
    if (buildingModel.meshCount == 0) return;

    DrawCubeWires((Vector3){ CORNER_CENTER, boxHeight / 2, CORNER_CENTER },
                  boxMaxX - boxMinX, boxHeight, boxMaxZ - boxMinZ, RED);
}