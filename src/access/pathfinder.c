// Accessibility mod: the pathfinder (docs/PATHFINDING.md). The player steps through a list of things to go to,
// and a beacon leads to the one chosen, corner by corner, in words. route.c finds the way.
//
// The list holds everything in the area or room Link is in, whether he has seen it or not (the owner, 2026-12-31).
// Nothing hidden is in it: nav_scan.c leaves that out. In a dark room it holds only what the lamp or a
// lit torch shows, or has shown, and what they show for the first time is spoken (the owner, 2027-01-01).
//
// This file only READS game memory.
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "pathfinder.h"
#include "access.h"
#include "artwork.h"
#include "bump.h"
#include "cues.h"
#include "nav_scan.h"
#include "numbers.h"
#include "path_log.h"
#include "route.h"
#include "torches.h"
#include "touch.h"
#include "speech.h"
#include "../variables.h"

enum {
  kSquare = 16,
  kListMax = 200, kFoundMax = 700, kEdgesMax = 40,
  kListStays = 600,    // frames without a key before the list opens anew, on the closest thing
  kLookEvery = 4,      // frames between looks at what the lamp shows
  // What has come into sight is spoken of when nothing more has for a third of a second, or after a second; then not for
  // another second and a half, so that what he walks past comes in a few lines and not one by one.
  kNewsQuiet = 20, kNewsMost = 60, kNewsGap = 90,
  kAhead = 24,         // frames: how long before a corner the turn is told, where walking on would do him harm
  kAtCorner = 6,       // pixels beside a narrow way that the game itself puts right
  kNearCorner = 14,    // pixels: near enough to a corner to turn, in open ground
  kStrayed = 24,       // pixels off the way before it is worked out again
};

PathBeacon g_path_beacon;

static NavPlace s_place;  // where Link is
static int s_place_id = -1;

// ---------------------------------------------------------------------------
// The list

enum { kCat_All, kCat_Exits, kCat_Chests, kCat_People, kCat_Pots, kCat_Pickups, kCat_Bushes, kCat_Rocks, kCat_Other, kCat_Count };
static const char *const kCatNames[kCat_Count] = {"All", "Exits", "Chests", "People", "Pots", "Pickups", "Bushes", "Rocks", "Other"};

typedef PathThing Entry;
static Entry s_list[kListMax];
static int s_count, s_at, s_cat, s_list_place;
// The thing last said is gone, and no other has been said since: s_at is then the one after it, which the player hasn't
// heard of, so nothing may be done with it.
static bool s_lost;
static Entry s_lost_entry;
static uint32 s_clock, s_last_key;
static uint16 s_was_x, s_was_y;  // Link, a frame ago

// Marks for things of this room, by kind and number. Only kept for dark rooms. When he leaves one they are put by, and
// are there again when he comes back, until the game is closed or a save state is loaded (the owner, 2027-01-02).
typedef uint8 Marks[kThing_Peg + 1][32];
static Marks s_seen;  // has been in sight
static Marks s_known;  // the player knows of it: it has been spoken of, or he came in by it
static Marks s_news;  // has come into sight, and is to be spoken of
static uint32 s_news_first, s_news_last, s_news_at;  // when the first and the last of it came, and when he was last told
static bool s_came_in;
static bool Marked(Marks m, int cue, int num) { return m[cue][num >> 3] >> (num & 7) & 1; }
static void Mark(Marks m, int cue, int num) { m[cue][num >> 3] |= 1 << (num & 7); }
static void Unmark(Marks m, int cue, int num) { m[cue][num >> 3] &= ~(1 << (num & 7)); }
static struct { int place; Marks seen, known; } s_rooms[32];  // the game has 26 dark rooms
static int s_room_count;
static bool s_any_seen;  // in this room
// He comes into a place: what was seen in the one he leaves is put by, and what he saw here before is found again.
static void ChangeRoom(int from, int to) {
  int i = 0;
  while (i < s_room_count && s_rooms[i].place != from) i++;
  if (s_any_seen && i < countof(s_rooms)) {
    s_rooms[i].place = from, s_room_count = IntMax(s_room_count, i + 1);
    memcpy(s_rooms[i].seen, s_seen, sizeof(s_seen)), memcpy(s_rooms[i].known, s_known, sizeof(s_known));
  }
  memset(s_seen, 0, sizeof(s_seen)), memset(s_known, 0, sizeof(s_known)), memset(s_news, 0, sizeof(s_news));
  s_news_first = s_news_at = 0, s_came_in = true, s_any_seen = false;
  for (i = 0; i < s_room_count; i++)
    if (s_rooms[i].place == to) memcpy(s_seen, s_rooms[i].seen, sizeof(s_seen)), memcpy(s_known, s_rooms[i].known, sizeof(s_known)), s_any_seen = true;
}
static void ForgetRooms(void) {
  s_any_seen = false, s_room_count = 0;
  ChangeRoom(-1, -1);
}

static int Category(int cue) {
  switch (cue) {
  case kCue_None: case kCue_Door: case kCue_StairsUp: case kCue_StairsDown: return kCat_Exits;
  case kCue_Chest: return kCat_Chests;
  case kCue_Person: return kCat_People;
  case kCue_Pot: return kCat_Pots;
  case kCue_Bush: return kCat_Bushes;
  case kCue_Rock: return kCat_Rocks;
  case kCue_Rupee: case kCue_Key: case kCue_Item: case kCue_Heart: case kCue_Magic: case kCue_Bombs: case kCue_Arrows: return kCat_Pickups;
  }
  return kCat_Other;
}

static const char *Word(const Entry *e) {
  switch (e->t.cue) {
  case kCue_None: return "Way out";
  case kCue_Door: return "Door";
  case kCue_StairsUp: return "Stairs up";
  case kCue_StairsDown: return "Stairs down";
  case kCue_Chest: return "Chest";
  case kCue_Person: return "Person";
  case kCue_Pot: return "Pot";
  case kCue_Bush: return e->plural ? "Bushes" : "Bush";
  case kCue_Rock: return e->plural ? "Rocks" : "Rock";
  case kThing_Peg: return e->plural ? "Pegs" : "Peg";
  case kThing_Warp: return "Warp tile";
  case kCue_Sign: return "Sign";
  case kCue_Torch: return "Torch";
  case kCue_Switch: return "Switch";
  case kCue_Rupee: return "Rupee";
  case kCue_Key: return "Key";
  case kCue_Heart: return "Heart";
  case kCue_Magic: return "Magic jar";
  case kCue_Bombs: return "Bombs";
  case kCue_Arrows: return "Arrows";
  }
  return "Item";
}

// Its name, with its number if there is or was more than one: "Pot 4".
static const char *Name(const Entry *e) {
  static char s[32];
  if (!e->many) return Word(e);
  snprintf(s, sizeof(s), "%s %d", Word(e), e->num);
  return s;
}

// All things of its kind, for "No more pots."
static const char *Kind(const Entry *e) {
  switch (e->t.cue) {
  case kCue_None: return "ways out";
  case kCue_Door: return "doors";
  case kCue_StairsUp: return "stairs up";
  case kCue_StairsDown: return "stairs down";
  case kCue_Chest: return "chests";
  case kCue_Person: return "people";
  case kCue_Pot: return "pots";
  case kCue_Bush: return "bushes";
  case kCue_Rock: return "rocks";
  case kThing_Peg: return "pegs";
  case kThing_Warp: return "warp tiles";
  case kCue_Sign: return "signs";
  case kCue_Torch: return "torches";
  case kCue_Switch: return "switches";
  case kCue_Rupee: return "rupees";
  case kCue_Key: return "keys";
  case kCue_Heart: return "hearts";
  case kCue_Magic: return "magic jars";
  case kCue_Bombs: return "bombs";
  case kCue_Arrows: return "arrows";
  }
  return "items";
}

static int ByDistance(const void *a, const void *b) {
  const Entry *s = a, *t = b;
  return s->away < t->away ? -1 : s->away > t->away;
}

static NavThing s_found[kFoundMax];

