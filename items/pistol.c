#include <items/item.h>

#define PISTOL_PATH "assets/items/pistol_01.glb"   // keep whatever path works for you
#define PISTOL_SIZE 0.4f    // length in world units
#define PISTOL_LIFT 0.04f   // small numbers only, like 0.1 to 0.5

int pistolId = -1;

// Call after InitFog
void InitPistol(void)
{
    pistolId = RegisterItem("Pistol", PISTOL_PATH, PISTOL_SIZE);
    SetItemLift(pistolId, PISTOL_LIFT);
    SetItemSlot(pistolId, 2);

    SpawnItem(pistolId, 12.0f, 12.0f, 30.0f); // x, z, rotation in degrees
}