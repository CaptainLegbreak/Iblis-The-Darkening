#!/usr/bin/env python3
"""Diablo's own monster numbers for 1.0 (owner, 2026-12-07; docs/AUDIT.md, sections 3.1 and 3.2).

Rewrites the numbers of mod/excel/monstats.txt for every monster and unique monster Diablo and Hellfire have:
level, life, damage, to-hit, armour, experience and resistances, for Normal, Nightmare and Hell. They are
worked out the way Hellfire 1.01's code does (Devilution's Source/monster.cpp, InitMonster and PlaceUniqueMonst)
from its tables (Source/monstdat.cpp, built with HELLFIRE), and written with noRatio, so Diablo II takes them as
they are instead of scaling them by monlvl.txt (D2Common DATATBLS_CalculateMonsterStatsByLevel). noRatio also
keeps the row's own level in Nightmare and Hell (D2Game MONSTER init).

- Life is single player's: Diablo halves a monster's life when one player plays (at least 1). Diablo II's own
  bonus for more players (players 2 to 8) adds to it.
- Nightmare and Hell: Hellfire's rules (level +15 / +30; life x3 + 50 / x4 + 100, single player's; damage
  2 x (d + 2) / 4 x d + 6; to-hit +85 / +120; armour +50 / +80; experience 2 x (e + 1000) / 4 x (e + 1000)).
  Diablo keeps to-hit and damage in a byte and experience in 16 bits, so they wrap as in the game.
- A unique monster takes its base monster's numbers for its difficulty, then its own level (2 x its level, or
  its base's level for that difficulty + 5), life, damage and resistances, its base's experience doubled, then its own difficulty step for
  life, level, experience and damage (PlaceUniqueMonst, which follows InitMonster's), and last its own to-hit or
  armour where it has one (mUnqAttr 4 and 8: mUnqVar1, the same in every difficulty; fifteen uniques, 2026-12-10).
- Resistances: resistant takes a quarter of the damage (75 %), immune none (100 %); Hell reads the second set.
- Diablo's life is fixed: 1666 in single player (3333, halved).
- Black Death (MT_YZOMBIE) takes a point of the player's maximum life for good with each hit that lands
  (M_TryH2HHit): the engine's HitMaxLifeDrain column, 1 on its row (Iblis-Engine 0311; 2026-12-10).

Rows Diablo doesn't have (the cut quests' and the Uber bosses', 2.0) are left as they are and listed.

  python tools/d1_monster_numbers.py            # rewrites mod/excel/monstats.txt
  python tools/d1_monster_numbers.py --check    # prints what would change, writes nothing
"""
import argparse
import csv
import io
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
DEV = os.path.join(ROOT, "native", "devilution")
DEFINES = {"HELLFIRE"}


def preprocess(text, defines):
    out, stack = [], []
    for line in text.splitlines():
        s = line.strip()
        m = re.match(r"#\s*(ifdef|ifndef|if|elif|else|endif)\b(.*)", s)
        if not m:
            if all(st[0] for st in stack):
                out.append(line)
            continue
        kw, rest = m.group(1), m.group(2).strip()

        def ev(expr):
            expr = re.sub(r"defined\s*\(\s*(\w+)\s*\)", lambda mm: "1" if mm.group(1) in defines else "0", expr)
            expr = expr.replace("&&", " and ").replace("||", " or ").replace("!", " not ")
            expr = re.sub(r"\bVERSION\b", "109", expr)
            expr = re.sub(r"\b[A-Z_][A-Z0-9_]*\b", "0", expr)
            return bool(eval(expr))
        if kw in ("ifdef", "ifndef", "if"):
            v = (rest in defines) if kw == "ifdef" else (rest not in defines) if kw == "ifndef" else ev(rest)
            stack.append([v, v])          # [active, taken]
        elif kw == "elif":
            st = stack[-1]
            st[0] = (not st[1]) and ev(rest)
            st[1] = st[1] or st[0]
        elif kw == "else":
            st = stack[-1]
            st[0] = not st[1]
            st[1] = True
        else:
            stack.pop()
    return "\n".join(out)


