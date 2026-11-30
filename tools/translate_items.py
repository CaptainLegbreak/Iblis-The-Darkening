"""Layer 2: turn Diablo I's item tables into Diablo II style item rows.

Reads the tables tools/exetables.py extracted (out/tables/<game>/), Diablo II's
weapons/armor/properties tables from the user's 1.14d archives, and the rules in
rules/items.json (levels come from rules/monsters.json). Writes, under
out/d2/tables/ (or --out):

  weapons.tsv, armor.tsv, misc.tsv   item bases in Diablo II's columns, plus d1* columns
  magicprefix.tsv, magicsuffix.tsv   Diablo I's prefixes and suffixes
  uniqueitems.tsv                    Diablo I's unique items
  treasureclass.tsv                  'Darkening weap/armo/misc N' item lists per level band
  items_unmapped.txt                 Diablo I powers with no Diablo II property, and where they are used

Nothing here is committed; only this script and the rules are.

  python tools/translate_items.py --game hellfire --d2 "../../Diablo II/patch_d2.mpq"
"""
import argparse
import collections
import json
import os
import statistics
import sys

sys.path.insert(0, os.path.dirname(__file__))
from translate_monsters import d2_text, map_level, num, tsv, write  # noqa: E402

HERE = os.path.dirname(__file__)


def level(mrules, d1_level):
    return map_level(mrules, max(1, d1_level), "normal")


# ---------------------------------------------------------------- bases

def d1_base_stats(it):
    return {
        "damage": (num(it["minDamage"]) + num(it["maxDamage"])) / 2,
        "armor": (num(it["minArmor"]) + num(it["maxArmor"])) / 2,
        "str": num(it["minStrength"]),
        "dex": num(it["minDexterity"]),
        "dur": num(it["durability"]),
        "cost": num(it["value"]),
    }


def d2_base_stats(d):
    lo = num(d.get("mindam")) or num(d.get("2handmindam"))
    hi = num(d.get("maxdam")) or num(d.get("2handmaxdam"))
    return {
        "damage": (lo + hi) / 2,
        "armor": (num(d.get("minac")) + num(d.get("maxac"))) / 2,
        "str": num(d.get("reqstr")),
        "dex": num(d.get("reqdex")),
        "dur": num(d.get("durability")),
        "cost": num(d.get("cost")),
    }


def fit_factors(items, d2_by_name, fixed):
    ratios = collections.defaultdict(list)
    for it in items:
        d = d2_by_name.get(it["name"].lower())
        if not d or it["class"] not in ("Weapon", "Armor"):
            continue
        a, b = d1_base_stats(it), d2_base_stats(d)
        for k in a:
            if a[k] > 0 and b[k] > 0:
                ratios[k].append(b[k] / a[k])
    factors = {k: round(statistics.median(v), 3) for k, v in ratios.items()}
    factors.update(fixed)
    return factors, {k: len(v) for k, v in ratios.items()}


def scaled(v, f, lo=0):
    return max(lo, round(num(v) * f)) if num(v) else 0


