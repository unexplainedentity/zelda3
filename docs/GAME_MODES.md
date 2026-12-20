# Game Modes

Verified against upstream snesrev/zelda3 commit `45a149d8` on 2026-12-07.

This document lists the game's mode state machine: the main module table `kMainRouting`, the submodule tables and switch statements under each module that matters for an accessibility layer (interface menus and text, intro, file select, game over, dungeon, overworld, attract, ending), the other function-pointer routing tables in the code, and the RAM variables that hold mode state. It is meant for writing code that answers "what screen is the player on, and what is happening in it" by reading RAM once per frame. Every claim cites `path:line` plus a symbol name. Line numbers refer to the unmodified upstream files at commit `45a149d8`; the accessibility branch's own `// ACCESS:` patches shift some lines in the working tree, so search by symbol name if a line does not match. Anything not read directly from the source is marked "(inferred)".

## 1. How dispatch works

- Each game frame, `ZeldaRunGameLoop` calls `Module_MainRouting` (`src/zelda_rtl.c:260`), which calls `kMainRouting[main_module_index]()` (`src/misc.c:324-326`).
- Mode state is three bytes deep: `main_module_index` (`g_ram+0x10`, `src/variables.h:3`), `submodule_index` (`g_ram+0x11`, `src/variables.h:4`) and `subsubmodule_index` (`g_ram+0xB0`, `src/variables.h:122`). Many modules use extra state bytes instead of, or below, these (for example `overworld_map_state`, `attract_state`, `messaging_module`, `text_render_state`; section 3).
- Tables are written one entry per line, so entry `i` of a table declared at line `L` is at line `L + 1 + i`. The "Entry line" columns below follow that rule.
- None of the dispatchers bounds-check the index (for example `src/misc.c:325`, `src/dungeon.c:6506`, `src/overworld.c:705`); an out-of-range or NULL slot would crash (inferred).

## 2. Main modules: `kMainRouting` (`src/misc.c:151`)

| Index | Entry line | Function | Defined at | Meaning |
|---|---|---|---|---|
| 0x00 | `src/misc.c:152` | `Module00_Intro` | `src/ending.c:506` | Title/intro sequence (logo, triforce, sword). |
| 0x01 | `src/misc.c:153` | `Module01_FileSelect` | `src/select_file.c:194` | File select screen. |
| 0x02 | `src/misc.c:154` | `Module02_CopyFile` | `src/select_file.c:365` | Copy file screen. |
| 0x03 | `src/misc.c:155` | `Module03_KILLFile` | `src/select_file.c:614` | Erase file screen. |
| 0x04 | `src/misc.c:156` | `Module04_NameFile` | `src/select_file.c:728` | Name entry for a new file. |
| 0x05 | `src/misc.c:157` | `Module05_LoadFile` | `src/misc.c:542` | Load the chosen file and pick the start location. |
| 0x06 | `src/misc.c:158` | `Module_PreDungeon` | `src/dungeon.c:6408` | Load an indoor entrance; ends by setting module 0x07 (`src/dungeon.c:6483`). |
| 0x07 | `src/misc.c:159` | `Module07_Dungeon` | `src/dungeon.c:6504` | Indoor gameplay (dungeons, houses, caves). |
| 0x08 | `src/misc.c:160` | `Module08_OverworldLoad` | `src/overworld.c:415` | Load the overworld. |
| 0x09 | `src/misc.c:161` | `Module09_Overworld` | `src/overworld.c:704` | Overworld gameplay. |
| 0x0A | `src/misc.c:162` | `Module08_OverworldLoad` | `src/overworld.c:415` | Same function as 0x08; "special overworld" load (inferred from the pairing with 0x0B; no literal assignment of 10 to `main_module_index` was found by grep). |
| 0x0B | `src/misc.c:163` | `Module09_Overworld` | `src/overworld.c:704` | Special overworld areas. Entered by `Overworld_CheckSpecialSwitchArea` (`src/overworld.c:2782`, sets module 11 at `:2791`); player control uses `ScrollAndCheckForSOWExit` instead of normal transitions when the module is 11 (`src/overworld.c:781-787`); exit back to module 9 at `src/overworld.c:1210-1213`. |
| 0x0C | `src/misc.c:164` | `Module_Unknown0` | `src/misc.c:203` | Unused; `assert(0)`. |
| 0x0D | `src/misc.c:165` | `Module_Unknown1` | `src/misc.c:207` | Unused; `assert(0)`. |
| 0x0E | `src/misc.c:166` | `Module0E_Interface` | `src/messaging.c:277` | Interface overlay: item menu, text box, maps, potions, flute, save menu (section 4). |
| 0x0F | `src/misc.c:167` | `Module0F_SpotlightClose` | `src/overworld.c:576` | Closing iris when using an entrance or exit (entered from `Dung_HandleExitToOverworld`, `src/dungeon.c:8011`, and `Overworld_UseEntrance`, `src/overworld.c:3282`). |
| 0x10 | `src/misc.c:168` | `Module10_SpotlightOpen` | `src/overworld.c:673` | Opening iris after a load (entered from `Module08_02_LoadAndAdvance`, `src/overworld.c:2064`). |
| 0x11 | `src/misc.c:169` | `Module11_DungeonFallingEntrance` | `src/dungeon.c:7794` | Falling through a hole into an indoor area (entered from `LinkState_Pits`, `src/player.c:1553`). |
| 0x12 | `src/misc.c:170` | `Module12_GameOver` | `src/messaging.c:598` | Death, game over, fairy revival (entered from `Link_ControlHandler`, `src/player.c:171`, and `RecoverPositionAfterDrowning`, `src/overworld.c:570`). |
| 0x13 | `src/misc.c:171` | `Module13_BossVictory_Pendant` | `src/misc.c:594` | Pendant boss victory (entered from `PrepareDungeonExitFromBossFight`, `src/dungeon.c:2529`). |
| 0x14 | `src/misc.c:172` | `Module14_Attract` | `src/attract.c:372` | Attract mode / story demo (entered from `Intro_WaitPlayer`, `src/ending.c:643`). |
| 0x15 | `src/misc.c:173` | `Module15_MirrorWarpFromAga` | `src/misc.c:650` | Warp sequence after the Agahnim fight (set by `KillAghanim_Func5`, `src/misc.c:271`). |
| 0x16 | `src/misc.c:174` | `Module16_BossVictory_Crystal` | `src/misc.c:658` | Crystal boss victory (`src/dungeon.c:2527`). |
| 0x17 | `src/misc.c:175` | `Module17_SaveAndQuit` | `src/misc.c:868` | Save and quit fade-out (from the save menu, `src/messaging.c:372`; also `WallMaster_SendPlayerToLastEntrance`, `src/misc.c:889`). |
| 0x18 | `src/misc.c:176` | `Module18_GanonEmerges` | `src/ending.c:262` | Cutscene after the tower boss (`src/dungeon.c:2519`). |
| 0x19 | `src/misc.c:177` | `Module19_TriforceRoom` | `src/ending.c:343` | Final room sequence (entered at `src/dungeon.c:2113`). |
| 0x1A | `src/misc.c:178` | `Module1A_Credits` | `src/ending.c:1279` | Ending scenes and credits (set at `src/ending.c:466`). |
| 0x1B | `src/misc.c:179` | `Module1B_SpawnSelect` | `src/messaging.c:382` | Choose the start location after loading a file (set by `Module05_LoadFile`, `src/misc.c:590`). |

