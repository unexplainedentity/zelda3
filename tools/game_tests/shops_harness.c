// Offline check of the shop speech, without starting the game (written 2026-12-19). Links the
// mod's own src/access/shops.c with stand-ins for game memory and speech, sets out each shop's
// items as SpritePrep_Shopkeeper, SpritePrep_PotionShop and SpritePrep_BombShoppe place them
// (src/sprite_main.c), and walks Link past them. It covers every shop, including the ones no
// replay reaches. Also checks that Shops_Tick changes no game memory (hard rule 1).
// Build and run from the repo root, in a VS 2022 x64 developer prompt, with <out> outside the repo:
//   cl /nologo /std:c11 /Fo<out>\ /Fe<out>\shops_harness.exe tools\game_tests\shops_harness.c src\access\shops.c
//   <out>\shops_harness.exe
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include "../../src/types.h"
#include "../../src/variables.h"
#include "../../src/access/shops.h"
#include "../../src/access/speech.h"
#include "../../src/access/text_decode.h"

// --- Stand-ins -----------------------------------------------------------------------------
uint8 g_ram[131072];
static uint8 s_before[sizeof(g_ram)];
static char s_said[4096];  // everything spoken since Expect last looked; '!' marks an interrupt

void Speech_Say(const char *utf8, int flags) {
  size_t n = strlen(s_said);
  snprintf(s_said + n, sizeof(s_said) - n, "%s%s%s", n ? " | " : "", flags & kSpeech_Interrupt ? "!" : "", utf8);
}
const char *ItemMenu_ShieldName(int shield) { return shield == 1 ? "Blue Shield" : shield == 2 ? "Red Shield" : "?"; }
uint16 Sprite_GetX(int k) { return sprite_x_lo[k] | sprite_x_hi[k] << 8; }
uint16 Sprite_GetY(int k) { return sprite_y_lo[k] | sprite_y_hi[k] << 8; }
void Sb_Init(StrBuf *sb, char *buf, int cap) { sb->p = buf; sb->len = 0; sb->cap = cap; buf[0] = 0; }
void Sb_Add(StrBuf *sb, const char *s) {
  while (*s && sb->len < sb->cap - 1) sb->p[sb->len++] = *s++;
  sb->p[sb->len] = 0;
}
void Sb_Printf(StrBuf *sb, const char *fmt, ...) {
  char tmp[256];
  va_list va;
  va_start(va, fmt);
  vsnprintf(tmp, sizeof(tmp), fmt, va);
  va_end(va);
  Sb_Add(sb, tmp);
}

// --- Checks --------------------------------------------------------------------------------
static int s_pass, s_fail;

static void Tick(void) {
  memcpy(s_before, g_ram, sizeof(g_ram));
  Shops_Tick();
  if (memcmp(s_before, g_ram, sizeof(g_ram))) {
    s_fail++;
    printf("FAIL Shops_Tick changed game memory\n");
  }
}

static void Expect(const char *label, const char *want) {
  bool ok = !strcmp(s_said, want);
  ok ? s_pass++ : s_fail++;
  printf("%s %s | %s\n", ok ? "ok  " : "FAIL", label, s_said[0] ? s_said : "(nothing)");
  if (!ok) printf("     expected | %s\n", want);
  s_said[0] = 0;
}

static void Put(int k, int type, int subtype, int x, int y) {
  sprite_type[k] = type; sprite_subtype2[k] = subtype; sprite_state[k] = 9;
  sprite_x_lo[k] = x; sprite_x_hi[k] = x >> 8; sprite_y_lo[k] = y; sprite_y_hi[k] = y >> 8;
}
static void Link(int x, int y) { link_x_coord = x; link_y_coord = y; }
static void Enter(int room) {  // a new visit: from outdoors, through the fade
  main_module_index = 9; submodule_index = 0; Tick();
  memset(sprite_state, 0, 16); memset(sprite_ai_state, 0, 16);
  dungeon_room_index = room; main_module_index = 7; submodule_index = 15; Tick();
}
static void Play(void) { main_module_index = 7; submodule_index = 0; Tick(); }
static void Box(void) { main_module_index = 14; submodule_index = 2; Tick(); Tick(); }

