"""Layer 2: turn Diablo I's monster table into Diablo II style monster rows.

Reads the tables that tools/exetables.py extracted (out/tables/<game>/),
Diablo II's own monstats.txt and monlvl.txt from the user's 1.14d archives,
and the rules in rules/monsters.json. Writes, under out/d2/tables/:

  monstats.tsv          base values in Diablo II's monstats.txt columns,
                        plus d1* columns that keep the source numbers and
                        animation columns for Iblis Engine
  monsters_effective.tsv  what a player meets: base x monlvl.txt at the
                        mapped level, for Normal, Nightmare and Hell
  darkening_levels.tsv  each dungeon level's area level per difficulty, with
                        the nearest Diablo II areas

Nothing here is committed; only this script and the rules are.

  python tools/translate_monsters.py --game hellfire \
      --d2 "../../Diablo II/patch_d2.mpq"
"""
import argparse
import csv
import json
import math
import os
import statistics
import sys

sys.path.insert(0, os.path.dirname(__file__))
from mpq import MPQ  # noqa: E402

DIFFS = ("normal", "nightmare", "hell")
SUFFIX = {"normal": "", "nightmare": "(N)", "hell": "(H)"}


def tsv(path):
    with open(path, encoding="utf-8") as f:
        return list(csv.DictReader(f, delimiter="\t"))


def d2_text(archive, name):
    data = MPQ(archive).read("data\\global\\excel\\" + name)
    rows = data.decode("latin-1").splitlines()
    return list(csv.DictReader(rows, delimiter="\t"))


def num(v, default=0):
    try:
        return int(v)
    except (TypeError, ValueError):
        return default


# ---------------------------------------------------------------- Diablo I

def d1_stats(m):
    """The numbers the rules compare, as averages where Diablo I gives a range."""
    s = {
        "hp": (num(m["hitPointsMinimum"]) + num(m["hitPointsMaximum"])) / 2,
        "damage": (num(m["minDamage"]) + num(m["maxDamage"])) / 2,
        "to_hit": num(m["toHit"]),
        "armor": num(m["armorClass"]),
        "exp": num(m["exp"]),
    }
    if num(m["maxDamageSpecial"]):
        s["damage_special"] = (num(m["minDamageSpecial"]) + num(m["maxDamageSpecial"])) / 2
        s["to_hit_special"] = num(m["toHitSpecial"])
    return s


def fit(monsters):
    """Typical Diablo I value per level: log(v + 1) = a + b * level."""
    curves = {}
    keys = ("hp", "damage", "to_hit", "armor", "exp")
    for k in keys:
        pts = [(num(m["level"]), math.log(d1_stats(m)[k] + 1)) for m in monsters]
        n = len(pts)
        mx = sum(p[0] for p in pts) / n
        my = sum(p[1] for p in pts) / n
        b = sum((x - mx) * (y - my) for x, y in pts) / sum((x - mx) ** 2 for x, _ in pts)
        curves[k] = (my - b * mx, b)
    curves["damage_special"] = curves["damage"]
    curves["to_hit_special"] = curves["to_hit"]
    return curves


def typical(curves, key, level):
    a, b = curves[key]
    return math.exp(a + b * level) - 1


# ---------------------------------------------------------------- Diablo II

D2_COLS = {
    "hp": ("minHP", "maxHP"),
    "damage": ("A1MinD", "A1MaxD"),
    "damage_special": ("A2MinD", "A2MaxD"),
    "to_hit": ("A1TH",),
    "to_hit_special": ("A2TH",),
    "armor": ("AC",),
    "exp": ("Exp",),
}
NIGHTMARE_HELL_HP = {"minHP": "MinHP", "maxHP": "MaxHP"}


def col(name, diff):
    if diff == "normal":
        return name
    return NIGHTMARE_HELL_HP.get(name, name) + SUFFIX[diff]


def d2_medians(monstats):
    """Diablo II's typical base value per column and difficulty, over its
    regular (enabled, killable, not boss, not npc) monsters."""
    regular = [m for m in monstats if m.get("enabled") == "1" and m.get("killable") == "1"
               and m.get("boss") != "1" and m.get("npc") != "1" and m.get("minHP", "").isdigit()]
    med = {}
    for diff in DIFFS:
        for cols in D2_COLS.values():
            for c in cols:
                name = col(c, diff)
                vals = [num(m[name]) for m in regular if num(m.get(name)) > 0]
                med[name] = statistics.median(vals)
    return med


def monlvl_table(rows):
    return {num(r["Level"]): r for r in rows if r.get("Level", "").isdigit()}


