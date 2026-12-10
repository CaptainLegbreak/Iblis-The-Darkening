#!/usr/bin/env python3
"""Step 4, sound and video: the WAV sounds, music and speech and the SMK cinematics, unchanged, into out/d2/media/.
The movies play as they are (Iblis Engine keeps the Smacker player); the sounds are rewritten as 16-bit 22,050 Hz,
the only format Diablo II plays, when the pack is made (tools/d2_wav.py, run by tools/engine_pack.py). Resumable like convert_sprites.py: --seconds
stops early, the next run continues.

    python tools/extract_media.py --listfile LISTFILE ARCHIVE [ARCHIVE ...] [--out out/d2/media] [--seconds 160]
"""
import argparse
import json
import os
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from mpq import MPQ  # noqa: E402


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('archives', nargs='+')
    ap.add_argument('--listfile', required=True)
    ap.add_argument('--out', default='out/d2/media')
    ap.add_argument('--seconds', type=float, default=0)
    args = ap.parse_args()
    t0 = time.time()
    names = sorted({l.strip().replace('/', '\\') for l in open(args.listfile, encoding='latin-1') if l.strip()},
                   key=str.lower)
    names = [n for n in names if n.lower().endswith(('.wav', '.smk'))]
    mpath = os.path.join(args.out, 'media.json')
    done = json.load(open(mpath)) if os.path.exists(mpath) else {}
    todo = []
    seen = set()
    for path in args.archives:
        a = MPQ(path)
        for n in names:
            if n.lower() not in seen and a.has(n):
                seen.add(n.lower())
                todo.append((a, os.path.basename(path), n))
    stopped = False
    for a, an, n in todo:
        if n.lower() in done:
            continue
        if args.seconds and time.time() - t0 > args.seconds:
            stopped = True
            break
        out = os.path.join(args.out, *n.lower().split('\\'))
        os.makedirs(os.path.dirname(out), exist_ok=True)
        data = a.read(n)
        open(out, 'wb').write(data)
        done[n.lower()] = {'archive': an, 'bytes': len(data)}
    os.makedirs(args.out, exist_ok=True)
    json.dump(done, open(mpath, 'w'), indent=0, sort_keys=True)
    total = sum(v['bytes'] for v in done.values())
    print('%s: %d of %d files (%.0f MB)%s' % ('stopped' if stopped else 'finished', len(done), len(todo), total / 1e6,
                                             '; run again to continue' if stopped else ''))


if __name__ == '__main__':
    main()