// The things in the place, one by one: every pot, and every square of bushes or rocks. Another house in the same room is
// another place. The ways off the edge are not among them.
static int Collect(int quarters) {
  int n = NavScan_PlaceSprites(s_found, kFoundMax - kEdgesMax), kept = 0;
  n += NavScan_WholePlace(s_found + n, kFoundMax - kEdgesMax - n);
  n += NavScan_ToClear(s_found + n, kFoundMax - kEdgesMax - n);
  for (int i = 0; i < n; i++)
    if (quarters & 1 << ((s_found[i].y >> 8 & 1) * 2 + (s_found[i].x >> 8 & 1))) s_found[kept++] = s_found[i];
  return kept;
}

static uint8 s_num[kFoundMax];
static bool s_many[kFoundMax];

// As he comes in: everything gets its number, before he can lift or open anything.
static void ComeIn(void) {
  if (player_is_indoors && (uint8)cur_palace_index_x2 == 0xff) Route_Search(-1);  // to tell the houses of a room apart
  int quarters = Route_Quarters(), n = Collect(quarters);
  if (quarters == 15) n += NavScan_GoneForGood(s_found + n, 10);  // of a house's chests it isn't known in which one they are
  n += Route_AllEdges(s_found + n, kEdgesMax - 10);
  Numbers_Give(s_place.id, quarters, s_found, n, s_num, s_many);
}

// Several times a second in a dark room: remembers what is in sight.
static void LookAround(void) {
  int quarters = Route_Quarters(), n = Collect(quarters);
  Numbers_Give(s_place.id, quarters, s_found, n, s_num, s_many);
  // What an enemy drops takes the number of one that is gone, and is another thing all the same.
  static const uint8 kDropped[] = {kCue_Rupee, kCue_Key, kCue_Heart, kCue_Magic, kCue_Bombs, kCue_Arrows, kCue_Item};
  for (int k = 0; k < countof(kDropped); k++) {
    uint8 here[32] = {0};
    for (int i = 0; i < n; i++) if (s_found[i].cue == kDropped[k]) here[s_num[i] >> 3] |= 1 << (s_num[i] & 7);
    for (int i = 0; i < 32; i++) s_seen[kDropped[k]][i] &= here[i], s_known[kDropped[k]][i] &= here[i], s_news[kDropped[k]][i] &= here[i];
  }
  for (int i = 0; i < n; i++) {
    int cue = s_found[i].cue, num = s_num[i];
    if (s_came_in && Category(cue) == kCat_Exits && NavScan_Distance(&s_found[i]) < 3) Mark(s_known, cue, num);  // he has just come through it
    if (Marked(s_seen, cue, num) || !NavScan_InSight(&s_found[i])) continue;
    Mark(s_seen, cue, num), s_any_seen = true;
    if (Marked(s_known, cue, num)) continue;
    Mark(s_news, cue, num);
    s_news_last = s_clock;
    if (!s_news_first) s_news_first = s_clock;
  }
  s_came_in = false;
}

// Everything the list may hold now, into s_list. In no order. What has the same number is one thing in it: a clump of
// bushes, a shut door and the doorway behind it. It is where it is easiest to walk to.
static void Gather(void) {
  static int size[kListMax];  // in quarters of a bush, as a large rock is four squares
  s_place = NavScan_Place(), s_place_id = s_place.id;
  s_count = 0;
  s_list_place = s_place.id;
  Route_Search(-1);
  int quarters = Route_Quarters(), n = Collect(quarters);
  n += Route_Edges(s_found + n, kEdgesMax);
  Numbers_Give(s_place.id, quarters, s_found, n, s_num, s_many);
  for (int i = 0; i < n; i++) {
    const NavThing *t = &s_found[i];
    bool hidden = NavScan_DarkRoom() && !NavScan_InSight(t) && !(g_access_config.dark_list == kDarkList_Seen && Marked(s_seen, t->cue, s_num[i]));
    int at = 0, c = Route_Cost(t), quarter = NavScan_LargeRock(t) ? 1 : 4;
    float away = NavScan_Distance(t);
    while (at < s_count && (s_list[at].t.cue != t->cue || s_list[at].num != s_num[i])) at++;
    if (at == kListMax) continue;
    if (at < s_count) hidden = s_list[at].hidden &= hidden;  // one part of it in sight is enough
    if (at == s_count) {
      s_count++, size[at] = 0;
    } else if (c > s_list[at].cost || c == s_list[at].cost && away >= s_list[at].away) {
      size[at] += quarter;
      continue;
    }
    Entry e = {*t, Category(t->cue), s_num[i], s_many[i], false, c == kRoute_NoWay, hidden, away, c};
    s_list[at] = e, size[at] += quarter;
  }
  for (int i = 0; i < s_count; i++) s_list[i].plural = size[i] > 4;
}

bool Pathfinder_Beside(int dx, int dy, char *s, int cap) {
  int quarters = Route_Quarters(), n = Collect(quarters), best = -1, near = 9999;
  int x = NavScan_LinkX(), y = NavScan_LinkY(), floor = player_is_indoors && link_is_on_lower_level;
  for (int i = 0; i < n; i++) {
    const NavThing *t = &s_found[i];
    int tx = t->tiles ? (t->x0 + t->x1) / 2 : t->x, ty = t->tiles ? (t->y0 + t->y1) / 2 : t->y;
    int half_w = t->tiles ? (t->x1 - t->x0) / 2 + 4 : t->half_w, half_h = t->tiles ? (t->y1 - t->y0) / 2 + 4 : t->half_h;
    // How far it is ahead, and beside that line. People stop him before he touches them.
    int ahead = dx ? (int16)(tx - x) * dx - half_w - 8 : (int16)(ty - y) * dy - half_h - 8, room = t->moves ? 12 : 4;
    int aside = dx ? abs((int16)(ty - y)) - half_h : abs((int16)(tx - x)) - half_w;
    if (ahead < -10 || ahead > room || aside >= 7 || player_is_indoors && t->floor != floor || Category(t->cue) == kCat_Pickups) continue;
    if (IntMax(ahead, 0) + IntMax(aside, 0) < near) near = IntMax(ahead, 0) + IntMax(aside, 0), best = i;
  }
  if (best < 0) return false;
  if (Artwork_TooDark() && !NavScan_Shines(&s_found[best])) return snprintf(s, cap, "Obstacle"), true;  // the screen is black (the owner, 2027-01-01)
  Entry e = {s_found[best], 0, Numbers_Of(s_place.id, quarters, &s_found[best])};
  e.many = e.num != 0;
  if (Numbers_ByClump(e.t.cue)) {
    int size = 0;
    for (int i = 0; i < n; i++)
      if (s_found[i].cue == e.t.cue && Numbers_Of(s_place.id, quarters, &s_found[i]) == e.num) size += NavScan_LargeRock(&s_found[i]) ? 1 : 4;
    e.plural = size > 4;
  }
  snprintf(s, cap, "%s", Name(&e));
  return true;
}

const PathThing *Pathfinder_List(int *count) {
  Gather();
  *count = s_count;
  return s_list;
}

static void LogList(const char *why) {
  if (!PathLog_IsOn()) return;
  PathLog(s_clock, "list %s place %03X link %d,%d things %d", why, s_place.id, NavScan_LinkX() - s_place.x, NavScan_LinkY() - s_place.y, s_count);
  for (Entry *e = s_list; e != s_list + s_count; e++)
    PathLog(s_clock, "  %s at %d,%d half %d,%d tiles %d%s%s", Name(e), (int16)(e->t.x - s_place.x), (int16)(e->t.y - s_place.y), e->t.half_w, e->t.half_h, e->t.tiles, e->no_way ? " no way" : "", e->hidden ? " hidden" : "");
}

// The list is empty if nothing is in sight.
static void OpenList(void) {
  Gather();
  qsort(s_list, s_count, sizeof(s_list[0]), ByDistance);
  s_at = 0, s_cat = kCat_All, s_lost = false;
  LogList("opened");
  while (s_at < s_count && s_list[s_at].hidden) s_at++;
  if (s_at == s_count) s_at = s_count = 0;
}

