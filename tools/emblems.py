#!/usr/bin/env python3
"""The emblems of the skills Diablo has no spell icon for (Iblis: The Darkening's classes as Diablo II classes), drawn here, not
taken from a game: white on the blank plate of the player's own spelicon.cel (icon 26), as Diablo's icons are. Called by
engine_pack.py's spell_icons. Coordinates are the icon's 56 x 56."""
import math

BLANK = 26                     # spelicon.cel's plate without an emblem
WHITE, EDGE, SHADOW = 240, 243, 0   # Diablo's palette: the emblem, its lower edge, its shadow


def line(x0, y0, x1, y1, w=4.0, w1=None):
    """a stroke, w wide at its start and w1 (else w) at its end"""
    w1 = w if w1 is None else w1
    dx, dy = x1 - x0, y1 - y0
    n = dx * dx + dy * dy

    def inside(x, y):
        t = max(0.0, min(1.0, ((x - x0) * dx + (y - y0) * dy) / n))
        return math.hypot(x - x0 - t * dx, y - y0 - t * dy) <= (w + (w1 - w) * t) / 2
    return inside


def ring(cx, cy, r, w):
    return lambda x, y: abs(math.hypot(x - cx, y - cy) - r) <= w / 2


def disc(cx, cy, r):
    return lambda x, y: math.hypot(x - cx, y - cy) <= r


def poly(*pts):
    def inside(x, y):
        c = False
        for (ax, ay), (bx, by) in zip(pts, pts[1:] + pts[:1]):
            if (ay > y) != (by > y) and x < (bx - ax) * (y - ay) / (by - ay) + ax:
                c = not c
        return c
    return inside


def arrow(x0, y0, x1, y1, w=2.6, head=8.0, feather=6.0):
    """an arrow from (x0, y0) to its point (x1, y1)"""
    a = math.atan2(y1 - y0, x1 - x0)
    c, s = math.cos(a), math.sin(a)

    def at(f, side):   # f along the arrow from the point back, side across it
        return (x1 - f * c - side * s, y1 - f * s + side * c)
    out = [line(x0, y0, x1 - 0.7 * head * c, y1 - 0.7 * head * s, w),
           poly((x1, y1), at(head, head * 0.5), at(head * 0.7, 0), at(head, -head * 0.5))]
    n = math.hypot(x1 - x0, y1 - y0)
    if feather:
        for k in (0.0, 4.0):
            for side in (1, -1):
                p, q = at(n - feather * 0.6 - k, 0), at(n - k + 1, side * feather * 0.55)
                out.append(line(p[0], p[1], q[0], q[1], 1.7))
    return out


def fan(n, spread, x=28.0, y=47.0, length=36.0, **kw):
    out = []
    for k in range(n):
        a = math.radians(-90 + spread * (k - (n - 1) / 2))
        out += arrow(x + 7 * math.cos(a), y + 7 * math.sin(a), x + length * math.cos(a), y + length * math.sin(a), **kw)
    return out


