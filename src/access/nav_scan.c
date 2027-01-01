// Accessibility mod: finds what is around Link: in view, and in the whole area or room. What each tile and sprite is:
// docs/NAVIGATION_DATA.md.
//
// A player who can see knows only what is drawn, so nothing hidden may be given away here: enemies
// under sand or water, walls to be bombed, and enemies disguised as bushes or rocks.
//
// This file only READS game memory, and calls only the game's functions that do the same
// (docs/NAVIGATION_DATA.md, section 2.3).
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "nav_scan.h"
#include "cue_bank.h"
#include "../variables.h"
#include "../zelda_rtl.h"
#include "../assets.h"
#include "../dungeon.h"
#include "../overworld.h"
#include "../sprite.h"
#include "../tile_detect.h"
#include "../player.h"
#include "../../snes/ppu.h"

enum { kViewWidth = 256, kViewHeight = 224, kMaxTiles = 128 };

// What is being looked at: the screen, or the whole area or room. In tiles of 8 pixels.
static bool s_whole;
static int s_left, s_top, s_rows, s_cols;  // s_left and s_top in the world, pixels
static uint8 s_floor;                      // which floor level, indoors

uint16 NavScan_LinkX(void) { return link_x_coord + 8; }
uint16 NavScan_LinkY(void) { return link_y_coord + 16; }

// How far Link's body is from the thing's edges, each way; below 0, they overlap.
static int GapX(const NavThing *t) { return abs((int16)(t->x - NavScan_LinkX())) - 8 - t->half_w; }
static int GapY(const NavThing *t) { return abs((int16)(t->y - NavScan_LinkY())) - 8 - t->half_h; }

bool Nav_Walking(void) {
  // 11: Zora's waters, the Master Sword's grove and the other areas off the map
  if (main_module_index != 7 && main_module_index != 9 && main_module_index != 11 || submodule_index != 0)
    return false;
  return !flag_is_link_immobilized && link_player_handler_state != kPlayerState_AsleepInBed;
}

float NavScan_Distance(const NavThing *t) {
  float x = IntMax(GapX(t), 0), y = IntMax(GapY(t), 0);
  return sqrtf(x * x + y * y) / 16;
}

static bool InView(int x, int y) {
  int sx = (int16)(x - BG2HOFS_copy2), sy = (int16)(y - BG2VOFS_copy2);
  return sx >= 0 && sx < kViewWidth && sy >= 0 && sy < kViewHeight;
}

// ---------------------------------------------------------------------------
// Light

static bool InTheDark(void) { return player_is_indoors && dung_want_lights_out && dung_num_lit_torches == 0; }

// In a dark room the picture is black except where background 1 is drawn: the game puts the lamp's cone of
// light there, four of them for the four ways Link faces, and scrolls it to him (OrientLampLightCone,
// src/dungeon.c). So a place is lit where that layer has a pixel. Without the lamp there is none.
static bool Lit(int x, int y) {
  if (!InTheDark()) return true;
  if (!hdr_dungeon_dark_with_lantern) return false;
  const Ppu *ppu = g_zenv.ppu;
  int bx = x - BG2HOFS_copy2 + BG1HOFS_copy2, by = y - BG2VOFS_copy2 + BG1VOFS_copy2;
  int map = ppu->bgLayer[0].tilemapAdr + (by >> 3 & 31) * 32 + (bx >> 3 & 31) + (bx >> 8 & 1) * 0x400 + (by >> 8 & 1) * 0x800;
  uint16 tile = ppu->vram[map & 0x7fff];
  int col = tile & 0x4000 ? bx & 7 : 7 - (bx & 7), row = tile & 0x8000 ? 7 - (by & 7) : by & 7;
  int adr = ppu->bgLayer[0].tileAdr + (tile & 0x3ff) * 16 + row;
  return ((ppu->vram[adr & 0x7fff] | ppu->vram[adr + 8 & 0x7fff]) >> col & 0x101) != 0;
}

bool NavScan_CanSee(int x, int y) { return InView(x, y) && Lit(x, y); }

// Whether a sprite is drawn even where the lamp's light doesn't reach. The dark is made by darkening colours,
// which the video chip does only to the last four of the eight sprite palettes: Antifairies, hearts, blue
// and red rupees, bombs, crystal switches and flames use the others, and stay bright (checked against the
// game's picture, and decided by the owner, 2026-12-30).
static bool Shines(int k) { return !(sprite_oam_flags[k] & 8); }
bool NavScan_Shines(const NavThing *t) { return t->moves && t->key && t->key <= 16 && Shines(t->key - 1); }

bool NavScan_DarkRoom(void) {
  if (!player_is_indoors || !dung_want_lights_out) return false;
  int torches = 0;  // burning that can go out, counted as the game does for its puzzles (RoomTag_TorchPuzzleDoor, src/dungeon.c)
  for (int i = 0; i < 16; i++) torches += dung_object_tilemap_pos[i] >> 15;
  return dung_num_lit_torches <= torches;
}
bool NavScan_InTheDark(void) { return InTheDark(); }

bool NavScan_InSight(const NavThing *t) {
  if (!InTheDark() || NavScan_Shines(t)) return InView(t->x, t->y);
  if (!hdr_dungeon_dark_with_lantern) return false;
  // Not its outermost tiles: a door's go on to the far end of the passage, and only the near end can be seen.
  int all = 0, lit = 0;
  for (int y = 2 - t->half_h; y < t->half_h; y += 4)
    for (int x = 2 - t->half_w; x < t->half_w; x += 4) all++, lit += NavScan_CanSee(t->x + x, t->y + y);
  return all && lit * 2 >= all;
}

// ---------------------------------------------------------------------------
// Tiles

