#include <raylib.h>
#include <math.h>
#include <net/net.h>
#include <net/remote.h>

#define EYE_HEIGHT   1.7f    // camera height above the feet, change to match your player
#define BODY_RADIUS  0.35f

static const Color PLAYER_COLORS[NET_MAX_PLAYERS] = {
    { 200, 60, 60, 255 }, { 60, 120, 210, 255 }, { 70, 170, 90, 255 }, { 210, 170, 50, 255 }
};

// Turns the camera into the position and angles that get sent over the network
void UpdateMultiplayer(Camera3D cam, float dt)
{
    if (!NetActive()) return;

    float fx = cam.target.x - cam.position.x;
    float fy = cam.target.y - cam.position.y;
    float fz = cam.target.z - cam.position.z;
    float len = sqrtf(fx * fx + fy * fy + fz * fz);
    if (len < 0.0001f) len = 1.0f;

    float yaw   = atan2f(fx, fz) * RAD2DEG;
    float pitch = asinf(fy / len) * RAD2DEG;

    NetUpdate(cam.position.x, cam.position.y, cam.position.z, yaw, pitch, dt);
}

static void DrawOnePlayer(int id, const NetPlayer *p)
{
    Color c = PLAYER_COLORS[id % NET_MAX_PLAYERS];

    Vector3 feet = { p->x, p->y - EYE_HEIGHT, p->z };
    Vector3 head = { p->x, p->y, p->z };

    DrawCapsule((Vector3){ feet.x, feet.y + BODY_RADIUS, feet.z },
                (Vector3){ head.x, head.y - BODY_RADIUS, head.z }, BODY_RADIUS, 12, 6, c);
    DrawSphere(head, BODY_RADIUS * 0.8f, c);

    // A line from the head showing where they are looking
    float yaw = p->yaw * DEG2RAD, pitch = p->pitch * DEG2RAD;
    Vector3 look = { head.x + sinf(yaw) * cosf(pitch) * 0.9f,
                     head.y + sinf(pitch) * 0.9f,
                     head.z + cosf(yaw) * cosf(pitch) * 0.9f };
    DrawLine3D(head, look, WHITE);
}

void DrawRemotePlayers(void)
{
    if (!NetActive()) return;

    const NetPlayer *players = NetPlayers();
    for (int i = 0; i < NET_MAX_PLAYERS; i++)
        if (players[i].active) DrawOnePlayer(i, &players[i]);
}