"""Layer 2: turn Diablo I's item tables into Diablo II item rows, balanced against Diablo II.

Reads the tables tools/exetables.py extracted (out/tables/<game>/), Diablo II's item tables
from the user's archives (1.14d's patch_d2.mpq, or another game's tables with --d2), and the
rules in rules/items.json (base levels come from rules/monsters.json). Writes, under
out/d2/tables/ (or --out):

  weapons.tsv, armor.tsv, misc.tsv   bases in Diablo II's columns, three tiers each, plus d1* columns
  magicprefix.tsv, magicsuffix.tsv   Diablo I's prefixes and suffixes at Diablo II levels
  uniqueitems.tsv                    Diablo I's unique items at Diablo II levels
  treasureclass.tsv                  'Darkening weap/armo/misc N' item lists per level band
  items_report.txt                   the fits, what was trimmed, and the powers Diablo II can't express

and, with --objcurs, one inventory picture per item under out/d2/darkening/inv/.
Nothing here is committed; only this script and the rules are.

  python tools/translate_items.py --game hellfire --d2 "../../Diablo II/patch_d2.mpq" \\
      --objcurs out/d2/data/inv
"""
import argparse
import bisect
import collections
import json
import os
import statistics
import sys

sys.path.insert(0, os.path.dirname(__file__))
from translate_monsters import d2_text, map_level, num, tsv, write  # noqa: E402

HERE = os.path.dirname(__file__)
TIERS = ("normal", "exceptional", "elite")



POWER_GROUPS = {}


def power_group(power):
    """Diablo II keeps two affixes of one group off the same item; Diablo I's equivalent is the power an affix
    gives. Each power gets its own group number, from 1000 so none meets one of Diablo II's."""
    return POWER_GROUPS.setdefault(power, 1000 + len(POWER_GROUPS))

def norm(s):
    return " ".join(s.lower().split())


def linfit(pts):
    """Least squares y = a x + b."""
    n = len(pts)
    mx = sum(p[0] for p in pts) / n
    my = sum(p[1] for p in pts) / n
    sxx = sum((p[0] - mx) ** 2 for p in pts) or 1
    a = sum((p[0] - mx) * (p[1] - my) for p in pts) / sxx
    return a, my - a * mx


# ---------------------------------------------------------------- Diablo II's own scale

class Curve:
    """Diablo II's level and level requirement for a property value: the lowest level at which one
    of its magic affixes gives at least that much (so +81-100 life is 'of the Whale''s level)."""

    def __init__(self, pts):
        pts.sort()
        self.v, self.lvl, self.rq, self.freq = [], [], [], []
        values = sorted({p[0] for p in pts})
        for v in values:
            ok = [p for p in pts if p[0] >= v]
            best = min(ok, key=lambda p: (p[1], p[2]))
            self.v.append(v)
            self.lvl.append(best[1])
            self.rq.append(best[2])
            self.freq.append(best[3])

    def _at(self, ys, v):
        xs = self.v
        if v <= xs[0]:
            return max(1.0, ys[0] * v / xs[0])
        if v >= xs[-1]:
            if len(xs) == 1:
                return ys[-1] * v / xs[-1]
            slope = (ys[-1] - ys[0]) / (xs[-1] - xs[0])
            return ys[-1] + max(slope, 0) * (v - xs[-1])
        i = bisect.bisect_left(xs, v)
        t = (v - xs[i - 1]) / (xs[i] - xs[i - 1])
        return ys[i - 1] + t * (ys[i] - ys[i - 1])

    def level(self, v):
        return self._at(self.lvl, v)

    def req(self, v):
        return self._at(self.rq, v)

    def value_at_level(self, lvl):
        """Largest value Diablo II allows at this level (inverse of level())."""
        lo, hi = 0.0, self.v[-1] * 4
        for _ in range(40):
            mid = (lo + hi) / 2
            if self.level(mid) <= lvl:
                lo = mid
            else:
                hi = mid
        return lo

    def frequency(self, v):
        i = min(range(len(self.v)), key=lambda k: abs(self.v[k] - v))
        return self.freq[i]


def build_curves(affixes, aliases, skip_types, param_codes=()):
    """Only affixes that can roll on weapons, armour, rings or amulets for any class (not charm-,
    jewel- or class-only ones, whose numbers follow other rules)."""
    pts = collections.defaultdict(list)
    for a in affixes:
        if a.get("spawnable") != "1" or num(a.get("level")) <= 0 or a.get("classspecific"):
            continue
        itypes = {a.get("itype%d" % n, "") for n in range(1, 8)} - {""}
        if not itypes or itypes <= set(skip_types):
            continue
        for n in (1, 2, 3):
            code = a.get("mod%dcode" % n, "")
            if not code or (a.get("mod%dparam" % n) and code not in param_codes):
                continue
            v = num(a.get("mod%dmax" % n))
            if v > 0:
                pts[aliases.get(code, code)].append(
                    (v, num(a["level"]), num(a.get("levelreq")), num(a.get("frequency"), 1)))
    return {code: Curve(p) for code, p in pts.items()}


ALIAS_SCALE = {}


def eq_level(curves, aliases, code, value):
    c = curves.get(aliases.get(code, code))
    return c.level(value * ALIAS_SCALE.get(code, 1)) if c and value > 0 else None


# ---------------------------------------------------------------- bases

STATS = ("damage", "armor", "str", "dex", "dur", "cost")


def d1_base_stats(it):
    return {"damage": (num(it["minDamage"]) + num(it["maxDamage"])) / 2,
            "armor": (num(it["minArmor"]) + num(it["maxArmor"])) / 2,
            "str": num(it["minStrength"]), "dex": num(it["minDexterity"]),
            "dur": num(it["durability"]), "cost": num(it["value"])}


