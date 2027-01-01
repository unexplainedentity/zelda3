# The pathfinder

The owner's new plan for navigation, begun 2026-12-30. The plan in the owner's own words is in `PLAN.md`, goal 2; this doc turns it into a design. **A first version is built, for the owner to try** ("What is built"); the alerts are not. It replaces "everything in view sounds" (`NAVIGATION_SOUNDS.md`) as the main way to get around, because there turned out to be too many things in most places. The game's data behind it is in `NAVIGATION_DATA.md`.

## Decided by the owner

**On 2026-12-31,** after trying the beacon in words, which they liked:

- **The turn after is said with each direction:** "West 4 then north.", without commas (the owner, after the 10:03 and 12:57 tries).
- **"Slightly"** instead of "a little", and **"not accessible"** instead of "no way found".
- **26 things in the village** is fine; so are "then north" on short stretches, and saying a direction again every two seconds, which may become a setting.
- **Numbers,** as proposed: each pot by itself, bushes and rocks by the clump, and warp tiles in the list. See "Numbers".
- **The arrival sound** is now "three quick steps up", number 4 of six sharper ones.
- **The sound beacon is gone,** for now: the beacon leads in words only. What it was: "The sound beacon", below.
- **The list holds everything in the area or room,** seen or not (choice B, below). It replaces what had been seen and the ways on.

**On 2026-12-30** (what the two decisions above have changed is marked):

1. **A list of things to go to.** The player picks one, and a beacon leads there.
   - The list always opens on the thing closest to Link, whatever its category.
   - Categories filter it: all, exits, chests, people, pots, pickups (hearts, rupees, bombs, magic on the ground) and so on.
