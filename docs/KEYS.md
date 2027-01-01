# Keys: quick reference

This is a living document: update it whenever a binding is added or changed. **Before binding a new key, check it is not listed here as taken.** The pipeline, and how to add a command, are in `docs/INPUT.md`.

Sources: `zelda3.ini` `[KeyMap]` (line 141) and `[GamepadMap]` (line 185); built-in defaults in `kDefaultKbdControls` (`src/config.c:25`), which apply when the ini doesn't name a command; mouse handling in `main()` (`src/main.c:426-436`). Everything can be rebound in `zelda3.ini`, or in `zelda3.user.ini` if you create one.

## Game keys (the port)

### Playing the game (SNES buttons)

| Key | Controller | SNES button |
|---|---|---|
| Arrow keys | D-pad or left stick | D-pad |
| X | B (right face button) | A |
| Z | A (bottom face button) | B |
| S | Y (top face button) | X |
| A | X (left face button) | Y |
| C | Left bumper | L |
| V | Right bumper | R |
| Enter | Start | Start |
| Right Shift | Back / View | Select |

### Port functions (keyboard only)

| Key | What it does |
|---|---|
| F1 to F10 | Load save state 1 to 10 |
| Shift+F1 to Shift+F10 | Save state 1 to 10 |
| Ctrl+F1 to Ctrl+F10 | Replay state 1 to 10 |
| Ctrl+R | Reset the game |
| Ctrl+P | Pause (screen dimmed). Was P until 2026-12-31 |
| Shift+P | Pause |
| Tab (hold) | Turbo (fast forward) |
| T | Replay turbo on or off |
| Alt+Enter | Fullscreen on or off |
| Ctrl+Up / Ctrl+Down | Window bigger / smaller |
| Shift+= / Shift+- | Volume up / down |
| F | Show performance (built-in default, not in the ini) |
| Shift+R | Switch renderer (R until 2026-12-19) |
| W | Cheat: refill life |
| Shift+W | Cheat: equipment (built-in default, not in the ini) |
| O | Cheat: keys |
| Ctrl+E | Cheat: walk through walls |
| K | Clear key log (replays) |
| L | Stop replay |

### Optional (commented out in `zelda3.ini`, off by default)

| Key | What it does |
|---|---|
| 1 to 9, 0, -, =, Backspace | Load reference save for chapters 1 to 13 (`LoadRef`) |
| Ctrl + the same keys | Replay reference save (`ReplayRef`) |

Treat these keys as taken: we may enable them for testing (`docs/TESTING.md`).

### Mouse

| Action | What it does |
|---|---|
| Ctrl + mouse wheel | Window bigger / smaller |
| Shift + double-click | Window border on or off |

## Mod keys (accessibility)

| Key | Controller | Command (ini name) | What it does |
|---|---|---|---|
| Home | Hold left trigger + A | `AccRepeat` | Repeat the last thing spoken |
| D | Hold left trigger + Y | `AccDescribe` | Where am I: the current screen and item, the dialogue page, or in play, indoors or outdoors. In the item menu: the item and its place in the grid, then equipment, progress and abilities. On the dungeon map: the cursor's room in full. In the ending: everything on screen, top to bottom. |
| Left Ctrl | Hold left trigger + B | `AccStopSpeech` | Stop speech |
| H | Hold right trigger + D-pad up | `AccLife` | Hearts and magic, with the time left first while a countdown runs |
| R | Hold right trigger + D-pad down | `AccRupees` | Rupees |
| I | Hold right trigger + D-pad right | `AccItem` | The item on the Y button |
| `]` | Hold left trigger + D-pad down | `AccPathNext` | Pathfinder: the next thing in the list. The first press opens it, on the closest thing (`docs/PATHFINDING.md`) |
| `[` | Hold left trigger + D-pad up | `AccPathPrevious` | Pathfinder: the previous thing |
| Left Shift + `]` | Hold left trigger + D-pad right | `AccPathNextCategory` | Pathfinder: the next category. Right Shift is Select, so it can't be used here |
| Left Shift + `[` | Hold left trigger + D-pad left | `AccPathPreviousCategory` | Pathfinder: the previous category |
| `\` | Hold left trigger + X | `AccPathToggle` | Pathfinder: the beacon to the thing last said, on or off |
| P | Hold left trigger + right bumper (proposed) | `AccPathRepeat` | Pathfinder: the direction of the beacon again, as it is by now, or "No beacon active." |
| B | Hold right trigger + D-pad left | `AccAmmo` | Bombs and arrows, and keys in dungeons. In the Dark World archery game, the shots left first |

**Only while the dungeon map is open** (S, or Y on a controller, opens and closes it; `docs/SPEECH_RULES.md`, "Dungeon map"):

| Key | Controller | Command (ini name) | What it does |
|---|---|---|---|
| Arrow keys | D-pad or left stick | (the game's own buttons) | Move the cursor from room to room. After "Not shown.", the same arrow again goes past it to the next room that way. Up and Down don't change floors, as they do without the mod |
| Page Up, or V | Right bumper | `AccFloorUp` | A floor up |
| Page Down, or C | Left bumper | `AccFloorDown` | A floor down |
| M | Hold left trigger + X (`AccPathToggle`, which does this on the map) | `AccMapOverview` | Overview: the floors, and what is on the two shown |

C, V and the bumpers are the game's L and R buttons, which do nothing on the map without the mod. Off the map, M, Page Up and Page Down do nothing and can be given other jobs there; left trigger + X is the pathfinder's beacon.

The triggers do nothing in the game, so they are the mod's modifiers on a controller (owner, 2026-12-19): the **left trigger** for speech, "where am I" and the pathfinder, the **right trigger** for the top-of-screen display (`docs/SPEECH_RULES.md`, "HUD keys"), and **both together** are free (until 2026-12-31 for the navigation sounds).

While a trigger is held, a direction newly pressed on the D-pad reads the display (right) or steps through the pathfinder's list (left) and doesn't move Link. The left stick still moves him, and a direction already held keeps working, because a release goes to the same command as its press (`HandleGamepadInput`, `src/main.c`).

## Keys the screen reader uses

These belong to NVDA, or to Windows, while the game has focus. Don't bind them for the mod.

| Key | Used by |
|---|---|
| Insert, Caps Lock | NVDA modifier key |
| Numpad keys | NVDA review commands (desktop layout, Num Lock off) |
| Ctrl (alone) | Stops NVDA and Narrator speech. The mod's stop key matches this on purpose. With Narrator, the mod's stop does nothing itself, and Narrator's own Ctrl does the stopping (`Speech_Stop`, `docs/ARCHITECTURE.md` "Speech"). Narrator passes Ctrl on untouched, so the game tells Left Ctrl from Right Ctrl and Ctrl combinations work (key log, 2026-12-09). |
| Shift (alone) | Pauses NVDA speech. Right Shift is also the SNES Select button. It reaches the game as Right Shift, distinct from Left Shift, under both NVDA and Narrator (key log, 2026-12-09, `docs/TESTING.md`), and the Select menu was read correctly with NVDA (2026-12-08). |
| Windows key combinations | Windows |
| Alt (with Narrator) | Narrator sends Alt on to the game without a scan code, so the game's input library (SDL) never sees it. The mod makes up for this, so Alt+F4 closes the game and Alt+Enter switches fullscreen, as without Narrator (`docs/ARCHITECTURE.md`, "Alt+F4, Alt and the key log"). Alt alone still never reaches the game, so a mod key must not be Alt by itself. |

## Free keys (not bound by anything above)

End, Delete, F11, F12, Space, Right Ctrl, the letters E G J N Q U Y, and the punctuation keys `;` `'` `/` `,` `.` and the backquote. M, Page Up and Page Down are free everywhere but on the dungeon map.

