#pragma once
#include <player/player.h>

// The opening: she leaves the party and ends up in the city. Single player only.
void StartCutscene(Player *p);
void StopCutscene();
bool CutscenePlaying();
void UpdateCutscene(Player *p, float dt);   // moves the player's camera, use it instead of UpdatePlayer
void DrawCutscene();                        // 2D: black bars, fades, title and subtitles