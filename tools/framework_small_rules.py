#!/usr/bin/env python3
"""Small functions of the framework with a rule of their own, run in the emulator and compared with our own statement of the rule
(random numbers, loudness, matrix, scroll bar, addresses, places, ratios). What is only printed has no statement to compare with.

  python tools/framework_small_rules.py
"""
import math, random, struct
from concurrent.futures import ProcessPoolExecutor
from framework_rules import f64, halves, machine, real, string, told
CODE = 0x0EFF0800
f32 = lambda v: struct.unpack("<f", struct.pack("<f", v))[0]
bits = lambda v: struct.unpack("<I", struct.pack("<f", v))[0]
def fraction(m):
    """The number with a fraction a function gave back, taken off the processor's stack."""
    from unicorn import x86_const as X
    top = m.u.reg_read(X.UC_X86_REG_FPSW) >> 11 & 7; mant, exp = m.u.reg_read(X.UC_X86_REG_FP0 + top); m.u.reg_write(X.UC_X86_REG_FPSW, 0); m.u.reg_write(X.UC_X86_REG_FPTAG, 0xFFFF)
    return 0.0 if not mant else (-1 if exp >> 15 else 1) * math.ldexp(mant, (exp & 0x7FFF) - 16446)
def differ(name, pairs):
    pairs = list(pairs); bad = [p for p in pairs if p[-2] != p[-1]]
    return f"{name}: {len(pairs)} tried, {len(bad)} differ" + (f", first {bad[0]}" if bad else "")

class Twister:
    """Our statement: the usual twister (2002 seeding), seed 4357 for 0, top bit of each number dropped."""
    def __init__(self, seed): self.r = random.Random(); s = [seed or 4357]; [s.append((0x6C078965 * (s[-1] ^ s[-1] >> 30) + i) & 0xFFFFFFFF) for i in range(1, 624)]; self.r.setstate((3, tuple(s) + (624,), None))
    def next(self): return self.r.getrandbits(32) & 0x7FFFFFFF
def numbers(_):
    m = machine(); out = []; a = m.alloc(0x9C8)
    for seed in (0, 1, 4357, 0x80000000, 0xFFFFFFFF):
        m.call(0x5FD530, seed, ecx=a); t = Twister(seed); out.append(differ(f"seed {seed:#x}", ((i, m.call(0x5FD690, ecx=a), t.next()) for i in range(1500))))
    m.call(0x5FD550, ecx=a); t = Twister(4357); out.append(differ("made without a seed", ((i, m.call(0x5FD670, ecx=a), t.next()) for i in range(50))))
    out.append(differ("whole number below n = remainder", ((n, m.call(0x5FD860, n, ecx=a), t.next() % n) for n in (1, 2, 3, 7, 100, 1000, 0x7FFFFFFF, 0xFFFFFFFF) for _ in range(40)))); rows = []
    for n in (1.0, 0.1, 100.0, -5.0):
        for _ in range(60): m.call(0x5FD8C0, bits(n), ecx=a); rows.append((n, f32(fraction(m)), f32(t.next() / 0x7FFFFFFF * f32(n))))
    out.append(differ("with a fraction = number / 2147483647 x n", rows)); G = 0x7E2E00; m.call(0x605330, 9); t = Twister(9)
    out.append(differ("the game's own, seed 9", ((n, m.call(0x6052F0, n), t.next() % n) for n in (5, 100) for _ in range(50))))
    held = []; m.replace(0x5FD690, lambda x: x.ret(held[0])); row = []
    for v in (0, 0x7FFFFFBE, 0x7FFFFFBF, 0x7FFFFFC0, 0x7FFFFFFF): held[:] = [v]; m.call(0x5FD880, bits(1.0), ecx=a); row.append(f"{v:#x} {fraction(m):.9g}")
    out.append("fraction below 1 for the numbers " + ", ".join(row)); row = []
    for up in (0, 0, 1, 1, 1): m.call(0x5FD570, up); row.append(m.i32(0x731D70))
    out.append(f"counter after up, up, down, down, down: {row}"); return "; ".join(out)

def loudness(_):
    m = machine(); a = m.alloc(0x30A0); own = lambda v: (lambda d: d if d >= -2000 else -10000)(int(2333 * (math.log10(9 * v + 1) - 1)))
    rows = [(v, m.call(0x628680, *halves(v), ecx=a), own(v)) for v in [i / 200 for i in range(201)] + [1.5, 2.0]]; edge = min(v for v, got, _ in rows if got > -10000)
    return differ("hundredths of a decibel = 2333 x (log10(9v + 1) - 1), below -2000 silence", rows) + f"; quietest step of 0.005 still heard {edge}; above 1 not cut: 1.5 {rows[-2][1]}, 2 {rows[-1][1]}"