static void SayNothing(void) { Speech_Say(NavScan_DarkRoom() ? "Nothing in sight." : "Nothing here.", kSpeech_Interrupt); }

// Whether an entry of the list as it was is the same thing as one found now.
static bool SameEntry(const Entry *a, const Entry *b) { return a->t.cue == b->t.cue && a->num == b->num; }

// Brings the list up to date before each key is answered, so that it never names what is gone: a pot lifted, a chest
// opened, a person who left. What is still there keeps its order, and what is new comes at the end. Returns false if
// the thing last said is gone; s_at is then the one after it. What the dark hides comes last, so that it counts as new
// once it is seen; but the thing last said keeps its place, for the beacon may still be wanted to where it was.
static bool Refresh(void) {
  static Entry was[kListMax], now[kListMax];
  static bool used[kListMax];
  int was_count = s_count, at = s_at, n = 0, new_at = -1, after = 0, cat = s_cat;
  memcpy(was, s_list, sizeof(Entry) * s_count);
  Gather();
  qsort(s_list, s_count, sizeof(s_list[0]), ByDistance);
  memset(used, 0, sizeof(used));
  for (int i = 0; i < was_count; i++) {
    int j = 0;
    while (j < s_count && (used[j] || !SameEntry(&was[i], &s_list[j]))) j++;
    if (i == at) after = n;
    if (was[i].hidden && i != at) continue;
    if (j == s_count) {
      PathLog(s_clock, "gone: %s at %d,%d", Name(&was[i]), (int16)(was[i].t.x - s_place.x), (int16)(was[i].t.y - s_place.y));
      continue;
    }
    if (i == at) new_at = n;
    used[j] = true;
    now[n++] = s_list[j];
  }
  for (int hidden = 0; hidden < 2; hidden++)
    for (int j = 0; j < s_count; j++) if (!used[j] && s_list[j].hidden == hidden) now[n++] = s_list[j];
  memcpy(s_list, now, sizeof(Entry) * n);
  s_count = n, s_cat = cat;
  s_at = new_at >= 0 ? new_at : n ? after % n : 0;
  return new_at >= 0;
}

// Refresh, and whether the thing last said is still there.
static bool Update(void) {
  Entry last = s_lost || !s_count ? s_lost_entry : s_list[s_at];
  if (!Refresh() && !s_lost) s_lost = true, s_lost_entry = last;
  return !s_lost;
}

// The one of a kind that is the shortest walk away, -1 if there are none: a pot may stand behind another.
static int ClosestOfKind(const Entry *e) {
  int best = -1;
  for (int i = 0; i < s_count; i++)
    if (!s_list[i].hidden && s_list[i].t.cue == e->t.cue && s_list[i].cat == e->cat && (best < 0 || s_list[i].cost < s_list[best].cost)) best = i;
  return best;
}

// People walk on: takes the place an entry's sprite has now. False if it is gone.
static bool Follow(NavThing *t) { return !t->moves || NavScan_Follow(t); }

static int AddWhere(char *s, int cap, const NavThing *t) {
  int dx = (int16)(t->x - NavScan_LinkX()), dy = (int16)(t->y - NavScan_LinkY());
  int x = (abs(dx) + 8) / kSquare, y = (abs(dy) + 8) / kSquare, n = 0;
  if (x) n += snprintf(s + n, cap - n, ", %d %s", x, dx < 0 ? "west" : "east");
  if (y) n += snprintf(s + n, cap - n, ", %d %s", y, dy < 0 ? "north" : "south");
  if (!x && !y) n += snprintf(s + n, cap - n, ", here");
  return n;
}

static bool InCategory(int i) { return !s_list[i].hidden && (s_cat == kCat_All || s_list[i].cat == s_cat); }

static void SayEntry(bool with_category) {
  char s[160];
  int n = 0, place = 0, all = 0;
  for (int i = 0; i < s_count; i++) if (InCategory(i)) all++, place += i <= s_at;
  Entry *e = &s_list[s_at];
  Follow(&e->t);
  if (with_category) n += snprintf(s, sizeof(s), "%s. ", kCatNames[s_cat]);
  n += snprintf(s + n, sizeof(s) - n, "%s", Name(e));
  n += AddWhere(s + n, sizeof(s) - n, &e->t);
  snprintf(s + n, sizeof(s) - n, "%s. %d of %d.", e->no_way ? ", not accessible" : "", place, all);
  Speech_Say(s, kSpeech_Interrupt);
  Mark(s_known, e->t.cue, e->num), Unmark(s_news, e->t.cue, e->num);
}

// What has come into sight for the first time. One thing, or two of different kinds, with where they are: "Torch 1, 4 west,
// 1 north." More of them only counted: "2 torches, 3 doors, pot."
static void SayNews(void) {
  static Entry news[kListMax];
  int quarters = Route_Quarters(), n = Collect(quarters), count = 0, len = 0;
  Numbers_Give(s_place.id, quarters, s_found, n, s_num, s_many);
  for (int i = 0; i < n; i++) {
    const NavThing *t = &s_found[i];
    int at = 0;
    if (!Marked(s_news, t->cue, s_num[i])) continue;
    while (at < count && (news[at].t.cue != t->cue || news[at].num != s_num[i])) at++;
    float away = NavScan_Distance(t);
    if (at == kListMax) continue;
    bool more = at < count;
    if (!more) count++;
    if (!more || away < news[at].away) { Entry e = {*t, Category(t->cue), s_num[i], s_many[i], false, false, false, away}; news[at] = e; }
    news[at].plural = more && Numbers_ByClump(t->cue);
    Mark(s_known, t->cue, s_num[i]);
  }
  memset(s_news, 0, sizeof(s_news));
  s_news_first = 0;
  if (!count || g_access_config.find_speech == kFindSpeech_Off || g_access_config.find_speech == kFindSpeech_Torch && NavScan_InTheDark()) return;
  s_news_at = s_clock;
  char s[256];
  if (count == 1 || count == 2 && news[0].t.cue != news[1].t.cue) {
    qsort(news, count, sizeof(news[0]), ByDistance);
    for (int i = 0; i < count; i++) {
      len += snprintf(s + len, sizeof(s) - len, "%s%s", i ? " " : "", Name(&news[i]));
      len += AddWhere(s + len, sizeof(s) - len, &news[i].t);
      len += snprintf(s + len, sizeof(s) - len, ".");
    }
  } else {
    static const uint8 kOrder[] = {kCue_Torch, kCue_Chest, kCue_Door, kCue_None, kCue_StairsUp, kCue_StairsDown, kCue_Person, kCue_Switch, kCue_Sign, kCue_Pot, kThing_Peg, kThing_Warp,
                                   kCue_Key, kCue_Heart, kCue_Magic, kCue_Bombs, kCue_Arrows, kCue_Rupee, kCue_Item};
    for (int k = 0; k < countof(kOrder); k++) {
      int of_it = 0;
      const Entry *one = NULL;
      for (int i = 0; i < count; i++) if (news[i].t.cue == kOrder[k]) of_it++, one = &news[i];
      if (!of_it || len > (int)sizeof(s) - 32) continue;
      if (len) len += snprintf(s + len, sizeof(s) - len, ", ");
      if (of_it > 1) { len += snprintf(s + len, sizeof(s) - len, "%d %s", of_it, Kind(one)); continue; }
      int from = len;
      len += snprintf(s + len, sizeof(s) - len, "%s", Word(one));
      if (from) s[from] += 'a' - 'A';
    }
    if (!len) return;
    snprintf(s + len, sizeof(s) - len, ".");
  }
  Speech_Say(s, kSpeech_Queue);
}

// True if the list had to be opened, which says its first entry.
static bool OpenIfOld(void) {
  bool old = !s_count || s_list_place != s_place_id || s_clock - s_last_key > kListStays;
  s_last_key = s_clock;
  if (!old) return false;
  OpenList();
  if (s_count) SayEntry(true);
  else SayNothing();
  return true;
}

static bool AnyInCategory(void) {
  for (int i = 0; i < s_count; i++) if (InCategory(i)) return true;
  return false;
}

