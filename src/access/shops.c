// Accessibility mod: shops. Each shop sets its items out in a row with the price in digits under
// each, and no names; pressing A beside one buys it at once, with no question. So the mod says
// the row once per visit, left to right, and each item as Link comes within reach of A. Decided
// by the owner on 2026-12-19 (docs/SPEECH_RULES.md, "Shops"). What is drawn: docs/UI_SCREENS.md,
// "Shops".
//
// This file only READS game memory. The items are sprites; their prices are the digits the game
// draws under them (kShopKeeper_ItemWithPrice_Dmd and k*PotionItem_Dmd, src/sprite_main.c),
// which match what it takes (ShopItem_HandleCost and the cauldrons' own tests).
#include <ctype.h>
#include "shops.h"
#include "screens_items.h"
#include "speech.h"
#include "text_decode.h"
#include "../types.h"
#include "../variables.h"
#include "../sprite.h"

enum {
  kSprite_BombShop = 0xB5,    // sprite_subtype2: 0 the shopkeeper, 1 and 2 the items, 3 his breath
  kSprite_Shopkeeper = 0xBB,  // 0 the shopkeeper, 1 to 6 people who aren't shops, 7 to 13 the items
  kSprite_PotionShop = 0xE9,  // 0 the shopkeeper, 1 the bag of powder, 2 to 4 the pots
};

typedef struct ShopItem {
  uint8 type, subtype;  // sprite_type, sprite_subtype2
  uint16 price;         // the digits drawn under it, 0 when none are
  const char *name;     // NULL for the shields, which use the item menu's names
  const char *place;    // where it is, for the list, when it isn't in the row; else NULL
} ShopItem;

static const ShopItem kShopItems[] = {
  {kSprite_Shopkeeper, 7, 150, "Red potion"},
  {kSprite_Shopkeeper, 8, 50, NULL},
  {kSprite_Shopkeeper, 9, 500, NULL},
  {kSprite_Shopkeeper, 10, 10, "Heart"},
  {kSprite_Shopkeeper, 11, 30, "10 arrows"},  // the 10 is drawn on the picture
  {kSprite_Shopkeeper, 12, 50, "10 bombs"},   // likewise
  {kSprite_Shopkeeper, 13, 10, "Bee"},
  {kSprite_PotionShop, 2, 60, "Green potion"},
  {kSprite_PotionShop, 3, 160, "Blue potion"},
  {kSprite_PotionShop, 4, 120, "Red potion"},
  // Free, and there from the visit after the witch gets the mushroom until Link takes it. It is
  // nearer the door than the pots, so the list, which goes by order, says where it is. What is
  // in it is left to the message when Link takes it (0x56).
  {kSprite_PotionShop, 1, 0, "Bag", " beside the shopkeeper"},
  {kSprite_BombShop, 1, 0, "Bombs"},          // a pile, with no number and no price
  {kSprite_BombShop, 2, 0, "Red bomb"},       // "Super Bomb" is the shopkeeper's word for it
};

static struct {
  int room;        // the room these belong to, -1 outside rooms
  bool listed;     // the row has been said on this visit
  bool in_box;     // a message or menu was open on the last tick
  int touched;     // the sprite slot of the item last said, -1 = none
} s_shop = { .room = -1, .touched = -1 };

static char s_text[192];

static const ShopItem *FindItem(int k) {
  if (sprite_state[k] != 9)
    return NULL;  // sold, or the slot is empty
  for (int i = 0; i < countof(kShopItems); i++)
    if (kShopItems[i].type == sprite_type[k] && kShopItems[i].subtype == sprite_subtype2[k])
      return &kShopItems[i];
  return NULL;
}

static const char *ItemName(const ShopItem *it) {
  return it->name ? it->name : ItemMenu_ShieldName(it->subtype - 7);
}

// Whether A would buy item k, as Sprite_CheckDamageToLink_same_layer tests it: Link's box
// (Link_SetupHitBox) against the item's (kSpriteHitbox_* at sprite_flags4 & 0x1f, which is 0x0A
// for the shopkeepers' items, 7 for the bombs and 3 for the pots and the bag), edges included. Written out
// here because the shields change sprite_flags4 during the frame (ShopItem_MakeShieldsDeflect),
// so after it the game's own function would test the wrong box. margin widens the reach.
static bool InReach(int k, int margin) {
  static const int8 kReach[3][4] = {  // Link's x and y from the item's: min x, max x, min y, max y
    {-20, 20, -24, 24},  // shopkeepers' items
    {-20, 20, -32, 16},  // bombs
    {-15, 13, -20, 9},   // pots, bag
  };
  const int8 *r = kReach[sprite_type[k] == kSprite_Shopkeeper ? 0 : sprite_type[k] == kSprite_BombShop ? 1 : 2];
  if (link_is_on_lower_level != sprite_floor[k])
    return false;
  int dx = (int16)(link_x_coord - Sprite_GetX(k)), dy = (int16)(link_y_coord - Sprite_GetY(k));
  return dx >= r[0] - margin && dx <= r[1] + margin && dy >= r[2] - margin && dy <= r[3] + margin;
}

