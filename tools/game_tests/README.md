# Game tests: scripts, tools and test settings

Scripts that start the game, press keys and check what the mod said, plus tools that make test saves and diagnostic builds. **Before running any of them, read `docs/TESTING.md`, "Scripted game tests"**: it gives the procedure (brief the owner, back up the save, and so on) and how to read the results. The results of past runs are in `docs/TESTING.md`, "Test status".

Run PowerShell scripts from the repo root, with the execution policy bypassed (Windows blocks scripts by default):

```
powershell -ExecutionPolicy Bypass -File tools\game_tests\menus_check.ps1 -OutDir <folder> -TestSave <file> -Backup <file>
```

Each script finds the repo from its own location. Output folders, backups and test saves belong outside the repo or under `tmp\`, which git ignores; never commit them (`docs/LEGAL.md`). Python tools run with `python -I`.

## Checks (pass or fail)

These use `GameTest.psm1` and stop at the first step that doesn't match. Each writes `<OutDir>\results.txt` and ends with "passed N, failed N", the write guard's count, and whether the save matches the backup.

- **`menus_check.ps1`**: file select "n of 5"; the copy list skipping an empty slot ("2 of 3"); the empty item menu ("No items."); row and column in the item menu (chapter 3); "Do, A button" from the describe key; the Select menu's "1 of 2" and the describe key there. Needs `-TestSave` from `make_copy_test_save.py`: slots 1 and 3 in use, slot 1 owning no items.
- **`game_over_check.ps1`**: game over's "n of 3", wrapping, and the describe key. Replays chapter 1 to the castle, stops the replay and lets the soldiers win. Takes about 3 minutes.
- **`spawn_select_check.ps1`**: spawn select's "n of m" and the describe key there. Loads chapter 3, saves with "Save and Quit", then loads that player.
- **`item_switch_lr_check.ps1`**: with ItemSwitchLR, the button named before each item, row and column, "Not assigned", and moving the Y item.
- **`narrator_switch_check.ps1`**: the Narrator watch, without real Narrator. With `SpeechBackend = narrator`, it starts and stops a stand-in process named `Narrator.exe` (a copy of `cmd.exe`, under `tmp\fake-narrator\`) and checks that the mod moves to Narrator and back. Run it with real Narrator off.
- **`pickups_replay_check.ps1`**: replays chapters (`-Chapters 2,3`) in fast-forward with a diagnostic build made with `diag_extra_counters.py` and `diag_extra_receive.py` (`-Exe`), one game each, then runs `pickups_analyze.py` on the log. Every spoken pickup must match its sprite leaving its slot that frame, the item being received, or a counter gain near it; no pickup sprite may leave with an unexplained gain and nothing spoken, and no +5 rupee gain may come without a sprite or a "Blue rupee" (a silent rupee floor). The header gives the build steps.
- **`status_check.ps1`**: the HUD keys (H, R, I, B). Loads each chapter (`-Chapters`, default 1 to 13) and checks the form of each key's line in play, and that D says only where Link is; on the first chapter outdoors, H also over the item menu, on the world map ("Status not shown.") and after closing it; "Status not shown." on the title and in the credits (chapter 13). `-Shots` saves a picture after each chapter's keys, to check the values against the display by eye.
- **`countdown_check.ps1`**: the spoken countdowns. Replays chapter 7 (the digging game) and chapter 12 (the super bomb) in fast-forward with the normal build and checks that the numbers were said in order. About a minute.
- **`floor_label_check.ps1`**: the dungeon floor labels, "1F", "B1". Replays a chapter (`-Chapter`, default 1), slows to normal speed for one label and saves a picture of it, then lists every label spoken. About 2 minutes.
- **`flute_map_check.ps1`**: the flute map. Loads a chapter that ends in the Dark World with the flute, uses the Magic Mirror to reach the Light World, plays the flute, checks "You" for that chapter, all eight numbers both ways, D and a HUD key, flies to number 4 and opens the map again there ("You: house south of the castle."). Saves a picture at each number. About two minutes.
- **`flute_map_places_check.ps1`**: the flute map in each of its 42 places. Needs `-States`, the `saves` folder made by `windowless.ps1 -Program flute_map_places -Mode saves`; it copies each save state in turn to slot 3 (F4) and removes it afterwards. Plays the flute in each place and checks the opening line and D. Saves a picture of Link standing there and one of the map. About 8 minutes; `-Only 101,118` runs some of them.
- **`shop_check.ps1`**: shops. Replays chapters 2, 6 and 12 to the potion shop, the Kakariko shop, a Dark World shop and the bomb shop (`-Runs potion,kakariko,dark,bombs`), checks the list in each, then takes control: each item along the row, the bag of powder, stepping away and back, buying the bombs, and the list again on a second visit. Saves a picture of each shop. About two minutes.
- **`archery_check.ps1`**: the Dark World archery game. Needs `-States`, the `saves` folder made by `windowless.ps1 -Program archery_room -Mode saves`; it copies the two save states to slots 1 and 2 (F2 and F3) and removes them afterwards. Four runs (`-Runs visit,aimed,misses,quick`): walks in, pays, shoots every way and out through the door, with B along the way; five planned hits in a row against the rupees paid; a planned shot at a hand and one at the curtain; and five shots as fast as possible. Saves pictures of the shots left and the amounts. About two minutes.
- **`digging_check.ps1`**: the Dark World digging game. Needs `-States`, the `saves` folder made by `windowless.ps1 -Program digging_field -Mode saves`; it copies the save states to slots 3 to 5 (F4 to F6) and removes them afterwards. Two runs (`-Runs visit,chance`), about a minute each: a whole game, which talks, pays, digs at the gate, digs one hole twice, then walks to the side said for each treasure until the time is up, and checks the rupees; and what chance decides, a piece of heart and a treasure turned back, dug again and again from a save state until they come.
- **`ending_check.ps1`**: the ending, at normal speed. Needs `-States`, the `saves` folder made by `windowless.ps1 -Program ending_text -Mode saves`; it copies the save states to slots 3 to 5 (F4 to F6) and removes them afterwards. The first two captions, the last one and the first names, then "Quest History" to "The End", with D, H and Home. Saves a picture at each stage. About two and a half minutes.
- **`dungeon_map_check.ps1`**: the dungeon map. Loads chapter 1, in the Sanctuary, and checks the opening line, M, D, the arrows, "Not shown." and the second press past it, the floor keys and the bumpers' keys, H there, closing it, the map keys saying nothing off the map, and that the arrows walk Link again. Saves a picture of each floor. About a minute.
- **`item_menu_sweep.ps1`**: walks the item menu of each chapter given (`-Chapters 3,10,12`), checking row and column on every item, bottle changes without them, and "Do, A button". `-Shots` saves a picture at each step.

## Older scripts (record what was said; no pass or fail)

Each has its own copy of the key and window code instead of `GameTest.psm1`. Read the header before use.

- **`item_menu_replay2.ps1`**: replays a chapter, stops it (L) when a pattern appears in the speech log, opens the item menu and presses D. `-SlowAt` turns fast-forward off at an earlier pattern so the stop lands on time. `-Exe` runs a diagnostic build instead.
- **`replay_receive_shot.ps1`**: replays a chapter with a diagnostic build and takes a burst of pictures when Link receives a given item.
- **`replay_all_diag.ps1`**: replays chapters with a diagnostic build, one game each, and records where each starts and ends in the log (`chapters.txt`, for `diag_analyze.py`).
- **`item_menu_test_save.ps1`**: reads the bow with no arrows and four bottles from a test save made by `make_items_test_save.py`.
- **`item_menu_switchlr_bottle.ps1`**: ItemSwitchLR in the bottle box (chapter 12).
- **`item_menu_switchlr_up.ps1`**: the ItemSwitchLR Up patch, with a test save from `make_switchlr_test_save.py`; closes a game that stops responding.
- **`keylog_ctrl_check.ps1`** and **`ctrl_replay_check.ps1`**: whether Ctrl combinations sent by a script reach the game and start replays (2026-12-10). `ctrl_replay_check.ps1` writes `zelda3.ctrlreplay.ini` in the repo root, which git ignores.

## Test saves

Each makes a test save from an existing `saves\sram.dat`, leaving the original alone. Keep the output under `tmp\`.

- **`make_copy_test_save.py`**: slot 2 emptied, as the game's erase does.
- **`make_items_test_save.py`**: slot 1 with the bow at level 2 and no arrows, and bottles 3, 5, 7 and 1.
- **`make_switchlr_test_save.py`**: slot 1 owning only the blue boomerang.

## Diagnostic builds and log analysis

A diagnostic build is a copy of the game's sources, outside the repo, with extra notes in the speech log. The notes only read game memory, and none of this code goes into `src/`.

- **`make_diag_build.py`**: makes the copy and adds notes for each message id, each change of bottles and equipment, and when a replay runs and ends. Its header gives the build commands.
- **`diag_extra_receive.py`** and **`diag_extra_heart.py`**: add notes for room changes and item receipts, or for heart containers appearing, to an existing copy.
- **`diag_extra_counters.py`**: adds notes for each rise in the rupee, key, bomb, arrow, heart, magic and heart-capacity counters (`# diag gain rupees +1`), and for each pickup-type sprite leaving its slot (`# diag gone 0xD9`), for the pickups check.
- **`pickups_analyze.py`**: pairs spoken pickups with those notes and with `diag_extra_receive.py`'s item-received notes, and looks for pickups taken with nothing spoken, including rupee-floor rupees. A missing "Heart" can't be caught: its refill never shows as a gain.
- **`diag_analyze.py`**: reports, per chapter, the message ids and equipment changes from those notes.
- **`match_ids.py`**: maps spoken lines in the speech log to message ids and pages. It prints ids, never message text.

