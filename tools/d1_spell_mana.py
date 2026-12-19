#!/usr/bin/env python3
"""Diablo's spell mana for 1.0 (owner, 2026-12-10: Diablo's systems for Diablo's classes; docs/AUDIT.md 2.2).

Rewrites the mana columns of mod/excel/skills.txt for every spell Diablo and Hellfire let a player cast, from Hellfire
1.01's spell table (Devilution's Source/spelldat.cpp, built with HELLFIRE) and its GetManaAmount (Source/spells.cpp):
the cost less sManaAdj for each spell level past the first, at least sMinMana.

- mana = sManaCost, lvlmana = -sManaAdj, minmana = sMinMana, manashift 8: Diablo II's (mana + lvlmana x (level - 1)),
  at least minmana, is Diablo's cost.
- Fire Bolt's fall is halved, the half point dropped (adj >>= 1): mana 13 and lvlmana -1 at manashift 7, with the
  engine's ManaWhole 1 (Iblis-Engine 0312) dropping the fraction: 6, 6, 5, 5, 4, ...
- Healing and Heal Other cost Healing's sManaCost plus 2 a character level: the engine's ManaCharLevel 2.
- Resurrect falls by an eighth of its cost a level (sManaCost / 8).
- The book's "Search Spell" and Blood Boil take Search's and Rage's (COPIES).
- A spell whose sManaCost is 255 (all the caster's mana: Hellfire's runes and its three cut scroll spells) is left as
  it is: the runes are their items' and cost nothing.

The classes' share (the Sorcerer half, the Rogue and Monk three quarters, Hellfire 1.01) is each class's
"spellManaPercent" in the manifest (tools/engine_pack.py SPELL_MANA_PERCENT).

  python tools/d1_spell_mana.py            # rewrites mod/excel/skills.txt
  python tools/d1_spell_mana.py --check    # prints what would change, writes nothing
"""
import argparse
import csv
import io
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from d1_monster_numbers import preprocess, DEV, DEFINES  # noqa: E402

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ENGINE_COLS = ["ManaWhole", "ManaCharLevel"]
# rows that are another spell's under a name of their own (docs/DECISIONS.md: the book's Search, and Blood Boil as Rage)
COPIES = {"Search Spell": "Search", "Blood Boil": "Rage"}


def spells():
    """{sNameText: (sManaCost, sManaAdj, sMinMana, id)} from Hellfire's spelldata."""
    text = preprocess(open(os.path.join(DEV, "Source", "spelldat.cpp"), encoding="latin-1").read(), DEFINES)
    body = text[text.index("spelldata[]"):]
    out = {}
    for m in re.finditer(r"\{\s*(SPL_\w+)\s*,\s*(\d+)\s*,\s*\w+\s*,\s*(NULL|\"[^\"]*\")\s*,(.*?)\}\s*,?\s*\n", body):
        name = m.group(3)
        if name == "NULL":
            continue
        rest = [x.strip() for x in re.sub(r"\{[^}]*\}", "M", m.group(4)).split(",")]
        # rest: sSkillText, sBookLvl, sStaffLvl, sTargeted, sTownSpell, sMinInt, sSFX, M (missiles), sManaAdj, sMinMana, ...
        out[name.strip('"')] = (int(m.group(2)), int(rest[8]), int(rest[9]), m.group(1))
    return out


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--check", action="store_true")
    a = ap.parse_args()
    sp = spells()
    path = os.path.join(ROOT, "mod", "excel", "skills.txt")
    raw = open(path, encoding="latin-1", newline="").read()
    rr = list(csv.reader(io.StringIO(raw), delimiter="\t", quoting=csv.QUOTE_NONE))
    h = rr[0]
    for c in ENGINE_COLS:   # the engine's own columns (Iblis-Engine 0312), after the table's
        if c not in h:
            h.append(c)
    ix = {k: i for i, k in enumerate(h)}
    changed, done, left = 0, [], []
    heal_cost = sp["Healing"][0]
    for row in rr[1:]:
        if not row or not row[0]:
            continue
        row.extend([""] * (len(h) - len(row)))
        name = row[ix["skill"]][len("darkening:"):] if row[ix["skill"]].startswith("darkening:") else row[ix["skill"]]
        put = {c: "" for c in ENGINE_COLS}
        name = COPIES.get(name, name)
        if name in sp and sp[name][0] != 255 and (row[ix["mana"]] or row[ix["lvlmana"]]):
            cost, adj, floor, sid = sp[name]
            put.update({"mana": cost, "lvlmana": -adj, "minmana": floor, "manashift": 8})
            if sid == "SPL_FIREBOLT":
                put.update({"mana": 2 * cost + 1, "lvlmana": -adj, "manashift": 7, "ManaWhole": 1})
            elif sid in ("SPL_HEAL", "SPL_HEALOTHER"):
                put.update({"mana": heal_cost, "ManaCharLevel": 2})
            elif sid == "SPL_RESURRECT":
                put["lvlmana"] = -(cost // 8)
            done.append(name)
        elif name in sp:
            left.append(name)
        for k, v in put.items():
            if row[ix[k]] != str(v):
                if a.check:
                    print("%s %s: %s -> %s" % (name, k, row[ix[k]], v))
                row[ix[k]] = str(v)
                changed += 1
    print("%d values changed; Diablo's mana on %d spells: %s" % (changed, len(done), ", ".join(done)))
    if left:
        print("left as they are (no mana in the row, or all mana): %s" % ", ".join(left))
    if not a.check:
        buf = io.StringIO()
        w = csv.writer(buf, delimiter="\t", lineterminator="\r\n" if "\r\n" in raw else "\n", quoting=csv.QUOTE_NONE,
                       escapechar=None, quotechar="\x00")
        w.writerows(rr)
        open(path, "w", encoding="latin-1", newline="").write(buf.getvalue())


if __name__ == "__main__":
    sys.exit(main())
