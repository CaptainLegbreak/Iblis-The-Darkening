#!/usr/bin/env python3
"""Diablo's item to-hit as a percent again (owner, 2026-12-10: Diablo's combat for Diablo's classes; docs/AUDIT.md 2.3).

The design layer turned Diablo's "+% to hit" into Diablo II's flat attack rating (rules/items.json, scale 'fit').
Diablo's classes now roll their to-hit by Diablo's rule (Iblis-Engine 0316, native/src/darkening_spells.cpp
HitChance), which adds the items' to-hit as Diablo's percent: item_tohit_percent, Diablo II's property att%.
This rewrites every att property of mod/excel/magicprefix.txt, magicsuffix.txt and uniqueitems.txt that comes from
one of Diablo's to-hit powers as att% with Diablo's own numbers (Hellfire 1.01, devilution items.cpp SaveItemPower):

- IPL_TOHIT / IPL_TOHIT_CURSE: the affix's own range (the curse's negated);
- IPL_TOHIT_DAMP: the to-hit part Diablo picks by the damage range's low end (20: 1-5, 36: 6-10, 51: 11-15,
  66: 16-20, 81: 21-30, 96: 31-40, 111: 41-50, 126: 51-75, 151: 76-100); IPL_TOHIT_DAMP_CURSE: 25: 1-5,
  50: 6-10, negated;
- uniques (UniqueItemList, by the side table's d1Name): their IPL_TOHIT and IPL_TOHIT_CURSE values.

Diablo II's classes read att% as a percent more attack rating, not a chance: the cost of one rule for all classes.

  python tools/d1_tohit.py            # rewrites the three tables
  python tools/d1_tohit.py --check    # prints what would change, writes nothing
"""
import argparse
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from d1_affix_numbers import read, write, EXCEL  # noqa: E402
from d1_monster_numbers import preprocess, DEV, DEFINES  # noqa: E402

DAMP = {20: (1, 5), 36: (6, 10), 51: (11, 15), 66: (16, 20), 81: (21, 30), 96: (31, 40), 111: (41, 50),
        126: (51, 75), 151: (76, 100)}
DAMP_CURSE = {25: (1, 5), 50: (6, 10)}


def uniques():
    """{UIName: (lo, hi)} for Diablo's uniques with a to-hit power (the curse's negated)."""
    text = preprocess(open(os.path.join(DEV, "Source", "itemdat.cpp"), encoding="latin-1").read(), DEFINES)
    body = text[text.index("UniqueItemList[]"):]
    out = {}
    for m in re.finditer(r'\{\s*"([^"]+)"\s*,\s*\w+\s*,\s*(-?\d+)\s*,\s*(\d+)\s*,\s*(-?\d+)\s*,(.*?)\}', body):
        name, count = m.group(1), int(m.group(3))
        parts = [x.strip() for x in m.group(5).split(",") if x.strip()]
        for k in range(min(count, len(parts) // 3)):
            power, p1, p2 = parts[3 * k], int(parts[3 * k + 1]), int(parts[3 * k + 2])
            if power == "IPL_TOHIT":
                out[name] = (p1, p2)
            elif power == "IPL_TOHIT_CURSE":
                out[name] = (-p2, -p1)
    return out


def affix_range(power, lo, hi):
    if power == "TOHIT":
        return lo, hi
    if power == "TOHIT_CURSE":
        return -hi, -lo
    if power == "TOHIT_DAMP":
        return DAMP.get(lo)
    if power == "TOHIT_DAMP_CURSE":
        r = DAMP_CURSE.get(lo)
        return r and (-r[1], -r[0])
    return None


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--check", action="store_true", help="print the changes, write nothing")
    a = ap.parse_args()
    ui = uniques()
    total = 0
    for table, slots, prop, mn, mx in (("magicprefix", 3, "mod%dcode", "mod%dmin", "mod%dmax"),
                                       ("magicsuffix", 3, "mod%dcode", "mod%dmin", "mod%dmax"),
                                       ("uniqueitems", 12, "prop%d", "min%d", "max%d")):
        path = os.path.join(EXCEL, table + ".txt")
        raw, rows = read(path)
        _, side = read(os.path.join(EXCEL, table + ".darkening.txt"))
        head, shead = rows[0], side[0]
        sides = [dict(zip(shead, r)) for r in side[1:] if r and r[0]]
        n = 0
        body = [r for r in rows[1:] if r and r[0]]
        if len(body) != len(sides):
            sys.exit("%s: %d rows, its side table %d" % (table, len(body), len(sides)))
        for row, s in zip(body, sides):
            if row[0] != s[shead[0]]:
                sys.exit("%s: row %r against side row %r" % (table, row[0], s[shead[0]]))
            if table == "uniqueitems":
                want = ui.get(s.get("d1Name", ""))
            else:
                try:
                    want = affix_range(s.get("d1Power", ""), int(s.get("d1Min") or 0), int(s.get("d1Max") or 0))
                except ValueError:
                    want = None
            if not want:
                continue
            for k in range(1, slots + 1):
                c = head.index(prop % k)
                if c < len(row) and row[c] in ("att", "att%"):
                    new = ["att%", str(want[0]), str(want[1])]
                    old = [row[c], row[head.index(mn % k)], row[head.index(mx % k)]]
                    if new != old:
                        if a.check:
                            print("%s %s: %s -> %s" % (table, row[0], " ".join(old), " ".join(new)))
                        row[c], row[head.index(mn % k)], row[head.index(mx % k)] = new
                        n += 1
                    break
        print("%s: %d to-hit properties made Diablo's percent" % (table, n))
        total += n
        if not a.check:
            write(path, raw, rows)
    return 0


if __name__ == "__main__":
    sys.exit(main())
