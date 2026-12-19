// Shops: the items set out for sale, with the prices drawn under them. Wording and when each line
// is said: docs/SPEECH_RULES.md, "Shops". Reads game memory only; never writes it.
#pragma once

// Called every frame: says what is for sale once per visit, then each item as Link reaches it.
void Shops_Tick(void);
