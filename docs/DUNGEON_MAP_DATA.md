# Dungeon map data

What the game's fourteen dungeon maps hold, and the rules by which the mod reads rooms from them. Checked on 2026-12-20 at the owner's request, after the first version read some rooms wrongly, and before it was corrected. The wording rules are in `SPEECH_RULES.md`, "Dungeon map"; what the screen shows is in `UI_SCREENS.md`, "Maps and flute".

**Status:** the rules in section 5 are built (`src/access/dungeon_map.c`, 2026-12-20), and section 4 is kept as the record of what they correct.

Checked against upstream commit `45a149d8` and the US ROM. Line numbers in `src/messaging.c` include the mod's edits.

## 1. How a map is stored

- **A floor is 5 by 5 squares,** one game room each (`kDungMap_FloorLayout`; `0xF` is an empty square). A faint grey grid is drawn over them on screen.
- **A square is four quarters,** one 8 by 8 pixel tile each (`kDungMap_Tiles`, `kDungMap_Tab23`; `DungeonMap_DrawSingleRowOfRooms`, `src/messaging.c:1688`). Nothing in the data says which quarters make one room or where the doorways are: that is only in the pictures.
- **A quarter is drawn** once explored, or always with the map item, dark if unexplored. The light and dark pictures of every square have the same outline. The marks show only in the light one.
- **The marks** are 117 stairs (2 pixels; one of them, in room `0x42`, is 1 pixel), 24 entrances (10 pixels) and 12 red chest marks (8 pixels).
- **Where Link is:** his dot is placed in 16 steps each way inside his square (`DungeonMap_DrawRoomMarkers`, `:1777`).

## 2. Every floor

With the rules in section 5 and everything explored. "To nothing" counts doorways and passage ends that touch nothing. A link is counted once for both sides.

