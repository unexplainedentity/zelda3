// Accessibility mod: the numbers of the things in the pathfinder's list (the owner, 2026-12-31).
//
// A number has to stay the same whichever way Link comes in, after others have been lifted, and when he comes back. So
// everything in a place is numbered by where it is as he comes in, before he can change anything, and remembered while
// the game runs.
//
// This file only READS game memory.
#include <stdlib.h>
#include <string.h>
#include "numbers.h"
#include "cue_bank.h"
#include "../variables.h"

enum { kKnownMax = 8192, kSlotMax = 1024, kAtOnce = 768, kNone = 0xffff };

typedef struct Known {
  uint16 x, y;   // the middle of it; for a way off the edge, from where to where
  uint16 id;     // a sprite's NavThing.id, or a chest's own tile; for a way off the edge, its side; kNavNoId for the rest
  uint16 next;   // of the same place
  uint8 cue, num;
} Known;
static Known s_known[kKnownMax];
static int s_known_count;
static struct { uint16 place, first; uint8 quarters; } s_slots[kSlotMax];
static int s_slot_count;
// What an enemy or a pot dropped has no place of its own, so it has a number only while it lies there.
static struct { uint16 place; uint8 cue, num; } s_drops[17];  // by NavThing.key

void Numbers_Forget(void) {
  s_known_count = s_slot_count = 0;
  memset(s_drops, 0, sizeof(s_drops));
}

bool Numbers_ByClump(int cue) { return cue == kCue_Bush || cue == kCue_Rock || cue == kThing_Peg; }

static bool IsDrop(const NavThing *t) { return t->moves && t->id == kNavNoId; }

// A room's chests are told apart by their own tiles, one after another as the room lists them: of one opened before, the
// game doesn't say where it is.
static bool IsRoomChest(const NavThing *t) { return t->cue == kCue_Chest && !t->moves && t->key >= 0x58 && t->key <= 0x5D; }

// Its middle, whatever state it is in and wherever Link is. True if it was hidden at first.
static bool Middle(const NavThing *t, int *x, int *y) {
  if (t->cue == kCue_Door) return NavScan_DoorPlace(t, x, y);
  *x = t->tiles ? (t->x0 + t->x1) / 2 : t->x, *y = t->tiles ? (t->y0 + t->y1) / 2 : t->y;
  return false;
}

// Whether two places of a room's doors are one passage: the door and its doorway, on one side of the wall or the other.
static bool OnePassage(int ax, int ay, int bx, int by) {
  int dx = abs(ax - bx), dy = abs(ay - by);
  return dx <= 8 && dy <= 72 || dy <= 8 && dx <= 72;
}

static bool Is(const Known *k, const NavThing *t) {
  if (k->cue != t->cue) return false;
  if (t->cue == kCue_None) return k->id == t->key && t->x0 <= k->y && t->x1 >= k->x;
  if (t->moves) return k->id == t->id;
  if (IsRoomChest(t)) return k->id == t->key;
  int x, y;
  Middle(t, &x, &y);
  if (k->id != kNavNoId) return false;
  return t->cue == kCue_Door && t->tiles ? OnePassage(k->x, k->y, (uint16)x, (uint16)y) : k->x == (uint16)x && k->y == (uint16)y;
}

static int Slot(int place, int quarters) {
  for (int i = 0; i < s_slot_count; i++)
    if (s_slots[i].place == place && s_slots[i].quarters & quarters) { s_slots[i].quarters |= quarters; return i; }
  if (s_slot_count == kSlotMax) Numbers_Forget();
  s_slots[s_slot_count].place = place, s_slots[s_slot_count].quarters = quarters, s_slots[s_slot_count].first = kNone;
  return s_slot_count++;
}

static const Known *Find(int slot, const NavThing *t) {
  for (int i = s_slots[slot].first; i != kNone; i = s_known[i].next) if (Is(&s_known[i], t)) return &s_known[i];
  return NULL;
}

static int Highest(int slot, int cue) {
  int high = 0;
  for (int i = s_slots[slot].first; i != kNone; i = s_known[i].next) if (s_known[i].cue == cue) high = IntMax(high, s_known[i].num);
  return high;
}

static bool Remember(int slot, const NavThing *t, int num) {
  if (s_known_count == kKnownMax) return false;
  Known k = {0, 0, t->moves ? t->id : IsRoomChest(t) ? t->key : kNavNoId, s_slots[slot].first, t->cue, num};
  int x, y;
  Middle(t, &x, &y);
  k.x = x, k.y = y;
  if (t->cue == kCue_None) k.x = t->x0, k.y = t->x1, k.id = t->key;
  s_known[s_known_count] = k, s_slots[slot].first = s_known_count++;
  return true;
}

// Whether two things of one kind stand together. For doors: whether they are one, a shut one and the doorway behind it, or
// one cave that is in the game's table twice.
static bool Together(const NavThing *a, const NavThing *b) {
  int ax, ay, bx, by;
  Middle(a, &ax, &ay), Middle(b, &bx, &by);
  int dx = abs(ax - bx), dy = abs(ay - by);
  if (a->cue == kCue_Door) return a->tiles && b->tiles ? OnePassage(ax, ay, bx, by) : !dx && !dy;
  if (a->cue != kCue_Pot && a->cue != kCue_Rupee && !Numbers_ByClump(a->cue)) return false;
  return dx - a->half_w - b->half_w <= 8 && dy - a->half_h - b->half_h <= 8;
}

