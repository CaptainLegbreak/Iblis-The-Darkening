#!/usr/bin/env python3
"""The Darkening's tables as an Iblis Engine mod folder (Iblis-Engine docs/MODDING.md; framework step D1 of
Iblis-Engine docs/DARKENING.md).

    python tools/engine_pack.py [--out out/engine/iblis-darkening] [--art out/pack/darkening]

Reads only the mod's own tables (mod/) and writes:

- manifest.json in the engine's schema, with the four classes;
- patches/base/<table>.patch.txt: the Darkening's rows, key column first, as rows the engine adds after Diablo
  II's (every key is checked to be new; magicprefix's names that Diablo II already uses get a "darkening:" key,
  with the shown name in the strings);
- strings/darkening.json: the mod's strings by key;
- data/darkening/: the mod's own tables (towners, quests, shops ...) and the excel/*.darkening.txt columns, for
  the engine's Darkening behaviours, unread by the engine for now;
- deferred.txt: the rows left out for now and why: each waits on a framework step (a behaviour the engine does
  not have yet, or the Diablo I art modes).

With --art, the converted art and sound already built into a pack by tools/build.py are copied over as well
(the player's own files; never committed).
"""
import argparse
import csv
import json
import os
import shutil
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.join(HERE, "..")

# key column of each table the engine patches (Iblis-Engine docs/MODDING.md, "Tables")
KEYS = {
    "playerclass": "Player Class", "charstats": "class",
    "weapons": "code", "armor": "code", "misc": "code",
    "magicprefix": "Name", "magicsuffix": "Name", "automagic": "Name",
    "uniqueitems": "index", "sounds": "Sound", "treasureclassex": "Treasure Class",
}
# tables held back, with the framework step each waits on (Iblis-Engine docs/DARKENING.md)
HELD = {
    "levels": "D3/D4: places outside the acts and the Diablo I tile layer (Act and Id are filled by the engine)",
    "objects": "D3/D9: Diablo I objects need their behaviours and whole-sprite art",
    "monstats": "D2/D7: whole-sprite monsters and Diablo I's AI (no monstats2 rows yet)",
    "monsounds": "D2/D7: with the monsters",
    "missiles": "D7: Diablo I's missile behaviours",
    "skills": "D7: Diablo I's spells as named behaviours",
    "skilldesc": "D7: with the skills",
}
# Diablo II's stock classes the four are drawn and voiced as until they have their own art (framework step D2)
BASE = {"Warrior": ("barbarian", "BA"), "Rogue": ("amazon", "AM"), "Sorcerer": ("sorceress", "SO"),
        "Monk": ("assassin", "AI")}


def read(path):
    with open(path, encoding="utf-8", newline="") as f:
        r = csv.reader(f, delimiter="\t")
        head = next(r)
        return head, [row + [""] * (len(head) - len(row)) for row in r]


