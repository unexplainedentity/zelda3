# What the artwork shows

The names of things drawn in rooms, so that a bump says "Table" or "Statue" and not "Obstacle". Indoors only; outdoors follows. **Built 2027-01-01,** and the owner agreed to the words the same day.

- **In the mod:** `src/access/artwork.c` looks up the tile Link walked into, with the room's artwork set, in a table made from all 265 rooms (`artwork_table.h`). `touch.c` says the word.
- **The tools** that draw the rooms and make the table: `tools/artwork/`, with a `README.md` on the whole way and what helped.
- **In play** (13 chapters): 1 of 1,321 names indoors is still "Obstacle"; before, it was about 300. Of 117 pictures taken as a new name was said, none showed a wrong name.

**Decided by the owner (2027-01-01):** a bump says the detail every time, "Turtle statue.", not only "Statue." or the detail once. As before, a name longer than eight letters comes with every second bump while he goes on pushing (`NAVIGATION_SOUNDS.md`, "Touch speech").

## How it was made

Under the rule for image work (`CLAUDE.md`, "Anything about images"):

1. **The code.** A tool (`tools/artwork/`) drew all 265 rooms that hold anything with the game's own code, without people, enemies or Link, and noted which of the room's things drew each tile.
2. **The pictures.** Things drawn alike were merged: 97 pictures of standing things (S) and 52 of things on walls (W), numbered, with no labels on them. Claude wrote down its own look first. Then Gemini (`gemini-4-carbon`) described the same sheets without seeing that list or the labels. Both are in the describeme job `2027-01-01-zelda-3-indoor-things`.
3. **The comparison.** Where the two differed, the picture was enlarged and looked at again. What stayed open is marked below, and gets the wider word or none.

Together the pictures cover 92% of the places called "Obstacle" indoors, not counting pots and the lamp's mask in dark rooms. That counts every place beside something solid in all rooms, not how often a player gets there.

## Standing things

Thing: the number the room's data uses (`NAVIGATION_DATA.md`, "Labels in the source"). Set: the room's artwork set (`aux_tile_theme_index`), given only where it changes what the number looks like.

