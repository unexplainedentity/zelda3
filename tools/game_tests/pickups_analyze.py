"""Pairs each pickup the mod spoke with the counter gain the game made for it.

python -I tools/game_tests/pickups_analyze.py access_speech.log <first line> [<last line>]

Reads the speech log of a run with a diagnostic build that has diag_extra_counters.py's notes
("# diag gain rupees +1", "# diag gone 0xD9" and so on). Each pickup in a spoken line ("Green
rupee", "Small key, Heart", ...) must match one of:
  - an unused "gone" note for its sprite type in the same frame (the notes since the previous
    spoken line): the item left its sprite slot as it was picked up;
  - an unused "diag receive" note for the item, from diag_extra_receive.py (chest items);
  - an unused gain note near it (before, or just after for items whose amount is added after
    the moment their message would show, such as 300 rupees from a giver): Green rupee =
rupees +1, 3 bombs = bombs +1 to +3 (a filler drains a little in the same frame), Small key =
keys +1, Heart Container = capacity +8, and so on. Reports, per pickup string, how many were
spoken and how many matched, then the gains no spoken pickup used (some are expected: shop
purchases, chests with a message, potions, keys restored on entering a dungeon).

It also checks the other way: a pickup sprite leaving its slot with a matching counter gain
before the next spoken line or mode change, but no pickup line, is reported as a possible missed
pickup. A mode change (a new room or screen) clears every sprite, so it ends that window.

Prints only the mod's pickup words and diagnostic notes, never game text. Exit code 1 if any
spoken pickup had no match, or any pickup looks missed.
"""
import re
import sys
from collections import Counter

ITEM = (r'Heart Container|Heart|Green rupee|Blue rupee|Red rupee|\d+ rupees|\d+ bombs?|\d+ arrows?|'
        r'Small magic jar|Large magic jar|Faerie|Small key')
LINE = re.compile(r'^(%s)(, (%s))*$' % (ITEM, ITEM))
GAIN = re.compile(r'^diag gain (\w+) \+(\d+)$')
LOOKBACK = 400   # log lines; a chest's rupees are added some frames before its line
LOOKAHEAD = 6    # log lines; some givers add the amount just after the line
SPRITE = {'Heart': 0xD8, 'Green rupee': 0xD9, 'Blue rupee': 0xDA, 'Red rupee': 0xDB,
          '1 bomb': 0xDC, '4 bombs': 0xDD, '8 bombs': 0xDE, 'Small magic jar': 0xDF,
          'Large magic jar': 0xE0, '10 arrows': (0xE1, 0xE2), 'Faerie': 0xE3, 'Small key': 0xE4}
GONE = re.compile(r'^diag gone 0x([0-9A-F]{2})$')
# Items received (diag_extra_receive.py: "# diag receive 0x43 room 0x06A", when the game's
# link_receiveitem_index is set): the chest items pickups.c speaks, and their words.
RECEIVE = re.compile(r'^diag receive 0x([0-9A-F]{2}) ')
RECEIPT_WORDS = {0x24: 'Small key', 0x27: '1 bomb', 0x28: '3 bombs', 0x31: '10 bombs', 0x34: 'Green rupee',
                 0x35: 'Blue rupee', 0x36: 'Red rupee', 0x3E: 'Heart Container', 0x40: '100 rupees',
                 0x41: '50 rupees', 0x42: 'Heart', 0x43: '1 arrow', 0x44: '10 arrows', 0x45: 'Small magic jar',
                 0x46: '300 rupees', 0x47: '20 rupees'}
GAIN_FOR = {0xD8: 'hearts', 0xD9: 'rupees', 0xDA: 'rupees', 0xDB: 'rupees', 0xDC: 'bombs', 0xDD: 'bombs',
            0xDE: 'bombs', 0xDF: 'magic', 0xE0: 'magic', 0xE1: 'arrows', 0xE2: 'arrows', 0xE3: 'hearts',
            0xE4: 'keys'}


def sprite_types(item):
    t = SPRITE.get(item)
    if t is None and re.match(r'\d+ arrows?$', item):
        t = 0xE1
    return () if t is None else (t if isinstance(t, tuple) else (t,))


def expected(item):
    """(counter, lowest gain, highest gain) for one pickup word."""
    m = re.match(r'(\d+) (rupees|bombs?|arrows?)$', item)
    if m:
        n, what = int(m.group(1)), m.group(2)
        if what == 'rupees':
            return 'rupees', n, n
        return ('bombs' if what.startswith('bomb') else 'arrows'), max(1, n - 2), n
    return {
        'Green rupee': ('rupees', 1, 1), 'Blue rupee': ('rupees', 5, 5), 'Red rupee': ('rupees', 20, 20),
        # Hearts drain 8 at a time in the same frame (src/hud.c, link_hearts_filler -= 8), and not at
        # all at full health. A fairy can appear on Link and be taken in one frame, when an enemy
        # turns into one (Sprite_GiveDamage, damage 249), so its only trace is the hearts gain.
        'Heart': ('hearts', 8, 8), 'Faerie': ('hearts', 48, 56), 'Small key': ('keys', 1, 1),
        'Small magic jar': ('magic', 14, 16), 'Large magic jar': ('magic', 1, 128),
        'Heart Container': ('capacity', 8, 8),
    }[item]


