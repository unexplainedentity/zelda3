# Speech rules

These rules decide how the mod speaks. They were proposed on 2026-12-07 and are open to change by the project owner after play-testing. When a rule changes, update this file in the same commit as the code.

Code that speaks goes through `Speech_Say()` in `src/access/speech.c`; nothing calls Prism directly.

## Guiding principle

**First and foremost, the mod gives a blind player the experience of a first-time sighted player** (the owner, 2026-12-10). Speak what the screen shows, and what a newcomer could work out from it, no more: no hints, no names the game hasn't shown the player (item names from receipt messages count as shown), and no knowledge a first-time player wouldn't have.

**Flag the exceptions.** Where that alone would make no sense to a blind player, for example a picture whose meaning a sighted player gets by watching it change, or a position that means nothing when spoken, raise it with the owner as a possible adjustment. Don't decide it alone. Examples so far:

- The big key's second picture is spoken by its meaning, "big key, big chest opened" (Item menu, below): a sighted player sees it change after the big chest.
- Crystals stay a count (Item menu, below): the menu's spots carry no names, so a first-time player learns only how many. Which dungeons are left, and where, is the world map's information.

**Names by colour, digit or state are fine** (the owner, 2026-12-10): "If a sighted player gets to know something by its colour over time but has references to the name from messages directly delivered to them in game, this should be fine for us too." So the item menu keeps "Sword 2" rather than "Master Sword", "Blue Boomerang" and "Red Boomerang" rather than "Boomerang" and "Magical Boomerang", and "Empty" for an empty bottle rather than the menu's "Bottle". The Red Shield needs nothing beyond the menu's "Red Shield" when it is received.

## Naming pictures and symbols

Agreed with the owner on 2026-12-20, after the dungeon map's skull and big chest mark. Every label used before then already fits.

1. **If a picture shows the thing itself, name what is drawn.** "Red potion", "Blue Shield", "Heart".
2. **If a picture is a sign for something else, name what it means,** but only if a first-time sighted player could work that out. The skull on the dungeon map is "Boss".
3. **To decide that, look for evidence in this order:**
   - what the game's messages say;
   - when the symbol appears, such as straight after Link gets an item;
   - what the player has already seen, such as the room it marks.

   The manual can confirm a meaning, but isn't enough by itself. Knowledge from outside the game, such as fan sites or names in the code, doesn't count.
4. **If the evidence isn't clear, say what is drawn** and show the owner the evidence. The owner decides. "Half magic" is an example.
5. **If saying the meaning could spoil something, offer what is drawn as a setting,** as `MapMarks` does ("Dungeon map", below).

## Interrupting and queueing

- **Cursor moves interrupt.** Moving through a menu, a choice or the naming grid stops whatever is being spoken and says the new item. The player is waiting for that answer.
- **A new dialogue page interrupts** the previous page. The player pressed a button to get it.
- **Self-advancing text queues, and follows the screen.** Text that advances on its own is spoken as it appears, and queues, so no line cuts another off. This is the ending ("The ending", below) and the attract story (module `0x14`), which is spoken one *part* at a time, each part when it starts printing on screen. By default a part is the text between two timed `[Wait]` pauses, about a sentence (`StorySplit = pause`, chosen by the owner). Players can choose `picture`, each picture's text as the picture fades in, or `line`, each line as it is typed (`docs/TEXT_SYSTEM.md`, "Pages"; see "Decided" below).
- **Status messages queue** behind whatever is speaking, unless the rule above applies.
- **The first item of a new screen** is spoken after the screen's name, in one utterance, for example "File select. Slot 1, empty".

## Timing

- Speak a dialogue page as soon as it starts printing. The whole page is already in memory, so the player does not wait for the typing effect. Self-advancing text is the exception: each part is spoken when it starts printing (above).
- Speak a screen when it becomes interactive, not during its fade-in.

## Wording

- Most important first: "Slot 1, <name>, 3 hearts", not "3 hearts, slot 1".
- Short. No "selected", "button" or "menu item" unless it adds information.
- Numbers as digits; the screen reader speaks them.
- Positions as "<item>, <n> of <total>" in menus and choices (decided 2026-12-10, built 2026-12-11; "Choices", below).
- Use the game's own words where the game has them (message text, item names). Where the game shows only graphics (file-select labels), use short plain labels: "Copy player", "Erase player", "Cancel", "Yes", "Quit".

## Choices