def d2_base_stats(d):
    lo = num(d.get("mindam")) or num(d.get("2handmindam"))
    hi = num(d.get("maxdam")) or num(d.get("2handmaxdam"))
    return {"damage": (lo + hi) / 2, "armor": (num(d.get("minac")) + num(d.get("maxac"))) / 2,
            "str": num(d.get("reqstr")), "dex": num(d.get("reqdex")),
            "dur": num(d.get("durability")), "cost": num(d.get("cost"))}


class D2Bases:
    def __init__(self, rows, aliases):
        self.by_code = {r["code"]: r for r in rows if r.get("code")}
        self.by_name = {}
        for r in rows:
            if r.get("name") and r.get("code"):
                self.by_name.setdefault(norm(r["name"]), r)
        self.aliases = aliases
        # tier families: normal code -> (normal, exceptional, elite)
        self.family = {}
        for r in rows:
            n, u, x = (r.get(k, "").strip() for k in ("normcode", "ubercode", "ultracode"))
            if r.get("code") == n and u in self.by_code and x in self.by_code:
                self.family[n] = (r, self.by_code[u], self.by_code[x])
        self.ratio = {}
        self.level_fit = {}
        for t, i in (("exceptional", 1), ("elite", 2)):
            rs = collections.defaultdict(list)
            lv, rq = [], []
            for fam in self.family.values():
                a, b = d2_base_stats(fam[0]), d2_base_stats(fam[i])
                for k in STATS:
                    if a[k] > 0 and b[k] > 0:
                        rs[k].append(b[k] / a[k])
                lv.append((num(fam[0]["level"]), num(fam[i]["level"])))
                rq.append((num(fam[0]["level"]), num(fam[i]["levelreq"])))
            self.ratio[t] = {k: statistics.median(v) for k, v in rs.items()}
            self.level_fit[t] = (linfit(lv), linfit(rq))

    def namesake(self, name):
        k = norm(name)
        return self.by_name.get(self.aliases.get(k, k))

    def tier_of(self, namesake, tier):
        """(ratios, level, levelreq) for a base's tier, from its namesake's family when it has one."""
        if namesake is not None:
            fam = self.family.get(namesake.get("normcode", "").strip())
            if fam:
                i = TIERS.index(tier)
                a, b = d2_base_stats(fam[0]), d2_base_stats(fam[i])
                ratios = {k: (b[k] / a[k] if a[k] > 0 and b[k] > 0 else self.ratio[tier].get(k, 1))
                          for k in STATS}
                return ratios, num(fam[i]["level"]), num(fam[i]["levelreq"])
        return self.ratio[tier], None, None


def fit_factors(items, bases, fixed):
    ratios = collections.defaultdict(list)
    for it in items:
        d = bases.namesake(it["name"])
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
    return max(lo, round(v * f)) if v else 0


def base_rows(items, rules, mrules, factors, bases, cursor_frame, drop_anims):
    br, tr, nm = rules["bases"], rules["tiers"], rules["naming"]
    out = {"weapons": [], "armor": [], "misc": []}
    codes = {}          # (d1 index, tier) -> code
    rows_by_code = {}
    for i, it in enumerate(items):
        ns = bases.namesake(it["name"]) if it["class"] in ("Weapon", "Armor") else None
        mark = ns and "bases" in nm.get("apply_to", ["bases", "uniques"])
        name = nm["format"].format(marker=nm["marker"], name=it["name"]) if mark else it["name"]
        frame = cursor_frame(it["cursorGraphic"])
        anim = drop_anims.get(frame - 12) if frame is not None else None
        common = {"version": 100, "d1Index": i, "d1Name": it["name"], "d1Class": it["class"],
                  "d1DropRate": it["dropRate"], "d1Graphic": it["cursorGraphic"],
                  "d1UniqueBase": it.get("uniqueBaseItem", ""), "d2Match": ns["code"] if ns else "",
                  "d1Tooltip": 1, "d1Label": 1, "invfile": inv_name(rules, frame) if frame is not None else "",
                  "flippyfile": flip_name(rules, anim) if anim else "", "d1DropAnim": anim or ""}
        lvl0 = map_level(mrules, max(1, num(it["minMonsterLevel"])), "normal")
        if it["class"] not in ("Weapon", "Armor"):
            code = "%s%02x" % (tr["code_prefixes"]["normal"], i)
            codes[(i, "normal")] = code
            t = it["itemType"]
            if it["class"] == "Quest":
                typ = br["quest_type"]
            elif it["class"] == "Gold":
                typ = "gold"
            else:
                typ = br["misc_types"].get(it["miscId"]) or br["types"].get(t) or br["misc_default"]
            row = dict(name=name, code=code, namestr=code, type=typ,
                       spawnable=1 if num(it["dropRate"]) else 0, level=lvl0, levelreq=0,
                       cost=scaled(num(it["value"]), factors["cost"], 1), useable=1 if it["usable"] == "true" else 0,
                       d1MiscId=it["miscId"], d1Spell=it["spell"], d1ReqMag=it["minMagic"], **common)
            out["misc"].append(row)
            rows_by_code[code] = row
            continue
        d1 = d1_base_stats(it)
        tcodes = {t: "%s%02x" % (tr["code_prefixes"][t], i) for t in TIERS}
        for tier in TIERS:
            if tier == "normal":
                ratios, level, levelreq = {k: 1 for k in STATS}, lvl0, 0
            else:
                ratios, level, levelreq = bases.tier_of(ns, tier)
                (la, lb), (ra, rb) = bases.level_fit[tier]
                if level is None:
                    level = round(la * lvl0 + lb)
                    levelreq = max(0, round(ra * lvl0 + rb))
            code = tcodes[tier]
            codes[(i, tier)] = code
            row = dict(name=name, code=code, namestr=code, spawnable=1 if num(it["dropRate"]) else 0,
                       level=level, levelreq=levelreq, normcode=tcodes["normal"], ubercode=tcodes["exceptional"],
                       ultracode=tcodes["elite"], d1Tier=tr["line"][tier],
                       cost=scaled(d1["cost"], factors["cost"] * ratios["cost"], 1),
                       reqstr=scaled(d1["str"], factors["str"] * ratios["str"]),
                       durability=scaled(d1["dur"], factors["dur"] * ratios["dur"], 1), **common)
            t = it["itemType"]
            if it["class"] == "Weapon":
                typ = br["types"].get(t, "weap")
                if t == "Mace" and it["name"] in br["club_names"]:
                    typ = "club"
                f = factors["damage"] * ratios["damage"]
                lo, hi = scaled(num(it["minDamage"]), f, 1), scaled(num(it["maxDamage"]), f, 1)
                two = it["equipType"] == "Two-handed"
                row.update(type=typ, reqdex=scaled(d1["dex"], factors["dex"] * ratios["dex"]),
                           d1ReqMag=it["minMagic"], d1Spell=it["spell"])
                row["2handed"] = 1 if two else 0
                if two:
                    # a two-handed weapon's damage is its two-hand damage in Diablo II, bows' too (Diablo II's own bows
                    # leave mindam and maxdam empty); a bow shoots Diablo II's arrow missile, row 0 (2026-12-11)
                    row.update({"2handmindam": lo, "2handmaxdam": hi})
                    if t == "Bow":
                        row["missiletype"] = 0
                else:
                    row.update(mindam=lo, maxdam=hi)
                out["weapons"].append(row)
            else:
                typ = br["types"].get(t, "tors")
                f = factors["armor"] * ratios["armor"]
                row.update(type=typ, minac=scaled(num(it["minArmor"]), f, 1), maxac=scaled(num(it["maxArmor"]), f, 1))
                if typ == "shie":
                    row["block"] = num(ns.get("block")) if ns and ns.get("block") else br["shield_block"]["default"]
                out["armor"].append(row)
            rows_by_code[code] = row
    return out, codes, rows_by_code