## Source checks

- **`decode_hud.py`**: prints the item menu's text tables from `src/hud.c` as letters (item names only).
- **`receipt_names.py`**: for each picture-only piece of gear, which name words its receipt message uses. It prints only words from its own list.
- **`itemswitch_up.c`**: a stand-alone copy of the item-cursor code from `src/hud.c`, which shows when Up from an unassigned button never ends. Build it with any C compiler. No game code is linked.
- **`shops_harness.c`**: links the mod's own `src/access/shops.c` with stand-ins for game memory and speech, and walks Link through all seven shops, including those no replay reaches. Its header has the build command. 49 checks.
- **`archery_harness.c`**: the same for `src/access/archery.c`, the Dark World archery game: every amount, every miss and the shots left. 33 checks.
- **`windowless.ps1`** and **`windowless.h`**: build and run a program (`-Program`) that runs the game's own code, linked from the last Release build, with no window, sound or speech. It copies what it needs to `-OutDir` and leaves the repo's saves alone. The eight programs follow.
- **`controller_states.c`**: the mod's controller buttons. `-Mode saves` makes four save states for trying a controller by ear: copy them to `saves\` and load them with F1 (the door of Link's house), F2 (the village, flute on the Y button), F3 (the Eastern Palace, with its map) and F4 (the Desert Palace, without its map). `-Mode check` presses every one of the mod's buttons in them through the port's own controller code, and checks what is said and that nothing reaches the game. `-Mode pads` lists the controllers the game would find; `-Mode survey` lists places in the chapter replays.
- **`digging_field.c`**: the digging game's field. `-Mode field` digs from every place in it, all four ways, and checks what the mod said against what came out and where it came to rest. `-Mode saves` makes the save states for `digging_check.ps1`.
- **`dungeon_map_floors.c`**: the dungeon map. `-Mode check` compares every floor of every map with what the game draws and tries the cursor and floor keys on it, also with only some rooms explored, and puts Link in every room; `say`, `rooms`, `marks` and `game` print what is said; `link` follows Link through the 13 chapter replays.
- **`ending_text.c`**: the ending. `-Mode check` reads every caption and credits line off the game's own tilemap and checks that the mod said the same, once each and on time, and checks the describe key every 20 frames. `-Mode saves` makes the save states for `ending_check.ps1`. `-Mode say` prints each line with its time.
- **`flute_map_places.c`**: where Link is on the flute map. `-Mode check` opens the map with Link at every Light World door and after flying to each number, and checks the opening line, a move and the describe key; also the lines with `Verbosity` 2 and `CancelBirdTravel`. `-Mode places` stands Link at one spot in each of the 42 places and plays the flute with Y; `-Mode saves` makes the same spots into save states for `flute_map_places_check.ps1`. `-Mode list` prints the words for every square.
- **`listening_states.c`**: `-Mode saves` makes nine save states for trying by ear the shops, the countdowns, the archery and digging games and the floor labels: copy them to `saves\` and load them with F1 to F9 (the program's header lists the places). They use the same slots as the states from `controller_states.c`. `-Mode check` plays each as the player will and checks the mod's lines, the prices paid, and that nothing disturbs Link in a minute of standing still. `-Mode falls0`, `falls1` and `falls2` search the chapter replays for falls and stairs that give a floor label.
- **`nav_states.c`**: `-Mode saves` makes the save states F1 to F5 for trying the pathfinder and the bump by ear: Link's house, outside it, the village, a dungeon room and a dark room. `-Mode nolamp` makes F10 from the F5 in `saves\`: the same dark room without the lamp.
- **`bumps.c`**: the sound of walking into something solid. `-Mode chapter1` to `chapter13` replay a chapter and check that something is there at every bump, and that none is missing at a wall; `wall` tries it in Link's house: pushing on, tapping, sliding along, and after the arrival sound; `touch` checks what is said of it and when; `house` walks into each piece of furniture there, in the light and in the dark; `dark` compares the dark room with the lamp (F5) and without it (F10); `names1` to `names13` replay a chapter, count the names said indoors and list what is still an "Obstacle". It needs the save states in `-OutDir\saves`.
- **`pathfinder.c`**: the pathfinder. `-Mode chapter1` to `chapter13` replay a chapter, check that the mod changes no game memory and compare the route finder with where Link really walked; `numbers1` to `numbers13` check that each thing keeps its number (with "fresh" after it, also as if the game were started anew at every place), `place1` to `place13` check the list against what is on screen, who comes and where he leaves; `follow1` to `follow13` set him down in 24 places of a chapter and walk him at once to where the beacon leads, and `read1` to `read13` by its words alone, with a reaction time (45 frames, or the number after the mode when the program is run directly); `trace3 5 2` shows one such walk step by step; `keys` presses the keys and buttons through the port's own code; `say` prints the lists at the places of `nav_states.c`, whose save states it needs in `-OutDir\saves`, `apart2 13` lifts eight pots that stand apart, by the beacon key alone, `tour` lifts the three pots of Link's house and opens the chest, pressing keys at once as the owner does, walks through the steps the owner is given to try, and writes a beacon log, and `time` says how long the search takes. Seconds each; run chapters at once in separate folders.
- **`text_states.c`**: `-Mode saves` makes ten save states for trying by ear what was left of the text milestone: copy them to `saves\` and load them with F1 to F10. They are rows of pickups, a rupee floor, the wish pond, a Pikit holding the Red Shield, an enemy that hits Link about every 7 seconds until game over, the item menu with every item, the messages after Agahnim (with the Moon Pearl, and the last page without it) and in the Triforce room, and file select with slot 2 empty. It needs a test save from `make_copy_test_save.py` in `-OutDir\saves\players.dat` first. They use the same slots as the states from `controller_states.c` and `listening_states.c`. Back up `saves\sram.dat` first: after the Triforce room the ending saves the game by itself, with the state's player. `-Mode check` plays each as the player will and checks the mod's lines and the number of pages.
- **`archery_room.c`**: the archery game's room. `-Mode sweep` shoots from every free spot all four ways and counts what each arrow hit next to what the mod said. `-Mode saves` makes the two save states for `archery_check.ps1` and works out when to shoot for five hits in a row, for a hand and for the curtain.

## Test settings (`configs\`)

Each file includes the repo's `zelda3.ini` and changes only what its first line says. Start the game with one using `build\Release\zelda3.exe --config tools\game_tests\configs\<file>`.

- **Loading and replaying chapters:** `zelda3.items.ini` (LoadRef on plain keys), `zelda3.itemsreplay.ini` (ReplayRef on Ctrl keys), `zelda3.itemsreplay2.ini` (ReplayRef on plain keys, for scripts), `zelda3.replay.ini` (Ctrl+1 only).
- **Item menu:** `zelda3.items2.ini` (ItemSwitchLR and Verbosity 2), `zelda3.items3.ini` (Verbosity 2 with Ctrl replay keys).
- **Speech:** `zelda3.sapi.ini`, `zelda3.onecore.ini`, `zelda3.narrator.ini`, `zelda3.speech.ini` (no braille), `zelda3.clipboard.ini`, `zelda3.none.ini`.
- **Keys:** `zelda3.keys.ini` and `zelda3.keylog.ini` (the key log).
- **Without the mod:** `zelda3.nomod.ini`, `zelda3.replay-nomod.ini`.
