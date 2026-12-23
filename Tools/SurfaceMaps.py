"""Bake seamless packed surface maps for Port Aurora. Requires Python 3 and NumPy.

Run Tools/Island/BuildSurfaces.ps1 -BakeMaps to also import into UE. R stores
half-scale linear reflectance, G roughness and BA tangent slopes. Mip filtering
averages slopes before normalization so small details settle at driving speed.
The flower mask instead packs petal shading, blush, pollen and coverage.
"""
from pathlib import Path
import struct

import numpy as np


def smooth(x):
    f = np.clip(x, 0., 1.)
    return f * f * (3. - 2. * f)


def mix(a, b, t):
    return a + t * (b - a)


class Tile:
    def __init__(self, size, seed):
        self.size = size
        self.rng = np.random.default_rng(seed)
        self.y, self.x = np.indices((size, size), dtype=np.float32) / size

    def grain(self):
        return self.rng.standard_normal(self.x.shape, dtype=np.float32)

    def field(self, w, h=None, u=None, v=None):
        """Periodic, smoothed lattice noise with optional domain warping."""
        h = h or w
        grid = self.rng.standard_normal((h, w), dtype=np.float32)
        x = (self.x if u is None else u) * w
        y = (self.y if v is None else v) * h
        i = np.floor(x).astype(np.int32)
        j = np.floor(y).astype(np.int32)
        sx = smooth(x - i.astype(np.float32))
        sy = smooth(y - j.astype(np.float32))
        a = mix(grid[j % h, i % w], grid[j % h, (i + 1) % w], sx)
        b = mix(grid[(j + 1) % h, i % w], grid[(j + 1) % h, (i + 1) % w], sx)
        return mix(a, b, sy)

    def write(self, name, albedo, roughness, relief):
        # Height is in texels, with wrapped derivatives across tile boundaries.
        def slope(axis):
            gradient = .5 * (np.roll(relief, 1, axis) - np.roll(relief, -1, axis))
            # Deep joints clip more on one side of an overlapping tile. Keep
            # the full mip chain centred on a flat normal after saturation.
            gradient = np.clip(gradient, -.5, .5)
            bias = gradient.mean()
            return .5 + (gradient - bias) / (1. + 2. * abs(bias))
        bgra = np.stack((slope(1), roughness, .5 * albedo, slope(0)), axis=2)
        data = np.rint(np.clip(bgra, 0., 1.) * 255.).astype(np.uint8)
        if np.max(np.abs(data[:, :, (0, 3)].mean(axis=(0, 1)) - 127.5)) > .5:
            raise ValueError(name + ' has a biased distant normal')
        self.save(name, data)
        print(name, self.size, 'mean reflectance multiplier %.3f' % albedo.mean())

    def save(self, name, data):
        folder = Path(__file__).resolve().parents[1] / 'BuildLogs' / 'SurfaceMaps'
        folder.mkdir(parents=True, exist_ok=True)
        with (folder / ('T_' + name + '.tga')).open('wb') as out:
            out.write(struct.pack('<BBB5xHHHHBB', 0, 0, 2, 0, 0, self.size, self.size, 32, 40))
            out.write(data.tobytes())


def aggregate():
    # 5.12 m. Graded crushed stone protrudes through a darker bitumen binder.
    t = Tile(1024, 3812)
    mineral = t.field(316) + .39 * t.grain()
    filler = t.field(109) + .62 * t.field(201)
    bed = t.field(12) + .55 * t.field(51)
    exposed = smooth(.46 + .75 * mineral + .19 * filler)
    pits = smooth(-mineral - .93) * smooth(.58 - .61 * filler)
    grain = t.grain()
    height = .203 * exposed - .32 * pits + .063 * grain + .067 * filler + .146 * bed
    shade = .84 + exposed * .35 - pits * .29 + .102 * grain + .069 * filler + .038 * bed
    rough = .785 - .146 * exposed + .075 * pits + .031 * grain - .031 * bed
    t.write('Aggregate', shade, rough, height)


def timber():
    # 1.28 x 2.56 m. Growth rings part around each knot, extending into the
    # elongated latewood streaks at either end of the board.
    t = Tile(512, 7263)
    x, y = t.x, t.y
    warp = t.field(8, 4) * .005 + t.field(14, 9) * .001
    knot = np.zeros_like(x)
    for px, py in [(.078, .62), (.385, .22), (.64, .84), (.92, .42)]:
        dx, dy = (x - px + .5) % 1 - .5, (y - py + .5) % 1 - .5
        warp -= .84 * dx * np.exp(-650 * dx * dx - 104 * dy * dy)
        knot += np.exp(-4300 * dx * dx - 3300 * dy * dy)
    u = x + warp
    ring = np.sin((u * 117 + t.field(19, 7) * .93 + knot * 2) * (2 * np.pi))
    lines = smooth((ring - .15) * 1.21)
    fiber = t.field(225, 32, u) + .48 * t.field(121, 11, u) + .38 * t.grain()
    board = x * 7.
    grain = t.field(57, 4, u) + .45 * t.field(13, 5, u)
    tone = t.rng.uniform(-.095, .095, 7)[np.floor(board).astype(int)]
    seam = smooth((.038 - np.abs((board + .5) % 1 - .5)) / .029)
    shade = 1.12 + tone + grain * .113 - .26 * lines - .47 * knot + .072 * fiber - .52 * seam
    rough = .59 + lines * .105 + .049 * fiber + .075 * grain + .2 * seam
    height = -.092 * lines - .22 * knot + .045 * fiber + .18 * grain - .86 * seam
    t.write('Timber', shade, rough, height)


