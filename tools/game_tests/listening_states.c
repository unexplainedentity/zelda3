// Save states for trying shops, the two games, the countdowns and the floor labels by ear, and a
// check that each does what the player will be told, with the game's own code and no window
// (written 2026-12-29). Build and run it with windowless.ps1 -Program listening_states. Modes:
//   saves    Makes nine save states, for F1 to F9 in the real game:
//              saves\save0.sav  Outside the Kakariko shop, below its door.
//              saves\save1.sav  Outside the potion shop, with the bag of powder ready inside.
//              saves\save2.sav  Outside the bomb shop, with the red bomb for sale.
//              saves\save3.sav  The same place, with the super bomb following Link.
//              saves\save4.sav  Outside the archery game's house.
//              saves\save5.sav  In front of the digging game's man.
//              saves\save6.sav  The Tower of Hera, 4F, below stairs up.
//              saves\save7.sav  The Dark Palace, 1F, below a hole to the floor below.
//              saves\save8.sav  The Ice Palace, B5, right of a pit that puts Link back.
//            Link has 500 rupees. Enemies near him are taken away, but those of a room he goes
//            into are not.
//   check    Loads each and plays it as the player will. Prints only the mod's own lines.
//   falls0 to falls2   Walks Link every way from many points in nine chapters' replays, a third of
//            the chapters each, and lists the falls, and the ways up, that give a floor label.
// The save states hold game data: never commit them.
#include "windowless.h"
#include "src/access/access.h"
#include "src/access/archery.h"
#include "src/player.h"

static int s_ok, s_bad;
static bool s_playing;            // the mod runs only in the check
static void ModTick(void) { if (s_playing) Access_Tick(); }

// ---------------------------------------------------------------------------
// Making the states

static bool Quiet(void) { return submodule_index == 0 && link_player_handler_state == 0 && !flag_is_link_immobilized; }
static void ClearEnemies(void) {
  Sprite_ResetAll();
  if (!player_is_indoors) memset(sprite_where_in_overworld, 0, 0x1000);
}
static void Supplies(void) {
  link_rupees_goal = link_rupees_actual = 500;
  link_health_current = link_health_capacity;
}
static bool Save(int slot, const char *what, bool ok) {
  printf("F%d, %s: %s (module %02X/%02X, area %02X, room %03X, floor %d, at %d, %d)\n", slot + 1, what, ok ? "made" : "NOT MADE",
         main_module_index, submodule_index, overworld_screen_index, dungeon_room_index, (int8)dung_cur_floor, link_x_coord, link_y_coord);
  if (ok) SaveLoadSlot(kSaveLoad_Save, slot); else s_bad++;
  return ok;
}
// Runs a replay to a frame, stops it and leaves Link standing.
static void Replay(int chapter, int frame) {
  SaveLoadSlot(kSaveLoad_Replay, 256 + chapter - 1);
  Run(0, frame);
  PatchCommand('l');
}
// Outside a house that the replay walks into at frame door: the farthest place, of a few on the way,
// from which walking up goes in.
static bool Outside(int chapter, int door, int room) {
  static const int kBack[] = {75, 60, 50, 40, 32, 25, 18};
  SaveLoadSlot(kSaveLoad_Replay, 256 + chapter - 1);
  Run(0, door - kBack[0]);
  for (int i = 0; i < countof(kBack); i++) {
    if (i) Run(0, kBack[i - 1] - kBack[i]);
    SaveLoadSlot(kSaveLoad_Save, 90 + i);
  }
  for (int i = 0; i < countof(kBack); i++) {
    Load(90 + i); PatchCommand('l');
    if (main_module_index != 9) continue;
    ClearEnemies(); Run(0, 60);
    if (main_module_index != 9 || !Quiet()) continue;
    link_direction_facing = 0;
    SaveLoadSlot(kSaveLoad_Save, 98);
    int f = 0;
    for (; f < 200 && main_module_index == 9; f++) Run(kUp, 1);
    for (int g = 0; g < 300 && main_module_index != 7; g++) Run(0, 1);
    bool in = main_module_index == 7 && dungeon_room_index == room && f > 12;
    Load(98);
    if (in) return true;
  }
  return false;
}
static int Man(void) {
  for (int k = 0; k < 16; k++) if (sprite_state[k] && sprite_type[k] == 0xD5) return k;
  return -1;
}