The table is declared with 28 slots and has 28 entries (`src/misc.c:151-180`).

## 3. RAM variables that hold mode state

All are macros over `g_ram` in `src/variables.h` unless noted. Several addresses are shared between unrelated names; read them only in the module that owns them.

| Name | Address | Defined at | Meaning / values |
|---|---|---|---|
| `main_module_index` | 0x10 | `src/variables.h:3` | Main module, section 2. |
| `submodule_index` | 0x11 | `src/variables.h:4` | Submodule within the main module. |
| `nmi_boolean` | 0x12 | `src/variables.h:5` | Cleared at the end of each game loop; `Interrupt_NMI` does VRAM uploads and joypad reads only when it is clear (`src/zelda_rtl.c:262`; `src/nmi.c:142-146`). |
| `INIDISP_copy` | 0x13 | `src/variables.h:6` | Screen brightness 0-15 (0x80 = forced blank); many modules fade by counting it (for example `src/misc.c:873`). |
| `nmi_subroutine_index` | 0x17 | `src/variables.h:10` | Index into `kNmiSubroutines` (section 10). |
| `frame_counter` | 0x1A | `src/variables.h:13` | Incremented every game loop (`src/zelda_rtl.c:258`). |
| `player_is_indoors` | 0x1B | `src/variables.h:14` | Non-zero indoors; changes `Module0E_Interface` behaviour (`src/messaging.c:279`). |
| `attract_state` | 0x22 | `src/variables.h:1248` | Attract-mode state (section 8). Same byte as the low byte of `link_x_coord` (`src/variables.h:20`). |
| `attract_sequence` | 0x23 | `src/variables.h:1249` | Attract-mode scene (section 8). Same byte as the high byte of `link_x_coord`. |
| `link_player_handler_state` | 0x5D | `src/variables.h:69` | Link's state, index into `kPlayerHandlers` (section 10); names in `src/player.h:8-33`. |
| `overworld_screen_index` | 0x8A | `src/variables.h:97` | Current overworld screen (16-bit). |
| `dungeon_room_index` | 0xA0 | `src/variables.h:112` | Current indoor room (16-bit). |
| `dung_hdr_collision_2` | 0xAD | `src/variables.h:120` | Room layer effect, index into `kDungeon_Effect_Handler`. |
| `subsubmodule_index` | 0xB0 | `src/variables.h:122` | Third-level state. |
| `selectfile_R16` | 0xC8 | `src/select_file.c:10` (local macro) | File-select cursor: 0-2 file slots, 3 copy, 4 erase (`src/select_file.c:310`, `:337-338`, `:355`). Same byte as `some_menu_ctr` (`src/variables.h:131`), `R16` (`:1427`) and `overworld_entrance_sequence_counter` (`:1413`). |
| `joypad1H_last`, `filtered_joypad_H`, `filtered_joypad_L` | 0xF0, 0xF4, 0xF6 | `src/variables.h:143`, `:145`, `:146` | Joypad state as seen by game code; `filtered_*` are newly pressed bits (`src/nmi.c:163-169`). |
| `saved_module_for_menu` | 0x10C | `src/variables.h:159` | Module to return to when module 0x0E (or 0x16) ends. Set on entry (for example `src/misc.c:949`), restored on exit (for example `src/hud.c:711`, `src/messaging.c:2509`). |
| `which_entrance` | 0x10E | `src/variables.h:160` | Entrance being used. |
| `irq_flag` | 0x128 | `src/variables.h:175` | Mid-frame BG3 scroll split used by intro/file select (`src/zelda_rtl.c:203-212`). |
| `is_nmi_thread_active` | 0x12A | `src/variables.h:176` | Poly renderer "thread" active (`src/zelda_rtl.c:733`, `:738`). |
| `music_control`, `sound_effect_*` | 0x12C-0x12F | `src/variables.h:177-180` | Audio requests; see `docs/AUDIO.md`. |
| `overworld_map_state` | 0x200 | `src/variables.h:188` | Multi-purpose state byte: item menu state (`src/hud.c:467`), dungeon map state (`src/messaging.c:1522`), overworld map and flute menu state (`src/messaging.c:1055`, `:918`), Ganon-emerges state (`src/ending.c:278`), temporary counter in `BossVictory_Heal` (`src/misc.c:600-616`). |
| `dungmap_init_state` | 0x20D | `src/variables.h:199` | Dungeon-map drawing step (`src/messaging.c:1526`). |
| `flag_is_link_immobilized` | 0x2E4 | `src/variables.h:246` | Blocks the Start/map/Select checks in player control (`src/dungeon.c:6595`, `src/overworld.c:751`). |
| `overworld_area_index` | 0x40A | `src/variables.h:404` | Overworld area (parent screen of large areas). |
| `cur_palace_index_x2` | 0x40C | `src/variables.h:405` | Current dungeon number times two, 0xFF outside dungeons (`src/dungeon.c:6603`). |
| `trigger_special_entrance` | 0x4C6 | `src/variables.h:507` | Opening animation for special entrances (`src/overworld.c:3644-3650`). |
| `nmi_disable_core_updates` | 0x710 | `src/variables.h:588` | Suppresses Link graphics uploads in NMI (`src/nmi.c:173`). |
| `flag_block_link_menu` | 0xFFC | `src/variables.h:791` | Blocks menus in player control (`src/dungeon.c:6595`). |
| `text_render_state` | 0x1CD4 | `src/variables.h:816` | Text box drawing step, index into `kText_Render` (section 4.2). |
| `messaging_module` | 0x1CD8 | `src/variables.h:820` | Text sub-state, index into `kMessaging_Text` (section 4.2). |
| `choice_in_multiselect_box` | 0x1CE8 | `src/variables.h:828` | Selected option in a text choice box (`src/messaging.c:2589-2593`, `src/messaging.c:370`). |
| `dialogue_message_index` | 0x1CF0 | `src/variables.h:833` | Message number being shown (`src/messaging.c:2268`). |
| `sram_progress_indicator` | 0xF3C5 | `src/variables.h:1115` | Story progress in the save data. |
| `which_starting_point` | 0xF3C8 | `src/variables.h:1118` | Start location chosen in spawn select (`src/messaging.c:390`). |
| `savegame_is_darkworld` | 0xF3CA | `src/variables.h:1120` | World flag. |
| `messaging_text_buffer` | 0x11200 | `src/variables.h:1159` | Expanded message bytes written by `Text_LoadCharacterBuffer` (`src/messaging.c:2270`). |
| `enhanced_features0` | 0x64C | `src/features.h:51` | Optional feature bits (`kFeatures0_*`, `src/features.h:23-49`). |

