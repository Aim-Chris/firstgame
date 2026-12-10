#include <string.h>
#include <stdio.h>
#include <net/net.h>

#ifdef _WIN32
    #include <winsock2.h>
    #include <ws2tcpip.h>
    typedef SOCKET sock_t;
    #define NET_BAD_SOCKET INVALID_SOCKET
    #define CLOSE_SOCKET closesocket
#else
    #include <sys/socket.h>
    #include <netinet/in.h>
    #include <arpa/inet.h>
    #include <fcntl.h>
    #include <unistd.h>
    typedef int sock_t;
    #define NET_BAD_SOCKET (-1)
    #define CLOSE_SOCKET close
#endif

#define SEND_INTERVAL   (1.0f / 30.0f)   // state packets per second
#define HELLO_INTERVAL  0.5f             // how often a client knocks until the host answers
#define TIMEOUT         3.0f             // seconds of silence before someone is dropped

enum { PKT_HELLO = 1, PKT_WELCOME = 2, PKT_STATE = 3 };
enum { ROLE_NONE, ROLE_HOST, ROLE_CLIENT };

typedef struct {
    unsigned char type;
    unsigned char id;
    unsigned char pad[2];
    float x, y, z, yaw, pitch;
} Packet;

typedef struct {
    bool               used;
    struct sockaddr_in addr;
} Peer;

static int                role = ROLE_NONE;
static sock_t             sock = NET_BAD_SOCKET;
static struct sockaddr_in hostAddr;            // client only: where the host is
static int                myId = -1;
static float              now;                 // seconds since NetHost or NetJoin
static float              sendTimer, helloTimer;

static NetPlayer players[NET_MAX_PLAYERS];
static float     lastSeen[NET_MAX_PLAYERS];
static Peer      peers[NET_MAX_PLAYERS];       // host only, index = player id

// ---------- Socket setup ----------

static bool StartSockets(void)
{
#ifdef _WIN32
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) return false;
#endif
    sock = socket(AF_INET, SOCK_DGRAM, 0);
    if (sock == NET_BAD_SOCKET) return false;

#ifdef _WIN32
    u_long nonBlocking = 1;
    ioctlsocket(sock, FIONBIO, &nonBlocking);
#else
    fcntl(sock, F_SETFL, fcntl(sock, F_GETFL, 0) | O_NONBLOCK);
#endif
    return true;
}

static void ResetState(void)
{
    memset(players, 0, sizeof players);
    memset(lastSeen, 0, sizeof lastSeen);
    memset(peers, 0, sizeof peers);
    myId = -1;
    now = sendTimer = helloTimer = 0.0f;
}

bool NetHost(int port)
{
    NetShutdown();
    ResetState();
    if (!StartSockets()) return false;

    struct sockaddr_in addr;
    memset(&addr, 0, sizeof addr);
    addr.sin_family      = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    addr.sin_port        = htons((unsigned short)port);

    if (bind(sock, (struct sockaddr *)&addr, sizeof addr) != 0) {
        NetShutdown();
        return false;
    }

    role = ROLE_HOST;
    myId = 0;
    return true;
}

bool NetJoin(const char *ip, int port)
{
    NetShutdown();
    ResetState();

    memset(&hostAddr, 0, sizeof hostAddr);
    hostAddr.sin_family = AF_INET;
    hostAddr.sin_port   = htons((unsigned short)port);
    if (inet_pton(AF_INET, ip, &hostAddr.sin_addr) != 1) return false;   // not a valid IP

    if (!StartSockets()) return false;

    role = ROLE_CLIENT;
    return true;
}

bool NetActive(void) { return role != ROLE_NONE; }
int  NetMyId(void)   { return myId; }
const NetPlayer *NetPlayers(void) { return players; }

void NetShutdown(void)
{
    if (sock != NET_BAD_SOCKET) {
        CLOSE_SOCKET(sock);
        sock = NET_BAD_SOCKET;
#ifdef _WIN32
        WSACleanup();
#endif
    }
    role = ROLE_NONE;
    ResetState();
}

// ---------- Sending ----------

static void SendPacket(const Packet *p, const struct sockaddr_in *to)
{
    sendto(sock, (const char *)p, sizeof *p, 0, (const struct sockaddr *)to, sizeof *to);
}

