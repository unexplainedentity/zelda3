// Save states for trying by ear what was left of the text milestone, and a check that each does
// what the player will be told, with the game's own code and no window (written 2026-12-29). Build
// and run it with windowless.ps1 -Program text_states. First put a save made by
// make_copy_test_save.py (slot 1 owning no items, slot 2 empty, slot 3 in use) in the output folder
// as saves\players.dat: the last state shows its players. It can't be sram.dat, because the replays
// save their own players there. Modes:
//   saves    Makes ten save states, for F1 to F10 in the real game:
//              saves\save0.sav  The Desert Palace, between two rows of pickups, the Lamp on Y.
//              saves\save1.sav  A dark room with a rupee floor, above a column of rupees.
//              saves\save2.sav  In front of the wish pond, with the bow first in its picker.
//              saves\save3.sav  Facing a Pikit that has just eaten the Red Shield.
//              saves\save4.sav  Outdoors by an enemy that hits Link about every 7 seconds where he stands,
//                               with 4 hearts and nothing to revive him.
//              saves\save5.sav  The end of chapter 12, with every item and four bottles.
//              saves\save6.sav  About two seconds before the message after Agahnim (0x35).
//              saves\save7.sav  The last page of that message, without the Moon Pearl (0x36 next).
//              saves\save8.sav  Walking into the Triforce room, before its message (0x173).
//              saves\save9.sav  File select, with the players of saves\players.dat.
//            They use the same slots as controller_states.c and listening_states.c.
//   check    Loads each and plays it as the player will. Prints only the mod's own lines.
// The save states hold game data: never commit them.
#include "windowless.h"
#include "src/access/access.h"
#include "src/hud.h"
#include "src/player.h"

static int s_ok, s_bad;
static bool s_playing;            // the mod's own tick runs only in the check, and to count pages
static void ModTick(void) { if (s_playing) Access_Tick(); }
enum { kStart = 1 << 3, kSelect = 1 << 2, kB = 1 << 0 };

// ---------------------------------------------------------------------------
// Making the states

static bool Quiet(void) { return submodule_index == 0 && link_player_handler_state == 0 && !flag_is_link_immobilized; }
static bool Save(int slot, const char *what, bool ok) {
  printf("F%d, %s: %s (module %02X/%02X, area %02X, room %03X, at %d, %d)\n", slot + 1, what, ok ? "made" : "NOT MADE",
         main_module_index, submodule_index, overworld_screen_index, dungeon_room_index, link_x_coord, link_y_coord);
  if (ok) SaveLoadSlot(kSaveLoad_Save, slot); else s_bad++;
  return ok;
}
// Runs a replay to a frame and stops it.
static void Replay(int chapter, int frame) {
  SaveLoadSlot(kSaveLoad_Replay, 256 + chapter - 1);
  Run(0, frame);
  PatchCommand('l');
}
static void Equip(int hud_item) { hud_cur_item = hud_item; Hud_UpdateEquippedItem(); }
// Puts a pickup down as a room's own would be, so that it doesn't vanish after a few seconds.
static void PutPickup(int slot, uint8 type, int x, int y) {
  sprite_type[slot] = type; sprite_state[slot] = 9;
  Sprite_SetX(slot, x); Sprite_SetY(slot, y);
  SpritePrep_LoadProperties(slot);
  sprite_N[slot] = 0xff; sprite_floor[slot] = link_is_on_lower_level;
  sprite_die_action[slot] = 0; sprite_subtype[slot] = 0; sprite_z[slot] = 0; sprite_stunned[slot] = 0;
}
static const uint8 kRightRow[] = {0xD9, 0xDA, 0xDB, 0xD8}, kLeftRow[] = {0xDC, 0xDD, 0xDE, 0xE1, 0xE2}, kUpRow[] = {0xDF, 0xE0, 0xE4};

