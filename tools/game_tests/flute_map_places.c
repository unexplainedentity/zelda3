// The flute map's "You:" checked with the game's own code and no window (written 2026-12-20).
// Build and run it with windowless.ps1 -Program flute_map_places. Four modes:
//   check   Opens the flute map with Link at each door in the Light World and checks the whole
//           opening line, the line after moving to number 2 and the describe key. The words wanted
//           are listed here by door, each read against what that door is (docs/PLACE_NAMES.md,
//           section 6), so a change to the grid in src/access/map_place.c that moves a door into
//           the wrong place fails. Then flies to each of the eight numbers and opens the map again
//           where the bird set Link down. Also checks the opening line with Verbosity 2, with and
//           without CancelBirdTravel, that every square has words and that the mod changes no game
//           memory.
//   places  Stands Link at one spot in each of the 42 places, chosen from what is really there,
//           and plays the flute with the Y button. Checks the opening line and the describe key,
//           and that he stands on open ground in the right area. Writes <place>_screen.raw and
//           <place>_map.raw, 512 by 224 pixels of 4 bytes, for checking by eye.
//   saves   The same spots as save states for flute_map_places_check.ps1: saves\save101.sav to
//           save142.sav, and places.txt with the words wanted. They hold game data: never commit.
//   list    Prints the words for every square, row by row.
#include "windowless.h"
#include "src/access/access.h"
#include "src/access/map_place.h"
#include "src/assets.h"

static int s_ok, s_bad;
static void Expect(bool ok, const char *what, const char *want, const char *got) {
  if (ok) { s_ok++; return; }
  if (s_bad++ < 12) printf("WRONG: %s\n  wanted: %s\n  said:   %s\n", what, want, got);
}
// The mod's part of a frame, or a key command, with game and save memory compared around it.
static uint8 s_ram[0x20000], s_sram[0x2000];
static void Guarded(int cmd) {
  memcpy(s_ram, g_ram, sizeof(s_ram)); memcpy(s_sram, g_zenv.sram, sizeof(s_sram));
  if (cmd < 0) Access_Tick(); else Access_Command(cmd);
  if (memcmp(s_ram, g_ram, sizeof(s_ram)) || memcmp(s_sram, g_zenv.sram, sizeof(s_sram)))
    Expect(false, "game memory", "unchanged", "changed");
}
static void ModTick(void) { Guarded(-1); }

// The doors by the words wanted: 0xAAEE is area AA, entrance EE. 79 doors; the game lists 0x304D twice.
static const struct { const char *words; uint16 doors[24]; } kWanted[] = {
  {"forest",
   {0x003C, 0x002C}},
  {"house between the forest and the mountain",
   {0x0212, 0x026B}},
  {"mountain, by the tower",
   {0x0333}},
  {"mountain, west side",
   {0x0323, 0x032F, 0x0321, 0x0322, 0x0331, 0x0307, 0x0330, 0x0A2E, 0x0A06}},
  {"mountain, east side",
   {0x0520, 0x051D, 0x054F, 0x051B, 0x051C, 0x051A, 0x0550, 0x051E, 0x051F}},
  {"water, northeast",
   {0x0F5C}},
  {"house north of the village",
   {0x1165}},
  {"pink building north of the castle",
   {0x1302, 0x136E}},
  {"graves",
   {0x1452, 0x145B}},
  {"river northeast of the castle",
   {0x1538}},
  {"house south of the mountain",
   {0x164C}},
  {"village",
   {0x1861, 0x180D, 0x180E, 0x1839, 0x183F, 0x183E, 0x1844, 0x1840, 0x184B, 0x1843, 0x1846, 0x184A, 0x1842}},
  {"castle",
   {0x1B03, 0x1B05, 0x1B24, 0x1B32, 0x1B04}},
  {"white building, far east",
   {0x1E08}},
  {"brown cliffs east of the castle",
   {0x1E45}},
  {"house west of the castle",
   {0x2264, 0x2211}},
  {"south end of the village",
   {0x280F, 0x2949, 0x2967, 0x2910}},
  {"trees south of the castle",
   {0x2B71}},
  {"house south of the castle",
   {0x2C01}},
  {"grass north of the lake",
   {0x2E5E}},
  {"grass, far east",
   {0x2F55}},
  {"desert, by the stone buildings",
   {0x300C, 0x300B, 0x300A, 0x3009}},
  {"desert",
   {0x3072, 0x304D}},
  {"grass south of the ring of trees",
   {0x3251}},
  {"swamp",
   {0x345E, 0x3B4E}},
  {"lake",
   {0x3558}},
  {"house west of the lake",
   {0x3565}},
  {"large island in the lake",
   {0x355D}},
  {"grass between the swamp and the lake",
   {0x356C}},
  {"lake, east side",
   {0x3784, 0x3756, 0x376F}},
  {"grass between cliffs, east of the desert",
   {0x3A5E, 0x3A6D}},
};
static const char *const kLandings[8] = {
  "mountain, west side", "house south of the mountain", "village", "house south of the castle",
  "grass, far east", "desert", "swamp", "lake, east side",
};

