#!/usr/bin/env python3
"""Diablo I's levels for Iblis Engine's Diablo I tile layer (Iblis-Engine docs/DARKENING.md, step D4; docs/MODDING.md,
"Diablo I tile layer").

    python tools/d1_levels.py LEVELS OUT --d2-pal PAL.DAT

LEVELS is a pack's converted level folder (data/global/darkening/art/levels from tools/build.py: each tileset's
CEL, MIN, SOL and PAL, and the fixed layouts as level JSON from convert_levels.py). OUT is the engine mod folder.
For each level it carries (LEVELS_DONE below) it writes:

- data/global/darkening/tiles/<tileset>_floor.dc6 and <tileset>_upper.dc6: every pillar of the tileset, frame n
  being pillar n, split where Diablo I splits its drawing: the bottom 32 rows (the floor, drawn under everything)
  and the rest (drawn in depth order with the units). Each frame is cropped to its pixels; its offsets place it
  from the bottom corner of its square. The pixels keep Diablo I's palette indices.
- data/global/darkening/levels/<name>.d1pal: the level's Diablo I palette (768 bytes, red, green, blue) and the
  nearest colour of Diablo II's Act I palette for each of its 256 (the player's own pal.dat; index 0 never chosen),
  for the engine to draw the level in Diablo I's colours, or in Diablo II's where it can't.
- data/global/darkening/levels/<name>.d1lvl: the square grid, "D1LV", version 1, width, height (uint32 each),
  then width x height pillar numbers (uint16, 0xFFFF for none) and the squares' SOL bytes, rows top first.
- data/global/tiles/darkening/<name>.ds1: a preset map of the level's size in Diablo II tiles (5 sub-tiles, 2.5
  squares), every cell one plain floor of the level type: it gives Diablo II's map generator the level's rooms; the
  engine draws the pillars over it and sets the collision from SOL.

and returns the levels.txt, lvlprest.txt rows and manifest places for engine_pack.py.
"""
import json
import os
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import d1gfx  # noqa: E402
import dc6  # noqa: E402

# name: (level JSON, tileset folder, palette, levels.txt Name, shown name, Diablo II level its way in stands in,
#        a town, indoors, the palette ranges Diablo I cycles in it)
LEVELS_DONE = {
    "oldtristram": ("town/old_tristram.json", "town", "town/town.pal", "Darkening - Old Tristram", "Old Tristram",
                    "Act 1 - Town", True, False, []),
    # the Caves' lava: devilution palette_update_caves turns colours 1-31 one step each game tick
    "anvil": ("l3/anvil.json", "l3", "l3/l3_1.pal", "Darkening - Anvil of Fury", "Anvil of Fury",
              "Act 1 - Town", False, True, [[1, 31]]),
}
# levels.txt fields of a place drawn by the tile layer: a preset (DrlgType 2) outdoors in Act I, on Act I
# Tristram's level type (11) for the plain floor under the pillars, no monsters, no entry tile (Position 0: a portal
# lands in the middle), each at its own place in the act's world (OffsetX), away from Diablo II's levels
LEVEL_FIELDS = {
    "Pal": 0, "Act": 0, "Layer": 25, "OffsetY": 1000, "Depend": 0, "Teleport": 1, "Rain": 1, "Mud": 0, "NoPer": 0,
    "LOSDraw": 0, "FloorFilter": 1, "BlankScreen": 1, "DrawEdges": 1, "IsInside": 0, "DrlgType": 2, "LevelType": 11,
    "SubType": -1, "SubTheme": -1, "SubWaypoint": -1, "SubShrine": -1, "Intensity": 0, "Red": 0, "Green": 0,
    "Blue": 0, "Portal": 0, "Position": 0, "SaveMonsters": 1, "Quest": 0, "WarpDist": 2025, "MonLvl1": 1,
    "MonLvl2": 1, "MonLvl3": 1, "MonLvl1Ex": 1, "MonLvl2Ex": 1, "MonLvl3Ex": 1, "NumMon": 0, "Themes": 0,
    "SoundEnv": 3, "Waypoint": 255,
}
# Diablo's dungeons are dark but for the lights in them (the player's radius, torches, missiles). A level row with
# no colour (Red, Green and Blue 0) takes the act's outdoor light (D2Client SCMD_GetRoomLight), which lit them like
# Old Tristram's day (the owner, 2026-12-09); Diablo II's own inside levels give white at intensity 0, which leaves
# only the lights, so these rows do the same.
DARK = {"Intensity": 0, "Red": 255, "Green": 255, "Blue": 255}
MOONLIT = {"Intensity": 60, "Red": 130, "Green": 150, "Blue": 220}   # Forest's Edge, at night under the sky
# No EntryFile: Diablo shows no "Entering ..." picture when the player comes into a level, so these rows name none and
# the engine draws none (Iblis-Engine 0015: a level whose title picture can't be read shows nothing). They named
# Diablo II's Tristram's (A1L39) until 2026-12-09, so every level read "Entering Tristram".
# Diablo I's 16 dungeon levels and Hellfire's 8, made by the Darkening's native code (native/README.md): the
# behaviour darkening.dungeon, param the Diablo I level ("diablo:N": as Diablo 1.09 makes it; plain N: as Hellfire
# 1.01 does). (name, levels.txt Name, shown name, tileset, palette, colours cycled, param)
DUNGEON_SETS = [
    # Diablo I's four, as Diablo 1.09 makes them
    ("cathedral", "Cathedral", "l1", "l1/l1_1.pal", [], "diablo:%d", 1),
    ("catacombs", "Catacombs", "l2", "l2/l2_1.pal", [], "diablo:%d", 5),
    ("caves", "Caves", "l3", "l3/l3_1.pal", [[1, 31]], "diablo:%d", 9),
    ("hell", "Hell", "l4", "l4/l4_1.pal", [], "diablo:%d", 13),
    # Hellfire's two (their palettes turn in steps of their own: not yet, docs/HANDOFF.md)
    ("hive", "Hive", "l6", "l6/l6base.pal", [], "%d", 17),
    ("crypt", "Crypt", "l5", "l5/l5base.pal", [], "%d", 21),
]
# Diablo's palettes for a generated level, one picked each time it is loaded (palette.cpp LoadRndLvlPal: L1 to L4
# one of their four, Hellfire's Hive one of L6Base1 to 4 with its nest art, the Crypt its one L5Base): the place lists
# them and the engine picks one for each game (Iblis-Engine, a "d1" "palette" list). Only the tiles take the palette:
# the classes, monsters' and spells' art keep their colours, as they are drawn in Diablo II's (owner, 2026-12-15:
# "keep the class and spell effects consistent"). The set levels keep the one Diablo loads for them.
PALETTE_VARIANTS = {"l1": ["l1/l1_%d.pal" % i for i in range(1, 5)], "l2": ["l2/l2_%d.pal" % i for i in range(1, 5)],
                    "l3": ["l3/l3_%d.pal" % i for i in range(1, 5)], "l4": ["l4/l4_%d.pal" % i for i in range(1, 5)],
                    "l6": ["l6/l6base%d.pal" % i for i in range(1, 5)]}
