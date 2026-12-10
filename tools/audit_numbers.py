#!/usr/bin/env python3
"""Compare the installed pack's numbers with Diablo's and Hellfire's (docs/AUDIT.md).

    python tools/audit_numbers.py DEVILUTIONX MOD

DEVILUTIONX is a DevilutionX checkout (its assets/txtdata tables are Diablo's and Hellfire's data as tables; where
they differ from Devilution's reconstruction of 1.09/Hellfire 1.01, Devilution's wins: DevilutionX changed the
starting items, and its Diablo is Diablo's where the pack's is Hellfire's). MOD is the installed mod folder
(Mods/iblis-darkening). Prints each difference; nothing is changed.

Checked: the monster types (level, life as single player's half, armour, experience, to-hit and damage in Normal and
Nightmare), their resistances in each difficulty, the unique monsters (level, life, damage, their own to-hit and
armour), the item bases by Diablo's index (level, price, requirements, damage, armour, durability), the affixes'
levels, the experience table and the book spells' mana."""
import csv
import math
import collections
import os
import sys


def tsv(path):
    with open(path, encoding="utf-8") as f:
        return list(csv.DictReader(f, delimiter="\t"))


def num(v):
    try:
        return int(float(v))
    except (TypeError, ValueError):
        return None


def res(flags, what):
    f = flags.split(",")
    return 100 if "IMMUNE_" + what in f else 75 if "RESIST_" + what in f else 0


