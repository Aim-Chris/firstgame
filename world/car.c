#include <raylib.h>
#include <raymath.h>
#include <world/world.h>

#define CAR_PATH  "assets/cars/Car4.glb"
#define CAR_SIZE  6.5f    // length of the car in world units
#define CAR_SIDE  9.0f    // distance from the road's center line to the car
#define CAR_Y    -0.25f   // lowers the car onto the road surface (negative = down)
#define CAR_X    CAR_SIDE
#define CAR_Z    (ROAD_SIZE / 2 + 4.0f)
#define CAR_YAW  0.0f

#define PROFILE_BINS 48      // slices along the car's length
#define STEP_HEIGHT  0.5f    // bumps up to this height don't block you

Model car;
float carScale = 1.0f;
bool  carAlongX;   // true if the raw model's long side runs along X

// ---------- Collision shape: a box whose top follows a hand-made silhouette ----------

static float   profile[PROFILE_BINS];   // top height (world y) of each slice
static float   halfLen, halfWid;        // half the footprint, along and across the car
static Vector2 axisFwd, axisRight;      // the car's length and width directions in world x/z
static bool    hasShape;

// Side silhouette: x = how far along the car (0 = one end, 1 = the other),
// y = height as a fraction of the car's full height. Straight lines between points.
static const Vector2 SILHOUETTE[] = {
    { 0.00f, 0.44f },   // front of the hood
    { 0.25f, 1.00f },   // top of the windshield
    { 1.00f, 1.00f },   // flat roof to the back, then straight down
};
#define SILHOUETTE_COUNT ((int)(sizeof(SILHOUETTE) / sizeof(SILHOUETTE[0])))

#define FLIP_SILHOUETTE 1   // set to 1 if the hood ends up at the wrong end of the car

static float SilhouetteAt(float u)
{
    if (u <= SILHOUETTE[0].x) return SILHOUETTE[0].y;

    for (int i = 0; i < SILHOUETTE_COUNT - 1; i++) {
        Vector2 a = SILHOUETTE[i], b = SILHOUETTE[i + 1];
        if (u <= b.x) return Lerp(a.y, b.y, (u - a.x) / (b.x - a.x));
    }
    return SILHOUETTE[SILHOUETTE_COUNT - 1].y;
}

// Same transform DrawCar applies, so the shape matches what you see
static Matrix CarWorldMatrix(void)
{
    float yaw = CAR_YAW + (carAlongX ? 90.0f : 0.0f);
    Matrix scale = MatrixScale(carScale, carScale, carScale);
    Matrix rot   = MatrixRotate((Vector3){ 0, 1, 0 }, yaw * DEG2RAD);
    Matrix trans = MatrixTranslate(CAR_X, CAR_Y, CAR_Z);

    Matrix m = MatrixMultiply(car.transform, scale);
    m = MatrixMultiply(m, rot);
    return MatrixMultiply(m, trans);
}

// World x/z to the car's own axes: s along its length, t across its width
static void ToCarSpace(float x, float z, float *s, float *t)
{
    float dx = x - CAR_X, dz = z - CAR_Z;
    *s = dx * axisFwd.x   + dz * axisFwd.y;
    *t = dx * axisRight.x + dz * axisRight.y;
}

static Vector3 CarVertex(const Mesh *mesh, int i, Matrix world)
{
    Vector3 v = { mesh->vertices[i * 3], mesh->vertices[i * 3 + 1],
                  mesh->vertices[i * 3 + 2] };
    return Vector3Transform(v, world);
}

// Position along the car's length (s) of slice number i
static float BinS(int i)
{
    return -halfLen + 2 * halfLen * i / (PROFILE_BINS - 1);
}

static void BuildShape(void)
{
    float yaw = CAR_YAW * DEG2RAD;
    axisFwd   = (Vector2){ sinf(yaw),  cosf(yaw) };
    axisRight = (Vector2){ cosf(yaw), -sinf(yaw) };

    Matrix world = CarWorldMatrix();
    halfLen = 0.0f;
    halfWid = 0.0f;
    float maxY = CAR_Y;

    // Size of the box: footprint and the car's real height
    for (int m = 0; m < car.meshCount; m++) {
        for (int i = 0; i < car.meshes[m].vertexCount; i++) {
            Vector3 v = CarVertex(&car.meshes[m], i, world);
            float s, t;
            ToCarSpace(v.x, v.z, &s, &t);
            if (fabsf(s) > halfLen) halfLen = fabsf(s);
            if (fabsf(t) > halfWid) halfWid = fabsf(t);
            if (v.y > maxY) maxY = v.y;
        }
    }
    if (halfLen <= 0.0f) return;

    // Top height of each slice comes from the hand-made silhouette
    for (int i = 0; i < PROFILE_BINS; i++) {
        float u = (BinS(i) + halfLen) / (2 * halfLen);
        if (FLIP_SILHOUETTE) u = 1.0f - u;
        profile[i] = CAR_Y + SilhouetteAt(u) * (maxY - CAR_Y);
    }

    hasShape = true;
}