Practical rule: when `main_module_index == 0x0E`, the underlying gameplay mode is `saved_module_for_menu`. Upstream uses the same idea in `ConfigurePpuSideSpace` (`src/zelda_rtl.c:144-146`).

## 4. Interface module 0x0E

`Module0E_Interface` (`src/messaging.c:277`) runs sprites, Link's OAM, rain, HUD refill and the lamp cone unless a map is fully up (`src/messaging.c:278-296`), then `RunInterface` dispatches `kMessagingSubmodules[submodule_index]` (`src/messaging.c:308-310`).

### 4.1 `kMessagingSubmodules` (`src/messaging.c:184`)

| Sub | Entry line | Function | Defined at | Meaning | Entered from |
|---|---|---|---|---|---|
| 0 | `src/messaging.c:185` | `Module_Messaging_0` | `src/messaging.c:304` | Unused; `assert(0)`. | - |
| 1 | `src/messaging.c:186` | `Hud_Module_Run` | `src/hud.c:465` | Item (equipment) menu. | Start in player control (`src/dungeon.c:6596-6601`, `src/overworld.c:752-757`). |
| 2 | `src/messaging.c:187` | `RenderText` | `src/messaging.c:2121` | Text box / dialogue. | `Main_ShowTextMessage` (`src/misc.c:944-952`), `Sprite_ShowMessageUnconditional` (`src/sprite.c:951`). |
| 3 | `src/messaging.c:188` | `Module0E_03_DungeonMap` | `src/messaging.c:1521` | Dungeon map. | Map button indoors, only inside a dungeon (`src/dungeon.c:6602-6609`). |
| 4 | `src/messaging.c:189` | `Module0E_04_RedPotion` | `src/messaging.c:331` | Health refill from a potion. | `src/player.c:2464-2466`. |
| 5 | `src/messaging.c:190` | `Module0E_05_DesertPrayer` | `src/messaging.c:312` | Reading the desert tablet effect. | `Link_PerformDesertPrayer` (`src/player.c:3011-3014`). |
| 6 | `src/messaging.c:191` | `Module_Messaging_6` | `src/messaging.c:243` | Unused; `assert(0)`. | - |
| 7 | `src/messaging.c:192` | `Messaging_OverworldMap` | `src/messaging.c:1054` | Overworld map. | Map button outdoors (`src/overworld.c:760-765`). |
| 8 | `src/messaging.c:193` | `Module0E_08_GreenPotion` | `src/messaging.c:340` | Magic refill. | `src/player.c:2474-2476`. |
| 9 | `src/messaging.c:194` | `Module0E_09_BluePotion` | `src/messaging.c:349` | Health and magic refill (chains to 8 and 4, `src/messaging.c:350-353`). | `src/player.c:2484-2486`. |
| 10 | `src/messaging.c:195` | `Module0E_0A_FluteMenu` | `src/messaging.c:917` | Flute travel map. | `src/ancilla.c:4750-4752`. |
| 11 | `src/messaging.c:196` | `Module0E_0B_SaveMenu` | `src/messaging.c:356` | Continue / save-and-quit menu. Choosing quit sets module 0x17 sub 1 (`src/messaging.c:370-375`). | `DisplaySelectMenu` (`src/messaging.c:2925-2935`), Select in player control (`src/dungeon.c:6610-6615`, `src/overworld.c:767-770`). |

### 4.2 Text box (`submodule_index == 2`)

- `RenderText` dispatches `kMessaging_Text[messaging_module]` (`src/messaging.c:2121-2123`; table `src/messaging.c:122`):

| `messaging_module` | Entry line | Function | Defined at |
|---|---|---|---|
| 0 | `src/messaging.c:123` | `Text_Initialize` | `src/messaging.c:2134` |
| 1 | `src/messaging.c:124` | `Text_Render` | `src/messaging.c:2340` |
| 2 | `src/messaging.c:125` | `RenderText_PostDeathSaveOptions` | `src/messaging.c:2125` |

- `Text_Render` dispatches `kText_Render[text_render_state]` (`src/messaging.c:2340-2342`; table `src/messaging.c:115`):

| `text_render_state` | Entry line | Function |
|---|---|---|
| 0 | `src/messaging.c:116` | `RenderText_Draw_Border` |
| 1 | `src/messaging.c:117` | `RenderText_Draw_BorderIncremental` |
| 2 | `src/messaging.c:118` | `RenderText_Draw_CharacterTilemap` |
| 3 | `src/messaging.c:119` | `RenderText_Draw_MessageCharacters` |
| 4 | `src/messaging.c:120` | `RenderText_Draw_Finish` (closes the box and returns to `saved_module_for_menu`, `src/messaging.c:2499-2510`) |

- The message text is expanded by `Text_LoadCharacterBuffer` (`src/messaging.c:2265`) into `messaging_text_buffer`. It is called from `Text_Initialize_initModuleStateLoop` (`src/messaging.c:2141`, call at `:2146`) and again when a choice cursor moves (`src/messaging.c:2596`, `:2668`, `:2690`, `:2710`). This document does not reproduce message contents.

### 4.3 Item menu (`submodule_index == 1`)

`Hud_Module_Run` switches on `overworld_map_state` (`src/hud.c:465-484`):

| State | Case line | Function |
|---|---|---|
| 0 | `src/hud.c:468` | `Hud_ClearTileMap` |
| 1 | `src/hud.c:469` | `Hud_Init` |
| 2 | `src/hud.c:470` | `Hud_BringMenuDown` |
| 3 | `src/hud.c:471` | `Hud_ChooseNextMode` |
| 4 | `src/hud.c:472` | `Hud_NormalMenu` (item selection) |
| 5 | `src/hud.c:473` | `Hud_UpdateHud` |
| 6 | `src/hud.c:474` | `Hud_CloseMenu` (returns to `saved_module_for_menu`, `src/hud.c:704-711`) |
| 7 | `src/hud.c:475` | `Hud_GotoBottleMenu` |
| 8 | `src/hud.c:476` | `Hud_InitBottleMenu` |
| 9 | `src/hud.c:477` | `Hud_ExpandBottleMenu` |
| 10 | `src/hud.c:478` | `Hud_BottleMenu` |
| 11 | `src/hud.c:479` | `Hud_EraseBottleMenu` |
| 12 | `src/hud.c:480` | `Hud_RestoreNormalMenu` |

