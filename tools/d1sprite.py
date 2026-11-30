#!/usr/bin/env python3
"""Decoders for Diablo I's sprites: CEL and CL2 files (with their frame groups), and TRN colour tables.

Format notes (written from the formats; DevilutionX's source was the reference for the details, no code copied):

- File: uint32 frame count N, N+1 uint32 offsets (the last = the file size), frames. Or a list of group offsets
  (players and monsters: 8 groups, one per direction), each group laid out as such a file.
- Frame: optionally a 10-byte header: uint16 10, then 4 uint16 offsets (from the frame start) of the rows 32, 64,
  96 and 128 counted from the bottom (0 when the frame is shorter). CL2 frames always have it.
- Pixels run bottom row first. Widths are not stored; they are found from the header (the bytes between two row
  marks hold exactly 32 rows) or, with no header, as the smallest width the runs fit.
- CEL runs: a byte n < 0x80 is n pixels that follow; n >= 0x80 skips 256 - n transparent pixels. Runs end at the
  row's end.
- CL2 runs (may continue onto the next row): n < 0x80 skips n transparent pixels; 0x80 <= n <= 0xBE is one colour
  repeated 0xBF - n times (the colour follows); n >= 0xBF is 256 - n pixels that follow.
- TRN: 256 bytes, a palette-index-to-palette-index table: a recoloured variant of a sprite.

A decoded frame is (width, height, rows) with rows top first and entries a palette index or None.
"""
import struct


def groups(data):
    """-> list of groups, each a list of raw frames (bytes)."""
    n = struct.unpack_from('<I', data, 0)[0]
    if 4 * n + 8 <= len(data) and struct.unpack_from('<I', data, 4 * n + 4)[0] == len(data):
        offs = [0]
    else:
        offs = [struct.unpack_from('<I', data, 4 * g)[0] for g in range(n // 4)]
    out = []
    for base in offs:
        blob = data[base:]  # a group's frame offsets count from the group's start; the frames may lie past the next group's header
        if len(blob) < 8:
            out.append([])
            continue
        cnt = struct.unpack_from('<I', blob, 0)[0]
        if 4 * cnt + 8 > len(blob):
            raise ValueError('group at %d claims %d frames but the file ends first (a truncated sprite)' % (base, cnt))
        fo = struct.unpack_from('<%dI' % (cnt + 1), blob, 4)
        out.append([blob[fo[i]:fo[i + 1]] for i in range(cnt)])
    return out


def _runs(frame, start, cl2):
    """Yield (transparent_count, pixel_bytes) runs from position start; also yields the position before each."""
    p = start
    while p < len(frame):
        n = frame[p]
        here = p
        p += 1
        if cl2:
            if n < 0x80:
                yield here, n, b''
            elif n <= 0xBE:
                yield here, 0, bytes([frame[p]]) * (0xBF - n)
                p += 1
            else:
                k = 256 - n
                yield here, 0, frame[p:p + k]
                p += k
        else:
            if n < 0x80:
                yield here, 0, frame[p:p + n]
                p += n
            else:
                yield here, 256 - n, b''


def _header(frame):
    if len(frame) >= 10 and struct.unpack_from('<H', frame, 0)[0] == 10:
        return list(struct.unpack_from('<5H', frame, 0))
    return None


def frame_width(frame, cl2, hint=None):
    """Find a frame's width (see the module notes)."""
    hdr = _header(frame)
    start = 10 if hdr else 0
    if hdr and hdr[1]:
        count = 0
        for here, t, px in _runs(frame, start, cl2):
            if here >= hdr[1]:
                break
            count += t + len(px)
        if count % 32 == 0:
            return count // 32
    total = 0
    runs = []
    for here, t, px in _runs(frame, start, cl2):
        runs.append(t + len(px))
        total += t + len(px)
    if hint and total % hint == 0:
        return hint
    for w in range(8, 700):
        if total % w:
            continue
        if cl2:
            return w
        x, ok = 0, True
        for r in runs:
            x += r
            if x > w:
                ok = False
                break
            if x == w:
                x = 0
        if ok and x == 0:
            return w
    return None


def decode(frame, cl2, width=None):
    """-> (width, height, rows top first)."""
    w = width or frame_width(frame, cl2)
    if not w:
        raise ValueError('cannot find the frame width')
    start = 10 if _header(frame) else 0
    flat = []
    for here, t, px in _runs(frame, start, cl2):
        flat.extend([None] * t)
        flat.extend(px)
    h = len(flat) // w
    rows = [flat[(h - 1 - r) * w:(h - r) * w] for r in range(h)]
    return w, h, rows


def trn(data):
    return list(data[:256])


def sheet(frames, pal, table=None, columns=None, background=(40, 40, 40)):
    """frames: list of rows (each a list of decoded frames) -> PIL RGBA sheet, one row per group."""
    from PIL import Image
    cw = max(f[0] for row in frames for f in row)
    ch = max(f[1] for row in frames for f in row)
    cols = columns or max(len(row) for row in frames)
    img = Image.new('RGBA', (cw * cols, ch * len(frames)), background + (255,))
    px = img.load()
    for gy, row in enumerate(frames):
        for i, (w, h, rows) in enumerate(row[:cols]):
            ox, oy = i * cw + (cw - w) // 2, gy * ch + ch - h
            for y in range(h):
                r = rows[y]
                for x in range(w):
                    c = r[x]
                    if c is not None:
                        if table:
                            c = table[c]
                        px[ox + x, oy + y] = pal[c] + (255,)
    return img
