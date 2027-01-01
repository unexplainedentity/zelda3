// The sounds of torches being lit and going out (src/access/torches.c), checked with the game's own code and no window or sound
// device (written 2027-01-01). Build and run it with windowless.ps1 -Program torch_rooms. Modes:
//   rooms       Enters every room that has torches to light, by the game's own table, lights them all, one by one from the last,
//               and waits until they have gone out. All but Ganon's, which chapter 13 has. Checks each sound: its number against the pathfinder's list, the room's own
//               sounds, and that nothing sounds on coming in.
//   lamp        Below the room of F5, Link lights the three torches with the lamp and waits; then a save state, the item menu and
//               a shot of the fire rod. Writes torches.wav, the game's sound and the mod's together (local, never to be
//               committed). Needs the save states of nav_states.c in saves\.
//   finds       What the lamp and a torch show for the first time, as it is spoken (FindSpeech), along a walk through F5's room: each
//               thing once, after the torch's own message, and never the door Link has come in by.
//   chapter1 .. chapter13   Replays a chapter and checks that there is one sound for every torch that is lit or goes out while
//               Link is in the room, and no other.
#include "windowless.h"
#include "src/access/access.h"
#include "src/access/bump.h"
#include "src/access/cues.h"
#include "src/access/nav_scan.h"
#include "src/access/pathfinder.h"
#include "src/access/torches.h"
#include "src/assets.h"
#include "src/dungeon.h"
#include "src/hud.h"
#include "src/misc.h"

// What is said, with the frame it is said in.
static int s_ok, s_bad, s_wrote, s_frame;
static FILE *s_wav;
static int s_samples;
static void Mix(void) {  // one frame of sound
  static int16 game[1600], out[1600];
  static float mod[1600];
  ZeldaRenderAudio(game, 800, 2); Cues_Mix(mod, 800);
  for (int i = 0; i < 1600; i++) { float x = game[i] + mod[i] * 32767; out[i] = x > 32767 ? 32767 : x < -32768 ? -32768 : (int16)x; }
  fwrite(out, 1, sizeof(out), s_wav); s_samples += 800;
}
static void ModTick(void) {
  static uint8 ram[0x20000], sram[0x2000];
  memcpy(ram, g_ram, sizeof(ram)), memcpy(sram, g_zenv.sram, sizeof(sram));
  int before = g_torches_played.count;
  Pathfinder_Tick(); Bump_Tick(); Torches_Tick();
  if (memcmp(ram, g_ram, sizeof(ram)) || memcmp(sram, g_zenv.sram, sizeof(sram))) s_wrote++;
  s_frame++;
  if (s_wav) {
    static int lines; if (s_lines != lines) { lines = s_lines; printf("  %6.2f s: says \"%s\"\n", s_frame / 60.0, s_latest); }
    for (int i = before; i < g_torches_played.count; i++) printf("  %6.2f s: %s\n", s_frame / 60.0, CueBank_Name(g_torches_played.cue[i % 16]));
    Mix();
  }
}
static bool Expect(bool ok, const char *what) { if (ok) s_ok++; else s_bad++, printf("  WRONG: %s\n", what); return ok; }
static void Calm(void) { for (int k = 0; k < 16; k++) sprite_state[k] = 0; link_health_current = link_health_capacity; }
static void Go(int key, int n) { while (n-- > 0) Calm(), Run(key, 1); }
static int Played(int back) { return g_torches_played.cue[(g_torches_played.count - 1 - back + 16) % 16]; }
static int InTable(int room) {  // how many torches to light a room has
  const uint16 *t = kTorchDataInit, *end = t + kTorchDataInit_SIZE / 2;
  while (t < end) {
    int r = *t++, n = 0;
    while (t < end && *t != 0xffff) t++, n++;
    t++;
    if (r == room) return n;
  }
  return 0;
}
static bool Burns(int i) { return dung_object_tilemap_pos[(dung_index_of_torches_start >> 1) + i] >> 15; }

