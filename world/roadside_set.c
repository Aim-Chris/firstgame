#include <raylib.h>
#include <raymath.h>
#include <math.h>
#include <world/world.h>

#define RS_PATH "assets/buildings/roadside_set.glb"
#define RS_SIZE 280.0f    // length of the longest side, in world units
#define RS_Y    -0.8f     // raise or lower it. Negative sinks it into the ground
#define RS_YAW  90.0f   // turn it in steps of 90 until the front faces the road
#define RS_ROAD_GAP  -89.0f     // space between the road edge and the set (negative = move it toward the road)
#define RS_SZ   1        // which side of the road: +1 or -1 (the road along x, so this is the z side)
#define RS_X    37.0f    // where its near edge starts along the road

// Solid parts, in the raw model's units. Ground, trees and power lines are left out.
static const BoundingBox RS_BOXES[] = {
    { {  11.9f, 0.0f, -9.0f  }, { 17.0f, 4.3f, -2.0f } },   // restroom
    { { -10.1f, -0.1f, -56.3f }, { -9.4f, 0.9f, 61.3f } },   // guardrail along the road
};

static Model roadside;
static float rsScale = 1.0f;
static float rsWidth;    // footprint along x, after scaling and turning
static float rsDepth;    // footprint along z, after scaling and turning

Vector3 RoadsidePosition()
{
    return (Vector3){
        RS_X + rsWidth / 2,
        RS_Y,
        RS_SZ * (ROAD_SIZE / 2 + RS_ROAD_GAP + rsDepth / 2)
    };
}

// Call after InitFog, since this applies the fog shader to the model
void InitRoadsideSet()
{
    roadside = LoadModel(RS_PATH);
    if (roadside.meshCount == 0) {
        TraceLog(LOG_WARNING, "Could not load model: %s", RS_PATH);
        return;
    }

    BoundingBox b = GetModelBoundingBox(roadside);
    float sizeX = b.max.x - b.min.x;
    float sizeZ = b.max.z - b.min.z;
    float biggest = (sizeX > sizeZ) ? sizeX : sizeZ;

    rsScale = RS_SIZE / biggest;
    rsWidth = sizeX * rsScale;
    rsDepth = sizeZ * rsScale;

    // Turned a quarter, the footprint swaps sides
    int quarter = (int)roundf(RS_YAW / 90.0f);
    if (quarter % 2 != 0) { float t = rsWidth; rsWidth = rsDepth; rsDepth = t; }

    // Center on its origin with the bottom at y = 0, so rotating it is safe
    roadside.transform = MatrixTranslate(-(b.min.x + b.max.x) / 2,
                                         -b.min.y,
                                         -(b.min.z + b.max.z) / 2);

    TraceLog(LOG_INFO, "ROADSIDE SET: height %.2f, footprint %.2f x %.2f (after scaling)",
             (b.max.y - b.min.y) * rsScale, rsWidth, rsDepth);

    AddModelBoxes(roadside, RS_BOXES, sizeof(RS_BOXES) / sizeof(RS_BOXES[0]),
                  RoadsidePosition(), RS_YAW, rsScale);
    ApplyFog(&roadside);
}

void DrawRoadsideSet()
{
    if (roadside.meshCount == 0) return;

    DrawModelEx(roadside, RoadsidePosition(), (Vector3){ 0, 1, 0 }, RS_YAW,
                (Vector3){ rsScale, rsScale, rsScale }, WHITE);
}

void UnloadRoadsideSet()
{
    if (roadside.meshCount > 0) UnloadModel(roadside);
}