DUNGEON_SQUARES = 112   # Diablo I's MAXDUNX and MAXDUNY: every generated level
# Diablo's music by tileset (Devilution diablo.cpp LoadGameLevel: music_start(leveltype), Hellfire's crypt TMUSIC_L5 and
# hive TMUSIC_L6; a set level by its quest's _qlvltype, Lazarus's lair DTYPE_CATHEDRAL), as each place's sound
# environment, a soundenviron.txt row whose Song is the track (tools/engine_pack.py; Iblis-Engine 0310)
MUSIC = {"town": "dtowne", "l1": "dlvla", "l2": "dlvlb", "l3": "dlvlc", "l4": "dlvld", "l5": "dlvle", "l6": "dlvlf"}


def sound_environ(tileset):
    return "darkening:music_" + MUSIC[tileset]
# Old Tristram's stairs down to the Cathedral (Devilution trigs.cpp InitTownTriggers)
TOWN_STAIRS = [25, 29]
# Old Tristram's town warps to dungeon levels 5, 9 and 13 (InitTownTriggers: 49,21; 17,69; 41,80), the town's exits 1
# to 3: closed here, opened by darkening.quests (native/src/darkening_quests.cpp) as Diablo's pTownWarps opens them
TOWN_WARPS = [[49, 21], [17, 69], [41, 80]]
# Each exit's name under the cursor (engine/patches/0142), as Devilution's trigs.cpp ForceTownTrig and ForceL1Trig to
# ForceL4Trig give it: the dPiece numbers its lists name (the engine counts pillars from 0, one less), its text's key
# and %i, how far east it looks (ForceL3Trig's caves and nest stairs down: two more squares) and how near the exit's
# square (Diablo's dx < 4 && dy < 4, for the ways up that look alike).
TRIG = "darkening:ui:trigs."


def pieces(*lists):
    return sorted({p - 1 for l in lists for p in l})


TOWN_DOWN = [716, 715, 719, 720, 721, 723, 724, 725, 726, 727]
TOWN_WARP_PIECES = [[1171, 1172, 1173, 1174, 1175, 1176, 1177, 1178, 1179, 1181, 1183, 1185],
                    list(range(1199, 1221)), list(range(1240, 1256))]
TOWN_WARP_LABELS = ["ForceTownTrig.3", "ForceTownTrig.4", "ForceTownTrig.5"]   # catacombs, caves, hell
# Hellfire's ways down to the Hive and the Crypt (ForceTownTrig: their squares 80,62 and 36,24, TownHiveList and
# TownCryptList): the town's exits 4 and 5, leading to the first level's exit 2 (its way up to town). The Hive's is
# closed here (both ends), opened by darkening.quests once the Farmer's quest is done (native/src/darkening_quests.cpp
# TownWarps, as CreateTown's TownOpenHive); the Crypt's the same, once Grave Matters is done or level 21 seen
# (TownOpenGrave).
TOWN_HELLFIRE = [("Darkening - Hive 1", [80, 62], "ForceTownTrig.1", [1307, 1308, 1309, 1310]),
                 ("Darkening - Crypt 1", [36, 24], "ForceTownTrig.0", list(range(1331, 1339)))]
CLOSED_HELLFIRE = ("Darkening - Hive 1", "Darkening - Crypt 1")
# per tileset: (up, down, up to town) pieces, and the levels whose way up to town is open in Diablo
STAIR_PIECES = {
    "l1": ([127, 129, 130, 131, 132, 133, 135, 137, 138, 139, 140], [106, 107, 108, 109, 110, 112, 114, 115, 118], []),
    "l2": ([266, 267], [269, 270, 271, 272], [558, 559]),
    "l3": (list(range(170, 184)), list(range(162, 170)), list(range(548, 561))),
    "l4": ([82, 83, 90], [120, 130, 131, 132, 133], [421, 422, 429]),
    "l6": (list(range(65, 79)), list(range(57, 65)), list(range(79, 93))),   # Hellfire's Hive (the "Nest")
    "l5": ([149, 150, 151, 152, 153, 154, 155, 157, 158, 159], [125, 126, 129, 131, 132, 135, 136, 140, 142],
           [172, 173, 174, 175, 176, 177, 178, 179, 184]),   # Hellfire's Crypt
}
L4_PENTA = list(range(353, 385))   # level 15's way down to Diablo


def stair_labels(tileset, level, exits):
    """Fills a dungeon level's exits (up, down, up to town) with their names and pieces, as Diablo's trigs.cpp."""
    up, down, town = STAIR_PIECES[tileset]
    if tileset == "l1":
        exits[0].update(label=TRIG + ("ForceL1Trig.1" if level == 1 else "ForceL1Trig.0"), labelValue=level - 1)
        exits[1].update(label=TRIG + "ForceL1Trig.2", labelValue=level + 1)
    elif tileset == "l2":
        exits[0].update(label=TRIG + "ForceL2Trig.0", labelValue=level - 1, near=4)
        exits[1].update(label=TRIG + "ForceL2Trig.1", labelValue=level + 1)
        exits[2].update(label=TRIG + "ForceL2Trig.2", near=4)
    elif tileset == "l3":
        exits[0].update(label=TRIG + "ForceL3Trig.0", labelValue=level - 1)
        exits[1].update(label=TRIG + "ForceL3Trig.1", labelValue=level + 1, reach=2)
        exits[2].update(label=TRIG + "ForceL3Trig.4", near=4)
    elif tileset == "l4":
        exits[0].update(label=TRIG + "ForceL4Trig.0", labelValue=level - 1)
        if level == 15:
            exits[1].update(label=TRIG + "ForceL4Trig.3")
            down = L4_PENTA
        else:
            exits[1].update(label=TRIG + "ForceL4Trig.1", labelValue=level + 1)
        exits[2].update(label=TRIG + "ForceL4Trig.2", near=4)
    elif tileset == "l6":
        exits[0].update(label=TRIG + "ForceL3Trig.2", labelValue=level - 17)
        exits[1].update(label=TRIG + "ForceL3Trig.3", labelValue=level - 15, reach=2)
        exits[2].update(label=TRIG + "ForceL3Trig.5", near=4)
    elif tileset == "l5":
        exits[0].update(label=TRIG + "ForceL1Trig.3", labelValue=level - 21)
        exits[1].update(label=TRIG + "ForceL1Trig.5", labelValue=level - 19)
        exits[2].update(label=TRIG + "ForceL1Trig.6", near=4)
    for exit_, lst in zip(exits, (up, down, town)):
        if "label" in exit_:
            exit_["pieces"] = pieces(lst)
    if not town:
        exits[2].pop("label", None)


