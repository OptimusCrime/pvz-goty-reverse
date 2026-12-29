#!/usr/bin/env python3
"""Software drawing, picture files and fonts of the framework, run in the emulator on small pictures made here and on
files of the user's own archive, and compared with our own sums. Nothing from the archive is shown or stored, only counts.

  python tools/pixel_rules.py
"""
import math, random, struct, zlib
from concurrent.futures import ProcessPoolExecutor
from framework_rules import machine, string, told, halves
APP, WHITE, FREE_CODE = 0x731CDC, 0x7AACA8, 0x0EFF0800
ADD_PICTURE, REMOVE_PICTURE, ADD_SURFACE = 0x5E0C30, 0x5E0CC0, 0x564F20
PICTURE, SCREEN_PICTURE = 0x5ABDC0, 0x571BD0

def argb(p): return p >> 24, p >> 16 & 255, p >> 8 & 255, p & 255
def pack(a, r, g, b): return a << 24 | r << 16 | g << 8 | b
def over(d, s, c=(255, 255, 255, 255)):  # exact sum, no rounding: colour c is red, green, blue, alpha
    da, *dc = (v / 255 for v in argb(d)); sa, *sc = (v / 255 for v in argb(s)); sa *= c[3] / 255; a = sa + da * (1 - sa)
    return [255 * a] + [255 * (x * (k / 255) * sa + y * da * (1 - sa)) / a if a else 0 for x, y, k in zip(sc, dc, c)]
def off(p, exact): return max(abs(x - y) for x, y in zip(argb(p), exact))

