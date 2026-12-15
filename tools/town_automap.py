#!/usr/bin/env python3
"""Writes native/src/town_automap.h: Old Tristram's automap grid and tile shapes from a DevilutionX checkout.

    python3 tools/town_automap.py DEVILUTIONX_DIR

DevilutionX's assets/levels/towndata/automap.dun (a 40 x 40 grid of automap tile ids laid over the town, its square
x, y at the town's square 8 + 2x, 8 + 2y) and automap.amp (each id's shape and flags) are DevilutionX's own work, under
the Sustainable Use License as native/ is. Diablo's single player has no town map; the Darkening shows this one in Old
Tristram (owner, 2026-12-15).
"""
import os
import struct
import sys


def main():
    src = os.path.join(sys.argv[1], 'assets', 'levels', 'towndata')
    data = open(os.path.join(src, 'automap.dun'), 'rb').read()
    w, h = struct.unpack('<HH', data[:4])
    assert (w, h) == (40, 40), (w, h)
    tiles = [struct.unpack('<H', data[4 + 2 * i:6 + 2 * i])[0] for i in range(w * h)]
    amp_data = open(os.path.join(src, 'automap.amp'), 'rb').read()
    amp = [struct.unpack('<H', amp_data[i:i + 2])[0] for i in range(0, len(amp_data), 2)]
    lines = [
        "/* Old Tristram's automap, from DevilutionX (assets/levels/towndata/automap.dun and automap.amp,",
        " * diasurgical/devilutionX, under the Sustainable Use License as this folder; see ../LICENSE.md and ../CHANGES.md).",
        " * Diablo's single player shows no town map; DevilutionX drew one, a 40 x 40 grid of automap tiles over the town",
        " * (its square x, y at the town's square 8 + 2x, 8 + 2y), the tile ids its automap.amp gives shapes. Made by",
        " * tools/town_automap.py; numbers only. */",
        "static const unsigned short kTownAutomapDun[40 * 40] = {  /* rows: [y * 40 + x] */",
    ]
    for j in range(h):
        lines.append('\t' + ', '.join(str(v) for v in tiles[j * w:(j + 1) * w]) + ',')
    lines.append('};')
    lines.append('static const unsigned short kTownAutomapAmp[%d] = {  /* tile id - 1: shape (low byte), flags (high byte) */'
                 % len(amp))
    for i in range(0, len(amp), 16):
        lines.append('\t' + ', '.join('0x%04X' % v for v in amp[i:i + 16]) + ',')
    lines.append('};')
    out = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'native', 'src', 'town_automap.h')
    open(out, 'w').write('\n'.join(lines) + '\n')


if __name__ == '__main__':
    main()
