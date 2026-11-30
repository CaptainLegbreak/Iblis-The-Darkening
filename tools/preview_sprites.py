#!/usr/bin/env python3
"""Sprite previews (step 2): decode CEL/CL2 sprites from the player's archives to PNG sheets in out/sprites/.

    python tools/preview_sprites.py --listfile LISTFILE ARCHIVE [ARCHIVE ...] [--match SUBSTRING ...] [--trn]

Each sheet is one sprite file: a row per direction (group), a column per frame, drawn with the town palette
(sprites use the palette half every level shares; see PIPELINE.md decision 3). With --trn, every TRN table in the
same folder as a sprite also gets a recoloured sheet. Without --match, a default set: one of each class's
animation sets, the Monk, a few monsters with their colour variants, the towners, the item graphics.
"""
import argparse
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from mpq import MPQ  # noqa: E402
import d1gfx  # noqa: E402
import d1sprite  # noqa: E402

DEFAULT = [
    'plrgfx\\warrior\\wls\\wlsas.cl2', 'plrgfx\\warrior\\wls\\wlswl.cl2', 'plrgfx\\warrior\\whs\\whsat.cl2',
    'plrgfx\\rogue\\rlb\\rlbat.cl2', 'plrgfx\\sorceror\\smt\\smtqm.cl2', 'plrgfx\\monk\\mht\\mhtat.cl2',
    'monsters\\zombie\\zombiew.cl2', 'monsters\\skelaxe\\sklaxa.cl2', 'monsters\\falspear\\phalla.cl2',
    'monsters\\diablo\\diabloa.cl2', 'towners\\smith\\smithn.cel',
    'data\\inv\\objcurs.cel',
]


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('archives', nargs='+')
    ap.add_argument('--listfile', required=True)
    ap.add_argument('--match', nargs='*')
    ap.add_argument('--trn', action='store_true')
    ap.add_argument('--out', default='out/sprites')
    args = ap.parse_args()
    archives = [MPQ(p) for p in args.archives]
    names = sorted({l.strip().replace('/', '\\') for l in open(args.listfile, encoding='latin-1') if l.strip()},
                   key=str.lower)
    pal = d1gfx.palette(archives[0].read('levels\\towndata\\town.pal'))

    def find(n):
        for a in archives:
            if a.has(n):
                return a
        return None

    want = DEFAULT if not args.match else [n for n in names if n.lower().endswith(('.cel', '.cl2'))
                                             and any(m.lower() in n.lower() for m in args.match)]
    os.makedirs(args.out, exist_ok=True)
    ok = bad = 0
    for n in want:
        a = find(n)
        if not a:
            print('missing', n)
            continue
        cl2 = n.lower().endswith('.cl2')
        try:
            gs = d1sprite.groups(a.read(n))
            frames = []
            for g in gs:
                row = []
                hint = None
                for f in g:
                    w, h, rows = d1sprite.decode(f, cl2)
                    row.append((w, h, rows))
                frames.append(row)
            cols = None if len(frames) > 1 else min(16, len(frames[0]))
            if cols:  # one group: wrap into rows of 16
                flat = frames[0]
                frames = [flat[i:i + cols] for i in range(0, len(flat), cols)]
            base = os.path.join(args.out, n.replace('\\', '_').rsplit('.', 1)[0])
            d1sprite.sheet(frames, pal, columns=cols).save(base + '.png')
            sizes = sorted({(f[0], f[1]) for r in frames for f in r})
            print('%-40s %d group(s), %d frames, sizes %s' % (n, len(gs), sum(len(g) for g in gs),
                                                            sizes[:3] + (['...'] if len(sizes) > 3 else [])))
            if args.trn or not args.match:
                folder = n.rsplit('\\', 1)[0].lower() + '\\'
                for t in names:
                    if t.lower().startswith(folder) and t.lower().endswith('.trn') and find(t):
                        table = d1sprite.trn(find(t).read(t))
                        d1sprite.sheet(frames, pal, table=table, columns=cols).save(
                            base + '__' + t.rsplit('\\', 1)[1].rsplit('.', 1)[0] + '.png')
                        print('   + colour variant', t)
            ok += 1
        except Exception as e:
            bad += 1
            print('FAILED', n, e)
    print('%d decoded, %d failed; sheets in %s' % (ok, bad, args.out))


if __name__ == '__main__':
    main()
