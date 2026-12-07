# UI screens: state machines and cursors

Verified against upstream snesrev/zelda3 commit `45a149d8` on 2026-12-07.

This document covers every menu-like screen a player must operate: title and intro, file select, copy, erase, the naming keyboard, the pause/item menu, maps, the flute menu, the save menu, game over and spawn select. For each it gives the module/submodule, the cursor variable, how input moves the cursor, and what the mod should read. Dialogue boxes and choice prompts are in `docs/TEXT_SYSTEM.md`. Mode numbers are in `docs/GAME_MODES.md`.

Labels drawn on the file-select screens are baked into background tilemaps (`nmi_load_bg_from_vram` values 5–8 select `kBgTilemap_1..4`, `src/nmi.c`), not stored as text, so the mod supplies its own short labels for them.

Joypad bits used below (`src/zelda_rtl.h`, see `docs/INPUT.md`): `filtered_joypad_H` (`$F4`, newly pressed) bits B `0x80`, Y `0x40`, Select `0x20`, Start `0x10`, Up `0x08`, Down `0x04`, Left `0x02`, Right `0x01`; `filtered_joypad_L` (`$F6`) A `0x80`, X `0x40`. `joypad1H_last` / `joypad1L_last` (`$F0`/`$F2`) are the held buttons, same bits.

## Title and intro: module 0

`Module00_Intro()` (`src/ending.c:506`) dispatches on `submodule_index`: 0 `Intro_Init`, 1 `Intro_Init_Continue`, 2/10 triforce init, 3/4/9/11 triforce animation, 5 `IntroZeldaFadein`, 6 `Intro_SwordComingDown`, 7 `Intro_FadeInBg`, 8 `Intro_WaitPlayer` (`:636`).

- At submodule ≥ 8 (≥ 4 with the `SkipIntroOnKeypress` feature), A/B/X/Y/Start calls `FadeMusicAndResetSRAMMirror()` (`src/ending.c:649`), which sets module 1 (file select).
- If nobody presses anything, `Intro_WaitPlayer` counts `subsubmodule_index` down and switches to module 20 (attract demo).

**Mod:** on entering submodule 8, say the title and "press Start".

## Attract demo: module 20 (`0x14`)

`Module14_Attract()` (`src/attract.c:372`). The story text uses the normal message path with messages `0x112`–`0x115` (`src/attract.c:424`, `:535`, `:571`, `:609`) and auto-advances. B or Start → `Attract_SkipToFileSelect()` (`:940`) → file select.

**Mod:** the dialogue hook speaks these pages; they are queued, not interrupting, because they advance on their own.

## File select: module 1

`Module01_FileSelect()` (`src/select_file.c:194`); submodule 5 is `FileSelect_Main()` (`:309`).

| Item | Detail |
|---|---|
| Cursor | `selectfile_R16` = `g_ram[0xC8]` (`#define` at `src/select_file.c:10`, not in `variables.h`). 0–2 = save slots 1–3, 3 = Copy, 4 = Erase. |
| Movement | Vertical list. Up/Down (and Select) move it and wrap 4↔0 (`:329-339`). |
| Confirm | A/B/X/Y/Start (`:340-362`). Empty slot → module 4 (naming). Used slot → `CopySaveToWRAM()` (load game). Copy/Erase → module 2/3, but only if some slot is used; otherwise error sound `0x3C`. |
| Slot used? | `WORD(sram + k*0x500 + 0x3E5) == 0x55AA` (`:318`). `selectfile_arr1[k]` (`$BF`, `uint16[3]`, `src/variables.h:1273`) mirrors it but is only ever set, so read sram. |
| Slot details | Name: 6 `uint16` codes at `sram + k*0x500 + kSrmOffs_Name` (`0x3D9`). Hearts: `sram[kSrmOffs_Health] >> 3` (`0x36C`, units of 1/8 heart). Deaths: `WORD(sram[kSrmOffs_DiedCounter])` (`0x405`), `0xFFFF` = not shown (`SelectFile_Func6_DrawOams2`, `:63`). Offsets in `src/load_gfx.h:4-12`. |

