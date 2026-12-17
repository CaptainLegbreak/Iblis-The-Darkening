"""How a class drawn in Diablo II's parts shows the Darkening's weapons, helms, shields and armour: each row's look
(alternateGfx), grip (wclass, 2handedwclass) and component, by rules/items.json's "looks" and "weapon_class" (owner,
2026-12-17). Diablo I's classes are whole figures and go by their manifest's "weaponSets" instead.

Used by tools/engine_pack.py; on a built engine mod:

    python tools/item_looks.py <the engine mod's folder>"""
import json
import os
import sys

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..")


def column(head, rows, name):
    for i, h in enumerate(head):
        if h.lower() == name.lower():
            return i
    head.append(name)
    for r in rows:
        r.append("")
    return len(head) - 1


def base_rules():
    return json.load(open(os.path.join(ROOT, "rules", "items.json"), encoding="utf-8"))["bases"]


def weapon_sets(rules=None):
    """The classes' manifest "weaponSets"."""
    return {k: v for k, v in (rules or base_rules())["weapon_sets"].items() if k != "about"}


def apply(table, head, rows, rules=None):
    rules = rules or base_rules()
    looks = rules["looks"]
    name, kind, gfx, comp = (column(head, rows, c) for c in ("name", "type", "alternateGfx", "component"))
    if table == "weapons":
        one, two = column(head, rows, "wclass"), column(head, rows, "2handedwclass")
    n = 0
    for r in rows:
        t = r[kind]
        look = looks["names"].get(r[name]) or looks["types"].get(t)
        if look:
            r[gfx] = look
            n += 1
        if table == "weapons":
            grip = looks["grips"].get(r[name]) or rules["weapon_class"].get(t, "")
            r[one] = r[two] = grip
            # the hand it is drawn in, as Diablo II's own weapons give it (bows the left, 6; the rest the right, 5): the
            # weapon class comes only from an item with one (D2Common COMPOSIT_GetWeaponClassCode), so without it every
            # weapon was drawn as empty hands (the owner, 2026-12-09)
            r[comp] = "6" if grip == "bow" else "5"
        elif t in ("shie", "helm", "tors"):
            r[comp] = {"shie": "7", "helm": "0", "tors": "1"}[t]
    return n


def main():
    out = sys.argv[1]
    rules = base_rules()
    for table in ("weapons", "armor"):
        path = os.path.join(out, "patches", "base", table + ".patch.txt")
        text = open(path, encoding="latin-1", newline="").read()
        end = "\r\n" if "\r\n" in text else "\n"
        rows = [line.split("\t") for line in text.split(end)]
        head, body = rows[0], [r for r in rows[1:] if len(r) > 1]
        n = apply(table, head, body, rules)
        open(path, "w", encoding="latin-1", newline="").write(end.join("\t".join(r) for r in [head] + body) + end)
        print("%s: %d of %d rows with a Diablo II look" % (table, n, len(body)))
    path = os.path.join(out, "manifest.json")
    manifest = json.load(open(path, encoding="utf-8"))
    for c in manifest["classes"]:
        if c.get("sprite") == "whole":
            c["weaponSets"] = weapon_sets(rules)
    json.dump(manifest, open(path, "w", encoding="utf-8"), indent=2)


if __name__ == "__main__":
    main()
