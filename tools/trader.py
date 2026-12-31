"""The Wandering Trader's wares (The Darkening 2's; docs/CUT_QUESTS.md): data/darkening/trader.txt, the helms, shields and swords of the pack's own tables, which he may ask for
and give. native/src/trader.h reads it."""
import os

KINDS = {"helm": "h", "shie": "s", "swor": "w"}   # itemtypes.txt codes


def build(out, strings, read):
    rows = []
    for table in ("weapons", "armor"):
        head, recs = read(os.path.join(out, "patches", "base", table + ".patch.txt"))
        for r in (dict(zip(head, r)) for r in recs):
            if r["type"] in KINDS and len({r["normcode"], r["ubercode"], r["ultracode"]}) == 3:
                name = strings.get(r["namestr"], r["name"])
                if name != "Dagger":   # a sword by its type only
                    rows.append((r["code"], KINDS[r["type"]], r["level"] or 1, r["normcode"], name))
    path = os.path.join(out, "data", "darkening", "trader.txt")
    with open(path, "w", newline="", encoding="latin-1") as f:
        f.writelines("\t".join(str(c) for c in r) + "\r\n" for r in rows)
    return "trader\t%d helms, shields and swords for the Wandering Trader" % len(rows)
