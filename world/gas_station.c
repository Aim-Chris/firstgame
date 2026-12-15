#include <raylib.h>
#include <raymath.h>
#include <math.h>
#include <world/world.h>

#define GAS_PATH "assets/buildings/gas_station.glb"
#define GAS_SIZE 60.0f    // length of the longest side, in world units
#define GAS_GAP  -0.05f   // space between the road edge and the station (negative = overlap)
#define GAS_YAW   0.0f    // turn it in steps of 90 until the front faces the road
#define GAS_SX   -1       // which corner of the junction: +1 or -1 on each axis
#define GAS_SZ   -1
#define GAS_Y     -0.3f    // raise or lower the station. Negative sinks it into the road

// Solid parts, in the raw model's units. The canopy roof and the asphalt are left out.
static const BoundingBox GAS_BOXES[] = {
    { {  -2.6f,  0.0f, -29.8f }, { 11.7f,  5.2f, -13.6f } },   // store
    { {  20.6f, -0.1f, -21.7f }, { 25.3f,  3.6f, -13.9f } },   // bathrooms
    { {  23.0f,  0.0f, -22.9f }, { 25.0f,  1.1f, -21.7f } },   // dumpster
    { {  21.6f,  0.0f, -23.3f }, { 22.4f,  0.9f, -22.5f } },   // trash can
    { {  -2.0f,  0.1f, -14.1f }, { -0.1f,  2.1f, -13.3f } },   // ice machine
    { { -10.0f, -0.3f,  15.0f }, { -9.6f, 10.3f,  18.1f } },   // sign pole
    { { -1.33f,  0.0f, -1.69f }, { -0.62f, 6.8f, -0.57f } },   // canopy pillars
    { { -1.33f,  0.0f,  8.31f }, { -0.62f, 6.8f,  9.43f } },
    { { 12.69f,  0.0f, -1.69f }, { 13.4f,  6.8f, -0.57f } },
    { { 12.69f,  0.0f,  8.31f }, { 13.4f,  6.8f,  9.43f } },
    { {  -1.6f,  0.1f,   0.6f }, { -0.8f,  2.9f,   1.8f } },   // fuel pumps
    { {  -1.6f,  0.1f,   6.0f }, { -0.8f,  2.9f,   7.3f } },
    { {  12.4f,  0.1f,   0.6f }, { 13.2f,  2.9f,   1.8f } },
    { {  12.4f,  0.1f,   6.0f }, { 13.2f,  2.9f,   7.3f } },
};

static Model gasStation;
static float gasScale = 1.0f;
static float gasWidth;    // footprint along x, after scaling and turning
static float gasDepth;    // footprint along z, after scaling and turning

Vector3 GasStationPosition()
{
    return (Vector3){
        GAS_SX * (ROAD_SIZE / 2 + GAS_GAP + gasWidth / 2),
        GAS_Y,
        GAS_SZ * (ROAD_SIZE / 2 + GAS_GAP + gasDepth / 2)
    };
}

// Call after InitFog, since this applies the fog shader to the model
void InitGasStation()
{
    gasStation = LoadModel(GAS_PATH);
    if (gasStation.meshCount == 0) {
        TraceLog(LOG_WARNING, "Could not load model: %s", GAS_PATH);
        return;
    }

    BoundingBox b = GetModelBoundingBox(gasStation);
    float sizeX = b.max.x - b.min.x;
    float sizeZ = b.max.z - b.min.z;
    float biggest = (sizeX > sizeZ) ? sizeX : sizeZ;

    gasScale = GAS_SIZE / biggest;
    gasWidth = sizeX * gasScale;
    gasDepth = sizeZ * gasScale;

    // Turned a quarter, the footprint swaps sides
    int quarter = (int)roundf(GAS_YAW / 90.0f);
    if (quarter % 2 != 0) { float t = gasWidth; gasWidth = gasDepth; gasDepth = t; }

    // Center on its origin with the bottom at y = 0, so rotating it is safe
    gasStation.transform = MatrixTranslate(-(b.min.x + b.max.x) / 2,
                                           -b.min.y,
                                           -(b.min.z + b.max.z) / 2);
    AddModelBoxes(gasStation, GAS_BOXES, sizeof(GAS_BOXES) / sizeof(GAS_BOXES[0]),
                  GasStationPosition(), GAS_YAW, gasScale);
    ApplyFog(&gasStation);
}

void DrawGasStation()
{
    if (gasStation.meshCount == 0) return;

    DrawModelEx(gasStation, GasStationPosition(), (Vector3){ 0, 1, 0 }, GAS_YAW,
                (Vector3){ gasScale, gasScale, gasScale }, WHITE);
}

void UnloadGasStation()
{
    if (gasStation.meshCount > 0) UnloadModel(gasStation);
}