// The pathfinder: a list of things to go to, and a beacon that leads there in words (docs/PATHFINDING.md). Reads game memory only.
#pragma once
#include "nav_scan.h"

// Called every frame.
void Pathfinder_Tick(void);

// Commands. They are carried out in the next tick, and do nothing while Link can't walk about.
void Pathfinder_Step(int by);      // 1 next thing, -1 previous. The first opens the list, on the closest thing
void Pathfinder_Category(int by);  // 1 next category that has something in it, -1 previous
void Pathfinder_Toggle(void);      // starts the beacon to the thing last said, or stops it
void Pathfinder_Repeat(void);      // says the direction of the beacon again, as it is by now

// The name of the thing from the list that Link is right up against on one side, dx, dy being the way, with its number: "Pot 3".
// False if there is none.
bool Pathfinder_Beside(int dx, int dy, char *s, int cap);


typedef struct PathThing {  // one thing in the list
  NavThing t;
  uint8 cat, num;  // num: its own among those of its kind (numbers.h)
  bool many;       // there is or was more than one of its kind
  bool plural;     // a clump of several
  bool no_way;     // Link can't walk there now
  bool hidden;     // in the dark: not in the list, as the player can't know of it (AccessConfig.dark_list)
  float away;      // squares, straight
  int cost;        // to walk there (Route_Cost)
} PathThing;
// Everything in it now, in no order, for the tests.
const PathThing *Pathfinder_List(int *count);

// What the beacon is doing, for the tests.
typedef struct PathBeacon {
  bool on;
  int arrived, rerouted;  // how many so far
  int dx, dy;             // from Link to where he is to go now, pixels
  int leg, legs;
  const struct Route *route;
} PathBeacon;
extern PathBeacon g_path_beacon;