def matrix(_):
    m = machine(); a = m.alloc(0x24); rng = random.Random(5); rows = []; I = [[float(i == j) for j in range(3)] for i in range(3)]
    mul = lambda p, q: [[sum(p[i][k] * q[k][j] for k in range(3)) for j in range(3)] for i in range(3)]; got = lambda: [[m.f32(a + 12 * i + 4 * j) for j in range(3)] for i in range(3)]
    for _ in range(40):
        m.write(a, b"\x55" * 36); m.call(0x5F6D90, ecx=a); mine = I; rows.append(("new", got(), I))
        for _ in range(4):
            x, y = (rng.randint(-32, 32) / 4 for _ in range(2))
            if rng.random() < .5: m.call(0x5F6DE0, bits(x), bits(y), ecx=a); mine = mul([[1, 0, x], [0, 1, y], [0, 0, 1]], mine)
            else: m.call(0x5F6EB0, bits(x), bits(y), ecx=a); mine = mul([[x, 0, 0], [0, y, 0], [0, 0, 1]], mine)
            rows.append(((x, y), got(), mine))
    return differ("shift and stretch put in front (they act after what is there)", rows)

def bar(_):
    m = machine(); s = m.alloc(0x120); t = m.alloc(0x180); m.write(t, m.read(0x6FC5E4, 92 * 4)); m.put(s, t); out = []; heard = []; rng = random.Random(6)
    ear, vt = m.alloc(8), m.alloc(16); m.put(ear, vt); m.put(vt, CODE); m.put(s + 0xFC, ear); m.replace(CODE, lambda x: (heard.append(f64(x, x.esp + 8)), x.ret(0, 12)))
    for slot, args in ((17, 0), (31, 1), (37, 1)): at = CODE + 0x100 + 8 * slot; m.put(t + 4 * slot, at); m.replace(at, lambda x, n=args: x.ret(0, 4 * n))
    kid = m.alloc(0x100); m.put(kid, t); m.put(s + 0xA4, kid, kid); m.put(s + 0xD4, 0); places, back, sides, ends = [], [], [], []; near = 0
    for _ in range(150):
        size, wide = rng.randint(60, 400), rng.randint(10, 30); top = rng.randint(20, 900); page = rng.randint(1, top - 1); value = rng.randint(0, top - page); m.put(s + 0x40, 0, 0, wide, size); real(m, s + 0xC0, float(top)); real(m, s + 0xC8, float(page)); real(m, s + 0xB8, float(value))
        track = m.call(0x552F00, ecx=s); thumb = max(8, int(track * page / top + .5)); at = int((track - thumb) * value / (top - page) + .5); places.append(((track, top, page, value), (m.call(0x552FA0, ecx=s), m.call(0x553020, ecx=s)), (thumb, at)))
        first = m.call(m.u32(t + 4 * 88), ecx=s); lead = (size - track) // 2
        for y in (lead + first - 1, lead + first, lead + first + thumb - 1, lead + first + thumb): p = y - lead; sides.append(((size, y), m.call(0x5539D0, 0, y, ecx=s), -1 if p < first else int(p >= first + thumb)))
        if track > thumb: m.call(0x5536A0, at, ecx=s); near = max(near, abs(f64(m, s + 0xB8) - value) * (track - thumb) / (top - page)); back.append((at, round(f64(m, s + 0xB8), 6), round(at * (top - page) / (track - thumb), 6)))
        for v in (top - page, top - page - 1, top - page - 2): real(m, s + 0xB8, float(v)); ends.append((v, m.call(0x552C80, ecx=s) & 255, int(top - page - v <= 1)))
        m.call(0x552CD0, ecx=s); ends.append(("to the end", f64(m, s + 0xB8), float(top - page)))
    out += [differ("size and place of the thumb", places), differ("value from a place", back) + f", off by {near:.2f} px at most", differ("before, on, behind the thumb", sides), differ("at the end = one line or less missing; go to the end", ends)]
    sl = m.alloc(0x120); st = m.alloc(0x180); m.write(st, m.read(0x6FC5E4, 0x140)); m.put(sl, st); m.put(st + 76, CODE + 0x100 + 8 * 17); row = []
    for v in (-1.0, 0.0, 0.3, 1.0, 7.0): m.call(0x5514E0, *halves(v), ecx=sl); row.append((v, f64(m, sl + 0xA8), min(1.0, max(0.0, v))))
    out.append(differ("slider value cut to 0 to 1", row)); return "; ".join(out)

