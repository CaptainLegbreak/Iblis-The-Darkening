"""Layer 2 for the quests: Diablo I's and Hellfire's quests, 1:1, for the engine.

  python tools/translate_quests.py --game hellfire

Reads the quest table, Qtalklist and text layer 1 took from the player's program (out/tables/<game>/quests.tsv,
arrays/Qtalklist.tsv, text.tsv), the layer 2 item tables for the rewards, and rules/quests.json (each quest's
triggers, steps and rewards, written down from Diablo I's code). Writes out/d2/tables/quests.tsv,
quest_talk.tsv (what each townsperson says about each quest) and quests_report.txt (never committed).
"""
import argparse
import json
import os
import sys

sys.path.insert(0, os.path.dirname(__file__))
from translate_monsters import num, tsv, write  # noqa: E402

HERE = os.path.dirname(__file__)
TALKERS = ["TOWN_SMITH", "TOWN_HEALER", "TOWN_DEADGUY", "TOWN_TAVERN", "TOWN_STORY", "TOWN_DRUNK", "TOWN_WITCH",
           "TOWN_BMAID", "TOWN_PEGBOY", "TOWN_COW"]
HF_TALKERS = ["TOWN_FARMER", "TOWN_GIRL", "TOWN_COWFARM"]
SET_LEVELS = {0: "", 1: "SL_SKELKING", 2: "SL_BONECHAMB", 3: "SL_MAZE", 4: "SL_POISONWATER", 5: "SL_VILEBETRAYER"}
DTYPES = {-1: "", 0: "town", 1: "cathedral", 2: "catacombs", 3: "caves", 4: "hell"}


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--game", default="hellfire", choices=("diablo", "hellfire"))
    ap.add_argument("--tables", default="out/tables")
    ap.add_argument("--d2tables", default="out/d2/tables")
    ap.add_argument("--rules", default=os.path.join(HERE, "..", "rules", "quests.json"))
    ap.add_argument("--out", default="out/d2/tables")
    a = ap.parse_args()

    rules = json.load(open(a.rules, encoding="utf-8"))
    src = os.path.join(a.tables, a.game)
    table = [r for r in tsv(os.path.join(src, "quests.tsv")) if num(r["qdtype"]) != 255]
    text = tsv(os.path.join(src, "text.tsv"))
    talk = tsv(os.path.join(src, "arrays", "Qtalklist.tsv"))
    talkers = TALKERS + (HF_TALKERS if a.game == "hellfire" else ["TOWN_PRIEST"])
    uniques = {r.get("d1Name"): r for r in tsv(os.path.join(a.d2tables, "uniqueitems.tsv"))}
    misc = {}
    for r in tsv(os.path.join(a.d2tables, "misc.tsv")):
        if r.get("code", "").startswith("d"):
            misc.setdefault(r.get("d1Name") or r.get("name"), r)
    # Diablo I's text ids (TEXT_...) to text.tsv rows: the labels exearrays.py voted for Qtalklist's values
    layout = json.load(open(os.path.join(HERE, "exearrays_layout.json"), encoding="utf-8"))
    maps = [v["arrays"]["Qtalklist"]["fields"][0].get("labels", {}) for v in layout.values()
            if "Qtalklist" in v.get("arrays", {})]
    maps.sort(key=len)
    labels = (maps[-1] if a.game == "hellfire" else maps[0]) if maps else {}
    text_id = {lab: int(k) for k, lab in labels.items()}
    group_of = {qid: n + 1 for n, g in enumerate(rules["state"]["groups"]) for qid in g}
    either = set(rules["state"]["either"])
    rows, talk_rows, problems = [], [], []
    for i, t in enumerate(table):
        spec = rules["quests"][i] if i < len(rules["quests"]) else {}
        qid = spec.get("id", "Q_%d" % i)
        if spec.get("name") and spec["name"] != t["qlstr"]:
            problems.append("quest %d is %r in the program, %r in the rules" % (i, t["qlstr"], spec["name"]))
        rewards = []
        for rw in spec.get("reward", []):
            if "unique" in rw:
                u = uniques.get(rw["unique"])
                rewards.append(u["index"] if u else "?" + rw["unique"])
                if not u:
                    problems.append("%s: no layer 2 unique %r" % (qid, rw["unique"]))
            elif "item" in rw:
                m = misc.get(rw["item"])
                rewards.append(m["code"] if m else "?" + rw["item"])
                if not m:
                    problems.append("%s: no layer 2 item %r" % (qid, rw["item"]))
            elif "spell" in rw:
                rewards.append("spell:%s+%d" % (rw["spell"], rw.get("levels", 1)))
            else:
                rewards.append("special")
        msg = num(t["qdmsg"])
        rows.append({"Id": "darkening:" + qid.lower(), "index": i, "name": t["qlstr"],
                     "level": t["qdlvl"], "multiplayerLevel": t["qdmultlvl"] if num(t["qdmultlvl"]) >= 0 else "",
                     "setLevel": SET_LEVELS.get(num(t["qslvl"]), t["qslvl"]),
                     "setLevelType": DTYPES.get(num(t["qlvlt"]), t["qlvlt"]),
                     "multiplayer": 1 if num(t["qflags"]) & 1 else 0,
                     "group": group_of.get(qid, ""), "eitherOr": 1 if qid in either else "",
                     "logText": msg, "logTextOk": 1 if 0 <= msg < len(text) else 0,
                     "reward": ",".join(rewards),
                     "rewardOtherClasses": ",".join("skillpoints:%d" % x["skill_points"] for x in
                                                    spec.get("other_classes", {}).get("reward", [])),
                     "hellfire": 1 if i >= 16 else "",
                     "start": spec.get("start", ""), "done": spec.get("done", ""), "ui": "diablo1"})
        for k, row in enumerate(talk):
            if k >= len(talkers):
                break
            v = row.get(str(i), "-1")
            if v not in ("-1", "", None):
                talk_rows.append({"quest": "darkening:" + qid.lower(), "townsperson": talkers[k], "textId": v,
                                  "text": text_id.get(v, v)})
                if v not in text_id:
                    problems.append("%s: no text row for %s" % (qid, v))
    os.makedirs(a.out, exist_ok=True)
    write(os.path.join(a.out, "quests.tsv"), rows)
    write(os.path.join(a.out, "quest_talk.tsv"), talk_rows)
    with open(os.path.join(a.out, "quests_report.txt"), "w", encoding="utf-8") as f:
        for r in rows:
            f.write("%-2d %-28s level %-3s mp %-3s %-16s %-4s group %-2s reward %s\n" % (
                r["index"], r["name"], r["level"], r["multiplayerLevel"] or "-", r["setLevel"] or "-",
                "any" if r["multiplayer"] else "sp", r["group"] or "-", r["reward"] or "-"))
        f.write("\n%d lines from the townspeople about the quests (Qtalklist)\n" % len(talk_rows))
        f.write("\nProblems:\n" + ("".join("  %s\n" % p for p in problems) or "  none\n"))
    print("%d quests, %d talk lines -> %s" % (len(rows), len(talk_rows), a.out))
    for p in problems:
        print("  problem: " + p)


if __name__ == "__main__":
    main()
