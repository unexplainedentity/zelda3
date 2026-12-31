// Save states for trying the controller by ear, and a check of the mod's controller buttons in them,
// with the game's own code and no window (written 2026-12-29). Build and run it with windowless.ps1
// -Program controller_states. Modes:
//   saves    Makes the four save states, for F1 to F4 in the real game:
//              saves\save0.sav  Outdoors, just below the door of Link's house, facing it.
//              saves\save1.sav  Outdoors in the village, with the flute on the Y button.
//              saves\save2.sav  The Eastern Palace, with the map, the compass and a key.
//              saves\save3.sav  The Desert Palace without the map, so that some rooms aren't shown.
//            Enemies are taken away, so that nothing can hit Link while the player listens.
//   check    Loads each of them and presses the buttons through the port's own controller code
//            (HandleGamepadInput, HandleGamepadAxisInput) with the bindings in zelda3.ini. Checks
//            what is said, and that the mod's buttons never reach the game. Prints each line said.
//   pads     Lists the controllers the game would find on this computer.
//   survey   Lists the state at the end of each chapter, and the dungeon floors the first five
//            chapters' replays pass through, for choosing places.
// The save states hold game data: never commit them.
#include "windowless.h"
#include "src/access/access.h"
#include "src/assets.h"

static int s_ok, s_bad;
static bool s_playing;            // the mod runs only in the check
static void ModTick(void) { if (s_playing) Access_Tick(); }
static bool Expect(bool ok, const char *what) {
  if (ok) s_ok++; else s_bad++, printf("  WRONG: %s. Said: \"%s\"\n", what, s_said);
  return ok;
}

// ---------------------------------------------------------------------------
// Making the states

static void ClearEnemies(void) {
  Sprite_ResetAll();
  if (!player_is_indoors) memset(sprite_where_in_overworld, 0, 0x1000);
}

static int Between(int v, int a, int b) { return v < a ? a : v > b ? b : v; }
// Flies Link to a spot, by changing where number 1 lands in this program's copy of the tables, as
// flute_map_places.c does. a is the area's head, size 512 or 1024.
static bool Fly(int a, int size, int x, int y) {
  int bx = (a & 7) * 512, by = (a >> 3) * 512;
  int sx = Between(x - 120, bx, bx + size - 256), sy = Between(y - 100, by, by + size - 224);
  sram_progress_indicator = 2; link_item_flute = 3;
  saved_module_for_menu = main_module_index; submodule_index = 10; main_module_index = 14;
  for (int g = 0; g < 600 && !(submodule_index == 10 && overworld_map_state == 5); g++) Run(0, 1);
  Run(0, 20);
  kBirdTravel_ScreenIndex[0] = a;
  kBirdTravel_Map16LoadSrcOff[0] = ((sy - by) >> 4 << 7 | (sx - bx) >> 4 << 1) & 0x1fff;
  kBirdTravel_ScrollX[0] = sx; kBirdTravel_ScrollY[0] = sy;
  kBirdTravel_LinkXCoord[0] = kBirdTravel_CameraXScroll[0] = x;
  kBirdTravel_LinkYCoord[0] = kBirdTravel_CameraYScroll[0] = y;
  Run(kA, 4);
  for (int f = 0, after = 0; f < 1800 && after < 300; f++) {
    if (main_module_index == 9 && submodule_index == 0) after++;
    if (after || main_module_index == 14 && overworld_map_state >= 8) ClearEnemies();
    Run(0, 1);
  }
  return main_module_index == 9 && submodule_index == 0 && overworld_screen_index == a &&
         abs(link_x_coord - x) < 8 && abs(link_y_coord - y) < 8;
}
static void Equip(int item, int y_item) { hud_cur_item = item; current_item_y = y_item; }  // Hud_UpdateEquippedItem

