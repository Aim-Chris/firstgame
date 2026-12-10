#pragma once
#include <stdbool.h>

// LAN multiplayer over UDP. This file does not include raylib on purpose:
// Winsock and raylib have clashing names, so they stay in separate .c files.

#define NET_MAX_PLAYERS 4
#define NET_DEFAULT_PORT 7777

typedef struct {
    bool  active;
    float x, y, z;       // position
    float yaw, pitch;    // where they look, in degrees
} NetPlayer;

bool NetHost(int port);                           // start a game others can join
bool NetJoin(const char *ip, int port);           // join a host, for example "192.168.1.20"
void NetUpdate(float x, float y, float z,         // call every frame with your own state:
               float yaw, float pitch, float dt); // receives, then sends a few times a second
const NetPlayer *NetPlayers(void);                // NET_MAX_PLAYERS entries. Your own slot is never active
int  NetMyId(void);                               // 0 for the host, 1 to 3 for clients, -1 if not connected yet
bool NetActive(void);
void NetShutdown(void);