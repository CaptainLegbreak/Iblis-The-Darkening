"""Diablo I's objects as Diablo II objects (AUDIT 2.1 step 2): the art, the objects.txt rows and the whole objtype.txt.

Called by tools/engine_pack.py with the pack's converted art. Each of mod/excel/objects.txt's rows gets a two-letter
art token no Diablo II object uses, its sprite files in data/global/objects/<token>/ (one direction, Diablo II's own
layout: cof/<TK><MODE>hth.cof and tr/<TK>trlit<MODE>hth.dc6; the engine reads a mod's .dc6 for a unit,
Iblis-Engine docs/MODDING.md "DC6 files for units") and its frames per mode as Diablo's object code steps them
(devilution objects.cpp: OperateChest adds 2 to the frame, OperateDoor, OperateLever, OperateBook and
OperateArmorStand 1; a barrel, a sarcophagus or a shrine plays its frames; a torch, a fire or a fountain loops).
The rows go after Diablo II's 574 and the nine preset spawners' places (574 to 582; Iblis-Engine 0081), so the first
is row 583; objtype.txt, whose keys repeat, goes whole (Diablo II's rows, the spawners', then these), as the
Resurrected mod's does.
"""
import csv
import io
import os
import struct
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import player_sprites as ps  # noqa: E402

TOKEN_FIRST = "QXJZVKWYUOGHPTLMNDFRSEIBCA"   # two-character tokens, least used letters first, skipping any Diablo II object uses
# objects.txt's places up to the end of the preset spawners' (582; Iblis-Engine 0081), not objects. 1.14d's table has
# 574 lines, but its "Expansion" line is no row, so its rows end at 572 and a mod's first line is row 573: with 9
# places the first Darkening row (the cathedral's floor brazier) was 582, the arcane symbol's spawner, and each
# brazier came out as Diablo II's "arcane thing" from the Arcane Sanctuary (the owner's blue sigils, 2026-12-09)
SPAWNERS = 10
PALETTE = {"DTYPE_TOWN": "levels_towndata_town.dat", "DTYPE_CATHEDRAL": "levels_l1data_l1.dat",
           "DTYPE_CATACOMBS": "levels_l2data_l2.dat", "DTYPE_CAVES": "levels_l3data_l3.dat",
           "DTYPE_HELL": "levels_l4data_l4_1.dat"}


def read_table(text):
    rows = list(csv.reader(io.StringIO(text), delimiter="\t"))
    return rows[0], [r + [""] * (len(rows[0]) - len(r)) for r in rows[1:] if r and r[0]]


def kind(op, art):
    """How Diablo steps an object's frames when it is used: 'step N', 'play' or 'none'."""
    op = op.lower()
    if op in ("5", "7") or "crux" in op or "sarcophagus" in op or "shrine" in op or "flame-trap" in op:
        return "play"
    if "chest" in op:
        return "step 2"
    if op == "8":   # Diablo II's door: Diablo's doors show their open frame two on (OperateL1LDoor ... L3RDoor)
        return "step 2"
    if op in ("19", "20") or "lever" in op or "switch" in op or "book" in op or "quest" in op:   # OperateLever: its frame + 1
        return "step 1"
    return "none"


def write_cof(path, nf, bounds, speed):
    """A one-direction, one-layer COF (the torso), Diablo II's version 20."""
    l, r, t, b = bounds
    out = struct.pack("<4B", 1, nf, 1, 20) + struct.pack("<I", 0) + struct.pack("<4i", l, r, t, b)
    out += struct.pack("<I", speed)
    out += struct.pack("<5B", 1, 0, 1, 0, 0) + b"hth\0"
    out += bytes(nf)          # no events
    out += bytes([1]) * nf    # draw order: the torso
    os.makedirs(os.path.dirname(path), exist_ok=True)
    open(path, "wb").write(out)