def enums(path):
    """Every enumerator in enums.h with its value."""
    vals = {}
    for body in re.findall(r"enum\s+\w*\s*\{(.*?)\}", open(path, encoding="latin-1").read(), re.S):
        n = -1
        for item in body.split(","):
            item = re.sub(r"//.*", "", item).strip()
            if not item:
                continue
            if "=" in item:
                k, v = [x.strip() for x in item.split("=", 1)]
                try:
                    n = int(eval(re.sub(r"\b([A-Z_][A-Z0-9_]*)\b", lambda mm: str(vals.get(mm.group(1), 0)), v)))
                except Exception:
                    continue
            else:
                k = item
                n += 1
            vals[k] = n
    return vals


def entries(text, array):
    body = text[text.index(array):]
    body = body[body.index("{") + 1:]
    out, depth, cur, rows = [], 0, "", []
    i = 0
    while i < len(body):
        c = body[i]
        if c == '"':
            j = body.index('"', i + 1)
            while body[j - 1] == "\\" and body[j - 2] != "\\":
                j = body.index('"', j + 1)
            cur += body[i:j + 1]
            i = j + 1
            continue
        if c == "{":
            depth += 1
            if depth == 1:
                cur = ""
                i += 1
                continue
        if c == "}":
            if depth == 0:
                break
            depth -= 1
            if depth == 0:
                rows.append(cur)
                i += 1
                continue
        if depth >= 1:
            cur += c
        i += 1
    for r in rows:
        r = re.sub(r"//[^\n]*", "", r)
        r = re.sub(r"\{([^{}]*)\}", lambda mm: "[" + mm.group(1).replace(",", ";") + "]", r)
        out.append([x.strip() for x in r.split(",")])
    return out


def num(tok, ev):
    tok = tok.strip()
    if tok in ("NULL", ""):
        return 0
    if tok.startswith('"'):
        return tok.strip('"')
    expr = re.sub(r"\b([A-Za-z_]\w*)\b", lambda mm: str(ev.get(mm.group(1), 0)), tok)
    return int(eval(expr))


MD = ["width", "mImage", "GraphicType", "has_special", "sndfile", "snd_special", "has_trans", "TransFile", "Frames",
      "Rate", "mName", "mMinDLvl", "mMaxDLvl", "mLevel", "mMinHP", "mMaxHP", "mAi", "mFlags", "mInt", "mHit", "mAFNum",
      "mMinDamage", "mMaxDamage", "mHit2", "mAFNum2", "mMinDamage2", "mMaxDamage2", "mArmorClass", "mMonstClass",
      "mMagicRes", "mMagicRes2", "mTreasure", "mSelFlag", "mExp"]
UM = ["mtype", "mName", "mTrnName", "mlevel", "mmaxhp", "mAi", "mint", "mMinDamage", "mMaxDamage", "mMagicRes",
      "mUnqAttr", "mUnqVar1", "mUnqVar2", "mtalkmsg"]


def load():
    ev = enums(os.path.join(DEV, "enums.h"))
    text = preprocess(open(os.path.join(DEV, "Source", "monstdat.cpp"), encoding="latin-1").read(), DEFINES)
    md = [dict(zip(MD, [num(t, ev) if k not in ("Frames", "Rate") else t for k, t in zip(MD, r)]))
          for r in entries(text, "monsterdata[]")]
    um = [dict(zip(UM, [num(t, ev) for t in r])) for r in entries(text, "UniqMonst[]")]
    um = [u for u in um if u.get("mtype", -1) not in (-1,) and u.get("mName")]
    return md, um, ev


def b8(v):
    return v & 0xFF


def b16(v):
    return v & 0xFFFF


def life_sp(hp):
    """Diablo's life in 64ths, halved for one player, at least 1."""
    h = (hp << 6) >> 1
    return max(h, 64)


