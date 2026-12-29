#pragma once

typedef enum { PAUSE_NONE, PAUSE_RESUME, PAUSE_MAIN_MENU, PAUSE_QUIT } PauseResult;

void OpenPauseMenu();            // call when the game gets paused
PauseResult UpdatePauseMenu();   // handles the keys and the mouse, says what the player picked
void DrawPauseMenu();