// Puts Link in a room through the game's own way in, beside one of its torches, on one side of it. False if he can't stay there.
static bool EnterAt(int room, int torch, int side) {
  enum { kWay = 38 };  // the entrance that is borrowed
  int away = 24 + side / 4 * 24;
  side &= 3;
  Load(256 + 1); Run(0, 10);
  memset(save_dung_info, 0, 296 * 2);
  uint16 pos = 0;
  for (const uint16 *t = kTorchDataInit; ; t++) if (t[0] == room && (t == kTorchDataInit || t[-1] == 0xffff)) { pos = t[1 + torch]; break; }
  int x = ((pos & 0x1fff) >> 1 & 63) * 8 + 8, y = ((pos & 0x1fff) >> 7) * 8 + 8 + (side == 0) * away - (side == 1) * away, left = (room & 15) * 512, top = (room >> 4) * 512;
  x += (side == 2) * away - (side == 3) * away;
  uint16 was[5] = {kEntranceData_rooms[kWay], kEntranceData_scrollX[kWay], kEntranceData_scrollY[kWay], kEntranceData_playerX[kWay], kEntranceData_playerY[kWay]};
  kEntranceData_rooms[kWay] = room, kEntranceData_scrollX[kWay] = left + (x & 256), kEntranceData_scrollY[kWay] = top + (y & 256) + 16;
  kEntranceData_playerX[kWay] = left + x - 8, kEntranceData_playerY[kWay] = top + y - 16;
  which_entrance = kWay, main_module_index = 6, submodule_index = subsubmodule_index = 0, player_is_indoors = 1, nmi_load_bg_from_vram = 0;
  for (int n = 0; n < 600 && !(main_module_index == 7 && submodule_index == 0); n++) Go(0, 1);
  kEntranceData_rooms[kWay] = was[0], kEntranceData_scrollX[kWay] = was[1], kEntranceData_scrollY[kWay] = was[2], kEntranceData_playerX[kWay] = was[3], kEntranceData_playerY[kWay] = was[4];
  Go(0, 60);
  return main_module_index == 7 && dungeon_room_index == room && Nav_Walking() && !link_player_handler_state;
}
static int s_torch, s_side, s_room_sounds;
static bool Enter(int room) {
  for (int k = 0; k < InTable(room) * 20; k++) if (EnterAt(room, k / 20, k % 20)) return s_torch = k / 20, s_side = k % 20, true;
  return false;
}

