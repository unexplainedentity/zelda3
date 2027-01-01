# Mod architecture

This document describes how the accessibility mod is built into the zelda3 port: where its code lives, how it hooks the game, how speech works, its settings, and the rules every module follows. Upstream line references are to commit `45a149d8`.

## One process, compiled in

The port is C source, so the mod is compiled into the same `zelda3.exe`. It reads game state directly from `g_ram` and save RAM, speaks through the Prism library (`prism.dll`), and later plays its own sounds through SDL.

## Code layout

| Path | Role |
|---|---|
| `src/access/access.c`, `access.h` | Entry points called from upstream code: `Access_Init`, `Access_Tick`, `Access_Shutdown`, command handlers, and the event hooks (`Access_OnMessageLoaded`, `Access_OnWaitkeyPassed`). Owns per-screen state and decides what to say. |
| `src/access/speech.c`, `speech.h` | The only file that includes `prism.h`. Backend selection, speaking, repeat, stop, reconnection, the speech log. |
| `src/access/text_decode.c`, `text_decode.h` | Dialogue alphabet → UTF-8, glyph words, page and line splitting, name decoding. |
| `src/access/write_guard.c`, `write_guard.h` | The write guard: checks hard rule 1 around every mod entry point (see "Write guard"). |
| `src/access/screens_items.c`, `screens_items.h` | The item menu (Start in play): `ItemMenu_Tick`, called by `Access_Tick` while module `0x0E` submodule 1 runs, and `ItemMenu_Describe` for the describe key. |
| `src/access/pickups.c`, `pickups.h` | Pickups the game shows without a message (rupees, bombs, arrows, hearts, magic jars, fairies, small keys, boss heart containers): the hooks `Access_OnAbsorb`, `Access_OnItemReceipt` and `Access_OnRupeeTile` note them, and `Pickups_Tick`, called by `Access_Tick`, speaks them (`docs/SPEECH_RULES.md`, "Pickups"). |
| `src/access/status.c`, `status.h` | The HUD keys (`AccLife`, `AccRupees`, `AccItem`, `AccAmmo`): `Status_SayLife` and the rest read the top-of-screen display, mirroring how `src/hud.c` draws it (`docs/SPEECH_RULES.md`, "HUD keys"). `Status_Tick`, called by `Access_Tick`, speaks the countdowns and the dungeon floor label. The Y item's name comes from `ItemMenu_AddHudItem` in `screens_items.c`. |
| `src/access/shops.c`, `shops.h` | Shops: `Shops_Tick`, called by `Access_Tick`, says the items for sale once per visit and each item as Link comes within reach of A, from the shop sprites (`docs/SPEECH_RULES.md`, "Shops"). |
| `src/access/archery.c`, `archery.h` | The Dark World archery game: `Archery_Tick`, called by `Access_Tick`, says what each arrow hit, from the arrow's own slot as it lands, and `Archery_ShotsLeft` gives `Status_SayAmmo` the shots left (`docs/SPEECH_RULES.md`, "Archery game"). |
| `src/access/digging.c`, `digging.h` | The Dark World digging game: `Digging_Tick`, called by `Access_Tick`, says each treasure and its side as it flies out, and digs that fail (`docs/SPEECH_RULES.md`, "Digging game"). |
| `src/access/credits.c`, `credits.h` | The ending: `Credits_Tick`, called by `Access_Tick`, says each scene's caption, each line of the credits as it scrolls in, and "The End", decoded from the game's tables; `Credits_Describe` gives the describe key everything on screen (`docs/SPEECH_RULES.md`, "The ending"). |
| `src/access/dungeon_map.c`, `dungeon_map.h` | The dungeon map (X in a dungeon): puts each floor together from the game's tables as the game draws it, reads the rooms and openings from the tiles in video memory, and moves a cursor over them. `DungeonMap_Tick`, called by `Access_Tick` while the map is open, the commands for the overview, the floors and the describe key, and `DungeonMap_FilterInput`, which keeps the directions, L and R from the game while the map is open (`docs/SPEECH_RULES.md`, "Dungeon map"). |
| `src/access/map_place.c`, `map_place.h` | The Light World's map: `MapPlace_LightWorld` gives the words for a position, from a 32 by 32 grid over the map picture. `access.c` says them for Link on the flute map (`docs/SPEECH_RULES.md`, "Flute map"). |
| `src/access/nav_scan.c`, `nav_scan.h` | What is around Link: in view, and in the whole area or room (`docs/NAVIGATION_DATA.md`) |
| `src/access/pathfinder.c`, `pathfinder.h`, `route.c`, `route.h` | The pathfinder: `Pathfinder_Tick`, called by `Access_Tick`, keeps the list and the beacon; `numbers.c` gives each thing in the list a number that stays its own; `route.c` finds the way, and `path_log.c` writes the beacon log (`docs/PATHFINDING.md`) |
| `src/access/bump.c`, `bump.h` | The sound of walking into something solid: `Bump_Tick`, called by `Access_Tick` after `Pathfinder_Tick` (`docs/NAVIGATION_SOUNDS.md`, "Bumps") |
| `src/access/touch.c`, `touch.h` | Says what he walked into; `Touch_Bumped` is called by `bump.c` |
| `src/access/artwork.c`, `artwork.h`, `artwork_table.h` | What a room's background shows at a place, "Table" or "Railing": `Artwork_Name`, by the drawn tile. The table is made by `tools/artwork/` (`docs/ARTWORK_NAMES.md`) |
| `src/access/cues.c`, `cues.h`, `cue_bank.c`, `cue_bank.h` | The mod's own sound device and mixer, and the sounds, made at start-up from the player's game data and the files in `sounds\` (`docs/AUDIO.md`, section 8). |
| `src/access/screens_*.c` | One file per screen family. `screens_items.c` is the first; the others (file select, naming, dialogue) move out of `access.c` when it grows too large. |
| `[Accessibility]` ini section | Parsed by `AccessConfig_Handle` in `src/access/access.c`. A separate `access_config.c` is planned only if the settings grow. |
| `CMakeLists.txt` | Build; globs `src/access/*.c`. |

Upstream files are changed as little as possible. Every change is marked `// ACCESS:` in the code and listed in `docs/UPSTREAM_PATCHES.md`.

## Hook points

| When | Where (upstream) | Mod call |
|---|---|---|
| Start-up, after the window and gamepads exist | `main()` in `src/main.c`, before the main loop | `Access_Init()` |
| Every game frame, after the frame ran, outside `g_audio_mutex` | `main()` in `src/main.c`, after `ZeldaRunFrame` | `Access_Tick()` |
| Every game frame, just before it runs | `main()` in `src/main.c`, before `ZeldaRunFrame` | `Access_FilterInput(inputs)` (`docs/INPUT.md` section 5) |
| Every loop pass while paused | the `g_paused` branch in `main()` | `Access_Tick()` (sees no state change; handles speech housekeeping) |
| Shutdown | end of `main()` | `Access_Shutdown()` |
| A message was expanded | end of `Text_LoadCharacterBuffer()` in `src/messaging.c` | `Access_OnMessageLoaded(state_at_entry)` |
| Dialogue passed a `[Waitkey]` | `kTextCmd_Waitkey` case of `RenderText_Draw_MessageCharacters()` | `Access_OnWaitkeyPassed()` |
| Link touched a rupee, heart, bomb, arrows, magic jar, fairy or key in the world | top of `Sprite_HandleAbsorptionByPlayer(k)` in `src/sprite.c` | `Access_OnAbsorb(k)` |
| Link walked over a rupee set in a rupee floor (floor tiles, not sprites) | top of `Dungeon_DeleteRupeeTile()` in `src/dungeon.c` | `Access_OnRupeeTile()` |
| An item reached the point where its message would show (chests, boss heart containers; never shop purchases, which end earlier) | label `endif_6` in `Ancilla22_ItemReceipt()` in `src/ancilla.c`, before the shop-room check | `Access_OnItemReceipt(item, step)` (step 2: not held up) |
| Mod commands | `HandleCommand_Locked()` in `src/main.c` | `Access_Command(cmd)` |
| Settings | `GetIniSection` / `HandleIniConfig` in `src/config.c` | `AccessConfig_Handle(key, value)` |

Most screens need no hook: `Access_Tick` compares the variables it cares about with their values on the previous frame and speaks only on change. Hooks are added only where polling cannot see an event (a message loading and then being replaced within one frame, a page break).

Event hooks run inside the game frame, under `g_audio_mutex`. They only copy what they need into mod state. The dialogue hooks speak at once through `Speech_Say`, which does not touch game state; the pickup hooks only note the pickup, and `Access_Tick` speaks it after the frame, outside the lock. Pickups can't be polled reliably: an item vanishing from a sprite slot looks the same whether Link took it or it faded out, so they get hooks.

## Hard rules

1. **Never write game memory.** No writes to `g_ram`, `g_zenv.sram`, VRAM or any game variable, and no calls to game functions that write them. Replays, snapshots and the ROM-comparison mode (`zelda_cpu_infra.c`, checked in `ZeldaRunFrame`, `src/zelda_rtl.c`) depend on the game running identically with and without the mod. Many of the game's helpers write as they work: `GetTileAttribute` (`src/sprite.c`) stores its result in `sprite_tiletype`, and `TileDetect_Movement_Y` (`src/tile_detect.c`) resets Link's collision state. So read the game's tables directly instead of calling its functions. The write guard (below) checks this rule during play.
2. **No allocation or string building per frame** unless something is going to be spoken.
3. **One thread.** All Prism calls happen on the main thread (Prism backends are not thread-safe). Prism's availability callback only sets an atomic flag.
4. **Read the source of truth**: game RAM, save RAM and the game's own tables, not pixels.
5. **The mod can be switched off**: `[Accessibility] Enabled = 0` makes every entry point return immediately, and the game must then behave exactly like upstream.

## Speech (`speech.c`)

- At start-up `Speech_Init()` creates a Prism context and a backend:
  - `SpeechBackend = auto` → `AutoBackend()`: a running screen reader that `prism_registry_create_best()` finds (NVDA, JAWS and so on), else Narrator if it is running, else Prism's Windows voice (OneCore, else SAPI). With both NVDA and Narrator running, NVDA is used.
    - Prism never picks Narrator by itself: it marks its UIA backend `PRISM_BACKEND_REQUIRES_EXPLICIT_SELECTION` (Prism 0.18.4 `include/prism.h:330`). The owner decided (2026-12-10) that `auto` should choose Narrator when it runs, as it does NVDA or JAWS, so the mod checks for Narrator itself (built 2026-12-11).
    - **The Narrator watch:** a thread in `speech.c` (`NarratorWatch`) looks for a process named `Narrator.exe` once a second. When that changes, it sets the same flag as Prism's availability thread, and the main thread chooses again on its next tick. It never speaks (hard rule 3), and it costs the game's frames nothing. It is needed because Prism's UIA backend starts and "speaks" without Narrator, so nothing reports a line that no one heard. When Narrator stops mid-game, the mod moves to the next choice; when it starts, back to Narrator. **Known and minor (2026-12-29, not fixed):** in the first second or so after Narrator stops, a line can go unheard. (1) Until the watch's next look, up to a second, lines still go to Prism's UIA backend, which reports no error. (2) The mod then chooses twice, about a second apart, on all five changes in the owner's session, and choosing frees the voice in use, which cuts off a line being spoken (inferred from `SelectBackend`). With a stand-in process instead of real Narrator (2026-12-11) it chose once, so the other request is probably Prism's availability callback, which does seem to fire for real Narrator (inferred). A fix for (2): keep the backend when the choice would be the same.
    - Through Narrator there is no braille and no is-speaking, and the mod's voice settings don't apply.
    - The ready message and the log name it "Narrator", the setting's name, not Prism's "UIA" (`Speech_BackendName()`). The log note reads `# speech backend: Narrator (Prism's UIA); supports: …`.
  - Any other value is looked up in `kBackends` (`src/access/speech.c`), the one table of names, which `--access-speech-info` also walks. The names cover screen readers (`nvda`, `jaws`, `narrator`, `zdsr`, `zoomtext`, `systemaccess`, `pctalker`, `sensereader`, `boypcreader`, `windoweyes`), Windows voices (`onecore`, `sapi`), and `clipboard` and `none`. Each is Prism's backend of that name; `uia` is still accepted for `narrator`.
  - `narrator` → Prism's UIA backend, the only way to reach Narrator; it needs the game window to be visible when it starts. If Narrator isn't running, start-up adds "Narrator is not running." and `auto` is used until it starts (2026-12-11; before, the UIA backend started anyway and nothing was heard). It speaks through UI Automation notifications: interrupting ones use `NotificationProcessing_ImportantMostRecent`, queued ones `NotificationProcessing_All`. They are raised from an invisible "Prism Speech" element in a popup window, which Prism's own thread creates, owned by the game window (Prism 0.18.4 `source/backends/uia.cpp`).
  - With Narrator, whether chosen by name or by `auto`, `Speech_Stop` does nothing. Prism stops by raising an empty notification, which Narrator announces as "Prism speech, custom", and Ctrl, the default stop key, already silences Narrator.
  - With Narrator running, whatever the backend, SDL's own Alt+F4 did nothing. See "Alt+F4, Alt and the key log".
  - If the chosen backend does not start, `auto` is used. While on that fallback, every availability change chooses again, so a screen reader started after the game is picked up. So does every change the Narrator watch reports while on Narrator.
- Each time a backend is chosen, a note in the console and the speech log names it and lists what it supports, for example `# speech backend: SAPI; supports: speech engine, speak, output, stop, …`. This shows, in text, whether a backend can stop or interrupt speech.
- **Start-up problems** are added to the ready message, so the player hears them, and logged as notes (`AddProblem()`, `Speech_StartupProblem()`): an unknown `SpeechBackend` name, a chosen backend that is not available ("ZoomText is not available."), braille asked for on a backend without it, and a voice that was not found.
- Each time a backend is chosen, `ApplyVoiceSettings()` applies the voice settings, but only to a backend Prism marks as a speech engine (OneCore, SAPI). Screen readers keep their own settings, and `clipboard` and `none` have none to change:
  - The voice comes first (`SelectVoice()`): the first voice whose name contains `SpeechVoice`, ignoring case.
  - Then rate, volume and pitch: the 0 to 100 settings become Prism's 0.0 to 1.0.
  - Each result goes to the console and the speech log as a note, for example `# voice: Microsoft Zira Desktop - English (United States)`. If no voice matches, the note lists the backend's voices, and the start-up message adds "Voice … not found, using the default voice." (`Speech_StartupProblem()`).
- `Speech_Say(text, flags)` → `Output()`, which follows `SpeechOutput`:
  - `both` → `prism_backend_output()`: speech, plus braille where the backend has it.
  - `speech` → `prism_backend_speak()`.
  - `braille` → `prism_backend_braille()`, if the backend has braille. Otherwise it speaks, as with `both`.
  - `kSpeech_Interrupt` cancels what is speaking. A braille display shows the newest line either way.
- The last spoken text is kept for `Speech_RepeatLast()`.
- If an output call returns `PRISM_ERROR_BACKEND_NOT_AVAILABLE` or `NOT_INITIALIZED`, or the availability callback fires (for example NVDA was restarted), the backend is freed and re-chosen on the next tick, and the text is retried once.
- Every spoken line is printed to the console and, with `LogSpeech = 1`, appended to `access_speech.log` next to `zelda3.ini` (gitignored; it contains game text).

## Write guard (`write_guard.c`)

The write guard checks hard rule 1 while the game runs. It is the only check that works during gameplay, because upstream's ROM comparison freezes as gameplay starts (`docs/TESTING.md`, "Read-only check").

- **When:** every mod entry point called by the game is bracketed by `WriteGuard_Begin()` and `WriteGuard_End(name)`. These are `Access_Init`, `Access_Tick` (each frame, and while paused), `Access_Command`, `Access_OnMessageLoaded`, `Access_OnWaitkeyPassed`, `Access_OnAbsorb`, `Access_OnItemReceipt` and `Access_OnRupeeTile`, plus the key-message hook (`WinHook`, see "Alt+F4, Alt and the key log"). Each public function keeps its `Enabled` check, then runs its body (a static function in `access.c`) inside the bracket.
- **What:** `Begin` copies four regions into the guard's own buffers, and `End` compares them:
  - game memory, `g_zenv.ram` (128 KB);
  - save memory, `g_zenv.sram` (8 KB);
  - the whole video chip struct, `*g_zenv.ppu`: VRAM, CGRAM, OAM and registers;
  - the DMA struct, `*g_zenv.dma`.

  These are what upstream's save states hold (`InternalSaveLoad`, `src/zelda_rtl.c`), apart from the sound chip.
- **Reports:**
  - Each changed region gets a line in the console and the speech log, for example `# write guard: Access_Tick changed game memory, 1 byte: $7E01A0 from 0x12 to 0x34`. Game-memory offsets are written as SNES addresses (`docs/RAM_MAP.md`), and video offsets as VRAM, CGRAM or OAM words.
  - The first 5 calls that change something are listed in full, then only counted.
  - The first detection in a session is spoken, queued: "Write guard: the mod changed game memory. Details are in the speech log."
  - When the game closes normally, `Access_Shutdown` logs a summary: `# write guard: checked N mod calls; none changed game state`.
- **Cost:** about 205 KB copied and compared per mod call (the video chip struct is about 68 KB, most of it VRAM), which is roughly once per frame. That is well under a millisecond, and nothing is allocated after start-up. When the guard is off, each bracket is a single test.
- **Not covered:**
  - The sound chip, which the audio thread changes all the time. The audio thread writes only sound state (`ZeldaRenderAudio`, `src/audio.c`), so it can't cause a false alarm in the guarded regions.
  - Game variables kept outside these regions. Upstream keeps game state in `g_ram` so that snapshots work, so there are few.
  - A write undone before the mod call returns.
  - Behaviour changed by the `// ACCESS:` edits to upstream files. Those are reviewed by hand (`docs/UPSTREAM_PATCHES.md`).
- **Self-test:** `zelda3.exe --access-test-write-guard` runs the real `Begin`/`End` code on a mod-owned buffer and never touches game memory (`docs/TESTING.md`).

## Alt+F4, Alt and the key log (`win_hook.c`)

- **The problem (2026-12-09):** with Narrator running, Alt+F4 didn't close the game, whichever speech backend was used, and every Alt combination reached the game as the bare key (`docs/TESTING.md`, test status).
- **Why:** SDL handles Alt+F4 itself (`WIN_WindowProc`, SDL 2.32 `src/video/windows/SDL_windowsevents.c`). It closes the window only if its own key state shows Alt down when F4 arrives, and it doesn't pass the key on, so Windows' own Alt+F4 never runs. Under Narrator, the Alt press message carries no scan code (and has extra info 0x1000; the release arrives normally). Ctrl and Shift arrive untouched, left and right told apart (key log, 2026-12-09). SDL maps scan code 0 to "unknown", so it never registers Alt. This was confirmed with the key log on 2026-12-09 (`docs/TESTING.md`).
- **The same cause, for other keys:** SDL puts its own modifier state on each key event, so with Alt missing, Alt+Enter reached the game as Enter (the Start button) instead of fullscreen, and the F4 of Alt+F4 as the load-state-4 key.
- **Fix 1, Alt+F4:** `WinHook_Init()`, from `Access_Init`, installs a hook with `SDL_SetWindowsMessageHook`. SDL calls it with every message the main thread takes from its queue, before dispatching it. For `WM_SYSKEYDOWN` with `VK_F4`, when the message's own context bit says Alt is held (bit 29) and it isn't an auto-repeat, the hook pushes `SDL_QUIT`, the event `src/main.c` already ends on. It honours `SDL_HINT_WINDOWS_NO_CLOSE_ON_ALT_F4`, as SDL does. If SDL also saw Alt, both quit; the second `SDL_QUIT` is never read. A note says which: `# Alt+F4: closing (SDL also saw Alt)` or `(SDL missed the Alt press)`. Fix 2 is still needed for Alt+F4, because SDL's own close test reads its key state, not the event.
- **Fix 2, Alt on key events:** `WinHook_Init()` also sets an SDL event filter (`SDL_SetEventFilter`; any filter already set is kept and called after it). SDL passes each event through the filter before queuing it, and the queued copy keeps any change (`SDL_PushEvent`, SDL 2.32 `src/events/SDL_events.c`). For a key event without Alt while Windows has Alt held (`GetKeyState(VK_MENU)`), the filter adds `KMOD_LALT` to the event's modifiers, which the game's key lookup reads (`FindCmdForSdlKey`, `src/config.c:115`). So under Narrator, Alt+Enter switches fullscreen and Alt+F4's F4 matches no command, just as without Narrator. Alt pressed alone still never reaches the game as a key; nothing in the game uses it. The key log notes each change: `# SDL key down Return; modifiers: left Alt (Alt added: SDL missed it)`.
- **The key log** (`LogKeys = 1`): a note for each key press and release that reaches the game window, auto-repeats left out. For example: `# key down F4 (sys): vk 73, scan 3E; Alt held: message yes, Windows yes, SDL no; extra info 0`. "Message" is the Alt bit of the message itself, "Windows" is `GetKeyState(VK_MENU)`, and "SDL" is SDL's key state just before SDL handles the message. "Extra info" is `GetMessageExtraInfo()`, which programs that inject keys may set. A second note, from the event filter, gives the key event as SDL passes it to the game, with its modifiers: `# SDL key down Right Shift; modifiers: right Shift`, plus `(Alt added: SDL missed it)` when fix 2 changed it. A key SDL dropped has no second note. It names keys only, never typed text.
- The hook looks only at key messages, and the filter changes only SDL key events. Neither touches game memory, and both are bracketed by the write guard (`WinHook`). The filter does work only for key events, which SDL raises on the main thread while it dispatches key messages; for any other event, from any thread, it only checks the type.
- With `Enabled = 0`, neither is installed, so the game behaves like upstream, Narrator problem included.
- It is in its own file so that `windows.h` stays out of the files that include game headers.

## Settings: `[Accessibility]` in `zelda3.ini`

| Key | Values | Default | Meaning |
|---|---|---|---|
| `Enabled` | 0/1 | 1 | Master switch |
| `SpeechBackend` | auto, nvda, jaws, narrator, zdsr, zoomtext, systemaccess, pctalker, sensereader, boypcreader, windoweyes, onecore, sapi, clipboard, none | auto | Which output to use (see "Speech") |
| `SpeechOutput` | both, speech, braille | both | Speech and braille, speech only, or braille only. Braille needs a screen reader that has it; otherwise speech is used and the player is told. |
| `SpeechRate` | 0–100 | (voice default) | Windows voices only. 50 is normal speed (`--access-speech-info`, 2026-12-09). |
| `SpeechVolume` | 0–100 | (voice default) | Windows voices only |
| `SpeechPitch` | 0–100 | (voice default) | Windows voices only. 50 is normal pitch. |
| `SpeechVoice` | part of a voice name, e.g. `Zira` | (voice default) | Windows voices only. The same name works for OneCore and SAPI, whose names differ ("Microsoft Zira" and "Microsoft Zira Desktop - English (United States)"). `--access-speech-info` lists them. |
| `LogSpeech` | 0/1 | 0 | Write `access_speech.log` |
| `Verbosity` | 0–2 | 1 | 0 = no hints, 1 = short hints on new screens, 2 = full instructions |
| `MapDetail` | standard, full, brief | standard | How much the dungeon map says about a room (`docs/SPEECH_RULES.md`, "Dungeon map"). The describe key always reads it in full |
| `MapPosition` | words, grid, distance | words | How it says a place on the floor: "Upper, center", "Row 2, column 3" or "1 north of you" |
| `MapMarks` | meaning, drawn | meaning | How it names the map's symbols: "Boss", "Big chest", "Stairs" and "Entrance", or "Skull", "Red mark", "Yellow mark" and "Yellow arrow" |
| `ArrivalVolume` | 0–100 | 50 | How loud the sound of arriving where the beacon leads is; 0 = off (`docs/PATHFINDING.md`) |
| `BumpVolume` | 0–100 | 50 | How loud the bump is when Link walks into something solid; 0 = off (`docs/NAVIGATION_SOUNDS.md`, "Bumps") |
| `TorchVolume` | 0–100 | 50 | How loud torches being lit and going out are; 0 = off (`docs/PATHFINDING.md`, "Torch sounds") |
| `TorchSpeech` | 0/1 | 1 | Say where a torch stands when it is lit, and when all burn or the last one in a dark room is out (`docs/PATHFINDING.md`, "Torch messages") |
| `DarkList` | `seen`, `now` | `seen` | What the pathfinder's list holds in a dark room: all that has been in sight, or only what is now (`docs/PATHFINDING.md`, "Dark rooms"). For the mod menu later, or to be taken out (the owner, 2027-01-02) |
| `LightVolume` | 0–100 | 50 | How loud the sounds of what the lamp shows in dark rooms are; 0 = off (`docs/PATHFINDING.md`, "The light in sound") |
| `FindSpeech` | `torch`, 1, 0 | `torch` | In a dark room, say what is seen for the first time: only what a lit torch shows, what the lamp shows too, or never (the same place) |
| `TouchSpeech` | 0/1 | 1 | Say what Link walks into, with every bump (`docs/NAVIGATION_SOUNDS.md`, "Touch speech") |
| `StorySplit` | pause, picture, line | pause | How the attract story is read, each part as it starts printing: by timed pause (about a sentence), by picture, or by line (`docs/SPEECH_RULES.md`, "Self-advancing text"). `pause` was chosen by the owner on 2026-12-09. |
| `WriteGuard` | 0/1 | 0 | Check every mod call for writes to game state (see "Write guard"). `zelda3.ini` sets 1 during development, like `LogSpeech`. |
| `LogBeacon` | 0/1 | 0 | Record how the pathfinder's beacon is followed, in `access_beacon.log` (`docs/PATHFINDING.md`, "The beacon log"). `zelda3.ini` sets 1 during development. Only with it on does the mod build text every few frames |
| `LogKeys` | 0/1 | 0 | Note each key press and release the game window gets (see "Alt+F4, Alt and the key log"). In the console, and in `access_speech.log` with `LogSpeech = 1`. |

Users can override settings in `zelda3.user.ini`, which upstream reads instead of `zelda3.ini` when present (`ParseConfigFile`, `src/config.c`).

## Audio cues

The mod opens its own SDL audio device (stereo) for cues, separate from the game's device, so they never touch the game's audio state. SDL calls the mixer (`Cues_Mix`) on its own thread; the main thread starts sounds under SDL's lock for that device. Built 2026-12-30 for the navigation sounds. See `docs/AUDIO.md`, section 8, and `docs/NAVIGATION_SOUNDS.md`, "What is built".

## Mod menu (planned, once the game can be completed)

The owner's plan (2026-12-10): an in-game menu where players customise the whole mod, for example each sound on or off with its own volume, and the verbosity settings, which will probably replace or refine today's `Verbosity` levels. Settings already decided to go there: "n of m" in menus (`docs/SPEECH_RULES.md`, "Choices") and what a low verbosity level drops. Until then, settings stay in `[Accessibility]` (above).

Ideas the owner may add (2026-12-19), to be decided when the menu is designed:

- **Automatic announcements on or off.** It came up over the archery game, where the mod doesn't say by itself that the shots have run out (`docs/SPEECH_RULES.md`, "Archery game"). Which lines it would cover is still open.
- **Shorter misses in the archery game:** "Hand.", "Curtain." and so on instead of "Missed, hand." and "Missed, curtain.", which stay the default.
- **An audio glossary** (planned by the owner once there are sounds): a list of every sound the mod makes, where the player can hear each one and what it means at any time. Where it opens from is still open; the mod menu is one place (inferred).

Ideas the owner may look into (2026-12-20), when the menu is designed:

- **Presets:** ready-made sets of settings, next to changing each setting directly. Which presets, and what each sets, is open.
- **A prompt when a player starts a new save,** telling them about the mod menu, so that they can choose how much the mod gives away before it spoils anything. `MapMarks` is the first setting of this kind. Where the prompt appears and what it says is open.

## Player builds and logging (planned, cleanup milestone)

Agreed with the owner on 2026-12-09: noted now, to be built before the first build that goes to players. Line numbers in this section are for the `accessibility` branch.

**Today.** The exe is a console program, like upstream (`CMakeLists.txt:71-72`, `WIN32_EXECUTABLE FALSE`). The console window shows:

- upstream's warnings, such as `Can't parse 'SpeechOutput'` for a typo in `zelda3.ini` (`ParseOneConfigFile`, `src/config.c:529` and `:533`). These are saved nowhere else.
- the mod's notes (`Speech_LogNote`), also in `access_speech.log` when `LogSpeech = 1`;
- the `[speech]` lines (`Speech_Say`, `src/access/speech.c:292`), which duplicate the speech log;
- the output of the `--access-*` developer tools.

Fatal errors don't need the console: upstream's `Die` (`src/main.c:72`) shows a Windows message box, which screen readers read.

**Why players shouldn't get the console:**

- It is a second window in Alt+Tab.
- Closing it closes the game.
- When it has focus, a screen reader may read its new lines, so every line would be spoken twice. (Inferred, not tested.)

**Plan:**

1. **Two kinds of build.** A CMake option keeps today's console program for development. Player builds are Windows programs with no console window. (Inferred approach: `WIN32_EXECUTABLE TRUE`, keeping `main` as the entry point with the MSVC linker option `/ENTRY:mainCRTStartup`.) The `--access-*` tools stay in development builds.
2. **A diagnostic log, `zelda3.log`, written on every run of a player build.**
   - It sits next to `zelda3.ini`. Each launch overwrites it, keeping the previous run as `zelda3.log.old`, so a player can still send it after restarting the game.
   - At the very start of `main` (`src/main.c:281`), before `ParseConfigFile` reads the ini, standard output and standard error are redirected into it. That captures upstream's warnings and everything the mod prints, without changing upstream's print calls.
   - This is one small upstream edit, marked `// ACCESS:` and listed in `docs/UPSTREAM_PATCHES.md`.
   - The log is unbuffered, or flushed after each line, so a crash loses nothing.
   - It starts with a header: the mod version (git commit), the Windows version, the Prism version (`PRISM_VERSION_STRING`) and the speech settings.
3. **No game text in `zelda3.log`.** In player builds, `Speech_Say` does not print `[speech]` lines. They go only to `access_speech.log`, which stays an optional setting. Then:
   - `zelda3.log` holds only notes, message ids, settings and errors, so a player can attach it to a public bug report;
   - `access_speech.log` contains game text (`docs/LEGAL.md`), so it is sent privately, for reports such as "this was read wrong".

   Before release, check every `Speech_LogNote` call for game text and player names.
4. **Settings that can't be read are spoken at start-up**, for example "1 setting could not be read: SpeechOutput." For `[Accessibility]` keys the mod can do this itself: `AccessConfig_Handle` already returns false for a value it can't read, and can record the key. Covering upstream's sections too would need a small upstream hook.
5. **Optional: crash dumps.** An unhandled-exception filter writes `zelda3.dmp` with `MiniDumpWriteDump`. At the next start, the mod says that the last session ended unexpectedly and that the files are in the game folder. (Inferred approach.)
6. **A "Reporting a bug" section** in the player documentation: which files to send, where they are, and which may be public.
7. **`.gitignore`:** add `zelda3.log`, `zelda3.log.old` and `zelda3.dmp`.

**Open questions:** whether development builds should write `zelda3.log` too, as well as the console; and whether the `--access-*` tools should also work in player builds, by attaching to the terminal they were started from.

## Notes for later milestones

- Normal overworld screen-edge transitions do not call `Overworld_LoadNewScreenProperties` (`src/overworld.c:1813`); poll `overworld_screen_index` instead (see `docs/CODEBASE_MAP.md`, `docs/GAME_MODES.md`).
- Loading a snapshot changes game state without any game function running, so screen tracking must keep comparing state each frame rather than relying only on event hooks.
- With the Windows volume mixer compiled in (the CMake build does), the VolumeUp/VolumeDown keys change the whole process's Windows session volume, which probably includes the mod's own SDL audio device. Check this when audio cues are added (`docs/AUDIO.md` §6).
- **Aiming sounds for the archery game** (agreed by the owner, 2026-12-19). The speech says how each shot went, not when to shoot, so until there are sounds a hit is mostly luck. A sighted player sees the targets, the hands and Link the whole time. Speech is too slow: a target or hand is in line with Link for about half a second or less, and the arrow takes about as long to arrive. Saying "now" would aim for the player, which a sighted player doesn't get. So: a sound for each target and hand, placed from left to right, once the mod can place sounds. How they move: `docs/UI_SCREENS.md`, "Archery game". Combat will need much the same.
- **Audio glossary:** "Mod menu" (above).
- **Translations** (potential, after the main project, if there is demand; the owner, 2026-12-19). Dialogue is read from the game's own text, and the port can already run in other languages (`Language` in `zelda3.ini`, with assets built from that language's ROM), but the mod decodes only the US alphabet (`docs/TEXT_SYSTEM.md`, section 3). Everything else the mod says is its own English wording, typed into the files under `src/access/`, because the game has no text for it that the mod can read (pictures, or words drawn as tiles). The milestone's first step is a full sweep of the mod and the game for every phrase the mod speaks, moving them into one list of phrases per language, each with an id the code asks for. It waits for that milestone because it makes the code harder to follow and wording changes slower while the wording is still being decided, and every spoken line has to be tested again, including the game tests, which look for the English wording. Until then, new features keep their labels together in their own file, as `kShopItems` does, so that they are easy to find. Translate whole phrases, not words: lines built from pieces ("Red potion, 150 rupees.") need another order or other plurals in some languages, and the bomb shop's list makes a name lowercase (`SayList`, `src/access/shops.c`), which is wrong for German nouns.

## Developer tools

These run from the command line before the window opens, then exit (`Access_DevCommand`, `src/access/access.c`). Details are in `docs/TESTING.md`.

- `zelda3.exe --access-dump-dialogue <file>` decodes every message through the mod's C decoder into a UTF-8 file, for comparison with `assets/dialogue.txt`. Both files are local only.
- `zelda3.exe --access-dump-naming` prints what is spoken for every cell of the naming keyboard.
- `zelda3.exe --access-test-write-guard` is the write guard's self-test.
- `zelda3.exe --access-speech-info` lists each speech backend's features, current rate, volume and pitch, and voices. It speaks nothing.