def main():
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    dx = os.path.join(sys.argv[1], "assets", "txtdata")
    base = os.path.join(sys.argv[2], "patches", "base")
    out = collections.defaultdict(list)

    ms = tsv(os.path.join(base, "monstats.patch.txt"))
    by_id = collections.defaultdict(list)
    for r in ms:
        by_id[r["Id"]].append(r)
    types = tsv(os.path.join(dx, "monsters", "monstdat.tsv"))
    seen = collections.Counter()
    for m in types:
        n = m["name"]
        seen[n] += 1
        key = n if seen[n] == 1 else "%s (%d)" % (n, seen[n])
        key = {"Maelstrom": "Maelstorm"}.get(key, key)   # Diablo's own spelling
        rows = by_id.get(key) or by_id.get("darkening:" + key)
        if not rows:
            out["monsters"].append("%s: no row" % key)
            continue
        r = rows[0]
        lv, mn, mx, ac, ex, th = (num(m[c]) for c in ("level", "hitPointsMinimum", "hitPointsMaximum", "armorClass",
                                                      "exp", "toHit"))
        want = {"Level": lv, "Level(N)": lv + 15, "Level(H)": lv + 30, "AC": ac, "AC(N)": ac + 50, "Exp": ex,
                "Exp(N)": 2 * (ex + 1000), "A1TH": th, "A1TH(N)": (th + 85) & 255, "A1MinD": num(m["minDamage"]),
                "A1MaxD": num(m["maxDamage"]), "minHP": max(1, mn // 2), "maxHP": max(1, mx // 2)}
        if m["_monster_id"] == "MT_DIABLO":
            continue   # Hellfire's Diablo (level 45, 3333 life) is the pack's; DevilutionX's table has Diablo's
        for c, v in want.items():
            g = num(r.get(c))
            if g is not None and g != v and not (c.endswith("HP") and abs(g - v) <= 1):
                out["monsters"].append("%s %s: Diablo %s, pack %s" % (key, c, v, g))
        for what, col in (("MAGIC", "ResMa"), ("FIRE", "ResFi"), ("LIGHTNING", "ResLi")):
            for suf, flags in (("", m["resistance"]), ("(N)", m["resistance"]), ("(H)", m["resistanceHell"])):
                if res(flags, what) != (num(r.get(col + suf)) or 0):
                    out["resistances"].append("%s %s%s: Diablo %d, pack %s" % (key, col, suf, res(flags, what),
                                                                               r.get(col + suf)))
    tmap = {m["_monster_id"]: m for m in types}
    for u in tsv(os.path.join(dx, "monsters", "unique_monstdat.tsv")):
        n = u["name"]
        rows = by_id.get(n + " (2)") or by_id.get(n) or by_id.get(n.replace(" ", ""))
        if not rows:
            out["unique monsters"].append("%s: no row" % n)
            continue
        r = rows[-1]
        want = {"A1MinD": num(u["minDamage"]), "A1MaxD": num(u["maxDamage"]), "minHP": max(1, num(u["maxHp"]) // 2)}
        if num(u["customToHit"]):
            want["A1TH"] = num(u["customToHit"])   # PlaceUniqueMonst: mUnqAttr & 4, every difficulty
        if num(u["customArmorClass"]):
            want["AC"] = num(u["customArmorClass"])   # mUnqAttr & 8
        b = tmap.get(u["type"])
        if b and not num(u["level"]):
            want["Level"] = num(b["level"]) + 5
        elif num(u["level"]):
            want["Level"] = 2 * num(u["level"])
        for c, v in want.items():
            g = num(r.get(c))
            if g is not None and g != v and not (c.endswith("HP") and abs(g - v) <= 1):
                out["unique monsters"].append("%s %s: Diablo %s, pack %s" % (n, c, v, g))
        for what, col in (("MAGIC", "ResMa"), ("FIRE", "ResFi"), ("LIGHTNING", "ResLi")):
            for suf in ("", "(N)", "(H)"):
                if res(u["resistance"], what) != (num(r.get(col + suf)) or 0):
                    out["resistances"].append("%s %s%s: Diablo %d, pack %s" % (n, col, suf, res(u["resistance"], what),
                                                                               r.get(col + suf)))

    pack = {}
    for t in ("weapons", "armor", "misc"):
        for r in tsv(os.path.join(base, t + ".patch.txt")):
            if r["code"].startswith("d"):
                pack[r["code"]] = (t, r)
    for i, d in enumerate(tsv(os.path.join(dx, "items", "itemdat.tsv"))):
        if d["id"] in ("IDI_GOLD", "IDI_WARRIOR", "IDI_WARRSHLD", "IDI_SORCEROR", "IDI_ARENAPOT") or not d["name"] or d["name"] in ("Short Staff of Charged Bolt", "Short Staff of Mana"):
            continue   # DevilutionX changed the starting items (Devilution has the pack's); the arena potion is its own
        code = "d%02x" % i
        if code not in pack:
            out["items"].append("%s (%s): no row %s" % (d["name"], d["id"], code))
            continue
        t, r = pack[code]
        want = {"level": num(d["minMonsterLevel"]), "cost": num(d["value"]), "reqstr": num(d["minStrength"])}
        if t == "weapons":
            two = r.get("mindam") in ("", None)
            want.update({("2handmindam" if two else "mindam"): num(d["minDamage"]),
                         ("2handmaxdam" if two else "maxdam"): num(d["maxDamage"]),
                         "reqdex": num(d["minDexterity"]), "durability": num(d["durability"])})
        if t == "armor":
            want.update({"minac": num(d["minArmor"]), "maxac": num(d["maxArmor"]), "durability": num(d["durability"])})
        for c, v in want.items():
            g = num(r.get(c)) or 0
            if v is not None and g != v and not (c == "level" and v == 0 and g == 1):
                out["items"].append("%s [%s]: %s Diablo %s, pack %s" % (d["name"], code, c, v, r.get(c)))

    for kind, f in (("prefix", "item_prefixes.tsv"), ("suffix", "item_suffixes.tsv")):
        rows = collections.defaultdict(list)
        for r in tsv(os.path.join(base, "magic%s.patch.txt" % kind)):
            rows[r["Name"].replace("darkening:", "").split("#")[0]].append(num(r["level"]))
        for d in tsv(os.path.join(dx, "items", f)):
            if d["name"] not in rows:
                out["affixes"].append("%s %s: no row" % (kind, d["name"]))
            elif num(d["minLevel"]) not in rows[d["name"]]:
                out["affixes"].append("%s %s: Diablo level %s, pack %s" % (kind, d["name"], d["minLevel"], rows[d["name"]]))

    exp = [num(r["Experience"]) for r in tsv(os.path.join(dx, "Experience.tsv"))]
    with open(os.path.join(sys.argv[2], "data", "darkening", "excel", "experience.darkening.txt"), encoding="utf-8") as f:
        for row in list(csv.reader(f, delimiter="\t"))[1:]:
            lv, need = num(row[0]), num(row[1]) if len(row) > 1 else None
            if lv and 2 <= lv <= 50 and need != exp[lv - 2]:
                out["experience"].append("level %d: Diablo %d, pack %s" % (lv, exp[lv - 2], need))

    spells = {d["name"]: d for d in tsv(os.path.join(dx, "spells", "spelldat.tsv"))}
    for r in tsv(os.path.join(base, "skills.patch.txt")):
        n = r["skill"][len("darkening:"):] if r["skill"].startswith("darkening:") else None
        if n in spells and num(spells[n]["manaCost"]) and num(spells[n]["manaCost"]) != 255:
            # each spell level's cost at character level 1, as Iblis-Engine 0312 works it out (ManaWhole,
            # ManaCharLevel, minmana) and as Diablo's GetManaAmount does (Fire Bolt's fall halved, Healing's 2 a
            # character level); the classes' share is the manifest's and the same on both sides
            shift = 2 ** ((num(r["manashift"]) or 8) - 8)
            d = spells[n]
            heal = n in ("Healing", "Heal Other")
            pack, diablo = [], []
            for sl in range(20):
                c = ((num(r["mana"]) or 0) + (num(r["lvlmana"]) or 0) * sl) * shift
                if num(r.get("ManaWhole")):
                    c = math.floor(c)
                c += (num(r.get("ManaCharLevel")) or 0) * 1   # character level 1
                pack.append(max(c, num(r["minmana"]) or 0))
                adj = sl * num(d["manaMultiplier"])
                if n == "Firebolt":
                    adj >>= 1
                diablo.append(max(num(d["manaCost"]) + (2 if heal else 0) - adj, num(d["minMana"])))
            if pack != diablo:
                out["spell mana"].append("%s: Diablo %s; pack %s (spell levels 1 to 6)" % (
                    n, ", ".join("%g" % v for v in diablo[:6]), ", ".join("%g" % v for v in pack[:6])))

    for k in ("monsters", "resistances", "unique monsters", "items", "affixes", "experience", "spell mana"):
        print("%s: %d difference%s" % (k, len(out[k]), "" if len(out[k]) == 1 else "s"))
        for line in out[k]:
            print("  " + line)


if __name__ == "__main__":
    main()
