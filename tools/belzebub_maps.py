#!/usr/bin/env python3
"""Belzebub's maps of Diablo's cut quests, for The Darkening 2 (owner, 2026-12-29; docs/CUT_QUESTS.md, "The places").

    python tools/belzebub_maps.py BELZEBUB LEVELS

BELZEBUB is the player's own install of "Diablo 1 HD MOD (Belzebub)" by Noktis (the folder with Belzebub.exe), read only.
LEVELS is a pack's converted level folder (data/global/darkening/art/levels, from tools/build.py): each map is written
there as level JSON beside Diablo's own, as tools/convert_levels.py writes those, its name with "bz_" in front, and
Belzebub's two palettes as they are. The maps are built from Diablo I's own megatiles, so Diablo's tilesets draw them.
They are Noktis's work, rebuilt on the player's machine from his own files: never committed.
"""
import json
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from mpq import MPQ  # noqa: E402
import convert_levels  # noqa: E402
import d1gfx  # noqa: E402

# tileset (ours): its folder in Belzebub's data.mpq, and the maps
MAPS = {'l1': ('l1data', ['voidpieces', 'pit', 'soul1', 'soul2']),
        'l2': ('l2data', ['arcportal', 'vilepit']),
        'l3': ('l3data', ['iossent', 'iossisl', 'rofc96x96', 'rofo96x96', 'tunnelc48x48', 'tunnelo48x48']),
        'l4': ('l4data', ['hfent', 'temple1', 'temple2']),
        'town': ('towndata', ['forest48x48'])}
FLOOR = 13            # the Cathedral's plain floor


def sanctum(kit):
    """Horazon's Sanctum, 40 by 40: Belzebub's voidpieces is a kit whose walkways it joins at random over the dark; here they are joined once,
    ours, from its own pieces: the pillared platform one comes in on, a crossing, a walled room on each side, the great pillared platform
    above and the gate beyond it. 0 is the dark"""
    m = [[0] * 40 for _ in range(40)]

    def floor(x0, y0, x1, y1):
        for y in range(y0, y1 + 1):
            for x in range(x0, x1 + 1):
                m[y][x] = FLOOR

    def piece(kx, ky, w, h, x, y):
        for j in range(h):
            m[y + j][x:x + w] = [kit[ky + j][kx + i] or FLOOR for i in range(w)]

    def torch(x, y):
        m[y][x], m[y + 1][x], m[y + 1][x + 1] = 129, 130, 128
    floor(16, 31, 23, 38)                                     # the way in
    piece(8, 1, 5, 5, 17, 32)
    floor(19, 24, 20, 31)
    floor(16, 17, 22, 23)                                     # the crossing
    for x, y in ((17, 18), (18, 18), (20, 18), (21, 18), (17, 19), (21, 19), (17, 21), (21, 21), (17, 22), (18, 22), (20, 22), (21, 22)):
        m[y][x] = 0
    floor(12, 20, 15, 21), floor(12, 20, 13, 26), floor(8, 25, 13, 26)   # west, to the first room
    floor(1, 22, 8, 28)
    piece(15, 71, 5, 4, 2, 23)
    floor(23, 19, 27, 20), floor(26, 14, 27, 20), floor(27, 14, 30, 15)  # east, to the second
    floor(30, 11, 37, 18)
    piece(16, 63, 4, 5, 32, 12)
    floor(19, 13, 20, 16), floor(13, 13, 20, 14), floor(13, 9, 14, 14)   # north, to the great platform
    floor(6, 2, 14, 9)
    piece(21, 1, 6, 5, 7, 3)
    floor(15, 4, 22, 5), floor(21, 4, 22, 8), floor(21, 7, 27, 8)        # and on to the gate
    floor(27, 3, 33, 8)
    piece(15, 2, 4, 4, 29, 4)
    for x, y in ((22, 32), (7, 27), (30, 17), (6, 8), (33, 7), (15, 37)):
        torch(x, y)
    return m


def hall(kit):
    """the great hall of the kit, its circle and its four arms, the two long ones three squares shorter so that it fits Diablo's 40 by 40"""
    rows = [list(kit[y][35:68]) for y in range(34, 79) if y not in (47, 48, 49, 65, 66, 67)]
    rows[22][28] = DOOR   # the haven's, an open arch in the kit
    return rows


DOOR = 26   # the Cathedral's door in a wall along x


def pit(rows):
    """the Pit: where Belzebub's own secret doors shut its inner hall off, north and south, plain ones"""
    rows = [list(r) for r in rows]
    rows[8][16] = rows[23][18] = DOOR
    return rows


PALETTES = [('l3', 'l3data', 'l3hforge.pal'), ('town', 'towndata', 'forest.pal')]


