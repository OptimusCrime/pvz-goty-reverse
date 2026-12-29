#!/usr/bin/env python3
"""Claims about the framework (widgets, input, program, sound, fonts, drawing, archives, animation, particles) and about the last enemy that had only been read
from the code, each run in the emulator. One line per claim: note and claim in our own words | what was measured | agrees / DIFFERS / read again.
"read again": the note leaves the point open, the expected value was read from the code, so the run confirms only that reading.

  python tools/audit_framework.py [part of a check's name ...] [--time]
"""
import math, struct, sys, time
from collections import Counter
from concurrent.futures import ProcessPoolExecutor
from animation_rules import animation, st0, track
from audit_fight import flag, gone, plant, world, zombie
from framework_rules import Widgets, f64, halves, machine, real, string, told
CLAIMS = []; CODE = 0x0EFF0800
def claim(note, text, weight=1, again=False): return lambda f: CLAIMS.append((note, text, weight, f, again)) or f
def byte(m, a): return m.read(a, 1)[0]
def span(v): v = list(v); return f"{min(v)} to {max(v)}" if v else "none"
def within(v, low, high, share=.08): slack = (high - low) * share; return low <= min(v) <= low + slack and high - slack <= max(v) <= high

# The last enemy
WAIT, SET, VAN, STAMP, ARMS, BEND, BALL = 0x5494B0, 0x5497E0, 0x549640, 0x5499A0, 0x549C30, 0x549F00, 0x549FA0
def boss(mode=0, seed=1): m = world(50 if not mode else 1, mode, seed, begin=True); return m, next(z for z in m.zombies() if m.i32(z + 0x24) == 25)
def many(m, f, z, offset, n=300, before=lambda: None): out = []; [(before(), m.call(f, eax=z), out.append(m.i32(z + offset))) for _ in range(n)]; return out
def clear(m): [m.call(0x46DE50, p) for p in m.plants()]; m.call(0x41F690, esi=m.board)
def field(m): clear(m); return {(c, r): m.add_plant(c, r, 3) for c in range(9) for r in range(5)}
def lost(m, ps): return sorted(k for k, p in ps.items() if byte(m, p + 0x142) or byte(m, p + 0x141))
def squares(v): return f"rows {sorted({r for _, r in v})}, columns {sorted({c for c, _ in v})}, {len(v)} in all" if v else "none"