// What the top of the screen shows, so that every key has something to say.
static void Display(void) {
  link_health_capacity = 7 * 8; link_health_current = 4 * 8 + 4;
  link_magic_power = 0x60;
  link_rupees_goal = link_rupees_actual = 247;
  link_item_bombs = 8; link_num_arrows = 23;
}

static bool Save(int slot, const char *what, bool ok) {
  Run(0, 30);
  for (int f = 0; f < 300 && submodule_index; f++) Run(0, 1);    // a torch burning down, for one
  printf("F%d, %s: %s (module %02X/%02X, area %02X, room %02X, floor %d, at %d, %d)\n", slot + 1, what, ok ? "made" : "NOT MADE",
         main_module_index, submodule_index, overworld_screen_index, dungeon_room_index, (int8)dung_cur_floor, link_x_coord, link_y_coord);
  if (ok) SaveLoadSlot(kSaveLoad_Save, slot); else s_bad++;
  return ok;
}

// Runs a chapter's replay to the first quiet moment in a dungeon, on or after the given frame.
static bool Replay(int chapter, int frame) {
  SaveLoadSlot(kSaveLoad_Replay, 256 + chapter - 1);
  Run(0, frame);
  for (int f = 0; f < 3000; f++) {
    if (main_module_index == 7 && submodule_index == 0 && link_player_handler_state == 0 && !flag_is_link_immobilized) {
      PatchCommand('l');          // stop the replay
      ClearEnemies();
      Run(0, 60);
      return main_module_index == 7 && submodule_index == 0;
    }
    Run(0, 1);
  }
  return false;
}

static int Saves(void) {
  int house = -1;
  for (int i = 0; i < kOverworld_Entrance_Area_SIZE / 2; i++)
    if (kOverworld_Entrance_Area[i] == 0x2C && kOverworld_Entrance_Id[i] == 1) house = kOverworld_Entrance_Pos[i];
  if (house < 0) return printf("Link's house was not found\n"), 1;
  int x = (0x2C & 7) * 512 + (house / 2 % 64) * 16, y = (0x2C >> 3) * 512 + house / 128 * 16;
  Load(257);
  bool ok = Fly(0x2C, 512, x + 8, y + 24);   // the doorway is the middle of two tiles (Overworld_UseEntrance)
  Display(); Equip(4, 4); link_direction_facing = 0;
  Save(0, "below the door of Link's house", ok);

  Load(257);
  ok = Fly(24, 1024, 512, 1976);
  Display(); Equip(13, 8);
  Save(1, "the village, flute on Y", ok);

  ok = Replay(2, 90600);
  Save(2, "the Eastern Palace, with the map and compass", ok);
  ok = Replay(3, 72150);
  Save(3, "the Desert Palace, without the map", ok);
  return s_bad != 0;
}

// ---------------------------------------------------------------------------
// The controller

enum {
  kBtnA = SDL_CONTROLLER_BUTTON_A, kBtnB = SDL_CONTROLLER_BUTTON_B, kBtnX = SDL_CONTROLLER_BUTTON_X, kBtnY = SDL_CONTROLLER_BUTTON_Y,
  kBtnUp = SDL_CONTROLLER_BUTTON_DPAD_UP, kBtnDown = SDL_CONTROLLER_BUTTON_DPAD_DOWN,
  kBtnLeft = SDL_CONTROLLER_BUTTON_DPAD_LEFT, kBtnRight = SDL_CONTROLLER_BUTTON_DPAD_RIGHT,
  kBtnStart = SDL_CONTROLLER_BUTTON_START, kBtnLb = SDL_CONTROLLER_BUTTON_LEFTSHOULDER, kBtnRb = SDL_CONTROLLER_BUTTON_RIGHTSHOULDER,
  kLt = SDL_CONTROLLER_AXIS_TRIGGERLEFT, kRt = SDL_CONTROLLER_AXIS_TRIGGERRIGHT,
};
static int s_leaked;              // game buttons held while only the mod's buttons were pressed

