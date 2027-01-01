// The pathfinder, checked with the game's own code and no window or sound device (written 2026-12-30). Build and
// run it with windowless.ps1 -Program pathfinder. Modes:
//   chapter1 .. chapter13   Replays a chapter with the pathfinder on. Checks that the mod changes no game memory, and
//               that the route finder agrees with where Link really walked: every second and a half, whether it finds
//               a way from where he was to where he is.
//   place1 .. place13       Replays a chapter and checks the list: that it has everything to go to that is on screen, that who
//               it says is waiting somewhere is there when the game puts him there, and that it had the way Link leaves by.
//   numbers1 .. numbers13   Replays a chapter and checks the numbers: that no two things of a kind have the same, and that
//               a thing always has the same one. With "fresh" after it, all are forgotten whenever Link comes in somewhere, as
//               when the game is started anew each time.
//   follow1 .. follow13     Stops a chapter's replay in up to 24 places. In each, opens the list as a player does, starts
//               the beacon to each of the first things and walks Link at once to where the beacon leads, with the
//               enemies taken away. Counts how often he arrives.
//   read1 .. read13   The same by the words. He knows only what is said, and acts on it three quarters of a second after
//               it is said (45 frames; another number can follow the mode, and "nofinds" after it: FindSpeech = 0). He walks about as many squares as he was told, within
//               a tenth, then stops and waits. If nothing more is said for three seconds, he tries the same again. Told another
//               way as he walks, he lets go of the key as unevenly as the owner did (the beacon log, 2026-12-31).
//   trace3 5 2  Chapter 3, the 6th place, the 3rd thing: the way found, and where Link is every half second. Run follow3 first.
//               With "read" after it, by the words, and the details go to access_beacon.log.
//   keys        The keys and the controller's buttons through the port's own code, with the bindings in zelda3.ini.
//   tour        The steps the owner was given to try, at F1 to F5, with the keys, the enemies left alone, and prints what
//               is said. Writes access_beacon.log, for tools/beacon_log.py.
//   apart2 13   Chapter 2, the 14th place, a room of pots that stand apart: lifts them all. Run follow2 first.
//   dark        The list in a dark room, both ways (DarkList): F5, the room below it, F10 without the lamp, and with a
//               torch lit by the game and burnt out again. Needs the save states of nav_states.c in saves\.
//   time        How long opening the list and finding a way take, at those places.
//   say         At the places of nav_states.c, mode saves: prints the whole list, category by category. Needs those
//               save states in saves\.
// Run several chapters at once in separate output folders.
#include "windowless.h"
#include <math.h>
#include "src/access/access.h"
#include "src/access/bump.h"
#include "src/access/cues.h"
#include "src/access/numbers.h"
#include "src/access/path_log.h"
#include "src/access/pathfinder.h"
#include "src/access/route.h"
#include "src/player.h"
#include "src/misc.h"
#include "src/dungeon.h"

static int s_ok, s_bad, s_ticks, s_wrote;
static bool s_check;
static bool s_fresh;  // forgets the numbers at every place
static void ModTick(void) {
  static int place = -1;
  if (s_fresh && Nav_Walking() && NavScan_Place().id != place) place = NavScan_Place().id, Numbers_Forget();
  static uint8 ram[0x20000], sram[0x2000];
  if (s_check) memcpy(ram, g_ram, sizeof(ram)), memcpy(sram, g_zenv.sram, sizeof(sram));
  Pathfinder_Tick();
  Bump_Tick();
  s_ticks++;
  if (s_check && (memcmp(ram, g_ram, sizeof(ram)) || memcmp(sram, g_zenv.sram, sizeof(sram)))) s_wrote++;
}
static bool Expect(bool ok, const char *what) {
  if (ok) s_ok++; else s_bad++, printf("  WRONG: %s. Said: \"%s\"\n", what, s_said);
  return ok;
}
static bool OnFoot(void) {
  return Nav_Walking() && (link_player_handler_state == 0 || link_player_handler_state == 17) && !link_auxiliary_state && !player_on_somaria_platform && !link_is_in_deep_water;
}

// ---------------------------------------------------------------------------
// Against the replays

static int Chapter(int chapter) {
  s_check = true;
  SaveLoadSlot(kSaveLoad_Replay, 256 + chapter - 1);
  int frames = 0, from_place = -1, from_frame = 0, x = 0, y = 0, tried = 0, found = 0, shown = 0, far_round = 0, walked = 0, px = 0, py = 0;
  while (frames < 400000 && ZeldaRunFrame(0)) {
    ModTick(), frames++;
    walked += abs((int16)(link_x_coord - px)) + abs((int16)(link_y_coord - py)), px = link_x_coord, py = link_y_coord;
    if (!OnFoot()) { if (main_module_index != 7 && main_module_index != 9 || link_player_handler_state == 2 || link_player_handler_state == 5) from_place = -1; continue; }
    int place = NavScan_Place().id;
    if (from_place >= 0 && place == from_place && frames - from_frame < 90) continue;
    if (place == from_place) {
      NavThing here = {kCue_None, 0, NavScan_LinkX(), NavScan_LinkY(), 8, 8};
      int cost = Route_Cost(&here);
      tried++, found += cost != kRoute_NoWay;
      if (cost != kRoute_NoWay && cost > walked / 2 + 80) far_round++;
      if (cost == kRoute_NoWay && shown++ < 12)
        printf("no way: chapter %d frame %d place %03X from %d,%d to %d,%d level %d collision %d stairs kind %d\n", chapter, frames, place, x, y, link_x_coord & 1023, link_y_coord & 1023, link_is_on_lower_level, dung_hdr_collision, kind_of_in_room_staircase & 255);
    }
    Route_Search(-1);
    from_place = place, from_frame = frames, x = link_x_coord & 1023, y = link_y_coord & 1023, walked = 0;
  }
  printf("chapter %d: %d frames, %d walks, way found for %d, a much longer one for %d; ticks that changed game memory %d of %d\n", chapter, frames, tried, found, far_round, s_wrote, s_ticks);
  return s_wrote != 0;
}

// ---------------------------------------------------------------------------
// Following the beacon

static bool s_safe = true;
static void KeepSafe(void) {  // no enemies, no wounds
  if (!s_safe) return;
  NavThing t[kNavMax];
  int n = NavScan(t);
  for (int i = 0; i < n; i++)
    if (t[i].moves && t[i].cue > kCue_Item && !(t[i].cue >= kCue_Heart && t[i].cue <= kCue_Arrows)) sprite_state[t[i].key - 1] = 0;
  link_health_current = link_health_capacity;
}

// The buttons for a direction: two when it is well aslant.
static int Hold(float x, float y) {
  float most = fmaxf(fabsf(x), fabsf(y));
  if (most == 0) return 0;
  return (fabsf(x) > most * .4f ? x < 0 ? kLeft : kRight : 0) | (fabsf(y) > most * .4f ? y < 0 ? kUp : kDown : 0);
}

