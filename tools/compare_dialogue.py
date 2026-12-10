"""Checks the mod's C dialogue decoder against the Python extractor's output.

Usage (from the repo root, after building):
    build\\Release\\zelda3.exe --access-dump-dialogue access_dialogue_dump.txt
    python -I tools/compare_dialogue.py assets/dialogue.txt access_dialogue_dump.txt

assets/dialogue.txt is written by `assets/restool.py --extract-from-rom`. It turns
each line of it into the text the mod should speak, applying the rules in
docs/SPEECH_RULES.md and docs/TEXT_SYSTEM.md the same way src/access/text_decode.c
does, and compares that with the C dump.

It prints only message ids, counts and lengths, never game text, so its output
can be pasted into issues. Both input files contain game text: never commit them.
"""
import re
import sys

GLYPH_WORDS = {
    'Up': 'up', 'Down': 'down', 'Left': 'left', 'Right': 'right',
    'A': 'A', 'B': 'B', 'X': 'X', 'Y': 'Y',
    '1HeartL': 'quarter heart', '2HeartL': 'half heart',
    '3HeartL': 'three-quarter heart', '4HeartL': 'full heart',
    'LinkL': 'Link',
}
# Right halves are silent when they follow their left half.
# Right halves: silent after one of their left halves. The half heart is drawn [2HeartL][1HeartR]
# (message 0x156), so 1HeartR is silent after 2HeartL too.
PAIRED = {'1HeartR': (('1HeartL', '2HeartL'), 'quarter heart'), '3HeartR': (('3HeartL',), 'three-quarter heart'),
          '4HeartR': (('4HeartL',), 'full heart'), 'LinkR': (('LinkL',), 'Link')}
HYLIAN = {'Ankh', 'Waves', 'Snake'}
LINE_BREAKS = {'1', '2', '3', 'Scroll'}
CHOICES = {'Choose', 'Choose2', 'Choose3', 'Selchg', 'Item'}

TOKEN = re.compile(r'\[([^\]]+)\]|(.)', re.S)


def tidy(s):
    return re.sub(r' +', ' ', s).strip()


def expected(body):
    body = body.replace('[Name]', 'PLAYER')
    body = re.sub(r'\[Number \d+\]', '0', body)
    pages, lines = [], []          # lines: (page, text, selected, wait, pic)
    page, cur, selected, prev = 0, '', False, None
    waits = 0                      # timed [Wait]s passed (self-advancing text)
    pics, text_since_pic = 0, False  # picture changes passed; a letter since the last [NextPic]
    choice = False
    hylian_said = False            # "ancient text" is said once per message

    def finish():
        nonlocal cur, selected, prev
        t = tidy(cur)
        if t or selected:
            lines.append((page, t, selected, waits, pics))
        cur, selected, prev = '', False, None

    for m in TOKEN.finditer(body):
        tok, ch = m.group(1), m.group(2)
        if ch is not None:
            if ch == '>':
                selected = True
            else:
                cur += ch
                text_since_pic = True
            prev = ch
            continue
        name = tok.split(' ')[0]
        if name in LINE_BREAKS:
            finish()
        elif name == 'Waitkey':
            finish()
            page += 1
        elif name == 'Wait':
            finish()
            waits += 1
        elif name == 'NextPic':
            # A fade; a run of them with no text between is one picture change.
            finish()
            if pics == 0 or text_since_pic:
                pics += 1
            text_since_pic = False
        elif name in CHOICES:
            choice = True
        elif name == '...':
            cur += '...'
            prev = name
            text_since_pic = True
        elif name in HYLIAN:
            if not hylian_said:
                cur += ' ancient text '
            hylian_said = True
            prev = name
            text_since_pic = True
        elif name in PAIRED:
            lefts, word = PAIRED[name]
            if prev not in lefts:
                cur += ' ' + word + ' '
            prev = name
            text_since_pic = True
        elif name in GLYPH_WORDS:
            cur += ' ' + GLYPH_WORDS[name] + ' '
            prev = name
            text_since_pic = True
        # anything else (Speed, Sound, Window, Position, Color, ScrollSpd) is silent
    finish()
    out = []
    npages = max((ln[0] for ln in lines), default=-1) + 1
    for p in range(npages):
        out.append(' '.join(ln[1] for ln in lines if ln[0] == p and ln[1]))
    s = ' |'.join(' ' + x for x in out)
    if choice:
        s += ' {choice}'
    sel = [i for i, ln in enumerate(lines) if ln[2]]
    if sel:
        s += ' {selected %d}' % sel[0]
    # Byte length of each part of self-advancing text, as the C decoder reports it.
    for name, count, field in (('parts', waits, 3), ('pics', pics, 4)):
        if count:
            lens = [len(' '.join(ln[1] for ln in lines if ln[field] == k and ln[1]).encode('utf-8'))
                    for k in range(count + 1)]
            s += ' {%s %s}' % (name, ' '.join(str(n) for n in lens))
    return s


def main():
    if len(sys.argv) != 3:
        print(__doc__)
        return 2
    with open(sys.argv[1], encoding='utf-8') as f:
        ref = [l.rstrip('\n') for l in f if l.strip()]
    with open(sys.argv[2], encoding='utf-8') as f:
        dump = [l.rstrip('\n') for l in f if l.strip()]
    print(f'reference messages: {len(ref)}, dump messages: {len(dump)}')
    got = {}
    for l in dump:
        i, _, rest = l.partition(':')
        got[int(i)] = rest
    bad = 0
    for l in ref:
        n, _, body = l.partition(': ')
        mid = int(n) - 1
        exp = expected(body)
        have = got.get(mid)
        if have != exp:
            bad += 1
            if bad <= 25:
                if have is None:
                    print(f'message {mid}: missing from dump')
                else:
                    k = next((j for j in range(min(len(have), len(exp))) if have[j] != exp[j]),
                             min(len(have), len(exp)))
                    print(f'message {mid}: differs at char {k} (expected length {len(exp)}, got {len(have)})')
    print(f'{len(ref) - bad} of {len(ref)} messages match')
    return 1 if bad else 0


if __name__ == '__main__':
    sys.exit(main())
