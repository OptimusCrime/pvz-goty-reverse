#!/usr/bin/env python3
"""Rules of play that were only read before: shots, targets, waves of the special modes, lessons, end of a level, achievements. Run in the emulator.

  python tools/more_rules.py
"""
import struct
from collections import Counter
from concurrent.futures import ProcessPoolExecutor
from unicorn.x86_const import UC_X86_REG_FP7, UC_X86_REG_FPSW, UC_X86_REG_FPTAG
from zombie_rules import byte, place, x
SPLASH, INSPLASH, TARGET, PICK, FLAGS_DONE = 0x4753A0, 0x4752C0, 0x46DA60, 0x410DE0, 0x416760

def runs(v):
    out = []
    for n in sorted(v): out[-1:] = [(out[-1][0], n)] if out and n == out[-1][1] + 1 else [*out[-1:], (n, n)]
    return " ".join(f"{a}-{b}" if b > a else str(a) for a, b in out) or "none"
def make(level=6, mode=0, rounds=0, seed=1, begin=False, still=True):
    from world import World
    m = World(level=level, mode=mode, rounds=rounds, random=seed); begin and m.begin(); m.challenge = m.u32(m.board + 0x178); m.bank = m.u32(m.board + 0x15C)
    if still: m.put(m.board + 0x55B4, 1 << 30)
    return m
def floats(m, a, *v): m.write(a, struct.pack(f"<{len(v)}f", *v))
def items(m, kind): return [a for a in m.records(0x134, 0xEC, 0x20) if m.i32(a + 8) == kind]
def costs(m): return [m.i32(0x723B18 + 0x1C * k + 8) for k in range(34)]

# shots and targets
def splash(job):
    """Damage to the zombie hit and to each of the others at the same spot."""
    kind, others = job; m = make(); zs = [m.add_zombie(23, 2) for _ in range(others + 1)]; [place(m, z, 400) for z in zs]
    s = m.call(0x410BA0, 440, m.i32(zs[0] + 0xC) + 60, 400000, 2, kind, eax=m.board) & 0xFFFFFFFF; m.put(s + 0x74, 0xD); m.call(SPLASH, zs[0], eax=s); lost = [3000 - m.i32(z + 0xC8) for z in zs]
    return f"the one hit {lost[0]}, the others {sorted(set(lost[1:]))} each, {sum(lost[1:])} in all"
def raised(_):
    """Shots at a zombie marked as standing on raised ground (0xbe)."""
    out = {}
    for name, own, way in (("from below", 0, 0), ("started on such a square", 1, 0), ("moving by 6", 0, 6), ("moving by 9", 0, 9)):
        hit = []
        for kind in (0, 1, 2, 3, 4, 5, 6, 7, 8, 10, 12):
            m = make(); z = m.add_zombie(23, 2); place(m, z, 400); m.write(z + 0xBE, b"\1"); s = m.call(0x410BA0, 440, m.i32(z + 0xC) + 40, 400000, 2, kind, eax=m.board) & 0xFFFFFFFF
            m.put(s + 0x58, way); m.put(s + 0x88, m.u32(z + 0x164)); m.put(s + 0x74, 0x7F); m.write(s + 0x70, bytes([own])); floats(m, s + 0x4C, m.f32(s + 0x34) + 60); m.call(0x474E90, s)
            if m.i32(z + 0xC8) < 3000: hit.append(kind)
        out[name] = runs(hit)
    return "kinds that hit it: " + "; ".join(f"{k}: {v}" for k, v in out.items())

class Aim:
    """Asks Plant_FindTarget which zombie a plant at column 3, row 2 picks."""
    def __init__(self, kind): self.m = m = make(level=22 if kind == 19 else 9); self.p = m.add_plant(3, 2, kind); m.write(self.p + 0x143, b"\0")
    def pick(self, *zs):
        m = self.m; there = []
        for type_, at, row, state, *more in zs:
            z = m.add_zombie(type_, row); place(m, z, at); there.append(z); state is not None and m.put(z + 0x28, state)
            for field, value in more: m.write(z + field, bytes([value]))
        r = m.call(TARGET, self.p, 2, 0) & 0xFFFFFFFF; [m.write(z + 0xEC, b"\1") for z in there]; m.call(0x41F690, esi=m.board); return there.index(r) if r in there else None
    def takes(self, *one): return self.pick(one) == 0
def targets(_):
    a = {k: Aim(k) for k in (0, 4, 6, 19, 42, 43)}; reach = lambda kind, eats: max([d for d in range(0, 260, 2) if a[kind].takes(0, 280 + d, 2, None, (0x51, eats))], default=None); yes = lambda v: "yes" if v else "no"
    return "; ".join((f"0 picks of x 600, 400, 500 number {a[0].pick((0, 600, 2, None), (0, 400, 2, None), (0, 500, 2, None))}", f"43 of (700, own row), (420, next), (100, two down) number {a[43].pick((0, 700, 2, None), (0, 420, 3, None), (0, 100, 4, None))}", f"43 of a walking one near and a flying one far away number {a[43].pick((0, 330, 2, None), (16, 750, 0, 73))}",
        f"42 takes in rows {[r for r in range(5) if a[42].takes(0, 300, r, None)]}", *[f"{k} takes one without a head: {yes(a[k].takes(0, at, 2, None, (0xBA, 0), (0xBD, int(k == 19))))}" for k, at in ((0, 300), (4, 270), (6, 330), (19, 270))],
        *[f"{k} reaches to x {reach(k, 0)} right of it, {reach(k, 1)} when that one eats" for k in (4, 6)], f"4 takes type 18 with its device: {yes(a[4].takes(18, 280, 2, 20, (0xBC, 1)))}, without: {yes(a[4].takes(18, 280, 2, 0, (0xBC, 0)))}",
        f"4 takes type 3 in states {[q for q in (11, 12, 13) if a[4].takes(3, 280, 2, q)]} of 11, 12, 13", f"6 takes type 18 bouncing: {yes(a[6].takes(18, 330, 2, 20))}, on foot: {yes(a[6].takes(18, 330, 2, 0))}"))
