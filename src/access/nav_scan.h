// What is around Link: on screen, and in the whole area or room (docs/NAVIGATION_DATA.md). Reads game memory only.
#pragma once
#include "../types.h"
#include "cue_bank.h"

// Kinds of things for the pathfinder that have no sound, beside those of cue_bank.h.
enum { kThing_Warp = kCue_Count, kThing_Peg };

typedef struct NavThing {
  uint8 cue;    // kCue_* (cue_bank.h) or kThing_*
  uint8 key;    // tells apart things of one kind: a sprite's slot + 1, or a chest's or torch's own tile
  uint16 x, y;  // the middle of it, or for a pit, water, a ledge or a row, its nearest point; world pixels
  uint8 half_w, half_h;  // half its size there
  bool moves;    // a sprite: its key alone says which it is, wherever it has got to
  uint8 tiles;   // how many tiles of 8 pixels it is made of, up to 255; 0 for sprites and doors outdoors
  uint8 floor;   // of a room with two floor levels: 0 upper, 1 lower
  uint16 x0, y0, x1, y1;  // the outermost tiles of it, for things made of tiles; all 0 for the rest
  uint16 id;     // a sprite's place in the area's own list, which it keeps when Link comes back; kNavNoId if it has none
} NavThing;

enum { kNavNoId = 0xffff };

enum { kNavMax = 64 };

// Link is up and about, with the screen drawn: not in a menu, a message or a room change.
bool Nav_Walking(void);

// Link's own middle, as things are measured from it.
uint16 NavScan_LinkX(void);
uint16 NavScan_LinkY(void);

// How far Link is from its nearest edge, in squares of 16 pixels; 0 when they touch.
float NavScan_Distance(const NavThing *t);

// Whether a place in the world is on screen and, in a dark room, lit by the lamp.
bool NavScan_CanSee(int x, int y);
// In a room that is dark unless a torch is lit there; and in one with no light at all but the lamp's. Four rooms that the game
// counts among the dark ones have a light that never goes out, and Ganon's has one beside its torches: not those.
bool NavScan_DarkRoom(void);
bool NavScan_InTheDark(void);
// Whether a thing is in sight: on screen and, in the dark, at least half of it in the lamp's light, unless it shines by itself.
bool NavScan_InSight(const NavThing *t);
// Whether it can be seen in the dark without any light, as crystal switches can.
bool NavScan_Shines(const NavThing *t);

// Fills out with everything in view of the kinds in cue_bank.h, enemies among them, and returns how many there are. In a dark room with
// no torch lit, only what the lamp lights is in view, and the few sprites that are drawn bright anyway (the owner,
// 2026-12-30). Call it only
// while Link is walking about: during a room change the game's tables are half built.
int NavScan(NavThing out[kNavMax]);

// The area or room Link is in. Its things: doors, stairs that lead out, chests, pots, signs, torches,
// switches and rupees in the floor, on both floor levels, on screen or not, lit or not. No sprites: those are
// for NavScan_PlaceSprites.
typedef struct NavPlace {
  int id;       // the area's number, or 0x100 + the room's
  uint16 x, y;  // its corner in the world
  int size;     // 512 or 1024 pixels each way
} NavPlace;
enum { kNavPlaces = 0x100 + 0x140 };
NavPlace NavScan_Place(void);
int NavScan_WholePlace(NavThing *out, int max);  // pots, pegs and warp tiles one by one
// The bushes and rocks of an area, square by square: a large rock is four.
int NavScan_ToClear(NavThing *out, int max);
bool NavScan_LargeRock(const NavThing *t);
// For numbering. Where a door is whatever state it is in, and whether it was hidden at first, behind a wall to bomb, a rock
// or a bush: true if so.
bool NavScan_DoorPlace(const NavThing *t, int *x, int *y);
// What was here and is gone for good: chests opened before, and rocks moved off stairs.
int NavScan_GoneForGood(NavThing *out, int max);
// The people and things in the area or room that are sprites, on screen or not, lit or not; no enemies. Outdoors those
// far from the screen don't exist yet: each is where the game will put it, with a key of 0. What is hidden is left out.
int NavScan_PlaceSprites(NavThing *out, int max);
// Whether two sprites are the same one, wherever it has got to.
bool NavScan_SameSprite(const NavThing *a, const NavThing *b);
// Takes the place a sprite has now. False if it is gone.
bool NavScan_Follow(NavThing *t);
// Whether a thing made of tiles is still what it was: a pot may have been lifted, a chest opened.
bool NavScan_StillThere(const NavThing *t);

// Sprites near the screen that stop Link: people, goods in a shop, crystal switches, statues, furniture that
// moves, and whirlpools, which carry him off. Only where they are and how large counts.
int NavScan_InTheWay(NavThing *out, int max);
// The openings Link leaves the area by when he walks in, whatever is drawn there, each as a door.
int NavScan_Openings(NavThing *out, int max);

// The attribute of a tile (docs/NAVIGATION_DATA.md, section 2.1). floor counts only indoors.
uint8 NavScan_Tile(int x, int y, int floor);
