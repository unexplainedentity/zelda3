// Accessibility mod: the dungeon map, X in a dungeon (module 0x0E, submodule 3).
// Wording and cursor: docs/SPEECH_RULES.md, "Dungeon map". What is drawn: docs/UI_SCREENS.md.
//
// The map is a grid of 5 by 5 squares a floor. A square is drawn as four quarters, one 8 x 8 tile
// each, and a quarter is dark, light or missing by itself. What makes one room, and where the
// openings are, is only in the tiles' pictures, so each floor is put together here as the game
// draws it (DungeonMap_DrawSingleRowOfRooms, src/messaging.c) and read pixel by pixel, once, when
// the cursor comes to it. The rules, and the odd places they are for: docs/DUNGEON_MAP_DATA.md.
// Everything else comes from the game's variables and tables.
//
// This file only READS game memory, video memory included.
#include <stdlib.h>
#include <string.h>
#include "dungeon_map.h"
#include "access.h"
#include "speech.h"
#include "text_decode.h"
#include "../types.h"
#include "../zelda_rtl.h"
#include "../variables.h"
#include "../assets.h"
#include "../messaging.h"

enum { kNorth, kSouth, kWest, kEast };
enum { kMiddle, kLowEnd, kHighEnd };  // along a wall: the middle, the north or west end, the south or east end
enum { kPx_None, kPx_Room, kPx_Yellow, kPx_Red };
enum { kMaxRooms = 101, kMaxOpenings = 12, kNotShown = -1 };
enum {  // in pixels
  kPassage = 3,  // a passage's biggest filled square: 2, or 3 where an entrance's arrow thickens it
  kSliver = 4,   // at most this many are the end of something in the next quarter
  kLong = 9,     // this far across or down the square is wide or tall
  kNoWall = 9,   // rooms touching along this many have no wall between them: 14, in two places
};

typedef struct Box {
  uint8 y0, y1, x0, x1;  // first and last
} Box;

typedef struct Opening {
  uint8 dir, where;
  uint8 at;      // its pixel along the wall, 0 to 79 on the floor
  bool no_wall;  // that whole side is open
  int8 to;       // the room it leads to, or kNotShown
} Opening;

typedef struct Room {
  uint8 row, col;   // its square, 0 to 4
  uint8 quarters;   // bits 0 to 3: northwest, northeast, southwest, southeast
  uint8 thick;      // the side of its biggest filled square
  Box box;          // its pixels on the floor, 0 to 79
  Box body;         // the same inside its square, 0 to 15, without its doorways
  uint8 number, of; // its number among the rooms of its square that are said alike
  bool drawn;       // false: no room, only the boss's skull in an empty place
  bool explored;
  bool boss, big_chest;
  uint8 stairs, entrances;
  uint8 num_openings;
  Opening openings[kMaxOpenings];
} Room;

// One floor, as drawn.
static struct {
  int num_rooms;
  Room rooms[kMaxRooms];
  int link_room;         // the room Link's dot is in, or -1
  int8 owner[80][80];    // the room each pixel belongs to, or -1
  uint8 px[80][80];      // kPx_*
} s_floor;

static struct {
  int palace;              // cur_palace_index_x2 >> 1
  uint16 link_room_index;  // dungeon_room_index, to notice a save state loaded over the map
  int link_floor, link_row, link_col;  // Link's square; link_row -1 when the map doesn't have his room
  int link_x, link_y;      // his dot inside the square, 0 to 15
  int floor;               // the cursor's floor: 0 = 1F, -1 = B1
  int room;                // the cursor's room in s_floor, -1 when the floor has none
  int y, x;                // the pixel of the floor the cursor keeps to when it has a choice
  int not_shown;           // the direction last answered "Not shown.": a second press goes past it
  int upper;               // the upper of the two floors shown, once any scrolling is done
  bool scrolling;          // the view is on its way to it
} s_map;

static int s_prev_inputs;   // buttons held last frame
static int s_kept_buttons;  // L and R held when the map closed, kept from the game until released
static int s_move = -1;     // a direction pressed since the last tick
static int s_floor_step;    // L or R pressed since the last tick
static char s_text[2048];

bool DungeonMap_IsOpen(void) {
  return main_module_index == 0x0E && submodule_index == 3 && overworld_map_state == 3;  // DungeonMap_HandleInputAndSprites
}

// ---------------------------------------------------------------------------
// Reading a floor

static int FloorsBelow(void) { return kDungMap_Tab5[s_map.palace] & 0xf; }
static int FloorsAbove(void) { return kDungMap_Tab5[s_map.palace] >> 4 & 0xf; }  // 1F included
static bool HaveMapItem(void) { return (link_dungeon_map & kUpperBitmasks[s_map.palace]) != 0; }

// The skull shows with the compass until the boss is beaten (DungeonMap_DrawBossIcon).
static bool BossShown(void) {
  int p = s_map.palace;
  return kDungMap_Tab28[p] >= 0 && (link_compass & kUpperBitmasks[p]) && !(save_dung_info[kDungMap_Tab25[p]] & 0x800);
}
static int BossFloor(void) { return (int8)kDungMap_Tab28[s_map.palace]; }

// The four tilemap words of a square, as DungeonMap_DrawSingleRowOfRooms makes them. 0xB00 is a
// blank tile. Palette 3 (0xC00) is the dark blue of unexplored rooms, drawn only with the map item.
static void SquareTiles(int room, uint16 tiles[4], bool explored[4]) {
  const uint8 *layout = kDungMap_FloorLayout(s_map.palace).ptr;
  int count = 0;
  for (int k = 0; layout[k] != room; k++)
    count += layout[k] != 0xf;
  const uint16 *src = &kDungMap_Tab23[kDungMap_Tiles(s_map.palace).ptr[count] * 4];
  for (int q = 0; q < 4; q++) {
    explored[q] = (save_dung_info[room] & (8 >> q)) != 0;
    if (explored[q] || src[q] == 0xb00)
      tiles[q] = src[q];
    else if (!HaveMapItem())
      tiles[q] = 0xb00;
    else
      tiles[q] = (src[q] & 0x1000) ? (src[q] & ~0x1c00) | 0xc00 : src[q] + 0x400;
  }
}

// What one pixel of a tile shows. The map is on BG2, whose 4-bit tiles start at video address
// 0x2000. Colour 0 is see-through. The marks are colour 2 in palette 4 (yellow) and colours 3 (red)
// and 4 (yellow) in palette 5; in the other palettes those are the colour of the room.
static int TilePixel(uint16 tile, int x, int y) {
  if (tile & 0x4000) x = 7 - x;
  if (tile & 0x8000) y = 7 - y;
  const uint16 *p = g_zenv.vram + 0x2000 + (tile & 0x3ff) * 16 + y;
  int s = 7 - x, pal = tile >> 10 & 7;
  int v = (p[0] >> s & 1) | (p[0] >> (s + 8) & 1) << 1 | (p[8] >> s & 1) << 2 | (p[8] >> (s + 8) & 1) << 3;
  if (v == 0) return kPx_None;
  if ((pal == 4 && v == 2) || (pal == 5 && v == 4)) return kPx_Yellow;
  if (pal == 5 && v == 3) return kPx_Red;
  return kPx_Room;
}

static int ShapeOf(const Room *r);

// The first and last row and column of quarters a room has.
static int Row0(const Room *r) { return r->row * 2 + ((r->quarters & 0x3) == 0); }
static int Row1(const Room *r) { return r->row * 2 + ((r->quarters & 0xc) != 0); }
static int Col0(const Room *r) { return r->col * 2 + ((r->quarters & 0x5) == 0); }
static int Col1(const Room *r) { return r->col * 2 + ((r->quarters & 0xa) != 0); }