static Packet MakeState(int id, const NetPlayer *s)
{
    Packet p;
    memset(&p, 0, sizeof p);
    p.type = PKT_STATE;
    p.id   = (unsigned char)id;
    p.x = s->x; p.y = s->y; p.z = s->z; p.yaw = s->yaw; p.pitch = s->pitch;
    return p;
}

// ---------- Receiving ----------

static void StoreState(const Packet *p)
{
    if (p->id >= NET_MAX_PLAYERS || p->id == myId) return;

    NetPlayer *s = &players[p->id];
    s->active = true;
    s->x = p->x; s->y = p->y; s->z = p->z; s->yaw = p->yaw; s->pitch = p->pitch;
    lastSeen[p->id] = now;
}

static int FindPeer(const struct sockaddr_in *from)
{
    for (int i = 1; i < NET_MAX_PLAYERS; i++)
        if (peers[i].used && peers[i].addr.sin_addr.s_addr == from->sin_addr.s_addr
                          && peers[i].addr.sin_port == from->sin_port)
            return i;
    return -1;
}

static int AddPeer(const struct sockaddr_in *from)
{
    for (int i = 1; i < NET_MAX_PLAYERS; i++)
        if (!peers[i].used) {
            peers[i].used = true;
            peers[i].addr = *from;
            lastSeen[i]   = now;
            return i;
        }
    return -1;   // game is full
}

static void HostHandle(const Packet *p, const struct sockaddr_in *from)
{
    int id = FindPeer(from);

    if (p->type == PKT_HELLO) {
        if (id < 0) id = AddPeer(from);
        if (id < 0) return;

        Packet w;
        memset(&w, 0, sizeof w);
        w.type = PKT_WELCOME;
        w.id   = (unsigned char)id;
        SendPacket(&w, from);
    } else if (p->type == PKT_STATE && id > 0) {
        Packet fixed = *p;
        fixed.id = (unsigned char)id;   // trust the address, not the id the client claims
        StoreState(&fixed);
    }
}

static void ClientHandle(const Packet *p)
{
    if (p->type == PKT_WELCOME) myId = p->id;
    else if (p->type == PKT_STATE && myId >= 0) StoreState(p);
}

static void ReceiveAll(void)
{
    Packet p;
    struct sockaddr_in from;

    for (;;) {
#ifdef _WIN32
        int len = sizeof from;
#else
        socklen_t len = sizeof from;
#endif
        int n = recvfrom(sock, (char *)&p, sizeof p, 0, (struct sockaddr *)&from, &len);
        if (n != (int)sizeof p) return;   // nothing left (or a broken packet)

        if (role == ROLE_HOST) HostHandle(&p, &from);
        else                   ClientHandle(&p);
    }
}

// ---------- Per-frame update ----------

static void DropSilentPlayers(void)
{
    for (int i = 0; i < NET_MAX_PLAYERS; i++) {
        if (i == myId || !players[i].active) continue;
        if (now - lastSeen[i] > TIMEOUT) {
            players[i].active = false;
            peers[i].used = false;
        }
    }
}

static void HostSend(const NetPlayer *self)
{
    for (int to = 1; to < NET_MAX_PLAYERS; to++) {
        if (!peers[to].used) continue;

        Packet mine = MakeState(0, self);
        SendPacket(&mine, &peers[to].addr);

        for (int i = 1; i < NET_MAX_PLAYERS; i++) {
            if (i == to || !players[i].active) continue;
            Packet p = MakeState(i, &players[i]);
            SendPacket(&p, &peers[to].addr);
        }
    }
}

static void ClientSend(const NetPlayer *self, float dt)
{
    if (myId < 0) {   // not welcomed yet: keep knocking
        helloTimer -= dt;
        if (helloTimer <= 0.0f) {
            Packet h;
            memset(&h, 0, sizeof h);
            h.type = PKT_HELLO;
            SendPacket(&h, &hostAddr);
            helloTimer = HELLO_INTERVAL;
        }
        return;
    }

    Packet p = MakeState(myId, self);
    SendPacket(&p, &hostAddr);
}

void NetUpdate(float x, float y, float z, float yaw, float pitch, float dt)
{
    if (role == ROLE_NONE) return;

    now += dt;
    ReceiveAll();
    DropSilentPlayers();

    NetPlayer self = { true, x, y, z, yaw, pitch };

    sendTimer -= dt;
    if (sendTimer > 0.0f) return;
    sendTimer = SEND_INTERVAL;

    if (role == ROLE_HOST) HostSend(&self);
    else                   ClientSend(&self, SEND_INTERVAL);
}