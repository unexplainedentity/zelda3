// Finds the way from Link to a place in the area or room he is in (docs/PATHFINDING.md). Reads game memory only.
#pragma once
#include "nav_scan.h"

// Looks for the ways from where Link stands to everywhere he could walk to now. Takes a few milliseconds, so call it
// when something is asked, not every frame. The functions below use its result. facing: the way he walks, 0 up, 1 down,
// 2 left, 3 right: of two ways as good, the one that goes on like that is taken; -1 for none.
void Route_Search(int facing);

enum { kRoute_NoWay = 0x7fff };
// How far it is to walk to a thing, in half squares and a little more for each turn; kRoute_NoWay if there is no way.
int Route_Cost(const NavThing *t);

// The way there, as the corners to walk to one after another, by Link's middle in the world. The last is where
// he stops: on the thing, or beside it if he can't stand on it.
typedef struct RoutePoint {
  uint16 x, y;
  bool jump;  // the way to this one is a jump off a ledge
} RoutePoint;
enum { kRouteMax = 96 };
typedef struct Route {  // named, for pathfinder.h
  int count;
  RoutePoint at[kRouteMax];
} Route;
bool Route_To(const NavThing *t, Route *out);

// Whether the straight walk between two points of a route is still open: a door may have shut.
bool Route_LegOpen(RoutePoint a, RoutePoint b);

// Whether Link could stand with his middle at this place, which needn't be on the grid of tiles.
bool Route_Fits(int x, int y);
// Whether something happens to him if he walks on from there for three squares, dx, dy being the way, each -1 to 1: a pit,
// spikes, a jump off a ledge, water he can't swim in, a warp tile, or the edge of the area. False if a wall stops him first.
bool Route_Risky(int x, int y, int dx, int dy);
// Whether a part of him would be over a pit there, which pulls him in.
bool Route_OverPit(int x, int y);
// What has to be cut, lifted, smashed or hammered down before he can: "Bush", "Rock", "Pot", "Peg"; NULL if nothing.
const char *Route_ToClear(int x, int y);

// Where Link can walk off the area's edge, as things with no cue, each at the point nearest to walk to; key is 1 north,
// 2 south, 3 west, 4 east. Uses the last Route_Search.
int Route_Edges(NavThing *out, int max);
// Every stretch of the edge he could ever leave by, from anywhere in the area, with all he may come to carry, x0 and x1 being its
// ends along that side: the same wherever he is, for numbering the ways out. Needs no search. Strips along the edge that
// nothing leads to are left out.
int Route_AllEdges(NavThing *out, int max);

// Several houses or caves may share one room, each in its own quarters. Which of the four are part of the one he is in,
// one bit each: 1 upper left, 2 upper right, 4 lower left, 8 lower right. All of them outdoors and in dungeons, whose rooms
// are one place. Uses the last Route_Search.
int Route_Quarters(void);