static bool IsPassage(const Room *r) { return r->thick <= kPassage; }

static Room *NewRoom(int row, int col, int quarters) {
  Room *r = &s_floor.rooms[s_floor.num_rooms++];
  memset(r, 0, sizeof(*r));
  r->row = row, r->col = col, r->quarters = quarters;
  r->box.y0 = Row0(r) * 8, r->box.y1 = Row1(r) * 8 + 7;
  r->box.x0 = Col0(r) * 8, r->box.x1 = Col1(r) * 8 + 7;
  return r;
}

// Whether the game always marks two quarters of a room explored together: whether its screen goes
// on from one to the other (Dungeon_FlagRoomData_Quadrants, src/dungeon.c).
static bool ExploredTogether(int room, int a, int b) {
  int layout = kDungeonRoom[kDungeonRoomOffs[room] + 1] & 0x1c;
  for (int i = 0; i < 2; i++) {
    int from = i ? b : a, to = i ? a : b, flags = kLayoutQuadrantFlags[layout | from];
    if (((from ^ to) & 1) && (flags & (from & 1 ? 2 : 1)))
      return false;
    if (((from ^ to) & 2) && (flags & (from & 2 ? 8 : 4)))
      return false;
  }
  return true;
}

// One square while its rooms are worked out. A piece is drawn pixels that touch, inside one quarter.
enum { kMaxPieces = 128, kNoPiece = 0xff };
static struct {
  uint8 at[16][16];  // the piece of each pixel, or kNoPiece
  int num;
  uint8 parent[kMaxPieces];  // the piece it has joined, or itself
  uint8 quarter[kMaxPieces], size[kMaxPieces], thick[kMaxPieces];
  bool inner[kMaxPieces];    // has a pixel off its quarter's outer edge
} s_square;

// The side of the biggest filled square in each numbered shape of a square.
static void FindThickness(uint8 at[16][16], uint8 *thick) {
  uint8 side[16][16];
  for (int y = 0; y < 16; y++) {
    for (int x = 0; x < 16; x++) {
      int k = at[y][x];
      if (k == kNoPiece)
        continue;
      bool corner = y && x && at[y - 1][x] == k && at[y][x - 1] == k && at[y - 1][x - 1] == k;
      side[y][x] = corner ? 1 + IntMin(side[y - 1][x - 1], IntMin(side[y - 1][x], side[y][x - 1])) : 1;
      thick[k] = IntMax(thick[k], side[y][x]);
    }
  }
}

static void FindPieces(int row, int col) {
  uint8 stack[64];
  memset(&s_square, 0, sizeof(s_square));
  memset(s_square.at, kNoPiece, sizeof(s_square.at));
  for (int start = 0; start < 256; start++) {
    if (!s_floor.px[row * 16 + (start >> 4)][col * 16 + (start & 15)] || s_square.at[start >> 4][start & 15] != kNoPiece)
      continue;
    int k = s_square.num++, n = 0;
    s_square.parent[k] = k;
    s_square.quarter[k] = (start >> 7) * 2 + (start >> 3 & 1);
    stack[n++] = start, s_square.at[start >> 4][start & 15] = k;
    while (n) {
      int p = stack[--n];
      s_square.size[k]++;
      s_square.inner[k] |= (p >> 4 & 7) % 7 != 0 && (p & 7) % 7 != 0;
      for (int d = 0; d < 4; d++) {
        int y = (p >> 4) + (d == kSouth) - (d == kNorth), x = (p & 15) + (d == kEast) - (d == kWest);
        if (y < 0 || y > 15 || x < 0 || x > 15 || ((y << 4 | x) ^ p) & 0x88 || s_square.at[y][x] != kNoPiece ||
            !s_floor.px[row * 16 + y][col * 16 + x])
          continue;
        s_square.at[y][x] = k;
        stack[n++] = y << 4 | x;
      }
    }
  }
  FindThickness(s_square.at, s_square.thick);
}

static int Root(int k) {
  while (s_square.parent[k] != k) k = s_square.parent[k];
  return k;
}

// Pieces are one room where they touch along more than a doorway, which is drawn 2 pixels wide and
// once 4; a room's side is 5 or more. Two more cases, if the game always marks both quarters
// explored together: a passage going on into the next quarter, and parts with no neck between them.
static void JoinPieces(int room) {
  for (int down = 0; down < 2; down++) {  // the line between left and right, then between top and bottom
    for (int i = 0; i < 16; i++) {
      int end = i;
      while (end < 16 && (down ? s_square.at[7][end] != kNoPiece && s_square.at[8][end] != kNoPiece
                               : s_square.at[end][7] != kNoPiece && s_square.at[end][8] != kNoPiece))
        end++;
      for (int half = 0; half < 2; half++) {  // a run can lie in both halves of the line
        int from = IntMax(i, half * 8), n = IntMin(end, half * 8 + 8) - from;
        if (n <= 0)
          continue;
        int a = down ? s_square.at[7][from] : s_square.at[from][7], b = down ? s_square.at[8][from] : s_square.at[from][8];
        int thin = IntMin(s_square.thick[a], s_square.thick[b]), thick = IntMax(s_square.thick[a], s_square.thick[b]);
        bool join = end - i >= 5 ? n >= 3 :
            (thick <= kPassage || thin > kPassage && end - i >= 4 && end - i == thin) &&
            ExploredTogether(room, s_square.quarter[a], s_square.quarter[b]);
        if (join)
          s_square.parent[Root(b)] = Root(a);
      }
      i = end;
    }
  }
}

// A sliver, a few pixels of a doorway or a passage just over a quarter's edge, belongs to what it
// touches. With nothing there, that isn't drawn yet, and the sliver is left out.
static void JoinSlivers(void) {
  for (int k = 0; k < s_square.num; k++) {
    if (s_square.size[k] > kSliver || s_square.inner[k])
      continue;
    bool joined = false;
    for (int p = 0; p < 256; p++) {
      if (s_square.at[p >> 4][p & 15] != k)
        continue;
      for (int d = 0; d < 4; d++) {
        int y = (p >> 4) + (d == kSouth) - (d == kNorth), x = (p & 15) + (d == kEast) - (d == kWest);
        if (y < 0 || y > 15 || x < 0 || x > 15 || s_square.at[y][x] == kNoPiece || s_square.at[y][x] == k)
          continue;
        s_square.parent[Root(k)] = Root(s_square.at[y][x]);
        joined = true;
      }
    }
    for (int p = 0; p < 256 && !joined; p++)
      if (s_square.at[p >> 4][p & 15] == k) s_square.at[p >> 4][p & 15] = kNoPiece;
  }
}

