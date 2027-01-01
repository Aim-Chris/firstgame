#pragma once
#include <player/player.h>

// Her health, from 100 to 0. The lower it is, the thicker and darker the fog.
// Single player only.
void  StartHealth();                      // a new game: full health
void  StopHealth();                       // normal fog again
void  HurtPlayer(float amount);
void  HealPlayer(float amount);
float GetHealth();
bool  IsDead();
void  UpdateHealth(float dt);             // every frame while she's alive
void  UpdateDeath(Player *p, float dt);   // every frame after she died, she falls over
Color HealthSky();                        // background color, always the same as the fog
void  DrawHealthBar();                    // 2D
void  DrawDeathScreen();                  // 2D