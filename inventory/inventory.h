#pragma once
#include <player/player.h>

// Her backpack and her three weapons. TAB opens it and the game stands still.
void InitInventory();
void UnloadInventory();
void OpenInventory();
void CloseInventory(Player *p);
bool InventoryOpen();
void UpdateInventory(Player *p, float dt);      // every frame while it's open
void DrawInventory();                           // 2D, on top of everything