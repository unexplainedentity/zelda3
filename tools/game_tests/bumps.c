// The sound of walking into something solid, checked with the game's own code and no window or sound device (written
// 2026-12-31). Build and run it with windowless.ps1 -Program bumps. Modes:
//   chapter1 .. chapter13   Replays a chapter: every bump has to have something solid beside Link on the side he walks
//               to, a tile, a person or the like, and whenever he pushes against a solid tile for a while there has to be one.
//               Checks that the mod changes no game memory.
//   names1 .. names13  Replays a chapter and counts the names said indoors, without their numbers. "Obstacle" has to be rare.
//   house       At F1: Link is put beside each piece of furniture in his house and walks into it; then the same in the dark.
//   dark        At F5 and F10, the dark room with the lamp and without it: left to the wall, then up into the railing.
//   touch       At F1 to F3: what is said of what he walks into, and when it is said again. Needs the same save states.
//   wall        At F1, Link's house: when it sounds as he walks into the wall, goes on, taps, slides along it, swings the sword
//               and arrives by the beacon. Needs the save states in saves\.
#include "windowless.h"
#include "src/access/access.h"
#include "src/access/bump.h"
#include "src/access/cues.h"
#include "src/access/nav_scan.h"
#include "src/access/pathfinder.h"
#include "src/access/route.h"
#include "src/player.h"

static int s_ok, s_bad, s_ticks, s_wrote;
static bool s_check;
static void ModTick(void) {
  static uint8 ram[0x20000], sram[0x2000];
  if (s_check) memcpy(ram, g_ram, sizeof(ram)), memcpy(sram, g_zenv.sram, sizeof(sram));
  Pathfinder_Tick();
  Bump_Tick();
  s_ticks++;
  if (s_check && (memcmp(ram, g_ram, sizeof(ram)) || memcmp(sram, g_zenv.sram, sizeof(sram)))) s_wrote++;
}
static void Expect(bool ok, const char *what) { if (ok) s_ok++; else s_bad++; printf("  %s: %s\n", ok ? "pass" : "WRONG", what); }

// What is solid just beyond his body on the side he walks to: 1 a tile, 2 a sprite, 0 nothing.
static int Beside(int held) {
  int x = NavScan_LinkX(), y = NavScan_LinkY();
  for (int d = 0; d < 4; d++) {
    if (!(held & 8 >> d)) continue;
    int dx = d == 2 ? -1 : d == 3, dy = d == 0 ? -1 : d == 1;
    bool ledge = false;  // not solid: he hops off it
    for (int k = 0; k < 2; k++) {
      uint8 a = NavScan_Tile(x + dx * 11 + (dx ? 0 : k * 14 - 7), y + dy * 11 + (dy ? 0 : k * 14 - 7), player_is_indoors && link_is_on_lower_level);
      ledge |= a >= 0x28 && a <= 0x2F && link_timer_jump_ledge < 19;
    }
    for (int by = 1; by <= 4 && !ledge; by++) if (!Route_Fits(x + dx * by, y + dy * by)) return 1;
    NavThing t[16];
    int n = NavScan_InTheWay(t, 16);
    for (int i = 0; i < n; i++)
      if (abs((int16)(t[i].x - x - dx * 8)) <= 12 + t[i].half_w && abs((int16)(t[i].y - y - dy * 8)) <= 12 + t[i].half_h) return 2;
    if (Route_ToClear(x + dx * 4, y + dy * 4)) return 1;
  }
  return 0;
}

static const char *Why(void) {  // what may hold him, and the sprites around
  static char s[400];
  int n = snprintf(s, sizeof(s), "vel %d,%d aux %d hurt %d item %02X mode %02X b %02X/%d run %d slide %d force %X transform %d sprites", (int8)link_actual_vel_x, (int8)link_actual_vel_y, link_auxiliary_state, link_incapacitated_timer, link_item_in_hand, link_position_mode, button_mask_b_y, button_b_frames, link_is_running, link_flag_moving, force_move_any_direction, link_is_transforming);
  for (int k = 0; k < 16; k++) if (sprite_state[k] && abs(Sprite_GetX(k) - link_x_coord) < 40 && abs(Sprite_GetY(k) - link_y_coord) < 40) n += snprintf(s + n, sizeof(s) - n, " %02X/%d at %d,%d", sprite_type[k], sprite_state[k], Sprite_GetX(k) - link_x_coord, Sprite_GetY(k) - link_y_coord);
  return s;
}

