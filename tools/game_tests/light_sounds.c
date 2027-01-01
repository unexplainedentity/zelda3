// What the lamp's light touches, in sound (src/access/light.c), checked with the game's own code and no window or sound device
// (written 2027-01-02). Build and run it with windowless.ps1 -Program light_sounds. Needs the save states of nav_states.c in saves\. Modes:
//   walk        Two walks through F5's room by the lamp, with every sound and its time, checked; then the same spots with a torch
//               lit, where he should hear the same as by the lamp; the menu, a save state, no lamp, and a room with light.
//               Writes walk1.wav and walk2.wav, the game's sound and the mod's as they come out of the two devices (local, never
//               to be committed).
//   chapter1 .. chapter13   Replays a chapter and counts the sounds: how many, and the most in one second.
#include "windowless.h"
#include "src/access/access.h"
#include "src/access/bump.h"
#include "src/access/cues.h"
#include "src/access/light.h"
#include "src/access/nav_scan.h"
#include "src/access/pathfinder.h"
#include "src/access/torches.h"
#include "src/misc.h"

static int s_ok, s_bad, s_wrote, s_frame, s_samples;
static FILE *s_wav;
static char s_heard[2048];  // the names of the sounds since it was last emptied, without "light "
static int s_shown;
static void ModTick(void) {
  static uint8 ram[0x20000], sram[0x2000];
  memcpy(ram, g_ram, sizeof(ram)), memcpy(sram, g_zenv.sram, sizeof(sram));
  Pathfinder_Tick(); Bump_Tick(); Torches_Tick(); Light_Tick();
  if (memcmp(ram, g_ram, sizeof(ram)) || memcmp(sram, g_zenv.sram, sizeof(sram))) s_wrote++;
  s_frame++;
  for (; s_shown < g_light_played.count; s_shown++) {
    int k = s_shown % 32; size_t n = strlen(s_heard);
    const char *side = g_light_played.at[k].side < -.05f ? " left" : g_light_played.at[k].side > .05f ? " right" : "";
    snprintf(s_heard + n, sizeof(s_heard) - n, "%s%s%s", n ? ", " : "", CueBank_Name(g_light_played.at[k].cue) + 6, side);
  }
  if (s_wav) {
    static int16 game[1600], out[1600]; static float mod[1600];
    ZeldaRenderAudio(game, 800, 2); Cues_Mix(mod, 800);
    for (int i = 0; i < 1600; i++) { float x = game[i] + mod[i] * 32767; out[i] = x > 32767 ? 32767 : x < -32768 ? -32768 : (int16)x; }
    fwrite(out, 1, sizeof(out), s_wav); s_samples += 800;
  }
}
static bool Expect(bool ok, const char *what) { if (ok) s_ok++; else s_bad++, printf("  WRONG: %s. Heard: \"%s\"\n", what, s_heard); return ok; }
static void Go(int key, int n) { while (n-- > 0) { for (int k = 0; k < 16; k++) sprite_state[k] = 0; link_health_current = link_health_capacity; Run(key, 1); } }
static void To(int x, int y) {
  for (int f = 0; f < 600; f++) {
    NavPlace p = NavScan_Place(); int dx = x - (NavScan_LinkX() - p.x), dy = y - (NavScan_LinkY() - p.y);
    if (abs(dx) <= 1 && abs(dy) <= 1) break;
    Go(abs(dx) > 1 ? dx < 0 ? kLeft : kRight : dy < 0 ? kUp : kDown, 1);
  }
}
static void Open(const char *name) { char head[44] = {0}; s_wav = fopen(name, "wb"); fwrite(head, 1, 44, s_wav); s_samples = 0; }
static void Close(void) {
  int rate = 48000, bytes = s_samples * 4, v; short w;
  fseek(s_wav, 0, SEEK_SET); fwrite("RIFF", 1, 4, s_wav); v = 36 + bytes; fwrite(&v, 4, 1, s_wav); fwrite("WAVEfmt ", 1, 8, s_wav); v = 16; fwrite(&v, 4, 1, s_wav);
  w = 1; fwrite(&w, 2, 1, s_wav); w = 2; fwrite(&w, 2, 1, s_wav); fwrite(&rate, 4, 1, s_wav); v = rate * 4; fwrite(&v, 4, 1, s_wav); w = 4; fwrite(&w, 2, 1, s_wav); w = 16; fwrite(&w, 2, 1, s_wav);
  fwrite("data", 1, 4, s_wav); fwrite(&bytes, 4, 1, s_wav); fclose(s_wav); s_wav = NULL;
}
static const char *Turn(int way, const char *what) { s_heard[0] = 0; Go(way, 2); Go(0, 70); printf("  %-28s %s\n", what, s_heard); return s_heard; }
static const char *Walk(int x, int y, const char *what) { s_heard[0] = 0; To(x, y); Go(0, 50); printf("  %-28s %s\n", what, s_heard); return s_heard; }
static int Count(const char *s, const char *what) { int n = 0; for (; (s = strstr(s, what)); s++) n++; return n; }

