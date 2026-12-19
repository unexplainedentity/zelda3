// The digging game's field run by the game's own code, with no window, sound, speech or keys
// (written 2026-12-19). Build and run it with windowless.ps1 -Program digging_field. It plays
// chapter 7's replay up to the digging game, about 105,000 frames in, and takes over. Two modes:
//   field   Digs from places all over the field, facing all four ways, at different moments, and
//           checks what src/access/digging.c said against what happened: the treasure that came out
//           and the side it came to rest on, an empty hole, the same hole again, and ground that
//           can't be dug.
//   saves   Makes the save states digging_check.ps1 loads in the real game:
//             saves\save3.sav  Link in front of the man, before they talk.
//             saves\save4.sav  In the field, with 30 holes counted, the piece of heart not yet
//                              found and the random numbers set so that it comes up often.
//             saves\save5.sav  In the field, where a treasure thrown right is turned back.
// The save states hold game data: never commit them.
#include "windowless.h"
#include "src/access/digging.h"

static void ModTick(void) { Digging_Tick(); }

static int Man(void) {
  for (int k = 0; k < 16; k++) if (sprite_state[k] && sprite_type[k] == 0xD5) return k;
  return -1;
}
// The replay, up to the man's given state (4: the time is running).
static bool ReplayTo(int state) {
  SaveLoadSlot(kSaveLoad_Replay, 256 + 6);
  for (int f = 0; f < 115000; f++) {
    Run(0, 1);
    int k = Man();
    if (main_module_index == 9 && overworld_screen_index == 0x68 && k >= 0 && sprite_ai_state[k] == state) return true;
  }
  return false;
}
static int Treasure(void) {
  for (int k = 0; k < 16; k++)
    if (sprite_state[k] && (sprite_type[k] >= 0xD9 && sprite_type[k] <= 0xDB || sprite_type[k] == 0xDF || sprite_type[k] == 0xEB)) return k;
  return -1;
}
static const char *Name(int type) {
  return type == 0xD9 ? "Green rupee" : type == 0xDA ? "Blue rupee" : type == 0xDB ? "Red rupee" :
         type == 0xDF ? "Small magic jar" : "Piece of heart";
}
static int s_bad;
static void Check(int *count, const char *want, const char *what, int x, int y, int d) {
  if (!strcmp(s_said, want)) { ++*count; return; }
  if (s_bad++ < 12) printf("WRONG: %s at %d,%d facing %d: expected '%s', said '%s'\n", what, x, y, d, want, s_said);
}

static int Field(void) {
  int empty = 0, again = 0, hard = 0, plain = 0, turned = 0, taken = 0, sides[2] = {0}, types[5] = {0};
  if (!ReplayTo(4)) return printf("the digging game was not reached\n"), 1;
  PatchCommand('l');
  SaveLoadSlot(kSaveLoad_Save, 9);
  for (int y = 2680; y <= 2808; y += 16) for (int x = 120; x <= 376; x += 16) for (int d = 0; d < 4; d++) for (int w = 0; w < 3; w++) {
    Load(9);
    link_x_coord = x; link_y_coord = y; link_direction_facing = d * 2;
    if (w == 2) {                                  // a piece of heart can come out from the 25th hole on
      beamos_x_hi[1] = 30; beamos_x_hi[0] = 0; save_ow_event_info[0x68] &= ~0x40;
      byte_7E0FA1 = x * 7 + y * 3 + d * 59;        // the random numbers, for more variety
    }
    Run(0, 3 + (x * 3 + y * 5 + d * 7 + w * 41) % 89);
    if (link_x_coord != x || link_y_coord != y) continue;   // not a place to stand
    s_said[0] = 0;
    int holes = beamos_x_hi[1], it = -1, rupees = link_rupees_goal;
    Run(kY, 4);
    for (int i = 0; i < 12 && it < 0; i++) { Run(0, 1); it = Treasure(); }
    if (beamos_x_hi[1] == holes) {
      Run(0, 45);
      Check(&hard, "Can't dig here.", "hard ground", x, y, d);
      continue;
    }
    if (it < 0) {
      Run(0, 45);
      Check(&empty, "", "an empty hole", x, y, d);
      s_said[0] = 0;
      Run(kY, 4); Run(0, 50);
      Check(&again, "Already dug.", "the same hole", x, y, d);
      continue;
    }
    int type = sprite_type[it];
    char first[64], want[128];
    snprintf(first, sizeof(first), "%s", s_said);
    Run(0, 200);
    if (!sprite_state[it]) {                       // it came back to Link, who took it
      taken++;
      if (strncmp(first, Name(type), strlen(Name(type)))) Check(&plain, "(its name)", "a treasure taken at once", x, y, d);
      continue;
    }
    bool left = Sprite_GetX(it) < x;
    snprintf(want, sizeof(want), "%s, %s.", Name(type), left ? "left" : "right");
    if (strcmp(first, want)) {                     // it flew the other way first: both are said
      char both[128];
      snprintf(both, sizeof(both), "%s, %s. %s", Name(type), left ? "right" : "left", want);
      Check(&turned, both, "a treasure turned back", x, y, d);
    } else {
      Check(&plain, want, "a treasure", x, y, d);
    }
    sides[!left]++;
    types[type == 0xDF ? 3 : type == 0xEB ? 4 : type - 0xD9]++;
  }
  printf("treasures %d, and %d turned back by something, said again; %d came back to Link at once\n", plain, turned, taken);
  printf("  resting left %d, right %d; green %d, blue %d, red %d, magic %d, heart %d\n", sides[0], sides[1], types[0], types[1], types[2], types[3], types[4]);
  printf("empty holes %d, nothing said; the same hole again %d; can't be dug %d\n", empty, again, hard);
  printf("wrong: %d\n", s_bad);
  return s_bad != 0;
}

