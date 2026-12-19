// The HUD keys and the countdown: the top-of-screen display, read as the game draws it. See
// docs/SPEECH_RULES.md, "HUD keys", "Countdowns" and "Floor label". Reads game memory only; never writes it.
#pragma once
#include "text_decode.h"

// The HUD keys. Each speaks its part of the display, interrupting, or says it isn't shown.
void Status_SayLife(void);    // the countdown while one runs, life and magic
void Status_SayRupees(void);
void Status_SayItem(void);    // the item on the Y button
void Status_SayAmmo(void);    // bombs, arrows, and keys in dungeons; first, the archery game's shots left

// Called every frame: speaks what appears on its own, the countdowns (the digging game and the
// super bomb) and the dungeon floor label.
void Status_Tick(void);

// Adds health as the life meter draws it, rounded up to a half heart: "3 hearts", "3 and a half
// hearts", "half a heart". units is eighths of a heart, as in link_health_current.
void Status_AddHearts(StrBuf *sb, int units);
