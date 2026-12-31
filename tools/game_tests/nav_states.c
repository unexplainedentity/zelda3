// Makes the save states F1 to F5 for trying the pathfinder and the bump by ear in the real game: Link's house, outside it,
// the village, a dungeon room and a dark room, each taken from a chapter replay at a moment where Link can stand unhurt.
// Written 2026-12-30. Build and run it with windowless.ps1 -Program nav_states -Mode saves; saves1 to saves5 make one of them.
// Mode nolamp makes F10 from the F5 that is in saves\: the same dark room without the lamp, set as the game sets it when Link
// comes in without one (compared by picture and registers, 2027-01-01).
#include "windowless.h"
#include "src/access/nav_scan.h"
#include "src/hud.h"

static void ModTick(void) {}
enum { kGameFrame = 48000 / 60 };  // samples of sound a frame

static bool Free(void) {
  return (main_module_index == 7 || main_module_index == 9) && submodule_index == 0 && link_player_handler_state == 0 && !flag_is_link_immobilized;
}
// How many kinds of thing are in view; people, chests and enemies make a place worth hearing.
static int Kinds(void) {
  NavThing t[kNavMax];
  bool have[kCue_Count] = {0};
  int n = NavScan(t), kinds = 0;
  for (int i = 0; i < n; i++) if (!have[t[i].cue]) have[t[i].cue] = true, kinds++;
  return n > 9 ? 0 : kinds;
}
// Whether Link can stand there for 10 seconds unhurt, so that the player can listen in peace.
static bool Safe(int slot) {
  SaveLoadSlot(kSaveLoad_Load, slot);
  int health = link_health_current;
  for (int f = 0; f < 600; f++) {
    ZeldaRunFrame(0);
    if (link_health_current < health || main_module_index != 7 && main_module_index != 9) return false;
  }
  return true;
}
// Saves, in a slot, the best safe moment of a chapter's replay for which the test holds.
static bool Find(int slot, int chapter, int frames, bool (*here)(void)) {
  enum { kApart = 300, kTries = 12 };
  static int16 unheard[kGameFrame * 2];
  struct { int kinds, at; } best[kTries] = {0};  // one for each stretch of the replay, the richest first
  SaveLoadSlot(kSaveLoad_Replay, 256 + chapter - 1);
  for (int f = 0; f < frames && ZeldaRunFrame(0); f++) {
    if (f % 8 || !Free() || !here()) continue;
    int k = Kinds(), i = 0;
    for (i = 0; i < kTries && best[i].kinds && f - best[i].at >= kApart; i++) {}
    if (i < kTries && best[i].kinds) {      // the same stretch: keep the better
      if (k > best[i].kinds) best[i].kinds = k, best[i].at = f;
    } else if (k > best[kTries - 1].kinds) {
      best[kTries - 1].kinds = k, best[kTries - 1].at = f;
    }
    for (int j = kTries - 1; j > 0; j--)
      if (best[j].kinds > best[j - 1].kinds) { int x = best[j].kinds, y = best[j].at; best[j] = best[j - 1]; best[j - 1].kinds = x, best[j - 1].at = y; }
  }
  for (int i = 0; i < kTries && best[i].kinds; i++)
    for (int sound = 0; sound < 2; sound++) {  // once to see that it is safe, once more for the music
      SaveLoadSlot(kSaveLoad_Replay, 256 + chapter - 1);
      for (int f = 0; f <= best[i].at; f++) {
        ZeldaRunFrame(0);
        if (sound) ZeldaRenderAudio(unheard, kGameFrame, 2);  // or the state would load without it
      }
      PatchCommand('l');
      SaveLoadSlot(kSaveLoad_Save, slot);
      if (sound) return SaveLoadSlot(kSaveLoad_Load, slot), true;
      if (!Safe(slot)) break;
    }
  return false;
}
static bool InHouse(void) { return player_is_indoors && dungeon_room_index == 0x104; }
static bool AtHouse(void) { return !player_is_indoors && overworld_screen_index == 0x2C; }
static bool InVillage(void) { return !player_is_indoors && overworld_screen_index == 0x18; }
static bool InDungeon(void) {  // a real one, not a cave, with something alive in view and things both near and far
  if (!player_is_indoors || cur_palace_index_x2 == 0xff || dung_want_lights_out) return false;
  NavThing t[kNavMax];
  int n = NavScan(t), alive = 0, far = 0;
  for (int i = 0; i < n; i++) {
    float d = NavScan_Distance(&t[i]);
    alive += t[i].key && t[i].key <= 16 && t[i].cue > kCue_Item && t[i].cue < kCue_Block && d > 3;
    far += d > 3;
  }
  return alive && far >= 3 && n - far >= 2;
}
static bool InTheDark(void) {  // with the lamp, and something in its light
  NavThing t[kNavMax];
  return player_is_indoors && dung_want_lights_out && dung_num_lit_torches == 0 && hdr_dungeon_dark_with_lantern && NavScan(t) >= 2;
}
static const struct { const char *name; int chapter, frames; bool (*here)(void); } kPlaces[] = {
  {"Link's house", 1, 9000, InHouse}, {"outside it", 1, 12000, AtHouse}, {"the village", 2, 60000, InVillage}, {"a dungeon room", 2, 90000, InDungeon},
  {"a dark room", 2, 103000, InTheDark},
};

static int Saves(int only) {  // -1: all four
  int bad = 0;
  for (int i = 0; i < countof(kPlaces); i++) {
    if (only >= 0 && i != only) continue;
    bool ok = Find(i, kPlaces[i].chapter, kPlaces[i].frames, kPlaces[i].here);
    bad += !ok;
    printf("F%d, %s: %s (module %02X/%02X, area %02X, room %03X, at %d, %d)\n", i + 1, kPlaces[i].name, ok ? "made" : "NOT MADE",
           main_module_index, submodule_index, overworld_screen_index, dungeon_room_index, link_x_coord, link_y_coord);
  }
  return bad;
}

static int NoLamp(void) {
  static int16 unheard[kGameFrame * 2];
  Load(4);
  link_item_torch = 0, hdr_dungeon_dark_with_lantern = 0, TS_copy = 0;
  Hud_SearchForEquippedItem(); Hud_UpdateEquippedItem(); Hud_Rebuild();
  for (int i = 0; i < 10; i++) Run(0, 1), ZeldaRenderAudio(unheard, kGameFrame, 2);
  bool ok = player_is_indoors && dung_want_lights_out && !dung_num_lit_torches && Free();
  if (ok) SaveLoadSlot(kSaveLoad_Save, 9);
  printf("F10, the dark room without the lamp: %s (room %03X)\n", ok ? "made" : "NOT MADE", dungeon_room_index);
  return !ok;
}

int main(int argc, char **argv) {
  const char *mode = argc > 1 ? argv[1] : "";
  StartGame();
  if (!strcmp(mode, "nolamp")) return NoLamp();
  if (!strncmp(mode, "saves", 5)) return Saves(mode[5] ? mode[5] - '1' : -1);
  return printf("modes: saves, saves1 to saves5, nolamp\n"), 1;
}
