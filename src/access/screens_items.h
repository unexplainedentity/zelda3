// The item menu: Start in play (module 0x0E, submodule 1). See docs/UI_SCREENS.md,
// "Pause / item menu", and docs/SPEECH_RULES.md, "Item menu".
// Reads game memory only; never writes it.
#pragma once
#include <stdbool.h>

// Called every frame while the item menu runs; entered is true on its first frame.
// Speaks the menu once it can take input, then each change of item or bottle.
void ItemMenu_Tick(bool entered);

// The describe key in the item menu: the item under the cursor and where it is,
// then equipment, progress and abilities.
void ItemMenu_Describe(void);
