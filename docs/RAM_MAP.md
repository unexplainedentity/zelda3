# RAM map

Verified against upstream snesrev/zelda3 commit `45a149d8` on 2026-12-07.

This is the memory reference for the accessibility mod. It explains how the port stores the game's state (`g_ram`, save RAM, `g_zenv`), how the names in `src/variables.h` map to addresses, and lists the variables the mod needs for menus, the HUD, navigation and combat, grouped by topic. Every row cites the defining line (`path:line` plus the symbol name; if a line has drifted, search for the name). Line numbers are those of the upstream commit; files the mod has patched locally (`src/messaging.c`, `src/messaging.h`, `src/select_file.c`) may differ in the working tree. Anything not confirmed in code is marked "(inferred)". Menu cursors are covered in more depth in `docs/UI_SCREENS.md`, dialogue in `docs/TEXT_SYSTEM.md`, input in `docs/INPUT.md`, and tile and object semantics in `docs/NAVIGATION_DATA.md`.

## 1. Memory model

### 1.1 `g_ram`: the SNES work RAM

| Item | Detail | Source |
|---|---|---|
| Definition | `uint8 g_ram[131072]` (0x20000 bytes = 128 KiB) | `src/zelda_rtl.c:15` `g_ram`; `extern` at `src/variables.h:1522` `g_ram` |
| Bank layout | Offsets `0x00000`–`0x0FFFF` are SNES bank `$7E` (`$7E0000`–`$7EFFFF`); offsets `0x10000`–`0x1FFFF` are bank `$7F`. So SNES `$7Exxxx` = `g_ram[0xxxxx]` and `$7Fxxxx` = `g_ram[0x10000 + 0xxxxx]`. The bounds check accepts exactly `g_ram` .. `g_ram + 0x20000`. | `src/zelda_rtl.c:323` `EmuSyncMemoryRegion`; `src/zelda_rtl.c:616` `StateRecorder_ReadNextReplayState` (replay patch masks with `0x1ffff`) |
| Start-up clear | Offsets `0x0000`–`0x1FFF` are zeroed at boot. | `src/zelda_rtl.c:328` `Startup_InitializeMemory` |
| Snapshots | Save states copy all 0x20000 bytes of `g_ram` and the 8 KiB of save RAM. | `src/zelda_rtl.c:364` `InternalSaveLoad` |

Address notation in this file: `$7E0022` means `g_ram[0x0022]`; `$7F2000` means `g_ram[0x12000]`. Community ALttP documents often write the short form `$0022`, which means `$7E0022` (inferred).

### 1.2 `g_zenv`: the runtime environment

`ZeldaEnv` is declared at `src/zelda_rtl.h:17` `ZeldaEnv`; the single instance is `src/zelda_rtl.c:14` `g_zenv`.

| Field | Type | Meaning | Source |
|---|---|---|---|
| `ram` | `uint8 *` | Points at `g_ram`. | `src/zelda_rtl.h:18` `ram`; set at `src/zelda_rtl.c:268` `ZeldaInitialize` |
| `sram` | `uint8 *` | Battery save RAM, 8192 bytes, `calloc`ed. Layout in section 16. Loaded from and written to `saves/sram.dat`. | `src/zelda_rtl.h:19` `sram`; `src/zelda_rtl.c:269` `ZeldaInitialize`; `src/zelda_rtl.c:871` `ZeldaReadSram`; `src/zelda_rtl.c:881` `ZeldaWriteSram` |
| `vram` | `uint16 *` | PPU video RAM (`ppu->vram`). | `src/zelda_rtl.h:20` `vram`; `src/zelda_rtl.c:270` `ZeldaInitialize` |
| `ppu` | `struct Ppu *` | Emulated PPU state (scroll registers, layers). | `src/zelda_rtl.h:21` `ppu` |
| `player` | `struct SpcPlayer *` | Audio (SPC) player. | `src/zelda_rtl.h:22` `player` |
| `dma` | `struct Dma *` | DMA/HDMA state. | `src/zelda_rtl.h:23` `dma` |
| `dialogue_blk` | `MemBlk` | Packed dialogue for the current language (block 0 = dictionary, block 1 = messages). | `src/zelda_rtl.h:25` `dialogue_blk`; set at `src/zelda_rtl.c:772` `ZeldaSetLanguage`; read at `src/messaging.c:2265` `Text_LoadCharacterBuffer` |
| `dialogue_font_blk` | `MemBlk` | Font for the current language. | `src/zelda_rtl.h:26` `dialogue_font_blk` |
| `dialogue_flags` | `uint8` | Bit 0 set = EU-style text encoding. | `src/zelda_rtl.h:27` `dialogue_flags`; `src/messaging.c:2206` `Text_DecodeCmd` |

### 1.3 How `src/variables.h` names map to addresses

Every game variable is a preprocessor macro that dereferences `g_ram` at a fixed offset. Scalars expand to an lvalue of the right width; arrays expand to a typed pointer.

```c
#define link_x_coord (*(uint16*)(g_ram+0x22))   // src/variables.h:20
#define sprite_state ((uint8*)(g_ram+0xDD0))     // src/variables.h:724
```

So `link_x_coord` is the little-endian 16-bit value at `$7E0022`–`$7E0023`, and `sprite_state[k]` is the byte at `$7E0DD0 + k`. The names are lvalues: assigning to them changes game state. Most names follow the original ROM addresses (the hex suffix in names such as `byte_7E0FB6` is the SNES address). Some names alias the same bytes for different game modes, for example `dung_bg2` and `overworld_tileattr` (both `$7E2000`, `src/variables.h:926` `dung_bg2`, `src/variables.h:1416` `overworld_tileattr`), `sprite_where_in_room` and `sprite_where_in_overworld` (both `$7FDF80`, `src/variables.h:1201` `sprite_where_in_room`, `src/variables.h:1407` `sprite_where_in_overworld`), `room_bounds_y` and `ow_scroll_vars0` (both `$7E0600`, `src/variables.h:1463` `room_bounds_y`, `src/variables.h:1472` `ow_scroll_vars0`), and the `attract_*` and `selectfile_*` names that reuse low addresses during the attract demo and file select (`src/variables.h:1247`–`1286` `attract_var12`).

Macros defined outside `variables.h`:

| Name | Where | Note |
|---|---|---|
| `selectfile_R16` and friends | `src/select_file.c:10` `selectfile_R16` | File-select cursor `g_ram[0xC8]`. |
| `adjacent_doors_flags`, `adjacent_doors` | `src/dungeon.c:127` `adjacent_doors_flags` | Scratch at `$7E1100` / `$7E1110`. |
| Spell and effect scratch (`swordbeam_*`, `ether_*`, `bombos_*`) | `src/ancilla.c:28` `swordbeam_temp_x` | Reuse `$7F5800`. |
| `srm_var1` | `src/variables.h:1359` `srm_var1` | Lives in **save RAM**, not `g_ram`: `g_zenv.sram + 0x1FFE`. |

### 1.4 Spare RAM used by the port (`src/features.h`)

The port stores its own settings in bytes the original game never uses.

| Name | Address | Type | Meaning | Source |
|---|---|---|---|---|
| `kRam_APUI00` | `$7E0648` | u8 | Whether music is playing (copied from the APU each frame). | `src/features.h:9` `kRam_APUI00`; `src/zelda_rtl.c:706` `ZeldaRunFrame` |
| `kRam_CrystalRotateCounter` | `$7E0649` | u8 | Timing counter for the polyhedral (crystal) thread. | `src/features.h:10` `kRam_CrystalRotateCounter` |
| `kRam_BugsFixed` | `$7E064A` | u8 | Level of bug fixes applied (`kBugFix_*`). | `src/features.h:11` `kRam_BugsFixed` |
| `enhanced_features0` (`kRam_Features0`) | `$7E064C` | u32 | Bitmask of `kFeatures0_*` enhancements from `zelda3.ini`. | `src/features.h:12` `kRam_Features0`; `src/features.h:51` `enhanced_features0`; flags at `src/features.h:24`–`48` `kFeatures0_ExtendScreen64` .. `kFeatures0_DimFlashes` |
| `msu_curr_sample` | `$7E0650` | u32 | MSU-1 audio position. | `src/features.h:52` `msu_curr_sample` |
| `msu_volume`, `msu_track` | `$7E0654`, `$7E0655` | u8 | MSU-1 state. | `src/features.h:53` `msu_volume` |
| `hud_inventory_order` | `$7E0225` | u8[24] | Custom item-menu order ("4x6 bytes"). | `src/features.h:55` `hud_inventory_order` |
| `hud_cur_item_x`, `hud_cur_item_l`, `hud_cur_item_r` | `$7E0656`–`$7E0658` | u8 | Items on X / L / R when those features are on. | `src/features.h:56` `hud_cur_item_x` |
| `freeRam` | `$7F5BA0` | u8[] | Declared as free; no upstream code reads or writes it (grep at this commit). | `src/variables.h:1189` `freeRam` |
| `msu_resume_info` | `$7FDB60` | u8[64] | MSU resume data. | `src/variables.h:1436` `msu_resume_info` |

The mod must keep its own state in its own C variables, never in these bytes: `CLAUDE.md` hard rule 1 forbids writing game memory, and `g_ram` is compared against the emulator in verification builds and recorded in snapshots (`src/zelda_rtl.c:323` `EmuSyncMemoryRegion`).

## 2. Game mode and state

| Name | Address | Type | Meaning | Source |
|---|---|---|---|---|
| `main_module_index` | `$7E0010` | u8 | Top-level game module; index into `kMainRouting` (table below). | `src/variables.h:3` `main_module_index`; `src/misc.c:324` `Module_MainRouting` |
| `submodule_index` | `$7E0011` | u8 | Step inside the module. 0 is normal play in modules 7 and 9. | `src/variables.h:4` `submodule_index` |
| `subsubmodule_index` | `$7E00B0` | u8 | Step inside the submodule; also the game-over menu cursor (0–2). | `src/variables.h:122` `subsubmodule_index`; `src/messaging.c:747` `GameOver_SaveAndOrContinue` |
| `saved_module_for_menu` | `$7E010C` | u8 | Module to return to when module 14 (menus, dialogue) closes. | `src/variables.h:159` `saved_module_for_menu`; `src/misc.c:944` `Main_ShowTextMessage` |
| `frame_counter` | `$7E001A` | u8 | Incremented once per game-loop frame. | `src/variables.h:13` `frame_counter`; `src/zelda_rtl.c:257` `ZeldaRunGameLoop` |
| `player_is_indoors` | `$7E001B` | u8 | 0 = overworld, 1 = dungeon or interior (any room-based map). | `src/variables.h:14` `player_is_indoors`; `src/dungeon.c:8292` `Dungeon_LoadEntrance` |
| `overworld_map_state` | `$7E0200` | u8 | Overloaded step counter: item-menu state in module 14 submodule 1, map states, and the attribute-loading step in `Dungeon_LoadAttribute_Selectable`. | `src/variables.h:188` `overworld_map_state`; `src/dungeon.c:3803` `Dungeon_LoadAttribute_Selectable` |
| `flag_is_link_immobilized` | `$7E02E4` | u8 | Non-zero: `Link_Main` skips Link's control handler (cutscenes, dialogue). | `src/variables.h:246` `flag_is_link_immobilized`; `src/player.c:134` `Link_Main` |
| `flag_block_link_menu` | `$7E0FFC` | u8 | Non-zero: Start/X/Select are ignored (set during boss fights, inferred; cleared by `RoomTag_RekillableBoss`). | `src/variables.h:791` `flag_block_link_menu`; `src/dungeon.c:6594` `Module07_00_PlayerControl` |
| `flag_custom_spell_anim_active` | `$7E0112` | u8 | Non-zero during special item animations (inferred from the name); also blocks menus. | `src/variables.h:163` `flag_custom_spell_anim_active` |

`main_module_index` values (`src/misc.c:151` `kMainRouting`):