// Height of the shape at position s along the car's length
static float ProfileAt(float s)
{
    float u = (s + halfLen) / (2 * halfLen) * (PROFILE_BINS - 1);
    if (u < 0.0f) u = 0.0f;
    if (u > PROFILE_BINS - 1) u = PROFILE_BINS - 1;

    int i = (int)u;
    if (i > PROFILE_BINS - 2) i = PROFILE_BINS - 2;
    return Lerp(profile[i], profile[i + 1], u - i);
}

// Height of the car's top at this spot, or 0 if the spot is outside the car.
// The radius widens the footprint, but the height is read at the spot itself,
// so a slope looks like a slope instead of a wall.
float CarTopAt(float x, float z, float radius)
{
    if (!hasShape) return 0.0f;

    float s, t;
    ToCarSpace(x, z, &s, &t);
    if (fabsf(s) > halfLen + radius || fabsf(t) > halfWid + radius) return 0.0f;

    return ProfileAt(s);
}

// True if a player of this radius, with feet at feetY, would be inside the car
bool CarBlocks(float x, float z, float feetY, float radius)
{
    return feetY < CarTopAt(x, z, radius) - STEP_HEIGHT;
}

// ---------- Loading and drawing ----------

void LoadCar()
{
    car = LoadModel(CAR_PATH);
    if (car.meshCount == 0) {
        TraceLog(LOG_WARNING, "Could not load model: %s", CAR_PATH);
        return;
    }

    BoundingBox b = GetModelBoundingBox(car);
    float sizeX = b.max.x - b.min.x;
    float sizeZ = b.max.z - b.min.z;

    carAlongX = (sizeX >= sizeZ);
    carScale  = CAR_SIZE / (carAlongX ? sizeX : sizeZ);

    // Center the car on its origin with its wheels at y = 0
    car.transform = MatrixTranslate(-(b.min.x + b.max.x) / 2,
                                    -b.min.y,
                                    -(b.min.z + b.max.z) / 2);

    BuildShape();
}

// Call after InitFog, since this applies the fog shader to the model
void InitCar()
{
    LoadCar();
    ApplyFog(&car);
}

// yaw = 0 points the car along +z, yaw = 180 flips it the other way
void DrawCar(Vector3 pos, float yaw)
{
    if (car.meshCount == 0) return;

    float fix = carAlongX ? 90.0f : 0.0f;   // line the car's long side up with z
    DrawModelEx(car, pos, (Vector3){ 0, 1, 0 }, yaw + fix,
                (Vector3){ carScale, carScale, carScale }, WHITE);
}

// All the cars in the world. Add more DrawCar calls here.
void DrawCars()
{
    DrawCar((Vector3){ CAR_X, CAR_Y, CAR_Z }, CAR_YAW);
}

void UnloadCar(void)
{
    hasShape = false;
    if (car.meshCount > 0) UnloadModel(car);
}

// ---------- Debug view (G key) ----------

static Vector3 CarPoint(float s, float t, float y)
{
    return (Vector3){ CAR_X + s * axisFwd.x + t * axisRight.x, y,
                      CAR_Z + s * axisFwd.y + t * axisRight.y };
}

void DrawCarBox(void)
{
    if (!hasShape) return;
    const float floorY = 0.05f;

    for (int side = -1; side <= 1; side += 2) {
        float t = side * halfWid;

        // Floor edge, top outline, and a few vertical lines
        DrawLine3D(CarPoint(-halfLen, t, floorY), CarPoint(halfLen, t, floorY), RED);
        for (int i = 0; i < PROFILE_BINS - 1; i++)
            DrawLine3D(CarPoint(BinS(i), t, profile[i]),
                       CarPoint(BinS(i + 1), t, profile[i + 1]), RED);
        for (int i = 0; i < PROFILE_BINS; i++)
            if (i % 6 == 0 || i == PROFILE_BINS - 1)
                DrawLine3D(CarPoint(BinS(i), t, floorY),
                           CarPoint(BinS(i), t, profile[i]), RED);
    }

    // Front and rear faces
    for (int end = 0; end < 2; end++) {
        float s = end ? halfLen : -halfLen;
        float h = profile[end ? PROFILE_BINS - 1 : 0];
        DrawLine3D(CarPoint(s, -halfWid, floorY), CarPoint(s, halfWid, floorY), RED);
        DrawLine3D(CarPoint(s, -halfWid, h),      CarPoint(s, halfWid, h),      RED);
    }
}