// Walks by the beacon; where he is stuck, tries A, then B, as a player would at a bush or a pot.
static bool s_reads;  // by what is said; else at once to where the beacon leads
static int s_late = 45;  // frames before he acts on what is said
static int s_idle;       // frames since he last got a square further
// How often a turn is told and then taken back: a way, another, and the first again, with nobody having walked on.
static int s_turns, s_taken_back, s_falls, s_fell;  // and pits fallen into, and by how many walks
static int s_reversed, s_small;  // sent straight back the way he came, and steps of less than a square
static bool s_told_way = true;
static void CountTurns(const char *line) {  // NULL: a new beacon
  static int way[2], leg[2];
  if (!line) { way[0] = way[1] = 0; return; }
  int now = strstr(line, "orth") ? 1 : strstr(line, "outh") ? 2 : strstr(line, "est") ? 3 : strstr(line, "ast") ? 4 : 0;
  if (!now || now == way[0]) return;
  s_turns++;
  s_reversed += way[0] && now != way[0] && (now + 1) / 2 == (way[0] + 1) / 2;
  s_small += strstr(line, "lightly") != NULL;
  if (now == way[1] && g_path_beacon.leg < leg[0]) s_taken_back++;
  way[1] = way[0], leg[1] = leg[0], way[0] = now, leg[0] = g_path_beacon.leg;
}
static bool Walk(int *frames) {
  int at_x = link_x_coord, at_y = link_y_coord;
  s_idle = 0;
  CountTurns(NULL);
  int stuck = 0, arrived = g_path_beacon.arrived;
  size_t heard = strlen(s_said);
  int early = 0, then = 0, clear = -1000, lines = s_lines - 1, due = -1, stop = -1, next = 0, next_for = 0, going = 0, going_for = 0;  // for the reader: what he heard, and does
  for (*frames = 0; *frames < 3600 && g_path_beacon.on; ++*frames) {
    int input = 0, x = link_x_coord, y = link_y_coord, dx = g_path_beacon.dx, dy = g_path_beacon.dy;
    if (Nav_Walking()) {
      input = Hold(dx, dy);
      if (s_reads) {
        static const char *const kWords[4] = {"orth", "outh", "west", "ast"};
        static const int kButtons[4] = {kUp, kDown, kLeft, kRight};
        if (s_lines != lines) {
          lines = s_lines;
          char first[256];  // without what comes after it: he waits to be told
          snprintf(first, sizeof(first), "%s", s_latest);
          // Now and then he takes the way after "then" after a square or so, as the owner did (the beacon log, 2026-12-31, 12:57).
          char *after = strstr(first, " then ");
          early = 0;
          if (after) {
            if (s_lines % 5 == 0) early = then = strstr(after, "north") ? kUp : strstr(after, "south") ? kDown : strstr(after, "west") ? kLeft : kRight;
            *after = 0;
          }
          if (heard <= strlen(s_said) && strstr(s_said + heard, " in the way") && *frames > clear + 120) clear = *frames + s_late;  // it may not be the last thing said
          heard = strlen(s_said);
          for (int i = 0; i < 4; i++) {
            const char *w = strstr(first, kWords[i]);
            if (!w && i == 2) w = strstr(first, "West");
            if (!w || strstr(first, " in the way") || due > *frames && next == kButtons[i]) continue;
            next = kButtons[i], next_for = strstr(first, "lightly") ? 7 : strpbrk(first, "0123456789") ? atoi(strpbrk(first, "0123456789")) * 16 * 2 / 3 * (90 + *frames * 7 % 21) / 100 : 90, due = *frames + s_late;
            // Told another way as he walks, he lets go, sooner or later, and then goes the new way. He knew which it would
            // be, so that is sooner than at first (the owner's log, 2026-12-31, 10:03).
            static const uint8 kLetGo[7] = {5, 19, 1, 26, 9, 2, 14}, kGo[7] = {32, 9, 40, 36, 3, 45, 32};
            if (going_for > 0 && going != next) stop = *frames + kLetGo[s_lines % 7], due = IntMax(stop, *frames + kGo[s_lines % 7]);
          }
          if (s_told_way && strstr("NSEWAJ", (char[2]){first[0], 0})) CountTurns(first);
        }
        if (stop == *frames) going_for = 0;
        if (due == *frames || going && going_for < -180) going = next, going_for = next_for;  // still not there: once more, as a person would
        if (early && due < *frames && going == next && going_for < next_for - 14) going = then, going_for = 30, early = 0;
        input = going_for > 0 ? going : 0;
        going_for--;
      }
      int since = *frames - clear;  // told that something is in the way: lifts it and throws it, then tries again
      if (s_reads && since >= 0 && since < 100) input = since < 12 ? next : since < 16 || since >= 62 && since < 66 ? kA : 0, going_for = since == 99 ? next_for : 0;
      else if (stuck > 12 && stuck % 20 < 4) input = stuck % 40 < 20 ? kA : 1;
    } else if (main_module_index == 14 && *frames % 20 < 3) {
      input = kA;
    }
    KeepSafe();
    bool falling = link_player_handler_state == 1;
    Run(input, 1);
    s_falls += !falling && link_player_handler_state == 1;
    s_idle++;
    if (abs((int16)(at_x - link_x_coord)) + abs((int16)(at_y - link_y_coord)) >= 16) at_x = link_x_coord, at_y = link_y_coord, s_idle = 0;
    stuck = Nav_Walking() && x == link_x_coord && y == link_y_coord && (!s_reads || input) ? stuck + 1 : 0;  // the reader may just be waiting
  }
  return g_path_beacon.arrived > arrived;
}