EMBLEMS = {
    # a sight
    "Steady Aim": [ring(28, 28, 12.5, 3.2), disc(28, 28, 2.8), line(28, 9, 28, 20.5, 3), line(28, 35.5, 28, 47, 3),
                   line(9, 28, 20.5, 28, 3), line(35.5, 28, 47, 28, 3)],
    # three arrows
    "Goat Volley": fan(3, 34),
    # an arrow through a paw print
    "Pinning Shot": [disc(28, 37, 8.0), disc(16, 28, 4.2), disc(23, 21, 4.2), disc(33, 21, 4.2), disc(40, 28, 4.2)] +
                    arrow(44, 9, 25, 42, head=0.1, feather=7.0),
    # arrows close behind each other
    "Quickdraw": arrow(16, 45, 31, 13, head=7.5, feather=4.0) + arrow(25, 48, 40, 16, head=7.5, feather=4.0) +
                 [line(10, 34, 15, 23, 2.4, 1.0), line(37, 44, 42, 33, 2.4, 1.0)],
    # an arrow stuck in the ground, a wire on it
    "Tripwire Shot": arrow(36, 8, 28, 38, head=0.1, feather=7.0) + [line(8, 34, 28, 38, 2.4), line(28, 38, 48, 34, 2.4),
                                                                   line(8, 27, 8, 42, 3.4), line(48, 27, 48, 42, 3.4),
                                                                   line(16, 47, 40, 47, 2.4, 1.0)],
    # a flame with an arrow in it
    "Oil Coating": [disc(28, 36, 11.0), line(18, 33, 23, 15, 7.0, 1.0), line(28, 30, 31, 8, 9.0, 1.0), line(38, 33, 37, 18, 6.0, 1.0)] +
                   arrow(10, 49, 46, 22, head=7.0, feather=5.0),
    # an arrow through an eye
    "Deadeye": [line(8, 30, 28, 17, 3.0), line(28, 17, 48, 30, 3.0), line(8, 30, 28, 43, 3.0), line(28, 43, 48, 30, 3.0), disc(28, 30, 6.0)] +
               arrow(12, 49, 45, 9, head=8.0, feather=5.0),
    # a heavy club come down, the ground bursting under it
    "Overlord's Blow": [line(46, 8, 32, 24, 3.6, 4.6), line(34, 22, 20, 36, 8.0, 15.0), line(6, 47, 50, 47, 2.6), line(15, 44, 6, 36, 2.6, 1.0),
                        line(32, 44, 40, 36, 2.6, 1.0), line(36, 45, 48, 41, 2.6, 1.0), line(24, 51, 32, 51, 2.0)],
    # two swords, and the turn from one to the other
    "Arsenal": [line(13, 42, 13, 17, 5.0, 3.2), line(13, 17, 13, 10, 3.2, 0.8), line(7, 42, 19, 42, 3.0), line(13, 43, 13, 50, 3.4),
                line(43, 14, 43, 39, 5.0, 3.2), line(43, 39, 43, 46, 3.2, 0.8), line(37, 14, 49, 14, 3.0), line(43, 13, 43, 6, 3.4),
                line(21, 14, 30, 14, 2.6), poly((29, 9), (37, 14), (29, 19)), line(35, 42, 26, 42, 2.6), poly((27, 37), (19, 42), (27, 47))],
    # light thrown off a shield
    "Shield Glare": [poly((7, 14), (18, 9), (29, 14), (29, 29), (25, 38), (18, 45), (11, 38), (7, 29)),
                     line(33, 17, 50, 7, 1.4, 4.4), line(34, 27, 52, 27, 1.4, 4.4), line(33, 37, 50, 47, 1.4, 4.4)],
    # a man cut from a block of stone
    "Stone Skin": [disc(28, 13, 6.5), poly((14, 23), (42, 23), (45, 33), (39, 48), (17, 48), (11, 33)),
                   line(8, 52, 48, 52, 3.4)],
    # a sword raised, and the shout going out to both sides
    "Challenge": [line(28, 6, 28, 34, 3.6, 5.0), line(20, 35, 36, 35, 3.6), line(28, 36, 28, 46, 4.4), disc(28, 49, 3.2),
                  line(16, 18, 16, 30, 3.2), line(9, 13, 9, 35, 3.2), line(40, 18, 40, 30, 3.2), line(47, 13, 47, 35, 3.2)],
    # a staff between an open book's leaves
    "Staff Lore": [line(28, 6, 28, 50, 3.4), disc(28, 8, 4.6), poly((25, 20), (8, 16), (8, 38), (25, 43)), poly((31, 20), (48, 16), (48, 38), (31, 43))],
    # a spiked ball in the turn of a spiral
    "Mind Mace": [disc(28, 28, 8.5), *[line(28 + 6 * math.cos(a), 28 + 6 * math.sin(a), 28 + 16 * math.cos(a), 28 + 16 * math.sin(a), 4.4, 0.8) for a in ((k + 0.5) * math.pi / 4 for k in range(8))],
                  *[line(28 + (18 + k * 0.3) * math.cos(k / 5), 28 + (18 + k * 0.3) * math.sin(k / 5), 28 + (18.3 + k * 0.3) * math.cos((k + 1) / 5), 28 + (18.3 + k * 0.3) * math.sin((k + 1) / 5), 1 + k / 10, 1.1 + k / 10)
                    for k in range(24)]],
    # a bat with its wings spread, and the bolt it spits
    "Firebat Swarm": [disc(28, 24, 5.0), poly((24, 20), (22, 11), (28, 18)), poly((32, 20), (34, 11), (28, 18)),
                      poly((25, 22), (14, 12), (4, 22), (6, 34), (12, 29), (17, 35), (21, 29), (26, 31)),
                      poly((31, 22), (42, 12), (52, 22), (50, 34), (44, 29), (39, 35), (35, 29), (30, 31)),
                      line(28, 36, 28, 42, 1.4, 3.0), disc(28, 46, 4.6)],
    # a blow on a staff, and a bolt out of it
    "Enchantment": [line(14, 8, 14, 51, 3.4), disc(14, 9, 4.8), *[line(14 + 7 * math.cos(a), 26 + 7 * math.sin(a), 14 + 11 * math.cos(a), 26 + 11 * math.sin(a), 2.4, 0.9) for a in (2.4, 3.14, 3.9)],
                    poly((20, 20), (36, 22), (31, 29), (50, 36), (24, 36), (30, 29), (18, 26))],
    # an open hand
    "Open Hand": [disc(29, 37, 10.5), line(21, 34, 17, 15, 5.0, 4.2), line(26, 30, 25, 9, 5.2, 4.4), line(32, 30, 34, 9, 5.2, 4.4), line(37, 33, 42, 15, 5.0, 4.2), line(21, 41, 9, 32, 5.4, 4.4), line(29, 46, 29, 52, 13.0)],
    # the Shrines' blessings: three claws; a shield with a plate on it; a heart
    "Weird Blessing": [p for k in (-1, 0, 1) for p in (line(28 + k * 13 + 6, 7, 28 + k * 13 + 3, 28, 1.6, 6.4), line(28 + k * 13 + 3, 28, 28 + k * 13 - 7, 49, 6.4, 0.8))],
    "Gloomy Blessing": [line(10, 9, 46, 9, 3.4), line(10, 9, 10, 29, 3.4), line(46, 9, 46, 29, 3.4), line(10, 29, 28, 50, 3.4), line(46, 29, 28, 50, 3.4), poly((18, 16), (38, 16), (38, 27), (28, 39), (18, 27))],
    "Quiet Blessing": [disc(19, 20, 9.6), disc(37, 20, 9.6), poly((10.5, 24), (45.5, 24), (28, 47)), poly((19, 18), (37, 18), (37, 27), (19, 27))],
    # a bell, and its toll to both sides
    "Bell of Light": [disc(28, 9, 3.6), poly((24, 13), (32, 13), (37, 19), (39, 31), (45, 39), (11, 39), (17, 31), (19, 19)), line(9, 42, 47, 42, 3.2), disc(28, 47, 3.8),
                      line(8, 17, 5, 27, 2.6, 1.2), line(48, 17, 51, 27, 2.6, 1.2)],
    # a coin with a crack down it
    "Murphy's Curse": [lambda x, y: math.hypot(x - 28, y - 28) <= 21 and not 15.5 <= math.hypot(x - 28, y - 28) <= 17.6
                       and min(abs(x - 28 - 5 * (1 if int((y + 2) // 9) % 2 else -1) * (1 - 2 * abs(((y + 2) % 9) / 9 - 0.5))), 99) > 1.9],
    # a ghost
    "Spooky Blessing": [lambda x, y: (math.hypot(x - 28, y - 22) <= 14.5 and y <= 22 or 13.5 <= x <= 42.5 and 22 <= y <= 43 + 4 * math.cos((x - 28) * math.pi / 4.8))
                        and math.hypot((x - 22.5) / 0.8, y - 21) > 3.4 and math.hypot((x - 33.5) / 0.8, y - 21) > 3.4 and math.hypot(x - 28, (y - 30) / 1.3) > 3.0],
    # lightning, and the ring it goes out in
    "Cryptic Blessing": [ring(28, 28, 22, 3.0), poly((33, 9), (19, 30), (27, 30), (22, 47), (38, 25), (29, 25))],
    # one who stands here, and the light he was in there: four rays about nothing
    "Holy Blessing": [disc(39, 14, 5.4), poly((32, 22), (46, 22), (48, 36), (44, 37), (43, 50), (35, 50), (34, 37), (30, 36)), disc(14, 32, 2.2),
                      *[line(14 + 6 * x, 32 + 6 * y, 14 + 13 * x, 32 + 17 * y, 3.4, 0.8) for x, y in ((0, -1), (0, 1), (-1, 0), (0.9, 0))],
                      *[line(14 + 5 * x, 32 + 5 * y, 14 + 8 * x, 32 + 8 * y, 2.4, 0.8) for x, y in ((-1, -1), (1, -1), (-1, 1), (1, 1))]],
    # a map, and on it the way to a cross
    "Hidden Paths": [line(7, 13, 21, 8, 3.2), line(21, 8, 35, 13, 3.2), line(35, 13, 49, 8, 3.2), line(7, 48, 21, 43, 3.2), line(21, 43, 35, 48, 3.2), line(35, 48, 49, 43, 3.2),
                     line(7, 13, 7, 48, 3.2), line(49, 8, 49, 43, 3.2), disc(14, 38, 2.9), disc(20, 32, 2.6), disc(27, 33, 2.6), disc(32, 28, 2.6),
                     line(35, 17, 44, 25, 3.6), line(44, 16, 35, 26, 3.6)],
    # one at rest inside a ring
    "Serenity": [ring(28, 28, 23, 3.0), disc(28, 19, 4.4), poly((23, 25), (33, 25), (35, 34), (41, 41), (15, 41), (21, 34))],
    # one who sits in the light, its rays above him
    "Epiphany": [disc(28, 20, 4.6), poly((22, 26), (34, 26), (37, 38), (44, 46), (12, 46), (19, 38)), line(12, 47, 44, 47, 4.0),
                 *[line(28 + 11 * math.cos(a), 20 + 11 * math.sin(a), 28 + 18 * math.cos(a), 20 + 18 * math.sin(a), 2.6, 0.8) for a in (math.pi + k * math.pi / 6 for k in range(7))]],
    # the staff aslant, and what it sweeps through on either side
    "Staff Sweep": [line(12, 50, 44, 6, 3.2), disc(44, 6, 3.4), disc(12, 50, 3.0),
                    *[line(28 + 21 * math.cos(b + k * 0.11), 28 + 21 * math.sin(b + k * 0.11), 28 + 21 * math.cos(b + (k + 1) * 0.11), 28 + 21 * math.sin(b + (k + 1) * 0.11), 1.0 + k * 0.32, 1.0 + (k + 1) * 0.32)
                      for b in (-0.5, 2.64) for k in range(13)]],
    # the hand, and the sweep before it
    "Sweeping Palm": [disc(23, 38, 7.0), line(18, 36, 16, 23, 3.6, 3.0), line(22, 34, 22, 20, 3.8, 3.2), line(26, 34, 28, 21, 3.8, 3.2), line(29, 37, 33, 26, 3.6, 3.0), line(18, 41, 10, 35, 3.8, 3.0),
                      *[line(26 + 24 * math.cos(a), 34 + 26 * math.sin(a), 26 + 24 * math.cos(a + 0.12), 34 + 26 * math.sin(a + 0.12), 1.5 + k * 0.28, 1.5 + (k + 1) * 0.28)
                        for k, a in ((k, -2.4 + k * 0.12) for k in range(20))]],
    # the hand, and what drips from it into a pool
    "Acid Touch": [disc(28, 24, 6.4), line(23, 22, 20, 9, 3.4, 2.8), line(27, 20, 26, 5, 3.6, 3.0), line(31, 20, 32, 6, 3.6, 3.0), line(34, 22, 37, 11, 3.2, 2.6), line(23, 27, 14, 21, 3.4, 2.8),
                   *[p for x, y in ((21, 38), (29, 40), (36, 36)) for p in (disc(x, y, 2.4), poly((x - 1.9, y - 1), (x, y - 6.5), (x + 1.9, y - 1)))],
                   *[line(28 - w, y, 28 + w, y, 1.6) for w, y in ((13, 46), (18, 48.5), (12, 51))]],
    # two of them, the one behind with a staff
    "Spirit of the Order": [disc(20, 17, 4.6), poly((13, 24), (27, 24), (29, 38), (26, 50), (14, 50), (11, 38)), disc(37, 13, 3.6), poly((33, 19), (42, 19), (44, 31), (42, 43), (33, 43), (32, 30)),
                            line(48, 8, 48, 48, 1.6), line(42, 24, 48, 27, 1.8)],
    # the hand, and what bursts out from behind it
    "Bursting Palm": [disc(28, 35, 5.4), line(24, 33, 22, 24, 3.0, 2.4), line(27, 31, 27, 21, 3.2, 2.6), line(31, 31, 32, 22, 3.2, 2.6), line(33, 34, 37, 26, 2.8, 2.2), line(24, 38, 17, 33, 3.0, 2.4),
                      *[poly((28 + 17 * math.cos(a - 0.13), 30 + 17 * math.sin(a - 0.13)), (28 + r * math.cos(a), 30 + r * math.sin(a)), (28 + 17 * math.cos(a + 0.13), 30 + 17 * math.sin(a + 0.13)))
                        for r, a in ((26 if k % 2 else 22, k * math.pi / 8 + 0.2) for k in range(16))]],
    # the hand, and the wind about it
    "Cyclone Palm": [disc(28, 34, 5.6), line(24, 32, 22, 22, 3.0, 2.4), line(27, 30, 27, 19, 3.2, 2.6), line(31, 30, 32, 20, 3.2, 2.6), line(33, 33, 37, 24, 2.8, 2.2), line(24, 37, 17, 32, 3.0, 2.4),
                     *[line(28 + 21 * math.cos(b + a), 29 + 21 * math.sin(b + a), 28 + 21 * math.cos(b + a + 0.12), 29 + 21 * math.sin(b + a + 0.12), 1.2 + k * 0.32, 1.2 + (k + 1) * 0.32)
                       for b in (0, 2.0944, 4.1888) for k, a in ((k, k * 0.12) for k in range(13))]],
    # Gloom Rush (Flurry's row): the bat, and the lines of its flight behind it
    "Flurry": [disc(36, 25, 5.2), poly((32, 22), (31, 14), (36, 20)), poly((37, 20), (42, 14), (41, 22)), poly((33, 24), (22, 8), (17, 19), (10, 20), (18, 26), (17, 33), (25, 30), (32, 30)),
               poly((40, 24), (50, 12), (51, 22), (54, 27), (49, 30), (47, 36), (39, 30)), line(29, 37, 8, 45, 2.8, 0.8), line(35, 38, 16, 50, 2.8, 0.8), line(41, 38, 28, 51, 2.8, 0.8)],
    # two hands, one behind the other, and the bolt in the second
    "Storm Palm": [disc(17, 34, 6.0), line(13, 32, 11, 21, 3.2, 2.6), line(17, 30, 17, 18, 3.4, 2.8), line(21, 31, 23, 20, 3.2, 2.6), line(12, 37, 5, 32, 3.2, 2.6),
                   poly((42, 5), (29, 27), (37, 27), (30, 51), (51, 21), (41, 21), (50, 5))],
    # a man of light, its rays about him
    "Arcane Form": [disc(28, 16, 5.0), poly((20, 23), (36, 23), (40, 36), (34, 34), (35, 50), (29, 50), (28, 40), (27, 50), (21, 50), (22, 34), (16, 36)),
                    *[line(28 + 17 * math.cos(a), 27 + 17 * math.sin(a), 28 + 25 * math.cos(a), 27 + 25 * math.sin(a), 3.0, 0.8) for a in (k * math.pi / 5 + math.pi / 2 + math.pi / 5 for k in range(9))]],
    # a jester's cap with its three bells
    "Jester's Gambit": [poly((16, 40), (12, 27), (6, 26), (12, 16), (21, 17), (25, 26), (28, 10), (31, 26), (35, 17), (44, 16), (50, 26), (44, 27), (40, 40)),
                        disc(6, 29, 3.6), disc(50, 29, 3.6), disc(28, 8, 3.8), line(14, 46, 42, 46, 5.0)],
    # a serpent reared, its tongue out
    "Doom Serpents": [*[line(28 + 11 * math.sin(k * 0.42), 50 - k * 2.6, 28 + 11 * math.sin((k + 1) * 0.42), 50 - (k + 1) * 2.6, 2.2 + k * 0.32, 2.5 + k * 0.32) for k in range(13)],
                      poly((14, 14), (22, 7), (34, 9), (38, 14), (33, 20), (20, 21)), line(37, 14, 45, 11, 1.8, 1.2), line(45, 11, 50, 7, 1.4, 1.0), line(45, 11, 51, 13, 1.4, 1.0)],
    # a spark with its rays, and a bolt from it
    "Familiar": [disc(24, 22, 7.0), *[line(24 + 9 * math.cos(a), 22 + 9 * math.sin(a), 24 + 17 * math.cos(a), 22 + 17 * math.sin(a), 3.4, 0.8)
                                      for a in (k * math.pi / 4 + 0.2 for k in range(8) if k != 1)],
                 poly((33, 28), (44, 35), (39, 38), (50, 50), (35, 41), (40, 37))],
    # a hole, and arrows into it from four sides
    "Void Rift": [ring(28, 28, 9.5, 3.4), *[p for x, y in ((5, 5), (51, 5), (5, 51), (51, 51)) for p in arrow(x, y, 28 + (x - 28) * 0.5, 28 + (y - 28) * 0.5, 3.0, 8.0, 0)]],
    # an open eye over a flame
    "Sentinel": [poly((4, 24), (14, 13), (28, 8), (42, 13), (52, 24), (45, 24), (38, 18), (28, 15), (18, 18), (11, 24)),
                 poly((4, 24), (14, 35), (28, 40), (42, 35), (52, 24), (45, 24), (38, 30), (28, 33), (18, 30), (11, 24)), disc(28, 24, 6.4),
                 line(28, 43, 28, 51, 1.2, 4.2), line(17, 42, 15, 49, 1.0, 3.2), line(39, 42, 41, 49, 1.0, 3.2)],
    # a ball coming down in an arc, the splash under it
    "Magma Spit": [disc(36, 21, 7.5), line(27, 14, 17, 17, 2.8, 2.2), line(14, 20, 9, 30, 2.2, 1.2), poly((12, 44), (20, 40), (36, 38), (48, 41), (50, 45), (40, 49), (18, 49)),
                   line(22, 36, 17, 29, 2.8, 1.4), line(47, 36, 51, 30, 2.8, 1.4)],
    # three shields side by side
    "Bastion": [poly((4, 14), (11, 11), (15, 13), (15, 36), (11, 40), (6, 33), (4, 26)), poly((52, 14), (45, 11), (41, 13), (41, 36), (45, 40), (50, 33), (52, 26)),
                poly((18, 12), (28, 8), (38, 12), (38, 30), (34, 40), (28, 47), (22, 40), (18, 30))],
    # a shield, and the way it takes from one to the next
    "Ricochet Shield": [poly((6, 8), (15, 4), (24, 8), (24, 19), (20, 26), (15, 31), (10, 26), (6, 19)),
                        line(27, 30, 38, 42, 3.4), line(38, 42, 48, 24, 3.4), line(48, 24, 42, 27, 3.0), line(48, 24, 50, 31, 3.0)],
    # a shield before a wall
    "Shield Wall": [line(5, y, 12, y, 2.4) for y in (13, 24, 35, 46)] + [line(44, y, 51, y, 2.4) for y in (13, 24, 35, 46)] +
                   [line(9, 13, 9, 24, 2.4), line(6, 24, 6, 35, 2.4), line(9, 35, 9, 46, 2.4), line(47, 13, 47, 24, 2.4), line(50, 24, 50, 35, 2.4),
                    line(47, 35, 47, 46, 2.4), line(17, 46, 22, 46, 2.4), line(34, 46, 39, 46, 2.4),
                    poly((16, 13), (28, 8), (40, 13), (40, 30), (35, 40), (28, 47), (21, 40), (16, 30))],
    # a shield split from top to foot
    "Sunder": [poly((9, 11), (26, 7), (22, 18), (28, 25), (21, 33), (24, 48), (13, 38), (9, 26)),
               poly((32, 7), (48, 11), (48, 26), (44, 38), (31, 48), (28, 34), (35, 26), (29, 17))],
    # a cleaver, the air cut three times behind it
    "Cleaver Frenzy": [poly((14, 24), (36, 7), (47, 21), (31, 34), (26, 29), (22, 32)), line(24, 31, 11, 45, 5.4),
                       line(20, 49, 42, 38, 1.4, 2.8), line(28, 51, 47, 41, 1.4, 2.8), line(36, 53, 50, 46, 1.4, 2.4)],
    # a sword and an axe crossed
    "Weapon Master": [line(12, 9, 38, 40, 2.4, 4.6), line(33, 45, 44, 35, 3.0), line(39, 41, 45, 48, 4.0),
                      line(40, 14, 14, 47, 3.4), poly((32, 13), (38, 5), (50, 12), (50, 24), (42, 27), (39, 19))],
    # a horned skull at a run
    "Horned Charge": [disc(33, 30, 8.5), poly((27, 34), (39, 34), (36, 46), (30, 46)), line(26, 25, 17, 21, 5.5, 4.0), line(17, 21, 15, 10, 4.0, 1.0),
                      line(40, 25, 47, 21, 5.5, 4.0), line(47, 21, 48, 10, 4.0, 1.0), line(7, 30, 20, 30, 2.6, 1.0),
                      line(5, 37, 22, 37, 2.6, 1.0), line(9, 44, 24, 44, 2.6, 1.0)],
    # a skull under a crown, two swords crossed behind it
    "King's Guard": [line(7, 12, 47, 47, 2.4, 3.6), line(49, 12, 9, 47, 2.4, 3.6), poly((18, 18), (18, 7), (23, 12), (28, 5), (33, 12), (38, 7), (38, 18)),
                     poly((17, 21), (39, 21), (41, 29), (36, 35), (35, 43), (21, 43), (20, 35), (15, 29))],
    # a skeleton's hand raised to swear
    "Oath of Service": [line(20, 7, 21, 15, 4.0), line(27, 5, 27, 14, 4.0), line(34, 6, 33, 15, 4.0), line(41, 10, 39, 17, 3.8),
                        line(21, 18, 22, 24, 4.0), line(27, 17, 28, 24, 4.0), line(33, 18, 33, 24, 4.0), line(39, 20, 37, 26, 3.8), line(12, 21, 20, 30, 4.4),
                        poly((21, 27), (38, 27), (36, 37), (24, 37)), line(25, 40, 24, 51, 4.4), line(34, 40, 35, 51, 4.4)],
    # a horned helm, its visor two slits, over a broken sword
    "Fallen Knight": [poly((17, 13), (28, 8), (39, 13), (40, 22), (31, 22), (31, 25), (39, 25), (37, 33), (28, 38), (19, 33), (17, 25), (25, 25), (25, 22), (16, 22)),
                      line(16, 18, 8, 14, 4.6, 3.6), line(8, 14, 7, 4, 3.6, 1.0), line(40, 18, 48, 14, 4.6, 3.6), line(48, 14, 49, 4, 3.6, 1.0),
                      line(8, 47, 25, 47, 3.8), line(31, 44, 47, 40, 3.8, 1.2), line(14, 42, 14, 52, 3.0)],
    # his crown, tall and broken, over two eyes in the dark
    "The Mad King": [poly((9, 34), (7, 12), (16, 22), (20, 7), (27, 20), (31, 11), (36, 21), (44, 9), (49, 14), (47, 34)), line(10, 39, 46, 39, 4.0),
                     poly((14, 45), (25, 48), (22, 52), (15, 50)), poly((42, 45), (31, 48), (34, 52), (41, 50))],
    # the axe come down on the block
    "Headsman's Blow": [poly((17, 37), (45, 37), (42, 52), (20, 52)), line(9, 6, 34, 27, 3.6), poly((24, 25), (36, 12), (44, 17), (46, 27), (40, 34), (30, 35)), line(8, 41, 13, 45, 2.4), line(6, 49, 13, 50, 2.4)],
    # a horn blown, its call going out
    "Rallying Yell": [line(4, 23, 4, 33, 3.2), poly((6, 26), (6, 30), (18, 32), (32, 43), (32, 13), (18, 24)), line(39, 28, 51, 28, 3.0), line(38, 18, 49, 11, 3.0), line(38, 38, 49, 45, 3.0)],
    # a great drop of blood falling from a blade
    "Warlord's Due": [poly((28, 25), (36, 38), (36, 45), (28, 51), (20, 45), (20, 38)), line(6, 15, 40, 15, 6.0), poly((40, 12), (51, 15), (40, 18)), line(12, 8, 12, 22, 3.4), line(3, 15, 8, 15, 4.0),
                      line(27, 18, 27, 21, 3.0)],
    # a plate in the floor, three arrows flying out of it
    "Arrow Trap": [poly((28, 34), (49, 43), (28, 52), (7, 43)), line(28, 32, 28, 12, 2.8), poly((28, 3), (23, 13), (33, 13)), line(20, 32, 11, 18, 2.8), poly((6, 10), (6, 21), (15, 16)),
                   line(36, 32, 45, 18, 2.8), poly((50, 10), (50, 21), (41, 16))],
    # an arrow one way, and she the other
    "Fall Back": [poly((51, 16), (38, 7), (38, 25)), line(39, 16, 10, 16, 4.0), line(10, 16, 5, 10, 3.0), line(10, 16, 5, 22, 3.0),
                  line(30, 32, 20, 41, 4.4), line(20, 41, 30, 50, 4.4), line(46, 32, 36, 41, 4.4), line(36, 41, 46, 50, 4.4)],
    # a knife, and two cuts
    "Quick Cut": [poly((49, 6), (44, 22), (30, 36), (24, 30), (38, 14)), line(20, 27, 33, 40, 3.8), line(25, 35, 15, 45, 4.8), poly((6, 26), (24, 5), (12, 28)), poly((30, 50), (51, 30), (33, 54))],
    # a bat, and a blade under it
    "Bat Dance": [poly((28, 12), (33, 18), (44, 10), (53, 24), (46, 22), (42, 29), (36, 25), (28, 33), (20, 25), (14, 29), (10, 22), (3, 24), (12, 10), (23, 18)), poly((24, 9), (27, 14), (23, 16)), poly((32, 9), (33, 16), (29, 14)),
                  poly((52, 40), (22, 47), (22, 41)), line(20, 37, 20, 51, 3.4), line(12, 45, 19, 44, 4.4)],
    # three blades crossing the same way, and what they leave
    "Thousand Cuts": [poly((6, 16), (40, 6), (52, 5), (44, 13), (10, 22)), poly((6, 32), (40, 22), (52, 21), (44, 29), (10, 38)), poly((6, 48), (40, 38), (52, 37), (44, 45), (10, 54))],
    # a pair of lips, and a drop of blood
    "Succubus' Kiss": [poly((5, 24), (18, 12), (28, 17), (38, 12), (51, 24), (38, 22), (28, 25), (18, 22)), poly((7, 27), (18, 26), (28, 29), (38, 26), (49, 27), (38, 38), (28, 40), (18, 38)),
                       disc(28, 49, 4.0), poly((28, 41), (32, 48), (24, 48))],
    # what is left of a woman in the smoke, and she herself a way off
    "Fade": [disc(13, 14, 4.0), line(7, 23, 19, 23, 2.6), line(9, 30, 17, 30, 2.6), line(10, 37, 16, 37, 2.6), line(9, 44, 11, 44, 2.6), line(16, 44, 18, 44, 2.6),
             line(22, 30, 27, 30, 2.4), line(30, 30, 34, 30, 2.4), disc(45, 11, 5.4), poly((37, 19), (53, 19), (50, 36), (52, 51), (46.5, 51), (45, 38), (43.5, 51), (38, 51), (40, 36))],
    # a man's back, and a knife going into it
    "Backstab": [disc(19, 12, 6.0), poly((8, 21), (30, 21), (27, 50), (11, 50)), poly((25, 37), (43, 24), (46, 29)), line(41, 20, 49, 32, 3.6), line(46, 26, 53, 21, 4.6)],
    # a blade, and venom dripping from it
    "Venom Edge": [poly((50, 5), (46, 20), (25, 41), (15, 31), (36, 10)), line(12, 26, 30, 44, 4.0), line(18, 38, 8, 48, 5.0), disc(38, 40, 4.0), poly((38, 29), (42, 39), (34, 39)), disc(48, 50, 4.6), poly((48, 37), (52.5, 49), (43.5, 49))],
    # an arrow made of a bone
    "Bone Arrow": [poly((49, 7), (45, 24), (32, 11)), line(39, 17, 16, 40, 5.0), disc(11, 38, 5.0), disc(18, 45, 5.0), disc(33, 17, 3.4), disc(39, 23, 3.4)],
    # a man running for his life, the air behind him
    "Rout": [disc(37, 11, 5.2), line(34, 18, 28, 32, 8.0, 6.4), line(35, 20, 43, 27, 3.8), line(43, 27, 49, 22, 3.2), line(33, 20, 23, 20, 3.8), line(23, 20, 19, 27, 3.2),
             line(29, 32, 39, 37, 5.0, 4.4), line(39, 37, 38, 48, 4.4, 3.8), line(28, 32, 23, 42, 5.0, 4.4), line(23, 42, 12, 43, 4.2, 3.4),
             line(5, 14, 19, 14, 2.4), line(4, 33, 16, 33, 2.4), line(8, 24, 14, 24, 2.4)],
    # a man's chest and arms of plates
    "Iron Skin": [disc(28, 11, 5.5), poly((14, 18), (42, 18), (49, 25), (45, 38), (40, 37), (41, 28), (15, 28), (16, 37), (11, 38), (7, 25)),
                  poly((17, 30), (39, 30), (37, 36), (19, 36)), poly((19, 38), (37, 38), (36, 43), (20, 43)), poly((20, 45), (36, 45), (35, 50), (21, 50))],
    # an arrow bursting on what is right before it
    "Point Blank": arrow(9, 47, 30, 26, head=9.0, feather=7.0) +
                   [line(33 + 5 * math.cos(math.radians(t)), 23 + 5 * math.sin(math.radians(t)),
                         33 + 15 * math.cos(math.radians(t)), 23 + 15 * math.sin(math.radians(t)), 4.4, 1.0)
                    for t in (-135, -100, -72, -45, -18, 10, 45)],
}


def draw(name, plate):
    """-> the emblem on a plate ((w, h, rows) of palette numbers, 56 x 56 or smaller)"""
    w, h, rows = plate[0], plate[1], [list(r) for r in plate[2]]
    parts = EMBLEMS[name]
    kx, ky = 56.0 / w, 56.0 / h

    def cover(x, y):   # of 16 points in the pixel
        return sum(any(p((x + (i + 0.5) / 4) * kx, (y + (j + 0.5) / 4) * ky) for p in parts) for i in range(4) for j in range(4))
    on = [[cover(x, y) >= 8 for x in range(w)] for y in range(h)]
    for y in range(h):
        for x in range(w):
            if on[y][x]:
                below = y + 1 >= h or not on[y + 1][x] or x + 1 >= w or not on[y][x + 1]
                rows[y][x] = EDGE if below and w > 40 else WHITE
            elif (y and x and on[y - 1][x - 1]) or (y > 1 and x > 1 and on[y - 2][x - 2] and w > 40):
                if rows[y][x] is not None:
                    rows[y][x] = SHADOW
    return w, h, rows
