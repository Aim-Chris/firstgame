#include <raylib.h>
#include <raymath.h>
#include <math.h>
#include <world/world.h>

#define PA_PATH "assets/buildings/panel_apartment_building.glb"
#define PA_SIZE 100.0f    // length of the longest side, in world units
#define PA_Y    0.0f     // raise or lower it. Negative sinks it into the ground
#define PA_YAW  270.0f    // turn it in steps of 90 until the front faces the road
#define PA_ROAD_GAP  -0.5f    // space between the road edge and the building (negative = move it toward the road)

#define PA_SX   1       // which side of the road: +1 or -1
#define PA_Z    -90.0f   // where its center sits along the road

// Solid parts, in the raw model's units
static const BoundingBox PA_BOXES[] = {
    { { -0.1f, 0.0f, -12.3f }, { 60.1f, 17.4f, 1.6f } },   // the building, balconies included
};

static Model panel;
static float paScale = 1.0f;
static float paWidth;    // footprint along x, after scaling and turning
static float paDepth;    // footprint along z, after scaling and turning

Vector3 PanelApartmentPosition()
{
    return (Vector3){ PA_SX * (ROAD_SIZE / 2 + PA_ROAD_GAP + paWidth / 2), PA_Y, PA_Z };
}

// Call after InitFog, since this applies the fog shader to the model
void InitPanelApartment()
{
    panel = LoadModel(PA_PATH);
    if (panel.meshCount == 0) {
        TraceLog(LOG_WARNING, "Could not load model: %s", PA_PATH);
        return;
    }

    BoundingBox b = GetModelBoundingBox(panel);
    float sizeX = b.max.x - b.min.x;
    float sizeZ = b.max.z - b.min.z;
    float biggest = (sizeX > sizeZ) ? sizeX : sizeZ;

    paScale = PA_SIZE / biggest;
    paWidth = sizeX * paScale;
    paDepth = sizeZ * paScale;

    // Turned a quarter, the footprint swaps sides
    int quarter = (int)roundf(PA_YAW / 90.0f);
    if (quarter % 2 != 0) { float t = paWidth; paWidth = paDepth; paDepth = t; }

    // Center on its origin with the bottom at y = 0, so rotating it is safe
    panel.transform = MatrixTranslate(-(b.min.x + b.max.x) / 2,
                                           -b.min.y,
                                           -(b.min.z + b.max.z) / 2);

    TraceLog(LOG_INFO, "PANEL APARTMENT: height %.2f, footprint %.2f x %.2f (after scaling)",
             (b.max.y - b.min.y) * paScale, paWidth, paDepth);

    AddModelBoxes(panel, PA_BOXES, sizeof(PA_BOXES) / sizeof(PA_BOXES[0]),
                  PanelApartmentPosition(), PA_YAW, paScale);
    ApplyFog(&panel);
}

void DrawPanelApartment()
{
    if (panel.meshCount == 0) return;

    DrawModelEx(panel, PanelApartmentPosition(), (Vector3){ 0, 1, 0 }, PA_YAW,
                (Vector3){ paScale, paScale, paScale }, WHITE);
}

void UnloadPanelApartment()
{
    if (panel.meshCount > 0) UnloadModel(panel);
}