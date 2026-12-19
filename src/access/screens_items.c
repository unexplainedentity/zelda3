// Accessibility mod: the item menu (Start in play). Module 0x0E, submodule 1, which runs
// Hud_Module_Run (src/hud.c) and switches on overworld_map_state.
// What is read and why: docs/UI_SCREENS.md, "Pause / item menu".
// How it is spoken: docs/SPEECH_RULES.md, "Item menu".
//
// This file only READS game memory. It mirrors the few HUD helpers it needs
// (Hud_DoWeHaveThisItem, Hud_GetItemPosition, GetCurrentItemButtonIndex,
// CheckPalaceItemPosession) instead of
// calling them, so nothing here can change game state.
#include <string.h>
#include "screens_items.h"
#include "access.h"
#include "speech.h"
#include "text_decode.h"
#include "../types.h"
#include "../zelda_rtl.h"
#include "../variables.h"
#include "../features.h"

enum {
  kItemCount = 20,     // kHudItemCount with kNewStyleInventory = 0 (src/hud.c)
  kItemsPerRow = 5,    // Hud_EquipItemAbove moves 5 slots (src/hud.c)
  kItemBow = 1,
  kItemBombs = 4,
  kItemBottle = 16,    // kHudItem_BottleOld (src/hud.h)
};

static struct {
  bool announced;            // the menu took input and was spoken
  int button;                // 0 Y, 1 X, 2 L, 3 R (GetCurrentItemButtonIndex)
  int item;                  // item slot on that button, 0..20
  int y_item;                // hud_cur_item, which the bottle box changes even with X, L or R held
  int bottle;                // link_item_bottle_index
  uint8 order[kItemCount];   // hud_inventory_order, to notice reordering (ItemSwitchLR)
} s_menu;

static char s_text[1024];

// ---------------------------------------------------------------------------
// Readers, mirroring src/hud.c

// (&link_item_bow)[slot - 1] is the level owned of item slot 1..20 (docs/RAM_MAP.md section 7).
static int ItemLevel(int item) { return (&link_item_bow)[item - 1]; }

static bool HaveAnyItems(void) {  // Hud_HaveAnyItems
  for (int i = 1; i <= kItemCount; i++)
    if (ItemLevel(i)) return true;
  return false;
}

static bool SwitchLR(void) { return (enhanced_features0 & kFeatures0_SwitchLR) != 0; }

// Which button's item the menu is editing: X, L or R while held with ItemSwitchLR on.
static int CurrentButton(void) {  // GetCurrentItemButtonIndex
  if (!SwitchLR())
    return 0;
  return (joypad1L_last & kJoypadL_X) ? 1 : (joypad1L_last & kJoypadL_L) ? 2 :
         (joypad1L_last & kJoypadL_R) ? 3 : 0;
}

static int ButtonItem(int button) {  // GetCurrentItemButtonPtr
  return button == 0 ? hud_cur_item : button == 1 ? hud_cur_item_x :
         button == 2 ? hud_cur_item_l : hud_cur_item_r;
}

// Zero-based grid position of an item slot, or -1 for none.
static int ItemPosition(int item) {  // Hud_GetItemPosition
  if (item <= 0)
    return -1;
  if (hud_inventory_order[0] != 0) {
    int i = 0;
    while (i < kItemCount - 1 && hud_inventory_order[i] != item) i++;
    return i;
  }
  return item - 1;
}

// Whether Link owns this dungeon's big-chest item, which picks the big key's second picture
// (docs/UI_SCREENS.md, "Equipment box"). Dungeon numbers are cur_palace_index_x2 >> 1.
static bool HaveBigChestItem(void) {  // CheckPalaceItemPosession
  switch (cur_palace_index_x2 >> 1) {
  case 2: return link_item_bow != 0;           // Eastern Palace
  case 3: return link_item_gloves != 0;        // Desert Palace
  case 5: return link_item_hookshot != 0;      // Swamp Palace
  case 6: return link_item_hammer != 0;        // Palace of Darkness
  case 7: return link_item_cane_somaria != 0;  // Misery Mire
  case 8: return link_item_fire_rod != 0;      // Skull Woods
  case 9: return link_armor != 0;              // Ice Palace
  case 10: return link_item_moon_pearl != 0;   // Tower of Hera
  case 11: return link_item_gloves != 1;       // Thieves' Town
  case 12: return link_shield_type == 3;       // Turtle Rock
  case 13: return link_armor == 2;             // Ganon's Tower
  default: return false;
  }
}