# Diablo's light radius for each object that gives light, in its squares (devilution objects.cpp: Obj_Light as the
# player comes near, AddObjLight when the level is made): the brazier 10, the torches 8, the candles, skull fires,
# storybook and burning crosses 5, the story candle 3. Diablo's light reaches full dark a square past its radius
# (MakeLightTable), so the light's diameter in Diablo II's sub-tiles (objects.txt LitN) is 4 x (radius + 1), lit in
# every mode the object shows, as Diablo's is lit whatever the object is doing; past Diablo II's cap of 18 sub-tiles
# in the Darkening's places (Iblis-Engine 0376)
LIGHT = {"l1light": 10, "torchl": 8, "torchr": 8, "torchl2": 8, "torchr2": 8, "skfire": 5, "candle2": 5,
         "bookcandle": 5, "storybook": 5, "bcross": 5, "tbcross": 5, "storycandle": 3}


def main(art, out, d2_objects, d2_objtype, rows_head, rows, extra_head, extra, d2_pal, report, deferred, avoid=()):
    """art: the pack's converted art (data/global/darkening/art); d2_objects, d2_objtype: Diablo II's tables' text;
    rows: mod/excel/objects.txt's rows; extra: objects.darkening.txt's (by Name). -> (objects rows with the spawners'
    placeholder rows first, as (header, rows)); writes objtype.txt and the sprite files."""
    oh, orows = read_table(d2_objects)
    th, trows = read_table(d2_objtype)
    used = {r[th.index("Token")].strip().upper() for r in trows} | {r[oh.index("Token")].strip().upper() for r in orows}
    used |= {t.upper() for t in avoid}   # the monsters' tokens: the sprite cache does not tell the two apart (monster_pack)
    tokens = [a + b for a in TOKEN_FIRST for b in "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ" if a + b not in used]
    by_name = {e[extra_head.index("Name")]: dict(zip(extra_head, e)) for e in extra}
    tables = {}
    out_rows, types, written, missing = [], [], 0, []
    for i in range(SPAWNERS):   # the spawners' places: never spawned (the engine makes the spawners in code)
        ph = dict.fromkeys(rows_head, "")
        ph.update({"Name": "dummy", "description - not loaded": "darkening spawner place %d" % (573 + i), "Token": "NU0"})
        out_rows.append([ph[c] for c in rows_head])
        types.append(["dummy", "NU0"])
    by_art = {}
    variants = []
    for r in rows:
        row = dict(zip(rows_head, r))
        e = by_name.get(row["Name"], {})
        src = os.path.join(art, "objects", (e.get("d1Art") or "").lower() + ".dc6")
        if not e.get("d1Art") or not os.path.exists(src):
            missing.append(row["Name"])
            tk = "NU0"
        else:
            key = (e["d1Art"].lower(), e.get("d1Frame", ""), row.get("OperateFn", ""))
            if key not in by_art:
                tk = tokens.pop(0)
                pal = PALETTE.get(e.get("d1LevelType"), PALETTE["DTYPE_TOWN"])
                if pal not in tables:
                    tables[pal] = ps.remap_table(os.path.join(art, "pal", pal), d2_pal) if d2_pal else None
                counts = write_art(src, out, tk, e, row, tables[pal])
                by_art[key] = (tk, counts)
                written += len(counts)
            tk, counts = by_art[key]
            # drawn as Diablo II draws a one-piece object: the torso layer only, full colour (its barrel's columns)
            row.update({"Draw": "1", "TR": "1", "TotalPieces": "1", "Red": "255", "Green": "255", "Blue": "255",
                        "Xspace": "2", "Yspace": "2", "Xoffset": "0", "Yoffset": "0",
                        # no automap mark: Diablo's automap draws no objects, and the Diablo I levels lie so far out
                        # (subtile 31,000 and more) that a mark's place overflows the automap's 16 bits (an assert)
                        "AutoMap": "0"})
            r_light = LIGHT.get(row["Name"].split(":", 1)[-1])
            if r_light is not None:
                for n in range(3):
                    row["Lit%d" % n] = str(4 * (r_light + 1))
            for n in range(3):
                if not row.get("FrameDelta%d" % n) or row["FrameDelta%d" % n] == "0":
                    row["FrameDelta%d" % n] = "256"
            # each mode's frames as its art has them (Diablo II plays FrameCntN frames of mode N: NU, OP, ON)
            for n, mode in enumerate(("NU", "OP", "ON")):
                row["FrameCnt%d" % n] = str(counts[mode])
                row["Mode%d" % n] = "1"
            # each mode's art starts at its own first frame: a Diablo II row's StartN (its barrel's opened mode starts
            # at 9, in art that repeats the breaking frames) would start past the end of ours, and nothing is drawn
            for n in range(8):
                if "Start%d" % n in row:
                    row["Start%d" % n] = "0"
            if row.get("OperateFn") == "8":
                # a door blocks its whole square (2 x 2 sub-tiles, centred on its place) while closed, by the door
                # object's own collision, as Diablo II's doors do (its walk to a door expects it); its square's SOL
                # doesn't (native/src/darkening_native.cpp IsDoorPiece)
                row.update({"SizeX": "2", "SizeY": "2"})
                for n in range(8):
                    row["HasCollision%d" % n] = "0" if n == 2 else "1"
        row["Token"] = tk
        if not row.get("OperateFn", "0").lstrip("-").isdigit():
            # a native behaviour ("darkening:chest 1"), written in step 4 (docs/AUDIT.md 2.1): until then the object
            # does nothing when used; Diablo II reads only a number there (a name stops the game when operated)
            deferred.append("objects\t%s\twaits on its operate behaviour (%s)" % (row["Name"], row["OperateFn"]))
            row["OperateFn"] = "0"
        out_rows.append([row[c] for c in rows_head])
        types.append([row["description - not loaded"] or row["Name"], tk])
        # Hellfire's Crypt and Hive draw some objects with their own art: rows of their own, made after every other row
        # (below) so the others keep their places and art tokens
        if tk != "NU0" and (e.get("d1ArtCrypt") or e.get("d1ArtHive")):
            variants.append((dict(row), e))
    # Hellfire's Crypt and Hive draw some objects with their own art (objects.cpp InitObjectGFX: ObjCryptLoadList,
    # ObjHiveLoadList; a crypt's door, lever, sarcophagus and candles, the Hive's pods, the Crypt's urns): a row of its
    # own each, "<Name>_crypt" and "<Name>_hive", in the level's palette, after all the others;
    # native/src/darkening_native.cpp ObjectRowAt picks it by the dungeon level
    for row, e in variants:
        for suffix, col, pal_path in (("_crypt", "d1ArtCrypt", os.path.join(art, "levels", "l5", "l5base.pal")),
                                      ("_hive", "d1ArtHive", os.path.join(art, "levels", "l6", "l6base.pal"))):
            name = (e.get(col) or "").lower()
            vsrc = os.path.join(art, "objects", name + ".dc6")
            if not name or not os.path.exists(vsrc):
                continue
            key = (name, e.get("d1Frame", ""), row.get("OperateFn", ""), suffix)
            if key not in by_art:
                vtk = tokens.pop(0)
                if pal_path not in tables:
                    tables[pal_path] = ps.remap_table(pal_path, d2_pal) if d2_pal and os.path.exists(pal_path) else None
                counts = write_art(vsrc, out, vtk, dict(e, d1Art=e.get(col)), row, tables[pal_path])
                by_art[key] = (vtk, counts)
                written += len(counts)
            vtk, counts = by_art[key]
            v = dict(row)
            v["Name"] = row["Name"] + suffix
            # the patch's key is the row's description: its own, so it doesn't replace the row it copies
            v["description - not loaded"] = (row["description - not loaded"] or row["Name"]) + suffix
            v["Token"] = vtk
            for n, mode in enumerate(("NU", "OP", "ON")):
                v["FrameCnt%d" % n] = str(counts[mode])
            out_rows.append([v[c] for c in rows_head])
            types.append([v["description - not loaded"], vtk])
    dst = os.path.join(out, "data", "global", "excel")
    os.makedirs(dst, exist_ok=True)
    with open(os.path.join(dst, "objtype.txt"), "w", encoding="latin-1", newline="") as f:
        f.write("\t".join(th) + "\r\n")
        for r in trows:
            f.write("\t".join(r) + "\r\n")
        for n, tk in types:
            f.write("\t".join([n, tk] + ["0"] * (len(th) - 2)) + "\r\n")
    report.append("objects\t%d rows from 583 (after %d places to 582), %d art tokens, %d sprite files%s" % (
        len(rows), SPAWNERS, len(by_art), written, "; no art: " + ", ".join(missing) if missing else ""))
    return out_rows


