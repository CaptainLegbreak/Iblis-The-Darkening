"""Layer 2 for the classes: Diablo I's Warrior, Rogue, Sorcerer and Monk as Diablo II charstats.txt rows.

  python tools/translate_classes.py --game hellfire --d2 "../../Diablo II/patch_d2.mpq"

Reads the class tables layer 1 took from the player's program (out/tables/<game>/arrays), the rules in
rules/classes.json and Diablo II's charstats.txt from the player's archive. Writes out/d2/tables/charstats.tsv
and classes_report.txt (never committed).
"""
import argparse
import json
import os
import statistics
import sys

sys.path.insert(0, os.path.dirname(__file__))
from translate_monsters import d2_text, num, tsv, write  # noqa: E402

HERE = os.path.dirname(__file__)
D2_CLASSES = ("Amazon", "Sorceress", "Necromancer", "Paladin", "Barbarian", "Druid", "Assassin")


def table(path):
    return {num(r["i0"]): r for r in tsv(path)}


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--game", default="hellfire", choices=("diablo", "hellfire"))
    ap.add_argument("--tables", default="out/tables")
    ap.add_argument("--d2", required=True, help="Diablo II archive with charstats.txt (patch_d2.mpq for 1.14d)")
    ap.add_argument("--rules", default=os.path.join(HERE, "..", "rules", "classes.json"))
    ap.add_argument("--out", default="out/d2/tables")
    a = ap.parse_args()

    rules = json.load(open(a.rules, encoding="utf-8"))
    arr = os.path.join(a.tables, a.game, "arrays")
    base = {k: table(os.path.join(arr, k + "Tbl.tsv")) for k in ("Strength", "Magic", "Dexterity", "Vitality", "ToBlk")}
    maxs = table(os.path.join(arr, "MaxStats.tsv"))
    d2 = {r["class"]: r for r in d2_text(a.d2, "charstats.txt") if r.get("class") in D2_CLASSES}
    d1, cls = rules["d1"], rules["classes"]
    if a.game == "diablo":
        cls = {k: v for k, v in cls.items() if k != "monk"}

    def d2_mean(col, scale=1.0):
        return statistics.mean(num(d2[c][col]) * scale for c in D2_CLASSES)

    def rel(key, cid):
        vals = [d1[key][c] for c in cls]
        return d1[key][cid] / statistics.mean(vals)

    codes = {}
    for name in ("weapons", "armor", "misc"):
        path = os.path.join(a.out, name + ".tsv")
        for r in (tsv(path) if os.path.exists(path) else []):
            if r.get("d1Index") and r.get("code", "").startswith("d"):
                codes.setdefault(num(r["d1Index"]), (r["code"], r.get("name", "")))
    start = rules.get("start", {})
    rows, report = [], []
    for cid, c in cls.items():
        i = c["index"]
        st = {k: num(base[k][i]["value"]) for k in ("Strength", "Magic", "Dexterity", "Vitality")}
        life0 = (st["Vitality"] + 10) * d1["life_start"][cid]
        life0_mean = statistics.mean((num(base["Vitality"][cls[k]["index"]]["value"]) + 10) * d1["life_start"][k]
                                     for k in cls)
        start_life = life0 / life0_mean * statistics.mean(num(d2[x]["vit"]) + num(d2[x]["hpadd"]) for x in D2_CLASSES)
        tohit_spread = (max(num(d2[x]["ToHitFactor"]) for x in D2_CLASSES) - d2_mean("ToHitFactor")) / \
            max(1, max(d1["to_hit"].values()) - statistics.mean(d1["to_hit"][k] for k in cls))
        blk_mean = statistics.mean(num(base["ToBlk"][cls[k]["index"]]["value"]) for k in cls)
        an = d2[c["analogue"]]
        row = {"class": "darkening:" + cid, "name": c["name"], "str": st["Strength"], "dex": st["Dexterity"],
               "int": st["Magic"], "vit": st["Vitality"],
               "hpadd": round(start_life - st["Vitality"]),
               # Diablo II keeps these in quarters
               "LifePerLevel": round(rel("life_per_level", cid) * d2_mean("LifePerLevel")),
               "LifePerVitality": round(rel("life_per_vit", cid) * d2_mean("LifePerVitality")),
               "ManaPerLevel": round(rel("mana_per_level", cid) * d2_mean("ManaPerLevel")),
               "ManaPerMagic": round(rel("mana_per_mag", cid) * d2_mean("ManaPerMagic")),
               "StatPerLevel": 5,
               "BlockFactor": round(num(base["ToBlk"][i]["value"]) / blk_mean * d2_mean("BlockFactor")),
               "ToHitFactor": round(d2_mean("ToHitFactor") + (d1["to_hit"][cid] - statistics.mean(
                   d1["to_hit"][k] for k in cls)) * tohit_spread),
               "baseWClass": "hth", "analogue": c["analogue"]}
        for col in rules["from_analogue"]:
            row[col] = an.get(col, "")
        kit = start.get("items", {}).get(cid, []) + start.get("all", [])
        names = []
        for k, it in enumerate(kit, 1):
            idx = it.get(a.game, it["d1Index"])
            code, nm = codes.get(idx, ("", "Diablo I item %d (no layer 2 row: run translate_items.py)" % idx))
            row["item%d" % k], row["item%dloc" % k], row["item%dcount" % k] = code, it.get("loc", ""), it.get("count", 1)
            names.append(("%d x %s" % (it.get("count", 1), nm)) if it.get("count", 1) > 1 else nm)
        row["d1Gold"] = start.get("gold", "")
        row["d1Spells"] = ",".join("%s:%d" % kv for kv in start.get("spells", {}).get(cid, {}).items())
        c["kit"] = ", ".join(names)
        for j, s in enumerate(("Str", "Mag", "Dex", "Vit")):
            row["d1Max" + s] = maxs[i][str(j)]
        rows.append(row)
        report.append("%-9s str %3d dex %3d ene %3d vit %3d | life %3d (+%.2f/lvl, +%.2f/vit) | mana %3d "
                      "(+%.2f/lvl, +%.2f/ene) | block %2d | to-hit %+d | stamina from the %s" % (
                          c["name"], row["str"], row["dex"], row["int"], row["vit"], row["vit"] + row["hpadd"],
                          row["LifePerLevel"] / 4, row["LifePerVitality"] / 4, row["int"], row["ManaPerLevel"] / 4,
                          row["ManaPerMagic"] / 4, row["BlockFactor"], row["ToHitFactor"], c["analogue"]))
    report.append("")
    for cid, c in cls.items():
        report.append("%-9s starts with %s; %s gold%s" % (c["name"], c.get("kit", ""), start.get("gold", 0),
                      "; knows " + ", ".join("%s (level %d)" % kv for kv in start.get("spells", {}).get(cid, {}).items())
                      if start.get("spells", {}).get(cid) else ""))
    report.append("")
    for x in D2_CLASSES:
        r = d2[x]
        report.append("  (D2) %-11s str %3s dex %3s ene %3s vit %3s | life %3d (+%.2f/lvl, +%.2f/vit) | mana %3s "
                      "(+%.2f/lvl, +%.2f/ene) | block %2s | to-hit %+d" % (
                          x, r["str"], r["dex"], r["int"], r["vit"], num(r["vit"]) + num(r["hpadd"]),
                          num(r["LifePerLevel"]) / 4, num(r["LifePerVitality"]) / 4, r["int"],
                          num(r["ManaPerLevel"]) / 4, num(r["ManaPerMagic"]) / 4, r["BlockFactor"],
                          num(r["ToHitFactor"])))
    os.makedirs(a.out, exist_ok=True)
    write(os.path.join(a.out, "charstats.tsv"), rows)
    with open(os.path.join(a.out, "classes_report.txt"), "w", encoding="utf-8") as f:
        f.writelines(x + "\n" for x in report)
    print("%d classes -> %s" % (len(rows), a.out))
    for x in report:
        print("  " + x)


if __name__ == "__main__":
    main()
