// Accessibility mod: the Dark World archery game (sprite 0x65). Five shots at a row of moving
// targets, with a row of moving hands in front. The amount won is drawn over a target that was
// hit, and the shots left over the man; neither is in a message. Decided by the owner on
// 2026-12-19 (docs/SPEECH_RULES.md, "Archery game"). What is drawn: docs/UI_SCREENS.md, "Archery
// game".
//
// This file only READS game memory.
#include "archery.h"
#include "speech.h"
#include "text_decode.h"
#include "../types.h"
#include "../variables.h"

enum {
  kSprite_ArcheryGame = 0x65,  // sprite_A: 0 the man (always slot 0), 1 a target, 2 a hand
  kAncilla_Arrow = 9,          // in flight
  kAncilla_ArrowStuck = 10,    // in what it hit, for a little over two seconds
};

// Whether a game is being played: the man is in state 2 from taking the 20 rupees until Link
// talks to him again (ArcheryGame_Host, src/sprite_main.c).
static bool Playing(void) {
  return main_module_index == 0x07 && sprite_state[0] == 9 && sprite_type[0] == kSprite_ArcheryGame &&
      sprite_A[0] == 0 && sprite_ai_state[0] == 2;
}

int Archery_ShotsLeft(void) {
  // ArcheryGame_Host_ProctorGame draws them. It doesn't run while a message or a menu is open,
  // and sprite_head_dir is 0 until its first run, which hands out the five shots.
  return Playing() && submodule_index == 0 && sprite_head_dir[0] != 0 ? archery_game_arrows_left : -1;
}

// What a missed arrow ran into, by its direction: up (ancilla_dir 0) is towards the targets, where
// a red curtain covers the whole wall that Link can shoot at. The other walls are named, because a
// sighted player sees that Link is facing the wrong way (owner, 2026-12-19). Nothing else in the
// room stops an arrow: the counter, the stool and the man don't.
static const char *const kWalls[4] = {"curtain", "bottom wall", "left wall", "right wall"};

static void SayMiss(const char *what) {
  char text[32];
  StrBuf sb;
  Sb_Init(&sb, text, sizeof(text));
  Sb_Printf(&sb, "Missed, %s.", what);
  Speech_Say(text, kSpeech_Queue);  // quick shots land faster than they can be said; none is lost
}

// The frame an arrow lands, Ancilla09_Arrow (src/ancilla.c) turns it into a stuck one and puts
// the sprite it hit in ancilla_S, or 0xFF for a wall. For a target it also sets sprite_B, which
// picks the amount ArcheryGame_DrawPrize draws, and which Sprite_GoodOrBadArcheryTarget may
// raise the same frame, before this runs: 6 once all five arrows have hit one target.
static void SayLanding(int k) {
  static const uint8 kPrize[6] = {4, 8, 16, 32, 64, 99};  // the digits drawn, and what is paid
  int j = ancilla_S[k];
  if (j >= 16) {
    SayMiss(kWalls[ancilla_dir[k] & 3]);
  } else if (sprite_type[j] == kSprite_ArcheryGame && sprite_A[j] == 1) {
    int i = sprite_B[j] - 1;
    char text[32];
    StrBuf sb;
    Sb_Init(&sb, text, sizeof(text));
    Sb_Printf(&sb, "%d rupees.", kPrize[i < 0 ? 0 : i > 5 ? 5 : i]);
    Speech_Say(text, kSpeech_Queue);
  } else {
    SayMiss("hand");
  }
}

void Archery_Tick(void) {
  static uint8 last[5];  // ancilla_type of the slots arrows use
  bool playing = Playing();
  for (int k = 4; k >= 0; k--) {
    if (playing && last[k] == kAncilla_Arrow) {
      if (ancilla_type[k] == kAncilla_ArrowStuck)
        SayLanding(k);
      else if (ancilla_type[k] == 0 && (ancilla_dir[k] & 3) == 1)
        SayMiss("door");  // gone off the bottom of the screen, through the open doorway, with no sound
    }
    last[k] = ancilla_type[k];
  }
}
