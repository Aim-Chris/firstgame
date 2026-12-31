#pragma once
#include <player/player.h>

// Dev mode: fly around fast, through everything, with no enemies. F1 turns it on and off.
bool DevMode();
void ToggleDevMode(Player *p);
void UpdateDevMode(Player *p, float dt);   // use it instead of UpdatePlayer
void DrawDevMode();                        // 2D