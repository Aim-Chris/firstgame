#include "music.h"

Music InitMusic(const char *path)
{
    InitAudioDevice();

    Music music = LoadMusicStream(path);
    if (IsMusicValid(music)) {   // use IsMusicReady() on raylib < 5.5
        music.looping = true;
        SetMusicVolume(music, MUSIC_VOLUME);
        PlayMusicStream(music);
    } else {
        TraceLog(LOG_WARNING, "Could not load music: %s", path);
    }
    return music;
}

void UpdateMusic(Music music)
{
    UpdateMusicStream(music);   // must be called every frame

    // M to pause/resume
    if (IsKeyPressed(KEY_M)) {
        if (IsMusicStreamPlaying(music)) PauseMusicStream(music);
        else                             ResumeMusicStream(music);
    }
}