def base_rows(items, br, mrules, factors, d2_by_name):
    weapons, armor, misc, codes = [], [], [], {}
    for i, it in enumerate(items):
        code = "%s%02x" % (br["code_prefix"], i)
        codes[i] = code
        d2 = d2_by_name.get(it["name"].lower())
        row = {"name": it["name"], "code": code, "namestr": code, "version": 100,
               "spawnable": 1 if num(it["dropRate"]) else 0,
               "level": level(mrules, num(it["minMonsterLevel"])), "levelreq": 0,
               "cost": scaled(it["value"], factors["cost"], 1),
               "d1Index": i, "d1Class": it["class"], "d1DropRate": it["dropRate"],
               "d1Graphic": it["cursorGraphic"], "d1UniqueBase": it.get("uniqueBaseItem", ""),
               "d2Match": d2["code"] if d2 else ""}
        t = it["itemType"]
        if it["class"] == "Weapon":
            typ = br["types"].get(t, "weap")
            if t == "Mace" and it["name"] in br["club_names"]:
                typ = "club"
            lo, hi = scaled(it["minDamage"], factors["damage"], 1), scaled(it["maxDamage"], factors["damage"], 1)
            two = it["equipType"] == "Two-handed"
            row.update({"type": typ, "2handed": 1 if two else 0,
                        "reqstr": scaled(it["minStrength"], factors["str"]),
                        "reqdex": scaled(it["minDexterity"], factors["dex"]),
                        "durability": scaled(it["durability"], factors["dur"], 1)})
            if two and t != "Bow":
                row.update({"2handmindam": lo, "2handmaxdam": hi})
            else:
                row.update({"mindam": lo, "maxdam": hi})
            row["d1ReqMag"] = it["minMagic"]
            row["d1Spell"] = it["spell"]
            weapons.append(row)
        elif it["class"] == "Armor":
            typ = br["types"].get(t, "tors")
            row.update({"type": typ,
                        "minac": scaled(it["minArmor"], factors["armor"], 1),
                        "maxac": scaled(it["maxArmor"], factors["armor"], 1),
                        "reqstr": scaled(it["minStrength"], factors["str"]),
                        "durability": scaled(it["durability"], factors["dur"], 1)})
            if typ == "shie":
                row["block"] = num(d2.get("block")) if d2 and d2.get("block") else br["shield_block"]["default"]
            armor.append(row)
        else:
            if it["class"] == "Quest":
                typ = br["quest_type"]
            elif it["class"] == "Gold":
                typ = "gold"
            else:
                typ = br["misc_types"].get(it["miscId"]) or br["types"].get(t) or br["misc_default"]
            row.update({"type": typ, "d1MiscId": it["miscId"], "d1Spell": it["spell"],
                        "d1ReqMag": it["minMagic"], "useable": 1 if it["usable"] == "true" else 0})
            misc.append(row)
    return weapons, armor, misc, codes


# ---------------------------------------------------------------- powers

class Powers:
    def __init__(self, prules, factors):
        self.map = prules["map"]
        self.tohit = {int(k): v for k, v in prules["tohit_damp"].items() if k.isdigit()}
        self.f = factors
        self.unmapped = collections.defaultdict(list)

    def convert(self, power, v1, v2, where, base=None):
        """-> list of (code, param, min, max)."""
        out = []
        entries = self.map.get(power)
        if entries is None:
            self.unmapped[power].append(where)
            return [("d1_" + power, "", v1, v2)]
        for e in entries:
            sign = e.get("sign", 1)
            kind = e.get("kind")
            if kind == "drop":
                continue
            if kind == "tohit_damp":
                lo, hi = self.tohit.get(v1, (0, 0))
                if not hi:
                    self.unmapped[power + " (to-hit part, damage %d)" % v1].append(where)
                    continue
                out.append(("att%", "", lo, hi) if sign > 0 else ("att%", "", -hi, -lo))
                continue
            if kind in ("set_damage", "set_ac", "set_dur"):
                if not base:
                    self.unmapped[power].append(where)
                    out.append(("d1_" + power, "", v1, v2))
                    continue
                if kind == "set_damage":
                    blo = num(base.get("mindam") or base.get("2handmindam"))
                    bhi = num(base.get("maxdam") or base.get("2handmaxdam"))
                    lo, hi = round(v1 * self.f["damage"]) - blo, round(v2 * self.f["damage"]) - bhi
                    out += [("dmg-min", "", lo, lo), ("dmg-max", "", hi, hi)]
                elif kind == "set_ac":
                    d = round(v1 * self.f["armor"]) - (num(base.get("minac")) + num(base.get("maxac"))) // 2
                    out.append(("ac", "", d, d))
                else:
                    d = round(v1 * self.f["dur"]) - num(base.get("durability"))
                    out.append(("dur", "", d, d))
                continue
            if "fixed" in e:
                lo = hi = e["fixed"]
            elif "fixed_range" in e:
                lo, hi = e["fixed_range"]
            else:
                s = e.get("scale", 1)
                lo, hi = round(v1 * s), round(v2 * s)
            if sign < 0:
                lo, hi = -max(abs(lo), abs(hi)), -min(abs(lo), abs(hi))
            out.append((e["code"], e.get("param", ""), min(lo, hi), max(lo, hi)))
        return out


