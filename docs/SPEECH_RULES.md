# Speech rules

These rules decide how the mod speaks. They were proposed on 2026-12-07 and are open to change by the project owner after play-testing. When a rule changes, update this file in the same commit as the code.

Code that speaks goes through `Speech_Say()` in `src/access/speech.c`; nothing calls Prism directly.

## Interrupting and queueing

- **Cursor moves interrupt.** Moving through a menu, a choice or the naming grid stops whatever is being spoken and says the new item. The player is waiting for that answer.
- **A new dialogue page interrupts** the previous page. The player pressed a button to get it.
- **Self-advancing text queues, and follows the screen.** Text that advances on its own, which is the attract story (module `0x14`), is spoken one *part* at a time, each part when it starts printing on screen. Parts queue, so they don't cut each other off. By default a part is the text between two timed `[Wait]` pauses, about a sentence (`StorySplit = pause`, chosen by the owner). Players can choose `picture`, each picture's text as the picture fades in, or `line`, each line as it is typed (`docs/TEXT_SYSTEM.md`, "Pages"; see "Decided" below).
- **Status messages queue** behind whatever is speaking, unless the rule above applies.
- **The first item of a new screen** is spoken after the screen's name, in one utterance, for example "File select. Slot 1, empty".

## Timing

- Speak a dialogue page as soon as it starts printing. The whole page is already in memory, so the player does not wait for the typing effect. Self-advancing text is the exception: each part is spoken when it starts printing (above).
- Speak a screen when it becomes interactive, not during its fade-in.

## Wording

- Most important first: "Slot 1, <name>, 3 hearts", not "3 hearts, slot 1".
- Short. No "selected", "button" or "menu item" unless it adds information.
- Numbers as digits; the screen reader speaks them.
- Positions as "<item>, <n> of <total>" only where order matters to the player (not yet used).
- Use the game's own words where the game has them (message text, item names). Where the game shows only graphics (file-select labels), use short plain labels: "Copy player", "Erase player", "Cancel", "Yes", "Quit".

## Choices

- When a choice appears, say any question text on that page, then **only the highlighted option**, not the whole list. For example, the Select menu opens with just "Continue". (Decided 2026-12-08: at first all options were read at once.)
- Moving the cursor says only the newly highlighted option.
- The options are the lines in the choice's option rows (`TextDecode_OptionRowMask`, `src/access/text_decode.c`; see `docs/TEXT_SYSTEM.md` §7).

## Glyphs in dialogue

The game's special glyphs are spoken as words, never as their code names:

| Glyph (alphabet index) | Spoken |
|---|---|
| ellipsis (67) | "..." (the screen reader pauses) |
| `>` pointer (68) | not spoken; it marks the highlighted option |
| Hylian glyphs (71–73) | one "ancient text" per run of glyphs |
| Link's face (74–75) | "Link" |
| arrows (77–80) | "up", "down", "left", "right" |
| heart pieces (82–88) | "quarter heart", "half heart", "three-quarter heart", "full heart" (one word per left/right pair) |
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
- **End key** spells the whole name, then says where the next character will go and the key under the cursor: "Name: L, i, blank, k. Next slot 5. Cursor on capital L." Blanks before the last character are said as "blank"; trailing blanks are dropped; an empty name is "blank".
- Inside a name, characters are bare ("L", "k") and symbols are words ("dash").
- The mod remembers which key was typed into each slot. This is how it tells capital I from lowercase l, which the game stores identically.

## Never

- Never put information only on screen. Diagnostics go to the console window, the speech log (`access_speech.log`) or speech.
- Never speak the same text twice for one event (guarded in `Speech_Say` by event, not by text, so repeated identical dialogue still speaks).
- Never change the screen reader's own voice, rate, pitch or volume. The voice, rate, volume and pitch settings apply only to the Windows voices.
- Never paste game dialogue into the repo, its docs or its tests.

## Decided

- **2026-12-09: the attract story in step with the screen.** Message `0x112` has no `[Waitkey]`, so it used to be one page of 542 characters. It was spoken in full when it loaded, but the screen takes 79 seconds to scroll it past 4 pictures, so speech ended about halfway through (`docs/TESTING.md`, test status). The options are splits at:
  1. each picture change: 4 parts (`StorySplit = picture`);
  2. each timed `[Wait]`: 7 parts of about a sentence (`pause`);
  3. each line: about 20 pieces, which breaks sentences mid-phrase (`line`).

  The owner heard all three on 2026-12-09 and chose **option 2, `pause`**, "for now". It is the default. The other two stay available through `StorySplit`, for players who prefer them. Every picture change follows a `[Wait]`, so option 2's parts also start with their pictures. Describing the pictures is for cutscene audio description, a later milestone.
## Open questions

- Whether to announce the speaker or box position of dialogue (the game has no speaker variable).
- Whether menu items should say "n of m".
- Verbosity levels: which hints to drop at "low".
- **Future fix, noted 2026-12-09: dialogue during replays.** A replay advances pages faster than speech can read them, so most pages are cut off by the next one ("A new dialogue page interrupts", above; `docs/TESTING.md`, "Replays"). One option is to queue pages instead of interrupting while a replay runs. The mod can't yet tell that a replay is running, because the replay state is private to `src/zelda_rtl.c` (`state_recorder`). So this needs a small upstream accessor, listed in `docs/UPSTREAM_PATCHES.md`.
