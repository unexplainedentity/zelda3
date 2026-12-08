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
| 82–88 | heart-piece icons: `[1HeartL]` `[1HeartR]` `[2HeartL]` `[3HeartL]` `[3HeartR]` `[4HeartL]` `[4HeartR]` |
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
| Attract story | `RenderText` with the joypad cleared; pages auto-advance | `src/attract.c` |

## Open questions

- Which message uses `[Item]`, and what the player sees there (icon only, no text).
- Whether any message puts `[Waitkey]` in the middle of a line (the mod treats it as a page break anyway).
- How the Hylian glyph runs (`[Ankh]` `[Waves]` `[Snake]`) should be spoken: proposed as "ancient text" (see `docs/SPEECH_RULES.md`).
- EU-encoded translations: the mod decodes US only; other alphabets need porting.