static void Walks(void) {
  int same = 0;
  static int16 unheard[1600];
  Load(4); for (int i = 0; i < 120; i++) Go(kDown, 1), ZeldaRenderAudio(unheard, 800, 2);
  Open("walk1.wav"); s_heard[0] = 0; To(384, 340); Go(0, 60); printf("The lower half, by the lamp\n  %-28s %s\n", "coming in, facing south", s_heard);
  Expect(Count(s_heard, "wall") >= 1, "a wall before him");
  Expect(!strcmp(Turn(kRight, "turn east"), "wall right"), "only the end wall");
  Expect(!strcmp(Turn(kLeft, "turn west"), "open left"), "only open floor");
  Walk(256, 340, "walk west to torch 1"); Expect(Count(s_heard, "torch left") == 1 && Count(s_heard, ",") <= 1, "the torch, once, on the left");
  Walk(206, 340, "walk on west"); Expect(Count(s_heard, "pot left") == 1, "the pot on the left");
  Walk(256, 340, "walk back"); Expect(Count(s_heard, "open right") == 1, "open floor to the east");
  Expect(!strcmp(Turn(kUp, "turn north, at the torch"), "wall, torch"), "the wall and the torch on it");
  Expect(!strcmp(Turn(kDown, "turn south"), "open"), "open floor");
  Walk(256, 440, "walk south"); Expect(Count(s_heard, "door") == 1 && Count(s_heard, "wall") + Count(s_heard, "open") <= 2, "the south door");
  Turn(kRight, "turn east"); Walk(316, 448, "walk east"); Expect(Count(s_heard, "torch right") >= 1, "the corner torch"); Close();

  Load(4); for (int i = 0; i < 20; i++) Go(0, 1), ZeldaRenderAudio(unheard, 800, 2);
  Open("walk2.wav"); printf("The rupees\n"); s_heard[0] = 0; Go(kUp, 55); Go(0, 60); printf("  %-28s %s\n", "walk north, into them", s_heard);
  Expect(Count(s_heard, "pickup") >= 2 && Count(s_heard, "pickup") <= 9, "a few flurries for eighteen rupees");
  Turn(kLeft, "turn west"); Expect(Count(s_heard, "pickup left") == 3 && strstr(s_heard, "wall left") == s_heard, "the wall, then three pings on the left");
  Turn(kRight, "turn east"); Expect(Count(s_heard, "pickup right") == 3, "three on the right");
  Turn(kDown, "turn south"); Expect(strstr(s_heard, "door") != NULL, "the door");
  Turn(kUp, "turn north"); Expect(Count(s_heard, "pickup") == 3, "three ahead"); Close();

  printf("With a torch lit, as by the lamp\n");
  static const struct { int x, y; } kSpots[] = {{384, 340}, {330, 340}, {256, 342}, {210, 340}, {256, 400}, {256, 440}, {300, 440}, {210, 440}};
  static const int kWays[4] = {kUp, kRight, kDown, kLeft};
  static char by_lamp[8][4][200];
  for (int lit = 0; lit < 2; lit++) {
    Load(4); Go(kDown, 140); Go(0, 30); To(384, 340);
    for (int i = 0; i < countof(kSpots); i++) {
      if (i) To(256, kSpots[i - 1].y > 342 ? 400 : 342), To(256, kSpots[i].y > 342 ? 400 : 342); To(kSpots[i].x, kSpots[i].y);
      if (lit) { for (int k = 0; k < 3; k++) dung_object_tilemap_pos[(dung_index_of_torches_start >> 1) + k] &= 0x7fff; dung_num_lit_torches = 0; byte_7E0333 = 0xC0; Dungeon_LightTorch(); Go(0, 90); }
      Turn(kLeft, "  before the turns");
      for (int w = 0; w < 4; w++) {
        Turn(kWays[w], lit ? "  by a torch" : "  by the lamp");
        if (!lit) snprintf(by_lamp[i][w], 200, "%s", s_heard); else if (!strcmp(s_heard, by_lamp[i][w])) same++; else printf("  at %d,%d, way %d, torches %d: by the lamp \"%s\", by a torch \"%s\"\n", NavScan_LinkX() & 511, NavScan_LinkY() & 511, w, dung_num_lit_torches, by_lamp[i][w], s_heard);
      }
    }
  }
  printf("  %d of 32 the same\n", same); Expect(same >= 29, "but for what is just at the edge of the light");
  printf("Elsewhere\n");
  Load(4); Go(kDown, 140); Go(0, 100); s_heard[0] = 0; Go(1 << 3, 2); Go(0, 90); Expect(main_module_index == 14 && !*s_heard, "nothing in the item menu"); Go(1 << 3, 2); Go(0, 90);
  Go(0, 300); Expect(Count(s_heard, ",") == 0, "nothing while he stands");
  s_heard[0] = 0; Load(9); Go(0, 30); Go(kUp, 40); Go(kLeft, 2); Go(0, 60); Expect(!*s_heard, "nothing without the lamp");
  Load(0); s_heard[0] = 0; Go(kLeft, 2); Go(0, 60); Go(kRight, 2); Go(0, 60); Expect(!*s_heard, "nothing in a room with light");
  Load(4); g_access_config.light_volume = 0; s_heard[0] = 0; Go(kUp, 60); Expect(!*s_heard, "LightVolume 0"); g_access_config.light_volume = 50;
  Load(4); Go(0, 20); Uint64 a = SDL_GetPerformanceCounter(); double most = 0;
  for (int i = 0; i < 600; i++) { Uint64 b = SDL_GetPerformanceCounter(); frame_counter++; Light_Tick(); double ms = 1000.0 * (SDL_GetPerformanceCounter() - b) / SDL_GetPerformanceFrequency(); if (ms > most) most = ms; }
  printf("  it takes %.3f ms a frame, at most %.3f\n", 1000.0 * (SDL_GetPerformanceCounter() - a) / SDL_GetPerformanceFrequency() / 600, most);
}