### 4.4 Dungeon map (`submodule_index == 3`)

`Module0E_03_DungeonMap` dispatches `kDungMapSubmodules[overworld_map_state]` (`src/messaging.c:1521-1523`; table `src/messaging.c:91`, entries `:92-100`): 0 `DungMap_Backup`, 1 `Module0E_03_01_DrawMap`, 2 `DungMap_LightenUpMap`, 3 `DungeonMap_HandleInputAndSprites` (map is up and interactive), 4 `DungMap_4`, 5 `DungMap_FadeMapToBlack`, 6 `DungeonMap_RecoverGFX`, 7 `ToggleStarTilesAndAdvance`, 8 `DungMap_RestoreOld`. State 1 itself dispatches `kDungMapInit[dungmap_init_state]` (`src/messaging.c:1525-1527`; table `src/messaging.c:71`, entries `:72-76`): `Module0E_03_01_00_PrepMapGraphics`, `Module0E_03_01_01_DrawLEVEL`, `Module0E_03_01_02_DrawFloorsBackdrop`, `Module0E_03_01_03_DrawRooms`, `DungeonMap_DrawRoomMarkers`. `DrawLEVEL` draws the Dark World dungeons' "LEVEL" heading (`PLACE_NAMES.md` section 3).

### 4.5 Overworld map (`submodule_index == 7`) and flute menu (`submodule_index == 10`)

- `Messaging_OverworldMap` switches on `overworld_map_state` (`src/messaging.c:1054-1081`): 0 `WorldMap_FadeOut`, 1 `WorldMap_LoadLightWorldMap`, 2 `WorldMap_LoadDarkWorldMap`, 3 `WorldMap_LoadSpriteGFX`, 4 `WorldMap_Brighten`, 5 `WorldMap_PlayerControl` (map is up and interactive), 6 `WorldMap_RestoreGraphics`, 7 `WorldMap_ExitMap`.
- `Module0E_0A_FluteMenu` switches on `overworld_map_state` (`src/messaging.c:917-953`): 0 `WorldMap_FadeOut`, 1 `WorldMap_LoadLightWorldMap`, 2 `WorldMap_LoadSpriteGFX`, 3 `WorldMap_Brighten`, 4 sets `some_menu_ctr` and advances, 5 `FluteMenu_HandleSelection` (destination choice), 6 `WorldMap_RestoreGraphics`, 7 `FluteMenu_LoadSelectedScreen`, 8 `Overworld_LoadOverlayAndMap`, 9 `FluteMenu_FadeInAndQuack`; other values `assert(0)`.

### 4.6 Desert prayer (`submodule_index == 5`) and save menu (`submodule_index == 11`)

- `Module0E_05_DesertPrayer` switches on `subsubmodule_index` 0-4 (`src/messaging.c:312-329`).
- `Module0E_0B_SaveMenu` (`src/messaging.c:356-380`) renders the menu text with `RenderText`; when the text finishes (`submodule_index` returns to 0) it either starts save-and-quit (module 0x17, `src/messaging.c:370-375`) or restores the previous choice and continues.

## 5. Intro: `Module00_Intro` (`src/ending.c:506`)

- Skip: once `submodule_index >= skip_at` (4 with `kFeatures0_SkipIntroOnKeypress`, else 8), a new press of A, B, X, Y or Start calls `FadeMusicAndResetSRAMMirror` (`src/ending.c:507-512`), which sets module 0x01 (`src/ending.c:649-663`).
- Switch on `submodule_index` (`src/ending.c:513-526`):

| Sub | Function | Defined at |
|---|---|---|
| 0 | `Intro_Init` | `src/ending.c:529` |
| 1 | `Intro_Init_Continue` | `src/ending.c:539` |
| 2, 10 | `Intro_InitializeTriforcePolyThread` | `src/ending.c:665` |
| 3, 4, 9, 11 | `Intro_HandleAllTriforceAnimations` | `src/ending.c:703` |
| 5 | `IntroZeldaFadein` | `src/ending.c:591` |
| 6 | `Intro_SwordComingDown` | `src/ending.c:622` |
| 7 | `Intro_FadeInBg` | `src/ending.c:606` |
| 8 | `Intro_WaitPlayer` (times out to attract mode, module 0x14, `src/ending.c:641-646`) | `src/ending.c:636` |

## 6. File select, copy, erase, name (`src/select_file.c`)

All four use a `switch (submodule_index)`.

| Module | Sub | Case line | Function | Defined at |
|---|---|---|---|---|
| 0x01 `Module01_FileSelect` | 0 | `src/select_file.c:198` | `Module_SelectFile_0` | `src/select_file.c:207` |
| | 1 | `src/select_file.c:199` | `FileSelect_ReInitSaveFlagsAndEraseTriforce` | `src/select_file.c:231` |
| | 2 | `src/select_file.c:200` | `Module_EraseFile_1` | `src/select_file.c:245` |
| | 3 | `src/select_file.c:201` | `FileSelect_TriggerStripesAndAdvance` | `src/select_file.c:277` |
| | 4 | `src/select_file.c:202` | `FileSelect_TriggerNameStripesAndAdvance` | `src/select_file.c:283` |
| | 5 | `src/select_file.c:203` | `FileSelect_Main` (interactive) | `src/select_file.c:309` |
| 0x02 `Module02_CopyFile` | 0 | `src/select_file.c:368` | `FileSelect_EraseTriforce` | `src/select_file.c:236` |
| | 1 | `src/select_file.c:369` | `Module_EraseFile_1` | `src/select_file.c:245` |
| | 2 | `src/select_file.c:370` | `Module_CopyFile_2` | `src/select_file.c:377` |
| | 3 | `src/select_file.c:371` | `CopyFile_ChooseSelection` (source) | `src/select_file.c:387` |
| | 4 | `src/select_file.c:372` | `CopyFile_ChooseTarget` | `src/select_file.c:394` |
| | 5 | `src/select_file.c:373` | `CopyFile_ConfirmSelection` | `src/select_file.c:401` |
| 0x03 `Module03_KILLFile` | 0 | `src/select_file.c:616` | `FileSelect_EraseTriforce` | `src/select_file.c:236` |
| | 1 | `src/select_file.c:617` | `Module_EraseFile_1` | `src/select_file.c:245` |
| | 2 | `src/select_file.c:618` | `KILLFile_SetUp` | `src/select_file.c:624` |
| | 3 | `src/select_file.c:619` | `KILLFile_HandleSelection` | `src/select_file.c:634` |
| | 4 | `src/select_file.c:620` | `KILLFile_HandleConfirmation` | `src/select_file.c:641` |
| 0x04 `Module04_NameFile` | 0 | `src/select_file.c:730` | `NameFile_EraseSave` | `src/select_file.c:737` |
| | 1 | `src/select_file.c:731` | `Module_NamePlayer_1` | `src/select_file.c:143` |
| | 2 | `src/select_file.c:732` | `Module_NamePlayer_2` | `src/select_file.c:150` |
| | 3 | `src/select_file.c:733` | `NameFile_DoTheNaming` (interactive) | `src/select_file.c:755` |

