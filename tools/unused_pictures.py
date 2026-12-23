"""Diablo's inventory pictures that no item of 1.0 has (rules/unused_art.json), for the items of the classes as Diablo II classes:
made as tools/translate_items.py and engine_pack.py make the others (one DC6 a picture, on its squares' full size, in Diablo
II's colours), and the lines that have the native converter make them on the player's PC (docs/CONVERTER.md).

    python tools/unused_pictures.py --check PACK ART D2PAL    makes some of 1.0's own pictures and compares them with PACK's

Called by tools/engine_pack.py with --classes diablo2. A picture's file is its number in rules/unused_art.json and 12 (Diablo's
cursors come first in objcurs.cel): 130, the flail, is invd1_142."""
import json
import os
import sys
import zlib

import dc6
import translate_items

HERE = os.path.dirname(os.path.abspath(__file__))
INV = "data\\global\\items\\darkening\\inv\\invd1_%03d.dc6"
SHEETS = (("objcurs.dc6", "DIABDAT.MPQ", "data\\inv\\objcurs.cel"), ("objcurs2.dc6", "hellfire.mpq", "Data\\Inv\\Objcurs2.CEL"))
D1_PAL, D2_PAL = "levels\\l1data\\l1.pal", "data\\global\\palette\\act1\\pal.dat"


def sheets(art):
    folder = os.path.join(art, "data", "global", "darkening", "art", "data", "inv")
    return [dc6.read(open(os.path.join(folder, s[0]), "rb").read())[0] for s in SHEETS]


def picture(sheet, frame, table):
    """frame (as the file's number) -> (its DC6, its recipe line's fields after the file)"""
    s, i = (0, frame - 1) if frame <= 179 else (1, frame - 180)
    w, h, rows, ox, oy = sheet[s][i]
    ys = [y for y in range(h) if any(c is not None for c in rows[y])]
    xs = [x for y in ys for x in range(w) if rows[y][x] is not None]
    cells = (max(xs) // 28 + 1, (h - 1 - min(ys)) // 28 + 1) if ys else (1, 1)
    fw, fh, full = translate_items.full_picture(w, h, rows, ox, oy, cells)
    at = [(x, y) for y in range(fh) for x in range(fw) if full[y][x] is not None]
    x0, y0 = min(x for x, _ in at), min(y for _, y in at)
    full = [[None if c is None else table[c] for c in r] for r in full]
    data = dc6.write([[(fw, fh, full)]], offset=lambda w, h: (0, 0))
    return data, ("%s|DIABDAT.MPQ|d2data.mpq" % SHEETS[s][1], "%s|%s|%s" % (SHEETS[s][2], D1_PAL, D2_PAL), "sprites=1", "remap=1",
                  "pad=0.%d:%d:%d:%d:%d:0:0" % (i, fw, fh, x0, y0))


def table_of(art, d2_pal):
    from player_sprites import remap_table
    return remap_table(os.path.join(art, "data", "global", "darkening", "art", "pal", "levels_l1data_l1.dat"), d2_pal)


def write(art, d2_pal, out):
    """the unused pictures 1.0's pack hasn't, into out -> (recipe lines, expected lines)"""
    rules = json.load(open(os.path.join(HERE, "..", "rules", "unused_art.json"), encoding="utf-8"))["pictures"]
    sheet, table, recipe, expected = sheets(art), table_of(art, d2_pal), [], []
    for n in sorted(int(k) + 12 for k in rules):
        rel = INV % n
        path = os.path.join(out, *rel.split("\\"))
        if os.path.exists(path):
            continue
        data, line = picture(sheet, n, table)
        os.makedirs(os.path.dirname(path), exist_ok=True)
        open(path, "wb").write(data)
        recipe.append("\t".join(("dc6pad", rel) + line))
        expected.append("%s\t%d\t%08x" % (rel, len(data), zlib.crc32(data) & 0xFFFFFFFF))
    return recipe, expected


if __name__ == "__main__":
    pack, art, pal = sys.argv[2:5]
    sheet, table, bad = sheets(art), table_of(art, pal), []
    lines = {l.split("\t")[1]: l.rstrip("\n").split("\t") for l in open(os.path.join(HERE, "..", "mod", "convert", "recipe.txt"),
                                                                     encoding="latin-1") if l.startswith("dc6pad")}
    done = 0
    for n in range(12, 239):
        rel = INV % n
        p = os.path.join(pack, *rel.split("\\"))
        if os.path.exists(p) and rel in lines:
            data, line = picture(sheet, n, table)
            done += 1
            if data != open(p, "rb").read() or tuple(lines[rel][2:]) != line:
                bad.append((n, tuple(lines[rel][2:]), line))
    print("%d pictures of 1.0 made again, %d otherwise" % (done, len(bad)))
    for b in bad[:20]:
        print(b)
