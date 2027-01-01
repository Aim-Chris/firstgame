#include <raylib.h>
#include <raymath.h>
#include <cutscene/actors.h>
#include <cutscene/night.h>

#define STEP_SIZE   0.34f     // how far a foot goes to the front, in the size of the model
#define STEP_UP     0.13f
#define ANKLE       0.115f    // height of the ankles when the feet are flat
#define HIPS        1.235f    // height of the hips when she stands

static const Vector3 SEAT = { 0.50f, -0.33f, 0.52f };     // her feet would be here if she stood in the seat
static const Vector3 WHEEL = { 0.5755f, 0.7189f, 1.1587f };
#define WHEEL_SIZE 0.175f

// ---------- Poses ----------

// A soft curve from a to b that leaves and arrives with the given speeds
float Hermite(float a, float speedA, float b, float speedB, float t)
{
    float t2 = t * t, t3 = t2 * t;
    return (2 * t3 - 3 * t2 + 1) * a + (t3 - 2 * t2 + t) * speedA + (3 * t2 - 2 * t3) * b + (t3 - t2) * speedB;
}


Pose StandPose(float time)
{
    float breath = sinf(time * 1.7f) * 0.006f, shift = sinf(time * 0.6f) * 0.015f;
    return (Pose){
        .hips  = { shift, HIPS - 0.01f + breath, 0.0f },
        .hand  = { {  0.31f, 1.17f + breath, 0.07f }, { -0.31f, 1.17f + breath, 0.07f } },
        .elbow = { {  0.4f, 0.0f, -1.0f }, { -0.4f, 0.0f, -1.0f } },
        .foot  = { {  0.13f, ANKLE, 0.03f }, { -0.13f, ANKLE, -0.03f } },
        .knee  = { {  0.1f, 0.0f, 1.0f }, { -0.1f, 0.0f, 1.0f } },
        .headTurn = sinf(time * 0.8f) * 0.04f,
    };
}

Pose TalkPose(float time, float loud)
{
    Pose p = StandPose(time);
    float beat = sinf(time * 2.6f) * 0.5f + 0.5f;
    p.hand[1]   = Vector3Lerp(p.hand[1], (Vector3){ -0.24f, 1.36f, 0.34f }, 0.55f + 0.35f * beat);
    p.hand[0]   = Vector3Lerp(p.hand[0], (Vector3){  0.24f, 1.30f, 0.30f }, 0.25f + 0.20f * sinf(time * 1.9f));
    p.headDown  = 0.02f + sinf(time * 3.1f) * 0.03f + loud * 0.05f;
    p.headTurn += sinf(time * 1.3f) * 0.06f;
    p.tilt      = sinf(time * 1.1f) * 0.03f;
    return p;
}

// The elbow stays where it is, and the hand goes from side to side
Pose WavePose(Pose p, float time)
{
    float wave = sinf(time * 8.0f);
    Vector3 by = { 0.0f, 0.0f, 0.0f };
    Vector3 hand  = { -0.45f + wave * 0.10f, 2.02f - fabsf(wave) * 0.02f, 0.20f };
    Vector3 elbow = { -1.0f, -0.9f, 0.1f };

    // The arm follows her upper body when she turns
    Pose turned = MovePose((Pose){ .hand = { hand, hand }, .elbow = { elbow, elbow } }, by, p.turn);
    p.hand[1]  = turned.hand[1];
    p.elbow[1] = turned.elbow[1];
    p.tilt    += 0.02f * wave;
    return p;
}

// ---------- Getting in the car ----------

// Everything in a pose is a float, so a pose can be mixed number by number
#define POSE_NUMBERS ((int)(sizeof(Pose) / sizeof(float)))

#define KEY_COUNT    10
#define GROUND_HERE  0.234f      // the ground next to the car, in the space of the seat

static const float KEY_TIMES[KEY_COUNT] = { 0.0f, 0.45f, 1.15f, 1.65f, 2.05f, 2.45f, 3.05f, 3.45f, 3.90f, 4.55f };
#define DOOR_OPENS   0.50f
#define DOOR_IS_OPEN 1.20f
#define DOOR_CLOSES  4.05f
#define DOOR_SHUT    4.62f

Vector3 TurnPoint(Vector3 v, float angle)
{
    return Vector3RotateByAxisAngle(v, (Vector3){ 0, 1, 0 }, angle);
}

Pose MovePose(Pose p, Vector3 by, float face)
{
    p.face += face;
    p.hips  = Vector3Add(TurnPoint(p.hips, face), by);
    for (int i = 0; i < 2; i++) {
        p.hand[i]  = Vector3Add(TurnPoint(p.hand[i], face), by);
        p.foot[i]  = Vector3Add(TurnPoint(p.foot[i], face), by);
        p.elbow[i] = TurnPoint(p.elbow[i], face);
        p.knee[i]  = TurnPoint(p.knee[i], face);
        p.footTurn[i] += face;
    }
    return p;
}