Notes on `FileSelect_Main` (`src/select_file.c:309-363`): a slot counts as used when its SRAM word at `slot * 0x500 + 0x3E5` is `0x55AA` (`:317-318`). Up/down move `selectfile_R16` through five positions with wrap (`:330-339`). Confirming an empty slot goes to module 0x04 (`:344-347`); a used slot calls `CopySaveToWRAM` (`:352`), which sets module 0x05 (`src/messaging.c:2088`, `:2114`); positions 3 and 4 go to copy or erase if any file exists (`src/select_file.c:354-358`). Copy and erase return through `ReturnToFileSelect` (module 0x01, sub 1; `src/select_file.c:494-499`).

## 7. Death and game over: `kModule_Death` (`src/messaging.c:207`)

`Module12_GameOver` dispatches `kModule_Death[submodule_index]` and draws Link except in sub 9 (`src/messaging.c:598-602`).

| Sub | Entry line | Function | Defined at |
|---|---|---|---|
| 0 | `src/messaging.c:208` | `GameOver_AdvanceImmediately` | `src/messaging.c:604` |
| 1 | `src/messaging.c:209` | `Death_Func1` (stops music: `music_control = 241`, `src/messaging.c:609-613`) | `src/messaging.c:609` |
| 2 | `src/messaging.c:210` | `GameOver_DelayBeforeIris` | `src/messaging.c:635` |
| 3 | `src/messaging.c:211` | `GameOver_IrisWipe` | `src/messaging.c:645` |
| 4 | `src/messaging.c:212` | `Death_Func4` | `src/messaging.c:727` |
| 5 | `src/messaging.c:213` | `GameOver_SplatAndFade` | `src/messaging.c:682` |
| 6 | `src/messaging.c:214` | `Death_Func6` | `src/messaging.c:713` |
| 7 | `src/messaging.c:215` | `Animate_GAMEOVER_Letters_bounce` | `src/messaging.c:731` |
| 8 | `src/messaging.c:216` | `GameOver_Finalize_GAMEOVR` (draws the post-death options via `messaging_module = 2`, `src/messaging.c:739-740`) | `src/messaging.c:735` |
| 9 | `src/messaging.c:217` | `GameOver_SaveAndOrContinue` (the continue / save choice) | `src/messaging.c:747` |
| 10 | `src/messaging.c:218` | `GameOver_InitializeRevivalFairy` | `src/messaging.c:858` |
| 11 | `src/messaging.c:219` | `RevivalFairy_Main_bounce` | `src/messaging.c:865` |
| 12 | `src/messaging.c:220` | `GameOver_RiseALittle` | `src/messaging.c:869` |
| 13 | `src/messaging.c:221` | `GameOver_Restore0D` | `src/messaging.c:883` |
| 14 | `src/messaging.c:222` | `GameOver_Restore0E` | `src/messaging.c:894` |
| 15 | `src/messaging.c:223` | `GameOver_ResituateLink` | `src/messaging.c:900` |

`Death_Func15` (`src/messaging.c:777`) performs the save/continue outcome and can set module 0x05 (`src/messaging.c:819`).

## 8. Attract mode: `Module14_Attract` (`src/attract.c:372`)

Uses `attract_state` (not `submodule_index`). B or Start during most states jumps to state 9 (`src/attract.c:373-375`). Switch at `src/attract.c:377-388`:

| `attract_state` | Function | Defined at |
|---|---|---|
| 0 | `Attract_Fade` | `src/attract.c:391` |
| 1 | `Attract_InitGraphics` | `src/attract.c:407` |
| 2, 6 | `Attract_FadeOutSequence` | `src/attract.c:468` |
| 3, 7 | `Attract_LoadNewScene` | `src/attract.c:481` |
| 4 | `Attract_FadeInSequence` | `src/attract.c:457` |
| 5, 8 | `Attract_EnactStory` | `src/attract.c:649` |
| 9 | `Attract_SkipToFileSelect` (calls `FadeMusicAndResetSRAMMirror`, module 0x01) | `src/attract.c:940` |

`Attract_LoadNewScene` switches on `attract_sequence` (`src/attract.c:482-489`): 0 `AttractScene_PolkaDots` (`:492`), 1 `AttractScene_WorldMap` (`:498`), 2 `AttractScene_ThroneRoom` (`:516`), 3 `Attract_PrepZeldaPrison` (`:553`), 4 `Attract_PrepMaidenWarp` (`:585`), 5 `AttractScene_EndOfStory` (`:626`). `Attract_EnactStory` (`src/attract.c:650-656`): 0 `AttractDramatize_PolkaDots` (`:659`), 1 `AttractDramatize_WorldMap` (`:685`), 2 `Attract_ThroneRoom` (`:703`), 3 `AttractDramatize_Prison` (`:755`), 4 `AttractDramatize_AgahnimAltar` (`:801`). When the story ends, `Death_Func31` returns to module 0x00 (`src/attract.c:631`, `:644`).

## 9. Dungeon and overworld

### 9.1 Dungeon: `Module07_Dungeon` (`src/dungeon.c:6504`)

Each frame: layer effect (`src/dungeon.c:6505`), `kDungeonSubmodules[submodule_index]` (`:6506`), then, only while `submodule_index` stays 0, push blocks, camera, room tags, torches/doors and screen-edge transitions (`:6513-6525`); then sprites, Link's OAM and HUD (`:6544-6554`).

