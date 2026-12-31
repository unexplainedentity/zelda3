// Accessibility mod: the route finder. What each tile does to Link: docs/NAVIGATION_DATA.md, sections 2 and 3. How
// far his jumps and the stairs carry him was measured in the 13 chapter replays (docs/PATHFINDING.md).
//
// The place is a grid of tiles, 8 pixels each. Link's body is two tiles each way, so where he can be is
// where a square of four tiles is free. Every step costs, and so does every turn, so that the way found has few
// corners: the player follows it one straight walk at a time. This is Dijkstra's search, with one state for
// each place, floor level and direction walked in.
//
// This file only READS game memory.
#include <stdlib.h>
#include <string.h>
#include "route.h"
#include "cue_bank.h"
#include "../variables.h"
#include "../overworld.h"

enum {
  kTiles = 128, kStates = kTiles * kTiles * 4,
  // Costs. A step is one tile, half a square.
  kStep = 2, kTurn = 8, kClear = 24, kHurts = 30, kInTheWay = 40, kJump = 24, kEdge = 8,
  kBuckets = 128, kInf = 0xffff,
  // What a tile is to him
  kFree = 0, kBlocked = 255,
};
enum { kUp, kDown, kLeft, kRight };
static const int8 kDx[4] = {0, 0, -1, 1}, kDy[4] = {-1, 1, 0, 0};

static NavPlace s_place;
static int s_n;                             // tiles each way
static int s_floors;                        // 2 in rooms, 1 outdoors
static uint8 s_tile[2][kTiles][kTiles];     // the attribute; rooms use a quarter of it
static uint8 s_ends[2][kTiles][kTiles];     // not 0: walking there takes him out of the area, so the way can only end there
static uint8 s_body[2][kTiles][kTiles];     // what it costs to be there, by the upper left tile; kBlocked if he can't
static uint16 s_cost[kStates], s_from[kStates];
static uint16 s_next[kStates], s_prev[kStates], s_bucket[kBuckets];  // the queue: lists of states by cost
static uint8 s_queued[kStates];
static int s_leave;                         // up to this cost he may still walk out of a place in s_ends

static int State(int f, int x, int y, int d) { return ((f * s_n + y) * s_n + x) * 4 + d; }

// ---------------------------------------------------------------------------
// The ground

static bool IsLedge(uint8 a) { return a >= 0x28 && a <= 0x2F; }
static bool IsWater(uint8 a) { return a == 0x08 || a == 0x0B && !player_is_indoors; }
static bool IsRoomStairs(uint8 a) { return player_is_indoors && (a >= 0x1D && a <= 0x1F || a >= 0x3D && a <= 0x3F); }

// all: with everything he could ever carry.
static uint8 CostWith(uint8 a, bool all) {
  if (IsWater(a)) return all || link_item_flippers ? kFree : kBlocked;
  if (IsLedge(a) || a >= 0x10 && a <= 0x13 || a >= 0x18 && a <= 0x1B) return kBlocked;  // ledges are jumped, not walked
  switch (a) {
  case 0x01: case 0x02: case 0x03: case 0x26: case 0x27: case 0x43: case 0x46: case 0x54: case 0x63: case 0x67:
  case 0x20: case 0x44:             // a pit, spikes that stop him too
  case 0x4B:                        // a warp tile would take him away
    return kBlocked;
  case 0x50: case 0x51: return kClear;  // a bush: cut or lifted
  case 0x52: case 0x55: return all || link_item_gloves >= 1 ? kClear : kBlocked;
  case 0x53: case 0x56: return all || link_item_gloves >= 2 ? kClear : kBlocked;
  case 0x57: return all || link_item_boots ? kClear : kBlocked;
  case 0x0D: return kHurts;
  }
  if (!player_is_indoors)
    return a == 0x42 || a >= 0x4C && a <= 0x4F ? kBlocked : kFree;
  if (a == 0x1C) return kBlocked;  // no floor on this level: the other one shows through, or there is none
  if (a == 0x04 || a == 0x0B || a >= 0x58 && a <= 0x5D || a >= 0x6C && a <= 0x6F || a >= 0xB0 && a <= 0xBD || a >= 0xC0 && a <= 0xCF || a >= 0xF0)
    return kBlocked;
  if (a >= 0x70 && a <= 0x7F) {
    int what = dung_replacement_tile_state[a & 15] & 0xf0f0;
    return what == 0x1010 ? kClear : what == 0x4040 && link_item_hammer ? kClear : kBlocked;  // a pot, a peg, a block
  }
  return kFree;
}

