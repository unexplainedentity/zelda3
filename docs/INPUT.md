# Input: keyboard, gamepad, and the mod's controls

Verified against upstream snesrev/zelda3 commit `45a149d8` on 2026-12-07.

This document traces how key presses and gamepad buttons reach the game, lists every default binding, and defines the mod's own controls (keyboard keys and controller chords) and the rules for choosing new ones.

## 1. Keyboard pipeline

1. SDL `SDL_KEYDOWN` / `SDL_KEYUP` in the event loop of `main()` (`src/main.c:431-436`) call `HandleInput(keycode, mod, pressed)` (`src/main.c:652`).
2. `Access_FindKeyCommand()` (`src/access/access.c`, the mod's; upstream called the next one directly) remembers which command each key was pressed for, so that letting it go reaches the same command whatever modifier is held then, and lets a game button work while Shift is held for something else. It calls `FindCmdForSdlKey()` (`src/config.c:109`), which folds Alt/Ctrl/Shift into the key (`kKeyMod_*`) and looks the result up in a hash table built from `[KeyMap]` (`KeyMapHash_Find`). Pressing a modifier key alone looks up the bare key.
3. `HandleCommand(cmd, pressed)` (`src/main.c:565`):
   - Game buttons (`kKeys_Controls` … `+11`) set bits in `g_input1_state` through `kKbdRemap`.
   - `kKeys_Turbo` sets `g_turbo`.
   - Everything else goes to `HandleCommand_Locked()` (`:597`) **under `g_audio_mutex`**, on press only. Its `default:` is `assert(0)`, so every new command needs a `case`.
4. Key repeat is not filtered (`event.key.repeat` is never checked), so a held key re-sends its command.

Command ids are the `kKeys_*` enum (`src/config.h:5-38`). Ini names are `kKeyNameId` (`src/config.c:56-62`). Defaults are `kDefaultKbdControls` (`src/config.c:24-42`); a default is registered only if the ini does not mention that command (`RegisterDefaultKeys`, `src/config.c:253`, called at the end of `ParseConfigFile`, `:528`).

## 2. From buttons to the SNES joypad

`g_input1_state` bit layout (`kKbdRemap`, `src/main.c:566`): bit 0 B, 1 Y, 2 Select, 3 Start, 4 Up, 5 Down, 6 Left, 7 Right, 8 A, 9 X, 10 L, 11 R.

`ZeldaRunFrame()` (`src/zelda_rtl.c`) cancels opposite directions; `NMI_ReadJoypads()` (`src/nmi.c`) converts to the game's RAM:

| RAM | Address | Bits |
|---|---|---|
| `joypad1H_last` (held) | `$F0` | B `0x80`, Y `0x40`, Select `0x20`, Start `0x10`, Up `0x08`, Down `0x04`, Left `0x02`, Right `0x01` |
| `joypad1L_last` (held) | `$F2` | A `0x80`, X `0x40`, L `0x20`, R `0x10` |
| `filtered_joypad_H` (new presses) | `$F4` | as `$F0` |
| `filtered_joypad_L` (new presses) | `$F6` | as `$F2` |

Definitions: `src/variables.h:143-146`.

## 3. Gamepad pipeline

- SDL GameController API, opened by `OpenOneGamepad()` (`src/main.c:658`).
- Buttons: `SDL_CONTROLLERBUTTONDOWN/UP` → `RemapSdlButton()` (`:666`) → `HandleGamepadInput()` (`:687`). That tracks every held button in `g_gamepad_modifiers`; on press it looks up `FindCmdForGamepadButton(button, g_gamepad_modifiers)` (`src/config.c:188`) and remembers the result so the release goes to the same command.
- Left stick → 8-way directions in `HandleGamepadAxisInput()` (`src/main.c:730`). Triggers L2/R2 become buttons `kGamepadBtn_L2`/`R2` with hysteresis (`:760-763`).
- `[GamepadMap]` entries may be chords such as `L2+A` (`ParseGamepadArray`, `src/config.c:226`).
- Button ids: `kGamepadBtn_*` (`src/config.h:85-103`). Ini names: `kGamepadKeyNames` in `ParseGamepadButtonName` (`src/config.c:200`): Back, Guide, Start, L3, R3, L1/Lb, R1/Rb, DpadUp, DpadDown, DpadLeft, DpadRight, L2, R2, A, B, X, Y.

**Chord precedence (upstream issue):** `FindCmdForGamepadButton` returns the *first* entry whose modifiers are all held. Entries are pushed to the front of each button's list, so which one wins depends on ini order and on whether defaults were added after parsing. A plain `A` binding can therefore shadow `L2+A`. The mod patches this function to prefer the matching entry with the most modifiers (see `docs/UPSTREAM_PATCHES.md`).

## 4. Default bindings

**The full list of keys, the game's and the mod's, is in `docs/KEYS.md`.** It is the single place to check before binding anything new.

Notes:

- On a controller, L2, R2, L3, R3 and Guide are unbound by the game.
- `README.md` says Ctrl+E resets; the code and ini bind Ctrl+R to reset and Ctrl+E to walk-through-walls.

## 5. The mod's controls

Principles:

- Keyboard: the game uses the arrows, Enter, Right Shift and letters on the left of the keyboard. The mod uses the navigation cluster above the arrows (Home, End, Page Up, Page Down, Delete) so the right hand never leaves the arrows, and free letters that stand for what they do (D describe, H hearts, M map).
- **Never use Insert or Caps Lock**: they are the screen reader's modifier keys.
- Left Ctrl stops speech, matching screen reader convention.
- Controller: hold **L2** (unbound in the game) and press a button. L2 alone does nothing.
- Every mod control is a `kKeys_Acc*` command, so it can be rebound in `[KeyMap]` / `[GamepadMap]` like any other.

The current mod keys, and the keys still free, are listed in `docs/KEYS.md`.

**Keys the mod keeps from the game.** On the dungeon map the directions move the mod's cursor, and L and R change floors. `Access_FilterInput` (`src/access/access.c`), called in `main()` just before `ZeldaRunFrame`, takes those buttons out of the frame's input, and puts in Up or Down when the game's view has to scroll. It only changes which buttons the game is told are held, as rebinding a key does, so it writes no game memory, and a recording made with the mod holds what the game was given. Nothing else is changed, and nothing at all with the mod off.

## 6. Adding a mod command

1. Add `kKeys_AccName` before `kKeys_Total` in `src/config.h`.
2. Add its default key to `kDefaultKbdControls` in `src/config.c` (same position).
3. Add `S(AccName)` to `kKeyNameId` in `src/config.c`.
4. Add a `case` in `HandleCommand_Locked()` (`src/main.c`) that calls into `src/access/`.
5. Add the default chord to the shipped `zelda3.ini` `[GamepadMap]` (gamepad defaults only exist for `Controls`).
6. Add it to `docs/KEYS.md` (the mod keys table and the change log) and to `docs/TESTING.md`.

Mod commands run inside `HandleCommand_Locked`, which holds `g_audio_mutex`; they must only queue work (or speak) and never touch game RAM.

## Open questions

- Laptop keyboards without Home, Page Up or Page Down: users can rebind in the ini; consider alternative defaults after testing.
- Whether chords should repeat while held (currently: no, press only).
