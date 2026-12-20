# Project plan

This is the owner's plan for the project, written on 2026-12-03 and added here on 2026-12-11 in the owner's words, unchanged; only headings and blank lines were added. Goals added since then are dated. It is the source of the project's requirements. This copy is the one to keep up to date: when the scope or the order of goals changes, change it here. Decisions made since the plan are in `SPEECH_RULES.md` ("Decided") and the progress so far in `README.md` ("Status").

## Plan:

I want to make Zelda: A Link to the Past fully playable by blind/visually impaired people using the Zelda 3 PC port by Snesrev at:

https://github.com/snesrev/zelda3

We will start out by building and doing a deep dive and creating thorough documentation on the code base, infrastructure, in line with the project scope outlined below.

These documents will always point to the relevant source, so no one is left guessing. This includes:

Code base structure - the exact location(s) of where to look for a table, memory mapping, etc. These are to be regularly updated with new important findings.

Any rules (how something should be spoken/presented to the player, things to avoid, etc).

## Project scope:

Full speech support for all UI elements piped through the Prism Abstraction Library at:

https://github.com/ethindp/prism

A full sound experience, using rich audio queues to enable full autonomous navigation/pathfinding through the world where there is a visual equivalent. I.E, a dungeon entrance/exit, an item pickup, bombable wall, platform to jump to, etc.

Further enhance navigation by providing audio indicators for walls, openings etc.

Provide accessible support for puzzles and any potential means to support them that line up with a sighted player's experience.

If possible, support both the use of a keyboard or game controller for full mod functionality, the port has built-in controller support already. Depending on what's available, for controller this may mean needing to gate mod functionality behind a chord/modifier system.

## Goals

Below is a loosely defined order of goals which may be subject to change according to findings and immediate needs. This is not necessarily an exhaustive list.

### 1) Text hooking.

We will need to navigate menus to even begin a new game, as well as implement support for the on-screen naming keyboard. From there, move on to in game dialogue, like the opening text sequence.

I will review what needs to be handled next in the text category as we go, since huge chunks of the game will not be unlocked for me yet. I may be able to procure saves to help with this.

### 2) Pathfinding.

This is where the foundation of navigation will be built. I will need to start looking into sourcing sound libraries, as well as potentially look at AI sound generation.

Added 2026-12-19. Once the mod has sounds, an audio glossary, so that the player can check what each sound means at any time. See `ARCHITECTURE.md`, "Mod menu".

### 3) Combat.

This could take a substantial amount of work, based on what kinds of handling we will need to implement for a per-item use case. We may need to consider this ongoing.

### 4) Audio description for cutscenes.

This will happened once the game is in a solid state of playability. There will probably not be much work to handle, since I expect cutscenes to be fairly minimal for the era.

Added 2026-12-20. Scenery belongs to this milestone too, as it is mostly there for immersion. The first example is the picture behind the dungeon map's list of floors (`SPEECH_RULES.md`, "Dungeon map").

### 5) Any leftovers, code we can make more efficient, etc.

### 6) Translations (potential).

Added 2026-12-19. Translating the mod into other languages is a potential milestone after the main project is done, subject to what sort of demand exists for it then.

This milestone starts with a full sweep of the mod and the game to consolidate the mod's labels: find every phrase the mod speaks and move them all into one list, which can then be translated. The sweep is part of this milestone only, so it is done only if there is demand for translations. What it would involve: `ARCHITECTURE.md`, "Notes for later milestones".
