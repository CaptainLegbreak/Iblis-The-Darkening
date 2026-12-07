#!/usr/bin/env python3
"""Diablo's own book list for 1.0 (owner, 2026-12-07: Diablo's numbers; docs/AUDIT.md, section 2.3).

Rewrites mod/darkening/books.txt from Devilution's spelldata (Source/spelldat.cpp, built with HELLFIRE): every spell
with a book (sBookLvl not -1), and nothing else, so 1.0's books are Diablo's and Hellfire's exactly:

- spell: the Darkening's skill (darkening:<name>), Search as its book spell "Search Spell";
- d1BookLevel and d1BookCost: Diablo's sBookLvl and sBookCost;
- price: Diablo's sBookCost, as the bases carry Diablo's own prices (tools/d1_item_numbers.py);
- fromLevel (and its Nightmare and Hell columns, the same): the lowest monster level a book of it drops from,
  2 x the book level, since Diablo picks a book's spell from half the monster's level (GetItemAttrs, GetBookSpell);
  tools/engine_pack.py gives it to the spell's book suffix.

The 2.0 list (tools/darkening.py books) had the spells the class trees left over, three of them (Blood Boil, Blood
Ritual, Invisibility) never books in Diablo, and lacked seventeen of Diablo's.

  python tools/d1_book_list.py            # rewrites books.txt
  python tools/d1_book_list.py --check    # prints the list, writes nothing
"""
import argparse
import csv
import io
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from d1_monster_numbers import DEFINES, DEV, ROOT, entries, preprocess  # noqa: E402

BOOKS = os.path.join(ROOT, "mod", "darkening", "books.txt")
SKILLS = os.path.join(ROOT, "mod", "excel", "skills.txt")
AS_SKILL = {"Search": "Search Spell"}   # the Darkening's book spell for Diablo's spell, where its name differs
HEADER = ["spell", "d1BookLevel", "d1BookCost", "price", "fromLevel", "fromLevel(N)", "fromLevel(H)", "d1BookCostFrom"]


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--check", action="store_true", help="print the list, write nothing")
    a = ap.parse_args()
    text = preprocess(open(os.path.join(DEV, "Source", "spelldat.cpp"), encoding="latin-1").read(), DEFINES)
    skills = {r[0] for r in csv.reader(open(SKILLS, encoding="latin-1"), delimiter="\t", quoting=csv.QUOTE_NONE) if r}
    rows = []
    for r in entries(text, "spelldata[]"):
        name, level, cost = r[3].strip('"'), int(r[5]), int(r[16])
        if level < 1:
            continue   # no book (and the NULL spell's 0)
        spell = AS_SKILL.get(name, name)
        if "darkening:" + spell not in skills:
            sys.exit("Diablo's %s has a book and the Darkening no darkening:%s skill" % (name, spell))
        rows.append([spell, str(level), str(cost), str(cost)] + [str(2 * level)] * 3 + [""])
    rows.sort(key=lambda r: (int(r[1]), r[0]))
    old = {r[0] for r in csv.reader(open(BOOKS, encoding="latin-1"), delimiter="\t", quoting=csv.QUOTE_NONE) if r}
    new = {r[0] for r in rows}
    print("%d book spells; added %s; removed %s" % (len(rows), ", ".join(sorted(new - old)) or "none",
                                                     ", ".join(sorted(old - new - {"spell"})) or "none"))
    if a.check:
        for r in rows:
            print("  %-16s book %2s  cost %6s  from monster level %s" % (r[0], r[1], r[2], r[4]))
        return
    raw = open(BOOKS, encoding="latin-1", newline="").read()
    buf = io.StringIO()
    csv.writer(buf, delimiter="\t", lineterminator="\r\n" if "\r\n" in raw else "\n", quoting=csv.QUOTE_NONE,
               escapechar=None, quotechar=None).writerows([HEADER] + rows)
    open(BOOKS, "w", encoding="latin-1", newline="").write(buf.getvalue())


if __name__ == "__main__":
    main()
