#!/usr/bin/env python3
"""Diablo I's monsters as Diablo II monsters for Iblis Engine (Iblis-Engine docs/DARKENING.md, step D7; called by
engine_pack.py).

Each of Diablo I's monster graphics (monsterdata's GraphicType) becomes one Diablo II monster token drawn whole
(Iblis-Engine docs/MODDING.md, "Whole-sprite units"): a one-layer COF per mode and the converted Diablo I frames as
the torso's .dc6, in

    data/global/monsters/<TK>/COF/<TK><mode>HTH.cof
    data/global/monsters/<TK>/TR/<TK>TRLIT<mode>HTH.dc6

with the modes Diablo I has: NU stand, WL walk, RN the walk half again as fast, A1 attack, GH hit, DT death, DD the
corpse (death's last frame), S1 the special (where the graphic has one). Frames, delays and the attack's hit frame are
Diablo's own (native/devilution/Source/monstdat.cpp, monsterdata: Frames, Rate, mAFNum, mAFNum2); Diablo advances a
monster's frame every Rate + 1 ticks at 20 a second, written as Diablo II's 256ths of a frame per tick at 25.

Then the tables, from the player's own Diablo II rows as the template (Patch_D2.mpq's monstats.txt row zombie1 and
monstats2.txt row zombie1), with the Darkening's numbers over them:

- monstats2.txt: a row per token (darkening_<folder>), torso only, the modes above, 8 directions, its size;
- monstats.txt: the Darkening's rows (mod/excel/monstats.txt) made whole: Code, MonStatsEx, AI (d1<ai>, a monai.txt
  row each, the Darkening's native AI by that name), the template's other fields where the Darkening has none;
- monai.txt: a row per Diablo I AI;
- for monsters that fire a missile (tools/missile_pack.py): the attack graphic again as A2, MissA2 or MissS1, the
  mode's damage and element, and missiles.txt rows with the missiles' art.

Not yet: Diablo I's colour variants (TRN; each variant shows the base colours).
"""
import csv
import io
import os
import re
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import player_sprites as ps  # noqa: E402
import missile_pack  # noqa: E402

HERE = os.path.dirname(os.path.abspath(__file__))
MOD = os.path.join(HERE, "..", "mod")   # engine_pack.py sets its copy with Diablo II's numbers here (--classes diablo2)
MONSTDAT = os.path.join(HERE, "..", "native", "devilution", "Source", "monstdat.cpp")
# Diablo I's animations (Frames/Rate index, file letter) by Diablo II mode, and the hit frame's monsterdata field
MODES = [("NU", 0, "n", None), ("WL", 1, "w", None), ("RN", 1, "w", None), ("A1", 2, "a", "mAFNum"),
         ("GH", 3, "h", None), ("DT", 4, "d", None), ("DD", 4, "d", None), ("S1", 5, "s", "mAFNum2")]
# Old Tristram's people drawn as monsters: Devilution's towner id, its art folder and file (the pack's
# data/global/darkening/art/towners), its animation delay (towners.cpp NewTownerAnim) and its name's string key
# the sound a monster makes when a player first sees it (Devilution monster.cpp ProcessMonsters:
# PlaySFX(USFX_CLEAVER) for MT_CLEAVER while the monster is unaware and in sight), as the monsounds.txt row's Init,
# which Diablo II plays when the monster comes into a client's view: by Diablo's monster name, the sounds.txt row
# (Hellfire's PlaySFX(USFX_DEFILER8) for MT_DEFILER the same way, and for MT_NAKRUL USFX_NAKRUL5 while his door is shut:
# here always, as a row's Init can't follow the door)
INIT_SOUNDS = {"The Butcher": "darkening:butcher", "The Defiler": "darkening:defiler8", "Na-Krul": "darkening:nakrul5"}
# Diablo's uniques that talk before they fight (UniqMonst's mtalkmsg, M_Talker), single player: each gets a second row,
# "<Id> (talking)", the same monster as an NPC that a click talks to (npc, interact; its monstats2 row not attackable,
# as Old Tristram's people), which darkening.monsters places while the monster is MGOAL_INQUIRING and darkening.quests
# swaps for the first row when the talk is over (native/src/darkening_quests.cpp)
TALKERS = ["Gharbad the Weak", "Zhar the Mad", "Snotspill", "Lachdanan", "Warlord of Blood"]


