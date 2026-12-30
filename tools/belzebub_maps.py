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
PALETTES = [('l3', 'l3data', 'l3hforge.pal'), ('town', 'towndata', 'forest.pal')]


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
    for tileset, folder, name in PALETTES:
        with open(os.path.join(levels, tileset, 'bz_' + name), 'wb') as f:
            f.write(m.read('levels\\%s\\%s' % (folder, name)))
    print('belzebub_maps: %d maps and %d palettes written' % (written, len(PALETTES)))


if __name__ == '__main__':
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    main(sys.argv[1], sys.argv[2])
