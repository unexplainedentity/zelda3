// Accessibility mod: says what Link has walked into, with every bump, also while he goes on pushing (the owner,
// 2026-12-31; at first only once until he had been a step away): "Pot 3.", "Person 2.", "Turtle statue.", "Wall."
//
// The game knows many things only as solid. Indoors artwork.c tells most of them by the way they are drawn. A wall is called
// one where that is sure; what can't be told apart yet, as outdoors, is an "Obstacle", never something it isn't. A block that can be pushed and the walls that a bomb opens are
// not given away: they are called what others that look like them are.
//
// This file only READS game memory.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "touch.h"
#include "access.h"
#include "artwork.h"
#include "nav_scan.h"
#include "pathfinder.h"
#include "speech.h"
#include "../variables.h"

enum {
  kOthersTime = 90,  // frames that other speech, such as the beacon's direction, gets before names may cut in again
  kLongName = 8,     // letters: a longer name isn't over by the next bump, so while he pushes it comes with every second one
};
enum { kGraveyard = 0x14 };  // the area; elsewhere the same value is a statue
enum { kHouse = 3 };      // main_tile_theme_index: the inside of a house, where shelves and barrels stand along the walls

static int s_speech = -1;       // Speech_Count after the last name
static int s_heard;             // and as it was a frame ago
static uint32 s_clock, s_other_at;  // when something else was last said
static bool s_one_waits;        // a name has been said since then

// The solid ground a tile belongs to, whether it goes on to the edge of its quarter of the room: then it is a wall, and
// otherwise something that stands in the room.
static bool IsWallTile(uint8 a) { return a >= 1 && a <= 4 || a == 0x26 || a == 0x43 || a >= 0x10 && a <= 0x13 || a >= 0x18 && a <= 0x1B; }
static bool ReachesEdge(int x, int y, int floor) {
  static uint8 done[64][64];
  static uint16 todo[64 * 64];
  int n = 0, left = x & ~511, top = y & ~511;
  memset(done, 0, sizeof(done));
  done[(y & 511) >> 3][(x & 511) >> 3] = 1, todo[n++] = ((y & 511) >> 3) * 64 + ((x & 511) >> 3);
  for (int i = 0; i < n; i++) {
    int r = todo[i] / 64, c = todo[i] % 64;
    if ((r & 31) == 0 || (r & 31) == 31 || (c & 31) == 0 || (c & 31) == 31) return true;
    for (int d = 0; d < 4; d++) {
      int r2 = r + (d == 0) - (d == 1), c2 = c + (d == 2) - (d == 3);
      if (done[r2][c2] || !IsWallTile(NavScan_Tile(left + c2 * 8 + 4, top + r2 * 8 + 4, floor))) continue;
      done[r2][c2] = 1, todo[n++] = r2 * 64 + c2;
    }
  }
  return false;
}

// What is solid at a place just beyond his body, NULL if nothing is.
static const char *Solid(int x, int y) {
  int floor = player_is_indoors && link_is_on_lower_level;
  uint8 a = NavScan_Tile(x, y, floor);
  if (!player_is_indoors) return a == 0x42 && overworld_screen_index == kGraveyard ? "Gravestone" : IsWallTile(a) && a != 4 || a == 0x27 || a == 0x42 || a == 0x46 ? "Obstacle" : NULL;
  if (a >= 0xF0) return "Wall";  // of the closed doors only those that look like wall are left here
  bool thing = a == 0x27 || a == 0x46 || a == 0x67 || a >= 0x6C && a <= 0x7F;
  if (a == 0x44) return "Spikes";
  if (!thing && !IsWallTile(a)) return NULL;
  const char *drawn = Artwork_Name(x, y, floor);
  if (drawn) return drawn;
  if (thing) return "Obstacle";
  if (a == 4 || a >= 0x10) return "Wall";
  return main_tile_theme_index != kHouse && ReachesEdge(x, y, floor) ? "Wall" : "Obstacle";
}