def inv_name(rules, frame):
    return "%s\\invd1_%03d" % (rules["presentation"]["inv_dir"], frame)


def flip_name(rules, anim):
    return "%s\\%s" % (rules["presentation"]["flip_dir"], anim.lower())


def load_drop_anims(src):
    """Diablo I cursor picture number -> drop animation name, as tools/exetables.py read it from the program."""
    p = os.path.join(src, "item_drop_anims.tsv")
    if not os.path.exists(p):
        return {}
    return {num(r["cursor"]): r["animation"] for r in tsv(p) if r.get("animation")}


# ---------------------------------------------------------------- powers

class Powers:
    def __init__(self, prules, factors, game, spells, fitted=None):
        self.fitted = fitted or {}
        self.map = prules["map"]
        self.tohit = {int(k): v for k, v in prules["tohit_damp"].items() if k.isdigit()}
        self.f = factors
        self.game = game
        self.spells = spells
        self.unmapped = collections.defaultdict(list)

    def scale(self, e):
        s = e.get("scale", 1)
        return self.fitted.get(e.get("code", "att%"), 1) if s == "fit" else s

    def entries(self, power):
        e = self.map.get(power)
        if isinstance(e, dict):
            e = e.get(self.game)
        return e

    def convert(self, power, v1, v2, where, base=None, tier_ratio=None):
        """-> list of (code, param, min, max)."""
        out = []
        entries = self.entries(power)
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
                code = e.get("code", "att%")
                k = self.scale(e)
                lo, hi = max(1, round(lo * k)), max(1, round(hi * k))
                out.append((code, "", lo, hi) if sign > 0 else (code, "", -hi, -lo))
                continue
            if kind == "spell_charges":
                name = self.spells.get(v1, str(v1))      # by Diablo I's spell number
                out.append(("charged", "darkening:" + name, max(1, v2), 1))
                continue
            if kind in ("set_damage", "set_ac", "set_dur"):
                if not base:
                    self.unmapped[power].append(where)
                    out.append(("d1_" + power, "", v1, v2))
                    continue
                tr = tier_ratio or {}
                if kind == "set_damage":
                    f = self.f["damage"] * tr.get("damage", 1)
                    blo = num(base.get("mindam") or base.get("2handmindam"))
                    bhi = num(base.get("maxdam") or base.get("2handmaxdam"))
                    lo, hi = round(v1 * f) - blo, round(v2 * f) - bhi
                    out += [("dmg-min", "", lo, lo), ("dmg-max", "", hi, hi)]
                elif kind == "set_ac":
                    d = round(v1 * self.f["armor"] * tr.get("armor", 1)) - (num(base.get("minac")) + num(base.get("maxac"))) // 2
                    out.append(("ac", "", d, d))
                else:
                    d = round(v1 * self.f["dur"] * tr.get("dur", 1)) - num(base.get("durability"))
                    out.append(("dur", "", d, d))
                continue
            if "fixed" in e:
                lo = hi = e["fixed"]
            elif "fixed_range" in e:
                lo, hi = e["fixed_range"]
            elif "table" in e:
                lo, hi = e["table"].get(str(v1), 0), e["table"].get(str(v2), 0)
            else:
                s, add = self.scale(e), e.get("add", 0)
                lo, hi = round(v1 * s + add), round(v2 * s + add)
            if sign < 0:
                lo, hi = -max(abs(lo), abs(hi)), -min(abs(lo), abs(hi))
            if e["code"] == "hit-skill":
                out.append((e["code"], e.get("param", ""), lo, hi))
            else:
                out.append((e["code"], e.get("param", ""), min(lo, hi), max(lo, hi)))
        return out