static void SayEmpty(void) {
  int i = 0;
  while (i < s_count && s_list[i].hidden) i++;
  if (i == s_count && NavScan_DarkRoom()) SayNothing();
  else Speech_Say("Category empty.", kSpeech_Interrupt);
}
static const char *InSight(void) { return NavScan_DarkRoom() ? " in sight" : ""; }

static void Step(int by) {
  if (OpenIfOld()) return;
  bool there = Update();
  if (!AnyInCategory()) { SayEmpty(); return; }  // the last in it has gone
  s_lost = false;
  if (there || by < 0) s_at = (s_at + by + s_count) % s_count;  // if it is gone, the next one is already here
  while (!InCategory(s_at)) s_at = (s_at + by + s_count) % s_count;
  SayEntry(false);
}

static void ChangeCategory(int by) {
  if (OpenIfOld()) return;
  Update();
  for (int i = 0; i < kCat_Count; i++) {  // to one that has something in it
    s_cat = (s_cat + by + kCat_Count) % kCat_Count;
    for (int j = 0; j < s_count; j++)
      if (InCategory(j)) {  // the closest comes first
        s_at = j, s_lost = false;
        SayEntry(true);
        return;
      }
  }
  SayEmpty();
}

// ---------------------------------------------------------------------------
// The beacon

static Entry s_target;
static Route s_route;
static RoutePoint s_start, s_for;  // where the way began, and where the thing was then
static uint32 s_way_count;         // how many ways have been worked out
static int s_beacon_place;
static int s_leg;                // the corner being walked to
static int s_told;               // the one told to him: already the next, shortly before he gets there
static uint32 s_rethink;         // when the way may be worked out again
static int s_failed;
static int s_gone_for;           // frames the thing hasn't been found for
static int s_clear_ahead;         // frames until the same thing in the way may be said again
static uint16 s_last_x, s_last_y;

// How far it still is on foot, in squares.
static float Remaining(void) {
  float far = hypotf((int16)(s_route.at[s_leg].x - NavScan_LinkX()), (int16)(s_route.at[s_leg].y - NavScan_LinkY()));
  for (int i = s_leg; i + 1 < s_route.count; i++)
    far += hypotf((int16)(s_route.at[i + 1].x - s_route.at[i].x), (int16)(s_route.at[i + 1].y - s_route.at[i].y));
  return far / kSquare;
}

static void LogWay(const char *why) {
  if (!PathLog_IsOn()) return;
  char s[1400];
  int n = 0;
  for (int i = 0; i < s_route.count && n < (int)sizeof(s) - 32; i++)
    n += snprintf(s + n, sizeof(s) - n, " %d,%d%s", (int16)(s_route.at[i].x - s_place.x), (int16)(s_route.at[i].y - s_place.y), s_route.at[i].jump ? "j" : "");
  PathLog(s_clock, "way %s from %d,%d to %s at %d,%d, %.1f squares:%s", why, NavScan_LinkX() - s_place.x, NavScan_LinkY() - s_place.y, Name(&s_target),
          (int16)(s_target.t.x - s_place.x), (int16)(s_target.t.y - s_place.y), Remaining(), s);
}

// The words (Read, below).
enum {
  kReadEvery = 120,    // frames between two readings
  kReadStill = 20,     // standing still this long after walking: he waits for the next direction
  kReadStanding = 3,   // how often it is read again as he stands still, before it waits for him to move (the owner, 2026-12-31)
  kReadGap = 40,       // at least this long from one direction to another, so that each can be heard
  kReadSteady = 10,    // frames another direction must last before it is said, unless a corner was reached
  kReadBack = 30,      // and this long before the walk to a corner is told again, after the turn there was
  kReadGrace = 70,     // after a direction is said, the time to hear it and turn before he can be going wrong
  kReadWrong = 12,     // frames of walking another way: going wrong
  kSlightly = 16,      // pixels: less than this has no number, so that "1" is a whole square and not less. Of 12, 16 and 20, best
};
static const char *const kDirections[4] = {"North", "South", "West", "East"};
static struct { int way, x, y, speech, told, going; uint32 at; int bumps; bool small; } s_read;  // the last reading, and where he was then
static int s_walked = -1, s_walked_at; // the way he last walked, and when
static uint32 s_back_at;              // when another way was last looked for instead of sending him back
static int s_going = -1;              // the way he is walking, as s_read.way; -1 standing
static int s_other_way, s_other_for;  // another direction than the one said, and for how many frames
static int s_wrong_for;
static bool s_new_path;               // the way was worked out again since the last reading
static bool s_read_any;
static bool s_say_now, s_talked_over;
static int s_still_for;
static int s_stood;                   // readings since he stopped

// going: the way he is walking, or -1: of two ways as good, the one that goes on like that is taken.
static bool FindWay(int going) {
  Route_Search(going);
  if (!Route_To(&s_target.t, &s_route)) return false;
  RoutePoint here = {NavScan_LinkX(), NavScan_LinkY()}, thing = {s_target.t.x, s_target.t.y};
  s_start = here, s_for = thing;
  s_leg = s_told = s_read.told = 0;
  s_way_count++;
  return true;
}

static uint32 s_log_until;  // the log goes on for a while after the beacon is off, to see what the player does there
static void TurnOff(const char *why) {
  g_path_beacon.on = false;
  s_log_until = s_clock + 300;
  PathLog(s_clock, "off %s", why);
}

static void ReadStart(void);

static void Toggle(void) {
  if (g_path_beacon.on) {
    TurnOff("by the key");
    Speech_Say("Beacon off.", kSpeech_Interrupt);
    return;
  }
  char s[96];
  if (!s_count && !s_lost || s_list_place != s_place_id) OpenList();
  s_last_key = s_clock;
  if (!s_count && !s_lost) {
    SayNothing();
    return;
  }
  if (!Update()) {  // on to the closest of its kind, rather than to where it was
    int next = ClosestOfKind(&s_lost_entry);
    if (next < 0) {
      snprintf(s, sizeof(s), "No more %s%s.", Kind(&s_lost_entry), InSight());
      Speech_Say(s, kSpeech_Interrupt);
      return;
    }
    s_at = next, s_lost = false;
    int cat = s_list[next].cat;
    if (cat != kCat_Pots && cat != kCat_Pickups && cat != kCat_Chests && cat != kCat_Bushes && cat != kCat_Rocks) {  // one pot is as good as another, one door isn't
      SayEntry(false);
      return;
    }
  }
  s_target = s_list[s_at];
  bool found = Follow(&s_target.t) && FindWay(-1);
  if (found) LogWay("start");
  else PathLog(s_clock, "no way from %d,%d to %s at %d,%d", NavScan_LinkX() - s_place.x, NavScan_LinkY() - s_place.y, Name(&s_target), (int16)(s_target.t.x - s_place.x), (int16)(s_target.t.y - s_place.y));
  int n = snprintf(s, sizeof(s), found ? "Beacon on. %s" : "Not accessible. %s", Name(&s_target));
  if (!found) n += AddWhere(s + n, sizeof(s) - n, &s_target.t);  // else the first direction follows, and one place at a time is enough
  snprintf(s + n, sizeof(s) - n, ".");
  Speech_Say(s, kSpeech_Interrupt);
  if (!found) return;
  g_path_beacon.on = true;
  g_path_beacon.route = &s_route;
  s_beacon_place = s_place.id;
  s_failed = s_gone_for = 0;
  s_rethink = s_clock + 30;
  ReadStart();
}

static void Arrived(void) {
  TurnOff("arrived");
  g_path_beacon.arrived++;
  Cues_Play(kCue_Arrival, 0, 0, 0);
  Bump_Rest();
}

static bool Pickup(int cue) {
  return cue == kCue_Rupee || cue == kCue_Key || cue == kCue_Heart || cue == kCue_Magic || cue == kCue_Bombs || cue == kCue_Arrows;
}

