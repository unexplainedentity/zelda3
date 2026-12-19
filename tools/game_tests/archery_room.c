// The archery game's room run by the game's own code, with no window, sound, speech or keys
// (written 2026-12-19). Build and run it with archery_room.ps1, which links it with the objects of
// the last Release build and runs it in an output folder holding copies of zelda3_assets.dat and
// saves\ref, so the repo's saves are not touched. It includes a copy of src/main.c whose main() is
// renamed. Speech is collected instead of spoken. Two modes:
//   sweep   Shoots from every free spot on Link's side of the room, all four ways, and counts what
//           each arrow ended in next to what src/access/archery.c said.
//   saves   Makes the two save states archery_check.ps1 loads in the real game, as ordinary slots:
//             saves\save1.sav  outside the house (chapter 7's replay, stopped as it walks past)
//             saves\save2.sav  in a game, lined up, with saves\aim.txt giving the frames at which
//                              to press Y for five hits in a row, then one for a hand and one
//                              for the curtain, each rehearsed here first.
// The save states hold game data: never commit them.
#include "main_copy.c"
#include <direct.h>
#include "src/access/speech.h"
#include "src/access/archery.h"
#include "src/dungeon.h"
#include "src/misc.h"
#include "src/player.h"
#include "src/sprite.h"
#include "src/ancilla.h"

static char s_said[8192];
bool Speech_Init(const SpeechSettings *s) { return true; }
const char *Speech_StartupProblem(void) { return NULL; }
void Speech_Shutdown(void) {}
void Speech_Poll(void) {}
void Speech_Say(const char *t, int f) { size_t n = strlen(s_said); snprintf(s_said + n, sizeof(s_said) - n, "%s%s", n ? " " : "", t); }
void Speech_LogNote(const char *t) {}
void Speech_RepeatLast(void) {}
void Speech_Stop(void) {}
const char *Speech_BackendName(void) { return "none"; }
int Speech_PrintBackendInfo(void) { return 0; }
void Speech_PrintCurrent(void) {}

enum { kUp = 1 << 4, kDown = 1 << 5, kLeft = 1 << 6, kRight = 1 << 7, kA = 1 << 8, kY = 1 << 1 };
static void Run(int input, int frames) { while (frames-- > 0) { ZeldaRunFrame(input); Archery_Tick(); } }
static void Load(int slot) { SaveLoadSlot(kSaveLoad_Load, slot); Run(0, 1); s_said[0] = 0; }

