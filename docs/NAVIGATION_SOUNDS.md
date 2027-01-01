# Navigation sounds

## What plays now

The torches have sounds since 2027-01-01, and what the lamp shows in dark rooms since 2027-01-02 (`PATHFINDING.md`, "Torch sounds" and "The light in sound"). Beside them, three sounds, all made from scratch by `tools/make_sounds.py`, through the mod's own device and mixer (`src/access/cues.c`): **arriving** where the beacon leads (`PATHFINDING.md`), **walking into something solid** ("Bumps", below), and the **alert**, chosen but not played yet.

## Removed

**The samples were cleared up on 2027-01-02,** as the owner wished. Of the folders in `tmp\sounds\` named below, only `chosen with silent` is left (local, never committed, as much of it is made from the game's effects): the final version of every sound, those of the 87 enemies among them, kept for combat. Also kept, and in git, as they are made from scratch: the alerts, the beacon sounds and the 40 silent enemies whose sounds have nothing of the game's in them, in `sounds unused/`, whose `README.txt` says what each is. The mod looks only in `sounds/`. **The enemy sounds may go:** the owner may remove them if they rethink combat once it comes to that (2027-01-02).

**The sounds of things in view were taken out on 2026-12-31,** as the owner asked: both ways of playing them, the hum of the walls, the keys E, N and U, `NavSounds`, `NavNear`, `NavVolume` and `WallHum`, the game's own effects remade as cues, and the 42 sounds made for enemies and for the old beacon's time. A list and a beacon had taken their place (`PATHFINDING.md`), as most places have too many things for all of them to sound. The scanner stays, with its names for every kind of thing and enemy. None of it was ever committed; the whole version is kept locally in `tmp\backup-2026-12-31-old-sounds\`.

**Everything below but "Bumps", "Touch speech", "What stops Link" and "Footsteps" is about that removed system,** kept for what was found and for what the owner chose by ear, which may be of use for combat.

**Fixed on the way (2026-12-30):** nothing sounded in the areas off the map, such as Zora's waters and the Master Sword's grove, where the game's mode is `0x0B` and not `0x09`; and doors hidden behind the throne room's ornament and the Sanctuary's cupboard were given away.

The design of the navigation milestone's sounds, begun 2026-12-30. **Built on 2026-12-30: the sounds, the mod's own sound device, and method A** ("What is built"), waiting for the owner to try them by ear. Method C was added the same day, to compare the two. Bumps and touch speech are not built. The game's data behind it is in `NAVIGATION_DATA.md`, the audio path in `AUDIO.md` (section 8 for the mod's own device). Work happens on the `navtest` branch.

## Decided by the owner (2026-12-30)

1. **Method A first, then method C.**
   - **A, always:** everything in view sounds from its own direction all the time.
   - **B, on request:** a key plays everything in view once, and nothing sounds by itself. Not chosen, but `NavSounds = off` gives it.
   - **C, both:** things near Link sound by themselves, and a key plays the whole screen.
   - **Both A and C are built (2026-12-30),** so that they could be compared. **The owner stays with A for now,** and wants more of the sounds to be distinctive.
2. **Direction follows the screen, not the way Link faces.** North is always straight ahead.
   - East plays from the right, west from the left.
   - North of Link is higher in pitch, south is lower, and level with him is the sound's normal pitch.
   - The two combine: south-west is left and lower.
   - **Speed says how near (the owner, after a first try in the game, 2026-12-30):** the closer Link gets to a thing, the faster its sound repeats. Pitch and side stay as they are.
   - **When Link stands on the thing's own tile, its sound stops and an arrival sound plays.** See "Speed and arrival".
3. **Each type of object has its own sound.**
   - **In a dark room, only what the lamp lights sounds, and what shines by itself** (the owner, 2026-12-30).
   - **Walls hum** (the owner, 2026-12-30, to hear how it blends with the rest). See "The hum of the walls".
4. **Bump sounds** when Link is stopped: one for walls, a different one for objects, as far as the game's data allows (below).
5. **The screen reader says what Link is touching,** once. It says it again after he has moved a step away and come back, or when a person has moved away and bumps into him again. To be fine-tuned by ear.
6. **The sounds are made for the mod,** to fit the game's own sound design, after studying it. A few variations of each, as WAV files in one folder, named by sound and number: `wall 1.wav`, `wall 2.wav`, `pit 1.wav`.
   - **Replaced later on 2026-12-30: the game's own sounds are used,** wherever the game has one that fits, and the mod's own fill the gaps. The owner listened and chose **variation 1 of every kind** ("all feel distinctive enough"). See "The game's own sounds".
   - **North is 5 semitones up and south 5 down** at the edge of the range, not an octave (the owner, by ear: 3 was too close, 7 a little too much, 12 extreme).
   - **Things that share a sound get a version each.** The owner accepted the 56 versions as a starting point (2026-12-30). See "A version for each".
   - **Enemies with no sound get one each too,** not one for each way of moving (asked for by the owner, who accepted all 42 the same day). See "A sound for each silent enemy".
   - **Sounds that could be confused** are left for the combat milestone and the audio glossary (the owner, 2026-12-30).
   - **The game's sounds are never shipped (the owner, 2026-12-30).** The player's own game data must be there for them to work.
7. **Scenery that only blocks the way stays quiet until Link bumps into it.** Ordinary trees, fences, house walls, cliff faces and furniture get only a bump and their name when touched, and no sound of their own. Things Link can use, enter, pick up, talk to or be hurt by, and ledges he can jump from, sound all the time.
   - **Exception: scenery that looks different from its neighbours** gets its own sound too, and its touch speech says what looks different, for example "Light green tree.", not what to do about it. Each case has to be found and added by hand. The lumberjacks' tree (area `0x02`) is the example, checked in pictures from the replays of chapters 5 and 7:
     - **Early** (`sram_progress_indicator` 2): the same dark green as every other tree, with the two lumberjacks sawing it from both sides (sprite `0x2C`). Talking to the one on the right gives message `0x12D`, a hint about the tree (`Sprite_Lumberjacks`, `src/sprite_main.c:12740`).
     - **Later** (`sram_progress_indicator` 3): the lumberjacks are gone and the tree is a lighter, yellowish green than all the others. It is a sprite now (`0x3B`, `Sprite_LumberjackTree`, `src/sprite_main.c:7059`), so the mod can recognise it.
     - **After Link dashes into it:** its leaves fall, leaving a hollow stump with a dark hole.

## Starting values (proposed, for the owner to change by ear)

- **One branch, with the method as a setting.** A and C share nearly all their code: A is C with "near" set to the whole screen, and C adds the key. The owner can then switch without another build.
- **Pitch:** 5 semitones higher at 7 squares (112 pixels) north, 5 lower at 7 squares south (decided, above), even steps between, no change beyond that.
- **Side:** fully right or left at 8 squares (128 pixels), half the width of the view.
- **Distance:** nearer is faster (decided, above), and only slightly louder.
- **Many things at once:** each thing repeats a short sound, one at a time, instead of humming without a break. Touching pots or bushes count as one. In 90% of moments there are 7 things or fewer, and at most 18 (`NAVIGATION_DATA.md`, section 9).
- **Bump:** once when Link stops, then slowly repeated while the direction is held.
- **Touch speech:** the bare name, "Table.", "Chest.", "Wall." It counts as a new touch after 16 pixels, one square.
- **Files:** `sounds\` in the repo root, mono, 16-bit. The mod does the side, pitch and distance itself.

## What stops Link, and what the mod can tell apart

Checked 2026-12-30 in the code and by logging every stop in the 13 chapter replays (2,656 stops; the probe explained 2,113 of them).

| What | How the mod can know it |
|---|---|
| Pots, push blocks, pegs; chests; bushes; rocks; signs; torches; closed doors; gravestones | Their own tile attribute (`NAVIGATION_DATA.md`, section 2.1). About half of the 1,507 stops by tiles |
| People and solid props | Not tiles. Their own code puts Link back where he was: `Sprite_BehaveAsBarrier`, `src/sprite.c:4290`. Compare his position with the frame before and use the read-only hit box functions (`NAVIGATION_DATA.md`, section 4.1) |
| Walls and furniture indoors | **The game does not separate them.** Its collision only knows "solid". Attributes `0x01` and `0x04` are walls, but `0x02` is shared by the bed, both tables, the shelf and parts of the walls in Link's house |
| Which piece of furniture | The room's object list (`GetDungeonRoomLayout`, `src/dungeon.c`; format in `RoomData_DrawObject`). For Link's house it gives the bed (`2:28`), tables (`1:DD`, `2:23`), stool (`1:3C`), shelf (`1:4F`), stove (`2:29`), pots (`3:2F`) and chest (`3:19`), each at the place it has in the picture. "2:28" is subtype 2, object `0x28` |
| Houses, trees, fences and cliffs outdoors | Attributes `0x01`, `0x02` and `0x27` are shared here too. The map16 tile number should tell them apart (not tried) |

So a wall bump that differs from an object bump is possible, with a list written by hand: which kinds of room object are furniture and which are walls. All rooms together use 328 kinds, many of them walls and floors, so the list can start with the rooms being tested. Whatever isn't in the list yet counts as a wall.

### Bumps

**Built 2026-12-31** (`src/access/bump.c`): one sound for everything solid, as the owner wished, since the name of what he bumps into is to be spoken later. It is "heavy thump", number 5 of six made from scratch (`tools/make_sounds.py`); the game's own sound chosen on 2026-12-30 they no longer liked.

- **Once as Link stops,** within a tenth of a second, and then every 0.6 seconds as long as he goes on pushing. A short tap against something gives one bump.
- **From its side:** left or right, and in the middle for north and south.
- **Not** while he slides along a wall, swings the sword, lifts, uses an item, dashes, falls or has been hit: it goes by the game's own test for whether he may walk.
- **Not at a ledge he hops off.** The game makes him lean over the edge for a third of a second first (`RunLedgeHopTimer`, `src/player.c`), and nothing solid stops him there. At first it sounded before 78 of the 83 jumps in the chapters; the owner noticed (2026-12-31).
- **Not right after the arrival sound,** which has just said that he is there, until he lets go or moves on.
- **`BumpVolume`** in `zelda3.ini` sets its loudness, 50 as made, 0 = off.
- **Checked** (`tools/game_tests/bumps.c`): 1,799 bumps in the 13 chapters, with something solid in his way, none before a jump, and none missing where he pushed at a wall. The owner, by ear: the repeat is fine, and it is loud enough beside the music.

### Touch speech

**Built 2026-12-31, first version** (`src/access/touch.c`), after the owner's design of 2026-12-30: with the first bump, the name of what Link walked into, "Pot 3.", "Person 2.", "Bushes 6.", "Wall."

- **With every bump,** also while he goes on pushing, and whatever it is (the owner, 2026-12-31: "it just feels more consistent"). In the first version it was once until he had been a square away. A name longer than eight letters comes with every second bump while he pushes, as it would cut itself off; a different thing is always named at once (corrected 2027-01-01).
- **The names and numbers are those of the pathfinder's list.** Things to pick up and goods in a shop aren't named here; a shop's goods get the bump alone.
- **What it is by the way it is drawn** (indoors, 2027-01-01; `src/access/artwork.c`): "Table.", "Railing.", "Turtle statue.", 58 words in all, agreed with the owner, who wants the detail with every bump (`ARTWORK_NAMES.md`).
- **"Wall"** is named too: the owner found it confusing to leave it out. Indoors the drawn tile tells it. Where it doesn't, "Wall" is said only if the tile's value, the solid ground going on to the edge of the room, and the kind of room make it sure.
- **"Obstacle"** (draft) is for all the rest: outdoors everything solid but bushes, rocks, signs, doors and gravestones (trees, cliffs, fences, houses, statues); indoors what `ARTWORK_NAMES.md` lists at its end, 1 of 1,321 names in the chapters.
- **In a dark room with neither the lamp nor a lit torch** everything is an "Obstacle", walls too, as the screen is black (the owner, 2027-01-01). Only what glows by itself keeps its name.
- **Nothing is given away:** a block that can be pushed is a "Block" like those that can't, a statue likewise, and a wall to be bombed is a "Wall".
- **While the beacon leads** they are said too, since 2026-12-31, for the owner to judge whether that disturbs. The direction comes a second and a half after the first name, however long he goes on pushing, and has that long before the next name may cut in; one name waits behind it. P says it at once. When he arrives, he hears only that, until he lets go and pushes again.
- **`TouchSpeech = 0`** in `zelda3.ini` leaves only the bump.
- **Checked** by pictures of 155 things named in the chapters (2026-12-31), and `tools/game_tests/bumps.c`, mode `touch`.

**Next:** the same outdoors, so that "Obstacle" becomes "Tree" or "Fence". The 13 chapters bump into 133 different tiles there. By the owner's rule for image work (`CLAUDE.md`, "Anything about images"), in the order that the describeme skill's `references/game-artwork.md` gives. The source has no labels outdoors (`NAVIGATION_DATA.md`, "Labels in the source"). The footsteps and the screen viewer (`PLAN.md`) can use both lists.

**How the indoor names were made:** `ARTWORK_NAMES.md`, and `tools/artwork/README.md`.

**A mistake found on the way:** railings that touch a wall were called "Wall", at about 6,500 places along them, as the solid ground they belong to reaches the edge of the room. The drawn tile tells them apart.

**Link stops dead** (checked 2026-12-31 by walking him into the wall of his house): from the first frame against it he doesn't move a pixel, while his legs go on walking on the spot, and after half a second he leans into it. The game makes no sound. So footsteps have to go by how far he moves, not by his legs, and they stop by themselves at a wall.

## Footsteps

An idea of the owner's (2026-12-31): a different sound for each kind of ground. What was found:

- **Tall grass can be seen from far off:** darker, rougher patches, before Link gets there. Once he is in it, it covers his feet. Shallow water is a lighter patch in the same way. Seen in pictures from eight chapters.
- **The game has sounds for both already,** while he walks in them: a rustle (2:1A) and a splash (2:1C; 2:1B in area `0x70`), `TileDetect_MainHandler`, `src/player.c`. For all other ground it has none.
- **What the data tells apart** (`NAVIGATION_DATA.md`, section 2.1): tall grass, shallow and deep water, ice, stairs, spikes, conveyors, and soft ground that can be dug. Grass, sand, paving and wooden floors look different, but to the game they are all plain floor. A list by the drawn tile would be needed, the same one the screen viewer needs, made under the same rule for image work.

## First list of sounds

- **Bumps:** wall, object, person.
- **Ways through:** door, stairs, pit, ledge, water.
- **Objects:** chest, pot, bush, rock, sign, torch, block, switch.
- **Living things:** person, enemy. One enemy sound for now; the combat milestone will want more.
- **Pickups:** rupee, heart, key, item.

## How the game's sounds were studied

On 2026-12-30 every effect of the game was played with no window (`tools/game_tests/windowless.h`, `ZeldaRenderAudio`) into WAV files under `tmp\sounds\out\wav\`, and measured for length, pitch, noise and echo. The figures are in `AUDIO.md`, section 7. These recordings are the game's own sound data: they stay local and are never committed (`LEGAL.md`). The mod's sounds are made from scratch in code, with the same character, never from the game's samples.

What the mod's sounds take from it:

- **Short and dry.** All are between 0.09 and 0.36 seconds, with no echo except in "pit 2", so that many can take turns.
- **The same building blocks:** 32,000 Hz, simple waves, stepped noise, and pitch that moves in steps of about 9 ms.
- **Kept away from the game's own signals:** the rupee pickup (about 1,900 Hz), the low-health beep (1,103 Hz), the menu and message blips (744 to 1,778 Hz) and the long falling slide.

## The first set (made and set aside, 2026-12-30)

Before the owner chose the game's own sounds, 66 were made from scratch, three variations of each of the 22 kinds above. None of them is used. They and the script that made them are kept locally, in `tmp\sounds\first set\` and `tmp\sounds\make_sounds.py`. What carried over:

- **Pitch says north or south, so it can't also say what a thing is.** Each kind is told by its material, rhythm or shape instead. The pitch as made is the one for "level with Link".
- **The bumps** are named "wall", "object bump" and "person bump", since "person" is the sound of a person in view.
- **Sounds are compared by measuring** before the owner hears them (`tmp\sounds\compare.c`): every pair, at the pitches they can have, so that those too much alike are changed first.

## The game's own sounds (the owner chose variation 1 of each, 2026-12-30)

`tmp\sounds\game\` (local, never committed) holds 54 of the game's effects, cut to the length of a cue and evened out in loudness. `tmp\sounds\game placed\` has each one level with Link, north, south, left and right, with north 5 semitones up and south 5 down instead of an octave. `tmp\sounds\pitch test\` has the ledge, chest and stairs sounds at 12, 7, 5 and 3 semitones, each as level, north, level, south.

**How the final mod can use them without shipping them.** At startup the mod makes them from the player's own `zelda3_assets.dat`, with a private copy of the game's sound driver (`SpcPlayer_Create`, `src/spc_player.c:1188`). The mod itself holds only a list: effect number, where to cut, how loud. Tested with no window: from the asset file alone, all 126 effects of the two effect ports came out identical to the game's, in 0.6 seconds, using about 64 KB. The driver keeps no shared state, so the game's own sound and memory are not touched (`CLAUDE.md`, rule 1). The data is not encrypted: it is simply not in the mod, and without a ROM there is no asset file.

"2:16" below means `sound_effect_1` (port 2), effect `0x16`; "3:" is `sound_effect_2`.

| Kind | Candidates, and when the game plays them | Fit |
|---|---|---|
| wall (bump) | 1: 3:03, Link dashing into a wall. 2: 2:05, the sword tapping a wall. 3: 2:10, the hammer | Good |
| stairs | "up": 2:16, "down": 2:18, climbing and going down | Good, but see below |
| door | 1: 3:15, a door opening. 2: 3:16, a shutter closing. 3: 3:14, a key in a lock | Good |
| pit | 3:1F, Link falling, in two lengths | Good |
| ledge | 1: 2:20, Link hopping off. 2: the same with his landing, 2:21 | Good |
| water | 1: 2:24, a big splash. 2: 2:1C, wading. 3: 2:25, swimming. 4: 2:28, a small splash | Good |
| chest | 1: 3:0E, a chest opening. 2: 3:1A, a chest appearing | Good |
| pot | 1: 2:1F, smashing. 2: 2:1D, being lifted | Good |
| bush | 1: 2:1E, being cut. 2: 2:1A, walking in tall grass | Good |
| torch | 2:2A, being lit | Good |
| block | 2:22, being pushed | Good |
| switch | 3:25, being pressed | Good |
| rupee | 3:0A, picked up | Good |
| key | 1: 3:2F, picked up. 2: 3:14, a key bouncing on the floor (the same effect as door 3) | Good |
| heart | 1: 3:0B, picked up. 2: 3:0D, a heart filling | 3:0B is also every bomb, arrow and magic jar |
| item | 1: 3:2D, a piece of heart. 2: 3:0F, the start of the item fanfare | Fair |
| rock | 2:0B, a boulder bouncing. A rock smashing is 2:1F, the pot's sound | **Gap** |
| sign | 3:24, a message waiting for a key | **Gap,** borrowed |
| person | 3:0C, the ticking of a message being written, four ticks | **Gap,** borrowed. People make no sound |
| object (bump) | 2:21, something landing | **Gap,** borrowed. Link makes no sound against furniture |
| person bump | 2:0B, a thief bumping into Link (the same effect as rock) | **Gap** for everyone else |

The owner chose variation 1 for these too, so the borrowed sounds are used.

**To listen for:**

- **Real or cue?** These sounds already mean that something is happening: a chest is opening, a rupee was taken, Link fell. As cues they mean that the thing is there. Cues that are quieter, shorter and placed to the side may be enough; if not, the ones for pickups, chests and pits need changing first.
- **Stairs up and stairs down** differ mostly in pitch, so stairs up in the north and stairs down in the south could be mixed up. Both are footsteps, close to noise, so north and south are also harder to hear than with a clear note.
- **A smaller pitch change** makes one square a smaller step: 0.7 semitones with 5 at the edge, 1.7 with an octave.

### Enemies

What each kind's own code asks for (`kSpriteActiveRoutines` and the functions it calls in `src/sprite_main.c`; bosses and shots left out). Of 89 kinds counted by hand, 47 have a sound of some sort. Many share one, and most make it only when they attack or are touched.

| Sound | Who | When |
|---|---|---|
| 3:1E, wings | Raven, vulture, Keese | Taking off |
| 2:07 and 3:05, a shot; the same sound under two numbers | Octorok; archer, javelin and bush guards; red Goriya, Zazak, Lynel | Shooting |
| 3:04, an alarm | Sword and spear guards, Chain Chomp | Noticing Link, lunging |
| 3:19, a fireball | Zora, Beamos, Medusa, laser eyes, four-way shooter, fire Debirando | Shooting |
| 3:17 | Rat (Light World only) | Now and then |
| 3:2C | Bee | Flying |
| 3:06 | Ball and chain guard | Swinging |
| 3:07 | Wall cannon | Firing |
| 3:36 | Wizzrobe | Firing |
| 3:13 | Bomb guard, Stalfos, Stalfos knight | Throwing, jumping |
| 3:30 | Zol, Hoarder | Popping out, dropping something |
| 2:28 | Walking Zora, Pirogusu, Kyameron | Splashing |
| 2:22 | Armos statue, Stal | Waking when touched |
| 3:2A | Wallmaster (and 2:20 as it drops) | Grabbing Link |
| 3:32 | Bumper | Touched |
| 2:2A | Kodongo's fire | Its flame landing |
| 2:05, 2:0B, 2:1E, 2:20, 2:21 | Spike block and cannon guard's ball; boulder and thief; falling ice; Zirro and yellow Stalfos; Pokey | Hitting, bumping, breaking, falling, bouncing |

**Silent until hit, touched or destroyed (42):** Stalfos head, Buzzblob, Snapdragon, Octoballoon, Hinox, Moblin, Mini Helmasaur, Antifairy, Mini Moldorm, Poe, Sluggula, Ropa, Bari, Hardhat Beetle, Deadrock, knife guard, Geldman, Toppo, Popo, crab, spark, roller, Rope, Leever, green Stalfos, big spike, fire bar, fire snake, Hover, Antifairy circle, Eyegore, Gibdo, Terrorpin, Pengator, Zoro, Babasu, Freezor, Pikit, Gibo, Tektite, Swamola, land mine.

### A version for each (accepted as a starting point, 2026-12-30)

`tmp\sounds\shared\` (local) has 56 versions in 16 groups. In each group, "0 all in order" plays them all one after another, in the order of the numbers. `tmp\sounds\shared placed\` has each one level, north, south, left and right. They are made by `tmp\sounds\shared_set.py`.

**The rule:** pitch already says north or south, so a version never differs by pitch alone. It has its own rhythm, or a second game sound that belongs to that thing. Both can be worked out at startup from the player's data, like the sounds themselves. Number 1 is the plain sound unless the table says otherwise.

| Group | Versions |
|---|---|
| wings, 3:1E | 1 Keese: three quick flits. 2 raven: the plain sound. 3 vulture: two slow, heavy beats |
| shot, 2:07 | 1 Octorok. 2 archer guard: then the arrow hitting (2:08). 3 javelin guard: a swish (3:06) and a heavy hit. 4 bush guard: rustling leaves (2:1E), then the shot. 5 red Goriya: three quick shots. 6 red Zazak: then a flame (2:2A). 7 Lynel: two low flames, then the shot |
| alarm, 3:04 | 1 sword guard. 2 spear guard: two short calls. 3 Chain Chomp: three clinks (2:05), then a lower call |
| fireball, 3:19 | 1 Medusa. 2 Zora: a splash (2:28) first. 3 Beamos: then its laser (3:26). 4 laser eye: the laser twice. 5 four-way shooter: four quick starts. 6 fire Debirando: backwards, as if rising from the sand |
| jump, 3:13 | 1 Stalfos. 2 bomb guard: then a bomb set down (2:0B). 3 Stalfos knight: lower, then its bones rattling (3:14) |
| pop, 3:30 | 1 Zol. 2 Hoarder: four frantic short ones |
| splash, 2:28 | 1 Pirogusu. 2 walking Zora: then two wading steps (2:1C). 3 Kyameron: four drops, faster and rising |
| scrape, 2:22 | 1 push block. 2 Armos: then two heavy hops (2:21). 3 Stal: three short scrapes |
| thud, 2:0B | 1 rock. 2 person bump: soft and double. 3 boulder: three bounces, fading. 4 thief: then running steps (2:23) |
| clink, 2:05 | 1 spike block: a scrape (2:22), then the clink. 2 cannon guard: two clinks, then a short cannon shot (3:07) |
| fall, 2:20 | 1 ledge. 2 Zirro: a wing beat (3:1E), then the fall. 3 yellow Stalfos: a short fall, then bones (3:14) |
| land, 2:21 | 1 object bump. 2 Pokey: three stacked bounces, rising |
| leaves, 2:1E | 1 bush. 2 falling ice: short and bright, with two clinks (2:05, 3:14) |
| fire, 2:2A | 1 torch. 2 Kodongo: three flames, growing |
| pickup, 3:0B | 1 heart. 2 magic: then the magic meter filling (2:2D). 3 bombs: then a bomb set down (2:0B). 4 arrows: then two shots (2:07) |
| silent (made from scratch) | The enemies with no sound, by how they move. 1 walking: a low growl. 2 floating: a hollow waver. 3 hopping: two rising growls. 4 crawling: quick skittering. 5 out of the ground: sand, then a rising note. 6 sparks and fire: a shaking crackle. 7 traps: three metal beats |

The seven silent groups (now only for keeping related enemies together, see "A sound for each silent enemy"), checked against what each enemy's code does where it says so (`tmp\sounds\moves.py`):

- **walking:** Hinox, Moblin, knife guard, green Stalfos, Gibdo, Eyegore, Pengator, Freezor, Deadrock;
- **floating:** Stalfos head, Poe, Octoballoon, Hover, Gibo;
- **hopping:** Snapdragon, Ropa, Tektite, Pikit, Toppo;
- **crawling:** Mini Moldorm, Sluggula, Rope, Popo, crab, Mini Helmasaur, Hardhat Beetle, Terrorpin;
- **out of the ground or wall:** Geldman, Leever, Zoro, Babasu, Swamola;
- **sparks and fire:** Buzzblob, Bari, Antifairy, Antifairy circle, spark, fire bar, fire snake;
- **traps:** roller, big spike, land mine.

**A hidden enemy must stay silent.** Leevers, Geldmen, Zoros, Babasus, Swamolas, Toppos and Zols hide until they come out, and a sighted player can't see them then. The mod must sound them only while they are drawn.

**Measured, not heard.** Every version was compared with all the others and with the other chosen sounds, at up to 10 semitones apart (one thing far north, the other far south). Versions that came out too alike were changed. The closest left within a group are Medusa and the four-way shooter (0.83), and heart and magic (0.80). Across groups: rock and the wall bump (0.87), and Wallmaster with Medusa and with fire Debirando (0.87).

### A sound for each silent enemy (accepted, 2026-12-30)

`tmp\sounds\silent enemies\` (local) has 42 sounds, one for each enemy that has none in the game, in the seven groups above, with a "0 all in order" file for each group. `tmp\sounds\silent enemies placed\` has each one level, north, south, left and right. They are made from scratch by `tools/make_sounds.py` into `sounds\`, except that for Hinox and the knife guard the mod adds one of the game's effects. They follow what the enemy looks like and how it moves, partly from general knowledge of the game, so they are open to correction.

| Group | Sounds |
|---|---|
| walking | 1 Hinox: a very deep growl, then a bomb set down (2:0B). 2 Moblin: two short snorts. 3 knife guard: a short grunt, then two clinks (2:05). 4 green Stalfos: rattling bones. 5 Gibdo: a long, low moan with dragging feet. 6 Eyegore: two heavy stone steps. 7 Pengator: a honk, then a slide. 8 Freezor: shivering ice. 9 Deadrock: a short growl, then a stone knock |
| floating | 1 Stalfos head: a waver with chattering teeth. 2 Poe: a ghostly "oo". 3 Octoballoon: swelling up, then a squeak. 4 Hover: light skips over water. 5 Gibo: a soft double wobble that echoes |
| hopping | 1 Snapdragon: a hop, then two snaps. 2 Ropa: a leafy, springy hop. 3 Tektite: three quick high hops. 4 Pikit: a hop, then its tongue lashing out. 5 Toppo: rustling grass, then a squeak |
| crawling | 1 Mini Moldorm: ticks that speed up. 2 Sluggula: two slow squelches. 3 Rope: a rattling hiss. 4 Popo: soft bubbles. 5 crab: clicks in pairs. 6 Mini Helmasaur: a tap on its metal mask, then small steps. 7 Hardhat Beetle: a hollow bonk with a buzz. 8 Terrorpin: two slow knocks on a shell |
| out of the ground | 1 Geldman: pouring sand, then a grunt. 2 Leever: a whirr that spins up. 3 Zoro: a fast, high scurry. 4 Babasu: two short, low scurries. 5 Swamola: two bubbles, then a rising roar |
| sparks and fire | 1 Buzzblob: two electric wobbles. 2 Bari: two soft pulses, then a crackle. 3 Antifairy: a quick, clashing twinkle. 4 Antifairy circle: a twinkle that goes round. 5 spark: dry, uneven zaps. 6 fire bar: a flame sweeping past. 7 fire snake: a trail of small flames |
| traps | 1 roller: a log rolling. 2 big spike: a rush, then an iron clang. 3 land mine: two small ticks |

Measured like the versions above, against each other and everything else chosen. The closest are Gibdo and the fire bar (0.82), Buzzblob and Wallmaster (0.82), and Terrorpin and Sluggula (0.80).

## What is built (2026-12-30)

| File | What it does |
|---|---|
| `src/access/cue_bank.c` | Makes the 114 sounds at start-up, in about half a second: 71 from the player's own game data, by a table of effect numbers and edits; 41 from the files in `sounds\`; 2 from both |
| `src/access/cues.c` | The mod's own sound device (48,000 Hz, about 10 ms at a time) and its mixer: side, pitch and distance |
| `src/access/nav_scan.c` | What is in view that has a sound, and where. Touching tiles of one kind are one thing |
| `src/access/nav.c` | Method A: what sounds next, how fast each thing repeats, and arriving |

**Settings** in `zelda3.ini`: `NavSounds` (`all` is method A, `near` is method C, `off` leaves only the key), `NavNear` (how near "near" is, 3 squares) and `NavVolume` (0 to 100; 50 plays the sounds as made).

**Keys** (`KEYS.md`):

- **E** (both triggers + A on a controller) plays everything in view once, left to right, and in one column from the top. It works with every setting. The sounds that play by themselves wait until it ends. Each thing sounds from where it is at that moment, and one that has gone out of view is skipped. With nothing in view, it says "Nothing in view."
- **N** (both triggers + Y) changes between near and all until the game closes, and says "Near sounds." or "All sounds."
- **U** (both triggers + X) turns the hum of the walls on and off, and says "Wall hum on." or "Wall hum off."

The keys and the phrases are proposals, for the owner to change.

**How it plays** (starting values, for the owner to change by ear):

- **Speed:** a thing right beside Link repeats about three times a second, one 8 squares off or more every 2 seconds. In between, each square nearer is faster by the same share: about 0.5 seconds at 2 squares, 1.2 at 6.
- **One at a time:** a sound starts only when the one before has nearly ended, so that each can be heard. In a crowd the nearest thing keeps its true speed, and the rest share what time is left. It never sounds twice running while something else waits, so a long sound right beside Link, such as stairs, is a little slower.
- **Something new in view** is heard before anything is repeated, the nearest first.
- **Side:** fully left or right at 8 squares. **Pitch:** 5 semitones at 7 squares. **Loudness:** half a dB softer for each square, at most 4.
- **Large things** (pits, water, ledges, rows of bushes) sound from their nearest point, so the sound moves along as Link does.
- **Silent** in menus, messages and room changes, while the game is paused, and while Link can't move.

### Speed and arrival

The owner wasn't sure of hearing every sound clearly in the first try. Measured then: near Link, every sound stood at least 17 dB above the game's music and the rain in its strongest band, but things far off were made up to 12 dB softer, and in busy places the sounds overlapped. Now that speed says how far a thing is, loudness hardly has to.

- **The arrival sound** (`sounds\arrival.wav`) is a plate pressed, then a ring: "switch 3" of the first set, proposed on 2026-12-30 and waiting for the owner's ear. It plays in the middle, at one pitch, and nothing else sounds for half a second. Two others to compare are in `tmp\sounds\arrival\`. On 2026-12-31 the owner asked for sharper ones: six were made (`tmp\sounds\arrival new\`, by `tmp\sounds\arrival_set.py`), and they chose number 4, three quick steps up, which is now `sounds\arrival.wav`.
- **On the same tile:** doors, stairs and switches.
- **Right up against it** (proposed): chests, pots, bushes, rocks, signs, torches, ledges, people and items for sale, since Link can't stand on them.
- **Never:** pits, water and enemies. Their sound is a warning, so it goes on.
- The thing's sound comes back once Link is more than half a square away. Coming into a room by a door, he is already on it, so nothing is said.

**Ledges** sound only from the side Link can jump from, and only when the floor beside them is on the level he is on: joined to where he stands, on screen, without crossing a wall, a fence, a ledge or stairs. So the edge of a raised platform is silent until he has climbed it. **Stairs on one screen** are "up" or "down" by which end is the top: the north end outdoors and for tiles `0x1D` to `0x1F`, the south end for `0x3D` to `0x3F`, which lead into a sunken floor.

**Checked against the replays:** of the jumps off ledges in all 13 chapters, 35 of 37 outdoors and all 23 indoors were from a ledge that was sounding. All 34 climbs of stairs inside a room were called "up".

### Dark rooms

With no torch lit, what is inside the lamp's light sounds, and what shines by itself outside it. Only the walls the lamp lights hum. The game draws the light as a cone in front of Link on background 1, and the mod reads that layer, so it knows exactly what is lit (`Lit`, `src/access/nav_scan.c`). Compared with the game's own picture on 7 chapters, 2,520 things sounded in dark rooms and 21 of them were on black. Without the lamp, only what shines sounds. Once a torch is lit, the whole room is visible, so everything does.

**Some things shine by themselves in the dark,** outside the light, and a sighted player sees them: Antifairies, crystal switches, hearts, blue and red rupees, bombs and arrows to pick up, fireballs, and flames. Those that have a sound are heard (`Shines`, `src/access/nav_scan.c`). A red rupee, a blue one, a heart, arrows and a bomb were also put down in a dark room and looked at; a green rupee and a magic jar there were black.

Checked 2026-12-30 on 7 chapters, comparing each sprite outside the light with the game's own picture and looking at one of each kind. What decides it is the sprite's colours: the darkening covers only the last four of the eight sprite palettes (bit 3 of `sprite_oam_flags`). Of those, 1,334 of 1,361 were black, and the rest probably had something else in the same place. So green rupees, rats, Keese, Stalfos and most enemies really are invisible there. Sprites with the first four palettes were drawn, except those with nothing to draw at that spot, such as Medusas. The first note of this, that a sighted player sees only what the lamp lights, was an assumption and wrong.

### The hum of the walls

Four soft tones that go on without a break, one for each side of Link: a wall to the west from the left, to the east from the right, to the north 5 semitones up and to the south 5 down, both in the middle. Each is loudest when he touches the wall and gone at 4 squares, so a gap in a wall is heard as its hum dropping away. At its loudest, one side is about 10 dB softer than the other sounds. It is made in `src/access/cues.c` from sine waves at 110 and 111 Hz, which makes it swell once a second. `WallHum` (0 to 100) sets how loud it is.

**Furniture, fences, trees and houses hum too,** since the game doesn't tell them from walls. Pots, chests and other things with a sound of their own don't.

### Clearer sounds (2026-12-30, for the owner to listen to)

The 13 replays were used to count which things are in view together, and every pair was compared at up to 10 semitones apart. The commonest sounds (door, pot, bush, switch, chest, stairs) were mostly short bursts of noise. That made them alike, and north and south hard to hear, since noise has little pitch. Nine were remade, all from the game's own effects:

| Kind | Now |
|---|---|
| door | A short thump (3:15), then two rising notes (3:10, the map opening) |
| pot | Link throwing it (3:13), then the smash (2:1F) |
| chest | The chime of a chest appearing (3:1A), high, then lower |
| switch | The click (3:25), then a high tick (3:0D) |
| stairs up, stairs down | Three ticks (3:0D) going up, or going down, over soft footsteps (2:16, 2:18) |
| bush | Two rustles (2:1E), filtered so that they have a pitch |
| water | A splash (2:24), then a drop (2:28), filtered in the same way |
| rock | A thud (2:0B), then a chip of stone (2:05) |

Overlap between sounds that are heard together fell by about three quarters by this measure. The pitch is now clear in all but the switch and the rock. Closest that are left: spike block and switch (0.66), rock and sword guard (0.65), bush and water (0.63). Each sound before and after is in `tmp\sounds\clearer\` (local).

**Nothing hidden is given away.** Checking the lists against pictures of the screen showed a fairy sounding from inside a tree. So these are silent until a player who can see would know: pickups in trees and under rocks; enemies under sand or water or in a bush; Armos statues and Stals until they wake; Hoarders, which sound as the bush or rock they sit under; walls to be bombed. **Medusas and four-way shooters have no sound at all for now:** the game draws only a statue in the wall, and doesn't show which statues shoot.

**In view but silent, for later:** warp tiles and portals, whirlpools, spikes, conveyors, ice, tall grass, crystal pegs, hammer pegs, gravestones, big-key locks, the fairies' ponds, King Zora and the catfish, the lumberjacks' tree, and the bosses.

**Checked** (`tools/game_tests/nav_sounds.c`; `TESTING.md`): 112 of the 113 sounds match the ones the owner heard, and the bee is 13 ms longer at its end. On all 13 chapter replays, about a million frames, the mod changed no game memory and every cue was in view.

## Order of work

1. Study the game's sounds, and let the owner listen and choose (done 2026-12-30).
2. The mod's sound device and mixer, with side, pitch and distance (built 2026-12-30).
3. Method A in Link's house, then outside it, with save states (built 2026-12-30). The owner tried it the same day and asked for speed and an arrival sound, built the same day. **Next: the owner tries those** with F1 to F4: Link's house, outside it, the village, and a dungeon room.
4. Bump sounds and touch speech.
5. The owner tries method A, then method C by changing the setting.

## Open questions

1. **Dark rooms:** settled on 2026-12-30 ("Dark rooms").
2. **Names of people** in touch speech: "Uncle" or "Man", when a first-time player may not know who it is yet.
3. **Up and down at the start:** the normal pitch of each sound has to be learnt before "higher" means anything. If that is hard by ear, being level with a thing could get a small extra signal.
4. **Hidden things:** a cracked wall can be seen and may have a sound; a bombable wall without cracks can't, and must not. Whether the data tells the two apart is not checked.
5. **Stairs up and stairs down.** The game has a sound for each. Whether the screen shows a newcomer which is which is not checked; if it doesn't, the mod must use one sound for both.
6. **Blocks that can be pushed** (silent until the owner decides). The game knows which blocks move, but many look just like those that don't, so a sound would tell the player more than the screen does.
7. **How many ledges is too many?** Counting only those on Link's own level halved them (2026-12-30), but outside his house they are still 3 of the 8 things in view.
