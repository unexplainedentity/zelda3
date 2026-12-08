# Testing

The mod is tested by ear. Everything spoken is also printed in the game's console window as `[speech] ...`, and with `LogSpeech = 1` it is appended to `access_speech.log` (gitignored). NVDA's Speech Viewer (NVDA menu, Tools, Speech Viewer) shows the same text. Never rely on anything drawn on the game screen.

## Test status (owner's live testing)

| Date | Item | Result |
|---|---|---|
| 2026-12-07 | Start-up, title "Press Start" prompt (checklist 1–2) | Confirmed by ear |
| 2026-12-07 | File select (checklist 3) | Confirmed by ear |
| 2026-12-07 | Naming keyboard (checklist 5) | Letter case confirmed. The cells read as "space" are the grid's 44 empty cells. This was confirmed three ways: the game's table (`kNamePlayer_Tab3`, code `0x59`); `--access-dump-naming`; and the owner's screenshot plus speech log, where every "space" lined up with an empty spot on screen. A on one types a space. Decision: keep saying "space". Fixed: typing a space over a blank position used to say only "position n of 6"; it now says "space, name: …". |
| 2026-12-07 | Naming keyboard, second session | The owner said "space" sometimes seemed to do nothing and once cleared the whole name. Cause: typing overwrites the character at the name cursor and then advances, wrapping from 6 to 1, so a space over a letter erases it. The mod hid this: names were read with leading blanks trimmed, and the cursor position was never said. The owner also heard letters "spoken twice". The log shows no repeated letter; it was moving onto a letter ("capital L") then pressing A ("capital L, name: L") in quick succession. END also says "end" twice because it is two cells wide. Owner chose option 3 (see `docs/SPEECH_RULES.md` "Naming keyboard"); implemented the same day, **awaiting a retest**. |
| 2026-12-07 | Dialogue in game (checklist 6) | Reading, confirmed by ear |
| 2026-12-07 | Home and End (checklist 10–11) | Working; the owner may iterate on them later |
| 2026-12-08 | Naming keyboard with option 3 and the typed-slot change | Works as expected (owner) |
| 2026-12-08 | Copy and erase player, with their confirmation prompts | Confirmed by ear |
| 2026-12-08 | In-game dialogue, including an item pickup (the lamp in Link's house) | Confirmed by ear |
| 2026-12-08 | Select menu (checklist 8) | Read, but all options were read at once when it opened. Fixed the same day: it now says only the highlighted option (and any question text). Retested by the owner: reads correctly. |
| 2026-12-09 | Chapter 1 replay under the read-only check (owner) | The game froze on entering Link's house. Windows logged a hang, not a crash. The cause is the read-only check, not the mod: see "Read-only check" below. |
| 2026-12-09 | Read-only check, mod on and off (automated runs) | No differences through title, file select and name entry, so the mod wrote nothing there. The check cannot go further yet: it freezes at the start of gameplay with the mod on or off, and stops on an upstream difference if the attract story starts. Details under "Read-only check". |
| — | **Still to test:** choice prompts in conversations (checklist 7); game over (9); Left Ctrl stop speech (12); the SAPI, OneCore and Narrator runs. The chapter 1 replay without the read-only check should reach a conversation choice (inferred) (see "Reaching later parts of the game"). | Not yet tested |

## The speech log

With `LogSpeech = 1` (the default during development), everything spoken is appended to `access_speech.log` in the repo folder (`C:\Users\james\projects\zelda3-access\access_speech.log`). Each line starts with the time. Lines starting with `#` are notes, not speech: each game-mode change, for example `# mode 0x04 name entry, submodule 3`. Each run starts with a `--- session` line. The file is gitignored because it contains game text.

## Automated checks

Run these after changing `src/access/text_decode.c` or merging upstream.

### Dialogue decoder

```
build\Release\zelda3.exe --access-dump-dialogue %TEMP%\access_dialogue_dump.txt
python -I tools\compare_dialogue.py assets\dialogue.txt %TEMP%\access_dialogue_dump.txt
```

- The first command decodes all 397 messages through the mod's C decoder. It also checks that every choice question resolves an option for each pointer position. Expect `Choice check: 34 of 34`.
- The second compares the decoded messages with the text extracted from the ROM. Expect `397 of 397 messages match`.
- Both tools print only ids and counts. The dump file contains game text, so keep it outside the repo.

### Naming keyboard

```
build\Release\zelda3.exe --access-dump-naming
```

Prints what is spoken for every cell of the 4 × 32 grid, row by row, with totals. Expect 52 letters, 10 digits, 10 symbols, 12 control cells and 44 blank cells.

Last run: 2026-12-07, 397/397 messages and 34/34 choices.

### Read-only check

Pass the ROM on the command line to run the original game code alongside the port and compare memory every frame (`src/zelda_cpu_infra.c`):

```
build\Release\zelda3.exe zelda3.sfc
```

- All `[Features]` settings must be 0, which is the default. Otherwise the comparison is skipped.
- Play through the screens you changed.
- Any memory difference prints `Memory compare failed` in the console. If that appears with the mod enabled but not with `Enabled = 0`, the mod wrote to game memory, which breaks rule 1 in `docs/ARCHITECTURE.md`.
- Differences go to standard error. To keep them, run `build\Release\zelda3.exe zelda3.sfc 2> %TEMP%\compare.txt`.
- After a difference the check re-runs the same frame forever (`EmuRunFrameWithCompare`, `src/zelda_cpu_infra.c:358-366`). So a difference looks like a frozen game, with `Memory compare failed` repeating in the console.

**Limits found on 2026-12-09.** Both also happen with `[Accessibility] Enabled = 0`, so neither comes from the mod.

- **Press Start before the attract story begins**, about 20 seconds after start. If the story starts, the check reports 9 differing bytes in the message buffer (`messaging_buf`, `$7F0152`–`$7F015A`) at frame-counter value 83, then freezes. The first report is identical, byte for byte, with the mod on and off.
- **The check freezes at the start of gameplay**, with no difference reported. It happens in the landing wipe as Link's house opens (`Module07_0F_LandingWipe`, `src/dungeon.c:7445`), both when loading a saved player and in the chapter 1 replay. With the mod off, the replay froze at the same point. Normal loading with the mod off was not run. Without the check, the same code runs normally. Cause not found. (Inferred: the emulated original ROM never reaches the end of its frame in `RunOrigAsmCodeOneLoop`, `src/zelda_cpu_infra.c:257-266`. The emulator doesn't run the sound chip, line 236.)
- **So rule 1 can't yet be checked during gameplay** with this tool. Finding another way is an open question.

