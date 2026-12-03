#!/usr/bin/env python3
"""Freeze the Darkening's tables into the repo's mod/ folder (maintainer only).

    python tools/freeze.py --pack out/pack/darkening --tables out/tables --into <repo>/mod

The mod's tables, text and settings are the mod's own and live in mod/ (owner, 2026-12-03). Players never run
the table tools: they build from mod/ and their own game files' art and sound (tools/build.py). This tool copies
a finished pack's tables into mod/ and marks what is Hellfire's, so the game can switch Hellfire off:

- monsters: a row is Hellfire's when its monster or unique exists only in Hellfire; a restored cut monster only when
  it is made from one of Hellfire's bosses (Fleshdoom, drawn with Hellfire's Flesh Thing, is Diablo I's own cut
  content) (monstats.darkening.txt, column hellfire);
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
    ap.add_argument("--tables", default="out/tables", help="layer 1 tables of both games (to tell Hellfire's apart)")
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

    # what only Hellfire has
    d1, hf = os.path.join(a.tables, "diablo"), os.path.join(a.tables, "hellfire")
    hf_mon = (names(os.path.join(hf, "monsters.tsv")) - names(os.path.join(d1, "monsters.tsv"))) | \
             (names(os.path.join(hf, "unique_monsters.tsv")) - names(os.path.join(d1, "unique_monsters.tsv")))
    hf_uniq = names(os.path.join(hf, "unique_monsters.tsv")) - names(os.path.join(d1, "unique_monsters.tsv"))
    R = json.load(open(os.path.join(a.rules, "pack.json"), encoding="utf-8"))
    hf_town = set(R["game_rules"]["hellfire"]["townsfolk"])  # Diablo's own list leaves out Wirt, so it is named

    # monsters
    mh, mrows = read(os.path.join(a.into, "excel", "monstats.txt"))
    base_of = {}
    cq = json.load(open(os.path.join(a.rules, "darkening", "cut_quests.json"), encoding="utf-8"))
    hf_cut_mon = set()
    for m in cq.get("monsters", []):
        base_of[m["name"]] = m["base"]
        if m.get("hellfire"):
            hf_cut_mon.add(m["name"])
    uniq_base = {}
    uh, urows = read(os.path.join(hf, "unique_monsters.tsv"))
    th, trows = read(os.path.join(hf, "monsters.tsv"))
    for r in urows:
        t = r[uh.index("type")]
        if t.isdigit() and int(t) < len(trows):
            uniq_base[r[uh.index("name")]] = trows[int(t)][th.index("name")]
    tag = {}
    for r in mrows:
        name = r[mh.index("NameStr")]
        if name in base_of:  # a restored monster is Hellfire's when the rules say so or it is made from a Hellfire boss
            hellfire = name in hf_cut_mon or base_of[name] in hf_uniq
        else:
            hellfire = name in hf_mon or uniq_base.get(name) in hf_mon
        tag[r[mh.index("Id")]] = "1" if hellfire else ""
    sh, srows = read(os.path.join(a.into, "excel", "monstats.darkening.txt"))
    column(sh, srows, "hellfire", [tag.get(r[sh.index("Id")], "") for r in srows])
    write(os.path.join(a.into, "excel", "monstats.darkening.txt"), sh, srows)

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

    n_mon = sum(1 for v in tag.values() if v)
    n_town = sum(1 for r in trows2 if r[-1] == "1" or r[th2.index("hellfire")] == "1")
    n_q = sum(1 for r in qrows if r[qh.index("hellfire")] == "1")
    n_cut = sum(1 for r in crows if r[ch.index("hellfire")] == "1")
    print("mod/ frozen: %d tables; Hellfire's: %d monsters, %d townsfolk, %d quests, %d cut quests" % (
        len(os.listdir(os.path.join(a.into, "excel"))) + len(os.listdir(os.path.join(a.into, "darkening"))),
        n_mon, n_town, n_q, n_cut))
    print("  monsters: " + ", ".join(sorted(m for m, v in tag.items() if v)))


if __name__ == "__main__":
    main()