static bool OpenMap(void) {     // as the bird does (src/ancilla.c): module 14, submodule 10
  saved_module_for_menu = main_module_index; submodule_index = 10; main_module_index = 14;
  s_said[0] = 0;
  for (int g = 0; g < 600 && !(submodule_index == 10 && overworld_map_state == 5); g++) Run(0, 1);
  return overworld_map_state == 5;
}
static void CheckMap(const char *where, const char *words) {
  char want[256];
  snprintf(want, sizeof(want), "Map. You: %s. 1, mountain.", words);
  Expect(!strcmp(s_said, want), where, want, s_said);
  Run(0, 20); s_said[0] = 0; Run(kRight, 3); Run(0, 3);
  Expect(!strcmp(s_said, "2, house south of the mountain."), where, "2, house south of the mountain.", s_said);
  s_said[0] = 0; Guarded(kAccessCmd_Describe);
  snprintf(want, sizeof(want), "Map. 2, house south of the mountain. You: %s.", words);
  Expect(!strcmp(s_said, want), where, want, s_said);
}

static int Check(void) {
  int doors = 0, landings = 0;
  for (int i = 0; i < kOverworld_Entrance_Area_SIZE / 2; i++) {
    int a = kOverworld_Entrance_Area[i], e = kOverworld_Entrance_Id[i], pos = kOverworld_Entrance_Pos[i];
    if (a >= 0x40) continue;
    const char *words = NULL;
    for (int k = 0; k < countof(kWanted); k++)
      for (const uint16 *d = kWanted[k].doors; *d; d++) if (*d == (a << 8 | e)) words = kWanted[k].words;
    char where[64]; snprintf(where, sizeof(where), "area %02X entrance %02X", a, e);
    if (!words) { Expect(false, where, "a door in the list", "not listed"); continue; }
    Load(257);                   // chapter 2's start, outdoors in the Light World
    link_x_coord = (a & 7) * 512 + (pos / 2 % 64) * 16; link_y_coord = (a >> 3) * 512 + pos / 128 * 16;
    if (!OpenMap()) { Expect(false, where, "the map open", "not open"); continue; }
    CheckMap(where, words); doors++;
  }
  for (int n = 0; n < 8; n++) {
    char where[64]; snprintf(where, sizeof(where), "after flying to %d", n + 1);
    Load(257);
    OpenMap(); Run(0, 20);
    for (int i = 0; i < n; i++) { Run(kRight, 3); Run(0, 3); }
    Run(kA, 4);
    for (int g = 0; g < 1500 && !(main_module_index == 9 && submodule_index == 0); g++) Run(0, 1);
    Run(0, 300);                 // the bird sets Link down
    if (main_module_index != 9 || !OpenMap()) { Expect(false, where, "the map open again", "not open"); continue; }
    CheckMap(where, kLandings[n]); landings++;
  }
  // With Verbosity 2, the keys come before where Link is.
  g_access_config.verbosity = 2;
  for (int cancel = 0; cancel < 2; cancel++) {
    char want[256];
    g_wanted_zelda_features = cancel ? kFeatures0_CancelBirdTravel : 0;  // copied to RAM each frame
    Load(257);
    link_x_coord = 0x7f8; link_y_coord = 0x6c0;
    snprintf(want, sizeof(want), "Map. Directions choose a number. %s You: castle. 1, mountain.",
             cancel ? "A, B or Y flies there, X cancels." : "A, B, X or Y flies there.");
    Expect(OpenMap() && !strcmp(s_said, want), "Verbosity 2", want, s_said);
  }
  g_access_config.verbosity = 1;
  for (int y = 0; y < 4096; y += 128) for (int x = 0; x < 4096; x += 128)
    if (!*MapPlace_LightWorld(x, y)) Expect(false, "a square", "words", "none");
  printf("%d doors, %d landing spots: %d checks passed, %d failed\n", doors, landings, s_ok, s_bad);
  return s_bad != 0;
}