static int Chapter(int chapter) {
  int hop = 0, hops = 0, before_hop = 0, count = 0, sounded = -100, tile = 0, sprite = 0, nothing = 0, pushed = 0, missed = 0, shown = 0, still = 0, was = 0, lx = 0, ly = 0;
  s_check = true;
  SaveLoadSlot(kSaveLoad_Replay, 256 + chapter - 1);
  for (int f = 0; f < 400000 && ZeldaRunFrame(0); f++) {
    int before = g_bump_played.first;
    ModTick();
    int held = joypad1H_last & 15;
    // Off a ledge: he leans against its edge for a third of a second first, but nothing stops him there.
    bool hops_now = Nav_Walking() && (link_player_handler_state == 6 || link_player_handler_state >= 11 && link_player_handler_state <= 14) && link_auxiliary_state == 2;
    if (hops_now && !hop) hops++, before_hop += f - sounded <= 25;
    hop = hops_now;
    still = Nav_Walking() && held && held == was && link_x_coord == lx && link_y_coord == ly && !(joypad1H_last & 0xC0) && !(joypad1L_last & 0xC0) ? still + 1 : 0;
    was = held, lx = link_x_coord, ly = link_y_coord;
    if (g_bump_played.count != count) count = g_bump_played.count, sounded = f;
    if (still == 20 && Beside(held) == 1) {  // no button, a direction for a third of a second, and a wall
      pushed++;
      if (f - sounded > 40) { missed++; if (missed < 6) printf("  silent at a wall: chapter %d frame %d place %03X at %d,%d held %X state %d grab %02X carry %02X %s\n", chapter, f, NavScan_Place().id, lx & 1023, ly & 1023, held, link_player_handler_state, link_grabbing_wall, link_state_bits, Why()); }
    }
    if (g_bump_played.first == before) continue;
    int what = Beside(held);
    if (what == 1) tile++; else if (what == 2) sprite++; else if (nothing++, shown++ < 10)
      printf("  nothing there: chapter %d frame %d place %03X at %d,%d held %X drag %02X %s\n", chapter, f, NavScan_Place().id, lx & 1023, ly & 1023, held, bitmask_of_dragstate, Why());
  }
  printf("chapter %d: %d jumps off ledges, a bump just before %d of them\n", chapter, hops, before_hop);
  printf("chapter %d: %d bumps against tiles, %d against people and the like, %d with nothing found; pushed at a wall %d times, %d of them silent; %d with the repeats; ticks that changed game memory %d of %d\n",
         chapter, tile, sprite, nothing, pushed, missed, g_bump_played.count, s_wrote, s_ticks);
  return missed || before_hop || s_wrote;
}

