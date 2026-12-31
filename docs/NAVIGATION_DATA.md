# Navigation data

Verified against upstream snesrev/zelda3 commit `45a149d8` on 2026-12-07.

This document is the starting point for the mod's navigation, pathfinding and combat work. It explains how the game describes the world to its own code: the tile attribute byte behind every 8 × 8 pixel cell, how Link's movement tests those cells, how sprites (enemies, NPCs, items) and ancillae (Link's projectiles) are stored, and where the overworld and dungeon data for entrances, exits, doors, stairs, holes, chests, secrets and puzzles comes from. Each fact cites `path:line` plus the symbol name at the upstream commit; search for the name if a line has drifted. Anything not confirmed in code is marked "(inferred)". RAM addresses and variable types are in `docs/RAM_MAP.md`. Mod code must only read this state (`CLAUDE.md`, hard rule 1), so each lookup function below is marked read-only or not.

## 1. Coordinates

| Topic | Rule | Source |
|---|---|---|
| World pixels | Link, sprites and ancillae all use absolute 16-bit world coordinates (`link_x_coord`, `Sprite_GetX`, `Ancilla_GetX`). | `src/variables.h:20` `link_x_coord`; `src/sprite.c:512` `Sprite_GetX`; `src/ancilla.c:321` `Ancilla_GetX` |
| Screen | Screen X = world X − `BG2HOFS_copy2`; screen Y = world Y − `BG2VOFS_copy2`; the view is 256 × 224. | `src/sprite.c:1835` `Sprite_PrepOamCoordOrDoubleRet`; `src/ancilla.c:934` `Ancilla_CheckTileCollision_targeted` |
| Dungeon room | Room `r` (0x000–0x13F, 16 rooms per row) occupies X `(r & 0xF) * 0x200` and Y `(r >> 4) * 0x200`, 512 × 512 px. `x & 0x1FF`, `y & 0x1FF` are room-local. | `src/sprite.c:3623` `Dungeon_LoadSprites`; `src/sprite.c:3638` `Dungeon_LoadSingleSprite`; `src/dungeon.c:3670` `Dungeon_LoadHeader` (neighbour checks use ±1 and ±16) |
| Quadrants | A room has four 256 × 256 quadrants; `link_quadrant_x` is 0/1 and `link_quadrant_y` 0/2. Crossing a quadrant edge inside a room is a "subtile" transition (dungeon submodule 1), crossing into another room a "supertile" transition (submodule 2). | `src/dungeon.c:7967` `Dungeon_StartInterRoomTrans_Right`; `src/dungeon.c:401` `kDungeonSubmodules` |
| Overworld area | 64 areas per world in an 8 × 8 grid of 512 × 512 screens. Area `a` starts at (`kOverworld_OffsetBaseX[a]`, `kOverworld_OffsetBaseY[a]`). Large areas are 1024 × 1024 (`kOverworldMapIsSmall`). The Dark World uses the same coordinates with bit `0x40` set in the area id. | `src/overworld.c:15` `kOverworld_OffsetBaseX`; `src/overworld.c:25` `kOverworld_OffsetBaseY`; `src/overworld.c:854` `Overworld_LoadGFXAndScreenSize` |
| Link's reference points | Body box for walls `x+0..x+15`, `y+8..y+23`; "standing" tile `(x+8, y+20)`; tile in front for the A button: up `(x+7, y+6)`, down `(x+7, y+24)`, left `(x−3, y+12)`, right `(x+16, y+12)`. | `src/tile_detect.c:7` `kDetectTiles_tab0`; `src/player.c:5302` `TileDetect_MainHandler`; `src/zelda_rtl.c:48` `kGetBestActionToPerformOnTile_x`; `src/zelda_rtl.c:49` `kGetBestActionToPerformOnTile_y` |

## 2. Tile attributes

Every 8 × 8 cell of the playfield has a one-byte attribute. Indoors the attributes are precomputed into two 4 KiB tables; outdoors they are derived on demand from the map16 tile numbers. `TileDetect_ExecuteInner` (`src/tile_detect.c:256` `TileDetect_ExecuteInner`) is the master switch: it turns an attribute into flag bits that the movement code acts on. It handles all 256 values (its `default:` is `assert(0)`, `src/tile_detect.c:523` `TileDetect_ExecuteInner`). Names in the table come from comments in that function where present.

### 2.1 Value table

"Solid" means the value sets `R14`, which blocks movement. "Indoors"/"outdoors" notes mean the switch tests `is_indoors`.

| Value | Meaning | Effect in `TileDetect_ExecuteInner` and elsewhere | Source |
|---|---|---|---|
| `0x00`, `0x05`–`0x07`, `0x14`–`0x17`, `0x21`, `0x23`–`0x25`, `0x38`–`0x3C`, `0x41`, `0x45`, `0x47`, `0x49`, `0x5E`, `0x5F`, `0x61`, `0x62`, `0x64`–`0x66`, `0xA6`, `0xA7`, `0xBE`, `0xBF`, `0xD0`–`0xEF` | Walkable floor ("NothingOW"). Several have meaning to other code: `0x23`/`0x24` floor switch, `0x38`/`0x39` straight stairs up/down, `0x3A`/`0x3B` star tiles (`0x3B` = star switch), `0x5E`/`0x5F` spiral stairs, `0x62` bombable floor spot, `0x66` lowered crystal peg | Outdoors sets `tiledetect_normal_tiles` | `src/tile_detect.c:262` `TileDetect_ExecuteInner`; switches `src/dungeon.c:4974` `RoomTag_MaybeCheckShutters`, `src/dungeon.c:5006` `RoomTag_CheckForPressedSwitch`; stairs `src/dungeon.c:4302` `Dungeon_DetectStaircase`; `0x62` `src/dungeon.c:5170` `Bomb_CheckForDestructibles`; pegs `src/dungeon.c:4271` `Dungeon_FlipCrystalPegAttribute` |
| `0x01`–`0x03`, `0x26`, `0x43` | Wall ("StandardCollision"). `0x26` is also the top of inter-room stairs and triggers them when walked into | Solid | `src/tile_detect.c:266` `TileDetect_ExecuteInner`; `src/dungeon.c:4302` `Dungeon_DetectStaircase` |
| `0x04` | Indoors wall; outdoors thick grass | Indoors solid, outdoors `tiledetect_thick_grass` | `src/tile_detect.c:276` `TileDetect_ExecuteInner` |
| `0x08` | Deep water | `tiledetect_deepwater` (swim, or hop back without flippers) | `src/tile_detect.c:291` `TileDetect_ExecuteInner`; `src/player.c:4399` `StartMovementCollisionChecks_Y_HandleOutdoors` |
| `0x09` | Shallow water | `tiledetect_shallow_water` (splash sound) | `src/tile_detect.c:294` `TileDetect_ExecuteInner`; `src/player.c:5302` `TileDetect_MainHandler` |
| `0x0A` | Short water ladder | Treated as normal floor | `src/tile_detect.c:297` `TileDetect_ExecuteInner` |
| `0x0B` | Indoors wall; outdoors a deep-water variant (meaning not traced) | Indoors solid, outdoors `tiledetect_deepwater` upper nibble | `src/tile_detect.c:283` `TileDetect_ExecuteInner` |
| `0x0C` | Moving floor overlay ("OverlayMask_0C") | `tiledetect_moving_floor_tiles` | `src/tile_detect.c:300` `TileDetect_ExecuteInner` |
| `0x0D` | Spike floor (damages unless the room's spikes are off) | `tiledetect_spike_floor_and_tile_triggers` upper nibble, unless `flag_block_link_menu` or `dung_savegame_state_bits & 0x8000` | `src/tile_detect.c:303` `TileDetect_ExecuteInner`; damage in `src/player.c:5302` `TileDetect_MainHandler` |
| `0x0E` | Ice ("GanonIce") | `tiledetect_icy_floor` | `src/tile_detect.c:307` `TileDetect_ExecuteInner` |
| `0x0F` | Ice ("PalaceIce") | `tiledetect_icy_floor` upper nibble | `src/tile_detect.c:310` `TileDetect_ExecuteInner` |
| `0x10`–`0x13` | Diagonal wall ("Slope"); low 2 bits are the orientation (flip bits OR-ed in at load) | `R12`, `tiledetect_diag_state` | `src/tile_detect.c:313` `TileDetect_ExecuteInner`; `src/dungeon.c:3839` `Dungeon_LoadBasicAttribute_full` |
| `0x18`–`0x1B` | Diagonal wall, outer corner ("SlopeOuter") | `R12`, `tiledetect_diagonal_tile` | `src/tile_detect.c:317` `TileDetect_ExecuteInner` |
| `0x1C` | Upper-layer overlay over water/stairs ("OverlayMask_1C"). In effect "no floor on this level": the upper table has it where the lower floor shows through, and the lower table has it everywhere in rooms with one level (2026-12-30) | `tiledetect_water_staircase` | `src/tile_detect.c:322` `TileDetect_ExecuteInner` |
| `0x1D` | In-room stairs, north, same layer. The top is the north end of `0x1D`–`0x1F` and the south end of `0x3D`–`0x3F` (34 climbs in the replays, 2026-12-30) | `tiledetect_inroom_staircase`, `tiledetect_stair_tile` | `src/tile_detect.c:325` `TileDetect_ExecuteInner` |
| `0x1E`, `0x1F` | In-room stairs, north, swap layer | Same | `src/tile_detect.c:330` `TileDetect_ExecuteInner` |
| `0x20` | Pit / hole | `tiledetect_pit_tile` (fall) | `src/tile_detect.c:335` `TileDetect_ExecuteInner` |
| `0x22`, `0x30`–`0x37` | Stair tiles (slow walk). `0x30`–`0x37` below a `0x26`/`0x38`/`0x39`/`0x5E`/`0x5F` tile are the staircase id; `id & 3` picks the destination room | `tiledetect_stair_tile` | `src/tile_detect.c:339` `TileDetect_ExecuteInner`; `src/dungeon.c:4302` `Dungeon_DetectStaircase` |
| `0x27` | Solid, hookshot can grab ("Hookshottables"); opened small chests and landed push blocks become `0x27` | Solid, `tiledetect_misc_tiles` | `src/tile_detect.c:342` `TileDetect_ExecuteInner`; `src/dungeon.c:5704` `OpenChestForItem`; `src/dungeon.c:5490` `PushBlock_CheckForPit` |
| `0x28` | Ledge, hop north. How far each kind of jump carries Link: `PATHFINDING.md`, "The way". Indoors it is hopped north or south, always from the upper floor (all 23 indoor jumps in the replays, 2026-12-30) | `tiledetect_vertical_ledge` low bits; outdoors `Link_FindValidLandingTile_North` | `src/tile_detect.c:346` `TileDetect_ExecuteInner`; `src/player.c:4399` `StartMovementCollisionChecks_Y_HandleOutdoors` |
| `0x29` | Ledge, hop south | `tiledetect_vertical_ledge` upper nibble; outdoors player state 11 (`LinkHop_HoppingSouthOW`) | `src/tile_detect.c:350` `TileDetect_ExecuteInner`; `src/player.c:4399` `StartMovementCollisionChecks_Y_HandleOutdoors` |
| `0x2A`, `0x2B` | Ledge, east/west (which is which not decoded) | `detection_of_ledge_tiles_horiz_uphoriz` low bits; wall for vertical moves; horizontal hop (state 12) for horizontal moves | `src/tile_detect.c:354` `TileDetect_ExecuteInner`; `src/player.c:5035` `StartMovementCollisionChecks_X_HandleOutdoors` |
| `0x2C`, `0x2E` | Ledge, diagonal north | `detection_of_ledge_tiles_horiz_uphoriz` upper nibble; `Link_FindValidLandingTile_DiagonalNorth` | `src/tile_detect.c:358` `TileDetect_ExecuteInner` |
| `0x2D`, `0x2F` | Ledge, diagonal south | `tiledetect_ledges_down_leftright`; player state 14 | `src/tile_detect.c:362` `TileDetect_ExecuteInner` |
| `0x3D`–`0x3F` | In-room stairs, south | `tiledetect_inroom_staircase` upper nibble, `tiledetect_stair_tile` | `src/tile_detect.c:366` `TileDetect_ExecuteInner` |
| `0x40` | Thick grass (rustle sound, grass drawn over Link) | `tiledetect_thick_grass` | `src/tile_detect.c:371` `TileDetect_ExecuteInner` |
| `0x42` | Gravestone (outdoors); moving up into it (dashing, or after a short push) moves it (`AncillaAdd_GraveStone`) | Outdoors solid, `tiledetect_key_lock_gravestones` | `src/tile_detect.c:505` `TileDetect_ExecuteInner`; `src/player.c:4399` `StartMovementCollisionChecks_Y_HandleOutdoors` |
| `0x44` | Spikes / cactus (damage on contact); solid when spikes are off | `bitfield_spike_cactus_tiles` or solid | `src/tile_detect.c:374` `TileDetect_ExecuteInner` |
| `0x46` | Plaque ("HylianPlaque"; readable, inferred) | Solid, trigger flag | `src/tile_detect.c:380` `TileDetect_ExecuteInner` |
| `0x48`, `0x4A` | Diggable ground (shovel) | `tiledetect_destruction_aftermath`, normal floor | `src/tile_detect.c:384` `TileDetect_ExecuteInner` |
| `0x4B` | Warp tile. Indoors: warp to `dung_hdr_travel_destinations[0]` (submodule 21). Outdoors: world-crossing portal (same path as the Magic Mirror) | `tiledetect_thick_grass` upper nibble | `src/tile_detect.c:388` `TileDetect_ExecuteInner`; `src/player.c:5302` `TileDetect_MainHandler`; `src/player.c:2933` `DoSwordInteractionWithTiles_Mirror` |
| `0x4C`, `0x4D` | Corner type, outdoors only ("UnusedCornerType") | `detection_of_unknown_tile_types` (wall for vertical moves, hop for horizontal) | `src/tile_detect.c:511` `TileDetect_ExecuteInner` |
| `0x4E`, `0x4F` | Corner type, outdoors only ("EasternRuinsCorner") | Same, upper nibble | `src/tile_detect.c:517` `TileDetect_ExecuteInner` |
| `0x50`–`0x56` | Liftable: index in `{0x54, 0x52, 0x50, 0x51, 0x53, 0x55, 0x56}` sets `interacting_with_liftable_tile_x2`. Glove level needed (`kGetBestActionToPerformOnTile_a`): `0x50`, `0x51`, `0x54` none; `0x52`, `0x55` level 1; `0x53`, `0x56` level 2. `0x50`/`0x51` break when dashed into. `0x54` facing up reads instead of lifting (sign) | Solid, `tiledetect_read_something` | `src/tile_detect.c:391` `TileDetect_ExecuteInner`; `src/player.c:5495` `Link_HandleLiftables`; object names (bush, rocks, sign) inferred |
| `0x57` | Rocks that break when dashed into ("BonkRocks") | Solid, dashable | `src/tile_detect.c:406` `TileDetect_ExecuteInner` |
| `0x58`–`0x5D` | Chest or big-key lock number `value − 0x58` in `dung_chest_locations`. Location bit 15 set = big-key lock block (walk into it with the big key); otherwise a chest opened with A while facing up | Solid; chest → `tiledetect_chest`; lock → `tiledetect_key_lock_gravestones` upper nibble | `src/tile_detect.c:410` `TileDetect_ExecuteInner`; `src/dungeon.c:3858` `Dungeon_LoadObjectAttribute`; `src/player.c:3795` `Link_PerformOpenChest` |
| `0x60` | Rupee floor tile (indoors, collected by walking) | Indoors `tiledetect_misc_tiles` bits 8–15; outdoors floor | `src/tile_detect.c:423` `TileDetect_ExecuteInner`; `src/player.c:4076` `StartMovementCollisionChecks_Y_HandleIndoors` |
| `0x63` | Minigame chest | Solid, chest | `src/tile_detect.c:434` `TileDetect_ExecuteInner`; `src/dungeon.c:5828` `OpenMiniGameChest` |
| `0x67` | Raised crystal peg | Solid | `src/tile_detect.c:440` `TileDetect_ExecuteInner`; toggled with `0x66` by `src/dungeon.c:4271` `Dungeon_FlipCrystalPegAttribute` |
| `0x68`–`0x6B` | Conveyor up, down, left, right | `tiledetect_var4` (sets `link_on_conveyor_belt` 1–4) | `src/tile_detect.c:445`–`456` `TileDetect_ExecuteInner`; `src/player.c:4178` `StartMovementCollisionChecks_Y_HandleIndoors` |
| `0x6C`–`0x6F` | Indoors solid; a sword hit on `0x6C` rewrites a 2 × 2 area to `0x02` and redraws it (object not identified). Outdoors floor | Indoors solid | `src/tile_detect.c:270` `TileDetect_ExecuteInner`; `src/dungeon.c:5033` `Dungeon_ProcessTorchesAndDoors` |
| `0x70`–`0x7F` | Replaceable object slot `value & 0xF`: push block, pot, hammer peg (see `dung_replacement_tile_state`) | Solid, `tiledetect_misc_tiles`; push via `tiledetect_var2` | `src/tile_detect.c:457` `TileDetect_ExecuteInner`; `src/dungeon.c:3858` `Dungeon_LoadObjectAttribute`; `src/dungeon.c:5562` `HandleItemTileAction_Dungeon` |
| `0x80`, `0x81`, `0x84`–`0x8D` | Open doorway; even = north/south door, odd = east/west door (`attr + 0x101` for west/east). `0x80` most door types; `0x84` types `0x02`, `0x08`, `0x40`, `0x42`; `0x86` shutters (`0x44`, `0x48`, `0x4A`); `0x88` types `0x10` and `0x46` (warp-room door: leaving east or west over `0x89` goes to `dung_hdr_travel_destinations[4]`) | `R14` bits 4–7 (doorway), `tiledetect_var1` | `src/tile_detect.c:463` `TileDetect_ExecuteInner`; `src/dungeon.c:185` `kTileAttrsByDoor`; `src/dungeon.c:4106` `Dungeon_LoadSingleDoorAttribute`; `src/dungeon.c:7967` `Dungeon_StartInterRoomTrans_Right` |
| `0x82`, `0x83` | Doorway that pushes Link through (door types `0x18`, `0x28`, `0x2E`, `0x36`, `0x38`) | `R14` bits 4–11 | `src/tile_detect.c:467` `TileDetect_ExecuteInner` |
| `0x8E`, `0x8F` | Entrance doorway (door types `0x0A`, `0x2A`, exit-marked doors, and south doors of types `0x04`, `0x0C`, `0x0E`, `0x10`); leaving the room over `0x8E` exits to the overworld | `R14` bits 4–7, dashable | `src/tile_detect.c:471` `TileDetect_ExecuteInner`; `src/dungeon.c:2094` `Dungeon_StartInterRoomTrans_Up` |
| `0x90`–`0x97` | Doorway that swaps Link's layer on the next room change (doorway attribute OR `0x10`) | Sets `room_transitioning_flags = 1` | `src/tile_detect.c:476` `TileDetect_ExecuteInner`; `src/dungeon.c:5325` `Dungeon_LoadSingleDoorTileAttribute` |
| `0x98`–`0x9F`, `0xA8`–`0xAF` | Doorway that swaps layer and dungeon index | `room_transitioning_flags = 3` | `src/tile_detect.c:481` `TileDetect_ExecuteInner` |
| `0xA0`, `0xA1`, `0xA4`, `0xA5` | Doorway that toggles `cur_palace_index_x2` (attribute OR `0x20`) | `room_transitioning_flags = 2` | `src/tile_detect.c:486` `TileDetect_ExecuteInner` |
| `0xA2`, `0xA3` | Same, shutter type | `room_transitioning_flags = 2`, push-through | `src/tile_detect.c:491` `TileDetect_ExecuteInner` |
| `0xB0`–`0xBD` | Cane of Somaria platform track; a pit unless Link rides the platform (`0xBE` is floor) | `tiledetect_pit_tile` unless `player_on_somaria_platform` | `src/tile_detect.c:335` `TileDetect_ExecuteInner`; `src/sprite_main.c:25449` `SomariaPlatform_LocatePath` |
| `0xC0`–`0xCF` | Torch number `value & 0xF` (index into `dung_object_tilemap_pos` after the misc objects) | Solid, `tiledetect_misc_tiles` | `src/tile_detect.c:496` `TileDetect_ExecuteInner`; `src/dungeon.c:3858` `Dungeon_LoadObjectAttribute` |
| `0xF0`–`0xFF` | Closed door slot `value & 0xF` (locked, shutter, bombable, big-key). Facing it with a key or dashing/bombing opens it depending on type | Solid, `tiledetect_misc_tiles` upper nibble | `src/tile_detect.c:500` `TileDetect_ExecuteInner`; `src/dungeon.c:4106` `Dungeon_LoadSingleDoorAttribute`; `src/dungeon.c:5033` `Dungeon_ProcessTorchesAndDoors` |

### 2.2 Looking up the attribute at a world position

**Indoors** (`player_is_indoors != 0`). The tables cover only the current room:

```
index = ((y & 0x1F8) << 3) | ((x & 0x1F8) >> 3)     // 64 x 64 cells, room-local
attr  = upper layer ? dung_bg2_attr_table[index]      // $7F2000
                    : dung_bg1_attr_table[index]      // $7F3000, i.e. dung_bg2_attr_table[index + 0x1000]
```

Upper layer means `link_is_on_lower_level == 0` for Link and `sprite_floor[k] == 0` for sprites (`src/tile_detect.c:245` `TileDetection_Execute`; `src/sprite.c:2034` `GetTileAttribute`; `src/dungeon.c:5001` `RoomTag_GetTilemapCoords`). In rooms with collision mode 2 or 3 the lower table is offset: look it up at `x + BG1HOFS_copy2 − BG2HOFS_copy2`, `y + BG1VOFS_copy2 − BG2VOFS_copy2` (`src/player.c:4033` `CheckIfRoomNeedsDoubleLayerCheck`; `src/tile_detect.c:105` `Hookshot_CheckTileCollision`).

The tables are rebuilt when a room loads: `Dungeon_LoadAttributeTable` maps every tile of `dung_bg2`/`dung_bg1` through `attributes_for_tile`, then overwrites cells for objects (stairs, chests, pots, blocks, torches, star switches), doors and crystal pegs (`src/dungeon.c:3829` `Dungeon_LoadAttributeTable`, `src/dungeon.c:3839` `Dungeon_LoadBasicAttribute_full`, `src/dungeon.c:3858` `Dungeon_LoadObjectAttribute`, `src/dungeon.c:4096` `Dungeon_LoadDoorAttribute`). During a room transition the build is spread over several frames by `Dungeon_LoadAttribute_Selectable` (`src/dungeon.c:3803` `Dungeon_LoadAttribute_Selectable`), so the table is only complete once dungeon submodule returns to 0 (inferred).

**Outdoors.** There is no attribute table; the attribute comes from the current area's map16 buffer (`overworld_tileattr`, which aliases `dung_bg2` at `$7E2000`):

```
t    = ((y - overworld_offset_base_y) & overworld_offset_mask_y) * 8
     | ((x/8 - overworld_offset_base_x) & overworld_offset_mask_x)    // byte offset into the map16 buffer
m16  = overworld_tileattr[t >> 1]                                     // 64 map16 tiles per row
m8   = kMap16ToMap8[m16 * 4 + ((y & 8) >> 2) + ((x/8) & 1)]           // quarter: TL, TR, BL, BR
attr = kMap8DataToTileAttr[m8 & 0x1FF]  (for 0x10..0x1B, OR in (m8 >> 14) & 1)
```

This is `Overworld_GetTileAttributeAtLocation(x/8, y)`; note its X argument is in 8-pixel units (`src/tile_detect.c:14` `Overworld_GetTileAttributeAtLocation`; tables `src/overworld.c:246` `GetMap8toTileAttr`, `src/overworld.c:250` `GetMap16toMap8Table`; assets `src/assets.h:149` `kMap16ToMap8`, `src/assets.h:328` `kMap8DataToTileAttr`). Positions outside the current area wrap through the masks, so results are only meaningful inside the area. The quarter order TL, TR, BL, BR matches `Overworld_DrawMap16` (`src/overworld.c:3607` `Overworld_DrawMap16`).

### 2.3 Which lookup functions are safe to call

| Function | Read-only? | Notes | Source |
|---|---|---|---|
| `Overworld_GetTileAttributeAtLocation(x8, y)` | Yes | Reads RAM and constant tables only. | `src/tile_detect.c:14` `Overworld_GetTileAttributeAtLocation` |
| `Overworld_ReadTileAttribute(x8, y)` | Yes | Coarse per-map16 attribute from `kSomeTileAttr`; used by a few sprites. | `src/overworld.c:2655` `Overworld_ReadTileAttribute` |
| `Overworld_GetMap16OfLink_Mult8()` | Yes | Map8 quad of the map16 under Link's feet (`x+8`, `y+12`). | `src/overworld.c:2797` `Overworld_GetMap16OfLink_Mult8` |
| `Dungeon_CheckForAndIDLiftableTile()` | Yes | Liftable object in front of Link indoors. | `src/dungeon.c:5439` `Dungeon_CheckForAndIDLiftableTile` |
| `GetTileAttribute(floor, &x, y)`, `Sprite_GetTileAttribute` | **No** | Writes `sprite_tiletype`; outdoors also shifts the caller's `x` right by 3. | `src/sprite.c:2034` `GetTileAttribute`; `src/sprite.c:2048` `Sprite_GetTileAttribute` |
| `TileDetection_Execute`, `TileDetect_ExecuteInner`, `TileDetect_Movement_*`, `Player_TileDetectNearby`, `TileDetect_MainHandler` | **No** | Write `R12`, `R14`, every `tiledetect_*` flag, `link_tile_below`, `room_transitioning_flags`, `index_of_interacting_tile` and more; `TileDetect_MainHandler` can also damage Link or start a warp. | `src/tile_detect.c:240` `TileDetection_Execute`; `src/tile_detect.c:209` `TileDetect_ResetState`; `src/player.c:5302` `TileDetect_MainHandler` |
| `RoomTag_MaybeCheckShutters`, `RoomTag_CheckForPressedSwitch` | **No** | Write `word_7E04B6`. | `src/dungeon.c:4974` `RoomTag_MaybeCheckShutters`; `src/dungeon.c:5006` `RoomTag_CheckForPressedSwitch` |
| `Overworld_HandleLiftableTiles`, `Overworld_ToolAndTileInteraction`, `Overworld_RevealSecret`, `HandleItemTileAction_Dungeon` | **No** | Change the map and spawn items. | `src/overworld.c:3386` `Overworld_HandleLiftableTiles`; `src/overworld.c:3289` `Overworld_ToolAndTileInteraction`; `src/overworld.c:3556` `Overworld_RevealSecret`; `src/dungeon.c:5562` `HandleItemTileAction_Dungeon` |

Suggested mod helper (a sketch, not upstream code): read `dung_bg2_attr_table` / `dung_bg1_attr_table` directly with the index formula above when indoors, and call `Overworld_GetTileAttributeAtLocation(x >> 3, y)` when outdoors.

## 3. Collision: how Link's movement tests tiles

| Step | Detail | Source |
|---|---|---|
| Entry | Each frame `Link_HandleCardinalCollision` decides the order (vertical then horizontal, or the reverse) and the layers to test, then runs `StartMovementCollisionChecks_Y` and `_X`. | `src/player.c:3924` `Link_HandleCardinalCollision`; `src/player.c:4019` `RunSlopeCollisionChecks_VerticalFirst` |
| Vertical probes | `TileDetect_Movement_Y(dir)`: one row at `y+8` (up) or `y+24` (down); three columns `x+0`, `x+8`, `x+15`, reported as bits 1, 2, 4. | `src/tile_detect.c:31` `TileDetect_Movement_Y`; offsets `src/tile_detect.c:7` `kDetectTiles_tab0` .. `src/tile_detect.c:10` `kDetectTiles_tab3` |
| Horizontal probes | `TileDetect_Movement_X(dir)`: one column at `x+0` (left) or `x+15` (right); rows `y+8`, `y+16`, `y+23` (bits 1, 2, 4). | `src/tile_detect.c:47` `TileDetect_Movement_X` |
| Slopes | `TileDetect_Movement_VerticalSlopes` / `_HorizontalSlopes` use two points (`kDetectTiles_tab4`..`tab6`). | `src/tile_detect.c:63` `TileDetect_Movement_VerticalSlopes`; `src/tile_detect.c:75` `TileDetect_Movement_HorizontalSlopes` |
| Corners | `Player_TileDetectNearby`: four points `(x+0, y+8)` bit 8, `(x+0, y+23)` bit 2, `(x+15, y+8)` bit 4, `(x+15, y+23)` bit 1. All four pits = fall. | `src/tile_detect.c:87` `Player_TileDetectNearby`; `src/player.c:1385` `LinkState_Pits` |
| Standing tile | `TileDetect_MainHandler(0)` probes `(x+8, y+20)` for grass, water, warp, spike floor and ice effects. | `src/player.c:5302` `TileDetect_MainHandler` |
| Result | Indoors: `StartMovementCollisionChecks_Y_HandleIndoors` blocks on `R14 & 7`, enters doorways on `R14 & 0x70`, starts ledge jumps, swimming, stairs, falls, spike damage and block pushing. Outdoors: `_HandleOutdoors` does the same for ledges, water, gravestones and spikes. | `src/player.c:4076` `StartMovementCollisionChecks_Y_HandleIndoors`; `src/player.c:4399` `StartMovementCollisionChecks_Y_HandleOutdoors`; `src/player.c:4763` `StartMovementCollisionChecks_X_HandleIndoors`; `src/player.c:5035` `StartMovementCollisionChecks_X_HandleOutdoors` |

**Layers and collision modes.** The room header's collision field `dung_hdr_collision` (`(header[0] >> 2) & 7`, `src/dungeon.c:3670` `Dungeon_LoadHeader`) controls how many attribute tables are tested. Behaviour from `Link_HandleCardinalCollision` and `CheckIfRoomNeedsDoubleLayerCheck` (`src/player.c:4033` `CheckIfRoomNeedsDoubleLayerCheck`); the names are the usual editor names (inferred):

| Mode | Name (inferred) | Behaviour |
|---|---|---|
| 0 | One layer | Only the table for Link's current layer. |
| 1 | Both layers | First pass on the lower table (`link_is_on_lower_level` forced to 1), second pass on the upper table; `CreateVelocityFromMovingBackground` leaves `link_is_on_lower_level = 0` (`src/player.c:4047` `CreateVelocityFromMovingBackground`). |
| 2 | Both, layer 1 scrolls | As 1, but the lower table is tested at Link's position shifted by the BG1−BG2 scroll difference; moving BG1 drags Link. |
| 3 | Moving floor | Like 2; the second (upper-table) pass runs horizontal-first. |
| 4 | Moving water | One layer; swimming handled with floor velocity. |

Sprites follow the same rule: `Sprite_CheckTileCollision2` tests the lower table and then the upper table (leaving `sprite_floor` at 0), tests only the lower table in mode 4, and tests just the sprite's own layer when `dung_hdr_collision` is 0 or the sprite's `sprite_flags4` bit 7 is set (`src/sprite.c:1860` `Sprite_CheckTileCollision2`). Results go to `sprite_wallcoll` (8 up, 4 down, 2 left, 1 right; `src/sprite.c:52` `kSprite_Func7_Tab`).

**Moving walls and floors.** Room tags `0x1C`–`0x1F` move a wall (`RoomTag_MovingWall_East`, `RoomTag_MovingWall_West`, `RoomTag_MovingWallTorchesCheck`); once done, `dung_savegame_state_bits & (0x1000 >> tag slot)` is set and the room loads with the wall already moved (`src/dungeon.c:4695` `RoomTag_MovingWall_East`; `src/dungeon.c:4762` `RoomTag_MovingWallTorchesCheck`; `src/dungeon.c:2768` `RoomDraw_CheckIfWallIsMoved`). Floors move via `dung_floor_x_vel`/`dung_floor_y_vel` and the header "effect" (`kDungeon_Effect_Handler`: 2 scroll, 3 water rapids, 4 Trinexx, 5 Agahnim 2, 6 invisible floor, 7 Ganon; `src/dungeon.c:190` `kDungeon_Effect_Handler`; `src/dungeon.c:8654` `LayerEffect_Scroll`; `src/player.c:5877` `Link_HandleMovingFloor`).

**Diagonal walls** (`0x10`–`0x1B`) are handled by `FlagMovingIntoSlopes_Y` / `_X` (`src/player.c:5582` `FlagMovingIntoSlopes_Y`; `src/player.c:5631` `FlagMovingIntoSlopes_X`), which slide Link along them.

**Dungeon screen edges.** Inside a room, crossing local Y < 4 or ≥ 476, or local X < 8 or ≥ 489, while moving starts a room or quadrant transition (`src/dungeon.c:6557` `Dungeon_TryScreenEdgeTransition`). Walking through a doorway uses `HandleDoorTransitions` (`src/player.c:6098` `HandleDoorTransitions`).

## 4. Sprites

### 4.1 Slots and lifecycle

- 16 slots; per-slot arrays at `$7E0D00`–`$7E0F9F` plus a few others (full list in `docs/RAM_MAP.md` section 9). `Sprite_Main` runs every frame in modules 7, 9 and 14 (`src/sprite.c:1110` `Sprite_Main`; `src/dungeon.c:6504` `Module07_Dungeon`; `src/overworld.c:704` `Module09_Overworld`; `src/messaging.c:277` `Module0E_Interface`).
- `sprite_state[k]`: 0 free, 1–7 dying/falling/drowning/exploding/burning, 8 initialising, 9 active, 10 carried, 11 stunned (`src/sprite.c:462` `kSprite_ExecuteSingle`). Treat `>= 9` as present and interactive; a killed enemy usually passes through 6 (dying) before 0 (inferred). Sprites more than 64 px outside the view are removed (`sprite_pause`), unless `sprite_defl_bits & 0x80` (`src/sprite.c:1835` `Sprite_PrepOamCoordOrDoubleRet`), so the slots only ever describe the screen's surroundings.
- Position: `Sprite_GetX(k)`, `Sprite_GetY(k)` (`src/sprite.c:512` `Sprite_GetX`, `src/sprite.c:516` `Sprite_GetY`), height `sprite_z[k]`, layer `sprite_floor[k]`.
- Hitbox: `Sprite_SetupHitBox` uses `sprite_flags4[k] & 0x1F` as an index into `kSpriteHitbox_*` (offset and size relative to the sprite position; ignored while `sprite_z` is negative) (`src/sprite.c:2867` `Sprite_SetupHitBox`; `src/sprite.c:23` `kSpriteHitbox_XLo`). Link's hurt box is 8 × 8 at `(x+4, y+8)` (`src/sprite.c:2857` `Link_SetupHitBox`); his sword/action box is built by `Player_SetupActionHitBox` (`src/sprite.c:2737` `Player_SetupActionHitBox`). Overlap test: `CheckIfHitBoxesOverlap` (`src/sprite.c:2892` `CheckIfHitBoxesOverlap`). These four only fill the caller's `SpriteHitBox` and are safe to call.

### 4.2 Telling enemies, NPCs and items apart

There is no single category field. Usable signals:

| Signal | Meaning | Source |
|---|---|---|
| `sprite_flags4[k] & 0x40` clear | Counts as an enemy for "kill everything" room puzzles. Items and many props have it set. **It does not mark people** (corrected 2026-12-30): in `kSpriteInit_Flags4`, 33 of 34 kinds of people checked have it clear, among them Link's uncle (`0x73`), Zelda (`0x76`) and shopkeepers (`0xBB`). Telling people from enemies needs a list by `sprite_type`. | `src/sprite.c:3204` `Sprite_CheckIfRoomIsClear`; `src/sprite.c:3192` `Sprite_CheckIfScreenIsClear` |
| `sprite_type[k]` in `0xD8`–`0xE6` | Collectible: `0xD8` heart, `0xD9`/`0xDA`/`0xDB` rupees (1/5/20), `0xDC`/`0xDD`/`0xDE` bombs (1/4/8), `0xDF` small magic, `0xE0` full magic, `0xE1` arrows (5), `0xE2` arrows (10), `0xE3` fairy, `0xE4` small key, `0xE5` big key, `0xE6` shield. | `src/sprite.c:1371` `Sprite_HandleAbsorptionByPlayer`; `src/sprite.c:506` `kRupeesAbsorption` |
| `sprite_type[k] >= 0xD8` or `sprite_flags3[k] & 0x40` | Cannot be damaged by Link's sword or items. | `src/sprite.c:2293` `Sprite_ApplyCalculatedDamage` |
| `sprite_bump_damage[k]` | Contact damage class against Link (initial value per type from `kSpriteInit_BumpDamage`). | `src/sprite.c:156` `kSpriteInit_BumpDamage`; `src/sprite.c:3967` `SpritePrep_LoadProperties` |
| `sprite_health[k]` | Remaining hit points (initial from `kSpriteInit_Health`). | `src/sprite.c:138` `kSpriteInit_Health` |
| `sprite_type[k]` | Exact type; see the appendix for names. | `src/sprite_main.c:465` `kSpriteActiveRoutines` |

All per-type defaults are copied in `SpritePrep_LoadProperties` from eight 243-entry tables `kSpriteInit_Flags`, `_Flags2`..`_Flags5`, `_Health`, `_BumpDamage`, `_DeflBits` (`src/sprite.c:3967` `SpritePrep_LoadProperties`; tables from `src/sprite.c:120` `kSpriteInit_Flags2`). A mod can classify a type without a live sprite by reading those tables, but they are `static` in `sprite.c`.

### 4.3 Sprite type names

`kSpriteActiveRoutines[243]` (`src/sprite_main.c:465` `kSpriteActiveRoutines`) is the per-type main routine, called as `kSpriteActiveRoutines[sprite_type[k]](k)` (`src/sprite_main.c:8257` `SpriteActive_Main`). Its function names are the best name list in the code: most carry the type id and an English name (`Sprite_12_Moblin`). Caveats: types that share code share a name (`0x41`–`0x43` all `Sprite_41_BlueGuard`; `0xD9`–`0xE2` and `0xE6` all `Sprite_D9_GreenRupee`), some names are generic (`Sprite_HumanMulti_1`, `Sprite_CC`), and type `0x03` is `NULL`. The parallel init table `kSpritePrep_Main[243]` (`src/sprite_main.c:713` `kSpritePrep_Main`) often disambiguates (`SpritePrep_BigKey` vs `SpritePrep_SmallKey`). The appendix lists both. A spoken name list for players should be written by hand from these (inferred).

### 4.4 Loading and spawning

| What | How | Source |
|---|---|---|
| Dungeon room sprites | `Dungeon_LoadSprites` reads `kDungeonSprites + kDungeonSpriteOffs[room]`: one sort byte, then 3-byte entries `y, x, type` until `0xFF`. Position = `((y << 4) & 0x1FF)` / `((x << 4) & 0x1FF)` plus the room origin; `y` bit 7 = lower layer; `x >= 0xE0` = overlord; type `0xE4` with `y = 0xFE/0xFD` attaches a key drop to the previous sprite. Sprites already killed (`sprite_where_in_room[room]` bit k) are skipped unless `kSpriteInit_DeflBits[type] & 1`. | `src/sprite.c:3623` `Dungeon_LoadSprites`; `src/sprite.c:3638` `Dungeon_LoadSingleSprite`; `src/sprite.c:3632` `Sprite_ManuallySetDeathFlagUW` |
| Overworld sprites | `Overworld_LoadSprites` reads `GetOverworldSpritePtr(area)` (three sets chosen by `sram_progress_indicator`) and fills `sprite_where_in_overworld[]`, a byte per 16 × 16 cell holding `type + 1` (`>= 0xF4` = overlord). Sprites are spawned only when their cell scrolls near the screen (`Sprite_ActivateWhenProximal`, `Overworld_LoadProximaSpriteIfAlive`); `overworld_sprite_was_loaded` prevents respawn. So the full list of an area's sprites is in `sprite_where_in_overworld`, not in the 16 slots. Every person and thing in those lists was made by the game's own code to see what becomes of it (2026-12-31): types `0xD8`–`0xE6` and `0xAC` all start hidden in trees, and ten others don't stay under some conditions, which `ExpectedCue` (`src/access/nav_scan.c`) tests. | `src/sprite.c:3721` `Overworld_LoadSprites`; `src/overworld.c:301` `GetOverworldSpritePtr`; `src/sprite.c:3768` `Sprite_ActivateWhenProximal`; `src/sprite.c:3799` `Overworld_LoadProximaSpriteIfAlive` |
| Runtime spawns | `Sprite_SpawnDynamically(k, type, &info)` (drops, projectiles, summons); secrets via `Sprite_SpawnSecret`. | `src/sprite.c:4240` `Sprite_SpawnDynamically`; `src/sprite.c:1065` `Sprite_SpawnSecret` |

## 5. Ancillae

- 10 slots, `ancilla_type[k] == 0` is free; `Ancilla_ExecuteAll` runs 9..0 and calls `kAncilla_Funcs[type - 1]` (`src/ancilla.c:661` `Ancilla_ExecuteAll`; `src/ancilla.c:669` `Ancilla_ExecuteOne`; `src/ancilla.c:252` `kAncilla_Funcs`). Arrays are listed in `docs/RAM_MAP.md` section 10.
- Allocation: `Ancilla_AllocInit(type, limit)` limits how many of one type exist and reuses slots 0–4 (sparkles and stuck arrows can be evicted); `Ancilla_AddAncilla` and `AncillaAdd_AddAncilla_Bank08` wrap it and copy Link's layer into `ancilla_floor`; `Ancilla_AllocHigh` takes the highest free slot of 10 (`src/ancilla.c:6975` `Ancilla_AllocInit`; `src/ancilla.c:6788` `Ancilla_AddAncilla`; `src/ancilla.c:5539` `AncillaAdd_AddAncilla_Bank08`; `src/ancilla.c:339` `Ancilla_AllocHigh`).
- Creation functions are named `AncillaAdd_*`, for example `AncillaAdd_Bomb` (`src/ancilla.c:5763` `AncillaAdd_Bomb`), `AncillaAdd_Boomerang` (`src/ancilla.c:5806` `AncillaAdd_Boomerang`), `AncillaAdd_Arrow` (`src/ancilla.c:6196` `AncillaAdd_Arrow`), `AncillaAdd_Hookshot` (`src/player.c:6550` `AncillaAdd_Hookshot`), `AncillaAdd_DoorDebris` (`src/ancilla.c:6742` `AncillaAdd_DoorDebris`), `AncillaAdd_BlastWall` (`src/ancilla.c:6495` `AncillaAdd_BlastWall`).
- Tile collision: `Ancilla_CheckTileCollision_targeted` stores the attribute it hit in `ancilla_tile_attr[k]` (`src/ancilla.c:934` `Ancilla_CheckTileCollision_targeted`). Useful for "arrow hit a wall" cues.

Type ids (`type = index + 1` in `kAncilla_Funcs`, generated from `src/ancilla.c:252` `kAncilla_Funcs`):

| Type | Handler | Type | Handler |
|---|---|---|---|
| `0x01` | `Ancilla01_SomariaBullet` | `0x23` | `Ancilla23_LinkPoof` |
| `0x02` | `Ancilla02_FireRodShot` | `0x24` | `Ancilla24_Gravestone` |
| `0x03` | `Ancilla_Empty` | `0x25` | `Ancilla_Unused_25` |
| `0x04` | `Ancilla04_BeamHit` | `0x26` | `Ancilla26_SwordSwingSparkle` |
| `0x05` | `Ancilla05_Boomerang` | `0x27` | `Ancilla27_Duck` |
| `0x06` | `Ancilla06_WallHit` | `0x28` | `Ancilla28_WishPondItem` |
| `0x07` | `Ancilla07_Bomb` | `0x29` | `Ancilla29_MilestoneItemReceipt` |
| `0x08` | `Ancilla08_DoorDebris` | `0x2A` | `Ancilla2A_SpinAttackSparkleA` |
| `0x09` | `Ancilla09_Arrow` | `0x2B` | `Ancilla2B_SpinAttackSparkleB` |
| `0x0A` | `Ancilla0A_ArrowInTheWall` | `0x2C` | `Ancilla2C_SomariaBlock` |
| `0x0B` | `Ancilla0B_IceRodShot` | `0x2D` | `Ancilla2D_SomariaBlockFizz` |
| `0x0C` | `Ancilla_SwordBeam` | `0x2E` | `Ancilla2E_SomariaBlockFission` |
| `0x0D` | `Ancilla0D_SpinAttackFullChargeSpark` | `0x2F` | `Ancilla2F_LampFlame` |
| `0x0E` | `Ancilla33_BlastWallExplosion` | `0x30` | `Ancilla30_ByrnaWindupSpark` |
| `0x0F` | `Ancilla33_BlastWallExplosion` | `0x31` | `Ancilla31_ByrnaSpark` |
| `0x10` | `Ancilla33_BlastWallExplosion` | `0x32` | `Ancilla32_BlastWallFireball` |
| `0x11` | `Ancilla11_IceRodWallHit` | `0x33` | `Ancilla33_BlastWallExplosion` |
| `0x12` | `Ancilla33_BlastWallExplosion` | `0x34` | `Ancilla34_SkullWoodsFire` |
| `0x13` | `Ancilla13_IceRodSparkle` | `0x35` | `Ancilla35_MasterSwordReceipt` |
| `0x14` | `Ancilla_Unused_14` | `0x36` | `Ancilla36_Flute` |
| `0x15` | `Ancilla15_JumpSplash` | `0x37` | `Ancilla37_WeathervaneExplosion` |
| `0x16` | `Ancilla16_HitStars` | `0x38` | `Ancilla38_CutsceneDuck` |
| `0x17` | `Ancilla17_ShovelDirt` | `0x39` | `Ancilla39_SomariaPlatformPoof` |
| `0x18` | `Ancilla18_EtherSpell` | `0x3A` | `Ancilla3A_BigBombExplosion` |
| `0x19` | `Ancilla19_BombosSpell` | `0x3B` | `Ancilla3B_SwordUpSparkle` |
| `0x1A` | `Ancilla1A_PowderDust` | `0x3C` | `Ancilla3C_SpinAttackChargeSparkle` |
| `0x1B` | `Ancilla_SwordWallHit` | `0x3D` | `Ancilla3D_ItemSplash` |
| `0x1C` | `Ancilla1C_QuakeSpell` | `0x3E` | `Ancilla_RisingCrystal` |
| `0x1D` | `Ancilla1D_ScreenShake` | `0x3F` | `Ancilla3F_BushPoof` |
| `0x1E` | `Ancilla1E_DashDust` | `0x40` | `Ancilla40_DwarfPoof` |
| `0x1F` | `Ancilla1F_Hookshot` | `0x41` | `Ancilla41_WaterfallSplash` |
| `0x20` | `Ancilla20_Blanket` | `0x42` | `Ancilla42_HappinessPondRupees` |
| `0x21` | `Ancilla21_Snore` | `0x43` | `Ancilla43_GanonsTowerCutscene` |
| `0x22` | `Ancilla22_ItemReceipt` | | |

Types `0x0E`, `0x0F`, `0x10` and `0x12` point at the blast-wall explosion handler in this port; their original meaning is not traced.

## 6. Overworld

| Topic | Data and code | Source |
|---|---|---|
| Area transitions | Position is measured from the origin of the area that contains Link's 512 px grid cell. Moving up with local Y < 4, down with local Y ≥ `overworld_right_bottom_bound_for_scroll` (`0x1E4` small area, `0x3E4` large), left with local X < 6, or right with local X ≥ that bound + 4 starts a scroll to the neighbour. The new area id is `kOverworldAreaHeads[...]` OR `savegame_is_darkworld`. | `src/overworld.c:790` `OverworldHandleTransitions`; `src/overworld.c:862` `Overworld_LoadGFXAndScreenSize`; `src/overworld.c:1816` `Overworld_LoadNewScreenProperties`; `src/overworld.c:156` `kOverworldAreaHeads` |
| Special areas | Standing on map8 tile `kSpecialSwitchArea_Map8[i]` in area `kSpecialSwitchArea_Screen[i]` moves to special area `kSpecialSwitchArea_Exit[i]` (`0x180`–`0x189`), modules `0x0A`/`0x0B`. | `src/overworld.c:124` `kSpecialSwitchArea_Map8`; `src/overworld.c:2782` `Overworld_CheckSpecialSwitchArea`; `src/overworld.c:1867` `Overworld_EnterSpecialArea` |
| Entrances | Each frame `Overworld_UseEntrance` takes the map16 under `(x/8, y+7)`. While Link faces up, it then tests the tile to the **right** of that one instead (`x` is reassigned; corrected 2026-12-30). If the tested tile's bottom two map8 tiles form a pair in `kOverworld_Entrance_Tab0/Tab1` (44 door-tile pairs), the offset of the first tile is looked up in `kOverworld_Entrance_Pos` / `kOverworld_Entrance_Area` (129 entries) and `which_entrance = kOverworld_Entrance_Id[i]`. Followers that cannot enter block it. Facing up also opens locked/big doors (map8 `0xE9`, `0x149`, `0x169`). | `src/overworld.c:3217` `Overworld_UseEntrance`; `src/overworld.c:102` `kOverworld_Entrance_Tab0`; `src/overworld.c:254` `LookupInOwEntranceTab`; `src/overworld.c:262` `LookupInOwEntranceTab2`; `src/overworld.c:270` `CanEnterWithTagalong`; assets `src/assets.h:250` `kOverworld_Entrance_Area` |
| Entrance data | What each of the 133 entrances is, with its room and area: `PLACE_NAMES.md` section 6. `which_entrance` indexes `kEntranceData_rooms`, `_playerX/Y`, `_scrollX/Y`, `_floor`, `_palace`, `_startingBg` (layer), `_doorwayOrientation`, quadrants and music. Respawn points use the parallel `kStartingPoint_*` tables. | `src/dungeon.c:8292` `Dungeon_LoadEntrance`; `src/assets.h:33` `kEntranceData_rooms`; `src/assets.h:67` `kStartingPoint_rooms` |
| Fall holes | Falling into an overworld pit: the map16 offset under Link is searched in `kFallHole_Pos` / `kFallHole_Area` (19 entries) to get `kFallHole_Entrances[i]`; not found = entrance 130 (a hidden room, per the code comment). Area 5 pits only hurt Link. | `src/overworld.c:3194` `Overworld_GetPitDestination`; `src/player.c:1385` `LinkState_Pits`; `src/overworld.c:407` `TakeDamageFromPit`; `src/assets.h:256` `kFallHole_Area` |
| Exits | Leaving a dungeon or most interiors: `LoadOverworldFromDungeon` finds `dungeon_room_index` in `kExitDataRooms` (79 entries) and loads `kExitData_ScreenIndex`, `_XCoord/_YCoord`, scroll and door data. Rooms `0x100`–`0x17F` except `0x104` instead restore the position cached on entry. | `src/overworld.c:1777` `LoadOverworldFromDungeon`; `src/assets.h:262` `kExitData_ScreenIndex` |
| Map16 offset ↔ position | Entrance, fall-hole and secret positions are byte offsets into the map16 buffer: local X = `(pos & 0x7E) << 3`, local Y = `(pos & 0x1F80) >> 3`, relative to the area origin (derived from the index formula in section 2.2). | `src/overworld.c:3377` `Overworld_GetLinkMap16Coords` |
| Secrets | `kOverworldSecrets + kOverworldSecrets_Offs[area]`: 3-byte entries `u16 pos, u8 data`, ended by `0xFFFF`. `data < 0x80` = item code for `Sprite_SpawnSecret` (`kSpawnSecretItems[data − 1]` gives the sprite type; 4 = random). `data >= 0x80` = hidden map change: `0x80` → map16 `0xDCC`, `0x82` → `0x212`, `0x84` → none, `0x86` → `0xDB4` (usual meanings hole, warp, stairs, bombable cave: inferred). Revealed by lifting, cutting/dashing bushes, digging and bombs. Areas `>= 0x80` have none. | `src/overworld.c:3556` `Overworld_RevealSecret`; `src/sprite.c:479` `kSpawnSecretItems`; `src/assets.h:316` `kOverworldSecrets_Offs` |
| Liftables, bushes, digging | `Overworld_HandleLiftableTiles` (lift by map16 number), `Overworld_ToolAndTileInteraction` (sword, hammer, shovel, powder), `Overworld_BombTiles32x32` / `Overworld_BombTile` (bombs, 3 × 3 map16). Changes are kept in `memorized_tile_addr/value` while in the area. | `src/overworld.c:3386` `Overworld_HandleLiftableTiles`; `src/overworld.c:3289` `Overworld_ToolAndTileInteraction`; `src/overworld.c:3458` `Overworld_BombTiles32x32`; `src/overworld.c:3470` `Overworld_BombTile`; `src/overworld.c:2727` `Overworld_Memorize_Map16_Change` |
| Persistent changes | `save_ow_event_info[area] & 0x20` redraws the area's opened state (`Overworld_LoadEventOverlay`); `& 0x02` places an opened bombable cave at `kSecondaryOverlayPerOw[area]`; `ow_entrance_value` draws the door Link just came out of. | `src/overworld.c:2092` `Overworld_HandleOverlaysAndBombDoors`; `src/overworld.c:2876` `Overworld_LoadEventOverlay`; `src/overworld.c:88` `kSecondaryOverlayPerOw`; `src/overworld.c:2069` `Overworld_DrawQuadrantsAndOverlays` |
| Ambient overlays | Fog, rain, forest canopy and similar BG1 layers (`overlay_index` `0x93`–`0x9F`) are visual only. | `src/overworld.c:1104` `Overworld_LoadOverlays2` |
| Peg puzzles | Hammer pegs (map16 `0x21B`) in areas 7 and `0x62` feed `HandlePegPuzzles`. | `src/overworld.c:2737` `HandlePegPuzzles` |
| Warps | Attribute `0x4B` portal (section 2.1); Magic Mirror from the Dark World (`LinkItem_Mirror`); whirlpools (`kWhirlpoolAreas`, `FindPartnerWhirlpoolExit`); flute travel (`kBirdTravel_*`). | `src/player.c:2910` `LinkItem_Mirror`; `src/overworld.c:2021` `FindPartnerWhirlpoolExit`; `src/assets.h:248` `kWhirlpoolAreas`; `src/assets.h:228` `kBirdTravel_ScreenIndex` |
| Signs | Reading a sign (attribute `0x54` facing up) shows `kOverworld_SignText[area]` (one per area; a fixed message before the rescue). Areas with no sign have a message too, mostly `0xA7`; which really have one is in `PLACE_NAMES.md` section 5. Indoors the same action shows `kDungeonRoomTeleMsg[room]`. | `src/player.c:3785` `Link_PerformRead`; `src/overworld.c:297` `Overworld_GetSignText`; `src/dungeon.c:2380` `Dungeon_GetTeleMsg` |

## 7. Dungeons

### 7.1 Room loading and header

`Dungeon_LoadRoom` (`src/dungeon.c:2544` `Dungeon_LoadRoom`) reads the header, draws the floors, the layout (`GetDefaultRoomLayout`) and three object layers from `kDungeonRoom + kDungeonRoomOffs[room]`, then the door list, push blocks (`movable_block_datas`) and torches (`dung_torch_data`). Objects are 3-byte records ending in `0xFFF0` (then doors) or `0xFFFF` (`src/dungeon.c:2664` `RoomDraw_DrawAllObjects`). The attribute table is built afterwards (section 2.2).

Header (`GetRoomHeaderPtr(room)`, 14 bytes, decoded in `Dungeon_LoadHeader`, `src/dungeon.c:2260` `GetRoomHeaderPtr`, `src/dungeon.c:3670` `Dungeon_LoadHeader`):

| Byte | Field | Variable |
|---|---|---|
| 0 | bit 0 dark room; bits 2–4 collision mode; bits 5–7 BG2 mode | `dung_want_lights_out`, `dung_hdr_collision`, `dung_hdr_bg2_properties` |
| 1 | palette | `palette_main_indoors` etc. |
| 2 | tileset | `aux_tile_theme_index` |
| 3 | sprite graphics | `sprite_graphics_index` |
| 4 | effect | `dung_hdr_collision_2` |
| 5, 6 | tags | `dung_hdr_tag[0]`, `dung_hdr_tag[1]` |
| 7 | planes: hole/warp (bits 0–1), stairs 0–2 (bits 2–7) | `dung_hdr_hole_teleporter_plane`, `dung_hdr_staircase_plane[0..2]` |
| 8 | stairs 3 plane (bits 0–1) | `dung_hdr_staircase_plane[3]` |
| 9 | room below holes / warp destination | `dung_hdr_travel_destinations[0]` |
| 10–13 | staircase destination rooms | `dung_hdr_travel_destinations[1..4]` |

The same function restores room state from `save_dung_info[room]` (quadrants visited, chest/event bits, opened doors) and marks doors already opened from neighbouring rooms (`src/dungeon.c:3746` `Dungeon_CheckAdjacentRoomsForOpenDoors`).

### 7.2 Doors

- Raw door list: `GetRoomDoorInfo(room)` (`src/dungeon.c:2256` `GetRoomDoorInfo`) returns u16 words until `0xFFFF`: bits 0–1 direction (0 north, 1 south, 2 west, 3 east), bits 4–7 position (0–11), high byte door type (`src/dungeon.c:2683` `RoomData_DrawObject_Door`). Positions map to tilemap offsets through `kDoorPositionToTilemapOffs_Up/_Down/_Left/_Right` (`src/dungeon.c:83` `kDoorPositionToTilemapOffs_Up`). This can be read for any room without loading it.
- Live doors (up to 16 slots): `door_type_and_slot`, `dung_door_tilemap_address`, `dung_door_direction`, filled by `RoomDraw_FlagDoorsAndGetFinalType` (`src/dungeon.c:3490` `RoomDraw_FlagDoorsAndGetFinalType`). Opened: `dung_door_opened_incl_adjacent & kUpperBitmasks[slot]`.
- Door types: enum `kDoorType_*` (`src/dungeon.h:6`–`36` `kDoorType_Regular` .. `kDoorType_ShutterTrapDL`). "Attribute" is `kTileAttrsByDoor[type >> 1]` (`src/dungeon.c:185` `kTileAttrsByDoor`), written over the doorway when it is passable; west/east doors get `+0x0101` (odd values). Door slots of types `0x00`, `0x02`, `0x04`, `0x08`, `0x0A`, `0x0C`, `0x0E`, `0x10`, `0x40` and `0x46` always get this attribute; every other type gets the closed attribute `0xF0 + slot` until its open bit is set (`src/dungeon.c:4106` `Dungeon_LoadSingleDoorAttribute`). Exit doors (addresses in `dung_exit_door_addresses`) are forced to `0x8E`. Opening behaviour is from `Dungeon_ProcessTorchesAndDoors` (`src/dungeon.c:5033` `Dungeon_ProcessTorchesAndDoors`) and `Bomb_CheckForDestructibles` (`src/dungeon.c:5170` `Bomb_CheckForDestructibles`).

| Type | Enum name | Attribute | How it opens (code) |
|---|---|---|---|
| `0x00` | `kDoorType_Regular` | `0x80` | Always passable |
| `0x02` | `kDoorType_Regular2` | `0x84` | Always passable |
| `0x04` | `kDoorType_4` | `0x00` (`0x8E` on south doors) | Always passable |
| `0x06` | `kDoorType_EntranceDoor` | – | Not used by room data: its drawers `assert(0)` (`src/dungeon.c:2214` `Door_Up_EntranceDoor`) |
| `0x08` | `kDoorType_WaterfallTunnel` | `0x84` | Always passable |
| `0x0A` | `kDoorType_EntranceLarge` | `0x8E` | Always passable |
| `0x0C`, `0x0E` | `kDoorType_EntranceLarge2`, `kDoorType_EntranceCave` | `0x00` (`0x8E` on south doors) | Always passable |
| `0x10` | `kDoorType_EntranceCave2` | `0x88` (`0x8E` on south doors) | Always passable |
| `0x12` | `kDoorType_ExitToOw` | – | Marker, no door slot: records the position in `dung_exit_door_addresses`, which makes the doorway there `0x8E` (exit) (`src/dungeon.c:3008` `RoomDraw_Door_North`) |
| `0x14` | `kDoorType_ThroneRoom` | – | Marker, no door slot: ORs `0x20` into the doorway attribute at that position (dungeon toggle) (`src/dungeon.c:3459` `RoomDraw_MarkDungeonToggleDoor`) |
| `0x16` | `kDoorType_PlayerBgChange` | – | Marker, no door slot: ORs `0x10` into the doorway attribute (layer toggle) (`src/dungeon.c:3464` `RoomDraw_MarkLayerToggleDoor`) |
| `0x18` | `kDoorType_ShuttersTwoWay` | `0x82` | Room tag, via `dung_flag_trapdoors_down` |
| `0x1A` | `kDoorType_InvisibleDoor` | `0x80` | Opens while Link faces it (`invisible_door_dir_and_index_x2`) |
| `0x1C` | `kDoorType_SmallKeyDoor` | `0x80` | Face it with a small key (uses one) |
| `0x1E` | `kDoorType_1E` | `0x80` | Face it with the dungeon's big key; otherwise a message |
| `0x20`–`0x26` | `kDoorType_StairMaskLocked0..3` | `0xF0 + slot` while locked, nothing written once open | Small key |
| `0x28` | `kDoorType_BreakableWall` | `0x82` | Dash into it, or a bomb |
| `0x2A`, `0x2E` | (no enum name) | `0x8E`, `0x82` | A bomb |
| `0x30` | `kDoorType_LgExplosion` | none written | Room tags `0x20`/`0x28` (`Dung_TagRoutine_BlastWallStuff`) |
| `0x32` | `kDoorType_Slashable` | `0x80` | A sword hit (curtain, inferred) |
| `0x36`, `0x38` | `kDoorType_36`, `kDoorType_38` | `0x82` | Open bit (trigger not traced) |
| `0x40` | `kDoorType_RegularDoor33` | `0x84` | Always passable |
| `0x44` | `kDoorType_Shutter` | `0x86` | Room tag |
| `0x46` | `kDoorType_WarpRoomDoor` | `0x88` | Always passable; leaving east/west teleports |
| `0x48`, `0x4A` | `kDoorType_ShutterTrapUR`, `kDoorType_ShutterTrapDL` | `0x86` | Room tag |

  Shutters follow `dung_flag_trapdoors_down` (1 = closed). Opening a door redraws it through dungeon submodule 4 (key), 5 (shutters) or 9 (cracked wall) (`src/dungeon.c:401` `kDungeonSubmodules`).

### 7.3 Stairs

| Kind | Attributes | Trigger | Source |
|---|---|---|---|
| Inter-room "fat" stairs | `0x26` above `0x30`–`0x37` | Walking up/down into it; submodule 6 | `src/dungeon.c:4302` `Dungeon_DetectStaircase` |
| Straight inter-room stairs | `0x38` (up) / `0x39` (down) above `0x30`–`0x37` | Submodules 18/19 | same |
| Spiral stairs | `0x5E`, `0x5F` above `0x30`–`0x37` | Submodule 14 | same |
| In-room stairs | `0x1D`–`0x1F` north, `0x3D`–`0x3F` south | Submodule 8 or 16 | `src/player.c:4076` `StartMovementCollisionChecks_Y_HandleIndoors` |

Destination room = `dung_hdr_travel_destinations[(staircase id & 3) + 1]`, landing layer `dung_hdr_staircase_plane[id & 3]`. Positions are stored in `dung_inter_starcases`, `dung_stairs_table_1/_2` by `Dungeon_LoadObjectAttribute` (`src/dungeon.c:3858` `Dungeon_LoadObjectAttribute`).

### 7.4 Holes and pits

Attribute `0x20` (and `0xB0`–`0xBD` without the Somaria platform). Indoors, falling takes Link to `dung_hdr_travel_destinations[0]` on layer `dung_hdr_hole_teleporter_plane`; rooms listed in `kDungeonPitsHurtPlayer` instead cost one heart and put Link back (`src/player.c:1385` `LinkState_Pits`; `src/player.c:1563` `HandleLayerOfDestination`; `src/player.c:1568` `DungeonPitDoDamage`; `src/dungeon.c:2384` `Dungeon_IsPitThatHurtsPlayer`). Push blocks fall into pits and reappear in the room below (`src/dungeon.c:5490` `PushBlock_CheckForPit`).

### 7.5 Chests and big chests

- Chest objects are numbered 0–5 in drawing order; chest `i` gets attribute `0x58 + i` on its 2 × 2 (big chest 4 × 3) cells and position `dung_chest_locations[i]` (`src/dungeon.c:3858` `Dungeon_LoadObjectAttribute`).
- Contents: `kDungeonRoomChests` holds 3-byte records `u16 room (bit 15 = big chest), u8 item`; the n-th record for the room is chest n (`src/dungeon.c:5704` `OpenChestForItem`; `src/assets.h:27` `kDungeonRoomChests`). Opened: `dung_savegame_state_bits & kChestOpenMasks[i]` (`src/dungeon.c:112` `kChestOpenMasks`).
- Chests open only when Link faces up (`src/player.c:3795` `Link_PerformOpenChest`); big chests and big-key locks need the dungeon's big key (`link_bigkey`).
- Rooms with chest-revealing tags hide chests until the puzzle is solved (`RoomTag_OperateChestReveal`, `src/dungeon.c:4640` `RoomTag_OperateChestReveal`).
- Minigame chests use attribute `0x63` and `minigame_credits` (`src/dungeon.c:5828` `OpenMiniGameChest`).
- Pots: secrets per room in `kDungeonSecrets` (`u16 pos, u8 data`), tracked in `pots_revealed_in_room` (`src/dungeon.c:5598` `RevealPotItem`).

### 7.6 Room tags (puzzles and events)

`Dungeon_HandleRoomTags` runs `kDungTagroutines[dung_hdr_tag[0]]` and `[dung_hdr_tag[1]]` every frame (`src/dungeon.c:4280` `Dungeon_HandleRoomTags`; table `src/dungeon.c:201` `kDungTagroutines`). Groups by tag value:

| Tag | Routine | Trigger → result (from the routine) |
|---|---|---|
| `0x01`–`0x08` | `RoomTag_NorthWestTrigger`, `Dung_TagRoutine_0x2A` .. `Dung_TagRoutine_0x30` | While Link is in the NW, NE, SW, SE quadrant, W, E, N or S half: all enemies on screen dead → shutters open (`RoomTag_QuadrantTrigger`) |
| `0x09` | `RoomTag_QuadrantTrigger` | All enemies on screen dead → shutters open |
| `0x0A` | `RoomTag_RoomTrigger` | All enemies in the room dead → shutters open |
| `0x0B`–`0x13` | same set as `0x01`–`0x09` | Shutters follow `dung_flag_movable_block_was_pushed` (open while the block has been pushed) |
| `0x14` | `RoomTag_RoomTrigger_BlockDoor` | `dung_flag_statechange_waterpuzzle` set → shutters open |
| `0x15` | `RoomTag_PrizeTriggerDoorDoor` | This dungeon's pendant/crystal owned → shutters open |
| `0x16` | `RoomTag_SwitchTrigger_HoldDoor` | Shutters open while a floor switch is held down (Link, a block or a Somaria block) |
| `0x17` | `RoomTag_SwitchTrigger_ToggleDoor` | Stepping onto a floor switch (`0x23`/`0x24`) toggles the shutters |
| `0x18`–`0x1A` | `RoomTag_WaterOff`, `RoomTag_WaterOn`, `RoomTag_WaterGate` | Water level changes |
| `0x1B` | `Dung_TagRoutine_0x1B` | Empty |
| `0x1C`–`0x1F` | `RoomTag_MovingWall_East`, `RoomTag_MovingWall_West`, `RoomTag_MovingWallTorchesCheck` | Moving wall (needs 4 lit torches unless the water-puzzle flag is set) |
| `0x20` | `RoomTag_Switch_ExplodingWall` | Floor switch → blast wall opens |
| `0x21`, `0x23`, `0x34`–`0x37`, `0x39`, `0x3A` | `RoomTag_Holes0`, `Dung_TagRoutine_0x23`, `Dung_TagRoutine_0x34` .. `Dung_TagRoutine_0x37`, `Dung_TagRoutine_0x39`, `Dung_TagRoutine_0x3A` | Standing on a switch tile swaps the floor overlay: star tile `0x3B` selects one overlay, `0x3A` or floor switch `0x23` the other (holes appear or vanish) |
| `0x22`, `0x3B` | `RoomTag_ChestHoles0`, `Dung_TagRoutine_0x3B` | After chest 0 of the room has been opened, a floor overlay loads once |
| `0x24` | `RoomTag_Holes2` | Switch → overlay 5 loads once |
| `0x25` | `RoomTag_GetHeartForPrize` | Boss beaten (`0x8000` room bit) and prize not owned → prize falls |
| `0x26` | `RoomTag_KillRoomBlock` | Link in the SE quadrant and screen clear → sound, tag cleared (effect not traced) |
| `0x27` | `RoomTag_TriggerChest` | Floor switch → hidden chests appear |
| `0x28` | `RoomTag_PullSwitchExplodingWall` | `dung_flag_statechange_waterpuzzle` set → blast wall opens |
| `0x29`–`0x31` | same set as `0x01`–`0x09` | Enemies cleared → hidden chests appear (`RoomTag_OperateChestReveal`) |
| `0x32` | `RoomTag_RoomTrigger` | All enemies in the room dead → hidden chests appear |
| `0x33` | `RoomTag_TorchPuzzleDoor` | Shutters open while 4 or more torches are lit |
| `0x38` | `RoomTag_Agahnim` | Agahnim event (exit after the fight) |
| `0x3C` | `RoomTag_PushBlockForChest` | Block pushed → hidden chests appear |
| `0x3D` | `RoomTag_GanonDoor` | All counted enemies gone → cutscene, submodule 26 |
| `0x3E` | `RoomTag_TorchPuzzleChest` | 4 torches lit → hidden chests appear |
| `0x3F` | `RoomTag_RekillableBoss` | Room clear → menus unblocked, tag cleared |

Supporting functions: switch detection `RoomTag_MaybeCheckShutters` (floor switch attributes `0x23`/`0x24` under `(x−1, y+14)`) and `RoomTag_CheckForPressedSwitch` (also star tiles `0x3A`/`0x3B`) (`src/dungeon.c:4974` `RoomTag_MaybeCheckShutters`, `src/dungeon.c:5006` `RoomTag_CheckForPressedSwitch`, `src/dungeon.c:5001` `RoomTag_GetTilemapCoords`); room-clear tests `Sprite_CheckIfRoomIsClear` / `Sprite_CheckIfScreenIsClear` (section 4.2). Tag numbers with names like `Dung_TagRoutine_0x2A` sit at several table positions; read the table rather than the name. Tag groupings above are read from the routines; the in-game puzzle descriptions are inferred.

### 7.7 Other interactive objects

| Object | Where | Source |
|---|---|---|
| Push blocks | Attribute `0x70 + slot`, `dung_replacement_tile_state[slot] == 0`; pushed by walking into them (`tiledetect_var2`), animated by `Dungeon_PushBlock_Handler`; positions saved globally in `movable_block_datas` | `src/dungeon.c:3641` `DrawObjects_PushableBlock`; `src/dungeon.c:5456` `Dungeon_PushBlock_Handler`; `src/player.c:4076` `StartMovementCollisionChecks_Y_HandleIndoors` |
| Pots | `0x70 + slot`, state `0x1111`; lift with A or hit with hammer | `src/dungeon.c:3596` `RoomDraw_SinglePot`; `src/dungeon.c:5517` `Dungeon_LiftAndReplaceLiftable` |
| Hammer pegs | `0x70 + slot`, state `0x4040` | `src/dungeon.c:3628` `RoomDraw_HammerPegSingle`; `src/dungeon.c:5562` `HandleItemTileAction_Dungeon` |
| Torches | `0xC0 + n`; lit state = `dung_object_tilemap_pos[...] & 0x8000`; lit torches time out (`dung_torch_timers`) | `src/dungeon.c:3655` `DrawObjects_LightableTorch`; `src/dungeon.c:6082` `Dungeon_ExtinguishTorch` |
| Crystal pegs and switches | `0x66`/`0x67`, flipped with `orange_blue_barrier_state`; the switch is sprite type `0x1E` | `src/dungeon.c:4271` `Dungeon_FlipCrystalPegAttribute` |
| Bombable floor | Replaceable state `0x3030`–`0x3333`; one hard-coded room (101) | `src/dungeon.c:3611` `RoomDraw_BombableFloor` |
| Blast walls | Door type `0x30`; opened by room tags `0x20`/`0x28`; `dung_blastwall_flag_x/y` | `src/dungeon.c:4555` `Dung_TagRoutine_BlastWallStuff`; `src/dungeon.c:4244` `Door_LoadBlastWallAttr` |
| Conveyors, ice, spike floors | Attributes `0x68`–`0x6B`, `0x0E`/`0x0F`, `0x0D` | `src/player.c:5902` `Link_ApplyConveyor`; `src/player.c:5302` `TileDetect_MainHandler` |
| Water | Water tags alter attributes (`Dungeon_SetAttrForActivatedWater`); deep water `0x08` | `src/dungeon.c:5979` `Dungeon_SetAttrForActivatedWater`; `src/dungeon.c:4794` `RoomTag_WaterOff` |
| Dark rooms | `dung_want_lights_out` (header byte 0 bit 0); `hdr_dungeon_dark_with_lantern` | `src/dungeon.c:3670` `Dungeon_LoadHeader`; `src/hud.c:1343` `Hud_RestoreTorchBackground` |

### 7.8 Layers

Indoors there are two playfields: BG2 (upper, `dung_bg2_attr_table`) and BG1 (lower, `dung_bg1_attr_table`). Link changes layer on swap-layer in-room stairs, on doorways `0x90`–`0x9F`/`0xA8`–`0xAF`, when falling (`HandleLayerOfDestination`) and after deep water when `TS_copy == 0` (`src/player.c:89` `Dungeon_HandleLayerChange`; `src/player.c:4076` `StartMovementCollisionChecks_Y_HandleIndoors`). Sprites carry their own `sprite_floor`.

## 8. What the navigation layer will need

| Need | Data sources |
|---|---|
| Walls and openings | Indoors: `dung_bg2_attr_table` / `dung_bg1_attr_table` (choose by `link_is_on_lower_level`; check both in collision modes 1–3). Outdoors: `Overworld_GetTileAttributeAtLocation`. Solid = values that set `R14` in section 2.1. Room edges: `Dungeon_TryScreenEdgeTransition` thresholds; area edges: `OverworldHandleTransitions`. |
| Doors, entrances, exits | Live doors: `door_type_and_slot`, `dung_door_direction`, `dung_door_tilemap_address`, `dung_door_opened_incl_adjacent`, `dung_flag_trapdoors_down`; attribute ranges `0x80`–`0xAF` (open) and `0xF0`–`0xFF` (closed). Any room: `GetRoomDoorInfo`. Overworld: `kOverworld_Entrance_Pos/Area/Id`, door map8 pairs `kOverworld_Entrance_Tab0/Tab1`, exits `kExitData_*`, special areas `kSpecialSwitchArea_*`, warp tiles `0x4B`. |
| Items and chests | Chests: attributes `0x58`–`0x5D`, `dung_chest_locations`, `kDungeonRoomChests`, opened bits in `dung_savegame_state_bits`. Loose items: sprites of type `0xD8`–`0xE6`. Pots: `0x70`+ with state `0x1111`. Hidden secrets: `kOverworldSecrets`, `kDungeonSecrets` (whether to reveal them is a design decision). |
| Hazards | Pits `0x20`, `0xB0`–`0xBD`; deep water `0x08`; spikes `0x44`, spike floor `0x0D`; ice `0x0E`/`0x0F`; conveyors `0x68`–`0x6B`; enemies (sprites with `sprite_flags4 & 0x40` clear, `sprite_bump_damage`); hurting pits `kDungeonPitsHurtPlayer`. |
| Ledges and jumps | `0x28`–`0x2F` with the directions in section 2.1; outdoor corners `0x4C`–`0x4F`; landing found by `Link_FindValidLandingTile_North` / `_DiagonalNorth` (`src/player.c:4675` `Link_FindValidLandingTile_North`, `src/player.c:4718` `Link_FindValidLandingTile_DiagonalNorth`). |
| Stairs and level changes | `0x1D`–`0x1F`, `0x3D`–`0x3F` (in-room), `0x26`/`0x38`/`0x39`/`0x5E`/`0x5F` + `0x30`–`0x37` (inter-room), destinations in `dung_hdr_travel_destinations`. |
| Interactables | Readable tiles `0x54` (A while facing up; outdoors `kOverworld_SignText`, indoors `kDungeonRoomTeleMsg`); liftables `0x50`–`0x56` with glove level; pots, blocks, pegs `0x70`–`0x7F`; torches `0xC0`–`0xCF`; NPCs = a list by `sprite_type`, still to be written (`sprite_flags4 & 0x40` doesn't mark them, section 4.2); gravestones `0x42`; dig spots `0x48`/`0x4A`. |
| Puzzle elements | `dung_hdr_tag[0..1]` with the table in section 7.6; floor switches `0x23`/`0x24`, star tiles `0x3A`/`0x3B`, crystal pegs `0x66`/`0x67` and switch sprite `0x1E`, push blocks, torches, moving walls, water tags. |
| Position and facing | `link_x_coord`, `link_y_coord`, `link_direction_facing`, the reference points in section 1, `BG2HOFS_copy2`/`BG2VOFS_copy2` for "on screen". |

## 9. What is on screen, measured

Measured 2026-12-30 with the game's own code and no window, on the 13 chapter replays: 12,602 moments, one every 60 frames while Link could be walking (4,270 outdoors, 8,332 indoors). The program is local only (`tmp/navigation/survey.c`).

| Fact | Result |
|---|---|
| Walking speed | 1.5 pixels a frame, 90 a second (`kSpeedMod`, `src/player.c:5754`): the 256 × 224 view takes about 3 seconds to cross |
| Sound of walking into a wall | None. In Link's house, 12 seconds of walking into all four walls made no sound request |
| Things in view, without pots, bushes and rocks (doors, stairs, chests, pits, items, people, enemies, other sprites) | Median 3; 7 or fewer in 90% of moments; at most 18; none in 5% |
| Pots, bushes and rocks in view (touching ones count as one group) | None in 55% of moments; 4 groups or fewer in 90%; at most 20 |
| Something solid within 16 pixels (one step square) of Link on at least one of four sides | 76% of moments |
| Distance from Link to the first solid thing, each of four ways | Within 32 pixels 42%, within 64 pixels 60%, within 128 pixels 80%; nothing before the edge of the view 15% |

Overworld doors: all 84 entrances taken in the replays were at their `kOverworld_Entrance_Pos` entry. Testing the tile to the right for a door pair recognised 80 of them a second before Link went in. The others were castle doors that open as he reaches them (entrances `0x04` twice, `0x24`) and one entered while not facing up (`0x43`), so a door finder needs those cases too.

## Appendix: sprite types

Generated from `kSpriteActiveRoutines` (`src/sprite_main.c:465` `kSpriteActiveRoutines`) and `kSpritePrep_Main` (`src/sprite_main.c:713` `kSpritePrep_Main`). These are code symbols, not player-facing names.

| Type | `kSpriteActiveRoutines` | `kSpritePrep_Main` |
|---|---|---|
| `0x00` | `Sprite_Raven` | `SpritePrep_Raven` |
| `0x01` | `Sprite_01_Vulture_bounce` | `SpritePrep_Vulture` |
| `0x02` | `Sprite_02_StalfosHead` | `SpritePrep_DoNothingA` |
| `0x03` | `NULL` | `NULL` |
| `0x04` | `Sprite_PullSwitch_bounce` | `SpritePrep_Switch` |
| `0x05` | `Sprite_PullSwitch_bounce` | `SpritePrep_DoNothingA` |
| `0x06` | `Sprite_PullSwitch_bounce` | `SpritePrep_Switch` |
| `0x07` | `Sprite_PullSwitch_bounce` | `SpritePrep_SwitchFacingUp` |
| `0x08` | `Sprite_08_Octorok` | `SpritePrep_Octorok` |
| `0x09` | `Sprite_09_GiantMoldorm` | `SpritePrep_Moldorm` |
| `0x0A` | `Sprite_08_Octorok` | `SpritePrep_Octorok` |
| `0x0B` | `Sprite_0B_Cucco` | `SpritePrep_DoNothingA` |
| `0x0C` | `Sprite_0C_OctorokStone` | `SpritePrep_DoNothingA` |
| `0x0D` | `Sprite_0D_Buzzblob` | `SpritePrep_DoNothingA` |
| `0x0E` | `Sprite_0E_Snapdragon` | `SpritePrep_DoNothingA` |
| `0x0F` | `Sprite_0F_Octoballoon` | `SpritePrep_Octoballoon` |
| `0x10` | `Sprite_10_OctoballoonBaby` | `SpritePrep_DoNothingA` |
| `0x11` | `Sprite_11_Hinox` | `SpritePrep_DoNothingA` |
| `0x12` | `Sprite_12_Moblin` | `SpritePrep_DoNothingA` |
| `0x13` | `Sprite_13_MiniHelmasaur` | `SpritePrep_MiniHelmasaur` |
| `0x14` | `Sprite_14_ThievesTownGrate` | `SpritePrep_ThievesTownGrate` |
| `0x15` | `Sprite_15_Antifairy` | `SpritePrep_Antifairy` |
| `0x16` | `Sprite_16_Elder_bounce` | `SpritePrep_Sage` |
| `0x17` | `Sprite_17_Hoarder` | `SpritePrep_DoNothingA` |
| `0x18` | `Sprite_18_MiniMoldorm` | `SpritePrep_MiniMoldorm_bounce` |
| `0x19` | `Sprite_19_Poe` | `SpritePrep_Poe` |
| `0x1A` | `Sprite_1A_Smithy` | `SpritePrep_Smithy` |
| `0x1B` | `Sprite_1B_Arrow` | `SpritePrep_DoNothingA` |
| `0x1C` | `Sprite_1C_Statue` | `SpritePrep_Statue` |
| `0x1D` | `Sprite_1D_FluteQuest` | `SpritePrep_IgnoreProjectiles` |
| `0x1E` | `Sprite_1E_CrystalSwitch` | `SpritePrep_CrystalSwitch` |
| `0x1F` | `Sprite_1F_SickKid` | `SpritePrep_SickKid` |
| `0x20` | `Sprite_20_Sluggula` | `SpritePrep_DoNothingA` |
| `0x21` | `Sprite_21_WaterSwitch` | `SpritePrep_WaterLever` |
| `0x22` | `Sprite_22_Ropa` | `SpritePrep_DoNothingA` |
| `0x23` | `Sprite_23_RedBari` | `SpritePrep_Bari` |
| `0x24` | `Sprite_23_RedBari` | `SpritePrep_Bari` |
| `0x25` | `Sprite_25_TalkingTree` | `SpritePrep_TalkingTree` |
| `0x26` | `Sprite_26_HardhatBeetle` | `SpritePrep_HardhatBeetle` |
| `0x27` | `Sprite_27_Deadrock` | `SpritePrep_DoNothingA` |
| `0x28` | `Sprite_28_DarkWorldHintNPC` | `SpritePrep_Storyteller` |
| `0x29` | `Sprite_HumanMulti_1` | `SpritePrep_Adults` |
| `0x2A` | `Sprite_SweepingLady` | `SpritePrep_IgnoreProjectiles` |
| `0x2B` | `Sprite_2B_Hobo` | `SpritePrep_Hobo` |
| `0x2C` | `Sprite_Lumberjacks` | `SpritePrep_MagicBat` |
| `0x2D` | `Sprite_2D_TelepathicTile` | `SpritePrep_IgnoreProjectiles` |
| `0x2E` | `Sprite_2E_FluteKid` | `SpritePrep_FluteKid` |
| `0x2F` | `Sprite_MazeGameLady` | `SpritePrep_IgnoreProjectiles` |
| `0x30` | `Sprite_MazeGameGuy` | `SpritePrep_IgnoreProjectiles` |
| `0x31` | `Sprite_FortuneTeller` | `SpritePrep_FortuneTeller` |
| `0x32` | `Sprite_QuarrelBros` | `SpritePrep_IgnoreProjectiles` |
| `0x33` | `Sprite_33_RupeePull` | `SpritePrep_RupeePull` |
| `0x34` | `Sprite_YoungSnitchLady` | `SpritePrep_Snitch_bounce_2` |
| `0x35` | `Sprite_InnKeeper` | `SpritePrep_Snitch_bounce_3` |
| `0x36` | `Sprite_Witch` | `SpritePrep_IgnoreProjectiles` |
| `0x37` | `Sprite_37_Waterfall` | `SpritePrep_IgnoreProjectiles` |
| `0x38` | `Sprite_38_EyeStatue` | `SpritePrep_DoNothingA` |
| `0x39` | `Sprite_39_Locksmith` | `SpritePrep_Locksmith` |
| `0x3A` | `Sprite_3A_MagicBat` | `SpritePrep_MagicBat` |
| `0x3B` | `Sprite_DashItem` | `SpritePrep_BonkItem` |
| `0x3C` | `Sprite_TroughBoy` | `SpritePrep_IgnoreProjectiles` |
| `0x3D` | `Sprite_OldSnitchLady` | `SpritePrep_Snitch_bounce_1` |
| `0x3E` | `Sprite_17_Hoarder` | `SpritePrep_DoNothingA` |
| `0x3F` | `Sprite_TutorialGuardOrBarrier` | `SpritePrep_DoNothingA` |
| `0x40` | `Sprite_TutorialGuardOrBarrier` | `SpritePrep_AgahnimsBarrier` |
| `0x41` | `Sprite_41_BlueGuard` | `SpritePrep_StandardGuard` |
| `0x42` | `Sprite_41_BlueGuard` | `SpritePrep_StandardGuard` |
| `0x43` | `Sprite_41_BlueGuard` | `SpritePrep_StandardGuard` |
| `0x44` | `Sprite_44_BluesainBolt` | `SpritePrep_TrooperAndArcherSoldier` |
| `0x45` | `Sprite_45_HogSpearMan` | `SpritePrep_TrooperAndArcherSoldier` |
| `0x46` | `Sprite_46_BlueArcher` | `SpritePrep_TrooperAndArcherSoldier` |
| `0x47` | `Sprite_47_GreenBushGuard` | `SpritePrep_TrooperAndArcherSoldier` |
| `0x48` | `Sprite_48_RedJavelinGuard` | `SpritePrep_TrooperAndArcherSoldier` |
| `0x49` | `Sprite_49_RedBushGuard` | `SpritePrep_TrooperAndArcherSoldier` |
| `0x4A` | `Sprite_4A_BombGuard` | `SpritePrep_TrooperAndArcherSoldier` |
| `0x4B` | `Sprite_4B_GreenKnifeGuard` | `SpritePrep_WeakGuard` |
| `0x4C` | `Sprite_4C_Geldman` | `SpritePrep_Geldman` |
| `0x4D` | `Sprite_4D_Toppo` | `SpritePrep_Kyameron` |
| `0x4E` | `Sprite_4E_Popo` | `SpritePrep_Popo` |
| `0x4F` | `Sprite_4E_Popo` | `SpritePrep_Popo2` |
| `0x50` | `Sprite_50_Cannonball` | `SpritePrep_DoNothingA` |
| `0x51` | `Sprite_51_ArmosStatue` | `SpritePrep_DoNothingD` |
| `0x52` | `Sprite_52_KingZora` | `SpritePrep_KingZora` |
| `0x53` | `Sprite_53_ArmosKnight` | `SpritePrep_ArmosKnight` |
| `0x54` | `Sprite_54_Lanmolas` | `SpritePrep_Lanmolas` |
| `0x55` | `Sprite_55_Zora` | `SpritePrep_SwimmingZora` |
| `0x56` | `Sprite_56_WalkingZora` | `SpritePrep_WalkingZora` |
| `0x57` | `Sprite_57_DesertStatue` | `SpritePrep_DesertStatue` |
| `0x58` | `Sprite_58_Crab` | `SpritePrep_DoNothingA` |
| `0x59` | `Sprite_59_LostWoodsBird` | `SpritePrep_LostWoodsBird` |
| `0x5A` | `Sprite_5A_LostWoodsSquirrel` | `SpritePrep_LostWoodsSquirrel` |
| `0x5B` | `Sprite_5B_Spark_Clockwise` | `SpritePrep_Spark` |
| `0x5C` | `Sprite_5B_Spark_Clockwise` | `SpritePrep_Spark` |
| `0x5D` | `Sprite_5D_Roller_VerticalDownFirst` | `SpritePrep_Roller_VerticalDownFirst` |
| `0x5E` | `Sprite_5D_Roller_VerticalDownFirst` | `SpritePrep_RollerUpDown` |
| `0x5F` | `Sprite_5D_Roller_VerticalDownFirst` | `SpritePrep_Roller_HorizontalRightFirst` |
| `0x60` | `Sprite_5D_Roller_VerticalDownFirst` | `SpritePrep_RollerLeftRight` |
| `0x61` | `Sprite_61_Beamos` | `SpritePrep_DoNothingA` |
| `0x62` | `Sprite_62_MasterSword` | `SpritePrep_MasterSword` |
| `0x63` | `Sprite_63_DebirandoPit` | `SpritePrep_DebirandoPit` |
| `0x64` | `Sprite_64_Debirando` | `SpritePrep_FireDebirando` |
| `0x65` | `Sprite_65_ArcheryGame` | `SpritePrep_ArrowGame_bounce` |
| `0x66` | `Sprite_66_WallCannonVerticalLeft` | `SpritePrep_WallCannon` |
| `0x67` | `Sprite_66_WallCannonVerticalLeft` | `SpritePrep_WallCannon` |
| `0x68` | `Sprite_66_WallCannonVerticalLeft` | `SpritePrep_WallCannon` |
| `0x69` | `Sprite_66_WallCannonVerticalLeft` | `SpritePrep_WallCannon` |
| `0x6A` | `Sprite_6A_BallNChain` | `SpritePrep_DoNothingA` |
| `0x6B` | `Sprite_6B_CannonTrooper` | `SpritePrep_DoNothingA` |
| `0x6C` | `Sprite_6C_MirrorPortal` | `SpritePrep_DoNothingA` |
| `0x6D` | `Sprite_6D_Rat` | `SpritePrep_Rat` |
| `0x6E` | `Sprite_6E_Rope` | `SpritePrep_Rope` |
| `0x6F` | `Sprite_6F_Keese` | `SpritePrep_Keese` |
| `0x70` | `Sprite_70_KingHelmasaurFireball` | `SpritePrep_DoNothingG` |
| `0x71` | `Sprite_71_Leever` | `SpritePrep_FairyPond` |
| `0x72` | `Sprite_72_FairyPond` | `SpritePrep_IgnoreProjectiles` |
| `0x73` | `Sprite_73_UncleAndPriest` | `SpritePrep_UncleAndPriest_bounce` |
| `0x74` | `Sprite_RunningMan` | `SpritePrep_RunningMan` |
| `0x75` | `Sprite_BottleVendor` | `SpritePrep_IgnoreProjectiles` |
| `0x76` | `Sprite_76_Zelda` | `SpritePrep_Zelda_bounce` |
| `0x77` | `Sprite_15_Antifairy` | `SpritePrep_Antifairy` |
| `0x78` | `Sprite_78_MrsSahasrahla` | `SpritePrep_MrsSahasrahla` |
| `0x79` | `Sprite_79_Bee` | `SpritePrep_OverworldBonkItem` |
| `0x7A` | `Sprite_7A_Agahnim` | `SpritePrep_Agahnim` |
| `0x7B` | `Sprite_7B_AgahnimBalls` | `SpritePrep_DoNothingG` |
| `0x7C` | `Sprite_7C_GreenStalfos` | `SpritePrep_GreenStalfos` |
| `0x7D` | `Sprite_7D_BigSpike` | `SpritePrep_BigSpike` |
| `0x7E` | `Sprite_7E_Firebar_Clockwise` | `SpritePrep_FireBar` |
| `0x7F` | `Sprite_7E_Firebar_Clockwise` | `SpritePrep_FireBar` |
| `0x80` | `Sprite_80_Firesnake` | `SpritePrep_DoNothingG` |
| `0x81` | `Sprite_81_Hover` | `SpritePrep_DoNothingG` |
| `0x82` | `Sprite_82_AntifairyCircle` | `SpritePrep_AntifairyCircle` |
| `0x83` | `Sprite_83_GreenEyegore` | `SpritePrep_Eyegore` |
| `0x84` | `Sprite_83_GreenEyegore` | `SpritePrep_Eyegore` |
| `0x85` | `Sprite_85_YellowStalfos` | `SpritePrep_DoNothingG` |
| `0x86` | `Sprite_86_Kodongo` | `SpritePrep_Kodongo` |
| `0x87` | `Sprite_87_KodongoFire` | `SpritePrep_DoNothingG` |
| `0x88` | `Sprite_88_Mothula` | `SpritePrep_Mothula` |
| `0x89` | `Sprite_89_MothulaBeam` | `SpritePrep_DoNothingG` |
| `0x8A` | `Sprite_8A_SpikeBlock` | `SpritePrep_Spike` |
| `0x8B` | `Sprite_8B_Gibdo` | `SpritePrep_DoNothingG` |
| `0x8C` | `Sprite_8C_Arrghus` | `SpritePrep_Arrghus` |
| `0x8D` | `Sprite_8D_Arrghi` | `SpritePrep_Arrghi` |
| `0x8E` | `Sprite_8E_Terrorpin` | `SpritePrep_DoNothingG` |
| `0x8F` | `Sprite_8F_Blob` | `SpritePrep_Blob` |
| `0x90` | `Sprite_90_Wallmaster` | `SpritePrep_DoNothingG` |
| `0x91` | `Sprite_91_StalfosKnight` | `SpritePrep_DoNothingG` |
| `0x92` | `Sprite_92_HelmasaurKing` | `SpritePrep_HelmasaurKing` |
| `0x93` | `Sprite_93_Bumper` | `SpritePrep_Bumper` |
| `0x94` | `Sprite_94_Pirogusu` | `SpritePrep_DoNothingA` |
| `0x95` | `Sprite_95_LaserEyeLeft` | `SpritePrep_LaserEye_bounce` |
| `0x96` | `Sprite_95_LaserEyeLeft` | `SpritePrep_LaserEye_bounce` |
| `0x97` | `Sprite_95_LaserEyeLeft` | `SpritePrep_LaserEye_bounce` |
| `0x98` | `Sprite_95_LaserEyeLeft` | `SpritePrep_LaserEye_bounce` |
| `0x99` | `Sprite_99_Pengator` | `SpritePrep_DoNothingA` |
| `0x9A` | `Sprite_9A_Kyameron` | `SpritePrep_Kyameron` |
| `0x9B` | `Sprite_9B_Wizzrobe` | `SpritePrep_DoNothingA` |
| `0x9C` | `Sprite_9C_Zoro` | `SpritePrep_Zoro` |
| `0x9D` | `Sprite_9C_Zoro` | `SpritePrep_Babasu` |
| `0x9E` | `Sprite_9E_HauntedGroveOstritch` | `SpritePrep_HauntedGroveOstritch` |
| `0x9F` | `Sprite_9F_HauntedGroveRabbit` | `SpritePrep_HauntedGroveAnimal` |
| `0xA0` | `Sprite_A0_HauntedGroveBird` | `SpritePrep_HauntedGroveAnimal` |
| `0xA1` | `Sprite_A1_Freezor` | `SpritePrep_MoveDown_8px` |
| `0xA2` | `Sprite_A2_Kholdstare` | `SpritePrep_Kholdstare` |
| `0xA3` | `Sprite_A3_KholdstareShell` | `SpritePrep_KholdstareShell` |
| `0xA4` | `Sprite_A4_FallingIce` | `SpritePrep_FallingIce` |
| `0xA5` | `Sprite_Zazak_Main` | `SpritePrep_Zazakku` |
| `0xA6` | `Sprite_Zazak_Main` | `SpritePrep_Zazakku` |
| `0xA7` | `Sprite_A7_Stalfos` | `SpritePrep_Stalfos` |
| `0xA8` | `Sprite_A8_GreenZirro` | `SpritePrep_Bomber` |
| `0xA9` | `Sprite_A8_GreenZirro` | `SpritePrep_Bomber` |
| `0xAA` | `Sprite_AA_Pikit` | `SpritePrep_DoNothingC` |
| `0xAB` | `Sprite_AB_CrystalMaiden` | `SpritePrep_DoNothingH` |
| `0xAC` | `Sprite_AC_Apple` | `SpritePrep_OverworldBonkItem` |
| `0xAD` | `Sprite_AD_OldMan` | `SpritePrep_OldMan_bounce` |
| `0xAE` | `Sprite_AE_Pipe_Down` | `SpritePrep_DoNothingA` |
| `0xAF` | `Sprite_AE_Pipe_Down` | `SpritePrep_DoNothingA` |
| `0xB0` | `Sprite_AE_Pipe_Down` | `SpritePrep_DoNothingA` |
| `0xB1` | `Sprite_AE_Pipe_Down` | `SpritePrep_DoNothingA` |
| `0xB2` | `Sprite_B2_PlayerBee` | `SpritePrep_NiceBee` |
| `0xB3` | `Sprite_B3_PedestalPlaque` | `SpritePrep_PedestalPlaque` |
| `0xB4` | `Sprite_B4_PurpleChest` | `SpritePrep_PurpleChest` |
| `0xB5` | `Sprite_B5_BombShop` | `SpritePrep_BombShoppe` |
| `0xB6` | `Sprite_B6_Kiki` | `SpritePrep_Kiki` |
| `0xB7` | `Sprite_B7_BlindMaiden` | `SpritePrep_BlindMaiden` |
| `0xB8` | `Sprite_B8_DialogueTester` | `SpritePrep_DoNothingA` |
| `0xB9` | `Sprite_B9_BullyAndPinkBall` | `SpritePrep_BullyAndVictim` |
| `0xBA` | `Sprite_BA_Whirlpool` | `SpritePrep_Whirlpool` |
| `0xBB` | `Sprite_BB_Shopkeeper` | `SpritePrep_Shopkeeper` |
| `0xBC` | `Sprite_BC_Drunkard` | `SpritePrep_IgnoreProjectiles` |
| `0xBD` | `Sprite_BD_Vitreous` | `SpritePrep_Vitreous` |
| `0xBE` | `Sprite_BE_VitreousEye` | `SpritePrep_MiniVitreous` |
| `0xBF` | `Sprite_BF_Lightning` | `SpritePrep_DoNothingA` |
| `0xC0` | `Sprite_C0_Catfish` | `SpritePrep_Catfish` |
| `0xC1` | `Sprite_C1_CutsceneAgahnim` | `SpritePrep_CutsceneAgahnim` |
| `0xC2` | `Sprite_C2_Boulder` | `SpritePrep_DoNothingA` |
| `0xC3` | `Sprite_C3_Gibo` | `SpritePrep_Gibo` |
| `0xC4` | `Sprite_C4_Thief` | `SpritePrep_DoNothingA` |
| `0xC5` | `Sprite_C5_Medusa` | `SpritePrep_IgnoreProjectiles` |
| `0xC6` | `Sprite_C6_4WayShooter` | `SpritePrep_IgnoreProjectiles` |
| `0xC7` | `Sprite_C7_Pokey` | `SpritePrep_Pokey` |
| `0xC8` | `Sprite_C8_BigFairy` | `SpritePrep_BigFairy` |
| `0xC9` | `Sprite_C9_Tektite` | `SpritePrep_Tektite` |
| `0xCA` | `Sprite_CA_ChainChomp` | `SpritePrep_Chainchomp_bounce` |
| `0xCB` | `Sprite_CB_TrinexxRockHead` | `SpritePrep_Trinexx` |
| `0xCC` | `Sprite_CC` | `SpritePrep_Trinexx` |
| `0xCD` | `Sprite_CD` | `SpritePrep_Trinexx` |
| `0xCE` | `Sprite_CE_Blind` | `SpritePrep_Blind` |
| `0xCF` | `Sprite_CF_Swamola` | `SpritePrep_Swamola` |
| `0xD0` | `Sprite_D0_Lynel` | `SpritePrep_DoNothingA` |
| `0xD1` | `Sprite_D1_BunnyBeam` | `SpritePrep_DoNothingA` |
| `0xD2` | `Sprite_D2_FloppingFish` | `SpritePrep_IgnoreProjectiles` |
| `0xD3` | `Sprite_D3_Stal` | `SpritePrep_RockStal` |
| `0xD4` | `Sprite_D4_Landmine` | `SpritePrep_IgnoreProjectiles` |
| `0xD5` | `Sprite_D5_DigGameGuy` | `SpritePrep_DiggingGameGuy_bounce` |
| `0xD6` | `Sprite_D6_Ganon` | `SpritePrep_Ganon` |
| `0xD7` | `Sprite_D6_Ganon` | `SpritePrep_Ganon` |
| `0xD8` | `Sprite_D8_Heart` | `SpritePrep_Absorbable` |
| `0xD9` | `Sprite_D9_GreenRupee` | `SpritePrep_Absorbable` |
| `0xDA` | `Sprite_D9_GreenRupee` | `SpritePrep_Absorbable` |
| `0xDB` | `Sprite_D9_GreenRupee` | `SpritePrep_Absorbable` |
| `0xDC` | `Sprite_D9_GreenRupee` | `SpritePrep_Absorbable` |
| `0xDD` | `Sprite_D9_GreenRupee` | `SpritePrep_Absorbable` |
| `0xDE` | `Sprite_D9_GreenRupee` | `SpritePrep_Absorbable` |
| `0xDF` | `Sprite_D9_GreenRupee` | `SpritePrep_Absorbable` |
| `0xE0` | `Sprite_D9_GreenRupee` | `SpritePrep_Absorbable` |
| `0xE1` | `Sprite_D9_GreenRupee` | `SpritePrep_Absorbable` |
| `0xE2` | `Sprite_D9_GreenRupee` | `SpritePrep_Absorbable` |
| `0xE3` | `Sprite_E3_Fairy` | `SpritePrep_Fairy` |
| `0xE4` | `Sprite_E4_SmallKey` | `SpritePrep_SmallKey` |
| `0xE5` | `Sprite_E4_SmallKey` | `SpritePrep_BigKey` |
| `0xE6` | `Sprite_D9_GreenRupee` | `SpritePrep_ShieldPickup` |
| `0xE7` | `Sprite_E7_Mushroom` | `SpritePrep_Mushroom` |
| `0xE8` | `Sprite_E8_FakeSword` | `SpritePrep_FakeSword` |
| `0xE9` | `Sprite_E9_PotionShop` | `SpritePrep_PotionShop` |
| `0xEA` | `Sprite_HeartContainer` | `SpritePrep_HeartContainer` |
| `0xEB` | `Sprite_HeartPiece` | `SpritePrep_HeartPiece` |
| `0xEC` | `Sprite_EC_ThrownItem` | `SpritePrep_ThrowableScenery` |
| `0xED` | `Sprite_ED_SomariaPlatform` | `SpritePrep_DoNothingA` |
| `0xEE` | `Sprite_EE_MovableMantle` | `SpritePrep_Mantle` |
| `0xEF` | `Sprite_ED_SomariaPlatform` | `SpritePrep_DoNothingA` |
| `0xF0` | `Sprite_ED_SomariaPlatform` | `SpritePrep_DoNothingA` |
| `0xF1` | `Sprite_ED_SomariaPlatform` | `SpritePrep_DoNothingA` |
| `0xF2` | `Sprite_F2_MedallionTablet` | `SpritePrep_MedallionTable` |

## Labels in the source

Checked 2027-01-01, at the owner's question whether the game has labels of its own for the pathfinder to use. **The game has none.** Everything is a number to it. The labels below were written by people who took the game apart. They are in the source and the extraction tools, and not in the ROM, `zelda3_assets.dat` or the built game (four of them searched for in all three).

| What | Where | Looks like | Use |
|---|---|---|---|
| The things a room is built from | `type0_names`, `type2_names` (`assets/tables.py:4`, `:382`), and comments in `LoadType1ObjectSubtype1` to `3` (`src/dungeon.c:507`, `:1365`, `:1611`) | `121-Barrel`, `128-Bed`, `FDC-Bookshelf`, `13E-Church Pew`, `22-Horz: Rail Thin [L-R]`, `DD-Table / Rock [4-way]`, `FEC-???` | The best clue for "Obstacle" indoors |
| People, enemies and items | Function names (the appendix), and `kSpriteNames` (`assets/tables.py:860`) | `Sprite_0D_Buzzblob`, but `0D:Cucumber` in the other list | Which is which; the two lists often disagree |
| Doors, room tags, effects | `kTagNames`, `kEffectNames` (`assets/tables.py:459`, `:471`) | `Light torches to open` | Puzzles; they tell more than a player sees |
| Areas, entrances, dungeons | `PLACE_NAMES.md`, "Where names come from" and section 8 | `Lost Woods NW` | Some are wrong |
| Outdoor scenery: trees, fences, cliffs, houses | Nowhere | Only numbers, such as those in `kMap16ToMap8` | None |

**What the room labels are worth:**

- **They are used as they are in the extracted rooms** (`assets/dungeon/dungeon-*.yaml`, local): 328 different ones, 15,251 times. Most are walls, ceilings, floors and edges.
- **One label can be several pictures.** The room's tile set decides how a number is drawn: `DD-Table / Rock` is used with 7 tile sets, `38-Statue` with 9, `FEB-Throne/Decor: Object` with 8. Others belong to one, so they should look the same everywhere: `121-Barrel`, `128-Bed`, `4F-Shelf` and `FDC-Bookshelf` are used only with set 3, the inside of houses.
- **Some say nothing:** "???", "N/A", "Decoration".
- **All that Link can walk into have been checked against pictures** since (2027-01-01): `ARTWORK_NAMES.md`.
- **While the game runs,** it keeps only the tiles a thing was drawn with, not its number. The number is still in the room's data (`kDungeonRoom`, `RoomDraw_DrawAllObjects`, `src/dungeon.c:2665`), so a tool can draw each room with the game's own code and note which thing drew each tile. That is what `tools/artwork/` does, and the mod has only the finished table (`src/access/artwork.c`).
- **Never spoken as they are.** The mod's words are its own (`LEGAL.md`, "Other people's work"; `SPEECH_RULES.md`, "Guiding principle").

## Open questions

1. Which of the ledge attributes `0x2A` and `0x2B` faces east and which west, and the exact hop direction of `0x2C`–`0x2F`, are not decoded; test in game before announcing ledge directions.
2. The object behind indoor attributes `0x6C`–`0x6F` (rewritten to `0x02` by a sword hit in `Dungeon_ProcessTorchesAndDoors`) is not identified.
3. Outdoors `0x0B` and the many "walkable" values (`0x05`–`0x07`, `0x14`–`0x17`, `0xD0`–`0xEF`) have no traced special meaning; they may matter to sprites or ancillae.
4. `Overworld_HandleLiftableTiles` and `Overworld_LiftingSmallObj` compute the map8 quarter as `(x & 8 ? 2 : 0) + (y & 8 ? 1 : 0)`, while `Overworld_GetTileAttributeAtLocation` uses `(y & 8 ? 2 : 0) + (x & 8 ? 1 : 0)` (`src/overworld.c:3386` `Overworld_HandleLiftableTiles`; `src/tile_detect.c:14` `Overworld_GetTileAttributeAtLocation`). One of them may read the wrong quarter (possibly an original-game quirk); it only affects the returned attribute.
5. `Overworld_GetTileAttributeAtLocation` ORs only the horizontal flip bit into slope attributes, while the dungeon loader ORs both flip bits (`src/dungeon.c:3839` `Dungeon_LoadBasicAttribute_full`). Whether outdoor diagonal walls can be vertically flipped is unknown.
6. Whether the attribute tables can be read safely in the frames while a room transition is still building them (`Dungeon_LoadAttribute_Selectable`) needs testing; the mod should probably wait for submodule 0.
7. Item ids in `kDungeonRoomChests` need a name table (the receive-item tables in `src/ancilla.c` and `src/player.c` are a likely source) before chest contents can be announced; announcing contents before opening may also be a design question.
8. Collision mode names (section 3) and the in-game meaning of several room tags are inferred from behaviour, not from code comments.
9. Overworld secret meanings for data `0x80`–`0x86` (hole, warp, stairs, bombable cave) are inferred from the map16 numbers substituted.
