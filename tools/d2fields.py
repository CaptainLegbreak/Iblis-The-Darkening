"""How Diablo II 1.14d reads each of its .txt tables, from Iblis Codex's source: column, kind and size.

  python tools/d2fields.py --codex <Iblis-Codex checkout>        writes tools/d2_fields.json

Diablo II compiles every table with a list of fields (D2BinFieldStrc: column, type, length, offset, link) given to
DATATBLS_CompileTxt. The type decides how a cell is read (Fog's Excel.cpp): a number, a text, a four-character code, a name or code looked up in another table, or a string key. Columns a table
does not list are ignored by the game. A text holds at most its length in characters; a name a row is known by,
or refers to, at most 31. The result holds names, kinds and sizes only.
"""
import argparse
import json
import os
import re

HERE = os.path.dirname(__file__)

# Fog's Excel.cpp, by type number
KINDS = {
    1: "text", 7: "text", 2: "int", 3: "int", 4: "int", 5: "int", 6: "int", 8: "int", 26: "bit",
    9: "code", 10: "own code", 12: "own code", 14: "own code", 16: "own name", 17: "own name", 18: "own name",
    11: "code ref", 13: "code ref", 15: "code ref", 19: "name ref", 20: "name ref", 21: "name ref",
    22: "string key", 23: "special", 24: "special", 25: "special",
}
# how many characters a cell of the kind can hold, where the kind fixes it
FIXED = {"code": 4, "own code": 4, "code ref": 4, "name ref": 31, "own name": 31, "string key": 255,
         "special": 255}

ARRAY = re.compile(r"D2BinFieldStrc\s+(\w+)\s*\[\s*\w*\s*\]\s*=\s*\{(.*?)\n\s*\}\s*;", re.S)
ENTRY = re.compile(r"\{\s*([^,{}]+?)\s*,\s*(\w+)\s*,\s*(\d+)\s*,\s*(\w+)\s*,\s*([^{}]*?)\}")
ENUM = re.compile(r"\b(TXTFIELD_\w+)\s*=\s*(\d+)")
# names the code keeps in the program's data rather than in the source
NAMES = {"gszMissilesTxtName": "missiles", "gszTxtName_setitems": "setitems", "gszLvlSubTableName": "lvlsub",
         "gszMonStats2TxtName": "monstats2", "gszHitclassTxtName": "hitclass", "gszTxtFieldEnd": "end",
         "gszTxtField_Utrans_H_": "Utrans(H)", "gszTxtField_Utrans_N_": "Utrans(N)"}
COMPILE = re.compile(r"(?:DATATBLS|D2COMP)_CompileTxt\s*\(\s*[^,]+,\s*([^,]+?)\s*,\s*(\w+)\s*,")
CONST = re.compile(r"(?:const\s+)?char\s*(?:const\s+)?\*?\s*(\w+)\s*(?:\[\s*\w*\s*\])?\s*=\s*\"([^\"]*)\"")
DEFINE = re.compile(r"#define\s+(\w+)\s+\"([^\"]*)\"")


def name_of(expr, consts):
    expr = expr.strip()
    m = re.match(r"^FIELD_TEXT\s*\(\s*(\w+)\s*\)$", expr)
    if m:
        expr = m.group(1)
    m = re.match(r'^(?:FIELD_TEXT\s*\(\s*)?"([^"]*)"\s*\)?$', expr)
    if m:
        return m.group(1)
    if expr in consts:
        return consts[expr]
    if expr in NAMES:
        return NAMES[expr]
    m = re.match(r"^gsz(?:TxtField|Field)_(\w+)$", expr)  # gszTxtField_<column> holds "<column>"
    return m.group(1) if m else None


def core(link):
    """gpMonStatsLinker, sgtDataTables.pMonStatsLinker, gpMonStatsLinker_0096... -> monstatslinker"""
    link = re.sub(r"^.*(?:\.|->)", "", link)
    link = re.sub(r"_?0x?[0-9A-Fa-f]{6,8}$", "", link)
    return re.sub(r"^(?:gp|g|p)(?=[A-Z])", "", link).lower()