uint8 NavScan_Tile(int x, int y, int floor) {
  if (!player_is_indoors)
    return Overworld_GetTileAttributeAtLocation(x >> 3, y);
  int i = (y & 0x1f8) << 3 | (x & 0x1f8) >> 3;
  return floor ? dung_bg1_attr_table[i] : dung_bg2_attr_table[i];
}
static uint8 TileAt(int x, int y) { return NavScan_Tile(x, y, s_floor); }

static bool IsWall(uint8 a) {
  return a >= 1 && a <= 3 || a == 4 && player_is_indoors || a == 0x26 || a == 0x27 || a == 0x43 ||
         a >= 0x10 && a <= 0x13 || a >= 0x18 && a <= 0x1B;
}
static bool IsLedge(uint8 a) { return a >= 0x28 && a <= 0x2F; }

// The floor on screen that Link can walk to from where he is, without crossing a wall, a fence, a ledge or
// stairs: the level he is on. Things he could move or cut count as floor.
static bool s_level[kMaxTiles][kMaxTiles];

static bool IsStairs(uint8 a) {
  return a >= 0x1D && a <= 0x1F || a >= 0x3D && a <= 0x3F || a >= 0x30 && a <= 0x37 || a == 0x22 && !player_is_indoors;
}

static void FindLevel(void) {
  static uint16 todo[kMaxTiles * kMaxTiles];
  int todos = 0, r = (int16)(NavScan_LinkY() + 4 - s_top) >> 3, c = (int16)(NavScan_LinkX() - s_left) >> 3;
  memset(s_level, 0, sizeof(s_level));
  if (r < 0 || r >= s_rows || c < 0 || c >= s_cols) return;
  s_level[r][c] = true;
  todo[todos++] = r * kMaxTiles + c;
  while (todos) {
    static const int8 kStep[4][2] = {{0, 1}, {1, 0}, {0, -1}, {-1, 0}};
    int from = todo[--todos];
    for (int i = 0; i < 4; i++) {
      r = from / kMaxTiles + kStep[i][0], c = from % kMaxTiles + kStep[i][1];
      if (r < 0 || r >= s_rows || c < 0 || c >= s_cols || s_level[r][c]) continue;
      uint8 a = TileAt(s_left + c * 8 + 4, s_top + r * 8 + 4);
      if (IsWall(a) || IsLedge(a) || IsStairs(a)) continue;
      if (a == 0x1C && player_is_indoors && !link_is_on_lower_level) continue;  // the lower floor, seen through a gap
      s_level[r][c] = true;
      todo[todos++] = r * kMaxTiles + c;
    }
  }
}

static bool OnLinksLevel(int x, int y) {
  int r = (int16)(y - s_top) >> 3, c = (int16)(x - s_left) >> 3;
  return r >= 0 && r < s_rows && c >= 0 && c < s_cols && s_level[r][c];
}

// Whether Link could walk up to this ledge tile and jump: he is on its upper side, and the floor there is
// the level he is on. *key becomes the way it faces, so that an edge that turns a corner is heard on both
// sides.
static bool CanJump(uint8 a, int x, int y, uint8 *key) {
  int dx = (int16)(NavScan_LinkX() - x), dy = (int16)(NavScan_LinkY() - y), back_x = 0, back_y = 0;
  if (a == 0x2A || a == 0x2B) {  // sideways, towards the cliff
    back_x = IsWall(TileAt(x + 8, y)) ? -8 : IsWall(TileAt(x - 8, y)) ? 8 : dx < 0 ? -8 : 8;
    *key = back_x < 0 ? 1 : 2;
  } else {
    back_y = a == 0x28 || a == 0x2C || a == 0x2E ? 8 : -8;  // up the screen, or down it
    if (player_is_indoors) back_y = dy > 0 ? 8 : -8;        // indoors 0x28 is both
    *key = back_y < 0 ? 3 : 4;
  }
  if (back_x * dx < 0 || back_y * dy < 0)
    return false;
  int steps = 0;
  do x += back_x, y += back_y; while (IsLedge(a = TileAt(x, y)) && ++steps < 3);
  return OnLinksLevel(x, y);
}

// Stairs between two heights on one screen. Outdoors and for 0x1D to 0x1F the upper end is the one further
// up the screen; for 0x3D to 0x3F, into a sunken floor, it is the lower one on the screen.
static uint8 StepsCue(uint8 a, int y) {
  bool north = y < NavScan_LinkY(), top_is_north = a < 0x3D;
  return north == top_is_north ? kCue_StairsUp : kCue_StairsDown;
}

static uint8 IndoorTileCue(uint8 a, int y, uint8 *key) {
  if (a >= 0x58 && a <= 0x5D) {
    *key = a;
    return dung_chest_locations[a - 0x58] & 0x8000 ? kCue_None : kCue_Chest;  // the bit: a big key's lock
  }
  if (a >= 0x70 && a <= 0x7F)  // a pot, a block to push or a peg. Only a pot can be told by its look
    return (dung_replacement_tile_state[a & 15] & 0xf0f0) == 0x1010 ? kCue_Pot : kCue_None;
  if (a >= 0x30 && a <= 0x37) {
    *key = a;
    return a & 4 ? kCue_StairsDown : kCue_StairsUp;  // as the game picks the sound of climbing them
  }
  if (a >= 0xC0 && a <= 0xCF) { *key = a; return kCue_Torch; }
  if (a >= 0x80 && a <= 0xAF) {
    *key = 1 + (a & 1);  // 1: in a north or south wall, 2: west or east
    return kCue_Door;
  }
  if (a >= 0xB0 && a <= 0xBD) return kCue_Pit;
  if (a >= 0xF0) {
    int type = door_type_and_slot[a & 15] & 0xfe;  // walls that a bomb or a dash opens aren't doors to look at
    return type >= kDoorType_BreakableWall && type <= kDoorType_LgExplosion ? kCue_None : kCue_Door;
  }
  switch (a) {
  case 0x1D: case 0x1E: case 0x1F: case 0x3D: case 0x3E: case 0x3F: return StepsCue(a, y);
  case 0x23: case 0x24: case 0x3A: case 0x3B: return kCue_Switch;
  case 0x60: return kCue_Rupee;
  case 0x63: return kCue_Chest;
  }
  return kCue_None;
}