static int Wall(void) {
  Load(0); Run(0, 20);
  int a = g_bump_played.count, at = -1, stop = -1, times[8], n = 0;
  for (int f = 0; f < 140; f++) {
    int y = link_y_coord, before = g_bump_played.count;
    Run(kUp, 1);
    if (f > 2 && stop < 0 && link_y_coord == y) stop = f;
    if (g_bump_played.count > before && n < 8) times[n++] = f;
  }
  printf("up into the wall: stopped at frame %d, bumps at", stop); for (int i = 0; i < n; i++) printf(" %d", times[i]); printf("\n");
  Expect(n == 4 && times[0] - stop <= 5 && times[1] - times[0] == 36, "one as he stops, then one every 0.6 seconds");
  a = g_bump_played.count; Run(0, 60); Expect(g_bump_played.count == a, "none once he lets go");
  for (int i = 0; i < 5; i++) Run(kUp, 6), Run(0, 6);
  Expect(g_bump_played.count == a + 5, "one for each tap");
  a = g_bump_played.count; Run(kUp | kRight, 20); Expect(g_bump_played.count == a, "none while he slides along it");
  a = g_bump_played.count; Run(kDown, 20); Expect(g_bump_played.count == a, "none walking away");
  Run(0, 10); a = g_bump_played.count;
  for (int i = 0; i < 4; i++) Run(1 | kDown, 4), Run(kDown, 3);
  Expect(g_bump_played.count == a, "none for the B button on open floor");
  // By the beacon to the chest: the arrival sound alone, although he goes on pushing.
  Load(0); Run(0, 20); Pathfinder_Step(1); Run(0, 2);
  for (int i = 0; i < 6 && strncmp(s_said, "Chests", 6); i++) s_said[0] = 0, Pathfinder_Category(1), Run(0, 2);
  Pathfinder_Toggle(); Run(0, 2);
  int arrived = g_path_beacon.arrived;
  for (int f = 0; f < 1500 && g_path_beacon.on; f++) {
    int dx = g_path_beacon.dx, dy = g_path_beacon.dy;
    Run(f % 200 > 190 ? kA : abs(dx) > abs(dy) ? dx < 0 ? kLeft : kRight : dy < 0 ? kUp : kDown, 1);
  }
  a = g_bump_played.count; Run(kUp, 60);
  Expect(g_path_beacon.arrived == arrived + 1 && g_bump_played.count == a, "none after the arrival sound while he goes on pushing");
  Run(0, 10); Run(kUp, 10); Expect(g_bump_played.count == a + 1, "one when he pushes again");
  printf("%d checks passed, %d failed\n", s_ok, s_bad);
  return s_bad != 0;
}

static uint8 Ahead(int aside) {  // the solid thing or floor before him, or a little to one side of that
  int d = link_direction_facing >> 1, dx = d == 2 ? -11 : d == 3 ? 11 : aside, dy = d == 0 ? -11 : d == 1 ? 11 : aside;
  return NavScan_Tile(NavScan_LinkX() + dx, NavScan_LinkY() + dy, link_is_on_lower_level);
}
static int Names(int chapter) {
  static struct { char s[40]; int n; } said[100];
  int kinds = 0, all = 0, obstacles = 0;
  g_access_config.touch_speech = true;
  SaveLoadSlot(kSaveLoad_Replay, 256 + chapter - 1);
  for (int f = 0; f < 400000 && ZeldaRunFrame(0); f++) {
    s_said[0] = 0;
    Bump_Tick();
    if (!s_said[0] || !player_is_indoors) continue;
    char w[40]; snprintf(w, sizeof(w), "%s", s_said);
    w[strcspn(w, ".0123456789")] = 0;
    for (int n = (int)strlen(w); n && w[n - 1] == ' ';) w[--n] = 0;
    int i = 0; while (i < kinds && strcmp(said[i].s, w)) i++;
    if (i == kinds && kinds < countof(said)) strcpy(said[kinds++].s, w);
    if (i < countof(said)) said[i].n++;
    all++, obstacles += !strcmp(w, "Obstacle");
    if (!strcmp(w, "Obstacle")) printf("  obstacle: chapter %d frame %d place %03X at %d,%d facing %d set %d tile kinds %02X %02X %02X %s\n", chapter, f, NavScan_Place().id, link_x_coord & 511, link_y_coord & 511, link_direction_facing, aux_tile_theme_index,
      Ahead(0), Ahead(-6), Ahead(6), strstr(Why(), "sprites"));
  }
  printf("chapter %d: %d names indoors, %d of them Obstacle:", chapter, all, obstacles);
  for (int i = 0; i < kinds; i++) printf(" %s %d,", said[i].s, said[i].n);
  printf("\n");
  return obstacles * 10 > all;
}