def monster_numbers(m, diablo_id):
    """InitMonster for the three difficulties: per difficulty dict of Diablo's numbers."""
    out = []
    for d in range(3):
        lo = life_sp(m["mMinHP"]) if m["_id"] != diablo_id else life_sp(3333)
        hi = life_sp(m["mMaxHP"]) if m["_id"] != diablo_id else life_sp(3333)
        r = dict(level=m["mLevel"], exp=m["mExp"], hit=m["mHit"], mind=m["mMinDamage"], maxd=m["mMaxDamage"],
                 hit2=m["mHit2"], mind2=m["mMinDamage2"], maxd2=m["mMaxDamage2"], ac=m["mArmorClass"],
                 res=m["mMagicRes"], lo=lo, hi=hi)
        if d == 1:
            r["lo"], r["hi"] = 3 * lo + (50 << 6), 3 * hi + (50 << 6)
            r["level"] += 15
            r["exp"] = b16(2 * (r["exp"] + 1000))
            r["hit"], r["hit2"] = b8(r["hit"] + 85), b8(r["hit2"] + 85)
            for k in ("mind", "maxd", "mind2", "maxd2"):
                r[k] = b8(2 * (r[k] + 2))
            r["ac"] = b8(r["ac"] + 50)
        elif d == 2:
            r["lo"], r["hi"] = 4 * lo + (100 << 6), 4 * hi + (100 << 6)
            r["level"] += 30
            r["exp"] = b16(4 * (r["exp"] + 1000))
            r["hit"], r["hit2"] = b8(r["hit"] + 120), b8(r["hit2"] + 120)
            for k in ("mind", "maxd", "mind2", "maxd2"):
                r[k] = b8(4 * r[k] + 6)
            r["ac"] = b8(r["ac"] + 80)
            r["res"] = m["mMagicRes2"]
        out.append(r)
    return out


def unique_numbers(u, base):
    """PlaceUniqueMonst after InitMonster, per difficulty."""
    out = []
    for d, b in enumerate(monster_numbers(base, -1)):
        r = dict(b)
        lvl = 2 * u["mlevel"] if u["mlevel"] else b["level"] + 5   # + 5 on InitMonster's level, its step included
        exp = b16(2 * b["exp"])
        hp = life_sp(u["mmaxhp"])
        r.update(level=lvl, exp=exp, lo=hp, hi=hp, mind=u["mMinDamage"], maxd=u["mMaxDamage"],
                 mind2=u["mMinDamage"], maxd2=u["mMaxDamage"], res=u["mMagicRes"])
        if d == 1:
            r["lo"] = r["hi"] = 3 * hp + (50 << 6)
            r["level"] += 15
            r["exp"] = b16(2 * (r["exp"] + 1000))
            for k in ("mind", "maxd", "mind2", "maxd2"):
                r[k] = b8(2 * (r[k] + 2))
        elif d == 2:
            r["lo"] = r["hi"] = 4 * hp + (100 << 6)
            r["level"] += 30
            r["exp"] = b16(4 * (r["exp"] + 1000))
            for k in ("mind", "maxd", "mind2", "maxd2"):
                r[k] = b8(4 * r[k] + 6)
        # its own to-hit (mUnqAttr & 4) or armour (& 8), mUnqVar1, set after the difficulty's step, so the same in all
        if u["mUnqAttr"] & 4:
            r["hit"] = r["hit2"] = u["mUnqVar1"]
        if u["mUnqAttr"] & 8:
            r["ac"] = u["mUnqVar1"]
        out.append(r)
    return out


SUF = ["", "(N)", "(H)"]


