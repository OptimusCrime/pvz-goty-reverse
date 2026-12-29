#!/usr/bin/env python3
"""The small functions with sums or conditions: each run in the emulator over a range of inputs and compared with the rule as written in re/small_functions.md.

  python tools/small_rules.py
"""
import datetime, math, struct
from concurrent.futures import ProcessPoolExecutor
from emulate import Machine
GRID = [-400.0, -7.5, -1.5, -0.5, -0.25, 0.0, 0.25, 0.49, 0.5, 1.0, 2.5, 3.75, 80.0, 799.5]
f32 = lambda v: struct.unpack("<f", struct.pack("<f", v))[0]
byte = lambda m, a: m.read(a, 1)[0]

def real(m, address, *stack, **regs):
    """Call a function that leaves a decimal in the FPU: a stub stores it."""
    if not hasattr(m, "stub"): m.stub = m.alloc(64)
    a = m.stub; code = b"\x8f\x05" + struct.pack("<I", a + 48) + b"\xe8" + struct.pack("<i", address - a - 11) + b"\xd9\x1d" + struct.pack("<I", a + 52) + b"\xff\x35" + struct.pack("<I", a + 48) + b"\xc3"
    if getattr(m, "target", 0) != address: m.write(a, code); m.u.ctl_flush_tb(); m.target = address
    m.call(a, *(struct.unpack("<I", struct.pack("<f", v))[0] if isinstance(v, float) else v for v in stack), **regs); return m.f32(a + 52)
bits = lambda v: struct.unpack("<I", struct.pack("<f", v))[0]
def agree(pairs, close=0.0):
    """Counts pairs (input, original, own rule) and shows the first difference."""
    pairs = list(pairs); bad = [p for p in pairs if (abs(p[1] - p[2]) > close * max(1, abs(p[2])) if close else p[1] != p[2])]
    return f"{len(pairs) - len(bad)} of {len(pairs)} as stated" + (f", first other {bad[0]}" if bad else "")
def string(m, s, room=None):
    a = m.alloc(0x1C); b = s.encode("latin1")
    if len(b) < 16 and not room: m.write(a + 4, b + b"\0"); m.put(a + 0x14, len(b), 15)
    else: p = m.alloc(max(room or 0, len(b)) + 1); m.write(p, b + b"\0"); m.put(a + 4, p); m.put(a + 0x14, len(b), max(room or 0, len(b), 16))
    return a
def text(m, a): n, room = m.u32(a + 0x14), m.u32(a + 0x18); return m.read(m.u32(a + 4) if room >= 16 else a + 4, n).decode("latin1")
def strict(m): m.stops = 0; m.replace(0x6A05B2, lambda x: (setattr(x, "stops", x.stops + 1), x.ret()))

def sums():
    m = Machine(); p, q = m.alloc(16), m.alloc(16); out = {}
    out["round 0x40aff0"] = agree((v, m.call(0x40AFF0, bits(v)), int(v + 0.5) if v > 0 else int(v - 0.5)) for v in GRID)
    four = [(a, b, c, d) for a in GRID[::3] for b in GRID[1::3] for c in GRID[::4] for d in GRID[2::4]]
    out["distance 0x40b020"] = agree(((t, real(m, 0x40B020, *t), math.hypot(t[2] - t[0], t[3] - t[1])) for t in four), 1e-5)
    two = [(a, b) for a in GRID for b in GRID]
    def length(a, b): m.put(p, a, b); return real(m, 0x46E860, eax=p)
    def unit(a, b): m.put(p, a, b); m.call(0x476ED0, eax=p, edi=q); return m.f32(q), m.f32(q + 4)
    out["length 0x46e860"] = agree((((a, b), length(a, b), math.hypot(a, b)) for a, b in two), 1e-5)
    units = [(t, unit(*t)) for t in two]; out["length one 0x476ed0"] = agree(((t, math.hypot(*u), 1.0 if any(t) else 0.0) for t, u in units), 1e-5) + f"; (0, 0) gives {unit(0.0, 0.0)}"
    out["sine 0x422d30"] = agree(((v, real(m, 0x422D30, v), math.sin(v)) for v in GRID), 1e-5); out["cosine 0x436e20"] = agree(((v, real(m, 0x436E20, v), math.cos(v)) for v in GRID), 1e-5)
    out["angle 0x46e890, first number up, second across"] = agree(((t, real(m, 0x46E890, *t), math.atan2(*t)) for t in two), 1e-5)
    out["next whole number below 0x471b80"] = agree((v, real(m, 0x471B80, v), float(math.floor(v))) for v in GRID)
    near = [(1.0, 1.0 + d) for d in (0.0, 1e-7, 5e-7, 8e-7, 9.5e-7, 1.1e-6, 2e-6, -8e-7, -2e-6)] + [(800.0, 800.00006), (0.0, 9.9e-7), (0.0, 1.01e-6)]
    out["same 0x474710, closer than 0.000001"] = agree((t, m.call(0x474710, bits(t[0]), bits(t[1])), int(abs(f32(t[0]) - f32(t[1])) < f32(1e-6))) for t in near)
    return out
