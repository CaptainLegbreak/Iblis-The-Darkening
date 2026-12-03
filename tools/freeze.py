#!/usr/bin/env python3
"""Freeze the Darkening's tables into the repo's mod/ folder (maintainer only).

    python tools/freeze.py --pack out/pack/darkening --tables out/tables --into <repo>/mod

The mod's tables, text and settings are the mod's own and live in mod/ (owner, 2026-12-03). Players never run
the table tools: they build from mod/ and their own game files' art and sound (tools/build.py). This tool copies
a finished pack's tables into mod/ and marks what Hellfire's switch turns off (owner, 2026-12-03: its quests,
townsfolk and places; its monsters, the Monk, spells and items stay):

- places: the levels of Hellfire's tilesets, the Hive and the Crypt (levels.darkening.txt, column hellfire); the
  Uber bosses' Hellfire arenas carry the mark in the rules until they have level rows;
- townsfolk: those pack.json's game_rules.hellfire names (towners.txt, column hellfire);
- quests: Hellfire's own (quests.txt already says) and the cut quests marked "hellfire" in the rules
  (cut_quests.txt, column hellfire).

The pack's asset maps (art.json, media.json) and the manifest's assets section are left out: tools/build.py
remakes them from the player's converted files.
"""
import argparse
import csv
import json
import os
import shutil

HERE = os.path.dirname(os.path.abspath(__file__))
ASSET_MAPS = {"art.json", "media.json"}


def read(path):
    with open(path, encoding="utf-8", newline="") as f:
        r = csv.reader(f, delimiter="\t")
        head = next(r)
        return head, [row + [""] * (len(head) - len(row)) for row in r]


def write(path, head, rows):
    with open(path, "w", encoding="utf-8", newline="") as f:
        w = csv.writer(f, delimiter="\t", lineterminator="\r\n")
        w.writerow(head)
        w.writerows(rows)


def column(head, rows, name, values):
    """Set (or add) a column from a list of values, one per row."""
    if name not in head:
        head.append(name)
        for r in rows:
            r.append("")
    i = head.index(name)
    for r, v in zip(rows, values):
        r[i] = v


def names(path, col="name"):
    head, rows = read(path)
    return {r[head.index(col)] for r in rows}


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--pack", default="out/pack/darkening")
    ap.add_argument("--rules", default=os.path.join(HERE, "..", "rules"))
    ap.add_argument("--into", default=os.path.join(HERE, "..", "mod"))
    a = ap.parse_args()

    # copy
    for sub in ("excel", "darkening"):
        os.makedirs(os.path.join(a.into, sub), exist_ok=True)
        for fn in sorted(os.listdir(os.path.join(a.pack, sub))):
            if fn not in ASSET_MAPS:
                shutil.copyfile(os.path.join(a.pack, sub, fn), os.path.join(a.into, sub, fn))
    manifest = json.load(open(os.path.join(a.pack, "manifest.json"), encoding="utf-8"))
    manifest.pop("assets", None)

    # what Hellfire's switch turns off
    R = json.load(open(os.path.join(a.rules, "pack.json"), encoding="utf-8"))
    hf_town = set(R["game_rules"]["hellfire"]["townsfolk"])  # Diablo's own list leaves out Wirt, so it is named

    # Hellfire's places: the levels of its tilesets (rules/levels.json marks them)
    L = json.load(open(os.path.join(a.rules, "levels.json"), encoding="utf-8"))
    hf_tiles = {d["tileset"] for d in L.get("areas", []) if isinstance(d, dict) and d.get("hellfire")}
    lh, lrows = read(os.path.join(a.into, "excel", "levels.darkening.txt"))
    column(lh, lrows, "hellfire", ["1" if r[lh.index("d1Tileset")] in hf_tiles else "" for r in lrows])
    write(os.path.join(a.into, "excel", "levels.darkening.txt"), lh, lrows)
    cq = json.load(open(os.path.join(a.rules, "darkening", "cut_quests.json"), encoding="utf-8"))

    # townsfolk
    th2, trows2 = read(os.path.join(a.into, "darkening", "towners.txt"))
    column(th2, trows2, "hellfire", ["1" if r[th2.index("type")] in hf_town else "" for r in trows2])
    write(os.path.join(a.into, "darkening", "towners.txt"), th2, trows2)

    # cut quests
    hf_cut = {q["id"] for q in cq["quests"] if q.get("hellfire")}
    ch, crows = read(os.path.join(a.into, "darkening", "cut_quests.txt"))
    column(ch, crows, "hellfire",
           ["1" if r[ch.index("Id")].split(":")[-1].upper() in hf_cut else "" for r in crows])
    write(os.path.join(a.into, "darkening", "cut_quests.txt"), ch, crows)
    qh, qrows = read(os.path.join(a.into, "darkening", "quests.txt"))

    manifest["game_rules"]["hellfire"] = R["game_rules"]["hellfire"]
    json.dump(manifest, open(os.path.join(a.into, "manifest.json"), "w", encoding="utf-8"), indent=1,
              ensure_ascii=False)

    n_lvl = sum(1 for r in lrows if r[lh.index("hellfire")] == "1")
    n_town = sum(1 for r in trows2 if r[-1] == "1" or r[th2.index("hellfire")] == "1")
    n_q = sum(1 for r in qrows if r[qh.index("hellfire")] == "1")
    n_cut = sum(1 for r in crows if r[ch.index("hellfire")] == "1")
    print("mod/ frozen: %d tables; Hellfire's: %d levels, %d townsfolk, %d quests, %d cut quests" % (
        len(os.listdir(os.path.join(a.into, "excel"))) + len(os.listdir(os.path.join(a.into, "darkening"))),
        n_lvl, n_town, n_q, n_cut))


if __name__ == "__main__":
    main()
