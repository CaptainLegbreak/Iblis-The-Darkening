#!/usr/bin/env python3
"""Pack a built mod folder into one zip, as Iblis Engine loads a mod from Mods/<id>.zip (its docs/MODDING.md, E1's
third step): the folder's layout inside, each file deflated, no Zip64 (the engine reads neither Zip64 nor encrypted
entries), so the zip stays under 4 GB and 65,535 files. An `_old` folder (stale copies kept beside their files) is left out. The engine unpacks each file into its cache the first time
the game asks for it, the native libraries at start-up.

    python3 tools/zip_pack.py <mod folder> <Mods/iblis-darkening.zip>

The zip is written beside its final name and moved into place when complete, so a half-written zip never sits
where the engine looks. Nothing in it is committed: a pack is build output, and a full pack (tools/install_pack.sh)
holds art made from the owner's files (docs/HANDOFF.md, "What you need from the owner's PC")."""
import os
import sys
import zipfile

LIMIT = 0xFFFFFFFF   # a size or offset past this needs Zip64


def pack(folder, zip_path):
    files, seen = [], {}
    for root, dirs, names in os.walk(folder):
        dirs[:] = sorted(d for d in dirs if d != "_old")   # stale copies kept beside their files: not the mod's
        for name in sorted(names):
            path = os.path.join(root, name)
            inside = os.path.relpath(path, folder).replace(os.sep, "/")
            twin = seen.get(inside.lower())   # Windows takes names that differ only in case as one file
            if twin:
                if open(twin, "rb").read() != open(path, "rb").read():
                    sys.exit("%s and %s are one file on Windows but differ" % (twin, path))
                continue
            seen[inside.lower()] = path
            files.append((path, inside))
    if len(files) >= 0xFFFF:
        sys.exit("%d files: a zip without Zip64 holds at most 65,534" % len(files))
    tmp = zip_path + ".part"
    with zipfile.ZipFile(tmp, "w", zipfile.ZIP_DEFLATED, allowZip64=False, compresslevel=6) as z:
        for path, name in files:
            z.write(path, name)
    if os.path.getsize(tmp) > LIMIT:
        os.remove(tmp)
        sys.exit("the zip passed 4 GB, which needs Zip64")
    os.replace(tmp, zip_path)
    return len(files)


if __name__ == "__main__":
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    n = pack(sys.argv[1], sys.argv[2])
    print("%s: %d files, %d bytes" % (sys.argv[2], n, os.path.getsize(sys.argv[2])))
