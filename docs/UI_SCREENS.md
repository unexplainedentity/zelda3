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
| Slot used? | `WORD(sram + k*0x500 + 0x3E5) == 0x55AA` (`:318`). `selectfile_arr1[k]` (`$BF`, `uint16[3]`, `src/variables.h:1273`) mirrors it: cleared on entry (`:232`), set for each used slot (`:319`) and cleared by an erase (`SelectFile_Func16`, `:133`). The mod reads sram for the slot itself, and `selectfile_arr1` for which slots the copy and erase cursors stop on, as those screens do. |
| Slot details | Name: 6 `uint16` codes at `sram + k*0x500 + kSrmOffs_Name` (`0x3D9`). Hearts: `sram[kSrmOffs_Health] >> 3` (`0x36C`, units of 1/8 heart). Games played, once the game is finished ("The ending", below): `WORD(sram[kSrmOffs_DiedCounter])` (`0x405`), `0xFFFF` = not shown (`SelectFile_Func6_DrawOams2`, `:63`). Offsets in `src/load_gfx.h:4-12`. |

**Mod:** speak when the screen appears and whenever `selectfile_R16` changes: "Slot 1, <name>, <n> hearts" or "Slot 2, empty", "Copy player", "Erase player", each with its place, "1 of 5" (`docs/SPEECH_RULES.md`, "Choices"). The copy and erase lists count the slots their cursor stops on, plus Cancel. Speak names through `Text_FilterPlayerNameCharacters` (see `docs/TEXT_SYSTEM.md` §4).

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

Start in normal play opens it (`Module09_00_PlayerControl`, `src/overworld.c`; `Module07_00_PlayerControl`, `src/dungeon.c`). `Hud_Module_Run()` (`src/hud.c:465`) dispatches on `overworld_map_state` (`$200`, `src/variables.h:188`; the same byte as `attract_legend_ctr`, used only by other modules).

| State | Function | What happens |
|---|---|---|
| 0 | `Hud_ClearTileMap` (`:486`) | Clears the menu layer, plays the open sound |
| 1 | `Hud_Init` (`:503`) | `Hud_SearchForEquippedItem` (`:902`) moves `hud_cur_item` to an owned item; draws every box; fixes `link_item_bottle_index` |
| 2 | `Hud_BringMenuDown` (`:533`) | Slides the menu down, 8 pixels a frame |
| 3 | `Hud_ChooseNextMode` (`:539`) | With items, goes straight to 4, or to 10 when the cursor is on the bottle. **With no items it stays here** until a new press in `filtered_joypad_H` (B, Y, Select, Start or a direction; not A, X, L or R), then 5. Select doesn't open the save menu here. |
| 4 | `Hud_NormalMenu` (`:612`) | Takes input (below). Lands on the bottle → 7. |
| 5 | `Hud_UpdateHud` (`:671`) | Equips the chosen item (`current_item_y`) |
| 6 | `Hud_CloseMenu` (`:704`) | Slides the menu up, then returns to `saved_module_for_menu` |
| 7–9 | `Hud_GotoBottleMenu`, `Hud_InitBottleMenu`, `Hud_ExpandBottleMenu` (`:723`–`:742`) | Opens the bottle box, 38 frames; input is ignored |
| 10 | `Hud_BottleMenu` (`:759`) | Takes input in the bottle box (below) |
| 11–12 | `Hud_EraseBottleMenu`, `Hud_RestoreNormalMenu` (`:883`, `:894`) | Closes the bottle box, then back to 4 |

**Normal menu (state 4).** The grid is 4 rows of 5 (`kHudItemInVramPtr_Old`, `src/hud.c:39`; `kNewStyleInventory = 0`).

