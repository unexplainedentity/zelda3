// The ending run by the game's own code, with no window, sound, speech or keys (written
// 2026-12-20). Build and run it with windowless.ps1 -Program ending_text. It plays chapter 13's
// replay up to the Triforce room, stops the replay there (a replay runs the credits at half speed)
// and lets the ending play. Three modes:
//   check   Reads every line off the game's own tilemap, letter by letter, as it stands on screen,
//           and checks that src/access/credits.c said the same letters and numbers, once each, in
//           order and when they were first whole on screen. The describe key is pressed every 20
//           frames and checked against everything on the tilemap. The games in "Quest History" are
//           set to a different number on each row first, one of them over 999.
//   saves   Makes the save states ending_check.ps1 loads in the real game, which hold game data:
//           never commit them.
//             saves\save3.sav  The first scene starts.
//             saves\save4.sav  The last scene, about 5 seconds before it fades out.
//             saves\save5.sav  The credits, about 5 seconds before "Quest History".
//   say     Prints each line as it is said, with its time. Game text: keep it out of the repo.
#include "windowless.h"
#include "src/access/access.h"
#include "src/access/credits.h"

static void ModTick(void) { Credits_Tick(); }
static int s_bad, s_ok;
static void Expect(bool ok, const char *what, const char *a, const char *b) {
  if (ok) { s_ok++; return; }
  if (s_bad++ < 12) printf("WRONG: %s at module %02X sub %02X scroll %d\n  screen: %s\n  said:   %s\n",
                           what, main_module_index, submodule_index, BG3VOFS_copy2, a, b);
}
// Letters and digits only, in capitals; each number without its leading zeros.
static void Bare(const char *s, char *out) {
  for (; *s; s++) {
    if (*s >= '0' && *s <= '9') {
      while (*s == '0' && s[1] >= '0' && s[1] <= '9') s++;
      while (*s >= '0' && *s <= '9') *out++ = *s++;
      s--;
    } else if (*s >= 'a' && *s <= 'z') *out++ = *s - 32;
    else if (*s >= 'A' && *s <= 'Z') *out++ = *s;
  }
  *out = 0;
}
// What a tile shows: the font's tiles are found through kEnding_MapData, ignoring the palette.
static char TileChar(uint16 tile, bool *upper) {
  static const struct { uint8 at; bool upper; } kLarge[] = {{0x5d, true}, {0x83, false}};
  *upper = false;
  for (int d = 0; d < 10; d++) {
    if ((tile & 0x3ff) == 0xe6 + d) { *upper = true; return '0' + d; }
    if ((tile & 0x3ff) == 0xf6 + d) return '0' + d;
  }
  for (int i = 0; i < 26; i++) {
    if ((tile & 0x3ff) == (kEnding_MapData[i] & 0x3ff)) return 'A' + i;
    for (int k = 0; k < 2; k++)
      if ((tile & 0x3ff) == (kEnding_MapData[kLarge[k].at + i] & 0x3ff)) { *upper = kLarge[k].upper; return 'A' + i; }
  }
  return ' ';
}
// The text whose lowest pixels are on screen row y of tiles, or of the 8 pixels there, from the
// tilemap. Upper halves and the numbers' upper row are left out.
static void ScreenRow(int maprow, char *out) {
  int base = maprow & 32 ? 0x6800 : 0x6000;
  for (int x = 0; x < 32; x++) {
    bool upper;
    char c = TileChar(g_zenv.vram[base + (maprow & 31) * 32 + x], &upper);
    *out++ = upper ? ' ' : c;
  }
  *out = 0;
}
// Everything whole on screen. top: the first pixel row that counts.
static void ScreenText(char *bare, int scroll) {
  char all[1200] = "", row[40];
  for (int r = (scroll + 7) / 8; (r + 1) * 8 <= scroll + 224; r++) {
    ScreenRow(r & 63, row);
    bool whole = r * 8 - 8 >= scroll;        // two rows high: the upper one must be on screen too
    bool two = false, any = false;
    for (int x = 0; x < 32; x++) {
      bool up; uint16 above = g_zenv.vram[((r - 1) & 32 ? 0x6800 : 0x6000) + ((r - 1) & 31) * 32 + x];
      any |= row[x] != ' ';
      two |= TileChar(above, &up) != ' ' && up;
    }
    if (any && (whole || !two)) strcat(all, row), strcat(all, " ");
  }
  Bare(all, bare);
}

