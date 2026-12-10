// Scratch harness: mirrors upstream src/hud.c item-cursor movement (kNewStyleInventory = 0)
// to show when Up from an unassigned X/L/R button never ends. No game code is linked:
// the functions below are copied from src/hud.c (upstream 45a149d) with only the
// RAM variables replaced by local arrays and an iteration cap added to detect the hang.
#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
typedef uint8_t uint8;
typedef unsigned int uint;

enum { kNewStyleInventory = 0, kHudItemCount = 20, kHudItem_Bottle1 = 21 };
static uint8 item_levels[20];          // (&link_item_bow)[0..19]; [15] = link_item_bottle_index
static uint8 hud_inventory_order[24];  // $225, 0 = never reordered
static long steps;                     // harness only
#define CAP 1000000L

static bool Hud_DoWeHaveThisItem(uint8 item) {  // src/hud.c:554 (old-style branches only)
  if (item == 0) return true;
  if (item >= kHudItem_Bottle1) return false;  // new-style bottles, unused here
  return item_levels[item - 1] != 0;
}
static int Hud_GetItemPosition(int item) {  // src/hud.c:270
  if (item <= 0) return -1;
  if (hud_inventory_order[0] != 0) {
    int i = 0;
    for (; i < kHudItemCount - 1 && hud_inventory_order[i] != item; i++) {}
    return i;
  } else {
    return item ? item - 1 : item;
  }
}
static void Hud_GotoPrevItem(uint8 *item, uint8 first_item_index) {  // src/hud.c:282
  if (hud_inventory_order[0] != 0) {
    int pos = Hud_GetItemPosition(*item);
    *item = (pos == 0 && !first_item_index) ? 0 : hud_inventory_order[(pos <= 0 ? kHudItemCount : pos) - 1];
  } else {
    *item = (*item > first_item_index) ? *item - 1 : kHudItemCount;
  }
}
static void Hud_GotoNextItem(uint8 *item, uint8 first_item_index) {  // src/hud.c:292
  if (hud_inventory_order[0] != 0) {
    int i = Hud_GetItemPosition(*item);
    *item = hud_inventory_order[((uint)i >= kHudItemCount - 1) ? 0 : i + 1];
  } else {
    *item = (*item < kHudItemCount) ? *item + 1 : first_item_index;
  }
}
static bool g_up_patched;  // the mod's ACCESS: patch (2026-12-10): from item 0, step once
static bool Hud_EquipItemAbove(uint8 *item) {  // src/hud.c:582, returns false if it never ends
  int num = (*item == 0 && g_up_patched) ? 1 : 5;
  do {
    for (int i = 0; i < num; i++) Hud_GotoPrevItem(item, 1);
    if (++steps > CAP) return false;
  } while (!Hud_DoWeHaveThisItem(*item));
  return true;
}
static bool Hud_EquipItemBelow(uint8 *item, bool before_fix) {  // src/hud.c:589; before_fix = before 2e23116
  int num = (*item == 0 && !before_fix) ? 1 : 5;
  do {
    for (int i = 0; i < num; i++) Hud_GotoNextItem(item, 1);
    if (++steps > CAP) return false;
  } while (!Hud_DoWeHaveThisItem(*item));
  return true;
}
static void Hud_ReorderItem(uint8 cur, int direction) {  // src/hud.c:1538 (moves the Y item `cur`)
  if (hud_inventory_order[0] == 0)
    for (int i = 0; i < 24; i++) hud_inventory_order[i] = i + 1;
  int old_pos = Hud_GetItemPosition(cur), new_pos = old_pos + direction;
  if (new_pos < 0) new_pos += kHudItemCount; else if (new_pos >= kHudItemCount) new_pos -= kHudItemCount;
  uint8 t = hud_inventory_order[old_pos];
  hud_inventory_order[old_pos] = hud_inventory_order[new_pos];
  hud_inventory_order[new_pos] = t;
}

