#!/usr/bin/env python3
"""Diablo's sounds in the one format Diablo II plays: 16-bit PCM at 22,050 Hz.

    python tools/d2_wav.py FOLDER     # rewrites, in place, every .wav under FOLDER that isn't in that format

Diablo II's sound loader takes a sound only when its WAV is 16-bit at 22,050 Hz (D2Client SOUNDINST_ReadWaveFormat,
0x004DF630: anything else is marked failed and never plays), and its streams copy the file's samples straight into
22,050 Hz 16-bit buffers (D2Sound D2SOUNDSMP_FillSoundBuffer). Diablo's own sounds are mostly 8-bit (1,125 of them),
a few at 11,025 or 44,100 Hz, so without this they were silent (the owner, 2026-12-09: "no sound").

Each sound keeps its channels and its length in time: 8-bit samples become 16-bit ones (the sample, less 128, times
256, so the same waveform), 11,025 Hz is doubled by linear interpolation and 44,100 Hz halved by averaging each pair.
Pure Python, as the player's machine may have nothing else."""
import array
import os
import struct
import sys
import wave

RATE = 22050


def _read(path):
    with wave.open(path, "rb") as w:
        return w.getnchannels(), w.getsampwidth(), w.getframerate(), w.readframes(w.getnframes())


def convert(path):
    """Rewrites path as 16-bit 22,050 Hz if it is anything else. -> True if it was rewritten."""
    try:
        ch, width, rate, data = _read(path)
    except (wave.Error, EOFError, struct.error):
        return False   # not plain PCM: left as it is
    if width == 2 and rate == RATE:
        return False
    if width == 1:   # unsigned 8-bit: (b - 128) << 8, little-endian, is a zero low byte and b ^ 0x80 high
        out = bytearray(len(data) * 2)
        out[1::2] = data.translate(bytes((b ^ 0x80) for b in range(256)))
        data = bytes(out)
    elif width != 2:
        return False
    s = array.array("h")
    s.frombytes(data)
    if sys.byteorder != "little":
        s.byteswap()
    if rate != RATE:
        frames = [s[c::ch] for c in range(ch)]
        if rate * 2 == RATE:   # 11,025 Hz: each sample, then the midpoint to the next
            frames = [array.array("h", [v for i in range(len(f)) for v in
                                        (f[i], (f[i] + f[min(i + 1, len(f) - 1)]) // 2)]) for f in frames]
        elif rate == RATE * 2:   # 44,100 Hz: each pair's mean
            frames = [array.array("h", [(f[i] + f[i + 1]) // 2 for i in range(0, len(f) - 1, 2)]) for f in frames]
        else:   # any other rate: the nearest sample at each 22,050 Hz step
            n = len(frames[0]) * RATE // rate
            frames = [array.array("h", [f[min(len(f) - 1, i * rate // RATE)] for i in range(n)]) for f in frames]
        s = array.array("h", [frames[c][i] for i in range(len(frames[0])) for c in range(ch)])
    if sys.byteorder != "little":
        s.byteswap()
    with wave.open(path, "wb") as w:
        w.setnchannels(ch)
        w.setsampwidth(2)
        w.setframerate(RATE)
        w.writeframes(s.tobytes())
    return True


def convert_tree(folder):
    """Every .wav under folder. -> how many were rewritten."""
    n = 0
    for root, _, files in os.walk(folder):
        for fn in files:
            if fn.lower().endswith(".wav") and convert(os.path.join(root, fn)):
                n += 1
    return n


if __name__ == "__main__":
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    print("%d sounds rewritten as 16-bit 22,050 Hz" % convert_tree(sys.argv[1]))
