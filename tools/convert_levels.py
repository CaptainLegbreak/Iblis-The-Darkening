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
    # Hellfire's town tiles (nlevels\\towndata): Diablo's every pillar unchanged, and the Hive's and the Crypt's added;
    # the sectors and palettes stay Diablo's (levels\\towndata), as Hellfire reads them
    'town': ('h', 'nlevels\\towndata\\', 'town', 16),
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
        if key == 'town':   # Diablo's own town files that Hellfire doesn't replace (its palettes, towns.cel)
            for n in [n for n in names if n.lower().startswith('levels\\towndata\\') and arch['d'].has(n)]:
                fn = n.rsplit('\\', 1)[1].lower()
                if fn.rsplit('.', 1)[-1] in ('cel', 'pal') and fn not in copied:
                    open(os.path.join(odir, fn), 'wb').write(arch['d'].read(n))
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
            if not n.lower().endswith('.dun') or key == 'town':
                continue
            data = a.read(n)
            w, h, rows = d1gfx.dun(data)
            lj = level_json(n.rsplit('\\', 1)[1].lower()[:-4], key, til, sol, w, h, rows, dun_layers(data, w, h))
            json.dump(lj, open(os.path.join(odir, lj['name'] + '.json'), 'w'))
            levels.append(lj['name'])
        if key == 'town':
            lj = town(arch['d'], til, sol)
            json.dump(lj, open(os.path.join(odir, 'old_tristram.json'), 'w'))
            levels.append('old_tristram')
        summary.append('%-5s %4d pillars, %3d megatiles, %d files copied, levels: %s'
                       % (key, tj['pillars'], len(til), len(copied), ', '.join(levels) or '-'))
    print('\n'.join(summary))
    print('wrote', args.out)


# Hellfire's town.cpp: the Hive's and the Crypt's squares, closed and open (x, y, dPiece)
HIVE_CLOSED = [(78, 60, 0x48a), (79, 60, 0x4eb), (78, 61, 0x4ec), (79, 61, 0x4ed), (78, 62, 0x4ee), (79, 62, 0x4ef),
               (78, 63, 0x4f0), (79, 63, 0x4f1), (78, 64, 0x4f2), (79, 64, 0x4f3), (78, 65, 0x4f4), (80, 60, 0x4f5),
               (81, 60, 0x4f6), (80, 61, 0x4f7), (81, 61, 0x4f8), (82, 60, 0x4f9), (83, 60, 0x4fa), (82, 61, 0x4fb),
               (83, 61, 0x4fc), (80, 62, 0x4fd), (81, 62, 0x4fe), (80, 63, 0x4ff), (81, 63, 0x500), (80, 64, 0x501),
               (81, 64, 0x502), (80, 65, 0x503), (81, 65, 0x504), (82, 64, 0x509), (83, 64, 0x50a), (82, 65, 0x50b),
               (83, 65, 0x50c), (82, 62, 0x505), (83, 62, 0x506), (82, 63, 0x507), (83, 63, 0x508), (84, 61, 0x118),
               (84, 62, 0x118), (84, 63, 0x118), (85, 60, 0x118), (85, 61, 0x118), (85, 63, 8), (85, 64, 8),
               (86, 60, 0xd9), (86, 61, 0x18), (85, 62, 0x13), (84, 64, 0x118)]
