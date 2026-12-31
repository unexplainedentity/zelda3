// Gives each thing in the pathfinder's list a number among its kind, which stays its own: "Pot 4" (docs/PATHFINDING.md,
// "Numbers"). Reads game memory only.
#pragma once
#include "nav_scan.h"

// Numbers n things of a place. Those it knows keep theirs; new ones go on from the highest so far, clump by clump from the
// upper left. quarters: which quarters of a room belong together (Route_Quarters), as two houses in one room each count
// from 1. num: the numbers. many: whether there is or was more than one of that kind, so that it needs a number at all.
// Ways off an area's edge have no cue, their side as key, and in x0 and x1 how far they reach along it.
void Numbers_Give(int place, int quarters, const NavThing *t, int n, uint8 *num, bool *many);
// The number of one thing, 0 if it has none yet or needs none.
int Numbers_Of(int place, int quarters, const NavThing *t);
// Things of these kinds have one number for all that stand together.
bool Numbers_ByClump(int cue);
void Numbers_Forget(void);
