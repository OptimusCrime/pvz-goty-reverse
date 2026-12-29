#!/usr/bin/env python3
"""Rules of the special modes, each run in the emulator on a small set-up.

  python tools/minigame_rules.py
"""
from collections import Counter
from concurrent.futures import ProcessPoolExecutor
from zombie_rules import byte, place, x
CLICK, HAMMER, PICTURE, MAY, COST = 0x425A50, 0x425650, 0x428FE0, 0x4290D0, 0x4216D0

def make(mode, begin=True, quiet=False, seed=1):
    from world import World
    m = World(level=1, mode=mode, rounds=1, random=seed); begin and m.begin(); m.challenge = m.u32(m.board + 0x178); m.bank = m.u32(m.board + 0x15C)
    if quiet: m.put(m.board + 0x55B4, 1 << 30)
    return m
def items(m, kind): return [a for a in m.records(0x134, 0xEC, 0x20) if m.i32(a + 8) == kind]
def ended(m): return f"reward given {byte(m, m.board + 0x5624)}"
def plan(m, wave):
    out = []
    for i in range(50):
        k = m.i32(m.board + 0x6CC + 4 * (50 * wave + i))
        if k < 0: break
        out.append(k)
    return " ".join(f"{k}x{n}" for k, n in sorted(Counter(out).items()))

def slots(_):
    m = make(18, quiet=True); hit = m.alloc(16); m.put(hit, 0, 0x12); sun = m.i32(m.board + 0x5578); m.call(CLICK, m.challenge, 500, 20, 1, eax=hit); paid = sun - m.i32(m.board + 0x5578); stop = {}
    for n in range(1, 1500):
        m.step()
        for r in range(3):
            if m.i32(m.bank + 0x64 + 80 * r) == 0: stop.setdefault(r, n)
        if m.i32(m.challenge + 0x54) == 0: break
    return f"a pull costs {paid}, reels stop after {[stop.get(r) for r in range(3)]}, prize after {n}"
def hammer(seed):
    m = make(30, seed=seed); seen = {}; waves = m.i32(m.board + 0x557C); graves = {}
    for n in range(0, 30000, 5):
        m.step(5); w = m.i32(m.board + 0x5594); graves[w] = len(items(m, 1))
        for z in m.zombies(): seen.setdefault(m.u32(z + 0x164), (w, m.i32(z + 0x24), abs(m.f32(z + 0x34)))); m.write(z + 0xEC, b"\1")
        if w >= waves and m.i32(m.board + 0x55B4) <= 0: break
    return f"{waves} waves in {n} updates; zombies per wave " + " | ".join(f"{sum(v[0] == w for v in seen.values())} ({' '.join(f'{k}x{c}' for k, c in sorted(Counter(v[1] for v in seen.values() if v[0] == w).items()))}; speed {min([v[2] for v in seen.values() if v[0] == w] or [0]):.2f} to {max([v[2] for v in seen.values() if v[0] == w] or [0]):.2f}; graves {graves.get(w)})" for w in range(1, waves + 1))
def hits(kind):
    m = make(30, quiet=True); z = m.add_zombie(kind, 2); place(m, z, 400); m.step(); n = 0
    while not byte(m, z + 0xEC) and n < 9: m.call(HAMMER, m.challenge, 440, m.i32(z + 0xC) + 60); n += 1
    return f"gone after {n} blows"