static char s_words[16][24];
// Keeps the words for a torch's place out of its message; the message itself if it is one, or what it should be like.
static const char *Words(int i, const char *said) {
  static const char *const kPlaces[9] = {"Top left", "Top center", "Top right", "Left", "Center", "Right", "Bottom left", "Bottom center", "Bottom right"};
  for (int k = 0; k < 9; k++) {
    char want[48]; snprintf(want, sizeof(want), "%s torch lit.", kPlaces[k]);
    if (!strcmp(said, want)) return snprintf(s_words[i], sizeof(s_words[i]), "%s", kPlaces[k]), said;
  }
  return "one of the nine places";
}
static int Rooms(void) {
  int rooms = 0, torches = 0, most = 0;
  for (int room = 1; room < 320; room++) {  // not Ganon's, 0: without him its last door opens, with him Link can't be still. Chapter 13 has it.
    int n = InTable(room);
    if (!n) continue;
    int start;
    if (!Expect(Enter(room), "in the room")) { printf("    room %03X, in %03X, module %02X/%02X\n", room, dungeon_room_index, main_module_index, submodule_index); continue; }
    rooms++, torches += n, most = IntMax(most, n);
    s_room_sounds = g_torches_played.count; EnterAt(room, s_torch, s_side); start = s_room_sounds;  // once more, now that it is known where he can stand
    bool good = Expect(g_torches_played.count == start, "nothing sounds on coming in"), flagged = dung_want_lights_out, dark = flagged;
    { int burn = 0; for (int i = 0; i < n; i++) burn += Burns(i); if (dung_num_lit_torches > burn) dark = false; }  // another light that never goes out
    int number[16] = {0}, things;
    const PathThing *list = Pathfinder_List(&things);
    for (int i = 0; i < things; i++) if (list[i].t.cue == kCue_Torch) number[list[i].t.key & 15] = list[i].many ? list[i].num : 1;
    for (int i = 0; i < n; i++) good &= Expect(number[i] >= 1 && number[i] <= n, "the torch is in the list, with its number");
    int lit_before = 0; bool told = false;
    for (int i = 0; i < n; i++) lit_before += Burns(i);
    if (lit_before) {  // burning as he comes in: these go out only by someone's doing
      printf("  room %03X: %d of %d burn on coming in\n", room, lit_before, n);
      for (int i = 0; i < n; i++) if (Burns(i)) { byte_7E0333 = 0xC0 + i; Dungeon_ExtinguishTorch(); Go(0, 60); }
      good &= Expect(g_torches_played.count == start + lit_before + dark && (!dark || Played(0) == kCue_RoomDark), "each going out, and the dark");
    }
    for (int i = n - 1, left = n; i >= 0; i--) {
      start = g_torches_played.count;
      s_said[0] = 0; byte_7E0333 = 0xC0 + i; Dungeon_LightTorch(); Go(0, 2);
      good &= Expect(g_torches_played.count == start + 1 && Played(0) == kCue_TorchLit + number[i] - 1, "the torch's own sound at once");
      if (!good && !told) told = true, printf("    room %03X, torch %d of %d: burns %d, module %02X/%02X, walking %d, Link %d,%d state %d, sounds %d, last %s\n", room, i, n, Burns(i), main_module_index, submodule_index, Nav_Walking(), link_x_coord & 511, link_y_coord & 511, link_player_handler_state, g_torches_played.count - start, CueBank_Name(Played(0)));
      good &= Expect(!*s_said, "not a word while it sounds");
      Go(0, 68);
      good &= Expect(!strcmp(s_said, n == 1 ? "Torch lit." : left == 1 ? "All torches lit." : Words(i, s_said)), "its message");
      good &= Expect(g_torches_played.count == start + 1 + (--left == 0) && (left || Played(0) == kCue_RoomLit), "the room's sound after the last, and only then");
    }
    start = g_torches_played.count;
    s_said[0] = 0;
    int out = 0; bool was[16]; for (int i = 0; i < n; i++) was[i] = true;
    for (int f = 0; f < 1100 && main_module_index == 7; f++) {
      int count = g_torches_played.count;
      Go(0, 1);
      for (int i = 0; i < n; i++) if (was[i] && !Burns(i)) { was[i] = false, out++; good &= Expect(g_torches_played.count > count && Played(0) == kCue_TorchOut + number[i] - 1, "its sound in the same frame as it goes out"); }
    }
    good &= Expect(out == n && g_torches_played.count == start + n + dark && (!dark || Played(0) == kCue_RoomDark), "all out, and the dark's sound in a dark room only");
    good &= Expect(!strcmp(s_said, !flagged ? "" : n == 1 ? "Torch out." : "All torches out."), "of those going out only the last is spoken, in the dark");
    if (n > 1) {  // the first, which was the last of all before
      s_said[0] = 0; byte_7E0333 = 0xC0; Dungeon_LightTorch(); Go(0, 70); Words(0, s_said);
      printf("PLACES %03X", room); for (int i = 1; i <= n; i++) for (int k = 0; k < n; k++) if (number[k] == i) printf("%s %d %s", i > 1 ? "," : "", i, s_words[k]); printf("\n");
    }
    if (!good) printf("    room %03X: %d torches, dark %d, out %d, sounds %d\n", room, n, dark, out, g_torches_played.count - start);
  }
  printf("%d rooms, %d torches, at most %d in one\n", rooms, torches, most);
  return 0;
}