static int Follow(int chapter) {
  enum { kPlaces = 24, kThings = 6, kSlot = 200 };
  int taken = 0, frames = 0, last = -4000, last_place = -1;
  s_check = true;
  SaveLoadSlot(kSaveLoad_Replay, 256 + chapter - 1);
  for (; frames < 400000 && taken < kPlaces && ZeldaRunFrame(0); frames++) {
    ModTick();
    int place = NavScan_Place().id;
    if (frames - last < 900 || !OnFoot() || place == last_place) continue;
    SaveLoadSlot(kSaveLoad_Save, kSlot + taken++);
    last = frames, last_place = place;
  }
  static const int kBands[4] = {12, 25, 50, 9999};  // squares by the way
  int by_length[4][2] = {0};
  int tried = 0, arrived = 0, no_way = 0, all_frames = 0, all_rerouted = 0, pots = 0, pots_blocked = 0;
  for (int i = 0; i < taken; i++) {
    for (int k = 0; k < kThings; k++) {
      SaveLoadSlot(kSaveLoad_Load, kSlot + i);
      PatchCommand('l');
      int module = main_module_index; main_module_index = 0; ModTick(); main_module_index = module;  // the mod forgets the last place
      KeepSafe();
      Run(0, 12);
      if (!Nav_Walking()) break;
      char line[160];
      s_said[0] = 0; Pathfinder_Step(1); Run(0, 1);
      if (!strncmp(s_said, "Nothing", 7)) break;
      int all = atoi(strstr(s_said, " of ") + 4);
      if (k >= all) break;
      for (int j = 0; j < k; j++) { s_said[0] = 0; Pathfinder_Step(1); Run(0, 1); }
      snprintf(line, sizeof(line), "%s", s_said);
      int before = g_path_beacon.arrived;
      s_said[0] = 0; Pathfinder_Toggle(); Run(0, 1);
      if (!g_path_beacon.on && strncmp(s_said, "Beacon", 6)) { no_way++; printf("place %03X: %s -> %s\n", NavScan_Place().id, line, s_said); continue; }
      int place = NavScan_Place().id, x = link_x_coord & 1023, y = link_y_coord & 1023, took, rerouted = g_path_beacon.rerouted;
      int length = 0, band = 0;
      for (int j = 0, px = NavScan_LinkX(), py = NavScan_LinkY(); j < g_path_beacon.route->count; j++) {
        RoutePoint q = g_path_beacon.route->at[j];
        length += abs((int16)(q.x - px)) + abs((int16)(q.y - py)), px = q.x, py = q.y;
      }
      while (length / 16 > kBands[band]) band++;
      int falls = s_falls;
      bool ok = Walk(&took) || g_path_beacon.arrived > before;
      s_fell += s_falls > falls;
      by_length[band][0]++, by_length[band][1] += ok;
      tried++, arrived += ok, all_frames += ok ? took : 0, all_rerouted += g_path_beacon.rerouted - rerouted;
      if (strstr(line, "Pot")) pots++;
      if (strstr(line, "Pot") && strstr(s_said, "Pot in the way")) pots_blocked++, printf("pot behind pot: chapter %d state %d thing %d place %03X from %d,%d: %s %s\n", chapter, i, k, place, x, y, line, ok ? "arrived" : "not there");
      if (!ok) printf("%d squares, idle for %d: ", length / 16, s_idle);
      if (!ok) printf("NOT THERE: chapter %d state %d place %03X from %d,%d: %s Now at %d,%d, beacon %d,%d leg %d of %d, %d frames, rerouted %d, state %d, module %02X/%02X, item %d, picture %d, said \"... %s\"\n", chapter, i, place, x, y, line, link_x_coord & 1023, link_y_coord & 1023, g_path_beacon.dx, g_path_beacon.dy, g_path_beacon.leg + 1, g_path_beacon.legs, took, g_path_beacon.rerouted - rerouted, link_player_handler_state, main_module_index, submodule_index, link_state_bits, link_is_bunny_mirror, strlen(s_said) > 90 ? s_said + strlen(s_said) - 90 : s_said);
      g_path_beacon.on = false;
    }
  }
  printf("reversed %d, small %d\n", s_reversed, s_small);
  printf("turns told %d, taken back %d, fell into a pit %d times in %d walks\n", s_turns, s_taken_back, s_falls, s_fell);
  printf("by length:"); for (int i = 0; i < 4; i++) printf(" %d/%d", by_length[i][1], by_length[i][0]); printf("\n");
  printf("chapter %d: %d places, %d beacons followed, arrived %d; no way for %d; ticks that changed game memory %d of %d; %d seconds of walking, way worked out again %d times; pots %d, others in the way %d\n", chapter, taken, tried, arrived, no_way, s_wrote, s_ticks, all_frames / 60, all_rerouted, pots, pots_blocked);
  return s_wrote != 0;
}

// ---------------------------------------------------------------------------

// The list, against real play.
static bool ToGoTo(int cue) {
  return cue == kCue_Person || cue == kCue_Chest || cue == kCue_Sign || cue == kCue_Switch || cue == kCue_Item || cue == kCue_Key || cue == kCue_Rupee || cue >= kCue_Heart && cue <= kCue_Arrows;
}
static int Places(int chapter) {
  static NavThing all[200], view[kNavMax], edges[40], tiles[200];
  static uint8 waited[0x1000];  // what was said to be waiting there
  int place = -1, looks = 0, missing = 0, met = 0, wrong = 0, left = 0, had = 0, n_edges = 0, n_tiles = 0, other = 0, other_seen = 0, visits = 0, most = 0, lx = 0, ly = 0;
  bool out = false;
  long sum = 0;
  s_check = true;
  SaveLoadSlot(kSaveLoad_Replay, 256 + chapter - 1);
  for (int f = 0; f < 400000 && ZeldaRunFrame(0); f++) {
    ModTick();
    if (out && main_module_index == 9 && submodule_index == 1) {  // off the edge of the area
      bool hit = false;
      for (int i = 0; i < n_edges; i++) hit |= abs((int16)(edges[i].key <= 2 ? edges[i].y - ly : edges[i].x - lx)) < 24;  // that side of the area
      left++, had += hit;
      if (!hit) printf("  left without it: frame %d place %03X at %d,%d\n", f, place, lx, ly);
      out = false;
    }
    if (!Nav_Walking()) continue;
    lx = NavScan_LinkX(), ly = NavScan_LinkY();
    NavPlace p = NavScan_Place();
    if (p.id != place) place = p.id, visits++, memset(waited, 0, sizeof(waited)), looks = 0;
    if (looks++ % 15) continue;
    int n = NavScan_PlaceSprites(all, countof(all)), v = NavScan(view), count = 0;
    for (int i = 0; i < v; i++) {
      if (!view[i].moves || !ToGoTo(view[i].cue)) continue;
      bool in = false;
      for (int j = 0; j < n && !in; j++) in = NavScan_SameSprite(&view[i], &all[j]);
      if (!in) missing++, printf("  on screen, not in the list: frame %d place %03X cue %s\n", f, place, CueBank_Name(view[i].cue));
    }
    for (int j = 0; j < n; j++) {
      if (player_is_indoors || all[j].id >= countof(waited)) continue;
      if (!all[j].key) waited[all[j].id] = all[j].cue;
      else if (waited[all[j].id] && sprite_state[all[j].key - 1] >= 9) {
        met++;
        if (waited[all[j].id] != all[j].cue) wrong++, printf("  waiting as %s, came as %s: frame %d place %03X\n", CueBank_Name(waited[all[j].id]), CueBank_Name(all[j].cue), f, place);
        waited[all[j].id] = 0;
      }
    }
    for (int k = 0; !player_is_indoors && k < 16; k++)  // one that was to be there, and is hidden
      if (sprite_state[k] >= 9 && sprite_N_word[k] < countof(waited) && waited[sprite_N_word[k]]) {
        NavThing t = {waited[sprite_N_word[k]], 0, 0, 0}; t.moves = true, t.id = sprite_N_word[k];
        if (!NavScan_Follow(&t)) { wrong++, printf("  waiting as %s, isn't there: frame %d place %03X type %02X\n", CueBank_Name(waited[sprite_N_word[k]]), f, place, sprite_type[k]); waited[sprite_N_word[k]] = 0; }
      }
    if (looks % 60 != 1) continue;
    Route_Search(-1);
    n_edges = Route_Edges(edges, countof(edges)), out = !player_is_indoors;
    n_tiles = NavScan_WholePlace(tiles, countof(tiles));
    int quarters = Route_Quarters();
    for (int i = 0; i < n + n_tiles; i++) {
      NavThing *t = i < n ? &all[i] : &tiles[i - n];
      if (quarters & 1 << ((t->y >> 8 & 1) * 2 + (t->x >> 8 & 1))) { count++; continue; }
      other++;
      if (NavScan_CanSee(t->x, t->y)) other_seen++, printf("  left out, but on screen: frame %d place %03X %s at %d,%d\n", f, place, CueBank_Name(t->cue), t->x - p.x, t->y - p.y);
    }
    for (int i = 0; i < n_tiles; i++)
      for (int j = 0; j < i; j++)
        if (looks == 1 && tiles[i].cue == kCue_Door && tiles[j].cue == kCue_Door && abs((int16)(tiles[i].x - tiles[j].x)) + abs((int16)(tiles[i].y - tiles[j].y)) < 48)
          printf("  two doors: place %03X at %d,%d half %d,%d key %d floor %d tiles %d, and %d,%d half %d,%d key %d floor %d tiles %d\n", place, tiles[j].x - p.x, tiles[j].y - p.y, tiles[j].half_w, tiles[j].half_h, tiles[j].key, tiles[j].floor, tiles[j].tiles,
                 tiles[i].x - p.x, tiles[i].y - p.y, tiles[i].half_w, tiles[i].half_h, tiles[i].key, tiles[i].floor, tiles[i].tiles);
    if (looks == 1) sum += count + n_edges, most = IntMax(most, count + n_edges);
    if (looks == 1 && count > 40) { printf("  many: place %03X", place); for (int c = 0, m; c < kCue_Count; c++) { m = 0; for (int i = 0; i < n + n_tiles; i++) m += (i < n ? all[i] : tiles[i - n]).cue == c; if (m) printf(", %s %d", CueBank_Name(c), m); } printf("\n"); }
  }
  printf("chapter %d: %d visits, %.1f things on coming in, %d at most; %d on screen and missing; of those waiting further off %d came, %d not as said; the way he left by was there %d of %d times; %d things of other houses left out, %d of them on screen; ticks that changed game memory %d of %d\n",
         chapter, visits, sum / (float)visits, most, missing, met, wrong, had, left, other, other_seen, s_wrote, s_ticks);
  return missing || wrong || other_seen || had != left || s_wrote;
}

