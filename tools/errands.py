"""The townspeople's errands (The Darkening 2's; docs/CUT_QUESTS.md): data/darkening/errands.txt, which says which of them the pack has and lists the things they may
ask for, read from the pack's own tables, and the names they have in the quest log. native/src/errands.h reads it."""
import os
import re

# by their order in rules/darkening/cut_quests.json, from 1
GROUPS = {"Errands": (2, 3, 4, 5, 10, 11), "Errands (2)": (1, 8, 14, 16)}
TITLES = {2: "Griswold's Caravan", 3: "For Griswold: %s", 4: "For Griswold: %s", 5: "For Griswold: %s", 10: "Wirt's List", 11: "Wirt's Bargain",
          1: "Gillian's Dream: %s", 8: "Pepin's Reagents", 14: "Slay %s", 16: "Adria's Reagents"}
# Gillian's beasts: Diablo's monster types (enums.h _monster_id) by family
FAMILIES = (("Zombie", "0-3"), ("Fallen One", "4-7 12-15"), ("Skeleton", "8-11 20-27"), ("Scavenger", "16-19"), ("Hidden", "28-33"), ("Goat Man", "34-37 42-45"),
            ("Winged Fiend", "38-41"), ("Acid Beast", "46-49"), ("Overlord", "52-55"), ("Magma Demon", "60-63"), ("Horned Demon", "64-67"), ("Storm Demon", "76-79"),
            ("Gargoyle", "81-84"), ("Balrog", "85-88"), ("Viper", "89-92"), ("Knight", "93-96"), ("Succubus", "101-104"), ("Mage", "105-107"))
# their things' looks as they fall: Diablo's own drops nearest to them
FALLS = {"drg": "darkening\\flp\\fbttledy", "dbh": "darkening\\flp\\fear", "dap": "darkening\\flp\\fbttleor"}
# what the caravan's list and Wirt's may hold beside bases: potions and scrolls that drop and are sold, no dearer than this
DEAREST = 1000
# the powers whose rolls the engine can raise (UserItemBestAffix), one number between its least and its most
POWERS = {"att", "dmg%", "str", "dex", "enr", "vit", "all-stats", "hp", "mana", "dur%", "res-fire", "res-ltng", "res-mag", "res-all"}


def build(out, strings, cut, read, write):
    groups = [n for g, n in GROUPS.items() if g in cut]
    if not groups:
        return None
    base = os.path.join(out, "patches", "base")
    rows, families, seen = [], [], set()
    for errand in sorted(n for g in groups for n in g):
        rows.append(["in", errand])
        if "%s" not in TITLES[errand]:
            strings["darkening:errand:%d" % errand] = TITLES[errand]
    for table, part in (("weapons", "w"), ("armor", "a")):
        head, recs = read(os.path.join(base, table + ".patch.txt"))
        for r in (dict(zip(head, r)) for r in recs):
            tiers = [r["normcode"], r["ubercode"], r["ultracode"]]
            if r["code"] not in tiers or len(set(tiers)) != 3 or not all(tiers) or len({t[1:] for t in tiers}) != 1:
                continue
            name = strings.get(r["namestr"], r["name"])
            rows.append(["b", part, r["code"], r["level"] or 1, r["cost"] or 0, name])
            if r["code"] == tiers[0]:
                strings["darkening:errand:%d:%s" % (3 if part == "w" else 4, r["code"])] = TITLES[3] % name
    path = os.path.join(base, "misc.patch.txt")
    head, recs = read(path)
    if "Errands (2)" in cut:
        items = {r[0]: dict(zip(head, r)) for r in recs}
        brew = dict(items["d52"], code="dap", name="Adria's Potion", namestr="dap", cost="1000", invfile="darkening\\inv\\invd1_028")   # Diablo's unused picture 16
        recs.append([brew[c] for c in head])
        strings["dap"] = "Adria's Potion"
        strings["drg"] = "Vial of Reagents"   # what Diablo's unused picture shows
        for r in recs:
            if r[0] in FALLS:
                r[head.index("flippyfile")] = FALLS[r[0]]
            if r[0] in ("drg", "dbh"):
                for c in ("dropsound", "usesound"):
                    r[head.index(c)] = items["d19" if r[0] == "drg" else "d12"][c]
        write(path, head, recs)
        for name, types in FAMILIES:
            families.append(["f", "", types, 0, 0, name])
            strings["darkening:errand:1:" + name] = TITLES[1] % name
        source = open(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "native", "devilution", "Source", "monstdat.cpp"), encoding="latin-1").read()
        for name in re.findall(r'^\t\{\s*MT_\w+,\s*"([^"]+)"', source[source.index("UniqMonst[] = {"):], re.M):
            strings["darkening:errand:14:" + name] = TITLES[14] % name
    for r in (dict(zip(head, r)) for r in recs):
        name = strings.get(r["namestr"], r["name"])
        if r["type"] in ("hpot", "mpot", "rpot", "scro") and 0 < int(r["cost"] or 0) <= DEAREST and r["code"] != "dap" and "None" not in name and "Resurrect" not in name:
            rows.append(["m", "x" if name in seen else "", r["code"], r["level"] or 1, r["cost"], name])   # a second row of one name counts as the first, and is never drawn
            seen.add(name)
    for table, part in (("magicprefix", "p"), ("magicsuffix", "s")):
        head, recs = read(os.path.join(base, table + ".patch.txt"))
        for r in (dict(zip(head, r)) for r in recs):
            if r["mod1code"] not in POWERS or r["rare"] != "1" or "#" in r["Name"] or int(r["mod1min"]) >= int(r["mod1max"]) or int(r["mod1min"]) < 0:
                continue
            shown = r["Name"].split(":")[-1]
            rows.append(["a", part, r["Name"], r["level"], 0, shown])
            strings["darkening:errand:5:%s:%s" % (part, r["Name"])] = TITLES[5] % (("of " if part == "s" else "") + shown)
    rows += families   # last: an open errand keeps the place of what it wants in this list
    path = os.path.join(out, "data", "darkening", "errands.txt")
    with open(path, "w", newline="", encoding="latin-1") as f:
        f.writelines("\t".join(str(c) for c in r) + "\r\n" for r in rows)
    return "errands\t%d of the townspeople's errands, %d things they may ask for" % (sum(r[0] == "in" for r in rows), sum(r[0] != "in" for r in rows))
