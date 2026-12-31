# Which main artwork set each room is seen with, as a list for rooms.c: dungeons by the game's own map, caves and houses by entrances
# and doors. Run it from the repo's root: python -I tools/artwork/themes.py LAYOUT > LIST (LAYOUT: what rooms.c prints in mode layout).
import glob, re, sys, collections, yaml
rooms = {}
for f in glob.glob('assets/dungeon/dungeon-*.yaml'):
    rooms[int(re.search(r'-(\d+)\.yaml', f).group(1))] = yaml.safe_load(open(f, encoding='utf8'))
out = {}; why = {}
ents = {r: d.get('Entrances') or [] for r, d in rooms.items()}
for r, es in ents.items():
    s = sorted({(e['blockset'], str(e['palace'])) for e in es})
    if s: out[r] = [next(e['entrance_index'] for e in es if (e['blockset'], str(e['palace'])) == k) for k in s]; why[r] = 'entrance'
pal = collections.defaultdict(set)
for l in open(sys.argv[1]):
    m = re.match(r'palace\s+(\d+) x:(.*)', l)
    if m: pal[int(m[1])] |= {int(x, 16) for x in m[2].split()}
for a, b in ((137, 169), (167, 119), (79, 190)):
    for p in pal:
        if b in pal[p]: pal[p].add(a)
for p, rs in sorted(pal.items()):
    c = collections.Counter(out[r][0] for r in rs if r in out and why[r] == 'entrance' and str(ents[r][0]['palace']) != 'None')
    print('palace', p, len(rs), 'rooms', sorted({(e['blockset'], str(e['palace'])) for r in rs for e in ents[r]}), file=sys.stderr)
    if not c: continue
    for r in rs:
        if r not in out: out[r] = [c.most_common(1)[0][0]]; why[r] = 'palace'
STEP = {0: -16, 1: 16, 2: -1, 3: 1}; OPP = {0: 1, 1: 0, 2: 3, 3: 2}
doors = {r: {x['dir'] for k, v in d.items() if k.endswith('doors') and v for x in v} for r, d in rooms.items()}
def things(r): return [int(o['n'].split('-')[0], 16) for k, v in rooms[r].items() if k.startswith('Layer') and isinstance(v, list) for o in v if 'n' in o]
def has(r, *spans): return any(a <= t <= b for t in things(r) for a, b in spans)
for rnd in range(2):
    todo = collections.deque(out)
    while todo:
        r = todo.popleft(); ns = []
        for x in doors[r]:
            n = r + STEP[x]
            if n in rooms and n >> 8 == r >> 8 and OPP[x] in doors[n]: ns.append(n)
        if rnd:
            h = rooms[r]['Header']
            if has(r, (0x12d, 0x12f), (0x138, 0x13b), (0xf9e, 0xfa1), (0xfa6, 0xfa9)): ns += [r & 0x100 | h['stair%d_dest' % i][0] for i in range(4) if h['stair%d_dest' % i][0]]
            if h['hole0_dest'][0] and has(r, (0xa4, 0xa4)): ns.append(r & 0x100 | h['hole0_dest'][0])
        for n in ns:
            if n in rooms and n not in out and things(n): out[n] = out[r][:1]; why[n] = ('doors', 'links')[rnd]; todo.append(n)
print(collections.Counter(why.values()), 'none, with things:', [(hex(r), len(things(r))) for r in sorted(rooms) if r not in out and things(r)], 'none, empty:', sum(r not in out and not things(r) for r in rooms), file=sys.stderr)
print('two themes:', {hex(r): v for r, v in out.items() if len(v) > 1}, file=sys.stderr)
print('by links:', [hex(r) for r in out if why[r] == 'links'], file=sys.stderr)
for r in sorted(out):
    for e in out[r]: print(r, e)