**Mod:** speak when the screen appears and whenever `selectfile_R16` changes: "Slot 1, <name>, <n> hearts" or "Slot 2, empty", "Copy player", "Erase player". Speak names through `Text_FilterPlayerNameCharacters` (see `docs/TEXT_SYSTEM.md` §4).

## Copy player: module 2

`Module02_CopyFile()` (`src/select_file.c:365`).

| Submodule | Function | Cursor `selectfile_R16` |
|---|---|---|
| 3 | `CopyFile_ChooseSelection` → `CopyFile_SelectionAndBlinker` (`:415`) | source: used slots 0–2 (skips empty ones), 3 = cancel. Up/Down, wraps. |
| 4 | `CopyFile_ChooseTarget` → `CopyFile_TargetSelectionAndBlink` (`:501`) | 0–1 = the two other slots, `selectfile_arr2[i] / 2` gives the slot (`$CA`); 2 = cancel. The source is `selectfile_R20 / 2`. |
| 5 | `CopyFile_ConfirmSelection` → `CopyFile_HandleConfirmation` (`:588`) | 0 = copy, 1 = quit |

Every exit goes through `ReturnToFileSelect()` (`:494`).

## Erase player: module 3

`Module03_KILLFile()` (`src/select_file.c:614`).

| Submodule | Function | Cursor `selectfile_R16` |
|---|---|---|
| 3 | `KILLFile_HandleSelection` → `KILLFile_ChooseTarget` (`:646`) | used slots 0–2, 3 = cancel |
| 4 | `KILLFile_HandleConfirmation` → `SelectFile_Func16` (`:115`) | 0 = erase, 1 = quit. Target slot is `subsubmodule_index`. |

## Naming keyboard: module 4

`Module04_NameFile()` (`src/select_file.c:728`); submodule 0 `NameFile_EraseSave` (`:737`) clears the slot and sets the name to six blanks (`0xA9`); submodule 3 `NameFile_DoTheNaming()` (`:755`) runs the screen.

**Grid:** `kNamePlayer_Tab3[128]` (inside `NameFile_DoTheNaming`, `:766`; moved to file scope by the mod, see `docs/UPSTREAM_PATCHES.md`), 4 rows × 32 columns, indexed `selectfile_var3 + selectfile_var5 * 32`. Values are name codes (see `docs/TEXT_SYSTEM.md` §4). Decoded layout:

| Row | Columns 26–31 then 0–3 (upper case) | 6–15 (lower case) | 18–22 (symbols) |
|---|---|---|---|
| 0 | `A`–`F`, `G`–`J` | `a`–`j` | `0`–`4` |
| 1 | `K`–`P`, `Q`–`T` | `k`–`t` | `5`–`9` |
| 2 | `U`–`Z`, `-` `.` `,` | `u`–`z`, `-` `.` `,` | `!` `?` `(` `)` |
| 3 | col 31 ←, col 0 →, cols 2–3 END | col 11 ←, col 12 →, cols 14–15 END | col 18 ←, col 19 →, cols 21–22 END |

All other cells are `0x59` (blank). Pressing A on a blank cell **enters a space**.

Special codes: `0x5A` = move name cursor left, `0x44` = move name cursor right, `0x6F` = END. Code `0x5F` appears at row 0 col 2 (capital I) and row 1 col 7 (lowercase l): one glyph serves both, so the grid position, not the code, tells which letter the player meant.

| Variable | Address | Meaning |
|---|---|---|
| `selectfile_var3` | `$B10` | grid column 0–31; Left/Right, wraps (`NameFile_CheckForScrollInputX`, `:876`) |
| `selectfile_var5` | `$B15` | grid row 0–3; Up/Down, **no wrap** (`NameFile_CheckForScrollInputY`, `:891`) |
| `selectfile_var4` | `$B12` | name position 0–5, wraps |
| `selectfile_var9`, `selectfile_var11` | `$B13`, `$B14` | scroll animation; input is ignored while either is non-zero (`:817`) |
| `attract_legend_ctr` | `$200` | `slot * 0x500`, the sram offset of the slot being named |