// Makes the rooms of a square from its joined pieces: by first quarter, then from the west.
static void MakeRooms(int row, int col, const bool explored[4]) {
  struct { uint8 count[4]; uint8 quarters, first, west; bool used; } shape[kMaxPieces] = {0};
  uint8 room_at[16][16], thick[256] = {0};
  for (int p = 0; p < 256; p++) {
    int y = p >> 4, x = p & 15, k = s_square.at[y][x];
    if (k == kNoPiece)
      continue;
    k = s_square.at[y][x] = Root(k);
    if (!shape[k].used)
      shape[k].used = true, shape[k].west = x;
    shape[k].count[(y >> 3) * 2 + (x >> 3)]++;
    shape[k].west = IntMin(shape[k].west, x);
  }
  for (int k = 0; k < s_square.num; k++) {
    for (int pass = 0; pass < 2 && shape[k].used && !shape[k].quarters; pass++)  // a sliver doesn't count, unless it is all there is
      for (int q = 0; q < 4; q++)
        if (shape[k].count[q] > (pass ? 0 : kSliver)) shape[k].quarters |= 1 << q;
    while (shape[k].used && !(shape[k].quarters >> shape[k].first & 1)) shape[k].first++;
  }
  memset(room_at, kNoPiece, sizeof(room_at));
  int first_room = s_floor.num_rooms;
  while (s_floor.num_rooms < kMaxRooms) {
    int best = -1;
    for (int k = 0; k < s_square.num; k++)
      if (shape[k].used && (best < 0 || shape[k].first * 16 + shape[k].west < shape[best].first * 16 + shape[best].west))
        best = k;
    if (best < 0)
      break;
    shape[best].used = false;
    int index = s_floor.num_rooms;
    Room *r = NewRoom(row, col, shape[best].quarters);
    r->drawn = true;
    r->box.y0 = r->box.x0 = 0xff, r->box.y1 = r->box.x1 = 0;
    for (int q = 0; q < 4; q++)  // a room is never partly explored: one visit marks all of it
      if (r->quarters >> q & 1) r->explored |= explored[q];
    for (int p = 0; p < 256; p++) {
      if (s_square.at[p >> 4][p & 15] != best)
        continue;
      int y = row * 16 + (p >> 4), x = col * 16 + (p & 15);
      s_floor.owner[y][x] = index;
      room_at[p >> 4][p & 15] = index - first_room;
      r->box.y0 = IntMin(r->box.y0, y), r->box.y1 = IntMax(r->box.y1, y);
      r->box.x0 = IntMin(r->box.x0, x), r->box.x1 = IntMax(r->box.x1, x);
    }
  }
  FindThickness(room_at, thick);
  for (int i = first_room; i < s_floor.num_rooms; i++) {
    Room *r = &s_floor.rooms[i];
    r->thick = thick[i - first_room];
    // The body leaves out doorways: it starts where 3 pixels or more are drawn across.
    int rows[16] = {0}, cols[16] = {0}, min = IsPassage(r) ? 1 : 3;
    for (int p = 0; p < 256; p++)
      if (room_at[p >> 4][p & 15] == i - first_room) rows[p >> 4]++, cols[p & 15]++;
    r->body.y0 = r->box.y0 & 15, r->body.y1 = r->box.y1 & 15;
    r->body.x0 = r->box.x0 & 15, r->body.x1 = r->box.x1 & 15;
    if (min > 1) {
      int y0 = 1, y1 = 14, x0 = 1, x1 = 14;
      while (y0 <= 14 && rows[y0] < min) y0++;
      while (y1 >= 1 && rows[y1] < min) y1--;
      while (x0 <= 14 && cols[x0] < min) x0++;
      while (x1 >= 1 && cols[x1] < min) x1--;
      if (y0 <= y1) r->body.y0 = y0, r->body.y1 = y1;
      if (x0 <= x1) r->body.x0 = x0, r->body.x1 = x1;
    }
  }
}

static bool OwnedBy(int room, int y, int x) {
  return y >= 0 && y < 80 && x >= 0 && x < 80 && s_floor.owner[y][x] == room;
}

// from is the opening's first pixel along the wall, and to is one past its last.
static void AddOpening(Room *r, int dir, int from, int to, int target) {
  if (r->num_openings >= kMaxOpenings)
    return;
  // The wall's ends: the room as drawn, without the doorways that stick out of it (the outermost
  // pixels of each quarter), unless it has nothing else.
  bool across = dir == kNorth || dir == kSouth;
  int line0 = 80, line1 = -1, self = (int)(r - s_floor.rooms);
  for (int edges = 0; edges < 2 && line1 < 0; edges++) {
    for (int y = r->box.y0; y <= r->box.y1; y++) {
      for (int x = r->box.x0; x <= r->box.x1; x++) {
        int i = across ? x : y;
        if (s_floor.owner[y][x] == self && (edges || (i & 7) % 7 != 0))
          line0 = IntMin(line0, i), line1 = IntMax(line1, i);
      }
    }
  }
  int mid = from + to - 2 * line0, len = 2 * (line1 + 1 - line0);
  Opening *o = &r->openings[r->num_openings++];
  o->dir = dir;
  o->where = mid * 3 < len ? kLowEnd : mid * 3 > len * 2 ? kHighEnd : kMiddle;
  o->at = (from + to - 1) >> 1;
  o->no_wall = to - from >= kNoWall;
  o->to = target;
}

// Whether a run of pixels at a quarter's edge, with nothing drawn beyond it, is a doorway sticking
// out of the room or the end of a passage, and not the room's own side.
static bool IsDoorway(const Room *r, int dir, int edge, int from, int to) {
  bool across = dir == kNorth || dir == kSouth;
  int self = (int)(r - s_floor.rooms), in = dir == kNorth || dir == kWest ? 1 : -1;
#define AT(depth, i) (across ? OwnedBy(self, edge + in * (depth), i) : OwnedBy(self, i, edge + in * (depth)))
  if (to - from < 2 || to - from > 6 || AT(0, from - 1) || AT(0, to))
    return false;
  for (int depth = 1; depth < 16; depth++) {
    for (int i = from; i < to; i++)
      if (!AT(depth, i)) return false;  // at once: the corner of a doorway in another wall
    if (to - from <= kPassage && IsPassage(r) || AT(depth, from - 1) || AT(depth, to))
      return true;
  }
#undef AT
  return false;
}

static void FindOpenings(Room *r, int dir) {
  int self = (int)(r - s_floor.rooms), base = (dir <= kSouth ? r->col : r->row) * 16;
  bool across = dir == kNorth || dir == kSouth;
  for (int half = 0; half < 2; half++) {  // either half of the square can have a wall this way
    // The pixels along the wall, and the rooms they meet on the other side of it.
    bool own[17] = {0}, mark[17] = {0};
    int edge = ((across ? r->row : r->col) * 2 + half) * 8 + (dir == kSouth || dir == kEast ? 7 : 0);
    int8 met[17];
    memset(met, kNotShown, sizeof(met));
    for (int i = 0; i < 16; i++) {
      int y = across ? edge : base + i, x = across ? base + i : edge;
      int oy = y + (dir == kSouth) - (dir == kNorth), ox = x + (dir == kEast) - (dir == kWest);
      if (s_floor.owner[y][x] != self)
        continue;
      if (oy >= 0 && oy < 80 && ox >= 0 && ox < 80)
        met[i] = s_floor.owner[oy][ox];
      own[i] = met[i] != self;
      mark[i] = s_floor.px[y][x] > kPx_Room;
    }
    for (int i = 0; i < 16; i++) {
      if (!own[i])
        continue;
      int end = i;
      bool any_met = false, any_mark = false;
      for (; own[end]; end++)
        any_met |= met[end] != kNotShown, any_mark |= mark[end];
      for (int j = i; j < end && any_met; j++) {
        int k = j;
        while (k < end && met[k] == met[j]) k++;
        if (met[j] != kNotShown)
          AddOpening(r, dir, base + j, base + k, met[j]);
        j = k - 1;
      }
      // Stairs or an entrance's arrow at the edge are said as what they are.
      if (!any_met && !any_mark && IsDoorway(r, dir, edge, base + i, base + end))
        AddOpening(r, dir, base + i, base + end, kNotShown);
      i = end;
    }
  }
}

