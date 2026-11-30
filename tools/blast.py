#!/usr/bin/env python3
"""PKWARE Data Compression Library "explode" (the implode format Diablo I's MPQs use).

A port of Mark Adler's blast.c (zlib contrib/blast, zlib licence), which decodes the format from its description,
not from PKWARE's code. Pure Python, no dependencies.

    from blast import explode
    data = explode(compressed_bytes)

Self-test: python tools/blast.py   (blast.c's own example: 00 04 82 24 25 8f 80 7f -> "AIAIAIAIAIAIA")
"""

MAXBITS = 13

# Compact Huffman code-length descriptions, from blast.c: each byte is (count - 1) << 4 | length.
LITLEN = bytes([
    11, 124, 8, 7, 28, 7, 188, 13, 76, 4, 10, 8, 12, 10, 12, 10, 8, 23, 8,
    9, 7, 6, 7, 8, 7, 6, 55, 8, 23, 24, 12, 11, 7, 9, 11, 12, 6, 7, 22, 5,
    7, 24, 6, 11, 9, 6, 7, 22, 7, 11, 38, 7, 9, 8, 25, 11, 8, 11, 9, 12,
    8, 12, 5, 38, 5, 38, 5, 11, 7, 5, 6, 21, 6, 10, 53, 8, 7, 24, 10, 27,
    44, 253, 253, 253, 252, 252, 252, 13, 12, 45, 12, 45, 12, 61, 12, 45,
    44, 173])
LENLEN = bytes([2, 35, 36, 53, 38, 23])
DISTLEN = bytes([2, 20, 53, 230, 247, 151, 248])
BASE = (3, 2, 4, 5, 6, 7, 8, 9, 10, 12, 16, 24, 40, 72, 136, 264)
EXTRA = (0, 0, 0, 0, 0, 0, 0, 0, 1, 2, 3, 4, 5, 6, 7, 8)


class BlastError(ValueError):
    pass


def _construct(rep):
    """Canonical Huffman table (count per length, symbols in code order) from a compact description."""
    length = []
    for b in rep:
        length.extend([b & 15] * ((b >> 4) + 1))
    count = [0] * (MAXBITS + 1)
    for n in length:
        count[n] += 1
    offs = [0] * (MAXBITS + 2)
    for n in range(1, MAXBITS):
        offs[n + 1] = offs[n] + count[n]
    symbol = [0] * len(length)
    for s, n in enumerate(length):
        if n:
            symbol[offs[n]] = s
            offs[n] += 1
    return count, symbol


LITCODE = _construct(LITLEN)
LENCODE = _construct(LENLEN)
DISTCODE = _construct(DISTLEN)


class _Bits:
    __slots__ = ('data', 'pos', 'buf', 'cnt')

    def __init__(self, data):
        self.data, self.pos, self.buf, self.cnt = data, 0, 0, 0

    def bits(self, need):
        while self.cnt < need:
            if self.pos >= len(self.data):
                raise BlastError('ran out of input')
            self.buf |= self.data[self.pos] << self.cnt
            self.pos += 1
            self.cnt += 8
        val = self.buf & ((1 << need) - 1)
        self.buf >>= need
        self.cnt -= need
        return val

    def decode(self, table):
        # Codes are stored bit-inverted, first bit first (blast.c's "invert code").
        count, symbol = table
        code = first = index = 0
        for n in range(1, MAXBITS + 1):
            code |= self.bits(1) ^ 1
            c = count[n]
            if code - c < first:
                return symbol[index + (code - first)]
            index += c
            first = (first + c) << 1
            code <<= 1
        raise BlastError('ran out of codes')


def explode(data, expected=None):
    s = _Bits(data)
    lit = s.bits(8)
    if lit > 1:
        raise BlastError('literal flag %d is not 0 or 1' % lit)
    dict_bits = s.bits(8)
    if not 4 <= dict_bits <= 6:
        raise BlastError('dictionary size %d is not 4, 5 or 6' % dict_bits)
    out = bytearray()
    while True:
        if s.bits(1):
            sym = s.decode(LENCODE)
            length = BASE[sym] + s.bits(EXTRA[sym])
            if length == 519:  # end-of-stream code
                break
            shift = 2 if length == 2 else dict_bits
            dist = (s.decode(DISTCODE) << shift) + s.bits(shift) + 1
            if dist > len(out):
                raise BlastError('distance %d reaches before the start of the output' % dist)
            start = len(out) - dist
            for i in range(length):  # copies may overlap their own output
                out.append(out[start + i])
        else:
            out.append(s.decode(LITCODE) if lit else s.bits(8))
        if expected is not None and len(out) >= expected:
            break
    return bytes(out)


if __name__ == '__main__':
    got = explode(bytes.fromhex('00048224258f807f'))
    assert got == b'AIAIAIAIAIAIA', got
    print('blast self-test ok:', got.decode())
