#!/usr/bin/env python3
"""Lists the overlays and missiles in the player's Diablo II archives that no row of overlay.txt or missiles.txt names (docs/CUT_GRAPHICS.md).

    python3 tools/cut_graphics.py <Diablo II folder>"""
import glob
import os
import re
import sys

from mpq import MPQ

TABLES = {"overlays": ("Overlay", "Filename"), "missiles": ("Missiles", "CelFile")}


def main(folder):
    archives = {os.path.basename(p).lower(): MPQ(p) for p in glob.glob(os.path.join(folder, "*.[mM][pP][qQ]"))}
    pictures = {}
    for name, a in archives.items():
        if not a.has("(listfile)"):
            continue
        for line in a.read("(listfile)").decode("latin-1").splitlines():
            m = re.match(r"data\\global\\(overlays|missiles)\\(.*)\.(dcc|dc6)$", line.strip().lower())
            if m:
                pictures.setdefault(m.groups()[:2], name)
    for kind, (table, column) in TABLES.items():
        path = "data\\global\\excel\\%s.txt" % table
        a = next(archives[n] for n in ("patch_d2.mpq", "d2exp.mpq", "d2data.mpq") if n in archives and archives[n].has(path))
        rows = [r.split("\t") for r in a.read(path).decode("latin-1").splitlines()]
        c = rows[0].index(column)
        used = {re.sub(r"\.(dcc|dc6)$", "", r[c].lower()) for r in rows[1:] if len(r) > c}
        for (k, picture), name in sorted(pictures.items()):
            if k == kind and picture not in used:
                print("%s\t%s\t%s" % (kind, picture, name))


if __name__ == "__main__":
    main(sys.argv[1])