// ---------------------------------------------------------------------------
// Wording

// "a", "a and b", "a, b and c".
static void AddList(StrBuf *sb, const char *const *words, int n) {
  for (int i = 0; i < n; i++) {
    if (i) Sb_Add(sb, i == n - 1 ? " and " : ", ");
    Sb_Add(sb, words[i]);
  }
}

static int OwnedBottles(void) {
  int n = 0;
  for (int i = 0; i < 4; i++)
    n += link_bottle_info[i] != 0;
  return n;
}

// A bottle's contents as the menu names them (kHudBottlesItemText); its "Bottle" is "Empty".
static const char *const kBottleContents[9] = {
  "Nothing", "Mushroom", "Empty", "Life Medicine", "Magic Medicine", "Cure-All Medicine",
  "Faerie", "Bee", "Good Bee",
};

// One bottle on its own: "Life Medicine in a bottle", "Empty bottle".
static void AddLoneBottle(StrBuf *sb, int c) {
  if (c == 2)
    Sb_Add(sb, "Empty bottle");
  else
    Sb_Printf(sb, "%s in a bottle", c < 9 ? kBottleContents[c] : "Bottle");
}

// The selected bottle, contents first: "Life Medicine, bottle 2 of 3", or with one bottle
// "Life Medicine in a bottle" and "Empty bottle". Names are the HUD's (kHudBottlesItemText).
static void AddBottle(StrBuf *sb) {
  const char *const *kContents = kBottleContents;
  int sel = link_item_bottle_index, owned = 0, rank = 0;
  for (int i = 0; i < 4; i++) {
    if (link_bottle_info[i]) {
      owned++;
      if (i + 1 == sel) rank = owned;
    }
  }
  int c = sel >= 1 && sel <= 4 ? link_bottle_info[sel - 1] : 0;
  const char *what = c < 9 ? kContents[c] : "Bottle";
  if (owned > 1)
    Sb_Printf(sb, "%s, bottle %d of %d", what, rank, owned);
  else
    AddLoneBottle(sb, c);
}

// An item slot's name as the menu shows it (kHudItemText and its variants in
// Hud_DrawSelectedYButtonItem), plus the count where the item has one.
static void AddItem(StrBuf *sb, int item, int button) {
  // Slot 20: the mirror item gives level 2 ("MAGIC MIRROR"). Level 1 draws no name and is
  // never given (kValueToGiveItemTo, src/misc.c), so every level is said as the mirror.
  static const char *const kNames[kItemCount + 1] = {
    NULL, NULL, NULL, "Hookshot", NULL, NULL, "Fire Rod", "Ice Rod", "Bombos", "Ether", "Quake",
    "Lamp", "Magic Hammer", NULL, "Bug-Catching Net", "Book of Mudora", NULL, "Cane of Somaria",
    "Cane of Byrna", "Magic Cape", "Magic Mirror",
  };
  if (item <= 0 || item > kItemCount) {
    Sb_Add(sb, button ? "Not assigned" : "No items");
    return;
  }
  int level = ItemLevel(item);
  switch (item) {
  case kItemBow: {
    // 1 bow, 2 bow with arrows, 3 silver bow with no arrows, 4 bow with silver arrows.
    static const char *const kBow[5] = {"Bow", "Bow", "Bow and Arrows", "Bow", "Bow and Silver Arrows"};
    Sb_Add(sb, kBow[level <= 4 ? level : 0]);
    int n = link_num_arrows;
    if (n == 0) Sb_Add(sb, ", no arrows");
    else Sb_Printf(sb, n == 1 ? ", %d arrow" : ", %d arrows", n);
    return;
  }
  // The menu names both "BOOMERANG" and shows the level by colour. The red one flies faster
  // and three times as long before turning back (AncillaAdd_Boomerang, src/ancilla.c).
  case 2: Sb_Add(sb, level >= 2 ? "Red Boomerang" : "Blue Boomerang"); return;
  case kItemBombs: Sb_Printf(sb, "Bomb, %d", link_item_bombs); return;  // the menu says "BOMB"
  case 5: Sb_Add(sb, level >= 2 ? "Magic Powder" : "Mushroom"); return;
  case 13: Sb_Add(sb, level >= 2 ? "Flute" : "Shovel"); return;
  case kItemBottle: AddBottle(sb); return;
  }
  Sb_Add(sb, kNames[item] ? kNames[item] : "Item");
}

