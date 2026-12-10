"""Layer 2 for the sounds: Diablo I's effects, monster, item, speech and voice sounds as Diablo II rows.

  python tools/translate_sounds.py --game hellfire

Reads Diablo I's sound table and the tables that point into it (out/tables/<game>/: sounds.tsv, monsters.tsv,
text.tsv, item_drop_anims.tsv, arrays/ItemDropSnds.tsv, arrays/ItemInvSnds.tsv), the sound ids from
tools/exearrays_layout.json, the layer 2 item and monster tables, the extracted files (out/d2/media) and
rules/sounds.json. Writes out/d2/tables/sounds.tsv, monsounds.tsv, monster_sounds.tsv, item_sounds.tsv,
text_sounds.tsv, class_sounds.tsv and sounds_report.txt (never committed).
"""
import argparse
import json
import os
import re
import sys

sys.path.insert(0, os.path.dirname(__file__))
from translate_monsters import num, tsv, write  # noqa: E402

HERE = os.path.dirname(__file__)


_RULES = json.load(open(os.path.join(HERE, "..", "rules", "sounds.json"), encoding="utf-8"))
_WITH_FOLDER = set(_RULES["names"]["with_folder"])


def sound_name(path):
    """darkening:<file>, at most 31 characters as Diablo II allows; rules/sounds.json names the files that need
    their folder too."""
    parts = re.sub(r"\.wav$", "", path.replace("\\", "/").lower()).split("/")
    base = parts[-1]
    return "darkening:" + ("/".join(parts[-2:]) if base in _WITH_FOLDER else base)


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--game", default="hellfire", choices=("diablo", "hellfire"))
    ap.add_argument("--tables", default="out/tables")
    ap.add_argument("--d2tables", default="out/d2/tables")
    ap.add_argument("--media", default="out/d2/media")
    ap.add_argument("--rules", default=os.path.join(HERE, "..", "rules", "sounds.json"))
    ap.add_argument("--out", default="out/d2/tables")
    a = ap.parse_args()

    R = json.load(open(a.rules, encoding="utf-8"))
    src = os.path.join(a.tables, a.game)
    sfx = tsv(os.path.join(src, "sounds.tsv"))
    layout = json.load(open(os.path.join(HERE, "exearrays_layout.json"), encoding="utf-8"))
    labmaps = [v["arrays"]["ItemDropSnds"]["fields"][0].get("labels", {}) for v in layout.values()
               if "ItemDropSnds" in v.get("arrays", {})]
    labmaps.sort(key=len)
    labels = (labmaps[-1] if a.game == "hellfire" else labmaps[0]) if labmaps else {}
    sfx_id = {lab: int(k) for k, lab in labels.items()}
    problems = []

    def have(path):
        return os.path.exists(os.path.join(a.media, path.replace("\\", "/").lower()))

    rows, seen = [], {}

    def add(path, flags="", group=0):
        name = sound_name(path)
        if name in seen:
            if seen[name] != path.lower():
                problems.append("two files named %s: %s and %s (add it to rules/sounds.json names)" % (
                    name, seen[name], path))
            return name
        if len(name) > 31:
            problems.append("%s is longer than Diablo II's 31 characters" % name)
        seen[name] = path.lower()
        if not have(path):
            problems.append("not extracted: %s" % path)
        rows.append({"Sound": name, "Index": "", "FileName": "darkening\\" + path.lower(), "Volume": R["volume"],
                     "Group Size": group, "Loop": 0, "Fade In": 0, "Fade Out": 0, "Defer Inst": 0,
                     "Stop Inst": 0 if "Stream" in flags else 1, "Duration": 0, "Compound": 0, "Reverb": 1,
                     "Falloff": 1, "Cache": 0, "Async Only": 0, "Priority": 255 if "Stream" in flags else 100,
                     "Stream": 1 if "Stream" in flags else 0, "Stereo": 0, "Tracking": 0, "Solo": 0,
                     "Music Vol": 0, "Block 1": -1, "Block 2": -1, "Block 3": -1, "d1Flags": flags})
        return name
    absent = {x.lower() for x in R.get("absent", {}).get("paths", [])}
    by_index, silent = {}, 0
    for i, s in enumerate(sfx):
        if s.get("path", "").lower() in absent:
            silent += 1
            continue
        if s.get("path"):
            by_index[i] = add(s["path"], s.get("flags", ""))
    # the cut quests' recorded lines (rules/darkening/cut_quests.json): never in Diablo I's sound table
    cut, before = 0, len(rows)
    cq = os.path.join(os.path.dirname(a.rules), "darkening", "cut_quests.json")
    if os.path.exists(cq):
        for q in json.load(open(cq, encoding="utf-8"))["quests"]:
            for files in q["speech"].values():
                for f in files:
                    m = re.fullmatch(r"([a-z]+)(\d+)-(\d+)", f)
                    names = ["%s%0*d" % (m.group(1), len(m.group(2)), k) for k in
                             range(int(m.group(2)), int(m.group(3)) + 1)] if m else [f]
                    for n in names:
                        path = "Sfx\\%s.wav" % (n if "\\" in n else "Towners\\" + n)  # a boss's line: monsters\\x
                        if have(path):  # most are already rows: Diablo I's table lists recordings it never plays
                            add(path, "Stream")
                            cut += 1
    cut_new = len(rows) - before
    # monsters
    M = R["monsters"]
    mons = tsv(os.path.join(src, "monsters.tsv"))
    monsounds, family, seen_names = {}, {}, {}
    for m in mons:
        # the monster table names a second family with the same name "<name> (2)", as translate_monsters does
        seen_names[m["name"]] = seen_names.get(m["name"], 0) + 1
        mid = m["name"] if seen_names[m["name"]] == 1 else "%s (%d)" % (m["name"], seen_names[m["name"]])
        pat = m.get("soundSuffix", "")
        if not pat:
            continue
        key = sound_name(pat.split("%")[0])
        if key not in monsounds:
            ms = {"Id": key}
            for letter, col in M["letters"].items():
                if letter == "s" and m.get("hasSpecialSound") != "true":
                    continue
                takes = [pat.replace("%c", letter).replace("%i", str(t)) for t in range(1, M["takes"] + 1)]
                takes = [t for t in takes if have(t)]
                if not takes:
                    continue
                names = [add(t, "Monster", len(takes)) for t in takes]
                ms[col] = names[0]
            monsounds[key] = ms
        family[mid] = key
    # every monstats row: its own family, or for the uniques and bosses the family they are built on (d1Base)
    mon_map = []
    for r in tsv(os.path.join(a.d2tables, "monstats.tsv")):
        key = family.get(r["Id"]) or family.get(r.get("d1Base", ""))
        if not key:
            problems.append("monster %s has no sound set" % r["Id"])
            continue
        mon_map.append({"Id": r["Id"], "MonSound": key})
    for mid in family:
        if mid not in {x["Id"] for x in mon_map}:
            problems.append("monster family %s not in monstats" % mid)
    # items
    arr = os.path.join(src, "arrays")
    drop_snd = [r["value"] for r in tsv(os.path.join(arr, "ItemDropSnds.tsv"))]
    inv_snd = [r["value"] for r in tsv(os.path.join(arr, "ItemInvSnds.tsv"))]
    anim_index = {}
    for r in tsv(os.path.join(src, "item_drop_anims.tsv")):
        if r.get("index") not in (None, ""):
            anim_index[r["animation"]] = num(r["index"])
    if not anim_index:
        problems.append("item_drop_anims.tsv has no index column: re-run exetables.py extract")
    item_rows = []
    for name in ("weapons", "armor", "misc"):
        for r in tsv(os.path.join(a.d2tables, name + ".tsv")):
            k = anim_index.get(r.get("d1DropAnim", ""))
            if k is None:
                continue
            d, v = drop_snd[k] if k < len(drop_snd) else "", inv_snd[k] if k < len(inv_snd) else ""
            item_rows.append({"code": r["code"], "dropsound": by_index.get(sfx_id.get(d), ""),
                              "usesound": by_index.get(sfx_id.get(v), ""), "d1Drop": d, "d1Inventory": v})
    # speech
    text = tsv(os.path.join(src, "text.tsv"))
    text_rows = [{"text": i, "sound": by_index.get(num(t.get("sfxnr"), -1), ""), "scrolls": t.get("scrlltxt", ""),
                  "speed": t.get("txtspd", "")} for i, t in enumerate(text)]
    # voices
    V = R["voices"]
    voice_rows = []
    for cid, prefix in V["classes"].items():
        for ev, nums in V["events"].items():
            names = [by_index.get(sfx_id.get("%s%s" % (prefix, n))) for n in nums]   # 69B: a second take
            if "%s %s" % (cid, ev) in V.get("override", {}):   # the Warrior dies with PS_DEAD (StartPlayerKill)
                names = [by_index.get(sfx_id.get(V["override"]["%s %s" % (cid, ev)]))]
            names = [n for n in names if n]
            if not names:
                problems.append("%s %s: no %s line" % (cid, ev, prefix))
            voice_rows.append({"class": "darkening:" + cid, "event": ev, "sounds": ",".join(names)})
    os.makedirs(a.out, exist_ok=True)
    write(os.path.join(a.out, "sounds.tsv"), rows)
    write(os.path.join(a.out, "monsounds.tsv"), list(monsounds.values()))
    write(os.path.join(a.out, "monster_sounds.tsv"), mon_map)
    write(os.path.join(a.out, "item_sounds.tsv"), item_rows)
    write(os.path.join(a.out, "text_sounds.tsv"), text_rows)
    write(os.path.join(a.out, "class_sounds.tsv"), voice_rows)
    spoken = sum(1 for t in text_rows if t["sound"])
    with open(os.path.join(a.out, "sounds_report.txt"), "w", encoding="utf-8") as f:
        f.write("%d sounds (%d from Diablo I's table, %d monster takes), %d monster sound sets for %d monsters, "
                "%d items with sounds, %d of %d text lines spoken, %d voice events; %d sounds the game never shipped "
                "left silent; %d cut quest lines\n" % (len(rows), len(by_index), len(rows) - len(by_index) - cut_new,
                                                       len(monsounds), len(mon_map), len(item_rows), spoken,
                                                       len(text_rows), len(voice_rows), silent, cut))
        for v in voice_rows:
            f.write("  %-20s %-12s %s\n" % (v["class"], v["event"], v["sounds"]))
        f.write("\nProblems:\n" + ("".join("  %s\n" % p for p in problems[:50]) or "  none\n"))
        if len(problems) > 50:
            f.write("  ... %d more\n" % (len(problems) - 50))
    print(open(os.path.join(a.out, "sounds_report.txt"), encoding="utf-8").readline().strip())
    print("%d problems" % len(problems))


if __name__ == "__main__":
    main()
