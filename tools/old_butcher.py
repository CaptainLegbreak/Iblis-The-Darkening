"""The Butcher of his old chamber (The Darkening 2's; owner, 2026-12-29: "I think this hidden butcher cut location should be a
stronger butcher fight"). Diablo's own Butcher, his pictures made a fifth bigger and his apron and blade bloodier, under a token
and a monstats row of his own, "The Butcher (3)": native/src/darkening_native.cpp sets him in the chamber and thinks for him (he
runs at a player who keeps away, and rages below half his life). A2 is his raging blow: his one swing, redder and half as fast
again. Called by tools/engine_pack.py; the numbers are ours."""
import json
import os
import struct

import numpy as np

import dc6

ID, OF = "The Butcher (3)", "The Butcher (2)"
SIZE = 1.2
LIFE, HARDER, LEVEL = 1.75, 1.25, 3        # his life and blows against the Butcher's of dungeon level 2, and the levels he has more
QUICK = 1.5                                # how much faster the raging blow is


def nearest(pal):
    """the palette index nearest each colour of five bits a channel"""
    rgb = np.array([pal[3 * v:3 * v + 3][::-1] for v in range(256)] if isinstance(pal[0], (list, tuple)) else
                   [[pal[3 * v + 2], pal[3 * v + 1], pal[3 * v]] for v in range(256)], dtype=np.int32)
    g = np.stack(np.meshgrid(*[np.arange(32) * 8 + 4] * 3, indexing="ij"), -1).reshape(-1, 3)
    table = np.empty(len(g), dtype=np.uint8)
    for k in range(0, len(g), 2048):
        d = ((g[k:k + 2048, None, :] - rgb[None, 1:255, :]) ** 2).sum(-1)
        table[k:k + 2048] = d.argmin(-1) + 1
    return rgb, table.reshape(32, 32, 32)


def bigger(frame, rgb, table, blood, SIZE=SIZE, tint=None):
    """a frame (width, height, rows, x, y) SIZE times bigger, smoothed; blood: how far its warm colours go to blood red"""
    w, h, rows, ox, oy = frame[:5]
    px = np.array([[v or 0 for v in line] for line in rows], dtype=np.int32).reshape(h, w)
    there = (px > 0).astype(np.float64)
    col = rgb[px] * there[..., None]
    W, H = max(1, round(w * SIZE)), max(1, round(h * SIZE))
    x, y = np.clip((np.arange(W) + .5) / SIZE - .5, 0, w - 1), np.clip((np.arange(H) + .5) / SIZE - .5, 0, h - 1)
    x0, y0 = np.floor(x).astype(int), np.floor(y).astype(int)
    x1, y1 = np.minimum(x0 + 1, w - 1), np.minimum(y0 + 1, h - 1)
    fx, fy = (x - x0)[None, :], (y - y0)[:, None]
    def mix(a):
        e = (slice(None), slice(None)) + (None,) * (a.ndim - 2)
        return (a[y0][:, x0] * ((1 - fy) * (1 - fx))[e] + a[y0][:, x1] * ((1 - fy) * fx)[e]
                + a[y1][:, x0] * (fy * (1 - fx))[e] + a[y1][:, x1] * (fy * fx)[e])
    cover = mix(there)
    c = mix(col.astype(np.float64)) / np.maximum(cover, 1e-6)[..., None]
    light = c.max(-1)
    warm = np.clip((c[..., 0] - c[..., 2]) / np.maximum(light, 1), 0, 1) * blood
    red = np.stack([light * 1.05, light * .16, light * .12], -1)
    c = np.clip(c + (red - c) * warm[..., None], 0, 255)
    if tint is not None:
        c = np.clip(tint(c), 0, 255)
    c = c.astype(int) >> 3
    out = np.where(cover >= .5, table[c[..., 0], c[..., 1], c[..., 2]], 0)
    return W, H, [[int(v) or None for v in line] for line in out], round(ox * SIZE), round(oy * SIZE)