def fit_namesake_scales(prules, game, d1_affixes, d2_affixes, tohit):
    """For power entries with scale 'fit': the median of Diablo II value / Diablo I value over affixes
    both games share by name (Diablo II kept Diablo I's names: Bronze, Strange, King's...)."""
    d2 = {norm(a["Name"]): a for a in d2_affixes if a.get("Name")}
    ratios = collections.defaultdict(list)
    for a in d1_affixes:
        b = d2.get(norm(a["name"]))
        e = prules["map"].get(a["power"])
        if isinstance(e, dict):
            e = e.get(game)
        if not b or not e:
            continue
        for ent in e:
            if ent.get("scale") != "fit":
                continue
            code = ent.get("code", "att%")
            hi = num(a["power.value2"])
            if ent.get("kind") == "tohit_damp":
                hi = tohit.get(num(a["power.value1"]), (0, 0))[1]
            d2max = [num(b.get("mod%dmax" % n)) for n in (1, 2, 3) if b.get("mod%dcode" % n) == code]
            if hi > 0 and d2max and d2max[0] > 0:
                ratios[code].append(d2max[0] / hi)
    return {c: statistics.median(v) for c, v in ratios.items()}, {c: len(v) for c, v in ratios.items()}


# ---------------------------------------------------------------- affixes

def affix_rows(affixes, rules, mrules, powers, curves, kind, report, d2_by_name, req_ratio):
    ar, bal = rules["affixes"], rules["balance"]
    al = bal["aliases"]
    rows = []
    for a in affixes:
        where = "%s %s" % (kind, a["name"])
        mods = powers.convert(a["power"], num(a["power.value1"]), num(a["power.value2"]), where)
        twins = d2_by_name.get(norm(a["name"])) or d2_by_name.get("of " + norm(a["name"])) or []
        # a property Diablo I expresses differently (to-hit as attack rating) takes the
        # same-named Diablo II affix's numbers
        for k, (c, p, lo, hi) in enumerate(mods):
            if c in bal["namesake_values"] and lo > 0:
                found = [(num(t["mod%dmax" % n]), num(t["mod%dmin" % n])) for t in twins for n in (1, 2, 3)
                         if t.get("mod%dcode" % n) == c]
                if found:
                    mx, mn = max(found)
                    mods[k] = (c, p, mn, mx)
        cursed = a["useful"] != "true" or any(m[3] < 0 for m in mods)
        d1_level = map_level(mrules, max(1, num(a["minLevel"])), "normal")
        level, levelreq, freq = d1_level, 0, ar["frequency"]
        if not cursed:
            scored = [(eq_level(curves, al, c, hi), c, hi) for c, p, lo, hi in mods
                      if not p or c in bal["param_curves"]]
            scored = [s for s in scored if s[0] is not None]
            if scored:
                lv, code, hi = max(scored)
                if lv > bal["max_level"]:
                    cap = curves[al.get(code, code)].value_at_level(bal["max_level"]) / ALIAS_SCALE.get(code, 1)
                    k = cap / hi
                    mods = [(c, p, max(1, round(lo * k)), max(1, round(m * k))) if c == code else (c, p, lo, m)
                            for c, p, lo, m in mods]
                    report["trimmed"].append("%s: %s %d -> %d (Diablo II has no level for more)" % (where, code, hi, round(hi * k)))
                    lv, hi = bal["max_level"], max(1, round(hi * k))
                c = curves[al.get(code, code)]
                hs = hi * ALIAS_SCALE.get(code, 1)
                level, levelreq, freq = round(lv), round(c.req(hs)), c.frequency(hs)
        if not cursed and levelreq == 0:
            levelreq = round(level * req_ratio)   # no Diablo II curve: Diablo II's usual requirement for the level
        row = {"Name": a["name"], "version": 100, "spawnable": 1, "rare": 0, "level": max(1, level),
               "maxlevel": "", "levelreq": max(0, levelreq), "frequency": freq,
               "group": power_group(a["power"]), "d1Power": a["power"]}
        if a["useful"] != "true" and not ar["cursed_spawnable"]:
            row["spawnable"] = 0
        for n, (code, par, lo, hi) in enumerate(mods[:3], 1):
            row.update({"mod%dcode" % n: code, "mod%dparam" % n: par, "mod%dmin" % n: lo, "mod%dmax" % n: hi})
        itypes, etypes = [], []
        for t in a["itemTypes"].split(","):
            itypes += [x for x in ar["itypes"].get(t, []) if x not in itypes]
            etypes += [x for x in ar["etypes"].get(t, []) if x not in etypes]
        for n, t in enumerate(itypes[:7], 1):
            row["itype%d" % n] = t
        for n, t in enumerate([e for e in etypes if e not in itypes][:5], 1):
            row["etype%d" % n] = t
        row.update(d1Power=a["power"], d1Min=a["power.value1"], d1Max=a["power.value2"], d1Level=a["minLevel"],
                   d1MappedLevel=d1_level, d1ItemTypes=a["itemTypes"], d1Cursed=1 if cursed else 0)
        rows.append(row)
    return rows


# ---------------------------------------------------------------- uniques