def chamber(rows):
    """The chamber of the four stones: his cave mouth is two pieces of wall alone on open floor, with no rock behind them, so it looks sideways
    (owner, 2026-12-30). Ours is two columns wider and two rows higher: a hill of rock joined to the chamber's north-east corner, and the cave
    mouth in the middle of its face, with wall on both sides as Diablo's own have."""
    top = [[7, 7, 7, 7, 7, 5, 2, 2, 14, 7], [7, 7, 7, 7, 7, 4, 8, 8, 9, 7], list(rows[0][:5]) + [6, 8, 8, 47, 7]]
    ours = ((3, 8, 46, 7), (4, 8, 9, 7), (13, 10, 12, 7), (14, 7, 7, 7), (12, 7, 7, 7), (7, 7, 7, 7), (7, 7, 7, 7))
    return top + [list(r[:6]) + list(o) for r, o in zip(rows[1:], ours)]


# the Caves' plain walls and stair faces: which corners of the megatile are floor, 8 north, 4 east, 2 west, 1 south
CORNERS = {8: (0,), 11: (1,), 3: (2,), 10: (3,), 1: (4,), 9: (5,), 12: (6, 7), 6: (8,), 13: (9, 11), 4: (10,), 2: (12,), 14: (13,), 5: (14,),
           7: (15,), 47: (5,), 46: (5,)}
JOINS_SEEN = {('rof', (38, 65))}   # by the River of Flame's lava, drawn and looked at: one smooth rock


def open_joins(rows):
    """-> the places where two of the Caves' walls stand side by side and don't join."""
    bad = []
    for y, row in enumerate(rows):
        for x, t in enumerate(row):
            for dx, dy, ends in ((1, 0, ((4, 8), (1, 2))), (0, 1, ((2, 8), (1, 4)))):
                if y + dy >= len(rows) or x + dx >= len(row):
                    continue
                a, b = CORNERS.get(t), CORNERS.get(rows[y + dy][x + dx])
                if a and b and not any(all(bool(p & i) == bool(q & j) for i, j in ends) for p in a for q in b):
                    bad.append((x, y, t, rows[y + dy][x + dx]))
    return bad


def main(install, levels):
    path = os.path.join(install, 'Data', 'game_data', 'data.mpq')
    if not os.path.exists(path):
        sys.exit('%s is missing: BELZEBUB is the folder with Belzebub.exe' % path)
    m = MPQ(path)
    written = 0
    for tileset, (folder, names) in MAPS.items():
        base = os.path.join(levels, tileset)
        til = d1gfx.megatiles(open(os.path.join(base, tileset + '.til'), 'rb').read())
        sol = open(os.path.join(base, tileset + '.sol'), 'rb').read()
        for name in names:
            data = m.read('levels\\%s\\%s.dun' % (folder, name))
            w, h, rows = d1gfx.dun(data)
            if name == 'pit':
                rows = pit(rows)
            if name == 'iossent':
                rows = chamber(rows)
                w, h = len(rows[0]), len(rows)
            bad = [j for j in open_joins(rows) if (name[:3], j[:2]) not in JOINS_SEEN] if tileset == 'l3' else []
            if bad:
                sys.exit('%s: walls that do not join: %s' % (name, bad))
            top = max(max(r) for r in rows)
            if top > len(til):
                sys.exit('%s: megatile %d, and our %s has %d' % (name, top, tileset, len(til)))
            level = convert_levels.level_json('bz_' + name, tileset, til, sol, w, h, [list(r) for r in rows],
                                              convert_levels.dun_layers(data, w, h))
            for layer in convert_levels.LAYERS:   # Belzebub's have none; Diablo's own loaders read them all the same
                level.setdefault(layer, [])
            with open(os.path.join(base, 'bz_%s.json' % name), 'w') as f:
                json.dump(level, f)
            written += 1
    base = os.path.join(levels, 'l1')
    til, sol = d1gfx.megatiles(open(os.path.join(base, 'l1.til'), 'rb').read()), open(os.path.join(base, 'l1.sol'), 'rb').read()
    kit = [list(r) for r in d1gfx.dun(m.read('levels\\l1data\\voidpieces.dun'))[2]]
    for name, rows in (('sanctum', sanctum(kit)), ('hall', hall(kit))):
        level = convert_levels.level_json('bz_' + name, 'l1', til, sol, len(rows[0]), len(rows), rows, {})
        level.update({layer: [] for layer in convert_levels.LAYERS})
        with open(os.path.join(base, 'bz_%s.json' % name), 'w') as f:
            json.dump(level, f)
        written += 1
    for tileset, folder, name in PALETTES:
        with open(os.path.join(levels, tileset, 'bz_' + name), 'wb') as f:
            f.write(m.read('levels\\%s\\%s' % (folder, name)))
    print('belzebub_maps: %d maps and %d palettes written' % (written, len(PALETTES)))


if __name__ == '__main__':
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    main(sys.argv[1], sys.argv[2])
