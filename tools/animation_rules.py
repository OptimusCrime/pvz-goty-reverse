#!/usr/bin/env python3
"""Rules about animations, particles and pictures: the original's functions in the emulator against our own small sums.

  python tools/animation_rules.py
"""
import colorsys, math, random
from concurrent.futures import ProcessPoolExecutor

def machine():
    from emulate import Machine
    m = Machine(); m.replace(0x69FD92, lambda x: x.ret(x.alloc(x.arg(0)))); return m
def st0(m):
    from unicorn.x86_const import UC_X86_REG_FPSW, UC_X86_REG_FP0
    top = m.u.reg_read(UC_X86_REG_FPSW) >> 11 & 7; low, high = m.u.reg_read(UC_X86_REG_FP0 + top); e = high & 0x7FFF
    m.u.reg_write(UC_X86_REG_FPSW, 0)
    if e == 0x7FFF: return math.nan
    return (-1 if high >> 15 else 1) * math.ldexp(low, e - 16383 - 63) if e else 0.0
def number(m, f, *stack, **regs):
    a = m.alloc(64); m.put(a, *stack); m.call(f, *[m.u32(a + 4 * i) for i in range(len(stack))], **regs); return st0(m)
def near(a, b, by=2e-3): return all(abs(p - q) <= by for p, q in zip(a, b)) and len(a) == len(b)
def tally(pairs, by=2e-3):
    pairs = list(pairs); bad = [p for p in pairs if not near(p[1], p[2], by)]
    return f"{len(pairs) - len(bad)} of {len(pairs)} agree" + (f"; first other: {bad[0]}" if bad else "")

def s(t): return t * t * (3 - 2 * t)
def slow(t): return t * 2 * (1 - t) if t < .5 else 1 - 2 * t * (1 - t)
def tri(t): return 2 * t if t < .5 else 2 - 2 * t
def out(t): return 2 * t - t * t
CURVES = {0: lambda t: 0, 1: lambda t: t, 2: lambda t: t * t, 3: out, 4: lambda t: s(s(t)), 5: s, 6: lambda t: slow(slow(t)), 7: slow, 9: tri, 10: lambda t: tri(t) ** 2, 11: lambda t: out(tri(t)), 12: lambda t: math.sin(2 * math.pi * t), 13: lambda t: math.sin(2 * math.pi * s(t))}
def curve(kind, t, a, b): return a + (b - a) * CURVES[kind](t)
def curves(_):
    m = machine(); return tally(((k, t), (number(m, 0x51FD10, t, 3.0, 11.0, eax=k),), (curve(k, t, 3, 11),)) for k in CURVES for t in (.1, .25, .4, .6, .85))
def ends(_):
    m = machine(); return " ".join(f"{k}:{number(m, 0x51FE90, -1.0, 3.0, 11.0, ecx=k):.0f}/{number(m, 0x51FE90, 1.0, 3.0, 11.0, ecx=k):.0f}" for k in range(14) if k != 8)
def track(m, keys):
    a = m.alloc(20 * len(keys)); [m.put(a + 20 * i, float(t), float(lo), float(hi), c, d) for i, (t, lo, hi, c, d) in enumerate(keys)]; h = m.alloc(8); m.put(h, a, len(keys)); return h
def own_track(keys, t, r):
    def key(k): return curve(k[4], r, k[1], k[2])
    if not keys: return 0
    if t < keys[0][0]: return key(keys[0])
    for a, b in zip(keys, keys[1:]):
        if t <= b[0]: return curve(a[3], (t - a[0]) / (b[0] - a[0]), key(a), key(b))
    return key(keys[-1])
def tracks(_):
    m = machine(); keys = [(.2, 2, 6, 5, 1), (.5, 10, 10, 1, 1), (.9, -4, 0, 9, 2)]; h, none = track(m, keys), track(m, [])
    return tally([((t, r), (number(m, 0x448E90, t, r, eax=h),), (own_track(keys, t, r),)) for t in (0., .1, .3, .45, .6, .8, .95) for r in (0., .3, 1.)] + [("no keys", (number(m, 0x448E90, .5, .5, eax=none),), (0,))])

def one_update(_):
    m = machine(); return "a life of one update asks its curves at 0 / 0: one key of 2 gives " + ", two keys give ".join(str(number(m, 0x448E90, math.nan, .5, eax=track(m, k))) for k in ([(0, 2, 2, 1, 1)], [(0, 2, 2, 1, 1), (1, 5, 5, 1, 1)]))

