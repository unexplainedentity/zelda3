# Text system: dialogue, messages, choices

Verified against upstream snesrev/zelda3 commit `45a149d8` on 2026-12-07.

This document explains how the game stores, expands, prints and pages its dialogue, and how choice prompts work. It is the reference for the mod's dialogue speech (`src/access/`). Citations are `path:line` plus the symbol name; if a line number has drifted, search for the name.

Never paste game dialogue into this repo. Use message ids, control codes and short UI labels only (see `docs/LEGAL.md`).

## 1. Where the text comes from

| Step | What happens | Source |
|---|---|---|
| Extraction | `restool.py --extract-from-rom` decodes every message from the ROM into `assets/dialogue.txt` (gitignored, local only). One line per message: `N: text`, N is 1-based. | `assets/extract_resources.py` `print_dialogue`; `assets/text_compression.py:460` `print_strings` |
| Packing | `dialogue.txt` is re-compressed with a word dictionary and packed into `zelda3_assets.dat` as assets `kDialogue`, `kDialogueFont`, `kDialogueMap`. File order is kept, so **message id = N − 1**. | `assets/compile_resources.py` `print_dialogue`, `compress_dialogue`; `src/assets.h` |
| Language | `ZeldaSetLanguage()` points `g_zenv.dialogue_blk`, `dialogue_font_blk` and `dialogue_flags` at the chosen language. `Language=` in `[General]` of `zelda3.ini`. Only the US language is built by default. | `src/zelda_rtl.c` `ZeldaSetLanguage`; `src/main.c:307`; `src/config.c` (`language`) |

There are 397 US messages (`assets/dialogue.txt` line count, 2026-12-07). The extractor inserts one extra string at index 4 when the ROM has 396 (`assets/text_compression.py:460-467` `print_strings`).

## 2. Encodings

`Text_DecodeCmd()` (`src/messaging.c:2206`) classifies one byte. Which table applies depends on `g_zenv.dialogue_flags & 1`:

**US encoding** (`dialogue_flags & 1 == 0`):

| Byte | Meaning |
|---|---|
| `0x00`–`0x66` | A letter: index into the alphabet (section 3). |
| `0x67`–`0x7F` | A command: `cmd = byte − 0x67` (`kTextCommandStart_US`, `src/messaging.c:2160`). Some take a 1-byte parameter (`kText_CommandLengths_US`, inside `Text_DecodeCmd`). |
| `0x7F` | End of message (`kTextCmd_EndMessage`, cmd 24). `Text_LoadCharacterBuffer` also writes `0x7F` as the terminator. |
| `≥ 0x88` | Dictionary reference (`kTextDictBase`, `src/messaging.c:2161`). Only in the packed data; expanded before display. |

**EU / "new" encoding** (`dialogue_flags & 1 == 1`, used by re-packed translations): letters are `< 0x7F`; `0x7F`–`0x86` are simple commands; `0x87 xx` is an extended command. See the `else` branch of `Text_DecodeCmd` (`src/messaging.c:2219-2261`) and `kTextCmd_EU_*` (`:2191-2199`).

Command ids (`enum` at `src/messaging.c:2159-2189`; US byte = id + `0x67`; names as printed in `dialogue.txt` from `kText_CommandNames_US`, `assets/text_compression.py:55`):

