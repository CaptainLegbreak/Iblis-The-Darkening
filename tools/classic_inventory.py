"""The classic (Diablo I) inventory: Diablo I's inventory panel made to hold Diablo II's equipment.

  python tools/classic_inventory.py

Reads the converted inventory panels (out/d2/data/inv/inv*.dc6, from the player's own files), Diablo I's slot
positions (out/tables/<game>/arrays/InvRect.tsv) and the layout in rules/inventory.json. Writes the extended
panels as DC6 (out/d2/data/inv/classic/) with PNG previews, and inventory_classic.tsv: Diablo II's inventory.txt
columns for the classic panel (never committed).

Diablo I's panel (320 x 352) has a head, an amulet, two hands of 2 x 3, a body of 2 x 3 and two rings, then a
10 x 4 grid. Diablo II also has gloves, a belt and boots, and hands of 2 x 4. The slots are rearranged inside Diablo
I's panel at its own size (the layout can also lengthen it, with 'height'); the hand frames gain a row and the new
slots' frames are cut from Diablo I's own frames, so every pixel is Diablo I's.

With "layout": "diablo" (version 1.0, owner 2026-12-15) the panel is Diablo I's own, unchanged: each slot where Diablo
I has it (hands 2 x 3) and no gloves, belt or boots (their rectangles are empty, so nothing can go there). Either way
the screen-left hand is Diablo II's weapon hand (rArm), as Diablo I's left hand holds the weapon.
"""
import argparse
import json
import os
import sys

sys.path.insert(0, os.path.dirname(__file__))
import dc6  # noqa: E402
from translate_monsters import num, tsv, write  # noqa: E402

HERE = os.path.dirname(__file__)


def crop(img, x0, y0, x1, y1):
    return [row[x0:x1] for row in img[y0:y1]]


def paste(img, part, x, y):
    for j, row in enumerate(part):
        if 0 <= y + j < len(img):
            img[y + j][x:x + len(row)] = row


def vstack(*parts):
    out = []
    for p in parts:
        out += [list(r) for r in p]
    return out


