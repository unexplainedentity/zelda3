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
| 2026-12-09 | Write guard (automated) | Self-test 8 of 8. Live run: the chapter 1 replay in fast-forward, plus End and Home, with `WriteGuard = 1`. Result: 48,466 mod calls checked, none changed game state. The replay's last spoken line is a conversation choice question with only one option (the Sanctuary, message id 24), and Home repeated it. |
| 2026-12-09 | Conversation choice (checklist 7), owner by ear | The chapter 1 replay at normal speed, with the owner taking control at the Sanctuary choice (message id 24). The question was read with only the highlighted option. Each Up or Down then read only the newly highlighted option. Confirmed by ear and in the speech log. The write guard was on: 46,894 mod calls, none changed game state. |
| 2026-12-09 | Dialogue during replays (owner) | Some text seemed not to be read. The log shows that every page of every message was spoken, with none skipped. But the recording advances pages 1 to 2 seconds apart, and each new page interrupts the last, so 27 of 48 pages were cut off (at about 25 characters a second). This only happens in replays: see "Replays". A future fix is noted in `docs/SPEECH_RULES.md`, "Open questions". |
| 2026-12-09 | SAPI run (`zelda3.sapi.ini`: `SpeechVoice = Zira`, `SpeechPitch = 30`), owner by ear | Everything but pitch worked as expected: start-up, file select with quick responses to Up and Down, name entry and erasing a player. Left Ctrl stopped speech, tested twice (checklist 12, on SAPI). Pitch was unconfirmed at first, because the owner didn't remember the normal pitch to compare with. |
| 2026-12-09 | `SpeechPitch` on SAPI, owner by ear | Runs at 30, 50 and 80 with Zira. Confirmed: pitch changes audibly on SAPI. |
| 2026-12-09 | OneCore run (`zelda3.onecore.ini`: `SpeechVoice = Mark`), owner by ear | Everything worked as expected: Mark's voice was used throughout; the naming keyboard; the copy and erase menus; Left Ctrl stopped speech. Confirmed. |
| 2026-12-09 | Left Ctrl with NVDA (checklist 12), owner by ear | It stopped speech, with nothing else affected, on Zelda's message in Link's house, in menus and during the attract story. With NVDA this can't show whether the mod or NVDA did the stopping, because Ctrl alone is also NVDA's own stop key (`docs/KEYS.md`). The mod's own stop was shown on SAPI and OneCore, where nothing else stops the voice. Confirmed. |
| 2026-12-09 | Attract story (module `0x14`), owner by ear, then the 08:45 session in the speech log | The owner couldn't tell whether parts of the story text were missed, or whether a whole block was read at once while the screen scrolled much more slowly. The log shows the second: all four story messages were spoken in full and in order, queued, with none cut off. They were `0x112` (542 characters), `0x113` (113), `0x114` (97) and `0x115` (59). `0x112` has no `[Waitkey]`, so the mod treats it as one page. It is spoken the moment it loads, while the screen takes 79 seconds to scroll it past 4 pictures. The message has 7 `[NextPic]` commands, but each is one palette fade (`PaletteFilterHistory`, `src/load_gfx.c`): one fades the first picture in, then three fade-out and fade-in pairs. The game has 4 story images (`kAttract_LegendGraphics_pointers`, `src/attract.c`). It also has 18 `[Scroll]` lines and 6 timed `[Wait]`s. At a typical screen reader rate, speech ends about halfway through. (Inferred: Left Ctrl during the story also drops the rest of the queued text.) The owner chose to split at the timed pauses (`docs/SPEECH_RULES.md`, "Decided"). This was implemented the same day: the dialogue check gives 397 of 397 with the part lengths checked. Retested by the owner the same day, twice, at two speech rates. Both logs show the 12 parts about 9 to 10 seconds apart through `0x112`, at nearly the same times in both runs, so the screen sets the pace, not the speech rate. The write guard checked 9,414 and 9,270 mod calls, and none changed game state. The owner then asked to compare the picture split, and maybe the line split, so all three became the `StorySplit` setting (`picture` for the next test). Then the owner heard all three, with the write guard on: `picture` at 10:20 (7 parts), `line` at 10:23 and 10:26 (31 parts each), and `pause` at 10:30 (12 parts). The guard checked 9,298 to 9,388 mod calls per run, and none changed game state. **Decision: `pause`, the default.** Confirmed. |
| 2026-12-09 | Narrator run (`zelda3.narrator.ini`), owner by ear, 4 sessions from 10:55 | Speech worked: the attract story (all 12 parts sent), the opening dialogue and the menus. The log note reads `speech backend: UIA; supports: screen reader, only when chosen, speak, output, stop`, so there is no braille and no is-speaking. Two problems. (1) **Ctrl said "Prism speech, custom".** Prism's UIA stop raises an empty notification from its "Prism Speech" element (control type Custom), and Narrator announces the element. Fixed the same day: with Narrator, the mod's stop does nothing, and Narrator's own Ctrl silences it. **Awaiting a retest.** (2) **Alt+F4 did not close the game**, with or without the story playing. The owner closed it from the PowerShell window. Alt+F4 works with NVDA. None of the 4 sessions has a write guard summary, which `Access_Shutdown` logs before anything else is shut down (`src/main.c:511`). So the game never received a quit; it didn't hang while closing. No write guard alarm was logged either. Cause not found. (Inferred: Prism's UIA backend creates a popup window on its own thread, owned by the game window, and a cross-thread owner relationship attaches the two threads' input queues. Narrator itself is the other suspect.) Automated check at 11:15, with NVDA running and no Narrator: a script started the game, checked that the game window had focus, then sent Alt+F4. Control (normal settings, NVDA backend): closed, 457 mod calls, none changed game state. Narrator backend (`speech backend: UIA` in the log): **also closed**, 493 mod calls, none changed game state. So Prism's popup window alone doesn't block Alt+F4; the problem needs Narrator running. Next, by the owner: Narrator running with `SpeechBackend = onecore`. If Alt+F4 fails there too, it is Narrator with this window, whatever the mod does. If it works, it is Narrator together with Prism's UIA backend. |
| 2026-12-09 | Narrator run 2, owner by ear (14:15 to 14:21 sessions) | (1) Narrator running, `zelda3.onecore.ini`: **Alt+F4 still did not close the game**, and the same again afterwards with `zelda3.narrator.ini`. No session has a write guard summary. So the cause is Narrator with the game window, not Prism's UIA backend. Closing from PowerShell worked. (2) **Ctrl with Narrator: fixed.** No extra speech; it silenced Narrator mid-sentence. Confirmed. Cause of (1), from SDL 2.32's source (`WIN_WindowProc`, `src/video/windows/SDL_windowsevents.c`): SDL handles Alt+F4 itself. It closes the window only if its own key state has Alt down when F4 arrives, and it doesn't pass the key on to Windows, so Windows' own Alt+F4 never runs. (Inferred: under Narrator, SDL doesn't register the Alt press. SDL drops an Alt key message that carries no scan code (`WindowsScanCodeToSDLScanCode` falls back to scan-code table entry 0, which is "unknown"), and keys sent by virtual key code alone arrive that way: the game ignored .NET `SendKeys` input in earlier automated runs for this reason.) Fix written: `win_hook.c` quits on Alt+F4 using Windows' own Alt flag on the F4 message, and the `LogKeys` setting notes what each key message carries. **Awaiting a retest.** |
| 2026-12-09 | Alt+F4 fix (automated, 14:49), NVDA running, no Narrator, `LogKeys = 1` | A script started the game, checked that its window had focus, and sent Alt+F4 with `keybd_event`. (1) Normal Alt+F4: closed. The key log shows SDL had Alt down when F4 arrived, and the note reads `Alt+F4: closing (SDL also saw Alt)`. 458 mod calls, none changed game state. (2) Alt sent with scan code 0, imitating the suspected Narrator behaviour: **closed**. The Alt message arrived with `scan 00`; Windows had Alt held, but SDL didn't (`SDL no` on the F4 line), so SDL's own test would have failed. The note reads `Alt+F4: closing (SDL missed the Alt press)`. 495 mod calls, none changed game state. The fix works in the suspected case; the owner's run under Narrator decides whether that is the real cause. |
| 2026-12-09 | Alt+F4 under Narrator, owner (14:54 session, `zelda3.narrator.ini` with `LogKeys = 1`) | **Alt+F4 closed the game. Fixed and confirmed.** The key log confirms the cause. Alt reached the game window with `scan 00` and `extra info 1000`, while Windows had Alt held. SDL never registered it (`SDL no` on the F4 line), and the note reads `Alt+F4: closing (SDL missed the Alt press)`. The write guard checked 414 mod calls, and none changed game state. (Inferred: the nonzero extra info marks the Alt press as sent again by a program, here Narrator, rather than by the keyboard.) Consequence: under Narrator, SDL doesn't see Alt at all, so an Alt combination reaches the game as the bare key. Alt+F4's F4 is the load-state-4 key (`docs/KEYS.md`; nothing happens without `saves/save4.sav`), and Alt+Enter would act as Enter. Whether Narrator does the same to Ctrl or Shift is untested. |
| 2026-12-09 | Alt on key events (automated, 15:01), NVDA running, no Narrator, `LogKeys = 1` | Fix 2 (`docs/ARCHITECTURE.md`, "Alt+F4, Alt and the key log"): the event filter adds Alt to a key event when Windows has Alt held and SDL doesn't. A script started the game, and with its window focused sent Alt+Enter, Alt+Enter again, then Alt+F4, checking the window's size against the screen after each. (A) Normal Alt: windowed, then fullscreen, then windowed, then closed. SDL saw Alt every time, and the filter added nothing. 690 mod calls, none changed game state. (B) Alt with scan code 0, as Narrator sends it: **the same result**. SDL missed Alt each time, and the key log shows `Alt added (SDL missed it)` on each Enter press and release, and on F4. The game stayed in mode `0x00` (intro), so Enter never reached the game as Start, and F4 carried Alt, so it matched no command (not load state 4). 724 mod calls, none changed game state. **Awaiting the owner's check under Narrator.** |
| 2026-12-09 | Alt+Enter and Alt+F4 under Narrator, owner (15:04 session, `zelda3.narrator.ini` with `LogKeys = 1`) | Alt+Enter twice, then Alt+F4. **Fixed and confirmed.** Each Alt press arrived as in the 14:54 session: `scan 00`, `extra info 1000`, and SDL didn't see it. The filter added Alt to each Enter press and release (`Alt added (SDL missed it)`), the game stayed in mode `0x00` (intro), so Enter never acted as Start, and Alt+F4 closed the game, with F4 carrying Alt. The log can't show the window size; the same path switched fullscreen on and off in the automated check at 15:01. Also seen: each Alt release arrived normally (`scan 38`, extra info 0). Only the press is re-sent. The write guard checked 1,217 mod calls, and none changed game state. |
| 2026-12-09 | Fullscreen under Narrator, with screenshots (automated, 15:09), at the owner's request | Narrator running, `zelda3.narrator.ini`. A script sent Alt+Enter, Alt+Enter, then Alt+F4 with `keybd_event`, and took a whole-screen screenshot and the window's size before and after each Alt+Enter. Narrator re-sent the script's Alt press just as it does a real one (`scan 00`, `extra info 1000`), so this ran through the real Narrator path, and the filter added Alt each time. Before: a window with its title bar, and the taskbar showing (1944 by 1068 at -12,-12: maximized on a 1920 by 1080 screen). After the first Alt+Enter: the game covers the whole screen, with no title bar or taskbar (1920 by 1080 at 0,0). After the second: the window and taskbar are back, at the same size. Alt+F4 then closed the game. The write guard checked 766 mod calls, and none changed game state. **Fullscreen confirmed under Narrator.** Also seen in the screenshots: Narrator's blue focus box covers only the upper left part of the screen, not the game window. (Inferred: it outlines the "Prism Speech" element or a stale size; it matters only to someone watching the screen.) |
| 2026-12-09 | Left and Right Shift under Narrator and NVDA, owner (15:15 and 15:16 sessions, `LogKeys = 1`) | The key log now also notes each key event as SDL passes it to the game (`SDL key down Right Shift; modifiers: right Shift`). The owner pressed Left Shift, Right Shift, then Alt+F4, first under Narrator (`zelda3.narrator.ini`), then under NVDA (`zelda3.keys.ini`). **Under both, Shift arrived untouched**: Left Shift with scan code `2A` and Right Shift with `36`, extra info 0. The game got `Left Shift` and `Right Shift` as separate keys, so Right Shift, the SNES Select button, reaches the game under both screen readers. Narrator re-sends only Alt: in the same session its Alt press again had `scan 00` and `extra info 1000`, and the filter added Alt to F4. Under NVDA, Alt arrived normally (`scan 38`) and SDL saw it. Both runs closed with Alt+F4, with 1,065 and 1,090 mod calls checked and none changing game state. Confirmed. |
| 2026-12-09 | Left and Right Ctrl under Narrator, owner (15:21 session, `zelda3.narrator.ini`, `LogKeys = 1`) | Left Ctrl, Right Ctrl, Left Ctrl+B, Right Ctrl+B, then Alt+F4. B is unbound, so the combinations change nothing. **Ctrl arrived untouched**: Left Ctrl with scan code `1D`, Right Ctrl with `1D extended`, extra info 0. The game got `Left Ctrl` and `Right Ctrl` as separate keys, and B arrived with `modifiers: left Ctrl`, then `right Ctrl`. So Ctrl combinations such as Ctrl+R (reset) work under Narrator. At 15:21:42, 21 seconds after start, the game moved to mode `0x14` (the attract story). That is the intro's own timer: Ctrl and B are not game buttons. Alt was re-sent again (`scan 00`, `extra info 1000`), and Alt+F4 closed the game. The write guard checked 1,537 mod calls, and none changed game state. **Of Alt, Ctrl and Shift, Narrator re-sends only Alt.** Confirmed. |
| 2026-12-09 | Ctrl+R (reset) under Narrator, owner (15:24 session, `zelda3.narrator.ini`) | The owner loaded a save and played, then pressed Left Ctrl+R. The game got `R` with `modifiers: left Ctrl` and went straight from the dungeon (mode `0x07`) back to the intro (mode `0x00`). The game closed normally, and the write guard checked 4,336 mod calls, none changing game state. Confirmed by the owner. |
| 2026-12-09 | Pitch, rate and volume on OneCore, owner by ear (15:51 session, `zelda3.onecore.ini`) | Mark's voice with `SpeechPitch = 20`, `SpeechRate = 70` and `SpeechVolume = 50`; the defaults are 50, 50 and 100. Before the run, `--access-speech-info` with the same file reported OneCore at rate 0.70, volume 0.50 and pitch 0.20. **Pitch and rate were clearly heard: deeper and faster. Volume at 50 was not clearly quieter**, so it is being retested at 20. No setting logged an error. Alt+F4 closed the game, and the write guard checked 1,543 mod calls, none changing game state. Pitch and rate confirmed. |
| 2026-12-09 | Volume on OneCore, owner by ear (15:52 session, `zelda3.onecore.ini`) | The same file with `SpeechVolume = 20`, changed at 15:52:16, before the session. `--access-speech-info` reported volume 0.20. **Clearly quieter.** Alt+F4 closed the game, and the write guard checked 1,465 mod calls, none changing game state. With the run above, pitch, rate and volume are all confirmed on OneCore. (At 50, the change was too small to judge by ear next to the game's music.) Confirmed. |
| 2026-12-09 | `SpeechOutput = speech` with NVDA, owner by ear (16:01 session, `zelda3.speech.ini`) | Speech only, through `prism_backend_speak()` rather than `prism_backend_output()`. Before the run, `--access-speech-info` with the file gave `Backend: NVDA`, `Output: speech only`. The owner heard the ready message, the attract story (mode `0x14`), and file select with Up and Down, and tried Left Ctrl, Home and End. **Everything read normally.** 18 lines were spoken. Alt+F4 closed the game, and the write guard checked 10,017 mod calls, none changing game state. No braille display was connected, so "nothing goes to braille" is untested. Speech confirmed. |
| 2026-12-09 | `SpeechBackend = clipboard`, owner with NVDA (16:05 and 16:06 sessions, `zelda3.clipboard.ini`) | Each line is copied to the clipboard instead of spoken, and the owner read the clipboard with NVDA+C. The backend note reads `speech backend: Clipboard; supports: only when chosen, speak, output`. Session 1 (16:05): file select, with Down and End; 10 lines sent. Session 2 (16:06): the ready message, then the attract story. The 12 story parts were sent between 16:07:10 and 16:09:10, as the crawl reached each one, as with speech. **NVDA+C read the ready message and each story part.** Both closed with Alt+F4, with 3,217 and 9,620 mod calls checked and none changing game state. Confirmed. |
| 2026-12-09 | `SpeechBackend = none`, owner with NVDA (16:14 session, `zelda3.none.ini`) | The backend note reads `speech backend: No Speech`. The owner went from file select into a saved game, indoors (mode `0x07`), with text boxes (mode `0x0E`). Then Ctrl+R (reset) back to the intro, the attract story, file select again, and Alt+F4. **Nothing was spoken.** The log shows the mod still followed every screen: 28 lines sent to the silent backend, and every mode change noted. The write guard checked 13,857 mod calls, and none changed game state. Confirmed. |
| 2026-12-09 | Game over (checklist 9), owner by ear (16:25 session, `zelda3.replay.ini`) | The saves were backed up first. The chapter 1 replay at normal speed entered the castle (mode `0x06`, then `0x07`) at 16:29:58. The owner pressed L to take control and let the soldiers hit Link. Game over (mode `0x12`) came at 16:30:34. The mod said "Game over" with the highlighted option, then read each option as Down moved through all three. After the last, Down wrapped to the first, and the owner went round a second time. An option that continues was chosen at 16:31:03 (mode `0x05`, then `0x07`). `saves\sram.dat` was last written at 16:28:09, when the replay named its player, so the choice didn't save. Alt+F4 closed the game, and the write guard checked 22,093 mod calls, none changing game state. **Confirmed.** |
| — | **Still to test:** nothing by ear on this computer. **Untestable here:** braille output, and the other screen readers. These are checked only by `--access-speech-info`. | Not yet tested |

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
- Messages with timed `[Wait]`s also carry `{parts …}`, and the message with `[NextPic]` carries `{pics …}`. These are the lengths of each part of self-advancing text, by pause and by picture (`docs/TEXT_SYSTEM.md`, "Pages"). The script works them out independently from `dialogue.txt`, so a wrong split shows up as a mismatch. The messages concerned are 31 and 274–277 (`0x112`–`0x115`); only 274 has pictures. Line parts are the lines themselves, which the page text already checks.
- Both tools print only ids and counts. The dump file contains game text, so keep it outside the repo.

### Naming keyboard

```
build\Release\zelda3.exe --access-dump-naming
```

Prints what is spoken for every cell of the 4 × 32 grid, row by row, with totals. Expect 52 letters, 10 digits, 10 symbols, 12 control cells and 44 blank cells.

Last run: 2026-12-09, 397/397 messages and 34/34 choices.

### Write guard

The write guard checks hard rule 1 during play (`docs/ARCHITECTURE.md`, "Write guard"). It is on in `zelda3.ini` during development (`WriteGuard = 1`), so every play session and replay is also a check.

**Self-test**, after changing `src/access/write_guard.c`:

```
build\Release\zelda3.exe --access-test-write-guard
```

It runs the real checking code on a mod-owned buffer, never on game memory. Expect `Write guard self-test: 8 of 8 checks passed` and exit code 0. Its simulated detections print report lines and a `[speech]` alert, which is expected.

Last run: 2026-12-09, 8 of 8. Live: the chapter 1 replay in fast-forward checked 48,466 mod calls, and a 13-minute session at normal speed with the owner's own key presses checked 46,894. None changed game state.

**After a play session:**

1. Close the game normally, with Alt+F4 or the window's close button. The summary is written at shutdown, so a killed process leaves none.
2. Look in `access_speech.log` for the session's notes starting `# write guard`:
   - `# write guard on: …` at start-up means the guard ran.
   - `# write guard: checked N mod calls; none changed game state` at the end is a pass.
   - Any `# write guard: <entry point> changed <region>, …` line is a rule 1 failure. It names the address and the old and new values. You'll also have heard "Write guard: the mod changed game memory" once.

### Speech backends

```
build\Release\zelda3.exe --access-speech-info
```

Prints, without speaking, which backend `SpeechBackend = auto` would choose. Then, for each `SpeechBackend` value, it prints whether that backend starts, what it supports, its current rate, volume and pitch on the 0 to 100 scale, and its voices (`Speech_PrintBackendInfo`, `src/access/speech.c`). No game window opens.

Last run: 2026-12-09, on the owner's PC with NVDA running.

- **auto** chose NVDA.
- **nvda:** speak, braille, output, stop and is-speaking. It has no rate, volume or voice control, by design: screen readers keep their own settings.
- **jaws, zdsr, zoomtext, systemaccess, pctalker, sensereader, boypcreader, windoweyes:** each loads in Prism and reports "Backend not available", because none is installed. Nobody on the project can test them, so they rely on Prism.
- **clipboard:** speak and output only, and used only when chosen.
- **none** (Prism's "No Speech"): accepts everything and outputs nothing. It's used only when chosen.
- **onecore and sapi:** both support stop, pause, rate, volume, pitch and voice choice. Each reported rate 50, volume 100 and pitch 50, so 50 is normal speed. OneCore has 3 voices: David (current), Zira and Mark. SAPI has 2: David Desktop (current) and Zira Desktop.
- **narrator** (Prism's UIA backend): "Invalid parameter". This is expected, because the tool opens no window and this backend needs one. Test Narrator in the game.

Then the tool starts speech the way the game does, with the ini file's `SpeechBackend`, `SpeechOutput`, `SpeechVoice`, `SpeechRate`, `SpeechVolume` and `SpeechPitch`. It is still silent: it sends nothing to speech or braille. It prints the backend, the voice, the levels and the output that resulted, and what start-up would add to the ready message. Use it with `--config`, for example `build\Release\zelda3.exe --config zelda3.sapi.ini --access-speech-info`.

Last run of the settings: 2026-12-09, with temporary configs.

- sapi, `SpeechVoice = zira`, rate 70, pitch 30: Zira Desktop, with rate 70, volume 100 and pitch 30.
- onecore, `SpeechVoice = Mark`, volume 80, pitch 60: Mark, with rate 50, volume 80 and pitch 60.
- sapi, `SpeechVoice = Zora`: David Desktop. The note lists the SAPI voices, and start-up adds "Voice Zora not found, using the default voice."
- auto with NVDA running, `SpeechVoice = Zira`, pitch 20: NVDA, with nothing changed.
- auto with NVDA, and `SpeechOutput` set to `both`, `braille`, then `speech`: "speech and braille", "braille only", then "speech only".
- sapi with `SpeechOutput = braille`: speech is used, and start-up adds "Braille is not available with SAPI, using speech."
- `SpeechBackend = zoomtext` (not installed): NVDA is used, and start-up adds "ZoomText is not available."
- `SpeechBackend = foo`: NVDA is used, and start-up adds "Unknown speech backend foo."
- none with `SpeechVoice = Zira`: No Speech, with no voice note and nothing added. The voice settings apply only to OneCore and SAPI.
- clipboard: the Clipboard backend, with nothing added.
- `SpeechOutput = brail` (a typo): upstream's parser prints `Can't parse 'SpeechOutput'` in the console only, and `both` is used. Every ini setting behaves like this.

These are the values Prism reports back. Whether each one is heard is part of the by-ear backend runs.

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
- **So during gameplay, rule 1 is checked by the write guard** (see "Write guard" above) rather than by this tool.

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
13. **Attract story:** start the game and press nothing at the title for about 20 seconds. The story plays by itself for about 2 minutes (2 min 8 s in the 08:45 session), then the title returns. Its text is read in parts, each as it starts printing on screen, with gaps while the screen catches up. `StorySplit` chooses the parts:
    - `picture`: 4 parts for the first scene, one per picture, then each later scene whole;
    - `pause`: 7 + 2 + 2 + 1 parts of about a sentence;
    - `line`: one line at a time.

    In the speech log, the parts come spread out over the story, not in 4 bursts. Press Start or B to skip it.

Repeat steps 1 to 4 with:

- `SpeechBackend = sapi`;
- no screen reader running (OneCore should be chosen automatically);
- Narrator running and `SpeechBackend = narrator`;
- `SpeechBackend = sapi`, then `onecore`, each with `SpeechVoice = Zira` and `SpeechPitch = 30`. You should hear Zira, lower than her normal pitch.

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

**Replays.** Ctrl+1 replays chapter 1 from power-on: the title, naming a player, the opening, the castle and the Sanctuary conversation, which ends in a choice (message id 24). It lasts about 12 minutes, and the mod speaks throughout. The recording seems to end with that choice open: in a fast-forward run on 2026-12-09 the question was the last thing spoken and nothing followed. So it is an easy way to reach a conversation choice, and L is probably not needed.

- **Turn off fast-forward first.** Replays start in fast-forward (`g_replay_turbo = true`, `src/main.c:59`), which skips most frames, so each announcement cuts off the one before it. Press T before Ctrl+1 to turn it off. Nothing is spoken to confirm it.
- **Back up your saves first.** The replay names its own player and saves it over `saves\sram.dat` (`ZeldaWriteSram`, `src/select_file.c:873`). `ZeldaWriteSram` (`src/zelda_rtl.c:881`) first renames the old file to `saves\sram.bak`, but on Windows `rename` fails when `sram.bak` already exists, and the result isn't checked. So `sram.bak` keeps the first backup ever made, and each later save simply overwrites `sram.dat` (seen 2026-12-09: `sram.bak` still dated 2026-12-07 after the replay saved). Copy `sram.dat` yourself, under a name ending in `.sav` so git ignores it.
- **Your keys don't steer Link during a replay.** The mod keys still work. L stops the replay and hands control back to you, and control returns by itself when the replay ends.
- **Most dialogue is cut off in a replay.** The recording presses A as soon as each page has printed, often 1 to 2 seconds apart, and each new page interrupts the one before (`docs/SPEECH_RULES.md`). Every page is still spoken, so the speech log has all of it. In live play you choose when to press A.
- **Don't run a replay under the read-only check.** It freezes at the start of gameplay (see "Read-only check").

You can also make your own save states: F1 to F10 load and Shift+F1 to F10 save (`saves/save1.sav` and so on).
