// Accessibility mod: the lamp's light in sound (the owner, 2027-01-02). In a dark room each kind of thing has a sound, which plays
// when the light reaches it, from the side it is on: not for as long as it is lit, which was too much in full rooms. When
// Link turns, that is a question, and everything lit in front of him answers; first, whether the floor goes on there or a wall
// or a pit comes. With a torch lit it goes on the same way, as far as the lamp would reach.
//
// This file only READS game memory.
#include <stdlib.h>
#include <string.h>
#include "light.h"
#include "access.h"
#include "cues.h"
#include "nav_scan.h"
#include "torches.h"
#include "../variables.h"

enum {
  kTurned = 6,       // frames he must face a way before it counts as turning: less, and he is only brushing past
  kSteady = 8,       // frames what is ahead must stay the same before it is told as he walks
  kAgain = 120,      // frames a thing must have been out of the light before it sounds again as he walks
  kFlurry = 45,      // the same for the next of a row of pots or pickups: one flurry for several
  kApart = 4,        // frames between the pings of one kind
  kNextKind = 9,     // and from the last of them to the next kind
  kOfAKind = 3, kKinds = 4,  // at most, at one time
  kReach = 72,       // pixels ahead that the light shows
  kThings = 340, kWaiting = 24,
};

LightPlayed g_light_played;
typedef struct Ping { int in; uint8 cue; float side, pitch, loudness; } Ping;
static Ping s_pings[kWaiting];  // in: frames until it plays
static int s_waiting;
static uint32 s_clock, s_free_at;     // when the last of them is over
static int s_room = -1, s_way = -1, s_faced;
static int s_ahead, s_other, s_other_for;  // what was told of the way ahead, and what it seems to be now
static uint32 s_row_at[2];            // when pots and pickups last sounded
static struct { uint32 last; uint16 id; bool lit; } s_known[kThings];
static int s_known_count;

static const int8 kX[4] = {0, 0, -1, 1}, kY[4] = {-1, 1, 0, 0};

static int Sound(int cue) {
  switch (cue) {
  case kCue_Torch: return kCue_LightTorch;
  case kCue_Door: return kCue_LightDoor;
  case kCue_StairsUp: return kCue_LightStairsUp;
  case kCue_StairsDown: return kCue_LightStairsDown;
  case kCue_Chest: return kCue_LightChest;
  case kCue_Pot: return kCue_LightPot;
  case kCue_Switch: return kCue_LightSwitch;
  case kCue_Rupee: case kCue_Key: case kCue_Heart: case kCue_Magic: case kCue_Bombs: case kCue_Arrows: case kCue_Item: return kCue_LightPickup;
  }
  return 0;
}

// To the left and right by where it is, a little higher to the north and lower to the south, and quieter farther off.
static void Add(int cue, uint32 at, int dx, int dy) {
  if (s_waiting == kWaiting) return;
  Ping p = {at - s_clock, cue, dx / 80.0f, -dy / 16.0f, -6 * (abs(dx) + abs(dy)) / 90.0f};
  p.side = p.side < -1 ? -1 : p.side > 1 ? 1 : p.side;
  p.pitch = p.pitch < -5 ? -5 : p.pitch > 5 ? 5 : p.pitch;
  s_pings[s_waiting++] = p;
}

static void Forget(void) {
  s_waiting = s_known_count = 0, s_way = -1, s_free_at = 0, s_row_at[0] = s_row_at[1] = 0;
}

// What comes first straight ahead of him, as far as the light shows, and how far off. 0 if the floor goes on.
static int Ahead(int way, int *distance) {
  int x = NavScan_LinkX(), y = NavScan_LinkY() + 2, floor = link_is_on_lower_level;
  for (int d = 12; d <= kReach; d += 4) {
    uint8 a = NavScan_Tile(x + kX[way] * d, y + kY[way] * d, floor);
    *distance = d;
    if (a == 0x20) return kCue_LightPit;
    if (a >= 1 && a <= 4 || a == 0x26 || a == 0x27 || a == 0x43 || a >= 0x10 && a <= 0x13 || a >= 0x18 && a <= 0x1B || a >= 0xF0) return kCue_LightWall;
  }
  return 0;
}

// Whether the lamp would show it, with a torch lit: the shape of its light, measured (docs/PATHFINDING.md, "Dark rooms").
static bool InReach(const NavThing *t, int way) {
  static const uint8 kHalfWidth[12] = {16, 26, 30, 34, 38, 42, 46, 47, 47, 47, 43, 34};  // from 16 pixels behind him on, every 8
  int dx = (int16)(t->x - NavScan_LinkX()), dy = (int16)(t->y - NavScan_LinkY());
  int on = dx * kX[way] + dy * kY[way], aside = abs(way < 2 ? dx : dy), k = (on + 20) >> 3;
  return k >= 0 && on <= kReach && aside <= kHalfWidth[k];
}