static uint8 TileCost(uint8 a) { return CostWith(a, false); }

// How many more things than one he would have to clear away to be here: between two pots or bushes, both.
static int MoreToClear(int f, int x, int y) {
  uint8 first = 0;
  int more = 0;
  for (int k = 0; k < 4; k++) {
    uint8 a = s_tile[f][y + (k >> 1)][x + (k & 1)];
    if (TileCost(a) != kClear) continue;
    if (!player_is_indoors) return (x & 1) + (y & 1);  // outdoors they stand on a grid of two tiles
    if (first && a != first) more = 1;                 // indoors each has its own attribute
    first = a;
  }
  return more;
}

static void ReadGround(void) {
  s_place = NavScan_Place();
  s_n = s_place.size / 8;
  s_floors = player_is_indoors ? 2 : 1;
  static uint8 cost[2][kTiles][kTiles];
  for (int f = 0; f < s_floors; f++)
    for (int y = 0; y < s_n; y++)
      for (int x = 0; x < s_n; x++) {
        int wx = s_place.x + x * 8 + 4, wy = s_place.y + y * 8 + 4;
        uint8 a = s_tile[f][y][x] = NavScan_Tile(wx, wy, f);
        cost[f][y][x] = TileCost(a);
      }
  // In these rooms the game tests both levels at once, whichever Link is on (NAVIGATION_DATA.md, section 3).
  if (player_is_indoors && dung_hdr_collision >= 1 && dung_hdr_collision <= 3)
    for (int y = 0; y < s_n; y++)
      for (int x = 0; x < s_n; x++) {
        if (s_tile[0][y][x] == 0x1C) cost[0][y][x] = kFree;
        if (dung_hdr_collision == 1 && cost[1][y][x] == kBlocked && s_tile[1][y][x] != 0x1C) cost[0][y][x] = kBlocked;
      }
  for (int f = 0; f < s_floors; f++)
    for (int y = 0; y < s_n; y++)
      for (int x = 0; x < s_n; x++) {
        if (x == s_n - 1 || y == s_n - 1) { s_body[f][y][x] = kBlocked; continue; }
        uint8 m = IntMax(IntMax(cost[f][y][x], cost[f][y][x + 1]), IntMax(cost[f][y + 1][x], cost[f][y + 1][x + 1]));
        s_body[f][y][x] = m >= kClear && m != kBlocked ? m + 24 * MoreToClear(f, x, y) : m;
      }
  // A tile's room between him and a pit or spikes, where there is any: half over a pit, he is pulled in.
  for (int f = 0; f < s_floors; f++)
    for (int y = 1; y < s_n - 2; y++)
      for (int x = 1; x < s_n - 2; x++) {
        if (s_body[f][y][x] >= kEdge) continue;
        bool near = false;
        for (int k = 0; k < 16 && !near; k++) { uint8 a = s_tile[f][y - 1 + (k >> 2)][x - 1 + (k & 3)]; near = a == 0x20 || a == 0x44; }
        if (near) s_body[f][y][x] += kEdge;
      }
  // People and the like stand in the way: round them if there is room.
  static NavThing found[160];
  int n = NavScan_InTheWay(found, 16);
  for (int i = 0; i < n; i++) {
    int f = player_is_indoors && found[i].floor, px = (int16)(found[i].x - s_place.x), py = (int16)(found[i].y - s_place.y);
    for (int y = IntMax(((py - found[i].half_h) >> 3) - 2, 0); y <= IntMin((py + found[i].half_h) >> 3, s_n - 2); y++)
      for (int x = IntMax(((px - found[i].half_w) >> 3) - 2, 0); x <= IntMin((px + found[i].half_w) >> 3, s_n - 2); x++)
        if (abs(x * 8 + 8 - px) < found[i].half_w + 8 && abs(y * 8 + 8 - py) < found[i].half_h + 8 && s_body[f][y][x] < kInTheWay) s_body[f][y][x] = kInTheWay;
  }
  // Doors outdoors, by the place the game tests (Overworld_UseEntrance), and stairs to another room.
  memset(s_ends, 0, sizeof(s_ends));
  n = NavScan_Openings(found, countof(found));
  for (int i = 0; i < n; i++) {
    int px = (int16)(found[i].x - s_place.x), py = (int16)(found[i].y - s_place.y);
    for (int y = IntMax((py >> 3) - 3, 0); y * 8 <= py - 8 && y < s_n; y++)
      for (int x = IntMax((px >> 3) - 2, 0); x * 8 + 8 < px + 12 && x < s_n; x++) if (x * 8 + 8 > px - 12) s_ends[0][y][x] = 1;
  }
  // The strip along an area's edge, where the game scrolls to the next one (OverworldHandleTransitions).
  for (int i = 0; !player_is_indoors && i < s_n; i++)
    s_ends[0][0][i] = s_ends[0][1][i] = s_ends[0][s_n - 2][i] = s_ends[0][i][0] = s_ends[0][i][s_n - 3] = s_ends[0][i][s_n - 2] = 1;
  for (int f = 0; player_is_indoors && f < 2; f++)
    for (int y = 0; y < s_n; y++) for (int x = 0; x < s_n; x++) if (s_tile[f][y][x] >= 0x30 && s_tile[f][y][x] <= 0x37) s_ends[f][y][x] = 1;
}