def cold(kind):
    """States in which a type can be slowed and frozen."""
    m = make(level=50 if kind == 25 else 10); z = m.add_zombie(kind, 2); place(m, z, 500); out = []
    for test, reg in ((0x546460, "ecx"), (0x5464E0, "eax")):
        yes = []
        for s in range(96): m.put(z + 0x28, s); yes += [s] if m.call(test, eax=z, ecx=z, esi=z) & 255 else []
        out.append(runs(yes))
    return f"slowed in states {out[0]}; frozen in states {out[1]}"
def frozen(_):
    out = {}
    for name, field, value in (("fresh", 0xB4, 0), ("slowed before", 0xAC, 500), ("frozen before", 0xB4, 5), ("in water", 0xBD, 1)):
        m = make(level=6); z = m.add_zombie(0, 2); got = []
        for _ in range(400): m.put(z + 0xAC, 0); m.put(z + 0xB4, 0); m.put(z + 0xC8, 270); m.put(z + field, value); m.call(0x546E90, eax=z); got.append(m.i32(z + 0xB4))
        out[name] = f"{min(got)} to {max(got)}, slowed {m.i32(z + 0xAC)}, health {m.i32(z + 0xC8)}"
    m.put(z + 0xBD, 0); m.put(z + 0xAC, 1500); m.call(0x545430, 0, eax=z); out["1,500 left, slowed again by 1,000"] = m.i32(z + 0xAC); return "; ".join(f"{k}: {v}" for k, v in out.items())
def radius(job):
    """Zombies that the special effect of a plant at column 4, row 2 (level 6) removes: x to both sides per row."""
    kind = job; m = make(); out = []
    for row in range(5):
        gone = []
        for d in range(-400, 401, 10):
            m2 = m; z = m2.add_zombie(0, row); place(m2, z, 360 + d); gone.append((d, z))
        out.append(gone)
    p = m.add_plant(4, 2, kind); m.call(0x46CAF0, p); return "; ".join(f"row {r}: {min(v)} to {max(v)}" if v else f"row {r}: none" for r, v in ((r, [d for d, z in g if byte(m, z + 0xEC) or m.i32(z + 0x28) in (1, 2, 3)]) for r, g in enumerate(out)))

# things on the ground
def ladder(cause):
    m = make(level=9); p = m.add_plant(3, 2, 3); m.call(0x40C420, 3, eax=m.board, edi=2); far = items(m, 3)[0]; note = ""
    if cause == "plant removed": m.call(0x46DE50, p)
    if cause == "plant flattened": m.call(0x468F60, p)
    if cause == "crater": m.call(0x46CAF0, m.add_plant(3, 2, 15))
    if cause.startswith("type"): _, kind, col, row = cause.split(); q = m.add_plant(int(col), int(row), int(kind)); m.write(q + 0x143, b"\0"); m.call(0x46CAF0, q) if kind != "31" else m.step(200)
    return f"ladder {'gone' if not items(m, 3) else 'stays'}, plant {'gone' if byte(m, p + 0x141) else 'there'}"
def rake(job):
    """Column of the rake, that of the first vase, in twelve tries."""
    level, mode = job; seen = Counter()
    for i in range(12):
        m = make(level, mode, seed=i, begin=mode in (51, 55, 59) or level == 35); [m.write(g + 0x20, b"\1") for g in items(m, 11)]; m.put(m.user + 0x24C, 1); m.call(0x40EE20, eax=m.board); v = [m.i32(g + 0x10) for g in items(m, 7)]
        seen[(m.i32(items(m, 11)[0] + 0x10) if items(m, 11) else None, min(v) if v else None)] += 1
    return f"(column of the rake, of the first vase): times {dict(seen)}"
def ice(mode):
    m = make(1, mode, begin=True); [m.write(z + 0xEC, b"\1") for z in m.zombies()]; edge = lambda: (m.i32(m.board + 0x628), m.i32(m.board + 0x640)); out = [edge()]; z = m.add_zombie(12, 1); place(m, z, 500); m.step(50); at = m.i32(z + 8); out.append((at, edge())); m.write(z + 0xEC, b"\1")
    m.step(3100); return f"(edge, time left) of row 1 at the start {out[0]}, type 12 at x {at}: {out[1][1]}, 3,100 later {edge()}"
def fog(kind):
    """Squares with less fog after one update than without the plant, which stands in column 5, row 2 of level 33."""
    def run(plant): m = make(level=33); m.put(m.board + 0x5E8, 0, 0); plant and m.add_plant(5, 2, kind); [m.put(m.board + 0x4E0 + 4 * i, 100) for i in range(63)]; m.step(); return {(c, r): m.i32(m.board + 0x4E0 + 4 * (7 * c + r)) for c in range(9) for r in range(6)}
    a, b = run(1), run(0); less = {k: b[k] - a[k] for k in a if a[k] < b[k]}; return "; ".join(f"{r - 2:+d} row: columns {runs([c for c, q in less if q == r])}" for r in range(6) if any(q == r for _, q in less)) + f"; by {sorted(set(less.values()))} a time"