| Name | Thing | What the picture shows |
|---|---|---|
| Railing | `22`, `69`, `5F`, `8A`; `2F`, `30`, `6C`, `6D` | A low rail, with or without posts. The second four run along the top of a drop |
| Low wall | `5D`, `88` | A thick rounded beam, knee-high, between two square or knobbed ends |
| Block | `5E`, `89`, `134`, and the movable ones | A square stone block with sloped sides. Those that can be pushed look the same |
| Large block | `FAC` | The same, grey, twice as wide and deep |
| Blue block, Orange block | `92`, `B8`; `93`, `B9` | A raised square in its colour. One colour is up while the other lies flat, and only raised ones stop Link. Switched over with the game's own steps and pictured both ways: they differ only in colour |
| Peg | `F96` | A round red stud in a square frame. Already "Peg" in the list |
| Torch | `3D`, `87`, `120` | A white stand with a flame, tall or short |
| Knight statue | `38`, `11D` | A grey figure in horned armour with a shield |
| One-eyed statue | `FEB` sets 5, 7, 12; `124` set 7 | A crouching creature with one big eye, golden or green |
| Tongue statue | `FEB` sets 8, 11, 13 | A grey face with a wide mouth and its tongue hanging out, on a golden base. On four of them the tongue is the switch that Link pulls (sprites `04` and `06`, `PullSwitch_FacingDown`); at rest it looks almost the same, one dark pixel longer |
| Turtle statue | `FEB` set 10 | A fierce face with fangs under a domed top of golden plates, like a shell. Asked with no name offered, four fresh Gemini sessions out of four said turtle (70 to 85% sure). It is what it looks like; that its makers meant a turtle isn't proven, as the game's own turtles (sprite `0x8E`, Turtle Rock) have no such face |
| Beast statue | `FEB` set 14 | A fanged, horned beast |
| Stone face | `FE4` | A small grey head with fangs and an open mouth |
| Golden stand | `FE5` | A brown disc in a golden ring on a square base, with a bright stub on each of its four sides. The stubs are spouts: fireballs start 12 pixels from its middle on those sides, after Link swings his sword (`Sprite_C6_4WayShooter`). The name doesn't say so, as nobody can see it beforehand |
| Pillar | `39`, `75` | A square-topped stone column |
| Table | `DD` sets 1, 3, 10, 20; `123`; plates `FDA` | Wooden |
| Stump table | `DD` set 17 | A tree stump, in the smithy |
| Rock pile | `DD` set 6 | Rounded boulders in a heap |
| White pedestal | `DD` set 7 | A square white top with faint marks, on a raised grey base; three in one room of the Palace of Darkness. **Open:** what it is for. Gemini also said altar and stone chest; nothing in the data opens it |
| Stool | `127`, `3C` | Round, like a slice of a log |
| Counter | `4C`, `8F`, `FD8`, `FD9`; bottles `FDF` | A shop or inn counter |
| Shelf | `4F` | On the wall, with bottles and hanging pots |
| Bookshelf | `FDC` | Two or three rows of books |
| Barrel | `121` | Wooden |
| Bed | `128` | Wooden, pale blanket |
| Fireplace | `129` | A hood, brick sides, a bar across, and an open pot hanging from the bar by its handle. In eight houses, Link's among them |
| Stove | `FDD` | A brick base with a round black pot |
| Water trough | `FDB`, `FCD` | A framed tub of blue water |
| Cage | `FDE` | Eight small boxes of thin upright slats, dark inside, with a pale handle on top; only in the sick boy's house. See "The cages" |
| Tool rack | `FCB` | Tongs and hammers on the smithy's wall |
| Furnace | `FCC` | Full of glowing coals |
| Anvil | `FCE` | A flat metal block with a glowing bar on it. It doesn't have an anvil's shape, but the smith beside it strikes sparks (`Smithy_Spark`) |
| Throne | `124` set 0 | Pink and gold, two side by side on a platform in the castle's throne room (`0x51`) |
| Fountain | `124` set 6 | A brown winged figure in a basin of water |
| Hollow statue | `11C` | Round and grey, on a square base, a face with orange eyes on the front and a wide dark opening on top |
| Pew | `13E` | A long bench with a back |
| Platform | `C1`, `DC` | Raised floor with a border and steps |
| Golden altar, Green altar | `FAD`; `13F` | Golden and ornate; in a cave, green with a red orb between two rows of pillars |
| Barred gate | `F97` | Metal bars from wall to wall, with a lock |
| Pipe opening | `FBA` to `FBD` | The wide mouth of a stone pipe |
| Stone head | `F80` to `F82` | A horned or fanged head in the wall, with or without water pouring from it |
| Grating | `FEC` to `FEF` | A reddish lattice, water running through in some |
| Hole in the wall | `F90`, `F91` | Small, black and ragged, in an ice wall |
| Red curtain | `B5`, `FD4` | Red drapes; `FD4` is the fortune teller's booth, with a crystal ball on the table, which should get a name of its own |
| Dark opening | `FE0`, `FE1` | At both ends of the archery game's curtain |
| Ice crystal | `F95` | Huge, white and violet |
| Rock mound | `FF2` | A huge round heap of grey rock with a bright seam down the middle and two dark hollows |
| Stairs | `21`, `12D`, `12E`, `131` to `133`, `F9C`, `F9D`, `FB3` | Steps between two floor levels, with a side piece on the left and right, which is what Link walks into. Added at the owner's word on 2027-01-01. Stairs set into a wall have a door frame instead, and that is "Wall" |
| Open chest | `F99`, `FB1`, `FF5`, opened | A chest with its lid up, dark inside. Closed ones are in the list as "Chest". Added the same day |
| Ornament | sprite `EE` | A green panel with two crossed golden swords, behind the thrones in Hyrule Castle. It covers a way out until it is pushed aside; the word doesn't tell that (the owner, 2027-01-01) |
| Golden panel | sprite `73` as the Sanctuary's cupboard | Gold with green gems, freestanding. It covers a way out, as the ornament does, and the word doesn't tell that |
| Lever | sprite `21` | The Swamp Palace's switch: a big metal head on a handle, which Link pushes round |
| Ladder | `135` | At the edge of deep water, going down into it. It was called "Wall" |
| Spikes | tile kind `44` | The spiked grey blocks in the floor |
| Dam | `137` | A stone barrier with a face, holding back water; one room (`0x10B`) |
| Edge | the platform he rides on | The rim of the moving platform |
| Nothing | `FAE`, `FE2` | Light on the floor; a mossy ring on the ground |