// One frame as main() runs it.
static void Frame(void) {
  int inputs = g_input1_state;
  if (g_input1_state & 0xf0) g_gamepad_buttons = 0;
  inputs |= g_gamepad_buttons;
  s_leaked |= inputs;
  Run(Access_FilterInput(inputs), 1);
}
static void Frames(int n) { while (n-- > 0) Frame(); }
static void Button(int b, bool down) { HandleGamepadInput(RemapSdlButton(b), down); }
static void Trigger(int axis, bool down) {      // pulled and let go over a few frames, as a finger does
  static const int kPull[] = {3000, 9000, 14000, 21000, 32767};
  for (int i = 0; i < 5; i++) { HandleGamepadAxisInput(0, axis, kPull[down ? i : 4 - i]); Frame(); }
  if (!down) { HandleGamepadAxisInput(0, axis, 0); Frame(); }
}
static void Stick(int x, int y) {
  HandleGamepadAxisInput(0, SDL_CONTROLLER_AXIS_LEFTX, x * 30000); HandleGamepadAxisInput(0, SDL_CONTROLLER_AXIS_LEFTY, y * 30000);
}
static void Said(const char *what) { printf("  %s: \"%s\"\n", what, s_said); }
static void Tap(const char *what, int b, int wait) {
  s_said[0] = 0; Button(b, true); Frames(8); Button(b, false); Frames(wait); Said(what);
}
static bool Starts(const char *s) { return !strncmp(s_said, s, strlen(s)); }

// Holds a trigger, then a button, and lets go in either order. The game must see no button, and
// Link must stay where he is.
static void Chord(const char *what, int axis, int b, bool trigger_first) {
  int x = link_x_coord, y = link_y_coord, face = link_direction_facing, module = main_module_index, sub = submodule_index;
  char text[128];
  s_leaked = 0; s_said[0] = 0;
  Trigger(axis, true); Button(b, true); Frames(40);
  if (trigger_first) { Trigger(axis, false); Frames(20); Button(b, false); } else { Button(b, false); Frames(20); Trigger(axis, false); }
  Frames(10);
  Said(what);
  snprintf(text, sizeof(text), "%s: a button reached the game, or Link moved (buttons %03X)", what, s_leaked);
  Expect(!s_leaked && x == link_x_coord && y == link_y_coord && face == link_direction_facing && module == main_module_index && sub == submodule_index, text);
}
static void Display4(const char *up, const char *down, const char *left, const char *right) {
  const char *want[4] = {up, down, left, right}, *name[4] = {"right trigger + up", "right trigger + down", "right trigger + left", "right trigger + right"};
  static const int kDirs[4] = {kBtnUp, kBtnDown, kBtnLeft, kBtnRight};
  for (int i = 0; i < 4; i++) for (int order = 0; order < 2; order++) {
    Chord(name[i], kRt, kDirs[i], order);
    Expect(!strcmp(s_said, want[i]), want[i]);
  }
}
static void LoadF(int slot, const char *what) {
  printf("F%d, %s\n", slot + 1, what);
  s_playing = true;
  FILE *f; char name[64]; snprintf(name, sizeof(name), "saves/save%d.sav", slot);
  if (!(f = fopen(name, "rb"))) { printf("  WRONG: %s is missing, run mode saves first\n", name); s_bad++; return; }
  fclose(f);
  s_said[0] = 0;
  HandleCommand(kKeys_Load + slot, true); HandleCommand(kKeys_Load + slot, false);   // as the F key does
  Frames(60); Said("on loading"); s_said[0] = 0;
}
static bool Until(bool (*done)(void), int frames) { while (frames-- > 0) { if (done()) return true; Frame(); } return false; }
static bool FluteMapOpen(void) { return main_module_index == 14 && submodule_index == 10 && overworld_map_state == 5; }
static bool Playing(void) { return (main_module_index == 7 || main_module_index == 9) && submodule_index == 0; }
static bool Indoors(void) { return player_is_indoors && Playing(); }

