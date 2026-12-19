#!/usr/bin/env python3
"""The derived art in the converter's recipe (docs/CONVERTER.md, order of work 4): the sprites the pack's own steps
make from the converted ones (tools/player_sprites.py, monster_pack.py, missile_pack.py, object_pack.py, ...), found
by their frames. Used by tools/convert_recipe.py.

Those steps take frames out of the converted DC6 files (tools/convert_sprites.py), raise them by some pixels (Diablo
draws from a square's foot, Diablo II from its centre), change their colours to Diablo II's nearest (a remap table from
one of Diablo's level palettes to Diablo II's Act I palette, the player's own data\\global\\palette\\act1\\pal.dat) and
write them as a new DC6. So each of the pack's other DC6 files is matched, frame by frame, against every converted
sprite's frames: the same size, x offset and runs, the pixels the same through one table for the whole file, the y
offset moved by some amount. A match becomes a "dc6map" line: its inputs (the sprites, then the two palettes when it
remaps), and the settings:

  sprites=N        how many inputs are sprites; width.I, dx.I, dy.I their rules/art_fix.json corrections
  remap=1          the colours go through the table from the input after the sprites (Diablo's palette, red, green,
                   blue) to the last (Diablo II's pal.dat, blue, green, red), each colour to its nearest, 0 never
                   chosen; remap=2 the same with the two read in the same byte order (as tools/player_sprites.py does
                   with a pal.dat of Diablo's colours)
  tint=gold|blue|red  before the table, Diablo's greys (240 up) made its gold, blue or red, as tools/engine_pack.py
                   colours the small font (devilution control.cpp PrintChar)
  reverse=1        then each direction's frame list turned round (tools/monster_fades.py: a fade-in played back)
  lift=K           K added to every frame's y offset
  fit=N            then every frame wider than N loses its transparent edge columns, then as many more from both sides
                   (tools/missile_pack.py's fit_frames: Diablo's widest explosions), and the whole written again
  cut=K            then the pixels Diablo's later floors cover taken away, the square's corner K pixels below
                   (tools/object_pack.py's cut_floor: the objects)
  map=...          the directions, '/'-separated, each the frames, ','-separated: B (the input's frame B, counting
                   direction by direction) or I.B (input I's); A-B a run of them; @K after one, its own lift

A file that doesn't match so may be the frames set on a larger canvas (tools/translate_items.py's full_picture: the
inventory pictures at Diablo's full size, in 28-pixel squares): each frame cropped to its pixels is a converted
sprite's frame, as convert_sprites.py crops and encodes them. That is a "dc6pad" line, with the same inputs and
settings but, in place of map and lift:

  pad=...          the directions, '/'-separated, each the frames, ','-separated: I.B:W:H:X:Y:OX:OY, input I's frame
                   B on a W x H canvas with its top left corner at X, Y, written at offset OX, OY

Frames no converted sprite gives either way (redrawn or cut ones: the objects' floors, the missiles fitted to their
size) are left in the pack for now, and listed.
"""
import collections
import hashlib
import os
import struct

import dc6


def blocks(data):
    """A DC6 -> (directions, frames, [per frame: (flip, w, h, ox, oy, rows, terminator)], direction-major)"""
    nd, nf = struct.unpack_from("<2i", data, 16)
    ptrs = struct.unpack_from("<%dI" % (nd * nf), data, 24)
    out = []
    for p in ptrs:
        flip, w, h, ox, oy, _, _, ln = struct.unpack_from("<8i", data, p)
        out.append((flip, w, h, ox, oy, data[p + 32:p + 32 + ln], data[p + 32 + ln:p + 35 + ln]))
    return nd, nf, out


def split(rows):
    """A frame's rows -> (their runs with the pixels zeroed, the pixels alone)"""
    shape, pixels = bytearray(rows), bytearray()
    q = 0
    while q < len(rows):
        b = rows[q]
        q += 1
        if b & 0x80:
            continue
        pixels += rows[q:q + b]
        shape[q:q + b] = bytes(len(rows[q:q + b]))
        q += b
    return bytes(shape), bytes(pixels)


