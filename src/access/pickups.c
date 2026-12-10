// Accessibility mod: pickups the game shows without a message. Decided by the owner on
// 2026-12-10 (docs/SPEECH_RULES.md, "Pickups"): each gets a short string, from what a sighted
// player sees on the item's picture. Totals stay on the top-of-screen display.
//
// Three hooks in game code call in here (docs/UPSTREAM_PATCHES.md):
//   Access_OnAbsorb      top of Sprite_HandleAbsorptionByPlayer (src/sprite.c): Link touched a
//                        rupee, heart, bomb, arrows, magic jar, fairy or key lying in the world.
//   Access_OnItemReceipt where Ancilla22_ItemReceipt (src/ancilla.c) would show the item's
//                        message: chests, boss heart containers and the like.
//   Access_OnRupeeTile   top of Dungeon_DeleteRupeeTile (src/dungeon.c): Link walked over a
//                        rupee set in a rupee floor, which adds 5 rupees (src/player.c, the two
//                        tiledetect_misc_tiles & 0x2200 blocks). These are floor tiles, not
//                        sprites, so the absorption hook never sees them.
// Both only note the pickup in a small fixed list; Pickups_Tick speaks it. This file only
// reads game memory.
#include <stdio.h>
#include "pickups.h"
#include "screens_items.h"
#include "access.h"
#include "speech.h"
#include "text_decode.h"
#include "write_guard.h"
#include "../types.h"
#include "../variables.h"

enum {
  kPickup_None,
  kPickup_Heart,
  kPickup_GreenRupee,
  kPickup_BlueRupee,
  kPickup_RedRupee,
  kPickup_Rupees,          // amount: 20, 50, 100 or 300 (the number is on the picture)
  kPickup_Bombs,           // amount
  kPickup_Arrows,          // amount
  kPickup_SmallMagic,
  kPickup_LargeMagic,
  kPickup_Faerie,
  kPickup_SmallKey,
  kPickup_HeartContainer,
  kPickup_Shield,          // amount: the shield's level, 1 Blue Shield or 2 Red Shield
  kPickup_PondItem,        // the item the wish pond handed back unchanged: s_pond_item
};

enum { kMaxPending = 8 };
static struct { uint8 kind; uint16 amount; } s_pending[kMaxPending];
static int s_num_pending;
static char s_say[256];
static char s_pond_item[96];
static int s_last_message = -1;   // the id of the last message the game loaded

static void Note(int kind, int amount) {
  if (kind != kPickup_None && s_num_pending < kMaxPending) {
    s_pending[s_num_pending].kind = (uint8)kind;
    s_pending[s_num_pending].amount = (uint16)amount;
    s_num_pending++;
  }
}

// Sprites 0xD8 to 0xE6, as Sprite_HandleAbsorptionByPlayer (src/sprite.c) handles them. Amounts:
// kBombsAbsorption {1, 4, 8} (src/sprite.c:508); arrows 5, or sprite_head_dir when it is set,
// and 10. The big key (0xE5) is received with a message, so it isn't noted here. The shield
// (0xE6) is the one a Pikit stole, dropped when it dies (kPikitDropItems, src/sprite.c:438);
// sprite_subtype is its level, which picking it up gives back (owner, 2026-12-11).
static void OnAbsorb(int k) {
  switch (sprite_type[k]) {
  case 0xD8: Note(kPickup_Heart, 0); break;
  case 0xD9: Note(kPickup_GreenRupee, 0); break;
  case 0xDA: Note(kPickup_BlueRupee, 0); break;
  case 0xDB: Note(kPickup_RedRupee, 0); break;
  case 0xDC: Note(kPickup_Bombs, 1); break;
  case 0xDD: Note(kPickup_Bombs, 4); break;
  case 0xDE: Note(kPickup_Bombs, 8); break;
  case 0xDF: Note(kPickup_SmallMagic, 0); break;
  case 0xE0: Note(kPickup_LargeMagic, 0); break;
  case 0xE1: Note(kPickup_Arrows, sprite_head_dir[k] ? sprite_head_dir[k] : 5); break;
  case 0xE2: Note(kPickup_Arrows, 10); break;
  case 0xE3: Note(kPickup_Faerie, 0); break;   // walked into; one caught in the net has message 0xC9
  case 0xE4: Note(kPickup_SmallKey, 0); break;
  case 0xE6: Note(kPickup_Shield, sprite_subtype[k]); break;
  }
}

// Items received with no message (docs/TEXT_SYSTEM.md, "Items received without a message").
// Called where Ancilla22_ItemReceipt decides on the message, so a shop purchase, which
// ShopKeeper_RapidTerminateReceiveItem ends before that point, never reaches it. Mirrors the
// two facts the game uses there: in rooms 0xFF, 0x10F, 0x110, 0x112 and 0x11F no message is
// shown, and of these items only 0x28 and 0x31 have one elsewhere (kReceiveItemMsgs: 0x6A).
// Amounts: src/misc.c (bombs), Ancilla_AddRupees (src/ancilla.c), kValueToGiveItemTo (arrows).
static bool SilentRoom(void) {
  if (!player_is_indoors)
    return false;
  int room = dungeon_room_index;
  return room == 0xFF || room == 0x10F || room == 0x110 || room == 0x112 || room == 0x11F;
}

