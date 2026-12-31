# Makes the mod's own sounds from scratch: arriving where the beacon leads (docs/PATHFINDING.md), walking into something
# solid (docs/NAVIGATION_SOUNDS.md), and the alert, which isn't played yet.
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


SOUNDS = {
    # Link has reached the thing: three quick steps up. Chosen by the owner by ear (2026-12-31).
    'arrival': lambda r: faded(level(mix(*[(i * .055, .75 + .12 * i, struck(f, STEEL, .24 if i == 2 else .06, .55 if i == 2 else .3)) for i, f in enumerate((988, 1319, 1976))]))),
    # Link has walked into something solid: a heavy thump. Chosen by the owner by ear (2026-12-31).
    'bump': lambda r: faded(level(mix((0, 1, thud(140, 68, 75, .26)), (0, 1.3, dull(noise(12000, hit(1, .035), .045, random.Random(6)), 900)), (0, .25, struck(210, WOOD, .06, .8))))),
    # Something looks unusual: two beeps. Chosen by the owner by ear (2026-12-30).
    'alert': lambda r: faded(level(mix(*[(t, 1, tone(ROUND, 698, [(0, 0), (.004, 1), (.065, .8), (.075, 0)], .08)) for t in (0, .12)]))),
}


def make(job):
    folder, name = job
    x = level(SOUNDS[name](random.Random(zlib.crc32(name.encode()))))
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