def remap_table(d1_rgb, d2_bgr, same_order=False):
    """tools/d1_levels.py's remap_table (same_order: tools/player_sprites.py's, both read as stored)"""
    d1 = [tuple(d1_rgb[i * 3:i * 3 + 3]) for i in range(256)]
    if same_order:
        d2 = [tuple(d2_bgr[i * 3:i * 3 + 3]) for i in range(256)]
    else:
        d2 = [(d2_bgr[i * 3 + 2], d2_bgr[i * 3 + 1], d2_bgr[i * 3]) for i in range(256)]
    return bytes(min(range(1, 256), key=lambda j: sum((x - y) ** 2 for x, y in zip(c, d2[j]))) for c in d1)


def assemble(inputs, table, lift, dirs, cut=None):
    """tools/player_sprites.py's write_dc6 over chosen frames. inputs: parsed sprites (blocks()); dirs: per direction
    a list of (input, frame, lift or None)."""
    nd, nf = len(dirs), len(dirs[0])
    head = struct.pack("<3i", 6, 1, 0) + b"\xee" * 4 + struct.pack("<2i", nd, nf)
    flat = []
    for d in dirs:
        for i, b, own in d:
            flip, w, h, ox, oy, rows, term = inputs[i][2][b]
            if cut is not None:
                import object_pack
                blk = object_pack.cut_floor(bytearray(struct.pack("<8i", flip, w, h, ox, oy + (lift if own is None else own),
                                                                  0, 0, len(rows)) + rows + term), cut)
                rows = bytes(blk[32:-3])
            if table is not None:
                shape, pixels = split(rows)
                rows = bytearray(rows)
                q, k = 0, 0
                while q < len(rows):
                    c = rows[q]
                    q += 1
                    if c & 0x80:
                        continue
                    n = len(rows[q:q + c])
                    rows[q:q + n] = pixels[k:k + n].translate(table)
                    k += n
                    q += c
                rows = bytes(rows)
            flat.append(struct.pack("<8i", flip, w, h, ox, oy + (lift if own is None else own), 0, 0, len(rows)) + rows + term)
    pos = len(head) + 4 * len(flat)
    ptrs = []
    for b in flat:
        ptrs.append(pos)
        pos += len(b)
    return head + struct.pack("<%dI" % len(ptrs), *ptrs) + b"".join(flat)


def fit(data, most):
    """tools/missile_pack.py's fit_frames, on bytes: written again whether or not a frame changed"""
    out_dirs = []
    for frames in dc6.read(data):
        out = []
        for w, h, rows, ox, oy in frames:
            if w > most:
                used = [x for x in range(w) if any(r[x] is not None for r in rows)]
                left, right = (used[0], used[-1] + 1) if used else (0, 1)
                if right - left > most:
                    cut = right - left - most
                    left += cut // 2
                    right -= cut - cut // 2
                rows = [r[left:right] for r in rows]
                w, ox = right - left, ox + left
            out.append((w, h, rows, ox, oy))
        out_dirs.append(out)
    return dc6.write(out_dirs)


def encode_map(dirs):
    out = []
    for d in dirs:
        items, j = [], 0
        while j < len(d):
            i, b, own = d[j]
            k = j
            while k + 1 < len(d) and d[k + 1][0] == i and d[k + 1][1] == d[k][1] + 1 and d[k + 1][2] is None and own is None:
                k += 1
            one = (str(b) if i == 0 else "%d.%d" % (i, b))
            if k > j:
                one += "-%d" % d[k][1]
            if own is not None:
                one += "@%d" % own
            items.append(one)
            j = k + 1
        out.append(",".join(items))
    return "/".join(out)