Variables are in `src/variables.h:1273-1286`. Column and row change at input time; the strip animates afterwards. Held directions auto-repeat.

**Actions** (`:819-855`): A/B/X/Y on a letter writes `chr = (t & 0xF0) * 2 + (t & 0xF)` to `sram[attract_legend_ctr + 0x3D9 + var4*2]` and advances `var4`; on ←/→ moves `var4`; on END (or Start anywhere) finishes. Finishing with an all-blank name plays error sound `0x3C` and stays on the screen. Otherwise the slot is initialised, saved, and the game returns to file select.

**Mod:** speak on entry (short instructions); on every column/row change speak the focused key ("capital A", "lowercase l", "space", "cursor left", "cursor right", "end"); after a letter is written speak it plus the name so far; after ←/→ speak the position; speak a warning when finishing with a blank name.

## Pause / item menu: module 14, submodule 1

Start in normal play opens it (`Module09_00_PlayerControl`, `src/overworld.c`; `Module07_00_PlayerControl`, `src/dungeon.c`). `Hud_Module_Run()` (`src/hud.c:465`) dispatches on `overworld_map_state` (`$200`, `src/variables.h:188`): 4 = `Hud_NormalMenu` (`:612`), 6 = `Hud_CloseMenu` (`:704`), 10 = `Hud_BottleMenu` (`:759`).

- Cursor: `hud_cur_item` (`$202`, `src/variables.h:189`), item slots 1–20; `(&link_item_bow)[item - 1]` is the owned level (`Hud_DoWeHaveThisItem`).
- The selected item's **name is drawn as text**: `Hud_DrawSelectedYButtonItem()` (`src/hud.c:1144`) copies 16 tiles from `kHudItemText` (`:1172`, 20 × 16) or a variant (bottle contents, mushroom/powder, flute/shovel, mirror, bow). Low byte `0x50 + n` is letter `A + n`; `0x24F5` is a space.
- Ability box: `Hud_DrawAbilityBox()` (`:1015`); pendants/crystals: `Hud_DrawProgressIcons()` (`:1059`).

**Mod (next milestone, pending review):** speak the item name on cursor change, plus counts where relevant.

## Maps and flute

| Screen | Entry | Cursor / state |
|---|---|---|
| Overworld map | module 14, submodule 7, `Messaging_OverworldMap` (`src/messaging.c:1054`) | zoom in `overworld_map_flags` (`$636`) |
| Dungeon map | submodule 3, `Module0E_03_DungeonMap` (`:1521`) | floor `dungmap_cur_floor` (`$20E`), `DungeonMap_HandleFloorSelect` (`:1854`) |
| Flute travel | submodule 10, `Module0E_0A_FluteMenu` (`:917`), `FluteMenu_HandleSelection` (`:956`) | `birdtravel_var1[0]`, 0–7 |

## Save menu (Select), game over, spawn select

These are text-based; see `docs/TEXT_SYSTEM.md` §8. Summary:

- **Select:** message `0x186` with a choice; `Module0E_0B_SaveMenu` (`src/messaging.c:356`) acts on `choice_in_multiselect_box` (0 continue, 1 save and quit).
- **Game over:** module 18, `kModule_Death` (`src/messaging.c:207`). Submodule 8 draws message 3 (one line per option); submodule 9 `GameOver_SaveAndOrContinue` (`:747`) moves `subsubmodule_index` 0–2 with Up/Down/Select (vertical, wraps). The mod speaks line `subsubmodule_index` of message 3.
- **Spawn select:** module 27, `Module1B_SpawnSelect` (`:382`), messages `0x184`/`0x185`.

## Open questions

- Exact entry submodule for each file-select screen where speech should start (after fade-in); the mod currently speaks when the interactive submodule is first seen.
- Bottle menu (`Hud_BottleMenu`) cursor variable: not yet traced.
- Overworld map has no list cursor; what to speak there is a design question for the navigation milestone.
