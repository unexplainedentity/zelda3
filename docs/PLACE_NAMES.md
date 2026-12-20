# Place names

What every place in the game is called, who calls it that, and when a player first sees the name. Researched 2026-12-19, before the dungeon map was designed, at the owner's request. It names places only; how to find and reach them is for the navigation milestone (`NAVIGATION_DATA.md`).

Checked against upstream commit `45a149d8`, the US ROM, pictures of the game drawn by its own code with no window, and all 13 reference chapters replayed the same way. Message numbers are ids (`TEXT_SYSTEM.md`).

## 1. In short

- **The game never puts a place's name on screen when Link arrives.** Names come only from signs, messages, the ending and the manual.
- **The dungeon map shows no name.** Its heading is "LEVEL" and a number in the eight Dark World dungeons, and "MAP" everywhere else (section 3).
- **The same numbers are on the world map:** 1 to 7 mark the Dark World dungeons still to do (section 4).
- **The end credits list thirteen dungeon places by name**, the eight Dark World ones with their level number. This is the game's only official list (section 2).
- **Four dungeons are named nowhere before the credits**, not even in the manual: Swamp Palace, Skull Woods, Thieves' Town and Misery Mire.
- **Houses and caves mostly have no name.** Of their 95 entrances, 19 are named by the game, the credits or the manual (section 6).
- **The mod could name any of them:** the game always knows which dungeon, area, entrance and room Link is in (section 7). But the names would have to be written into the mod: apart from the credits' dungeon list, nothing the game loads ties a name to a place.

### Where names come from

