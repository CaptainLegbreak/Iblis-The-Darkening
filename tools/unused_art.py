"""Diablo I's and Hellfire's unused inventory pictures, found in the player's own files and drawn on one sheet.

  python tools/unused_art.py --diabdat <path>/DIABDAT.MPQ

A picture is used when an item row names it (out/tables/hellfire/items.tsv), a unique sets it (its INVCURS power,
unique_items.tsv) or the game's code sets it (rules/unused_art.json, code_sets). The rest are checked against the
list in rules/unused_art.json and drawn from the converted pictures (out/d2/data/inv/objcurs.dc6, Objcurs2.dc6,
tools/convert_ui.py) with the town palette: out/previews/unused_item_pictures.png and out/tables/unused_art.tsv
(index, size in inventory squares, what it looks like, its use). Never committed.
"""
import argparse
import csv
import json
import os
import sys

sys.path.insert(0, os.path.dirname(__file__))
import d1gfx  # noqa: E402
import dc6  # noqa: E402
from mpq import MPQ  # noqa: E402

HERE = os.path.dirname(__file__)
FIRST_ITEM = 12      # objcurs.cel's first 12 frames are the cursors
OBJCURS = 179        # objcurs.cel's frames; Hellfire's objcurs2.cel holds the rest


def picture_labels(game):
    layout = json.load(open(os.path.join(HERE, "exetables_layout.json"), encoding="utf-8"))
    for prog in layout.values():
        if prog.get("name") == game:
            f = [f for f in prog["tables"]["items"]["fields"] if f["name"] == "cursorGraphic"][0]
            return {v: int(k) for k, v in f["labels"].items()}
    raise SystemExit("no %s layout" % game)


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--diabdat", required=True, help="DIABDAT.MPQ, for the town palette")
    ap.add_argument("--tables", default="out/tables/hellfire")
    ap.add_argument("--inv", default="out/d2/data/inv")
    ap.add_argument("--rules", default=os.path.join(HERE, "..", "rules", "unused_art.json"))
    ap.add_argument("--out", default="out")
    a = ap.parse_args()
    R = json.load(open(a.rules, encoding="utf-8"))
    labels = picture_labels("hellfire")
    used = set(R["code_sets"]["indices"])
    for r in csv.DictReader(open(os.path.join(a.tables, "items.tsv"), encoding="utf-8"), delimiter="\t"):
        c = r["cursorGraphic"]
        used.add(int(c) if c.isdigit() else labels[c])
    for r in csv.DictReader(open(os.path.join(a.tables, "unique_items.tsv"), encoding="utf-8"), delimiter="\t"):
        for k in range(6):
            if r.get("power%d" % k) == "INVCURS":
                used.add(int(r["power%d.value1" % k]))
    sheets = [dc6.read(open(os.path.join(a.inv, n), "rb").read())[0] for n in ("objcurs.dc6", "Objcurs2.dc6")]
    total = len(sheets[0]) - FIRST_ITEM + len(sheets[1])

    def frame(i):
        f = i + FIRST_ITEM
        return sheets[0][f - 1] if f <= OBJCURS else sheets[1][f - OBJCURS - 1]
    unused = [i for i in range(total) if i not in used]
    listed = {int(k) for k in R["pictures"]}
    problems = ["%d is unused but not in rules/unused_art.json" % i for i in unused if i not in listed]
    problems += ["%d is in rules/unused_art.json but used" % i for i in sorted(listed) if i not in unused]

    from PIL import Image, ImageDraw
    pal = d1gfx.palette(MPQ(a.diabdat).read("levels\\towndata\\town.pal"))
    cw, ch, cols = 70, 112, 10
    out = Image.new("RGB", (cols * cw, ((len(unused) + cols - 1) // cols) * ch), (28, 24, 20))
    d = ImageDraw.Draw(out)
    rows = []
    for n, i in enumerate(unused):
        w, h, px, _, _ = frame(i)
        im = Image.new("RGBA", (w, h), (0, 0, 0, 0))
        put = im.load()
        for y, line in enumerate(px):
            for x, v in enumerate(line):
                if v is not None:
                    put[x, y] = tuple(pal[v][:3]) + (255,)
        x0, y0 = (n % cols) * cw, (n // cols) * ch
        out.paste(im, (x0 + (cw - w) // 2, y0 + 4 + (90 - h) // 2), im)
        info = R["pictures"].get(str(i), {})
        d.text((x0 + 4, y0 + ch - 16), str(i) + (" *" if info.get("use") else ""), fill=(220, 200, 150))
        rows.append({"index": i, "squares": "%dx%d" % (max(1, round(w / 28)), max(1, round(h / 28))),
                     "looks": info.get("looks", ""), "hellfire": info.get("hellfire", ""), "use": info.get("use", "")})
    os.makedirs(os.path.join(a.out, "previews"), exist_ok=True)
    out.resize((out.width * 2, out.height * 2), Image.NEAREST).save(
        os.path.join(a.out, "previews", "unused_item_pictures.png"))
    os.makedirs(os.path.join(a.out, "tables"), exist_ok=True)
    with open(os.path.join(a.out, "tables", "unused_art.tsv"), "w", encoding="utf-8", newline="") as f:
        w = csv.DictWriter(f, list(rows[0]), delimiter="\t", lineterminator="\n")
        w.writeheader()
        w.writerows(rows)
    print("%d of %d pictures unused, %d given a use; %d problems" % (
        len(unused), total, sum(1 for r in rows if r["use"]), len(problems)))
    for p in problems:
        print("  " + p)


if __name__ == "__main__":
    main()
