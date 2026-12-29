#!/usr/bin/env python3
"""zlib, libpng, libjpeg and the Ogg Vorbis decoder inside the original, run in the emulator on data made here and compared
with Python's zlib and our own sums. Of the user's archive only counts are shown.

  python tools/library_rules.py [--unused]   --unused: also lists the library functions no case ever ran
"""
import collections, math, random, struct, sys, zlib
from concurrent.futures import ProcessPoolExecutor
from framework_rules import machine, string
from pixel_rules import Files, Reader, archive, png, argb, pack
CRC, ADLER, UNCOMPRESS, INIT, INFLATE, RESET, END = 0x637A60, 0x66E630, 0x637C10, 0x65A6E0, 0x65A870, 0x65A600, 0x65A670
WRITE_PNG, WRITE_JPEG, DEFLATE_INIT, FIND_FILTER = 0x636360, 0x633640, 0x658750, 0x662790
OPEN, READ, INFO, TOTAL, CLEAR = 0x628F50, 0x647E80, 0x647E10, 0x6478A0, 0x6476E0
MALLOC, CALLOC, REALLOC, FREE, ERRNO, STREAMS, PRINT, PRINT_TO = 0x6A6F1F, 0x6A6E90, 0x6A67C4, 0x6A53BD, 0x6A702B, 0x6A2696, 0x6A72B7, 0x6A154C
FLOOR0 = 0x6875B0  # reads a floor of kind 0
RAN = set()

def watched(m):
    """Note which library functions run."""
    from calls import ROWS
    from unicorn import UC_HOOK_BLOCK
    starts = {a for a, r in ROWS.items() if r["category"] == "thirdparty" or 0x646140 <= a < 0x648000 or 0x68CDE0 <= a < 0x68EA80 or a in (CRC, UNCOMPRESS)}
    m.u.hook_add(UC_HOOK_BLOCK, lambda u, a, s, d: RAN.add(a) if a in starts else None, None, CRC, 0x68EA80); return m
def heap(m):
    """The C library's heap from our own memory; freed twice is noted."""
    size, m.freed, m.twice = {}, set(), 0
    def new(n): a = m.alloc(max(n, 1)); size[a] = n; m.freed.discard(a); return a
    def zeroed(x): n = x.arg(0) * x.arg(1); a = new(n); x.write(a, bytes(n)); x.ret(a)
    def again(x): old, n = x.arg(0), x.arg(1); a = new(n); x.write(a, x.read(old, min(size.get(old, 0), n))) if old else None; x.ret(a)
    def free(x):
        a = x.arg(0)
        if a: m.twice += a in m.freed; m.freed.add(a)
        x.ret(0)
    for a, f in ((MALLOC, lambda x: x.ret(new(x.arg(0)))), (CALLOC, zeroed), (REALLOC, again), (FREE, free)): m.replace(a, f)
    spot = m.alloc(256); m.said = 0  # messages to the error stream are only counted
    def said(x): m.said += 1; x.ret(0)
    for a, f in ((ERRNO, lambda x: x.ret(spot)), (STREAMS, lambda x: x.ret(spot)), (PRINT, said), (PRINT_TO, lambda x: (x.write(x.arg(0), b"\0"), x.ret(0)))): m.replace(a, f)
    return m
def reader(): q = Reader(); watched(heap(q.m)); return q
class Bits:
    """Lowest bit first (zlib, Vorbis) or highest first (JPEG)."""
    def __init__(self): self.bits = []
    def low(self, v, n): self.bits += [v >> i & 1 for i in range(n)]
    def high(self, v, n): self.bits += [v >> i & 1 for i in range(n - 1, -1, -1)]
    def low_bytes(self): b = self.bits + [0] * (-len(self.bits) % 8); return bytes(sum(b[i + k] << k for k in range(8)) for i in range(0, len(b), 8))
    def high_bytes(self, fill=1): b = self.bits + [fill] * (-len(self.bits) % 8); return bytes(sum(b[i + k] << 7 - k for k in range(8)) for i in range(0, len(b), 8))

def samples():
    r = random.Random(1); words = [bytes(r.choices(b"abcdefgh ", k=r.randint(2, 9))) for _ in range(60)]
    return {"empty": b"", "one byte": b"x", "noise": r.randbytes(9000), "words": b"".join(r.choices(words, k=9000)), "zeros": bytes(70000), "far": (far := r.randbytes(32000)) + far}
def packed(data, level=6, wide=15, strategy=0, dictionary=b""): c = zlib.compressobj(level, 8, wide, 8, strategy); return c.compress(data) + c.flush()
def unpack(m, data, room):
    src, dst, n = m.alloc(len(data) + 1), m.alloc(room + 1), m.alloc(4); m.write(src, data); m.put(n, room); v = m.call(UNCOMPRESS, dst, n, src, len(data), limit=0); return v, m.read(dst, m.u32(n)) if v == 0 else b""

