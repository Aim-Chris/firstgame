#include <raylib.h>
#include <raymath.h>
#include <world/world.h>
#include <world/her_car.h>
#include <cutscene/night.h>
#include <cutscene/actors.h>
#include <cutscene/drive.h>
#include <cutscene/mouth.h>
#include <cutscene/stage.h>

#define PARTY_PATH   "assets/cutscene/party_street.glb"
#define DOOR_PATH    "assets/cutscene/front_door.glb"
#define FOREST_PATH  "assets/cutscene/forest_road.glb"
#define LUMINA_PATH  "assets/cutscene/lumina.glb"
#define FRIEND_PATH  "assets/cutscene/friend.glb"

#define NIGHT_SKY    (Color){ 11, 15, 28, 255 }
#define NIGHT_LIGHT  (Vector3){ 0.25f, 0.30f, 0.46f }     // moonlight
#define GREY_LIGHT   (Vector3){ 0.55f, 0.56f, 0.56f }     // in the fog near the town
#define NIGHT_FOG    0.012f
#define TOWN_FOG     0.055f

#define LAWN        -0.12f     // heights of the ground at the party
#define DRIVEWAY    -0.24f
#define STREET      -0.43f

#define CAR_START    (Vector2){ -2.0f, 6.0f }
#define LUMINA_SPOT  (Vector3){ 2.15f, LAWN, 5.0f }
#define FRIEND_SPOT  (Vector3){ 3.20f, LAWN, 5.0f }

#define TURN_TIME    0.5f       // seconds, in the shot where she gets in
#define WALK_TIME    1.9f
#define RADIO_INSIDE  0.35f    // how loud the song is when the camera is in the car
#define RADIO_OUTSIDE 0.17f    // and when it's outside
#define RADIO_ON      1.9f     // seconds after she starts the car
#define WALK_SHOT     2.3f     // the camera changes here

#define DRIVEWAY_END 9.0f       // meters, then her friend stops waving

#define WALK_OFF_AT  4.5f       // seconds, then she turns around and leaves
#define HOUSE_SPEED  1.35f      // how fast she walks, in meters every second
#define HOUSE_HINGE  (Vector3){ 2.4993f, 0.3979f, -1.6616f }      // where the front door is

#define FORK         240.0f    // meters from the start of the forest road to the shortcut

static Model  street, forest, houseDoor;
static Rig    lumina, friend;
static Matrix luminaPlace, friendPlace;
static Mouth  luminaMouth, friendMouth;
static CarPose car;            // the car at night. In the town it's herCar
static bool   loaded;
static bool   friendHere;
static float  friendYaw;      // where her friend looks
static float  lights;          // headlights, 0 = off
static float  foggy;           // 0 = clear night, 1 = the fog of the town
static float  redLight;        // the "no gas" light
static float  stageTime;

static const Vector2 STREET_ROAD[] = {
    { -2, 6 }, { -2, 12 }, { -2.5f, 18 }, { -5, 25 }, { -10, 31 }, { -17, 35.5f }, { -25, 38 }, { -35, 39.5f }, { -50, 40 }, { -70, 40 },
};
#define STREET_POINTS ((int)(sizeof(STREET_ROAD) / sizeof(STREET_ROAD[0])))

// From the lawn to the stairs of the house
static const Vector2 HOUSE_PATH[] = { { 3.20f, 5.0f }, { 2.75f, 3.9f }, { 2.20f, 2.7f } };
#define HOUSE_POINTS ((int)(sizeof(HOUSE_PATH) / sizeof(HOUSE_PATH[0])))

// The forest road goes straight, then a curve to the right starts the shortcut
#define STRAIGHT_POINTS 25
#define CURVE_POINTS    3
#define SHORTCUT_POINTS 20
#define FOREST_POINTS   (STRAIGHT_POINTS + CURVE_POINTS + SHORTCUT_POINTS)
#define CURVE_SIZE      28.0f
#define CURVE_ANGLE     (60.0f * DEG2RAD)
static Vector2 forestRoad[FOREST_POINTS];