// --- sweep ---------------------------------------------------------------------------------
static void EnterRoom(void) {
  Init_LoadDefaultTileAttr();
  Link_Initialize();
  link_health_current = link_health_capacity = 0x50;
  link_rupees_goal = link_rupees_actual = 500;
  link_item_bow = 1; link_num_arrows = 25; link_item_moon_pearl = 1;
  savegame_is_darkworld = 0x40; overworld_screen_index = overworld_area_index = 0x69;
  sram_progress_indicator = 3;
  which_entrance = 89;
  main_module_index = 6; submodule_index = 0;
  for (int i = 0; i < 400 && !(main_module_index == 7 && submodule_index == 0); i++) Run(0, 1);
}
static bool Free(int x, int y) {
  for (int dy = 8; dy < 24; dy += 5) for (int dx = 0; dx < 16; dx += 5) {
    uint8 a = dung_bg2_attr_table[((y + dy) >> 3 & 63) * 64 + ((x + dx) >> 3)];
    if (a == 1 || a == 2 || a == 0x43 || (a >= 0x10 && a < 0x1c)) return false;
  }
  return true;
}
static int Sweep(void) {
  static const char *const kWay[4] = {"up", "down", "left", "right"};
  static struct { char key[128]; int n; } tally[64];
  static uint8 start[0x20000];
  int kinds = 0, shots = 0;
  EnterRoom();
  if (dungeon_room_index != 0x111) return printf("not in the room\n"), 1;
  sprite_ai_state[0] = 2;                        // as if the man had been paid
  Run(0, 60); Run(kUp, 45); Run(0, 5);           // out of the doorway, where Link can't shoot
  memcpy(start, g_ram, sizeof(start));
  for (int y = 0x1a0; y < 0x1d8; y += 8) for (int x = 0x10; x <= 0xe8; x += 8) for (int d = 0; d < 4 && Free(x, y); d++) {
    memcpy(g_ram, start, sizeof(start));
    Run(0, (x * 7 + y * 13 + d * 31) % 97);      // the targets and hands at different places
    link_x_coord = 0x200 + x; link_y_coord = 0x2200 + y; link_direction_facing = d * 2;
    s_said[0] = 0;
    int slot = -1, f = 0;
    for (; f < 250; f++) {
      Run(f < 4 ? kY : 0, 1);
      for (int k = 0; k < 5 && slot < 0; k++) if (ancilla_type[k] == 9) slot = k;
      if (slot >= 0 && ancilla_type[slot] != 9) break;
    }
    char key[128];
    int s = slot >= 0 ? ancilla_S[slot] : 0;
    snprintf(key, sizeof(key), "%-5s %-18s | %s", kWay[d], slot < 0 ? "no arrow" : f == 250 ? "still flying" :
      ancilla_type[slot] == 0 ? "off the screen" : s >= 16 ? "a wall" : sprite_A[s] == 1 ? "a target" : sprite_A[s] == 2 ? "a hand" : "something else",
      s_said[0] ? s_said : "(nothing)");
    shots++;
    int i = 0;
    while (i < kinds && strcmp(tally[i].key, key)) i++;
    if (i == kinds && kinds < 64) strcpy(tally[kinds++].key, key);
    if (i < kinds) tally[i].n++;
  }
  printf("%d shots\n", shots);
  for (int i = 0; i < kinds; i++) printf("%5d  %s\n", tally[i].n, tally[i].key);
  return 0;
}

// --- saves ---------------------------------------------------------------------------------
static bool InGame(void) { return main_module_index == 7 && submodule_index == 0 && Archery_ShotsLeft() == 5; }