// The numbers, against real play.
typedef struct Had { uint16 place, x, y, id; uint8 cue, num, quarters; } Had;
static int Numbers(int chapter) {
  static Had had[40000];
  static NavThing t[800];
  static uint8 num[800];
  static bool many[800];
  int count = 0, place = -1, visits = 0, looks = 0, twice = 0, changed = 0, again = 0, moved = 0, by_cue[256] = {0}, most[256] = {0};
  s_check = true;
  SaveLoadSlot(kSaveLoad_Replay, 256 + chapter - 1);
  for (int f = 0; f < 400000 && ZeldaRunFrame(0); f++) {
    ModTick();
    if (!Nav_Walking()) continue;
    bool in = NavScan_Place().id != place;
    if (in) place = NavScan_Place().id, visits++, looks = 0;
    if (looks++ % 120) continue;
    int listed;
    const PathThing *list = Pathfinder_List(&listed);
    for (int i = 0; i < listed; i++)
      for (int j = 0; j < i; j++)
        if (list[i].t.cue == list[j].t.cue && list[i].num == list[j].num) twice++, printf("  twice %s %d in place %03X\n", CueBank_Name(list[i].t.cue < kCue_Count ? list[i].t.cue : 0), list[i].num, place);
    int quarters = Route_Quarters(), n = NavScan_PlaceSprites(t, 200), kept = 0;
    n += NavScan_WholePlace(t + n, 200), n += NavScan_ToClear(t + n, 300);
    for (int i = 0; i < n; i++) if (quarters & 1 << ((t[i].y >> 8 & 1) * 2 + (t[i].x >> 8 & 1)) && !(t[i].moves && t[i].id == kNavNoId)) t[kept++] = t[i];
    if (in && quarters == 15) kept += NavScan_GoneForGood(t + kept, 10);
    n = kept + Route_AllEdges(t + kept, 40);
    Numbers_Give(place, quarters, t, n, num, many);
    for (int i = 0; i < n; i++) {
      Had h = {place, t[i].tiles ? (t[i].x0 + t[i].x1) / 2 : t[i].x, t[i].tiles ? (t[i].y0 + t[i].y1) / 2 : t[i].y, t[i].moves ? t[i].id : t[i].cue ? kNavNoId : t[i].key, t[i].cue, num[i], quarters};
      if (t[i].moves) h.x = h.y = 0;
      if (!h.cue) h.x = t[i].x0, h.y = t[i].x1;
      if (h.cue == kCue_Chest && t[i].key >= 0x58) h.x = t[i].key, h.y = 0;
      most[h.cue] = IntMax(most[h.cue], h.num);
      int j = 0;
      while (j < count && !(had[j].place == h.place && had[j].cue == h.cue && had[j].x == h.x && had[j].y == h.y && had[j].id == h.id && had[j].quarters & h.quarters)) j++;
      if (j == count) { if (count < countof(had)) had[count++] = h; continue; }
      if (in) again++;
      if (had[j].num == h.num) continue;
      if (in) moved++, by_cue[h.cue]++, printf("  another number: place %03X cue %d at %d,%d was %d, now %d, frame %d\n", place, h.cue, h.x - NavScan_Place().x, h.y - NavScan_Place().y, had[j].num, h.num, f);
      else changed++, printf("  changed while there: place %03X cue %d was %d, now %d\n", place, h.cue, had[j].num, h.num);
      had[j].num = h.num;
    }
  }
  printf("chapter %d: %d visits, %d things numbered; the same number twice %d; changed while he was there %d; met again on coming back %d, with another number %d; most pots %d, clumps of bushes %d, of rocks %d; ticks that changed game memory %d of %d\n",
         chapter, visits, count, twice, changed, again, moved, most[kCue_Pot], most[kCue_Bush], most[kCue_Rock], s_wrote, s_ticks);
  return twice || changed || moved && !s_fresh || s_wrote;
}

static void Say(void) {
  static const char *const kNames[] = {"Link's house", "outside it", "the village", "a dungeon room", "a dark room"};
  for (int i = 0; i < countof(kNames); i++) {
    Load(i);
    Run(0, 20);
    printf("\nF%d, %s\n", i + 1, kNames[i]);
    s_said[0] = 0; Pathfinder_Step(1); Run(0, 1); printf("  %s\n", s_said);
    int all = strstr(s_said, " of ") ? atoi(strstr(s_said, " of ") + 4) : 0;
    for (int k = 1; k < all; k++) { s_said[0] = 0; Pathfinder_Step(1); Run(0, 1); printf("  %s\n", s_said); }
    for (int k = 0; k < 8; k++) { s_said[0] = 0; Pathfinder_Category(1); Run(0, 1); printf("  category: %s\n", s_said); if (!strncmp(s_said, "All", 3)) break; }
    s_said[0] = 0; Pathfinder_Toggle(); Run(0, 1); printf("  \\: %s\n", s_said);
    s_said[0] = 0; Pathfinder_Toggle(); Run(0, 1); printf("  \\: %s\n", s_said);
  }
}

static void Trace(int chapter, int state, int thing) {
  SaveLoadSlot(kSaveLoad_Load, 200 + state); PatchCommand('l'); KeepSafe(); Run(0, 12);
  for (int j = 0; j <= thing; j++) { s_said[0] = 0; Pathfinder_Step(1); Run(0, 1); }
  printf("%s\n", s_said); Pathfinder_Toggle(); Run(0, 1);
  if (!g_path_beacon.on) { printf("%s\n", s_said); return; }
  NavPlace p = NavScan_Place();
  for (int f = 0; f < 600 && g_path_beacon.on; f += 30) {
    printf("%4d: Link's middle at %d,%d level %d state %d, beacon %d,%d, worked out again %d, way", f, NavScan_LinkX() - p.x, NavScan_LinkY() - p.y, link_is_on_lower_level, link_player_handler_state, g_path_beacon.dx, g_path_beacon.dy, g_path_beacon.rerouted);
    for (int i = g_path_beacon.leg; i < g_path_beacon.route->count && i < g_path_beacon.leg + 6; i++) printf(" %d,%d%s", g_path_beacon.route->at[i].x - p.x, g_path_beacon.route->at[i].y - p.y, g_path_beacon.route->at[i].jump ? " jump" : "");
    printf("\n");
    for (int k = 0; k < 30 && g_path_beacon.on; k++) { int dx = g_path_beacon.dx, dy = g_path_beacon.dy; KeepSafe(); Run(!Nav_Walking() ? 0 : Hold(dx, dy), 1); }
  }
  printf("arrived %d, at %d,%d\n", g_path_beacon.arrived, NavScan_LinkX() - p.x, NavScan_LinkY() - p.y);
}

