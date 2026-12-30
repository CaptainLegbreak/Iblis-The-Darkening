#!/usr/bin/env python3
"""Diablo I's monster missiles as Diablo II missiles for Iblis Engine (Iblis-Engine docs/DARKENING.md, step D7;
called by monster_pack.py).

Diablo fires a monster's missile from its ranged attack (M_StartRAttack: the attack animation, the missile on its
hit frame mAFNum) or its ranged special (M_StartRSpAttack: the special animation, on mAFNum2). Diablo II does the
same from monstats: in a monster's A2 or S1 mode, the row's MissA2 or MissS1 is fired on the mode's action frame
(MONSTERMODE_CreateMonsterMissile) with the monster's damage for that mode. So each Diablo missile a monster fires
becomes

- a missiles.txt row (d1_<name>) on Diablo II's plain missile functions (straight flight, die on a hit or a wall;
  fireball's splash), with Diablo's numbers: speed (Diablo's v, in screen pixels a tick at 20 ticks a second, is
  Diablo II's Vel, in 16ths of a sub-tile a frame at 25 frames, which Diablo II slows to 75 % for every missile
  (MISSILES_CreateMissileFromParams); a square's step is 32 * sqrt(2) of v's units and two sub-tiles, so Vel = 16 * 20
  * 2 * v / (25 * 32 * sqrt(2) * 0.75), about 0.754 v), range (ticks * 25 / 20), the frame
  rate (Diablo's frame every delay + 1 ticks), its light, and its explosion as a second row drawn where it ends;
- its art: Diablo's frames (the pack's data/global/darkening/art/missiles) as one .dc6 per missile with Diablo
  II's directions, in data/global/missiles/darkening/;
- the monster's mode: MissA2 (ranged attack, the attack graphic copied as A2) or MissS1 (ranged special), and its
  damage in that mode, as Diablo gives it: the monster's own damage range (its A1 numbers in the Darkening's rows)
  as the missile's element (fire, lightning, magic; physical for arrows), twice that for lightning, and the fixed
  amounts Diablo's charged bolt (15) and Krull's fire arrow (4) carry, scaled by the row's ratio_damage.

Diablo's own missile behaviours where Diablo II's functions don't have them (a charged bolt's wandering, lightning
as a chain of segments, acid's puddle, Diablo's and Lazarus's spells) come with the native missile behaviours.
"""
import math
import os
import struct
import dc6   # noqa: E402  (tools/, as the scripts that import this one have it on the path)

HERE = os.path.dirname(os.path.abspath(__file__))

# Diablo II's file direction for each of Diablo's directions, clockwise from south (D2CMP's gaDirectionIndex64)
D2_ORDER = {16: [4, 8, 0, 9, 5, 10, 1, 11, 6, 12, 2, 13, 7, 14, 3, 15], 8: [4, 0, 5, 1, 6, 2, 7, 3], 1: [0]}