// Beside a thing he can't stand on, says which way to face.
static void SayFacing(void) {
  int dx = (int16)(s_target.t.x - NavScan_LinkX()), dy = (int16)(s_target.t.y - NavScan_LinkY());
  int out_x = abs(dx) - s_target.t.half_w, out_y = abs(dy) - s_target.t.half_h;
  if (s_target.t.cue == kCue_None || Pickup(s_target.t.cue) || IntMax(out_x, out_y) < 4) return;  // on it
  char s[64];
  snprintf(s, sizeof(s), "%s, %s.", Name(&s_target), out_x > out_y ? dx < 0 ? "west" : "east" : dy < 0 ? "north" : "south");
  Speech_Say(s, kSpeech_Queue);
}

static int Sign(int v) { return v > 0 ? 1 : v < 0 ? -1 : 0; }

// Whether Link would be over a pit at this place, or run into a person or the like. The game helps him past the corner
// of a wall, but not past these.
static bool Danger(int x, int y) {
  if (Route_OverPit(x, y)) return true;
  NavThing t[16];
  int n = NavScan_InTheWay(t, 16);
  for (int i = 0; i < n; i++)
    if (abs((int16)(t[i].x - x)) < 8 + t[i].half_w && abs((int16)(t[i].y - y)) < 8 + t[i].half_h &&
        !(s_target.t.moves && t[i].key == s_target.t.key)) return true;
  return false;
}

// Whether he could be there without clearing anything away either.
static bool Free(int x, int y) { return Route_Fits(x, y) && !Route_ToClear(x, y) && !Danger(x, y); }

// Where Link will be some frames later if he walks on as he does. A turn is told at the corner itself, as he knows from
// the direction before which way it goes. It used to be told kAhead frames earlier everywhere: the owner then often
// stopped short of the corner and was told the rest of the walk again (the beacon log, 2026-12-31). It still is where
// walking on past the corner would do him harm.
static int s_x, s_y;
static void LookAhead(int frames) {
  static uint16 past_x[4], past_y[4];
  int x = NavScan_LinkX(), y = NavScan_LinkY(), i = s_clock & 3;
  int vx = (int16)(x - past_x[i]), vy = (int16)(y - past_y[i]);  // in 4 frames
  past_x[i] = x, past_y[i] = y;
  s_x = x, s_y = y;
  if (abs(vx) > 16 || abs(vy) > 16) return;  // not walking: he was put somewhere else
  vx = vx * frames / 4, vy = vy * frames / 4;
  for (int k = 1; k <= 4 && Route_Fits(x + vx * k / 4, y + vy * k / 4); k++) s_x = x + vx * k / 4, s_y = y + vy * k / 4;
}

// How far Link is from the straight walk between two points, in pixels.
static float Off(RoutePoint a, RoutePoint b) {
  float px = (int16)(NavScan_LinkX() - a.x), py = (int16)(NavScan_LinkY() - a.y), vx = (int16)(b.x - a.x), vy = (int16)(b.y - a.y);
  float len = vx * vx + vy * vy, k = len ? fmaxf(0, fminf(1, (px * vx + py * vy) / len)) : 0;
  return hypotf(px - k * vx, py - k * vy);
}

static bool Near(RoutePoint p, int by) { return abs((int16)(p.x - NavScan_LinkX())) <= by && abs((int16)(p.y - NavScan_LinkY())) <= by; }

// Whether he can turn at corner c towards the next one, n, from x, y. The game helps him round a corner he is less than half
// his width beside; in open ground more will do.
static bool CanTurn(RoutePoint c, RoutePoint n, int x, int y) {
  int nx = Sign((int16)(n.x - c.x)), ny = Sign((int16)(n.y - c.y)), dx = (int16)(x - c.x), dy = (int16)(y - c.y);
  if (nx && ny) return abs(dx) <= kAtCorner && abs(dy) <= kAtCorner;  // a jump aslant
  int beside = abs(nx ? dy : dx), along = nx ? dx * nx : dy * ny, leg = abs((int16)(n.x - c.x)) + abs((int16)(n.y - c.y));
  if (along < -kNearCorner || along > leg) return false;
  return beside <= kAtCorner || beside <= kNearCorner && !n.jump && Free(x + nx * 8, y + ny * 8) && Free(x + nx * 16, y + ny * 16);
}

// The direction from Link to a thing he can't stand on: 0 up, 1 down, 2 left, 3 right, as the game counts them.
static int Towards(const NavThing *t) {
  int dx = (int16)(t->x - NavScan_LinkX()), dy = (int16)(t->y - NavScan_LinkY());
  return abs(dy) - t->half_h >= abs(dx) - t->half_w ? dy < 0 ? 0 : 1 : dx < 0 ? 2 : 3;
}

// Whether the way ends beside the thing, facing it, not on it.
static bool Facing(void) {
  const NavThing *t = &s_target.t;
  RoutePoint end = s_route.at[s_route.count - 1];
  return t->cue != kCue_None && !Pickup(t->cue) && IntMax(abs((int16)(t->x - end.x)) - t->half_w, abs((int16)(t->y - end.y)) - t->half_h) - 8 > -4;
}

// Which way he has to step to stand squarely before a thing he faces: -1, 1, or 0 if he does. Half beside it, A misses.
// up_down: he faces it up or down, so the step is to the left or right.
static int SquareUp(const NavThing *t, bool up_down) {
  RoutePoint end = s_route.at[s_route.count - 1];
  int off = up_down ? (int16)(t->x - NavScan_LinkX()) : (int16)(t->y - NavScan_LinkY());
  int at_end = up_down ? (int16)(t->x - end.x) : (int16)(t->y - end.y);  // the best there is may be a little beside it
  int most = IntMax((up_down ? t->half_w : t->half_h) + (t->moves ? 2 : -2), abs(at_end) + 2);
  return abs(off) > most ? Sign(off) : 0;
}

// Link is where the way ends: on the thing, or against it and facing it, if he can't stand on it.
static bool AtEnd(void) {
  const NavThing *t = &s_target.t;
  RoutePoint end = s_route.at[s_route.count - 1];
  int ex = abs((int16)(end.x - NavScan_LinkX())), ey = abs((int16)(end.y - NavScan_LinkY()));
  int dx = (int16)(t->x - NavScan_LinkX()), dy = (int16)(t->y - NavScan_LinkY());
  if (Pickup(t->cue)) return false;  // only when he has got it
  if (t->cue == kCue_None) return IntMax(ex, ey) <= 20;
  int gap_x = abs(dx) - 8 - t->half_w, gap_y = abs(dy) - 8 - t->half_h, gap = IntMax(gap_x, gap_y), over = IntMin(gap_x, gap_y);
  if (!Facing()) return gap <= -8 || IntMax(ex, ey) <= kAtCorner + 1;
  if (link_direction_facing >> 1 != Towards(t)) return false;
  if ((t->cue == kCue_Chest || t->cue == kCue_Sign) && !t->moves && Towards(t) != 0) return false;  // opened and read only from below
  if (SquareUp(t, Towards(t) < 2)) return false;
  if (IntMax(ex, ey) <= kAtCorner + 1) return true;
  int end_gap = IntMax(abs((int16)(t->x - end.x)) - t->half_w, abs((int16)(t->y - end.y)) - t->half_h) - 8;
  if (IntMax(ex, ey) > 48) return false;  // on the far side of it, or of a wall
  // People, and goods on a counter, stop him before he touches them.
  return t->moves ? over <= -6 && gap <= IntMax(20, end_gap + 2) : over <= -10 && gap <= 3;
}

// ---------------------------------------------------------------------------
// The words: one direction at a time, and how many squares to go that way: "North, 4."

static bool TimeToTurn(void) { return s_read_any && s_clock - s_read.at <= kReadGrace; }

static void ReadStart(void) {
  s_read_any = s_new_path = s_say_now = s_talked_over = false;
  s_other_for = s_wrong_for = s_still_for = s_stood = 0;
}

static const char *const kWays[4] = {"north", "south", "west", "east"};

