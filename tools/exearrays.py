"""Read every initialised table in the game programs, not only the named ones.

tools/exetables.py reads the big named tables (monsters, items, spells...). This tool covers the rest:
every global array the game starts with (class stats, animation lengths, object and quest records,
shrine levels, dungeon room patterns, sound and graphic lists, store and town data...). It finds each
one in the player's own Diablo.exe / hellfire.exe by matching the array as the Devilution source
reconstruction declares it, then reads the values from the program.

The Devilution source (github.com/diasurgical/devilution, a reconstruction of 1.09 with Hellfire's
differences marked) is used only to locate the arrays and to name their fields and enum values. The
layout file keeps offsets, types, field names and enum labels; no values. The tables are written to
out/tables/<game>/arrays/ and are never committed.

  python tools/exearrays.py discover <Diablo.exe> <devilution checkout> --label diablo
  python tools/exearrays.py discover <hellfire.exe> <devilution checkout> --label hellfire --hellfire
  python tools/exearrays.py extract <Diablo.exe> <hellfire.exe>
"""
import argparse
import csv
import json
import os
import re
import struct
import sys

sys.path.insert(0, os.path.dirname(__file__))
from exetables import PE  # noqa: E402

LAYOUT = os.path.join(os.path.dirname(__file__), "exearrays_layout.json")

BASIC = {  # C type -> (size, signed)
    "char": (1, True), "signed char": (1, True), "unsigned char": (1, False), "BYTE": (1, False),
    "BOOLEAN": (1, False), "bool": (1, False), "_bool": (1, False),
    "short": (2, True), "WORD": (2, False), "unsigned short": (2, False), "WCHAR": (2, False),
    "int": (4, True), "long": (4, True), "BOOL": (4, True), "DWORD": (4, False), "unsigned int": (4, False),
    "unsigned long": (4, False), "unsigned": (4, False), "UINT": (4, False), "LONG": (4, True),
    "float": (4, None), "int32_t": (4, True), "uint32_t": (4, False), "uint8_t": (1, False),
    "int8_t": (1, True), "uint16_t": (2, False), "int16_t": (2, True),
}


# ---------------------------------------------------------------- C source, lightly

def strip_comments(t):
    t = re.sub(r"/\*.*?\*/", " ", t, flags=re.S)
    return re.sub(r"//[^\n]*", "", t)


def preprocess(text, defined):
    """Keep the lines that apply with the given macros defined (#ifdef/#ifndef/#if defined/#else/#endif)."""
    out, stack = [], []
    for line in text.split("\n"):
        s = line.strip()
        m = re.match(r"#\s*(ifdef|ifndef)\s+(\w+)", s)
        if m:
            on = (m.group(2) in defined) == (m.group(1) == "ifdef")
            stack.append([on, on])
            continue
        m = re.match(r"#\s*if\s+(.*)", s)
        if m:
            expr = m.group(1)
            expr2 = re.sub(r"defined\s*\(?\s*(\w+)\s*\)?", lambda k: "1" if k.group(1) in defined else "0", expr)
            expr2 = expr2.replace("!", " not ").replace("&&", " and ").replace("||", " or ")
            expr2 = re.sub(r"\b[A-Za-z_]\w*\b", lambda k: k.group(0) if k.group(0) in ("not", "and", "or") else "0", expr2)
            try:
                on = bool(eval(expr2))
            except Exception:
                on = False
            stack.append([on, on])
            continue
        if re.match(r"#\s*else", s):
            if stack:
                stack[-1][0] = not stack[-1][1]
            continue
        if re.match(r"#\s*elif", s):
            if stack:
                stack[-1][0] = False
            continue
        if re.match(r"#\s*endif", s):
            if stack:
                stack.pop()
            continue
        if all(on for on, _ in stack):
            out.append(line)
    return "\n".join(out)


