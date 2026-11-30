#!/usr/bin/env python3
"""Step 4, levels: Diablo I's tilesets, their tile properties (SOL) and the fixed layouts (DUN) into out/d2/levels/.

    python tools/convert_levels.py DIABDAT.MPQ --hellfire hellfire.mpq --listfile LISTFILE [--out out/d2/levels]

Per tileset (town, l1 Cathedral, l2 Catacombs, l3 Caves, l4 Hell, l5 Crypt, l6 Hive) it writes:
- the tile files themselves, unchanged (CEL, MIN, TIL, SOL, AMP, PALs): decision 1 keeps Diablo I's pillars, drawn
  by the engine's Diablo I tile layer;
- tileset.json: pillar height, the megatiles, and each pillar's properties from SOL with their meaning.
Per fixed layout (every DUN of the tileset, and the town as the game assembles it) a level JSON:
- size in megatiles and in squares (a square is one pillar, 64x32, = 2x2 Diablo II sub-tiles);
- the megatile grid and the square grid of pillar numbers;
- the walkable / sight / missile flags per square (from SOL), so collision needs no tile art;
- the layout's placed things at square resolution: monsters, objects, items, and the transparency regions, as the
  game's own type numbers (their names come with the Darkening data tables).

Format notes (from the files; DevilutionX's source was the reference): SOL is one byte per pillar, bit 0 blocks
walking, bit 1 blocks light (sight), bit 2 blocks missiles, bit 3 is a wall that turns see-through near the
player, bits 4/5 limit that to its left/right half, bit 7 marks a trap spot. A DUN's extra layers follow the
megatile grid at twice its resolution, in the order items, monsters, objects, transparency.
"""
import argparse
import json
import os
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from mpq import MPQ  # noqa: E402
import d1gfx  # noqa: E402

TILESETS = {
    'town': ('d', 'levels\\towndata\\', 'town', 16),
    'l1': ('d', 'levels\\l1data\\', 'l1', 10),
    'l2': ('d', 'levels\\l2data\\', 'l2', 10),
    'l3': ('d', 'levels\\l3data\\', 'l3', 10),
    'l4': ('d', 'levels\\l4data\\', 'l4', 16),
    'l5': ('h', 'nlevels\\l5data\\', 'l5', 10),
    'l6': ('h', 'nlevels\\l6data\\', 'l6', 10),
}
SOL_BITS = {0: 'block_walk', 1: 'block_sight', 2: 'block_missile', 3: 'see_through_wall',
            4: 'see_through_left', 5: 'see_through_right', 7: 'trap'}
LAYERS = ['items', 'monsters', 'objects', 'transparency']


def sol_names(b):
    return [n for bit, n in SOL_BITS.items() if b >> bit & 1]


def level_json(name, tileset, til, sol, w, h, mega_rows, extra):
    """mega_rows: h rows of w megatile numbers (1-based, 0 = none)."""
    W, H = 2 * w, 2 * h
    pillars = [[-1] * W for _ in range(H)]
    for j in range(h):
        for i in range(w):
            t = mega_rows[j][i]
            if t:
                a, b, c, d = til[t - 1]
                pillars[2 * j][2 * i], pillars[2 * j][2 * i + 1] = a, b
                pillars[2 * j + 1][2 * i], pillars[2 * j + 1][2 * i + 1] = c, d
    flags = [[(sol[p] if 0 <= p < len(sol) else 0) for p in row] for row in pillars]
    out = {'name': name, 'tileset': tileset, 'megatiles': {'width': w, 'height': h, 'rows': mega_rows},
           'squares': {'width': W, 'height': H, 'pillars': pillars, 'sol': flags,
                       'sol_bits': {str(k): v for k, v in SOL_BITS.items()},
                       'note': 'one square = one Diablo I pillar (64x32) = 2x2 Diablo II sub-tiles; -1 = empty'}}
    for lname, layer in extra.items():
        out[lname] = [{'x': x, 'y': y, 'id': v} for y, row in enumerate(layer) for x, v in enumerate(row) if v]
    return out


