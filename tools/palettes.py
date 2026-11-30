#!/usr/bin/env python3
"""Compare every PAL palette in the player's archives (decision 3): which colour indices all palettes share and
which differ, palette by palette. Writes out/palettes.png (one row of 256 swatches per palette, the shared indices
marked) and out/palettes.txt; both describe the player's own files, so they stay in out/.

    python tools/palettes.py --listfile LISTFILE <install>/DIABDAT.MPQ [<install>/hellfire/hellfire.mpq ...]
"""
import argparse
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from mpq import MPQ  # noqa: E402


def ranges(idx):
    """[1,2,3,7,8] -> '1-3, 7-8'."""
    out, start, prev = [], None, None
    for i in sorted(idx):
        if start is None:
            start = prev = i
        elif i == prev + 1:
            prev = i
        else:
            out.append((start, prev))
            start = prev = i
    if start is not None:
        out.append((start, prev))
    return ', '.join('%d' % a if a == b else '%d-%d' % (a, b) for a, b in out) or '-'


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('archives', nargs='+')
    ap.add_argument('--listfile', required=True)
    ap.add_argument('--out', default='out')
    args = ap.parse_args()
    names = [l.strip().replace('/', '\\') for l in open(args.listfile, encoding='latin-1')]
    names = sorted({n for n in names if n.lower().endswith('.pal')}, key=str.lower)
    pals = []
    for path in args.archives:
        a = MPQ(path)
        for n in names:
            if a.has(n):
                d = a.read(n)
                if len(d) >= 768:
                    pals.append(('%s:%s' % (os.path.basename(path), n), [tuple(d[i * 3:i * 3 + 3]) for i in range(256)]))
    ref_name, ref = next(p for p in pals if p[0].lower().endswith('levels\\towndata\\town.pal'))
    every = [i for i in range(256) if all(p[1][i] == ref[i] for p in pals)]
    # The in-game level palettes: levels\ and nlevels\, without the grey 'palg' variants and the cutscene ones.
    level = [p for p in pals if p[0].split(':')[1].lower().startswith(('levels\\', 'nlevels\\l'))
             and 'palg' not in p[0].lower()]
    shared = [i for i in range(256) if all(p[1][i] == ref[i] for p in level)]
    lines = ['%d palettes. Indices identical in all of them: %d (%s)' % (len(pals), len(every), ranges(every)),
             'Indices identical in the %d level palettes (town, Cathedral, Catacombs, Caves, Hell, Hive, Crypt; '
             'no cutscene or grey "palg" ones): %d (%s)' % (len(level), len(shared), ranges(shared)), '',
             'Per palette, the indices that differ from %s:' % ref_name]
    for n, p in pals:
        diff = [i for i in range(256) if p[i] != ref[i]]
        lines.append('  %-50s %3d differ: %s' % (n, len(diff), ranges(diff)))
    # groups of identical palettes
    groups = {}
    for n, p in pals:
        groups.setdefault(tuple(p), []).append(n)
    lines += ['', '%d distinct palettes:' % len(groups)]
    for g in groups.values():
        lines.append('  ' + ', '.join(g))
    os.makedirs(args.out, exist_ok=True)
    open(os.path.join(args.out, 'palettes.txt'), 'w').write('\n'.join(lines) + '\n')
    print('\n'.join(lines))
    try:
        from PIL import Image, ImageDraw
    except ImportError:
        return
    sw, lab = 6, 330
    img = Image.new('RGB', (lab + 256 * sw, (len(pals) + 1) * 14 + 4), (32, 32, 32))
    dr = ImageDraw.Draw(img)
    for i in shared:
        dr.rectangle([lab + i * sw, 0, lab + i * sw + sw - 1, 8], fill=(255, 255, 255))
    dr.text((4, 0), 'white = shared by every level palette', fill=(255, 255, 255))
    for r, (n, p) in enumerate(pals):
        y = 14 + r * 14
        dr.text((4, y), n.split(':')[1][-48:], fill=(220, 220, 220))
        for i, c in enumerate(p):
            dr.rectangle([lab + i * sw, y, lab + i * sw + sw - 1, y + 12], fill=c)
    img.save(os.path.join(args.out, 'palettes.png'))
    print('wrote', os.path.join(args.out, 'palettes.png'))


if __name__ == '__main__':
    main()
