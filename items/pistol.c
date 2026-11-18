#include <items/item.h>
#include <viewmodel/viewmodel.h>

#define PISTOL_PATH "assets/items/pistol_world.glb"   // the pistol lying on the ground
#define PISTOL_SIZE 0.4f    // length in world units
#define PISTOL_LIFT 0.04f   // small numbers only, like 0.1 to 0.5

// The animated gun in your hands
#define PISTOL_VIEW_PACK    "assets/items/fp_pistol.pack"
#define PISTOL_VIEW_TEXTURE "assets/textures/atlas.png"

int pistolId = -1;

// Call after InitFog
void InitPistol(void)
{
    pistolId = RegisterItem("Pistol", PISTOL_PATH, PISTOL_SIZE);
    SetItemLift(pistolId, PISTOL_LIFT);
    SetItemSlot(pistolId, 2);

    SpawnItem(pistolId, 12.0f, 12.0f, 30.0f); // x, z, rotation in degrees

    InitViewmodel(PISTOL_VIEW_PACK, PISTOL_VIEW_TEXTURE);
}