#include <raylib.h>
#include <raymath.h>
#include <math.h>
#include <world/world.h>

#define CB_PATH "assets/buildings/corner_building.glb"
#define CB_SIZE 20.0f    // length of the longest side, in world units
#define CB_GAP  -0.45f   // space between the road edge and the building (negative = overlap)
#define CB_Y     0.0f    // raise or lower it. Negative sinks it into the ground
#define CB_YAW   0.0f    // turn it in steps of 90 until the front faces the road
#define CB_SX    1       // which corner of the junction: +1 or -1 on each axis
#define CB_SZ   -1

// Solid parts, in the raw model's units
static const BoundingBox CB_BOXES[] = {
    { { -3.3f, 0.19f, -6.33f }, { 4.92f, 6.48f, 2.4f } },   // the building
};

static Model cornerBuilding;
static float cornerScale = 1.0f;
static float cornerWidth;    // footprint along x, after scaling and turning
static float cornerDepth;    // footprint along z, after scaling and turning

Vector3 CornerBuildingPosition()
{
    return (Vector3){
        CB_SX * (ROAD_SIZE / 2 + CB_GAP + cornerWidth / 2),
        CB_Y,
        CB_SZ * (ROAD_SIZE / 2 + CB_GAP + cornerDepth / 2)
    };
}

// Call after InitFog, since this applies the fog shader to the model
void InitCornerBuilding()
{
    cornerBuilding = LoadModel(CB_PATH);
    if (cornerBuilding.meshCount == 0) {
        TraceLog(LOG_WARNING, "Could not load model: %s", CB_PATH);
        return;
    }

    BoundingBox b = GetModelBoundingBox(cornerBuilding);
    float sizeX = b.max.x - b.min.x;
    float sizeZ = b.max.z - b.min.z;
    float biggest = (sizeX > sizeZ) ? sizeX : sizeZ;

    cornerScale = CB_SIZE / biggest;
    cornerWidth = sizeX * cornerScale;
    cornerDepth = sizeZ * cornerScale;

    // Turned a quarter, the footprint swaps sides
    int quarter = (int)roundf(CB_YAW / 90.0f);
    if (quarter % 2 != 0) { float t = cornerWidth; cornerWidth = cornerDepth; cornerDepth = t; }

    // Center on its origin with the bottom at y = 0, so rotating it is safe
    cornerBuilding.transform = MatrixTranslate(-(b.min.x + b.max.x) / 2,
                                               -b.min.y,
                                               -(b.min.z + b.max.z) / 2);

    TraceLog(LOG_INFO, "CORNER BUILDING: height %.2f, footprint %.2f x %.2f (after scaling)",
             (b.max.y - b.min.y) * cornerScale, cornerWidth, cornerDepth);

    AddModelBoxes(cornerBuilding, CB_BOXES, sizeof(CB_BOXES) / sizeof(CB_BOXES[0]),
                  CornerBuildingPosition(), CB_YAW, cornerScale);
    ApplyFog(&cornerBuilding);
}

void DrawCornerBuilding()
{
    if (cornerBuilding.meshCount == 0) return;

    DrawModelEx(cornerBuilding, CornerBuildingPosition(), (Vector3){ 0, 1, 0 }, CB_YAW,
                (Vector3){ cornerScale, cornerScale, cornerScale }, WHITE);
}

void UnloadCornerBuilding()
{
    if (cornerBuilding.meshCount > 0) UnloadModel(cornerBuilding);
}