def animation(m, frames, first=0, count=None):
    n = len(frames); at = m.alloc(0x2C * n); d, t, r, rec = m.alloc(16), m.alloc(12), m.alloc(0xA0), m.alloc(0x60)
    for i, f in enumerate(frames): m.put(at + 0x2C * i, *map(float, f), 100 + i, 0, m.text(""))
    m.put(t, m.text("part"), at, n); m.put(d, t, 1, 12.0, 0); m.put(r + 8, 12.0, d, 0); m.put(r + 0x18, first, count or n); m.put(r + 0x58, rec); m.write(rec + 0x5D, b"\1"); return r, rec
def loops(_):
    m = machine(); text = []
    for kind in range(6):
        for rate in (30.0, -30.0):
            r, rec = animation(m, [[0, 0, 0, 0, 1, 1, 0, 1]] * 3); m.put(r + 4, .95 if rate > 0 else .05); m.put(r + 8, rate); m.put(r + 0x10, kind)
            for n in range(3): m.call(0x479B20, ecx=r)
            text.append(f"{kind}{'+' if rate > 0 else '-'} at {m.f32(r + 4):.2f} ended {m.i32(r + 0x5C)} gone {m.read(r + 0x14, 1)[0]}")
    return "; ".join(text)
def frame_at(_):
    m = machine(); r, rec = animation(m, [[0] * 8] * 9, 2, 5); o = m.alloc(16); pairs = []
    for kind in range(6):
        for place in (0., .1, .5, .85, .97, 1.):
            m.put(r + 4, place); m.put(r + 0x10, kind); m.call(0x47AD40, eax=r, edi=o); v = 2 + place * (5 if kind in (1, 4, 5) else 4); a = int(v); last = 6
            pairs.append(((kind, place), (m.f32(o), m.i32(o + 4), m.i32(o + 8)), (v - a, min(a, last), min(a + 1, last))))
    return tally(pairs)
def pose(m, at): return [round(m.f32(at + 4 * i), 3) for i in range(8)] + [m.i32(at + 0x20)]
def between(_):
    m = machine(); a, b = [0, 10, 0, 350, 1, 1, 0, 1], [10, 30, 90, 10, 2, 1, -1, 0]; r, rec = animation(m, [a, b]); o, w = m.alloc(16), m.alloc(0x2C); text = []
    for part, flag in ((0.0, 1), (0.25, 1), (0.25, 0)): m.write(rec + 0x5D, bytes([flag])); m.put(o, part, 0, 1); m.call(0x479F70, eax=0, ecx=r, edi=o, esi=w); text.append(f"part {part} flag {flag}: {pose(m, w)}")
    return "x y kx ky sx sy f a picture; " + "; ".join(text)
def mix(_):
    m = machine(); now = [0, 10, 10, 10, 1, 1, 3, 1]; r, rec = animation(m, [now, now]); w = m.alloc(0x2C); text = []
    for angle in (170, 189, 191, -169, -171): m.put(rec, 5, 20); m.put(rec + 8, 100.0, 10.0, float(angle), 10.0, 2.0, 1.0, 0.0, 0.0, 55, 0, 0); m.call(0x479EE0, r, eax=w, ebx=0); text.append(f"kept {angle}: {pose(m, w)}")
    return "now " + str(now) + ", 5 of 20 left; " + "; ".join(text)

def fields(_):
    m = machine(); d, e, p, f = m.alloc(0x200), m.alloc(0xB0), m.alloc(0xA0), m.alloc(20); m.put(e, d); c = track(m, [(0, .5, .5, 1, 1)]); m.put(d + 0x12C, m.u32(c), 1); c = track(m, [(0, 200, 200, 1, 1)]); m.put(d + 0x134, m.u32(c), 1); text = []
    for kind, a, b in ((1, .1, .2), (2, 50, 100), (3, 10, 20), (4, 2, 1), (5, 50, 100), (8, 0, 5), (10, 100, 0), (10, 0, 100), (11, 100, 0), (11, 0, 10)):
        x, y = track(m, [(0, a, a, 1, 1)]), track(m, [(0, b, b, 1, 1)]); m.put(f, kind, m.u32(x), 1, m.u32(y), 1)
        m.put(e + 0x1C, 100.0, 100.0); m.put(p, 0, 100, 0, 0); m.put(p + 0x10, -1.0, 0.0, 3.0, 4.0, 130.0, 140.0); m.put(p + 0x30, 0.0)
        m.call(0x524FA0, e, 0, eax=0, ecx=f, esi=p); text.append(f"{kind} ({a},{b}): speed {m.f32(p + 0x18):.2f} {m.f32(p + 0x1C):.2f} place {m.f32(p + 0x20):.2f} {m.f32(p + 0x24):.2f}" + (f" spin {m.f32(p + 0x30):.2f}" if kind == 8 else ""))
    return "particle at 130,140 speed 3,4, emitter at 100,100; " + "; ".join(text)
