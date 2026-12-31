"""What rooms.c noted, as things, and what they are called. README.md tells the whole way.

  python -I tools/artwork/artwork.py things ROOMS.txt      every kind of thing: number, label, how many, artwork sets, how many solid
  python -I tools/artwork/artwork.py panels ROOMS.txt DIR  one large picture for each kind and set: in its room, and alone. No words on it
  python -I tools/artwork/artwork.py table ROOMS.txt       writes src/access/artwork_table.h
  python -I tools/artwork/artwork.py names ROOMS.txt       how surely a drawn tile tells its thing

ROOMS.txt is what "run.ps1 rooms" printed; its pictures and notes are in the folder out beside it, with those of mode opened. Run it from the repo's root.
"""
import collections, os, re, sys
from multiprocessing import Pool
import numpy as np

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'assets'))

# The owner's words (docs/ARTWORK_NAMES.md), by the thing's number. The same words stand in src/access/artwork.c.
NAMES = {
    'Railing': (0x22, 0x69, 0x5f, 0x8a, 0x2f, 0x30, 0x6c, 0x6d), 'Low wall': (0x5d, 0x88), 'Block': (0x5e, 0x89, 0x134, 0x3000), 'Large block': (0xfac,),
    'Blue block': (0x92, 0xb8), 'Orange block': (0x93, 0xb9), 'Peg': (0xf96,), 'Torch': (0x3d, 0x87, 0x120, 0x3001), 'Knight statue': (0x38, 0x11d),
    'Stone face': (0xfe4,), 'Golden stand': (0xfe5,), 'Pillar': (0x39, 0x75), 'Hollow statue': (0x11c,), 'Stone head': (0xf80, 0xf81, 0xf82),
    'Grating': (0xfec, 0xfed, 0xfee, 0xfef), 'Pipe opening': (0xfba, 0xfbb, 0xfbc, 0xfbd), 'Hole in the wall': (0xf90, 0xf91), 'Barred gate': (0xf97,),
    'Platform': (0xc1, 0xdc), 'Golden altar': (0xfad,), 'Green altar': (0x13f,), 'Ice crystal': (0xf95,), 'Rock mound': (0xff2,), 'Table': (0x123, 0xfda),
    'Stool': (0x127, 0x3c), 'Counter': (0x4c, 0x8f, 0xfd8, 0xfd9, 0xfdf), 'Shelf': (0x4f,), 'Bookshelf': (0xfdc,), 'Barrel': (0x121,), 'Bed': (0x128,),
    'Fireplace': (0x129,), 'Stove': (0xfdd,), 'Water trough': (0xfdb, 0xfcd), 'Cage': (0xfde,), 'Tool rack': (0xfcb,), 'Furnace': (0xfcc,), 'Anvil': (0xfce,),
    'Stairs': (0x21, 0x12d, 0x12e, 0x131, 0x132, 0x133, 0xf9c, 0xf9d, 0xfb3), 'Ladder': (0x135,), 'Dam': (0x137,),
    'Chest': (0xfb1,), 'Red curtain': (0xb5,), 'Crystal ball table': (0xfd4,), 'Pew': (0x13e,)}
# Things whose picture depends on the artwork set.
BY_SET = {0xdd: {6: 'Rock pile', 7: 'White pedestal', 17: 'Stump table', None: 'Table'},
          0xfeb: {5: 'One-eyed statue', 7: 'One-eyed statue', 12: 'One-eyed statue', 8: 'Tongue statue', 11: 'Tongue statue', 13: 'Tongue statue', 10: 'Turtle statue', 14: 'Beast statue'},
          0x124: {0: 'Throne', 6: 'Fountain', 7: 'One-eyed statue'}}
# Walls, ceilings, and what is on a wall: nothing but "Wall" is said of them for now.
WALL = {*range(0x00, 0x07), *range(0x09, 0x21), 0x36, 0x3a, 0x3b, 0x3e, 0x4b, 0x51, 0x52, 0x55, 0x56, 0x60, 0x61, 0x62, 0x63, 0x64, 0x65, 0x66, 0x73, 0x74, 0x76, 0x77,
        0x78, 0x7b, 0x7f, *range(0x80, 0x87), 0x90, 0x91, *range(0xa0, 0xa4), *range(0xa5, 0xad), 0xb6, 0xb7, 0xc0, *range(0x100, 0x11c), 0x12a, 0x13c,
        0xc9, 0xd9, 0x138, 0x139, 0x13b, 0xf9e, 0xf9f, 0xfa0, 0xfa1, 0xfa9, 0xfae, 0xff4, *range(0x2000, 0x2100),  # edges of pools, frames of doors
        0xfe0, 0xfe1, 0xfe7, 0xfe8, 0xfe9, 0xfea, 0xff0, 0xff6, 0xff7, 0xff9}