def write(path, head, rows):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "w", encoding="utf-8", newline="") as f:
        w = csv.writer(f, delimiter="\t", lineterminator="\r\n")
        w.writerow(head)
        w.writerows(rows)


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--mod", default=os.path.join(ROOT, "mod"))
    ap.add_argument("--out", default="out/engine/iblis-darkening")
    ap.add_argument("--art", help="a pack built by tools/build.py, to copy its art and sound from")
    ap.add_argument("--d2-keys", help="JSON {table: [key column, [Diablo II keys]]} to check new keys against")
    a = ap.parse_args()
    old = json.load(open(os.path.join(a.mod, "manifest.json"), encoding="utf-8"))
    placeholders = {k: set(v) for k, v in old.get("engine_functions", {}).items()}
    d2keys = {}
    if a.d2_keys:
        for t, (col, keys) in json.load(open(a.d2_keys, encoding="utf-8")).items():
            d2keys[t] = {k.lower() for k in keys if k}
    if os.path.isdir(a.out):
        shutil.rmtree(a.out)
    strings, deferred, report = {}, [], []

    # strings
    with open(os.path.join(a.mod, "darkening", "strings.txt"), encoding="utf-8", newline="") as f:
        for r in csv.DictReader(f, delimiter="\t"):
            strings[r["key"]] = r["text"].replace("\\n", "\n")

    excel = os.path.join(a.mod, "excel")
    for fn in sorted(os.listdir(excel)):
        table, ext = fn.split(".", 1)
        if ext != "txt":
            continue
        if table in HELD:
            deferred.append("%s\t(all rows)\t%s" % (table, HELD[table]))
            continue
        if table not in KEYS:
            continue
        head, rows = read(os.path.join(excel, fn))
        key = KEYS[table]
        ki = head.index(key)
        out, seen = [], set()
        for row in rows:
            row = list(row)
            held = [head[i] for i, v in enumerate(row) if v in placeholders.get("%s.%s" % (table, head[i]), ())]
            if held:
                deferred.append("%s\t%s\twaits on the engine's %s" % (
                    table, row[ki], ", ".join("%s (%s)" % (c, row[head.index(c)]) for c in held)))
                continue
            k = row[ki]
            if table == "magicprefix" and (k.lower() in d2keys.get(table, ()) or k.lower() in seen):
                shown = k
                n, k = 1, "darkening:" + shown
                while k.lower() in seen:
                    n += 1
                    k = "darkening:%s#%d" % (shown, n)
                strings[k] = strings.get(shown, shown)
                row[ki] = k
            if k.lower() in seen or k.lower() in d2keys.get(table, ()):
                sys.exit("%s: key %r is not new; the engine would change Diablo II's row instead of adding one"
                         % (table, k))
            seen.add(k.lower())
            out.append([row[ki]] + [v for i, v in enumerate(row) if i != ki])
        if not out:
            report.append("%s\t0 rows (all deferred)" % table)
            continue
        ohead = [key] + [h for i, h in enumerate(head) if i != ki]
        # a blank cell leaves a field alone, so columns blank in every row are left out; an unnamed column
        # with values would be a column the table lacks
        keep = [j for j, h in enumerate(ohead) if j == 0 or any(r[j] for r in out)]
        for j in keep:
            if not ohead[j].strip():
                sys.exit("%s: an unnamed column has values" % table)
        write(os.path.join(a.out, "patches", "base", "%s.patch.txt" % table),
              [ohead[j] for j in keep], [[r[j] for j in keep] for r in out])
        report.append("%s\t%d rows" % (table, len(out)))

    # the classes' animation token rows, until their own art (framework step D2)
    head, rows = read(os.path.join(excel, "playerclass.txt"))
    names = [r[head.index("Player Class")] for r in rows]
    write(os.path.join(a.out, "patches", "base", "plrtype.patch.txt"), ["Name", "Token"],
          [[n, BASE[n][1]] for n in names])

    # the skill tab names, from the Darkening's own playerclass columns
    ph, prow = read(os.path.join(excel, "playerclass.darkening.txt"))
    classes = []
    for r in prow:
        d = dict(zip(ph, r))
        tabs = []
        for t in (1, 2, 3):
            k = "darkening:tab:%s:%d" % (d["name"].lower(), t)
            strings[k] = d["tree%dStr" % t]
            tabs.append(k)
        classes.append({"name": d["name"], "base": BASE[d["name"]][0], "skillTabs": tabs})
    order = {n: i for i, n in enumerate(names)}
    classes.sort(key=lambda c: order[c["name"]])

    # the mod's own data, for its behaviours
    for fn in os.listdir(excel):
        if fn.endswith(".darkening.txt") or fn.endswith(".edits.txt"):
            os.makedirs(os.path.join(a.out, "data", "darkening", "excel"), exist_ok=True)
            shutil.copy(os.path.join(excel, fn), os.path.join(a.out, "data", "darkening", "excel", fn))
    shutil.copytree(os.path.join(a.mod, "darkening"), os.path.join(a.out, "data", "darkening", "tables"),
                    dirs_exist_ok=True)
    for t in ("treasureclassex.edits",):
        deferred.append("%s\t(all rows)\tadds Diablo I items to Diablo II's drops: needs Diablo II's own rows "
                        "to find each drop's free slot" % t)

    os.makedirs(os.path.join(a.out, "strings"), exist_ok=True)
    json.dump(strings, open(os.path.join(a.out, "strings", "darkening.json"), "w", encoding="utf-8"),
              ensure_ascii=False, indent=0, sort_keys=True)
    manifest = {
        "id": "iblis-darkening",
        "name": old["name"],
        "version": "0.1.0",
        "engine": ">=0.1 <0.2",
        "kind": "gameplay",
        "classes": classes,
    }
    json.dump(manifest, open(os.path.join(a.out, "manifest.json"), "w", encoding="utf-8"), indent=2,
              ensure_ascii=False)
    open(os.path.join(a.out, "deferred.txt"), "w", encoding="utf-8").write(
        "table\trow\twhy it is not in the pack yet\n" + "\n".join(deferred) + "\n")

    if a.art:
        for sub in ("data",):
            src = os.path.join(a.art, sub)
            if os.path.isdir(src):
                shutil.copytree(src, os.path.join(a.out, sub), dirs_exist_ok=True)
    print("\n".join(report))
    print("%d strings, %d classes, %d deferred lines (deferred.txt)" % (len(strings), len(classes), len(deferred)))


if __name__ == "__main__":
    main()
