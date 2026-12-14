#pragma once
#include "player/player.h"

#define ROAD_SIZE 30.0f

void DrawWorld();
void DrawFrame(Player *p);
void InitWorld();
void UnloadWorld();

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

bool BuildingBlocks(float x, float z, float radius);
bool  CarBlocks(float x, float z, float feetY, float radius);

void DrawBuildingBox(void);
void DrawCarBox(void);
float CarTopAt(float x, float z, float radius);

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

void InitRoadsideSet();
void DrawRoadsideSet();
void UnloadRoadsideSet();