static uint8 TileCue(int x, int y, uint8 *key) {
  uint8 a = TileAt(x, y);
  *key = 0;
  switch (a) {
  case 0x08: return kCue_Water;
  case 0x20: return kCue_Pit;
  case 0x50: case 0x51: return kCue_Bush;
  case 0x52: case 0x53: case 0x55: case 0x56: case 0x57: return kCue_Rock;
  case 0x54: return kCue_Sign;
  }
  if (IsLedge(a)) return CanJump(a, x, y, key) ? kCue_Ledge : kCue_None;
  if (player_is_indoors) return IndoorTileCue(a, y, key);
  return a == 0x22 ? StepsCue(a, y) : kCue_None;
}

// Furniture that hides a way out until it is pushed aside: the throne room's ornament (sprite 0xEE) and the
// Sanctuary's cupboard. A player who can see doesn't know what is behind it, so it mustn't be told. *w, *h: its size.
static bool IsScreen(int k, int *w, int *h) {
  *w = sprite_type[k] == 0xEE ? 48 : 32, *h = 32;
  return player_is_indoors && sprite_state[k] >= 9 && (sprite_type[k] == 0xEE || sprite_type[k] == 0x73 && sprite_E[k] == 2);
}
static bool Hidden(int x, int y) {
  for (int k = 0, w, h; k < 16; k++)
    if (IsScreen(k, &w, &h)) {
      int dx = (int16)(x - Sprite_GetX(k)), dy = (int16)(y - Sprite_GetY(k));
      if (dx >= 0 && dx < w && dy >= -40 && dy < h) return true;
    }
  return false;
}

// What NavScan_WholePlace is for: things to go to, and stairs only if they lead to another room.
static uint8 WholePlaceCue(int x, int y, uint8 *key) {
  uint8 a = TileAt(x, y);
  if (IsLedge(a)) return kCue_None;  // CanJump knows only the screen
  if (a == 0x4B) return kThing_Warp;
  if (player_is_indoors && a >= 0x70 && a <= 0x7F) {  // each has its own attribute, so they aren't joined
    int what = dung_replacement_tile_state[a & 15] & 0xf0f0;
    *key = a;
    return what == 0x1010 ? kCue_Pot : what == 0x4040 ? kThing_Peg : kCue_None;  // a block to push looks like any other
  }
  uint8 cue = TileCue(x, y, key);
  switch (cue) {
  case kCue_StairsUp: case kCue_StairsDown: return *key ? cue : kCue_None;
  case kCue_Door: case kCue_Chest: case kCue_Sign: case kCue_Torch: case kCue_Switch: case kCue_Rupee: return cue;
  }
  return kCue_None;
}

// Joins touching tiles of one kind into one thing.
static int ScanTiles(NavThing *out, int n, int max) {
  static uint8 cue[kMaxTiles][kMaxTiles], key[kMaxTiles][kMaxTiles];
  static uint16 todo[kMaxTiles * kMaxTiles];
  int left = s_left, top = s_top;
  if (!s_whole) FindLevel();
  for (int r = 0; r < s_rows; r++)
    for (int c = 0; c < s_cols; c++) {
      int x = left + c * 8 + 4, y = top + r * 8 + 4;
      cue[r][c] = s_whole ? WholePlaceCue(x, y, &key[r][c]) : NavScan_CanSee(x, y) ? TileCue(x, y, &key[r][c]) : kCue_None;
    }
  int link_x = NavScan_LinkX(), link_y = NavScan_LinkY();
  for (int start = 0; start < s_rows * kMaxTiles && n < max; start++) {
    if (start % kMaxTiles >= s_cols) continue;
    uint8 what = cue[start / kMaxTiles][start % kMaxTiles], which = key[start / kMaxTiles][start % kMaxTiles];
    if (!what) continue;
    int count = 0, best = 0x7fffffff, near_x = 0, near_y = 0, todos = 0;
    bool open = false;  // floor beside it
    int min_x = 0x7fff, max_x = -0x7fff, min_y = 0x7fff, max_y = -0x7fff;
    todo[todos++] = start;
    cue[start / kMaxTiles][start % kMaxTiles] = kCue_None;
    while (todos) {
      int r = todo[--todos] / kMaxTiles, c = todo[todos] % kMaxTiles, x = left + c * 8 + 4, y = top + r * 8 + 4;
      int dx = (int16)(x - link_x), dy = (int16)(y - link_y), d = dx * dx + dy * dy;
      count++;
      min_x = IntMin(min_x, dx), max_x = IntMax(max_x, dx), min_y = IntMin(min_y, dy), max_y = IntMax(max_y, dy);
      if (d < best) best = d, near_x = x, near_y = y;
      for (int i = 0; what == kCue_Pit && !open && i < 4; i++) {
        uint8 a = TileAt(x + (i == 0 ? -8 : i == 1 ? 8 : 0), y + (i == 2 ? -8 : i == 3 ? 8 : 0));
        open = !IsWall(a) && a != TileAt(x, y);
      }
      for (int r2 = IntMax(r - 1, 0); r2 <= IntMin(r + 1, s_rows - 1); r2++)
        for (int c2 = IntMax(c - 1, 0); c2 <= IntMin(c + 1, s_cols - 1); c2++)
          if (cue[r2][c2] == what && key[r2][c2] == which) {
            cue[r2][c2] = kCue_None;
            todo[todos++] = r2 * kMaxTiles + c2;
          }
    }
    bool steps = !which && (what == kCue_StairsUp || what == kCue_StairsDown);
    if (what == kCue_Pit && !open || steps && !player_is_indoors && count < 8)
      continue;  // a hole walled in on all sides; the step in a house's doorway
    int x = link_x + (min_x + max_x) / 2, y = link_y + (min_y + max_y) / 2;
    int half_w = (max_x - min_x) / 2 + 4, half_h = (max_y - min_y) / 2 + 4;
    if (what == kCue_Door && which || steps) {  // the near end, and the middle of its width
      if (which == 2) x = near_x, half_w = 4; else y = near_y, half_h = 4;
    } else if (count > 6 && what != kCue_Door && what != kCue_Chest && what != kCue_StairsUp && what != kCue_StairsDown) {
      x = near_x, y = near_y, half_w = half_h = 4;
    }
    if (what == kCue_Door && Hidden(x, y)) continue;
    NavThing t = {what, which, x, y, IntMin(half_w, 255), IntMin(half_h, 255)};
    t.tiles = IntMin(count, 255);
    t.x0 = link_x + min_x, t.x1 = link_x + max_x, t.y0 = link_y + min_y, t.y1 = link_y + max_y;
    t.floor = s_floor;
    t.id = kNavNoId;
    out[n++] = t;
  }
  return n;
}