// Links a room to another that its doorway at pixel `at` reaches, in place of "not shown".
static void LinkTo(int from, int dir, int at, int to) {
  Room *r = &s_floor.rooms[from];
  for (int i = 0; i < r->num_openings; i++) {
    Opening *o = &r->openings[i];
    if (o->dir == dir && o->to == to)
      return;
    if (o->dir == dir && o->to == kNotShown && o->at == at) {
      o->to = to;
      return;
    }
  }
  AddOpening(r, dir, at, at + 2, to);
}

// A doorway broken only by the grid line between two squares, which is drawn over their last row
// and column: the big chest room in Skull Woods B1. A gap anywhere else is a gap.
static void LinkAcrossGrid(void) {
  for (int down = 0; down < 2; down++) {
#define PX(line, i) ((i) >= 0 && (i) < 80 && (down ? s_floor.owner[line][i] : s_floor.owner[i][line]) >= 0)
    for (int line = 15; line < 79; line += 16) {
      for (int i = 0; i < 79; i++) {
        if (PX(line, i) || PX(line, i + 1) || !PX(line - 1, i) || !PX(line - 1, i + 1) || !PX(line + 1, i) || !PX(line + 1, i + 1))
          continue;
        // At least one side has to be a doorway, 2 pixels wide and 2 deep.
        bool doorway = false;
        for (int side = -1; side <= 1; side += 2)
          doorway |= !PX(line + side, i - 1) && !PX(line + side, i + 2) && PX(line + side * 2, i) && PX(line + side * 2, i + 1);
        if (!doorway)
          continue;
        int a = down ? s_floor.owner[line - 1][i] : s_floor.owner[i][line - 1];
        int b = down ? s_floor.owner[line + 1][i] : s_floor.owner[i][line + 1];
        LinkTo(a, down ? kSouth : kEast, i, b);
        LinkTo(b, down ? kNorth : kWest, i, a);
      }
    }
#undef PX
  }
}

// Stairs are two yellow pixels, an entrance's arrow ten, and the big chest's mark eight red ones.
static void FindMarks(int row, int col) {
  bool seen[16][16] = {0};
  uint8 stack[256];
  for (int start = 0; start < 256; start++) {
    int y0 = start >> 4, x0 = start & 15, kind = s_floor.px[row * 16 + y0][col * 16 + x0];
    if (kind <= kPx_Room || seen[y0][x0])
      continue;
    int n = 0, size = 0;
    stack[n++] = start, seen[y0][x0] = true;
    while (n) {
      int p = stack[--n];
      size++;
      for (int d = 0; d < 4; d++) {
        int y = (p >> 4) + (d == kSouth) - (d == kNorth), x = (p & 15) + (d == kEast) - (d == kWest);
        if (y < 0 || y > 15 || x < 0 || x > 15 || seen[y][x] || s_floor.px[row * 16 + y][col * 16 + x] != kind)
          continue;
        seen[y][x] = true;
        stack[n++] = y << 4 | x;
      }
    }
    int owner = s_floor.owner[row * 16 + y0][col * 16 + x0];
    if (owner < 0)
      continue;
    Room *r = &s_floor.rooms[owner];
    if (kind == kPx_Red) r->big_chest = true;
    else if (size <= 4) r->stairs++;
    else r->entrances++;
  }
}

// How many pixels a room is from a place on the floor.
static int PixelsAway(int room, int y, int x) {
  const Room *r = &s_floor.rooms[room];
  int best = 80;
  for (int j = r->box.y0; j <= r->box.y1; j++)
    for (int i = r->box.x0; i <= r->box.x1; i++)
      if (s_floor.owner[j][i] == room) best = IntMin(best, IntMax(abs(j - y), abs(i - x)));
  return best;
}

// The drawn room of a square nearest to a pixel of the floor, or -1.
static int NearestInSquare(int y, int x, int *away) {
  int best = -1;
  *away = 80;
  for (int i = 0; i < s_floor.num_rooms; i++) {
    const Room *r = &s_floor.rooms[i];
    if (!r->drawn || r->row != y >> 4 || r->col != x >> 4)
      continue;
    int n = PixelsAway(i, y, x);
    if (n < *away) best = i, *away = n;
  }
  return best;
}

static void LoadFloor(int floor) {
  const uint8 *layout = kDungMap_FloorLayout(s_map.palace).ptr + (floor + FloorsBelow()) * 25;
  int away;
  s_floor.num_rooms = 0;
  s_floor.link_room = -1;
  memset(s_floor.owner, -1, sizeof(s_floor.owner));
  memset(s_floor.px, 0, sizeof(s_floor.px));
  for (int i = 0; i < 25; i++) {
    if (layout[i] == 0xf)
      continue;
    int row = i / 5, col = i % 5;
    uint16 tiles[4];
    bool explored[4];
    SquareTiles(layout[i], tiles, explored);
    for (int q = 0; q < 4; q++)
      for (int y = 0; y < 8; y++)
        for (int x = 0; x < 8; x++)
          s_floor.px[row * 16 + (q >> 1) * 8 + y][col * 16 + (q & 1) * 8 + x] = TilePixel(tiles[q], x, y);
    FindPieces(row, col);
    JoinPieces(layout[i]);
    JoinSlivers();
    MakeRooms(row, col, explored);
    FindMarks(row, col);
  }
  for (int i = 0; i < s_floor.num_rooms; i++)
    for (int dir = 0; dir < 4; dir++)
      FindOpenings(&s_floor.rooms[i], dir);
  LinkAcrossGrid();
  for (int i = 0; i < s_floor.num_rooms; i++) {  // rooms that would be said alike: "1 of 2", from the west
    Room *r = &s_floor.rooms[i];
    r->number = r->of = 1;
    for (int j = 0; j < s_floor.num_rooms; j++) {
      const Room *b = &s_floor.rooms[j];
      if (j == i || b->row != r->row || b->col != r->col || ShapeOf(b) != ShapeOf(r))
        continue;
      int d = (b->box.x0 + b->box.x1) - (r->box.x0 + r->box.x1);
      r->of++, r->number += d < 0 || d == 0 && j < i;
    }
  }
  if (BossShown() && floor == BossFloor()) {
    // The skull's square, then its place there: kDungMap_Tab37 has the 8-pixel skull's corner. It
    // can be drawn beside its room (Agahnim's tower), but each of these squares has one room only.
    for (int i = 0; i < 25; i++) {
      if (layout[i] != kDungMap_Tab25[s_map.palace])
        continue;
      int at = kDungMap_Tab37[s_map.palace], y = (at & 0xff) + 4, x = (at >> 8) + 4;
      int room = NearestInSquare(i / 5 * 16 + y, i % 5 * 16 + x, &away);
      if (room >= 0)
        s_floor.rooms[room].boss = true;
      else if (s_floor.num_rooms < kMaxRooms)
        NewRoom(i / 5, i % 5, 1 << ((y >= 8) * 2 + (x >= 8)))->boss = true;
      break;
    }
  }
  if (floor == s_map.link_floor && s_map.link_row >= 0) {
    // The room Link's dot is on. In a wall or a doorway it can be a pixel or two beside it.
    int room = NearestInSquare(s_map.link_row * 16 + s_map.link_y, s_map.link_col * 16 + s_map.link_x, &away);
    int quarter = (s_map.link_y >> 3) * 2 + (s_map.link_x >> 3);
    if (room >= 0 && (away <= 3 || s_floor.rooms[room].quarters >> quarter & 1))
      s_floor.link_room = room;
  }
}