def sums(_):
    m = watched(machine()); r = random.Random(2); good = [0, 0]; tests = [r.randbytes(n) for n in (0, 1, 7, 8, 9, 15, 16, 5551, 5552, 5553, 20000)] + [b"\xff" * 12000]
    for t in tests:
        p = m.alloc(len(t) + 1); m.write(p, t)
        for i, (f, own, start) in enumerate(((CRC, zlib.crc32, 0), (ADLER, zlib.adler32, 1), (CRC, zlib.crc32, 0x12345678), (ADLER, zlib.adler32, 0xFFF0FFF0))): good[i % 2] += m.call(f, start, p, len(t), limit=0) & 0xFFFFFFFF == own(t, start)
    return f"crc {good[0]} and adler {good[1]} of {2 * len(tests)} equal to Python's, also from a middle value; without data they give {m.call(CRC, 5, 0, 0)} and {m.call(ADLER, 5, 0, 0)}"
def inflating(_):
    m = watched(heap(machine())); base = m.top; right = count = 0
    for name, data in samples().items():
        for level, wide, strategy in ((0, 15, 0), (1, 15, 0), (6, 15, 0), (9, 9, 0), (6, 12, 2), (6, 15, 4)):
            m.top = base; count += 1; right += unpack(m, packed(data, level, wide, strategy), len(data)) == (0, data)
    out = [f"{right} of {count} streams of Python (stored, fixed and own codes, windows of 512 to 32768) come out whole"]
    data = samples()["words"][:6000]; z = packed(data); m.top = base
    def flip(at, by=1): b = bytearray(z); b[at] ^= by; return bytes(b)
    for name, b, room in (("room one short", z, 5999), ("cut off", z[:-9], 6000), ("sum wrong", flip(-1), 6000), ("head wrong", flip(1), 6000), ("method 7", bytes((0x77, 0x85)) + z[2:], 6000), ("window of 64K", bytes((0x88, 0x1C)) + z[2:], 6000), ("with a preset dictionary", bytes((0x78, 0xBB)) + z[2:], 6000)): out.append(f"{name}: {unpack(m, b, room)[0]}")
    s, src, dst = m.alloc(0x38), m.alloc(len(z)), m.alloc(7000); m.write(s, bytes(0x38)); raw = z[2:-4]; m.write(src, raw); m.call(INIT, s, -15, string(m, "1.1.3") + 4, 0x38); at = done = steps = 0; v = 0
    while v == 0: m.put(s, src + at, min(3, len(raw) - at)); m.put(s + 12, dst + done, 5); v = m.call(INFLATE, s, 2, limit=0); at = m.u32(s) - src; done = m.u32(s + 12) - dst; steps += 1
    out.append(f"without head, 3 bytes in and 5 out at a time: {'right' if m.read(dst, done) == data else 'wrong'} after {steps} steps, end code {v}")
    out.append(f"other version asked for: {m.call(INIT, s, 15, string(m, '2.1.3') + 4, 0x38)}, other size: {m.call(INIT, s, 15, string(m, '1.1.3') + 4, 0x34)}"); return "; ".join(out)
def broken_codes(_):
    m = watched(heap(machine())); out = []; r = random.Random(3)
    def head(b, lit, dist, order): b.low(1, 1); b.low(2, 2); b.low(lit - 257, 5); b.low(dist - 1, 5); b.low(len(order) - 4, 4); [b.low(v, 3) for v in order]
    def made(kind):
        b = Bits()
        if kind == "kind 3": b.low(7, 3)
        elif kind == "stored length wrong": b.low(1, 3); b.low(0, 5); b.low(5, 16); b.low(5, 16)
        elif kind == "too many codes": head(b, 288, 31, [1] * 4)
        elif kind == "length codes overfull": head(b, 257, 1, [1] * 19)
        elif kind == "length codes with gaps": head(b, 257, 1, [0, 0, 0, 3])
        elif kind == "repeat before any": head(b, 257, 1, [1, 0, 0, 1]); b.low(1, 1); b.low(0, 2)
        elif kind == "letters overfull": head(b, 257, 1, [0, 0, 0, 0] + [0] * 13 + [1, 0]); b.low(0, 258)
        elif kind == "fixed, distance code 30": b.low(3, 3); b.high(0b0000001, 7); b.high(30, 5)
        elif kind == "fixed, back past the start": b.low(3, 3); b.high(0b0000001, 7); b.high(4, 5); b.low(0, 1)
        return b"\x78\x9c" + b.low_bytes() + bytes(30)
    for kind in ("kind 3", "stored length wrong", "too many codes", "length codes overfull", "length codes with gaps", "repeat before any", "letters overfull", "fixed, distance code 30", "fixed, back past the start"):
        m.twice = 0; m.freed.clear(); v = unpack(m, made(kind), 300)[0]; out.append(f"{kind}: {v}" + (f", {m.twice} block freed twice" if m.twice else ""))
    return "; ".join(out)