static void Chapter(int chapter) {
  SaveLoadSlot(kSaveLoad_Replay, 256 + chapter - 1);
  int dark = 0, start = g_light_played.count, most = 0, f = 0, kinds[16] = {0}, seen = start; static int at[60];
  for (; f < 400000 && ZeldaRunFrame(0); f++) {
    s_heard[0] = 0; ModTick();
    bool now = Nav_Walking() && NavScan_DarkRoom(); dark += now;
    for (; seen < g_light_played.count; seen++) kinds[g_light_played.at[seen % 32].cue - kCue_LightOpen]++;
    int was = at[f % 60]; at[f % 60] = g_light_played.count; if (f > 60) most = IntMax(most, g_light_played.count - was);
  }
  printf("chapter %d: %d s in dark rooms, %d sounds, at most %d in a second;", chapter, dark / 60, g_light_played.count - start, most);
  for (int i = 0; i < 11; i++) if (kinds[i]) printf(" %s %d", CueBank_Name(kCue_LightOpen + i) + 6, kinds[i]); printf("\n");
}

int main(int argc, char **argv) {
  const char *mode = argc > 1 ? argv[1] : "";
  StartGame();
  Cues_Init();
  g_access_config.touch_speech = false;
  for (int cue = kCue_LightOpen; cue <= kCue_LightPit; cue++) { Expect(CueBank_Get(cue).count > 0, "the sound file"); Cues_SetVolume(cue, 50); }
  if (!strcmp(mode, "walk")) Walks();
  else if (!strncmp(mode, "chapter", 7)) Chapter(atoi(mode + 7));
  else return printf("modes: walk, chapter1 to chapter13\n"), 1;
  Expect(!s_wrote, "no game memory changed");
  printf("%d checks passed, %d failed\n", s_ok, s_bad);
  return s_bad != 0;
}