// ---------------------------------------------------------------------------
// Ways in, outdoors

// A door drawn at this place in the map: one Link can walk into, or one that opens as he reaches it
// (Overworld_UseEntrance, src/overworld.c). A closed cave or a hidden stair isn't drawn as one yet.
static bool DoorDrawnAt(int pos) {
  const uint16 *map8 = GetMap16toMap8Table();
  const uint16 *a = map8 + overworld_tileattr[pos >> 1] * 4, *b = map8 + overworld_tileattr[(pos >> 1) + 1] * 4;
  if (LookupInOwEntranceTab(b[2] & 0x1ff, b[3] & 0x1ff))
    return true;
  uint16 l = a[1] & 0x41ff, r = b[0] & 0x41ff;
  return l == 0xE9 || l == 0x149 || l == 0x169 || r == 0x40E9 || r == 0x4149 || r == 0x4169;
}

static int ScanEntrances(NavThing *out, int n, int max) {
  for (int i = 0; i < kOverworld_Entrance_Pos_SIZE / 2 && n < max; i++) {
    if (kOverworld_Entrance_Area[i] != overworld_area_index) continue;
    int pos = kOverworld_Entrance_Pos[i];
    // The place in the table is the lintel, two tiles wide; the opening is just below it.
    int x = ((pos & 0x7e) << 3) + overworld_offset_base_x * 8 + 16, y = ((pos & 0x1f80) >> 3) + overworld_offset_base_y + 24;
    if ((s_whole || InView(x, y)) && DoorDrawnAt(pos)) {
      NavThing t = {kCue_Door, i + 1, x, y, 16, 8};
      t.id = kNavNoId;
      out[n++] = t;
    }
  }
  return n;
}

// ---------------------------------------------------------------------------
// Sprites: people, enemies, things to pick up

