"""Layer 3: the Darkening's own changes on top of the translated tables.

Reads the layer 2 tables (out/d2/tables/), Diablo II's own tables from the user's archives, and the rules
in rules/darkening/. Writes the mod's tables to out/d2/mod/ (never committed).

  python tools/darkening.py drops --d2 "../../Diablo II/patch_d2.mpq"
  python tools/darkening.py trees
  python tools/darkening.py uniques
  python tools/darkening.py books --d2r "<D2R extract>/data/global/excel/armor.txt"
  python tools/darkening.py shrines --d2 "../../Diablo II/patch_d2.mpq"
  python tools/darkening.py elixirs

drops: treasure classes for every Darkening monster (Diablo I's rates, Diablo II's rare and unique
chances), the bosses' fixed drops, rare-capable Diablo I affixes, spellbooks in Diablo II's equipment
classes, and the monster table with its treasure classes, density and experience scale. drops_report.txt
gives the chances per level band.

trees: the four classes' two trees each (rules/darkening/classes.json) on Diablo II's skill pages: required level
and position from each skill's row, prerequisites, the layer 2 numbers for Diablo I spells and a stub row for
each designed skill still to balance; the shared spellbook as its own page; the classes and their Hellfire Torch
line. trees_report.txt draws each tree.

uniques: signatures for the Heirloom uniques too close to their Diablo II namesakes (rules/darkening/uniques.json),
added to the layer 2 unique table's next free property slots.

books: which spell a book can carry at each level, and each spell's book price from D2R's grimoires.

shrines: Diablo I's shrines, their levels and availability, which are permanent (once per character) and the
timed Diablo II shrine each becomes after that.

elixirs: what each elixir does: a permanent +1 within a per-difficulty allowance for every class, then a timed
boost.
"""
import argparse
import csv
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