float GetInDoor(float time)
{
    float open  = Clamp((time - DOOR_OPENS) / (DOOR_IS_OPEN - DOOR_OPENS), 0.0f, 1.0f);
    float close = Clamp((time - DOOR_CLOSES) / (DOOR_SHUT - DOOR_CLOSES), 0.0f, 1.0f);
    return open * open * (3.0f - 2.0f * open) - close * close;      // it falls shut faster and faster
}

// A point of the door, seen from her when she sits in the car
Vector3 DoorFromSeat(CarPose car, Vector3 point)
{
    return Vector3Scale(Vector3Subtract(DoorPoint(car, point), SEAT), 1.0f / PERSON_SIZE);
}

// The steps, one after the other. All of them in the space of the seat.
void GetInKeys(Pose *k, CarPose car)
{
    Vector3 handle = DoorFromSeat(car, (Vector3){ 1.05f, 0.68f, 0.32f });     // outside
    Vector3 sill   = DoorFromSeat(car, (Vector3){ 1.00f, 0.92f, 0.45f });     // on top of the door, under the window
    Vector3 pull   = DoorFromSeat(car, (Vector3){ 0.92f, 0.66f, 0.72f });     // inside
    Pose drive = DrivePose(0.0f, 0.0f);
    float ankle = GROUND_HERE + ANKLE;

    // Next to the door, looking at the car
    k[0] = MovePose(StandPose(0.0f), (Vector3){ 1.28f, GROUND_HERE, -0.52f }, -PI / 2);

    // Takes the handle
    k[1] = k[0];
    k[1].hand[0] = handle;
    k[1].lean = 0.12f;
    k[1].headDown = 0.25f;
    k[1].headTurn = 0.25f;

    // Pulls the door open and makes room for it
    k[2] = MovePose(StandPose(0.0f), (Vector3){ 1.26f, GROUND_HERE, -0.66f }, -1.25f);
    k[2].hand[0] = handle;
    k[2].headDown = 0.20f;
    k[2].turn = 0.20f;

    // Steps into the opening, one hand on the door
    k[3] = MovePose(StandPose(0.0f), (Vector3){ 0.98f, GROUND_HERE, -0.10f }, -0.55f);
    k[3].hand[0] = sill;
    k[3].lean = 0.10f;
    k[3].headDown = 0.25f;

    // The right leg goes up and over
    k[4] = k[3];
    k[4].face = -0.30f;
    k[4].hips = (Vector3){ 0.86f, 1.42f, -0.06f };
    k[4].foot[0] = (Vector3){ 0.92f, ankle, 0.02f };
    k[4].foot[1] = (Vector3){ 0.50f, 0.90f, 0.42f };
    k[4].footTurn[1] = -0.20f;
    k[4].knee[1] = (Vector3){ -0.1f, 0.4f, 1.0f };
    k[4].hand[1] = (Vector3){ 0.44f, 1.66f, 0.45f };
    k[4].elbow[1] = (Vector3){ -0.6f, -1.0f, 0.0f };
    k[4].lean = 0.28f;
    k[4].tilt = 0.14f;

    // Right foot in the car, head down, on the way to the seat
    k[5] = k[4];
    k[5].face = -0.10f;
    k[5].hips = (Vector3){ 0.50f, 1.24f, -0.04f };
    k[5].foot[1] = (Vector3){ 0.02f, 0.60f, 0.78f };
    k[5].knee[1] = (Vector3){ -0.2f, 1.0f, 0.4f };
    k[5].hand[1] = drive.hand[1];
    k[5].elbow[1] = drive.elbow[1];
    k[5].lean = 0.36f;
    k[5].tilt = 0.30f;
    k[5].headDown = 0.35f;

    // Sits. The left leg is still outside
    k[6] = k[5];
    k[6].face = 0.28f;
    k[6].hips = (Vector3){ 0.06f, 1.09f, -0.02f };
    k[6].foot[0] = (Vector3){ 0.80f, ankle, 0.42f };
    k[6].foot[1] = drive.foot[1];
    k[6].footTurn[0] = 0.20f;
    k[6].footTurn[1] = 0.0f;
    k[6].knee[0] = (Vector3){ 0.1f, 1.0f, 0.5f };
    k[6].lean = 0.16f;
    k[6].tilt = 0.06f;
    k[6].headDown = 0.20f;

    // Pulls the left leg in
    k[7] = k[6];
    k[7].face = 0.14f;
    k[7].foot[0] = (Vector3){ 0.56f, 0.92f, 0.66f };
    k[7].lean = 0.0f;
    k[7].hand[0] = (Vector3){ 0.44f, 1.42f, 0.44f };
    k[7].elbow[0] = (Vector3){ 0.6f, -1.0f, -0.4f };

    // Reaches out for the door
    k[8] = drive;
    k[8].face = 0.06f;
    k[8].lean = 0.06f;
    k[8].tilt = -0.26f;
    k[8].turn = 0.18f;
    k[8].headTurn = 0.45f;
    k[8].hand[0] = pull;
    k[8].elbow[0] = (Vector3){ 0.5f, -1.0f, -0.3f };

    // and pulls it shut
    k[9] = k[8];
    k[9].lean = -0.08f;
    k[9].tilt = -0.06f;
    k[9].turn = 0.06f;
}

