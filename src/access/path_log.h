// A record of how the beacon is followed in real play (LogBeacon in zelda3.ini; docs/PATHFINDING.md, "The beacon log").
// Written to access_beacon.log, for tools/beacon_log.py. Holds positions and buttons, never game text. Off, it costs nothing.
#pragma once
#include <stdbool.h>

void PathLog_Open(bool on);
void PathLog_Close(void);
bool PathLog_IsOn(void);
// One line, with the time and the pathfinder's own frame count in front.
void PathLog(unsigned frame, const char *format, ...);
// The tiles around Link and the sprites near him, for when he is stuck.
void PathLog_Around(unsigned frame);