def cmd_trees(a):
    rules = json.load(open(os.path.join(a.rules, "darkening", "classes.json"), encoding="utf-8"))
    spells_rules = json.load(open(os.path.join(a.rules, "spells.json"), encoding="utf-8"))
    path = os.path.join(a.tables, "skills.tsv")
    layer2 = tsv(path) if os.path.exists(path) else []
    by_skill = {r["skill"]: r for r in layer2}
    known = set(by_skill) | {k for k in spells_rules["trees"] if k != "about"}
    rows_lv = rules["rows"]
    accept = rules.get("proposed", {}).get("accept", True)
    out, desc, classes, torch, report, problems = [], [], [], [], [], []
    placed = set()
    for cid, c in rules["classes"].items():
        trees = list(c["trees"].items())
        classes.append({"Id": "darkening:" + cid, "code": c["code"], "name": c["name"],
                        "tree1": trees[0][0], "tree2": trees[1][0], "tree3": "Spellbook"})
        torch.append({"Item": "Hellfire Torch", "class": "darkening:" + cid, "code": c["code"],
                      "skills": rules["torch"]["skills"], "covers": rules["torch"]["covers"]})
        for page, (tname, skills) in enumerate(trees, 1):
            skills = [s for s in skills if accept or not s.get("proposed")]
            names = {s["skill"] for s in skills}
            grid = [["" for _ in range(3)] for _ in rows_lv]
            for s in skills:
                name, lv = s["skill"], rows_lv[s["row"] - 1]
                after = [x for x in s.get("after", []) if x in names]
                if len(after) > 3:
                    problems.append("%s: more than three prerequisites" % name)
                if s["kind"] == "spell" and name not in known:
                    problems.append("%s: no Diablo I spell of that name" % name)
                if s["kind"] == "spell" and name in by_skill:
                    row = dict(by_skill[name])
                    if row.get("reqlevel") not in ("", None) and num(row["reqlevel"]) != lv:
                        row["d1ReqLevel"] = row["reqlevel"]
                    row.update(tree=cid, raisedBy="skill points")
                    row.pop("bookTier", None)
                else:
                    row = {"skill": name, "Id": "darkening:" + name, "tree": cid,
                           "raisedBy": "skill points", "toBalance": 0 if s["kind"] == "spell" else 1}
                row.update({"charclass": c["code"], "reqlevel": lv, "passive": 1 if s.get("passive") else "",
                            "kind": s["kind"], "source": s.get("source", ""), "engineNeeds": s.get("engine", ""),
                            "proposed": 1 if s.get("proposed") else "", "does": s["does"]})
                if s.get("model"):
                    row["d2Model"] = s["model"]
                if s.get("art"):
                    row["d1Art"] = s["art"]
                for k, x in enumerate(after[:3], 1):
                    row["reqskill%d" % k] = "darkening:" + x
                out.append(row)
                placed.add(name)
                desc.append({"skill": "darkening:" + name, "charclass": c["code"], "tree": tname, "SkillPage": page,
                             "SkillRow": s["row"], "SkillColumn": s["col"]})
                grid[s["row"] - 1][s["col"] - 1] = name + ("*" if s.get("proposed") else "")
            report.append("%s, %s (page %d, %d skills)" % (c["name"], tname, page, len(skills)))
            for i, cells in enumerate(grid):
                report.append("  %2d  %s" % (rows_lv[i], " | ".join("%-22s" % x for x in cells)))
            report.append("")
    # the shared book: every remaining spell the design gives to the book
    book = []
    for name, where in spells_rules["trees"].items():
        if name == "about" or name in placed:
            continue
        if where.startswith("book") or (not accept and "proposed" in where):
            row = dict(by_skill.get(name, {"skill": name, "Id": "darkening:" + name}))
            row.update(tree="book", charclass="", reqlevel="", raisedBy="tomes", kind="spell")
            for k in (1, 2, 3):
                row.pop("reqskill%d" % k, None)
            book.append(row)
    for name, base in rules["book"].get("also", {}).items():
        shown = ""
        if isinstance(base, dict):   # {"from": its numbers' skill, "shown": the name the player sees}
            base, shown = base["from"], base.get("shown", "")
        row = dict(by_skill.get(base, {}))
        row.update(skill=name, Id="darkening:" + name, tree="book", charclass="", reqlevel="", raisedBy="tomes",
                   kind="spell", sameAs="darkening:" + base, shown=shown)
        book.append(row)
    book.sort(key=lambda r: (num(r.get("bookTier")), r["skill"]))
    for i, row in enumerate(book, 1):
        out.append(row)
        desc.append({"skill": "darkening:" + row["skill"], "charclass": "", "tree": "Spellbook",
                     "SkillPage": rules["book"]["page"], "SkillRow": "", "SkillColumn": "", "bookOrder": i})
    report.append("Spellbook (all four classes, raised by tomes, %d spells): %s" % (
        len(book), ", ".join(r["skill"] for r in book)))
    left = sorted(k for k, v in spells_rules["trees"].items() if k != "about" and k not in placed
                  and not v.startswith("book") and not v.startswith("item") and not (not accept and "proposed" in v))
    if left:
        problems.append("given to a class in rules/spells.json but placed in no tree: " + ", ".join(left))
    for k, v in spells_rules["trees"].items():
        if k in placed and (v.startswith("book") or v.startswith("item")) and "proposed" not in v:
            problems.append("%s: rules/spells.json says %r, classes.json puts it in a tree" % (k, v))
    if not layer2:
        problems.append("no layer 2 skills table at %s: spell numbers left out (run translate_spells.py)" % path)

    # icons: Diablo I's spells keep theirs (SpellITbl, by spell number); classes.json gives the rest
    icons = rules.get("icons", {})
    itbl = os.path.join(a.d1tables, "arrays", "SpellITbl.tsv")
    by_spell = {num(r["i0"]): num(r["value"]) - 1 for r in tsv(itbl)} if os.path.exists(itbl) else {}
    for row in out:
        frame = icons.get("skills", {}).get(row["skill"])
        if frame is None and row.get("d1Id") not in (None, ""):
            frame = by_spell.get(num(row["d1Id"]))
        if frame is not None:
            row["d1Icon"], row["d1IconFile"] = frame, icons.get("file", "data\\spelicon.cel")
    os.makedirs(a.out, exist_ok=True)
    write(os.path.join(a.out, "skills.tsv"), out)
    write(os.path.join(a.out, "skilldesc.tsv"), desc)
    write(os.path.join(a.out, "classes.tsv"), classes)
    write(os.path.join(a.out, "torch.tsv"), torch)
    with open(os.path.join(a.out, "trees_report.txt"), "w", encoding="utf-8") as f:
        f.write("Rows unlock at levels %s.%s\n\n" % (", ".join(map(str, rows_lv)), " * marks a proposed move." if any(
            r.get("proposed") for r in out) else ""))
        f.writelines(r + "\n" for r in report)
        f.write("\nProblems:\n" + ("".join("  %s\n" % p for p in problems) or "  none\n"))
    n_new = sum(1 for r in out if num(r.get("toBalance")))
    print("%d classes, %d tree skills (%d designed, to balance), %d book spells -> %s" % (
        len(classes), len(out) - len(book), n_new, len(book), a.out))
    for p_ in problems:
        print("  problem: " + p_)