def read_source(root, name, defined):
    for d in (root, os.path.join(root, "Source")):
        p = os.path.join(d, name)
        if os.path.exists(p):
            return preprocess(strip_comments(open(p, encoding="latin-1").read()), defined)
    return ""


def parse_symbols(root, defined):
    """#define numbers and enum constants -> value; enum value -> name per enum."""
    sym, enums = {}, {}
    for f in ("defs.h", "enums.h", "structs.h", "types.h"):
        t = read_source(root, f, defined)
        for m in re.finditer(r"#define\s+(\w+)\s+([^\n]+)", t):
            v = evaluate(m.group(2).strip(), sym)
            if isinstance(v, int):
                sym[m.group(1)] = v
        for m in re.finditer(r"enum\s+(\w*)\s*\{(.*?)\}\s*(\w*)\s*;", t, flags=re.S):
            name = m.group(1) or m.group(3)
            cur, labels = -1, {}
            for item in m.group(2).split(","):
                item = item.strip()
                if not item:
                    continue
                if "=" in item:
                    k, v = item.split("=", 1)
                    k = k.strip()
                    cur = evaluate(v.strip(), sym)
                    if not isinstance(cur, int):
                        continue
                else:
                    k = item
                    cur += 1
                sym[k] = cur
                labels.setdefault(cur, k)
            enums[name] = labels
    return sym, enums


def evaluate(expr, sym):
    e = expr.strip()
    if not e:
        return None
    if e.startswith('"'):
        return parse_string(e)
    m = re.fullmatch(r"'(\\?.)'", e)
    if m:
        c = m.group(1)
        return {"\\0": 0, "\\n": 10, "\\t": 9, "\\'": 39, "\\\\": 92}.get(c, ord(c[-1]))
    if e in ("NULL", "nullptr"):
        return 0
    e = re.sub(r"\(\s*(?:const\s+)?(?:unsigned\s+)?\w+\s*\**\s*\)", " ", e)       # casts
    e = re.sub(r"(?<=\d)[uUlL]+\b", "", e)
    e = re.sub(r"\bTRUE\b", "1", e)
    e = re.sub(r"\bFALSE\b", "0", e)

    def rep(k):
        w = k.group(0)
        if re.fullmatch(r"0[xX][0-9a-fA-F]+|\d+", w):
            return w
        if w in sym:
            return str(sym[w])
        raise KeyError(w)
    try:
        e2 = re.sub(r"\b[A-Za-z_]\w*\b|\b0[xX][0-9a-fA-F]+\b|\b\d+\b", rep, e)
        e2 = e2.replace("/", "//")
        v = eval(e2, {"__builtins__": {}}, {})
        return int(v)
    except Exception:
        return None


def parse_string(e):
    parts = re.findall(r'"((?:[^"\\]|\\.)*)"', e)
    s = "".join(parts)
    return bytes(s, "latin-1").decode("unicode_escape")


def tokenize_init(t):
    """An initialiser into a nested list of element strings."""
    pos = 0

    def parse_list():
        nonlocal pos
        items, cur, depth_par = [], "", 0
        assert t[pos] == "{"
        pos += 1
        while pos < len(t):
            c = t[pos]
            if c == '"':
                j = pos + 1
                while t[j] != '"':
                    j += 2 if t[j] == "\\" else 1
                cur += t[pos:j + 1]
                pos = j + 1
                continue
            if c == "'":
                j = pos + 1
                while t[j] != "'":
                    j += 2 if t[j] == "\\" else 1
                cur += t[pos:j + 1]
                pos = j + 1
                continue
            if c == "(":
                depth_par += 1
            elif c == ")":
                depth_par -= 1
            if c == "{" and depth_par == 0:
                items.append(parse_list())
                cur = ""
                continue
            if c == "}" and depth_par == 0:
                if cur.strip():
                    items.append(cur.strip())
                pos += 1
                return items
            if c == "," and depth_par == 0:
                if cur.strip():
                    items.append(cur.strip())
                cur = ""
                pos += 1
                continue
            cur += c
            pos += 1
        return items
    return parse_list()


