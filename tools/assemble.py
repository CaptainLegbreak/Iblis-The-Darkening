"""The Darkening's tables as an Iblis Engine content pack, checked against how Diablo II reads them.

  python tools/assemble.py --d2 <Diablo II>/patch_d2.mpq

Reads the layer 2 and 3 tables (out/d2/tables, out/d2/mod), the string tables (out/d2/data/local/lng), Diablo
II's own tables from the player's archive (for their columns and rows), tools/d2_fields.json and rules/pack.json.
Writes out/pack/darkening/: manifest.json, excel/<table>.txt (Diablo II's columns, the Darkening's rows),
excel/<table>.darkening.txt (the other columns), excel/<table>.edits.txt (changes to Diablo II's rows), the
Darkening's own tables (darkening/), the string tables, and pack_report.txt. Never committed.
"""
import argparse
import csv
import io
import json
import os
import re
import shutil
import sys

sys.path.insert(0, os.path.dirname(__file__))
from mpq import MPQ  # noqa: E402
from translate_monsters import tsv  # noqa: E402

HERE = os.path.dirname(__file__)
ITEMS = ("weapons", "armor", "misc")
INT = re.compile(r"^-?\d+$")


def d2_table(archives, name):
    """-> (header, rows) of Diablo II's table from the first archive that has it, or ([], [])."""
    for archive in archives:
        try:
            data = archive.read("data\\global\\excel\\%s.txt" % name)
            break
        except Exception:
            continue
    else:
        return [], []
    rows = list(csv.reader(io.StringIO(data.decode("latin-1")), delimiter="\t"))
    head = rows[0]
    body = [dict(zip(head, r)) for r in rows[1:] if r and any(r)]
    return head, body


