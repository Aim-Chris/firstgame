#pragma once
#include <player/player.h>

// The Hollows: tall, faceless things that live in the fog. Single player only.
void InitEnemies();                          // call after InitFog
void StartEnemies();                         // a new game: everyone alive and back in place
void StopEnemies();
void UpdateEnemies(Player *p, float dt);     // walking, attacking and getting shot
void DrawEnemies();                          // 3D
void DrawEnemyHurt();                        // 2D, the flash when one hits you
void UnloadEnemies();