def shapes():
    m = Machine(); r, s, pt = m.alloc(0x40), m.alloc(0x40), m.alloc(8); out = {}; spots = [(x, y) for x in range(8, 33, 2) for y in range(18, 31)]
    m.put(r, 10, 20, 20, 8); m.put(s + 8, 10, 20, 20, 8); inside = lambda x, y: int(10 <= x < 30 and 20 <= y < 28)
    out["in a rectangle 0x4019f0"] = agree((t, m.call(0x4019F0, eax=r, edx=t[0], esi=t[1]) & 0xFF, inside(*t)) for t in spots); out["over the seed bank 0x4980b0"] = agree((t, m.call(0x4980B0, eax=s, edx=t[0], esi=t[1]) & 0xFF, inside(*t)) for t in spots)
    def over(a, w, b, v): m.put(r, a, 0, w, 1); m.put(s, b, 0, v, 1); return m.call(0x4203D0, edi=r, ecx=s)
    cases = [(a, w, b, v) for a in (0, 5, 40) for w in (0, 10, 60) for b in (-20, 0, 7, 50) for v in (0, 5, 80)]
    out["overlap across 0x4203d0"] = agree((t, over(*t), min(t[0] + t[1], t[2] + t[3]) - max(t[0], t[2])) for t in cases)
    def four(points, x, y): [m.put(r + 8 * i, float(a), float(b)) for i, (a, b) in enumerate(points)]; m.put(pt, float(x), float(y)); return m.call(0x521BD0, edx=r, esi=pt) & 0xFF
    box = [(10, 20), (30, 20), (30, 28), (10, 28)]
    show = lambda pts: "".join(str(four(pts, x, 24)) for x in (5, 10, 11, 20, 29, 30, 35)) + " and down " + "".join(str(four(pts, 20, y)) for y in (15, 20, 21, 27, 28, 32))
    out["four corners 0x521bd0"] = f"clockwise on screen, x 5 10 11 20 29 30 35: {show(box)}; other way round: {show(box[::-1])}"
    return out
def days():
    m = Machine(); day = [None]; m.replace(0x6A209A, lambda x: (x.set(edx=0), x.ret(0)))
    def split(x): d = day[0]; x.put(x.arg(0), 0, 0, 0, d.day, d.month - 1, d.year - 1900, d.isoweekday() % 7, d.timetuple().tm_yday - 1, 0); x.ret(0)
    m.replace(0x6A211F, split); start = datetime.date(2000, 1, 1); pairs = []; own = []
    for n in list(range(0, 20000, 13)) + list(range(360, 372)) + list(range(36515, 36900, 5)):
        day[0] = start + datetime.timedelta(n); v = m.call(0x45CA20); (own if day[0].year == 2000 else pairs).append((str(day[0]), v, n + (day[0].year == 2000)))
    return {"days since 1 January 2000 (0x45ca20)": agree(pairs) + f"; in the year 2000 one more: {agree(own)}"}
