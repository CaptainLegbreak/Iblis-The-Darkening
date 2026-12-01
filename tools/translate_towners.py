"""Layer 2 for Old Tristram's townspeople and shops.

  python tools/translate_towners.py --game hellfire

Reads the town tables layer 1 took from the player's program (out/tables/<game>/arrays: towners, talkname,
premiumlvladd; out/tables/<game>/items.tsv and text.tsv), the layer 2 item tables (out/d2/tables) and the
rules in rules/towners.json and rules/monsters.json. Writes out/d2/tables/towners.tsv (who stands where, what
they say and sell), shops.tsv (each shop's rules), shop_items.tsv (which bases each shop may stock, with their
Diablo I and Diablo II levels) and towners_report.txt (never committed).
"""
import argparse
import json
import os
import statistics
import sys

sys.path.insert(0, os.path.dirname(__file__))
from translate_monsters import num, tsv, write  # noqa: E402

HERE = os.path.dirname(__file__)


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--game", default="hellfire", choices=("diablo", "hellfire"))
    ap.add_argument("--tables", default="out/tables")
    ap.add_argument("--d2tables", default="out/d2/tables")
    ap.add_argument("--rules", default=os.path.join(HERE, "..", "rules"))
    ap.add_argument("--out", default="out/d2/tables")
    a = ap.parse_args()

    rules = json.load(open(os.path.join(a.rules, "towners.json"), encoding="utf-8"))
    mrules = json.load(open(os.path.join(a.rules, "monsters.json"), encoding="utf-8"))
    src = os.path.join(a.tables, a.game)
    towners = tsv(os.path.join(src, "arrays", "towners.tsv"))
    items = tsv(os.path.join(src, "items.tsv"))
    text = tsv(os.path.join(src, "text.tsv"))
    plvl = [num(r["value"]) for r in tsv(os.path.join(src, "arrays", "premiumlvladd.tsv"))]
    bases = {}
    for name in ("weapons", "armor", "misc"):
        for r in tsv(os.path.join(a.d2tables, name + ".tsv")):
            if r.get("d1Index"):
                bases.setdefault(num(r["d1Index"]), []).append(r)
    problems = []

    # Diablo I value caps in Diablo II gold: layer 2's normal-tier cost over Diablo I's value
    ratios = [num(b["cost"]) / num(items[i]["value"]) for i, bs in bases.items() for b in bs
              if b["code"].startswith("d") and i < len(items) and num(items[i]["value"]) > 0 and num(b.get("cost"))]
    scale = statistics.median(ratios) if ratios else 1.0

    # who stands where
    out_t = []
    for t in towners:
        rt = rules["towners"].get(t["type"], {})
        g = rt.get("gossip")
        row = {"Id": "darkening:" + t["type"].lower(), "name": t["name"], "type": t["type"],
               "x": num(t["x"]) * 2, "y": num(t["y"]) * 2, "d1X": t["x"], "d1Y": t["y"], "animOrder": t["animOrder"],
               "shop": rt.get("shop", ""), "greetText": rt.get("greet", ""),
               "gossipFrom": g[0] if g else "", "gossipTo": g[1] if g else "",
               "menu": " | ".join(rt.get("menu", [])), "note": rt.get("note", ""), "ui": "diablo1"}
        for k in ("greet",):
            if rt.get(k) is not None and num(rt[k]) >= len(text):
                problems.append("%s: text row %s beyond text.tsv" % (t["name"], rt[k]))
        out_t.append(row)
    missing = set(rules["towners"]) - {"about"} - {t["type"] for t in towners}
    if missing:
        problems.append("in the rules, not in the program: " + ", ".join(sorted(missing)))

    # which bases each shop may stock
    S = rules["shops"]
    mp = mrules["level_map"]

    def ok(shop, it, i):
        t, misc, spell = it["itemType"], it["miscId"], it["spell"]
        if num(it["dropRate"]) == 0:
            return False
        if shop in ("smith", "premium", "boy"):
            if t in S[shop]["types_not"]:
                return False
            if shop == "smith" and t == "Staff" and spell not in ("", "Null") and not S["smith"]["staff_with_spell"]:
                return False
            return True
        if shop == "witch":
            if t not in S["witch"]["types"]:
                return False
            if any(misc.startswith(x) for x in S["witch"]["misc_not"]) or spell in S["witch"]["spells_not"]:
                return False
            return misc != "BOOK" or True
        if shop == "healer":
            return t == "Misc" and (misc in S["healer"]["misc"] or misc in S["healer"]["single_player_misc"] or
                                    (misc.startswith("SCROLL") and spell in S["healer"]["scroll_spells"] +
                                     S["healer"]["multiplayer_scroll_spells"]))
        return False
    stock = []
    for shop in ("smith", "premium", "witch", "healer", "boy"):
        for i, it in enumerate(items):
            if not ok(shop, it, i):
                continue
            for b in bases.get(i, []):
                sp = it["spell"]
                stock.append({"shop": shop, "code": b["code"], "name": b.get("name", it["name"]), "d1Index": i,
                              "d1MinLevel": it["minMonsterLevel"], "d2Level": b.get("level", ""),
                              "weight": 2 if shop == "smith" and num(it["dropRate"]) == 2 else 1,
                              "singlePlayerOnly": 1 if (shop == "healer" and it["miscId"] in
                                                        S["healer"]["single_player_misc"]) else "",
                              "multiplayerOnly": 1 if (shop == "healer" and sp in
                                                       S["healer"]["multiplayer_scroll_spells"]) else "",
                              "notSinglePlayer": 1 if (shop == "witch" and sp in
                                                       S["witch"]["single_player_spells_not"]) else "",
                              "belowCap": 1 if it["miscId"].startswith("ELIX") else ""})
    # the shops
    out_s = []
    for shop, sh in S.items():
        cnt = sh.get("count", {})
        c = cnt.get(a.game) if isinstance(cnt, dict) else cnt
        mv = sh.get("max_value", {})
        mv = mv.get(a.game) if isinstance(mv, dict) else mv
        row = {"shop": shop, "countMin": c[0] if isinstance(c, list) else c or "",
               "countMax": c[1] if isinstance(c, list) else c or "",
               "d1MaxValue": mv or "", "maxCost": round(mv * scale) if mv else "",
               "fixed": ",".join(b["code"] for i in sh.get("fixed", []) for b in bases.get(i, [])
                                 if b["code"].startswith("d")),
               "multiplayerFixed": ",".join(b["code"] for i in sh.get("multiplayer_fixed", []) for b in
                                            bases.get(i, []) if b["code"].startswith("d")),
               "quality": sh.get("quality", ""), "magicChance": sh.get("magic_chance", ""),
               "staffAlwaysMagic": 1 if sh.get("staff_always_magic") else "",
               "books": "-".join(map(str, sh["books"])) if sh.get("books") else "",
               "price": (sh.get("price") or {}).get(a.game, "") if isinstance(sh.get("price"), dict) else "",
               "lookCost": sh.get("look_cost", ""), "identifyCost": sh.get("identify_cost", ""),
               "freeHealing": 1 if sh.get("free_healing") else "",
               "premiumOffsets": ",".join(map(str, plvl[:c])) if shop == "premium" and isinstance(c, int) else "",
               "maxLevel": sh.get("max_level", ""), "affixFrom": sh.get("affix_from", ""),
               "affixTo": sh.get("affix_to", ""), "sell": rules["prices"]["sell"], "ui": "diablo1"}
        out_s.append(row)
    sl = rules["store_level"]
    levels = []
    for d1 in range(sl["min"], sl["max"] + 1):
        row = {"d1StoreLevel": d1}
        for suf, diff in (("", "normal"), ("(N)", "nightmare"), ("(H)", "hell")):
            m = mp[diff]
            row["d2Level" + suf] = max(m["min"], min(m["max"], round(m["from"] + m["per_level"] * (d1 - 1))))
        levels.append(row)

    os.makedirs(a.out, exist_ok=True)
    write(os.path.join(a.out, "towners.tsv"), out_t)
    write(os.path.join(a.out, "shops.tsv"), out_s)
    write(os.path.join(a.out, "shop_items.tsv"), stock)
    write(os.path.join(a.out, "shop_levels.tsv"), levels)
    with open(os.path.join(a.out, "towners_report.txt"), "w", encoding="utf-8") as f:
        f.write("Diablo I values to Diablo II gold: x %.2f (median of layer 2's normal-tier costs over Diablo I's "
                "values)\n\n" % scale)
        for t in out_t:
            f.write("%-26s %-8s at %3s,%3s (Diablo I %s,%s)  gossip %s-%s\n" % (
                t["name"], t["shop"] or "-", t["x"], t["y"], t["d1X"], t["d1Y"], t["gossipFrom"], t["gossipTo"]))
        f.write("\n")
        for s in out_s:
            n = sum(1 for x in stock if x["shop"] == s["shop"])
            f.write("%-8s %s-%s items, %d bases, max %s gold%s\n" % (
                s["shop"], s["countMin"], s["countMax"], n, s["maxCost"] or "-",
                ", fixed " + s["fixed"] if s["fixed"] else ""))
        f.write("\nShop level (Diablo I) -> Diablo II item level, Normal / Nightmare / Hell:\n")
        for l_ in levels:
            f.write("  %2d -> %s / %s / %s\n" % (l_["d1StoreLevel"], l_["d2Level"], l_["d2Level(N)"], l_["d2Level(H)"]))
        f.write("\nProblems:\n" + ("".join("  %s\n" % p for p in problems) or "  none\n"))
    print("%d townspeople, %d shops, %d shop bases -> %s" % (len(out_t), len(out_s), len(stock), a.out))
    for p in problems:
        print("  problem: " + p)


if __name__ == "__main__":
    main()