bool Route_OverPit(int x, int y) {
  int f = player_is_indoors && link_is_on_lower_level;
  for (int k = 0; k < 4; k++) if (NavScan_Tile(x - 8 + (k & 1) * 15, y - 8 + (k >> 1) * 15, f) == 0x20) return true;
  return false;
}

bool Route_Risky(int x, int y, int dx, int dy) {
  int f = player_is_indoors && link_is_on_lower_level;
  NavPlace p = NavScan_Place();
  for (int i = 1; i <= 6; i++) {
    bool stops = false;
    for (int k = 0; k < 2; k++) {  // both corners of the side he walks towards
      int tx = x + dx * 8 * i + (dx ? dx > 0 ? 7 : -8 : k ? 7 : -8), ty = y + dy * 8 * i + (dy ? dy > 0 ? 7 : -8 : k ? 7 : -8);
      if (!player_is_indoors && ((uint16)(tx - p.x) >= p.size || (uint16)(ty - p.y) >= p.size)) return true;
      uint8 a = NavScan_Tile(tx, ty, f);
      if (a == 0x20 || a == 0x44 || a == 0x0D || a == 0x4B || IsLedge(a) || IsWater(a) && !link_item_flippers) return true;
      stops |= TileCost(a) == kBlocked;
    }
    if (stops) return false;
  }
  return false;
}

const char *Route_ToClear(int x, int y) {
  int f = player_is_indoors && link_is_on_lower_level;
  for (int ty = (y - 8) & ~7; ty <= y + 7; ty += 8)
    for (int tx = (x - 8) & ~7; tx <= x + 7; tx += 8) {
      uint8 a = NavScan_Tile(tx + 4, ty + 4, f);
      if (TileCost(a) != kClear) continue;
      if (a >= 0x70) return (dung_replacement_tile_state[a & 15] & 0xf0f0) == 0x4040 ? "Peg" : "Pot";
      return a <= 0x51 ? "Bush" : "Rock";
    }
  return NULL;
}

bool Route_Fits(int x, int y) {
  int f = player_is_indoors && link_is_on_lower_level;
  for (int ty = (y - 8) & ~7; ty <= y + 7; ty += 8)
    for (int tx = (x - 8) & ~7; tx <= x + 7; tx += 8)
      if (TileCost(NavScan_Tile(tx + 4, ty + 4, f)) == kBlocked) return false;
  return true;
}

// ---------------------------------------------------------------------------
// Jumps off ledges. Each carries him a fixed way, over whatever is below the ledge.