MONLVL = {"hp": "HP", "damage": "DM", "damage_special": "DM", "to_hit": "TH",
          "to_hit_special": "TH", "armor": "AC", "exp": "XP"}


def monlvl_factor(lvl, key, diff):
    return num(lvl[MONLVL[key] + SUFFIX[diff]], 100)


# ---------------------------------------------------------------- rules

def map_level(rules, d1_level, diff):
    r = rules["level_map"][diff]
    v = round(r["from"] + (max(1, d1_level) - 1) * r["per_level"])
    return max(r["min"], min(r["max"], v))


def resistances(rules, flags, diff):
    res = rules["resistances"]
    bits = res["bits"]
    out = {}
    for element, column in res["elements"].items():
        value = 0
        if flags & bits.get(element + "_immune", 0):
            value = res["immune"][diff]
        elif flags & bits.get(element + "_resist", 0):
            value = res["resist"][diff]
        out[column + SUFFIX[diff]] = value
    return out


def anim_rates(rules, m):
    rates = [num(x) for x in m["rate[6]"].split(",")]
    frames = [num(x) for x in m["frames[6]"].split(",")]
    out = {}
    for mode, f, r in zip(rules["animation"]["modes"], frames, rates):
        out["d1Frames" + mode] = f
        out["AnimRate" + mode] = round(256 * 20 / 25 / (r + 1)) if f else 0
    return out


def translate(rules, curves, med, m, level_of, rid, name, boss=False):
    """One Diablo I monster (or unique) to a monstats-style row."""
    rs = dict(rules["relative_strength"])
    if boss:
        rs["ratio_max"] = rules["uniques"]["ratio_max"]
    d1 = d1_stats(m)
    lvl = num(m["level"])
    row = {"Id": rid, "NameStr": name, "boss": 1 if boss else 0,
           "d1Level": lvl, "d1Ai": m.get("ai", ""), "d1Class": m["monsterClass"],
           "d1Art": rules.get("art", {}).get(m["name"], m.get("assetsSuffix", "")), "d1Trn": m.get("trnFile", "")}
    cls = rules["monster_class"].get(m["monsterClass"], "")
    for flag in set(rules["monster_class"].values()) - {""}:
        row[flag] = 1 if flag == cls else 0
    for diff in DIFFS:
        row["Level" + SUFFIX[diff]] = level_of(diff)
    for key, cols in D2_COLS.items():
        if key not in d1:
            continue
        ratio = (d1[key] + 1) / (typical(curves, key, lvl) + 1)
        ratio = max(rs["ratio_min"], min(rs["ratio_max"], ratio))
        row["d1" + key] = d1[key]
        row["ratio_" + key] = round(ratio, 3)
        for diff in DIFFS:
            if len(cols) == 2:
                lo_c, hi_c = (col(c, diff) for c in cols)
                avg = (med[lo_c] + med[hi_c]) / 2 * ratio
                if key == "hp":
                    lo, hi = num(m["hitPointsMinimum"]), num(m["hitPointsMaximum"])
                elif key == "damage":
                    lo, hi = num(m["minDamage"]), num(m["maxDamage"])
                else:
                    lo, hi = num(m["minDamageSpecial"]), num(m["maxDamageSpecial"])
                mid = (lo + hi) / 2 or 1
                row[lo_c] = max(1, round(avg * lo / mid))
                row[hi_c] = max(row[lo_c], round(avg * hi / mid))
            else:
                c = col(cols[0], diff)
                row[c] = max(1, round(med[c] * ratio))
    for diff in DIFFS:
        flags = num(m["resistanceHell"] if diff == "hell" else m["resistance"])
        row.update(resistances(rules, flags, diff))
    row.update(anim_rates(rules, m))
    return row


def anchor(row, d2row):
    """Take a Diablo II monster's base values and levels (rules: anchors)."""
    for diff in DIFFS:
        row["Level" + SUFFIX[diff]] = num(d2row["Level" + SUFFIX[diff]])
        for cols in D2_COLS.values():
            for c in cols:
                name = col(c, diff)
                if num(d2row.get(name)):
                    row[name] = num(d2row[name])
    row["d2Anchor"] = d2row["Id"]
    row["boss"] = 1