// Goes softly through the steps, and never past one of them, so the feet stay where they stand
Pose GetInPose(float time, CarPose car)
{
    Pose keys[KEY_COUNT + 1];
    float times[KEY_COUNT + 1];
    GetInKeys(keys, car);
    keys[KEY_COUNT] = DrivePose(time, 0.0f);
    for (int i = 0; i < KEY_COUNT; i++) times[i] = KEY_TIMES[i];
    times[KEY_COUNT] = GET_IN_TIME;

    int last = KEY_COUNT, i = 0;
    time = Clamp(time, 0.0f, times[last]);
    while (i < last - 1 && time > times[i + 1]) i++;
    float h = times[i + 1] - times[i], t = (time - times[i]) / h;

    Pose result;
    float *out = (float *)&result;
    for (int n = 0; n < POSE_NUMBERS; n++) {
        #define KEY(a) (((const float *)&keys[a])[n])
        float slope  = (KEY(i + 1) - KEY(i)) / h;
        float before = i > 0        ? (KEY(i) - KEY(i - 1)) / (times[i] - times[i - 1])             : 0.0f;
        float after  = i < last - 1 ? (KEY(i + 2) - KEY(i + 1)) / (times[i + 2] - times[i + 1])     : 0.0f;
        float speedA = slope * before > 0.0f ? 2.0f * slope * before / (slope + before) : 0.0f;
        float speedB = slope * after  > 0.0f ? 2.0f * slope * after  / (slope + after)  : 0.0f;
        out[n] = Hermite(KEY(i), speedA * h, KEY(i + 1), speedB * h, t);
        #undef KEY
    }
    return result;
}

Pose WalkPose(float distance)
{
    Pose p = StandPose(0.0f);
    float phase = distance / PERSON_SIZE / STEP_SIZE * PI / 2.0f;
    for (int i = 0; i < 2; i++) {
        float cycle = phase + i * PI;
        p.foot[i].x *= 0.6f;
        p.foot[i].y += fmaxf(0.0f, cosf(cycle)) * STEP_UP;
        p.foot[i].z  = sinf(cycle) * STEP_SIZE;
        p.hand[i].z += -sinf(cycle) * 0.16f;
    }
    p.hips.y += -0.045f + 0.02f * fabsf(cosf(phase));
    p.hips.x  = -cosf(phase) * 0.025f;
    p.lean    = 0.04f;
    p.turn    = sinf(phase) * 0.06f;
    return p;
}

// A point of the car, seen from her when she sits in it
Vector3 FromSeat(Vector3 carPoint)
{
    return Vector3Scale(Vector3Subtract(carPoint, SEAT), 1.0f / PERSON_SIZE);
}

Pose DrivePose(float time, float steer)
{
    Pose p = { 0 };
    float bump = sinf(time * 7.3f) * 0.004f + sinf(time * 11.9f) * 0.003f;
    p.hips = (Vector3){ 0.0f, 1.09f + bump, 0.0f };
    p.lean = -0.16f;
    p.headDown = 0.10f;

    Vector3 up = { 0.0f, 0.862f, 0.507f };     // along the steering wheel
    for (int i = 0; i < 2; i++) {
        float side  = i == 0 ? 1.0f : -1.0f;
        float angle = (i == 0 ? 0.35f : PI - 0.35f) + steer;
        Vector3 rim = { WHEEL.x + cosf(angle) * WHEEL_SIZE, WHEEL.y, WHEEL.z };
        rim = Vector3Add(rim, Vector3Scale(up, sinf(angle) * WHEEL_SIZE));
        p.hand[i]  = Vector3Add(FromSeat(rim), (Vector3){ 0.0f, 0.03f, -0.10f });
        p.elbow[i] = (Vector3){ side * 0.8f, -1.0f, -0.2f };
        p.foot[i]  = (Vector3){ side * 0.13f, 0.60f, 0.98f };
        p.knee[i]  = (Vector3){ side * 0.25f, 1.0f, 0.3f };
    }
    return p;
}