static bool Clear(int f, int x, int y) { return x >= 0 && y >= 0 && x <= s_n - 2 && y <= s_n - 2 && s_body[f][y][x] < kClear; }
static bool LandNear(int f, int *x, int *y) {  // the landing isn't always on the grid
  static const int8 kTry[9][2] = {{0, 0}, {0, 1}, {0, -1}, {1, 0}, {-1, 0}, {1, 1}, {-1, 1}, {1, -1}, {-1, -1}};
  for (int i = 0; i < 9; i++)
    if (Clear(f, *x + kTry[i][0], *y + kTry[i][1])) { *x += kTry[i][0], *y += kTry[i][1]; return true; }
  return false;
}

// What is below a ledge, across his body: 0 no place to land, 1 open ground, -1 a pit, or water he can't swim in.
static int Below(int x, int y) {
  uint8 a = s_tile[0][y][x], b = s_tile[0][y][x + 1];
  if (a == 0x20 || b == 0x20 || IsWater(a) && IsWater(b) && !link_item_flippers) return -1;
  return TileCost(a) < kClear && TileCost(b) < kClear;
}

// Whether walking from x, y towards d makes him jump off a ledge, and where he lands.
static bool Jump(int f, int x, int y, int d, int *to_f, int *to_x, int *to_y) {
  int ax = d == kLeft ? x - 1 : d == kRight ? x + 2 : x, ay = d == kUp ? y - 1 : d == kDown ? y + 2 : y;
  int bx = d <= kDown ? x + 1 : ax, by = d <= kDown ? ay : y + 1;
  if (ax < 0 || ay < 0 || bx >= s_n || by >= s_n) return false;
  uint8 a = s_tile[f][ay][ax], b = s_tile[f][by][bx];
  if (!IsLedge(a) || !IsLedge(b)) return false;
  *to_f = f, *to_x = x, *to_y = y;
  if (player_is_indoors) {  // 54 pixels, and down to the lower level if the room has one
    if ((uint8)kind_of_in_room_staircase != 2) *to_f = 1;
    *to_x += kDx[d] * 7, *to_y += kDy[d] * 7;
    return LandNear(*to_f, to_x, to_y);
  }
  if (d == kDown && (a == 0x29 || b == 0x29)) {  // to the first open ground below, and two tiles on
    for (int k = 1, on; y + k + 3 < s_n && (on = Below(x, y + 2 + k)) >= 0; k++)
      if (on) {
        *to_y = y + k + 2;
        return LandNear(0, to_x, to_y);
      }
    return false;
  }
  if (d == kUp && (a == 0x28 || b == 0x28)) {
    for (int k = 2, on; y - k >= 0 && (on = Below(x, y - k)) >= 0; k += 2)
      if (on) {
        *to_y = y - k - (k == 2 ? 3 : 2);
        return LandNear(0, to_x, to_y);
      }
    return false;
  }
  if (d >= kLeft && a >= 0x2A && a <= 0x2B) {  // 50 pixels to the side, 24 down
    *to_x += kDx[d] * 6, *to_y += 3;
    return LandNear(0, to_x, to_y);
  }
  if (a == 0x2D || a == 0x2F || b == 0x2D || b == 0x2F) {  // aslant, down: 32 to the side, 51 down
    if (d == kUp) return false;
    int side = d == kLeft ? -1 : d == kRight ? 1 : b == 0x2F ? 1 : -1;
    *to_x += side * 4, *to_y += 6;
    return LandNear(0, to_x, to_y);
  }
  if (a == 0x2C || a == 0x2E || b == 0x2C || b == 0x2E) {  // aslant, up: 33 to the side, 41 up
    if (d == kDown) return false;
    int side = d == kLeft ? -1 : d == kRight ? 1 : IsLedge(b) && b != 0x28 ? 1 : -1;
    *to_x += side * 4, *to_y -= 5;
    return LandNear(0, to_x, to_y);
  }
  return false;
}

// ---------------------------------------------------------------------------
// The search

static void Take(int s) {  // out of the queue
  int b = s_cost[s] & kBuckets - 1;
  if (s_prev[s] != kInf) s_next[s_prev[s]] = s_next[s]; else s_bucket[b] = s_next[s];
  if (s_next[s] != kInf) s_prev[s_next[s]] = s_prev[s];
  s_queued[s] = 0;
}

