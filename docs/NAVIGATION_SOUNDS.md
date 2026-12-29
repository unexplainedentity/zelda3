# Navigation sounds

The design of the navigation milestone's sounds, begun 2026-12-30. Nothing here is built yet. The game's data behind it is in `NAVIGATION_DATA.md`, the audio path in `AUDIO.md` (section 8 for the mod's own device). Work happens on the `navtest` branch.

## Decided by the owner (2026-12-30)

1. **Method A first, then method C.**
   - **A, always:** everything in view sounds from its own direction all the time.
   - **C, both:** things near Link sound by themselves, and a key plays the whole screen.
2. **Direction follows the screen, not the way Link faces.** North is always straight ahead.
   - East plays from the right, west from the left.
   - North of Link is higher in pitch, south is lower, and level with him is the sound's normal pitch.
   - The two combine: south-west is left and lower.
3. **Each type of object has its own sound.**
4. **Bump sounds** when Link is stopped: one for walls, a different one for objects, as far as the game's data allows (below).
5. **The screen reader says what Link is touching,** once. It says it again after he has moved a step away and come back, or when a person has moved away and bumps into him again. To be fine-tuned by ear.
6. **The sounds are made for the mod,** to fit the game's own sound design, after studying it. A few variations of each, as WAV files in one folder, named by sound and number: `wall 1.wav`, `wall 2.wav`, `pit 1.wav`.
7. **Scenery that only blocks the way stays quiet until Link bumps into it.** Ordinary trees, fences, house walls, cliff faces and furniture get only a bump and their name when touched, and no sound of their own. Things Link can use, enter, pick up, talk to or be hurt by, and ledges he can jump from, sound all the time.
   - **Exception: scenery that looks different from its neighbours** gets its own sound too, and its touch speech says what looks different, for example "Light green tree.", not what to do about it. Each case has to be found and added by hand. The lumberjacks' tree (area `0x02`) is the example, checked in pictures from the replays of chapters 5 and 7:
     - **Early** (`sram_progress_indicator` 2): the same dark green as every other tree, with the two lumberjacks sawing it from both sides (sprite `0x2C`). Talking to the one on the right gives message `0x12D`, a hint about the tree (`Sprite_Lumberjacks`, `src/sprite_main.c:12740`).
     - **Later** (`sram_progress_indicator` 3): the lumberjacks are gone and the tree is a lighter, yellowish green than all the others. It is a sprite now (`0x3B`, `Sprite_LumberjackTree`, `src/sprite_main.c:7059`), so the mod can recognise it.
     - **After Link dashes into it:** its leaves fall, leaving a hollow stump with a dark hole.

## Starting values (proposed, for the owner to change by ear)

- **One branch, with the method as a setting.** A and C share nearly all their code: A is C with "near" set to the whole screen, and C adds the key. The owner can then switch without another build.
- **Pitch:** an octave higher at 7 squares (112 pixels) north, an octave lower at 7 squares south, even steps between, no change beyond that.
- **Side:** fully right or left at 8 squares (128 pixels), half the width of the view.
- **Distance:** nearer is louder.
- **Many things at once:** each thing repeats a short sound, taking turns, instead of humming without a break. Touching pots or bushes count as one. In 90% of moments there are 7 things or fewer, and at most 18 (`NAVIGATION_DATA.md`, section 9).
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

## First list of sounds

- **Bumps:** wall, object, person.
- **Ways through:** door, stairs, pit, ledge, water.
- **Objects:** chest, pot, bush, rock, sign, torch, block, switch.
- **Living things:** person, enemy. One enemy sound for now; the combat milestone will want more.
- **Pickups:** rupee, heart, key, item.

## How to study the game's sounds

Play every effect of the game with no window (`tools/game_tests/windowless.h`, `ZeldaRenderAudio`) into WAV files under `tmp\`, then measure length, pitch, how the pitch moves, noise and echo. These recordings are the game's own sound data: keep them local and never commit them (`LEGAL.md`). The mod's sounds are made from scratch in code, with the same character, never from the game's samples.

## Order of work

1. Study the game's sounds, make the folder of WAV files, and let the owner listen and choose.
2. The mod's sound device and mixer, with side, pitch and distance. Check it with no window by measuring what it plays.
3. Method A in Link's house, then outside it, with save states for the owner (`tools/game_tests/README.md`, `listening_states.c` for the pattern).
4. Bump sounds and touch speech.
5. The owner tries method A, then method C by changing the setting.

## Open questions

1. **Dark rooms.** A sighted player sees only what the lamp lights. If everything in a dark room sounds, the mod gives away more than the screen does. This comes early: the passage under the castle (room `0x55`) is dark.
2. **Names of people** in touch speech: "Uncle" or "Man", when a first-time player may not know who it is yet.
3. **Up and down at the start:** the normal pitch of each sound has to be learnt before "higher" means anything. If that is hard by ear, being level with a thing could get a small extra signal.
4. **Hidden things:** a cracked wall can be seen and may have a sound; a bombable wall without cracks can't, and must not. Whether the data tells the two apart is not checked.
