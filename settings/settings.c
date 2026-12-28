#include <raylib.h>
#include <raymath.h>
#include <stdio.h>
#include <string.h>
#include <settings/settings.h>
#include <window/window.h>

#define SETTINGS_FILE "settings.txt"   // saved next to game.exe

Settings settings = { FOV_DEFAULT, SENS_DEFAULT, 1.0f, false };

// Finds "key=" in the file text and reads the number after it
float ReadValue(const char *text, const char *key, float fallback)
{
    const char *at = strstr(text, key);
    float value;

    if (at == NULL) return fallback;
    if (sscanf(at + strlen(key), "%f", &value) != 1) return fallback;
    return value;
}

void LoadSettings()
{
    settings = (Settings){ FOV_DEFAULT, SENS_DEFAULT, 1.0f, false };

    if (!FileExists(SETTINGS_FILE)) return;

    char *text = LoadFileText(SETTINGS_FILE);
    if (text == NULL) return;

    settings.fov         = ReadValue(text, "fov=",        settings.fov);
    settings.sensitivity = ReadValue(text, "sensitivity=", settings.sensitivity);
    settings.volume      = ReadValue(text, "volume=",     settings.volume);
    settings.fullscreen  = ReadValue(text, "fullscreen=", 0.0f) != 0.0f;
    UnloadFileText(text);

    // A hand-edited file can't break the game
    settings.fov         = Clamp(settings.fov,         FOV_MIN,  FOV_MAX);
    settings.sensitivity = Clamp(settings.sensitivity, SENS_MIN, SENS_MAX);
    settings.volume      = Clamp(settings.volume,      0.0f,     1.0f);
}

void SaveSettings()
{
    settings.fullscreen = IsWindowFullscreen();   // F11 may have changed it

    SaveFileText(SETTINGS_FILE, (char *)TextFormat("fov=%.1f\nsensitivity=%.2f\nvolume=%.2f\nfullscreen=%d\n",
                 settings.fov, settings.sensitivity, settings.volume, settings.fullscreen ? 1 : 0));
}

void ApplyVolume()
{
    SetMasterVolume(settings.volume);
}

void ApplySettings()
{
    ApplyVolume();
    if (settings.fullscreen != IsWindowFullscreen()) ToggleFullscreenMode();
}