// ---------------------------------------------------------------------------
// Words

static const char *const kDirNames[4] = {"north", "south", "west", "east"};

// The map's symbols, by what they mean or as drawn (MapMarks), one and several.
enum { kMark_BigChest, kMark_Stairs, kMark_Entrance, kMark_Unexplored, kMark_Boss, kMark_Count };
static const char *const kMarkNames[2][kMark_Count][2] = {
  {{"Big chest", "big chests"}, {"Stairs", "stairs"}, {"Entrance", "entrances"}, {"Not explored", "not explored"}, {"Boss", "bosses"}},
  {{"Red mark", "red marks"}, {"Yellow mark", "yellow marks"}, {"Yellow arrow", "yellow arrows"}, {"Not explored", "not explored"}, {"Skull", "skulls"}},
};
static const char *MarkName(int mark, bool several) { return kMarkNames[g_access_config.map_marks == kMapMarks_Drawn][mark][several]; }
static const char *const kNumbers[] = {"no", "one", "two", "three", "four", "five", "six"};

// Ends the sentence that began at start: a capital first, a full stop and a space after.
static void EndSentence(StrBuf *sb, int start) {
  if (sb->len == start)
    return;
  if (sb->p[start] >= 'a' && sb->p[start] <= 'z')
    sb->p[start] -= 'a' - 'A';
  Sb_Add(sb, ". ");
}

static void Say(StrBuf *sb) {
  while (sb->len > 0 && sb->p[sb->len - 1] == ' ')
    sb->p[--sb->len] = 0;
  Speech_Say(sb->p, kSpeech_Interrupt);
}

static void AddFloorName(StrBuf *sb, int floor) {
  if (floor < 0) Sb_Printf(sb, "B%d", -floor);
  else Sb_Printf(sb, "%dF", floor + 1);
}

// Positions are counted from Link only when the map has his room.
static bool ByDistance(void) { return g_access_config.map_position == kMapPosition_Distance && s_map.link_row >= 0; }
static bool IsLinkSquare(int row, int col) { return row == s_map.link_row && col == s_map.link_col; }

// "2 north, 1 west": from Link's square, counted on the same 5 by 5 grid on every floor.
static void AddDistance(StrBuf *sb, int row, int col) {
  int dr = row - s_map.link_row, dc = col - s_map.link_col;
  if (dr) Sb_Printf(sb, "%d %s", abs(dr), dr < 0 ? "north" : "south");
  if (dc) Sb_Printf(sb, "%s%d %s", dr ? ", " : "", abs(dc), dc < 0 ? "west" : "east");
}

static const char *const kRowWords[5] = {"top", "upper", "middle", "lower", "bottom"};
static const char *const kColWords[5] = {"far left", "left", "center", "right", "far right"};

// A whole position, as part of a phrase.
static void AddPlace(StrBuf *sb, int row, int col) {
  if (ByDistance()) {
    if (IsLinkSquare(row, col))
      Sb_Add(sb, s_map.floor == s_map.link_floor ? "here" : s_map.floor > s_map.link_floor ? "above you" : "below you");
    else
      AddDistance(sb, row, col);
  } else if (g_access_config.map_position == kMapPosition_Grid) {
    Sb_Printf(sb, "row %d, column %d", row + 1, col + 1);
  } else if (row == 2 && col == 2) {
    Sb_Add(sb, "center");
  } else {
    Sb_Printf(sb, "%s, %s", kRowWords[row], kColWords[col]);
  }
}

// Where Link's dot is inside his room: "northwest", or "middle". A direction that the room is too
// thin for is left out.
static const char *LinkInRoom(const Room *r) {
  static const char *const kWords[3][3] = {
    {"northwest", "north", "northeast"}, {"west", "middle", "east"}, {"southwest", "south", "southeast"}};
  int h = r->body.y1 - r->body.y0 + 1, w = r->body.x1 - r->body.x0 + 1;
  int y = h <= 3 ? 1 : IntMin(IntMax((s_map.link_y - r->body.y0) * 3 / h, 0), 2);
  int x = w <= 3 ? 1 : IntMin(IntMax((s_map.link_x - r->body.x0) * 3 / w, 0), 2);
  return kWords[y][x];
}

static bool IsLinkRoom(const Room *r) { return s_floor.link_room == r - s_floor.rooms; }

// The room's place on the floor. old is the room the cursor came from, or NULL to say all of it;
// otherwise only the row or the column that changed is said, and nothing inside one square.
// Returns true when that already says the room is Link's, or above or below his.
static bool AddPosition(StrBuf *sb, const Room *r, const Room *old) {
  int start = sb->len;
  bool row_changed = !old || old->row != r->row, col_changed = !old || old->col != r->col;
  if (ByDistance()) {
    bool near_link = true;
    if (IsLinkRoom(r)) {
      Sb_Printf(sb, "you, %s", LinkInRoom(r));
    } else if (!row_changed && !col_changed) {
      return false;
    } else if (!IsLinkSquare(r->row, r->col)) {
      AddDistance(sb, r->row, r->col);
      Sb_Add(sb, " of you");
      near_link = false;
    } else {
      Sb_Add(sb, s_map.floor == s_map.link_floor ? "beside you" : s_map.floor > s_map.link_floor ? "above you" : "below you");
    }
    EndSentence(sb, start);
    return near_link;
  }
  if (!row_changed && !col_changed)
    return false;
  if (row_changed && col_changed)
    AddPlace(sb, r->row, r->col);
  else if (g_access_config.map_position == kMapPosition_Grid)
    Sb_Printf(sb, row_changed ? "row %d" : "column %d", (row_changed ? r->row : r->col) + 1);
  else if (r->row == 2 && r->col == 2)
    Sb_Add(sb, "center");
  else
    Sb_Add(sb, row_changed ? kRowWords[r->row] : kColWords[r->col]);
  EndSentence(sb, start);
  return false;
}

// What a room looks like, from its drawn body: how far it goes, and where its middle is in the square.
enum { kShape_Small, kShape_Wide, kShape_Tall, kShape_Large, kShape_LShaped };
typedef struct Shape {
  int kind, ns, we;  // ns and we: -1 north or west of the square's middle, 0 in it, 1 south or east
} Shape;

static Shape GetShape(const Room *r) {
  int y = r->body.y0 + r->body.y1 - 15, x = r->body.x0 + r->body.x1 - 15;
  bool tall = r->body.y1 - r->body.y0 + 1 >= kLong, wide = r->body.x1 - r->body.x0 + 1 >= kLong;
  int missing = r->quarters ^ 0xf;
  Shape s = {wide && tall ? (missing && !(missing & (missing - 1)) ? kShape_LShaped : kShape_Large)
                  : wide ? kShape_Wide : tall ? kShape_Tall : kShape_Small,
             y < -1 ? -1 : y > 1, x < -1 ? -1 : x > 1};
  if (s.kind == kShape_LShaped)  // the corner that is missing
    s.ns = missing & 0x3 ? -1 : 1, s.we = missing & 0x5 ? -1 : 1;
  return s;
}

// The same number for two rooms that would be said alike.
static int ShapeOf(const Room *r) {
  Shape s = GetShape(r);
  return s.kind | (s.ns + 1) << 4 | (s.we + 1) << 8 | IsPassage(r) << 12;
}

