// The item menu: Start in play (module 0x0E, submodule 1). See docs/UI_SCREENS.md,
// "Pause / item menu", and docs/SPEECH_RULES.md, "Item menu".
// Reads game memory only; never writes it.
#pragma once
#include <stdbool.h>
#include "text_decode.h"

// Called every frame while the item menu runs; entered is true on its first frame.
// Speaks the menu once it can take input, then each change of item or bottle.
void ItemMenu_Tick(bool entered);

// The describe key in the item menu: the item under the cursor and where it is,
// then equipment, progress and abilities.
void ItemMenu_Describe(void);

// Names an equipment level as the item menu does: 1 "Blue Shield", 2 "Red Shield", 3 "Mirror Shield".
const char *ItemMenu_ShieldName(int shield);

// Adds the item the HUD's item box shows for an item slot, named and counted as in the item
// menu: "Hookshot", "Bomb, 10". A bottle is named alone, "Life Medicine in a bottle", because
// the box shows one bottle. Returns false, adding nothing, when the box is empty.
bool ItemMenu_AddHudItem(StrBuf *sb, int item);

// The wish pond's item picker, message 0x8A's [Item] command. Called every frame with whether
// the picker is waiting for a choice; speaks the highlighted item and its place on each change.
void ItemPicker_Tick(bool active);
// The describe key while the picker is waiting: the highlighted item again, queued.
void ItemPicker_Describe(void);
// The item last highlighted in the picker, which is the item thrown ("" once cleared).
const char *ItemPicker_ChosenName(void);
void ItemPicker_ClearChosen(void);
