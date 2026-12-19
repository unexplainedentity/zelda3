// The Dark World digging game: what each dig turned up and on which side, and digs that fail.
// Wording and when each line is said: docs/SPEECH_RULES.md, "Digging game". Its countdown is in
// status.c. Reads game memory only; never writes it.
#pragma once

// Called every frame: "Red rupee, right.", "Already dug." or "Can't dig here."
void Digging_Tick(void);