def cmd_uniques(a):
    rules = json.load(open(os.path.join(a.rules, "darkening", "uniques.json"), encoding="utf-8"))["signatures"]
    rows = tsv(os.path.join(a.tables, "uniqueitems.tsv"))
    done = []
    for r in rows:
        sig = rules.get(r.get("d1Name"))
        if not sig:
            continue
        for p in sig["add"]:
            k = next(k for k in range(1, 13) if not r.get("prop%d" % k))
            r["prop%d" % k], r["par%d" % k] = p["prop"], p.get("par", "")
            r["min%d" % k], r["max%d" % k] = p["min"], p["max"]
            done.append("%s: %s %s" % (r["index"], p["prop"], p["min"]))
        r["d1Signature"] = 1
    missing = sorted(set(rules) - {r.get("d1Name") for r in rows})
    # the Uber bosses' signature charms (rules/darkening/cut_quests.json, Q_UBERS event.rewards)
    cq = os.path.join(a.rules, "darkening", "cut_quests.json")
    rows = [r for r in rows if r.get("darkeningFrom") != "uber reward"]
    for q in json.load(open(cq, encoding="utf-8")).get("quests", []) if os.path.exists(cq) else []:
        for name, c in q.get("event", {}).get("rewards", {}).items():
            if not isinstance(c, dict):
                continue
            if len(c["props"]) > 12:
                raise SystemExit("%s: %d properties, Diablo II's items hold 12" % (name, len(c["props"])))
            r = {"index": name, "version": 100, "enabled": 1, "rarity": 1, "lvl": c["lvl"], "lvl req": c["lvl req"],
                 "code": c["code"], "carry1": 1, "cost mult": 3, "cost add": 5000, "dropsound": "item_gem",
                 "dropsfxframe": 12, "usesound": "item_gem", "darkeningFrom": "uber reward", "darkeningDropFrom": c["from"]}
            if c.get("invfile"):  # one of Diablo II's own pictures, named, not copied
                r["invfile"] = c["invfile"]
            if c.get("flippyfile"):
                r["flippyfile"] = c["flippyfile"]
            if c.get("d1_picture") is not None:  # a Diablo I picture, written like the key items'
                import translate_items as ti
                irules = json.load(open(os.path.join(a.rules, "items.json"), encoding="utf-8"))
                frame = c["d1_picture"] + 12
                ti.write_pictures(a.objcurs, {frame}, a.pictures, irules)
                r["invfile"], r["d1InvFrame"] = ti.inv_name(irules, frame), frame
            for k, p in enumerate(c["props"], 1):
                r["prop%d" % k], r["par%d" % k], r["min%d" % k], r["max%d" % k] = p["prop"], p.get("par", ""), p["min"], p["max"]
            rows.append(r)
            done.append("%s (%s, from %s): %d properties" % (name, c["code"], c["from"], len(c["props"])))
    os.makedirs(a.out, exist_ok=True)
    write(os.path.join(a.out, "uniqueitems.tsv"), rows)
    print("%d signatures -> %s" % (len(done), a.out))
    for d_ in done:
        print("  " + d_)
    for m_ in missing:
        print("  problem: no unique named %s" % m_)