def chunks(*parts): return b"\x89PNG\r\n\x1a\n" + b"".join(struct.pack(">I", len(d)) + k + d + struct.pack(">I", zlib.crc32(k + d)) for k, d in parts)
def random_png(r, w, h, colour, depth, extra=(), cut_idat=0):
    """A picture of noise, every line with another filter."""
    per = {0: 1, 2: 3, 3: 1, 4: 2, 6: 4}[colour]; size, step = (w * per * depth + 7) // 8, max(1, per * depth // 8); raw = b""; last = bytes(size)
    for y in range(h):
        row, kind = r.randbytes(size), y % 5; raw += bytes((kind,))
        for i in range(size):
            a = row[i - step] if i >= step else 0; u = last[i]; c = last[i - step] if i >= step else 0; p = a + u - c; near = min((a, u, c), key=lambda v: abs(p - v)); raw += bytes((row[i] - (0, a, u, a + u >> 1, near)[kind] & 255,))
        last = row
    data = zlib.compress(raw); parts = [(b"IHDR", struct.pack(">IIBBBBB", w, h, depth, colour, 0, 0, 0)), *([(b"PLTE", r.randbytes(3 << depth))] if colour == 3 else []), *extra]
    return chunks(*parts, *[(b"IDAT", data[i:i + cut_idat]) for i in range(0, len(data), cut_idat)] if cut_idat else [(b"IDAT", data)], (b"IEND", b""))
def reading_png(_):
    q = reader(); r = random.Random(4); out = []; good = []
    for colour, depths in ((0, (1, 2, 4, 8)), (2, (8,)), (3, (1, 2, 4, 8)), (4, (8,)), (6, (8,))):
        for d in depths:
            for clear in (False, True) if colour in (0, 2, 3) else (False,):
                extra = [(b"tRNS", {0: struct.pack(">H", 1), 2: bytes(6), 3: r.randbytes(2)}[colour])] if clear else []; b = random_png(r, 13, 11, colour, d, extra); good.append(q.read(q.PNG, b) == png(b))
    out.append(f"{sum(good)} of {len(good)} kinds with all five filters equal to our reading"); b = random_png(r, 13, 11, 6, 8, cut_idat=7); out.append(f"data in pieces of 7 bytes: {q.read(q.PNG, b) == png(b)}")
    plain = random_png(random.Random(5), 9, 6, 2, 8); want = png(plain)
    def told(name, b): g = q.read(q.PNG, b); out.append(f"{name}: " + ("no picture" if g is None else "same picture" if g == want else "other picture"))
    for name, extra in (("with gamma 1.0", [(b"gAMA", struct.pack(">I", 100000))]), ("with sRGB", [(b"sRGB", b"\0")]), ("with a ground colour", [(b"bKGD", bytes(6))]), ("unknown small-letter part", [(b"abCd", b"12")]), ("unknown capital part", [(b"ABCD", b"12")])): told(name, random_png(random.Random(5), 9, 6, 2, 8, extra))
    b = bytearray(plain); b[29] ^= 1; told("wrong sum of IHDR", bytes(b)); at = plain.index(b"IDAT"); n = struct.unpack(">I", plain[at - 4:at])[0]; b = bytearray(plain); b[at + 4 + n] ^= 1; told("wrong sum of IDAT", bytes(b)); told("cut inside IDAT", plain[:at + 40]); told("first byte wrong", b"\x88" + plain[1:])
    b = random_png(r, 8, 4, 2, 16); m = q.m; g = q.read(q.PNG, b); out.append(f"16 bits: " + ("no picture" if g is None else f"size {g[0]} x {g[1]}"))
    room = []; m.replace(0x68EAD7, lambda x: (room.append((x.alloc(x.arg(0) + 4096), x.arg(0))), x.write(room[-1][0], b"\xAA" * (x.arg(0) + 4096)), x.ret(room[-1][0]))); q.read(q.PNG, b); a, n = room[-1]; tail = m.read(a + n, 4096); out[-1] += f", writes {sum(v != 0xAA for v in tail)} bytes past its {n}"; return "; ".join(out)
