#pragma once
#include <stdbool.h>

// What's in her backpack, and which weapons are equipped. Only the rules, nothing is drawn here (that's inventory.c).

#define BAG_WIDTH    7       // squares
#define BAG_HEIGHT   6
#define BAG_MAX     (BAG_WIDTH * BAG_HEIGHT)

// One weapon of each kind can be equipped. It still lies in the bag and takes up space there.
// The number is also the key that takes it out.
#define SLOT_PRIMARY    1    // shotgun
#define SLOT_SECONDARY  2    // pistol
#define SLOT_MELEE      3    // pipe
#define SLOT_COUNT      3

typedef struct {
    bool used;
    int  type;       // the id of the item
    int  count;
    int  x, y;       // its top left square
    bool turned;     // lies on its side
    bool equipped;   // only for weapons: it's the one in its slot
} BagItem;

void ClearBag();
int  AddToBag(int type, int count);           // a weapon is equipped right away when its slot is free. Returns how many did not fit
int  CountInBag(int type);
int  TakeFromBag(int type, int count);        // returns how many there were to take

BagItem *GetBagItem(int index);              // NULL when that place is empty
int  BagItemAt(int x, int y);                 // index of the item on this square, or -1
int  ItemWidth(BagItem item);                 // in squares, the way it lies right now
int  ItemHeight(BagItem item);
bool InsideBag(BagItem item);
int  ItemsUnder(BagItem item, int *index);    // how many items are in its way. index gets one of them
int  PutInBag(BagItem item);                 // exactly where it says. Returns its index, or -1
bool FindRoom(BagItem *item);                 // looks for a free place, also on its side
BagItem TakeOut(int index);

int  ItemSlot(int type);                       // the slot this kind of item goes into, or 0
int  SlotIndex(int slot);                      // index of the weapon that is equipped there, or -1
BagItem *GetSlotItem(int slot);                // the same, NULL when the slot is empty
bool EquipItem(int index);                     // instead of the one before it. false when it isn't a weapon

void AddRecipe(int a, int b, int result);
int  MixResult(int a, int b);                  // what you get from these two, or -1
bool HasRecipe(int type);
bool MixInBag(int index, BagItem *other);    // both become the new item. false when it doesn't fit
int  StackOnto(int index, int type, int count);   // puts them on a pile. Returns how many are left over