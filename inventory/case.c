#include <stddef.h>
#include <items/item.h>
#include <inventory/case.h>

#define MAX_RECIPES 16

typedef struct {
    int a, b, result;
} Recipe;

static CaseItem items[CASE_MAX];
static Recipe   recipes[MAX_RECIPES];
static int      recipeCount;

// ---------- Looking around ----------

void ClearCase()
{
    for (int i = 0; i < CASE_MAX; i++) items[i] = (CaseItem){ 0 };
}

CaseItem *GetCaseItem(int index)
{
    return index >= 0 && index < CASE_MAX && items[index].used ? &items[index] : NULL;
}

int ItemWidth(CaseItem item)
{
    const ItemInfo *info = GetItemInfo(item.type);
    return item.turned ? info->height : info->width;
}

int ItemHeight(CaseItem item)
{
    const ItemInfo *info = GetItemInfo(item.type);
    return item.turned ? info->width : info->height;
}

int CaseItemAt(int x, int y)
{
    for (int i = 0; i < CASE_MAX; i++) {
        CaseItem it = items[i];
        if (it.used && x >= it.x && x < it.x + ItemWidth(it) && y >= it.y && y < it.y + ItemHeight(it)) return i;
    }
    return -1;
}

bool InsideCase(CaseItem item)
{
    return item.x >= 0 && item.y >= 0 && item.x + ItemWidth(item) <= CASE_WIDTH && item.y + ItemHeight(item) <= CASE_HEIGHT;
}

bool Overlap(CaseItem a, CaseItem b)
{
    return a.x < b.x + ItemWidth(b) && b.x < a.x + ItemWidth(a) && a.y < b.y + ItemHeight(b) && b.y < a.y + ItemHeight(a);
}

int ItemsUnder(CaseItem item, int *index)
{
    int found = 0;
    for (int i = 0; i < CASE_MAX; i++) {
        if (!items[i].used || !Overlap(item, items[i])) continue;
        if (index) *index = i;
        found++;
    }
    return found;
}

// ---------- In and out ----------

int PutInCase(CaseItem item)
{
    if (!InsideCase(item) || ItemsUnder(item, NULL) > 0) return -1;

    for (int i = 0; i < CASE_MAX; i++) {
        if (items[i].used) continue;
        items[i] = item;
        items[i].used = true;
        return i;
    }
    return -1;
}

CaseItem TakeOut(int index)
{
    CaseItem item = items[index];
    items[index] = (CaseItem){ 0 };
    return item;
}

// From the top left to the bottom right, first the way it lies now, then turned
bool FindRoom(CaseItem *item)
{
    CaseItem test = *item;
    for (int turn = 0; turn < 2; turn++) {
        for (test.y = 0; test.y < CASE_HEIGHT; test.y++) {
            for (test.x = 0; test.x < CASE_WIDTH; test.x++) {
                if (InsideCase(test) && ItemsUnder(test, NULL) == 0) { *item = test; return true; }
            }
        }
        test.turned = !test.turned;
    }
    return false;
}

int StackOnto(int index, int type, int count)
{
    CaseItem *it = GetCaseItem(index);
    if (!it || it->type != type) return count;

    int room = GetItemInfo(type)->stack - it->count;
    int move = count < room ? count : room;
    it->count += move;
    return count - move;
}

int AddToCase(int type, int count)
{
    const ItemInfo *info = GetItemInfo(type);
    if (!info) return count;

    // First on the piles that are already there, then new ones
    for (int i = 0; i < CASE_MAX && count > 0; i++) count = StackOnto(i, type, count);

    while (count > 0) {
        CaseItem item = { .used = true, .type = type, .count = count < info->stack ? count : info->stack };
        if (!FindRoom(&item) || PutInCase(item) < 0) break;
        count -= item.count;
    }
    return count;
}

int CountInCase(int type)
{
    int count = 0;
    for (int i = 0; i < CASE_MAX; i++)
        if (items[i].used && items[i].type == type) count += items[i].count;
    return count;
}

// Uses up the smallest pile first, so the case gets empty faster
int TakeFromCase(int type, int count)
{
    int taken = 0;
    while (taken < count) {
        int small = -1;
        for (int i = 0; i < CASE_MAX; i++) {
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

// "other" is not in the case at the moment, she has it in her hand
bool MixInCase(int index, CaseItem *other)
{
    CaseItem *it = GetCaseItem(index);
    int result = it ? MixResult(it->type, other->type) : -1;
    if (result < 0) return false;

    CaseItem old = TakeOut(index);
    CaseItem mix = { .used = true, .type = result, .count = 1, .x = old.x, .y = old.y };
    if (PutInCase(mix) >= 0 || (FindRoom(&mix) && PutInCase(mix) >= 0)) return true;

    PutInCase(old);
    return false;
}
