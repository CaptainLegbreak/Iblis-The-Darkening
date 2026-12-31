"""The townspeople's errands (The Darkening 2's; docs/CUT_QUESTS.md): data/darkening/errands.txt, which says which of them the pack has and lists the things they may
ask for, read from the pack's own tables, and the names they have in the quest log. native/src/errands.h reads it."""
import os
import re

import dc6

# by their order in rules/darkening/cut_quests.json, from 1
GROUPS = {"Errands": (2, 3, 4, 5, 10, 11), "Errands (2)": (1, 8, 14, 16), "Errands (3)": (6, 9, 15), "Errands (4)": (12, 13, 17, 18), "Errands (5)": (7,)}
TITLES = {2: "Griswold's Caravan", 3: "For Griswold: %s", 4: "For Griswold: %s", 5: "For Griswold: %s", 10: "Wirt's List", 11: "Wirt's Bargain",
          1: "Gillian's Dream: %s", 8: "Pepin's Reagents", 14: "Slay %s", 16: "Adria's Reagents",
          6: "Iron Figurine: Level %s", 9: "Clearwater: Level %s", 15: "Wanderer's Key: Level %s",
          7: "The Villager's House", 12: "Wirt's Strange Book", 13: "The Lost Traveller: Level %s", 17: "Adria: %s", 18: "Strange Device: Level %s"}
# Gillian's beasts: Diablo's monster types (enums.h _monster_id) by family
FAMILIES = (("Zombie", "0-3"), ("Fallen One", "4-7 12-15"), ("Skeleton", "8-11 20-27"), ("Scavenger", "16-19"), ("Hidden", "28-33"), ("Goat Man", "34-37 42-45"),
            ("Winged Fiend", "38-41"), ("Acid Beast", "46-49"), ("Overlord", "52-55"), ("Magma Demon", "60-63"), ("Horned Demon", "64-67"), ("Storm Demon", "76-79"),
            ("Gargoyle", "81-84"), ("Balrog", "85-88"), ("Viper", "89-92"), ("Knight", "93-96"), ("Succubus", "101-104"), ("Mage", "105-107"))
# their things' looks as they fall: Diablo's own drops nearest to them
FALLS = {"drg": "darkening\\flp\\fbttledy", "dbh": "darkening\\flp\\fear", "dap": "darkening\\flp\\fbttleor",
         "dwf": "darkening\\flp\\fbttlewh", "dwc": "darkening\\flp\\fbttlebl"}
# Diablo's town palette, whose colours its item pictures are in
TOWN = ("data", "global", "darkening", "art", "pal", "levels_towndata_town.dat")
# and whose sounds they have
SOUNDS = {"drg": "d19", "dbh": "d12", "dif": "d12", "dwf": "d19", "dwc": "d19", "dwk": "d12", "dce": "d12", "dav": "d12"}
# the things of the later groups
LATER = {"dif": "Errands (3)", "dwf": "Errands (3)", "dwc": "Errands (3)", "dwk": "Errands (3)", "dce": "Errands (4)", "dav": "Errands (4)"}
# what the caravan's list and Wirt's may hold beside bases: potions and scrolls that drop and are sold, no dearer than this
DEAREST = 1000
# the powers whose rolls the engine can raise (UserItemBestAffix), one number between its least and its most
POWERS = {"att", "dmg%", "str", "dex", "enr", "vit", "all-stats", "hp", "mana", "dur%", "res-fire", "res-ltng", "res-mag", "res-all"}


def recolour(data, theirs, palette, how):
    """a picture in a palette of theirs, each colour taken to Diablo II's nearest to how(its brightness, 0 to 255)"""
    w, h, rows = dc6.read(data)[0][0][:3]
    colours = [(palette[3 * i + 2], palette[3 * i + 1], palette[3 * i]) for i in range(256)]
    bright = [max(theirs[3 * i:3 * i + 3]) for i in range(256)]

    def change(c):
        if not c:
            return c
        want = how(bright[c])
        return min(range(1, 255), key=lambda i: sum((a - b) ** 2 for a, b in zip(colours[i], want)))
    table = {c: change(c) for row in rows for c in row}
    return dc6.write([[(w, h, [[table[c] for c in row] for row in rows])]], offset=lambda w, h: (0, 0))