def effective(row, lvl_table):
    """What the player meets at each difficulty: base x monlvl / 100."""
    out = {"Id": row["Id"]}
    for diff in DIFFS:
        s = SUFFIX[diff]
        level = row["Level" + s]
        lvl = lvl_table[level]
        out["Level" + s] = level
        for key, cols in D2_COLS.items():
            for c in cols:
                name = col(c, diff)
                if name in row:
                    out[name] = row[name] * monlvl_factor(lvl, key, diff) // 100
        for e in ("ResMa", "ResFi", "ResLi", "ResPo"):
            out[e + s] = row[e + s]
    return out


DUNGEONS = [(1, 4, "Cathedral"), (5, 8, "Catacombs"), (9, 12, "Caves"), (13, 16, "Hell"),
            (17, 20, "Hive"), (21, 24, "Crypt")]


def dungeon_range(m):
    """Diablo I's monster table counts dungeon depth in 30ths of 15 levels: a monster spawns on
    levels 15 * min / 30 + 1 to 15 * max / 30 + 1 (Hellfire's Hive and Crypt are 17-24)."""
    lo, hi = num(m["minDunLvl"]), num(m["maxDunLvl"])
    if hi <= 0:
        return None
    return 15 * lo // 30 + 1, 15 * hi // 30 + 1


def d1_area_levels(monsters):
    """Average Diablo I monster level on each dungeon level."""
    avg = {}
    for lo, hi, _ in DUNGEONS:
        for dl in range(lo, hi + 1):
            here = [num(m["level"]) for m in monsters
                    if dungeon_range(m) and dungeon_range(m)[0] <= dl <= dungeon_range(m)[1]]
            if here:
                avg[dl] = sum(here) / len(here)
    return avg


def effective_d1_level(rules, m, avg):
    """A monster's level as the Darkening places it: the level of the dungeon it lives in, moved
    part of the way (rules: spread) toward its own Diablo I level, so a strong monster stays a bit
    above its neighbours without jumping acts. Monsters that only appear in quests use the dungeon
    whose usual level is nearest to theirs."""
    lvl = num(m["level"])
    rng = dungeon_range(m)
    dls = [d for d in range(rng[0], rng[1] + 1) if d in avg] if rng else []
    if not dls:
        dls = [min(avg, key=lambda d: abs(avg[d] - lvl))]
    area = sum(avg[d] for d in dls) / len(dls)
    return area + rules["spread"] * (lvl - area)


def area_levels(rules, avg, d2_levels):
    """Each Diablo I dungeon level's area level per difficulty (Diablo II gives every monster in a
    Nightmare or Hell area that area's level), with the nearest Diablo II areas for comparison."""
    d2 = [(r.get("LevelName") or r["Name"], [num(r.get(c)) for c in ("MonLvl1Ex", "MonLvl2Ex", "MonLvl3Ex")])
          for r in d2_levels if num(r.get("MonLvl1Ex")) > 1 and not r["Name"].startswith("Pandemonium")]
    rows = []
    for lo, hi, name in DUNGEONS:
        for dl in range(lo, hi + 1):
            if dl not in avg:
                continue
            row = {"Area": "%s %d" % (name, dl - lo + 1), "d1DungeonLevel": dl, "d1MonsterLevel": round(avg[dl], 1)}
            for k, diff in enumerate(DIFFS):
                lvl = map_level(rules, avg[dl], diff)
                row["MonLvl%dEx" % (k + 1)] = lvl
                near = sorted(d2, key=lambda a: abs(a[1][k] - lvl))[:3]
                row["Diablo II %s" % diff] = ", ".join("%s %d" % (n, v[k]) for n, v in near)
            rows.append(row)
    return rows