// Walks Link from x0 to x1 at height y, one pixel a frame.
static void Walk(int x0, int x1, int y) {
  for (int x = x0; x != x1; x += x1 > x0 ? 1 : -1) { Link(x, y); Play(); }
}

static const struct { int room, keeper_x, keeper_y, item[3]; const char *list, *passed; } kShops[] = {
  {0x11F, 0x170, 0x160, {7, 10, 12}, "Red potion, 150 rupees. Heart, 10 rupees. 10 bombs, 50 rupees.",
   "!Red potion, 150 rupees. | !Heart, 10 rupees. | !10 bombs, 50 rupees."},
  {0x112, 0x170, 0x140, {7, 10, 12}, "Red potion, 150 rupees. Heart, 10 rupees. 10 bombs, 50 rupees.",
   "!Red potion, 150 rupees. | !Heart, 10 rupees. | !10 bombs, 50 rupees."},
  {0x0FF, 0x070, 0x040, {7, 10, 12}, "Red potion, 150 rupees. Heart, 10 rupees. 10 bombs, 50 rupees.",
   "!Red potion, 150 rupees. | !Heart, 10 rupees. | !10 bombs, 50 rupees."},
  {0x10F, 0x070, 0x150, {7, 8, 12}, "Red potion, 150 rupees. Blue Shield, 50 rupees. 10 bombs, 50 rupees.",
   "!Red potion, 150 rupees. | !Blue Shield, 50 rupees. | !10 bombs, 50 rupees."},
  {0x110, 0x070, 0x150, {9, 13, 11}, "Red Shield, 500 rupees. Bee, 10 rupees. 10 arrows, 30 rupees.",
   "!Red Shield, 500 rupees. | !Bee, 10 rupees. | !10 arrows, 30 rupees."},
};

