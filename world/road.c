#include <raylib.h>
#include <raymath.h>
#include <world/world.h>

#define ROAD_PATH     "assets/road/road_1_junction.glb"
#define STRAIGHT_PATH "assets/road/road_1_straight1.glb"
#define ROAD_SEGMENTS 8   // straight pieces per side
#define TJ_PATH       "assets/road/road_1_T_junctions_edit.glb"
#define TJ_YAW        90.0f     // turn it in 90 degree steps until the open sides face the right way
#define ROAD_END_Z    148.0f   // the road on the +z side stops here, nothing is drawn past it
#define TJ_Y          37.0f     // raise (+) or lower (-) the T junction until its road is level with the rest
#define TJ_Z          -124.5f     // move along z: negative = back toward the junction, positive = farther out
#define TJ_X          15.0f     // move along x: positive = toward +x, negative = toward -x

Model   roadModel;
Vector3 roadPos;
float   roadScale = 1.0f;

Model   straightModel;
Model   tjModel;           // T junction at the end of the +z road
float   tjDepth;           // how far it reaches along z, after scaling and turning

float   straightLen;      // length in world units, after scaling
bool    straightAlongX;   // true if the raw model runs along X

void LoadJunction()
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

void LoadStraight()   // needs roadScale, so call after LoadJunction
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

Vector3 TJunctionPosition()
{
    // Its near edge sits on ROAD_END_Z, so it continues the road past the cut
    return (Vector3){ TJ_X, TJ_Y, ROAD_END_Z + tjDepth / 2 + TJ_Z };
}

void LoadTJunction()   // needs roadScale, so call after LoadJunction
{
    tjModel = LoadModel(TJ_PATH);
    if (tjModel.meshCount == 0) {
        TraceLog(LOG_WARNING, "Could not load model: %s", TJ_PATH);
        return;
    }

    BoundingBox b = GetModelBoundingBox(tjModel);
    float sizeX = (b.max.x - b.min.x) * roadScale;
    float sizeZ = (b.max.z - b.min.z) * roadScale;

    // A quarter turn swaps which side of the model faces along z
    int quarter = ((int)(TJ_YAW / 90.0f + 0.5f)) % 2;
    tjDepth = quarter ? sizeX : sizeZ;

    // Center the mesh on its origin with its top at y = 0
    tjModel.transform = MatrixTranslate(-(b.min.x + b.max.x) / 2,
                                        -b.max.y,
                                        -(b.min.z + b.max.z) / 2);

    TraceLog(LOG_INFO, "T junction: %.1f x %.1f, depth along z %.1f", sizeX, sizeZ, tjDepth);
}

// Call after InitFog, since this applies the fog shader to the models
void InitRoad()
{
    LoadJunction();
    if (roadModel.meshCount == 0) return;

    LoadStraight();
    LoadTJunction();

    ApplyFog(&roadModel);
    ApplyFog(&straightModel);
    if (tjModel.meshCount > 0) {
        AddModelCollision(TJ_PATH, tjModel, TJunctionPosition(), TJ_YAW, roadScale);
        ApplyFog(&tjModel);
    }
}

void DrawStraight(Vector3 pos, float yaw)
{
    DrawModelEx(straightModel, pos, (Vector3){ 0, 1, 0 }, yaw,
                (Vector3){ roadScale, roadScale, roadScale }, WHITE);
}

// Draws a row of straight pieces going outward from the junction.
// endDist is how far from the center the road may reach (0 = no limit).
void DrawStraightRow(float dirX, float dirZ, float yaw, float endDist)
{
    for (int i = 0; i < ROAD_SEGMENTS; i++) {
        float dist = ROAD_SIZE / 2 + straightLen / 2 + i * straightLen;
        if (endDist > 0.0f && dist + straightLen / 2 > endDist) break;   // this piece would go past the cut
        DrawStraight((Vector3){ dirX * dist, 0, dirZ * dist }, yaw);
    }
}

void DrawTJunction()
{
    if (tjModel.meshCount == 0) return;

    DrawModelEx(tjModel, TJunctionPosition(), (Vector3){ 0, 1, 0 },
                TJ_YAW, (Vector3){ roadScale, roadScale, roadScale }, WHITE);
}

void DrawRoadPieces()
{
    if (roadModel.meshCount == 0) return;

    DrawModel(roadModel, roadPos, roadScale, WHITE);

    if (straightModel.meshCount == 0) return;

    DrawStraightRow( 1,  0, 90.0f, 0.0f);          // east
    DrawStraightRow(-1,  0, 90.0f, 0.0f);          // west
    DrawStraightRow( 0,  1,  0.0f, ROAD_END_Z);    // +z, cut at ROAD_END_Z
    DrawStraightRow( 0, -1,  0.0f, 0.0f);          // -z
    DrawTJunction();
}

void UnloadRoad()
{
    if (roadModel.meshCount > 0) UnloadModel(roadModel);
    if (straightModel.meshCount > 0) UnloadModel(straightModel);
    if (tjModel.meshCount > 0) UnloadModel(tjModel);
}