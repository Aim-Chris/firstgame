#pragma once
#include <raylib.h>

// Animated first-person gun (loaded from a .pack made by glb_to_pack.py)
bool InitViewmodel(const char *packPath, const char *texturePath);
bool ViewmodelReady(void);
void ViewmodelEquip(void);              // plays the draw animation
void UpdateViewmodel(float dt);         // left click = fire, R = reload, F = inspect
void DrawViewmodel(void);               // call inside BeginMode3D with the fixed gun camera
void UnloadViewmodel(void);
bool ViewmodelFired();   // true once after each shot