// The number of a thing in s_known, where it is remembered when it was last lit; -1 if there is no room left.
static int Known(const NavThing *t) {
  uint16 id = t->moves ? 0x8000 + t->key : (t->y >> 3 & 127) << 7 | (t->x >> 3 & 127);
  for (int i = 0; i < s_known_count; i++) if (s_known[i].id == id) return i;
  if (s_known_count == kThings) return -1;
  s_known[s_known_count].id = id, s_known[s_known_count].last = 0, s_known[s_known_count].lit = false;
  return s_known_count++;
}

typedef struct Hit { uint8 cue; int16 dx, dy; } Hit;
static int ByDistance(const void *a, const void *b) {
  const Hit *s = a, *t = b;
  return abs(s->dx) + abs(s->dy) - abs(t->dx) - abs(t->dy);
}

static void Things(int way, bool turned) {
  static NavThing t[kThings];
  static Hit hit[kThings];
  int n = NavScan_PlaceSprites(t, 40), hits = 0;
  n += NavScan_WholePlace(t + n, kThings - n);
  for (int i = 0; i < n; i++) {
    int cue = Sound(t[i].cue), k = cue ? Known(&t[i]) : -1;
    if (k < 0) continue;
    bool lit = NavScan_InSight(&t[i]) && (NavScan_InTheDark() || InReach(&t[i], way));
    int dx = (int16)(t[i].x - NavScan_LinkX()), dy = (int16)(t[i].y - NavScan_LinkY());
    bool is_new = !s_known[k].lit && (!s_known[k].last || s_clock - s_known[k].last > kAgain);
    if (lit && (turned ? dx * kX[way] + dy * kY[way] > 4 : is_new)) { Hit h = {cue, dx, dy}; hit[hits++] = h; }
    s_known[k].lit = lit;
    if (lit) s_known[k].last = s_clock;
  }
  if (!hits) return;
  qsort(hit, hits, sizeof(hit[0]), ByDistance);
  uint32 at = s_free_at > s_clock ? s_free_at : s_clock;
  uint8 told[kKinds];
  int kinds = 0;
  for (int i = 0; i < hits && kinds < kKinds; i++) {
    if (kinds && memchr(told, hit[i].cue, kinds)) continue;
    told[kinds++] = hit[i].cue;
    int row = hit[i].cue == kCue_LightPot ? 0 : hit[i].cue == kCue_LightPickup ? 1 : -1;
    if (row >= 0) {
      if (!turned && s_row_at[row] && s_clock - s_row_at[row] < kFlurry) continue;
      s_row_at[row] = s_clock;
    }
    Hit some[kOfAKind];  // the nearest, then from left to right
    int of = 0;
    for (int j = i; j < hits && of < kOfAKind; j++) {
      if (hit[j].cue != hit[i].cue) continue;
      int k = of++;
      while (k && some[k - 1].dx > hit[j].dx) some[k] = some[k - 1], k--;
      some[k] = hit[j];
    }
    for (int j = 0; j < of; j++) Add(hit[i].cue, at + j * kApart, some[j].dx, some[j].dy);
    at += (of - 1) * kApart + kNextKind;
  }
  s_free_at = at;
}

void Light_Tick(void) {
  static uint8 last_frame;
  uint8 passed = frame_counter - last_frame;
  if (!passed) return;  // paused
  last_frame = frame_counter;
  s_clock++;
  if (passed != 1 || s_room != dungeon_room_index) s_room = dungeon_room_index, Forget();  // a save state, or another room
  if (!g_access_config.light_volume || !Nav_Walking() || !NavScan_DarkRoom() || NavScan_InTheDark() && !hdr_dungeon_dark_with_lantern) {
    s_waiting = 0;
    return;
  }
  int way = link_direction_facing >> 1 & 3;
  if (way != s_way) s_way = way, s_faced = 0, s_waiting = 0, s_free_at = 0;  // what he has turned away from is of no use now
  if (s_faced <= kTurned) s_faced++;
  if (!Torches_Busy()) {
    if (s_faced >= kTurned) {  // else not yet
      bool turned = s_faced == kTurned;
      int far = 0, ahead = Ahead(way, &far);
      if (ahead != s_other) s_other = ahead, s_other_for = 0;
      s_other_for++;
      if (turned || ahead != s_ahead && s_other_for >= kSteady) {
        int d = ahead ? far : kReach;
        s_ahead = ahead;
        if (s_free_at < s_clock) s_free_at = s_clock;
        Add(ahead ? ahead : kCue_LightOpen, s_free_at, kX[way] * d, kY[way] * d);
        s_free_at += kNextKind;
      }
      if (turned || s_clock % 2 == 0) Things(way, turned);
    }
  } else if (s_faced >= kTurned) {
    s_faced = kTurned - 1;  // once the torch has been heard, he is told anew what is before him
  }
  int kept = 0;
  for (int i = 0; i < s_waiting; i++) {
    Ping p = s_pings[i];
    if (p.in-- > 0) { s_pings[kept++] = p; continue; }
    int k = g_light_played.count++ % 32;
    g_light_played.at[k].cue = p.cue, g_light_played.at[k].side = p.side, g_light_played.at[k].pitch = p.pitch, g_light_played.at[k].loudness = p.loudness;
    Cues_Play(p.cue, p.side, p.pitch, p.loudness);
  }
  s_waiting = kept;
}
