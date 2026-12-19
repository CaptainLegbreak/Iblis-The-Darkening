"""Layer 2 for the objects: Diablo I's object table as Diablo II objects.txt rows.

  python tools/translate_objects.py --game hellfire --d2 "../../Diablo II/patch_d2.mpq"

Reads AllObjects and the art load lists layer 1 took from the player's program (out/tables/<game>/arrays), the
rules in rules/objects.json and Diablo II's objects.txt from the player's archive. Writes
out/d2/tables/objects.tsv and objects_report.txt (never committed).
"""
import argparse
import json
import os
import sys

sys.path.insert(0, os.path.dirname(__file__))
from translate_monsters import d2_text, num, tsv, write  # noqa: E402

HERE = os.path.dirname(__file__)
# Diablo II's columns that describe the look; Diablo I's art and flags replace them. Everything else (operate,
# populate, init and client functions, sub-class, modes, door and shrine flags) is the model's.
VISUAL = ["SizeX", "SizeY", "Xoffset", "Yoffset", "Xspace", "Yspace", "Left", "Top", "Width", "Height", "Red",
          "Green", "Blue", "HD", "TR", "LG", "RA", "LA", "RH", "LH", "SH", "S1", "S2", "S3", "S4", "S5", "S6", "S7",
          "S8", "TotalPieces", "Overlay", "Draw", "DrawUnder", "Flicker"]


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--game", default="hellfire", choices=("diablo", "hellfire"))
    ap.add_argument("--tables", default="out/tables")
    ap.add_argument("--d2", required=True, help="Diablo II archive with objects.txt (patch_d2.mpq for 1.14d)")
    ap.add_argument("--rules", default=os.path.join(HERE, "..", "rules", "objects.json"))
    ap.add_argument("--out", default="out/d2/tables")
    a = ap.parse_args()

    rules = json.load(open(a.rules, encoding="utf-8"))
    arr = os.path.join(a.tables, a.game, "arrays")
    objs = [r for r in tsv(os.path.join(arr, "AllObjects.tsv"))]
    lists = {}
    for key, name in (("", "ObjMasterLoadList"), ("Crypt", "ObjCryptLoadList"), ("Hive", "ObjHiveLoadList")):
        path = os.path.join(arr, name + ".tsv")
        if os.path.exists(path):
            lists[key] = [r["value"] for r in tsv(path)]
    master = {f.lower(): i for i, f in enumerate(lists[""])}
    d2 = d2_text(a.d2, "objects.txt")
    by_desc = {(r.get("description - not loaded") or "").strip(): r for r in d2}
    names = rules["ids"]["names"]
    group = {o: gr for gr in rules["groups"] for o in gr["objects"]}
    skip = set(rules["skip"]["objects"])
    sq = rules["subtiles_per_square"]
    rows, report, problems = [], [], []
    for i, o in enumerate(objs):
        if i >= len(names) or num(o["oload"]) < 0:
            continue
        oid = names[i]
        if oid in skip:
            continue
        gr = group.get(oid)
        if not gr:
            problems.append("%s: no group" % oid)
            continue
        model = by_desc.get(gr["model"])
        if not model:
            problems.append("%s: no Diablo II object described %r" % (oid, gr["model"]))
            continue
        row = {k: v for k, v in model.items() if k is not None}
        for k in VISUAL:
            row[k] = ""
        animated = num(o["oAnimFlag"]) == 1
        solid = num(o["oSolidFlag"]) == 1
        sel = num(o["oSelFlag"]) > 0
        fullbright = num(o["oLightFlag"]) == 0
        row.update({"Name": "darkening:" + oid.lower(), "description - not loaded": "Diablo I " + oid,
                    "Id": "", "Token": "darkening:" + oid.lower(),
                    "SizeX": sq if solid else 1, "SizeY": sq if solid else 1,
                    "Selectable0": 1 if sel else 0, "TrapProb": 100 if oid.startswith("TCHEST") else 0,
                    "FrameCnt0": num(o["oAnimLen"]) if animated else 1,
                    "FrameDelta0": round(256 * 20 / 25 / max(1, num(o["oAnimDelay"]))) if animated else 0,
                    # a still object's frame count is its opening or breaking animation (Diablo II's operating mode)
                    "FrameCnt1": num(o["oAnimLen"]) if not animated and num(o["oAnimLen"]) > 1 else
                    model.get("FrameCnt1", ""),
                    "FrameDelta1": round(256 * 20 / 25) if not animated and num(o["oAnimLen"]) > 1 else
                    model.get("FrameDelta1", ""),
                    "CycleAnim0": 1 if animated else 0, "Lit0": 1 if fullbright else 0,
                    "HasCollision0": 1 if solid else 0,
                    "BlockMissile": 1 if solid and num(o["oMissFlag"]) == 0 else 0,
                    "IsAttackable0": 1 if num(o["oBreak"]) else model.get("IsAttackable0", 0)})
        if gr.get("operate"):
            row["OperateFn"] = gr["operate"]
        row.update({k: v for k, v in gr.get("set", {}).items()})   # the model's columns this group changes
        f = master.get(o["ofindex"].replace("OFILE_", "").lower())
        art = {k: (lst[f] if f is not None and f < len(lst) else "") for k, lst in lists.items()}
        row.update({"d1Name": gr.get("name", ""), "d1Art": art.get(""), "d1ArtCrypt": art.get("Crypt") if
                    art.get("Crypt") != art.get("") else "", "d1ArtHive": art.get("Hive") if
                    art.get("Hive") != art.get("") else "", "d1Frame": "" if animated else num(o["oAnimDelay"]),
                    "d1Width": o["oAnimWidth"], "d1MinLevel": o["ominlvl"], "d1MaxLevel": o["omaxlvl"],
                    "d1LevelType": o["olvltype"], "d1Theme": o["otheme"], "d1Quest": o["oquest"],
                    "d1Load": o["oload"], "d1Trap": o["oTrapFlag"], "d1Model": gr["model"]})
        if f is None:
            problems.append("%s: art %s not in the load list" % (oid, o["ofindex"]))
        rows.append(row)
        report.append("%-12s %-22s %-20s %-32s %s" % (oid, gr.get("name") or "(scenery)", art.get("") or "-",
                                                       gr["model"], gr.get("operate") or "the model's"))
    os.makedirs(a.out, exist_ok=True)
    write(os.path.join(a.out, "objects.tsv"), rows)
    fns = sorted({r["OperateFn"] for r in rows if str(r["OperateFn"]).startswith("darkening:")})
    with open(os.path.join(a.out, "objects_report.txt"), "w", encoding="utf-8") as fh:
        fh.write("%-12s %-22s %-20s %-32s %s\n" % ("object", "hover name", "art", "Diablo II model", "operate"))
        fh.writelines(x + "\n" for x in report)
        fh.write("\nDarkening functions the engine adds (%d): %s\n" % (len(fns), ", ".join(fns)))
        fh.write("\nProblems:\n" + ("".join("  %s\n" % p for p in problems) or "  none\n"))
    print("%d objects -> %s; %d Darkening functions" % (len(rows), a.out, len(fns)))
    for p in problems:
        print("  problem: " + p)


if __name__ == "__main__":
    main()
