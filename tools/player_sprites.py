#!/usr/bin/env python3
"""The four classes as whole-sprite players (Iblis-Engine docs/DARKENING.md, step D2; docs/MODDING.md,
"Whole-sprite classes").

    python tools/player_sprites.py PLRGFX OUT [--d1-pal TOWN.DAT --d2-pal PAL.DAT]

PLRGFX is a pack's converted Diablo I player art (data/global/darkening/art/plrgfx from tools/build.py: one DC6
per Diablo I file, directions already in Diablo II's order). OUT is the engine mod folder. Writes, for each class:

- data/global/chars/<TK>/COF/<TK><mode><wclass>.cof: one layer, the torso, which is the whole figure;
- data/global/chars/<TK>/TR/<TK>TR<armour><mode><wclass>.dc6: the Diablo I frames for that armour, mode and weapon;
- animdata/darkening_classes.txt: frames per direction, speed and the hit frame of every COF.

Diablo I picks a set by armour weight (l, m, h), weapon (n none, s sword, m mace, a axe, b bow, t staff) and shield
(u, d, h: none, sword or mace with a shield). The engine names a whole-sprite class's torso by the armour's weight
(lit, med, hvy; with a shield lis, mes, hvs), and the weapon class comes from the item: the Darkening's swords are
1hs, maces and clubs 1ht, axes 2hs, staves stf, bows bow (engine_pack.py sets those).

Colours: the converter keeps Diablo I's palette indices; Diablo II draws a unit with its act's palette, so each
index is changed to the nearest colour of Diablo II's Act I palette (data/global/palette/act1/pal.dat, the
player's own file) from Diablo I's town palette (the pack's art/pal/levels_towndata_town.dat). Index 0 is never
chosen (Diablo II draws it as a hole in some modes).

Offsets: the converter keeps y relative to the bottom of Diablo I's frame, which Diablo I draws at the bottom corner
of the unit's 64 x 32 floor square; the unit stands at the square's centre, 16 pixels higher, so 16 is added here.

Timing: Diablo I advances a player animation every game tick (20 a second) with a delay of 0, every 2nd with 1,
every 3rd with 2, every 4th with 3 (devilution player.cpp: stand 3, walk, attack, spell and hit 0, block 2, death
1). Diablo II's speed is 256ths of a frame per tick at 25 ticks a second: 20 a second is 204.8, written 205 (one
frame in 1,280 early; every animation restarts long before that). The COF carries the same speed: the game plays
animdata's, but the character screens (D2Win D2Comp.cpp) step a figure by its COF's speed each time they draw it,
and at 256 Diablo's figures ran four to five times too fast there (owner, 2026-12-16: "Character menu animation for
the classes are too fast").
"""
import json
import os
import struct
import sys

CLASSES = {  # name: (token, Diablo I letter, folder)
    "Warrior": ("DW", "w", "warrior"), "Rogue": ("DR", "r", "rogue"),
    "Sorcerer": ("DS", "s", "sorceror"), "Monk": ("DM", "m", "monk"),
}
# devilution PlrGFXAnimLens: 0 stand, 1 attack, 2 walk, 3 block, 4 death, 5 spell, 6 hit, 7 town stand,
# 8 town walk, 9 attack hit frame, 10 spell hit frame
LENS = {"w": [10, 16, 8, 2, 20, 20, 6, 20, 8, 9, 14], "r": [8, 18, 8, 4, 20, 16, 7, 20, 8, 10, 12],
        "s": [8, 16, 8, 6, 20, 12, 8, 20, 8, 12, 8], "m": [8, 16, 8, 3, 20, 18, 6, 20, 8, 12, 13]}
