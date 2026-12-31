#!/usr/bin/env python3
"""Diablo I's DUN layouts again, for the Darkening's native dungeon generators (native/README.md).

    python tools/d1_duns.py LEVELS OUT

LEVELS is a pack's converted level folder (data/global/darkening/art/levels, from tools/build.py), where
convert_levels.py keeps each DUN as level JSON. OUT is the engine mod folder. Each DUN the generators load is written
back in Diablo I's own format to data/global/darkening/levels/dun/<tileset>/<name>.dun: width and height (uint16),
the megatiles (uint16 each, rows top first), then each extra layer the DUN had (items, monsters, objects,
transparency) at twice the resolution. The generators read them as Diablo I reads the originals. They are Blizzard's
data, rebuilt on the player's machine from his own files: never committed.
"""
import json
import os
import struct
import sys

# the DUNs Devilution's generators and their quest set pieces load (drlg_l1.cpp ... drlg_l4.cpp, quests.cpp)
# the cut quests', The Darkening 2's alone (main's cut: the names of those in the pack): lair is Diablo's own, bz_ are Belzebub's
# (tools/belzebub_maps.py)
CUT_DUNS = {'Lair of the Worms': {'l3': ['lair']}, "The Butcher's Chamber": {'l2': ['bz_vilepit']},
            "Horazon's Sanctum": {'l1': ['bz_sanctum', 'bz_pit', 'bz_hall']},
            "Lights in the Wood": {'l3': ['bz_tunnelo48x48'], 'town': ['bz_forest48x48']},
            "Island of the Sunless Sea": {'l3': ['bz_iossent', 'bz_iossisl']},
            "Shadowfang": {'l3': ['bz_rofo96x96'], 'l4': ['bz_hfent']},
            "The Fallen Angel": {'l4': ['bz_temple1']}}
DUNS = {
    'l1': ['banner1', 'banner2', 'skngdo', 'rnd6', 'vile1', 'vile2', 'sklkng1', 'sklkng2'],   # sklkng: Leoric's tomb   # vile1, vile2: Lazarus's lair (LoadSetMap)
    'l2': ['blind1', 'blind2', 'blood1', 'blood2', 'bonestr1', 'bonestr2', 'bonecha1', 'bonecha2'],   # bonecha: the Chamber of Bone
    'l3': ['anvil', 'foulwatr'],   # foulwatr: the Poisoned Water Supply
    'town': [],
    'l4': ['vile1', 'warlord', 'warlord2', 'diab1', 'diab2a', 'diab2b', 'diab3a', 'diab3b', 'diab4a', 'diab4b'],
}
# ours: the sick villager's house of Pepin's errand, two rooms of the Cathedral's megatiles (the engine's walls: 26 a door, 18 to 24 the walls with earth behind)
HOUSE = [[4, 2, 2, 26, 2, 2, 2, 23],
         [1, 13, 13, 13, 13, 13, 13, 18],
         [1, 13, 13, 13, 13, 13, 13, 18],
         [1, 13, 13, 13, 13, 13, 13, 18],
         [4, 2, 2, 2, 2, 26, 2, 18],
         [1, 13, 13, 13, 13, 13, 13, 18],
         [1, 13, 13, 13, 13, 13, 13, 18],
         [1, 13, 13, 13, 13, 13, 13, 18],
         [1, 13, 13, 13, 13, 13, 13, 18],
         [24, 19, 19, 19, 19, 19, 19, 20]]
LAYERS = ['items', 'monsters', 'objects', 'transparency']


def dun_bytes(level):
    m = level['megatiles']
    w, h = m['width'], m['height']
    words = [w, h] + [v for row in m['rows'] for v in row]
    for name in LAYERS:
        if name not in level:
            break
        layer = [0] * (4 * w * h)
        for e in level[name]:
            layer[e['x'] + 2 * w * e['y']] = e['id']
        words += layer
    return struct.pack('<%dH' % len(words), *words)


def main(levels, out, cut=()):
    written = 0
    for tileset, names in DUNS.items():
        names = names + [n for q, d in CUT_DUNS.items() if q in cut for n in d.get(tileset, [])]
        if not names:
            continue
        odir = os.path.join(out, 'data', 'global', 'darkening', 'levels', 'dun', tileset)
        os.makedirs(odir, exist_ok=True)
        for name in names:
            src = os.path.join(levels, tileset, name + '.json')
            if not os.path.exists(src):
                sys.exit('%s is missing: convert the levels first (tools/%s)' % (src, 'belzebub_maps.py' if name.startswith('bz_') else 'convert_levels.py'))
            open(os.path.join(odir, name + '.dun'), 'wb').write(dun_bytes(json.load(open(src))))
            written += 1
    if 'Errands (5)' in cut:
        empty = {name: [] for name in LAYERS}
        with open(os.path.join(out, 'data', 'global', 'darkening', 'levels', 'dun', 'l1', 'dk_house.dun'), 'wb') as f:
            f.write(dun_bytes(dict(empty, megatiles={'width': len(HOUSE[0]), 'height': len(HOUSE), 'rows': HOUSE})))
        written += 1
    print('d1_duns: %d DUN layouts written' % written)


if __name__ == '__main__':
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    main(sys.argv[1], sys.argv[2])
