"""
Builds levels 12 to 80 into assets/levels/, and keeps only levels the checker proves can be
finished.

Run from the repository root:
    g++ -O2 -o /tmp/levelcheck tools/levelcheck.cpp
    python3 tools/make_levels.py [first last]

A level is one to three floors ("lanes") stacked on top of each other. The ball runs along the
bottom lane, climbs into the next one at its end and runs back the other way, and so on; the exit
waits at the end of the top lane. Each lane is a row of hand-made sections (pillars, ramps,
thorn strips, rubber launches, pools, big-ball passages, moving spikes...). Later levels get longer,
more lanes and more dangerous sections, and each world leans on its own kind of section.

Every candidate is run through tools/levelcheck.cpp (the game's own physics); one that is not
completable is thrown away and a new one is drawn.
"""
import os
import random
import subprocess
import sys

LANE_H = 10            # rows of one lane, counting its ceiling (row 0) and floor (row 9)
CHECK = os.environ.get('LEVELCHECK', '/tmp/levelcheck')

MIRROR_TILE = {'q': 'p', 'p': 'q', 'z': 'b', 'b': 'z', '1': '3', '3': '1', '2': '4', '4': '2'}
MIRROR_DIR = {'left': 'right', 'right': 'left', 'up': 'up', 'down': 'down'}


class Chunk:
    """A piece of one lane, in local coordinates: columns 0..w-1, rows 0 (ceiling) .. 9 (floor)."""

    def __init__(self, w):
        self.w = w
        self.tiles = {}       # (c, r) -> char
        self.water = set()
        self.objs = []        # tuples in local coordinates
        self.spikes = []      # (c0, r0, c1, r1)

    def solid(self, c, r0, r1, ch='#'):
        for r in range(r0, r1 + 1):
            self.tiles[(c, r)] = ch

    def ring_v(self, x, y, big=False):
        self.objs.append(('ring', 'v', 'big' if big else 'small', x, y))

    def ring_h(self, x, y, big=False):
        self.objs.append(('ring', 'h', 'big' if big else 'small', x, y))

    def thing(self, kind, c, r, d=None):
        self.objs.append((kind, d, c, r) if d else (kind, c, r))


# ---- Sections -------------------------------------------------------------------------------
# h = height above the floor; a block of height h fills rows 9-h .. 8.

