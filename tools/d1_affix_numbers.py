#!/usr/bin/env python3
"""Diablo's own affix and unique levels for 1.0 (owner, 2026-12-07; docs/AUDIT.md, section 3.3, step 2).

Rewrites mod/excel/magicprefix.txt, magicsuffix.txt and uniqueitems.txt from the .darkening.txt table beside each,
row by row (each table's rows and its side table's are in the same order; a row whose name differs stops the tool):

- magicprefix and magicsuffix: level = d1Level, Diablo's PLMinLvl (the lowest item level the affix can roll on);
  levelreq 0, because Diablo has no level requirements;
- uniqueitems: lvl = d1Level, Diablo's UIMinLvl; lvl req 0.

The d1Level column is Diablo's (Devilution's PL_Prefix, PL_Suffix and UniqueItemList, Hellfire); the rows Diablo
does not have (the Darkening's own uniques and renamed suffixes) keep the level the Darkening gave them there, and a
row without a d1Level is left as it is. Diablo's lower bound (an affix rolls between half the item's level and the
level, GetItemBonus) is not a table rule in Diablo II: it is the drop's own (section 3.3, step 3).

  python tools/d1_affix_numbers.py            # rewrites the three tables
  python tools/d1_affix_numbers.py --check    # prints what would change, writes nothing
"""
import argparse
import csv
import io
import os
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
EXCEL = os.path.join(ROOT, "mod", "excel")

# table: (its name column, the side table's name column, [(column, value from the side row or a constant)])
TABLES = {
    "magicprefix": ("Name", "Name", [("level", "d1Level"), ("levelreq", 0)]),
    "magicsuffix": ("Name", "Name", [("level", "d1Level"), ("levelreq", 0)]),
    "uniqueitems": ("index", "index", [("lvl", "d1Level"), ("lvl req", 0)]),
}


def read(path):
    raw = open(path, encoding="latin-1", newline="").read()
    return raw, list(csv.reader(io.StringIO(raw), delimiter="\t", quoting=csv.QUOTE_NONE))


def write(path, raw, rows):
    buf = io.StringIO()
    csv.writer(buf, delimiter="\t", lineterminator="\r\n" if "\r\n" in raw else "\n", quoting=csv.QUOTE_NONE,
               escapechar=None, quotechar=None).writerows(rows)
    text = buf.getvalue()
    if not raw.endswith(("\n", "\r\n")):
        text = text.rstrip("\r\n")
    open(path, "w", encoding="latin-1", newline="").write(text)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--check", action="store_true", help="print the changes, write nothing")
    a = ap.parse_args()
    for table, (name, side_name, columns) in TABLES.items():
        path = os.path.join(EXCEL, table + ".txt")
        raw, rows = read(path)
        _, side = read(os.path.join(EXCEL, table + ".darkening.txt"))
        head, side_head = rows[0], side[0]
        ni, si = head.index(name), side_head.index(side_name)
        body = [r for r in rows[1:] if len(r) > ni and r[ni]]
        side_body = [r for r in side[1:] if r and r[si]]
        if len(body) != len(side_body):
            sys.exit("%s: %d rows, its side table %d" % (table, len(body), len(side_body)))
        changed, kept = [], 0
        for row, side_row in zip(body, side_body):
            if row[ni] != side_row[si]:
                sys.exit("%s: row %r against side row %r" % (table, row[ni], side_row[si]))
            if any(isinstance(v, str) and not side_row[side_head.index(v)] for _, v in columns):
                kept += 1
                continue
            for column, value in columns:
                ci = head.index(column)
                new = side_row[side_head.index(value)] if isinstance(value, str) else str(value)
                if row[ci] != new:
                    changed.append((row[ni], column, row[ci], new))
                    row[ci] = new
        print("%s: %d changes in %d rows (%d without Diablo's level, kept)" % (table, len(changed), len(body), kept))
        for c in changed[:6 if a.check else 0]:
            print("  %s %s: %s -> %s" % c)
        if not a.check:
            write(path, raw, rows)


if __name__ == "__main__":
    main()