def trail(limit):
    m = machine(); m.replace(0x6A00F0, lambda x: (x.write(x.arg(0), x.read(x.arg(1), x.arg(2))), x.ret(x.arg(0)))); t, d, q = m.alloc(0xEC), m.alloc(0x40), []
    m.put(t + 0xB4, d); m.put(d + 4, limit, 5.0); m.put(t + 0xB0, 3); points = [(i * 3.0, 0.0) for i in range(60)]
    for p in points:
        a = m.alloc(8); m.put(a, *p); m.call(0x52A360, m.u32(a), m.u32(a + 4), esi=t)
        if not q or abs(p[0] - q[-1]) > 5: q = (q + [p[0]])[-max(2, min(20, limit)):]
    got = [m.f32(t + 8 * i) for i in range(m.i32(t + 0xA0))]; ages = []
    for flag in (0, 1):
        m.put(d + 0xC, flag); m.put(t + 0xAC, 0); m.write(t + 0xA4, b"\0"); [m.call(0x52A430, eax=t) for _ in range(3)]; ages.append((m.i32(t + 0xAC), m.read(t + 0xA4, 1)[0]))
    return f"{len(got)} points kept, as our own list: {got == q}; at the end of its time (age, gone) {ages[0]}, looping {ages[1]}"

def colours(_):
    m = machine(); r = random.Random(1); a, b, o = m.alloc(16), m.alloc(16), m.alloc(16); pairs = []
    for f, own in ((0x521420, lambda p, q: min(p + q, 255)), (0x5214F0, lambda p, q: p * q // 255)):
        for _ in range(20): p, q = ([r.randrange(256) for _ in range(4)] for _ in "ab"); m.put(a, *p); m.put(b, *q); m.call(f, ebx=a, edi=b, esi=o); pairs.append(((hex(f), p, q), [m.i32(o + 4 * i) for i in range(4)], [own(x, y) for x, y in zip(p, q)]))
    for n in range(0, 75, 7): m.call(0x5213C0, n, esi=75, edi=o); pairs.append((("flash", n), [m.i32(o + 4 * i) for i in range(4)], [min(255, 55 + abs(37 - n) * 200 // 37)] * 3 + [255]))
    return tally(pairs)
def filters(_):
    m = machine(); r = random.Random(2); pixels = [[r.randrange(256) for _ in range(4)] for _ in range(60)] + [[80, 80, 80, 255], [0, 0, 0, 9], [255, 255, 255, 255]]; n = len(pixels); pic, bits = m.alloc(0x80), m.alloc(4 * n); pairs = []
    for first, second in ((1.8, .2), (1.2, .3)):
        m.write(bits, bytes(v for p in pixels for v in p)); m.put(pic + 0x24, n, 1); m.put(pic + 0x38, bits); a = m.alloc(8); m.put(a, first, second); m.call(0x44B6D0, pic, m.u32(a), m.u32(a + 4), limit=50_000_000); got = m.read(bits, 4 * n)
        for i, (blue, green, red, alpha) in enumerate(pixels):
            h, l, sat = colorsys.rgb_to_hls(red / 255, green / 255, blue / 255); l *= first; sat *= second; high = l * (1 + sat) if l <= .5 else l + sat - l * sat; low = 2 * l - high; rgb = [0, 0, 0]
            if high > 0:
                six = h * 6; k = min(int(six), 5); up, down = low + (high - low) * (six - k), high - (high - low) * (six - k); rgb = [(high, up, low), (down, high, low), (low, high, up), (low, down, high), (up, low, high), (high, low, down)][k]
            pairs.append(((first, red, green, blue), list(got[4 * i:4 * i + 4]), [max(0, min(255, int(255 * v))) for v in rgb[::-1]] + [alpha]))
    return "lightness x first, saturation x second: " + tally(pairs, 1)
def clipping(_):
    m = machine(); r = random.Random(3); t, o = m.alloc(60), m.alloc(0x200); box = (0., 0., 100., 80.); pairs = []
    def own(points):
        for axis, edge, sign in ((0, box[0], 1), (0, box[2], -1), (1, box[1], 1), (1, box[3], -1)):
            new = []
            for p, q in zip(points, points[1:] + points[:1]):
                a, b = (p[axis] - edge) * sign, (q[axis] - edge) * sign
                if a >= 0: new.append(p)
                if (a >= 0) != (b >= 0): k = a / (a - b); new.append([v + (w - v) * k for v, w in zip(p, q)])
            points = new
            if len(points) < 3: return []
        return points
    def area(ps): return abs(sum(p[0] * q[1] - q[0] * p[1] for p, q in zip(ps, ps[1:] + ps[:1]))) / 2
    for _ in range(40):
        ps = [[r.uniform(-60, 160), r.uniform(-60, 140), r.random(), r.random()] for _ in range(3)]; a = m.alloc(16)
        for i, p in enumerate(ps): m.put(t + 20 * i, *p, 0x80402010 * (i + 1))
        m.put(a, box[0], box[2], box[1], box[3]); n = m.call(0x44A7B0, *[m.u32(a + 4 * i) for i in range(4)], eax=t, esi=o); got = [[m.f32(m.u32(o + 4 * i) + 4 * k) for k in range(4)] for i in range(n)]; mine = own(ps)
        pairs.append((ps, (n, area(got) if n else 0, sum(p[2] for p in got)), (len(mine), area(mine) if mine else 0, sum(p[2] for p in mine))))
    return "corners, area, picture places: " + tally(pairs, .05)

def drawers(form):
    """One pixel of a square drawn by the software triangles: which options are used, and what each does with alpha and adding."""
    m = machine(); m.call(0x51EE30); m.put(0x7AACA8, 255, 255, 255, 255); names = {m.u32(0x731DB0 + 4 * i): i % 16 for i in range(16, 64)}; pic, vt, yes, bits = m.alloc(0x100), m.alloc(0x100), m.alloc(16), m.alloc(4 * 64); text = []
    m.write(bits, bytes((40, 80, 120, 128)) * 64); m.replace(yes, lambda x: x.ret(bits)); m.put(vt, *[yes] * 64); m.put(pic, vt); m.put(pic + 0x24, 8, 8); m.put(pic + 0x38, bits); target, box, white, half, v = m.alloc(4 * 256), m.alloc(16), m.alloc(16), m.alloc(16), m.alloc(80)
    m.put(box, 0, 0, 16, 16); m.put(white, 255, 255, 255, 255); m.put(half, 255, 255, 255, 128)
    for alpha, corner, whole, smooth, add in ((0, 0, 0, 0, 0), (0, 0, 0, 0, 1), (1, 0, 0, 0, 0), (1, 0, 0, 0, 1), (0, 0, 1, 0, 0), (0, 1, 0, 0, 0), (0, 0, 1, 0, 1), (1, 1, 1, 0, 0), (0, 0, 0, 1, 0), (1, 1, 1, 1, 1)):
        for i, (x, y) in enumerate(((0., 0.), (12., 0.), (0., 12.), (12., 12.))): m.put(v + 20 * i, x, y, x / 12, y / 12, 0x80FFFFFF if corner else 0)
        m.write(target, bytes((100, 100, 100, 255)) * 256); m.write(pic + 0x51, bytes([alpha, alpha])); m.write(0x731C86, bytes([add]))
        chosen = []; m.u.hook_del(m.hook) if hasattr(m, "hook") else None
        from unicorn import UC_HOOK_CODE
        m.hook = m.u.hook_add(UC_HOOK_CODE, lambda u, a, n, d: chosen.append(names[a]) if a in names else None, None, 0x49D560, 0x51CCC1)
        m.call(0x63F110, v, 4, pic, half if whole else white, 0, box, target, 64, form, smooth, corner)
        text.append(f"alpha {alpha} corners {corner} whole {whole} smooth {smooth} add {add}: drawer {sorted(set(chosen))} pixel {list(m.read(target + 4 * (16 * 5 + 5), 3))}")
    return "picture 40,80,120 alpha 128 on 100,100,100; " + "; ".join(text)

def emitter(flags):
    """An emitter of our own: 100 new particles a second, each for 50 updates, itself for 20."""
    from world import World
    m = World(); d, text, sy, e, seen = m.alloc(0x200), m.text(""), m.alloc(0x2C), m.alloc(0xB0), []
    for at, v in ((0x34, 100), (0x3C, -1), (0x44, -1), (0x4C, -1), (0x94, 50), (0x9C, 100)): m.put(d + at, m.u32(track(m, [(0, v, v, int(v > 0), 1)])), 1)
    m.put(d + 0xC, 1); m.put(d + 0x14, flags); m.put(d + 0x1C, text, text); m.put(sy + 8, m.u32(m.effects)); m.put(e, d, sy); m.put(e + 0x28, -1, 20)
    for n in range(24): m.call(0x525CD0, eax=e); seen.append(m.i32(e + 0x10))
    return f"alive after each update {seen}, gone {m.read(e + 0x38, 1)[0]}"

def own_matrix(f): a, b = (math.radians(-v) for v in f[2:4]); return [[math.cos(a) * f[4], math.sin(b) * f[5], f[0]], [-math.sin(a) * f[4], math.cos(b) * f[5], f[1]], [0, 0, 1]]
def times(a, b): return [[sum(a[i][k] * b[k][j] for k in range(3)) for j in range(3)] for i in range(3)]
def inverse(a):
    (p, q, x), (r, s, y), _ = a; d = p * s - q * r; return [[s / d, -q / d, (q * y - s * x) / d], [-r / d, p / d, (r * x - p * y) / d], [0, 0, 1]]
def matrix(m, at): return [[m.f32(at + 12 * i + 4 * k) for k in range(3)] for i in range(3)]
def flat(a): return [v for row in a for v in row]
def drawing(_):
    """Four tracks from an atlas, the call that adds a picture noted down: order, groups, matrix, colours, passes."""
    m = machine(); tracks = [("one", [30., 40., 20., 20., 2., 1.5, 2., .5], 0), ("two", [5., 6., 0., 0., 1., 1., 0., 1.], 1), ("three", [7., 8., 10., 50., 1., 1., 0., 1.], 0), ("gone", [7., 8., 0., 0., 1., 1., -1., 1.], 0)]
    table, d, r, rec, atlas, g, note, pics = m.alloc(48), m.alloc(16), m.alloc(0xA0), m.alloc(0x60 * 4), m.alloc(0x510), m.alloc(0x60), [], []
    for i, (name, f, group) in enumerate(tracks):
        at = m.alloc(0x2C); m.put(at, *f, i + 1, 0, m.text("")); m.put(table + 12 * i, m.text(name), at, 1); m.put(rec + 0x60 * i + 0x48, group, 255, 255, 255, 200); pic = m.alloc(0x60); m.put(pic + 0x24, 20, 30, 1, 1); m.put(atlas + 20 * i, 1, 1, 20, 30, pic)
    m.put(atlas + 0x500, 4, 999); m.put(d, table, 4, 12.0, atlas); m.put(r + 0xC, d); m.put(r + 0x18, 0, 1); m.put(r + 0x58, rec); m.put(r + 0x98, -1); own = [[0, -1, 100], [1, 0, 50], [0, 0, 1]]; m.put(r + 0x24, *[float(v) for v in flat(own)]); m.put(r + 0x48, 255, 128, 255, 255)
    m.put(r + 0x6C, 10, 20, 30, 255); m.write(r + 0x7C, b"\1"); m.put(r + 0x80, 1, 2, 3, 40); m.write(r + 0x90, b"\1"); m.write(rec + 0xC0 + 0x5F, b"\1"); m.write(rec + 0x5E, b"\1"); m.put(g + 8, 3.0, 4.0); m.put(g + 0x20, 0, 0, 800, 600)
    m.replace(0x5A1320, lambda x: x.ret(20)); m.replace(0x5A1300, lambda x: x.ret(30)); m.replace(0x44BA30, lambda x: x.ret(1000 + x.eax)); m.replace(0x44A9C0, lambda x: (note.append((x.arg(1), [x.i32(x.arg(3) + 4 * i) for i in range(4)], x.arg(4), matrix(x, x.arg(2)))), x.ret(0, 24)))
    text = []
    for group in (0, 1): note.clear(); m.call(0x47AEB0, g, group, ecx=r); text.append(f"group {group}: " + ", ".join(f"picture {p} mode {mode} colour {c}" for p, c, mode, a in note)); pics += note
    want = [times(times(own, own_matrix(f)), [[1, 0, 10], [0, 1, 15], [0, 0, 1]]) for f in (tracks[0][1],) * 3 + (tracks[2][1],) * 2 + (tracks[1][1],) * 3]
    for a in want: a[0][2] += 3 - .5; a[1][2] += 4 - .5
    return "; ".join(text) + "; matrix = animation x track x half the picture, + canvas offset - 0.5: " + tally([(i, flat(a[3]), flat(b)) for i, (a, b) in enumerate(zip(pics, want))])
def corners(_):
    m = machine(); m.replace(0x5E0E00, lambda x: x.ret(1)); pic, box, clip, col, batch, mat = (m.alloc(n) for n in (0x60, 16, 16, 16, 0x3C10, 36)); m.put(pic + 0x24, 64, 32); m.put(box, 16, 8, 20, 10); m.put(clip, 0, 0, 800, 600); m.put(col, 255, 255, 255, 255); m.put(mat, 1.0, 0.0, 100.0, 0.0, 1.0, 50.0, 0.0, 0.0, 1.0)
    m.call(0x44A9C0, 0, pic, mat, col, 0, box, eax=clip, edi=batch); return f"cell 20 x 10 with its middle at 100, 50: triangles {m.i32(batch + 0x3C04)}, x y u v " + ", ".join(str([m.f32(batch + 4 + 20 * i + 4 * k) for k in range(4)]) for i in range(6))
def moments(_):
    m = machine(); r = m.alloc(0xA0); m.put(r + 0x1C, 5); text = []
    for rate, last, now, moment in ((12., .2, .3, .2), (12., .2, .3, .25), (12., .2, .3, .3), (12., .9, .1, .95), (12., .9, .1, .05), (12., .9, .1, .5), (12., .9, 1., 1.), (-12., .3, .2, .25), (12., -1., .1, .05)):
        m.put(r + 4, now); m.put(r + 8, rate); m.put(r + 0x94, last); a = m.alloc(4); m.put(a, moment); text.append(f"rate {rate:.0f} from {last} to {now}, moment {moment}: {m.call(0x47BBF0, m.u32(a), ecx=r) & 255}")
    return "; ".join(text)

def hung(m, frames):
    """An animation of our own in the pool, so that it can be found by its number."""
    r, rec = animation(m, frames); a = m.call(0x47C750, edi=m.u32(m.effects + 8)); m.write(a + 4, m.read(r + 4, 0x98)); m.put(a, 0); m.put(a + 0x60, m.u32(m.effects + 8)); [m.put(a + 0x24 + 16 * i, 1.0) for i in range(3)]; m.put(a + 0x94, -1.0, -1); m.put(a + 0x48, 255, 255, 255, 255); return a, rec
def attachments(_):
    """A child on a track: its matrix after the owner's frame has changed, and what an attachment in an attachment and a particle system get."""
    from world import World
    m = World(); base, now = [10., 20., 0., 0., 1., 1., 0., 1.], [40., 10., 90., 90., 2., 1., 0., 1.]; owner, rec = hung(m, [base, now, now]); a, _ = hung(m, [base]); b, _ = hung(m, [base]); places = []
    m.replace(0x526BC0, lambda x: (places.append((x.f32(x.esp + 4), x.f32(x.esp + 8))), x.ret(0, 8))); sy = m.call(0x527340, edx=m.u32(m.effects)); inner = m.alloc(4)
    m.put(owner + 0x20, 0); m.put(owner + 4, .5); m.put(owner + 0x10, 3); m.put(owner + 8, 0.0); m.call(0x407050, 2, m.u32(a + 0x9C), 5.0, 7.0, ebx=rec + 0x40); m.call(0x407050, 0, m.u32(sy + 0x28), 5.0, 7.0, ebx=rec + 0x40); m.call(0x407050, 2, m.u32(b + 0x9C), 1.0, 2.0, ebx=inner); m.call(0x407050, 3, m.u32(inner), 5.0, 7.0, ebx=rec + 0x40)
    m.call(0x479B20, ecx=owner); turn = times(own_matrix(now), inverse(own_matrix(base))); at = times(turn, [[1, 0, 5], [0, 1, 7], [0, 0, 1]])
    return tally([("animation", flat(matrix(m, a + 0x24)), flat(at)), ("in an attachment in it", flat(matrix(m, b + 0x24)), flat(times(at, [[1, 0, 1], [0, 1, 2], [0, 0, 1]]))), ("particles", places[-1] if places else (), (at[0][2], at[1][2]))])
def attacher(_):
    """The text of an attacher track followed: hang, other part, no text, and the rate that fits the feet to the owner's way."""
    from world import World
    m = World(); text = []
    def form(x):
        s = b"reanim\\" + c_text_at(x, x.arg(2)) + b".reanim"; p = x.alloc(len(s) + 1); x.write(p, s + b"\0"); x.put(x.arg(0) + 4, p); x.put(x.arg(0) + 0x14, len(s), 63); x.ret(x.arg(0))
    def scan(x):
        try: x.put(x.arg(2), float(c_text_at(x, x.arg(0)).split(b"]")[0].split(b",")[0])); x.ret(1)
        except ValueError: x.ret(0)
    m.replace(0x607010, form); m.replace(0x6A0B5D, scan); owner, rec = hung(m, [[-10. * i, 0., 0., 0., 1., 1., 0., 1.] for i in range(5)]); frames = m.u32(m.u32(m.u32(owner + 0xC)) + 4); m.put(owner + 8, 12.0)
    for words in ("attacher__Zombie__anim_idle[24][hold]", "attacher__Zombie__anim_eat[once][30]", "attacher__Zombie__anim_walk[12]", "attacher__Zombie__anim_walk[13]", "attacher__Zombie_paper", ""):
        said = m.text(words); [m.put(frames + 0x2C * i + 0x28, said) for i in range(5)]; m.call(0x47C130, owner, 0); at = m.u32(rec + 0x40)
        if not at: text.append(f"'{words}': nothing hangs"); continue
        hold = m.u32(m.u32(m.effects + 0xC)) + 0x30C * (at & 0xFFFF); c = m.u32(m.u32(m.effects + 8)) + 0xA0 * (m.u32(hold) & 0xFFFF); own = ""
        if "walk[12]" in words:
            g = m.call(0x47AFA0, m.text("_ground"), eax=0, ecx=c, ebx=c, edi=c, esi=c, edx=c); way = m.u32(m.u32(m.u32(c + 0xC)) + 12 * g + 4); first, n = m.i32(c + 0x18), m.i32(c + 0x1C); way = m.f32(way + 0x2C * (first + n - 1)) - m.f32(way + 0x2C * first); own = f" (our sum {n * (30 / way) / (4 / 12):.3f})"
        text.append(f"'{words}': kind {m.i32(c)} frames {m.i32(c + 0x18)} + {m.i32(c + 0x1C)} rate {m.f32(c + 8):.3f}{own} loop {m.i32(c + 0x10)} mixing {max(m.i32(m.u32(c + 0x58) + 0x60 * i) for i in range(m.i32(m.u32(c + 0xC) + 4)))} updates")
    return "; ".join(text)
def c_text_at(m, p): return m.read(p, 64).split(b"\0")[0]

def atlas(_):
    m = machine(); r = random.Random(4); text = []
    for n in (6, 20, 40, 64):
        a, o = m.alloc(0x510), m.alloc(8); sizes = [(r.randrange(4, 120), r.randrange(4, 120)) for _ in range(n)]; [m.put(a + 20 * i, 0, 0, w, h, 5000 + i) for i, (w, h) in enumerate(sizes)]; m.put(a + 0x500, n); m.call(0x4784D0, o, o + 4, esi=a, limit=50_000_000); w, h = m.i32(o), m.i32(o + 4)
        b = [[m.i32(a + 20 * i + 4 * k) for k in range(4)] for i in range(n)]; gap = min(max(q[0] - p[0] - p[2], p[0] - q[0] - q[2], q[1] - p[1] - p[3], p[1] - q[1] - q[3]) for i, p in enumerate(b) for q in b[:i])
        text.append(f"{n} pictures on {w} x {h}: least gap {gap}, first {b[0]}, beyond the right edge {max(p[0] + p[2] for p in b) - w}, lower {max(p[1] + p[3] for p in b) - h}, sorted {b == sorted(b, key=lambda p: (-p[3], -p[2]))}")
    m.replace(0x4781F0, lambda x: x.ret(7000))
    for f, pop in ((0x5FCC90, 0), (0x5FCD20, 0), (0x59E760, 4), (0x59E8C0, 0), (0x5210D0, 0), (0x59F180, 12)): m.replace(f, lambda x, pop=pop: x.ret(0, pop))
    pics = [m.alloc(0x60) for _ in range(3)]; [m.put(p + 0x24, *v) for p, v in zip(pics, ((20, 30, 1, 1), (40, 40, 1, 2), (300, 20, 1, 1)))]; f, t, d, a = m.alloc(0x2C * 4), m.alloc(12), m.alloc(16), m.alloc(0x510); [m.put(f + 0x2C * i + 0x20, p) for i, p in enumerate(pics)]; m.put(t, m.text("part"), f, 4); m.put(d, t, 1, 12.0, 0); m.call(0x4785D0, d, ecx=a)
    return "; ".join(text) + "; frames after building: " + ", ".join(f"{name} {'pointer kept' if m.u32(f + 0x2C * i + 0x20) == (pics + [1])[i] else m.u32(f + 0x2C * i + 0x20)}" for i, name in enumerate(("20 x 30", "40 x 40 in two cells", "300 x 20", "no picture")))

def numbers_of_kinds(_):
    m = machine(); return ", ".join(f"{name} {m.call(0x448A40, at) & 0xFFFFFFFF:#x}" for name, at in (("animations", 0x72687C), ("particles", 0x725964), ("trail", 0x723A24)))

def crossfade(life):
    """A particle of size 1 handed to an emitter of size 3 with CrossFadeDuration 10; its own ParticleDuration if any."""
    from world import World
    m = World(); text, sy, es, seen = m.text(""), m.alloc(0x2C), [], []; m.put(sy + 8, m.u32(m.effects))
    for size, own, fade in ((1, 50, 0), (3, life, 10)):
        d, e = m.alloc(0x200), m.alloc(0xB0); es.append(e); m.put(d + 0xC, 1); m.put(d + 0x1C, text, text)
        for at, v in ((0x2C, fade), (0x3C, -1), (0x44, -1), (0x4C, -1), (0x94, own), (0x9C, 900), (0x11C, size), (0x124, 1), (0xC4, 1)):
            if v: m.put(d + at, m.u32(track(m, [(0, v, v, 1, 1)])), 1)
        m.put(e, d, sy); m.put(e + 0x28, -1, 900); m.put(e + 0x3C, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0); m.put(e + 0x60, -1)
    old = m.call(0x5248E0, 0, 1, ecx=es[0]); m.call(0x525B60, ebx=es[0], esi=es[1], edi=old); ids, out = m.u32(m.effects) + 0x38, m.alloc(0x40)
    for n in range(24):
        new = [p for p in (m.u32(ids) + 0xA0 * i for i in range(m.i32(ids + 4))) if p != old and m.u32(p + 0x9C) >> 16]
        if not new: break
        m.call(0x525E10, new[0], out); seen.append(round(m.f32(out + 0x18), 2)); [m.call(0x525CD0, eax=e) for e in es]
    return f"size of the drawn one {seen}, alive then {m.i32(es[0] + 0x10)} + {m.i32(es[1] + 0x10)}"

CASES = [("curve kinds 0-13 without 8", curves, 0), ("value at/before the start and at the end, from 3 to 11", ends, 0), ("curve with keys", tracks, 0), ("duration 1", one_update, 0), ("loop kinds, 3 frames, rate 30, 3 updates", loops, 0), ("frame at a place", frame_at, 0), ("between two frames", between, 0), ("mixing from a kept pose", mix, 0),
         ("particle fields", fields, 0), ("emitter that ends", emitter, 0), ("emitter that loops", emitter, 8), ("trail, 8 points", trail, 8), ("trail, 50 points", trail, 50), ("colours", colours, 0), ("filters", filters, 0), ("clipping", clipping, 0), ("software triangles, 32 bits with alpha", drawers, 0x8888), ("software triangles, 32 bits", drawers, 0x888),
         ("drawing a group", drawing, 0), ("corners of a picture", corners, 0), ("a moment has passed", moments, 0), ("attachments", attachments, 0), ("attacher", attacher, 0), ("atlas", atlas, 0), ("first number of compiled files", numbers_of_kinds, 0), ("going over, new one 30 updates", crossfade, 30), ("going over, new one 5 updates", crossfade, 5), ("going over, new one without a duration", crossfade, 0)]
def run(i):
    try: return CASES[i][1](CASES[i][2])
    except Exception as e: return f"not run: {type(e).__name__} {str(e)[:200]}"

if __name__ == "__main__":
    with ProcessPoolExecutor(4) as pool:
        for case, text in zip(CASES, pool.map(run, range(len(CASES)))): print(f"{case[0]}: {text}")
