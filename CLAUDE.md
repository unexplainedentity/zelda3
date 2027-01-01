# CLAUDE.md

This file guides Claude Code (claude.ai/code) and other maintainers working in this repository.

## What this is

A fork of snesrev/zelda3, the C reimplementation of A Link to the Past, made playable for blind and visually impaired players. The mod speaks all UI through the Prism library and will add audio cues for navigation, puzzles and combat. It lives in `src/access/` and is compiled into `zelda3.exe`. The project's requirements come from the owner and are in `docs/PLAN.md`: the goals, the scope, and a loose order of milestones (text, then pathfinding, then combat, then cutscene audio description, then cleanup) that may change with findings and immediate needs.

**Read `docs/README.md` first.** It indexes every doc, and each doc cites the source as `path:line` plus a symbol name.

## Build and check

- Build: `cmake -S . -B build -G "Visual Studio 17 2022" -A x64`, then `cmake --build build --config Release`. Full steps are in `docs/BUILDING.md`. CMake comes with VS Build Tools and is not on PATH.
- Run: `build\Release\zelda3.exe`. You need `zelda3.sfc` and `zelda3_assets.dat` in the repo root, both local only.
- Decoder check: `zelda3.exe --access-dump-dialogue <file>`, then `python -I tools/compare_dialogue.py assets/dialogue.txt <file>`.
- ROM table check: `python -I tools/check_rom_tables.py zelda3.sfc` finds the port's item-menu and item-message tables in the original ROM.
- Read-only check: `zelda3.exe zelda3.sfc` runs the ROM-comparison mode. It covers menus only, because it freezes as gameplay starts.
- Write guard (rule 1 during play): `WriteGuard = 1` in `zelda3.ini`. After a session, read the `# write guard` lines in `access_speech.log`. Self-test: `zelda3.exe --access-test-write-guard`.
- Scripted game tests: `tools/game_tests/` (its `README.md` lists every script and test settings file). Before any run, follow `docs/TESTING.md`, "Scripted game tests": brief the owner first and back up the save.
- Details are in `docs/TESTING.md`.

## The players and how things are verified

The owner and players are blind and use screen readers. Verify behaviour through text:

- the `[speech]` lines in the game's console window;
- `access_speech.log` (with `LogSpeech = 1`);
- NVDA's Speech Viewer.

Never put information only on screen. When writing test steps, say whether a menu is vertical or horizontal and which keys move through it.

### Anything about images

The owner's standing rule (2027-01-01): any work on what something looks like uses **both** the methods of the `describeme` skill **and** the game's own code, unless the owner says otherwise for that piece of work. That covers naming what is drawn, describing people, places, exits, maps and scenery, and checking a claim about the screen.

- **The code first:** list what it says is there.
- **Then the pictures,** as the skill's "Pictures" section says: Claude's own look written down, Gemini's separate look, then a comparison, looking again where they differ.
- **Neither alone is enough.** The code knows what is there; only the picture shows what a player can make out. Labels in the source are clues, never the answer (`docs/NAVIGATION_DATA.md`, "Labels in the source").
- **This project's rules on wording win** over the skill's: `docs/SPEECH_RULES.md`.
- **Free sources before paid looks.** The skill's `references/game-artwork.md` has the order of work that needs the fewest passes. Tell the owner the likely cost before a round that could pass a dollar.
- **After every such session,** at the owner's wish (2027-01-01): write down what was done, how, and which techniques helped, in the doc it belongs to here and in the skill (`references/learning.md`, "After an analysis session").
- **Where the skill is:** in the owner's private GitHub repository `unexplainedentity/describeme`, cloned to `.claude\skills\describeme` in the user folder. If it's missing, clone it there (`docs/MOVING.md`) before starting image work. Without access to it, ask the owner.

## Guiding principle