| Id | Enum | `dialogue.txt` | Param | Effect |
|---|---|---|---|---|
| 0 | `kTextCmd_NextPic` | `[NextPic]` | – | Next picture (attract story only) |
| 1 | `kTextCmd_Choose` | `[Choose]` | – | 2-option choice, options on lines 2–3 |
| 2 | `kTextCmd_Item` | `[Item]` | – | Item picker (one message) |
| 3 | `kTextCmd_Name` | `[Name]` | – | Player name (expanded at load) |
| 4 | `kTextCmd_Window` | `[Window NN]` | 1 | Window style; sets `text_render_state` at load |
| 5 | `kTextCmd_Number` | `[Number NN]` | 1 | Digit from `dialogue_number[]` (expanded at load) |
| 6 | `kTextCmd_Position` | `[Position NN]` | 1 | Box at top/bottom (consumed at load) |
| 7 | `kTextCmd_ScrollSpd` | `[ScrollSpd NN]` | 1 | Scroll speed |
| 8 | `kTextCmd_Selchg` | `[Selchg]` | – | 2-option choice, variant set 11/12 |
| 10 | `kTextCmd_Choose3` | `[Choose3]` | – | 3-option choice on lines 1–3 |
| 11 | `kTextCmd_Choose2` | `[Choose2]` | – | 2-option choice on lines 1–2 |
| 12 | `kTextCmd_Scroll` | `[Scroll]` | – | Scroll the box up one line; text continues on line 3 |
| 13–15 | `kTextCmd_1/2/3` | `[1]` `[2]` `[3]` | – | Start line 1/2/3 |
| 16 | `kTextCmd_Color` | `[Color NN]` | 1 | Text colour (consumed at load) |
| 17 | `kTextCmd_Wait` | `[Wait NN]` | 1 | Timed pause (`kText_WaitDurations`, `src/messaging.c:114`); A skips |
| 18 | `kTextCmd_Sound` | `[Sound NN]` | 1 | Play a sound effect |
| 19 | `kTextCmd_Speed` | `[Speed NN]` | 1 | Typing speed; 0 = whole run at once |
| 23 | `kTextCmd_Waitkey` | `[Waitkey]` | – | Wait for A/B/X/Y |
| 24 | `kTextCmd_EndMessage` | (end) | – | Wait for any button, then close |

Helper macros `TEXTCMD_MULTIBYTE`, `TEXTCMD_CMD`, `TEXTCMD_PARAM` (`src/messaging.c:2201-2204`) unpack the `uint32` that `Text_DecodeCmd` returns. **The enum and macros are file-local** in `messaging.c`; the mod needs them, so they are moved to `messaging.h` (see `docs/UPSTREAM_PATCHES.md`).

## 3. The US alphabet

Source of truth: `kTextAlphabet_US` in `assets/text_compression.py:3-16` (MIT, upstream tool code). There is no C copy upstream; the mod's port is `src/access/text_decode.c`.