| Map | Floor | Squares | Rooms | Passages | Links | To nothing | Stairs | Entrances | Chest mark |
|---|---|---|---|---|---|---|---|---|---|
| Castle Dungeon | 2F | 1 | 1 | 0 | 0 | 1 | 1 | 0 | 0 |
| Castle Dungeon | 1F | 3 | 4 | 0 | 1 | 1 | 3 | 0 | 0 |
| Castle Dungeon | B1 | 4 | 6 | 0 | 6 | 0 | 2 | 0 | 0 |
| Hyrule Castle | 2F | 1 | 1 | 0 | 0 | 0 | 1 | 0 | 0 |
| Hyrule Castle | 1F | 6 | 6 | 0 | 8 | 0 | 2 | 3 | 0 |
| Hyrule Castle | B1 | 4 | 7 | 0 | 7 | 0 | 2 | 0 | 1 |
| Hyrule Castle | B2 | 1 | 1 | 0 | 0 | 0 | 2 | 0 | 0 |
| Hyrule Castle | B3 | 1 | 1 | 0 | 0 | 0 | 1 | 0 | 0 |
| Eastern Palace | 2F | 4 | 6 | 0 | 5 | 0 | 1 | 0 | 0 |
| Eastern Palace | 1F | 8 | 15 | 0 | 22 | 0 | 1 | 1 | 1 |
| Desert Palace | 2F | 3 | 6 | 0 | 4 | 0 | 1 | 0 | 0 |
| Desert Palace | 1F | 1 | 2 | 0 | 1 | 0 | 1 | 1 | 0 |
| Desert Palace | B1 | 6 | 16 | 0 | 17 | 0 | 0 | 3 | 1 |
| Tower of Hera | 6F | 1 | 1 | 0 | 0 | 0 | 1 | 0 | 0 |
| Tower of Hera | 5F | 1 | 1 | 0 | 0 | 0 | 2 | 0 | 0 |
| Tower of Hera | 4F | 1 | 1 | 0 | 0 | 0 | 2 | 0 | 1 |
| Tower of Hera | 3F | 1 | 3 | 0 | 2 | 0 | 1 | 0 | 0 |
| Tower of Hera | 2F | 1 | 1 | 0 | 0 | 0 | 3 | 1 | 0 |
| Tower of Hera | 1F | 1 | 4 | 0 | 2 | 0 | 1 | 0 | 0 |
| Agahnim's tower | 7F | 2 | 3 | 0 | 2 | 0 | 1 | 0 | 0 |
| Agahnim's tower | 6F | 1 | 2 | 0 | 1 | 0 | 2 | 0 | 0 |
| Agahnim's tower | 5F | 1 | 4 | 0 | 3 | 0 | 2 | 0 | 0 |
| Agahnim's tower | 4F | 1 | 3 | 0 | 2 | 0 | 2 | 0 | 0 |
| Agahnim's tower | 3F | 1 | 3 | 0 | 2 | 0 | 2 | 0 | 0 |
| Agahnim's tower | 2F | 1 | 3 | 0 | 2 | 0 | 1 | 1 | 0 |
| Agahnim's tower | 1F | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
| Palace of Darkness | 1F | 7 | 14 | 0 | 17 | 0 | 7 | 1 | 1 |
| Palace of Darkness | B1 | 7 | 11 | 2 | 7 | 0 | 7 | 0 | 0 |
| Swamp Palace | 1F | 2 | 2 | 0 | 0 | 0 | 2 | 1 | 0 |
| Swamp Palace | B1 | 9 | 14 | 5 | 24 | 1 | 6 | 0 | 1 |
| Swamp Palace | B2 | 2 | 5 | 1 | 5 | 0 | 4 | 0 | 0 |
| Skull Woods | B1 | 8 | 21 | 0 | 20 | 0 | 4 | 4 | 1 |
| Skull Woods | B2 | 1 | 1 | 0 | 0 | 0 | 0 | 0 | 0 |
| Thieves' Town | 1F | 2 | 2 | 2 | 3 | 0 | 0 | 0 | 0 |
| Thieves' Town | B1 | 8 | 12 | 0 | 21 | 0 | 2 | 1 | 0 |
| Thieves' Town | B2 | 2 | 6 | 0 | 6 | 0 | 1 | 0 | 1 |
| Ice Palace | 1F | 1 | 2 | 0 | 1 | 0 | 1 | 1 | 0 |
| Ice Palace | B1 | 3 | 4 | 2 | 5 | 1 | 2 | 0 | 0 |
| Ice Palace | B2 | 3 | 3 | 3 | 4 | 0 | 3 | 0 | 0 |
| Ice Palace | B3 | 3 | 3 | 2 | 4 | 0 | 4 | 0 | 0 |
| Ice Palace | B4 | 3 | 5 | 0 | 4 | 0 | 3 | 0 | 0 |
| Ice Palace | B5 | 4 | 5 | 1 | 5 | 0 | 2 | 0 | 1 |
| Ice Palace | B6 | 3 | 3 | 1 | 3 | 0 | 1 | 0 | 0 |
| Ice Palace | B7 | 1 | 1 | 0 | 0 | 0 | 0 | 0 | 0 |
| Misery Mire | 1F | 2 | 2 | 2 | 2 | 0 | 2 | 1 | 0 |
| Misery Mire | B1 | 13 | 24 | 2 | 35 | 0 | 4 | 0 | 1 |
| Misery Mire | B2 | 3 | 7 | 0 | 6 | 0 | 2 | 0 | 0 |
| Turtle Rock | 1F | 5 | 8 | 1 | 9 | 0 | 1 | 1 | 0 |
| Turtle Rock | B1 | 6 | 12 | 0 | 15 | 0 | 2 | 2 | 1 |
| Turtle Rock | B2 | 4 | 4 | 0 | 3 | 1 | 1 | 1 | 0 |
| Turtle Rock | B3 | 2 | 2 | 0 | 1 | 1 | 0 | 0 | 0 |
| Ganon's Tower | 7F | 2 | 2 | 0 | 1 | 0 | 1 | 0 | 0 |
| Ganon's Tower | 6F | 3 | 6 | 0 | 5 | 0 | 3 | 0 | 0 |
| Ganon's Tower | 5F | 4 | 7 | 0 | 5 | 0 | 3 | 0 | 0 |
| Ganon's Tower | 4F | 3 | 8 | 0 | 7 | 0 | 2 | 0 | 0 |
| Ganon's Tower | 3F | 3 | 6 | 0 | 6 | 0 | 2 | 0 | 0 |
| Ganon's Tower | 2F | 1 | 1 | 0 | 0 | 0 | 3 | 1 | 0 |
| Ganon's Tower | 1F | 9 | 26 | 0 | 22 | 0 | 3 | 0 | 1 |
| Ganon's Tower | B1 | 1 | 4 | 0 | 3 | 0 | 1 | 0 | 0 |
| **All** | 59 floors | **186** | **334** | **24** | **336** | **6** | **117** | **24** | **12** |

The squares hold 186 different game rooms; no room is on two maps or on two floors.

## 3. The map against the real dungeons

Worked out from the game's own data: every room was loaded by the game's code with no window, and every way in was followed through doors, stairs, pits and warps, with locked doors counted as open. Three Swamp Palace rooms (`0x06`, `0x16`, `0x66`) were checked from their door and stair data only.