static void To(int x, int y) {
  for (int f = 0; f < 900; f++) {
    NavPlace p = NavScan_Place(); int dx = x - (NavScan_LinkX() - p.x), dy = y - (NavScan_LinkY() - p.y);
    if (abs(dx) <= 1 && abs(dy) <= 1) break;
    Go((abs(dx) > 1 ? dx < 0 ? kLeft : kRight : 0) | (abs(dy) > 1 ? dy < 0 ? kUp : kDown : 0), 1);
  }
}
static void Use(int item, int way) { hud_cur_item = item; Hud_UpdateEquippedItem(); Go(way, 12); Go(kY, 4); Go(0, 8); }
static void Lamp(void) {
  static int16 unheard[1600];
  Load(4); Run(0, 20); for (int i = 0; i < 140; i++) { Calm(); Run(kDown, 1); ZeldaRenderAudio(unheard, 800, 2); }
  for (int i = 0; i < 30; i++) Go(0, 1), ZeldaRenderAudio(unheard, 800, 2);
  s_wav = fopen("torches.wav", "wb"); char head[44] = {0}; fwrite(head, 1, 44, s_wav); s_frame = 0;
  int start = g_torches_played.count;
  Go(0, 60); To(256, 342); Use(11, kUp); To(318, 462); Use(11, kRight); To(194, 462); Use(11, kLeft); Go(0, 60);
  static const int kLit[4] = {kCue_TorchLit, kCue_TorchLit + 2, kCue_TorchLit + 1, kCue_RoomLit}, kOut[4] = {kCue_TorchOut, kCue_TorchOut + 2, kCue_TorchOut + 1, kCue_RoomDark};
  Expect(!strcmp(s_said, "Torch 1. Top center torch lit. Torch 3. Bottom right torch lit. Torch 2. All torches lit."), "the three messages, after the name of each as he walks into it"); s_said[0] = 0;
  Expect(g_torches_played.count == start + 4, "three torches and the room"); for (int i = 0; i < 4; i++) Expect(Played(3 - i) == kLit[i], "1, 3, 2, all");
  Go(0, 900); Expect(!strcmp(s_said, "All torches out."), "one message for all going out"); Expect(g_torches_played.count == start + 8, "three out and the dark"); for (int i = 0; i < 4; i++) Expect(Played(3 - i) == kOut[i], "out: 1, 3, 2, dark");
  int rate = 48000, bytes = s_samples * 4, v; short w;
  fseek(s_wav, 0, SEEK_SET); fwrite("RIFF", 1, 4, s_wav); v = 36 + bytes; fwrite(&v, 4, 1, s_wav); fwrite("WAVEfmt ", 1, 8, s_wav); v = 16; fwrite(&v, 4, 1, s_wav);
  w = 1; fwrite(&w, 2, 1, s_wav); w = 2; fwrite(&w, 2, 1, s_wav); fwrite(&rate, 4, 1, s_wav); v = rate * 4; fwrite(&v, 4, 1, s_wav); w = 4; fwrite(&w, 2, 1, s_wav); w = 16; fwrite(&w, 2, 1, s_wav);
  fwrite("data", 1, 4, s_wav); fwrite(&bytes, 4, 1, s_wav); fclose(s_wav); s_wav = NULL;
  // The lamp beside a burning torch, and at nothing.
  link_magic_power = 128; To(256, 342); Use(11, kUp); start = g_torches_played.count; Expect(Played(0) == kCue_TorchLit, "torch 1 again");
  Go(0, 60); Use(11, kUp); Go(0, 60); To(256, 400); Use(11, kDown); Go(0, 60); Expect(g_torches_played.count == start, "nothing for the lamp at a burning torch, or at nothing");
  // The item menu, while it burns: it goes out afterwards, with its sound.
  Go(1 << 3, 2); Go(0, 90); Expect(main_module_index == 14, "the item menu is open"); Go(0, 900); Go(1 << 3, 2); Go(0, 90);
  Expect(main_module_index == 7 && Burns(0) && g_torches_played.count == start, "closed: still burning, nothing sounded");
  Go(0, 900); Expect(!Burns(0) && g_torches_played.count == start + 2 && Played(1) == kCue_TorchOut && Played(0) == kCue_RoomDark, "then out, and dark");
  // The fire rod, from seven squares away.
  link_item_fire_rod = 1, link_magic_power = 128; To(256, 440); start = g_torches_played.count; Use(6, kUp); Go(0, 60); Expect(g_torches_played.count == start + 1 && Played(0) == kCue_TorchLit, "the fire rod");
  // A save state from before: the torch isn't lit there, but nothing went out.
  start = g_torches_played.count; Load(4); Go(0, 120); Expect(g_torches_played.count == start && !*s_said, "nothing for a save state");
  // Two lit at nearly the same time: both are spoken of, each in its turn. And with the speech off, not a word.
  Go(kDown, 140); Go(0, 30); s_said[0] = 0; byte_7E0333 = 0xC0; Dungeon_LightTorch(); Go(0, 10); byte_7E0333 = 0xC2; Dungeon_LightTorch(); Go(0, 80);
  Expect(!strcmp(s_said, "Top center torch lit. Bottom right torch lit."), "two at nearly the same time");
  s_said[0] = 0; g_access_config.torch_speech = false; byte_7E0333 = 0xC1; Dungeon_LightTorch(); Go(0, 1000); Expect(!*s_said && !Burns(0) && !Burns(1), "TorchSpeech 0: nothing said"); g_access_config.torch_speech = true;
  // With the beacon leading to the next torch: how long the message has before a direction follows.
  Load(4); Go(kDown, 140); Go(0, 30); To(256, 342); Use(11, kUp); Go(0, 4); s_said[0] = 0;
  Pathfinder_Step(1); Go(0, 1); for (int i = 0; i < 30 && !strstr(s_said, "Torch 3"); i++) s_said[0] = 0, Pathfinder_Step(1), Go(0, 1);
  Pathfinder_Toggle(); Go(0, 1); Expect(strstr(s_said, "Beacon on. Torch 3") != NULL, "the beacon to torch 3");
  int lines = s_lines, at = -1, next = -1; byte_7E0333 = 0xC1; Dungeon_LightTorch();
  for (int f = 0; f < 400 && next < 0; f++) { Go(0, 1); if (s_lines != lines) { lines = s_lines; if (at < 0 && !strcmp(s_latest, "Bottom left torch lit.")) at = f; else if (at >= 0) next = f; } }
  printf("  message after %d frames, the next direction %d frames after it: %s\n", at, next - at, s_latest); Expect(at > 0 && next - at >= 90, "a second and a half for the message");
}