def sound_rows(set_head, set_rows, sounds, report):
    """Diablo's monster sounds as monsounds.txt rows. set_head/set_rows: Diablo's sound sets (mod/excel/monsounds.txt:
    attack, hit, death and special, two takes each by the sounds rows' Group Size); sounds: main's (monstats Id, set,
    A1 hit frame, A2 hit frame, Init). -> (header, rows, {monstats Id: monsounds Id}).

    Diablo plays a monster's attack sound on its hit frame (Devilution monster.cpp M_DoAttack, M_DoRAttack:
    PlayEffect(i, 0) when _mAnimFrame == mAFNum), every time (PlayEffect has no chance), its hit sound as it is hit
    (M_StartHit), its death sound as it dies (M_StartKill) and its special one in its special animation. Diablo II's
    attack sound (Attack1) plays at the mode's start after a delay in game frames, and only on Att1Prb's chance; its
    weapon sound (Weapon1) plays every time, after Wea1Del animation frames (D2Client UNITSND_PlayAttackSound scales it
    by the unit's animation speed). So the attack sound is the weapon sound, Wea1Del the frames before the hit frame:
    on the hit frame at any speed. Monsters of one set whose hit frames differ get a row each (set, set_2, ...)."""
    sets = {r[0]: dict(zip(set_head, r + [""] * (len(set_head) - len(r)))) for r in set_rows}
    combos = {}   # set -> [(a1, a2)] in first-seen order
    for mid, s, a1, a2, init in sounds:
        if s in sets:
            c = combos.setdefault(s, [])
            if (a1, a2) not in c:
                c.append((a1, a2))
        elif s:
            report.append("monsounds: %s names the set %s, which Diablo's table hasn't" % (mid, s))
    rows, names, made = [], {}, set()

    def row(rid, s, a1, a2, init):
        r = dict.fromkeys(set_head, "")
        src = sets[s]
        for c in ("HitSound", "DeathSound", "Skill1", "Skill2", "Skill3", "Skill4"):
            r[c] = src.get(c, "")
        r.update({"Id": rid, "Weapon1": src["Attack1"], "Wea1Del": str(max(0, (a1 or 1) - 1)), "Wea1Vol": "255",
                  "Weapon2": src["Attack1"], "Wea2Del": str(max(0, (a2 or a1 or 1) - 1)), "Wea2Vol": "255",
                  "HitDelay": "0", "DeaDelay": "0", "Init": init or ""})
        rows.append([r[c] for c in set_head])

    for mid, s, a1, a2, init in sounds:
        if s not in sets:
            if init:   # no set of its own kind: only the sound when first seen
                r = dict.fromkeys(set_head, "")
                r.update({"Id": "darkening_" + re.sub(r"[^a-z0-9]+", "_", mid.lower()).strip("_"), "Init": init})
                rows.append([r[c] for c in set_head])
                names[mid] = r["Id"]
            continue
        n = combos[s].index((a1, a2))
        rid = s if n == 0 else "%s_%d" % (s, n + 1)
        if init:   # its own row: its set's sounds and the one when first seen ("fresh meat")
            rid = "darkening_" + re.sub(r"[^a-z0-9]+", "_", mid.lower()).strip("_")
            row(rid, s, a1, a2, init)
        elif rid not in made:
            made.add(rid)
            row(rid, s, a1, a2, None)
        names[mid] = rid
    return set_head, rows, names


# (towner id, folder, file, delay, name's string key, frames kept (0 all), AnimOrder row (-1 none), direction for an
# eight-direction file (-1 one direction))
TOWNERS = [("TOWN_DEADGUY", "butch", "deadguy", 6, "Wounded Townsman", 0, -1, -1),
           # TownDead, once the Butcher's quest has begun: lying still on his first frame (_tAnimDelay 1000,
           # _tAnimFrame 1), named "Slain Townsman" (darkening.quests swaps him in, Iblis-Engine 0140)
           ("TOWN_DEADGUY_SLAIN", "butch", "deadguy", 6, "darkening:ui:towners.TownDead.0", 1, -1, -1),
           # InitSmith ... InitBoy, InitCows, Hellfire's InitFarmer: file, NewTownerAnim's delay, InitTownerInfo's
           # AnimOrder row; the cows face TownCowDir's way each (DIR_SW, DIR_NW, DIR_N)
           ("TOWN_SMITH", "smith", "smithn", 3, "Griswold the Blacksmith", 0, 0, -1),
           ("TOWN_HEALER", "healer", "healer", 6, "Pepin the Healer", 0, 1, -1),
           ("TOWN_TAVERN", "twnf", "twnfn", 3, "Ogden the Tavern owner", 0, 3, -1),
           ("TOWN_STORY", "strytell", "strytell", 3, "Cain the Elder", 0, 2, -1),
           ("TOWN_DRUNK", "drunk", "twndrunk", 3, "Farnham the Drunk", 0, 4, -1),
           ("TOWN_WITCH", "townwmn1", "witch", 6, "Adria the Witch", 0, 5, -1),
           ("TOWN_BMAID", "townwmn1", "wmnn", 6, "Gillian the Barmaid", 0, -1, -1),
           ("TOWN_PEGBOY", "townboy", "pegkid1", 6, "Wirt the Peg-legged boy", 0, -1, -1),
           ("TOWN_COW_SW", "animals", "cow", 3, "darkening:ui:towners.InitCows.0", 0, -1, 1),
           ("TOWN_COW_NW", "animals", "cow", 3, "darkening:ui:towners.InitCows.0", 0, -1, 3),
           ("TOWN_COW_N", "animals", "cow", 3, "darkening:ui:towners.InitCows.0", 0, -1, 4),
           ("TOWN_FARMER", "farmer", "farmrn2", 3, "Lester the farmer", 0, -1, -1)]