# ---------------------------------------------------------------- types and layout

class Types:
    def __init__(self, root, defined, sym):
        self.sym = sym
        self.structs = {}
        t = read_source(root, "structs.h", defined)
        for m in re.finditer(r"typedef\s+struct\s+(\w*)\s*\{(.*?)\}\s*(\w+)\s*;", t, flags=re.S):
            body = m.group(2)
            if "{" in body:            # nested struct definitions: skip
                continue
            fields = []
            for decl in body.split(";"):
                decl = " ".join(decl.split())
                if not decl:
                    continue
                fm = re.match(r".*\(\s*\*\s*(\w+)\s*\)\s*\(.*\)$", decl)
                if fm:
                    fields.append((fm.group(1), "fnptr", []))
                    continue
                fm = re.match(r"(.*?)\s*(\**)\s*(\w+)\s*((?:\[[^\]]*\])*)$", decl)
                if not fm:
                    continue
                typ, ptr, name, dims = fm.group(1).replace("const ", "").strip(), fm.group(2), fm.group(3), fm.group(4)
                dl = [evaluate(x, sym) for x in re.findall(r"\[([^\]]*)\]", dims)]
                if any(not isinstance(x, int) for x in dl):
                    fields = None
                    break
                for n_ in typ.split(","):
                    pass
                fields.append((name, typ + ptr, dl))
            if fields:
                self.structs[m.group(3)] = fields
                if m.group(1):
                    self.structs[m.group(1)] = fields

    def info(self, typ):
        """-> (size, align) or None."""
        typ = typ.replace("const ", "").strip()
        if typ.endswith("*") or typ == "fnptr":
            return 4, 4
        if typ in BASIC:
            s = BASIC[typ][0]
            return s, s
        if typ in self.structs:
            off, al = 0, 1
            for name, ft, dl in self.structs[typ]:
                inf = self.info(ft)
                if not inf:
                    return None
                s, a = inf
                off = (off + a - 1) // a * a
                n = 1
                for x in dl:
                    n *= x
                off += s * n
                al = max(al, a)
            return (off + al - 1) // al * al, al
        return None

    def leaves(self, typ, prefix=""):
        """Flattened scalar fields: (name, type, offset)."""
        typ = typ.replace("const ", "").strip()
        if typ not in self.structs:
            return [(prefix or "value", typ, 0)]
        out, off = [], 0
        for name, ft, dl in self.structs[typ]:
            s, a = self.info(ft)
            off = (off + a - 1) // a * a
            n = 1
            for x in dl:
                n *= x
            for i in range(n):
                sub = name + ("[%d]" % i if n > 1 else "")
                for ln, lt, lo in self.leaves(ft, sub):
                    out.append((ln, lt, off + i * s + lo))
            off += s * n
        return out


