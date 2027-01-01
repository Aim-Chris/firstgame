#pragma once
#include <raylib.h>

// Everything you see in the cutscene: the street of the party, the road through the forest,
// the car and the two girls. cutscene.c says which scene is on, this file plays it.

typedef enum { AT_NOTHING, AT_PARTY, AT_FOREST, AT_TOWN } Place;

typedef void (*Act)(float time, bool first);     // plays one shot. first = this is its first frame

void  LoadStage();                               // once, when the game starts
void  UnloadStage();
void  ResetStage();                              // quiet and mouths closed, ready to play again
void  DrawStage(Place place, Camera3D camera, float faceLight);
void  DrawStageTown(Camera3D camera);
Color StageFog();                                // the color of the sky
void  StageLips(float lumina, float friend, float dt);      // how far their mouths are open, 0 to 1
Vector3 FromCar(Vector3 point);                  // from the space of the car to the world

// The shots, in the order they play
void ActParty(float time, bool first);
void ActLuminaTalks(float time, bool first);
void ActFriendTalks(float time, bool first);
void ActWalkToCar(float time, bool first);
void ActGetIn(float time, bool first);
void ActStartCar(float time, bool first);
void ActLeave(float time, bool first);
void ActForest(float time, bool first);
void ActSign(float time, bool first);
void ActTurnOff(float time, bool first);
void ActFoggy(float time, bool first);
void ActNoGas(float time, bool first);
void ActStop(float time, bool first);
void ActSilence(float time, bool first);