| Value | Handler | Meaning |
|---|---|---|
| `0x00` | `Module00_Intro` | Title / intro |
| `0x01` | `Module01_FileSelect` | File select |
| `0x02` | `Module02_CopyFile` | Copy player |
| `0x03` | `Module03_KILLFile` | Erase player |
| `0x04` | `Module04_NameFile` | Naming keyboard |
| `0x05` | `Module05_LoadFile` | Load the chosen save |
| `0x06` | `Module_PreDungeon` | Load a dungeon/interior entrance |
| `0x07` | `Module07_Dungeon` | Indoor play |
| `0x08` | `Module08_OverworldLoad` | Load overworld |
| `0x09` | `Module09_Overworld` | Overworld play |
| `0x0A` | `Module08_OverworldLoad` | Load special overworld area (`0x80`+) |
| `0x0B` | `Module09_Overworld` | Special overworld area play |
| `0x0C`, `0x0D` | `Module_Unknown0`, `Module_Unknown1` | Unused |
| `0x0E` | `Module0E_Interface` | Menus and dialogue (submodules below) |
| `0x0F` | `Module0F_SpotlightClose` | Iris close (entering/leaving buildings) |
| `0x10` | `Module10_SpotlightOpen` | Iris open |
| `0x11` | `Module11_DungeonFallingEntrance` | Falling into a dungeon from a hole |
| `0x12` | `Module12_GameOver` | Death / game over |
| `0x13` | `Module13_BossVictory_Pendant` | Pendant collected |
| `0x14` | `Module14_Attract` | Attract demo |
| `0x15` | `Module15_MirrorWarpFromAga` | Warp after Agahnim |
| `0x16` | `Module16_BossVictory_Crystal` | Crystal collected |
| `0x17` | `Module17_SaveAndQuit` | Save and quit |
| `0x18` | `Module18_GanonEmerges` | Cutscene |
| `0x19` | `Module19_TriforceRoom` | Ending room |
| `0x1A` | `Module1A_Credits` | Credits |
| `0x1B` | `Module1B_SpawnSelect` | Choose start location |

Module `0x0E` submodules (`src/messaging.c:184` `kMessagingSubmodules`, dispatched by `src/messaging.c:308` `RunInterface`): 1 `Hud_Module_Run` (item menu), 2 `RenderText` (dialogue box; `Main_ShowTextMessage` sets module 14, submodule 2 at `src/misc.c:944` `Main_ShowTextMessage`), 3 `Module0E_03_DungeonMap`, 4 red potion refill, 5 desert prayer, 7 `Messaging_OverworldMap`, 8 green potion, 9 blue potion, 10 `Module0E_0A_FluteMenu`, 11 `Module0E_0B_SaveMenu` (Select menu). Dungeon submodules: `src/dungeon.c:401` `kDungeonSubmodules`; overworld submodules: `src/overworld.c:191` `kOverworldSubmodules`. Both use submodule 0 for normal player control (`Module07_00_PlayerControl`, `Module09_00_PlayerControl`).

## 3. Frame counter and joypad

| Name | Address | Type | Meaning | Source |
|---|---|---|---|---|
| `joypad1H_last` | `$7E00F0` | u8 | Buttons held this frame, high byte: B `0x80`, Y `0x40`, Select `0x20`, Start `0x10`, Up `0x08`, Down `0x04`, Left `0x02`, Right `0x01`. | `src/variables.h:143` `joypad1H_last`; bits at `src/zelda_rtl.h:84`–`94` `kJoypadH_B` .. `kJoypadH_AnyDir` |
| `joypad1L_last` | `$7E00F2` | u8 | Buttons held, low byte: A `0x80`, X `0x40`, L `0x20`, R `0x10`. | `src/variables.h:144` `joypad1L_last`; `src/zelda_rtl.h:79`–`82` `kJoypadL_A` .. `kJoypadL_R` |
| `filtered_joypad_H` | `$7E00F4` | u8 | Newly pressed this frame (high byte): `(cur ^ prev) & cur`. | `src/variables.h:145` `filtered_joypad_H`; `src/nmi.c:155` `NMI_ReadJoypads` |
| `filtered_joypad_L` | `$7E00F6` | u8 | Newly pressed this frame (low byte). | `src/variables.h:146` `filtered_joypad_L` |
| `joypad1H_last2`, `joypad1L_last2` | `$7E00F8`, `$7E00FA` | u8 | Previous frame's held bytes, used for the edge detection. | `src/variables.h:147` `joypad1H_last2`; `src/variables.h:149` `joypad1L_last2` |
| `frame_counter` | `$7E001A` | u8 | See section 2. | `src/variables.h:13` `frame_counter` |

`NMI_ReadJoypads` bit-reverses the 16-bit host input before splitting it, so host bit 0..11 = B, Y, Select, Start, Up, Down, Left, Right, A, X, L, R (`src/nmi.c:155` `NMI_ReadJoypads`; the direction bits 4–7 are confirmed by `src/main.c:746` `kSegmentToButtons`). `ZeldaRunFrame` cancels opposite directions pressed together (`src/zelda_rtl.c:687` `ZeldaRunFrame`). The joypad bytes are written in the NMI step after the game logic of a frame has run (`src/zelda_rtl.c:285` `ZeldaRunFrameInternal`), so game code sees them on the following frame. See `docs/INPUT.md` for the full pipeline.

## 4. Link: position, direction, layer and state

### 4.1 Position and movement

| Name | Address | Type | Meaning | Source |
|---|---|---|---|---|
| `link_y_coord` | `$7E0020` | u16 | Link's Y in world pixels (section 5.3). | `src/variables.h:19` `link_y_coord` |
| `link_x_coord` | `$7E0022` | u16 | Link's X in world pixels. | `src/variables.h:20` `link_x_coord` |
| `link_z_coord` | `$7E0024` | u16 | Height above the ground (jumps, falls). | `src/variables.h:21` `link_z_coord` |
| `link_y_vel`, `link_x_vel` | `$7E0030`, `$7E0031` | s8 | Movement this frame. After collision, `Link_HandleCardinalCollision` recomputes them from the actual position change. | `src/variables.h:32` `link_y_vel`; `src/variables.h:33` `link_x_vel`; `src/player.c:3924` `Link_HandleCardinalCollision` |
| `link_x_coord_prev`, `link_y_coord_prev` | `$7E0FC2`, `$7E0FC4` | u16 | Position at the start of the frame. | `src/variables.h:775` `link_x_coord_prev`; `src/player.c:134` `Link_Main` |
| `link_y_coord_safe_return_lo/hi`, `link_x_coord_safe_return_lo/hi` | `$7E003E`–`$7E0041` | u8 | Position before the current movement step. | `src/variables.h:42` `link_y_coord_safe_return_lo` |
| `link_speed_setting` | `$7E005E` | u8 | Speed class (0 walk, 2 on stairs, 4 near a pit, 16 dashing). | `src/variables.h:70` `link_speed_setting`; `src/player.c:4250` (stairs, in `StartMovementCollisionChecks_Y_HandleIndoors`), `src/player.c:1436` (pit, in `LinkState_Pits`) |
| `link_is_running` | `$7E0372` | u8 | Pegasus-boots dash in progress. | `src/variables.h:342` `link_is_running` |

Link's sprite origin is the top-left of a 16x24 frame (inferred); his movement collision box is `x+0..x+15`, `y+8..y+23` (section 3 of `docs/NAVIGATION_DATA.md`).

### 4.2 Direction

| Name | Address | Type | Meaning | Source |
|---|---|---|---|---|
| `link_direction_facing` | `$7E002F` | u8 | Facing: 0 = up, 2 = down, 4 = left, 6 = right. Code uses `link_direction_facing >> 1` as an index into up/down/left/right offset tables. | `src/variables.h:31` `link_direction_facing`; offsets `{0,0,-1,17}` / `{7,24,8,8}` in `src/dungeon.c:5033` `Dungeon_ProcessTorchesAndDoors` |
| `link_direction` | `$7E0067` | u8 | Direction bits of the current movement, same layout as the D-pad: 8 up, 4 down, 2 left, 1 right. | `src/variables.h:76` `link_direction`; `src/player.c:4002` (set from velocity in `Link_HandleCardinalCollision`) |
| `link_direction_last` | `$7E0026` | u8 | Last non-zero `link_direction`. | `src/variables.h:22` `link_direction_last` |
| `link_last_direction_moved_towards` | `$7E0066` | u8 | Axis direction of the last collision check: 0 up, 1 down, 2 left, 3 right. | `src/variables.h:75` `link_last_direction_moved_towards`; `src/player.c:4061` `StartMovementCollisionChecks_Y` |

### 4.3 Layer

| Name | Address | Type | Meaning | Source |
|---|---|---|---|---|
| `link_is_on_lower_level` | `$7E00EE` | u8 | Indoors: 0 = upper layer, tile checks read `dung_bg2_attr_table`; 1 = lower layer, tile checks read `dung_bg1_attr_table` (offset `+0x1000`). Collision modes 1–3 change it temporarily (see `docs/NAVIGATION_DATA.md` section 3). | `src/variables.h:141` `link_is_on_lower_level`; `src/tile_detect.c:245` `TileDetection_Execute` |
| `link_is_on_lower_level_mirror` | `$7E0476` | u8 | Companion layer flag used for drawing priority and ancilla layer. | `src/variables.h:463` `link_is_on_lower_level_mirror`; `src/ancilla.c:6788` `Ancilla_AddAncilla` |
| `link_tile_below` | `$7E0114` | u8 | Indoors: the last attribute read by `TileDetection_Execute`. `0x8E` here when leaving the room means "exit to overworld". | `src/variables.h:164` `link_tile_below`; `src/dungeon.c:2106` `Dungeon_StartInterRoomTrans_Up` |
| `is_standing_in_doorway` | `$7E006C` | u8 | 0 = not in a doorway, 1 = in a north/south doorway, 2 = in an east/west doorway. | `src/variables.h:81` `is_standing_in_doorway`; `src/player.c:6098` `HandleDoorTransitions` |
| `room_transitioning_flags` | `$7E00EF` | u8 | Set by door attributes `0x90`–`0xAF`: bit 0 toggles Link's layer and bit 1 toggles `cur_palace_index_x2` on the next room change. | `src/variables.h:142` `room_transitioning_flags`; `src/tile_detect.c:476` `TileDetect_ExecuteInner`; `src/dungeon.c:2125` `Dungeon_StartInterRoomTrans_Up` |

### 4.4 State

| Name | Address | Type | Meaning | Source |
|---|---|---|---|---|
| `link_player_handler_state` | `$7E005D` | u8 | Index into `kPlayerHandlers` (table below). | `src/variables.h:69` `link_player_handler_state`; `src/player.c:148` `Link_ControlHandler` |
| `link_is_bunny` | `$7E0056` | u8 | Non-zero: drawn and controlled as the bunny. | `src/variables.h:62` `link_is_bunny` |
| `link_is_bunny_mirror` | `$7E02E0` | u8 | Bunny state used by movement code (no Moon Pearl in the Dark World). | `src/variables.h:242` `link_is_bunny_mirror`; `src/player.c:125` `CheckAbilityToSwim` |
| `link_is_in_deep_water` | `$7E0345` | u8 | Swimming. | `src/variables.h:308` `link_is_in_deep_water` |
| `link_auxiliary_state` | `$7E004D` | u8 | Secondary state: 1 = bounced back from a wall or tile, 2 = airborne after a ledge jump or hop; 0 = none. | `src/variables.h:56` `link_auxiliary_state`; `src/player.c:1337` `LinkApplyTileRebound`; `src/player.c:4191` (ledge, in `StartMovementCollisionChecks_Y_HandleIndoors`) |
| `link_incapacitated_timer` | `$7E0046` | u8 | Frames Link cannot act after being hit. | `src/variables.h:50` `link_incapacitated_timer` |
| `countdown_for_blink` | `$7E031F` | u8 | Invincibility blink timer after damage (set to 58). | `src/variables.h:291` `countdown_for_blink`; `src/player.c:148` `Link_ControlHandler` |
| `link_give_damage` | `$7E0373` | u8 | Damage queued for this frame (8 = one heart). | `src/variables.h:343` `link_give_damage`; `src/player.c:148` `Link_ControlHandler` |
| `link_disable_sprite_damage` | `$7E037B` | u8 | Non-zero: sprites cannot hurt Link. | `src/variables.h:351` `link_disable_sprite_damage` |
| `link_cape_mode` | `$7E0055` | u8 | Magic Cape active (invisible, no damage). | `src/variables.h:61` `link_cape_mode` |
| `link_state_bits` | `$7E0308` | u8 | Bit 7 set: stairs refuse entry (lifting or carrying, inferred). | `src/variables.h:274` `link_state_bits`; `src/dungeon.c:4302` `Dungeon_DetectStaircase` |
| `link_item_in_hand` | `$7E0301` | u8 | Y item in use, as bits: `0x02` hammer, `0x40` magic powder (others not traced). | `src/variables.h:267` `link_item_in_hand`; `src/dungeon.c:5562` `HandleItemTileAction_Dungeon`; `src/overworld.c:3597` `AdjustSecretForPowder` |
| `current_item_y` | `$7E0303` | u8 | Equipped Y item as an internal item id. | `src/variables.h:269` `current_item_y`; `src/hud.c:696` `Hud_UpdateEquippedItem` |
| `tile_action_index` | `$7E036C` | u8 | A-button action in progress: 0 desert prayer, 1 lift/throw, 2 dash, 3 grab wall, 4 read, 5 open chest, 6 drag statue, 7 pull for rupees. | `src/variables.h:336` `tile_action_index`; `src/player.c:2120` `Link_APress_PerformBasic` |
| `link_grabbing_wall` | `$7E0376` | u8 | Pulling a wall or object. | `src/variables.h:346` `link_grabbing_wall` |
| `player_near_pit_state` | `$7E005B` | u8 | Non-zero when near or falling into a pit. | `src/variables.h:67` `player_near_pit_state`; `src/player.c:1385` `LinkState_Pits` |
| `link_visibility_status` | `$7E004B` | u8 | Set to `0x0C` when Link drowns without flippers (hidden, inferred). | `src/variables.h:54` `link_visibility_status`; `src/player.c:125` `CheckAbilityToSwim` |