// Where a room is in its square: "northeast", "north side", "south half" or "in the middle".
static void AddPlaceInSquare(StrBuf *sb, Shape s) {
  static const char *const kNs[3] = {"north", "", "south"}, *const kWe[3] = {"west", "", "east"};
  int ns = s.kind == kShape_Tall ? 0 : s.ns, we = s.kind == kShape_Wide ? 0 : s.we;
  if (!ns && !we)
    Sb_Add(sb, "in the middle");
  else
    Sb_Printf(sb, "%s%s%s", kNs[ns + 1], kWe[we + 1], ns && we ? "" : s.kind == kShape_Small ? " side" : " half");
}

// "wide, south half" or "long passage, east half"; in full "wide room, south half". Brief is for
// moves inside one square and says only where: "northeast".
static void AddSize(StrBuf *sb, const Room *r, int detail) {
  static const char *const kKinds[5] = {"small", "wide", "tall", "large", "L-shaped"};
  Shape s = GetShape(r);
  if (detail != kMapDetail_Brief) {
    bool is_long = IsPassage(r) && (s.kind == kShape_Wide || s.kind == kShape_Tall);
    Sb_Printf(sb, "%s%s", is_long ? "long" : kKinds[s.kind], IsPassage(r) ? " passage" : detail == kMapDetail_Full ? " room" : "");
    if (s.kind != kShape_Large)
      Sb_Add(sb, ", ");
  }
  if (s.kind == kShape_LShaped) {
    Sb_Add(sb, "no ");
    s.kind = kShape_Small;
    AddPlaceInSquare(sb, s);
    Sb_Add(sb, " corner");
  } else if (s.kind != kShape_Large) {
    AddPlaceInSquare(sb, s);
  }
  if (r->of > 1)
    Sb_Printf(sb, ", %d of %d", r->number, r->of);
}

typedef struct Wall {  // the openings one way, by kMiddle, kLowEnd and kHighEnd
  int total, count[3];
  bool none;           // there is no wall that way
} Wall;

static bool OneInMiddle(const Wall *w) { return w->total == 1 && w->count[kMiddle] == 1; }

// "middle and by the north wall", or in full "two: in the middle, and by the north wall".
static void AddOpeningPlaces(StrBuf *sb, const Wall *w, int dir, bool full) {
  bool across = dir == kNorth || dir == kSouth;
  int left = 0;
  for (int i = 0; i < 3; i++)
    left += w->count[i] != 0;
  if (full && w->total > 1)
    Sb_Printf(sb, "%s: ", w->total < countof(kNumbers) ? kNumbers[w->total] : "several");
  bool first = true;
  for (int i = 0; i < 3; i++) {
    int n = w->count[i];
    if (!n)
      continue;
    left--;
    if (!first)
      Sb_Add(sb, left ? ", " : full ? ", and " : " and ");
    first = false;
    if (n > 1 && n < countof(kNumbers))
      Sb_Printf(sb, "%s ", kNumbers[n]);
    if (i == kMiddle)
      Sb_Add(sb, full || n > 1 ? "in the middle" : "middle");
    else
      Sb_Printf(sb, "by the %s wall", across ? (i == kLowEnd ? "west" : "east") : (i == kLowEnd ? "north" : "south"));
  }
}

// Standard: "Openings: north, south. West, middle and by the north wall. East, the same." The walls
// with one opening, in the middle, come first, and are said without its place. The sides with no
// wall at all come last: "South, no wall."
static void AddOpenings(StrBuf *sb, const Room *r, int detail) {
  Wall walls[4] = {0};
  int num_walls = 0;
  for (int i = 0; i < r->num_openings; i++) {
    Wall *w = &walls[r->openings[i].dir];
    if (r->openings[i].no_wall)
      w->none = true;
    else
      num_walls++, w->total++, w->count[r->openings[i].where]++;
  }
  if (!r->num_openings) {
    Sb_Add(sb, "No openings. ");
    return;
  }
  int start = sb->len;
  bool first = true;
  if (detail != kMapDetail_Brief && num_walls)
    Sb_Add(sb, "Openings: ");
  for (int d = 0; d < 4; d++) {
    if (!OneInMiddle(&walls[d]))
      continue;
    if (detail == kMapDetail_Full) {
      int from = first ? start : sb->len;
      Sb_Printf(sb, "%s, in the middle", kDirNames[d]);
      EndSentence(sb, from);
    } else {
      Sb_Printf(sb, "%s%s", first ? "" : ", ", kDirNames[d]);
    }
    first = false;
  }
  if (detail == kMapDetail_Standard && !first)
    EndSentence(sb, start);
  for (int d = 0; d < 4; d++) {
    if (!walls[d].total || OneInMiddle(&walls[d]))
      continue;
    if (detail == kMapDetail_Brief) {
      Sb_Printf(sb, "%s%s", first ? "" : ", ", kDirNames[d]);
    } else {
      int from = first ? start : sb->len;
      Sb_Printf(sb, "%s, ", kDirNames[d]);
      if ((d == kSouth || d == kEast) && !memcmp(walls[d].count, walls[d - 1].count, sizeof(walls[d].count)))
        Sb_Add(sb, "the same");
      else
        AddOpeningPlaces(sb, &walls[d], d, detail == kMapDetail_Full);
      EndSentence(sb, from);
    }
    first = false;
  }
  if (detail == kMapDetail_Brief)
    EndSentence(sb, start);
  for (int d = 0; d < 4; d++) {
    int from = sb->len;
    if (walls[d].none)
      Sb_Printf(sb, "%s, no wall", kDirNames[d]);
    EndSentence(sb, from);
  }
}

static void AddMark(StrBuf *sb, int n, int mark) {
  if (n == 1) Sb_Printf(sb, "%s. ", MarkName(mark, false));
  else if (n > 1) Sb_Printf(sb, "%d %s. ", n, MarkName(mark, true));
}

// Everything about a room: "Upper. Wide, south half. Stairs. Openings: south." Standard leaves
// nothing out: what isn't said means something, such as explored, or an opening in the middle.
static void AddRoomText(StrBuf *sb, const Room *r, const Room *old, int detail) {
  bool link_said = AddPosition(sb, r, old);
  if (!r->drawn) {
    Sb_Printf(sb, "%s. No room shown.", MarkName(kMark_Boss, false));
    return;
  }
  int start = sb->len;
  if (detail == kMapDetail_Full) {
    AddSize(sb, r, detail);
    EndSentence(sb, start);
    Sb_Add(sb, r->explored ? "Explored. " : "Not explored. ");
  } else {
    if (detail == kMapDetail_Standard || old && old->row == r->row && old->col == r->col)
      AddSize(sb, r, detail);
    if (!r->explored)
      Sb_Add(sb, sb->len > start ? ", not explored" : "not explored");
    EndSentence(sb, start);
  }
  if (!link_said && IsLinkRoom(r)) {
    if (detail == kMapDetail_Brief) Sb_Add(sb, "You. ");
    else Sb_Printf(sb, detail == kMapDetail_Full ? "You are here, %s. " : "You, %s. ", LinkInRoom(r));
  } else if (!link_said && IsLinkSquare(r->row, r->col) && s_map.floor != s_map.link_floor) {
    Sb_Add(sb, s_map.floor > s_map.link_floor ? "Above you. " : "Below you. ");  // the red brackets
  }
  AddMark(sb, r->boss, kMark_Boss);
  AddMark(sb, r->big_chest, kMark_BigChest);
  AddMark(sb, r->stairs, kMark_Stairs);
  AddMark(sb, r->entrances, kMark_Entrance);
  AddOpenings(sb, r, detail);
}

