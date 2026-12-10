#pragma once
#include <raylib.h>

// Call every frame: sends your camera position and look direction, receives everyone else's
void UpdateMultiplayer(Camera3D cam, float dt);

// Draws the other players. Call inside BeginMode3D, for example from DrawWorld
void DrawRemotePlayers(void);