`link_player_handler_state` values (`src/player.c:42` `kPlayerHandlers`; names from `src/player.h:8`–`33` `kPlayerState_Ground` .. `kPlayerState_SpinAttackMotion` where defined):

| Value | Handler | Enum name |
|---|---|---|
| 0 | `LinkState_Default` | `kPlayerState_Ground` |
| 1 | `LinkState_Pits` | `kPlayerState_FallingIntoHole` |
| 2 | `LinkState_Recoil` | `kPlayerState_RecoilWall` |
| 3 | `LinkState_SpinAttack` | `kPlayerState_SpinAttacking` |
| 4 | `PlayerHandler_04_Swimming` | `kPlayerState_Swimming` |
| 5 | `LinkState_OnIce` | `kPlayerState_TurtleRock` |
| 6 | `LinkState_Recoil` | `kPlayerState_RecoilOther` |
| 7 | `LinkState_Zapped` | `kPlayerState_Electrocution` |
| 8 | `LinkState_UsingEther` | `kPlayerState_Ether` |
| 9 | `LinkState_UsingBombos` | `kPlayerState_Bombos` |
| 10 | `LinkState_UsingQuake` | `kPlayerState_Quake` |
| 11 | `LinkHop_HoppingSouthOW` | (none; ledge hop south, overworld) |
| 12 | `LinkState_HoppingHorizontallyOW` | `kPlayerState_FallOfLeftRightLedge` |
| 13 | `LinkState_HoppingDiagonallyUpOW` | (none) |
| 14 | `LinkState_HoppingDiagonallyDownOW` | `kPlayerState_JumpOffLedgeDiag` |
| 15, 16 | `LinkState_0F` | (none) |
| 17 | `LinkState_Dashing` | `kPlayerState_StartDash` |
| 18 | `LinkState_ExitingDash` | `kPlayerState_StopDash` |
| 19 | `LinkState_Hookshotting` | `kPlayerState_Hookshot` |
| 20 | `LinkState_CrossingWorlds` | `kPlayerState_Mirror` |
| 21 | `PlayerHandler_15_HoldItem` | `kPlayerState_HoldUpItem` |
| 22 | `LinkState_Sleeping` | `kPlayerState_AsleepInBed` |
| 23 | `PlayerHandler_17_Bunny` | `kPlayerState_PermaBunny` |
| 24 | `LinkState_HoldingBigRock` | (none) |
| 25 | `LinkState_ReceivingEther` | `kPlayerState_ReceivingEther` |
| 26 | `LinkState_ReceivingBombos` | `kPlayerState_ReceivingBombos` |
| 27 | `LinkState_ReadingDesertTablet` | `kPlayerState_OpeningDesertPalace` |
| 28 | `LinkState_TemporaryBunny` | `kPlayerState_TempBunny` |
| 29 | `LinkState_TreePull` | `kPlayerState_PullForRupees` |
| 30 | `LinkState_SpinAttack` | `kPlayerState_SpinAttackMotion` |

Note the enum name `kPlayerState_TurtleRock` for value 5 does not match its handler `LinkState_OnIce`.

## 5. Location

### 5.1 Variables

| Name | Address | Type | Meaning | Source |
|---|---|---|---|---|
| `player_is_indoors` | `$7E001B` | u8 | 0 overworld, 1 indoors. | `src/variables.h:14` `player_is_indoors` |
| `overworld_screen_index` | `$7E008A` | u16 | Current overworld area id: `0x00`–`0x3F` Light World, `0x40`–`0x7F` Dark World (bit 6), `0x80`+ special areas. Temporarily set to overlay ids (`0x93`–`0x9F`) while overlays load. | `src/variables.h:97` `overworld_screen_index`; `src/overworld.c:823` `OverworldHandleTransitions`; `src/overworld.c:1104` `Overworld_LoadOverlays2` |
| `overworld_area_index` | `$7E040A` | u16 | Area id used for entrance, fall-hole and sprite lookups; normally equal to `overworld_screen_index` on the main map. For multi-screen (large) areas both hold the top-left "area head". | `src/variables.h:404` `overworld_area_index`; `src/overworld.c:823` `OverworldHandleTransitions` (`kOverworldAreaHeads`); `src/overworld.c:262` `LookupInOwEntranceTab2` |
| `current_area_of_player` | `$7E0700` | u16 | Twice the 8x8 grid cell (512 px screens) Link stands in: `(y >> 9) * 16 + (x >> 9) * 2`. | `src/variables.h:583` `current_area_of_player`; `src/overworld.c:778` `Module09_00_PlayerControl` |
| `overworld_area_is_big` | `$7E0712` | u16 | Non-zero (`0x20`) for 1024x1024 areas. | `src/variables.h:589` `overworld_area_is_big`; `src/overworld.c:861` `Overworld_LoadGFXAndScreenSize` |
| `overworld_offset_base_x/y`, `overworld_offset_mask_x/y` | `$7E070C`, `$7E0708`, `$7E070E`, `$7E070A` | u16 | Area origin and mask used to index the map16 buffer (base X is in 8-pixel units). | `src/variables.h:584`–`587` `overworld_offset_base_y` .. `overworld_offset_mask_x`; `src/overworld.c:854` `Overworld_LoadGFXAndScreenSize` |
| `dungeon_room_index` | `$7E00A0` | u16 | Current room (`0x000`–`0x13F`; rooms are laid out 16 per row). Outdoors it also holds the special-area id `0x180`–`0x189` (`src/overworld.c:2782` `Overworld_CheckSpecialSwitchArea`). | `src/variables.h:112` `dungeon_room_index`; `src/dungeon.c:3670` `Dungeon_LoadHeader` |
| `dungeon_room_index_prev` | `$7E00A2` | u16 | Previous room. | `src/variables.h:113` `dungeon_room_index_prev` |
| `dungeon_room_index2` | `$7E048E` | u16 | Room whose sprites and data are loaded (differs from `dungeon_room_index` briefly during transitions). | `src/variables.h:475` `dungeon_room_index2`; `src/sprite.c:3623` `Dungeon_LoadSprites` |
| `which_entrance` | `$7E010E` | u8 | Entrance id being used; indexes the `kEntranceData_*` tables. | `src/variables.h:160` `which_entrance`; `src/dungeon.c:8292` `Dungeon_LoadEntrance`; `src/overworld.c:3217` `Overworld_UseEntrance` |
| `cur_palace_index_x2` | `$7E040C` | u16 | Dungeon index times 2, or `0xFF` (low byte) outside dungeons. Indexes `kDungeonCrystalPendantBit` (as `>> 1`) and key/compass/map bits. | `src/variables.h:405` `cur_palace_index_x2`; `src/overworld.c:1781` `LoadOverworldFromDungeon` |
| `dung_cur_floor` | `$7E00A4` | s8 | Floor: 0 = 1F, 1 = 2F, ...; negative = basement (`0xFF` = B1) (inferred from the display logic). | `src/variables.h:114` `dung_cur_floor`; `src/hud.c:301` `Hud_FloorIndicator` |
| `link_quadrant_x`, `link_quadrant_y` | `$7E00A9`, `$7E00AA` | u8 | Which 256x256 quadrant of the room: x 0/1, y 0/2. | `src/variables.h:118` `link_quadrant_x`; `src/dungeon.c:8024` `SetAndSaveVisitedQuadrantFlags` |
| `savegame_is_darkworld` | `$7EF3CA` | u8 | `0x40` in the Dark World, else 0; OR-ed into area ids. Saved. | `src/variables.h:1120` `savegame_is_darkworld`; `src/overworld.c:823` `OverworldHandleTransitions` |
| `is_in_dark_world` | `$7E0FFF` | u8 | 1 if `savegame_is_darkworld` is non-zero, refreshed every `Sprite_Main` call. | `src/variables.h:794` `is_in_dark_world`; `src/sprite.c:1119` `Sprite_Main` |

### 5.2 Dungeon index (`cur_palace_index_x2 >> 1`)

`kDungeonCrystalPendantBit` (`src/zelda_rtl.c:47` `kDungeonCrystalPendantBit`) is indexed by `cur_palace_index_x2 >> 1` and gives the reward bit. The bits are from code. The dungeon names were first standard ALttP knowledge; on 2026-12-10 replays confirmed them. Each reference chapter is named after the dungeon it ends with (`kReferenceSaves`, `src/zelda_rtl.c:778`), and replaying it set exactly that dungeon's bit, followed by the message in the last column. Those runs used a local diagnostic copy of the game that logged message ids and prize bits (`docs/TESTING.md`, test status).

The pendant items agree with this table: receiving item `0x37` sets pendant bit `0x04`, `0x38` sets `0x01` and `0x39` sets `0x02` (`src/misc.c:738`), and the boss prize list gives `0x37`, `0x39`, `0x38` for prize types 1 to 3 (`kFallingItem_Type`, `src/ancilla.c:5976`). The receipt messages name them: item `0x37` shows message `0x59` (Courage); `0x39` shows `0x5A`, or `0x83` when it completes the three (Power); `0x38` shows `0x84`, or `0x5B` when it completes the three (Wisdom) (`kReceiveItemMsgs`, `kReceiveItemMsgs2`, `src/ancilla.c:236`, `:243`, chosen at `:3467`). In the usual order, Eastern, Desert, Hera, the player sees `0x59`, `0x5A`, `0x5B`; the replays showed exactly these. The original ROM chooses the same way, and its bytes were checked on 2026-12-10 (`docs/TEXT_SYSTEM.md`, "Open questions", pendants). The menu draws the Eastern Palace pendant green, the Desert Palace pendant blue and the Tower of Hera pendant red (screenshots, 2026-12-09).

| Index | Dungeon | Reward bit | Message after the prize (replays, 2026-12-10) |
|---|---|---|---|
| 0 | Sewers (shares key slot 0 with index 1, `src/dungeon.c:7901` `SaveDungeonKeys`) | – | – |
| 1 | Hyrule Castle | – | – |
| 2 | Eastern Palace | pendant `0x04` | `0x59` |
| 3 | Desert Palace | pendant `0x02` | `0x5A` |
| 4 | Agahnim's Tower | – | – |
| 5 | Swamp Palace | crystal `0x10` | `0x133`, the maiden (`kCrystalMaiden_Msgs`, `src/sprite_main.c:23307`) |
| 6 | Palace of Darkness | crystal `0x02` | `0x132` |
| 7 | Misery Mire | crystal `0x01` | `0x137` |
| 8 | Skull Woods | crystal `0x40` | `0x134` |
| 9 | Ice Palace | crystal `0x04` | `0x136` |
| 10 | Tower of Hera | pendant `0x01` | `0x5B` (the third pendant) |
| 11 | Thieves' Town | crystal `0x20` | `0x135` |
| 12 | Turtle Rock | crystal `0x08` | `0x138` |
| 13 | Ganon's Tower (not in the 13-entry table; confirmed by the credits' table and a replay, 2026-12-19) | – | – |

