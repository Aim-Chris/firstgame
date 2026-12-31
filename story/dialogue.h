#pragma once
#include <stdbool.h>

// Subtitles at the bottom of the screen. Lines wait for each other, so you can Say several in a row.
void Say(const char *text, float seconds);   // text must be a string literal, it isn't copied
void ClearLines();
bool IsTalking();
void UpdateDialogue(float dt);
void DrawDialogue();