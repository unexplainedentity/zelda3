// The sound of walking into something solid (docs/NAVIGATION_SOUNDS.md, "Bumps"). Reads game memory only.
#pragma once
#include <stdbool.h>

// Called every frame.
void Bump_Tick(void);
// The arrival sound has just told him that he is up against something: no bump until he moves or lets go.
void Bump_Rest(void);

// The bumps so far, for the tests.
typedef struct BumpPlayed {
  int count, first;  // first: without the repeats while he goes on pushing
  int held;          // the direction of the last, as the game has it: 8 up, 4 down, 2 left, 1 right
} BumpPlayed;
extern BumpPlayed g_bump_played;