# devilution SetPlrAnims: attack frames and hit frame by weapon, where they differ from the class's own
ATTACK = {
    "w": {"a": (20, 10), "b": (16, 11), "t": (16, 11)},
    "r": {"a": (22, 13), "b": (12, 7), "t": (16, 11)},
    "s": {"n": (20, 12), "u": (16, 9), "b": (20, 16), "a": (24, 16), "t": (16, 12)},
    "m": {"n": (12, 7), "u": (12, 7), "b": (20, 14), "a": (23, 14), "t": (13, 8)},
}
ARMOUR = {"lit": ("l", 0), "med": ("m", 0), "hvy": ("h", 0), "lis": ("l", 1), "mes": ("m", 1), "hvs": ("h", 1)}
WCLASS = {"hth": ("n", "u"), "1hs": ("s", "d"), "1ht": ("m", "h"), "2hs": ("a", None), "stf": ("t", None),
          "bow": ("b", None)}
UNSHIELD = {"u": "n", "d": "s", "h": "m"}


def speed(delay):
    return round(256 * 20 / (delay + 1) / 25)


# Diablo II's player modes: token, Diablo I animation, delay, frame count (index in LENS or None for the file's),
# hit event (9 attack, 10 spell or None)
MODES = [("DT", "dt", 1, 4, None), ("NU", "as", 3, 0, None), ("WL", "aw", 0, 2, None), ("RN", "aw", 0, 2, None),
         ("GH", "ht", 0, 6, None), ("TN", "st", 3, 7, None), ("TW", "wl", 0, 8, None),
         ("A1", "at", 0, 1, 9), ("A2", "at", 0, 1, 9), ("BL", "bl", 2, 3, None), ("SC", "qm", 0, 5, 10),
         ("TH", "at", 0, 1, 9), ("KK", "at", 0, 1, 9), ("S1", "fm", 0, 5, 10), ("S2", "lm", 0, 5, 10),
         ("S3", "qm", 0, 5, 10), ("S4", "at", 0, 1, 9), ("DD", "dt", 0, None, None), ("KB", "ht", 0, 6, None)]
# the Warrior's throw of his shield (Ricochet Shield), in the build of the classes as Diablo II classes: his block, the shield brought up and
# held out, as his mode S3: (class, mode): Diablo I animation, its frames in turn, the frame it leaves him at, delay
# (with None for that last: whether or not he has a shield). And the Rogue thrown back, or leaping back by Fall Back: her walk's step with a foot in the
# air, for Diablo's struck pose, which turns her from what she faces. And the Rogue's Venom Edge: her blade raised as for a blow, held up and lowered, the
# venom on it from the frame named last; and her Fade: a step into the smoke
BASH = {("Warrior", "S3"): ("bl", (0, 1, 1, 1, 1, 0), 3, 1), ("Rogue", "KB"): ("aw", (2, 2, 2, 1, 1, 0), None, 0),
        ("Rogue", "S3"): ("at", (0, 1, 2, 3, 4, 5, 5, 5, 5, 4, 3, 2, 1, 0), None, 0, 7),
        ("Rogue", "S4"): ("aw", (0, 1, 2, 2, 3, 4, 5, 0), None, 0, 4)}
WITH_BASH = False   # tools/engine_pack.py --classes diablo2
RUN_SPEED = 307  # Diablo I has no run: the walk, half again as fast


def read_dc6(path):
    data = open(path, "rb").read()
    nd, nf = struct.unpack_from("<2i", data, 16)
    ptrs = struct.unpack_from("<%dI" % (nd * nf), data, 24)
    blocks = []
    for p in ptrs:
        ln = struct.unpack_from("<i", data, p + 28)[0]
        blocks.append(bytearray(data[p:p + 32 + ln + 3]))
    return nd, nf, blocks


def write_dc6(path, nd, frames):
    """frames: per direction, a list of blocks (each a frame's header, rows and terminator)."""
    nf = len(frames[0])
    head = struct.pack("<3i", 6, 1, 0) + b"\xee" * 4 + struct.pack("<2i", nd, nf)
    flat = [b for d in frames for b in d]
    pos = len(head) + 4 * len(flat)
    ptrs = []
    for b in flat:
        ptrs.append(pos)
        pos += len(b)
    with open(path, "wb") as f:
        f.write(head + struct.pack("<%dI" % len(ptrs), *ptrs) + b"".join(flat))