static const char *Push(int buttons, int frames) { s_said[0] = 0; Run(buttons, frames); Run(0, 2); return s_said; }
static void Says(const char *said, const char *right, const char *what) {
  char s[200]; snprintf(s, sizeof(s), "%s: \"%s\"", what, said);
  Expect(!strcmp(said, right), s);
}
static int Touch(void) {
  g_access_config.touch_speech = true;
  Load(0); Run(0, 20);
  Says(Push(kUp, 30), "Wall.", "up into the wall of Link's house");
  Says(Push(kUp, 80), "Wall. Wall. Wall.", "pushing on, with each bump");
  Run(0, 20); Says(Push(kUp, 6), "Wall.", "a tap in the same place");
  Run(0, 6); Says(Push(kUp, 6), "Wall.", "and another");
  // To the chest, by the beacon, which names it itself.
  Load(0); Run(0, 20); Pathfinder_Step(1); Run(0, 2);
  for (int i = 0; i < 8 && strncmp(s_said, "Chests", 6); i++) s_said[0] = 0, Pathfinder_Category(1), Run(0, 2);
  Pathfinder_Toggle(); Run(0, 2);
  Push(kUp, 45);
  printf("  the wrong way, into the wall: \"%s\"\n", s_said);
  Expect(strstr(s_said, "Wall.") != NULL, "the wall is named while the beacon leads");
  s_said[0] = 0; Run(kUp, 240);
  printf("  still pushing for four seconds: \"%s\"\n", s_said);
  Expect(strstr(s_said, "South") || strstr(s_said, "East"), "and the direction comes again");
  // A few taps, and then he stands and waits (the owner's log, 2026-12-31, 15:18): the bumps don't use up what he is told.
  Run(0, 700);
  for (int i = 0; i < 3; i++) Run(kUp, 6), Run(0, 20);
  int told = 0, at = 0, times[8];
  for (int f = 0; f < 720; f++) { s_said[0] = 0; Run(0, 1); if (strstr(s_said, "South") && told < 8) times[told++] = f; }
  printf("  three taps, then standing for twelve seconds: the direction at"); for (int i = 0; i < told; i++) printf(" %.1f", times[i] / 60.); printf(" s\n");
  Expect(told == 3 && times[0] < 130 && times[2] - times[1] == 120, "the direction three times, two seconds apart, and then no more");
  told = 0;
  for (int f = 0; f < 480; f++) { s_said[0] = 0; if (f == 0) Pathfinder_Repeat(); Run(0, 1); told += strstr(s_said, "South") != NULL; }
  Expect(told == 1, "P says it once and doesn't start it again");
  Run(kDown, 8); told = 0;
  for (int f = 0; f < 720; f++) { s_said[0] = 0; Run(0, 1); told += strstr(s_said, "South") != NULL; }
  Expect(told == 3, "three times again once he has moved");
  s_said[0] = 0; Pathfinder_Repeat(); Run(0, 1);
  printf("  P: \"%s\"\n", s_said);
  Expect(strstr(s_said, "South") || strstr(s_said, "East"), "P says it at once");
  for (int f = 0; f < 900 && g_path_beacon.on; f++) {
    int dx = g_path_beacon.dx, dy = g_path_beacon.dy;
    Run(abs(dx) > abs(dy) ? dx < 0 ? kLeft : kRight : dy < 0 ? kUp : kDown, 1);
  }
  int face = 1 << 4 + (link_direction_facing >> 1), back = face & (kUp | kLeft) ? face << 1 : face >> 1;
  Says(Push(face, 30), "", "not the chest again as he arrives and goes on pushing");
  s_said[0] = 0; Pathfinder_Repeat(); Run(0, 1); Says(s_said, "No beacon active.", "P after it has arrived");
  Run(0, 100); Says(Push(face, 20), "Chest.", "but when he lets go and pushes again");
  Load(1); Run(0, 100); Says(Push(kRight, 20), "Bushes 6.", "outside, the bushes beside him");
  Says(Push(kRight, 80), "Bushes 6. Bushes 6. Bushes 6.", "and as he goes on pushing");
  g_access_config.touch_speech = false;
  Load(0); Run(0, 20); Says(Push(kUp, 30), "", "with TouchSpeech = 0");
  printf("%d checks passed, %d failed\n", s_ok, s_bad);
  return s_bad != 0;
}