// Nothing may hurt or move Link, or speak, while the player stands and listens for a minute.
static void Idle(int slot) {
  LoadF(slot, "left alone for a minute");
  int health = link_health_current, x = link_x_coord, y = link_y_coord;
  Frames(3600);
  Expect(health == link_health_current && x == link_x_coord && y == link_y_coord && !*s_said, "Link left alone, and nothing said");
}

static void OnHouse(void) {
  static const char *kNotShown = "Status not shown.";
  LoadF(0, "below the door of Link's house");
  Expect(Playing() && !player_is_indoors, "in play, outdoors");
  Display4("Life: 4 and a half hearts of 7. Magic: 75%.", "247 rupees.", "8 bombs, 23 arrows.", "Bomb, 8.");
  Chord("left trigger + Y", kLt, kBtnY, false); Expect(Starts("Outdoors"), "Outdoors");
  Chord("left trigger + A", kLt, kBtnA, false);
  Chord("left trigger + B", kLt, kBtnB, false);
  Chord("left trigger + down", kLt, kBtnDown, false); Expect(Starts("All. "), "the list opens");
  Chord("left trigger + down", kLt, kBtnDown, false); Expect(strstr(s_said, " 2 of ") != NULL, "the second thing");
  Chord("left trigger + up", kLt, kBtnUp, false); Expect(strstr(s_said, " 1 of ") != NULL, "the first again");
  Chord("left trigger + right", kLt, kBtnRight, false); Expect(strstr(s_said, ". 1 of ") != NULL && !Starts("All. "), "the next category");
  Chord("left trigger + left", kLt, kBtnLeft, false); Expect(Starts("All. "), "all again");
  Chord("left trigger + X", kLt, kBtnX, false); Expect(Starts("Beacon on. "), "the beacon");
  Chord("left trigger + X", kLt, kBtnX, false); Expect(!strcmp(s_said, "Beacon off."), "Beacon off.");
  // The item menu.
  Tap("Start", kBtnStart, 90); Expect(Starts("Items. "), "the item menu");
  Tap("right", kBtnRight, 10); Expect(strstr(s_said, "row ") != NULL, "an item with its row");
  Chord("right trigger + left, in the menu", kRt, kBtnLeft, false); Expect(!strcmp(s_said, "8 bombs, 23 arrows."), "the counts");
  Chord("left trigger + Y, in the menu", kLt, kBtnY, false); Expect(strstr(s_said, "row ") != NULL, "the whole menu");
  Tap("Start, to close", kBtnStart, 90); Expect(Playing(), "back in play");
  // The world map.
  Tap("Y, the world map", kBtnY, 200); Expect(!Playing(), "the world map");
  Chord("right trigger + up, on the map", kRt, kBtnUp, false); Expect(!strcmp(s_said, kNotShown), kNotShown);
  Tap("Y, the whole map", kBtnY, 60);
  Tap("Y, to close", kBtnY, 200); Expect(Playing(), "back in play");
  Chord("right trigger + up, after the map", kRt, kBtnUp, false); Expect(Starts("Life: "), "Life");
  // Up goes in at the door, with the D-pad alone, and with the left stick while the trigger is held.
  Button(kBtnUp, true); Expect(Until(Indoors, 300), "D-pad up goes in at the door"); Button(kBtnUp, false); Frames(30);
  Chord("left trigger + Y, inside", kLt, kBtnY, false); Expect(Starts("Indoors"), "Indoors");
  LoadF(0, "again");
  Trigger(kRt, true); Stick(0, -1); Expect(Until(Indoors, 300), "the left stick goes in, with the right trigger held"); Stick(0, 0); Trigger(kRt, false);
}

