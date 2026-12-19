#!/usr/bin/env python3
"""Build the Darkening's pack from the mod's own tables (mod/) and the player's own game files' art and sound.

    python tools/build.py --d2 "<Diablo II>/patch_d2.mpq"

Everything the mod is (its tables, text and settings) is in mod/. The player supplies only art and sound: run the
converters first, each on his own files (see docs/BUILDING.md: convert_sprites, convert_levels, convert_ui, extract_media,
classic_inventory), which fill out/d2/. This tool then:

1. copies mod/excel, mod/darkening and mod/manifest.json into the pack (out/pack/darkening/);
2. writes the string tables: darkening.tbl (the mod's strings, from mod/darkening/strings.txt) and patchstring.tbl
   (Diablo II's own, from the player's Diablo II files, with the mod's added);
3. cuts the item pictures and copies the drop animations the tables name, from the converted art;
4. runs tools/pack_assets.py, which copies the converted art and sound into the pack and checks every reference.

With no Hellfire files converted, the pack is built with Hellfire switched off (game_rules.hellfire).
"""
import argparse
import csv
import json
import os
import re
import shutil
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import tbl  # noqa: E402


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--d2", required=True, help="Diablo II's patch_d2.mpq (its folder holds d2data.mpq, d2exp.mpq)")
    ap.add_argument("--mod", default=os.path.join(HERE, "..", "mod"))
    ap.add_argument("--d2out", default="out/d2", help="the converted art and sound")
    ap.add_argument("--out", default="out/pack")
    ap.add_argument("--rules", default=os.path.join(HERE, "..", "rules"))
    a = ap.parse_args()
    problems = []

    manifest = json.load(open(os.path.join(a.mod, "manifest.json"), encoding="utf-8"))
    pack = os.path.join(a.out, manifest["prefix"])

    # 1. the tables
    for sub in ("excel", "darkening"):
        shutil.copytree(os.path.join(a.mod, sub), os.path.join(pack, sub), dirs_exist_ok=True)
    hellfire_art = os.path.isdir(os.path.join(a.d2out, "Nlevels")) or os.path.isdir(os.path.join(a.d2out, "nlevels"))
    if not hellfire_art:
        manifest["game_rules"]["hellfire"]["default"] = "off"
        manifest["game_rules"]["hellfire"]["forced"] = "no Hellfire files were converted"
    json.dump(manifest, open(os.path.join(pack, "manifest.json"), "w", encoding="utf-8"), indent=1,
              ensure_ascii=False)

    # 2. the string tables
    import translate_strings as ts
    S = json.load(open(os.path.join(a.rules, "strings.json"), encoding="utf-8"))
    with open(os.path.join(a.mod, "darkening", "strings.txt"), encoding="utf-8", newline="") as f:
        ours = [(r["key"], r["text"]) for r in csv.DictReader(f, delimiter="\t")]  # line breaks stay written as \\n
    theirs, patch_entries = ts.d2_strings(a.d2, S["language"])
    if not patch_entries:
        problems.append("Diablo II's patchstring.tbl not found next to %s" % a.d2)
    lng = os.path.join(pack, manifest["strings"])
    os.makedirs(lng, exist_ok=True)
    open(os.path.join(lng, "darkening.tbl"), "wb").write(tbl.write(ours))
    patch_keys = {k for k, _ in patch_entries}
    merged = list(patch_entries) + [(k, t) for k, t in ours if theirs.get(k) != t and k not in patch_keys]
    limit = S["limits"]["expansion_first_index"] - S["limits"]["patchstring_first_index"]
    if len(merged) > limit:
        problems.append("patchstring.tbl would hold %d strings, over Diablo II's %d" % (len(merged), limit))
    open(os.path.join(lng, "patchstring.tbl"), "wb").write(tbl.write(merged))

    # 3. the item pictures and drop animations the tables name
    import translate_items as ti
    irules = json.load(open(os.path.join(a.rules, "items.json"), encoding="utf-8"))
    pres = irules["presentation"]
    inv_re = re.compile(r"^%s\\invd1_(\d+)$" % re.escape(pres["inv_dir"]), re.I)
    flp_pre = pres["flip_dir"].lower() + "\\"
    # each picture's size in squares: its row's invwidth and invheight, or a unique's base's (Diablo II draws a grid
    # item's picture from its cells' top left corner, so the pictures are cut at Diablo I's full size)
    frames, anims, sizes, base_size, unique_frames, index_code = set(), set(), {}, {}, [], {}
    for fn in os.listdir(os.path.join(a.mod, "excel")):
        with open(os.path.join(a.mod, "excel", fn), encoding="utf-8", newline="") as f:
            for r in csv.DictReader(f, delimiter="\t"):
                size = None
                if (r.get("invwidth") or "").isdigit() and (r.get("invheight") or "").isdigit():
                    size = (int(r["invwidth"]), int(r["invheight"]))
                    if r.get("code"):
                        base_size[r["code"]] = size
                if r.get("index") and r.get("code"):
                    index_code[r["index"]] = r["code"]   # a unique's base (uniqueitems.txt)
                for k in ("invfile", "uniqueinvfile", "setinvfile"):
                    m = inv_re.match(r.get(k) or "")
                    if m:
                        frames.add(int(m.group(1)))
                        if size:
                            sizes[int(m.group(1))] = size
                        else:   # a unique's own picture: its base's size
                            unique_frames.append((int(m.group(1)), r.get("code"), r.get("index")))
                v = (r.get("flippyfile") or "").lower()
                if v.startswith(flp_pre):
                    anims.add(v[len(flp_pre):])
    for frame, code, index in unique_frames:
        code = code if code in base_size else index_code.get(index)
        if frame not in sizes and code in base_size:
            sizes[frame] = base_size[code]
    n_pic = ti.write_pictures(os.path.join(a.d2out, "data", "inv"), frames, a.d2out, irules, sizes)
    n_flp = ti.copy_flips(os.path.join(a.d2out, "items"), anims, a.d2out, irules)
    if n_pic < len(frames):
        problems.append("%d of %d item pictures could not be cut (convert the inventory art first)" % (
            len(frames) - n_pic, len(frames)))

    # 4. the art and sound, and the reference check
    rc = subprocess.call([sys.executable, os.path.join(HERE, "pack_assets.py"), "--d2out", a.d2out, "--out", a.out])
    if rc:
        problems.append("pack_assets.py failed")
    print("%s: %d strings, %d item pictures, %d drop animations; Hellfire %s; %d problems" % (
        manifest["name"], len(ours), n_pic, n_flp,
        "available" if hellfire_art else "off (no Hellfire files)", len(problems)))
    for p in problems:
        print("  problem: " + p)


if __name__ == "__main__":
    main()