def remap_table(d1_pal, d2_pal):
    a, b = open(d1_pal, "rb").read(768), open(d2_pal, "rb").read(768)
    d1 = [tuple(a[i * 3:i * 3 + 3]) for i in range(256)]
    d2 = [tuple(b[i * 3:i * 3 + 3]) for i in range(256)]
    return bytes(min(range(1, 256), key=lambda j: sum((x - y) ** 2 for x, y in zip(c, d2[j]))) for c in d1)


def remap_block(blk, table):
    """Changes the pixel bytes of a frame block (its rows' runs) through table."""
    ln = struct.unpack_from("<i", blk, 28)[0]
    q, end = 32, 32 + ln
    while q < end:
        b = blk[q]
        q += 1
        if b == 0x80 or b & 0x80:
            continue
        blk[q:q + b] = bytes(table[x] for x in blk[q:q + b])
        q += b


def box(frames):
    l = r = t = b = 0
    for d in frames:
        for blk in d:
            w, h, ox, oy = struct.unpack_from("<4i", blk, 4)
            l, r, t, b = min(l, ox), max(r, ox + w), min(t, oy - h), max(b, oy)
    return l, r, t, b


def write_cof(path, wclass, nf, events, bounds, anim_speed):
    l, r, t, b = bounds
    out = struct.pack("<4B", 1, nf, 8, 20) + struct.pack("<I", 0) + struct.pack("<4i", l, r, t, b)
    out += struct.pack("<I", anim_speed)
    out += struct.pack("<5B", 1, 0, 1, 0, 0) + wclass.encode() + b"\0"   # torso, no shadow (Diablo I draws its own), selectable
    out += bytes(events)
    out += bytes([1]) * (8 * nf)                                         # draw order: the torso
    open(path, "wb").write(out)