def main(out, pal_path, tk, msh, msr, m2h, m2r, arecs):
    was = next(r for r in msr if r[0] == OF)
    of, home = was[msh.index("Code")], os.path.join(out, "data", "global", "monsters")
    rgb, table = nearest(open(pal_path, "rb").read())
    for rec in [r for r in arecs if r[0][:2] == of and r[0].endswith("HTH")]:
        mode = rec[0][2:4]
        dirs = dc6.read(open(os.path.join(home, of, "TR", "%sTRLIT%sHTH.dc6" % (of, mode)), "rb").read())
        cof = bytearray(open(os.path.join(home, of, "COF", "%s%sHTH.cof" % (of, mode)), "rb").read())
        struct.pack_into("<4i", cof, 8, *(round(v * SIZE) for v in struct.unpack_from("<4i", cof, 8)))
        for m, blood, pace in [(mode, 1.0 if mode == "RN" else .45, rec[2])] + ([("A2", 1.0, round(rec[2] * QUICK))] if mode == "A1" else []):
            for path, data in (("TR", "%sTRLIT%sHTH.dc6" % (tk, m)), dc6.write([[bigger(f, rgb, table, blood) for f in d] for d in dirs])), (("COF", "%s%sHTH.cof" % (tk, m)), bytes(cof)):
                path = os.path.join(home, tk, *path)
                os.makedirs(os.path.dirname(path), exist_ok=True)
                with open(path, "wb") as fh:
                    fh.write(data)
            arecs.append(["%s%sHTH" % (tk, m), rec[1], pace] + rec[3:])
    row = dict(zip(msh, was + [""] * (len(msh) - len(was))))
    row.update({"Id": ID, "BaseId": ID, "NextInClass": "", "MonStatsEx": "darkening_oldbutcher", "Code": tk, "Velocity": "4", "Run": "8"})
    for d in ("", "(N)", "(H)"):
        for k in ("minHP", "maxHP") if not d else ("MinHP", "MaxHP"):
            row[k + d] = str(round(int(row[k + d]) * LIFE))
        for k in ("A1MinD", "A1MaxD"):
            row[k + d] = str(round(int(row[k + d]) * HARDER))
        for k in ("MinD", "MaxD", "TH"):
            row["A2" + k + d] = row["A1" + k + d]
        row["Level" + d] = str(int(row["Level" + d]) + LEVEL)
        row["Exp" + d] = str(int(row["Exp" + d]) * 2)
        row["aidel" + d] = "5"
    msr.append([row.get(c, "") for c in msh])
    body = dict(zip(m2h, next(r for r in m2r if r[0] == was[msh.index("MonStatsEx")])))
    body.update({"Id": "darkening_oldbutcher", "mA2": "1", "dA2": body.get("dA1", "8")})
    m2r.append([body.get(c, "") for c in m2h])


# Horazon's two demons in his Sanctum (The Darkening 2's; native/src/darkening_quests.cpp HorazonEvent): Diablo's own uniques, whom the finished
# game set on dungeon levels 12 and up, at the levels of a quest of dungeon level 8, with more life than theirs as they stand alone
DEMONS = {"Blacktongue": (("19", "47", "80"), 2.5), "Grimspike": (("21", "49", "81"), 1.25)}


def demons(msh, msr):
    for name, (levels, life) in DEMONS.items():
        row = dict(zip(msh, next(r for r in msr if r[0] == name)))
        row.update({"Id": name + " (2)", "BaseId": name + " (2)", "NextInClass": ""})
        for d, level in zip(("", "(N)", "(H)"), levels):
            row["Level" + d] = level
            for k in ("minHP", "maxHP") if not d else ("MinHP", "MaxHP"):
                row[k + d] = str(round(int(row[k + d]) * life))
        msr.append([row.get(c, "") for c in msh])


# Andariel of Lights in the Wood (The Darkening 2's): the row the cut quests have had for her, Diablo's Succubus (Adria's witch06), a third bigger
# and crimson, with more life: she stands with four succubi of her own
ANDARIEL, ANDARIEL_SIZE, ANDARIEL_LIFE = "darkening:Andariel", 1.35, 2.5


def crimson(c):
    """her skin paler, her wings and shadows dark red"""
    light = c.max(-1, keepdims=True)
    red = np.concatenate([light * 1.1, light * .22, light * .2], -1)
    pale = np.clip((light - 130) / 90, 0, 1) * .75
    return c * pale + red * (1 - pale)


def andariel(out, pal_path, tk, msh, msr, m2h, m2r, arecs):
    grown(out, pal_path, tk, msh, msr, arecs, ANDARIEL, ANDARIEL_SIZE, crimson, ANDARIEL_LIFE)


# Shadowfang's Fleshdoom: Hellfire's unused Flesh Thing, whose body his row has, a fifth bigger and raw red; "cruel and quick" (Adria's witch17; Extra Fast,
# owner, 2026-12-02): he runs, and strikes a third quicker. Of dungeon level 13, with twice the life his row had
FLESHDOOM = "Fleshdoom"


def raw(c):
    return np.stack([c[..., 0] * .92 + 4, c[..., 1] * .38, c[..., 2] * .34], -1)


def fleshdoom(out, pal_path, tk, msh, msr, arecs):
    grown(out, pal_path, tk, msh, msr, arecs, FLESHDOOM, 1.2, raw, 2, {"WL": 1.5, "RN": 1.5, "A1": 1.34},
          {"AI": "d1skelsd", "Velocity": "5", "Run": "9", "Level": "29", "aidel": "5"})


