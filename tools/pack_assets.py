#!/usr/bin/env python3
"""The Darkening's graphics and sounds into the content pack, and every reference to them checked.

  python tools/pack_assets.py [--limit 150]

Run after assemble.py. Copies the converted files from out/d2 into out/pack/darkening at the paths the pack's
tables use (rules/pack.json "assets"): Diablo II reads item pictures under data/global/items/ and sounds under
data/global/sfx/; the engine's Darkening functions read Diablo I's own art and media through the two maps this
writes, darkening/art.json and darkening/media.json (Diablo I's path -> the file in the pack). Copies only what is
new or changed, and stops after --limit seconds so it fits a time-limited shell: run it again until it says done.
Then checks every file the tables name: item pictures, drop animations, sounds, Diablo I's monster art and colour
tables, music and spell icons. Writes out/pack/assets_report.txt. The files come from the player's own game and
are never committed.
"""
import argparse
import csv
import json
import os
import re
import shutil
import sys
import time

HERE = os.path.dirname(__file__)


def rows(path):
    with open(path, encoding="cp1252", errors="replace", newline="") as f:
        r = list(csv.reader(f, delimiter="\t"))
    return [dict(zip(r[0], x)) for x in r[1:]] if r else []


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--d2out", default="out/d2")
    ap.add_argument("--out", default="out/pack")
    ap.add_argument("--rules", default=os.path.join(HERE, "..", "rules", "pack.json"))
    ap.add_argument("--limit", type=float, default=1e9, help="stop copying after this many seconds")
    a = ap.parse_args()
    t0 = time.time()
    R = json.load(open(a.rules, encoding="utf-8"))
    A = R["assets"]
    pack = os.path.join(a.out, R["prefix"])

    # 1. copy what is new or changed
    copied = skipped = 0
    stopped = False
    for m in A["copy"]:
        src = os.path.join(a.d2out, m["from"])
        if not os.path.isdir(src):
            continue
        skip = {x.lower() for x in m.get("skip", [])}
        for root, dirs, files in os.walk(src):
            # folders in the source that are not this kind of asset (out/d2/data also holds the string tables)
            dirs[:] = [x for x in dirs if os.path.relpath(os.path.join(root, x), src).replace(os.sep, "/").lower() not in skip]
            for fn in files:
                s = os.path.join(root, fn)
                d = os.path.join(pack, m["to"], os.path.relpath(s, src).lower())  # all lower case, as Diablo II asks
                st = os.stat(s)
                if os.path.exists(d):
                    dt = os.stat(d)
                    if dt.st_size == st.st_size and dt.st_mtime >= st.st_mtime - 2:  # some drives keep coarse times
                        skipped += 1
                        continue
                if time.time() - t0 > a.limit:
                    stopped = True
                    break
                os.makedirs(os.path.dirname(d), exist_ok=True)
                shutil.copy2(s, d)
                copied += 1
            if stopped:
                break
        if stopped:
            break
    if stopped:
        print("%d copied, %d already there; stopped after %ds: run again" % (copied, skipped, a.limit))
        return

    # 2. the maps from Diablo I's paths to the pack's files
    to_of = {m["from"].split("/")[0].lower(): m["to"] for m in A["copy"]}

    def in_pack(rel):  # a path under out/d2 -> its path in the pack, or None
        rel = rel.replace("\\", "/")
        for m in A["copy"]:
            if rel.lower().startswith(m["from"].lower() + "/"):
                return (m["to"] + rel[len(m["from"]):]).lower()
        return None

    man = json.load(open(os.path.join(a.d2out, "manifest.json"), encoding="utf-8"))
    art = {}
    for d1, info in man["files"].items():
        p = in_pack(info["dc6"])
        if p:
            art[d1.lower()] = p
    palshift = {k.lower(): [t.lower() for t in v] for k, v in man.get("palshift", {}).items()}
    media_src = json.load(open(os.path.join(a.d2out, "media", "media.json"), encoding="utf-8"))
    media = {}
    for d1 in media_src.get("files", media_src):
        p = in_pack("media/" + d1.replace("\\", "/").lower())
        if p:
            media[d1.lower()] = p
    own = os.path.join(pack, "darkening")
    os.makedirs(own, exist_ok=True)
    json.dump({"about": "Diablo I's art path -> the converted file in the pack (the engine's Darkening functions)",
               "files": art, "palshift": palshift, "failed": man.get("failed", {})},
              open(os.path.join(own, "art.json"), "w", encoding="utf-8"), indent=1)
    json.dump({"about": "Diablo I's media path (music, videos, speech) -> the file in the pack", "files": media},
              open(os.path.join(own, "media.json"), "w", encoding="utf-8"), indent=1)

    mp = os.path.join(pack, "manifest.json")  # assemble.py's manifest gains the asset maps
    if os.path.exists(mp):
        M = json.load(open(mp, encoding="utf-8"))
        M["assets"] = {"art": "darkening/art.json", "media": "darkening/media.json",
                       "roots": {m["from"]: m["to"] for m in A["copy"]}}
        json.dump(M, open(mp, "w", encoding="utf-8"), indent=1)

    # 3. every file the tables name, checked
    def exists(rel):
        return os.path.exists(os.path.join(pack, rel))

    excel = os.path.join(pack, "excel")
    problems, counts = [], {}

    def check(kind, ok, what):
        counts.setdefault(kind, [0, 0])
        counts[kind][0] += 1
        if not ok:
            counts[kind][1] += 1
            problems.append("%s: %s" % (kind, what))

    for t in ("weapons", "armor", "misc", "uniqueitems"):
        for side in ("", ".darkening"):
            p = os.path.join(excel, t + side + ".txt")
            if not os.path.exists(p):
                continue
            for r in rows(p):
                for col in ("invfile", "flippyfile", "uniqueinvfile"):
                    v = (r.get(col) or "").strip()
                    if v.lower().startswith("darkening\\"):
                        check("item picture" if col != "flippyfile" else "drop animation",
                              exists("data/global/items/" + v.replace("\\", "/").lower() + ".dc6"),
                              "%s %s %s" % (t, r.get("name") or r.get("index") or r.get("code"), v))
    for r in rows(os.path.join(excel, "sounds.txt")):
        v = (r.get("FileName") or "").strip()
        if v.lower().startswith("darkening\\"):
            check("sound", exists("data/global/sfx/" + v.replace("\\", "/").lower()), "%s %s" % (r.get("Sound"), v))
    failed = {k.lower() for k in man.get("failed", {})}
    p = os.path.join(excel, "monstats.darkening.txt")
    if os.path.exists(p):
        for r in rows(p):
            v = (r.get("d1Art") or "").strip().lower()
            if v:
                pat = re.compile(re.escape(v).replace("%c", "[a-z]") + "$")
                hit = [k for k in art if pat.match(k)]
                bad = [k for k in failed if pat.match(k)]
                check("monster art", bool(hit), "%s %s" % (r.get("Id"), v) + (" (one direction failed to convert)" if bad else ""))
            tr = (r.get("d1Trn") or "").strip().lower()
            if tr:
                folder, name = tr.rsplit("\\", 1)
                check("monster colours", name in palshift.get(folder, []), "%s %s" % (r.get("Id"), tr))
    p = os.path.join(excel, "levels.darkening.txt")
    if os.path.exists(p):
        for r in rows(p):
            v = (r.get("d1Music") or "").strip().lower()
            if v:
                check("music", v in media, "%s %s" % (r.get("Name") or r.get("LevelName"), v))
    p = os.path.join(excel, "skills.darkening.txt")
    if os.path.exists(p):
        for r in rows(p):
            v = (r.get("d1IconFile") or "").strip().lower()
            if v:
                check("spell icon", v in art, "%s %s" % (r.get("skill"), v))

    report = os.path.join(a.out, "assets_report.txt")
    with open(report, "w", encoding="utf-8") as f:
        f.write("%d files copied, %d already there; %d art files and %d media files mapped; %d problems\n\n" % (
            copied, skipped, len(art), len(media), len(problems)))
        for k, (n, bad) in sorted(counts.items()):
            f.write("  %-16s %5d named, %d missing\n" % (k, n, bad))
        f.write("\nProblems:\n" + "".join("  %s\n" % p for p in problems[:200]))
        if len(problems) > 200:
            f.write("  ... %d more\n" % (len(problems) - 200))
    print("done: %d copied, %d already there; %d art and %d media files mapped; %d problems (%s)" % (
        copied, skipped, len(art), len(media), len(problems), report))


if __name__ == "__main__":
    sys.exit(main())
