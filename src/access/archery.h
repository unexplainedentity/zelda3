// The Dark World archery game: what each shot did, and the shots left. Wording and when each line
// is said: docs/SPEECH_RULES.md, "Archery game". Reads game memory only; never writes it.
#pragma once

// Called every frame: says what each arrow hit, "4 rupees.", "Missed, hand.", "Missed, curtain."
// and so on.
void Archery_Tick(void);

// The shots left, as drawn over the man (0 to 5), or -1 when they aren't drawn.
int Archery_ShotsLeft(void);