// By sprite_type (the names: docs/NAVIGATION_DATA.md, appendix). Types that aren't here have no sound:
// bosses, shots, and parts of the scenery. Medusas (0xC5) and four-way shooters (0xC6) draw nothing: what
// is on screen is a statue in the wall, and a player can't tell by looking which statues shoot.
static const uint8 kSpriteCues[256] = {
  [0x00] = kCue_Raven, [0x01] = kCue_Vulture, [0x02] = kCue_StalfosHead,
  [0x04] = kCue_Switch, [0x05] = kCue_Switch, [0x06] = kCue_Switch, [0x07] = kCue_Switch,
  [0x08] = kCue_Octorok, [0x0A] = kCue_Octorok, [0x0B] = kCue_Cucco, [0x0D] = kCue_Buzzblob,
  [0x0E] = kCue_Snapdragon, [0x0F] = kCue_Octoballoon, [0x10] = kCue_Octoballoon, [0x11] = kCue_Hinox,
  [0x12] = kCue_Moblin, [0x13] = kCue_MiniHelmasaur, [0x15] = kCue_Antifairy, [0x16] = kCue_Person,
  [0x17] = kCue_Hoarder, [0x18] = kCue_MiniMoldorm, [0x19] = kCue_Poe, [0x1A] = kCue_Person,
  [0x1E] = kCue_Switch, [0x1F] = kCue_Person, [0x20] = kCue_Sluggula, [0x21] = kCue_Switch,
  [0x22] = kCue_Ropa, [0x23] = kCue_Bari, [0x24] = kCue_Bari, [0x26] = kCue_HardhatBeetle,
  [0x27] = kCue_Deadrock, [0x28] = kCue_Person, [0x29] = kCue_Person, [0x2A] = kCue_Person,
  [0x2B] = kCue_Person, [0x2C] = kCue_Person, [0x2E] = kCue_Person,
  [0x2F] = kCue_Person, [0x30] = kCue_Person, [0x31] = kCue_Person, [0x32] = kCue_Person,
  [0x34] = kCue_Person, [0x35] = kCue_Person, [0x36] = kCue_Person, [0x39] = kCue_Person,
  [0x3B] = kCue_Item, [0x3C] = kCue_Person, [0x3D] = kCue_Person, [0x3E] = kCue_Hoarder,
  [0x3F] = kCue_Person, [0x41] = kCue_SwordGuard, [0x42] = kCue_SwordGuard, [0x43] = kCue_SpearGuard,
  [0x44] = kCue_SwordGuard, [0x45] = kCue_SpearGuard, [0x46] = kCue_ArcherGuard, [0x47] = kCue_BushGuard,
  [0x48] = kCue_JavelinGuard, [0x49] = kCue_BushGuard, [0x4A] = kCue_BombGuard, [0x4B] = kCue_KnifeGuard,
  [0x4C] = kCue_Geldman, [0x4D] = kCue_Toppo, [0x4E] = kCue_Popo, [0x4F] = kCue_Popo,
  [0x51] = kCue_Armos, [0x55] = kCue_Zora, [0x56] = kCue_WalkingZora, [0x58] = kCue_Crab,
  [0x5B] = kCue_Spark, [0x5C] = kCue_Spark, [0x5D] = kCue_Roller, [0x5E] = kCue_Roller,
  [0x5F] = kCue_Roller, [0x60] = kCue_Roller, [0x61] = kCue_Beamos, [0x62] = kCue_Item,
  [0x64] = kCue_FireDebirando, [0x65] = kCue_Person, [0x66] = kCue_WallCannon, [0x67] = kCue_WallCannon,
  [0x68] = kCue_WallCannon, [0x69] = kCue_WallCannon, [0x6A] = kCue_BallAndChainGuard,
  [0x6B] = kCue_CannonGuard, [0x6D] = kCue_Rat, [0x6E] = kCue_Rope, [0x6F] = kCue_Keese,
  [0x71] = kCue_Leever, [0x73] = kCue_Person, [0x74] = kCue_Person, [0x75] = kCue_Person,
  [0x76] = kCue_Person, [0x77] = kCue_Antifairy, [0x78] = kCue_Person, [0x79] = kCue_Bee,
  [0x7C] = kCue_GreenStalfos, [0x7D] = kCue_BigSpike, [0x7E] = kCue_FireBar, [0x7F] = kCue_FireBar,
  [0x80] = kCue_FireSnake, [0x81] = kCue_Hover, [0x82] = kCue_AntifairyCircle, [0x83] = kCue_Eyegore,
  [0x84] = kCue_Eyegore, [0x85] = kCue_YellowStalfos, [0x86] = kCue_Kodongo, [0x8A] = kCue_SpikeBlock,
  [0x8B] = kCue_Gibdo, [0x8E] = kCue_Terrorpin, [0x8F] = kCue_Zol, [0x90] = kCue_Wallmaster,
  [0x91] = kCue_StalfosKnight, [0x93] = kCue_Bumper, [0x94] = kCue_Pirogusu, [0x95] = kCue_LaserEye,
  [0x96] = kCue_LaserEye, [0x97] = kCue_LaserEye, [0x98] = kCue_LaserEye, [0x99] = kCue_Pengator,
  [0x9A] = kCue_Kyameron, [0x9B] = kCue_Wizzrobe, [0x9C] = kCue_Zoro, [0x9D] = kCue_Babasu,
  [0xA1] = kCue_Freezor, [0xA4] = kCue_FallingIce, [0xA5] = kCue_RedZazak, [0xA6] = kCue_RedZazak,
  [0xA7] = kCue_Stalfos, [0xA8] = kCue_Zirro, [0xA9] = kCue_Zirro, [0xAA] = kCue_Pikit,
  [0xAB] = kCue_Person, [0xAC] = kCue_Item, [0xAD] = kCue_Person, [0xB3] = kCue_Sign,
  [0xB4] = kCue_Chest, [0xB5] = kCue_Person, [0xB6] = kCue_Person, [0xB7] = kCue_Person,
  [0xB9] = kCue_Person, [0xBB] = kCue_Person, [0xBC] = kCue_Person, [0xC2] = kCue_Boulder,
  [0xC3] = kCue_Gibo, [0xC4] = kCue_Thief,
  [0xC7] = kCue_Pokey, [0xC9] = kCue_Tektite, [0xCA] = kCue_ChainChomp, [0xCF] = kCue_Swamola,
  [0xD0] = kCue_Lynel, [0xD3] = kCue_Stal, [0xD4] = kCue_LandMine, [0xD5] = kCue_Person,
  [0xD8] = kCue_Heart, [0xD9] = kCue_Rupee, [0xDA] = kCue_Rupee, [0xDB] = kCue_Rupee,
  [0xDC] = kCue_Bombs, [0xDD] = kCue_Bombs, [0xDE] = kCue_Bombs, [0xDF] = kCue_Magic,
  [0xE0] = kCue_Magic, [0xE1] = kCue_Arrows, [0xE2] = kCue_Arrows, [0xE3] = kCue_Item,
  [0xE4] = kCue_Key, [0xE5] = kCue_Key, [0xE6] = kCue_Item, [0xE7] = kCue_Item, [0xE8] = kCue_Item,
  [0xE9] = kCue_Person, [0xEA] = kCue_Item, [0xEB] = kCue_Item, [0xF2] = kCue_Sign,
};