Pose MixPose(Pose a, Pose b, float t)
{
    Pose p;
    for (int n = 0; n < POSE_NUMBERS; n++) ((float *)&p)[n] = Lerp(((float *)&a)[n], ((float *)&b)[n], t);
    return p;
}

// ---------- Places ----------

Matrix PersonMatrix(Vector3 feet, float yaw, float size)
{
    Matrix m = MatrixMultiply(MatrixScale(size, size, size), MatrixRotateY(yaw));
    return MatrixMultiply(m, MatrixTranslate(feet.x, feet.y, feet.z));
}

Matrix SeatMatrix(CarPose car)
{
    return MatrixMultiply(PersonMatrix(SEAT, 0.0f, PERSON_SIZE), CarMatrix(car));
}

Matrix MixMatrix(Matrix a, Matrix b, float t)
{
    Vector3 posA, posB, sizeA, sizeB;
    Quaternion turnA, turnB;
    MatrixDecompose(a, &posA, &turnA, &sizeA);
    MatrixDecompose(b, &posB, &turnB, &sizeB);
    Vector3 pos = Vector3Lerp(posA, posB, t);
    float  size = Lerp(sizeA.x, sizeB.x, t);
    Matrix m = MatrixMultiply(MatrixScale(size, size, size), QuaternionToMatrix(QuaternionSlerp(turnA, turnB, t)));
    return MatrixMultiply(m, MatrixTranslate(pos.x, pos.y, pos.z));
}

// ---------- The skeleton ----------

void SetTorso(Rig *r, Pose p)
{
    Vector3 xAxis = { 1, 0, 0 }, yAxis = { 0, 1, 0 }, zAxis = { 0, 0, 1 };
    int hips = RigBone(r, "Hips"), spine = RigBone(r, "Spine"), head = RigBone(r, "Head");

    Quaternion face = QuaternionFromAxisAngle(yAxis, p.face);
    SetJoint(r, hips, (Joint){ QuaternionMultiply(face, QuaternionFromAxisAngle(xAxis, p.lean * 0.5f)), BindPos(r, hips), p.hips });

    Quaternion back = QuaternionMultiply(QuaternionFromAxisAngle(yAxis, p.turn), QuaternionFromAxisAngle(xAxis, p.lean));
    back = QuaternionMultiply(face, QuaternionMultiply(QuaternionFromAxisAngle(zAxis, p.tilt), back));
    SetJoint(r, spine, (Joint){ back, BindPos(r, spine), Moved(r->joints[hips], BindPos(r, spine)) });

    // The head looks straight ahead, no matter how she leans
    Quaternion look = QuaternionMultiply(QuaternionFromAxisAngle(yAxis, p.turn + p.headTurn), QuaternionFromAxisAngle(xAxis, p.headDown));
    look = QuaternionMultiply(face, QuaternionMultiply(QuaternionFromAxisAngle(zAxis, p.tilt), look));
    SetJoint(r, head, (Joint){ look, BindPos(r, head), Moved(r->joints[spine], BindPos(r, head)) });
}

void SetLimbs(Rig *r, Pose p, int i)
{
    int side  = i == 0 ? 1 : -1;
    int thigh = SideBone(r, side, "UpLeg"), leg = SideBone(r, side, "Leg"), foot = SideBone(r, side, "Foot");
    Vector3 hip = Moved(r->joints[RigBone(r, "Hips")], BindPos(r, thigh));
    PlaceLimb(r, thigh, leg, foot, hip, p.foot[i], p.knee[i], QuaternionFromAxisAngle((Vector3){ 0, 1, 0 }, p.footTurn[i]));

    int arm = SideBone(r, side, "Arm"), forearm = SideBone(r, side, "ForeArm"), hand = SideBone(r, side, "Hand");
    Vector3 shoulder = Moved(r->joints[RigBone(r, "Spine")], BindPos(r, arm));
    PlaceLimb(r, arm, forearm, hand, shoulder, p.hand[i], p.elbow[i], QuaternionIdentity());
    Quaternion wrist = QuaternionFromAxisAngle((Vector3){ 0, 1, 0 }, -side * p.handsIn);
    SetJoint(r, hand, (Joint){ QuaternionMultiply(wrist, r->joints[forearm].turn), BindPos(r, hand), r->joints[hand].to });
}

void SetPose(Rig *r, Pose p)
{
    if (!r->joints) return;
    SetTorso(r, p);
    for (int i = 0; i < 2; i++) SetLimbs(r, p, i);
    ApplyRig(r);
}

void DrawPerson(Rig *r, Matrix place, Shader shader)
{
    SetRound(true);
    for (int i = 0; i < r->model.meshCount; i++) {
        Material material = r->model.materials[r->model.meshMaterial[i]];
        material.shader = shader;
        DrawMesh(r->model.meshes[i], material, place);
    }
    SetRound(false);
}