First and foremost, give a blind player the experience of a first-time sighted player: what the screen shows and what a newcomer could work out from it, no more (no hints or knowledge they wouldn't have). Where that alone would make no sense to a blind player, flag it to the owner as a possible adjustment; don't decide it alone. Details and examples: `docs/SPEECH_RULES.md`, "Guiding principle".

## Hard rules

1. **Mod code never writes game memory**: not `g_ram`, `g_zenv.sram`, VRAM, or any game variable, and it never calls game functions that do. Replays, snapshots and the ROM-comparison mode depend on this.
2. **Keep upstream edits minimal.** Mark each one `// ACCESS:` and add it to `docs/UPSTREAM_PATCHES.md` in the same commit.
3. **Only `src/access/speech.c` includes `prism.h`.** Speak through `Speech_Say`, and only on the main thread.
4. **No per-frame allocation or string building.** Build text only when something will be spoken.
5. **Follow `docs/SPEECH_RULES.md`.** Change the rules only with the owner's agreement, and update the doc with the code.
6. **Read the source of truth**: RAM, save RAM and the game's own tables, not pixels. Player names always come from save RAM.
7. **Never commit** ROMs, `zelda3_assets.dat`, `assets/dialogue*.txt`, saves, speech logs or dialogue dumps, and never paste game dialogue into code, docs or tests. Refer to messages by id. See `docs/LEGAL.md`.
8. **New mod key commands** follow `docs/INPUT.md` §6. Check `docs/KEYS.md` first: it lists every key in use, and must be updated with any binding change. Never default to Insert or Caps Lock, the screen reader modifier keys.
9. **Never copy someone else's work** without a license that allows it or the owner's say-so. This covers code, text, docs, designs, speech wording and sounds from other projects, including other accessibility mods. When unsure, ask the owner first. See `docs/LEGAL.md`, "Other people's work".

## Layout

- `src/access/access.c`: entry points, screen tracking, menu, naming and dialogue speech, the dump tool.
- `src/access/screens_items.c`: the item menu (Start in play).
- `src/access/pickups.c`: pickups shown without a message (rupees, bombs, hearts and so on).
- `src/access/status.c`: the HUD keys (hearts and magic, rupees, Y item, bombs/arrows/keys) the spoken countdowns and the floor label.
- `src/access/shops.c`: shops, the items for sale and their prices.
- `src/access/archery.c`: the Dark World archery game, what each shot hit and the shots left.
- `src/access/digging.c`: the Dark World digging game, each treasure and its side, and digs that fail.
- `src/access/credits.c`: the ending, its captions, the scrolling credits, "Quest History" and "The End".
- `src/access/dungeon_map.c`: the dungeon map, its rooms read from the game's tiles and the cursor over them.
- `src/access/map_place.c`: the words for where Link is on the Light World's map.
- `src/access/nav_scan.c`: what is around Link, in view and in the whole area or room.
- `src/access/bump.c`, `touch.c`: the sound of walking into something solid, and the name of it.
- `src/access/torches.c`: the sounds of torches being lit and going out, and of the room when all burn or none does.
- `src/access/light.c`: what the lamp's light touches in dark rooms, in sound.
- `src/access/artwork.c`: what a thing in a room is, by the way it is drawn.
- `src/access/pathfinder.c`, `numbers.c`, `route.c`, `path_log.c`: the list of things to go to, the beacon that leads there, the numbers of the things, finding the way, and the beacon's log.
- `src/access/cues.c`, `cue_bank.c`: the mod's sound device and mixer, its sounds, and the names of the kinds of things.
- `src/access/speech.c`: the Prism wrapper.
- `src/access/text_decode.c`: dialogue alphabet to UTF-8, pages, choices, names.
- `docs/`: all documentation.
- `tools/compare_dialogue.py`: decoder check.
- `tools/check_rom_tables.py`: ROM table check.
- `tools/make_sounds.py`: makes the sounds in `sounds/` from scratch: the arrival sound, the bump, the torches, what the lamp shows, and the alert.
- `sounds/`: the sounds the mod uses, the only place it looks. `sounds unused/`: alerts and beacon sounds kept for later, made from scratch (its `README.txt`).
- `tools/beacon_log.py`: sums up `access_beacon.log`, how the beacon was followed in real play.
- `tools/artwork/`: draws every room with the game's own code and makes the table of what each tile shows.
- `tools/game_tests/`: scripted game tests, test-save makers, diagnostic-build tools and test settings files.
- Upstream code is in `src/`, `snes/`, `assets/` (Python extraction tools) and `third_party/`.

## Conventions

- C11, MSVC x64.
- Mod files include upstream headers as `"../name.h"`.
- License: MIT, like upstream. Prism (MPL-2.0) and SDL2 (zlib) are downloaded by CMake, never committed.
- Work on the `accessibility` branch. `upstream` is snesrev/zelda3; `origin` is the owner's fork.
- Commit only when the owner asks.
