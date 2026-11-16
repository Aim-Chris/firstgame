#include <raylib.h>
#include <raymath.h>
#include <world/world.h>

#define ROAD_PATH     "assets/road/road_1_junction.glb"
#define STRAIGHT_PATH "assets/road/road_1_straight1.glb"
#define ROAD_SEGMENTS 8   // straight pieces per side

static Model   roadModel;
static Vector3 roadPos;
static float   roadScale = 1.0f;

static Model   straightModel;
static float   straightLen;      // length in world units, after scaling
static bool    straightAlongX;   // true if the raw model runs along X

static void LoadJunction(void)
{
    roadModel = LoadModel(ROAD_PATH);
    if (roadModel.meshCount == 0) {
        TraceLog(LOG_WARNING, "Could not load model: %s", ROAD_PATH);
        return;
    }

    // Scale the model to ROAD_SIZE and center it, with its top surface at y = 0
    BoundingBox box = GetModelBoundingBox(roadModel);
    float sizeX = box.max.x - box.min.x;
    float sizeZ = box.max.z - box.min.z;
    float biggest = (sizeX > sizeZ) ? sizeX : sizeZ;

    roadScale = ROAD_SIZE / biggest;
    roadPos = (Vector3){
        -(box.min.x + box.max.x) / 2 * roadScale,
        -box.max.y * roadScale,
        -(box.min.z + box.max.z) / 2 * roadScale
    };
}

static void LoadStraight(void)   // needs roadScale, so call after LoadJunction
{
    straightModel = LoadModel(STRAIGHT_PATH);
    if (straightModel.meshCount == 0) {
        TraceLog(LOG_WARNING, "Could not load model: %s", STRAIGHT_PATH);
        return;
    }

    BoundingBox b = GetModelBoundingBox(straightModel);
    float sizeX = b.max.x - b.min.x;
    float sizeZ = b.max.z - b.min.z;

    straightAlongX = (sizeX >= sizeZ);
    straightLen    = (straightAlongX ? sizeX : sizeZ) * roadScale;

    // Center the mesh on its origin with its top at y = 0, so rotating it is safe
    straightModel.transform = MatrixTranslate(-(b.min.x + b.max.x) / 2,
                                              -b.max.y,
                                              -(b.min.z + b.max.z) / 2);
}

// Call after InitFog, since this applies the fog shader to the models
void InitRoad(void)
{
    LoadJunction();
    if (roadModel.meshCount == 0) return;

    LoadStraight();

    ApplyFog(&roadModel);
    ApplyFog(&straightModel);
}

static void DrawStraight(Vector3 pos, float yaw)
{
    DrawModelEx(straightModel, pos, (Vector3){ 0, 1, 0 }, yaw,
                (Vector3){ roadScale, roadScale, roadScale }, WHITE);
}

// Draws a row of straight pieces going outward from the junction
static void DrawStraightRow(float dirX, float dirZ, float yaw)
{
    for (int i = 0; i < ROAD_SEGMENTS; i++) {
        float dist = ROAD_SIZE / 2 + straightLen / 2 + i * straightLen;
        DrawStraight((Vector3){ dirX * dist, 0, dirZ * dist }, yaw);
    }
}

void DrawRoadPieces(void)
{
    if (roadModel.meshCount == 0) return;

    DrawModel(roadModel, roadPos, roadScale, WHITE);

    if (straightModel.meshCount == 0) return;

    DrawStraightRow( 1,  0, 90.0f);   // east
    DrawStraightRow(-1,  0, 90.0f);   // west
    DrawStraightRow( 0,  1,  0.0f);   // south
    DrawStraightRow( 0, -1,  0.0f);   // north
}

void UnloadRoad(void)
{
    if (roadModel.meshCount > 0) UnloadModel(roadModel);
    if (straightModel.meshCount > 0) UnloadModel(straightModel);
}