static void Setup(const int *owned_slots) {
  memset(item_levels, 0, sizeof(item_levels));
  memset(hud_inventory_order, 0, sizeof(hud_inventory_order));
  for (; *owned_slots; owned_slots++) item_levels[*owned_slots - 1] = 1;
}
static void Try(const char *name, bool up, bool before_fix) {
  uint8 x = 0;  // the unassigned X (or L or R) button
  steps = 0;
  bool ok = up ? Hud_EquipItemAbove(&x) : Hud_EquipItemBelow(&x, before_fix);
  if (ok) printf("%-62s %s from Not assigned: ends on slot %d after %ld pass(es)\n", name, up ? "Up" : "Down", x, steps);
  else    printf("%-62s %s from Not assigned: NEVER ENDS (stopped after %ld passes)\n", name, up ? "Up" : "Down", CAP);
}

int main(void) {
  // Slots: 1 bow, 2 boomerang, 6 Fire Rod, 11 Lamp, 16 bottle; column 1 = slots 1, 6, 11, 16.
  static const int lamp[] = {11, 0}, lamp_boom[] = {2, 11, 0}, boom[] = {2, 0};
  static const int ch12[] = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 0};

  Setup(lamp_boom); Try("Lamp + boomerang (issue #106), before fix 2e23116", false, true);
  Setup(lamp_boom); Try("Lamp + boomerang (issue #106), current code", false, false);
  Setup(lamp_boom); Try("Lamp + boomerang, current code", true, false);
  Setup(lamp);      Try("Lamp only, current code", true, false);
  Setup(ch12);      Try("Every slot owned, current code", true, false);
  Setup(boom);      Try("Boomerang only (no Lamp), current code", true, false);
  Setup(boom);      Try("Boomerang only (no Lamp), current code", false, false);
  Setup(lamp);      Hud_ReorderItem(11, 1);
  Try("Lamp only, moved one place right with Y+Right", true, false);
  Setup(lamp_boom); Hud_ReorderItem(11, 1);
  Try("Lamp + boomerang, Lamp moved one place right with Y+Right", true, false);
  Setup(lamp_boom); Hud_ReorderItem(11, 1);
  Try("Lamp + boomerang, Lamp moved one place right with Y+Right", false, false);

  // With the patch: the same cases, then every non-empty set of owned slots, in grid order
  // and with the Y item moved one place each way. Up from 0 must end on the owned item
  // nearest the end of the grid, and Up from an owned item must be unchanged.
  g_up_patched = true;
  printf("\nWith the patch:\n");
  Setup(lamp_boom); Try("Lamp + boomerang", true, false);
  Setup(lamp);      Try("Lamp only", true, false);
  Setup(ch12);      Try("Every slot owned", true, false);
  Setup(boom);      Try("Boomerang only (no Lamp)", true, false);
  Setup(lamp);      Hud_ReorderItem(11, 1);
  Try("Lamp only, moved one place right with Y+Right", true, false);
  Setup(lamp_boom); Hud_ReorderItem(11, 1);
  Try("Lamp + boomerang, Lamp moved one place right with Y+Right", true, false);

  long sets = 0, bad = 0;
  for (uint32_t mask = 1; mask < (1u << 20); mask++) {
    for (int layout = 0; layout < 3; layout++) {
      memset(hud_inventory_order, 0, sizeof(hud_inventory_order));
      for (int s = 0; s < 20; s++) item_levels[s] = (mask >> s) & 1;
      int first = 0;
      for (int s = 1; s <= 20 && !first; s++) if (item_levels[s - 1]) first = s;
      if (layout) Hud_ReorderItem((uint8)first, layout == 1 ? 1 : -1);
      // expected: the owned item at the highest grid position
      int want = 0;
      for (int pos = 19; pos >= 0 && !want; pos--) {
        int it = hud_inventory_order[0] ? hud_inventory_order[pos] : pos + 1;
        if (item_levels[it - 1]) want = it;
      }
      uint8 x = 0; steps = 0;
      bool ok = Hud_EquipItemAbove(&x);
      if (!ok || x != want) bad++;
      // from an owned item, patched and unpatched agree
      uint8 a = (uint8)first, b = (uint8)first; steps = 0;
      Hud_EquipItemAbove(&a); g_up_patched = false; steps = 0;
      Hud_EquipItemAbove(&b); g_up_patched = true;
      if (a != b) bad++;
      sets++;
    }
  }
  printf("Exhaustive: %ld owned sets x layouts checked, %ld wrong or never ending\n", sets, bad);
  return 0;
}