def slate():
    # Offset courses of curved ceramic pantiles. Each top lip overhangs the
    # head of the tile below. A thin ridge catches the low evening sunlight.
    t = Tile(512, 529)
    y = t.y * 6
    x = t.x * 7 + np.floor(y) * .5
    row = np.floor(y).astype(int)
    col = np.floor(x).astype(int) % 7
    fired = t.rng.uniform(-.115, .115, (6, 7))[row, col]
    flute = .5 + .5 * np.cos(2 * np.pi * x)
    cap = flute ** 6
    lip = smooth((y % 1 - .837) * 7)
    end = smooth((.109 - y % 1) * 11)
    clay = t.field(19) + .41 * t.field(116) + .31 * t.grain()
    joint = smooth((.036 - np.abs((x + .5) % 1 - .5)) / .026)
    shade = .904 + .23 * flute + .17 * cap + fired + .087 * clay - .51 * end - .33 * joint + .095 * lip
    rough = .49 + .074 * clay - .087 * cap + .21 * end
    height = 2.06 * flute + 1.56 * cap - .43 * joint - 1.37 * end + .59 * lip + .07 * clay
    t.write('Slate', shade, rough, height)


def masonry():
    # Split-face blocks with uneven courses, rounded chipped edges and mortar.
    t = Tile(512, 2746)
    grit = t.field(104) + .53 * t.grain()
    y = t.y * 8 + .027 * t.field(8) + .012 * grit
    row = np.floor(y).astype(int) % 8
    x = t.x * 6 + t.rng.uniform(0, 1, 8)[row] + .019 * t.field(13) - .009 * grit
    col = np.floor(x).astype(int) % 6
    block = t.rng.uniform(-.152, .152, (8, 6))[row, col]
    ax = (.5 - abs(x % 1 - .5)) * 1.33
    ay = .5 - abs(y % 1 - .5)
    d = np.minimum(ax, ay) - np.maximum(.092 - abs(ax - ay), 0) ** 2 * 3.3
    joint = smooth((.041 - d) / .026)
    edge = smooth((.084 - d) / .064)
    veins = t.field(18, 28) + t.field(53) * .64
    shade = 1.099 + block + veins * .127 + grit * .079 - .41 * joint - .136 * edge
    rough = .73 + .092 * veins + .045 * grit + .088 * joint
    height = -.54 * joint - 1.27 * edge + .25 * veins + .111 * grit
    t.write('Masonry', shade, rough, height)


def crown():
    # A 4.8 m repeat of overlapping cherry blossoms. Paint across the wrapped
    # boundary so whole clusters continue through the edges of each patch.
    t = Tile(512, 8984)
    shade = .37 + t.field(36) * .07
    blush = np.full_like(shade, .12)
    pollen = np.zeros_like(shade)
    alpha = np.zeros_like(shade)
    cloud = t.field(6)
    rng = t.rng
    dy, dx = np.indices((49, 49), dtype=np.float32) - 24
    for flower in range(820):
        x, y = rng.integers(t.size, size=2)
        if cloud[y, x] < -.6 and rng.random() < .65:
            continue
        region = ((y + dy.astype(int)) % t.size, (x + dx.astype(int)) % t.size)
        radius = rng.uniform(.099, .20) * t.size / 4.8
        rot = rng.uniform(-np.pi, np.pi)
        u, v = dx / radius, dy / radius * rng.uniform(1., 1.36)
        angle = np.arctan2(v, u) + rot
        dist = np.sqrt(u * u + v * v)
        ring = np.abs(np.sin(angle * 2.5))
        # Five split-tipped petals, radial veins and a spray of gold anthers.
        edge = 1. - .72 * ring ** 4 - .1 * np.exp(-55. * ring ** 2)
        petal = smooth((edge - dist) * radius + .5)
        depth = smooth((edge - dist) * 4. + .2)
        glow = rng.uniform(.72, 1.15) * (.51 + .39 * dist + .12 * depth)
        glow -= .08 * np.sin(15 * angle + dist) ** 2 + .12 * ring
        core = np.exp(-22 * dist * dist)
        dots = np.exp(-440 * (dist - .21 - .034 * np.sin(4 * angle)) ** 2)
        dots *= smooth((np.sin(9 * angle) - .28) * 2.)
        tint = rng.uniform(.18, .95) * (.43 + .57 * dist) - .32 * core
        shade[region] = mix(shade[region], glow - .19 * core, petal)
        blush[region] = mix(blush[region], tint, petal)
        pollen[region] = mix(pollen[region], dots + .46 * core, petal)
        alpha[region] = np.maximum(alpha[region], petal)
    shade += .028 * t.grain() + .054 * cloud
    bgra = np.stack((pollen, blush, shade, alpha), axis=2)
    data = np.rint(np.clip(bgra, 0., 1.) * 255.).astype(np.uint8)
    t.save('Crown', data)
    print('Crown', t.size, 'coverage %.3f' % alpha.mean())


if __name__ == '__main__':
    aggregate()
    timber()
    slate()
    masonry()
    crown()
