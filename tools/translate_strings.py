"""Layer 2 for the text: every Darkening name and line into Diablo II string tables. Run it last.

  python tools/translate_strings.py --game hellfire --d2 <Diablo II>/patch_d2.mpq

Reads the layer 2 and 3 tables (out/d2/tables, out/d2/mod), Diablo I's text arrays (out/tables/<game>/), Diablo
II's own string tables (string.tbl, expansionstring.tbl and patchstring.tbl from the player's archives) and
rules/strings.json. Gives every text a key, writes the keys into the tables where Diablo II looks for them, and
writes out/d2/tables/strings.tsv, out/d2/data/local/lng/<language>/darkening.tbl (the Darkening's strings alone),
patchstring.tbl (Diablo II's with the Darkening's added) and out/d2/tables/strings_report.txt. Never committed.
"""
import argparse
import csv
import json
import os
import sys

sys.path.insert(0, os.path.dirname(__file__))
import tbl  # noqa: E402
from mpq import MPQ  # noqa: E402
from translate_monsters import tsv, write  # noqa: E402

HERE = os.path.dirname(__file__)
PREFIX = "darkening:"


class Fmt(dict):
    def __missing__(self, k):
        return ""


def d2_strings(patch, lang):
    """Diablo II's strings as the game finds them: patchstring over expansionstring over string."""
    folder = os.path.dirname(patch)
    found, patch_entries = {}, []
    for archive, name in ((patch, "patchstring"), (os.path.join(folder, "d2exp.mpq"), "patchstring"),
                          (os.path.join(folder, "d2exp.mpq"), "expansionstring"),
                          (os.path.join(folder, "d2data.mpq"), "string")):
        try:
            data = MPQ(archive).read("data\\local\\lng\\%s\\%s.tbl" % (lang, name))
        except Exception:
            continue
        entries, _ = tbl.read(data)
        if name == "patchstring" and not patch_entries:
            patch_entries = entries
        for k, t in entries:
            found.setdefault(k, t)
    return found, patch_entries


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--game", default="hellfire", choices=("diablo", "hellfire"))
    ap.add_argument("--d2", required=True, help="Diablo II's patch_d2.mpq (its folder holds d2data.mpq, d2exp.mpq)")
    ap.add_argument("--tables", default="out/tables")
    ap.add_argument("--d2out", default="out/d2")
    ap.add_argument("--rules", default=os.path.join(HERE, "..", "rules", "strings.json"))
    a = ap.parse_args()

    R = json.load(open(a.rules, encoding="utf-8"))
    lang = R["language"]
    theirs, patch_entries = d2_strings(a.d2, lang)
    if not theirs:
        raise SystemExit("no Diablo II string tables found beside %s" % a.d2)
    ours, origin, problems, rekeyed, same_as_d2 = {}, {}, [], [], 0

    def add(key, text, where):
        nonlocal same_as_d2
        if key in ours:
            if ours[key] != text:
                problems.append("%s: key %r already gives %r (from %s), not %r" % (where, key, ours[key],
                                                                                 origin[key], text))
            return
        if theirs.get(key) == text:
            same_as_d2 += 1  # Diablo II already says it
        ours[key], origin[key] = text, where

    def key_for(candidate, text, fixed, where):
        if candidate in theirs and theirs[candidate] != text:
            if fixed:
                problems.append("%s: %r is Diablo II's key for %r; kept, so Diablo II's text shows" % (
                    where, candidate, theirs[candidate]))
                return None
            rekeyed.append((candidate, theirs[candidate], text))
            return PREFIX + candidate
        return candidate

    # table columns
    for spec in R["columns"]:
        col = spec["column"]
        for rel in spec["tables"]:
            path = os.path.join(a.d2out, rel)
            if not os.path.exists(path):
                problems.append("%s: missing (run the tool that writes it first)" % rel)
                continue
            rows = tsv(path)
            if not rows:
                continue
            where = "%s %s" % (rel, col)
            for r in rows:
                orig = r.get(col + "Was") or r.get(col, "")
                f = Fmt(r)
                f[col] = orig
                text = spec.get("text", "{%s}" % col).format_map(f).strip()
                if not orig or not text:
                    continue
                key = spec["key"].format_map(f) if spec.get("key") else \
                    key_for(text if spec.get("into") else orig, text, spec.get("fixed"), where)
                if key is None:
                    continue
                if spec.get("max_length") and len(key) > spec["max_length"]:
                    problems.append("%s: %r is longer than %d characters" % (where, key, spec["max_length"]))
                add(key, text, where)
                if spec.get("into"):
                    r[spec["into"]] = key
                elif key != orig:
                    r[col], r[col + "Was"] = key, orig
                elif r.get(col + "Was"):
                    r[col], r[col + "Was"] = orig, ""
            write(path, rows)
    # lists of lines (the store windows)
    for spec in R["lists"]:
        path = os.path.join(a.d2out, spec["table"])
        rows = tsv(path)
        for r in rows:
            keys = []
            for line in (r.get(spec["column"]) or "").split(spec["split"]):
                line = line.strip()
                if line:
                    k = key_for(line, line, False, spec["table"])
                    add(k, line, "%s %s" % (spec["table"], spec["column"]))
                    keys.append(k)
            r[spec["into"]] = "|".join(keys)
        write(path, rows)
    # skill texts
    S = R["skills"]
    sk = {r["Id"]: r for r in tsv(os.path.join(a.d2out, S["skills"]))}
    descs = tsv(os.path.join(a.d2out, S["skilldesc"]))
    for d in descs:
        s = sk.get(d["skill"])
        if not s:
            problems.append("skilldesc %s: no skill row" % d["skill"])
            continue
        name = s.get("shown") or S["name"].format_map(Fmt(s))   # a book row shown under another skill's name
        nk = key_for(name, name, False, "skills")
        add(nk, name, "skills name")
        long_text = next((s[c] for c in S["long"] if s.get(c)), "")
        lk = PREFIX + "skill:%s:long" % name
        if long_text:
            add(lk, long_text, "skills description")
        d.update({"str name": nk, "str short": nk, "str long": lk if long_text else "", "str alt": "",
                  "str mana": ""})
    write(os.path.join(a.d2out, S["skilldesc"]), descs)
    # Diablo I's text arrays
    src = os.path.join(a.tables, a.game)
    for name, spec in R["arrays"].items():
        if name == "about":
            continue
        path = os.path.join(src, spec["file"])
        if not os.path.exists(path):
            problems.append("%s: missing (run exetables.py / exearrays.py)" % spec["file"])
            continue
        with open(path, encoding="utf-8", newline="") as fh:
            rows = list(csv.reader(fh, delimiter="\t"))
        head, body = rows[0], rows[1:]
        for i, r in enumerate(body):
            if spec.get("chars"):
                text = bytes(int(x) for x in r[1:] if x not in ("", "0")).decode("cp1252")
            else:
                text = r[head.index(spec.get("column", "value"))] if spec.get("column", "value") in head else ""
            if spec.get("skip_pointers") and text.startswith("0x"):
                continue
            if text:
                add(spec["key"].format(i=i, **dict(zip(head, r))), text, spec["file"])
    # write the tables
    entries = sorted(ours.items())
    os.makedirs(os.path.join(a.d2out, "tables"), exist_ok=True)
    write(os.path.join(a.d2out, "tables", "strings.tsv"),
          [{"key": k, "text": t.replace("\n", "\\n"), "from": origin[k]} for k, t in entries])
    lng = os.path.join(a.d2out, "data", "local", "lng", lang)
    os.makedirs(lng, exist_ok=True)
    open(os.path.join(lng, "darkening.tbl"), "wb").write(tbl.write(entries))
    patch_keys = {k for k, _ in patch_entries}
    added = [(k, t) for k, t in entries if theirs.get(k) != t]
    merged = list(patch_entries) + [(k, t) for k, t in added if k not in patch_keys]
    over = [k for k, t in added if k in patch_keys]
    for k in over:
        problems.append("%r is in Diablo II's patchstring.tbl with other text; Diablo II's kept" % k)
    limit = R["limits"]["expansion_first_index"] - R["limits"]["patchstring_first_index"]
    if len(merged) > limit:
        problems.append("patchstring.tbl would hold %d strings, over Diablo II's %d" % (len(merged), limit))
    data = tbl.write(merged)
    open(os.path.join(lng, "patchstring.tbl"), "wb").write(data)
    lost = [k for k, t in merged if tbl.lookup(data, k) is None]
    if lost:
        problems.append("patchstring.tbl: %d keys not found after writing, e.g. %s" % (len(lost), lost[:3]))
    by_from = {}
    for k in ours:
        by_from[origin[k]] = by_from.get(origin[k], 0) + 1
    with open(os.path.join(a.d2out, "tables", "strings_report.txt"), "w", encoding="utf-8") as f:
        f.write("%d Darkening strings (%d Diablo II already says the same); patchstring.tbl %d -> %d strings\n" % (
            len(ours), same_as_d2, len(patch_entries), len(merged)))
        for w, n in sorted(by_from.items()):
            f.write("  %4d  %s\n" % (n, w))
        f.write("\nRekeyed (Diablo II has the key with other text): %d\n" % len(rekeyed))
        for k, t2, t1 in rekeyed[:40]:
            f.write("  %-28s Diablo II %r, Darkening %r\n" % (k, t2[:30], t1[:30]))
        f.write("\nProblems:\n" + ("".join("  %s\n" % p for p in problems[:60]) or "  none\n"))
        if len(problems) > 60:
            f.write("  ... %d more\n" % (len(problems) - 60))
    print(open(os.path.join(a.d2out, "tables", "strings_report.txt"), encoding="utf-8").readline().strip())
    print("%d rekeyed, %d problems" % (len(rekeyed), len(problems)))


if __name__ == "__main__":
    main()