def cmd_books(a):
    rules = json.load(open(os.path.join(a.rules, "darkening", "books.json"), encoding="utf-8"))
    classes = json.load(open(os.path.join(a.rules, "darkening", "classes.json"), encoding="utf-8"))
    spells_rules = json.load(open(os.path.join(a.rules, "spells.json"), encoding="utf-8"))
    mrules = json.load(open(os.path.join(a.rules, "monsters.json"), encoding="utf-8"))
    bonus = json.load(open(os.path.join(a.rules, "darkening", "drops.json"), encoding="utf-8"))["quality"]["d1_level_bonus"]
    spells = {r["name"]: r for r in tsv(os.path.join(a.d1tables, a.game, "spells.tsv"))}
    with open(a.d2r, encoding="latin-1", newline="") as f:
        grim = sorted(num(r["cost"]) for r in csv.DictReader(f, delimiter="\t") if r.get("type") == "grim")
    if not grim:
        sys.exit("no grimoires (type grim) in %s" % a.d2r)
    in_trees = {s["skill"] for c in classes["classes"].values() for t in c["trees"].values() for s in t
                if classes.get("proposed", {}).get("accept", True) or not s.get("proposed")}
    names = [k for k, v in spells_rules["trees"].items() if k != "about" and k not in in_trees
             and (v.startswith("book") or (not classes.get("proposed", {}).get("accept", True) and "proposed" in v))]
    names += [k for k in classes["book"].get("also", {}) if k not in names]
    fixed = rules["spells"]["book_level"]
    also = {k: (v["from"] if isinstance(v, dict) else v) for k, v in classes["book"].get("also", {}).items()}
    book = []
    for n in names:
        sp = spells.get(also.get(n, n), {})
        bl = fixed.get(n) or (num(sp.get("bookLevel")) if num(sp.get("bookLevel")) > 0 else None)
        cost = num(sp.get("bookCost")) if n not in fixed and n not in also else None
        book.append({"spell": n, "d1BookLevel": bl, "d1BookCost": cost})
    # restored tomes: Diablo I's price at their book level (log-linear fit over the priced books)
    known = [(b["d1BookLevel"], b["d1BookCost"]) for b in book if b["d1BookCost"] and b["d1BookLevel"]]
    mx, my = statistics.mean(x for x, _ in known), statistics.mean(math.log(y) for _, y in known)
    sl = sum((x - mx) * (math.log(y) - my) for x, y in known) / sum((x - mx) ** 2 for x, _ in known)
    for b in book:
        if not b["d1BookCost"]:
            b["d1BookCost"] = round(math.exp(my + sl * (b["d1BookLevel"] - mx)), -2)
            b["d1BookCostFrom"] = "fit"
    # Diablo I's cheapest and dearest books onto the cheapest and dearest grimoires, ratios kept on a log scale
    c0, c1 = min(b["d1BookCost"] for b in book), max(b["d1BookCost"] for b in book)
    k = math.log(grim[-1] / grim[0]) / math.log(c1 / c0)
    for b in book:
        b["price"] = round(grim[0] * (b["d1BookCost"] / c0) ** k)
        for suf, diff in (("", "normal"), ("(N)", "nightmare"), ("(H)", "hell")):
            mp = mrules["level_map"][diff]
            lv = mp["from"] + mp["per_level"] * (b["d1BookLevel"] - bonus[diff] - 1)
            b["fromLevel" + suf] = max(mp["min"], math.ceil(lv))
    book.sort(key=lambda b: (b["d1BookLevel"], b["spell"]))
    misc = tsv(os.path.join(a.tables, "misc.tsv"))
    for r in misc:
        if r.get("d1MiscId") == "BOOK":
            lvl = num(r["level"])
            d1 = max(1.0, 1 + (lvl - mrules["level_map"]["normal"]["from"]) / mrules["level_map"]["normal"]["per_level"])
            can = [b for b in book if b["d1BookLevel"] <= d1] or book[:1]
            r["cost"] = min(b["price"] for b in can)
            r["d1BookSpells"] = "only the shared book's"
    os.makedirs(a.out, exist_ok=True)
    write(os.path.join(a.out, "books.tsv"), book)
    write(os.path.join(a.out, "misc.tsv"), misc)
    print("%d book spells, priced %d-%d gold from %d grimoires -> %s" % (
        len(book), min(b["price"] for b in book), max(b["price"] for b in book), len(grim), a.out))
    for b in book:
        print("  %-16s book %2d  D1 %6d -> %6d   from level %s / %s / %s" % (
            b["spell"], b["d1BookLevel"], b["d1BookCost"], b["price"], b["fromLevel"], b["fromLevel(N)"],
            b["fromLevel(H)"]))