def picture(mode):
    from survey import IMG, offset; import struct
    want = struct.unpack_from("<54i", IMG, offset({36: 0x72AA30, 40: 0x72AB08, 22: 0x72ABE0}[mode])); m = make(mode, quiet=True); out = []
    for i, k in enumerate(want):
        if k >= 0: p = m.add_plant(i % 9, i // 9, k); m.call(PICTURE, ebx=m.challenge, edi=p); out.append(byte(m, m.board + 0x5624))
    return f"plants {dict(Counter(k for k in want if k >= 0))}, reward given after plant {out.index(1) + 1 if 1 in out else None} of {len(out)}"
def big(mode):
    m = make(mode, quiet=True); out = []
    for i, k in enumerate((3, 1, 38, 41, 23)):
        p = m.add_plant(i, 2, k); m.write(p + 0x143, b"\0"); before = len(m.coins()); k in (1, 38, 41) and (m.put(p + 0x58, 1), m.step(2)); out.append(f"{k}: health {m.i32(p + 0x40)}, coins {len(m.coins()) - before}, cost {m.call(COST, eax=k, edx=-1, edi=m.board)}")
    return "; ".join(out)
def heavy(mode):
    m = make(mode, quiet=True); p = m.add_plant(1, 2, 0); z = m.add_zombie(23, 2); place(m, z, 740); m.put(p + 0x58, 1); path = []
    for _ in range(400):
        m.step(); s = m.projectiles()
        if s: path.append((round(m.f32(s[0] + 0x30)), round(m.f32(s[0] + 0x34))))
        elif path: break
    b = m.add_zombie(16, 1); land = None; start = x(m, b)
    for n in range(3000):
        m.step()
        if m.i32(b + 0x28) != 73: land = f"after {n} updates at x {x(m, b)}, from {start}, in state {m.i32(b + 0x28)}"; break
    return f"shot from {path[0]} to {path[-1]} in {len(path)}; type 16 comes down {land}"
def speed(mode):
    m = make(mode); a = m.i32(m.board + 0x55B4); age = m.i32(m.board + 0x5580); z = m.add_zombie(0, 2); m.step(100); return f"in 100 updates: wave countdown {a - m.i32(m.board + 0x55B4)}, level clock {m.i32(m.board + 0x5580) - age}, zombie age {m.i32(z + 0x60)}"
def gates(_):
    m = make(26, quiet=True); g = [(m.i32(a + 8), m.i32(a + 0x10), m.i32(a + 0x14)) for k in (4, 5) for a in items(m, k)]; z = m.add_zombie(0, 1); place(m, z, 730); path = [(m.i32(z + 0x1C), x(m, z))]
    for _ in range(600):
        m.step()
        if m.i32(z + 0x1C) != path[-1][0]: path.append((m.i32(z + 0x1C), x(m, z)))
    moves = []; now = set(g)
    for n in range(600, 21000, 20):
        m.step(20); new = {(m.i32(a + 8), m.i32(a + 0x10), m.i32(a + 0x14)) for k in (4, 5) for a in items(m, k) if m.i32(a + 0xC) != 2}
        if new != now: moves.append((n + 20, *(now - new), "->", *(new - now))); now = new
    return f"gates (kind, column, row) {g}; type 0 in row, x {path}; moves {moves}"
def animals(seed):
    m = make(49, quiet=True, seed=seed); m.step(5); lifted = 0; places = sorted((m.i32(a + 0x10), m.i32(a + 0x14), m.i32(a + 0xC)) for a in items(m, 8)); found = []; zombies = 0
    left = lambda: [a for a in items(m, 8) if m.i32(a + 0xC) not in (12, 13)]
    while left() and lifted < 45:
        a = left()[0]; spot = m.i32(a + 0x10), m.i32(a + 0x14); p = [p for p in m.plants() if (m.i32(p + 0x28), m.i32(p + 0x1C)) == spot]
        if not p: m.step(5); continue
        m.write(p[0] + 0x141, b"\1"); lifted += 1; m.step(60)
    return f"start (column, row, state) {places}; all found after {lifted} plants when always following one; {ended(m)}"
def lines(mode):
    m = make(mode, quiet=True); return f"columns allowed: walkers {[c for c in range(9) if m.call(MAY, 60, ebx=c, edi=2, ecx=m.challenge) == 0]}, type 20 {[c for c in range(9) if m.call(MAY, 66, ebx=c, edi=2, ecx=m.challenge) == 0]}"
def ruined(sun):
    m = make(61, quiet=True); m.put(m.board + 0x5578, sun); m.step(10); return f"lost {m.lost}"
def plans(mode):
    m = make(mode, begin=mode != 27); return " | ".join(f"{w}: {plan(m, w)}" for w in ((4, 7, 9, 10, 15, 18, 19, 25, 28, 29) if mode == 27 else range(m.i32(m.board + 0x557C)) if mode != 32 else range(0, 30, 3)))
def graves(_):
    m = make(45); out = [len(items(m, 1))]; seen = {}; w = 0
    for n in range(0, 90000, 20):
        m.step(20); w2 = m.i32(m.board + 0x5594); new = [z for z in m.zombies()]
        for z in new: m.write(z + 0xEC, b"\1")
        if w2 != w: m.step(10); out.append(len(items(m, 1))); w = w2; m.put(m.board + 0x55B4, min(m.i32(m.board + 0x55B4), 400))
        if w >= m.i32(m.board + 0x557C): break
    return f"graves at the start and after each wave {out}"

def roll(job):
    kind, target, sideways = job; m = make(17, quiet=True); p = m.add_plant(1, 2, kind); z = m.add_zombie(target, 2); place(m, z, 400); sideways and m.put(p + 0x3C, 28); m.put(p + 0xC, m.i32(p + 0xC) + 100 * (sideways > 0)); path = []; n = 0
    if sideways: m.put(p + 0x1C, 3); place(m, z, 210); m.write(z + 0x34, b"\0" * 4)
    head, shield = m.i32(z + 0xD0), m.i32(z + 0xDC)
    while not byte(m, p + 0x141) and n < 900:
        m.step(); n += 1; now = m.i32(p + 0x3C), m.i32(p + 0x1C)
        if not path or path[-1][1:] != now: path.append((m.i32(p + 8), *now))
    return f"path (x, state, row) {path}, gone after {n}; zombie: state {m.i32(z + 0x28)}, gone {byte(m, z + 0xEC)}, health {m.i32(z + 0xC8)}, head item {head} -> {m.i32(z + 0xD0)}, shield {shield} -> {m.i32(z + 0xDC)}"

def onslaught(_):
    m = make(31); p = m.add_plant(0, 0, 1); clock = lambda: m.i32(m.board + 0x55B4); m.put(p + 0x58, 1); t = clock(); m.step(50); quiet = len(m.coins()), t - clock()
    m.put(m.challenge + 0x54, 10); t = clock(); m.step(50); return f"before the attack: coins {quiet[0]}, countdown fell {quiet[1]} in 50; during it: coins {len(m.coins())}, countdown fell {t - clock()}; sun {m.i32(m.board + 0x5578)}"

def mixes(rounds):
    """Mode 70's plants drawn 1,500 times for a number of rounds done; types 1 and 8 are counted apart, the rest names the mix."""
    m = make(70); mix = Counter(); eights = Counter()
    for _ in range(1500):
        m.call(0x42DA40, edi=m.challenge); m.step(); m.put(m.challenge + 0x6C, rounds); m.call(0x42E490, m.challenge); c = Counter(m.i32(a + 0x24) for a in m.plants())
        eights[c.pop(8, 0), c.pop(1, 0)] += 1; mix[" ".join(f"{k}x{n}" for k, n in sorted(c.items()))] += 1
    return f"(type 8, type 1) {dict(sorted(eights.items()))}; the others, percent: " + " | ".join(f"{100 * n / 1500:.1f}: {k}" for k, n in mix.most_common())
def waits(_):
    """Without sun and zombies: does the losing check of the zombie puzzles (0x42F080) wait? Asked for each state of a plant, then with the effect an exploding type 4 leaves, and with that effect made another."""
    m = make(61, quiet=True); [m.write(a + 0x141, b"\1") for a in m.plants()]; m.put(m.board + 0x5578, 0); p = m.add_plant(1, 2, 0); lost = {}
    def ask(): m.put(m.board + 0xB8, 0); m.lost = 0; m.call(0x42F080, m.challenge); return m.lost
    for s in range(1, 60): m.put(p + 0x3C, s); lost[s] = ask()
    m.write(p + 0x141, b"\1"); m.step(); p = m.add_plant(3, 2, 4); m.put(p + 0x54, 0); z = m.add_zombie(0, 2); m.step(300); place(m, z, 300)
    system = lambda: next((a for a in (m.u32(m.u32(m.u32(m.app + 0x940))) + 0x2C * i for i in range(30)) if m.u32(a + 0x28) >> 16), None)
    while not system(): m.step()
    kind = m.i32(system()); with_it = ask(); m.put(system(), 47); return f"waits for plant states {[s for s in lost if not lost[s]]}; type 4 leaves effect {kind}: lost {with_it}; were it 47: lost {ask()}"
def first_group(seed):
    m = make(30, seed=seed); out = []; last = 0; waves = m.i32(m.board + 0x557C); seen = 0
    for n in range(30000):
        m.step(); w = m.i32(m.board + 0x5594)
        if w != last: last, start, seen = w, n, 0
        new = [z for z in m.zombies()]
        if new and w and not seen: seen = 1; out.append(n - start)
        for z in new: m.write(z + 0xEC, b"\1")
        if w >= waves and seen: break
    return f"updates from the start of each wave to its first zombie {out}"

CASES = [("slot machine", slots, [0]), ("hammer, start", hammer, [1, 2]), ("hammer on type", hits, [0, 2, 4]), ("picture, mode", picture, [22, 36, 40]), ("large plants, mode", big, [39, 37]), ("gravity, mode", heavy, [44, 37]), ("speed, mode", speed, [29, 37]),
         ("gates", gates, [0]), ("hidden animals, start", animals, [1, 2]), ("line, mode", lines, [61, 66, 69]), ("zombie puzzle with sun", ruined, [50, 49]), ("waves, mode", plans, [16, 27, 34, 48]), ("graves in mode 45", graves, [0]), ("mode 31", onslaught, [0]),
         ("rolling type, on type, from the side", roll, [(3, 0, 0), (3, 4, 0), (3, 6, 0), (3, 6, 1), (49, 4, 0), (50, 4, 0)]), ("mixes of mode 70, rounds done", mixes, [0, 1, 2, 5, 10]), ("zombie puzzle, lost or not yet", waits, [0]), ("hammer, first group", first_group, [1, 2])]
def run(job):
    i, arg = job
    try: return job, CASES[i][1](arg)
    except Exception as e: return job, "not run: " + repr(e)[:160]

if __name__ == "__main__":
    with ProcessPoolExecutor(4) as pool:
        jobs = [(i, a) for i, c in enumerate(CASES) for a in c[2]]; long = lambda j: CASES[j[0]][1] not in (hammer, first_group, graves)  # these play whole levels: start them first
        started = {j: pool.submit(run, j) for j in sorted(jobs, key=long)}
        for j in jobs: (i, arg), text = started[j].result(); print(f"{CASES[i][0]} {arg}: {text}")
