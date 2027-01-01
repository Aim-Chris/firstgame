#pragma once
#include <raylib.h>

// The light at night: almost black, with lamps and the headlights of a car. Only used in the cutscene.

#define NIGHT_LAMPS 8

typedef struct {
    Vector3 pos;
    float   range;       // no light past this
    Vector3 color;       // 1, 1, 1 = white. Can be brighter than 1
} Lamp;

extern Shader nightShader;

void LoadNight();
void UnloadNight();
void UseNight(Model *model);                             // draws this model with the night shader
void SetNight(Vector3 camera, Color fog, float density, Vector3 ambient);
void SetLamps(const Lamp *lamps, int count);             // at most NIGHT_LAMPS
void SetHeadlights(Vector3 pos, Vector3 dir, float power);   // power 0 = off
void SetRound(bool on);                                  // smooth light for people, flat light for everything else
void DrawNightModel(Model model);                        // see-through parts last
void DrawGlow(Camera3D camera, Vector3 pos, float size, Color color);   // a light you look into