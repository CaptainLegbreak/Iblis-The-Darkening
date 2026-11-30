#!/usr/bin/env python3
"""Step 1 of the pipeline: list what the player's Diablo I and Hellfire archives hold, by kind.

    python tools/inventory.py --listfile LISTFILE ARCHIVE [ARCHIVE ...] [--out out/inventory.json]

ARCHIVE is DIABDAT.MPQ and, for Hellfire, hellfire.mpq, hfmonk.mpq, hfmusic.mpq, hfvoice.mpq (and the optional
hfbard.mpq / hfbarb.mpq, which the design leaves out). Diablo I's archives carry no (listfile), so the names come
from LISTFILE: one archive path per line, backslashes or slashes. A community Diablo I listfile works; names it
gets wrong are simply not found.

It prints, per archive and per file kind (by extension), how many listed names exist, their total size, and how
many of the archive's files no listed name accounts for. The JSON (--out, default out/inventory.json) has every
found name with its size and flags; it goes in out/, which git ignores, because the names and sizes describe the
player's own files.
"""
import argparse
import collections
import json
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from mpq import MPQ  # noqa: E402

KINDS = {
    '.cel': 'sprite (CEL)', '.cl2': 'sprite (CL2)', '.pal': 'palette', '.trn': 'colour translation',
    '.til': 'tile (megatile)', '.min': 'tile (pillar)', '.sol': 'tile solidity', '.amp': 'automap',
    '.dun': 'level layout', '.wav': 'sound', '.smk': 'video', '.txt': 'text', '.bin': 'data',
}


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('archives', nargs='+')
    ap.add_argument('--listfile', required=True)
    ap.add_argument('--out', default='out/inventory.json')
    args = ap.parse_args()

    names = []
    with open(args.listfile, encoding='latin-1') as f:
        for line in f:
            n = line.strip().replace('/', '\\')
            if n and not n.startswith('#'):
                names.append(n)
    names = sorted(set(names), key=str.lower)

    report = {}
    for path in args.archives:
        with MPQ(path) as a:
            found = {}
            for n in names:
                i = a.info(n)
                if i is not None:
                    found[n] = i
            by_kind = collections.defaultdict(lambda: [0, 0])
            for n, i in found.items():
                k = KINDS.get(os.path.splitext(n)[1].lower(), 'other (%s)' % (os.path.splitext(n)[1].lower() or 'none'))
                by_kind[k][0] += 1
                by_kind[k][1] += i['size']
            total = a.entry_count()
            name = os.path.basename(path)
            print('%s: %d files in the archive, %d named by the listfile, %d unnamed'
                  % (name, total, len(found), total - len(found)))
            for k, (cnt, size) in sorted(by_kind.items(), key=lambda x: -x[1][1]):
                print('  %-22s %6d files %12d bytes' % (k, cnt, size))
            report[name] = {'files': total, 'named': len(found),
                            'kinds': {k: {'files': c, 'bytes': s} for k, (c, s) in by_kind.items()},
                            'names': found}
    os.makedirs(os.path.dirname(args.out) or '.', exist_ok=True)
    with open(args.out, 'w') as f:
        json.dump(report, f, indent=1, sort_keys=True)
    print('wrote', args.out)


if __name__ == '__main__':
    main()