**Submodule 0 is "player control":** `Module07_00_PlayerControl` (`src/dungeon.c:6594-6620`). Unless Link is immobilised or menus are blocked (`:6595`), Start opens the item menu (module 0x0E sub 1, `:6596-6601`), the map button opens the dungeon map inside dungeons (sub 3, `:6602-6609`), Select opens the save menu if the story has started (`:6610-6615`), and item switching runs (`:6617`). Then `Link_Main` runs (`:6619`). Any other submodule is a transition or scripted event during which Link is not under normal control (inferred from the table contents).

`kDungeonSubmodules` (`src/dungeon.c:401`) is declared with 31 slots but has 27 entries, so 0x1B-0x1E are NULL.

| Sub | Entry line | Function | Defined at | Second-level table (index `subsubmodule_index`) |
|---|---|---|---|---|
| 0x00 | `src/dungeon.c:402` | `Module07_00_PlayerControl` | `src/dungeon.c:6594` | - |
| 0x01 | `src/dungeon.c:403` | `Module07_01_SubtileTransition` | `src/dungeon.c:6622` | `kDungeon_IntraRoomTrans` (`src/dungeon.c:271`, 8 entries; dispatch `:6626`) |
| 0x02 | `src/dungeon.c:404` | `Module07_02_SupertileTransition` | `src/dungeon.c:6670` | `kDungeon_InterRoomTrans` (`src/dungeon.c:281`, 16; dispatch `:6679`) |
| 0x03 | `src/dungeon.c:405` | `Module07_03_OverlayChange` | `src/dungeon.c:6846` | - |
| 0x04 | `src/dungeon.c:406` | `Module07_04_UnlockDoor` | `src/dungeon.c:6863` | - |
| 0x05 | `src/dungeon.c:407` | `Module07_05_ControlShutters` | `src/dungeon.c:6867` | - |
| 0x06 | `src/dungeon.c:408` | `Module07_06_FatInterRoomStairs` | `src/dungeon.c:6871` | - |
| 0x07 | `src/dungeon.c:409` | `Module07_07_FallingTransition` | `src/dungeon.c:7008` | `kDungeon_Submodule_7_DownFloorTrans` (`src/dungeon.c:299`, 18; dispatch `:7014`) |
| 0x08 | `src/dungeon.c:410` | `Module07_08_NorthIntraRoomStairs` | `src/dungeon.c:7078` | `kDungeon_StraightStaircaseDown` (`src/dungeon.c:359`, 2; dispatch `:7089`) |
| 0x09 | `src/dungeon.c:411` | `Module07_09_OpenCrackedDoor` | `src/dungeon.c:7165` | - |
| 0x0A | `src/dungeon.c:412` | `Module07_0A_ChangeBrightness` | `src/dungeon.c:7170` | - |
| 0x0B | `src/dungeon.c:413` | `Module07_0B_DrainSwampPool` | `src/dungeon.c:7179` | - |
| 0x0C | `src/dungeon.c:414` | `Module07_0C_FloodSwampWater` | `src/dungeon.c:7210` | - |
| 0x0D | `src/dungeon.c:415` | `Module07_0D_FloodDam` | `src/dungeon.c:7278` | `kWatergateFuncs` (`src/dungeon.c:319`, 6; dispatch `:7280`) |
| 0x0E | `src/dungeon.c:416` | `Module07_0E_SpiralStairs` | `src/dungeon.c:7283` | `kDungeon_SpiralStaircase` (`src/dungeon.c:329`, 20; dispatch `:7289`) |
| 0x0F | `src/dungeon.c:417` | `Module07_0F_LandingWipe` | `src/dungeon.c:7445` | `kDungeon_Submodule_F` (`src/dungeon.c:351`, 2; dispatch `:7446`) |
| 0x10 | `src/dungeon.c:418` | `Module07_10_SouthIntraRoomStairs` | `src/dungeon.c:7123` | `kDungeon_StraightStaircase` (`src/dungeon.c:355`, 2; dispatch `:7134`) |
| 0x11-0x13 | `src/dungeon.c:419-421` | `Module07_11_StraightInterroomStairs` | `src/dungeon.c:7472` | `kDungeon_StraightStairs` (`src/dungeon.c:363`, 19; dispatch `:7484`) |
| 0x14 | `src/dungeon.c:422` | `Module07_14_RecoverFromFall` | `src/dungeon.c:7591` | - |
| 0x15 | `src/dungeon.c:423` | `Module07_15_WarpPad` | `src/dungeon.c:7615` | `kDungeon_Teleport` (`src/dungeon.c:384`, 15; dispatch `:7620`) |
| 0x16 | `src/dungeon.c:424` | `Module07_16_UpdatePegs` | `src/dungeon.c:7660` | - |
| 0x17 | `src/dungeon.c:425` | `Module07_17_PressurePlate` | `src/dungeon.c:7676` | - |
| 0x18 | `src/dungeon.c:426` | `Module07_18_RescuedMaiden` | `src/dungeon.c:7684` | - |
| 0x19 | `src/dungeon.c:427` | `Module07_19_MirrorFade` | `src/dungeon.c:7734` | - |
| 0x1A | `src/dungeon.c:428` | `Module07_1A_RoomDraw_OpenTriforceDoor_bounce` | `src/dungeon.c:7747` | - |

Rooms are loaded by `Dungeon_LoadRoom` (`src/dungeon.c:2544`) from submodules 0x02 (`Module07_02_01_LoadNextRoom`, `:6688-6689`), 0x07/0x0E/0x15 via `Dungeon_InitializeRoomFromSpecial` (`:6945-6947`; table entries `:302`, `:333`, `:387`) and 0x11 (`Module07_11_02_LoadAndPrepRoom`, `:7506-7508`).

### 9.2 Overworld load: `Module08_OverworldLoad` (`src/overworld.c:415`)

`kModule_PreOverworld[submodule_index]` (`src/overworld.c:416`; table `:241`): 0 `PreOverworld_LoadProperties` (`:242`), 1 `PreOverworld_LoadOverlays` (`:243`), 2 `Module08_02_LoadAndAdvance` (`:244`), which hands over to module 0x10 (`src/overworld.c:2062-2064`).

### 9.3 Overworld: `Module09_Overworld` (`src/overworld.c:704`)

Each frame: `kOverworldSubmodules[submodule_index]` (`src/overworld.c:705`), then sprites, Link's OAM, HUD refill and rain (`:707-726`).

**Submodule 0 is "player control":** `Module09_00_PlayerControl` (`src/overworld.c:750-788`). Unless blocked (`:751`), Start opens the item menu (sub 1, `:752-758`), the map button opens the overworld map (sub 7, `:760-766`), Select opens the save menu (`:767-770`), item switching runs (`:771`); then special-entrance animation, `Link_Main`, camera scroll, and either entrances and screen transitions (module 9, `:781-784`, `OverworldHandleTransitions` `:790`) or the special-area exit check (module 11, `:785-786`).