def cmd_shrines(a):
    rules = json.load(open(os.path.join(a.rules, "darkening", "shrines.json"), encoding="utf-8"))
    arr = os.path.join(a.d1tables, a.game, "arrays")
    col = lambda n: [r["value"] for r in tsv(os.path.join(arr, n + ".tsv"))]  # noqa: E731
    names, lo, hi, avail = col("shrinestrs"), col("shrinemin"), col("shrinemax"), col("shrineavail")
    d2 = {r.get("Shrine name"): r for r in d2_text(a.d2, "shrines.txt") if r.get("Shrine name")}
    out, problems = [], []
    for i, sh in enumerate(rules["shrines"]):
        if i >= len(names):
            break
        if names[i] != sh["name"]:
            problems.append("shrine %d is %r in the program, %r in the rules" % (i, names[i], sh["name"]))
        then = d2.get(sh.get("then", "")) if sh.get("then") else None
        for k in ("then", "others"):
            if sh.get(k) and sh[k] not in d2:
                problems.append("%s: no Diablo II shrine %r" % (sh["name"], sh[k]))
        oth = sh.get("others") or sh.get("then", "")
        if not oth:
            problems.append("%s: nothing for other classes" % sh["name"])
        out.append({"index": i, "name": sh.get("rename", sh["name"]) + " Shrine", "d1Name": sh["name"] + " Shrine",
                    "kind": sh["kind"], "teaches": sh.get("spell", ""),
                    "oncePer": rules["once_per"]["value"] if sh["kind"] == "permanent" else "",
                    "d1MinLevel": sh.get("min_level", lo[i]), "d1MaxLevel": hi[i],
                    "d1Players": {"SHRINETYPE_ANY": "any", "SHRINETYPE_SINGLE": "single",
                                  "SHRINETYPE_MULTI": "multi"}.get(avail[i], avail[i]),
                    "does": sh["does"], "thenShrine": sh.get("then", ""), "thenCode": then.get("Code", "") if then else "",
                    "thenDuration": round(num(then.get("Duration in frames")) / 25) if then and
                    num(then.get("Duration in frames")) else "",
                    "othersShrine": oth, "othersCode": d2.get(oth, {}).get("Code", "")})
    os.makedirs(a.out, exist_ok=True)
    write(os.path.join(a.out, "shrines.tsv"), out)
    perm = [r for r in out if r["kind"] == "permanent"]
    print("%d shrines (%d permanent, once per %s) -> %s" % (len(out), len(perm), rules["once_per"]["value"], a.out))
    for r in perm:
        print("  %-20s then %s%s" % (r["name"], r["thenShrine"], " (%s s)" % r["thenDuration"] if r["thenDuration"] else ""))
    for p_ in problems:
        print("  problem: " + p_)


def cmd_keys(a):
    """The Darkening's key items (rules/darkening/keys.json) added to the misc table, with their pictures."""
    import translate_items as ti
    rules = json.load(open(os.path.join(a.rules, "darkening", "keys.json"), encoding="utf-8"))
    cq = os.path.join(a.rules, "darkening", "cut_quests.json")
    if os.path.exists(cq):  # the cut quests' own items come the same way
        for it in json.load(open(cq, encoding="utf-8")).get("items", []):
            rules["items"].append({"level": 1, "spawnable": 0, "cost": 0, "routing": "", "from": "cut quest",
                                   **it})
    irules = json.load(open(os.path.join(a.rules, "items.json"), encoding="utf-8"))
    src = os.path.join(a.out, "misc.tsv") if os.path.exists(os.path.join(a.out, "misc.tsv")) else \
        os.path.join(a.tables, "misc.tsv")
    # drop this step's own earlier rows (a renamed or removed item would otherwise linger) and rebuild them
    misc = [r for r in tsv(src) if r.get("code") not in {k["code"] for k in rules["items"]}
            and r.get("darkeningFrom") != "cut quest"]
    sizes = ti.inventory_sizes(a.d1tables)
    frames = set()
    for k in rules["items"]:
        frame = k["picture"] + 12
        w, h = sizes.get(frame, (1, 1))
        misc.append({"name": k["name"], "code": k["code"], "namestr": k["code"], "type": k["type"],
                     "spawnable": k["spawnable"], "level": k["level"], "levelreq": 0, "cost": k["cost"],
                     "useable": 0, "version": 100, "invwidth": w, "invheight": h,
                     "invfile": ti.inv_name(irules, frame), "d1Tooltip": 1, "d1Label": 1, "d1InvFrame": frame,
                     "darkeningQuest": k["quest"], "darkeningRule": k["routing"], "darkeningFrom": k["from"]})
        frames.add(frame)
    n = ti.write_pictures(a.objcurs, frames, a.pictures, irules, sizes) if a.objcurs else 0
    write(os.path.join(a.out, "misc.tsv"), misc)
    print("%d key and quest items -> %s (%d pictures)" % (len(rules["items"]), a.out, n))


def expand_lines(names):
    """["bsmith27-43", "bsmith11"] -> every file name, the ranges spelled out."""
    out = []
    for n in names:
        m = re.fullmatch(r"([a-z]+)(\d+)-(\d+)", n)
        if m:
            w = len(m.group(2))
            out += ["%s%0*d" % (m.group(1), w, k) for k in range(int(m.group(2)), int(m.group(3)) + 1)]
        else:
            out.append(n)
    return out


