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
  lift=K           K added to every frame's y offset
  map=...          the directions, '/'-separated, each the frames, ','-separated: B (the input's frame B, counting
                   direction by direction) or I.B (input I's); A-B a run of them; @K after one, its own lift

Frames no converted sprite gives this way (redrawn or cut ones: the objects' floors, the items' drop animations, the
missiles fitted to their size) are left in the pack for now, and listed.
"""
import collections
import hashlib
import os
import struct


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


def assemble(inputs, table, lift, dirs):
    """tools/player_sprites.py's write_dc6 over chosen frames. inputs: parsed sprites (blocks()); dirs: per direction
    a list of (input, frame, lift or None)."""
    nd, nf = len(dirs), len(dirs[0])
    head = struct.pack("<3i", 6, 1, 0) + b"\xee" * 4 + struct.pack("<2i", nd, nf)
    flat = []
    for d in dirs:
        for i, b, own in d:
            flip, w, h, ox, oy, rows, term = inputs[i][2][b]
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

    def add(self, archive, name, settings, data):
        s = len(self.sprites)
        parsed = blocks(data)
        self.sprites.append((archive, name, settings, parsed))
        for b, (flip, w, h, ox, oy, rows, term) in enumerate(parsed[2]):
            shape, _ = split(rows)
            self.by_shape[(flip, w, h, ox, term, hashlib.md5(shape).digest())][s].append(b)


def match(index, data, tables):
    """A pack DC6 -> (sprites used, table number (0: none), lift, dirs) or None. tables: [(label, table)], 0 = none."""
    nd, nf, out = blocks(data)
    if len(out) != nd * nf:
        return None
    cands = []
    for flip, w, h, ox, oy, rows, term in out:
        shape, pixels = split(rows)
        c = index.by_shape.get((flip, w, h, ox, term, hashlib.md5(shape).digest()))
        if not c:
            return None
        cands.append((c, pixels, oy))
    count = collections.Counter(s for c, _, _ in cands for s in c)
    order = [s for s, _ in count.most_common()]
    for t, (label, table) in enumerate(tables):
        chosen = []
        for c, pixels, oy in cands:
            got = None
            for s in order:
                for b in c.get(s, ()):
                    src = index.sprites[s][3][2][b]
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
        if made != data:
            continue
        return used, t, lift, dirs
    return None