static int Saves(void) {
  bool ok = Outside(2, 48378, 0x11F);
  Supplies();
  link_health_current = link_health_capacity - 12; link_item_bombs = 2; link_bottle_info[0] = 2;   // room for each item
  Save(0, "outside the Kakariko shop", ok);

  ok = Outside(2, 37857, 0x109);
  Supplies(); link_bottle_info[0] = 2;
  Save(1, "outside the potion shop", ok);

  ok = Outside(12, 5424, 0x11C);
  Supplies(); link_item_bombs = 2;
  Save(2, "outside the bomb shop", ok);
  // Buy the red bomb and come out with it: up to the pile, left to it, A, then down and out.
  if (ok) {
    for (int f = 0; f < 600 && !(main_module_index == 7 && submodule_index == 0); f++) Run(main_module_index == 9 ? kUp : 0, 1);
    Run(kUp, 100); Run(kLeft, 24); Run(kA, 6); Run(0, 60);
    for (int i = 0; i < 60 && main_module_index == 14; i++) { Run(kA, 4); Run(0, 16); }
    for (int i = 0; i < 12 && main_module_index == 7; i++) { Run(kDown, 100); if (main_module_index == 7) Run(kRight, 4); }
    for (int f = 0; f < 600 && !(main_module_index == 9 && submodule_index == 0); f++) Run(0, 1);
    ClearEnemies(); Run(kDown, 16); Run(0, 60); ClearEnemies(); Supplies();
  }
  Save(3, "outdoors with the super bomb", main_module_index == 9 && Quiet() && follower_indicator == 13);

  // As archery_room.c does.
  Replay(7, 41075); Run(0, 30);
  Run(kDown, 6); Run(kLeft, 24); Run(kDown, 6); Run(kLeft, 30); Run(0, 20);
  ClearEnemies(); Supplies(); Run(0, 20);
  Save(4, "outside the archery game", main_module_index == 9 && overworld_screen_index == 0x69 && Quiet());

  // As digging_field.c does. The man stays, so nothing is cleared.
  SaveLoadSlot(kSaveLoad_Replay, 256 + 6);
  ok = false;
  for (int f = 0; f < 115000 && !ok; f++) {
    Run(0, 1);
    int k = Man();
    ok = main_module_index == 9 && overworld_screen_index == 0x68 && k >= 0 && sprite_ai_state[k] == 0 &&
         abs(link_x_coord - Sprite_GetX(k)) < 12 && link_y_coord - Sprite_GetY(k) < 40 && link_y_coord > Sprite_GetY(k);
  }
  PatchCommand('l'); Run(0, 30); Supplies();
  Save(5, "in front of the digging game's man", ok && Man() >= 0);

  static const struct { int chapter, frame; const char *what; } kFloors[3] = {
    {4, 91800, "the Tower of Hera, below stairs"}, {6, 39900, "the Dark Palace, below a hole"}, {10, 43860, "the Ice Palace, beside a pit"},
  };
  for (int i = 0; i < 3; i++) {
    Replay(kFloors[i].chapter, kFloors[i].frame + 1);
    ClearEnemies(); Supplies(); Run(0, 60);
    Save(6 + i, kFloors[i].what, main_module_index == 7 && Quiet());
  }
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
  Expect(ok, line);
  Run(0, 12);
  return ok;
}
static bool Ask(const char *what, int cmd, const char *line) {
  s_said[0] = 0; Access_Command(cmd);
  bool ok = !strncmp(s_said, line, strlen(line));
  printf("  %s: \"%s\"\n", what, s_said);
  return Expect(ok, line);
}
static bool LoadF(int slot, const char *what) {
  printf("F%d, %s\n", slot + 1, what);
  s_playing = true;
  char name[64]; snprintf(name, sizeof(name), "saves/save%d.sav", slot);
  FILE *f = fopen(name, "rb");
  if (!f) return Expect(false, "the save state, from mode saves");
  fclose(f);
  Load(slot); Run(0, 60); s_said[0] = 0;
  return Expect(Quiet(), "in play");
}
// A, until the message is closed.
static void CloseBox(void) {
  for (int i = 0; i < 60 && main_module_index == 14; i++) { Run(kA, 4); Run(0, 16); }
  Expect(main_module_index != 14, "the message closed"); Run(0, 20);
}
static void GoIn(int input) {
  for (int f = 0; f < 200 && main_module_index == 9; f++) Run(input, 1);
  for (int f = 0; f < 300 && !(main_module_index == 7 && submodule_index == 0); f++) Run(0, 1);
  Expect(main_module_index == 7, "inside");
}
static void Buy(const char *what, int cost) {
  int before = link_rupees_goal;
  Run(kA, 6);
  for (int f = 0; f < 200 && main_module_index != 14; f++) Run(0, 1);
  Expect(main_module_index == 14, "a message on buying");
  CloseBox();
  printf("  %s: %d rupees paid\n", what, before - link_rupees_goal);
  Expect(before - link_rupees_goal == cost, "the price");
}