# The Darkening 2's, with Shadowfang's quest (tools/engine_pack.py sets PRIEST to a colour table for the second): Tremain, Diablo I's own cut sprite of the
# priest, and what the sword leaves of him: the slain townsman, burnt
PRIESTS = [("TOWN_PRIEST", "priest", "priest8", 6, "darkening:ui:cut.tremain", 0, -1, -1),
           ("TOWN_PRIEST_BURNT", "butch", "deadguy", 6, "darkening:ui:cut.tremain", 1, -1, -1)]
PRIEST = None
# The Wandering Trader (tools/engine_pack.py sets TRADER): Hellfire's own pictures of him, never used, standing and walking, the only one of the people who does
TRADERS = [("TOWN_TRADER", "trader", "tradern", 3, "The Wandering Trader", 0, -1, -1)]
TRADER = False
TRADER_AI = "dktrader"   # native/src/trader.h TraderMind
# Diablo's AnimOrder (towners.cpp TownCtrlMsg steps a towner through its row's frames, from 1, up to its -1), as the
# exe has it (tools/exearrays.py; Griswold's row keeps the exe's 15, 5, 1, which devilution notes as a bug)
TOWNER_ANIM = os.path.join(HERE, "..", "mod", "darkening", "towner_anim.txt")


def anim_orders():
    """-> per AnimOrder row, the frames (from 1) it steps through."""
    rows = {}
    for line in open(TOWNER_ANIM, encoding="latin-1").read().splitlines()[1:]:
        if line.strip():
            r, frames = line.split("\t")
            rows[int(r)] = [int(f) for f in frames.split(",")]
    return rows
TOWNER_MODES = ("NU", "WL", "RN", "SC", "S1", "GH")
TOKEN_FIRST = "QXJZVKWYU"   # two-character tokens (Q0.., X0.., J0.., then Z, V, K, W, Y, U), skipping any Diablo II monster or object uses
FIELDS = ["width", "mImage", "GraphicType", "has_special", "sndfile", "snd_special", "has_trans", "TransFile",
          "Frames", "Rate", "mName", "mMinDLvl", "mMaxDLvl", "mLevel", "mMinHP", "mMaxHP", "mAi", "mFlags", "mInt",
          "mHit", "mAFNum", "mMinDamage", "mMaxDamage", "mHit2", "mAFNum2"]


def preprocess(text, defined=("HELLFIRE",)):
    """text with the #ifdef/#ifndef/#else/#endif branches taken as with these names defined (others undefined)."""
    out, stack = [], []
    for line in text.split("\n"):
        t = line.strip()
        if t.startswith("#ifdef") or t.startswith("#ifndef"):
            name = t.split()[1]
            on = (name in defined) == t.startswith("#ifdef")
            stack.append(on and all(stack))
            continue
        if t.startswith("#if"):
            stack.append(all(stack))
            continue
        if t.startswith("#else"):
            outer = all(stack[:-1])
            stack[-1] = outer and not stack[-1]
            continue
        if t.startswith("#endif"):
            stack.pop()
            continue
        if all(stack):
            out.append(line)
    return "\n".join(out)


