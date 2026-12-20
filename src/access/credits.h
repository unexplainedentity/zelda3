// The ending: the scene captions, the scrolling credits, "Quest History" and "The End". Wording
// and when each line is said: docs/SPEECH_RULES.md, "The ending". Reads game memory only; never
// writes it.
#pragma once
#include <stdbool.h>

// Called every frame: says a caption as its scene fades in, each line of the credits as it
// scrolls into view, and "The End."
void Credits_Tick(void);

// The describe key: every line on screen, top to bottom. False when the ending isn't running or
// has no text on screen.
bool Credits_Describe(void);