def main():
    log, first = sys.argv[1], int(sys.argv[2])
    last = int(sys.argv[3]) if len(sys.argv) > 3 else None
    lines = open(log, encoding='utf-8', errors='replace').read().splitlines()
    lines = lines[first:last]
    texts = [re.sub(r'^\d\d:\d\d:\d\d\s+', '', raw) for raw in lines]
    gains = []        # [index, counter, amount, used], all of them, so a line can look ahead
    receipts = []     # [index, words, used]
    for i, text in enumerate(texts):
        g = GAIN.match(text[2:]) if text.startswith('# ') else None
        if g:
            gains.append([i, g.group(1), int(g.group(2)), False])
        r = RECEIVE.match(text[2:]) if text.startswith('# ') else None
        if r and int(r.group(1), 16) in RECEIPT_WORDS:
            receipts.append([i, RECEIPT_WORDS[int(r.group(1), 16)], False])
    spoken, by_gone, by_receipt, by_gain = Counter(), Counter(), Counter(), Counter()
    misses, missed = [], []
    # The notes since the last spoken line or mode change: gone notes as [type, used], gain
    # notes as (counter, amount).
    gone, window_gains = [], []

    def close_window(items=(), at=None):
        # A pickup sprite left its slot, nothing spoken used it, and its counter gained more
        # than the spoken pickups account for: possibly a pickup the mod didn't speak.
        # diag_extra_counters.py notes a frame's gains before its "gone" notes, so order is ignored.
        used = Counter(expected(item)[0] for item in items)
        gained = Counter(c for c, _ in window_gains)
        left = Counter(GAIN_FOR[t] for t, u in gone if not u and t in GAIN_FOR)
        for counter, n in left.items():
            extra = gained[counter] - used[counter]
            missed.extend([(counter, at)] * max(0, min(n, extra)))
        # Rupee floors (Dungeon_DeleteRupeeTile) add 5 rupees with no sprite at all: count the
        # +5 gains against the blue rupees spoken, less any blue rupee sprites already flagged.
        floor = (sum(1 for c, a in window_gains if c == 'rupees' and a == 5)
                 - sum(1 for item in items if item == 'Blue rupee')
                 - sum(1 for t, u in gone if not u and t == 0xDA))
        missed.extend([('rupees +5 with no sprite (rupee floor?)', at)] * max(0, floor))
        gone.clear()
        window_gains.clear()

    for i, text in enumerate(texts):
        if text.startswith('# '):
            g = GONE.match(text[2:])
            if g:
                gone.append([int(g.group(1), 16), False])
            elif GAIN.match(text[2:]):
                g = GAIN.match(text[2:])
                window_gains.append((g.group(1), int(g.group(2))))
            elif text.startswith('# mode '):
                close_window(at=first + i + 1)    # a new room or screen clears every sprite
            continue
        if not LINE.match(text):
            close_window(at=first + i + 1)        # dialogue or another of the mod's lines
            continue
        items = text.split(', ')
        for item in items:
            spoken[item] += 1
            hit = next((g for g in gone if not g[1] and g[0] in sprite_types(item)), None)
            if hit:
                hit[1] = True
                by_gone[item] += 1
                continue
            hit = next((r for r in reversed(receipts) if not r[2] and i - LOOKBACK <= r[0] <= i and r[1] == item), None)
            if hit:
                hit[2] = True
                by_receipt[item] += 1
                continue
            counter, lo, hi = expected(item)
            hit = next((g for g in reversed(gains) if not g[3] and i - LOOKBACK <= g[0] <= i + LOOKAHEAD
                        and g[1] == counter and lo <= g[2] <= hi), None)
            if hit:
                hit[3] = True
                by_gain[item] += 1
            else:
                misses.append((first + i + 1, item))
        close_window(items, at=first + i + 1)
    close_window(at=first + len(texts))
    print('Pickups spoken: item left its slot / item received / counter gain / spoken')
    for item in sorted(spoken):
        print('  %-18s %3d / %3d / %3d / %3d' % (item, by_gone[item], by_receipt[item], by_gain[item], spoken[item]))
    total = sum(by_gone.values()) + sum(by_receipt.values()) + sum(by_gain.values())
    print('Total: %d of %d matched (%d by the item leaving its slot, %d by the item received, %d by a counter gain)'
          % (total, sum(spoken.values()), sum(by_gone.values()), sum(by_receipt.values()), sum(by_gain.values())))
    for line_no, item in misses:
        print('  no match: %s (log line %d)' % (item, line_no))
    print('Possible missed pickups, by counter (a pickup sprite left with an unexplained gain): %s'
          % (', '.join('%s x%d' % kv for kv in sorted(Counter(c for c, _ in missed).items())) or 'none'))
    for counter, at in missed:
        print('  possible miss: %s, in the notes before log line %d' % (counter, at))
    unused = Counter('%s +%d' % (g[1], g[2]) for g in gains if not g[3])
    print('Gains no spoken pickup used (expected: pickups matched by their sprite instead, shop purchases, '
          'chests with a message, potions, keys restored on entering a dungeon):',
          ', '.join('%s x%d' % kv for kv in sorted(unused.items())) or 'none')
    return 1 if misses or missed else 0


if __name__ == '__main__':
    sys.exit(main())
