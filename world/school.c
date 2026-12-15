#include <raylib.h>
#include <raymath.h>
#include <world/world.h>

#define SCHOOL_PATH "assets/buildings/school.glb"
#define SCHOOL_SIZE 60.0f   // length of the longest side, in world units
#define SCHOOL_GAP  -0.05f   // space between the road edge and the school (negative = overlap)
#define SCHOOL_YAW  180.0f  // the door is on the +z side at 0
#define SCHOOL_SX   -1      // which corner of the junction: +1 or -1 on each axis
#define SCHOOL_SZ    1

// Solid parts, in the raw model's units. The awning is above your head and the ground plane is flat.
static const BoundingBox SCHOOL_BOXES[] = {
    { { -15.0f, 0.0f, -5.0f }, {  15.0f, 8.0f, 5.0f } },   // main wing
    { { -25.0f, 0.0f, -5.0f }, { -15.0f, 8.0f, 9.0f } },   // side wing
    { {  15.8f, 0.0f,  3.3f }, {  26.6f, 3.4f, 3.7f } },   // wall under the awning
};

Model school;
float schoolScale = 1.0f;
float schoolWidth;   // footprint along x, after scaling
float schoolDepth;   // footprint along z, after scaling

void LoadSchool()
{
    school = LoadModel(SCHOOL_PATH);
    if (school.meshCount == 0) {
        TraceLog(LOG_WARNING, "Could not load model: %s", SCHOOL_PATH);
        return;
    }

    BoundingBox b = GetModelBoundingBox(school);
    float sizeX = b.max.x - b.min.x;
    float sizeZ = b.max.z - b.min.z;
    float biggest = (sizeX > sizeZ) ? sizeX : sizeZ;

    schoolScale = SCHOOL_SIZE / biggest;
    schoolWidth = sizeX * schoolScale;
    schoolDepth = sizeZ * schoolScale;

    // Center on its origin with the bottom at y = 0, so rotating it is safe
    school.transform = MatrixTranslate(-(b.min.x + b.max.x) / 2,
                                       -b.min.y,
                                       -(b.min.z + b.max.z) / 2);
}

Vector3 SchoolPosition()
{
    return (Vector3){
        SCHOOL_SX * (ROAD_SIZE / 2 + SCHOOL_GAP + schoolWidth / 2),
        0,
        SCHOOL_SZ * (ROAD_SIZE / 2 + SCHOOL_GAP + schoolDepth / 2)
    };
}

// Call after InitFog, since this applies the fog shader to the model
void InitSchool()
{
    LoadSchool();
    if (school.meshCount == 0) return;

    AddModelBoxes(school, SCHOOL_BOXES, sizeof(SCHOOL_BOXES) / sizeof(SCHOOL_BOXES[0]),
                  SchoolPosition(), SCHOOL_YAW, schoolScale);
    ApplyFog(&school);
}

void DrawSchool()
{
    if (school.meshCount == 0) return;

    DrawModelEx(school, SchoolPosition(), (Vector3){ 0, 1, 0 }, SCHOOL_YAW,
                (Vector3){ schoolScale, schoolScale, schoolScale }, WHITE);
}

void UnloadSchool()
{
    if (school.meshCount > 0) UnloadModel(school);
}