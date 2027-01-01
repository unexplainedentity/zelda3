// The sounds of torches being lit and going out (docs/PATHFINDING.md, "Torch sounds"). Reads game memory only.
#pragma once
#include <stdbool.h>

// Called every frame, after Pathfinder_Tick, which gives the torches their numbers.
void Torches_Tick(void);
// A torch is sounding, or a message about it is still to come: other news should wait.
bool Torches_Busy(void);

// What has been played so far, for the tests: the last 16, the latest at (count - 1) % 16.
typedef struct TorchesPlayed { int count, cue[16]; } TorchesPlayed;
extern TorchesPlayed g_torches_played;