class Index:
    """Every converted sprite's frames, by their shape"""

    def __init__(self):
        self.sprites = []          # (archive name, file, settings, parsed)
        self.by_shape = collections.defaultdict(lambda: collections.defaultdict(list))
        self.by_size = collections.defaultdict(lambda: collections.defaultdict(list))   # (w, h, shape): any offset
        self.by_box = collections.defaultdict(lambda: collections.defaultdict(list))    # (flip, w, h, ox, term)

    def add(self, archive, name, settings, data):
        s = len(self.sprites)
        parsed = blocks(data)
        self.sprites.append((archive, name, settings, parsed))
        for b, (flip, w, h, ox, oy, rows, term) in enumerate(parsed[2]):
            shape, _ = split(rows)
            self.by_shape[(flip, w, h, ox, term, hashlib.md5(shape).digest())][s].append(b)
            self.by_box[(flip, w, h, ox, term)][s].append(b)
            if not flip:
                self.by_size[(w, h, hashlib.md5(shape).digest())][s].append(b)


def match(index, data, tables, most=256, fitting=False):
    """A pack DC6 -> (sprites used, table number (0: none), lift, dirs) or None. tables: [(label, table)], 0 = none."""
    nd, nf, out = blocks(data)
    if len(out) != nd * nf:
        return None
    cands = []
    wide = []   # frames cut to fit (fit): the frames of the sprites the others come from
    for k, (flip, w, h, ox, oy, rows, term) in enumerate(out):
        shape, pixels = split(rows)
        c = index.by_shape.get((flip, w, h, ox, term, hashlib.md5(shape).digest()))
        if not c:
            if w != most or not fitting:
                return None
            wide.append(k)
            c = {}
        cands.append((c, pixels, oy))
    count = collections.Counter(s for c, _, _ in cands for s in c)
    order = [s for s, _ in count.most_common()]
    for k in wide:
        flip, w, h, ox, oy, rows, term = out[k]
        c = collections.defaultdict(list)
        for s in order:
            for b, src in enumerate(index.sprites[s][3][2]):
                if src[0] == flip and src[2] == h and src[1] > most and src[6] == term:
                    c[s].append(b)
        cands[k] = (c, None, oy, out[k])
    for t, (label, table) in enumerate(tables):
        chosen = []
        for cand in cands:
            c, pixels, oy = cand[:3]
            got = None
            for s in order:
                for b in c.get(s, ()):
                    src = index.sprites[s][3][2][b]
                    if pixels is None:   # a frame cut to fit: compare it fitted
                        lift = oy - src[4]
                        one = assemble([index.sprites[s][3]], table, lift, [[(0, b, None)]])
                        if blocks(fit(one, most))[2][0][1:] == cand[3][1:]:
                            got = (s, b, lift)
                            break
                        continue
                    p = split(src[5])[1]
                    if (p if table is None else p.translate(table)) == pixels:
                        got = (s, b, oy - src[4])
                        break
                if got:
                    break
            if not got:
                break
            chosen.append(got)
        if len(chosen) != len(cands):
            continue
        lift = collections.Counter(x[2] for x in chosen).most_common(1)[0][0]
        used = []
        for s, _, _ in chosen:
            if s not in used:
                used.append(s)
        dirs = [[(used.index(s), b, None if k == lift else k) for s, b, k in chosen[d * nf:(d + 1) * nf]]
                for d in range(nd)]
        made = assemble([index.sprites[s][3] for s in used], table, lift, dirs)
        if wide:
            made = fit(made, most)
        if made != data:
            continue
        return used, t, lift, dirs
    return None


def decode_rows(w, h, rows):
    """A frame's encoded rows (bottom first, flip 0) -> rows top first, entries a colour or None"""
    out = [[None] * w for _ in range(h)]
    y, x, q = h - 1, 0, 0
    while q < len(rows) and y >= 0:
        b = rows[q]
        q += 1
        if b == 0x80:
            y -= 1
            x = 0
        elif b & 0x80:
            x += b & 0x7F
        else:
            out[y][x:x + b] = list(rows[q:q + b])
            q += b
            x += b
    return out


def pad_frames(inputs, table, dirs):
    """dirs: per direction, (input, frame, W, H, X, Y, OX, OY) -> the DC6 dc6.write makes of them"""
    made = []
    for d in dirs:
        row = []
        for i, b, fw, fh, x0, y0, ox, oy in d:
            _, w, h, _, _, rows, _ = inputs[i][2][b]
            src = decode_rows(w, h, rows)
            out = [[None] * fw for _ in range(fh)]
            for y in range(h):
                out[y0 + y][x0:x0 + w] = [c if c is None or table is None else table[c] for c in src[y]]
            row.append((fw, fh, out, ox, oy))
        made.append(row)
    return dc6.write(made)