def writing_png(_):
    q = reader(); m, f = q.m, q.f; r = random.Random(6); out = []; seen = []; body = m.read(DEFLATE_INIT, 8)
    from unicorn import UC_HOOK_CODE
    m.u.hook_add(UC_HOOK_CODE, lambda *a: seen.append([m.i32(m.esp + 8 + 4 * i) for i in range(5)]), None, DEFLATE_INIT, DEFLATE_INIT)
    for name, w, h, px in (("smooth", 40, 30, [pack(255, 6 * x, 8 * y, x * y & 255) for y in range(30) for x in range(40)]), ("noise", 40, 30, [r.getrandbits(32) for _ in range(1200)]), ("one colour", 200, 100, [0xFF102030] * 20000)):
        m.top = q.base; p = m.alloc(4 * w * h); m.write(p, struct.pack(f"<{w * h}I", *px)); image = m.alloc(16); m.put(image + 4, w, h, p); f.out.clear(); m.call(WRITE_PNG, string(m, "b"), image, 0, limit=0); b = bytes(f.out)
        kinds, at, data = [], 8, b""
        while at < len(b):
            n, k = struct.unpack(">I4s", b[at:at + 8]); d = b[at + 8:at + 8 + n]; assert zlib.crc32(k + d) == struct.unpack(">I", b[at + 8 + n:at + 12 + n])[0]; at += 12 + n; kinds.append(k.decode()); data += d if k == b"IDAT" else b""
        raw = zlib.decompress(data); used = collections.Counter(raw[y * (4 * w + 1)] for y in range(h)); c = zlib.compressobj(6, 8, 15, 8, 1); own = c.compress(raw) + c.flush()
        out.append(f"{name}: parts {' '.join(f'{k}*{n}' if n > 1 else k for k, n in collections.Counter(kinds).items())}, right when read back {png(b) == (w, h, px)}, lines per filter {dict(sorted(used.items()))}, {len(data)} bytes, today's zlib {len(own)}{' and equal' if own == data else ''}")
    out.append(f"packer set to level, method, window, memory, strategy {seen[0]}"); return "; ".join(out)

