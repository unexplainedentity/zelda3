// Offline check of the archery game speech, without starting the game (written 2026-12-19). Links
// the mod's own src/access/archery.c with stand-ins for game memory and speech, and sets the
// memory as the game leaves it at the end of each frame: Ancilla09_Arrow (src/ancilla.c) when an
// arrow lands, Sprite_GoodOrBadArcheryTarget and ArcheryGame_Host_ProctorGame (src/sprite_main.c)
// for the amount and the shots left. It covers what a scripted game can't be sure to reach, such
// as 32, 64 and 99 rupees. Also checks that the module changes no game memory (hard rule 1).
// Build and run from the repo root, in a VS 2022 x64 developer prompt, with <out> outside the repo:
//   cl /nologo /std:c11 /Fo<out>\ /Fe<out>\archery_harness.exe tools\game_tests\archery_harness.c src\access\archery.c
//   <out>\archery_harness.exe
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include "../../src/types.h"
#include "../../src/variables.h"
#include "../../src/access/archery.h"
#include "../../src/access/speech.h"
#include "../../src/access/text_decode.h"

// --- Stand-ins -----------------------------------------------------------------------------
uint8 g_ram[131072];
static uint8 s_before[sizeof(g_ram)];
static char s_said[1024];  // everything spoken since Expect last looked; '!' marks an interrupt

void Speech_Say(const char *utf8, int flags) {
  size_t n = strlen(s_said);
  snprintf(s_said + n, sizeof(s_said) - n, "%s%s%s", n ? " | " : "", flags & kSpeech_Interrupt ? "!" : "", utf8);
}
void Sb_Init(StrBuf *sb, char *buf, int cap) { sb->p = buf; sb->len = 0; sb->cap = cap; buf[0] = 0; }
void Sb_Printf(StrBuf *sb, const char *fmt, ...) {
  va_list va;
  va_start(va, fmt);
  vsnprintf(sb->p + sb->len, sb->cap - sb->len, fmt, va);
  va_end(va);
  sb->len = (int)strlen(sb->p);
}

// --- Checks --------------------------------------------------------------------------------
static int s_pass, s_fail;

static void Tick(void) {
  memcpy(s_before, g_ram, sizeof(g_ram));
  Archery_Tick();
  Archery_ShotsLeft();
  if (memcmp(s_before, g_ram, sizeof(g_ram))) {
    s_fail++;
    printf("FAIL archery.c changed game memory\n");
  }
}
static void Expect(const char *label, const char *want) {
  bool ok = !strcmp(s_said, want);
  ok ? s_pass++ : s_fail++;
  printf("%s %s | %s\n", ok ? "ok  " : "FAIL", label, s_said[0] ? s_said : "(nothing)");
  if (!ok) printf("     expected | %s\n", want);
  s_said[0] = 0;
}
static void ExpectShots(const char *label, int want) {
  int got = Archery_ShotsLeft();
  got == want ? s_pass++ : s_fail++;
  printf("%s %s | %d\n", got == want ? "ok  " : "FAIL", label, got);
}

enum { kMan = 0, kTarget = 2, kHand = 5, kWall = 0xFF, kGone = 0xFE };  // kGone: off the screen
static int s_dir;  // the way Link faces: 0 up, 1 down, 2 left, 3 right

// A room with the man in slot 0, targets in 1 to 3 and hands in 4 to 7 (SpritePrep_ArrowGame_bounce).
static void Room(void) {
  memset(g_ram, 0, sizeof(g_ram));
  main_module_index = 7;
  for (int k = 0; k < 8; k++) {
    sprite_type[k] = 0x65; sprite_state[k] = 9;
    sprite_A[k] = k == 0 ? 0 : k < 4 ? 1 : 2;
  }
}
static void StartGame(void) { sprite_ai_state[kMan] = 2; sprite_head_dir[kMan] = 1; archery_game_arrows_left = 5; }
// Fires from slot k, flies for a few frames and lands on sprite hit.
static void Shoot(int k, int hit) {
  archery_game_arrows_left--;
  ancilla_type[k] = 9; ancilla_S[k] = 0xFF; ancilla_dir[k] = s_dir | 4;
  for (int i = 0; i < 20; i++) Tick();
  ancilla_type[k] = hit == kGone ? 0 : 10; ancilla_S[k] = hit;
  Tick();
}
static void ClearArrows(void) { memset(ancilla_type, 0, 5); Tick(); }