// Where the mouths are on their textures, in pixels
static const Rectangle LUMINA_LIPS[] = { { 51, 1581, 109, 97 } };
static const Rectangle FRIEND_LIPS[] = { { 1341, 2176, 234, 272 } };

// ---------- Getting ready ----------

void ParkAtParty()
{
    car = (CarPose){ { CAR_START.x, DRIVEWAY, CAR_START.y }, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f };
    lights = foggy = redLight = 0.0f;
    friendHere = true;
    friendYaw  = -1.4f;            // to the car
}

void StageLips(float luminaOpen, float friendOpen, float dt)
{
    MoveMouth(&luminaMouth, luminaOpen, dt);
    MoveMouth(&friendMouth, friendOpen, dt);
}

// ---------- Loading ----------

void BuildForestRoad()
{
    int n = 0;
    for (int i = 0; i < STRAIGHT_POINTS; i++) forestRoad[n++] = (Vector2){ -2.0f, -40.0f + i * 10.0f };
    for (int i = 1; i <= CURVE_POINTS; i++) {
        float a = CURVE_ANGLE * i / CURVE_POINTS;
        forestRoad[n++] = (Vector2){ -2.0f - CURVE_SIZE + cosf(a) * CURVE_SIZE, 200.0f + sinf(a) * CURVE_SIZE };
    }
    Vector2 end = forestRoad[n - 1];
    for (int i = 1; i <= SHORTCUT_POINTS; i++)
        forestRoad[n++] = (Vector2){ end.x - sinf(CURVE_ANGLE) * 10.0f * i, end.y + cosf(CURVE_ANGLE) * 10.0f * i };
}

void LoadStage()
{
    if (loaded) return;
    loaded = true;
    LoadNight();
    street = LoadModel(PARTY_PATH);
    forest = LoadModel(FOREST_PATH);
    houseDoor = LoadModel(DOOR_PATH);
    houseDoor.transform = MatrixTranslate(HOUSE_HINGE.x, HOUSE_HINGE.y, HOUSE_HINGE.z);
    UseNight(&houseDoor);
    UseNight(&street);
    UseNight(&forest);
    LoadRig(&lumina, LUMINA_PATH);
    LoadRig(&friend, FRIEND_PATH);
    LoadMouth(&luminaMouth, &lumina, "assets/cutscene/mouth_lumina.png", LUMINA_LIPS, 1);
    LoadMouth(&friendMouth, &friend, "assets/cutscene/mouth_friend.png", FRIEND_LIPS, 1);
    LoadCarSounds();
    BuildForestRoad();
    ParkAtParty();
}

void ResetStage()
{
    if (!loaded) return;
    StopCarSounds();
    StageLips(0.0f, 0.0f, 1.0f);      // one whole second, so they close at once
    stageTime = 0.0f;
}

void UnloadStage()
{
    if (!loaded) return;
    loaded = false;
    UnloadCarSounds();
    UnloadMouth(&luminaMouth);
    UnloadMouth(&friendMouth);
    UnloadRig(&lumina);
    UnloadRig(&friend);
    if (street.meshCount > 0) UnloadModel(street);
    if (forest.meshCount > 0) UnloadModel(forest);
    if (houseDoor.meshCount > 0) UnloadModel(houseDoor);
    street = forest = houseDoor = (Model){ 0 };
    UnloadNight();
}

// ---------- Small helpers ----------