def write_art(src, out, tk, e, row, table):
    nd, nf, blocks = ps.read_dc6(src)
    frames = [bytearray(b) for b in blocks[:nf]]   # Diablo's objects have one direction
    # Diablo draws an object with its frame's bottom on its square's bottom corner, the line its floor piece stands on
    # (devilution scrollrt.cpp DrawObject: sy = oy, the pillar's dy). Here the floor pieces stand on that corner too
    # (Iblis-Engine D2Client/GAME/Wall2.cpp: the grid point 2 x square + 2), but an object is drawn from its sub-tile's
    # point, 2 x square + 1 (D2Common DUNGEON_GameSubtileToClientCoords; the populate places it there): 16 pixels up,
    # and units are drawn 8 pixels above the floor's own reckoning (D2Client PLAYER_GetScreenOffsetY: the origin less
    # 8, the origin being the player's place less half the screen plus 16, where the view's is less half the screen).
    # So 24 pixels down. A monster, player or missile stands in the middle of its sub-tile, half a sub-tile on, and
    # needs only 16 (monster_pack, player_sprites, missile_pack). Checked against Diablo (owner's screenshot,
    # 2026-12-13): the brazier's flame covers the top of its stand (piece 270 rises 80 pixels, the flame starts at 71).
    for b in frames:
        struct.pack_into("<i", b, 16, struct.unpack_from("<i", b, 16)[0] + 24)
    if table:
        for b in frames:
            ps.remap_block(b, table)
    first = int(e["d1Frame"]) - 1 if (e.get("d1Frame") or "").strip().isdigit() and int(e["d1Frame"]) > 0 else None
    k = kind(row.get("OperateFn", ""), e.get("d1Art", ""))
    if first is None:   # animated: every mode loops all its frames
        modes = {"NU": frames, "OP": frames, "ON": frames}
    else:
        first = min(first, nf - 1)
        if k == "play":
            n = int(row.get("FrameCnt1") or 0) or (nf - first)
            seq = frames[first:first + n] or [frames[first]]
            modes = {"NU": [frames[first]], "OP": seq, "ON": [seq[-1]]}
        elif k.startswith("step"):
            on = frames[min(first + int(k.split()[1]), nf - 1)]
            modes = {"NU": [frames[first]], "OP": [on], "ON": [on]}
        else:
            modes = {"NU": [frames[first]], "OP": [frames[first]], "ON": [frames[first]]}
    counts = {}
    for mode, seq in modes.items():
        dc6 = os.path.join(out, "data", "global", "objects", tk, "tr", "%strlit%shth.dc6" % (tk, mode))
        os.makedirs(os.path.dirname(dc6), exist_ok=True)
        ps.write_dc6(dc6, 1, [seq])
        write_cof(os.path.join(out, "data", "global", "objects", tk, "cof", "%s%shth.cof" % (tk, mode)),
                  len(seq), ps.box([seq]), 256)
        counts[mode] = len(seq)
    return counts