def encode_pad(dirs):
    return "/".join(",".join("%d.%d:%d:%d:%d:%d:%d:%d" % f for f in d) for d in dirs)


def match_padded(index, data, tables):
    """A pack DC6 whose frames are converted frames on larger canvases -> (sprites used, table number, dirs) or None"""
    try:
        frames = dc6.read(data)
    except Exception:  # noqa: BLE001
        return None
    cands = []
    for d in frames:
        for fw, fh, rows, ox, oy in d:
            ys = [y for y in range(fh) if any(c is not None for c in rows[y])]
            if not ys:
                return None
            xs = [x for y in ys for x in range(fw) if rows[y][x] is not None]
            x0, x1, y0, y1 = min(xs), max(xs) + 1, ys[0], ys[-1] + 1
            crop = [r[x0:x1] for r in rows[y0:y1]]
            enc = dc6.encode_rows(x1 - x0, y1 - y0, crop)
            shape, pixels = split(enc)
            c = index.by_size.get((x1 - x0, y1 - y0, hashlib.md5(shape).digest()))
            if not c:
                return None
            cands.append((c, pixels, (fw, fh, x0, y0, ox, oy)))
    count = collections.Counter(s for c, _, _ in cands for s in c)
    order = [s for s, _ in count.most_common()]
    for t, (label, table) in enumerate(tables):
        chosen = []
        for c, pixels, place in cands:
            got = None
            for s in order:
                for b in c.get(s, ()):
                    p = split(index.sprites[s][3][2][b][5])[1]
                    if (p if table is None else p.translate(table)) == pixels:
                        got = (s, b)
                        break
                if got:
                    break
            if not got:
                break
            chosen.append((got, place))
        if len(chosen) != len(cands):
            continue
        used = []
        for (s, _), _ in chosen:
            if s not in used:
                used.append(s)
        dirs, k = [], 0
        for d in frames:
            dirs.append([(used.index(chosen[k + j][0][0]), chosen[k + j][0][1]) + chosen[k + j][1] for j in range(len(d))])
            k += len(d)
        if pad_frames([index.sprites[s][3] for s in used], table, dirs) != data:
            continue
        return used, t, dirs
    return None


def match_cut(index, data, tables):
    """A pack DC6 of converted frames lifted, cut as object_pack.cut_floor cuts them (its corner the lift) and
    recoloured -> (sprites used, table number, lift, dirs) or None"""
    import object_pack
    nd, nf, out = blocks(data)
    if len(out) != nd * nf:
        return None
    cands = []
    for flip, w, h, ox, oy, rows, term in out:
        c = index.by_box.get((flip, w, h, ox, term))
        if not c:
            return None
        cands.append((c, rows, oy))
    count = collections.Counter(s for c, _, _ in cands for s in c)
    order = [s for s, _ in count.most_common()]
    cut_cache = {}
    for t, (label, table) in enumerate(tables):
        chosen = []
        for c, rows, oy in cands:
            got = None
            for s in order:
                for b in c.get(s, ()):
                    src = index.sprites[s][3][2][b]
                    lift = oy - src[4]
                    key = (s, b, lift)
                    if key not in cut_cache:
                        blk = object_pack.cut_floor(bytearray(struct.pack("<8i", src[0], src[1], src[2], src[3], oy, 0, 0,
                                                                          len(src[5])) + src[5] + src[6]), lift)
                        cut_cache[key] = split(bytes(blk[32:-3]))
                    shape, pixels = cut_cache[key]
                    if shape != split(rows)[0]:
                        continue
                    if (pixels if table is None else pixels.translate(table)) == split(rows)[1]:
                        got = (s, b, lift)
                        break
                if got:
                    break
            if not got:
                break
            chosen.append(got)
        if len(chosen) != len(cands):
            continue
        lifts = {x[2] for x in chosen}
        if len(lifts) != 1:
            continue
        lift = lifts.pop()
        used = []
        for s, _, _ in chosen:
            if s not in used:
                used.append(s)
        dirs = [[(used.index(s), b, None) for s, b, _ in chosen[d * nf:(d + 1) * nf]] for d in range(nd)]
        if assemble([index.sprites[s][3] for s in used], table, lift, dirs, cut=lift) != data:
            continue
        return used, t, lift, dirs
    return None


