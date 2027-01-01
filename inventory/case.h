#pragma once
#include <stdbool.h>

// What's in the case, and where. Only the rules, nothing is drawn here (that's inventory.c).

#define CASE_WIDTH   10      // squares
#define CASE_HEIGHT   6
#define CASE_MAX     (CASE_WIDTH * CASE_HEIGHT)

typedef struct {
    bool used;
    int  type;       // the id of the item
    int  count;
    int  x, y;       // its top left square
    bool turned;     // lies on its side
} CaseItem;

void ClearCase();
int  AddToCase(int type, int count);           // finds a place for it. Returns how many did not fit
int  CountInCase(int type);
int  TakeFromCase(int type, int count);        // returns how many there were to take

CaseItem *GetCaseItem(int index);              // NULL when that place is empty
int  CaseItemAt(int x, int y);                 // index of the item on this square, or -1
int  ItemWidth(CaseItem item);                 // in squares, the way it lies right now
int  ItemHeight(CaseItem item);
bool InsideCase(CaseItem item);
int  ItemsUnder(CaseItem item, int *index);    // how many items are in its way. index gets one of them
int  PutInCase(CaseItem item);                 // exactly where it says. Returns its index, or -1
bool FindRoom(CaseItem *item);                 // looks for a free place, also on its side
CaseItem TakeOut(int index);

void AddRecipe(int a, int b, int result);
int  MixResult(int a, int b);                  // what you get from these two, or -1
bool HasRecipe(int type);
bool MixInCase(int index, CaseItem *other);    // both become the new item. false when it doesn't fit
int  StackOnto(int index, int type, int count);   // puts them on a pile. Returns how many are left over