@claim("boss.md Health", "40,000 in level 50, 60,000 in mode 35; stage 1 from 80 % down, stage 2 from 50 % down", 2)
def b_health():
    m, z = boss(); n, w = boss(35); out = []
    for a, b in ((m, z), (n, w)):
        full = a.i32(b + 0xC8); got = {}
        for h in range(full, 0, -full // 400): a.put(b + 0xC8, h); got.setdefault(a.call(0x542170, eax=b), h * 100 / full)
        for s, h in ((0, full * 4 // 5), (1, full * 4 // 5 - 1), (1, full // 2), (2, full // 2 - 1)): a.put(b + 0xC8, h); got[f"at {h}"] = a.call(0x542170, eax=b) == s
        out.append((full, got))
    return "; ".join(f"{f}: first at % {g}" for f, g in out), [f for f, _ in out] == [40000, 60000] and all(all(v is not False for v in g.values()) for _, g in out)
@claim("boss.md state 79", "waits 100 to 200 updates")
def b_wait(): m, z = boss(); v = many(m, WAIT, z, 0x68); return f"300 starts: {span(v)}", within(v, 100, 200)
@claim("boss.md choice 5", "next zombie after 450 to 550, 350 to 450, 150 to 250 in stages 0, 1, 2", 3)
def b_next():
    out = {}
    for s in range(3): m, z = boss(); m.put(z + 0x12C, s); out[s] = many(m, SET, z, 0x114, 150)
    return "; ".join(f"stage {s}: {span(v)}" for s, v in out.items()), all(within(out[s], a, a + 100) for s, a in enumerate((450, 350, 150)))
@claim("boss.md choices 2 to 4", "stamp again after 5,500 to 6,500, van or arms after 4,000 to 5,000", 3)
def b_again():
    m, z = boss(); field(m); a, b = many(m, STAMP, z, 0x138), many(m, ARMS, z, 0x134, 200)
    return f"stamp {span(a)}, arms {span(b)}", within(a, 5500, 6500) and within(b, 4000, 5000)
@claim("boss.md choice 4", "bending down again after 4,000 to 5,000, counted from its start (the note gives only what the runs showed)", 1, True)
def b_bend(): m, z = boss(); v = many(m, BEND, z, 0x13C); return f"300 starts: {span(v)}", within(v, 4000, 5000)
@claim("boss.md states 82 to 85", "a van in any row pair from row 0 to 3 and from column 0 to 2 (the note names no limits)", 1, True)
def b_van(): m, z = boss(); v = Counter((many(m, VAN, z, 0x130, 1)[0], m.i32(z + 0x80)) for _ in range(300)); return f"300 starts: {len(v)} pairs, rows {span(r for r, _ in v)}, columns {span(c for _, c in v)}", len(v) == 12 and {r for r, _ in v} == {0, 1, 2, 3}
@claim("boss.md van", "landing sets the counters: 500 to the zombie, 5,000 to the head, 4,000 to the stamp from stage 1, 6,500 for point 3 at stage 2")
def b_land():
    m, z = boss(); out = []
    for s in range(3): m.put(z + 0x12C, s); m.put(z + 0x130, 1); m.put(z + 0x80, 1); [m.put(z + o, 77) for o in (0x114, 0x13C, 0x138, 0x134)]; m.call(0x549700, edi=z); out.append(tuple(m.i32(z + o) for o in (0x114, 0x13C, 0x138, 0x134)))
    return f"all 77 before; zombie, head, stamp, point 3 by stage: {out}", out == [(500, 5000, 77, 77), (500, 5000, 4000, 77), (500, 5000, 4000, 6500)]
@claim("boss.md states 81 and 85", "the van squashes two rows and three columns, the stamp two rows from column 5 up", 2)
def b_squash():
    m, z = boss(); a = field(m); m.put(z + 0x130, 1); m.put(z + 0x80, 2); m.call(0x549700, edi=z); v = lost(m, a); b = field(m); m.put(z + 0x130, 2); m.call(0x549B60, eax=z); s = lost(m, b)
    return f"van at row 1, column 2: {squares(v)}; stamp at row 2: {squares(s)}", v == [(c, r) for c in (2, 3, 4) for r in (1, 2)] and s == [(c, r) for c in (5, 6, 7, 8) for r in (2, 3)]
@claim("boss.md states 82 to 85", "three type 20 on neighbouring columns of the left half", 3)
def b_arms():
    m, z = boss(); starts = Counter(many(m, ARMS, z, 0x80, 150)); m.put(z + 0x80, 1); m.call(0x549D60, z); new = sorted((m.i32(q + 0x24), m.i32(q + 0x80)) for q in m.zombies() if q != z)
    return f"arms start in column {sorted(starts)}; put down from column 1: (type, column) {new}", sorted(starts) == [0, 1, 2] and new == [(20, 1), (20, 2), (20, 3)]
@claim("boss.md Zombies it brings", "type 0 below 3,500, 2 below 8,000, 4 below 12,500, then twelve types; at x 600; no 23 in the first row", 12)
def b_brings():
    out = {}; places = set()
    for t in (0, 3499, 3500, 7999, 8000, 12499, 12500, 40000):
        m, z = boss(); got = {0: Counter(), 1: Counter()}
        for i in range(3 if t < 12500 else 150):
            r = i % 2; m.put(z + 0x130, r); m.put(z + 0x60, t); before = set(m.zombies()); m.call(0x549930, esi=z); new = [q for q in m.zombies() if q not in before]
            for q in new: got[r][m.i32(q + 0x24)] += 1; places.add(m.f32(q + 0x2C)); flag(m, q + 0xEC, 1)
            m.call(0x41F690, esi=m.board)
        out[t] = [sorted(got[0]), sorted(got[1])]
    pool = [2, 3, 4, 5, 6, 7, 12, 15, 18, 21, 22, 23]
    return f"age: types in row 0, row 1 {out}; x {sorted(places)}", all(out[t] == [[k], [k]] for t, k in ((0, 0), (3499, 0), (3500, 2), (7999, 2), (8000, 4), (12499, 4))) and all(out[t] == [[k for k in pool if k != 23], pool] for t in (12500, 40000)) and places == {600.0}
@claim("boss.md hit only in", "87, 88, 89, never 86 and 90", 1)
def b_target():
    m, z = boss(); a = pool_animation(m, z); out = {}
    for s in range(78, 91):
        m.put(z + 0x28, s); v = []
        for t in (.1, .4, .6, .9): m.put(a + 4, t); v.append(m.call(0x546550, 0x7F, esi=z) & 255)
        out[s] = v
    return f"at places .1 .4 .6 .9 of its movement: { {s: v for s, v in out.items() if any(v)} }", {s: v for s, v in out.items() if any(v)} == {87: [1] * 4, 88: [1] * 4, 89: [1] * 4}
def pool_animation(m, z, o=0x118): i = m.u32(z + o); return m.u32(m.u32(m.effects + 8)) + (i & 0xFFFF) * 0xA0
@claim("boss.md Cold", "slowed or frozen only in 87, 88 and 89; butter never holds it")
def b_cold():
    m, z = boss(); out = {}
    for s in range(78, 91): m.put(z + 0x28, s); out[s] = (m.call(0x546460, esi=z) & 255, m.call(0x5464E0, eax=z) & 255); m.call(0x5471B0, eax=z); held = m.i32(z + 0xB0); out[s] += (held,)
    return f"slowed, frozen, held in: { {s: v for s, v in out.items() if any(v)} }", {s: v for s, v in out.items() if any(v)} == {87: (1, 1, 0), 88: (1, 1, 0), 89: (1, 1, 0)}
@claim("boss.md Cold", "it ends when 80, 81, 82 or 85 starts, not with 86 or 89", 1)
def b_warm():
    m, z = boss(); field(m); out = {}
    for f in (SET, STAMP, ARMS, VAN, BEND, BALL, WAIT): m.put(z + 0xAC, 500); m.put(z + 0xB4, 300); m.call(f, eax=z); out[m.i32(z + 0x28)] = (m.i32(z + 0xAC), m.i32(z + 0xB4))
    return f"slowed 500, frozen 300, after the start of each state: {out}", all(out[s] == (0, 0) for s in (80, 81, 82, 85)) and all(out[s] == (500, 300) for s in (86, 89))
@claim("boss.md Cold", "its counters stand still while it is frozen (slowed they run on)")
def b_still():
    m, z = boss(); out = []
    for cold in ({0xB4: 100}, {0xAC: 100}, {}):
        m.put(z + 0x28, 87); m.put(z + 0x68, 400); [m.put(z + o, 900) for o in (0x114, 0x134, 0x138, 0x13C)]; m.put(z + 0xB4, 0); m.put(z + 0xAC, 0); [m.put(z + o, v) for o, v in cold.items()]; [m.call(0x54AC10, edi=z, eax=z) for _ in range(20)]; out.append([900 - m.i32(z + o) for o in (0x114, 0x134, 0x138, 0x13C)])
    return f"counted in 20 updates: frozen {out[0]}, slowed {out[1]}, warm {out[2]}", out[0] == [0] * 4 and out[2] == [20] * 4 == out[1]
@claim("boss.md choice in 79", "order: change of stage, stamp, point 3, head, zombie; nothing up: waits again", 2)
def b_order():
    m, z = boss(); field(m); out = {}
    for text, stage, health, left in (("stage 0 to 1, all up", 0, 25000, (0, 0, 0, 0)), ("1 to 2, all up", 1, 15000, (0, 0, 0, 0)), ("all up", 0, 40000, (0, 0, 0, 0)), ("no stamp", 0, 40000, (9, 0, 0, 0)), ("head and zombie", 0, 40000, (9, 9, 0, 0)), ("zombie", 0, 40000, (9, 9, 9, 0)), ("none", 0, 40000, (9, 9, 9, 9))):
        m.call(WAIT, eax=z); m.put(z + 0xC8, health); m.put(z + 0x12C, stage); m.put(z + 0x68, 0); [m.put(z + o, v) for o, v in zip((0x138, 0x134, 0x13C, 0x114), left)]; m.call(0x54AC10, edi=z, eax=z); out[text] = m.i32(z + 0x28)
    return f"state after: {out}", list(out.values()) in ([82, 85, 81, 85, 86, 80, 79], [82, 85, 81, 82, 86, 80, 79])
@claim("boss.md states 87 and 88", "head down 500, then a ball; after it 300, then up", 3)
def b_down():
    m, z = boss(); m.put(z + 0x13C, 0); m.put(z + 0x68, 0); m.call(WAIT, eax=z); [m.put(z + o, 1 << 20) for o in (0x114, 0x134, 0x138)]; m.put(z + 0x68, 1); log = []
    for n in range(2600):
        m.step(1); s = m.i32(z + 0x28); (not log or log[-1][0] != s) and log.append([s, 0]); log[-1][1] += 1
        if s == 79 and len(log) > 2: break
    d = dict(map(tuple, log)); return f"(state, updates) {log}", [s for s, _ in log][:6] in ([79, 86, 87, 89, 88, 90], [86, 87, 89, 88, 90, 79]) and abs(d[87] - 500) < 3 and abs(d[88] - 300) < 3
@claim("boss.md Balls", "random row, fire or ice one in two", 2)
def b_ball(): m, z = boss(); v = []; [(m.call(BALL, eax=z), v.append((m.i32(z + 0x14C), byte(m, z + 0x150)))) for _ in range(300)]; r = Counter(a for a, _ in v); f = sum(b for _, b in v); return f"300 balls: rows {dict(sorted(r.items()))}, fire {f}", sorted(r) == [0, 1, 2, 3, 4] and min(r.values()) > 35 and 120 < f < 180
def mowers(m): a, n = m.u32(m.board + 0x118), m.i32(m.board + 0x11C); return sorted((a + 0x48 * i for i in range(n) if m.u32(a + 0x48 * i + 0x44) >> 16), key=lambda i: m.i32(i + 0x14))
@claim("boss.md Balls", "the ball squashes plants of its row on its way, not types 21 and 46, takes the mower and is gone at x -180", 6)
def b_roll():
    m, z = boss(); clear(m); m.put(m.user + 0x244, 1, 1); m.put(m.board + 0x5F0, *([1] * 6)); m.call(0x40F0C0, m.board); kinds = {5: 3, 4: 21, 3: 46, 2: 30, 1: 0, 0: 4}; ps = {c: m.add_plant(c, 2, k) for c, k in kinds.items()}; mower = lambda: [byte(m, a + 0x30) == 0 and m.i32(a + 0x2C) != 3 for a in mowers(m)]; other = m.add_plant(4, 1, 3); m.call(BALL, eax=z); m.put(z + 0x14C, 2); m.call(0x54A5F0, eax=z); a = pool_animation(m, z, 0x140); last = None; n = 0; first = m.f32(a + 0x2C); rows = mower()
    while m.i32(z + 0x140) and n < 3000: last = m.f32(a + 0x2C); m.call(0x54A7E0, ebx=z); m.call(0x479B20, ecx=a); n += 1
    alive = sorted(kinds[c] for c, p in ps.items() if not byte(m, p + 0x142) and not byte(m, p + 0x141)); return f"left in the row: types {alive}; next row kept {not byte(m, other + 0x142)}; mowers by row {rows} then {mower()}; from {first:.0f} to {last:.1f} in {n} updates", alive == [21, 46] and mower() == [True, True, False, True, True, True] and rows == [True] * 6 and not byte(m, other + 0x142) and -186 < last <= -178
@claim("boss.md Balls", "type 20 in the row melts an ice ball, type 14 anywhere puts out a fire ball; neither the other kind", 2)
def b_quench():
    out = {}
    for kind, f, reg in ((20, 0x46C900, "row"), (14, 0x46C870, "all")):
        for fire in (0, 1):
            for row in (2, 0):
                m, z = boss(); m.call(BALL, eax=z); m.put(z + 0x14C, 2); flag(m, z + 0x150, fire); m.call(0x54A5F0, eax=z); p = plant(m, kind, 3, row); m.call(f, *((row,) if kind == 20 else ()), edi=p); out[kind, "fire" if fire else "ice", "its row" if row == 2 else "other row"] = int(not m.i32(z + 0x140))
    return f"ball gone: {out}", [k for k, v in out.items() if v] == [(20, "ice", "its row"), (14, "fire", "its row"), (14, "fire", "other row")]
@claim("boss.md Defeat", "with 1 health left: in 87 and 88 state 90 and every other zombie is removed with its loot; in 79 it falls; in 80 to 86 it goes on", 3)
def b_defeat():
    out = {}
    for s in (87, 88, 79, 81, 86, 89):
        m, z = boss(); a, b = zombie(m, 0, 400), zombie(m, 2, 500, 1); drops = []; m.replace(0x544C20, lambda x: (drops.append(1), x.ret(0))); m.put(z + 0xC8, 1); m.put(z + 0x28, s); m.put(z + 0x68, 50); m.call(0x54AC10, edi=z, eax=z); out[s] = (m.i32(z + 0x28), gone(m, a) + gone(m, b), len(drops))
    return f"state: (state then, others gone, loot) {out}", out[87][:2] == out[88][:2] == (90, 2) and out[87][2] >= 2 and out[81] == (81, 0, 0) and out[86] == (86, 0, 0) and out[89] == (89, 0, 0)

@claim("boss.md hit only in", "in a run: the states in which a shot can reach it", 4)
def b_hits():
    m, z = boss(); m.put(z + 0x13C, 0); m.call(WAIT, eax=z); [m.put(z + o, 1 << 20) for o in (0x114, 0x134, 0x138)]; m.put(z + 0x68, 1); a = pool_animation(m, z); seen = {}
    for n in range(2100): m.step(1); s = m.i32(z + 0x28); t = m.f32(a + 4); hit = m.call(0x546550, 1, esi=z) & 255; c = seen.setdefault(s, [0, 0, t, t]); c[hit] += 1; c[2:] = [min(c[2], t), max(c[3], t)]
    return "updates (closed, open) and places of its movement: " + ", ".join(f"{s}: {c[0]}, {c[1]}, {c[2]:.2f} to {c[3]:.2f}" for s, c in seen.items()), all(not seen[s][1] for s in (86, 90)) and all(seen[s][1] and not seen[s][0] for s in (87, 88, 89))
@claim("zombie_life.md 0x53ee70", "type 25 loses no parts however low its health")
def b_parts():
    m, z = boss(); w = zombie(m, 0, 400); out = {}
    for name, q in (("25", z), ("0", w)): full = m.i32(q + 0xCC); m.put(q + 0xC8, full // 10); before = byte(m, q + 0xBA), byte(m, q + 0xBB); m.call(0x53EE70, 0, eax=q, ebx=0); out[name] = (before, (byte(m, q + 0xBA), byte(m, q + 0xBB)))
    return f"at a tenth of its health, (head, arm) before and after: {out}", out == {"25": ((1, 1), (1, 1)), "0": ((1, 1), (0, 0))}
@claim("puzzle_rules.md Brain", "the blow of type 23 flattens it: state 29 for 500 updates", 5)
def b_blow():
    from more_rules import items
    m = world(1, 61, begin=True); b = next(g for g in items(m, 12) if m.i32(g + 0x14) == 2); [m.call(0x46DE50, p) for p in m.plants()]; m.call(0x41F690, esi=m.board); z = zombie(m, 23, 60); log = []
    for n in range(1500):
        m.step(); s = m.i32(z + 0x28), m.i32(b + 0xC); (not log or log[-1][1] != s) and log.append((n, s, m.i32(b + 0x18), round(m.f32(z + 0x2C))))
        if s[1] == 29: break
    return f"(update, (its state, state of the brain), number of the brain, x) {log}", log[-1][1][1] == 29 and log[-1][2] in (499, 500)
@claim("projectiles.md types 0 and 1", "touch a type 22 plant by more than 10 with their box 40 further on; not the one passed last", 1)
def b_torch():
    from audit_fight import shot
    m = world(1); p = plant(m, 22, 3); s = shot(m, 0, 100); on = []
    for at in range(100, 500): m.put(s + 8, at); m.call(0x474C40, edi=s) & 255 and on.append(at)
    m.put(s + 8, (on or [300])[len(on) // 2]); m.put(s + 0x78, 3); again = m.call(0x474C40, edi=s) & 255; box = m.alloc(16); m.call(0x476C10, esi=s, ecx=box); wide = m.i32(box + 8); off = m.i32(box) - m.i32(s + 8); m.put(s + 0x78, -1); return f"plant in column 3 (box from {m.i32(p + 8) + 10}, {m.i32(p + 0x10) - 20} wide), shot's box {off} and {wide} wide: touched at x {span(on)}; after it was passed {again}", bool(on) and not again

# Sound and music
def bass(m, new=0, active=None):
    """BASS as stand-ins that write down what they are asked."""
    log = []; t = m.alloc(0x100); m.put(0x731D84, t); flag(m, t + 8, new)
    for i, (o, name, args) in enumerate(((0x3C, "stop", 1), (0x48, "volume", 4), (0x44, "halt", 1), (0x34, "option", 2), (0x24, "old option", 3), (0x5C, "active?", 1))):
        def act(x, n=name, k=args): v = [x.i32(x.esp + 4 + 4 * j) for j in range(k)]; n != "active?" and log.append((n, *v)); x.ret((active or {}).get(v[0], 0) if n == "active?" else 1, 4 * k)
        m.put(t + o, CODE + 8 * i); m.replace(CODE + 8 * i, act)
    return log
def music(m, *pieces):
    """The interface with its map built by hand: (module, stream, volume, change, highest, flag) by number from 0."""
    o, head, proxy = m.alloc(0x40), m.alloc(0x48), m.alloc(8); nodes = [m.alloc(0x48) for _ in pieces]; m.put(proxy, o + 4); m.put(o + 4, proxy); m.put(o + 4 + 0x18, head, len(nodes)); flag(m, head + 0x41, 1); m.put(o + 0x24, 0)
    for i, (n, (a, b, v, c, top, f)) in enumerate(zip(nodes, pieces)):
        m.put(n, head, nodes[i - 1] if i else head, nodes[i + 1] if i + 1 < len(nodes) else head); flag(m, n + 0x40, 1); m.put(n + 0x10, i); m.put(n + 0x18, a, b); real(m, n + 0x20, v); real(m, n + 0x28, c); real(m, n + 0x30, top); flag(m, n + 0x38, f)
    m.put(head, nodes[0], nodes[0], nodes[-1]); return o, lambda i: (round(f64(m, nodes[i] + 0x20), 4), round(f64(m, nodes[i] + 0x28), 4), round(f64(m, nodes[i] + 0x30), 4), byte(m, nodes[i] + 0x38))
@claim("framework_sound.md 0x62ce80, 0x62cf20", "stop one and all; the volume is set to 0, the change per update stays")
def s_stop():
    m = machine(); log = bass(m); o, show = music(m, (11, 0, .5, .1, 1, 0), (0, 12, .5, .1, 1, 0), (13, 0, .5, .1, 1, 0)); m.call(0x62CE80, 1, ecx=o); one = [show(i)[:2] for i in range(3)]; a = list(log); log.clear(); m.call(0x62CF20, ecx=o); every = [show(i)[:2] for i in range(3)]
    return f"volume .5 and change .1 before; stop number 1: (volume, change) {one}, asked {a}; all: {every}, asked {log}", one[1] == (0, .1) and all(v == (0, .1) for v in every)
@claim("framework_sound.md 0x62da40", "each update volume and step; at the top the change ends, at 0 too, then it stops if so asked")
def s_step():
    m = machine(); log = bass(m); o, show = music(m, (11, 0, .5, .2, .8, 0), (12, 0, .3, -.2, 1, 1), (13, 0, .3, -.2, 1, 0)); rows = []
    for _ in range(3): m.call(0x62DA40, ecx=o); rows.append([show(i)[:2] for i in range(3)])
    stops = [x for x in log if x[0] == "stop"]; return f"(volume, change) after each update {rows}, stopped {stops}", rows[1] == [(.8, 0), (0, 0), (0, 0)] == rows[2] and rows[0] == [(.7, .2), (.1, -.2), (.1, -.2)] and stops == [("stop", 12)]
@claim("framework_sound.md 0x62d5e0, 0x62d670", "softer by a step, one or all; of a silent piece the first leaves the change alone, both write the stop flag")
def s_silent():
    out = []
    for all_ in (0, 1):
        m = machine(); bass(m); o, show = music(m, (11, 0, 0, .3, 1, 0), (12, 0, .5, .3, 1, 0))
        if all_: m.call(0x62D670, 1, *halves(.1), ecx=o)
        else: [m.call(0x62D5E0, i, 1, *halves(.1), ecx=o) for i in (0, 1)]
        out.append([(show(i)[1], show(i)[3]) for i in (0, 1)])
    return f"(change, stop flag), .3 and 0 before, of a silent and a sounding piece: by one {out[0]}, all {out[1]}", out == [[(.3, 1), (-.1, 1)], [(-.1, 1), (-.1, 1)]]
@claim("framework_sound.md 0x62d1f0, 0x62d2c0", "halt all that play; go on with all that are halted")
def s_halt():
    m = machine(); log = bass(m, active={11: 1, 12: 0, 13: 3, 14: 1}); o, _ = music(m, *((a, 0, .5, 0, 1, 0) for a in (11, 12, 13, 14))); on = []; m.replace(0x62C4C0, lambda x: (on.append(1), x.ret(1, 4))); m.call(0x62D1F0, ecx=o); a = [v[1] for v in log if v[0] == "halt"]; b = len(on); m.call(0x62D2C0, ecx=o)
    return f"11 and 14 play, 12 stopped, 13 halted: halted {a}, with {b} gone on; then gone on {len(on)}", a == [11, 14] and (b, len(on)) == (0, 1)
@claim("framework_sound.md 0x62d820", "highest volume of a piece; the present one is cut to it, not raised")
def s_top():
    m = machine(); bass(m); o, show = music(m, (11, 0, .9, 0, 1, 0), (12, 0, .3, 0, 1, 0)); [m.call(0x62D820, i, *halves(.6), ecx=o) for i in (0, 1)]; a = [show(i)[::2] for i in (0, 1)]; m.call(0x62D770, 1, *halves(.95), ecx=o); return f"highest .6: (volume, highest) {a}; volume .95 asked for: {show(1)[::2]}", a == [(.6, .6), (.3, .6)]
@claim("framework_sound.md 0x62d6f0", "volume of all 0 to 100, modules and streams alike; older BASS by another call")
def s_all(): out = []; [(m := machine(), log := bass(m, new), o := m.alloc(0x40), m.put(o + 0x24, 40), m.call(0x62D6F0, *halves(.85), ecx=o), out.append(list(log))) for new in (1, 0)]; return f"0.85 with the newer kind {out[0]}, with the older {out[1]}", sorted(out[0]) == [("option", 5, 85), ("option", 6, 85)] and len(out[1]) == 1 and out[1][0][0] == "old option"
@claim("framework_sound.md 0x628570", "free place: the given-up go at most once a second; else the first empty or played-out one; none free: none")
def s_place():
    m = machine(); o = m.alloc(0x3100); now = [5000]; swept = []; m.import_(0x6D508C, lambda x: x.ret(now[0])); m.replace(0x62AFE0, lambda x: (swept.append(now[0]), x.ret(0))); free = set(); t = m.alloc(0x40)
    for s, a in ((10, 0), (0, 4)): m.put(t + 4 * s, CODE + 8 * s); m.replace(CODE + 8 * s, lambda x, k=s, n=a: x.ret(int(x.ecx in free) if k == 10 else 0, n))
    v = [m.alloc(0x40) for _ in range(32)]; [m.put(i, t) for i in v]; m.put(o + 0x3008, *v); got = []
    for step, more in ((0, ()), (900, (v[9],)), (100, (v[4],)), (1, ())): now[0] += step; free.update(more); got.append(m.call(0x628570, ecx=o)); m.put(o + 0x3008, *v)
    return f"32 taken, asked at 5000, 5900 (9 done), 6000 (4 done too), 6001: {got}; swept at {swept}", got == [-1, 9, 4, 4] and swept == [5000, 6001]
@claim("framework_sound.md volumes", "while muted 0 is handed on, the number is kept; muted twice must be ended twice; never below 0")
def s_mute():
    m = machine(); a = m.alloc(0x900); heard = []; t = m.alloc(0x200); m.put(a, t); m.put(t + 0xF0, 0x5E0AB0, 0x5E0B40)
    for i, (at, slot) in enumerate(((0x3A8, 17), (0x514, 5))): o, k = m.alloc(8), m.alloc(0x80); m.put(a + at, o); m.put(o, k); m.put(k + 4 * slot, CODE + 8 * i); m.replace(CODE + 8 * i, lambda x, n=i: (heard.append((n, f64(x, x.esp + 4))), x.ret(0, 8)))
    real(m, a + 0xD0, .7); real(m, a + 0xD8, .4); out = []
    for f, *v in ((0x5E0980, 0), (0x5E0980, 1), (0x5E0AB0, *halves(.5)), (0x5E0A00, 1), (0x5E0A00, 0), (0x5E0A00, 0)): heard.clear(); m.call(f, *v, ecx=a); out.append([x for _, x in heard] + [m.i32(a + 0x460)])
    return f"muted, muted, music .5, ended, ended, ended again: (music, sound, count) {out}; kept {f64(m, a + 0xD0)}", out == [[0, 0, 1], [0, 0, 2], [0, 2], [0, 0, 1], [.5, .4, 0], [.5, .4, 0]]
@claim("framework_sound.md 0x629f00, 0x62a010", "by name: the place that has it, else the highest free one; from the list the lowest free one", 1)
def s_name():
    m = machine(); o = m.alloc(0x3100); [m.put(o + 0x404 + 0x1C * i + 0x18, 15) for i in range(256)]; asked = []; m.put(o, table(m, {3: (2, lambda x: asked.append(x.arg(0)) or 1)}))
    for i in (0, 2, 255, 254): m.put(o + 4 + 4 * i, 1); m.write(o + 0x404 + 0x1C * i, m.read(string(m, f"n{i}"), 0x1C))
    a = [m.call(0x629F00, string(m, n), ecx=o) for n in ("n2", "new")]; b = m.call(0x62A010, ecx=o); return f"0, 2, 254, 255 taken: known name {a[0]}, new name {a[1]} (loaded into {asked}), lowest free {b}", a == [2, 253] and b == 1

# Program
@claim("framework_app.md Messages", "stored unless the newest is a timer (timer), one waits (colours, display change), or after a close", 1)
def a_list():
    m = machine(); app = m.alloc(0x900); m.put(0x731CDC, app); t = m.alloc(0x400); m.put(app, t); m.put(app, table(m, {i: (n, 0) for i, n in ((0x188 // 4, 5), (86, 3), (87, 0), (97, 0))}))
    m.import_(0x6D5348, lambda x: x.ret(app, 8)); m.import_(0x6D5394, lambda x: x.ret(0, 8)); m.import_(0x6D52D8, lambda x: x.ret(0, 8)); m.import_(0x6D532C, lambda x: x.ret(0, 16))
    head = m.alloc(0x20); proxy = m.alloc(8); m.put(proxy, app + 0x380); out = {}
    for name, seq in (("timer timer", (0x113, 0x113)), ("timer move timer", (0x113, 0x200, 0x113)), ("colours move colours", (0x15, 0x200, 0x15)), ("colours display", (0x15, 0x7E)), ("close move key", (0x10, 0x200, 0x101))):
        m.put(app + 0x380, proxy); m.put(app + 0x394, head, 0); m.put(head, head, head); n = []
        for msg in seq:
            m.call(0x5D78C0, 1, msg, 0, 0); n.append(m.i32(app + 0x398))
        out[name] = n
    return f"entries after each: {out}", out == {"timer timer": [1, 1], "timer move timer": [1, 2, 3], "colours move colours": [1, 2, 2], "colours display": [1, 1], "close move key": [1, 1, 1]}
@claim("framework_app.md Recording", "waiting times in 4 bits, longer ones filled with empty commands")
def a_times():
    m = machine(); a = m.alloc(0x900); out = {}; bits = []; m.replace(0x63C5B0, lambda x: (bits.append((x.arg(0), x.arg(1))), x.ret(0, 8)))
    for n in (0, 15, 16, 40): bits.clear(); m.put(a + 0x4E4, 1000 + n); m.put(a + 0x5F0, 1000); m.put(a + 0x5FC, 0); m.call(0x5D88D0, ecx=a); out[n] = (list(bits), m.i32(a + 0x5FC), m.i32(a + 0x5F0) - 1000)
    return f"wait: (value, bits), commands, time written {out}", all(sum(v for v, b in w if b == 4) == n for n, (w, _, _) in out.items()) and [c for _, c, _ in out.values()] == [1, 1, 2, 3]

# Widgets and input
@claim("framework_input.md Any widget", "click number 3 middle, below 0 right, else left with that many clicks")
def w_click():
    m = machine(); w, t = m.alloc(0x100), m.alloc(0x200); got = []; m.put(w, t); m.put(t + 0xD4, CODE); m.replace(CODE, lambda x: (got.append((x.i32(x.esp + 12), x.i32(x.esp + 16))), x.ret(0, 16))); [m.call(0x550A80, 5, 6, n, ecx=w) for n in (1, 2, 3, -1, -2)]
    return f"1, 2, 3, -1, -2 become (button, clicks) {got}", got == [(0, 1), (0, 2), (2, 1), (1, 1), (1, 2)]
def table(m, args):
    """Our own table: {slot: (arguments, result or action)}"""
    t = m.alloc(0x400)
    for s, (n, f) in args.items(): at = m.alloc(16); m.put(t + 4 * s, at); m.replace(at, lambda x, n=n, f=f: x.ret(f(x) if callable(f) else f, 4 * n))
    return t
@claim("framework_input.md Wheel", "a list goes 5 lines per event, whatever the strength")
def w_wheel():
    m = machine(); a, s = m.alloc(0x200), m.alloc(0x200); got = []; m.put(a + 0xAC, s); m.put(s, table(m, {0x124 // 4: (2, lambda x: got.append(f64(x, x.esp + 4)) or 0)})); real(m, s + 0xB8, 20.0); [m.call(0x555AC0, n, ecx=a) for n in (1, 3, 120, -1, -7, 0)]
    return f"at line 20, by 1, 3, 120, -1, -7, 0: {got}", got == [15, 15, 15, 25, 25]
@claim("framework_input.md Drawing 0x5564b0", "the cursor blinks every 41 updates, with the focus only")
def w_blink():
    from input_rules import Edit
    out = []
    for focus in (1, 0):
        e = Edit("AB"); m = e.m; flag(m, e.e + 0x67, focus); m.put(e.e + 0x10C, 0)
        marks = []
        for n in range(1, 130):
            c = m.i32(e.e + 0x10C); m.call(0x556D50, ecx=e.e); m.i32(e.e + 0x10C) < c and marks.append(n)
        out.append(marks)
    return f"changes at updates {out[0]}, without focus {out[1]}", out == [[41, 82, 123], []]
@claim("framework_input.md 0x554750", "page of the bar = (height - 8) / line height, at least 1")
def w_page():
    m = machine(); out = {}; a = m.alloc(0x200); s, f = m.alloc(0x200), m.alloc(8); m.put(a + 0xA8, f); m.put(f, table(m, {4: (0, 10)})); m.put(a, table(m, {17: (0, 0), 19: (0, 0)})); m.put(a + 0xAC, s); real(m, s, 0)
    m.put(s, table(m, {i: (n, 0) for i, n in ((0x120 // 4, 2), (0x124 // 4, 2), (0x44 // 4, 0))}))
    for h in (108, 113, 28, 19, 18, 10): m.put(a + 0x48, 100, h); m.put(a + 0x114, 10); m.put(a + 0x48, 0, 0); m.call(0x554750, 0, 0, 100, h, ecx=a); out[h] = f64(m, a + 0xF0)
    return f"lines of 10; page by height {out}", all(abs(v - max(1, (h - 8) / 10)) < 1e-9 or v == max(1, (h - 8) // 10) for h, v in out.items())
@claim("framework_input.md 0x5ce5b0", "a dialog gets half the screen's width and stands a fifth of the height down")
def w_place():
    out = []
    for wide in (0, 300):
        m = machine(); app, d, g = m.alloc(0x900), m.alloc(0x200), m.alloc(0x100); got = []; note = lambda x: got.append(tuple(x.i32(x.esp + 4 + 4 * i) for i in range(4))) or 0
        m.put(app, table(m, {0x134 // 4: (1, 0), 0x140 // 4: (0, 0)})); m.put(d, table(m, {0x124 // 4: (1, lambda x: x.i32(x.esp + 4) // 2), 0xA0 // 4: (4, note), 0x128 // 4: (0, 0)})); m.put(g, table(m, {3: (1, 0)})); m.put(app + 0x320, g); m.put(app + 0xC0, 800, 600); m.put(d + 0x48, wide)
        m.replace(0x5E2540, lambda x: x.ret(0, 8)); m.replace(0x61BAB0, lambda x: x.ret(0, 12)); m.replace(0x54ED90, lambda x: x.ret(0, 8))
        m.call(0x5CE5B0, 7, d, ecx=app)
        out.append(got)
    return f"800 x 600, height asked for half the width: placed at {out[0]}; one that has a width already: {out[1]}", out == [[(200, 120, 400, 200)], []]
@claim("framework_widgets.md 0x54d1e0, 0x54bf10, 0x54c410", "place is the sum over the parents; which of two is met first in the tree")
def w_tree():
    w = Widgets(); m = w.m; a = w.make("a", 10, 20); b = w.make("b", 3, 4, parent=a); c = w.make("c", 100, 1, parent=b); d = w.make("d", 5, 5); r = m.alloc(8); m.call(0x54D1E0, r, ecx=c); p = m.alloc(8)
    def below(x, y): f = m.alloc(4); return m.call(0x54C410, x, y, f, ecx=w.mgr) & 255
    got = [below(b, d), below(d, b), below(c, d), below(a, c), below(c, a)]; kids = [m.call(0x54BF10, x, ecx=w.mgr) & 255 for x in (a, b)]; return f"c in b in a at {(m.i32(r), m.i32(r + 4))}; b before d {got[0]}, d before b {got[1]}, c before d {got[2]}, a before c {got[3]}, c before a {got[4]}; child of the manager: a {kids[0]}, b {kids[1]}", got[:3] == [1, 0, 1] and kids == [1, 0] and (m.i32(r), m.i32(r + 4)) == (113, 25)
@claim("framework_widgets.md Marking", "a child marks its parent, then the visible siblings in front that overlap it", 1)
def w_mark():
    w = Widgets(); m = w.m; g = w.mgr; r = {n: w.make(n, *v) for n, *v in (("back", 0, 0, 50, 50), ("me", 20, 20, 20, 20), ("over", 30, 30, 20, 20), ("far", 200, 200, 10, 10), ("hidden", 25, 25, 20, 20))}; kid = w.make("kid", 2, 2, 5, 5, parent=r["me"]); flag(m, r["hidden"] + 0x64, 0); out = []
    for t in ("me", "kid"):
        every = {**r, "kid": kid, "manager": g}; [flag(m, a + 0x3C, 0) for a in every.values()]; m.call(0x54D8F0, every[t], ecx=r["me"] if t == "kid" else g); out.append(sorted(n for n, a in every.items() if byte(m, a + 0x3C)))
    return f"marked by me: {out[0]}; by its child: {out[1]}", out == [["manager", "me", "over"], ["kid", "manager", "me", "over"]]

@claim("framework_input.md Button", "told on press, on release only while still over it, and each update while held over it; a check box changes on press", 1)
def w_button():
    m = machine(); b, g, l = m.alloc(0x200), m.alloc(0x220), m.alloc(8); got = []; app = m.alloc(0x900); m.put(0x731CDC, app); m.put(l, table(m, {0: (1, lambda x: got.append("press") or 0), 1: (2, lambda x: got.append("press") or 0), 2: (1, lambda x: got.append("release") or 0), 3: (1, lambda x: got.append("held") or 0)})); m.put(b, table(m, {17: (0, 0)})); m.put(b + 0x20, g); flag(m, g + 0x9C, 1); m.put(b + 0x11C, l); out = {}
    m.put(l + 4, 0); m.call(0x55A9C0, 1, 1, 0, 1, ecx=b); out["press"] = got[:]
    for down, over in ((1, 1), (1, 0), (0, 1)): got.clear(); flag(m, b + 0x68, down); flag(m, b + 0x69, over); m.call(0x55AAA0, ecx=b); m.call(0x55AAA0, ecx=b); out[f"two updates, down {down} over {over}"] = got[:]
    for over in (1, 0): got.clear(); flag(m, b + 0x69, over); m.call(0x55AA20, 1, 1, 0, 1, ecx=b); out[f"release, over {over}"] = got[:]
    c = m.alloc(0x200); m.put(c, table(m, {17: (0, 0)})); v = []; [(m.call(0x559A00, 1, 1, 0, 1, ecx=c), v.append(byte(m, c + 0xA8))) for _ in range(2)]
    return f"{out}; box after two presses {v}", list(out.values()) == [["press"], ["held"] * 2, [], [], ["release"], []] and v == [1, 0]
@claim("framework_input.md 0x5ce300", "closing a dialog turns a result of -1 into 0, the undecided 0x7fffffff stays")
def w_undecided():
    out = {}
    for v in (0x7FFFFFFF, 0xFFFFFFFF, 1000):
        m = machine(); app, d = m.alloc(0x900), m.alloc(0x200); g = m.alloc(0x200); m.put(app, table(m, {i: (0, 0) for i in range(0x60)})); m.put(app + 0x320, g); m.put(d + 0x160, v); node, head, proxy = m.alloc(0x20), m.alloc(0x20), m.alloc(8)
        m.put(proxy, app + 0x324); m.put(app + 0x324, proxy); m.put(app + 0x324 + 0x18, head, 1); m.put(head, node, node, node); m.put(node, head, head, head, 7, d); m.write(head + 0x14, bytes((1, 1))); m.write(node + 0x14, bytes((1, 0)));
        m.replace(0x5F2990, lambda x: 1 / 0)  # the result is dealt with before this search; stop there
        try: m.call(0x5CE300, 7, ecx=app)
        except ZeroDivisionError: pass
        out[v] = m.u32(d + 0x160)
    return f"result before: after { {f'{k:#x}': f'{v:#x}' for k, v in out.items()} }", out == {0x7FFFFFFF: 0x7FFFFFFF, 0xFFFFFFFF: 0, 1000: 1000}

# Drawing and fonts
def canvas(size=20): from pixel_rules import Paper; q = Paper(); a = q.picture(size, size, [0] * size * size, True); g = q.m.alloc(0x100); q.m.call(0x59E760, a, ecx=g); return q, q.m, a, g
@claim("framework_drawing.md 0x5a03e0", "a cell by column and row; nothing if there is none")
def d_cell():
    q, m, _, g = canvas(); i = q.picture(12, 10, [0] * 120); m.put(i + 0x2C, 2, 3); got = []; m.replace(0x59F2C0, lambda x: (got.append(tuple(x.i32(x.u32(x.esp + 16) + 4 * k) for k in range(4))), x.ret(0, 16))); out = {}
    for c, r in ((0, 0), (2, 1), (3, 0), (0, 2), (-1, 0), (1, -1)): got.clear(); m.call(0x5A03E0, i, 5, 5, c, r, ecx=g); out[c, r] = got[0] if got else None
    return f"picture 12 x 10 of 3 columns and 2 rows, (column, row): part {out}", out == {(0, 0): (0, 0, 4, 5), (2, 1): (8, 5, 4, 5), (3, 0): None, (0, 2): None, (-1, 0): None, (1, -1): None}
@claim("framework_drawing.md 0x59fb10, 0x59fbe0", "sets the clip, kept inside the picture; the other makes it only smaller")
def d_clip():
    q, m, _, g = canvas(100); clip = lambda: tuple(m.i32(g + 0x20 + 4 * i) for i in range(4)); out = []; m.put(g + 8, 10.0, 20.0)
    for f, *v in ((0x59FB10, 5, 5, 200, 30), (0x59FBE0, 10, 0, 20, 200), (0x59FBE0, 0, 0, 90, 90), (0x59FB10, 0, 0, 50, 50)): m.call(f, *v, ecx=g); out.append(clip())
    return f"canvas shifted by 10, 20, picture 100 x 100: set 5 5 200 30 {out[0]}, smaller 10 0 20 200 {out[1]}, smaller 0 0 90 90 {out[2]}, set 0 0 50 50 {out[3]}", out == [(15, 25, 85, 30), (20, 25, 20, 30), (20, 25, 20, 30), (10, 20, 50, 50)]
@claim("framework_drawing.md 0x59f560", "a mirrored part that reaches past the picture to the right or below is not drawn")
def d_past():
    q, m, _, g = canvas(); i = q.picture(10, 10, [0] * 100); t = m.alloc(0x100); m.write(t, m.read(m.u32(m.u32(g + 4)), 0x100)); got = []; m.put(m.u32(g + 4), t); at = m.alloc(16); m.put(t + 60, at); m.replace(at, lambda x: (got.append(1), x.ret(0, 24))); out = {}
    for v in ((0, 0, 10, 10), (5, 0, 5, 10), (5, 0, 6, 5), (0, 5, 5, 6)): got.clear(); m.call(0x59F560, i, 0, 0, q.ints(*v), 1, ecx=g); out[v] = len(got)
    return f"drawn, by part of a picture 10 x 10: {out}", list(out.values()) == [1, 1, 0, 0]
@claim("framework_containers.md 0x5bd0d0", "common part of two rectangles of doubles, all 0 if there is none")
def d_common():
    m = machine(); out = []; rect = lambda *v: (a := m.alloc(32), [real(m, a + 8 * i, x) for i, x in enumerate(v)])[0]
    for a, b in (((0, 0, 10, 10), (5, 6, 10, 2.5)), ((0, 0, 10, 10), (20, 0, 5, 5)), ((0, 0, 10, 10), (0, 30, 5, 5)), ((0, 0, 10, 10), (10, 0, 5, 5))): o = m.alloc(32); m.call(0x5BD0D0, o, rect(*b), ecx=rect(*a)); out.append(tuple(f64(m, o + 8 * i) for i in range(4)))
    return f"overlapping, beside, below, touching: {out}", out[0] == (5, 6, 5, 2.5) and out[1] == out[2] == (0, 0, 0, 0)
FONT = """CreateLayer One; LayerSetImage One 'x'; LayerSetCharWidths One ('A','B') (10, 9); LayerSetImageMap One ('A','B') ((0,0,6,8),(6,0,9,8)); LayerSetSpacing One 3; LayerSetKerningPairs One ('AB') (-2);
CreateLayer Two; LayerSetImage Two 'x'; LayerSetCharWidths Two ('A','B') (30, 31); LayerSetImageMap Two ('A','B') ((0,0,6,8),(6,0,9,8)); LayerPointRange Two %s; LayerSetPointSize Two 20; LayerSetPointSize One 20; SetDefaultPointSize 20;"""
def font(text): from pixel_rules import Fonts; f = Fonts(); f.size = (32, 32); a = f.load(text.encode()); return f, f.q.m, a
@claim("framework_fonts.md Step of a letter", "width, after another letter also spacing and pair correction; with a scale each part is rounded, the spacing is not scaled", 1)
def f_step():
    f, m, a = font(FONT % "90 99"); w = lambda c, p=0: m.call(0x5A9460, ord(c), ord(p) if p else 0, ecx=a, limit=0); one = [w("A"), w("B"), w("B", "A"), w("A", "B")]; m.call(0x5AA320, *halves(1.5), ecx=a); two = [w("A"), w("B"), w("B", "A"), w("A", "B")]
    return f"widths 10 and 9, spacing 3, AB -2: A, B, B after A, A after B {one}; at scale 1.5 {two}", one == [10, 9, 10, 13] and two == [15, 14, 14, 18]
@claim("framework_fonts.md Layers in use", "chosen by the point size at the next use: only layers whose range holds it")
def f_range():
    out = {}
    for lim in ("10 20", "10 -1"):
        f, m, a = font(FONT % lim); v = []
        for size in (9, 10, 20, 21, 500): m.call(0x5AA300, size, ecx=a); v.append(m.call(0x5A9460, 65, 0, ecx=a, limit=0) * 20 / size)
        out[lim] = [round(x) for x in v]
    return f"width of A per size at 9, 10, 20, 21, 500 (10 with the first layer only, 30 with both): {out}", all(abs(x - y) <= 1 for k, w in (("10 20", [10, 30, 30, 10, 10]), ("10 -1", [10, 30, 30, 30, 30])) for x, y in zip(out[k], w))
@claim("framework_fonts.md Colours", "four shares from 0 to 1, or one number; five are taken, three end the program, no number shows the box")
def f_colour():
    out = {}
    for v in ("(0.5, 1, 0, 1)", "0x80402010", "(0.5, 1, 0, 1, 1)", "'q'", "(0.5, 1, 0)"):
        try: f, m, a = font((FONT % "90 99") + f"LayerSetColorMult One {v};"); out[v] = "taken" if byte(m, m.u32(a + 0x14) + 0x88) and not f.errors else "message"
        except RuntimeError as e: out[v] = "the library's check for a wrong place in a list ends the program" if "0x6a05be" in str(e) else str(e)
    return f"{out}", list(out.values())[:4] == ["taken"] * 3 + ["message"] and "ends the program" in list(out.values())[4]

# Files of the list
KINDS = {0x632340: "tga", 0x636770: "jpg", 0x632590: "gif", 0x636CD0: "jp2", 0x6320F0: "png"}
def looked(name, alpha=0):
    m = machine(); got = []
    for a in KINDS: m.replace(a, lambda x: (got.append(told(x, x.arg(0))), x.ret(0)))
    flag(m, 0x722447, 1); m.call(0x6370E0, string(m, name), alpha, limit=0); return got
@claim("resources.md How a picture is found", "without an ending tga, jpg, gif, jp2, j2k, png; with one only that kind; then _name, then name_", 1)
def r_order():
    a, b, c = looked("dir\\pic"), looked("dir\\pic.png"), looked("dir\\pic", 1); ends = [".tga", ".jpg", ".gif", ".jp2", ".j2k", ".png"]
    return f"no ending: {[x[7:] for x in a]}; .png: {b}; with alpha: {[x for x in c if x.endswith('.png')]}", a == ["dir\\pic" + e for e in ends] and b == ["dir\\pic.png"] and c == [n + e for n in ("dir\\pic", "dir\\_pic", "dir\\pic_") for e in ends]
@claim("resources.md Pictures outside the list", "the list first, then four folders, cutting off the letters of the start without comparing them", 1)
def r_other():
    out = {}
    for name in ("IMAGE_REANIM_AB", "XXXXXXYYYYYYYZ", "IMAGE_AB", "ABC"):
        m = machine(); app = m.alloc(0x900); m.put(0x731CDC, app); got = []; m.put(app, table(m, {0x10C // 4: (4, lambda x: got.append(told(x, x.arg(1))) or (x.put(x.arg(0), 0, 0), x.arg(0))[1])})); m.replace(0x60E570, lambda x: (got.append("list"), x.put(x.arg(0), 0, 0), x.ret(x.arg(0), 8)))
        t = string(m, name); v = [m.u32(t + 4 * i) for i in range(7)]; r = m.alloc(4); m.call(0x4481C0, r, *v, limit=0); out[name] = got
    return f"asked for: {out}", out == {"IMAGE_REANIM_AB": ["list", "REANIM_AB", "particles\\REANIM_AB", "reanim\\AB", "images\\AB"], "XXXXXXYYYYYYYZ": ["list", "YYYYYYYZ", "particles\\YYYYYYYZ", "reanim\\Z", "images\\Z"], "IMAGE_AB": ["list", "AB", "particles\\AB"], "ABC": ["list"]}
@claim("resources.md Sounds", "cached copy, then wav, mp3 if switched on, ogg, au", 1)
def r_sound():
    out = {}
    for name, mp3 in (("sounds\\a", 0), ("sounds\\a", 1), ("c:\\a", 0)):
        m = machine(); o = m.alloc(0x3200); m.put(o, table(m, {4: (1, 0)})); m.put(o + 0x3094, 1); flag(m, o + 0x3098, mp3); m.put(o + 0x404 + 0x18, 15); got = []
        for a, e in ((0x628740, ""), (0x628CB0, ""), (0x628FB0, ""), (0x629280, "")): m.replace(a, lambda x: (got.append(told(x, x.arg(1))), x.ret(0, 8)))
        m.replace(0x62AA20, lambda x: x.ret(0, 8)); m.replace(0x606B90, lambda x: x.ret(0)); m.replace(0x605490, lambda x: (x.write(x.arg(0), x.read(string(x, "D\\"), 0x1C)), x.ret(x.arg(0)))); m.call(0x629840, 0, string(m, name), ecx=o, limit=0); out[name, mp3] = got
    return f"(name, mp3 on): {out}", out["sounds\\a", 0] == ["D\\cached\\sounds\\a.wav", "sounds\\a.wav", "sounds\\a.ogg", "sounds\\a.au"] and out["sounds\\a", 1][2] == "sounds\\a.mp3" and out["c:\\a", 0] == ["c:\\a.wav", "c:\\a.ogg", "c:\\a.au"]

# Animation
def tracks(m, *rows):
    """A definition of our own from (name, [frames of x, y, skews, scales, f, alpha])."""
    d, t = m.alloc(16), m.alloc(12 * len(rows)); n = len(rows[0][1])
    for i, (name, frames) in enumerate(rows):
        at = m.alloc(0x2C * n); [m.put(at + 0x2C * k, *map(float, f), 0, 0, m.text("")) for k, f in enumerate(frames)]; m.put(t + 12 * i, m.text(name), at, n)
    r_, rec = m.alloc(0xA0), m.alloc(0x60 * len(rows)); m.put(d, t, len(rows), 12.0, 0); m.put(r_ + 8, 12.0, d, 2); m.put(r_ + 0x18, 0, n); m.put(r_ + 0x58, rec); m.put(r_ + 0x94, -1.0, -1); return r_, rec
def poses(*x, f=0): return [(v, 0, 0, 0, 1, 1, f, 1) for v in x]
@claim("animation.md Track by name", "upper and lower case are the same; a name that does not exist gives track 0")
def n_name(): m = machine(); a, _ = tracks(m, ("one", poses(0, 0)), ("Two", poses(0, 0)), ("three", poses(0, 0))); v = [m.call(0x47AFA0, m.text(n), ebx=a) for n in ("tWO", "three", "four")]; w = [m.call(0x47B340, m.text(n), ebx=a) & 255 for n in ("tWO", "four")]; return f"tWO {v[0]}, three {v[1]}, four {v[2]}; asked if there: {w}", v == [1, 2, 0] and w == [1, 0]
@claim("animation.md Play a part", "place 0 or 0.9999999 when running backwards, count 0, rate only if not 0; 0x47b300 leaves rate, loop kind and count", 1)
def n_start():
    m = machine(); out = []; mark = [(0, 0, 0, 0, 1, 1, f, 1) for f in (-1, 0, 0, -1)]; a, _ = tracks(m, ("part", mark), ("body", poses(1, 2, 3, 4)))
    for rate, now in ((0.0, 12.0), (24.0, 12.0), (-10.0, 12.0), (0.0, -8.0)): m.put(a + 4, .5, now); m.put(a + 0x5C, 7); m.put(a + 0x10, 2); m.call(0x47BC70, m.text("part"), 3, rate, esi=a, eax=0); out.append((round(m.f32(a + 4), 8), m.f32(a + 8), m.i32(a + 0x10), m.i32(a + 0x5C), m.i32(a + 0x18), m.i32(a + 0x1C)))
    for now in (12.0, -8.0): m.put(a + 4, .5, now); m.put(a + 0x5C, 7); m.put(a + 0x10, 2); m.call(0x47B300, m.text("part"), ecx=a); out.append((round(m.f32(a + 4), 8), m.f32(a + 8), m.i32(a + 0x10), m.i32(a + 0x5C), m.i32(a + 0x18), m.i32(a + 0x1C)))
    return f"(place, rate, loop kind, count, first, frames): {out}", out == [(0, 12, 3, 0, 1, 2), (0, 24, 3, 0, 1, 2), (.99999988, -10, 3, 0, 1, 2), (.99999988, -8, 3, 0, 1, 2), (0, 12, 2, 7, 1, 2), (.99999988, -8, 2, 7, 1, 2)]
@claim("animation.md Feet", "change of x of _ground between the two frames x 0.01 x rate")
def n_feet():
    m = machine(); a, _ = tracks(m, ("body", poses(0, 0, 0)), ("_ground", poses(0, 5, 25))); out = []
    for at, rate in ((.1, 12.0), (.6, 12.0), (.6, 30.0)): m.put(a + 4, at, rate); m.call(0x47B970, eax=a); out.append(round(st0(m), 4))
    return f"steps 5 and 20 at rate 12, 20 at rate 30: {out}", out == [.6, 2.4, 6.0]
@claim("animation.md Change of part", "the present pose of each visible track is kept; hidden ones begin without mixing")
def n_keep():
    m = machine(); a, rec = tracks(m, ("seen", poses(10, 20)), ("hidden", poses(30, 40, f=-1))); m.put(a + 4, .5); m.put(a + 0x10, 3); m.call(0x47B390, a, 20); v = [(m.i32(rec + 0x60 * i), m.i32(rec + 0x60 * i + 4), m.f32(rec + 0x60 * i + 8)) for i in (0, 1)]
    return f"halfway from 10 to 20, 20 updates: seen (left, total, kept x) {v[0]}, hidden {v[1]}", v == [(20, 20, 15.0), (0, 0, 0.0)]
@claim("animation.md Attachments", "sixteen places, not checked when one is added; dead ones are taken out, an empty attachment is gone", 2)
def n_places():
    from world import World
    m = World(); h = m.alloc(4); counts = []
    for i in range(18): m.call(0x407050, 0, 0x7770001 + i, 1.0, 2.0, ebx=h); a = m.u32(m.u32(m.u32(0x731C48) + 12)) + (m.u32(h) & 0xFFFF) * 0x30C; counts.append(m.i32(a + 0x300))
    m.put(a + 0x300, 3); m.call(0x405FB0, ecx=a); return f"count after 14 to 18 added: {counts[13:]}; three dead ones, one update: count {m.i32(a + 0x300)}, gone {byte(m, a + 0x304)}", counts[14:16] == [15, 16] and counts[16] != 16 and (m.i32(a + 0x300), byte(m, a + 0x304)) == (0, 1)

@claim("animation.md Attachments", "keeps its own colour (0x2d) is asked by 0x4063c0 but not by 0x4062b0", 2)
def n_colour():
    from animation_rules import hung
    out = {}
    for f in (0x4063C0, 0x4062B0):
        m = plain(); a, _ = hung(m, [[0, 0, 0, 0, 1, 1, 0, 1]]); h = m.alloc(4); m.call(0x407050, 2, m.u32(a + 0x9C), 0.0, 0.0, ebx=h); t = m.u32(m.u32(m.u32(0x731C48) + 12)) + (m.u32(h) & 0xFFFF) * 0x30C; c = m.alloc(16); m.put(c, 1, 2, 3, 4); v = []
        for own in (1, 0): flag(m, t + 0x2D, own); m.put(a + 0x48, 9, 9, 9, 9); m.call(f, *((c, 0, c, 0, c, 0) if f == 0x4063C0 else (c,))[:5 if f == 0x4063C0 else 1], ecx=t); v.append([m.i32(a + 0x48 + 4 * i) for i in range(4)])
        out[f"{f:#x}"] = v
    return f"colour 1 2 3 4 given to an animation of colour 9, with the switch and without: {out}", out == {"0x4063c0": [[9] * 4, [1, 2, 3, 4]], "0x4062b0": [[1, 2, 3, 4]] * 2}

# Particles
def emitter(m, kind=1, flags=0, **fields):
    """An emitter of our own at 100, 200; fields by offset: a number, or keys."""
    d, text, sy, e = m.alloc(0x200), m.text(""), m.alloc(0x2C), m.alloc(0xB0)
    for k, v in fields.items(): keys = v if isinstance(v, list) else [(0, v, v, 1, 1)]; m.put(d + int(k[1:], 16), m.u32(track(m, keys)), len(keys))
    m.put(d + 0xC, 1); m.put(d + 0x14, flags, kind); m.put(d + 0x1C, text, text); m.put(sy + 8, m.u32(m.effects)); m.put(e, d, sy); m.put(e + 0x1C, 100.0, 200.0); m.put(e + 0x28, 0, 100); m.put(e + 0x3C, *[1.0] * 6); return e
def born(m, e, i=0, n=1): p = m.call(0x5248E0, i, n, ecx=e) & 0xFFFFFFFF; return p, [round(m.f32(p + o), 3) for o in (0x20, 0x24, 0x18, 0x1C)]
def plain():
    from world import World
    return World()
@claim("particles.md LaunchAngle, LaunchSpeed", "speed x 0.01; 0 is down, 90 right; not given or a single 0: any direction", 2)
def p_angle():
    m = plain(); one = {a: born(m, emitter(m, x9C=300, xA4=a))[1][2:] for a in (90, 180, 270)}; two = born(m, emitter(m, x9C=300, xA4=[(0, 0, 0, 1, 1), (1, 0, 0, 1, 1)]))[1][2:]; free = [born(m, emitter(m, x9C=300, **more))[1][2:] for more in ({}, {"xA4": 0}) for _ in range(60)]; sides = [{(x > 0, y > 0) for x, y in free[k:k + 60]} for k in (0, 60)]; size = {round(math.hypot(x, y), 1) for x, y in free}
    return f"speed 300: 90, 180, 270 give {one}, two keys of 0 {two}; none given and a single 0 reach {len(sides[0])} and {len(sides[1])} of four quarters, length {sorted(size)}", one == {90: [3, 0], 180: [0, -3], 270: [-3, 0]} and two == [0, 3] and list(map(len, sides)) == [4, 4] and size == {3.0}
@claim("particles.md EmitterSkewX, SkewY", "x + y x SkewX and y + x x SkewY, both from the place before", 1)
def p_skew():
    m = plain(); v = (lambda p: [round(m.f32(p + o), 2) for o in (0x20, 0x24)])(born(m, emitter(m, x94=50, x6C=10, x74=20, x7C=.5, x84=.1))[0]); return f"box place 10, 20 with SkewX 0.5 and SkewY 0.1, emitter at 100, 200: {v}; with the new x it would be 120, 222, with the old one 120, 221", v == [120, 221]
@claim("particles.md SpawnRate, limits", "per second x 0.01, the rest carried on; fills up to MinActive, stops at MaxActive, for good at MaxLaunched; -1 no limit", 2)
def p_rate():
    out = {}
    for name, f in (("rate 50", dict(x34=50, x3C=-1, x44=-1)), ("rate 250", dict(x34=250, x3C=-1, x44=-1)), ("min 5", dict(x34=0, x3C=5, x44=-1)), ("max 3", dict(x34=100, x3C=-1, x44=3)), ("launched 4", dict(x34=100, x3C=-1, x44=-1, x4C=4))):
        m = plain(); e = emitter(m, x94=500, x9C=100, **f); v = []
        for _ in range(8): m.call(0x5258E0, eax=e); v.append(m.i32(e + 0x10))
        out[name] = v
    return f"alive after each of 8 updates: {out}", list(out.values()) == [[0, 1, 1, 2, 2, 3, 3, 4], [2, 5, 7, 10, 12, 15, 17, 20], [5] * 8, [1, 2, 3, 3, 3, 3, 3, 3], [1, 2, 3, 4, 4, 4, 4, 4]]
@claim("particles.md MaxLaunched", "no limit only if not given; a written -1 launches nothing")
def p_none():
    out = {}
    for name, more in (("not given", {}), ("written as -1", {"x4C": -1})):
        m = plain(); e = emitter(m, x94=500, x9C=100, x34=100, x3C=-1, x44=-1, **more); [m.call(0x5258E0, eax=e) for _ in range(8)]; out[name] = m.i32(e + 0x10)
    return f"rate 100, alive after 8 updates, MinActive and MaxActive written as -1, MaxLaunched {out}", out == {"not given": 8, "written as -1": 0}
@claim("particles.md DieIfOverloaded", "ends the whole system when a pool holds more than 900; nothing is made if the pool of systems is full", 2)
def p_over():
    out = {}
    for name, flags, at, n in (("901 particles", 0x80, 0x48, 901), ("900 particles", 0x80, 0x48, 900), ("901 emitters", 0x80, 0x2C, 901), ("901, no flag", 0, 0x48, 901), ("1,024 systems", 0, 0x10, 1024)):
        m = plain(); fx = m.u32(m.effects); e = emitter(m, flags=flags, x94=50, x9C=100, x34=100, x3C=-1, x44=-1); d = m.u32(e); kinds = m.alloc(16); m.put(kinds, d, 1); m.put(0x731C9C, kinds); keep = m.i32(fx + at); m.put(fx + at, n)
        try: s = m.call(0x5271E0, 5.0, 6.0, 0, 0, esi=fx) & 0xFFFFFFFF; out[name] = ("none" if not s else "ended" if byte(m, s + 0x1C) else "runs")
        finally: m.put(fx + at, keep)
    return f"{out}", list(out.values()) == ["ended", "runs", "ended", "runs", "none"]
@claim("particles.md ParticleDuration", "life by the field, at least 1", 1)
def p_life():
    m = plain(); v = {k: m.i32(born(m, emitter(m, x94=k, x9C=1))[0] + 4) for k in (50, 1, .2)}; ages = {m.i32(born(m, emitter(m, flags=0x40, x94=50, x9C=1))[0] + 8) for _ in range(300)}; return f"life by field {v}; with the flag for a random start age (one update done): {span(ages)}", v == {50: 50, 1: 1, .2: 1} and within(ages, 1, 50)

def run(i):
    start = time.time()
    try: text, good = CLAIMS[i][3](); return i, text, ("read again" if CLAIMS[i][4] else "agrees") if good else "DIFFERS", time.time() - start
    except Exception as e: import traceback; return i, f"not run: {type(e).__name__} {str(e)[:160]} at line {traceback.extract_tb(e.__traceback__)[1].lineno}", "?", time.time() - start

if __name__ == "__main__":
    wanted = [i for i, c in enumerate(CLAIMS) if not sys.argv[1:] or any(a in c[3].__name__ for a in sys.argv[1:] if a != "--time")] or list(range(len(CLAIMS)))
    with ProcessPoolExecutor(4) as pool: done = {r[0]: r for r in pool.map(run, sorted(wanted, key=lambda i: -CLAIMS[i][2]))}
    for i in wanted: note, text, _, f, _ = CLAIMS[i]; _, got, verdict, took = done[i]; print(f"{note}: {text} | {got} | {verdict}" + (f" [{f.__name__} {took:.1f} s]" if "--time" in sys.argv else ""))
    print(f"{len(wanted)} claims, " + ", ".join(f"{sum(done[i][2] == v for i in wanted)} {w}" for v, w in (("agrees", "agree"), ("read again", "read again"), ("DIFFERS", "differ"))))