static void Time(void) {
  double tick = 1000.0 / SDL_GetPerformanceFrequency();
  for (int i = 0; i < 5; i++) {
    Load(i); Run(0, 20);
    Uint64 a = SDL_GetPerformanceCounter();
    for (int k = 0; k < 50; k++) Route_Search(-1);
    Uint64 b = SDL_GetPerformanceCounter();
    double worst = 0;
    Numbers_Forget();
    int place = main_module_index; main_module_index = 0; Pathfinder_Tick(); main_module_index = place;
    frame_counter++;
    Uint64 d = SDL_GetPerformanceCounter(); Pathfinder_Tick(); double in = (SDL_GetPerformanceCounter() - d) * tick;
    for (int k = 0; k < 20; k++) { Run(0, 620); Uint64 c = SDL_GetPerformanceCounter(); Pathfinder_Step(1); Pathfinder_Tick(); double ms = (SDL_GetPerformanceCounter() - c) * tick; if (ms > worst) worst = ms; }
    printf("F%d: a search %.2f ms, opening the list %.2f ms at most, numbering all on coming in %.2f ms\n", i + 1, (b - a) * tick / 50, worst, in);
  }
}

static void Key(int key, int mod, const char *what, const char *starts) {
  s_said[0] = 0;
  HandleInput(key, mod, true); Run(0, 1); HandleInput(key, mod, false); Run(0, 1);
  printf("  %s: %s\n", what, s_said);
  char text[96]; snprintf(text, sizeof(text), "%s says \"%s\"", what, starts);
  Expect(!strncmp(s_said, starts, strlen(starts)), text);
}

// Follows the beacon with the late walker, or not at all, and prints what was said meanwhile.
static void Go(const char *what) {
  int took;
  s_said[0] = 0;
  bool ok = Walk(&took);
  Run(0, 60);
  printf("    walks: %s after %.1f s. Said: \"%.200s\" (%s)\n", ok ? "arrived" : g_path_beacon.on ? "STILL ON ITS WAY" : "off", took / 60., s_said, what);
}
static void Press(int key, int mod, const char *name) {
  s_said[0] = 0;
  HandleInput(key, mod, true); Run(0, 1); HandleInput(key, mod, false); Run(0, 5);
  printf("  %s: %s\n", name, s_said);
}
// Lifts the pot the beacon has just led to, and throws it.
static void Lift(void) {
  const char *facing = strrchr(s_said, ',');  // "Pots, north."
  int face = !facing ? 0 : facing[2] == 'w' ? kLeft : facing[2] == 'n' ? kUp : facing[2] == 'e' ? kRight : kDown;
  Run(face, 12); Run(kA, 4); Run(0, 40);
  Expect(link_state_bits & 0x80, "the pot lifted");
  Run(kA, 4); Run(0, 60);
}
static bool Says(const char *what) { char text[80]; snprintf(text, sizeof(text), "\"%s\"", what); return Expect(!strcmp(s_said, what), text); }

// The three pots in Link's house, one after another: the beacon, then lifted and thrown. Then the chest. The keys are
// pressed at once, as the owner does: what is gone must never be named or led to.
static void Pots(void) {
  enum { kNext = SDLK_RIGHTBRACKET, kBeacon = SDLK_BACKSLASH };
  Load(0); Run(0, 20);
  printf("\nF1, the three pots\n");
  Press(kNext, 0, "]");
  Press(SDLK_LEFTBRACKET, KMOD_LSHIFT, "Left Shift + [");
  Expect(!strncmp(s_said, "Pots. Pot ", 10), "the pots");
  // The closest stands behind another, which is named; once it is gone, each is led to straight.
  for (int k = 0; k < 4; k++) {
    Press(kBeacon, 0, "\\");
    if (!g_path_beacon.on) break;
    Go("a pot");
    if (k) Expect(!strstr(s_said, "in the way"), "no other pot in the way");
    Lift();
  }
  Says("No more pots.");
  Press(kNext, 0, "]"); Says("Category empty.");
  Press(SDLK_LEFTBRACKET, 0, "["); Says("Category empty.");
  Press(kBeacon, 0, "\\"); Says("No more pots."); Expect(!g_path_beacon.on, "no beacon");
  for (int i = 0; i < 6; i++) { Press(kNext, KMOD_LSHIFT, "Left Shift + ]"); Expect(!strstr(s_said, "Pot"), "no pot"); if (!strncmp(s_said, "Chests", 6)) break; }
  Expect(!strncmp(s_said, "Chests. Chest", 13), "the chest");
  Press(kBeacon, 0, "\\"); Go("the chest");
  Run(kUp, 6); Run(0, 6); Run(kA, 4); Run(0, 200);
  for (int i = 0; i < 1200 && !Nav_Walking(); i++) Run(i % 20 < 3 ? kA : 0, 1);
  Run(0, 30);
  Press(kBeacon, 0, "\\"); Says("No more chests.");
  Press(kNext, 0, "]"); Says("Category empty.");
  Press(kNext, KMOD_LSHIFT, "Left Shift + ]"); Expect(!strstr(s_said, "Chest") && !strstr(s_said, "Pot"), "neither is named again");
}

// The rupees in the dark room, by the beacon key alone, until there are none.
static void Rupees(void) {
  Load(4); Run(0, 20);
  printf("\nF5, the rupees, without the enemies, and the room lit, so that the list has them all\n");
  dung_want_lights_out = 0;
  s_safe = true;
  Press(SDLK_RIGHTBRACKET, 0, "]");
  for (int i = 0; i < 6 && strncmp(s_said, "Pickups", 7); i++) Press(SDLK_RIGHTBRACKET, KMOD_LSHIFT, "Left Shift + ]");
  Expect(!strncmp(s_said, "Pickups. Rupee", 14), "the rupees");
  for (int k = 0; k < 40; k++) {
    Press(SDLK_BACKSLASH, 0, "\\");
    if (!strcmp(s_said, "No more rupees.")) break;
    if (!Expect(!strncmp(s_said, "Beacon on. Rupee", 16), "on to the next rupee")) break;
    if (g_path_beacon.on) Go("a rupee");
    if (!Expect(main_module_index != 0x12, "Link alive")) break;
  }
  s_safe = false;
  Says("No more rupees.");
  Press(SDLK_RIGHTBRACKET, 0, "]"); Says("Category empty.");
}

// Pots that stand apart: when one is lifted, the beacon goes on to the closest of the others.
static void Apart(int state) {
  SaveLoadSlot(kSaveLoad_Load, 200 + state); PatchCommand('l'); KeepSafe(); Run(0, 12);
  Press(SDLK_RIGHTBRACKET, 0, "]");
  Press(SDLK_LEFTBRACKET, KMOD_LSHIFT, "Left Shift + [");
  int all = strstr(s_said, " of ") ? atoi(strstr(s_said, " of ") + 4) : 0;
  Expect(!strncmp(s_said, "Pots. Pot ", 10) && all > 1, "several pots");
  for (int k = 0; k < all; k++) {
    Press(SDLK_BACKSLASH, 0, "\\");
    if (!Expect(!strncmp(s_said, "Beacon on. Pot", 14), "on to the next pot")) break;
    if (g_path_beacon.on) Go("a pot");
    Lift();
  }
  Press(SDLK_BACKSLASH, 0, "\\");
}

