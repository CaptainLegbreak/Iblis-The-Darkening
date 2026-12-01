"""Layer 2: turn Diablo I's and Hellfire's spells into Diablo II skills.

Reads the spell, missile and missile-graphic tables tools/exetables.py extracted (out/tables/<game>/),
Diablo II's skills.txt from the user's archives, and rules/spells.json (Diablo I's damage formulas,
the Diablo II model skills, requirements and tree placement). Writes, under out/d2/tables/ (or --out):

  skills.tsv          one row per spell: tree, required level, element, damage and mana in Diablo II's
                      skills.txt columns (EMin/EMax with per-level increments, HitShift 8 so the numbers are
                      plain damage), plus d1* columns with the source numbers
  skill_levels.tsv    each damage spell's damage and mana at skill levels 1-20, for checking
  spells_report.txt   the conversion per skill level and every namesake against its Diablo II skill

Nothing here is committed; only this script and the rules are.

  python tools/translate_spells.py --game hellfire --d2 "../../Diablo II/patch_d2.mpq"
"""
import argparse
import json
import os
import statistics
import sys

sys.path.insert(0, os.path.dirname(__file__))
from translate_monsters import d2_text, num, tsv, write  # noqa: E402

HERE = os.path.dirname(__file__)
BRACKETS = [(2, 8), (9, 16), (17, 22), (23, 28), (29, 99)]




def mana_cost(mana, per_level):
    """Diablo II's mana columns hold whole numbers, scaled by manashift: a cost is (mana + lvlmana * (level - 1))
    << manashift >> 8. The coarsest shift that gives the per-level change to 0.02 mana is used."""
    for shift in range(8, -1, -1):
        scale = 2 ** (8 - shift)
        if abs(round(per_level * scale) / scale - per_level) <= 0.02 or shift == 0:
            return {"manashift": shift, "mana": mana * scale, "lvlmana": round(per_level * scale),
                    "d1ManaPerLevelExact": round(per_level, 3)}

def grow(x, slvl):
    for _ in range(int(slvl)):
        x += x / 8
    return x


def d1_damage(formula, clvl, slvl, mag):
    """(min, max) of a Diablo I damage formula."""
    env = {"clvl": clvl, "slvl": slvl, "mag": mag, "grow": lambda x: grow(x, slvl)}
    lo = eval(formula["min"], {"__builtins__": {}}, env)
    hi = eval(formula["max"], {"__builtins__": {}}, env)
    return max(0.0, lo), max(0.0, hi)


def d1_mana(sp, slvl):
    cost, adj, floor = num(sp["manaCost"]), num(sp["manaMultiplier"]), num(sp["minMana"])
    if cost == 255:
        return None          # 'all your mana' (Hellfire's scroll spells)
    return max(floor, cost - adj * (slvl - 1))


def d2_damage(row, n):
    """(min, max) of a Diablo II skill's elemental damage at skill level n."""
    def at(base, prefix):
        v = num(row.get(base))
        for b, (lo, hi) in enumerate(BRACKETS, 1):
            steps = max(0, min(n, hi) - lo + 1)
            v += steps * num(row.get("%sLev%d" % (prefix, b)))
        return v * 2 ** num(row.get("HitShift"), 8) / 256
    return at("EMin", "EMin"), at("EMax", "EMax")


def d2_mana(row, n):
    return (num(row.get("mana")) + num(row.get("lvlmana")) * (n - 1)) * 2 ** num(row.get("manashift"), 8) / 256


def magic_req(sp):
    """Diablo I's Magic requirement to learn the spell from a book (none when the program stores -1)."""
    v = num(sp.get("minIntelligence"))
    return v if 0 < v < 2 ** 31 else 0


def tier_for(rules, sp):
    req = rules["requirements"]
    lvl = num(sp["bookLevel"]) if num(sp["bookLevel"]) > 0 else num(sp["staffLevel"])
    if lvl <= 0:
        return None
    a, b = req["from_book"]
    tiers = req["tiers"]
    x = tiers[0] + (lvl - a) * (tiers[-1] - tiers[0]) / (b - a)
    return min(tiers, key=lambda t: abs(t - x))


