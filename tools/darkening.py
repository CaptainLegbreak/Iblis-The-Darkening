"""Layer 3: the Darkening's own changes on top of the translated tables.

Reads the layer 2 tables (out/d2/tables/), Diablo II's own tables from the user's archives, and the rules
in rules/darkening/. Writes the mod's tables to out/d2/mod/ (never committed).

  python tools/darkening.py drops --d2 "../../Diablo II/patch_d2.mpq"

drops: treasure classes for every Darkening monster (Diablo I's rates, Diablo II's rare and unique
chances), the bosses' fixed drops, rare-capable Diablo I affixes, spellbooks in Diablo II's equipment
classes, and the monster table with its treasure classes, density and experience scale. drops_report.txt
gives the chances per level band.
"""
import argparse
import json
import math
import os
import re
import statistics
import sys

sys.path.insert(0, os.path.dirname(__file__))
from translate_monsters import d2_text, num, tsv, write  # noqa: E402

HERE = os.path.dirname(__file__)
DIFFS = (("", "normal"), ("(N)", "nightmare"), ("(H)", "hell"))


def tc_name(n, suf):
    return "Darkening %s%d" % (suf + " " if suf else "", n)


def band_of(level, band, top):
    return min(top, max(band, int(math.ceil(level / band)) * band))


def d1_magic_chance(d1_level):
    """Diablo I: magic when random(100) <= 10 or random(100) <= level."""
    return 1 - 0.89 * (1 - min(1.0, (d1_level + 1) / 100))


def d2_chance(ratio, quality, mlvl, qlvl, mod=0):
    """Diablo II's quality roll: chance of success for one quality (itemratio.txt, version 1 row)."""
    r = num(ratio[quality]) - (mlvl - qlvl) / num(ratio[quality + "Divisor"])
    c = max(num(ratio[quality + "Min"]), int(r * 128))
    c -= c * mod // 1024
    return min(1.0, 128 / max(1, c))


def magic_mod(ratio, mlvl, qlvl, target):
    """The treasure-class Magic modifier (0-1024) that makes Diablo II's magic roll give target."""
    r = num(ratio["Magic"]) - (mlvl - qlvl) / num(ratio["MagicDivisor"])
    c = max(num(ratio["MagicMin"]), int(r * 128))
    need = 128 / target
    if need >= c:
        return 0
    return max(0, min(1024, round((1 - need / c) * 1024)))