// Which way, and how far, as words, and which way after that, so that he knows the turn before he is there (the owner,
// 2026-12-31): "West 4 then north." way: 0 north, 1 south, 2 west, 3 east; 4 more for a jump. then: the same, or -1.
static void SayWay(int way, int pixels, int then, int then_pixels, bool interrupt) {
  char s[96];
  int n = s_new_path && s_read_any && way != s_read.way ? snprintf(s, sizeof(s), "New path. ") : 0;
  if (way >= 4) n += snprintf(s + n, sizeof(s) - n, "Jump %s", kWays[way - 4]);
  else if (pixels < kSlightly) n += snprintf(s + n, sizeof(s) - n, "Slightly %s", kWays[way]);
  else n += snprintf(s + n, sizeof(s) - n, "%s %d", kDirections[way], (pixels + 8) / kSquare);  // no comma: "South, 3 then west" was heard as "3 then west"
  if (then >= 0) n += snprintf(s + n, sizeof(s) - n, " then %s%s", then >= 4 ? "jump " : then_pixels < kSlightly ? "slightly " : "", kWays[then & 3]);
  snprintf(s + n, sizeof(s) - n, ".");
  Speech_Say(s, interrupt ? kSpeech_Interrupt : kSpeech_Queue);
  PathLog(s_clock, "said %s", s);
  s_read.way = way, s_read.x = NavScan_LinkX(), s_read.y = NavScan_LinkY(), s_read.at = s_clock, s_read.speech = Speech_Count(), s_read.bumps = g_bump_played.count;
  s_read.told = s_told, s_read.going = s_going, s_read.small = way < 4 && pixels < kSlightly;
  s_read_any = true, s_new_path = s_say_now = s_talked_over = false;
  s_other_for = s_wrong_for = 0;
}

// The way of a stretch, as s_read.way, and its length.
static int WayOf(RoutePoint a, RoutePoint b, int *pixels) {
  int dx = (int16)(b.x - a.x), dy = (int16)(b.y - a.y);
  *pixels = IntMax(abs(dx), abs(dy));
  return (abs(dx) > abs(dy) ? dx < 0 ? 2 : 3 : dy < 0 ? 0 : 1) + (b.jump ? 4 : 0);
}

// dx, dy: from Link to where he is to go now; slant: beside a narrow way, to the side and on at once;
// across: the walk there goes west or east.
static void Read(int dx, int dy, bool slant, bool across, RoutePoint to) {
  static uint16 was_x[8], was_y[8];  // of the last 8 frames: on stairs he doesn't move in every one
  int x = NavScan_LinkX(), y = NavScan_LinkY(), now = s_clock & 7;
  if (!s_read_any) for (int i = 0; i < 8; i++) was_x[i] = x, was_y[i] = y;
  int vx = (int16)(x - was_x[now]), vy = (int16)(y - was_y[now]);
  was_x[now] = x, was_y[now] = y;
  // One direction: beside a narrow way first to the side, else where it is farther.
  bool sideways = slant ? !across : dx && dy ? abs(dx) > abs(dy) : dx != 0;
  int way = sideways ? dx < 0 ? 2 : 3 : dy < 0 ? 0 : 1;
  int pixels = sideways ? abs((int16)(to.x - x)) : abs((int16)(to.y - y)), after = s_told + 1;
  // A step of a few pixels that isn't needed to get past anything is left out: the next stretch at once.
  if (abs((int16)(to.x - x)) < 12 && abs((int16)(to.y - y)) < 12 && !slant && !to.jump && s_told + 1 < s_route.count) {
    RoutePoint n = s_route.at[s_told + 1];
    int nx = Sign((int16)(n.x - to.x)), ny = Sign((int16)(n.y - to.y));
    if (!n.jump && !(nx && ny) && Free(x + nx * 8, y + ny * 8) && Free(x + nx * 16, y + ny * 16))
      way = nx ? nx < 0 ? 2 : 3 : ny < 0 ? 0 : 1, pixels = nx ? abs((int16)(n.x - x)) : abs((int16)(n.y - y)), sideways = nx != 0, after = s_told + 2;
  }
  if (to.jump && !slant && sideways == across) way += 4;
  if (!dx && !dy) return;
  // What comes after it: after a step to the side, the stretch he is on; else the next one.
  int then = -1, then_pixels = 0;
  if (sideways != across && after == s_told + 1) {
    then_pixels = across ? abs((int16)(to.x - x)) : abs((int16)(to.y - y));
    if (to.jump || then_pixels >= 12) then = (across ? (int16)(to.x - x) < 0 ? 2 : 3 : (int16)(to.y - y) < 0 ? 0 : 1) + (to.jump ? 4 : 0);
  } else if (after < s_route.count) {
    then = WayOf(s_route.at[after - 1], s_route.at[after], &then_pixels);
  }
  if (then == way || then == way - 4) then = -1;  // "Jump south then south."

  // The mod or the game has said something since: let it finish, a second and a half, then say the direction again.
  static uint32 busy_until;
  // The names of what he goes on bumping into don't put it off again and again.
  if (Speech_Count() != s_read.speech) {
    if (!s_talked_over || !Touch_SpokeLast()) busy_until = s_clock + 90;
    s_read.speech = Speech_Count(), s_talked_over = true;
  }
  bool busy = (int)(busy_until - s_clock) > 0;

  // Walking another way than the one said. If he was already walking that way when it was said, he gets the time to
  // hear it and turn; if he has set off that way since, he is wrong at once.
  s_going = !vx && !vy ? -1 : abs(vx) > abs(vy) ? vx < 0 ? 2 : 3 : vy < 0 ? 0 : 1;
  if (s_going >= 0) s_walked = s_going, s_walked_at = s_clock;
  static const int8 kX[4] = {0, 0, -1, 1}, kY[4] = {-1, 1, 0, 0};
  int said = s_read.way & 3, on = vx * kX[said] + vy * kY[said], aside = abs(said < 2 ? vx : vy);
  bool wrong = s_read_any && (on < 0 || aside > IntMax(on, 0) + 2) && !(TimeToTurn() && s_going == s_read.going);
  s_wrong_for = wrong ? s_wrong_for + 1 : IntMax(s_wrong_for - 2, 0);
  if (s_wrong_for >= kReadWrong && way < 4) {
    s_wrong_for = 0;
    if (FindWay(s_going)) {  // the way he is walking may do as well
      LogWay("wrong way");
      g_path_beacon.rerouted++;
      s_new_path = s_say_now = true;  // the next frame says it, by the new way
    }
    return;
  }

  s_still_for = vx || vy || joypad1H_last & 15 ? 0 : s_still_for + 1;  // pushing against something, he isn't waiting
  if (s_say_now) {
    SayWay(way, pixels, then, then_pixels, true);
    return;
  }
  if (!s_read_any || way != s_read.way) {
    if (way != s_other_way) s_other_way = way, s_other_for = 0;
    s_other_for++;
    // Straight back the way he has just come: is there a way on from here that is as good?
    if (s_read_any && way < 4 && way == (s_walked ^ 1) && s_clock - s_walked_at < 60 && s_clock - s_back_at > 60) {
      s_back_at = s_clock;
      if (FindWay(s_walked)) {
        LogWay("not back");
        g_path_beacon.rerouted++;
        return;
      }
    }
    // At a corner at once, and after a small step, which is soon too far. Else it must last, as he may only be brushing
    // past something. The corner was left out here at first, and every turn came a sixth of a second late.
    int lasting = s_told < s_read.told ? kReadBack : s_told > s_read.told || s_read.small || way >= 4 ? 0 : kReadSteady;
    if (!s_read_any || s_other_for >= lasting && s_clock - s_read.at >= kReadGap) SayWay(way, pixels, then, then_pixels, !busy);
    return;
  }
  s_other_for = 0;
  if (busy) return;
  uint32 since = s_clock - s_read.at;
  // To bump into something is to be on his way too: else the bumps used up what is said to him as he stands (the owner, 2026-12-31).
  bool moved = abs((int16)(x - s_read.x)) + abs((int16)(y - s_read.y)) >= 4 || g_bump_played.count != s_read.bumps;
  if (moved) s_stood = 0;
  if (wrong || s_stood >= kReadStanding) return;
  if (s_talked_over || since >= kReadEvery || moved && s_still_for >= kReadStill && !TimeToTurn()) {
    SayWay(way, pixels, then, then_pixels, true);
    s_stood = s_still_for ? s_stood + 1 : 0;
  }
}