static int Saves(void) {
  bool ok;
  Replay(3, 52111);
  Sprite_ResetAll(); Run(kUp, 24); Run(0, 60);        // out of the doorway, where walking aside is slanted
  link_health_capacity = 7 * 8; link_health_current = 3 * 8; link_magic_power = 0; link_magic_consumption = 0;
  link_rupees_goal = link_rupees_actual = 100; link_item_bombs = 0; link_num_arrows = 0;
  link_item_torch = 1; Equip(11); link_direction_facing = 0;
  int slot = 0;
  for (int i = 0; i < countof(kRightRow); i++) PutPickup(slot++, kRightRow[i], link_x_coord + 40 * (i + 1), link_y_coord + 8);
  for (int i = 0; i < countof(kLeftRow); i++) PutPickup(slot++, kLeftRow[i], link_x_coord - 38 * (i + 1), link_y_coord + 8);
  for (int i = 0; i < countof(kUpRow); i++) PutPickup(slot++, kUpRow[i], link_x_coord, link_y_coord - 45 * (i + 1));
  Run(0, 30);
  Save(0, "between rows of pickups", main_module_index == 7 && Quiet());

  Replay(6, 50062);
  Sprite_ResetAll(); Run(kLeft, 20); Run(kDown, 1); Run(0, 40);   // in line with a column of rupees
  link_health_current = link_health_capacity; link_rupees_goal = link_rupees_actual = 100;
  Save(1, "a rupee floor", main_module_index == 7 && dungeon_room_index == 0x6A && Quiet());

  Replay(4, 25337 - 40); Run(0, 30);
  Save(2, "the wish pond", main_module_index == 7 && dungeon_room_index == 0x114 && Quiet() && link_item_bow);

  Load(256 + 6); Run(kDown, 20); Run(0, 30);          // away from the door behind Link
  int pikit = -1;
  for (int k = 0; k < 16; k++) if (sprite_state[k] == 9 && sprite_type[k] == 0xAA) pikit = k;
  for (int k = 0; k < 16; k++) if (k != pikit) sprite_state[k] = 0;
  if (pikit >= 0) {
    Sprite_SetX(pikit, link_x_coord); Sprite_SetY(pikit, link_y_coord + 24);
    sprite_z[pikit] = 0; sprite_x_vel[pikit] = sprite_y_vel[pikit] = sprite_z_vel[pikit] = 0;
    sprite_ai_state[pikit] = 0; sprite_delay_main[pikit] = 255; sprite_health[pikit] = 1;
    sprite_A[pikit] = sprite_B[pikit] = sprite_G[pikit] = 0;
    sprite_E[pikit] = 4; sprite_subtype[pikit] = link_shield_type;   // as Sprite_AA_Pikit leaves them
    link_shield_type = 0; link_direction_facing = 2;
  }
  Save(3, "a Pikit with the Red Shield", pikit >= 0 && sprite_subtype[pikit] == 2 && Quiet());

  Replay(3, 36406);
  link_health_capacity = link_health_current = 4 * 8;
  memset(&link_bottle_info[0], 0, 4);
  Save(4, "an enemy", main_module_index == 9 && Quiet());

  Load(256 + 11); Run(0, 30);
  Sprite_ResetAll(); memset(sprite_where_in_overworld, 0, 0x1000);
  Equip(11);
  Save(5, "every item", main_module_index == 9 && Quiet());

  Replay(5, 59680);
  Save(6, "before the message after Agahnim", main_module_index == 0x15 && submodule_index < 5);
  s_playing = true; s_lines = 0; link_item_moon_pearl = 0;
  for (int f = 0; f < 600 && submodule_index != 7; f++) Run(0, 1);
  for (int i = 0; i < 200 && s_lines < 10; i++) { Run(kA, 2); Run(0, 30); }
  Run(0, 200);
  Save(7, "its last page, without the Moon Pearl", main_module_index == 0x15 && submodule_index == 7 && s_lines == 10);
  s_playing = false;

  Replay(13, 81346);
  Save(8, "before the Triforce room's message", main_module_index == 0x19 && subsubmodule_index < 7);

  ZeldaReset(false);
  FILE *players = fopen("saves/players.dat", "rb");
  ok = players && fread(g_zenv.sram, 1, 8192, players) == 8192;
  if (players) fclose(players); else printf("saves\\players.dat is missing\n");
  for (int f = 0; f < 3000 && main_module_index != 1; f++) Run(f % 60 < 4 ? kStart : 0, 1);
  Run(0, 60);
  Save(9, "file select", ok && main_module_index == 1 && submodule_index == 5);
  return s_bad != 0;
}

