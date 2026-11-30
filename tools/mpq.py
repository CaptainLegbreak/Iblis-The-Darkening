#!/usr/bin/env python3
"""Read files out of Diablo I / Hellfire MPQ archives (MPQ format version 0). Pure Python, no dependencies.

    from mpq import MPQ
    with MPQ('DIABDAT.MPQ') as a:
        if a.has('levels\\towndata\\town.pal'):
            pal = a.read('levels\\towndata\\town.pal')

    python tools/mpq.py ARCHIVE [NAME ...]     with no names: the archive's header and table sizes;
                                               with names: whether each exists, its size and flags

Diablo I's archives carry no (listfile), so names come from a listfile you supply (see tools/inventory.py).
Supported: PKWARE implode (Diablo I's own compression, through tools/blast.py), the compression byte forms
0x08 (PKWARE) and 0x02 (zlib), encrypted and key-adjusted files, single-unit files. Not yet: the ADPCM and
Huffman wave compressions (0x40, 0x80, 0x01), which later archives use for sound; read() says so if it meets them.
"""
import os
import struct
import sys
import zlib

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from blast import explode  # noqa: E402

FLAG_IMPLODE = 0x00000100
FLAG_COMPRESS = 0x00000200
FLAG_ENCRYPTED = 0x00010000
FLAG_FIX_KEY = 0x00020000
FLAG_SINGLE_UNIT = 0x01000000
FLAG_EXISTS = 0x80000000


def _crypt_table():
    table = [0] * 0x500
    seed = 0x00100001
    for i in range(0x100):
        for j in range(5):
            seed = (seed * 125 + 3) % 0x2AAAAB
            hi = (seed & 0xFFFF) << 16
            seed = (seed * 125 + 3) % 0x2AAAAB
            table[i + j * 0x100] = hi | (seed & 0xFFFF)
    return table


CRYPT = _crypt_table()


def hash_string(name, kind):
    s1, s2 = 0x7FED7FED, 0xEEEEEEEE
    for ch in name.upper().replace('/', '\\').encode('latin-1'):
        s1 = (CRYPT[kind * 0x100 + ch] ^ (s1 + s2)) & 0xFFFFFFFF
        s2 = (ch + s1 + s2 + (s2 << 5) + 3) & 0xFFFFFFFF
    return s1


def decrypt(data, key):
    n = len(data) // 4
    words = struct.unpack('<%dI' % n, data[:n * 4])
    out = []
    seed = 0xEEEEEEEE
    for w in words:
        seed = (seed + CRYPT[0x400 + (key & 0xFF)]) & 0xFFFFFFFF
        v = w ^ ((key + seed) & 0xFFFFFFFF)
        out.append(v)
        key = (((~key << 0x15) + 0x11111111) | (key >> 0x0B)) & 0xFFFFFFFF
        seed = (v + seed + (seed << 5) + 3) & 0xFFFFFFFF
    return struct.pack('<%dI' % n, *out) + data[n * 4:]


class MPQError(Exception):
    pass


