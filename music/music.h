#pragma once
#include <raylib.h>

#define MUSIC_PATH   "assets/music/The Day Of Night.mp3"
#define MUSIC_VOLUME 0.1f

Music InitMusic(const char *path);
void UpdateMusic(Music music);