# Izual of The Fallen Angel: Diablo's Balrog (owner, 2026-12-01), whose body his row has, a quarter bigger and the ashen blue of a burnt angel, with a Balrog's
# mind and fire, and two and a half times the life his row had
IZUAL = "darkening:Izual"


def ashen(c):
    light = c.max(-1, keepdims=True)
    return light * np.array([.52, .66, .92]) * .85 + c * .15


def izual(out, pal_path, tk, msh, msr, arecs):
    balrog = dict(zip(msh, next(r for r in msr if r[0] == "Balrog")))
    of_mind = {c: v for c, v in balrog.items() if c in ("AI", "Velocity", "Run") or c.startswith(("Miss", "Sk", "S1", "S2", "aip", "El1"))}
    his = dict(zip(msh, next(r for r in msr if r[0] == IZUAL)))
    for d in ("", "(N)", "(H)"):   # his fire burns as his blow strikes
        of_mind.update({"El1MinD" + d: his["A1MinD" + d], "El1MaxD" + d: his["A1MaxD" + d]})
    grown(out, pal_path, tk, msh, msr, arecs, IZUAL, 1.25, ashen, 2.5, {}, of_mind)


def grown(out, pal_path, tk, msh, msr, arecs, who, size, tint, life, quick={}, cols={}):
    """a boss with another's body: bigger, in another colour, under a token of his own (tk), with life times his row's"""
    i = next(k for k, r in enumerate(msr) if r[0] == who)
    row = dict(zip(msh, msr[i] + [""] * (len(msh) - len(msr[i]))))
    of, home = row["Code"], os.path.join(out, "data", "global", "monsters")
    rgb, table = nearest(open(pal_path, "rb").read())
    for rec in [r for r in arecs if r[0][:2] == of and r[0].endswith("HTH")]:
        mode = rec[0][2:4]
        dirs = dc6.read(open(os.path.join(home, of, "TR", "%sTRLIT%sHTH.dc6" % (of, mode)), "rb").read())
        cof = bytearray(open(os.path.join(home, of, "COF", "%s%sHTH.cof" % (of, mode)), "rb").read())
        struct.pack_into("<4i", cof, 8, *(round(v * size) for v in struct.unpack_from("<4i", cof, 8)))
        drawn = [[bigger(f, rgb, table, 0, size, tint) for f in d] for d in dirs]
        for path, data in (("TR", "%sTRLIT%sHTH.dc6" % (tk, mode)), dc6.write(drawn)), (("COF", "%s%sHTH.cof" % (tk, mode)), bytes(cof)):
            path = os.path.join(home, tk, *path)
            os.makedirs(os.path.dirname(path), exist_ok=True)
            with open(path, "wb") as fh:
                fh.write(data)
        arecs.append(["%s%sHTH" % (tk, mode), rec[1], round(rec[2] * quick.get(mode, 1))] + rec[3:])
    row["Code"] = tk
    row.update(cols)
    for d in ("", "(N)", "(H)"):
        for k in ("minHP", "maxHP") if not d else ("MinHP", "MaxHP"):
            row[k + d] = str(round(int(row[k + d]) * life))
    msr[i] = [row.get(c, "") for c in msh]


def hoard(out, h, rows, izual=False):
    """data/darkening/butcher_uniques.txt: what he may drop the first time in each difficulty (native/src/darkening_quests.cpp): the uniques a
    monster can drop, each with its base and its level; not those a quest gives"""
    here = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "rules", "darkening", "cut_quests.json")
    left = {w["unique"] for q in json.load(open(here, encoding="utf-8"))["quests"] for w in q.get("reward", []) if "unique" in w}
    # Diablo's quests' (Devilution quests.cpp and items.cpp SpawnUnique: the Butcher's, Leoric's, the Halls of the Blind's, ...)
    left |= {"The Butcher's Cleaver", "Butcher's Cleaver", "The Undead Crown", "Empyrean Band", "Optic Amulet", "Ring of Truth", "Harlequin Crest",
             "Heirloom Harlequin Crest", "Veil of Steel", "Arkaine's Valor", "Griswold's Edge", "Auric Amulet"}
    if izual:   # The Fallen Angel gives Diablo II's Azurewrath, whose row's name differs from the quest's
        left.add("Heirloom Azurewrath")
    lines = ["unique\tcode\tlevel"]
    for r in rows:
        x = dict(zip(h, r))
        if x.get("enabled") == "1" and int(x.get("rarity") or 0) > 0 and x["index"] not in left:
            lines.append("%s\t%s\t%s" % (x["index"], x["code"], x.get("lvl") or "1"))
    with open(os.path.join(out, "data", "darkening", "butcher_uniques.txt"), "w", encoding="latin-1", newline="") as f:
        f.write("\r\n".join(lines) + "\r\n")