def build(out, strings, cut, read, write, art=None, palette=None, d2art=None):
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
                if "Errands (3)" in cut:
                    strings["darkening:errand:6:" + r["code"]] = TITLES[3] % name
    path = os.path.join(base, "misc.patch.txt")
    head, recs = read(path)
    if "Errands (2)" in cut:
        items = {r[0]: dict(zip(head, r)) for r in recs}
        brew = dict(items["d52"], code="dap", name="Adria's Potion", namestr="dap", cost="1000", invfile="darkening\\inv\\invd1_028")   # Diablo's unused picture 16
        recs.append([brew[c] for c in head])
        strings["dap"] = "Adria's Potion"
        strings["drg"] = "Vial of Reagents"   # what Diablo's unused picture shows
        for r in recs:
            if LATER.get(r[0], "Errands (2)") not in cut:
                continue
            if r[0] in FALLS:
                r[head.index("flippyfile")] = FALLS[r[0]]
            if r[0] in SOUNDS:
                for c in ("dropsound", "usesound"):
                    r[head.index(c)] = items[SOUNDS[r[0]]][c]
        inv = os.path.join(out, "data", "global", "items", "darkening", "errands")   # not with Diablo's own, which are taken to Diablo II's colours later
        flask = os.path.join(art or "", "data", "global", "items", "darkening", "inv", "invd1_064.dc6")
        if "Errands (3)" in cut and palette and art and os.path.exists(flask):
            os.makedirs(inv, exist_ok=True)
            # the full flask: Diablo's, in blues, to be told from an empty one
            with open(os.path.join(inv, "clearwater.dc6"), "wb") as f:
                f.write(recolour(open(flask, "rb").read(), open(os.path.join(art, *TOWN), "rb").read(), palette, lambda n: (n * 0.35, n * 0.75, min(255, n * 1.6))))
            next(r for r in recs if r[0] == "dwc")[head.index("invfile")] = "darkening\\errands\\clearwater"
            # the figurine: Diablo II's jade figurine, in iron (the player's own file)
            with open(os.path.join(inv, "iron_figurine.dc6"), "wb") as f:
                f.write(recolour(d2art("data\\global\\items\\invjbi.dc6"), palette, palette, lambda n: (n * 1.1, n * 1.12, n * 1.2)))
        if "Errands (3)" in cut:   # Diablo's unused pictures of the two are a gold amulet and a spearhead: Diablo II's figurine and key
            for r in recs:
                if r[0] == "dif":
                    r[head.index("invfile")], r[head.index("invheight")] = "darkening\\errands\\iron_figurine", "2"
                    r[head.index("flippyfile")] = "flpjbi"
                if r[0] == "dwk":
                    r[head.index("invfile")], r[head.index("invheight")] = "invkey", "1"
                    r[head.index("flippyfile")] = "flpkey"
        if "Errands (4)" in cut:
            book = dict(items["dce"], invwidth="2", invheight="2", invfile="darkening\\inv\\invd1_100", flippyfile="darkening\\flp\\fbook",
                        dropsound="darkening:flipbook", usesound="darkening:invbook")   # Diablo's spellbook, which the classes with trees have no other use for
            for code, name in (("dt1", "Strange Book"), ("dt2", "Wirt's Strange Book")):
                r = dict(book, code=code, name=name, namestr=code)
                if code == "dt2":   # read with a right click, as an elixir is drunk; the lines go up from the last
                    r.update({c: items["d57"][c] for c in ("useable", "type")})
                recs.append([r[c] for c in head])
                strings[code] = name if code == "dt1" else "Right-click to read: a skill point\nWirt's Strange Book"
            strings["darkening:errand:12"] = TITLES[12]
            for level in range(1, 16):
                strings["darkening:errand:12:L%d" % level] = "Crystal Eyepiece: Level %d" % level
                strings["darkening:errand:13:L%d" % level] = TITLES[13] % level
                strings["darkening:errand:18:L%d" % level] = TITLES[18] % level
            strings["darkening:errand:13:O"] = "The Axe: Show Ogden"
            strings["darkening:errand:13:B"] = "The Axe: A Balrog's Blood"
            strings["darkening:errand:18:S"] = "Adria: War Staff"
            apath = os.path.join(base, "uniqueitems.patch.txt")
            uh, ur = read(apath)
            axe = os.path.join(art or "", "data", "global", "items", "darkening", "inv", "invd1_168.dc6")
            for r in ur:
                if r[0] in ("Bloodsworn Axe", "Crystal-Bound Staff"):   # worn when they are won: Hell's Balrogs are met in the thirties
                    r[uh.index("lvl req")] = "30"
                if r[0] == "Bloodsworn Axe":   # and by whoever could wield the Traveller's Axe
                    for c, v in (("prop5", "ease"), ("min5", "-45"), ("max5", "-45")):
                        r[uh.index(c)] = v
                if r[0] == "Bloodsworn Axe" and palette and os.path.exists(axe):
                    os.makedirs(inv, exist_ok=True)
                    with open(os.path.join(inv, "bloodsworn.dc6"), "wb") as f:   # the same axe, in blood
                        f.write(recolour(open(axe, "rb").read(), open(os.path.join(art, *TOWN), "rb").read(), palette, lambda n: (min(255, n * 1.25), n * 0.25, n * 0.2)))
                    r[uh.index("invfile")] = "darkening\\errands\\bloodsworn"
            write(apath, uh, ur)
            opath = os.path.join(base, "objects.patch.txt")
            ohead, orows = read(opath)
            body = dict(zip(ohead, next(r for r in orows if r[ohead.index("Name")] == "darkening:slainhero")), Name="darkening:traveller", **{"description - not loaded": "Darkening slain traveller"}, OperateFn="0", PopulateFn="0", Selectable0="1", PreOperate="0")
            write(opath, ohead, orows + [[body[c] for c in ohead]])
            strings["darkening:traveller"] = "Slain Traveller"
        write(path, head, recs)
        for name, types in FAMILIES:
            families.append(["f", "", types, 0, 0, name])
            strings["darkening:errand:1:" + name] = TITLES[1] % name
        source = open(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "native", "devilution", "Source", "monstdat.cpp"), encoding="latin-1").read()
        for name in re.findall(r'^\t\{\s*MT_\w+,\s*"([^"]+)"', source[source.index("UniqMonst[] = {"):], re.M):
            strings["darkening:errand:14:" + name] = TITLES[14] % name
    if "Errands (5)" in cut:
        strings.update({"darkening:errand:7:D": "The Demon Slain: Tell Pepin", "darkening:ui:cut.house": "The sick villager's house", "darkening:ui:cut.out": "Out to town"})
    if "Errands (3)" in cut:
        for level in range(1, 16):
            for errand in (6, 9, 15):
                strings["darkening:errand:%d:L%d" % (errand, level)] = TITLES[errand] % level
            strings["darkening:errand:15:C%d" % level] = "Wanderer's Chest: Level %d" % level
        # Diablo's Purifying Spring and great chest under names of their own, so that they do only what the errands say
        path = os.path.join(base, "objects.patch.txt")
        ohead, orows = read(path)
        for name, like, shown in (("darkening:clearwater", "darkening:purifyingftn", "Pool of Clearwater"), ("darkening:wanderers_chest", "darkening:chest3", "Wanderer's Chest")):
            row = dict(zip(ohead, next(r for r in orows if r[ohead.index("Name")] == like)), Name=name, **{"description - not loaded": shown}, OperateFn="0", PopulateFn="0", Selectable0="1", PreOperate="0")
            orows.append([row[c] for c in ohead])
            strings[name] = shown
        write(path, ohead, orows)
    for r in (dict(zip(head, r)) for r in recs):
        name = strings.get(r["namestr"], r["name"])
        if r["type"] in ("hpot", "mpot", "rpot", "scro") and 0 < int(r["cost"] or 0) <= DEAREST and r["code"] != "dap" and "None" not in name and "Resurrect" not in name:
            rows.append(["m", "x" if name in seen else "", r["code"], r["level"] or 1, r["cost"], name])   # a second row of one name counts as the first, and is never drawn
            seen.add(name)
            if "Errands (4)" in cut and name.startswith("Scroll of "):
                strings["darkening:errand:17:" + name] = TITLES[17] % name.replace("Scroll of", "Scrolls of")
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