def guess(c, tables):
    """A lookup whose owner the source does not show: the table named like it (SoundsLinker -> sounds)."""
    name = c.replace("linker", "")
    return name if name in tables else None


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--codex", required=True)
    ap.add_argument("--out", default=os.path.join(HERE, "d2_fields.json"))
    a = ap.parse_args()
    files = []
    for root, _, names in os.walk(os.path.join(a.codex, "Source")):
        for n in names:
            if n.endswith((".cpp", ".h", ".c")):
                files.append(os.path.join(root, n))
    texts = {f: open(f, encoding="utf-8", errors="replace").read() for f in files}
    consts = {}
    for t in texts.values():
        for rx in (CONST, DEFINE):
            for m in rx.finditer(t):
                consts.setdefault(m.group(1), m.group(2))
    tables, unresolved = {}, []
    for f, t in texts.items():
        arrays = [(m.start(), m.group(1), m.group(2)) for m in ARRAY.finditer(t)]
        if not arrays:
            continue
        enum = {k: int(v) for k, v in ENUM.findall(t)}  # each file declares its own TXTFIELD_ numbers
        for m in COMPILE.finditer(t):
            txt = name_of(m.group(1), consts)
            var = m.group(2)
            before = [x for x in arrays if x[1] == var and x[0] < m.start()]
            if not before:
                continue
            body = before[-1][2]
            if not txt:
                unresolved.append("%s: %s" % (os.path.relpath(f, a.codex), m.group(1)))
                continue
            cols = tables.setdefault(txt.lower(), {})
            for e in ENTRY.finditer(body):
                col = name_of(e.group(1), consts)
                typ = int(e.group(2)) if e.group(2).isdigit() else enum.get(e.group(2))
                if typ is None:
                    unresolved.append("%s: type %s" % (txt, e.group(2)))
                    continue
                if not col or typ == 0 or col.lower() == "end":
                    if not col:
                        unresolved.append("%s %s: column %s" % (txt, os.path.relpath(f, a.codex), e.group(1)))
                    continue
                kind = KINDS.get(typ, "type %d" % typ)
                size = int(e.group(3))
                # Fog copies at most length characters of a text, then its terminator (Excel.cpp, type 1)
                limit = FIXED.get(kind, size if kind == "text" and size else None)
                link = e.group(5).strip().lstrip("&(void*)").strip()
                cur = cols.get(col)
                entry = {"type": typ, "kind": kind}
                if limit:
                    entry["max"] = limit
                if link and link != "0":
                    entry["link"] = link
                if cur and cur["kind"] != entry["kind"]:
                    entry["also"] = cur["kind"]
                if not cur or cur["kind"] in ("own code", "own name") or entry["kind"] not in ("special",):
                    cols[col] = entry if not cur else {**cur, **entry} if cur["kind"] == entry["kind"] else entry
    owners = {}
    for t, cols in tables.items():
        for c, f in cols.items():
            if f["kind"] in ("own name", "own code") and f.get("link"):
                owners.setdefault(core(f["link"]), t)
    for t, cols in tables.items():
        for c, f in cols.items():
            if f.get("link") and f["kind"] in ("name ref", "code ref", "own name", "own code"):
                f["table"] = owners.get(core(f["link"]), guess(core(f["link"]), tables))
                del f["link"]
            elif "link" in f:
                del f["link"]
    out = {"about": __doc__.split("\n\n")[0].strip() + " Generated by tools/d2fields.py.",
           "kinds": {"int": "a number (digits and a leading minus only)", "bit": "0 or 1 into a bit field",
                     "text": "text, at most max characters", "code": "a four-character code",
                     "own code": "this row's code, others refer to the row by it",
                     "own name": "this row's name, others refer to the row by it",
                     "code ref": "the code of a row in another table", "name ref": "the name of a row in another table",
                     "string key": "a key in the string tables", "special": "read by its own function"},
           "tables": {k: tables[k] for k in sorted(tables)}}
    json.dump(out, open(a.out, "w", encoding="utf-8"), indent=1, sort_keys=False)
    print("%d tables, %d columns -> %s" % (len(tables), sum(len(v) for v in tables.values()), a.out))
    for u in unresolved[:20]:
        print("  unresolved:", u)


if __name__ == "__main__":
    main()