static void Reach(int s, int cost, int from) {
  if (cost >= s_cost[s]) return;
  if (s_queued[s]) Take(s);
  s_cost[s] = cost, s_from[s] = from;
  int b = cost & kBuckets - 1;
  s_next[s] = s_bucket[b], s_prev[s] = kInf;
  if (s_bucket[b] != kInf) s_prev[s_bucket[b]] = s;
  s_bucket[b] = s;
  s_queued[s] = 1;
}

// Where Link is on the grid: the nearest place his body fits.
static bool Standing(int *f, int *x, int *y) {
  int lx = (int16)(NavScan_LinkX() - 8 - s_place.x), ly = (int16)(NavScan_LinkY() - 8 - s_place.y), best = 0x7fff;
  int own = player_is_indoors && link_is_on_lower_level ? 1 : 0;
  for (int i = 0; i < 2 && best == 0x7fff; i++) {  // the level he is on, else the other
    int g = i ? 1 - own : own;
    if (g >= s_floors) continue;
    for (int cy = IntMax((ly >> 3) - 2, 0); cy <= IntMin((ly >> 3) + 3, s_n - 2); cy++)
      for (int cx = IntMax((lx >> 3) - 2, 0); cx <= IntMin((lx >> 3) + 3, s_n - 2); cx++) {
        int d = abs(cx * 8 - lx) + abs(cy * 8 - ly);
        if (s_body[g][cy][cx] != kBlocked && d < best) best = d, *f = g, *x = cx, *y = cy;
      }
  }
  return best <= 24;
}

void Route_Search(int facing) {
  ReadGround();
  memset(s_cost, 0xff, sizeof(s_cost));
  memset(s_queued, 0, sizeof(s_queued));
  memset(s_bucket, 0xff, sizeof(s_bucket));
  int f, x, y;
  if (!Standing(&f, &x, &y)) return;
  s_leave = s_ends[f][y][x] ? 12 + kTurn : kTurn;
  for (int d = 0; d < 4; d++) Reach(State(f, x, y, d), facing < 0 || facing == d ? 0 : kTurn, kInf);
  for (int cost = 0, idle = 0; idle < kBuckets; cost++) {
    int b = cost & kBuckets - 1;
    if (s_bucket[b] == kInf) { idle++; continue; }
    idle = 0;
    while (s_bucket[b] != kInf) {
      int s = s_bucket[b];
      Take(s);
      if (cost > 0x7000) return;
      int d = s & 3;
      x = (s >> 2) % s_n, y = (s >> 2) / s_n % s_n, f = (s >> 2) / s_n / s_n;
      if (s_ends[f][y][x] && cost > s_leave) continue;
      for (int e = 0; e < 4; e++) {
        int turn = e == d ? 0 : kTurn, nx = x + kDx[e], ny = y + kDy[e], nf;
        if (nx >= 0 && ny >= 0 && nx <= s_n - 2 && ny <= s_n - 2 && s_body[f][ny][nx] != kBlocked) {
          Reach(State(f, nx, ny, e), cost + kStep + s_body[f][ny][nx] + turn, s);
        } else if (Jump(f, x, y, e, &nf, &nx, &ny)) {
          Reach(State(nf, nx, ny, e), cost + kJump + turn, s);
        }
      }
      // Stairs between the two levels of a room, and water that lies on the lower one.
      uint8 a = s_tile[f][y][x];
      if (s_floors == 2 && ((IsRoomStairs(a) && (uint8)kind_of_in_room_staircase != 2) || IsWater(a)) && s_body[1 - f][y][x] != kBlocked)
        Reach(State(1 - f, x, y, d), cost, s);
    }
  }
}

static int CostAt(int f, int x, int y, int *state) {
  int best = kInf;
  for (int d = 0; d < 4; d++) {
    int s = State(f, x, y, d);
    if (s_cost[s] < best) best = s_cost[s], *state = s;
  }
  return best;
}

// ---------------------------------------------------------------------------
// The end of the way: on a thing Link can stand on, below what has to be faced from below, or beside it

static bool StandsOn(int cue) {
  switch (cue) {
  case kCue_None: case kCue_Door: case kCue_StairsUp: case kCue_StairsDown: case kCue_Switch: case kCue_Rupee: case kCue_Key:
  case kCue_Item: case kCue_Heart: case kCue_Magic: case kCue_Bombs: case kCue_Arrows:
    return true;
  }
  return false;
}

