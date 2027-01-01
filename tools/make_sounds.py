# Makes the mod's own sounds from scratch: arriving where the beacon leads (docs/PATHFINDING.md), walking into something
# solid (docs/NAVIGATION_SOUNDS.md), torches being lit and going out (docs/PATHFINDING.md, "Torch sounds"), what
# the lamp shows in dark rooms ("The light in sound"), and the alert, which isn't played yet.
#
#   python -I tools/make_sounds.py sounds                 all of them, as "arrival.wav" ...
#   python -I tools/make_sounds.py sounds bump            only this
#
# Every sound is calculated here: waves, noise and struck materials. Nothing is read from the game or
# from any recording. The character follows the game's sound chip: 32,000 Hz, simple waves, stepped
# noise, and pitch that moves in steps of about 9 ms. Standard library only. The same command always
# gives the same files.
import math, multiprocessing, os, random, struct, sys, wave, zlib

RATE = 32000
TICK = 293            # samples between pitch steps, as in the game's sound driver


def at(points, t):
    """The value at time t of a line drawn through [(time, value), ...]; a plain number is constant."""
    if not isinstance(points, (list, tuple)):
        return points
    if t <= points[0][0]:
        return points[0][1]
    for (t0, v0), (t1, v1) in zip(points, points[1:]):
        if t < t1:
            return v0 + (v1 - v0) * (t - t0) / (t1 - t0)
    return points[-1][1]


def shaped(x, vol):
    out = []
    for i in range(0, len(x), 32):
        a, b = at(vol, i / RATE), at(vol, (i + 32) / RATE)
        out += [s * (a + (b - a) * j / 32) for j, s in enumerate(x[i:i + 32])]
    return out


ROUND = [1, .25, .08]


def tone(harmonics, pitch, vol, dur):
    size = 64
    table = [sum(a * math.sin(2 * math.pi * (h + 1) * i / size) for h, a in enumerate(harmonics)) for i in range(size)]
    table.append(table[0])
    out, phase = [], 0.0
    n = int(dur * RATE)
    for start in range(0, n, TICK):
        step = at(pitch, start / RATE) * size / RATE
        for _ in range(min(TICK, n - start)):
            k = int(phase)
            out.append(table[k] + (table[k + 1] - table[k]) * (phase - k))
            phase = (phase + step) % size
    return shaped(out, vol)


def noise(clock, vol, dur, rnd):
    """Noise that takes a new value `clock` times a second: the lower the clock, the darker."""
    out, phase, v = [], 0.0, rnd.uniform(-1, 1)
    n = int(dur * RATE)
    for start in range(0, n, TICK):
        step = at(clock, start / RATE) / RATE
        for _ in range(min(TICK, n - start)):
            phase += step
            if phase >= 1:
                phase -= int(phase)
                v = rnd.uniform(-1, 1)
            out.append(v)
    return shaped(out, vol)


def ring(x, freq, q):
    """A resonance: lets through what is near freq, which gives noise a pitch that can be followed."""
    out, x1, x2, y1, y2 = [], 0.0, 0.0, 0.0, 0.0
    for start in range(0, len(x), TICK):
        w = 2 * math.pi * min(at(freq, start / RATE), RATE * .45) / RATE
        alpha = math.sin(w) / (2 * q)
        b, a1, a2 = alpha / (1 + alpha), -2 * math.cos(w) / (1 + alpha), (1 - alpha) / (1 + alpha)
        for s in x[start:start + TICK]:
            y = b * (s - x2) - a1 * y1 - a2 * y2
            x1, x2, y1, y2 = s, x1, y, y1
            out.append(y)
    return out


def struck(base, material, dur, ring_time=1.0):
    """Something hit once. A material is a list of (times the base pitch, strength, fade in ms)."""
    out = [0.0] * int(dur * RATE)
    for ratio, amp, fade in material:
        if base * ratio > RATE * .45:
            continue
        w, k = 2 * math.pi * base * ratio / RATE, math.exp(-1 / (fade * ring_time * RATE / 1000))
        c, s1, s2 = 2 * k * math.cos(w), 0.0, amp * math.sin(w)
        for i in range(len(out)):
            out[i] += s1
            s1, s2 = s2, c * s2 - k * k * s1
    return out