def cmd_cutquests(a):
    """Diablo I's cut quests (rules/darkening/cut_quests.json) as the Darkening's quest tables, checked: every
    reward, monster and item they name exists in the tables, every recording and area in the player's files."""
    from mpq import MPQ
    R = json.load(open(os.path.join(a.rules, "darkening", "cut_quests.json"), encoding="utf-8"))
    uniq = tsv(os.path.join(a.out, "uniqueitems.tsv")) if os.path.exists(os.path.join(a.out, "uniqueitems.tsv")) \
        else tsv(os.path.join(a.tables, "uniqueitems.tsv"))
    unames = {u.get("d1Name") or u["index"]: u for u in uniq}
    mons = {m["Id"] for m in tsv(os.path.join(a.tables, "monstats.tsv"))}
    misc = tsv(os.path.join(a.out, "misc.tsv")) if os.path.exists(os.path.join(a.out, "misc.tsv")) else []
    codes = {m["code"] for m in misc}
    archives = [MPQ(p) for p in a.archives if os.path.exists(p)]
    problems, quests, speech = [], [], []
    # which recordings Diablo I's text table gives words to, and which the game already speaks
    d1 = a.d1tables
    snd = tsv(os.path.join(d1, "sounds.tsv"))
    text_of = {}
    for i, t in enumerate(tsv(os.path.join(d1, "text.tsv"))):
        k = num(t.get("sfxnr"), -1)
        if 0 <= k < len(snd):
            text_of[os.path.basename(snd[k]["path"].replace("\\", "/")).lower()[:-4]] = i
    spoken = {num(r["text"]): r["quest"] for r in tsv(os.path.join(a.tables, "quest_talk.tsv")) if r.get("text")}
    for r in tsv(os.path.join(a.tables, "towners.tsv")):
        if str(r.get("gossipFrom", "")).isdigit():
            for i in range(num(r["gossipFrom"]), num(r["gossipTo"]) + 1):
                spoken.setdefault(i, r["name"] + "'s gossip")
    for m in R["monsters"]:
        if m["name"] not in mons:
            problems.append("monster %s not in monstats (run translate_monsters.py)" % m["name"])
    for it in R["items"]:
        if it["code"] not in codes:
            problems.append("item %s (%s) not in misc (run darkening.py keys)" % (it["name"], it["code"]))
    for ar in R["areas"]:
        for d in [ar["dun"]] + ([ar["also"]] if ar.get("also") else []):
            if d and archives and not any(x.has(d) for x in archives):
                problems.append("area %s: %s not in the player's archives" % (ar["name"], d))
    for q in R["quests"]:
        rewards = []
        for r in q["reward"]:
            if "open" in r:
                rewards.append("open: " + r["open"])
            elif "unique" in r:
                u = unames.get(r["unique"])
                if not u:
                    problems.append("%s: reward %s is not a unique" % (q["id"], r["unique"]))
                rewards.append("%s (req %s)" % (u["index"] if u else r["unique"], u.get("lvl req", "?") if u else "?"))
            else:
                rewards.append("; ".join("%s: %s" % kv for kv in r.items()))
        quests.append({"Id": "darkening:" + q["id"].lower(), "name": q["name"], "assumed": 1 if q.get("assumed") else 0,
                       "d1DungeonLevel": q["dlvl"], "after": q.get("after", ""), "repeatable": 1 if q.get("repeatable") else 0,
                       "start": q["start"], "steps": " / ".join(q["steps"]), "done": q["done"],
                       "reward": " + ".join(rewards), "overlap": q.get("overlap", ""), "survives": q.get("survives", ""),
                       "ui": "diablo1"})
        for who, files in q["speech"].items():
            for f in expand_lines(files):
                path = os.path.join(a.media, "sfx", *((f if "\\" in f else "towners\\" + f).split("\\"))) + ".wav"
                have = os.path.exists(path)
                tid = text_of.get(f.split("\\")[-1])
                if tid is not None and tid in spoken:
                    problems.append("%s: %s is already spoken by %s" % (q["id"], f, spoken[tid]))
                speech.append({"quest": "darkening:" + q["id"].lower(), "speaker": R["speakers"].get(who, who),
                               "file": "sfx\\%s.wav" % (f if "\\" in f else "towners\\" + f),
                               "sound": "darkening:" + f.split("\\")[-1] if have else "",
                               "inFiles": 1 if have else 0, "textId": "" if tid is None else tid,
                               "words": "Diablo I's text table" if tid is not None else "to transcribe"})
    extra = [("darkening:tremain_gossip", n.get("gossip", {}).get("files", {})) for n in R.get("npcs", [])]
    extra += [("darkening:" + m["quest"].lower() + "_gossip", m.get("gossip", {})) for m in R.get("merged", {}).values()]
    for qid, files_by in extra:
        for who, files in files_by.items():
            for f in expand_lines(files):
                have = os.path.exists(os.path.join(a.media, "sfx", "towners", f + ".wav"))
                tid = text_of.get(f.split("\\")[-1])
                if tid is not None and tid in spoken:
                    problems.append("%s: %s is already spoken by %s" % (qid, f, spoken[tid]))
                speech.append({"quest": qid, "speaker": R["speakers"].get(who, who), "file": "sfx\\towners\\%s.wav" % f,
                               "sound": "darkening:" + f if have else "", "inFiles": 1 if have else 0,
                               "textId": "" if tid is None else tid,
                               "words": "Diablo I's text table" if tid is not None else "to transcribe"})
    if a.transcripts and os.path.exists(a.transcripts):
        said = {}
        for r in tsv(a.transcripts):
            f = os.path.basename((r.get("file") or "").replace("\\", "/")).lower()[:-4]
            if f and (r.get("words") or "").strip():
                said[f] = (r["words"].strip().replace("\r", "").replace("\n", "\\n"), r.get("source") or "owner")
        for x in speech:
            f = os.path.basename(x["file"].replace("\\", "/")).lower()[:-4]
            if x["words"] == "to transcribe" and f in said:
                x["text"], x["words"] = said[f][0], "transcript (%s)" % said[f][1]
    elif a.transcripts:
        problems.append("transcripts: %s not found" % a.transcripts)
    missing = [s for s in speech if not s["inFiles"]]
    os.makedirs(a.out, exist_ok=True)
    write(os.path.join(a.out, "cut_quests.tsv"), quests)
    write(os.path.join(a.out, "cut_quest_speech.tsv"), speech)
    with open(os.path.join(a.out, "cut_quests_report.txt"), "w", encoding="utf-8") as f:
        f.write("%d cut quests, %d recorded lines (%d not in the player's files), %d monsters, %d items, %d areas; "
                "%d problems\n\n" % (len(quests), len(speech), len(missing), len(R["monsters"]), len(R["items"]),
                                     len(R["areas"]), len(problems)))
        for q in quests:
            f.write("  %-26s dlvl %2s  %s\n" % (q["name"], q["d1DungeonLevel"], q["reward"]))
        f.write("\nWords: %d from Diablo I's text table, %d from the transcripts, %d to transcribe\n" % (
            sum(1 for x in speech if x["words"] == "Diablo I's text table"),
            sum(1 for x in speech if x["words"].startswith("transcript")),
            sum(1 for x in speech if x["words"] == "to transcribe" and x["inFiles"])))
        f.write("\nNot in the player's files: %s\n" % (", ".join(s["file"].split("\\")[-1] for s in missing) or "none"))
        f.write("\nProblems:\n" + ("".join("  %s\n" % p for p in problems) or "  none\n"))
    print(open(os.path.join(a.out, "cut_quests_report.txt"), encoding="utf-8").read())