static void AddFloorAndRoom(StrBuf *sb, int detail) {
  AddFloorName(sb, s_map.floor);
  Sb_Add(sb, ". ");
  if (s_map.room < 0)
    Sb_Add(sb, "No rooms shown.");
  else
    AddRoomText(sb, &s_floor.rooms[s_map.room], NULL, detail);
}

// ---------------------------------------------------------------------------
// The cursor

static int Clamp(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }

// How far the pixel the cursor keeps to is from a room, up and down, and left and right.
static int RowsAway(const Room *r) { return abs(Clamp(s_map.y, r->box.y0, r->box.y1) - s_map.y); }
static int ColsAway(const Room *r) { return abs(Clamp(s_map.x, r->box.x0, r->box.x1) - s_map.x); }

static void PutCursor(int room) {
  s_map.room = room;
  s_map.not_shown = -1;
  if (room < 0)
    return;
  const Room *r = &s_floor.rooms[room];
  s_map.y = Clamp(s_map.y, r->box.y0, r->box.y1);
  s_map.x = Clamp(s_map.x, r->box.x0, r->box.x1);
}

// The room nearest the cursor's pixel, in the same square if that has any. -1 = no rooms.
static int NearestRoom(void) {
  int best = -1, best_key = 0;
  for (int i = 0; i < s_floor.num_rooms; i++) {
    const Room *r = &s_floor.rooms[i];
    bool same_square = r->row == s_map.y >> 4 && r->col == s_map.x >> 4;
    int key = RowsAway(r) + ColsAway(r) + (same_square ? 0 : 1000);
    if (best < 0 || key < best_key)
      best = i, best_key = key;
  }
  return best;
}

// How far room b is from room a that way, in quarters, or -1 when it isn't that way. Rooms drawn in
// the same quarter go by their middles, and count as 0.
static int DistanceTo(const Room *a, const Room *b, int dir) {
  int dist = dir == kNorth ? Row0(a) - Row1(b) : dir == kSouth ? Row0(b) - Row1(a)
           : dir == kWest ? Col0(a) - Col1(b) : Col0(b) - Col1(a);
  if (dist > 0)
    return dist;
  if (a->row != b->row || a->col != b->col || !(a->quarters & b->quarters))
    return -1;
  int down = (b->box.y0 + b->box.y1) - (a->box.y0 + a->box.y1);  // twice as many pixels
  int right = (b->box.x0 + b->box.x1) - (a->box.x0 + a->box.x1);
  return (dir == kNorth ? -down : dir == kSouth ? down : dir == kWest ? -right : right) >= 4 ? 0 : -1;
}

// How a press finds its room.
enum {
  kWay_Opening,
  kWay_Gap,       // no opening, but there are rooms that way
  kWay_NotShown,  // an opening to somewhere the map doesn't show
  kWay_None,      // no rooms that way
};

// The room a press goes to: through an opening that way, the one nearest the cursor's pixel; else
// the next room in line; else the nearest that way. past is the second press, which leaves the
// openings out. *at is the pixel of the opening along the wall.
static int FindTarget(int dir, bool past, int *room, int *at) {
  const Room *a = &s_floor.rooms[s_map.room];
  bool vertical = dir == kNorth || dir == kSouth, not_shown = false;
  int best_key = 0;
  *room = -1;
  for (int i = 0; i < a->num_openings && !past; i++) {
    const Opening *o = &a->openings[i];
    if (o->dir != dir)
      continue;
    if (o->to == kNotShown) {
      not_shown = true;
      continue;
    }
    int key = abs(o->at - (vertical ? s_map.x : s_map.y));
    if (*room < 0 || key < best_key)
      *room = o->to, *at = o->at, best_key = key;
  }
  if (*room >= 0)
    return kWay_Opening;
  if (not_shown)
    return kWay_NotShown;
  for (int i = 0; i < s_floor.num_rooms; i++) {
    const Room *b = &s_floor.rooms[i];
    int dist = i == s_map.room ? -1 : DistanceTo(a, b, dir);
    if (dist < 0)
      continue;
    int off = vertical ? IntMax(Col0(b) - Col1(a), Col0(a) - Col1(b)) : IntMax(Row0(b) - Row1(a), Row0(a) - Row1(b));
    off = IntMax(off, 0);
    int key = (off ? 10000 : 0) + (dist + 2 * off) * 100 + (vertical ? ColsAway(b) : RowsAway(b));
    if (*room < 0 || key < best_key)
      *room = i, best_key = key;
  }
  return *room >= 0 ? kWay_Gap : kWay_None;
}

static void Move(int dir) {
  StrBuf sb;
  Sb_Init(&sb, s_text, sizeof(s_text));
  if (s_map.room < 0) {
    Speech_Say("No rooms shown.", kSpeech_Interrupt);
    return;
  }
  bool past = s_map.not_shown == dir;
  int target, at, way = FindTarget(dir, past, &target, &at);
  s_map.not_shown = past || way == kWay_NotShown ? dir : -1;
  if (way == kWay_NotShown || way == kWay_None) {
    if (way == kWay_NotShown) Sb_Add(&sb, "Not shown.");
    else Sb_Printf(&sb, "No rooms %s.", kDirNames[dir]);
    Say(&sb);
    return;
  }
  const Room *old = &s_floor.rooms[s_map.room];
  if (way == kWay_Gap)
    Sb_Add(&sb, past ? "Beyond. " : "No opening. ");
  else if (dir == kNorth || dir == kSouth)
    s_map.x = at;  // so that the opposite arrow comes back through it
  else
    s_map.y = at;
  PutCursor(target);
  AddRoomText(&sb, &s_floor.rooms[target], old, g_access_config.map_detail);
  Say(&sb);
}

static void GoToFloor(int floor) {
  s_map.floor = floor;
  LoadFloor(floor);
  PutCursor(NearestRoom());
  StrBuf sb;
  Sb_Init(&sb, s_text, sizeof(s_text));
  AddFloorAndRoom(&sb, g_access_config.map_detail);
  Say(&sb);
}

void DungeonMap_ChangeFloor(int delta) {
  if (!DungeonMap_IsOpen())
    return;
  int floor = s_map.floor + delta;
  if (floor >= FloorsAbove() || floor < -FloorsBelow()) {
    Speech_Say(delta > 0 ? "No floor above." : "No floor below.", kSpeech_Interrupt);
    return;
  }
  // Two floors are shown, upper and the one under it. DungeonMap_FilterInput scrolls the game's view.
  int upper = floor > s_map.upper ? floor : floor < s_map.upper - 1 ? floor + 1 : s_map.upper;
  if (upper != s_map.upper)
    s_map.upper = upper, s_map.scrolling = true;
  GoToFloor(floor);
}

void DungeonMap_Describe(void) {
  if (!DungeonMap_IsOpen())
    return;
  StrBuf sb;
  Sb_Init(&sb, s_text, sizeof(s_text));
  AddFloorAndRoom(&sb, kMapDetail_Full);
  Say(&sb);
}

// ---------------------------------------------------------------------------
// The overview

static int MarkCount(const Room *r, int mark) {
  switch (mark) {
  case kMark_BigChest: return r->big_chest;
  case kMark_Stairs: return r->stairs;
  case kMark_Entrance: return r->entrances;
  case kMark_Unexplored: return r->drawn && !r->explored;
  default: return r->boss;
  }
}

