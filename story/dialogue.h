#pragma once
#include <stdbool.h>

// Subtitles at the bottom of the screen. Lines wait for each other, so you can Say several in a row.
void Say(const char *text, float seconds);   // text must be a string literal, it isn't copied
void ClearLines();
bool IsTalking();
float VoiceLoudness();   // 0 = quiet, 1 = loud. Moves the lips in the cutscene
void UpdateDialogue(float dt);
void DrawDialogue();