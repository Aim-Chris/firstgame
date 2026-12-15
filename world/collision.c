#include <raylib.h>
#include <raymath.h>
#include <world/world.h>

// Shared list of solid boxes for the buildings. Each building file adds its
// boxes once, right after it loads its model.

#define MAX_BOXES       64
#define BOX_STEP_HEIGHT 0.5f   // ledges up to this height don't block you

static BoundingBox boxes[MAX_BOXES];
static int boxCount;

void ClearCollisionBoxes()
{
    boxCount = 0;
}

void AddCollisionBox(BoundingBox b)
{
    if (boxCount >= MAX_BOXES) {
        TraceLog(LOG_WARNING, "Too many collision boxes, raise MAX_BOXES in collision.c");
        return;
    }
    boxes[boxCount++] = b;
}

// Same transform DrawModelEx applies, so the box lines up with what you see
Matrix ModelWorldMatrix(Model model, Vector3 pos, float yaw, float scale)
{
    Matrix m = MatrixMultiply(model.transform, MatrixScale(scale, scale, scale));
    m = MatrixMultiply(m, MatrixRotate((Vector3){ 0, 1, 0 }, yaw * DEG2RAD));
    return MatrixMultiply(m, MatrixTranslate(pos.x, pos.y, pos.z));
}

// local is in the raw model's own units (what Blender or a glb viewer shows).
// Turning in steps of 90 keeps the box lined up with the world axes.
void AddModelBox(Model model, BoundingBox local, Vector3 pos, float yaw, float scale)
{
    Matrix world = ModelWorldMatrix(model, pos, yaw, scale);
    BoundingBox out = { { 1e9f, 1e9f, 1e9f }, { -1e9f, -1e9f, -1e9f } };

    for (int i = 0; i < 8; i++) {
        Vector3 corner = {
            (i & 1) ? local.max.x : local.min.x,
            (i & 2) ? local.max.y : local.min.y,
            (i & 4) ? local.max.z : local.min.z
        };
        Vector3 v = Vector3Transform(corner, world);
        out.min = Vector3Min(out.min, v);
        out.max = Vector3Max(out.max, v);
    }
    AddCollisionBox(out);
}

// Adds a list of boxes given in raw model units
void AddModelBoxes(Model model, const BoundingBox *local, int count,
                   Vector3 pos, float yaw, float scale)
{
    for (int i = 0; i < count; i++) AddModelBox(model, local[i], pos, yaw, scale);
}

bool InsideFootprint(BoundingBox b, float x, float z, float radius)
{
    return x > b.min.x - radius && x < b.max.x + radius &&
           z > b.min.z - radius && z < b.max.z + radius;
}

// True if a player of this radius, with feet at feetY, would be inside a box
bool BoxesBlock(float x, float z, float feetY, float radius)
{
    for (int i = 0; i < boxCount; i++)
        if (InsideFootprint(boxes[i], x, z, radius) &&
            feetY < boxes[i].max.y - BOX_STEP_HEIGHT)
            return true;
    return false;
}

// Highest box top you can stand on at this spot, or 0 if none.
// Only counts tops at or below your feet (plus a step), so walking next to a
// tall building never pops you onto its roof.
float BoxTopAt(float x, float z, float feetY)
{
    float top = 0.0f;
    for (int i = 0; i < boxCount; i++) {
        float h = boxes[i].max.y;
        if (h > top && h <= feetY + BOX_STEP_HEIGHT && InsideFootprint(boxes[i], x, z, 0.0f))
            top = h;
    }
    return top;
}

// Debug view (G key)
void DrawBoxes()
{
    for (int i = 0; i < boxCount; i++) DrawBoundingBox(boxes[i], RED);
}