bool ItemMenu_AddHudItem(StrBuf *sb, int item) {
  if (item <= 0 || item > kItemCount || !ItemLevel(item))
    return false;  // Hud_GetIconForItem draws an empty box
  if (item == kItemBottle) {
    // One bottle's picture, with its contents: Hud_GetIconForItem reads the selected bottle.
    int sel = link_item_bottle_index, c = sel >= 1 && sel <= 4 ? link_bottle_info[sel - 1] : 0;
    if (!c)
      return false;
    AddLoneBottle(sb, c);
    return true;
  }
  AddItem(sb, item, 0);
  return true;
}

static const char *const kButtonNames[4] = {"Y", "X", "L", "R"};

// ", row 1, column 3": where an item is in the 4-by-5 grid, which the flashing circle marks
// (Hud_DrawSelectedYButtonItem). Nothing for no item.
static void AddGridPlace(StrBuf *sb, int item) {
  int pos = ItemPosition(item);
  if (pos >= 0)
    Sb_Printf(sb, ", row %d, column %d", pos / kItemsPerRow + 1, pos % kItemsPerRow + 1);
}

// The item on the button being edited, and its place in the grid (owner, 2026-12-10). With
// ItemSwitchLR on, the button is named first: "X button, Hookshot, row 1, column 3".
static void AddButtonItem(StrBuf *sb, int button, int item) {
  if (SwitchLR())
    Sb_Printf(sb, "%s button, ", kButtonNames[button & 3]);
  AddItem(sb, item, button);
  AddGridPlace(sb, item);
}

// After the item: on the bottle with more than one bottle, how to change bottle.
static void AddItemHint(StrBuf *sb, int button, int item) {
  if (button == 0 && item == kItemBottle && OwnedBottles() > 1 && g_access_config.verbosity >= 1)
    Sb_Add(sb, ". Up and down change bottle");
}

// Equipment box (Hud_DrawEquipmentBox): "Sword 2, Red Shield and Blue Mail. "
// The box has pictures only. Swords are said with the digit drawn on the picture; shields and
// mail with their colour, except the Mirror Shield, named by its receipt message (0x78).
// docs/SPEECH_RULES.md, "Item menu".
static const char *SwordName(int sword) {
  static const char *const kSwords[5] = {"No sword", "Sword 1", "Sword 2", "Sword 3", "Sword 4"};
  return kSwords[sword >= 0 && sword <= 4 ? sword : 0];  // 0xFF is drawn as no sword
}

static const char *ShieldName(int shield) {
  static const char *const kShields[4] = {"no shield", "Blue Shield", "Red Shield", "Mirror Shield"};
  return kShields[shield >= 0 && shield <= 3 ? shield : 0];
}

static const char *MailName(int mail) {
  static const char *const kMails[3] = {"Green Mail", "Blue Mail", "Red Mail"};
  return kMails[mail >= 0 && mail <= 2 ? mail : 0];
}

const char *ItemMenu_ShieldName(int shield) { return ShieldName(shield); }

static void AddEquipment(StrBuf *sb) {
  const char *words[3] = { SwordName(link_sword_type), ShieldName(link_shield_type), MailName(link_armor) };
  AddList(sb, words, 3);
  Sb_Add(sb, ". ");
}

// The items drawn in the ability box (Hud_DrawAbilityBox), if any, left to right as drawn:
// boots, gloves, flippers, Moon Pearl. "Pegasus Shoes and Power Glove. "
static void AddGear(StrBuf *sb) {
  const char *words[4];
  int n = 0;
  if (link_item_boots) words[n++] = "Pegasus Shoes";
  if (link_item_gloves) words[n++] = link_item_gloves == 1 ? "Power Glove" : "Titan's Mitt";
  if (link_item_flippers) words[n++] = "Zora's Flippers";
  if (link_item_moon_pearl) words[n++] = "Moon Pearl";
  if (n) {
    AddList(sb, words, n);
    Sb_Add(sb, ". ");
  }
}

