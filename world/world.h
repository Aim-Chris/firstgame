#pragma once
#include "player/player.h"

#define ROAD_SIZE 30.0f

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
void InitBuilding(void);
void DrawBuilding(void);
void UnloadBuilding(void);
void InitRoad(void);
void DrawRoadPieces(void);
void UnloadRoad(void);
void InitCar(void);
void DrawCars(void);
void UnloadCar(void);