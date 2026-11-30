#!/usr/bin/env python3
"""Decoders for Diablo I's level graphics: PAL palettes, the level CEL (the 32x32 pieces walls and floors are made
of), MIN (pillars), TIL (megatiles) and DUN (layouts). Standard library only; Pillow only to write PNGs.

Format notes (written from the formats; DevilutionX's source was the reference for the details, no code copied):

- PAL: 256 RGB triplets, 768 bytes.
- Level CEL: uint32 frame count N, N+1 uint32 offsets, then the frames. A frame is one 32x32 piece whose encoding
  is not in the CEL but in the MIN entry that uses it (its top bits). All encodings run bottom row first.
    0 square: 32x32 raw pixels.
    1 transparent square: runs of a signed byte n, n > 0: n pixels follow; n < 0: skip -n pixels. Rows are 32.
    2 left triangle: 31 rows; row i (0 = bottom) is 2*(i+1) wide up to i = 15 (32), then 2*(31-i); pixels are
      right-aligned; 2 padding bytes precede every even row.
    3 right triangle: the same, left-aligned, padding after every even row.
    4 left trapezoid: the bottom 16 rows of a left triangle, then 16 full rows of 32.
    5 right trapezoid: likewise from a right triangle.
- MIN: per pillar, B uint16 entries (B = 16 in town and Hell, 10 elsewhere in Diablo I), top row first, left then
  right; low 12 bits = 1-based CEL frame (0 = nothing), bits 12-14 = the encoding above. A pillar is 64 pixels wide
  and B/2 * 32 high; its bottom row holds the floor diamond.
- TIL: per megatile 4 uint16 pillar indices (0-based): top, right, left, bottom, i.e. (x, y), (x+1, y), (x, y+1),
  (x+1, y+1) on the pillar grid.
- DUN: uint16 width, height (in megatiles), then width*height uint16 megatile numbers (1-based, 0 = none), then
  optional layers (items, monsters, objects, transparency) at twice the resolution.

Isometric placement: pillar (x, y) has its floor diamond's top corner at screen ((x - y) * 32 + 32, (x + y) * 16).
"""
import struct


def palette(data):
    """768-byte PAL -> list of 256 (r, g, b)."""
    return [tuple(data[i * 3:i * 3 + 3]) for i in range(256)]


def cel_frames(data):
    """A level CEL -> list of frame byte strings (index 0 = frame 1)."""
    n = struct.unpack_from('<I', data, 0)[0]
    offs = struct.unpack_from('<%dI' % (n + 1), data, 4)
    return [data[offs[i]:offs[i + 1]] for i in range(n)]


def _tri_rows(rows, left):
    """Row widths, bottom first, of a triangle's first `rows` rows."""
    out = []
    for i in range(rows):
        w = 2 * (i + 1) if i < 16 else 2 * (31 - i)
        out.append(w)
    return out


def decode_piece(frame, kind):
    """One 32x32 piece -> 32 rows (top first) of 32 entries: palette index or None (transparent)."""
    img = [[None] * 32 for _ in range(32)]
    p = 0
    if kind == 0:
        for r in range(32):
            y = 31 - r
            img[y] = list(frame[p:p + 32])
            p += 32
        return img
    if kind == 1:
        y, x = 31, 0
        while y >= 0 and p < len(frame):
            n = frame[p]
            p += 1
            if n < 128:
                for k in range(n):
                    img[y][x + k] = frame[p + k]
                p += n
                x += n
            else:
                x += 256 - n
            if x >= 32:
                x = 0
                y -= 1
        return img
    left = kind in (2, 4)
    tri_rows = 31 if kind in (2, 3) else 16
    for i, w in enumerate(_tri_rows(tri_rows, left)):
        y = 31 - i
        if left and i % 2 == 0:
            p += 2
        x0 = 32 - w if left else 0
        for k in range(w):
            img[y][x0 + k] = frame[p + k]
        p += w
        if not left and i % 2 == 0:
            p += 2
    if kind in (4, 5):
        for r in range(16):
            y = 15 - r
            img[y] = list(frame[p:p + 32])
            p += 32
    return img