// Holds buttons and prints what is said meanwhile, with the time since they were pressed.
static void Hear(int buttons, int frames, const char *what) {
  printf("    %s:", what);
  for (int i = 0, lines = s_lines; i < frames; i++) {
    Run(buttons, 1);
    if (s_lines != lines) lines = s_lines, printf(" [%.1f s] %s", i / 60., s_latest);
  }
  printf("\n");
}

// What is said, and when.
static void Words(void) {
  enum { kNext = SDLK_RIGHTBRACKET, kBeacon = SDLK_BACKSLASH };
  printf("\nThe words, F3\n");
  Load(2); Run(0, 20);
  Press(kNext, 0, "]"); Press(kNext, KMOD_LSHIFT, "Left Shift + ]");
  Press(kBeacon, 0, "\\"); Expect(!strncmp(s_said, "Beacon on. Door 1. ", 19) && strpbrk(s_said, "0123456789"), "the first direction");
  Go("by the words");
  // The wrong way: down, when he is told anything else.
  Load(2); Run(0, 20); Press(kNext, 0, "]"); Press(kBeacon, 0, "\\");
  int before = s_lines;
  Hear(kDown, 60, "down for a second, against what was said"); Hear(kDown, 90, "and on");
  Expect(s_lines > before, "told that it is wrong");
  Press(kBeacon, 0, "\\"); Says("Beacon off.");
  // A long walk, for the reading every two seconds, slowly: he stops and goes.
  Load(1); Run(0, 20); Press(kNext, 0, "]"); Press(kNext, 0, "]"); Press(kNext, 0, "]");
  Press(kBeacon, 0, "\\"); Hear(0, 400, "standing still for 6.7 seconds");
  Hear(kLeft, 30, "left for half a second"); Hear(0, 200, "then standing");
  Press(kNext, 0, "]"); Hear(0, 200, "after another key has spoken");
  Press(kBeacon, 0, "\\");
  // A key held down says one thing, not thirty a second.
  before = s_lines;
  for (int i = 0; i < 30; i++) { HandleInput(kNext, 0, true); Run(0, 2); }
  HandleInput(kNext, 0, false);
  Expect(s_lines == before + 1, "a held key counts once");
}

static void Tour(void) {
  enum { kNext = SDLK_RIGHTBRACKET, kBefore = SDLK_LEFTBRACKET, kBeacon = SDLK_BACKSLASH };
  s_reads = true, s_safe = false;
  Words(), Pots(), Rupees();
  static const char *const kNames[] = {"F1, Link's house", "F2, outside it", "F3, the village", "F4, a dungeon room", "F5, a dark room"};
  for (int i = 0; i < 5; i++) {
    for (int k = 0; k < 7; k++) {  // each thing in turn, from the state afresh
      int module = main_module_index; main_module_index = 0; ModTick(); main_module_index = module;  // as if the game had just been started
      Load(i); Run(0, 20);
      printf("\n%s, thing %d\n", kNames[i], k + 1);
      Press(kNext, 0, "]");
      int all = strstr(s_said, " of ") ? atoi(strstr(s_said, " of ") + 4) : 0;
      if (k >= all) break;
      if (k == 0) {
        for (int j = 1; j <= all; j++) Press(kNext, 0, "]");
        for (int j = 0; j < 9; j++) { Press(kNext, KMOD_LSHIFT, "Left Shift + ]"); if (!strncmp(s_said, "All", 3)) break; }
      }
      for (int j = 0; j < k; j++) Press(kNext, 0, "]");
      Press(kBeacon, 0, "\\");
      if (g_path_beacon.on) Go(kNames[i]);
      if (g_path_beacon.on) Press(kBeacon, 0, "\\");
    }
  }
}

