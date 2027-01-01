#pragma once
#include <raylib.h>

// ---------- Shared item system (item.c) ----------

// Everything there is to know about one kind of item
typedef struct {
    const char *name;
    const char *text;        // what the inventory says about it
    Texture2D   icon;        // how it looks in the case
    int         width;       // how many squares it needs in the case
    int         height;
    int         stack;       // how many fit on one pile, 1 = it can't be piled up
    int         slot;        // number key (1 to 5) for things you hold, 0 = you can't hold it
    float       heal;        // health you get when you use it, 0 = you can't use it
} ItemInfo;

int  RegisterItem(const char *name, const char *path, float size);   // returns an id, or -1
void SetItemCase(int id, int width, int height, const char *iconPath, const char *text);
void SetItemStack(int id, int stack);
void SetItemHeal(int id, float heal);
void SetItemSlot(int id, int slot);            // which number key it uses (1 to 5)
void SetItemLift(int id, float lift);          // raises or lowers this item type
void LayItemDown(int id);                      // it lies on its side on the ground
const ItemInfo *GetItemInfo(int id);           // NULL when there is no such item

void SpawnItem(int id, int count, float x, float z, float yaw);      // at the start of every game
bool DropItem(int id, int count, Vector3 feet, float yaw);           // false when there is no place for it
void ResetItems();                             // a new game: everything back on the ground

void UpdateItems(Vector3 playerPos, float dt);
void DrawItems();
void DrawItemGlints(Camera3D camera);          // a little light on things you can take. Call last in 3D
void DrawHeldItem();         // the gun in your hand: call after EndMode3D
void DrawWeaponHud();        // slot list on the right: 2D, call after EndMode3D
void DrawItemPrompt();       // pickup text: 2D, call after EndMode3D
void UnloadItems();
bool HasItem(int id);
int  HeldItem();             // id of the gun in your hand, or -1
void HoldItem(int id);       // takes it in your hand, or puts it away when you already hold it

// ---------- One entry per item ----------
extern int pistolId;         // pistol.c
void InitPistol();

extern int pistolAmmoId;     // supplies.c
void InitSupplies();