def tile(src, w, h):
    """Fill w x h with src, mirrored at every repeat so the seams match."""
    sh, sw = len(src), len(src[0])
    out = []
    for y in range(h):
        ty, fy = divmod(y, sh)
        row = src[fy if ty % 2 == 0 else sh - 1 - fy]
        line = []
        for x in range(w):
            tx, fx = divmod(x, sw)
            line.append(row[fx if tx % 2 == 0 else sw - 1 - fx])
        out.append(line)
    return out


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--game", default="hellfire", choices=("diablo", "hellfire"))
    ap.add_argument("--tables", default="out/tables")
    ap.add_argument("--art", default="out/d2/data/inv")
    ap.add_argument("--palette", default="out/d2/pal/levels_towndata_town.dat")
    ap.add_argument("--rules", default=os.path.join(HERE, "..", "rules", "inventory.json"))
    ap.add_argument("--out", default="out/d2")
    a = ap.parse_args()

    L = json.load(open(a.rules, encoding="utf-8"))
    m = L["frame_margin"]
    cell = L["cell"]
    rect = [(num(r["X"]) - L["panel_x"], num(r["Y"]) - cell) for r in tsv(os.path.join(a.tables, a.game, "arrays",
                                                                                     "InvRect.tsv"))]
    slot = {k: [rect[i] for i in v] for k, v in L["d1_slots"].items()}

    def box(cells):
        xs, ys = [c[0] for c in cells], [c[1] for c in cells]
        return min(xs), min(ys), max(xs) + cell, max(ys) + cell

    pal = open(a.palette, "rb").read()
    rgb = [(pal[i * 3 + 2], pal[i * 3 + 1], pal[i * 3]) for i in range(256)]
    outdir = os.path.join(a.out, "data", "inv", "classic")
    os.makedirs(outdir, exist_ok=True)
    layout = None
    panel_h = L["height"]
    diablo = L.get("layout", "extended") == "diablo"
    for name in L["panels"]:
        path = os.path.join(a.art, name + ".dc6")
        if not os.path.exists(path):
            continue
        w, h, rows, _, _ = dc6.read(open(path, "rb").read())[0][0]
        src = [[v if v is not None else 0 for v in r] for r in rows]
        H = h if diablo else L["height"]
        extra = H - h
        cut = L["grid_band_from"]
        img = [list(r) for r in src[:cut]] + [[0] * w for _ in range(extra)] + [list(r) for r in src[cut:]]
        # stone for the new band and for the slots that move: Diablo I's own plain stone, mirrored
        sx0, sy0, sx1, sy1 = L["stone"]
        stone = crop(src, sx0, sy0, sx1, sy1)
        b = L["border"]
        if extra + L["band_overlap"] > 0:
            paste(img, tile(stone, w - 2 * b, extra + L["band_overlap"]), b, cut - L["band_overlap"])
        for x0 in ((0, w - b) if extra + L["band_overlap"] > 0 else ()):
            paste(img, tile(crop(src, x0, L["border_rows"][0], x0 + b, L["border_rows"][1]), b, extra +
                            L["band_overlap"]), x0, cut - L["band_overlap"])
        # rings leave their places: the stone beside them fills the holes (or the stone patch, if no patches)
        if diablo:
            pass
        elif L.get("patches"):
            for pt in L["patches"]:
                fx0, fy0, fx1, fy1 = pt["from"]
                paste(img, crop(src, fx0, fy0, fx1, fy1), pt["to"][0], pt["to"][1])
        else:
            for k in ("ring_left", "ring_right"):
                x0, y0, x1, y1 = box(slot[k])
                paste(img, tile(stone, x1 - x0 + 2 * m, y1 - y0 + 2 * m), x0 - m, y0 - m)
        # frames, cut from Diablo I's own
        frames = {}
        for k, src_slot in (("hand", "hand_left"), ("chest", "chest"), ("ring", "ring_left")):
            x0, y0, x1, y1 = box(slot[src_slot])
            frames[k] = crop(src, x0 - m, y0 - m, x1 + m, y1 + m)
        hnd = frames["hand"]
        top, mid, bot = hnd[:m + cell], hnd[m + cell:m + 2 * cell], hnd[m + 2 * cell:]
        frames["hand4"] = vstack(top, mid, mid, bot)
        ch = frames["chest"]
        frames["box2x2"] = vstack(hnd[:m + cell], hnd[m + 2 * cell:])
        frames["box2x1"] = vstack(ch[:m + cell], ch[-m:])
        placed = {}
        for k, spec in ({} if diablo else L["classic_slots"]).items():
            x, y = spec["x"], spec["y"]
            if spec["frame"] != "keep":
                paste(img, frames[spec["frame"]], x - m, y - m)
            placed[k] = (x, y, x + spec["w"] * cell, y + spec["h"] * cell)
        if diablo:
            for k in ("head", "amulet", "chest", "hand_left", "hand_right", "ring_left", "ring_right"):
                placed[k] = box(slot[k])
            for k in ("gloves", "boots", "belt"):
                placed[k] = (0, 0, 0, 0)
        placed["grid"] = (rect[L["d1_slots"]["grid_first"][0]][0], rect[L["d1_slots"]["grid_first"][0]][1] + extra,
                          rect[L["d1_slots"]["grid_last"][0]][0] + cell, rect[L["d1_slots"]["grid_last"][0]][1] +
                          cell + extra)
        rows_out = [[v for v in r] for r in img]
        open(os.path.join(outdir, name + ".dc6"), "wb").write(dc6.write([[(w, H, rows_out)]],
                                                                       offset=lambda w_, h_: (0, h_)))
        try:
            from PIL import Image, ImageDraw
            im = Image.new("RGB", (w, H))
            im.putdata([rgb[v] for r in img for v in r])
            im.save(os.path.join(a.out, "..", "previews", "inv", name + "_classic.png") if os.path.isdir(
                os.path.join(a.out, "..", "previews")) else os.path.join(outdir, name + ".png"))
            d = ImageDraw.Draw(im)
            for k, (x0, y0, x1, y1) in placed.items():
                if x1 <= x0:
                    continue
                d.rectangle([x0, y0, x1 - 1, y1 - 1], outline=(255, 0, 0))
            im.resize((w * 2, H * 2), Image.NEAREST).save(os.path.join(outdir, name + "_slots.png"))
        except ImportError:
            pass
        layout = placed
        panel_h = H
    # Diablo II's inventory.txt columns, on screen (the panel at x panel_x, y 0)
    px = L["panel_x"]
    # Diablo I's left hand (drawn on the screen's left) holds the weapon: Diablo II's rArm (body location 4)
    names = {"head": "head", "amulet": "neck", "hand_left": "rArm", "hand_right": "lArm", "chest": "torso",
             "ring_left": "rHand", "ring_right": "lHand", "belt": "belt", "boots": "feet", "gloves": "gloves"}
    row = {"class": "darkening:classic", "invLeft": px, "invRight": px + 320, "invTop": 0,
           "invBottom": panel_h,
           "gridX": 10, "gridY": 4}
    gx0, gy0, gx1, gy1 = layout["grid"]
    row.update(gridLeft=px + gx0, gridRight=px + gx1, gridTop=gy0, gridBottom=gy1, gridBoxWidth=L["grid_box"],
               gridBoxHeight=L["grid_box"])
    for k, col in names.items():
        x0, y0, x1, y1 = layout[k]
        row.update({col + "Left": px + x0, col + "Right": px + x1, col + "Top": y0, col + "Bottom": y1,
                    col + "Width": x1 - x0, col + "Height": y1 - y0})
    rows_t = []
    for panel, classes in L.get("panel_for", {}).items():
        if panel == "about":
            continue
        for c in classes:
            rows_t.append(dict(row, **{"class": c, "panel": "data\\inv\\classic\\" + panel}))
    write(os.path.join(a.out, "tables", "inventory_classic.tsv"), rows_t or [row])
    print("classic inventory: %d panels -> %s; layout -> %s" % (
        len([n for n in L["panels"] if os.path.exists(os.path.join(a.art, n + ".dc6"))]), outdir,
        os.path.join(a.out, "tables", "inventory_classic.tsv")))


if __name__ == "__main__":
    main()
