// Says what Link has walked into, with every bump (docs/NAVIGATION_SOUNDS.md, "Touch speech"). Reads game memory only.
#pragma once
#include <stdbool.h>

// Called by bump.c with each bump. held: the direction, 8 up, 4 down, 2 left, 1 right.
void Touch_Bumped(int held);
// Every frame.
void Touch_Tick(void);
// Whether the last thing said was such a name.
bool Touch_SpokeLast(void);
