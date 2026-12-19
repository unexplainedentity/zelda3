// Accessibility mod: the HUD keys and the countdown. The keys read the top-of-screen display (the
// HUD) the way Hud_Rebuild and its helpers draw it (src/hud.c), one question each: hearts and
// magic, rupees, the Y item, and what Link uses up (bombs, arrows, keys). The countdown drawn
// under the hearts, and the dungeon floor label that shares its place, are spoken on their own.
// Wording: docs/SPEECH_RULES.md, "HUD keys", "Countdowns" and "Floor label". What is drawn, and when: docs/UI_SCREENS.md, "Top-of-screen display".
//
// This file only READS game memory. It reads the values and mirrors the HUD's rounding,
// rather than reading its tiles (hard rule 6).
#include "status.h"
#include "access.h"
#include "archery.h"
#include "screens_items.h"
#include "speech.h"
#include "text_decode.h"
#include "../types.h"
#include "../zelda_rtl.h"
#include "../variables.h"
#include "../features.h"

static char s_text[256];

// Whether the display is on screen: in play indoors and outdoors, and over the text box, the
// item menu, the Select menu, potions, entrances and exits (the iris), falls, game over and the
// boss victories. The dungeon map (module 0x0E, submodule 3), the world map (7) and the flute's
// map (10) cover it. The title, file select, the attract story, spawn select and the ending have
// none.
static bool HudShown(void) {
  switch (main_module_index) {
  case 0x06: case 0x07: case 0x08: case 0x09: case 0x0A: case 0x0B:
  case 0x0F: case 0x10: case 0x11: case 0x12: case 0x13: case 0x15: case 0x16: case 0x17:
    return true;
  case 0x0E:
    return submodule_index != 3 && submodule_index != 7 && submodule_index != 10;
  default:
    return false;
  }
}

// The countdown (Hud_SuperBombIndicator), a bare number drawn on the right under the life meter,
// outdoors only. Two things use it: the digging game (sprite 0xD5, 29 down to 0) and the super
// bomb once Link sets it down (src/tagalong.c, 3 down to 0, then the blast).
// super_bomb_indicator_unk2 is the number, and 0x80 and up mean none; super_bomb_indicator_unk1
// counts the frames each number stays.
static struct {
  bool running;
  bool bomb;    // the super bomb, not the digging game
  uint8 value;  // the number on screen
} s_timer;

static void SayTimer(const char *fmt, int flags) {
  char text[32];
  StrBuf sb;
  Sb_Init(&sb, text, sizeof(text));
  Sb_Printf(&sb, fmt, s_timer.value);
  Speech_Say(text, flags);
}

static void Timer_Tick(void) {
  int v = super_bomb_indicator_unk2;
  if (!s_timer.running) {
    // Started: only Module09_00_PlayerControl counts and draws it. The digging game sets 30 with
    // no frames left, so the game moves on to 29 before drawing anything; wait for that.
    if (v == 0 || v >= 0x80 || super_bomb_indicator_unk1 == 0 || player_is_indoors ||
        submodule_index != 0 || !(main_module_index == 0x09 || main_module_index == 0x0B))
      return;
    s_timer.running = true;
    s_timer.bomb = follower_indicator == 13;
    s_timer.value = v;
    SayTimer("Timer: %d.", kSpeech_Interrupt);
    return;
  }
  if (v >= 0x80 || (v == 0 && super_bomb_indicator_unk1 == 0) || player_is_indoors) {
    // Gone. It ran out if 0 was reached; the digging game clears it in the same frame as 0
    // (Sprite_D5_DigGameGuy), so there 1 was the last number seen. Otherwise it was cut short:
    // Link picked the bomb up again, went indoors, used the mirror, and so on.
    bool ran_out = s_timer.value == 0 || (!s_timer.bomb && s_timer.value == 1);
    s_timer.running = false;
    if (!ran_out && HudShown())
      Speech_Say("Timer stopped.", kSpeech_Queue);
    return;
  }
  if (v == s_timer.value)
    return;
  s_timer.value = v;
  // The bomb's numbers are no use late, so they interrupt; at 0 the blast is heard. The digging
  // game says a few, queued, so they don't cut off what Link digs up (owner, 2026-12-19).
  if (s_timer.bomb && v != 0)
    SayTimer("%d.", kSpeech_Interrupt);
  else if (!s_timer.bomb && (v == 20 || v == 10 || v == 5))
    SayTimer("%d.", kSpeech_Queue);
}

// The floor label (Hud_FloorIndicator), "1F" or "B1", drawn for about 3 seconds in the countdown's
// place each time Dungeon_PlayBlipAndCacheQuadrantVisits (src/dungeon.c) sets
// hud_floor_changed_timer to 1: on stairs, after a fall to the floor below or in from outside, and
// when Link is put back after a pit or deep water, where the floor is the same as before. Said each
// time, so that a fall tells the player which of the two happened (owner, 2026-12-19). Queued: it
// stays true.
static void Floor_Tick(void) {
  static uint8 last;
  if (main_module_index != 0x07)
    return;  // only Module07_Dungeon counts and draws it
  uint8 t = hud_floor_changed_timer;
  if (t != 0 && (last == 0 || t < last)) {  // it appeared, or started again while still shown
    char text[8];
    StrBuf sb;
    Sb_Init(&sb, text, sizeof(text));
    if (dung_cur_floor & 0x80)
      Sb_Printf(&sb, "B%d.", (dung_cur_floor ^ 0xff) + 1);  // 0xFF is B1
    else
      Sb_Printf(&sb, "%dF.", dung_cur_floor + 1);
    Speech_Say(text, kSpeech_Queue);
  }
  last = t;
}