def fill(types, typ, dims, initialiser, sym):
    """Initialise an array of typ with dims from a nested initialiser, the way C does (brace elision
    included). -> ([(offset, leaf type, field name, token)], total size)."""
    size, _ = types.info(typ)
    out = []

    def node(t, d):
        if d:
            return ("array", node(t, d[1:]), d[0])
        if t in types.structs:
            return ("struct", t)
        return ("scalar", t)

    def nsize(nd):
        if nd[0] == "array":
            return nsize(nd[1]) * nd[2]
        return types.info(nd[1])[0]

    def emit_scalar(nd, off, name, tok):
        out.append((off, nd[1], name or "value", tok))

    def init_obj(nd, items, pos, off, name):
        """Initialise one object from items[pos:]; return the next position."""
        if pos >= len(items):
            return pos
        it = items[pos]
        if nd[0] == "scalar":
            while isinstance(it, list):
                it = it[0] if it else None
            emit_scalar(nd, off, name, it)
            return pos + 1
        if nd[0] == "array" and nd[1][0] == "scalar" and isinstance(it, str) and it.startswith('"') \
                and BASIC.get(nd[1][1], (0,))[0] == 1:
            s_ = parse_string(it).encode("latin-1")
            for k in range(nd[2]):
                emit_scalar(nd[1], off + k, "%s[%d]" % (name, k) if name else "[%d]" % k,
                            str(s_[k]) if k < len(s_) else "0")
            return pos + 1
        if isinstance(it, list):
            aggregate(nd, it, off, name)
            return pos + 1
        return members(nd, items, pos, off, name)

    def members(nd, items, pos, off, name):
        if nd[0] == "array":
            es = nsize(nd[1])
            for k in range(nd[2]):
                if pos >= len(items):
                    break
                pos = init_obj(nd[1], items, pos, off + k * es, "%s[%d]" % (name, k) if name else "")
            return pos
        fields = types.structs[nd[1]]
        o = 0
        for fname, ft, dl in fields:
            sz, al = types.info(ft)
            o = (o + al - 1) // al * al
            sub = node(ft, dl)
            if pos >= len(items):
                break
            full = "%s.%s" % (name, fname) if name else fname
            pos = init_obj(sub, items, pos, off + o, full)
            n = 1
            for x in dl:
                n *= x
            o += sz * n
        return pos

    def aggregate(nd, items, off, name):
        members(nd, items, 0, off, name)

    top = node(typ, dims)
    aggregate(top, initialiser, 0, "")
    total = nsize(top)
    # field names relative to one element: strip the leading [i] of the outer dimensions
    res = []
    for off, lt, ln, tok in out:
        res.append((off, lt, ln, tok))
    return res, total


def image(entries, total, sym):
    """Byte image and mask (1 = must match) of an array; strings checked separately."""
    img, mask, strings, enum_tokens = bytearray(total), bytearray(total), [], {}
    for off, lt, ln, tok in entries:
        t = lt.replace("const ", "").strip()
        if t.endswith("*") or t == "fnptr":
            if isinstance(tok, str) and tok.startswith('"'):
                strings.append((off, parse_string(tok)))
            elif tok in (None, "0", "NULL"):
                pass  # zero pointer: mask it in
                for i in range(4):
                    mask[off + i] = 1
            continue
        if t not in BASIC:
            continue
        s, signed = BASIC[t]
        v = 0 if tok is None else evaluate(tok, sym) if isinstance(tok, str) else None
        if isinstance(tok, str) and re.fullmatch(r"[A-Za-z_]\w*", tok) and tok in sym:
            enum_tokens.setdefault(ln, set()).add(tok)
        if not isinstance(v, int) or signed is None:
            continue
        try:
            b = v.to_bytes(s, "little", signed=bool(signed) and v < 0)
        except OverflowError:
            b = (v & ((1 << (8 * s)) - 1)).to_bytes(s, "little")
        img[off:off + s] = b
        for i in range(s):
            mask[off + i] = 1
    return bytes(img), bytes(mask), strings, enum_tokens


def find(pe, img, mask, strings, sections, tolerance):
    """Offset of the array in the program (unique), or None."""
    d = pe.d
    n = len(img)
    best = None
    # the longest masked run that is not all zero
    runs, i = [], 0
    while i < n:
        if mask[i]:
            j = i
            while j < n and mask[j]:
                j += 1
            if any(img[i:j]):
                runs.append((j - i, i))
            i = j
        else:
            i += 1
    cands = set()
    if runs:
        ln, st = max(runs)
        ln = min(ln, 64)
        needle = img[st:st + ln]
        if ln >= 6:
            for a, b in sections:
                p = d.find(needle, a, b)
                while p >= 0:
                    cands.add(p - st)
                    p = d.find(needle, p + 1, b)
    elif strings:
        off0, s0 = strings[0]
        for site in pe_string_sites(pe, s0):
            cands.add(site - off0)
    must = sum(mask)
    for c in sorted(cands):
        if c < 0 or c + n > len(d):
            continue
        bad = sum(1 for i in range(n) if mask[i] and d[c + i] != img[i])
        sok = sum(1 for off, s in strings if string_at(pe, c + off, s))
        if bad <= tolerance * max(1, must) and sok >= 0.9 * len(strings):
            score = (bad, -sok)
            if best is None or score < best[0]:
                best = (score, [c], bad, sok)
            elif score == best[0]:
                best[1].append(c)                     # equal places: settled later by neighbours
    return best