def texts():
    m = Machine(); strict(m); out = {}; words = ["", "a", "ab", "abc", "abd", "b", "a longer text than fits", "a longer text than fitt"]; order = lambda a, b: (a > b) - (a < b); two = [(a, b) for a in words for b in words]
    sign = lambda v: (v > 0) - (v < 0); S = {w: string(m, w) for w in words}; C = {w: m.text(w) for w in words}
    out["equal: text and text 0x45c4c0, text and letters 0x43c7e0"] = agree((t, m.call(0x45C4C0, eax=S[t[0]], ecx=S[t[1]]) & 0xFF, int(t[0] == t[1])) for t in two) + "; " + agree((t, m.call(0x43C7E0, ecx=S[t[0]], esi=C[t[1]]) & 0xFF, int(t[0] == t[1])) for t in two)
    out["NOT equal: text and text 0x52b8b0, text and letters 0x470f10"] = agree((t, m.call(0x52B8B0, eax=S[t[0]], ecx=S[t[1]]) & 0xFF, int(t[0] != t[1])) for t in two) + "; " + agree((t, m.call(0x470F10, ecx=S[t[0]], esi=C[t[1]]) & 0xFF, int(t[0] != t[1])) for t in two)
    out["order: text and letters 0x43c900"] = agree((t, sign(m.call(0x43C900, C[t[1]], ecx=S[t[0]])), order(*t)) for t in two)
    out["order: ecx text against eax text 0x45c5f0; ecx before eax 0x48e4a0"] = agree((t, sign(m.call(0x45C5F0, ecx=S[t[0]], eax=S[t[1]])), order(*t)) for t in two) + "; " + agree((t, m.call(0x48E4A0, ecx=S[t[0]], eax=S[t[1]]) & 0xFF, int(t[0] < t[1])) for t in two)
    def make(at, *a): p = m.alloc(0x1C); m.call(at, *a, ecx=p); return text(m, p)
    out["new text"] = f"0x52af00 (5, '*') {make(0x52AF00, 5, 42)!r}, 0x460360 (letters, 3) {make(0x460360, C['a longer text than fits'], 3)!r}"
    def change(w, f): p = string(m, w, 64); f(p); return text(m, p)
    out["changed text"] = repr([change("abcdef", lambda p: m.call(0x446220, 3, 120, ecx=p)), change("abc", lambda p: m.call(0x446220, 6, 120, ecx=p)), change("abc", lambda p: m.call(0x446250, 5, ecx=p)), change("abc", lambda p: m.call(0x460390, 120, ecx=p)), change("abc", lambda p: m.call(0x421FE0, p, edx=C["ab"]))]) + " (0x446220 to 3, to 6 with x; 0x446250 to 5; 0x460390 x; 0x421fe0 ab)"
    dots = ["music.old.ogg", "none", ".a", "a."]; out["last place of a letter 0x461c40"] = agree((w, m.call(0x461C40, 46, ecx=-1, edi=string(m, w)), w.rfind(".")) for w in dots)
    find = lambda w, n, c: (lambda p, k: (lambda r: r - p if r else -1)(m.call(0x445EF0, p, eax=n, ecx=k)))(m.text(w), m.text(c))
    out["first place of a letter within n 0x445ef0"] = agree(((w, n, c), find(w, n, c), w[:n].find(c)) for w in dots for n in (0, 1, 6, 9) for c in ".o")
    m.stops = 0; at = [chr(byte(m, m.call(0x45C730, eax=S["abc"], edi=i) & 0xFFFFFFFF) or 45) for i in range(4)]; before = m.stops; m.call(0x45C730, eax=S["abc"], edi=4); out["letter at 0x45c730"] = f"{at}, stops for 0 to 3: {before}, for 4: {m.stops - before}"
    return out
def lists():
    m = Machine(); strict(m); out = {}; v = m.alloc(0x20)
    def vector(n, size, room=0): m.put(v + 0xC, 0x20000000, 0x20000000 + n * size, 0x20000000 + (n + room) * size)
    def after(f): m.stops = 0; r = f(); return r, m.stops
    res = []
    for n in range(0, 200, 7): vector(n, 28, 3); res += [(n, m.call(0x5295D0, eax=v), n), (n, m.call(0x5296E0, ecx=v), n + 3)] + [((n, i), after(lambda: m.call(0x5295F0, esi=v, edi=i)), (0x20000000 + 28 * i, int(i >= n))) for i in (0, n, n + 1, max(n - 1, 0))]
    out["arrays of texts, 28 bytes each: count, room, element"] = agree(res); res = []
    for n in range(0, 40, 3): vector(n, 16); res += [(n, m.call(0x433950, ecx=v), n)] + [((n, i), after(lambda: m.call(0x433930, esi=v, edi=i)), (0x20000000 + 16 * i, int(i >= n))) for i in (0, n, max(n - 1, 0))]
    out["arrays of colours, 16 bytes each: count, element"] = agree(res); kinds = {0x15: (0x4479E0, None), 0x21: (0x5234A0, 0x5234C0), 0x29: (0x5234F0, None), 0x2D: (0x48F990, 0x523280), 0x41: (0x462210, None), 0x45: (0x449790, 0x4497B0)}; res = []
    for mark, (last, first) in kinds.items():
        nodes = [m.alloc(0x50) for _ in range(8)]; head = nodes[7]; m.write(head + mark, b"\1")
        for i in range(7): m.put(nodes[i], *((nodes[2 * i + 1], head, nodes[2 * i + 2]) if i < 3 else (head, head, head)))
        res += [(hex(mark), m.call(last, eax=nodes[0]), nodes[6])] + ([(hex(mark), m.call(first, eax=nodes[0]), nodes[3])] if first else [])
    out["last and first node of the six kinds of map"] = agree(res); one, two = m.alloc(8), m.alloc(8); m.put(one, 16, 32); res = []
    for owner, node in ((16, 32), (16, 48), (24, 32)): m.put(two, owner, node); res += [((owner, node), after(lambda: m.call(0x449690, edi=one, esi=two) & 0xFF), (int(node == 32), int(owner != 16))), ((owner, node), after(lambda: m.call(0x522140, edi=one, esi=two) & 0xFF), (int(node != 32), int(owner != 16)))]
    out["places of lists: same, not same; stop when of two lists"] = agree(res); w = m.alloc(0x20); res = []
    for need in (1, 16, 17, 33, 100): old = m.alloc(16); m.write(old, b"0123456789abcdef"); m.put(w + 8, old, 16, 16); m.call(0x447D00, esi=w, ecx=need); res.append((need, (m.u32(w + 0x10), m.read(m.u32(w + 8), 16)), (next(s for s in (16, 32, 64, 128) if s >= need), b"0123456789abcdef")))
    out["buffer of a file being written 0x447d00: doubled until it fits"] = agree(res)
    return out
