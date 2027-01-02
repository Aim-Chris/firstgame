#pragma once
#include <raylib.h>
#include <viewmodel/viewmodel.h>

// ---------- Shared item system (item.c) ----------

// Everything there is to know about one kind of item
typedef struct {
    const char *name;
    const char *text;        // what the inventory says about it
    Texture2D   icon;        // how it looks in the bag
    int         width;       // how many squares it needs in the bag
    int         height;
    int         stack;       // how many fit on one pile, 1 = it can't be piled up
    int         slot;        // 1 primary, 2 secondary, 3 melee (see bag.h), 0 = it's not a weapon
    float       heal;        // health you get when you use it, 0 = you can't use it
    const Weapon *weapon;    // how it works in her hands, NULL = it's not a weapon
} ItemInfo;

int  RegisterItem(const char *name, const char *path, float size);   // returns an id, or -1
void SetItemBag(int id, int width, int height, const char *iconPath, const char *text);
void SetItemStack(int id, int stack);
void SetItemHeal(int id, float heal);
void SetItemWeapon(int id, int slot, const Weapon *weapon);          // the slot is also its number key
void SetItemLift(int id, float lift);          // raises or lowers this item type
void LayItemDown(int id);                      // it lies on its side on the ground
const ItemInfo *GetItemInfo(int id);           // NULL when there is no such item

void SpawnItem(int id, int count, float x, float z, float yaw);      // at the start of every game
bool DropItem(int id, int count, Vector3 feet, float yaw);           // false when there is no place for it
void ResetItems();                             // a new game: everything back on the ground

void UpdateItems(Vector3 playerPos, float dt);
void DrawItems();
void DrawItemGlints(Camera3D camera);          // a little light on things you can take. Call last in 3D
void DrawHeldItem();         // the weapon in your hand: call after EndMode3D
void DrawWeaponHud();        // slot list on the right: 2D, call after EndMode3D
void DrawItemPrompt();       // pickup text: 2D, call after EndMode3D
void UnloadItems();
bool HasItem(int id);
int  HeldItem();             // id of the weapon in your hand, or -1
void HoldSlot(int slot);     // takes this weapon in your hand, or puts it away when you already hold it

// ---------- One entry per item ----------
void InitPistol();           // pistol.c
void InitShotgun();          // shotgun.c
void InitPipe();             // pipe.c

extern int pistolAmmoId, shotgunAmmoId;      // supplies.c
void InitSupplies();