#!/usr/bin/env python3
"""Render Diablo I's dungeon tilesets from the player's archives to PNG in out/levels/ (step 2).

    python tools/render_dun.py DIABDAT.MPQ [--hellfire hellfire.mpq] TILESET (--dun NAME ... | --atlas)

TILESET is l1 (Cathedral), l2 (Catacombs), l3 (Caves), l4 (Hell), l5 (Crypt, Hellfire) or l6 (Hive, Hellfire).
--dun draws fixed layouts of that tileset (a name as in the archive, e.g. sklkng.dun for King Leoric's tomb);
--atlas draws every megatile of the tileset in rows, which is what the random-level generator builds with.
"""
import argparse
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from mpq import MPQ  # noqa: E402
import d1gfx  # noqa: E402

TILESETS = {
    # key: (archive, folder, base name, palette, pillar blocks)
    'l1': ('d', 'levels\\l1data\\', 'l1', 'levels\\l1data\\l1.pal', 10),
    'l2': ('d', 'levels\\l2data\\', 'l2', 'levels\\l2data\\l2.pal', 10),
    'l3': ('d', 'levels\\l3data\\', 'l3', 'levels\\l3data\\l3.pal', 10),
    'l4': ('d', 'levels\\l4data\\', 'l4', 'levels\\l4data\\l4_1.pal', 16),
    'l5': ('h', 'nlevels\\l5data\\', 'l5', 'nlevels\\l5data\\l5base.pal', 10),
    'l6': ('h', 'nlevels\\l6data\\', 'l6', 'nlevels\\l6data\\l6base.pal', 10),
}


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('diabdat')
    ap.add_argument('tileset', choices=sorted(TILESETS))
    ap.add_argument('--hellfire')
    ap.add_argument('--dun', nargs='*', default=[])
    ap.add_argument('--atlas', action='store_true')
    ap.add_argument('--out', default='out/levels')
    args = ap.parse_args()
    arc, folder, base, palname, blocks = TILESETS[args.tileset]
    d = MPQ(args.diabdat)
    a = d if arc == 'd' else MPQ(args.hellfire)
    pal = d1gfx.palette(a.read(palname))
    rend = d1gfx.PillarRenderer(a.read(folder + base + '.cel'), a.read(folder + base + '.min'), blocks)
    til = d1gfx.megatiles(a.read(folder + base + '.til'))
    os.makedirs(args.out, exist_ok=True)

    def grid_from(rows, w, h):
        grid = {}
        for j in range(h):
            for i in range(w):
                t = rows[j][i]
                if t:
                    p = til[t - 1]
                    for k, (dx, dy) in enumerate(((0, 0), (1, 0), (0, 1), (1, 1))):
                        grid[(2 * i + dx, 2 * j + dy)] = p[k]
        return grid

    for name in args.dun:
        w, h, rows = d1gfx.dun(a.read(folder + name) if a.has(folder + name) else d.read(folder + name))
        grid = grid_from(rows, w, h)
        img = d1gfx.render_grid(rend, grid, pal)
        out = os.path.join(args.out, '%s_%s.png' % (args.tileset, name.rsplit('.', 1)[0]))
        img.save(out)
        print('wrote %s (%d x %d megatiles, %d x %d px)' % (out, w, h, img.width, img.height))
    if args.atlas:
        # Megatiles laid out with a gap of one megatile between them, 16 per row.
        per, gap = 16, 2
        rows = []
        n = len(til)
        hgt = (n + per - 1) // per
        W, H = per * gap, hgt * gap
        layout = [[0] * W for _ in range(H)]
        for t in range(n):
            r, c = divmod(t, per)
            layout[r * gap][c * gap] = t + 1
        img = d1gfx.render_grid(rend, grid_from(layout, W, H), pal)
        out = os.path.join(args.out, '%s_atlas.png' % args.tileset)
        img.save(out)
        print('wrote %s (%d megatiles)' % (out, n))


if __name__ == '__main__':
    main()
