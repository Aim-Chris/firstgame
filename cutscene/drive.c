#include <raylib.h>
#include <raymath.h>
#include <cutscene/drive.h>

#define AXLES       1.55f     // from the middle of the car to an axle
#define TIRE_RADIUS 0.35f

#define SONG_PATH   "assets/music/car_song.mp3"
#define SONG_START  30.0f     // seconds of the song that are skipped

static Music engine, party, song;
static bool  songReady;       // it waits at SONG_START
static Sound start, stall, doorOpen, doorClose;

// ---------- Driving ----------

// The spot "distance" meters along the points. Past the ends it just goes straight on.
Vector2 PointOnRoad(const Vector2 *p, int count, float distance)
{
    int i = 0;
    float length = Vector2Distance(p[0], p[1]);
    while (distance > length && i < count - 2) {
        distance -= length;
        i++;
        length = Vector2Distance(p[i], p[i + 1]);
    }

    float t = distance / length;
    if (t < 0.0f || t > 1.0f) return Vector2Lerp(p[i], p[i + 1], t);

    Vector2 before = i > 0 ? p[i - 1] : Vector2Subtract(Vector2Scale(p[0], 2.0f), p[1]);
    Vector2 after  = i < count - 2 ? p[i + 2] : Vector2Subtract(Vector2Scale(p[i + 1], 2.0f), p[i]);
    return GetSplinePointCatmullRom(before, p[i], p[i + 1], after, t);
}

void DriveAlong(CarPose *car, const Vector2 *points, int count, float distance, float ground)
{
    // Both axles stay on the road, so the car turns like a real one
    Vector2 front = PointOnRoad(points, count, distance + AXLES);
    Vector2 back  = PointOnRoad(points, count, distance - AXLES);
    Vector2 ahead = PointOnRoad(points, count, distance + AXLES + 1.0f);
    float yaw   = atan2f(front.x - back.x, front.y - back.y);
    float steer = atan2f(ahead.x - front.x, ahead.y - front.y) - yaw;
    while (steer >  PI) steer -= 2.0f * PI;
    while (steer < -PI) steer += 2.0f * PI;

    car->pos   = (Vector3){ (front.x + back.x) / 2.0f, ground, (front.y + back.y) / 2.0f };
    car->yaw   = yaw;
    car->steer = Clamp(steer * 3.0f, -1.2f, 1.2f);
    car->roll  = fmodf(distance / (TIRE_RADIUS * car->size), 2.0f * PI);
}

// ---------- Sounds ----------

// Puts the song back to SONG_START. This takes a moment, so it's done before the song is needed.
void RewindSong()
{
    if (!IsMusicValid(song) || songReady) return;
    StopMusicStream(song);
    SeekMusicStream(song, SONG_START);
    songReady = true;
}

void LoadCarSounds()
{
    if (!IsAudioDeviceReady()) return;      // no speakers or headphones: the game just stays quiet

    engine    = LoadMusicStream("assets/sounds/car_engine.wav");
    party     = LoadMusicStream("assets/sounds/party.wav");
    song      = LoadMusicStream(SONG_PATH);
    start     = LoadSound("assets/sounds/car_start.wav");
    stall     = LoadSound("assets/sounds/car_stall.wav");
    doorOpen  = LoadSound("assets/sounds/car_door_open.wav");
    doorClose = LoadSound("assets/sounds/car_door_close.wav");
    songReady = false;
    RewindSong();
}

void UnloadCarSounds()
{
    if (IsMusicValid(engine))    UnloadMusicStream(engine);
    if (IsMusicValid(party))     UnloadMusicStream(party);
    if (IsMusicValid(song))      UnloadMusicStream(song);
    if (IsSoundValid(start))     UnloadSound(start);
    if (IsSoundValid(stall))     UnloadSound(stall);
    if (IsSoundValid(doorOpen))  UnloadSound(doorOpen);
    if (IsSoundValid(doorClose)) UnloadSound(doorClose);
    engine = party = song = (Music){ 0 };
    start = stall = doorOpen = doorClose = (Sound){ 0 };
}

void SetLoop(Music music, float volume)
{
    if (!IsMusicValid(music)) return;
    SetMusicVolume(music, volume);
    if (volume > 0.0f && !IsMusicStreamPlaying(music)) PlayMusicStream(music);
    if (volume <= 0.0f && IsMusicStreamPlaying(music)) StopMusicStream(music);
}

void SetEngine(float volume, float pitch)
{
    SetLoop(engine, volume);
    if (IsMusicValid(engine)) SetMusicPitch(engine, pitch);
}

void SetParty(float volume)
{
    SetLoop(party, volume);
}

void SetRadio(float volume)
{
    if (!IsMusicValid(song)) return;
    SetMusicVolume(song, volume);
    if (volume > 0.0f && songReady) {
        songReady = false;
        PlayMusicStream(song);
    }
    if (volume <= 0.0f && IsMusicStreamPlaying(song)) PauseMusicStream(song);
}

// Everything quiet, for when the cutscene ends or gets skipped
void StopCarSounds()
{
    SetEngine(0.0f, 1.0f);
    SetParty(0.0f);
    RewindSong();
    StopSound(start);
    StopSound(stall);
    StopSound(doorOpen);
    StopSound(doorClose);
}

void UpdateCarSounds()
{
    if (IsMusicValid(engine)) UpdateMusicStream(engine);
    if (IsMusicValid(party))  UpdateMusicStream(party);
    if (IsMusicValid(song))   UpdateMusicStream(song);
}

void PlayCarStart() { PlaySound(start); }
void PlayCarStall() { PlaySound(stall); }

void PlayCarDoor(bool open)
{
    PlaySound(open ? doorOpen : doorClose);
}