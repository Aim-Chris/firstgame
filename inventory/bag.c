#include <stddef.h>
#include <items/item.h>
#include <inventory/bag.h>

#define MAX_RECIPES 16

typedef struct {
    int a, b, result;
} Recipe;

static BagItem items[BAG_MAX];
static Recipe   recipes[MAX_RECIPES];
static int      recipeCount;

// ---------- Looking around ----------

void ClearBag()
{
    for (int i = 0; i < BAG_MAX; i++) items[i] = (BagItem){ 0 };
}

BagItem *GetBagItem(int index)
{
    return index >= 0 && index < BAG_MAX && items[index].used ? &items[index] : NULL;
}

int ItemWidth(BagItem item)
{
    const ItemInfo *info = GetItemInfo(item.type);
    return item.turned ? info->height : info->width;
}

int ItemHeight(BagItem item)
{
    const ItemInfo *info = GetItemInfo(item.type);
    return item.turned ? info->width : info->height;
}

int BagItemAt(int x, int y)
{
    for (int i = 0; i < BAG_MAX; i++) {
        BagItem it = items[i];
        if (it.used && x >= it.x && x < it.x + ItemWidth(it) && y >= it.y && y < it.y + ItemHeight(it)) return i;
    }
    return -1;
}

bool InsideBag(BagItem item)
{
    return item.x >= 0 && item.y >= 0 && item.x + ItemWidth(item) <= BAG_WIDTH && item.y + ItemHeight(item) <= BAG_HEIGHT;
}

bool Overlap(BagItem a, BagItem b)
{
    return a.x < b.x + ItemWidth(b) && b.x < a.x + ItemWidth(a) && a.y < b.y + ItemHeight(b) && b.y < a.y + ItemHeight(a);
}

int ItemsUnder(BagItem item, int *index)
{
    int found = 0;
    for (int i = 0; i < BAG_MAX; i++) {
        if (!items[i].used || !Overlap(item, items[i])) continue;
        if (index) *index = i;
        found++;
    }
    return found;
}

// ---------- In and out ----------

int PutInBag(BagItem item)
{
    if (!InsideBag(item) || ItemsUnder(item, NULL) > 0) return -1;

    for (int i = 0; i < BAG_MAX; i++) {
        if (items[i].used) continue;
        items[i] = item;
        items[i].used = true;
        if (item.equipped) EquipItem(i);
        return i;
    }
    return -1;
}

BagItem TakeOut(int index)
{
    BagItem item = items[index];
    items[index] = (BagItem){ 0 };
    return item;
}

// From the top left to the bottom right, first the way it lies now, then turned
bool FindRoom(BagItem *item)
{
    BagItem test = *item;
    for (int turn = 0; turn < 2; turn++) {
        for (test.y = 0; test.y < BAG_HEIGHT; test.y++) {
            for (test.x = 0; test.x < BAG_WIDTH; test.x++) {
                if (InsideBag(test) && ItemsUnder(test, NULL) == 0) { *item = test; return true; }
            }
        }
        test.turned = !test.turned;
    }
    return false;
}

int StackOnto(int index, int type, int count)
{
    BagItem *it = GetBagItem(index);
    if (!it || it->type != type) return count;

    int room = GetItemInfo(type)->stack - it->count;
    int move = count < room ? count : room;
    it->count += move;
    return count - move;
}

int AddToBag(int type, int count)
{
    const ItemInfo *info = GetItemInfo(type);
    if (!info) return count;

    // First on the piles that are already there, then new ones
    for (int i = 0; i < BAG_MAX && count > 0; i++) count = StackOnto(i, type, count);

    while (count > 0) {
        BagItem item = { .used = true, .type = type, .count = count < info->stack ? count : info->stack };
        item.equipped = info->slot > 0 && !GetSlotItem(info->slot);
        if (!FindRoom(&item) || PutInBag(item) < 0) break;
        count -= item.count;
    }
    return count;
}

int CountInBag(int type)
{
    int count = 0;
    for (int i = 0; i < BAG_MAX; i++)
        if (items[i].used && items[i].type == type) count += items[i].count;
    return count;
}

// Uses up the smallest pile first, so the bag gets empty faster
int TakeFromBag(int type, int count)
{
    int taken = 0;
    while (taken < count) {
        int small = -1;
        for (int i = 0; i < BAG_MAX; i++) {
            if (!items[i].used || items[i].type != type) continue;
            if (small < 0 || items[i].count < items[small].count) small = i;
        }
        if (small < 0) break;

        int move = count - taken;
        if (move > items[small].count) move = items[small].count;
        items[small].count -= move;
        taken += move;
        if (items[small].count == 0) TakeOut(small);
    }
    return taken;
}

// ---------- The weapon slots ----------

int ItemSlot(int type)
{
    const ItemInfo *info = GetItemInfo(type);
    return info ? info->slot : 0;
}

int SlotIndex(int slot)
{
    for (int i = 0; i < BAG_MAX; i++)
        if (items[i].used && items[i].equipped && ItemSlot(items[i].type) == slot) return i;
    return -1;
}

BagItem *GetSlotItem(int slot)
{
    return GetBagItem(SlotIndex(slot));
}

bool EquipItem(int index)
{
    BagItem *it = GetBagItem(index);
    int slot = it ? ItemSlot(it->type) : 0;
    if (slot == 0) return false;

    for (int i = 0; i < BAG_MAX; i++)
        if (items[i].used && ItemSlot(items[i].type) == slot) items[i].equipped = false;
    it->equipped = true;
    return true;
}

// ---------- Combining ----------

void AddRecipe(int a, int b, int result)
{
    if (recipeCount < MAX_RECIPES) recipes[recipeCount++] = (Recipe){ a, b, result };
}

int MixResult(int a, int b)
{
    for (int i = 0; i < recipeCount; i++) {
        Recipe r = recipes[i];
        if ((r.a == a && r.b == b) || (r.a == b && r.b == a)) return r.result;
    }
    return -1;
}

bool HasRecipe(int type)
{
    for (int i = 0; i < recipeCount; i++)
        if (recipes[i].a == type || recipes[i].b == type) return true;
    return false;
}

// "other" is not in the bag at the moment, she has it in her hand
bool MixInBag(int index, BagItem *other)
{
    BagItem *it = GetBagItem(index);
    int result = it ? MixResult(it->type, other->type) : -1;
    if (result < 0) return false;

    BagItem old = TakeOut(index);
    BagItem mix = { .used = true, .type = result, .count = 1, .x = old.x, .y = old.y };
    if (PutInBag(mix) >= 0 || (FindRoom(&mix) && PutInBag(mix) >= 0)) return true;

    PutInBag(old);
    return false;
}