def sun(mode):
    """Wait before each falling sun less the fixed part min(425 + 10n, 950), 40 draws for each n."""
    m = make(6, mode); made = Counter(); m.replace(0x40FF90, lambda w: (made.update([(w.arg(2), w.arg(1))]), w.ret(0, 16))); rest = []
    for n in range(1, 61):
        for _ in range(40): m.put(m.board + 0x5550, 1, n - 1); m.call(0x416F60, esi=m.board); rest.append(m.i32(m.board + 0x5550) - min(425 + 10 * n, 950))
    return f"{min(rest)} to {max(rest)}, (type, y) {list(made)}"

# waves
def points(mode):
    """Points spent per wave against the rule in re/waves.md."""
    times = {17: 4, 25: 4, 33: 4, 21: 2, 26: 2, 46: 2, 48: 2, 27: 6}; bad = []; count = 0; over = 0
    for seed in (1, 2, 3):
        for done in ((0, 1, 3) if mode < 16 or mode == 31 else (0,)):
            m = make(1, mode, rounds=1, seed=seed, still=False); m.put(m.challenge + 0x6C, done); m.call(0x40C7D0, edi=m.board); cost = costs(m); per = 10 if mode < 6 or mode == 31 else 20
            for w in range(m.i32(m.board + 0x557C)):
                p = [m.i32(m.board + 0x6CC + 4 * (50 * w + i)) for i in range(50)]; p = p[:p.index(-1)] if -1 in p else p; big = w % 10 == 9
                want = 2 * (done * per + w) // 5 + 1 if mode < 16 and done else (2 * (done * per + w) + 20) // 5 + 1 if mode == 31 else w // 3 + 1; crowd = []
                if big: crowd = [0] * min(want, 8) + [1] if mode not in (16, 32) else []; want = int(want * 2.5) - sum(cost[k] for k in crowd)
                want *= times.get(mode, 1); count += 1
                if mode == 48 and big: crowd = [20] * 5 + (crowd if w == m.i32(m.board + 0x557C) - 1 else []); want = 0 if len(p) == 5 else want - 0
                got = sum(cost[k] for k in p[len(crowd):])
                if p[:len(crowd)] != crowd or got != want and len(p) < 50: bad.append((done, w, want, got, len(p)))
                over += len(p) == 50
    return f"{count} waves, {over} full with 50, {len(bad)} differ from the rule {bad[:3] if bad else ''}"
def next_wave(mode):
    """Time to the next wave right after wave index 3 (ordinary), 8 (the next is big) or the last has begun, twelve starts."""
    out = {}; m = make(1, mode, rounds=1, begin=mode == 26); count = m.i32(m.board + 0x557C); mode == 31 and m.put(m.challenge + 0x54, 10)
    for w, name in ((3, "ordinary"), (8, "before a big one"), (count - 1, "after the last")):
        got = []
        for _ in range(12): [m.write(z + 0xEC, b"\1") for z in m.zombies()]; m.step(); m.put(m.board + 0x5594, w); m.put(m.board + 0x55BC, 0); m.put(m.board + 0x55B4, 1, 1); m.step(); got.append(m.i32(m.board + 0x55B4))
        if w < count - 1 or mode < 16: out[name] = got
    return "; ".join(f"{k} {v[0] if len(set(v)) == 1 else '2,500 to 3,099' if 2500 <= min(v) and max(v) <= 3099 else v}" for k, v in out.items())