- **Every room on the maps can be reached,** on the floor the map gives it.
- **Three rooms are not on their map,** and the game shows another in their place (`kDungMap_Tab21`, `kDungMap_Tab22`): `0x89` as `0xA9`, `0xA7` as `0x77`, `0x4F` as `0xBE`. The floor is right in all three (`src/dungeon.c:7044`).
- **The map can't open** in houses, caves and room `0x00` (`Module07_00_PlayerControl`, `src/dungeon.c:6605`). No room of `0x100` or over belongs to a dungeon, and room `0x0F` is never reached.
- **Castle Dungeon and Hyrule Castle swap maps** at the north door of room `0x51` (`cur_palace_index_x2 ^= 2`, `src/dungeon.c:2131`). The door back, in room `0x41`, has no such mark, so going back through it would leave Link on a map without his room. Its shutter never opens again, so normal play can't do this.
- **A room drawn as one is never partly explored.** Both rooms with blast walls (`0x58`, `0x7C`) and every entrance were included.

**Items** (`src/misc.c:747`; chest data in `assets/dungeon/`). Each counts only for the dungeon it is found in.

| Dungeons | Map | Compass |
|---|---|---|
| Castle Dungeon, Agahnim's tower | no | no |
| Hyrule Castle | yes | no |
| The other eleven | yes | yes |

So the skull never shows in Agahnim's tower. Elsewhere it goes once the boss is beaten (`DungeonMap_DrawBossIcon`, `src/messaging.c:2004`).

**Where the map itself is misleading.** A sighted player sees the same, so these are not faults of the mod:

- **Stairs marks that aren't stairs:** four in Skull Woods B1 (rooms `0x56`, `0x58`, `0x67`, `0x68`). These are the rooms where Link drops in through holes, and the mark is near where he lands. That it was meant as a landing is inferred.
- **A big chest mark with no big chest:** Hyrule Castle B1, room `0x71`, which holds an ordinary chest. The other 11 are real.
- **Real stairs with no mark:** rooms `0x64`, `0xC4`, `0xB4`, and one of the two in `0x31` and in `0x87`.
- **Real links not drawn:** Castle Dungeon `0x02` to the Sanctuary `0x12`; Desert Palace `0x43` to the boss's room `0x33`; inside Skull Woods `0x58`, the blast wall between northwest and southwest.
- **Openings to nothing,** six: four are real ways out (rooms `0x41`, `0x12`, `0xC4`, `0xB4`), and two are dead ends (Swamp Palace `0x16`, the middle passage; Ice Palace `0x1E`, the west end).
- **An unexplored entrance** looks like a doorway at the bottom of its room, because the arrow is drawn in the room's dark blue. With the map item, 23 entrances do this, and 4 stairs in the same way.

## 4. What the first version said wrongly

It gave each quarter to one room, joined quarters that touch along 5 pixels or more, and took a room's size from the quarters it touches. That went wrong here, everything explored:

| Floor | Room | Said then | On screen |
|---|---|---|---|
| Castle Dungeon 1F, center | `0x12` | "Large" | Tall and narrow |
| Castle Dungeon B1, lower right | `0x32` | "Large" | Wide and narrow |
| Hyrule Castle 1F, middle right | `0x52` | an opening north | No opening there |
| Hyrule Castle B1, center | `0x72` | "Wide, north half" | Small, in the middle of the north side |
| Swamp Palace B1, upper center | `0x16` | one room | Three separate passages |
| Swamp Palace B1, center | `0x26` | one room, 2 stairs | Two separate passages, a stair each |
| Swamp Palace B2, upper center | `0x66` | an opening between two rooms | A black gap; in the game, a solid wall |
| Palace of Darkness 1F, bottom center | `0x4A` | one wide room | Three separate small rooms |
| Skull Woods B1, lower center and right | `0x57`, `0x58` | no opening between them | A doorway, broken only by the grey grid line; a real door |
| Turtle Rock 1F, bottom right | `0xD6` | "Tall" | Small, in the middle of the west side |
| Turtle Rock B1, middle left | `0x13` | two rooms | One tall room |

Also:

- **Passages split in two:** one line was read as two rooms in Palace of Darkness B1 (`0x4B`) and Misery Mire 1F (`0x97`, `0x98`).
- **A wide opening missed:** Desert Palace B1, bottom center (`0x84`), has an opening to the east 5 pixels tall. When the room beyond isn't drawn, it said nothing of it.
- **"Not shown." could block the way:** on a part-explored floor without the map item, the arrows couldn't always reach every room.

## 5. The rules

