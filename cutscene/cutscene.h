#pragma once
#include <player/player.h>

// The opening: Lumina says goodbye to her friend, drives off, takes a shortcut and runs out of gas
// in the town. Single player only.
void  StartCutscene(Player *p);
void  StopCutscene();
bool  CutscenePlaying();
void  UpdateCutscene(Player *p, float dt);   // moves the player's camera, use it instead of UpdatePlayer
bool  CutsceneHasWorld();                    // true while it's at the party or on the road, not in the town
Color CutsceneSky();
bool  CutsceneInCar();                       // true when the camera is inside, where it can't snow
float CutsceneMusic();                       // how loud the game's music is, 0 to 1
void  DrawCutsceneWorld(Camera3D camera);    // 3D: use it instead of DrawWorld when CutsceneHasWorld
void  DrawCutsceneTown(Camera3D camera);     // 3D: on top of DrawWorld while it's in the town
void  DrawCutscene();                        // 2D: black bars, fades, title and subtitles