def tint(kind, v):
    """tools/engine_pack.py's small font colours (its colour(), before the table)"""
    if kind == "gold" and v >= 240:
        return 207 if v >= 254 else v - 240 + 194
    if kind == "blue" and v >= 240:
        return 191 if v > 253 else v - 240 + 178
    if kind == "red" and v >= 240:
        return v - 240 + 224
    return v


def tinted(table, kind):
    return bytes(table[tint(kind, v)] for v in range(256))


def reverse(data):
    """tools/monster_fades.py's reverse_dc6"""
    import monster_fades
    return monster_fades.reverse_dc6(data)


# ---------------------------------------------------------------- scaled frames (dc6scale)
# tools/engine_pack.py's spell icons: frames made W x H by taking the nearest pixel (rows[y * h // H][x * w // W]),
# their colours through Diablo's spell icon colours (engine_pack.spell_trans: K spell, C scroll, O charges, S a class
# skill, as it is but colour 255 clear, G Diablo's grey "no spell") and the table, or through the table only (N), or neither (R: Diablo II's own)
KINDS = "RNSKCOG"


def scale(w, h, rows, nw, nh):
    return [[rows[y * h // nh][x * w // nw] for x in range(nw)] for y in range(nh)]


def kind_table(kind, table):
    if kind == "R":
        return None
    if kind == "N":
        return table
    import engine_pack
    t = engine_pack.spell_trans({"K": "spell", "C": "scroll", "O": "charges", "S": "skill", "G": "invalid"}[kind])
    return bytes(table[t[v]] for v in range(256))


def scaled_frames(sources, table, frames):
    """frames: (source, frame, W, H, kind) -> the one-direction DC6 dc6.write makes of them, offsets 0, 0"""
    out = []
    for i, b, nw, nh, kind in frames:
        w, h, rows = sources[i][b][:3]
        t = kind_table(kind, table)
        out.append((nw, nh, [[None if v is None else (v if t is None else t[v]) for v in row]
                             for row in scale(w, h, rows, nw, nh)]))
    return dc6.write([out], offset=lambda w, h: (0, 0))


def match_scaled(data, sources, tables):
    """A one-direction DC6 of scaled frames -> (table number, frames) or None. sources: lists of (w, h, rows)."""
    try:
        dirs = dc6.read(data)
    except Exception:  # noqa: BLE001
        return None
    if len(dirs) != 1:
        return None
    masks = {}

    def mask(i, b, nw, nh):
        if (i, b, nw, nh) not in masks:
            w, h, rows = sources[i][b][:3]
            s = scale(w, h, rows, nw, nh)
            masks[(i, b, nw, nh)] = (tuple(tuple(v is None for v in r) for r in s), s)
        return masks[(i, b, nw, nh)]
    for t, (label, table) in enumerate(tables):
        if table is None or label[3]:   # the tables the icons go through: a palette's, no font colours
            continue
        kinds = {k: kind_table(k, table) for k in KINDS}
        chosen = []
        for w, h, rows, ox, oy in dirs[0]:
            if ox or oy:
                return None
            want = tuple(tuple(v is None for v in r) for r in rows)
            got = None
            for i, frames in enumerate(sources):
                for b in range(len(frames)):
                    m, s = mask(i, b, w, h)
                    if m != want:
                        continue
                    for k, kt in kinds.items():
                        if all((v is None and u is None) or (v is not None and (v if kt is None else kt[v]) == u)
                               for r, rr in zip(s, rows) for v, u in zip(r, rr)):
                            got = (i, b, w, h, k)
                            break
                    if got:
                        break
                if got:
                    break
            if not got:
                break
            chosen.append(got)
        if len(chosen) == len(dirs[0]) and scaled_frames(sources, table, chosen) == data:
            return t, chosen
    return None