// "Red potion, 150 rupees. " or "Bombs, no price shown. "
static void AddItem(StrBuf *sb, const ShopItem *it, bool in_list) {
  Sb_Add(sb, ItemName(it));
  if (in_list && it->place)
    Sb_Add(sb, it->place);
  if (it->price)
    Sb_Printf(sb, ", %d rupees.", it->price);
  else
    Sb_Add(sb, ", no price shown.");
}

// Whether a goes before b in the list: left to right, then whatever isn't in the row.
static bool ComesBefore(int a, int b) {
  bool pa = FindItem(a)->place != NULL, pb = FindItem(b)->place != NULL;
  return pa != pb ? pb : Sprite_GetX(a) < Sprite_GetX(b);
}

// Every item in the row, left to right: "Red potion, 150 rupees. Heart, 10 rupees. 10 bombs, 50
// rupees.", and in the bomb shop "Bombs, no price shown." or "Red bomb, bombs, no prices shown."
// The bag ends the potion shop's: "Bag beside the shopkeeper, no price shown."
static void SayList(void) {
  int slots[16], n = 0;
  bool priced = false;
  for (int k = 0; k < 16; k++) {
    const ShopItem *it = FindItem(k);
    if (!it)
      continue;
    priced |= it->price != 0;
    int i = n++;
    for (; i > 0 && ComesBefore(k, slots[i - 1]); i--)
      slots[i] = slots[i - 1];
    slots[i] = k;
  }
  if (n == 0)
    return;
  StrBuf sb;
  Sb_Init(&sb, s_text, sizeof(s_text));
  if (priced || n == 1) {
    for (int i = 0; i < n; i++) {
      if (i) Sb_Add(&sb, " ");
      AddItem(&sb, FindItem(slots[i]), true);
    }
  } else {
    for (int i = 0; i < n; i++) {
      const char *name = ItemName(FindItem(slots[i]));
      Sb_Printf(&sb, "%c%s, ", i ? tolower(name[0]) : name[0], name + 1);
    }
    Sb_Add(&sb, "no prices shown.");
  }
  Speech_Say(s_text, kSpeech_Queue);  // after the greeting, if it is still being spoken
}

// Whether the row can be said: the shopkeeper has finished his greeting, which he gives by
// himself once Link comes near (Shopkeeper_StandardClerk sets sprite_ai_state), or the shop is
// one where nobody speaks first, the potion shop and the bomb shop.
static bool ReadyToList(void) {
  bool items = false;
  for (int k = 0; k < 16; k++) {
    if (sprite_state[k] != 9)
      continue;
    if (sprite_type[k] == kSprite_Shopkeeper && sprite_subtype2[k] == 0)
      return sprite_ai_state[k] != 0;
    if ((sprite_type[k] == kSprite_PotionShop || sprite_type[k] == kSprite_BombShop) && FindItem(k))
      items = true;
  }
  return items;
}

// The item A would buy now. The sprites run from slot 15 down and the first one to take the
// press opens its message, which stops the rest, so the highest slot in reach is the one.
static int ItemInReach(int margin) {
  for (int k = 15; k >= 0; k--)
    if (FindItem(k) && InReach(k, margin))
      return k;
  return -1;
}

void Shops_Tick(void) {
  if (main_module_index == 0x0E) {  // a message, the item menu and so on, over the room
    s_shop.in_box = true;
    return;
  }
  if (main_module_index != 0x07 || s_shop.room != dungeon_room_index) {
    s_shop.room = main_module_index == 0x07 ? dungeon_room_index : -1;
    s_shop.listed = false;
    s_shop.in_box = false;
    s_shop.touched = -1;
  }
  if (main_module_index != 0x07 || submodule_index != 0)
    return;
  bool after_box = s_shop.in_box;
  s_shop.in_box = false;

  if (!s_shop.listed && ReadyToList()) {
    s_shop.listed = true;
    SayList();
  }

  if (s_shop.touched >= 0 && (!FindItem(s_shop.touched) || !InReach(s_shop.touched, 4)))
    s_shop.touched = -1;  // sold, or Link has stepped away
  int k = ItemInReach(0);
  // With no bottle, a pot answers the touch itself with message 0x4F and puts Link back a step
  // (Sprite_ShowMessageOnContact), so he is never in reach here. Once the message has closed,
  // the pot beside him is the one he touched.
  if (k < 0 && after_box) {
    k = ItemInReach(4);
    if (k >= 0 && (sprite_type[k] != kSprite_PotionShop || sprite_subtype2[k] == 1))
      k = -1;
  }
  if (k < 0 || k == s_shop.touched)
    return;
  s_shop.touched = k;
  StrBuf sb;
  Sb_Init(&sb, s_text, sizeof(s_text));
  AddItem(&sb, FindItem(k), false);
  Speech_Say(s_text, kSpeech_Interrupt);  // A buys it at once, so the name can't wait
}