- Cursor: `hud_cur_item` (`$202`, `src/variables.h:189`), item slots 1–20; `(&link_item_bow)[item - 1]` is the owned level (`Hud_DoWeHaveThisItem`, `:554`). Slot 16 is the bottle; its level is `link_item_bottle_index`.
- Left/Right: previous/next owned slot, wrapping 20↔1 (`Hud_EquipPrevItem`, `Hud_EquipNextItem`, `:570`, `:576`). Up/Down: 5 slots back/forward, repeated until an owned slot (`Hud_EquipItemAbove`, `Hud_EquipItemBelow`, `:582`, `:589`); as 20 is a multiple of 5, they never leave the column, and with nothing else owned in it the cursor stays. Moves use `filtered_joypad_H` (new presses only), so a held direction does not repeat, and `hud_tmp1` ignores further presses until the D-pad, B, Y, Select and Start are all released (`:614-615`, `:655`).
- Start closes (state 5). Select closes and opens the save menu, once the story has started (`sram_progress_indicator`, `:624-629`).
- With `[Features] ItemSwitchLR = 1` only: holding X, L or R moves that button's cursor instead (`GetCurrentItemButtonIndex`, `:597`; `hud_cur_item_x/l/r`, `src/features.h:56-58`), and holding Y with a direction moves the item within the grid (`Hud_ReorderItem`, `:1538`; order in `hud_inventory_order`, `$225`). The reorder runs while Y is held and X is not, so Y with L or R still moves the **Y** item; it swaps places with whatever is there (even an empty slot), wraps modulo 20, and the cursor stays on the item. Position: `Hud_GetItemPosition` (`:270`). An empty X, L or R stops at item 0, drawn "NOT ASSIGNED". Upstream bug, patched by the mod on 2026-12-10: upstream's Up from an unassigned button steps back a row at a time, so it stays in column 1 and never stops on 0 (`Hud_EquipItemAbove`, `:582`). With nothing owned in column 1 the loop never ends and the game hangs. Down had the same bug and hung with only the boomerang and the Lamp (upstream issue #106, "Crash in inventory with new secondary item feature", fixed by upstream commit `2e23116`, which makes Down from 0 step once); Up was not changed, and upstream's newest code we have (`45a149d`) still has it. It can happen in normal play once `ItemSwitchLR` is on: move the Lamp out of column 1 with Y and a direction, or have another item without the Lamp. The Lamp (item `0x12`) is in three chests in the room data (Link's House, room `0x104`; the castle's secret cellar, `0x55`; Zelda's cell, `0x80`; a Lamp already owned turns into rupees, item `0x35`, `kReceiveItemAlternates`, `src/player.c:3796`), so having another item without it means passing up the first two and opening the boomerang chest (item `0x0C`, room `0x71`) before Zelda's cell (route order from general knowledge, not checked in play). **The mod's patch** (`// ACCESS:`, `docs/UPSTREAM_PATCHES.md`) makes Up from 0 step one slot at a time, as Down does: it goes to the owned item nearest the end of the grid, in the grid's current order, and always ends, since the menu takes input only when something is owned. Up from an owned item is unchanged. Checked with a harness that copies the upstream functions (`tools/game_tests/itemswitch_up.c`; no game code): without the patch it reproduces #106 and the Up hang; with it, Up from 0 ends on that item for every one of the 1,048,575 sets of owned slots, in grid order and with the first owned item moved one place either way, and Up from an owned item gives the same result as before. In the game on 2026-12-10, with a test save owning only the boomerang (nothing in column 1), X held with Up went to the boomerang and the game kept running; L with Down and R with Up did the same (`docs/TESTING.md`, test status). Without `ItemSwitchLR` there is no unassigned button, so the patch changes nothing; with it, Up and Down from an unassigned button never return to "NOT ASSIGNED", as before. Seen on 2026-12-10 with chapter 12 loaded, before the patch: from an empty X, Up went to the bottle, the Lamp, the Fire Rod and the bow in turn, never back to "NOT ASSIGNED", and Down from the bow went to the Fire Rod.

**Bottle menu (state 10).** Up/Down move `link_item_bottle_index` (`$7EF34F`, 1–4) to the previous/next owned bottle, wrapping. Left/Right change `hud_cur_item` straight away and start closing the box (11). Start closes the menu. Contents: `link_bottle_info[0..3]` (`docs/RAM_MAP.md` section 7). With `ItemSwitchLR`, holding X, L or R here edits nothing: `Hud_BottleMenu` (`:759`) always works on the Y bottle. But the selected-item box follows the held button (`Hud_DrawSelectedYButtonItem` reads `GetCurrentItemButtonIndex`, `:1206`), so it shows that button's item in that button's colour while Up and Down still change the Y bottle. Seen on 2026-12-10: with X held the box turned blue and read "NOT ASSIGNED"; Down then moved the ring to bottle 4 while the box still read "NOT ASSIGNED"; releasing X showed the bottle's "MAGIC MEDICINE" in green.

**What the menu shows** (all redrawn from save RAM each time, so the mod reads the same variables):

- **Selected item box.** The name is drawn as text by `Hud_DrawSelectedYButtonItem()` (`src/hud.c:1144`): 16 tiles from `kHudItemText` (`:1172`, 20 × 16) or a variant for bottle contents (`kHudBottlesItemText`, `:1145`), mushroom/powder, flute/shovel, mirror and bow. Tile `0x150 + n` (`w & 0x3FF`, the `L()` macro at `:1196`) is letter `A + n`; tiles `0xF5` and `0x7F` are blank; tile `0x16A` is a raised dot, used only between "CURE" and "ALL" ("CURE·ALL"; seen 2026-12-10). (Reading only the low byte, as an early helper did, turns the "DUNGEON ITEM" glyphs, tiles `0x069` and up, into letters.) Bow, boomerang and bug-catching net use their own glyph tiles (the net's are tiles `0x00`-`0x09`, drawn with a dash: "BUG-CATCHING"). Names, with "/" between the two rows: slot 1 "BOW" (levels 1 and 3, same picture), "BOW & ARROWS" (2), "BOW & / SILVER ARROWS" (4); 2 "BOOMERANG"; 3 "HOOKSHOT"; 4 "BOMB"; 5 "MUSHROOM" (1), "MAGIC / POWDER" (2); 6 "FIREROD"; 7 "ICEROD"; 8 "BOMBOS"; 9 "ETHER"; 10 "QUAKE"; 11 "LAMP"; 12 "MAGIC / HAMMER"; 13 "SHOVEL" (1), "FLUTE" (2 and 3, same picture); 14 "BUG-CATCHING / NET"; 15 "BOOK OF / MUDORA"; 16 the bottle's contents; 17 "CANE OF / SOMARIA"; 18 "CANE OF / BYRNA"; 19 "MAGIC / CAPE"; 20 "MAGIC / MIRROR" (2; level 1 draws no text and the map picture, but no item gives it). Bottle contents 1–8: "MUSHROOM", "BOTTLE" (empty), "LIFE / MEDICINE", "MAGIC / MEDICINE", "CURE·ALL / MEDICINE", "FAERIE", "BEE", "GOOD BEE" (`kHudBottlesItemText`; bee and good bee share a picture). These tables are the original game's: `tools/check_rom_tables.py` finds each one byte for byte in the US ROM (`docs/TESTING.md`, "ROM table check"), and the original code picks entries the same way (`DrawEquippedYItem` in the US disassembly: bottle name at `$0D:EBB0`, bow name at `$0D:EC92`; the bow level follows the arrows at `$0D:FAFF`; sources in "Sources", below). The boomerang text is the same for both boomerangs; only the icon's colour differs. With `ItemSwitchLR`, an empty X/L/R shows its own "not assigned" text.
- **Progress box** (`Hud_DrawProgressIcons`, `:1059`): pendants while `sram_progress_indicator < 3`, then crystals. Pendant bits 4, 2, 1 are the Eastern Palace, Desert Palace and Tower of Hera prizes (`kDungeonCrystalPendantBit`, `src/zelda_rtl.c:47`).
- **Ability box** (`Hud_DrawAbilityBox`, `:1015`): words for bits of `link_ability_flags`, tested in the order `0x80` lift, `0x40` read, `0x20` talk, `0x08` pull, `0x04` run, `0x02` swim (`0x10` is skipped by the loop). With gloves, the lift word is drawn whatever bit `0x80` says (`kHudGlovesText`, `:1026`, `:1056`). Below them, on row 27, left to right: boots, gloves, flippers, Moon Pearl (`:1051-1054`; the code draws the gloves first). The digit after LIFT is tile `0x127` "1" (no gloves, bit `0x80` set), `0x128` "2" (Power Glove) or `0x129` "3" (Titan's Mitt); bits `0x10` and `0x01` are never shown.
- **Equipment box** (`Hud_DrawEquipmentBox`, `:1242`): sword (`0xFF` drawn as none), shield and mail icons. Below them, inside a dungeon (`cur_palace_index_x2 != 0xFF`), the label "DUNGEON ITEM" and that dungeon's map (left), compass (middle) and big key (right); outside, the heart-piece count (`link_heart_pieces`, 0–3). The big key has two pictures: the key alone, or, once Link also owns the treasure from that dungeon's big chest, a pale yellow key in front of a red, rounded shape with a pale rim, open at the top left (palette 5, tiles `0x14B`–`0x14E`; `kHudItemPalaceItem[CheckPalaceItemPosession()]`, `:250`, `:1285`). Enlarged beside the opened big chest on 2026-12-10, it does not look like the chest, which is a rectangle with a gold rim. The disassemblies name it: "Big key and chest" (the icon table at `$0D:F8B9` in the US and `$0D:F8D9` in the Japanese 1.0 disassembly), and the routine that draws it is commented "Draw the big key (or big key with chest if we've gotten the treasure) icon" (MathOnNapkins). So the red shape is meant as a chest, drawn small; no source describes the picture further. It means the dungeon's big-chest treasure is in hand; the mod says "big key, big chest opened" for it (owner's choice, 2026-12-10; `HaveBigChestItem` in `src/access/screens_items.c` mirrors `CheckPalaceItemPosession`). The US manual says only that the map, compass and big key are shown here. `CheckPalaceItemPosession` checks the big-chest item per dungeon: Eastern Palace the bow, Desert Palace gloves, Swamp Palace hookshot, Palace of Darkness hammer, Misery Mire Cane of Somaria, Skull Woods Fire Rod, Ice Palace any mail above green, Tower of Hera Moon Pearl, Thieves' Town gloves other than the Power Glove (so also no gloves, a quirk), Turtle Rock the Mirror Shield, Ganon's Tower the Red Mail.

**Seen on screen** (screenshots of reference chapters 1 to 12, plus replays stopped in a new game, the Eastern Palace, Ganon's Tower and the Lost Woods, 2026-12-09; images kept local. Each picture was read by two separate checkers as well, without being told what the mod says):

- Layout: the item grid at the top left, the selected-item box at the top right, the progress box below it on the right, the ability box at the bottom left and the equipment box at the bottom right.
- Labels, drawn as text: "ITEM" on the grid's top border, with a green Y button letter at its left; "DO" on the ability box's top border, with a red A button letter at its left; "PENDANTS" or "CRYSTALS" and "EQUIPMENT" as headings inside their boxes. The selected-item box has no label: the item's picture, with its name below.
- Item grid: pictures only, in slot order (slot 1, the bow, at row 1 column 1; slot 20, the mirror, at row 4 column 5); empty slots are blank. The cursor is a flashing ring.
- Selected-item names seen: every name above except the flute's level 3. Replays of all 13 chapters (2026-12-10) never put Life Medicine, Cure-All Medicine, a bee or a mushroom in a bottle, and the bow arrived with 25 arrows. So on 2026-12-10 a local test save (`tools/game_tests/make_items_test_save.py`: bow level 2 with 0 arrows, bottles 3, 5, 7, 1) was loaded: the box read "BOW" with the empty-bow picture (the game itself lowered level 2 to 1), then "LIFE / MEDICINE" (red potion), "CURE·ALL / MEDICINE" (blue potion), "BEE" and "MUSHROOM". The flute's level 3 draws the same name and picture as level 2 in the original's tables ("Flute (inactive)" and "Flute (active)" have the same tile words, `$0D:F721` and `$0D:F729`). "FIREROD" and "ICEROD" have no space; "BOOMERANG" is the same for the blue and the red boomerang.
- Bottle box: replaces the progress and equipment boxes with a tall box listing the bottles top to bottom, bottle 1 first.
- Ability box: "LIFT.1", "LIFT.2" or "LIFT.3" (a small digit), "READ", "TALK" on the first row, "PULL", "RUN", "SWIM" on the second; nothing is visible above "PULL". A missing ability leaves a gap. Below, left to right: boots, gloves, flippers, Moon Pearl.
- Progress box: a pendant or crystal not yet won is drawn grey. Chapter 3 showed the bottom-left pendant blue (bit `0x02`, Desert Palace), the bottom-right green (bit `0x04`, Eastern Palace) and the top one grey (bit `0x01`, Tower of Hera). Chapter 4 showed all three: top red (Tower of Hera). Chapter 10 showed 5 blue crystals, with the top-left (bit `0x01`, Misery Mire) and centre (bit `0x08`, Turtle Rock) grey.
- Equipment box: the sword picture carries its level as a digit, 1 to 4 (blade white, blue, red, gold). Shields: small blue (level 1), round red with a face (2), large gold and white (3, Mirror Shield). Tunics green, blue, red. No sword and no shield are drawn blank (new game). Below a dotted line, outside dungeons, a heart filled by quarters (0 to 3 seen); in a dungeon, "DUNGEON ITEM" with a scroll (map), a compass and the big key, in both of its pictures. The second picture was seen in Ganon's Tower after the Red Mail and in the Eastern Palace right after the bow (2026-12-10). The red shield was also seen right after the wish pond gave it (chapter 4 replay stopped at message `0x90`, 2026-12-10).

**Mod** (`src/access/screens_items.c`, wording in `docs/SPEECH_RULES.md` "Item menu"):

- Waits until the menu takes input: state 4 or 10, or state 3 with no items. Then says "Items." and the item under the cursor, with its row and column; with no items, just "No items."
- Then speaks each change of `hud_cur_item` (or the held button's item), with its row and column, of `link_item_bottle_index` while on the bottle, and of the Y item's grid position after a reorder. With `ItemSwitchLR`, the button followed is the one whose item the selected-item box shows: X, L or R while held, in the normal menu and in the bottle box (states 7 to 12). In the bottle box the bottle changes are still spoken with a button held. A Left or Right there changes the Y item, but the box still shows the held button's item, so that is said again; the new Y item is said on release (owner's choice, 2026-12-10). Nothing is said while it closes (5, 6).
- The describe key reads the item and its row and column, then the equipment box, the ability-box items, the progress box, the dungeon items or heart pieces, and the abilities.
- The mod mirrors `Hud_DoWeHaveThisItem`, `Hud_GetItemPosition`, `GetCurrentItemButtonIndex` and `CheckPalaceItemPosession` instead of calling them. They only read, but some are `static` upstream and so not reachable; copying them keeps upstream unchanged and means the item menu calls no game code.

## Top-of-screen display (HUD)

The display along the top of the screen in play. `Hud_Rebuild` (`src/hud.c:1464`) draws all of it into `hud_tile_indices_buffer`, which NMI copies to the BG3 layer, whenever something on it changes. Left to right:

| Part | Drawn by | What it shows |
|---|---|---|
| Magic meter | `Hud_Update_Magic` (`:1391`), `kUpdateMagicPowerTilemap` (`:220`) | A vertical green bar of 16 steps. `(link_magic_power + 7) >> 3` steps are filled (power 0 to `0x80`), so any magic shows at least one. With `link_magic_consumption` 1 or more, three tiles above it draw "1/2"; the Mad Batter sets 1 after messages `0x110` and `0x111` (`src/sprite_main.c`, the batter's code). |
| Item box | `Hud_UpdateItemBox` (`:1358`) | The picture of the Y item, `hud_cur_item`, from `Hud_GetIconForItem`; for the bottle, the selected bottle's contents. Empty with no item. With `ItemSwitchLR`, still only the Y item. |
| Counters | `Hud_Update_Inventory` (`:1405`) | Pictures with digits beneath: rupees (`link_rupees_actual`, three digits, four with `CarryMoreRupees`), bombs (`link_item_bombs`, two), arrows (`link_num_arrows`, two) and small keys (`link_num_keys`, one). The rupee, bomb and arrow counters are always drawn, with leading zeros. The key counter and its picture are left blank while `link_num_keys` is `0xFF`: outside dungeons, set by `Hud_RebuildIndoor` (`:1352`) for other indoor places. With `link_item_bow` 3 or 4 (the silver bow), the arrows' picture is replaced with silver arrows. With `ShowMaxItemsInYellow`, a counter at its maximum (`MaxRupees`, `kMaxBombsForLevel`, `kMaxArrowsForLevel`) is drawn in yellow. |
| Life meter | `Hud_Update_Hearts` (`:1383`), `Hud_UpdateHearts_Inner` | The label "- LIFE -" (`kHudTilemapRightPart`), then one empty heart per container (`link_health_capacity`, eighths), ten to a row. Over them, the health rounded up to a half heart, `(link_health_current + 3) & ~3`, drawn as full and half hearts. |

On the right, under the life meter (columns 25 and 26, rows 3 and 4 of the layer; the second row of hearts is row 2), two things take turns in the same four tiles, each character one tile wide and two high, with no label:

- **The floor label** in dungeons, "1F", "B1" and so on (`Hud_FloorIndicator`, `:301`, run by `Module07_Dungeon` while `hud_floor_changed_timer` counts from 1 to `0xC0`, about 3 seconds). `Dungeon_PlayBlipAndCacheQuadrantVisits` (`src/dungeon.c:7055`) starts it, with a short sound: on every kind of stairs between floors, after a fall through a hole (except in rooms `0x89`, `0x4F` and `0xA7`), on dropping in from outside (`Module11_DungeonFallingEntrance`), and when Link is put back after a pit or deep water (`RecoverPositionAfterDrowning`, `src/overworld.c:523`), where the floor is unchanged. Walking in through an entrance doesn't show it, and leaving clears it (`Dungeon_PrepExitWithSpotlight`).
- **A countdown** in the overworld (`Hud_SuperBombIndicator`, `:340`), called from overworld player control while `super_bomb_indicator_unk2` isn't `0xFF` (`src/overworld.c:777`). The value is the number drawn, each shown for 62 frames, about a second; `0xFE` and `0xFF` mean none. It counts only in player control, so it stops while a message or the item menu is open. The digging game sets 30 with no frames left, so the first number drawn is 29 (`Sprite_D5_DigGameGuy`, `src/sprite_main.c`). A super bomb set down by Link sets 3 for 187 frames (`Follower_NoTimedMessage`, `src/tagalong.c`), and explodes when it reaches 0, about 5 seconds in all; from 1 the bomb flashes. Stepping back onto the bomb after 64 frames picks it up and clears the number. Going indoors (`Module_PreDungeon`), the Magic Mirror (`HandleFollowersAfterMirroring`) and landing from a knock off a ledge (`src/player.c`) clear it too. Nothing else in the game uses it. The maze race keeps its time elsewhere (`word_7FFE00`) and never draws it.

**When it is on screen** (`HudShown`, `src/access/status.c`): in play, indoors and outdoors (modules 7, 9 and 11), and over the text box, the item menu, the Select menu and potions (module 14), and during loads, the iris at doorways, falls, game over and the boss victories (modules 6, 8, 10, 15 to 19, 21 to 23). The world map, the dungeon map and the flute's map (module 14, submodules 7, 3 and 10) cover it. The title, file select, the attract story, spawn select and the ending have none. The game-over screen is listed from the code only: module 18 keeps the BG3 layer on (`TM_copy = 20`, `src/messaging.c`, `GameOver_IrisWipe`) (inferred, to be checked on screen).

The mod reads the values above and mirrors the rounding, rather than reading the tiles (`src/access/status.c`; wording in `docs/SPEECH_RULES.md`, "HUD keys", "Countdowns" and "Floor label").

## Maps and flute

| Screen | Entry | Cursor / state |
|---|---|---|
| Overworld map | module 14, submodule 7, `Messaging_OverworldMap` (`src/messaging.c:1054`) | zoom in `overworld_map_flags` (`$636`) |
| Dungeon map | submodule 3, `Module0E_03_DungeonMap` (`:1521`) | floor `dungmap_cur_floor` (`$20E`), `DungeonMap_HandleFloorSelect` (`:1854`) |
| Flute travel | submodule 10, `Module0E_0A_FluteMenu` (`:917`), `FluteMenu_HandleSelection` (`:956`) | `birdtravel_var1[0]`, 0–7 |

**The dungeon map's heading** is "MAP", or "LEVEL" and a number from 1 to 8 in the Dark World's dungeons (`Module0E_03_01_01_DrawLEVEL`, `src/messaging.c:1558`). It shows no dungeon name. The numbers, the names and each dungeon's floors: `docs/PLACE_NAMES.md`, sections 2 and 3. The US manual (pages 33 and 34) explains the screen's symbols: Link's face and a skull beside the floors they are on, brackets round Link's room, red brackets round the room above or below it, light blue for rooms explored and dark blue for rooms not yet, a flashing mark for Link, a skull for the dungeon's master, a big red mark for the big chest, yellow marks for stairs and an arrow for the entrance. Checked on 2026-12-19 on maps opened at real moments in chapters 2, 4 and 10, replayed with no window: two floors are shown at a time, each a grid of 5 by 5 squares with its label; they are Link's floor and the one below it, or the one above if his is the lowest. The list on the left always holds every floor, and the two shown flash in it. With three floors or more, Up and Down move the view one floor at a time and stop at the ends (`DungeonMap_HandleFloorSelect`, `src/messaging.c:1854`); with fewer they do nothing. Rooms show once explored, or all of them with the map item. The skull shows only with the compass, beside its floor in the list and in its square. It goes once the boss is beaten (`DungeonMap_DrawBossIcon`, `:2003`, from the code). Nothing marks items taken or small chests. The big chest's mark is part of the room's picture: it shows once that part of the room is explored, not with the map item alone, and looks the same before and after the chest is opened (the manual, page 32, says only after). Red brackets mark Link's square on the other floor. A small flashing dot shows where Link is inside his square, in 16 steps each way (`DungeonMap_DrawRoomMarkers`, `:1776`). Small yellow marks show the stairs, in explored rooms only. A square is not one plain room: it is drawn in quarters, as boxes with gaps between them and narrow links where doorways join them, so one square can show up to four walled-off parts. Each quarter is dark or light by itself (`save_dung_info & 0xF`, `DungeonMap_DrawSingleRowOfRooms`, `:1687`), so a square can be partly explored, and anything that counts or lists unexplored rooms must work by quarter (checked on Ice Palace B5, where one square has an unexplored part). Drawn as figures or letters: only the heading and the floor labels. There are no row, column or room numbers, counts, distances or compass.

**Everything on the dungeon map, checked 2026-12-20** (floor by floor, and against the real dungeons: `docs/DUNGEON_MAP_DATA.md`) by drawing every floor of all fourteen maps, explored and unexplored, plus the sprites in `DungeonMap_DrawSprites` (`src/messaging.c`): the heading; the list of all floors, with Link's face, the skull and the two floors shown flashing; behind the list, ground level with earth below it, water instead of earth for Misery Mire and the Ice Palace, and a mountain behind the Tower of Hera, Turtle Rock and Ganon's Tower; two floor grids with their labels; the room parts and the links between them; the white and red brackets, Link's dot and the skull. The room pictures hold only three kinds of mark: stairs, entrances and the big chest, and none of them shows in an unexplored part, even with the map item. Some maps have several entrances: Hyrule Castle three, the Desert Palace four, Skull Woods four, Turtle Rock four. The links don't show whether a door is locked.

**The dungeon map's tiles** (`src/access/dungeon_map.c`, checked 2026-12-20). The map is on BG2: its tilemap is built in `messaging_buf` and copied to video address 0, and its 4-bit tiles start at `0x2000`. Each square is four tilemap words from `kDungMap_Tab23`, chosen by `kDungMap_Tiles` for the square's place in `kDungMap_FloorLayout`. Inside a tile, colour 0 is empty. The marks are colour 2 of palette 4 (yellow) and colours 3 (red) and 4 (yellow) of palette 5; unexplored rooms use palette 3, where every colour is the same dark blue, which is why no mark shows in them. Stairs are 2 pixels, an entrance's arrow 10, the big chest 8. A room fills pixels 1 to 6 of a quarter, or 1 to 14 of a square, and a doorway is 2 pixels wide and crosses the line between tiles. While an unexplored room isn't drawn, its neighbour's half of the doorway still is. `tools/game_tests/dungeon_map_floors.c` compares the mod's copy of all 59 floors with the game's.

**The flute map.** It takes input while `overworld_map_state` is 5. Right or Down goes to the next number, Left or Up to the previous, wrapping, with a sound; it starts on the first each time. A, B, X or Y flies there, after a short delay (`some_menu_ctr`, 16 frames); nothing cancels, unless `CancelBirdTravel` is on, when X does. Every number can always be chosen: nothing checks where Link has been. The flute calls the bird only outdoors in the Light World, and only once it has been played at Kakariko's weathervane (`LinkItem_Flute`, `src/player.c`).

It draws only the map picture and sprites (`TM_copy = 0x11`, so the layer with the HUD and text is off): the eight numbers, each a digit in a round badge (tiles `kBirdTravel_tab1`), the chosen one flashing between its white badge and darker ones (four palettes), and a blinking picture of Link's face, larger than the badges, where Link is. No text, confirmed by pictures of the screen. The map is drawn tilted (mode 7), so the numbers sit a little lower than on the flat picture. The words were checked against both: close-ups of the real screen, where each number touches or sits just below what its words say, and the landing places (`kBirdTravel_LinkXCoord`, `kBirdTravel_LinkYCoord`), each within 51 units, about 3 tiles, of the number's own position. The picture, its tiles and the badges were decoded from the assets file and looked at on 2026-12-19 (`kLightOverworldTilemap`, `kOverworldMapGfx`; a world position is at 128 + position / 16 in the 512-pixel picture). What is drawn at each number, and the words for where Link is, are in `docs/SPEECH_RULES.md`, "Flute map". Landing areas, from the positions in `kBirdTravel_x_lo` and the rest: `0x0B`, `0x16`, `0x19`, `0x2C`, `0x2F`, `0x38`, `0x3B`, `0x3F`.

**Link's face on the two maps** (checked 2026-12-20). Both maps place it with `WorldMap_CalculateOamCoordinates` (`src/messaging.c`) from `link_x_coord_spexit` and `link_y_coord_spexit`, which `WorldMap_FadeOut` copies from Link's position as the map opens. In the special areas (`overworld_screen_index` `0x80` and up) they keep the position where he left the main map. The flute never works there, indoors or in the Dark World (`LinkItem_Flute`, `src/player.c`). On the flute map the face is never hidden except by its blink (`frame_counter & 0x10`), and the numbers are drawn over it. From side to side it is off by less than half a square (of 128 units) at the map's west and east edges, towards the middle, and less elsewhere. It is drawn too low in the south, on average by 0.4 of a square at the castle's south side, 0.65 just south of that and 1.1 at the bottom, like the numbers. At about 1 spot in 10 its middle is over the place next to Link's own, and at 1 in 20 just below the picture's edge. The mod uses his real position. With `EnhancedMode7` on (the default), the map is drawn at half brightness when opened in the forest's fog, badges and face excepted: `PpuDrawMode7Upsampled` (`snes/ppu.c`) halves it whenever the area left `halfColor` on, where the normal renderer doesn't. That is upstream's drawing, not the mod's.

**How the 42 places were drawn up** (`src/access/map_place.c`, 2026-12-20). The map picture was compared with the real Light World, drawn from every area's own tiles, and with the tile types, which give every spot Link can walk or swim to from a door. The Magic Mirror reaches more, such as the small island in the lake. All 79 doors and the eight landing spots were read against what is there. A second reader described 77 random spots without seeing the list, then challenged it twice. `tools/game_tests/flute_map_places.c` keeps the doors and landing spots checked, and one spot in each of the 42 places.

## Shops

Not a menu: the items are sprites in the room, and Link walks up to one and presses A. Checked on 2026-12-19 against the code and the sprite graphics, decoded from the ROM with their palettes.

| Room | Where | Items, left to right, with the price drawn |
|---|---|---|
| `0x11F` | Kakariko | Red potion 150, heart 10, bombs 50 |
| `0x112` | Lake Hylia, and Dark World Death Mountain | The same |
| `0xFF` | Light World Death Mountain, in an inner part of the cave | The same |
| `0x10F` | Four Dark World doors (areas `0x42`, `0x56`, `0x58`, `0x75`) | Red potion 150, blue shield 50, bombs 50 |
| `0x110` | One Dark World door (area `0x5A`) | Red shield 500, bee 10, arrows 30 |
| `0x109` | The potion shop, by the witch, who is outside | Red potion 120, green 60, blue 160; and not in the row, an orange bag tied with a pink ribbon, with no price |
| `0x11C` | The bomb shop | A pile of blue bombs, and later a red bomb to its left; no prices |

- **What is drawn:** the item's picture with the price in white digits under it, no names and no rupee sign (`SpriteDraw_ShopItem`, `k*PotionItem_Dmd`, `src/sprite_main.c`). Potions are open pots of coloured liquid. The bombs' and arrows' pictures carry a small "10". The bomb shop's items have no digits at all (`BombShopEntity_Draw`).
- **The sprites:** type `0xBB` with `sprite_subtype2` 7 to 13 (`SpritePrep_Shopkeeper`), `0xE9` with 2 to 4 (`SpritePrep_PotionShop`) and `0xB5` with 1 and 2 (`SpritePrep_BombShoppe`). The shopkeeper is subtype 0. A sold item's `sprite_state` goes to 0; the pots stay. The row is set out again each time the room loads.
- **The greeting:** `Shopkeeper_StandardClerk` shows `0x165` (Light World) or `0x15F` (Dark World) by itself once Link is within 96 pixels below him, then sets `sprite_ai_state`. The shopkeepers in the potion shop and the bomb shop speak only when asked.
- **Buying:** A buys at once (`ShopItem_CheckForAPress`), whichever way Link faces, when his box overlaps the item's, which reaches up to 24 pixels from it. With two items in reach, the bomb pile and the red bomb, the higher sprite slot wins, the pile.
- **Refusals:** too few rupees `0x17C`, no empty bottle `0x16D` (`0x50` in the potion shop), a shield as good already `0x166`, bombs or arrows full `0x16E`, hearts full the error sound only. In the potion shop, touching a pot with no bottle at all shows `0x4F`.

- **The bag of powder** (`0xE9`, subtype 1, `MagicShopAssistant_SpawnPowder`): 16 pixels left of the shopkeeper and 72 below the pots. It is there once the witch has been given the mushroom and Link has left the area and come back, until he takes it. A takes it at once, free (`Sprite_BagOfPowder`), with message `0x56`.
- **Checked for others, 2026-12-19:** every place the game takes rupees. The digits drawn match what is charged for all ten priced items. The bottle seller, King Zora, the smiths, Kiki, the storyteller, the archery and digging games and the chest games give their price in a message, and the fortune teller names his afterwards. Both shops' drawing tables (`kShopKeeper_ItemWithPrice_Dmd`, `kBombShopEntity_Dmd`) are byte for byte in the US ROM (`$9E:F3B6`, `$9E:E296`).

Wording: `docs/SPEECH_RULES.md`, "Shops". Code: `src/access/shops.c`.

## Archery game

Room `0x111`, entered from the Dark World area `0x69`. From the code, from running the room's own code with no window (`tools/game_tests/archery_room.c`), and from pictures of the game, 2026-12-19. All of it is on one screen. One sprite type, `0x65`, does all of it (`Sprite_65_ArcheryGame`, `src/sprite_main.c:1773`). `sprite_A` says which each is: 0 the man (slot 0), 1 a target (slots 1 to 3), 2 a hand (slots 4 to 7), all placed by `SpritePrep_ArrowGame_bounce` (`:7573`).

- **The targets** are the back row: three round, pale creatures moving left, half a pixel a frame. **The hands** are the front row, between Link and the targets: four open brown hands moving right, three quarters of a pixel a frame. At the wall each waits under a second and comes back from the other side. Behind the targets a red curtain hangs along the wall. The targets and hands move all the time, before the player has paid too, and stop while a message or the item menu is open (`Sprite_GoodOrBadArcheryTarget`, `:1348`). There is no timer.
- **The man's messages:** the offer, with its choice, `0x85`; the start `0x86`; the goodbye, also for too few rupees, `0x87`; another go `0x88`. It costs 20 rupees each time (`ArcheryGame_Host`, `:1781`).
- **The shots left** are drawn over the man's head: up to five small arrows between two red brackets, which stay, empty, at 0. The five appear one by one at the start. The count is `archery_game_arrows_left`. They are drawn by `ArcheryGame_Host_ProctorGame` (`:1834`), which runs only during a game (`sprite_ai_state` 2), and not while a message or the item menu is open.
- **The bow is lent:** Y fires it whatever the Y item is (`is_archer_or_shovel_game` 2, `LinkItem_Bow`, `src/player.c`), and Link needs none of his own. The item box and the arrow counter at the top of the screen don't change. In this room, without a shot left, Y plays the error sound.
- **A hit** draws a green rupee, "×" and the amount over the target, moving with it, for about two seconds, or until it reaches the wall (`ArcheryGame_DrawPrize`, `:1870`). The amounts for hits in a row are 4, 8, 16, 32 and 64 (`byte_7E0B88`, counted in `Ancilla09_Arrow`, `src/ancilla.c:1905`). 99 comes only when all five arrows hit the same target (`sprite_G`), since a sixth hit in a row can't happen. The rupees are added 32 frames after the hit. So a target that reaches the wall, or is hit again, before then shows an amount that is never paid (from the code; rare).
- **What stops an arrow:** only targets, hands and walls. The counter in front of Link, the man and the round stool beside him don't. An arrow that goes past the targets sticks in the red curtain, which the code treats as wall. The curtain covers everything a shot up can reach: of 972 shots from every place Link can stand along the counter, all 641 that missed the targets and hands ended in it. Only one arrow can be in the air: Y does nothing, and uses no shot, until it lands (`AncillaAdd_CheckForPresence`, `src/ancilla.c`). Shot down from in line with the doorway, it leaves the screen through it with no sound: the shot is used up, but the run of hits is not reset (`Arrow_Draw` clears the arrow; from the code).
- **A miss**, on a hand or a wall, draws nothing and puts the next amount back to 4. The arrow stays stuck where it landed for a little over two seconds, as after a hit, and moves with a target or a hand (`Ancilla0A_ArrowInTheWall`, `src/ancilla.c:2022`).
- **Sounds:** a thud for anything the arrow hits; with it, for a target, the piece of heart's sound (`sound_effect_2` `0x2D`); just after it, for a hand, the error sound (`sound_effect_1` `0x3C`).
- **Where Link stands:** the counter keeps him in the lower part of the room, with the targets above it, the man at its right end and the door at the bottom. He can shoot any way, and can't while in the doorway.
- **The end:** nothing is said or drawn after the fifth shot but the empty brackets. A beside the man asks about another go once the last arrow has gone, and leaving costs nothing.

Wording: `docs/SPEECH_RULES.md`, "Archery game". Code: `src/access/archery.c`.

## Digging game

Dark World area `0x68`, west of the archery house. From the code, from running the field's own code with no window (`tools/game_tests/digging_field.c`), and from pictures of the game, 2026-12-19.

- **The field** is fenced, about 16 by 8 squares of 16 pixels, with a few large flowers, skull-shaped stones and tufts of grass. The way in is a gap in the bottom fence, where the man stands. After he is paid he steps left out of the way, and then the time starts, with Link still outside (`Sprite_D5_DigGameGuy`, `src/sprite_main.c`).
- **His messages:** the offer, with its choice, `0x187` (80 rupees, 30 seconds); the start `0x188`; no, or too few rupees, `0x189`; the time is up `0x18A`; afterwards `0x18B`; `0x18C` if someone is following Link.
- **The shovel is lent:** Y digs whatever the Y item is (`is_archer_or_shovel_game` 1, `LinkItem_Shovel`, `src/player.c`). The item box doesn't change. One dig takes 41 frames.
- **The square dug** is by Link's feet: on his left if he faces left, otherwise on his right, even when he faces up or down (`TileDetect_MainHandler(2)`).
- **A dig that works** throws up dirt and leaves a round brown hole (map16 `0xDC9`), which stays. The holes are counted in `beamos_x_hi[1]`, which isn't shown.
- **About half the holes** throw out a treasure, with one sound for all (`DiggingGameGuy_AttemptPrizeSpawn`, `src/player.c`): a red, blue or green rupee or a small magic jar, equally often. From the 25th hole a piece of heart can come out, once, unless Link already has it. It flies left if Link faces left, otherwise right, and comes to rest 44 pixels away (73 for the piece of heart), after about 50 frames. It can be taken from 48 frames on. It goes after about 510 frames; the piece of heart stays.
- **A dig that fails,** on a hole, a flower, a stone or the ground outside the field, shows small stars and plays a clink.

Wording: `docs/SPEECH_RULES.md`, "Digging game". Code: `src/access/digging.c`.

## The ending

Module `0x1A`, `Module1A_Credits` (`src/ending.c:1279`), after the Triforce room (module `0x19`). From the code, from running it with no window (`tools/game_tests/ending_text.c`), and from pictures of the game, 2026-12-20. Times are for normal play: a replay of the chapter 13 reference save runs the credits at half speed, because it keeps the older timing of the turning triangles (`kBugFix_PolyRenderer`, `ZeldaRunFrame`, `src/zelda_rtl.c`).

- **No buttons work** in any of it. The game is saved as the credits start (`EndSequence_32`).
- **Sixteen scenes,** about 3 minutes 25 seconds in all, 10 to 22 seconds each (submodules `0x00` to `0x1F`: even loads a scene, odd plays it). Each has a caption near the bottom, centred, which fades in and out with the picture (`Credits_AddEndingSequenceText`): what happens, in small yellow letters, and below it the place, in larger white ones. The last scene has three lines: yellow, green, then white.
- **The credits,** about 3 minutes 40 seconds (submodule `0x22`). Text scrolls up over a landscape with three turning golden triangles, one pixel every 4 frames, so a line is on screen for about 15 seconds and up to seven show at once. There are 17 headings, in small green, yellow or red letters (no meaning found in the colours), and 37 names, in larger white ones. Names under one heading are about 2 seconds apart, the first name about 3 seconds after its heading, and the next heading about 5 seconds after the last name.
- **"Quest History"** is the end of the same scroll: the title, the column headings "Location" and "Games" in red, thirteen dungeons about 2 seconds apart, and "Total games played", which stops mid-screen. Each number has three digits with leading zeros, at most 999.
- **What "Games" counts:** every game over and every save and quit since the last dungeon on the list was finished (`Death_Func15`, `src/messaging.c`; `SavePalaceDeaths`, `src/dungeon.c`). With `MiscBugFixes` on, only game overs saved afterwards count. The total is also the number file select then shows for the player (`death_var2`, `SelectFile_Func6_DrawOams2`).
- **"The End"** fades in at the lower right, in gold handwriting drawn with sprites (`Credits_HangForever`), about 5 seconds after the total stops, once the landscape has gone black. The music ends a few seconds later. Both lines stay until the game is reset or closed.

Wording: `docs/SPEECH_RULES.md`, "The ending". Code: `src/access/credits.c`.

## Save menu (Select), game over, spawn select

These are text-based; see `docs/TEXT_SYSTEM.md` §8. Summary:

- **Select:** message `0x186` with a choice; `Module0E_0B_SaveMenu` (`src/messaging.c:356`) acts on `choice_in_multiselect_box` (0 continue, 1 save and quit).
- **Game over:** module 18, `kModule_Death` (`src/messaging.c:207`). Submodule 8 draws message 3 (one line per option); submodule 9 `GameOver_SaveAndOrContinue` (`:747`) moves `subsubmodule_index` 0–2 with Up/Down/Select (vertical, wraps). The mod speaks line `subsubmodule_index` of message 3.
- **Wish pond item picker:** message `0x8A`, the only one with `[Item]` (`RenderText_Draw_ChooseItem`, `src/messaging.c:2571`). A picture of one item, no name; Right or Down next owned item, Left or Up previous (horizontal and vertical both cycle; it wraps), A, B, X or Y throws it. The cursor is `choice_in_multiselect_box`, a slot in the 32 bytes from `link_item_bow` (not 15, the bottle item; 20 to 27 are gloves, boots, flippers, Moon Pearl, unused, sword, shield, mail; 28 to 31 the bottles). The mod speaks each change with the item menu's names and "n of m" (`ItemPicker_Tick`, `src/access/screens_items.c`).
- **Spawn select:** module 27, `Module1B_SpawnSelect` (`:382`), messages `0x184`/`0x185`. It appears when a player with `sram_progress_indicator` 2 or more is loaded (`src/misc.c:580`). The mod reads it as a dialogue choice, with "n of m", and the describe key re-reads it (checked 2026-12-11, `docs/TESTING.md`).

## Sources outside the code

Used for the item menu on 2026-12-10. Each was compared with the ROM or the game itself, not taken on trust.

- **US disassembly**, spannerisms' `usdasm` on GitHub, `bank_0D.asm`: name tables `ItemMenuNameText_YItems` (`$0D:F1C9`), `_Bottles` (`$0D:F449`), `_Flute` (`$0D:F569`), `_Bow` (`$0D:F5C9`); icon tables `ItemIcons` (bows `$0D:F629`, bottles `$0D:F751`, flute `$0D:F711`, big key `$0D:F8A9`); `DrawEquippedYItem` (`$0D:EB3A`, the port's `Hud_DrawSelectedYButtonItem`, whose comment gives `8deb3a`) and the bow-level update at `$0D:FAFF`. The addresses match where `tools/check_rom_tables.py` finds the port's tables in our ROM, and the bow-level instructions were read from the ROM and match.
- **Japanese 1.0 disassembly**, spannerisms' `jpdasm`, `bank_0D.asm`: the same big-key routine and table, labelled "Big key and chest".
- **MathOnNapkins' disassembly** (mirror: `walkingeyerobot/alttp-disassembly`, `equipment.asm`): the comment on `DrawMapAndBigKey` quoted above; `CheckPalaceItemPossession` is where the port's name comes from.
- **US instruction manual** (Nintendo's PDF, CLV-P-SAAEE): the Sub Screen section; it does not mention the big key's second picture.
- **Video of the original game**: a bottle tutorial (YouTube `2Py6sFw8ET8`) shows the menu with "BOTTLE", "FAERIE" and "BOW & ARROWS", laid out as in the port. No video found shows the other bottle names or the bow alone; the test save above did.

## Open questions

- Exact entry submodule for each file-select screen where speech should start (after fade-in); the mod currently speaks when the interactive submodule is first seen.
- Overworld map has no list cursor; what to speak there is a design question for the navigation milestone. Where Link is on the Light World's map has its words already (`src/access/map_place.c`; `docs/SPEECH_RULES.md`, "Flute map"). One thing to speak there (the owner, 2026-12-10): which dungeons are left, and where. From a certain point in the story the map marks each dungeon whose pendant or crystal Link hasn't got, at its location, and drops the mark once he has it (`OverworldMap_CheckForPendant` and `OverworldMap_CheckForCrystal`, `src/messaging.c:1514`, `:1518`, which test `savegame_map_icons_indicator`; every stage, what starts it and what it marks are in `docs/PLACE_NAMES.md`, section 4). This is where a sighted player learns what is left, so the item menu only counts crystals (`docs/SPEECH_RULES.md`, "Item menu").