def pe_string_sites(pe, s):
    out = []
    low = pe.d.lower() if not hasattr(pe, "dl") else pe.dl
    pe.dl = low
    o = low.find(s.lower().encode("latin-1") + b"\0")
    while o >= 0:
        va = pe.va(o)
        if va:
            p = pe.d.find(struct.pack("<I", va))
            while p >= 0:
                out.append(p)
                p = pe.d.find(struct.pack("<I", va), p + 1)
        o = low.find(s.lower().encode("latin-1") + b"\0", o + 1)
    return out


def string_at(pe, off, s):
    v = struct.unpack_from("<I", pe.d, off)[0]
    got = pe.cstr(v) if v else None
    return got is not None and got.lower() == s.lower()


# ---------------------------------------------------------------- commands

SKIP_FILES = {"dx.cpp", "ddraw.cpp", "dthread.cpp", "nthread.cpp", "wave.cpp", "mpqapi.cpp",
              "codec.cpp", "sha.cpp", "diabloui.cpp", "fault.cpp", "appfat.cpp", "capture.cpp", "logging.cpp",
              "msg.cpp", "multi.cpp", "pfile.cpp", "restrict.cpp", "init.cpp", "path.cpp", "movie.cpp",
              "encrypt.cpp", "tmsg.cpp", "debug.cpp", "dead.cpp", "render.cpp", "engine.cpp", "storm.cpp"}


def definitions(root, defined):
    src = os.path.join(root, "Source")
    for fn in sorted(os.listdir(src)):
        if not fn.endswith(".cpp") or fn in SKIP_FILES:
            continue
        t = read_source(root, fn, defined)
        for m in re.finditer(r"^[ \t]*((?:const\s+|static\s+)*)((?:unsigned\s+|signed\s+)?\w+(?:\s*\*)*?)\s*(\*?)\s*"
                             r"(?:const\s+)?(\w+)\s*((?:\[[^\]]*\])+)\s*=\s*\{", t, flags=re.M):
            start = m.end() - 1
            depth, j = 0, start
            while j < len(t):
                if t[j] == "{":
                    depth += 1
                elif t[j] == "}":
                    depth -= 1
                    if depth == 0:
                        break
                elif t[j] in "\"'":
                    q = t[j]
                    j += 1
                    while j < len(t) and t[j] != q:
                        j += 2 if t[j] == "\\" else 1
                j += 1
            typ = (m.group(2) + m.group(3)).replace(" ", "") if "*" in (m.group(2) + m.group(3)) else m.group(2)
            typ = re.sub(r"\s*\*", "*", typ)
            if typ.endswith("*") and not typ.endswith(" *"):
                typ = typ[:-1].strip() + "*"
            yield fn, m.group(4), typ, m.group(5), t[start:j + 1]