// Walks Link to a place in the room, with no enemies about, and lets go.
static void GoTo(int x, int y) {
  for (int f = 0; f < 900; f++) {
    int dx = x - (NavScan_LinkX() - NavScan_Place().x), dy = y - (NavScan_LinkY() - NavScan_Place().y);
    if (abs(dx) <= 1 && abs(dy) <= 1) break;
    for (int k = 0; k < 16; k++) sprite_state[k] = 0;
    Run(abs(dx) > 1 ? dx < 0 ? kLeft : kRight : dy < 0 ? kUp : kDown, 1);
  }
  Run(0, 8);
}
static void Tap(int way) { for (int k = 0; k < 16; k++) sprite_state[k] = 0; Run(way, 2); Run(0, 8); }
// The whole list, opened anew: how many things, and whether one is among them.
static int Whole(const char *what, char *all, int cap) {
  Run(0, 620);
  int n = 0, count = 1;
  for (all[0] = 0; n < count && n < 60; n++) {
    s_said[0] = 0; Pathfinder_Step(1); Run(0, 1);
    if (!strstr(s_said, " of ")) break;
    count = atoi(strstr(s_said, " of ") + 4);
    snprintf(all + strlen(all), cap - strlen(all), "%s ", s_said);
  }
  printf("  %s: %s\n", what, n ? all : s_said);
  return n;
}
static int Dark(void) {
  static char all[8192];
  s_check = true;
  g_access_config.find_speech = false;  // torch_rooms.c, mode finds, has that
  Expect(g_access_config.dark_list == kDarkList_Seen, "as it comes, all that has been seen"); g_access_config.dark_list = kDarkList_Now;
  Load(4); Run(0, 20); Run(kDown, 140); Run(0, 20);
  Expect(NavScan_InTheDark() && NavScan_LinkY() - NavScan_Place().y > 300, "in the lower half, in the dark");
  Key(SDLK_RIGHTBRACKET, 0, "facing south", "All. Door 2, 2 north. 1 of 1.");  // half of its near end is lit
  GoTo(360, 332); Tap(kRight); Tap(kDown);
  Key(SDLK_RIGHTBRACKET, 0, "further west, facing south", "Nothing in sight.");
  Key(SDLK_RIGHTBRACKET, KMOD_LSHIFT, "a category there", "Nothing in sight.");
  Key(SDLK_BACKSLASH, 0, "the beacon there, to what was said last", "Beacon on. Door 2."); Key(SDLK_BACKSLASH, 0, "and off", "Beacon off.");
  GoTo(384, 332); Tap(kLeft); Expect(Whole("facing west", all, sizeof(all)) == 1 && strstr(all, "Door 2"), "the door he came in by, alone");
  GoTo(320, 332); Expect(Whole("4 west", all, sizeof(all)) == 1 && strstr(all, "Torch 1, 4 west, 1 north"), "the first torch, alone");
  GoTo(256, 340); Tap(kLeft); GoTo(222, 340); Expect(Whole("past the torch", all, sizeof(all)) == 1 && strstr(all, "Pot"), "the pot, alone");
  GoTo(256, 340); GoTo(256, 408); Expect(Whole("the middle, south", all, sizeof(all)) == 1 && strstr(all, "Door 3, 4 south"), "the south door, alone");
  // What was said last stays the beacon's, though he has turned away.
  Key(SDLK_RIGHTBRACKET, 0, "]", "Door 3"); Tap(kLeft);
  Key(SDLK_BACKSLASH, 0, "the beacon, having turned away", "Beacon on. Door 3"); Key(SDLK_BACKSLASH, 0, "and off", "Beacon off.");
  Key(SDLK_RIGHTBRACKET, 0, "] having turned away", "Nothing in sight.");
  // The other way: all that has been in sight.
  g_access_config.dark_list = kDarkList_Seen;
  Expect(Whole("the same place, seen so far", all, sizeof(all)) == 6 && strstr(all, "Door 3, 4 south") && strstr(all, "Rupee 9") && strstr(all, "Rupee 16") && strstr(all, "Torch 1") && strstr(all, "Pot") && strstr(all, "Door 2"), "the four things seen, and the two rupees in the light where F5 starts");
  Expect(!strstr(all, "Torch 2") && !strstr(all, "Torch 3"), "not the torches in the corners");
  GoTo(256, 440); GoTo(276, 452); Tap(kRight);
  Key(SDLK_RIGHTBRACKET, 0, "] near the east corner", ""); Expect(Whole("there", all, sizeof(all)) == 7 && strstr(all, "Torch 3"), "the torch in the east corner is new");
  g_access_config.dark_list = kDarkList_Now;
  Expect(Whole("there, in sight now", all, sizeof(all)) == 1 && strstr(all, "Torch 3"), "that torch alone");
  // The game lights a torch: the whole room can be seen. Then it burns out.
  s_check = false; byte_7E0333 = 0xC2; Dungeon_LightTorch(); Run(0, 120); s_check = true;
  Expect(!NavScan_InTheDark() && dung_num_lit_torches == 1, "a torch is lit");
  int lit = Whole("one torch lit, in sight now", all, sizeof(all));
  Expect(lit >= 6 && strstr(all, "Torch 1") && strstr(all, "Torch 3") && strstr(all, "Door 3") && !strstr(all, "Rupee"), "what is on the screen, and nothing of the upper half");
  g_access_config.dark_list = kDarkList_Seen; lit = Whole("one torch lit, seen so far", all, sizeof(all));
  Expect(lit >= 8 && strstr(all, "Rupee 9") && !strstr(all, "Rupee 1,"), "and what has been seen before"); g_access_config.dark_list = kDarkList_Now;
  for (int f = 0; f < 1500 && dung_num_lit_torches; f++) Run(0, 1);
  Run(0, 120); Expect(NavScan_InTheDark(), "burnt out");
  Expect(Whole("burnt out", all, sizeof(all)) == 1, "the corner torch alone again");
  g_access_config.dark_list = kDarkList_Seen;
  Expect(Whole("burnt out, seen so far", all, sizeof(all)) == lit && strstr(all, "Torch 2") && !strstr(all, "Rupee 1,") && !strstr(all, "Rupee 10,"), "what was on the screen by the torch's light, the other corner too, but not the upper half");
  // F5 again is another visit.
  Load(4); Run(0, 20); Whole("F5 anew, seen so far", all, sizeof(all)); Expect(!strstr(all, "Torch") && !strstr(all, "Pot"), "nothing from the visit before");
  // And so it is when it is pressed close to where F5 starts.
  for (int f = 0; f < 60; f++) { for (int k = 0; k < 16; k++) sprite_state[k] = 0; Run(kUp, 1); }
  Run(0, 8); Expect(Whole("further up, by the lamp", all, sizeof(all)) >= 19 && strstr(all, "Rupee 1,"), "all the rupees");
  Load(4); Run(0, 20); Expect(Whole("F5 again from there", all, sizeof(all)) == 3, "only what the lamp shows where F5 starts");
  // A menu in between forgets nothing.
  for (int f = 0; f < 60; f++) { for (int k = 0; k < 16; k++) sprite_state[k] = 0; Run(kUp, 1); }
  Run(1 << 3, 2); Run(0, 90); Expect(main_module_index == 14, "the item menu"); Run(1 << 3, 2); Run(0, 90);
  Expect(Whole("after the item menu", all, sizeof(all)) >= 19, "still all the rupees");
  Load(4); Run(0, 20);
  // Out of one half into the other and back: still seen.
  Run(kDown, 140); Run(0, 20); Tap(kUp); Expect(Whole("down again", all, sizeof(all)) >= 1 && strstr(all, "Door"), "the door");
  // Out into another room and back: what he saw is remembered, and a save state forgets it.
  Load(4); Run(0, 20); for (int f = 0; f < 140; f++) { for (int k = 0; k < 16; k++) sprite_state[k] = 0; Run(kDown, 1); }
  GoTo(320, 332); GoTo(256, 340); Tap(kLeft); GoTo(222, 340); GoTo(256, 340); GoTo(256, 440);
  static char before[8192]; int had = Whole("before he leaves", before, sizeof(before)), here = NavScan_Place().id;
  Expect(strstr(before, "Torch 1") && strstr(before, "Pot") && strstr(before, "Door 3"), "the torch, the pot and the south door");
  for (int f = 0; f < 400 && NavScan_Place().id == here; f++) { for (int k = 0; k < 16; k++) sprite_state[k] = 0; link_health_current = link_health_capacity; Run(kDown, 1); }
  for (int f = 0; f < 120; f++) { for (int k = 0; k < 16; k++) sprite_state[k] = 0; Run(0, 1); }
  Expect(NavScan_Place().id != here && Nav_Walking(), "in the room to the south"); Whole("there", all, sizeof(all));
  for (int f = 0; f < 600 && NavScan_Place().id != here; f++) { for (int k = 0; k < 16; k++) sprite_state[k] = 0; link_health_current = link_health_capacity; Run(kUp, 1); }
  for (int f = 0; f < 120; f++) { for (int k = 0; k < 16; k++) sprite_state[k] = 0; Run(0, 1); }
  Expect(NavScan_Place().id == here && NavScan_InTheDark(), "back in the dark room");
  Expect(Whole("back again", all, sizeof(all)) >= had && strstr(all, "Torch 1") && strstr(all, "Pot") && !strstr(all, "Torch 2"), "all he had seen, and no more than that");
  Load(4); Run(0, 20); Expect(Whole("a save state after that", all, sizeof(all)) == 3, "only what the lamp shows where F5 starts");
  Load(9); Run(0, 20); Expect(NavScan_InTheDark(), "F10, dark");
  for (int seen = 1; seen >= 0; seen--) {
    g_access_config.dark_list = seen; Load(9); Run(0, 20); Whole(seen ? "F10, no lamp, seen so far" : "F10, no lamp, in sight now", all, sizeof(all));
    Expect(!strcmp(s_said, "Nothing in sight."), "nothing in sight without the lamp");
    Key(SDLK_BACKSLASH, 0, "the beacon there", "Nothing in sight."); Expect(!g_path_beacon.on, "no beacon to what he can't know of");
  }
  Load(0); Run(0, 20); Expect(Whole("F1, a room with light", all, sizeof(all)) > 3, "a room with light as ever");
  Expect(!s_wrote, "no game memory changed");
  // What looking around costs, in the dark room.
  Load(4); Run(0, 20);
  Uint64 a = SDL_GetPerformanceCounter(); double most = 0;
  for (int i = 0; i < 400; i++) { Uint64 b = SDL_GetPerformanceCounter(); frame_counter++; Pathfinder_Tick(); double ms = 1000.0 * (SDL_GetPerformanceCounter() - b) / SDL_GetPerformanceFrequency(); if (ms > most) most = ms; }
  printf("  looking around: %.3f ms a frame, at most %.3f\n", 1000.0 * (SDL_GetPerformanceCounter() - a) / SDL_GetPerformanceFrequency() / 400, most);
  printf("%d checks passed, %d failed\n", s_ok, s_bad);
  return s_bad != 0;
}