// Prints each line with its time, and keeps them all.
static char s_all_said[8192];
static void Walk(int x, int y, const char *what) {
  int from = s_lines; printf("%s\n", what); s_said[0] = 0;
  if (x) To(x, y); Go(0, 100);
  if (s_lines > from) printf("      %s\n", s_said);
  snprintf(s_all_said + strlen(s_all_said), sizeof(s_all_said) - strlen(s_all_said), "%s ", s_said);
}
static int Times(const char *what) { int n = 0; for (const char *s = s_all_said; (s = strstr(s, what)); s++) n++; return n; }
static void Finds(void) {
  g_access_config.touch_speech = false; g_access_config.dark_list = kDarkList_Seen;
  s_said[0] = 0; Load(4); Walk(0, 0, "F5"); Expect(!strcmp(s_said, "2 rupees."), "the two rupees in the light, and not the door he stands in");
  Go(kDown, 140); Walk(0, 0, "down through Door 2"); Expect(!*s_said, "nothing new, and the door he came by isn't news");
  Walk(320, 332, "west along the hallway"); Expect(!strncmp(s_said, "Torch 1, ", 9) && strstr(s_said, "west, 1 north."), "the first torch, with its place");
  Walk(256, 342, "to the torch"); Walk(222, 342, "a little further"); Expect(!strncmp(s_said, "Pot, ", 5), "the pot");
  Walk(256, 342, "back"); Expect(!*s_said, "nothing is said twice");
  Use(11, kUp); Walk(0, 0, "torch 1 lit by the lamp"); Expect(!strncmp(s_said, "Top center torch lit. 2 torches, ", 33) && strstr(s_said, "door") && !strstr(s_said, "pot") && !strstr(s_said, "upee"), "first the torch's place, then what it shows, only the new");
  Walk(384, 336, "to Door 2"); Go(kUp, 150); Walk(0, 0, "up through it, by the torch's light"); Expect(strstr(s_said, "16 rupees.") != NULL, "the other rupees");
  Go(0, 900); Walk(0, 0, "the torch is out"); Go(kDown, 150); Walk(256, 408, "down again, to the middle of the chamber"); Expect(!strstr(s_said, "Torch") && !strstr(s_said, "Door"), "nothing is said twice");
  Expect(Times("Torch 1,") == 1 && Times("2 torches") == 1 && Times("Pot,") + Times("pot") == 1 && Times("16 rupees") == 1 && Times("2 rupees") == 1, "each thing once in all");
  // With the beacon on: not a word of it until he is there.
  Load(4); Go(kDown, 140); Go(0, 100); Walk(320, 332, "to where torch 1 is in the light"); for (int i = 0; i < 9 && !strstr(s_said, "Torch 1,"); i++) s_said[0] = 0, Pathfinder_Step(1), Go(0, 1);
  s_said[0] = 0; Pathfinder_Toggle(); Go(0, 1); Expect(g_path_beacon.on && strstr(s_said, "Beacon on. Torch 1."), "the beacon to it");
  s_said[0] = 0; To(290, 342); To(222, 342); Go(kLeft, 2); Go(0, 60); Expect(g_path_beacon.on && !strstr(s_said, "Pot,"), "past it, where the pot is in the light: nothing of the pot"); printf("  %s\n", s_said);
  s_said[0] = 0; Pathfinder_Toggle(); Go(0, 120); Expect(strstr(s_said, "Pot,") != NULL, "the pot once the beacon is off"); printf("  %s\n", s_said);
  Load(4); s_said[0] = 0; Go(0, 30); Pathfinder_Step(1); Go(0, 1); Pathfinder_Step(1); Go(0, 1); Pathfinder_Step(1); Go(0, 1); s_said[0] = 0; Go(0, 200); Expect(!*s_said, "what he has heard in the list already isn't said again");
  g_access_config.find_speech = false; Load(4); s_said[0] = 0; Go(0, 200); Expect(!*s_said, "FindSpeech 0");
  Load(9); g_access_config.find_speech = kFindSpeech_All; s_said[0] = 0; Go(0, 30); Go(kUp, 60); Go(0, 100); Expect(!*s_said, "without the lamp nothing");
  Load(0); s_said[0] = 0; Go(0, 200); Expect(!*s_said, "nor in a room with light");
}

