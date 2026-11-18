#include <raylib.h>
#include <raymath.h>
#include <world/world.h>

#define B2_PATH "assets/buildings/building_02.glb"
#define B2_SIZE 30.0f    // length of the longest side, in world units
#define B2_X    22.95f    // where its center sits
#define B2_Z    52.75f
#define B2_Y     0.0f    // raise or lower it. Negative sinks it into the ground
#define B2_YAW   -90.0f    // turn it in steps of 90 until the front faces the road

static Model building02;
static float building02Scale = 1.0f;

// Call after InitFog, since this applies the fog shader to the model
void InitBuilding02()
{
    building02 = LoadModel(B2_PATH);
    if (building02.meshCount == 0) {
        TraceLog(LOG_WARNING, "Could not load model: %s", B2_PATH);
        return;
    }

    BoundingBox b = GetModelBoundingBox(building02);
    float sizeX = b.max.x - b.min.x;
    float sizeZ = b.max.z - b.min.z;
    float biggest = (sizeX > sizeZ) ? sizeX : sizeZ;

    building02Scale = B2_SIZE / biggest;

    // Center on its origin with the bottom at y = 0, so rotating it is safe
    building02.transform = MatrixTranslate(-(b.min.x + b.max.x) / 2,
                                           -b.min.y,
                                           -(b.min.z + b.max.z) / 2);

    TraceLog(LOG_INFO, "BUILDING 02: height %.2f, footprint %.2f x %.2f (after scaling)",
             (b.max.y - b.min.y) * building02Scale, sizeX * building02Scale, sizeZ * building02Scale);

    ApplyFog(&building02);
}

void DrawBuilding02()
{
    if (building02.meshCount == 0) return;

    DrawModelEx(building02, (Vector3){ B2_X, B2_Y, B2_Z }, (Vector3){ 0, 1, 0 }, B2_YAW,
                (Vector3){ building02Scale, building02Scale, building02Scale }, WHITE);
}

void UnloadBuilding02()
{
    if (building02.meshCount > 0) UnloadModel(building02);
}