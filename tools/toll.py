"""The toll of the Monk's Bell of Light (--classes diablo2): Diablo and Diablo II have no bell among their sounds, so it is made here, from a church bell's partials
(hum, prime, minor third, fifth, nominal and those above, each in a pair a little apart so that it beats), each dying the sooner the higher it is, with the clapper's
strike before them. 16-bit, one voice, 22,050 a second, the format Diablo II plays."""
import math
import random
import struct
import wave

RATE = 22050


def toll(path, seconds=2.8, prime=196.0):
    """write the bell's wav file"""
    rng, n = random.Random(30), int(RATE * seconds)
    out = [0.0] * n
    for ratio, much, dies in ((0.5, 0.75, 1.6), (1.0, 0.8, 1.0), (1.2, 0.7, 0.85), (1.5, 0.35, 0.6), (2.0, 0.9, 0.55), (2.51, 0.4, 0.35), (3.0, 0.35, 0.28), (4.1, 0.25, 0.16), (5.4, 0.16, 0.1)):
        for f in (prime * ratio, prime * ratio * 1.004):
            w, at, k = 2 * math.pi * f / RATE, rng.random() * 6.28, math.exp(-1 / (dies * RATE))
            left = much / 2
            for i in range(n):
                out[i] += left * math.sin(w * i + at)
                left *= k
    for i in range(int(RATE * 0.03)):
        out[i] += (rng.random() * 2 - 1) * 1.1 * math.exp(-i / (RATE * 0.006))
    ease = int(RATE * 0.002)
    top = max(abs(v) for v in out)
    data = [v / top * min(1.0, i / ease) * min(1.0, (n - i) / (RATE * 0.25)) for i, v in enumerate(out)]
    with wave.open(path, "wb") as fh:
        fh.setnchannels(1)
        fh.setsampwidth(2)
        fh.setframerate(RATE)
        fh.writeframes(b"".join(struct.pack("<h", int(v * 27000)) for v in data))
