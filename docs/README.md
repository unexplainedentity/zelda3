# Zelda 3 Accessibility: documentation index

This fork of [snesrev/zelda3](https://github.com/snesrev/zelda3) aims to make A Link to the Past fully playable by blind and visually impaired players. It adds:

- speech for all UI through [Prism](https://github.com/ethindp/prism);
- rich audio cues for navigation, puzzles and combat;
- keyboard and controller support.

The guiding principle: a blind player gets the experience of a first-time sighted player, no more; places where that alone would make no sense to a blind player are flagged to the owner (`SPEECH_RULES.md`, "Guiding principle").

**Upstream base:** commit `45a149d8` (2026-10-02). Every citation in these docs refers to that commit unless it says otherwise.

## Start here

| Doc | Read it when you want to know |
|---|---|
| [PLAN.md](PLAN.md) | The owner's plan: the project's goals, its scope and the loose order of milestones. The source of its requirements |
| [BUILDING.md](BUILDING.md) | How to set up tools, extract the game data, build and run |
| [TESTING.md](TESTING.md) | How to check a change: automated checks, the live checklist, reaching later chapters, and scripted game tests (`tools/game_tests/`) |
| [ARCHITECTURE.md](ARCHITECTURE.md) | How the mod is built into the port, its hooks, settings and hard rules |
| [SPEECH_RULES.md](SPEECH_RULES.md) | How things must be spoken, and what to avoid |
| [KEYS.md](KEYS.md) | **Every key in use**, the game's and the mod's, plus free keys. Check it before binding anything. |
| [INPUT.md](INPUT.md) | How key and controller input reaches the game, and how to add a mod command |
| [UPSTREAM_PATCHES.md](UPSTREAM_PATCHES.md) | Every change to upstream files, and how to merge upstream |
| [LEGAL.md](LEGAL.md) | What must never be committed; licenses |

## Reference: the game's internals

| Doc | Covers |
|---|---|
| [CODEBASE_MAP.md](CODEBASE_MAP.md) | Every source file, the main loop and frame flow, hook points |
| [GAME_MODES.md](GAME_MODES.md) | Module and submodule tables: which screen or mode the game is in |
| [RAM_MAP.md](RAM_MAP.md) | Named game variables, addresses, save-slot layout |
| [TEXT_SYSTEM.md](TEXT_SYSTEM.md) | Dialogue storage, encoding, pages, choices |
| [UI_SCREENS.md](UI_SCREENS.md) | Title, file select, naming keyboard, menus: state machines and cursors |
| [AUDIO.md](AUDIO.md) | The game's audio path and the mod's audio design |
| [NAVIGATION_DATA.md](NAVIGATION_DATA.md) | Tile types, collision, sprites, doors, entrances, chests: groundwork for navigation |
| [PLACE_NAMES.md](PLACE_NAMES.md) | What every dungeon, area, house and cave is called, by whom, and when a player first sees the name; the dungeon map's heading and the world map's marks |
| [NAVIGATION_SOUNDS.md](NAVIGATION_SOUNDS.md) | The navigation milestone's sounds: what the owner decided, what the mod can tell apart, the list of sounds and the order of work |
| [DUNGEON_MAP_DATA.md](DUNGEON_MAP_DATA.md) | Every floor of the fourteen dungeon maps, the maps against the real dungeons, and the rules by which the mod reads rooms from the picture |

## Keeping the docs current

- **Cite every fact** as `path:line` plus the function or variable name. Names survive line drift; line numbers help you find it fast.
- **Mark guesses.** Anything not confirmed in the code is marked "(inferred)".
- **Record open questions.** Each reference doc ends with "Open questions". Move items out of it once they're answered.
- **Update docs with code.** When a finding changes a doc, update it in the same commit as the code.
- **After merging upstream,** re-check the citations you touched and update the commit hash at the top of each doc you re-verified.
- **No game text.** Never paste game dialogue into docs. Use message ids.

## Status (2026-12-29)

- **Done:**
  - Build.
  - Speech through Prism, with NVDA tested by launch.
  - Title, file select, copy, erase, naming keyboard, dialogue pages, choice prompts, game-over options.
  - Repeat, describe and stop-speech commands.
  - Speech settings, all in `ARCHITECTURE.md` "Settings":
    - any Prism screen reader on Windows, a Windows voice (SAPI and OneCore tested by ear), the clipboard, or none;
    - speech, braille or both;
    - the Windows voice, rate, volume and pitch.
  - The write guard, which checks during play that the mod never writes game memory (`ARCHITECTURE.md`).
  - The item menu (Start in play): items, bottles, and with the describe key, equipment, progress and abilities, including "big key, big chest opened" (2026-12-10). The owner has tested it by ear and answered its open questions (2026-12-10).
  - An upstream fix: Up from an unassigned X, L or R button no longer hangs the game with `ItemSwitchLR` (`UPSTREAM_PATCHES.md`).
- **Decided by the owner on 2026-12-10** (`SPEECH_RULES.md`, "Decided"). Built on 2026-12-11, and passed the owner's test by ear (2026-12-29): row and column after each item in the item menu; abilities under the screen's "Do" heading and A button; "n of m" in menus and choices; "ancient text" once per message; "No items" for the empty item menu. Also built on 2026-12-11: `auto` choosing Narrator when it runs (`ARCHITECTURE.md`, "Speech"), and pickup strings for rupees (also rupee floors), bombs, arrows, hearts, heart containers, magic jars, fairies, small keys, a Pikit's shield and the wish pond's give-backs (`SPEECH_RULES.md`, "Pickups"), and the wish pond's item picker.
- **Built on 2026-12-19, as decided by the owner; passed the scripted game tests and the owner's test by ear and on a controller (2026-12-29):** the HUD keys (H hearts and magic, R rupees, I the Y item, B bombs, arrows and keys; right trigger + D-pad on a controller) the spoken countdowns for the super bomb and the digging game, and the dungeon floor label, "1F", "B1" (`SPEECH_RULES.md`, "HUD keys", "Countdowns" and "Floor label"). Also the flute map, each number with what the map shows there (`SPEECH_RULES.md`, "Flute map"), and shops: the items and prices once per visit, then each item as Link reaches it (`SPEECH_RULES.md`, "Shops").
- **Built on 2026-12-19, as decided by the owner; passed the scripted game tests and the owner's test by ear (2026-12-29):** the Dark World archery game: what each shot hit, "4 rupees.", "Missed, hand.", "Missed, curtain." and so on, and the shots left on the B key (`SPEECH_RULES.md`, "Archery game"). Sounds for aiming wait for the navigation milestone.
- **Built on 2026-12-19, as decided by the owner; passed the scripted game tests and the owner's test by ear (2026-12-29):** the Dark World digging game: each treasure and its side as it flies out, "Red rupee, right.", and digs that fail, "Already dug.", "Can't dig here." (`SPEECH_RULES.md`, "Digging game").
- **Built on 2026-12-20, as decided by the owner; checked on every floor outside the game and by a scripted game test, tried by the owner on a controller (2026-12-29):** the dungeon map, a cursor over its rooms with an overview on M, floors on Page Up and Page Down, and settings for detail, for how places are said and for how the map's symbols are named (`SPEECH_RULES.md`, "Dungeon map"). The describe key moved from End to D. A full check of the map data the same day found rooms read wrongly, now corrected (`DUNGEON_MAP_DATA.md`).
- **Built on 2026-12-20, as decided by the owner; checked against the game's own screen with no window and by a scripted game test, which the owner heard:** the ending: the scene captions, the credits, "Quest History" and "The End", and everything on screen on the describe key (`SPEECH_RULES.md`, "The ending"). File select says "3 games played" for a finished player, not "3 deaths". The same day, a fix: the messages after Agahnim and in the Triforce room were spoken only up to their first page (`TEXT_SYSTEM.md`, section 8); the owner has now heard every page (2026-12-29).
- **Built on 2026-12-20, as decided by the owner; checked in all 42 places with the game's own code and no window and by scripted game tests, tried by the owner on a controller (2026-12-29), in two places:** where Link is on the flute map, "Map. You: castle. 1, mountain.", one of 42 places named by what the map's picture shows (`SPEECH_RULES.md`, "Flute map"). The same words are meant for the world map.
- **The text milestone's tests by ear are finished (2026-12-29).**
- **The navigation milestone began on 2026-12-30,** on the `navtest` branch: designed, nothing built yet (`NAVIGATION_SOUNDS.md`).
- **Next for the owner:** streamlining the item menu's describe key. The describe key as a whole, and what Home repeats, will most likely be revisited in the navigation milestone (the owner, 2026-12-19).
- **Later milestones:** navigation and pathfinding audio, combat, cutscene audio description. A mod menu for all the mod's settings once the game can be completed (`ARCHITECTURE.md`, "Mod menu"). Then cleanup, which includes player builds without a console window and a diagnostic log for bug reports (planned: `ARCHITECTURE.md`, "Player builds and logging"). Translations are a potential milestone after the main project, subject to demand (`PLAN.md`, goal 6).