HIVE_OPEN = [(78, 60, 0x48a), (79, 60, 0x48b), (78, 61, 0x48c), (79, 61, 0x50e), (78, 62, 0x4ee), (78, 63, 0x4f0),
             (79, 62, 0x510), (79, 63, 0x511), (79, 64, 0x512), (78, 64, 0x11a), (78, 65, 0x11c), (79, 65, 0x11d),
             (80, 60, 0x513), (80, 61, 0x515), (81, 61, 0x516), (82, 60, 0x517), (83, 60, 0x518), (82, 61, 0x519),
             (83, 61, 0x51a), (80, 62, 0x51b), (81, 62, 0x51c), (80, 63, 0x51d), (81, 63, 0x51e), (80, 64, 0x51f),
             (81, 64, 0x520), (80, 65, 0x521), (81, 65, 0x522), (82, 64, 0x527), (83, 64, 0x528), (82, 65, 0x529),
             (83, 65, 0x52a), (82, 62, 0x523), (83, 62, 0x524), (82, 63, 0x525), (83, 63, 0x526), (84, 61, 0x118),
             (84, 62, 0x118), (84, 63, 0x118), (85, 60, 0x118), (85, 61, 0x118), (85, 63, 8), (85, 64, 8),
             (86, 60, 0xd9), (86, 61, 0x18), (85, 62, 0x13), (84, 64, 0x118)]
GRAVE_CLOSED = [(36, 21, 0x52b), (37, 21, 0x52c), (36, 22, 0x52d), (37, 22, 0x52e), (36, 23, 0x52f), (37, 23, 0x530),
                (36, 24, 0x531), (37, 24, 0x532), (35, 21, 0x53b), (34, 21, 0x53c)]
GRAVE_OPEN = [(36, 21, 0x533), (37, 21, 0x534), (36, 22, 0x535), (37, 22, 0x536), (36, 23, 0x537), (37, 23, 0x538),
              (36, 24, 0x539), (37, 24, 0x53a), (35, 21, 0x53b), (34, 21, 0x53c)]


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
    # the squares the warps' closed tiles cover, as the sectors have them: each warp's open look (T_Pass3 leaves its
    # tile out once the player's pTownWarps has its bit)
    covered = {'catacombs': [(48, 20)], 'caves': [(16, 68), (16, 70)], 'hell': [(x, 78) for x in range(36, 46)]}
    opened = {}
    for name, tiles in covered.items():
        squares = sorted({(x + dx, y + dy) for x, y in tiles for dx in (0, 1) for dy in (0, 1)})
        opened[name] = [[x, y, P[y][x]] for x, y in squares]
    for x, y, t in [(48, 20, 320), (16, 68, 332), (16, 70, 331), (60, 70, 71)] + [(x, 78, 1 + x % 4) for x in range(36, 46)]:
        p = til[t - 1]
        P[y][x], P[y][x + 1], P[y + 1][x], P[y + 1][x + 1] = p
    # Hellfire's Hive and Crypt (town.cpp TownCloseHive, TownCloseGrave: dPiece, one more than the pillar), closed as
    # a new game shows them; TownOpenHive and TownOpenGrave are their open look
    for x, y, d in HIVE_CLOSED + GRAVE_CLOSED:
        P[y][x] = d - 1
    opened['hive'] = [[x, y, d - 1] for x, y, d in HIVE_OPEN]
    opened['crypt'] = [[x, y, d - 1] for x, y, d in GRAVE_OPEN]
    for name, xi, yi in [('sector1s', 46, 46), ('sector2s', 46, 0), ('sector3s', 0, 46), ('sector4s', 0, 0)]:
        w, h, rows = d1gfx.dun(a.read('levels\\towndata\\%s.dun' % name))
        for j in range(h):
            for i in range(w):
                if not rows[j][i]:  # a sector's empty megatile is the game's pillar 218
                    for dy in (0, 1):
                        for dx in (0, 1):
                            P[yi + 2 * j + dy][xi + 2 * i + dx] = 218
    lj['squares']['sol'] = [[sol[p] for p in row] for row in P]
    lj['note'] = ('Assembled from sector1s-4s.dun on Hellfire\'s town tiles; entrances to the Catacombs, Caves and Hell, '
                  'the Hive and the Crypt closed, the well clean; square_sets: their open looks.')
    lj['square_sets'] = {name: [[x, y, p, sol[p] if 0 <= p < len(sol) else 0] for x, y, p in sq]
                         for name, sq in opened.items()}
    return lj


if __name__ == '__main__':
    main()