class Paper:
    """The framework's pictures with just enough of the program and of DirectDraw around them."""
    def __init__(self):
        self.m = m = machine(); self.app = app = m.alloc(0x900); m.put(APP, app); m.write(app + 0x11D, bytes(min(i, 255) for i in range(512))); m.put(WHITE, 255, 255, 255, 255)
        for a in (ADD_PICTURE, REMOVE_PICTURE, ADD_SURFACE): m.replace(a, lambda x: x.ret(0, 4))
        m.call(0x51EE30)  # table of the triangle drawers
    def ints(self, *v): a = self.m.alloc(4 * len(v)); self.m.put(a, *v); return a
    def picture(self, w, h, px, clear=False):
        m = self.m; a = m.alloc(0xA0); m.call(PICTURE, ecx=a); p = m.alloc(4 * (w * h + 1)); m.write(p, struct.pack(f"<{w * h}I", *px)); m.put(p + 4 * w * h, 0x4BEEFADE)
        m.put(a + 0x24, w, h); m.put(a + 0x38, p); m.write(a + 0x50, bytes((1, clear, clear))); return a
    def pixels(self, a): m = self.m; n = m.u32(a + 0x24) * m.u32(a + 0x28); return struct.unpack(f"<{n}I", m.read(m.u32(a + 0x38), 4 * n))
    def do(self, a, slot, *args): m = self.m; return m.call(m.u32(m.u32(a) + 4 * slot), *args, ecx=a, limit=0)
    def surface(self, w, h, px, bits):
        """A picture on a card's surface of 16 (565) or 32 bits; the surface itself is ours."""
        m = self.m; masks = (0xF800, 0x7E0, 0x1F) if bits == 16 else (0xFF0000, 0xFF00, 0xFF); shifts = (11, 5, 0) if bits == 16 else (16, 8, 0); wide = (5, 6, 5) if bits == 16 else (8, 8, 8)
        dd = m.alloc(0xD80); m.put(self.app + 0x3A0, dd); m.put(dd + 4, bits, *masks, *wide, *shifts, self.app)
        for i, n in enumerate(wide): top = (1 << n) - 1; m.put(dd + 0xD0 + 4 * i, self.ints(*(min(v, top) for v in range(2 * top + 1))))
        for i, k in enumerate(masks): m.put(dd + 0xDC + 0x400 * i, *(v * k // 255 & k for v in range(256)))
        a = m.alloc(0x100); m.call(SCREEN_PICTURE, dd, ecx=a); m.put(a + 0x24, w, h); at = m.alloc(w * h * bits // 8 + 8); m.write(at, b"".join(v.to_bytes(bits // 8, "little") for v in px)); com, vt = m.alloc(4), m.alloc(0x90); m.put(com, vt); m.put(a + 0x70, com)
        def lock(x): d = x.arg(2); x.put(d + 0x10, w * bits // 8); x.put(d + 0x24, at); x.put(d + 0x54, bits, *masks); x.ret(0, 20)
        for slot, fn in ((25, lock), (32, lambda x: x.ret(0, 8)), (2, lambda x: x.ret(0, 4))): code = FREE_CODE + 16 * slot; m.put(vt + 4 * slot, code); m.replace(code, fn)
        return a, lambda: [int.from_bytes(m.read(at + i * bits // 8, bits // 8), "little") for i in range(w * h)]

def noise(r, n, alpha=None): return [r.getrandbits(24) | (r.getrandbits(8) if alpha is None else alpha) << 24 for _ in range(n)]

def blending(_):
    q = Paper(); r = random.Random(1); out = []; n = 32; rect = q.ints(0, 0, n, n)
    for name, ground, colour in (("on solid", 255, None), ("on solid, coloured", 255, (200, 100, 255, 180)), ("on half clear", None, None), ("on half clear, coloured", None, (90, 90, 90, 220))):
        d, s = noise(r, n * n, ground), noise(r, n * n); a = q.picture(n, n, d, ground is None); q.do(a, 9, q.picture(n, n, s, True), 0, 0, rect, q.ints(*colour) if colour else WHITE, 0); got = q.pixels(a)
        out.append(f"{name}: off by at most {max(off(p, over(x, y, colour or (255,) * 4)) for p, x, y in zip(got, d, s) if p >> 24 > 31):.1f}")
    a = q.picture(2, 1, [0, 0xFF000000], True); q.do(a, 9, q.picture(2, 1, [0xFFFFFFFF] * 2), 0, 0, q.ints(0, 0, 2, 1), WHITE, 0); out.append("solid white on clear and on black in a picture with alpha: " + " ".join(f"{p:08x}" for p in q.pixels(a)))
    a = q.picture(2, 1, [0xFF000000] * 2); q.do(a, 9, q.picture(2, 1, [0xFFFFFFFF] * 2), 0, 0, q.ints(0, 0, 2, 1), WHITE, 0); out.append("in one without: " + " ".join(f"{p:08x}" for p in q.pixels(a)))
    d, s = noise(r, n * n), noise(r, n * n); a = q.picture(n, n, d, True); q.do(a, 9, q.picture(n, n, s, True), 0, 0, rect, WHITE, 1)
    out.append("added: every pixel is ground + colour x alpha / 256, at most 255, alpha of the ground kept: " + str(all(p == pack(x >> 24, *(min(255, u + (v * (y >> 24) >> 8)) for u, v in zip(argb(x)[1:], argb(y)[1:]))) for p, x, y in zip(q.pixels(a), d, s))))
    a = q.picture(n, n, d, True); before = q.pixels(a); s = q.picture(n, n, s, True)
    for slot, args in ((15, (s, 0, 0, rect, WHITE, 0)), (16, (s, rect, rect, rect, WHITE, 0, 1))): q.do(a, slot, *args)
    out.append(f"mirrored copies into a picture in memory change nothing: {before == q.pixels(a)}"); return "; ".join(out)
def filling(_):
    q = Paper(); r = random.Random(2); out = []; d = noise(r, 64, None)
    for c in ((10, 200, 30, 255), (10, 200, 30, 120)):
        a = q.picture(8, 8, d, True); q.do(a, 2, q.ints(2, 1, 4, 5), q.ints(*c), 0); g = q.pixels(a); inside = [i for i in range(64) if 2 <= i % 8 < 6 and 1 <= i // 8 < 6]
        b = q.picture(8, 8, d, True); q.do(b, 2, q.ints(2, 1, 4, 5), q.ints(*c), 1)
        out.append(f"alpha {c[3]}: off by at most {max(off(g[i], over(d[i], pack(255, *c[:3]), (255, 255, 255, c[3]))) for i in inside):.1f}, outside unchanged {all(g[i] == d[i] for i in range(64) if i not in inside)}, added gives the same {g == q.pixels(b)}")
    a = q.picture(4, 1, [0x20101010] * 4, True); q.do(a, 4, q.ints(1, 0, 2, 1)); out.append("cleared: " + " ".join(f"{p:08x}" for p in q.pixels(a)))
    spans = q.ints(0, 0, 8); cover = q.m.alloc(8); q.m.write(cover, bytes((255, 0, 128, 0, 0, 255, 255, 255))); a = q.picture(8, 1, [0xFF000000] * 8); q.do(a, 8, spans, 1, q.ints(255, 255, 255, 255), 0, cover, 0, 0, 8, 1)
    out.append("line with cover 255 0 128 0 0 255 255 255 gives " + " ".join(str(p & 255) for p in q.pixels(a))); return "; ".join(out)
def step(x0, y0, x1, y1):  # the usual line between whole points
    dx, dy = abs(x1 - x0), abs(y1 - y0); steep = dy >= dx
    if steep: x0, y0, x1, y1 = y0, x0, y1, x1; dx, dy = dy, dx
    if x0 > x1: x0, y0, x1, y1 = x1, y1, x0, y0
    s = 1 if y1 >= y0 else -1; e = 2 * dy - dx; out = set()
    for x in range(x0, x1 + 1):
        out.add((y0, x) if steep else (x, y0))
        if e > 0: y0 += s; e -= 2 * dx
        e += 2 * dy
    return out
def drawing_lines(_):
    q = Paper(); r = random.Random(3); same = short = 0; n = 24; colour = q.ints(255, 255, 255, 255)
    for i in range(200):
        v = [r.randrange(n) for _ in range(4)]; a = q.picture(n, n, [0] * n * n, True); q.do(a, 5, *(w for x in v for w in halves(x)), colour, i & 1); got = {(k % n, k // n) for k, p in enumerate(q.pixels(a)) if p}; mine = step(*v)
        same += got == mine; short += got < mine
    out = [f"200 lines between whole points: {same} like our own stepping, {short} shorter"]; worst = 0
    for i in range(120):
        x0, y0, x1, y1 = (r.randrange(2, n - 2) for _ in range(4))
        if x0 == x1 or y0 == y1: continue
        a = q.picture(n, n, [0xFF000000] * n * n); q.do(a, 6, *(w for x in (x0, y0, x1, y1) for w in halves(x)), colour, 0); g = [p & 255 for p in q.pixels(a)]
        steep = abs(y1 - y0) > abs(x1 - x0); lo, hi = sorted(((y0, x0), (y1, x1)) if steep else ((x0, y0), (x1, y1)))
        for t in range(lo[0] + 1, hi[0]):
            exact = lo[1] + (hi[1] - lo[1]) * (t - lo[0]) / (hi[0] - lo[0]); row = [g[t * n + k] if steep else g[k * n + t] for k in range(n)]; want = [max(0, 1 - abs(k - exact)) * 255 for k in range(n)]; worst = max(worst, max(abs(x - y) for x, y in zip(row, want)))
    out.append(f"smooth lines: share of each pixel off by at most {worst:.1f} of 255")
    a = q.picture(8, 8, [0xFF000000] * 64); q.do(a, 6, *(w for x in (1, 1, 6, 4) for w in halves(x)), colour, 1); out.append(f"smooth and added draws {sum(p != 0xFF000000 for p in q.pixels(a))} pixels")
    row = []
    for f in (0, .25, .5, .75):
        a = q.picture(8, 8, [0xFF000000] * 64); q.do(a, 6, *(w for x in (1 + f, 1 + f, 6, 4) for w in halves(x)), colour, 0); row.append(f"{f} {q.pixels(a)[9] & 255}")
    out.append("first pixel when the start is off by a share both ways: " + ", ".join(row)); return "; ".join(out)
def stretching(_):
    q = Paper(); r = random.Random(4); out = []
    def lerp(line, x): x = min(max(x, 0), len(line) - 1); i = min(int(x), len(line) - 2); f = x - i; return [u * (1 - f) + v * f for u, v in zip(line[i], line[i + 1])]
    for w, h, tw, th in ((16, 16, 8, 8), (16, 16, 5, 7), (8, 8, 16, 16), (8, 8, 21, 13)):
        s = noise(r, w * h, 255); a = q.picture(tw, th, [0xFF000000] * tw * th); rect = q.ints(0, 0, tw, th); q.do(a, 12, q.picture(w, h, s), rect, q.ints(0, 0, w, h), rect, WHITE, 0, 0); g = q.pixels(a); f = q.picture(tw, th, [0xFF000000] * tw * th); q.do(f, 12, q.picture(w, h, s), rect, q.ints(0, 0, w, h), rect, WHITE, 0, 1); fast = q.pixels(f)
        near = all(max(abs(u - v) for u, v in zip(argb(fast[y * tw + x]), argb(s[int(y * h / th) * w + int(x * w / tw)]))) <= 1 for y in range(th) for x in range(tw)); worst = 0; grid = [[argb(s[y * w + x]) for x in range(w)] for y in range(h)]
        for y in range(th):
            for x in range(tw):
                if tw < w:  # mean of the area covered
                    want = [0.0] * 4
                    for j in range(h):
                        cy = max(0, min(j + 1, (y + 1) * h / th) - max(j, y * h / th))
                        for i in range(w):
                            c = cy * max(0, min(i + 1, (x + 1) * w / tw) - max(i, x * w / tw))
                            if c: want = [p + c * v for p, v in zip(want, grid[j][i])]
                    want = [v * tw * th / w / h for v in want]
                else: want = lerp([lerp(row, x * (w - 1) / (tw - 1)) for row in grid], y * (h - 1) / (th - 1))
                worst = max(worst, off(g[y * tw + x], want))
        out.append(f"{w} x {h} to {tw} x {th}: smooth off by at most {worst:.1f} from the {'mean of the area' if tw < w else 'mix of four neighbours, corners on corners'}, fast takes the pixel at the share {near}")
    s = q.picture(4, 4, [0xFFFFFFFF] * 16); rect = q.ints(0, 0, 8, 8)
    for fast in (0, 1):
        for name, c, mode in (("half red", (255, 0, 0, 128), 0), ("added", (255,) * 4, 1)):
            a = q.picture(8, 8, [0xFF404040] * 64); q.do(a, 12, s, rect, q.ints(0, 0, 4, 4), rect, q.ints(*c), mode, fast); out.append(f"white on 404040 {name}, {'fast' if fast else 'smooth'}: {q.pixels(a)[27]:08x}")
    return "; ".join(out)
def turning(_):
    q = Paper(); r = random.Random(5); n = 12; s = noise(r, n * n, 255); out = []; f = lambda v: struct.unpack("<I", struct.pack("<f", v))[0]; clip = q.ints(0, 0, 40, 40); image = q.picture(n, n, s)
    for angle in (0, math.pi / 2, math.pi, .5):
        a = q.picture(40, 40, [0xFF000000] * 1600); q.do(a, 11, image, f(14.), f(14.), q.ints(0, 0, n, n), clip, WHITE, 0, *halves(angle), f(6.), f(6.)); g = q.pixels(a); best = None
        for sx in (-.5, 0, .5, 1):
            for sy in (-.5, 0, .5, 1):
                worst = seen = 0
                for y in range(40):
                    for x in range(40):
                        dx, dy = x - 20 + sx, y - 20 + sy; u, v = dx * math.cos(angle) - dy * math.sin(angle) + 6, dx * math.sin(angle) + dy * math.cos(angle) + 6
                        if not (1.5 <= u < n - 2.5 and 1.5 <= v < n - 2.5): continue
                        i, j, a1, b1 = int(u), int(v), u - int(u), v - int(v); seen += 1
                        want = [sum(k * argb(s[(j + jj) * n + i + ii])[c] for ii, jj, k in ((0, 0, (1 - a1) * (1 - b1)), (1, 0, a1 * (1 - b1)), (0, 1, (1 - a1) * b1), (1, 1, a1 * b1))) for c in range(1, 4)]; worst = max(worst, max(abs(k - l) for k, l in zip(want, argb(g[y * 40 + x])[1:])))
                if best is None or worst < best[0]: best = worst, sx, sy, seen
        lit = [(k % 40, k // 40) for k, p in enumerate(g) if p & 0xFFFFFF]; xs, ys = zip(*lit)
        out.append(f"{angle:.2f}: {len(lit)} pixels, {min(xs)} to {max(xs)} and {min(ys)} to {max(ys)}; {best[3]} inner ones off by at most {best[0]:.1f} from our mix of four, read {best[1]:g} {best[2]:g} further")
    return "; ".join(out)

def bits_as(p, bits): a, r, g, b = argb(p); return r >> 3 << 11 | g >> 2 << 5 | b >> 3 if bits == 16 else p & 0xFFFFFF
def shown(v, bits): return [(v >> 11) * 255 / 31, (v >> 5 & 63) * 255 / 63, (v & 31) * 255 / 31] if bits == 16 else list(argb(v)[1:])
def on_surface(_):
    r = random.Random(6); out = []; n = 16
    for bits in (32, 16):
        for name, slot, tail, colour in (("normal", 9, (0,), (255,) * 4), ("coloured", 9, (0,), (200, 100, 255, 180)), ("added", 9, (1,), (255,) * 4), ("added, coloured", 9, (1,), (200, 100, 255, 180)), ("mirrored", 15, (0,), (255,) * 4), ("mirrored and added", 15, (1,), (255,) * 4)):
            q = Paper(); d, s = noise(r, n * n, 0), noise(r, n * n); d = [bits_as(p, bits) for p in d]; a, seen = q.surface(n, n, d, bits); image = q.picture(n, n, s, True); q.do(a, slot, image, 0, 0, q.ints(0, 0, n, n), q.ints(*colour), *tail); g = seen(); worst = 0
            for i, (x, v) in enumerate(zip(d, g)):
                p = s[i // n * n + n - 1 - i % n] if slot == 15 else s[i]; al = (p >> 24) * colour[3] / 65025
                want = [min(255, y + k * c / 255 * al) if tail[0] else y * (1 - al) + k * c / 255 * al for k, c, y in zip(argb(p)[1:], colour, shown(x, bits))]; worst = max(worst, max(abs(u - w) for u, w in zip(want, shown(v, bits))))
            out.append(f"{bits} bits {name}: off by at most {worst:.1f}")
        q = Paper(); a, seen = q.surface(12, 12, [0] * 144, bits)
        for x0, y0, x1, y1 in ((1, 1, 9, 4), (2, 10, 6, 3)): q.do(a, 5, *(w for x in (x0, y0, x1, y1) for w in halves(x)), q.ints(255, 255, 255, 255), 0)
        got = {(k % 12, k // 12) for k, p in enumerate(seen()) if p}; out.append(f"{bits} bits, two lines like our stepping {got == step(1, 1, 9, 4) | step(2, 10, 6, 3)}")
    f = lambda v: struct.unpack("<I", struct.pack("<f", v))[0]
    for name, x0 in (("whole place", 4.), ("half a pixel further", 4.5)):
        q = Paper(); a, seen = q.surface(20, 20, [0] * 400, 32); q.do(a, 10, q.picture(8, 8, [0xFFFFFFFF] * 64), f(x0), f(4.), q.ints(0, 0, 8, 8), q.ints(0, 0, 20, 20), WHITE, 0); lit = [(i % 20, i // 20) for i, p in enumerate(seen()) if p]
        out.append(f"8 x 8 white by place with a fraction, {name}: {len(lit)} pixels, " + (f"{min(lit)} to {max(lit)}" if lit else "none"))
    for fast in (0, 1):
        r0 = []
        for c, mode in (((255, 0, 0, 128), 0), ((255,) * 4, 1)): q = Paper(); a, seen = q.surface(8, 8, [0x404040] * 64, 32); rect = q.ints(0, 0, 8, 8); q.do(a, 12, q.picture(4, 4, [0xFFFFFFFF] * 16), rect, q.ints(0, 0, 4, 4), rect, q.ints(*c), mode, fast); r0.append(f"{seen()[27] & 0xFFFFFF:06x}")
        out.append(f"stretched {'fast' if fast else 'smooth'}, half red and added on 404040: {' '.join(r0)}")
    return "; ".join(out)
def matrix_and_triangles(_):
    q = Paper(); r = random.Random(9); out = []; m = q.m; n = 8; s = noise(r, 64, 255); f = lambda v: struct.unpack("<I", struct.pack("<f", v))[0]; image = q.picture(n, n, s); rect = q.ints(0, 0, n, n); clip = q.ints(0, 0, 24, 24)
    def tm(*v): return q.ints(*(float(x) for x in v))
    for name, t, back in (("none", (1, 0, 0, 0, 1, 0, 0, 0, 1), lambda x, y: (x, y)), ("twice as large", (2, 0, 0, 0, 2, 0, 0, 0, 1), lambda x, y: (x / 2, y / 2)), ("mirrored", (-1, 0, 0, 0, 1, 0, 0, 0, 1), lambda x, y: (-x, y)), ("quarter turn", (0, 1, 0, -1, 0, 0, 0, 0, 1), lambda x, y: (y, -x))):
        for smooth in (0, 1):
            a = q.picture(24, 24, [0xFF000000] * 576); q.do(a, 13, image, f(12.), f(12.), tm(*t), clip, WHITE, 0, rect, smooth); g = q.pixels(a); equal = {}
            for flip in (1, -1):
                hit = want = 0
                for y in range(24):
                    for x in range(24):
                        u, v = back(x + .5 - 12, y + .5 - 12); u, v = flip * u if name.startswith("q") else u, flip * v if name.startswith("q") else v; u += 4; v += 4
                        if 0 <= u < 8 and 0 <= v < 8: want += 1; hit += max(abs(i - j) for i, j in zip(argb(g[y * 24 + x])[1:], argb(s[int(v) * n + int(u)])[1:])) <= 2
                equal[flip] = hit, want
            out.append(f"matrix {name}, {'smooth' if smooth else 'plain'}: {max(equal.values())[0]} of {equal[1][1]} pixels within 2 of the pixel under their middle, {sum(p & 0xFFFFFF > 0 for p in g)} drawn")
    flat = q.picture(n, n, [0xFFFFFFFF] * 64); tri = m.alloc(60)
    def corners(c): m.write(tri, b"".join(struct.pack("<4fI", x, y, u, v, c_) for (x, y, u, v), c_ in zip(((2, 2, 0, 0), (18, 2, 1, 0), (2, 18, 0, 1)), c)))
    for name, c in (("no corner colours", (0, 0, 0)), ("red, green and blue corners", (0xFFFF0000, 0xFF00FF00, 0xFF0000FF)), ("three white corners", (0xFFFFFFFF,) * 3), ("one corner white, others 0", (0xFFFFFFFF, 0, 0))):
        corners(c); a = q.picture(24, 24, [0xFF000000] * 576); q.do(a, 14, flat, tri, 1, clip, q.ints(0, 128, 255, 255), 0, 0, 0, 0); g = q.pixels(a); out.append(f"triangle, {name}: {sum(p != 0xFF000000 for p in g)} pixels, at 3 3, 14 3 and 3 14: " + " ".join(f"{g[y * 24 + x]:08x}" for x, y in ((3, 3), (14, 3), (3, 14))))
    return "; ".join(out)
def kept_data(_):
    q = Paper(); m = q.m; r = random.Random(10); out = []; w, h = 300, 6
    def runs(kinds):
        o = []
        for y in range(h):
            row = kinds[y * w:y * w + w]
            for x in range(w):
                e = x
                while e < w and row[e] == row[x]: e += 1
                o.append(min(255, e - x))
        return bytes(o)
    px = [r.choice((0, 0x80, 0xFF)) << 24 | r.choice((0, 0x123456)) for _ in range(w * h // 2) for _ in (0,)]; px = [p for p in px for _ in (0, 1)]; px[:w] = [0xFF123456] * w
    a = q.picture(w, h, px, True); at = q.do(a, 18) & 0xFFFFFFFF; out.append(f"runs of clear, half clear and solid as counted by us {m.read(at, w * h) == runs([0 if p >> 24 == 0 else 1 if p >> 24 == 255 else 2 for p in px])}")
    q.surface(1, 1, [0], 32); dd = m.u32(q.app + 0x3A0); at = q.do(a, 19, dd) & 0xFFFFFFFF; got = m.read(at, w * h); out.append(f"runs of black and not black {got == runs([bool(p & 0xFFFFFF and p >> 24) for p in px])}")
    for count in (256, 257):
        px = [pack(255, i >> 8, i & 255, 7) for i in [*range(count)] + [r.randrange(count) for _ in range(400 - count)]]; a = q.picture(20, 20, px); ok = m.call(0x5BAD50, ecx=a, limit=0) & 255; line = f"{count} colours: result {ok}"
        if ok: pal, num = m.u32(a + 0x48), m.u32(a + 0x4C); line += f", same picture {[m.u32(pal + 4 * i) for i in m.read(num, 400)] == px}"
        out.append(line)
    return "; ".join(out)
def textures(_):
    q = Paper(); m = q.m; r = random.Random(11); px = noise(r, 64); a = q.picture(8, 8, px, True); out = []
    for name, there, back, size in (("8888", 0x568C90, 0x568E30, 4), ("4444", 0x568EF0, 0x569100, 2), ("565", 0x569200, 0x569400, 2)):
        t = m.alloc(9 * size * 8); pitch = 9 * size; m.call(there, t, pitch, a, 0, 0, 8, 8, 1); rows = [m.read(t + y * pitch, pitch) for y in range(8)]; b = q.picture(8, 8, [0] * 64, True); m.call(back, t, pitch, b, 0, 0, 8, 8); g = q.pixels(b)
        out.append(f"{name}: last column doubled {all(x[-size:] == x[-2 * size:-size] for x in rows)}, back the same {list(g) == px}, alpha back {'kept' if [p >> 24 for p in g] == [p >> 24 for p in px] else '255' if all(p >> 24 == 255 for p in g) else 'changed'}, colour off by at most {max(max(abs(u - v) for u, v in zip(argb(x)[1:], argb(y)[1:])) for x, y in zip(g, px))}")
    wide, high = m.alloc(4), m.alloc(4); limits = {0x730F00: 1024, 0x731308: 1024, 0x731310: 1, 0x73130C: 1, 0x730F04: 65536}
    for k, v in limits.items(): m.put(k, v)
    def best(w, h, exact=0, flags=0): m.put(wide, w); m.put(high, h); m.call(0x569A10, wide, high, exact, 1, flags); return m.u32(wide), m.u32(high)
    out.append("texture for a side of n: " + ", ".join(f"{n} {best(n, n)[0]}" for n in (1, 50, 64, 65, 90, 100, 129, 150, 193, 257, 300, 400, 500, 600, 700, 800, 1000, 1100)))
    out.append("last piece: " + ", ".join(f"{n} {best(n, n, 1)[0]}" for n in (1, 50, 65, 129, 300, 600))); out.append(f"flag 1 for 300: {best(300, 300, 0, 1)[0]}, flag 2: {best(300, 300, 0, 2)[0]}"); return "; ".join(out)

class Files:
    """Files from memory in place of the two copies of the framework's file functions, and of the C library's for writing."""
    XML, IMAGE = (0x5F4920, 0x5F49E0, 0x5F4A40, 0x5F4A90, 0x5F4AD0), (0x631DC0, 0x631E80, 0x631EE0, 0x631F30, 0x631F70)
    def __init__(self, m, files):
        self.m, self.files, self.open, self.asked, self.out = m, files, {}, [], bytearray()
        for o, c, s, t, r in (self.XML, self.IMAGE):
            for a, f in ((o, self.begin), (c, lambda x: x.ret(0)), (s, self.seek), (t, lambda x: x.ret(self.open[x.arg(0)][1])), (r, self.give)): m.replace(a, f)
        for a, f in ((0x5F4B30, self.letter), (0x5F4B70, self.back), (0x5F4BC0, lambda x: x.ret(int(self.open[x.arg(0)][1] >= len(self.open[x.arg(0)][0])))), (0x6A0FA1, lambda x: x.ret(0x77)), (0x6A102F, lambda x: x.ret(0)), (0x6A14CA, self.take), (0x6A4BC3, lambda x: x.ret(0)), (0x6A58A0, lambda x: x.ret(0)), (0x6A6F1F, lambda x: x.ret(x.alloc(max(x.arg(0), 1)))), (0x6A53BD, lambda x: x.ret(0)), (0x6A74F3, lambda x: x.ret(0))): m.replace(a, f)
    def begin(self, x):
        name = cut(x, x.arg(0)).replace("/", "\\").lower(); self.asked.append(name); data = self.files.get(name)
        if data is None: return x.ret(0)
        h = x.alloc(16); self.open[h] = [data, 0]; x.ret(h)
    def seek(self, x): f = self.open[x.arg(0)]; f[1] = x.arg(1) + (0, f[1], len(f[0]))[x.arg(2)] & 0xFFFFFFFF; x.ret(0)
    def give(self, x): f = self.open[x.arg(3)]; size = max(x.arg(1), 1); b = f[0][f[1]:f[1] + size * x.arg(2)]; x.write(x.arg(0), b); f[1] += len(b); x.ret(len(b) // size)
    def letter(self, x): f = self.open[x.arg(0)]; f[1] += 1; x.ret(f[0][f[1] - 1] if f[1] <= len(f[0]) else 0xFFFFFFFF)
    def back(self, x): self.open[x.arg(1)][1] -= 1; x.ret(x.arg(0))
    def take(self, x): n = x.arg(1) * x.arg(2); self.out += x.read(x.arg(0), n); x.ret(x.arg(2))
def cut(m, a): return m.read(a, 300).split(b"\0")[0].decode("latin1")
def archive(want):
    from pak import entries
    return {n.lower(): bytes(b) for n, b, _ in entries() if want(n.lower(), b)}

ADAM = ((0, 0, 8, 8), (4, 0, 8, 8), (0, 4, 4, 8), (2, 0, 4, 4), (0, 2, 2, 4), (1, 0, 2, 2), (0, 1, 1, 2))
def png(b):
    """Our own reading of a PNG: width, height, pixels as alpha, red, green, blue; only what is needed here (up to 8 bits)."""
    at, data, pal, trns = 8, b"", None, b""
    while at < len(b):
        n, kind = struct.unpack(">I4s", b[at:at + 8]); body = b[at + 8:at + 8 + n]; at += 12 + n
        if kind == b"IHDR": w, h, depth, colour, _, _, lace = struct.unpack(">IIBBBBB", body)
        elif kind == b"PLTE": pal = body
        elif kind == b"tRNS": trns = body
        elif kind == b"IDAT": data += body
    raw = zlib.decompress(data); per = {0: 1, 2: 3, 3: 1, 4: 2, 6: 4}[colour]; step_ = max(1, per * depth // 8); out = [0] * (w * h); at = 0; full = (1 << depth) - 1
    for x0, y0, sx, sy in ADAM if lace else ((0, 0, 1, 1),):
        pw, ph = (w - x0 + sx - 1) // sx, (h - y0 + sy - 1) // sy
        if pw <= 0 or ph <= 0: continue
        size = (pw * per * depth + 7) // 8; last = bytes(size)
        for y in range(ph):
            kind, row = raw[at], bytearray(raw[at + 1:at + 1 + size]); at += 1 + size
            for i in range(size) if kind else ():
                a = row[i - step_] if i >= step_ else 0; u = last[i]; c = last[i - step_] if i >= step_ else 0
                if kind == 4: p = a + u - c; pa, pu, pc = abs(p - a), abs(p - u), abs(p - c); add = a if pa <= pu and pa <= pc else u if pu <= pc else c
                else: add = (0, a, u, a + u >> 1)[kind]
                row[i] = row[i] + add & 255
            last = bytes(row)
            for x in range(pw):
                if depth < 8: v = (last[x * depth // 8] >> 8 - depth - x * depth % 8 & full,)
                else: v = last[x * per:x * per + per]
                if colour == 3: i = v[0]; p = (trns[i] if i < len(trns) else 255, *pal[3 * i:3 * i + 3])
                elif colour in (0, 4): g = v[0] * 255 // full; p = (v[1] if colour == 4 else 0 if trns and v[0] == trns[1] else 255, g, g, g)
                else: p = (v[3] if colour == 6 else 0 if trns and tuple(v) == (trns[1], trns[3], trns[5]) else 255, *v[:3])
                out[(y0 + y * sy) * w + x0 + x * sx] = pack(*p)
    return w, h, out
def make_png(w, h, px, lace):
    raw = b""
    for x0, y0, sx, sy in ADAM if lace else ((0, 0, 1, 1),):
        for y in range(y0, h, sy): raw += b"\0" + b"".join(struct.pack(">I", px[y * w + x] << 8 & 0xFFFFFFFF | px[y * w + x] >> 24) for x in range(x0, w, sx)) if x0 < w else b""
    return b"\x89PNG\r\n\x1a\n" + b"".join(struct.pack(">I", len(d)) + k + d + struct.pack(">I", zlib.crc32(k + d)) for k, d in ((b"IHDR", struct.pack(">IIBBBBB", w, h, 8, 6, 0, 0, lace)), (b"IDAT", zlib.compress(raw)), (b"IEND", b"")))
def gif(b):
    """Our own reading of a GIF's first picture: its width and height, the place it is meant for, pixels (0 where transparent)."""
    at = 13; pal = b""; clear = None
    if b[10] & 128: n = 3 << (b[10] & 7) + 1; pal = b[at:at + n]; at += n
    while b[at] != 0x2C:
        if b[at + 1] == 0xF9 and b[at + 3] & 1: clear = b[at + 6]
        at += 2
        while b[at]: at += b[at] + 1
        at += 1
    x, y, w, h, flags = struct.unpack("<HHHHB", b[at + 1:at + 10]); at += 10
    if flags & 128: n = 3 << (flags & 7) + 1; pal = b[at:at + n]; at += n
    small = b[at]; at += 1; data = b""
    while b[at]: data += b[at + 1:at + 1 + b[at]]; at += b[at] + 1
    bits = have = pos = 0; wide = small + 1; stop = (1 << small) + 1; table = [bytes((i,)) for i in range(1 << small)] + [b"", b""]; last = None; out = bytearray()
    while True:
        while have < wide: bits |= (data[pos] if pos < len(data) else 0) << have; pos += 1; have += 8
        code = bits & (1 << wide) - 1; bits >>= wide; have -= wide
        if code == stop or pos > len(data) + 4: break
        if code == stop - 1: del table[stop + 1:]; wide = small + 1; last = None; continue
        word = table[code] if code < len(table) else last + last[:1]; out += word
        if last is not None and len(table) < 4096: table.append(last + word[:1])
        if len(table) == 1 << wide and wide < 12: wide += 1
        last = word
    rows = [*range(0, h, 8), *range(4, h, 8), *range(2, h, 4), *range(1, h, 2)] if flags & 64 else range(h); px = [0] * (w * h)
    for i, r in enumerate(rows): px[r * w:r * w + w] = [0 if v == clear else pack(255, *pal[3 * v:3 * v + 3]) for v in out[i * w:i * w + w]]
    return w, h, (x, y), px
class Reader:
    PNG, TGA, GIF, JPEG = 0x6320F0, 0x632340, 0x632590, 0x636770
    def __init__(self): self.m = machine(); self.f = Files(self.m, {}); self.base = self.m.top
    def read(self, how, data):
        m = self.m; m.top = self.base; self.f.files["a"] = data; a = m.call(how, string(m, "a"), limit=0) & 0xFFFFFFFF
        if not a: return None
        w, h, p = m.u32(a + 4), m.u32(a + 8), m.u32(a + 12); return w, h, list(struct.unpack(f"<{w * h}I", m.read(p, 4 * w * h)))
def png_files(_):
    q = Reader(); files = archive(lambda n, b: b[:4] == b"\x89PNG" and struct.unpack(">I", b[16:20])[0] * struct.unpack(">I", b[20:24])[0] <= 6000); kinds = {}; out = []
    for n, b in files.items():
        mine, game = png(b), q.read(q.PNG, b); k = kinds.setdefault((b[25], b[24]), [0, 0]); k[0] += 1; k[1] += game == mine
    out.append("files of up to 6000 pixels, kind of colour and bits: " + ", ".join(f"{c}/{d} {k[1]} of {k[0]} equal" for (c, d), k in sorted(kinds.items())))
    r = random.Random(7); px = noise(r, 23 * 17); out.append(f"made here, plain equal {q.read(q.PNG, make_png(23, 17, px, 0)) == (23, 17, px)}")
    game = q.read(q.PNG, make_png(23, 17, px, 1)); out.append(f"the same interlaced: " + (f"size {game[0]} x {game[1]}, {sum(a == b for a, b in zip(game[2], px))} of {len(px)} pixels right" if game else "refused")); return "; ".join(out)
def other_files(_):
    q = Reader(); out = []; r = random.Random(8); files = archive(lambda n, b: n.endswith(".gif")); same = 0
    for b in files.values(): w, h, _, px = gif(b); same += q.read(q.GIF, b) == (w, h, px)
    out.append(f"gif: {same} of {len(files)} files of the archive equal to our reading")
    b = min(files.values(), key=len); w, h, _, px = gif(b); i = b.index(b"\x2c", 13 + (3 << (b[10] & 7) + 1 if b[10] & 128 else 0)); g = q.read(q.GIF, b[:6] + struct.pack("<HH", w + 9, h + 9) + b[10:i + 1] + struct.pack("<HH", 5, 6) + b[i + 5:])
    out.append(f"meant for place 5 6 of a larger one: size {'of the part' if g[:2] == (w, h) else g[:2]}, place dropped {g[2] == px}")
    px = noise(r, 35); head = lambda kind, extra, bits, desc: struct.pack("<BBB5sHHHHBB", extra, 0, kind, b"", 0, 0, 7, 5, bits, desc); body = struct.pack("<35I", *px)
    for name, b in (("plain", head(2, 0, 32, 40) + body), ("bottom first", head(2, 0, 32, 8) + body), ("24 bits", head(2, 0, 24, 32) + body), ("with 4 bytes of remarks", head(2, 4, 32, 40) + b"abcd" + body), ("packed", head(10, 0, 32, 40) + b"\x86" + body[:4] + body)):
        g = q.read(q.TGA, b); out.append(f"tga {name}: " + ("refused" if g is None else "right" if g[2] == px else "taken but wrong"))
    m = q.m; n = 32; smooth = [pack(255, 8 * x, 8 * y, 4 * (x + y)) for y in range(n) for x in range(n)]
    for quality in (40, 80):
        m.top = q.base; p = m.alloc(4 * n * n); m.write(p, struct.pack(f"<{n * n}I", *smooth)); image = m.alloc(16); m.put(image + 4, n, n, p); q.f.out.clear(); m.call(0x633640, string(m, "b"), image, quality, limit=0); b = bytes(q.f.out); g = q.read(q.JPEG, b)
        at = b.index(b"\xff\xc0") if b"\xff\xc0" in b else b.index(b"\xff\xc2"); out.append(f"jpeg quality {quality}: written and read back, off by at most {max(max(abs(u - v) for u, v in zip(argb(a), argb(c))) for a, c in zip(smooth, g[2]))}, brightness stored {b[at + 11] >> 4} x {b[at + 11] & 15}")
    files = archive(lambda n, b: b[:2] == b"\xff\xd8" and len(b) < 30000); good = solid = 0
    for b in files.values():
        at = 2
        while b[at + 1] not in (0xC0, 0xC1, 0xC2): at += 2 + struct.unpack(">H", b[at + 2:at + 4])[0]
        g = q.read(q.JPEG, b); good += g is not None and g[:2] == struct.unpack(">HH", b[at + 5:at + 9])[::-1]; solid += g is not None and all(p >> 24 == 255 for p in g[2])
    out.append(f"jpeg: {len(files)} files of the archive under 30000 bytes, {good} of the size they state, {solid} solid throughout"); return "; ".join(out)

def words(text):
    """Our own reading of a font description: commands of words, numbers and lists; # starts a remark at the start of a line."""
    text = "\n".join(l for l in text.replace("\r", "").split("\n") if not l.lstrip().startswith("#")); i = 0; line, stack = [], []; cur = line
    while i < len(text):
        c = text[i]
        if c in "'\"": j = text.index(c, i + 1); cur.append(("t", text[i + 1:j])); i = j + 1; continue
        if c == "(": new = []; cur.append(new); stack.append(cur); cur = new
        elif c == ")": cur = stack.pop()
        elif c == ";": yield line; line = cur = []
        elif c not in " \t\n,":
            j = i
            while text[j] not in " \t\n,();'\"": j += 1
            cur.append(text[i:j]); i = j; continue
        i += 1
class Described:
    """What the description says, by our own reading: layers with widths, places, shifts and pairs."""
    def __init__(self, text):
        self.known, self.layers = {}, {}
        for command, *rest in words(text):
            c = command.lower()
            if c == "define": self.known[rest[0].lower()] = self.value(rest[1])
            elif c == "createlayer": self.layers[rest[0].lower()] = dict(width={}, map={}, offset={}, pair={}, ascent=0, spacing=0)
            elif c.startswith("layerset"): self.put(self.layers[rest[0].lower()], c[8:], [self.value(v) for v in rest[1:]])
    def value(self, v): return [self.value(x) for x in v] if isinstance(v, list) else v[1] if isinstance(v, tuple) else self.known.get(v.lower(), v)
    def put(self, layer, what, v):
        key = {"charwidths": "width", "imagemap": "map", "charoffsets": "offset", "kerningpairs": "pair"}.get(what)
        if key: layer[key].update({k: int(x) if isinstance(x, str) else tuple(map(int, x)) for k, x in zip(*v)})
        elif what in ("ascent", "spacing"): layer[what] = int(v[0])
class Fonts:
    def __init__(self):
        q = Paper(); self.q, m = q, q.m; table = m.alloc(0x200); m.put(q.app, table); m.put(table + 0x10C, FREE_CODE); self.f = Files(m, {}); self.size, self.sizes = (4096, 4096), {}; m.replace(FREE_CODE, self.give); m.replace(0x6065E0, self.path); m.replace(0x5A26B0, self.wrong); self.errors = 0
    def give(self, x): im = self.blank(x); s = x.alloc(8); x.put(s, im, 1000); x.put(x.arg(0), s, 0); x.write(x.arg(3), b"\0"); x.ret(x.arg(0), 16)
    def blank(self, x): a = x.alloc(0xA0); x.write(a, x.read(self.model, 0xA0)); x.put(a + 0x24, *self.sizes.get(told(x, x.arg(1)).replace('/', '\\').split('\\')[-1].lower().lstrip('_'), self.size)); return a
    def path(self, x): x.ret(x.arg(0))
    def wrong(self, x): self.errors += 1; x.ret(0, 4)
    def load(self, text):
        m = self.q.m; self.model = self.q.picture(1, 1, [0]); self.f.files["data\\f.txt"] = text; a = m.alloc(0x80); self.errors = 0; m.call(0x5A7AA0, self.q.app, string(m, "data\\f.txt"), ecx=a, limit=0); return a
def descriptions(_):
    sizes = {n.split('\\')[-1].rsplit('.', 1)[0].lstrip('_'): struct.unpack('>II', b[16:24]) if b[:4] == b"\x89PNG" else struct.unpack('<HH', b[6:10]) for n, b in archive(lambda n, b: n.startswith("data\\") and (b[:4] == b"\x89PNG" or b[:3] == b"GIF")).items()}
    files = archive(lambda n, b: n.endswith(".txt") and b"CreateLayer" in b); layers = letters = pairs = right = asked = pairs_right = loaded = 0; rest = []
    for n, b in files.items():
        f = Fonts(); f.sizes = sizes; m = f.q.m; mine = Described(b.decode("latin1")); font = f.load(b); loaded += m.read(m.u32(font + 0x14) + 0x88, 1)[0]; layers += len(mine.layers); every = set().union(*(l["width"] for l in mine.layers.values())); wide = m.u32(m.u32(font) + 4 * 9)
        def width(c, before=None): return max([0] + [l["width"].get(c, 0) + ((l["spacing"] + l["pair"].get(before + c, 0)) if before else 0) for l in mine.layers.values()])
        for c in sorted(every): letters += 1; right += m.call(0x5A9460, ord(c), 0, ecx=font) == width(c)
        for l in mine.layers.values():
            for p in l["pair"]: pairs += 1; pairs_right += m.call(0x5A9460, ord(p[1]), ord(p[0]), ecx=font) == width(p[1], p[0])
        s = string(m, "".join(sorted(every))); text = "".join(sorted(every)); asked += m.call(0x5A93E0, s, ecx=font) == sum(width(c, text[i - 1] if i else None) for i, c in enumerate(text)); rest.append(f.errors)
    out = [f"{len(files)} description files, {loaded} loaded, {layers} layers, {sum(rest)} errors; width of {right} of {letters} letters and {pairs_right} of {pairs} pairs as we read them; width of all letters in a row right in {asked}"]
    return "; ".join(out + small_font())
SMALL = """Define Letters ('A','B');
CreateLayer Under; LayerSetImage Under 'x'; LayerSetAscent Under 8; LayerSetCharWidths Under (Letters) (6, 9); LayerSetImageMap Under Letters ((0,0,6,8),(6,0,9,8));
CreateLayer Over; LayerSetImage Over 'x'; LayerSetAscent Over 9; LayerSetCharWidths Over Letters (7, 5); LayerSetImageMap Over Letters ((0,8,6,8),(6,8,5,8)); LayerSetSpacing Over 3; LayerSetKerningPairs Over ('AB') (-2); LayerSetColorMult Over (0.5, 1, 1, 1); LayerSetColorAdd Over (0.25, 0, 0, 0); %s"""
def small_font():
    out = []; text = SMALL.replace("(Letters)", "Letters")
    def drawn(extra, word="AB"):
        f = Fonts(); m = f.q.m; f.size = (32, 32); font = f.load((text % extra).encode()); log = []
        if not m.read(m.u32(font + 0x14) + 0x88, 1)[0]: return f"not loaded, {f.errors} error"
        g = m.alloc(0x100); m.call(0x59E760, f.model, ecx=g); m.replace(0x59F2C0, lambda x: (log.append((x.i32(x.esp + 8), x.i32(x.esp + 12), *(x.i32(x.u32(x.esp + 16) + 4 * i) for i in range(4)))), x.ret(0, 16)))
        width = m.alloc(4); m.call(0x5A97B0, g, 100, 50, string(m, word), f.q.ints(200, 100, 50, 255), f.q.ints(0, 0, 800, 600), 0, width, ecx=font, limit=0); return " ".join(f"{x},{y}:{a},{b},{c},{d}" for x, y, a, b, c, d in log) + f" width {m.i32(width)}"
    for name, extra in (("own small font of two layers, AB at 100,50 (place:part of the picture)", ""), ("upper layer below", "LayerSetBaseOrder Over -5;"), ("point size range that does not fit", "LayerPointRange Over 20 30;"), ("a tag asked for", "LayerRequireTags Over ('x');"), ("unknown command", "LayerSetNothing Over 1;"), ("part outside the picture", "LayerSetImageMap Over Letters ((0,8,6,8),(30,8,5,8));")):
        try: out.append(f"{name}: {drawn(extra)}")
        except Exception as e: out.append(f"{name}: not run: {str(e)[:160]}")
    return out

PLAIN = """CreateLayer One; LayerSetImage One 'x'; LayerSetAscent One 8; LayerSetHeight One 10; LayerSetCharWidths One ('A','B',' ') (6, 9, 4); LayerSetImageMap One ('A','B') ((0,0,6,8),(6,0,9,8));"""
def writing(_):
    f = Fonts(); f.size = (32, 32); font = f.load(PLAIN.encode()); m = f.q.m; q = f.q; canvas = m.alloc(0xA0); m.write(canvas, m.read(f.model, 0xA0)); m.put(canvas + 0x24, 800, 600); g = m.alloc(0x100); m.call(0x59E760, canvas, ecx=g); m.call(0x59EA50, font, ecx=g); log = []; out = []
    def part(x): c = x.ecx + 0x30; log.append((x.i32(x.esp + 8), x.i32(x.esp + 12), x.i32(x.u32(x.esp + 16) + 8), f"{x.u32(c):02x}{x.u32(c + 4):02x}{x.u32(c + 8):02x}")); x.ret(0, 16)
    m.replace(0x59F2C0, part); m.call(0x59EA70, q.ints(1, 2, 3, 255), ecx=g)
    def said(): t = " ".join(f"{'A' if w == 6 else 'B'}{x},{y}" + (f" in {c}" if c != "010203" else "") for x, y, w, c in log if w); log.clear(); m.call(0x59EA70, q.ints(1, 2, 3, 255), ecx=g); return t or "nothing"
    def line(text, just=-1, limit=-1): v = m.call(0x5A0470, string(m, text), 100, 50, 40, just, 1, 0, limit, 0xFFFFFFFF, ecx=g, limit=0); left = "%02x%02x%02x" % tuple(m.u32(g + 0x30 + 4 * i) for i in range(3)); return f"{said()} result {v}" + (f" and the colour stays {left}" if left != "010203" else "")
    for name, *a in (("left", "AB"), ("middle of 40", "AB", 0), ("right", "AB", 1), ("colour and back", "A^FF8000^B^oldclr^A"), ("code at the end", "AB^FF8000^"), ("cut code", "AB^FF80"), ("only 1 letter", "AB", -1, 1)): out.append(f"{name}: {line(*a)}")
    def box(text, wide, just=-1): r = m.alloc(8); v = m.call(0x5A08F0, q.ints(100, 50, wide, 300), string(m, text), -1, just, r, -1, 0, 0, ecx=g, limit=0); return f"{said()} height {v} widest {m.i32(r)}"
    for name, *a in (("AB AB AB in 34", "AB AB AB", 34), ("in 33", "AB AB AB", 33), ("no blank, in 20", "ABABAB", 20), ("two blanks at the break", "AB  AB", 20), ("line end", "A\nB", 99), ("right", "AB A", 20, 1)): out.append(f"wrapped {name}: {box(*a)}")
    return "; ".join(out)
def canvas_shapes(_):
    q = Paper(); m = q.m; out = []; n = 20; a = q.picture(n, n, [0] * n * n, True); g = m.alloc(0x100); m.call(0x59E760, a, ecx=g); m.call(0x59EA70, q.ints(255, 255, 255, 255), ecx=g)
    def new(): now = q.pixels(a); m.write(m.u32(a + 0x38), bytes(4 * n * n)); return {(i % n, i // n) for i, p in enumerate(now) if p}
    m.call(0x59EB80, 2, 3, 4, 5, ecx=g); out.append(f"filled 4 x 5: {len(new())} pixels"); m.call(0x59EC40, 2, 3, 4, 5, ecx=g); s = new(); out.append(f"frame 4 x 5: {len(s)} pixels, {min(s)} to {max(s)}")
    m.call(0x59EC40, 15, 15, 9, 9, ecx=g); s = new(); out.append(f"frame over the edge: {len(s)} pixels"); m.call(0x59EA70, q.ints(255, 255, 255, 0), ecx=g); m.call(0x59EB80, 2, 3, 4, 5, ecx=g); out.append(f"with alpha 0: {len(new())}")
    log = []
    def part(x): log.append((x.i32(x.esp + 8), x.i32(x.esp + 12), *(x.i32(x.u32(x.esp + 16) + 4 * i) for i in range(4)))); x.ret(0, 16)
    image = q.picture(10, 10, [0xFFFFFFFF] * 100); m.call(0x59F2C0, image, 0, 0, q.ints(5, 0, 6, 5), ecx=g); out.append(f"part reaching past the picture: {len(new())} pixels"); m.call(0x59F2C0, image, 0, 0, q.ints(5, 0, 5, 5), ecx=g); out.append(f"part up to its edge: {len(new())}")
    m.replace(0x59F2C0, part); m.call(0x59FD00, q.ints(0, 0, 14, 10), image, ecx=g); out.append("box of 14 x 10 from a picture of 10 x 10 (place:part): " + " ".join(f"{x},{y}:{s},{t},{w},{h}" for x, y, s, t, w, h in log)); return "; ".join(out)

CASES = [("blending", blending), ("filling", filling), ("lines", drawing_lines), ("stretching", stretching), ("turning", turning), ("on a surface", on_surface), ("matrix and triangles", matrix_and_triangles), ("kept data", kept_data), ("textures", textures), ("png files", png_files), ("other picture files", other_files), ("fonts", descriptions), ("writing", writing), ("canvas", canvas_shapes)]
def run(i):
    try: return CASES[i][1](0)
    except Exception as e: return "not run: " + str(e)[:200]

if __name__ == "__main__":
    with ProcessPoolExecutor(4) as pool:
        for (name, _), text in zip(CASES, pool.map(run, range(len(CASES)))): print(f"{name}: {text}")