The index changes between 0 and 1 as Link walks between the castle and the sewers, with no new entrance (`src/dungeon.c:2083`). The Sanctuary counts as 0. The names the game itself gives these dungeons, and the "LEVEL" numbers on their maps, are in `PLACE_NAMES.md` section 2.

### 5.3 Coordinate conventions

- All positions (Link, sprites, ancillae) are absolute world pixels. Screen position = world − `BG2HOFS_copy2` / `BG2VOFS_copy2` (section 11).
- Indoors, room `r` covers X `(r & 0x0F) * 0x200` .. `+0x1FF` and Y `(r >> 4) * 0x200` .. `+0x1FF`; `coord & 0x1FF` is the position inside the room. This follows from how room sprites are placed (`src/sprite.c:3623` `Dungeon_LoadSprites`, `src/sprite.c:3638` `Dungeon_LoadSingleSprite`).
- Outdoors, the 64 Light World areas form an 8x8 grid of 512x512 screens; area `a`'s origin is (`kOverworld_OffsetBaseX[a]`, `kOverworld_OffsetBaseY[a]`) (`src/overworld.c:15` `kOverworld_OffsetBaseX`, `src/overworld.c:25` `kOverworld_OffsetBaseY`). The Dark World reuses the same coordinates (the table is indexed with `overworld_screen_index & 0xBF`, `src/overworld.c:866` `Overworld_LoadGFXAndScreenSize`).

## 6. HUD values

| Name | Address | Type | Meaning | Source |
|---|---|---|---|---|
| `link_health_current` | `$7EF36D` | u8 | Current health in eighths of a heart (8 = 1 heart). A hit that leaves 0 or a value `>= 0xA8` (underflow) starts the game-over module. | `src/variables.h:1100` `link_health_current`; `src/player.c:148` `Link_ControlHandler` |
| `link_health_capacity` | `$7EF36C` | u8 | Maximum health in eighths (heart containers × 8). | `src/variables.h:1099` `link_health_capacity`; `src/select_file.c:104` `SelectFile_Func17` (hearts = `>> 3`) |
| `link_heart_pieces` | `$7EF36B` | u8 | Heart pieces toward the next container, 0–3: each piece adds 1 and wraps (`(n + 1) & 3`); the fourth also gives a heart container. | `src/variables.h:1098` `link_heart_pieces`; `src/misc.c:777` `AncillaAdd_ItemReceipt`; `src/ancilla.c:3420` `Ancilla22_ItemReceipt` |
| `link_hearts_filler` | `$7EF372` | u8 | Health still to be added by the refill animation (eighths). | `src/variables.h:1105` `link_hearts_filler`; `src/hud.c:371` `Hud_RefillLogic` |
| `link_magic_power` | `$7EF36E` | u8 | Magic, 0..`0x80` (128 = full meter). | `src/variables.h:1101` `link_magic_power`; `src/hud.c:371` `Hud_RefillLogic` |
| `link_magic_filler` | `$7EF373` | u8 | Magic still to be added. | `src/variables.h:1106` `link_magic_filler` |
| `link_magic_consumption` | `$7EF37B` | u8 | 0 normal, 1 half, 2 quarter magic cost (selects a column of `kLinkItem_MagicCosts`). At 1 or more the HUD draws "1/2" above the magic meter. | `src/variables.h:1113` `link_magic_consumption`; `src/player.c:3452` `LinkCheckMagicCost`; `src/hud.c:1391` `Hud_Update_Magic` |
| `link_rupees_goal` | `$7EF360` | u16 | Rupee total the counter is moving toward (pickups add here). | `src/variables.h:1092` `link_rupees_goal`; `src/sprite.c:1371` `Sprite_HandleAbsorptionByPlayer` |
| `link_rupees_actual` | `$7EF362` | u16 | Rupees shown on the HUD; steps by 1 per frame toward the goal. Max 999 (9999 with `kFeatures0_CarryMoreRupees`). | `src/variables.h:1093` `link_rupees_actual`; `src/hud.c:371` `Hud_RefillLogic`; `src/hud.c:367` `MaxRupees` |
| `link_item_bombs` | `$7EF343` | u8 | Bomb count. Max from `kMaxBombsForLevel[link_bomb_upgrades]` (10..50). | `src/variables.h:1067` `link_item_bombs`; `src/hud.c:26` `kMaxBombsForLevel` |
| `link_num_arrows` | `$7EF377` | u8 | Arrow count. Max `kMaxArrowsForLevel[link_arrow_upgrades]` (30..70). | `src/variables.h:1110` `link_num_arrows`; `src/hud.c:27` `kMaxArrowsForLevel` |
| `link_bomb_filler`, `link_arrow_filler` | `$7EF375`, `$7EF376` | u8 | Pending bombs / arrows to add. | `src/variables.h:1108` `link_bomb_filler`; `src/variables.h:1109` `link_arrow_filler` |
| `link_bomb_upgrades`, `link_arrow_upgrades` | `$7EF370`, `$7EF371` | u8 | Capacity upgrade level 0–7. | `src/variables.h:1103` `link_bomb_upgrades`; `src/variables.h:1104` `link_arrow_upgrades` |
| `link_num_keys` | `$7EF36F` | u8 | Small keys for the current dungeon; `0xFF` outside dungeons (HUD shows nothing). Loaded from and saved to `link_keys_earned_per_dungeon`. | `src/variables.h:1102` `link_num_keys`; `src/dungeon.c:6420` `Module_PreDungeon`; `src/hud.c:1352` `Hud_RebuildIndoor`; `src/dungeon.c:7901` `SaveDungeonKeys` |
| `hud_cur_item` | `$7E0202` | u8 | Selected Y item slot 1–20 (`(&link_item_bow)[hud_cur_item - 1]` is the owned level). | `src/variables.h:189` `hud_cur_item`; `src/hud.c:914` `Hud_GetIconForItem` |
| `hud_floor_changed_timer` | `$7E04A0` | u8 | Non-zero while the floor indicator is shown. | `src/variables.h:484` `hud_floor_changed_timer`; `src/hud.c:301` `Hud_FloorIndicator` |
| `super_bomb_indicator_unk2` | `$7E04B4` | u8 | The overworld countdown drawn under the hearts, about a second each: the digging game (set to 30, drawn from 29) and a set-down super bomb (3). `0xFE` and `0xFF`: none. `super_bomb_indicator_unk1` (`$7E04B5`) counts the frames of each second (62). | `src/variables.h:494` `super_bomb_indicator_unk2`; `src/hud.c:340` `Hud_SuperBombIndicator`; `src/overworld.c:777` |

How the HUD shows these values, and so how the HUD keys say them (`docs/UI_SCREENS.md`, "Top-of-screen display"): health rounded up to a half heart, `(link_health_current + 3) & ~3`; magic in 16 steps, `(link_magic_power + 7) >> 3`; `link_rupees_actual`, not the goal.

The low-health beep plays while `link_health_current < kMaxHealthForLevel[link_health_capacity >> 3]` (`src/hud.c:28` `kMaxHealthForLevel`, `src/hud.c:371` `Hud_RefillLogic`).

## 7. Inventory and progress (`$7EF340`–`$7EF3D3`, saved)

`hud_cur_item` slot n reads byte `$7EF340 + n - 1`; this compile uses the original 20-slot layout (`kNewStyleInventory = 0`, `src/hud.c:8`).