CHESTS = (0xf99, 0xfb1, 0xff5)
BY_ID = {i: name for name, ids in NAMES.items() for i in ids}
# 0x66: blue and orange blocks lying flat, as they stop him once the switch has raised them.
SOLID = np.isin(np.arange(256), [1, 2, 3, 4, 0x26, 0x27, 0x43, 0x46, 0x66, 0x67, *range(0x10, 0x14), *range(0x18, 0x1c), *range(0x6c, 0x80)])


def name(thing, which, x=0, y=0, box=None):
    """The word for a tile of a thing, 'Wall', or None. x, y: the tile, box: where the thing's tiles are."""
    if thing == 0xfad and not (3 <= x - box[0] <= 10 and 5 <= y - box[1] <= 9):
        return 'Platform'  # the floor's edge round the altar is drawn with it
    if thing in BY_SET:
        return BY_SET[thing].get(which, BY_SET[thing].get(None))
    return BY_ID.get(thing) or ('Wall' if thing in WALL else None)


def label(i):
    import tables
    if i >= 0x3000: return {0x3000: 'movable block', 0x3001: 'torch that can be lit'}[i]
    if i >= 0x2000: return 'door %02X' % (i & 255)
    return tables.kType1Names[i - 0xf80] if i >= 0xf80 else tables.kType2Names[i - 0x100] if i >= 0x100 else tables.kType0Names[i]


def rooms(path):
    folder = os.path.join(os.path.dirname(os.path.abspath(path)), 'out')
    return [(int(m[1], 16), int(m[2]), int(m[3]), folder) for m in re.finditer(r'ROOM (\w+) entrance \w+ theme (\d+) (\d+)', open(path).read())]


def read(row, how='r'):
    room, main, which, folder = row
    b = open(os.path.join(folder, '%s%03X_%02d.bin' % (how, room, main)), 'rb').read()
    part = lambda kind, at: np.frombuffer(b, kind, 8192, at).reshape(2, 64, 64)
    return part('<u2', 0), part('<u2', 16384), part('<u2', 32768) & 0x3ff, part('u1', 49152)


def things_of(row):
    """Every thing of a room: (number, set, room, main set, box, tiles, solid tiles)."""
    ids, numbers, _, kinds = read(row)
    layer, y, x = np.nonzero(numbers)
    found = collections.defaultdict(list)
    for l, r, c in zip(layer.tolist(), y.tolist(), x.tolist()):
        found[int(numbers[l, r, c])].append((l, r, c))
    return [(int(ids[p[0]]), row[2], row[0], row[1], (min(q[2] for q in p), min(q[1] for q in p), max(q[2] for q in p) + 1, max(q[1] for q in p) + 1), len(p),
             sum(bool(SOLID[kinds[q]]) for q in p)) for p in found.values()]


def tiles_of(row):
    """How often each solid tile belongs to each name: {(set, tile): {name: times}}."""
    ids, numbers, tiles, kinds = read(row)
    boxes = {}
    for n in np.unique(numbers[ids == 0xfad]).tolist():
        _, y, x = np.nonzero(numbers == n)
        boxes[n] = (int(x.min()), int(y.min()))
    out = collections.defaultdict(collections.Counter)
    for l, y, x in np.argwhere(SOLID[kinds] & (numbers > 0)).tolist():
        out[(row[2], int(tiles[l, y, x]))][name(int(ids[l, y, x]), row[2], x, y, boxes.get(int(numbers[l, y, x])))] += 1
    # Chests are named by the list while they are closed. Opened, they are only something solid.
    ids, _, tiles, kinds = read(row, 'o')
    for l, y, x in np.argwhere(SOLID[kinds] & np.isin(ids, CHESTS)).tolist():
        out[(row[2], int(tiles[l, y, x]))]['Open chest'] += 1
    return dict(out)


def every(work, rows):
    with Pool(max(1, min(8, (os.cpu_count() or 2) - 2))) as pool:
        return pool.map(work, rows, chunksize=8)


def keys(rows):
    total = collections.defaultdict(collections.Counter)
    for part in every(tiles_of, rows):
        for key, count in part.items():
            total[key].update(count)
    return total