class UniqueFit:
    """Diablo I uniques take the spread of Diablo II's: within each group (weapons, armour,
    jewellery), Diablo I's uniques are ranked by power (their Diablo I price, which Diablo I sets
    from the item's powers) and given the level requirement Diablo II's uniques of that group have
    at the same rank. So the weakest Diablo I unique needs what Diablo II's weakest needs, the
    strongest what Diablo II's strongest needs."""

    def __init__(self, d2_uniques, group_of_code, jewellery):
        self.reqs = collections.defaultdict(list)
        lv, self.rarity = [], []
        for u in d2_uniques:
            if u.get("enabled") != "1" or not u.get("code"):
                continue
            g = group_of_code(u["code"].strip())
            if g is None:
                continue
            self.reqs[g].append(num(u["lvl req"]))
            lv.append((num(u["lvl req"]), num(u["lvl"])))
            self.rarity.append((num(u["lvl"]), num(u.get("rarity"), 1)))
        for g in self.reqs:
            self.reqs[g].sort()
        self.lvl = linfit(lv)
        self.n = {g: len(v) for g, v in self.reqs.items()}

    def req_at(self, group, rank):
        """rank in [0, 1] -> Diablo II's level requirement at that rank in the group."""
        v = self.reqs.get(group) or [1]
        x = rank * (len(v) - 1)
        i = int(x)
        j = min(i + 1, len(v) - 1)
        return round(v[i] + (x - i) * (v[j] - v[i]))

    def rarity_at(self, lvl):
        near = [r for l, r in self.rarity if abs(l - lvl) <= 6] or [r for _, r in self.rarity]
        return max(1, round(statistics.median(near)))


def unique_group(item):
    if item is None:
        return "jewellery"
    if item["class"] == "Weapon":
        return "weapons"
    if item["class"] == "Armor":
        return "armour"
    return "jewellery"


