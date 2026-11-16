#include <raylib.h>
#include <raymath.h>
#include <world/world.h>

#define BUILDING_PATH "assets/buildings/flat_square_concrete.glb"
#define BUILDING_SIZE 23.0f   // footprint of the building in world units
#define BUILDING_GAP  0.0f    // space between the road edge and the building

static Model   buildingModel;
static float   buildingScale = 1.0f;
static Vector3 buildingOffset;   // centers the model and sets its bottom at y = 0

static void LoadBuilding(void)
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

// Call after InitFog, since this applies the fog shader to the model
void InitBuilding(void)
{
    LoadBuilding();
    ApplyFog(&buildingModel);
}

void DrawBuilding(void)
{
    if (buildingModel.meshCount == 0) return;

    float c = ROAD_SIZE / 2 + BUILDING_GAP + BUILDING_SIZE / 2;  // corner center
    Vector3 pos = { c + buildingOffset.x, buildingOffset.y, c + buildingOffset.z };

    DrawModel(buildingModel, pos, buildingScale, WHITE);
}

void UnloadBuilding(void)
{
    if (buildingModel.meshCount > 0) UnloadModel(buildingModel);
}