On a controller: hold the left trigger with Start, Back or the left bumper; hold the right trigger with any button other than the D-pad; hold both triggers with any button; either trigger alone; both stick clicks; Guide.

## Change log

| Date | Change |
|---|---|
| 2026-12-07 | First version. Mod keys Home, End, Left Ctrl; controller chords with the left trigger. |
| 2026-12-09 | End in the item menu reads the item, equipment, progress and abilities. No binding changed. |
| 2026-12-09 | Ctrl and Alt with Narrator noted. Under Narrator, Alt+F4 now closes the game and Alt+Enter switches fullscreen (mod hook and filter); no binding changed. |
| 2026-12-19 | The HUD keys, decided by the owner: H (`AccLife`), R (`AccRupees`), I (`AccItem`) and B (`AccAmmo`), with the right trigger + D-pad up, down, left and right. The renderer switch moved from R to Shift+R to free R. End no longer says health in play; the owner will most likely revisit End, and what Home repeats, in the navigation milestone. (The same day a single status key, Delete and left trigger + X, was tried and removed before any release.) |
| 2026-12-20 | `AccDescribe` moved from End to D, everywhere; End is free (the owner: End was a placeholder). The dungeon map, only while it is open: M (`AccMapOverview`, left trigger + X), Page Up and Page Down (`AccFloorUp`, `AccFloorDown`, and the game's L and R), and the arrows for the cursor. |
| 2026-12-29 | On a controller, right trigger + D-pad left is now `AccAmmo` (bombs, arrows and keys) and right is `AccItem` (the Y item), swapped by the owner after trying them, as the more natural way round. The keyboard keys are the same. |
| 2026-12-30 | The navigation sounds: E (`AccNavScreen`, both triggers + A) N (`AccNavMode`, both triggers + Y) and U (`AccNavWalls`, both triggers + X). Proposed, for the owner to try. Ctrl+E is still the port's walk-through-walls cheat. |
| 2026-12-30 | The pathfinder, keys chosen by the owner: `[` and `]` (`AccPathPrevious`, `AccPathNext`, left trigger + D-pad up and down), with Left Shift for categories (left trigger + D-pad left and right), and `\` for the beacon (`AccPathToggle`). Left trigger + X for the beacon is proposed; on the dungeon map it still gives the overview. An arrow key now works, and lets go, while Shift is held. |
| 2026-12-31 | `AccPathStyle` (Left Shift + `\`, left trigger + right bumper), the beacon as a sound or in words, came and went the same day with the sound beacon; both are free again. The pathfinder's keys no longer repeat while held down: held, they ran through the categories 30 times a second. |
| 2026-12-31 | `AccPathRepeat`, P, chosen by the owner; left trigger + right bumper is proposed. The port's dimmed pause (`PauseDimmed`) moved from P to Ctrl+P; Shift+P still pauses. |
| 2026-12-31 | E, N and U, and both triggers with A, Y and X, are free again: `AccNavScreen`, `AccNavMode` and `AccNavWalls` went with the sounds of things in view (the owner). |
| 2027-01-02 | `AccPathDarkList` (N, left trigger + left bumper), which changed what the list holds in dark rooms, came on 2027-01-01 and went the next day, before any release: `DarkList` in `zelda3.ini` sets it, and later perhaps the mod menu (the owner). Both are free. |
