#!/usr/bin/env python3
"""Render Old Tristram from the player's DIABDAT.MPQ to one PNG (step 2's first goal).

    python tools/render_town.py <install>/DIABDAT.MPQ [--out out/old_tristram.png] [--hellfire <install>/hellfire/hellfire.mpq]

The town is assembled the way the game does it on a new game: a 112 x 112 pillar grid filled with the grass pillar,
the four sector layouts (sector1s..sector4s.dun) at their places, then the entrances to the Catacombs, Caves and
Hell shown closed and the well clean. With --hellfire it uses Hellfire's town tiles (nlevels\\towndata), which add
the Hive and Crypt entrances (shown closed). Placement constants follow the game (DevilutionX's town.cpp was the
reference). Output goes to out/, which git ignores.
"""
import argparse
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from mpq import MPQ  # noqa: E402
import d1gfx  # noqa: E402

GRID = 112
SECTORS = [('sector1s', 46, 46), ('sector2s', 46, 0), ('sector3s', 0, 46), ('sector4s', 0, 0)]


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('diabdat')
    ap.add_argument('--hellfire')
    ap.add_argument('--out', default='out/old_tristram.png')
    ap.add_argument('--crop', type=int, nargs=4, metavar=('X0', 'Y0', 'X1', 'Y1'), default=(0, 0, 92, 92),
                    help='pillar-grid rectangle to draw (default: the 92 x 92 the sectors cover)')
    args = ap.parse_args()

    d = MPQ(args.diabdat)
    tiles_from = d
    tdir = 'levels\\towndata\\'
    if args.hellfire:
        tiles_from = MPQ(args.hellfire)
        tdir = 'nlevels\\towndata\\'
    pal = d1gfx.palette(d.read('levels\\towndata\\town.pal'))
    rend = d1gfx.PillarRenderer(tiles_from.read(tdir + 'town.cel'), tiles_from.read(tdir + 'town.min'), 16)
    til = d1gfx.megatiles(tiles_from.read(tdir + 'town.til'))

    piece = [[426] * GRID for _ in range(GRID)]  # piece[x][y]

    def fill_tile(x, y, t):  # t: 1-based megatile
        a, b, c, e = til[t - 1]
        piece[x][y], piece[x + 1][y], piece[x][y + 1], piece[x + 1][y + 1] = a, b, c, e

    for name, xi, yi in SECTORS:
        w, h, rows = d1gfx.dun(d.read('levels\\towndata\\%s.dun' % name))
        for j in range(h):
            for i in range(w):
                t = rows[j][i]
                x, y = xi + 2 * i, yi + 2 * j
                if t:
                    fill_tile(x, y, t)
                else:
                    piece[x][y] = piece[x + 1][y] = piece[x][y + 1] = piece[x + 1][y + 1] = 218
    fill_tile(48, 20, 320)            # Catacombs entrance, closed
    fill_tile(16, 68, 332)            # Caves entrance, closed
    fill_tile(16, 70, 331)
    for x in range(36, 46):           # Hell entrance, closed (the game picks 1-4 at random per tile)
        fill_tile(x, 78, 1 + x % 4)
    fill_tile(60, 70, 71)             # the well, clean

    x0, y0, x1, y1 = args.crop
    grid = {(x, y): piece[x][y] for x in range(x0, x1) for y in range(y0, y1)}
    img = d1gfx.render_grid(rend, grid, pal)
    os.makedirs(os.path.dirname(args.out) or '.', exist_ok=True)
    img.save(args.out)
    print('wrote %s (%d x %d, %d pillars, %d distinct)' % (args.out, img.width, img.height, len(grid),
                                                          len(set(grid.values()))))


if __name__ == '__main__':
    main()
