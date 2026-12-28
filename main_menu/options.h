#pragma once
#include <stdbool.h>

void OpenOptions();      // call when the Options screen opens
bool UpdateOptions();    // handles the keys and the mouse. Returns true when the player picks Back
void DrawOptions();