// Where the furniture stands, in tiles of the room: left, top, right, bottom; and the way he walks into it.
static int House(void) {
  static const struct { const char *name; int x0, y0, x1, y1, way; } kThings[] = {{"Bed", 39, 43, 43, 48, kLeft}, {"Table", 39, 54, 43, 57, kLeft}, {"Table", 51, 48, 57, 52, kRight},
    {"Stool", 53, 46, 55, 48, kRight}, {"Shelf", 45, 40, 51, 44, kUp}, {"Fireplace", 53, 40, 57, 44, kUp},
    {"Pot 3", 37, 48, 39, 50, kUp}, {"Chest", 56, 55, 58, 57, kUp}};
  g_access_config.touch_speech = true;
  for (int dark = 0; dark < 2; dark++)
    for (int i = 0; i < countof(kThings); i++) {
      Load(0); Run(0, 20);
      int cx = (kThings[i].x0 + kThings[i].x1) * 4, cy = (kThings[i].y0 + kThings[i].y1) * 4;
      if (kThings[i].way == kUp) cy = kThings[i].y1 * 8 + 11; else if (kThings[i].way == kDown) cy = kThings[i].y0 * 8 - 11;
      else if (kThings[i].way == kLeft) cx = kThings[i].x1 * 8 + 11; else cx = kThings[i].x0 * 8 - 11;
      link_x_coord = (link_x_coord & ~511) + cx - 8, link_y_coord = (link_y_coord & ~511) + cy - 16;
      if (dark) dung_want_lights_out = 1, dung_num_lit_torches = 0, hdr_dungeon_dark_with_lantern = 0;
      char right[40]; snprintf(right, sizeof(right), "%s.", dark ? "Obstacle" : kThings[i].name);
      Says(Push(kThings[i].way, 20), right, dark ? "in the dark" : "into it");
    }
  printf("%d checks passed, %d failed\n", s_ok, s_bad);
  return s_bad != 0;
}

static int Dark(void) {
  g_access_config.find_speech = false;
  g_access_config.touch_speech = true;
  for (int lamp = 1; lamp >= 0; lamp--) {
    Load(lamp ? 4 : 9); Run(0, 20);
    Expect(dung_want_lights_out && !dung_num_lit_torches && (link_item_torch != 0) == lamp && hdr_dungeon_dark_with_lantern == lamp, lamp ? "F5: dark, with the lamp" : "F10: dark, without the lamp");
    s_said[0] = 0; for (int f = 0; f < 200 && !s_said[0]; f++) Run(kLeft, 1);
    Says(s_said, lamp ? "Wall." : "Obstacle.", "left"); Run(0, 50);
    s_said[0] = 0; for (int f = 0; f < 200 && !s_said[0]; f++) Run(kUp, 1);
    Says(s_said, lamp ? "Railing." : "Obstacle.", "then up");
  }
  printf("%d checks passed, %d failed\n", s_ok, s_bad);
  return s_bad != 0;
}

int main(int argc, char **argv) {
  const char *mode = argc > 1 ? argv[1] : "";
  StartGame();
  Cues_Init();
  if (!strncmp(mode, "chapter", 7)) return Chapter(atoi(mode + 7));
  if (!strcmp(mode, "wall")) return g_access_config.touch_speech = false, Wall();
  if (!strcmp(mode, "touch")) return Touch();
  if (!strcmp(mode, "house")) return House();
  if (!strcmp(mode, "dark")) return Dark();
  if (!strncmp(mode, "names", 5)) return Names(atoi(mode + 5));
  return printf("modes: chapter1 to chapter13, names1 to names13, house, dark, wall, touch\n"), 1;
}
