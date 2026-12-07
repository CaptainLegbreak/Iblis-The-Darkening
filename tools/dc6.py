#!/usr/bin/env python3
"""Diablo II's DC6 sprite format: a writer and a reader (the reader is for checking the writer's output).

Layout (little-endian):
    int32 version 6, int32 flags 1, int32 encoding 0, 4 bytes 0xEE terminator,
    int32 directions, int32 frames per direction,
    uint32 frame pointer per (direction, frame), direction-major;
    per frame: int32 flip (0: rows stored bottom first), width, height, offset x, offset y,
               int32 unknown 0, int32 next block 0, int32 length, the encoded rows, 3 bytes 0xEE.
Rows run bottom first. Within a row: 0x80 ends the row (trailing transparency is implied), a byte 0x81-0xFF skips
(b & 0x7F) transparent pixels, a byte 1-0x7F is that many pixels that follow.

A frame here is (width, height, rows) with rows top first and entries a palette index or None, as in d1sprite.py.
"""
import struct

TERM = b'\xee\xee\xee\xee'


def encode_rows(width, height, rows):
    out = bytearray()
    for y in range(height - 1, -1, -1):
        row = rows[y]
        x = 0
        end = width
        while end > 0 and row[end - 1] is None:
            end -= 1
        while x < end:
            if row[x] is None:
                n = 0
                while x < end and row[x] is None and n < 0x7F:
                    n += 1
                    x += 1
                out.append(0x80 | n)
            else:
                start = x
                while x < end and row[x] is not None and x - start < 0x7F:
                    x += 1
                out.append(x - start)
                out += bytes(row[start:x])
        out.append(0x80)
    return bytes(out)


def write(directions, offset=lambda w, h: (-(w // 2), 0)):
    """directions: list (one per direction) of lists of frames. offset(w, h) -> (x, y) for each frame; a frame
    given as (w, h, rows, ox, oy), as read() returns them, keeps its own offsets."""
    nd = len(directions)
    nf = max(len(d) for d in directions)
    head = struct.pack('<3i', 6, 1, 0) + TERM + struct.pack('<2i', nd, nf)
    blocks = []
    for d in directions:
        for i in range(nf):
            frame = d[i] if i < len(d) else (1, 1, [[None]])
            w, h, rows = frame[:3]
            data = encode_rows(w, h, rows)
            ox, oy = frame[3:5] if len(frame) >= 5 else offset(w, h)
            blocks.append(struct.pack('<8i', 0, w, h, ox, oy, 0, 0, len(data)) + data + TERM[:3])
    ptrs = []
    pos = len(head) + 4 * len(blocks)
    for b in blocks:
        ptrs.append(pos)
        pos += len(b)
    return head + struct.pack('<%dI' % len(ptrs), *ptrs) + b''.join(blocks)


def read(data):
    """-> (directions: list of lists of (w, h, rows, ox, oy))."""
    ver, flags, enc = struct.unpack_from('<3i', data, 0)
    assert ver == 6, 'not a DC6'
    nd, nf = struct.unpack_from('<2i', data, 16)
    ptrs = struct.unpack_from('<%dI' % (nd * nf), data, 24)
    dirs = []
    for d in range(nd):
        frames = []
        for f in range(nf):
            p = ptrs[d * nf + f]
            flip, w, h, ox, oy, _, _, ln = struct.unpack_from('<8i', data, p)
            body = data[p + 32:p + 32 + ln]
            rows = [[None] * w for _ in range(h)]
            y, x, q = h - 1 if not flip else 0, 0, 0
            while q < len(body) and 0 <= y < h:
                b = body[q]
                q += 1
                if b == 0x80:
                    y += -1 if not flip else 1
                    x = 0
                elif b & 0x80:
                    x += b & 0x7F
                else:
                    rows[y][x:x + b] = list(body[q:q + b])
                    q += b
                    x += b
            frames.append((w, h, rows, ox, oy))
        dirs.append(frames)
    return dirs