static int Keys(void) {
  Expect(g_access_config.log_beacon, "and the beacon's log on");
  Load(2); Run(0, 600);
  Expect(!g_bump_played.count && !*s_said, "ten seconds in the village: nothing sounds, and nothing is said");
  Load(0); Run(0, 20);
  Key(SDLK_RIGHTBRACKET, 0, "]", "All. ");
  Key(SDLK_RIGHTBRACKET, 0, "] again", "");
  Expect(strstr(s_said, " 2 of ") != NULL, "the second thing");
  Key(SDLK_LEFTBRACKET, 0, "[", ""); Expect(strstr(s_said, "1 of ") != NULL, "back to the first");
  Key(SDLK_LEFTBRACKET, 0, "[ again", ""); Expect(strstr(s_said, "1 of ") == NULL, "round to the last");
  Key(SDLK_RIGHTBRACKET, 0, "] once more", "Pot ");  // the closest first
  Key(SDLK_RIGHTBRACKET, KMOD_LSHIFT, "Left Shift + ]", "Exits. ");
  Key(SDLK_LEFTBRACKET, KMOD_LSHIFT, "Left Shift + [", "All. ");
  Key(SDLK_BACKSLASH, 0, "\\", "Beacon on. ");
  Key(SDLK_p, 0, "P", ""); Expect(strstr(s_said, " then ") && !strstr(s_said, "Beacon"), "P says the direction again");
  Key(SDLK_BACKSLASH, 0, "\\ again", "Beacon off.");
  Key(SDLK_p, 0, "P without a beacon", "No beacon active.");
  Run(0, 700);
  Key(SDLK_RIGHTBRACKET, 0, "] after 11 seconds", "All. ");
  // Arrow keys with Shift held for something else.
  HandleInput(SDLK_UP, 0, true); Expect(g_input1_state == kUp, "Up held");
  HandleInput(SDLK_LSHIFT, KMOD_LSHIFT, true); HandleInput(SDLK_RIGHTBRACKET, KMOD_LSHIFT, true); HandleInput(SDLK_RIGHTBRACKET, KMOD_LSHIFT, false);
  HandleInput(SDLK_UP, KMOD_LSHIFT, true); Expect(g_input1_state == kUp, "Up still held, and repeating");
  HandleInput(SDLK_UP, KMOD_LSHIFT, false); Expect(g_input1_state == 0, "Up let go with Shift held");
  HandleInput(SDLK_LEFT, KMOD_LSHIFT, true); Expect(g_input1_state == kLeft, "Left pressed with Shift held");
  HandleInput(SDLK_LSHIFT, 0, false); HandleInput(SDLK_LEFT, 0, false); Expect(g_input1_state == 0, "Left let go without it");
  HandleInput(SDLK_RSHIFT, KMOD_RSHIFT, true); Expect(g_input1_state == 1 << 2, "Right Shift is Select"); HandleInput(SDLK_RSHIFT, 0, false);
  Expect(g_input1_state == 0, "and let go");
  Expect(!FindCmdForSdlKey(SDLK_e, 0) && !FindCmdForSdlKey(SDLK_n, 0) && !FindCmdForSdlKey(SDLK_u, 0), "E, N and U are free");
  Expect(FindCmdForSdlKey(SDLK_p, 0) == kKeys_AccPathRepeat && FindCmdForSdlKey(SDLK_p, KMOD_LSHIFT) == kKeys_Pause && FindCmdForSdlKey(SDLK_p, KMOD_LCTRL) == kKeys_PauseDimmed, "P, Shift+P and Ctrl+P");
  Expect(FindCmdForSdlKey(SDLK_p, KMOD_LSHIFT) && FindCmdForSdlKey(SDLK_r, KMOD_LSHIFT), "Shift+P and Shift+R are still the port's");
  // The controller.
  int l2 = 1 << kGamepadBtn_L2;
  static const struct { int button, cmd; } kPad[] = {{kGamepadBtn_DpadDown, kKeys_AccPathNext}, {kGamepadBtn_DpadUp, kKeys_AccPathPrevious}, {kGamepadBtn_DpadRight, kKeys_AccPathNextCategory}, {kGamepadBtn_DpadLeft, kKeys_AccPathPreviousCategory}, {kGamepadBtn_X, kKeys_AccPathToggle}, {kGamepadBtn_R1, kKeys_AccPathRepeat}};
  for (int i = 0; i < countof(kPad); i++) Expect(FindCmdForGamepadButton(kPad[i].button, l2 | 1 << kPad[i].button) == kPad[i].cmd, "a button with the left trigger");
  printf("%d checks passed, %d failed\n", s_ok, s_bad);
  return s_bad != 0;
}

int main(int argc, char **argv) {
  const char *mode = argc > 1 ? argv[1] : "";
  if (!strcmp(mode, "keys") || !strcmp(mode, "dark") || !strcmp(mode, "tour") || !strncmp(mode, "apart", 5)) ParseConfigFile("zelda3.ini");
  StartGame();
  Cues_Init();
  if (!strncmp(mode, "chapter", 7)) return Chapter(atoi(mode + 7));
  if (!strncmp(mode, "follow", 6)) return Follow(atoi(mode + 6));
  if (!strncmp(mode, "place", 5)) return Places(atoi(mode + 5));
  if (!strncmp(mode, "numbers", 7)) return s_fresh = argc > 2, Numbers(atoi(mode + 7));
  if (argc > 2 && !strncmp(mode, "read", 4)) s_late = atoi(argv[2]);
  if (argc > 3 && !strcmp(argv[3], "nofinds")) g_access_config.find_speech = false;
  if (!strncmp(mode, "read", 4)) return s_reads = true, Follow(atoi(mode + 4));
  if (!strncmp(mode, "trace", 5) && argc > 4) {
    int took;
    s_reads = true, s_late = argc > 5 ? atoi(argv[5]) : 45;
    PathLog_Open(true);
    SaveLoadSlot(kSaveLoad_Load, 200 + atoi(argv[2])); PatchCommand('l'); KeepSafe(); Run(0, 12);
    for (int j = 0; j <= atoi(argv[3]); j++) { s_said[0] = 0; Pathfinder_Step(1); Run(0, 1); }
    Pathfinder_Toggle(); Run(0, 1);
    printf("%s: %d\n", s_said, Walk(&took));
    PathLog_Close();
    return 0;
  }
  if (!strncmp(mode, "trace", 5) && argc > 3) return Trace(atoi(mode + 5), atoi(argv[2]), atoi(argv[3])), 0;
  if (!strncmp(mode, "apart", 5) && argc > 2) return Apart(atoi(argv[2])), printf("%d checks passed, %d failed\n", s_ok, s_bad), s_bad != 0;
  if (!strcmp(mode, "keys")) return Keys();
  if (!strcmp(mode, "dark")) return Dark();
  if (!strcmp(mode, "say")) return Say(), 0;
  if (!strcmp(mode, "tour")) return PathLog_Open(true), Tour(), PathLog_Close(), printf("%d checks passed, %d failed\n", s_ok, s_bad), s_bad != 0;
  if (!strcmp(mode, "time")) return Time(), 0;
  return printf("modes: chapter1 to chapter13, place1 to place13, numbers1 to numbers13, follow1 to follow13, read1 to read13, trace1 to trace13, apart2, keys, dark, say, tour, time\n"), 1;
}