// The sound of sprite k as it is now. Some types are several things, some are the shots of the enemy of
// that type, and some hide; each test is the one its own code draws or moves it by (src/sprite_main.c).
static uint8 SpriteCue(int k) {
  uint8 type = sprite_type[k], state = sprite_ai_state[k];
  if ((type >= 0xD8 && type <= 0xE6 || type == 0x79 || type == 0xAC) && sprite_E[k])
    return kCue_None;  // hidden in a tree or under a rock until Link shakes it out
  switch (type) {
  case 0x17: return state ? kCue_Hoarder : kCue_Bush;  // still under its bush
  case 0x3E: return state ? kCue_Hoarder : kCue_Rock;
  case 0x3B: return sprite_graphics[k] == 0 ? kCue_Item : sprite_graphics[k] == 1 ? kCue_Key : kCue_None;  // else the lumberjacks' tree
  case 0x1A: if (sprite_subtype2[k] == 1) return kCue_None; break;    // a smith's spark
  case 0x2E: if (sprite_head_dir[k]) return kCue_None; break;         // a note of the flute
  case 0x31: if (sprite_subtype2[k]) return kCue_None; break;         // not drawn
  case 0x47: case 0x49: if (state == 0) return kCue_None; break;      // in the bush
  case 0x51: case 0xD3: if (state == 0) return kCue_None; break;      // still a statue, still a rock
  case 0x61: if (sprite_C[k]) return kCue_None; break;                // its laser
  case 0x95: case 0x96: case 0x97: case 0x98: if (sprite_A[k]) return kCue_None; break;
  case 0xB9: if (sprite_subtype2[k] == 1) return kCue_None; break;    // the marks over his head
  case 0xF2: if (sprite_subtype2[k]) return kCue_None; break;         // dust
  case 0x4C: if (state < 2) return kCue_None; break;   // under the sand
  case 0x4D: case 0x64: case 0x71: case 0x8F: case 0x9A: case 0x9B: case 0xCF:
    if (state == 0 || state >= 0x80) return kCue_None;  // hidden, or a Swamola's ripples
    if (type == 0x9B && sprite_C[k]) return kCue_None;  // its beam
    break;
  case 0x55: if (sprite_E[k] || state == 0) return kCue_None; break;  // a fireball, or under water
  case 0x56: if (sprite_B[k] == 0) return kCue_None; break;
  case 0x65: if (sprite_A[k]) return kCue_None; break;                // the archery game's targets
  case 0x73: if (sprite_E[k] == 2) return kCue_None; break;           // the Sanctuary's cupboard
  case 0x83: case 0x84: return sprite_B[k] ? kCue_RedGoriya : kCue_Eyegore;
  case 0x94: if (sprite_E[k]) return kCue_None; break;                // a tile that flies at Link
  case 0x9C: case 0x9D:
    if (sprite_E[k]) return kCue_Zoro;
    return sprite_graphics[k] == 0xff ? kCue_None : kCue_Babasu;
  case 0xA4: if (!sprite_C[k]) return kCue_None; break;               // what drops the ice
  case 0xA5: case 0xA6: if (sprite_B[k]) return kCue_None; break;     // a flame
  case 0xA7: if (sprite_A[k]) return kCue_None; break;                // a bone
  case 0xA8: case 0xA9: if (sprite_A[k]) return kCue_None; break;     // a bomb
  case 0xB5: return sprite_subtype2[k] == 0 ? kCue_Person : sprite_subtype2[k] < 3 ? kCue_Item : kCue_None;
  case 0xBB: return sprite_subtype2[k] < 7 ? kCue_Person : kCue_Item;
  case 0xE9: return sprite_subtype2[k] == 0 ? kCue_Person : kCue_Item;
  }
  return kSpriteCues[type];
}

int NavScan_InTheWay(NavThing *out, int max) {
  int n = 0;
  for (int k = 0, w, h; k < 16 && n < max; k++) {
    if (sprite_state[k] < 9) continue;
    uint8 type = sprite_type[k], cue = SpriteCue(k);
    bool screen = IsScreen(k, &w, &h);
    if (!screen) w = h = type == 0xBA ? 32 : 16;
    if (!screen && cue != kCue_Person && cue != kCue_Chest && cue != kCue_Sign && type != 0x1C && type != 0x1E && type != 0x21 && type != 0xBA &&
        !(cue == kCue_Item && (type == 0xB5 || type == 0xBB || type == 0xE9))) continue;
    NavThing t = {cue, k + 1, Sprite_GetX(k) + w / 2, Sprite_GetY(k) + h / 2, w / 2, h / 2};
    t.moves = true, t.floor = sprite_floor[k] != 0;
    out[n++] = t;
  }
  return n;
}

// What a sprite the game has yet to make will be, outdoors, or kCue_None if it will be hidden or won't stay: each test
// is the one its own code makes when it is made (kSpritePrep_Main, src/sprite_main.c). Checked against that code for
// all of them (docs/NAVIGATION_DATA.md, section 4.4).
static uint8 ExpectedCue(uint8 type) {
  uint8 event = save_ow_event_info[overworld_screen_index & 0xff];
  if (type >= 0xD8 && type <= 0xE6 || type == 0xAC) return kCue_None;  // in a tree until Link shakes it out
  switch (type) {
  case 0x1A: if (savegame_is_darkworld & 0x40 && (sram_progress_indicator_3 & 0x20 || follower_indicator)) return kCue_None; break;
  case 0x2E: if (!(savegame_is_darkworld & 0x40) && link_item_flute >= 2) return kCue_None; break;
  case 0x39: if (follower_indicator == 9) return kCue_None; break;
  case 0x3B: return kCue_None;  // the lumberjacks' tree
  case 0x62: if (event & 0x40) return kCue_None; break;
  case 0xB4: if (follower_indicator == 12 || (sram_progress_indicator_3 & 0x30) != 0x20) return kCue_None; break;
  case 0xB6: if (event & 0x20) return kCue_None; break;
  case 0xE7: if (link_item_mushroom >= 2) return kCue_None; break;
  case 0xEB: if (event & 0x40 || overworld_screen_index == 0x3b && !(event & 0x20)) return kCue_None; break;
  }
  return kSpriteCues[type];
}