void Status_Tick(void) {
  Timer_Tick();
  Floor_Tick();
}

// The life meter (Hud_Update_Hearts), labelled "LIFE": an empty heart per container, then the
// health rounded up to a half heart, (link_health_current + 3) & ~3, drawn as full and half
// hearts. "Life: 3 and a half hearts of 5."
static void AddLife(StrBuf *sb) {
  int health = link_health_current;
  if (health > link_health_capacity)
    health = link_health_capacity;  // an underflow, as game over starts, would be drawn past the meter
  Sb_Add(sb, "Life: ");
  Status_AddHearts(sb, health);
  Sb_Printf(sb, " of %d. ", link_health_capacity >> 3);
}

void Status_AddHearts(StrBuf *sb, int units) {
  int halves = (units + 3) >> 2, whole = halves >> 1;
  if ((halves & 1) && !whole)
    Sb_Add(sb, "half a heart");
  else if (halves & 1)
    Sb_Printf(sb, "%d and a half hearts", whole);
  else
    Sb_Printf(sb, whole == 1 ? "%d heart" : "%d hearts", whole);
}

// The magic meter (Hud_Update_Magic, kUpdateMagicPowerTilemap): 16 steps, (power + 7) >> 3 of
// them filled, so any magic at all shows. Said as a percentage of the meter, as a screen reader
// says a progress bar. "1/2" is drawn above the meter once the Mad Batter has halved the cost
// (link_magic_consumption, messages 0x110 and 0x111). It is said as part of the label, "Half
// magic: 75%", so that it can't be taken for the amount (owner, 2026-12-19).
static void AddMagic(StrBuf *sb) {
  int steps = (link_magic_power + 7) >> 3;
  if (steps > 16)
    steps = 16;
  Sb_Printf(sb, "%s: %d%%.", link_magic_consumption >= 1 ? "Half magic" : "Magic", (steps * 100 + 8) / 16);
}

// One counter: "120 rupees". With ShowMaxItemsInYellow on, a counter at its maximum is drawn in
// yellow (Hud_Update_Inventory), said as "full".
static void AddCount(StrBuf *sb, int n, const char *one, const char *many, bool at_max) {
  Sb_Printf(sb, "%d %s", n, n == 1 ? one : many);
  if (at_max && (enhanced_features0 & kFeatures0_ShowMaxItemsInYellow))
    Sb_Add(sb, " full");
}

// Starts a HUD key's text. Returns false, having said so, when the display isn't on screen.
static bool Begin(StrBuf *sb) {
  Sb_Init(sb, s_text, sizeof(s_text));
  if (HudShown())
    return true;
  Speech_Say("Status not shown.", kSpeech_Interrupt);
  return false;
}

// "Timer: 12. Life: 3 and a half hearts of 5. Magic: 75%." The countdown comes first, only while
// it runs: it can't wait.
void Status_SayLife(void) {
  StrBuf sb;
  if (!Begin(&sb))
    return;
  if (s_timer.running)
    Sb_Printf(&sb, "Timer: %d. ", s_timer.value);
  AddLife(&sb);
  AddMagic(&sb);
  Speech_Say(s_text, kSpeech_Interrupt);
}

void Status_SayRupees(void) {
  StrBuf sb;
  if (!Begin(&sb))
    return;
  int max_rupees = (enhanced_features0 & kFeatures0_CarryMoreRupees) ? 9999 : 999;  // MaxRupees
  AddCount(&sb, link_rupees_actual, "rupee", "rupees", link_rupees_actual == max_rupees);
  Sb_Add(&sb, ".");
  Speech_Say(s_text, kSpeech_Interrupt);
}

// The item box (Hud_UpdateItemBox): the Y item's picture, named as in the item menu, with its
// count if it has one.
void Status_SayItem(void) {
  StrBuf sb;
  if (!Begin(&sb))
    return;
  if (!ItemMenu_AddHudItem(&sb, hud_cur_item))
    Sb_Add(&sb, "No item");
  Sb_Add(&sb, ".");
  Speech_Say(s_text, kSpeech_Interrupt);
}

// What Link uses up (Hud_Update_Inventory): bombs and arrows always, and small keys only where
// link_num_keys isn't 0xFF, which is in dungeons (Hud_RebuildIndoor sets 0xFF in other indoor
// places). The arrows' picture is silver with the silver bow (link_item_bow 3 or 4). In the archery
// game the shots left come first: they are drawn over the man, not on the display, and are apart
// from Link's own arrows, which the game doesn't use up (owner, 2026-12-19).
void Status_SayAmmo(void) {
  StrBuf sb;
  if (!Begin(&sb))
    return;
  int shots = Archery_ShotsLeft();
  if (shots == 0)
    Sb_Add(&sb, "No shots left. ");
  else if (shots > 0)
    Sb_Printf(&sb, shots == 1 ? "%d shot left. " : "%d shots left. ", shots);
  AddCount(&sb, link_item_bombs, "bomb", "bombs",
           link_item_bombs == kMaxBombsForLevel[link_bomb_upgrades & 7]);
  Sb_Add(&sb, ", ");
  bool silver = link_item_bow >= 3;
  AddCount(&sb, link_num_arrows, silver ? "silver arrow" : "arrow", silver ? "silver arrows" : "arrows",
           link_num_arrows == kMaxArrowsForLevel[link_arrow_upgrades & 7]);
  if (link_num_keys != 0xff) {
    Sb_Add(&sb, ", ");
    AddCount(&sb, link_num_keys, "key", "keys", false);
  }
  Sb_Add(&sb, ".");
  Speech_Say(s_text, kSpeech_Interrupt);
}
