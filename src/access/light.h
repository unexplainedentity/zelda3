// The lamp's light in sound, in dark rooms (docs/PATHFINDING.md, "The light in sound"). Reads game memory only.
#pragma once

// Called every frame, after Torches_Tick.
void Light_Tick(void);

// What has been played so far, for the tests: the last 32, the latest at (count - 1) % 32.
typedef struct LightPlayed { int count; struct { int cue; float side, pitch, loudness; } at[32]; } LightPlayed;
extern LightPlayed g_light_played;
