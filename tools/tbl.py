"""Diablo II string tables (.tbl, 1.14d): read, write and look up.

  python tools/tbl.py dump <file.tbl> [key ...]        print keys and texts (or only the keys given)
  python tools/tbl.py check <file.tbl>                 rebuild the file and check every key still finds its text

Layout (little-endian): a 21-byte header (CRC word, element count word, hash table size dword, version byte,
offset of the string area, the longest probe run, file size), one word per element giving its hash slot, the
hash table (17 bytes a slot: used byte, element word, hash % size dword, key offset, text offset, text length word
with the terminating zero), then the keys and texts as zero-terminated strings. Diablo II finds a key by hashing it,
then walking the slots from hash % size, at most the header's bound (the longest probe run + 1). Rebuilt from
Blizzard's own tables this gives the same bytes but the CRC word, which is left 0. Texts are Windows-1252.
"""
import struct
import sys

HEADER = struct.Struct("<HHIBIII")
SLOT = struct.Struct("<BHIIIH")
ENC = "cp1252"


def key_hash(key):
    h = 0
    for c in key.encode(ENC, "replace"):
        h = ((h << 4) + c) & 0xFFFFFFFF
        hi = h & 0xF0000000
        if hi:
            h = (h & 0x0FFFFFFF) ^ (hi >> 24)
    return h


def _cstr(data, off):
    end = data.index(b"\0", off)
    return data[off:end].decode(ENC)


def read(data):
    """-> (entries [(key, text)] in element order, header dict)."""
    crc, count, size, version, start, loops, fsize = HEADER.unpack_from(data, 0)
    order = struct.unpack_from("<%dH" % count, data, HEADER.size)
    base = HEADER.size + 2 * count
    out = []
    for slot in order:
        used, idx, h, koff, toff, tlen = SLOT.unpack_from(data, base + SLOT.size * slot)
        out.append((_cstr(data, koff), _cstr(data, toff)))
    return out, {"crc": crc, "count": count, "size": size, "version": version, "loops": loops, "fsize": fsize}


def lookup(data, key):
    """Find a key the way Diablo II does; -> text or None."""
    crc, count, size, version, start, loops, fsize = HEADER.unpack_from(data, 0)
    base = HEADER.size + 2 * count
    h = key_hash(key) % size
    slot = h
    for _ in range(size):
        used, idx, sh, koff, toff, tlen = SLOT.unpack_from(data, base + SLOT.size * slot)
        if not used:
            return None
        if sh == h and _cstr(data, koff) == key:
            return _cstr(data, toff)
        slot = (slot + 1) % size
    return None


def write(entries, size=None):
    """entries [(key, text)] -> .tbl bytes. A key given twice keeps its first text (as Diablo II finds it)."""
    count = len(entries)
    if count > 0xFFFF:
        raise ValueError("too many strings for one table: %d" % count)
    size = size or count + max(2, count // 1000)
    slots = [None] * size
    order = []
    loops = 0
    for i, (k, t) in enumerate(entries):
        h = key_hash(k) % size
        s, tries = h, 0
        while slots[s] is not None:
            s, tries = (s + 1) % size, tries + 1
        loops = max(loops, tries)
        slots[s] = (i, h)
        order.append(s)
    start = HEADER.size + 2 * count + SLOT.size * size
    blob = bytearray()
    offs = []
    for k, t in entries:
        ko = start + len(blob)
        blob += k.encode(ENC, "replace") + b"\0"
        to = start + len(blob)
        tb = t.encode(ENC, "replace")
        blob += tb + b"\0"
        offs.append((ko, to, len(tb) + 1))
    out = bytearray(HEADER.pack(0, count, size, 1, start, loops + 1, start + len(blob)))
    out += struct.pack("<%dH" % count, *order)
    for s in slots:
        if s is None:
            out += SLOT.pack(0, 0, 0, 0, 0, 0)
        else:
            i, h = s
            ko, to, tl = offs[i]
            out += SLOT.pack(1, i, h, ko, to, min(tl, 0xFFFF))
    out += blob
    return bytes(out)


def main():
    if len(sys.argv) < 3:
        raise SystemExit(__doc__)
    data = open(sys.argv[2], "rb").read()
    entries, head = read(data)
    if sys.argv[1] == "dump":
        want = set(sys.argv[3:])
        for k, t in entries:
            if not want or k in want:
                print("%s\t%s" % (k, t.replace("\n", "\\n")))
    elif sys.argv[1] == "check":
        bad = [k for k, t in entries if lookup(data, k) is None]
        again = write(entries, head["size"])
        e2, _ = read(again)
        first = {}
        for k, t in entries:
            first.setdefault(k, t)
        miss = [k for k in first if lookup(again, k) != first[k]]
        print("%d strings, %d slots, probe bound %d; original finds all: %s; rebuilt same: %s, finds all: %s" % (
            head["count"], head["size"], head["loops"], not bad, e2 == entries, not miss))
        if bad or miss or e2 != entries:
            print("  not found in original: %s\n  wrong after rebuild: %s" % (bad[:5], miss[:5]))


if __name__ == "__main__":
    main()