- When a choice appears, say any question text on that page, then **only the highlighted option**, not the whole list. For example, the Select menu opens with just "Continue, 1 of 2". (Decided 2026-12-08: at first all options were read at once.)
- Moving the cursor says only the newly highlighted option.
- **"n of m"** (owner, 2026-12-10; built 2026-12-11): when it is first said and on every move, each option in a menu or choice is followed by its place in the list, as screen readers do: "Continue, 1 of 2", "Save and quit, 2 of 2". This covers dialogue choices, the Select menu, game over and the file-select lists. A sighted player sees the whole list at once; this gives its size and the cursor's place. The copy and erase lists count only what the cursor stops on, the used slots and Cancel: with players in slots 1 and 3, slot 3 is "2 of 3". Those screens draw all three slot numbers, but the owner kept "2 of 3" (2026-12-11): which rows the cursor skips is a minor detail the player doesn't need, and counting them would only confuse. The describe key on a choice reads the option the cursor is on, with its place; until 2026-12-11 it read the option that was highlighted when the question appeared, and in the Select menu and spawn select it said indoors or outdoors and health instead of the menu. The item menu uses row and column instead, and the bottle box already says "bottle 2 of 4". It will become a setting in the mod menu (ARCHITECTURE.md, "Mod menu").
- The options are the lines in the choice's option rows (`TextDecode_OptionRowMask`, `src/access/text_decode.c`; see `docs/TEXT_SYSTEM.md` §7).
- **The wish pond's item picker** (message `0x8A`, the only one with the `[Item]` command; owner, 2026-12-11). The box shows one item's picture and no name; Right or Down go to the next item Link owns, Left or Up to the previous, and A, B, X or Y throws it. The mod says the highlighted item with the item menu's name and its place: "Hookshot, 3 of 12". The first is said after the question, then each move interrupts. Bottles are named alone, "Faerie in a bottle", "Empty bottle", so the place doesn't follow a second "of" (the owner kept this, 2026-12-11: the item menu's "Faerie, bottle 1 of 2" fits there because its bottles share one square; in the picker each bottle is its own stop). The describe key reads the question, then the highlighted item.

## Glyphs in dialogue

The game's special glyphs are spoken as words, never as their code names:

| Glyph (alphabet index) | Spoken |
|---|---|
| ellipsis (67) | "..." (the screen reader pauses) |
| `>` pointer (68) | not spoken; it marks the highlighted option |
| Hylian glyphs (71–73) | "ancient text", once per message (owner, 2026-12-10; built 2026-12-11: before, the decoder said it once per run of glyphs, so the three messages that use them, `0xB6`, `0xBC` and `0x10D`, each said it three times). The number of lines changes nothing: each is one page, and only the Book of Mudora changes the result (`docs/TEXT_SYSTEM.md`, "Open questions") |
| Link's face (74–75) | "Link" |
| arrows (77–80) | "up", "down", "left", "right" |
| heart pieces (82–88) | "quarter heart", "half heart", "three-quarter heart", "full heart" (one word per left/right pair; the half heart is `[2HeartL][1HeartR]`, so `[1HeartR]` after `[2HeartL]` is silent. Fixed 2026-12-10: it was read "half heart quarter heart") |
| button icons (91–94) | "A", "B", "X", "Y" |
| `<` (90) | "left" |

## Names

- Player names are read from save memory every time; never cached across screens.
- In names, the glyph shared by capital I and lowercase l is spoken as lowercase l when the letter before it is lowercase, otherwise as capital I. On the naming grid itself, the grid position decides.
- Spell out names on the naming screen (letter by letter as entered), but speak them normally elsewhere.

## Naming keyboard

Decided with the owner on 2026-12-07 (option 3: clear and concise).

How the game behaves: the name has 6 slots. A heart marks the slot the next character goes into. Typing **overwrites** that slot, then the heart moves right, wrapping from slot 6 to slot 1. The cursor-left and cursor-right keys move the heart without typing.

- **Moving on the keyboard** says the key under the cursor: "capital A", "lowercase a", "5", "dash", "space" (the 44 empty cells, which type a blank), "cursor left", "cursor right", "end". END is two cells wide, so it is heard twice when crossing it.
- **Typing** says the key, then the slot it was typed into: "capital L, slot 1." (Changed 2026-12-07 at the owner's request; at first it said the slot the heart moved to, which made the player think they were in the next slot.)
- **Typing over a different character** names what was replaced: "space over k, slot 4."
- **Cursor left / right** says the slot the heart moved to and what is in it: "Slot 4, k." or "Slot 6, blank."
- **The describe key (D)** spells the whole name, then says where the next character will go and the key under the cursor: "Name: L, i, blank, k. Next slot 5. Cursor on capital L." Blanks before the last character are said as "blank"; trailing blanks are dropped; an empty name is "blank".
- Inside a name, characters are bare ("L", "k") and symbols are words ("dash").
- The mod remembers which key was typed into each slot. This is how it tells capital I from lowercase l, which the game stores identically.

## Item menu

Added 2026-12-09, awaiting the owner's review. The menu Start opens in play (`docs/UI_SCREENS.md`, "Pause / item menu"; code in `src/access/screens_items.c`).

- **Opening** says "Items." and the item under the cursor, once the menu takes input, not while it slides down: "Items. Hookshot." With no items, just "No items." (owner, 2026-12-10; built 2026-12-11).
- **Moving** says only the new item, plus its count where it has one: "Bomb, 10", "Bow and Arrows, 25 arrows", "Bow, no arrows". Each item is followed by its row and column, as a suffix (owner, 2026-12-10; built 2026-12-11): "Bow and Arrows, 69 arrows, row 1, column 1." (The owner's example.) Changing bottles in the bottle box does not move the cursor, so it keeps its own form.
- **Names** are the menu's own words, the text it draws in the selected-item box, in title case: "Fire Rod" (drawn "FIREROD"), "Magic Powder", "Book of Mudora", "Bomb" (drawn singular). The menu shows the two boomerangs with the same text and different colours, and they behave differently (the red one flies faster and farther), so each is said with its colour: "Blue Boomerang", "Red Boomerang" (owner, 2026-12-09). The mirror is always "Magic Mirror": its level 1 draws no name, but no item gives level 1.
- **The bottle** says the contents first, then which bottle: "Life Medicine, bottle 2 of 3", "Empty, bottle 3 of 3". With one bottle: "Life Medicine in a bottle", "Empty bottle". The contents are the menu's words ("Life Medicine", "Faerie", "Good Bee"), except that its "Bottle" is said as "Empty", and its "CURE·ALL" (a raised dot) is written "Cure-All". All eight were seen on screen with the mod's words on 2026-12-10 (`docs/UI_SCREENS.md`, "Seen on screen"). On the bottle with more than one bottle, a short hint follows at `Verbosity` 1 and up, "Up and down change bottle", because there Up and Down change bottle instead of row.
- **With `ItemSwitchLR` on** (`[Features]`, off by default), the button is named first: "X button, Hookshot, row 1, column 3" (the flashing circle marks that button's item), and an empty one is "Not assigned", with no row or column. Moving an item with Y held says "Moved to row 2, column 3". This is always the Y item's new place, even with L or R also held, because the game moves the Y item then. In the bottle box, holding X, L or R says that button's item, because the selected-item box then shows it ("X button, Not assigned"), and releasing it says the Y bottle again. Up and Down there still change the Y bottle, and say it ("Magic Medicine, bottle 4 of 4"), as the ring on the bottles moves. Left or Right there with the button held change the Y item and close the box, but the screen still shows the held button's item, so that is said again ("X button, Not assigned"); the new Y item is said when the button is released, as the screen then shows it.
- **Closing** says nothing (owner, 2026-12-10): the game's closing sound is something a player learns quickly; revisit if players ask for it. The menu with no items closes on Start, Select, B, Y or any direction, and that close plays no sound (`Hud_ChooseNextMode`, `src/hud.c:539`); the owner chose "No items" when it opens and nothing when it closes (2026-12-10).
- `Verbosity` 2 adds the keys when the menu opens: Left and Right (or the directions), Start, Select once the game can be saved, and with `ItemSwitchLR` on, holding X, L, R or Y. With no items: "Start, Select, B, Y or a direction closes it."
- **The describe key** is temporary: the owner will streamline it (2026-12-10), most likely when it is revisited in the navigation milestone (2026-12-19). For now it reads the whole menu, most important first:
  1. the item, with its row and column in the 4-by-5 grid;
  2. sword, shield and mail;
  3. boots, gloves, flippers and the Moon Pearl, if any, in the order the menu draws them;
  4. pendants by name, or later crystals as a count (below);
  5. this dungeon's map, compass and big key ("big key, big chest opened" for its second picture, below), or outside dungeons, heart pieces;
  6. the ability words, introduced like the screen's box, with its heading "Do" and its A button, instead of "Abilities" (owner, 2026-12-10; built 2026-12-11): for example "Do, A button: Lift 1, Read, Talk and Pull." How this part is read after that is for the owner's streamlining.

  For example: "Items. Hookshot, row 1, column 3. Sword 2, Red Shield and Blue Mail. Pegasus Shoes, Power Glove and Moon Pearl. Pendants: Courage, Power and Wisdom. Heart pieces: 2 of 4. Do, A button: Lift 2, Read, Talk, Pull and Run."
- **Things the menu shows only as pictures**: the sword, shield and mail, and the boots, gloves, flippers and Moon Pearl. The menu never names them. Decided by the owner on 2026-12-09 after review:
  - **Swords** are "Sword 1" to "Sword 4", the digit the menu draws on the sword's picture. A sword is only ever replaced by the next level. The game's text names only one sword, the Master Sword (receipt message `0x70`, and 14 messages in all); the owner kept "Sword 2" on 2026-12-10, for consistency with the other three (Guiding principle). "Fighter's Sword" and the like are never in the game's text (Decided, below).
  - **Shields** are said by colour, as drawn: "Blue Shield", "Red Shield"; the third is "Mirror Shield", the name in its receipt message (`0x78`). The red shield's own messages (`0x90` from the pond fairy, `0x167` in the Dark World shop that sells it) don't name it; the chapter 4 replay showed `0x90` right after the pond gave the shield, and a video of the original game shows `0x167` right after the shop sale (2026-12-10) (`docs/TEXT_SYSTEM.md`, "Open questions").
  - **Mail** is said by colour, as drawn: "Green Mail", "Blue Mail" (message `0x75`), "Red Mail" (`0x76`).
  - **Boots, gloves, flippers and pearl** keep the names in their receipt messages: Pegasus Shoes (`0x7C`), Power Glove (`0x58`), Titan's Mitt (`0x6D`), Zora's Flippers (`0x57`), Moon Pearl (`0x5E`).
  - **Pendants** are Courage, Power and Wisdom, from their receipt messages (`0x59`, `0x5A`, `0x5B`); the menu draws them green, blue and red. They are said in dungeon order (Eastern Palace, Desert Palace, Tower of Hera), not screen order (the red one is at the top).
  - **Crystals** are a count: "Crystals: 5 of 7" (owner's decision, 2026-12-10). The menu draws seven fixed spots, each belonging to one dungeon (`Hud_DrawProgressIcons_Crystals`, `src/hud.c`), but nothing labels them, so a first-time sighted player learns only how many. Naming the dungeons would give more than the screen does. Which dungeons are left, and where, is shown on the world map instead; that is noted for when the map is spoken (`docs/UI_SCREENS.md`, "Open questions").
  - **The big key's second picture** is "big key, big chest opened" (owner's choice, 2026-12-10). In a dungeon, once Link has its big key and the treasure from its big chest, the menu draws a key in front of a small red shape instead of the plain key (`CheckPalaceItemPosession`, `src/hud.c:250`). Disassemblies call it "Big key and chest"; nothing in the game or the manual names it, so a sighted player learns its meaning by seeing it change after the big chest. The words say what it means rather than what it looks like. The game checks the item, not the chest, but in the normal game each of those items comes only from that dungeon's big chest (`docs/UI_SCREENS.md`, "Equipment box"). The big key is always last in its list, so these words end it: "Dungeon items: map, compass and big key, big chest opened."

  Message ids from `kReceiveItemMsgs` (`src/ancilla.c:236`) and the giver's code; item ids from `kMemoryLocationToGiveItemTo` (`src/misc.c:60`). Checked against the local dialogue file, by word only. The menu shows "LIFT" with a small digit, 1, 2 or 3, spoken as "Lift 2" (screenshots, 2026-12-09).

## Pickups

Decided by the owner on 2026-12-10, built 2026-12-11 (`src/access/pickups.c`). Before, the mod spoke only dialogue, so pickups with no message were heard only as the game's sounds (`docs/TEXT_SYSTEM.md`, "Open questions"). Each pickup below gets a short string, said when Link gets it: as he touches it, or for a chest item as he holds it up, when its message would appear. The strings queue behind other speech ("Status messages queue", above); two pickups in the same frame are said as one line, "Green rupee, Heart". Nothing is added where the game shows a message: the chests of 3 and 10 bombs (`0x6A`), pieces of heart, the big key, and shop purchases, where the shopkeeper speaks. The wish pond and the Pikit have rows of their own (below; owner, 2026-12-11). The strings follow what a sighted player sees on the item's picture; totals stay on the top-of-screen display, which the HUD keys read ("HUD keys", below).

| Pickup | Spoken | Why |
|---|---|---|
| Rupees worth 1, 5, 20 (on the ground, or the sparkling rupee from a chest) | "Green rupee", "Blue rupee", "Red rupee" | The picture is a rupee in a colour, with no number (`kWishPond2_OamFlags`, `src/sprite_main.c:61`); the value is learnt from the counter, as a sighted player learns it. |
| Rupees set in a rupee floor, in six dungeon rooms (`0x03`, `0x04`, `0x6A`, `0x92`, `0x93`, `0x99`), each taken by walking over it | "Blue rupee" for each one | They are drawn as blue rupees in the floor (pictures of room `0x6A`, 2026-12-11), are worth 5, and vanish with the rupee sound as Link walks over them (`src/player.c`, `Dungeon_DeleteRupeeTile`). Found by the replays on 2026-12-11. A full floor gives dozens in a row; the owner kept one per rupee for now, and may change it to once per crossing if it proves too much (2026-12-11). |
| Rupees worth 50, 100, 300 (chests), and the "20" chest item `0x47` | "50 rupees", "100 rupees", "300 rupees", "20 rupees" | The picture carries the number (the game's graphics, extracted 2026-12-10). |
| Bombs: 1, 4 or 8 on the ground; 1, 3 or 10 from chests | "1 bomb", "4 bombs" and so on | The number is the amount picked up; most of these pictures show it, and a bomb has no value of its own to learn, unlike a rupee. The colour is left out. Amounts: `kBombsAbsorption` (`src/sprite.c`) and the chest items `0x27`, `0x28`, `0x31`. |
| Arrows: 5 or 10 on the ground (or the amount a pickup carries); 1 or 10 from chests | "5 arrows", "1 arrow" and so on | As bombs. Amounts: `Sprite_HandleAbsorptionByPlayer` (`src/sprite.c`) and the chest items `0x43`, `0x44`. |
| Small heart | "Heart" | A heart picture with no number; it shares its pickup sound with bombs, arrows and magic jars. |
| Heart container left by a boss | "Heart Container" | The name the game shows in message `0x159` (the Sanctuary chest). The other heart containers and all pieces of heart already have messages. |
| Small and large magic jar | "Small magic jar", "Large magic jar" | Like the hearts: the picture only, no amount. The game's text doesn't name them, so these are plain labels, as for the shield colours. |
| Fairy, caught by walking into it | "Faerie" | The game's spelling (menu and messages). Catching one with the net already has a message (`0xC9`). |
| The shield a Pikit stole, dropped when it is killed (`kPikitDropItems`, `src/sprite.c:438`) | "Blue Shield" or "Red Shield" | The item menu's names. A Pikit takes a bomb, an arrow, a rupee, or a Blue or Red Shield (never the Mirror Shield), and drops it again when killed (`Sprite_AA_Pikit`, `src/sprite_main.c`); the bomb, arrow and rupee are ordinary pickups. The theft itself isn't spoken: a question for the combat milestone. No replay meets a Pikit, so this is checked from the code only (2026-12-11). |
| An item the wish pond hands back unchanged | The item's name, as the pond's picker said it: "Bow and Arrows, 30 arrows" | The fairy's message before it (`0x14D`, or `0x8E` if the player said no) doesn't name the item, and it comes back without being held up and without an item message. An upgrade needs nothing: the fairy's message after it names it (`0x8F` to `0x93`). Thrown bombs come back as receipt `0x27`, which here gives no bomb (the game only restores the ones thrown), so they are said as "Bomb", not "1 bomb". |
| Small key, from a chest or on the floor | "Small key" | Like the hearts: a key picture with no number. The count is on the top-of-screen display, inside dungeons. |

Potions need no string: drinking one shows no message to a sighted player either. The refill is shown on the top-of-screen display, hearts filling one by one with a tick each, or the magic bar rising with fast ticks; with hearts or magic already full, nothing changes and the error sound plays (`LinkItem_Bottle`, `src/player.c`). The H key reads hearts and magic ("HUD keys", below).

## HUD keys (top of screen)

Decided by the owner on 2026-12-19 and built the same day (`src/access/status.c`). A sighted player can glance at the display along the top of the screen at any moment of play (what is drawn, and when: `docs/UI_SCREENS.md`, "Top-of-screen display"). The mod splits that glance into four keys, one for each question a player asks, so that each answer is short. The first version read everything on one key, Delete; the owner replaced it. Each key interrupts. On a controller they are the right trigger held with the D-pad; the owner swapped left and right on 2026-12-29, after trying them.

| Key | Controller | Says |
|---|---|---|
| H | Right trigger + up | Hearts and magic: "Life: 3 and a half hearts of 5. Magic: 75%." While a countdown runs, the time left comes first: "Timer: 12. Life: ..." |
| R | Right trigger + down | Rupees: "120 rupees." |
| I | Right trigger + right | The item on the Y button, with its count if it has one: "Hookshot.", "Bomb, 10." |
| B | Right trigger + left | What Link uses up: "10 bombs, 25 arrows.", and in dungeons ", 2 keys". In the Dark World archery game, the shots left come first ("Archery game", below) |

- **Life**, the meter's own label ("LIFE"), is said as drawn (wording kept by the owner for now, 2026-12-19). The game draws health in half hearts, rounding up, so health of 2 hearts and 5 eighths shows, and is said, as 3 hearts. Under one heart it is "half a heart". The containers are a bare number: "of 5".
- **Magic** is a percentage of the meter, the way screen readers say a progress bar (decided by the owner over words such as "about half"). The meter fills in 16 steps, so the figure moves in steps of about 6 (6%, 13%, 19% and so on), and any magic at all shows as one step. Once the Mad Batter has halved the cost (messages `0x110`, `0x111`), "1/2" is drawn above the meter, said as part of the label: "Half magic: 75%." (decided by the owner; at first "Magic: 75%, half", which sounded like the amount). What it means is left to the player, as on screen: the batter's message makes it sound like a curse, and nothing on the display explains it.
- **The item** uses the item menu's names and counts. A bottle is named alone, "Life Medicine in a bottle", because the box shows one bottle. An empty box is "No item."
- **The counts** are digits, said even at zero, because they are always drawn. With the silver bow the arrows' picture turns silver: "25 silver arrows". The key counter is drawn only in dungeons, so keys are said only there, "0 keys" included. With `[Features] ShowMaxItemsInYellow = 1` (off by default) a counter at its maximum is drawn in yellow, said with "full": "50 bombs full".
- **Where the display isn't drawn** (the world map, the dungeon map, the flute's map, and the title, file select, the attract story, spawn select and the ending), each key says "Status not shown."
- **The describe key** no longer says health in play, because H does: just "Indoors." or "Outdoors, dark world." What it says in play is provisional: the owner will most likely revisit it in the navigation milestone (2026-12-19).
- **Home** (repeat) is provisional too: the owner will revisit what it repeats in the navigation milestone (2026-12-19). For now it repeats the last thing spoken, whatever that was.

## Countdowns

Decided by the owner on 2026-12-19 and built the same day (`Status_Tick`, `src/access/status.c`). A bare number appears under the hearts in two places only, both outdoors; nothing in the game makes a sound as it counts. "Timer" is the mod's word, because a number alone would make no sense when spoken.

- **The super bomb**, once Link sets it down: "Timer: 3.", "2.", "1.", each as it changes on screen, then nothing, because the blast is heard. The 3 stays about 3 seconds and the others about 1. These interrupt: a number is no use late.
- **The digging game:** "Timer: 29." (the first number drawn; the game never draws its 30), then only "20.", "10." and "5.", so they don't talk over what Link digs up. The first interrupts, because the man's message has already been closed, and waiting behind it would make the number false (confirmed by the owner, 2026-12-19); the others queue behind pickups and the HUD keys. At 0 the man's message is read, and the mod adds nothing.
- **Cut short**, the number vanishing before it runs out: "Timer stopped." Link picked the bomb up again by stepping back onto it, went indoors, used the Magic Mirror, or was knocked off a ledge.
- H says the time left at any moment, first.
- **Nothing for the maze race:** the game counts but never shows the time, so a sighted player can't see it either. Its messages give the limit and the result.
- **Later:** a ticking sound from where the bomb lies, once the mod can place sounds (the navigation milestone), and then whether the spoken numbers are still needed.

## Floor label

Decided by the owner on 2026-12-19 and built the same day (`Floor_Tick`, `src/access/status.c`). In dungeons, a label such as "1F" or "B1" appears under the hearts for about 3 seconds, with a short sound, then goes; after that only the dungeon map shows the floor (`docs/UI_SCREENS.md`, "Top-of-screen display").

- **As drawn:** "1F.", "2F.", "B1.", "B2." The owner chose this over "Floor 1" and "Basement 1": it is what the screen shows, and quicker to hear. Floors have the number first and basements the letter first, as on screen.
- **Each time it appears:** on stairs, after a fall to the floor below or in from outside, and when Link is put back after a pit or deep water. Then the floor is the same as before, which tells the player that Link was put back rather than dropped a floor.
- **Nothing on walking in** through an entrance, because the game shows no label then.
- **It queues**, since it stays true.
- **Hearing it later:** nothing reads the floor once it has gone. The plan is to add it to the describe key when the owner revisits that (navigation milestone). The dungeon map uses the same labels.

## Dungeon map

Designed with the owner and built on 2026-12-20 (`src/access/dungeon_map.c`). What the screen shows is in `docs/UI_SCREENS.md`, "Maps and flute"; how the rooms are read from it, floor by floor, is in `docs/DUNGEON_MAP_DATA.md`.

**Decided on 2026-12-20: a room cursor and its wording.** The player moves over the map one drawn room at a time and hears each. Three levels of detail, **Standard** by default, with a setting of their own (today's `Verbosity` covers only hints). The examples are an unexplored wide room and the Eastern Palace's big chest room, with Link in it:

| Level | Examples |
|---|---|
| Full | "Row 2, column 3. Wide room, south half. Not explored. Openings: south, in the middle. North, by the east wall." / "Row 3, column 3. Large room. Explored. You are here, northwest. Big chest. Openings: north, in the middle. South, in the middle. West, two: in the middle, and by the north wall. East, the same." |
| Standard | "Row 2, column 3. Wide, south half, not explored. Openings: south. North, by the east wall." / "Row 3, column 3. Large. You, northwest. Big chest. Openings: north, south. West, middle and by the north wall. East, the same." |
| Brief | "Row 2. Not explored. South, north." / "Row 3. You. Big chest. North, south, west, east." |

- **Standard leaves nothing out,** because silence has a meaning: without "not explored" a room is explored, and an opening with no position is in the middle of its wall. Brief leaves out the size, Link's place in the room, and the number and places of the openings. When the cursor moves inside one square, Brief says where in it, as nothing else would show the move: "Northeast. Stairs. South."
- **Standard and Brief say only the row or column that changed.**
- **Sizes** go by what is drawn, not by the parts of the square it touches: small, wide, tall, large and L-shaped ("L-shaped, no southwest corner.", two rooms). Then the place in the square: a corner ("Small, northeast."), a side ("Small, north side."), a half ("Wide, south half.") or "in the middle" ("Tall, in the middle.", the Sanctuary). "North side", not "north", which would sound like an opening.
- **Thin lines are "passages",** with the size before the word: "Small passage, northeast." The owner chose this over "Passage, northeast.", which could sound like a passage leading northeast. One that goes across or down the square is "Long passage, south half.", because "wide" and "tall" sound broad. One in Misery Mire B1 does both: "Large passage."
- **Two rooms that would sound the same** are numbered from the west: "Small passage, northeast, 1 of 2." This happens once, in Swamp Palace B1.
- **No wall between two rooms:** "South, no wall.", after the openings, because an opening sounds like a doorway. This happens in Hyrule Castle B1 and Desert Palace B1.
- **"By the east wall", not "east end":** "north, east end" sounds like "northeast". **"Openings", not "exits" or "doors":** "exits" could mean the way out of the dungeon, and the map draws gaps, not doors.
- **Stairs, entrances and the boss** go where "Big chest" is. Nothing is said of marks the map hides in unexplored rooms.

**Decided on 2026-12-20: the cursor is built now,** with the rest of the dungeon map, not in the navigation milestone.

**Decided on 2026-12-20: the heading is spoken as drawn, and no dungeon names.** "Level 5" in the eight dungeons whose map says so, "Map" everywhere else. Names come to the player as they do to a sighted one, from signs and messages (`docs/PLACE_NAMES.md`, sections 2 and 3). The owner may revisit "Map" case by case, where nothing but a visual cue tells a player which place it is.

**Decided on 2026-12-20: positions are spoken in words by default, with two other settings.** The owner wanted something less based on numbers. Only the position changes with the setting, here and in the overview; the rest of each line stays the same. The table of detail levels above shows the rows and columns setting.

| Setting | Moving up from the big chest room | The boss, in the overview |
|---|---|---|
| Words (default) | "Upper. Wide, south half. Stairs. ..." | "Boss, top, far left." |
| Rows and columns | "Row 2. Wide, south half. Stairs. ..." | "Boss, row 1, column 1." |
| Distance from Link | "1 north of you. Wide, south half. Stairs. ..." | "Boss, 2 north, 2 west." |

- **The words:** rows are top, upper, middle, lower and bottom; columns are far left, left, center, right and far right. Row first: "Upper, center." The exact middle is always just "Center."
- **Left and right are for the floor, compass words for inside a room,** so "Lower, right. Small, northeast." can't be misheard as one position.
- The setting goes in `zelda3.ini`, and later in the mod menu (`docs/ARCHITECTURE.md`, "Mod menu").

**Decided on 2026-12-20: the opening line, the keys and how the cursor moves.** The owner may come back to these once navigation is built.

- **Opening line:** the heading and floor, then the cursor's normal line for Link's room: "Map. 1F. Center. Large. You, northwest. Big chest. Openings: ..." Link's place in the room leaves out a direction the room is too thin for. The boss is left to the overview.
- **Keys, only while the map is open:** arrows, D-pad or left stick move the cursor; Page Up and Page Down, or the right and left bumpers, go up and down a floor; M, or left trigger + X, speaks the overview; the describe key, or left trigger + Y, reads the cursor's room in full with its floor and whole position. S, or Y on a controller, closes the map as before. Up and Down no longer change floors by themselves, so the mod keeps them from the game and scrolls the view with the floor keys. Off the map, M and left trigger + X stay free.
- **Overview:** the floors, Link's floor and place, then on the two floors shown: unexplored rooms (a count when there are more than four), stairs, every entrance, the big chest and the boss. Positions follow the setting above.
- **The describe key moved from End to D, everywhere** (the owner, 2026-12-20). It fits the other letter keys, and leaves the right hand on the arrows. End becomes free.
- **Crossing a gap:** the cursor moves, and says "No opening." first. With no room in line, it goes to the nearest room that way and says its whole position. With none that way at all, it stays and says "No rooms west." At an opening to a room the map doesn't show, it stays and says "Not shown."
- **A second press after "Not shown."** goes past it to the next room that way: "Beyond. Center. Small, southwest. ..." With none, it says "No rooms north." "Beyond" is there because a quick double press cuts off "Not shown.", and the room would then sound directly connected. Another arrow, a floor key or closing the map cancels it; M and D don't, and there is no time limit. A sighted player sees every drawn room at once, whether or not the rooms join.
- **The opposite arrow goes back** through the opening just used, also where a room has several that way.
- **Changing floors:** it stays on the same square, or goes to the nearest room if nothing is drawn there. Past the last floor: "No floor above."
- **Why gaps are crossed** (checked on 2026-12-20 on the 58 floors with rooms, all explored): following openings only, 12 floors have rooms the cursor can't reach; going only to the next room in line, 2 floors do; these rules reach every room.

**Left for the audio description milestone (the owner, 2026-12-20):** the scenery behind the list of floors, which is earth, water or a mountain. It follows the rule for image work (`CLAUDE.md`, "Anything about images").

**Decided on 2026-12-20: the marks are named by meaning,** "Big chest", "Stairs", "Entrance" and "Boss" (the skull), not by what they look like. The skull shows only with the compass, and the message for finding it (`0x5F`) says what the compass points out. The chest, stairs and entrance marks show only in explored rooms.

- **A setting names them as drawn instead** (the owner, 2026-12-20): with `MapMarks = drawn`, "Skull", "Red mark", "Yellow mark" and "Yellow arrow", for players who want to work them out for themselves. `meaning` stays the default. It changes the cursor, the overview and the describe key alike; "You", "Not explored" and the rest of each line stay the same.

**Four special cases** (decided 2026-12-20):

- A floor with nothing drawn on it yet: "2F. No rooms shown."
- The skull shows with the compass even where no room is drawn: the cursor can stop there, "Top, far left. Boss. No room shown." The overview always gives the boss's floor, as the list does, even when that floor isn't one of the two shown.
- The red brackets, on Link's square on other floors: "Above you." or "Below you.", where "You" goes.
- Several stairs in one room, as in 11 rooms: "2 stairs." In the overview, several in one square: "Stairs: center; middle, right, 2 of them."

- **Marks that mislead are kept** (the owner, 2026-12-20), because a sighted player sees the same ones: four "Stairs" in Skull Woods B1 where Link lands from holes, and "Big chest" in Hyrule Castle B1 on an ordinary chest (`docs/DUNGEON_MAP_DATA.md`, section 3).

Unexplored rooms must be worked out by quarter, not by square. One drawn room is never partly explored (`docs/DUNGEON_MAP_DATA.md`, section 3).

**Not built:** the map has no spoken instructions for `Verbosity = 2` yet.

## Flute map

Decided by the owner on 2026-12-19 and built the same day (`kScreen_FluteMap`, `src/access/access.c`). The flute's bird opens a map of the whole Light World with the numbers 1 to 8 on it and no names (`docs/UI_SCREENS.md`, "Maps and flute"). All eight can be chosen from the first flight, whether or not Link has been there, so a place name could name somewhere the player has never heard of. Each number is followed by what the map's picture shows there:

| Number | Spoken | Picture |
|---|---|---|
| 1 | "1, mountain." | The only mountain range |
| 2 | "2, house south of the mountain." | The same small red-roofed house as number 4's and several in the village |
| 3 | "3, village." | The middle of the village |
| 4 | "4, house south of the castle." | As number 2 |
| 5 | "5, grass, far east." | Plain grass between cliffs, with nothing to recognise |
| 6 | "6, desert." | The desert's bottom corner, by a raised ledge |
| 7 | "7, swamp." | A small building in a pond among tall grass |
| 8 | "8, lake." | Just below the lake, in the corner |

- **A direction only where the picture alone isn't enough** (2, 4 and 5), and by compass, with the top of the map as north: "below the mountain" could sound like the foot of a cliff.
- **Opening:** "Map. You: castle. 1, mountain." once the map takes input ("You" since 2026-12-20, below). "Map" is the mod's word; the game shows no title. The cursor always starts on 1.
- **Moving** says the new number and interrupts. No "1 of 8", because the numbers already give the place.
- **Flying** says nothing. The describe key repeats the map, the number and then where Link is: "Map. 2, house south of the mountain. You: castle."
- `Verbosity` 2 adds the keys when the map opens.

**Where Link is.** Decided by the owner on 2026-12-20 and built the same day (`src/access/map_place.c`). Link's face blinks on the map at his own position, about twice as wide as a number, and nothing gives that in words. The mod says what the picture shows there, once as the map opens and again on the describe key. The owner chose this over a direction from Link on every number, which never says where he is and would put two directions in the lines of 2 and 4. The same words are meant for the world map, whose Light World picture is the same one; the Dark World's picture needs its own.

- **The rule:** the place follows where Link really is, and the words say how that place is drawn. No place names, as with the numbers, and a compass direction only where the picture alone isn't enough. Each phrase names the landmark his face is on or beside, not the ground underfoot: "lake" is said on its shore too.
- **The 42 places,** roughly from north to south:
  - North: "forest", "south end of the forest", "house between the forest and the mountain", "grass between the forest and the mountain", "mountain, west side", "mountain, by the tower", "mountain, east side", "water, northeast".
  - Below the mountain: "house north of the village", "pond southwest of the mountain", "pink building north of the castle", "graves", "river northeast of the castle", "house south of the mountain", "grass north of the brown cliffs".
  - Middle: "village", "trees between the village and the castle", "house west of the castle", "castle", "wooden bridge east of the castle", "rough ground southeast of the castle", "brown cliffs east of the castle", "white building, far east", "grass south of the brown cliffs".
  - South of the castle: "south end of the village", "ring of trees southwest of the castle", "trees south of the castle", "house south of the castle", "stone bridge southeast of the castle", "grass north of the lake", "grass, far east".
  - Bottom: "desert", "desert, by the stone buildings", "grass south of the ring of trees", "grass between cliffs, east of the desert", "swamp", "grass between the swamp and the lake", "house west of the lake", "lake", "large island in the lake", "small island in the lake", "lake, east side".
- **"Graves" is the one exception** (the owner, 2026-12-20). The map draws them as ten tiny pink and white marks in rows, which look more like flowers. But a gravestone is on the normal screen at nearly every spot that says it (99.7%), so a sighted player has almost always just seen them. Don't use the word for a place the player isn't at.
- **Numbers 1 and 8** stay "mountain" and "lake"; after flying there, "You" adds the side: "mountain, west side", "lake, east side".

## Shops

Decided by the owner on 2026-12-19 and built the same day (`src/access/shops.c`). A shop sets its items out in a row between Link and the shopkeeper, each with its price in digits under it, and no names (`docs/UI_SCREENS.md`, "Shops"). A sighted player sees the whole row at once. A beside an item buys it at once, with no question, and no message of the ordinary shops ever says a price, so the player needs to know which item they are beside and what it costs.

- **The list, once per visit**, left to right as the items sit on screen: "Red potion, 150 rupees. Heart, 10 rupees. 10 bombs, 50 rupees." The owner chose "rupees" for each over bare numbers, where "heart 10, 10 bombs 50" runs one item's price into the next one's count, and over "heart for 10". It queues behind the shopkeeper's greeting, which he gives by himself as Link comes near, and is said when that message closes. The shopkeepers in the potion shop and the bomb shop don't speak first, so there it is said as Link walks in.
- **Each item as Link reaches it:** "Heart, 10 rupees." It is said where A would buy the item, up to about a tile away, and it interrupts, because A spends the money at once. It is said once, then again if Link steps away and comes back.
- **Names** follow the picture and the rules already set: potions by colour, as drawn ("Red potion", "Green potion", "Blue potion"), not the item menu's "Life Medicine" and so on, which would say what each one does before the player has paid or asked (owner, 2026-12-19). The message after buying one makes the link. The shopkeeper in the potion shop says "Red Potion", and what red, green and blue do, when asked (message `0x4E`). "Heart", "10 bombs" and "10 arrows" are as in "Pickups" (the 10 is drawn on the picture), "Blue Shield" and "Red Shield" as in the item menu, and "Bee" as in the game's messages.
- **The bomb shop draws no prices**, and that is said: "Bombs, no price shown.", and once the red one is for sale "Red bomb, bombs, no prices shown." (owner, 2026-12-19). A sighted player can see that the price is missing, which is a reason to talk to the shopkeeper, who gives it (messages `0x117`, `0x118`). "Super Bomb" is his name for the red one, so the mod leaves it to him.
- **Nothing is added** when an item is bought or refused, because the shopkeeper's message covers it. A bought item leaves the row, as on screen, and is back on the next visit. A heart with full hearts only plays the error sound, as for a sighted player.
- **The bag of powder** in the potion shop, free and with no price drawn, is "Bag, no price shown." when Link reaches it, and ends the list as "Bag beside the shopkeeper, no price shown." (owner, 2026-12-19). It is named as drawn; the message when Link takes it names the powder (`0x56`). The place is said because the list otherwise goes by order, and the bag isn't in the row: it is about four and a half tiles nearer the door, so its place in the order would send the player along the pots to look for it. Every other shop item is in its shop's row.
- **With no bottle, the potion shop's pots** answer Link's touch with message `0x4F` and put him back a step, so the pot is named after that message closes.
- **Hearing the list again** means leaving and coming back for now. It may go on the describe key when the owner revisits it (navigation milestone).
- **Not in a shop row, so not covered:** the chest games, the fortune tellers, the bottle seller, King Zora and other people who ask for rupees say the price in their messages.

## Pathfinder (draft)

Built on 2026-12-30 with draft words, so that the owner could feel how it plays; none of the wording is agreed yet. What it does: `PATHFINDING.md`, "What is built".

- **Opening the list, or a new category:** the category, then its closest thing: "All. Pot 2, 3 west. 1 of 5."
- **Moving:** the thing, where it is from Link in squares, and its place: "Door, 2 east, 7 south. 2 of 3." "Here" when he is on it. "Not accessible" when he can't walk to it now (the owner's words, 2026-12-31).
- **Names:** Door, Stairs up, Stairs down, Way out (the edge of an area), Chest, Person, Pot, Bush or Bushes, Rock or Rocks, Rupee, Key, Heart, Magic jar, Bombs, Arrows, Item, Sign, Switch, Torch, Peg or Pegs, Warp tile. With its own number if there is or was more than one of its kind: "Pot 4" (agreed with the owner, 2026-12-31; how: `PATHFINDING.md`, "Numbers").
- **It names things Link hasn't seen yet,** which goes beyond the guiding principle: the owner's choice (2026-12-31), to see how it plays. Hidden things are still never named.
- **An empty list:** "Nothing here."
- **New things in a dark room (draft, 2027-01-01; by default only what a lit torch shows):** "Torch 1, 4 west, 1 north." for one, or for two of different kinds; "2 torches, 2 doors, stairs up." for more, torches first and rupees last. Each once, queued, never while the beacon leads, and after a torch's own message.
- **In a dark room (draft, 2027-01-01):** "Nothing in sight." for an empty list, and "No more rupees in sight." Not "lit", which would sound like the torches.
- **The beacon:** "Beacon on. Chest. West 3 then south.", "Beacon off.", "Not accessible. Chest, 6 east, 4 south.", "Bush in the way.", "Pot 3 in the way.", and on arriving beside something to be faced, "Chest, north." If the way is lost for three seconds: "Not accessible. Beacon off." **Agreed with the owner (2026-12-30):** "No more pots.", rupees, bombs and so on, when the thing is gone and no other of its kind is left, with "Beacon off." after it when the beacon was on; and "Category empty." for a category with nothing left in it.
- **The directions (draft, 2026-12-31):** "West 4 then north." (agreed with the owner, without commas: with one, "South, 3 then west" is heard as "3 then west"), "North 3.", "Slightly west." (the owner's word), "Jump south.", "New path. West 6." When each is said: `PATHFINDING.md`, "The beacon".
- **P:** the direction again, or "No beacon active." (the owner's words, 2026-12-31).
- Keys interrupt, and so do the beacon's directions, since an old one is of no use, unless something else has just spoken. What else the beacon says by itself queues.

## Torches

Agreed with the owner, 2027-01-01. Details: `PATHFINDING.md`, "Torch messages".

- **Lit:** "Top left torch lit." The places are top left, top center, top right, left, center, right, bottom left, bottom center and bottom right; top is north. The last one: "All torches lit." One alone in its room: "Torch lit."
- **Going out:** "All torches out." for the last one in a dark room ("Torch out." where there is only one), and nothing for the others, which have a sound.
- **After the sound, never over it,** as the cracks in it are there to be counted.
- **No count of those still to light:** a sighted player often can't see them all.

## What Link walks into (draft)

Built 2026-12-31. "Pot 3.", "Wall.", since 2027-01-01 "Table.", "Turtle statue." and 56 more for things in rooms, by the owner's choice with the detail every time (`ARTWORK_NAMES.md`), and "Obstacle." for what the mod can't tell yet. "Wall" is the owner's wish; "Obstacle" is a draft. When, and why some things stay an obstacle: `NAVIGATION_SOUNDS.md`, "Touch speech". A name queues behind other speech, and interrupts only an older name.

## Archery game

Decided by the owner on 2026-12-19. For 20 rupees the man in the Dark World archery game lends Link a bow and gives him five shots at a row of moving targets, with a row of moving hands in front (`docs/UI_SCREENS.md`, "Archery game"). His messages give the price and the number of shots. What each shot did, and the shots left, are only drawn.

- **A target:** the amount drawn over it, "4 rupees." It doubles with each target in a row, which nobody in the game explains; a sighted player works it out from the numbers, and so can the player from hearing them. The owner chose this over the number alone, which could be taken for the shots left, and over "Hit, 4 rupees."
- **A miss says what the arrow hit:** "Missed, hand." or "Missed, curtain." A sighted player sees which it was, and the game's sounds for the two (a thud, with or without the error sound) differ too little to leave the player to work out. The owner chose this over "Hand." and "Wall.", "Hand, missed." and "Missed, hit a hand."; and "curtain", for the red curtain behind the targets, over "wall" and "back wall", because it is what the arrow is seen to stick in and can't be confused with the other walls. The curtain covers all of the wall that a shot past the targets can reach.
- **The other walls are named by side:** "Missed, left wall.", "Missed, right wall.", "Missed, bottom wall." A sighted player sees which way Link faces, and talking to the man, who stands on the right, can leave him facing the right wall, where no shot can hit (owner).
- **"Missed, door."** for an arrow that flies out through the open doorway behind Link. It uses up a shot and makes no sound at all (owner).
- **Each result queues**, so with quick shots none is lost; they are heard in order, a little late.
- **The shots left** come first on the B key (right trigger + left) while they are drawn over the man: "3 shots left. 10 bombs, 25 arrows.", "1 shot left.", "No shots left." "Shots" is the man's word, and keeps them apart from Link's own arrows, which the game doesn't use up. They are not drawn, so not said, while a message or the item menu is open.
- **Nothing at the end.** The mod doesn't announce that the shots have run out (owner). Trying to shoot then plays the error sound with no words, while a miss always has words.
- **The item box and the I key** keep naming Link's own Y item, as drawn, though the Y button uses the lent bow.
- **Later:** "Hand.", "Curtain." and so on as a shorter wording to switch to, and automatic announcements as a setting (`docs/ARCHITECTURE.md`, "Mod menu"); and sounds for aiming, because speech is too slow for it (`docs/ARCHITECTURE.md`, "Notes for later milestones").

## Digging game

Decided by the owner on 2026-12-19 and built the same day (`src/access/digging.c`). For 80 rupees Link digs in a fenced field for 30 seconds and keeps what he finds (`docs/UI_SCREENS.md`, "Digging game"). The countdown is in "Countdowns" (above), and picking a treasure up is in "Pickups".

- **A treasure and its side, as it flies out:** "Red rupee, right.", "Small magic jar, left.", "Piece of heart, right." The game's sound is the same for all of them, and a treasure is gone after about 8.5 seconds unless Link walks to it. "Left" and "right" are enough to find it: walking straight that way took 2,429 of 2,647 treasures dug from places Link can walk to, and the other 218 had a stone or a flower in between (`docs/TESTING.md`); a step down and on reaches most of those. Nothing says what is in the way, which waits for the navigation milestone with the fence and the gate. Picking it up is still said, "Red rupee.", so the player knows it was got. It queues.
- **Turned back:** the fence, a flower or a stone can send a treasure to Link's other side, a few in every hundred. The line is then said again with the new side once it settles.
- **A dig that fails:** "Already dug." on a hole, "Can't dig here." on anything else. The game only clinks for both. Failing again cuts off the line before, so that digging on in one spot doesn't pile up speech, except in the second when the countdown says a number.
- **An empty hole says nothing:** about half of them are, and the dirt is heard with no treasure sound after it.
- **No count of holes,** because the game doesn't show one.
- **Not covered:** where undug ground, the fence and the gate are. The time starts with Link still outside the gate. This waits for the navigation milestone's sounds (owner).

## The ending

Decided by the owner on 2026-12-20, one part at a time, and built the same day (`src/access/credits.c`). What the screen shows: `docs/UI_SCREENS.md`, "The ending". Everything is said once and queues ("Self-advancing text", above). Nothing in the ending reads the buttons.

- **Scene captions:** each of the sixteen is said as its picture starts to fade in, as drawn, from top to bottom: "The return of the king. Hyrule Castle." Place first was turned down. The last scene's three lines are one sentence: "And the Master Sword sleeps again... Forever!" Describing the pictures waits for the audio description milestone.
- **Credits:** each heading and each name as it scrolls wholly into view: "Director.", then about 3 seconds later "Takashi Tezuka." A heading with all its names at once was turned down: it could only be said after the last name appeared, behind the screen. There is no setting like `StorySplit`: that splits one long message, while each line here is already a whole heading or name.
- **"Quest History":** line by line in the same way, with the column headings said once, as drawn: "Quest History." "Location, Games." "Castle of Hyrule, 0." "Level 2, Swamp Palace, 1." "Total games played, 1." The owner found this more natural than "games" on every row. The zeros drawn in front of the numbers are left out. The mod doesn't explain what "Games" counts, because the screen doesn't.
- **"The End."** as it starts to fade in, and nothing more: the screen doesn't say that the game has been saved, or that only a reset goes on from there.
- **The describe key** says everything on screen, from top to bottom: the caption in the scenes, every line wholly on screen in the credits, and at the very end "Total games played, 1. The End." Only the newest name with its heading was turned down: the describe key gives what a sighted player would see by looking up. Lines that arrive meanwhile wait for it. Before the first heading, for about 6 seconds, there is no text, and it says "Please wait."
- **File select** then shows the same total for that player, as a small number with no label at the bottom of Link's picture. The mod says "3 games played", the ending's own words (the owner, 2026-12-20). It said "3 deaths" before, but the number also counts saves and quits.
- **Capitals:** the screen draws everything in capitals. The mod writes names and places with capitals on each word and other lines like sentences, so that no screen reader spells them out. Marks are as drawn: "Venus. Queen of faeries." has a full stop. "THIEVES'TOWN" gets the space it lacks.

## Never

- Never put information only on screen. Diagnostics go to the console window, the speech log (`access_speech.log`) or speech.
- Never speak the same text twice for one event (guarded in `Speech_Say` by event, not by text, so repeated identical dialogue still speaks).
- Never change the screen reader's own voice, rate, pitch or volume. The voice, rate, volume and pitch settings apply only to the Windows voices.
- Never paste game dialogue into the repo, its docs or its tests.

## Decided

- **2026-12-09: sword, shield and mail names.** The first names, Fighter's Sword, Tempered Sword, Golden Sword, Fighter's Shield and Fire Shield, came from outside the game: its text never uses them. The owner chose labels from what the menu shows: the sword's digit ("Sword 1" to "Sword 4") and the colours of shields and mail ("Blue Shield", "Red Shield", "Green Mail"). Names in the game's own messages stay: Mirror Shield, Blue Mail, Red Mail, Pegasus Shoes, Power Glove, Titan's Mitt, Zora's Flippers, Moon Pearl ("Item menu", above).
- **2026-12-09: abilities are not paired with items.** The menu draws the ability words and the boots, gloves, flippers and Moon Pearl separately, without saying which item gives which ability; a sighted player works it out. The owner chose the same for the mod: "If a sighted player has to figure out the abilities for each item, then we should too."
- **2026-12-09: no item descriptions beyond the game's own.** The item menu shows only the selected item's name, and an item is explained only by the message when it is received. The mod could re-read that message from the menu, but the owner chose to stick with the dialogue the game gives. Items received without a message, and items whose message varies, were looked up on 2026-12-09 (`docs/TEXT_SYSTEM.md`, "Open questions"); what to do about the silent ones is for the owner.
- **2026-12-09: the attract story in step with the screen.** Message `0x112` has no `[Waitkey]`, so it used to be one page of 542 characters. It was spoken in full when it loaded, but the screen takes 79 seconds to scroll it past 4 pictures, so speech ended about halfway through (`docs/TESTING.md`, test status). The options are splits at:
  1. each picture change: 4 parts (`StorySplit = picture`);
  2. each timed `[Wait]`: 7 parts of about a sentence (`pause`);
  3. each line: about 20 pieces, which breaks sentences mid-phrase (`line`).

  The owner heard all three on 2026-12-09 and chose **option 2, `pause`**, "for now". It is the default. The other two stay available through `StorySplit`, for players who prefer them. Every picture change follows a `[Wait]`, so option 2's parts also start with their pictures. Describing the pictures is for cutscene audio description, a later milestone.
- **2026-12-10: `ItemSwitchLR` in the bottle box.** Holding X, L or R in the bottle box edits nothing, because Up and Down still change the Y bottle, but the screen's selected-item box shows the held button's item in that button's colour (seen 2026-12-10, `docs/UI_SCREENS.md`, "Bottle menu"). The mod said nothing there. The owner chose: "also say the held button's item in the bottle box". So the mod follows the box, as in the normal menu, and still says each bottle change. Left or Right with the button held first said the new Y item at once; after hearing both ways described, the owner chose to match the screen there too: the held button's item again, and the Y item on release, "the sighted experience".
- **2026-12-10: the owner's answers to the item-menu and pickup questions** (all recorded in their sections above; all built on 2026-12-11): row and column after each item; no closing announcement; abilities under "Do" and the A button; Master Sword, boomerangs, bottles and the Red Shield stay as they are (Guiding principle); pickup strings ("Pickups"); "n of m" in menus ("Choices"); "ancient text" once per message ("Glyphs in dialogue"); no speaker names or box position in dialogue for now; `auto` to choose Narrator when it runs (`docs/ARCHITECTURE.md`, "Speech"). Verbosity, including what a low level drops, and on/off and volume for each sound, will move into a mod menu once the game can be completed (`docs/ARCHITECTURE.md`, "Mod menu").
- **2026-12-10: dialogue speakers and box position.** The text box names no one and shows no portrait. A sighted player knows the speaker from context: whom Link talked to, who is in the scene, or, for telepathy, what the words say. The box goes at the top or bottom so as not to cover Link (`RenderText_SetDefaultWindowPosition`, `src/messaging.c:2712`), so its position says nothing about the speaker. No conversation between two characters other than Link was found. The owner chose to leave speakers out for now and look again if it becomes confusing.

## Open questions

- **Future fix, noted 2026-12-09: dialogue during replays.** A replay advances pages faster than speech can read them, so most pages are cut off by the next one ("A new dialogue page interrupts", above; `docs/TESTING.md`, "Replays"). One option is to queue pages instead of interrupting while a replay runs. The mod can't yet tell that a replay is running, because the replay state is private to `src/zelda_rtl.c` (`state_recorder`). So this needs a small upstream accessor, listed in `docs/UPSTREAM_PATCHES.md`.
