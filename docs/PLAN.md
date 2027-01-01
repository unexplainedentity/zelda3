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

Added 2026-12-30, in the owner's words. The design made from it is in `PATHFINDING.md`.

> New navigation plan:
>
> I have decided to overhaul the way we handle navigation, since the area density was a lot more prevalent than I realised.
>
> The main pillar will be a pathfinding/beacon system, later on with an option to switch the beacon to real-time text guidance that adjusts with the player's movement. If the player strays off course, the pathfinder will update itself on the fly to account for the new location and the nearest possible path.
>
> The pathfinder will be a list of objects the player can choose from, with different category filters to cycle through to look for certain types of objects. Categories will be things like "all," "exits," "chests," "NPC's", "pots," "pickups" etc (pickups being things like hearts on ground, rupees, bombs, magic etc.
>
> The beacon can use the speed/pitch/directional code from earlier, along with it's volume adjustments which I will eventually give to any other sounds the mod uses. I want the beacon to sound a bit like a short bongo type sound and medium to high pitch. Something clear and distinctive. Make a few so I can choose which one I want.
>
> While we're at it, make a few beep/bell alarm tones, think of a popup notification style sound. I will most likely use these for hidden secret alarms in the overworld with an eventual message containing a short descriptor hint for what it might be, based on descriptors a sighted person would notice if they saw it. I.E, a crack in a wall for bombs, terrain hints that suggest a secret grotto, etc. As a side note, what happens to those visually once they've been solved/explored?
>
> I am still thinking of an approach for things like the combat milestone, but it will most likely be based on a beacon approach for nearby enemy threats.
>
> I am still thinking about unexplored exits/areas and how those will be handled, we can most likely revisit this on the world map
>
> When opening the pathfinder list, it should always focus on the closest thing to you, regardless of category.
>
> Category shortcuts:
>
> [ and ] for previous and next item, shift [ and ] for previous and next category. on controller, L2+d-pad up and down to cycle through objects in that category, l2+d-pad left/right for the category changes.
>
> Once done with the world map, I may also need to see if we need to change the dungeon map system under this new system to reflect any changes, since I did build that with the item sounds in mind initially

Changed 2026-12-31, after the owner tried the beacon in words, in their words:

> lets get rid of the sound beacon entirely for now, I think I'm just going to have it show everything in on each screen and see how that goes.

Asked what "everything" covers, the owner chose the whole area or room, including what Link hasn't seen yet.

Added 2026-12-31, ideas "in no particular order", in the owner's words. None is built yet.

> Lets change "no way found" to "not accessible". This is simply a personal preference thing. Otherwise, this should still tie nicely, especially for puzzle solving in dungeons.
>
> Lets change the directional string for multiple directions. I.E, instead of "west 4, then north", we remove the comma between the number and the word "then". Again, personal preference that I can change if I decide I hate it.
>
> Come up with a few more sounds that are maybe a little sharper and more distinct for objective arrival so I can see if something else fits better.
>
> Pathfinding felt maybe slightly twitchy? Tell me your findings from your logs, hard to say if it's me still getting used to it.
>
> Instead of "a little" when denoting the last stretch, lets use the word "slightly" instead. It's one word so quicker to say.
>
> Lets have "person" extend to whatever the race is you're talking to, or short descriptors that make that particular NPC stand out. For example, "white haired person". Or something that may be really prominent a sighted player would notice immediately, if the game sprites offer that much transparency. I don't know if this already happens. This would probably need it's own session and tie in with the work for the room exit descriptors I mention below. We would need to investigate sprite conflict, if it would lead to cases of confusion. I.E, the NPC category item calls it a faerie but isn't one. Would this hold true for a sighted person too though come to think of it?
>
> I want to create an index numbering system that puts a number after something when there are multiple in the same category. This would always be the number for that particular thing, so you could keep track if you were exploring and interacting with multiple instances of that same thing in an area. For things like doors and exits, I want to create something more meaningful based around short descriptors so that a player would know a little more about their surroundings. I would potentially make one for both an area/room that hasn't been explored yet, then one for when a player has walked through that exit so if they need to backtrack, they at least have a reference to go by. This could be an entire session on research, especially comparing it to an experience close to what a sighted player may get.
>
> While we're doing this descriptive work, lets review the descriptions for the flute map we covered in the text milestone since we now have the describe me skill. I wouldn't change the format of how those are done, just simply see if any of those are clearer now we have the describeme skill. I would always use the describeme skill for any of the descriptive work I've mentioned today, as well as comparing it against game code at every turn so we can get this as accurate as possible.

Added 2026-12-31, the owner's answers and more ideas, in their words:

> 26 things in the village is fine, especially once we work out how to make them more meaningful later.
>
> "Then North" should be fine as it is now.
>
> Repeat rate for the beacons are fine, I may make that a user adjustable setting later in mod config.
>
> I'll check the controller for the beacons later, I don't see why it shouldn't be though so lets keep it for now.
>
> Lets just label the multiple pots things like "pot 1", "pot 2", etc. If there are 10 in a room, then going from "pot 1" to "pot 10" is fine, since the beacons sort closest to farthest anyway. How would you propose sorting the indexes anyway? Would it mean that you'd end up with pots 1, 5 and 9 in one group?
>
> Whatever breakables, throwables etc the player can interact with and is visible should be fine for that list. Things like Warp Tiles are also fine for that list. I may investigate adding an alarm for those later if one is on screen so the player knows to not accidentally stand on it, if that's how those work? I may look into adding configuration options for the player if they want to have certain things drawn to their attention when entering a room. Ideally this would look like this:
>
> Player enters a room, they now know it to be Link's house. When I look at adding names for rooms on arrival later, it would sound like "Link's house, 1 chest". Or: "1 chest, 3 pots, 6 Rupees". It could get long, this is why the player gets to decide what they do and don't want here. Another alternative setting could be listing a total number of interactables of interest in a room. For example, "16 interactables of interest" would be based on all the settings they've selected as interested in for the auto announcement.

Added 2026-12-31, after the 12:57 try, in the owner's words. What was found on the questions is in `NAVIGATION_SOUNDS.md`, "What stops Link" and "Footsteps".

> Are things like tall grass visible to sighted players immediately, or do they see it as they're walking over terrain? I may need to add different types of footstep sounds for each.
>
> We will need to look into things like pushable blocks vs normal ones, at which point we should probably spin that own to it's own session about puzzle elements to see what we need to sort out.
>
> Check back through my notes over today or yesterday to see if I mentioned adding wall bump sounds since we reimplemented the pathfinder. Most other things probably don't need one yet since we have the beacon arrival sound. One bump sound for everything is probably fine too, since I plan to tell the player what it is they're actually bumping into anyway. If I add footstep sounds, does Link actually stop moving when he hits something solid?

Added 2026-12-31, the owner's idea for a screen viewer and for hidden things, in their words. Not built yet. What each hidden spot outdoors looks like, and the questions this leaves: `PATHFINDING.md`, "Alerts for hidden things".

> Proposal for a terrain tile that looks slightly suspicious and holds a secret:
>
> I am going to add a screen viewer/virtual field map that will act as a virtual overlay for the mod that the user can bring up. They arrow round the screen and hear sounds and descriptors for the types of terrain they're on. For example, arrowing around would read things like grass, dirt, rock etc. On the tiles that look suspicious, there will be a short sound that will play in addition, with no explanation as to what that sound means. The one thing I need to clarify when we get to it though, do they look different based on what the player might need to do? Would the player get a clue as to what they need to do based on what it looks like? If so, then I will most likely add different types of sounds for each. In addition to this, I will make the mod very occasionally say something vague, along with it's own alert sound that will occasionally jump out at the player.
>
> Rules:
>
> It will be something like a 1/64 chance that it will say something. It would be a phrase drawn at random from a short list that would say something like... "hmm?" "wait..." "what?" This would only ever occur once a session, so that the player couldn't simply just go out of that screen and back into it. This would be a compromise to not make the player have to use the screen viewer on every screen, but not immediately just give away the secret either. I will have the sound always play when using the field viewer to go over those tiles though, to at least give the player a clue that something might be different about that tile and to reward anyone meticulous enough.
>
> This would not cover situations where there is no visual clue to do something what soever, as a blind and sighted player would be on equal footing then. I'll also need to see if this differs from rules like cracks in walls to bomb etc, especially in cases where it's essential for progression.

Added 2027-01-01, a standing rule for all image work, in this milestone and later ones, in the owner's words. How it is done: `CLAUDE.md`, "Anything about images".

> Do note that for anything image related, I will always have you using the methods in the describeme skill along with directly investigating the game's own code unless specifically stated otherwise to get the best thorough result.

What it covers among the ideas above: the names of what Link bumps into, the kinds of ground for footsteps and the screen viewer, spots that look suspicious, descriptions of people, exits and rooms, and the review of the flute map's descriptions.

Added 2027-01-01, after the names for bumps were made to fit dark rooms, in the owner's words. For a session of its own, after they have tested the indoor names. What was found, and the questions: `PATHFINDING.md`, "Dark rooms".

> I would like the pathfinder to reflect the darkness, but obviously still have enough information for a player to get to where they need to go.

Added the same day, for the same session:

> Next session we'll look at the pathfinder, as well as a notification system for when torches are lit vs not so the player knows to check the pathfinder. It would say something like, "1 torch lit", "2 torches lit", as the player scans around the room. "all torches lit" for when the entire room is lit up. I will probably use directions for each torch. I.E, "top left torch lit". "center torch lit", etc.

The same day, on what the list should hold by the lamp (B: only what is in the light now; A: all that it has shown), and on torch sounds:

> I would be interested to try B, with A as a toggle. A may become the way we go about it if I find B too clunky. Can you make me a few torch sounds for being lit, then a few variations of them going out too? [...] I was also thinking of having a few musical notes as a quick way to tell the player "hey, this is torch 3". Once all the torches are lit, it would play a quick version of the chord in it's entirety. I'm thinking chords round 4th octive, all major thirds. do this for a few different notes. Also make versions of this with the torch sounds layered on top

### 3) Combat.

This could take a substantial amount of work, based on what kinds of handling we will need to implement for a per-item use case. We may need to consider this ongoing.

The enemy sounds made for the old sounds of things in view are kept for this milestone (`sounds unused/enemies/`; all 87 in `tmp/sounds/chosen with silent/`, local). The owner may remove them if they decide to rethink combat once it comes to that (2027-01-02).

### 4) Audio description for cutscenes.

This will happened once the game is in a solid state of playability. There will probably not be much work to handle, since I expect cutscenes to be fairly minimal for the era.

Added 2026-12-20. Scenery belongs to this milestone too, as it is mostly there for immersion. The first example is the picture behind the dungeon map's list of floors (`SPEECH_RULES.md`, "Dungeon map"). The rule for image work applies here too (`CLAUDE.md`, "Anything about images").

### 5) Any leftovers, code we can make more efficient, etc.

### 6) Translations (potential).

Added 2026-12-19. Translating the mod into other languages is a potential milestone after the main project is done, subject to what sort of demand exists for it then.

This milestone starts with a full sweep of the mod and the game to consolidate the mod's labels: find every phrase the mod speaks and move them all into one list, which can then be translated. The sweep is part of this milestone only, so it is done only if there is demand for translations. What it would involve: `ARCHITECTURE.md`, "Notes for later milestones".
