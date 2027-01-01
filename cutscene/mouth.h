#pragma once
#include <player/rig.h>

// Lip movement. The mouth is painted on the face, so talking means painting another mouth over it.
// The pictures with the mouths are in assets/cutscene, from closed to wide open.

#define MOUTH_STEPS   5
#define MOUTH_PATCHES 1     // a mouth can be cut in pieces on the texture

typedef struct {
    Texture2D face;
    Image     pictures[MOUTH_PATCHES][MOUTH_STEPS];
    Rectangle places[MOUTH_PATCHES];     // where they belong on the face texture
    int       patches;
    int       step;                      // the one you see right now
    float     open;
} Mouth;

void LoadMouth(Mouth *m, Rig *person, const char *path, const Rectangle *places, int patches);
void UnloadMouth(Mouth *m);
void MoveMouth(Mouth *m, float open, float dt);      // 0 = closed, 1 = wide open