def cmd_elixirs(a):
    rules = json.load(open(os.path.join(a.rules, "darkening", "elixirs.json"), encoding="utf-8"))
    misc = tsv(os.path.join(a.tables, "misc.tsv"))
    items = tsv(os.path.join(a.d1tables, a.game, "items.tsv"))
    out = []
    for r in misc:
        i = num(r.get("d1Index"), -1)
        if i < 0 or i >= len(items):
            continue
        attr = rules["elixirs"].get(items[i]["miscId"])
        if not attr or not r["code"].startswith("d"):
            continue
        out.append({"code": r["code"], "name": r.get("name", items[i]["name"]), "attribute": attr, "permanent": 1,
                    "perDifficulty": rules["per_difficulty"], "difficulties": len(rules["difficulties"]),
                    "afterAmount": rules["after"]["amount"], "afterSeconds": rules["after"]["seconds"],
                    "classes": "all"})
    os.makedirs(a.out, exist_ok=True)
    write(os.path.join(a.out, "elixirs.tsv"), out)
    total = rules["per_difficulty"] * len(rules["difficulties"])
    print("%d elixirs: +1 each, up to +%d per attribute per difficulty (+%d over %d difficulties, %d attribute "
          "points in all), then +%d for %d s -> %s" % (len(out), rules["per_difficulty"], total,
                                                     len(rules["difficulties"]), total * len(rules["elixirs"]),
                                                     rules["after"]["amount"], rules["after"]["seconds"], a.out))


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
    t = sub.add_parser("trees")
    t.add_argument("--d1tables", default="out/tables/hellfire", help="layer 1 tables (the spell icons)")
    t.add_argument("--tables", default="out/d2/tables", help="layer 2 tables")
    t.add_argument("--rules", default=os.path.join(HERE, "..", "rules"))
    t.add_argument("--out", default="out/d2/mod")
    u = sub.add_parser("uniques")
    u.add_argument("--tables", default="out/d2/tables", help="layer 2 tables")
    u.add_argument("--rules", default=os.path.join(HERE, "..", "rules"))
    u.add_argument("--objcurs", default="out/d2/data/inv", help="the converted inventory pictures")
    u.add_argument("--pictures", default="out/d2", help="where darkening\\inv\\*.dc6 go")
    u.add_argument("--out", default="out/d2/mod")
    b = sub.add_parser("books")
    b.add_argument("--game", default="hellfire", choices=("diablo", "hellfire"))
    b.add_argument("--d2r", required=True, help="D2R's armor.txt (from the player's own D2R extract)")
    b.add_argument("--tables", default="out/d2/tables", help="layer 2 tables")
    b.add_argument("--d1tables", default="out/tables", help="layer 1 tables")
    b.add_argument("--rules", default=os.path.join(HERE, "..", "rules"))
    b.add_argument("--out", default="out/d2/mod")
    sh = sub.add_parser("shrines")
    sh.add_argument("--game", default="hellfire", choices=("diablo", "hellfire"))
    sh.add_argument("--d2", required=True, help="Diablo II archive with shrines.txt (patch_d2.mpq for 1.14d)")
    sh.add_argument("--d1tables", default="out/tables", help="layer 1 tables")
    sh.add_argument("--rules", default=os.path.join(HERE, "..", "rules"))
    sh.add_argument("--out", default="out/d2/mod")
    k = sub.add_parser("keys")
    k.add_argument("--tables", default="out/d2/tables", help="layer 2 tables")
    k.add_argument("--d1tables", default="out/tables/hellfire", help="layer 1 tables (the inventory sizes)")
    k.add_argument("--objcurs", default="out/d2/data/inv", help="the converted inventory pictures")
    k.add_argument("--pictures", default="out/d2", help="where darkening\\inv\\*.dc6 go")
    k.add_argument("--rules", default=os.path.join(HERE, "..", "rules"))
    k.add_argument("--out", default="out/d2/mod")
    cq = sub.add_parser("cutquests")
    cq.add_argument("--tables", default="out/d2/tables", help="layer 2 tables")
    cq.add_argument("--d1tables", default="out/tables/hellfire", help="layer 1 tables (text and sounds)")
    cq.add_argument("--media", default="out/d2/media", help="the extracted sounds")
    cq.add_argument("--archives", nargs="*", default=[], help="Diablo I's archives, to check the areas")
    cq.add_argument("--transcripts", default="", help="the owner's sheet of the cut lines' words (file, words, source columns); it stays out of the repo, its words go only into out/")
    cq.add_argument("--rules", default=os.path.join(HERE, "..", "rules"))
    cq.add_argument("--out", default="out/d2/mod")
    el = sub.add_parser("elixirs")
    el.add_argument("--game", default="hellfire", choices=("diablo", "hellfire"))
    el.add_argument("--tables", default="out/d2/tables", help="layer 2 tables")
    el.add_argument("--d1tables", default="out/tables", help="layer 1 tables")
    el.add_argument("--rules", default=os.path.join(HERE, "..", "rules"))
    el.add_argument("--out", default="out/d2/mod")
    a = ap.parse_args()
    {"drops": cmd_drops, "trees": cmd_trees, "uniques": cmd_uniques, "books": cmd_books,
     "shrines": cmd_shrines, "elixirs": cmd_elixirs, "keys": cmd_keys,
     "cutquests": cmd_cutquests}[a.cmd](a)


if __name__ == "__main__":
    main()