def run(rng, d, ring=None):
    w = rng.randint(3, 6)
    k = Chunk(w)
    if ring is None:
        ring = rng.random() < 0.45
    if ring:
        k.ring_v(w // 2 + 0.5, 8.0)
    # some shape for the ceiling so lanes don't look like plain boxes
    if rng.random() < 0.5:
        a = rng.randint(0, max(0, w - 3))
        for c in range(a, min(w, a + rng.randint(2, 4))):
            k.solid(c, 1, rng.choice([1, 1, 2]))
    return k


def pillar(rng, d):
    h = rng.choice([2, 3, 3, 4] if d > 0.3 else [2, 2, 3])
    pw = rng.choice([1, 2, 2])
    pad = 3
    k = Chunk(pad * 2 + pw)
    for c in range(pad, pad + pw):
        k.solid(c, 9 - h, 8)
    if rng.random() < 0.6:
        k.ring_v(pad + pw / 2, 9 - h - 1.0)
    return k


def ramp(rng, d):
    h = rng.choice([1, 2, 2, 3])
    top = rng.randint(2, 4)
    w = 2 * h + top + 2
    k = Chunk(w)
    x0 = 1
    for lvl in range(h):
        r = 8 - lvl
        a, b = x0 + lvl, x0 + 2 * h + top - 1 - lvl
        for c in range(a, b + 1):
            k.tiles[(c, r)] = '#'
        k.tiles[(a, r)] = 'z'
        k.tiles[(b, r)] = 'b'
    if rng.random() < 0.7:
        k.ring_v(x0 + h + top / 2, 9 - h - 1.0)
    if d > 0.5 and rng.random() < 0.4:
        # a thorn waiting on top
        k.thing('thorn', x0 + h + top - 1, 8 - h, 'up')
    return k


def thorns(rng, d):
    n = rng.choice([1, 2, 2, 3] if d > 0.25 else [1, 1, 2])
    k = Chunk(n + 6)
    for i in range(n):
        k.thing('thorn', 3 + i, 8, 'up')
    if rng.random() < 0.5:
        k.ring_v(3 + n / 2, 5.5)
    return k


def hoop(rng, d):
    """A flat ring floating in the air: jump up through it."""
    k = Chunk(6)
    k.ring_h(3.0, rng.choice([5.5, 6.0, 5.0]))
    if d > 0.35 and rng.random() < 0.5:
        k.thing('thorn', 0, 8, 'up')
        k.thing('thorn', 5, 8, 'up')
    return k


def low_ceiling(rng, d):
    """A block hangs from the ceiling with thorns under it: roll through without jumping."""
    gap = rng.choice([3, 3, 2]) if d > 0.3 else 3
    bw = rng.randint(3, 5)
    k = Chunk(bw + 4)
    for c in range(2, 2 + bw):
        k.solid(c, 1, 8 - gap)
        if d > 0.15:
            k.thing('thorn', c, 9 - gap, 'down')
    k.ring_v(2 + bw / 2, 8.0)
    return k


def rubber_ledge(rng, d):
    """A rubber pad launches the ball up to a high ledge with a ring on it."""
    k = Chunk(9)
    k.tiles[(1, 9)] = 'R'
    k.tiles[(2, 9)] = 'R'
    for c in range(4, 8):
        k.tiles[(c, 3)] = '#'
    k.ring_v(6.0, 2.0)
    if d > 0.45 and rng.random() < 0.5:
        k.thing('thorn', 5, 8, 'up')
    return k


def rubber_wall(rng, d):
    """A wall too high to jump, with a rubber pad in front of it."""
    h = 6
    k = Chunk(8)
    k.tiles[(1, 9)] = 'R'
    k.tiles[(2, 9)] = 'R'
    k.solid(4, 9 - h, 8)
    k.solid(5, 9 - h, 8)
    k.ring_v(4.5 + 0.5, 9 - h - 1.0)
    return k


def pool(rng, d):
    """A pool between two low walls with a ring at the bottom: sink in, swim up, jump out."""
    inner = rng.randint(4, 6)
    depth = 3
    k = Chunk(inner + 4)
    k.solid(1, 9 - depth, 8)
    k.solid(inner + 2, 9 - depth, 8)
    for c in range(2, inner + 2):
        for r in range(9 - depth, 9):
            k.water.add((c, r))
    k.ring_v(2 + inner / 2, 8.0)
    if d > 0.4 and rng.random() < 0.5:
        k.thing('thorn', 2, 8, 'up')
    return k


def big_section(rng, d):
    """Pump up, jump a wall only a big ball clears, take a big ring, shrink to fit a low tunnel."""
    k = Chunk(17)
    k.thing('inflate', 1, 8, 'up')
    k.solid(5, 3, 8)
    k.solid(6, 3, 8)
    k.ring_v(9.5, 7.5, big=True)
    k.thing('deflate', 12, 8)
    k.thing('deflate', 12, 7)
    for c in range(13, 16):
        k.solid(c, 1, 7)
    return k


def big_pool(rng, d):
    """A tall pool: the pump makes the ball float up to a ring near the surface."""
    inner = 4
    k = Chunk(inner + 6)
    k.thing('inflate', 1, 8, 'up')
    k.solid(3, 4, 8)
    k.solid(inner + 4, 4, 8)
    for c in range(4, inner + 4):
        for r in range(4, 9):
            k.water.add((c, r))
    k.ring_h(4 + inner / 2, 5.5, big=True)
    k.thing('deflate', inner + 5, 8)
    k.thing('deflate', inner + 5, 7)
    return k


def spike_column(rng, d):
    k = Chunk(6)
    k.spikes.append((2, 1, 3, 8))
    if rng.random() < 0.4:
        k.ring_v(1.0, 8.0)
    return k


def spike_floor(rng, d):
    w = rng.randint(6, 9)
    k = Chunk(w + 2)
    k.spikes.append((1, 7, w, 8))
    if rng.random() < 0.5:
        k.ring_v(1 + w / 2, 5.0)
    return k


def stepping(rng, d):
    """Platforms with thorns between them."""
    k = Chunk(14)
    k.solid(2, 7, 8); k.solid(3, 7, 8)
    k.thing('thorn', 4, 8, 'up'); k.thing('thorn', 5, 8, 'up')
    k.solid(6, 5, 8); k.solid(7, 5, 8)
    k.thing('thorn', 8, 8, 'up'); k.thing('thorn', 9, 8, 'up')
    k.solid(10, 7, 8); k.solid(11, 7, 8)
    k.ring_v(7.0, 3.0)
    return k


def checkpoint(rng, d):
    k = Chunk(4)
    k.thing('check', 2, 8)
    return k


def life_tower(rng, d):
    k = Chunk(7)
    k.solid(3, 6, 8)
    k.thing('life', 3, 3)
    return k


def power(rng, d):
    k = Chunk(4)
    k.thing(rng.choice(['jump', 'gravity']), 2, 8)
    return k


SECTIONS = {
    'run': run, 'pillar': pillar, 'ramp': ramp, 'thorns': thorns, 'hoop': hoop,
    'low': low_ceiling, 'rubber': rubber_ledge, 'rubwall': rubber_wall, 'pool': pool,
    'big': big_section, 'bigpool': big_pool, 'spikecol': spike_column, 'spikefloor': spike_floor,
    'steps': stepping,
}

# how much each world uses each section (worlds 2..8; world 1 is all original levels)
WORLD_WEIGHTS = {
    2: dict(run=3, pillar=4, ramp=4, thorns=3, hoop=2, low=1, rubber=1, steps=1),
    3: dict(run=2, pillar=3, ramp=3, thorns=3, hoop=2, low=3, rubber=1, spikecol=2, steps=2, pool=1),
    4: dict(run=2, pillar=2, ramp=2, thorns=2, hoop=2, low=2, rubber=4, rubwall=3, spikecol=1, steps=2),
    5: dict(run=2, pillar=2, ramp=2, thorns=2, hoop=1, low=1, rubber=1, pool=5, bigpool=3, big=1, steps=1),
    6: dict(run=1, pillar=2, ramp=2, thorns=2, hoop=2, low=2, rubber=2, spikecol=4, spikefloor=3, big=2, steps=2),
    7: dict(run=1, pillar=2, ramp=2, thorns=4, hoop=2, low=3, rubber=2, rubwall=2, spikecol=3, spikefloor=2, big=2, pool=1, steps=3),
    8: dict(run=1, pillar=2, ramp=2, thorns=3, hoop=2, low=3, rubber=2, rubwall=2, spikecol=3, spikefloor=3, big=2, pool=2, bigpool=2, steps=3),
}


def climb_up(rng, d):
    """End of a lane going right: ledges up to a hole in the ceiling (local cols 0..7)."""
    k = Chunk(8)
    k.solid(1, 6, 8); k.solid(2, 6, 8)        # ledge, 3 high
    k.solid(5, 4, 8); k.solid(6, 4, 8)        # pillar, 5 high, under the hole
    for c in (4, 5, 6):
        k.tiles[(c, 0)] = '.'                 # the hole
    return k


def exit_chunk():
    k = Chunk(4)
    k.tiles[(3, 7)] = 'E'
    k.tiles[(3, 8)] = 'E'
    return k


def mirror(k):
    m = Chunk(k.w)
    for (c, r), ch in k.tiles.items():
        m.tiles[(k.w - 1 - c, r)] = MIRROR_TILE.get(ch, ch)
    m.water = {(k.w - 1 - c, r) for (c, r) in k.water}
    for o in k.objs:
        if o[0] == 'ring':
            m.objs.append((o[0], o[1], o[2], k.w - o[3], o[4]))
        elif len(o) == 4:
            m.objs.append((o[0], MIRROR_DIR[o[1]], k.w - 1 - o[2], o[3]))
        else:
            m.objs.append((o[0], k.w - 1 - o[1], o[2]))
    m.spikes = [(k.w - 1 - c1, r0, k.w - 1 - c0, r1) for (c0, r0, c1, r1) in k.spikes]
    return m


def build(level, seed):
    rng = random.Random(seed)
    world = (level - 1) // 10 + 1
    d = (level - 12) / 68.0
    lanes = 1 if level < 22 else (2 if level < 56 else 3)
    if level >= 70 and rng.random() < 0.5:
        lanes = 3
    if lanes == 1:
        inner = rng.randint(70, 92) + int(d * 30)
    elif lanes == 2:
        inner = rng.randint(52, 68) + int(d * 20)
    else:
        inner = rng.randint(46, 58) + int(d * 12)
    W = inner + 2
    H = lanes * (LANE_H - 1) + 1
    grid = [['.'] * W for _ in range(H)]
    water = [['0'] * W for _ in range(H)]
    objs = []
    spikes = []
    weights = WORLD_WEIGHTS[world]
    names = list(weights)
    for r in range(H):
        grid[r][0] = grid[r][W - 1] = '#'
    for k in range(lanes + 1):
        r = H - 1 - k * (LANE_H - 1)
        for c in range(W):
            grid[r][c] = '#'

    def place(chunk, x0, base):
        for (c, r), ch in chunk.tiles.items():
            gr, gc = base + r, x0 + c
            if 0 <= gr < H and 0 < gc < W - 1:
                grid[gr][gc] = ch
        for (c, r) in chunk.water:
            water[base + r][x0 + c] = '1'
        for o in chunk.objs:
            if o[0] == 'ring':
                objs.append(('ring', o[1], o[2], o[3] + x0, o[4] + base))
            elif len(o) == 4:
                objs.append((o[0], o[1], o[2] + x0, o[3] + base))
            else:
                objs.append((o[0], o[1] + x0, o[2] + base))
        for (c0, r0, c1, r1) in chunk.spikes:
            spikes.append((c0 + x0, r0 + base, c1 + x0, r1 + base))

    rings = 0
    for lane in range(lanes):
        base = H - LANE_H - lane * (LANE_H - 1)
        rightward = lane % 2 == 0
        seq = []
        # start of the lane: the ball's start, or the landing from the lane below
        seq.append(Chunk(4) if lane == 0 else Chunk(8))
        end = exit_chunk() if lane == lanes - 1 else climb_up(rng, d)
        used = sum(k.w for k in seq) + end.w
        mid_check = False
        last = None
        misses = 0
        while misses < 25:
            name = rng.choices(names, [weights[n] for n in names])[0]
            if name == last and name not in ('run', 'pillar'):
                continue
            k = SECTIONS[name](rng, d)
            if used + k.w > inner - 2:
                misses += 1
                continue
            seq.append(k)
            used += k.w
            last = name
            if not mid_check and used > inner * 0.5:
                seq.append(checkpoint(rng, d)); used += 4; mid_check = True
        extras = []
        if rng.random() < 0.35 and used + 7 <= inner:
            extras.append(life_tower(rng, d))
        if rng.random() < 0.15 and used + 4 <= inner:
            extras.append(power(rng, d))
        for e in extras:
            seq.insert(rng.randint(1, len(seq)), e)
            used += e.w
        pad = inner - used
        if pad > 0:
            seq.append(Chunk(pad))
        seq.append(end)
        if not rightward:
            seq = [mirror(k) for k in seq]
        x = 1 if rightward else W - 1
        for k in seq:
            if rightward:
                place(k, x, base)
                x += k.w
            else:
                x -= k.w
                place(k, x, base)
            rings += sum(1 for o in k.objs if o[0] == 'ring')
    if rings < 5 + int(d * 5):
        return None
    lines = [f'name {WORLD_NAMES[world - 1]} {level}', f'size {W} {H}', 'tiles']
    lines += [''.join(r) for r in grid]
    lines.append('water')
    lines += [''.join(r) for r in water]
    lines.append('objects')
    lines.append(f'ball 2 {H - 2}')
    for o in objs:
        lines.append(' '.join(str(v) for v in o))
    for s in spikes:
        lines.append('spike %d %d %d %d' % s)
    lines.append('end')
    return '\n'.join(lines) + '\n'


WORLD_NAMES = ['Sunrise Meadows', 'Golden Canyon', 'Moonlit Forest', 'Frost Peaks', 'Coral Lagoon',
               'Neon Skyline', 'Ember Volcano', 'Aurora Heights']


def check(path):
    r = subprocess.run([CHECK, path], capture_output=True, text=True, env=dict(os.environ, FAST='1'))
    return r.returncode == 0, r.stdout.strip().split('\n')[0]


def main():
    first, last = 12, 80
    if len(sys.argv) >= 3:
        first, last = int(sys.argv[1]), int(sys.argv[2])
    os.makedirs('assets/levels', exist_ok=True)
    for level in range(first, last + 1):
        path = f'assets/levels/level{level:02d}.txt'
        for attempt in range(40):
            text = build(level, level * 1000 + attempt)
            if text is None:
                continue
            with open(path, 'w') as f:
                f.write(text)
            ok, msg = check(path)
            if ok:
                print(f'level {level}: ok after {attempt + 1} tries  {msg.split("OK")[-1].strip()}', flush=True)
                break
        else:
            print(f'level {level}: NO completable layout found', flush=True)


if __name__ == '__main__':
    main()