def cmd_discover(a):
    defined = {"HELLFIRE"} if a.hellfire else set()
    sym, enums = parse_symbols(a.devilution, defined)
    types = Types(a.devilution, defined, sym)
    pe = PE(a.program)
    sections = [(ra, ra + rs) for name, sva, vs, ra, rs in pe.secs if name.startswith((".data", ".rdata"))]
    layout = json.load(open(LAYOUT)) if os.path.exists(LAYOUT) else {}
    prog = layout.setdefault(pe.sha, {"name": a.label, "file": os.path.basename(a.program), "arrays": {}})
    if a.towners_only:
        discover_towners(a, pe, prog, sym)
        json.dump(layout, open(LAYOUT, "w"), indent=1, sort_keys=True)
        return
    prog["arrays"] = {}
    enum_of = {}
    for en, labels in enums.items():
        for v, k in labels.items():
            enum_of.setdefault(k, en)
    found = skipped = 0
    pending, placed, short = [], {}, []

    def record(name, fn, base, dims, off, bad, enum_tokens, nstrings):
        fields = []
        for ln, lt, o in types.leaves(base):
            labels = {}
            toks = enum_tokens.get(ln)
            if toks:
                ens = {enum_of.get(t_) for t_ in toks} - {None}
                if len(ens) == 1:
                    labels = {str(v): k for v, k in enums[ens.pop()].items()}
            fields.append({"name": ln, "type": lt, "offset": o, "labels": labels})
        key = name if name not in prog["arrays"] else "%s_%s" % (name, fn[:-4])
        prog["arrays"][key] = {"file": fn, "va": pe.va(off), "va_hex": hex(pe.va(off)), "type": base,
                               "dims": dims, "elem_size": types.info(base)[0], "fields": fields,
                               "mismatched_bytes": bad, "strings_checked": nstrings}

    for fn, name, typ, dimstr, init_text in definitions(a.devilution, defined):
        dims = [evaluate(x, sym) if x.strip() else None for x in re.findall(r"\[([^\]]*)\]", dimstr)]
        try:
            init = tokenize_init(init_text)
        except Exception:
            skipped += 1
            continue
        if dims and dims[0] is None:
            dims[0] = len(init)
        if any(not isinstance(x, int) or x <= 0 for x in dims):
            skipped += 1
            continue
        base = typ.replace("const ", "").strip()
        if not types.info(base):
            skipped += 1
            continue
        entries, total = fill(types, base, dims, init, sym)
        if total > 400000:
            skipped += 1
            continue
        img, mask, strings, enum_tokens = image(entries, total, sym)
        if not any(img) and not strings:
            skipped += 1            # zero-initialised work buffers
            continue
        res = find(pe, img, mask, strings, sections, a.tolerance)
        if not res:
            short.append((fn, name, base, dims, img, mask, enum_tokens))
            continue
        _, offs, bad, sok = res
        if len(offs) > 1:
            pending.append((fn, name, base, dims, offs, bad, enum_tokens, len(strings)))
            continue
        off = offs[0]
        placed.setdefault(fn, []).append(off)
        record(name, fn, base, dims, off, bad, enum_tokens, len(strings))
        found += 1
    # several equal places: take the one nearest the arrays of the same source file (the compiler keeps a
    # file's tables together)
    for fn, name, base, dims, offs, bad, enum_tokens, ns in pending:
        near = placed.get(fn)
        if not near:
            print("   %-12s %-24s ambiguous (%d places)" % (fn, name, len(offs)))
            continue
        off = min(offs, key=lambda o: min(abs(o - p) for p in near))
        if min(abs(off - p) for p in near) > 0x4000:
            print("   %-12s %-24s ambiguous (%d places, none near its file's tables)" % (fn, name, len(offs)))
            continue
        record(name, fn, base, dims, off, bad, enum_tokens, ns)
        found += 1
    # arrays too short (or too zero) to search the whole program for: look next to their file's tables,
    # and take the place only when it is the one exact match there
    for fn, name, base, dims, img, mask, enum_tokens in short:
        near = placed.get(fn)
        hits = set()
        if near and any(img) and sum(mask) >= 2:
            d = pe.d
            lo_, hi_ = max(0, min(near) - 0x2000), min(len(d), max(near) + 0x2000)
            first = next(i for i in range(len(img)) if mask[i])
            j = first
            while j < len(img) and mask[j]:
                j += 1
            needle = img[first:j]
            p = d.find(needle, lo_, hi_)
            while p >= 0:
                c = p - first
                if c >= 0 and all(d[c + i] == img[i] for i in range(len(img)) if mask[i]):
                    hits.add(c)
                p = d.find(needle, p + 1, hi_)
        if len(hits) == 1:
            off = hits.pop()
            record(name, fn, base, dims, off, 0, enum_tokens, 0)
            found += 1
        else:
            print("   %-12s %-24s %s" % (fn, name, "not found" if not hits else "ambiguous (%d places)" % len(hits)))
    discover_towners(a, pe, prog, sym)
    json.dump(layout, open(LAYOUT, "w"), indent=1, sort_keys=True)
    print("%s: %d arrays found, %d skipped (no data or types this tool doesn't lay out) -> %s" % (
        a.label, found, skipped, LAYOUT))


