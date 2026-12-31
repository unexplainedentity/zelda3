# Sums up access_beacon.log: how each beacon was followed in real play (docs/PATHFINDING.md, "The beacon log").
#
#   python -I tools/beacon_log.py access_beacon.log           every beacon of the last session, and the totals
#   python -I tools/beacon_log.py access_beacon.log all       of every session
#
# Times are in seconds. "turned after" is how long after a corner was told the player first held the new direction.
# "taken back" counts the turns told and then taken back, as he had stopped short of the corner.
import re, statistics, sys

FPS = 60
text = open(sys.argv[1], encoding='utf-8').read()
sessions = re.split(r'(?m)^--- session ', text)[1:]
if len(sys.argv) < 3:
    sessions = sessions[-1:]
HELD = {(0, -1): 'U', (0, 1): 'D', (-1, 0): 'L', (1, 0): 'R'}


def points(s):
    return [(int(x), int(y)) for x, y in re.findall(r'(-?\d+),(-?\d+)j?', s)]


def length(way):
    return sum(abs(a[0] - b[0]) + abs(a[1] - b[1]) for a, b in zip(way, way[1:])) / 16


totals, turns = [], []
WAYS = ('north', 'south', 'west', 'east')
told = taken_back = still = moves = 0
for session in sessions:
    lines = session.split('\n')
    print(f'\nsession {lines[0]}')
    run = None
    for line in lines[1:]:
        m = re.match(r'(\S+) (\d+) (.*)', line)
        if not m:
            continue
        clock, frame, what = m[1], int(m[2]), m[3]
        if what.startswith('way start'):
            at = re.match(r'way start from (-?\d+),(-?\d+) to (.*?) at (-?\d+),(-?\d+), [\d.]+ squares:(.*)', what)
            way = [(int(at[1]), int(at[2]))] + points(at[6])
            run = dict(clock=clock, start=frame, name=at[3], squares=length(way), way=way, again=[], stuck=0, clear=[], walked=0, last=None, corner=None, paused=0)
        elif run is None:
            continue
        elif what.startswith('way '):
            run['again'].append(what.split()[1])
            run['way'] = [None] + points(what.split(':', 1)[1])
            run['corner'] = None
        elif what.startswith('corner'):
            i = int(what.split()[1])
            if i < len(run['way']) - 1 and run['way'][i]:
                a, b = run['way'][i], run['way'][i + 1]
                d = ((b[0] > a[0]) - (b[0] < a[0]), (b[1] > a[1]) - (b[1] < a[1]))
                run['corner'] = (frame, HELD.get(d))
            run['back'] = run.get('back') or what.endswith('back')
        elif what.startswith('said'):
            way = next((d for d in WAYS if d in re.split(r',? then ', what)[0].lower()), None)
            said = run.setdefault('said', [])
            if way and (not said or said[-1] != way):
                told += 1
                taken_back += len(said) > 1 and said[-2] == way and bool(run.get('back'))
                said.append(way)
                run['back'] = False
        elif what.startswith('stuck'):
            run['stuck'] += 1
        elif what.startswith('in the way'):
            run['clear'].append(re.match(r'in the way: (\w+)', what)[1])
        elif what.startswith('. link'):
            m = re.match(r'\. link (-?\d+),(-?\d+) level \d held (\S*) ?facing', what)
            here = (int(m[1]), int(m[2]))
            moves += 1
            still += not set(m[3]) & set('UDLR')
            if run['last']:
                run['walked'] += abs(here[0] - run['last'][0]) + abs(here[1] - run['last'][1])
            run['last'] = here
            if run['corner'] and run['corner'][1] and run['corner'][1] in m[3]:
                turns.append((frame - run['corner'][0]) / FPS)
                run['corner'] = None
        elif what.startswith('off'):
            end = what[4:]
            took = (frame - run['start']) / FPS
            print(f"  {run['clock']} {run['name']}: {end} after {took:.1f} s, {run['squares']:.0f} squares by the way, {run['walked'] / 16:.0f} walked"
                  + (f", worked out again {len(run['again'])} times ({', '.join(sorted(set(run['again'])))})" if run['again'] else '')
                  + (f", stuck {run['stuck']} times" if run['stuck'] else '')
                  + (f", in the way: {', '.join(run['clear'])}" if run['clear'] else ''))
            totals.append((end, took, run['squares'], run['walked'] / 16, len(run['again']), run['stuck']))
            run = None
if totals:
    there = [t for t in totals if t[0] == 'arrived']
    print(f'\n{len(totals)} beacons, arrived {len(there)}')
    if there:
        print(f'arrived: {statistics.median(t[1] for t in there):.1f} s in the middle, walked {sum(t[3] for t in there) / max(sum(t[2] for t in there), 1):.1f} times the way')
    if told:
        print(f'directions: {told} different ones, {taken_back} turns taken back; no direction held for {100 * still / max(moves, 1):.0f}% of the time')
    if turns:
        print(f'turned after a corner was told: {statistics.median(turns):.2f} s in the middle, nine in ten within {sorted(turns)[int(.9 * (len(turns) - 1))]:.2f}, of {len(turns)}')