# art: (file stem in the pack, Diablo directions (files stem1..stemN), frames, Diablo's frame delay); "arrows" has a
# frame per direction (Diablo's MFILE_ARROWS draws the direction's frame, not an animation)
ART = {
    "arrows": ("arrows", 16, 1, 0), "farrow": ("farrow", 16, 4, 0), "fireba": ("fireba", 16, 14, 0), "magball": ("magball", 8, 16, 1),
    "flare": ("flare", 1, 16, 0), "scubmisb": ("scubmisb", 1, 16, 0), "scubmisc": ("scubmisc", 1, 16, 0),
    "scubmisd": ("scubmisd", 1, 16, 0), "acidbf": ("acidbf", 16, 8, 0), "ms_ora": ("ms_ora", 16, 15, 0),
    "ms_yeb": ("ms_yeb", 16, 15, 0), "ms_reb": ("ms_reb", 16, 15, 0), "ms_blb": ("ms_blb", 16, 15, 0),
    "krull": ("krull", 1, 14, 0), "miniltng": ("miniltng", 1, 8, 1), "lghning": ("lghning", 1, 8, 0),
    "thinlght": ("thinlght", 1, 8, 0),
    # explosions
    "magblos": ("magblos", 1, 10, 1), "flareexp": ("flareexp", 1, 7, 0), "acidspla": ("acidspla", 1, 8, 0),
    "bigexp": ("bigexp", 1, 15, 0), "ex_ora1": ("ex_ora1", 1, 13, 0), "ex_yel2": ("ex_yel2", 1, 10, 0),
    "ex_blu2": ("ex_blu2", 1, 10, 0), "ex_red3": ("ex_red3", 1, 7, 0), "ex_blu3": ("ex_blu3", 1, 7, 0),
    "scbsexpb": ("scbsexpb", 1, 6, 0), "scbsexpc": ("scbsexpc", 1, 6, 0), "scbsexpd": ("scbsexpd", 1, 6, 0),
    # the players' spells (tools/spell_pack.py)
    "holy": ("holy", 16, 14, 1), "holyexpl": ("holyexpl", 1, 8, 0), "firewal2": ("firewal2", 1, 13, 0),
    "inferno": ("inferno", 1, 20, 0), "bluexfr": ("bluexfr", 1, 19, 0), "firerun": ("firerun", 8, 12, 1),
    "mindmace": ("mindmace", 1, 8, 0), "rglows1": ("rglows1", 1, 10, 0),
    "sklball": ("sklball", 8, 16, 0), "sklball9": ("sklball9", 1, 8, 0),
    "guard2": ("guard2", 1, 14, 0), "newexp": ("newexp", 1, 15, 1),
}

# missiles: art, Diablo's speed v and range in ticks, element, explosion art, light radius, extra columns
MISSILES = {
    "arrow": ("arrows", 32, 256, "phys", None, 0, {"ToHit": "1"}),
    "firebolt": ("fireba", 26, 256, "fire", "magblos", 8, {}),
    "fireball": ("fireba", 16, 256, "fire", "bigexp", 8, {"pSrvHitFunc": "1", "sHitPar1": "3"}),
    "magmaball": ("magball", 16, 256, "fire", "magblos", 8, {}),
    "flare": ("flare", 16, 256, "mag", "flareexp", 8, {}),
    "flare_b": ("scubmisb", 16, 256, "mag", "scbsexpb", 8, {}),
    "flare_c": ("scubmisc", 16, 256, "mag", "scbsexpc", 8, {}),
    "flare_d": ("scubmisd", 16, 256, "mag", "scbsexpd", 8, {}),
    "lich": ("ms_ora", 16, 256, "mag", "ex_ora1", 8, {}),
    "archlich": ("ms_yeb", 16, 256, "mag", "ex_yel2", 8, {}),
    "psychorb": ("ms_blb", 16, 256, "mag", "ex_blu2", 8, {}),
    "necromorb": ("ms_reb", 16, 256, "mag", "ex_red3", 8, {}),
    "bonedemon": ("ms_blb", 16, 256, "mag", "ex_blu3", 8, {}),
    "krull": ("krull", 16, 256, "fire", None, 0, {}),
    # Diablo's lays three still flames on the three squares ahead (AddFlamec, AddFlame); here one flame goes over them, through whom it burns
    "breath": ("inferno", 9, 16, "fire", None, 8, {"CollideKill": "0", "LoopAnim": "0", "Flicker": "4", "Green": "178", "Blue": "64", "TravelSound": "sorceress_inferno"}),
    "cbolt": ("miniltng", 8, 256, "ltng", None, 5, {}),
    "lightning": ("lghning", 32, 256, "ltng", None, 0, {"CollideKill": "0"}),
    "lightning2": ("thinlght", 32, 256, "ltng", None, 0, {"CollideKill": "0"}),
}
# acid's range is the monster's: 5 * (intelligence + 4) ticks (Hellfire's AddAcid)
for _i in range(4):
    MISSILES["acid%d" % _i] = ("acidbf", 16, 5 * (_i + 4), "mag", "acidspla", 0, {})

COUNSELOR = ["firebolt", "cbolt", "lightning", "fireball"]   # monster.cpp counsmiss[], by the monster's mint
FLARE = {"Succubus": "flare", "Snow Witch": "flare_b", "Hell Spawn": "flare_d", "Soul Burner": "flare_c"}
ELEMENT = {"fire": "fire", "ltng": "ltng", "mag": "mag"}


