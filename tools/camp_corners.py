"""The Rogue Encampment's empty corners: where tools/d1_levels.py puts the way in to Old Tristram ("wayInAt",
Iblis-Engine 0434).

The camp is one of four maps (lvlprest.txt "Act 1 - Town 1": TownN1, TownE1, TownS1 and TownW1, the gate north, east,
south or west), each the same palisade of 30 by 23 tiles at another place in the level. For each map this reads its
.ds1 from the player's Diablo II (its walls and the NPCs and objects placed in it) and, near each of the palisade's four
corners (within 9 tiles), finds the tile farthest from any wall, tent, NPC or object; it prints them with that distance
and the spot in sub-tiles from the level's corner (5 x tile + 2, the tile's middle), as the manifest takes it.

    python3 tools/camp_corners.py --d2-data "D:\\Diablo II"
"""
import argparse
import math
import os
import struct
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import mpq  # noqa: E402

MAPS = ("N", "E", "S", "W")   # lvlprest.txt "Act 1 - Town 1" File1 to File4: the order the engine's picked map counts


def read_ds1(b):
    """A .ds1's size, wall layers (tile, orientation) and objects ((type, id, x, y) in sub-tiles)."""
    o = 0

    def i():
        nonlocal o
        v = struct.unpack_from("<i", b, o)[0]
        o += 4
        return v
    ver = i()
    w, h = i() + 1, i() + 1
    if ver >= 8:
        i()
    tag_type = i() if ver >= 10 else 0
    if ver >= 3:
        for _ in range(i()):
            o = b.index(b"\0", o) + 1
    if 9 <= ver <= 13:
        o += 8
    n_walls = i() if ver >= 4 else 1
    n_floors = i() if ver >= 16 else 1

    def layer():
        nonlocal o
        a = struct.unpack_from("<%dI" % (w * h), b, o)
        o += 4 * w * h
        return a
    walls = []
    for _ in range(n_walls):
        walls.append((layer(), layer()))
    for _ in range(n_floors + 1 + (1 if tag_type in (1, 2) else 0)):   # floors, shadow, tags
        layer()
    objs = []
    if ver >= 2:
        for _ in range(i()):
            t, n, x, y = i(), i(), i(), i()
            if ver > 5:
                i()
            objs.append((t, n, x, y))
    return w, h, walls, objs


def palisade(w, h, cells):
    """The palisade's corners (x0, y0, x1, y1) in tiles: its first column of wall 12 or more long and its first row
    25 or more long, and the camp's 30 by 23 from there."""
    def longest(cells_of):
        best, run = 0, 0
        for c in cells_of:
            run = run + 1 if c else 0
            best = max(best, run)
        return best
    x0 = min(x for x in range(w) if longest((x, y) in cells for y in range(h)) >= 12)
    y0 = min(y for y in range(h) if longest((x, y) in cells for x in range(w)) >= 25)
    return x0, y0, x0 + 30, y0 + 23


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--d2-data", required=True, help="the player's Diablo II folder (its d2data.mpq)")
    a = ap.parse_args()
    archives = [mpq.MPQ(os.path.join(a.d2_data, n)) for n in ("Patch_D2.mpq", "d2data.mpq")
                if os.path.exists(os.path.join(a.d2_data, n))]
    for m in MAPS:
        path = "data\\global\\tiles\\act1\\town\\town%s1.ds1" % m
        b = None
        for arc in archives:
            try:
                b = arc.read(path)
            except Exception:
                b = None
            if b:
                break
        if not b:
            print("%s: no %s" % (m, path))
            continue
        w, h, walls, objs = read_ds1(b)
        cells = {(k % w, k // w) for tiles, orient in walls for k in range(w * h) if tiles[k] and orient[k] & 0xFF}
        x0, y0, x1, y1 = palisade(w, h, cells)
        things = [(x / 5, y / 5) for t, n, x, y in objs] + [(x + 0.5, y + 0.5) for x, y in cells]
        out = []
        for name, (cx, cy) in (("north", (x0, y0)), ("east", (x1, y0)), ("south", (x1, y1)), ("west", (x0, y1))):
            best = None
            for px in range(x0 + 1, x1):
                for py in range(y0 + 1, y1):
                    if math.hypot(px - cx, py - cy) > 9:
                        continue
                    clear = min(math.hypot(tx - px - 0.5, ty - py - 0.5) for tx, ty in things)
                    if not best or clear > best[0]:
                        best = (clear, px, py)
            out.append("%s %.1f tiles clear at tile %d,%d = [%d, %d]" % (name, best[0], best[1], best[2],
                                                                          5 * best[1] + 2, 5 * best[2] + 2))
        print("Town%s1 (palisade %d,%d to %d,%d): %s" % (m, x0, y0, x1, y1, "; ".join(out)))


if __name__ == "__main__":
    main()