static void Kakariko(void) {
  if (!LoadF(0, "the Kakariko shop")) return;
  GoIn(kUp);
  for (int f = 0; f < 300 && main_module_index != 14; f++) Run(f < 40 ? kUp : 0, 1);
  Expect(main_module_index == 14, "the shopkeeper's greeting"); Run(0, 60);
  s_said[0] = 0; CloseBox();
  Until("the list, once the greeting is closed", 0, "Red potion, 150 rupees. Heart, 10 rupees. 10 bombs, 50 rupees.", 60); s_said[0] = 0;
  Until("up to the row", kUp, " rupees.", 120); s_said[0] = 0;
  Run(kLeft, 45); Run(0, 10); s_said[0] = 0;
  Until("right", kRight, "Heart, 10 rupees.", 60); Buy("the heart", 10); s_said[0] = 0;
  Until("right", kRight, "10 bombs, 50 rupees.", 60); Buy("10 bombs", 50);
}
static void Potions(void) {
  if (!LoadF(1, "the potion shop")) return;
  GoIn(kUp);
  Until("the list, walking in", 0, "Red potion, 120 rupees. Green potion, 60 rupees. Blue potion, 160 rupees. Bag beside the shopkeeper, no price shown.", 60); s_said[0] = 0;
  int bag = -1, x0 = link_x_coord;
  for (int k = 0; k < 16; k++) if (sprite_state[k] == 9 && sprite_type[k] == 0xE9 && sprite_subtype2[k] == 1) bag = k;
  if (!Expect(bag >= 0, "the bag")) return;
  printf("  the bag is %d pixels right of Link and %d up\n", Sprite_GetX(bag) - x0, link_y_coord - Sprite_GetY(bag));
  for (int f = 0; f < 60 && link_x_coord < Sprite_GetX(bag); f++) Run(kRight, 1);
  Until("right, then up", kUp, "Bag, no price shown.", 120); Buy("the bag", 0); s_said[0] = 0;
  for (int f = 0; f < 60 && link_x_coord > x0; f++) Run(kLeft, 1);
  Until("back left, then up", kUp, "Green potion, 60 rupees.", 160); s_said[0] = 0;
  Until("left", kLeft, "Red potion, 120 rupees.", 60); s_said[0] = 0;
  Until("right", kRight, "Green potion, 60 rupees.", 60); s_said[0] = 0;
  Until("right", kRight, "Blue potion, 160 rupees.", 60);
}
static void BombShop(void) {
  if (!LoadF(2, "the bomb shop")) return;
  GoIn(kUp);
  Until("the list, walking in", 0, "Red bomb, bombs, no prices shown.", 60); s_said[0] = 0;
  Until("up to the pile", kUp, "Bombs, no price shown.", 200); s_said[0] = 0;
  Until("left", kLeft, "Red bomb, no price shown.", 60); Buy("the red bomb", 100);
  Expect(follower_indicator == 13, "the bomb follows");
}
static void Countdown(void) {
  if (!LoadF(3, "the super bomb")) return;
  int health = link_health_current;
  Run(kA, 4); Until("A, to set it down", 0, "Timer: 3.", 30);
  Ask("H", kAccessCmd_Life, "Timer: 3. Life: "); s_said[0] = 0;
  Run(kLeft, 60);
  Until("left for a second, then", 0, "2.", 260); s_said[0] = 0;
  Until("then", 0, "1.", 120); s_said[0] = 0;
  Run(0, 300); Expect(!*s_said, "nothing after 1, the blast is heard"); Expect(link_health_current == health, "Link unhurt");
  LoadF(3, "again"); Run(kA, 4); Until("A, to set it down", 0, "Timer: 3.", 30);
  Run(0, 70);                      // he can't have it back for 64 frames (timer_tagalong_reacquire)
  Until("a second later, up onto it", kUp, "Timer stopped.", 60);
}
static void Archery(void) {
  if (!LoadF(4, "the archery game")) return;
  GoIn(kUp); Expect(dungeon_room_index == 0x111, "the archery room");
  Run(kUp, 70); Run(kRight, 70);
  int before = link_rupees_goal;
  for (int i = 0; i < 40 && Archery_ShotsLeft() != 5; i++) { Run(kA, 8); Run(0, 50); }
  Expect(before - link_rupees_goal == 20, "20 rupees paid");
  Ask("B", kAccessCmd_Ammo, "5 shots left. ");
  Run(kLeft, 24); Run(kUp, 4); Run(0, 10);
  for (int i = 0; i < 5; i++) {
    s_said[0] = 0; Run(kY, 6); Run(0, 100 + i * 7);
    printf("  Y: \"%s\"\n", s_said);
    Expect(strstr(s_said, " rupees.") || !strncmp(s_said, "Missed, ", 8), "how the shot went");
  }
  Ask("B", kAccessCmd_Ammo, "No shots left. ");
}
static void Digging(void) {
  if (!LoadF(5, "the digging game")) return;
  int before = link_rupees_goal;
  Run(kUp, 30);
  for (int i = 0; i < 40 && Man() >= 0 && sprite_ai_state[Man()] < 2; i++) { Run(kA, 8); Run(0, 50); }
  for (int i = 0; i < 60 && !strstr(s_said, "Timer: 29."); i++) { Run(main_module_index == 14 ? kA : 0, 8); Run(0, 22); }
  Expect(before - link_rupees_goal == 80, "80 rupees paid");
  Until("after paying", 0, "Timer: 29.", 60);
  Run(kRight, 16); Run(kUp, 70); s_said[0] = 0;
  int found = 0, failed = 0;
  bool n20 = false, n10 = false, n5 = false;
  for (int f = 0; f < 2400 && main_module_index == 9; f += 30) {
    Run(kY, 4); Run(f % 60 ? kRight : kUp, 14); Run(0, 12);
    found += strstr(s_said, ", right.") || strstr(s_said, ", left."); failed += strstr(s_said, "Already dug.") || strstr(s_said, "Can't dig here.");
    n20 |= strstr(s_said, "20.") != NULL; n10 |= strstr(s_said, "10.") != NULL; n5 |= strstr(s_said, "5.") != NULL;
    s_said[0] = 0;
  }
  printf("  digging: %d treasures with a side, %d failed digs, 20 %d, 10 %d, 5 %d\n", found, failed, n20, n10, n5);
  Expect(n20 && n10 && n5, "20, 10 and 5"); Expect(found > 0, "a treasure"); Expect(main_module_index == 14, "the man's message at the end");
}
static void Floors(void) {
  if (LoadF(6, "stairs")) {
    Until("up the stairs", kUp, "5F.", 400); Run(0, 200); s_said[0] = 0;
    Until("up again", kUp, "4F.", 400);
  }
  if (LoadF(7, "a hole")) { Until("up", kUp, "B1.", 500); Run(0, 200); Expect((int8)dung_cur_floor == -1, "on B1"); }
  if (LoadF(8, "a pit that puts Link back")) {
    int health = link_health_current, room = dungeon_room_index;
    int f = 0;
    for (; f < 200 && Quiet(); f++) Run(kLeft, 1);
    printf("  left for %d frames to fall\n", f);
    Until("then", 0, "B5.", 500); Run(0, 200);
    printf("  health %d to %d\n", health, link_health_current);
    Expect(dungeon_room_index == room && (int8)dung_cur_floor == -5 && link_health_current < health, "put back in the same room, a heart down");
  }
}

