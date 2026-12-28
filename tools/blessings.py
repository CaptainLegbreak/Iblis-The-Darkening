"""The signs of the Monk's Shrines auras (--classes diablo2): each a ring of light on the floor under whoever has the blessing, one design for all, with a colour and an
inner pattern of its own. Drawn here in Diablo II's colours, to be added to the floor under it, and laid under everyone (overlay.txt PreDraw), so none covers a character."""
import math

FRAMES = 24
W, H = 80, 40   # half the picture's width and height: a circle on the floor is twice as wide as it is high
GRID = ((0, 8, 2, 10), (12, 4, 14, 6), (3, 11, 1, 9), (15, 7, 13, 5))


def _bump(v, at, wide):
    return math.exp(-((v - at) / wide) ** 2)


def _turn(a, n, t, way):   # the angle inside one of n equal parts, -0.5 to 0.5, turned by one part over the loop, so that the last frame runs into the first
    return ((a / (2 * math.pi) * n - way * t) % 1.0) - 0.5


def weird(r, a, t):
    """seven hooked claws round it, sweeping on: more damage"""
    k = _turn(a + (r - 0.5) * 1.5, 7, t, 1)
    claw = math.exp(-(k / (0.03 + 0.26 * max(0.0, (0.9 - r)))) ** 2) * (0.42 < r < 0.94)
    return 7.0 * claw + 2.0 * _bump(r, 0.42, 0.03)


def gloomy(r, a, t):
    """six plates closing round him, and a thinner row against them: more defense"""
    k, q = _turn(a, 6, t, -1), _turn(a, 12, t, 1)
    plate = min(1.0, max(0.0, (0.4 - abs(k)) / 0.05)) * min(1.0, max(0.0, (0.095 - abs(r - 0.74)) / 0.03))
    edge = min(1.0, max(0.0, (0.4 - abs(k)) / 0.05)) * _bump(r, 0.82, 0.018)
    return 3.6 * plate + 4.5 * edge + 4.0 * _bump(r, 0.54, 0.02) * (abs(q) < 0.3)


def quiet(r, a, t):
    """ripples going out as on still water, through a flower of eight petals: more life"""
    ripples = sum(_bump(r, 0.15 + 0.8 * s, 0.03) * math.sin(math.pi * s) for s in ((t + j / 2) % 1.0 for j in (0, 1)))
    petal = _bump(r, 0.36 + 0.28 * abs(math.cos(4 * a)), 0.035)
    return 4.6 * ripples + 3.8 * petal


SIGNS = {"aura_weird": (weird, (235, 40, 26)), "aura_gloomy": (gloomy, (70, 120, 245)), "aura_quiet": (quiet, (70, 215, 90))}


def ramp(pal, colour, steps=10):
    """the palette's nearest to a colour from dark to bright, its last steps whitening. pal: blue, green, red a colour"""
    out = []
    for k in range(1, steps + 1):
        f, white = k / steps, max(0.0, k / steps - 0.75) * 1.2
        want = [c * f + (255 - c) * white for c in colour]
        out.append(min(range(1, 255), key=lambda v: sum((pal[3 * v + 2 - c] - want[c]) ** 2 for c in range(3))))
    return out


def sign(name, pal):
    """-> its frames, [(w, h, rows of colours, x, y of its corner)]"""
    pattern, colour = SIGNS[name]
    colours = ramp(pal, colour)
    out = []
    for f in range(FRAMES):
        t = f / FRAMES
        breath = 1 + 0.12 * math.sin(2 * math.pi * t)
        pic = [[None] * (2 * W) for _ in range(2 * H)]
        for y in range(2 * H):
            for x in range(2 * W):
                dx, dy = (x - W + 0.5) / W, (y - H + 0.5) / H
                r = math.hypot(dx, dy)
                if r >= 1:
                    continue
                light = breath * (pattern(r, math.atan2(dy, dx), t) + 5.0 * _bump(r, 0.955, 0.022) + 1.0 * (1 - r) ** 0.5) + GRID[y & 3][x & 3] / 16 - 0.3
                if light >= 1:
                    pic[y][x] = colours[min(9, int(light) - 1)]
        out.append((2 * W, 2 * H, pic, -W, H))
    return out