// The sprite in slot k as a thing, wherever it is. False if there is none, or it is hidden.
static bool SpriteThing(int k, NavThing *out) {
  if (sprite_state[k] < 8 || sprite_state[k] == 8 && player_is_indoors) return false;  // gone, going, or not yet placed
  NavThing t = {sprite_state[k] == 8 ? ExpectedCue(sprite_type[k]) : SpriteCue(k), k + 1, Sprite_GetX(k) + 8, Sprite_GetY(k) + 8, 8, 8};
  if (!t.cue) return false;
  t.moves = true;
  t.floor = sprite_floor[k] != 0;
  t.id = !player_is_indoors ? sprite_N_word[k] : sprite_N[k] == 0xff ? kNavNoId : sprite_N[k];
  *out = t;
  return true;
}

static int ScanSprites(NavThing *out, int n) {
  for (int k = 0; k < 16 && n < kNavMax; k++) {
    NavThing t;
    if (sprite_state[k] < 9 || !SpriteThing(k, &t)) continue;
    int drawn_y = t.y - (sprite_z[k] < 0x80 ? sprite_z[k] : 0);
    if (InView(t.x, drawn_y) && (Lit(t.x, drawn_y) || Shines(k))) out[n++] = t;
  }
  return n;
}

// Outdoors the game makes a sprite only when its place comes near the screen, and takes it away again when it is far
// off. Until then it is an entry in the area's own list, one byte for each square. block: which square.
enum { kBlocks = 0x1000 };
static bool WaitingThing(int block, NavThing *out) {
  int type = sprite_where_in_overworld[block] - 1;
  if (type < 0 || type >= 0xF3 || overworld_sprite_was_loaded[block >> 3] & 0x80 >> (block & 7)) return false;
  int x = (block >> 8 & 3) * 256 + (block & 15) * 16, y = (block >> 10) * 256 + (block & 0xf0);
  if (x >= sprcoll_x_size || y >= sprcoll_y_size) return false;
  NavThing t = {ExpectedCue(type), 0, sprcoll_x_base + x + 8, sprcoll_y_base + y + 8, 8, 8};
  t.moves = true, t.id = block;
  *out = t;
  return t.cue != kCue_None;
}

// Of the sprites, those to go to; the rest are enemies.
static bool ToGoTo(int cue) {
  switch (cue) {
  case kCue_Person: case kCue_Chest: case kCue_Sign: case kCue_Switch: case kCue_Rupee: case kCue_Key: case kCue_Item:
  case kCue_Heart: case kCue_Magic: case kCue_Bombs: case kCue_Arrows:
    return true;
  }
  return false;
}

int NavScan_PlaceSprites(NavThing *out, int max) {
  int n = 0;
  for (int k = 0; k < 16 && n < max; k++) n += SpriteThing(k, &out[n]) && ToGoTo(out[n].cue);
  for (int b = 0; !player_is_indoors && b < kBlocks && n < max; b++)
    if (sprite_where_in_overworld[b]) n += WaitingThing(b, &out[n]) && ToGoTo(out[n].cue);
  return n;
}

bool NavScan_SameSprite(const NavThing *a, const NavThing *b) {
  return a->moves && b->moves && a->cue == b->cue && a->id == b->id && (a->id != kNavNoId || a->key == b->key);
}

bool NavScan_Follow(NavThing *t) {
  NavThing now;
  for (int k = 0; k < 16; k++)
    if (SpriteThing(k, &now) && NavScan_SameSprite(&now, t)) { *t = now; return true; }
  if (player_is_indoors) return false;
  if (t->id < kBlocks && WaitingThing(t->id, &now) && now.cue == t->cue) { *t = now; return true; }
  // It has just been made, but as a new sprite in its place, as the man under the bridge is.
  for (int k = 0; !t->key && k < 16; k++)
    if (SpriteThing(k, &now) && now.cue == t->cue && abs((int16)(now.x - t->x)) <= 24 && abs((int16)(now.y - t->y)) <= 24) { *t = now; return true; }
  return false;
}

int NavScan(NavThing out[kNavMax]) {
  s_whole = false;
  s_floor = link_is_on_lower_level != 0;
  s_left = BG2HOFS_copy2 & ~7, s_top = BG2VOFS_copy2 & ~7;
  s_rows = kViewHeight / 8 + 1, s_cols = kViewWidth / 8 + 1;
  int n = ScanSprites(out, 0);
  if (!player_is_indoors)
    n = ScanEntrances(out, n, kNavMax);
  return ScanTiles(out, n, kNavMax);
}

// ---------------------------------------------------------------------------
// The whole area or room

NavPlace NavScan_Place(void) {
  if (player_is_indoors) {
    NavPlace p = {0, link_x_coord & ~511, link_y_coord & ~511, 512};
    p.id = 0x100 + IntMin((p.y >> 9) * 16 + (p.x >> 9 & 15), kNavPlaces - 0x101);
    return p;
  }
  NavPlace p = {overworld_screen_index & 0xff, overworld_offset_base_x * 8, overworld_offset_base_y, 512};
  if (overworld_right_bottom_bound_for_scroll > 0x200) p.size = 1024;
  return p;
}

int NavScan_ToClear(NavThing *out, int max) {
  int n = 0;
  if (player_is_indoors) return 0;
  NavPlace p = NavScan_Place();
  for (int y = p.y; y < p.y + p.size; y += 16)
    for (int x = p.x; x < p.x + p.size && n < max; x += 16) {
      uint8 a = NavScan_Tile(x + 4, y + 4, 0);
      if (a < 0x50 || a > 0x57 || a == 0x54) continue;
      NavThing t = {a <= 0x51 ? kCue_Bush : kCue_Rock, a, x + 8, y + 8, 8, 8};
      t.tiles = 4, t.id = kNavNoId;
      t.x0 = x + 4, t.x1 = x + 12, t.y0 = y + 4, t.y1 = y + 12;
      out[n++] = t;
    }
  return n;
}