def discover_towners(a, pe, prog, sym):
    """The townspeople are set up in code (InitSmith, InitTavern...): their position and animation order
    are pushed as arguments of InitTownerInfo next to the strcpy of their name. Find each name's code
    reference, then the pushes before it, and keep the offsets of those immediates."""
    t = read_source(a.devilution, "towners.cpp", {"HELLFIRE"} if a.hellfire else set())
    text = [(sva, sva + vs, ra) for name, sva, vs, ra, rs in pe.secs if name.startswith(".text")]
    out = []
    for fm in re.finditer(r"void\s+(Init\w+)\s*\(\)\s*\{(.*?)\n\}", t, flags=re.S):
        body = fm.group(2)
        call = re.search(r"InitTownerInfo\(numtowners,\s*(\w+),\s*(\w+),\s*(\w+),\s*(-?\w+),\s*(-?\w+),\s*(-?\w+),\s*(\w+)\)", body)
        name = re.search(r'strcpy\(towner\[numtowners\]._tName,\s*"([^"]+)"\)', body)
        if not call or not name:
            continue
        w, sel, typ, x, y, ao, tp = call.groups()
        vals = [evaluate(v, sym) for v in (ao, y, x)]      # pushed together (tp is pushed before a mov)
        if any(not isinstance(v, int) for v in vals):
            out.append({"function": fm.group(1), "name": name.group(1), "found": False})
            continue
        pat = b"".join(b"\x6a" + (v & 0xff).to_bytes(1, "little") for v in vals)
        hits = []
        for site in pe_string_sites_code(pe, name.group(1), text):
            lo_ = max(0, site - 600)
            p_ = pe.d.find(pat, lo_, site)
            while p_ >= 0:
                hits.append(p_)
                p_ = pe.d.find(pat, p_ + 1, site)
        if len(set(hits)) == 1:
            p_ = hits[0]
            out.append({"function": fm.group(1), "name": name.group(1), "type": typ, "found": True,
                        "ao": pe.va(p_ + 1), "y": pe.va(p_ + 3), "x": pe.va(p_ + 5)})
        else:
            out.append({"function": fm.group(1), "name": name.group(1), "found": False})
    prog["towners"] = out
    print("%s: %d of %d townspeople found in the code" % (a.label, sum(1 for o in out if o["found"]), len(out)))


def pe_string_sites_code(pe, s, text):
    """Code positions that use the address of string s (push imm32 / mov)."""
    out = []
    o = pe.d.find(s.encode("latin-1") + b"\0")
    while o >= 0:
        va = pe.va(o)
        if va:
            needle = struct.pack("<I", va)
            for sva, eva, ra in text:
                q = pe.d.find(needle, ra, ra + (eva - sva))
                while q >= 0:
                    out.append(q)
                    q = pe.d.find(needle, q + 1, ra + (eva - sva))
        o = pe.d.find(s.encode("latin-1") + b"\0", o + 1)
    return out