int main(void) {
  static const char *const kAmount[6] = {"4 rupees.", "8 rupees.", "16 rupees.", "32 rupees.", "64 rupees.", "99 rupees."};
  Room();
  Tick();
  Expect("walking in", "");
  ExpectShots("before a game", -1);
  ancilla_type[4] = 9; Tick(); ancilla_type[4] = 10; ancilla_S[4] = kWall; Tick();
  Expect("an arrow landing with no game on", "");
  ClearArrows();

  sprite_ai_state[kMan] = 2;
  ExpectShots("paid, before the five shots are handed out", -1);
  StartGame();
  ExpectShots("game on", 5);
  for (int i = 0; i < 5; i++) {
    sprite_B[kTarget] = i + 1;
    Shoot(i, kTarget);
    Expect("target", kAmount[i]);
    ExpectShots("shots left", 4 - i);
  }
  for (int i = 0; i < 150; i++) Tick();
  Expect("the stuck arrows, while they stay", "");
  ClearArrows();
  Expect("the arrows going", "");

  StartGame();
  sprite_B[kTarget] = 6;
  Shoot(4, kTarget);
  Expect("all five in one target", kAmount[5]);
  Shoot(3, kHand);
  Expect("hand", "Missed, hand.");
  Shoot(2, kWall);
  Expect("the curtain", "Missed, curtain.");
  s_dir = 1; Shoot(1, kWall);
  Expect("facing down, the wall", "Missed, bottom wall.");
  Shoot(0, kGone);
  Expect("facing down, out through the door", "Missed, door.");
  s_dir = 2; Shoot(0, kWall);
  Expect("facing left", "Missed, left wall.");
  s_dir = 3; Shoot(0, kWall);
  Expect("facing right", "Missed, right wall.");
  s_dir = 0; ClearArrows();
  ancilla_dir[1] = ancilla_dir[0] = 4;
  ancilla_type[1] = ancilla_type[0] = 9; Tick();
  ancilla_type[1] = ancilla_type[0] = 10; ancilla_S[1] = kWall; ancilla_S[0] = kTarget; sprite_B[kTarget] = 1; Tick();
  Expect("two landing in one frame", "Missed, curtain. | 4 rupees.");
  Shoot(1, kHand);
  Expect("a slot used again", "Missed, hand.");

  archery_game_arrows_left = 2;
  main_module_index = 14; submodule_index = 2;
  ExpectShots("a message open", -1);
  main_module_index = 7; submodule_index = 0;
  ExpectShots("closed again", 2);
  archery_game_arrows_left = 0;
  ExpectShots("none left", 0);
  sprite_ai_state[kMan] = 3;
  ExpectShots("asked to shoot again", -1);

  StartGame(); s_dir = 1;
  ancilla_type[4] = 9; ancilla_dir[4] = 5; Tick();
  main_module_index = 15; memset(ancilla_type, 0, 5); Tick();
  Expect("Link leaving with an arrow in the air", "");
  s_dir = 0;

  Room();
  for (int k = 0; k < 8; k++) sprite_type[k] = 0x41;  // a soldier, anywhere else
  sprite_ai_state[0] = 2; sprite_head_dir[0] = 1;
  ClearArrows();
  Shoot(4, 3);
  Expect("an arrow in another room", "");
  ExpectShots("another room", -1);

  printf("passed %d, failed %d\n", s_pass, s_fail);
  return s_fail != 0;
}
