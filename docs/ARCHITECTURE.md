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
| `src/access/screens_*.c` | Planned, not yet created: one file per screen family (file select, naming, dialogue, …) once `access.c` grows too large. |
| `[Accessibility]` ini section | Parsed by `AccessConfig_Handle` in `src/access/access.c`. A separate `access_config.c` is planned only if the settings grow. |
| `CMakeLists.txt` | Build; globs `src/access/*.c`. |

Upstream files are changed as little as possible. Every change is marked `// ACCESS:` in the code and listed in `docs/UPSTREAM_PATCHES.md`.

## Hook points

| When | Where (upstream) | Mod call |
|---|---|---|
| Start-up, after the window and gamepads exist | `main()` in `src/main.c`, before the main loop | `Access_Init()` |
| Every game frame, after the frame ran, outside `g_audio_mutex` | `main()` in `src/main.c`, after `ZeldaRunFrame` | `Access_Tick()` |
| Every loop pass while paused | the `g_paused` branch in `main()` | `Access_Tick()` (sees no state change; handles speech housekeeping) |
| Shutdown | end of `main()` | `Access_Shutdown()` |
| A message was expanded | end of `Text_LoadCharacterBuffer()` in `src/messaging.c` | `Access_OnMessageLoaded(state_at_entry)` |
| Dialogue passed a `[Waitkey]` | `kTextCmd_Waitkey` case of `RenderText_Draw_MessageCharacters()` | `Access_OnWaitkeyPassed()` |
| Mod commands | `HandleCommand_Locked()` in `src/main.c` | `Access_Command(cmd)` |
| Settings | `GetIniSection` / `HandleIniConfig` in `src/config.c` | `AccessConfig_Handle(key, value)` |

Most screens need no hook: `Access_Tick` compares the variables it cares about with their values on the previous frame and speaks only on change. Hooks are added only where polling cannot see an event (a message loading and then being replaced within one frame, a page break).

Event hooks run inside the game frame, under `g_audio_mutex`. They only copy what they need into mod state; any speaking happens immediately through `Speech_Say`, which does not touch game state.

## Hard rules

1. **Never write game memory.** No writes to `g_ram`, `g_zenv.sram`, VRAM or any game variable, and no calls to game functions that write them. Replays, snapshots and the ROM-comparison mode (`zelda_cpu_infra.c`, checked in `ZeldaRunFrame`, `src/zelda_rtl.c`) depend on the game running identically with and without the mod.
2. **No allocation or string building per frame** unless something is going to be spoken.
3. **One thread.** All Prism calls happen on the main thread (Prism backends are not thread-safe). Prism's availability callback only sets an atomic flag.
4. **Read the source of truth**: game RAM, save RAM and the game's own tables, not pixels.
5. **The mod can be switched off**: `[Accessibility] Enabled = 0` makes every entry point return immediately, and the game must then behave exactly like upstream.

## Speech (`speech.c`)

- At start-up `Speech_Init()` creates a Prism context and a backend:
  - `SpeechBackend = auto` → `prism_registry_create_best()` (a running screen reader, else OneCore, else SAPI).
  - `nvda`, `jaws`, `onecore`, `sapi` → that backend, falling back to `auto` if it fails.
  - `narrator` → Prism's UIA backend, the only way to reach Narrator; it needs the game window to be visible when it starts.
- `Speech_Say(text, flags)` → `prism_backend_output()` (speech plus braille). `kSpeech_Interrupt` cancels what is speaking.
- The last spoken text is kept for `Speech_RepeatLast()`.
- If an output call returns `PRISM_ERROR_BACKEND_NOT_AVAILABLE` or `NOT_INITIALIZED`, or the availability callback fires (for example NVDA was restarted), the backend is freed and re-chosen on the next tick, and the text is retried once.
- Every spoken line is printed to the console and, with `LogSpeech = 1`, appended to `access_speech.log` next to `zelda3.ini` (gitignored; it contains game text).

## Settings: `[Accessibility]` in `zelda3.ini`

| Key | Values | Default | Meaning |
|---|---|---|---|
| `Enabled` | 0/1 | 1 | Master switch |
| `SpeechBackend` | auto, nvda, jaws, onecore, sapi, narrator | auto | Which output to use |
| `SpeechRate` | 0–100 | (voice default) | Windows voices only |
| `SpeechVolume` | 0–100 | (voice default) | Windows voices only |
| `LogSpeech` | 0/1 | 0 | Write `access_speech.log` |
| `Verbosity` | 0–2 | 1 | 0 = no hints, 1 = short hints on new screens, 2 = full instructions |

Users can override settings in `zelda3.user.ini`, which upstream reads instead of `zelda3.ini` when present (`ParseConfigFile`, `src/config.c`).

## Audio cues (milestone 2, planned)

The mod will open its own SDL audio device (stereo) for cues, separate from the game's device, so cues work while the game is paused and never touch the game's audio state. See `docs/AUDIO.md`.

## Notes for later milestones

- Normal overworld screen-edge transitions do not call `Overworld_LoadNewScreenProperties` (`src/overworld.c:1813`); poll `overworld_screen_index` instead (see `docs/CODEBASE_MAP.md`, `docs/GAME_MODES.md`).
- Loading a snapshot changes game state without any game function running, so screen tracking must keep comparing state each frame rather than relying only on event hooks.
- With the Windows volume mixer compiled in (the CMake build does), the VolumeUp/VolumeDown keys change the whole process's Windows session volume, which probably includes the mod's own SDL audio device. Check this when audio cues are added (`docs/AUDIO.md` §6).

## Developer tools

- `zelda3.exe --access-dump-dialogue <file>` (planned with milestone 1) decodes every message through the mod's C decoder into a UTF-8 file, for comparison with `assets/dialogue.txt`. Both files are local only.