def addresses(_):
    m = machine(); m.replace(0x6017D0, lambda x: x.ret(0)); m.replace(0x601E30, lambda x: x.ret(0)); out = []
    def number(x):
        a = x.arg(0); t = x.read(a, 12).split(b"\0")[0].decode("latin1").lstrip(); n = 0
        for c in t:
            if not c.isdigit(): break
            n = n * 10 + int(c)
        x.ret(n)
    m.replace(0x6A0E1B, number)
    for t in ("http://made.example/a?b=c", "https://made.example/x", "http://made.example", "http://made.example:8080/x", "https://made.example:81/x", "http://me:word@made.example/x", "http://me:word@made.example:81/x", "http://me@made.example/x", "http://a:b:c/x", "made.example/x", "http://made.example:/x"):
        h, w = m.alloc(0x200), m.alloc(0x200); m.call(0x601100, string(m, t), ecx=h); m.call(0x6021C0, string(m, t), ecx=w); state = m.u32(w + 0x188)
        a = [told(m, h + 0x98), m.u32(h + 0xB4), told(m, h + 0xB8)]; b = [told(m, w + 0xAC), m.u32(w + 0xC8), told(m, w + 0xCC)]; b += [f"as {told(m, w + 0x74)}, {told(m, w + 0x90)}"] if told(m, w + 0x74) else []
        out.append(f"{t}: plain {' '.join(map(str, a))} | other " + (" ".join(str(x) or "-" for x in b) if state == 2 else f"error {state}"))
    return "; ".join(out)
def escaping(_):
    m = machine(); kept = ""; odd = []
    for c in range(1, 256):
        a = m.alloc(0x1C); m.call(0x6055A0, a, string(m, chr(c))); r = told(m, a)
        if r == chr(c): kept += r
        elif r != f"%{c:02X}": odd.append((c, r))
    changed = [c for c in range(1, 256) if chr(c) not in kept]
    return "changed to % and two digits: " + " ".join(f"{c:#04x}" for c in changed) + f"; all {len(kept)} others stay, also {sum(c > '~' for c in kept)} from 0x7f on; other results: {odd or 'none'}"

def places(_):
    m = machine(); a, b = m.alloc(0xA0), m.alloc(0xA0); [m.put(x, 0x6FBFF4) for x in (a, b)]; rng = random.Random(7); inside, meet, out = [], [], []
    for _ in range(300):
        r, q = ([rng.randint(-20, 20), rng.randint(-20, 20), rng.randint(0, 20), rng.randint(0, 20)] for _ in range(2)); m.put(a + 0x40, *r); m.put(b + 0x40, *q); x, y = rng.choice((r[0] - 1, r[0], r[0] + r[2] - 1, r[0] + r[2])), rng.choice((r[1] - 1, r[1], r[1] + r[3] - 1, r[1] + r[3]))
        inside.append(((r, x, y), m.call(0x550FC0, x, y, ecx=a) & 255, int(r[0] <= x < r[0] + r[2] and r[1] <= y < r[1] + r[3])))
        meet.append(((r, q), m.call(0x54BD10, b, ecx=a) & 255, int(r[0] < q[0] + q[2] and q[0] < r[0] + r[2] and r[1] < q[1] + q[3] and q[1] < r[1] + r[3])))
    out += [differ("point in a widget, right and lower edge outside", inside), differ("two widgets meet, touching is not enough", meet)]; m2 = m.alloc(8)
    out.append("digits of " + ", ".join(f"{n}: " + digits(m, a, n) for n in (0, 9, 10, 99, 100, 999999999, -5, -100)))
    ratio = [];
    for x, y in ((800, 600), (1280, 1024), (5, 0), (7, 3), (0, 4)): m.call(0x612320, x, y, ecx=m2); g = math.gcd(x, y); ratio.append(((x, y), (m.i32(m2), m.i32(m2 + 4)), (x // g, y // g)))
    out.append(differ("shape of the picture in lowest terms", ratio)); m.replace(0x6A2987, lambda x: x.ret(ord(chr(x.arg(0)).lower()) if x.arg(0) < 128 else x.arg(0)))
    out.append(f"keys with Alt that slot 84 claims: {[c for c in range(256) if m.call(0x5D9A40, c) & 255]}"); return "; ".join(out)
def digits(m, a, n):
    try: return str(m.call(0x550E50, n, ecx=a, limit=100_000))
    except RuntimeError: return "never ends"
def sounds(_):
    m = machine(); a = m.alloc(0x30A0); out = []; full = lambda n: [m.put(a + 4 + 4 * i, int(i in n)) for i in range(256)]
    for name, n in (("none", ()), ("the last", (255,)), ("all but 0", range(1, 256)), ("all", range(256)), ("0 to 9", range(10))): full(n); out.append(f"places taken {name}: next {m.call(0x62A010, ecx=a)}, counted {m.call(0x62A050, ecx=a)}")
    out.append("volume of the list taken for place " + ", ".join(f"{n}: {m.call(0x62A0A0, n, *halves(.5), ecx=a) & 255}" for n in (0, 255, 256, -1))); return "; ".join(out)

CASES = [("random numbers", numbers), ("loudness", loudness), ("matrix", matrix), ("scroll bar", bar), ("addresses, two readers", addresses), ("escaping", escaping), ("places", places), ("sounds", sounds)]
def run(i):
    try: return CASES[i][1](0)
    except Exception as e: return "not run: " + repr(e)[:300]

if __name__ == "__main__":
    with ProcessPoolExecutor(2) as pool:
        for (name, _), text in zip(CASES, pool.map(run, range(len(CASES)))): print(f"{name}: {text}")