static void InVillage(void) {
  LoadF(1, "the village, flute on Y");
  Chord("right trigger + right", kRt, kBtnRight, false); Expect(!strcmp(s_said, "Flute."), "Flute.");
  s_said[0] = 0; Button(kBtnX, true); Frames(8); Button(kBtnX, false);
  Expect(Until(FluteMapOpen, 900), "the flute map"); Frames(30); Said("X, the flute");
  Expect(!strcmp(s_said, "Map. You: village. 1, mountain."), "the opening line");
  Tap("D-pad right", kBtnRight, 10); Expect(Starts("2, "), "2");
  s_said[0] = 0; Stick(1, 0); Frames(8); Stick(0, 0); Frames(10); Said("stick right"); Expect(Starts("3, "), "3");
  Tap("D-pad left", kBtnLeft, 10); Expect(Starts("2, "), "2");
  Chord("left trigger + Y", kLt, kBtnY, false); Expect(Starts("Map. 2, "), "where the cursor is");
  Chord("right trigger + right", kRt, kBtnRight, false); Expect(!strcmp(s_said, "Status not shown."), "Status not shown.");
  Tap("D-pad right", kBtnRight, 10); Tap("D-pad right", kBtnRight, 10); Expect(Starts("4, "), "4");
  Tap("B, to fly", kBtnB, 0); Expect(Until(Playing, 1500), "Link set down"); Frames(300);
  Expect(overworld_screen_index == 0x2C, "at number 4");
}

static void OnDungeonMap(int slot, const char *what, bool has_map) {
  LoadF(slot, what);
  Expect(Playing() && player_is_indoors, "in play, indoors");
  Chord("right trigger + up", kRt, kBtnUp, false); Expect(Starts("Life: "), "Life");
  Chord("right trigger + left", kRt, kBtnLeft, false); Expect(strstr(s_said, " key") != NULL, "the keys");
  Tap("Y, the map", kBtnY, 150); Expect(Starts("Map. "), "the opening line");
  Chord("left trigger + X", kLt, kBtnX, false); Expect(*s_said && strcmp(s_said, "Status not shown."), "the overview");
  Chord("left trigger + Y", kLt, kBtnY, false); Expect(*s_said, "the room in full");
  Chord("right trigger + right", kRt, kBtnRight, false); Expect(!strcmp(s_said, "Status not shown."), "Status not shown.");
  static const int kWalk[] = {kBtnUp, kBtnUp, kBtnLeft, kBtnLeft, kBtnDown, kBtnDown, kBtnRight, kBtnRight};
  static const char *const kNames[] = {"up", "up", "left", "left", "down", "down", "right", "right"};
  bool not_shown = false;
  for (int i = 0; i < countof(kWalk); i++) {
    Tap(kNames[i], kWalk[i], 20); Expect(*s_said, "something for each move");
    not_shown |= strstr(s_said, "Not shown.") != NULL;
  }
  Expect(not_shown == !has_map, has_map ? "every opening shown" : "\"Not shown.\" on the way round");
  s_said[0] = 0; Stick(0, -1); Frames(8); Stick(0, 0); Frames(20); Said("stick up"); Expect(*s_said, "the stick moves the cursor");
  Tap("right bumper", kBtnRb, 60); Expect(*s_said, "a floor up");
  Tap("right bumper", kBtnRb, 60); Tap("left bumper", kBtnLb, 60); Expect(*s_said, "a floor down");
  Tap("left bumper", kBtnLb, 60); Tap("left bumper", kBtnLb, 60);
  Tap("Y, to close", kBtnY, 150); Expect(Playing(), "back in play");
}

