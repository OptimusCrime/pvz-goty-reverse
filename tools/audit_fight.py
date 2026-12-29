#!/usr/bin/env python3
"""Audit of claims about zombies, plants, shots and puzzles that the notes had only from reading the code: each is run in the emulator against what the note says.

  python tools/audit_fight.py [part of a name ...]

One line a claim: note, claim, what was measured, and "agrees" or "DIFFERS". The expected result stands in the code beside the measurement.
A claim that differs is meant against the note as it was when the audit was made; the last line counts them.
"""
import sys, time
from collections import Counter
from concurrent.futures import ProcessPoolExecutor
from more_rules import floats, items, runs
from zombie_rules import byte, place, x
TAKE, CANEAT, INFRONT, CRUSH, BURN, MOW = 0x5462A0, 0x542F30, 0x5431F0, 0x543820, 0x547660, 0x5472C0
CLAIMS = []
def claim(note, text, weight=1): return lambda f: CLAIMS.append((note, text, weight, f)) or f
def world(level=9, mode=0, seed=1, begin=False):
    from world import World
    m = World(level=level, mode=mode, random=seed); begin and m.begin(); m.put(m.board + 0x55B4, 1 << 30); m.challenge = m.u32(m.board + 0x178); return m
def flag(m, a, v): m.write(a, bytes([v]))
def drop(m, *records):
    for z in records: flag(m, z + 0xEC, 1)
    m.call(0x41F690, esi=m.board)
def hurt(m, z, n, flags=0): m.call(TAKE, n, ecx=z, eax=flags)
def zombie(m, kind, at, row=2, **more):
    z = m.add_zombie(kind, row); place(m, z, at)
    for k, v in more.items(): (flag if k[0] == "b" else m.put)(*((m, z + int(k[1:], 16), v) if k[0] == "b" else (z + int(k[1:], 16), v)))
    return z
def plant(m, kind, column=3, row=2, awake=True): p = m.add_plant(column, row, kind); awake and flag(m, p + 0x143, 0); return p
def shot(m, kind, at, row=2, way=0, bits=0x7F, y=None): s = m.call(0x410BA0, at, 90 + 100 * row if y is None else y, 400000, row, kind, eax=m.board) & 0xFFFFFFFF; m.put(s + 0x58, way); m.put(s + 0x74, bits); return s
def gone(m, z): return byte(m, z + 0xEC)
def edible(m, z, p, how=0): return m.call(CANEAT, p, how, ecx=z) & 255
def health(m, z): return [m.i32(z + o) for o in (0xDC, 0xD0, 0xC8)]
ALL = [k for k in range(34) if k != 25]

