#!/usr/bin/env python3
"""Step 4, the first converter: Diablo I / Hellfire sprites (CEL, CL2) to Diablo II DC6, plus colour tables and
palettes, into out/d2/. Every file is read back and compared pixel for pixel.

    python tools/convert_sprites.py --listfile LISTFILE DIABDAT.MPQ [hellfire.mpq hfmonk.mpq ...]
                                    [--match SUBSTRING ...] [--out out/d2]

What it writes:
- out/d2/<the file's own path>.dc6 for every sprite (players, monsters, towners, missiles, objects, items, the
  interface), the level tilesets excepted (they stay Diablo I pillars: PIPELINE.md decision 1). Where a .cel and a
  .cl2 of the same name exist, the .cl2 is used. Frames are cropped to their pixels; the offsets keep them in place.
- Palette indices are kept as Diablo I's. The sprites only use the half of the palette every level shares
  (decision 3), so out/d2/pal/<palette>.dat (Diablo II's pal.dat layout: 256 BGR triplets) of any level palette
  shows them right; no colour is lost to re-quantising.
- Directions: groups of 8 are reordered from Diablo I's order (S, SW, W, NW, N, NE, E, SE) to Diablo II's
  (SW, NW, NE, SE, S, W, N, E).
- Offsets: x is relative to the frame's centre, y is the frame's bottom row relative to the bottom of Diablo I's
  frame, which Diablo I draws at the bottom corner of the unit's floor square. The engine's whole-sprite mode
  places it from there.
- Colour variants: a folder's TRN tables become one <folder>/palshift.dat (the tables in name order, 256 bytes
  each, as Diablo II's palshift.dat) and are listed in the manifest.
- Timing is not in the files (Diablo I keeps frame delays in code); the manifest records frame counts, and the
  20 -> 25 ticks retiming is applied when the Darkening data tables are written.
- out/d2/manifest.json: every converted file with directions, frames, sizes and failures.
"""
import argparse
import json
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from mpq import MPQ  # noqa: E402
import d1sprite  # noqa: E402
import dc6  # noqa: E402

ART_FIX = {k.lower(): v for k, v in json.load(open(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'rules',
            'art_fix.json'), encoding='utf-8')).items() if not k.startswith('about')}
D1_TO_D2_DIRS = [1, 3, 5, 7, 0, 2, 4, 6]  # D2 direction k is D1 direction D1_TO_D2_DIRS[k]
TILESET_CELS = ('l1.cel', 'l2.cel', 'l3.cel', 'l4.cel', 'l5.cel', 'l6.cel', 'town.cel')