// 0 before "from", 1 after "to", soft in between
float Between(float time, float from, float to)
{
    float t = Clamp((time - from) / (to - from), 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}

Vector3 FromCar(Vector3 point)
{
    return Vector3Transform(point, CarMatrix(car));
}

Color StageFog()
{
    return ColorLerp(NIGHT_SKY, SKY_COLOR, foggy);
}

void SitInCar(CarPose c, float time)
{
    SetPose(&lumina, DrivePose(time, c.steer));
    luminaPlace = SeatMatrix(c);
}

void DriveForest(float distance, float time)
{
    DriveAlong(&car, forestRoad, FOREST_POINTS, distance, 0.0f);
    SitInCar(car, time);
    friendHere = false;
    lights = 1.0f;
}

// ---------- The shots ----------

void ActParty(float time, bool first)
{
    if (first) ParkAtParty();
    SetParty(0.55f * Clamp(time, 0.0f, 1.0f));
    SetPose(&lumina, StandPose(time));
    SetPose(&friend, StandPose(time + 2.0f));
    luminaPlace = PersonMatrix(LUMINA_SPOT, PI / 2, PERSON_SIZE);
    friendPlace = PersonMatrix(FRIEND_SPOT, -PI / 2, PERSON_SIZE);
}

// They stand in front of each other. The one who talks moves her hands, the other one listens
void StandAndTalk(float time, bool luminaTalks)
{
    Pose listen = StandPose(time + 2.0f);
    listen.headDown = 0.02f + 0.03f * sinf(time * 2.3f);      // nods a little
    SetPose(&lumina, luminaTalks ? TalkPose(time, luminaMouth.open) : listen);
    SetPose(&friend, luminaTalks ? listen : TalkPose(time, friendMouth.open));
    luminaPlace = PersonMatrix(LUMINA_SPOT,  PI / 2, PERSON_SIZE);
    friendPlace = PersonMatrix(FRIEND_SPOT, -PI / 2, PERSON_SIZE);
    SetParty(0.4f);
}

void ActLuminaTalks(float time, bool first)
{
    if (first) ParkAtParty();
    StandAndTalk(time, true);
}

void ActFriendTalks(float time, bool first)
{
    if (first) ParkAtParty();
    StandAndTalk(time + 4.0f, false);
}

// Her friend turns to the car with her whole body, and her head is a bit faster.
// waving: 0 = her arm hangs down, 1 = she waves
void FriendWatches(Vector3 target, float waving, float time, bool first)
{
    static float last;
    float want = atan2f(target.x - FRIEND_SPOT.x, target.z - FRIEND_SPOT.z);
    if (first) last = time;
    float dt = Clamp(time - last, 0.0f, 0.1f);
    last = time;

    float turning = Clamp((want - friendYaw) * 1.6f, -1.8f, 1.8f);      // radians every second
    friendYaw += turning * dt;

    Pose  p    = StandPose(time + 2.0f);
    float step = Clamp(fabsf(turning) * 3.0f, 0.0f, 1.0f);      // little steps while she turns
    p.foot[0].y += fmaxf(0.0f,  sinf(time * 7.0f)) * 0.07f * step;
    p.foot[1].y += fmaxf(0.0f, -sinf(time * 7.0f)) * 0.07f * step;
    p.headTurn = Clamp(want - friendYaw, -1.0f, 1.0f);
    p.turn     = p.headTurn * 0.3f;
    p.headTurn -= p.turn;
    SetPose(&friend, MixPose(p, WavePose(p, time), waving));
    friendPlace = PersonMatrix(FRIEND_SPOT, friendYaw, PERSON_SIZE);
}

// She turns around, walks to her car and gets in. This is filmed in two shots.
void GoToCar(float time, bool first)
{
    static bool opened, closed;
    if (first) { ParkAtParty(); opened = closed = false; friendYaw = -PI / 2; }

    float inside = time - TURN_TIME - WALK_TIME;      // seconds since she's at the door
    car.door = GetInDoor(inside);
    if (!opened && inside > 0.45f) { opened = true; PlayCarDoor(true); }
    if (!closed && inside > 4.55f) { closed = true; PlayCarDoor(false); }

    SetParty(0.4f);
    FriendWatches(Vector3Transform((Vector3){ 0 }, luminaPlace), Between(time, 0.3f, 0.9f), time, first);

    if (inside >= 0.0f) {
        SetPose(&lumina, GetInPose(inside, car));
        luminaPlace = SeatMatrix(car);
        return;
    }

    // The first spot of GetInPose, so nothing jumps when she gets there
    Vector3 door  = Vector3Transform((Vector3){ 1.28f, 0.234f, -0.52f }, SeatMatrix(car));
    Vector3 way   = Vector3Subtract(door, LUMINA_SPOT);
    float   along = Clamp((time - TURN_TIME) / WALK_TIME, 0.0f, 1.0f);
    along = Lerp(along, Between(along, 0.0f, 1.0f), 0.5f);                 // starts and stops a bit softer

    float yaw = atan2f(way.x, way.z);
    yaw = Lerp(PI / 2, yaw, Between(time, 0.0f, TURN_TIME + 0.2f));
    yaw = Lerp(yaw, -PI / 2, Between(time, TURN_TIME + WALK_TIME - 0.5f, TURN_TIME + WALK_TIME));

    float walking = Between(time, TURN_TIME - 0.15f, TURN_TIME + 0.15f) - Between(inside, -0.3f, 0.0f);
    SetPose(&lumina, MixPose(StandPose(0.0f), WalkPose(along * Vector3Length(way)), walking));
    luminaPlace = PersonMatrix(Vector3Lerp(LUMINA_SPOT, door, along), yaw, PERSON_SIZE);
}

void ActWalkToCar(float time, bool first)
{
    GoToCar(time, first);
}

void ActGetIn(float time, bool first)
{
    (void)first;
    GoToCar(time + WALK_SHOT, false);
}

void ActStartCar(float time, bool first)
{
    if (first) { ParkAtParty(); PlayCarStart(); }
    SetParty(0.18f);
    SetEngine(0.35f * Between(time, 1.3f, 1.9f), 0.85f);
    SetRadio(time > RADIO_ON ? RADIO_INSIDE : 0.0f);
    lights = Between(time, 1.1f, 1.25f);
    FriendWatches(car.pos, 1.0f, time, first);
    SitInCar(car, time);
}

// Her friend turns around and walks to the house, out of the picture. time = since she started
void FriendWalksOff(float time)
{
    float walked = fmaxf(0.0f, time - 0.25f) * HOUSE_SPEED;
    Vector2 here = PointOnRoad(HOUSE_PATH, HOUSE_POINTS, walked), ahead = PointOnRoad(HOUSE_PATH, HOUSE_POINTS, walked + 0.4f);

    float yaw = atan2f(ahead.x - here.x, ahead.y - here.y);
    yaw = Lerp(friendYaw, yaw, Between(time, 0.0f, 0.9f));       // turns while she takes the first steps

    SetPose(&friend, MixPose(StandPose(time), WalkPose(walked), Between(time, 0.1f, 0.45f)));
    friendPlace = PersonMatrix((Vector3){ here.x, LAWN, here.y }, yaw, PERSON_SIZE);
}

void ActLeave(float time, bool first)
{
    if (first) { ParkAtParty(); lights = 1.0f; }
    float distance = 0.7f * time * time + 0.6f * time;
    float ground = Lerp(DRIVEWAY, STREET, Clamp(distance / 7.0f, 0.0f, 1.0f));
    DriveAlong(&car, STREET_ROAD, STREET_POINTS, distance, ground);
    SitInCar(car, time);
    if (time < WALK_OFF_AT) FriendWatches(car.pos, 1.0f - Between(distance, DRIVEWAY_END, DRIVEWAY_END + 7.0f), time, first);
    else                    FriendWalksOff(time - WALK_OFF_AT);
    SetParty(0.45f);
    SetEngine(0.45f * Clamp(1.2f - distance / 50.0f, 0.15f, 1.0f), 0.85f + 0.08f * time);
    SetRadio(RADIO_OUTSIDE * Clamp(1.3f - distance / 35.0f, 0.3f, 1.0f));
}

void ActForest(float time, bool first)
{
    if (first) { SetParty(0.0f); foggy = redLight = 0.0f; }
    DriveForest(60.0f + time * 13.0f, time);
    SetEngine(0.45f, 1.25f);
    SetRadio(RADIO_OUTSIDE * 1.4f);
}

void ActSign(float time, bool first)
{
    (void)first;
    DriveForest(FORK - 60.0f + time * 11.0f - 0.35f * time * time, time);
    SetEngine(0.35f, 1.2f - 0.06f * time);
    SetRadio(RADIO_INSIDE);
}

void ActTurnOff(float time, bool first)
{
    (void)first;
    DriveForest(FORK - 12.0f + time * 7.0f + 0.5f * time * time, time);
    foggy = 0.10f * Between(time, 2.0f, 5.0f);
    SetEngine(0.45f * Clamp(1.2f - time / 7.0f, 0.2f, 1.0f), 0.95f + 0.07f * time);
    SetRadio(RADIO_OUTSIDE * 1.4f);
}

void ActFoggy(float time, bool first)
{
    (void)first;
    DriveForest(FORK + 60.0f + time * 9.0f, time);
    foggy = 0.10f + 0.65f * Between(time, 0.0f, 4.5f);
    SetEngine(0.35f, 1.1f);
    SetRadio(RADIO_INSIDE);
}

// The engine coughs and dies
void ActNoGas(float time, bool first)
{
    if (first) { SetEngine(0.0f, 1.0f); PlayCarStall(); }
    DriveForest(FORK + 110.0f + time * 7.0f - 0.7f * time * time, time);
    foggy    = 0.80f;
    redLight = fmodf(time, 0.7f) < 0.42f ? 1.0f : 0.0f;
    SetRadio(RADIO_INSIDE);        // the engine is dead, but the radio still plays
}

// The car rolls into the town without a sound and stops for good
void ActStop(float time, bool first)
{
    (void)first;
    SetEngine(0.0f, 1.0f);
    SetRadio(RADIO_INSIDE * (1.0f - Between(time, 0.0f, 0.4f)));      // the music of the game takes over here
    ParkHerCar();
    float left = 1.0f - Clamp(time / 5.0f, 0.0f, 1.0f);
    float distance = 42.0f * left * left;
    herCar.pos.x -= sinf(herCar.yaw) * distance;
    herCar.pos.z -= cosf(herCar.yaw) * distance;
    herCar.roll   = -distance / (0.35f * herCar.size);
    SitInCar(herCar, time);

    lights = 1.0f;
    if (time > 5.3f) lights = (sinf(time * 31.0f) > 0.0f && time < 5.9f) ? 0.5f : 0.0f;    // they flicker and go out
}

void ActSilence(float time, bool first)
{
    if (first) { ParkHerCar(); lights = 0.0f; }
    SitInCar(herCar, time);
}

// ---------- Drawing ----------

// The colors of the party change with the beat
Vector3 PartyColor()
{
    static const Vector3 colors[] = { { 1.9f, 0.5f, 1.6f }, { 0.5f, 0.9f, 2.0f }, { 2.0f, 0.8f, 0.5f }, { 1.0f, 0.5f, 2.1f } };
    float beat = stageTime * 124.0f / 60.0f / 2.0f;
    int   i    = (int)beat % 4;
    return Vector3Lerp(colors[i], colors[(i + 1) % 4], Between(beat - (int)beat, 0.7f, 1.0f));
}

void LightStage(Place place, Camera3D camera, float faceLight)
{
    Color   fog     = StageFog();
    Vector3 ambient = Vector3Lerp(NIGHT_LIGHT, GREY_LIGHT, foggy);
    SetNight(camera.position, fog, Lerp(NIGHT_FOG, TOWN_FOG, foggy), ambient);

    // A soft light next to the camera, so you can see their faces. Like in a real film.
    Lamp lamps[NIGHT_LAMPS];
    int  n = 0;
    lamps[n++] = (Lamp){ Vector3Add(camera.position, (Vector3){ 0.0f, 0.5f, 0.0f }), 10.0f, Vector3Scale((Vector3){ 1.0f, 0.85f, 0.75f }, faceLight) };
    lamps[n++] = (Lamp){ FromCar((Vector3){ 0.5f, 0.85f, 1.40f }), 1.3f, { 0.25f + redLight * 0.5f, 0.55f - redLight * 0.3f, 0.45f - redLight * 0.3f } };
    if (place == AT_PARTY) {
        lamps[n++] = (Lamp){ {   2.4f, 3.0f,  1.0f },  9.0f, { 1.6f, 1.2f, 0.7f } };      // at the front door
        lamps[n++] = (Lamp){ {  -1.5f, 3.0f,  2.0f },  8.0f, { 1.4f, 1.05f, 0.6f } };     // over the garage
        lamps[n++] = (Lamp){ {   6.0f, 2.6f, -2.5f },  9.0f, PartyColor() };
        lamps[n++] = (Lamp){ {  15.5f, 8.0f, 31.0f }, 24.0f, { 1.7f, 1.2f, 0.65f } };     // street lamps
        lamps[n++] = (Lamp){ { -14.2f, 8.0f, 51.0f }, 24.0f, { 1.7f, 1.2f, 0.65f } };
        lamps[n++] = (Lamp){ { -50.7f, 8.0f, 34.5f }, 24.0f, { 1.7f, 1.2f, 0.65f } };
    }
    if (place == AT_FOREST)
        lamps[n++] = (Lamp){ { -6.6f, 2.8f, 182.5f }, 6.5f, Vector3Scale((Vector3){ 1.5f, 1.4f, 1.2f }, lights) };      // the sign shines back
    SetLamps(lamps, n);

    Vector3 front = FromCar((Vector3){ 0.08f, 0.55f, 2.3f });
    SetHeadlights(front, Vector3Subtract(FromCar((Vector3){ 0.08f, 0.15f, 9.0f }), front), lights * 1.9f);
}

// The glow around the lamps of a car, only from the side where you can see them
void DrawCarLights(CarPose c, Camera3D camera, float power)
{
    if (power <= 0.0f) return;
    Matrix  m      = CarMatrix(c);
    Vector3 ahead  = { sinf(c.yaw), 0.0f, cosf(c.yaw) };
    Vector3 to     = Vector3Normalize(Vector3Subtract(camera.position, c.pos));
    float   facing = Vector3DotProduct(ahead, to);
    for (int side = -1; side <= 1; side += 2) {
        Vector3 head = Vector3Transform((Vector3){ 0.08f + side * 0.62f, 0.47f, 2.90f }, m);
        Vector3 tail = Vector3Transform((Vector3){ 0.08f + side * 0.68f, 0.55f, -2.35f }, m);
        if (facing > 0.1f)  DrawGlow(camera, head, 1.7f * c.size * (0.4f + facing), Fade((Color){ 255, 240, 200, 255 }, 0.9f * power));
        if (facing < -0.1f) DrawGlow(camera, tail, 0.9f * c.size, Fade((Color){ 255, 40, 25, 255 }, 0.85f * power));
    }
}

void DrawStage(Place place, Camera3D camera, float faceLight)
{
    stageTime += GetFrameTime();
    LightStage(place, camera, faceLight);

    DrawNightModel(place == AT_PARTY ? street : forest);
    if (place == AT_PARTY) DrawNightModel(houseDoor);
    DrawCarPose(car, nightShader);
    DrawPerson(&lumina, luminaPlace, nightShader);
    if (friendHere) DrawPerson(&friend, friendPlace, nightShader);
    DrawCarGlass(car, nightShader);

    DrawCarLights(car, camera, lights);
    if (redLight > 0.0f) DrawGlow(camera, FromCar((Vector3){ 0.385f, 0.60f, 1.55f }), 0.10f, (Color){ 255, 50, 20, 255 });
    if (place == AT_PARTY) {
        DrawGlow(camera, (Vector3){  15.5f, 8.1f, 31.8f }, 3.0f, (Color){ 255, 200, 120, 160 });
        DrawGlow(camera, (Vector3){ -14.2f, 8.1f, 50.9f }, 3.0f, (Color){ 255, 200, 120, 160 });
    }
}

void DrawStageTown(Camera3D camera)
{
    DrawPerson(&lumina, luminaPlace, fogShader);
    DrawCarLights(herCar, camera, lights);
}