static int End(const NavThing *t, int *state) {
  int left = (int16)(t->x - s_place.x) - t->half_w, right = left + 2 * t->half_w;
  int top = (int16)(t->y - s_place.y) - t->half_h, bottom = top + 2 * t->half_h, best = kInf;
  // Where he can't stand on it, the way ends with a step towards it: so he is told that direction last, walks up against
  // it and stops there, facing it. Coming along beside it, he would run past (the owner's log, 2026-12-30).
  bool stands = StandsOn(t->cue), below = (t->cue == kCue_Chest || t->cue == kCue_Sign) && !t->moves;
  for (int f = 0; f < s_floors; f++)
    for (int y = IntMax((top >> 3) - 5, 0); y <= IntMin((bottom >> 3) + 3, s_n - 2); y++)
      for (int x = IntMax((left >> 3) - 5, 0); x <= IntMin((right >> 3) + 3, s_n - 2); x++) {
        int s, cost = CostAt(f, x, y, &s);
        if (cost == kInf) continue;
        int gap_x = IntMax(left - (x * 8 + 16), x * 8 - right), gap_y = IntMax(top - (y * 8 + 16), y * 8 - bottom);
        int gap = IntMax(gap_x, gap_y), over = IntMin(gap_x, gap_y);
        if (gap > (stands ? 8 : 20) || over > -4) continue;  // 20: across a shop's counter
        bool faces = !stands || gap > -4;
        if (below && (y * 8 < bottom - 1 || gap > 6 || abs(x * 8 + 8 - (left + right) / 2) > 6)) continue;  // opened and read only from there
        if (faces) {
          int facing = State(f, x, y, gap_y >= gap_x ? y * 8 >= bottom ? kUp : kDown : x * 8 >= right ? kLeft : kRight);
          if (s_cost[facing] < cost + 40) s = facing, cost = s_cost[s]; else cost += 40;
        }
        if (stands) cost += gap <= -4 ? 0 : 60 + 8 * gap;
        else cost += 8 * IntMax(gap, 0);
        if (t->floor != f && s_floors == 2 && !t->moves) cost += 40;
        int beside = abs(gap_x < gap_y ? x * 8 + 8 - (left + right) / 2 : y * 8 + 8 - (top + bottom) / 2);
        // Squarely in front of it, or pushing towards it slides him past.
        if (t->half_w <= 16 && t->half_h <= 16) cost += faces && beside > 4 ? 24 : beside / 4;
        if (cost < best) best = cost, *state = s;
      }
  return best;
}

int Route_Cost(const NavThing *t) {
  int s, cost = End(t, &s);
  return cost == kInf ? kRoute_NoWay : cost;
}

bool Route_To(const NavThing *t, Route *out) {
  static uint16 way[kStates / 8];
  int s, n = 0;
  out->count = 0;
  if (End(t, &s) == kInf) return false;
  for (; s != kInf && n < countof(way); s = s_from[s]) way[n++] = s;
  // Only the corners: where the direction changes, and both ends of a jump.
  int px = -1, py = -1, pdx = 0, pdy = 0;
  bool jump = false;
  for (int i = n - 1; i >= 0; i--) {
    int x = (way[i] >> 2) % s_n, y = (way[i] >> 2) / s_n % s_n;
    if (px >= 0) {
      int dx = x - px, dy = y - py;
      if (!dx && !dy) continue;  // a change of level on the stairs
      if ((dx != pdx || dy != pdy) && (pdx || pdy)) {
        if (out->count == kRouteMax - 1) break;
        RoutePoint corner = {s_place.x + px * 8 + 8, s_place.y + py * 8 + 8, jump};
        out->at[out->count++] = corner;
      }
      pdx = dx, pdy = dy, jump = abs(dx) + abs(dy) > 1;
    }
    px = x, py = y;
  }
  RoutePoint end = {s_place.x + px * 8 + 8, s_place.y + py * 8 + 8, jump};
  out->at[out->count++] = end;
  return out->count > 0;
}

