// Pickups that the game shows without a message: rupees, bombs, arrows, hearts, magic jars,
// fairies, small keys and boss heart containers. Wording: docs/SPEECH_RULES.md, "Pickups".
// The hooks (Access_OnAbsorb, Access_OnItemReceipt in access.h) only note a pickup; it is
// spoken by Pickups_Tick, outside the game's audio lock. Reads game memory only.
#pragma once

// Speaks the pickups noted since the last call, queued behind other speech, as one line.
void Pickups_Tick(void);
// Each message the game loads (not a choice's pointer redraw), for the wish pond's give-back.
void Pickups_NoteMessage(int id);