1. **A room is one connected piece of the picture.** Pieces in two quarters of a square are one room when they touch along 5 pixels or more, or where there is no neck between them (they touch along 4 or more pixels, the full width of the narrower one) and the game always marks both quarters explored together.
2. **A sliver** of 4 pixels or fewer at a quarter's edge belongs to what it touches in its square, and is ignored if that isn't drawn.
3. **A passage** is a shape whose biggest filled square is 3 by 3 pixels or less. Rooms start at 4. A passage goes on across a quarter's edge if the game always marks both quarters explored together (`kLayoutQuadrantFlags`, `kQuadrantVisitingFlags`, `src/dungeon.c:114`).
4. **Size and place come from the drawn box,** without doorways: 9 pixels or more is wide or tall. The place is the corner, the side ("north side") or "in the middle", from where the box's center is.
5. **An opening** is where a shape touches another one, or a run 2 to 6 pixels wide at the edge that either widens into the room behind it or is the end of a passage.
6. **A doorway broken only by the grid line** between two squares is an opening, from both sides. This happens once, in Skull Woods B1. A gap inside a square is a gap.
7. **Link's room** is the shape under his dot, or else the nearest in his square. If his square isn't on the map, nothing is said of him. His place in the room is measured on the drawn box, leaving out a direction where the box is 3 pixels or less across (`LinkInRoom`).
8. **The cursor remembers the opening it went through,** to the pixel, so the opposite arrow goes back. Two shapes sharing a quarter are ordered by where they are drawn.
9. **The skull** belongs to the room in its square, even if it is drawn beside it (Agahnim's tower).

**Limits that matter:** 2 pixels is the usual doorway; 4 in Swamp Palace B1 (`0x34`, a neck between two wide rooms, which stay two), 5 and 6 in Desert Palace B1. The smallest contacts that join are 5, three times, all in Castle Dungeon. One sliver exists, of 2 pixels. One passage is 3 thick, because of an entrance's arrow (`0x98`); thirteen rooms are 4.

**One line said as two passages, on purpose:** Ice Palace B1, B2 and B3, and Thieves' Town 1F. The two parts are explored at different times.

## 6. How the rules were checked

They were first tried in a Python copy, outside the mod. Its version of the first rules gave the same words as the mod for all 357 rooms, so the copy could be trusted. The results:

| Check | Result |
|---|---|
| Everything explored, 59 floors | 358 shapes; every opening has its other side; no room out of reach |
| 11,021 shapes with neighbours missing | No opening invented. One, in Desert Palace B1, changes from "by the north wall" to "middle" |
| 3,480 random part-explored floors without the map item | Rooms out of reach on 364 with one press, on none with a second press that jumps |
| 371 floor states from the 13 chapter replays | 1 with one press, none with two |
| 36,201 moves through openings | The opposite arrow goes back every time |
| 895 places Link stood in the replays | His dot is on a shape in 885, and within 2 pixels in the rest |

**Three reviewers** (agents) then questioned the rules, each from one side, and gave a verdict after my answers:

- **The picture:** its own reader over all 59 floors, and 13,972 states. It found a visible opening lost, a wide one missed, the Turtle Rock room, and the wrong sizes. Verdict: no objection.
- **The whole game:** section 3. It found the marks that mislead, and that the Swamp Palace gap is a wall. Verdict: no objection.
- **The player's ears:** it sketched seven floors from the words alone, then looked. It found the false "Large" rooms, "north" sounding like an opening, and the arrows not going back. Verdict: no objection, with wording choices for the owner.

**Where they disagreed:** the picture and ears reviewers wanted the Swamp Palace B2 gap (`0x66`) linked, like the Skull Woods one. It is not, because the gap is black rather than the grid line, and the wall there is solid. That change came after their verdicts.

**The C code against the copy,** once built: the same words for 8,932 rooms and the same answer to 71,456 presses, on 2,320 floor states, most of them random. Then `dungeon_map_floors.c` and the game itself (`TESTING.md`, "Test status").

**Not checked:** a controller, or the widescreen setting in play.

A copy of the programs and their data is in `tmp\dungeon-map-review-2026-12-20` on the owner's computer (not committed: it holds game data).

## 7. What the check program covers

`tools/game_tests/dungeon_map_floors.c`, `-Mode check`:

- every floor all explored, then each part that the game marks at once drawn alone, then 60 random states;
- the pixels against the game's tilemap; every opening's other side; no opening that the full map doesn't have; no room partly explored;
- two presses reach every room, and the opposite arrow goes back;
- Link in every room of every map, and in `0x89`, `0xA7` and `0x4F` (its northeast only, the one part that can be reached);
- Link's room not on the map: Castle Dungeon's index with room `0x51`, 2F.

The south half of `0x42` and the east half of `0x38` are sealed and not drawn, so Link is not put there. `0x98` marks only its south half on the way in, though its layout says the whole room; nothing there joins north to south.

## 8. The owner's answers

All given on 2026-12-20, and in `SPEECH_RULES.md`, "Dungeon map": "Beyond." on the second press; "Long passage"; "1 of 2"; "South, no wall."; the place in the square in Brief; and the misleading marks kept as drawn.