# zombies.md
@claim("zombies.md States (head)", "level 25: all health is a quarter")
def quarter(_=0):
    a, b = world(9), world(25); bad = []
    for k in (0, 2, 4, 5, 6, 7, 12, 17, 19, 21, 23): u, v = health(a, a.add_zombie(k, 2)), health(b, b.add_zombie(k, 2)); bad += [(k, u, v)] if v != [n // 4 for n in u] else []
    return f"shield, head item and own of 11 types, not a quarter: {bad or 'none'}", not bad
@claim("zombies.md States (head)", "mode 23: all have 200")
def aquarium(_=0): m = world(1, 23); h = {k: m.i32(m.add_zombie(k, 2) + 0xC8) for k in (0, 11, 12, 23)}; return f"own health by type {h}", set(h.values()) == {200}
@claim("zombies.md States (head)", "only the first of the four of type 13 has the 300 of the sled; type 24 has 270, 70 only in the zombie puzzles")
def starts(_=0):
    m = world(9); m.add_zombie(13, 2); sled = [m.i32(z + 0xD0) for z in m.zombies() if m.i32(z + 0x24) == 13]; a = m.i32(m.add_zombie(24, 2) + 0xC8); m = world(1, 61); b = m.i32(m.add_zombie(24, 2) + 0xC8)
    return f"sled {sled}, type 24 {a} and {b}", (sorted(sled), a, b) == ([0, 0, 0, 300], 270, 70)
@claim("zombies.md Losing parts", "the arm goes below two thirds, the head below one third (type 0: at 179 and 89)")
def parts(_=0):
    m = world(); z = zombie(m, 0, 500); arm = head = None
    while head is None:
        hurt(m, z, 1); h = m.i32(z + 0xC8); arm = h if arm is None and not byte(m, z + 0xBB) else arm; head = h if not byte(m, z + 0xBA) else None
    return f"arm at {arm}, head at {head}", (arm, head) == (179, 89)
def losing(share, field, cases):
    out = []
    for name, kind, more in cases:
        m = world(); z = zombie(m, kind, 500, **more); m.put(z + 0xC8, int(m.i32(z + 0xCC) * share)); m.call(0x53EE70, eax=z, ebx=0); out += [name] if not byte(m, z + field) else []
    return out
@claim("zombie_life.md Losing things, arm", "no arm lost while the hands hold door or paper; in water, leaping, bouncing and under water it is", 2)
def arms(_=0):
    cases = [("paper", 5, {}), ("door", 6, {}), ("ladder", 21, {}), ("type 0 on land", 0, {}), ("type 0 in water", 0, {"bbd": 1}), ("type 3 in its leap", 3, {"x28": 12}), ("type 18 bouncing", 18, {}), ("type 14 leaping", 14, {"x28": 54}), ("type 11 going under", 11, {"x28": 58}), ("type 11 under water", 11, {"x28": 59, "bbd": 1})]
    got = losing(.6, 0xBB, cases); return f"lost by: {', '.join(got)}", got == ["ladder", "type 0 on land", "type 0 in water", "type 3 in its leap", "type 18 bouncing", "type 11 under water"]
@claim("zombie_life.md Losing things, last paragraph", "flying, sled, 12, 20, 22, 23, 25, 32 lose no parts; 14 keeps its arm before it swims but can lose its head", 3)
def keeps(_=0):
    cases = [(k, k, {}) for k in ALL]; head = losing(.3, 0xBA, cases); swim = losing(.6, 0xBB, [(s, 14, {"x28": s}) for s in (51, 52, 53, 54, 55)]); keep = sorted(set(ALL) - set(head))
    return f"heads kept by {keep}, arm of type 14 lost in states {swim} of 51 to 55", keep == [12, 13, 16, 20, 22, 23, 32] and swim == [55]
@claim("zombies.md Losing parts", "types 12 and 22 lose health by themselves below 200 although they keep their head")
def bleed(_=0):
    out = {}
    for k in (12, 22, 0):
        for h in (200, 199): m = world(); z = zombie(m, k, 740); m.put(z + 0xC8, h); m.step(100); out[k, h] = m.i32(z + 0xC8) < h
    return f"(type, health) falling: {[k for k, v in out.items() if v]}", [k for k, v in out.items() if v] == [(12, 199), (22, 199)]
@claim("zombies.md Effects", "projectile type 6 ends slowdown and freezing, not on types 12 and 21 or behind a door")
def thaw(_=0):
    out = {}
    for k in (0, 6, 12, 21, 5): m = world(); z = zombie(m, k, 400, xac=500, xb4=300); m.call(0x476030, ecx=shot(m, 6, 440), eax=z); out[k] = (m.i32(z + 0xAC), m.i32(z + 0xB4))
    return "slowed and frozen left by type " + ", ".join(f"{k}: {v[0]} {v[1]}" for k, v in out.items()), all(v == ((500, 300) if k in (6, 12, 21) else (0, 0)) for k, v in out.items())
@claim("zombies.md Rectangles", "a plant is hit in x 10 to 70 of its square (8, 9, 24 shifted by 3 or 4), 23 to 90, 30 in 0 to 100, 47 in 0 to 140")
def boxes(_=0):
    m = world(); r = m.alloc(16); by = {}
    for k in range(53): p = m.add_plant(3, 2, k); m.call(0x46E460, eax=r, ecx=p); a, w = m.i32(r) - 280, m.i32(r + 8); by.setdefault((a, a + w), []).append(k); flag(m, p + 0x141, 1); m.call(0x41F690, esi=m.board)
    return "; ".join(f"{a} to {b}: {runs(v)}" for (a, b), v in sorted(by.items(), key=lambda t: -len(t[1]))), (by.get((10, 90)), by.get((0, 100)), by.get((0, 140))) == ([23], [30], [47]) and len(by) == 7
@claim("zombies.md Rectangles", "an overlap of 20 pixels lets a zombie bite (type 0 against a plant in column 3: x 240 to 310)")
def overlap(_=0):
    m = world(); p = plant(m, 3); z = zombie(m, 0, 0); ok = []
    for at in range(200, 360): place(m, z, at); ok += [at] if m.call(INFRONT, z, 0) else []
    return f"bites from x {runs(ok)}", runs(ok) == "240-310"
@claim("zombies.md Getting through", "in the zombie puzzles they are only removed")
def through(_=0): m = world(1, 61, begin=True); z = zombie(m, 0, -101); m.lost = 0; m.call(0x53FC60, esi=z); return f"removed {gone(m, z)}, level lost {m.lost}", (gone(m, z), m.lost) == (1, 0)

# zombie_life.md
@claim("zombie_life.md One update, 3", "the countdown 0x68 stands still while frozen or held, and runs while slowed")
def stands(_=0):
    out = []
    for f in (0xB4, 0xB0, 0xAC): m = world(); z = zombie(m, 15, 600); m.put(z + 0x68, 1000); m.put(z + f, 3000); m.step(50); out.append(1000 - m.i32(z + 0x68))
    return f"in 50 updates frozen {out[0]}, held {out[1]}, slowed {out[2]}", out == [0, 0, 50]
@claim("zombie_life.md One update, 4", "0x74 fades it away and removes it at 0")
def fade(_=0): m = world(); z = zombie(m, 0, 600, x74=5); m.step(4); a = gone(m, z); m.step(); b = gone(m, z) or z not in m.zombies(); return f"set to 5: gone after 4 updates {a}, after 5 {int(b)}", (a, b) == (0, True)
@claim("zombie_life.md Height 4, 5", "up to 30 and down from it on raised ground")
def raised(_=0):
    out = []
    for kind, how, start in ((0, 4, 0.0), (0, 5, 30.0), (18, 4, 0.0)):
        m = world(); z = zombie(m, kind, 600, x64=how); floats(m, z + 0x84, start); n = 0
        while m.i32(z + 0x64) == how and n < 60: m.call(0x53DF90, ecx=z); n += 1
        out.append((n, m.f32(z + 0x84)))
    return f"(updates, height at the end) up {out[0]}, down {out[1]}, type 18 {out[2]}", out[:2] == [(30, 30.0), (30, 0.0)]
@claim("zombie_life.md Height 7", "falls back 1 per update, type 3 in state 11 twice as fast")
def falls(_=0):
    out = []
    for kind, state in ((0, 0), (3, 13), (3, 11)): m = world(); z = zombie(m, kind, 600, x64=7, x28=state); floats(m, z + 0x84, 60.0); m.step(20); out.append(60 - m.f32(z + 0x84))
    return f"in 20 updates type 0 {out[0]:.0f}, type 3 in 13 {out[1]:.0f}, in 11 {out[2]:.0f}", [round(v) for v in out] == [20, 20, 40]
@claim("zombie_life.md Height 6", "a ladder is climbed 0.8 per update to 90, to 120 on raised ground")
def ladder(_=0):
    out = []
    for high in (0, 1):
        m = world(); plant(m, 3); m.call(0x40C420, 3, eax=m.board, edi=2); z = zombie(m, 0, 285, x64=6, bbe=high); floats(m, z + 0x34, 0.6); floats(m, z + 0x84, 30.0 * high); n = 0
        while m.i32(z + 0x64) == 6 and n < 300: place(m, z, 285); m.call(0x53F9F0, esi=z); n += 1
        out.append((n, round(m.f32(z + 0x84), 1)))
    return f"(updates, height) {out[0]} and {out[1]}", [round(h) for _, h in out] == [90, 120] and out[0][0] in (113, 114)
@claim("zombie_life.md Water", "goes in when x + 75 and x + 45 are both water, not past x 680; with ice on the pool it freezes instead")
def water(_=0):
    m = world(22); inside = []
    for at in range(-60, 740):
        z = m.add_zombie(0, 2); place(m, z, at); m.call(0x5442F0, z); inside += [at] if m.i32(z + 0x64) == 1 else []; drop(m, z)
    z = m.add_zombie(0, 2); place(m, z, 600); m.put(m.board + 0x5630, 200); m.call(0x5442F0, z); ice = (m.i32(z + 0x64), m.i32(z + 0xB4))
    return f"goes in at x {runs(inside)}; with ice for 200: height kind {ice[0]}, frozen {ice[1]}", inside and inside[-1] == 679 and ice == (0, 200) and len(inside) == inside[-1] - inside[0] + 1
@claim("zombie_life.md Walking", "drifts by at most 1 per update to the height of its row")
def drift(_=0):
    out = []
    for off in (30.0, -30.0, 0.5): m = world(); z = zombie(m, 0, 600); m.step(); y = m.f32(z + 0x30); floats(m, z + 0x30, y + off); m.step(); out.append(round(m.f32(z + 0x30) - y - off, 2))
    return f"moved from 30 below {out[0]}, 30 above {out[1]}, 0.5 below {out[2]}", out == [-1, 1, -0.5]
@claim("zombie_life.md Walking", "those that walk to the right are removed past x 850")
def right(_=0):
    m = world(); out = []
    for at, side in ((850, 1), (851, 1), (851, 0)): z = zombie(m, 0, at, bb8=side); m.call(0x53FC60, esi=z); out.append(gone(m, z))
    return f"charmed at 850 {out[0]}, at 851 {out[1]}, ordinary at 851 {out[2]}", out == [0, 1, 0]
@claim("zombie_life.md Eating", "type 0 does not eat 19, 21 and 46 on the ground, a jumping 17; 21 and 46 are eaten on water or in a pot", 2)
def eats(_=0):
    m = world(); z = zombie(m, 0, 290); no = []
    for k in range(53): p = plant(m, k); no += [] if edible(m, z, p) else [k]; m.call(0x46DE50, p); m.call(0x41F690, esi=m.board)
    p = plant(m, 17); jump = [s for s in range(8) if (m.put(p + 0x3C, s), edible(m, z, p))[1] == 0]; m.call(0x46DE50, p); m.call(0x41F690, esi=m.board); plant(m, 33); pot = [k for k in (21, 46) if edible(m, z, plant(m, k))]
    m = world(22); z = zombie(m, 0, 290, bbd=1); plant(m, 16); wet = [k for k in (21, 46) if edible(m, z, plant(m, k))]; return f"not eaten {no}, 17 in states {jump}, eaten in a pot {pot}, on water {wet}", (no, jump, pot, wet) == ([19, 21, 46], [5, 6, 7], [21, 46], [21, 46])
@claim("zombie_life.md Eating", "in bowling levels no plant is eaten, and charmed ones eat none", 2)
def bowling(_=0):
    m = world(1, 17); z = zombie(m, 0, 290); eaten = [k for k in (0, 3, 49, 50, 4) if edible(m, z, plant(m, k))]; m = world(); p = plant(m, 3); z = zombie(m, 0, 290, bb8=1); m.step(100); return f"mode 17 eaten {eaten}; charmed: health of the plant {m.i32(p + 0x40)}, eating {byte(m, z + 0x51)}", (eaten, m.i32(p + 0x40), byte(m, z + 0x51)) == ([], 4000, 0)
@claim("zombie_life.md Eating", "type 12 does not flatten 2, 17, 20, 21, 27, 46 and awake 14 and 15", 2)
def flatten(_=0):
    out = {}
    for kind in (12, 22):
        for awake in (1, 0):
            m = world(); z = zombie(m, kind, 290); stay = []
            for k in range(53):
                p = plant(m, k, awake=False); flag(m, p + 0x143, 1 - awake); m.call(CRUSH, z); stay += [] if byte(m, p + 0x142) or byte(m, p + 0x141) or k == 19 else [k]; m.call(0x46DE50, p); m.call(0x41F690, esi=m.board)
            out[kind, awake] = stay
    return f"left standing by 12: awake {out[12, 1]}, asleep {out[12, 0]}; by 22: awake {out[22, 1]}", out[12, 1] == [2, 14, 15, 17, 20, 21, 27, 46] and out[12, 0] == [2, 17, 20, 21, 27, 46]
@claim("zombie_life.md Eating", "types 23 and 32 flatten 21, while 46 only loses health (50)", 5)
def smash(_=0):
    out = []
    for kind, k in ((23, 21), (23, 46), (32, 21), (32, 46)): m = world(); z = zombie(m, kind, 300); p = plant(m, k); m.step(180); out.append((byte(m, p + 0x142), m.i32(p + 0x40)))
    return f"(flat, health) of 21 and 46 under 23 {out[:2]}, under 32 {out[2:]}", [a for a, _ in out] == [1, 0, 1, 0] and out[1][1] == out[3][1] == 400
@claim("zombie_life.md Eating", "on one square the order is pumpkin, plant, then what they stand on")
def order(_=0):
    out = []
    for level, base in ((22, 16), (42, 33)):
        m = world(level); [plant(m, k) for k in (base, 0, 30)]; z = zombie(m, 0, 290, bbd=int(base == 16)); got = []
        for _ in range(3): p = m.call(INFRONT, z, 0) & 0xFFFFFFFF; got += [m.i32(p + 0x24)] if p else []; p and (m.call(0x46DE50, p), m.call(0x41F690, esi=m.board))
        out.append(got)
    return f"eaten in the order {out[0]} on water, {out[1]} in a pot", out == [[30, 0, 16], [30, 0, 33]]
@claim("zombie_life.md Eating", "a turned one counts as gone for the level's end")
def counted(_=0): m = world(); z = zombie(m, 0, 500); zombie(m, 0, 600); a = m.call(0x40C050, ebx=m.board); m.call(0x5444E0, esi=z); b = m.call(0x40C050, ebx=m.board); return f"counted {a}, after one is turned {b}", (a, b) == (2, 1)
@claim("zombie_life.md Eating", "type 21 puts its ladder on plants 3, 23 and 30 and bites the others", 6)
def lays(_=0):
    out = {}
    for k in (3, 23, 30, 0, 36, 49):
        m = world(); p = plant(m, k); z = zombie(m, 21, 330); n = 0
        while not items(m, 3) and not byte(m, z + 0x51) and n < 300: m.step(); n += 1
        out[k] = "ladder" if items(m, 3) else "bites" if byte(m, z + 0x51) else "neither"
    return str(out), out == {3: "ladder", 23: "ladder", 30: "ladder", 0: "bites", 36: "bites", 49: "bites"}
@claim("zombie_life.md Eating", "one ladder per square; the others, except type 17, climb it", 4)
def climbs(_=0):
    out = {}
    for k in (0, 21, 7, 17, 4):
        m = world(); p = plant(m, 3); m.call(0x40C420, 3, eax=m.board, edi=2); z = zombie(m, k, 260 if k == 17 else 315, **({"x28": 37} if k == 17 else {})); n = 0
        while m.i32(z + 0x64) != 6 and m.i32(p + 0x40) == 4000 and n < 400: m.step(); n += 1
        out[k] = "climbs" if m.i32(z + 0x64) == 6 else "bites" if m.i32(p + 0x40) < 4000 else "neither"
        if k == 21: out["ladders"] = len(items(m, 3))
    return str(out), out == {0: "climbs", 21: "climbs", "ladders": 1, 7: "climbs", 17: "bites", 4: "climbs"}
@claim("zombie_life.md The jumpers", "a leap over a ladder's square becomes climbing; in bowling levels type 3 jumps straight down", 3)
def leap(_=0):
    m = world(); plant(m, 3); m.call(0x40C420, 3, eax=m.board, edi=2); z = zombie(m, 3, 400); n = 0; states = set()
    while m.i32(z + 0x64) != 6 and n < 400: m.step(); states.add(m.i32(z + 0x28)); n += 1
    speeds = []
    for mode in (0, 17): w = world(9 if not mode else 1, mode); plant(w, 3); y = zombie(w, 3, 370, x28=11); w.call(0x53A5C0, y); speeds.append((w.i32(y + 0x28), round(w.f32(y + 0x34), 2)))
    return f"height kind {m.i32(z + 0x64)} in states {sorted(states)}; (state, speed of the leap) on the lawn {speeds[0]}, in mode 17 {speeds[1]}", m.i32(z + 0x64) == 6 and 12 not in states and speeds[0][1] > 0 and speeds[1] == (12, 0.0)
@claim("zombie_life.md Ends, falls over", "14 only when it swims, 11 only in 60 to 62; else gone at once", 3)
def death(_=0):
    out = {}
    for kind, states in ((14, (51, 52, 53, 54, 55, 56)), (11, (57, 58, 59, 60, 61, 62))):
        for s in states: m = world(22); z = zombie(m, kind, 400, x28=s, bbd=int(s in (55, 59, 60, 61, 62))); hurt(m, z, 5000); out[kind, s] = not gone(m, z) and m.i32(z + 0x28) == 1
    a, b = [s for k, s in out if k == 14 and out[k, s]], [s for k, s in out if k == 11 and out[k, s]]; return f"falls over: 14 in states {a} of 51 to 56, 11 in {b} of 57 to 62", (a, b) == ([55], [60, 61, 62])
@claim("zombie_life.md Ends, burnt", "those that first stand black for 300: flying ones, without a head, 19, 20, 26 to 31, and 13 in its sled", 2)
def black(_=0):
    m = world(); got = []; times = set()
    for k in ALL + ["headless", "13 without its sled"]:
        z = zombie(m, k if isinstance(k, int) else 13 if k[0] == "1" else 0, 500); k == "headless" and flag(m, z + 0xBA, 0)
        if k == "13 without its sled": m.put(z + 0xF0, 0, 0, 0, 0); m.put(z + 0x28, 0); m.put(z + 0xC4, 0)
        if k == 17: m.put(z + 0x28, 38)
        m.call(BURN, ecx=z); s = m.i32(z + 0x28) == 2 and not gone(m, z); got += [k] if s else []; s and times.add(m.i32(z + 0x68)); drop(m, *m.zombies())
    return f"black: {got}, for {sorted(times)}", got == [13, 16, 19, 20, 26, 27, 28, 29, 30, 31, "headless"] and times == {300}
@claim("zombie_life.md Ends, mown", "in water, in a sled, in a leap, falling or rising they vanish, others are flattened, type 25 is not touched", 2)
def mown(_=0):
    out = {}
    for name, kind, more in (("in water", 0, {"bbd": 1}), ("in the sled", 13, {}), ("leap", 3, {"x28": 12}), ("falling", 0, {"x28": 1}), ("rising", 0, {"x28": 14}), ("dancer rising", 9, {"x28": 50}), ("18 bouncing", 18, {}), ("30", 30, {}), ("33", 33, {})):
        m = world(); z = zombie(m, kind, 500, **more); m.call(MOW, eax=z); out[name] = "vanishes" if gone(m, z) else "flat" if m.i32(z + 0x28) == 3 else "stays"
    m = world(50, begin=True); z = next(a for a in m.zombies() if m.i32(a + 0x24) == 25); m.call(MOW, eax=z); out["25"] = "vanishes" if gone(m, z) else "flat" if m.i32(z + 0x28) == 3 else "stays"
    return ", ".join(f"{k}: {v}" for k, v in out.items()), list(out.values()) == ["vanishes"] * 6 + ["flat"] * 3 + ["stays"]
@claim("zombie_life.md Type 20", "falls 8 per update; never takes a square with plant 11 or 47, prefers one with a plant", 2)
def bungee(_=0):
    seen = Counter(); m = world(12)
    for _ in range(40):
        plant(m, 0, 1, 1); plant(m, 11, 2, 1); plant(m, 47, 4, 1); z = m.add_zombie(20, 0); seen[m.i32(z + 0x80), m.i32(z + 0x1C)] += 1; h = m.f32(z + 0x84); m.step(20); fall = (h - m.f32(z + 0x84)) / 20; drop(m, *m.zombies()); [m.call(0x46DE50, p) for p in m.plants()]; m.call(0x41F690, esi=m.board)
    return f"height falls {fall:.1f} an update; 40 targets with plants 0, 11 and 47 on the lawn: {dict(seen)}", fall == 8 and not {(2, 1), (4, 1)} & set(seen) and seen[1, 1] >= 38
@claim("zombie_life.md Type 17", "rises to a height of 20 for 130 updates once x is 10")
def digger(_=0):
    m = world(12); z = zombie(m, 17, 40, x28=32); n = 0
    while m.i32(z + 0x28) == 32 and n < 400: m.step(); n += 1
    at = x(m, z); h = []; k = 0
    while m.i32(z + 0x28) == 33 and k < 300: m.step(); k += 1; h.append(m.f32(z + 0x84))
    return f"at x {at}, from {h[0]:.0f} to {max(h):.0f}, {k} updates, then state {m.i32(z + 0x28)} at {m.f32(z + 0x84):.0f}", at <= 10 and max(h) == 20 and k == 130
@claim("zombie_life.md Type 13", "where the ice ends the sled loses 6 health per update")
def sled(_=0):
    out = []
    for edge in (500, 800): m = world(27); z = zombie(m, 13, 600, x28=18); [m.put(m.board + 0x624 + 8, edge), m.put(m.board + 0x63C + 8, 3000)]; m.step(10); out.append(300 - m.i32(z + 0xD0))
    return f"in 10 updates with the ice from x 500 on {out[0]}, from 800 on {out[1]}", out == [0, 60]
@claim("zombie_life.md Type 22", "takes the leftmost plant of its row that is at least 100 left of it, never 21 and 46")
def catapult(_=0):
    m = world(); z = zombie(m, 22, 420); find = lambda: (lambda p: m.i32(p + 0x28) if p else None)(m.call(0x53A090, z) & 0xFFFFFFFF); plant(m, 0, 4); a = find(); place(m, z, 460); b = find(); plant(m, 0, 2); c = find(); plant(m, 21, 0); d = find(); plant(m, 46, 1); e = find()
    return f"plant 100 left of it (column 4) at x 419 / 460: {a} / {b}, with one in column 2: {c}, with type 21 in column 0: {d}, with 46 in column 1: {e}", (a, b, c, d, e) == (None, 4, 2, 2, 2)
@claim("zombie_life.md Graves", "risen ones start 200 deep and need 150 updates, in water 150 deep and 50")
def risen(_=0):
    out = []
    for level, kind in ((12, 0), (22, 0), (12, 5)):
        m = world(level); z = m.add_zombie(kind, 2); m.call(0x546760, 2, eax=5, ebx=z); h = m.f32(z + 0x84); n = 0
        while m.i32(z + 0x28) == 14 and n < 400: m.step(); n += 1
        out.append((round(h), n, m.i32(z + 0x28)))
    return f"(depth, updates, state after) on land {out[0]}, in water {out[1]}, type 5 {out[2]}", out == [(-200, 150, 0), (-150, 50, 0), (-200, 150, 29)]

@claim("zombie_life.md Type 8", "calls four of type 9: above, below, 100 left and right, only into rows that exist and have the same ground", 3)
def troupe(_=0):
    out = {}
    for level, row in ((9, 2), (9, 0), (22, 1), (22, 4)): m = world(level); z = zombie(m, 8, 500, row); m.put(z + 0x28, 41); m.call(0x53D160, esi=z); out[level, row] = sorted((m.i32(a + 0x1C) - row, round(x(m, a) - x(m, z))) for a in m.zombies() if m.i32(a + 0x24) == 9)
    return f"(row, x) from it by (level, row): {out}", out == {(9, 2): [(-1, 0), (0, -100), (0, 100), (1, 0)], (9, 0): [(0, -100), (0, 100), (1, 0)], (22, 1): [(-1, 0), (0, -100), (0, 100)], (22, 4): [(0, -100), (0, 100), (1, 0)]}

# plants.md, plant_life.md
@claim("plants.md type 6", "types 23, 25 and 32 are not eaten: 40 damage and free again after 105", 2)
def chomp(_=0):
    out = []
    for k in (23, 32): m = world(); p = plant(m, 6); z = zombie(m, k, 380, xb4=5000); h = m.i32(z + 0xC8); m.step(1); m.step(104); a = m.i32(p + 0x3C); m.step(1); out.append((h - m.i32(z + 0xC8), a, m.i32(p + 0x3C)))
    return f"(health lost, state after 105, after 106) {out}", all(v == (40, 12, 1) for v in out)
@claim("plants.md types 21, 46", "20 every 101; 46 hits twice", 2)
def spikes(_=0):
    out = {}
    for k in (21, 46):
        m = world(); plant(m, k); z = zombie(m, 0, 285, xb4=5000, xc8=5000); last = m.i32(z + 0xC8); seen = []
        for n in range(1, 330):
            m.step(); h = m.i32(z + 0xC8); last != h and seen.append((n, last - h)); last = h
        out[k] = seen
    return f"(update, health lost) 21: {out[21][:7]}; 46: {out[46][:7]}", {d for _, d in out[21]} == {20} and out[21][1][0] - out[21][0][0] == 101 and sum(d for _, d in out[46][:6]) == 2 * sum(d for _, d in out[21][:3])
@claim("plants.md type 22", "type 0 becomes 6, type 1 becomes 0, others stay; the same plant acts once on a shot")
def torch(_=0):
    out = {}
    for k in (0, 1, 2, 4, 6, 8, 7): m = world(); plant(m, 22); s = shot(m, k, 300); m.step(30); out[k] = m.i32(s + 0x5C)
    m = world(); plant(m, 22, 3); plant(m, 22, 5); s = shot(m, 1, 300); way = [1]
    for _ in range(90): m.step(); t = m.i32(s + 0x5C); way += [t] if t != way[-1] else []
    return f"{out}; type 1 past two of them: {way}", out == {0: 6, 1: 0, 2: 2, 4: 4, 6: 6, 8: 8, 7: 7} and way == [1, 0, 6]
@claim("plants.md States, bowling", "3 changes rows after a hit (28, 29), 49 is gone, 50 goes straight on", 3)
def rolling(_=0):
    out = {}
    for k in (3, 49, 50):
        m = world(1, 17); p = plant(m, k, 2, 2); y = m.i32(p + 0xC); z = zombie(m, 0, 300, xb4=5000); n = 0
        while not gone(m, z) and m.i32(z + 0x28) not in (1, 2, 3) and m.i32(z + 0xC8) == 270 and n < 200: m.step(); n += 1
        st, there = m.i32(p + 0x3C), not byte(m, p + 0x141); m.step(10); out[k] = f"{'state ' + str(st) if there else 'gone'}{f', {m.i32(p + 0xC) - y:+d} in 10' if there else ''}"
    return "; ".join(f"type {k} {v}" for k, v in out.items()), out[3][:8] in ("state 28", "state 29") and str(out[49]).startswith("gone") and out[50].startswith("state 0, +0")
@claim("plants.md type 13", "hides for its own and the two next rows; charmed and dying ones do not count", 2)
def shy(_=0):
    out = {}
    for name, row, more in (("own row", 2, {}), ("next", 1, {}), ("next below", 3, {}), ("two away", 0, {}), ("charmed", 2, {"bb8": 1}), ("dying", 2, {"x28": 1})): m = world(12); p = plant(m, 13); zombie(m, 0, 340, row, xb4=5000, **more); m.step(2); out[name] = m.i32(p + 0x3C) == 20
    return f"hides from {[k for k, v in out.items() if v]}", [k for k, v in out.items() if v] == ["own row", "next", "next below"]
@claim("plant_life.md Once and gone, 15", "every plant of its square goes, the hole stays 18,000 updates")
def hole(_=0): m = world(12); a = plant(m, 30); b = plant(m, 0, 4); p = plant(m, 15); m.call(0x46CAF0, p); g = items(m, 2); return f"pumpkin gone {byte(m, a + 0x141)}, next square {byte(m, b + 0x141)}, hole for {[m.i32(i + 0x18) for i in g]}", (byte(m, a + 0x141), byte(m, b + 0x141), [m.i32(i + 0x18) for i in g]) == (1, 0, [18000])
@claim("plant_life.md Once and gone, 14 and 20", "14 freezes the pool for 300; 20 takes the ladders of its row, warms slowed ones, ends the ice")
def cold(_=0):
    m = world(12); m.call(0x46CAF0, plant(m, 14)); a = m.i32(m.board + 0x5630); m = world(); plant(m, 3, 5); plant(m, 3, 5, 3); [m.call(0x40C420, 5, eax=m.board, edi=r) for r in (2, 3)]; z = zombie(m, 23, 700, xac=900, xb4=300); m.put(m.board + 0x63C + 8, 3000); m.put(m.board + 0x624 + 8, 400); m.call(0x46CAF0, plant(m, 20, 1))
    rows = [m.i32(i + 0x14) for i in items(m, 3)]; ice = m.i32(m.board + 0x63C + 8); return f"pool {a}; ladders left in rows {rows}, slowed {m.i32(z + 0xAC)}, frozen {m.i32(z + 0xB4)}, ice time {ice}", (a, rows, m.i32(z + 0xAC), m.i32(z + 0xB4)) == (300, [3], 0, 0) and ice <= 20
@claim("plant_life.md Flattened", "a type 17 lies flat only in state 0")
def squish(_=0):
    m = world(); flat = []
    for s in range(8): p = plant(m, 17); m.put(p + 0x3C, s); m.call(0x468F60, p); flat += [s] if byte(m, p + 0x142) else []; m.call(0x46DE50, p); m.call(0x41F690, esi=m.board)
    return f"type 17 flat in states {flat} of 0 to 7 (3 looks at its target, 4 jumps, 5 falls)", flat == [0]
@claim("records.md Plant 0x4c", "time until a flat plant is removed: 200 at the start, 500 when flattened")
def flattime(_=0):
    m = world(); p = plant(m, 0); a = m.i32(p + 0x4C); m.call(0x468F60, p); b = m.i32(p + 0x4C); return f"set to {a} at the start, {b} when flattened", (a, b) == (200, 500)
@claim("plant_life.md Upgrades", "40 on 7, 41 on 1, 42 on 10, 43 on 16, 44 on 39, 45 on 31, 46 on 21, 47 on 34 with another 34 to its right")
def upgrades(_=0):
    m = world(); fits = {}; ask = lambda up, p: m.call(0x469860, up, ecx=p) & 255
    for k in range(48): p = plant(m, k, 3); q = plant(m, 34, 4); fits.update({up: k for up in range(40, 48) if ask(up, p)}); m.call(0x46DE50, p); m.call(0x46DE50, q); m.call(0x41F690, esi=m.board)
    p = plant(m, 34, 3); alone = ask(47, p); plant(m, 34, 2); left = ask(47, p); return f"{fits}; 47 on a lone 34 {alone}, on one with a 34 to its left {left}", (fits, alone, left) == ({40: 7, 41: 1, 42: 10, 43: 16, 44: 39, 45: 31, 46: 21, 47: 34}, 0, 0)
@claim("plant_life.md Blinking", "every 400 to 799 updates, 1,000 to 1,999 for 3, 23, 49 and 50")
def blink(_=0):
    out = {}
    for k in (0, 3, 23, 49, 50, 30):  # a level each: every blink takes an animation, and the 1,024 places run out. 0x72F414, the picture of a badly damaged 23, is absent here and must not equal the one it has
        m = world(); m.put(0x72F414, 1); p = plant(m, k); v = [(m.call(0x46A650, esi=p), m.i32(p + 0xB0))[1] for _ in range(100)]; out[k] = (min(v), max(v))
    return f"100 draws each: {out}", all((1000 <= a and 1800 < b < 2000) if k in (3, 23, 49, 50) else (400 <= a and 700 < b < 800) for k, (a, b) in out.items())
@claim("plant_life.md Its place", "removing it also removes a ladder and the zombie a type 19 has caught")
def takes(_=0):
    m = world(22); p = plant(m, 19); z = zombie(m, 0, 290, bbd=1); m.put(p + 0x12C, m.u32(z + 0x164)); m.put(p + 0x3C, 34); m.call(0x46DE50, p); w = world(); q = plant(w, 3); w.call(0x40C420, 3, eax=w.board, edi=2); w.call(0x46DE50, q); return f"zombie gone {gone(m, z)}, ladders left {len(items(w, 3))}", (gone(m, z), len(items(w, 3))) == (1, 0)
@claim("plants.md type 38", "money goes on for 6,000 after the last wave has come; in one of ten cases type 2", 3)
def money(_=0):
    m = world(1); made = Counter(); m.replace(0x40FF90, lambda w: (made.update([w.arg(2)]), w.ret(0, 16))); p = plant(m, 38, 2, 2)
    for _ in range(3000): m.put(p + 0x58, 1); m.call(0x465D50, edi=p)
    share = made[2] / 3000; m.put(m.board + 0x5594, m.i32(m.board + 0x557C)); m.call(0x465D50, edi=p); a = m.i32(p + 0x3C), m.i32(p + 0x54); m.put(p + 0x54, 0); m.put(p + 0x58, 50); m.call(0x465D50, edi=p); return f"type 2 in {100 * share:.0f} % of 3,000; state and time {a}, timer after that {m.i32(p + 0x58)} (50 before)", abs(share - .1) < .02 and a[1] == 6000 and m.i32(p + 0x58) == 50
@claim("plant_life.md Shooting, 29", "speed 3.33: left, up, down, right up and right down at 30 degrees")
def star(_=0):
    m = world(12); p = plant(m, 29); m.call(0x465A60, esi=p); v = sorted((round(m.f32(s + 0x3C), 2), round(m.f32(s + 0x40), 2)) for s in m.projectiles()); return f"speeds (x, y) {v}", v == [(-3.33, 0.0), (0.0, -3.33), (0.0, 3.33), (2.88, -1.67), (2.88, 1.67)] or v == [(-3.33, 0.0), (0.0, -3.33), (0.0, 3.33), (2.88, -1.66), (2.88, 1.66)]
@claim("plant_life.md Shooting, 42 and 10", "42 hits at 126, 98, 70 and 42 of its count; 10 once", 3)
def gloom(_=0):
    out = {}
    for k in (42, 10):
        m = world(12); p = plant(m, k); z = zombie(m, 23, 360, xb4=5000); m.put(p + 0x58, 1); last = m.i32(z + 0xC8); seen = []
        for _ in range(230):
            c = m.i32(p + 0x90); m.step(); h = m.i32(z + 0xC8); last != h and seen.append((m.i32(p + 0x90), last - h)); last = h
        out[k] = seen
    return f"(count, health lost) 42: {out[42]}; 10: {out[10]}", [b for b, _ in out[42]][:4] == [126, 98, 70, 42] and len({b for b, _ in out[10]}) == 1
@claim("plant_life.md Shooting, 18", "rows that do not exist or are bare are left out")
def three(_=0):
    out = {}
    for level, row in ((2, 1), (9, 0), (9, 4), (9, 2)): m = world(level); p = plant(m, 18, 2, row); zombie(m, 23, 700, row); m.put(p + 0x58, 1); m.step(40); out[level, row] = sorted({m.i32(s + 0x1C) for s in m.projectiles()})
    return f"rows of the shots by (level, row): {out}", out == {(2, 1): [1, 2], (9, 0): [0, 1], (9, 4): [3, 4], (9, 2): [1, 2, 3]}

@claim("plant_life.md Its place", "raised ground: short-range plants reach only their own height, a zombie from below bites all the same", 2)
def heights(_=0):
    m = world(); m.put(m.board + 0x180 + 4 * (3 * 6 + 2), 4); p = plant(m, 3); z = zombie(m, 0, 330); n = 0; out = {}
    while m.i32(p + 0x40) == 4000 and n < 900: m.step(); n += 1
    bites = m.i32(p + 0x40) < 4000 and not byte(m, z + 0xBE); at = round(x(m, z)); m.call(0x46DE50, p); m.call(0x41F690, esi=m.board)
    for k in (10, 21): p = plant(m, k); place(m, z, 285 if k == 21 else 400); lost = []; [(flag(m, z + 0xBE, up), m.put(z + 0xC8, 270), m.call(0x465010, p, 0), lost.append(270 - m.i32(z + 0xC8))) for up in (0, 1)]; out[k] = lost; m.call(0x46DE50, p); m.call(0x41F690, esi=m.board)
    return f"a zombie walking up from below bites the plant above: {bites} at x {at}; damage to one below and one above by type 10 {out[10]}, by 21 {out[21]}", bites and all(v == [0, 20] for v in out.values())
def cob():
    m = world(9); p = plant(m, 47); m.put(p + 0x54, 0); n = 0
    while m.i32(p + 0x3C) != 37 and n < 300: m.step(); n += 1
    m.call(0x46D1F0, 400, 300, eax=p); seen = []; last = None; k = 0
    while k < 5000 and (last != 37 or k < 5): s = m.i32(p + 0x3C); seen += [(k, s, m.i32(p + 0x54))] if s != last else []; last = s; m.step(); k += 1
    return seen
@claim("plants.md type 47", "loaded again about 3,475 after firing", 9)
def reload(_=0): v = cob(); return f"(update, state, countdown) after firing: {v}", v[-1][1] == 37 and abs(v[-1][0] - 3475) < 15
@claim("plants.md States, 47", "empty for 3,000 after a shot", 9)
def empty(_=0): v = cob(); return f"(update, state, countdown) after firing: {v}", any(s == 35 and t in (2999, 3000) for _, s, t in v)
@claim("plants.md States, 26", "30 low, 31 rises for 125 when something flies in its row, 32 high, 33 comes down for 109", 2)
def cactus(_=0):
    m = world(); p = plant(m, 26); z = zombie(m, 16, 600, xb4=0); seen = []; last = None
    for n in range(700):
        s = m.i32(p + 0x3C); seen += [(n, s)] if s != last else []; last = s; n == 300 and drop(m, z); m.step()
    d = {s: seen[i + 1][0] - n for i, (n, s) in enumerate(seen[:-1])}; return f"(update, state) {seen}", [s for _, s in seen] == [30, 31, 32, 33, 30] and (d[31], d[33]) == (125, 109)
@claim("plants.md Timer", "at 0 it is set to the time between actions less random(15): 136 to 150 for type 0, 286 to 300 for 32", 2)
def timer(_=0):
    m = world(); out = {}
    for k in (0, 32, 42): p = plant(m, k); v = [(m.put(p + 0x58, 1), m.call(0x465BE0, eax=p), m.i32(p + 0x58))[2] for _ in range(300)]; out[k] = (min(v), max(v)); m.call(0x46DE50, p); m.call(0x41F690, esi=m.board)
    return f"{out}", out == {0: (136, 150), 32: (286, 300), 42: (186, 200)}

# projectiles.md
@claim("projectiles.md 0x4c", "67 below the top of its square; 15 more for type 7, 12 less on the slope of a roof")
def shadow(_=0):
    m = world(9); a, b = m.f32(shot(m, 0, 400) + 0x4C) - 280, m.f32(shot(m, 7, 400) + 0x4C) - 280; w = world(42); plain = [w.f32(shot(w, 0, 40 + 80 * c + 40) + 0x4C) for c in range(9)]; w.put(w.board + 0x5564, 0); flat = [w.f32(shot(w, 0, 40 + 80 * c + 40) + 0x4C) for c in range(9)]
    return f"row 2 (top at 280): type 0 {a:.0f}, type 7 {b:.0f}; roof, columns 0 to 8: {plain}", (a, b) == (67, 82) and plain[0] - plain[4] == 80 and plain[8] == plain[6]
def lob(kind, level):
    """First height (0x38) at which a falling shot older than 20 hits a zombie of type 23."""
    m = world(level); ok = []
    for h in range(-100, 41, 1):
        z = zombie(m, 23, 300, xb4=5000); s = shot(m, kind, 340, way=1, bits=0xD, y=m.i32(z + 0xC) + 60); m.put(s + 0x60, 30); floats(m, s + 0x3C, 0, 0, .01, 0); floats(m, s + 0x38, h); before = m.i32(z + 0xC8); m.call(0x4754A0, s); m.i32(z + 0xC8) < before and ok.append(h); flag(m, s + 0x50, 1); drop(m, z)
    return min(ok, default=None)
@claim("projectiles.md Ways of moving, 1", "low enough is 30 above the ground for types 2 and 10, 35 for 3 and 5, 32 for 12", 4)
def low(_=0): out = {k: lob(k, 9) for k in (2, 3, 5, 10, 12)}; return f"first height that hits {out}", all(-w - 1 <= out[k] <= -w + 1 for k, w in {2: 30, 3: 35, 5: 35, 10: 30, 12: 32}.items())
@claim("projectiles.md Ways of moving, 1", "40 lower in water rows, so 10 below the ground for type 2 and 5 for 3", 3)
def lowwater(_=0): out = {k: lob(k, 22) for k in (2, 3)}; return f"first height that hits in a water row {out} (negative is up)", all(v is not None and abs(v - w) <= 1 for v, w in zip(out.values(), (10, 5)))
@claim("projectiles.md Ways of moving, 0 to 8", "0: x + 3.33; 2: sideways speed less 3 %; 3: up 0.5 for 60; 4: to the left; 5: gone after 75; 6: x - 3.33; 8: x + 0.4", 2)
def ways(_=0):
    out = {}
    for w in (0, 2, 3, 4, 5, 6, 8):
        m = world(9); s = shot(m, 0, 400, way=w); w == 2 and floats(m, s + 0x40, 3.0); a = m.f32(s + 0x30), m.f32(s + 0x34); m.step(10); mid = m.f32(s + 0x30) - a[0], m.f32(s + 0x34) - a[1], m.f32(s + 0x40); n = 10
        while not byte(m, s + 0x50) and n < 100: m.step(); n += 1
        out[w] = (round(mid[0], 1), round(mid[1], 1), round(mid[2], 2), n, round(m.f32(s + 0x34) - a[1], 1))
    good = out[0][0] == 33.3 and out[2][2] == round(3 * .97 ** 10, 2) and out[3][:2] == (33.3, -5.0) and out[4][:2] == (-33.3, -5.0) and out[3][4] in (-30, -29.5) and out[5][3] in (75, 76) and out[6][0] == -33.3 and out[8][0] == 4.0
    return "way: (x in 10, y in 10, side speed, gone after or 100, y at the end) " + ", ".join(f"{k}: {v}" for k, v in out.items()), good
@claim("projectiles.md Ways of moving, end", "removed at x above 800 or wholly left of 0, type 7 also at y above 600 or below 40")
def edges(_=0):
    m = world(9); out = []
    for k, at, y in ((0, 800, 300), (0, 801, 300), (0, -39, 300), (0, -41, 300), (7, 300, 600), (7, 300, 601), (7, 300, 40), (7, 300, 39), (0, 300, 39)): s = shot(m, k, at, y=y, bits=0); m.call(0x474E90, s); out.append(byte(m, s + 0x50))
    return f"type 0 at x 800, 801, -39, -41: {out[:4]}, type 7 at y 600, 601, 40, 39: {out[4:8]}, type 0 at y 39: {out[8]}", out == [0, 1, 0, 1, 0, 1, 0, 1, 0]
@claim("projectiles.md Ways of moving, 9", "speed 2, turns more sharply the older it is, the row follows its position")
def homing(_=0):
    out = []
    for age in (10, 200):
        m = world(9); z = zombie(m, 23, 500, 0, xb4=5000); s = shot(m, 8, 200, 4, 9); m.put(s + 0x88, m.u32(z + 0x164)); m.put(s + 0x60, age); floats(m, s + 0x3C, 2.0, 0.0); rows = {m.i32(s + 0x1C)}; [(m.step(), rows.add(m.i32(s + 0x1C))) for _ in range(20)]; v = m.f32(s + 0x3C), m.f32(s + 0x40)
        for _ in range(400):
            if byte(m, s + 0x50): break
            m.step(); rows.add(m.i32(s + 0x1C))
        out.append((round((v[0] ** 2 + v[1] ** 2) ** .5, 2), round(-v[1], 2), sorted(rows)))
    return f"(speed, upward part after 20, rows passed) from age 10 {out[0]}, from 200 {out[1]}", out[0][0] == out[1][0] == 2 and out[1][1] > out[0][1] > 0 and all(o[2] == [0, 1, 2, 3, 4] for o in out)
@claim("projectiles.md type 6", "a third as splash in its own row only, none on types 12 and 22 and shields 1 and 3", 2)
def fire(_=0):
    out = {}
    for name, kind, row, at in (("own row", 23, 2, 400), ("next row", 23, 1, 400), ("type 12", 12, 2, 400), ("type 22", 22, 2, 400), ("door", 6, 2, 400), ("ladder", 21, 2, 400), ("paper", 5, 2, 400), ("bucket", 4, 2, 400)):
        m = world(); first = zombie(m, 23, 380, xb4=5000); z = zombie(m, kind, at, row, xb4=5000); a = sum(health(m, z)); s = shot(m, 6, 420); m.call(0x476030, ecx=s, eax=first); out[name] = a - sum(health(m, z))
    out["straight at a door"] = None; m = world(); z = zombie(m, 6, 400); a = health(m, z); m.call(0x476030, ecx=shot(m, 6, 440), eax=z); b = health(m, z); out["straight at a door"] = [p - q for p, q in zip(a, b)]
    return f"lost {out} (shield, head item, own for the last)", out == {"own row": 13, "next row": 0, "type 12": 0, "type 22": 0, "door": 0, "ladder": 0, "paper": 26, "bucket": 13, "straight at a door": [40, 0, 0]}
@claim("projectiles.md type 13", "passes plants 4, 8, 9, 16, 21, 46 and hits the others for 20")
def peas(_=0):
    m = world(); free = []; lost = set()
    for k in range(53):
        if k == 35: continue  # is only ever put on another plant, which is then the one hit
        p = plant(m, k); h = m.i32(p + 0x40); s = shot(m, 13, 290, way=6); m.call(0x474E90, s); d = h - m.i32(p + 0x40); free += [] if d else [k]; d and lost.add(d); flag(m, s + 0x50, 1); m.call(0x46DE50, p); m.call(0x41F690, esi=m.board)
    return f"passes {free}, the others lose {sorted(lost)}", (free, lost) == ([4, 8, 9, 16, 21, 46], {20})
@claim("projectiles.md What each type does", "1 slows but not through a shield; 3 hits shield and what is behind; 5 the same and slows; thrown ones pass the shield", 2)
def shields(_=0):
    out = {}
    for kind, way in ((0, 0), (0, 6), (1, 0), (3, 1), (5, 1), (2, 1), (0, 7)): m = world(); z = zombie(m, 6, 400); a = health(m, z); s = shot(m, kind, 440, way=way); way == 7 and floats(m, s + 0x3C, -3.33); m.call(0x476030, ecx=s, eax=z); b = health(m, z); out[f"{kind} way {way}"] = (a[0] - b[0], a[2] - b[2], m.i32(z + 0xAC))
    return f"(shield lost, own lost, slowed) on type 6: {out}", out == {"0 way 0": (20, 0, 0), "0 way 6": (0, 20, 0), "1 way 0": (20, 0, 0), "3 way 1": (80, 80, 0), "5 way 1": (80, 80, 1000), "2 way 1": (0, 40, 0), "0 way 7": (0, 20, 0)}
@claim("projectiles.md Which zombie", "of those in its row that it touches the one furthest left; type 25 counts in every row")
def which(_=0):
    m = world(); zs = [zombie(m, 0, at, row) for at, row in ((420, 2), (400, 2), (390, 1), (300, 2))]; s = shot(m, 0, 450); got = m.call(0x474D50, s) & 0xFFFFFFFF; a = zs.index(got) if got in zs else None; w = world(50, begin=True); b = next(z for z in w.zombies() if w.i32(z + 0x24) == 25); w.put(b + 0x28, 87); rows = []
    for r in range(5): t = shot(w, 0, 700, r); rows += [r] if (w.call(0x474D50, t) & 0xFFFFFFFF) == b else []
    return f"of x 420, 400, 390 in the next row, 300: number {a}; type 25 found from rows {rows}", a == 1 and rows == [0, 1, 2, 3, 4]
@claim("projectiles.md Types 0 and 1 at type 22", "flying straight they hit nothing while they touch a plant of type 22 (box 40 further on)")
def shaded(_=0):
    out = {}
    for kind, way in ((0, 0), (1, 0), (6, 0), (0, 6), (2, 0)):
        m = world(); plant(m, 22); zombie(m, 23, 280); no = []
        for at in range(250, 420, 5): s = shot(m, kind, at, way=way); no += [] if m.call(0x474D50, s) else [at]; flag(m, s + 0x50, 1)
        out[f"{kind} way {way}"] = [a for a in no if 260 <= a <= 370]
    return "x from 260 to 370 without a hit: " + "; ".join(f"{k}: {v[0]} to {v[-1]}" if v else f"{k}: none" for k, v in out.items()), bool(out["0 way 0"]) and out["0 way 0"] == out["1 way 0"] and not any(out[k] for k in ("6 way 0", "0 way 6", "2 way 0"))
@claim("projectiles.md Height", "types 0 and 7 do not hit while 0x4c is more than 90 below their y")
def high(_=0):
    out = {}
    for kind in (0, 7, 1, 8):
        for up in (90, 91): m = world(); z = zombie(m, 23, 400); s = shot(m, kind, 440); floats(m, s + 0x4C, m.f32(s + 0x34) + up); h = m.i32(z + 0xC8); m.call(0x474E90, s); out[kind, up] = m.i32(z + 0xC8) < h
    return f"(type, distance) that hit: {[k for k, v in out.items() if v]}", [k for k, v in out.items() if not v] == [(0, 91), (7, 91)]
@claim("projectiles.md Reaching the ground", "types 0, 1, 6, 8 and 11 at 28 above 0x4c, 7 at 23, 4 at 0x4c itself", 2)
def ground(_=0):
    m = world(); out = {}
    for kind in range(14):
        for up in range(60, -30, -1):
            s = shot(m, kind, 400); floats(m, s + 0x4C, m.f32(s + 0x34) + up); m.call(0x4750E0, esi=s); hit = byte(m, s + 0x50); flag(m, s + 0x50, 1)
            if hit: out[kind] = up; break
        m.call(0x41F690, esi=m.board)
    return f"distance at which it ends, by type: {out}", all(out.get(k) in (28, 27) for k in (0, 1, 6, 8, 11)) and out.get(7) in (23, 22) and out.get(4) in (0, -1) and set(out) == {0, 1, 4, 6, 7, 8, 11}

# records.md
@claim("records.md 0x50", "set for one new zombie in five", 2)
def fifth(_=0):
    m = world(); hits = 0
    for _ in range(600): z = m.add_zombie(0, 2); hits += byte(m, z + 0x50); drop(m, z)
    return f"{hits} of 600", 90 <= hits <= 150
@claim("records.md A full zombie pool", "nothing is returned when at most one free place is left", 2)
def full(_=0):
    m = world(); size = m.i32(m.board + 0xB0); n = len(m.zombies())
    while m.add_zombie(0, 2) and n < size + 5: n += 1
    return f"{size} places, {n} zombies made", n == size - 1
@claim("records.md Ids", "the counter goes up by one and returns to 1 after 0xFFFF")
def ids(_=0): m = world(); m.put(m.board + 0xA8 + 0x14, 0xFFFE); v = [hex(m.u32(m.add_zombie(0, 2) + 0x164) >> 16) for _ in range(3)]; return f"upper halves {v}", v == ["0xfffe", "0xffff", "0x1"]
@claim("records.md Damage", "order shield, head item, own; bit 0 skips the shield, bit 1 lets the full damage through; nothing in states 1, 2, 3 and 16", 2)
def damage(_=0):
    out = {}
    for name, more in (("shield 100", {"xd8": 1, "xdc": 100, "xe0": 100}), ("head item 50", {"xc4": 2, "xd0": 50, "xd4": 50})):
        for flags in range(4): m = world(); z = zombie(m, 0, 500, **more); hurt(m, z, 160, flags); out.setdefault(name, []).append(health(m, z))
    safe = []
    for s in range(20): m = m if s else world(); z = zombie(m, 0, 500, x28=s); hurt(m, z, 20); safe += [s] if m.i32(z + 0xC8) == 270 else []; drop(m, z)
    return f"(shield, head item, own of 270) after 160 with flags 0 to 3: {out}; no damage in states {safe} of 0 to 19", out == {"shield 100": [[0, 0, 210], [100, 0, 110], [0, 0, 110], [100, 0, 110]], "head item 50": [[0, 0, 160]] * 4} and safe == [1, 2, 3, 16]
@claim("records.md Damage", "with both a shield and a head item (no type has them) the head item gets the full damage again")
def both(_=0): m = world(); z = zombie(m, 0, 500, xd8=1, xdc=100, xe0=100, xc4=2, xd0=50, xd4=50); hurt(m, z, 160); return f"100, 50, 270 after 160: {health(m, z)}", health(m, z) == [0, 0, 160]
@claim("records.md 0x54, 0x58, 0x5c", "flash 25 of body or head item, 25 of the shield, 12 shaking of the shield")
def flashes(_=0):
    out = {}
    for name, kind, flags in (("body", 0, 0), ("head item", 2, 0), ("shield", 6, 0), ("shield, bit 1", 6, 2), ("body, bit 3", 0, 8)): m = world(); z = zombie(m, kind, 500); hurt(m, z, 20, flags); out[name] = tuple(m.i32(z + o) for o in (0x54, 0x58, 0x5C))
    return str(out), out == {"body": (25, 0, 0), "head item": (25, 0, 0), "shield": (0, 25, 12), "shield, bit 1": (25, 25, 0), "body, bit 3": (0, 0, 0)}

# puzzle_rules.md
def brains(m): return [g for g in items(m, 12)]
@claim("puzzle_rules.md Brain", "70 health; reached when the bite is at x 20, type 16 15 further; type 20 and those walking right never", 3)
def brain(_=0):
    m = world(1, 61, begin=True); b = next(g for g in brains(m) if m.i32(g + 0x14) == 2); first = {}
    for k in (0, 7, 11, 16, 20):
        for at in range(60, -80, -1):
            z = zombie(m, k, at, x28=75 if k == 16 else 0); r = m.alloc(16); m.call(0x546C10, ebx=z, edi=r); hit = m.call(0x42F5C0, m.challenge, eax=z); drop(m, z)
            if hit: first[k] = m.i32(r); break
    z = zombie(m, 0, 0, bb8=1); charmed = bool(m.call(0x42F5C0, m.challenge, eax=z)); drop(m, z); h = m.i32(b + 0x18); [m.call(0x46DE50, p) for p in m.plants()]; m.call(0x41F690, esi=m.board); z = zombie(m, 0, -10); n = 0
    while not byte(m, b + 0x20) and n < 600: m.step(); n += 1
    return f"reached with the bite box at x {first}, charmed {charmed}; health {h}, eaten in {n} updates", (first, charmed, h) == ({0: 20, 7: 20, 11: 20, 16: 5}, False, 70) and 275 <= n <= 285
@claim("puzzle_rules.md Brain", "the vehicles that crush plants flatten it at once: state 29 for 500 updates", 2)
def brainflat(_=0):
    m = world(1, 61, begin=True); b = next(g for g in brains(m) if m.i32(g + 0x14) == 2); z = zombie(m, 12, 0); m.call(CRUSH, z); a = m.i32(b + 0xC), m.i32(b + 0x18); drop(m, *m.zombies()); zombie(m, 0, 700, xb4=5000); n = 0
    while not byte(m, b + 0x20) and n < 700: m.step(); n += 1
    return f"state and counter {a}, gone after {n}", a == (29, 500) and 499 <= n <= 501
@claim("puzzle_rules.md Neighbours", "the explosion of type 15 opens the vases within one square")
def vases(_=0):
    m = world(1, 51); [flag(m, g + 0x20, 1) for g in items(m, 7)]; from object_rules import item
    vs = {(c, r): item(m, 7, c, r) for c in range(2, 7) for r in range(5)}; [m.put(g + 0x44, 3) for g in vs.values()]; m.call(0x42D9A0, m.challenge, ecx=40 + 80 * 4 + 40, eax=330); hit = sorted(k for k, g in vs.items() if byte(m, g + 0x20)); return f"burst at column 4, row 2: opened columns {runs({c for c, _ in hit})}, rows {runs({r for _, r in hit})}, {len(hit)} in all", hit == [(c, r) for c in (3, 4, 5) for r in (1, 2, 3)]
@claim("puzzle_rules.md type 1", "squashed it pays the suns it still holds at once: health / 40 + 1")
def suns(_=0):
    out = {}; m = world(1, 61); made = Counter(); m.replace(0x40FF90, lambda w: (made.update([w.arg(2)]), w.ret(0, 16)))
    for h in (300, 280, 279, 40, 4): made.clear(); p = plant(m, 1); m.put(p + 0x40, h); m.call(0x468F60, p); out[h] = made[4]; m.call(0x46DE50, p); m.call(0x41F690, esi=m.board)
    return f"suns by health {out}", out == {h: h // 40 + 1 for h in out}
@claim("puzzle_rules.md Mode 70", "types 3 and 22 stand only in the last three columns before the line; type 4 is already armed", 4)
def layout(_=0):
    m = world(1, 70); cols = {3: Counter(), 22: Counter(), 21: Counter()}; armed = set()
    for r in range(150):
        [m.call(0x46DE50, p) for p in m.plants()]; [flag(m, g + 0x20, 1) for g in brains(m)]; m.call(0x41F690, esi=m.board); m.put(m.challenge + 0x6C, r % 12); m.call(0x42E490, m.challenge)
        for p in m.plants(): k = m.i32(p + 0x24); k in cols and cols[k].update([m.i32(p + 0x28)]); k == 4 and armed.add(m.i32(p + 0x3C))
    line = max(max(c) for c in cols.values()) + 1; return f"150 rounds, line at column {line}: type 3 in columns {runs(cols[3])}, 22 in {runs(cols[22])}, 21 in {runs(cols[21])}; type 4 in states {sorted(armed)}", set(cols[3]) | set(cols[22]) == {line - 1, line - 2, line - 3} and armed == {16}
@claim("puzzle_rules.md Money", "the first four brains give one coin each, the fifth ends the puzzle")
def prize(_=0):
    m = world(1, 61, begin=True); made = []; ends = []; out = []; m.replace(0x4285B0, lambda w: (ends.append(1), w.ret(0, 4))); m.replace(0x40FF90, lambda w: (made.append(w.arg(2)), w.ret(m.alloc(0xD8), 16)))
    for b in sorted(brains(m), key=lambda g: m.i32(g + 0x14)): n = len(made); m.call(0x42F660, esi=m.challenge, ebx=b); out.append((made[n:], len(ends)))
    return f"(coin types, puzzle ended) after each: {out}", [len(a) for a, _ in out[:4]] == [1] * 4 and [e for _, e in out] == [0, 0, 0, 0, 1] and not out[4][0]

def run(i):
    start = time.time()
    try: text, good = CLAIMS[i][3](); return i, text, "agrees" if good else "DIFFERS", time.time() - start
    except Exception as e: return i, f"not run: {type(e).__name__} {str(e)[:160]}", "?", time.time() - start

if __name__ == "__main__":
    wanted = [i for i, c in enumerate(CLAIMS) if not sys.argv[1:] or any(a in c[3].__name__ for a in sys.argv[1:] if a != "--time")] or list(range(len(CLAIMS)))
    with ProcessPoolExecutor(4) as pool: done = {r[0]: r for r in pool.map(run, sorted(wanted, key=lambda i: -CLAIMS[i][2]))}
    for i in wanted: note, text, _, f = CLAIMS[i]; _, got, verdict, took = done[i]; print(f"{note}: {text} | {got} | {verdict}" + (f" [{f.__name__} {took:.1f} s]" if "--time" in sys.argv else ""))
    print(f"{len(wanted)} claims, {sum(done[i][2] == 'agrees' for i in wanted)} agree, {sum(done[i][2] == 'DIFFERS' for i in wanted)} differ")