// Where one kind of mark is: "Big chest, center." "Stairs: upper, center; lower, left, 2 of them."
static void AddMarks(StrBuf *sb, int mark) {
  int total = 0, start = sb->len;
  for (int i = 0; i < s_floor.num_rooms; i++)
    total += MarkCount(&s_floor.rooms[i], mark);
  if (!total)
    return;
  if (mark == kMark_Unexplored && total > 4) {
    Sb_Printf(sb, "Not explored: %d rooms. ", total);
    return;
  }
  Sb_Add(sb, MarkName(mark, total > 1));
  Sb_Add(sb, total > 1 || mark == kMark_Unexplored ? ": " : ", ");
  bool first = true;
  for (int square = 0; square < 25; square++) {  // square by square, as that is all a position says
    int n = 0;
    for (int i = 0; i < s_floor.num_rooms; i++)
      if (s_floor.rooms[i].row * 5 + s_floor.rooms[i].col == square)
        n += MarkCount(&s_floor.rooms[i], mark);
    if (!n)
      continue;
    if (!first)
      Sb_Add(sb, "; ");
    first = false;
    AddPlace(sb, square / 5, square % 5);
    if (n > 1)
      Sb_Printf(sb, ", %d of them", n);
  }
  EndSentence(sb, start);
}

static void AddFloorMarks(StrBuf *sb, int floor, bool named) {
  s_map.floor = floor;
  LoadFloor(floor);
  if (named) {
    AddFloorName(sb, floor);
    Sb_Add(sb, ". ");
  }
  int before = sb->len;
  for (int mark = 0; mark < kMark_Count; mark++)
    AddMarks(sb, mark);
  if (!s_floor.num_rooms)
    Sb_Add(sb, "No rooms shown. ");
  else if (sb->len == before && named)
    Sb_Add(sb, "Nothing marked. ");
}

void DungeonMap_Overview(void) {
  if (!DungeonMap_IsOpen())
    return;
  StrBuf sb;
  Sb_Init(&sb, s_text, sizeof(s_text));
  int count = FloorsAbove() + FloorsBelow(), cursor_floor = s_map.floor;
  Sb_Printf(&sb, "%d floors, ", count);
  AddFloorName(&sb, FloorsAbove() - 1);
  Sb_Add(&sb, count == 2 ? " and " : " to ");
  AddFloorName(&sb, -FloorsBelow());
  Sb_Add(&sb, ". You are on ");
  AddFloorName(&sb, s_map.link_floor);
  if (s_map.link_row >= 0 && !ByDistance()) {
    Sb_Add(&sb, ", ");
    AddPlace(&sb, s_map.link_row, s_map.link_col);
  }
  Sb_Add(&sb, ". ");
  // The two floors shown: Link's first, then the other by its name.
  bool link_shown = s_map.link_floor == s_map.upper || s_map.link_floor == s_map.upper - 1;
  if (link_shown)
    AddFloorMarks(&sb, s_map.link_floor, false);
  for (int f = s_map.upper; f >= s_map.upper - 1; f--)
    if (!link_shown || f != s_map.link_floor)
      AddFloorMarks(&sb, f, true);
  if (BossShown() && BossFloor() != s_map.upper && BossFloor() != s_map.upper - 1) {
    Sb_Printf(&sb, "%s on ", MarkName(kMark_Boss, false));  // the list of floors always shows which one the skull is on
    AddFloorName(&sb, BossFloor());
    Sb_Add(&sb, ". ");
  }
  s_map.floor = cursor_floor;  // its rooms come out in the same order again, so the cursor's still fits
  LoadFloor(cursor_floor);
  Say(&sb);
}

// ---------------------------------------------------------------------------
// Opening, and each frame

static void Open(void) {
  s_map.palace = (uint8)cur_palace_index_x2 >> 1;
  s_map.link_room_index = dungeon_room_index;
  s_map.link_floor = s_map.floor = (int8)dung_cur_floor;
  s_map.upper = (int8)dungmap_cur_floor;
  s_map.scrolling = false;
  // DungeonMap_DrawRoomMarkers has found Link's square, and put his dot in it in 16 steps each way.
  // It ends on the sixth row when none of the 25 squares is his.
  int x = dungmap_var3 - 0x90;
  s_map.link_row = dungmap_var6 >> 4, s_map.link_y = (link_y_coord & 0x1e0) >> 5;
  s_map.link_col = x >> 4, s_map.link_x = x & 15;
  if (s_map.link_row <= 4) {
    s_map.y = s_map.link_row * 16 + s_map.link_y;
    s_map.x = s_map.link_col * 16 + s_map.link_x;
  } else {
    s_map.link_row = -1;
    s_map.y = s_map.x = 40;
  }
  LoadFloor(s_map.floor);
  PutCursor(s_floor.link_room >= 0 ? s_floor.link_room : NearestRoom());
  StrBuf sb;
  Sb_Init(&sb, s_text, sizeof(s_text));
  int level = kDungMap_Tab0[s_map.palace];  // the heading, as Module0E_03_01_01_DrawLEVEL draws it
  if (level >= 0) Sb_Printf(&sb, "Level %d. ", (level >> 1) + 1);
  else Sb_Add(&sb, "Map. ");
  AddFloorAndRoom(&sb, g_access_config.map_detail);
  Say(&sb);
}

void DungeonMap_Tick(bool entered) {
  if (entered || s_map.palace != (uint8)cur_palace_index_x2 >> 1 || s_map.link_room_index != dungeon_room_index) {
    s_move = -1, s_floor_step = 0;
    Open();
    return;
  }
  int upper = (int8)dungmap_cur_floor;
  if (upper == s_map.upper) {
    s_map.scrolling = false;
  } else if (!s_map.scrolling) {
    // The game scrolled without the mod, as a recorded replay can: follow the view.
    s_map.upper = upper;
    if (s_map.floor > upper || s_map.floor < upper - 1)
      GoToFloor(s_map.floor > upper ? upper : upper - 1);
  }
  if (s_floor_step)
    DungeonMap_ChangeFloor(s_floor_step);
  else if (s_move >= 0)
    Move(s_move);
  s_move = -1, s_floor_step = 0;
}

int DungeonMap_FilterInput(int inputs) {
  enum {  // g_input1_state, docs/INPUT.md section 2
    kUp = 1 << 4, kDown = 1 << 5, kLeft = 1 << 6, kRight = 1 << 7, kL = 1 << 10, kR = 1 << 11,
    kDirections = kUp | kDown | kLeft | kRight,
  };
  int pressed = inputs & ~s_prev_inputs;
  s_prev_inputs = inputs;
  if (main_module_index != 0x0E || submodule_index != 3) {
    s_kept_buttons &= inputs;
    return inputs & ~s_kept_buttons;
  }
  s_kept_buttons = inputs & (kL | kR);
  inputs &= ~(kDirections | kL | kR);
  if (!DungeonMap_IsOpen())
    return inputs;
  switch (pressed & kDirections) {  // two at the same moment count as neither
  case kUp: s_move = kNorth; break;
  case kDown: s_move = kSouth; break;
  case kLeft: s_move = kWest; break;
  case kRight: s_move = kEast; break;
  }
  if (pressed & (kL | kR))
    s_floor_step = pressed & kR ? 1 : -1;
  // DungeonMap_HandleFloorSelect moves the view one floor for Up or Down, then takes no more until
  // it has finished scrolling (dungmap_var2).
  int upper = (int8)dungmap_cur_floor;
  if (s_map.scrolling && !dungmap_var2 && upper != s_map.upper)
    inputs |= upper < s_map.upper ? kUp : kDown;
  return inputs;
}