def resist(flags, ev, which):
    if flags & ev["IMMUNE_" + which]:
        return 100
    if flags & ev.get("RESIST_" + which, 0):
        return 75
    return 0


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--check", action="store_true")
    a = ap.parse_args()
    md, um, ev = load()
    for i, m in enumerate(md):
        m["_id"] = i
    diablo_id = ev["MT_DIABLO"]
    drain = {m["mName"]: 1 for m in md if m["_id"] == ev["MT_YZOMBIE"]}

    seen, rows = {}, {}
    for m in md:
        n = m["mName"]
        seen[n] = seen.get(n, 0) + 1
        rows[n if seen[n] == 1 else "%s (%d)" % (n, seen[n])] = monster_numbers(m, diablo_id)
    for u in um:
        n = u["mName"]
        key = n if n not in rows else "%s (2)" % n
        rows[key] = unique_numbers(u, md[u["mtype"]])

    path = os.path.join(ROOT, "mod", "excel", "monstats.txt")
    raw = open(path, encoding="latin-1", newline="").read()
    rr = list(csv.reader(io.StringIO(raw), delimiter="\t", quoting=csv.QUOTE_NONE))
    h = rr[0]
    ix = {k: i for i, k in enumerate(h)}
    hp_cols = [("minHP", "maxHP"), ("MinHP(N)", "MaxHP(N)"), ("MinHP(H)", "MaxHP(H)")]
    if "HitMaxLifeDrain" not in ix:   # the engine's own column (Iblis-Engine 0311), after the table's
        h.append("HitMaxLifeDrain")
        ix["HitMaxLifeDrain"] = len(h) - 1
    for row in rr[1:]:
        if row and row[0]:
            row.extend([""] * (len(h) - len(row)))
            want = str(drain.get(row[0].replace("darkening:", "", 1), ""))
            row[ix["HitMaxLifeDrain"]] = want
    changed, kept = 0, []
    for row in rr[1:]:
        if not row or not row[0]:
            continue
        nums = rows.get(row[0], rows.get(row[0].replace("darkening:", "", 1)))
        if nums is None:
            kept.append(row[0])
            continue
        has2 = bool(row[ix["A2MinD"]])
        for d, r in enumerate(nums):
            s = SUF[d]
            put = {"Level" + s: r["level"], hp_cols[d][0]: max(1, r["lo"] >> 6), hp_cols[d][1]: max(1, r["hi"] >> 6),
                   "AC" + s: r["ac"], "Exp" + s: r["exp"], "A1TH" + s: r["hit"], "A1MinD" + s: r["mind"],
                   "A1MaxD" + s: r["maxd"]}
            if has2:
                put.update({"A2TH" + s: r["hit2"], "A2MinD" + s: r["mind2"], "A2MaxD" + s: r["maxd2"]})
            for el, col in (("MAGIC", "ResMa"), ("FIRE", "ResFi"), ("LIGHTNING", "ResLi")):
                put[col + s] = resist(r["res"], ev, el)
            put["ResPo" + s] = 100 if r["res"] & ev["IMMUNE_ACID"] else 0
            for k, v in put.items():
                if row[ix[k]] != str(v):
                    if a.check and changed < 12:
                        print("%s %s: %s -> %s" % (row[0], k, row[ix[k]], v))
                    row[ix[k]] = str(v)
                    changed += 1
        if row[ix["noRatio"]] != "1":
            row[ix["noRatio"]] = "1"
            changed += 1
    print("%d values changed; rows left as they are (not Diablo's): %s" % (changed, ", ".join(kept) or "none"))
    have = {r[0].replace("darkening:", "", 1) for r in rr[1:] if r}
    missing = [k for k in rows if k not in have]
    if missing:
        print("Diablo's monsters with no row:", ", ".join(missing))
    if not a.check:
        buf = io.StringIO()
        w = csv.writer(buf, delimiter="\t", lineterminator="\r\n" if "\r\n" in raw else "\n", quoting=csv.QUOTE_NONE,
                       escapechar=None, quotechar="\x00")
        w.writerows(rr)
        open(path, "w", encoding="latin-1", newline="").write(buf.getvalue())


if __name__ == "__main__":
    sys.exit(main())