def monsterdata(text=None):
    """-> [dict] Diablo's monsterdata, in order (text: monstdat.cpp, already preprocessed; default the file as it
    is, both branches of each #ifdef)."""
    text = text if text is not None else open(MONSTDAT, encoding="latin-1").read()
    body = text[text.index("MonsterData monsterdata[]"):]
    body = body[:body.index("\n};")]
    rows = []
    for line in body.split("\n"):
        line = line.strip()
        if not line.startswith("{ ") and not line.startswith("{"):
            continue
        if not re.match(r"\{\s*\d", line):
            continue
        # split the top-level fields, keeping { ... } groups and strings whole
        parts, depth, cur, instr = [], 0, "", False
        for ch in line.strip().rstrip(",").strip()[1:-1]:
            if ch == '"':
                instr = not instr
            if not instr and ch == "{":
                depth += 1
            if not instr and ch == "}":
                depth -= 1
            if ch == "," and depth == 0 and not instr:
                parts.append(cur.strip())
                cur = ""
            else:
                cur += ch
        parts.append(cur.strip())
        d = {}
        for name, v in zip(FIELDS, parts):
            if v.startswith("{"):
                d[name] = [int(x) for x in v.strip("{} ").split(",")]
            elif v.startswith('"'):
                d[name] = v.strip('"').replace("\\\\", "\\")
            elif v in ("TRUE", "FALSE"):
                d[name] = v == "TRUE"
            elif v == "NULL":
                d[name] = None
            elif re.match(r"^-?\d+$", v):
                d[name] = int(v)
            else:
                d[name] = v
        rows.append(d)
    return rows


def uniques():
    """-> {name: (its monster type's name, AI, intelligence)} of Hellfire's unique monsters (UniqMonst)."""
    enums = preprocess(open(os.path.join(HERE, "..", "native", "devilution", "enums.h"), encoding="latin-1").read())
    body = enums[enums.index("enum _monster_id"):]
    body = body[body.index("{") + 1:body.index("}")]
    mt = [w.strip().split("=")[0].strip() for w in body.split(",")]
    mt = [w for w in mt if w.startswith("MT_")]
    text = preprocess(open(MONSTDAT, encoding="latin-1").read())
    names = [d["mName"] for d in monsterdata(text)]
    body = text[text.index("UniqMonstStruct UniqMonst[]"):]
    body = body[:body.index("\n};")]
    out = {}
    for line in body.split("\n"):
        m = re.match(r'\s*\{\s*(MT_\w+),\s*"([^"]+)",\s*"?[^,]*"?,\s*-?\d+,\s*-?\d+,\s*(AI_\w+),\s*(\d+)', line)
        if m and m.group(1) in mt:
            out[m.group(2)] = (names[mt.index(m.group(1))], m.group(3), int(m.group(4)))
    return out


def read_table(text):
    rows = list(csv.reader(io.StringIO(text), delimiter="\t"))
    return rows[0], [r for r in rows[1:] if r and r[0]]


def speed(rate):
    return ps.speed(rate)   # 256 * 20 / (Rate + 1) / 25


# monsters left out of the pack being built (tools/engine_pack.py sets it for the 1.0 base: the Uber bosses)
EXCLUDE = set()