| Source | What it gives | Standing |
|---|---|---|
| The game's messages and signs | Major places, a few shops and houses | What a first-time player sees |
| The ending: scene captions (`kEnding0_Data`, `src/ending.c:2568` `Credits_AddEndingSequenceText`) and "Quest History" (`kEnding_Credits_Text`, `:2517` `Credits_AddNextAttribution`) | Fourteen places and thirteen dungeon rows | Official, but seen only at the very end |
| US instruction manual (Nintendo's PDF, CLV-P-SAAEE) | Five dungeons, several places, and every symbol on the dungeon map (pages 33, 34) | Official, and a player at the time had it beside them |
| Upstream's labels: `kPalaceNames`, `kAreaNames`, `kEntranceNames` (`assets/tables.py:539`, `:560`, `:722`) | A label for every dungeon, area and entrance | Written by fans for the asset tools. Some are jokes and some are wrong (section 8). Not for speech |

## 2. Dungeons

The index is `cur_palace_index_x2 >> 1` (`RAM_MAP.md` section 5.2). The credits take each row's count from `deaths_per_palace` through `kEnding_Func9_Tab2` (`src/ending.c:2518`), which ties each name to its index.

| Index | Map heading | Name in the credits | Named during play | Manual |
|---|---|---|---|---|
| 0 | MAP | Castle Dungeon | "sewers" `0x29`; "Sanctuary" `0x21`, `0x29`, `0x2A` | "Dungeon and sewers of Hyrule Castle", "Sanctuary" |
| 1 | MAP | Castle of Hyrule | "Hyrule Castle" `0x35`, `0x45` | "Hyrule Castle" |
| 2 | MAP | East Palace | "East Palace" `0x33`; "Eastern Palace" on a sign, `0x45` | "Eastern Palace" |
| 3 | MAP | Desert Palace | no; the sign says "Desert Of Mystery", `0x43` | "Desert Palace" |
| 10 | MAP | Mountain Tower | "Tower of Hera" `0xB8`, `0x15D`; `0xEF` calls it a mountain tower | "Tower Of Hera" |
| 4 | MAP | not listed (its count is set to 0, `src/ending.c:2430`) | no | no |
| 6 | LEVEL 1 | Dark Palace | "Palace of Darkness" `0x35`, and on a sign, `0xAC` | no |
| 5 | LEVEL 2 | Swamp Palace | no; the sign outside says "Swamp Of Evil", `0xAE` | no |
| 8 | LEVEL 3 | Skull Woods | no; a sign says "Skeleton Forest", `0xAA` | no |
| 11 | LEVEL 4 | Thieves' Town | no; the signs around it say "Village Of Outcasts", `0xAF` | no |
| 9 | LEVEL 5 | Ice Palace | no; a wall message inside, `0xC4`, only calls it icy | "Ice Palace" |
| 7 | LEVEL 6 | Misery Mire | no; `0x103` mentions a swamp | no |
| 12 | LEVEL 7 | Turtle Rock | "Turtle Rock" `0xBF`, `0x137` | "Turtle Rock" |
| 13 | LEVEL 8 | Ganon's Tower | "Ganon's Tower" `0xFC`, `0x13B`, `0x13C`; "Tower Of Ganon" `0x138` | no |

- **"Agahnim's Tower" is our own name** for index 4. The game has none.
- **Castle and sewers:** the index changes between 0 and 1 as Link walks between them, through doors marked for it (`room_transitioning_flags & 2`, `src/dungeon.c:2083`). Each has its own map. The Sanctuary counts as index 0, so a name taken from the index alone would call it "Castle Dungeon". It is room `0x12`.
- **Turtle Rock** includes the doors on the mountain face (entrances `0x15`, `0x18`, `0x19`).

## 3. The dungeon map's heading

At the top of the left panel, above the list of floors, is a torn strip of parchment with "MAP" on it. In eight dungeons the game draws "LEVEL" and a large digit there instead (`Module0E_03_01_01_DrawLEVEL`, `src/messaging.c:1558`; digits in `kDungMap_Tab0`, `:24`). Pictures of all fourteen maps match the table above. Nothing else on the screen names the dungeon.

The floors listed are always all of the dungeon's floors, whether or not Link has the map:

| Map | Floors |
|---|---|
| Castle Dungeon | 2F, 1F, B1 |
| Castle of Hyrule | 2F, 1F, B1, B2, B3 |
| Eastern Palace | 2F, 1F |
| Desert Palace | 2F, 1F, B1 |
| Tower of Hera | 6F to 1F |
| Agahnim's tower | 7F to 1F; its map shows no rooms on 1F, and Link enters on 2F |
| Level 1 | 1F, B1 |
| Level 2 | 1F, B1, B2 |
| Level 3 | B1, B2 |
| Level 4 | 1F, B1, B2 |
| Level 5 | 1F, B1 to B7 |
| Level 6 | 1F, B1, B2 |
| Level 7 | 1F, B1, B2, B3 |
| Level 8 | 7F to 1F, B1 |

The map opens wherever the index isn't `0xFF`, so not in houses and caves. The one other exception is a room whose number ends in `00` (`Module07_00_PlayerControl`, `src/dungeon.c:6605`).

## 4. Marks on the world map

The marks follow the story (`savegame_map_icons_indicator`, drawn by `WorldMap_HandleSprites`, `src/messaging.c:1285`). Each stage was drawn and looked at.

| Stage | Starts when | Marks |
|---|---|---|
| 0 | The start of the game | A red cross on Hyrule Castle |
| 1 | The sage in the Sanctuary speaks (`src/sprite_main.c:5618`) | A red cross on Kakariko Village, at the elder's house |
| 2 | The boy in the village says where the elder is (`:7172`) | A red cross near the Eastern Palace, at Sahasrahla's hiding place |
| 3 | Sahasrahla tells of the pendants (`:6542`, `:6548`) | A pendant on each of the Eastern Palace, the Desert Palace and the Tower of Hera, gone once won; a sword in the Lost Woods |
| 4 | All three pendants are won (`src/misc.c:741`) | The sword in the Lost Woods |
| 5 | Link has the Master Sword (`src/sprite_main.c:2131`) | A skull on Hyrule Castle |
| 6 | Link comes to the Dark World (`src/misc.c:321`) | On the Palace of Darkness, "1" and a crystal by turns |
| 7 | The first maiden is freed (`src/sprite_main.c:23310`) | On each dungeon left, its number from 1 to 7 and a crystal by turns, gone once its crystal is won |
| 8 | All seven crystals are won (`:23316`) | A skull on Ganon's Tower |

Pendants, sword and skulls blink. Stages 0 to 5 show only on the Light World's map and 6 to 8 only on the Dark World's, and there are no marks at all once the pyramid's top has been broken open (`save_ow_event_info[0x5B] & 0x20`). The numbers match the dungeon map's levels one for one.

## 5. Major places outdoors

Area ids are `overworld_screen_index`; the Dark World is the Light World's id plus `0x40`. A large area has four ids, and the game uses the first. "Sign" means a real sign stands in that area; every area was searched for one.

| Area | Light World | Dark World (plus `0x40`) |
|---|---|---|
| `0x00` | "Lost Woods" `0x30`; credits "Lost Woods" | "Skeleton Forest" `0xAA`; credits "Skull Woods" |
| `0x02` | "The House Of Lumberjacks", sign `0x48`; credits "Woodsmen's Hut" | – |
| `0x03` | "Death Mountain" `0x3C` (its west part), "Spectacle Rock" and "Tower of Hera" `0xB8` | "Ganon's Tower" `0xFC` |
| `0x05` | "Death Mountain" (its east part); credits "Death Mountain" | – |
| `0x07` | – | "Turtle Rock" `0xBF` |
| `0x0F` | "Waterfall Of Wishing" `0xB0` | – |
| `0x13` | "Sanctuary" `0x2A` | – |
| `0x14` | "graveyard" `0xF9` | – |
| `0x16` | "Magic Shop", sign `0x3F`; credits "Magic Shop" | – |
| `0x17` | – | "Lake Of Ill Omen", sign `0xB1` pointing to it |
| `0x18` | "Kakariko Village" `0x40`, `0x42`, `0x49`, "Kakariko Town" `0xE1`; credits "Kakariko Town" | "Village Of Outcasts", sign `0xAF` |
| `0x1B` | "Hyrule Castle" `0x35`; credits "Hyrule Castle" | "pyramid" `0xFB` |
| `0x1E` | "Eastern Palace" `0x45` | "Palace Of Darkness" `0xAC` |
| `0x22` | "smithy's shop" `0xF1`; credits "Smithery" | – |
| `0x2A` | `0xE5` calls it a grove; credits "Haunted Grove" | – |
| `0x2C` | "[Name]'s House" `0x184`; credits "Your House" | "Bomb Shop" `0xAD` |
| `0x30` | "Desert Of Mystery" `0x43`; credits "Desert Palace" | `0x103` calls it a swamp |
| `0x35` | "Lake Hylia", sign `0x46` | – |
| `0x3B` | – | "Swamp Of Evil", sign `0xAE` |
| `0x81` | The lake of the Zora, `0xEE`; credits "Zora's Waterfall" | – |

- **The worlds:** "Light World" and "Dark World" `0x35`; the Dark World was once the "Golden Land".
- **Signs that only joke, warn or repeat** have no place's name: Kakariko and the castle (`0x3B`), the maze race (`0xA7`), the desert path (`0x47`), and the Dark World's `0xA8`, `0xA9` and `0xAB`. Message `0xA7` is also set for most areas with no sign, so a message id in `kOverworld_SignText` doesn't prove a sign is there.
- **The other areas** have only upstream's labels (`kAreaNames`). Names for them, if navigation needs any, are for that milestone.

## 6. All 133 entrances

The entrance is `which_entrance`. Descriptions are plain working labels, checked against a picture of each room, who is in it and what its chests hold. They are not agreed speech wording, and some tell more than a newcomer would know before going in.

### Dungeons

| Entrance | Room | Area | What it is | Name shown (section 2 for where) |
|---|---|---|---|---|
| `0x02` | `0x12` | `0x13` | Sanctuary | "Sanctuary" |
| `0x03` | `0x60` | `0x1B` | Hyrule Castle, west door | "Hyrule Castle" |
| `0x04` | `0x61` | `0x1B` | Hyrule Castle, front door | the same |
| `0x05` | `0x62` | `0x1B` | Hyrule Castle, east door | the same |
| `0x24` | `0xE0` | `0x1B` | Agahnim's tower, above the castle's front door | – |
| `0x08` | `0xC9` | `0x1E` | Eastern Palace | "Eastern Palace" |
| `0x09` | `0x84` | `0x30` | Desert Palace, main door | "Desert Palace" |
| `0x0A` | `0x85` | `0x30` | Desert Palace, east door | the same |
| `0x0B` | `0x83` | `0x30` | Desert Palace, west door | the same |
| `0x0C` | `0x63` | `0x30` | Desert Palace, north part, with the boss | the same |
| `0x33` | `0x77` | `0x03` | Tower of Hera | "Tower Of Hera" |
| `0x26` | `0x4A` | `0x5E` | Palace of Darkness | "Palace Of Darkness" |
| `0x25` | `0x28` | `0x7B` | Swamp Palace | "Swamp Palace" |
| `0x28` | `0x56` | `0x40` | Skull Woods, west room | "Skull Woods" |
| `0x29` | `0x57` | `0x40` | Skull Woods, middle room | the same |
| `0x2A` | `0x58` | `0x40` | Skull Woods, room with the big chest | the same |
| `0x2B` | `0x59` | `0x40` | Skull Woods, separate part, with the boss | the same |
| `0x76` | `0x58` | `0x40` hole | Skull Woods, drop into the big chest's room | the same |
| `0x77` | `0x67` | `0x40` hole | Skull Woods, drop | the same |
| `0x78` | `0x68` | `0x40` hole | Skull Woods, drop | the same |
| `0x79` | `0x56` | `0x40` hole | Skull Woods, drop into the west room | the same |
| `0x34` | `0xDB` | `0x58` | Thieves' Town | "Thieves' Town" |
| `0x2D` | `0xE` | `0x75` | Ice Palace | "Ice Palace" |
| `0x27` | `0x98` | `0x70` | Misery Mire | "Misery Mire" |
| `0x35` | `0xD6` | `0x47` | Turtle Rock, main door | "Turtle Rock" |
| `0x15` | `0x23` | `0x45` | Turtle Rock, door on the mountain face, five pots in a row | the same |
| `0x18` | `0xD5` | `0x45` | Turtle Rock, door on the mountain face, long bridge | the same |
| `0x19` | `0x24` | `0x45` | Turtle Rock, door on the mountain face, big chest | the same |
| `0x37` | `0xC` | `0x43` | Ganon's Tower | "Ganon's Tower" |

### The castle's and pyramid's other rooms

The last four are used by the story or as a fallback, not by a door.

| Entrance | Room | Area | What it is | Name shown |
|---|---|---|---|---|
| `0x32` | `0x55` | `0x1B` | Secret passage into the castle, its way out beside the castle | no name; mentioned in `0x20` |
| `0x7D` | `0x55` | `0x1B` hole | The same passage, dropped into from under a bush | the same |
| `0x81` | `0x11` | `0x14` hole | Sewers, a side room, dropped into from the graveyard | "sewers" (`0x29`) |
| `0x36` | `0x10` | `0x5B` | The pyramid, its door | "pyramid" (`0xFB`, `0x102`) |
| `0x7B` | `0x0` | `0x5B` hole | The pyramid, dropped into from the top: Ganon's room | the same |
| `0x73` | `0x80` | – | Zelda's cell in the castle | no name; mentioned in `0x1F` |
| `0x74` | `0x51` | – | The castle's throne room | "throne room" (`0x21`) |
| `0x75` | `0x30` | – | Agahnim's altar, in his tower | – |
| `0x82` | `0x3` | – | A hidden room of blue rupees, where the game puts Link when a hole has no match | "Chris Houlihan" calls it his, `0xC7` |

### Houses and shops

| Entrance | Room | Area | What it is | Name shown |
|---|---|---|---|---|
| `0x00` | `0x104` | – | Link's house, at the start of the game | "[Name]'s House" (`0x184`) |
| `0x01` | `0x104` | `0x2C` | Link's house | the same; "Your House" (credits) |
| `0x0D` | `0xF2` | `0x18` | Elder's house, west half | no name; mentioned in `0x18` |
| `0x0E` | `0xF3` | `0x18` | Elder's house, east half, with his wife | the same |
| `0x0F` | `0xF4` | `0x28` | Quarrelling brothers' house, west half | – |
| `0x10` | `0xF5` | `0x29` | Quarrelling brothers' house, east half | – |
| `0x3C` | `0x100` | `0x00` | Chest game in the Lost Woods, three chests, 100 rupees | – |
| `0x3E` | `0x101` | `0x18` | A villager's house, east side of Kakariko | – |
| `0x3F` | `0x101` | `0x18` | A villager's house, west side of Kakariko | – |
| `0x40` | `0x102` | `0x18` | Sick boy's house, with the bug net | – |
| `0x42` | `0x103` | `0x18` | Tavern, front door | – |
| `0x43` | `0x103` | `0x18` | Tavern, back door | – |
| `0x44` | `0x103` | `0x18` | Inn: six beds and the innkeeper | – |
| `0x45` | `0x105` | `0x1E` | Sahasrahla's hiding place, beside the Eastern Palace | – |
| `0x46` | `0x11F` | `0x18` | Kakariko shop | – |
| `0x47` | `0x106` | `0x58` | Village of Outcasts chest game, sixteen chests, 30 rupees | – |
| `0x48` | `0x106` | `0x58` | Village of Outcasts, hut with one chest | – |
| `0x49` | `0x107` | `0x29` | Library | "house of books" (`0x125`) |
| `0x4A` | `0x107` | `0x18` | Kakariko, shed full of pots, with rats | – |
| `0x4B` | `0x108` | `0x18` | Kakariko, house full of chickens | – |
| `0x4C` | `0x109` | `0x16` | Magic Shop | "Magic Shop" (`0x3F`, `0x44`, `0xED`) |
| `0x53` | `0x11C` | `0x6C` | Bomb Shop | "Bomb Shop" (`0xAD`, `0xFA`) |
| `0x54` | `0x11C` | `0x58` | Village of Outcasts, house with one chest | – |
| `0x57` | `0x110` | `0x5A` | Shop: red shield, bee, arrows | – |
| `0x59` | `0x111` | `0x69` | Archery game | "shooting gallery" (`0x85`) |
| `0x60` | `0x10F` | `0x42`, `0x56`, `0x58`, `0x75` | Shop: red potion, blue shield, bombs; four doors | – |
| `0x61` | `0x119` | `0x18` | Kakariko, the thief Blind's old hideout | "hideout" (`0x172`) |
| `0x64` | `0x121` | `0x22` | Smithy's shop | "smithy's shop" (`0xF1`) |
| `0x65` | `0x122` | `0x11`, `0x35` | Fortune teller, two doors in the Light World | "The Fortune Teller's House" (manual) |
| `0x66` | `0x122` | `0x51` | Fortune teller, Dark World | the same |
| `0x67` | `0x118` | `0x29` | Chest game south of Kakariko, three chests, 20 rupees | – |
| `0x6B` | `0x11F` | `0x02` | Lumberjacks' house | "The House Of Lumberjacks" (`0x48`) |

### Caves, ponds and the rest

| Entrance | Room | Area | What it is | Name shown |
|---|---|---|---|---|
| `0x06` | `0xF0` | `0x0A` | Dark cave up Death Mountain, lower end, where the old man waits | – |
| `0x07` | `0xF1` | `0x03` | The same cave, upper end | – |
| `0x2E` | `0xE6` | `0x0A` | Dark cave back down Death Mountain, lower end | – |
| `0x2F` | `0xE7` | `0x03` | The same cave, upper end | no name; sign `0x40` says where it leads |
| `0x30` | `0xE4` | `0x03` | Old man's cave, his room | "The Mountain Cave" (`0x185`, manual) |
| `0x31` | `0xE5` | `0x03` | The same cave, its other end, in the dark | the same |
| `0x21` | `0xF9` | `0x03` | Spectacle Rock cave, passage | – |
| `0x22` | `0xFA` | `0x03` | Spectacle Rock cave, lower room, with fairies | – |
| `0x23` | `0xEA` | `0x03` | Spectacle Rock cave, upper room, with a piece of heart | – |
| `0x1A` | `0xFD` | `0x05` | East Death Mountain, cave on two levels, lower | – |
| `0x1B` | `0xED` | `0x05` | The same cave, upper | – |
| `0x1C` | `0xFE` | `0x05` | East Death Mountain, second cave on two levels, lower | – |
| `0x1D` | `0xEE` | `0x05` | The same cave, upper | – |
| `0x1E` | `0xFF` | `0x05` | East Death Mountain, large cave on three levels, with a shop inside, lowest | – |
| `0x1F` | `0xEF` | `0x05` | The same cave, middle | – |
| `0x20` | `0xDF` | `0x05` | The same cave, top | – |
| `0x4F` | `0x10C` | `0x05` | East Death Mountain, cave with four one-eyed statues that move, and a chest | – |
| `0x50` | `0x10C` | `0x05` | East Death Mountain, fairies' pond | – |
| `0x13` | `0xF8` | `0x45` | Dark Death Mountain, cave on two levels, lower, with two chests | – |
| `0x14` | `0xE8` | `0x45` | The same cave, upper | – |
| `0x16` | `0xFB` | `0x4A` | Dark World, foot of the mountain, cave for the Magic Cape, lower | – |
| `0x17` | `0xEB` | `0x4A` | The same cave, upper | – |
| `0x3A` | `0x3C` | `0x45` | Dark Death Mountain, cave of deep pits with four chests | – |
| `0x3B` | `0x2C` | `0x45` | The room north of it, with its own door, and fairies | – |
| `0x41` | `0x117` | `0x43` | Dark Death Mountain, cave floor of spikes, with a chest at the end | – |
| `0x11` | `0xE3` | `0x22` | Cave by the smithy's shop, its way out | – |
| `0x7E` | `0xE3` | `0x22` hole | The same cave, dropped into by the well | no name; the well is mentioned in `0xF1` |
| `0x12` | `0xE2` | `0x02` | Cave under the lumberjacks' tree, its way out | – |
| `0x7F` | `0xE2` | `0x02` hole | The same cave, dropped into through the tree | – |
| `0x2C` | `0xE1` | `0x00` | Thieves' hideout in the Lost Woods, its way out | "hide-out" (`0x171`) |
| `0x7A` | `0xE1` | `0x00` hole | The same hideout, dropped into | the same |
| `0x39` | `0x2F` | `0x18` | Cave under the Kakariko well, its way out | – |
| `0x80` | `0x2F` | `0x18` hole | The same cave, dropped into through the well | – |
| `0x38` | `0x8` | `0x15` | Cave with a large fairy, near the graveyard | – |
| `0x7C` | `0x18` | `0x15` hole | The same cave, dropped into | – |
| `0x5E` | `0x115` | `0x2E`, `0x34`, `0x3A`, `0x43`, `0x6E`, `0x70`, `0x77` | Cave with a large fairy; seven doors, three in the Light World and four in the Dark | – |
| `0x55` | `0x11E` | `0x2F` | Fairies' pond, east of Lake Hylia | – |
| `0x71` | `0x126` | `0x2B`, `0x6B` | Fairies' pond west of Link's house, and its Dark World twin | – |
| `0x56` | `0x120` | `0x37` | Ice cave with a bee and fairies | no name; mentioned in `0x177` |
| `0x84` | `0x120` | `0x37` | Ice cave, its other half, with the Ice Rod | no name; mentioned in `0x37` |
| `0x5C` | `0x114` | `0x0F` | Waterfall of Wishing | "Waterfall Of Wishing" (`0x3F`, `0xB0`); "Mysterious Pond" on the pond (`0x14A`) |
| `0x5D` | `0x115` | `0x35` | Pond of Happiness, on the island in Lake Hylia | "Pond Of Happiness" (`0x89`, manual); "Wishing Well" (credits) |
| `0x63` | `0x116` | `0x5B` | Pond inside the pyramid, behind the sealed wall | "Mysterious Pond" (`0x14A`) |
| `0x5B` | `0x113` | `0x14` | Tomb in the graveyard, with the Magic Cape | no name; mentioned in `0xF9` |
| `0x52` | `0x11B` | `0x14` | Graveyard ledge, cave with a piece of heart | – |
| `0x51` | `0x11B` | `0x32` | Ledge south of the Haunted Grove, cave with a piece of heart | – |
| `0x4D` | `0x10A` | `0x30` | Aginah's cave, in the desert | – |
| `0x72` | `0x126` | `0x30` | Desert, cave of blocks with a piece of heart | – |
| `0x4E` | `0x10B` | `0x3B` | Watergate | – |
| `0x58` | `0x112` | `0x35`, `0x45` | Cave shop: Lake Hylia, and Dark Death Mountain | "Lake Hylia Shop" (`0x41`) |
| `0x6C` | `0x123` | `0x35` | Lake Hylia, cave with four large worms, four chests and a generous thief | – |
| `0x6D` | `0x124` | `0x3A` | Desert entrance, cave with a thief who gives a tip (`0x177`) | – |
| `0x6E` | `0x124` | `0x13` | Cave near the Sanctuary, one chest on a platform | – |
| `0x6F` | `0x125` | `0x37` | East of Lake Hylia, cave with a thief who gives a tip (`0x178`) | – |
| `0x3D` | `0x11E` | `0x74` | Dark World wetlands, cave with four chests and a generous thief | – |
| `0x83` | `0x127` | `0x62` | Dark World, cave reached through hammer pegs, with a piece of heart | – |
| `0x5F` | `0x10D` | `0x70` | Swamp by Misery Mire, stone room with two sparks and two chests | – |
| `0x5A` | `0x112` | `0x53` | Dark World, north of the pyramid, cave of a creature who sells tips | – |
| `0x62` | `0x114` | `0x70` | Swamp by Misery Mire, cave of a creature who sells tips | – |
| `0x68` | `0x11A` | `0x5E` | Maze by the Palace of Darkness, stone room with a creature who talks of the Golden Power (`0x149`) | – |
| `0x69` | `0x10E` | `0x6F` | Dark World, far east, cave of a creature who sells tips | – |
| `0x6A` | `0x10E` | `0x77` | Dark World, east of the lake, cave of a creature who sells tips | – |
| `0x70` | `0x125` | `0x77` | Dark World, east of the lake, cave with spikes and a wall message | – |

## 7. How the mod can tell where Link is

- **Outdoors:** `overworld_screen_index` (areas, above).
- **In a dungeon:** `cur_palace_index_x2`, with `dungeon_room_index` for the Sanctuary. It is `0xFF` in houses and caves and outdoors.
- **In a house or cave:** `which_entrance`, not the room. Rooms are shared: `0x107` holds the library and a shed far from it, and `0x112` a shop and a tip-seller's cave. And one entrance can have several doors: `0x5E` has seven, so the door's area is needed too.
- **`which_entrance` keeps the way in.** It doesn't change if Link leaves by another door, or walks through a cave from end to end. After a continue or a load it is set from `kStartingPoint_entrance` (`src/dungeon.c:8330` `Dungeon_LoadEntrance`), which gives the place itself except for Zelda's cell, where it says `0x02`, the Sanctuary.
- **Rooms inside a dungeon** have numbers but no names anywhere. Which dungeon and floor each belongs to is in `kDungMap_FloorLayout`.

## 8. Upstream labels to distrust

| Label | What is really there |
|---|---|
| Area `0x62` "Gossip Shop" | The field of hammer pegs |
| Areas `0x60` and `0x61`, both "Village of Outcasts SW" | The second is the south-east part |
| `0x3D` "Storyteller Cave 1" | Four chests and a thief who gives rupees |
| `0x48` "Village of Outcasts Orphanage", `0x54` "Retirement Center" | A hut and a house, each with a chest and nobody in it |
| `0x4B` "Kakariko Sweeper Lady's House" | A house full of chickens |
| `0x51`, `0x52` "Refill Cave" | Caves with a piece of heart each |
| `0x68` "Storyteller Cave 4" | A creature who talks for nothing, and sells no tips |
| `0x6B` "Village House 1" | The lumberjacks' house |
| `0x83` "Heart Piece Cave 3 (Drop In)" | A cave with an ordinary door |
| `kReferenceSaves`, "Gargoyle's Domain" (`src/zelda_rtl.c:778`) | Thieves' Town; the game never uses that name |

## Open questions

- **Decided by the owner, 2026-12-20:** the dungeon map's heading is spoken as drawn, "Map" or "Level 5", with no dungeon names (`SPEECH_RULES.md`, "Dungeon map"). "Map" may be revisited case by case, where only a visual cue tells a player which place it is.
- **For the owner, in the navigation milestone:** whether to name houses, caves and areas, and how, since most have no name a first-time player would see.
- Which Dark World shop the fortune teller's message `0xF7` means is not traced.
