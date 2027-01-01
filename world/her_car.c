#include <raylib.h>
#include <raymath.h>
#include <rlgl.h>
#include <world/world.h>
#include <world/her_car.h>

#define HER_CAR_PATH  "assets/cars/her_car.glb"
#define HER_CAR_X     -4.5f     // where it ran out of gas
#define HER_CAR_Z     -5.0f
#define HER_CAR_YAW    6.0f     // degrees
#define HER_CAR_SIZE   1.35f
#define HER_CAR_LIFT   0.15f    // the tires go this far below the middle of the model
#define DOOR_OPEN      1.05f    // radians

#define GLASS_MATERIAL  3       // raylib puts its own material at 0, so this is number 2 in the file
#define GLASS_COLOR     (Color){ 120, 150, 170, 60 }

// Which meshes of the model belong to which part
#define DOOR_FIRST   12
#define DOOR_LAST    15
#define WHEEL_MESH   11
#define TIRE_FIRST   19
#define TIRE_COUNT   4

static const Vector3 DOOR_HINGE  = { 1.01f, 0.60f, 1.42f };
static const Vector3 WHEEL_PLACE = { 0.5755f, 0.7189f, 1.1587f };
static const Vector3 WHEEL_AXIS  = { 0.0f, 0.507f, -0.862f };
static const Vector3 TIRES[TIRE_COUNT] = {        // the first and the third are in front
    {  0.8446f, 0.1979f,  2.0425f }, {  0.8446f, 0.1979f, -1.0651f },
    { -0.6829f, 0.1979f,  2.0425f }, { -0.6829f, 0.1979f, -1.0651f },
};

CarPose herCar;
static Model herCarModel;

// ---------- Loading ----------

void ParkHerCar()
{
    herCar = (CarPose){ { HER_CAR_X, 0.0f, HER_CAR_Z }, HER_CAR_YAW * DEG2RAD, HER_CAR_SIZE, 0.0f, 0.0f, 0.0f };
}

// Call after InitFog and ClearCollision
void InitHerCar()
{
    ParkHerCar();
    herCarModel = LoadModel(HER_CAR_PATH);
    if (herCarModel.meshCount <= TIRE_FIRST) {
        TraceLog(LOG_WARNING, "Could not load model: %s", HER_CAR_PATH);
        return;
    }

    herCarModel.transform = MatrixTranslate(0.0f, HER_CAR_LIFT, 0.0f);
    herCarModel.materials[GLASS_MATERIAL].maps[MATERIAL_MAP_DIFFUSE].color = GLASS_COLOR;
    AddModelCollision(HER_CAR_PATH, herCarModel, herCar.pos, HER_CAR_YAW, HER_CAR_SIZE);
}

void UnloadHerCar()
{
    if (herCarModel.meshCount > 0) UnloadModel(herCarModel);
    herCarModel = (Model){ 0 };
}

// ---------- Drawing ----------

Matrix CarMatrix(CarPose c)
{
    Matrix m = MatrixMultiply(MatrixTranslate(0.0f, HER_CAR_LIFT, 0.0f), MatrixScale(c.size, c.size, c.size));
    m = MatrixMultiply(m, MatrixRotateY(c.yaw));
    return MatrixMultiply(m, MatrixTranslate(c.pos.x, c.pos.y, c.pos.z));
}

// Turns a part of the car around a point of the car
Matrix TurnAround(Vector3 point, Matrix turn)
{
    Matrix m = MatrixMultiply(MatrixTranslate(-point.x, -point.y, -point.z), turn);
    return MatrixMultiply(m, MatrixTranslate(point.x, point.y, point.z));
}

// How one mesh moves inside the car
Matrix PartMatrix(CarPose c, int mesh)
{
    if (mesh >= DOOR_FIRST && mesh <= DOOR_LAST) return TurnAround(DOOR_HINGE, MatrixRotateY(-c.door * DOOR_OPEN));
    if (mesh == WHEEL_MESH) return TurnAround(WHEEL_PLACE, MatrixRotate(WHEEL_AXIS, c.steer));
    if (mesh >= TIRE_FIRST && mesh < TIRE_FIRST + TIRE_COUNT) {
        int tire = mesh - TIRE_FIRST;
        Matrix turn = MatrixRotateX(c.roll);
        if (tire % 2 == 0) turn = MatrixMultiply(turn, MatrixRotateY(c.steer * 0.25f));
        return TurnAround(TIRES[tire], turn);
    }
    return MatrixIdentity();
}

Vector3 DoorPoint(CarPose c, Vector3 point)
{
    return Vector3Transform(point, PartMatrix(c, DOOR_FIRST));
}

void DrawCarParts(CarPose c, Shader shader, bool glass)
{
    Matrix place = CarMatrix(c);
    for (int i = 0; i < herCarModel.meshCount; i++) {
        int material = herCarModel.meshMaterial[i];
        if ((material == GLASS_MATERIAL) != glass) continue;
        herCarModel.materials[material].shader = shader;
        DrawMesh(herCarModel.meshes[i], herCarModel.materials[material], MatrixMultiply(PartMatrix(c, i), place));
    }
}

void DrawCarPose(CarPose c, Shader shader)
{
    DrawCarParts(c, shader, false);
}

void DrawCarGlass(CarPose c, Shader shader)
{
    rlDrawRenderBatchActive();
    rlDisableDepthMask();       // so you can still see her behind the windows
    DrawCarParts(c, shader, true);
    rlEnableDepthMask();
}

void DrawHerCar()
{
    DrawCarPose(herCar, fogShader);
    DrawCarGlass(herCar, fogShader);
}