// Progress box (Hud_DrawProgressIcons): pendants until sram_progress_indicator reaches 3, then crystals.
static void AddProgress(StrBuf *sb) {
  if (sram_progress_indicator < 3) {
    // Bits from the dungeon prizes (kDungeonCrystalPendantBit, src/zelda_rtl.c): Eastern Palace 4,
    // Desert Palace 2, Tower of Hera 1. Names: docs/RAM_MAP.md section 5.2.
    const char *words[3];
    int n = 0, p = link_which_pendants;
    if (p & 4) words[n++] = "Courage";
    if (p & 2) words[n++] = "Power";
    if (p & 1) words[n++] = "Wisdom";
    Sb_Add(sb, "Pendants: ");
    if (n) AddList(sb, words, n);
    else Sb_Add(sb, "none");
  } else {
    int n = 0;
    for (int b = 0; b < 7; b++)
      n += link_has_crystals >> b & 1;
    if (n) Sb_Printf(sb, "Crystals: %d of 7", n);
    else Sb_Add(sb, "Crystals: none");
  }
  Sb_Add(sb, ". ");
}

// Lower half of the equipment box: this dungeon's map, compass and big key, or outside
// dungeons the pieces of heart (Hud_DrawEquipmentBox).
static void AddDungeonItemsOrHeartPieces(StrBuf *sb) {
  if (cur_palace_index_x2 == 0xff) {
    Sb_Printf(sb, "Heart pieces: %d of 4. ", link_heart_pieces & 3);
    return;
  }
  int d = cur_palace_index_x2 >> 1;  // dungeon 0 is bit 15
  const char *words[3];
  int n = 0;
  if ((link_dungeon_map << d) & 0x8000) words[n++] = "map";
  if ((link_compass << d) & 0x8000) words[n++] = "compass";
  // The big key is always last, so its second picture's words end the list (owner's
  // wording, 2026-12-10).
  if ((link_bigkey << d) & 0x8000)
    words[n++] = HaveBigChestItem() ? "big key, big chest opened" : "big key";
  Sb_Add(sb, "Dungeon items: ");
  if (n) AddList(sb, words, n);
  else Sb_Add(sb, "none");
  Sb_Add(sb, ". ");
}

// The ability box's words (kHudAbilityText, kHudGlovesText) under the box's heading, "DO" with
// the A button letter: "Do, A button: Lift 1, Read and Talk." (owner, 2026-12-10).
// The loop in Hud_DrawAbilityBox tests bits 0x80, 0x40, 0x20, then 0x08, 0x04, 0x02. With
// gloves, the lift word is drawn whatever bit 0x80 says.
static void AddAbilities(StrBuf *sb) {
  const char *words[6];
  int n = 0, f = link_ability_flags;
  if (link_item_gloves) words[n++] = link_item_gloves == 1 ? "Lift 2" : "Lift 3";
  else if (f & 0x80) words[n++] = "Lift 1";
  if (f & 0x40) words[n++] = "Read";
  if (f & 0x20) words[n++] = "Talk";
  if (f & 0x08) words[n++] = "Pull";
  if (f & 0x04) words[n++] = "Run";
  if (f & 0x02) words[n++] = "Swim";
  if (n) {
    Sb_Add(sb, "Do, A button: ");
    AddList(sb, words, n);
    Sb_Add(sb, ".");
  }
}

// Verbosity 2, when the menu opens: the keys this menu takes (Hud_NormalMenu, Hud_BottleMenu,
// Hud_ChooseNextMode, Hud_ReorderItem in src/hud.c).
static void AddInstructions(StrBuf *sb, bool any, int item) {
  if (!any) {
    Sb_Add(sb, " Start, Select, B, Y or a direction closes it.");
    return;
  }
  // On the bottle Up and Down change bottle; the hint after the item says so when that does anything.
  Sb_Add(sb, item == kItemBottle ? " Left and right choose the item for the Y button."
                                 : " Directions choose the item for the Y button.");
  Sb_Add(sb, " Start closes.");
  if (sram_progress_indicator != 0)
    Sb_Add(sb, " Select opens the save menu.");
  if (SwitchLR())
    Sb_Add(sb, " Hold X, L or R to choose that button's item. Hold Y with a direction to move the item.");
  Sb_Add(sb, " The describe key reads your equipment and progress.");
}