def game():
    from world import World
    m = World(level=6); out = {}; board, app, user = m.board, m.app, m.user; bank = m.u32(board + 0x15C)
    def width(n): m.put(bank + 0x24, n); return m.call(0x41FE40, eax=board)
    out["seed bank wider by, 0 to 12 packets"] = str([width(n) for n in range(13)]); res = []
    for free in range(11):
        m.put(bank + 0x24, 10)
        for i in range(10): m.put(bank + 0x28 + 0x50 * i + 0x34, 0 if i != free else -1)
        res.append((free, m.call(0x4981B0, ecx=bank), free))
    out["packets before the first empty place 0x4981b0"] = agree(res); hit, plant = m.alloc(8), m.alloc(0x200); res = []
    for mode in (0, 42, 43, 44):
        m.put(app + 0x918, mode)
        for kind in range(49): m.put(plant + 0x24, kind); m.put(hit, plant, 1); res.append(((mode, kind), m.call(0x414480, eax=hit, ecx=board) & 0xFFFFFFFF, 0 if mode != 43 and kind == 11 else plant))
    out["plant that was hit 0x414480, not type 11 except in mode 43"] = agree(res); field = m.alloc(0x100); res = [("none", m.call(0x42B7C0, ecx=field) & 0xFF, 0)]
    for i in range(0x40): m.write(field + 0x14 + i, b"\1"); res.append((i, m.call(0x42B7C0, ecx=field) & 0xFF, int(i < 54 and i % 6 < 5))); m.write(field + 0x14 + i, b"\0")
    out["any hole 0x42b7c0: 9 columns of 6 bytes, 5 rows looked at"] = agree(res); intro = m.alloc(16); m.put(intro, app, board); challenge = m.u32(board + 0x178); res = []
    for mode in range(73):
        for state in (1, 2, 3, 5):
            for rounds in (-1, 0, 1, 4): m.put(app + 0x918, mode); m.put(app + 0x91C, state); m.put(challenge + 0x6C, rounds); res.append(((mode, state, rounds), m.call(0x43ECC0, edx=intro) & 0xFF, int(1 <= mode <= 15 and rounds > 0 and state == 2)))
    m.put(app + 0x918, 0); m.put(app + 0x91C, 3); m.put(challenge + 0x6C, 0); out["between two rounds 0x43ecc0: modes 1 to 15, rounds done, state 2"] = agree(res); res = []
    for place in range(6):
        for i in range(8): m.put(user + 0x388 + 0x58 * i + 4, 2 if i == place else 0)
        m.put(user + 0x37C, 5); at = m.call(0x52FD60, eax=m.garden) & 0xFFFFFFFF; res.append((place, at, user + 0x388 + 0x58 * place if place < 5 else 0))
    out["plant in the wheelbarrow 0x52fd60"] = agree(res); want = [0]; m.replace(0x52D4A0, lambda x: x.ret(want[0])); res = []
    for i in (-1, 0, 3):
        for want[0] in range(7): m.put(plant + 0x13C, i); res.append(((i, want[0]), m.call(0x52CD50, eax=plant, ecx=m.garden) & 0xFF, int(i >= 0 and want[0] == 1)))
    out["potted plant that wants water 0x52cd50"] = agree(res); score = user + 0x58; done = []
    for value in (0, 4, 5, 9, 10): [m.put(score + 4 * k, value) for k in range(1, 73)]; done.append((value, m.call(0x45B4E0, eax=app)))
    out["trophies missing 0x45b4e0, every record at"] = str(done); w = m.alloc(0x120); res = []
    for a in range(8): m.write(w + 0x20, bytes([a & 1])); m.write(w + 0x22, bytes([a >> 1 & 1])); m.write(w + 0x105, bytes([a >> 2])); res.append((a, m.call(0x44C810, eax=w) & 0xFF, int(a == 1)))
    out["button may be used 0x44c810: shown, not off, not hidden"] = agree(res)
    vals = [real(m, 0x520010, 2.0, 5.0) for _ in range(3000)]; out["random between 2 and 5 (0x520010)"] = f"{min(vals):.2f} to {max(vals):.2f}, mean {sum(vals) / 3000:.2f}"
    held = m.alloc(0x30); m.put(app + 0x868, board); m.call(0x43D010, eax=held); out["what the pointer holds at the start 0x43d010"] = f"size {m.i32(held + 16)} x {m.i32(held + 20)}, shown {byte(m, held + 24)}, row {m.i32(held + 28)}, order {m.i32(held + 32)}, seed {m.i32(held + 0x24)}, kind {m.i32(held + 0x28)}"
    return out
