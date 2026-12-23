#!/usr/bin/env python3
"""The four classes' skill tree pages (tools/engine_pack.py --classes diablo2; docs/CLASS_TREES.md), made from the player's
own Diablo II: 1.14d's pages (data\\global\\ui\\spells\\skltree_?_back.dc6) have their class's squares and arrows carved into
the stone, so a new class needs its own.

- The stone is quilted from the stock pages' empty squares: those skilldesc.txt puts no skill on and no arrow
  (skills.txt's reqskill1 to 3) crosses.
- The square carved for a skill is the stock pages' own: the median of what every stock square does to the stone it is
  cut in, in which the stones' grain cancels out.
- An arrow runs from each prerequisite to its skill, as the stock ones do.
- The frame, the page's tab, the tabs behind it and the close button's square are the stock ones.

Every page is drawn from the skills packed, so a skill added later gets its square and arrows by itself.
"""
import random
import statistics

X0, Y0, DX, DY = 15, 14, 69, 68   # a square's icon (48 x 48) on the page: its first column and row, and the pitch
CELL = (5, 8, 72, 74)             # the area a square is carved in: it starts 5 and 8 before the icon
STOCK = {"ama": "a", "sor": "s", "nec": "n", "pal": "p", "bar": "b", "dru": "d", "ass": "i"}
CLOSE = {"left": 1, "middle": 2, "right": 3}
CLOSE_X = {"left": 10, "middle": 95, "right": 166}   # the close button's square, 38 x 38, from row 379
CLOSE_Y, CLOSE_N = 379, 38


def page(frames, k):
    g = [[None] * 320 for _ in range(432)]
    for n, (x0, y0) in enumerate(((0, 0), (256, 0), (0, 256), (256, 256))):
        for y, row in enumerate(frames[k * 4 + n][2]):
            g[y0 + y][x0:x0 + len(row)] = row
    return g


def crossed(a, b):
    """the squares an arrow from square a to square b (row, column) runs over"""
    n = 8 * max(abs(a[0] - b[0]), abs(a[1] - b[1]), 1)
    return {(round(a[0] + (b[0] - a[0]) * i / n), round(a[1] + (b[1] - a[1]) * i / n)) for i in range(n + 1)}


def stock_squares(skills, descs):
    """{(class, page): ({squares with a skill}, {squares an arrow crosses})} of 1.14d's trees"""
    at = {d["skilldesc"]: d for d in descs}
    place, out = {}, {}
    for s in skills:
        d = at.get(s.get("skilldesc"))
        if s.get("charclass") in STOCK and d and (d.get("SkillPage") or "0") != "0":
            place[s["skill"]] = (s["charclass"], int(d["SkillPage"]), (int(d["SkillRow"]), int(d["SkillColumn"])))
    for s in skills:
        if s["skill"] not in place:
            continue
        c, p, sq = place[s["skill"]]
        have, arrows = out.setdefault((c, p), (set(), set()))
        have.add(sq)
        for r in ("reqskill1", "reqskill2", "reqskill3"):
            q = place.get(s.get(r) or "")
            if q and q[:2] == (c, p):
                arrows |= crossed(q[2], sq)
    return out


def corner(sq):
    return X0 + (sq[1] - 1) * DX - CELL[0], Y0 + (sq[0] - 1) * DY - CELL[1]