WOOD = [(1, 1, 28), (2.57, .5, 14), (4.9, .25, 7)]
STEEL = [(1, 1, 120), (2.76, .7, 70), (5.4, .5, 40), (8.9, .3, 20)]


def mix(*layers):
    """Layers are (start in seconds, volume, samples)."""
    out = [0.0] * max(int(t * RATE) + len(x) for t, _, x in layers)
    for t, g, x in layers:
        o = int(t * RATE)
        for i, s in enumerate(x):
            out[o + i] += g * s
    return out


def wobbled(x, rate, depth):
    """Volume that shakes `rate` times a second."""
    return [s * (1 - depth * (.5 + .5 * math.cos(2 * math.pi * rate * i / RATE))) for i, s in enumerate(x)]


def thud(top, bottom, fade, dur):
    """A body against something heavy: a low tone that drops quickly, with some of its overtones, so that small speakers have it too."""
    out, p = [], 0.0
    for i in range(int(dur * RATE)):
        t = i / RATE
        p += 2 * math.pi * (bottom + (top - bottom) * math.exp(-t / .018)) / RATE
        out.append(min(1, t / .002) * math.exp(-t * 1000 / fade) * (math.sin(p) + .45 * math.sin(2 * p) + .2 * math.sin(3 * p)))
    return out


def dull(x, cutoff):
    """Only what is below the cutoff, twice over."""
    k = 1 - math.exp(-2 * math.pi * cutoff / RATE)
    a = b = 0.0
    out = []
    for s in x:
        a += k * (s - a)
        b += k * (a - b)
        out.append(b)
    return out


def hit(peak, fade):
    return [(0, 0), (.002, peak), (fade, 0)]


def swell(peak, up, end):
    return [(0, 0), (up, peak), (end, 0)]


# --- Shared shapes

def loudness(x):
    """dB of the loudest 100 ms, with the low end turned down as the ear does."""
    y, lo, k = [], 0.0, 1 - math.exp(-2 * math.pi * 200 / RATE)
    for s in x:
        lo += k * (s - lo)
        y.append((s - .7 * lo) ** 2)
    w = RATE // 10
    total = best = sum(y[:w])
    for i in range(w, len(y)):
        total += y[i] - y[i - w]
        best = max(best, total)
    return 10 * math.log10(best / w + 1e-12)


