#include <raylib.h>
#include <raymath.h>
#include <math.h>
#include <world/world.h>

#define RE_PATH "assets/buildings/Real_Estate_Building.glb"
#define RE_SIZE 20.0f    // length of the longest side, in world units
#define RE_GAP  0.0f     // space between this building and the flat concrete one
#define RE_Y    0.0f     // raise or lower it. Negative sinks it into the ground
#define RE_YAW  270.0f     // turn it in steps of 90 until the front faces the road
#define RE_ROAD_GAP  -1.0f    // space between the road edge and the building (negative = move it toward the road)

extern float boxMaxZ;    // far edge of the flat concrete building (from building.c)

// Solid parts, in the raw model's units
static const BoundingBox RE_BOXES[] = {
    { { -12.05f, 0.0f, -14.0f }, { 12.05f, 23.2f, 0.18f } },   // the building
};

static Model realEstate;
static float reScale = 1.0f;
static float reWidth;    // footprint along x, after scaling and turning
static float reDepth;    // footprint along z, after scaling and turning

// Same side of the road as the concrete building, right behind it
Vector3 RealEstatePosition()
{
    return (Vector3){
        ROAD_SIZE / 2 + RE_ROAD_GAP + reWidth / 2,
        RE_Y,
        boxMaxZ + RE_GAP + reDepth / 2
    };
}

// Call after InitFog and InitBuilding, since this applies the fog and uses the concrete building's size
void InitRealEstate()
{
    realEstate = LoadModel(RE_PATH);
    if (realEstate.meshCount == 0) {
        TraceLog(LOG_WARNING, "Could not load model: %s", RE_PATH);
        return;
    }

    BoundingBox b = GetModelBoundingBox(realEstate);
    float sizeX = b.max.x - b.min.x;
    float sizeZ = b.max.z - b.min.z;
    float biggest = (sizeX > sizeZ) ? sizeX : sizeZ;

    reScale = RE_SIZE / biggest;
    reWidth = sizeX * reScale;
    reDepth = sizeZ * reScale;

    // Turned a quarter, the footprint swaps sides
    int quarter = (int)roundf(RE_YAW / 90.0f);
    if (quarter % 2 != 0) { float t = reWidth; reWidth = reDepth; reDepth = t; }

    // Center on its origin with the bottom at y = 0, so rotating it is safe
    realEstate.transform = MatrixTranslate(-(b.min.x + b.max.x) / 2,
                                           -b.min.y,
                                           -(b.min.z + b.max.z) / 2);

    TraceLog(LOG_INFO, "REAL ESTATE: height %.2f, footprint %.2f x %.2f (after scaling)",
             (b.max.y - b.min.y) * reScale, reWidth, reDepth);

    AddModelBoxes(realEstate, RE_BOXES, sizeof(RE_BOXES) / sizeof(RE_BOXES[0]),
                  RealEstatePosition(), RE_YAW, reScale);
    ApplyFog(&realEstate);
}

void DrawRealEstate()
{
    if (realEstate.meshCount == 0) return;

    DrawModelEx(realEstate, RealEstatePosition(), (Vector3){ 0, 1, 0 }, RE_YAW,
                (Vector3){ reScale, reScale, reScale }, WHITE);
}

void UnloadRealEstate()
{
    if (realEstate.meshCount > 0) UnloadModel(realEstate);
}