# Reads chapters.txt (line ranges) and access_speech.log, and reports per chapter, from the
# diagnostic notes only: message ids in order, and each change of bottles, sword, shield, mail,
# heart pieces, pendants and crystals with the messages around it. Also checks that the line
# spoken after each "diag message" note is page 1 of that message (via the dump), ids only.
# Usage: python -I tools/game_tests/diag_analyze.py dump.txt access_speech.log chapters.txt
import re, sys
dump_path, log_path, ch_path = sys.argv[1:4]

def norm(s):
    return re.sub(r'[^a-z0-9]+', ' ', s.lower()).strip()

first_pages = {}
for line in open(dump_path, encoding='utf-8'):
    m = re.match(r'(\d+):(.*)$', line.rstrip('\n'))
    if m:
        rest = re.sub(r'\s*\{[^}]*\}', '', m.group(2))
        first_pages[int(m.group(1))] = norm(rest.split(' | ')[0])

def page1_matches(mid, spoken):
    p = first_pages.get(mid, '')
    n = norm(spoken)
    if n == p:
        return True
    toks = []
    for tok in p.split():
        toks.append(r'[a-z0-9 ]{0,12}?' if tok == 'player' else re.sub(r'\d+', r'\\d+', re.escape(tok)))
    if re.match('^' + ' ?'.join(toks) + '$', n):
        return True
    it = iter(p.split())   # choice question: the spoken words are a subsequence of the page
    nt = n.split()
    return len(nt) >= 3 and all(t in it for t in nt)

lines = open(log_path, encoding='utf-8').read().split('\n')
chapters = []
for l in open(ch_path, encoding='utf-8-sig'):
    m = re.search(r'chapter (\d+) : lines (\d+)-(\d+), (\d+) s, ([^,]+)', l)
    if m:
        chapters.append((int(m.group(1)), int(m.group(2)), int(m.group(3)), m.group(4), m.group(5)))

FIELDS = ['bottles', 'sword', 'shield', 'mail', 'hp', 'pend', 'cry', 'bidx']
for ch, a, b, secs, outcome in chapters:
    print(f'=== chapter {ch}: {secs} s, {outcome}')
    msgs = []          # (index in log, id, module, room)
    events = []
    prev = None
    pending = None     # message id waiting for its spoken page 1
    checked = bad = 0
    bad_ids = []
    for ln in range(a, b + 1):
        raw = lines[ln - 1] if ln - 1 < len(lines) else ''
        body = re.sub(r'^\d\d:\d\d:\d\d\s+', '', raw)
        m = re.match(r'# diag message 0x([0-9A-F]+) state (\d+) module 0x([0-9A-F]+) room 0x([0-9A-F]+)', body)
        if m:
            mid, st = int(m.group(1), 16), int(m.group(2))
            if st != 3:
                msgs.append((ln, mid, m.group(3), m.group(4)))
                pending = mid
            continue
        m = re.match(r'# diag state bottles (\d+) (\d+) (\d+) (\d+) sword (\d+) shield (\d+) mail (\d+) hp (\d+) pend 0x(\w+) cry 0x(\w+) bidx (\d+) room 0x(\w+)', body)
        if m:
            cur = {'bottles': ' '.join(m.group(i) for i in range(1, 5)), 'sword': m.group(5), 'shield': m.group(6),
                   'mail': m.group(7), 'hp': m.group(8), 'pend': m.group(9), 'cry': m.group(10), 'bidx': m.group(11)}
            if prev is None:
                print('  start:', ', '.join(f'{k} {cur[k]}' for k in FIELDS))
            else:
                ch_ = [f'{k} {prev[k]} -> {cur[k]}' for k in FIELDS if prev[k] != cur[k] and k != 'bidx']
                if ch_:
                    events.append((ln, len(msgs), '; '.join(ch_), m.group(12)))
            prev = cur
            continue
        if body.startswith('#') or not body.strip() or raw.startswith('---'):
            continue
        if pending is not None:
            checked += 1
            if not page1_matches(pending, body):
                bad += 1
                bad_ids.append(pending)
            pending = None
    print('  end:  ', ', '.join(f'{k} {prev[k]}' for k in FIELDS) if prev else '  (no state)')
    print(f'  messages ({len(msgs)}):', ' '.join(f'{x[1]:X}' for x in msgs))
    for ln, k, what, room in events:
        before = ' '.join(f'{x[1]:X}' for x in msgs[max(0, k - 2):k])
        after = ' '.join(f'{x[1]:X}' for x in msgs[k:k + 3])
        print(f'  line {ln} room {room}: {what}  | before: {before} | after: {after}')
    print(f'  spoken page 1 checked {checked}, not matching {bad}' + (f' ids {[hex(i) for i in bad_ids]}' if bad else ''))