def level(x, target=-20):
    pad = x + [0.0] * max(0, RATE // 10 - len(x)); g = 10 ** ((target - loudness(pad)) / 20)
    g = min(g, .89 / max(map(abs, x)))      # once, not for every sample
    return [s * g for s in x]


# --- The sounds, by how the enemy moves. Pitch already says north or south, so each is told by its
# rhythm, material or shape. For Hinox and the knife guard this is only the voice: the mod adds the
# game's own bomb and sword sounds (src/access/cue_bank.c).

def faded(x):
    return [s * min(1, (len(x) - 1 - i) / 160) for i, s in enumerate(x)]      # the last 5 ms, so that it doesn't click


# --- Torches, every part chosen by the owner by ear (2027-01-01). Which torch it is, is told by as many cracks of wood as its
# number: going up as it is lit, down as it goes out.

def whoosh(freq, vol, dur, seed, q, clock=15000): return ring(noise(clock, vol, dur, random.Random(seed)), freq, q)


def crackle(seed, times):
    r, layers = random.Random(seed), []
    for t in times:
        layers.append((t, r.uniform(.5, 1), struck(r.uniform(900, 2400), WOOD, .03, .35)))
        layers.append((t, r.uniform(.3, .7), noise(14000, hit(1, .006), .01, random.Random(r.random()))))
    return mix(*layers)


def crack(f): return mix((0, 1, struck(1450 * f, WOOD, .04, .55)), (0, .9, noise(13000, hit(1, .004), .007, random.Random(2))))


def cracks(n, down=False):
    """Four are two pairs, and five are three and two: more than three in a row are hard to count at this speed."""
    when = [.07 * k + (.0525 if n > 3 and k >= (2 if n == 4 else 3) else 0) for k in range(n)]
    return faded(level(mix(*[(t, 1, level(crack(.55 * 1.3 ** (n - 1 - k if down else k)))) for k, t in enumerate(when)]), -19))


def match():
    strike = wobbled(ring(noise(15000, [(0, 0), (.004, 1), (.07, .6), (.09, 0)], .1, random.Random(2)), 4200, 1.2), 75, .7)
    return faded(level(mix((0, .55, strike), (.08, 1, whoosh([(0, 700), (.06, 1700), (.38, 600)], swell(1, .05, .38), .4, 3, .8, [(0, 6000), (.06, 13000), (.38, 5000)])))))


def blown_out():
    return faded(level(mix((0, 1, whoosh([(0, 1500), (.2, 350)], swell(1, .02, .2), .22, 11, .8, [(0, 12000), (.2, 3000)])), (.17, .25, whoosh(420, swell(1, .03, .16), .18, 12, 1, 5000))), -22))


def torch_lit(n): return mix((0, .8, match()), (.12, 1, cracks(n)))
def torch_out(n): return mix((0, 1, blown_out()), (.18, .6, cracks(n, True)))


def big_flare():
    return faded(level(mix((0, 1, whoosh([(0, 500), (.11, 2600), (.5, 1100)], swell(1, .09, .5), .52, 11, .8)), (.02, .5, thud(150, 70, 90, .3)), (.2, .25, crackle(12, (0, .06, .15, .22)))), -18.5))


def long_blow_out():
    return faded(level(mix((0, 1, whoosh([(0, 2000), (.5, 230)], swell(1, .025, .5), .52, 13, .8, 11000)), (.3, .25, whoosh(300, swell(1, .1, .3), .31, 14, 1, 4000))), -18.5))


# --- What the lamp's light touches in a dark room: the set "like the real thing", chosen by the owner by ear (2027-01-02).
METAL = [(1, .8, 130), (1.51, .7, 115), (2.35, .6, 95), (3.17, .5, 80), (4.6, .4, 60), (6.1, .3, 45)]
GLASS = [(1, 1, 60), (2.76, .5, 32), (5.4, .3, 16)]
STONE = [(1, 1, 11), (2.3, .7, 8), (3.9, .5, 5)]
JAR = [(1, 1, 75), (1.02, .7, 75), (2.35, .5, 40), (4.1, .25, 18)]      # two tones close together, which waver as thick clay does


def rnd(seed): return random.Random(seed)
def click(f): return mix((0, 1, struck(3600 * f, WOOD, .018, .35)), (0, .8, ring(noise(15900, hit(1, .005), .008, rnd(1)), 6000, .7)))
def step(k): return mix((0, 1, struck(430 * 1.2 ** k, STONE, .05, 1.6)), (0, .4, struck(900 * 1.2 ** k, WOOD, .03, .5)))


LIGHT = {
    'open': lambda: whoosh([(0, 450), (.1, 1000), (.22, 700)], swell(1, .08, .22), .23, 1, .7, 7000),
    'wall': lambda: mix((0, 1, struck(820, STONE, .05, 1.1)), (0, .8, dull(noise(9000, hit(1, .03), .035, rnd(2)), 1500))),
    'torch': lambda: mix((0, 1, wobbled(whoosh(3600, [(0, 0), (.01, 1), (.16, 0)], .17, 3, .8), 42, .85)), (.03, .35, crackle(4, (0, .06)))),
    'door': lambda: mix((0, 1, struck(310, WOOD, .09, 1.3)), (.1, 1, struck(310, WOOD, .09, 1.3)), (0, .3, struck(930, WOOD, .03, .5)), (.1, .3, struck(930, WOOD, .03, .5))),
    'stairs up': lambda: mix(*[(.062 * k, 1, step(k)) for k in range(4)]),
    'stairs down': lambda: mix(*[(.062 * k, 1, step(3 - k)) for k in range(4)]),
    'chest': lambda: mix((0, .7, struck(1900, METAL, .05, .2)), (.05, 1, struck(190, WOOD, .12, 1.6)), (.05, .5, struck(1500, METAL, .05, .18))),
    # Not the one of the set, which was too close to the wall: the owner chose this one of eight (2027-01-02).
    'pot': lambda: struck(1080, JAR, .26, 1),
    'pickup': lambda: mix((0, .8, struck(3000, GLASS, .09, .4)), (.05, 1, struck(4100, GLASS, .1, .5))),
    'switch': lambda: mix((0, 1, click(.8)), (.055, 1, click(.42))),
    'pit': lambda: mix((0, 1, tone([1, .35, .2, .1], [(0, 620), (.24, 105)], [(0, 0), (.008, 1), (.16, .7), (.25, 0)], .255)), (0, .25, whoosh([(0, 900), (.24, 200)], swell(1, .03, .24), .25, 5, 1, 9000))),
}


def light(kind): return faded(level(LIGHT[kind](), {'open': -22, 'wall': -20}.get(kind, -16)))


SOUNDS = {
    # Link has reached the thing: three quick steps up. Chosen by the owner by ear (2026-12-31).
    'arrival': lambda r: faded(level(mix(*[(i * .055, .75 + .12 * i, struck(f, STEEL, .24 if i == 2 else .06, .55 if i == 2 else .3)) for i, f in enumerate((988, 1319, 1976))]))),
    # Link has walked into something solid: a heavy thump. Chosen by the owner by ear (2026-12-31).
    'bump': lambda r: faded(level(mix((0, 1, thud(140, 68, 75, .26)), (0, 1.3, dull(noise(12000, hit(1, .035), .045, random.Random(6)), 900)), (0, .25, struck(210, WOOD, .06, .8))))),
    # Something looks unusual: two beeps. Chosen by the owner by ear (2026-12-30).
    'alert': lambda r: faded(level(mix(*[(t, 1, tone(ROUND, 698, [(0, 0), (.004, 1), (.065, .8), (.075, 0)], .08)) for t in (0, .12)]))),
    'room lit': lambda r: big_flare(),
    'room dark': lambda r: long_blow_out(),
}
# As many as a room has torches, at most.
SOUNDS.update({f'torch {n} lit': lambda r, n=n: torch_lit(n) for n in range(1, 6)})
SOUNDS.update({f'torch {n} out': lambda r, n=n: torch_out(n) for n in range(1, 6)})
SOUNDS.update({f'light {kind}': lambda r, kind=kind: light(kind) for kind in LIGHT})
LOUD_AS_CHOSEN = ('torch', 'room', 'light')   # not evened out: how loud they are beside each other was part of the choice


def make(job):
    folder, name = job
    x = SOUNDS[name](random.Random(zlib.crc32(name.encode())))
    if not name.startswith(LOUD_AS_CHOSEN): x = level(x)
    with wave.open(os.path.join(folder, name + '.wav'), 'wb') as f:
        f.setnchannels(1), f.setsampwidth(2), f.setframerate(RATE)
        f.writeframes(struct.pack(f'<{len(x)}h', *[round(s * 32767) for s in x]))
    return f'{name}: {len(x) * 1000 // RATE} ms'


if __name__ == '__main__':
    if len(sys.argv) < 2 or any(n not in SOUNDS for n in sys.argv[2:]):
        sys.exit('usage: make_sounds.py <folder> [name ...]\nnames: ' + ', '.join(SOUNDS))
    os.makedirs(sys.argv[1], exist_ok=True)
    jobs = [(sys.argv[1], n) for n in sys.argv[2:] or SOUNDS]
    with multiprocessing.Pool(min(6, len(jobs))) as pool:
        for line in pool.map(make, jobs):
            print(line)
