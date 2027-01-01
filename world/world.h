#pragma once
#include "player/player.h"
#include <world/collision.h>

#define ROAD_SIZE 30.0f
#define SKY_COLOR (Color){ 150, 152, 149, 255 }   // light fog grey

void SetFog(Color color, float density, float saturation);
void ResetFog();

void DrawWorld();
void DrawFrame(Player *p, bool paused);
void InitWorld();
void UnloadWorld();

extern Shader fogShader;
void InitFog(Color color);
void ApplyFog(Model *model);
void UpdateFog(Vector3 cameraPos);
void UnloadFog();

void InitSnow();
void UpdateSnow(Vector3 center, float dt);
void DrawSnow(Camera3D camera);
void UnloadSnow();

void InitBuilding();
void DrawBuilding();
void UnloadBuilding();

void InitRoad();
void DrawRoadPieces();
void UnloadRoad();

void InitCar();
void DrawCars();
void UnloadCar();

void InitSchool();
void DrawSchool();
void UnloadSchool();

void InitGasStation();
void DrawGasStation();
void UnloadGasStation();

void InitCornerBuilding();
void DrawCornerBuilding();
void UnloadCornerBuilding();

void InitRealEstate();
void DrawRealEstate();
void UnloadRealEstate();

void InitGarageBuilding();
void DrawGarageBuilding();
void UnloadGarageBuilding();

void InitPanelApartment();
void DrawPanelApartment();
void UnloadPanelApartment();

void InitPlayground();
void DrawPlayground();
void UnloadPlayground();

void InitChurch();
void DrawChurch();
void UnloadChurch();

void InitRoadsideSet();
void DrawRoadsideSet();
void UnloadRoadsideSet();