// Where the outdoor secrets that change the map are, from the game's own list. kind: 0x84 is a rock over stairs.
static bool Secret(int kind, int x, int y, int by) {
  NavPlace p = NavScan_Place();
  if (p.id >= 0x80) return false;
  for (const uint8 *s = kOverworldSecrets + kOverworldSecrets_Offs[p.id]; *(const uint16 *)s != 0xffff; s += 3) {
    int at = *(const uint16 *)s & 0x7fff;
    if (s[2] >= 0x80 && (!kind || s[2] == kind) && abs(p.x + ((at & 0x7f) << 3) + 16 - x) <= by && abs(p.y + (at >> 7 << 4) + 16 - y) <= by) return true;
  }
  return false;
}

bool NavScan_DoorPlace(const NavThing *t, int *x, int *y) {
  *x = t->tiles ? (t->x0 + t->x1) / 2 : t->x, *y = t->tiles ? (t->y0 + t->y1) / 2 : t->y;
  if (!player_is_indoors) return Secret(0, *x, *y, 32);
  NavPlace p = NavScan_Place();
  int best = 48, type = 0, at_x = *x, at_y = *y;
  for (int i = 0; i < 16; i++) {
    int at = dung_door_tilemap_address[i] >> 1 & 0xfff;
    if (!dung_door_tilemap_address[i]) continue;
    bool upright = (dung_door_direction[i] & 0xff) < 4;  // 0 up, 2 down, 4 left, 6 right: four tiles by three
    int dx = p.x + (at & 63) * 8 + (upright ? 16 : 12), dy = p.y + (at >> 6) * 8 + (upright ? 12 : 16);
    int away = IntMax(abs(dx - at_x), abs(dy - at_y));
    if (away < best) best = away, *x = dx, *y = dy, type = door_type_and_slot[i] & 0xfe;
  }
  return type >= kDoorType_BreakableWall && type <= kDoorType_LgExplosion;
}

int NavScan_GoneForGood(NavThing *out, int max) {
  int n = 0;
  NavPlace p = NavScan_Place();
  for (int i = 0; player_is_indoors && i < dung_num_chests_x2 >> 1 && i < 6 && n < max; i++) {
    if (dung_chest_locations[i]) continue;
    NavThing t = {kCue_Chest, 0x58 + i, p.x, p.y, 8, 8};
    t.tiles = 4, t.id = kNavNoId;
    out[n++] = t;
  }
  if (player_is_indoors || p.id >= 0x80 || !(save_ow_event_info[p.id] & 0x20)) return n;
  for (const uint8 *s = kOverworldSecrets + kOverworldSecrets_Offs[p.id]; *(const uint16 *)s != 0xffff && n < max; s += 3) {
    int at = *(const uint16 *)s & 0x7fff, x = p.x + ((at & 0x7f) << 3), y = p.y + (at >> 7 << 4);
    if (s[2] != 0x84) continue;
    NavThing t = {kCue_Rock, 0x55, x + 8, y + 8, 8, 8};
    t.tiles = 4, t.id = kNavNoId;
    t.x0 = x + 4, t.x1 = x + 12, t.y0 = y + 4, t.y1 = y + 12;
    out[n++] = t;
  }
  return n;
}

bool NavScan_LargeRock(const NavThing *t) { return t->cue == kCue_Rock && (t->key == 0x55 || t->key == 0x56); }

bool NavScan_StillThere(const NavThing *t) {
  if (t->moves || !t->tiles) return true;
  uint8 key;
  s_floor = t->floor;
  if (t->cue >= kCue_Count) return WholePlaceCue(t->x, t->y, &key) == t->cue;
  if (t->cue == kCue_Rupee)  // one tile wide: the next may belong to another
    return TileCue(t->x, t->y - 4, &key) == kCue_Rupee || TileCue(t->x, t->y + 4, &key) == kCue_Rupee;
  for (int i = 0; i < 4; i++)  // any tile of its middle
    if (TileCue(t->x - 4 + (i & 1) * 8, t->y - 4 + (i >> 1) * 8, &key) == t->cue) return true;
  return false;
}

int NavScan_Openings(NavThing *out, int max) {
  if (player_is_indoors) return 0;
  s_whole = true;
  int n = ScanEntrances(out, 0, max);
  s_whole = false;
  return n;
}

int NavScan_WholePlace(NavThing *out, int max) {
  NavPlace p = NavScan_Place();
  s_whole = true;
  s_left = p.x, s_top = p.y;
  s_rows = s_cols = p.size / 8;
  s_floor = link_is_on_lower_level != 0;
  int n = player_is_indoors ? 0 : ScanEntrances(out, 0, max);
  n = ScanTiles(out, n, max);
  if (player_is_indoors) {  // the other floor level; what is in both tables is one thing
    s_floor = !s_floor;
    int all = ScanTiles(out, n, max), kept = n;
    for (int i = n; i < all; i++) {
      bool twice = false;
      for (int j = 0; j < n && !twice; j++)
        twice = out[i].cue == out[j].cue && (out[i].cue != kCue_Pot && out[i].cue != kThing_Peg || out[i].key == out[j].key) && abs((int16)(out[i].x - out[j].x)) <= 24 && abs((int16)(out[i].y - out[j].y)) <= 24;
      if (!twice) out[kept++] = out[i];
    }
    n = kept;
  }
  s_whole = false;
  return n;
}