`kOverworldSubmodules` (`src/overworld.c:191`, 48 entries; entry line = 192 + index):

| Sub | Function | Sub | Function |
|---|---|---|---|
| 0x00 | `Module09_00_PlayerControl` | 0x18 | `Overworld_Func18` |
| 0x01 | `Module09_LoadAuxGFX` | 0x19 | `Overworld_Func19` |
| 0x02 | `Overworld_FinishTransGfx` | 0x1A | `Module09_LoadAuxGFX` |
| 0x03 | `Module09_LoadNewMapAndGFX` | 0x1B | `Overworld_FinishTransGfx` |
| 0x04 | `Module09_LoadNewSprites` | 0x1C | `Overworld_Func1C` |
| 0x05 | `Overworld_StartScrollTransition` | 0x1D | `Overworld_Func1D` |
| 0x06 | `Overworld_RunScrollTransition` | 0x1E | `Overworld_Func1E` |
| 0x07 | `Overworld_EaseOffScrollTransition` | 0x1F | `Overworld_Func1F` |
| 0x08 | `Overworld_FinalizeEntryOntoScreen` | 0x20 | `Overworld_LoadOverlays2` |
| 0x09 | `Module09_09_OpenBigDoorFromExiting` | 0x21 | `Overworld_LoadAmbientOverlayFalse` |
| 0x0A | `Module09_0A_WalkFromExiting_FacingDown` | 0x22 | `Overworld_Func22` |
| 0x0B | `Module09_0B_WalkFromExiting_FacingUp` | 0x23 | `Module09_MirrorWarp` |
| 0x0C | `Module09_0C_OpenBigDoor` | 0x24 | `Overworld_StartMosaicTransition` |
| 0x0D | `Overworld_StartMosaicTransition` | 0x25 | `Overworld_LoadOverlays` |
| 0x0E | `PreOverworld_LoadOverlays` | 0x26 | `Module09_LoadAuxGFX` |
| 0x0F | `Module09_LoadAuxGFX` | 0x27 | `Overworld_FinishTransGfx` |
| 0x10 | `Overworld_FinishTransGfx` | 0x28 | `Overworld_LoadAndBuildScreen` |
| 0x11 | `Module09_LoadNewMapAndGFX` | 0x29 | `Module09_FadeBackInFromMosaic` |
| 0x12 | `Module09_LoadNewSprites` | 0x2A | `Module09_2A_RecoverFromDrowning` |
| 0x13 | `Overworld_StartScrollTransition` | 0x2B | `Overworld_Func2B` |
| 0x14 | `Overworld_RunScrollTransition` | 0x2C | `Module09_MirrorWarp` |
| 0x15 | `Overworld_EaseOffScrollTransition` | 0x2D | `Overworld_WeathervaneExplosion` |
| 0x16 | `Module09_FadeBackInFromMosaic` | 0x2E | `Module09_2E_Whirlpool` |
| 0x17 | `Overworld_StartMosaicTransition` | 0x2F | `Overworld_Func2F` |

Ordinary screen-edge scrolling changes `overworld_screen_index` inside `OverworldHandleTransitions` (`src/overworld.c:824`) and then runs the scroll-transition submodules; it does not call `Overworld_LoadNewScreenProperties` (`src/overworld.c:1813`), which is only called from `LoadOverworldFromDungeon` (`:1810`) and `Overworld_LoadBirdTravelPos` (`:2006`).

## 10. Other modules

| Module | Dispatch | Source |
|---|---|---|
| 0x05 `Module05_LoadFile` | No submodules. Loads graphics and Link, then: indoors or early game → `LoadDungeonRoomRebuildHUD` (→ `Module_PreDungeon`); Dark World outdoors → module 0x08; otherwise shows the start-location choice and sets module 0x1B. | `src/misc.c:542-592`, `:194-201` |
| 0x0F `Module0F_SpotlightClose` | Sub 0 `Dungeon_PrepExitWithSpotlight` (`src/overworld.c:601`), else `Spotlight_ConfigureTableAndControl` (`:623`). | `src/overworld.c:579-582` |
| 0x10 `Module10_SpotlightOpen` | Sub 0 `Module10_00_OpenIris` (`src/overworld.c:682`), else `Spotlight_ConfigureTableAndControl`. | `src/overworld.c:675-678` |
| 0x11 `Module11_DungeonFallingEntrance` | Switch on `subsubmodule_index` 0-5: music/init, palette filter, `Module11_02_LoadEntrance` (`src/dungeon.c:7829`), sprite graphics, brighten, land (→ module 0x07 at `:7819`). | `src/dungeon.c:7795-7826` |
| 0x13 `Module13_BossVictory_Pendant` | `kModule_BossVictory[submodule_index]` (`src/misc.c:128`, entries `:129-134`): `BossVictory_Heal`, `Dungeon_StartVictorySpin`, `Dungeon_RunVictorySpin`, `Dungeon_CloseVictorySpin`, `Dungeon_PrepExitWithSpotlight`, `Spotlight_ConfigureTableAndControl`. | `src/misc.c:595` |
| 0x15 `Module15_MirrorWarpFromAga` | `kModule_KillAgahnim[submodule_index]` (`src/misc.c:136`, 13 entries `:137-149`). | `src/misc.c:651` |
| 0x16 `Module16_BossVictory_Crystal` | Switch 0-4: heal, start spin, run spin, close spin, `Module16_04_FadeAndEnd` (`src/misc.c:670`; returns to `saved_module_for_menu`, `:682`). | `src/misc.c:659-665` |
| 0x17 `Module17_SaveAndQuit` | Switch: sub 0 → 1; sub 1 fades, then `Death_Func15(false)` (`src/messaging.c:777`). | `src/misc.c:869-879` |
| 0x18 `Module18_GanonEmerges` | Switch on `overworld_map_state` 0-8 (states named in comments). | `src/ending.c:278-338` |
| 0x19 `Module19_TriforceRoom` | Switch on `subsubmodule_index` 0-14; ends by setting module 0x1A. | `src/ending.c:344-475`, `:466` |
| 0x1A `Module1A_Credits` | `kEndSequence_Funcs[submodule_index]` (`src/ending.c:78`, 39 entries `:79-117`): 0x00-0x1F alternate "load next scene" and "scroll scene" (dungeon scenes at 0x02-0x03 and 0x14-0x17, overworld otherwise); 0x20 `EndSequence_32`, 0x21 `Credits_BrightenTriangles`, 0x22 `Credits_FadeColorAndBeginAnimating`, 0x23 `Credits_StopCreditsScroll`, 0x24 `Credits_FadeAndDisperseTriangles`, 0x25 `Credits_FadeInTheEnd`, 0x26 `Credits_HangForever`. Overworld scene loading uses `kEndSequence0_Funcs[subsubmodule_index]` (`src/ending.c:68`, entries `:69-71`; dispatch `:1288`). | `src/ending.c:1284` |
| 0x1B `Module1B_SpawnSelect` | Runs `RenderText` until the choice closes, then maps `choice_in_multiselect_box` through `kLocationMenuStartPos` (`src/messaging.c:225`) into `which_starting_point` and loads. | `src/messaging.c:382-394` |