def ranged(ai, mint, name):
    """-> (mode, missile) a Diablo monster fires (monster.cpp's MAI_*), or None."""
    a2 = {"AI_SKELBOW": "arrow", "AI_GOATBOW": "arrow", "AI_LICH": "lich", "AI_ARCHLICH": "archlich",
          "AI_PSYCHORB": "psychorb", "AI_NECROMORB": "necromorb", "AI_FIREBAT": "firebolt",
          "AI_TORCHANT": "fireball", "AI_FIREMAN": "krull"}
    s1 = {"AI_ACID": "acid%d" % min(3, max(0, mint)), "AI_ACIDUNIQ": "acid%d" % min(3, max(0, mint)),
          "AI_MEGA": "breath",   # the Balrogs' and their kind's Inferno (MAI_Mega: MIS_FLAMEC), left out until 2026-12-30
          "AI_MAGMA": "magmaball", "AI_STORM": "lightning2", "AI_BONEDEMON": "bonedemon"}
    if ai in a2:
        return "A2", a2[ai]
    if ai == "AI_SUCC":
        return "A2", FLARE.get(name, "flare")
    if ai == "AI_COUNSLR":
        return "A2", COUNSELOR[min(3, max(0, mint))]
    if ai in s1:
        return "S1", s1[ai]
    return None


def vel(v):
    # a Diablo square is two sub-tiles; Diablo II flies every missile at 75 % of its Vel (measured 2026-12-10:
    # a Flame Wave flame at Vel 9 went 43 sub-tiles in 100 frames, 9 x 0.75 / 16 a frame)
    return max(1, round(16 * 20 * 2 * v / (25 * 32 * math.sqrt(2) * 0.75)))


def frames_of(ps, art_dir, key, table):
    """-> (directions, [per Diablo II file direction: [frame blocks]]) of an ART entry, remapped and lowered."""
    stem, dirs, nf, _ = ART[key]
    if stem == "arrows":
        nd, n, blocks = ps.read_dc6(os.path.join(art_dir, "arrows.dc6"))
        per_dir = [[bytearray(blocks[d])] for d in range(16)]
    elif dirs == 1:
        nd, n, blocks = ps.read_dc6(os.path.join(art_dir, stem + ".dc6"))
        per_dir = [[bytearray(b) for b in blocks[:min(n, nf)]]]
    else:
        per_dir = []
        for d in range(dirs):
            nd, n, blocks = ps.read_dc6(os.path.join(art_dir, "%s%d.dc6" % (stem, d + 1)))
            per_dir.append([bytearray(b) for b in blocks[:min(n, nf)]])
    n = min(len(f) for f in per_dir)
    per_dir = [f[:n] for f in per_dir]
    for f in per_dir:
        for blk in f:
            oy = struct.unpack_from("<i", blk, 16)[0]
            struct.pack_into("<i", blk, 16, oy + 16)   # Diablo draws from the square's foot, as for the monsters
            if table:
                ps.remap_block(blk, table)
    order = D2_ORDER[len(per_dir)]
    files = [None] * len(per_dir)
    for d, f in enumerate(per_dir):
        files[order[d]] = f
    return len(per_dir), files


MAX_FRAME = 256   # Diablo II's sprite cache stops the game on a frame wider or taller (D2CMP SpriteCache.cpp, 0x58C)