typedef struct Place { int late, clump_y, clump_x, clump, y, x, i; } Place;  // compared one after another
static int ByPlace(const void *a, const void *b) {
  for (int i = 0; i < 7; i++) {
    int d = ((const int *)a)[i] - ((const int *)b)[i];
    if (d) return d;
  }
  return 0;
}

// Numbers the new things of one kind: t[which[0]] and so on.
static bool Add(int slot, const NavThing *t, const int *which, int n, uint8 *num) {
  static Place p[kAtOnce];
  static int clump[kAtOnce], todo[kAtOnce];
  int clumps = 0, high = Highest(slot, t[which[0]].cue);
  for (int i = 0; i < n; i++) clump[i] = -1;
  for (int i = 0; i < n; i++) {
    if (clump[i] >= 0) continue;
    int todos = 0, left = 0xffff, top = 0xffff;
    bool late = false;
    clump[i] = clumps, todo[todos++] = i;
    for (int at = 0; at < todos; at++) {
      const NavThing *a = &t[which[todo[at]]];
      int x, y;
      late |= Middle(a, &x, &y);
      if (IsRoomChest(a)) x = a->key, y = 0;
      if (a->moves && !player_is_indoors) x = (a->id >> 8 & 3) * 256 + (a->id & 15) * 16, y = (a->id >> 10) * 256 + (a->id & 0xf0);  // people walk about: from where they start
      if (a->moves && player_is_indoors) x = a->id, y = 0;                                                                         // in a room, as the game lists them
      p[todo[at]].x = x, p[todo[at]].y = y, p[todo[at]].i = todo[at], p[todo[at]].clump = clumps;
      left = IntMin(left, x), top = IntMin(top, y);
      for (int j = 0; j < n; j++) if (clump[j] < 0 && Together(a, &t[which[j]])) clump[j] = clumps, todo[todos++] = j;
    }
    for (int at = 0; at < todos; at++) p[todo[at]].late = late, p[todo[at]].clump_x = left, p[todo[at]].clump_y = top >> 5;  // rows two squares high
    clumps++;
  }
  qsort(p, n, sizeof(p[0]), ByPlace);
  bool by_clump = Numbers_ByClump(t[which[0]].cue) || t[which[0]].cue == kCue_Door;
  for (int i = 0; i < n; i++) {
    if (!by_clump || !i || p[i].clump != p[i - 1].clump) high = IntMin(high + 1, 255);
    num[which[p[i].i]] = high;
    if (!Remember(slot, &t[which[p[i].i]], high)) return false;
  }
  return true;
}

static int DropNumber(int place, int slot, const NavThing *drop) {
  if (drop->key >= countof(s_drops)) return 0;
  if (s_drops[drop->key].place == place && s_drops[drop->key].cue == drop->cue && s_drops[drop->key].num) return s_drops[drop->key].num;
  bool used[64] = {true};
  for (int i = s_slots[slot].first; i != kNone; i = s_known[i].next) if (s_known[i].cue == drop->cue && s_known[i].num < 64) used[s_known[i].num] = true;
  for (int k = 1; k < countof(s_drops); k++) if (s_drops[k].num && s_drops[k].cue == drop->cue) used[s_drops[k].num & 63] = true;
  int num = 1;
  while (num < 63 && used[num]) num++;
  s_drops[drop->key].place = place, s_drops[drop->key].cue = drop->cue, s_drops[drop->key].num = num;
  return num;
}

int Numbers_Of(int place, int quarters, const NavThing *t) {
  int slot = Slot(place, quarters);
  const Known *k = Find(slot, t);
  return k && Highest(slot, t->cue) > 1 ? k->num : 0;
}

void Numbers_Give(int place, int quarters, const NavThing *t, int n, uint8 *num, bool *many) {
  static int which[kAtOnce];
  n = IntMin(n, kAtOnce);
  int slot = Slot(place, quarters);
  for (int i = 0; i < n; i++) {
    const Known *k = IsDrop(&t[i]) ? NULL : Find(slot, &t[i]);
    num[i] = k ? k->num : 0;
  }
  for (int i = 0; i < n; i++) {
    if (num[i] || IsDrop(&t[i])) continue;
    int count = 0;
    for (int j = i; j < n; j++) if (!num[j] && !IsDrop(&t[j]) && t[j].cue == t[i].cue) which[count++] = j;
    if (Add(slot, t, which, count, num)) continue;
    Numbers_Forget();  // full, after hundreds of places: all from the beginning, which gives the same numbers in most
    Numbers_Give(place, quarters, t, n, num, many);
    return;
  }
  for (int k = 1; k < countof(s_drops); k++) {  // those that are gone
    bool there = false;
    for (int i = 0; i < n && !there; i++) there = IsDrop(&t[i]) && t[i].key == k && t[i].cue == s_drops[k].cue && s_drops[k].place == place;
    if (!there) s_drops[k].num = 0;
  }
  for (int i = 0; i < n; i++) if (IsDrop(&t[i])) num[i] = DropNumber(place, slot, &t[i]);
  for (int i = 0; i < n; i++) {
    int high = Highest(slot, t[i].cue);
    for (int j = 0; j < n; j++) if (IsDrop(&t[j]) && t[j].cue == t[i].cue) high = IntMax(high, num[j]);
    many[i] = high > 1;
  }
}