def dun_layers(data, w, h):
    n = len(data) // 2
    v = struct.unpack('<%dH' % n, data[:n * 2])
    pos = 2 + w * h
    W, H = 2 * w, 2 * h
    out = {}
    for lname in LAYERS:
        if pos + W * H > n:
            break
        flat = v[pos:pos + W * H]
        out[lname] = [list(flat[j * W:(j + 1) * W]) for j in range(H)]
        pos += W * H
    return out


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('diabdat')
    ap.add_argument('--hellfire', required=True)
    ap.add_argument('--listfile', required=True)
    ap.add_argument('--out', default='out/d2/levels')
    args = ap.parse_args()
    arch = {'d': MPQ(args.diabdat), 'h': MPQ(args.hellfire)}
    names = sorted({l.strip().replace('/', '\\') for l in open(args.listfile, encoding='latin-1') if l.strip()},
                   key=str.lower)
    summary = []
    for key, (ak, folder, base, blocks) in TILESETS.items():
        a = arch[ak]
        odir = os.path.join(args.out, key)
        os.makedirs(odir, exist_ok=True)
        inside = [n for n in names if n.lower().startswith(folder) and a.has(n)]
        copied = []
        for n in inside:
            if n.lower().rsplit('.', 1)[-1] in ('cel', 'min', 'til', 'sol', 'amp', 'pal'):
                fn = n.rsplit('\\', 1)[1].lower()
                open(os.path.join(odir, fn), 'wb').write(a.read(n))
                copied.append(fn)
        til = d1gfx.megatiles(a.read(folder + base + '.til'))
        sol = list(a.read(folder + base + '.sol'))
        mn = a.read(folder + base + '.min')
        tj = {'tileset': key, 'pillar_blocks': blocks, 'pillar_height_px': blocks // 2 * 32,
              'pillars': len(mn) // (2 * blocks), 'megatiles': [list(t) for t in til],
              'pillar_sol': sol, 'sol_bits': {str(k): v for k, v in SOL_BITS.items()},
              'files': sorted(copied)}
        json.dump(tj, open(os.path.join(odir, 'tileset.json'), 'w'))
        levels = []
        for n in inside:
            if not n.lower().endswith('.dun') or (key == 'town' and n.lower().split('\\')[-1].startswith('sector')):
                continue
            data = a.read(n)
            w, h, rows = d1gfx.dun(data)
            lj = level_json(n.rsplit('\\', 1)[1].lower()[:-4], key, til, sol, w, h, rows, dun_layers(data, w, h))
            json.dump(lj, open(os.path.join(odir, lj['name'] + '.json'), 'w'))
            levels.append(lj['name'])
        if key == 'town':
            lj = town(a, til, sol)
            json.dump(lj, open(os.path.join(odir, 'old_tristram.json'), 'w'))
            levels.append('old_tristram')
        summary.append('%-5s %4d pillars, %3d megatiles, %d files copied, levels: %s'
                       % (key, tj['pillars'], len(til), len(copied), ', '.join(levels) or '-'))
    print('\n'.join(summary))
    print('wrote', args.out)


def town(a, til, sol):
    """Old Tristram as a new game builds it (as tools/render_town.py), at megatile resolution with layers."""
    G = 56  # 112 squares
    mega = [[0] * G for _ in range(G)]
    extra = {n: [[0] * (2 * G) for _ in range(2 * G)] for n in LAYERS}
    for name, xi, yi in [('sector1s', 46, 46), ('sector2s', 46, 0), ('sector3s', 0, 46), ('sector4s', 0, 0)]:
        data = a.read('levels\\towndata\\%s.dun' % name)
        w, h, rows = d1gfx.dun(data)
        for j in range(h):
            for i in range(w):
                mega[yi // 2 + j][xi // 2 + i] = rows[j][i]
        for lname, layer in dun_layers(data, w, h).items():
            for y, row in enumerate(layer):
                for x, v in enumerate(row):
                    extra[lname][yi + y][xi + x] = v
    lj = level_json('old_tristram', 'town', til, sol, G, G, mega, extra)
    # The grass pillar fills what no sector covers, and the closed entrances / clean well, as the game does.
    P = lj['squares']['pillars']
    for y in range(2 * G):
        for x in range(2 * G):
            if P[y][x] < 0:
                P[y][x] = 426
    for x, y, t in [(48, 20, 320), (16, 68, 332), (16, 70, 331), (60, 70, 71)] + [(x, 78, 1 + x % 4) for x in range(36, 46)]:
        p = til[t - 1]
        P[y][x], P[y][x + 1], P[y + 1][x], P[y + 1][x + 1] = p
    for name, xi, yi in [('sector1s', 46, 46), ('sector2s', 46, 0), ('sector3s', 0, 46), ('sector4s', 0, 0)]:
        w, h, rows = d1gfx.dun(a.read('levels\\towndata\\%s.dun' % name))
        for j in range(h):
            for i in range(w):
                if not rows[j][i]:  # a sector's empty megatile is the game's pillar 218
                    for dy in (0, 1):
                        for dx in (0, 1):
                            P[yi + 2 * j + dy][xi + 2 * i + dx] = 218
    lj['squares']['sol'] = [[sol[p] for p in row] for row in P]
    lj['note'] = 'Assembled from sector1s-4s.dun; entrances to the Catacombs, Caves and Hell closed, the well clean.'
    return lj


if __name__ == '__main__':
    main()