def fit_frames(path, report):
    """Diablo's widest explosions (ex_red3, ex_blu3: 289 and 281 wide) don't fit Diablo II's frames: each wider one
    loses its transparent edge columns, then, if still too wide, the same from both sides; its x offset moves with
    its left edge, so the picture stays where it was. -> the number of frames changed."""
    dirs = dc6.read(open(path, "rb").read())
    changed = 0
    out_dirs = []
    for frames in dirs:
        out = []
        for w, h, rows, ox, oy in frames:
            if w > MAX_FRAME:
                used = [x for x in range(w) if any(r[x] is not None for r in rows)]
                left, right = (used[0], used[-1] + 1) if used else (0, 1)
                if right - left > MAX_FRAME:
                    cut = right - left - MAX_FRAME
                    left += cut // 2
                    right -= cut - cut // 2
                rows = [r[left:right] for r in rows]
                w, ox = right - left, ox + left
                changed += 1
            out.append((w, h, rows, ox, oy))
        out_dirs.append(out)
    if changed:
        with open(path, "wb") as fh:
            fh.write(dc6.write(out_dirs))
        report.append("missiles: %s: %d frame(s) wider than %d fitted" % (os.path.basename(path), changed, MAX_FRAME))
    return changed


def main(ps, art, out, d2_missiles, table, report):
    """ps: player_sprites; art: the pack's converted art; d2_missiles: the player's missiles.txt text. Writes the
    art; -> (missiles.txt header, rows)."""
    lines = d2_missiles.split("\r\n")
    head = lines[0].split("\t")
    rows = {l.split("\t")[0]: l.split("\t") for l in lines[1:] if l}
    fly_t = dict(zip(head, rows["firebolt"]))
    exp_t = dict(zip(head, rows["fireexplode"]))
    art_dir = os.path.join(art, "missiles")
    made = {}
    for key in ART:
        stem, dirs = ART[key][0], ART[key][1]
        if not os.path.exists(os.path.join(art_dir, (stem if dirs == 1 or stem == "arrows" else stem + "1") + ".dc6")):
            report.append("missiles: no converted art for %s" % key)
            continue
        nd, files = frames_of(ps, art_dir, key, table)
        path = os.path.join(out, "data", "global", "missiles", "darkening", key + ".dc6")
        os.makedirs(os.path.dirname(path), exist_ok=True)
        ps.write_dc6(path, nd, files)
        fit_frames(path, report)
        made[key] = (nd, len(files[0]))
    out_rows = []

    def row(template, values):
        r = dict(template)
        for c in ("Id", "Skill", "TravelSound", "HitSound", "ProgSound", "ProgOverlay", "ExplosionMissile",
                  "SubMissile1", "CltSubMissile1", "HitSubMissile1", "CltHitSubMissile1", "CltHitSubMissile2",
                  "pCltHitFunc", "pSrvHitFunc", "sHitPar1", "cHitPar1", "cHitPar2", "EType", "HitClass", "Pierce",
                  "ToHit", "RandStart", "Explosion"):
            r[c] = ""
        r.update(values)
        out_rows.append([r.get(c, "") for c in head])

    def rate(delay):
        return str(round(1024 * 20 / (25 * (delay + 1))))

    for key, (art_key, v, rng, elem, exp, light, extra) in MISSILES.items():
        if art_key not in made:
            continue
        nd, nf = made[art_key]
        name = "d1_" + key
        if exp and exp in made:
            _, enf = made[exp]
            row(exp_t, {"Missile": name + "_exp", "CelFile": "darkening\\" + exp, "AnimLen": str(enf),
                        "animrate": rate(ART[exp][3]), "Range": str(enf * (ART[exp][3] + 1) * 25 // 20 + 1),
                        "Light": "0", "Trans": "0", "NumDirections": "1", "Red": "255", "Green": "255",
                        "Blue": "255"})
        vals = {"Missile": name, "pCltDoFunc": "1", "pSrvDoFunc": "1", "Vel": str(vel(v)), "MaxVel": str(vel(v)),
                "Range": str(rng * 25 // 20), "Light": str(light), "Flicker": "0", "Red": "255", "Green": "255",
                "Blue": "255", "LoopAnim": "1", "CelFile": "darkening\\" + art_key, "animrate": rate(ART[art_key][3]),
                "AnimLen": str(nf), "AnimSpeed": "16", "CollideType": "3", "CollideKill": "1", "LastCollide": "1",
                "ClientCol": "1", "Size": "1", "Trans": "0", "ResultFlags": "4", "HitShift": "8",
                "SrcDamage": "128", "NumDirections": str(nd), "ExplosionMissile": name + "_exp" if exp in made else ""}
        if art_key == "arrows":
            vals["LoopAnim"] = "0"
            vals["AnimLen"] = "1"
        vals.update(extra)
        row(fly_t, vals)
    # Hellfire's MIS_HIVEEXP, the Rune Bomb's four explosions at the Hive (native/src/darkening_quests.cpp FarmerDrop,
    # Iblis-Engine's QuestMissile): BigExp's art as the fireball's explosion, but allowed in town (Town), where Diablo II
    # otherwise keeps no missile. SrcTown and CltSrcTown stay 0: they are the frame a missile jumps to when its source
    # is in town (D2Client MISSILE_CltDoCommon: a spell fizzling there), so 1 ended each explosion on its next frame
    # (seen 2026-12-13: made and sent, gone from the client within 40 ms, never drawn). Its light is Hellfire's, radius 8
    # (missiles_rune_explosion: AddLight(sx, sy, 8), taken away as it ends), in the units the flying rows above use
    if "bigexp" in made:
        _, enf = made["bigexp"]
        row(exp_t, {"Missile": "d1_hive_exp", "CelFile": "darkening\\bigexp", "AnimLen": str(enf),
                    "animrate": rate(ART["bigexp"][3]), "Range": str(enf * (ART["bigexp"][3] + 1) * 25 // 20 + 1),
                    "Light": "8", "Trans": "0", "NumDirections": "1", "Red": "255", "Green": "255", "Blue": "255",
                    "Town": "1", "SrcTown": "0", "CltSrcTown": "0"})
    # Diablo's light at his body as he dies (monster.cpp M_DiabloDeath: AddLight(mx, my, 8), kept through the ending):
    # no art (Diablo II's null CelFile, as its whitelightmissile), Hellfire's radius 8, lasting the 140 ticks before
    # the ending and a little more (native/src/darkening_quests.cpp, the Dark Lord's kill, QuestMissile)
    row(exp_t, {"Missile": "d1_diablo_light", "CelFile": "null", "AnimLen": "1", "animrate": "1024",
                "Range": str(160 * 25 // 20), "Light": "8", "Trans": "0", "NumDirections": "1", "Red": "255",
                "Green": "255", "Blue": "255", "SrcTown": "0", "CltSrcTown": "0"})
    print("missiles: %d rows, %d art files" % (len(out_rows), len(made)))
    return head, out_rows


def monster_columns(spec, dk, ratio_damage):
    """The monstats columns for a monster firing spec (mode, missile): its MissA2/MissS1, its damage in that mode
    (dk: the Darkening's row as a dict, its A1 numbers), and the element. -> {column: value}."""
    mode, key = spec
    art, v, rng, elem, exp, light, extra = MISSILES[key]
    cols = {"Miss" + mode: "d1_" + key}
    pre = mode   # A2 or S1: A2MinD, S1MinD, ...
    r = ratio_damage if ratio_damage > 0 else 1.0
    for suf in ("", "(N)", "(H)"):
        lo = dk.get("A1MinD" + suf) or dk.get("A1MinD") or "0"
        hi = dk.get("A1MaxD" + suf) or dk.get("A1MaxD") or "0"
        th = dk.get("A1TH" + suf) or dk.get("A1TH") or ""
        lo, hi = int(float(lo)), int(float(hi))
        if key == "cbolt":
            lo = hi = max(1, round(15 * r))
        elif key == "krull":
            lo = hi = max(1, round(4 * r))
        elif key.startswith("lightning"):
            lo, hi = 2 * lo, 2 * hi
        cols[pre + "TH" + suf] = th
        if elem == "phys":
            cols[pre + "MinD" + suf], cols[pre + "MaxD" + suf] = str(lo), str(hi)
        else:
            cols[pre + "MinD" + suf], cols[pre + "MaxD" + suf] = "0", "0"
            cols["El%d" + "Pct" + suf] = "100"
            cols["El%d" + "MinD" + suf], cols["El%d" + "MaxD" + suf] = str(lo), str(hi)
    if elem != "phys":
        cols["El%dMode"] = mode
        cols["El%dType"] = ELEMENT[elem]
    return cols
