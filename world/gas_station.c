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
    AddModelCollision(GAS_PATH, gasStation, GasStationPosition(), GAS_YAW, gasScale);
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