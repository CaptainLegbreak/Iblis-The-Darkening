#!/usr/bin/env python3
"""The native converter's recipe (docs/CONVERTER.md): what convert/ must make on the player's machine, and how.

    python tools/convert_recipe.py --pack <a built pack> --listfile LISTFILE DIABDAT.MPQ [hellfire.mpq ...]
        [--out mod/convert]

Run by a maintainer on his own copy, after the Python pipeline built the pack (docs/BUILDING.md; tools/engine_pack.py). For each
of the pack's files the converter makes, it finds the file in Diablo's or Hellfire's archives and the operation that
turns it into the pack's file, does that operation here and checks the result is the pack's file byte for byte. It
writes two files the mod ships (paths, operations and numbers only, no art or sound):

- recipe.txt: one line a file, tab-separated: the operation, the file in the pack, the archive (its name as the
  manifest's "convert" sources give it) and the file in it (an operation on several files: '|'-separated, archive for
  archive), then the operation's settings as name=value fields.
- expected.txt: the file in the pack, its size and CRC-32, which the converter checks what it made against.

The operations so far (the order of work in docs/CONVERTER.md):
  copy    the archive's file as it is (the videos, the level files the pack keeps as Diablo's)
  wav16   a sound rewritten as 16-bit 22,050 Hz (tools/d2_wav.py)
  dc6     a CEL or CL2 sprite as a DC6 (tools/convert_sprites.py's to_dc6); settings width, dx, dy from rules/art_fix.json
  cat256  a folder's colour tables as one palshift.dat (tools/convert_sprites.py)
  palbgr  a level palette as Diablo II's pal.dat (tools/convert_sprites.py)
  pcxdc6  a menu picture (PCX) as a one-frame DC6 (tools/convert_ui.py)
  pcxpal  a menu picture's palette as pal.dat (tools/convert_ui.py)
  d1pal   a level palette and its table to Diablo II's nearest colours (tools/d1_levels.py's .d1pal)
  dc6map  frames of converted sprites, raised and recoloured, as the pack's own steps make them (tools/convert_derived.py)
  dc6pad  frames of converted sprites on larger canvases, recoloured (tools/convert_derived.py)
  dc6scale frames of converted sprites, or of a DC6 of Diablo II's own, made another size and recoloured (the spell
          icons: tools/convert_derived.py's scaled_frames); frames=I.B:W:H:K,... (K: R as they are, N the table,
          K, C, O, S Diablo's spell, scroll, charges or skill colours then the table)
  town    Old Tristram's squares as a .d1lvl (tools/convert_levels.py's town, tools/d1_levels.py's d1lvl): the four
          sectors (Diablo's), then the town's TIL and SOL (Hellfire's)
  tiles   a tileset's pillars as two sheets, their floors and their upper parts (tools/d1_levels.py's tile_sheets);
          settings blocks (the MIN's entries a pillar) and part (floor or upper)

Diablo II's own d2data.mpq goes last: its Act I palette is what the colours are changed to.

Every operation but wav16 is found by its bytes: whatever it makes from the archives, wherever the pack puts it.
"""
import argparse
import hashlib
import multiprocessing
import os
import sys
import tempfile
import zlib

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
from mpq import MPQ  # noqa: E402
import d2_wav  # noqa: E402
import convert_sprites  # noqa: E402
import convert_ui  # noqa: E402
import convert_derived  # noqa: E402
import convert_levels  # noqa: E402
import d1_levels  # noqa: E402
import dc6  # noqa: E402


def _rebuild(parsed):
    """convert_derived.blocks()'s parse -> the DC6's bytes again (one direction-major list)"""
    nd, nf, out = parsed
    return convert_derived.assemble([parsed], None, 0, [[(0, d * nf + i, None) for i in range(nf)] for d in range(nd)])

D2_PAL = "data\\global\\palette\\act1\\pal.dat"

# Where the pack keeps Diablo's media: its folder in the pack -> the same path in the archives (tools/pack_assets.py)
MEDIA_ROOTS = (("data/global/sfx/darkening/", ".wav"), ("data/global/darkening/media/", (".wav", ".smk")))