static void TargetGone(void) {
  char s[64] = "Beacon off.";
  TurnOff("it is gone");
  Update();
  if (ClosestOfKind(&s_target) < 0) snprintf(s, sizeof(s), "No more %s%s. Beacon off.", Kind(&s_target), InSight());
  Speech_Say(s, kSpeech_Queue);
}

// The number of the pot he would touch there, 0 if it needs none.
static int PotNumber(int x, int y) {
  int n = NavScan_WholePlace(s_found, kFoundMax);
  for (int i = 0; i < n; i++)
    if (s_found[i].cue == kCue_Pot && abs((int16)(s_found[i].x - x)) < 16 && abs((int16)(s_found[i].y - y)) < 16) return Numbers_Of(s_place.id, Route_Quarters(), &s_found[i]);
  return 0;
}

static void Beacon(void) {
  if (s_place.id != s_beacon_place) {  // through a way out: the one chosen, or another
    bool there = s_target.cat == kCat_Exits && abs((int16)(s_target.t.x - s_last_x)) <= 40 + s_target.t.half_w && abs((int16)(s_target.t.y - s_last_y)) <= 40 + s_target.t.half_h;
    if (there) { Arrived(); return; }
    TurnOff("left the place");
    Speech_Say("Beacon off.", kSpeech_Queue);
    return;
  }
  // Once for each stretch: is there harm in walking on past its end?
  static int risk_leg = -1;
  static uint32 risk_way;
  static bool risky;
  if (risk_leg != s_leg || risk_way != s_way_count) {
    RoutePoint a = s_leg ? s_route.at[s_leg - 1] : s_start, b = s_route.at[s_leg];
    int dx = (int16)(b.x - a.x), dy = (int16)(b.y - a.y);
    risk_leg = s_leg, risk_way = s_way_count, risky = Route_Risky(b.x, b.y, abs(dx) > abs(dy) ? Sign(dx) : 0, abs(dx) > abs(dy) ? 0 : Sign(dy));
  }
  LookAhead(risky ? kAhead : 0);
  s_last_x = NavScan_LinkX(), s_last_y = NavScan_LinkY();
  if (link_auxiliary_state) return;  // in the air, or knocked back

  bool taken = Pickup(s_target.t.cue) && abs((int16)(s_target.t.x - NavScan_LinkX())) < 32 && abs((int16)(s_target.t.y - NavScan_LinkY())) < 32;  // if it is gone
  if (!Follow(&s_target.t)) {
    if (taken) Arrived(); else if (++s_gone_for >= 20) TargetGone();
    return;
  }
  s_gone_for = 0;
  if ((s_clock % 8 == 0 || taken) && !NavScan_StillThere(&s_target.t)) {
    if (taken) Arrived(); else TargetGone();
    return;
  }
  if (AtEnd()) {
    Arrived();
    SayFacing();
    return;
  }
  // He is past a corner when he is there himself. Where the next direction is told before that, for where he is about to
  // be, and he stops short of the corner instead, the rest of the walk there is told again.
  int told = s_told;
  while (s_leg < s_route.count - 1 && CanTurn(s_route.at[s_leg], s_route.at[s_leg + 1], NavScan_LinkX(), NavScan_LinkY())) s_leg++;
  s_told = s_leg;
  while (s_told < s_route.count - 1 && CanTurn(s_route.at[s_told], s_route.at[s_told + 1], s_x, s_y)) s_told++;
  if (told != s_told) {
    PathLog(s_clock, "corner %d of %d at %d,%d%s", s_told, s_route.count, NavScan_LinkX() - s_place.x, NavScan_LinkY() - s_place.y, s_told > told ? "" : " back");
  }

  RoutePoint start = s_leg ? s_route.at[s_leg - 1] : s_start;
  bool strayed = Off(start, s_route.at[s_leg]) > kStrayed && (!s_leg || Off(s_leg > 1 ? s_route.at[s_leg - 2] : s_start, start) > kStrayed);
  bool gone = s_target.t.moves && (abs((int16)(s_target.t.x - s_for.x)) > kSquare || abs((int16)(s_target.t.y - s_for.y)) > kSquare);
  bool shut = false;
  if (s_clock % 30 == 0)
    for (int i = s_leg; i + 1 < s_route.count && !shut; i++) shut = !Route_LegOpen(s_route.at[i], s_route.at[i + 1]);
  if (TimeToTurn()) strayed = false;  // told where to go, he may not have turned yet
  if ((strayed || gone || shut) && s_clock >= s_rethink) {
    s_rethink = s_clock + 30;
    if (FindWay(s_read.way & 3)) {
      LogWay(strayed ? "strayed" : gone ? "moved on" : "shut");
      g_path_beacon.rerouted++;
      s_failed = 0;
      s_new_path = true;
    } else if (++s_failed >= 6) {  // three seconds
      TurnOff("no way any more");
      Speech_Say("Not accessible. Beacon off.", kSpeech_Queue);
      return;
    }
  }

  if (s_told == s_leg) s_x = NavScan_LinkX(), s_y = NavScan_LinkY();  // words are for the walk he is on
  RoutePoint to = s_route.at[s_told];
  int dx = (int16)(to.x - s_x), dy = (int16)(to.y - s_y), far = abs(dx) + abs(dy);
  RoutePoint from = s_told ? s_route.at[s_told - 1] : s_start;
  bool slant = false, leg_across = abs((int16)(to.x - from.x)) > abs((int16)(to.y - from.y));
  if (!to.jump || to.x == from.x || to.y == from.y) {
    bool across = to.jump ? to.y == from.y : abs(dx) > abs(dy);
    int beside = abs(across ? dy : dx), ahead_x = s_x + (across ? Sign(dx) * 8 : 0), ahead_y = s_y + (across ? 0 : Sign(dy) * 8);
    // Beside a narrow way, against the wall: aslant, along the wall. Straight on again as soon as he is about to be
    // less than half his width beside it: from there the game slides him in, if only that direction is held (with two
    // held he runs past as often as not; measured, 2026-12-30). Past a pit or a person, first to the side only.
    int here_x = (int16)(to.x - NavScan_LinkX()), here_y = (int16)(to.y - NavScan_LinkY()), off = across ? here_y : here_x;
    int step_x = NavScan_LinkX() + (across ? Sign(here_x) * 8 : 0), step_y = NavScan_LinkY() + (across ? 0 : Sign(here_y) * 8);
    bool danger = Danger(ahead_x, ahead_y) || Danger(step_x, step_y);
    if (danger && beside > 1) { if (across) dx = 0; else dy = 0; }
    else if (abs(off) > kAtCorner && beside > kAtCorner && Sign(off) == Sign(across ? dy : dx) && (to.jump || !Free(step_x, step_y))) slant = true, leg_across = across, dx = Sign(here_x) * kSquare, dy = Sign(here_y) * kSquare;
    // Else straight on, however far beside the line he is, until the corner is near.
    else if (beside <= kAtCorner || Sign(off) != Sign(across ? dy : dx) || far - beside > kStrayed) { if (across) dy = 0; else dx = 0; }
  }
  // There, but not facing it yet.
  if (s_told == s_route.count - 1 && Facing() && Near(to, kAtCorner + 1)) {
    static const int8 kX[4] = {0, 0, -1, 1}, kY[4] = {-1, 1, 0, 0};
    int way = Towards(&s_target.t), step = SquareUp(&s_target.t, way < 2);
    dx = kX[way] * 8, dy = kY[way] * 8;
    if (step) dx = way < 2 ? step * 8 : 0, dy = way < 2 ? 0 : step * 8;
  }
  // A rupee set in the floor is taken only when the middle of his leading side comes over its tile, 8 pixels wide. So
  // first into line with it, then to it. If he is beside or over it and hasn't got it, a step back, to come in straight.
  if (s_told == s_route.count - 1 && Pickup(s_target.t.cue) && s_target.t.tiles) {
    static bool back;
    int rx = (int16)(s_target.t.x - NavScan_LinkX()), ry = (int16)(s_target.t.y - NavScan_LinkY()), most = IntMax(abs(rx), abs(ry));
    if (most < 15) back = true; else if (most > 20) back = false;
    if (back) {
      bool across = abs(rx) > abs(ry);
      int by = across ? rx > 0 ? -8 : 8 : ry > 0 ? -8 : 8;  // away from it
      if (!Free(NavScan_LinkX() + (across ? by : 0), NavScan_LinkY() + (across ? 0 : by))) by = -by;
      dx = across ? by : 0, dy = across ? 0 : by;
    } else if (most < 40) {
      bool across = abs(rx) > abs(ry);
      bool in_line = across ? (uint16)(NavScan_LinkY() + s_target.t.half_h - s_target.t.y) < 2 * s_target.t.half_h : NavScan_LinkX() >> 3 == s_target.t.x >> 3;
      if (in_line) { if (across) dx = rx, dy = 0; else dx = 0, dy = ry; }
      else {
        bool side = !across;  // into line; if something stops him there, such as a post, nearer to it first
        if (!Free(NavScan_LinkX() + (side ? Sign(rx) * 8 : 0), NavScan_LinkY() + (side ? 0 : Sign(ry) * 8))) side = !side;
        dx = side ? Sign(rx) * 8 : 0, dy = side ? 0 : Sign(ry) * 8;
      }
    }
  }
  // The way goes through something to cut, lift or smash: say so when he is up against it.
  int ahead_x = abs(dx) > abs(dy) ? Sign(dx) * 8 : 0, ahead_y = abs(dx) > abs(dy) ? 0 : Sign(dy) * 8;
  const char *what = Route_ToClear(NavScan_LinkX() + ahead_x, NavScan_LinkY() + ahead_y);
  for (int by = -3; by <= 3 && what; by += 6)  // only brushing its corner, the game slides him past
    if (!Route_ToClear(NavScan_LinkX() + ahead_x + (ahead_x ? 0 : by), NavScan_LinkY() + ahead_y + (ahead_x ? by : 0))) what = NULL;
  if (abs((int16)(s_target.t.x - NavScan_LinkX() - ahead_x)) < 8 + s_target.t.half_w && abs((int16)(s_target.t.y - NavScan_LinkY() - ahead_y)) < 8 + s_target.t.half_h)
    what = NULL;  // the thing itself
  if (!what) {
    if (s_clear_ahead) s_clear_ahead--;
  } else {
    if (!s_clear_ahead) {
      char s[48];
      int num = PotNumber(NavScan_LinkX() + ahead_x, NavScan_LinkY() + ahead_y);
      snprintf(s, sizeof(s), num && !strcmp(what, "Pot") ? "%s %d in the way." : "%s in the way.", what, num);
      PathLog(s_clock, "in the way: %s, at %d,%d", what, NavScan_LinkX() - s_place.x, NavScan_LinkY() - s_place.y);
      Speech_Say(s, kSpeech_Queue);
    }
    s_clear_ahead = 30;
  }
  g_path_beacon.dx = dx, g_path_beacon.dy = dy, g_path_beacon.leg = s_told, g_path_beacon.legs = s_route.count;
  Read(dx, dy, slant, leg_across, to);
}

