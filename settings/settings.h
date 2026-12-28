#pragma once
#include <raylib.h>

#define FOV_DEFAULT  60.0f    // same as the camera in InitPlayer
#define FOV_MIN      50.0f
#define FOV_MAX     110.0f
#define SENS_DEFAULT  1.0f    // a multiplier: 1.0 is the normal mouse speed
#define SENS_MIN      0.25f
#define SENS_MAX      3.0f

typedef struct {
    float fov;           // degrees
    float sensitivity;   // multiplier for the mouse speed
    float volume;        // 0 to 1, the master volume
    bool  fullscreen;
} Settings;

extern Settings settings;

void LoadSettings();    // reads settings.txt, or the defaults if there is none
void SaveSettings();    // writes settings.txt
void ApplyVolume();     // sets the master volume from settings.volume
void ApplySettings();   // volume and fullscreen, call once at startup (after InitAudioDevice)