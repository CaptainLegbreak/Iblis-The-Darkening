#!/usr/bin/env python3
"""Diablo's own item bases for 1.0 (owner, 2026-12-07; docs/AUDIT.md, section 3.3, step 1).

Rewrites the Diablo bases (codes d..) of mod/excel/weapons.txt, armor.txt and misc.txt with Hellfire 1.01's own
numbers from Devilution's AllItemsList (Source/itemdat.cpp, built with HELLFIRE), matched by each row's d1Index
in the .darkening.txt table beside it:

- level: Diablo's iMinMLvl (the lowest monster level that drops the base; Diablo has no item level for a base);
- levelreq 0: Diablo has no level requirements, only Strength, Magic and Dexterity;
- reqstr and reqdex: Diablo's (a base's Magic requirement is Diablo's books' and staves', which the engine's
  item.requirement shows; it is listed, not written);
- damage (one- or two-handed, as the row has it), armour (Diablo's range), durability (0: indestructible);
- cost: Diablo's iValue.

The exceptional (e..) and elite (f..) rows get spawnable 0: 1.0 drops only Diablo's one version of each base. They
stay in the tables for 2.0.

  python tools/d1_item_numbers.py            # rewrites the three tables
  python tools/d1_item_numbers.py --check    # prints the first changes, writes nothing
"""
import argparse
import csv
import io
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from d1_monster_numbers import DEFINES, DEV, ROOT, entries, enums, num, preprocess  # noqa: E402

FIELDS = ["iRnd", "iClass", "iLoc", "iCurs", "itype", "iItemId", "iName", "iSName", "iMinMLvl", "iDurability",
          "iMinDam", "iMaxDam", "iMinAC", "iMaxAC", "iMinStr", "iMinMag", "iMinDex", "iFlags", "iMiscId", "iSpell",
          "iUsable", "iValue", "iMaxValue"]


def load():
    ev = enums(os.path.join(DEV, "enums.h"))
    ev.update({"TRUE": 1, "FALSE": 0})
    text = preprocess(open(os.path.join(DEV, "Source", "itemdat.cpp"), encoding="latin-1").read(), DEFINES)
    return [dict(zip(FIELDS, [num(t, ev) for t in r])) for r in entries(text, "AllItemsList[]")]


def read(path):
    raw = open(path, encoding="latin-1", newline="").read()
    return raw, list(csv.reader(io.StringIO(raw), delimiter="\t", quoting=csv.QUOTE_NONE))


def write(path, raw, rows):
    buf = io.StringIO()
    csv.writer(buf, delimiter="\t", lineterminator="\r\n" if "\r\n" in raw else "\n", quoting=csv.QUOTE_NONE,
               quotechar="\x00").writerows(rows)
    open(path, "w", encoding="latin-1", newline="").write(buf.getvalue())


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--check", action="store_true")
    a = ap.parse_args()
    items = load()
    shown, total, magic = 0, 0, []
    dropped = set()
    for t in ("weapons", "armor", "misc"):
        path = os.path.join(ROOT, "mod", "excel", t + ".txt")
        raw, rr = read(path)
        _, dd = read(os.path.join(ROOT, "mod", "excel", t + ".darkening.txt"))
        h, dh = rr[0], dd[0]
        ix, dix = {k: i for i, k in enumerate(h)}, {k: i for i, k in enumerate(dh)}
        assert len(rr) == len(dd), t
        for row, d in zip(rr[1:], dd[1:]):
            if not row or not row[0]:
                continue
            code = row[ix["code"]]
            put = {}
            if code[:1] in ("e", "f") and t != "misc":
                put["spawnable"] = 0
            elif code[:1] == "d" and d[dix["d1Index"]] not in ("", "-1"):
                it = items[int(d[dix["d1Index"]])]
                assert it["iName"] == d[dix["d1Name"] if "d1Name" in dix else dix["name"]] or t == "misc", (code, it["iName"])
                put["level"] = max(1, it["iMinMLvl"])
                if "levelreq" in ix:
                    put["levelreq"] = 0
                if "reqstr" in ix:
                    put["reqstr"] = it["iMinStr"]
                if "reqdex" in ix:
                    put["reqdex"] = it["iMinDex"]
                if it["iMinMag"]:
                    magic.append("%s (%s) %d" % (row[0], code, it["iMinMag"]))
                if t == "weapons":
                    two = bool(row[ix["2handmindam"]]) and not row[ix["mindam"]]
                    pre = "2hand" if two else ""
                    put[pre + "mindam"], put[pre + "maxdam"] = it["iMinDam"], it["iMaxDam"]
                    if row[ix["2handmindam"]] and row[ix["mindam"]]:
                        put["2handmindam"], put["2handmaxdam"] = it["iMinDam"], it["iMaxDam"]
                if t == "armor":
                    put["minac"], put["maxac"] = it["iMinAC"], it["iMaxAC"]
                if t != "misc":
                    if it["iDurability"]:
                        put["durability"], put["nodurability"] = it["iDurability"], ""
                    else:
                        put["nodurability"] = 1
                put["cost"] = it["iValue"]
            for k, v in put.items():
                v = str(v)
                if row[ix[k]] != v:
                    if a.check and shown < 15:
                        print("%s %s %s: %s -> %s" % (t, code, k, row[ix[k]], v))
                        shown += 1
                    row[ix[k]] = v
                    total += 1
        if not a.check:
            write(path, raw, rr)
        tiers = {r[ix["code"]] for r in rr[1:] if r and r[ix["code"]][:1] in ("e", "f")} if t != "misc" else set()
        dropped |= tiers
    # The exceptional and elite bases out of the Darkening's treasure classes (an entry naming one goes; the rest
    # of the row closes up).
    path = os.path.join(ROOT, "mod", "excel", "treasureclassex.txt")
    raw, rr = read(path)
    h = rr[0]
    pairs = [(h.index("Item%d" % n), h.index("Prob%d" % n)) for n in range(1, 11) if "Item%d" % n in h]
    gone = 0
    for row in rr[1:]:
        if not row or not row[0].startswith("Darkening"):
            continue
        keep = [(row[i], row[p]) for i, p in pairs if row[i] and row[i] not in dropped]
        gone += sum(1 for i, p in pairs if row[i] in dropped)
        for n, (i, p) in enumerate(pairs):
            row[i], row[p] = keep[n] if n < len(keep) else ("", "")
    print("%d treasure class entries naming an exceptional or elite base taken out" % gone)
    if not a.check:
        write(path, raw, rr)
    print("%d values changed" % total)
    print("Bases with a Magic requirement (Diablo's iMinMag; the engine's item.requirement shows it):",
          ", ".join(magic) or "none")


if __name__ == "__main__":
    sys.exit(main())