def write_txt(path, head, rows):
    with open(path, "w", encoding="cp1252", errors="replace", newline="") as f:
        f.write("\t".join(head) + "\r\n")
        for r in rows:
            f.write("\t".join(str(r.get(c, "")) for c in head) + "\r\n")


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--d2", required=True, help="Diablo II's patch_d2.mpq (1.14d keeps every table there)")
    ap.add_argument("--d2out", default="out/d2")
    ap.add_argument("--out", default="out/pack")
    ap.add_argument("--rules", default=os.path.join(HERE, "..", "rules", "pack.json"))
    ap.add_argument("--fields", default=os.path.join(HERE, "d2_fields.json"))
    a = ap.parse_args()
    R = json.load(open(a.rules, encoding="utf-8"))
    F = json.load(open(a.fields, encoding="utf-8"))["tables"]
    folder = os.path.dirname(a.d2)
    arch = [MPQ(p) for p in (a.d2, os.path.join(folder, "d2exp.mpq"), os.path.join(folder, "d2data.mpq"))
            if os.path.exists(p)]
    pack = os.path.join(a.out, R["prefix"])
    excel = os.path.join(pack, "excel")
    os.makedirs(excel, exist_ok=True)  # files are written over, never deleted
    ENG = R["engine"]

    # every table's rows: Diablo II's and the pack's, for the lookups
    plan, d2, ours = [], {}, {}
    for t in R["tables"]:
        src = next((p for p in t["from"] if os.path.exists(os.path.join(a.d2out, p))), None)
        head, rows = d2_table(arch, t["d2"])
        d2[t["d2"]] = (head, rows)
        ours[t["d2"]] = tsv(os.path.join(a.d2out, src)) if src else []
        plan.append((t, src))
    owner_cols = {}
    for name, cols in F.items():
        for c, f in cols.items():
            if f["kind"] in ("own name", "own code"):
                owner_cols.setdefault(name, c)

    def keys_of(name):
        names = ITEMS if name in ITEMS else (name,)
        out = set()
        for n in names:
            col = owner_cols.get(n)
            if not col:
                return None
            if n not in d2:
                d2[n] = d2_table(arch, n)
            for r in d2[n][1] + ours.get(n, []):
                v = next((r[k] for k in r if k.lower() == col.lower()), "")
                if v:
                    out.add(v.lower())
        return out
    key_cache = {}

    problems, engine_needs, summary = [], {}, []

    class Fmt(dict):
        def __missing__(self, k):
            return ""

    # 1. the pack's rows in Diablo II's columns, and the rest beside them
    built = {}
    for t, src in plan:
        name = t["d2"]
        head, d2rows = d2[name]
        rows = ours[name]
        if not src:
            problems.append("%s: no Darkening table (%s)" % (name, ", ".join(t["from"])))
            continue
        if not head:
            problems.append("%s: not in Diablo II's archives" % name)
            continue
        lower = {c.lower(): c for c in head}
        mine = []
        for r in rows:
            mine += [c for c in r if c not in mine]
        extra = [c for c in mine if c.lower() not in lower]
        keycol = next((c for c in mine if c.lower() == head[0].lower()), mine[0] if mine else head[0])
        out_rows, side_rows = [], []
        joins = []
        for j in t.get("join", []):  # a column another of the Darkening's tables gives, by the row's key
            jr = tsv(os.path.join(a.d2out, j["from"])) if os.path.exists(os.path.join(a.d2out, j["from"])) else []
            if not jr:
                problems.append("%s: %s missing for %s" % (name, j["from"], j["column"]))
            joins.append({**j, "map": {x[j["by"]]: x[j["value"]] for x in jr}})
        for r in rows:
            o = {lower[c.lower()]: v for c, v in r.items() if c.lower() in lower}
            for c, tmpl in t.get("set", {}).items():
                o[lower.get(c.lower(), c)] = tmpl.format_map(Fmt(r))
            for j in joins:
                v = j["map"].get(r.get(j["key"], ""))
                if v:
                    o[lower.get(j["column"].lower(), j["column"])] = v
            out_rows.append(o)
            side = {keycol: r.get(keycol, "")}
            side.update({c: r.get(c, "") for c in extra})
            side_rows.append(side)
        built[name] = (t, src, head, out_rows, extra, keycol, side_rows)
        ours[name] = out_rows  # lookups see the pack's rows as written

    # 2. names Diablo II already uses become darkening:<name>
    renames = []
    for name, (t, src, head, out_rows, *_r) in built.items():
        own = owner_cols.get(name)
        if not own:
            continue
        col = next((c for c in head if c.lower() == own.lower()), None)
        d2own = {next((r[k] for k in r if k.lower() == own.lower()), "").lower() for r in d2[name][1]}
        for o in out_rows:
            v = o.get(col, "")
            if v and v.lower() in d2own and not v.startswith(ENG):
                o[col] = ENG + v
                renames.append((name, v, o[col]))
    renamed = {(n, old.lower()): new for n, old, new in renames}
    if renamed:
        for name, (t, src, head, out_rows, *_r) in built.items():
            fields = {c.lower(): f for c, f in F.get(name, {}).items()}
            for o in out_rows:
                for c, v in o.items():
                    f = fields.get(c.lower())
                    if f and f["kind"] in ("name ref", "code ref") and (f.get("table"), v.lower()) in renamed:
                        o[c] = renamed[(f["table"], v.lower())]

    # 3. every cell against how Diablo II reads it
    for name, (t, src, head, out_rows, extra, keycol, side_rows) in built.items():
        d2rows = d2[name][1]
        fields = {c.lower(): f for c, f in F.get(name, {}).items()}
        own = owner_cols.get(name)
        d2own = set()
        if own:
            d2own = {next((r[k] for k in r if k.lower() == own.lower()), "").lower() for r in d2rows}
        seen, bad_cells = {}, 0
        for o in out_rows:
            for c, v in o.items():
                f = fields.get(c.lower())
                v = str(v)
                if not f or v == "":
                    continue
                where = "%s %s %r" % (name, c, o.get(head[0], ""))
                k = f["kind"]
                is_ref = k in ("name ref", "code ref") and f.get("table")
                if v.startswith(ENG) and not is_ref and k not in ("own name", "string key") and \
                        not (k == "text" and len(v) <= f.get("max", 0)):
                    engine_needs.setdefault("%s.%s" % (name, c), set()).add(v)
                    continue
                if k in ("int", "bit") and not INT.match(v.strip()):
                    problems.append("%s: %r is not a number" % (where, v))
                    bad_cells += 1
                elif f.get("max") and len(v) > f["max"]:
                    problems.append("%s: %r is longer than %d" % (where, v, f["max"]))
                    bad_cells += 1
                elif k in ("own name", "own code"):
                    lv = v.lower()
                    if lv in d2own:
                        problems.append("%s: %r is already a Diablo II row" % (where, v))
                    if lv in seen:
                        problems.append("%s: %r twice in the pack" % (where, v))
                    seen[lv] = 1
                elif k in ("name ref", "code ref") and f.get("table"):
                    tt = f["table"]
                    if tt not in key_cache:
                        key_cache[tt] = keys_of(tt)
                    ks = key_cache[tt]
                    if ks is not None and v.lower() not in ks and v.startswith(ENG):
                        engine_needs.setdefault("%s.%s" % (name, c), set()).add(v)  # a row the engine adds
                    elif ks is not None and v.lower() not in ks:
                        problems.append("%s: %r is not a row of %s" % (where, v, tt))
                        bad_cells += 1
        write_txt(os.path.join(excel, name + ".txt"), head, out_rows)
        if extra:
            write_txt(os.path.join(excel, name + ".darkening.txt"), [keycol] + extra, side_rows)
        edits = 0
        E = t.get("edits")
        if E and os.path.exists(os.path.join(a.d2out, E["from"])):
            er = tsv(os.path.join(a.d2out, E["from"]))
            byname = {r.get(E["key"], ""): r for r in d2rows}
            for e in er:
                base = byname.get(e[E["key"]])
                if base is None:
                    problems.append("%s edit %s: %r is not a Diablo II row" % (name, E["key"], e[E["key"]]))
                    continue
                used = sum(1 for k in range(1, E["slots"] + 1) if base.get("%s%d" % (E["add"][0][1], k)))
                if used >= E["slots"]:
                    problems.append("%s edit %s: %r has no free item slot" % (name, E["key"], e[E["key"]]))
            add = [s for s, _ in E["add"]]
            cols = [E["key"]] + add + [c for c in (er[0] if er else {}) if c not in [E["key"]] + add]
            write_txt(os.path.join(excel, name + ".edits.txt"), cols, er)
            edits = len(er)
        summary.append((name, src, len(out_rows), len(head), len(extra), edits, bad_cells))
    write_txt(os.path.join(excel, "renames.txt"), ["table", "name", "in the pack"],
              [{"table": n, "name": o, "in the pack": w} for n, o, w in renames])
    # the Darkening's own tables
    own_dir = os.path.join(pack, "darkening")
    os.makedirs(own_dir, exist_ok=True)
    sidecars = []
    names = [os.path.basename(r) for r in R["sidecars"]["from"]]
    for rel in R["sidecars"]["from"]:
        p = os.path.join(a.d2out, rel)
        if os.path.exists(p):
            dest = os.path.join(own_dir, os.path.basename(rel).replace(".tsv", ".txt"))
            # two sources with one name get their folder added; decided from the list, not from what an
            # earlier run left in the pack (that kept the plain name stale on every rerun)
            if names.count(os.path.basename(rel)) > 1:
                dest = dest.replace(".txt", "_%s.txt" % rel.split("/")[0])
            shutil.copyfile(p, dest)
            sidecars.append(os.path.basename(dest))
        else:
            problems.append("missing: %s" % rel)
    # string tables
    sdir = os.path.join(a.d2out, R["strings"])
    if os.path.isdir(sdir):
        dest = os.path.join(pack, R["strings"])
        shutil.copytree(sdir, dest, dirs_exist_ok=True)
    else:
        problems.append("no string tables (run translate_strings.py)")
    manifest = {"name": R["name"], "prefix": R["prefix"],
                "tables": {n: {"rows": r, "from": s, "edits": e} for n, s, r, _, _, e, _ in summary},
                "own_tables": sidecars, "strings": R["strings"],
                "renames": "excel/renames.txt",
                "engine_functions": {k: sorted(v) for k, v in sorted(engine_needs.items())},
                "game_rules": {k: v for k, v in R.get("game_rules", {}).items() if not k.endswith("about")}}
    json.dump(manifest, open(os.path.join(pack, "manifest.json"), "w", encoding="utf-8"), indent=1)
    with open(os.path.join(a.out, "pack_problems.txt"), "w", encoding="utf-8") as f:
        f.write("".join(p + "\n" for p in problems))
    with open(os.path.join(a.out, "pack_report.txt"), "w", encoding="utf-8") as f:
        f.write("%s: %d Diablo II tables (%d rows, %d edits, %d renamed), %d own tables, %d names for the engine's "
                "functions, %d problems\n" % (R["name"], len(summary), sum(s[2] for s in summary),
                                              sum(s[5] for s in summary), len(renames), len(sidecars),
                                              sum(len(v) for v in engine_needs.values()), len(problems)))
        f.write("\n  %-16s %-28s %5s %6s %6s %5s %4s\n" % ("table", "from", "rows", "d2col", "extra", "edits", "bad"))
        for s in summary:
            f.write("  %-16s %-28s %5d %6d %6d %5d %4d\n" % s)
        f.write("\nRenamed (Diablo II already uses the name):\n")
        for n, o, w in renames:
            f.write("  %-12s %s -> %s\n" % (n, o, w))
        f.write("\nThe engine's Darkening functions, by column:\n")
        for k, v in sorted(engine_needs.items()):
            f.write("  %-28s %3d  %s\n" % (k, len(v), ", ".join(sorted(v)[:6]) + (" ..." if len(v) > 6 else "")))
        f.write("\nProblems (%d):\n" % len(problems))
        kinds = {}
        for p in problems:  # by table, column and kind of problem
            m = re.match(r"^(\w+(?: edit)?) (\S+) (?:'[^']*'|\"[^\"]*\"): (?:'[^']*'|\"[^\"]*\") (.*)$", p)
            k = "%s %s: %s" % (m.group(1), m.group(2), re.sub(r"\d+", "_", m.group(3))) if m else \
                re.sub(r"'[^']*'|\d+", "_", p)[:70]
            kinds.setdefault(k, []).append(p)
        for k, ps in sorted(kinds.items(), key=lambda x: -len(x[1])):
            f.write("  %4d x %s\n" % (len(ps), k))
            for p in ps[:2]:
                f.write("         %s\n" % p)
    print(open(os.path.join(a.out, "pack_report.txt"), encoding="utf-8").readline().strip())


if __name__ == "__main__":
    main()