def table(rows):
    best = {}
    for (which, tile), count in keys(rows).items():
        first = count.most_common(1)[0][0]
        if {'Red curtain', 'Crystal ball table'} <= set(count): first = 'Red curtain'  # the fortune teller's drapes are part of the table
        if first: best[(which, tile)] = first
    runs = []
    for (which, tile), word in sorted(best.items()):
        if runs and runs[-1][0] == which and runs[-1][3] == word and runs[-1][1] + runs[-1][2] == tile: runs[-1][2] += 1
        else: runs.append([which, tile, 1, word])
    const = lambda w: 'kArt_' + ''.join(p.capitalize() for p in re.split(r'[ -]', w))
    lines, line = [], ' '
    for which, tile, many, word in runs:
        item = ' {%d,%s,0x%03x,%d},' % (which, const(word), tile, many)
        if len(line) + len(item) > 128: lines.append(line); line = ' '
        line += item
    lines.append(line)
    path = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'src', 'access', 'artwork_table.h')
    with open(path, 'w', newline='\n') as f:
        f.write('// Which thing each solid background tile indoors belongs to: the room\'s artwork set (aux_tile_theme_index), the thing, the first\n'
                '// tile and how many in a row. Made by tools/artwork/artwork.py from all 265 rooms; don\'t change it by hand.\n'
                'static const ArtRow kArtRows[] = {\n' + '\n'.join(lines) + '\n};\n')
    print(len(best), 'tiles in', len(runs), 'rows, words:', len({r[3] for r in runs}))


def panels(rows, folder):
    from PIL import Image, ImageDraw
    os.makedirs(folder, exist_ok=True)
    kinds = collections.defaultdict(list)
    for part in every(things_of, rows):
        for t in part:
            if t[6] and t[0] < 0x2000 and t[0] not in WALL: kinds[(t[0], t[1])].append(t)
    out = os.path.join(rows[0][3], '')
    for (thing, which), many in sorted(kinds.items()):
        area = lambda t: (t[4][2] - t[4][0]) * (t[4][3] - t[4][1])
        whole = sorted([t for t in many if t[5] >= area(t)] or many, key=area)
        t = whole[len(whole) // 2]
        x0, y0, x1, y1 = [q * 8 for q in t[4]]
        im = Image.open(out + 'r%03X_%02d.ppm' % (t[2], t[3])).convert('RGB')
        size = 112 if max(x1 - x0, y1 - y0) <= 80 else 176
        left, top, k = max(0, min(512 - size, (x0 + x1 - size) // 2)), max(0, min(512 - size, (y0 + y1 - size) // 2)), 560 / size
        near = im.crop((left, top, left + size, top + size)).resize((560, 560), 0)
        ImageDraw.Draw(near).rectangle(((x0 - left) * k - 3, (y0 - top) * k - 3, (x1 - left) * k + 2, (y1 - top) * k + 2), outline=(255, 0, 255), width=2)
        alone = im.crop((max(0, x0 - 4), max(0, y0 - 4), min(512, x1 + 4), min(512, y1 + 4)))
        z = max(1, 560 // max(alone.size)); alone = alone.resize((alone.width * z, alone.height * z), 0)
        sheet = Image.new('RGB', (1140, 560), (24, 24, 24)); sheet.paste(near, (0, 0)); sheet.paste(alone, (570 + (570 - alone.width) // 2, (560 - alone.height) // 2))
        sheet.save(os.path.join(folder, '%03X_%02d.png' % (thing, which)))
    print(len(kinds), 'panels in', folder)


def main():
    if len(sys.argv) < 3: sys.exit(__doc__)
    rows = rooms(sys.argv[2])
    if sys.argv[1] == 'table': table(rows)
    elif sys.argv[1] == 'panels': panels(rows, sys.argv[3])
    elif sys.argv[1] == 'names':
        total = keys(rows); named = {k: c for k, c in total.items() if set(c) - {None, 'Wall'}}
        lost = {k: sum(c.values()) - max(c.values()) for k, c in named.items()}
        print('%d tiles under %d keys, %.2f%% not the most common name of theirs' % (sum(sum(c.values()) for c in named.values()), len(named), 100 * sum(lost.values()) / sum(sum(c.values()) for c in named.values())))
        for k in sorted(lost, key=lost.get, reverse=True)[:12]:
            if lost[k]: print('set %d tile %03X' % k, dict(named[k]))
    else:
        kinds = collections.defaultdict(list)
        for part in every(things_of, rows):
            for t in part: kinds[t[0]].append(t)
        for thing, many in sorted(kinds.items()):
            print('%-40s %4d in %3d rooms, solid %4d, sets %s: %s' % (label(thing), len(many), len({t[2] for t in many}), sum(t[6] > 0 for t in many), ','.join(map(str, sorted({t[1] for t in many}))),
                                                                      ', '.join(sorted({name(thing, t[1], box=(-99, -99)) or 'no name' for t in many}))))


if __name__ == '__main__':
    main()
