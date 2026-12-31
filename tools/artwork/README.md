# What the artwork shows: the tools

They find out what each thing drawn in a room is, and make the table behind the names for bumps (`src/access/artwork.c`). Written 2027-01-01. The names and what was found: `docs/ARTWORK_NAMES.md`. The rule for all such work: `CLAUDE.md`, "Anything about images".

Everything they write goes to `tmp\artwork\`. The pictures are the game's artwork and are **never committed** (`docs/LEGAL.md`). The table holds only numbers and may be.

- **`rooms.c`, `hook.py`, `run.ps1`:** draw every room with the game's own code, with no window. `hook.py` makes a copy of `src/dungeon.c` whose drawing routine is wrapped: each thing is drawn twice, the second time over changed tiles, so that every tile it touches is known. For each room come out a picture and the notes: which thing drew each tile, the tile, and whether it is solid.
- **`themes.py`:** which artwork set each room is seen with, from the dungeon maps, entrances and doors.
- **`artwork.py`:** counts the things, makes large pictures without words, holds the names, and writes the table.

## The whole way

From the repo's root, after a Release build. All of it takes under a minute.

```
powershell -ExecutionPolicy Bypass -File tools\artwork\run.ps1 -Mode layout > tmp\artwork\layout.txt
python tools\artwork\themes.py tmp\artwork\layout.txt > tmp\artwork\themes.txt
powershell -ExecutionPolicy Bypass -File tools\artwork\run.ps1 -Mode rooms -List ..\themes.txt -NoBuild > tmp\artwork\rooms.txt
powershell -ExecutionPolicy Bypass -File tools\artwork\run.ps1 -Mode opened -List ..\themes.txt -NoBuild > nul
python tools\artwork\artwork.py things tmp\artwork\rooms.txt
python tools\artwork\artwork.py panels tmp\artwork\rooms.txt tmp\artwork\panels
python tools\artwork\artwork.py names tmp\artwork\rooms.txt
python tools\artwork\artwork.py table tmp\artwork\rooms.txt
```

Run these from cmd or Git Bash: Windows PowerShell's `>` writes UTF-16, which Python can't read here.

- **To change a word:** change it in `src/access/artwork.c` (`kWords`) and in `NAMES` or `BY_SET` in `artwork.py`. Without a new thing, the table stays as it is.
- **To name another thing:** add its number in `artwork.py` and its word in `artwork.c`, then run `table`.
- **Other modes of `rooms.c`:** the blue and orange blocks switched over, the screen as played with people and enemies, and the store of tiles. Its header tells.

## What helped

- **Large pictures from the start.** The first sheets had 24 small crops each, and most plain mistakes came from that. `panels` makes one large picture for each thing.
- **The whole room at once.** A statue's use, a throne, a smith's anvil are plain when the room is seen, and in the code of what stands there.
- **`withpeople`** shows what lies over the background: the lever that is a statue's tongue, and the statue that can be pushed, drawn like the others.
- **A tile and its set tell the thing** in 99.6% of cases, so the mod needs no more than a table.
- **Doubting numbers that are too tidy.** "One torch in every dark room" was a mistake of `hook.py`, which put the torches that can be lit in one wrong place. The table wasn't touched by it, and is the same since the correction (2027-01-01).
- **Checking in play:** `bumps.c`, modes `names1` to `names13`, lists what is still an "Obstacle", with the sprites and tiles beside Link. That settled the last 60 cases without one paid look. A picture of each new name as it is said found no wrong one, but showed what had been forgotten: opened chests and the sides of stairs. Both have their words now; `-Mode opened` draws the chests that way.
- **How to get the names themselves with few passes:** the describeme skill, `references/game-artwork.md`.
