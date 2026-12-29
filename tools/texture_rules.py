#!/usr/bin/env python3
"""Textures, mirrored stretching, smoothed lines and reduction to 256 colours, run in the emulator on made-up pictures
and compared with the rules as stated here in Python. No graphics card: surfaces and textures are stand-ins.

  python tools/texture_rules.py
"""
import random, struct
from concurrent.futures import ProcessPoolExecutor
from unicorn import UC_HOOK_BLOCK
from inventory import table
from framework_rules import halves
from pixel_rules import Paper, SCREEN_PICTURE, FREE_CODE, argb, noise
MIRROR, LINE, QUANTISE, NEW_TEXTURE, COPY_TEXTURE = 0x599D00, 0x576960, 0x5BBCE0, 0x568B80, 0x569710
FORMATS = {"32 bits": (32, 0xFF0000, 0xFF00, 0xFF), "565": (16, 0xF800, 0x7E0, 0x1F), "555": (16, 0x7C00, 0x3E0, 0x1F), "444": (16, 0xF00, 0xF0, 0xF), "565 blue first": (16, 0x1F, 0x7E0, 0xF800)}
low = lambda k: (k & -k).bit_length() - 1
wide = lambda k: bin(k).count("1")

class Card(Paper):
    def ground(self, w, h, px, kind, spare=0):
        """A picture on a surface of any format, with spare rows around it; returns it and a reader of the whole surface."""
        m = self.m; bits, *masks = FORMATS[kind]; n = bits // 8; dd = m.alloc(0xD80); m.put(self.app + 0x3A0, dd); m.put(dd + 4, bits, *masks, *map(wide, masks), *map(low, masks), self.app)
        for i, k in enumerate(masks): top = (1 << wide(k)) - 1; m.put(dd + 0xD0 + 4 * i, self.ints(*(min(v, top) for v in range(2 * top + 2)))); m.put(dd + 0xDC + 0x400 * i, *(v * k // 255 & k for v in range(256)))
        a = m.alloc(0x100); m.call(SCREEN_PICTURE, dd, ecx=a); m.put(a + 0x24, w, h); size = n * w * (h + 2 * spare); whole = m.alloc(size); m.write(whole, bytes(n * w * spare) + b"".join(v.to_bytes(n, "little") for v in px)); at = whole + n * w * spare; com, vt = m.alloc(4), m.alloc(0x90); m.put(com, vt); m.put(a + 0x70, com)
        def lock(x): d = x.arg(2); x.put(d + 0x10, w * n); x.put(d + 0x24, at); x.put(d + 0x54, bits, *masks); x.ret(0, 20)
        for slot, fn in ((25, lock), (32, lambda x: x.ret(0, 8)), (2, lambda x: x.ret(0, 4))): code = FREE_CODE + 16 * slot; m.put(vt + 4 * slot, code); m.replace(code, fn)
        return a, lambda: [int.from_bytes(m.read(whole + i, n), "little") for i in range(0, size, n)]
    def by_number(self, w, h, colours, numbers):
        a = self.picture(w, h, [0] * w * h, True); m = self.m; m.put(a + 0x38, 0); p = m.alloc(1024); m.put(p, *colours); t = m.alloc(w * h); m.write(t, bytes(numbers)); m.put(a + 0x48, p, t); return a
class Seen:
    """Which bytes of a function were run, over several machines."""
    def __init__(self, at): self.at = at; self.size = next(int(r["size"]) for r in table("functions.csv") if int(r["address"], 16) == at); self.done = set()
    def watch(self, m): m.u.hook_add(UC_HOOK_BLOCK, lambda u, a, n, d: self.done.update(range(a, a + n)), None, self.at, self.at + self.size - 1)
    def text(self):
        gaps = []
        for a in range(self.at, self.at + self.size):
            if a not in self.done:
                if gaps and gaps[-1][1] == a: gaps[-1][1] = a + 1
                else: gaps.append([a, a + 1])
        return f"{len(self.done)} of {self.size} bytes of the function run, left out: " + (", ".join(f"{a:#x} ({b - a})" for a, b in gaps) or "nothing")
def far(p, want, masks):
    """Largest distance of a pixel from exact shares 0 to 255, in steps of the format."""
    return max(abs(((p & k) >> low(k)) - v * ((1 << wide(k)) - 1) / 255) for k, v in zip(masks, want))

# --- mirrored and stretched -------------------------------------------------------------------------------------------
def screen_pixel(p, masks):
    """Source in the screen's format: colour times (alpha + 1), upper 8 of 16 bits, lower bits cut; alpha stays on top."""
    a, *c = argb(p); return a, [(v * (a + 1) >> 8) >> 8 - wide(k) for i, (v, k) in enumerate(zip(c, masks))]
def mirror_rule(d, p, masks, colour, added):
    a, s = screen_pixel(p, masks); out = 0; white = colour == (255,) * 4; c = [v * colour[3] // 255 for v in colour[:3]]; weight = a if white else a * colour[3] // 255
    if not (a if added else weight): return d
    for k, v, f in zip(masks, s, c):
        at, top = low(k), (1 << wide(k)) - 1; g = (d & k) >> at
        if added: new = min(top, g + (v if white else v * f >> 8)) << at
        elif white: new = ((g << at) * (256 - weight) >> 8 & k) + (v << at)
        else: new = (g << at) * (256 - weight) + (v << at) * f >> 8 & k
        out |= new
    return out | (a << 24 if white and not added and masks[0] == 0xFF0000 else 0)  # the unused top byte
def mirrored(_):
    r = random.Random(1); seen = Seen(MIRROR); bad = {}; worst = {}; runs = pixels = 0
    for kind in FORMATS:
        for numbers in (0, 1):
            for colour in ((255,) * 4, (200, 100, 255, 180)):
                for added in (0, 1):
                    for w, h, tw, th, x, y in ((8, 8, 16, 16, 0, 0), (13, 9, 7, 5, 3, 2), (6, 6, 15, 11, -4, -3), (10, 7, 12, 14, 9, 8)):
                        q = Card(); seen.watch(q.m); n = 20; masks = FORMATS[kind][1:]; d = [v & sum(masks) for v in noise(r, n * n, 0)]; a, now = q.ground(n, n, d, kind)
                        if numbers: colours = noise(r, 256); colours[::5] = [v & 0xFFFFFF for v in colours[::5]]; t = [r.randrange(256) for _ in range(w * h)]; s = [colours[i] for i in t]; image = q.by_number(w, h, colours, t)
                        else: s = noise(r, w * h); image = q.picture(w, h, s, True)
                        for i in range(0, w * h, 5):
                            if not numbers: s[i] &= 0xFFFFFF
                        if not numbers: q.m.put(q.m.u32(image + 0x38), *s)
                        q.do(a, 16, image, q.ints(x, y, tw, th), q.ints(0, 0, w, h), q.ints(0, 0, n, n), q.ints(*colour), added, 0); g = now(); runs += 1
                        x0, x1, y0, y1 = max(x, 0), min(x + tw, n), max(y, 0), min(y + th, n); left = (tw - (x1 - x0) - (x0 - x)) * (w / tw); step = int((w / tw) * (x1 - x0) * 65536 / (x1 - x0)); down = int((h / th) * (y1 - y0) * 65536 / (y1 - y0)); top = int((y0 - y) * (h / th) * 65536)
                        for j in range(n):
                            for i in range(n):
                                was, got = d[j * n + i], g[j * n + i]; want = was
                                if x0 <= i < x1 and y0 <= j < y1:
                                    p = s[(top + (j - y0) * down >> 16) * w + (int(left * 65536) + (x1 - 1 - i) * step >> 16)]; want = mirror_rule(was, p, masks, colour, added); pixels += 1; al = (p >> 24) * colour[3] / 65025
                                    exact = [min(255, v * al * c / 255 + ((was & k) >> low(k)) * 255 / ((1 << wide(k)) - 1) * (1 if added else 1 - al)) for v, c, k in zip(argb(p)[1:], colour, masks)]; worst[kind] = max(worst.get(kind, 0), far(got, exact, masks))
                                if got != want: bad[kind] = bad.get(kind, 0) + 1
    return f"{runs} pictures, {pixels} pixels drawn on 5 formats, from pixels and from numbers, white and coloured, over and added; other than our rule: {bad or 'none'}; off from the exact sum by at most, in steps of the format: " + ", ".join(f"{k} {v:.1f}" for k, v in worst.items()) + "; " + seen.text()

# --- smoothed line ----------------------------------------------------------------------------------------------------
def line_rule(px, w, h, ends, colour, kind):
    """px holds a spare row or more before the picture, so that what lands outside is seen; first is the index of its corner."""
    bits, *masks = FORMATS[kind]; first = (len(px) - w * h) // 2; px = list(px); c = [v * k >> 8 & k for v, k in zip(colour, masks)]; x0, y0, x1, y1 = ends
    if int(y0) > int(y1): x0, y0, x1, y1 = x1, y1, x0, y0
    x, y, xe, ye = int(x0), int(y0), int(x1), int(y1); nx, ny = abs(xe - x), ye - y; dx, dy = x1 - x0, y1 - y0; go = 1 if xe >= x else -1; dx = dx if go > 0 else -dx
    def put(x, y, share):
        i = first + y * w + x; s = share if colour[3] == 255 else share * (colour[3] + 1) >> 8; t = 256 - s; five = bits == 16 and masks[1] in (0x7E0, 0x3E0); px[i] = sum(((k & v) * (s >> 3) >> 5 & k) + ((k & px[i]) * (t >> 3) >> 5 & k) if five else (k & v) * s + (k & px[i]) * t >> 8 & k for k, v in zip(masks, c))
    e = int(abs(x - x0) * abs(y - y0) * 65536); flat = nx >= ny; slope = int((dy / dx if flat else dx / dy) * 65536); put(x, y, 255 - (e >> 8))
    for _ in range((nx if flat else ny) - 1):
        e = e + slope & 0xFFFFFFFF  # a slope against the direction of the whole ends counts as a step too
        if e >= 65536: e &= 65535; x, y = (x, y + 1) if flat else (x + go, y)
        x, y = (x + go, y) if flat else (x, y + 1); put(x, y, 255 - (e >> 8))
        if (y < h - 1 if flat else x < w - 1): put(x if flat else x + go, y + 1 if flat else y, e >> 8)
    put(xe, ye, 255 - (e >> 8)); return px
def smooth(_):
    r = random.Random(2); seen = Seen(LINE); out = []; n = 18; bad = {}; runs = 0
    for kind in FORMATS:
        for alpha in (255, 140):
            for _ in range(40):
                ends = [r.randrange(n * 4) / 4 for _ in range(4)]; ends[0] = min(ends[0], n - 1); colour = [r.randrange(256) for _ in range(3)] + [alpha]
                if ends[0] == ends[2] or ends[1] == ends[3] or (int(ends[0]), int(ends[1])) == (int(ends[2]), int(ends[3])): continue
                q = Card(); seen.watch(q.m); masks = FORMATS[kind][1:]; d = [v & sum(masks) for v in noise(r, n * n, 0)]; a, now = q.ground(n, n, d, kind, 1); q.do(a, 6, *(v for x in ends for v in halves(x)), q.ints(*colour), 0); runs += 1; bad[kind] = bad.get(kind, 0) + (now() != line_rule([0] * n + d + [0] * n, n, n, ends, colour, kind))
    out.append(f"{runs} lines between quarter points on 5 formats, solid and half clear; other than our rule: " + ", ".join(f"{k} {v}" for k, v in bad.items())); out.append(seen.text())
    for kind in ("32 bits", "565", "555", "444"):
        q = Card(); masks = FORMATS[kind][1:]; a, now = q.ground(8, 8, [0] * 64, kind); q.do(a, 6, *(v for x in (1., 1., 6., 5.) for v in halves(x)), q.ints(255, 255, 255, 255), 0); out.append(f"white on black, first pixel in {kind}: {now()[9]:x} of {sum(masks):x}")
        q = Card(); a, now = q.ground(8, 8, [sum(masks)] * 64, kind); q.do(a, 6, *(v for x in (1., 1., 6., 5.) for v in halves(x)), q.ints(255, 255, 255, 255), 0); out.append("white on white, darkest " + f"{min(now()):x}")
    def lit(*ends):
        q = Card(); a, now = q.ground(12, 12, [0] * 144, "32 bits", 1); q.do(a, 6, *(v for x in ends for v in halves(x)), q.ints(255, 255, 255, 255), 0); return {(i % 12, i // 12 - 1): p & 255 for i, p in enumerate(now()) if p}
    g = lit(3.75, 1., .25, 11.); out.append(f"steep line ending at x = 0.25: pixels in the last column, though the line stays left of 4: {sorted((y, v) for (x, y), v in g.items() if x == 11)}")
    g = lit(11., 1., 9., 9.); out.append("steep line starting in the last column, shares of columns 10 and 11 in rows 2 to 4: " + ", ".join(f"{g.get((10, y), 0)} {g.get((11, y), 0)}" for y in (2, 3, 4)))
    g = lit(1., 5.5, 10., 5.25); out.append(f"from 1 5.5 to 10 5.25: rows of the brightest pixel per column {[max((v, y) for (x, y), v in g.items() if x == c)[1] for c in range(1, 11)]}")
    q = Card(); a, now = q.ground(12, 12, [0] * 144, "32 bits", 40)
    try: q.m.call(q.m.u32(q.m.u32(a) + 24), *(v for x in (2.1, 2.1, 2.8, 2.6) for v in halves(x)), q.ints(255, 255, 255, 255), 0, ecx=a, limit=60000); end = "ends"
    except RuntimeError as e: end = "does not end: " + str(e).split(": ")[-1].split(" (")[0]
    out.append(f"both ends inside one pixel: {end}, {sum(p > 0 for p in now())} pixels written after 60,000 instructions"); return "; ".join(out)

# --- 256 colours ------------------------------------------------------------------------------------------------------
def quantise(_):
    r = random.Random(3); m = Card().m; good = 0; cases = 0
    def run(px, w, h):
        src, num, col = m.alloc(4 * len(px) + 4), m.alloc(len(px) + 1), m.alloc(1024); m.put(src, *px) if len(px) < 9 else m.write(src, struct.pack(f"<{len(px)}I", *px)); ok = m.call(QUANTISE, src, w, h, num, col, limit=0) & 255; return ok, list(m.read(num, w * h)), list(struct.unpack("<256I", m.read(col, 1024)))
    for n in (1, 2, 3, 40, 255, 256, 257, 300):
        for _ in range(4):
            colours = list({r.getrandbits(32) for _ in range(n)}); px = colours + [r.choice(colours) for _ in range(20 * 30 - n)]; r.shuffle(px); first = list(dict.fromkeys(px)); ok, num, col = run(px, 20, 30); cases += 1
            good += (ok, num, col[:n]) == (1, [first.index(p) for p in px], first) if n <= 256 else ok == 0
    return f"{good} of {cases} pictures of 1 to 300 colours: numbers in order of first appearance, no colour changed, refused from the 257th; clear pixels of different colour count apart: {sorted(run([0, 0xFFFFFF, 0, 0x10000], 2, 2)[2][:3])}; empty picture: {run([], 0, 0)[0]}"

# --- textures ---------------------------------------------------------------------------------------------------------
LIMITS = {0x730F00: 1024, 0x731308: 1024, 0x731310: 1, 0x73130C: 1, 0x730F04: 65536}; SUPPORTED = 0x731314
def power(n):
    p = 1
    while p < n: p *= 2
    return p
def less_waste(n):
    """Next power of two; if more than 64 stay empty, halve until the rest is 64 or more, or a power of two."""
    p = power(n)
    if p - n <= 64: return p
    while True:
        p //= 2; rest = n % p
        if rest < 64 or bin(rest).count("1") == 1: return p
        if p == 1: return p
def best(w, h, flags, last, limit, narrow):
    if flags & 2: return 64, 64
    f = power if last or flags & 1 else less_waste; w, h = (min(limit, f(v)) if v < limit else limit for v in (w, h))
    while w > narrow * h: h *= 2
    while h > narrow * w: w *= 2
    return w, h
def grid(w, h, flags, limit, narrow):
    a, b = best(w, h, flags, 0, limit, narrow); right = [w % a, b]; low_ = [a, h % b]
    right = best(*right, flags, 1, limit, narrow) if right[0] else (a, b); low_ = best(*low_, flags, 1, limit, narrow) if low_[1] else (a, b); corner = best(right[0], low_[1], flags, 1, limit, narrow); nx, ny = -(-w // a), -(-h // b)
    return nx, ny, [corner if (i, j) == (nx - 1, ny - 1) else tuple(low_) if j == ny - 1 else tuple(right) if i == nx - 1 else (a, b) for j in range(ny) for i in range(nx)]
class Textures(Card):
    def __init__(self, supported=15):
        super().__init__(); m = self.m; self.log = []; self.data = m.alloc(0x4C); m.call(0x569C40, ecx=self.data); self.limits(1024, 65536); m.put(SUPPORTED, supported); self.made = 0
        def new(x): self.log.append(("new", x.arg(4), x.arg(2), x.arg(3))); self.made += 1; x.ret(self.com("texture"))
        m.replace(NEW_TEXTURE, new); m.replace(COPY_TEXTURE, lambda x: (self.log.append(("copy", x.arg(6), x.arg(2), x.arg(3), x.arg(4), x.arg(5))), x.ret(0)))
        self.dd = self.com("dd")
    def limits(self, side, narrow):
        for k, v in LIMITS.items(): self.m.put(k, v)
        self.m.put(0x730F00, side); self.m.put(0x731308, side); self.m.put(0x730F04, narrow)
    def com(self, what):
        m = self.m; a, vt = m.alloc(4), m.alloc(0x90); m.put(a, vt)
        def palette(x): self.log.append(("palette", x.u32(x.arg(2)))); x.put(x.arg(3), self.com("palette")); x.ret(0, 20)
        for slot, fn in ((2, lambda x: (self.log.append(("let go",)), x.ret(0, 4))), (5, palette), (31, lambda x: (self.log.append(("palette set",)), x.ret(0, 8)))): code = FREE_CODE + 0x200 + 16 * slot; m.put(vt + 4 * slot, code); m.replace(code, fn)
        return a
    def pieces(self): m = self.m; a, b = m.u32(self.data + 0xC), m.u32(self.data + 0x10); return m.u32(self.data + 0x24), m.u32(self.data + 0x28), [(m.u32(p + 4), m.u32(p + 8)) for p in range(a, b, 12)]
    def check(self, image): self.log.clear(); self.m.call(0x56A6E0, image, 0, self.dd, ecx=self.data, limit=0); return list(self.log)
def splitting(_):
    r = random.Random(4); t = Textures(); m = t.m; image = t.picture(1, 1, [0]); bad = []; n = 0
    for side, narrow in ((1024, 65536), (256, 65536), (512, 8), (1024, 1)):
        t.limits(side, narrow)
        for flags in (0, 1, 2, 4):
            for _ in range(40):
                w, h = (r.choice((r.randrange(1, 90), r.randrange(1, 1100), r.choice((64, 128, 256, 800, 600)))) for _ in range(2)); m.put(image + 0x24, w, h); m.put(t.data + 0x48, flags); m.call(0x569EA0, image, ecx=t.data, limit=0); n += 1; got = t.pieces(); mine = grid(w, h, flags, side, narrow)
                if got != mine: bad.append((w, h, flags, side, narrow, got[:2], mine[:2]))
    t.limits(1024, 65536); show = []
    for w, h, flags in ((800, 600, 0), (800, 600, 1), (800, 600, 2), (300, 100, 0), (65, 65, 0), (400, 300, 0), (1400, 600, 0)): m.put(image + 0x24, w, h); m.put(t.data + 0x48, flags); m.call(0x569EA0, image, ecx=t.data, limit=0); x, y, p = t.pieces(); show.append(f"{w} x {h}" + (f" flag {flags}" if flags else "") + f": {x} x {y}, first {p[0]}, last {p[-1]}, {sum(a * b for a, b in p) / w / h:.2f} times the pixels")
    return f"{n} sizes under 4 limits and 4 flags, other than our rule: {len(bad)} {bad[:2] or ''}; " + "; ".join(show)
def formats(_):
    name = {1: "8888", 2: "4444", 4: "565", 8: "numbers"}; bad = n = 0; out = []
    for supported in range(16):
        for flags in (0, 4, 8, 12):
            for clear in ((0, 0), (1, 0), (0, 1)):
                for numbers in (0, 1):
                    t = Textures(supported); px = [0xFF102030] * 4
                    if clear[0]: px[0] = 0
                    if clear[1]: px[1] = 0x80102030
                    a = t.by_number(2, 2, px + [0] * 252, [0, 1, 2, 3]) if numbers else t.picture(2, 2, px)
                    t.m.write(a + 0x50, bytes((1, *clear)))
                    t.m.put(a + 0x44, flags); t.check(a); n += 1
                    want = 1 if clear != (0, 0) or not supported & 4 or flags & 8 else 4
                    if numbers and supported & 8: want = 8
                    if want == 1 and (flags & 4 and supported & 2 or not supported & 1): want = 2
                    bad += t.m.u32(t.data + 0x44) != want
    out.append(f"{n} mixes of card, switches and picture, format other than our rule: {bad}")
    t = Textures(15); a = t.picture(300, 40, [0xFF000000] * 12000); p = lambda x: " ".join("-".join(map(str, e)) for e in x) or "nothing"
    out.append("new picture of 300 x 40: " + p(t.check(a)) + f", bytes counted {t.m.u32(t.data + 0x38)}"); out.append("asked again: " + p(t.check(a))); t.m.put(a + 0x3C, t.m.u32(a + 0x3C) + 1); out.append("pixels changed: " + p(t.check(a)))
    t.m.put(a + 0x44, 8); out.append("switch 8 set: " + p(t.check(a))); t.m.put(a + 0x24, 200); out.append("other width: " + p(t.check(a)))
    t = Textures(15); a = t.by_number(8, 8, [0xFF102030] * 256, [0] * 64); out.append("picture of numbers (first colour ff102030): " + p((e[0], f"{e[1]:x}") if e[0] == "palette" else e for e in t.check(a)) + f", bytes {t.m.u32(t.data + 0x38)}"); t.m.put(a + 0x3C, 9); out.append("its colours changed: " + p((e[0], f"{e[1]:x}") if e[0] == "palette" else e for e in t.check(a)) + f", bytes {t.m.u32(t.data + 0x38)}")
    t.log.clear(); t.m.call(0x569D00, ecx=t.data, limit=0); out.append("record deleted: " + p(t.log)); return "; ".join(out)
def helpers(_):
    from unicorn.x86_const import UC_X86_REG_FP7, UC_X86_REG_FPSW, UC_X86_REG_FPTAG
    m = Card().m; out = []; v = m.alloc(0x20); m.put(v, *(float(i) for i in range(1, 9))); got = []
    for i in range(6): m.u.reg_write(UC_X86_REG_FPSW, 0); m.u.reg_write(UC_X86_REG_FPTAG, 0xFFFF); m.call(0x56AE30, v, i); mant, e = m.u.reg_read(UC_X86_REG_FP7); got.append(round(mant / 2 ** 63 * 2 ** ((e & 0x7FFF) - 16383)) - 1 if mant else None)
    out.append(f"numbers 0 to 5 of a corner are its places {got}"); out.append(f"power of two up to 1100: {all(m.call(0x5699A0, n) == power(n) and (m.call(0x5699D0, n) & 255) == (bin(n).count('1') == 1) for n in range(1100))}; highest bit of 0, 1, 40, 80000000: {[m.call(0x56F000, n) for n in (0, 1, 0x40, 0x80000000)]}")
    a = m.alloc(0xC8C); m.put(a + 0xC80, a, 0, 100); rows = [struct.pack("<8I", *(i * 8 + k for k in range(8))) for i in range(230)]; rooms = []
    for row in rows: m.write(v, row); m.call(0x56AD50, v, ecx=a, limit=0); rooms.append(m.u32(a + 0xC88))
    b = m.alloc(0xC8C); m.call(0x56ABE0, a, ecx=b, limit=0); out.append(f"230 corners added: room {sorted(set(rooms))}, kept {m.read(m.u32(a + 0xC80), 32 * 230) == b''.join(rows)}, copy equal {m.read(m.u32(b + 0xC80), 32 * 230) == b''.join(rows)}"); return "; ".join(out)

CASES = [("mirrored and stretched", mirrored), ("smoothed line", smooth), ("256 colours", quantise), ("pieces", splitting), ("formats and renewal", formats), ("helpers", helpers)]
def run(i):
    try: return CASES[i][1](0)
    except Exception as e: return f"not run: {type(e).__name__} {str(e)[:300]}"

if __name__ == "__main__":
    with ProcessPoolExecutor(2) as pool:
        for (name, _), text in zip(CASES, pool.map(run, range(len(CASES)))): print(f"{name}: {text}", flush=True)
