#pragma once
#include <raylib.h>

// ---------- Shared item system (item.c) ----------
int  RegisterItem(const char *name, const char *path, float size);   // returns an id, or -1
void SetItemLift(int id, float lift);                                // raises or lowers this item type
void SetItemSlot(int id, int slot);                                  // which number key it uses (1 to 5)
void SpawnItem(int id, float x, float z, float yaw);
void UpdateItems(Vector3 playerPos, float dt);
void DrawItems(void);
void DrawHeldItem(void);     // the gun in your hand: call after EndMode3D
void DrawWeaponHud(void);    // slot list on the right: 2D, call after EndMode3D
void DrawItemPrompt(void);   // pickup text: 2D, call after EndMode3D
void UnloadItems(void);
bool HasItem(int id);
int  HeldItem(void);         // id of the gun in your hand, or -1 (for shooting later)

// ---------- One entry per item ----------
extern int pistolId;
void InitPistol(void);
void ResetItems();