// ---------------------------------------------------------------------------
// Playing them

static bool Expect(bool ok, const char *what) {
  if (ok) s_ok++; else s_bad++, printf("  WRONG, not as expected: %s\n", what);
  return ok;
}
// Holds buttons until the mod has said the line, or for so many frames. Prints the line wanted, never
// what else was said, which may be the game's text.
static bool Until(const char *what, int input, const char *line, int frames) {
  int f = 0;
  for (; f < frames && !strstr(s_said, line); f++) Run(input, 1);
  bool ok = strstr(s_said, line) != NULL;
  if (ok) printf("  %s, %d frames: \"%s\"\n", what, f, line);
  return Expect(ok, line);
}
static bool Ask(const char *what, int cmd, const char *line) {
  s_said[0] = 0; Access_Command(cmd);
  printf("  %s: \"%s\"\n", what, s_said);
  return Expect(!strncmp(s_said, line, strlen(line)), line);
}
static bool LoadF(int slot, const char *what) {
  printf("F%d, %s\n", slot + 1, what);
  s_playing = true;
  char name[64]; snprintf(name, sizeof(name), "saves/save%d.sav", slot);
  FILE *f = fopen(name, "rb");
  if (!f) return Expect(false, "the save state, from mode saves");
  fclose(f);
  Load(slot); Run(0, 30);
  return true;
}
// Presses a button and prints what the mod said, which must begin with the line.
static bool Press(const char *what, int input, const char *line, int wait) {
  s_said[0] = 0; Run(input, 4); Run(0, wait);
  printf("  %s: \"%s\"\n", what, s_said);
  return Expect(!strncmp(s_said, line, strlen(line)), line);
}