## 11. Other routing tables in the code

| Table | Location | Size | Index | Dispatch |
|---|---|---|---|---|
| `kPlayerHandlers` | `src/player.c:42` | 31 | `link_player_handler_state` | `src/player.c:183` (in `Link_ControlHandler`, `:148`) |
| `kNmiSubroutines` | `src/nmi.c:15` | 25 | `nmi_subroutine_index` (reset to 0 before the call) | `src/nmi.c:270-272` (in `NMI_DoUpdates`, `:172`) |
| `kDungeon_Effect_Handler` | `src/dungeon.c:190` | 28 slots, 8 filled | `dung_hdr_collision_2` | `src/dungeon.c:8648` (`Dungeon_HandleLayerEffect`, `:8647`) |
| `kDungTagroutines` | `src/dungeon.c:201` | to `:266` | `dung_hdr_tag[0]`, `dung_hdr_tag[1]` | `src/dungeon.c:4292`, `:4294` |
| `kOverworld_EntranceSequence` | `src/overworld.c:73` | 5 | `trigger_special_entrance - 1` | `src/overworld.c:3649` (`Overworld_AnimateEntrance`, `:3644`) |
| `kSprite_ExecuteSingle` | `src/sprite.c:462` | 12 | `sprite_state[k]` (`g_ram+0xDD0`, `src/variables.h:724`): 0 inactive, 1 fall, 2 poof, 3 drown, 4 explode, 5 fall, 6 die, 7 burn, 8 initialize, 9 active, 10 carried, 11 stunned (`src/sprite.c:463-474`) | `src/sprite.c:1216` |
| `kSpriteActiveRoutines` | `src/sprite_main.c:465` | 243 | `sprite_type` (`src/variables.h:729`) | `src/sprite_main.c:8259` |
| `kSpritePrep_Main` | `src/sprite_main.c:713` | 243 | `sprite_type` | `src/sprite_main.c:7239` |
| `kAncilla_Funcs` | `src/ancilla.c:252` | 67 | `ancilla_type - 1` (`src/variables.h:685`) | `src/ancilla.c:677` |
| `kOverlordFuncs` | `src/overlord.c:8` | 26 | `overlord_type - 1` | `src/overlord.c:100` |
| `kGarnish_Funcs` | `src/sprite.c:357` | 22 | `garnish_type - 1` | `src/sprite.c:3294` |

`kPlayerHandlers` entries (`src/player.c:43-73`, entry line = 43 + index; enum names from `src/player.h:8-33` where they exist):

| State | Function | Enum |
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
| 11 | `LinkHop_HoppingSouthOW` | - |
| 12 | `LinkState_HoppingHorizontallyOW` | `kPlayerState_FallOfLeftRightLedge` |
| 13 | `LinkState_HoppingDiagonallyUpOW` | - |
| 14 | `LinkState_HoppingDiagonallyDownOW` | `kPlayerState_JumpOffLedgeDiag` |
| 15, 16 | `LinkState_0F` | - |
| 17 | `LinkState_Dashing` | `kPlayerState_StartDash` |
| 18 | `LinkState_ExitingDash` | `kPlayerState_StopDash` |
| 19 | `LinkState_Hookshotting` | `kPlayerState_Hookshot` |
| 20 | `LinkState_CrossingWorlds` | `kPlayerState_Mirror` |
| 21 | `PlayerHandler_15_HoldItem` | `kPlayerState_HoldUpItem` |
| 22 | `LinkState_Sleeping` | `kPlayerState_AsleepInBed` |
| 23 | `PlayerHandler_17_Bunny` | `kPlayerState_PermaBunny` |
| 24 | `LinkState_HoldingBigRock` | - |
| 25 | `LinkState_ReceivingEther` | `kPlayerState_ReceivingEther` |
| 26 | `LinkState_ReceivingBombos` | `kPlayerState_ReceivingBombos` |
| 27 | `LinkState_ReadingDesertTablet` | `kPlayerState_OpeningDesertPalace` |
| 28 | `LinkState_TemporaryBunny` | `kPlayerState_TempBunny` |
| 29 | `LinkState_TreePull` | `kPlayerState_PullForRupees` |
| 30 | `LinkState_SpinAttack` | `kPlayerState_SpinAttackMotion` |

## 12. Notes for the mod

- Read mode state after `ZeldaRunFrame` returns and compare with the previous frame; do not write any of these variables (`docs/CODEBASE_MAP.md`, section 10).
- Interpret module-specific bytes only in their owning module: `attract_state`/`attract_sequence` share bytes with `link_x_coord` (`src/variables.h:20`, `:1248-1249`); `selectfile_R16` shares 0xC8 with three other names (`src/select_file.c:10`; `src/variables.h:131`, `:1413`, `:1427`); `overworld_map_state` means different things in different menus (section 3).
- While `main_module_index == 0x0E`, use `saved_module_for_menu` for the underlying world mode (`src/zelda_rtl.c:144-146`).
- A screen is "interactive" in these known states: file select sub 5 (`FileSelect_Main`), copy sub 3-5, erase sub 3-4, naming sub 3, item menu `overworld_map_state == 4` (or 10 for bottles), dungeon map `overworld_map_state == 3`, overworld map `overworld_map_state == 5`, flute menu `overworld_map_state == 5`, game over sub 9, dungeon or overworld sub 0 (inferred from the function names and input handling cited above).

## Open questions

- Whether main module 0x0A is ever entered; grep found no literal assignment of 10 to `main_module_index`, but an indirect path (for example a value copied from a table or from `saved_module_for_menu`) was not ruled out.
- Exact meaning of some unnamed submodules (`Overworld_Func18`-`Overworld_Func2F`, `Death_Func4`, `Death_Func6`, the 0x15 `KillAghanim_*` steps); only their table positions were confirmed.
- Whether `kDungeonSubmodules` slots 0x1B-0x1E (NULL) can be reached; no code was found that sets those values, but this was not exhaustively checked.
- The "interactive state" list in section 12 is inferred and not tested in the running game.
