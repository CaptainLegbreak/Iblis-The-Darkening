"""Layer 2 for the missiles: Diablo I's missile table as Diablo II missiles.txt rows.

  python tools/translate_missiles.py --game hellfire --d2 "../../Diablo II/patch_d2.mpq"

Reads Diablo I's missiles, their sprite sets and sounds (out/tables/<game>/missiles.tsv, missile_sprites.tsv,
sounds.tsv), the converted missile art (out/d2/missiles/), rules/missiles.json and Diablo II's missiles.txt from
the player's archive. Writes out/d2/tables/missiles.tsv and missiles_report.txt (never committed).
"""
import argparse
import json
import os
import sys

sys.path.insert(0, os.path.dirname(__file__))
from translate_monsters import d2_text, num, tsv, write  # noqa: E402
from translate_sounds import sound_name  # noqa: E402

HERE = os.path.dirname(__file__)
ELEMENTS = {"Fire": "fire", "Lightning": "ltng", "Magic": "mag", "Acid": "pois", "None": ""}


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--game", default="hellfire", choices=("diablo", "hellfire"))
    ap.add_argument("--tables", default="out/tables")
    ap.add_argument("--art", default="out/d2/missiles")
    ap.add_argument("--d2", required=True, help="Diablo II archive with missiles.txt (patch_d2.mpq for 1.14d)")
    ap.add_argument("--rules", default=os.path.join(HERE, "..", "rules", "missiles.json"))
    ap.add_argument("--out", default="out/d2/tables")
    a = ap.parse_args()

    R = json.load(open(a.rules, encoding="utf-8"))
    src = os.path.join(a.tables, a.game)
    mis = tsv(os.path.join(src, "missiles.tsv"))
    spr = {num(r["graphic"]): r for r in tsv(os.path.join(src, "missile_sprites.tsv"))}
    snd = tsv(os.path.join(src, "sounds.tsv")) if os.path.exists(os.path.join(src, "sounds.tsv")) else []
    art = {f.lower(): f for f in os.listdir(a.art)} if os.path.isdir(a.art) else {}
    d2 = {r["Missile"]: r for r in d2_text(a.d2, "missiles.txt") if r.get("Missile")}
    group = {m: g for g in R["groups"] for m in g["missiles"]}
    rows, report, problems = [], [], []
    sr = json.load(open(os.path.join(os.path.dirname(a.rules), "sounds.json"), encoding="utf-8"))
    absent = {x.lower() for x in sr.get("absent", {}).get("paths", [])}

    def sound(i):
        i = num(i, -1)
        if 0 <= i < len(snd):
            path = snd[i].get("path", "")
            # Hellfire's never-shipped sounds stay silent (rules/sounds.json)
            return "" if not path or path.lower() in absent else sound_name(path)
        return ""
    for i, m in enumerate(mis):
        g = group.get(m["id"])
        if not g:
            problems.append("%s: no group" % m["id"])
            continue
        model = d2.get(g["model"])
        if not model:
            problems.append("%s: no Diablo II missile %r" % (m["id"], g["model"]))
            continue
        row = {k: v for k, v in model.items() if k and not k.startswith("*")}
        name = "darkening:" + m["id"].lower()
        fn = "darkening:" + m["id"]
        row.update({"Missile": name, "Id": "", "pSrvDoFunc": fn, "pCltDoFunc": fn, "pSrvHitFunc": fn,
                    "pCltHitFunc": fn, "EType": ELEMENTS.get(m["element"], "") or model.get("EType", "")})
        g_ = num(m["graphic"], 255)
        s = spr.get(g_)
        files, dirs, lens, delays = [], 0, [], []
        if s and m["draw"] == "true":
            n = num(s["numFrames"])
            base = s["name"].strip()
            if n > 1:
                files = [art.get("%s%d.dc6" % (base.lower(), k + 1), "") for k in range(n)]
            else:
                files = [art.get("%s.dc6" % base.lower(), "")]
            lens = [num(x) for x in s["frameLength"].split(",")][:n]
            delays = [num(x) for x in s["frameDelay"].split(",")][:n]
            dirs = n
            if not all(files):
                problems.append("%s: art %s not all converted (%d of %d)" % (m["id"], base, sum(1 for f in files if f),
                                                                           n))
            row.update({"CelFile": files[0].rsplit(".", 1)[0] if files and files[0] else "",
                        "AnimLen": lens[0] if lens else "",
                        "AnimSpeed": round(256 * 20 / 25 / max(1, delays[0] if delays else 1)), "animrate": 1024,
                        "Size": max(1, num(s["width"]) // 32)})
        else:
            row["CelFile"] = ""
        row.update({"d1Id": i, "d1Name": m["id"], "d1Kind": R["kinds"].get(m["type"], m["type"]),
                    "d1Drawn": 1 if m["draw"] == "true" else 0, "d1Element": m["element"],
                    "d1Art": ",".join(f.rsplit(".", 1)[0] for f in files if f), "d1Sets": dirs,
                    "d1FrameLengths": ",".join(map(str, lens)), "d1FrameDelays": ",".join(map(str, delays)),
                    "d1Width": s["width"] if s else "", "d1CastSound": sound(m["castSound"]),
                    "d1HitSound": sound(m["hitSound"]), "d2Model": g["model"]})
        # Diablo I plays the cast sound when the missile starts: Diablo II's TravelSound does the same
        row["TravelSound"], row["HitSound"] = row["d1CastSound"], row["d1HitSound"]
        rows.append(row)
        report.append("%3d %-22s %-6s %-9s %-16s %-3s sets  %s" % (i, m["id"], row["d1Kind"], m["element"],
                                                                g["model"], dirs or "-", row["d1Art"][:40] or "-"))
    os.makedirs(a.out, exist_ok=True)
    write(os.path.join(a.out, "missiles.tsv"), rows)
    with open(os.path.join(a.out, "missiles_report.txt"), "w", encoding="utf-8") as f:
        f.write("id  Diablo I missile        kind   element   Diablo II model  art\n")
        f.writelines(r + "\n" for r in report)
        f.write("\nProblems:\n" + ("".join("  %s\n" % p for p in problems) or "  none\n"))
    print("%d missiles -> %s; %d drawn, %d with sounds" % (
        len(rows), a.out, sum(1 for r in rows if r["d1Drawn"]), sum(1 for r in rows if r["d1CastSound"] or
                                                                    r["d1HitSound"])))
    for p in problems:
        print("  problem: " + p)


if __name__ == "__main__":
    main()