static int MakeSaves(void) {
  // Chapter 7's replay first walks into area 0x69 about 41,000 frames in, with over 400 rupees.
  SaveLoadSlot(kSaveLoad_Replay, 256 + 6);
  Run(0, 41075);
  PatchCommand('l');
  Run(0, 30);
  Run(kDown, 6); Run(kLeft, 24); Run(kDown, 6); Run(kLeft, 30); Run(0, 20);
  if (main_module_index != 9 || overworld_screen_index != 0x69) return printf("not outside the house\n"), 1;
  SaveLoadSlot(kSaveLoad_Save, 1);

  for (int i = 0; i < 200 && main_module_index == 9; i++) Run(kUp, 1);
  for (int i = 0; i < 400 && !(main_module_index == 7 && submodule_index == 0); i++) Run(0, 1);
  if (dungeon_room_index != 0x111) return printf("did not get in\n"), 1;
  Run(kUp, 70); Run(kRight, 70);                 // to the counter, then along it to the man
  for (int i = 0; i < 40 && !InGame(); i++) { Run(kA, 8); Run(0, 50); }
  if (!InGame()) return printf("no game started\n"), 1;
  Run(kLeft, 2); Run(kUp, 3); Run(0, 10);
  SaveLoadSlot(kSaveLoad_Save, 2);

  // From each of several places, what would a shot at every frame do? Keep the place where five
  // shots can each land in a run of frames that all hit, with the narrowest run as wide as can be.
  enum { kFrames = 1500, kFirst = 120, kGap = 45 };
  static char hit[kFrames];
  static uint8 now[0x20000];
  int best = 0, best_x = 0, best_plan[5], plan[5];
  for (int x = 0; x < 9; x++) {
    Load(2);
    if (x) { Run(kLeft, x * 8); Run(kUp, 3); }
    Run(0, 10);
    memcpy(now, g_ram, sizeof(now));
    for (int t = 0; t < kFrames; t++) {
      memcpy(g_ram, now, sizeof(now)); s_said[0] = 0;
      Run(kY, 4); Run(0, 60);
      hit[t] = strstr(s_said, "rupees") != NULL;
      memcpy(g_ram, now, sizeof(now)); Run(0, 1); memcpy(now, g_ram, sizeof(now));
    }
    for (int least = 31; least > best; least--) {
      int n = 0, last = kFirst - kGap;
      for (int t = kFirst; t < kFrames && n < 5; t++) {
        if (!hit[t]) continue;
        int e = t;
        while (e < kFrames && hit[e]) e++;
        if (e - t >= least && (t + e - 1) / 2 - last >= kGap) plan[n++] = last = (t + e - 1) / 2;
        t = e;
      }
      if (n == 5) { best = least; best_x = x; memcpy(best_plan, plan, sizeof(plan)); break; }
    }
  }
  if (!best) return printf("no plan for five hits\n"), 1;
  Load(2);
  if (best_x) { Run(kLeft, best_x * 8); Run(kUp, 3); }
  Run(0, 10);
  SaveLoadSlot(kSaveLoad_Save, 2);
  for (int late = -6; late <= 6; late += 3) {    // rehearsal, with the presses early and late
    Load(2);
    int f = 1, before = link_rupees_goal;
    for (int i = 0; i < 5; i++) { for (; f < best_plan[i] + late; f++) Run(0, 1); Run(kY, 8); f += 8; }
    Run(0, 150);
    printf("%+d frames: %s Paid %d, shots left %d\n", late, s_said, link_rupees_goal - before, Archery_ShotsLeft());
  }
  // The middle of the widest run of frames, within ten seconds, that hits a hand, and the curtain.
  static const char *const kOther[2] = {"Missed, hand.", "Missed, curtain."};
  int other[2] = {0, 0}, width[2] = {0, 0}, run[2] = {0, 0};
  Load(2);
  memcpy(now, g_ram, sizeof(now));
  for (int t = 1; t < 600; t++) {                // Load has run frame 0
    memcpy(g_ram, now, sizeof(now)); s_said[0] = 0;
    Run(kY, 4); Run(0, 60);
    for (int i = 0; i < 2; i++) {
      run[i] = !strcmp(s_said, kOther[i]) ? run[i] + 1 : 0;
      if (t > kFirst && run[i] > width[i]) width[i] = run[i], other[i] = t - run[i] / 2;
    }
    memcpy(g_ram, now, sizeof(now)); Run(0, 1); memcpy(now, g_ram, sizeof(now));
  }
  for (int i = 0; i < 2; i++) {
    Load(2); Run(0, other[i] - 1); Run(kY, 8); Run(0, 100);
    printf("frame %d, up to %d either way: %s\n", other[i], (width[i] - 1) / 2, s_said);
    if (strcmp(s_said, kOther[i])) return 1;
  }
  FILE *out = fopen("saves/aim.txt", "w");
  for (int i = 0; i < 5; i++) fprintf(out, "%d\n", best_plan[i]);
  for (int i = 0; i < 2; i++) fprintf(out, "%d\n", other[i]);
  fclose(out);
  printf("fire at frames %d %d %d %d %d; each may be up to %d frames early or late\n",
    best_plan[0], best_plan[1], best_plan[2], best_plan[3], best_plan[4], (best - 1) / 2);
  return 0;
}

int main(int argc, char **argv) {
  setvbuf(stdout, NULL, _IONBF, 0);
  g_audio_mutex = SDL_CreateMutex();
  LoadAssets();
  ZeldaInitialize();
  ZeldaSetLanguage(NULL);
  Run(0, 60);
  if (argc > 1 && !strcmp(argv[1], "sweep")) return Sweep();
  if (argc > 1 && !strcmp(argv[1], "saves")) return MakeSaves();
  printf("usage: archery_room sweep | saves\n");
  return 2;
}