class Maker:
    def __init__(self, read_dc6, palette, skills, descs):
        """read_dc6(letter): a stock file's frames; palette: act 1's pal.dat (blue, green, red); skills, descs: 1.14d's rows"""
        self.rgb = [(palette[i * 3 + 2], palette[i * 3 + 1], palette[i * 3]) for i in range(256)]
        self.lum = [(r * 30 + g * 59 + b * 11) / 100 for r, g, b in self.rgb]
        self.stock = {c: read_dc6(l) for c, l in STOCK.items()}
        used = stock_squares(skills, descs)
        self.blank, carved = [], []
        for (c, p), (have, arrows) in sorted(used.items()):
            g = page(self.stock[c], p)
            for row in range(1, 7):
                for col in range(1, 4):
                    x, y = corner((row, col))
                    cell = [[self.lum[g[y + j][x + i] or 0] for i in range(CELL[2])] for j in range(CELL[3])]
                    if (row, col) in have:
                        carved.append(cell)
                    elif (row, col) not in arrows and row < 6:   # row 6 may hold the close button
                        self.blank.append(cell)
        # the greys of the stone alone, nearest first by brightness: a coloured speck never comes out of the mixing
        greys = [i for i in range(256) if max(self.rgb[i]) - min(self.rgb[i]) <= 10]
        self.near = [min(greys, key=lambda i: abs(self.lum[i] - v)) for v in range(256)]
        self.base = statistics.mean(v for b in self.blank for r in b for v in r)
        n = [statistics.mean(v for r in c for v in r) for c in carved]
        self.carve = [[statistics.median(c[j][i] - m for c, m in zip(carved, n)) for i in range(CELL[2])]
                      for j in range(CELL[3])]
        # beyond the carving's own lines the median is only noise, and down the middle, away from its top and bottom
        # lines, what is left of the stock arrows
        self.carve = [[v if abs(v) > 6 and not (12 <= i <= 42 and not (5 <= j <= 12 or 54 <= j <= 63)) else 0
                       for i, v in enumerate(r)] for j, r in enumerate(self.carve)]

    def stone(self, seed):
        """226 x 432 of quilted stone: overlapping blank squares, each fading into the last over 16 pixels"""
        rnd = random.Random(seed)
        w, h, f = 240, 440, 16
        acc = [[0.0] * w for _ in range(h)]
        wt = [[0.0] * w for _ in range(h)]
        edge = lambda i, n: min(1.0, (min(i, n - 1 - i) + 0.5) / f)
        for y0 in range(-20, h, CELL[3] - f):
            for x0 in range(-20, w, CELL[2] - f):
                b = rnd.choice(self.blank)
                mean = statistics.mean(v for r in b for v in r)
                for j in range(CELL[3]):
                    for i in range(CELL[2]):
                        x, y = x0 + i, y0 + j
                        if 0 <= x < w and 0 <= y < h:
                            k = edge(i, CELL[2]) * edge(j, CELL[3])
                            acc[y][x] += k * (b[j][i] - mean)
                            wt[y][x] += k * k
        return [[self.base + a / max(t, 1e-6) ** 0.5 for a, t in zip(ar, tr)] for ar, tr in zip(acc, wt)]

    def arrow(self, s, a, b):
        """a groove from square a's middle to just above (or beside) square b's icon, with a head"""
        ax, ay = X0 + (a[1] - 1) * DX + 21, Y0 + (a[0] - 1) * DY + 24
        bx, by = X0 + (b[1] - 1) * DX + 21, Y0 + (b[0] - 1) * DY + 24
        dx, dy = bx - ax, by - ay
        n = (dx * dx + dy * dy) ** 0.5
        ux, uy = dx / n, dy / n
        end = n - 24 / max(abs(ux), abs(uy)) - 1   # the icon's edge along the way
        for y in range(max(0, int(min(ay, by)) - 14), min(432, int(max(ay, by)) + 14)):
            for x in range(max(0, int(min(ax, bx)) - 14), min(226, int(max(ax, bx)) + 14)):
                t, o = (x - ax) * ux + (y - ay) * uy, (x - ax) * -uy + (y - ay) * ux
                if t < 0 or t > end:
                    continue
                half = 3.5 if t < end - 16 else (end - t) * 10 / 16
                if abs(o) <= half:
                    s[y][x] = s[y][x] * 0.32 + 4
                elif abs(o) <= half + 1 and o < 0:
                    s[y][x] = min(255, s[y][x] + 22)

    def make(self, pages, seed, third=True):
        """pages: three of ({squares}, [(from, to)]); third: whether the class has a third tree, whose tab is else left out; -> (the file's 16 frames, the close button's column on each page)"""
        frames = [(f[0], f[1], [list(r) for r in f[2]]) for f in self.stock["sor"][:4]]
        if not third:
            # the third page's tab, rows 108 to 215 under the points' box: plain dark stone in its place (clear, the world
            # showed through beside Diablo II's panel frame), in shadow towards its edges
            s = self.stone("%s:tab" % seed)
            for f in (0, 1):
                rows = frames[f][2][108:216]
                for y, row in enumerate(rows):
                    for x in range(len(row)):
                        near = min(x + 1, len(row) - x, y + 1, len(rows) - y, 12) / 12
                        v = s[y][x % 226] * (0.18 + 0.27 * near) if f == 0 else s[y][(x + 100) % 226] * (0.18 + 0.27 * near)
                        row[x] = self.near[max(0, min(255, int(v + 0.5)))]
        closes = []
        for k, (squares, arrows) in enumerate(pages, 1):
            g = page(self.stock["sor"], k)
            s = self.stone("%s:%d" % (seed, k))
            for sq in squares:
                x0, y0 = corner(sq)
                for j, r in enumerate(self.carve):
                    for i, v in enumerate(r):
                        if 0 <= y0 + j < 432 and 0 <= x0 + i < 226:
                            s[y0 + j][x0 + i] += v
            for a, b in arrows:
                self.arrow(s, a, b)
            free = [c for c in ("left", "middle", "right") if (6, CLOSE[c]) not in squares]
            close = free[-1] if free else sorted(CLOSE)[0]
            closes.append(close)
            # inside the stock page's frame; its tab keeps the stock stone, met over 14 pixels
            for y in range(5, 425):
                tab = g[y][230] is not None
                for x in range(6, 224 if tab else 219):
                    v = s[y][x]
                    if tab and x > 209:
                        q = (x - 209) / 15
                        v = v * (1 - q) + self.lum[g[y][x] or 0] * q
                    g[y][x] = self.near[max(0, min(255, int(v + 0.5)))]
            sg = page(self.stock["sor"], 1)   # its first page has the close button's square on the left
            for y in range(CLOSE_N):
                for x in range(CLOSE_N):
                    g[CLOSE_Y + y][CLOSE_X[close] + x] = sg[CLOSE_Y + y][CLOSE_X["left"] + x]
            for x0, y0, w, h in ((0, 0, 256, 256), (256, 0, 64, 256), (0, 256, 256, 176), (256, 256, 64, 176)):
                frames.append((w, h, [g[y][x0:x0 + w] for y in range(y0, y0 + h)]))
        return frames, closes