def increments(values):
    """Per-level increments per Diablo II bracket (levels 2-8, 9-16, 17-22, 23-28, 29+)."""
    out = []
    for lo, hi in BRACKETS:
        steps = [values[n] - values[n - 1] for n in range(lo, min(hi, len(values) - 1) + 1) if n < len(values)]
        out.append(round(sum(steps) / len(steps)) if steps else (out[-1] if out else 0))
    return out


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--game", default="hellfire", choices=("diablo", "hellfire"))
    ap.add_argument("--tables", default="out/tables")
    ap.add_argument("--d2", required=True, help="Diablo II archive with skills.txt (patch_d2.mpq for 1.14d)")
    ap.add_argument("--rules", default=os.path.join(HERE, "..", "rules", "spells.json"))
    ap.add_argument("--out", default="out/d2/tables")
    a = ap.parse_args()

    rules = json.load(open(a.rules, encoding="utf-8"))
    src = os.path.join(a.tables, a.game)
    spells = tsv(os.path.join(src, "spells.tsv"))
    missiles = {i: r for i, r in enumerate(tsv(os.path.join(src, "missiles.tsv")))} \
        if os.path.exists(os.path.join(src, "missiles.tsv")) else {}
    sprites = {num(r["graphic"]): r["name"] for r in tsv(os.path.join(src, "missile_sprites.tsv"))} \
        if os.path.exists(os.path.join(src, "missile_sprites.tsv")) else {}
    d2 = {r["skill"]: r for r in d2_text(a.d2, "skills.txt") if r.get("skill")}
    ref = rules["reference"]
    formulas = rules["formulas"]
    nmax, cap = ref["d2_slvl_max"], ref["d1_slvl_cap"]
    by_name = {s["name"]: s for s in spells}
    req = {s["name"]: rules["requirements"].get("fixed", {}).get(s["name"]) or tier_for(rules, s) for s in spells}

    models = {k: v for k, v in rules["models"].items() if isinstance(v, dict) and v.get("d2") in d2 and k in by_name}
    rp = rules["models"]["reference"]

    def d1_ref(name):
        clvl, slvl = rp["clvl"], rp["slvl"]
        lo, hi = d1_damage(formulas[name], clvl, slvl, ref["magic"][0] + ref["magic"][1] * clvl)
        return (lo + hi) / 2

    def strength(name):
        m = models[name]
        if "r" in m:
            return m["r"]
        twin = m.get("twin")
        k = d1_ref(name) / d1_ref(twin) if twin and d1_ref(twin) else 1.0
        return min(k, rules["models"].get("max_strength", k))

    def mana_strength(name):
        m = models[name]
        twin = m.get("twin")
        a1, b1 = d1_mana(by_name[name], 1), d1_mana(by_name[twin], 1) if twin in by_name else None
        return a1 / b1 if a1 and b1 else 1.0

    ratios = [d2_mana(d2[m["d2"]], 1) / d1_mana(by_name[m["twin"]], 1) for k_, m in models.items()
              if m.get("twin") == k_ and d1_mana(by_name[k_], 1)]
    mana_scale = statistics.median(ratios) if ratios else 1.0
    rows, levels, report = [], [], []
    for sp in spells:
        name = sp["name"]
        tree = rules["trees"].get(name, "")
        f = formulas.get(name, {})
        r = req[name]
        m = [missiles.get(num(x)) for x in sp.get("missiles", "").split(",") if num(x) > 0]
        row = {"skill": name, "Id": "darkening:" + name, "tree": tree, "reqlevel": r or "",
               "EType": {"fire": "fire", "ltng": "ltng", "mag": "mag", "phys": ""}.get(f.get("element", ""), ""),
               "manashift": 8, "d1Spell": 1, "d1Id": sp["id"], "d1ManaCost": sp["manaCost"],
               "d1ManaPerLevel": sp["manaMultiplier"], "d1MinMana": sp["minMana"], "d1BookLevel": sp["bookLevel"],
               "d1StaffLevel": sp["staffLevel"], "d1MinMagic": magic_req(sp),
               "tomeReq" + rules["requirements"]["tomes"]["stat"]: (
                   round(magic_req(sp) * rules["requirements"]["tomes"]["scale"]) if magic_req(sp) else ""),
               "d1Targeted": sp["targeted"], "d1TownSpell": sp["townSpell"],
               "d1Missiles": ",".join(x["id"] for x in m if x),
               "d1MissileGraphics": ",".join(sprites.get(num(x["graphic"]), "") for x in m if x and num(x["graphic"]) != 255),
               "d1Does": f.get("does", f.get("special", f.get("heal", "")))}
        if r and name in models:
            mdl, k = d2[models[name]["d2"]], strength(name)
            lo = [0] + [d2_damage(mdl, n)[0] * k for n in range(1, nmax + 1)]
            hi = [0] + [d2_damage(mdl, n)[1] * k for n in range(1, nmax + 1)]
            hs = num(mdl.get("HitShift"), 8)
            unit = 256 / 2 ** hs           # the model's own units, so per-frame damage keeps its precision
            raw_lo, raw_hi = [x * unit for x in lo], [x * unit for x in hi]
            row.update(HitShift=hs, EMin=max(1, round(raw_lo[1])), EMax=max(1, round(raw_hi[1])),
                       d2Model=models[name]["d2"], strength=round(k, 2))
            for b, (il, ih) in enumerate(zip(increments(raw_lo), increments(raw_hi)), 1):
                row["EMinLev%d" % b], row["EMaxLev%d" % b] = il, ih
            if hs <= 5:                    # Diablo II gives these per frame; show per second
                lo, hi = [x * 25 for x in lo], [x * 25 for x in hi]
                row["d2DamagePer"] = "frame (x25 a second)"
            if f.get("per"):
                row["d1DamagePer"] = f["per"]
            km = mana_strength(name)
            ms = [0] + [d2_mana(mdl, n) * km for n in range(1, nmax + 1)]
            row.update(mana_cost(max(1, round(ms[1])), (ms[nmax] - ms[1]) / (nmax - 1)))
            lv = {"skill": name, "tree": tree, "reqlevel": r, "model": models[name]["d2"], "strength": round(k, 2)}
            for n in (1, 5, 10, 15, 20):
                lv["dmg %d" % n] = "%d-%d" % (round(lo[n]), round(hi[n]))
            for n in (1, 10, 20):
                lv["mana %d" % n] = round(ms[n])
            levels.append(lv)
        mana1 = d1_mana(sp, 1)
        if mana1 is None and name in rules.get("mana_from", {}):
            mana1 = d1_mana(by_name[rules["mana_from"][name]], 1)
        if r and name not in models and mana1 is not None:
            row.update(mana=max(1, round(mana1 * mana_scale)), lvlmana=0)
        elif mana1 is None:
            row["d1ManaCost"] = "all"
        if tree.startswith("book") and rules["requirements"]["tomes"].get("book_only"):
            row["bookTier"] = row["reqlevel"]     # kept for ordering the book; tomes, not skill points, raise it
            row["reqlevel"] = ""
            row["raisedBy"] = "tomes"
        else:
            row["raisedBy"] = "skill points" if tree and not tree.startswith("item") else ""
        rows.append(row)

    for lv in levels:
        mdl = d2[lv["model"]]
        per = 25 if num(mdl.get("HitShift"), 8) <= 5 else 1
        theirs = ["%d-%d" % tuple(round(x * per) for x in d2_damage(mdl, n)) for n in (1, 5, 10, 15, 20)]
        report.append("%-15s x%-5s %s | Diablo II %-15s req %2s: %s" % (
            lv["skill"], lv["strength"], " ".join("%9s" % lv["dmg %d" % n] for n in (1, 5, 10, 15, 20)),
            lv["model"], mdl.get("reqlevel"), " ".join("%9s" % t for t in theirs)))

    os.makedirs(a.out, exist_ok=True)
    write(os.path.join(a.out, "skills.tsv"), rows)
    write(os.path.join(a.out, "skill_levels.tsv"), levels)
    trees = {}
    for r_ in rows:
        trees.setdefault(r_["tree"].split(" ")[0].rstrip(";") or "(none)", []).append(r_["skill"])
    with open(os.path.join(a.out, "spells_report.txt"), "w", encoding="utf-8") as fh:
        fh.write("Mana for spells without a model: Diablo I's cost x %.2f (Diablo II / Diablo I at level 1 over the twins)\n\n" % mana_scale)
        fh.write("Damage at skill levels 1, 5, 10, 15, 20: Darkening spell (strength against its model) | the Diablo II model\n")
        fh.writelines("  %s\n" % x for x in report)
        fh.write("\nTrees:\n")
        for t, names in sorted(trees.items()):
            fh.write("  %-9s (%2d) %s\n" % (t, len(names), ", ".join(names)))
    print("%d spells -> %s; %d damage spells on Diablo II models" % (len(rows), a.out, len(levels)))
    for x in report:
        print("  " + x)


if __name__ == "__main__":
    main()