def wav16(data):
    """tools/d2_wav.py's conversion, on bytes."""
    with tempfile.NamedTemporaryFile(suffix=".wav", delete=False) as f:
        f.write(data)
        path = f.name
    try:
        d2_wav.convert(path)
        return open(path, "rb").read()
    finally:
        os.unlink(path)


_ARCHIVES = []


def _sprite(job):
    """(archive index, name) -> (md5, the DC6's bytes) or None, in a worker process"""
    i, n = job
    cached = None
    if _CACHE:
        key = repr((os.path.basename(_PATHS[i]), os.path.getsize(_PATHS[i]), n, convert_sprites.ART_FIX.get(n.lower())))
        cached = os.path.join(_CACHE[0], hashlib.md5(key.encode()).hexdigest() + ".dc6")
        if os.path.exists(cached):
            data = open(cached, "rb").read()
            return (hashlib.md5(data).hexdigest(), data) if data else None
    if not _ARCHIVES:
        _ARCHIVES.extend(MPQ(p) for p in _PATHS)
    try:
        data = convert_sprites.to_dc6(_ARCHIVES[i].read(n), n.lower())
    except Exception:  # noqa: BLE001 (a sprite the Python can't convert either: nothing the pack can hold)
        data = b""
    if cached:
        open(cached, "wb").write(data)
    return (hashlib.md5(data).hexdigest(), data) if data else None


_PATHS = []
_CACHE = []