// The wish pond (Sprite_WishPond3, src/sprite_main.c) gives an item back without Link holding it
// up (step 2). An upgrade is named by the fairy's message after it (0x8F to 0x93). An item handed
// back unchanged follows message 0x14D, or 0x8E if the player said no, and neither names it, so
// the item chosen in the pond's picker is said instead (owner, 2026-12-11). Its receipt id can be
// one of the pickups below (thrown bombs come back as 0x27), but that receipt gives nothing: the
// game only restores what was thrown (src/misc.c, the item_receipt_method != 2 test).
static void OnItemReceipt(int item, int step) {
  if (step == 2 && item != 0x3E && (s_last_message == 0x14D || s_last_message == 0x8E)) {
    const char *name = ItemPicker_ChosenName();
    if (name[0]) {
      snprintf(s_pond_item, sizeof(s_pond_item), "%s", name);
      Note(kPickup_PondItem, 0);
    }
    ItemPicker_ClearChosen();
    s_last_message = -1;
    return;
  }
  switch (item) {
  case 0x24: Note(kPickup_SmallKey, 0); break;
  case 0x27: Note(kPickup_Bombs, 1); break;
  case 0x28: if (SilentRoom()) Note(kPickup_Bombs, 3); break;    // else message 0x6A
  case 0x31: if (SilentRoom()) Note(kPickup_Bombs, 10); break;   // else message 0x6A
  case 0x34: Note(kPickup_GreenRupee, 0); break;
  case 0x35: Note(kPickup_BlueRupee, 0); break;
  case 0x36: Note(kPickup_RedRupee, 0); break;
  case 0x3E: Note(kPickup_HeartContainer, 0); break;   // left by a boss, not held up
  case 0x40: Note(kPickup_Rupees, 100); break;
  case 0x41: Note(kPickup_Rupees, 50); break;
  case 0x42: Note(kPickup_Heart, 0); break;
  case 0x43: Note(kPickup_Arrows, 1); break;
  case 0x44: Note(kPickup_Arrows, 10); break;
  case 0x45: Note(kPickup_SmallMagic, 0); break;
  case 0x46: Note(kPickup_Rupees, 300); break;
  case 0x47: Note(kPickup_Rupees, 20); break;
  }
}

static void AddPickup(StrBuf *sb, int kind, int amount) {
  switch (kind) {
  case kPickup_Heart: Sb_Add(sb, "Heart"); break;
  case kPickup_GreenRupee: Sb_Add(sb, "Green rupee"); break;
  case kPickup_BlueRupee: Sb_Add(sb, "Blue rupee"); break;
  case kPickup_RedRupee: Sb_Add(sb, "Red rupee"); break;
  case kPickup_Rupees: Sb_Printf(sb, "%d rupees", amount); break;
  case kPickup_Bombs: Sb_Printf(sb, amount == 1 ? "%d bomb" : "%d bombs", amount); break;
  case kPickup_Arrows: Sb_Printf(sb, amount == 1 ? "%d arrow" : "%d arrows", amount); break;
  case kPickup_SmallMagic: Sb_Add(sb, "Small magic jar"); break;
  case kPickup_LargeMagic: Sb_Add(sb, "Large magic jar"); break;
  case kPickup_Faerie: Sb_Add(sb, "Faerie"); break;   // the game's spelling
  case kPickup_SmallKey: Sb_Add(sb, "Small key"); break;
  case kPickup_HeartContainer: Sb_Add(sb, "Heart Container"); break;   // as in message 0x159
  case kPickup_Shield: Sb_Add(sb, ItemMenu_ShieldName(amount)); break;   // the item menu's names
  case kPickup_PondItem: Sb_Add(sb, s_pond_item); break;
  }
}

void Pickups_Tick(void) {
  if (!s_num_pending)
    return;
  StrBuf sb;
  Sb_Init(&sb, s_say, sizeof(s_say));
  for (int i = 0; i < s_num_pending; i++) {
    if (i) Sb_Add(&sb, ", ");
    AddPickup(&sb, s_pending[i].kind, s_pending[i].amount);
  }
  s_num_pending = 0;
  Speech_Say(s_say, kSpeech_Queue);   // status messages queue (docs/SPEECH_RULES.md)
}

void Access_OnAbsorb(int k) {
  if (!g_access_config.enabled)
    return;
  WriteGuard_Begin();
  OnAbsorb(k);
  WriteGuard_End("Access_OnAbsorb");
}

// A rupee floor's rupees are drawn blue (pictures of room 0x6A, 2026-12-11) and are worth 5.
void Access_OnRupeeTile(void) {
  if (!g_access_config.enabled)
    return;
  WriteGuard_Begin();
  Note(kPickup_BlueRupee, 0);
  WriteGuard_End("Access_OnRupeeTile");
}

void Pickups_NoteMessage(int id) { s_last_message = id; }

void Access_OnItemReceipt(int item, int step) {
  if (!g_access_config.enabled)
    return;
  WriteGuard_Begin();
  OnItemReceipt(item, step);
  WriteGuard_End("Access_OnItemReceipt");
}
