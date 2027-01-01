#include <items/item.h>
#include <viewmodel/viewmodel.h>

#define PISTOL_PATH "assets/items/pistol_world.glb"        // the pistol lying on the ground
#define PISTOL_HAND_PATH "assets/items/pistol_parts.glb"   // the one in her hands, with a clip that comes out
#define PISTOL_SIZE 0.4f    // length in world units
#define PISTOL_LIFT 0.04f   // small numbers only, like 0.1 to 0.5

int pistolId = -1;

// Call after InitFog and after the buildings
void InitPistol()
{
    pistolId = RegisterItem("Pistol", PISTOL_PATH, PISTOL_SIZE);
    LayItemDown(pistolId);
    SetItemLift(pistolId, PISTOL_LIFT);
    SetItemSlot(pistolId, 2);
    SetItemCase(pistolId, 3, 2, "assets/inventory/pistol_icon.png",
                "A 9 mm pistol. Eight shots, then you have to reload. Somebody left it on the street.");

    SpawnItem(pistolId, 1, 12.0f, 12.0f, 30.0f);   // how many, x, z, rotation in degrees

    InitViewmodel(PISTOL_HAND_PATH);
}