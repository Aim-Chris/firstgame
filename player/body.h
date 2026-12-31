#pragma once
#include <player/player.h>

// Her own body, the one you see when you look down
void InitPlayerBody();                          // call after InitFog
void UpdatePlayerBody(Player *p, float dt);     // legs and arms follow how you move
void DrawPlayerBody(Player *p);                 // 3D
void UnloadPlayerBody();