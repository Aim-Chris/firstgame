#pragma once

// Everything that happens in the story. Only runs in single player.
void StartStory();
void UpdateStory(float dt);
void DrawStory();
void EndStory();

// Things the enemies tell the story
void StoryEnemySeen();
void StoryHurt();
void StoryKill();