static void Chapter(int chapter) {
  SaveLoadSlot(kSaveLoad_Replay, 256 + chapter - 1);
  int frames = 0, lit = 0, out = 0, start = g_torches_played.count, room_lit = 0, room_dark = 0, wrong = 0, seen = start, ganon = 0;
  uint16 was = 0; int was_room = -1;
  for (; frames < 400000 && ZeldaRunFrame(0); frames++) {
    bool here = main_module_index == 7 && submodule_index != 14;  // whatever goes on, but for the spiral stairs: there the next room is loaded, with its own torches
    uint16 now = 0; int n = here ? InTable(dungeon_room_index) : 0, want = 0;
    for (int i = 0; i < n; i++) now |= Burns(i) << i;
    if (here && was_room == dungeon_room_index) for (int i = 0; i < n; i++) if ((was ^ now) >> i & 1) want++, ganon += !dungeon_room_index, *(now >> i & 1 ? &lit : &out) += 1;
    was = now, was_room = here ? dungeon_room_index : -1;
    ModTick();
    int got = 0;
    static int lines; if (s_lines != lines) { lines = s_lines; if (strstr(s_latest, "orch lit.") || strstr(s_latest, "orches") || strstr(s_latest, "orch out.")) printf("  %03X %s\n", dungeon_room_index, s_latest); else if (dung_want_lights_out && player_is_indoors && !strstr(s_latest, "sight")) printf("  NEWS %6.1f s %03X %s%s\n", frames / 60.0, dungeon_room_index, dung_num_lit_torches ? "(torch) " : "", s_latest); }
    for (; seen < g_torches_played.count; seen++) { int c = g_torches_played.cue[seen % 16]; if (c == kCue_RoomLit) room_lit++; else if (c == kCue_RoomDark) room_dark++; else got++; }
    if (got != want && wrong++ < 5) printf("  frame %d room %03X module %02X/%02X: %d torches changed, %d sounds\n", frames, dungeon_room_index, main_module_index, submodule_index, want, got);
  }
  Expect(!wrong, "one sound for each");
  printf("chapter %d: %d frames, lit %d, out %d, room lit %d, dark %d, in Ganon's room %d, frames that don't fit %d\n", chapter, frames, lit, out, room_lit, room_dark, ganon, wrong);
}

int main(int argc, char **argv) {
  const char *mode = argc > 1 ? argv[1] : "";
  StartGame();
  Cues_Init();
  g_access_config.find_speech = !strcmp(mode, "finds") || !strncmp(mode, "chapter", 7) ? kFindSpeech_All : kFindSpeech_Off;
  for (int cue = kCue_TorchLit; cue <= kCue_RoomDark; cue++) Expect(CueBank_Get(cue).count > 0, "the sound file");
  if (!strcmp(mode, "rooms")) Rooms();
  else if (!strcmp(mode, "lamp")) Lamp();
  else if (!strcmp(mode, "finds")) Finds();
  else if (!strncmp(mode, "chapter", 7)) Chapter(atoi(mode + 7));
  else return printf("modes: rooms, lamp, finds, chapter1 to chapter13\n"), 1;
  Expect(!s_wrote, "no game memory changed");
  printf("%d checks passed, %d failed\n", s_ok, s_bad);
  return s_bad != 0;
}
