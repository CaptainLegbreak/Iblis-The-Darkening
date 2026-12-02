#!/usr/bin/env python3
"""Diablo I's interface text from the game program: the store menus, the panels, item descriptions, object and
shrine names, the game menu and help, which live in the code rather than in a text table.

The Devilution source reconstruction (github.com/diasurgical/devilution) is used only to find each string in the
player's own Diablo.exe / hellfire.exe and to label it by where the code uses it (file.function.n). The layout file
keeps labels and addresses; no text. The strings are read from the player's program into
out/tables/<game>/arrays/ui_strings.tsv and are never committed.

  python tools/exestrings.py discover <Diablo.exe> <hellfire.exe> <devilution checkout>
  python tools/exestrings.py extract <Diablo.exe> <hellfire.exe>
"""
import argparse
import csv
import json
import os
import re
import sys

sys.path.insert(0, os.path.dirname(__file__))
from exetables import PE  # noqa: E402

LAYOUT = os.path.join(os.path.dirname(__file__), "exestrings_layout.json")
# the code files whose strings the player reads (Source/<name>.cpp)
FILES = ["control", "stores", "items", "inv", "gamemenu", "gmenu", "diablo", "quests", "help", "objects", "towners",
         "multi", "plrmsg", "cursor", "automap", "spells", "player", "minitext", "interfac", "trigs", "msg"]
SKIP_LINE = re.compile(r"#\s*include|#\s*pragma|app_fatal|ErrDlg|assert|TermMsg|DUMMY|SDrawMessageBox|"
                       r"DirErrorDlg|InsertCDDlg|FileErrDlg|ErrOkDlg|SFileOpen|LoadFileInMem|GetPrivateProfile|"
                       r"WritePrivateProfile|SRegLoad|SRegSave|OutputDebugString|log_printf|DebugMsg")
SKIP_TEXT = re.compile(r"(?i)\.(cel|cl2|wav|smk|pal|trn|dun|til|min|amp|sol|mpq|dll|exe|txt|ini|sv|hsv|bin)\b|\\")
LIT = re.compile(r'"((?:[^"\\\n]|\\.)*)"')
FUNC = re.compile(r"^(?:static\s+|inline\s+|__fastcall\s+)*[A-Za-z_][\w\s\*&:<>,]*?\b([A-Za-z_]\w*)\s*\([^;{}]*\)\s*$")


def unescape(s):
    out, i = [], 0
    while i < len(s):
        c = s[i]
        if c == "\\" and i + 1 < len(s):
            n = s[i + 1]
            if n == "x":
                m = re.match(r"[0-9a-fA-F]{1,2}", s[i + 2:])
                out.append(chr(int(m.group(0), 16)))
                i += 2 + len(m.group(0))
                continue
            out.append({"n": "\n", "t": "\t", "r": "\r", "0": "\0", "\\": "\\", '"': '"', "'": "'"}.get(n, n))
            i += 2
            continue
        out.append(c)
        i += 1
    return "".join(out)


def literals(path):
    """-> [(label, text)] for one source file, in order."""
    stem = os.path.basename(path)[:-4]
    text = open(path, encoding="latin-1").read()
    text = re.sub(r"/\*.*?\*/", lambda m: "\n" * m.group(0).count("\n"), text, flags=re.S)
    func, pending, counts, found = "global", None, {}, []
    for line in text.split("\n"):
        code = re.sub(r"//.*$", "", line)
        m = FUNC.match(code)
        if m and not code.rstrip().endswith(";"):
            pending = m.group(1)
        if code.startswith("{") and pending:
            func, pending = pending, None
        elif code.startswith("}"):
            func = "global"
        if SKIP_LINE.search(code):
            continue
        for lm in LIT.finditer(code):
            s = unescape(lm.group(1))
            if len(s) < 2 or not re.search(r"[A-Za-z]{2}", s) or SKIP_TEXT.search(s):
                continue
            n = counts.get(func, 0)
            counts[func] = n + 1
            found.append(("%s.%s.%d" % (stem, func, n), s))
    return found


def find(pe, s):
    """-> the address of s as a whole C string in the program's data, or None."""
    try:
        b = s.encode("cp1252") + b"\0"
    except UnicodeEncodeError:
        return None
    for name, sva, vs, ra, rs in pe.secs:
        if name.startswith(".text"):
            continue
        o = pe.d.find(b, ra, ra + rs)
        while o >= 0:
            if o == ra or pe.d[o - 1] == 0:
                return pe.va(o)
            o = pe.d.find(b, o + 1, ra + rs)
    return None


def discover(a):
    exes = {"diablo": PE(a.diablo), "hellfire": PE(a.hellfire)}
    labels, missing = {}, 0
    for f in FILES:
        p = os.path.join(a.source, "Source", f + ".cpp")
        if not os.path.exists(p):
            continue
        for label, s in literals(p):
            where = {g: find(pe, s) for g, pe in exes.items()}
            if not any(where.values()):
                missing += 1
                continue
            labels[label] = {g: v for g, v in where.items() if v}
    layout = {"about": "Labels (source file.function.n) and addresses of Diablo I's interface strings in the player's "
                       "programs; no text. Made by tools/exestrings.py discover.",
              "programs": {g: pe.sha for g, pe in exes.items()}, "strings": labels}
    json.dump(layout, open(LAYOUT, "w", encoding="utf-8"), indent=1, sort_keys=True)
    print("%d strings located (%d of the source's literals not in either program: debug text or Hellfire-only "
          "paths left out)" % (len(labels), missing))


def extract(a):
    L = json.load(open(LAYOUT, encoding="utf-8"))
    for g, path in (("diablo", a.diablo), ("hellfire", a.hellfire)):
        pe = PE(path)
        if pe.sha != L["programs"][g]:
            print("%s: not the program the layout was made from (%s); skipped" % (path, pe.sha[:12]))
            continue
        rows = []
        for label, where in sorted(L["strings"].items()):
            if g in where:
                s = pe.cstr(where[g])
                if s is not None:
                    rows.append((label, s.replace("\r", "").replace("\n", "\\n").replace("\t", " ")))
        out = os.path.join(a.tables, g, "arrays")
        os.makedirs(out, exist_ok=True)
        with open(os.path.join(out, "ui_strings.tsv"), "w", encoding="utf-8", newline="") as fh:
            w = csv.writer(fh, delimiter="\t", lineterminator="\n")
            w.writerow(["label", "value"])
            w.writerows(rows)
        print("%s: %d interface strings -> %s" % (g, len(rows), os.path.join(out, "ui_strings.tsv")))


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    sub = ap.add_subparsers(dest="cmd", required=True)
    d = sub.add_parser("discover")
    d.add_argument("diablo")
    d.add_argument("hellfire")
    d.add_argument("source")
    e = sub.add_parser("extract")
    e.add_argument("diablo")
    e.add_argument("hellfire")
    e.add_argument("--tables", default="out/tables")
    a = ap.parse_args()
    discover(a) if a.cmd == "discover" else extract(a)


if __name__ == "__main__":
    sys.exit(main())