bool Route_LegOpen(RoutePoint a, RoutePoint b) {
  int x = (int16)(a.x - 8 - s_place.x), y = (int16)(a.y - 8 - s_place.y), x2 = (int16)(b.x - 8 - s_place.x), y2 = (int16)(b.y - 8 - s_place.y);
  if (b.jump) return true;
  int dx = x2 > x ? 8 : x2 < x ? -8 : 0, dy = y2 > y ? 8 : y2 < y ? -8 : 0;
  for (int i = 0; i < kTiles && (x != x2 || y != y2); i++) {
    if (dx && abs(x2 - x) < 8 || dy && abs(y2 - y) < 8) break;
    x += dx, y += dy;
    bool open = false;
    for (int f = 0; f < s_floors && !open; f++) {
      open = true;
      for (int k = 0; k < 4 && open; k++) {
        uint8 t = NavScan_Tile(s_place.x + x + (k & 1) * 8 + 4, s_place.y + y + (k >> 1) * 8 + 4, f);
        open = TileCost(t) != kBlocked || IsLedge(t) || IsWater(t);
      }
    }
    if (!open) return false;
  }
  return true;
}

// ---------------------------------------------------------------------------
// Edges

// Runs of places along one side where Link can be; each gives the one cheapest to walk to.
static int Runs(NavThing *out, int n, int max, int side) {
  int x0 = 0, y0 = 1, x1 = s_n - 3, y1 = s_n - 2;  // where he comes to s_ends first
  int length = side < 2 ? x1 - x0 + 1 : y1 - y0 + 1, best = kInf, at_x = 0, at_y = 0, gap = 0;
  for (int i = 0; i <= length + 2; i++) {
    int x = side == kLeft ? x0 : side == kRight ? x1 : x0 + i, y = side == kUp ? y0 : side == kDown ? y1 : y0 + i, s, cost = kInf;
    if (i < length) cost = CostAt(0, x, y, &s);
    if (cost != kInf) {
      gap = 0;
      if (cost < best) best = cost, at_x = x, at_y = y;
    } else if (best != kInf && ++gap > 2) {  // two blocked tiles, a post or a bush, don't make two ways of one
      if (n == max) return n;
      NavThing t = {kCue_None, side + 1, s_place.x + at_x * 8 + 8, s_place.y + at_y * 8 + 8, 8, 8};
      t.id = kNavNoId;
      t.x0 = t.x1 = side < 2 ? t.x : t.y;
      out[n++] = t;
      best = kInf, gap = 0;
    }
  }
  return n;
}

// Whether there is a neighbour on that side: the outer areas end at the edge of the world.
static bool HasSide(int side, const NavPlace *p) {
  int col = p->id & 7, row = p->id >> 3 & 7, span = p->size / 512;
  if (p->id >= 0x80) return true;  // these lie outside the grid of areas
  return side == kUp ? row > 0 : side == kDown ? row + span < 8 : side == kLeft ? col > 0 : col + span < 8;
}

int Route_Edges(NavThing *out, int max) {
  if (player_is_indoors) return 0;  // the ways out of a room are doors and stairs
  int n = 0;
  for (int side = 0; side < 4; side++) if (HasSide(side, &s_place)) n = Runs(out, n, max, side);
  return n;
}