def main():
    args = sys.argv[1:]
    table = None
    if "--d1-pal" in args:
        i, j = args.index("--d1-pal"), args.index("--d2-pal")
        table = remap_table(args[i + 1], args[j + 1])
        args = [x for k, x in enumerate(args) if k not in (i, i + 1, j, j + 1)]
    if len(args) != 2:
        sys.exit(__doc__)
    src, out = args
    records, written, report = [], 0, []
    for name, (tk, c, folder) in CLASSES.items():
        lens = LENS[c]
        missing = set()
        jobs = []   # (mode, wclass, armour, Diablo I file, frames, hit frame, speed)
        for armour, (a, shield) in ARMOUR.items():
            for wclass, (wn, ws) in WCLASS.items():
                w = ws if shield else wn
                if w is None:
                    continue
                for mode, anim, delay, len_ix, hit in MODES:
                    bash = BASH.get((name, mode)) if WITH_BASH else None
                    if bash:   # as it leaves him he is drawn without it (Iblis-Engine 0613): standing
                        anim, delay = bash[0] if shield or bash[2] is None else "as", bash[3]
                    if mode in ("DT", "DD") and wclass != "hth":   # the engine asks with the base weapon class
                        continue
                    # the Diablo I file: this set, else the same without the shield, else bare-handed; a block
                    # without a shield is the get-hit
                    path = None
                    for ww, aa in ((w, anim), (UNSHIELD.get(w, w), anim), ("n", anim), (w, "ht")):
                        p = os.path.join(src, folder, c + a + ww, c + a + ww + aa + ".dc6")
                        if os.path.exists(p):
                            path = p
                            break
                    if not path:
                        missing.add("%s%s%s%s" % (c, a, w, anim))
                        continue
                    nf = struct.unpack_from("<i", open(path, "rb").read(24), 20)[0]
                    n = nf
                    if len_ix is not None:
                        n = lens[len_ix]
                        if len_ix == 1 and w in ATTACK[c]:
                            n = ATTACK[c][w][0]
                        n = min(n, nf)
                    if mode == "DD":
                        n = 1
                    if bash:
                        jobs.append((mode, wclass, armour, path, len(bash[1]), bash[4] if len(bash) > 4 else bash[2], speed(delay)))
                        continue
                    f = None
                    if hit:
                        f = lens[hit]
                        if hit == 9 and w in ATTACK[c]:
                            f = ATTACK[c][w][1]
                        f = min(f, n)
                    jobs.append((mode, wclass, armour, path, n, f, RUN_SPEED if mode == "RN" else speed(delay)))
        # one COF and animdata record per mode and weapon class: the longest set's length (a shorter one holds
        # its last frame), the hit frame and box of the set without a shield (the first listed)
        cofs = {}
        for mode, wc, armour, path, n, f, spd in jobs:
            o = cofs.setdefault((mode, wc), {"n": 0, "hit": f, "speed": spd, "box": (0, 0, 0, 0)})
            if o["n"] and o["n"] != n:
                report.append("%s %s%s: %s %d frames, padded to %d" % (name, mode, wc, armour, min(n, o["n"]), max(n, o["n"])))
            o["n"] = max(o["n"], n)
        for mode, wc, armour, path, n, f, spd in jobs:
            o = cofs[(mode, wc)]
            nd, nf, blocks = read_dc6(path)
            frames = [blocks[d * nf:(d + 1) * nf] for d in range(nd)]
            if mode == "DD":
                frames = [[d[nf - 1]] for d in frames]
            elif WITH_BASH and (name, mode) in BASH:
                frames = [[d[k if path.endswith(BASH[(name, mode)][0] + ".dc6") else 0] for k in BASH[(name, mode)][1]] for d in frames]
                frames = [d + [d[-1]] * (o["n"] - n) for d in frames]
            else:
                frames = [d[:n] + [d[n - 1]] * (o["n"] - n) for d in frames]
            frames = [[bytearray(b) for b in d] for d in frames]
            for d in frames:
                for blk in d:
                    oy = struct.unpack_from("<i", blk, 16)[0]
                    struct.pack_into("<i", blk, 16, oy + 16)
                    if table:
                        remap_block(blk, table)
            bx = box(frames)
            o["box"] = (min(o["box"][0], bx[0]), max(o["box"][1], bx[1]), min(o["box"][2], bx[2]), max(o["box"][3], bx[3]))
            dc6 = os.path.join(out, "data", "global", "chars", tk, "TR", "%sTR%s%s%s.dc6" % (tk, armour, mode, wc))
            os.makedirs(os.path.dirname(dc6), exist_ok=True)
            write_dc6(dc6, nd, frames)
            written += 1
        for (mode, wc), o in sorted(cofs.items()):
            events = [0] * o["n"]
            if o["hit"]:
                events[o["hit"] - 1] = 1
            cof = os.path.join(out, "data", "global", "chars", tk, "COF", "%s%s%s.cof" % (tk, mode, wc))
            os.makedirs(os.path.dirname(cof), exist_ok=True)
            write_cof(cof, wc, o["n"], events, o["box"], o["speed"])   # the menus play a COF at its own speed
            records.append(["%s%s%s" % (tk, mode, wc), o["n"], o["speed"]] + events)
        if missing:
            report.append("%s: no Diablo I file for %s" % (name, ", ".join(sorted(missing))))
    os.makedirs(os.path.join(out, "animdata"), exist_ok=True)
    with open(os.path.join(out, "animdata", "darkening_classes.txt"), "w", newline="") as f:
        f.write("CofName\tFramesPerDirection\tAnimationSpeed\t" + "\t".join("FrameData%03d" % i for i in range(144)) + "\r\n")
        for r in records:
            f.write("\t".join(str(v) for v in r + [0] * (147 - len(r))) + "\r\n")
    print("%d sprite files, %d COFs" % (written, len(records)))
    for line in report:
        print(line)
    return {n: v[0] for n, v in CLASSES.items()}


if __name__ == "__main__":
    main()
