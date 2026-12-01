"""A mock-up of the classic (Diablo I) inventory screen with Diablo II's extras, from the player's own files.

  python tools/preview_classic_ui.py --d2 "../../Diablo II"

Draws Diablo I's character panel, the classic inventory (tools/classic_inventory.py) holding Diablo II items, the
weapon-swap tabs, Diablo I's gold-drop box, and Diablo I's control panel with the belt's extra rows above it, on a
640 x 480 screen, numbered for discussion. Writes out/previews/inv/classic_ui.png (never committed).
"""
import argparse
import csv
import json
import os
import sys

sys.path.insert(0, os.path.dirname(__file__))
import dc6  # noqa: E402
from mpq import MPQ  # noqa: E402

HERE = os.path.dirname(__file__)


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--d2", required=True, help="the Diablo II folder (d2data.mpq, patch_d2.mpq)")
    ap.add_argument("--tables", default="out/tables/hellfire/arrays")
    ap.add_argument("--rules", default=os.path.join(HERE, "..", "rules", "inventory.json"))
    ap.add_argument("--panel", default="inv")
    ap.add_argument("--out", default="out/previews/inv/classic_ui.png")
    a = ap.parse_args()
    from PIL import Image, ImageDraw

    pal = open("out/d2/pal/levels_towndata_town.dat", "rb").read()
    d1 = [(pal[i * 3 + 2], pal[i * 3 + 1], pal[i * 3]) for i in range(256)]
    data = MPQ(os.path.join(a.d2, "d2data.mpq"))
    p2 = data.read("data\\global\\palette\\act1\\pal.dat")
    d2 = [(p2[i * 3 + 2], p2[i * 3 + 1], p2[i * 3]) for i in range(256)]

    def img(raw, palette, fr=0):
        w, h, rows, _, _ = dc6.read(raw)[0][fr]
        im = Image.new("RGBA", (w, h))
        im.putdata([palette[v] + (255,) if v is not None else (0, 0, 0, 0) for r in rows for v in r])
        return im

    def d1img(path, fr=0):
        return img(open(path, "rb").read(), d1, fr)

    def d2item(name):
        for arc in ("patch_d2.mpq", "d2exp.mpq", "d2data.mpq"):
            m = MPQ(os.path.join(a.d2, arc))
            if m.has("data\\global\\items\\%s.dc6" % name):
                return img(m.read("data\\global\\items\\%s.dc6" % name), d2)
        raise KeyError(name)

    L = json.load(open(a.rules, encoding="utf-8"))
    rects = [(int(r["X"]), int(r["Y"]) - 28) for r in csv.DictReader(open(os.path.join(a.tables, "InvRect.tsv")),
                                                                      delimiter="\t")]
    scr = Image.new("RGBA", (640, 480), (20, 16, 12, 255))
    marks = []
    # 1 the character panel, with Diablo I's GOLD box
    ch = d1img("out/d2/data/char.dc6")
    scr.paste(ch, (0, 0), ch)
    marks.append((258, 142, 1))
    # the classic inventory with Diablo II items
    inv = d1img("out/d2/data/inv/classic/%s.dc6" % a.panel)
    scr.paste(inv, (320, 0), inv)
    S = L["classic_slots"]

    def put(name, slot=None, cell=None, size=(1, 1)):
        it = d2item(name)
        if slot:
            s = S[slot]
            x, y, w, h = 320 + s["x"], s["y"], s["w"] * 28, s["h"] * 28
        else:
            x, y = rects[cell]
            w, h = size[0] * 28 + (size[0] - 1), size[1] * 28 + (size[1] - 1)
        scr.paste(it, (x + (w - it.width) // 2, y + (h - it.height) // 2), it)
    for name, slot in (("invhlm", "head"), ("invamu", "amulet"), ("invlbw", "hand_left"), ("invbuc", "hand_right"),
                       ("invstu", "chest"), ("invlbl", "belt"), ("invrin", "ring_left"), ("invrin", "ring_right"),
                       ("invlgl", "gloves"), ("invlbt", "boots")):
        put(name, slot=slot)
    for name, cell, size in (("invhp1", 25, (1, 1)), ("invhp1", 26, (1, 1)), ("invbsc", 27, (1, 1)),
                             ("invbox", 30, (2, 2)), ("invaxe", 33, (2, 3))):
        put(name, cell=cell, size=size)
    marks.append((320 + 160, 255, 5))
    # 2 the weapon-swap tabs: Diablo I's spellbook tabs, narrowed to fit beside the left hand
    def narrow(tab, keep=30, cap=4):
        w, h = tab.size
        c0 = (w - keep) // 2
        out = Image.new("RGBA", (keep + 2 * cap, h))
        out.paste(tab.crop((0, 0, cap, h)), (0, 0))
        out.paste(tab.crop((c0, 0, c0 + keep, h)), (cap, 0))
        out.paste(tab.crop((w - cap, 0, w, h)), (cap + keep, 0))
        return out
    on = narrow(d1img("out/d2/data/spellbkb.dc6", 0))
    book = d1img("out/d2/data/spellbk.dc6")
    off = narrow(book.crop((84, 323, 160, 352)))
    tx = 320 + L["classic_slots"]["hand_left"]["x"] + 2 * 28 + 8
    scr.paste(on, (tx, 14), on)
    scr.paste(off, (tx, 46), off)
    marks.append((tx + 50, 40, 2))
    # 3 Diablo I's control panel; 4 the belt's third and fourth rows above its eight slots
    panel = d1img("out/d2/ctrlpan/panel8.dc6")
    py = 480 - panel.height
    strip = panel.crop((202, 14, 441, 48))
    scr.paste(strip, (202, py + 14 - strip.height + 3), strip)
    scr.paste(panel, (0, py), panel)
    marks.append((452, py + 4, 3))
    # the gold-drop box over the character panel
    gd = d1img("out/d2/ctrlpan/golddrop.dc6")
    scr.paste(gd, (30, 185), gd)
    marks.append((30 + gd.width + 10, 200, 4))
    out = scr.convert("RGB").resize((1280, 960), Image.NEAREST)
    d = ImageDraw.Draw(out)
    for x, y, n in marks:
        d.ellipse([x * 2 - 13, y * 2 - 13, x * 2 + 13, y * 2 + 13], fill=(200, 20, 20), outline=(255, 255, 255))
        d.text((x * 2 - 4, y * 2 - 7), str(n), fill=(255, 255, 255))
    os.makedirs(os.path.dirname(a.out), exist_ok=True)
    out.save(a.out)
    print("-> " + a.out)


if __name__ == "__main__":
    main()