class MPQ:
    def __init__(self, path):
        self.path = path
        self.f = open(path, 'rb')
        self.base = self._find_header()
        self.f.seek(self.base)
        hdr = self.f.read(32)
        (magic, self.header_size, self.archive_size, self.version, block_shift,
         ht_pos, bt_pos, ht_size, bt_size) = struct.unpack('<4sIIHHIIII', hdr)
        self.sector_size = 512 << block_shift
        self.hashes = self._table(ht_pos, ht_size, '(hash table)')
        self.blocks = self._table(bt_pos, bt_size, '(block table)')

    def _find_header(self):
        size = os.fstat(self.f.fileno()).st_size
        for off in range(0, size, 512):
            self.f.seek(off)
            if self.f.read(4) == b'MPQ\x1a':
                return off
        raise MPQError('%s: no MPQ header' % self.path)

    def _table(self, pos, count, key_name):
        self.f.seek(self.base + pos)
        raw = decrypt(self.f.read(count * 16), hash_string(key_name, 3))
        return [struct.unpack_from('<4I', raw, i * 16) for i in range(count)]

    def close(self):
        self.f.close()

    def __enter__(self):
        return self

    def __exit__(self, *a):
        self.close()

    def _find(self, name):
        h0, h1, h2 = hash_string(name, 0), hash_string(name, 1), hash_string(name, 2)
        n = len(self.hashes)
        i = h0 % n
        for _ in range(n):
            a, b, locale_platform, block = self.hashes[i]
            if block == 0xFFFFFFFF:  # empty slot ends the chain
                return None
            if a == h1 and b == h2 and block != 0xFFFFFFFE:
                return block
            i = (i + 1) % n
        return None

    def has(self, name):
        return self._find(name) is not None

    def info(self, name):
        bi = self._find(name)
        if bi is None:
            return None
        pos, csize, fsize, flags = self.blocks[bi]
        return {'pos': pos, 'compressed': csize, 'size': fsize, 'flags': flags}

    def _key(self, name, pos, fsize, flags):
        key = hash_string(name.replace('/', '\\').split('\\')[-1], 3)
        if flags & FLAG_FIX_KEY:
            key = ((key + pos) ^ fsize) & 0xFFFFFFFF
        return key

    def _inflate(self, data, size, flags):
        if len(data) >= size:
            return data[:size]
        if flags & FLAG_IMPLODE:
            return explode(data, size)
        if flags & FLAG_COMPRESS:
            method, body = data[0], data[1:]
            if method == 0x08:
                return explode(body, size)
            if method == 0x02:
                return zlib.decompress(body)
            raise MPQError('compression 0x%02X is not supported yet (wave ADPCM/Huffman)' % method)
        raise MPQError('sector is smaller than its size but the file has no compression flag')

    def read(self, name):
        bi = self._find(name)
        if bi is None:
            raise KeyError(name)
        pos, csize, fsize, flags = self.blocks[bi]
        if not flags & FLAG_EXISTS:
            raise KeyError(name)
        self.f.seek(self.base + pos)
        raw = self.f.read(csize)
        key = self._key(name, pos, fsize, flags) if flags & FLAG_ENCRYPTED else None
        if flags & FLAG_SINGLE_UNIT:
            if key is not None:
                raw = decrypt(raw, key)
            return self._inflate(raw, fsize, flags)
        if not flags & (FLAG_IMPLODE | FLAG_COMPRESS):
            out = bytearray()
            for i, off in enumerate(range(0, csize, self.sector_size)):
                chunk = raw[off:off + self.sector_size]
                out += decrypt(chunk, (key + i) & 0xFFFFFFFF) if key is not None else chunk
            return bytes(out[:fsize])
        nsec = (fsize + self.sector_size - 1) // self.sector_size
        table = raw[:(nsec + 1) * 4]
        if key is not None:
            table = decrypt(table, (key - 1) & 0xFFFFFFFF)
        offs = struct.unpack('<%dI' % (nsec + 1), table)
        out = bytearray()
        for i in range(nsec):
            chunk = raw[offs[i]:offs[i + 1]]
            if key is not None:
                chunk = decrypt(chunk, (key + i) & 0xFFFFFFFF)
            want = min(self.sector_size, fsize - i * self.sector_size)
            out += self._inflate(chunk, want, flags)
        return bytes(out)

    def entry_count(self):
        return sum(1 for b in self.blocks if b[3] & FLAG_EXISTS)


if __name__ == '__main__':
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    with MPQ(sys.argv[1]) as a:
        if len(sys.argv) == 2:
            print('%s: format %d, sector %d bytes, %d hash slots, %d files'
                  % (sys.argv[1], a.version, a.sector_size, len(a.hashes), a.entry_count()))
        for name in sys.argv[2:]:
            i = a.info(name)
            print(name, '-> missing' if i is None else '-> %(size)d bytes (%(compressed)d stored), flags 0x%(flags)08X' % i)
