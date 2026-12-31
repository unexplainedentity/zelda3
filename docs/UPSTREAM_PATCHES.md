# Changes to upstream files

Every edit the accessibility mod makes to a file that comes from snesrev/zelda3 is listed here, so merging upstream changes stays manageable. Each change is also marked `// ACCESS:` in the code (search for `ACCESS` to find them all).

Base: upstream commit `45a149d8` (2026-10-02).

**Line endings:** upstream's source files are stored with Windows line endings (CRLF). Keep them: a tool that rewrites a file with LF endings makes git show the whole file as changed (seen 2026-12-11 with `ancilla.c`, `dungeon.c` and `sprite.c`). Before committing, check that `git diff --stat` shows only the lines you meant to change.

**Rule:** keep upstream edits as small as possible. Put logic in `src/access/`; upstream files get one-line calls, moved declarations, or minimal fixes. Add a row here in the same commit as the change.

| File | Change | Why |
|---|---|---|
| `src/main.c` | `#include "access/access.h"` | Mod entry points |
| `src/main.c` (`main`) | Any `--access-*` argument is passed to `Access_DevCommand()` right after `ZeldaSetLanguage`, and the program exits | Developer tools: `--access-dump-dialogue`, `--access-dump-naming` (`docs/TESTING.md`) |
| `src/main.c` (`main`) | `Access_Init()` after gamepads are opened, before the main loop | Speech starts once the window exists (Prism's UIA backend needs it) |
| `src/main.c` (`main`) | `Access_Tick()` after `ZeldaRunFrame` / `SDL_UnlockMutex`, and in the `g_paused` branch | Per-frame screen tracking, outside the audio lock |
| `src/main.c` (`main`) | `inputs = Access_FilterInput(inputs);` before `ZeldaRunFrame` | The dungeon map's cursor takes the directions, L and R while the map is open (`docs/INPUT.md` section 5) |
| `src/main.c` (`main`) | `Access_Shutdown()` before SDL cleanup | Release Prism |
| `src/main.c` (`HandleCommand_Locked`) | `case kKeys_AccRepeat/AccStopSpeech/AccDescribe/AccLife/AccRupees/AccItem/AccAmmo/AccMapOverview/AccFloorUp/AccFloorDown/AccPathNext/AccPathPrevious/AccPathNextCategory/AccPathPreviousCategory/AccPathToggle/AccPathRepeat` | Mod commands (`docs/INPUT.md`); the last six added 2026-12-30 and 31 |
| `src/main.c` (`HandleInput`) | `Access_FindKeyCommand(keyCode, keyMod, pressed)` instead of `FindCmdForSdlKey(keyCode, keyMod)` | An arrow key let go while Shift was held stayed pressed (`docs/PATHFINDING.md`, "Keys: what was checked") |
| `src/config.h` | `kKeys_AccRepeat`, `kKeys_AccStopSpeech`, `kKeys_AccDescribe`, `kKeys_AccLife`, `kKeys_AccRupees`, `kKeys_AccItem`, `kKeys_AccAmmo`, `kKeys_AccMapOverview`, `kKeys_AccFloorUp`, `kKeys_AccFloorDown`, `kKeys_AccPathNext`, `kKeys_AccPathPrevious`, `kKeys_AccPathNextCategory`, `kKeys_AccPathPreviousCategory`, `kKeys_AccPathToggle`, `kKeys_AccPathRepeat` before `kKeys_Total` | Rebindable mod commands |
| `src/config.c` | `#include "access/access.h"` | `AccessConfig_Handle` |
| `src/config.c` (`kDefaultKbdControls`) | Explicit `N, N` for VolumeUp/Down, then Home, Left Ctrl, D (End until 2026-12-20), H, R, I, B, M, Page Up, Page Down, `]`, `[`, Shift+`]`, Shift+`[`, `\`, P. `PauseDimmed` moved from P to Ctrl+P. `ToggleRenderer` is Shift+R instead of R (2026-12-19) | Default keys for the mod commands; R reads rupees, and a duplicate key is dropped |
| `src/config.c` (`kKeyNameId`) | `S(AccRepeat), S(AccStopSpeech), S(AccDescribe), S(AccLife), S(AccRupees), S(AccItem), S(AccAmmo), S(AccMapOverview), S(AccFloorUp), S(AccFloorDown), S(AccPathNext), S(AccPathPrevious), S(AccPathNextCategory), S(AccPathPreviousCategory), S(AccPathToggle), S(AccPathRepeat)` | Ini names |
| `src/config.c` (`FindCmdForGamepadButton`) | Choose the matching entry with the most modifiers, not the first | Makes `L2+A` chords win over plain `A` regardless of ini order (`docs/INPUT.md` §3) |
| `src/config.c` (`GetIniSection`, `HandleIniConfig`) | `[Accessibility]` = section 6, forwarded to `AccessConfig_Handle` | Mod settings |
| `src/messaging.h` | `kTextCmd_*` enum, `kTextCommandStart_US`, `kTextDictBase`, `TEXTCMD_*` macros moved here from `messaging.c`; `Text_DecodeCmd` declared | The mod decodes `messaging_text_buffer` with the game's own definitions |
| `src/messaging.c` | Same enum and macros removed (now in the header); `#include "access/access.h"` | See above |
| `src/messaging.c` (`kDungMap_Tab0`, `5`, `23`, `25`, `28`, `37`) | No longer `static` | The mod reads the dungeon map's headings, floors, tiles and boss rooms from the game's own tables |
| `src/messaging.h` | `extern` declarations of those six tables | Same |
| `src/messaging.c` (`Text_LoadCharacterBuffer`) | Saves `text_render_state` on entry; calls `Access_OnMessageLoaded(state)` at the end | Dialogue speech; state 3 means a choice cursor change (`docs/TEXT_SYSTEM.md` §7) |
| `src/messaging.c` (`RenderText_Draw_MessageCharacters`, `kTextCmd_Waitkey`) | Calls `Access_OnWaitkeyPassed(dialogue_msg_read_pos)` when the player continues | Speak the next page |
| `src/sprite.c` | `#include "access/access.h"`; `Access_OnAbsorb(k)` at the top of `Sprite_HandleAbsorptionByPlayer` | Speak pickups taken from the world (`docs/SPEECH_RULES.md`, "Pickups"; read-only) |
| `src/ancilla.c` | `#include "access/access.h"`; `Access_OnItemReceipt(ancilla_item_to_link[k], ancilla_step[k])` at label `endif_6` of `Ancilla22_ItemReceipt`, before the shop-room check | Speak items received without a message (same; read-only) |
| `src/dungeon.c` | `#include "access/access.h"`; `Access_OnRupeeTile()` at the top of `Dungeon_DeleteRupeeTile` | Speak rupees taken from a rupee floor, which are floor tiles, not sprites (same; read-only) |
| `src/select_file.c` | `kNamePlayer_Tab3` moved from inside `NameFile_DoTheNaming` to file scope (no longer `static`) | The mod reads the naming grid |
| `src/select_file.h` | `extern const int8 kNamePlayer_Tab3[128];` | Same |
| `src/hud.c` (`Hud_EquipItemAbove`) | From item 0, Up steps one slot at a time instead of a row, as `Hud_EquipItemBelow` does since upstream `2e23116` | Upstream bug: with `[Features] ItemSwitchLR`, Up from an unassigned X, L or R looped forever when nothing was owned in column 1, and the game hung (`docs/UI_SCREENS.md`, "Pause / item menu"). Item 0 exists only with `ItemSwitchLR`, so the game without it is unchanged |
| `zelda3.ini` | `AccRepeat/AccStopSpeech/AccDescribe/AccLife/AccRupees/AccItem/AccAmmo/AccPathNext/AccPathPrevious/AccPathNextCategory/AccPathPreviousCategory/AccPathToggle/AccPathRepeat` in `[KeyMap]` and `[GamepadMap]`; `AccMapOverview` in `[KeyMap]`; `AccFloorUp/AccFloorDown` in `[KeyMap]`; `ToggleRenderer = Shift+r`; new `[Accessibility]` section | Defaults and settings |
| `.gitignore` | `/build/`, `/access_speech.log` | CMake output; speech log contains game text |

Files added by the mod (not upstream): `CMakeLists.txt`, `CLAUDE.md`, `docs/`, `src/access/`, `tools/`.

## Merging upstream

1. `git fetch upstream && git merge upstream/master` on the `accessibility` branch.
2. Resolve conflicts using this table; search for `ACCESS` in each conflicted file.
3. Rebuild, run the dialogue check (`docs/TESTING.md`), and update the commit hash at the top of each doc whose citations you re-verified.