| Name | Address | Slot | Values | Source |
|---|---|---|---|---|
| `link_item_bow` | `$7EF340` | 1 | 0 none, 1 bow, 2 bow with arrows, 3 silver bow, 4 silver bow with arrows (HUD keeps 1/2 and 3/4 in sync with the arrow count, as the original does at `$0D:FAFF`; the menu then says "BOW" for 1 and 3 and draws the empty-bow picture, seen with a test save 2026-12-10) | `src/variables.h:1064` `link_item_bow`; `src/hud.c:1429` `Hud_Update_Inventory` |
| `link_item_boomerang` | `$7EF341` | 2 | 0 none, 1 blue, 2 red (colours seen in the item menu, 2026-12-09). The red one flies faster (3 pixels a frame against 2 in a straight line; `0x30` against `0x20` in 1/16 pixel, diagonals `0x28` against `0x18` per axis) and for 96 frames instead of 32 before turning back; both turn back early on hitting something or the screen edge | `src/variables.h:1065` `link_item_boomerang`; `src/ancilla.c:5806` `AncillaAdd_Boomerang` (`kBoomerang_Tab0`, `kBoomerang_Tab1`); `src/ancilla.c:1258` `Ancilla05_Boomerang` |
| `link_item_hookshot` | `$7EF342` | 3 | 0/1 | `src/variables.h:1066` `link_item_hookshot` |
| `link_item_bombs` | `$7EF343` | 4 | Bomb count (HUD icon shown when non-zero) | `src/variables.h:1067` `link_item_bombs`; `src/hud.c:914` `Hud_GetIconForItem` |
| `link_item_mushroom` | `$7EF344` | 5 | 0 none, 1 mushroom, 2 magic powder (menu text "MUSHROOM" and "MAGIC POWDER", seen 2026-12-09) | `src/variables.h:1068` `link_item_mushroom`; `src/hud.c:1222` `Hud_DrawSelectedYButtonItem` |
| `link_item_fire_rod` .. `link_item_quake_medallion` | `$7EF345`–`$7EF349` | 6–10 | 0/1: Fire Rod, Ice Rod, Bombos, Ether, Quake | `src/variables.h:1069` `link_item_fire_rod` .. `src/variables.h:1073` `link_item_quake_medallion` |
| `link_item_torch` | `$7EF34A` | 11 | Lamp 0/1 | `src/variables.h:1074` `link_item_torch` |
| `link_item_hammer` | `$7EF34B` | 12 | 0/1 | `src/variables.h:1075` `link_item_hammer` |
| `link_item_flute` | `$7EF34C` | 13 | 0 none, 1 shovel, 2 flute, 3 flute that calls the bird. At 2 it can't call the bird yet: played at Kakariko's weathervane (area `0x18`) it explodes the vane, and the bird that flies out sets 3 as it leaves the screen. At 3, playing it outdoors in the Light World calls the bird to fly Link elsewhere. The menu draws "SHOVEL" for 1 and "FLUTE" for 2 and 3, with the same picture (also in the original's tables: "Flute (inactive)" and "Flute (active)" share tile words, `$0D:F721`/`$0D:F729`) | `src/variables.h:1076` `link_item_flute`; `src/player.c:2630` `LinkItem_Flute`; `src/ancilla.c:4160` `Ancilla38_CutsceneDuck`; `src/hud.c:1226` `Hud_DrawSelectedYButtonItem` |
| `link_item_bug_net` | `$7EF34D` | 14 | 0/1 | `src/variables.h:1077` `link_item_bug_net` |
| `link_item_book_of_mudora` | `$7EF34E` | 15 | 0/1 | `src/variables.h:1078` `link_item_book_of_mudora` |
| `link_item_bottle_index` | `$7EF34F` | 16 | Selected bottle 1–4 (0 = no bottle) | `src/variables.h:1079` `link_item_bottle_index`; `src/player.c:2448` `LinkItem_Bottle` |
| `link_item_cane_somaria`, `link_item_cane_byrna`, `link_item_cape`, `link_item_mirror` | `$7EF350`–`$7EF353` | 17–20 | 0/1. Mirror: the item gives 2, "MAGIC MIRROR" (`kValueToGiveItemTo`, `src/misc.c:81`). Level 1 draws no name, with the dungeon map's picture, and nothing gives it; level 3 would read past the end of the menu's text table | `src/variables.h:1080` `link_item_cane_somaria` .. `src/variables.h:1083` `link_item_mirror` |
| `link_item_gloves` | `$7EF354` | – | 0 none, 1 Power Glove, 2 Titan's Mitt (compared with the lift requirement) | `src/variables.h:1084` `link_item_gloves`; `src/player.c:5495` `Link_HandleLiftables` |
| `link_item_boots`, `link_item_flippers`, `link_item_moon_pearl` | `$7EF355`–`$7EF357` | – | 0/1 | `src/variables.h:1085` `link_item_boots` .. `src/variables.h:1087` `link_item_moon_pearl` |
| `link_sword_type` | `$7EF359` | – | 0 none, 1–4 sword level. One byte: each new sword replaces the last, so a level is always the same sword. The item menu draws the level as a digit on the sword's picture, blade white, blue, red, gold (screenshots, 2026-12-09); the mod says "Sword 1" to "Sword 4". `0xFF` while the smiths temper it, drawn as no sword. Only level 2 is named in game text (Master Sword, message `0x70`) | `src/variables.h:1088` `link_sword_type`; `src/select_file.c:49` `SelectFile_Func5_DrawOams`; `src/sprite_main.c:10160` (smiths) |
| `link_shield_type` | `$7EF35A` | – | 0 none, 1–3 shield level, drawn blue, red and gold (screenshots, 2026-12-09); the mod says "Blue Shield", "Red Shield", "Mirror Shield" (message `0x78`). The Pikit eats level 1 or 2 (0 until it is killed) | `src/variables.h:1089` `link_shield_type`; `src/sprite_main.c:19894` (Pikit); `src/sprite.c:1413` `Sprite_HandleAbsorptionByPlayer` |
| `link_armor` | `$7EF35B` | – | 0 green, 1 blue, 2 red mail (menu palettes 7, 3, 1; all three seen, 2026-12-09). Also chooses Link's own body colours (`kPalette_ArmorAndGloves + link_armor * 15`); the sword level changes only the sword's colours | `src/variables.h:1090` `link_armor`; `src/load_gfx.c:2057` `Palette_Load_LinkArmorAndGloves`; `src/load_gfx.c:2019` `Palette_Load_Sword` |
| `link_bottle_info` | `$7EF35C` | – | u8[4] bottle contents: 0 no bottle, 2 empty, 3 red potion ("LIFE MEDICINE"), 4 green ("MAGIC MEDICINE"), 5 blue ("CURE·ALL MEDICINE", a raised dot), 6 fairy, 7 bee, 8 good bee; 1 is drawn "MUSHROOM" but nothing gives it, and receipt treats it as a free slot (`src/misc.c:846` `ItemReceipt_GiveBottledItem`). A bottle thrown into a wish pond reads 0 until the fairy hands it back (replays of chapters 4 and 12, 2026-12-10). No reference chapter ever holds 1, 3, 5 or 7; a local test save showed all four in the menu (2026-12-10, `docs/UI_SCREENS.md`, "Seen on screen"). Using a bottle holding 1 or 2 only plays the error sound (`b < 3` in `LinkItem_Bottle`, `src/player.c:2448`) | `src/variables.h:1091` `link_bottle_info`; `src/player.c:2448` `LinkItem_Bottle` |
| `link_compass`, `link_bigkey`, `link_dungeon_map` | `$7EF364`, `$7EF366`, `$7EF368` | – | u16 bitfields, bit `kUpperBitmasks[cur_palace_index_x2 >> 1]` (dungeon 0 = bit 15) | `src/variables.h:1094` `link_compass`; `src/dungeon.c:5033` `Dungeon_ProcessTorchesAndDoors` (big key check); `src/zelda_rtl.c:45` `kUpperBitmasks` |
| `link_heart_pieces` | `$7EF36B` | – | Pieces of heart toward the next container, 0–3; shown in the item menu outside dungeons | `src/variables.h:1098` `link_heart_pieces`; `src/hud.c:1242` `Hud_DrawEquipmentBox` |
| `link_which_pendants` | `$7EF374` | – | Pendant bits (see section 5.2): `0x04` Courage (drawn green, bottom right), `0x02` Power (blue, bottom left), `0x01` Wisdom (red, top). Names from the receipt messages | `src/variables.h:1107` `link_which_pendants`; `src/hud.c:1092` `Hud_DrawProgressIcons_Pendants` |
| `link_has_crystals` | `$7EF37A` | – | Crystal bits; `0x7F` = all seven | `src/variables.h:1112` `link_has_crystals`; `src/ancilla.c:6699` `AncillaAdd_GTCutscene` |
| `link_ability_flags` | `$7EF379` | – | Gates A-button actions via `kAbilityBitmasks` (lift needs `0x40`, dash needs `0x04`, others any of `0xE0`). Boots set `0x04` and flippers `0x02` (`src/misc.c:734`). The item menu labels the bits `0x80` lift, `0x40` read, `0x20` talk, `0x08` pull, `0x04` run, `0x02` swim (`src/hud.c:1015` `Hud_DrawAbilityBox`), which doesn't match `kAbilityBitmasks` for lift; the mod speaks the menu's labels. | `src/variables.h:1111` `link_ability_flags`; `src/player.c:2058` `Link_HandleAPress` |
| `link_keys_earned_per_dungeon` | `$7EF37C` | – | u8 per dungeon (`index >> 1`): current small keys stored while outside | `src/variables.h:1114` `link_keys_earned_per_dungeon`; `src/dungeon.c:7901` `SaveDungeonKeys` |
| `sram_progress_indicator` | `$7EF3C5` | – | Story stage. Code compares with 2 (rain stops, `src/overworld.c:729` `OverworldOverlay_HandleRain`) and 3 (`src/messaging.c:777` `Death_Func15`). Usual meaning (inferred): 0 start, 1 sword from uncle, 2 Zelda rescued, 3 Agahnim defeated. 3 is set on leaving Agahnim's room, and the item menu switches from pendants to crystals then. | `src/variables.h:1115` `sram_progress_indicator`; `src/dungeon.c:2504` `PrepareDungeonExitFromBossFight` |
| `sram_progress_flags`, `sram_progress_indicator_3` | `$7EF3C6`, `$7EF3C9` | – | Further story bit flags (not traced) | `src/variables.h:1116` `sram_progress_flags`; `src/variables.h:1119` `sram_progress_indicator_3` |
| `savegame_map_icons_indicator` | `$7EF3C7` | – | World-map marker stage, 0 to 8; 3 shows pendant markers, 7 crystal markers. What starts each stage and what it marks: `PLACE_NAMES.md` section 4 | `src/variables.h:1117` `savegame_map_icons_indicator`; `src/messaging.c:1513` `OverworldMap_CheckForPendant`; `src/messaging.c:1517` `OverworldMap_CheckForCrystal` |
| `which_starting_point` | `$7EF3C8` | – | Respawn point index into `kStartingPoint_*` | `src/variables.h:1118` `which_starting_point`; `src/dungeon.c:8292` `Dungeon_LoadEntrance` |
| `follower_indicator` | `$7EF3CC` | – | Current follower. Set by code: 1 `Zelda_InCell`, 2/3/4 old-man states (`SpritePrep_OldMan_bounce`; transitions in `kTagalong_Tab4`/`kTagalong_Tab5`, `src/tagalong.c:14`), 5 `Uncle_AtHouse`, 6 blind maiden, 7 `Smithy_Frog`, 9 `Sprite_39_Locksmith`, 10 `Kiki_LyingInwait`, 12 `Sprite_B4_PurpleChest`, 13 super bomb (`Sprite_BombShop_SuperBomb`), 14 `Ancilla22_ItemReceipt`; 0 none | `src/variables.h:1121` `follower_indicator`; `src/sprite_main.c:6304` `Zelda_InCell`, `:10917`, `:5712`, `:7399`, `:10041`, `:10623`, `:1507`, `:24221`, `:24295`; `src/ancilla.c:3393` `Ancilla22_ItemReceipt` |
| `follower_dropped` | `$7EF3D3` | – | Follower left behind (super bomb, purple chest) | `src/variables.h:1126` `follower_dropped` |
| `save_dung_info` | `$7EF000` | – | u16[0x140], one per room: bits 0–3 quadrants visited, 4–11 room state (chests opened, keys taken, events), 12–15 doors opened | `src/variables.h:1060` `save_dung_info`; `src/dungeon.c:8059` `Dung_SaveDataForCurrentRoom` |
| `save_ow_event_info` | `$7EF280` | – | u8 per overworld area `0x00`–`0x7F`; index `0x80` (`$7EF300`) is used by the special areas (Master Sword grove). Bits: `0x20` persistent change made (rock lifted, entrance opened), `0x02` bombable cave opened, `0x40` item collected (inferred) | `src/variables.h:1061` `save_ow_event_info`; `src/overworld.c:2092` `Overworld_HandleOverlaysAndBombDoors` |

## 8. Dialogue and messaging (`$7E1CD0`–`$7E1CF4`)

Full behaviour is in `docs/TEXT_SYSTEM.md`. A dialogue box is open when `main_module_index == 0x0E` and `submodule_index == 2` (`src/misc.c:944` `Main_ShowTextMessage`).

| Name | Address | Type | Meaning | Source |
|---|---|---|---|---|
| `text_msgbox_topleft_copy`, `text_msgbox_topleft` | `$7E1CD0`, `$7E1CD2` | u16 | Box position (top or bottom of the screen) | `src/variables.h:814` `text_msgbox_topleft_copy`; `src/variables.h:815` `text_msgbox_topleft` |
| `text_render_state` | `$7E1CD4` | u8 | Rendering state machine step | `src/variables.h:816` `text_render_state` |
| `vwf_line_speed_cur`, `vwf_line_speed` | `$7E1CD5`, `$7E1CD6` | u8 | Typing speed | `src/variables.h:817` `vwf_line_speed_cur` |
| `text_incremental_state` | `$7E1CD7` | u8 | Sub-step | `src/variables.h:819` `text_incremental_state` |
| `messaging_module` | `$7E1CD8` | u8 | Index into `kMessaging_Text` used by `RenderText` | `src/variables.h:820` `messaging_module`; `src/messaging.c:2121` `RenderText` |
| `dialogue_msg_read_pos` | `$7E1CD9` | u16 | Read position in `messaging_text_buffer` | `src/variables.h:821` `dialogue_msg_read_pos` |
| `dialogue_text_color` | `$7E1CDC` | u8 | Text colour | `src/variables.h:822` `dialogue_text_color` |
| `dialogue_msg_src_offs` | `$7E1CDD` | u16 | Source offset | `src/variables.h:823` `dialogue_msg_src_offs` |
| `text_wait_countdown`, `text_wait_countdown2` | `$7E1CE0`, `$7E1CE9` | u16 / u8 | Wait timers | `src/variables.h:825` `text_wait_countdown`; `src/variables.h:829` `text_wait_countdown2` |
| `text_tilemap_cur` | `$7E1CE2` | u16 | Tile attributes for drawn letters | `src/variables.h:826` `text_tilemap_cur` |
| `text_next_position` | `$7E1CE6` | u8 | Next line slot | `src/variables.h:827` `text_next_position` |
| `choice_in_multiselect_box` | `$7E1CE8` | u8 | Cursor in choice prompts and the Select (save) menu | `src/variables.h:828` `choice_in_multiselect_box`; `src/messaging.c:356` `Module0E_0B_SaveMenu` |
| `dialogue_scroll_speed` | `$7E1CEA` | u8 | Comment says never non-zero | `src/variables.h:832` `dialogue_scroll_speed` |
| `dialogue_message_index` | `$7E1CF0` | u16 | Message id to load (0-based) | `src/variables.h:833` `dialogue_message_index`; `src/messaging.c:2265` `Text_LoadCharacterBuffer` |
| `dialogue_number` | `$7E1CF2` | u8[2] | Digits substituted by the Number command | `src/variables.h:834` `dialogue_number` |
| `choice_in_multiselect_box_bak` | `$7E1CF4` | u8 | Saved choice | `src/variables.h:835` `choice_in_multiselect_box_bak` |
| `messaging_text_buffer` | `$7F1200` | u8[] | The current message after dictionary expansion: letter codes plus command bytes, terminated by `0x7F` | `src/variables.h:1159` `messaging_text_buffer`; `src/messaging.c:2265` `Text_LoadCharacterBuffer` |

## 9. Sprites (16 slots)

Sprites are enemies, NPCs, collectible items and many props. There are 16 slots, `k = 0..15`; each per-slot array is 16 bytes long (stride `0x10`) and `Sprite_Main` runs slots 15 down to 0 (`src/sprite.c:1110` `Sprite_Main`). `sprite_state[k] == 0` means the slot is free. Meanings of the per-sprite scratch arrays (`sprite_A` .. `sprite_G`, `sprite_D`, `sprite_E`, `sprite_F`) vary by sprite type.

| Name | Address | Meaning | Source |
|---|---|---|---|
| `sprite_y_lo`, `sprite_x_lo`, `sprite_y_hi`, `sprite_x_hi` | `$7E0D00`, `$7E0D10`, `$7E0D20`, `$7E0D30` | World position, split bytes. Use `Sprite_GetX`/`Sprite_GetY`. | `src/variables.h:711`–`714` `sprite_y_lo` .. `sprite_x_hi`; `src/sprite.c:512` `Sprite_GetX`; `src/sprite.c:516` `Sprite_GetY` |
| `sprite_y_vel`, `sprite_x_vel` | `$7E0D40`, `$7E0D50` | s8 velocity | `src/variables.h:715` `sprite_y_vel`; `src/variables.h:716` `sprite_x_vel` |
| `sprite_y_subpixel`, `sprite_x_subpixel` | `$7E0D60`, `$7E0D70` | Sub-pixel position | `src/variables.h:717` `sprite_y_subpixel` |
| `sprite_ai_state` | `$7E0D80` | Per-type AI step | `src/variables.h:719` `sprite_ai_state` |
| `sprite_A`, `sprite_B`, `sprite_C` | `$7E0D90`, `$7E0DA0`, `$7E0DB0` | Per-type scratch | `src/variables.h:720` `sprite_A` |
| `sprite_graphics` | `$7E0DC0` | Animation frame | `src/variables.h:723` `sprite_graphics` |
| `sprite_state` | `$7E0DD0` | Lifecycle state (table below) | `src/variables.h:724` `sprite_state`; `src/sprite.c:462` `kSprite_ExecuteSingle` |
| `sprite_D` | `$7E0DE0` | Per-type; often the facing direction (inferred) | `src/variables.h:725` `sprite_D` |
| `sprite_delay_main`, `sprite_delay_aux1..4` | `$7E0DF0`, `$7E0E00`, `$7E0E10`, `$7E0EE0`, `$7E0F10` | Countdown timers, decremented each frame | `src/variables.h:726` `sprite_delay_main`; `src/sprite.c:1156` `Sprite_TimersAndOam` |
| `sprite_type` | `$7E0E20` | Sprite type id `0x00`–`0xF2` (names in `docs/NAVIGATION_DATA.md` appendix) | `src/variables.h:729` `sprite_type`; `src/sprite_main.c:8257` `SpriteActive_Main` |
| `sprite_subtype`, `sprite_subtype2` | `$7E0E30`, `$7E0E80` | Per-type variant / counter | `src/variables.h:730` `sprite_subtype`; `src/variables.h:735` `sprite_subtype2` |
| `sprite_flags2` | `$7E0E40` | Bits 0–4: OAM entry count − 1; other bits per-type | `src/variables.h:731` `sprite_flags2`; `src/sprite.c:1156` `Sprite_TimersAndOam` |
| `sprite_health` | `$7E0E50` | Hit points (initial from `kSpriteInit_Health`) | `src/variables.h:732` `sprite_health`; `src/sprite.c:138` `kSpriteInit_Health` |
| `sprite_flags3` | `$7E0E60` | Low nibble palette/OAM flags; `0x40` = cannot be damaged by sword/items | `src/variables.h:733` `sprite_flags3`; `src/sprite.c:2293` `Sprite_ApplyCalculatedDamage` |
| `sprite_wallcoll` | `$7E0E70` | Tile collision result: 8 up, 4 down, 2 left, 1 right, `0x20` special | `src/variables.h:734` `sprite_wallcoll`; `src/sprite.c:52` `kSprite_Func7_Tab`; `src/sprite.c:1860` `Sprite_CheckTileCollision2` |
| `sprite_E`, `sprite_F`, `sprite_G` | `$7E0E90`, `$7E0EA0`, `$7E0ED0` | Per-type scratch (`sprite_E` non-zero = absorbable hidden under an object) | `src/variables.h:736` `sprite_E`; `src/sprite.c:1430` `SpriteDraw_AbsorbableTransient` |
| `sprite_head_dir` | `$7E0EB0` | Head direction / misc | `src/variables.h:738` `sprite_head_dir` |
| `sprite_anim_clock` | `$7E0EC0` | Animation counter | `src/variables.h:739` `sprite_anim_clock` |
| `sprite_hit_timer` | `$7E0EF0` | Non-zero while recoiling from a hit | `src/variables.h:742` `sprite_hit_timer` |
| `sprite_pause` | `$7E0F00` | Non-zero when the sprite is more than 64 px outside the view; such sprites are removed unless `sprite_defl_bits & 0x80` | `src/variables.h:743` `sprite_pause`; `src/sprite.c:1835` `Sprite_PrepOamCoordOrDoubleRet` |
| `sprite_floor` | `$7E0F20` | Layer: 0 upper (`dung_bg2_attr_table`), 1 lower (`dung_bg1_attr_table`) | `src/variables.h:745` `sprite_floor`; `src/sprite.c:2034` `GetTileAttribute` |
| `sprite_y_recoil`, `sprite_x_recoil` | `$7E0F30`, `$7E0F40` | Knock-back velocity | `src/variables.h:746` `sprite_y_recoil` |
| `sprite_oam_flags` | `$7E0F50` | OAM attributes | `src/variables.h:748` `sprite_oam_flags` |
| `sprite_flags4` | `$7E0F60` | Bits 0–4 hitbox index; `0x40` = not counted as an enemy by the "room clear" checks; bit 7 = collide on own layer only (inferred from `Sprite_CheckTileCollision2`) | `src/variables.h:749` `sprite_flags4`; `src/sprite.c:3204` `Sprite_CheckIfRoomIsClear`; `src/sprite.c:2867` `Sprite_SetupHitBox` |
| `sprite_z`, `sprite_z_vel`, `sprite_z_subpos` | `$7E0F70`, `$7E0F80`, `$7E0F90` | Height above ground | `src/variables.h:750` `sprite_z` |
| `sprite_stunned` | `$7E0B58` | Stun timer | `src/variables.h:656` `sprite_stunned` |
| `sprite_flags` | `$7E0B6B` | Bit 0: falls into pits; bits 4–7: tile-collision probe set | `src/variables.h:660` `sprite_flags`; `src/sprite.c:1878` `Sprite_CheckTileCollisionSingleLayer` |
| `sprite_obj_prio` | `$7E0B89` | Draw priority | `src/variables.h:666` `sprite_obj_prio` |
| `sprite_ignore_projectile` | `$7E0BA0` | Non-zero: ignores Link's projectiles | `src/variables.h:672` `sprite_ignore_projectile` |
| `sprite_N` | `$7E0BC0` | Indoors: slot number in the room list, used for the "already killed" flag | `src/variables.h:674` `sprite_N`; `src/sprite.c:3632` `Sprite_ManuallySetDeathFlagUW` |
| `sprite_flags5` | `$7E0BE0` | Low nibble: prize (drop) class; `0x20` its attacks can be blocked by the shield (inferred from `src/sprite.c:2563`) | `src/variables.h:675` `sprite_flags5`; `src/sprite.c:2972` `Sprite_DoTheDeath` |
| `sprite_room` | `$7E0C9A` | Room (indoors) or area (outdoors) the sprite was loaded in | `src/variables.h:693` `sprite_room`; `src/sprite.c:3967` `SpritePrep_LoadProperties` |
| `sprite_defl_bits` | `$7E0CAA` | Deflection and misc bits; bit 0 = respawns (not marked dead) | `src/variables.h:694` `sprite_defl_bits`; `src/sprite.c:3632` `Sprite_ManuallySetDeathFlagUW` |
| `sprite_die_action` | `$7E0CBA` | Drop on death (keys) | `src/variables.h:695` `sprite_die_action` |
| `sprite_bump_damage` | `$7E0CD2` | Contact damage class against Link | `src/variables.h:697` `sprite_bump_damage`; `src/sprite.c:156` `kSpriteInit_BumpDamage` |
| `sprite_give_damage` | `$7E0CE2` | Damage pending on this sprite | `src/variables.h:698` `sprite_give_damage` |
| `sprite_tiletype` | `$7E0FA5` | Last attribute returned by `GetTileAttribute` (shared, not per slot) | `src/variables.h:755` `sprite_tiletype`; `src/sprite.c:2034` `GetTileAttribute` |
| `cur_object_index` | `$7E0FA0` | Slot being processed by `Sprite_Main` / `Ancilla_ExecuteAll` | `src/variables.h:753` `cur_object_index` |
| `cur_sprite_x`, `cur_sprite_y` | `$7E0FD8`, `$7E0FDA` | 16-bit coords of the sprite being processed | `src/variables.h:780` `cur_sprite_x`; `src/sprite.c:1207` `Sprite_Get16BitCoords` |
| `sprite_where_in_room` | `$7FDF80` | Indoors: u16 per room, bit k = room sprite k already killed | `src/variables.h:1201` `sprite_where_in_room`; `src/sprite.c:3638` `Dungeon_LoadSingleSprite` |
| `sprite_where_in_overworld` | `$7FDF80` | Outdoors: byte per 16x16 cell of the area, value = sprite type + 1 waiting to be spawned when it comes near the screen | `src/variables.h:1407` `sprite_where_in_overworld`; `src/sprite.c:3721` `Overworld_LoadSprites` |
| `num_sprites_killed` | `$7E0CFB` | Kill counter (drop luck) | `src/variables.h:707` `num_sprites_killed` |
| `enemy_damage_data` | `$7F6000` | Damage table indexed `type * 16 + damage class` | `src/variables.h:1190` `enemy_damage_data`; `src/sprite.c:2293` `Sprite_ApplyCalculatedDamage` |

`sprite_state` values (`src/sprite.c:462` `kSprite_ExecuteSingle`): 0 inactive, 1 falling (`SpriteModule_Fall1`), 2 poof, 3 drowning, 4 exploding, 5 falling into a pit (`SpriteModule_Fall2`), 6 dying, 7 burning, 8 initialising (first frame after spawn), 9 active (`SpriteActive_Main`), 10 carried by Link, 11 stunned/frozen. Many checks treat `>= 9` as "alive" (`src/sprite.c:1156` `Sprite_TimersAndOam`).

Related pools: the alternate set `alt_sprite_*` at `$7E1D00` (16 slots, used to cache sprites across transitions, `src/variables.h:836` `alt_sprite_state`), overlords (spawner objects) with 8 slots at `$7E0B00` (`src/variables.h:646` `overlord_type`), garnish (visual-only effects) with 30 slots at `$7FF800` (`src/variables.h:1203` `garnish_type`), and the follower position history `tagalong_*` at `$7E1A00` (`src/variables.h:803` `tagalong_y_lo`).

## 10. Ancillae (10 slots)

Ancillae are Link's projectiles and effects (arrows, bombs, boomerang, hookshot, sparkles, item-receipt sprites). Most arrays have 10 entries, `k = 0..9` (`src/ancilla.c:661` `Ancilla_ExecuteAll`); ordinary weapons use slots 0–4 (`src/ancilla.c:6975` `Ancilla_AllocInit`). `ancilla_type[k] == 0` means free.

| Name | Address | Entries | Meaning | Source |
|---|---|---|---|---|
| `ancilla_y_lo`, `ancilla_x_lo`, `ancilla_y_hi`, `ancilla_x_hi` | `$7E0BFA`, `$7E0C04`, `$7E0C0E`, `$7E0C18` | 10 | World position; use `Ancilla_GetX`/`Ancilla_GetY` | `src/variables.h:677`–`680` `ancilla_y_lo` .. `ancilla_x_hi`; `src/ancilla.c:321` `Ancilla_GetX`; `src/ancilla.c:325` `Ancilla_GetY` |
| `ancilla_y_vel`, `ancilla_x_vel` | `$7E0C22`, `$7E0C2C` | 10 | Velocity | `src/variables.h:681` `ancilla_y_vel` |
| `ancilla_type` | `$7E0C4A` | 10 | Type id (`kAncilla_Funcs[type - 1]`) | `src/variables.h:685` `ancilla_type`; `src/ancilla.c:252` `kAncilla_Funcs` |
| `ancilla_step` | `$7E0C54` | 10 | Per-type step | `src/variables.h:686` `ancilla_step` |
| `ancilla_item_to_link` | `$7E0C5E` | 10 | Item id for receipt ancillae | `src/variables.h:687` `ancilla_item_to_link` |
| `ancilla_timer` | `$7E0C68` | 10 | Countdown | `src/variables.h:688` `ancilla_timer` |
| `ancilla_dir` | `$7E0C72` | 10 | Direction 0 up, 1 down, 2 left, 3 right (inferred from hookshot tables) | `src/variables.h:689` `ancilla_dir`; `src/tile_detect.c:131` `Hookshot_CheckSingleLayerTileCollision` |
| `ancilla_floor`, `ancilla_floor2` | `$7E0C7C`, `$7E03CA` | 10 / 5 | Layer (copied from Link's layer flags at spawn) | `src/variables.h:690` `ancilla_floor`; `src/variables.h:379` `ancilla_floor2` |
| `ancilla_z`, `ancilla_z_vel` | `$7E029E`, `$7E0294` | 10 | Height | `src/variables.h:214` `ancilla_z` |
| `ancilla_tile_attr` | `$7E03E4` | 5 | Last tile attribute under the ancilla | `src/variables.h:385` `ancilla_tile_attr`; `src/ancilla.c:934` `Ancilla_CheckTileCollision_targeted` |
| `ancilla_arr*`, `ancilla_K/L/A/B/G/H/R/S/T/U` | `$7E0380`.. | 5 or 10 | Per-type scratch (some arrays were resized to 5 entries by the port, see comment at `src/variables.h:369`) | `src/variables.h:356` `ancilla_K` |
| `ancilla_alloc_rotate` | `$7E03C4` | – | Round-robin pointer for slot reuse | `src/variables.h:377` `ancilla_alloc_rotate` |

## 11. Camera and scroll

| Name | Address | Type | Meaning | Source |
|---|---|---|---|---|
| `BG2HOFS_copy2`, `BG2VOFS_copy2` | `$7E00E2`, `$7E00E8` | u16 | Main-layer scroll in world pixels. **Screen X = world X − `BG2HOFS_copy2`, screen Y = world Y − `BG2VOFS_copy2`** (visible area 256 × 224). | `src/variables.h:135` `BG2HOFS_copy2`; `src/variables.h:138` `BG2VOFS_copy2`; `src/sprite.c:1835` `Sprite_PrepOamCoordOrDoubleRet`; `src/ancilla.c:5554` `Ancilla_PrepOamCoord` |
| `BG1HOFS_copy2`, `BG1VOFS_copy2` | `$7E00E0`, `$7E00E6` | u16 | Second layer scroll; differs from BG2 in rooms with moving floors/walls (collision modes 2 and 3) | `src/variables.h:134` `BG1HOFS_copy2`; `src/player.c:4033` `CheckIfRoomNeedsDoubleLayerCheck` |
| `BG1HOFS_copy` .. `BG2VOFS_copy` | `$7E011E`–`$7E0124` | u16 | Values actually sent to the PPU (include shake offsets `bg1_x_offset`, `bg1_y_offset`) | `src/variables.h:170`–`173` `BG2HOFS_copy` .. `BG1VOFS_copy`; `src/dungeon.c:6504` `Module07_Dungeon` |
| `bg1_x_offset`, `bg1_y_offset` | `$7E011A`, `$7E011C` | u16 | Extra BG offsets (screen shake, inferred), temporarily added to the `_copy2` values while sprites run | `src/variables.h:168` `bg1_x_offset`; `src/dungeon.c:6504` `Module07_Dungeon` |
| `room_bounds_y`, `room_bounds_x` | `$7E0600`, `$7E0608` | 4 × u16 | Indoor camera limits | `src/variables.h:1463` `room_bounds_y`; `src/variables.h:1464` `room_bounds_x` |
| `camera_y_coord_scroll_low` .. `camera_x_coord_scroll_hi` | `$7E0618`–`$7E061E` | u16 | Camera follow thresholds | `src/variables.h:531`–`534` `camera_y_coord_scroll_low` |
| `tilemap_location_calc_mask` | `$7E00EC` | u16 | Mask applied to coordinates before tile lookups: `0x1F8` indoors, `~7` outdoors | `src/variables.h:140` `tilemap_location_calc_mask`; `src/dungeon.c:8340` `Dungeon_LoadEntrance`; `src/overworld.c:1814` `Overworld_LoadNewScreenProperties` |

## 12. Dungeon room state: doors, chests, pits, blocks, torches, stairs, tags

Semantics are explained in `docs/NAVIGATION_DATA.md` section 7.

| Name | Address | Type | Meaning | Source |
|---|---|---|---|---|
| `dung_hdr_collision` | `$7E046C` | u8 | Room collision mode from the header (0 one layer, 1 both layers, 2 and 3 moving layer, 4 moving water; names inferred, behaviour in `Link_HandleCardinalCollision`) | `src/variables.h:458` `dung_hdr_collision`; `src/dungeon.c:3670` `Dungeon_LoadHeader` |
| `dung_hdr_collision_2` | `$7E00AD` | u8 | Room "effect" (index into `kDungeon_Effect_Handler`) | `src/variables.h:120` `dung_hdr_collision_2`; `src/dungeon.c:190` `kDungeon_Effect_Handler` |
| `dung_hdr_tag` | `$7E00AE` | u8[2] | Two room tags (puzzle/event routines, `kDungTagroutines`) | `src/variables.h:121` `dung_hdr_tag`; `src/dungeon.c:201` `kDungTagroutines` |
| `dung_hdr_travel_destinations` | `$7EC000` | u8[5] | [0] room below holes / warp target, [1..4] staircase destination rooms | `src/variables.h:930` `dung_hdr_travel_destinations`; `src/dungeon.c:3670` `Dungeon_LoadHeader` |
| `dung_hdr_hole_teleporter_plane`, `dung_hdr_staircase_plane` | `$7E063C`, `$7E063D` | u8, u8[4] | Layer to land on after hole/warp, per staircase | `src/variables.h:550` `dung_hdr_hole_teleporter_plane`; `src/variables.h:551` `dung_hdr_staircase_plane` |
| `dung_want_lights_out` | `$7EC005` | u8 | Dark room (lamp needed) | `src/variables.h:931` `dung_want_lights_out` |
| `dung_savegame_state_bits` | `$7E0402` | u16 | Room state: `save_dung_info` bits 4–11 shifted left 4. `0x0100`..`0x2000` = chest 0..5 opened (`kChestOpenMasks`); `0x8000` room-specific event done (boss defeated, spikes off) (inferred) | `src/variables.h:401` `dung_savegame_state_bits`; `src/dungeon.c:112` `kChestOpenMasks` |
| `dung_door_opened` | `$7E0400` | u16 | Door slot k opened = bit `kUpperBitmasks[k]` (slot 0 = `0x8000`); only bits 12–15 are saved | `src/variables.h:400` `dung_door_opened`; `src/dungeon.c:8059` `Dung_SaveDataForCurrentRoom` |
| `dung_door_opened_incl_adjacent` | `$7E068C` | u16 | Same, including doors opened from the neighbouring room; slots 4–7 start open (`0x0F00`) | `src/variables.h:569` `dung_door_opened_incl_adjacent`; `src/dungeon.c:3670` `Dungeon_LoadHeader` |
| `door_type_and_slot` | `$7E1980` | u16[16] | Low byte door type (`kDoorType_*`), high byte slot | `src/variables.h:798` `door_type_and_slot`; `src/dungeon.c:3490` `RoomDraw_FlagDoorsAndGetFinalType` |
| `dung_door_tilemap_address` | `$7E19A0` | u16[16] | Door position as a tilemap byte offset (`/2` = attribute index) | `src/variables.h:799` `dung_door_tilemap_address` |
| `dung_door_direction` | `$7E19C0` | u16[16] | Low 2 bits: 0 north, 1 south, 2 west, 3 east | `src/variables.h:800` `dung_door_direction`; `src/dungeon.c:2683` `RoomData_DrawObject_Door` |
| `dung_exit_door_count`, `dung_exit_door_addresses` | `$7E19E0`, `$7E19E2` | u16, u16[4] | Doors that lead outside | `src/variables.h:801` `dung_exit_door_count` |
| `dung_flag_trapdoors_down` | `$7E0468` | u16 | Shutter doors closed (1) or open (0) | `src/variables.h:456` `dung_flag_trapdoors_down` |
| `invisible_door_dir_and_index_x2` | `$7E0436` | u16 | Invisible door (opens when facing it) | `src/variables.h:427` `invisible_door_dir_and_index_x2` |
| `big_key_door_message_triggered` | `$7E04B8` | u16 | Suppresses repeating the "need big key" message | `src/variables.h:497` `big_key_door_message_triggered` |
| `dung_chest_locations` | `$7E06E0` | u16[6] | Chest k position (tilemap byte offset); bit 15 = big-key lock block after load | `src/variables.h:581` `dung_chest_locations`; `src/dungeon.c:3858` `Dungeon_LoadObjectAttribute` |
| `dung_num_chests_x2`, `dung_num_bigkey_locks_x2` | `$7E0496`, `$7E0498` | u16 | Counts × 2 | `src/variables.h:479` `dung_num_chests_x2` |
| `minigame_credits` | `$7E04C4` | u8 | Openings left in chest minigames | `src/variables.h:505` `minigame_credits`; `src/dungeon.c:5828` `OpenMiniGameChest` |
| `dung_replacement_tile_state` | `$7E0500` | u16[16] | Replaceable object k (attribute `0x70 + k`): `0x0000` push block, `0x1111` pot, `0x4040` hammer peg, `0x3030`–`0x3333` bombable floor | `src/variables.h:512` `dung_replacement_tile_state`; `src/dungeon.c:3596` `RoomDraw_SinglePot`; `src/dungeon.c:3628` `RoomDraw_HammerPegSingle`; `src/dungeon.c:3641` `DrawObjects_PushableBlock` |
| `dung_object_tilemap_pos` | `$7E0540` | u16[16] | Object k position (byte offset; `& 0x3FFF`); for torches bit 15 = lit | `src/variables.h:514` `dung_object_tilemap_pos`; `src/dungeon.c:4526` `RoomTag_TorchPuzzleDoor` |
| `dung_misc_objs_index`, `dung_index_of_torches_start` | `$7E042C`, `$7E0478` | u16 | End of the object list and start of torches (× 2) | `src/variables.h:423` `dung_misc_objs_index`; `src/variables.h:464` `dung_index_of_torches_start` |
| `pushedblocks_*` | `$7E05E0`–`$7E05F8` | u16[4] each | Blocks currently sliding | `src/variables.h:519` `pushedblocks_x_hi` |
| `movable_block_datas` | `$7EF940` | {room, tilemap}[] | Current positions of all push blocks in the game | `src/variables.h:1453` `movable_block_datas`; `src/dungeon.c:2544` `Dungeon_LoadRoom` |
| `dung_torch_timers` | `$7E04F0` | u8[16] | Lit-torch timeouts | `src/variables.h:511` `dung_torch_timers` |
| `dung_num_lit_torches` | `$7E045A` | u8 | Lit torches (lighting level) | `src/variables.h:446` `dung_num_lit_torches` |
| `dung_torch_data` | `$7EFB40` | u16[] | Torch lists per room | `src/variables.h:1135` `dung_torch_data` |
| `tiledetect_pit_tile` | `$7E0059` | u8 | Pit bits from the last tile probe | `src/variables.h:65` `tiledetect_pit_tile` |
| `kind_of_in_room_staircase`, `which_staircase_index`, `cur_staircase_plane` | `$7E044A`, `$7E0462`, `$7E048A` | u16 / u8 | In-room stair kind; staircase attribute and destination plane being used | `src/variables.h:437` `kind_of_in_room_staircase`; `src/variables.h:452` `which_staircase_index`; `src/dungeon.c:4302` `Dungeon_DetectStaircase` |
| `dung_inter_starcases`, `dung_stairs_table_1`, `dung_stairs_table_2` | `$7E06B0`, `$7E06B8`, `$7E06EC` | u16[] | Staircase positions | `src/variables.h:1420` `dung_inter_starcases`; `src/variables.h:1421` `dung_stairs_table_1`; `src/variables.h:582` `dung_stairs_table_2` |
| `star_shaped_switches_tile` | `$7E06A0` | u16[] | Star switch positions | `src/variables.h:1419` `star_shaped_switches_tile` |
| `dung_flag_movable_block_was_pushed`, `dung_flag_statechange_waterpuzzle`, `dung_flag_somaria_block_switch` | `$7E0641`, `$7E0642`, `$7E0646` | u8 | Puzzle event flags read by room tags | `src/variables.h:552` `dung_flag_movable_block_was_pushed` |
| `orange_blue_barrier_state` | `$7EC172` | u16 | Crystal peg colour state | `src/variables.h:992` `orange_blue_barrier_state`; `src/dungeon.c:4271` `Dungeon_FlipCrystalPegAttribute` |
| `dung_blastwall_flag_x`, `dung_blastwall_flag_y` | `$7E0452`, `$7E0453` | u8 | Blast wall opened | `src/variables.h:440` `dung_blastwall_flag_x` |
| `dung_floor_move_flags`, `dung_floor_x_vel`, `dung_floor_y_vel`, `dung_floor_x_offs`, `dung_floor_y_offs` | `$7E041A`, `$7E0312`, `$7E0310`, `$7E0422`, `$7E0424` | u16 | Moving floor / wall state | `src/variables.h:414` `dung_floor_move_flags`; `src/variables.h:281` `dung_floor_x_vel` |
| `link_on_conveyor_belt` | `$7E03F3` | u8 | 1 up, 2 down, 3 left, 4 right (from attributes `0x68`–`0x6B`) | `src/variables.h:391` `link_on_conveyor_belt`; `src/player.c:4178` `StartMovementCollisionChecks_Y_HandleIndoors` |
| `pots_revealed_in_room` | `$7EF580` | u16[] | Pot secrets already revealed, per room (not part of the save slot) | `src/variables.h:1131` `pots_revealed_in_room`; `src/dungeon.c:5598` `RevealPotItem` |
| `memorized_tile_addr`, `memorized_tile_value`, `num_memorized_tiles` | `$7EF800`, `$7EFA00`, `$7E04AC` | u16[] | Overworld map16 changes in the current area (cut bushes, lifted rocks) | `src/variables.h:1132` `memorized_tile_addr`; `src/overworld.c:2727` `Overworld_Memorize_Map16_Change` |

## 13. Tile attribute tables

| Name | Address | Size | Indexing | Source |
|---|---|---|---|---|
| `dung_bg2_attr_table` | `$7F2000` | 0x1000 bytes | Indoors, upper layer (`link_is_on_lower_level == 0`). Index = `((y & 0x1F8) << 3) \| ((x & 0x1F8) >> 3)`: 64 × 64 cells of 8 × 8 px covering the current 512 × 512 room. | `src/variables.h:1161` `dung_bg2_attr_table`; `src/tile_detect.c:245` `TileDetection_Execute`; `src/sprite.c:2034` `GetTileAttribute` |
| `dung_bg1_attr_table` | `$7F3000` | 0x1000 bytes | Indoors, lower layer. Same index; code usually reaches it as `dung_bg2_attr_table[index + 0x1000]`. | `src/variables.h:1162` `dung_bg1_attr_table` |
| `attributes_for_tile` | `$7EFE00` | 0x200 bytes | Dungeon tile number (`tilemap word & 0x3FF`) → attribute. `0x000`–`0x13F` and `0x1C0`–`0x1FF` from `kDungeon_DefaultAttr`; `0x140`–`0x1BF` replaced per tileset from `kDungAttrsForTile`. | `src/variables.h:1138` `attributes_for_tile`; `src/misc.c:939` `Init_LoadDefaultTileAttr`; `src/dungeon.c:8743` `Dungeon_LoadCustomTileAttr` |
| `dung_bg2`, `dung_bg1` | `$7E2000`, `$7E4000` | 0x1000 × u16 each | Indoors: the room's tilemaps (64 × 64 tiles) from which the attribute tables are built | `src/variables.h:926` `dung_bg2`; `src/variables.h:927` `dung_bg1`; `src/dungeon.c:3839` `Dungeon_LoadBasicAttribute_full` |
| `overworld_tileattr` | `$7E2000` | u16[] | Outdoors: **map16 tile numbers** (not attributes) for the current area, 64 per row, index `row16 * 64 + col16`. The attribute is derived through `kMap16ToMap8` and `kMap8DataToTileAttr`. | `src/variables.h:1416` `overworld_tileattr`; `src/tile_detect.c:14` `Overworld_GetTileAttributeAtLocation` |

Attribute values and lookup procedures are in `docs/NAVIGATION_DATA.md` section 2.

## 14. Menus and cursors (summary)

| Screen | Cursor | Source |
|---|---|---|
| File select | `selectfile_R16` (`g_ram[0xC8]`): 0–2 slots, 3 copy, 4 erase | `src/select_file.c:10` `selectfile_R16`; `src/select_file.c:309` `FileSelect_Main` |
| Naming keyboard | `selectfile_var3` column (`$7E0B10`), `selectfile_var5` row (`$7E0B15`), `selectfile_var4` name position (`$7E0B12`) | `src/variables.h:1279` `selectfile_var3`; `src/select_file.c:755` `NameFile_DoTheNaming` |
| Item menu | `hud_cur_item` (`$7E0202`); in the bottle box, `link_item_bottle_index` (`$7EF34F`, 1–4); menu state `overworld_map_state` (`$7E0200`) | `src/variables.h:189` `hud_cur_item`; `src/hud.c:465` `Hud_Module_Run`; `src/hud.c:759` `Hud_BottleMenu` |
| Select (save) menu, choices | `choice_in_multiselect_box` (`$7E1CE8`) | `src/variables.h:828` `choice_in_multiselect_box` |
| Game over | `subsubmodule_index` (`$7E00B0`): 0, 1, 2; choice 2 does not count as a death | `src/messaging.c:747` `GameOver_SaveAndOrContinue` |

Details, including the naming grid, are in `docs/UI_SCREENS.md`.

## 15. Where the rest lives

- `src/variables.h` holds roughly 1,500 macros; anything not listed here (PPU register copies, DMA sources, palette buffers, intro/attract/polyhedral state, per-effect scratch) is there, grouped by address.
- Per-module scratch macros are local to their files (`src/ancilla.c:28` `swordbeam_temp_x`, `src/ending.c:119` `intro_sword_ypos`, `src/select_file.c:10` `selectfile_R16`, `src/dungeon.c:127` `adjacent_doors_flags`).
- Constant data (room layouts, entrances, exits, secrets, sprite lists, tile tables) is in the asset file, accessed through `src/assets.h`; see `docs/NAVIGATION_DATA.md`.

## 16. Save RAM (sram)

`g_zenv.sram` is 8192 bytes (`src/zelda_rtl.c:269` `ZeldaInitialize`), persisted to `saves/sram.dat` (`src/zelda_rtl.c:881` `ZeldaWriteSram`, which first renames the old file to `saves/sram.bak`).

| Item | Detail | Source |
|---|---|---|
| Slots | 3 slots of `0x500` bytes at `0x000`, `0x500`, `0xA00`. | `src/select_file.c:309` `FileSelect_Main`; `src/messaging.c:257` `SaveGameFile` |
| Mirror | Each slot is also written at `+0xF00` (`0xF00`, `0x1400`, `0x1900`). If a slot's checksum fails at start-up the mirror is copied back; if both fail, both are cleared. | `src/messaging.c:257` `SaveGameFile`; `src/select_file.c:178` `Intro_ValidateSram` |
| Contents | A slot is a byte copy of `$7EF000`–`$7EF4FF` (`save_dung_info` .. the checksum). So slot offset `o` = WRAM `$7EF000 + o`, e.g. `0x340` = `link_item_bow`. Loaded by `CopySaveToWRAM`, saved by `SaveGameFile`. | `src/messaging.c:2088` `CopySaveToWRAM`; `src/messaging.c:257` `SaveGameFile` |
| Current slot | `srm_var1` (u16 at sram `0x1FFE`) = slot × 2 + 2 (2, 4, 6). Slot offset = `((srm_var1 >> 1) - 1) * 0x500`. | `src/variables.h:1359` `srm_var1`; `src/select_file.c:755` `NameFile_DoTheNaming`; `src/messaging.c:2312` `Text_WritePlayerName` |
| Valid marker | u16 `0x55AA` at slot `+0x3E5` means "slot in use". Cleared to 0 at boot if it is anything else. | `src/select_file.c:858` `NameFile_DoTheNaming`; `src/select_file.c:318` `FileSelect_Main`; `src/zelda_rtl.c:328` `Startup_InitializeMemory` |
| Checksum | u16 at slot `+0x4FE`. The sum of all 0x280 little-endian words of the slot must equal `0x5A5A`. | `src/select_file.c:15` `Intro_CheckCksum`; `src/select_file.c:157` `Intro_FixCksum`; `src/messaging.c:257` `SaveGameFile` |

Named offsets (`src/load_gfx.h:5`–`11` `kSrmOffs_Gloves` .. `kSrmOffs_Health`; add the slot base):

| Constant | Offset | Meaning |
|---|---|---|
| `kSrmOffs_Gloves` | `0x354` | Gloves (= `link_item_gloves`) |
| `kSrmOffs_Sword` | `0x359` | Sword level |
| `kSrmOffs_Shield` | `0x35A` | Shield level |
| `kSrmOffs_Armor` | `0x35B` | Armor |
| `kSrmOffs_Health` | `0x36C` | Health capacity (eighths; hearts = `>> 3`) |
| `kSrmOffs_Name` | `0x3D9` | Player name, 6 × u16 (`0x3D9`–`0x3E4`) |
| `kSrmOffs_DiedCounter` | `0x405` | Total deaths, written when the game is finished; `0xFFFF` until then (not displayed) |

Other useful slot offsets: `0x000` room data, `0x280` overworld event flags, `0x340`–`0x37B` items and HUD values, `0x3C5` progress, `0x3CA` dark world flag, `0x3CC` follower, `0x3E7` deaths per dungeon (`deaths_per_palace`), `0x403` deaths since the last dungeon (`death_save_counter`) (`src/variables.h:1127` `deaths_per_palace`; `src/variables.h:1128` `death_save_counter`; `src/dungeon.c:2537` `SavePalaceDeaths`).

**Name encoding.** Each name character is a u16 tile number: for name code `c`, stored value `w = (c & 0xF0) * 2 + (c & 0x0F)` (`src/select_file.c:755` `NameFile_DoTheNaming`). Decode with `c = (w & 0x0F) | ((w >> 1) & 0xF0)`, then `Text_FilterPlayerNameCharacters(c)` converts it to the dialogue alphabet index (`src/messaging.c:2312` `Text_WritePlayerName`; `src/messaging.c:2326` `Text_FilterPlayerNameCharacters`). In the US alphabet that index is 0–25 `A`–`Z`, 26–51 `a`–`z`, 52–61 `0`–`9`, `0x59` space (`assets/text_compression.py:3` `kTextAlphabet_US`). A fresh slot's name is six `0xA9` words, which decode to `0x59`, a blank (`src/select_file.c:737` `NameFile_EraseSave`). Trailing blanks are trimmed when the name is inserted into dialogue. The grid-to-code table is `kNamePlayer_Tab3` (`src/select_file.c:766` `kNamePlayer_Tab3`); see `docs/UI_SCREENS.md`.

## Open questions

1. `sram_progress_indicator`, `sram_progress_flags` and `sram_progress_indicator_3` values are only partly traced; the stage names in section 7 are standard ALttP knowledge, not confirmed in code.
2. Settled 2026-12-10: item levels are confirmed against the menu's text and pictures (2026-12-09), the bow alone (level 1) and bottle values 1, 3, 5 and 7 with a test save, and flute level 3 from the code and the original's tables (the flute after the weathervane, which calls the bird; the menu draws it like level 2; `docs/UI_SCREENS.md`, "Seen on screen").
3. Follower ids 5 and 14 (set in `Uncle_AtHouse` and `Ancilla22_ItemReceipt`) are probably invisible "telepathy" triggers, not visible companions (inferred). Id 8 is tested (`src/ancilla.c:6254` `AncillaAdd_DwarfPoof`, `src/player.c:3026` `HandleFollowersAfterMirroring`) but no direct assignment was found; it may be the rescued smith (inferred).
4. `link_is_on_lower_level` is forced to 0 at the end of every movement step in rooms with collision modes 1–3 (`src/player.c:4047` `CreateVelocityFromMovingBackground`). It is unclear whether the variable is a reliable "which layer is Link on" signal in those rooms; the navigation layer may need to check both tables there.
5. `dung_cur_floor` basement numbering (`0xFF` = B1) is inferred from `Hud_FloorIndicator`. In the chapter 1 replay (2026-12-19) the castle's basements came out as B1, B2 and B3 in step, and "2F" was confirmed by a picture; a picture of a basement label would settle it.
6. `sprite_flags4` bit 7, `sprite_flags5` bits and most `sprite_defl_bits` bits are only partly understood.
7. `save_ow_event_info` bit `0x40` as "item collected" is inferred from sprite code that sets it after pickups; confirm per area.
8. `freeRam` (`$7F5BA0`) looks unused; confirm before relying on it for anything.