def pictures():
    from world import World
    m = World(level=6); out = {}; m.replace(0x6A05B2, lambda x: x.ret()); m.put(m.app + 0x868, m.board); z = m.add_zombie(12, 2); p = m.add_plant(3, 2, 0); reanim = lambda a, at: m.call(0x4594E0, eax=m.app, edx=m.u32(a + at)) & 0xFFFFFFFF
    r = reanim(z, 0x118); number = m.u32(z + 0x118); out["animation of a number 0x4594e0"] = f"own {bool(r)}, older use of the place {m.call(0x4594E0, eax=m.app, edx=(number + 0x10000) & 0xFFFFFFFF)}, none {m.call(0x4594E0, eax=m.app, edx=0)}, place never used {m.call(0x4594E0, eax=m.app, edx=0x1FFFF)}"
    table = m.u32(m.reanims + 16 * m.u32(r)); names = [m.u32(table + 12 * i) for i in range(m.u32(m.reanims + 16 * m.u32(r) + 4))]
    track = next(i for i, n in enumerate(names) if m.read(n, 14) == b"anim_wheelie2\0"); frames, count = m.u32(table + 12 * track + 4), m.u32(table + 12 * track + 8); m.put(r + 0x18, 0, count); res = []
    for i in range(count - 1): m.put(r + 4, (i + 0.25) / (count - 1)); res.append((i, m.call(0x47B9D0, eax=r) & 0xFF, int(m.f32(frames + 0x2C * (i + 1) + 0x18) >= 0)))
    out["second wheel of type 12 shown 0x47b9d0"] = agree(res) + ", shown in " + str(sum(a for _, a, _ in res)) + f" of {count - 1} frames"
    head = reanim(p, 0x94); names = ["anim_idle", "anim_shooting", "anim_full_idle", "anim_head_idle"]; out["range playing now 0x47c680, type 0"] = str({n: m.call(0x47C680, esi=head, edx=m.text(n)) & 0xFF for n in names})
    starts = {}
    for name, at, size in (("frame 0x4794c0", 0x4794C0, 11), ("track 0x479500", 0x479500, 3), ("animation 0x479520", 0x479520, 4), ("five numbers 0x523d30", 0x523D30, 5), ("particles 0x523db0", 0x523DB0, 2), ("trail 0x52a020", 0x52A020, 14)):
        a = m.alloc(0x40); m.put(a, *[0x7F7F7F7F] * 14); m.call(at, a); starts[name] = [m.f32(a + 4 * i) if 1e-3 < abs(m.f32(a + 4 * i)) < 1e5 else m.u32(a + 4 * i) for i in range(size)]
    out["start values of records read from files"] = str(starts)
    return out

JOBS = [sums, shapes, days, texts, lists, game, pictures]
def run(i):
    try: return JOBS[i]()
    except Exception as e: return {JOBS[i].__name__: f"not run: {type(e).__name__} {str(e)[:200]}"}
if __name__ == "__main__":
    with ProcessPoolExecutor(2) as pool:
        for found in pool.map(run, range(len(JOBS))):
            for name, result in found.items(): print(f"{name}: {result}")
