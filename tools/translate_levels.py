"""Layer 2 for the Darkening's areas as Diablo II levels.

  python tools/translate_levels.py --game hellfire

Reads Diablo I's monster tables and music and set-level names (out/tables/<game>/: monsters.tsv,
unique_monsters.tsv, arrays/sgszMusicTracks.tsv, arrays/quest_level_names.tsv), the layer 2 monsters and area
levels (out/d2/tables/monstats.tsv, darkening_levels.tsv) and rules/levels.json. Writes out/d2/tables/levels.tsv
(Diablo II's levels.txt columns plus Diablo I's), level_travel.tsv and levels_report.txt (never committed).
"""
import argparse
import json
import os
import random
import statistics
import sys

sys.path.insert(0, os.path.dirname(__file__))
from translate_monsters import num, tsv, write  # noqa: E402

HERE = os.path.dirname(__file__)
DIFFS = (("", "MonLvl1Ex"), ("(N)", "MonLvl2Ex"), ("(H)", "MonLvl3Ex"))


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--game", default="hellfire", choices=("diablo", "hellfire"))
    ap.add_argument("--tables", default="out/tables")
    ap.add_argument("--d2tables", default="out/d2/tables")
    ap.add_argument("--rules", default=os.path.join(HERE, "..", "rules", "levels.json"))
    ap.add_argument("--out", default="out/d2/tables")
    a = ap.parse_args()

    R = json.load(open(a.rules, encoding="utf-8"))
    src = os.path.join(a.tables, a.game)
    mons = tsv(os.path.join(src, "monsters.tsv"))
    uniq = tsv(os.path.join(src, "unique_monsters.tsv"))
    music = [r["value"] for r in tsv(os.path.join(src, "arrays", "sgszMusicTracks.tsv"))]
    setnames = {num(r["i0"]): r["value"] for r in tsv(os.path.join(src, "arrays", "quest_level_names.tsv"))}
    ids = {r["Id"] for r in tsv(os.path.join(a.d2tables, "monstats.tsv"))}
    alv = {r["Area"]: r for r in tsv(os.path.join(a.d2tables, "darkening_levels.tsv"))}
    M = R["monsters"]
    never = (set(M["never"]) | (set(M["never_diablo_only"]) if a.game == "diablo" else set())) - set(M.get("restored", []))
    maxt = M["max_types"][a.game]
    problems = []

    # Diablo I has several families under one name (the spear and sword Fallen Ones...); monstats names the
    # second "<name> (2)", as translate_monsters.py does, and the pools must name each family's own row
    seen_names, rid = {}, {}
    for m in mons:
        seen_names[m["name"]] = seen_names.get(m["name"], 0) + 1
        rid[id(m)] = m["name"] if seen_names[m["name"]] == 1 else "%s (%d)" % (m["name"], seen_names[m["name"]])

    def pool(dl):
        out = []
        for m in mons:
            lo, hi = 15 * num(m["minDunLvl"]) // 30 + 1, 15 * num(m["maxDunLvl"]) // 30 + 1
            if lo <= dl <= hi and m["name"] not in never:
                out.append(m)
        return out

    def expected_types(cands, fixed_img, runs=300):
        rng = random.Random(dl_seed[0])
        counts = []
        for _ in range(runs):
            lst, img, n = list(cands), fixed_img, 0
            while lst and n < maxt and img < M["image_budget"]:
                lst = [m for m in lst if num(m["image"]) <= M["image_budget"] - img]
                if not lst:
                    break
                m = lst.pop(rng.randrange(len(lst)))
                img += num(m["image"])
                n += 1
            counts.append(n)
        return statistics.mean(counts)
    dl_seed = [1]

    rows, travel, report = [], [], []
    placeable = set()
    quest_uniques = set(M.get("quest_uniques", []))
    cqp = os.path.join(os.path.dirname(a.rules), "darkening", "cut_quests.json")
    if os.path.exists(cqp):  # the cut quests' bosses stand in their quest areas only
        for q in json.load(open(cqp, encoding="utf-8"))["quests"]:
            quest_uniques |= set(q.get("bosses", []))

    def area_row(name, dl, area, tileset, mus, set_level=None):
        key = "%s %d" % (area, (dl - R_first[area] + 1)) if dl else area
        lv = alv.get(key) or alv.get(area) or {}
        row = {"Name": "darkening:" + key.lower().replace(" ", "_").replace("'", ""), "LevelName": name,
               "Act": "darkening:act", "d1Level": dl, "d1SetLevel": set_level or "", "d1Tileset": tileset,
               "d1Music": music[mus] if mus < len(music) else "", "Waypoint": 255,
               "IsInside": 0 if tileset == "town" else 1, "DrlgType": "darkening:d1", "ui": "diablo1"}
        for suf, col in DIFFS:
            row[col] = lv.get(col, "")
        if not lv and tileset != "town":
            problems.append("%s: no area level in darkening_levels.tsv" % key)
        if tileset == "town":
            row["NumMon"] = 0
            return row
        fixed = [n for n in M["fixed"].get(str(dl), [])]
        # Diablo's level holds only its fixed monsters: Diablo I returns before the random pool (GetLevelMTypes)
        cands = pool(dl) if dl != 16 else []
        for f in fixed:
            if f not in ids:
                problems.append("level %d: fixed monster %r not in monstats" % (dl, f))
        dl_seed[0] = dl
        fixed_img = sum(num(m["image"]) for m in mons if m["name"] in fixed)
        # Diablo II's NumMon is whole; Diablo I's own count, which varies with the level's image budget, is kept
        row["d1NumMon"] = round(expected_types(cands, fixed_img), 1) if cands else 0
        row["NumMon"] = max(1, round(row["d1NumMon"])) if cands else 0
        names = [rid[id(m)] for m in cands if rid[id(m)] in ids]
        for i, n in enumerate(names[:25], 1):
            row["mon%d" % i] = n
        row["d1Pool"] = ",".join(names)
        row["d1Fixed"] = ",".join(fixed)
        us = [u["name"] for u in uniq if num(u["level"]) == dl and u["name"] in ids
              and not (u["name"] in quest_uniques and u["name"] not in set(M.get("quest_uniques", [])))]
        types = {id(m) for m in cands} | {id(m) for m in mons if m["name"] in fixed}
        own = []
        for u in uniq:
            if num(u["level"]) == dl and 0 <= num(u["type"]) < len(mons):
                if id(mons[num(u["type"])]) in types:
                    placeable.add(u["name"])
                elif u["name"] in ids and u["name"] not in quest_uniques:
                    # restored: a unique whose family never comes to its level brings its family with it
                    own.append(u["name"])
                    placeable.add(u["name"])
        row["d1UniquesOwnType"] = ",".join(own)
        for i, n in enumerate(us[:25], 1):
            row["umon%d" % i] = n
        row["d1Uniques"] = ",".join(us)
        row["d1Density"] = "squares/30 x 1.5"
        if set_level:
            return row
        report.append("%-22s area %-3s/%-3s/%-3s %2d types of %2d, picks ~%s; uniques: %s%s" % (
            name, row["MonLvl1Ex"], row["MonLvl2Ex"], row["MonLvl3Ex"], len(names), len(cands), row["d1NumMon"],
            ", ".join(us) or "-", ("; also " + ", ".join(fixed)) if fixed else ""))
        return row

    R_first = {}
    for ar in R["areas"]:
        if ar.get("hellfire") and a.game != "hellfire":
            continue
        if ar["type"] == "town":
            rows.append(area_row(ar["name"], 0, ar["name"], ar["tileset"], ar["music"]))
            continue
        lo, hi = ar["d1"]
        R_first[ar["name"]] = lo
        for dl in range(lo, hi + 1):
            rows.append(area_row("%s %d" % (ar["name"], dl - lo + 1), dl, ar["name"], ar["tileset"], ar["music"]))
    by_dl = {r["d1Level"]: r for r in rows}
    for sl, s in R["set_levels"].items():
        if sl == "about":
            continue
        base = by_dl.get(s["from"])
        row = area_row(setnames.get(int(sl), "Set level %s" % sl), s["from"], next(
            k for k, v in R_first.items() if v <= s["from"] <= v + 3), s["tileset"],
            {"cathedral": 1, "catacombs": 2, "caves": 3, "hell": 4}[s["tileset"]], set_level=sl)
        row["Name"] = "darkening:set_level_%s" % sl
        row["d1Quest"] = s["quest"]
        row["d1Palette"] = s.get("palette", "")
        for k in list(row):
            if k.startswith("mon") or k.startswith("umon") or k in ("NumMon", "d1NumMon", "d1Pool", "d1Uniques"):
                row.pop(k)
        row["d1Monsters"] = "the set level's own (its layout places them)"
        rows.append(row)
        travel.append({"from": base["Name"] if base else s["from"], "to": row["Name"], "how": "quest entrance",
                       "when": s["quest"]})
    # travel
    T = R["travel"]
    dls = sorted(r["d1Level"] for r in rows if not r.get("d1SetLevel"))
    names = {r["d1Level"]: r["Name"] for r in rows if not r.get("d1SetLevel")}
    for dl in dls:
        if dl == 0:
            continue
        if dl in (17, 21):
            continue                    # the Hive and the Crypt open from town (their quest entrances)
        travel.append({"from": names[dl - 1], "to": names[dl], "how": "stairs (both ways)", "when": ""})
    for s in T["shortcuts"]:
        travel.append({"from": names[0], "to": names[s["to"]], "how": "town shortcut",
                       "when": "visited, or character level %d (single player); always (multiplayer)" % s["level"]})
    for q in T["quest_entrances"]:
        if q["to"] in names:
            travel.append({"from": names[0], "to": names[q["to"]], "how": "town entrance", "when": q["quest"]})
    os.makedirs(a.out, exist_ok=True)
    write(os.path.join(a.out, "levels.tsv"), rows)
    write(os.path.join(a.out, "level_travel.tsv"), travel)
    with open(os.path.join(a.out, "levels_report.txt"), "w", encoding="utf-8") as f:
        f.write("Area levels Normal/Nightmare/Hell; monster types in Diablo I's pool for the level (of those with a "
                "dungeon range there); about how many Diablo I picks per visit.\n\n")
        f.writelines(r + "\n" for r in report)
        f.write("\nQuest areas (their layouts place their own monsters): %s\n" % ", ".join(
            r["LevelName"] for r in rows if r.get("d1SetLevel")))
        f.write("Quest uniques (Gharbad, Snotspill, Zhar, the Warlord, Lachdanan) appear only when their quest is in "
                "the game; other uniques only when their base monster is among the level's types (PlaceUniques).\n")
        placed_by_quest = set(M.get("quest_uniques", []))
        cq = os.path.join(os.path.dirname(a.rules), "darkening", "cut_quests.json")
        if os.path.exists(cq):
            for q in json.load(open(cq, encoding="utf-8"))["quests"]:
                placed_by_quest |= set(q.get("bosses", []))
        stuck = ["%s (level %s)" % (u["name"], u["level"]) for u in uniq
                 if u["name"] not in placeable and u["name"] not in placed_by_quest]
        own = sorted({n for r in rows for n in (r.get("d1UniquesOwnType") or "").split(",") if n})
        f.write("\nUniques that bring their own family (restored: Diablo I never had it on their level): %d\n  %s\n" % (
            len(own), ", ".join(own) or "none"))
        f.write("Uniques that still cannot appear (no level of theirs exists): %s\n" % (", ".join(stuck) or "none"))
        f.write("\nTravel (%d ways; Town Portal everywhere; no waypoints, as Diablo I):\n" % len(travel))
        for t in travel:
            f.write("  %-32s -> %-32s %s %s\n" % (t["from"], t["to"], t["how"], t["when"]))
        f.write("\nProblems:\n" + ("".join("  %s\n" % p for p in problems) or "  none\n"))
    print("%d areas, %d ways between them -> %s" % (len(rows), len(travel), a.out))
    for p in problems:
        print("  problem: " + p)


if __name__ == "__main__":
    main()