def affix_rows(affixes, ar, mrules, powers, kind):
    rows = []
    for i, a in enumerate(affixes):
        where = "%s %s" % (kind, a["name"])
        row = {"Name": a["name"], "version": 100, "spawnable": 1, "rare": 0,
               "level": level(mrules, num(a["minLevel"])), "maxlevel": "", "levelreq": 0,
               "frequency": ar["frequency"], "group": a["power"]}
        if a["useful"] != "true" and not ar["cursed_spawnable"]:
            row["spawnable"] = 0
        mods = powers.convert(a["power"], num(a["power.value1"]), num(a["power.value2"]), where)
        for n, (code, par, lo, hi) in enumerate(mods[:3], 1):
            row.update({"mod%dcode" % n: code, "mod%dparam" % n: par, "mod%dmin" % n: lo, "mod%dmax" % n: hi})
        itypes, etypes = [], []
        for t in a["itemTypes"].split(","):
            itypes += [x for x in ar["itypes"].get(t, []) if x not in itypes]
            etypes += [x for x in ar["etypes"].get(t, []) if x not in etypes]
        etypes = [e for e in etypes if e not in itypes]
        for n, t in enumerate(itypes[:7], 1):
            row["itype%d" % n] = t
        for n, t in enumerate(etypes[:5], 1):
            row["etype%d" % n] = t
        row.update({"d1Power": a["power"], "d1Min": a["power.value1"], "d1Max": a["power.value2"],
                    "d1Level": a["minLevel"], "d1ItemTypes": a["itemTypes"], "d1Alignment": a["alignment"],
                    "d1Useful": a["useful"]})
        rows.append(row)
    return rows


def unique_rows(uniques, items, codes, all_bases, mrules, powers, factors):
    by_ubase = {}
    for i, it in enumerate(items):
        ub = it.get("uniqueBaseItem", "")
        if ub and ub != "NONE":
            by_ubase.setdefault(ub, i)
    rows = []
    for u in uniques:
        i = by_ubase.get(u["uniqueBaseItem"])
        base = all_bases.get(codes[i]) if i is not None else None
        row = {"index": u["name"], "version": 100, "enabled": 1, "rarity": 1,
               "lvl": level(mrules, num(u["minLevel"])), "lvl req": 0,
               "code": codes[i] if i is not None else "", "*type": items[i]["name"] if i is not None else "",
               "cost mult": 5, "cost add": scaled(u["value"], factors["cost"])}
        n = 0
        for p in range(num(u.get("powerCount"), 6)):
            power = u.get("power%d" % p, "")
            if not power:
                continue
            mods = powers.convert(power, num(u["power%d.value1" % p]), num(u["power%d.value2" % p]),
                                  "unique " + u["name"], base)
            for code, par, lo, hi in mods:
                n += 1
                row.update({"prop%d" % n: code, "par%d" % n: par, "min%d" % n: lo, "max%d" % n: hi})
        row.update({"d1UniqueBase": u["uniqueBaseItem"], "d1Level": u["minLevel"], "d1Value": u["value"]})
        if i is None:
            powers.unmapped["unique base " + u["uniqueBaseItem"]].append("unique " + u["name"])
        rows.append(row)
    return rows


