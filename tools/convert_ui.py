#!/usr/bin/env python3
"""Step 4, the front-end art: the PCX pictures of Diablo I's and Hellfire's menus (title and main menu, hero
select and creation, the multiplayer screens, buttons, scroll bars, fonts, logos, cursor) to DC6 in out/d2/ui_art/,
each with its own palette as pal.dat, and the menu fonts' width tables (font*.bin) copied as they are.

    python tools/convert_ui.py --listfile LISTFILE DIABDAT.MPQ hellfire.mpq [--out out/d2/ui_art]

A PCX is an 8-bit picture with its own 256-colour palette (written as <name>.pal.dat, BGR, beside the DC6). The
DC6 is one frame, fully opaque: the menu code picks a colour key for transparency and cuts sheets (a font's
letters, a button's states) into pieces, so both stay with the front end that draws them. Hellfire's versions
are written to out/d2/ui_art/hellfire/. Read back and compared like the sprites.
"""
import argparse
import io
import json
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from mpq import MPQ  # noqa: E402
import dc6  # noqa: E402


def pcx(data, n=''):
    """A menu picture -> (its one-frame DC6, its palette as pal.dat). convert/ does the same, byte for byte
    (tools/convert_recipe.py)."""
    from PIL import Image
    im = Image.open(io.BytesIO(data))
    if im.mode != 'P':
        raise ValueError('%s: not an 8-bit PCX (%s)' % (n, im.mode))
    w, h = im.size
    px = im.tobytes()
    rows = [list(px[y * w:(y + 1) * w]) for y in range(h)]
    blob = dc6.write([[(w, h, rows)]], lambda fw, fh: (0, 0))
    back = dc6.read(blob)[0][0]
    assert back[2] == rows, n
    pal = im.getpalette()[:768]
    pal += [0] * (768 - len(pal))
    return blob, bytes(c for i in range(256) for c in (pal[i * 3 + 2], pal[i * 3 + 1], pal[i * 3]))


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('diabdat')
    ap.add_argument('hellfire')
    ap.add_argument('--listfile', required=True)
    ap.add_argument('--out', default='out/d2/ui_art')
    args = ap.parse_args()
    names = sorted({l.strip().replace('/', '\\') for l in open(args.listfile, encoding='latin-1') if l.strip()},
                   key=str.lower)
    names = [n for n in names if n.lower().startswith('ui_art\\') and n.lower().endswith(('.pcx', '.bin'))]
    report = {}
    for label, path, sub in (('diablo', args.diabdat, ''), ('hellfire', args.hellfire, 'hellfire')):
        a = MPQ(path)
        odir = os.path.join(args.out, sub)
        os.makedirs(odir, exist_ok=True)
        for n in names:
            if not a.has(n):
                continue
            base = n.rsplit('\\', 1)[1].lower()
            data = a.read(n)
            if base.endswith('.bin'):
                open(os.path.join(odir, base), 'wb').write(data)
                report['%s:%s' % (label, base)] = {'bytes': len(data)}
                continue
            try:
                blob, pal = pcx(data, n)
            except ValueError as e:
                raise SystemExit(str(e))
            stem = base[:-4]
            open(os.path.join(odir, stem + '.dc6'), 'wb').write(blob)
            open(os.path.join(odir, stem + '.pal.dat'), 'wb').write(pal)
            w, h = dc6.read(blob)[0][0][:2]
            report['%s:%s' % (label, base)] = {'size': [w, h]}
    json.dump(report, open(os.path.join(args.out, 'ui_art.json'), 'w'), indent=1, sort_keys=True)
    pictures = sum(1 for k in report if k.endswith('.pcx'))
    print('%d pictures and %d font tables written to %s' % (pictures, len(report) - pictures, args.out))


if __name__ == '__main__':
    main()
