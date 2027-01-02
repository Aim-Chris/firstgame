#include <items/item.h>
#include <inventory/bag.h>

// Bullets and things that heal her. Enemies never drop anything, so this is all there is in the town.

typedef struct {
    int   *id;
    int    count;
    float  x, z, yaw;
} Supply;

int pistolAmmoId = -1, shotgunAmmoId = -1;
static int bandageId = -1, antisepticId = -1, drinkId = -1, kitId = -1;

// Where everything lies: what, how many, x, z, rotation in degrees
static const Supply SUPPLIES[] = {
    { &pistolAmmoId, 32,   12.9f,   12.5f,  -20.0f },   // next to the pistol

    { &pistolAmmoId, 10,  -38.0f,  -33.0f,   15.0f },   // gas station
    { &drinkId,       1,  -38.0f,  -50.6f,    0.0f },
    { &drinkId,       1,  -37.4f,  -50.4f,   70.0f },
    { &shotgunAmmoId, 4,  -45.0f,  -50.2f,   10.0f },
    { &bandageId,     1,  -44.0f,  -50.4f,   30.0f },

    { &pistolAmmoId, 10,  -91.0f,  -30.5f,    0.0f },   // church
    { &antisepticId,  1,  -97.0f,  -30.8f,    0.0f },
    { &shotgunAmmoId, 8,  -95.3f,  -30.4f,   20.0f },   // next to the shotgun

    { &pistolAmmoId, 10,  -30.0f,   49.0f,   60.0f },   // playground
    { &bandageId,     1,  -50.5f,   82.0f,    0.0f },
    { &drinkId,       1,  -25.0f,   82.0f,    0.0f },

    { &pistolAmmoId, 10,   37.5f,  104.0f,   80.0f },   // in front of the school
    { &antisepticId,  1,   78.5f,   84.0f,    0.0f },
    { &bandageId,     1,   19.0f,  128.0f,   45.0f },
    { &shotgunAmmoId, 4,   77.0f,   84.3f,   35.0f },

    { &pistolAmmoId, 10,   45.0f,  166.0f,  -30.0f },   // alley
    { &bandageId,     1,   44.0f,  190.0f,    0.0f },
    { &drinkId,       1,   46.0f,  145.0f,    0.0f },
    { &shotgunAmmoId, 4,   45.0f,  191.0f,   50.0f },

    { &pistolAmmoId, 10,  -20.0f,  264.0f,    0.0f },   // hospital
    { &antisepticId,  1,   18.0f,  264.0f,    0.0f },
    { &kitId,         1,   -3.6f,  263.8f,  180.0f },
    { &shotgunAmmoId, 6,   -2.4f,  263.8f,   20.0f },
};
#define SUPPLY_COUNT ((int)(sizeof(SUPPLIES) / sizeof(SUPPLIES[0])))

void RegisterSupplies()
{
    pistolAmmoId = RegisterItem("Pistol Ammo", "assets/items/ammo.glb", 0.42f);
    SetItemBag(pistolAmmoId, 2, 1, "assets/inventory/ammo_icon.png", "9 mm bullets for the pistol.");
    SetItemStack(pistolAmmoId, 50);

    shotgunAmmoId = RegisterItem("Shotgun Shells", "assets/items/shells.glb", 0.42f);
    SetItemBag(shotgunAmmoId, 2, 1, "assets/inventory/shells_icon.png", "12 gauge shells for the shotgun.");
    SetItemStack(shotgunAmmoId, 20);

    bandageId = RegisterItem("Bandage", "assets/items/bandage.glb", 0.30f);
    SetItemBag(bandageId, 1, 1, "assets/inventory/bandage_icon.png", "Helps a little. Clean the wound first and it works much better.");
    SetItemHeal(bandageId, 25.0f);

    antisepticId = RegisterItem("Antiseptic", "assets/items/antiseptic.glb", 0.42f);
    SetItemBag(antisepticId, 1, 2, "assets/inventory/antiseptic_icon.png", "Cleans wounds. Not much use alone, combine it with a bandage.");

    drinkId = RegisterItem("Night Owl", "assets/items/energy_drink.glb", 0.36f);
    SetItemBag(drinkId, 1, 2, "assets/inventory/energy_drink_icon.png", "An energy drink. Warm, and way too sweet.");
    SetItemHeal(drinkId, 35.0f);

    kitId = RegisterItem("First Aid Kit", "assets/items/first_aid_kit.glb", 0.60f);
    SetItemBag(kitId, 2, 2, "assets/inventory/first_aid_kit_icon.png", "Everything you need to patch yourself up.");
    SetItemHeal(kitId, 100.0f);
}

// Call after InitFog and after the buildings
void InitSupplies()
{
    RegisterSupplies();
    AddRecipe(bandageId, antisepticId, kitId);

    for (int i = 0; i < SUPPLY_COUNT; i++)
        SpawnItem(*SUPPLIES[i].id, SUPPLIES[i].count, SUPPLIES[i].x, SUPPLIES[i].z, SUPPLIES[i].yaw);
}