// A line for the log six times a second, and what is around Link when he pushes and doesn't move.
static void Record(void) {
  static uint16 last_x, last_y;
  static int still;
  int held = joypad1H_last & 15, x = NavScan_LinkX(), y = NavScan_LinkY();
  still = held && x == last_x && y == last_y ? still + 1 : 0;
  last_x = x, last_y = y;
  if (still == 45) {
    PathLog(s_clock, "stuck at %d,%d", x - s_place.x, y - s_place.y);
    PathLog_Around(s_clock);
  }
  if (s_clock % 10 && still != 45) return;
  PathLog(s_clock, ". link %d,%d level %d held %s%s%s%s%s%s facing %d state %d carrying %02X %s %d,%d leg %d of %d", x - s_place.x, y - s_place.y, link_is_on_lower_level,
          held & 8 ? "U" : "", held & 4 ? "D" : "", held & 2 ? "L" : "", held & 1 ? "R" : "", joypad1L_last & 0x80 ? "a" : "", joypad1H_last & 0x80 ? "b" : "",
          link_direction_facing >> 1, link_player_handler_state, link_state_bits, g_path_beacon.on ? "to" : "off", g_path_beacon.dx, g_path_beacon.dy, s_leg + 1, s_route.count);
}

// ---------------------------------------------------------------------------

enum { kAsk_Next, kAsk_Previous, kAsk_NextCategory, kAsk_PreviousCategory, kAsk_Toggle, kAsk_Repeat };
static uint8 s_asked[8];
static int s_asked_count;

static void Ask(int what) { if (s_asked_count < countof(s_asked)) s_asked[s_asked_count++] = what; }
void Pathfinder_Step(int by) { Ask(by > 0 ? kAsk_Next : kAsk_Previous); }
void Pathfinder_Category(int by) { Ask(by > 0 ? kAsk_NextCategory : kAsk_PreviousCategory); }
void Pathfinder_Toggle(void) { Ask(kAsk_Toggle); }
void Pathfinder_Repeat(void) { Ask(kAsk_Repeat); }
void Pathfinder_Tick(void) {
  static uint8 last_frame, frame_before;
  int asked = s_asked_count;
  if ((uint8)(frame_counter - frame_before) > 1) ForgetRooms();  // a save state: what was seen belongs to another game
  frame_before = frame_counter;
  if (main_module_index <= 1) {  // the title or file select: another player's game may follow
    g_path_beacon.on = s_lost = false;
    s_count = 0;
    if (s_place_id >= 0) Numbers_Forget(), ForgetRooms();
    s_place_id = -1;
  }
  static bool walking;
  if (walking != Nav_Walking() && (g_path_beacon.on || s_clock < s_log_until)) PathLog(s_clock, walking ? "pause mode %02X/%02X" : "go on mode %02X/%02X", main_module_index, submodule_index);
  walking = Nav_Walking();
  if (!walking) {
    s_asked_count = 0;
    return;
  }
  if (frame_counter == last_frame && !asked) return;  // paused
  if (frame_counter != last_frame) s_clock++;
  last_frame = frame_counter;
  // Put somewhere else, by a warp tile or a save state: the list is no longer about where he is.
  // A ledge or stairs in a room carry him 57 pixels at most (route.c), and then the category stays.
  if (abs((int16)(NavScan_LinkX() - s_was_x)) > 80 || abs((int16)(NavScan_LinkY() - s_was_y)) > 80) s_count = 0, s_came_in = true;
  s_was_x = NavScan_LinkX(), s_was_y = NavScan_LinkY();
  s_place = NavScan_Place();
  if (s_place.id != s_place_id) ChangeRoom(s_place_id, s_place.id), s_place_id = s_place.id, ComeIn();
  if (s_clock % kLookEvery == 0 && NavScan_DarkRoom()) LookAround();
  // Not while the beacon leads: "Torch 1, 4 west, 1 north." would sound like a direction. It comes when he has arrived.
  if (s_news_first && !g_path_beacon.on && !Torches_Busy() && (s_clock - s_news_last >= kNewsQuiet || s_clock - s_news_first >= kNewsMost) && (!s_news_at || s_clock - s_news_at >= kNewsGap)) SayNews();
  for (int i = 0; i < asked; i++) {
    switch (s_asked[i]) {
    case kAsk_Next: Step(1); break;
    case kAsk_Previous: Step(-1); break;
    case kAsk_NextCategory: ChangeCategory(1); break;
    case kAsk_PreviousCategory: ChangeCategory(-1); break;
    case kAsk_Toggle: Toggle(); break;
    case kAsk_Repeat:
      if (g_path_beacon.on) s_say_now = true;  // Read says it, in this same frame
      else Speech_Say("No beacon active.", kSpeech_Interrupt);
      break;
    }
  }
  s_asked_count = 0;
  if (PathLog_IsOn() && (g_path_beacon.on || s_clock < s_log_until)) Record();
  if (g_path_beacon.on) Beacon();
}
