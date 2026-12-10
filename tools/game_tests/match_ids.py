# Maps each spoken line of access_speech.log (a line range) to its dialogue message id and page,
# using a --access-dump-dialogue file. Prints ids, page numbers, times and mode notes only:
# never the text of a game message. Lines that match no message are shown only if they look like
# the mod's own words (item menu, game over and so on); otherwise only their word count.
# Usage: python -I tools/game_tests/match_ids.py dump.txt access_speech.log first_line last_line [label]
import re, sys

dump_path, log_path = sys.argv[1], sys.argv[2]
first, last = int(sys.argv[3]), int(sys.argv[4])
label = sys.argv[5] if len(sys.argv) > 5 else ''

def norm(s):
    s = s.lower()
    s = re.sub(r"[^a-z0-9]+", " ", s)
    return s.strip()

pages = []          # (id, page index, page count, normalized text, regex or None, is last page of a choice)
for line in open(dump_path, encoding='utf-8'):
    m = re.match(r'(\d+):(.*)$', line.rstrip('\n'))
    if not m:
        continue
    mid, rest = int(m.group(1)), m.group(2)
    is_choice = '{choice}' in rest
    rest = re.sub(r'\s*\{[^}]*\}', '', rest)
    parts = [p.strip() for p in rest.split(' | ')] if rest.strip() else []
    for i, p in enumerate(parts):
        n = norm(p)
        if not n:
            continue
        rx = None
        if 'player' in n.split() or re.search(r'\d', n):
            toks = []
            for tok in n.split():
                if tok == 'player':
                    toks.append(r'[a-z0-9 ]{0,12}?')
                else:
                    toks.append(re.sub(r'\d+', r'\\d+', re.escape(tok)))
            rx = re.compile('^' + ' ?'.join(toks) + '$')
        pages.append((mid, i, len(parts), n, rx, is_choice and i == len(parts) - 1))

exact = {}
for e in pages:
    exact.setdefault(e[3], []).append(e)

def subseq(small, big):
    it = iter(big)
    return all(t in it for t in small)

MOD = re.compile(r'^(Items\.|Game over|Sword \d|No sword|X button|L button|R button|Moved to|Up and down|'
                 r'Empty|.* bottle( \d of \d)?$|Not assigned|Save|Continue|Hookshot|Bomb|Lamp|Boomerang|Blue Boomerang|Red Boomerang|Bow|Magic|Fire Rod|Ice Rod|Book of Mudora|Bug-Catching Net|Cane of|Pegasus|Shovel|Flute|Mushroom|Bombos|Ether|Quake)')

lines = open(log_path, encoding='utf-8').read().split('\n')
prev = None   # (id, page)
seq = []      # message ids in order (first page seen)
print(f'== {label} log lines {first}-{last}')
for ln in range(first, min(last, len(lines)) + 1):
    raw = lines[ln - 1]
    if not raw.strip() or raw.startswith('---'):
        continue
    t = raw[:8]
    body = re.sub(r'^\d\d:\d\d:\d\d\s+', '', raw)
    if body.startswith('# '):
        if body.startswith('# mode') or 'write guard' in body or 'replay' in body.lower():
            print(f'{ln:6} {t}  NOTE {body[2:80]}')
        continue
    n = norm(body)
    cands = list(exact.get(n, []))
    how = 'exact'
    if not cands:
        cands = [e for e in pages if e[4] is not None and e[4].match(n)]
        how = 'wild'
    if not cands:
        toks = n.split()
        if len(toks) >= 4:
            cands = [e for e in pages if e[5] and subseq(toks, e[3].split()) and len(toks) >= 0.5 * len(e[3].split())]
            how = 'choice'
    if not cands:
        if MOD.match(body):
            print(f'{ln:6} {t}  MOD  {body[:100]}')
        else:
            print(f'{ln:6} {t}  ???  ({len(n.split())} words)')
        prev = None
        continue
    pick = None
    if prev:
        for e in cands:
            if e[0] == prev[0] and e[1] == prev[1] + 1:
                pick = e
    if pick is None:
        firsts = [e for e in cands if e[1] == 0]
        pick = (firsts or cands)[0]
    ids = sorted({e[0] for e in cands})
    alt = '' if len(ids) == 1 else '  also ' + ','.join(f'0x{i:X}' for i in ids if i != pick[0])
    print(f'{ln:6} {t}  0x{pick[0]:03X} page {pick[1]+1}/{pick[2]} ({how}){alt}')
    if pick[1] == 0 or not prev or prev[0] != pick[0]:
        seq.append(pick[0])
    prev = (pick[0], pick[1])
print('sequence:', ' '.join(f'0x{i:X}' for i in seq))