def weights(mode):
    """What the planner may draw (0x410de0) by flags done: weights, first waves and largest numbers."""
    m = make(1, mode); base = [m.i32(0x723B18 + 0x1C * k + 0x14) for k in range(34)]; first = [m.i32(0x723B18 + 0x1C * k + 0x10) for k in range(34)]; m.write(m.board + 0x54EC, b"\1" * 34); seen = {}; pick = m.alloc(0x200)
    def drawn(w): w.seen = {w.u32(w.ecx + 8 * i): w.u32(w.ecx + 8 * i + 4) for i in range(w.edi)}; w.ret(w.ecx)
    m.replace(0x51F840, drawn); m.put(m.board + 0x5594, 0)
    def ask(wave, **have):
        m.write(pick, bytes(0x200)); [m.put(pick + o, v) for o, v in have.get("put", ())]; m.seen = {}; m.call(PICK, m.board, 1000, wave, pick); return m.seen
    out = []; per = 10 if mode < 6 else 20
    for flags in (0, 10, 20, 30, 50, 100, 110) if mode > 5 else (0, 4):
        m.put(m.challenge + 0x6C, flags * 10 // per); s = ask(19); most = lambda k, wave, at: next(c for c in range(0, 60) if k not in ask(wave, put=((at, c),)))
        out.append(f"{flags} flags: 0 {s[0]}/{base[0]}, 2 {s[2]}/{base[2]}, largest number of 12 {most(12, 18, 8 + 48)}, 23 {most(23, 18, 8 + 92)}, 32 in a big wave {most(32, 19, 0x88)}, in the other waves of a round together {most(32, 18, 0x110)}, first wave of 7 {next(w + 1 for w in range(40) if 7 in ask(w))}/{first[7]}, 20 in ordinary waves {20 in ask(18)}, in big ones {20 in ask(19)}")
    return " | ".join(out)
def allowed(job):
    """Types the random choice (0x429210) gives a round, 40 seeds."""
    mode, rounds = job; m = make(1, mode); seen = Counter(); sizes = Counter()
    for seed in range(40):
        m.write(m.board + 0x54EC, bytes(34)); m.put(m.board + 0x5634, seed); m.put(m.challenge + 0x6C, rounds); m.call(0x429210, m.challenge); got = [k for k in range(34) if byte(m, m.board + 0x54EC + k)]; seen.update(got); sizes[len(got)] += 1
    return f"{sorted(sizes)} types a round, out of {runs(seen)}"
def health(_):
    m = make(); z = m.add_zombie(0, 2, 5); out = {}; ask = lambda: m.call(0x416350, 5, ebx=m.board)
    m.put(z + 0xC8, 100); out["own 100"] = ask(); m.put(z + 0xD0, 50); out["+ head item 50"] = ask(); m.put(z + 0xDC, 100); out["+ shield 100"] = ask(); m.put(z + 0xE4, 20); out["+ balloon 20"] = ask(); before = m.read(z, 0x168)
    for name, at, v in (("state 1", 0x28, 1), ("other side", 0xB8, 1), ("type 20", 0x24, 20), ("has a leader", 0xF0, 7), ("other wave", 0x6C, 4)): m.put(z + at, v); out[name] = ask(); m.write(z, before)
    return "; ".join(f"{k}: {v}" for k, v in out.items())
def threshold(_):
    m = make(9); share = []
    for w in (3,) * 60 + (8,): [m.write(z + 0xEC, b"\1") for z in m.zombies()]; m.step(); m.put(m.board + 0x5594, w); m.put(m.board + 0x55B4, 1, 1); m.step(); share.append(m.i32(m.board + 0x55AC) / m.i32(m.board + 0x55B0))
    return f"threshold / health of the wave {min(share[:-1]):.2f} to {max(share[:-1]):.2f}; before a big wave {share[-1]:.0f}"
def sled(edge):
    m = make(27, still=False); m.put(m.board + 0x6CC, 13, -1); [m.put(m.board + 0x624 + 4 * r, edge) for r in range(6)]; [m.put(m.board + 0x63C + 4 * r, 3000 if edge < 800 else 0) for r in range(6)]; m.put(m.board + 0x5594, 0); m.call(0x416400, edi=m.board); return dict(Counter(m.i32(z + 0x24) for z in m.zombies()))

def limits(_):
    """Places at which a zombie with a head ends the level, by type."""
    m = make(); by = {}
    for kind in range(34):
        if kind in (10, 13, 20, 25): continue
        z = m.add_zombie(kind, 2); m.lost = 0; at = 0
        while not m.lost and at > -250: at -= 1; m.put(z + 8, at); m.call(0x53FC60, esi=z)
        m.put(z + 0xC4, 0)
        n = at + 71; m.write(z + 0xBA, b"\0"); m.put(z + 0xC8, 5000)
        while m.i32(z + 0xC8) == 5000 and n > -250: n -= 1; m.put(z + 8, n); m.call(0x53FC60, esi=z)
        by.setdefault((at, n), []).append(kind); m.write(z + 0xEC, b"\1")
    return "; ".join(f"{a}, without a head {b}: {runs(v)}" for (a, b), v in sorted(by.items()))

# lessons
def lesson(level):
    """States of the lesson (board 0x559c) after each action."""
    from clicks import Game
    g = Game(level=level, sun=1000); m = g.m; b = m.board; out = []; m.begin(); state = lambda: m.i32(b + 0x559C); note = lambda what, more="": out.append(f"{what}: {state()}{more}")
    kinds = [0] if level == 1 else [0, 1]; m.put(g.bank + 0x24, len(kinds))
    for i, k in enumerate(kinds): g.set(i, k)
    ready = lambda i: (m.put(g.packet(i) + 0x24, m.i32(g.packet(i) + 0x28)), m.write(g.packet(i) + 0x48, b"\0\1"), m.step(3))
    m.step(); note("start", f" (timer {m.i32(b + 0x55A4)})" if level < 3 else "")
    if level < 3:
        i = level - 1; g.take(i); note("packet taken"); m.call(0x410200, eax=b); note("put back"); row = 2; g.take(i); g.plant(0, row); note("planted", f" (next sun in {m.i32(b + 0x5550)})" if level == 1 else ""); m.put(b + 0x5578, 0); ready(i); note("packet ready, no sun"); m.put(b + 0x5578, 1000); g.m.write(g.packet(i) + 0x48, b"\0\1"); ready(i); note("packet ready and payable", f" (timer {m.i32(b + 0x55A4)})")
        w = m.i32(b + 0x55B4); m.step(50); out.append(f"wave countdown in 50 updates -{w - m.i32(b + 0x55B4)}"); g.take(i); g.plant(1, row); note("second planted", f" (next wave in {m.i32(b + 0x55B4)})"); ready(i)
        if level == 2: g.take(i); g.plant(2, row); note("third planted", f" (next wave in {m.i32(b + 0x55B4)})")
    elif level < 8:
        m.put(b + 0x55B4, 1 << 30)
        for waves in (4, 5): m.put(b + 0x5594, waves); m.step(); note(f"{waves} waves begun")
        g.take(1); note("packet taken"); [(g.plant(c, 2), ready(1), note(f"planted {c + 1}, packet ready"), g.take(1)) for c in range(3)]; note("packet taken")
    return "; ".join(out)
def shovel_lesson(_):
    from clicks import Game
    g = Game(level=5); m = g.m; b = m.board; m.begin(); out = [f"start: {m.i32(b + 0x559C)}, plants {[(m.i32(p + 0x28), m.i32(p + 0x1C)) for p in m.plants()]}"]
    m.call(0x418160, b, 15); m.call(0x415120, ebx=b, edx=5); out.append(f"shovel taken: {m.i32(b + 0x559C)}"); m.call(0x415840, eax=b, edi=b, esi=b, ecx=b, edx=b); out.append(f"put back: {m.i32(b + 0x559C)}")
    for c, r in [(m.i32(p + 0x28), m.i32(p + 0x1C)) for p in m.plants()]: g.shovel(c, r); out.append(f"dug up: {m.i32(b + 0x559C)}")
    return "; ".join(out)

# ends
def original(m, at, size=8):
    from survey import IMG, offset
    m.write(at, IMG[offset(at):offset(at) + size]); m.u.ctl_flush_tb()
def quiet(m, *names): [m.replace(a, lambda w, n=n: w.ret(0, n)) for a, n in names]
def lost(mode):
    """What Board_ZombieGotThrough takes off the lawn, and the flags kept."""
    m = make(1 if mode else 9, mode); original(m, 0x4168F0); quiet(m, (0x549310, 0), (0x440940, 0), (0x470430, 0)); out = {}; there = []
    for kind, state, at in ((0, 0, -80), (0, 0, -90), (0, 14, 400), (0, 50, 400), (0, 51, 400), (0, 1, 100), (23, 0, 100), (23, 1, 139), (23, 1, 141), (32, 2, 139), (32, 3, 100), (12, 1, 100)): z = m.add_zombie(kind, 2); place(m, z, at); m.put(z + 0x28, state); there.append(((kind, state, at), z))
    last = m.add_zombie(0, 1); place(m, last, -101); mode and (m.put(m.challenge + 0x6C, 3), m.put(m.user + 0x58 + 4 * mode, 2)); m.call(0x4168F0, m.board, last, seconds=20)
    return f"(type, state, x) removed {[k for k, z in there if byte(m, z + 0xEC)]}, stay {[k for k, z in there if not byte(m, z + 0xEC)]}, the one that got in {'gone' if byte(m, last + 0xEC) else 'stays'}, application state {m.i32(m.app + 0x91C)}" + (f", record of flags 2 -> {m.i32(m.user + 0x58 + 4 * mode)}" if mode else "")
def leave(level):
    """Leaving after the reward but before the end (0x40f740): money for mowers and for coins."""
    m = make(level); m.call(0x40F0C0, m.board); quiet(m, (0x4573E0, 0)); m.put(m.user + 0x54, 0); mowers = m.records(0x118, 0x48, 0x30); m.put(mowers[0] + 0x2C, 2); taken = 0
    a = m.call(0x40FF90, 300, 300, 3, 0, ecx=m.board) & 0xFFFFFFFF; m.call(0x40FF90, 400, 300, 3, 0, ecx=m.board); m.call(0x435DC0, ecx=a); m.call(0x40F740, m.board); return f"{len(mowers)} mowers, one of them running; one coin of 100 picked up, one lying: money {m.i32(m.user + 0x54)}"
def present(job):
    """What falls between two rounds (0x42d570), 1,200 draws; full: no room in the garden."""
    mode, done, rounds, chocolate = job; m = make(1, mode, rounds=rounds); made = Counter(); m.replace(0x40FF90, lambda w: (made.update([w.arg(2)]), w.ret(0, 16))); won = Counter(); m.replace(0x40F860, lambda w: (won.update([1]), w.ret())); m.put(m.user + 0x254, chocolate); m.put(m.user + 0x23C, 1); m.put(m.challenge + 0x6C, done)
    n = 1200 if (done + 1) % (3 if mode == 70 else 10) == 0 else 1
    for _ in range(n): m.call(0x42D570, 2, eax=5, ecx=m.challenge)
    return ", ".join(f"type {k} {100 * v / n:.0f} %" for k, v in sorted(made.items())) or f"nothing special, the round ends ({won[1]})"
def got(m): return [i for i in range(21) if byte(m, m.user + 0x24 + i)]
def finish(level=0, mode=0, plants=(), scene=None):
    """Achievements given at the end of a level after these plants were placed."""
    m = make(level or 1, mode); scene is not None and m.put(m.board + 0x5564, scene); m.write(m.user + 0x24, bytes(21)); [m.call(0x4105A0, m.board, i % 9, k, -1, eax=2) for i, k in enumerate(plants)]; m.call(0x41F200, m.board); return got(m)
def achieved(_):
    out = [(name, finish(*v)) for name, v in {"level 50, plant 0": (50, 0, (0,)), "level 9, plant 0": (9, 0, (0,)), "level 9, plant 8": (9, 0, (8,)), "level 9, plants 8 and 35": (9, 0, (8, 35)), "level 9, plants 0 and 8": (9, 0, (0, 8)), "level 5": (5, 0, (8,)), "level 12, plant 0": (12, 0, (0,)), "level 12, plant 8": (12, 0, (8,)),
           "level 12, plants 0 and 35": (12, 0, (0, 35)), "level 15": (15, 0, (0,)), "level 22, plant 32": (22, 0, (32,)), "level 22, plant 18": (22, 0, (18,)), "level 32, plant 32": (32, 0, (32,)), "level 42, plant 0": (42, 0, (0,)), "level 42, plant 34": (42, 0, (34,)), "level 45 (belt)": (45, 0, (0,)), "level 35": (35, 0, (0,)), "mode 3, plant 32": (0, 3, (32,)), "mode 16, plant 0": (0, 16, (0,)), "mode 61, plant 0": (0, 61, (0,)), "mode 51, plant 0": (0, 51, (0,)), "mode 1, plant 8": (0, 1, (8,)), "mode 2, plant 0": (0, 2, (0,))}.items()]
    m = make(1, 16); m.write(m.user + 0x646C, b"\1" * 20); m.write(m.user + 0x646C, b"\0"); m.call(0x41F200, m.board); out.append(("the other 19 games of 16 to 35 done, 16 now", got(m)))
    return "; ".join(f"{k}: {' '.join(map(str, v)) or '-'}" for k, v in out)
def deed(what):
    """Achievements given during play."""
    def crowd(m, n, at, kind=0, row=2): zs = [m.add_zombie(kind, row) for _ in range(n)]; [place(m, z, at) for z in zs]; return zs
    kind, _, n = what.partition(" "); n = int(n); m = make(40 if kind == "type19" else 9)
    if kind == "burst": crowd(m, n, 360); m.call(0x46CAF0, m.add_plant(4, 2, 2))
    if kind == "mine": crowd(m, n, 360); m.call(0x46CAF0, m.add_plant(4, 2, 4))
    if kind == "type19": m.add_zombie(19, 2, n)
    if kind == "coins": [m.call(0x4346F0, eax=m.call(0x40FF90, 300, 300, 1 + i % 2, 0, ecx=m.board) & 0xFFFFFFFF) for i in range(n)]
    if kind == "sun": m.put(m.board + 0x5578, n - 25); m.call(0x41F4D0, eax=m.board, ecx=25)
    if kind == "turned": m.call(0x5444E0, esi=m.add_zombie(n, 2))
    if kind == "flags": m = make(1, 11); m.put(m.challenge + 0x6C, n // 2); m.put(m.board + 0x5594, n % 2 * 10); quiet(m, (0x5D3FC0, 4)); m.call(0x40F250, eax=m.board, seconds=20)
    if kind == "vases": m = make(1, 60); m.put(m.challenge + 0x6C, n); m.call(0x42C130, edi=m.challenge)
    if kind == "puzzle": m = make(1, 70); m.put(m.challenge + 0x6C, n); m.call(0x42E490, m.challenge)
    if kind == "cob":
        for z in crowd(m, n, 400, 23): m.put(z + 0xC8, 1500)
        s = m.call(0x410BA0, 400, 300, 400000, 2, 11, eax=m.board) & 0xFFFFFFFF; m.put(s + 0x58, 1); m.put(s + 0x74, 0x7F); m.put(s + 0x84, 2); floats(m, s + 0x3C, 0, -8); floats(m, s + 0x80, 360); m.step(300)
    return " ".join(map(str, got(m))) or "none"

# single modes
def st0(m): mant, e = m.u.reg_read(UC_X86_REG_FP7); return mant / 2 ** 63 * 2 ** ((e & 0x7FFF) - 16383) if mant else 0.0
def portals(_):
    """Gates at (3, 0) and (0, 1) of one kind, (4, 1) and (1, 2) of the other, plant of type 0 at (1, 0); then gates that shorten the way of row 3."""
    m = make(1, 26, begin=True); gates = items(m, 4) + items(m, 5); lay = lambda *spots: [m.put(a + 0x10, *v) for a, v in zip(gates, spots)]; lay((3, 0), (0, 1), (4, 1), (1, 2)); p = m.add_plant(1, 0, 0); seen = {}
    for c, r in ((2, 0), (5, 0), (2, 1), (6, 1), (3, 2), (2, 3)): z = m.add_zombie(0, r); place(m, z, 40 + 80 * c); seen[c, r] = (m.call(TARGET, p, 0, 0) & 0xFFFFFFFF) == z; m.write(z + 0xEC, b"\1")
    def rows():
        out = []
        for r in range(5): m.u.reg_write(UC_X86_REG_FPSW, 0); m.u.reg_write(UC_X86_REG_FPTAG, 0xFFFF); m.call(0x42B2C0, ebx=m.challenge, edi=r); w = st0(m); out.append(f"row {r} way {m.call(0x42B3A0, m.challenge, edi=r, eax=r, ecx=m.challenge)} weight {w:.2f}")
        return ", ".join(out)
    first = rows(); lay((8, 3), (1, 4), (6, 0), (2, 1)); return f"the plant sees a zombie at (column, row) {[k for k in seen if seen[k]]}, not at {[k for k in seen if not seen[k]]}; {first}; other places: {rows()}"
def refill(mode):
    """New boards made 60 times, then once with the test for a move (0x4253e0) always answering no."""
    m = make(1, mode, begin=True); asked = []; run = stuck = 0; field = m.alloc(0xD8)
    def new(): [m.call(0x46DE50, p) for p in m.plants()]; m.call(0x41F690, esi=m.board); m.call(0x449D40, m.effects); m.call(0x425360, edi=m.challenge, limit=60_000_000); return m.call(0x422EC0, m.challenge, ebx=field)
    for _ in range(60): new(); run += m.call(0x4250F0, eax=field, ecx=field) & 255; stuck += not m.call(0x4253E0, m.challenge, field) & 255
    n = len(m.plants()); m.replace(0x4253E0, lambda w: (asked.append(1), w.ret(0, 8))); new(); return f"{n} plants, boards with a run {run}, without a move {stuck}; when no move is ever found: tried {len(asked)} times, then taken with {len(m.plants())} plants"
def typed(_):
    """Looks set by each typed word (the word itself is not looked at) with a tree of 0, 100, 500, 1,000."""
    out = []; names = {0x5779: "moustaches", 0x577A: "mowers", 0x577B: "sunglasses", 0x577C: "sweets", 0x577D: "dance", 0x577E: "flowers", 0x577F: "groan"}
    for tree in (99, 100, 499, 500, 999, 1000):
        on = []
        for word in range(10):
            m = make(9); m.put(m.user + 0x120, tree); base = m.app + 0x9B0; [m.put(base + 4 * i, 0x1000 + i) for i in range(10)]; m.replace(0x52AE10, lambda w, word=word: w.ret(int(w.arg(0) == 0x1000 + word), 8)); m.call(0x41EA90, edx=m.board, ecx=65)
            on += [(names[a], word) for a in names if byte(m, m.board + a)]; keep = [byte(m, m.app + 0x9D8 + a - 0x5779) for a in names if byte(m, m.board + a)]
            if 0 in keep: on.append(("not kept", word))
            if got(m): on.append((f"(achievement {got(m)[0]} with {names[0x5779]})", word))
        out.append(f"tree of {tree}: {', '.join(sorted({a for a, _ in on}))}")
    return "; ".join(out)
def packets(name):
    """Wait of a packet at the start for types 0, 3, 2, 40 (none: ready at once) and after planting."""
    level, mode, done = name; m = make(level, mode); m.put(m.board + 0x5580, 0); m.put(m.challenge + 0x6C, done); p = m.bank + 0x28; out = []
    for kind in (0, 3, 2, 40): m.call(0x4981D0, esi=p, edi=kind, edx=0xFFFFFFFF); a = 0 if byte(m, p + 0x48) else m.i32(p + 0x28); m.put(p + 0x3C, 0); m.write(p + 0x48, b"\0"); m.call(0x497560, eax=p); out.append((a, 0 if byte(m, p + 0x48) else m.i32(p + 0x28)))
    return f"(start, after planting) of 0, 3, 2, 40: {out}"
def price(mode):
    m = make(9, mode); out = []
    for kind, n in ((40, 0), (40, 1), (40, 3), (0, 3)): [m.write(p + 0x141, b"\1") for p in m.plants()]; [m.add_plant(i, 2, kind) for i in range(n)]; out.append(f"{kind} with {n} standing {m.call(0x4216D0, eax=kind, edx=0xFFFFFFFF, edi=m.board)}")
    return ", ".join(out)
def between(_):
    m = make(1, 31, begin=True); out = []
    for kind, state in ((6, 13), (6, 12), (47, 35), (31, 26), (31, 27)):
        for left in (3000, 150): p = m.add_plant(len(out) % 9, len(out) // 9, kind); m.put(p + 0x3C, state); m.put(p + 0x54, left); out.append((kind, state, left, p))
    m.call(0x430460, m.challenge, seconds=20); return ", ".join(f"type {k} state {s}: {l} -> {m.i32(p + 0x54)}" for k, s, l, p in out) + f"; rounds done {m.i32(m.challenge + 0x6C)}"
def hammer_lesson(_):
    """Mode 30: a sun is picked up, then nothing is done, or a packet is taken."""
    out = []
    for take in (0, 1):
        m = make(1, 30, begin=True); b = m.board; seen = [f"start {m.i32(b + 0x559C)}"]; m.call(0x435DC0, ecx=m.call(0x40FF90, 300, 300, 4, 0, ecx=b) & 0xFFFFFFFF); last = m.i32(b + 0x559C); seen.append(f"picked up {last}")
        if take:
            while m.i32(b + 0x559C) != 28: m.step()
            m.put(b + 0x5578, 1000); p = m.bank + 0x28; m.put(p + 0x24, 0, 0); m.write(p + 0x48, b"\1\0"); m.call(0x496C30, p); seen.append(f"28, packet taken {m.i32(b + 0x559C)}"); last = m.i32(b + 0x559C)
        for n in range(1, 2400):
            m.step(); [m.write(z + 0xEC, b"\1") for z in m.zombies()] if n % 20 == 0 else None; now = m.i32(b + 0x559C)
            if now != last: seen.append(f"after {n}: {now}"); last = now
        out.append(", ".join(seen))
    return "; or ".join(out)
def slot_lesson(_):
    m = make(1, 18, begin=True); a = m.i32(m.board + 0x559C); hit = m.alloc(16); m.put(hit, 0, 0x12); m.call(0x425A50, m.challenge, 500, 20, 1, eax=hit); return f"start {a}, first pull {m.i32(m.board + 0x559C)}"
def repair(bought):
    """May a new one go over a damaged one? Lowest health lost at which the answer is 0."""
    m = make(9); m.put(m.user + 0x260, bought); out = []
    for kind in (3, 23, 30, 0):
        p = m.add_plant(3, 2, kind); full = m.i32(p + 0x44); least = None
        for lost in range(full):
            if abs(lost - full // 3) > 3 and lost % 500: continue
            m.put(p + 0x40, full - lost)
            if m.call(0x411520, m.board, 3, kind, eax=2) == 0: least = lost; break
        out.append(f"{kind} ({full}): {least}"); m.call(0x46DE50, p)
    return ", ".join(out)
def mowers(_):
    by = {}
    for level, mode in [(9, 0), (11, 0), (35, 0), (41, 0)] + [(1, k) for k in range(1, 73) if k not in (43, 50)]:
        m = make(level, mode, rounds=1 if mode else 0); [m.write(a + 0x30, b"\1") for a in m.records(0x118, 0x48, 0x30)]; m.call(0x40F0C0, m.board); rows = "".join(str(m.i32(a + 0x14)) for a in m.records(0x118, 0x48, 0x30)); by.setdefault(rows or "none", []).append(mode if mode else f"level {level}")
    return "; ".join(f"rows {k}: {', '.join(v for v in vs if isinstance(v, str))} modes {runs([v for v in vs if isinstance(v, int)])}" for k, vs in by.items())
def goal(_):
    """Rounds after which survival is won (0x416e10), asked with 0 to 15 rounds done."""
    by = {}
    for mode in range(1, 16):
        m = make(1, mode, rounds=1); won = None
        for done in range(16):
            m.put(m.challenge + 0x6C, done)
            if m.call(0x416E10, 0, edi=m.board) & 255: won = done + 1; break
        by.setdefault(won, []).append(mode)
    return "; ".join(f"after round {k}: modes {runs(v)}" for k, v in by.items())

MODES = (1, 6, 11, 16, 17, 21, 25, 26, 27, 28, 31, 33, 34, 41, 46, 47, 48)
CASES = [("splash (shot, others in reach)", splash, [(3, 1), (3, 21), (3, 22), (3, 60), (5, 40), (6, 3), (6, 4), (6, 20)]), ("raised ground", raised, [0]), ("targets", targets, [0]), ("cold, type", cold, [0, 12, 20, 25]), ("frozen for", frozen, [0]), ("effect of type, x of those hit", radius, [2, 4, 15]),
         ("ladder on (3, 2), plant (type, column, row) or cause", ladder, ["nothing", "plant removed", "plant flattened", "type 20 7 2", "type 20 7 1", "type 2 4 3", "type 2 5 2", "type 15 6 2", "type 15 7 2", "type 31 5 2", "type 31 6 2"]), ("rake (level, mode)", rake, [(35, 0), (1, 51), (1, 59), (12, 0), (1, 20), (1, 24), (1, 28)]), ("ice, mode", ice, [28, 37]), ("fog, plant type", fog, [25, 22]), ("falling sun, mode", sun, [0, 37]),
         ("points of the waves, mode", points, MODES), ("next wave after, mode", next_wave, MODES), ("weights and limits, mode", weights, [1, 11]), ("random types (mode, rounds done)", allowed, [(1, 1), (1, 4), (3, 4), (4, 3), (4, 4), (5, 4), (11, 1), (11, 2), (12, 2), (13, 2), (13, 4), (13, 5), (15, 5)]), ("health of a wave", health, [0]), ("next wave comes early", threshold, [0]), ("a planned type 13, ice edge", sled, [800, 750, 500]), ("getting through", limits, [0]),
         ("lesson, level", lesson, [1, 2, 3, 4, 6, 7]), ("lesson with the shovel", shovel_lesson, [0]), ("lost, mode", lost, [0, 1]), ("leaving early, level", leave, [9, 12]), ("present (mode, rounds done, adventures done, chocolate)", present, [(70, 2, 1, 1001), (70, 3, 1, 1001), (60, 9, 1, 1001), (60, 9, 0, 1001), (60, 9, 1, 1010), (60, 8, 1, 1001)]),
         ("achievements at the end of a level", achieved, [0]), ("achievement for", deed, ["burst 9", "burst 10", "mine 0", "mine 1", "type19 0", "type19 -2", "coins 29", "coins 30", "sun 7999", "sun 8000", "turned 0", "turned 8", "flags 19", "flags 20", "vases 14", "vases 15", "puzzle 9", "puzzle 10", "cob 1", "cob 2"]),
         ("gates", portals, [0]), ("match three, new board, mode", refill, [20, 24]), ("typed words", typed, [0]), ("packet (level, mode, rounds done)", packets, [(9, 0, 0), (1, 1, 0), (1, 1, 1), (15, 0, 0), (1, 30, 0), (1, 31, 0), (1, 17, 0), (1, 23, 0)]), ("price of an upgrade, mode", price, [0, 6, 11]), ("between rounds of mode 31", between, [0]),
         ("lesson with the hammer", hammer_lesson, [0]), ("lesson of the slot machine", slot_lesson, [0]), ("same type over a damaged one, bought", repair, [0, 1]), ("mowers", mowers, [0]), ("survival won", goal, [0])]
def run(job):
    i, arg = job
    try: return f"{CASES[i][0]} {arg}: {CASES[i][1](arg)}"
    except Exception as e: return f"{CASES[i][0]} {arg}: not run: {str(e)[:140]}"

if __name__ == "__main__":
    with ProcessPoolExecutor(4) as pool:
        for text in pool.map(run, [(i, a) for i, c in enumerate(CASES) for a in c[2]]): print(text)