def pillars(data, blocks):
    """MIN -> list of pillars; a pillar is a list of B uint16 entries, top row first."""
    n = len(data) // 2
    v = struct.unpack('<%dH' % n, data[:n * 2])
    return [v[i:i + blocks] for i in range(0, n - blocks + 1, blocks)]


def megatiles(data):
    """TIL -> list of (top, right, left, bottom) pillar indices."""
    n = len(data) // 8
    return [struct.unpack_from('<4H', data, i * 8) for i in range(n)]


def dun(data):
    """DUN -> (width, height, rows of megatile numbers, top row first)."""
    w, h = struct.unpack_from('<2H', data, 0)
    v = struct.unpack_from('<%dH' % (w * h), data, 4)
    return w, h, [list(v[j * w:(j + 1) * w]) for j in range(h)]


class PillarRenderer:
    """Draws pillars from a level CEL + MIN into indexed 64 x (B/2*32) images, cached."""

    def __init__(self, cel_data, min_data, blocks):
        self.frames = cel_frames(cel_data)
        self.pillars = pillars(min_data, blocks)
        self.blocks = blocks
        self.cache = {}
        self._pieces = {}

    def piece(self, entry):
        if entry not in self._pieces:
            frame, kind = entry & 0xFFF, (entry >> 12) & 7
            self._pieces[entry] = decode_piece(self.frames[frame - 1], kind)
        return self._pieces[entry]

    def pillar(self, index):
        """-> (height, rows) with rows top first, 64 wide, entries palette index or None."""
        if index in self.cache:
            return self.cache[index]
        rows_n = self.blocks // 2
        h = rows_n * 32
        img = [[None] * 64 for _ in range(h)]
        for k, e in enumerate(self.pillars[index]):
            if not e & 0xFFF:
                continue
            r, c = divmod(k, 2)
            pc = self.piece(e)
            for y in range(32):
                row, src = img[r * 32 + y], pc[y]
                for x in range(32):
                    if src[x] is not None:
                        row[c * 32 + x] = src[x]
        self.cache[index] = (h, img)
        return self.cache[index]


def pillar_image(renderer, index, pal):
    """One pillar as a PIL RGBA image (transparent where nothing is drawn)."""
    from PIL import Image
    h, img = renderer.pillar(index)
    buf = bytearray(64 * h * 4)
    for y in range(h):
        row = img[y]
        for x in range(64):
            c = row[x]
            if c is not None:
                o = (y * 64 + x) * 4
                r, g, b = pal[c]
                buf[o:o + 4] = bytes((r, g, b, 255))
    return Image.frombytes('RGBA', (64, h), bytes(buf))


def render_grid(renderer, grid, pal, background=(0, 0, 0)):
    """grid: dict (x, y) -> pillar index. -> PIL RGB image of the whole map, painter's order (back to front)."""
    from PIL import Image
    h_pillar = renderer.blocks // 2 * 32
    minx = min(x - y for x, y in grid) * 32
    maxx = max(x - y for x, y in grid) * 32 + 64
    miny = min(x + y for x, y in grid) * 16 + 32 - h_pillar
    maxy = max(x + y for x, y in grid) * 16 + 32
    out = Image.new('RGB', (maxx - minx, maxy - miny), background)
    cache = {}
    for (x, y) in sorted(grid, key=lambda t: (t[0] + t[1], t[0])):
        idx = grid[(x, y)]
        if idx not in cache:
            cache[idx] = pillar_image(renderer, idx, pal)
        im = cache[idx]
        out.paste(im, ((x - y) * 32 - minx, (x + y) * 16 + 32 - im.height - miny), im)
    return out