static int MakeSaves(void) {
  // Stop the replay as it walks up to the man, then leave Link standing.
  SaveLoadSlot(kSaveLoad_Replay, 256 + 6);
  int f = 0;
  for (; f < 115000; f++) {
    Run(0, 1);
    int k = Man();
    if (main_module_index == 9 && overworld_screen_index == 0x68 && k >= 0 && sprite_ai_state[k] == 0 &&
        abs(link_x_coord - Sprite_GetX(k)) < 12 && link_y_coord - Sprite_GetY(k) < 40 && link_y_coord > Sprite_GetY(k)) break;
  }
  PatchCommand('l');
  Run(0, 30);
  int k = Man();
  if (k < 0 || main_module_index != 9) return printf("not in front of the man\n"), 1;
  printf("frame %d: Link %d,%d, the man %d,%d, %d rupees\n", f, link_x_coord, link_y_coord, Sprite_GetX(k), Sprite_GetY(k), link_rupees_goal);
  SaveLoadSlot(kSaveLoad_Save, 3);
  // Rehearsal: talk, pay, and walk in once he has stepped aside.
  Load(3);
  Run(kUp, 30);
  for (int i = 0; i < 40 && sprite_ai_state[Man()] < 2; i++) { Run(kA, 8); Run(0, 50); }
  for (int i = 0; i < 40 && sprite_ai_state[Man()] < 4; i++) { Run(main_module_index == 14 ? kA : 0, 8); Run(0, 30); }
  printf("state %d, %d rupees, Link %d,%d, the man %d,%d\n", sprite_ai_state[Man()], link_rupees_goal, link_x_coord, link_y_coord, Sprite_GetX(Man()), Sprite_GetY(Man()));
  Run(kRight, 16); Run(kUp, 70);
  printf("after walking right and up: Link %d,%d\n", link_x_coord, link_y_coord);

  // The two that chance decides. Y is pressed kFirst to kLast frames after loading.
  enum { kFirst = 50, kLast = 80 };
  static uint8 now[0x20000];
  if (!ReplayTo(4)) return printf("the digging game was not reached\n"), 1;
  PatchCommand('l');
  SaveLoadSlot(kSaveLoad_Save, 9);
  int best = 0, seed = 0;
  for (int s = 0; s < 256; s++) {
    Load(9);
    link_x_coord = 290; link_y_coord = 2744; link_direction_facing = 6;
    beamos_x_hi[1] = 30; beamos_x_hi[0] = 0; save_ow_event_info[0x68] &= ~0x40;
    byte_7E0FA1 = s;
    Run(0, kFirst);
    int hearts = 0;
    for (int w = kFirst; w <= kLast; w++) {
      memcpy(now, g_ram, sizeof(now));
      Run(kY, 4); Run(0, 8);
      int it = Treasure();
      hearts += it >= 0 && sprite_type[it] == 0xEB;
      memcpy(g_ram, now, sizeof(now)); Run(0, 1);
    }
    if (hearts > best) best = hearts, seed = s;
  }
  Load(9);
  link_x_coord = 290; link_y_coord = 2744; link_direction_facing = 6;
  beamos_x_hi[1] = 30; beamos_x_hi[0] = 0; save_ow_event_info[0x68] &= ~0x40;
  byte_7E0FA1 = seed;
  SaveLoadSlot(kSaveLoad_Save, 4);
  printf("piece of heart: %d of %d moments to press Y\n", best, kLast - kFirst + 1);

  Load(9);
  link_x_coord = 276; link_y_coord = 2702; link_direction_facing = 6;
  SaveLoadSlot(kSaveLoad_Save, 5);
  int turned = 0, taken = 0, other = 0, none = 0;
  for (int w = kFirst; w <= kLast; w++) {
    Load(5); Run(0, w); s_said[0] = 0;
    Run(kY, 4); Run(0, 8);
    int it = Treasure();
    if (it < 0) { none++; continue; }
    Run(0, 90);
    if (strstr(s_said, "right.") && strstr(s_said, "left.")) turned++; else other++;
    if (turned == 1) printf("turned back: %s\n", s_said);
    for (int i = 0; i < 60 && sprite_state[it]; i++) Run(kLeft, 1);
    taken += !sprite_state[it];
  }
  printf("turned back %d, all taken by walking left: %s; other treasures %d; empty %d\n", turned, taken == turned ? "yes" : "no", other, none);
  return 0;
}

int main(int argc, char **argv) {
  StartGame();
  if (argc > 1 && !strcmp(argv[1], "field")) return Field();
  if (argc > 1 && !strcmp(argv[1], "saves")) return MakeSaves();
  printf("usage: digging_field field | saves\n");
  return 2;
}