int main(void) {
  char label[64];
  for (int i = 0; i < countof(kShops); i++) {
    int kx = kShops[i].keeper_x, ky = kShops[i].keeper_y, row = ky + 0x27;
    Enter(kShops[i].room);
    Put(0, 0xBB, 0, kx, ky);
    for (int j = 0; j < 3; j++) {
      Put(12 - j, 0xBB, kShops[i].item[j], kx - 44 + j * 52, row);
      sprite_flags4[12 - j] = 0x1C;  // the shields' value between frames; must not matter
    }
    Link(kx + 8, ky + 0x88);
    snprintf(label, sizeof(label), "room 0x%03X, before the greeting", kShops[i].room);
    Play(); Expect(label, "");
    sprite_ai_state[0] = 1; Box(); Expect("  greeting open", "");
    Play(); Play(); Expect("  greeting closed", kShops[i].list);
    Walk(kx - 74, kx + 100, row + 16); Expect("  past the row, left to right", kShops[i].passed);
    Link(kx + 8, ky + 0x88); Play();
    Expect("  stepped away", "");
  }

  // Coming and going at one item, buying it, and coming back to the shop (Kakariko's, 0x11F).
  Enter(0x11F);
  Put(0, 0xBB, 0, 0x170, 0x160); sprite_ai_state[0] = 1;
  Put(12, 0xBB, 7, 0x144, 0x187); Put(11, 0xBB, 10, 0x178, 0x187); Put(10, 0xBB, 12, 0x1AC, 0x187);
  Link(0x178, 0x1D8); Play(); s_said[0] = 0;
  Link(0x178, 0x187 + 25); Play(); Expect("one pixel out of reach", "");
  Link(0x178, 0x187 + 24); Play(); Play(); Expect("in reach", "!Heart, 10 rupees.");
  Link(0x178, 0x187 + 28); Play(); Link(0x178, 0x187 + 20); Play(); Expect("a small step back and forth", "");
  Link(0x178, 0x187 + 29); Play(); Link(0x178, 0x187 + 20); Play(); Expect("stepped away and back", "!Heart, 10 rupees.");
  Box(); Play(); Expect("a refusal or the item menu, still beside it", "");
  sprite_state[11] = 0; Box(); Play(); Play(); Expect("bought", "");
  link_is_on_lower_level = 1; Link(0x144, 0x187 + 16); Play(); Expect("on another level", "");
  link_is_on_lower_level = 0;
  Enter(0x11F);
  Put(0, 0xBB, 0, 0x170, 0x160); sprite_ai_state[0] = 1;
  Put(12, 0xBB, 7, 0x144, 0x187); Put(10, 0xBB, 12, 0x1AC, 0x187);
  Link(0x178, 0x1D8); Play(); Expect("a new visit", "Red potion, 150 rupees. 10 bombs, 50 rupees.");

  // The potion shop: nobody speaks first. With the bag of powder, which isn't in the row.
  Enter(0x109);
  Link(120, 0x1D8);
  Put(0, 0xE9, 0, 160, 432); Put(15, 0xE9, 1, 144, 432);
  Put(14, 0xE9, 2, 120, 360); Put(13, 0xE9, 3, 168, 360); Put(12, 0xE9, 4, 72, 360);
  Expect("potion shop, fading in", "");
  Play(); Play(); Expect("potion shop, walking in", "Red potion, 120 rupees. Green potion, 60 rupees. Blue potion, 160 rupees. "
                                                 "Bag beside the shopkeeper, no price shown.");
  Walk(50, 190, 368); Expect("  past the pots", "!Red potion, 120 rupees. | !Green potion, 60 rupees. | !Blue potion, 160 rupees.");
  Link(144, 444); Box(); Play(); Expect("  a step from the bag, a message closed", "");
  Link(144, 440); Play(); Play(); Expect("  beside the bag", "!Bag, no price shown.");
  sprite_state[15] = 0; Box(); Play(); Expect("  bag taken", "");
  Link(120, 372); Play(); Expect("  no bottle, a step from a pot", "");
  Box(); Play(); Play(); Expect("  no bottle, the pot's message closed", "!Green potion, 60 rupees.");
  Link(120, 371); Box(); Play(); Expect("  the same pot again", "");

  Enter(0x109);
  Link(120, 0x1D8);
  Put(0, 0xE9, 0, 160, 432); Put(15, 0xE9, 2, 120, 360); Put(14, 0xE9, 3, 168, 360); Put(13, 0xE9, 4, 72, 360);
  Play(); Expect("potion shop, no bag", "Red potion, 120 rupees. Green potion, 60 rupees. Blue potion, 160 rupees.");

  // The bomb shop, before and after the red bomb is for sale.
  Enter(0x11C);
  Link(120, 0x1D8);
  Put(0, 0xB5, 0, 144, 400); Put(15, 0xB5, 1, 120, 376); Put(13, 0xB5, 3, 148, 416);
  Play(); Play(); Expect("bomb shop", "Bombs, no price shown.");
  Link(120, 384); Play(); Expect("  beside the pile", "!Bombs, no price shown.");
  Enter(0x11C);
  Link(120, 0x1D8);
  Put(0, 0xB5, 0, 144, 400); Put(15, 0xB5, 1, 120, 376); Put(14, 0xB5, 2, 88, 376);
  Play(); Play(); Expect("bomb shop with the red bomb", "Red bomb, bombs, no prices shown.");
  Link(88, 384); Play(); Expect("  beside the red bomb", "!Red bomb, no price shown.");
  Link(104, 384); Play(); Expect("  between them, where A buys the pile", "!Bombs, no price shown.");

  // People drawn with the shopkeeper's sprite who sell nothing this way: chest games, thieves.
  for (int sub = 1; sub <= 6; sub++) {
    Enter(0x100 + sub);
    Put(0, 0xBB, sub, 120, 376); sprite_ai_state[0] = 1;
    Link(120, 384); Play(); Play();
  }
  Expect("chest games and thieves", "");
  printf("passed %d, failed %d\n", s_pass, s_fail);
  return s_fail != 0;
}