// One spot in each place, as link_x_coord and link_y_coord, picked on a picture of the real Light
// World by what stands there, not from the grid, then moved to the nearest open ground. Enemies and other sprites are taken away, so that
// nothing can hit Link while he plays.
static const struct { const char *words; int x, y; const char *there; } kSpots[] = {
  {"forest", 568, 384, "a clearing in the northwest forest"},
  {"house between the forest and the mountain", 1328, 304, "in front of the lumberjacks' house"},
  {"grass between the forest and the mountain", 1352, 920, "the grass below that house"},
  {"mountain, west side", 1816, 976, "in front of the old man's cave"},
  {"mountain, by the tower", 2288, 192, "at the tower's door"},
  {"mountain, east side", 3328, 600, "among the caves of the east side"},
  {"water, northeast", 3864, 784, "the bank beside the waterfall's pool"},
  {"south end of the forest", 312, 1392, "a path between the forest's southern strips"},
  {"house north of the village", 744, 1352, "in front of the fortune teller's house"},
  {"pond southwest of the mountain", 1304, 1360, "beside the pond"},
  {"pink building north of the castle", 1872, 1176, "in front of the Sanctuary"},
  {"graves", 2248, 1288, "among the gravestones"},
  {"river northeast of the castle", 2712, 1376, "the river's west bank"},
  {"house south of the mountain", 3272, 1392, "in front of the Magic Shop"},
  {"grass north of the brown cliffs", 3848, 1328, "the grass above the palace's roof"},
  {"village", 512, 1976, "the middle of the village"},
  {"trees between the village and the castle", 1248, 1752, "in the wood"},
  {"house west of the castle", 1240, 2208, "in front of the smithy"},
  {"castle", 2032, 1944, "the castle's courtyard"},
  {"wooden bridge east of the castle", 2848, 1736, "on the wooden bridge"},
  {"rough ground southeast of the castle", 2824, 2400, "among the mounds"},
  {"brown cliffs east of the castle", 3672, 1920, "among the ruins"},
  {"white building, far east", 3880, 1648, "in front of the Eastern Palace"},
  {"grass south of the brown cliffs", 3312, 2480, "the grass below the ruins"},
  {"south end of the village", 672, 2760, "in front of the library"},
  {"ring of trees southwest of the castle", 1304, 2776, "the middle of the grove"},
  {"trees south of the castle", 1904, 2712, "among the trees"},
  {"house south of the castle", 2224, 2872, "in front of Link's house"},
  {"stone bridge southeast of the castle", 2840, 2840, "on the stone bridge"},
  {"grass north of the lake", 3272, 2744, "the road above the lake"},
  {"grass, far east", 3872, 2904, "the grass at the east edge"},
  {"desert", 576, 3712, "the open sand"},
  {"desert, by the stone buildings", 256, 3344, "at the Desert Palace's door"},
  {"grass south of the ring of trees", 1304, 3264, "the grass below the grove"},
  {"grass between cliffs, east of the desert", 1368, 3760, "the grassy hollow"},
  {"swamp", 2000, 3896, "the middle of the swamp"},
  {"grass between the swamp and the lake", 2328, 3872, "the strip between them"},
  {"house west of the lake", 2648, 3328, "in front of the fortune teller's house by the lake"},
  {"lake", 2968, 3168, "the north shore"},
  {"small island in the lake", 2952, 3408, "on the small island"},
  {"large island in the lake", 3224, 3536, "on the large island"},
  {"lake, east side", 3832, 3672, "the lake's east shore"},
};
static const uint8 kHead[64] = {   // the area each belongs to: kOverworldAreaHeads, src/overworld.c
  0, 0, 2, 3, 3, 5, 5, 7, 0, 0, 10, 3, 3, 5, 5, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 24, 26, 27, 27, 29, 30, 30,
  24, 24, 34, 27, 27, 37, 30, 30, 40, 41, 42, 43, 44, 45, 46, 47, 48, 48, 50, 51, 52, 53, 53, 55, 48, 48, 58, 59, 60, 53, 53, 63,
};
static int Between(int v, int a, int b) { return v < a ? a : v > b ? b : v; }
// Flies Link to a spot, by changing where number 1 lands in this program's copy of the tables.
static bool PutLink(int x, int y) {
  int a = kHead[y / 512 * 8 + x / 512], bx = (a & 7) * 512, by = (a >> 3) * 512;
  int size = kOverworldMapIsSmall[a] ? 512 : 1024;
  int sx = Between(x - 120, bx, bx + size - 256), sy = Between(y - 100, by, by + size - 224);
  Load(257);
  sram_progress_indicator = 2; link_item_flute = 3;
  OpenMap(); Run(0, 20);
  kBirdTravel_ScreenIndex[0] = a;
  kBirdTravel_Map16LoadSrcOff[0] = ((sy - by) >> 4 << 7 | (sx - bx) >> 4 << 1) & 0x1fff;
  kBirdTravel_ScrollX[0] = sx; kBirdTravel_ScrollY[0] = sy;
  kBirdTravel_LinkXCoord[0] = kBirdTravel_CameraXScroll[0] = x;
  kBirdTravel_LinkYCoord[0] = kBirdTravel_CameraYScroll[0] = y;
  Run(kA, 4);
  // The bird sets him down; the area is loaded at overworld_map_state 7, its enemies with it.
  for (int f = 0, after = 0; f < 1800 && after < 300; f++) {
    if (main_module_index == 9 && submodule_index == 0) after++;
    if (after || main_module_index == 14 && overworld_map_state >= 8) {
      Sprite_ResetAll(); memset(sprite_where_in_overworld, 0, 0x1000);
    }
    Run(0, 1);
  }
  hud_cur_item = 13; current_item_y = 8;   // the flute on the Y button (Hud_UpdateEquippedItem)
  Run(0, 10);
  return main_module_index == 9 && submodule_index == 0 && overworld_screen_index == a &&
         abs(link_x_coord - x) < 8 && abs(link_y_coord - y) < 8;
}
static uint8 s_px[512 * 4 * 240 * 4];
static void Picture(const char *words, const char *what) {
  char n[128]; snprintf(n, sizeof(n), "%s_%s.raw", words, what);
  memset(s_px, 0, sizeof(s_px)); ZeldaDrawPpuFrame(s_px, 512 * 4, kPpuRenderFlags_NewRenderer);
  FILE *f = fopen(n, "wb"); if (f) { fwrite(s_px, 1, 512 * 4 * 224, f); fclose(f); }
}
static int Places(bool save) {
  FILE *list = save ? fopen("saves/places.txt", "w") : NULL;
  for (int i = 0; i < countof(kSpots); i++) {
    char want[256];
    int x = kSpots[i].x, y = kSpots[i].y;
    if (!PutLink(x, y)) {
      char at[96]; snprintf(at, sizeof(at), "module %02X/%02X, area %02X, %d, %d", main_module_index, submodule_index, overworld_screen_index, link_x_coord, link_y_coord);
      snprintf(want, sizeof(want), "Link at %d, %d", x, y);
      Expect(false, kSpots[i].there, want, at); continue;
    }
    // The ground under his feet (src/tile_detect.c): open ground or grass.
    int t0 = Overworld_GetTileAttributeAtLocation((x + 4) >> 3, y + 12), t1 = Overworld_GetTileAttributeAtLocation((x + 12) >> 3, y + 20);
    char ground[32]; snprintf(ground, sizeof(ground), "tile types %02X %02X", t0, t1);
    Expect((t0 == 0 || t0 == 0x40 || t0 == 0x48) && (t1 == 0 || t1 == 0x40 || t1 == 0x48), kSpots[i].there, "open ground", ground);
    if (save) {
      SaveLoadSlot(kSaveLoad_Save, 101 + i);
      fprintf(list, "%d|%s|%s\n", 101 + i, kSpots[i].words, kSpots[i].there);
      continue;
    }
    Picture(kSpots[i].words, "screen");
    s_said[0] = 0; Run(kY, 6);
    for (int g = 0; g < 900 && !(main_module_index == 14 && submodule_index == 10 && overworld_map_state == 5); g++) Run(0, 1);
    snprintf(want, sizeof(want), "Map. You: %s. 1, mountain.", kSpots[i].words);
    Expect(!strcmp(s_said, want), kSpots[i].there, want, s_said);
    Run(0, 20);
    for (int k = 0; k < 40 && !(frame_counter & 0x10); k++) Run(0, 1);
    Run(0, 2); Picture(kSpots[i].words, "map");
    s_said[0] = 0; Guarded(kAccessCmd_Describe);
    snprintf(want, sizeof(want), "Map. 1, mountain. You: %s.", kSpots[i].words);
    Expect(!strcmp(s_said, want), kSpots[i].there, want, s_said);
  }
  if (list) fclose(list);
  printf("%d places: %d checks passed, %d failed\n", (int)countof(kSpots), s_ok, s_bad);
  return s_bad != 0;
}

int main(int argc, char **argv) {
  StartGame();
  if (argc > 1 && (!strcmp(argv[1], "places") || !strcmp(argv[1], "saves"))) return Places(argv[1][0] == 's');
  if (argc > 1 && !strcmp(argv[1], "list")) {
    for (int y = 0; y < 4096; y += 128) for (int x = 0; x < 4096; x += 128)
      printf("row %d, column %d: %s\n", y / 128, x / 128, MapPlace_LightWorld(x, y));
    return 0;
  }
  return Check();
}