def treasure_rows(tr, groups):
    rows = []
    top = max(num(r["level"]) for g in groups.values() for r in g)
    for kind, bases in groups.items():
        for n in range(tr["band"], top + tr["band"], tr["band"]):
            pool = [r for r in bases if r["spawnable"] and num(r["level"]) <= n]
            if not pool:
                continue
            row = {"Treasure Class": "Darkening %s %d" % (kind, n), "level": n, "Picks": tr["picks"]}
            for k, r in enumerate(pool, 1):
                row["Item%d" % k] = r["code"]
                row["Prob%d" % k] = num(r["d1DropRate"])
            rows.append(row)
    return rows


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--game", default="hellfire", choices=("diablo", "hellfire"))
    ap.add_argument("--tables", default="out/tables")
    ap.add_argument("--d2", required=True, help="Diablo II archive with weapons.txt and armor.txt (patch_d2.mpq for 1.14d)")
    ap.add_argument("--rules", default=os.path.join(HERE, "..", "rules"))
    ap.add_argument("--out", default="out/d2/tables")
    a = ap.parse_args()

    rules = json.load(open(os.path.join(a.rules, "items.json"), encoding="utf-8"))
    mrules = json.load(open(os.path.join(a.rules, "monsters.json"), encoding="utf-8"))
    src = os.path.join(a.tables, a.game)
    items = tsv(os.path.join(src, "items.tsv"))
    d2_by_name = {r["name"].lower(): r for r in d2_text(a.d2, "weapons.txt") + d2_text(a.d2, "armor.txt")
                  if r.get("name") and r.get("code")}
    d2_props = {r["code"] for r in d2_text(a.d2, "properties.txt") if r.get("code")}

    factors, counts = fit_factors(items, d2_by_name, rules["bases"]["factors"])
    weapons, armor, misc, codes = base_rows(items, rules["bases"], mrules, factors, d2_by_name)
    all_bases = {r["code"]: r for r in weapons + armor + misc}
    powers = Powers(rules["powers"], factors)
    prefixes = affix_rows(tsv(os.path.join(src, "item_prefixes.tsv")), rules["affixes"], mrules, powers, "prefix")
    suffixes = affix_rows(tsv(os.path.join(src, "item_suffixes.tsv")), rules["affixes"], mrules, powers, "suffix")
    uniques = unique_rows(tsv(os.path.join(src, "unique_items.tsv")), items, codes, all_bases, mrules, powers,
                          factors)
    tcs = treasure_rows(rules["treasure_classes"], {"weap": weapons, "armo": armor,
                                                    "misc": [r for r in misc if r["type"] not in ("ques", "gold")]})

    os.makedirs(a.out, exist_ok=True)
    for name, rows in (("weapons", weapons), ("armor", armor), ("misc", misc), ("magicprefix", prefixes),
                       ("magicsuffix", suffixes), ("uniqueitems", uniques), ("treasureclass", tcs)):
        write(os.path.join(a.out, name + ".tsv"), rows)

    used = collections.Counter()
    for r in prefixes + suffixes:
        for n in (1, 2, 3):
            if r.get("mod%dcode" % n):
                used[r["mod%dcode" % n]] += 1
    for r in uniques:
        for n in range(1, 13):
            if r.get("prop%d" % n):
                used[r["prop%d" % n]] += 1
    bad = sorted(c for c in used if not c.startswith("d1_") and c not in d2_props)
    with open(os.path.join(a.out, "items_unmapped.txt"), "w", encoding="utf-8") as f:
        f.write("Diablo I powers with no Diablo II property (kept as d1_<NAME>), and where they are used.\n\n")
        for p, where in sorted(powers.unmapped.items()):
            f.write("%s (%d): %s\n" % (p, len(where), ", ".join(where)))
        if bad:
            f.write("\nCodes in the rules that Diablo II's properties.txt doesn't have: %s\n" % ", ".join(bad))

    print("factors (Diablo II / Diablo I, median over same-name bases):",
          ", ".join("%s %.2f (%d)" % (k, v, counts.get(k, 0)) for k, v in sorted(factors.items())))
    print("%d weapons, %d armour, %d misc, %d prefixes, %d suffixes, %d uniques, %d treasure classes -> %s"
          % (len(weapons), len(armor), len(misc), len(prefixes), len(suffixes), len(uniques), len(tcs), a.out))
    print("powers without a Diablo II property: %d (%s)" % (len(powers.unmapped), ", ".join(sorted(powers.unmapped))))
    if bad:
        print("WARNING: unknown Diablo II property codes:", ", ".join(bad))


if __name__ == "__main__":
    main()
