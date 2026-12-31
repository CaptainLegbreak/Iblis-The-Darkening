#!/usr/bin/env python3
"""The Darkening's tables as an Iblis Engine mod folder (Iblis-Engine docs/MODDING.md; framework step D1 of
Iblis-Engine docs/DARKENING.md).

    python tools/engine_pack.py [--out out/engine/iblis-darkening] [--art out/pack/darkening]

Reads only the mod's own tables (mod/) and writes:

- manifest.json in the engine's schema, with the four classes;
- patches/base/<table>.patch.txt: the Darkening's rows, key column first, as rows the engine adds after Diablo
  II's (every key is checked to be new; magicprefix's names that Diablo II already uses get a "darkening:" key,
  with the shown name in the strings);
- strings/darkening.json: the mod's strings by key;
- data/darkening/: the mod's own tables (towners, quests, shops ...) and the excel/*.darkening.txt columns, for
  the engine's Darkening behaviours, unread by the engine for now;
- deferred.txt: the rows left out for now and why: each waits on a framework step (a behaviour the engine does
  not have yet, or the Diablo I art modes).

With --art, the converted art and sound already built into a pack by tools/build.py are copied over as well
(the player's own files; never committed). With --art, --d2-pal and --d2-data (the player's Diablo II folder) too,
Diablo I's monsters go in: their whole-sprite art, monstats, monstats2 and monai rows (tools/monster_pack.py).

--layer base (the default) builds version 1.0, Diablo I and Hellfire as they were (docs/DECISIONS.md, "The base build"):
without the skills the Darkening designed, the spells Diablo never let a player learn, the Uber bosses and the cut
quests; --layer full builds everything, for version 2.0.
--classes diablo2 (with the base layer) builds 1.0 with the four classes as Diablo II classes (docs/CLASS_TREES.md): their
skill trees with every spell in them, skill points, Diablo II's combat, experience and mana; no spellbooks.
"""
import argparse
import csv
import json
import re
import os
import shutil
import struct
import sys
import tempfile

import item_looks
import monster_fades

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.join(HERE, "..")

# key column of each table the engine patches (Iblis-Engine docs/MODDING.md, "Tables")
KEYS = {
    "playerclass": "Player Class", "charstats": "class",
    "weapons": "code", "armor": "code", "misc": "code",
    "magicprefix": "Name", "magicsuffix": "Name", "automagic": "Name",
    "uniqueitems": "index", "sounds": "Sound", "treasureclassex": "Treasure Class", "itemtypes": "Code",
}
# tables held back, with the framework step each waits on (Iblis-Engine docs/DARKENING.md)
HELD = {
    "levels": "D3/D4: places outside the acts and the Diablo I tile layer (Act and Id are filled by the engine)",
    "objects": "D3/D9: Diablo I objects need their behaviours and whole-sprite art",
    "monstats": "D2/D7: whole-sprite monsters and Diablo I's AI (no monstats2 rows yet)",
    "monsounds": "D2/D7: with the monsters",
    "missiles": "D7: Diablo I's missile behaviours",
    "skills": "D7: Diablo I's spells as named behaviours",
    "skilldesc": "D7: with the skills",
}
# Diablo II's stock classes the four are voiced as, and drawn as when the pack has no art
# the classes' own sounds, as the rows named with these before their base's (Iblis-Engine soundPrefix): Diablo's voice
# lines and footsteps (voice_rows)
VOICE = {"Warrior": "d1war", "Rogue": "d1rog", "Sorcerer": "d1sor", "Monk": "d1mon"}
# the share of a spell's mana each class pays (Hellfire 1.01's GetManaAmount: the Sorcerer half, the Rogue and the Monk
# three quarters; Iblis-Engine 0312 "spellManaPercent"; tools/d1_spell_mana.py has the spells' own costs)
SPELL_MANA_PERCENT = {"Sorcerer": 50, "Rogue": 75, "Monk": 75}
BASE = {"Warrior": ("barbarian", "BA"), "Rogue": ("amazon", "AM"), "Sorcerer": ("sorceress", "SO"),
        "Monk": ("assassin", "AI")}


# version 1.0, the base build (docs/DECISIONS.md, "The base build", owner 2026-12-06): what it leaves out of the full pack.
# Skills: every skill the Darkening designed (skills.darkening.txt kind new, inspired, monster, restored) and the
# spells Diablo I and Hellfire never let a player learn; monsters: the Uber bosses; tables: the cut quests
BASE_NEVER_LEARNED = {"Rage", "Etherealize", "Doom Serpents", "Blood Boil", "Blood Ritual", "Invisibility"}
BASE_LEAVES_TABLES = ("cut_quests.txt", "cut_quest_speech.txt")
# places: the Anvil of Fury on its own, with a portal from the Rogue Encampment (framework step D4's test); in Diablo it
# is part of a Caves level (its quest, step D8). The way in is Old Tristram's red portal there, open from the start.
BASE_LEAVES_PLACES = ("anvil",)

# --classes diablo2 (docs/CLASS_TREES.md): every spell is a class's (owner, 2026-12-22: "I don't feel like doing spellbook
# skills lets allocate those spells to classes"), on the page, row and column mod/excel/skilldesc.d2.txt gives it, else
# mod/excel/skilldesc.txt's. What no class has: Hellfire's Search book (Search is the Monk's), Blood Boil (the Warrior's
# Rage is the same spell) and the cut Invisibility (the Rogue's is its own row)
TREES_LEAVE = {"Search Spell", "Blood Boil", "Invisibility"}
# the skill tabs, pages 1 to 3 (owner, 2026-12-25, to the trees of docs/CLASS_TREES.md, "Three trees each"; Blood Crown's
# tab says Crown, as the whole name doesn't fit it and a second line isn't centred)
TREE_NAMES = {"Warrior": ("Arms", "Bulwark", "Crown"), "Rogue": ("Traps", "Marksman", "Shadows"),
              "Sorcerer": ("Fire", "Storm", "Lore"), "Monk": ("Fists", "Prayer", "Shrines")}

# the spellbooks (misc codes d72-d75, four level tiers): an item type of their own, always magic, whose suffix is the
# spell the book carries ("Book of Firebolt"), as a property the book only names (item_singleskill: a book in the
# backpack gives nothing); reading it is the book.use behaviour
BOOKS = ("d72", "d73", "d74", "d75")
BOOK_TYPE = "dbok"
# Hellfire's runes: items that are Diablo II scrolls of their rune spell (books.txt ScrollSkill), so carrying them puts
# the spell in the skill list with their count, and each cast (Iblis-Engine's native scroll skills) uses one up
RUNE_TYPE = "drun"
RUNES = {"Rune of Fire": "Rune of Fire", "Rune of Lightning": "Rune of Light", "Greater Rune of Fire": "Rune of Immolation",
         "Greater Rune of Lightning": "Rune of Nova", "Rune of Stone": "Rune of Stone"}


def book_suffixes(a, excel, strings, report, packed, d2_itemtypes, teach=None):
    """Version 1.0's spellbooks: the itemtypes row, the misc rows' type and name, a magicsuffix row a book spell
    (mod/darkening/books.txt: the dungeon level a book of it can drop from, normal difficulty). teach: the skills a book
    may teach, when not every packed one (--classes diablo2: a tree's spell takes skill points, never a book)."""
    lines = [l.split("\t") for l in d2_itemtypes.split("\r\n") if l]
    head, book = lines[0], next(l for l in lines[1:] if len(l) > 1 and l[1] == "book")
    row = dict(zip(head, book + [""] * (len(head) - len(book))))
    row.update({"ItemType": "Darkening Spellbook", "Code": BOOK_TYPE, "Equiv1": "misc", "Equiv2": "", "Magic": "1",
                "Rare": "0", "Normal": "0", "Repair": "0", "Body": "0", "Throwable": "0", "Reload": "0",
                "ReEquip": "0", "AutoStack": "0", "Beltable": "0", "MaxSock1": "0", "MaxSock25": "0",
                "MaxSock40": "0", "TreasureClass": "0", "Rarity": "1", "StaffMods": "", "CostFormula": "0",
                "Class": "", "StorePage": "misc"})
    scro = next(l for l in lines[1:] if len(l) > 1 and l[1] == "scro")
    rune = dict(zip(head, scro + [""] * (len(head) - len(scro))))
    # beltable as Hellfire's (1 x 1 and usable: DevilutionX CanBePlacedOnBelt), read from the belt (0440; owner, 2026-12-18)
    rune.update({"ItemType": "Darkening Rune", "Code": RUNE_TYPE, "Equiv1": "scro", "Equiv2": "", "Beltable": "1"})
    cols = ["Code"] + [h for h in head if h != "Code" and h.strip() and (row.get(h, "") != "" or rune.get(h, "") != "")]
    write(os.path.join(a.out, "patches", "base", "itemtypes.patch.txt"), cols,
          [[row.get(c, "") for c in cols], [rune.get(c, "") for c in cols]])
    # the books' own rows: the type, and the base name ("Book", the suffix names the spell)
    mh, mrows = read(os.path.join(a.out, "patches", "base", "misc.patch.txt"))
    # Diablo's scrolls of Identify and Town Portal read with a right click, as Diablo's UseInvItem reads them (the
    # identify cursor; the portal): Diablo II's own item spells for its scrolls (misc pSpell 1 and 2, as isc and tsc)
    # (owner, 2026-12-18: "scrolls dont work")
    if "pSpell" not in mh:
        mh = mh + ["pSpell"]
        mrows = [r + [""] * (len(mh) - len(r)) for r in mrows]
    for r in mrows:
        if r[mh.index("type")] == "scro" and r[mh.index("name")] in ("Scroll of Identify", "Scroll of Town Portal"):
            r[mh.index("pSpell")] = "1" if r[mh.index("name")] == "Scroll of Identify" else "2"
    runes = []
    for r in mrows:
        if r[0] in BOOKS:
            r[mh.index("type")] = BOOK_TYPE
            strings[r[mh.index("namestr")]] = "Book"
        spell = RUNES.get(r[mh.index("name")])
        if spell and "darkening:" + spell in packed:
            r[mh.index("type")] = RUNE_TYPE
            # its name, Diablo's (the namestr is the code, which no string had: the tooltip showed no name)
            strings[r[mh.index("namestr")]] = r[mh.index("name")]
            runes.append((r[0], r[mh.index("name")], spell))
    write(os.path.join(a.out, "patches", "base", "misc.patch.txt"), mh, mrows)
    # books.txt rows (keyed by Namco, which the game doesn't read): each rune item is a scroll of its spell; no
    # pSpell, so a right click on one does nothing and the spell is cast from the skill list
    # Diablo's scrolls of Identify and Town Portal first: they are Diablo II's (pSpell 1 and 2, its scroll skills).
    # A scroll's books row is found by its code when it is made and kept by number, so these come before the runes
    scrolls = [[r[0], "1", "0", "Scroll of Identify"] if r[mh.index("name")] == "Scroll of Identify" else
               [r[0], "2", "-1", "Scroll of Townportal"] for r in mrows
               if r[mh.index("type")] == "scro" and r[mh.index("name")] in ("Scroll of Identify", "Scroll of Town Portal")]
    write(os.path.join(a.out, "patches", "base", "books.patch.txt"),
          ["Namco", "Name", "Completed", "ScrollSpellCode", "pSpell", "SpellIcon", "ScrollSkill", "BaseCost", "CostPerCharge"],
          [["darkening scroll %s" % code, "unused", "1", code, pspell, icon, skill, "0", "0"]
           for code, pspell, icon, skill in scrolls] +
          [["darkening rune %s" % code, "unused", "1", code, "0", "-1", ("darkening:Scroll of " if teach is not None else "darkening:") + spell,
            "0", "0"] for code, _, spell in runes])
    report.append("runes\t%d of Hellfire's runes as scrolls of their spell (books.txt), item type %s" % (len(runes), RUNE_TYPE))
    sh, srows = read(os.path.join(a.out, "patches", "base", "magicsuffix.patch.txt"))
    for c in ("version", "spawnable", "rare", "level", "frequency", "group", "mod1code", "mod1param", "mod1min",
              "mod1max", "itype1"):   # columns blank in every other row were left out of the patch
        if c not in sh:
            sh = sh + [c]
            srows = [r + [""] for r in srows]
    bh, brows = read(os.path.join(a.mod, "darkening", "books.txt"))
    n, books = 0, []
    for b in brows:
        spell = b[bh.index("spell")]
        if "darkening:" + spell not in (packed if teach is None else teach) or not b[bh.index("fromLevel")]:
            continue
        key = "darkening:book:%s" % spell
        strings[key] = "of %s" % (b[bh.index("shown")] if "shown" in bh and b[bh.index("shown")] else
                                  SHOWN.get(spell, spell))
        r = dict.fromkeys(sh, "")
        r.update({"Name": key, "version": "100", "spawnable": "1", "rare": "0", "level": b[bh.index("fromLevel")],
                  "frequency": "1", "group": "1900", "mod1code": "skill", "mod1param": "darkening:" + spell,
                  "mod1min": "1", "mod1max": "1", "itype1": BOOK_TYPE})
        srows.append([r.get(c, "") for c in sh])
        n += 1
        books.append(key)
    write(os.path.join(a.out, "patches", "base", "magicsuffix.patch.txt"), sh, srows)
    # the books' suffixes too, in data/darkening/affix_keys.txt (a book whose spell has none is given without one)
    with open(os.path.join(a.out, "data", "darkening", "affix_keys.txt"), "a", encoding="latin-1", newline="") as fh:
        fh.write("".join("magicsuffix\t%s\t1\t%s\n" % (k, k) for k in books))
    report.append("books\t%d spells on Diablo's books (magicsuffix), item type %s" % (n, BOOK_TYPE))

# Diablo's spell icon colours (DevilutionX panels/spell_icons.cpp, SetSpellTrans): the icons are drawn through a table
# that turns their yellow, beige and orange into blue for a spell, beige for a scroll, orange for a staff's charges; a
# class skill is drawn as it is. Diablo's palette numbers (engine/palette.h)
PAL8_YELLOW, PAL16_BEIGE, PAL16_BLUE, PAL16_YELLOW, PAL16_ORANGE = 144, 160, 176, 192, 208
PAL16_GRAY = 240
SKILL_ICONS = "Spells\\DkSkillicon"   # the four classes' skill icon file, under data\\global\\ui\\
# the skills of no class as the four see them (Iblis-Engine 0438, art "sharedSkillIcons"): the shared file with Diablo II's
# frames for Attack and the scrolls and books of Identify and Town Portal made Diablo's (owner, 2026-12-18: "d1
# characters still use d2 skill icons")
SHARED_SKILL_ICONS = "Spells\\DkSharedSkillicon"
# Diablo II's IconCel (normal and pressed) -> Diablo's spelicon.cel icon (0-based) and how Diablo draws it: Attack is
# Diablo's "no spell" (DrawSpell: icon 27, RSPLTYPE_INVALID's greys); the scrolls and books as Diablo's scrolls of
# Identify and Town Portal (SpellITbl[SPL_IDENTIFY], [SPL_TOWN], RSPLTYPE_SCROLL)
SHARED_ICON_FRAMES = {2: (26, "invalid"), 14: (4, "scroll"), 18: (6, "scroll")}


def spell_trans(kind):
    t = list(range(256))
    t[255] = 0
    if kind == "invalid":   # Devilution control.cpp SetSpellTrans RSPLTYPE_INVALID: greys, each run's last black
        t[PAL8_YELLOW], t[PAL8_YELLOW + 1], t[PAL8_YELLOW + 2] = PAL16_GRAY + 1, PAL16_GRAY + 3, PAL16_GRAY + 5
        for k in range(15):
            for src in (PAL16_BEIGE, PAL16_YELLOW, PAL16_ORANGE):
                t[src + k] = PAL16_GRAY + k
        for src in (PAL16_BEIGE, PAL16_YELLOW, PAL16_ORANGE):
            t[src + 15] = 0
        return t
    to = {"spell": PAL16_BLUE, "scroll": PAL16_BEIGE, "charges": PAL16_ORANGE}.get(kind)
    if to is None:
        return t
    t[PAL8_YELLOW], t[PAL8_YELLOW + 1], t[PAL8_YELLOW + 2] = to + 1, to + 3, to + 5
    for k in range(16):
        for src in (PAL16_BEIGE, PAL16_YELLOW, PAL16_ORANGE):
            if src != to:
                t[src + k] = to + k
    return t


# the AIs of his bosses whose rows have no boss flag (the Butcher's, the Skeleton King's, Diablo's, the Arch-Lich's)
BOSS_AIS = ("d1skelking", "d1cleaver", "d1diablo", "d1archlich", "NpcStationary")
PASSIVES = ("Succubus' Kiss", "Backstab", "Steady Aim", "Point Blank", "Weapon Master", "Arsenal", "Butcher's Reckoning", "Rout", "Iron Skin", "Oath of Service", "Bastion", "Staff Lore", "Enchantment", "Open Hand", "Staff Sweep")
OWN_SKILLS = ("Item Repair", "Trap Disarm", "Staff Recharge", "Search")
# book spells shown under another name (skills.darkening.txt "shown"): Hellfire's Search book is its own row
SHOWN = {"Search Spell": "Search"}
OWN_SKILL = {"Warrior": "Item Repair", "Rogue": "Trap Disarm", "Sorcerer": "Staff Recharge", "Monk": "Search"}


# Diablo's spellbook pages (DevilutionX panels/spell_book.cpp SpellPages): the first square of the first page is the
# class's own skill
SPELL_PAGES = [[None, "Firebolt", "Charged Bolt", "Holy Bolt", "Healing", "Heal Other", "Inferno"],
               ["Search Spell", "Fire Wall", "Telekinesis", "Lightning", "Town Portal", "Flash", "Stone Curse"],
               ["Phasing", "Mana Shield", "Elemental", "Fireball", "Flame Wave", "Chain Lightning", "Guardian"],
               ["Nova", "Golem", "Teleport", "Apocalypse", "Bone Spirit", "Blood Star", "Immolation"]]
# (the converted art is Diablo's four-tab book: Hellfire's fifth page held Lightning Wall, Immolation, Warp, Reflect,
# Berserk, Ring of Fire and Search; of those 1.0 has Immolation, in the square of Etherealize, which no one learns,
# and Search. Search is the Monk's own (the first square, Iblis-Engine "ownSkill") and, as in Hellfire, a book anyone of
# the four may read: the book's spell, its own row "Search Spell" (shown as "Search", costing Hellfire's mana), is in the
# square of Resurrect, which 1.0 doesn't have)


def spellbook_places(a, skh, skr, sdh, sdr, report):
    """Version 1.0's spellbook (Iblis-Engine "skillPanel": "spellbook" with Diablo's book art): each skill on its page
    and row of Diablo's book (SPELL_PAGES), the class's own in the first row of the first page (each class has only
    its own, so the four share it)."""
    names = {r[skh.index("skill")]: r[skh.index("skilldesc")] for r in skr}
    place = {names["darkening:" + n]: (1, 1) for n in OWN_SKILLS if "darkening:" + n in names
             and not any(n in p for p in SPELL_PAGES)}
    for page, spells in enumerate(SPELL_PAGES):
        for row, spell in enumerate(spells):
            if spell and "darkening:" + spell in names:
                place[names["darkening:" + spell]] = (page + 1, row + 1)
    for r in skr:   # Diablo's class skills cost no mana (their rows were copied from a Diablo II spell's)
        if r[skh.index("skill")][len("darkening:"):] in OWN_SKILLS:
            for c in ("mana", "minmana", "lvlmana"):
                if c in skh:
                    r[skh.index(c)] = "0"
    n = 0
    for r in sdr:
        p = place.get(r[sdh.index("skilldesc")])
        if p:
            r[sdh.index("SkillPage")], r[sdh.index("SkillRow")], r[sdh.index("SkillColumn")] = str(p[0]), str(p[1]), "1"
            n += 1
    report.append("spellbook\t%d skills placed on Diablo's book pages" % n)


def tree_places(a, skh, skr, sdh, sdr, report, strings):
    """--classes diablo2: each spell on its class's tree (page, row and column from mod/excel/skilldesc.d2.txt, else
    mod/excel/skilldesc.txt, from rules/darkening/classes.json), the scrolls' copies on none; and Diablo's
    class skills costing no mana, as in 1.0. Each one's description (mod/excel/skilldesc.d2.txt) and mana cost show as Diablo
    II's skills' do (Diablo II draws a description's lines from the last up)."""
    xh, xrows = read(os.path.join(a.mod, "excel", "skilldesc.d2.txt"))
    text = {r[0]: [t for t in r[1:3] if t] for r in xrows}
    mh, mrows = read(os.path.join(a.mod, "excel", "skilldesc.txt"))
    tree = {r[0]: [r[mh.index(c)] for c in ("SkillPage", "SkillRow", "SkillColumn")] for r in mrows}
    tree.update({r[0]: [r[xh.index(c)] for c in ("SkillPage", "SkillRow", "SkillColumn")] for r in xrows
                 if r[xh.index("charclass")]})
    cls = {r[skh.index("skilldesc")]: r[skh.index("charclass")] for r in skr}
    cells = {}
    for r in sdr:
        d = r[sdh.index("skilldesc")]
        name = d[len("darkening:"):]
        p = tree[d] if cls.get(d) else ["0", "0", "0"]
        if p[0] != "0":
            k = (cls.get(d, ""),) + tuple(p)
            if "" in p or k in cells:
                sys.exit("skill tree: %s has no square of its own (%s, taken by %s)" % (d, p, cells.get(k)))
            cells[k] = d
        for c, v in zip(("SkillPage", "SkillRow", "SkillColumn", "ListRow"), p + [p[0]]):
            r[sdh.index(c)] = v
        if p[0] != "0":
            key = "darkening:tree:%s:long" % name
            strings[key] = "\n".join(reversed(text[d]))
            r[sdh.index("str long")] = key
            if name in PASSIVES:   # none to cast
                pass
            elif name not in OWN_SKILLS:   # they cost none
                r[sdh.index("str mana")], r[sdh.index("descline1")] = "StrSkill3", "1"
    for r in sdr:   # what its ranks are for (spell_pack.POINT_STRENGTH)
        if r[sdh.index("skilldesc")] == "darkening:Trap Disarm":
            for c, v in (("descline1", "2"), ("desctexta1", "DarkeningPointStrength"), ("desctextb1", "StrSkill23"),
                         ("desccalca1", "15 + lvl * 5")):
                r[sdh.index(c)] = v
        if r[sdh.index("skilldesc")] == "darkening:Item Repair":   # spell_pack.TREE_EXTRA
            for c, v in (("descline1", "2"), ("desctexta1", "DarkeningSlowerWear"), ("desctextb1", "StrSkill23"), ("desccalca1", "dm12")):
                r[sdh.index(c)] = v
    for r in skr:
        if r[skh.index("skill")][len("darkening:"):] in OWN_SKILLS:
            for c in ("mana", "minmana", "lvlmana"):
                r[skh.index(c)] = "0"
    report.append("skill trees\t%s" % ", ".join("%s %d" % (c, sum(1 for k in cells if k[0] == c))
                                                 for c in sorted({k[0] for k in cells})))


def tree_pages(a, classes, skh, skr, sdh, sdr, report):
    """--classes diablo2: each class's skill tree pages (tools/tree_art.py), from the player's Diablo II, with a square a
    packed skill and an arrow a prerequisite; the manifest's "skillTree" art and "skillTreeClose"."""
    import dc6
    import tree_art
    from mpq import MPQ
    archs = [MPQ(os.path.join(a.d2_data, n)) for n in ("Patch_D2.mpq", "d2exp.mpq", "d2data.mpq")]

    def table(t):
        h, rows = read_text(read_first(archs, "data\\global\\excel\\%s.txt" % t).decode("latin-1"))
        return [dict(zip(h, r)) for r in rows]
    maker = tree_art.Maker(
        lambda c: dc6.read(read_first(archs, "data\\global\\ui\\spells\\skltree_%s_back.dc6" % c))[0],
        open(a.d2_pal, "rb").read(), table("skills"), table("skilldesc"))
    ph, prow = read(os.path.join(a.mod, "excel", "playerclass.txt"))
    codes = {r[ph.index("Player Class")]: r[ph.index("Code")] for r in prow}
    at = {r[sdh.index("skilldesc")]: tuple(int(r[sdh.index(c)] or 0) for c in ("SkillPage", "SkillRow", "SkillColumn"))
          for r in sdr}
    for c in classes:
        place = {}
        for r in skr:
            p = at.get(r[skh.index("skilldesc")])
            if p and p[0] and r[skh.index("charclass")] == codes[c["name"]]:
                place[r[skh.index("skill")]] = p
        pages = [(set(), []) for _ in range(3)]
        for r in skr:
            p = place.get(r[skh.index("skill")])
            if not p:
                continue
            pages[p[0] - 1][0].add(p[1:])
            for q in ("reqskill1", "reqskill2", "reqskill3"):
                q = place.get(r[skh.index(q)])
                if q and q[0] == p[0]:
                    pages[p[0] - 1][1].append((q[1:], p[1:]))
        frames, closes = maker.make(pages, c["name"])
        name = "DkTree" + c["name"]
        with open(os.path.join(a.out, "data", "global", "ui", "Spells", name + ".dc6"), "wb") as fh:
            fh.write(dc6.write([frames], offset=lambda w, h: (0, 0)))
        c["art"]["skillTree"] = "Spells\\" + name
        c["skillTreeClose"] = closes
    report.append("skill tree pages\t%d classes', from Diablo II's own stone" % len(classes))


def read_scrolls_targeted(a):
    """The scroll skills of books.patch.txt (no pSpell, a ScrollSkill) that wait for a click when read (Iblis-Engine 0440):
    every rune (Hellfire's UseItem readies each for the targeting cursor), and the scroll of a spell Diablo targets"""
    bh, brows = read(os.path.join(a.out, "patches", "base", "books.patch.txt"))
    sh, srows = read(os.path.join(a.mod, "excel", "skills.darkening.txt"))
    targeted = {r[0] for r in srows if r[sh.index("d1Targeted")].strip().lower() == "true"}
    out = []
    for r in brows:
        skill = r[bh.index("ScrollSkill")]
        if r[bh.index("pSpell")] != "0" or not skill.startswith("darkening:"):
            continue
        if r[bh.index("Namco")].startswith("darkening rune ") or (skill.startswith("darkening:Scroll of ")
                                                               and skill[len("darkening:Scroll of "):] in targeted):
            out.append(skill)
    return sorted(set(out))


