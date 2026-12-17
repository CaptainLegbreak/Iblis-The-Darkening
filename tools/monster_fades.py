"""The fade out of Diablo's fading monsters (the Hidden, the fire demons, the mages): their special animation backwards,
as Diablo plays it (monster.cpp M_StartFadein / M_StartFadeout with `backwards`), as mode S2 of the engine mod.

    python tools/monster_fades.py <the engine mod's folder>

Diablo II has no backwards play, so each such monster's S1 frames are written again in reverse as S2, with its COF, its
monstats2 mode and its animation speed. Run again, it writes the same."""
import glob
import os
import shutil
import struct
import sys

AIS = ("d1sneak", "d1fireman", "d1counslr", "d1lazurus", "d1lazhelp")


def table(path):
    text = open(path, encoding="latin-1", newline="").read()
    end = "\r\n" if "\r\n" in text else "\n"
    rows = [line.split("\t") for line in text.split(end)]
    return rows, end


def save(path, rows, end):
    open(path, "w", encoding="latin-1", newline="").write(end.join("\t".join(r) for r in rows))


def reverse_dc6(data):
    """A DC6's frames in reverse within each direction: its table of frame offsets turned round."""
    dirs, frames = struct.unpack_from("<2i", data, 16)
    at = list(struct.unpack_from("<%dI" % (dirs * frames), data, 24))
    out = [o for d in range(dirs) for o in reversed(at[d * frames:(d + 1) * frames])]
    return data[:24] + struct.pack("<%dI" % len(out), *out) + data[24 + 4 * len(out):]


def run(out):
    base = os.path.join(out, "patches", "base")
    stats, _ = table(os.path.join(base, "monstats.patch.txt"))
    head = stats[0]
    want, tokens = set(), set()
    for r in stats[1:]:
        if len(r) > head.index("Code") and r[head.index("AI")] in AIS:
            want.add(r[head.index("MonStatsEx")])
            tokens.add(r[head.index("Code")])
    done = set()
    for t in sorted(tokens):
        folder = os.path.join(out, "data", "global", "monsters", t)
        cofs = [f for f in glob.glob(os.path.join(folder, "COF", "*")) if os.path.basename(f).upper() == t.upper() + "S1HTH.COF"]
        cels = [f for f in glob.glob(os.path.join(folder, "TR", "*")) if os.path.basename(f).upper().endswith("S1HTH.DC6")]
        if not cofs or not cels:
            print("%s: no S1 animation, left alone" % t)
            continue
        shutil.copyfile(cofs[0], cofs[0].replace("S1HTH", "S2HTH"))
        for f in cels:
            open(f.replace("S1HTH", "S2HTH"), "wb").write(reverse_dc6(open(f, "rb").read()))
        done.add(t)
    path = os.path.join(base, "monstats2.patch.txt")
    rows, end = table(path)
    h = rows[0]
    n = 0
    tok = {r[head.index("MonStatsEx")]: r[head.index("Code")] for r in stats[1:] if len(r) > head.index("Code")}
    for r in rows[1:]:
        if r[0] in want and tok.get(r[0]) in done:
            r[h.index("mS2")], r[h.index("dS2")] = "1", r[h.index("dS1")]
            n += 1
    save(path, rows, end)
    path = os.path.join(out, "animdata", "darkening_monsters.txt")
    rows, end = table(path)
    rows = [r for r in rows if r[0][:2] not in done or r[0][2:4] != "S2"]
    new = []
    for r in rows:
        new.append(r)
        if r[0][:2] in done and r[0][2:] == "S1HTH":
            new.append([r[0][:2] + "S2HTH"] + r[1:3] + ["0" if c != "" else c for c in r[3:]])
    save(path, new, end)
    print("fades: %s, %d monstats2 rows" % (", ".join(sorted(done)), n))


if __name__ == "__main__":
    run(sys.argv[1])