LEVEL_FIELDS.update({"Vis%d" % i: 0 for i in range(8)})
LEVEL_FIELDS.update({"Warp%d" % i: -1 for i in range(8)})
LEVEL_FIELDS.update({"ObjGrp%d" % i: 0 for i in range(8)})
LEVEL_FIELDS.update({"ObjPrb%d" % i: 0 for i in range(8)})
for _k in ("MonDen", "MonUMin", "MonUMax"):
    for _s in ("", "(N)", "(H)"):
        LEVEL_FIELDS[_k + _s] = 0



# Where each place lies in the act's world, in tiles (levels.txt OffsetX, OffsetY): past Diablo II's own levels (they end
# at X 5200), 100 apart (a level is 112 squares, 45 tiles), 12 to a row, so that every square stays below 32768
# subtiles, 6553 tiles. A unit's position is kept in 16 bits (a path's wPosX): past 65536 subtiles the game stopped
# (2026-12-07). Diablo II's light keeps positions signed: past 32768 the player's light lit nothing, so with the
# levels dark (2026-12-09) every level but Cathedral 1 was black (2026-12-10).
PLACES_PER_ROW = 12
PLACE_SPACING = 100


def place_offset(n):
    return {"OffsetX": 5300 + PLACE_SPACING * (n % PLACES_PER_ROW), "OffsetY": 1000 + PLACE_SPACING * (n // PLACES_PER_ROW)}

def remap_table(d1_pal, d2_pal):
    a, b = open(d1_pal, "rb").read(768), open(d2_pal, "rb").read(768)
    # Diablo I's .pal is RGB; Diablo II's pal.dat is BGR
    d1 = [tuple(a[i * 3:i * 3 + 3]) for i in range(256)]
    d2 = [(b[i * 3 + 2], b[i * 3 + 1], b[i * 3]) for i in range(256)]
    return [min(range(1, 256), key=lambda j: sum((x - y) ** 2 for x, y in zip(c, d2[j]))) for c in d1]


def crop(rows, w, h, bottom):
    """rows top first -> (frame, ox, oy) with the frame cropped to its pixels; the image's bottom edge sits
    `bottom` pixels above the anchor and its centre on it."""
    ys = [y for y in range(h) if any(c is not None for c in rows[y])]
    if not ys:
        return (1, 1, [[None]]), 0, 0
    xs = [x for y in ys for x in range(w) if rows[y][x] is not None]
    x0, x1, y0, y1 = min(xs), max(xs) + 1, ys[0], ys[-1] + 1
    return (x1 - x0, y1 - y0, [r[x0:x1] for r in rows[y0:y1]]), x0 - w // 2, -bottom - (h - y1)


def d1lvl(level):
    """A level JSON (tools/convert_levels.py) -> (width, height, its .d1lvl: the squares' pillars and SOL bytes, as far
    as its last filled square). convert/ makes the town's the same, byte for byte (tools/convert_recipe.py)."""
    sq = level["squares"]
    P, S = sq["pillars"], sq["sol"]
    cells = [(x, y) for y in range(sq["height"]) for x in range(sq["width"]) if P[y][x] >= 0]
    w = max(x for x, _ in cells) + 1
    h = max(y for _, y in cells) + 1
    grid = struct.pack("<%dH" % (w * h), *[P[y][x] if P[y][x] >= 0 else 0xFFFF for y in range(h) for x in range(w)])
    sol = bytes(S[y][x] & 0xFF if P[y][x] >= 0 else 0 for y in range(h) for x in range(w))
    return w, h, b"D1LV" + struct.pack("<3I", 1, w, h) + grid + sol


def tile_sheets(cel, mn, blocks):
    """A tileset's CEL and MIN -> (the pillars' floors, their upper parts), each a one-direction DC6's bytes, Diablo's
    colour numbers kept. convert/ makes the same, byte for byte (tools/convert_recipe.py)."""
    rend = d1gfx.PillarRenderer(cel, mn, blocks)
    floors, uppers, foffs, uoffs = [], [], [], []
    for i in range(len(rend.pillars)):
        h, img = rend.pillar(i)
        f, ox, oy = crop(img[h - 32:], 64, 32, 0)
        floors.append(f)
        foffs.append((ox, oy))
        u, ox, oy = crop(img[:h - 32], 64, h - 32, 32)
        uppers.append(u)
        uoffs.append((ox, oy))
    sheets = []
    for frames, offs in ((floors, foffs), (uppers, uoffs)):
        it = iter(offs)
        sheets.append(dc6.write([frames], lambda w, h: next(it)))
    return sheets[0], sheets[1], len(rend.pillars)


def tileset_dc6(levels, tileset, out):
    tdir = os.path.join(levels, tileset)
    cel = open(os.path.join(tdir, tileset + ".cel"), "rb").read()
    mn = open(os.path.join(tdir, tileset + ".min"), "rb").read()
    blocks = json.load(open(os.path.join(tdir, "tileset.json")))["pillar_blocks"]
    floor, upper, n = tile_sheets(cel, mn, blocks)
    os.makedirs(os.path.join(out, "data", "global", "darkening", "tiles"), exist_ok=True)
    for name, data in (("floor", floor), ("upper", upper)):
        open(os.path.join(out, "data", "global", "darkening", "tiles", "%s_%s.dc6" % (tileset, name)), "wb").write(data)
    return n


# Diablo's arches (its dSpecial and pSpecialCels): the part of a doorway, an arcade or, in the town, a tree or a roof
# that is nearer than whoever stands on its square, drawn after him. Each tileset's cel file (diablo.cpp LoadLvlGFX: the
# caves, hell and the hive have none) and where its pieces stand: a piece (dPiece, from 1), the arch's square from that
# piece's, the cel's frame (from 1). From devilution's drlg_l1.cpp DRLG_InitL1Vals and DRLG_InitL5Vals, drlg_l2.cpp
# DRLG_InitL2Vals (its doorways' second pass last, as they win), town.cpp T_Pass3, and objects.cpp for the pieces an
# opened door's square takes (OperateL1LDoor's 408 and 393, OperateL1RDoor's 395; the crypt's 206 and 209). A closed
# door's square keeps its open arch in Diablo until the level is loaded again; here it goes with the door.
ARCHES = {
    "l1": [(12, 0, 0, 1), (11, 0, 0, 2), (71, 0, 0, 1), (259, 0, 0, 5), (249, 0, 0, 2), (325, 0, 0, 2), (321, 0, 0, 1),
           (255, 0, 0, 4), (211, 0, 0, 1), (344, 0, 0, 2), (341, 0, 0, 1), (331, 0, 0, 2), (418, 0, 0, 1),
           (421, 0, 0, 2), (408, 0, 0, 7), (393, 0, 0, 7), (395, 0, 0, 8)],
    "l2": [(541, 0, 0, 5), (178, 0, 0, 5), (551, 0, 0, 5), (542, 0, 0, 6), (553, 0, 0, 6), (13, 0, 0, 5),
           (17, 0, 0, 6), (132, 0, 1, 2), (132, 0, 2, 1), (135, 1, 0, 3), (139, 1, 0, 3), (135, 2, 0, 4),
           (139, 2, 0, 4)],
    "l5": [(77, 0, 0, 1), (80, 0, 0, 2), (206, 0, 0, 1), (209, 0, 0, 2)],
    "town": [(360, 0, 0, 1), (358, 0, 0, 2), (129, 0, 0, 6), (130, 0, 0, 7), (128, 0, 0, 8), (117, 0, 0, 9),
             (157, 0, 0, 10), (158, 0, 0, 11), (156, 0, 0, 12), (162, 0, 0, 13), (160, 0, 0, 14), (214, 0, 0, 15),
             (212, 0, 0, 16), (217, 0, 0, 17), (216, 0, 0, 18)],
}
SHADES = {"l1": "diablo", "l2": "diablo", "l3": "diablo", "l4": "hell"}
ARCH_CEL = {"l1": "l1s", "l2": "l2s", "l5": "l5s", "town": "towns"}


def cel_rows(frame, w):
    """A run-length cel frame's rows, top first: a byte under 0x80 is that many pixels, another 256 less it clear."""
    q = 10 if len(frame) > 10 and struct.unpack_from("<H", frame)[0] == 10 else 0   # its offsets every 32 rows
    rows, row = [], []
    while q < len(frame):
        n = frame[q]
        q += 1
        if n < 0x80:
            row += frame[q:q + n]
            q += n
        else:
            row += [None] * (256 - n)
        if len(row) >= w:
            if len(row) > w:
                raise ValueError("a cel row of %d pixels, not %d" % (len(row), w))
            rows.append(row)
            row = []
    if row:
        raise ValueError("a cel row of %d pixels, not %d" % (len(row), w))
    return rows[::-1]


def arches_dc6(levels, tileset, out):
    """Writes a tileset's arches as a cel file the engine draws as it does the pillars (Iblis-Engine 0424), and gives
    the place's "arches" for the manifest, or None when the tileset has none or its cel isn't among the art."""
    path = os.path.join(levels, tileset, ARCH_CEL.get(tileset, "-") + ".cel")
    if tileset not in ARCHES or not os.path.exists(path):
        return None
    frames, offs = [], []
    for data in d1gfx.cel_frames(open(path, "rb").read()):
        rows = cel_rows(data, 64)
        f, ox, oy = crop(rows, 64, len(rows), 0)   # its bottom on its square's bottom corner, as a pillar's
        frames.append(f)
        offs.append((ox, oy))
    it = iter(offs)
    os.makedirs(os.path.join(out, "data", "global", "darkening", "tiles"), exist_ok=True)
    open(os.path.join(out, "data", "global", "darkening", "tiles", "%s_arch.dc6" % tileset), "wb").write(
        dc6.write([frames], lambda w, h: next(it)))
    return {"cels": "data\\global\\darkening\\tiles\\%s_arch" % tileset,
            "at": [[piece - 1, x, y, frame - 1] for piece, x, y, frame in ARCHES[tileset]]}


def write_ds1(path, w_tiles, h_tiles, dark=False):
    w, h = w_tiles + 1, h_tiles + 1
    head = struct.pack("<8i", 18, w - 1, h - 1, 0, 0, 0, 1, 1)   # version, size, act, tag type, files, walls, floors
    empty = b"\0" * (4 * w * h)
    # every cell a floor (Diablo II builds a preset's rooms where it has floors): the level type's main 5, sub 0
    # (Tristram's grass, the cell value its own map uses most), under the pillars, which cover it
    # (dark: the cells there and hidden, bit 31, so that where the pillars leave a gap there is nothing: Horazon's Sanctum,
    # the cave mouths in Forest's Edge and the chamber on level 12)
    floor = struct.pack("<I", 0x805000C2 if dark else 0x5000C2) * (w * h)
    body = empty + empty + floor + empty                                     # wall, orientation, floor, shadow
    os.makedirs(os.path.dirname(path), exist_ok=True)
    open(path, "wb").write(head + body + struct.pack("<2i", 0, 0))          # no objects, no paths


def main(levels, out, d2_pal, leave_out=(), cut=()):
    """-> (levels rows, lvlprest rows, places)."""
    level_rows, preset_rows, places, done = [], [], [], {}
    for name, (lj, tileset, pal, row_name, shown, way_from, town, inside, cycle) in LEVELS_DONE.items():
        if name in leave_out:
            continue
        table = remap_table(os.path.join(levels, pal), d2_pal)
        if tileset not in done:
            done[tileset] = tileset_dc6(levels, tileset, out)
        level = json.load(open(os.path.join(levels, lj)))
        w, h, made = d1lvl(level)
        os.makedirs(os.path.join(out, "data", "global", "darkening", "levels"), exist_ok=True)
        open(os.path.join(out, "data", "global", "darkening", "levels", name + ".d1lvl"), "wb").write(made)
        open(os.path.join(out, "data", "global", "darkening", "levels", name + ".d1pal"), "wb").write(
            open(os.path.join(levels, pal), "rb").read(768) + bytes(table))
        tiles_w, tiles_h = -(-2 * w // 5), -(-2 * h // 5)
        write_ds1(os.path.join(out, "data", "global", "tiles", "darkening", name + ".ds1"), tiles_w, tiles_h)
        row = dict(LEVEL_FIELDS)
        row.update({"Name": row_name, "Id": "", **place_offset(len(level_rows)), "SizeX": tiles_w,
                    "SizeY": tiles_h, "SizeX(N)": tiles_w, "SizeY(N)": tiles_h, "SizeX(H)": tiles_w,
                    "SizeY(H)": tiles_h, "LevelName": shown, "LevelWarp": shown, "IsInside": int(inside),
                    # no rain under a roof: Diablo has no weather, and Diablo II rains only outdoors (owner, 2026-12-08)
                    "Rain": 0 if inside else 1, **(DARK if inside else {})})
        level_rows.append(row)
        preset_rows.append({"Name": row_name, "Def": "", "LevelId": row_name, "Populate": 0, "Logicals": 0,
                            "Outdoors": 1, "Animate": 0, "KillEdge": 0, "FillBlanks": 0, "SizeX": 0, "SizeY": 0,
                            "AutoMap": 0, "Scan": 0, "Pops": 0, "PopPad": 0, "Files": 1,
                            "File1": "Darkening\\%s.ds1" % name, "File2": 0, "File3": 0, "File4": 0,
                            "File5": 0, "File6": 0, "Dt1Mask": 63, "Expansion": 0})   # the level type's tiles, as Tristram's
        place = {"level": row_name, "from": way_from, "way": "portal", "town": town,
                       "d1": {"map": "data\\global\\darkening\\levels\\%s.d1lvl" % name,
                              "palette": "data\\global\\darkening\\levels\\%s.d1pal" % name,
                              "cycle": cycle,
                              "floors": "data\\global\\darkening\\tiles\\%s_floor" % tileset,
                              "pillars": "data\\global\\darkening\\tiles\\%s_upper" % tileset}}
        if tileset in MUSIC:
            place["soundEnviron"] = sound_environ(tileset)
        if town:
            # Old Tristram's map: DevilutionX's town map in Diablo's shapes (owner, 2026-12-15: "the auto map in Tristram
            # needs to be d1 auto map"; native/src/darkening_native.cpp AutomapTown)
            place["d1"]["automap"] = "darkening.automap"
        # the squares a quest swaps in (Iblis-Engine 0147): the town's warps, Hive and Crypt open (tools/convert_levels.py)
        if level.get("square_sets"):
            place["squareSets"] = level["square_sets"]
        elif town:
            # a town converted before tools/convert_levels.py had Hellfire's town tiles and the open looks: its
            # warps, Hive and Crypt would never open to the eye (seen 2026-12-13: the Crypt stayed shut)
            print("WARNING: %s has no square_sets: convert it again with tools/convert_levels.py (Hellfire's town "
                  "tiles, the warps', Hive's and Crypt's open looks)" % name)
        arches = arches_dc6(levels, tileset, out)
        if arches:
            place["d1"]["arches"] = arches
        places.append(place)
        print("%s: %d x %d squares (%d x %d tiles), tileset %s with %d pillars" % (name, w, h, tiles_w, tiles_h,
                                                                                   tileset, done[tileset]))
    dungeons(levels, out, d2_pal, done, level_rows, preset_rows, places, cut)
    # Diablo has no run: every player walks, in its dungeons (owner, 2026-12-10; Iblis-Engine 0315 "walkOnly") and, since
    # the owner on 2026-12-14 ("Characters move too fast in tristram. The characters should always use their town walk
    # animation in town even when running"), in its town too, with the town walk
    # and every player moves in Diablo's eight directions there, town and dungeons, as Diablo's players step from square to
    # square (owner, 2026-12-14; Iblis-Engine 0363 "eightWays"), each step one square in 400 ms whatever its direction,
    # as Diablo's (devilution PWVel and the town's velocities, 8 ticks at 20 a second; Iblis-Engine 0366 "walkStep")
    # A town portal from any of Diablo's places leads to Old Tristram, as Diablo's do, and stands on Diablo's first
    # portal square there, 57,40 (devilution portal.cpp WarpDropX/WarpDropY); a player who dies in one comes back in Old
    # Tristram (owner, 2026-12-15: "town portals take me to rogue encampment, it should take you to tristram";
    # Iblis-Engine 0369 "townPortal", "townPortalAt").
    # Running is allowed in Old Tristram again (owner, 2026-12-15: "Let's allow running in tristram also"), as
    # Hellfire's town jog: a square each 200 ms, twice the walk (devilution's jogging_opt), drawn with the town walk
    # (Iblis-Engine 0371 "runStep"); the dungeons stay walk only.
    town = next(place["level"] for place in places if place.get("town"))
    for place in places:
        place["eightWays"] = True
        place["walkOnly"] = not place.get("town")
        place["walkStep"] = 400
        if place.get("town"):
            place["runStep"] = 200
            place["townPortalAt"] = [57, 40]
        # the way in from the Rogue Encampment drawn as Diablo's red portal there, its partner in the place left as
        # Diablo II's (owner, 2026-12-18: "the portal to diablo 1, only on diablo 2s side, to use diablo 1s portal
        # graphics"; Iblis-Engine 0433 "wayInArt"; tools/object_pack.py PORTALS)
        if place.get("from"):
            place["wayInArt"] = "darkening:redportal"
        # the way in stands in an empty corner of the Rogue Encampment, not beside the first player there (owner,
        # 2026-12-18: "Let's move the diablo 1 portal over to an empty corner of the rogue encampment"; Iblis-Engine 0434
        # "wayInAt"). The camp is one of four maps (lvlprest.txt "Act 1 - Town 1": TownN1, TownE1, TownS1, TownW1), the
        # same palisade, 30 by 23 tiles, at a different place in each. The spot is the one farthest from any wall, tent,
        # NPC or object near the palisade's corners (tools/camp_corners.py): in the first three the west corner (the
        # screen's left), 8 tiles in along one wall and 4 along the other, 3.1 to 3.2 tiles clear; in TownW1 the east
        # corner (the screen's right), 3.4 clear. In sub-tiles from the level's corner, a tile's middle being 5 x tile + 2.
        if place.get("from") == "Act 1 - Town":
            place["wayInAt"] = [[112, 97], [132, 127], [112, 182], [147, 97]]
        else:
            place["townPortal"] = town
        # Diablo's chance to hit for its four classes (owner, 2026-12-10; Iblis-Engine 0316, native/src/darkening_spells.cpp)
        place["hitRule"] = "darkening.hit"
        # Diablo's own light tables (owner, 2026-12-16: "the cathedral colors and darkness are off"; Iblis-Engine 0427
        # "light"). Tristram, the Hive and the Crypt keep the even light: the town's days and nights are Diablo II's,
        # and Hellfire's levels fade over distance their own way, which the even light is nearer to.
        shade = SHADES.get(place["d1"]["floors"].rsplit("\\", 1)[1].split("_")[0])
        if shade:
            place["d1"]["light"] = shade
        # Diablo's places drawn larger, the HUD as it is (owner, 2026-12-16: "Scaling is off, let's shift diablo 1
        # everything up to match the size of diablo 1 skeletons to diablo 2 skeletons", "Everything, levels too";
        # Iblis-Engine 0419 "worldZoom"). 125: Diablo showed 480 rows of its world where Diablo II shows 600, so its
        # world now fills the screen as it did in Diablo. Measured at 1:1 before the change, a standing Skeleton was
        # about 72 pixels tall and Diablo II's about 75.
        place["worldZoom"] = 125
    return level_rows, preset_rows, places


def dungeon_names():
    """-> [(levels.txt Name, shown name, set)] for Diablo I's levels 1 to 24, in order."""
    out = []
    for name, shown, tileset, pal, cycle, param, first in DUNGEON_SETS:
        for i in range(4):
            out.append(("Darkening - %s %d" % (shown, i + 1), "%s Level %d" % (shown, i + 1),
                        (name, tileset, pal, cycle, param % (first + i))))
    return out


# Diablo's set level SL_VILEBETRAYER (setmaps.cpp LoadSetMap: Vile2.DUN on the Cathedral's tiles, L1_2.pal), made by
# darkening.dungeon from the param "set:5" (native/src/darkening_native.cpp CreateSetLevel). Its shown name is the
# one Diablo gives its red portal on level 15 (cursor.cpp CheckRportal: "Portal to" "The Unholy Altar")
LAIR = ("Darkening - Lazarus' Lair", "The Unholy Altar", ("lazarus", "l1", "l1/l1_2.pal", [], "set:5"))
# Diablo's set level SL_BONECHAMB (LoadSetMap: Bonecha2.DUN, then Bonecha1.DUN over it, on the Catacombs' tiles, L2_2.pal),
# from the param "set:2"; its name as the automap's quest_level_names gives it. Entered by level 6's exit 3 at the
# quest's square (ForceQuests: "To The Chamber of Bone"), left by its exit 0 at 70,39 ("Back to Level 6")
CHAMBER = ("Darkening - Chamber of Bone", "Chamber of Bone", ("bonechamb", "l2", "l2/l2_2.pal", [], "set:2"))
# Diablo's set level SL_POISONWATER (LoadSetMap: Foulwatr.DUN on the Caves' tiles, L3pfoul.pal, the caves' colours
# turning as palette_update_caves turns them for its DTYPE_CAVES), from "set:4"; its name as quest_level_names gives
# it. Entered by level 2's exit 3, the PWATERIN miniset's stairs ("To A Dark Passage"), left by its exit 0 at 30,83
# Diablo's set level SL_SKELKING (LoadSetMap: SklKng1.DUN, then SklKng2.DUN over it, on the Cathedral's tiles, L1_2.pal),
# from "set:1"; its name as quest_level_names gives it. Entered by level 3's exit 3, the SKngDO piece's stairs ("To
# King Leoric's Tomb"), left by its exit 0 at 82,42
TOMB = ("Darkening - King Leoric's Tomb", "Skeleton King's Lair", ("skelking", "l1", "l1/l1_2.pal", [], "set:1"))
# The Darkening 2's cut quests' levels (rules/darkening/cut_quests.json areas; main's cut): the Lair of the Worms, the cellar of the
# house opposite Pepin's (lair.dun, which the finished game never loads, on the Caves' tiles), from "set:6". Entered by Old
# Tristram's exit 6 at the house's door, both ways closed until Pepin tells of it (native/src/darkening_quests.cpp WormDoor), left by
# its stairs (exit 0, "Up to town")
WORMS = ("Darkening - Lair of the Worms", "Lair of the Worms", ("wormlair", "l3", "l3/l3_1.pal", [[1, 31]], "set:6"))
WORMS_DOOR = {"to": None, "at": [73, 79], "label": "darkening:ui:cut.cellar", "pieces": [218] + list(range(480, 488)), "near": 3}   # the door's wall, and the empty squares its picture stands before
# The Butcher's Old Chamber, from "set:7": Belzebub's cellar (tools/belzebub_maps.py) on the Catacombs' tiles. Entered by level 2's exit 4, a
# red portal in the Butcher's room, opened by a town portal cast there (native/src/darkening_quests.cpp ButcherChamberEvent), left by
# the one back (exit 0)
BUTCHERS = ("Darkening - The Butcher's Chamber", "The Butcher's Chamber", ("butchers", "l2", "l2/l2_2.pal", [], "set:7"))
# Horazon's Sanctum, from "set:8" to "set:10": Belzebub's walkways, Pit and great hall on the Cathedral's tiles. Red portals lead from one to the
# next, each opened in its turn (native/src/darkening_quests.cpp HorazonEvent); the first, level 8's exit 3, on a marked floor
SANCTUM = [("Darkening - Horazon's Sanctum", "Horazon's Sanctum", ("sanctum", "l1", "l1/l1_4.pal", [], "set:8")),
           ("Darkening - Horazon's Pit", "The Pit", ("sanctumpit", "l1", "l1/l1_4.pal", [], "set:9")),
           ("Darkening - Horazon's Great Hall", "Horazon's Great Hall", ("sanctumhall", "l1", "l1/l1_4.pal", [], "set:10"))]
# Lights in the Wood, "set:11" and "set:12": Belzebub's Underground Passage on the Caves' tiles, a cave mouth at each end, and Forest's Edge on
# Tristram's, under his forest's palette. The way down is a crack in the ground across the river in the northwest of town (exit 7, WOOD_CRACK):
# the look of Diablo's own warp to Hell, laid again by the square set "woods" once Gillian has told of the lights
WOODS = [("Darkening - Underground Passage", "Underground Passage", ("passage", "l3", "l3/l3_1.pal", [[1, 31]], "set:11")),
         ("Darkening - Forest's Edge", "Forest's Edge", ("woods", "town", "town/bz_forest.pal", [], "set:12"))]
WOOD_CRACK = {"to": None, "at": [13, 60], "label": "darkening:ui:cut.passage", "pieces": TOWN_WARP_PIECES[2], "near": 8}
WOOD_CRACK_AT = (8, 58)   # its first square; Hell's is at 36, 78, ten squares by two (and two more of plain grass)
# The Island of the Sunless Sea, from "set:13": Belzebub's island on the Caves' tiles, its lava water under Diablo's palette of the cleansed Poisoned
# Water. Entered by the cave mouth in his chamber on level 12 (exit 3), shut until the right stones are touched
SEA = ("Darkening - Island of the Sunless Sea", "Island of the Sunless Sea", ("sunlesssea", "l3", "l3/l3pwater.pal", [[1, 31]], "set:13"))
# the cut quests (tools/engine_pack.py CUT_QUESTS) and their levels, in the order they were built, which their ids keep
# Shadowfang, "set:14": Belzebub's River of Flame on the Caves' tiles under his Hellforge palette, 176 squares each way (native/src/darkening_native.cpp
# DUN_MOST). Entered by a red portal in the room of the lever on level 14 (exit 3), left by the one back (exit 0)
RIVER = ("Darkening - The River of Flame", "River of Flame", ("riverofflame", "l3", "l3/bz_l3hforge.pal", [[1, 31]], "set:14"))
RIVER_SQUARES = 176
# The Fallen Angel, "set:15": Belzebub's Temple of the Damned on Hell's tiles. Entered by a red portal amid the store of barrels on level 15 (exit 4), left by
# the one back (exit 0)
TEMPLE = ("Darkening - The Temple of the Damned", "Temple of the Damned", ("temple", "l4", "l4/l4_4.pal", [], "set:15"))
# Pepin's errand of the demon (docs/CUT_QUESTS.md), "set:16": the sick villager's house, of a map of ours (tools/d1_duns.py HOUSE). Entered by the door of the house
# with the barrel, east of Pepin's (the town's exit 8), shut but while the errand is open; left by the door in its far wall (exit 0)
HOUSE = ("Darkening - The Sick Villager's House", "The Sick Villager's House", ("villagershouse", "l1", "l1/l1_2.pal", [], "set:16"))
HOUSE_DOOR = {"to": None, "at": [75, 68], "label": "darkening:ui:cut.house", "pieces": [218, 1144] + list(range(849, 857)) + list(range(1152, 1157)), "near": 4}   # the door's wall and what its picture stands before
CUT_LEVELS = [("Lair of the Worms", [WORMS]), ("The Butcher's Chamber", [BUTCHERS]), ("Horazon's Sanctum", SANCTUM),
              ("Lights in the Wood", WOODS), ("Island of the Sunless Sea", [SEA]), ("Shadowfang", [RIVER]), ("The Fallen Angel", [TEMPLE]), ("Errands (5)", [HOUSE])]
POISON = ("Darkening - Poisoned Water Supply", "Poisoned Water Supply", ("pwater", "l3", "l3/l3pfoul.pal", [[1, 31]], "set:4"))


def dungeons(levels, out, d2_pal, done, level_rows, preset_rows, places, cut=()):
    """The generated levels: one preset map of Diablo I's 112 x 112 squares for them all, a row and a place each,
    and their exits (up, down) to the levels beside them; Old Tristram's stairs lead to the first."""
    tiles = -(-2 * DUNGEON_SQUARES // 5)
    write_ds1(os.path.join(out, "data", "global", "tiles", "darkening", "dungeon.ds1"), tiles, tiles)
    if cut:
        write_ds1(os.path.join(out, "data", "global", "tiles", "darkening", "dark.ds1"), tiles, tiles, dark=True)
    if "Shadowfang" in cut:
        write_ds1(os.path.join(out, "data", "global", "tiles", "darkening", "river.ds1"), *[-(-2 * RIVER_SQUARES // 5)] * 2, dark=True)
    names = dungeon_names()
    town = next(p for p in places if p["level"] == "Darkening - Old Tristram")
    town["exits"] = ([{"to": names[0][0], "at": TOWN_STAIRS, "label": TRIG + "ForceTownTrig.2",
                       "pieces": pieces(TOWN_DOWN)}]
                     + [{"to": None, "at": at, "label": TRIG + label, "pieces": pieces(lst)}
                        for at, label, lst in zip(TOWN_WARPS, TOWN_WARP_LABELS, TOWN_WARP_PIECES)]
                     + [{"to": None if to in CLOSED_HELLFIRE else to, "at": at, "label": TRIG + label,
                         "pieces": pieces(lst)}
                        for to, at, label, lst in TOWN_HELLFIRE]
                     + ([dict(WORMS_DOOR)] if WORMS[1] in cut else []))
    if "Lights in the Wood" in cut:
        town["exits"][3]["near"] = 8   # Hell's warp and the crack look alike
        town["exits"].append(dict(WOOD_CRACK, pieces=pieces(WOOD_CRACK["pieces"])))   # exit 7, after the cellar's 6
        assert len(town["exits"]) == 8
        town["squareSets"] = dict(town["squareSets"], woods=[[x - 36 + WOOD_CRACK_AT[0], y - 78 + WOOD_CRACK_AT[1], p, sol]
                                                             for x, y, p, sol in town["squareSets"]["hell"] if x < 46])
    if "Errands (5)" in cut:
        town["exits"].append(dict(HOUSE_DOOR))
        assert len(town["exits"]) == 9   # exit 8 (native/src/errands.h ErrandHouse)
    town["populate"] = "darkening.town"   # its people (native/src/darkening_quests.cpp PlaceTown)
    for n, (row_name, shown, (name, tileset, pal, cycle, param)) in enumerate(names + [LAIR, CHAMBER, POISON, TOMB] + [c for quest, lvls in CUT_LEVELS if quest in cut for c in lvls]):
        if tileset not in done:
            done[tileset] = tileset_dc6(levels, tileset, out)
        variants = PALETTE_VARIANTS.get(tileset) if not param.startswith("set:") else None
        pal_names = []
        for k, one in enumerate(variants or [pal]):
            pal_name = "%s.d1pal" % name if not variants else "%s_%d.d1pal" % (name, k + 1)
            pal_path = os.path.join(out, "data", "global", "darkening", "levels", pal_name)
            if not os.path.exists(pal_path):
                open(pal_path, "wb").write(open(os.path.join(levels, one), "rb").read(768)
                                           + bytes(remap_table(os.path.join(levels, one), d2_pal)))
            pal_names.append("data\\global\\darkening\\levels\\%s" % pal_name)
        row = dict(LEVEL_FIELDS)
        across = -(-2 * RIVER_SQUARES // 5) if param == "set:14" else tiles
        row.update({"Name": row_name, "Id": "", **place_offset(len(level_rows)), "SizeX": across,
                    "SizeY": across, "SizeX(N)": across, "SizeY(N)": across, "SizeX(H)": across, "SizeY(H)": across,
                    "LevelName": shown, "LevelWarp": shown, "IsInside": 1, "Rain": 0, **(MOONLIT if param == "set:12" else DARK)})
        level_rows.append(row)
        preset_rows.append({"Name": row_name, "Def": "", "LevelId": row_name, "Populate": 0, "Logicals": 0,
                            "Outdoors": 1, "Animate": 0, "KillEdge": 0, "FillBlanks": 0, "SizeX": 0, "SizeY": 0,
                            "AutoMap": 0, "Scan": 0, "Pops": 0, "PopPad": 0, "Files": 1,
                            "File1": "Darkening\\river.ds1" if param == "set:14" else "Darkening\\dark.ds1" if param in ("set:8", "set:10", "set:12") or (param == "diablo:12" and SEA[1] in cut) else "Darkening\\dungeon.ds1", "File2": 0, "File3": 0, "File4": 0,
                            "File5": 0, "File6": 0, "Dt1Mask": 63, "Expansion": 0})
        # exit 0 up, 1 down, 2 up to town (darkening.dungeon's order); "to": null is a closed exit; the first of each four: up to Tristram from the
        # Cathedral, the others' first up to the set before; Hellfire's two are entered by Old Tristram's exits 4
        # and 5, their way up to town (exit 2) the other end (2026-12-08: no longer red portals)
        level = n + 1
        if param == "set:1":
            # King Leoric's Tomb: its stairs back to level 3 (exit 0)
            exits = [{"to": names[2][0], "label": TRIG + "back", "labelValue": 3}]
        elif param == "set:4":
            # the Poisoned Water Supply: its stairs back to level 2 (exit 0)
            exits = [{"to": names[1][0], "label": TRIG + "back", "labelValue": 2}]
        elif param == "set:6":
            exits = [{"to": None, "label": TRIG + "ForceL3Trig.4", "pieces": pieces(STAIR_PIECES["l3"][0])}]
        elif param == "set:11":
            mouth = pieces(STAIR_PIECES["l3"][1])
            exits = [{"to": None, "label": TRIG + "ForceL3Trig.4", "pieces": mouth, "near": 8, "reach": 2},
                     {"to": None, "label": "darkening:ui:cut.woods", "pieces": mouth, "near": 8, "reach": 2}]
        elif param == "set:13":
            exits = [{"to": None, "label": TRIG + "back", "labelValue": 12, "pieces": pieces(STAIR_PIECES["l3"][0])}]
        elif param == "set:12":
            exits = [{"to": None, "label": "darkening:ui:cut.passage", "pieces": pieces(TOWN_WARP_PIECES[1])}]
        elif param == "set:16":
            exits = [{"to": None, "label": "darkening:ui:cut.out", "pieces": [30, 32, 35, 39, 44, 45], "near": 4}]   # the door, and the earth behind that its picture stands before
        elif param in ("set:7", "set:10", "set:14", "set:15"):
            exits = [{"to": None, "as": "portal"}]
        elif param in ("set:8", "set:9"):
            exits = [{"to": None, "as": "portal"}, {"to": None, "as": "portal"}]
        elif param == "set:2":
            # the Chamber of Bone: its stairs back to level 6 (exit 0)
            exits = [{"to": names[5][0], "label": TRIG + "back", "labelValue": 6}]
        elif param.startswith("set:"):
            # Lazarus's lair: its one way out, the red portal back to level 15 (exit 0)
            exits = [{"to": names[14][0], "as": "portal"}]
        else:
            up = ("Darkening - Old Tristram" if level == 1 else names[n - 1][0]) if level not in (17, 21) else None
            down = names[n + 1][0] if level not in (16, 20, 24) else None
            # exit 2, the way up to town of levels 5, 9 and 13 (and the Hive's and Crypt's first): closed here;
            # darkening.quests opens 5's, 9's and 13's with the town's warp (native/src/darkening_quests.cpp)
            # the Hive's (17) and the Crypt's (21) closed with the town's exits 4 and 5 until their quests open both
            # (CLOSED_HELLFIRE)
            exits = [{"to": up}, {"to": down}, {"to": None}]
            stair_labels(tileset, level, exits)
            if level == 15:
                # exit 1, the way down to Diablo on the open pentagram: closed until darkening.quests opens the
                # pentagram, once Lazarus is dead (native/src/darkening_quests.cpp OpenPentagram)
                exits[1]["to"] = None
                # exit 3: the red portal to Lazarus's lair, at the quest's square (CheckQuests), opened by
                # darkening.quests once Cain has the staff
                exits.append({"to": None, "as": "portal"})
                if "The Fallen Angel" in cut:
                    exits.append({"to": None, "as": "portal"})   # exit 4, the Temple of the Damned's
            if level == 3:
                # exit 3: the stairs to King Leoric's Tomb, the SKngDO piece's (native/src/darkening_native.cpp)
                exits.append({"to": TOMB[0], "label": TRIG + "quest.0"})
            if level == 2:
                # exit 3: the stairs to the Poisoned Water Supply, the PWATERIN miniset's (native/src/darkening_native.cpp)
                exits.append({"to": POISON[0], "label": TRIG + "quest.3"})
                if BUTCHERS[1] in cut:
                    exits.append({"to": None, "as": "portal"})   # exit 4, the Butcher's Old Chamber's
            if level == 8 and "Horazon's Sanctum" in cut:
                exits.append({"to": None, "as": "portal"})   # exit 3, the Sanctum's
            if level == 12 and SEA[1] in cut:
                exits[1]["near"] = 8   # its stairs down and the chamber's cave mouth look alike
                exits.append({"to": None, "label": "darkening:ui:cut.sea", "pieces": pieces(STAIR_PIECES["l3"][1]), "near": 8, "reach": 2})   # reach: pointing at the opening itself
            if level == 14 and "Shadowfang" in cut:
                exits.append({"to": None, "as": "portal"})   # exit 3, the River of Flame's
            if level == 6:
                # exit 3: the stairs to the Chamber of Bone, at the quest's square (DrawSChamber), walled until the
                # Mythical Book opens them (native/src/darkening_native.cpp)
                exits.append({"to": CHAMBER[0], "label": TRIG + "quest.1"})
        place = {"level": row_name, "town": False, "populate": "darkening.monsters",
                 # Diablo's own map in place of Diablo II's automap (native/src/darkening_native.cpp Automap;
                 # Iblis-Engine 0309)
                 "d1": {"generate": "darkening.dungeon", "param": param, "automap": "darkening.automap",
                        "palette": pal_names if len(pal_names) > 1 else pal_names[0], "cycle": cycle,
                        "floors": "data\\global\\darkening\\tiles\\%s_floor" % tileset,
                        "pillars": "data\\global\\darkening\\tiles\\%s_upper" % tileset},
                 "exits": exits, "soundEnviron": sound_environ(tileset)}
        arches = arches_dc6(levels, tileset, out)
        if arches:
            place["d1"]["arches"] = arches
        places.append(place)
    print("dungeons: %d generated levels (Diablo I 1 to 16, Hellfire 17 to 24), Lazarus's lair, the Chamber of Bone, the Poisoned Water Supply and Leoric's tomb on %d x %d tiles"
          % (len(names), tiles, tiles))


if __name__ == "__main__":
    if len(sys.argv) < 5 or sys.argv[3] != "--d2-pal":
        sys.exit(__doc__)
    main(sys.argv[1], sys.argv[2], sys.argv[4])