static int Check(void) {
  Kakariko(); Potions(); BombShop(); Countdown(); Archery(); Digging(); Floors();
  for (int i = 0; i < 9; i++) {       // nothing may hurt or move Link while the player listens
    if (!LoadF(i, "left alone for a minute")) continue;
    int health = link_health_current, x = link_x_coord, y = link_y_coord;
    Run(0, 3600);
    Expect(health == link_health_current && x == link_x_coord && y == link_y_coord && !*s_said, "Link left alone, and nothing said");
  }
  printf("%d checks passed, %d failed\n", s_ok, s_bad);
  return s_bad != 0;
}

static int Falls(int part) {
  static const int kDir[4] = {kUp, kDown, kLeft, kRight};
  static const char *const kName[4] = {"up", "down", "left", "right"};
  static const int kChapters[] = {4, 2, 3, 6, 7, 5, 9, 8, 10};
  for (int i = part; i < countof(kChapters); i += 3) {
    SaveLoadSlot(kSaveLoad_Replay, 256 + kChapters[i] - 1);
    for (int f = 0; f < 110000; f++) {
      Run(0, 1);
      if (f % 60 || main_module_index != 7 || !Quiet()) continue;
      SaveLoadSlot(kSaveLoad_Save, 90);
      for (int d = 0; d < 4; d++) {
        SaveLoadSlot(kSaveLoad_Load, 90); PatchCommand('l'); Sprite_ResetAll(); Run(0, 20);
        int floor = (int8)dung_cur_floor, room = dungeon_room_index, x = link_x_coord, y = link_y_coord, n = 0;
        for (; n < 100 && link_player_handler_state != kPlayerState_FallingIntoHole && submodule_index == 0; n++) Run(kDir[d], 1);
        if (link_player_handler_state != kPlayerState_FallingIntoHole && submodule_index != 7 && submodule_index != 20 && !(d == 0 && submodule_index)) continue;
        hud_floor_changed_timer = 0;
        bool label = false;
        for (int g = 0; g < 500; g++) { Run(0, 1); label |= hud_floor_changed_timer != 0; }
        if (label) printf("chapter %d frame %d: room %02X at %d, %d, %s for %d frames, floor %d to %d\n", kChapters[i], f, room, x, y, kName[d], n, floor, (int8)dung_cur_floor);
      }
      SaveLoadSlot(kSaveLoad_Load, 90);   // not Load, whose extra frame would shift the replay
    }
  }
  return 0;
}

int main(int argc, char **argv) {
  StartGame();
  if (argc > 1 && !strcmp(argv[1], "saves")) return Saves();
  if (argc > 1 && !strcmp(argv[1], "check")) return Check();
  if (argc > 1 && !strncmp(argv[1], "falls", 5) && argv[1][5] >= '0' && argv[1][5] <= '2') return Falls(argv[1][5] - '0');
  return printf("modes: saves, check, falls0, falls1, falls2\n"), 1;
}