def main(art, out, d2_tables, table, report, avoid=()):
    """art: the pack's converted art (data/global/darkening/art); d2_tables: {name: text} of the player's
    monstats.txt and monstats2.txt; table: the D1 -> D2 palette remap. -> (monstats rows, monstats2 rows,
    monai rows, animdata records) as (header, rows)."""
    md = monsterdata()
    by_name = {}
    for i, d in enumerate(md):
        by_name.setdefault(d["mName"], i)
    m2_head, m2_rows = read_table(d2_tables["monstats2"])
    ms_head, ms_rows = read_table(d2_tables["monstats"])
    # Diablo II's sprite cache keys a sprite by its tokens (unit, component, armour, mode, weapon class) and not by its
    # unit type (D2CMP GfxHash.cpp), so a monster's token must not be any object's either: one standing near would
    # take turns with it in the cache, and the monster is drawn in a frame now and then (avoid: objects.txt's tokens)
    used = {r[ms_head.index("Code")].upper() for r in ms_rows} | {"DW", "DR", "DS", "DM"} | {t.upper() for t in avoid}
    tokens = [a + b for a in TOKEN_FIRST for b in "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ" if a + b not in used]
    m2_template = next(r for r in m2_rows if r[0] == "zombie1")
    ms_template = next(r for r in ms_rows if r[0] == "zombie1")

    # the graphics of monsters whose ranged attack uses their attack animation in Diablo II's A2 (missile_pack.py)
    need_a2 = set()
    md_hf = monsterdata(preprocess(open(MONSTDAT, encoding="latin-1").read()))   # as the native code has it
    hf_by_name = {}   # name, and "name (n)" for the n-th of that name (Diablo's goatman archers share the names)
    for d in md_hf:
        k, n = d["mName"], 1
        while k in hf_by_name:
            n += 1
            k = "%s (%d)" % (d["mName"], n)
        hf_by_name[k] = d
    for d in md + md_hf:
        spec = missile_pack.ranged(d["mAi"], d["mInt"] if isinstance(d["mInt"], int) else 0, d["mName"])
        if spec and spec[0] == "A2":
            need_a2.add(d["GraphicType"])
    uniq = uniques()

    graphics = {}   # GraphicType -> (token, monstats2 Id, monsterdata row)
    hits = {}       # GraphicType -> {mode: the hit frame, 1-based}, for the attack sound's delay (sound_rows)
    records, written = [], 0
    m2_out = []
    m2_modes = {}
    for d in md:
        g = d["GraphicType"]
        if g in graphics:
            continue
        folder = g.split("\\")[1].lower()
        prefix = g.split("\\")[2].split("%")[0].lower()
        src = os.path.join(art, "monsters", folder)
        if not os.path.isdir(src):
            report.append("monsters: no converted art for %s (%s)" % (d["mName"], g))
            continue
        tk = tokens.pop(0)
        m2id = "darkening_%s" % folder if not any(v[1] == "darkening_%s" % folder for v in graphics.values()) \
            else "darkening_%s_%s" % (folder, prefix)
        graphics[g] = (tk, m2id, d)
        modes = {}
        for mode, ix, letter, hit_field in MODES + ([("A2", 2, "a", "mAFNum")] if g in need_a2 else []):
            path = os.path.join(src, prefix + letter + ".dc6")
            if not os.path.exists(path) or (mode == "S1" and not d["has_special"]):
                continue
            nd, nf, blocks = ps.read_dc6(path)
            frames = [blocks[k * nf:(k + 1) * nf] for k in range(nd)]
            n = min(nf, d["Frames"][ix]) if d["Frames"][ix] else nf
            frames = [[fr[nf - 1]] for fr in frames] if mode == "DD" else [fr[:n] for fr in frames]
            if mode == "DT" and folder == "diablo":
                # Diablo's death plays on for the 140 ticks before the ending (monster.cpp M_DoDeath: Diablo's death
                # mode lasts until _mVar1 reaches 140 and PrepDoEnding, his death frames looping as every monster's
                # animation does), where Diablo II plays a death once: his frames repeated to last as long
                loops = -(-140 // (len(frames[0]) * (d["Rate"][ix] + 1)))
                frames = [fr * loops for fr in frames]
            frames = [[bytearray(b) for b in fr] for fr in frames]
            for fr in frames:
                for blk in fr:
                    oy = struct.unpack_from("<i", blk, 16)[0]
                    struct.pack_into("<i", blk, 16, oy + 16)
                    if table:
                        ps.remap_block(blk, table)
            nframes = len(frames[0])
            hit = d.get(hit_field) if hit_field else None
            if hit_field and (not hit or hit > nframes):
                hit = max(1, nframes // 2)
            events = [0] * nframes
            if hit:
                events[hit - 1] = 1
                hits.setdefault(g, {})[mode] = hit
            spd = ps.RUN_SPEED * speed(d["Rate"][ix]) // 205 if mode == "RN" else speed(d["Rate"][ix])
            if mode == "DD":
                spd = 256
            dc6 = os.path.join(out, "data", "global", "monsters", tk, "TR", "%sTRLIT%sHTH.dc6" % (tk, mode))
            os.makedirs(os.path.dirname(dc6), exist_ok=True)
            ps.write_dc6(dc6, nd, frames)
            cof = os.path.join(out, "data", "global", "monsters", tk, "COF", "%s%sHTH.cof" % (tk, mode))
            os.makedirs(os.path.dirname(cof), exist_ok=True)
            ps.write_cof(cof, "hth", nframes, events, ps.box(frames), 256)
            records.append(["%s%sHTH" % (tk, mode), nframes, spd] + events)
            modes[mode] = ps.box(frames)
            written += 1
        # monstats2: the template's row, torso only, these modes
        row = dict(zip(m2_head, m2_template + [""] * (len(m2_head) - len(m2_template))))
        for c in ("HDv", "TRv", "LGv", "Rav", "Lav", "RHv", "LHv", "SHv") + tuple("S%dv" % i for i in range(1, 9)):
            row[c] = ""
        for c in ("HD", "TR", "LG", "RA", "LA", "RH", "LH", "SH") + tuple("S%d" % i for i in range(1, 9)):
            row[c] = "0"
        row.update({"Id": m2id, "TRv": "lit", "TR": "1", "TotalPieces": "1", "BaseW": "hth", "Shadow": "0",
                    "compositeDeath": "0", "SizeX": "3" if d["width"] > 128 else "2",
                    "SizeY": "3" if d["width"] > 128 else "2"})
        top = min((b[2] for b in modes.values()), default=-72)
        row["pixHeight"] = str(max(32, -top))
        for mode in ("DT", "NU", "WL", "GH", "A1", "A2", "BL", "SC", "S1", "S2", "S3", "S4", "DD", "KB", "SQ", "RN"):
            have = mode in modes
            row["m" + mode] = "1" if have else ""
            row["d" + mode] = "8" if have else ""
        row["ResurrectMode"] = "NU"
        m2_modes[m2id] = tuple(modes)
        m2_out.append([row.get(c, "") for c in m2_head])
    print("monsters: %d graphics as tokens, %d sprite files" % (len(graphics), written))

    # monstats: the Darkening's rows made whole
    dk_head, dk_rows = read_table(open(os.path.join(MOD, "excel", "monstats.txt"), encoding="latin-1").read())
    ext_head, ext_rows = read_table(open(os.path.join(MOD, "excel", "monstats.darkening.txt"),
                                         encoding="latin-1").read())
    ext = {r[0]: dict(zip(ext_head, r)) for r in ext_rows}
    ms_out, ais, ids, missiles_used = [], {}, [], set()
    # the engine's own monstats columns, which Diablo II's table lacks (Iblis-Engine 0311: Black Death's drain)
    ENGINE_COLS = ["HitMaxLifeDrain"]
    out_head = ms_head + ENGINE_COLS
    sounds = []   # (monstats Id, its Diablo sound set, A1's hit frame, A2's, Init sound): for sound_rows
    talkers = []  # the talking rows (TALKERS), put last, as their monstats2 rows
    m2_talkers = []
    for r in dk_rows:
        dk = dict(zip(dk_head, r + [""] * (len(dk_head) - len(r))))
        name = dk["Id"][len("darkening:"):] if dk["Id"].startswith("darkening:") else dk["Id"]
        if name in EXCLUDE:   # not in this layer (tools/engine_pack.py --layer)
            continue
        x = ext.get(name, {})
        ids.append((name, dk["Id"]))
        g = x.get("d1Art", "").replace("\\\\", "\\")
        if g not in graphics:
            report.append("monsters: %s has no graphics (%s): left out" % (dk["Id"], g or "none"))
            continue
        tk, m2id, d = graphics[g]
        base = re.sub(r" \(\d+\)$", "", name)
        mi = by_name.get(base)
        ai = ("d1" + md[mi]["mAi"][3:].lower()) if mi is not None and isinstance(md[mi]["mAi"], str) else "d1zombie"
        ais[ai] = True
        row = dict(zip(ms_head, ms_template + [""] * (len(ms_head) - len(ms_template))))
        row.update({c: dk.get(c, "") for c in ENGINE_COLS})
        for c, v in dk.items():
            if c in row and v != "":
                row[c] = v
        row.update({"Id": dk["Id"], "hcIdx": "", "BaseId": dk["Id"], "NextInClass": "", "TransLvl": "0",
                    "MonStatsEx": m2id, "MonType": "", "AI": ai, "Code": tk, "enabled": "1", "MinGrp": "1",
                    "MaxGrp": "1", "Rarity": "0", "MonSound": "", "UMonSound": "", "switchai": "0", "zoo": "0",
                    "aip1": "", "aip1(N)": "", "aip1(H)": "", "aip2": "", "aip2(N)": "", "aip2(H)": "", "aip4": "",
                    "aip4(N)": "", "aip4(H)": "", "Velocity": "1" if ai == "d1zombie" else "3", "Run": "5",
                    "DescStr": ""})
        # its sounds: Diablo's set for its kind (tools/translate_sounds.py, mod/excel/monstats.txt), as a monsounds row
        # that sound_rows makes for its attack's timing; named in the row by tools/engine_pack.py
        h = hits.get(g, {})
        sounds.append((dk["Id"], dk.get("MonSound", ""), h.get("A1"), h.get("A2", h.get("A1")), INIT_SOUNDS.get(base)))
        row["MonSound"] = row["UMonSound"] = ""
        # its missile (missile_pack.py): the mode it fires in, the missile, its damage there
        if name in hf_by_name or base in hf_by_name or mi is not None:
            dd = hf_by_name.get(name) or hf_by_name.get(base) or md[mi]
            mname, ai_e, mint = dd["mName"], dd["mAi"], dd["mInt"]
        else:
            mname, ai_e, mint = uniq.get(name, (None, None, 0))
        spec = missile_pack.ranged(ai_e, mint if isinstance(mint, int) else 0, mname) if ai_e else None
        if spec:
            if spec[0] == "A2" and "A2" not in [m for m in m2_modes.get(m2id, ())]:
                report.append("monsters: %s fires from A2 but its graphics have no A2" % dk["Id"])
            try:
                ratio = float(x.get("ratio_damage") or 1)
            except ValueError:
                ratio = 1.0
            slot = next((n for n in (1, 2, 3) if not row.get("El%dMode" % n)), 3)
            for k, v in missile_pack.monster_columns(spec, dk, ratio).items():
                row[k.replace("El%d", "El%d" % slot)] = v
            missiles_used.add(spec[1])
        ms_out.append([row.get(c, "") for c in out_head])
        if name in TALKERS:
            talk = dict(row)
            talk.update({"Id": dk["Id"] + " (talking)", "BaseId": dk["Id"] + " (talking)", "MonStatsEx": m2id + "_talk",
                         "npc": "1", "interact": "1", "killable": ""})
            talkers.append([talk.get(c, "") for c in out_head])   # after every other row: no row's place moves
            sounds.append((talk["Id"],) + sounds[-1][1:])
            m2row = next(r for r in m2_out if r[m2_head.index("Id")] == m2id)
            m2talk = dict(zip(m2_head, m2row))
            m2talk.update({"Id": m2id + "_talk", "isAtt": "", "corpseSel": "", "revive": ""})
            if not any(r[m2_head.index("Id")] == m2id + "_talk" for r in m2_out + m2_talkers):
                m2_talkers.append([m2talk.get(c, "") for c in m2_head])
    # Old Tristram's people (Devilution towners.cpp; so far the Wounded Townsman, the Butcher's quest): a token each,
    # its one animation as NU in all eight directions (Diablo draws a towner the same whichever way), a monstats2 row
    # and an NPC row that stands still; darkening.town places them and darkening.quests answers their talk
    orders = anim_orders()
    for tid, folder, cel, delay, name_str, keep, order, direction in TOWNERS + (PRIESTS if PRIEST else []) + (TRADERS if TRADER else []):
        path = os.path.join(art, "towners", folder, cel + ".dc6")
        if not os.path.exists(path):
            report.append("towners: no converted art for %s (%s)" % (tid, path))
            continue
        nd, nf, blocks = ps.read_dc6(path)
        frames = [[bytearray(b) for b in blocks[k * nf:(k + 1) * nf]] for k in range(nd)]
        walk = []
        if tid == "TOWN_TRADER":
            wd, wf, wb = ps.read_dc6(path.replace("tradern", "traderw"))
            walk = [[bytearray(b) for b in wb[k * wf:(k + 1) * wf]] for k in range(wd)]
        for fr in frames + walk:
            for blk in fr:
                oy = struct.unpack_from("<i", blk, 16)[0]
                struct.pack_into("<i", blk, 16, oy + 16)
                if tid == "TOWN_TRADER":   # his shadow is in the file's last colour, where the others' are in black
                    ps.remap_block(blk, list(range(255)) + [0])
                if table:
                    ps.remap_block(blk, table)
                if tid == "TOWN_PRIEST_BURNT":
                    ps.remap_block(blk, PRIEST)
        if direction >= 0:   # one way of an eight-direction file, in every direction
            frames = [frames[direction]] * 8
        frames = (frames * 8)[:8] if len(frames) == 1 else frames
        if keep:   # only its first frames
            frames = [fr[:keep] for fr in frames]
            nf = keep
        if order >= 0:   # Diablo steps through AnimOrder's frames: the sequence, laid out as frames (TownCtrlMsg)
            seq = [f - 1 for f in orders[order] if 0 < f <= nf]
            frames = [[fr[i] for i in seq] for fr in frames]
            nf = len(seq)
        tk = tokens.pop(0)
        m2id = "darkening_%s" % tid.lower()
        # the same animation in each mode Diablo II may put a townsperson in (standing, walking, the NPC's own S1/SC)
        for mode in TOWNER_MODES:
            frs, n = (walk, len(walk[0])) if walk and mode in ("WL", "RN") else (frames, nf)
            dc6 = os.path.join(out, "data", "global", "monsters", tk, "TR", "%sTRLIT%sHTH.dc6" % (tk, mode))
            os.makedirs(os.path.dirname(dc6), exist_ok=True)
            ps.write_dc6(dc6, len(frs), frs)
            cof = os.path.join(out, "data", "global", "monsters", tk, "COF", "%s%sHTH.cof" % (tk, mode))
            os.makedirs(os.path.dirname(cof), exist_ok=True)
            ps.write_cof(cof, "hth", n, [0] * n, ps.box(frs), 256)
            records.append(["%s%sHTH" % (tk, mode), n, speed(delay)] + [0] * n)
        row = dict(zip(m2_head, m2_template + [""] * (len(m2_head) - len(m2_template))))
        for c in ("HDv", "TRv", "LGv", "Rav", "Lav", "RHv", "LHv", "SHv") + tuple("S%dv" % i for i in range(1, 9)):
            row[c] = ""
        for c in ("HD", "TR", "LG", "RA", "LA", "RH", "LH", "SH") + tuple("S%d" % i for i in range(1, 9)):
            row[c] = "0"
        row.update({"Id": m2id, "TRv": "lit", "TR": "1", "TotalPieces": "1", "BaseW": "hth", "Shadow": "0",
                    "compositeDeath": "0", "SizeX": "2", "SizeY": "2", "pixHeight": str(max(32, -ps.box(frames)[2])),
                    # selectable but not attackable, like Diablo II's own townspeople (Warriv, Akara): with isAtt
                    # set, a click in town is taken as a skill on a hostile and never becomes a talk
                    "isAtt": "", "revive": "", "corpseSel": "", "inert": "1", "Height": "0"})
        for mode in ("DT", "NU", "WL", "GH", "A1", "A2", "BL", "SC", "S1", "S2", "S3", "S4", "DD", "KB", "SQ", "RN"):
            row["m" + mode] = "1" if mode in TOWNER_MODES else ""
            row["d" + mode] = "8" if mode in TOWNER_MODES else ""
        row["ResurrectMode"] = "NU"
        m2_out.append([row.get(c, "") for c in m2_head])
        row = dict(zip(ms_head, ms_template + [""] * (len(ms_head) - len(ms_template))))
        row.update({"Id": "darkening:%s" % tid.lower(), "hcIdx": "", "BaseId": "darkening:%s" % tid.lower(),
                    "NextInClass": "", "TransLvl": "0", "NameStr": name_str, "MonStatsEx": m2id, "MonType": "",
                    "AI": "NpcStationary", "Code": tk, "enabled": "1", "npc": "1", "interact": "1", "inTown": "1",
                    "killable": "", "MinGrp": "1", "MaxGrp": "1", "Rarity": "0", "MonSound": "", "UMonSound": "",
                    "Velocity": "0", "Run": "0", "isSpawn": "1", "DescStr": "", "zoo": "0", "switchai": "0",
                    "lUndead": "", "hUndead": "", "demon": "", "threat": ""})
        if tid == "TOWN_TRADER":
            row.update({"AI": TRADER_AI, "Velocity": "3", "Run": "3", "aidel": "5", "aidel(N)": "5", "aidel(H)": "5"})
            ais[TRADER_AI] = True
        ms_out.append([row.get(c, "") for c in out_head])
    ms_out += talkers
    m2_out += m2_talkers
    monai = [[a] for a in sorted(ais)]
    # for the native code's placement (darkening.monsters): each Darkening row's name, in Diablo's order, and its
    # monstats Id (a few are "darkening:" names, where Diablo II has the name)
    path = os.path.join(out, "data", "darkening", "monster_rows.txt")
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "w", encoding="latin-1", newline="") as f:
        f.write("name\tId\r\n" + "".join("%s\t%s\r\n" % i for i in ids))
    mis = missile_pack.main(ps, art, out, d2_tables["missiles"], table, report) if "missiles" in d2_tables else None
    if mis:
        report.append("missiles: %d monster missiles used (%s)" % (len(missiles_used), ", ".join(sorted(missiles_used))))
    return (out_head, ms_out), (m2_head, m2_out), (["AI"], monai), records, mis, sounds