def write(path, rows):
    cols = []
    for r in rows:
        cols += [c for c in r if c not in cols]
    with open(path, "w", encoding="utf-8", newline="") as f:
        w = csv.DictWriter(f, cols, delimiter="\t", restval="", lineterminator="\n")
        w.writeheader()
        w.writerows(rows)


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--game", default="hellfire", choices=("diablo", "hellfire"))
    ap.add_argument("--tables", default="out/tables")
    ap.add_argument("--d2", required=True, help="Diablo II archive holding monstats.txt and monlvl.txt (patch_d2.mpq for 1.14d)")
    ap.add_argument("--rules", default=os.path.join(os.path.dirname(__file__), "..", "rules", "monsters.json"))
    ap.add_argument("--out", default="out/d2/tables")
    a = ap.parse_args()

    rules = json.load(open(a.rules, encoding="utf-8"))
    monsters = tsv(os.path.join(a.tables, a.game, "monsters.tsv"))
    uniques = tsv(os.path.join(a.tables, a.game, "unique_monsters.tsv"))
    d2_monstats = d2_text(a.d2, "monstats.txt")
    med = d2_medians(d2_monstats)
    d2_by_id = {m["Id"]: m for m in d2_monstats}
    lvl_table = monlvl_table(d2_text(a.d2, "monlvl.txt"))
    curves = fit(monsters)

    rows, seen = [], {}

    def row_id(name):
        seen[name] = seen.get(name, 0) + 1
        return name if seen[name] == 1 else "%s (%d)" % (name, seen[name])

    avg = d1_area_levels(monsters)
    eff = {}
    for k, m in enumerate(monsters):
        rid = row_id(m["name"])
        lvl = eff[k] = effective_d1_level(rules, m, avg)
        row = translate(rules, curves, med, m, lambda d, l=lvl: map_level(rules, l, d), rid, m["name"])
        row["d1EffectiveLevel"] = round(lvl, 1)
        rows.append(row)

    bonus = rules["uniques"]["boss_level_bonus"]
    for u in uniques:
        base = monsters[num(u["type"])]
        m = dict(base)
        m["hitPointsMinimum"] = m["hitPointsMaximum"] = u["maxHp"]
        m["minDamage"], m["maxDamage"] = u["minDamage"], u["maxDamage"]
        m["resistance"] = m["resistanceHell"] = u["resistance"]
        lvl = eff[num(u["type"])]
        row = translate(rules, curves, med, m,
                        lambda d, l=lvl: min(rules["level_map"][d]["max"], map_level(rules, l, d) + bonus[d]),
                        row_id(u["name"]), u["name"], boss=True)
        row["d1Base"] = base["name"]
        rows.append(row)

    # the cut quests' monsters (rules/darkening/cut_quests.json): bosses built on a Diablo I family, at the
    # area level of the dungeon level they stand on, like Diablo I's own uniques
    cq = os.path.join(os.path.dirname(a.rules), "darkening", "cut_quests.json")
    restored = json.load(open(cq, encoding="utf-8")).get("monsters", []) if os.path.exists(cq) and a.game == "hellfire" else []
    by_name = {m["name"]: k for k, m in enumerate(monsters)}
    for u in restored:
        k = by_name.get(u["base"])
        if k is None:
            raise SystemExit("cut quest monster %s: no Diablo I monster %r" % (u["name"], u["base"]))
        m = dict(monsters[k])
        m["hitPointsMinimum"] = m["hitPointsMaximum"] = str(u["hp"])
        m["minDamage"], m["maxDamage"] = str(u["damage"][0]), str(u["damage"][1])
        lvl = avg.get(u["dlvl"], eff[k])
        row = translate(rules, curves, med, m,
                        lambda d, l=lvl: min(rules["level_map"][d]["max"], map_level(rules, l, d) + bonus[d]),
                        row_id(u["name"]), u["name"], boss=True)
        row.update(d1Base=monsters[k]["name"], d1Restored="cut quest " + u["quest"], d1DungeonLevel=u["dlvl"])
        if u.get("umods"):   # Diablo II's own boss modifiers, by MonUMod name (the engine applies them)
            row["d1UMods"] = ",".join(u["umods"])
        rows.append(row)

    cut_anchor = {u["name"]: u["anchor"] for u in restored if u.get("anchor")}  # the Uber Butcher event's Ubers
    for r in rows:
        target = rules["anchors"]["rows"].get(r["NameStr"]) or cut_anchor.get(r["NameStr"])
        if target:
            anchor(r, d2_by_id[target])

    os.makedirs(a.out, exist_ok=True)
    areas = area_levels(rules, avg, d2_text(a.d2, "levels.txt"))
    write(os.path.join(a.out, "darkening_levels.tsv"), areas)
    write(os.path.join(a.out, "monstats.tsv"), rows)
    write(os.path.join(a.out, "monsters_effective.tsv"), [effective(r, lvl_table) for r in rows])
    print("%d monsters, %d uniques, %d restored, %d dungeon levels -> %s" % (
        len(monsters), len(uniques), len(restored), len(areas), a.out))
    for r in areas:
        print("  %-12s Diablo I monster level %4.1f -> Normal %2d, Nightmare %2d, Hell %2d" % (
            r["Area"], r["d1MonsterLevel"], r["MonLvl1Ex"], r["MonLvl2Ex"], r["MonLvl3Ex"]))
    for k, (ca, cb) in sorted(curves.items()):
        print("  Diablo I typical %-15s level 1: %6.0f  level 30: %6.0f" % (k, typical(curves, k, 1), typical(curves, k, 30)))


if __name__ == "__main__":
    main()