static void Row(const char *way, int input, const uint8 *types, int n) {
  if (!LoadF(0, way)) return;
  Expect(Quiet(), "in play");
  for (int f = 0; f < 200; f++) Run(input, 1);
  printf("  said: \"%s\"\n", s_said);
}
static void PickupRows(void) {
  Row("right", kRight, kRightRow, countof(kRightRow));
  Expect(!strcmp(s_said, "Green rupee Blue rupee Red rupee Heart"), "the right row in order");
  Run(0, 120); Ask("H", kAccessCmd_Life, "Life: 4 hearts of 7. Magic: 0%."); Ask("R", kAccessCmd_Rupees, "126 rupees.");
  Row("left", kLeft, kLeftRow, countof(kLeftRow));
  Expect(!strcmp(s_said, "1 bomb 4 bombs 8 bombs 5 arrows 10 arrows"), "the left row in order");
  Run(0, 200); Ask("B", kAccessCmd_Ammo, "10 bombs, 15 arrows, ");
  Row("up", kUp, kUpRow, countof(kUpRow));
  Expect(!strcmp(s_said, "Small magic jar Large magic jar Small key"), "the upper row in order");
  Run(0, 300); Ask("H", kAccessCmd_Life, "Life: 3 hearts of 7. Magic: 100%."); Ask("I", kAccessCmd_Item, "Lamp");
  for (int i = 1; i <= 4; i++) { Run(kY, 6); Run(0, 40); char t[32]; snprintf(t, sizeof(t), "H after %d uses", i); Ask(t, kAccessCmd_Life, "Life: 3 hearts of 7. Magic: "); }
}
static void RupeeFloor(void) {
  static const int kDir[4] = {kUp, kDown, kLeft, kRight};
  static const char *const kName[4] = {"up", "down", "left", "right"};
  for (int d = 0; d < 4; d++) {
    if (!LoadF(1, kName[d])) return;
    int before = link_rupees_goal, n = 0;
    for (int f = 0; f < 300; f++) Run(kDir[d], 1);
    for (const char *p = s_said; (p = strstr(p, "Blue rupee")); p++) n++;
    printf("  \"Blue rupee\" %d times, %d rupees more\n", n, link_rupees_goal - before);
    Expect(n * 5 == link_rupees_goal - before && (d != 1 || n > 4), "one for each 5 rupees");
  }
}
// A, until the message with this id is showing.
static bool ToMessage(int id) {
  int f = 0;
  for (; f < 3000 && !(main_module_index == 14 && dialogue_message_index == id); f++) Run(f % 40 < 4 ? kA : 0, 1);
  printf("  message %03X after %d frames\n", id, f);
  return Expect(f < 3000, "the message");
}
static void Pond(void) {
  if (!LoadF(2, "the wish pond, answering yes")) return;
  for (int f = 0; f < 200 && main_module_index != 14; f++) Run(kUp, 1);
  Expect(main_module_index == 14 && dialogue_message_index == 0x14a, "the question at the pond");
  ToMessage(0x8a);
  Until("the picker", 0, "Bow and Arrows, ", 900);
  Press("right", kRight, "", 20); Press("left", kLeft, "Bow and Arrows, ", 20);
  Run(kA, 4); ToMessage(0x8b); s_said[0] = 0; ToMessage(0x14d); s_said[0] = 0;
  for (int f = 0; f < 3000 && !strstr(s_said, "Bow and Arrows, "); f++) Run(f % 40 < 4 ? kA : 0, 1);
  Expect(strstr(s_said, "Bow and Arrows, ") && link_item_bow, "the bow back, and named");

  if (!LoadF(2, "the wish pond, answering no")) return;
  for (int f = 0; f < 200 && main_module_index != 14; f++) Run(kUp, 1);
  ToMessage(0x8a); Until("the picker", 0, "Bow and Arrows, ", 900);
  Run(kA, 4);
  for (int f = 0; f < 3000 && !(main_module_index == 14 && dialogue_message_index == 0x8b); f++) Run(0, 1);
  Run(0, 300); s_said[0] = 0; Run(kDown, 4); Run(0, 20);
  Expect(strstr(s_said, "2 of 2") != NULL, "the second answer, \"2 of 2\"");
  ToMessage(0x8d); Run(0, 300); ToMessage(0x8e); s_said[0] = 0;
  for (int f = 0; f < 3000 && !strstr(s_said, "Bow and Arrows, "); f++) Run(f % 40 < 4 ? kA : 0, 1);
  Expect(strstr(s_said, "Bow and Arrows, ") && link_item_bow, "the bow back, and named");
}
static void PikitShield(void) {
  static const int kWait[] = {0, 60, 120, 180};
  for (int i = 0; i < countof(kWait); i++) {
    if (!LoadF(3, "the Pikit")) return;
    Expect(link_shield_type == 0, "no shield");
    Run(0, kWait[i]); Run(kB, 6); Run(0, 90);
    printf("  B %d frames after loading\n", kWait[i] + 30);
    Until("then down", kDown, "Red Shield", 120); Run(0, 10);
    Expect(link_shield_type == 2, "the shield back");
  }
}
static void Hits(void) {
  if (!LoadF(4, "an enemy, standing still")) return;
  Ask("H", kAccessCmd_Life, "Life: 4 hearts of 4.");
  int h = link_health_current, hits = 0, f = 0;
  for (; f < 7200 && main_module_index == 9; f++) {
    Run(0, 1);
    if (link_health_current < h) { char t[48]; snprintf(t, sizeof(t), "hit %d at %d frames, H", ++hits, f); Run(0, 20); Ask(t, kAccessCmd_Life, "Life: "); }
    h = link_health_current;
  }
  s_said[0] = 0; Until("then", 0, "Game over.", 1200); Expect(strstr(s_said, "1 of 3") != NULL, "1 of 3");
}
static void Items(void) {
  if (!LoadF(5, "every item")) return;
  Press("Start", kStart, "Items. Lamp, row 3, column 1.", 60);
  for (int i = 0; i < 20 && !strstr(s_said, "bottle"); i++) Press("right", kRight, "", 20);
  Press("down", kDown, "", 40); Press("down", kDown, "", 40);
  Ask("D", kAccessCmd_Describe, ""); Expect(strstr(s_said, "Do, A button: ") != NULL, "Do, A button");
  Press("Start", kStart, "", 60); Expect(main_module_index == 9, "closed");
  s_said[0] = 0; Run(kSelect, 4); Run(0, 200); Expect(strstr(s_said, "1 of 2") != NULL, "the Select menu, 1 of 2");
  s_said[0] = 0; Run(kDown, 4); Run(0, 20); Expect(strstr(s_said, "2 of 2") != NULL, "2 of 2");
}
// Counts the pages spoken, each of which is one line.
static int Pages(int module, int limit, int first_wait) {
  s_lines = 0;
  for (int f = 0; f < first_wait && !s_lines; f++) Run(0, 1);
  for (int i = 0; i < limit && main_module_index == module; i++) { Run(kA, 2); Run(0, 30); }
  printf("  %d pages\n", s_lines);
  return s_lines;
}
static void Scenes(void) {
  if (LoadF(6, "after Agahnim")) Expect(Pages(0x15, 400, 400) == 10, "10 pages");
  if (LoadF(7, "after Agahnim, without the Moon Pearl")) Expect(Pages(0x15, 400, 1) == 3, "3 pages");
  if (LoadF(8, "the Triforce room")) {
    s_lines = 0;
    for (int i = 0; i < 400 && subsubmodule_index < 10; i++) { Run(kA, 2); Run(0, 30); }
    printf("  %d pages\n", s_lines); Expect(s_lines == 13, "13 pages");
  }
}
static void Files(void) {
  if (!LoadF(9, "file select")) return;
  Load(0); SaveLoadSlot(kSaveLoad_Load, 9); Run(0, 30);   // LoadF drops what is said on the first frame
  Expect(strstr(s_said, "File select") && strstr(s_said, ", 1 of 5"), "slot 1, 1 of 5"); s_said[0] = 0;
  Press("down", kDown, "Slot 2, empty, 2 of 5", 20);
  s_said[0] = 0; Run(kDown, 4); Run(0, 20); Expect(strstr(s_said, "Slot 3, ") && strstr(s_said, ", 3 of 5") && !strstr(s_said, "empty"), "slot 3, in use, 3 of 5");
  Press("down", kDown, "Copy player, 4 of 5", 20); Press("down", kDown, "Erase player, 5 of 5", 20);
  Press("down", kDown, "Slot 1, ", 20); Press("up", kUp, "Erase player, 5 of 5", 20); Press("up", kUp, "Copy player, 4 of 5", 20);
  s_said[0] = 0; Run(kA, 4); Run(0, 90); Expect(strstr(s_said, ", 1 of 3") != NULL, "the copy list, 1 of 3");
  s_said[0] = 0; Run(kDown, 4); Run(0, 20); Expect(strstr(s_said, "Slot 3, ") && strstr(s_said, ", 2 of 3"), "slot 3, 2 of 3");
  Press("down", kDown, "Cancel, 3 of 3", 20);
  s_said[0] = 0; Run(kA, 4); Run(0, 120); Expect(strstr(s_said, "File select") != NULL, "back at file select");
  for (int i = 0; i < 5 && !strstr(s_said, "Slot 1, "); i++) { s_said[0] = 0; Run(kUp, 4); Run(0, 20); }
  Run(kA, 4);
  for (int f = 0; f < 3000 && !(main_module_index == 7 && Quiet()); f++) Run(f % 60 < 4 ? kA : 0, 1);
  Run(0, 120); Expect(main_module_index == 7, "slot 1 loaded, indoors");
  Press("Start", kStart, "No items.", 60);
  Ask("D", kAccessCmd_Describe, "Items. No items."); Expect(strstr(s_said, "Do, A button: Lift 1, Read, Talk and Pull.") != NULL, "Do, A button");
}
static int Check(void) {
  PickupRows(); RupeeFloor(); Pond(); PikitShield(); Hits(); Items(); Scenes(); Files();
  printf("%d checks passed, %d failed\n", s_ok, s_bad);
  return s_bad != 0;
}

int main(int argc, char **argv) {
  StartGame();
  if (argc > 1 && !strcmp(argv[1], "saves")) return Saves();
  if (argc > 1 && !strcmp(argv[1], "check")) return Check();
  return printf("modes: saves, check\n"), 1;
}