def crop(frame):
    w, h, rows = frame
    ys = [y for y in range(h) if any(c is not None for c in rows[y])]
    if not ys:
        return (1, 1, [[None]]), (0, 0)
    xs = [x for y in ys for x in range(w) if rows[y][x] is not None]
    x0, x1, y0, y1 = min(xs), max(xs) + 1, ys[0], ys[-1] + 1
    out = [r[x0:x1] for r in rows[y0:y1]]
    # offsets: x from the full frame's centre, y of the cropped bottom row from the full frame's bottom
    return (x1 - x0, y1 - y0, out), (x0 - w // 2, -(h - y1))


def to_dc6(raw, k, fix=None):
    """One sprite's file (k: its lower-case path, which says CEL or CL2 and finds its fix) -> the DC6's bytes, read
    back and compared. convert/ (the player's converter) does the same, byte for byte (tools/convert_recipe.py)."""
    gs = d1sprite.groups(raw)
    cl2 = k.endswith('.cl2')
    fix = ART_FIX.get(k, {}) if fix is None else fix  # a sprite Blizzard stored wrongly (rules/art_fix.json)
    dirs = [[d1sprite.decode(f, cl2, fix.get('width')) for f in g] for g in gs]
    if len(dirs) == 8:
        dirs = [dirs[i] for i in D1_TO_D2_DIRS]
    cropped, offs = [], {}
    for di, d in enumerate(dirs):
        row = []
        for fi, fr in enumerate(d):
            c, o = crop(fr)
            o = (o[0] + fix.get('dx', 0), o[1] + fix.get('dy', 0))
            row.append(c)
            offs[(di, fi)] = o
        cropped.append(row)
    order = [(di, fi) for di, d in enumerate(cropped) for fi in range(max(len(x) for x in cropped))]
    pos = {'i': 0}

    def offset(w, h):
        key = order[pos['i']]
        pos['i'] += 1
        return offs.get(key, (0, 0))
    data = dc6.write(cropped, offset)
    back = dc6.read(data)
    for di, d in enumerate(cropped):
        for fi, (w, h, rows) in enumerate(d):
            bw, bh, brows, _, _ = back[di][fi]
            if (bw, bh) != (w, h) or brows != rows:
                raise ValueError('read-back differs at direction %d frame %d' % (di, fi))
    return data


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('archives', nargs='+')
    ap.add_argument('--listfile', required=True)
    ap.add_argument('--match', nargs='*')
    ap.add_argument('--out', default='out/d2')
    ap.add_argument('--seconds', type=float, default=0,
                    help='stop after this long and write what is done; a later run continues where it stopped')
    args = ap.parse_args()
    import time
    t0 = time.time()
    archives = [MPQ(p) for p in args.archives]
    names = {}
    for l in open(args.listfile, encoding='latin-1'):
        n = l.strip().replace('/', '\\')
        if n:
            names.setdefault(n.lower(), n)

    def find(n):
        for a in archives:
            if a.has(n):
                return a
        return None

    present = {k: v for k, v in names.items() if find(v)}
    sprites = []
    for k in sorted(present):
        if not k.endswith(('.cel', '.cl2')):
            continue
        if k.startswith(('levels\\', 'nlevels\\')) and k.rsplit('\\', 1)[1] in TILESET_CELS:
            continue
        if k.endswith('.cel') and k[:-4] + '.cl2' in present:
            continue
        if args.match and not any(m.lower() in k for m in args.match):
            continue
        sprites.append(k)

    mpath = os.path.join(args.out, 'manifest.json')
    manifest = {'direction_order': 'Diablo II: SW, NW, NE, SE, S, W, N, E (from Diablo I S, SW, W, NW, N, NE, E, SE)',
                'files': {}, 'failed': {}, 'palshift': {}, 'palettes': []}
    if os.path.exists(mpath):  # continue an earlier run
        old = json.load(open(mpath))
        manifest['files'] = old.get('files', {})
        manifest['failed'] = old.get('failed', {})
    done = 0
    stopped = False
    for k in sprites:
        n = present[k]
        if n in manifest['files'] or n in manifest['failed']:
            done += 1
            continue
        if args.seconds and time.time() - t0 > args.seconds:
            stopped = True
            break
        try:
            raw = find(n).read(n)
            data = to_dc6(raw, k)
            dirs = [[d1sprite.decode(f, k.endswith('.cl2'), ART_FIX.get(k, {}).get('width')) for f in g]
                    for g in d1sprite.groups(raw)]
            out = os.path.join(args.out, *n.replace('\\', '/').split('/'))
            out = out.rsplit('.', 1)[0] + '.dc6'
            os.makedirs(os.path.dirname(out), exist_ok=True)
            open(out, 'wb').write(data)
            full = sorted({(f[0], f[1]) for g in dirs for f in g})
            manifest['files'][n] = {'dc6': os.path.relpath(out, args.out).replace('\\', '/'), 'directions': len(dirs),
                                    'frames': max(len(g) for g in dirs), 'd1_frame_sizes': full[:4],
                                    'bytes': len(data)}
            done += 1
            if done % 100 == 0:
                print('%d / %d' % (done, len(sprites)), flush=True)
        except Exception as e:  # noqa: BLE001
            manifest['failed'][n] = str(e)
            print('FAILED %s: %s' % (n, e), flush=True)

    if stopped:
        json.dump(manifest, open(mpath, 'w'), indent=1, sort_keys=True)
        print('stopped after %.0f s: %d of %d sprites done; run again to continue' % (time.time() - t0, done,
                                                                                    len(sprites)))
        return
    # colour tables
    folders = {}
    for k, n in present.items():
        if k.endswith('.trn'):
            folders.setdefault(k.rsplit('\\', 1)[0], []).append(n)
    for folder, trns in sorted(folders.items()):
        trns.sort(key=str.lower)
        blob = b''.join(find(t).read(t)[:256] for t in trns)
        out = os.path.join(args.out, *present_case(folder, names).split('\\'), 'palshift.dat')
        os.makedirs(os.path.dirname(out), exist_ok=True)
        open(out, 'wb').write(blob)
        manifest['palshift'][folder] = [t.rsplit('\\', 1)[1] for t in trns]
    # palettes, as pal.dat (BGR)
    for k, n in sorted(present.items()):
        if k.endswith('.pal') and k.startswith(('levels\\', 'nlevels\\')):
            d = find(n).read(n)[:768]
            bgr = bytes(b for i in range(256) for b in (d[i * 3 + 2], d[i * 3 + 1], d[i * 3]))
            out = os.path.join(args.out, 'pal', k.replace('\\', '_')[:-4] + '.dat')
            os.makedirs(os.path.dirname(out), exist_ok=True)
            open(out, 'wb').write(bgr)
            manifest['palettes'].append(os.path.relpath(out, args.out).replace('\\', '/'))
    json.dump(manifest, open(mpath, 'w'), indent=1, sort_keys=True)
    print('finished: converted %d of %d sprites, %d failed; %d colour-table folders; %d palettes; manifest in %s'
          % (len(manifest['files']), len(sprites), len(manifest['failed']), len(manifest['palshift']), len(manifest['palettes']),
             os.path.join(args.out, 'manifest.json')))


def present_case(folder, names):
    """The folder as the listfile spells it (first name found under it)."""
    for k, n in names.items():
        if k.startswith(folder + '\\'):
            return n[:len(folder)]
    return folder


if __name__ == '__main__':
    main()