static void TrimAndSay(StrBuf *sb, int flags) {
  while (sb->len > 0 && sb->p[sb->len - 1] == ' ')
    sb->p[--sb->len] = 0;
  if (sb->len)
    Speech_Say(sb->p, flags);
}

// ---------------------------------------------------------------------------
// Tracking

// The button whose item the selected-item box shows: X, L or R while held, in the normal menu
// (state 4) and in the bottle box (states 7 to 12), where Hud_DrawSelectedYButtonItem also
// reads GetCurrentItemButtonIndex. In the normal menu that button's item is the one the arrows
// edit; in the bottle box the arrows still work on Y (Hud_BottleMenu), whatever the box shows.
// The owner chose to follow the box there too (docs/SPEECH_RULES.md, "Decided", 2026-12-10).
static int ButtonForState(int st) {
  return st == 4 || (st >= 7 && st <= 12) ? CurrentButton() : 0;
}

static void Snapshot(int button) {
  s_menu.button = button;
  s_menu.item = ButtonItem(button);
  s_menu.y_item = hud_cur_item;
  s_menu.bottle = link_item_bottle_index;
  memcpy(s_menu.order, hud_inventory_order, kItemCount);
}

void ItemMenu_Tick(bool entered) {
  if (entered)
    s_menu.announced = false;
  int st = overworld_map_state;
  StrBuf sb;
  Sb_Init(&sb, s_text, sizeof(s_text));

  if (!s_menu.announced) {
    // Interactive: the normal menu (4), the bottle menu (10), or with no items, state 3
    // waiting for any button (Hud_ChooseNextMode). Earlier states slide the menu down.
    bool any = HaveAnyItems();
    if (!(st == 4 || st == 10 || (st == 3 && !any)))
      return;
    s_menu.announced = true;
    Snapshot(ButtonForState(st));
    if (!any) {
      Sb_Add(&sb, "No items.");  // just this, without "Items." (owner, 2026-12-10)
    } else {
      Sb_Add(&sb, "Items. ");
      AddButtonItem(&sb, s_menu.button, s_menu.item);
      AddItemHint(&sb, s_menu.button, s_menu.item);
      Sb_Add(&sb, ".");
    }
    if (g_access_config.verbosity >= 2)
      AddInstructions(&sb, any, s_menu.item);
    TrimAndSay(&sb, kSpeech_Interrupt);
    return;
  }
  if (st == 5 || st == 6)
    return;  // closing (Hud_UpdateHud, Hud_CloseMenu): nothing to say

  int button = ButtonForState(st), item = ButtonItem(button);
  if (button != s_menu.button || item != s_menu.item) {
    AddButtonItem(&sb, button, item);
    AddItemHint(&sb, button, item);
  } else if (button != 0 && hud_cur_item != s_menu.y_item) {
    // Left or Right in the bottle box with X, L or R held: the Y item changes and the box closes,
    // but the screen still shows the held button's item, so that is what is said. The new Y
    // item is said when the button is released (owner, 2026-12-10).
    AddButtonItem(&sb, button, item);
  } else if (hud_cur_item == kItemBottle && link_item_bottle_index != s_menu.bottle) {
    AddBottle(&sb);  // Up or Down in the bottle menu (Hud_BottleMenu), whichever button is held
  }
  // Y held with a direction moves the Y item in the grid (Hud_ReorderItem, ItemSwitchLR only),
  // also while L or R is held, so its new place is read from hud_cur_item, not the held button.
  if (hud_cur_item && memcmp(s_menu.order, hud_inventory_order, kItemCount) != 0) {
    int pos = ItemPosition(hud_cur_item);
    if (sb.len) Sb_Add(&sb, ". ");
    Sb_Printf(&sb, "Moved to row %d, column %d", pos / kItemsPerRow + 1, pos % kItemsPerRow + 1);
  }
  Snapshot(button);
  TrimAndSay(&sb, kSpeech_Interrupt);
}

