#include <raylib.h>
#include <raymath.h>
#include <math.h>
#include <world/world.h>

#define PG_PATH "assets/buildings/elementary_playground.glb"
#define PG_SIZE 100.0f    // length of the longest side, in world units
#define PG_GAP  0.0f     // space between this and the school (negative = overlap)
#define PG_Y    0.0f     // raise or lower it. Negative sinks it into the ground
#define PG_YAW  90.0f    // turn it in steps of 90 until the front faces the road
#define PG_ROAD_GAP  0.0f     // space between the road edge and the playground (negative = move it toward the road)
#define PG_SX   -1       // which side of the road: +1 or -1

extern float schoolDepth;   // footprint of the school along z (from school.c)

// The fence as four walls, in the raw model's units. The gap on the +z side is the gate.
static const BoundingBox PG_BOXES[] = {
    { { -20.1f, 0.0f,  14.56f }, { -1.8f, 2.0f,  15.07f } },   // +z side, left of the gate
    { {   1.9f, 0.0f,  14.56f }, { 20.1f, 2.0f,  15.07f } },   // +z side, right of the gate
    { { -20.1f, 0.0f, -15.07f }, { 20.1f, 2.0f, -14.56f } },   // -z side
    { {  19.6f, 0.0f, -15.1f  }, { 20.1f, 2.0f,  15.1f  } },   // +x side
    { { -20.1f, 0.0f, -15.1f  }, { -19.6f, 2.0f, 15.1f  } },   // -x side
};

static Model playground;
static float pgScale = 1.0f;
static float pgWidth;    // footprint along x, after scaling and turning
static float pgDepth;    // footprint along z, after scaling and turning

// Same side of the road as the school, right behind it (further from the junction)
Vector3 PlaygroundPosition()
{
    return (Vector3){
        PG_SX * (ROAD_SIZE / 2 + PG_ROAD_GAP + pgWidth / 2),
        PG_Y,
        ROAD_SIZE / 2 + schoolDepth + PG_GAP + pgDepth / 2
    };
}

// Call after InitFog and InitSchool, since this applies the fog and uses the school's size
void InitPlayground()
{
    playground = LoadModel(PG_PATH);
    if (playground.meshCount == 0) {
        TraceLog(LOG_WARNING, "Could not load model: %s", PG_PATH);
        return;
    }

    BoundingBox b = GetModelBoundingBox(playground);
    float sizeX = b.max.x - b.min.x;
    float sizeZ = b.max.z - b.min.z;
    float biggest = (sizeX > sizeZ) ? sizeX : sizeZ;

    pgScale = PG_SIZE / biggest;
    pgWidth = sizeX * pgScale;
    pgDepth = sizeZ * pgScale;

    // Turned a quarter, the footprint swaps sides
    int quarter = (int)roundf(PG_YAW / 90.0f);
    if (quarter % 2 != 0) { float t = pgWidth; pgWidth = pgDepth; pgDepth = t; }

    // Center on its origin with the bottom at y = 0, so rotating it is safe
    playground.transform = MatrixTranslate(-(b.min.x + b.max.x) / 2,
                                           -b.min.y,
                                           -(b.min.z + b.max.z) / 2);

    TraceLog(LOG_INFO, "PLAYGROUND: height %.2f, footprint %.2f x %.2f (after scaling)",
             (b.max.y - b.min.y) * pgScale, pgWidth, pgDepth);

    AddModelBoxes(playground, PG_BOXES, sizeof(PG_BOXES) / sizeof(PG_BOXES[0]),
                  PlaygroundPosition(), PG_YAW, pgScale);
    ApplyFog(&playground);
}

void DrawPlayground()
{
    if (playground.meshCount == 0) return;

    DrawModelEx(playground, PlaygroundPosition(), (Vector3){ 0, 1, 0 }, PG_YAW,
                (Vector3){ pgScale, pgScale, pgScale }, WHITE);
}

void UnloadPlayground()
{
    if (playground.meshCount > 0) UnloadModel(playground);
}