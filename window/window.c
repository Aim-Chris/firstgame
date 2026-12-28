#include <raylib.h>
#include "window.h"

// Switches between fullscreen and the 1920 x 1080 window
void ToggleFullscreenMode()
{
    if (!IsWindowFullscreen()) {
        int monitor = GetCurrentMonitor();
        SetWindowSize(GetMonitorWidth(monitor), GetMonitorHeight(monitor));
        ToggleFullscreen();
    } else {
        ToggleFullscreen();
        SetWindowSize(1920, 1080);
    }
}

void UpdateFullscreen()
{
    if (IsKeyPressed(KEY_F11)) ToggleFullscreenMode();
}