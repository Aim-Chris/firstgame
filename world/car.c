#include <raylib.h>
#include <raymath.h>
#include <world/world.h>

#define CAR_PATH  "assets/cars/Car4.glb"
#define CAR_SIZE  6.5f    // length of the car in world units
#define CAR_SIDE  9.0f    // distance from the road's center line to the car
#define CAR_Y    -0.25f   // lowers the car onto the road surface (negative = down)
#define CAR_X    CAR_SIDE
#define CAR_Z    (ROAD_SIZE / 2 + 4.0f)
#define CAR_YAW  0.0f      // keep this 0 or 180, see the note below

Model car;
float carScale = 1.0f;
bool  carAlongX;   // true if the raw model's long side runs along X
float carWidth;    // side-to-side size in world units, after scaling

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
    carWidth = (carAlongX ? sizeZ : sizeX) * carScale;

    // Center the car on its origin with its wheels at y = 0
    car.transform = MatrixTranslate(-(b.min.x + b.max.x) / 2,
                                    -b.min.y,
                                    -(b.min.z + b.max.z) / 2);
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
    DrawCar((Vector3){ CAR_SIDE, CAR_Y, ROAD_SIZE / 2 + 4.0f }, 0.0f);
}

void UnloadCar()
{
    if (car.meshCount > 0) UnloadModel(car);
}

// True if a player of this radius standing at (x, z) would be inside the car
bool CarBlocks(float x, float z, float radius)
{
    if (car.meshCount == 0) return false;

    float halfX = carWidth / 2;   // the car's long side runs along z
    float halfZ = CAR_SIZE / 2;

    return x > CAR_X - halfX - radius && x < CAR_X + halfX + radius &&
           z > CAR_Z - halfZ - radius && z < CAR_Z + halfZ + radius;
}