void ItemMenu_Describe(void) {
  StrBuf sb;
  Sb_Init(&sb, s_text, sizeof(s_text));
  Sb_Add(&sb, "Items. ");
  int button = ButtonForState(overworld_map_state), item = ButtonItem(button);
  if (!HaveAnyItems() && button == 0) {
    Sb_Add(&sb, "No items. ");
  } else {
    AddButtonItem(&sb, button, item);
    Sb_Add(&sb, ". ");
  }
  AddEquipment(&sb);
  AddGear(&sb);
  AddProgress(&sb);
  AddDungeonItemsOrHeartPieces(&sb);
  AddAbilities(&sb);
  TrimAndSay(&sb, kSpeech_Interrupt);
}

// ---------------------------------------------------------------------------
// The wish pond's item picker: message 0x8A's [Item] command (RenderText_Draw_ChooseItem,
// src/messaging.c). The box shows one item's picture and no name. Right or Down go to the next
// item Link owns, Left or Up to the previous (RenderText_FindYItem_Next, _Previous), and A, B,
// X or Y throws it. The picker's slots are the 32 bytes from link_item_bow: items 0 to 19 (not
// 15, the bottle item), then gloves, boots, flippers, Moon Pearl, an unused byte, sword, shield,
// mail and the four bottles. Spoken with the item menu's names and "n of m"
// (docs/SPEECH_RULES.md, "Choices"). Reads game memory only.

static bool PickerSlotOwned(int x) {  // as RenderText_FindYItem_Next tests it
  return x >= 0 && x < 32 && x != 15 && (&link_item_bow)[x] != 0;
}

static void AddSlotName(StrBuf *sb, int x) {
  int v = (&link_item_bow)[x];
  if (x < kItemCount) {
    AddItem(sb, x + 1, 0);
    return;
  }
  switch (x) {
  case 20: Sb_Add(sb, v == 1 ? "Power Glove" : "Titan's Mitt"); return;
  case 21: Sb_Add(sb, "Pegasus Shoes"); return;
  case 22: Sb_Add(sb, "Zora's Flippers"); return;
  case 23: Sb_Add(sb, "Moon Pearl"); return;
  case 25: Sb_Add(sb, SwordName(v)); return;
  case 26: Sb_Add(sb, ShieldName(v)); return;
  case 27: Sb_Add(sb, MailName(v)); return;
  }
  if (x >= 28 && x <= 31)
    AddLoneBottle(sb, v);
  else
    Sb_Add(sb, "Item");
}

static struct {
  bool active;
  int slot;
  char chosen[96];   // the item last highlighted, which is the one thrown
} s_picker;

static void SayPickerItem(int flags) {
  int place = 0, count = 0;
  for (int i = 0; i < 32; i++) {
    if (PickerSlotOwned(i)) {
      count++;
      if (i == s_picker.slot) place = count;
    }
  }
  StrBuf sb;
  Sb_Init(&sb, s_text, sizeof(s_text));
  Sb_Add(&sb, s_picker.chosen);
  if (place)
    Sb_Printf(&sb, ", %d of %d", place, count);
  Speech_Say(s_text, flags);
}

void ItemPicker_Tick(bool active) {
  if (!active) {
    s_picker.active = false;
    return;
  }
  int x = choice_in_multiselect_box;
  if (!PickerSlotOwned(x) || (s_picker.active && x == s_picker.slot))
    return;
  bool first = !s_picker.active;
  s_picker.active = true;
  s_picker.slot = x;
  StrBuf nb;
  Sb_Init(&nb, s_picker.chosen, sizeof(s_picker.chosen));
  AddSlotName(&nb, x);
  // The first item follows the question, which is still being read; moves interrupt.
  SayPickerItem(first ? kSpeech_Queue : kSpeech_Interrupt);
}

void ItemPicker_Describe(void) {
  if (s_picker.active)
    SayPickerItem(kSpeech_Queue);
}

const char *ItemPicker_ChosenName(void) { return s_picker.chosen; }

void ItemPicker_ClearChosen(void) { s_picker.chosen[0] = 0; }
