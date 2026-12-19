// Accessibility mod: the Dark World digging game. A dig can throw out a treasure, which lands
// nearly three of Link's widths to one side of him, or further for a piece of heart, and is gone
// after about 8.5 seconds unless he walks to it; a piece of heart stays. The game's sound is the
// same for all of them. A dig on a hole, or on a flower or a
// stone, only clinks. Decided by the owner on 2026-12-19 (docs/SPEECH_RULES.md, "Digging game").
// What is drawn: docs/UI_SCREENS.md, "Digging game". Picking a treasure up is spoken by pickups.c.
//
// This file only READS game memory.
#include "digging.h"
#include "speech.h"
#include "text_decode.h"
#include "../types.h"
#include "../variables.h"
#include "../sprite.h"

// What DiggingGameGuy_AttemptPrizeSpawn (src/player.c) can throw out, named as in pickups.c.
static const struct { uint8 type; const char *name; } kTreasures[] = {
  {0xD9, "Green rupee"}, {0xDA, "Blue rupee"}, {0xDB, "Red rupee"}, {0xDF, "Small magic jar"},
  {0xEB, "Piece of heart"},
};

static struct {
  bool playing;
  uint8 timer;        // player_handler_timer on the last frame: LinkItem_Shovel digs as it turns 1
  uint8 digs;         // holes dug in this game (beamos_x_hi[1], which the game counts them in)
  bool failed_last;   // the last line said here was a dig that failed
  int slot;           // the treasure being followed until it settles, -1 = none
  uint8 type;
  bool left;          // the side last said
  uint16 link_x;      // where Link stood when he dug it up
} s_dig = { .slot = -1 };

static const char *TreasureName(int type) {
  for (int i = 0; i < countof(kTreasures); i++)
    if (kTreasures[i].type == type)
      return kTreasures[i].name;
  return NULL;
}

static void SayTreasure(void) {
  char text[48];
  StrBuf sb;
  Sb_Init(&sb, text, sizeof(text));
  Sb_Printf(&sb, "%s, %s.", TreasureName(s_dig.type), s_dig.left ? "left" : "right");
  Speech_Say(text, kSpeech_Queue);
  s_dig.failed_last = false;
}

// The treasure thrown out this frame: its sprite_delay_aux4 starts at 48 and has run once.
static int NewTreasure(void) {
  for (int k = 0; k < 16; k++)
    if (sprite_state[k] != 0 && sprite_delay_aux4[k] >= 47 && TreasureName(sprite_type[k]))
      return k;
  return -1;
}

// Whether the square Link digs is already a hole (map16 0xDC9). The square is the one
// TileDetect_MainHandler(2) tests (src/player.c), by his feet: on his left if he faces left, else
// on his right. Its place in overworld_tileattr is worked out as Overworld_ToolAndTileInteraction
// does (src/overworld.c).
static bool OnHole(void) {
  uint16 x = ((link_x_coord + (link_direction_facing == 4 ? 0 : 19)) & tilemap_location_calc_mask) >> 3;
  uint16 y = (link_y_coord + 22) & tilemap_location_calc_mask;
  uint16 pos = ((y - overworld_offset_base_y) & overworld_offset_mask_y) * 8 +
      ((x - overworld_offset_base_x) & overworld_offset_mask_x);
  return overworld_tileattr[pos >> 1] == 0xDC9;
}

// The fence, a flower or a stone can send a treasure back past Link. Once it has settled, its side
// is said again if it isn't the one said as it flew out.
static void FollowTreasure(void) {
  int k = s_dig.slot;
  if (k < 0)
    return;
  if (sprite_state[k] == 0 || sprite_type[k] != s_dig.type) {
    s_dig.slot = -1;  // taken, or gone
  } else if ((uint8)(sprite_x_vel[k] + 1) <= 2 && sprite_z[k] == 0) {  // a piece of heart creeps left at -1 for ever
    s_dig.slot = -1;
    bool left = (int16)(Sprite_GetX(k) - s_dig.link_x) < 0;
    if (left != s_dig.left) {
      s_dig.left = left;
      SayTreasure();
    }
  }
}

void Digging_Tick(void) {
  bool playing = main_module_index == 0x09 && is_archer_or_shovel_game == 1;
  uint8 timer = player_handler_timer, digs = beamos_x_hi[1];
  if (!playing) {
    if (main_module_index == 0x0E && s_dig.playing)
      return;  // a message or the item menu, over the game; it goes on afterwards
    s_dig.playing = false;
    s_dig.slot = -1;
    return;
  }
  if (!s_dig.playing) {
    s_dig.playing = true;
    s_dig.failed_last = false;
    s_dig.timer = timer;
    s_dig.digs = digs;
  }
  FollowTreasure();

  bool dug = timer == 1 && s_dig.timer != 1 && (link_position_mode & 1);
  bool hole = digs != s_dig.digs;
  s_dig.timer = timer;
  s_dig.digs = digs;
  if (hole) {
    int k = NewTreasure();
    if (k >= 0) {
      s_dig.slot = k;
      s_dig.type = sprite_type[k];
      s_dig.left = (int8)sprite_x_vel[k] < 0;
      s_dig.link_x = link_x_coord;
      SayTreasure();
    } else {
      s_dig.failed_last = false;  // an empty hole: nothing is said
    }
  } else if (dug) {
    // Failing again cuts off the last time, so that digging on in one spot doesn't pile up lines,
    // but not in the second when the countdown says its number (Timer_Tick, status.c).
    uint8 t = super_bomb_indicator_unk2;
    bool number = t >= 29 && t < 0x80 || t == 20 || t == 10 || t == 5;
    Speech_Say(OnHole() ? "Already dug." : "Can't dig here.",
               s_dig.failed_last && !number ? kSpeech_Interrupt : kSpeech_Queue);
    s_dig.failed_last = true;
  }
}