def cmd_drops(a):
    rules = json.load(open(os.path.join(a.rules, "darkening", "drops.json"), encoding="utf-8"))
    mrules = json.load(open(os.path.join(a.rules, "monsters.json"), encoding="utf-8"))
    T = lambda n: tsv(os.path.join(a.tables, n + ".tsv"))  # noqa: E731
    monstats, tcs = T("monstats"), T("treasureclass")
    weapons, armor, misc = T("weapons"), T("armor"), T("misc")
    prefixes, suffixes, uniques = T("magicprefix"), T("magicsuffix"), T("uniqueitems")
    d1_monsters = tsv(os.path.join(a.d1tables, a.game, "monsters.tsv"))
    ratio = next(r for r in d2_text(a.d2, "itemratio.txt") if r.get("Version") == "1" and r.get("Uber") == "0"
                 and r.get("Class Specific") == "0")
    d2_tcs = d2_text(a.d2, "treasureclassex.txt")
    d2_armor = d2_text(a.d2, "armor.txt")
    boss_mods = next(r for r in d2_tcs if r.get("Treasure Class") == rules["bosses"]["from_d2_tc"])
    band = 3
    by_name = {r["Treasure Class"]: r for r in tcs}
    top = max(num(r["level"]) for r in tcs)
    nmap = mrules["level_map"]["normal"]
    bases = {r["code"]: r for r in weapons + armor + misc}

    def weight(tc):
        return sum(num(tc.get("Prob%d" % k)) for k in range(1, 400) if tc.get("Item%d" % k))

    never = {m["name"] for m in d1_monsters if num(m.get("treasure")) & 0x4000}
    fixed = rules["bosses"]["fixed"]
    bands_all = [b for b in range(band, top + band, band) if "Darkening item %d" % b in by_name
                 or any("Darkening %s %d" % (k, b) in by_name for k in ("weap", "armo", "misc"))]

    def band_for(level):
        b = band_of(level, band, top)
        while b not in bands_all and b > band:
            b -= band
        return b

    used = {(suf, band_for(num(m.get("Level" + suf)))) for m in monstats for suf, _ in DIFFS
            if m["NameStr"] not in never and m["NameStr"] not in fixed and not num(m.get("boss"))}
    used_boss = {band_for(num(m.get("Level" + suf))) for m in monstats for suf, _ in DIFFS
                 if num(m.get("boss")) and m["NameStr"] not in fixed}

    out_tcs, report = [], []
    # books per band, for the Diablo II patch
    books = [r for r in misc if r.get("d1MiscId") == "BOOK" and num(r.get("spawnable"))]
    for n in range(band, top + band, band):
        kinds = [k for k in ("weap", "armo", "misc") if "Darkening %s %d" % (k, n) in by_name]
        if not kinds:
            continue
        item = {"Treasure Class": "Darkening item %d" % n, "level": n, "Picks": 1}
        for k, kind in enumerate(kinds, 1):
            sub = by_name["Darkening %s %d" % (kind, n)]
            item["Item%d" % k], item["Prob%d" % k] = sub["Treasure Class"], weight(sub)
        out_tcs.append(item)
        quals = [num(bases[c]["level"]) for kind in kinds for c in
                 [by_name["Darkening %s %d" % (kind, n)]["Item%d" % k] for k in range(1, 400)
                  if by_name["Darkening %s %d" % (kind, n)].get("Item%d" % k)] if c in bases]
        q = statistics.median(quals) if quals else n
        nr = rules["normal"]
        for suf, diff in DIFFS:
            if (suf, n) not in used:
                continue
            # Diablo I's magic chance at the Diablo I level of a monster of this band in this difficulty
            # (Diablo I raises monster levels by 15 in Nightmare and 30 in Hell)
            mp = mrules["level_map"][diff]
            d1_level = max(1.0, 1 + (n - mp["from"]) / mp["per_level"]) + rules["quality"]["d1_level_bonus"][diff]
            target = d1_magic_chance(d1_level)
            mm = magic_mod(ratio, n, q, target)
            out_tcs.append({"Treasure Class": tc_name(n, suf), "level": n, "Picks": 1, "NoDrop": nr["nothing"],
                            "Magic": mm, "Item1": "gld", "Prob1": nr["gold"], "Item2": "Darkening item %d" % n,
                            "Prob2": nr["item"]})
            report.append("%-9s %3d   %5.1f   %5.1f%%  %5.1f%%   %4d   %5.2f%%  %5.2f%%   %5.2f%%  %5.2f%%" % (
                diff, n, d1_level, 100 * target, 100 * d2_chance(ratio, "Magic", n, q), mm,
                100 * d2_chance(ratio, "Rare", n, q), 100 * d2_chance(ratio, "Unique", n, n),
                100 * d2_chance(ratio, "Rare", n, q, num(boss_mods["Rare"])),
                100 * d2_chance(ratio, "Unique", n, n, num(boss_mods["Unique"]))))
        if n in used_boss:
            out_tcs.append({"Treasure Class": "Darkening boss %d" % n, "level": n, "Picks": 1, "NoDrop": 0,
                            "Unique": boss_mods["Unique"], "Set": boss_mods["Set"], "Rare": boss_mods["Rare"],
                            "Magic": boss_mods["Magic"], "Item1": "Darkening item %d" % n, "Prob1": 1})
        bk = [b for b in books if num(b["level"]) <= n]
        if bk:
            row = {"Treasure Class": "Darkening books %d" % n, "level": n, "Picks": 1}
            for k, b in enumerate(bk, 1):
                row["Item%d" % k], row["Prob%d" % k] = b["code"], max(1, num(b.get("d1DropRate")))
            out_tcs.append(row)

    # bosses with their own uniques (Diablo I: SpawnUnique, nothing else)
    uidx = {u["d1Name"]: u["index"] for u in uniques}
    for boss, unique in rules["bosses"]["fixed"].items():
        out_tcs.append({"Treasure Class": "Darkening %s" % boss, "Picks": 1, "NoDrop": 0,
                        "Item1": "unique:%s" % uidx.get(unique, unique), "Prob1": 1})

    # the monster table: treasure classes per difficulty, density, experience scale
    scale = rules["monsters"]["experience_scale"]
    names = {r["Treasure Class"] for r in out_tcs}
    for m in monstats:
        for suf, _ in DIFFS:
            lv = num(m.get("Level" + suf))
            b = band_for(lv)
            if m["NameStr"] in never:
                tc = ""
            elif m["NameStr"] in fixed:
                tc = "Darkening %s" % m["NameStr"]
            elif num(m.get("boss")):
                tc = "Darkening boss %d" % b
            else:
                tc = tc_name(b, suf)
            for k in (1, 2, 3, 4):
                m["TreasureClass%d%s" % (k, suf)] = tc
            if scale != 1:
                m["Exp" + suf] = round(num(m.get("Exp" + suf)) * scale)
        m["d1Density"] = rules["monsters"]["density"]

    # rares: every Diablo I affix except the cursed ones
    for r in prefixes + suffixes:
        r["rare"] = 0 if num(r.get("d1Cursed")) and not rules["quality"]["rares"]["cursed"] else 1

    # spellbooks in Diablo II's equipment classes
    patch = []
    book_bands = sorted(num(r["level"]) for r in out_tcs if r["Treasure Class"].startswith("Darkening books"))
    for t in d2_tcs:
        name = t.get("Treasure Class", "")
        if rules["spellbooks"]["patch"] not in name or not name.startswith("Act"):
            continue
        armo = [(t["Item%d" % k], num(t["Prob%d" % k])) for k in range(1, 11)
                if re.fullmatch(r"armo\d+", t.get("Item%d" % k, ""))]
        if not armo or not book_bands:
            continue
        code, w = armo[0]
        lvl = int(code[4:])
        count = sum(1 for r in d2_armor if r.get("spawnable") == "1" and lvl - 3 < num(r.get("level")) <= lvl) or 1
        bb = max([b for b in book_bands if b <= max(lvl, book_bands[0])] or book_bands[:1])
        patch.append({"Treasure Class": name, "add Item": "Darkening books %d" % bb,
                      "add Prob": max(1, round(w / count)), "why": "one armour base's share of %s (%d bases)" % (code, count)})

    os.makedirs(a.out, exist_ok=True)
    write(os.path.join(a.out, "treasureclass.tsv"), tcs + out_tcs)
    write(os.path.join(a.out, "treasureclass_d2_patch.tsv"), patch)
    write(os.path.join(a.out, "monstats.tsv"), monstats)
    write(os.path.join(a.out, "magicprefix.tsv"), prefixes)
    write(os.path.join(a.out, "magicsuffix.tsv"), suffixes)
    with open(os.path.join(a.out, "drops_report.txt"), "w", encoding="utf-8") as f:
        f.write("Per kill: nothing %d %%, gold %d %%, an item %d %% (normal monsters); Diablo I's bosses always drop "
                "an item, at least magic.\n\n" % (rules["normal"]["nothing"], rules["normal"]["gold"],
                                                  rules["normal"]["item"]))
        f.write("difficulty band D1 lvl  magic    (D2 alone)  mod    rare    unique  | boss: rare  unique   (unique: a "
                "unique whose level is the band's)\n")
        f.writelines(r + "\n" for r in report)
        f.write("\nMonsters that never drop: %s\nFixed drops: %s\nSpellbooks added to %d Diablo II equipment "
                "classes.\n" % (", ".join(sorted(never)), ", ".join("%s: %s" % kv for kv in fixed.items()), len(patch)))
    print("%d Darkening treasure classes, %d monsters assigned, %d rare-capable affixes, spellbooks in %d Diablo II "
          "classes -> %s" % (len(out_tcs), len(monstats), sum(1 for r in prefixes + suffixes if r["rare"]),
                             len(patch), a.out))
    for r in report[:3] + report[-3:]:
        print("  " + r)


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    sub = ap.add_subparsers(dest="cmd", required=True)
    d = sub.add_parser("drops")
    d.add_argument("--game", default="hellfire", choices=("diablo", "hellfire"))
    d.add_argument("--d2", required=True, help="Diablo II archive with the excel tables (patch_d2.mpq for 1.14d)")
    d.add_argument("--tables", default="out/d2/tables", help="layer 2 tables")
    d.add_argument("--d1tables", default="out/tables", help="layer 1 tables")
    d.add_argument("--rules", default=os.path.join(HERE, "..", "rules"))
    d.add_argument("--out", default="out/d2/mod")
    a = ap.parse_args()
    {"drops": cmd_drops}[a.cmd](a)


if __name__ == "__main__":
    main()
