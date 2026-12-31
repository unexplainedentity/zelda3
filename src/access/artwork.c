// Accessibility mod: what a solid piece of a room's background is, by the way it is drawn: a statue, a table, a railing.
//
// The game keeps no names, and once a room is drawn it no longer knows which of the room's things a tile came from. The table
// was made by drawing every room with the game's own code and noting it (tools/artwork/README.md). What each thing looks like
// was settled from the code and from pictures, and the words are the owner's (docs/ARTWORK_NAMES.md). A thing that can be
// pushed, bombed or pulled is called what others that look like it are, so that nothing is given away.
//
// This file only READS game memory.
#include "artwork.h"
#include "../types.h"
#include "../variables.h"

enum {
  kArt_Wall, kArt_Railing, kArt_LowWall, kArt_Block, kArt_LargeBlock, kArt_BlueBlock, kArt_OrangeBlock, kArt_Peg, kArt_Torch,
  kArt_KnightStatue, kArt_StoneFace, kArt_GoldenStand, kArt_Pillar, kArt_HollowStatue, kArt_StoneHead, kArt_Grating,
  kArt_PipeOpening, kArt_HoleInTheWall, kArt_BarredGate, kArt_Platform, kArt_GoldenAltar, kArt_GreenAltar, kArt_IceCrystal,
  kArt_RockMound, kArt_Table, kArt_Stool, kArt_Counter, kArt_Shelf, kArt_Bookshelf, kArt_Barrel, kArt_Bed, kArt_Fireplace,
  kArt_Stove, kArt_WaterTrough, kArt_Cage, kArt_ToolRack, kArt_Furnace, kArt_Anvil, kArt_Stairs, kArt_OpenChest, kArt_Chest, kArt_Ladder, kArt_Dam, kArt_RedCurtain, kArt_CrystalBallTable,
  kArt_Pew, kArt_RockPile, kArt_WhitePedestal, kArt_StumpTable, kArt_OneEyedStatue, kArt_TongueStatue, kArt_TurtleStatue,
  kArt_BeastStatue, kArt_Throne, kArt_Fountain, kArt_Count
};
static const char *const kWords[kArt_Count] = {
  [kArt_Wall] = "Wall", [kArt_Railing] = "Railing", [kArt_LowWall] = "Low wall", [kArt_Block] = "Block",
  [kArt_LargeBlock] = "Large block", [kArt_BlueBlock] = "Blue block", [kArt_OrangeBlock] = "Orange block",
  [kArt_Peg] = "Peg", [kArt_Torch] = "Torch", [kArt_KnightStatue] = "Knight statue", [kArt_StoneFace] = "Stone face",
  [kArt_GoldenStand] = "Golden stand", [kArt_Pillar] = "Pillar", [kArt_HollowStatue] = "Hollow statue",
  [kArt_StoneHead] = "Stone head", [kArt_Grating] = "Grating", [kArt_PipeOpening] = "Pipe opening",
  [kArt_HoleInTheWall] = "Hole in the wall", [kArt_BarredGate] = "Barred gate", [kArt_Platform] = "Platform",
  [kArt_GoldenAltar] = "Golden altar", [kArt_GreenAltar] = "Green altar", [kArt_IceCrystal] = "Ice crystal",
  [kArt_RockMound] = "Rock mound", [kArt_Table] = "Table", [kArt_Stool] = "Stool", [kArt_Counter] = "Counter",
  [kArt_Shelf] = "Shelf", [kArt_Bookshelf] = "Bookshelf", [kArt_Barrel] = "Barrel", [kArt_Bed] = "Bed",
  [kArt_Fireplace] = "Fireplace", [kArt_Stove] = "Stove", [kArt_WaterTrough] = "Water trough", [kArt_Cage] = "Cage",
  [kArt_ToolRack] = "Tool rack", [kArt_Furnace] = "Furnace", [kArt_Anvil] = "Anvil", [kArt_Stairs] = "Stairs", [kArt_OpenChest] = "Open chest", [kArt_Chest] = "Chest", [kArt_Ladder] = "Ladder", [kArt_Dam] = "Dam",
  [kArt_RedCurtain] = "Red curtain",
  [kArt_CrystalBallTable] = "Crystal ball table", [kArt_Pew] = "Pew", [kArt_RockPile] = "Rock pile",
  [kArt_WhitePedestal] = "White pedestal", [kArt_StumpTable] = "Stump table", [kArt_OneEyedStatue] = "One-eyed statue",
  [kArt_TongueStatue] = "Tongue statue", [kArt_TurtleStatue] = "Turtle statue", [kArt_BeastStatue] = "Beast statue",
  [kArt_Throne] = "Throne", [kArt_Fountain] = "Fountain",
};

enum { kEmptyTile = 0x1ec };
typedef struct ArtRow { uint8 set, what; uint16 tile; uint8 count; } ArtRow;
#include "artwork_table.h"

bool Artwork_TooDark(void) { return player_is_indoors && dung_want_lights_out && !dung_num_lit_torches && !hdr_dungeon_dark_with_lantern; }

const char *Artwork_Name(int x, int y, int floor) {
  if (!player_is_indoors) return NULL;
  int at = (y & 0x1f8) << 3 | (x & 0x1f8) >> 3, tile = (floor ? dung_bg1 : dung_bg2)[at] & 0x3ff;
  if (tile == kEmptyTile) tile = (floor ? dung_bg2 : dung_bg1)[at] & 0x3ff;  // the other level shows through
  for (const ArtRow *r = kArtRows; r != kArtRows + countof(kArtRows); r++)
    if (r->set == aux_tile_theme_index && tile >= r->tile && tile < r->tile + r->count) return kWords[r->what];
  return NULL;
}
