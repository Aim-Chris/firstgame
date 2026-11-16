#include <raylib.h>
#include <raymath.h>
#include <world/world.h>

#define CAR_PATH  "assets/cars/Car4.glb"
#define CAR_SIZE  6.5f    // length of the car in world units
#define CAR_SIDE  9.0f    // distance from the road's center line to the car
#define CAR_Y    -0.25f   // lowers the car onto the road surface (negative = down)

static Model car;
static float carScale = 1.0f;
static bool  carAlongX;   // true if the raw model's long side runs along X

static void LoadCar(void)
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
}

// Call after InitFog, since this applies the fog shader to the model
void InitCar(void)
{
    LoadCar();
    ApplyFog(&car);
}

// yaw = 0 points the car along +z, yaw = 180 flips it the other way
static void DrawCar(Vector3 pos, float yaw)
{
    if (car.meshCount == 0) return;

    float fix = carAlongX ? 90.0f : 0.0f;   // line the car's long side up with z
    DrawModelEx(car, pos, (Vector3){ 0, 1, 0 }, yaw + fix,
                (Vector3){ carScale, carScale, carScale }, WHITE);
}

// All the cars in the world. Add more DrawCar calls here.
void DrawCars(void)
{
    DrawCar((Vector3){ CAR_SIDE, CAR_Y, ROAD_SIZE / 2 + 4.0f }, 0.0f);
}

void UnloadCar(void)
{
    if (car.meshCount > 0) UnloadModel(car);
}