def inventory_sizes(src):
    """Diablo I's inventory size of each picture (InvItemWidth / InvItemHeight, pixels, by cursor number), in
    28-pixel squares, as Diablo II's invwidth and invheight."""
    arr = os.path.join(src, "arrays")
    try:
        w = {num(r["i0"]): num(r["value"]) for r in tsv(os.path.join(arr, "InvItemWidth.tsv"))}
        h = {num(r["i0"]): num(r["value"]) for r in tsv(os.path.join(arr, "InvItemHeight.tsv"))}
    except FileNotFoundError:
        return {}
    return {k: (max(1, w[k] // 28), max(1, h.get(k, 28) // 28)) for k in w if w[k]}


def cut_uniques(path):
    """rules/darkening/cut_items.json (and the cut quests' uniques) -> rows shaped like Diablo I's unique table."""
    if not os.path.exists(path):
        return []
    out = []
    data = json.load(open(path, encoding="utf-8"))
    quests = os.path.join(os.path.dirname(path), "cut_quests.json")  # the cut quests' uniques come the same way
    more = json.load(open(quests, encoding="utf-8")).get("uniques", []) if os.path.exists(quests) else []
    for it in data["items"] + more:
        pw = it["powers"] + ([["INVCURS", it["picture"], 0]] if it.get("picture") is not None else [])
        u = {"name": it["name"], "uniqueBaseItem": it["base"], "minLevel": str(it["level"]),
             "value": str(it["value"]), "powerCount": str(len(pw)),
             "d1Restored": it.get("hellfire") or ("cut quest " + it["quest"] if it.get("quest") else "")}
        if it.get("noSell"):
            u["d1NoSell"] = "darkening:refuse_sale"   # shops will not buy it (the engine's function)
        for k, (p, v1, v2) in enumerate(pw):
            u.update({"power%d" % k: p, "power%d.value1" % k: str(v1), "power%d.value2" % k: str(v2)})
        out.append(u)
    return out


def unique_rows(uniques, items, codes, rows_by_code, bases, rules, powers, ufit, d2_unique_names, report,
                drop_anims, restored=()):
    bal, nm = rules["balance"], rules["naming"]
    al = bal["aliases"]
    by_ubase = {}
    for i, it in enumerate(items):
        ub = it.get("uniqueBaseItem", "")
        if ub and ub != "NONE":
            by_ubase.setdefault(ub, i)
    ranks = {}
    groups = collections.defaultdict(list)
    for u in uniques:
        i = by_ubase.get(u["uniqueBaseItem"])
        groups[unique_group(items[i] if i is not None else None)].append(u)
    for g, us in groups.items():
        us = sorted(us, key=lambda u: (num(u["value"]), num(u["minLevel"])))
        for k, u in enumerate(us):
            ranks[u["name"]] = k / max(1, len(us) - 1)
    # restored items take the rank their price earns among Diablo I's own, without moving Diablo I's
    for u in restored:
        i = by_ubase.get(u["uniqueBaseItem"])
        vals = sorted(num(x["value"]) for x in groups[unique_group(items[i] if i is not None else None)])
        below = sum(1 for v in vals if v < num(u["value"]))
        ranks[u["name"]] = min(1.0, max(0.0, (below - 0.5) / max(1, len(vals) - 1)))
    rows = []
    for u in list(uniques) + list(restored):
        i = by_ubase.get(u["uniqueBaseItem"])
        where = "unique " + u["name"]
        powers_list = [(u.get("power%d" % p, ""), num(u["power%d.value1" % p]), num(u["power%d.value2" % p]))
                       for p in range(num(u.get("powerCount"), 6)) if u.get("power%d" % p)]
        group = unique_group(items[i] if i is not None else None)
        req = ufit.req_at(group, ranks[u["name"]])
        tier = "normal"
        if i is not None and (i, "elite") in codes:
            for t in TIERS:
                if num(rows_by_code[codes[(i, t)]]["levelreq"]) <= req:
                    tier = t
        code = codes.get((i, tier)) if i is not None else ""
        base = rows_by_code.get(code)
        if base is not None:
            req = max(req, num(base["levelreq"]))
        tier_ratio = None
        if base is not None and tier != "normal":
            ns = bases.namesake(items[i]["name"])
            tier_ratio = bases.tier_of(ns, tier)[0]
        mods = []
        for pw, v1, v2 in powers_list:
            mods += powers.convert(pw, v1, v2, where, base, tier_ratio)
        if i is None:
            powers.unmapped["unique base " + u["uniqueBaseItem"]].append(where)
        la, lb = ufit.lvl
        lvl = max(req, round(la * req + lb))
        name = u["name"]
        if norm(name) in d2_unique_names and "uniques" in nm.get("apply_to", ["bases", "uniques"]):
            name = nm["format"].format(marker=nm["marker"], name=name)
        row = {"index": name, "version": 100, "enabled": 1, "rarity": ufit.rarity_at(lvl), "lvl": lvl,
               "lvl req": req, "code": code or "", "*type": base["name"] if base else "",
               "cost mult": 5, "cost add": scaled(num(u["value"]), powers.f["cost"])}
        for n, (c, par, lo, hi) in enumerate(mods, 1):
            row.update({"prop%d" % n: c, "par%d" % n: par, "min%d" % n: lo, "max%d" % n: hi})
        inv = [v1 for pw, v1, _ in powers_list if pw == "INVCURS"]
        if u.get("d1Restored"):
            row["d1Restored"] = u["d1Restored"]
        if u.get("d1NoSell"):
            row["d1NoSell"] = u["d1NoSell"]
        row.update(d1Name=u["name"], d1UniqueBase=u["uniqueBaseItem"], d1Level=u["minLevel"], d1Value=u["value"],
                   d1Tier=rules["tiers"]["line"][tier], d1PowerRank=round(ranks[u["name"]], 3), d1Tooltip=1)
        if inv:
            row["uniqueinvfile"] = inv_name(rules, inv[0] + 12)
            row["d1InvFrame"] = inv[0] + 12
            if drop_anims.get(inv[0]):
                row["flippyfile"] = flip_name(rules, drop_anims[inv[0]])
        report["uniques"].append("%-26s rank %.2f in %-9s -> req %2d, item level %2d, %s base" % (
            u["name"], ranks[u["name"]], group, req, lvl, tier))
        rows.append(row)
    return rows


def automagic_rows(rules, weapons):
    """Diablo I's sword / mace rule as Diablo II automatic modifiers; each weapon row points at its group."""
    wc = rules["weapon_classes"]["groups"]
    rows, seen = [], set()
    for w in weapons:
        g = wc.get(w["type"])
        if not g:
            continue
        w["auto prefix"] = g["group"]
        if g["group"] in seen:
            continue
        seen.add(g["group"])
        row = {"Name": g["name"], "version": 100, "spawnable": 1, "rare": 0, "level": 1, "levelreq": 0,
               "frequency": 1, "group": g["group"]}
        for n, m in enumerate(g["mods"], 1):
            row.update({"mod%dcode" % n: m["code"], "mod%dparam" % n: "", "mod%dmin" % n: m["min"],
                        "mod%dmax" % n: m["max"]})
        row["itype1"] = "weap"
        rows.append(row)
    return rows


def namesake_audit(uniques, d2_uniques, rules):
    """Each unique that shares a Diablo II unique's name, against it: what is shared, what differs."""
    d2 = {norm(u["index"]): u for u in d2_uniques if u.get("index")}
    lines = []
    for u in uniques:
        twin = d2.get(norm(u["d1Name"]))
        if not twin:
            continue
        mine = {u["prop%d" % n] for n in range(1, 30) if u.get("prop%d" % n)}
        theirs = {twin["prop%d" % n] for n in range(1, 13) if twin.get("prop%d" % n)}
        shared = sorted(mine & theirs)
        lines.append("%-22s req %2s vs %2s | shared: %s | Diablo I only: %s | Diablo II only: %s" % (
            u["d1Name"], u["lvl req"], twin.get("lvl req"), ", ".join(shared) or "-",
            ", ".join(sorted(mine - theirs)) or "-", ", ".join(sorted(theirs - mine)) or "-"))
    return lines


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


# ---------------------------------------------------------------- inventory pictures

def cursor_frames(layout_path, game):
    """Diablo I cursor graphic name -> objcurs frame number (1-based), from the layout's labels."""
    layout = json.load(open(layout_path, encoding="utf-8"))
    for prog in layout.values():
        if prog.get("name") != game:
            continue
        for f in prog["tables"]["items"]["fields"]:
            if f["name"] == "cursorGraphic":
                inv = {v: int(k) for k, v in f["labels"].items()}
                return lambda name: inv[name] + 12 if name in inv else None
    return lambda name: None


def full_picture(w, h, rows, ox, oy, cells=None):
    """A cropped objcurs frame (tools/convert_sprites.py: ox from the full frame's centre, oy the cropped bottom row
    from the full frame's bottom) back at Diablo I's full size, 28 pixels a square, the pixels where Diablo draws
    them. Diablo II draws a grid item's picture from its cells' top left corner (D2Client GFX_DrawItemCel), so a
    cropped picture sat off its cells. cells is the item's (width, height) in squares; without it the smallest
    size that holds the pixels."""
    if cells:
        fw, fh = 28 * cells[0], 28 * cells[1]
    else:
        fh = 28 * max(1, -(-(h - oy) // 28))
        fw = next((s for s in (28, 56, 84) if 0 <= s // 2 + ox and s // 2 + ox + w <= s), 56)
    x0, y1 = fw // 2 + ox, fh + oy
    x0, y0 = max(0, min(x0, fw - w)), max(0, min(y1 - h, fh - h))
    fw, fh = max(fw, w), max(fh, h)
    out = [[None] * fw for _ in range(fh)]
    for y in range(h):
        out[y0 + y][x0:x0 + w] = rows[y]
    return fw, fh, out


def write_pictures(objcurs_dir, frames, out_dir, rules, sizes=None):
    """Each objcurs frame (1-based, cursors included) as its own picture, at Diablo I's full size (full_picture).
    sizes: frame -> (width, height) in squares, as the rows' invwidth and invheight."""
    import dc6
    sheets = {}
    for fn in ("objcurs.dc6", "Objcurs2.dc6"):
        p = os.path.join(objcurs_dir, fn)
        if os.path.exists(p):
            sheets[fn] = dc6.read(open(p, "rb").read())[0]
    n = 0
    for frame in sorted(frames):
        sheet, idx = ("objcurs.dc6", frame - 1) if frame <= 179 else ("Objcurs2.dc6", frame - 180)
        frs = sheets.get(sheet)
        if not frs or idx >= len(frs):
            continue
        w, h, rows, ox, oy = frs[idx]
        w, h, rows = full_picture(w, h, rows, ox, oy, (sizes or {}).get(frame))
        path = os.path.join(out_dir, inv_name(rules, frame).replace("\\", os.sep) + ".dc6")
        os.makedirs(os.path.dirname(path), exist_ok=True)
        open(path, "wb").write(dc6.write([[(w, h, rows)]], offset=lambda w, h: (0, 0)))
        n += 1
    return n


def copy_flips(items_dir, anims, out_dir, rules):
    """The drop animations, already converted to DC6 by tools/convert_sprites.py (out/d2/items/), copied
    under the names the rows use."""
    have = {f.lower()[:-4]: f for f in os.listdir(items_dir)} if os.path.isdir(items_dir) else {}
    n = 0
    for anim in anims:
        f = have.get(anim.lower())
        if not f:
            continue
        dst = os.path.join(out_dir, flip_name(rules, anim).replace("\\", os.sep) + ".dc6")
        os.makedirs(os.path.dirname(dst), exist_ok=True)
        open(dst, "wb").write(open(os.path.join(items_dir, f), "rb").read())
        n += 1
    return n


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--game", default="hellfire", choices=("diablo", "hellfire"))
    ap.add_argument("--tables", default="out/tables")
    ap.add_argument("--d2", required=True, help="Diablo II archive with the excel tables (patch_d2.mpq for 1.14d)")
    ap.add_argument("--rules", default=os.path.join(HERE, "..", "rules"))
    ap.add_argument("--layout", default=os.path.join(HERE, "exetables_layout.json"))
    ap.add_argument("--objcurs", help="folder with the converted objcurs.dc6 / Objcurs2.dc6 (out/d2/data/inv)")
    ap.add_argument("--out", default="out/d2/tables")
    ap.add_argument("--pictures", default="out/d2", help="where darkening\\inv\\*.dc6 go")
    a = ap.parse_args()

    rules = json.load(open(os.path.join(a.rules, "items.json"), encoding="utf-8"))
    mrules = json.load(open(os.path.join(a.rules, "monsters.json"), encoding="utf-8"))
    src = os.path.join(a.tables, a.game)
    items = tsv(os.path.join(src, "items.tsv"))
    spells = {num(s["id"]): s["name"] for s in tsv(os.path.join(src, "spells.tsv"))} \
        if os.path.exists(os.path.join(src, "spells.tsv")) else {}
    d2w, d2a = d2_text(a.d2, "weapons.txt"), d2_text(a.d2, "armor.txt")
    d2_affixes = d2_text(a.d2, "magicprefix.txt") + d2_text(a.d2, "magicsuffix.txt")
    d2_uniques = d2_text(a.d2, "uniqueitems.txt")
    d2_props = {r["code"] for r in d2_text(a.d2, "properties.txt") if r.get("code")}

    bal = rules["balance"]
    ALIAS_SCALE.update(bal.get("alias_scale", {}))
    bases = D2Bases(d2w + d2a, rules["naming"]["aliases"])
    curves = build_curves(d2_affixes, bal["aliases"], bal["skip_types"], bal["param_curves"])
    d2_misc = d2_text(a.d2, "misc.txt")
    kinds = {r["code"]: "weapons" for r in d2w if r.get("code")}
    kinds.update({r["code"]: "armour" for r in d2a if r.get("code")})
    kinds.update({r["code"]: "jewellery" for r in d2_misc if r.get("code") and r.get("type") in ("ring", "amul")})
    ufit = UniqueFit(d2_uniques, kinds.get, None)
    factors, counts = fit_factors(items, bases, rules["bases"]["factors"])
    frame_of = cursor_frames(a.layout, a.game)
    report = {"trimmed": [], "uniques": []}

    drop_anims = load_drop_anims(src)
    tables, codes, rows_by_code = base_rows(items, rules, mrules, factors, bases, frame_of, drop_anims)
    sizes = inventory_sizes(src)
    for rows in tables.values():
        for r in rows:
            f = frame_of(r.get("d1Graphic", ""))
            if f is not None and f in sizes:
                r["invwidth"], r["invheight"] = sizes[f]
    d1_pre, d1_suf = tsv(os.path.join(src, "item_prefixes.tsv")), tsv(os.path.join(src, "item_suffixes.tsv"))
    tohit = {int(k): v for k, v in rules["powers"]["tohit_damp"].items() if k.isdigit()}
    fitted, fit_n = fit_namesake_scales(rules["powers"], a.game, d1_pre + d1_suf, d2_affixes, tohit)
    report["fitted"] = ", ".join("%s x%.2f (%d same-name affixes)" % (c, v, fit_n[c]) for c, v in sorted(fitted.items()))
    powers = Powers(rules["powers"], factors, a.game, spells, fitted)
    d2_aff_by_name = collections.defaultdict(list)
    for x in d2_affixes:
        if x.get("Name") and x.get("spawnable") == "1":
            d2_aff_by_name[norm(x["Name"])].append(x)
    rr = [num(x["levelreq"]) / num(x["level"]) for x in d2_affixes
          if x.get("spawnable") == "1" and num(x.get("level")) >= 5 and num(x.get("levelreq")) > 0]
    req_ratio = statistics.median(rr)
    report["req_ratio"] = req_ratio
    prefixes = affix_rows(d1_pre, rules, mrules, powers, curves, "prefix", report, d2_aff_by_name, req_ratio)
    suffixes = affix_rows(d1_suf, rules, mrules, powers, curves, "suffix", report, d2_aff_by_name, req_ratio)
    d2_unique_names = {norm(u["index"]) for u in d2_uniques if u.get("index")}
    restored = cut_uniques(os.path.join(HERE, "..", "rules", "darkening", "cut_items.json")) if a.game == "hellfire" else []
    uniques = unique_rows(tsv(os.path.join(src, "unique_items.tsv")), items, codes, rows_by_code, bases, rules,
                          powers, ufit, d2_unique_names, report, drop_anims, restored)
    automagic = automagic_rows(rules, tables["weapons"])
    audit = namesake_audit(uniques, d2_uniques, rules)
    tcs = treasure_rows(rules["treasure_classes"], {
        "weap": tables["weapons"], "armo": tables["armor"],
        "misc": [r for r in tables["misc"] if r["type"] not in ("ques", "gold")]})

    os.makedirs(a.out, exist_ok=True)
    for name, rows in (("weapons", tables["weapons"]), ("armor", tables["armor"]), ("misc", tables["misc"]),
                       ("magicprefix", prefixes), ("magicsuffix", suffixes), ("uniqueitems", uniques),
                       ("treasureclass", tcs), ("automagic", automagic)):
        write(os.path.join(a.out, name + ".tsv"), rows)

    pictures = flips = 0
    if a.objcurs:
        frames = {r["d1InvFrame"] for r in uniques if r.get("d1InvFrame")}
        frames |= {frame_of(it["cursorGraphic"]) for it in items if frame_of(it["cursorGraphic"]) is not None}
        pictures = write_pictures(a.objcurs, frames, a.pictures, rules, sizes)
        flips = copy_flips(os.path.join(os.path.dirname(os.path.dirname(a.objcurs.rstrip("/\\"))), "items"),
                           {r["d1DropAnim"] for r in tables["weapons"] + tables["armor"] + tables["misc"] if r["d1DropAnim"]}
                           | set(drop_anims.values()), a.pictures, rules)

    used = collections.Counter()
    for r in prefixes + suffixes + automagic:
        for n in (1, 2, 3):
            if r.get("mod%dcode" % n):
                used[r["mod%dcode" % n]] += 1
    for r in uniques:
        for n in range(1, 30):
            if r.get("prop%d" % n):
                used[r["prop%d" % n]] += 1
    bad = sorted(c for c in used if not c.startswith(("d1_", "darkening:")) and c not in d2_props)
    stats = json.load(open(os.path.join(a.rules, "stats.json"), encoding="utf-8"))["stats"]
    bad += sorted(c for c in used if c.startswith("darkening:") and c not in stats)
    new_stats = sorted((c, n) for c, n in used.items() if c.startswith("darkening:"))
    marked = [r["index"] for r in uniques if r["index"] != r["d1Name"]]
    with open(os.path.join(a.out, "items_report.txt"), "w", encoding="utf-8") as f:
        f.write("Base factors (Diablo II / Diablo I, median over same-name bases): %s\n" %
                ", ".join("%s %.2f (%d pairs)" % (k, v, counts.get(k, 0)) for k, v in sorted(factors.items())))
        for t in ("exceptional", "elite"):
            f.write("%s tier, median ratios over %d Diablo II families: %s\n" % (
                t, len(bases.family), ", ".join("%s %.2f" % kv for kv in sorted(bases.ratio[t].items()))))
        f.write("Diablo II uniques per group (their level requirements give the spread): %s; "
                "item level = %.2f x requirement %+.1f\n\n" % (", ".join("%s %d" % kv for kv in sorted(ufit.n.items())),
                                                              ufit.lvl[0], ufit.lvl[1]))
        f.write("Affixes with no Diablo II curve get Diablo II's usual requirement: %.2f x level\n" % report["req_ratio"])
        f.write("Scales fitted from affixes both games share by name: %s\n" % report.get("fitted", ""))
        f.write("Marked '%s' (%d uniques with a Diablo II namesake): %s\n\n" % (
            rules["naming"]["marker"], len(marked), ", ".join(marked)))
        f.write("Affix values trimmed to Diablo II's top level (%d):\n" % len(report["trimmed"]))
        f.writelines("  %s\n" % t for t in report["trimmed"])
        f.write("\nUniques that share a Diablo II unique's name, against it (familiar where shared, different elsewhere):\n")
        f.writelines("  %s\n" % x for x in audit)
        f.write("\nUniques:\n")
        f.writelines("  %s\n" % t for t in report["uniques"])
        f.write("\nThe Darkening's own stats (rules/stats.json) and how many affixes and uniques use each:\n")
        f.writelines("  %s: %d\n" % cn for cn in new_stats)
        f.write("\nDiablo I powers with no Diablo II property and no Darkening stat yet (kept as d1_<NAME>):\n")
        for p, where in sorted(powers.unmapped.items()):
            f.write("  %s (%d): %s\n" % (p, len(where), ", ".join(where)))
        if bad:
            f.write("\nCodes in the rules that Diablo II's properties.txt doesn't have: %s\n" % ", ".join(bad))

    print("%d weapon rows, %d armour rows (3 tiers each), %d misc, %d prefixes, %d suffixes, %d uniques, "
          "%d treasure classes, %d inventory pictures, %d drop animations -> %s" % (
              len(tables["weapons"]), len(tables["armor"]), len(tables["misc"]), len(prefixes), len(suffixes),
              len(uniques), len(tcs), pictures, flips, a.out))
    print("Diablo II uniques per group: %s; %d affix values trimmed; %d Darkening stats used; %d powers unmapped"
          % (ufit.n, len(report["trimmed"]), len(new_stats), len(powers.unmapped)))
    if bad:
        print("WARNING: unknown property codes:", ", ".join(bad))


if __name__ == "__main__":
    main()