def spell_icons(a, excel, art_root, mtable, skh, skr, sdh, sdr, report, new_rows=()):
    """Version 1.0's skill icons: the Darkening's skills belong to no class, so Diablo II draws them from its shared
    Spells\\Skillicon.dc6. The pack's own copy holds Diablo II's frames (from the player's d2data.mpq) and then Diablo's
    spell icons (data\\spelicon.cel, 56 x 56, made 48 x 48) in the colours Diablo draws them in (spell_trans: a book
    spell blue, a scroll's beige, a class skill as it is), in Diablo's town palette taken to Diablo II's (mtable), each
    twice (normal and pressed); each skill's IconCel names its icon (skills.darkening.txt d1Icon). A scroll skill gets
    its own skilldesc row, its spell's with the scroll's icon."""
    import dc6
    import emblems
    from mpq import MPQ
    d2 = dc6.read(MPQ(os.path.join(a.d2_data, "d2data.mpq")).read("data\\global\\ui\\spells\\Skillicon.dc6"))[0]
    d1 = dc6.read(open(os.path.join(art_root, "data", "spelicon.dc6"), "rb").read())[0]
    d1s = dc6.read(open(os.path.join(art_root, "data", "spelli2.dc6"), "rb").read())[0]
    frames = [(f[0], f[1], f[2]) for f in d2]
    def resize(w, h, rows, nw, nh):
        return [[rows[y * h // nh][x * w // nw] for x in range(nw)] for y in range(nh)]
    small = [(37, 38, resize(f[0], f[1], f[2], 37, 38)) for f in d2]   # the book's icons, numbered as these
    base = len(frames)
    made = {}

    def cel(icon, kind):
        if (icon, kind) not in made:
            w, h, rows = emblems.draw(icon, d1[emblems.BLANK]) if icon in emblems.EMBLEMS else d1[icon][:3]
            t = spell_trans(kind)
            out = [[None if rows[y * h // 48][x * w // 48] is None else mtable[t[rows[y * h // 48][x * w // 48]]]
                    for x in range(48)] for y in range(48)]
            made[(icon, kind)] = len(frames)
            frames.extend([(48, 48, out), (48, 48, out)])
            sw, sh_, srows = emblems.draw(icon, d1s[emblems.BLANK]) if icon in emblems.EMBLEMS else \
                d1s[icon][:3] if icon < len(d1s) else (w, h, rows)
            sout = [[None if v is None else mtable[t[v]] for v in row] for row in resize(sw, sh_, srows, 37, 38)]
            small.extend([(37, 38, sout), (37, 38, sout)])
        return made[(icon, kind)]
    ih, irows = read(os.path.join(excel, "skills.darkening.txt"))
    info = {"darkening:" + r[ih.index("skill")]: r for r in irows}
    descs = {r[sdh.index("skilldesc")]: r for r in sdr}
    n, extra = 0, []
    for r in skr:
        name = r[skh.index("skill")]
        scroll = name.startswith("darkening:Scroll of ")
        i = info.get(name.replace("darkening:Scroll of ", "darkening:"))
        own = name[len("darkening:"):] in emblems.EMBLEMS   # drawn in tools/emblems.py
        if name == "darkening:Unseen":
            i = info["darkening:Invisibility"]   # Diablo's icon for the cut spell
        if not (own and name in new_rows) and (not i or not (own or i[ih.index("d1Icon")].strip())):
            continue
        if scroll or r[skh.index("scroll")] == "1":
            kind = "scroll"
        elif name[len("darkening:"):] in ("Item Repair", "Trap Disarm", "Staff Recharge", "Search"):
            kind = "skill"   # the classes' own, drawn as they are
        else:
            kind = "spell"
        d = descs.get(r[skh.index("skilldesc")])
        if d is None:
            continue
        if scroll:
            d = list(d)
            d[sdh.index("skilldesc")] = name
            r[skh.index("skilldesc")] = name
            extra.append(d)
        d[sdh.index("IconCel")] = str(cel(name[len("darkening:"):] if own else int(i[ih.index("d1Icon")]), kind))
        n += 1
    sdr.extend(extra)
    out = os.path.join(a.out, "data", "global", "ui", "Spells")
    os.makedirs(out, exist_ok=True)
    data = dc6.write([frames], offset=lambda w, h: (0, 0))
    # Diablo's book for the spellbook panel (manifest art "spellBook", "spellBookTabs", "spellBookIcons"), in Diablo
    # II's palette
    book = os.path.join(a.out, "data", "global", "ui", "Darkening")
    os.makedirs(book, exist_ok=True)
    # and Diablo's character sheet with its attribute buttons (manifest "characterPanel": "diablo", art "charSheet",
    # "charButtons"; Iblis-Engine 0068)
    for src, name in (("spellbk", "SpellBook"), ("spellbkb", "SpellBookTabs"), ("char", "CharSheet"),
                      ("charbut", "CharButtons")):
        fr = [(f[0], f[1], [[None if v is None else mtable[v] for v in row] for row in f[2]])
              for f in dc6.read(open(os.path.join(art_root, "data", src + ".dc6"), "rb").read())[0]]
        with open(os.path.join(book, name + ".dc6"), "wb") as fh:
            fh.write(dc6.write([fr], offset=lambda w, h: (0, 0)))
    # Diablo's control panel for the Darkening's places (manifest "uiArt" "controlPanel", "controlBulbs"; Iblis-Engine
    # 0078): panel8.cel with its full flasks, and p8bulbs.cel, the empty ones; panel8bu.cel, its buttons held down
    # ("controlButtons", Iblis-Engine 0083)
    for src, name in (("panel8", "ControlPanel"), ("p8bulbs", "ControlBulbs"), ("panel8bu", "ControlButtons")):
        fr = [(f[0], f[1], [[None if v is None else mtable[v] for v in row] for row in f[2]])
              for f in dc6.read(open(os.path.join(art_root, "ctrlpan", src + ".dc6"), "rb").read())[0]]
        with open(os.path.join(book, name + ".dc6"), "wb") as fh:
            fh.write(dc6.write([fr], offset=lambda w, h: (0, 0)))
    # Diablo's quest box (manifest "uiArt" "questTextBox", "questTextFont", "questTextFontTable"; Iblis-Engine 0131):
    # TextBox.CEL and MedTextS.CEL, and the font's table
    # A font's frames keep their own height above the line (the art's y offset: the CEL's empty rows were cut off, so
    # without it each letter sat on its own bottom row and the line went up and down); x stays 0, as the engine
    # places each letter by its advance
    for src, name in (("textbox", "QuestTextBox"), ("medtexts", "QuestFont")):
        font = name == "QuestFont"
        fr = [(f[0], f[1], [[None if v is None else mtable[v] for v in row] for row in f[2]]) + ((0, f[4]) if font else (0, 0))
              for f in dc6.read(open(os.path.join(art_root, "data", src + ".dc6"), "rb").read())[0]]
        with open(os.path.join(book, name + ".dc6"), "wb") as fh:
            fh.write(dc6.write([fr]))
    # Diablo's spell list's hover frames (class art "skillPickerFrames"; Iblis-Engine 0349; control.cpp DrawSpellList):
    # spelicon.cel's SPLICONLAST + 1 to + 4 (scroll, charges, skill, spell; SPLICONLAST 52 in Hellfire's, 43 in
    # Diablo's), made 48 x 48 as the icons are (spell_icons)
    icons = dc6.read(open(os.path.join(art_root, "data", "spelicon.dc6"), "rb").read())[0]
    last = 52 if len(icons) > 56 else 43
    fr = []
    for f in icons[last:last + 4]:
        w, h, rows = f[0], f[1], f[2]
        fr.append((48, 48, [[None if rows[y * h // 48][x * w // 48] is None else mtable[rows[y * h // 48][x * w // 48]]
                             for x in range(48)] for y in range(48)]))
    with open(os.path.join(book, "SpellPickerFrames.dc6"), "wb") as fh:
        fh.write(dc6.write([fr], offset=lambda w, h: (0, 0)))
    # Hellfire's Cathedral Map (manifest "uiArt" "pictureDoom"; Iblis-Engine 0347; doom.cpp doom_load_graphics):
    # Items\Map\MapZtown.CEL, shown over the view when the map is used
    doom = os.path.join(art_root, "items", "map", "mapztown.dc6")
    if os.path.exists(doom):
        fr = [(f[0], f[1], [[None if v is None else mtable[v] for v in row] for row in f[2]])
              for f in dc6.read(open(doom, "rb").read())[0]]
        with open(os.path.join(book, "MapOfDoom.dc6"), "wb") as fh:
            fh.write(dc6.write([fr], offset=lambda w, h: (0, 0)))
    os.makedirs(os.path.join(a.out, "data", "darkening", "tables"), exist_ok=True)
    with open(os.path.join(a.out, "data", "darkening", "tables", "quest_font.txt"), "w", encoding="latin-1", newline="") as fh:
        fh.write(quest_font_table())
    # Diablo's quest log (manifest "uiArt" "questLog", "questLogPent", "questLogFont", "questLogFontGold",
    # "questLogFontTable"; Iblis-Engine 0139): Quest.CEL, PentSpn2.CEL and SmalText.CEL, white and in Diablo's gold
    # (control.cpp PrintChar's gold: its greys, from PAL16_GRAY, made PAL16_YELLOW's), and the small font's table
    # Diablo's store box (manifest "uiArt" "storeBox", "storeFontBlue", "storeFontRed"; Iblis-Engine 0153), TextBox2.CEL,
    # with its lists' slider ("storeSlider", TextSlid.CEL; Iblis-Engine 0180),
    # and SmalText.CEL in PrintChar's blue (its greys made PAL16_BLUE's, the brightest PAL16_BLUE + 15) and red (made
    # PAL16_RED's)
    for src, name, gold in (("data/quest", "QuestLog", False), ("data/pentspn2", "QuestPent", False),
                            ("ctrlpan/smaltext", "SmallFont", False), ("ctrlpan/smaltext", "SmallFontGold", True),
                            ("ctrlpan/smaltext", "SmallFontBlue", "blue"), ("ctrlpan/smaltext", "SmallFontRed", "red"),
                            ("data/textbox2", "StoreBox", False), ("data/textslid", "StoreSlider", False)):
        def colour(v):
            if gold is True and v >= 240:
                v = 207 if v >= 254 else v - 240 + 194
            elif gold == "blue" and v >= 240:
                v = 191 if v > 253 else v - 240 + 178
            elif gold == "red" and v >= 240:
                v = v - 240 + 224
            return mtable[v]
        font = src == "ctrlpan/smaltext"   # a font keeps its letters' height above the line (as QuestFont above)
        fr = [(f[0], f[1], [[None if v is None else colour(v) for v in row] for row in f[2]]) + ((0, f[4]) if font else (0, 0))
              for f in dc6.read(open(os.path.join(art_root, *src.split("/")) + ".dc6", "rb").read())[0]]
        with open(os.path.join(book, name + ".dc6"), "wb") as fh:
            fh.write(dc6.write([fr]))
    with open(os.path.join(a.out, "data", "darkening", "tables", "quest_log_font.txt"), "w", encoding="latin-1", newline="") as fh:
        fh.write(quest_log_font_table())
    # Diablo's inventory panels, as tools/classic_inventory.py cut them, and the classic layout with each row's panel
    # pointed at them (manifest "uiArt" "inventoryTable"; Iblis-Engine 0087)
    panels = {"inv": "Inventory", "inv_rog": "InventoryRogue", "inv_sor": "InventorySorcerer"}
    for src, name in panels.items():
        fr = [(f[0], f[1], [[None if v is None else mtable[v] for v in row] for row in f[2]])
              for f in dc6.read(open(os.path.join(art_root, "data", "inv", "classic", src + ".dc6"), "rb").read())[0]]
        with open(os.path.join(book, name + ".dc6"), "wb") as fh:
            fh.write(dc6.write([fr], offset=lambda w, h: (0, 0)))
    rows = open(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "mod", "darkening", "inventory_classic.txt"),
                encoding="latin-1").read().split("\n")
    for src, name in panels.items():
        rows = [r.replace("data\\inv\\classic\\" + src, "Darkening\\" + name) if r.endswith("data\\inv\\classic\\" + src) else r
                for r in rows]
    tables = os.path.join(a.out, "data", "darkening", "tables")
    os.makedirs(tables, exist_ok=True)
    # Diablo's item list (AllItemsList, Hellfire) to the Darkening's bases, for the native drop (darkening.drop,
    # docs/AUDIT.md 3.3 step 3): each base's d1Index in its side table, and its code
    with open(os.path.join(a.out, "data", "darkening", "item_rows.txt"), "w", encoding="latin-1", newline="") as fh:
        fh.write(item_rows(BOOKS if a.classes == "diablo2" else ()))
    with open(os.path.join(tables, "inventory_ui.txt"), "w", encoding="latin-1", newline="") as fh:
        fh.write("\n".join(rows))
    with open(os.path.join(book, "SpellBookIcons.dc6"), "wb") as fh:
        fh.write(dc6.write([small], offset=lambda w, h: (0, 0)))
    # the shared file, and the classes' own (manifest "skillIcons"): Diablo II draws a mod class's skills from its
    # class file, which falls back to its base class's (the Barbarian's for the Warrior) without one
    for name in ("Skillicon.dc6", SKILL_ICONS.split("\\")[-1] + ".dc6"):
        with open(os.path.join(out, name), "wb") as fh:
            fh.write(data)
    shared = list(frames)
    for d2_frame, (icon, kind) in SHARED_ICON_FRAMES.items():
        w, h, rows = d1[icon][0], d1[icon][1], d1[icon][2]
        t = spell_trans(kind)
        f = (48, 48, [[None if rows[y * h // 48][x * w // 48] is None else mtable[t[rows[y * h // 48][x * w // 48]]]
                       for x in range(48)] for y in range(48)])
        shared[d2_frame] = shared[d2_frame + 1] = f
    with open(os.path.join(out, SHARED_SKILL_ICONS.split("\\")[-1] + ".dc6"), "wb") as fh:
        fh.write(dc6.write([shared], offset=lambda w, h: (0, 0)))
    report.append("icons\t%d skills drawn with Diablo's spell icons in its colours (Spells\\Skillicon.dc6: %d of Diablo "
                  "II's frames, then %d)" % (n, base, len(frames) - base))


def read(path):
    with open(path, encoding="utf-8", newline="") as f:
        r = csv.reader(f, delimiter="\t")
        head = next(r)
        return head, [row + [""] * (len(head) - len(row)) for row in r]


def read_text(text):
    r = csv.reader(text.splitlines(), delimiter="\t")
    head = next(r)
    return head, [row for row in r if row and row[0]]


def read_first(archs, name):
    """the file from the first archive that has it, in the game's order (Patch_D2.mpq, d2exp.mpq, d2data.mpq)"""
    for arch in archs:
        try:
            return arch.read(name)
        except KeyError:
            pass
    raise KeyError(name)


# the Darkening's item stats (itemstatcost.txt rows after 1.14d's 358), each read by the engine by its name:
# item_classlessskills (Iblis-Engine 0321), levels more to every skill of no class: Diablo's spells (Angel's and
# Arch-Angel's, SPLLVLADD); item_halfmissiledamage (0321), half a missile's damage (Diablo's "of thieves" and the
# Empyrean Band, ABSHALFTRAP, as Hellfire has it: every missile, not only a trap's). Row 360 is D2R's
# skill_missile_damage_scale, which the engine reads by number (0196): it is kept here, unused, so 361 is free.
ITEM_STATS = [
    {"Stat": "item_classlessskills", "ID": "359", "Signed": "1", "Send Bits": "8", "fCallback": "1",
     "1.09-Save Bits": "3", "1.09-Save Add": "0", "Save Bits": "3", "Save Add": "0", "descpriority": "157",
     "descfunc": "1", "descval": "1", "descstrpos": "darkening_spelllevels", "descstrneg": "darkening_spelllevels",
     "*eol": "0"},
    {"Stat": "skill_missile_damage_scale", "ID": "360", "Signed": "1", "Send Bits": "16", "*eol": "0"},
    {"Stat": "item_halfmissiledamage", "ID": "361", "Send Bits": "2", "1.09-Save Bits": "1", "1.09-Save Add": "0",
     "Save Bits": "1", "Save Add": "0", "descpriority": "19", "descfunc": "3", "descval": "0",
     "descstrpos": "darkening_halftrap", "descstrneg": "darkening_halftrap", "*eol": "0"},
    # item_classlessskillsdown (Iblis-Engine 0328): that many levels fewer, for the uniques with "-n to all spell
    # levels" (item_classlessskills saves no sign, and its save layout stays as Angel's items were saved with it)
    {"Stat": "item_classlessskillsdown", "ID": "362", "Send Bits": "8", "fCallback": "1",
     "1.09-Save Bits": "3", "1.09-Save Add": "0", "Save Bits": "3", "Save Add": "0", "descpriority": "157",
     "descfunc": "19", "descval": "1", "descstrpos": "darkening_spelllevelsdown",
     "descstrneg": "darkening_spelllevelsdown", "*eol": "0"},
    # item_d1jesters and item_d1devastation (Hellfire's IPL_JESTERS and IPL_DEVASTATION; Iblis-Engine 0359's
    # HitAttackerStat reads them for a Diablo class's blow, darkening_spells.cpp BlowDamage): a blow's damage times a
    # random 0 to 600 % (Jester's), triple damage at the value's percent chance ("of devastation", 5)
    {"Stat": "item_d1jesters", "ID": "363", "Send Bits": "2", "1.09-Save Bits": "1", "1.09-Save Add": "0",
     "Save Bits": "1", "Save Add": "0", "descpriority": "19", "descfunc": "3", "descval": "0",
     "descstrpos": "darkening_jesters", "descstrneg": "darkening_jesters", "*eol": "0"},
    {"Stat": "item_d1devastation", "ID": "364", "Send Bits": "8", "1.09-Save Bits": "7", "1.09-Save Add": "0",
     "Save Bits": "7", "Save Add": "0", "descpriority": "19", "descfunc": "3", "descval": "0",
     "descstrpos": "darkening_devastation", "descstrneg": "darkening_devastation", "*eol": "0"},
    # item_d1reflect (Hellfire's Reflect, wReflections): the blows it still turns; the spell adds its level times the
    # character level (Iblis-Engine 0379's SkillAddStat), each monster blow on him spends one (darkening_spells.cpp
    # ReflectBlow). Kept in the character's save, as Hellfire keeps wReflections (2026-12-15): saved, 16 bits (65535 at
    # most, Reflect's own cap); Iblis-Engine 0392 sends a stat of 255 or above no packet, so the client isn't told.
    {"Stat": "item_d1reflect", "ID": "368", "Saved": "1", "CSvBits": "16", "*eol": "0"},
    # item_d1peril (Hellfire's IPL_PERIL; Iblis-Engine 0360's HitAttackerLoseLife): a blow does double damage to the
    # monster, and its base damage to the player himself
    {"Stat": "item_d1peril", "ID": "365", "Send Bits": "2", "1.09-Save Bits": "1", "1.09-Save Add": "0",
     "Save Bits": "1", "Save Add": "0", "descpriority": "19", "descfunc": "3", "descval": "0",
     "descstrpos": "darkening_peril", "descstrneg": "darkening_peril", "*eol": "0"},
    # item_d1doppelganger (Hellfire's IPL_DOPPELGANGER; Iblis-Engine 0361's HitDefenderClone): at the value's percent
    # chance (10) a blow on a plain monster makes a copy of it. Diablo's item text names only the prefix's to-hit and
    # damage, so it shows no line of its own
    {"Stat": "item_d1doppelganger", "ID": "366", "Send Bits": "8", "1.09-Save Bits": "7", "1.09-Save Add": "0",
     "Save Bits": "7", "Save Add": "0", "*eol": "0"},
    # item_d1decay (Hellfire's IPL_DECAY; Iblis-Engine 0362's HitAttackerWeaponDecay): after each blow the weapon loses
    # the value (5) from its enhanced damage, and crumbles at -100 %. Diablo's line is "decaying +N% damage"; Diablo II
    # shows the enhanced damage on its own line, so this one says "decaying damage"
    {"Stat": "item_d1decay", "ID": "367", "Send Bits": "8", "1.09-Save Bits": "7", "1.09-Save Add": "0",
     "Save Bits": "7", "Save Add": "0", "descpriority": "19", "descfunc": "3", "descval": "0",
     "descstrpos": "darkening_decay", "descstrneg": "darkening_decay", "*eol": "0"},
    # item_d1acdemon and item_d1acundead (Hellfire's IPL_ACDEMON and IPL_ACUNDEAD; Iblis-Engine 0384 lets the hit
    # chance read them): a demon's melee blow on the wearer is rolled against 40 more armour, an undead's against 20
    # (monster.cpp MonsterAttackPlayer: fixed amounts, whatever the item's number; darkening_spells.cpp HitChance)
    {"Stat": "item_d1acdemon", "ID": "369", "Send Bits": "8", "1.09-Save Bits": "7", "1.09-Save Add": "0",
     "Save Bits": "7", "Save Add": "0", "descpriority": "19", "descfunc": "3", "descval": "0",
     "descstrpos": "darkening_acdemon", "descstrneg": "darkening_acdemon", "*eol": "0"},
    {"Stat": "item_d1acundead", "ID": "370", "Send Bits": "8", "1.09-Save Bits": "7", "1.09-Save Add": "0",
     "Save Bits": "7", "Save Add": "0", "descpriority": "19", "descfunc": "3", "descval": "0",
     "descstrpos": "darkening_acundead", "descstrneg": "darkening_acundead", "*eol": "0"},
    # Hellfire's ISPL_RNDARROWVEL, ISPL_MULT_ARROWS, ISPL_ALLRESZERO and IPL_ONEHAND, read by the engine by name
    # (Iblis-Engine 0387 the arrows' speed and count, 0388 resistances 0, 0389 a two-handed weapon in one hand)
    {"Stat": "item_d1rndarrowvel", "ID": "371", "Send Bits": "2", "1.09-Save Bits": "1", "1.09-Save Add": "0",
     "Save Bits": "1", "Save Add": "0", "descpriority": "19", "descfunc": "3", "descval": "0",
     "descstrpos": "darkening_rndarrowvel", "descstrneg": "darkening_rndarrowvel", "*eol": "0"},
    {"Stat": "item_d1multishot", "ID": "372", "Send Bits": "4", "1.09-Save Bits": "3", "1.09-Save Add": "0",
     "Save Bits": "3", "Save Add": "0", "descpriority": "19", "descfunc": "3", "descval": "0",
     "descstrpos": "darkening_multishot", "descstrneg": "darkening_multishot", "*eol": "0"},
    {"Stat": "item_d1allreszero", "ID": "373", "Send Bits": "2", "1.09-Save Bits": "1", "1.09-Save Add": "0",
     "Save Bits": "1", "Save Add": "0", "descpriority": "19", "descfunc": "3", "descval": "0",
     "descstrpos": "darkening_allreszero", "descstrneg": "darkening_allreszero", "*eol": "0"},
    {"Stat": "item_d1onehand", "ID": "374", "Send Bits": "2", "1.09-Save Bits": "1", "1.09-Save Add": "0",
     "Save Bits": "1", "Save Add": "0", "descpriority": "19", "descfunc": "3", "descval": "0",
     "descstrpos": "darkening_onehand", "descstrneg": "darkening_onehand", "*eol": "0"},
    # Hellfire's IPL_LIFETOMANA and IPL_MANATOLIFE (SaveItemPower: 40 % of the base life moved to mana, 50 % of the base
    # mana to life, Hellfire's fixed numbers), by Iblis-Engine 0390's stat op 14: the stat's value times the op base's
    # own base value in whole points, shifted by op param 1, added to the op stat in its 256ths, so n % is n x 512 / 100
    # (205 for 40 %, 256 for 50 %). Each power is three stats: its line of text with the percent, the gain and the loss
    # (negative). The row's number is the percent: Hellfire's 40 and 50, the Heirloom Constricting Ring's signature 20.
    {"Stat": "item_d1lifetomana", "ID": "375", "Send Bits": "8", "1.09-Save Bits": "7", "1.09-Save Add": "0",
     "Save Bits": "7", "Save Add": "0", "descpriority": "19", "descfunc": "19", "descval": "1",
     "descstrpos": "darkening_lifetomana", "descstrneg": "darkening_lifetomana", "*eol": "0"},
    {"Stat": "item_d1lifetomana_mana", "ID": "376", "Signed": "1", "Send Bits": "11", "1.09-Save Bits": "10",
     "1.09-Save Add": "512", "Save Bits": "10", "Save Add": "512", "op": "14", "op param": "1", "op base": "maxhp",
     "op stat1": "maxmana", "*eol": "0"},
    {"Stat": "item_d1lifetomana_life", "ID": "377", "Signed": "1", "Send Bits": "11", "1.09-Save Bits": "10",
     "1.09-Save Add": "512", "Save Bits": "10", "Save Add": "512", "op": "14", "op param": "1", "op base": "maxhp",
     "op stat1": "maxhp", "*eol": "0"},
    {"Stat": "item_d1manatolife", "ID": "378", "Send Bits": "8", "1.09-Save Bits": "7", "1.09-Save Add": "0",
     "Save Bits": "7", "Save Add": "0", "descpriority": "19", "descfunc": "19", "descval": "1",
     "descstrpos": "darkening_manatolife", "descstrneg": "darkening_manatolife", "*eol": "0"},
    {"Stat": "item_d1manatolife_life", "ID": "379", "Signed": "1", "Send Bits": "11", "1.09-Save Bits": "10",
     "1.09-Save Add": "512", "Save Bits": "10", "Save Add": "512", "op": "14", "op param": "1", "op base": "maxmana",
     "op stat1": "maxhp", "*eol": "0"},
    {"Stat": "item_d1manatolife_mana", "ID": "380", "Signed": "1", "Send Bits": "11", "1.09-Save Bits": "10",
     "1.09-Save Add": "512", "Save Bits": "10", "Save Add": "512", "op": "14", "op param": "1", "op base": "maxmana",
     "op stat1": "maxmana", "*eol": "0"},
]
# the three properties each transfer is made of (the unique rows name only the first; the pack adds the other two)
TRANSFERS = {"darkening:life-to-mana": ("darkening:life-to-mana-gain", "darkening:life-to-mana-loss"),
             "darkening:mana-to-life": ("darkening:mana-to-life-gain", "darkening:mana-to-life-loss")}


def transfer_parts(code, percent):
    """The three properties of a transfer of percent % (TRANSFERS): the text, the gain rounded and the loss cut, so
    40 % of a base life of 70 gives 28 mana and takes 28 life (Hellfire's 70 - 70 x 40 / 100)."""
    gain, loss = TRANSFERS[code]
    return [(code, percent), (gain, (percent * 512 + 50) // 100), (loss, -(percent * 512 // 100))]
PROPERTIES = [
    {"code": "darkening:spell-levels", "*done": "1", "func1": "1", "stat1": "item_classlessskills", "*eol": "0"},
    {"code": "darkening:half-trap-damage", "*done": "1", "func1": "1", "stat1": "item_halfmissiledamage", "*eol": "0"},
    {"code": "darkening:spell-levels-down", "*done": "1", "func1": "1", "stat1": "item_classlessskillsdown", "*eol": "0"},
    {"code": "darkening:jesters", "*done": "1", "func1": "1", "stat1": "item_d1jesters", "*eol": "0"},
    {"code": "darkening:devastation", "*done": "1", "func1": "1", "stat1": "item_d1devastation", "*eol": "0"},
    {"code": "darkening:peril", "*done": "1", "func1": "1", "stat1": "item_d1peril", "*eol": "0"},
    {"code": "darkening:doppelganger", "*done": "1", "func1": "1", "stat1": "item_d1doppelganger", "*eol": "0"},
    {"code": "darkening:decay", "*done": "1", "func1": "1", "stat1": "item_d1decay", "*eol": "0"},
    {"code": "darkening:ac-vs-demons", "*done": "1", "func1": "1", "stat1": "item_d1acdemon", "*eol": "0"},
    {"code": "darkening:ac-vs-undead", "*done": "1", "func1": "1", "stat1": "item_d1acundead", "*eol": "0"},
    {"code": "darkening:random-arrow-speed", "*done": "1", "func1": "1", "stat1": "item_d1rndarrowvel", "*eol": "0"},
    {"code": "darkening:multishot", "*done": "1", "func1": "1", "stat1": "item_d1multishot", "*eol": "0"},
    {"code": "darkening:zero-resistances", "*done": "1", "func1": "1", "stat1": "item_d1allreszero", "*eol": "0"},
    {"code": "darkening:one-handed", "*done": "1", "func1": "1", "stat1": "item_d1onehand", "*eol": "0"},
    {"code": "darkening:life-to-mana", "*done": "1", "func1": "1", "stat1": "item_d1lifetomana", "*eol": "0"},
    {"code": "darkening:life-to-mana-gain", "*done": "1", "func1": "1", "stat1": "item_d1lifetomana_mana", "*eol": "0"},
    {"code": "darkening:life-to-mana-loss", "*done": "1", "func1": "1", "stat1": "item_d1lifetomana_life", "*eol": "0"},
    {"code": "darkening:mana-to-life", "*done": "1", "func1": "1", "stat1": "item_d1manatolife", "*eol": "0"},
    {"code": "darkening:mana-to-life-gain", "*done": "1", "func1": "1", "stat1": "item_d1manatolife_life", "*eol": "0"},
    {"code": "darkening:mana-to-life-loss", "*done": "1", "func1": "1", "stat1": "item_d1manatolife_mana", "*eol": "0"},
]
# Diablo's words for them (Hellfire's item text: "spells are increased N levels", "absorbs half of trap damage")
STAT_STRINGS = {"darkening_jesters": "Random 0 - 500% damage", "darkening_devastation": "occasional triple damage",
                "darkening_peril": "2x dmg to monst, 1x to you", "darkening_decay": "decaying damage",
                "darkening_acdemon": "extra AC vs demons", "darkening_acundead": "extra AC vs undead",
                "darkening_rndarrowvel": "fires random speed arrows", "darkening_multishot": "multiple arrows per shot",
                "darkening_allreszero": "All Resistance equals 0", "darkening_onehand": "one handed sword",
                "darkening_lifetomana": "%d%% Health moved to Mana", "darkening_manatolife": "%d%% Mana moved to Health",
                "darkening_spelllevels": "to Spell Levels", "darkening_spelllevelsdown": "-%d to Spell Levels", "darkening_halftrap": "Absorbs Half of Trap Damage"}

# Diablo II's tables whose keys the Darkening's rows must not reuse, and their key column
D2_KEY_COLUMNS = {"playerclass": "Player Class", "charstats": "class", "weapons": "code", "armor": "code",
                  "misc": "code", "magicprefix": "Name", "magicsuffix": "Name", "automagic": "Name",
                  "uniqueitems": "index", "sounds": "Sound", "treasureclassex": "Treasure Class", "plrtype": "Name"}


# Diablo's items stay in Diablo's places (owner, 2026-12-16: "I do not want diablo 1 items to drop in diablo 2, be sold by
# d2 merchants, or for d1 affixes to be placed on d2 items. I want diablo 2 to function entirely as it normally does
# until you step into tristram"). The native code makes every Diablo item by its code, its affixes and its unique by name
# (darkening_native.cpp's drops, darkening_stores.cpp's stores), which never asks spawnable; Diablo II's own random
# picks all do: its level treasure classes (weap3, armo6, ...), its vendors, gambling, and its magic and rare affixes on
# any item. So every Diablo base and affix row is spawnable 0, and no Diablo II vendor stocks a Diablo base.
NATIVE_ONLY_TABLES = ("weapons", "armor", "misc", "magicprefix", "magicsuffix")


def native_only_items(out, report):
    for table in NATIVE_ONLY_TABLES:
        path = os.path.join(out, "patches", "base", table + ".patch.txt")
        if not os.path.isfile(path):
            continue
        head, rows = read(path)
        vendor = [i for i, c in enumerate(head) if re.fullmatch("(%s)(Magic)?(Min|Max)" % "|".join(VENDORS), c)]
        n = 0
        for r in rows:
            if "spawnable" in head and r[head.index("spawnable")] != "0":
                r[head.index("spawnable")] = "0"
                n += 1
            for i in vendor:
                r[i] = ""
        write(path, head, rows)
        report.append("%s\t%d of %d rows made spawnable 0 (Diablo's items made only by the native code)" % (table, n, len(rows)))


VENDORS = ("Charsi", "Gheed", "Akara", "Fara", "Lysander", "Drognan", "Hratli", "Alkor", "Ormus", "Elzix", "Asheara",
           "Cain", "Halbu", "Jamella", "Larzuk", "Malah", "Drehya")


def write(path, head, rows):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "w", encoding="utf-8", newline="") as f:
        w = csv.writer(f, delimiter="\t", lineterminator="\r\n")
        w.writerow(head)
        w.writerows(rows)


# Diablo's music as Diablo II songs (Iblis-Engine 0310): a sounds.txt row for each track a place plays, streamed and
# looped at the music volume as 1.14d's songs are (music_tristram's flags), and a soundenviron.txt row whose Song it is,
# with no ambience or events (Diablo has none), named by the places' "soundEnviron" (tools/d1_levels.py MUSIC)
MUSIC_SOUND = {"Volume": 110, "Group Size": 0, "Loop": 1, "Fade In": 125, "Fade Out": 125, "Defer Inst": 1,
               "Stop Inst": 0, "Duration": 0, "Compound": 0, "Reverb": 0, "Falloff": 0, "Cache": 0, "Async Only": 0,
               "Priority": 255, "Stream": 1, "Stereo": 1, "Tracking": 0, "Solo": 0, "Music Vol": 1, "Block 1": -1,
               "Block 2": -1, "Block 3": -1}
ENVIRON_HEAD = ["Handle", "Song", "Day Ambience", "Night Ambience", "Day Event", "Night Event", "Event Delay", "Indoors",
                "Material 1", "Material 2"]


def music_environs(out, art, places, report):
    environs = sorted({p["soundEnviron"] for p in places if p.get("soundEnviron")})
    if not environs:
        return
    path = os.path.join(out, "patches", "base", "sounds.patch.txt")
    with open(path, encoding="utf-8") as f:
        head = f.readline().rstrip("\r\n").split("\t")
    rows, env_rows = [], []
    for env in environs:
        track = env[len("darkening:music_"):]
        r = dict(MUSIC_SOUND, Sound="darkening:music_" + track, FileName="darkening\\music\\%s.wav" % track)
        # Stereo as the file is: Diablo's cathedral to hell tracks are mono, the others stereo, and a stream plays its
        # samples into a buffer of the row's channels
        for d in (("sfx", "darkening", "music"), ("darkening", "media", "music")):
            f = os.path.join(art or "", "data", "global", *d, track + ".wav")
            if art and os.path.exists(f):
                import wave
                with wave.open(f) as w:
                    r["Stereo"] = 1 if w.getnchannels() == 2 else 0
                break
        rows.append([str(r.get(c, "")) for c in head])
        town = track == "dtowne"
        env_rows.append([env, r["Sound"], 0, 0, 0, 0, 250, 0 if town else 1, 1 if town else 2, 0])
    with open(path, "a", encoding="utf-8", newline="") as f:
        csv.writer(f, delimiter="\t", lineterminator="\r\n").writerows(rows)
    write(os.path.join(out, "patches", "base", "soundenviron.patch.txt"), ENVIRON_HEAD, env_rows)
    report.append("music\t%d of Diablo's tracks as songs, each a sound environment the places name" % len(rows))


def voice_rows(out, d2_sounds, report):
    """The classes' own sounds (Iblis-Engine soundPrefix): for each of a class's base's sounds.txt rows (<base>_x, its
    voice: hurt, dying, its lines) and every footstep row (light, medium and heavy, walk and run, by floor), a row named
    with the class's prefix, in 1.14d's order (a group's takes and the footsteps' floors are the rows after the first).

    Diablo's lines go where Diablo has one for the event (mod/darkening/class_sounds.txt: rules/sounds.json "voices",
    devilution PlaySFX: 13 can't use yet, 14-16 no room, 27 not in town, 35 no mana, 69/69B hurt, 71 dying), its
    takes in turn over the row's takes; the rest are silent (Volume 0: Diablo II plays no row of no volume), as the
    owner chose (2026-12-01). The footsteps are Diablo's Walk1.wav, which Diablo 1.09 plays as a player walks
    (devilution player.cpp PM_DoWalk); Hellfire plays none (best judgement, 2026-12-10: Diablo's, as the voices)."""
    path = os.path.join(out, "patches", "base", "sounds.patch.txt")
    with open(path, encoding="utf-8") as f:
        head = f.readline().rstrip("\r\n").split("\t")
        own = {l.split("\t")[0]: l.rstrip("\r\n").split("\t") for l in f if l.strip()}
    dh, drows = read_text(d2_sounds)
    lines = {}
    for r in read(os.path.join(HERE, "..", "mod", "darkening", "class_sounds.txt"))[1]:
        lines[(r[0], r[1])] = [n for n in r[2].split(",") if n in own]
    walk = own.get("darkening:walk1")
    silent = own.get("darkening:blank") or walk
    rows, longest = [], 0
    for name, prefix in VOICE.items():
        base = BASE[name][0] + "_"
        cls = "darkening:" + name.lower()
        for r in drows:
            d = dict(zip(dh, r + [""] * (len(dh) - len(r))))
            sname = d["Sound"]
            if sname.startswith(base):
                x = sname[len(base):]
                event, take = (x.rsplit("_", 1) + ["1"])[:2] if x.rsplit("_", 1)[-1].isdigit() else (x, "1")
                takes = lines.get((cls, event), [])
                src = own[takes[(int(take) - 1) % len(takes)]] if takes else None
                new = prefix + "_" + x
            elif re.match(r"(light|medium|heavy)_(walk|run)_", sname):
                src, new = walk, prefix + "_" + sname
            else:
                continue
            row = {c: d.get(c, "") for c in head}
            row["Sound"] = new
            row["FileName"] = (src or silent)[head.index("FileName")]
            row["Volume"] = (src[head.index("Volume")] if src else "0")
            rows.append([row[c] for c in head])
            longest = max(longest, len(new))
    if longest > 31:
        sys.exit("a class sound's name is longer than Diablo II's 31 characters (%d)" % longest)
    with open(path, "a", encoding="utf-8", newline="") as f:
        csv.writer(f, delimiter="\t", lineterminator="\r\n").writerows(rows)
    heard = sum(1 for r in rows if r[head.index("Volume")] != "0")
    report.append("voices\t%d class sound rows (%d with Diablo's lines or footsteps, the rest silent)" % (len(rows), heard))


# --classes diablo2: the numbers on Diablo II's scale (owner, 2026-12-22: "Yes 1"; the 2026-11-30 plan, rules/monsters.json and
# rules/items.json): what 1.0's tools wrote over on 2026-12-07 and later (d1_monster_numbers.py, d1_item_numbers.py,
# d1_affix_numbers.py), kept in mod/excel/<table>.d2.txt as the row's number in the table, its name and the columns
STRENGTH_TABLES = ("monstats", "weapons", "armor", "misc", "magicprefix", "magicsuffix", "uniqueitems")


def strength_tables(mod, report):
    """A copy of mod/ with Diablo II's numbers in its tables; its path."""
    out = os.path.join(tempfile.mkdtemp(prefix="darkening-"), "mod")
    shutil.copytree(mod, out)
    for table in STRENGTH_TABLES:
        path = os.path.join(out, "excel", table + ".txt")
        rows = list(csv.reader(open(path, encoding="latin-1", newline=""), delimiter="\t", quoting=csv.QUOTE_NONE))
        over = list(csv.reader(open(os.path.join(mod, "excel", table + ".d2.txt"), encoding="latin-1", newline=""),
                               delimiter="\t", quoting=csv.QUOTE_NONE))
        at = [rows[0].index(c) for c in over[0][2:]]
        for o in over[1:]:
            r = rows[int(o[0])]
            if r[0] != o[1]:
                sys.exit("%s.d2.txt: row %s is %s, not %s" % (table, o[0], r[0], o[1]))
            r += [""] * (len(rows[0]) - len(r))
            for i, v in zip(at, o[2:]):
                r[i] = v
        with open(path, "w", encoding="latin-1", newline="") as f:
            f.write("\r\n".join("\t".join(r) for r in rows) + "\r\n")
        report.append("%s\t%d rows on Diablo II's scale (mod/excel/%s.d2.txt)" % (table, len(over) - 1, table))
    return out


# The shops of the classes as Diablo II classes (docs/CLASS_TREES.md; native/src/darkening_stores.cpp, Iblis-Engine 0290):
# the menu rows that open Diablo II's trade window, and the four traders' prices as Diablo II's Akara's (npc.txt, in
# 1024ths: he pays half an item's price), without her quest's discount; the most one pays is Diablo II's Act III's, as Old
# Tristram is the only town of a difficulty. The stash stands between Griswold and the fountain.
TRADE_STRINGS = {"darkening:ui:trade.trade": "Trade", "darkening:ui:trade.repair": "Trade and repair",
                 "darkening:ui:trade.gamble": "Gamble"}
TRADERS = ("town_smith", "town_healer", "town_witch", "town_pegboy")
TRADE_HEAD = ["npc", "buy mult", "sell mult", "rep mult", "max buy", "max buy (N)", "max buy (H)"]
STASH = {"id": "stash", "level": "Darkening - Old Tristram", "at": [134, 134], "object": "bank"}


def shops(out, strings, report):
    strings.update(TRADE_STRINGS)
    write(os.path.join(out, "patches", "base", "npc.patch.txt"), TRADE_HEAD,
          [["darkening:" + t, 512, 1024, 128, 15000, 25000, 25000] for t in TRADERS])
    path = os.path.join(out, "patches", "base", "monstats.patch.txt")
    head, rows = read(path)
    for r in rows:
        if r[head.index("Id")] in ["darkening:" + t for t in TRADERS]:
            r[head.index("inventory")] = "1"   # where the window's things are kept, as Diablo II's traders have
    write(path, head, rows)
    report.append("shops\tDiablo II's trade window for %d townspeople, a stash in Old Tristram" % len(TRADERS))


def class_items(mod, out, strings, d2_itemtypes, report):
    """The classes' own items (owner, 2026-12-22; mod/excel/classitems.d2.txt): an itemtypes row for each kind, a copy of the Diablo
    II kind it is of ("equiv"), only its class's and with skills of its class on it as Diablo II's class items have (StaffMods,
    Iblis-Engine 0291), and its bases, one a tier. The Monk's hand wraps are gloves whose mindam and maxdam are his bare
    hands' (Iblis-Engine 0288), with Diablo's armour and jewellery affixes, and Diablo II's own pictures, by name; the others'
    are Diablo's unused ones (rules/unused_art.json): the Warrior's flail 130, the Rogue's cloak 94, the Sorcerer's staff 125."""
    ch, crows = read(os.path.join(mod, "excel", "classitems.d2.txt"))
    crows = [dict(zip(ch, r)) for r in crows]
    base = os.path.join(out, "patches", "base")
    d2 = [l.split("\t") for l in d2_itemtypes.split("\r\n") if l]
    kinds2 = {l[1]: dict(zip(d2[0], l)) for l in d2[1:] if len(l) > 1}
    h, r = read(os.path.join(base, "itemtypes.patch.txt"))
    own = {c["type"]: c for c in reversed(crows)}
    h += [c for c in d2[0] if c.strip() and c not in h
          and (c in ("Class", "StaffMods") or any(kinds2[k["equiv"]].get(c) for k in own.values()))]
    r = [x + [""] * (len(h) - len(x)) for x in r]
    for code in dict.fromkeys(c["type"] for c in crows):
        c = own[code]
        t = dict(kinds2[c["equiv"]], ItemType=c["itemtype"], Code=code, Equiv1=c["equiv"], Equiv2="", Class=c["class"],
                 StaffMods=c["class"])
        r.append([t.get(k, "") for k in h])
    write(os.path.join(base, "itemtypes.patch.txt"), h, r)
    for table in ("armor", "weapons"):
        h, r = read(os.path.join(base, table + ".patch.txt"))
        mine = [c for c in crows if c["table"] == table]
        h += [c for c in ("mindam", "maxdam", "StrBonus", "DexBonus") if c not in h]
        r = [x + [""] * (len(h) - len(x)) for x in r]
        if table == "weapons":
            # what Strength and Dexterity add to a weapon's damage, as Diablo II's weapons have it; without it neither added any
            # (found 2026-12-23)
            for x in r:
                kind = x[h.index("alternateGfx")] if x[h.index("type")] == "swor" else x[h.index("type")]
                two = x[h.index("2handed")] == "1"
                x[h.index("StrBonus")], x[h.index("DexBonus")] = (
                    ("0", "100") if kind == "bow" else ("75", "75") if kind == "dgr"
                    else ("110", "0") if two and kind != "staf" else ("100", "0"))
        lower = {k.lower(): k for k in h}
        for c in mine:
            tier = [k["code"] for k in sorted((k for k in crows if k["type"] == c["type"]), key=lambda k: k["tier"])]
            d = dict(c, version="100", spawnable="0", namestr=c["code"], normcode=tier[0], ubercode=tier[1], ultracode=tier[2],
                     component="5" if table == "weapons" else "3" if c["equiv"] == "tors" else "16")
            d = {lower[k.lower()]: v for k, v in d.items() if k.lower() in lower}
            strings[c["code"]] = c["name"]
            r.append([d.get(k, "") for k in h])
        write(os.path.join(base, table + ".patch.txt"), h, r)
    # what a skill adds to such an item's price, as Diablo II's skills of the same level add (it was by Diablo's book levels)
    h, r = read(os.path.join(base, "skills.patch.txt"))
    level, mult, add = (h.index(c) for c in ("reqlevel", "cost mult", "cost add"))
    for x in r:
        if x[h.index("charclass")]:
            t = min(int(x[level] or 1) // 6, 5)
            x[mult], x[add] = str(256 + 128 * t), str((1000, 3000, 8000, 16000, 32000, 64000)[t])
    write(os.path.join(base, "skills.patch.txt"), h, r)
    for t in ("magicprefix", "magicsuffix"):
        h, r = read(os.path.join(base, t + ".patch.txt"))
        kinds = [h.index("itype%d" % n) for n in range(1, 8)]
        mods = [h.index("mod%dcode" % n) for n in range(1, 4) if "mod%dcode" % n in h]
        n = 0
        for x in r:
            # seven kinds are the most a row has: with body armour, Diablo's helms or the wraps could be left out, and a rare
            # the native code gave such a power lost the rest of its powers too (found 2026-12-23). "armo" is all armour
            if "tors" in [x[i] for i in kinds]:
                rest = [x[i] for i in kinds if x[i] and x[i] not in ("shld", "tors", "helm")]
                if "" not in [x[i] for i in kinds] or {"shld", "tors", "helm"} <= {x[i] for i in kinds}:
                    for i, k in zip(kinds, (["armo"] + rest + [""] * 7)[:7]):
                        x[i] = k
            # an item keeps up to +107 % durability when it is saved (item_maxdurability_percent's seven bits less 20)
            for i in mods:
                if x[i] == "dur%":
                    for j in (i + 1, i + 2):
                        x[j] = str(min(int(x[j]), 107))
            have = [x[i] for i in kinds]
            free = next((i for i in kinds if not x[i]), None)
            if free is not None and "armo" not in have and ("tors" in have or "ring" in have):
                x[free] = "dwrp"
                n += 1
        write(os.path.join(base, t + ".patch.txt"), h, r)
        report.append("%s\t%d affixes on hand wraps" % (t, n))
    # a Rogue's cloak holds one more trap point (the design's), as an automatic affix of Diablo II's: on every one but a unique
    for table, row in (("itemstatcost", TRAPS_STAT), ("properties", TRAPS_PROPERTY)):
        path = os.path.join(base, table + ".patch.txt")
        h, r = read(path)
        write(path, h, r + [[row.get(c, "") for c in h]])
    write(os.path.join(base, "automagic.patch.txt"), list(TRAPS_AFFIX), [list(TRAPS_AFFIX.values())])
    path = os.path.join(base, "armor.patch.txt")
    h, r = read(path)
    write(path, h + ["auto prefix"], [x + [TRAPS_AFFIX["group"] if x[h.index("type")] == "dclk" else ""] for x in r])
    strings["IblisUnarmedDamage"] = "Unarmed Damage:"   # the engine puts the numbers after a space
    # "(Monk Only)" under such an item (Iblis-Engine 0053 reads it from the class's own row)
    h, r = read(os.path.join(base, "charstats.patch.txt"))
    if "StrClassOnly" not in h:
        h, r = h + ["StrClassOnly"], [x + [""] for x in r]
    for x in r:
        key = "darkening:only:" + x[0].split(":")[-1].lower()
        x[h.index("StrClassOnly")] = key
        strings[key] = "(%s Only)" % x[0].split(":")[-1].capitalize()
    write(os.path.join(base, "charstats.patch.txt"), h, r)
    report.append("class items\t" + ", ".join(c["name"] for c in crows))


# Diablo II's people and beasts of the Rogue Encampment, where a game starts: once one has been seen the game draws an object with his code as him (the
# Purifying Spring was Warriv until 2026-12-30)
CAMP_TOKENS = {"WA", "PS", "RC", "CI", "GH", "DC", "RG", "CK", "CW"}

# Diablo's cut quests that are built (The Darkening 2's; native/src/darkening_quests.cpp finds each by its level), and those whose preview
# is with the owner: packed only with --preview-skills
CUT_QUESTS = ("Lair of the Worms", "The Butcher's Chamber", "Horazon's Sanctum", "Lights in the Wood", "Island of the Sunless Sea", "Shadowfang", "The Fallen Angel",
              "The Strange Map", "Tremain's Charge", "Errands", "Errands (2)", "Errands (3)", "Errands (4)", "Errands (5)", "The Wandering Trader")
CUT_QUESTS_WAITING = {"The Wandering Trader"}

# Diablo's set levels (enums.h _setlevels) as mod/excel/levels.txt names them
SET_LEVELS = {"King Leoric's Tomb": "set_level_1", "Chamber of Bone": "set_level_2", "Poisoned Water Supply": "set_level_4",
              "Lazarus' Lair": "set_level_5", "Lair of the Worms": "caves_1",
              "The Butcher's Chamber": "cathedral_3", "Horazon's Sanctum": "catacombs_4", "Horazon's Pit": "catacombs_4",
              "Horazon's Great Hall": "catacombs_4", "Underground Passage": "caves_3",
              "Forest's Edge": "caves_3", "Island of the Sunless Sea": "caves_4", "The River of Flame": "hell_2",
              "The Temple of the Damned": "hell_3", "The Sick Villager's House": "catacombs_4"}   # the cut quests': of dungeon levels 9, 3, 8, 11, 12, 14 and 15


def area_levels(mod, out, report):
    """The dungeons' area levels in Normal, Nightmare and Hell (mod/excel/levels.txt), which Diablo II gives a monster as its
    level in the last two. tools/d1_levels.py leaves them at 1: 1.0's monsters have their own (monstats noRatio)."""
    h, r = read(os.path.join(mod, "excel", "levels.txt"))
    cols = ["MonLvl%dEx" % n for n in (1, 2, 3)]
    level = {x[h.index("Name")]: [x[h.index(c)] for c in cols] for x in r}
    path, n = os.path.join(out, "patches", "base", "levels.patch.txt"), 0
    left = []
    h, r = read(path)
    for x in r:
        # "Darkening - Cathedral 1" here is "darkening:cathedral_1" there
        name = x[h.index("Name")]
        key = name.split(" - ")[-1]
        v = level.get("darkening:" + SET_LEVELS.get(key, key.lower().replace(" ", "_")))
        if v and all(c.isdigit() for c in v):
            for c, w in zip(cols, v):
                x[h.index(c)] = x[h.index(c.replace("Ex", ""))] = w
            n += 1
        else:
            left.append(name)
    if left not in ([], ["Darkening - Old Tristram"]):   # the town has no monsters
        sys.exit("levels: no area level for %s" % ", ".join(left))
    write(path, h, r)
    report.append("levels\t%d area levels on Diablo II's scale" % n)


# The uniques' effects that Diablo II's properties haven't (native/src/darkening_uniques.cpp, Iblis-Engine 0292): the stat holds
# which, and the manifest's "itemEffects" shows its text
EFFECT_STAT = {"Stat": "item_d1effect", "ID": "381", "Send Bits": "8", "1.09-Save Bits": "6", "1.09-Save Add": "0", "Save Bits": "6",
               "Save Add": "0", "descpriority": "20", "descfunc": "3", "descval": "0", "descstrpos": "DarkeningEffect1Text",
               "descstrneg": "DarkeningEffect1Text", "*eol": "0"}
# Horns of the Charger: how far past his target the Warrior's Horned Charge runs, in sub-tiles (Iblis-Engine 0604's ThroughStat)
THROUGH_STAT = {"Stat": "item_d1chargethrough", "ID": "388", "Signed": "1", "Send Bits": "6", "1.09-Save Bits": "5", "1.09-Save Add": "0",
                "Save Bits": "5", "Save Add": "0", "*eol": "0"}
THROUGH_PROPERTY = {"code": "darkening:charge-through", "*done": "1", "func1": "1", "stat1": "item_d1chargethrough", "*eol": "0"}
EFFECT_PROPERTY = {"code": "darkening:effect", "*done": "1", "func1": "1", "stat1": "item_d1effect", "*eol": "0"}


# more trap points for the Rogue (native/src/darkening_spells.cpp TrapPoint): her cloaks' one and Cutpurse's Mantle's two
TRAPS_STAT = {"Stat": "item_d1trappoints", "ID": "387", "Signed": "1", "Send Bits": "4", "1.09-Save Bits": "3", "1.09-Save Add": "0",
              "Save Bits": "3", "Save Add": "0", "descpriority": "21", "descfunc": "1", "descval": "1",
              "descstrpos": "darkening_trappoints", "descstrneg": "darkening_trappoints", "*eol": "0"}
TRAPS_PROPERTY = {"code": "darkening:trap-points", "*done": "1", "func1": "1", "stat1": "item_d1trappoints", "*eol": "0"}
TRAPS_AFFIX = {"Name": "darkening:trappers", "version": "100", "spawnable": "1", "rare": "1", "level": "1", "frequency": "1", "group": "900",
               "mod1code": "darkening:trap-points", "mod1param": "", "mod1min": "1", "mod1max": "1", "itype1": "dclk"}


def uniques(mod, out, strings, d2_properties, report):
    """mod/excel/uniques.d2.txt (owner, 2026-12-22): the uniques of Diablo's unused pictures, and new properties for Hellfire's 25 cut
    ones. A property is "code[parameter]:min-max", or ":a@b" for a skill's chance or charges and its level."""
    ch, crows = read(os.path.join(mod, "excel", "uniques.d2.txt"))
    base = os.path.join(out, "patches", "base")
    for table, row in (("itemstatcost", EFFECT_STAT), ("properties", EFFECT_PROPERTY),
                       ("itemstatcost", THROUGH_STAT), ("properties", THROUGH_PROPERTY)):
        path = os.path.join(base, table + ".patch.txt")
        h, r = read(path)
        write(path, h, r + [[row.get(c, "") for c in h]])
        if any(c not in h for c in row):
            sys.exit("%s: no column for %s" % (table, [c for c in row if c not in h]))
    path = os.path.join(base, "missiles.patch.txt")   # Bloodmail's second star: the first, without its missile.move behaviour
    h, r = read(path)
    write(path, h, r + [["d1s_bloodstar_second"] + x[1:] for x in r if x[0] == "d1s_bloodstar_bonespear"])
    known = set(d2_properties) | {x[0] for x in read(os.path.join(base, "properties.patch.txt"))[1]}
    skills = {x[0] for x in read(os.path.join(base, "skills.patch.txt"))[1]}
    bases = {}
    for t in ("weapons", "armor", "misc"):
        h, r = read(os.path.join(base, t + ".patch.txt"))
        bases.update((x[h.index("code")], {c: x[h.index(c)] for c in ("name", "flippyfile", "dropsound", "usesound") if c in h}) for x in r)
    path = os.path.join(base, "uniqueitems.patch.txt")
    h, r = read(path)
    plain = [c for c in h if not re.fullmatch(r"(prop|par|min|max)\d+", c)]
    slots = ["%s%d" % (c, n) for n in range(1, 13) for c in ("prop", "par", "min", "max")]
    rows = {x[0]: dict(zip(h, x)) for x in r}
    for c in (dict(zip(ch, x)) for x in crows):
        if c["new"] == "1":
            b, lvl = bases[c["code"]], int(c["level"])
            if c["index"] in rows:
                sys.exit("uniques.d2.txt: %s is there already" % c["index"])
            rows[c["index"]] = {"index": c["index"], "version": "100", "enabled": "1", "rarity": "1", "lvl": c["level"],
                                "lvl req": str(max(lvl - 8, 1)), "code": c["code"], "*type": b["name"], "cost mult": "5",
                                "cost add": str(lvl * 900), "flippyfile": b["flippyfile"], "dropsound": b.get("dropsound", ""),
                                "usesound": b.get("usesound", ""),
                                "invfile": "darkening\\inv\\invd1_%03d" % (int(c["picture"]) + 12) if c["picture"] else ""}
            strings[c["index"]] = c["index"]
        d = rows[c["index"]]
        if c["new"] != "1" and c["code"]:   # on a base as large as its picture
            d.update({"code": c["code"], "*type": bases[c["code"]]["name"], "lvl": c["level"], "lvl req": str(int(c["level"]) - 8)})
        for s in slots:
            d.pop(s, None)
        props = [p.strip() for p in c["properties"].split(";")]
        if c["effect"]:
            props.append("darkening:effect:" + c["effect"])
            strings["DarkeningEffect%sText" % c["effect"]] = c["text"].replace("\\n", "\n")
        if len(props) > 12:
            sys.exit("uniques.d2.txt: %s has more than twelve properties" % c["index"])
        for n, p in enumerate(props, 1):
            m = re.fullmatch(r"(.+?)(?:\[(.+)\])?:(-?\d+)(?:([-@])(\d+))?", p)
            code, par, lo, _, hi = m.groups() if m else ("",) * 5
            if code not in known or (par and par.startswith("darkening:") and par not in skills):
                sys.exit("uniques.d2.txt: %s: %s" % (c["index"], p))
            d.update({"prop%d" % n: code, "par%d" % n: par or "", "min%d" % n: lo, "max%d" % n: hi or lo})
    write(path, plain + slots, [[d.get(k, "") for k in plain + slots] for d in rows.values()])
    report.append("uniques\t%d new, %d of Hellfire's cut ones with effects (mod/excel/uniques.d2.txt)" % (
        sum(x[1] == "1" for x in crows), sum(x[1] != "1" for x in crows)))


def unique_pictures(mod, out, report):
    """Diablo's own picture for each unique that has one (mod/excel/uniqueitems.darkening.txt "uniqueinvfile"), which the pack never
    named until 2026-12-23: every unique looked as its base. One of another size than its base keeps the base's, as Diablo II
    takes an item's squares from its base."""
    import dc6
    base = os.path.join(out, "patches", "base")
    size = {}
    for t in ("weapons", "armor", "misc"):
        h, r = read(os.path.join(base, t + ".patch.txt"))
        size.update((x[h.index("code")], (x[h.index("invwidth")] or "1", x[h.index("invheight")] or "1")) for x in r)
    h, r = read(os.path.join(mod, "excel", "uniqueitems.darkening.txt"))
    own = {x[h.index("index")]: x[h.index("uniqueinvfile")] for x in r if len(x) > h.index("uniqueinvfile")}
    path = os.path.join(base, "uniqueitems.patch.txt")
    h, r = read(path)
    if "invfile" not in h:
        h, r = h + ["invfile"], [x + [""] for x in r]
    n, other = 0, []
    for x in r:
        f = own.get(x[0], "")
        p = os.path.join(out, "data", "global", "items", *f.split("\\")) + ".dc6"
        if not f or x[h.index("invfile")] or not os.path.exists(p):
            continue
        wide, high = dc6.read(open(p, "rb").read())[0][0][:2]
        if (str(wide // 28), str(high // 28)) == size.get(x[h.index("code")]):
            x[h.index("invfile")] = f
            n += 1
        else:
            other.append(x[0])
    write(path, h, r)
    report.append("unique pictures\t%d of Diablo's own; %d of another size than their base: %s" % (n, len(other), ", ".join(other)))


def strength_rows(mod, out):
    """data/darkening/strength.txt, which the native code's drops go by when it is there (native/src/strength.h): each
    base's code and level in its three tiers by Diablo's item index, each affix's and unique's level (by the pack's own
    keys), and the area level of each dungeon level in Normal, Nightmare and Hell."""
    excel, base, lines = os.path.join(mod, "excel"), os.path.join(out, "patches", "base"), []
    for t in ("weapons", "armor", "misc"):
        (h, r), (dh, dr) = read(os.path.join(excel, t + ".txt")), read(os.path.join(excel, t + ".darkening.txt"))
        for x, d in zip(r, dr):
            i = d[dh.index("d1Index")]
            tier = {"": 0, "Exceptional": 1, "Elite": 2}[d[dh.index("d1Tier")]] if "d1Tier" in dh else 0
            if i.isdigit() and x[h.index("code")] not in BOOKS:
                lines.append(("base", i, str(tier), x[h.index("code")], x[h.index("level")] or "1"))
    for t, kind in (("magicprefix", "prefix"), ("magicsuffix", "suffix")):
        h, r = read(os.path.join(base, t + ".patch.txt"))
        lines += [(kind, x[h.index("Name")], x[h.index("level")] or "1", x[h.index("rare")] or "0") for x in r]
    h, r = read(os.path.join(base, "uniqueitems.patch.txt"))
    lines += [("unique", x[h.index("index")], x[h.index("lvl")] or "1", x[h.index("code")]) for x in r]
    # those Diablo's own list hasn't, with Diablo's index of their base (the last of its name: the first of some, a club or a
    # buckler, is what a new character starts with, and never drops) or the kind of class item they are
    named = {}
    for t in ("weapons", "armor", "misc"):
        th, tr = read(os.path.join(excel, t + ".txt"))
        named.update((x[th.index("code")], x[th.index("name")]) for x in tr)
    last = {named[x[3]]: x[1] for x in lines if x[0] == "base"}
    at = {x[3]: last[named[x[3]]] for x in lines if x[0] == "base"}
    of = {x[0]: (x[h.index("lvl")], x[h.index("code")]) for x in r}
    lines += [("own", x[0]) + of[x[0]] + (x[3] or at[of[x[0]][1]],) for x in read(os.path.join(excel, "uniques.d2.txt"))[1]]
    h, r = read(os.path.join(excel, "classitems.d2.txt"))
    lines += [("class", x[h.index("type")], x[h.index("tier")], x[h.index("code")], x[h.index("level")], x[h.index("kind")])
              for x in r]
    (h, r), (dh, dr) = read(os.path.join(excel, "levels.txt")), read(os.path.join(excel, "levels.darkening.txt"))
    level = {x[0]: [x[h.index("MonLvl%dEx" % n)] for n in (1, 2, 3)] for x in r}
    for d in dr:
        n = d[dh.index("d1Level")]
        if n.isdigit() and n != "0" and not d[dh.index("d1SetLevel")] and all(level.get(d[0], [""])):
            lines.append(("area", n) + tuple(level[d[0]]))
    return "".join("\t".join(x) + "\n" for x in lines)


def item_rows(leave=()):
    """d1Index -> code, from mod/excel/weapons, armor and misc and their .darkening.txt side tables (row for row), as
    "d1Index\tcode" lines under a header. A base's first row is Diablo's own (its exceptional and elite tiers follow
    with the same d1Index and don't spawn in 1.0), so the first code of each d1Index is taken.
    leave: codes left out: Diablo's drop gives nothing for a base without a row (--classes diablo2's books)."""
    import csv
    excel = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "mod", "excel")
    lines, seen = ["d1Index\tcode"], set()
    for table in ("weapons", "armor", "misc"):
        rows = list(csv.reader(open(os.path.join(excel, table + ".txt"), encoding="latin-1"), delimiter="\t",
                               quoting=csv.QUOTE_NONE))
        side = list(csv.reader(open(os.path.join(excel, table + ".darkening.txt"), encoding="latin-1"), delimiter="\t",
                               quoting=csv.QUOTE_NONE))
        ci, di = rows[0].index("code"), side[0].index("d1Index")
        body = [r for r in rows[1:] if r and r[0]]
        side_body = [r for r in side[1:] if r and r[0]]
        if len(body) != len(side_body) or any(a[0] != b[0] for a, b in zip(body, side_body)):
            sys.exit("%s: its side table's rows don't follow its own" % table)
        for r, sr in zip(body, side_body):
            if len(sr) > di and sr[di].isdigit() and sr[di] not in seen and r[ci] not in leave:
                seen.add(sr[di])
                lines.append("%s\t%s" % (sr[di], r[ci]))
    return "\n".join(lines) + "\n"


# Diablo's quest box's font (Iblis-Engine 0131, "questTextFontTable"): for each character code, its MedTextS.CEL frame
# (from 1; 0 draws nothing) and how far the next starts, from Devilution's tables (native/LICENSE.md): control.cpp
# gbFontTransTbl, then minitext.cpp mfontframe and mfontkern, with DrawQText's 2 pixels between characters. A code
# the translation table maps to 0 is left out, as DrawQText leaves it out.
FONT_TRANS = ([0] + [1] * 31 + list(range(32, 127)) + [1]
              + [ord(c) for c in "CueaaaaceeeiiiAAEaAooouuyOUcLYPfaiounNao?"] + [1] * 4
              + [ord(c) for c in "!<>o+23'uP.,10>"] + [1] * 3 + [ord("?")]
              + [ord(c) for c in "AAAAAAACEEEEIIIIDNOOOOOX0UUUUYbBaaaaaaaceeeeiiiionooooo/0uuuuyby"])
MFONTFRAME = [0] * 33 + [37, 49, 38, 0, 39, 40, 47, 42, 43, 41, 45, 52, 44, 53, 55, 36, 27, 28, 29, 30, 31, 32, 33, 34, 35,
                         51, 50, 48, 46, 49, 54, 0] + list(range(1, 27)) + [42, 0, 43, 0, 0, 0] + list(range(1, 27)) \
    + [48, 0, 49, 0, 0]
MFONTKERN = [5, 15, 10, 13, 14, 10, 9, 13, 11, 5, 5, 11, 10, 16, 13, 16, 10, 15, 12, 10, 14, 17, 17, 22, 17, 16, 11, 5, 11,
             11, 11, 10, 11, 11, 11, 11, 15, 5, 10, 18, 15, 8, 6, 6, 7, 10, 9, 6, 10, 10, 5, 5, 5, 5, 11, 12]


# Diablo's small font (SmalText.CEL; Iblis-Engine 0139 "questLogFontTable"), from Devilution's control.cpp fontframe and
# fontkern, with PrintQLString's 1 pixel between characters, through the same gbFontTransTbl
FONTFRAME = [0] * 33 + [54, 44, 57, 58, 56, 55, 47, 40, 41, 59, 39, 50, 37, 51, 52, 36, 27, 28, 29, 30, 31, 32, 33, 34, 35,
                        48, 49, 60, 38, 61, 53, 62] + list(range(1, 27)) + [42, 63, 43, 64, 65, 0] + list(range(1, 27)) \
    + [40, 66, 41, 67, 0]
FONTKERN = [8, 10, 7, 9, 8, 7, 6, 8, 8, 3, 3, 8, 6, 11, 9, 10, 6, 9, 9, 6, 9, 11, 10, 13, 10, 11, 7, 5, 7, 7, 8, 7, 7, 7, 7,
            7, 10, 4, 5, 6, 3, 3, 4, 3, 6, 6, 3, 3, 3, 3, 3, 2, 7, 6, 3, 10, 10, 6, 6, 7, 4, 4, 9, 6, 6, 12, 3, 7]


def quest_log_font_table():
    assert len(FONTFRAME) == 128 and len(FONTKERN) == 68
    rows = ["code\tframe\tadvance"]
    for code in range(256):
        c = FONT_TRANS[code]
        if c:
            frame = FONTFRAME[c]
            rows.append("%d\t%d\t%d" % (code, frame, FONTKERN[frame] + 1))
    return "\r\n".join(rows) + "\r\n"


def quest_font_table():
    assert len(FONT_TRANS) == 256 and len(MFONTFRAME) == 128 and len(MFONTKERN) == 56
    rows = ["code\tframe\tadvance"]
    for code in range(256):
        c = FONT_TRANS[code]
        if c:
            frame = MFONTFRAME[c]
            rows.append("%d\t%d\t%d" % (code, frame, MFONTKERN[frame] + 2))
    return "\r\n".join(rows) + "\r\n"


def remap_dc6(path, table):
    """A DC6's pixels through table (256 bytes), in place: only the runs' colour bytes change."""
    import struct
    import player_sprites as ps_mod
    data = bytearray(open(path, "rb").read())
    nd, nf = struct.unpack_from("<2i", data, 16)
    for p in struct.unpack_from("<%dI" % (nd * nf), data, 24):
        ln = struct.unpack_from("<i", data, p + 28)[0]
        blk = bytearray(data[p:p + 32 + ln])
        ps_mod.remap_block(blk, table)
        data[p:p + 32 + ln] = blk
    open(path, "wb").write(bytes(data))


# Diablo II draws an item lying on the floor as the 17th frame of its drop animation (D2Common UNITS, an item's mode 3:
# frame 16 of 17; the drop, mode 5, plays the 17); Diablo's drop animations are as long as each item's (ItemAnimLs: 16
# for a potion, 13 for a ring or a sword), so with fewer than 17 frames the item at rest asked for a frame its file
# lacks and wasn't drawn (owner, 2026-12-14: "Items that drop also disappear on the floor, the item tag is there but
# the model is not").
ITEM_DROP_FRAMES = 17


def stretch_dc6(path, frames=ITEM_DROP_FRAMES):
    """A one-direction DC6 made `frames` frames long, in place: frame i is Diablo's frame round(i x (N - 1) / (frames
    - 1)), so the animation keeps its course and ends on Diablo's last frame, the item at rest. 1 when changed."""
    import struct
    data = open(path, "rb").read()
    head = data[:16]
    nd, nf = struct.unpack_from("<2i", data, 16)
    if nd != 1 or nf == frames or nf < 1:
        return 0
    ptrs = struct.unpack_from("<%dI" % nf, data, 24)
    blocks = []
    for p in ptrs:
        ln = struct.unpack_from("<i", data, p + 28)[0]
        blocks.append(data[p:p + 32 + ln + 3])   # header, pixels and the three terminator bytes
    pick = [blocks[round(i * (nf - 1) / (frames - 1))] for i in range(frames)]
    at = 24 + 4 * frames
    offsets = []
    for blk in pick:
        offsets.append(at)
        at += len(blk)
    out = bytearray(head + struct.pack("<2i", 1, frames) + struct.pack("<%dI" % frames, *offsets))
    for blk in pick:
        out += blk
    open(path, "wb").write(bytes(out))
    return 1


# the quests' uniques whose rewards the native code makes on the tables' own bases (darkening_quests.cpp)
QUEST_BASES = ("Heirloom Veil of Steel", "Heirloom Arkaine's Valor", "Griswold's Edge")


def normal_bases(head, rows):
    """Diablo's uniques on the base Diablo has (dXX), where the table gives the exceptional or elite one (eXX, fXX) of the
    Diablo II-strength tables: Diablo drops only its own bases, and the engine leaves a unique's powers off any base but
    its row's. Returns how many."""
    code, n = head.index("code"), 0
    for r in rows:
        if r[code][:1] in ("e", "f") and len(r[code]) == 3 and r[0] not in QUEST_BASES:
            r[code] = "d" + r[code][1:]
            n += 1
    return n


def star_maps(out, art_root, mtable, ui_art):
    """The Strange Map's pictures (items\\map\\mapz0000 to mapz0030, and mapzdoom), shown over the view as the Cathedral Map is"""
    import dc6
    for n in list(range(31)) + ["Doom"]:
        src = os.path.join(art_root, "items", "map", "mapzdoom.dc6" if n == "Doom" else "mapz%04d.dc6" % n)
        fr = [(f[0], f[1], [[None if v is None else mtable[v] for v in row] for row in f[2]]) for f in dc6.read(open(src, "rb").read())[0]]
        with open(os.path.join(out, "data", "global", "ui", "Darkening", "StarMap%s.dc6" % n), "wb") as fh:
            fh.write(dc6.write([fr], offset=lambda w, h: (0, 0)))
        ui_art["pictureMap%s" % n] = "Darkening\\StarMap%s" % n


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--mod", default=os.path.join(ROOT, "mod"))
    ap.add_argument("--out", default="out/engine/iblis-darkening")
    ap.add_argument("--art", help="a pack built by tools/build.py, to copy its art and sound from")
    ap.add_argument("--plrgfx", help="the pack's converted Diablo I player art (default: <art>/data/global/"
                    "darkening/art/plrgfx); with it the four are whole-sprite classes (tools/player_sprites.py)")
    ap.add_argument("--d2-pal", help="Diablo II's data/global/palette/act1/pal.dat (the player's own), to give the "
                    "whole-sprite classes Diablo II's colours")
    ap.add_argument("--native", help="the folder holding the Darkening's built native libraries (darkening.dll and "
                    "darkening_diablo.dll, native/README.md): copied into the mod with its manifest's \"native\"")
    ap.add_argument("--private", action="store_true", help="with --convert and --classes diablo2: the pictures the converter "
                    "doesn't make (Diablo II's art) stay in the pack, which is for the owner's own PC and never given out")
    ap.add_argument("--convert", help="the folder holding the built converter (darkening_convert.dll, convert/): the "
                    "pack for players, without the files mod/convert/recipe.txt makes from the player's own Diablo and "
                    "Hellfire archives at the first start (docs/CONVERTER.md); leave it out for the maintainers' full "
                    "pack, which tools/convert_recipe.py checks the recipe against")
    ap.add_argument("--d2-data", help="the player's Diablo II folder (its Patch_D2.mpq): Diablo II's monstats.txt and "
                    "monstats2.txt rows are the template for Diablo I's monsters (tools/monster_pack.py)")
    ap.add_argument("--layer", choices=("base", "full"), default="base",
                    help="base (the default): version 1.0, Diablo I and Hellfire as they were, nothing the Darkening "
                    "designed on top (docs/DECISIONS.md, 'The base build'); full: everything, for version 2.0")
    ap.add_argument("--classes", choices=("diablo", "diablo2"), default="diablo",
                    help="diablo (the default): 1.0's, spells from books alone; diablo2: the four as Diablo II classes, "
                    "with skill trees and points (docs/CLASS_TREES.md), on the base layer")
    ap.add_argument("--preview-skills", action="store_true",
                    help="with --classes diablo2: also the skills whose preview the owner hasn't approved (spell_pack.WAITING)")
    ap.add_argument("--d2-keys", help="JSON {table: [key column, [Diablo II keys]]} to check new keys against")
    a = ap.parse_args()
    trees = a.classes == "diablo2"
    cut = {q for q in CUT_QUESTS if trees and (a.preview_skills or q not in CUT_QUESTS_WAITING)}   # the cut quests in this pack
    if trees and a.layer != "base":
        ap.error("--classes diablo2 is for the base layer")
    if trees and a.convert and not a.private:
        ap.error("--classes diablo2 has no pack for players yet (--private: for the owner's own PC): convert/ doesn't make the tree pages (docs/CLASS_TREES.md)")
    old = json.load(open(os.path.join(a.mod, "manifest.json"), encoding="utf-8"))
    placeholders = {k: set(v) for k, v in old.get("engine_functions", {}).items()}
    charged_uniques = {}   # uniqueitems key -> the Darkening skills its charges name
    d2keys = {}
    if a.d2_keys:
        for t, (col, keys) in json.load(open(a.d2_keys, encoding="utf-8")).items():
            d2keys[t] = {k.lower() for k in keys if k}
    elif a.d2_data:
        # without --d2-keys, Diablo II's own keys come from the player's Patch_D2.mpq, so the check is never skipped
        # (without it, a Diablo affix named as one of Diablo II's would replace that row instead of adding one)
        from mpq import MPQ
        archs = [MPQ(os.path.join(a.d2_data, n)) for n in ("Patch_D2.mpq", "d2exp.mpq", "d2data.mpq")]
        for t, col in D2_KEY_COLUMNS.items():
            head, rows = read_text(read_first(archs, "data\\global\\excel\\%s.txt" % t).decode("latin-1"))
            d2keys[t] = {r[head.index(col)].lower() for r in rows if len(r) > head.index(col) and r[head.index(col)]}
    if os.path.isdir(a.out):
        shutil.rmtree(a.out)
    strings, deferred, report = {}, [], []
    if trees:
        a.mod = strength_tables(a.mod, report)
    # each Diablo affix the tables hold, by its name and which of that name it is (Diablo's "Fine" twice), and the
    # key its row has (a prefix whose name Diablo II uses gets a "darkening:" key): data/darkening/affix_keys.txt, for
    # the native drop and the stores. A deferred row isn't listed (the tables don't hold it)
    affix_keys = ["table\tname\tnth\tkey"]
    plrgfx = a.plrgfx or (a.art and os.path.join(a.art, "data", "global", "darkening", "art", "plrgfx"))
    sprites = bool(plrgfx and os.path.isdir(plrgfx))
    irules = json.load(open(os.path.join(ROOT, "rules", "items.json"), encoding="utf-8"))["bases"]
    weight = {n: i for i, k in enumerate(("light", "medium", "heavy")) for n in irules["armour_weight"][k]}

    # strings
    with open(os.path.join(a.mod, "darkening", "strings.txt"), encoding="utf-8", newline="") as f:
        for r in csv.DictReader(f, delimiter="\t"):
            strings[r["key"]] = r["text"].replace("\\n", "\n")
            if r["key"].startswith("darkening:text:"):
                # Diablo's own end mark for its scrolling text (minitext.cpp stops at '|'), not part of what is said
                strings[r["key"]] = strings[r["key"]].rstrip().rstrip("|").rstrip()

    excel = os.path.join(a.mod, "excel")
    for fn in sorted(os.listdir(excel)):
        table, ext = fn.split(".", 1)
        if ext != "txt":
            continue
        if table in HELD and not (table in ("monstats", "monsounds", "skills", "skilldesc", "objects") and a.d2_data
                                  and a.art and a.d2_pal):
            deferred.append("%s\t(all rows)\t%s" % (table, HELD[table]))
            continue
        if table in ("monstats", "monsounds", "skills", "skilldesc", "objects"):
            continue   # tools/monster_pack.py, tools/spell_pack.py and tools/object_pack.py, below
        if table not in KEYS:
            continue
        head, rows = read(os.path.join(excel, fn))
        if trees and table == "charstats":
            # the design's life and mana a point, on Diablo II's scale (docs/PIPELINE.md, "layer 2 (translate), classes")
            oh, orows = read(os.path.join(excel, "charstats.d2.txt"))
            for r in rows:
                o = next(x for x in orows if x[0] == r[0])
                for c, v in zip(oh[1:], o[1:]):
                    r[head.index(c)] = v
        if sprites and table == "weapons":
            item_looks.apply(table, head, rows)
        if sprites and table == "armor":
            # the body armour's weight picks the light, medium or heavy set
            dh, drows = read(os.path.join(excel, "armor.darkening.txt"))
            for r, d in zip(rows, drows):
                w = weight.get(d[dh.index("d1Name")])
                if r[head.index("type")] == "tors" and w is not None:
                    for col in ("Torso", "Legs", "rArm", "lArm", "rSPad", "lSPad"):
                        r[head.index(col)] = str(w)
            item_looks.apply(table, head, rows)
        key = KEYS[table]
        ki = head.index(key)
        out, seen = [], set()
        nth = {}
        for row in rows:
            row = list(row)
            if table in ("magicprefix", "magicsuffix"):
                nth[row[ki].lower()] = nth.get(row[ki].lower(), 0) + 1
                own = (row[ki], nth[row[ki].lower()])
            if table == "uniqueitems":
                # Hellfire's life and mana transfers: one property in the row, three in the pack (TRANSFERS), in
                # the row's first free property slots; the row's number is the percent
                for n in range(1, 13):
                    pc = "prop%d" % n
                    if pc in head and row[head.index(pc)] in TRANSFERS:
                        parts = transfer_parts(row[head.index(pc)], int(row[head.index("min%d" % n)] or 0))
                        free = [m for m in range(1, 13) if "prop%d" % m in head and not row[head.index("prop%d" % m)]]
                        for (code, value), m in zip(parts[1:], free):
                            row[head.index("prop%d" % m)] = code
                            row[head.index("par%d" % m)] = ""
                            row[head.index("min%d" % m)] = row[head.index("max%d" % m)] = str(value)
                        break
                # Diablo's "+n to all spell levels" is the Darkening's spell-levels property (Iblis-Engine 0321), and a
                # charged skill named by its Darkening skill resolves through Diablo II's skills linker once that
                # skill is packed: the rows naming a skill that isn't are taken out after the spells (below)
                for n in range(1, 13):
                    pc, qc = "prop%d" % n, "par%d" % n
                    if pc not in head or qc not in head:
                        continue
                    if row[head.index(qc)] == "darkening:spellbook" and row[head.index(pc)] == "skilltab":
                        lo, hi = int(row[head.index("min%d" % n)]), int(row[head.index("max%d" % n)])
                        row[head.index(pc)] = "darkening:spell-levels" if lo >= 0 else "darkening:spell-levels-down"
                        if lo < 0:   # Iblis-Engine 0328's own stat, as a count of levels
                            row[head.index("min%d" % n)], row[head.index("max%d" % n)] = str(-hi), str(-lo)
                        row[head.index(qc)] = ""
                    elif row[head.index(pc)] == "charged" and row[head.index(qc)].startswith("darkening:"):
                        charged_uniques.setdefault(row[ki], []).append(row[head.index(qc)])
                        row[head.index(qc)] = "\x00" + row[head.index(qc)]   # not a placeholder: checked below
            held = [head[i] for i, v in enumerate(row) if v in placeholders.get("%s.%s" % (table, head[i]), ())]
            if table == "uniqueitems":
                for n in range(1, 13):
                    qc = "par%d" % n
                    if qc in head and row[head.index(qc)].startswith("\x00"):
                        row[head.index(qc)] = row[head.index(qc)][1:]
            if held:
                deferred.append("%s\t%s\twaits on the engine's %s" % (
                    table, row[ki], ", ".join("%s (%s)" % (c, row[head.index(c)]) for c in held)))
                continue
            k = row[ki]
            if table == "magicprefix" and (k.lower() in d2keys.get(table, ()) or k.lower() in seen):
                shown = k
                n, k = 1, "darkening:" + shown
                while k.lower() in seen:
                    n += 1
                    k = "darkening:%s#%d" % (shown, n)
                strings[k] = strings.get(shown, shown)
                row[ki] = k
            if k.lower() in seen or k.lower() in d2keys.get(table, ()):
                sys.exit("%s: key %r is not new; the engine would change Diablo II's row instead of adding one"
                         % (table, k))
            seen.add(k.lower())
            if table in ("magicprefix", "magicsuffix"):
                affix_keys.append("%s\t%s\t%d\t%s" % (table, own[0], own[1], k))
            out.append([row[ki]] + [v for i, v in enumerate(row) if i != ki])
        if not out:
            report.append("%s\t0 rows (all deferred)" % table)
            continue
        ohead = [key] + [h for i, h in enumerate(head) if i != ki]
        # a blank cell leaves a field alone, so columns blank in every row are left out; an unnamed column
        # with values would be a column the table lacks
        keep = [j for j, h in enumerate(ohead) if j == 0 or any(r[j] for r in out)]
        for j in keep:
            if not ohead[j].strip():
                sys.exit("%s: an unnamed column has values" % table)
        if table == "uniqueitems" and not trees:   # the trees' pack drops the tiers themselves (strength_rows)
            report.append("uniqueitems\t%d on Diablo's one base, in place of a stronger tier's" % normal_bases(ohead, out))
        write(os.path.join(a.out, "patches", "base", "%s.patch.txt" % table),
              [ohead[j] for j in keep], [[r[j] for j in keep] for r in out])
        report.append("%s\t%d rows" % (table, len(out)))
    os.makedirs(os.path.join(a.out, "data", "darkening"), exist_ok=True)
    with open(os.path.join(a.out, "data", "darkening", "affix_keys.txt"), "w", encoding="latin-1", newline="") as fh:
        fh.write("\n".join(affix_keys) + "\n")

    # the classes' animation tokens: their own whole-sprite folders, or the stock classes' without the art
    head, rows = read(os.path.join(excel, "playerclass.txt"))
    names = [r[head.index("Player Class")] for r in rows]
    tokens = {n: BASE[n][1] for n in names}
    if sprites:
        sys.path.insert(0, HERE)
        import player_sprites
        sys.argv = ["player_sprites.py", plrgfx, a.out]
        if a.d2_pal:
            sys.argv += ["--d1-pal", os.path.join(plrgfx, "..", "pal", "levels_towndata_town.dat"), "--d2-pal", a.d2_pal]
        player_sprites.WITH_BASH = trees
        tokens = player_sprites.main()
    write(os.path.join(a.out, "patches", "base", "plrtype.patch.txt"), ["Name", "Token"],
          [[n, tokens[n]] for n in names])

    # the skill tab names, from the Darkening's own playerclass columns
    ph, prow = read(os.path.join(excel, "playerclass.darkening.txt"))
    ch_, crow = read(os.path.join(excel, "charstats.darkening.txt"))
    mana_add = {r[ch_.index("name")]: r[ch_.index("manaAdd")] for r in crow if "manaAdd" in ch_}
    eh, erows = read(os.path.join(excel, "experience.darkening.txt"))
    experience = [int(r[eh.index("Experience")]) for r in erows if r and r[0]]
    classes = []
    for r in prow:
        d = dict(zip(ph, r))
        tabs = []
        for t in (1, 2, 3):
            k = "darkening:tab:%s:%d" % (d["name"].lower(), t)
            strings[k] = d["tree%dStr" % t]
            if trees:
                strings[k] = TREE_NAMES[d["name"]][t - 1]
            tabs.append(k)
        c = {"name": d["name"], "base": BASE[d["name"]][0], "skillTabs": tabs}
        if not trees:
            # Diablo casts a staff's spell at the player's own level in it (Iblis-Engine 0325); as Diablo II classes they cast a
            # charge at its own level, which such an item is made with (a charge above level 1 couldn't be cast until 2026-12-23)
            c["chargesAtOwnLevel"] = True
        c["bowsNeedNoArrows"] = True   # Diablo's bows need no arrows: none to buy, none spent (Iblis-Engine 0324)
        if a.layer == "base":
            if not trees:
                c["skillPoints"] = False   # 1.0: spells come from books (Iblis-Engine docs/MODDING.md, "Classes")
            c["male"] = d["name"] != "Rogue"   # the Sorcerer and the Monk are built on women's classes: their titles (Iblis-Engine 0289)
            if not trees:   # a Diablo II class wears its belt
                c["belt"] = 1   # Diablo has no belts: its eight slots always there (belts.txt row 1, the sash's 8; Iblis-Engine 0081)
            # in Old Tristram a run is Hellfire's town jog, drawn with the town walk (Iblis-Engine 0308, 0371)
            c["townWalk"] = True
            # Diablo's speeds in Diablo II's towns too, as in Old Tristram (owner, 2026-12-18: "D1 classes need to move at the same
            # speed in d2 towns as they can in tristram"): a square each 400 ms walking, 200 running (Hellfire's town jog; the
            # place keys tools/d1_levels.py gives Old Tristram), drawn with the town walk (Iblis-Engine 0439, 0371)
            c["townWalkStep"] = 400
            c["townRunStep"] = 200
            # a weapon only in the weapon hand, a shield only in the off hand: Diablo's classes can't dual wield (owner,
            # 2026-12-15: "d1 shields can be equipped on main hand when it should only be on offhand, and weapons should
            # not be equippable on offhand"; Iblis-Engine 0370)
            c["fixedHands"] = True
            if d["name"] in SPELL_MANA_PERCENT and not trees:
                c["spellManaPercent"] = SPELL_MANA_PERCENT[d["name"]]   # Diablo's class share of a spell's mana (Iblis-Engine 0312)
            c["soundPrefix"] = VOICE[d["name"]]   # Diablo's voice and footsteps in place of the base's (voice_rows)
        if sprites:
            c["sprite"] = "whole"
            c["weaponSets"] = item_looks.weapon_sets()   # any game's items by their type (Iblis-Engine 0430)
            c["art"] = {"token": tokens[d["name"]]}
            if trees and (d["name"], "KB") in player_sprites.BASH:
                c["knockbackArt"] = True   # thrown back, or by Fall Back, in drawings of her own (Iblis-Engine 0638)
        if a.layer == "base":
            c.setdefault("art", {})["skillIcons"] = SKILL_ICONS
            c["art"]["sharedSkillIcons"] = SHARED_SKILL_ICONS   # Iblis-Engine 0438
            if trees:
                c["skillPanel"] = "tree"
            else:
                c["skillPanel"] = "spellbook"   # Iblis-Engine: the skill panel shows the spells the player has
                c["ownSkill"] = "darkening:" + OWN_SKILL[d["name"]]   # Iblis-Engine 0067: first in the book, for this class
            # Diablo's spell list for the right hand (docs/SPELL_LIST.md; Iblis-Engine 0349): the class's skill, then its
            # spells, scrolls and charges, from the right, ten to a row
            if not trees:
                c["skillPicker"] = "diablo"
            c["art"]["skillPickerFrames"] = "Darkening\\SpellPickerFrames"   # its hover frames
            # Diablo's HUD (control panel, character sheet, inventory) wherever the class is, Diablo II's acts too; the
            # Diablo II classes keep Diablo II's everywhere (owner, 2026-12-15; docs/DECISIONS.md, "The interface by place";
            # Iblis-Engine 0374). The quest log, quest box and stores still come with the place ("ui" on each place)
            # (--classes diablo2: Diablo II's panel and belt, inventory and character sheet; owner, 2026-12-22)
            c["ui"] = "d2" if trees else "diablo"
            c["art"].update({"spellBook": "Darkening\\SpellBook", "spellBookTabs": "Darkening\\SpellBookTabs",
                             "spellBookIcons": "Darkening\\SpellBookIcons"})
        # Diablo's experience table, to level 50 (owner, 2026-12-07; mod/excel/experience.darkening.txt, from devilution
        # player.cpp ExpLvlsTbl; Iblis-Engine 0092): where each level starts, level 1's 0 first
        if not trees:   # a Diablo II class levels to 99 by Diablo II's table and rule
            c["experience"] = experience
            c["experienceRule"] = "diablo"   # a kill's experience by Diablo's rule (devilution AddPlrExperience; Iblis-Engine 0093)
        if float(mana_add.get(d["name"]) or 0) and not trees:
            # Diablo's starting mana is a share of Magic (a Sorcerer's twice it); Diablo II's is Energy: the rest on top
            # (mod/excel/charstats.darkening.txt, rules/classes.json; Iblis-Engine 0091)
            c["manaAdd"] = float(mana_add[d["name"]])
        classes.append(c)
    order = {n: i for i, n in enumerate(names)}
    classes.sort(key=lambda c: order[c["name"]])

    # the mod's own data, for its behaviours
    for fn in os.listdir(excel):
        if fn.endswith(".darkening.txt") or fn.endswith(".edits.txt"):
            os.makedirs(os.path.join(a.out, "data", "darkening", "excel"), exist_ok=True)
            shutil.copy(os.path.join(excel, fn), os.path.join(a.out, "data", "darkening", "excel", fn))
    shutil.copytree(os.path.join(a.mod, "darkening"), os.path.join(a.out, "data", "darkening", "tables"),
                    dirs_exist_ok=True, ignore=shutil.ignore_patterns(*BASE_LEAVES_TABLES) if a.layer == "base" else None)
    for t in ("treasureclassex.edits",):
        deferred.append("%s\t(all rows)\tadds Diablo I items to Diablo II's drops: needs Diablo II's own rows "
                        "to find each drop's free slot" % t)

    # Diablo I's levels on the engine's Diablo I tile layer (tools/d1_levels.py): with the pack's level art and
    # Diablo II's palette
    places = []
    d1levels = a.art and os.path.join(a.art, "data", "global", "darkening", "art", "levels")
    if d1levels and os.path.isdir(d1levels) and a.d2_pal:
        sys.path.insert(0, HERE)
        import d1_levels
        lrows, prows, places = d1_levels.main(d1levels, a.out, a.d2_pal,
                                              BASE_LEAVES_PLACES if a.layer == "base" else (), cut=cut)
        import d1_duns
        d1_duns.main(d1levels, a.out, cut=cut)   # the DUN layouts the dungeon generators load
        # each level's name and portal label are string keys: a key no table has shows as itself with Diablo II's
        # "not translated" mark (" -no", seen as "Hive Level 1 -n" on Old Tristram's portals), so the names are strings too
        for r in lrows:
            for col in ("LevelName", "LevelWarp"):
                if r.get(col):
                    strings.setdefault(r[col], r[col])
        for table, rows in (("levels", lrows), ("lvlprest", prows)):
            cols = ["Name"] + sorted({k for r in rows for k in r if k != "Name"})
            write(os.path.join(a.out, "patches", "base", "%s.patch.txt" % table), cols,
                  [[str(r.get(c, "")) for c in cols] for r in rows])
            report.append("%s\t%d rows (Diablo I tile layer)" % (table, len(rows)))

    # Diablo I's monsters (tools/monster_pack.py): whole-sprite tokens, monstats2 and monstats rows, monai rows
    if a.d2_data and a.art and a.d2_pal:
        sys.path.insert(0, HERE)
        import monster_pack
        monster_pack.MOD = a.mod
        if a.layer == "base":
            _, mrows = read(os.path.join(excel, "monstats.txt"))
            monster_pack.EXCLUDE = {r[0] for r in mrows if r[0].startswith("Uber ")}
        import player_sprites as ps_mod
        from mpq import MPQ
        arch = MPQ(os.path.join(a.d2_data, "Patch_D2.mpq"))
        d2t = {t: arch.read("data\\global\\excel\\%s.txt" % t).decode("latin-1") for t in ("monstats", "monstats2", "missiles", "skills", "states", "itemtypes", "itemstatcost", "properties")}
        d2_itemtypes = d2t["itemtypes"]
        if a.layer == "base":
            voice_rows(a.out, read_first([MPQ(os.path.join(a.d2_data, n)) for n in ("Patch_D2.mpq", "d2exp.mpq", "d2data.mpq")],
                                         "data\\global\\excel\\sounds.txt").decode("latin-1"), report)
        art_root = os.path.join(a.art, "data", "global", "darkening", "art")
        mtable = ps_mod.remap_table(os.path.join(art_root, "pal", "levels_towndata_town.dat"), a.d2_pal)
        mreport = []
        if "The Fallen Angel" in cut:   # his own line, when first seen, as the Butcher's
            monster_pack.INIT_SOUNDS["Izual"] = "darkening:izual01"
        if "Shadowfang" in cut:   # what is left of Tremain: every colour to a coal of its own brightness
            bgr = open(a.d2_pal, "rb").read()
            pal_ = [tuple(bgr[3 * v:3 * v + 3][::-1]) for v in range(256)]
            coal = [tuple((3 * r + 5 * g + 2 * b) // 10 * k // 100 for k in (42, 36, 33)) for r, g, b in pal_]
            monster_pack.PRIEST = [0] + [min(range(1, 255), key=lambda c: sum((x - y) ** 2 for x, y in zip(pal_[c], want))) for want in coal[1:]]
        monster_pack.TRADER = "The Wandering Trader" in cut
        d2o = {t: read_first([MPQ(os.path.join(a.d2_data, n)) for n in ("Patch_D2.mpq", "d2exp.mpq", "d2data.mpq")],
                             "data\\global\\excel\\%s.txt" % t).decode("latin-1") for t in ("objects", "objtype")}
        oh_, orows_ = read_text(d2o["objects"])
        d2_object_tokens = {r[oh_.index("Token")].strip() for r in orows_ if len(r) > oh_.index("Token") and r[oh_.index("Token")].strip()}
        (msh, msr), (m2h, m2r), (aih, air), arecs, mis, msounds = monster_pack.main(art_root, a.out, d2t, mtable, mreport, d2_object_tokens)
        # the Sentinel's eye (below): a token no monster or object has, the last of those tools/monster_pack.py takes from
        codes = {r[msh.index("Code")].upper() for r in msr} | {t.upper() for t in d2_object_tokens}
        codes |= {x[d2t_ms.index("Code")].upper() for d2t_ms, d2t_mr in [read_text(d2t["monstats"])] for x in d2t_mr if len(x) > d2t_ms.index("Code")}
        free = (t for t in (a_ + b_ for a_ in reversed(monster_pack.TOKEN_FIRST) for b_ in "ZYXWVUTSRQPONMLKJIHGFEDCBA9876543210") if t not in codes)
        SENTINEL_TOKEN, SPIRIT_TOKEN, GUARD_TOKEN, KNIGHT_TOKEN, KING_TOKEN, BUTCHER_TOKEN = (next(free) for _ in range(6))
        # Diablo I's objects (tools/object_pack.py; docs/AUDIT.md 2.1 step 2): rows from 583, their art, objtype.txt.
        # Keyed by the unread description column, as Name repeats (the spawners' places are all "dummy").
        import object_pack
        obh, obr = read(os.path.join(excel, "objects.txt"))
        oxh, oxr = read(os.path.join(excel, "objects.darkening.txt"))
        orows = object_pack.main(art_root, a.out, d2o["objects"], d2o["objtype"], obh, obr, oxh, oxr, a.d2_pal, report, deferred,
                                 {r[msh.index("Code")] for r in msr} | {SENTINEL_TOKEN} | CAMP_TOKENS)
        ocols = ["description - not loaded"] + [c for c in obh if c != "description - not loaded"]
        if trees:
            # Diablo's chests open without a key; the row they were made from is one Diablo II may lock, and then calls a "Locked Chest" (1.0's
            # pack stays as it was)
            LOCK, NAME = obh.index("Lockable"), obh.index("Name")
            for r in orows:
                if r[NAME].startswith("darkening:"):
                    r[LOCK] = "0"
        if "Island of the Sunless Sea" in cut:
            # the four stones on level 12: Diablo II's Cairn Stone (its first, StoneAlpha) under a name of our own, with nothing of its quest
            stone = dict(zip(oh_, next(r for r in orows_ if r[oh_.index("Name")] == "StoneAlpha")))
            stone.update({"Name": "darkening:cairn", "description - not loaded": "Darkening standing stone", "Id": "", "OperateFn": "0", "InitFn": "0", "AutoMap": "0",
                          "SubClass": "0", "Selectable2": "0"})
            orows.append([stone.get(c, "") for c in obh])
            with open(os.path.join(a.out, "data", "global", "excel", "objtype.txt"), "a", encoding="latin-1", newline="") as f:
                f.write("Darkening standing stone\t%s\t0\r\n" % stone["Token"])
        if "The Fallen Angel" in cut:   # the store's barrels: Diablo's, under a name of their own, with nothing of Diablo II's in them
            keg = list(next(r for r in orows if r[obh.index("Name")] == "darkening:barrel"))
            keg[obh.index("Name")], keg[obh.index("OperateFn")] = "darkening:key_barrel", "0"
            keg[obh.index("description - not loaded")] = "Darkening key barrel"   # the row's key: a second row with a barrel's would replace the barrel
            keg[obh.index("PopulateFn")] = "0"
            orows.append(keg)
        if "Shadowfang" in cut:
            # Diablo II's own Hellforge, with nothing of its quest, and Diablo's lever under a name of its own, so that it does only what the quest says
            forge = dict(zip(oh_, next(r for r in orows_ if r[oh_.index("Name")] == "Hellforge")))
            forge.update({"Name": "darkening:hellforge", "description - not loaded": "Darkening Hellforge", "Id": "", "OperateFn": "0", "InitFn": "0", "PopulateFn": "0",
                          "AutoMap": "0", "SubClass": "0", "Selectable2": "0", "Act": "31"})
            orows.append([forge.get(c, "") for c in obh])
            lever = list(next(r for r in orows if r[obh.index("Name")] == "darkening:lever"))
            lever[obh.index("Name")] = "darkening:forge_lever"
            lever[obh.index("description - not loaded")] = "Darkening forge lever"
            if "Id" in obh:
                lever[obh.index("Id")] = ""
            orows.append(lever)
            with open(os.path.join(a.out, "data", "global", "excel", "objtype.txt"), "a", encoding="latin-1", newline="") as f:
                f.write("Darkening Hellforge\t%s\t0\r\n" % forge["Token"])
        write(os.path.join(a.out, "patches", "base", "objects.patch.txt"), ocols,
              [[r[obh.index(c)] for c in ocols] for r in orows])
        # Diablo I's spells (tools/spell_pack.py): the ones with a Diablo II model, castable; their missiles
        import spell_pack
        if a.layer == "base":
            sh_, srows = read(os.path.join(excel, "skills.darkening.txt"))
            spell_pack.EXCLUDE = {r[sh_.index("skill")] for r in srows if r[sh_.index("kind")] not in ("spell", "trap")} | BASE_NEVER_LEARNED
            if trees:
                spell_pack.TREES = True
                spell_pack.PREVIEW = a.preview_skills
                spell_pack.D2_DATA = a.d2_data
                spell_pack.EXCLUDE = (spell_pack.EXCLUDE - BASE_NEVER_LEARNED - set(spell_pack.DESIGNED)) | TREES_LEAVE
                if not a.preview_skills:
                    spell_pack.EXCLUDE |= spell_pack.WAITING
            report.append("layer base: %d skills and %d monsters left out (version 2.0's)" % (
                len(spell_pack.EXCLUDE), len(monster_pack.EXCLUDE)))
        (skh, skr), (sdh, sdr), smis, sdef, (sth, str_) = spell_pack.main(
            ps_mod, monster_pack.missile_pack, art_root, a.out, d2t["skills"], d2t["missiles"], mtable, mreport, d2t["states"])
        if sth:
            write(os.path.join(a.out, "patches", "base", "states.patch.txt"), sth, str_)
            overlays = [o for o in spell_pack.DESIGNED_OVERLAYS if trees and (a.preview_skills or o[0] not in spell_pack.WAITING_STATES)]
            if overlays:
                for o in overlays:   # a picture Diablo II keeps among its missiles, put where an overlay is looked for
                    if o[2] and o[2].get("Filename") in spell_pack.MISSILES_ART:
                        path = os.path.join(a.out, "data", "global", "overlays", *(o[2]["Filename"] + ".dcc").split("\\"))
                        os.makedirs(os.path.dirname(path), exist_ok=True)
                        with open(path, "wb") as fh:
                            fh.write(MPQ(os.path.join(a.d2_data, "d2data.mpq")).read("data\\global\\missiles\\%s.dcc" % o[2]["Filename"]))
                oh = arch.read("data\\global\\excel\\overlay.txt").decode("latin-1").splitlines()[0].split("\t")
                write(os.path.join(a.out, "patches", "base", "overlay.patch.txt"), oh,
                      [[dict({"overlay": n, "Filename": "darkening\\" + str(art_)}, **cols).get(c, "0" if c != "LocalBlood" else "") for c in oh] for n, art_, cols in overlays])
                for n, art_, cols in overlays:
                    if not art_:   # Diablo II's own art, which the row names
                        continue
                    if art_ in spell_pack.D2_ART:   # Diablo II's own art, its size changed
                        path = os.path.join(a.out, "data", "global", "overlays", "darkening", art_ + ".dc6")
                        os.makedirs(os.path.dirname(path), exist_ok=True)
                        import dc6
                        with open(path, "wb") as fh:
                            fh.write(dc6.write(spell_pack.d2_frames(art_)))
                        continue
                    monster_pack.missile_pack.ART[art_] = (art_, 1, 1, 0)
                    nd, files = monster_pack.missile_pack.frames_of(ps_mod, os.path.join(art_root, "missiles"), art_, mtable)
                    path = os.path.join(a.out, "data", "global", "overlays", "darkening", art_ + ".dc6")
                    os.makedirs(os.path.dirname(path), exist_ok=True)
                    ps_mod.write_dc6(path, nd, files)
        # the uniques with a charged Darkening skill (above): out when the skill isn't packed in this layer
        packed = {r[skh.index("skill")] for r in skr}
        up = os.path.join(a.out, "patches", "base", "uniqueitems.patch.txt")
        if charged_uniques and os.path.exists(up):
            uh, urows = read(up)
            kept = []
            for r in urows:
                missing = [sk for sk in charged_uniques.get(r[0], []) if sk not in packed]
                if missing:
                    deferred.append("uniqueitems\t%s\tits charges' skill isn't packed: %s" % (r[0], ", ".join(missing)))
                else:
                    kept.append(r)
            write(up, uh, kept)
            report.append("uniqueitems\t%d with charges of a Darkening spell, %d of them out (spell not packed)" % (
                len(charged_uniques), len(urows) - len(kept)))
        # the Darkening's own item stats, which Iblis-Engine 0321 reads by name, and the properties that give them
        ish = read_text(d2t["itemstatcost"])[0]
        write(os.path.join(a.out, "patches", "base", "itemstatcost.patch.txt"), ish,
              [[st.get(c, "") for c in ish] for st in ITEM_STATS + (spell_pack.DESIGNED_STATS if trees else [])])
        prh = read_text(d2t["properties"])[0]
        write(os.path.join(a.out, "patches", "base", "properties.patch.txt"), prh,
              [[("item_allskills" if trees and c == "stat1" and pr["code"] == "darkening:spell-levels" else pr.get(c, ""))
                for c in prh] for pr in PROPERTIES])   # --classes diablo2: "+n to all spell levels" is "+n to All Skills"
        strings.update(STAT_STRINGS)
        if trees:
            strings.update({"DarkeningPinPoint": "With a Trap Point: ", "DarkeningPointStrength": "Each Trap Point: ",
                            "DarkeningShots": " shots", "DarkeningIgnores": "Target's Defense Ignored: ", "DarkeningFallBack": "Leaps Back: ", "DarkeningEachCut": "Each Cut: ", "DarkeningOfWeapon": " percent of weapon damage", "DarkeningBackstabPoint": "A kill with one earns a Trap Point", "DarkeningBackstabUnseen": "Out of Invisibility: within 3 seconds", "DarkeningFadeReach": "Reaches: ", "darkening:ui:cut.cellar": "Down to the cellar", "DarkeningCutsPoint": "One more Cut for each Trap Point, all spent", "DarkeningSpringBack": "Springs Back: ", "DarkeningKiss": "Life Stolen: ", "DarkeningKissOf": " percent of a melee hit", "DarkeningVenom": "Poison Damage: ", "DarkeningVenomTime": " over 4 seconds", "DarkeningFallSquares": " squares", "DarkeningSeenFrom": "Enemies see her from: ", "DarkeningSquares": " squares",
                            "Oil Coating": "Burning Oil", "DarkeningHolds": "Snares hold for: ",
                            "DarkeningManaPoint": "Mana with each Trap Point: ",
                            "DarkeningRageHeal": "While he rages, life back a hit: ", "DarkeningSwordCrit": "Swords, critical strike: ",
                            "DarkeningAxeWounds": "Axes, open wounds: ", "DarkeningBluntStun": "Blunt weapons, stun: ",
                            "DarkeningLoreDamage": "Spell Damage: ", "DarkeningLoreMana": "Mana Cost Reduced by: ", "DarkeningEnchantChance": "When he is hit: ", "DarkeningEnchantLevel": "Spell Level: ", "DarkeningOrBetter": " or better", "DarkeningEnchantRest": "Once in 2 seconds", "DarkeningJesterCost": "Uses: ", "DarkeningCharges": " charges of his staff", "DarkeningJesterRanks": "Spell Level: ", "DarkeningAboveHis": " above his own", "DarkeningArcaneBolts": "Bolts: ", "DarkeningArcaneEach": " each second", "DarkeningArcaneTakes": "Damage Reduced by: ", "DarkeningStrikesFaster": "Attack Speed: ", "DarkeningBareDefence": "Defense: ", "DarkeningBareArmour": " without body armor", "Gloom Rush": "Gloom Rush", "DarkeningSideBlows": "Damage to Either Side: ", "DarkeningStaffHeld": "While he holds a staff", "DarkeningEpiphanyMana": "Each Strike Gives: ", "DarkeningEpiphanyEnd": " mana", "DarkeningSerenityHeals": "Heals: ", "DarkeningSerenityOf": " percent of his life", "DarkeningEpiphanyReach": "Reach: ", "DarkeningGuards": "Guards: ", "DarkeningArrowDamage": "Arrow Damage: ", "DarkeningArrows": "Arrows: ", "DarkeningArrowPoint": "Its first hit gives a trap point", "DarkeningArrowStands": "Waits: ", "DarkeningYellSpeed": "Faster Attacks: ", "DarkeningYellHeals": "Heals ", "DarkeningYellOfLife": "% of their life", "DarkeningDuePays": "Pays 15% of his life", "DarkeningDueDamage": "Damage, His and His Dead's: ", "DarkeningHeadsmanLow": "Doubled below a quarter of its life", "DarkeningHeadsmanGreat": "but not on champions, uniques or bosses", "DarkeningRoutChance": "Chance When He Kills: ", "DarkeningRoutReach": "Within 4 squares of the dead", "DarkeningAllResist": "All Resistances: ", "DarkeningOathDamage": "Damage of His Dead: ", "DarkeningOathLife": "Life of His Dead: ", "DarkeningGuardDamage": "Guard Damage: ", "DarkeningKnightDamage": "Knight Damage: ", "DarkeningKnight": "Knight", "DarkeningLeoric": "Leoric", "DarkeningCourt": "Court", "DarkeningKingDamage": "Leoric's Damage: ", "DarkeningKingRaises": "Raises Guards: ", "DarkeningKingRest": "Once in 90 seconds", "DarkeningOneKnight": "One at a time", "DarkeningMurphyMiss": "Enemies Miss More: ", "DarkeningMurphyStumble": "They Stumble: ", "DarkeningMurphySecond": " percent a second", "DarkeningMurphyGold": "They Drop More Gold: ", "DarkeningSpookyHeals": "Heals: ", "DarkeningSpookyOf": " percent of life in 10 seconds", "DarkeningSpookyNotHim": "His party, never himself", "DarkeningCrypticEvery": "Every 3 seconds, with an enemy near", "DarkeningHolyChance": "Chance to Blink Away When Hit: ", "DarkeningHolyBelow": "Below a third of his life", "DarkeningHolyRest": "Once in 8 seconds", "DarkeningPathsReach": "Shows the Map Within: ", "DarkeningPathsAround": " squares", "DarkeningRaisedWith": "Returns with: ", "DarkeningRaisedOf": " percent of life and mana", "DarkeningRaiseReach": "Reach: ", "DarkeningNoneFallen": "No one lies fallen here.", **{n[len("darkening:"):]: n[len("darkening:"):] for n in spell_pack.NEW_ROWS}, "DarkeningBurstOf": "Bursts for: ", "DarkeningBurstLife": " percent of its life", "DarkeningBurstBleed": "Bleeds: ", "DarkeningBurstOver": " over 5 seconds", "DarkeningPalmHits": "Attack Rating: ", "DarkeningStormFirst": "First Blow, Damage: ", "DarkeningStormSecond": "Second Blow, Damage: ", "DarkeningPalmSlows": "Slows by: ", "DarkeningPalmDamage": "His gloves' damage, whatever he holds", "DarkeningIdentifies": "Items: ", "DarkeningAtMost": " at most", "DarkeningBats": "Bats: ", "DarkeningBatBolts": "Firebolts: ", "DarkeningEach": " each", "DarkeningSerpents": "Serpents: ", "DarkeningSerpentBites": ", two bites each", "DarkeningRiftTicks": "While it pulls: ", "DarkeningRiftEach": " percent a second", "DarkeningEyeBalls": "Fireballs: ", "DarkeningEyeOne": ", then it fades", "DarkeningBastionBlock": "Damage Reduced by 5 percent a block", "DarkeningBastionMost": "At most: ", "DarkeningArsenalBlow": "First blow: ", "DarkeningArsenalAgain": "Once in 8 seconds",
                            "DarkeningKillsLengthen": "Each kill lengthens Rage by: ", "DarkeningRitualGives": "Mana for the life paid: ",
                            "DarkeningRitualCost": "Life Cost: 10 percent",
                            "DarkeningSlowerWear": "His gear wears less often: ",
                            "DarkeningStoneHeals": "Life Healed Per Second: ", "DarkeningStoneTakes": "The stone takes: ", "DarkeningStoneBlows": " blows",
                            "DarkeningCastDelay": "Casting Delay: ", "DarkeningStrikes": "Strikes: ", "DarkeningEnemies": " enemies",
                            "DarkeningStoneCrash": "Weakness after Rage shortened by: ",
                            "darkening_trappoints": "to Most Trap Points Held"})
        if "Island of the Sunless Sea" in cut:
            strings.update({"darkening:ui:cut.sea": "To the Sunless Sea", "darkening:cairn": "Standing Stone"})
        if "The Fallen Angel" in cut:
            strings["darkening:key_barrel"] = strings.get("darkening:barrel", "Barrel")
        if "Tremain's Charge" in cut:
            strings["Lightforge (Normal)"] = "Lightforge"
            for line in ("tavown42", "drunk33"):   # the machine's hearing of two names
                strings["darkening:" + line] = strings["darkening:" + line].replace("Trimain", "Tremain").replace("hell-spon", "hellspawn")
        if "The Strange Map" in cut:   # its lines' words are in Diablo's own text table
            for n, line in ((134, "storyt22"), (135, "storyt23"), (136, "storyt24"), (137, "tavown20"), (138, "healer19"), (139, "bmaid20"), (140, "bsmith20"),
                            (142, "witch21"), (143, "pegboy20")):
                strings["darkening:" + line] = strings["darkening:text:%d" % n]
        if "Shadowfang" in cut:
            strings.update({"darkening:forge_lever": "Lever", "darkening:hellforge": "Hellforge", "darkening:ui:cut.tremain": "Tremain the Priest"})
        if "Lights in the Wood" in cut:
            strings.update({"darkening:ui:cut.passage": "Down to Underground Passage", "darkening:ui:cut.woods": "To Forest's Edge"})
        if a.layer == "base":
            # Diablo's way: a spell is no class's own and sits on no skill page; any of the four learns it from a
            # book (the book.use behaviour, native/src/darkening_items.cpp)
            # (--classes diablo2: every spell stays its class's)
            for r in skr:
                if not trees:
                    r[skh.index("charclass")] = ""
            for r in sdr:
                for c in ("SkillPage", "SkillRow", "SkillColumn"):
                    r[sdh.index(c)] = "0"
            # the rune spells are their items' (scroll skills: no mana, cast only while one is carried)
            for c in ("scroll", "checkfunc"):
                if c not in skh:
                    skh.append(c)
                    for r in skr:
                        r.append("")
            for r in list(skr):
                if r[skh.index("skill")][len("darkening:"):] in RUNES.values():
                    if trees:   # the rune skills are the Rogue's: Hellfire's rune items cast a copy of no class
                        r = list(r)
                        r[skh.index("skill")] = "darkening:Scroll of " + r[skh.index("skill")][len("darkening:"):]
                        if "Id" in skh:
                            r[skh.index("Id")] = r[skh.index("skill")]
                        for c in ("charclass", "reqlevel", "reqskill1", "reqskill2", "reqskill3"):
                            r[skh.index(c)] = ""
                        skr.append(r)
                    r[skh.index("scroll")] = "1"
                    r[skh.index("checkfunc")] = "5"
                    for c in ("mana", "minmana", "lvlmana"):
                        if c in skh:
                            r[skh.index(c)] = "0"
            book_suffixes(a, excel, strings, report, {r[skh.index("skill")] for r in skr}, d2_itemtypes,
                          set() if trees else None)
            # Diablo's spell scrolls: each is a scroll of a "Scroll of <spell>" skill, a copy of the spell's row marked
            # scroll (Iblis-Engine's mod scroll skills: carrying them gives the skill with their count, each cast uses
            # one up), costing no mana and on no class; its books row comes after the others (a scroll keeps its row
            # by number). A scroll whose spell isn't in this layer doesn't drop.
            mh, mrows = read(os.path.join(a.out, "patches", "base", "misc.patch.txt"))
            bh, brows = read(os.path.join(a.out, "patches", "base", "books.patch.txt"))
            byname = {r[skh.index("skill")]: r for r in skr}
            made, off = {}, []
            for r in mrows:
                name = r[mh.index("name")]
                if r[mh.index("type")] != "scro" or not name.startswith("Scroll of ") or \
                        name in ("Scroll of Identify", "Scroll of Town Portal"):
                    continue
                spell = name[len("Scroll of "):]
                src = byname.get("darkening:" + spell)
                if not src:
                    r[mh.index("spawnable")] = "0"
                    off.append(name)
                    continue
                key = "darkening:Scroll of " + spell
                if key not in made:
                    row = list(src)
                    row[skh.index("skill")] = key
                    if "Id" in skh:
                        row[skh.index("Id")] = key
                    row[skh.index("charclass")] = ""
                    if trees:   # a scroll asks nothing of the trees
                        for c in ("reqlevel", "reqskill1", "reqskill2", "reqskill3"):
                            row[skh.index(c)] = ""
                    row[skh.index("scroll")] = "1"
                    row[skh.index("checkfunc")] = "5"
                    for c in ("mana", "minmana", "lvlmana"):
                        if c in skh:
                            row[skh.index(c)] = "0"
                    made[key] = row
                b = dict.fromkeys(bh, "")
                b.update({"Namco": "darkening scroll " + r[0], "Name": "unused", "Completed": "1", "ScrollSpellCode": r[0],
                          "pSpell": "0", "SpellIcon": "-1", "ScrollSkill": key, "BaseCost": "0", "CostPerCharge": "0"})
                brows.append([b[c] for c in bh])
            skr.extend(made.values())
            write(os.path.join(a.out, "patches", "base", "misc.patch.txt"), mh, mrows)
            write(os.path.join(a.out, "patches", "base", "books.patch.txt"), bh, brows)
            report.append("scrolls\t%d of Diablo's spell scrolls as scrolls of their spell; not dropping (no spell in this "
                          "layer): %s" % (len(made), ", ".join(off) or "none"))
        # each class's default skills: Diablo II's scrolls and books of Identify and Town Portal (any class reads
        # them), and in the base layer its own Diablo skill once that skill has a row
        own = {"Warrior": "Item Repair", "Rogue": "Trap Disarm", "Sorcerer": "Staff Recharge", "Monk": "Search"}
        have = {r[skh.index("skill")] for r in skr}
        ch, crows = read(os.path.join(a.out, "patches", "base", "charstats.patch.txt"))
        defaults = ["Throw", "Scroll of Identify", "Book of Identify", "Scroll of Townportal", "Book of Townportal"]
        for i in range(1, 11):
            if "Skill %d" % i not in ch:
                ch.append("Skill %d" % i)
                for r in crows:
                    r.append("")
        for r in crows:
            cls = r[0].split(":")[-1].capitalize()
            skills = list(defaults)
            if a.layer == "base" and not trees and "darkening:" + own.get(cls, "") in have:
                skills.append("darkening:" + own[cls])
            for i, sk in enumerate(skills):
                r[ch.index("Skill %d" % (i + 1))] = sk
        write(os.path.join(a.out, "patches", "base", "charstats.patch.txt"), ch, crows)
        if a.layer == "base":
            spell_icons(a, excel, art_root, mtable, skh, skr, sdh, sdr, report, spell_pack.NEW_ROWS)
            if not trees:
                spellbook_places(a, skh, skr, sdh, sdr, report)
            else:
                tree_places(a, skh, skr, sdh, sdr, report, strings)
                tree_pages(a, classes, skh, skr, sdh, sdr, report)
        # skills packed after characters were played go last (tools/spell_pack.py LATE), so the others keep their rows
        skr.sort(key=lambda r: spell_pack.LATE.index(r[skh.index("skill")]) + 1 if r[skh.index("skill")] in spell_pack.LATE else 0)
        write(os.path.join(a.out, "patches", "base", "skills.patch.txt"), skh, skr)
        write(os.path.join(a.out, "patches", "base", "skilldesc.patch.txt"), sdh, sdr)
        report.append("skills\t%d rows (Diablo I's spells with a model)" % len(skr))
        deferred += sdef
        if mis:
            if trees:   # the engine's columns (spell_pack.MISSILE_COLS)
                mis = (mis[0] + spell_pack.MISSILE_COLS, [r + [""] * len(spell_pack.MISSILE_COLS) for r in mis[1]])
            mis = (mis[0], mis[1] + smis)
            write(os.path.join(a.out, "patches", "base", "missiles.patch.txt"), mis[0], mis[1])
            report.append("missiles\t%d rows (Diablo I's monster missiles)" % len(mis[1]))
        # the monsounds rows the monsters above name: Diablo's sound sets for their kinds, timed to their attacks
        # (monster_pack.sound_rows), with the Butcher's "fresh meat" when first seen (monster_pack.INIT_SOUNDS)
        snh, snr = monster_pack.read_table(open(os.path.join(HERE, "..", "mod", "excel", "monsounds.txt"),
                                                encoding="latin-1").read())
        snh, snr, snames = monster_pack.sound_rows(snh, snr, msounds, mreport)
        for r in msr:
            r[msh.index("MonSound")] = r[msh.index("UMonSound")] = snames.get(r[msh.index("Id")], "")
        write(os.path.join(a.out, "patches", "base", "monsounds.patch.txt"), snh, snr)
        report.append("monsounds\t%d rows (Diablo's monster sounds, %d monsters)" % (len(snr), len(snames)))
        # Diablo's Golem as a pet (the Golem spell, tools/spell_pack.py): Diablo II's clay golem's row (its pet AI, the
        # player's side) drawn as Diablo's golem and named as it; its life, armour, to-hit and damage come from the
        # spell when it is raised (native/src/darkening_spells.cpp GolemStats, Iblis-Engine 0379)
        ch, cr = read_text(d2t["monstats"])
        clay = next((r for r in cr if r and r[0] == "claygolem"), None)
        golem = next((r for r in msr if r[msh.index("Id")] == "Golem"), None)
        if clay and golem:
            pet = dict(zip(ch, clay + [""] * (len(ch) - len(clay))))
            pet.update({"Id": "darkening_golem_pet", "BaseId": "darkening_golem_pet", "NextInClass": "", "hcIdx": "",
                        "NameStr": golem[msh.index("NameStr")], "MonStatsEx": golem[msh.index("MonStatsEx")],
                        "MonSound": golem[msh.index("MonSound")], "UMonSound": golem[msh.index("UMonSound")],
                        "Code": golem[msh.index("Code")]})
            msr.append([pet.get(c, "") for c in msh])
            report.append("monstats\tdarkening_golem_pet: Diablo's golem as the Golem spell's pet")
        import dc6
        pet_types = []   # a summon's own count in the corner: its row, its name, its picture how far down that its middle is, in percent, and other columns
        if trees and any(r[skh.index("skill")] == "darkening:Firebat Swarm" for r in skr):
            # Hellfire's Firebat as the Firebat Swarm's pet: the Druid's raven (its flight, the player's side, no body to stand in the way or be
            # struck) drawn, heard and named as the Firebat, spitting its bolt from 20 sub-tiles (Iblis-Engine 0617) where the raven pecks
            hawk = next(r for r in cr if r and r[0] == "druidhawk")
            bat = dict(zip(msh, next(r for r in msr if r[msh.index("Id")] == "Firebat")))
            missing = [c for c in ("Skill2", "Sk2mode", "Sk2lvl", "aip6") if c not in msh]
            msh, msr = msh + missing, [r + [""] * len(missing) for r in msr]
            pet = dict(zip(ch, hawk + [""] * (len(ch) - len(hawk))))
            pet.update({"Id": "darkening_firebat_pet", "BaseId": "darkening_firebat_pet", "NextInClass": "", "hcIdx": "", "MonStatsEx": "darkening_firebat_pet",
                        "Skill1": "darkening:Firebat Swarm", "Skill2": "darkening:Firebat Spit", "Sk2mode": "A2", "Sk2lvl": "1", "SkillDamage": ""})
            pet.update({c: bat[c] for c in ("NameStr", "MonSound", "UMonSound", "Code")})
            pet.update({"aip6" + x: "20" for x in ("", "(N)", "(H)")})
            msr.append([pet.get(c, "") for c in msh])
            body = dict(zip(m2h, next(r for r in m2r if r[0] == bat["MonStatsEx"])))
            body.update({c: "" for c in ("SizeX", "SizeY", "isSel", "corpseSel", "isAtt", "revive", "soft", "Bleed", "localBlood")})
            body.update({"Id": "darkening_firebat_pet", "small": "1", "noOvly": "1"})
            m2r.append([body[c] for c in m2h])
            stands = os.path.join(a.out, "data", "global", "monsters", pet["Code"], "TR", pet["Code"] + "TRLITNUHTH.dc6")
            pet_types.append(("darkening_firebat", pet["NameStr"], dc6.read(open(stands, "rb").read())[4][0][:3], 36, {}))   # facing out of the screen
            report.append("monstats\tdarkening_firebat_pet: Hellfire's Firebat as the Firebat Swarm's pet")
        if trees and any(r[skh.index("skill")] == "darkening:Sentinel" for r in skr):
            # the Sentinel's eye, which Diablo never used (missiles\\sentup, sentout, sentfr): the Assassin's sentry (no body, no one's to strike;
            # AssassinSentry's mind) drawn as it: it grows out of a point, looks about it, flares as it fires, and shrinks away
            eye = {}
            for part in ("sentup", "sentout", "sentfr"):
                eye[part] = [(w, h, [[None if v is None else mtable[v] if mtable else v for v in line] for line in rows], ox, oy + 16)
                             for w, h, rows, ox, oy in (f[:5] for f in dc6.read(open(os.path.join(art_root, "missiles", part + ".dc6"), "rb").read())[0])]
            flare = [eye["sentfr"][k] for k in (0, 0, 1, 1, 1, 2, 2, 0, 0)]
            tk = SENTINEL_TOKEN
            for mode, frames, event, pace in (("S1", eye["sentup"], 0, 256), ("NU", eye["sentout"], 0, 80), ("A1", flare, 4, 256), ("DT", eye["sentup"][::-1], 0, 256),
                                              ("DD", [(1, 1, [[None]], 0, 0)], 0, 256)):
                path = os.path.join(a.out, "data", "global", "monsters", tk, "TR", "%sTRLIT%sHTH.dc6" % (tk, mode))
                os.makedirs(os.path.dirname(path), exist_ok=True)
                with open(path, "wb") as fh:
                    fh.write(dc6.write([frames] * 8))
                events = [1 if k + 1 == event else 0 for k in range(len(frames))]
                path = os.path.join(a.out, "data", "global", "monsters", tk, "COF", "%s%sHTH.cof" % (tk, mode))
                os.makedirs(os.path.dirname(path), exist_ok=True)
                ps_mod.write_cof(path, "hth", len(frames), events, (-60, 60, -110, 20), 256)
                arecs.append(["%s%sHTH" % (tk, mode), len(frames), pace] + events)
            sentry = next(r for r in cr if r and r[0] == "wakeofdestruction")
            pet = dict(zip(ch, sentry + [""] * (len(ch) - len(sentry))))
            pet.update({"Id": "darkening_sentinel_pet", "BaseId": "darkening_sentinel_pet", "NextInClass": "", "hcIdx": "", "MonStatsEx": "darkening_sentinel_pet",
                        "NameStr": "Sentinel", "Code": tk, "Skill1": "darkening:Sentinel Fireball", "Sk1mode": "A1", "Sk1lvl": "1", "El1MinD": "", "El1MaxD": ""})
            pet.update({"aip4" + x: "23" for x in ("", "(N)", "(H)")})   # it sees as far as a Hydra does, or nearly
            msr.append([pet.get(c, "") for c in msh])
            body = dict(zip(m2h, next(r for r in m2r if r[0] == next(x for x in msr if x[0] == "Firebat")[msh.index("MonStatsEx")])))
            body.update({c: "" for c in m2h if c in ("SizeX", "SizeY", "isSel", "corpseSel", "isAtt", "revive", "soft", "Bleed", "localBlood", "KnockDist") or re.fullmatch("m[A-Z][A-Z0-9]", c)})
            body.update({"Id": "darkening_sentinel_pet", "small": "1", "noOvly": "1", "mDT": "1", "mNU": "1", "mA1": "1", "mS1": "1", "mDD": "1", "dS1": "8", "Light": "4", "pixHeight": "90"})
            m2r.append([body.get(c, "") for c in m2h])
            pet_types.append(("darkening_sentinel", "Sentinel", eye["sentout"][0][:3], 52, {"warp": "", "range": "1"}))   # it stays where it stands, as the Assassin's traps do
            report.append("monstats\tdarkening_sentinel_pet: Diablo's unused eye as the Sentinel")
        if trees and any(r[skh.index("skill")] == "darkening:Familiar" for r in skr):
            # Diablo II's familiar, which it never used: a spirit of lightning, drawn standing alone, in sixteen directions. The Druid's raven with that
            # picture for all it does (its files under the names of its flying, its blow and its end), from the player's own Diablo II
            import dcc
            icons = [MPQ(os.path.join(a.d2_data, n)) for n in ("Patch_D2.mpq", "d2exp.mpq", "d2data.mpq")]
            home = "data\\global\\monsters\\FI\\"
            looks, frames = read_first(icons, home + "TR\\FITRLITNUHTH.dcc"), read_first(icons, home + "COF\\FINUHTH.cof")
            count, dirs, layers = frames[1], frames[2], frames[0]
            for mode, event in (("WL", 0), ("A1", 4), ("DT", 0)):
                cof = bytearray(frames)
                cof[28 + 9 * layers:28 + 9 * layers + count] = bytes(1 if k + 1 == event else 0 for k in range(count))
                for path, data in ((("TR", "FITRLIT%sHTH.dcc" % mode), looks), (("COF", "FI%sHTH.cof" % mode), bytes(cof))):
                    path = os.path.join(a.out, "data", "global", "monsters", "FI", *path)
                    os.makedirs(os.path.dirname(path), exist_ok=True)
                    with open(path, "wb") as fh:
                        fh.write(data)
                arecs.append(["FI%sHTH" % mode, count, 512 if mode == "DT" else 256] + [1 if k + 1 == event else 0 for k in range(count)])
            with open(os.path.join(a.out, "data", "global", "monsters", "FI", "TR", "FITRLITDDHTH.dc6"), "wb") as fh:   # nothing of it is left
                fh.write(dc6.write([[(1, 1, [[None]])]] * 8))
            ps_mod.write_cof(os.path.join(a.out, "data", "global", "monsters", "FI", "COF", "FIDDHTH.cof"), "hth", 1, [0], (-8, 8, -8, 8), 256)
            arecs.append(["FIDDHTH", 1, 256, 0])
            hawk = next(r for r in cr if r and r[0] == "druidhawk")
            missing = [c for c in ("Skill2", "Sk2mode", "Sk2lvl", "aip6") if c not in msh]
            msh, msr = msh + missing, [r + [""] * len(missing) for r in msr]
            pet = dict(zip(ch, hawk + [""] * (len(ch) - len(hawk))))
            pet.update({"Id": "darkening_familiar_pet", "BaseId": "darkening_familiar_pet", "NextInClass": "", "hcIdx": "", "MonStatsEx": "darkening_familiar_pet",
                        "NameStr": "Familiar", "Code": "FI", "MonSound": "", "UMonSound": "", "Skill1": "darkening:Familiar", "Skill2": "darkening:Familiar Strike",
                        "Sk2mode": "A1", "Sk2lvl": "1", "SkillDamage": ""})
            # it strikes from five sub-tiles, is seldom put off, and draws back for a second and a fifth
            pet.update({c + x: v for c, v in (("aip3", "3"), ("aip4", "95"), ("aip5", "30"), ("aip6", "5")) for x in ("", "(N)", "(H)")})
            msr.append([pet.get(c, "") for c in msh])
            body = dict(zip(m2h, next(r for r in m2r if r[0] == next(x for x in msr if x[0] == "Firebat")[msh.index("MonStatsEx")])))
            body.update({c: "" for c in m2h if c in ("SizeX", "SizeY", "isSel", "corpseSel", "isAtt", "revive", "soft", "Bleed", "localBlood", "KnockDist") or re.fullmatch("m[A-Z][A-Z0-9]", c)})
            body.update({"Id": "darkening_familiar_pet", "small": "1", "noOvly": "1", "Light": "5", "light-r": "150", "light-g": "170", "light-b": "255", "pixHeight": "96"})
            body.update({"m" + m: "1" for m in ("NU", "WL", "A1", "DT", "DD")})
            body.update({"d" + m: str(dirs) for m in ("NU", "WL", "A1", "DT")})
            m2r.append([body.get(c, "") for c in m2h])
            pet_types.append(("darkening_familiar", "Familiar", dcc.frame(looks, 4, 0), 50, {}))
            report.append("monstats\tdarkening_familiar_pet: Diablo II's unused familiar as the Familiar")
        if trees and any(r[skh.index("skill")] == "darkening:Spirit of the Order" for r in skr):
            # a monk of the order as the Spirit's pet: the Monk's own sprites, lightly clad and with a staff, for a monster (its state draws it as light);
            # Diablo II's clay golem's row (its pet AI, the player's side), on Diablo's golem's body. Where he falls or is spent he thins out to nothing
            tk = SPIRIT_TOKEN
            home = os.path.join(a.out, "data", "global")
            anims = {r[0]: r for r in (l.split("\t") for l in open(os.path.join(a.out, "animdata", "darkening_classes.txt")).read().split("\n"))}
            looks = {}
            for mode, of in (("NU", "NU"), ("WL", "WL"), ("RN", "RN"), ("A1", "A1"), ("GH", "GH"), ("BL", "BL"), ("KB", "KB"), ("DT", "NU"), ("DD", None)):
                rec = anims.get("DM%sstf" % of)
                count, pace, events, box = (1, 256, [0], (-8, 8, -8, 8)) if not of else (int(rec[1]), int(rec[2]), [int(v) for v in rec[3:3 + int(rec[1])]], None)
                if of:
                    looks[mode] = dirs = [[f[:5] for f in d] for d in dc6.read(open(os.path.join(home, "chars", "DM", "TR", "DMTRlit%sstf.dc6" % of), "rb").read())]
                    box = struct.unpack("<4i", open(os.path.join(home, "chars", "DM", "COF", "DM%sstf.cof" % of), "rb").read(24)[8:24])
                else:
                    dirs = [[(1, 1, [[None]], 0, 0)]] * 8
                if mode == "DT":   # twelve frames of him standing, fewer of his pixels in each
                    count, pace, events = 12, 256, [0] * 12
                    dirs = [[(d[0][0], d[0][1], [[v if v is not None and (x * 7 + y * 13 + (x * y) % 5 * 3) % 12 > k else None for x, v in enumerate(line)] for y, line in enumerate(d[0][2])], d[0][3], d[0][4])
                             for k in range(12)] for d in dirs]
                path = os.path.join(home, "monsters", tk, "TR", "%sTRLIT%sHTH.dc6" % (tk, mode))
                os.makedirs(os.path.dirname(path), exist_ok=True)
                with open(path, "wb") as fh:
                    fh.write(dc6.write(dirs))
                path = os.path.join(home, "monsters", tk, "COF", "%s%sHTH.cof" % (tk, mode))
                os.makedirs(os.path.dirname(path), exist_ok=True)
                ps_mod.write_cof(path, "hth", count, events, box, pace)
                arecs.append(["%s%sHTH" % (tk, mode), count, pace] + events)
            pet = dict(zip(ch, clay + [""] * (len(ch) - len(clay))))
            pet.update({"Id": "darkening_spirit_pet", "BaseId": "darkening_spirit_pet", "NextInClass": "", "hcIdx": "", "MonStatsEx": "darkening_spirit_pet", "NameStr": "Spirit of the Order",
                        "Code": tk, "MonSound": "darkening_spirit", "UMonSound": "darkening_spirit", "MonType": "", "Velocity": "7", "Run": "9", "isMelee": "1", "ToBlock": "30", "ToBlock(N)": "30", "ToBlock(H)": "30"})
            pet.update({c: "" for c in ch if c.startswith("Res") or c.startswith("coldeffect")})
            pet.update({k + x: v for k, v in (("minHP", "250"), ("maxHP", "250"), ("AC", "150"), ("A1MinD", "15"), ("A1MaxD", "25"), ("A1TH", "200"), ("A2MinD", "15"), ("A2MaxD", "25"), ("A2TH", "200"),
                                              ("aidel", "6")) for x in ("", "(N)", "(H)") if k + x in ch})
            pet.update({k + x: "250" for k in ("MinHP", "MaxHP") for x in ("(N)", "(H)")})
            msr.append([pet.get(c, "") for c in msh])
            body = dict(zip(m2h, next(r for r in m2r if r[0] == golem[msh.index("MonStatsEx")])))
            body.update({c: "" for c in m2h if c in ("corpseSel", "revive", "Bleed", "localBlood", "KnockDist") or re.fullmatch("m[A-Z][A-Z0-9]", c)})
            body.update({"Id": "darkening_spirit_pet", "Light": "5", "light-r": "150", "light-g": "230", "light-b": "215"})
            body.update({k + m: v for m in ("NU", "WL", "RN", "A1", "GH", "BL", "KB", "DT", "DD") for k, v in (("m", "1"), ("d", "8"))})
            m2r.append([body.get(c, "") for c in m2h])
            snr.append([{"Id": "darkening_spirit", "Weapon1": "darkening:swing", "Wea1Del": str(max(0, [int(v) for v in anims["DMA1stf"][3:]].index(1))), "Wea1Vol": "255"}.get(c, "") for c in snh])
            write(os.path.join(a.out, "patches", "base", "monsounds.patch.txt"), snh, snr)
            face = looks["NU"][0][0][2]   # facing out of the screen: his head and chest, in the pale green he is drawn in
            pal2 = open(a.d2_pal, "rb").read() if a.d2_pal else None
            across = sorted(x for y, line in enumerate(face) for x, v in enumerate(line) if v is not None and y > len(face) // 2)
            mid, top = across[len(across) // 2], next(y for y, line in enumerate(face) if sum(v is not None for v in line[max(0, across[len(across) // 2] - 8):across[len(across) // 2] + 8]) > 5)
            bust = [[line[x] if 0 <= x < len(line) else None for x in range(mid - 24, mid + 24)] for line in face[max(0, top - 8):top + 48]]
            if pal2:
                def pale(v):
                    light = max(pal2[3 * v:3 * v + 3]) / 255.0
                    want = (int(200 * light), min(255, int(60 + 330 * light)), min(255, int(50 + 300 * light)))   # red, green, blue
                    return min(range(1, 255), key=lambda c: sum((pal2[3 * c + 2 - k] - want[k]) ** 2 for k in range(3)))
                shade = {v: pale(v) for v in {v for line in bust for v in line if v is not None}}
                bust = [[None if v is None else shade[v] for v in line] for line in bust]
            pet_types.append(("darkening_spirit", "Spirit", (48, len(bust), bust), 50, {}))
            report.append("monstats\tdarkening_spirit_pet: the Monk's own sprites as the Spirit of the Order")
        def raised_look(monster, tk, warm, to, bright, facing=0, rises=False, burns=False):
            """a monster of Diablo's for one of his dead: its pictures under the token tk, their reds and golds (warm times redder than the rest) in the colour to, so
            that he isn't taken for one he fights, its walk quickened to keep up; rises: it stands up as it dies, backwards; burns: and that in blue fire. -> its picture standing, facing so"""
            home, of, pal2 = os.path.join(a.out, "data", "global", "monsters"), monster[msh.index("Code")], open(a.d2_pal, "rb").read()
            rgb = [tuple(pal2[3 * v:3 * v + 3][::-1]) for v in range(256)]
            def paler(v):
                r, g, b = rgb[v]
                if r < warm * max(b, g if warm > 1.2 else b) or r < 24:
                    return v
                k = min(1.0, max(r, g, b) * bright / 255.0)
                return min(range(1, 255), key=lambda c: sum((x - y * k) ** 2 for x, y in zip(rgb[c], to)))
            shade, stands = [0] + [paler(v) for v in range(1, 256)], None
            ramp = ((0, (0, 0, 0)), (60, (12, 26, 84)), (110, (36, 76, 190)), (160, (92, 150, 246)), (205, (150, 200, 255)), (256, (206, 230, 255)))
            def burning(v):   # what burns as it dies burns blue, by its brightness
                r, g, b = rgb[v]
                bright_ = (3 * r + 5 * g + 2 * b) // 10
                if bright_ < 170 and (r < 1.25 * b or r < 60):
                    return shade[v]
                (x0, c0), (x1, c1) = next((p, q) for p, q in zip(ramp, ramp[1:]) if p[0] <= bright_ < q[0])
                want = [m + (n - m) * (bright_ - x0) / (x1 - x0) for m, n in zip(c0, c1)]
                return min(range(1, 255), key=lambda c: sum((x - y) ** 2 for x, y in zip(rgb[c], want)))
            fire = [0] + [burning(v) for v in range(1, 256)]
            for rec in [r for r in arecs if r[0][:2] == of and r[0].endswith("HTH")]:
                mode = rec[0][2:4]
                looks = dc6.read(open(os.path.join(home, of, "TR", "%sTRLIT%sHTH.dc6" % (of, mode)), "rb").read())
                dirs = [[(f[0], f[1], [[v and (fire if burns and mode == "DT" else shade)[v] for v in line] for line in f[2]], f[3], f[4]) for f in d] for d in looks]
                stands = dirs[facing][0][2] if mode == "NU" else stands
                cof = open(os.path.join(home, of, "COF", "%s%sHTH.cof" % (of, mode)), "rb").read()
                mode = "S2" if rises and mode == "S1" else mode   # what it did of its own there it does in the next
                for m, ds in [(mode, dirs)] + ([("S1", [d[::-1] for d in dirs])] if rises and mode == "DT" else []):
                    for path, data in ((("TR", "%sTRLIT%sHTH.dc6" % (tk, m)), dc6.write(ds)), (("COF", "%s%sHTH.cof" % (tk, m)), cof)):
                        path = os.path.join(home, tk, *path)
                        os.makedirs(os.path.dirname(path), exist_ok=True)
                        with open(path, "wb") as fh:
                            fh.write(data)
                    arecs.append(["%s%sHTH" % (tk, m), rec[1], {"WL": 384, "RN": 448, "S1": 230 if rises else rec[2]}.get(m, rec[2])] + rec[3:])
            return stands
        def bust_of(face, rows=1):   # his head and his shoulders, for the count in the corner
            top = next(y for y, line in enumerate(face) if sum(bool(v) for v in line) > 5)
            across = sorted(x for line in face[top + 2:top + 2 + rows] for x, v in enumerate(line) if v)
            mid = across[len(across) // 2]
            bust = [[line[x] if 0 <= x < len(line) else None for x in range(mid - 24, mid + 24)] for line in ([[]] * 8 + face)[top:top + 56]]
            return 48, len(bust), bust
        def raised_row(monster, key, name, tk, life, blow, **cols):
            """his row: the Necromancer's skeleton's (its pet AI, the player's side), and his body, which leaves no corpse to raise again"""
            bones = next(r for r in cr if r and r[0] == "necroskeleton")
            pet = dict(zip(ch, bones + [""] * (len(ch) - len(bones))))
            pet.update({"Id": key, "BaseId": key, "NextInClass": "", "hcIdx": "", "MonStatsEx": key, "NameStr": name, "Code": tk, "MonSound": monster[msh.index("MonSound")],
                        "UMonSound": monster[msh.index("UMonSound")], "Velocity": "8", "Run": "10", "ToBlock": "20", "ToBlock(N)": "20", "ToBlock(H)": "20"})
            for x, hp in zip(("", "(N)", "(H)"), life):
                pet.update({k + x: v for k, v in (("minHP", hp), ("maxHP", hp), ("MinHP", hp), ("MaxHP", hp), ("A1MinD", blow[0]), ("A1MaxD", blow[1]), ("A2MinD", blow[0]), ("A2MaxD", blow[1])) if k + x in ch})
            msr.append([pet.get(c, "") for c in msh])
            body = dict(zip(m2h, next(r for r in m2r if r[0] == monster[msh.index("MonStatsEx")])))
            body.update({"Id": key, "corpseSel": "", "revive": "", "Bleed": "", "localBlood": "", "KnockDist": ""}, **cols)
            m2r.append([body.get(c, "") for c in m2h])
        if "Shadowfang" in cut:
            # the sword Fleshdoom drops: a base of its own, the bastard sword's, so that no other sword is taken for it, made for no other drop and worth
            # nothing to a shop (cut_quests.json noSell); the one that dropped anywhere goes
            wp = os.path.join(a.out, "patches", "base", "weapons.patch.txt")
            wh, wr = read(wp)
            blade = dict(zip(wh, next(r for r in wr if r[wh.index("code")] == "e7f")))
            blade.update({k: v for k, v in {"code": "dsf", "namestr": "Shadowfang", "spawnable": "0", "rarity": "0", "cost": "0", "gamble cost": "0", "normcode": "dsf", "ubercode": "dsf", "ultracode": "dsf"}.items() if k in wh})
            wr.append([blade.get(c, "") for c in wh])
            write(wp, wh, wr)
            up_ = os.path.join(a.out, "patches", "base", "uniqueitems.patch.txt")
            uh_, ur_ = read(up_)
            loose = next(r for r in ur_ if r[0] == "Heirloom Shadowfang")
            fang = dict(zip(uh_, loose))
            fang.update({"index": "Shadowfang", "code": "dsf", "cost mult": "0", "cost add": "0"})
            loose[uh_.index("enabled")] = "0"
            ur_.append([fang.get(c, "") for c in uh_])
            write(up_, uh_, ur_)
            report.append("uniqueitems\tShadowfang: Fleshdoom's, on a base of its own (dsf)")
        if "The Butcher's Chamber" in cut:
            # the Butcher of the old chamber (owner, 2026-12-29: "a stronger butcher fight"; tools/old_butcher.py): Diablo's own, bigger and bloodier
            import old_butcher
            old_butcher.main(a.out, a.d2_pal, BUTCHER_TOKEN, msh, msr, m2h, m2r, arecs)
            uh_, ur_ = read(os.path.join(a.out, "patches", "base", "uniqueitems.patch.txt"))
            old_butcher.hoard(a.out, uh_, ur_, "The Fallen Angel" in cut)
            report.append("monstats\t%s: the Butcher of his old chamber" % old_butcher.ID)
        if "Horazon's Sanctum" in cut:
            import old_butcher
            old_butcher.demons(msh, msr)
            report.append("monstats\tBlacktongue (2), Grimspike (2): Horazon's two demons, of dungeon level 8")
        if "Lights in the Wood" in cut:
            import old_butcher
            old_butcher.andariel(a.out, a.d2_pal, next(free), msh, msr, m2h, m2r, arecs)
            report.append("monstats\t%s: Andariel, bigger and crimson" % old_butcher.ANDARIEL)
        if "The Fallen Angel" in cut:
            import old_butcher
            old_butcher.izual(a.out, a.d2_pal, next(free), msh, msr, arecs)
            report.append("monstats\tIzual: the Balrog, bigger, ashen blue, with its fire")
        if "Tremain's Charge" in cut:
            # Lightforge as Tremain gives it on Normal: the same powers on the mace of that difficulty, worn at its base's level (the one that drops is Hell's)
            up_ = os.path.join(a.out, "patches", "base", "uniqueitems.patch.txt")
            uh_, ur_ = read(up_)
            mace = dict(zip(uh_, next(r for r in ur_ if r[0] == "Lightforge")))
            mace.update({"index": "Lightforge (Normal)", "code": "e88", "lvl": "29", "lvl req": "29", "rarity": "0", "cost add": "20000"})
            ur_.append([mace.get(c, "") for c in uh_])
            write(up_, uh_, ur_)
            with open(os.path.join(a.out, "data", "darkening", "tremain.txt"), "w", newline="") as f:
                f.write("Tremain's Charge is in this pack\r\n")
            report.append("uniqueitems\tLightforge (Normal): Tremain's gift on Normal")
        if "The Strange Map" in cut:
            # Diablo when the hour is gone: a quarter more life and damage (owner, 2026-12-01); and the map itself, picked up and read as the Cathedral Map
            lord = dict(zip(msh, next(r for r in msr if r[0] == "The Dark Lord")))
            lord.update({"Id": "The Dark Lord (2)", "BaseId": "The Dark Lord (2)", "NextInClass": ""})
            for c in msh:
                if re.match(r"(min|max)HP|(A1|A2|S1|El[123])M(in|ax)D", c, re.I) and lord.get(c):
                    lord[c] = str(round(int(lord[c]) * 1.25))
            msr.append([lord.get(c, "") for c in msh])
            cp = os.path.join(a.out, "patches", "base", "misc.patch.txt")
            ch_, cr_ = read(cp)
            cathedral, stars = (next(r for r in cr_ if r[ch_.index("code")] == c) for c in ("d16", "dsm"))
            for c in ("useable", "flippyfile", "dropsound", "usesound", "dropsfxframe"):
                if c in ch_:
                    stars[ch_.index(c)] = cathedral[ch_.index(c)]
            write(cp, ch_, cr_)
            with open(os.path.join(a.out, "data", "darkening", "strange_map.txt"), "w", newline="") as f:
                f.write("the Strange Map is in this pack\r\n")
            report.append("monstats\tThe Dark Lord (2): Diablo at the height of his power")
        if "Shadowfang" in cut:
            import old_butcher
            old_butcher.fleshdoom(a.out, a.d2_pal, next(free), msh, msr, arecs)
            report.append("monstats\tFleshdoom: Hellfire's Flesh Thing, bigger, raw red and quick")
        if trees and any(r[skh.index("skill")] == "darkening:King's Guard" for r in skr):
            # Diablo's Skeleton Captain as the King's Guard, his red bones white so that he isn't taken for one of the captains he fights: the Necromancer's
            # skeleton's row (its pet AI, the player's side), a body of his own that leaves no corpse to raise again. His walk is quickened to keep up
            captain = next(x for x in msr if x[0] == "Skeleton Captain")
            guard = raised_look(captain, GUARD_TOKEN, 1.25, (232, 222, 196), 1.12)
            raised_row(captain, "darkening_guard_pet", "King's Guard", GUARD_TOKEN, ("40", "60", "84"), ("3", "6"))
            pet_types.append(("darkening_guard", "Guard", bust_of(guard), 44, {}))
            report.append("monstats\tdarkening_guard_pet: Diablo's Skeleton Captain as the King's Guard")
        if trees and any(r[skh.index("skill")] == "darkening:Fallen Knight" for r in skr):
            # Diablo's black knight as Lachdanan's fallen knight, the gold of his armour silver and his fire a ghost's; he stands up out of the fire the black knights die in
            black = next(x for x in msr if x[0] == "Black Knight")
            knight = raised_look(black, KNIGHT_TOKEN, 1.08, (196, 212, 240), 1.15, facing=3, rises=True, burns=True)
            raised_row(black, "darkening_knight_pet", "Fallen Knight", KNIGHT_TOKEN, ("300", "450", "630"), ("40", "60"), mS1="1", dS1="8", Light="4", **{"light-r": "150", "light-g": "185", "light-b": "255"})
            pet_types.append(("darkening_knight", "DarkeningKnight", bust_of(knight, 24), 44, {}))
            report.append("monstats\tdarkening_knight_pet: Diablo's black knight as the Fallen Knight")
        if trees and any(r[skh.index("skill")] == "darkening:The Mad King" for r in skr):
            # Leoric himself, in his own colours: he is put together again as he fell apart, and raises his dead as he did against the player
            leoric = next(x for x in msr if x[0] == "Skeleton King")
            king = raised_look(leoric, KING_TOKEN, 99, (0, 0, 0), 1, facing=1, rises=True)
            raised_row(leoric, "darkening_king_pet", "Skeleton King", KING_TOKEN, ("800", "1200", "1700"), ("80", "120"), mS1="1", dS1="8", mS2="1", dS2="8", Light="6", **{"light-r": "255", "light-g": "120", "light-b": "70"})
            pet_types.append(("darkening_king", "DarkeningLeoric", bust_of(king, 24), 44, {}))
            pet_types.append(("darkening_court", "DarkeningCourt", bust_of(guard), 44, {}))
            report.append("monstats\tdarkening_king_pet: the Skeleton King as The Mad King")
        if pet_types:   # Raven's row with their name, and a picture in Raven's gilt frame
            icons = [MPQ(os.path.join(a.d2_data, n)) for n in ("Patch_D2.mpq", "d2exp.mpq", "d2data.mpq")]
            eh, er = read_text(read_first(icons, "data\\global\\excel\\pettype.txt").decode("latin-1"))
            w, h, gilt = dc6.read(read_first(icons, "data\\global\\ui\\hireables\\raven.dc6"))[0][0][:3]
            BLACK, rows_ = 172, []
            for key, label, (bw, bh, picture), middle, cols in pet_types:
                row = dict(zip(eh, next(x for x in er if x[0] == "raven")))
                row.update(dict({"pet type": key, "name": label, "baseicon": key, "idx": ""}, **cols))
                rows_.append([row.get(c, "") for c in eh])
                left, top = bw // 2 - w // 2, bh * middle // 100 - h // 2
                frame = [[v if not (4 <= x < w - 3 and 4 <= y < h - 4) else
                          (picture[y + top][x + left] if 0 <= y + top < bh and 0 <= x + left < bw else None) or BLACK
                          for x, v in enumerate(line)] for y, line in enumerate(gilt)]
                path = os.path.join(a.out, "data", "global", "ui", "hireables", key + ".dc6")
                os.makedirs(os.path.dirname(path), exist_ok=True)
                with open(path, "wb") as fh:
                    fh.write(dc6.write([[(w, h, frame)]], offset=lambda w_, h_: (0, 0)))
            write(os.path.join(a.out, "patches", "base", "pettype.patch.txt"), eh, rows_)
        if trees:
            # a blow that knocks back throws Diablo's monsters one square, as his do (M_GetKnockback), in their hit animation
            # (Iblis-Engine 0603's KnockDist); without the mode they only flinched (found 2026-12-24; 1.0 still so)
            hit, inert = m2h.index("mGH"), m2h.index("inert")
            m2r = [x + ["2" if x[hit] == "1" and x[inert] != "1" else ""] for x in m2r]
            for x in m2r:
                if x[-1]:
                    x[m2h.index("mKB")], x[m2h.index("dKB")] = "1", "8"
            m2h = m2h + ["KnockDist", "RisesWhole"]
            # his dead climb out of the ground from the first picture of it (Iblis-Engine 0634); Diablo II begins a new monster's at any
            m2r = [x + ["1" if x[0] in ("darkening_guard_pet", "darkening_knight_pet", "darkening_king_pet") else ""] for x in m2r]
            # Diablo's common monsters can be blinded, taunted, frightened and confused as Diablo II's can; his bosses can't, as
            # Andariel, Duriel, Mephisto, Diablo and Baal can't
            sw, ai = msh.index("switchai"), msh.index("AI")
            fixed = [msh.index(c) for c in ("boss", "primeevil", "npc")]
            n = 0
            for x in msr:
                if x[msh.index("killable")] == "1" and not any(x[i] == "1" for i in fixed) and x[ai] not in BOSS_AIS:
                    x[sw] = "1"
                    n += 1
            report.append("monstats\t%d of Diablo's monsters with switchai 1" % n)
            # what a blow with each shield does, for Ricochet Shield: its Diablo II match's, which Smite uses (armor.txt, the first mindam and maxdam)
            dh, *dr = [l.split("\t") for l in arch.read("data\\global\\excel\\armor.txt").decode("latin-1").splitlines()]
            d2 = {x[dh.index("code")]: x for x in dr if len(x) > 1}
            match = {"Buckler": "buc", "Small Shield": "sml", "Large Shield": "lrg", "Kite Shield": "kit", "Tower Shield": "tow", "Gothic Shield": "gts"}
            ah, ar = read(os.path.join(a.out, "patches", "base", "armor.patch.txt"))
            for c in ("mindam", "maxdam", "StrBonus"):
                if c not in ah:
                    ah = ah + [c]
                    ar = [x + [""] for x in ar]
            for x in ar:
                tier = next((t for t in ("ubercode", "ultracode") if x[ah.index("code")] == x[ah.index(t)]), "normcode")
                if x[ah.index("type")] == "shie" and x[ah.index("name")] in match:
                    m = d2[d2[match[x[ah.index("name")]]][dh.index(tier)]]
                    for c in ("mindam", "maxdam", "StrBonus"):
                        x[ah.index(c)] = m[dh.index(c)]
            write(os.path.join(a.out, "patches", "base", "armor.patch.txt"), ah, ar)
            # a missile whose least damage comes to 0 does none at all (Diablo II's MISSMODE_RollDamageValue), so the least percent that
            # comes to a whole point: the four succubi's flares did nothing on Normal
            ml = [l.split("\t") for l in arch.read("data\\global\\excel\\monlvl.txt").decode("latin-1").splitlines()]
            for x in msr:
                g = lambda c: x[msh.index(c)] if c in msh else ""
                for i in ("1", "2", "3"):
                    for suf in ("", "(N)", "(H)"):
                        lo = "El%sMinD%s" % (i, suf)
                        if g("noRatio") == "1" or not g("El%sMode" % i) or not g(lo) or not float(g("El%sMaxD%s" % (i, suf)) or 0):
                            continue
                        dm = float(ml[1 + int(g("Level" + suf) or g("Level"))][ml[0].index("L-DM" + suf)])
                        if dm * float(g(lo)) < 100 <= dm * float(g("El%sMaxD%s" % (i, suf))):
                            x[msh.index(lo)] = str(-int(-100 // dm))
        for t, (h, rr) in (("monstats", (msh, msr)), ("monstats2", (m2h, m2r)), ("monai", (aih, air))):
            write(os.path.join(a.out, "patches", "base", "%s.patch.txt" % t), h, rr)
            report.append("%s\t%d rows (Diablo I's monsters)" % (t, len(rr)))
        with open(os.path.join(a.out, "animdata", "darkening_monsters.txt"), "w", newline="") as f:
            f.write("CofName\tFramesPerDirection\tAnimationSpeed\t" + "\t".join("FrameData%03d" % i for i in range(144)) + "\r\n")
            for r in arecs:
                f.write("\t".join(str(v) for v in r + [0] * (147 - len(r))) + "\r\n")
        for line in mreport:
            deferred.append("monstats\t%s" % line)

    os.makedirs(os.path.join(a.out, "strings"), exist_ok=True)
    if trees and d2t:
        class_items(a.mod, a.out, strings, d2_itemtypes, report)
        uniques(a.mod, a.out, strings, [l.split("\t")[0] for l in d2t["properties"].split("\r\n")[1:] if l], report)
        shops(a.out, strings, report)
    if trees:
        import errands
        done = errands.build(a.out, strings, cut, read, write, a.art, open(a.d2_pal, "rb").read() if a.d2_pal and a.art and a.d2_data else None,
                             lambda n: read_first([MPQ(os.path.join(a.d2_data, m)) for m in ("Patch_D2.mpq", "d2exp.mpq", "d2data.mpq")], n))
        if done:
            strings["darkening:pegboy27"] = strings["darkening:pegboy27"].replace("Eren boy", "errand boy")   # the machine's hearing
            report.append(done)
        if "The Wandering Trader" in cut:
            import trader
            report.append(trader.build(a.out, strings, read))
    json.dump(strings, open(os.path.join(a.out, "strings", "darkening.json"), "w", encoding="utf-8"),
              ensure_ascii=False, indent=0, sort_keys=True)
    manifest = {
        # the Diablo II classes' build stands beside 1.0 in Mods, with its own profile and characters (2026-12-23)
        "id": "iblis-darkening-2" if trees else "iblis-darkening",
        "name": old["name"] + (" 2 (early build)" if trees else ""),
        "version": "0.2.0" if trees else "0.1.0",
        "engine": ">=0.1 <0.2",
        "kind": "gameplay",
        # for the Mods screen (Iblis-Engine 0120), as Iblis: Resurrected gives them (the owner, 2026-12-16: one exe, the
        # mods chosen there)
        "author": "Iblis Engine",
        "description": ("The four Diablo classes as Diablo II classes: skill trees, and Diablo II's strength for the monsters and items of "
                        "Tristram's dungeons. An early build for testing.\nBuilt from your own Diablo and Hellfire: keep it to "
                        "yourself.") if trees else "Diablo I and Hellfire as they were, played in Diablo II: the Warrior, Rogue, Sorcerer and Monk, Tristram and its 24 "
                       "dungeon levels, with Diablo's monsters, spells, items and quests.\nBuilt from your own Diablo and Hellfire: keep it to yourself.",
        "classes": classes,
        # the Hellfire switch (mod/manifest.json "hellfire", owner 2026-12-03; Iblis-Engine 0435's settings, turned on and
        # off on the Mods screen): native/src/darkening_quests.cpp HellfireOn reads it. Off without hellfire.mpq.
        "settings": [{
            "id": "hellfire",
            "name": "Hellfire",
            "about": "Hellfire's quests, its townsfolk (Lester, Celia, the Complete Nut) and its places (the Hive, the "
                     "Crypt). Off leaves them out of the game; a character's Hellfire progress is kept for when it is on "
                     "again. Hellfire's monsters, the Monk, its spells, items and shrines stay. In multiplayer the host's "
                     "setting holds.",
            "default": "on",
            "needs": "hellfire.mpq",
        }],
        # Diablo's books show their spell from the start (it has no unidentified book); the Darkening's are magic only
        # to carry the spell as a suffix, so they are made identified (Iblis-Engine 0356)
        "identifiedTypes": ["dbok"],
    }
    if places:
        # the interface by place (owner, 2026-12-07; docs/DECISIONS.md): in Old Tristram and its dungeons every class sees
        # Diablo's screens where Diablo has one (Iblis-Engine 0075: so far the character sheet)
        for p in places:
            p["ui"] = "diablo"
            if trees:   # Diablo II's combat for the four too (Diablo's to-hit, block and damage are 1.0's: "hitRule", 0316)
                p.pop("hitRule", None)
                p.pop("walkOnly", None)   # and running in the dungeons (owner, 2026-12-22)
            # Diablo's stairs and town entrances, walked onto, with no portal drawn (owner, 2026-12-08; Iblis-Engine 0134)
            p["exitsAs"] = "stairs"
            # Diablo's drops in the dungeons (docs/AUDIT.md 3.3 step 3): the native monster.drop behaviour
            if a.native and not p.get("town"):
                p["drop"] = "darkening.drop"
            # Diablo took nothing off resistances in Nightmare and Hell (docs/AUDIT.md 3.4; Iblis-Engine 0096)
            if not trees:   # (Diablo II's monsters, Diablo II's penalty)
                p["resistPenalty"] = False
            # Diablo's light around the player in its dungeons: radius 10 (devilution's _pLightRad), not Diablo II's
            # 13 sub-tiles (owner, 2026-12-13; Iblis-Engine 0336). Diablo's light reaches full dark at the radius plus
            # one square (MakeLightTable: LightLvls[r][d] = 15 d / (8 (r + 1)), d in eighths of a square), so 11 squares
            # here, where the engine's light ends at its radius (2026-12-14). The town is lit by day (tools/d1_levels.py).
            if not p.get("town"):
                p["playerLight"] = 11
            # Diablo draws a missile at its art's own brightness, not by the light where it is (scrollrt.cpp DrawMissile:
            # Cl2Draw unless _miLightFlag), the town included (Iblis-Engine 0352). The few it draws lit are none of the
            # pack's: blood star, bone and metal hit, the rhino's and fire man's (no art), and acid's puddle, not made
            # yet: when it is, list its row in the manifest's "litMissiles".
            p["unlitMissiles"] = True
            # Diablo lights every square within a light's radius by its distance alone (lighting.cpp DoLighting), walls
            # included; Diablo II's light stops at walls and left a room's far walls black (seen 2026-12-13 in the
            # Butcher's room; Iblis-Engine 0353)
            p["lightThroughWalls"] = True
            # and keeps each square's brightest light (DoLighting: if (v < dLight) dLight = v), where Diablo II adds the
            # lights up to full: near a few braziers a room was lit full far past the player's own light (the owner,
            # 2026-12-14: "the colors are much brighter in our version"; Iblis-Engine 0368)
            p["brightestLight"] = True
        manifest["places"] = places
        if trees:
            manifest["fixtures"] = [STASH]
        # Diablo's scrolls and book of Town Portal open portals drawn as Diablo's town portal, both ends (owner,
        # 2026-12-18; Iblis-Engine 0433 "townPortalArt"; tools/object_pack.py PORTALS)
        manifest["townPortalArt"] = "darkening:townportal"
        # Diablo's scrolls and Hellfire's runes read from the inventory (a right click) and the belt as Diablo reads them
        # (owner, 2026-12-18: "we need scrolls to work from inventory and belt"; Iblis-Engine 0440): the scrolls of the
        # spells Diablo targets (spelldata sTargeted, skills.darkening.txt d1Targeted) and every rune wait for a click,
        # the others are cast at once at the cursor
        manifest["readScrolls"] = {"targeted": read_scrolls_targeted(a)}
        music_environs(a.out, a.art, places, report)
        if a.layer == "base":
            manifest["uiArt"] = {"charSheet": "Darkening\\CharSheet", "charButtons": "Darkening\\CharButtons",
                                 "controlPanel": "Darkening\\ControlPanel", "controlBulbs": "Darkening\\ControlBulbs",
                                 "controlButtons": "Darkening\\ControlButtons",
                                 "inventoryTable": "data\\darkening\\tables\\inventory_ui.txt",
                                 "questTextBox": "Darkening\\QuestTextBox", "questTextFont": "Darkening\\QuestFont",
                                 "questTextFontTable": "data\\darkening\\tables\\quest_font.txt",
                                 "questLog": "Darkening\\QuestLog", "questLogPent": "Darkening\\QuestPent",
                                 "questLogFont": "Darkening\\SmallFont", "questLogFontGold": "Darkening\\SmallFontGold",
                                 "storeBox": "Darkening\\StoreBox", "storeFontBlue": "Darkening\\SmallFontBlue",
                                 "storeFontRed": "Darkening\\SmallFontRed", "storeSlider": "Darkening\\StoreSlider",
                                 "questLogFontTable": "data\\darkening\\tables\\quest_log_font.txt",
                                 "questLogTitle": "darkening:ui:quests.DrawQuestLog.0",
                                 "questLogClose": "darkening:ui:quests.DrawQuestLog.1",
                                 "pictureDoom": "Darkening\\MapOfDoom"}
            # Diablo's ending (monster.cpp DoEnding): the class's victory movie, then Diabend (Iblis-Engine 0169);
            # loopdend.smk, which Diablo loops under the Catacombs' music until a key, is left out. With a "title",
            # each is on the main menu's cinematics tab of the Darkening's own (Iblis-Engine's cinematicsTab), as are
            # Diablo's and Hellfire's intros (the owner, 2026-12-09)
            gendata = "data\\global\\darkening\\media\\gendata\\"
            ui = "darkening:ui:cinematics."
            manifest["cinematicsTab"] = ui + "tab"
            manifest["cinematics"] = {
                "diablo-intro": {"title": ui + "diablo", "movies": [gendata + "diablo1.smk"]},
                "hellfire-intro": {"title": ui + "hellfire", "movies": [gendata + "hellfire.smk"]},
                "diablo-warrior": {"title": ui + "warrior", "movies": [gendata + "diabvic2.smk", gendata + "diabend.smk"]},
                "diablo-rogue": {"title": ui + "rogue", "movies": [gendata + "diabvic3.smk", gendata + "diabend.smk"]},
                "diablo-sorcerer": {"title": ui + "sorcerer", "movies": [gendata + "diabvic1.smk", gendata + "diabend.smk"]}}
            manifest["cinematics"]["lazarus"] = [gendata + "fprst3.smk"]   # MAI_Lazurus, as the player stands before the altar
            if "The Strange Map" in cut:   # the map's stars, 31 pictures and the red last one (native/src/darkening_quests.cpp), and the film of the hour gone
                manifest["cinematics"]["doom"] = [gendata + "doom.smk"]
                star_maps(a.out, art_root, mtable, manifest["uiArt"])
            if "The Butcher's Chamber" in cut:
                manifest["cinematics"]["butcher-chamber"] = [gendata + "fbutch3.smk"]   # recorded for Diablo and never played
    if a.native:
        # Diablo I's dungeon generators (native/README.md): the places above name darkening.dungeon
        os.makedirs(os.path.join(a.out, "native"), exist_ok=True)
        for dll in ("darkening.dll", "darkening_diablo.dll"):
            shutil.copy(os.path.join(a.native, dll), os.path.join(a.out, "native", dll))
        manifest["native"] = {"library": "native\\darkening.dll", "interface": 1}
    elif any("generate" in p.get("d1", {}) for p in places):
        sys.exit("the Diablo I dungeons need the native libraries: build native/ and pass --native")
    if trees and d2t:
        manifest["itemEffects"] = {"stat": "item_d1effect", "strings": "DarkeningEffect", "once": False}
    # a table's rows are told apart by their first column: a second row of one key takes the first's place in the game, without a word (2026-12-30:
    # ordinary barrels, levers and great chests were gone so)
    base = os.path.join(a.out, "patches", "base")
    for name in sorted(os.listdir(base)):
        if name.endswith(".patch.txt"):
            keys = [r[0] for r in read(os.path.join(base, name))[1]]
            twice = sorted({k for k in keys if keys.count(k) > 1})
            if twice:
                sys.exit("%s: more than one row with the key %s" % (name, ", ".join(twice)))
    json.dump(manifest, open(os.path.join(a.out, "manifest.json"), "w", encoding="utf-8"), indent=2,
              ensure_ascii=False)
    open(os.path.join(a.out, "deferred.txt"), "w", encoding="utf-8").write(
        "table\trow\twhy it is not in the pack yet\n" + "\n".join(deferred) + "\n")

    if a.art:
        for sub in ("data",):
            src = os.path.join(a.art, sub)
            if os.path.isdir(src):
                # not its data\local: the string tables tools/build.py made before the engine's own strings
                # (strings\darkening.json) carry no CRC, and 1.14d halts on them (D2Lang STRTABLE_LoadTblFile, 2026-12-13)
                # nor an _old folder, where files set aside on the owner's PC wait (CLAUDE.md): never part of the mod
                # nor Belzebub's maps as tools/belzebub_maps.py leaves them: a pack has only those its quests play in (tools/d1_duns.py)
                shutil.copytree(src, os.path.join(a.out, sub), dirs_exist_ok=True,
                                ignore=lambda d, names: (["local"] if os.path.samefile(d, src) else []) +
                                [n for n in names if n.lower() == "_old" or n.startswith("bz_")])
        # Diablo's music under data\global\sfx, where Diablo II reads a mod's sounds.txt rows' files (rules/pack.json put
        # it under data\global\darkening\media until 2026-12-10)
        old_music = os.path.join(a.out, "data", "global", "darkening", "media", "music")
        if os.path.isdir(old_music):
            new_music = os.path.join(a.out, "data", "global", "sfx", "darkening", "music")
            os.makedirs(new_music, exist_ok=True)
            for fn in os.listdir(old_music):
                shutil.move(os.path.join(old_music, fn), os.path.join(new_music, fn))
            os.rmdir(old_music)
        if trees and (a.preview_skills or "Bell of Light" not in spell_pack.WAITING):   # the Bell of Light's toll, which neither game has (tools/toll.py)
            import toll
            path = os.path.join(a.out, "data", "global", "sfx", "darkening", "sfx", "misc", "toll.wav")
            os.makedirs(os.path.dirname(path), exist_ok=True)
            toll.toll(path)
            path = os.path.join(a.out, "patches", "base", "sounds.patch.txt")
            soh, sor = read(path)
            own = list(next(r for r in sor if r[0] == "darkening:resur"))
            own[0], own[soh.index("FileName")] = "darkening:toll", "darkening\\sfx\\misc\\toll.wav"
            write(path, soh, sor + [own])
        # Diablo's sounds, most of them 8-bit, in the one format Diablo II plays (tools/d2_wav.py)
        import d2_wav
        n = sum(d2_wav.convert_tree(os.path.join(a.out, "data", "global", d)) for d in ("sfx", os.path.join("darkening", "media")))
        report.append("sounds\t%d rewritten as 16-bit 22,050 Hz, the format Diablo II plays" % n)
        # the items' inventory pictures and drop animations keep Diablo's colour numbers in the art pack; Diablo II
        # draws them in its own palette, so they go to their nearest Diablo II colours (Diablo's town palette, whose
        # upper half every level shares, as the monsters' and the panels')
        if a.d2_pal:
            import player_sprites as ps_mod
            table = ps_mod.remap_table(os.path.join(a.art, "data", "global", "darkening", "art", "pal",
                                                    "levels_towndata_town.dat"), a.d2_pal)
            n = 0
            for d in ("inv", "flp"):
                folder = os.path.join(a.out, "data", "global", "items", "darkening", d)
                for fn in sorted(os.listdir(folder)) if os.path.isdir(folder) else []:
                    if fn.lower().endswith(".dc6"):
                        remap_dc6(os.path.join(folder, fn), table)
                        n += 1
            report.append("item pictures and drop animations\t%d in Diablo II's colours" % n)
        # pictures cut to their pixels sit off their squares (Diablo II draws them from the squares' corner): the owner,
        # 2026-12-09, and again 2026-12-17, when packs had been built from pictures older than translate_items.py's
        # full_picture
        import dc6
        folder = os.path.join(a.out, "data", "global", "items", "darkening", "inv")
        cropped = []
        for fn in sorted(os.listdir(folder)) if os.path.isdir(folder) else []:
            if fn.lower().endswith(".dc6"):
                w, h = dc6.read(open(os.path.join(folder, fn), "rb").read())[0][0][:2]
                if w % 28 or h % 28:
                    cropped.append(fn)
        if cropped:
            raise SystemExit("%d item pictures aren't whole squares of 28 pixels (%s ...): run tools/translate_items.py again"
                             % (len(cropped), ", ".join(cropped[:3])))
        folder = os.path.join(a.out, "data", "global", "items", "darkening", "flp")
        n = sum(stretch_dc6(os.path.join(folder, fn)) for fn in sorted(os.listdir(folder)) if fn.lower().endswith(".dc6")) \
            if os.path.isdir(folder) else 0
        report.append("drop animations\t%d made %d frames, the last the item at rest (Diablo II's floor frame)" % (n, ITEM_DROP_FRAMES))
    if os.path.exists(os.path.join(a.out, "patches", "base", "monstats.patch.txt")):
        monster_fades.run(a.out)   # the fading monsters' fade out (Iblis-Engine 0429)
    native_only_items(a.out, report)
    unique_pictures(a.mod, a.out, report)
    if trees:
        area_levels(a.mod, a.out, report)
        with open(os.path.join(a.out, "data", "darkening", "strength.txt"), "w", encoding="utf-8", newline="") as fh:
            fh.write(strength_rows(a.mod, a.out))
        report.append("strength\tdrops with Diablo II's levels, tiers and rares (data/darkening/strength.txt)")
    extra = ((), ())
    if trees and a.art and a.d2_pal:
        import unused_pictures
        extra = unused_pictures.write(a.art, a.d2_pal, a.out)
        report.append("pictures\t%d of Diablo's that 1.0 has no item for" % len(extra[0]))
        if a.private:   # the owner's own pack keeps them, as Diablo II's pictures
            extra = ((), ())
    if a.convert:
        convert_pack(a.out, a.convert, report, extra)
    print("\n".join(report))
    print("%d strings, %d classes, %d deferred lines (deferred.txt)" % (len(strings), len(classes), len(deferred)))


# Where the converter looks for the player's Diablo and Hellfire (Iblis-Engine docs/MODDING.md, "Converted files"): the
# game's folder and a hellfire folder in it, then GOG's install of Diablo (id 1412601690) and its hellfire folder
# d2data.mpq: Diablo II's own, in the game's folder, for its Act I palette (the colours the redrawn art is changed to)
CONVERT_SOURCES = [{"file": "DIABDAT.MPQ"}] + [{"file": f, "optional": True}
                                                for f in ("hellfire.mpq", "hfmonk.mpq", "hfmusic.mpq", "hfvoice.mpq")] \
    + [{"file": "d2data.mpq"}]
CONVERT_SEARCH = [{"folder": ""}, {"folder": "hellfire"},
                  {"registry": "SOFTWARE\\GOG.com\\Games\\1412601690", "value": "path"},
                  {"registry": "SOFTWARE\\GOG.com\\Games\\1412601690", "value": "path", "folder": "hellfire"}]


def convert_pack(out, convert_build, report, extra=((), ())):
    """The pack for players (docs/CONVERTER.md): the converter and its recipe in, what the recipe makes out, and the
    manifest's "convert", its version a checksum of the converter and the recipe so a change makes the cache afresh.
    extra: more lines for recipe.txt and expected.txt (the unused pictures of --classes diablo2, tools/unused_pictures.py)."""
    import zlib
    here = os.path.dirname(os.path.abspath(__file__))
    recipe_dir = os.path.join(here, "..", "mod", "convert")
    os.makedirs(os.path.join(out, "convert"), exist_ok=True)
    os.makedirs(os.path.join(out, "native"), exist_ok=True)
    crc = 0
    for name, src, dst in (("darkening_convert.dll", convert_build, "native"), ("recipe.txt", recipe_dir, "convert"),
                           ("expected.txt", recipe_dir, "convert")):
        data = open(os.path.join(src, name), "rb").read()
        if name.endswith(".txt"):
            data += "".join(l + "\n" for l in extra[name == "expected.txt"]).encode("latin-1")
        crc = zlib.crc32(data, crc)
        open(os.path.join(out, dst, name), "wb").write(data)
    left = 0
    # a file this build has otherwise than 1.0's, which the converter makes (--classes diablo2's icons), stays in: the mod's
    # own files come before the converted ones
    expected = {}
    for line in open(os.path.join(out, "convert", "expected.txt"), encoding="latin-1"):
        f = line.rstrip("\n").split("\t")
        if len(f) == 3 and not line.startswith("#"):
            expected[f[0].lower()] = int(f[2], 16)
    kept = []
    # what only the build reads: the level steps' JSON (tools/convert_levels.py) and the menu step's report
    # (tools/convert_ui.py). The game reads the levels' DUN, TIL, SOL and AMP (native/src/darkening_native.cpp) and the
    # menu pictures, never these, and they hold Diablo's level layouts
    # nor the previews of the inventory panels (tools/classic_inventory.py's PNGs), pictures nothing reads
    for folder, ext in ((("data", "global", "darkening", "art", "levels"), ".json"),
                        (("data", "global", "darkening", "art", "ui_art"), ".json"),
                        (("data", "global", "darkening", "art"), ".png")):
        for dirpath, _, files in os.walk(os.path.join(out, *folder)):
            for fn in files:
                if fn.lower().endswith(ext):
                    os.remove(os.path.join(dirpath, fn))
                    left += 1
    for line in open(os.path.join(out, "convert", "recipe.txt"), encoding="latin-1"):
        f = line.rstrip("\n").split("\t")
        if len(f) < 4 or line.startswith("#"):
            continue
        path = os.path.join(out, *f[1].split("\\"))
        if os.path.exists(path):
            want = expected.get(f[1].lower())
            if want is not None and zlib.crc32(open(path, "rb").read()) & 0xFFFFFFFF != want:
                kept.append(f[1])
                continue
            os.remove(path)
            left += 1
    if kept:
        report.append("converter\t%d files kept, not 1.0's: %s" % (len(kept), ", ".join(sorted(kept)[:12])))
    mpath = os.path.join(out, "manifest.json")
    manifest = json.load(open(mpath, encoding="utf-8"))
    manifest["convert"] = {"library": "native\\darkening_convert.dll", "version": "%08x" % (crc & 0xFFFFFFFF),
                           "sources": CONVERT_SOURCES, "search": CONVERT_SEARCH}
    json.dump(manifest, open(mpath, "w", encoding="utf-8"), indent=2, ensure_ascii=False)
    report.append("converter\t%d files left out for the player's machine to make (version %08x)" % (left, crc & 0xFFFFFFFF))


if __name__ == "__main__":
    main()
