#include <raylib.h>
#include <raymath.h>
#include <math.h>
#include <world/world.h>

#define CH_PATH "assets/buildings/church.glb"
#define CH_SIZE 80.0f    // length of the longest side, in world units
#define CH_Y    -0.3f     // raise or lower it. Negative sinks it into the ground
#define CH_YAW  0.0f     // turn it in steps of 90 until the front faces the road
#define CH_ROAD_GAP  0.0f   // space between the road edge and the church (negative = move it toward the road)
#define CH_SZ   -1       // which side of the west road: +1 or -1 (-1 = the gas station's side)
#define CH_X    -95.0f   // where its center sits along the road (the gas station ends at about x = -56)

static Model church;
static float chScale = 1.0f;
static float chWidth;    // footprint along x, after scaling and turning
static float chDepth;    // footprint along z, after scaling and turning

Vector3 ChurchPosition()
{
    return (Vector3){
        CH_X,
        CH_Y,
        CH_SZ * (ROAD_SIZE / 2 + CH_ROAD_GAP + chDepth / 2)
    };
}

// Call after InitFog, since this applies the fog shader to the model
void InitChurch()
{
    church = LoadModel(CH_PATH);
    if (church.meshCount == 0) {
        TraceLog(LOG_WARNING, "Could not load model: %s", CH_PATH);
        return;
    }

    BoundingBox b = GetModelBoundingBox(church);
    float sizeX = b.max.x - b.min.x;
    float sizeZ = b.max.z - b.min.z;
    float biggest = (sizeX > sizeZ) ? sizeX : sizeZ;

    chScale = CH_SIZE / biggest;
    chWidth = sizeX * chScale;
    chDepth = sizeZ * chScale;

    // Turned a quarter, the footprint swaps sides
    int quarter = (int)roundf(CH_YAW / 90.0f);
    if (quarter % 2 != 0) { float t = chWidth; chWidth = chDepth; chDepth = t; }

    // Center on its origin with the bottom at y = 0, so rotating it is safe
    church.transform = MatrixTranslate(-(b.min.x + b.max.x) / 2,
                                       -b.min.y,
                                       -(b.min.z + b.max.z) / 2);

    TraceLog(LOG_INFO, "CHURCH: height %.2f, footprint %.2f x %.2f (after scaling)",
             (b.max.y - b.min.y) * chScale, chWidth, chDepth);

    AddModelCollision(CH_PATH, church, ChurchPosition(), CH_YAW, chScale);
    ApplyFog(&church);
}

void DrawChurch()
{
    if (church.meshCount == 0) return;

    DrawModelEx(church, ChurchPosition(), (Vector3){ 0, 1, 0 }, CH_YAW,
                (Vector3){ chScale, chScale, chScale }, WHITE);
}

void UnloadChurch()
{
    if (church.meshCount > 0) UnloadModel(church);
}