The golden ornaments `FF6` and `FF7`, the ice hollow `FF9` and the chapel's front `13C` are parts of a wall.

## The second pass

Done on 2027-01-01 at the owner's wish, to weed out the unsure ones.

- **Claude looked again,** at one large panel for each name, and wrote that down first.
- **Gemini, round one:** two separate sessions, neither knowing the other or the first answers, with the pictures in a different order. Plain furniture came out the same again.
- **Round two:** an interview on each of 13 doubtful things. First its parts and candidates with no hints, then the whole room and a list of choices, some of them wrong on purpose.
- **Round three:** a fresh session judged all the names, with 12 wrong ones mixed in. It caught all 12, and said "fits" to 39 of the 50 pictures of ours. Most of the other 11 were small matters, such as "blocks" for "block".
- **The code settled** the tongue, the four spouts, the throne and the anvil (in the table).
- **The fireplace** was Claude's reading; Gemini also said wine press, well and barrel. The sequel A Link Between Worlds shows Link's house again, and [an article about it](https://zeldauniverse.net/2023/11/14/tingles-maps-links-house-a-link-between-worlds/) has something cooking in the fireplace. That is a strong sign, not proof, as it is another game.
- **"White pedestal" and "Orange block"** are fine with the owner as they are (2027-01-01). What the pedestal is for stays unknown: the game's text, the room's data, the stored artwork and the pages that could be read say nothing on it. Three neutral pictures with questions for a sighted person are kept locally (`tmp\artwork\for-a-sighted-person\`).
- **The turtle statue** isn't the village's gargoyle (message `0x7E`), which is horned and winged.
- **"Orange block"** is a brownish orange; Gemini said brown. The switch itself is red or blue. "Brown" would sound like an ordinary block.

### The cages

- **Why they are there:** the boy catches bugs. The game says so in messages `0x104` and `0x105`, and he lends Link his net. That the boxes are for his bugs is an inference: no message mentions them, nor did the pages about the house that could be read.
- **What they are:** Gemini chose "small animal cage" over crate, basket and chair before being told anything about bugs, because of the see-through slats and the handle.

## Things on walls

All are called "Wall". Whether any of them should be named on a bump is a question for the owner; the screen viewer (`PLAN.md`, goal 2) will want them in any case.

- **Clear in both looks:** columns in the wall, blue curtains, twisted roots, lattice windows, stained glass, carved faces, a skull, round holes, pairs of torches, light falling through a window.
- **Open:** two arches or spikes of ice (W42), a pitted or overgrown green wall (W43), a small framed picture or plaque (W44), wall brackets that may be unlit torches (W17, W33).

## Cracks

- **A crack doesn't mean that a bomb opens the wall.** Of the 13 wall pieces drawn as a crack (`FE7` to `FEA`), one is at a wall that a dash or bomb opens. The other 12 have no such wall beside them in the room's data. The worn-looking pieces `B6` and `B7` have none either.
- **The walls that do open** are doors of the types `28`, `2A` and `2E` in the data: 53 of them, counting each side. Where the picture showed them whole, dungeon and house walls have a dark, branching crack, and cave walls only a patch of smaller stones.
- So a sighted newcomer meets false cracks too. This matters for the alerts (`PATHFINDING.md`, "Alerts for hidden things"). Each of the 53 still has to be looked at whole.

## What this corrected

Railings that touch a wall were called "Wall", at about 6,500 places along them. They are "Railing" now.

## What is left indoors

- **"Obstacle"** is said once in 1,321 names in the chapters, where Link takes hold of the Swamp Palace's lever from a corner. In rooms the chapters never enter, something unknown may still turn up.
- **In a dark room with neither the lamp nor a lit torch,** everything is an "Obstacle", also walls, pots, chests, doors and people (the owner, 2027-01-01). The screen is black there, with not even Link on it. What glows by itself keeps its name, such as a crystal switch (`NavScan_Shines`). The pathfinder's list and beacon work as in the light.
- **Goods in a shop** get only the bump, because `shops.c` names them.
- **Things on walls** are still all "Wall" ("Things on walls").

The last cases, from 62 down to 1, took no paid look: `bumps.c` printed the sprite and the tiles beside Link for each "Obstacle", and a picture and the code of each told the rest.