ZIG = sorted(range(64), key=lambda i: (i // 8 + i % 8, i // 8 if (i // 8 + i % 8) % 2 else i % 8))
COS = [[math.cos((2 * x + 1) * u * math.pi / 16) * (math.sqrt(.125) if u == 0 else .5) for u in range(8)] for x in range(8)]
def back(co):  # exact inverse transform of one block (rows of 8), to the values 0-255
    t = [[sum(co[8 * v + u] * COS[x][u] for u in range(8)) for x in range(8)] for v in range(8)]; return [[min(255, max(0, 128 + sum(t[v][x] * COS[y][v] for v in range(8)))) for x in range(8)] for y in range(8)]
AC = [run << 4 | size for run in range(16) for size in range(1, 11)] + [0, 0xF0]
def scan(b, n, blocks, first, last, dc=True):
    """Coefficients of blocks (component, values in zigzag) with codes of 4 and 8 bits; first..last as in a progressive scan."""
    size = lambda v: abs(v).bit_length(); extra = lambda v: b.high(v if v > 0 else v + (1 << size(v)) - 1, size(v)) if v else None
    for c, z in blocks:
        if first == 0: d = z[0] - n.get(c, 0); n[c] = z[0]; b.high(size(d), 4); extra(d)
        run = 0; end = max((i for i in range(max(first, 1), last + 1) if z[i]), default=0)
        for i in range(max(first, 1), last + 1):
            if i > end: b.high(AC.index(0), 8); break
            if not z[i]: run += 1; continue
            while run > 15: b.high(AC.index(0xF0), 8); run -= 16
            b.high(AC.index(run << 4 | size(z[i])), 8); extra(z[i]); run = 0
def make_jpeg(w, h, comps, grids, quant, mode, restart=0):
    """comps: (across, down) of each component; grids: its blocks by line."""
    seg = lambda k, d: bytes((255, k)) + struct.pack(">H", len(d) + 2) + d; stuffed = lambda b: b.high_bytes().replace(b"\xff", b"\xff\0")
    codes = seg(0xC4, b"\0" + bytes((0, 0, 0, 12)) + bytes(12) + bytes(range(12)) + b"\x10" + bytes(7) + bytes((len(AC),)) + bytes(8) + bytes(AC))
    out = b"\xff\xd8" + seg(0xDB, b"\0" + bytes(quant[i] for i in ZIG)) + seg(0xC2 if mode == "progressive" else 0xC0, struct.pack(">BHHB", 8, h, w, len(comps)) + b"".join(bytes((i + 1, a << 4 | d, 0)) for i, (a, d) in enumerate(comps))) + codes + (seg(0xDD, struct.pack(">H", restart)) if restart else b"")
    A, D = max(a for a, _ in comps), max(d for _, d in comps); across, down = -(-w // (8 * A)), -(-h // (8 * D)); zz = lambda c, y, x: [grids[c][y][x][i] for i in ZIG]
    mcu = lambda my, mx: [(c, zz(c, my * d + y, mx * a + x)) for c, (a, d) in enumerate(comps) for y in range(d) for x in range(a)]; sos = lambda cs, lo, hi: seg(0xDA, bytes((len(cs),)) + b"".join(bytes((c + 1, 0)) for c in cs) + bytes((lo, hi, 0)))
    order = [mcu(y, x) for y in range(down) for x in range(across)]; every = range(len(comps))
    if mode == "progressive":
        b = Bits(); scan(b, {}, [k for unit in order for k in unit], 0, 0); out += sos(every, 0, 0) + stuffed(b)
        for lo, hi in ((1, 5), (6, 63)):
            for c, (a, d) in enumerate(comps): b = Bits(); wide, high = -(-(-(-w * a // A)) // 8), -(-(-(-h * d // D)) // 8); scan(b, {}, [(c, zz(c, y, x)) for y in range(high) for x in range(wide)], lo, hi); out += sos([c], lo, hi) + stuffed(b)
        return out + b"\xff\xd9"
    out += sos(every, 0, 63); step = restart or len(order)
    for i in range(0, len(order), step): b = Bits(); scan(b, {}, [k for unit in order[i:i + step] for k in unit], 0, 63); out += (bytes((255, 0xD0 + (i // step - 1) % 8)) if i else b"") + stuffed(b)
    return out + b"\xff\xd9"
def reading_jpeg(_):
    q = reader(); r = random.Random(8); out = []; quant = [3 + i % 8 + i // 8 for i in range(64)]
    def grid(comps, w, h): A, D = max(a for a, _ in comps), max(d for _, d in comps); return [[[[(r.randint(-28, 28) if i == 0 else r.choice((0, 0, 0, r.randint(-4, 4))) if i % 8 + i // 8 < 6 else 0) for i in range(64)] for _ in range(-(-w // (8 * A)) * a)] for _ in range(-(-h // (8 * D)) * d)] for a, d in comps]
    def plane(blocks): v = [[back([c * k for c, k in zip(b, quant)]) for b in line] for line in blocks]; return [[p for b in line for p in b[y]] for line in v for y in range(8)]
    def wider(line, n): line = line[:n]; e = lambda i: line[min(max(i, 0), n - 1)]; return [(3 * e(i // 2) + e(i // 2 + (1 if i % 2 else -1))) / 4 for i in range(2 * n)]  # the "fancy" way: 3 parts near, 1 part next
    w, h = 29, 21; tests = {"grey": [(1, 1)], "colour 1x1": [(1, 1)] * 3, "colour 2x1": [(2, 1), (1, 1), (1, 1)], "colour 2x2": [(2, 2), (1, 1), (1, 1)]}
    for name, comps in tests.items():
        grids = grid(comps, w, h); g = {k: q.read(q.JPEG, make_jpeg(w, h, comps, grids, quant, k, 2 if k == "restarts" else 0)) for k in ("plain", "progressive", "restarts")}; planes = [plane(b) for b in grids]
        if comps[0][0] == 2:
            n, rows = -(-w // 2), -(-h // comps[0][1]); full = [planes[0]]
            for p in planes[1:]:
                if comps[0][1] == 2: near = lambda i: p[min(max(i, 0), rows - 1)]; p2 = [[(3 * a + b) / 4 for a, b in zip(near(y // 2), near(y // 2 + (1 if y % 2 else -1)))] for y in range(2 * rows)]; full.append([wider(l, n) for l in p2])
                else: full.append([wider(l, n) for l in p])
            planes = full
        worst = 0
        for y in range(h):
            for x in range(w):
                Y = planes[0][y][x]; got = argb(g["plain"][2][y * w + x])[1:]
                if len(comps) == 1: want = (Y,) * 3
                else: u, v = planes[1][y][x] - 128, planes[2][y][x] - 128; want = (Y + 1.402 * v, Y - .344136 * u - .714136 * v, Y + 1.772 * u)
                worst = max(worst, *(abs(min(255, max(0, a)) - b) for a, b in zip(want, got)))
        out.append(f"{name}: off by at most {worst:.1f}, with restarts same {g['restarts'] == g['plain']}, progressive same {g['progressive'] == g['plain']}")
    b = make_jpeg(w, h, comps, grids, quant, "plain"); g2 = q.read(q.JPEG, b[:(b.index(b"\xff\xda") + len(b)) // 2]); out.append(f"cut in the middle of the data: {'no picture' if g2 is None else 'picture, %d of %d lines whole' % (next((y for y in range(h) if g2[2][y * w:y * w + w] != g['plain'][2][y * w:y * w + w]), h), h)}"); b9 = b.replace(b"\xff\xc0", b"\xff\xc9", 1); out.append(f"arithmetic coding: {'no picture' if q.read(q.JPEG, b9) is None else 'picture'}"); return "; ".join(out)
def writing_jpeg(_):
    q = reader(); m, f = q.m, q.f; n = 40; px = [pack(255, 6 * x, 6 * y, 3 * (x + y)) for y in range(n) for x in range(n)]; out = []; steps = {}
    for quality in (0, 40, 50, 51, 80, 100):
        m.top = q.base; p = m.alloc(4 * n * n); m.write(p, struct.pack(f"<{n * n}I", *px)); image = m.alloc(16); m.put(image + 4, n, n, p); f.out.clear(); m.call(WRITE_JPEG, string(m, "b"), image, quality, limit=0); b = bytes(f.out); at, parts = 2, []
        while b[at + 1] != 0xDA:
            k, size = b[at + 1], struct.unpack(">H", b[at + 2:at + 4])[0]; d = b[at + 4:at + 2 + size]; at += 2 + size; parts.append(k)
            if k == 0xC0: steps.setdefault(d[7], []).append(quality)
            if k == 0xDB: out.append(f"{quality}/{d[0]}: steps {d[1]} to {max(d[1:65])}")
    return f"segments {' '.join(f'{k:02x}' for k in parts)}, baseline, codes sent as {len([k for k in parts if k == 0xC4])} tables; brightness blocks by quality " + ", ".join(f"{k >> 4}x{k & 15} at {v}" for k, v in steps.items()) + "; tables of steps, quality/number: " + ", ".join(out)

def ogg_sum(b, table=[]):
    if not table:
        for i in range(256):
            v = i << 24
            for _ in range(8): v = v << 1 ^ (0x04C11DB7 if v >> 31 else 0); v &= 0xFFFFFFFF
            table.append(v)
    v = 0
    for x in b: v = (v << 8 & 0xFFFFFFFF) ^ table[v >> 24 ^ x]
    return v
def page(packets, number, kind, place, serial=77):
    lace = b"".join(b"\xff" * (len(p) // 255) + bytes((len(p) % 255,)) for p in packets); b = b"OggS\0" + bytes((kind,)) + struct.pack("<qIII", place, serial, number, 0) + bytes((len(lace),)) + lace + b"".join(packets); return b[:22] + struct.pack("<I", ogg_sum(b)) + b[26:]
SHORT, LONG = 128, 512
VALUES = [(a - 1.5, b - 1.5) for b in range(4) for a in range(4)]  # what the second book stands for
def make_vorbis(r, blocks):
    """A small stereo stream with coupled channels, straight-line floors, one book of pairs; returns file and spectra."""
    ident = b"\1vorbis" + struct.pack("<IBIiiiBB", 0, 2, 22050, 0, 0, 0, int(math.log2(SHORT)) | int(math.log2(LONG)) << 4, 1); note = b"\3vorbis" + struct.pack("<I", 1) + b"x" + struct.pack("<I", 0) + b"\1"; b = Bits(); [b.low(c, 8) for c in b"\5vorbis"]
    b.low(1, 8)  # two books
    b.low(0x564342, 24); b.low(1, 16); b.low(2, 24); b.low(0, 2); [b.low(0, 5) for _ in range(2)]; b.low(0, 4)  # one bit: which class
    b.low(0x564342, 24); b.low(2, 16); b.low(16, 24); b.low(0, 2); [b.low(3, 5) for _ in range(16)]; b.low(1, 4); b.low(0x80000000 | 787 << 21 | 3, 32); b.low(788 << 21 | 1, 32); b.low(1, 4); b.low(0, 1); [b.low(v, 2) for v in range(4)]
    b.low(0, 6); b.low(0, 16)
    b.low(1, 6)  # two floors of kind 1: no parts, only both ends
    for size in (SHORT, LONG): b.low(1, 16); b.low(0, 5); b.low(0, 2); b.low(int(math.log2(size // 2)), 4)
    b.low(1, 6)
    for size in (SHORT, LONG): b.low(1, 16); b.low(0, 24); b.low(size // 2, 24); b.low(15, 24); b.low(1, 6); b.low(0, 8); b.low(1, 3); b.low(0, 1); b.low(0, 3); b.low(0, 1); b.low(1, 8)
    b.low(1, 6)
    for i in range(2): b.low(0, 16); b.low(0, 1); b.low(1, 1); b.low(0, 8); b.low(0, 1); b.low(1, 1); b.low(0, 2); b.low(0, 8); b.low(i, 8); b.low(i, 8)
    b.low(1, 6)
    for i in range(2): b.low(i, 1); b.low(0, 16); b.low(0, 16); b.low(i, 8)
    b.low(1, 1); packets, spectra = [], []
    for i, long in enumerate(blocks):
        half = (LONG if long else SHORT) // 2; p = Bits(); p.low(0, 1); p.low(long, 1)
        if long: p.low(blocks[i - 1] if i else 0, 1); p.low(blocks[i + 1] if i + 1 < len(blocks) else 0, 1)
        ends = [(r.randint(100, 220), r.randint(100, 220)) for _ in range(2)]; res = [[0.0] * half, [0.0] * half]
        for e in ends: p.low(1, 1); p.low(e[0], 8); p.low(e[1], 8)
        for part in range(half // 16):
            kinds = [int(r.random() < .3) for _ in range(2)]; [p.low(k, 1) for k in kinds]
            for c in range(2):
                for at in range(16 * part, 16 * part + 16, 2) if not kinds[c] else (): v = r.randrange(16); p.high(v, 4); res[c][at:at + 2] = VALUES[v]
        for k in range(half):  # from size and angle back to left and right
            size, turn = res[0][k], res[1][k]
            if size > 0: res[0][k], res[1][k] = (size, size - turn) if turn > 0 else (size + turn, size)
            else: res[0][k], res[1][k] = (size, size + turn) if turn > 0 else (size - turn, size)
        spec = []
        for c, (y0, y1) in enumerate(ends): dy = y1 - y0; line = [y0 + (abs(dy) * k // half) * (1 if dy > 0 else -1) for k in range(half)]; spec.append([x * math.exp((l - 255) * 0.0629612) for x, l in zip(res[c], line)])
        packets.append(p.low_bytes()); spectra.append(spec)
    return ident, note, b.low_bytes(), packets, spectra
def expected(blocks, spectra):
    """Transform, window and overlap in plain arithmetic."""
    curve = lambda n: [math.sin(math.pi / 2 * math.sin((i + .5) / n * math.pi / 2) ** 2) for i in range(n)]; out = [[], []]; last = None
    for i, long in enumerate(blocks):
        n = LONG if long else SHORT; half = n // 2; table = [math.cos(math.pi / (2 * n) * k) for k in range(4 * n)]; now = []
        for c in range(2): now.append([sum(x * table[(2 * t + 1 + half) * (2 * k + 1) % (4 * n)] for k, x in enumerate(spectra[i][c]) if x) for t in range(n)])
        if last:
            before = len(last[0]); shared = min(before, n) // 2; up = curve(shared); size = before // 4 + n // 4
            for c in range(2):
                for t in range(size):
                    a, b = before // 2 + t, half - (before // 4 + n // 4) + t - (n // 4 - before // 4) + 0; b = t - (before // 4 - n // 4); s = t - (before // 4 - shared // 2)
                    out[c].append((last[c][a] * (1 if s < 0 else up[shared - 1 - s]) if s < shared else 0) + (now[c][b] * (1 if s >= shared else up[s]) if s >= 0 else 0))
        last = now
    return out
class Sound:
    def __init__(self):
        self.m = m = watched(heap(machine())); self.data = b""; self.at = 0; self.base = m.top
        def give(x): b = self.data[self.at:self.at + x.arg(1) * x.arg(2)]; x.write(x.arg(0), b); self.at += len(b); x.ret(len(b) // max(1, x.arg(1)))
        def seek(x): self.at = x.i32(x.esp + 8) + (0, self.at, len(self.data))[x.arg(2)]; x.ret(0)
        for a, f in ((0x6280A0, give), (0x628010, seek), (0x628060, lambda x: x.ret(self.at)), (0x627FB0, lambda x: x.ret(0))): m.replace(a, f)
    def play(self, data, most=1 << 30, room=4096):
        m = self.m; m.top = self.base; self.data, self.at = data, 0; vf = m.alloc(0x400); m.write(vf, bytes(0x400)); v = m.call(OPEN, 1, vf, 0, 0, limit=0)
        if v < 0: return v, None, b""
        i = m.call(INFO, vf, -1) & 0xFFFFFFFF; facts = (m.u32(i + 4), m.u32(i + 8), m.call(TOTAL, vf, -1, limit=0)); buf, sect, out = m.alloc(room), m.alloc(4), b""; self.odd = []
        while len(out) < most:
            n = m.call(READ, vf, buf, room, sect, limit=0)
            if n < 0: self.odd.append(n)
            elif n: out += m.read(buf, n)
            else: break
        m.call(CLEAR, vf, limit=0); return 0, facts, out
def sound(_):
    s = Sound(); r = random.Random(9); blocks = [0, 0, 1, 1, 0, 1, 0, 0, 1]; ident, note, setup, packets, spectra = make_vorbis(r, blocks); want = expected(blocks, spectra); total = len(want[0]); ends, n = [], 0
    for a, b in zip([None] + blocks, blocks): n += 0 if a is None else ((LONG if a else SHORT) + (LONG if b else SHORT)) // 4; ends.append(n)
    peak = max(abs(x) for c in want for x in c); top = [page([ident], 0, 2, 0), page([note, setup], 1, 0, 0)]; file = lambda skip=None, last=total: b"".join(top + [page(packets[:5], 2, 0, ends[4]), page(packets[5:7], 3, 0, ends[6]), page(packets[7:], 4, 4, last)])
    v, facts, raw = s.play(file()); got = struct.unpack(f"<{len(raw) // 2}h", raw); out = [f"made here ({len(blocks)} blocks of {SHORT} and {LONG}, 2 channels coupled): opened {v}, channels, rate, length {facts}, {len(got) // 2} samples of {total} expected"]
    pairs = [(got[2 * t + c], max(-32768, min(32767, 32768 * want[c][t]))) for t in range(min(total, len(got) // 2)) for c in range(2)]; out.append(f"largest value {32768 * peak:.0f}, off from our own transform by at most {max(abs(a - b) for a, b in pairs):.1f}")
    v, facts, raw2 = s.play(file(last=total - 50)); out.append(f"end mark 50 samples earlier: length {facts[2]}, {len(raw2) // 4} samples given, same as before {raw2 == raw[:len(raw2)]}")
    b = bytearray(file()); at = len(b"".join(top)) + 60; b[at] ^= 1; v, facts, raw3 = s.play(bytes(b)); out.append(f"one bit wrong in the first sound page: opened {v}, {len(raw3) // 4} samples, odd results {s.odd}")
    b = file().replace(b"\1vorbis", b"\1vorbiz", 1); out.append(f"wrong name in the head: {s.play(b)[0]}"); out.append(f"not Ogg: {s.play(bytes(5000))[0]}"); return "; ".join(out)
def game_sounds(_):
    s = Sound(); files = archive(lambda n, b: n.endswith(".ogg")); kinds = collections.Counter(); whole = count = 0
    for n, b in files.items(): i = b.index(b"\1vorbis"); kinds[(b[i + 11], struct.unpack("<I", b[i + 12:i + 16])[0], 1 << (b[i + 28] & 15), 1 << (b[i + 28] >> 4))] += 1
    makers = collections.Counter(b[(i := b.index(b"\3vorbis")) + 11:i + 11 + struct.unpack("<I", b[i + 7:i + 11])[0]].decode("latin1") for b in files.values())
    for b in sorted(files.values(), key=len)[:14]:
        v, facts, raw = s.play(b); last = struct.unpack("<q", b[b.rindex(b"OggS") + 6:b.rindex(b"OggS") + 14])[0]; count += 1; whole += v == 0 and len(raw) == 2 * facts[0] * last == 2 * facts[0] * facts[2]
    opened = 0; RAN.discard(FLOOR0)
    for b in files.values(): opened += s.play(b, most=0)[0] == 0
    return f"{len(files)} files; channels, rate, block sizes: " + ", ".join(f"{k} {n}" for k, n in sorted(kinds.items())) + f"; made with " + ", ".join(f"{k} ({n})" for k, n in makers.most_common()) + f"; the {count} smallest give exactly the samples their last page states: {whole}; all open: {opened == len(files)}, old kind of floor (0) in any: {FLOOR0 in RAN}"
def game_pictures(_):
    q = reader(); files = archive(lambda n, b: b[:2] == b"\xff\xd8"); kinds = collections.Counter()
    for b in files.values():
        at = 2
        while b[at + 1] not in (0xC0, 0xC1, 0xC2): at += 2 + struct.unpack(">H", b[at + 2:at + 4])[0]
        kinds[f"{'progressive' if b[at + 1] == 0xC2 else 'plain'} {b[at + 9]} parts first {b[at + 11] >> 4}x{b[at + 11] & 15}"] += 1
    small = sorted(files.values(), key=len)[:6] + [min((b for b in files.values() if b"\xff\xc2" in b[:3000]), key=len, default=b"")]; done = sum(q.read(q.JPEG, b) is not None for b in small if b)
    heads = collections.Counter(b[24:26] + b[28:29] for n, b in archive(lambda n, b: b[:4] == b"\x89PNG").items()); return f"jpeg: " + ", ".join(f"{k}: {n}" for k, n in sorted(kinds.items())) + f"; {done} read; png by bits, colour, interlace: " + ", ".join(f"{k[0]}/{k[1]}/{k[2]} {n}" for k, n in sorted(heads.items()))

CASES = [("sums", sums), ("inflate", inflating), ("inflate, broken codes", broken_codes), ("png read", reading_png), ("png written", writing_png), ("jpeg read", reading_jpeg), ("jpeg written", writing_jpeg), ("sound", sound), ("the game's sounds", game_sounds), ("the game's pictures", game_pictures)]
def run(i):
    RAN.clear()
    try: return CASES[i][1](0), set(RAN)
    except Exception as e: return f"not run: {type(e).__name__} {str(e)[:200]}", set(RAN)
if __name__ == "__main__":
    ran = set(); pick = [i for i, c in enumerate(CASES) if not [a for a in sys.argv[1:] if a[0] != "-"] or c[0] in sys.argv]
    with ProcessPoolExecutor(2) as pool:
        for i, (text, seen) in zip(pick, pool.map(run, pick)): print(f"{CASES[i][0]}: {text}", flush=True); ran |= seen
    if "--unused" in sys.argv:
        from calls import ROWS
        idle = [a for a, r in sorted(ROWS.items()) if (r["category"] == "thirdparty" or 0x646140 <= a < 0x648000) and a not in ran]; print(f"never run here ({len(idle)}): " + " ".join(f"{a:x}:{ROWS[a]['name']}" for a in idle))