def by_bytes(archives, paths, names, wanted, index, d2):
    """md5 -> (operation, archives, files, settings) for what copy, dc6, cat256 and palbgr make, where it's in wanted"""
    found = {}
    present = {}
    for k, n in names.items():
        for i, (an, arc) in enumerate(archives):
            if arc.has(n):
                present[k] = (i, n)
                break
    # every archive's copy, not only the first: Hellfire has its own versions of Diablo's menu pictures
    every = [(k, i, n) for k, n in sorted(names.items()) for i, (an, arc) in enumerate(archives) if arc.has(n)]
    for k, i, n in every:
        try:
            data = archives[i][1].read(n)
        except Exception:  # noqa: BLE001
            continue
        h = hashlib.md5(data).hexdigest()
        if h in wanted:
            found.setdefault(h, ("copy", [archives[i][0]], [n], {}))
        if k.endswith(".pcx"):
            try:
                pictures = convert_ui.pcx(data, n)
            except Exception:  # noqa: BLE001
                pictures = ()
            for op, made in zip(("pcxdc6", "pcxpal"), pictures):
                h = hashlib.md5(made).hexdigest()
                if h in wanted:
                    found.setdefault(h, (op, [archives[i][0]], [n], {}))
        if d2 and k.endswith(".pal") and k.startswith(("levels\\", "nlevels\\")) and len(data) >= 768:
            made = data[:768] + convert_derived.remap_table(data, d2[2])
            h = hashlib.md5(made).hexdigest()
            if h in wanted:
                found.setdefault(h, ("d1pal", [archives[i][0], d2[0]], [n, D2_PAL], {}))
        if k.endswith(".pal") and k.startswith(("levels\\", "nlevels\\")) and len(data) >= 768:
            bgr = bytes(b for j in range(256) for b in (data[j * 3 + 2], data[j * 3 + 1], data[j * 3]))
            h = hashlib.md5(bgr).hexdigest()
            if h in wanted:
                found.setdefault(h, ("palbgr", [archives[i][0]], [n], {}))
    # the tile sheets (tools/d1_levels.py), from each tileset's CEL and MIN as tools/convert_levels.py reads them
    which = {"d": 0, "h": 1}
    for key, (ak, folder, base, blocks) in convert_levels.TILESETS.items():
        i = which[ak]
        if i >= len(archives) or not archives[i][1].has(folder + base + ".cel"):
            continue
        cel, mn = folder + base + ".cel", folder + base + ".min"
        cel, mn = names.get(cel, cel), names.get(mn, mn)
        sheets = d1_levels.tile_sheets(archives[i][1].read(cel), archives[i][1].read(mn), blocks)
        for part, made in zip(("floor", "upper"), sheets):
            h = hashlib.md5(made).hexdigest()
            if h in wanted:
                found.setdefault(h, ("tiles", [archives[i][0]] * 2, [cel, mn], {"blocks": blocks, "part": part}))
    # Old Tristram's squares (tools/convert_levels.py's town on Hellfire's town tiles)
    town_files = ["levels\\towndata\\sector%ds.dun" % k for k in (1, 2, 3, 4)]
    tile_files = ["nlevels\\towndata\\town.til", "nlevels\\towndata\\town.sol"]
    if len(archives) > 1 and all(archives[0][1].has(f) for f in town_files) and all(archives[1][1].has(f) for f in tile_files):
        import d1gfx
        til = d1gfx.megatiles(archives[1][1].read(tile_files[0]))
        sol = list(archives[1][1].read(tile_files[1]))
        made = d1_levels.d1lvl(convert_levels.town(archives[0][1], til, sol))[2]
        h = hashlib.md5(made).hexdigest()
        if h in wanted:
            found.setdefault(h, ("town", [archives[0][0]] * 4 + [archives[1][0]] * 2, town_files + tile_files, {}))
    folders = {}
    for k, (i, n) in present.items():
        if k.endswith(".trn"):
            folders.setdefault(k.rsplit("\\", 1)[0], []).append((n, i))
    for folder, trns in sorted(folders.items()):
        trns.sort(key=lambda t: t[0].lower())
        blob = b"".join(archives[i][1].read(n)[:256] for n, i in trns)
        h = hashlib.md5(blob).hexdigest()
        if h in wanted:
            found.setdefault(h, ("cat256", [archives[i][0] for _, i in trns], [n for n, _ in trns], {}))
    sprites = [k for k in sorted(present) if k.endswith((".cel", ".cl2"))]
    _PATHS[:] = paths
    with multiprocessing.Pool() as pool:
        for k, r in zip(sprites, pool.imap(_sprite, [present[k] for k in sprites], chunksize=8)):
            if not r:
                continue
            i, n = present[k]
            fix = convert_sprites.ART_FIX.get(k, {})
            settings = {f: fix[f] for f in ("width", "dx", "dy") if f in fix}
            index.add(archives[i][0], n, settings, r[1])
            if r[0] in wanted:
                found.setdefault(r[0], ("dc6", [archives[i][0]], [n], settings))
    return found


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("archives", nargs="+", help="Diablo's DIABDAT.MPQ first, then Hellfire's archives")
    ap.add_argument("--pack", required=True, help="the pack the Python pipeline built (tools/engine_pack.py --out)")
    ap.add_argument("--listfile", required=True)
    ap.add_argument("--out", default=os.path.join(HERE, "..", "mod", "convert"))
    ap.add_argument("--cache", help="a folder to keep the converted sprites in between runs")
    a = ap.parse_args()

    archives = [(os.path.basename(p), MPQ(p)) for p in a.archives]
    media = set()
    names = {}
    for line in open(a.listfile, encoding="latin-1"):
        n = line.strip().replace("/", "\\")
        if n:
            names.setdefault(n.lower(), n)

    def source(d1):
        """The first archive holding d1 (Diablo's before Hellfire's), as the Python steps read them."""
        n = names.get(d1.lower(), d1)
        for an, arc in archives:
            if arc.has(n):
                return an, n, arc
        return None

    recipe, expected, problems = [], [], []
    for root, exts in MEDIA_ROOTS:
        top = os.path.join(a.pack, *root.split("/"))
        for dirpath, _, files in os.walk(top):
            for fn in sorted(files):
                if not fn.lower().endswith(exts):
                    continue
                full = os.path.join(dirpath, fn)
                rel = os.path.relpath(full, a.pack).replace(os.sep, "\\")
                d1 = os.path.relpath(full, top).replace(os.sep, "\\")
                want = open(full, "rb").read()
                found = source(d1)
                if not found:
                    problems.append("%s: no %s in the archives" % (rel, d1))
                    continue
                an, n, arc = found
                raw = arc.read(n)
                if raw == want:
                    op = "copy"
                elif fn.lower().endswith(".wav") and wav16(raw) == want:
                    op = "wav16"
                else:
                    problems.append("%s: %s in %s doesn't become it by any operation" % (rel, n, an))
                    continue
                recipe.append((op, rel, an, n))
                expected.append((rel, len(want), zlib.crc32(want) & 0xFFFFFFFF))
                media.add(rel)

    # everything else, by its bytes
    pack = {}
    for dirpath, _, files in os.walk(a.pack):
        for fn in files:
            full = os.path.join(dirpath, fn)
            rel = os.path.relpath(full, a.pack).replace(os.sep, "\\")
            if rel not in media and not rel.lower().startswith(("native\\", "convert\\")):
                pack.setdefault(hashlib.md5(open(full, "rb").read()).hexdigest(), []).append(rel)
    if a.cache:
        os.makedirs(a.cache, exist_ok=True)
        _CACHE[:] = [a.cache]
    d2 = None
    for an, arc in archives:
        if arc.has(D2_PAL):
            d2 = (an, arc, arc.read(D2_PAL)[:768])
    index = convert_derived.Index()
    matched = set()
    for h, (op, ans, ns, settings) in by_bytes(archives, a.archives, names, pack, index, d2).items():
        matched.add(h)
        for rel in pack[h]:
            want = open(os.path.join(a.pack, *rel.split("\\")), "rb").read()
            recipe.append((op, rel, "|".join(ans), "|".join(ns)) + tuple("%s=%s" % kv for kv in sorted(settings.items())))
            expected.append((rel, len(want), zlib.crc32(want) & 0xFFFFFFFF))

    # the pack's own sprites made from the converted ones (tools/convert_derived.py)
    tables = [("", None)]
    if d2:
        for k, n in sorted(names.items()):
            if k.endswith(".pal") and k.startswith(("levels\\", "nlevels\\")):
                for an, arc in archives:
                    if arc.has(n):
                        pal = arc.read(n)
                        if len(pal) >= 768:
                            for mode in (1, 2):
                                tables.append(((an, n, mode, ""), convert_derived.remap_table(pal, d2[2], mode == 2)))
                        break
        tables += [((an, n, mode, kind), convert_derived.tinted(table, kind))
                   for (an, n, mode, _), table in list(tables[1:]) for kind in ("gold", "blue", "red")]
    left = []
    for h, rels in sorted(pack.items(), key=lambda kv: kv[1][0].lower()):
        if h in matched or not rels[0].lower().endswith(".dc6"):
            continue
        data = open(os.path.join(a.pack, *rels[0].split("\\")), "rb").read()
        try:
            m = convert_derived.match(index, data, tables)
        except Exception:  # noqa: BLE001 (not a DC6 this reads)
            m = None
        op = "dc6map"
        cut = fitted = None
        turned = False
        if not m and rels[0].lower().endswith("s2hth.dc6"):   # a fade-out (tools/monster_fades.py)
            try:
                m = convert_derived.match(index, convert_derived.reverse(data), tables)
            except Exception:  # noqa: BLE001
                m = None
            turned = bool(m)
        if not m:
            try:
                m = convert_derived.match(index, data, tables, fitting=True)
            except Exception:  # noqa: BLE001
                m = None
            if m:
                fitted = 256
        if not m:
            try:
                m = convert_derived.match_cut(index, data, tables)
            except Exception:  # noqa: BLE001
                m = None
            if m:
                cut = m[2]
        if not m:
            try:
                m = convert_derived.match_padded(index, data, tables)
            except Exception:  # noqa: BLE001
                m = None
            if not m:
                left.extend(rels)
                continue
            op = "dc6pad"
            used, t, dirs = m
            lift = 0
        else:
            used, t, lift, dirs = m
        ans = [index.sprites[s][0] for s in used]
        ns = [index.sprites[s][1] for s in used]
        settings = ["sprites=%d" % len(used)]
        for j, s in enumerate(used):
            settings += ["%s.%d=%d" % (f, j, v) for f, v in sorted(index.sprites[s][2].items())]
        if t:
            an, n, mode, kind = tables[t][0]
            ans += [an, d2[0]]
            ns += [n, D2_PAL]
            settings.append("remap=%d" % mode)
            if kind:
                settings.append("tint=" + kind)
        if turned:
            settings.append("reverse=1")
        if lift:
            settings.append("lift=%d" % lift)
        if fitted is not None:
            settings.append("fit=%d" % fitted)
        if cut is not None:
            settings.append("cut=%d" % cut)
        settings.append("map=" + convert_derived.encode_map(dirs) if op == "dc6map" else "pad=" + convert_derived.encode_pad(dirs))
        for rel in rels:
            recipe.append((op, rel, "|".join(ans), "|".join(ns)) + tuple(settings))
            expected.append((rel, len(data), zlib.crc32(data) & 0xFFFFFFFF))
    # the spell icons (tools/engine_pack.py spell_icons): Diablo's icons and Diablo II's, rescaled
    icon_sources = []
    for d1n in ("data\\spelicon.cel", "data\\spelli2.cel"):
        for s_i, sp in enumerate(index.sprites):
            if sp[1].lower() == d1n:
                icon_sources.append(((sp[0], sp[1]), dc6.read(_rebuild(sp[3]))[0]))
                break
    d2_icons = "data\\global\\ui\\spells\\Skillicon.dc6"
    if d2 and d2[1].has(d2_icons):
        icon_sources.append(((d2[0], d2_icons), dc6.read(d2[1].read(d2_icons))[0]))
    still = []
    for rel in left:
        data = open(os.path.join(a.pack, *rel.split("\\")), "rb").read()
        m = convert_derived.match_scaled(data, [f for _, f in icon_sources], tables) if icon_sources else None
        if not m:
            still.append(rel)
            continue
        t, frames = m
        an, n, mode, kind = tables[t][0]
        used = sorted({i for i, _, _, _, _ in frames})
        ans = [icon_sources[i][0][0] for i in used] + [an, d2[0]]
        ns = [icon_sources[i][0][1] for i in used] + [n, D2_PAL]
        spec = ",".join("%d.%d:%d:%d:%s" % (used.index(i), b, w, h, k) for i, b, w, h, k in frames)
        recipe.append(("dc6scale", rel, "|".join(ans), "|".join(ns), "sprites=%d" % len(used), "remap=%d" % mode,
                       "frames=" + spec))
        expected.append((rel, len(data), zlib.crc32(data) & 0xFFFFFFFF))
    left = still
    folders = {}
    for rel in left:
        folders[rel.rsplit("\\", 1)[0]] = folders.get(rel.rsplit("\\", 1)[0], 0) + 1
    print("DC6 files left in the pack (no converted sprite's frames make them): %d" % len(left))
    for f, c in sorted(folders.items(), key=lambda kv: -kv[1])[:25]:
        print("  %5d  %s" % (c, f))

    os.makedirs(a.out, exist_ok=True)
    with open(os.path.join(a.out, "recipe.txt"), "w", encoding="latin-1", newline="\n") as f:
        f.write("# operation\tfile in the pack\tarchive\tfile in the archive (tools/convert_recipe.py)\n")
        for r in sorted(recipe, key=lambda r: r[1].lower()):
            f.write("\t".join(r) + "\n")
    with open(os.path.join(a.out, "expected.txt"), "w", encoding="latin-1", newline="\n") as f:
        f.write("# file in the pack\tsize\tCRC-32 (tools/convert_recipe.py)\n")
        for rel, size, crc in sorted(expected, key=lambda e: e[0].lower()):
            f.write("%s\t%d\t%08x\n" % (rel, size, crc))
    ops = {}
    for r in recipe:
        ops[r[0]] = ops.get(r[0], 0) + 1
    print("%d files (%s); %d problems" % (len(recipe), ", ".join("%s %d" % kv for kv in sorted(ops.items())),
                                          len(problems)))
    for p in problems[:30]:
        print("  " + p)


if __name__ == "__main__":
    main()