static int Check(void) {
  ParseConfigFile("zelda3.ini");
  static const struct { int mod, btn, cmd; } kWant[] = {
    {kGamepadBtn_L2, kGamepadBtn_A, kKeys_AccRepeat}, {kGamepadBtn_L2, kGamepadBtn_B, kKeys_AccStopSpeech},
    {kGamepadBtn_L2, kGamepadBtn_Y, kKeys_AccDescribe}, {kGamepadBtn_L2, kGamepadBtn_X, kKeys_AccPathToggle},
    {kGamepadBtn_R2, kGamepadBtn_DpadUp, kKeys_AccLife}, {kGamepadBtn_R2, kGamepadBtn_DpadDown, kKeys_AccRupees},
    {kGamepadBtn_R2, kGamepadBtn_DpadLeft, kKeys_AccAmmo}, {kGamepadBtn_R2, kGamepadBtn_DpadRight, kKeys_AccItem},
  };
  Expect(FindCmdForSdlKey(SDLK_e, KMOD_LCTRL) == kKeys_CheatWalkThroughWalls, "Ctrl+E is still the port's");
  for (int i = 0; i < countof(kWant); i++)
    Expect(FindCmdForGamepadButton(kWant[i].btn, 1 << kWant[i].mod | 1 << kWant[i].btn) == kWant[i].cmd &&
           FindCmdForGamepadButton(kWant[i].btn, 1 << kWant[i].btn) <= kKeys_Controls_Last, "the binding in zelda3.ini");
  OnHouse();
  InVillage();
  OnDungeonMap(2, "the Eastern Palace, with the map and compass", true);
  OnDungeonMap(3, "the Desert Palace, without the map", false);
  for (int i = 0; i < 4; i++) Idle(i);
  printf("%d checks passed, %d failed\n", s_ok, s_bad);
  return s_bad != 0;
}

static int Survey(void) {
  for (int c = 0; c < 13; c++) {
    Load(256 + c); Run(0, 20);
    printf("chapter %d ends: module %02X/%02X, indoors %d, area %02X, health %d of %d, magic %d, rupees %d, bombs %d, arrows %d, item %d, flute %d, at %d, %d\n",
           c + 1, main_module_index, submodule_index, player_is_indoors, overworld_screen_index, link_health_current, link_health_capacity,
           link_magic_power, link_rupees_goal, link_item_bombs, link_num_arrows, hud_cur_item, link_item_flute, link_x_coord, link_y_coord);
  }
  for (int c = 0; c < 5; c++) {
    SaveLoadSlot(kSaveLoad_Replay, 256 + c);
    for (int f = 0, last = -1; f < 120000; f++) {
      Run(0, 1);
      if (main_module_index != 7 || submodule_index || cur_palace_index_x2 == 0xff) continue;
      int bit = 0x8000 >> (cur_palace_index_x2 >> 1), map = !!(link_dungeon_map & bit), compass = !!(link_compass & bit);
      int key = cur_palace_index_x2 << 16 | dung_cur_floor << 8 | map << 7 | compass << 6 | (link_num_keys & 15);
      if (key == last) continue;
      last = key;
      printf("chapter %d frame %d: palace %d floor %d room %02X, map %d, compass %d, keys %d\n", c + 1, f,
             cur_palace_index_x2 >> 1, (int8)dung_cur_floor, dungeon_room_index, map, compass, link_num_keys);
    }
  }
  return 0;
}

static int Pads(void) {
  if (SDL_Init(SDL_INIT_GAMECONTROLLER)) return printf("SDL: %s\n", SDL_GetError()), 1;
  for (int i = 0; i < 20; i++) { SDL_PumpEvents(); SDL_Delay(50); }
  int n = SDL_NumJoysticks();
  printf("%d found\n", n);
  for (int i = 0; i < n; i++)
    printf("%d: %s, %s\n", i + 1, SDL_JoystickNameForIndex(i), SDL_IsGameController(i) ? "used by the game" : "not a controller the game can use");
  return 0;
}

int main(int argc, char **argv) {
  StartGame();
  if (argc > 1 && !strcmp(argv[1], "saves")) return Saves();
  if (argc > 1 && !strcmp(argv[1], "check")) return Check();
  if (argc > 1 && !strcmp(argv[1], "pads")) return Pads();
  if (argc > 1 && !strcmp(argv[1], "survey")) return Survey();
  return printf("modes: saves, check, pads, survey\n"), 1;
}