Last run: 2026-12-09. No differences through the title, file select and name entry, including the chapter 1 replay's naming. The check cannot reach dialogue (see above).

## Live checklist (milestone 1)

Keys are the defaults: arrows for the D-pad, `x` = A, `z` = B, Enter = Start, Right Shift = Select. Mod keys: Home repeats, End describes, Left Ctrl stops speech. On a controller, hold the left trigger and press A, Y or B for the same three.

1. **Start-up:** you hear "Zelda 3 access ready, NVDA" (or the backend in use).
2. **Title:** after the intro you hear the title and "Press Start". Press Enter.
3. **File select** (vertical list, wraps): you hear "File select", then the first slot. Up and Down read "Slot n, empty" or "Slot n, name, hearts, deaths", then "Copy player", "Erase player". Pressing A on Copy or Erase with no saved players says there are none.
4. **Empty slot, then A, opens name entry:** you hear the slot number, the short instructions, and the key under the cursor.
5. **Naming grid:**
   - Left and Right move along a row. The row is 32 keys wide and wraps.
   - Up and Down change between the 4 rows and stop at the top and bottom.
   - Each key is spoken as "capital A", "lowercase a", "space", "cursor left", "cursor right" or "end".
   - A types the key into the heart's slot. You hear the key and the slot it went into: "capital L, slot 1."
   - Type a space over a letter: you hear "space over L, slot …".
   - A on "cursor left" or "cursor right": you hear "Slot n" (where the heart moved) and what's in it.
   - End: you hear the name spelled out, "Next slot n", and the key under the cursor.
   - Start with a blank name: you hear "The name is blank".
   - Start or END with a name: back to file select, where the new slot is read with its name.
6. **Choose the new slot:** the opening messages are read one page at a time. A moves to the next page, and the new page is read.
7. **Choice prompts** (vertical, Up and Down): the question is read with its options, then each option as the cursor moves.
8. **Select button in play:** the save menu question is read, then options as you move.
9. **Game over** (vertical, Up and Down, wraps): "Game over" then the highlighted option.
10. **End key anywhere:** repeats the current screen, cursor or dialogue page. In play it says indoors or outdoors and your health.
11. **Home:** repeats the last thing said.
12. **Left Ctrl:** stops speech. With NVDA, Ctrl also silences NVDA itself.

Repeat steps 1 to 4 with:

- `SpeechBackend = sapi`;
- no screen reader running (OneCore should be chosen automatically);
- Narrator running and `SpeechBackend = narrator`.

## Reaching later parts of the game

Upstream ships 13 reference saves, one after each chapter, in `saves/ref/`. To use them, uncomment these lines in `zelda3.ini` `[KeyMap]`:

```
LoadRef = 1,2,3,4,5,6,7,8,9,0,-,=,Backspace
ReplayRef = Ctrl+1,Ctrl+2,Ctrl+3,Ctrl+4,Ctrl+5,Ctrl+6,Ctrl+7,Ctrl+8,Ctrl+9,Ctrl+0,Ctrl+-,Ctrl+=,Ctrl+Backspace
```

Then press 1 to load chapter 1 (after Zelda's rescue) and so on up to Backspace for chapter 13. `SaveLoadSlot` (`src/zelda_rtl.c`) handles loading.

Rather than editing `zelda3.ini`, put test settings in a git-ignored file that includes it, and start the game with `build\Release\zelda3.exe --config zelda3.replay.ini`. The parser supports `!include` (`src/config.c:518`), and later settings override earlier ones. For example, `zelda3.replay.ini`:

```
!include zelda3.ini
[KeyMap]
ReplayRef = Ctrl+1
```

**Replays.** Ctrl+1 replays chapter 1 from power-on: the title, naming a player, the opening, the castle and the Sanctuary conversation, which ends in a choice (inferred: the save ends in the Sanctuary, room `0x12`, after Zelda's rescue, and messages 25 and 38 end in a choice). It lasts about 12 minutes, and the mod speaks throughout.

- **Turn off fast-forward first.** Replays start in fast-forward (`g_replay_turbo = true`, `src/main.c:59`), which skips most frames, so each announcement cuts off the one before it. Press T before Ctrl+1 to turn it off. Nothing is spoken to confirm it.
- **Back up your saves first.** The replay names its own player and saves it over `saves\sram.dat` (`ZeldaWriteSram`, `src/select_file.c:873`).
- **Your keys don't steer Link during a replay.** The mod keys still work. L stops the replay and hands control back to you, and control returns by itself when the replay ends.
- **Don't run a replay under the read-only check.** It freezes at the start of gameplay (see "Read-only check").

You can also make your own save states: F1 to F10 load and Shift+F1 to F10 save (`saves/save1.sav` and so on).
