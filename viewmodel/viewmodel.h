#pragma once
#include <raylib.h>

// Her own arms, holding the gun in front of the camera
bool InitViewmodel(const char *gunPath);
bool ViewmodelReady();
void ViewmodelEquip();            // brings the gun up
void UpdateViewmodel(float dt);   // left click = fire, R = reload
bool ViewmodelFired();            // true once after each shot
void ResetAmmo();                 // a full clip, for a new game
int  ClipAmmo();                  // how many bullets are in the gun
void DrawAmmo();                  // 2D, the bullet counter
void DrawViewmodel();             // call inside BeginMode3D with the fixed gun camera
void UnloadViewmodel();