int main(int argc, char **argv) {
  bool say = argc > 1 && !strcmp(argv[1], "say");
  static char said[4096], screen[4096], desc[4096], all_said[8192], all_shown[8192];
  StartGame();
  SaveLoadSlot(kSaveLoad_Replay, 256 + 12);
  for (int f = 0; main_module_index != 0x19; f++) {
    if (f > 400000) return printf("the Triforce room was not reached\n"), 1;
    Run(0, 1);
  }
  PatchCommand('l');
  if (argc > 1 && !strcmp(argv[1], "saves")) {
    for (int f = 0, n = 3; n < 6; f++) {
      if (f > 60000) return printf("save state %d was not reached\n", n), 1;
      Run(main_module_index == 0x19 && (f & 15) == 0 ? kA : 0, 1);
      if (main_module_index != 0x1A) continue;
      if (n == 3 || n == 4 && submodule_index == 0x1F && R16 == 0x400 || n == 5 && submodule_index == 0x22 && BG3VOFS_copy2 == 2550)
        SaveLoadSlot(kSaveLoad_Save, n++);
    }
    return 0;
  }
  if (!say) for (int i = 0; i < 14; i++) deaths_per_palace[i] = i == 8 ? 1234 : i * 37 % 110;
  int t = 0, captions = 0, lines = 0, describes = 0, last_sub = -1, late = 0, shown_row = -1;
  for (int f = 0; f < 60000; f++) {
    Run(main_module_index == 0x19 && (f & 15) == 0 ? kA : 0, 1);
    if (main_module_index != 0x1A) { s_said[0] = 0; continue; }  // the Triforce room's message
    t++;
    int sub = submodule_index, scroll = BG3VOFS_copy2;
    if (say) {
      if (s_said[0]) printf("%6.1f s  %s\n", t / 60.1, s_said), s_said[0] = 0;
    } else if (sub < 0x20) {
      if (s_said[0]) { strcpy(all_said, s_said); s_said[0] = 0; captions++; last_sub = sub; }
      Expect(!(sub & 1) || last_sub == sub, "no caption as the scene started", "", "");
      // A second into the scene, compare with the tilemap. Captions don't scroll.
      if ((sub & 1) && R16 == 60) {
        ScreenText(screen, scroll); Bare(all_said, said);
        Expect(!strcmp(screen, said), "caption", screen, all_said);
        Credits_Describe(); Expect(!strcmp(s_said, all_said), "describe key on a caption", all_said, s_said); s_said[0] = 0; describes++;
      }
    } else if (sub > 0x20) {
      if (shown_row < 0) shown_row = 0, all_shown[0] = all_said[0] = 0;
      // Map rows that have just come whole onto the screen, from the game's picture of them.
      int r = (scroll + 224) / 8 - 1;
      static int last_r = 27;
      if (r > last_r) {
        char row[40]; last_r = r;
        ScreenRow(r & 63, row); Bare(row, screen); Bare(s_said, said);
        Expect(!strcmp(screen, said), "a line as it scrolled in", screen, s_said);
        lines += s_said[0] != 0; s_said[0] = 0;
      } else if (s_said[0]) {
        Expect(sub >= 0x25 && !strcmp(s_said, "The End.") && !late++, "said between lines", "", s_said);
        s_said[0] = 0;
      }
      if (t % 20 == 0) {
        ScreenText(screen, scroll);
        if (sub >= 0x25) strcat(screen, "THEEND");
        bool any = Credits_Describe(); Bare(s_said, desc); s_said[0] = 0; describes++;
        Expect(any == (screen[0] != 0) && !strcmp(screen, desc), "describe key", screen, desc);
      }
    }
    if (sub == 0x26 && f % 600 == 0) break;
  }
  if (say) return 0;
  Expect(captions == 16, "sixteen captions", "", "");
  Expect(late == 1, "The End once", "", "");
  printf("%d captions, %d lines of credits, The End %d time(s), describe key %d times: %d checks passed, %d wrong\n",
         captions, lines, late, describes, s_ok, s_bad);
  return s_bad != 0;
}
