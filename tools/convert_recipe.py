#!/usr/bin/env python3
"""The native converter's recipe (docs/CONVERTER.md): what convert/ must make on the player's machine, and how.

    python tools/convert_recipe.py --pack <a built pack> --listfile LISTFILE DIABDAT.MPQ [hellfire.mpq ...]
        [--out mod/convert]

Run by a maintainer on his own copy, after the Python pipeline built the pack (README; tools/engine_pack.py). For each
of the pack's files the converter makes, it finds the file in Diablo's or Hellfire's archives and the operation that
turns it into the pack's file, does that operation here and checks the result is the pack's file byte for byte. It
writes two files the mod ships (paths, operations and numbers only, no art or sound):

- recipe.txt: one line a file, tab-separated: the operation, the file in the pack, the archive (its name as the
  manifest's "convert" sources give it) and the file in it.
- expected.txt: the file in the pack, its size and CRC-32, which the converter checks what it made against.

The operations so far (the order of work in docs/CONVERTER.md):
  copy   the archive's file as it is (the videos; sounds already 16-bit at 22,050 Hz)
  wav16  a sound rewritten as 16-bit 22,050 Hz (tools/d2_wav.py)
"""
import argparse
import os
import sys
import tempfile
import zlib

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
from mpq import MPQ  # noqa: E402
import d2_wav  # noqa: E402

# Where the pack keeps Diablo's media: its folder in the pack -> the same path in the archives (tools/pack_assets.py)
MEDIA_ROOTS = (("data/global/sfx/darkening/", ".wav"), ("data/global/darkening/media/", (".wav", ".smk")))


def wav16(data):
    """tools/d2_wav.py's conversion, on bytes."""
    with tempfile.NamedTemporaryFile(suffix=".wav", delete=False) as f:
        f.write(data)
        path = f.name
    try:
        d2_wav.convert(path)
        return open(path, "rb").read()
    finally:
        os.unlink(path)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("archives", nargs="+", help="Diablo's DIABDAT.MPQ first, then Hellfire's archives")
    ap.add_argument("--pack", required=True, help="the pack the Python pipeline built (tools/engine_pack.py --out)")
    ap.add_argument("--listfile", required=True)
    ap.add_argument("--out", default=os.path.join(HERE, "..", "mod", "convert"))
    a = ap.parse_args()

    archives = [(os.path.basename(p), MPQ(p)) for p in a.archives]
    names = {}
    for line in open(a.listfile, encoding="latin-1"):
        n = line.strip().replace("/", "\\")
        if n:
            names.setdefault(n.lower(), n)

    def source(d1):
        """The first archive holding d1 (Diablo's before Hellfire's), as the Python steps read them."""
        n = names.get(d1.lower(), d1)
        for an, arc in archives:
            if arc.has(n):
                return an, n, arc
        return None

    recipe, expected, problems = [], [], []
    for root, exts in MEDIA_ROOTS:
        top = os.path.join(a.pack, *root.split("/"))
        for dirpath, _, files in os.walk(top):
            for fn in sorted(files):
                if not fn.lower().endswith(exts):
                    continue
                full = os.path.join(dirpath, fn)
                rel = os.path.relpath(full, a.pack).replace(os.sep, "\\")
                d1 = os.path.relpath(full, top).replace(os.sep, "\\")
                want = open(full, "rb").read()
                found = source(d1)
                if not found:
                    problems.append("%s: no %s in the archives" % (rel, d1))
                    continue
                an, n, arc = found
                raw = arc.read(n)
                if raw == want:
                    op = "copy"
                elif fn.lower().endswith(".wav") and wav16(raw) == want:
                    op = "wav16"
                else:
                    problems.append("%s: %s in %s doesn't become it by any operation" % (rel, n, an))
                    continue
                recipe.append((op, rel, an, n))
                expected.append((rel, len(want), zlib.crc32(want) & 0xFFFFFFFF))

    os.makedirs(a.out, exist_ok=True)
    with open(os.path.join(a.out, "recipe.txt"), "w", encoding="latin-1", newline="\n") as f:
        f.write("# operation\tfile in the pack\tarchive\tfile in the archive (tools/convert_recipe.py)\n")
        for r in sorted(recipe, key=lambda r: r[1].lower()):
            f.write("\t".join(r) + "\n")
    with open(os.path.join(a.out, "expected.txt"), "w", encoding="latin-1", newline="\n") as f:
        f.write("# file in the pack\tsize\tCRC-32 (tools/convert_recipe.py)\n")
        for rel, size, crc in sorted(expected, key=lambda e: e[0].lower()):
            f.write("%s\t%d\t%08x\n" % (rel, size, crc))
    ops = {}
    for r in recipe:
        ops[r[0]] = ops.get(r[0], 0) + 1
    print("%d files (%s); %d problems" % (len(recipe), ", ".join("%s %d" % kv for kv in sorted(ops.items())),
                                          len(problems)))
    for p in problems[:30]:
        print("  " + p)


if __name__ == "__main__":
    main()