def read_value(pe, va, lt):
    t = lt.replace("const ", "").strip()
    if t.endswith("*") or t == "fnptr":
        v = pe.read(va, 4, False)
        if t == "fnptr":
            return hex(v) if v else ""
        s = pe.cstr(v) if v else ""
        return (s or ("0x%x" % v if v else "")).replace("\t", " ").replace("\n", "\\n").replace("\r", "")
    s, signed = BASIC.get(t, (4, True))
    if signed is None:
        return str(struct.unpack("<f", struct.pack("<I", pe.read(va, 4, False)))[0])
    return str(pe.read(va, s, bool(signed)))


def cmd_extract(a):
    layout = json.load(open(LAYOUT))
    for path in a.programs:
        pe = PE(path)
        prog = layout.get(pe.sha)
        if not prog:
            print("%s: not in the layout (run discover)" % path)
            continue
        odir = os.path.join(a.out, prog["name"], "arrays")
        os.makedirs(odir, exist_ok=True)
        index = []
        for name, t in sorted(prog["arrays"].items()):
            dims, size = t["dims"], t["elem_size"]
            n = 1
            for d in dims:
                n *= d
            cols = [f["name"] for f in t["fields"]]
            single = len(cols) == 1
            rows = []
            for i in range(n):
                idx = []
                rem = i
                for d in reversed(dims):
                    idx.append(rem % d)
                    rem //= d
                idx = list(reversed(idx))
                vals = []
                for f in t["fields"]:
                    v = read_value(pe, t["va"] + i * size + f["offset"], f["type"])
                    vals.append(f["labels"].get(v, v) if f["labels"] else v)
                rows.append(idx + vals)
            head = ["i%d" % k for k in range(len(dims))] + (["value"] if single else cols)
            if single and len(dims) == 2:      # a grid: one row per first index
                grid = {}
                for r in rows:
                    grid.setdefault(r[0], []).append(r[2])
                head = ["i0"] + ["%d" % k for k in range(dims[1])]
                rows = [[k] + v for k, v in sorted(grid.items())]
            with open(os.path.join(odir, name + ".tsv"), "w", encoding="utf-8", newline="") as f:
                w = csv.writer(f, delimiter="\t", lineterminator="\n")
                w.writerow(head)
                w.writerows(rows)
            index.append((name, t["file"], "x".join(str(d) for d in dims), t["type"]))
        tw = [x for x in prog.get("towners", []) if x.get("found")]
        if tw:
            with open(os.path.join(odir, "towners.tsv"), "w", encoding="utf-8") as f:
                f.write("name\ttype\tx\ty\tanimOrder\n")
                for x in tw:
                    f.write("%s\t%s\t%d\t%d\t%d\n" % (x["name"], x["type"], pe.read(x["x"], 1, True),
                                                   pe.read(x["y"], 1, True), pe.read(x["ao"], 1, True)))
            index.append(("towners", "towners.cpp (code)", str(len(tw)), "TownerInfo"))
        with open(os.path.join(odir, "_index.tsv"), "w", encoding="utf-8") as f:
            f.write("array\tsource file\tsize\ttype\n")
            f.writelines("%s\t%s\t%s\t%s\n" % x for x in index)
        print("%s: %d arrays -> %s" % (prog["name"], len(index), odir))


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest="cmd", required=True)
    d = sub.add_parser("discover")
    d.add_argument("program")
    d.add_argument("devilution", help="a checkout of github.com/diasurgical/devilution")
    d.add_argument("--label", default="diablo")
    d.add_argument("--hellfire", action="store_true", help="read the source with HELLFIRE defined")
    d.add_argument("--tolerance", type=float, default=0.02, help="share of bytes allowed to differ")
    d.add_argument("--towners-only", action="store_true", help="only the townspeople (keeps the arrays found before)")
    e = sub.add_parser("extract")
    e.add_argument("programs", nargs="+")
    e.add_argument("--out", default="out/tables")
    a = ap.parse_args()
    {"discover": cmd_discover, "extract": cmd_extract}[a.cmd](a)


if __name__ == "__main__":
    main()