// Things that aren't part of the background. The statue that can be pushed is drawn exactly like those that can't. What stands
// behind the thrones and in the Sanctuary covers a way out, and the names don't tell that. "" for goods in a shop, which
// shops.c names, so that only the bump is heard.
static const char *SpriteBeside(int held) {
  NavThing t[16];
  int n = NavScan_InTheWay(t, 16), dx = held & 2 ? -1 : held & 1, dy = held & 8 ? -1 : (held & 4) >> 2;
  for (int i = 0; i < n; i++) {
    uint8 type = sprite_type[t[i].key - 1];
    const char *name = type == 0x1C ? "Knight statue" : type == 0x21 ? "Lever" : type == 0xEE ? "Ornament" : type == 0x73 && sprite_E[t[i].key - 1] == 2 ? "Golden panel" :
                       type == 0xB5 || type == 0xBB || type == 0xE9 ? "" : NULL;
    if (name && (!Artwork_TooDark() || NavScan_Shines(&t[i])) && abs((int16)(t[i].x - NavScan_LinkX() - dx * 8)) <= 12 + t[i].half_w && abs((int16)(t[i].y - NavScan_LinkY() - dy * 8)) <= 12 + t[i].half_h) return name;
  }
  return NULL;
}

static bool What(int held, char *s, int cap) {
  static const int8 kAlong[3] = {0, -6, 6};
  int d = held & 8 ? 0 : held & 4 ? 1 : held & 2 ? 2 : 3;
  bool unknown = false;
  for (int i = 0; i < 2; i++) {
    int dx = d == 2 ? -1 : d == 3, dy = d == 0 ? -1 : d == 1;
    if (Pathfinder_Beside(dx, dy, s, cap)) return true;
    for (int k = 0; k < 3; k++) {
      const char *what = Solid(NavScan_LinkX() + dx * 11 + (dx ? 0 : kAlong[k]), NavScan_LinkY() + dy * 11 + (dy ? 0 : kAlong[k]));
      // Without any light the screen is black, and a wall is as unseen as the rest (the owner, 2027-01-01).
      if (what && (Artwork_TooDark() || !strcmp(what, "Obstacle"))) { unknown = true; continue; }
      if (what) { snprintf(s, cap, "%s", what); return true; }
    }
    if (!(held & 12) || !(held & 3)) break;  // aslant: the other side
    d = held & 2 ? 2 : 3;
  }
  const char *what = SpriteBeside(held);
  if (!what && !unknown) what = SpriteBeside(0);  // or it touches him from another side
  if (!what && !unknown && player_is_indoors && player_on_somaria_platform) what = "Edge";  // of the platform that carries him
  snprintf(s, cap, "%s", what ? what : "Obstacle");
  return true;
}

bool Touch_SpokeLast(void) { return Speech_Count() == s_speech; }

void Touch_Tick(void) {
  s_clock++;
  if (Speech_Count() != s_heard && !Touch_SpokeLast()) s_other_at = s_clock, s_one_waits = false;
  s_heard = Speech_Count();
}

void Touch_Bumped(int held) {
  static uint32 last;
  static bool skipped;
  if (!g_access_config.touch_speech) return;
  static char before[40];
  char s[40], line[48];
  What(held, s, sizeof(s));
  if (!s[0]) return;
  bool pushing = s_clock - last <= 40 && !strcmp(s, before);  // the bump goes on by itself every 36 frames
  last = s_clock;
  strcpy(before, s);
  skipped = pushing && !skipped && strlen(s) > kLongName;
  if (skipped) return;
  // Behind other speech one name waits its turn, and no more: the next would cut it off. An older name is of no more use.
  bool others = s_clock - s_other_at < kOthersTime;
  if (others && s_one_waits) return;
  snprintf(line, sizeof(line), "%s.", s);
  Speech_Say(line, !others && Touch_SpokeLast() ? kSpeech_Interrupt : kSpeech_Queue);
  s_speech = Speech_Count();
  s_one_waits = true;
}