| Index | Characters |
|---|---|
| 0–25 | `A`–`Z` |
| 26–51 | `a`–`z` |
| 52–61 | `0`–`9` |
| 62–66 | `!` `?` `-` `.` `,` |
| 67 | `[...]` ellipsis glyph |
| 68 | `>` selection pointer (marks the highlighted option in choice variants) |
| 69–70 | `(` `)` |
| 71–73 | `[Ankh]` `[Waves]` `[Snake]` (Hylian glyphs) |
| 74–75 | `[LinkL]` `[LinkR]` (left/right halves of Link's face icon) |
| 76 | `"` |
| 77–80 | `[Up]` `[Down]` `[Left]` `[Right]` arrow icons |
| 81 | `'` |
| 82–88 | heart-piece icons: `[1HeartL]` `[1HeartR]` `[2HeartL]` `[3HeartL]` `[3HeartR]` `[4HeartL]` `[4HeartR]`. There is no `[2HeartR]`: the half heart (message `0x156`) is drawn `[2HeartL][1HeartR]`, since both pictures have an empty right half |
| 89 | space (`0x59`) |
| 90 | `<` |
| 91–94 | `[A]` `[B]` `[X]` `[Y]` button icons |

Other languages have their own alphabets (`kTextAlphabet_DE`, `_FR`, and per-class tables at `assets/text_compression.py:18-346`). Supporting them means porting those tables too; the mod currently handles US only.

## 4. Loading a message: `Text_LoadCharacterBuffer`

`Text_LoadCharacterBuffer()` (`src/messaging.c:2265`) expands message `dialogue_message_index` (`$1CF0`, `src/variables.h:833`) into `messaging_text_buffer` (`g_ram+0x11200` = `$7F1200`, `src/variables.h:1159`):

- Dictionary bytes (`≥ 0x88`) are replaced by their dictionary entry.
- `[Name]` → the player's name via `Text_WritePlayerName()` (`:2312`), trailing spaces trimmed.
- `[Number]` → one digit, `0x34 + nibble` of `dialogue_number[]` (`$1CF2`).
- `[Window]`, `[Position]`, `[Color]` are consumed (they change state, nothing is written).
- Everything else is copied as is, including parameters.
- A `0x7F` terminator is written, and `dialogue_msg_read_pos` (`$1CD9`) is reset to 0.

**So the buffer holds alphabet indexes plus layout/flow commands, with names and numbers already filled in. This is the text the mod speaks.**

Callers:

- `Text_Initialize_initModuleStateLoop()` (`:2141`) for every new message. Before calling, it copies `kText_InitializationData` (`:104`) over `$1CD0-$1CEF`, so `text_render_state` is 0 (or set to 2 by a `[Window]` command during the load), `text_wait_countdown2` is 28, `dialogue_scroll_speed` is 4.
- The choice handlers (section 7) reload a **variant** message while `text_render_state` is 3.

### Player names

`Text_WritePlayerName()` (`src/messaging.c:2312`) reads 6 `uint16` name codes from save RAM at `slot*0x500 + 0x3D9` (`kSrmOffs_Name`, `src/load_gfx.h:10`), slot from `srm_var1` (`src/variables.h:1359`, `slot*2+2`). Each code `a` becomes `t = (a & 0xF) | ((a >> 1) & 0xF0)`, then `Text_FilterPlayerNameCharacters()` (`:2326`) maps the naming font onto the dialogue alphabet:

| Name code `t` | Dialogue alphabet |
|---|---|
| `< 0x5F` | unchanged (`0x59` is space) |
| `0x5F` | `8` (`I`). The naming font uses one glyph for both capital I and lowercase l, so names cannot tell them apart. |
| `0x60` | `0x22` (`i`) |
| `0x61` | `0x3E` (`!`) |
| `≥ 0x76` | `t − 0x42` (digits) |

The mod reuses `Text_FilterPlayerNameCharacters` to speak names from save slots.

## 5. Printing: `Text_Render` state machine

`Module0E_Interface` (`src/messaging.c:277`) → `kMessagingSubmodules[submodule_index]` (`:184`; index 2 = `RenderText`) → `RenderText()` (`:2121`) → `kMessaging_Text[messaging_module]` (`:122`): 0 `Text_Initialize`, 1 `Text_Render`, 2 `RenderText_PostDeathSaveOptions`.

`Text_Render()` (`:2340`) runs `kText_Render[text_render_state]` (`:115`):

| `text_render_state` (`$1CD4`) | Function | Meaning |
|---|---|---|
| 0 | `RenderText_Draw_Border` (`:2344`) | Draw box |
| 1 | `RenderText_Draw_BorderIncremental` (`:2354`) | Draw box gradually |
| 2 | `RenderText_Draw_CharacterTilemap` (`:2378`) | Prepare tiles |
| 3 | `RenderText_Draw_MessageCharacters` (`:2383`) | Typing / waiting / choosing |
| 4 | `RenderText_Draw_Finish` (`:2499`) | Close; restores `main_module_index = saved_module_for_menu` |

`RenderText_Draw_MessageCharacters()` reads `messaging_text_buffer[dialogue_msg_read_pos]` and acts on it:

- Letter: `VWF_RenderSingle()` (`:2512`) draws it; with speed 0 it loops to the next byte in the same frame.
- `[1]`/`[2]`/`[3]`: select line (`vwf_curline`).
- `[Scroll]`: `RenderText_Draw_Scroll()` (`:2715`) moves the pixels up one line over several frames, then continues on line 3.
- `[Waitkey]` (`:2469`): after `text_wait_countdown2` reaches 0 (sound 36 plays at 1), waits for A/B/X/Y (`(filtered_joypad_H|filtered_joypad_L) & 0xC0`), then advances `dialogue_msg_read_pos` past the command.
- End (`:2480`): any button sets `text_render_state = 4`.

## 6. Pages

The box shows 3 lines. Measured over all 397 US messages (control codes only):

- Line breaks: `[2]` (406 uses) and `[3]` (347); line 1 is implicit at the start, and `[1]` is rare (25).
- `[Waitkey]` (362 uses in 175 messages) is always followed by `[Scroll]`.
- `[Scroll]` (875 uses) adds one more line at the bottom, scrolling the box.
- The most common shapes are: three lines, end; and three lines, `[Waitkey]`, then one or more `[Scroll]` lines, repeated.

**Definition used by the mod:** a *page* is the text between two `[Waitkey]` commands (or the start/end of the message). Line breaks (`[1]`/`[2]`/`[3]`/`[Scroll]`) become spaces or sentence breaks. The first page is spoken when the message loads; each next page is spoken when the game passes a `[Waitkey]` (the read position moves past it).

**Parts, for self-advancing text.** Only the attract story (module `0x14`) is spoken by part, and `StorySplit` chooses how its text is split (`TextDecode_NumParts`, `TextDecode_PartStart` and `TextDecode_Part`, with the `kTextSplit_*` values in `src/access/text_decode.h`):
- `picture`: at each picture change. A `[NextPic]` is one palette fade (`PaletteFilterHistory`, `src/load_gfx.c`), and a fade-out and fade-in pair with no text between is one change, placed at the pair's second `[NextPic]` (`num_pics`, `pic_pos`, `line_pic`).
- `pause`: at each timed `[Wait NN]` (`num_waits`, `wait_pos`, `line_wait`).
- `line`: at each line. A line starts printing once the read position passes the command before it (`line_pos`).

A part is spoken once `dialogue_msg_read_pos` has moved past the command before it. While a `[Wait]` counts down, or a `[NextPic]` fades, the read position stays on that command, and it moves on when the command is done (`kTextCmd_Wait` and `kTextCmd_NextPic` in `RenderText_Draw_MessageCharacters`, `src/messaging.c`). `StoryText_Tick` in `src/access/access.c` checks this when a message loads and then each frame. See `docs/SPEECH_RULES.md`, "Self-advancing text".

Measured on 2026-12-09: `[Wait]` appears in 5 US messages, 31 and the story's `0x112`–`0x115`. Every one ends a line: the next command is a line break, `[NextPic]` then a line break, or the end of the message. So the decoder finishes the line at a `[Wait]` without changing any line's text. `[NextPic]` appears only in `0x112`: once at the start, after a single leading blank, then in three pairs after a `[Wait]`. So finishing the line at a `[NextPic]` changes no line's text either. The parts of `0x112` are:
- by pause: 83, 88, 66, 82, 86, 46 and 85 characters;
- by picture: 172, 236, 46 and 85, after an empty part before the first fade-in.

`0x113`–`0x115` have no `[NextPic]`, so with `picture` each is one part, spoken as it loads. An empty part, such as one after a trailing `[Wait]`, is not spoken.

## 7. Choices

Moving the cursor does **not** move a sprite. Each handler sets `choice_in_multiselect_box` (`$1CE8`), loads a **variant message** that redraws the option lines with the `>` pointer on the chosen line, and resets the line state:

| Command | Handler | Options | Variant messages | Keys |
|---|---|---|---|---|
| `[Choose]` | `RenderText_Draw_Choose2LowOr3` (`:2582`) | 2, on lines 2–3 | 1 (first), 2 (second) | Up/Down |
| `[Selchg]` | `RenderText_Draw_Choose2HiOr3` (`:2654`) | 2, on lines 2–3 | 11, 12 | Up/Down |
| `[Choose3]` | `RenderText_Draw_Choose3` (`:2673`) | 3, on lines 1–3, wraps | 6, 7, 8 | Up/Down |
| `[Choose2]` | `RenderText_Draw_Choose1Or2` (`:2695`) | 2, on lines 1–2 | 9, 10 | Up/Down |
| `[Item]` | `RenderText_Draw_ChooseItem` (`:2601`) | inventory items, icon only | none | Left/Right/Up/Down |

A/B/X/Y confirms (`text_render_state = 4`). The chosen index stays in `choice_in_multiselect_box` for the caller.

The variant messages contain only the option lines, with `>` (alphabet 68) at the start of the selected line (checked 2026-12-07 by inspecting layout codes in the local `dialogue.txt`). The message that asks the question also contains the options, with `>` on the first one.

**How the mod detects a choice change:** `Text_LoadCharacterBuffer` was entered while `text_render_state == 3`. It then speaks only the line that starts with `>`.

## 8. Other paths that print messages

| Situation | How | Source |
|---|---|---|
| NPCs, signs, telepathy, item get | set `dialogue_message_index`, call `Main_ShowTextMessage()` (module 14, submodule 2) | `src/misc.c` `Main_ShowTextMessage`; `src/sprite.c` `Sprite_ShowMessage*`; `src/player.c`; `src/ancilla.c` |
| Select-button save menu | message `0x186`, then `Module0E_0B_SaveMenu`; 0 = continue, 1 = save and quit (module 23) | `src/messaging.c` `DisplaySelectMenu` (`:2925`), `Module0E_0B_SaveMenu` (`:356`) |
| Game over | `messaging_module = 2` → `RenderText_PostDeathSaveOptions` (`:2125`) draws message 3 at once (3 lines = 3 options). Cursor is `subsubmodule_index` 0–2 in `GameOver_SaveAndOrContinue` (`:747`), not a text choice. 0 = save and continue, 1 = save and quit, 2 = continue without saving (`Death_Func15`, `:777`). | `src/messaging.c` |
| Spawn select (after loading a save) | messages `0x184`/`0x185`, choice → `kLocationMenuStartPos` | `src/messaging.c` `Module1B_SpawnSelect` (`:382`) |
| Two scenes that show messages from their own module: after Agahnim (module `0x15`, submodules 6 to 8) and the Triforce room (module `0x19`, steps 7 to 9) | `Main_ShowTextMessage()`, then `main_module_index` is set straight back and the scene calls `RenderText` itself. Messages `0x35` (10 pages), `0x36` (3 pages, only without the Moon Pearl) and `0x173` (13 pages). Until 2026-12-20 the mod said only the first page of each, because it forgot a message once the module was no longer 14 (now `SceneMessageOpen`, `src/access/access.c`) | `src/misc.c` `KillAghanim_Func5` to `KillAghanim_Func8`; `src/ending.c` `Module19_TriforceRoom` |
| Attract story | `RenderText` with the joypad cleared; pages auto-advance | `src/attract.c` |
| Ending captions and credits | Not messages: one byte per tile in `kEnding0_Data` (captions) and `kEnding_Credits_Text` (credits), drawn through `kEnding_MapData`. Small letters run A to Z from `0x00`, `0x1A` and `0x38`, one per colour. Large ones are two tiles high, with the same text on two rows: the upper half from `0x5D` and the lower from `0x83`, with their digits from `0x53` and `0x79`. Marks: `0x34` and `0x35` the two parts of the small apostrophe, `0x36` a hyphen, `0x37` a full stop, `0x52` a raised dot, `0x77` and `0x9D` the large apostrophe, `0x78` and `0x9E` the large exclamation mark; `0x9F` is a space. The mod decodes them in `src/access/credits.c`. "The End" is sprites, with no text behind it. The places they name: `PLACE_NAMES.md` | `src/ending.c:2568` `Credits_AddEndingSequenceText`, `:2517` `Credits_AddNextAttribution` |

## Open questions

- ~~Which message uses `[Item]`~~ **Answered 2026-12-11:** only `0x8A`, the wish pond's "which item will you throw" box (`Sprite_WishPond3`, `src/sprite_main.c`). `RenderText_Draw_ChooseItem` (`src/messaging.c:2571`) holds the read position on the command while the player picks: the box shows the item's picture only, Right or Down go to the next owned item and Left or Up to the previous (`RenderText_FindYItem_Next`, `_Previous`: the 32 bytes from `link_item_bow`, skipping 15), and A, B, X or Y confirm. The decoder records the command's offset (`DecodedMessage.item_pos`), and the mod speaks the highlighted item (`ItemPicker_Tick`, `src/access/screens_items.c`; `docs/SPEECH_RULES.md`, "Choices").
- Whether any message puts `[Waitkey]` in the middle of a line (the mod treats it as a page break anyway).
- Hylian glyphs (`[Ankh]` `[Waves]` `[Snake]`): **decided 2026-12-10**, "ancient text" once per message (`docs/SPEECH_RULES.md`, "Glyphs in dialogue"; built 2026-12-11 in `TextDecode_Message`, `src/access/text_decode.c`, and in `tools/compare_dialogue.py`). Only three messages use them, and they hold nothing else: `0xB6` (the Master Sword pedestal's plaque), `0xBC` (the plaque at the Desert Palace entrance, overworld screen 48) and `0x10D` (the Bombos and Ether tablets), each one page of 2 or 3 lines of glyphs (`Sprite_B3_PedestalPlaque`, `BombosTablet`, `EtherTablet`, `src/sprite_main.c`). Using the Book of Mudora there shows the translation instead (`0xB7`, `0x10E`, `0x10F`). The Book's own message (`0x5D`) explains that it lets Link read this writing.
- EU-encoded translations: the mod decodes US only; other alphabets need porting.
- **Items received without a message, and items whose message varies** (to-do from the owner, 2026-12-09; looked up the same night by two separate code checks that agreed, with the key lines read a third time). On 2026-12-10, replays of all 13 reference chapters confirmed every id below that a chapter reaches (marked "Replays"). They used a local diagnostic copy of the game that logged each message id and each change of equipment, bottles, heart pieces and prizes (`docs/TESTING.md`, test status). When Link receives an item, `Ancilla22_ItemReceipt` (`src/ancilla.c:3361`) shows `kReceiveItemMsgs[item]` (`:236`, 76 entries) at `:3459-3476`, except:
  - in the five shop rooms `0xFF`, `0x10F`, `0x110`, `0x112`, `0x11F` (`:3460`);
  - when the item is not held up (`ancilla_step` 2, from `item_receipt_method` 2): only the wish-pond fairies (`Sprite_WishPond3`, `src/sprite_main.c:1266`) and boss heart containers (`Sprite_HeartContainer`, `:6450`) do this;
  - pendants and pieces of heart, which use other tables (below).

  The mod speaks only dialogue boxes; nothing hooks `Link_ReceiveItem`. So where no message shows, a blind player hears only the game's sounds. What each case gives:
  - **Nothing spoken:** small keys from chests (`0x24`), rupees (`0x34`–`0x36`, `0x40`, `0x41`, `0x46`, `0x47`), single bombs and arrows from chests and chest games (`0x27`, `0x43`, `0x44`), boss heart containers (`0x3E`: a sound and a refill), items handed back by the wish pond. **Corrected 2026-12-11:** the pond can hand back any item Link can throw in, under its own receipt id (`kWishPondItemData`, `src/sprite_main.c:71`), not only `0x3A`–`0x3D`, `0x48` and `0x49`. All of these now have pickup strings (`docs/SPEECH_RULES.md`, "Pickups"). `0x45` (small magic refill) has no giver. Keys, rupees and magic are not spoken anywhere yet; heart capacity is in the describe key.
  - **The giver speaks instead:** the uncle's sword and shield (`0x00`; his message `0x0E` before); shop items (`0x04`, `0x05`, `0x0E`, `0x42`, `0x44`), where `ShopKeeper_RapidTerminateReceiveItem` (`src/sprite_main.c:13446`) ends the receipt early and the shopkeeper shows `0x167` to `0x16C`; the wish-pond gifts (Red Boomerang, Red Shield, green potion, silver arrows, Sword 4), followed by `0x8F` to `0x93` (`kWishPondMsgs`, `:1271`); crystals (`0x20` never reaches the message code, `src/misc.c:718`; the maiden speaks after, `kCrystalMaiden_Msgs`, `src/sprite_main.c:23307`).
  - **Pendants:** one message each (`:3467`). Eastern Palace (`0x37`) `0x59`; Desert Palace (`0x39`) `0x5A`, or `0x83` when it completes the three; Tower of Hera (`0x38`) `0x84`, or `0x5B` when it completes the three (`kReceiveItemMsgs2`, `:243`). In the usual order the player sees `0x59`, `0x5A`, `0x5B`. Replays: exactly these, in that order; `0x83` and `0x84` never appeared. **Checked against the original, 2026-12-10:** the US ROM's own code does the same (`Ancilla22_ItemReceipt` at `$08:C56D`-`$08:C593` in spannerisms' `usdasm`; the instruction bytes were read from our ROM and match), its table `$08:C386` holds `0x5B`, `0x83` (`tools/check_rom_tables.py`), and the pendant's bit is set before the test (`$09:867D`), so the pendant just won counts. In our dialogue dump, `0x84` is the Wisdom pendant with one still to find and `0x83` the Power pendant completing the three: the messages fit the order, only the wording differs from `0x5A`/`0x5B`. Hera before Desert is possible without glitches by taking the Power Glove from the Desert Palace big chest, leaving before its boss, and doing the Tower of Hera (inferred; Death Mountain needs the glove). No video found shows it: the one early-Hera video (`LEwAuDTpOJM`) ends before the pendant. The Eastern Palace message (`0x59`, "two remain") is the same in any order, but Eastern always comes first without glitches.
  - **Pieces of heart (`0x17`):** the count goes up first (`src/misc.c:777`), then `kReceiveItemMsgs3[count]` (`:244`) shows `0x155`, `0x156`, `0x157`. The fourth piece wraps the count to 0, whose entry is `-1`, but at once gives item `0x26`, which shows `0x158` (`:3420`). Pieces lying on the ground (`Sprite_HeartPiece`, `src/sprite_main.c:6464`) show the same four messages. So every piece is announced. Replays: the count went 1, 2, 3 with `0x155`, `0x156`, `0x157`, and every fourth piece showed `0x158` (chapters 2, 3, 6, 7, 10 and 12).
  - **Shields:** the table gives `0x78` (it names the Mirror Shield) to both `0x05` and `0x06`, but `0x05`, the red shield, never shows it: it comes only from the pond (then `0x90`) or the shop in room `0x110` (`0x167`), and neither names it. **The shops, 2026-12-10:** room `0x110` is reached only by entrance 87, in Dark World area `0x5A` (the woods east of the Village of Outcasts, west of the Pyramid's moat; `assets/dungeon/dungeon-272.yaml`, `assets/overworld/overworld-90.yaml`, made locally from the ROM by the extract tool). Its shopkeeper (`SpritePrep_Shopkeeper`, `src/sprite_main.c:7638`; table `kShopKeeperWhere`, found in our ROM at `$06:8BE4`) sets out the Red Shield for 500 rupees, a bee for 10 and arrows for 30. The Red Shield is refused with `0x166` if Link's shield is already 2 or 3 (`ShopItem_FireShield`, `:25198`); after a sale the shopkeeper shows `0x167` (`kShopKeeper_GiveItemMsgs`, `$1E:F358` in the ROM). The Blue Shield (50 rupees, only with no shield, `ShopItem_FighterShield`) is sold in room `0x10F`, which four Dark World shops share; it also shows `0x167`. No Light World shop sells a shield. A video of the original game (YouTube `ytO35xFH6pk`, 3:59 to 4:05) shows this shop with the three items at 500, 10 and 30, Link holding up the Red Shield with `0x167`'s text and no receipt message, and the rupees counting down from 690. The same stock and prices are in the Archipelago randomizer's shop table ("Red Shield Shop", room `0x110`) and in the US disassembly's room labels ("East of Outcasts"). `0x06` comes from the Turtle Rock big chest and shows `0x78`. Replays: the pond's red shield (Link's shield went 1, then 0 while thrown in, then 2) was followed by `0x90`, and the Turtle Rock shield (2 to 3) by `0x78`.
  - **Swords:** Sword 3 from the smiths shows `0x77`; Sword 4 from the pond shows `0x93` after. Neither names the sword; the table's `0x52` for `0x03` is never shown. Replays: the Master Sword showed `0x70`; at the smiths the sword read `0xFF` (none) while they had it, then 3, then `0x77`; at the pond it went 3, 0, 4, then `0x93`. The pond's green potion showed `0x92` twice. The uncle's `0x0E` came before his sword and shield.
  - **Mail:** Replays: the Blue Mail (Ice Palace) showed `0x75`, the Red Mail (Ganon's Tower) `0x76`.
  - **Crystals:** Replays: each maiden's message matched `kCrystalMaiden_Msgs` for that dungeon (`docs/RAM_MAP.md` 5.2).
  - The room rule removes only one chest's message: the 3-bombs chest in room `0xFF` (`0x6A`).
  - **Decided by the owner, 2026-12-10:** the silent receipts get short pickup strings that follow what a sighted player sees on the item's picture, and the Red Shield needs nothing beyond the item menu's "Red Shield" (`docs/SPEECH_RULES.md`, "Pickups" and "Guiding principle"; built 2026-12-11 in `src/access/pickups.c`). Small keys are "Small key".
