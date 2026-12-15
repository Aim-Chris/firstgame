#include <raylib.h>
#include <raymath.h>
#include <math.h>
#include <world/world.h>

#define GARAGE_PATH "assets/buildings/garage_building.glb"
#define GARAGE_SIZE 18.0f    // length of the longest side, in world units
#define GARAGE_GAP  -0.45f   // space between the road edge and the garage (negative = overlap)
#define GARAGE_Y     0.0f    // raise or lower it. Negative sinks it into the ground
#define GARAGE_YAW   90.0f    // turn it in steps of 90 until the front faces the road
#define GARAGE_SX    1       // which corner of the junction: +1 or -1 on each axis
#define GARAGE_SZ   -1       // same corner as the corner building
#define GARAGE_SHIFT_X 22.0f // slide along x, away from the junction (negative = toward it)
#define GARAGE_SHIFT_Z  0.0f // slide along z

// Solid parts, in the raw model's units
static const BoundingBox GARAGE_BOXES[] = {
    { { -1.0f, 0.0f, -1.0f }, { 1.0f, 2.09f, 2.55f } },   // walls, up to the roof
};

static Model garage;
static float garageScale = 1.0f;
static float garageWidth;    // footprint along x, after scaling and turning
static float garageDepth;    // footprint along z, after scaling and turning

Vector3 GaragePosition()
{
    return (Vector3){
        GARAGE_SX * (ROAD_SIZE / 2 + GARAGE_GAP + garageWidth / 2) + GARAGE_SHIFT_X,
        GARAGE_Y,
        GARAGE_SZ * (ROAD_SIZE / 2 + GARAGE_GAP + garageDepth / 2) + GARAGE_SHIFT_Z
    };
}

// Call after InitFog, since this applies the fog shader to the model
void InitGarageBuilding()
{
    garage = LoadModel(GARAGE_PATH);
    if (garage.meshCount == 0) {
        TraceLog(LOG_WARNING, "Could not load model: %s", GARAGE_PATH);
        return;
    }

    BoundingBox b = GetModelBoundingBox(garage);
    float sizeX = b.max.x - b.min.x;
    float sizeZ = b.max.z - b.min.z;
    float biggest = (sizeX > sizeZ) ? sizeX : sizeZ;

    garageScale = GARAGE_SIZE / biggest;
    garageWidth = sizeX * garageScale;
    garageDepth = sizeZ * garageScale;

    // Turned a quarter, the footprint swaps sides
    int quarter = (int)roundf(GARAGE_YAW / 90.0f);
    if (quarter % 2 != 0) { float t = garageWidth; garageWidth = garageDepth; garageDepth = t; }

    // Center on its origin with the bottom at y = 0, so rotating it is safe
    garage.transform = MatrixTranslate(-(b.min.x + b.max.x) / 2,
                                       -b.min.y,
                                       -(b.min.z + b.max.z) / 2);
    AddModelBoxes(garage, GARAGE_BOXES, sizeof(GARAGE_BOXES) / sizeof(GARAGE_BOXES[0]),
                  GaragePosition(), GARAGE_YAW, garageScale);
    ApplyFog(&garage);
}

void DrawGarageBuilding()
{
    if (garage.meshCount == 0) return;

    DrawModelEx(garage, GaragePosition(), (Vector3){ 0, 1, 0 }, GARAGE_YAW,
                (Vector3){ garageScale, garageScale, garageScale }, WHITE);
}

void UnloadGarageBuilding()
{
    if (garage.meshCount > 0) UnloadModel(garage);
}