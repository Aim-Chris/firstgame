#pragma once
#include "player/player.h"

void DrawWorld(void);
void DrawFrame(Player *p);
void InitWorld(void);
void UnloadWorld();
void InitFog(Color color);
void ApplyFog(Model *model);
void UpdateFog(Vector3 cameraPos);
void UnloadFog(void);
void InitSnow(void);
void UpdateSnow(Vector3 center, float dt);
void DrawSnow(Camera3D camera);
void UnloadSnow(void);