int Route_AllEdges(NavThing *out, int max) {
  enum { kSealed = 160 };  // tiles: ground smaller than this, with no door on it, leads nowhere
  static uint8 fits[kTiles][kTiles];  // 1: his body fits there, 2: and it is more than a sealed strip
  static uint8 open[kTiles][kTiles], door[kTiles][kTiles];
  static uint16 todo[kTiles * kTiles];
  static NavThing doors[40];
  if (player_is_indoors) return 0;
  NavPlace p = NavScan_Place();
  int n = 0, tiles = p.size / 8;
  for (int y = 0; y < tiles; y++)
    for (int x = 0; x < tiles; x++) { uint8 a = NavScan_Tile(p.x + x * 8 + 4, p.y + y * 8 + 4, 0); open[y][x] = IsLedge(a) || CostWith(a, true) != kBlocked; }
  memset(fits, 0, sizeof(fits)), memset(door, 0, sizeof(door));
  for (int y = 0; y < tiles - 1; y++)
    for (int x = 0; x < tiles - 1; x++) fits[y][x] = open[y][x] && open[y][x + 1] && open[y + 1][x] && open[y + 1][x + 1];
  for (int i = NavScan_Openings(doors, countof(doors)) - 1; i >= 0; i--)
    for (int y = -2; y <= 2; y++) for (int x = -2; x <= 2; x++) {
      int c = ((int16)(doors[i].x - p.x) >> 3) + x, r = ((int16)(doors[i].y - p.y) >> 3) + y;
      if (c >= 0 && r >= 0 && c < tiles && r < tiles) door[r][c] = 1;
    }
  for (int start = 0; start < tiles * kTiles; start++) {
    if (start % kTiles >= tiles || fits[start / kTiles][start % kTiles] != 1) continue;
    int todos = 0;
    bool has_door = false;
    fits[start / kTiles][start % kTiles] = 2, todo[todos++] = start;
    for (int at = 0; at < todos; at++) {
      has_door |= door[todo[at] / kTiles][todo[at] % kTiles];
      for (int d = 0; d < 4; d++) {
        int x = todo[at] % kTiles + kDx[d], y = todo[at] / kTiles + kDy[d];
        if (x >= 0 && y >= 0 && x < tiles - 1 && y < tiles - 1 && fits[y][x] == 1) fits[y][x] = 2, todo[todos++] = y * kTiles + x;
      }
    }
    if (todos < kSealed && !has_door) for (int at = 0; at < todos; at++) fits[todo[at] / kTiles][todo[at] % kTiles] = 0;
  }
  for (int y = 0; y < tiles - 1; y++)  // but he doesn't stand on a ledge: it parts two ways out
    for (int x = 0; x < tiles - 1; x++)
      for (int k = 0; k < 4 && fits[y][x] == 2; k++) if (IsLedge(NavScan_Tile(p.x + (x + (k & 1)) * 8 + 4, p.y + (y + (k >> 1)) * 8 + 4, 0))) fits[y][x] = 0;
  for (int side = 0; side < 4; side++) {
    if (!HasSide(side, &p)) continue;
    for (int i = 0, from = -1, gap = 0; i <= tiles + 2; i++) {
      int x = side < 2 ? i : side == kLeft ? 0 : tiles - 3, y = side == kUp ? 1 : side == kDown ? tiles - 2 : i;  // where Runs looks for him
      if (i < tiles - 1 && fits[y][x] == 2) { if (from < 0) from = i; gap = 0; continue; }
      if (from < 0 || ++gap <= 2 && i < tiles + 2) continue;
      if (n == max) return n;
      int a = from * 8 + 8, b = (i - gap) * 8 + 8;
      NavThing t = {kCue_None, side + 1, p.x + (side < 2 ? (a + b) / 2 : side == kLeft ? 8 : p.size - 8), p.y + (side >= 2 ? (a + b) / 2 : side == kUp ? 8 : p.size - 8), 8, 8};
      t.id = kNavNoId;
      t.x0 = (side < 2 ? p.x : p.y) + a, t.x1 = (side < 2 ? p.x : p.y) + b;
      out[n++] = t;
      from = -1, gap = 0;
    }
  }
  return n;
}

// ---------------------------------------------------------------------------
// Houses and caves that share a room

int Route_Quarters(void) {
  if (!player_is_indoors || (uint8)cur_palace_index_x2 != 0xff) return 15;
  int qx = NavScan_LinkX() >> 8 & 1, qy = NavScan_LinkY() >> 8 & 1, quarters = 0, s;
  for (int q = 0; q < 4; q++)  // what the screen shows as he walks: his own quarter, or two or four that scroll as one
    if (((q & 1) == qx || quadrant_fullsize_x) && (q >> 1 == qy || quadrant_fullsize_y)) quarters |= 1 << q;
  for (int f = 0; f < s_floors; f++)
    for (int y = 0; y < s_n; y++)
      for (int x = 0; x < s_n; x++)
        if (!(quarters >> (y / 32 * 2 + x / 32) & 1) && CostAt(f, x, y, &s) != kInf) quarters |= 1 << (y / 32 * 2 + x / 32);
  return quarters;
}