2. *(Set aside 2026-12-31.)* **The beacon** uses the speed and side of the navigation sounds. **Its pitch slides up as Link comes nearer to the end of the way** (the owner, after a first try, 2026-12-30), instead of saying north or south. It is short, like a bongo, medium to high in pitch, clear and distinctive. **Chosen: 5, bongo and wood block** (`sounds\beacon.wav`).
3. **If Link strays, the route is worked out again** from where he is, by the nearest way.
4. **Text instead of the beacon:** directions that change as Link moves. Asked for on 2026-12-31, first as a setting: updated every couple of seconds as he moves, one direction at a time, and pointing out a new path at once if he goes the wrong way.
5. **Alerts for hidden things outdoors:** a short bell or beep, and later a short description of what a sighted player would notice, such as a crack in a wall. **Chosen: 4, two beeps** (`sounds\alert.wav`).
6. **Keys:**

   | Keyboard | Controller | What it does |
   |---|---|---|
   | `[` and `]` | L2 + D-pad up and down | Previous and next thing |
   | Left Shift + `[` and Left Shift + `]` | L2 + D-pad left and right | Previous and next category |
   | `\` | L2 + X (proposed) | The beacon to the thing last said, on or off |
   | P (2026-12-31) | L2 + right bumper (proposed) | The direction again, if he has missed it |

7. *(Changed 2026-12-31.)* **How far the list reaches:** what is on screen or has been, and the ways on. Everything in the area, seen or not, may be added later as a toggle, once the owner has felt how this plays.
8. **Volumes:** every sound of the mod gets its own, later.
9. **The sounds of things in view are off** (the owner, 2026-12-30), and removed on 2026-12-31.
10. **Still being thought about by the owner:** combat, probably a beacon for enemies nearby; exits and areas not yet explored, to be looked at with the world map; and whether the dungeon map has to change, after the world map.

## What is built (tried three times by the owner, and changed each time)

| File | What it does |
|---|---|
| `src/access/pathfinder.c` | The list, the keys, and the beacon |
| `src/access/numbers.c` | The number of each thing, which stays its own |
| `src/access/route.c` | Finds the way on foot, and the ways out |
| `src/access/path_log.c` | The beacon log |
| `src/access/nav_scan.c` | Also looks at a whole area or room: what is made of tiles, on both floor levels (`NavScan_WholePlace`), and people and things (`NavScan_PlaceSprites`) |

### The list

- **Opening:** the first press of any of its keys says the closest thing, whatever its category: "All. Pot 2, 3 west. 1 of 5." After 10 seconds without a key, or in another area or room, the next press opens it anew.
- **Moving** says the next thing only: "Door, 2 east, 7 south. 2 of 3." It goes round at both ends. The closest comes first, measured straight, as the words say it.
- **Categories:** All, Exits, Chests, People, Pots, Pickups, Bushes, Rocks, Other (signs, switches, torches, hammer pegs, warp tiles). Empty ones are skipped when changing category. If the one he is in becomes empty, `[` and `]` say "Category empty." (the owner, 2026-12-30). Each starts at its closest thing.
- **What is in it:** everything in the area or room, seen or not, lit or not.
  - **People and things outdoors that are far off** don't exist yet: the game makes each one as its place comes near the screen. Until then the list has it where the game will put it (`sprite_where_in_overworld`). Those that the game would take away again at once, because of what Link has done or carries, are left out (`ExpectedCue`, `src/access/nav_scan.c`; checked by letting the game make all of them, 2026-12-31).
  - **Houses and caves often share a room,** each in its own quarters of it. Only the one Link is in is listed (`Route_Quarters`). A dungeon's rooms are listed whole.
  - **A shut door and the doorway behind it** are one door.
- **"Not accessible"** (the owner's words, 2026-12-31) follows a thing he can't walk to now.
- **It is brought up to date before every key is answered,** so it never names what is gone. What is still there keeps its order, and what is new comes at the end. If the thing last said is gone, `\` goes on to the closest of its kind: with pots, chests and things to pick up it starts the beacon there, and with doors, people and so on it only says it, as one isn't as good as another. If there is none, it says "No more pots.", or whatever the kind is (the owner's words, 2026-12-30). Until the owner's second try the list was only read again after 10 seconds without a key. Pressing faster, they were led 22 times in two minutes to a pot they had already lifted.
- **If there is nothing:** "Nothing here." (draft)
- **Left out for now:** enemies, tall grass, ledges, water, pits. **Blocks that can be pushed** are left out for good reason: many look like any other block, so naming them would give something away.
- **Nothing hidden is told,** which stays so with everything listed. Hearts, rupees, bombs, magic, fairies and apples the game has placed outdoors are all in trees. The throne room's ornament and the Sanctuary's cupboard cover a way out; the list and the navigation sounds now leave it out until it is pushed aside. The sounds had given it away.

The words are drafts, for the owner to change (question 4).

### Numbers

Built 2026-12-31 (`src/access/numbers.c`), as the owner agreed. "Pot 4", "Door 2", "Bushes 3"; no number where there is only one of a kind.

- **By where it is,** not by how close: clump by clump from the upper left, and within a clump row by row, so pots side by side follow each other. The list still starts with the closest.
- **One number for all that stand together:** bushes, rocks and hammer pegs. "Bush 3" if the clump is a single one.
- **It never changes.** Everything is numbered as Link comes in, before he can lift anything, and remembered while the game runs. What is lifted, cut or opened leaves its number empty, and gets it back when it is there again.
- **After the game is started anew** they are worked out afresh, and come out the same: chests opened before and rocks moved off stairs are counted, and doors go by the room's own table, so that it doesn't matter if they are shut. In the 13 chapters that held for all but 31 of 12,765 returns (0.2%), all of them doors in places the story has changed.
- **Nothing hidden shows by a gap.** A way in that was hidden at first gets the last number, and only once it is open.
- **Hearts, rupees and the like that were dropped** have a number only while they lie there.
- **Ways out** are numbered by the stretch of the edge. Strips along the edge that nothing leads to don't count. One he can't get to yet does, so a number may be missing from the list.
- **Two houses in one room** each count from 1.
- **"Pot 3 in the way."** says which one. After a pot is lifted, `\` goes on to the one that is the shortest walk, not the closest, which may stand behind another.

Checked in all 13 chapters (`numbers` mode): no two things of a kind ever had the same number, and none changed in 12,765 returns. Numbering a place takes half a millisecond at most. Seen in pictures (2026-12-31): warp tiles are blue squares outdoors and orange star tiles indoors, and hammer pegs don't look like pots, so all can be told by looking.

**A warp tile** takes Link away only when he stands within a quarter of a square of its middle (`TileDetect_MainHandler`, `src/player.c`). The beacon leads up to it and stops in front of it.

### The beacon

In words since 2026-12-31. The words are drafts.

- **`\` starts it** to the thing last said, with the first direction: "Beacon on. Chest. West 3 then south.", and stops it: "Beacon off." If there is no way: "Not accessible. Chest, 6 east, 4 south."
- **One direction at a time,** to the next corner, with how many squares, and which way it goes from there: "East 5 then north." The last stretch has nothing after it: "North 3." With a comma, "South, 3 then west" was heard as "3 then west": of the 43 times the owner set off the wrong way on 2026-12-31, 12:57, 25 were the way after "then". Also "then slightly north" and "then jump south".
- **As he walks,** it is said again every two seconds with what is left. At Link's speed that is 11 squares, so most stretches are over sooner, and the next direction comes instead.
- **When he stops,** it is said three times more, two seconds apart, and then no more until he moves or bumps into something (the owner, 2026-12-31, since P now says it at any time). The first of the three comes a third of a second after he stops, as he is waiting for it, or a little more than a second after the last direction. P and other speech don't start it again.
- **The next direction** comes at the corner, but never within two thirds of a second of the one before, so that each can be heard. It comes 24 frames (0.4 seconds) earlier where walking on would take him over a pit, off a ledge, into deep water or out of the area (`Route_Risky`). Then, if he stops short of the corner, the rest of the walk there is told again.
  - Until 2026-12-31 it was early everywhere. In the owner's log he let go of the key anywhere from at once to half a second after it, so in 26 of 65 turns he stood short of the corner and was called back.
  - **Corrected the same day, after the 10:03 try:** the turns came 9 frames after the corner, not at it, 23 of 32 in the log, because `Read` let a new direction last a while before saying it, meant for brushing past things. Link was then almost a square past, and was sent back. That was what the owner felt as twitchy. With a listener as quick as he now is, at the corner is best again: sent straight back 1.7% of the time against 2.7%, and half a second quicker for each trip than 9 frames late; 4 or 8 frames early is worse.
  - Of 0, 6, 12, 18 and 24 frames, tried with a listener who lets go as unevenly: 24% of the turns were taken back at 24 and 8% at 0, and as many arrived. Always 0 made him fall into pits an eighth more often. As built it is 4% (counted better; 21% for 24 frames), 0.8 seconds quicker for each trip.
- **The wrong way:** 0.2 seconds after he sets off another way than the one said, the way is worked out again from where he is and said at once: "New path. West 6.", or only the direction if it is still the same one. Of two ways as good, the one he is already walking is taken. If he was already walking that way when the direction was said, he first gets 1.2 seconds to hear it and turn.
- **Before he is sent straight back** the way he came, the mod looks whether there is a way on from where he is that is as good. With a listener who now and then takes the way after "then" too soon, as the owner did, these two halved it, from 3.0 to 1.5% of the turns, and of ways over 50 squares 82% arrive instead of 74%.
- **"Slightly west."** is a step of less than a square, so "1" is always a whole one. It is said when he stands beside a narrow way and can't go on otherwise. As soon as it is done the next direction comes, since such a step is soon too long. **"Jump south."** is a ledge.
- **P** says the direction again, as it is by now: "West 2 then north." With no beacon: "No beacon active." (the owner, 2026-12-31).
- **When something else speaks,** such as a message or the list, the direction waits a second and a half and is then said again.
- **Beside a narrow way,** against the wall, he is sent to the side first. As soon as he is less than half his width beside the opening, he is sent straight on: held alone, that direction lets the game slide him in. Past a pit or a person he is brought fully onto the line first, since the game doesn't help there.
- **Something to clear away** is said when he is against it: "Bush in the way.", "Rock", "Pot" or "Peg".
- **Arriving:** the arrival sound, and for a thing he has to face, which way it is: "Chest, north."
  - The way to such a thing ends with a step towards it, so its direction is the last one heard. It counts only when he is against it and facing it. Before, it counted as he came along beside it, and the owner ran past the chest.
  - Chests and signs only from below, where they are opened and read.
  - Something to pick up counts only when he has got it. A rupee set in the floor is one tile wide and is taken when the middle of his leading side comes over it, so he is brought into line with it first, then to it. If he is beside or over it and hasn't got it, he is led a step back, to come in straight.
  - A way out counts when he leaves by it.
  - Squarely in front of it, or it doesn't count: half beside it, A misses.
  - If it goes before he is there: "No more pots. Beacon off.", or only "Beacon off." if there are others.
- **A clump** of bushes or rocks is led to where it is easiest to walk up to, squarely in front of it.
- **It works the way out again** when he is 24 pixels off it (and off the stretch before, as turns are told early), when a door on it shuts, or when the person he is going to has walked on.
- **`ArrivalVolume`** sets the loudness of the arrival sound, 50 as made, 0 = off.

### The way

Dijkstra's search on tiles of 8 pixels. Link's body is two tiles each way. A turn costs as much as four tiles, so the way has few corners. It takes 0.2 to 2.7 milliseconds, and opening the list 6 at most, of a frame's 16.7.

- **Known to it:** walls, deep water without the flippers, rocks without the gloves, pits, spikes, closed doors, push blocks, people and shop goods, whirlpools; both floor levels and the stairs between them; ledges, which go one way.
- **It goes round if it can:** the edges of pits, and bushes, pots and rocks that would have to be cleared.
- **It never leads through** a door or stairs out of the area on the way to something else.
- **How far a jump or a flight of stairs carries Link** was measured in the 13 replays: 54 pixels off a ledge indoors, 40 up or down stairs in a room; outdoors 57 or more south, 41 or 49 north, 50 to the side and 24 down, and aslant 32 to the side and 51 down or 41 up.

### Checked

`tools/game_tests/pathfinder.c`, run with no window (`TESTING.md`):

- **Against real play:** in all 13 chapters, for 6,713 of 6,828 stretches Link really walked (98%), the route finder finds a way too. Some of the rest needed the hookshot, a key or a pushed block.
- **The list, against real play** (`place` mode, 2026-12-31): in all 13 chapters it had every person and thing on screen, every one of the 70 it said was waiting further off was there when the game made it, and all 237 times Link walked off an area's edge it had a way out on that side. Nothing it left out as another house's was on screen.
- **By the beacon alone,** without enemies: Link was set down in 312 places and led to up to six things in each, 1,136 in all. Since the list holds everything, the ways are longer, so they are counted by length. Each has a minute.

  | Squares by the way | A walker who goes at once where the beacon leads | By the words, acting on each 0.75 seconds later |
  |---|---|---|
  | Up to 12 | 97% | 96% |
  | 13 to 25 | 95% | 94% |
  | 26 to 50 | 90% | 91% |
  | More | 79% | 82% |

  The words were measured again on 2026-12-31 with pots one by one and bushes in the list, 1,232 of them arriving, by a walker who lifts what he is told is in the way and sometimes turns too soon.
- **The steps the owner tries** at F1 to F5 are walked through by the `tour` mode, by the words, with the enemies there. All arrive but one at F2, a way out where soldiers send Link home. Found this way on 2026-12-31: beside the stairs at F5 a post kept him from stepping into line with a rupee, and "A little west." went on for good. He is now sent the other way first.
- **Weak point of the words:** after a jump. A listener still holding the direction walks on past the place before he hears the next one, and is then called to and fro: seven seconds for the first rupee at F5, against three by the sound. Leaving out the step back from a rupee he is already in line with was tried on 2026-12-31 and undone: it made the rupees slower.
- **Known to go wrong:** rows of pots that all have to be lifted, swimming near the edge of an area, and whirlpools.
- The mod changed no game memory in about a million frames.

### The owner's third try, by the words (2026-12-31, 01:02 to 01:18)

From the beacon log:

- **38 of 48 arrived,** in 5.7 seconds in the middle, and he walked 1.3 times the way. By the sound, the time before, it had been 13 of 19 and 2.0 times. Of the other ten, nine were stopped by the key and one ended when he left the place.
- **He stood still for two thirds of the time,** 238 of 361 seconds, mostly to listen.
- **Turns were told and then taken back** 36 times within a second and a half, 49 times in all as `tools/beacon_log.py` counts them: it is told early, he stops to hear it, and so he is short of the corner and is told the rest of the walk. Put right the same night: the turn is said with the stretch before it, and later ("The beacon").
- **33 times he set off the wrong way,** and only one of those was within a second of being hit.
- **27 seconds at a way on south of Link's house:** the soldiers there send Link home with a message each time, and the beacon kept pointing past them.

## The beacon log

With `LogBeacon = 1` in `zelda3.ini` (on during development), the mod writes `access_beacon.log` in the repo folder while the game runs (`src/access/path_log.c`). It holds positions and buttons, never game text, and git ignores it. `python -I tools/beacon_log.py access_beacon.log` sums up the last session: for each beacon how it ended, how long it took, how far he walked against the length of the way, how often it was worked out again or he was stuck, and how long after a turn was told he took it.

Each line has the time, the pathfinder's own count of frames (60 a second), and one of these. Places are in pixels from the corner of the area or room.

- **`list`**, and a line for each thing in it, whenever the list opens. **`gone`:** what was in it and no longer is, at the next key.
- **`way start`, `strayed`, `moved on`, `shut`:** the way found, corner by corner (`j` marks a jump), and why. **`no way`:** none.
- **`corner 2 of 5`:** the beacon has gone on to the next corner.
- **`. link`:** six times a second, where he is, the buttons held, and where he is to go now, from him.
- **`said`:** each direction. **`corner 1 of 5 at … back`:** he stopped short, and the walk to that corner is told again.
- **`stuck`:** he has pushed for three quarters of a second without moving, with the tiles and sprites around him.
- **`in the way`, `pause`, `go on`, `off`** and why. The lines go on for five seconds after it is off, to show what the player does there.

## Keys: what was checked

Two problems were found in the port's own code, with no window (2026-12-30):

- **Right Shift is the game's Select button,** which opens the save menu in play. So the category keys are Left Shift only (the owner, 2026-12-30).
- **An arrow key let go while Shift was held stayed pressed,** and Link walked on; one newly pressed did nothing. Solved: `Access_FindKeyCommand` (`src/access/access.c`), called from `HandleInput`, sends a key let go to the command it was pressed for, as the controller code does, and lets a game button work while Shift is held.

**On a controller, `\` is L2 + X** (proposed): on the dungeon map that button still gives the overview.

## What the game's data allows

- **Reach.** The ground of the whole area or room is in memory, not only the part on screen: `overworld_tileattr` outdoors, the two attribute tables indoors (`NAVIGATION_DATA.md`, section 2.2). An area is 512 or 1,024 pixels each way, and the view is 256 by 224. Indoors, everyone in the room is in memory too. Outdoors, people, enemies and loose items exist only near the screen (section 4.1); further off, the game knows only where each will appear (`sprite_where_in_overworld`).
- **Open edges.** Outdoors, most ways to the next area are just open ground at the edge, with no door. The list finds them as open ground there that Link can get to. All 237 ways he left an area in the 13 chapters were found that way, at the spot where he left (`tmp\navigation\reach.c`, local).

## How far the list could reach, measured

**The owner chose C with the ways on first, and then B on 2026-12-31.** As built, B in the village (F3) is 26: also three signs, and not the rupee, which is in a tree.

Measured 2026-12-30 on the 13 chapter replays, 769 visits to 301 places, counting the owner's five categories: exits, chests, people, pots (touching ones as one) and pickups. **A** is what is on screen, **B** the whole area or room, **C** what is on screen or has been, remembered while the game runs.

| Place | A | B | C |
|---|---|---|---|
| Link's house (F1) | 3: chest, door, pots | the same 3 | the same 3 |
| Outside it (F2), just after leaving it | 1: the door he came out of | 11: also 6 ways out of the area and 4 people | 1: the same as A |
| The village (F3), after some visits | 2: a house door, a person | 24: 12 house doors, 5 ways out, 6 people, a rupee | 7: also 3 house doors and 2 ways out |
| Eastern Palace, room `0xA9` (F4), coming back to it | 2: the big chest, the north door | 11: also 5 doors and 4 groups of pots | 10: all but the east door |

| Things in the list as Link comes in | A | B | C |
|---|---|---|---|
| Outdoors: middle value; nine times in ten, at most | 1; 2 | 4; 9 | 2; 5 |
| Indoors: middle value; nine times in ten, at most | 2; 5 | 6; 14 | 3; 8 |

- **A is nearly empty outdoors.** In 81% of arrivals it holds one thing or none, often the way he just came in by.
- **C starts like A in a new place** and fills up as Link walks. In the village it went from 2 of 25 to 17 of 25 in about a minute of walking, by a player who could see.
- **B tells what nobody has seen yet:** on first coming into the village, 23 of its 25 things.
- **What A and C both leave out** is what a sighted player goes by in a new place: that the ground carries on past the edge of the screen, for example west and south outside Link's house. A list of "ways on", where open ground reaches the screen's edge, would give that without telling more than the screen does.

## The sound beacon

Built on 2026-12-30 and taken out on 2026-12-31, "for now" in the owner's words. It was never committed, so git doesn't have it. The whole version is kept locally in `tmp\backup-2026-12-31-sound-beacon\`: the code, the two sounds, and how `tools/make_sounds.py` makes them.

- **The sound:** choice 5 of six, a bongo and a wood block, by the owner's ear. South was another one, two low, soft taps, the second lower.
- **From where:** from the next corner of the way, fully right or left, or in the middle for north and south.
- **The pitch** slid up over the whole way that was left: 3 semitones each time it halved.
- **The speed** said how far the corner was: every 0.7 seconds at 8 squares or more, six times a second beside it.
- **Checked:** 95% arrived with a reaction of half a second.
- Left Shift + `\` and L2 + right bumper changed between the two, `BeaconStyle` set which came first, and `BeaconVolume` its loudness.

## Alerts for hidden things

The owner chose 4, two beeps, by ear (2026-12-30). It is made by `tools/make_sounds.py`, exactly as heard. **The choices were** (local, `tmp\sounds\alert\`): 1 two bells rising, 2 one soft bell, 3 three quick notes, 4 two beeps, 5 two bells falling, 6 bubble and bell. `alert 0 all in order.wav` plays them in the order of the numbers. The closest to any effect of the game is 0.71.

**The owner's idea of 2026-12-31** (in their words in `PLAN.md`, goal 2): a screen viewer, moved over with the arrow keys, that names the ground and plays a short, unexplained sound on spots that look suspicious; and, very rarely, a vague phrase with an alert sound of its own. Nothing where there is no clue to see. What counts as looking suspicious is image work, so it is settled with the describeme skill and the game's code together (`CLAUDE.md`, "Anything about images"); the table below was made from pictures and code before that rule, without the skill. To settle when it is built:

- **Do they look different by what has to be done?** Outdoors, from the table below, mostly yes: cracks for a bomb, rocks and bushes to lift. But several of the rocks and bushes look like any other, and one house to be bombed has no crack. Dungeons and what hammers, dashes and pushing open are not checked yet.
- **What is the 1 in 64 counted by:** each time Link comes to a screen with such a spot, or something else? And is "once a session" once in all, or once for each spot?
- **Cracks where the story needs them:** whether these follow the same rules.

### What a sighted player sees, before and after

Checked 2026-12-30 with the game's own code: each of the 26 places in `kOverworldSecrets` that hide a way in was pictured untouched, just opened, and after Link left the area and came back (`tmp\navigation\secrets_shots.c`, local; the sheets are beside it).

- **16 stay open for good:** the 8 walls to bomb and the 8 large rocks or piles of rocks. The crack is gone, and there is a dark, ragged hole; the rock is gone, and there are stairs going down in a brown frame. The game keeps this with the save (`save_ow_event_info`, bits `0x02` and `0x20`).
- **10 look untouched again:** the 4 holes under bushes and the 6 warp tiles under rocks. The bush or rock is back as soon as Link has left the area, also by going into the hole itself (`num_memorized_tiles` is cleared, `LoadOverworldFromDungeon`, `src/overworld.c`). Nothing on screen shows that he has been there; a sighted player has to remember.

| Area, map position | What a newcomer sees | What it hides | After |
|---|---|---|---|
| `0x00`, `10E0` | A square of nine bushes, three by three | A hole under the middle one | Covered again |
| `0x15`, `0788` | One bush in the middle of a cross of tall grass | A hole | Covered again |
| `0x1B`, `0570` | One bush with a border of paving stones | A hole | Covered again |
| `0x40`, `10E0` | A square of nine purple flowers, three by three | A hole under the middle one | Covered again |
| `0x05`, `1D4A` | One rock beside a small brown mound | A warp tile | Covered again |
| `0x10`, `0B2E` | One rock among a few bushes, below a fence of stakes | A warp tile | Covered again |
| `0x2F`, `0BB2` | One rock with flowers, inside a ring of tree stumps | A warp tile | Covered again |
| `0x30`, `1D94` | One dark rock with flowers around it | A warp tile | Covered again |
| `0x33`, `02A8` | One rock at the edge of tall grass, behind stone statues | A warp tile | Covered again |
| `0x35`, `0F56` | One dark rock between three bushes, above a ladder | A warp tile | Covered again |
| `0x34`, `03B0` | Cracks in the cliff | A cave | A hole |
| `0x35`, `180C` | Cracks in the cliff | A cave | A hole |
| `0x37`, `0288` | Cracks in the cliff, left of an open cave | A cave | A hole |
| `0x74`, `03B0` | Cracks in the cliff | A cave | A hole |
| `0x77`, `0288` | Cracks in the cliff, left of an open cave | A cave | A hole |
| `0x58`, `1AB6` | A house with no door and two cracks in its front wall | A way in | A hole |
| `0x5B`, `0E2E` | A large crack in a smooth panel of the pyramid; only the super bomb opens it | A way in | A hole |
| `0x18`, `1C0C` | **No crack:** a small house with no door | A way in | A hole |
| `0x13`, `0506` | Five rocks in a tight cross | Stairs | Stairs |
| `0x2B`, `0330` | Five rocks in a tight cross, between two trees | Stairs | Stairs |
| `0x6B`, `0330` | The same, in the Dark World | Stairs | Stairs |
| `0x30`, `0358` | One large rock on a patch of grass in the sand | Stairs | Stairs |
| `0x37`, `040C` | One large rock beside tall grass | Stairs | Stairs |
| `0x3A`, `0A1E` | One of two large rocks on a strip of grass between cliffs | Stairs | Stairs |
| `0x45`, `0868` | One large rock alone on bare ground | Stairs | Stairs |
| `0x77`, `040C` | One large rock beside tall grass | Stairs | Stairs |

**From the code only, not pictured:** the hammer pegs in areas `0x07` and `0x62`, the lumberjacks' tree, and the large grave in area `0x14` stay changed (`save_ow_event_info`, bit `0x20`). The other grave there with a way in under it has no such mark, so it should close again (`kMoveGravestone_Ctr`, `src/ancilla.c`). Cracked walls in dungeons are only partly checked: most drawn cracks there open nothing (`ARTWORK_NAMES.md`, "Cracks").

**What this means for the alerts:**

- Where the change stays, the alert ends by itself: the crack is gone, and the hole or the stairs are an ordinary exit.
- Where the bush or rock grows back, the mod has to decide whether to sound again (question 5, below).
- Under the guiding principle (`SPEECH_RULES.md`), an alert says that something looks unusual, never that it hides something. Some rocks here look like any other rock.

## Dark rooms

The owner's wish of 2027-01-01, for a session of its own (their words: `PLAN.md`, goal 2): the list and the beacon should reflect the darkness, and still tell enough to get where one needs to go. **Built the same day, for the owner to try:** the list by what can be seen, in two ways. The torch sounds and messages are built too ("Torch sounds", "Torch messages").

- **Two ways, `DarkList`:** `seen` (A), the default since the owner played with both (2027-01-02), has all that has been in sight since Link came into the room; `now` (B) has only what is at the moment. N changed between them for a day; the owner took the key out, and may put the choice in the mod menu or remove it.
- **In sight** means on screen, and half of the thing in the lamp's light, or shining by itself (`NavScan_InSight`, `src/access/nav_scan.c`). A door counts by the end of its passage that is nearest. The mod looks 15 times a second (`LookAround`, `src/access/pathfinder.c`; 0.02 ms a frame).
- **With a torch lit** it goes by the same rule (the owner, 2027-01-01): `now` has what is on the screen, `seen` all that has been, whether by a torch or the lamp. Before that day's last change a lit torch brought the whole room into the list, off the screen and behind doors too, and the list shrank from 26 things to 10 as it went out.
- **What was on screen by a torch's light is kept** once it is out. Checked 2027-01-01 against a separate record of what the camera had shown, at all 7 times in the chapter replays when the last torch of a dark room goes out: all 59 things in the list had been seen, and nothing seen was missing. It is kept in both ways.
- **Rooms with a light that never goes out** are not dark, though the game counts them among the dark ones: `0x55`, `0xE4`, `0x109`, `0x10A`, and Ganon's, `0x00`, which has one beside its two torches (`NavScan_DarkRoom`). There the list has everything, as in any room with light.
- **New things are spoken** (`FindSpeech`, built 2027-01-01; since 2027-01-02 only what a lit torch shows, unless it is set to 1, see "The light in sound"): what the lamp or a torch shows for the first time, each thing once. One thing, or two of different kinds, with the place: "Torch 1, 4 west, 1 north." More are counted: "16 rupees." When a torch is lit, it comes after the torch's own message, as a summary: "Top center torch lit. 2 torches, 2 doors, stairs up."
  - It waits until nothing more has come into sight for a third of a second, a second at most, and then a second and a half before the next line (`kNewsQuiet`, `kNewsMost`, `kNewsGap`, `src/access/pathfinder.c`).
  - Not the door Link has come in by, nor what he has heard in the list already.
  - Not while the beacon leads, as it would sound like a direction. It comes once he has arrived, or the beacon is off.
  - In the chapter replays it is 131 lines in 19 dark rooms, about one in 7 seconds of a player who hurries.
- **Remembered** when Link leaves the room and comes back (the owner, 2027-01-02), until the game is closed, the title comes up or a save state is loaded (`ChangeRoom`, `src/access/pathfinder.c`). The game puts lifted pots back meanwhile, so that "Pot" may have become "Pot 1".
- **The beacon** still leads to the thing last said after he has turned away from it, and round what can't be seen.
- **Without the lamp** the list is empty: "Nothing in sight."
- **What B does to rupees and pots:** after each one, `\` goes on only to another that is in the light just then. Else it says "No more rupees in sight."

**What a sighted player sees** (pictures and code, 2027-01-01):

- **No lamp and no torch lit:** nothing, walls included. In room `0x99` every pixel under the status display was pure black, but for two enemies that glow. Link can't be seen either. What is left is trying which way he can go, and in a dungeon the map (X), which shows the room he is in and roughly where in it.
- **With the lamp:** one patch of light, an eighth of the screen, which turns with Link. The rest is black. Measured in room `0x99` from the game's light layer, and compared with pictures (2027-01-01):
  - **Shape:** called a cone, but more like a pear or a light bulb lying on its side: 6 squares long, from 1 square behind Link to 4 1/2 ahead of him. It is 2 squares wide behind him, 4 where he stands and 6 from 2 squares ahead on. The far end is flat in the middle, with the corners cut off. Hard edges.
  - **Two shades:** a bright middle, and a dimmer border about a square wide. Things in the border can still be made out.
  - **Turning:** four ways only. It jumps to the new side within 2 frames, with no sweep between. A tap of 2 frames moves Link 3 pixels. In a doorway he can't turn sideways (F5 starts in one).
  - **Walls don't stop it:** it lies over them and over what is behind them.
- **With torches lit:** the whole room, brighter with each of up to three (`kLitTorchesColorPlus`). The lamp and the fire rod light them, and they burn out.
- **Torches to light** can't be seen without light either: checked at every one in the rooms with nothing burning, not a pixel of the room is drawn. A bump into them says "Obstacle" there. The lamp shows them as its cone passes over them, a white stand with no flame. 12 of the 26 dark rooms have some, 32 in all, and 14 have none. They stand mostly in corners, along walls or in pairs, about 10 squares from the nearest door as a middle value, at most 19 (measured and pictured with `tools/artwork/`, 2027-01-01).
- **The game warns of it:** message `0x22` says that one can't see in the dark without a light, and message `0x51`, for the lamp, says what it is good for.
- **What glows** keeps its colours in the dark: `NavScan_Shines`.

**How often it comes up:** 26 of the 265 rooms are dark, Link's house among them only at the very start. In the 13 chapters Link spends about 540 seconds in dark rooms by the lamp, 320 with torches lit, and none without any light.

**What the mod already has for it:** `NavScan_CanSee` tells whether a place is on screen and lit, and `Artwork_TooDark` whether there is no light at all. The save states F5 (with the lamp) and F10 (without) are the same room.

**Torch messages** (the owner's idea, the same day; their words in `PLAN.md`): "1 torch lit", "2 torches lit", "all torches lit", probably with a direction, "top left torch lit", so that the player knows to look at the pathfinder again. What it has to fit, from the code:

- **Torches go out again,** by the code after about 13 seconds each (`Dungeon_LightTorch`, `src/misc.c`: 192 steps of 4 frames; in room `0x00` 128, about 9 seconds). So a torch going out may need a message too.
- **Five is the most a room has** (Agahnim's Tower, room `0xC0`). By the game's own table (`kTorchDataInit`) 28 rooms have torches to light: 2 have one, 7 have two, 7 have three, 11 have four, 1 has five. The game could time 16.
- **The game has a sound for lighting one** (2:2A, 0.11 seconds), and none for one going out. But it plays the same sound at every use of the lamp, whether a torch is lit or not (`AncillaAdd_LampFlame`, `src/ancilla.c`), and for the fire rod, Bombos and some enemies' fire. So by itself it doesn't tell that a torch has been lit.
- **Only the lamp and the fire rod light torches** (`Dungeon_LightTorch` has no other callers). The rod does it from across the room: seven squares in 0.4 seconds, for 16 magic against the lamp's 4, of 128. It has a launch sound of its own (2:0E), then 2:2A where the shot lands, on a torch or a wall alike. Lighting a torch that burns does nothing, and doesn't make it burn longer.
- **Aiming the rod by the list:** tried in steps of 2 pixels at Torch 1 from the south and Torch 3 from the west, below the F5 room (2027-01-01). Every shot lit the torch where the list gave one direction only ("Torch 1, 7 north"). Where it gave two, most missed.
- **When a player can see how many torches there are** (pictures and code, 2027-01-01): with the lamp alone, only by finding them one by one. With one torch lit the whole screen shows, dimly, and the torches that aren't lit are easy to notice in it, pale stands on a dark floor. But only on the screen: standing at a torch, all of the room's are on it in 2 of the 11 dark rooms, in 2 more from some of the torches, and in 7 never (Ganon's room not counted). So a message such as "2 of 3" would often tell more than can be seen. In rooms that aren't dark they can be seen from the start, as they come on the screen.
- **A torch going out is silent,** checked in the game's sound output with the music off.
- **One lit torch already shows everything on the screen,** dimly, not the cone alone; the third makes it fully bright, and more change nothing.
- **"All torches lit" and "the room is fully bright" are the same in only 4 of the 12 rooms,** those with 3 torches. Five rooms have 1 or 2, and never get fully bright. Three have 4 or 5, and are bright before all are lit.
- **Words for the places** (agreed with the owner, 2027-01-01): nine, "top left", "top center", "top right", "left", "center", "right", "bottom left", "bottom center", "bottom right". By thirds of the stretch of floor the torch stands on, as far as the walls and doors round it; where two there would share a word, by how those torches stand to each other (rooms `0x74`, `0xC0`, `0xC7`, `0xCA`). Tried on all 28 rooms: no two torches in one stretch of floor share a word, and all nine come up. In `0x0B` and `0x21` a word comes twice, in parts of the room that are apart. Two rooms have a single torch, which needs no place. Thirds of the whole room make names shared in 15 rooms, and thirds of the screen-sized quarter give wrong ones: the torch in the southwest corner below the F5 room would be "bottom right". (`tmp/navigation/b/where.py`, local.)
- **15 rooms that aren't dark have such torches too,** some of them puzzles where lighting them opens the way.
- **To read it from:** `dung_num_lit_torches` counts them only in dark rooms; each torch's own bit is `0x8000` in `dung_object_tilemap_pos`, and its time left is in `dung_torch_timers`.

### The light in sound

**Built 2027-01-02 as a trial** (`src/access/light.c`; the sounds by `tools/make_sounds.py`). The owner wasn't sure of exploring dark rooms by the list and its speech. Of five other ways offered, they chose the one they had had in mind: the lamp's light makes sound. They chose set 1, "like the real thing", by ear, of four (local, `tmp/sounds/light/`). Not yet tried by them in play.

- **Eleven sounds:** open floor going on into the dark, a wall, and a pit, for what is straight ahead; torch, door, stairs up, stairs down, chest, pot, something to pick up, and switch. These are all the kinds of things in the 21 rooms that start dark, but for the hammer pegs of one. Enemies wait for combat.
- **Turning is a question:** once he has faced a new way for 6 frames, first what is ahead, then everything lit in front of him, even if it has just sounded.
- **Walking:** only what comes into the light, and what is ahead when it changes. Nothing sounds for as long as it is lit: that was too much in full rooms when everything in view sounded (`NAVIGATION_SOUNDS.md`, "Removed").
- **Of one kind** at most three pings, the nearest, from left to right; one kind after another, the nearest first, at most four. Pots and pickups, which stand in rows, give one flurry in three quarters of a second.
- **Where it is:** left and right by its side, up to 5 semitones higher to the north and lower to the south, and up to 6 dB quieter farther off.
- **With a torch lit** the same goes on, as far as the lamp would reach (`InReach`), so that lighting one doesn't make him hear less. What the torch shows is still spoken.
- **It waits** until a torch has been heard, and then tells anew what is before him.
- **`LightVolume`**, 50 as made, 0 = off. **`FindSpeech = torch`** is now the default: what the lamp shows isn't spoken, as it has its sound.
- **How much it is:** nothing is in the light 51% of the time in the replays, one or two things 40%, four or more 4%, at most 12 and never more than 4 kinds. That makes 1,411 sounds in 674 seconds of players who hurry, half of them for the way ahead, and at most 10 in one second.
- **Tried by the owner (2027-01-02): "I like this idea."** But the wall sounded very close to the pot. It was at 820 Hz and the pot is at 740, and north and south move each by up to 5 semitones, so that the two could be at the same pitch. The owner first took the wall an octave lower, then wanted the first wall back and another pot instead. **The pot is now "ringing clay",** number 3 of eight (`tmp/sounds/light pots/`, `tmp/sounds/light_pots.py`, local), which rings on with a slight waver; the wall and the door are those of the set. Also tried for both (local, in `tmp/sounds/`): six others each (`light walls and doors`), seven low thuds and doors (`light walls and doors, lower`), and the first ones in five steps down (`light walls and doors, the first ones lower`).
- **To judge by ear:** the door, the pot, the wall, the pit and the open floor stand out least from the dungeon's music.

### Torch sounds

**Built 2027-01-01** (`src/access/torches.c`, made by `tools/make_sounds.py`), every part chosen by the owner by ear. Not yet tried by them in play.

- **A torch is lit:** a match strike, and over its flare as many cracks of wood as the torch's number, each higher than the last. Four come as two pairs, five as three and two.
- **A torch goes out:** it is blown out, then the same cracks going down, quieter.
- **All torches in the room burn:** a big flare, half a second after the last one's sound begins.
- **The last one goes out in a dark room:** a long blow-out, at the same distance. Not in rooms that aren't dark.
- **The number** is the torch's own in the list ("Torch 3"), whatever the order they are lit in. A torch alone in its room has one crack.
- **In every room with torches to light,** dark or not (question 10, my choice for now): the puzzles need them too. Nothing sounds for torches that burn already as Link comes in, for a save state, or on leaving.
- **The mod looks at the torches themselves,** so the lamp and the fire rod are the same to it, and a miss has no sound. The game's own sound plays as well.
- **`TorchVolume`** in `zelda3.ini`, 50 as made, 0 = off. They play in the middle, not from the torch's side.
- **Found by testing every room:** in the torch puzzles the doors open in the same frame as the fourth torch is lit, and the game is then in another submodule. The first version took that for leaving the room, and was silent.

**What was tried on the way** (local, in `tmp/sounds/`, each folder with the script that made it beside it): notes and chords in two octaves (`torch`, `torch octave 5`, `torch short`; the owner wasn't sure of the musical way), families that tell the torches apart by material, size, rhythm and so on (`torch patterns`), 30 alerts (`torch alerts`; number 20 was chosen), and the parts put together, with 20 pairs for the room (`torch room`; lit 1, out 2 and pair 2 were chosen).

### Torch messages

**Built 2027-01-01** (`src/access/torches.c`), as agreed with the owner. Not yet tried by them in play.

- **Lit:** the place, "Top left torch lit." The last one in the room: "All torches lit.", instead of its place. A torch alone in its room: "Torch lit."
- **Going out:** only the last one, and only in a dark room: "All torches out.", or "Torch out." where there is only one. That is when the pathfinder's list shrinks. The others have their sounds.
- **When:** half a second after the torch's sound begins, so that the cracks can be counted, and after the room's own sound for the last one, a second in all. They queue, and the beacon leaves them a second and a half. "All torches lit." is dropped if one goes out before it is said.
- **The nine places** are worked out once for each visit (`Place`), as above under "Words for the places".
- **No count** ("2 of 3"): it would often tell more than can be seen.
- **`TorchSpeech = 0`** in `zelda3.ini` leaves only the sounds.

**To settle with the owner, one at a time:**

1. **By the lamp:** settled 2027-01-02, all that has been seen. Open: whether the numbers may stay as they are, since "Door 3" heard first tells that there are others.
2. **The safety net:** what stays in the list although it hasn't been lit, so that nobody gets stuck: the door he came in by, all doors, or nothing?
3. **Without any light:** the same net alone, and what he has bumped into?
4. **Torches that aren't lit:** they are what a player looks for in a dark room, but can be seen only by the lamp.
5. **The beacon:** it leads round pits and walls that nobody can see. Should it do so in the dark too?
6. **Leaving and coming back:** settled 2027-01-02, what was seen is kept.
7. **"All torches lit":** settled 2027-01-01, when all are burning.
8. **Directions:** settled, by the stretch of floor the torch stands on ("Words for the places").
9. **Going out:** settled, only for the last, in dark rooms.
10. **Torches in rooms that aren't dark:** the same sounds and messages for being lit; of going out only the sounds (my choice for now, told to the owner).

## Questions for the owner, one at a time

1. **How far does the list reach?** Settled: everything (2026-12-31).
2. **Is L2 + X right** for the beacon on a controller?
3. **The sounds already built:** removed on 2026-12-31, at the owner's wish.
4. **Numbers, and what else belongs in the list:** settled and built 2026-12-31 ("Numbers"). Bushes and rocks stay in "All" (the owner, after trying it).
5. **Alerts:** should one sound again at a bush or rock Link has already looked under? And at rocks that look like any other rock?

## Order of work

1. Done 2026-12-31: the directions without commas and the bump sound are good (the owner). Saying what Link bumps into is built, and the owner is happy with it, the beacon and P after a stress test (2026-12-31). Things in rooms have their names since 2027-01-01 (`ARTWORK_NAMES.md`). **Next:** the same outdoors, under the rule for image work. Then the log is read, and what doesn't feel right is changed.
2. The questions above, one at a time.
3. The alerts, then their descriptions.
4. Text directions: built 2026-12-31, and since then the only kind.
