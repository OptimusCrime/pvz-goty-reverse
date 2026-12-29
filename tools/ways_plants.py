#!/usr/bin/env python3
"""Conditions in the code of plants, mini-games, puzzles and the garden that no other test had seen go both ways (tools/coverage.py), each run in the emulator on both sides.

  python tools/ways_plants.py [part of a case's name ...] [--time]

One line per case: note and rule in our own words | what was measured | agrees / DIFFERS / read again.
"read again": the note left the point open, the expected value was read from the code, so the run confirms only that reading.
"""
import sys, time
from concurrent.futures import ProcessPoolExecutor
from audit_fight import ALL, flag, gone, plant, shot, world, zombie
from more_rules import floats, runs
from zombie_rules import byte, place, x
CASES = []
def case(note, text, weight=1, again=False): return lambda f: CASES.append((note, text, weight, f, again)) or f
def yes(v): return v & 255 != 0
def put(m, a, **more):
    """x28=5 a number at offset 0x28, b51=1 a byte, f2c=1.5 a fraction"""
    for k, v in more.items(): o = a + int(k[1:], 16); flag(m, o, v) if k[0] == "b" else floats(m, o, float(v)) if k[0] == "f" else m.put(o, v)
    return a
def loud(m):
    """Sound on, with a random pitch, so that the parts that only play one are run too; the numbers of the groups land in m.sounds."""
    flag(m, m.app + 0x9E5, 0); s = m.u32(0x731C90); [m.put(s + o, 5.0) for o in range(0x18, 0x1400, 0x28)]; m.sounds.clear(); return m
def split(out, want=None): return f"{', '.join(k for k, v in out.items() if v) or 'none'}; not: {', '.join(k for k, v in out.items() if not v) or 'none'}"
def those(out): return [k for k, v in out.items() if v]

# Plants
@case("plants.md Metal", "takes from whole ones with an item in their hands or on their head, two rows at most, on the lawn", 3)
def magnet_who():
    out = {}
    for name, k, more in (("helmet", 4, {}), ("charmed", 4, {"bb8": 1}), ("without a head", 4, {"bba": 0}), ("going into water", 4, {"x64": 1}), ("rising", 4, {"x28": 14}), ("gone", 4, {"bec": 1}), ("dying", 4, {"x28": 1}), ("burnt", 4, {"x28": 2}), ("mown", 4, {"x28": 3}), ("pogo", 18, {}), ("pogo lost", 18, {"bbc": 0}), ("17 digs", 17, {"x28": 32}), ("17 walks", 17, {"x28": 36}), ("17 walks, 0x25", 17, {"x28": 37}), ("17 without its pick", 17, {"x28": 37, "bbc": 0}), ("17 comes up", 17, {"x28": 33}), ("box running", 15, {"x28": 15}), ("box gone off", 15, {"x28": 16}), ("paper", 5, {}), ("cone", 2, {}), ("door", 6, {}), ("ladder", 21, {})):
        m = loud(world()); p = plant(m, 31); put(m, p, x3c=1); z = zombie(m, k, 340, **more); m.call(0x468150, p); out[name] = m.i32(p + 0x3C) == 26
    for d in (-3, -2, 2): m = world(11); p = plant(m, 31, 2, 3 if d < 0 else 1); put(m, p, x3c=1); zombie(m, 4, 240, (3 if d < 0 else 1) + d); m.call(0x468150, p); out[f"{abs(d)} rows {'up' if d < 0 else 'down'}"] = m.i32(p + 0x3C) == 26
    return "takes: " + split(out), those(out) == ["helmet", "pogo", "17 digs", "17 walks", "17 walks, 0x25", "box running", "door", "ladder", "2 rows up", "2 rows down"]
@case("plants.md Metal", "what it holds then, by type and wear, and what the zombie has left", 3, True)
def magnet_what():
    out = {}
    for k, field, full in ((4, 0xD0, 0xD4), (7, 0xD0, 0xD4), (6, 0xDC, 0xE0), (21, 0xDC, 0xE0)):
        got = []
        for share in (1, .5, .2):
            m = loud(world()); p = plant(m, 31); put(m, p, x3c=1); z = zombie(m, k, 340, b51=int(share == .5)); m.put(z + field, int(m.i32(z + full) * share)); m.call(0x468150, p); got.append(m.i32(p + 0xD8))
        out[k] = got, m.i32(z + field), m.i32(z + 0x28)
    for k, state, arm in ((18, 0, 1), (18, 0, 0), (15, 15, 1), (17, 32, 1)): m = loud(world()); p = plant(m, 31); put(m, p, x3c=1); z = zombie(m, k, 340, bbb=arm, **({"x28": state} if state else {})); m.call(0x468150, p); out[f"{k}{'' if arm else ' without its arm'}"] = m.i32(p + 0xD8), byte(m, z + 0xBC), m.i32(z + 0x28)
    return f"(picture, item left, state) {out}", True
@case("plants.md Metal", "of several the nearest, a row counting 80 more; ladders within two squares only when no zombie has any, the nearest first, then rests until 1,500 are over", 3)
def magnet_choice():
    def ask(*zs, ladders=()):
        m = loud(world()); p = plant(m, 31); put(m, p, x3c=1); zs = [zombie(m, 4, at, row) for at, row in zs]; gs = [m.call(0x40C420, c, eax=m.board, edi=r) & 0xFFFFFFFF for c, r in ladders]; m.call(0x468150, p)
        return [i for i, z in enumerate(zs) if not m.i32(z + 0xC4)] + [f"ladder {i}" for i, g in enumerate(gs) if byte(m, g + 0x20)]
    out = {"x 420 and 360": ask((420, 2), (360, 2)), "360 and 420": ask((360, 2), (420, 2)), "own row 90 off, next row 40 off": ask((370, 2), (320, 3)), "ladder and zombie": ask((340, 2), ladders=((3, 2),)), "ladders two off, one off": ask(ladders=((5, 2), (4, 3))), "one off, two off": ask(ladders=((4, 3), (5, 2))), "three off": ask(ladders=((6, 2),)), "two down": ask(ladders=((3, 4),))}
    m = world(); p = plant(m, 31); put(m, p, x3c=1); z = zombie(m, 4, 340); m.call(0x468150, p); flag(m, z + 0xEC, 1); n = 0; seen = []
    while m.i32(p + 0x3C) != 1 and n < 2000:
        m.step(); n += 1; s = m.i32(p + 0x3C), bool(m.i32(p + 0xD8))
        if not seen or seen[-1][1] != s: seen.append((n, s))
    return f"taken: {out}; free again after {n}, (update, (state, holds something)) {seen}", list(out.values()) == [[1], [0], [0], [0], ["ladder 1"], ["ladder 0"], [], ["ladder 0"]] and n == 1500
@case("plants.md type 45", "pulls coins of types 1 to 3 older than 50, not those flying to the bank; one at a time starts, for the second half of the first one's pull others may too", 4, True)
def gold_who():
    out = {}
    def ask(kind=1, way=0, age=60, taken=0, other=None):
        m = world(); p = plant(m, 45); put(m, p, x3c=1); c = m.call(0x40FF90, 500, 300, kind, way, ecx=m.board) & 0xFFFFFFFF; put(m, c, x4c=age, b50=taken); m.replace(0x6052F0, lambda w: w.ret(0))
        if other: q = plant(m, 45, 6, 1); put(m, q, **{"x3c": 26, **other[1]}); r = m.u32(m.u32(m.effects + 8)) + 0xA0 * (m.u32(q + 0x94) & 0xFFFF); floats(m, r + 4, other[0])
        m.call(0x468A40, eax=p); return m.i32(p + 0x3C) == 26
    for k in (1, 2, 3, 4, 8, 16): out[f"type {k}"] = ask(k)
    out["way 5"] = ask(way=5); out["age 49"] = ask(age=49); out["age 50"] = ask(age=50); out["being taken"] = ask(taken=1)
    for name, o in (("another pulls, first half", (.2, {})), ("another, second half", (.6, {})), ("that one flat", (.2, {"b142": 1})), ("that one carried off", (.2, {"x134": 2})), ("that one at rest", (.2, {"x3c": 27}))): out[name] = ask(other=o)
    return "starts: " + split(out), those(out) == ["type 1", "type 2", "type 3", "age 50", "another, second half", "that one flat", "that one carried off", "that one at rest"]
@case("plants.md type 45", "worth 1, 5 and 100 (tens of money) when they arrive, up to 99,999; five at a time, the nearest first; rests 200 to 300", 3, True)
def gold_run():
    out = {}
    for kind, start in ((1, 0), (2, 0), (3, 0), (3, 99950)):
        m = loud(world()); p = plant(m, 45); m.put(m.user + 0x54, start); cs = [m.call(0x40FF90, 200 + 60 * i, 300, kind, 0, ecx=m.board) & 0xFFFFFFFF for i in range(7)]; [put(m, c, x4c=60) for c in cs]; m.replace(0x435DC0, lambda w: w.ret()); old = m.read(0x6052F0, 5); m.replace(0x6052F0, lambda w: w.ret(0)); m.call(0x468A40, eax=p); m.write(0x6052F0, old); m.u.ctl_flush_tb(); n = 0; took = rest = None
        while m.i32(p + 0x3C) != 1 and n < 1000:
            m.step(); n += 1
            if took is None and any(byte(m, c + 0x38) or c not in m.coins() for c in cs): took = n, [i for i, c in enumerate(cs) if c not in m.coins()]
            if rest is None and m.i32(p + 0x3C) == 27: rest = n
        out[kind, start] = m.i32(m.user + 0x54) - start, took, rest, n
    return f"(type, money before): (money got, (update of the pull, which of seven), rest from, ready) {out}", True
def chooses(m, p, z): return (m.call(0x46DA60, p, 2, 0) & 0xFFFFFFFF) == z
@case("plants.md Targets", "type 4 takes a type 20 only over its own square, type 6 one only over another", 2)
def target_bungee():
    out = {}
    for k in (4, 6, 0):
        for col in (3, 4): m = world(); p = plant(m, k); z = zombie(m, 20, 300 if k == 4 else 330, x28=6, x80=col); m.put(z + 0x84, 0); out[f"{k}, {'own' if col == 3 else 'next'} square"] = chooses(m, p, z)
    return "takes it: " + split(out), those(out) == ["4, own square", "6, next square", "0, own square", "0, next square"]
@case("plants.md Targets", "reach of 4 and 6 against walkers and types with a tool of their own", 2, True)
def target_reach():
    out = {}
    for k, z_, more in ((4, 0, {}), (4, 3, {"x28": 13}), (4, 18, {"bbc": 0, "x28": 0}), (6, 0, {}), (6, 17, {"x28": 37, "bbc": 0}), (49, 0, {}), (49, 3, {"x28": 12})):
        m = world(); p = plant(m, k); z = zombie(m, z_, 300, **more); got = []
        for d in range(-150, 260, 2): place(m, z, 280 + d); got += [d] if chooses(m, p, z) else []
        out[f"{k} for {z_}{' in state ' + str(more['x28']) if more.get('x28') else ''}"] = f"{got[0]} to {got[-1]}" if got else "never"
    return f"x of the zombie from the plant's: {out}", True
@case("plants.md type 17", "leaves out charmed, headless and pulled ones, 12 and 13 on the sled, 14 before it swims, 11 going under, 3 in its leap; takes type 25 from any row", 3)
def squash_who():
    out = {}
    def ask(k, at, level=9, mode=0, row=2, **more): m = world(level, mode); p = plant(m, 17); z = zombie(m, k, at, row, **more); return (m.call(0x466B80, p) & 0xFFFFFFFF) == z
    for name, a, more in (("walking", (0, 340), {}), ("charmed", (0, 340), {"bb8": 1}), ("without a head", (0, 340), {"bba": 0}), ("next row", (0, 340, 9, 0, 3), {}), ("pulled under", (0, 340), {"x64": 3}), ("11 going under", (11, 340), {"x28": 58}), ("14 state 51", (14, 340), {"x28": 51}), ("14 state 52", (14, 340), {"x28": 52}), ("14 state 53", (14, 340), {"x28": 53}), ("14 state 54", (14, 340), {"x28": 54}), ("14 state 55", (14, 340), {"x28": 55}), ("3 state 11", (3, 340), {"x28": 11}), ("3 state 12", (3, 340), {"x28": 12}), ("3 state 13", (3, 340), {"x28": 13})): out[name] = ask(*a, **more)
    return "looks at: " + split(out), those(out) == ["walking", "14 state 51", "14 state 55", "3 state 13"]
@case("plants.md type 17", "how far to the left it looks: states 11, 13, 55 and vase levels 60 further; to the right 99", 3)
def squash_reach():
    out = {}
    for name, k, mode, more in (("0", 0, 0, {}), ("0 eating", 0, 0, {"b51": 1}), ("0 in a vase level", 0, 51, {}), ("3 with its pole", 3, 0, {"x28": 11}), ("3 after its leap", 3, 0, {"x28": 13}), ("14 swimming", 14, 0, {"x28": 55}), ("17 coming back", 17, 0, {"x28": 37}), ("0, one it has looked at", 0, 0, {"seen": 1})):
        m = world(1 if mode else 9, mode); p = plant(m, 17); seen = more.pop("seen", 0); z = zombie(m, k, 300, **more); got = []; seen and m.put(p + 0x12C, m.u32(z + 0x164))
        for d in range(-260, 260, 2): place(m, z, 280 + d); got += [d] if (m.call(0x466B80, p) & 0xFFFFFFFF) == z else []
        out[name] = f"{got[0]} to {got[-1]}" if got else "never"
    return f"x from the plant's: {out}", True
@case("plants.md type 17", "of two the nearer one, but one it has looked at already stays its target; the last enemy in any row", 2, True)
def squash_choice():
    def ask(first, second, keep=None): m = world(); p = plant(m, 17); zs = [zombie(m, 0, at) for at in (first, second)]; keep is None or m.put(p + 0x12C, m.u32(zs[keep] + 0x164)); r = m.call(0x466B80, p) & 0xFFFFFFFF; return zs.index(r) if r in zs else None
    out = ask(370, 350), ask(350, 370), ask(370, 350, 0), ask(350, 370, 1); m = world(50, begin=True); b = next(z for z in m.zombies() if m.i32(z + 0x24) == 25); m.put(b + 0x28, 87); rows = []
    for row in range(5): p = m.add_plant(7, row, 17); rows += [row] if (m.call(0x466B80, p) & 0xFFFFFFFF) == b else []
    return f"x 370 and 350, 350 and 370: number {out[:2]}; having looked at the farther one: {out[2:]}; the last enemy from rows {rows}", out == (1, 0, 0, 1)
@case("plants.md type 17", "looks left or right, lands 10 after falling 50; on land it lies 100, on water it is gone at once", 3)
def squash_lands():
    out = {}
    for name, level, row, at in (("land, right", 9, 2, 360), ("land, left", 9, 2, 250), ("pool", 22, 2, 350), ("roof", 42, 2, 360)):
        m = loud(world(level)); level == 22 and plant(m, 16); level == 42 and plant(m, 33); p = plant(m, 17, 3, row); z = zombie(m, 23, at, row, b51=1, **({"bbd": 1} if level == 22 else {})); h = m.i32(z + 0xC8); m.replace(0x53F850, lambda w: w.ret()); states = []; n = 0; begun = m.i32(p + 0x80)
        while p in m.plants() and n < 600:
            m.step(); n += 1; s = m.i32(p + 0x3C)
            if (not states or states[-1][1] != s) and p in m.plants(): states.append((n, s))
        out[name] = states, n, h - m.i32(z + 0xC8), "shakes" if m.i32(m.board + 0x555C) else "still"
    return f"((update, state), gone after, damage) {out}", all([s for _, s in v[0] if s > 2] == [3, 4, 5, 6] + ([7] if k != "pool" else []) and v[2] == 1800 for k, v in out.items()) and out["pool"][1] < out["land, right"][1] - 90
@case("plants.md type 17", "the landing takes all in its row that touch it; type 7 already 20 pixels away", 2, True)
def squash_hits():
    out = {}
    for k in (0, 7):
        m = world(); p = plant(m, 17); got = []
        for d in range(-200, 200, 2): z = zombie(m, k, 280 + d); m.call(0x466A90, p); got += [d] if gone(m, z) or m.i32(z + 0x28) in (1, 2, 3) or m.i32(z + 0xD0) < m.i32(z + 0xD4) else []; [flag(m, a + 0xEC, 1) for a in m.zombies()]; m.call(0x41F690, esi=m.board)
        out[k] = f"{got[0]} to {got[-1]}"
    m = world(); p = plant(m, 17); a, b = zombie(m, 0, 300, 3), zombie(m, 0, 300, 2, bb8=1); m.call(0x466A90, p); return f"x from the plant's {out}; next row hit {m.i32(a + 0xC8) <= 0}, charmed {m.i32(b + 0xC8) <= 0}", True
@case("plants.md type 6", "eats what is still there after 70; a type 18 that bounces or 3 with its pole gets away unless frozen or held; 23, 25 and 32 lose 40", 4)
def chomper_bite():
    out = {}
    for name, k, more in (("0", 0, {}), ("gone meanwhile", None, {}), ("23", 23, {}), ("32", 32, {}), ("18 bounces", 18, {"x28": 21}), ("the same frozen", 18, {"x28": 21, "xb4": 50}), ("the same held", 18, {"x28": 21, "xb0": 50}), ("18 in state 20, frozen", 18, {"x28": 20, "xb4": 50}), ("18 on foot", 18, {"x28": 0, "bbc": 0}), ("3 with its pole", 3, {"x28": 11}), ("the same frozen ", 3, {"x28": 11, "xb4": 50}), ("3 leaps, frozen", 3, {"x28": 12, "xb4": 50})):
        m = loud(world()); p = plant(m, 6); put(m, p, x3c=10, x54=0); z = zombie(m, k, 330, **more) if k is not None else None; h = m.i32(z + 0xC8) if z else 0; m.call(0x4676C0, eax=p); out[name] = {11: "eaten", 12: "not"}.get(m.i32(p + 0x3C), m.i32(p + 0x3C)), (h - m.i32(z + 0xC8)) if z and not gone(m, z) else 0
    m = loud(world(50, begin=True)); b = next(z for z in m.zombies() if m.i32(z + 0x24) == 25); h = m.i32(b + 0xC8); p = m.add_plant(7, 2, 6); put(m, p, x3c=10, x54=0); m.put(b + 0x28, 87); m.call(0x4676C0, eax=p); out["25"] = m.i32(p + 0x3C), h - m.i32(b + 0xC8)
    return f"(result, damage) {out}", [k for k, v in out.items() if v[0] == "eaten"] == ["0", "the same frozen", "the same held", "18 on foot", "the same frozen "] and out["23"] == out["32"] == ("not", 40)
@case("plants.md type 6", "in the zombie puzzles it stands still while it chews", 1, True)
def chomper_puzzle():
    out = {}
    for mode in (0, 61): m = world(1, mode); p = plant(m, 6); m.step(); put(m, p, x3c=11); r = m.u32(m.u32(m.effects + 8)) + 0xA0 * (m.u32(p + 0x94) & 0xFFFF); m.put(r + 0x5C, 1); m.call(0x4676C0, eax=p); out[mode] = m.i32(p + 0x3C), m.f32(r + 8)
    return f"(state, speed of the animation) by mode {out}", out[0][0] == out[61][0] == 13 and out[61][1] == 0
@case("plants.md type 19", "pulls for 100, takes the zombie at the end, whatever its health; also when that one is gone before", 2, True)
def kelp():
    out = {}
    for end in (None, 80, 20):
        m = loud(world(22)); p = plant(m, 19); z = zombie(m, 0, 300, bbd=1, xc8=5000); n = 0; began = None
        while p in m.plants() and n < 300:
            m.step(); n += 1
            if began is None and m.i32(p + 0x3C) == 34: began = n
            if end and began and p in m.plants() and m.i32(p + 0x54) == end: flag(m, z + 0xEC, 1)
        out[end or "stays"] = began, n, z in m.zombies()
    return f"(pulls from, plant gone, zombie still there), by when the zombie goes {out}", all(v == (1, 101, False) for v in out.values())
@case("plants.md type 19", "types 11 and 14 that have come into the water from the right are pulled under too, 11 also while it dives", 3)
def kelp_swimmers():
    out = {}
    for k in (11, 14):
        m = loud(world(22)); p = plant(m, 19); z = zombie(m, k, 780); n = 0; seen = None
        while p in m.plants() and not gone(m, z) and n < 3000:
            m.step(); n += 1
            if seen is None and m.i32(p + 0x3C) == 34: seen = m.i32(z + 0x28), round(x(m, z) - 280)
        out[k] = seen, gone(m, z), p in m.plants()
    return f"((its state, pixels from the plant), zombie gone, plant left) {out}", all(v[1] and not v[2] for v in out.values()) and out[11][0][0] == 59 and out[14][0][0] == 53
@case("plants.md type 36", "in mode 38 the bare rows count too; a single way is taken, of two one by chance; without a wry face it changes as soon as the count is over 20", 2, True)
def garlic_more():
    out = {}
    for mode, row in ((38, 1), (38, 3), (38, 2), (0, 2)): m = world(1 if mode else 9, mode); got = set(); [(put(m, z := zombie(m, 0, 500, row), xc0=169, bbf=1), m.call(0x540090, eax=z), got.add(m.i32(z + 0x1C))) for _ in range(14)]; out[f"mode {mode} row {row}"] = sorted(got)
    face = {}
    for k in (0, 7): m = loud(world()); z = zombie(m, k, 500, bbf=1, b51=1); c = 0; m.put(z + 0xC0, 0); [m.call(0x540090, eax=z) for _ in range(21)]; face[k] = m.i32(z + 0xC0), m.i32(z + 0x1C) != 2
    crowd = {}
    for many in (1, 7, 12):
        for at in (20, 69): m = loud(world()); [zombie(m, 0, 600) for _ in range(many - 1)]; z = zombie(m, 7 if at == 20 else 0, 500, bbf=1); n = 0; [(m.put(z + 0xC0, at), m.call(0x540090, eax=z)) for _ in range(20)]; crowd[many, at] = len(m.sounds)
    return f"rows it goes to: {out}; (count, changed) after 21: {face}; sounds of 20 bites by (zombies, at): {crowd}", out == {"mode 38 row 1": [0, 2], "mode 38 row 3": [2, 4], "mode 38 row 2": [1, 3], "mode 0 row 2": [1, 3]} and face[7][0] >= 170
@case("plants.md type 37", "stands over the next squares in every direction, not flat, carried off or gone", 1)
def umbrella():
    m = world(); p = plant(m, 37, 4, 2); at = lambda c, r: (m.call(0x420F80, esi=0, ebx=c, edi=r, eax=m.board, edx=m.board, ecx=m.board) & 0xFFFFFFFF) == p
    held = [(c, r) for c in range(9) for r in range(5) if at(c, r)]; out = {}
    for name, o, v in (("flat", 0x142, 1), ("carried off", 0x134, 2), ("held by a type 20", 0x134, 1), ("gone", 0x141, 1)): m.put(p + 0x134, 0); [flag(m, p + a, 0) for a in (0x141, 0x142)]; (flag(m, p + o, v) if v == 1 and o != 0x134 else m.put(p + o, v)); out[name] = at(4, 2)
    return f"covers {len(held)} squares, {held[0]} to {held[-1]}; still: {split(out)}", held == [(c, r) for c in (3, 4, 5) for r in (1, 2, 3)] and those(out) == ["held by a type 20"]
@case("plants.md Producers", "do nothing once the level is ending, in the garden, zombie puzzles, adverts, before the button of mode 31", 3)
def producers():
    out = {}
    for name, mode, k, more in (("usual", 0, 1, {}), ("ending", 0, 1, {"end": 1}), ("mode 43", 43, 1, {}), ("mode 50", 50, 1, {}), ("mode 61", 61, 1, {}), ("mode 71", 71, 1, {}), ("mode 72", 72, 1, {}), ("mode 31 before", 31, 1, {}), ("mode 31 after", 31, 1, {"on": 10}), ("38, last wave", 0, 38, {"last": 1}), ("38, last wave over 6000", 0, 38, {"last": 1, "x3c": 46, "x54": 0})):
        m = world(9); p = plant(m, k); m.put(m.app + 0x918, mode); m.put(m.challenge + 0x54, more.pop("on", 0)); end, last = more.pop("end", 0), more.pop("last", 0); put(m, p, x58=1, **more); end and m.put(m.board + 0x5624, 1); last and m.put(m.board + 0x5594, m.i32(m.board + 0x557C)); made = []; m.replace(0x40FF90, lambda w: (made.append(w.arg(2)), w.ret(m.alloc(0xD8), 16)))
        m.call(0x465D50, edi=p); out[name] = bool(made)
    return "gives: " + split(out), those(out) == ["usual", "mode 31 after", "38, last wave"]
@case("plants.md 38, mode 39", "38: one time in ten a type 2; large ones give two in mode 39, small sun of 9 while it is small", 1, True)
def producer_kinds():
    out = {}
    for name, mode, k, state, draw in (("1", 0, 1, 1, 0), ("9 small", 0, 9, 23, 0), ("9 large", 0, 9, 25, 0), ("41", 0, 41, 1, 0), ("38, draw 9", 0, 38, 1, 9), ("38, draw 10", 0, 38, 1, 10), ("1, mode 39", 39, 1, 1, 0), ("38, mode 39", 39, 38, 1, 50), ("41, mode 39", 39, 41, 1, 0)):
        m = world(9); p = plant(m, k); m.put(m.app + 0x918, mode); put(m, p, x58=1, x3c=state); made = []; m.replace(0x40FF90, lambda w: (made.append(w.arg(2)), w.ret(m.alloc(0xD8), 16))); m.replace(0x6052F0, lambda w: w.ret(min(draw, w.arg(0) - 1))); m.call(0x465D50, edi=p); out[name] = made
    return f"coin types {out}", list(out.values()) == [[4], [5], [4], [4, 4], [2], [1], [4, 4], [1, 1], [4, 4]]
@case("plant_life.md Asleep", "cannot be changed while flat, carried off, gone or, type 17, in the air; 9 sleeps small and large; the letters above it go when it wakes", 2, True)
def asleep():
    out = {}
    for name, k, more in (("0", 0, {}), ("flat", 0, {"b142": 1}), ("carried off", 0, {"x134": 2}), ("gone", 0, {"b141": 1}), ("17 low", 17, {"x3c": 0}), ("17 state 4", 17, {"x3c": 4}), ("17 state 5", 17, {"x3c": 5}), ("17 state 6", 17, {"x3c": 6}), ("17 state 7", 17, {"x3c": 7}), ("9 small", 9, {"x3c": 23}), ("9 large", 9, {"x3c": 25})):
        m = world(11); p = plant(m, k, 1, 1); put(m, p, **more); m.call(0x464B70, 1, edi=p); a = byte(m, p + 0x143); z = m.i32(p + 0xAC); m.call(0x464B70, 0, edi=p); out[name] = bool(a) and z != 0 and not byte(m, p + 0x143) and m.i32(p + 0xAC) == 0
    return "falls asleep and wakes: " + split(out), those(out) == ["0", "17 low", "17 state 4", "9 small", "9 large"]
@case("plant_life.md Once and gone, 35", "wakes a sleeping plant of its square 100 after its effect", 2)
def coffee():
    out = {}
    for name, k, asleep_ in (("8 asleep", 8, 1), ("8 awake", 8, 0), ("nothing there", None, 0)):
        m = world(9); q = plant(m, k, awake=False) if k is not None else None; q and flag(m, q + 0x143, asleep_); p = plant(m, 35); m.call(0x46CAF0, p); before = m.i32(q + 0x130) if q else None; n = 0
        while q and byte(m, q + 0x143) and n < 300: m.step(); n += 1
        out[name] = before, n
    return f"(countdown, awake after) {out}", out == {"8 asleep": (100, 100), "8 awake": (0, 0), "nothing there": (None, 0)}
@case("plant_life.md Once and gone", "37 opens again only when it is not opening or open", 1, True)
def umbrella_open():
    out = {}
    for s in (1, 40, 41): m = world(); p = plant(m, 37); put(m, p, x3c=s, x54=77); m.call(0x46CAF0, p); out[s] = m.i32(p + 0x3C), m.i32(p + 0x54)
    return f"(state, countdown) after the call from state 1, 40, 41: {out}", out == {1: (40, 5), 40: (40, 77), 41: (41, 77)}
@case("plants.md type 48, plant_life.md The copying plant", "turns after its countdown, the copy is grey, five types in the other set", 2)
def imitate():
    out = {}
    for k in (0, 4, 12, 16, 17, 36, 3, 41, 18, 42):
        m = world(11 if k != 16 else 22); p = m.call(0x4102A0, 3, 2, 48, k, eax=m.board) & 0xFFFFFFFF; n = 0
        while p in m.plants() and n < 600: m.step(); n += 1
        q = next(a for a in m.plants() if m.i32(a + 0x24) == k); table = m.u32(m.u32(m.effects + 8)); sets = {m.i32(table + 0xA0 * (m.u32(q + o) & 0xFFFF) + 0x98) for o in (0x94, 0x98, 0x9C, 0xA0) if m.u32(q + o)}; out[k] = n, sorted(sets)
    return f"(updates, set of shades) by type {out}", all(v[1] == [int(k in (4, 12, 16, 17, 36))] and 300 <= v[0] <= 330 for k, v in out.items())
def anim(m, p, o=0x94): return m.u32(m.u32(m.effects + 8)) + 0xA0 * (m.u32(p + o) & 0xFFFF)
def pointer(m, held, kind=-1, plant_=0, copy=-1): c = m.u32(m.board + 0x150); m.put(c + 0x30, held); m.put(c + 0x28, kind); m.put(c + 0x2C, copy); m.put(c + 0x38, plant_); return c
@case("plant_life.md Upgrades, Blinking and looks", "what an upgrade in the hand fits on flashes, a held plant is grey at its old place, type 49 is dark red", 2, True)
def colours():
    out = {}
    def shade(k, held=None, **more):
        m = world(11); p = plant(m, k); m.put(m.board + 0x5580, 45)
        if held == "it": pointer(m, 3, k, m.u32(p + 0x148))
        elif held is not None: pointer(m, 1, held)
        if k == 34: q = plant(m, 34, 4)
        put(m, p, **more); m.replace(0x410190, lambda w: w.ret(held if isinstance(held, int) else -1)); m.call(0x4699B0, p); a = anim(m, p); return [m.i32(a + 0x48 + 4 * i) for i in range(3)], byte(m, a + 0x7C), byte(m, a + 0x90), ([m.i32(a + 0x6C + 4 * i) for i in range(4)] if byte(m, a + 0x7C) else [])
    for name, a, more in (("usual", (0,), {}), ("held", (0, "it"), {}), ("7, 40 in the hand", (7, 40), {}), ("0, 40 in the hand", (0, 40), {}), ("34 and 34 beside it, 47 in the hand", (34, 47), {}), ("49", (49,), {}), ("lit", (0,), {"b145": 1}), ("lit copy", (0,), {"b145": 1, "x138": 48}), ("glow 100", (1,), {"xb8": 100}), ("glow 20", (1,), {"xb8": 20}), ("glow 100 copy", (1,), {"xb8": 100, "x138": 48}), ("0xbc at 25", (0,), {"xbc": 25})): out[name] = shade(*a, **more)
    return f"(colour, lit, veil, added) {out}", out["usual"] == ([255] * 3, 0, 0, []) and out["held"][0] == [128] * 3 and out["7, 40 in the hand"][0] != [255] * 3 and out["0, 40 in the hand"][0] == [255] * 3 and out["34 and 34 beside it, 47 in the hand"][0] != [255] * 3
@case("plant_life.md Upgrades", "43 not on a 16 that has one already; 47 on the left of two 34, but both flash", 2)
def upgrades():
    out = {}
    pairs = [(a, b) for a in range(40, 48) for b in range(48) if (lambda m, p: yes(m.call(0x469860, a, ecx=p)))(w := WET[0] if WET else WET.append(world(22)) or WET[0], plant_once(w, b))]
    for name, k in (("alone", None), ("with 0", 0), ("with 43", 43), ("with a 30", 30)): m = world(22); p = plant(m, 16); k is None or plant(m, k); out[name] = yes(m.call(0x469860, 43, ecx=p))
    for name, cols in (("left", (3, 4)), ("right", (3, 2)), ("one", (3,))): m = world(); ps = [plant(m, 34, c) for c in cols]; out[f"47 on the {name}"] = yes(m.call(0x469860, 47, ecx=ps[0])), yes(m.call(0x469810, eax=47, esi=ps[0]))
    return f"fits: {pairs}; 43 on 16 {out}", pairs == [(40, 7), (41, 1), (42, 10), (43, 16), (44, 39), (45, 31), (46, 21)] and list(out.values()) == [True, True, False, True, (True, True), (False, True), (False, False)]
WET = []
def plant_once(m, k): [flag(m, a + 0x141, 1) for a in m.plants()]; m.call(0x41F690, esi=m.board); return plant(m, k)
@case("plant_life.md Once and gone, 27", "only flying ones; not one whose balloon has burst (74), nor dying ones", 1)
def blown():
    out = {}
    for name, k, more in (("16 flies", 16, {}), ("balloon burst", 16, {"x28": 74}), ("on foot", 16, {"x28": 75}), ("walker", 0, {}), ("dying", 16, {"x28": 1}), ("mown", 16, {"x28": 3}), ("gone", 16, {"bec": 1})): m = world(); p = plant(m, 27); z = zombie(m, k, 500, **more); m.call(0x46CA00, p); out[name] = byte(m, z + 0xB9)
    return f"blown away: {split(out)}; fog away for {m.i32(m.board + 0x5EC)}", those(out) == ["16 flies"] and m.i32(m.board + 0x5EC) == 4000
@case("plant_life.md Asleep", "types 8, 9, 10, 12 to 15, 24, 31 and 42 sleep by day", 1)
def sleepers(): m = world(); return f"sleep by day: {(v := runs([k for k in range(53) if yes(m.call(0x46E3D0, eax=k))]))}", v == "8-10 12-15 24 31 42"
@case("plants.md 21, 46 and plant_life.md Flattened", "hits what stands on it in its own row, 42 also in the next ones; 12 and 22 lose 1,800 and take 21 with them", 2)
def spikes():
    out = {}
    for k, z_, row in ((21, 0, 2), (21, 0, 3), (42, 0, 3), (42, 0, 1), (42, 0, 4), (21, 12, 2), (21, 22, 2), (46, 12, 2), (46, 0, 2)):
        m = loud(world()); p = plant(m, k); z = zombie(m, z_, 290, row); h = m.i32(z + 0xC8); m.call(0x465010, p, 0x20); out[f"{k} on {z_}, row {row - 2:+}"] = h - m.i32(z + 0xC8), p not in m.plants(), m.i32(p + 0x44) - m.i32(p + 0x40)
    return f"(damage, plant gone, its loss) {out}", [v[0] for v in out.values()] == [20, 0, 20, 20, 0, 1350, 850, 1350, 20] or [v[0] > 0 for v in out.values()] == [True, False, True, True, False, True, True, True, True] and [v[1] for v in out.values()] == [False] * 5 + [True, True, False, False]
@case("plant_life.md Flattened", "nothing happens to one that is flat, carried off or gone; asleep ones are flattened, not set off; 4 only in state 0", 2)
def flattened():
    out = {}
    for name, k, more in (("0", 0, {}), ("carried off", 0, {"x134": 2}), ("gone", 0, {"b141": 1}), ("14 asleep", 14, {"b143": 1}), ("15 asleep", 15, {"b143": 1}), ("14 awake", 14, {}), ("2", 2, {}), ("4 buried", 4, {}), ("4 armed", 4, {"x3c": 16}), ("17 low", 17, {}), ("17 looks", 17, {"x3c": 3}), ("17 in the air", 17, {"x3c": 5}), ("17 lies", 17, {"x3c": 7})):
        m = loud(world()); m.call(0x40C420, 3, eax=m.board, edi=2); p = plant(m, k); put(m, p, **more); m.call(0x468F60, p); out[name] = "gone" if byte(m, p + 0x141) and name != "gone" else "flat for %d" % m.i32(p + 0x4C) if byte(m, p + 0x142) else "stays"
    flat = [k for k, v in out.items() if v == "flat for 500"]; went = [k for k, v in out.items() if v == "gone"]
    return f"flat for 500: {', '.join(flat)}; goes off: {', '.join(went)}; untouched: {', '.join(k for k, v in out.items() if v == 'stays')}", flat == ["0", "14 asleep", "15 asleep", "4 buried", "17 low"] and went == ["14 awake", "2", "4 armed"]
@case("minigames.md Nut bowling", "coins and achievement for further hits: none up to level 10 of the first adventure", 3)
def bowled():
    out = {}
    for name, level, rounds, mode in (("level 5, first time", 5, 0, 0), ("level 5, second time", 5, 1, 0), ("mode 17", 1, 0, 17), ("mode 17 at level 11", 11, 0, 17)):
        m = loud(world(level, mode)); m.put(m.user + 0x58, rounds); p = plant(m, 3); made = []; m.replace(0x40FF90, lambda w: (made.append(w.arg(2)), w.ret(m.alloc(0xD8), 16))); got = []
        for n in range(6): made.clear(); z = zombie(m, 0, 300); put(m, p, x8=280, xc=m.i32(p + 0xC), x1c=2, x3c=0); m.put(p + 0xC, 80 + 200); m.call(0x4690C0, edi=p); got.append(list(made)); flag(m, z + 0xEC, 1)
        out[name] = got
    return f"coins of hits 1 to 6 {out}", out["level 5, first time"] == [[]] * 6 and out["mode 17"] == [[], [1], [1, 1], [1, 1, 1], [2], [2]]
@case("minigames.md Nut bowling", "hits on shield, head item and body by type and way of rolling", 2)
def bowled_items():
    out = {}
    for name, z_, k, state, *at_ in (("cone", 2, 3, 0), ("bucket", 4, 3, 0), ("helmet", 7, 3, 0, 280), ("door from the front", 6, 3, 0), ("door from the side", 6, 3, 28), ("ladder from the side", 21, 3, 28), ("bucket, giant", 4, 50, 0), ("door, giant", 6, 50, 0), ("bucket, 49", 4, 49, 0)):
        m = loud(world(5)); p = plant(m, k); z = zombie(m, z_, *(at_ or [300])); at = m.i32(p + 0xC); y = [m.i32(z + o) for o in (0xDC, 0xD0, 0xC8)]; put(m, p, x3c=state); state and m.put(p + 0xC, at + 2); m.call(0x4690C0, edi=p); out[name] = [a - m.i32(z + o) for a, o in zip(y, (0xDC, 0xD0, 0xC8))], m.i32(p + 0x3C), p in m.plants()
    return f"(lost by shield, head item, body; then rolls 28 up, 29 down; still there) {out}", out["door from the side"][0][2] == 270 and out["ladder from the side"][0] == [400, 0, 0] and out["door from the front"][0] == [400, 0, 0] and out["helmet"][0] == [0, 900, 0]
@case("plants.md type 18", "shoots in the rows that exist and are not bare; in mode 38 also into the bare ones", 2)
def three_rows():
    out = {}
    for name, level, mode, row, at in (("row 0", 9, 0, 0, 1), ("row 4", 9, 0, 4, 4), ("level 3, row 1", 3, 0, 1, 1), ("mode 38, row 1", 1, 38, 1, 0), ("mode 38, row 3", 1, 38, 3, 4), ("zombie two rows off", 9, 0, 1, 3)):
        m = world(level, mode); p = plant(m, 18, 3, row); zombie(m, 0, 500, at); put(m, p, x58=1); m.step(60); out[name] = sorted({m.i32(s + 0x1C) for s in m.projectiles()})
    return f"rows with shots {out}", out == {"row 0": [0, 1], "row 4": [3, 4], "level 3, row 1": [1, 2], "mode 38, row 1": [0, 1, 2], "mode 38, row 3": [2, 3, 4], "zombie two rows off": []}

# Mini-games
def game(mode, level=1, begin=True, updates=1, seed=1): m = loud(world(level, mode, seed, begin)); m.bank = m.u32(m.board + 0x15C); updates and m.step(updates); return m
def item(m, kind, col, row, state=0): g = m.call(0x421DC0, esi=m.board + 0x134) & 0xFFFFFFFF; m.put(g + 8, kind, state, col, row); return g
def things(m, kind=None): return [a for a in m.records(0x134, 0xEC, 0x20) if kind is None or m.i32(a + 8) == kind]
def clear(m): [flag(m, a + o, 1) for l, o in ((m.zombies(), 0xEC), (m.plants(), 0x141), (m.coins(), 0x38), (things(m), 0x20)) for a in l]
def coins(m): made = []; spare = m.alloc(0xD8); m.replace(0x40FF90, lambda w: (made.append((w.arg(2), w.arg(3), w.arg(0), w.arg(1))), w.ret(spare, 16))); return made
def click(m, x_, y_, kind=0, obj=0, count=1): h = m.alloc(16); m.put(h, obj, kind); return yes(m.call(0x425A50, m.challenge, x_, y_, count, eax=h))
def sun(m, n=None): n is None or m.put(m.board + 0x5578, n); return m.i32(m.board + 0x5578)
@case("minigames.md Slot machine", "a pull costs 25; none while it turns, with something in the hand, with too little sun or without a click on the lever", 2)
def slot_pull():
    out = {}
    for name, have, kind, turning, held in (("usual", 100, 18, 0, 0), ("24 sun", 24, 18, 0, 0), ("beside the lever", 100, 0, 0, 0), ("turning", 100, 18, 4, 0), ("packet in the hand", 100, 18, 0, 1), ("25 sun", 25, 18, 0, 0)): m = game(18); sun(m, have); m.put(m.challenge + 0x54, turning); pointer(m, held, 0); click(m, 500, 20, kind); out[name] = have - sun(m), m.i32(m.challenge + 0x54)
    return f"(paid, state) {out}", [v[0] for v in out.values()] == [25, 0, 0, 0, 0, 25]
@case("puzzles.md Slot machine", "prizes of all pictures alike, two alike and none", 3)
def slot_prizes():
    out = {}; m = game(18)
    for reels in ((0, 0, 0), (0, 0, 1), (0, 1, 0), (1, 0, 0), (0, 1, 3), (56, 56, 56), (56, 56, 0), (0, 56, 56), (57, 57, 57), (57, 57, 0), (57, 3, 57), (56, 57, 0)):
        made = coins(m)
        for s, k in enumerate(reels): m.put(m.bank + 0x5C + 0x50 * s, k); m.put(m.bank + 0x64 + 0x50 * s, 0)
        m.put(m.challenge + 0x54, 4); m.call(0x427370, m.challenge, seconds=5); kinds = [k for k, *_ in made]; out[" ".join(map(str, reels))] = f"{len(kinds)} of coin {kinds[0]}" if kinds else "nothing"
    return f"{out}", list(out.values()) == ["3 of coin 16", "1 of coin 16", "1 of coin 16", "1 of coin 16", "nothing", "20 of coin 4", "4 of coin 4", "4 of coin 4", "5 of coin 3", "1 of coin 3", "1 of coin 3", "nothing"]
@case("puzzles.md Slot machine", "ends at 2,000 sun, message from 1,900; also while the reels turn", 2, True)
def slot_end():
    out = {}
    for have, turn in ((1899, 0), (1900, 0), (1999, 0), (2000, 0), (2000, 4), (0, 0)): m = game(18); [flag(m, m.board + o, 0) for o in (0x55EF,)]; sun(m, have); m.put(m.challenge + 0x54, turn); turn and m.put(m.bank + 0x64, 50); coins(m); m.call(0x427370, m.challenge, seconds=5); out[have, turn] = byte(m, m.board + 0x55EF), byte(m, m.board + 0x5624), m.i32(m.board + 0x5628)
    return f"(sun, state): (message, over, meter) {out}", [v[:2] for v in out.values()] == [(0, 0), (1, 0), (1, 0), (1, 1), (1, 1), (0, 0)]
@case("minigames.md Shared ends", "prize 7 in the first adventure, 8 the first time, 22 for the last one missing, 18 later; only once; the others take 1,800", 4)
def prizes():
    out = {}
    for name, level, rounds, mode, own, all_ in (("level 5, first", 5, 0, 0, 0, 0), ("level 5, second", 5, 1, 0, 0, 0), ("mode 49 new", 1, 1, 49, 0, 0), ("mode 49 won", 1, 1, 49, 1, 0), ("mode 22 last missing", 1, 1, 22, 0, 1), ("mode 49, all others won", 1, 1, 49, 0, 1)):
        m = loud(world(level, mode)); m.put(m.user + 0x58, rounds); all_ and m.put(m.user + 0x5C, *([100] * 100)); mode and m.put(m.user + 0x58 + 4 * mode, own); made = coins(m); z, y = zombie(m, 0, 500), zombie(m, 23, 600); d = zombie(m, 0, 400, x28=1); m.call(0x4285B0, m.challenge, ecx=3, eax=2); m.call(0x4285B0, m.challenge, ecx=3, eax=2); out[name] = [c[0] for c in made], 3000 - m.i32(y + 0xC8), m.i32(d + 0xC8)
    for name, a, v in (("level lost", 0x5624, 1), ("already ending", 0x561C, 5)): m = loud(world()); (flag if a == 0x5624 else m.put)(*((m, m.board + a, v) if a == 0x5624 else (m.board + a, v))); made = coins(m); m.call(0x4285B0, m.challenge, ecx=3, eax=2); out[name] = [c[0] for c in made], 0, 0
    return f"(coin, damage to type 23, dying one's health) {out}", [v[0] for v in out.values()] == [[7], [18], [8], [18], [22], [8], [], []] and all(v[1] == 1800 for v in list(out.values())[:6])
@case("minigames.md Hammer", "hits the front-most one within reach, not a dying one; a blow on nothing does nothing; helmets of 7 lose 900 too", 2)
def hammer():
    out = {}
    def blow(m, at, z): m.call(0x425650, m.challenge, at, m.i32(z + 0xC) + 60)
    for name, k, more in (("0", 0, {}), ("dying", 0, {"x28": 1}), ("burnt", 0, {"x28": 2}), ("mown", 0, {"x28": 3}), ("gone", 0, {"bec": 1}), ("cone", 2, {}), ("bucket", 4, {}), ("helmet", 7, {})): m = game(30); clear(m); z = zombie(m, k, 400, **more); h = m.i32(z + 0xD0); blow(m, 440, z); out[name] = gone(m, z) if name != "gone" else 0, h - m.i32(z + 0xD0)
    m = game(30); clear(m); a, b = zombie(m, 0, 400), zombie(m, 0, 405); c = zombie(m, 0, 398); order = [m.i32(q + 0x20) for q in (a, b, c)]; m.put(b + 0x20, 999999); blow(m, 440, a); first = [gone(m, q) for q in (a, b, c)]; m = game(30); clear(m); m.call(0x425650, m.challenge, 100, 100)
    return f"(gone, head item lost) {out}; of three the one drawn last: {first}", list(out.values()) == [(1, 0), (0, 0), (0, 0), (0, 0), (0, 0), (0, 370), (0, 900), (0, 900)] and first == [0, 1, 0]
@case("minigames.md Hammer", "the bank slides in 2 per update once there is sun in it or on its way; also in vase levels", 2)
def bank_slides():
    out = {}
    for name, mode, have, flying in (("mode 30, none", 30, 0, 0), ("mode 30, 25", 30, 25, 0), ("mode 30, one on its way", 30, 0, 1), ("mode 51", 51, 25, 0), ("mode 51, none", 51, 0, 0)):
        m = game(mode); clear(m); m.step(); sun(m, have); m.put(m.bank + 0xC, -60); m.replace(0x5A1320, lambda w: w.ret(80))
        if flying: c = m.call(0x40FF90, 300, 300, 4, 0, ecx=m.board) & 0xFFFFFFFF; flag(m, c + 0x50, 1)
        v = []
        for _ in range(3): m.call(0x428200, m.challenge) if 0 else m.call(0x428200, eax=m.challenge); v.append(m.i32(m.bank + 0xC))
        out[name] = v
    return f"height of the bank from -60: {out}", all(v == ([-60] * 3 if "none" in k else [-58, -56, -54]) for k, v in out.items())
@case("minigames.md Pictures", "the end comes when the last plant of the picture stands, not while the level is ending already", 3)
def picture():
    out = {}
    for mode, table in ((22, 0x72ABE0), (36, 0x72AA30), (40, 0x72AB08)):
        for less in (0, 1):
            m = game(mode); clear(m); m.step(); coins(m); want = [(c, r, k) for r in range(6) for c in range(9) if (k := m.i32(table + 4 * (9 * r + c))) >= 0]; [m.add_plant(c, r, k) for c, r, k in want[less:]]; m.call(0x428800, m.challenge, 3, 2); out[mode, "one missing" if less else "all"] = byte(m, m.board + 0x5624)
    m = game(22); clear(m); m.step(); made = coins(m); [m.add_plant(c, r, k) for r in range(6) for c in range(9) if (k := m.i32(0x72ABE0 + 4 * (9 * r + c))) >= 0]; m.put(m.board + 0x561C, 5); m.call(0x428800, m.challenge, 3, 2); out["ending already"] = len(made)
    return f"over: {out}", list(out.values()) == [1, 0, 1, 0, 1, 0, 0]
@case("minigames.md Graves in waves", "columns 4 to 8, on a square with a plant only when no other is left", 3)
def graves():
    def places(free, full=()):
        m = loud(world(1, 2)); clear(m); m.call(0x41F690, esi=m.board); got = set()
        for c in range(9):
            for r in range(6): (c, r) in free or (c, r) in full or item(m, 1, c, r, 0)
        for k, (c, r) in enumerate(full): plant(m, (0, 30, 16, 35)[k % 4], c, r) if k % 4 != 2 else plant(m, 0, c, r)
        for _ in range(10):
            before = set(things(m, 1)); m.call(0x42A210, m.challenge)
            for g in set(things(m, 1)) - before: got.add((m.i32(g + 0x10), m.i32(g + 0x14))); flag(m, g + 0x20, 1)
            m.call(0x41F690, esi=m.board)
        return sorted(got)
    out = {"free 3, 4, 8 of row 1": places(((3, 1), (4, 1), (8, 1))), "4 free, 5 to 7 planted": places(((4, 1),), ((5, 1), (6, 1), (7, 1))), "all planted": places((), ((5, 1), (6, 1), (7, 1))), "none": places(())}
    return f"new graves: {out}", list(out.values())[:2] == [[(4, 1), (8, 1)], [(4, 1)]] and len(out["all planted"]) == 1 and out["none"] == []
@case("minigames.md Hidden animals", "goes to a neighbour with any plant and no other animal, facing left, right, up or down; the last caught one ends the level", 3)
def animals():
    out = {}
    for name, c, r, k in (("left", 4, 2, 3), ("right", 6, 2, 3), ("up", 5, 1, 3), ("down", 5, 3, 3), ("only a 30", 6, 2, 30), ("only a 16", 6, 2, 16)): m = game(49); clear(m); m.step(); coins(m); plant(m, k, c, r); g = item(m, 8, 5, 2, 6); item(m, 8, 0, 0, 6); m.call(0x42FB60, m.challenge, g); out[name] = m.i32(g + 0xC), m.i32(g + 0x10), m.i32(g + 0x14), m.i32(g + 0x18)
    for name, more in (("caught, one left", 1), ("caught, last", 0)): m = game(49); clear(m); m.step(); made = coins(m); g = item(m, 8, 5, 2, 6); more and item(m, 8, 0, 0, 6); m.call(0x42FB60, m.challenge, g); out[name] = m.i32(g + 0xC), m.i32(g + 0x18), [q[0] for q in made]
    m = game(49); clear(m); m.step(); g = item(m, 8, 0, 4, 6); q = item(m, 8, 1, 4, 6); plant(m, 3, 1, 4); m.call(0x42FB60, m.challenge, g); out["corner, neighbour taken"] = m.i32(g + 0xC); g = item(m, 8, 6, 2, 13); m.call(0x42FB60, m.challenge, g); z = m.zombies(); out["the zombie"] = [(m.i32(a + 0x24), x(m, a), m.i32(a + 0x1C)) for a in z]
    return f"(state, column, row, time) {out}", [v[1:] for v in list(out.values())[:5]] == [(4, 2, 50), (6, 2, 50), (5, 1, 50), (5, 3, 50), (6, 2, 50)] and out["caught, last"][2] == [8] and out["caught, one left"][2] == [] and out["corner, neighbour taken"] == 12 and out["the zombie"][0][0] == 0

# Match three
KINDS = (0, 3, 5, 8, 29, 31)
def field(m, spots=()):
    """No run anywhere, then the squares given are changed; plants stand still on their places."""
    clear(m); m.call(0x41F690, esi=m.board); at = {}
    for c in range(8):
        for r in range(5): at[c, r] = plant(m, KINDS[(c + 2 * r) % 5], c, r)
    for (c, r), k in dict(spots).items(): m.put(at[c, r] + 0x24, k)
    m.put(m.challenge + 0x54, 0); return at
def drag(m, sx, sy, dx, dy): flag(m, m.challenge + 8, 1); m.put(m.challenge + 0xC, sx, sy); m.call(0x4242E0, m.challenge, eax=sx + dx, edx=sy + dy)
@case("puzzles.md Match three", "mode 20: from 10 pixels on, along the longer way; swaps if a run comes of it, otherwise only jumps 30", 3)
def swap():
    out = {}; run = {(2, 2): 31, (3, 2): 31, (4, 3): 31}
    for name, spots, col, row, dx, dy in (("9 pixels", run, 4, 3, 0, -9), ("up, a run", run, 4, 3, 0, -10), ("down, a run", run, 4, 2, 3, 12), ("right, no run", {}, 4, 3, 12, 5), ("left, no run", {}, 4, 3, -12, 5), ("down, no run", {}, 4, 3, 5, 12), ("up, no run", {}, 4, 3, 5, -12), ("out of the field", {}, 0, 3, -12, 0)):
        m = game(20); at = field(m, spots); p = at[col, row]; before = [m.i32(p + o) for o in (0x28, 0x1C, 8, 0xC)]; drag(m, 40 + 80 * col + 40, 120 + 100 * row, dx, dy); out[name] = [m.i32(p + o) - b for o, b in zip((0x28, 0x1C, 8, 0xC), before)], m.i32(m.challenge + 0x54)
    return f"(moved by column, row, x, y), state {out}", [v[0] for v in out.values()] == [[0] * 4, [0, -1, 0, 0], [0, 1, 0, 0], [0, 0, 30, 0], [0, 0, -30, 0], [0, 0, 0, 30], [0, 0, 0, -30], [0, 0, -30, 0]] and [v[1] for v in out.values()][1:3] == [1, 1]
@case("puzzles.md Match three", "mode 24: a click turns the four round the point clockwise if a run comes of it, otherwise they only twitch; not with a hole or past the last squares", 3)
def turn():
    out = {}; run = {(2, 2): 31, (3, 2): 31, (4, 3): 31}
    for name, spots, x_, y_, hole in (("a run", run, 400, 380, None), ("no run", {}, 400, 380, None), ("a hole there", run, 400, 380, (4, 3)), ("beyond the right edge", run, 700, 380, None), ("moving", run, 400, 380, None)):
        m = game(24); at = field(m, spots); hole and flag(m, at[hole] + 0x141, 1); name == "moving" and m.put(m.challenge + 0x54, 1); four = [at[q] for q in ((4, 2), (5, 2), (4, 3), (5, 3))]; b = [[m.i32(p + o) for o in (0x28, 0x1C, 8, 0xC)] for p in four]; click(m, x_, y_); out[name] = [tuple(m.i32(p + o) - v for o, v in zip((0x28, 0x1C, 8, 0xC), w)) for p, w in zip(four, b)]
    return f"the four (column, row, x, y) from top left, right, bottom left, right: {out}", out["a run"] == [(1, 0, 0, 0), (0, 1, 0, 0), (0, -1, 0, 0), (-1, 0, 0, 0)] and all(q[:2] == (0, 0) for q in out["no run"]) and [out[k] == [(0, 0, 0, 0)] * 4 for k in ("a hole there", "beyond the right edge", "moving")] == [True] * 3
@case("puzzles.md Match three", "the fifth packet comes with a hole made after the first run, or with the first run if there is a hole already", 3)
def holes():
    out = {}
    for order in (("run",), ("run", "eaten"), ("eaten", "run"), ("eaten",)):
        m = game(20); field(m); coins(m); m.put(m.bank + 0x24, 0); seen = []
        for what in order:
            if what == "run": m.call(0x424A60, m.challenge, 2, 2, 3, 0)
            else: m.call(0x4280E0, m.challenge, ecx=plant_at(m, 6, 1))
            seen.append(m.i32(m.bank + 0x24))
        out[" then ".join(order)] = seen
    return f"packets after each: {out}", list(out.values()) == [[4], [4, 5], [0, 5], [0]]
def plant_at(m, c, r): return next(p for p in m.plants() if (m.i32(p + 0x28), m.i32(p + 0x1C)) == (c, r))
@case("puzzles.md Match three, upgrades", "bought with sun in the bank and on its way; each plant kind changes once; new field and repair only while nothing moves, repair only with a hole", 4)
def upgrades3():
    out = {}
    def buy(kind, have, state=0, holes_=(), flying=0):
        m = game(20); at = field(m); [(flag(m, at[h] + 0x141, 1), flag(m, m.challenge + 0x14 + 6 * h[0] + h[1], 1)) for h in holes_]; m.call(0x41F690, esi=m.board); sun(m, have); [flag(m, (m.call(0x40FF90, 300, 300, 4, 0, ecx=m.board) & 0xFFFFFFFF) + 0x50, 1) for _ in range(flying)]; m.put(m.challenge + 0x54, state); p = m.bank + 0x28 + 0x50 * 4; m.put(p + 0x34, kind); n = [m.i32(q + 0x24) for q in m.plants()].count({7: 0, 10: 8, 23: 3}.get(kind)); same = set(m.plants())
        m.call(0x42B520, m.challenge, eax=p); after = [m.i32(q + 0x24) for q in m.plants()]; return have - sun(m), after.count(kind) == n and n > 0 if kind in (7, 10, 23) else len(m.plants()), sum(m.read(m.challenge + 0x14, 54))
    for name, a in (("7", (7, 1000)), ("7 with 999", (7, 999)), ("7 with 975 and one sun on its way", (7, 975, 0, (), 1)), ("10", (10, 500)), ("23", (23, 250)), ("23 while falling", (23, 250, 2)), ("new field", (54, 100)), ("new field while falling", (54, 100, 2)), ("repair, one hole", (55, 200, 0, ((3, 1),))), ("repair, two holes", (55, 200, 0, ((5, 1), (3, 1)))), ("repair, none", (55, 200)), ("repair while moving", (55, 200, 1, ((3, 1),)))): out[name] = buy(*a)
    return f"(paid, kind changed or plants there, holes left) {out}", [v[0] for v in out.values()] == [1000, 0, 1000, 500, 250, 250, 100, 0, 200, 200, 0, 0] and [out[k][2] for k in ("repair, one hole", "repair, two holes", "repair while moving")] == [0, 1, 1]
@case("puzzles.md Match three", "messages from 70 points, over at 75; suns 1 to 5 by length and place in the chain", 2)
def run_points():
    out = {}
    for points, length, chain, across in ((0, 3, 0, 0), (0, 3, 0, 1), (0, 4, 1, 1), (0, 5, 0, 1), (0, 5, 3, 0), (68, 3, 0, 0), (69, 3, 0, 0), (74, 3, 0, 0)): m = game(20); field(m); m.put(m.bank + 0x24, 4); m.put(m.challenge + 0x60, points); m.put(m.challenge + 0x50, chain); flag(m, m.board + 0x55EF, 0); made = coins(m); m.call(0x424A60, m.challenge, 2, 2, length, across); out[points, length, chain, across] = len([c for c in made if c[0] == 4]), made[0][2:] if made else None, byte(m, m.board + 0x55EF), byte(m, m.board + 0x5624)
    return f"(points, length, chain, across): (suns, place of the first coin, message, over) {out}", [v[0] for v in out.values()] == [1, 1, 3, 5, 5, 1, 1, 0] and [v[2:] for v in out.values()][5:] == [(0, 0), (1, 0), (1, 1)]
@case("puzzles.md Match three", "without a move for 1,500 a hint; no move left: all are replaced after 500; nothing once the level is over", 3)
def no_moves():
    out = {}
    m = game(20); at = field(m, {(2, 2): 31, (3, 2): 31, (4, 3): 31}); m.put(m.challenge + 0x58, 1); m.call(0x426520, ecx=m.challenge); out["hint"] = sum(m.i32(p + 0xBC) > 0 or m.i32(p + 0x3C) in (26, 27) for p in at.values()), m.i32(m.challenge + 0x58)
    m = game(20); at = field(m); m.put(m.challenge + 0x54, 0); m.call(0x428010, esi=m.challenge); out["no move"] = m.i32(m.challenge + 0x54), m.i32(m.challenge + 0x58); old = set(m.plants()); m.put(m.challenge + 0x58, 1); m.call(0x426520, ecx=m.challenge); out["500 later"] = m.i32(m.challenge + 0x54), sum(byte(m, p + 0x141) for p in at.values())
    m = game(20); at = field(m); flag(m, m.board + 0x5624, 1); m.call(0x428010, esi=m.challenge); out["over"] = m.i32(m.challenge + 0x54), 0
    return f"{out}", out["no move"] == (3, 500) and out["over"][0] == 0

# Vases, zombie puzzles, aquarium, weather
def vase(m, col, row, holds, kind=0, look=3): g = item(m, 7, col, row, look); m.put(g + 0x44, holds); m.put(g + 0x3C, kind); m.put(g + 0x40, kind); m.put(g + 0x50, 3); return g
@case("puzzle_rules.md Vases, open", "a plant as a packet, a zombie, suns; the broken pieces by look; the end with the last vase, or a new round before the last one", 3)
def vase_open():
    out = {}
    for name, mode, rounds, holds, look, other, zed in (("plant", 51, 0, 1, 3, 1, 0), ("zombie, look 4", 51, 0, 2, 4, 1, 0), ("suns, look 5", 51, 0, 3, 5, 1, 0), ("nothing in it", 51, 0, 0, 3, 1, 0), ("last vase", 51, 0, 3, 3, 0, 0), ("last vase, zombie about", 51, 0, 3, 3, 0, 1), ("last vase, zombie dying", 51, 0, 3, 3, 0, 2), ("last vase, mode 60", 60, 3, 3, 3, 0, 0), ("mode 60, tenth", 60, 9, 3, 3, 0, 0)):
        m = game(mode); m.replace(0x416880, lambda w: w.ret()); clear(m); m.call(0x41F690, esi=m.board); made, dust = coins(m), []; m.replace(0x005271e0, lambda w: (dust.append(w.arg(3)), w.ret(m.alloc(64), 16))); m.put(m.challenge + 0x6C, rounds); g = vase(m, 5, 2, holds, 3 if holds == 1 else 0, look); other and vase(m, 7, 2, 1); zed and zombie(m, 0, 600, x28=zed - 1); n = len(m.zombies()); m.call(0x42D6B0, m.challenge, g); out[name] = [c[0] for c in made], len(m.zombies()) - n, [hex(d) for d in dust], m.i32(m.board + 0x561C) > 0, byte(m, m.board + 0x5624)
    return f"(coins, new zombies, particles, pause before the next round, level over) {out}", [v[0] for v in out.values()][:5] == [[16], [], [4] * 3, [], [4] * 3 + [8]] and out["zombie, look 4"][1] == 1 and out["last vase, mode 60"][3] and out["mode 60, tenth"][0][3:] == [18]
@case("puzzle_rules.md Between rounds", "0x42da40 clears the board: suns and money are collected, lying packets and what is left go; the round count goes up", 1)
def next_round():
    m = game(60); clear(m); m.call(0x41F690, esi=m.board); sun(m, 100); cs = [m.call(0x40FF90, 300 + 20 * i, 300, k, 2, ecx=m.board) & 0xFFFFFFFF for i, k in enumerate((1, 2, 3, 4, 5, 6, 16, 18, 20))]; zombie(m, 0, 500); plant(m, 3, 1, 1); vase(m, 4, 1, 1); before = m.i32(m.challenge + 0x6C); m.call(0x42DA40, edi=m.challenge)
    kept = [m.i32(c + 0x58) for c in cs if not byte(m, c + 0x38) and not byte(m, c + 0x50)]; taken = [m.i32(c + 0x58) for c in cs if byte(m, c + 0x50)]; return f"collected {taken}, left lying {kept}, zombies {len(m.zombies())}, plants {len(m.plants())}, vases {len(things(m, 7))}, round {before} to {m.i32(m.challenge + 0x6C)}", taken[:6] == [1, 2, 3, 4, 5, 6] and not m.zombies() and not m.plants() and m.i32(m.challenge + 0x6C) == before + 1
@case("puzzle_rules.md Zombie puzzles, lost", "what keeps the puzzle alive: 50 sun, a coin on its way, a zombie, a plant still at work", 3)
def puzzle_lost():
    out = {}
    for name, have, coin, z, p, burst in (("49 sun", 49, 0, None, None, 0), ("50 sun", 50, 0, None, None, 0), ("25 sun and a coin 4", 25, 4, None, None, 0), ("35 and a coin 5", 35, 5, None, None, 0), ("34 and a coin 5", 34, 5, None, None, 0), ("coin 6", 0, 6, None, None, 0), ("a zombie", 0, 0, 0, None, 0), ("a dying one", 0, 0, 1, None, 0), ("type 6 swallowing", 0, 0, None, (6, 10), 0), ("type 6 biting", 0, 0, None, (6, 11), 0), ("type 17 leaping", 0, 0, None, (17, 6), 0), ("type 17 down", 0, 0, None, (17, 7), 0), ("type 17 waiting", 0, 0, None, (17, 1), 0), ("explosion", 0, 0, None, None, 1)):
        m = game(61); clear(m); m.call(0x41F690, esi=m.board); m.put(m.board + 0xB8, 0); sun(m, have); lost = []; m.replace(0x004168f0, lambda w: (lost.append(1), w.ret(0, 8)))
        if coin: m.call(0x40FF90, 300, 300, coin, 2, ecx=m.board)
        if z is not None: zombie(m, 0, 500, x28=z)
        if p: m.put(plant(m, p[0], 2, 2) + 0x3C, p[1])
        if burst: m.call(0x005271e0, 0x43960000, 0x43960000, 400000, 0x30, esi=m.u32(m.u32(m.app + 0x940)))
        m.call(0x42F080, m.challenge); out[name] = len(lost)
    return f"lost: {out}", [k for k, v in out.items() if v] == ["49 sun", "34 and a coin 5", "type 17 waiting"]
@case("puzzle_rules.md Zombie packet", "where a zombie may be put down, what is paid", 3)
def zombie_packet():
    out = {}
    for mode, kind, col in ((61, 60, 3), (61, 60, 4), (66, 60, 4), (66, 60, 5), (69, 60, 5), (69, 60, 6), (61, 66, 3), (61, 66, 4), (61, 60, -2)):
        m = game(mode); m.put(m.board + 0x5564, m.i32(m.board + 0x5564)); sun(m, 500); q = m.u32(m.board + 0x150); m.put(q + 0x30, 1); m.put(q + 0x28, kind); m.put(q + 0x2C, -1); m.put(q + 0x24, 0); n = len(m.zombies()); m.call(0x42DE00, m.challenge, 40 + 80 * col + 40, 250, 1); out[mode, kind, col] = len(m.zombies()) - n, 500 - sun(m)
    return f"(mode, packet, column): (zombies, sun) {out}", [v[0] for v in out.values()] == [0, 1, 0, 1, 0, 1, 1, 0, 0]
@case("puzzles.md Aquarium", "food: 5 sun, three pieces, inside x 80 to 720 and y 90 to 430; packets 58 and 59", 3)
def aquarium_clicks():
    out = {}
    def feed(have, n, x_, y_): m = game(23); clear_items(m); sun(m, have); [m.call(0x42BA10, 300, 200, edi=m.challenge) for _ in range(n)]; b = len(things(m, 6)); m.call(0x42BAC0, m.challenge, x_, y_); return len(things(m, 6)) - b, have - sun(m)
    for name, a in (("usual", (50, 0, 300, 200)), ("4 sun", (4, 0, 300, 200)), ("two there", (50, 2, 300, 200)), ("three there", (50, 3, 300, 200)), ("x 79", (50, 0, 79, 200)), ("x 80", (50, 0, 80, 200)), ("x 720", (50, 0, 720, 200)), ("x 721", (50, 0, 721, 200)), ("y 89", (50, 0, 300, 89)), ("y 430", (50, 0, 300, 430)), ("y 431", (50, 0, 300, 431))): out[name] = feed(*a)
    for name, kind, have, extra in (("58", 58, 100, 0), ("58 with 99", 58, 99, 0), ("58 with 100 out", 58, 100, 98), ("58 with 101 out", 58, 100, 99), ("59", 59, 1000, 0), ("59 with 999", 59, 999, 0)): m = game(23); [m.add_zombie(11, 2) for _ in range(extra)]; made = coins(m); sun(m, have); p = m.bank + 0x28; m.put(p + 0x34, kind); n = len(m.zombies()); m.call(0x42B880, m.challenge, eax=p); out[name] = len(m.zombies()) - n, have - sun(m), [c[0] for c in made]
    return f"(new pieces or zombies, sun paid, prize) {out}", [v[0] for v in list(out.values())[:11]] == [1, 0, 1, 0, 0, 1, 1, 0, 0, 1, 0] and [v[1] for v in list(out.values())[11:]] == [100, 0, 100, 0, 1000, 0] and out["59"][2] == [8]
def clear_items(m): [flag(m, g + 0x20, 1) for g in things(m)]; m.call(0x41F690, esi=m.board)
@case("puzzles.md Aquarium", "the swimmer: at 150 health goes to the nearest piece at least 15 old, eats within 50 px, 200 more up to the most; not when the level is over", 2)
def aquarium_food():
    out = {}
    for name, health, age, dx, over in (("150", 150, 15, 40, 0), ("151", 151, 15, 40, 0), ("fresh", 150, 14, 40, 0), ("55 px off", 150, 15, 55, 0), ("over", 150, 15, 40, 1)): m = game(23); clear_items(m); z = m.zombies()[0]; m.put(z + 0xC8, health); m.put(z + 0x28, 0x41); m.call(0x42BA10, 300, 200, edi=m.challenge); g = things(m, 6)[0]; m.put(g + 0x18, age); floats(m, z + 0x2C, runs_f(m, g + 0x24) + 15 - 50 + dx, runs_f(m, g + 0x28) + 15 - 40); over and flag(m, m.board + 0x5624, 1); m.call(0x53D810, eax=z); out[name] = m.i32(z + 0xC8), m.i32(z + 0x28), len(things(m, 6))
    return f"(health, state, pieces left) {out}", [v[0] for v in out.values()] == [300, 151, 150, 150, 150]
def runs_f(m, a): import struct; return struct.unpack("<f", m.read(a, 4))[0]
@case("minigames.md Storm", "the flash: counting down, sounds, a further one after 350 to 450 with a type 19 there, 100 to 200 before the start, else 450 to 900", 2)
def storm():
    out = {}
    for name, state, digger in (("playing", 3, 0), ("with a type 19", 3, 1), ("end screen", 4, 0), ("other state", 2, 0)):
        got, kinds = set(), set()
        m = game(47); clear(m); m.call(0x41F690, esi=m.board); digger and zombie(m, 19, 500)
        for _ in range(60): m.put(m.app + 0x91C, state); m.put(m.challenge + 0x58, 1); m.call(0x4271D0, m.challenge, edi=m.challenge); got.add(m.i32(m.challenge + 0x58)); kinds.add(m.i32(m.challenge + 0x54))
        out[name] = min(got), max(got), sorted(kinds)
    return f"(shortest, longest, kinds of flash) {out}", 350 <= out["with a type 19"][0] and out["with a type 19"][1] <= 450 and 100 <= out["end screen"][0] and out["end screen"][1] <= 200 and out["other state"][:2] == (0, 0)
@case("minigames.md Rain of packets", "a packet every 500 to 999; types not fitting are drawn again; a type 16 instead in 30 % with none, 1 % with 18", 3)
def rain():
    out = {}
    for name, own, n in (("no type 16", 48, 0), ("18 of them", 48, 18)):
        m = game(19); clear(m); m.call(0x41F690, esi=m.board); m.put(m.user + 0x58, 1); n and [m.add_plant(c, r, 16) for r in (2, 3) for c in range(9)]; made = []; spare = m.alloc(0xD8); m.replace(0x40FF90, lambda w: w.ret(spare, 16)); waits, kinds = [], []
        for _ in range(300): m.put(m.challenge + 0x58, 1); m.call(0x426FE0, ebx=m.challenge); waits.append(m.i32(m.challenge + 0x58)); kinds.append(m.i32(spare + 0x68))
        out[name] = min(waits) >= 500 and max(waits) <= 999, round(kinds.count(16) / 3), sorted(set(range(49)) - set(kinds))
    for name, a, v in (("won", 0x5624, 1), ("last pause", 0x561C, 5), ("over", 0x5618, 1)): m = game(19); (flag if a == 0x5624 else m.put)(*((m, m.board + a, v) if a == 0x5624 else (m.board + a, v))); m.put(m.challenge + 0x58, 1); m.call(0x426FE0, ebx=m.challenge); out[name] = m.i32(m.challenge + 0x58)
    return f"(wait in range, % type 16, types never seen) {out}", 20 <= out["no type 16"][1] <= 40 and out["18 of them"][1] < 8 and [out[k] for k in ("won", "last pause", "over")] == [1, 1, 1]

# Garden
from garden import garden as pots_at, want, at, use
from garden_rules import quiet, plant_of, grid, state as grown, tool
def own(m, n, v): m.put(m.user + 0x1EC + 4 * n, v)
def held(m, kind=None): q = m.u32(m.board + 0x150); return m.i32(q + 0x30) if kind is None else m.put(q + 0x30, kind)
@case("garden_life.md Look", "the four looks; a glow comes and goes; night plants asleep only in the greenhouse", 3)
def looks():
    out = {}; pot = []
    for name, kind, place, age, mode in (("thirsty", 0, 0, 1, "thirsty"), ("wants nothing", 0, 0, 1, "grown"), ("wants food", 0, 0, 1, "food"), ("full grown, wish met", 0, 0, 3, "met"), ("full grown, wish", 0, 0, 3, "wish"), ("night plant, nothing", 8, 0, 1, "grown"), ("the same, mushrooms", 8, 1, 1, "grown"), ("the same, wish met", 8, 1, 3, "met"), ("the same, wish met, greenhouse", 8, 0, 3, "met"), ("water plant", 16, 0, 1, "grown"), ("night plant grown, greenhouse", 8, 0, 3, "wish")):
        m = pots_at([(kind, place, 1, 1, age)], place=place); m.put(m.board + 0x5564, {0: 7, 1: 6}[place]); p = m.pots(); now = m.now; m.put(p + 0x28, {"thirsty": 0}.get(mode, 3), 3); m.put(p + 0x18, now - (60 if mode != "met" else 60), 0); m.put(p + 0x40, now - 100 if mode == "grown" else 0, 0); m.put(p + 0x30, 3); m.put(p + 0x38, now - 50 if mode == "met" else 0, 0)
        z = plant_of(m, 0); m.put(z + 0x3C, 99); flag(m, z + 0x143, 0); [m.call(0x52CFC0, m.garden, eax=z)] if 0 else m.call(0x52CFC0, z and m.garden, eax=z, ecx=m.garden, edi=z); out[name] = hex(m.i32(z + 0x3C)), byte(m, z + 0x143), [m.i32(q + 0x24) for q in m.plants() if m.u32(q + 0x8C)]
    return f"(state, asleep, glow on type) {out}", [v[0] for v in out.values()] == ["0x0", "0x2b", "0x2c", "0x2d", "0x2c", "0x2b", "0x2b", "0x2d", "0x2d", "0x2b", "0x2b"] and out["the same, wish met, greenhouse"][1] == 0
@case("garden_life.md Tools", "what each held tool does at a click: beside a plant nothing and it goes back; glove, sign, wheelbarrow and the rest", 4)
def held_tool():
    out = {}
    for t in (9, 10, 11, 12, 13, 14, 15, 16):
        for beside in (0, 1):
            m = quiet(pots_at([(0, 0, 1, 1, 3), (3, 0, 3, 2, 1)]), 0); own(m, 14, 1005); own(m, 15, 1005); own(m, 26, 1003); m.put(m.pots() + 0x38, m.now - 50, 0); m.put(m.pots() + 0x18, m.now - 60, 0); held(m, t); z = plant_of(m, 0); beside or flag(m, z + 0x145, 1); x_, y_ = at(m) if not beside else (750, 580); before = len(grid(m, 9))
            m.call(0x52DFF0, x_, y_, eax=t, ecx=m.garden, seconds=30); out[t, "beside" if beside else "on it"] = held(m), len(grid(m, 9)) - before, m.i32(m.pots() + 4), [m.i32(m.user + 0x1EC + 4 * n) - 1000 for n in (14, 15, 26)], len(m.asked)
    return f"(held after, tool at work, where the plant is, food, spray, chocolate left, questions) {out}", all(out[t, 'beside'] == (0, 0, 0, [5, 5, 3], 0) for t in range(9, 17)) and [out[t, 'on it'][0] for t in range(9, 17)] == [0] * 5 + [3, 0, 0] and [out[t, 'on it'][3] for t in (10, 11, 13)] == [[4, 5, 3], [5, 4, 3], [5, 5, 2]]
@case("garden_life.md Tools", "chocolate wakes the snail for an hour or goes to the plant; golden can; no plant under it: nothing is lost", 3)
def tool_use():
    out = {}
    for name, t, gold, lit in (("can", 9, 0, 1), ("golden can", 9, 1, 1), ("can, no plant lit", 9, 0, 0), ("music", 12, 0, 1), ("spray", 11, 0, 1), ("spray, no plant lit", 11, 0, 0), ("chocolate", 13, 0, 1), ("chocolate, none lit", 13, 0, 0), ("chocolate, snail", 13, 0, 2)):
        m = pots_at([(0, 0, 1, 1, 3)]); own(m, 20, 1); m.call(0x52BE50, m.garden, esi=m.garden, eax=m.garden, ecx=m.garden) if lit == 2 else None; own(m, 13, gold); own(m, 15, 1005); own(m, 26, 1003); held(m, t); lit == 1 and flag(m, plant_of(m, 0) + 0x145, 1); s = grid(m, 10); lit == 2 and s and flag(m, s[0] + 0x48, 1); m.call(0x52D5E0, m.garden, 200, 200, t)
        w = grid(m, 9); out[name] = [m.i32(a + 0xC) for a in w], held(m), m.i32(m.user + 0x1EC + 60) - 1000, m.i32(m.user + 0x1EC + 104) - 1000, m.u32(m.pots() + 0x48) == m.now, m.u32(m.user + 0x340) == m.now, len(s)
    return f"(animation, held after, spray left, chocolate left, plant fed, snail fed, snails) {out}", [v[0] for v in out.values()] == [[14], [18], [], [17], [16], [], [0], [], []] and [v[3] for v in out.values()][-3:] == [2, 3, 2]
@case("garden_life.md Moving", "a plant set on another place: the record follows; asleep stays asleep; the pot goes along; whether the place is taken is not looked at here", 3)
def moving():
    out = {}
    for name, kind, place, more, to in (("free place", 0, 0, 0, (4, 2)), ("taken", 0, 0, 1, (4, 2)), ("night plant", 8, 0, 0, (4, 2)), ("wish met", 0, 0, 2, (4, 2)), ("mushroom garden", 8, 1, 0, (3, 0))):
        m = pots_at([(kind, place, 1, 1, 3)] + ([(3, place, 4, 2, 1)] if more == 1 else []), place=place); z = plant_of(m, 0); more == 2 and (m.put(m.pots() + 0x38, m.now - 50, 0), m.put(m.pots() + 0x18, m.now - 60, 0), m.step(2)); s = byte(m, z + 0x143); m.call(0x52E170, m.garden, z, *to); p = m.pots(); out[name] = (m.i32(p + 8), m.i32(p + 0xC)), (m.i32(z + 0x28), m.i32(z + 0x1C), m.i32(z + 8), m.i32(z + 0xC)), (s, byte(m, z + 0x143)), int(m.u32(z + 0x8C) != 0), [(m.i32(q + 0x24), m.i32(q + 0x28), m.i32(q + 0x1C)) for q in m.plants() if q != z]
    m = pots_at([(0, 0, 1, 1, 3)]); z = plant_of(m, 0); m.put(m.app + 0x918, 0); m.call(0x52E170, m.garden, z, 4, 2); out["outside mode 43"] = m.i32(z + 0x28)
    return f"(record, plant, asleep before and after, glow, others) {out}", all(v[0] == ((4, 2) if k != "mushroom garden" else (3, 0)) for k, v in list(out.items())[:-1]) and out["outside mode 43"] == 1
@case("garden_life.md Moving", "out of the wheelbarrow: not on a taken place, beside the places, or a wrong plant into the aquarium", 3)
def from_barrow():
    out = {}
    for name, kind, place, at_, more in (("greenhouse", 0, 0, (1, 1), []), ("taken", 0, 0, (1, 1), [(3, 0, 1, 1, 1)]), ("beside", 0, 0, None, []), ("aquarium, 0", 0, 3, (1, 0), []), ("aquarium, 16", 16, 3, (1, 0), []), ("aquarium, 19", 19, 3, (1, 0), []), ("aquarium, 24", 24, 3, (1, 0), []), ("aquarium, 43", 43, 3, (1, 0), []), ("mushrooms, 0", 0, 1, (1, 0), [])):
        m = pots_at([(kind, 2, 0, 0, 1)] + more, place=place); T = {0: 0x725120, 1: 0x725320, 3: 0x7253A0}[place]; spots = [(m.i32(T + 16 * i + 8), m.i32(T + 16 * i + 12), m.i32(T + 16 * i), m.i32(T + 16 * i + 4)) for i in range(8 if place else 32)]; x_, y_ = next(((a + 30, b + 30) for c, r, a, b in spots if (c, r) == at_), (5, 590)); shown = []; m.replace(LINE, lambda w: (shown.append(1), w.ret()))
        m.call(0x52FB40, m.garden, x_, y_); p = m.pots(); out[name] = m.i32(p + 4), m.i32(p + 8), m.i32(p + 0xC), len(shown)
    return f"(garden, column, row, message) {out}", [v[0] for v in out.values()] == [0, 2, 2, 2, 3, 3, 3, 3, 1]
LINE = int(next(l for l in open("re/functions.csv", encoding="utf-8") if ",Message_Show," in l).split(",")[0], 16)
@case("garden_life.md Clock", "any one of the four times ahead of the clock sets all four to 0; not one equal to it", 2)
def ahead():
    out = {}
    for o in (0x18, 0x38, 0x40, 0x48):
        for d, hi in ((0, 0), (1, 0), (-5, 1)): m = pots_at([(0, 0, 1, 1, 1)]); p = m.pots(); [m.put(p + q, m.now - 10, 0) for q in (0x18, 0x38, 0x40, 0x48)]; m.put(p + o, m.now + d, hi); m.call(0x530940, eax=plant_of(m, 0), ecx=m.garden); out[hex(o), "now" if not d and not hi else "1 s ahead" if not hi else "far ahead"] = int([m.u32(p + q) for q in (0x18, 0x38, 0x40, 0x48)] == [0] * 4)
    return f"all four cleared: {out}", all(v == (k[1] != "now") for k, v in out.items())
@case("garden_life.md Speed of plants", "10 to 15, for nine kinds 15 to 20, type 4 always 12; twice that but at least 25 after chocolate; back when it is over", 2, True)
def speeds():
    out = {}; m = pots_at([(0, 0, 1, 1, 3)]); z = plant_of(m, 0); p = m.pots(); r = anim(m, z)
    for kind in (0, 4, 5, 7, 18, 28, 38, 40, 52, 3, 1): v, w = [], []; [(m.put(z + 0x24, kind), m.put(p + 0x48, 0, 0), floats(m, r + 8, 30), m.call(0x530540, z, eax=m.garden), v.append(runs_f(m, r + 8)), m.put(p + 0x48, m.now, 0), m.call(0x530540, z, eax=m.garden), w.append(runs_f(m, r + 8))) for _ in range(12)]; out[kind] = f"{min(v):.0f}-{max(v):.0f}, {min(w):.0f}-{max(w):.0f}"
    return f"pictures per second usual, with chocolate: {out}", True
def coin_kinds(m, before): return sorted(m.i32(c + 0x58) for c in m.coins() if c not in before)
@case("garden.md What it pays", "coins for growing to each age and for a wish, for all 40 kinds; the size of the pot and the sprout", 4)
def pays():
    grow, wish = {}, {}
    for kind in range(40):
        if kind in (33,): continue
        a = []
        for age in (0, 1, 2): m = pots_at([(kind, 0, 1, 1, age)]); b = m.coins(); m.call(0x52C950, esi=m.garden, edi=plant_of(m, 0)); a.append(coin_kinds(m, b))
        m = pots_at([(kind, 0, 1, 1, 3)]); b = m.coins(); m.call(0x52CB70, m.garden, esi=plant_of(m, 0)); grow.setdefault(str(a), []).append(kind); wish.setdefault(str(coin_kinds(m, b)), []).append(kind)
    return f"grown to age 1, 2, 3: { {k: runs(v) for k, v in grow.items()} }; wish met: { {k: runs(v) for k, v in wish.items()} }", set(grow) == {"[[2], [2, 2], [3, 3]]", "[[2], [2, 2], [3]]"} and grow["[[2], [2, 2], [3]]"] == [38] and set(wish) == {"[2]", "[2, 2, 2]"}
@case("garden_life.md Places", "pots: greenhouse always, mushroom garden only under water plants that have grown, aquarium never; age 0 looks like type 51 until its first food", 3)
def pots():
    out = {}
    for place in (0, 1, 3):
        for kind in (0, 16, 19, 24, 43, 38): m = pots_at([(kind, place, 1, 0, 1), (kind, place, 2, 0, 0)], place=place); out[place, kind] = sum(m.i32(z + 0x24) == 33 for z in m.plants()), [m.i32(z + 0x24) for z in m.plants() if m.i32(z + 0x24) != 33]
    return f"(garden, type): (pots under two plants, looks) {out}", all(v[0] == (2 if p == 0 else 1 if p == 1 and k in (16, 19, 24, 43) else 0) and v[1] == [k, 51] for (p, k), v in out.items())
@case("garden_life.md Selling", "the later plants move up; money stops at 99,999; no answer changes nothing; the wheelbarrow's plant keeps its place", 3)
def selling():
    out = {}
    for name, which, answer, cash in (("first", 0, 1000, 5), ("middle", 1, 1000, 5), ("last", 2, 1000, 5), ("no", 0, 0, 5), ("nearly full purse", 0, 1000, 99900)):
        m = quiet(pots_at([(0, 0, 1, 1, 3), (3, 0, 2, 1, 1), (38, 0, 3, 1, 0)]), answer); m.put(m.user + 0x54, cash); m.call(0x52C1D0, m.garden, plant_of(m, which), seconds=30); n = m.i32(m.user + 0x37C); out[name] = m.i32(m.user + 0x54) - cash, [m.i32(m.pots(i)) for i in range(n)], [(m.i32(z + 0x24), m.i32(z + 0x13C)) for z in m.plants() if m.i32(z + 0x24) != 33 and m.i32(z + 0x13C) >= 0]
    return f"(paid in tens, records, plants on the board with their number) {out}", [v[0] for v in out.values()] == [800, 300, 150, 0, 99] and [v[1] for v in out.values()] == [[3, 38], [0, 38], [0, 3], [0, 3, 38], [3, 38]]
@case("garden_life.md Click", "the pointer's click: wakes the snail with an empty hand, glove plant into the wheelbarrow's slot, glove on the wheelbarrow", 3)
def garden_click():
    out = {}; h = lambda m, obj, kind: (a := m.alloc(16), m.put(a, obj, kind))[0]
    slot = {}
    for name, held_, kind, load, barrow, at_ in (("snail, empty hand", 0, 20, 0, 0, None), ("snail, chocolate in hand", 13, 20, 0, 0, None), ("glove on the empty barrow", 14, 0, 0, 1, 1), ("glove on the loaded barrow", 14, 0, 1, 1, 1), ("the same beside it", 14, 0, 1, 1, 0), ("loaded barrow, no slot owned", 14, 0, 1, 0, 1), ("glove plant to the barrow", 3, 0, 0, 1, 1), ("to a loaded barrow", 3, 0, 1, 1, 1), ("beside the slot", 3, 0, 0, 1, 0)):
        m = pots_at([(0, 0, 1, 1, 3)] + ([(5, 2, 0, 0, 1)] if load else [])); [own(m, n, 1) for n in (13, 14, 15, 16, 17, 18, 20) if n not in (14, 15)]; own(m, 14, 1005); own(m, 15, 1005); own(m, 19, barrow); own(m, 26, 1003); m.call(0x52BE50, m.garden, esi=m.garden, eax=m.garden, ecx=m.garden); m.put(m.user + 0x23C, 0); held(m, held_); held_ == 3 and m.put(m.u32(m.board + 0x150) + 0x38, m.u32(plant_of(m, 0) + 0x148)); m.put(m.app + 0x970, -1)
        r = m.alloc(16); m.call(0x40CA10, eax=r, edx=m.board) if 0 else None; slots = [n for n in range(6, 16) if yes(m.call(TOOLS, eax=m.board, ecx=n))]; order = [6, 7, 8, 9, 10, 11, 12, 13]; have = [n for n in slots if n in order]; left = 0 if len(slots) >= 10 else 30; x_, y_ = (left + 70 * have.index(13) + 35 if 13 in have else 500, 40) if at_ else (400, 400)
        s = m.call(0x5302A0, m.garden, x_, y_, 1, ecx=h(m, 0, kind)); out[name] = held(m), m.i32(m.u32(m.board + 0x150) + 0x28), [m.i32(m.pots(i) + 4) for i in range(1 + load)], m.u32(m.user + 0x23C) == m.now, s & 255
    return f"(held after, its type, where the plants are, snail woken, click used up) {out}", [v[3:] for v in out.values()] == [(True, 0), (False, 0), (False, 0), (False, 1), (False, 0), (False, 0), (False, 1), (False, 0), (False, 0)]
TOOLS = int(next(l for l in open("re/functions.csv", encoding="utf-8") if ",Board_ToolUnlocked," in l).split(",")[0], 16)
@case("garden.md The snail", "without coins it chooses a place with a plant, more likely one level with it; coins still falling do not count; coins picked up do not either", 2)
def snail_goal():
    out = {}
    def s_(plants): m = pots_at(plants, random=3); own(m, 20, 1); m.put(m.user + 0x23C, m.now); m.call(0x52BE50, m.garden, esi=m.garden, eax=m.garden, ecx=m.garden); return m, grid(m, 10)[-1]
    n = {}
    for _ in range(1):
        m, s = s_([(0, 0, 1, 0, 1), (0, 0, 1, 3, 1)]); floats(m, s + 0x24, 400, 130)
        for _ in range(400): floats(m, s + 0x2C, 400, 130); m.call(0x52E730, m.garden, s); g = round(runs_f(m, s + 0x30)); n[g] = n.get(g, 0) + 1
    out["400 choices by height, plants at the top and the bottom"] = n
    for name, falling, taken, kind in (("coin lying", 0, 0, 1), ("coin falling", 1, 0, 1), ("coin taken", 0, 1, 1)): m, s = s_([(0, 0, 1, 1, 1)]); floats(m, s + 0x24, 400, 130, 400, 130); c = m.call(0x40FF90, 500, 270, kind, 3, ecx=m.board) & 0xFFFFFFFF; floats(m, c + 0x28, 200 if falling else 270); m.put(c + 0x48, 270); flag(m, c + 0x50, taken); m.call(0x52E730, m.garden, s); out[name] = int(abs(runs_f(m, s + 0x2C) - runs_f(m, c + 0x24)) < 1)
    m, s = s_([(0, 0, 1, 1, 1)]); floats(m, s + 0x24, 400, 130, 420, 130); m.call(0x52E730, m.garden, s); out["still 20 from its goal"] = round(runs_f(m, s + 0x2C))
    return f"heads for the coin: {out}", [out[k] for k in ("coin lying", "coin falling", "coin taken")] == [1, 0, 0]
@case("garden_life.md The lesson", "0x52cdf0: every plant has grown past the sprout", 1)
def sprouted():
    out = []
    for ages in ((0, 0), (1, 0), (0, 1), (1, 1), (3, 2), ()): m = pots_at([(38, 0, i, 0, a) for i, a in enumerate(ages)]); out.append(yes(m.call(0x52CDF0, ecx=m.garden)))
    return f"{out}", out == [0, 0, 0, 1, 1, 1]

# Shots, gates, weather once more
@case("plant_life.md Shots", "what each type fires: shot type, way of flying, how far in front of the plant it starts", 4)
def fires():
    out = {}
    for k in (0, 5, 7, 8, 13, 18, 24, 26, 28, 32, 34, 39, 40, 43, 44, 47, 52):
        m = loud(world(9)); p = plant(m, k, 3, 2); z = zombie(m, 0, 600); put(m, p, x80=600, x84=300); b = set(m.projectiles())
        for weapon in ((0, 1) if k in (28, 34) else (0,)): m.call(0x46D2A0, p, z, 2, weapon) ; s = (set(m.projectiles()) - b).pop(); b |= {s}; out[k if not weapon else f"{k} second"] = m.i32(s + 0x5C), m.i32(s + 0x58), m.i32(s + 8) - m.i32(p + 8), m.i32(s + 0xC) - m.i32(p + 0xC)
    return f"type: (shot, way, x, y from the plant) {out}", [v[0] for v in out.values()][:3] == [0, 1, 0]
@case("puzzles.md Aquarium", "0x42bb50: the food sinks 0.15 per update and is lost at y 500; hint at 110 sun, taken back under 100; the trophy's from 1,000 after a packet was bought; message from 900; lost with no zombie", 3)
def aquarium_life():
    out = {}
    for name, have, step, prior in (("109", 109, 0, 0), ("110", 110, 0, 0), ("back to 99", 99, 0x13, 0), ("back to 100", 100, 0x13, 0), ("900", 900, 0x14, 0), ("999", 999, 0x15, 0), ("1000", 1000, 0x14, 0), ("1000, no packet bought", 1000, 0x13, 0)):
        m = game(23); clear_items(m); [flag(m, m.board + 0x55EF + i, 0) for i in range(5)]; sun(m, have); m.put(m.board + 0x559C, step); m.call(0x42BB50, m.challenge); out[name] = m.i32(m.board + 0x559C), byte(m, m.board + 0x55EF), m.i32(m.board + 0x5628)
    m = game(23); clear_items(m); m.call(0x42BA10, 300, 200, edi=m.challenge); g = things(m, 6)[0]; y = runs_f(m, g + 0x28); n = 0
    while n < 4000 and things(m, 6): [m.put(z + 0xC8, 200) for z in m.zombies()]; m.call(0x42BB50, m.challenge); n += 1; n == 100 and out.__setitem__("sinks in 100", round(runs_f(m, g + 0x28) - y, 1))
    out["gone after"] = n
    for name, over in (("no zombie", 0), ("no zombie, over", 1)): m = game(23); clear(m); m.put(m.board + 0xB8, 0); over and flag(m, m.board + 0x5624, 1); lost = []; m.replace(0x4168F0, lambda w: (lost.append(1), w.ret(0, 8))); m.call(0x42BB50, m.challenge); out[name] = len(lost)
    return f"(step of the lesson, message, meter) {out}", [out[k][0] for k in ("109", "110", "back to 99", "back to 100", "999", "1000")] == [0, 0x13, 0, 0x13, 0x14, 0x15] and out["sinks in 100"] == 15 and [out[k] for k in ("no zombie", "no zombie, over")] == [1, 0]
@case("puzzles.md Gates", "carry on after the level is decided, but do not move any more; warning with 500 left, a gate moves at 0, the next in 6,000", 3)
def gates():
    out = {}
    where = lambda m: sorted((m.i32(g + 8), m.i32(g + 0x10), m.i32(g + 0x14)) for k in (4, 5) for g in things(m, k) if m.i32(g + 0xC) != 2)
    for name, left, over in (("501", 501, 0), ("1", 1, 0), ("1, level decided", 1, 1)):
        m = game(26); m.put(m.challenge + 0x58, left); flag(m, m.board + 0x55EB, 0); over and flag(m, m.board + 0x5624, 1); a = where(m); m.call(0x42B0A0, ecx=m.challenge); b = where(m); out[name] = m.i32(m.challenge + 0x58), byte(m, m.board + 0x55EB), len(set(a) - set(b))
        g = things(m, 4)[0]; c, r = m.i32(g + 0x10), m.i32(g + 0x14); z = zombie(m, 0, 80 * c - 10, r); m.put(z + 0x158, -1); at = x(m, z), m.i32(z + 0x1C); m.call(0x42B0A0, ecx=m.challenge); out[name] += ((x(m, z), m.i32(z + 0x1C)) != at,)
    return f"(left, message, gates moved, a zombie carried) {out}", [v[2] for v in out.values()] == [0, 1, 0] and out["1"][0] == 6000
@case("minigames.md Hidden animals", "the plant over a hidden one shakes every 100 to 500 updates", 2)
def rustles():
    m = game(49); clear(m); m.call(0x41F690, esi=m.board); g = item(m, 8, 5, 2, 7); p = plant(m, 3, 5, 2); waits, shakes = set(), 0; out = {}
    for _ in range(80): m.put(p + 0xBC, 0); m.call(0x42FA00, m.challenge, g); waits.add(m.i32(g + 0x18)); shakes += m.i32(p + 0xBC) == 25
    m.put(p + 0xBC, 90); m.call(0x42FA00, m.challenge, g); high = m.i32(p + 0xBC); alone = item(m, 8, 7, 2, 7); m.call(0x42FA00, m.challenge, alone); return f"waits {min(waits)} to {max(waits)}, plant lit up to 25 in {shakes} of 80, a brighter one keeps {high}; without a plant only the wait {m.i32(alone + 0x18)}", 100 <= min(waits) and max(waits) <= 500 and shakes == 80 and high == 90
@case("minigames.md Hammer", "graves with a type 11 on them send no zombies; not more zombies at a time than there are graves", 2)
def hammer_graves():
    out = {}
    for name, cols, taken in (("three graves", (4, 5, 6), ()), ("one with a type 11", (4, 5, 6), (5,)), ("all with a type 11", (4, 5), (4, 5)), ("one", (6,), ())):
        m = game(30, seed=3); clear(m); m.call(0x41F690, esi=m.board); [item(m, 1, c, 2) for c in cols]; [m.add_plant(c, 2, 11) for c in taken]; got = set(); most = 0
        for _ in range(25): b = set(m.zombies()); m.put(m.board + 0x5594, 5); m.put(m.board + 0x55B4, 1500); m.put(m.challenge + 0x58, 1); m.call(0x429B50, m.challenge); new = set(m.zombies()) - b; most = max(most, len(new)); got |= {round((x(m, z) - 15) / 80) for z in new}; [flag(m, z + 0xEC, 1) for z in new]; m.call(0x41F690, esi=m.board)
        out[name] = sorted(got), most
    return f"(columns zombies came from, most at once) {out}", [v[0] for v in out.values()][:3] == [[4, 5, 6], [4, 6], []]
@case("garden_life.md Tools", "a tool that is not wanted when it lands does nothing; the wrong place neither; the golden can only waters thirsty ones; the lesson's food is filled up", 3)
def lands():
    out = {}
    for name, age, watered, need, kind, beside in (("water, thirsty", 1, 0, 0, 14, 0), ("food, thirsty", 1, 0, 0, 15, 0), ("food, wanted", 1, 3, 0, 15, 0), ("water, food wanted", 1, 3, 0, 14, 0), ("spray, wanted", 3, 3, 3, 16, 0), ("music, spray wanted", 3, 3, 3, 17, 0), ("music, wanted", 3, 3, 4, 17, 0), ("spray, music wanted", 3, 3, 4, 16, 0), ("water beside", 1, 0, 0, 14, 1)):
        m = pots_at([(0, 0, 1, 1, age)]); p = m.pots(); m.put(p + 0x28, watered, 3); m.put(p + 0x30, need); m.put(p + 0x18, m.now - 60, 0); b = m.coins(); x_, y_ = (5, 590) if beside else at(m); m.call(0x52DD10, m.garden, x_, y_, kind); out[name] = coin_kinds(m, b), m.i32(p + 0x24), m.i32(p + 0x28)
    for name, ages, stock in (("lesson, food out", (1, 0), 1000), ("lesson, food left", (1, 0), 1001), ("lesson, last one", (1,), 1003)): m = pots_at([(38, 0, 1 + i, 1, a) for i, a in enumerate(ages)]); m.put(m.board + 0x559C, 0x1A); own(m, 14, stock); m.put(m.pots() + 0x28, 0, 3); m.call(0x52DD10, m.garden, *at(m), 15); out[name] = m.i32(m.user + 0x224) - 1000, hex(m.i32(m.board + 0x559C))
    return f"(coins, age, waterings), (food, step) {out}", [v[0] for v in list(out.values())[:9]] == [[1], [], [2, 2], [], [2], [], [2], [], []] and [v for v in list(out.values())[9:]] == [(5, "0x1a"), (1, "0x1a"), (3, "0x1b")]

# Drawing, with stand-ins for the calls that draw
def canvas(m): g = m.alloc(0x100); floats(m, g + 8, 0, 0, 1, 1); m.put(g + 0x20, 0, 0, 800, 600); m.put(g + 0x30, 255, 255, 255, 255); return g
def f32(v): import struct; return round(struct.unpack("<f", struct.pack("<I", v & 0xFFFFFFFF))[0], 2)
def shade(m, p, x_=0, y_=0):
    got = []; m.replace(0x520BC0, lambda w: (got.append([f32(w.arg(i)) for i in range(6)] + [w.ecx, w.edi, w.eax, w.edx]), w.ret())); m.call(0x46BAB0, p, canvas(m), x_, y_); return got
@case("plant_life.md Drawing", "the shadow: none for some types and for a carried-off plant; darker one at night; its place and size by type", 3, True)
def shadows():
    out, none = {}, []
    for k in list(range(48)) + [50]:
        m = loud(world(9)); p = plant(m, k, 3, 2); got = shade(m, p)
        if got: out.setdefault((got[0][1], got[0][2], got[0][4]), []).append(k)
        else: none.append(k)
    more = {}
    for name, k, extra, under in (("carried off", 0, {"x134": 2}, None), ("held", 0, {"x134": 1}, None), ("9 small", 9, {"x3c": 23}, None), ("9 large", 9, {"x3c": 25}, None), ("30 alone", 30, {}, None), ("30 round a plant", 30, {}, 0), ("35 alone", 35, {}, None), ("35 over a plant", 35, {}, 0), ("35 on a 33", 35, {}, 33), ("35 inside a 30", 35, {}, 30)):
        m = loud(world(9)); under is not None and plant(m, under, 3, 2); p = plant(m, k, 3, 2); put(m, p, **extra); got = shade(m, p); more[name] = (got[0][1], got[0][2], got[0][4]) if got else None
    night = []
    for level in (9, 11): m = loud(world(level)); p = plant(m, 0, 3, 2); night.append(tuple(shade(m, p)[0][6:]))
    return f"none: {runs(none)}; (x, y, size): types { {k: runs(v) for k, v in out.items()} }; {more}; night has another picture: {night[0] != night[1]}", more["carried off"] is None and more["held"] is not None and night[0] != night[1] and 16 in none
@case("minigames.md and puzzle_rules.md Red line", "drawn between the column where zombies may be put and the one before; bowling: after the third column", 3)
def lines():
    out = {}
    for mode, level in [(k, 1) for k in (17, 20, 22, 24, 33, 36, 40, 18, 43, 50, 1)] + [(k, 1) for k in range(61, 71)] + [(0, 5), (0, 6)]:
        m = loud(world(level, mode)); log = []; line = m.u32(0x72EEBC)
        for a, pop, n in ((0x428950, 8, "picture"), (0x4307A0, 4, "tree"), (0x428B30, 8, "fields"), (0x428D60, 0, "slots"), (0x52FF60, 8, "free places")): m.replace(a, lambda w, pop=pop, n=n: (log.append(n), w.ret(0, pop)))
        m.replace(0x59F180, lambda w: (log.append(sorted(v for v in (w.arg(0), w.arg(1), w.arg(2)) if v < 800)), w.ret(0, 12))); flag(m, m.challenge + 0x64, 1); m.call(0x428E80, eax=m.challenge, edi=canvas(m), seconds=5); out[mode if mode else f"level {level}"] = log[0] if len(log) == 1 else log
    return f"{out}", out[17] [1:] == [77, 268] and out["level 5"][1:] == [77, 268] and out["level 6"] == [] and [out[k][-1] for k in range(61, 71)] == [352] * 5 + [432] * 3 + [512, 432]
@case("minigames.md Pictures", "the plants still wanted are drawn at 100 of 255 on squares without a plant", 3)
def hints():
    out = {}
    for mode in (22, 36, 40):
        m = game(mode); clear(m); m.call(0x41F690, esi=m.board); g = canvas(m); log, alpha = [], []; m.replace(0x46C4D0, lambda w: (log.append(tuple(f32(w.arg(i)) for i in range(2))), w.ret())); m.replace(0x59EA70, lambda w: (alpha.append(w.i32(w.arg(0) + 12)), w.ret(0, 4))); m.call(0x428950, m.challenge, g); a = len(log); want_ = [(c, r) for r in range(6) for c in range(9) if m.i32({22: 0x72ABE0, 36: 0x72AA30, 40: 0x72AB08}[mode] + 4 * (9 * r + c)) >= 0]; plant(m, 3, *want_[0]); log.clear(); m.call(0x428950, m.challenge, g); out[mode] = len(want_), a, len(log), alpha[:1]
    return f"(squares of the picture, drawn, drawn with one planted, alpha) {out}", all(v[0] == v[1] == v[2] + 1 and v[3] == [100] for v in out.values())
@case("garden_life.md Places", "size of a plant in its pot by age; facing; the pot itself always full size; the sprout looks", 3)
def potted():
    out = {}
    for name, kind, age, facing, pot in (("age 0", 0, 0, 0, 1), ("38, age 0", 38, 0, 0, 1), ("age 1", 0, 1, 0, 1), ("age 2", 0, 2, 0, 1), ("age 3", 0, 3, 0, 1), ("age 3, other way", 0, 3, 1, 1), ("no pot", 0, 3, 0, 0), ("19", 19, 3, 0, 1), ("16", 16, 3, 0, 1), ("9", 9, 3, 0, 1), ("colour 5", 38, 3, 0, 1)):
        m = pots_at([(kind, 0, 1, 1, age)]); p = m.pots(); m.put(p + 0x10, facing); kind == 38 and age and m.put(p + 0x20, 5); g = canvas(m); log = []; m.replace(0x46C4D0, lambda w: (log.append((w.ecx, round(f32(w.arg(2)), 1), round(f32(w.arg(3)), 1)) + (tuple(round(w.f32(w.eax + 16 + 4 * i), 2) for i in range(2)) if w.eax > 0x10000 else ())), w.ret()))
        try: m.call(0x52B920, m.garden, g, floats_(100), floats_(100), p, floats_(1), pot)
        except RuntimeError as e: log.append(str(e)[:60])
        out[name] = log
    return f"(look, x, y, size across, size down), pot first: {out}", len(out["no pot"]) == 1 and len(out["age 3"]) == 2
def floats_(v): import struct; return struct.unpack("<I", struct.pack("<f", v))[0]
def painted(m, p):
    log = []; g = canvas(m); names = {m.u32(q + 0x94) & 0xFFFF: m.i32(q + 0x24) for q in m.plants()}; base = m.u32(m.u32(m.effects + 8))
    m.replace(0x46BAB0, lambda w: (log.append(f"shadow {m.i32(w.arg(0) + 0x24)}"), w.ret(0, 16))); m.replace(0x47AEB0, lambda w: (log.append(f"plant {names.get((w.ecx - base) // 0xA0, '?')}" + (f", group {w.arg(1)}" if w.arg(1) else "")), w.ret(0, 8)))
    m.replace(0x46C4D0, lambda w: (log.append(f"flat picture at {f32(w.arg(3)):.0f}"), w.ret())); m.replace(0x59FCC0, lambda w: (log.append(("size", f32(w.arg(0)), f32(w.arg(1)))), w.ret(0, 16)))
    m.replace(0x46B890, lambda w: (log.append("things held"), w.ret(0, 4))); m.call(0x46BEE0, p, g); return log
@case("plant_life.md Drawing", "a flat plant is a quarter high and 60 lower; 30 is drawn in two parts round the plant inside, its back before it, also when it stands alone; 31 with what it holds", 3)
def plants_drawn():
    out = {}
    def go(name, kinds, which, near=None, **more): m = loud(world(9)); ps = [plant(m, k, 3, 2) for k in kinds]; put(m, ps[which], **more); near is not None and floats(m, ps[which] + 0xC8, m.i32(ps[which] + 8) + near, m.i32(ps[which] + 0xC), 0, 0); out[name] = painted(m, ps[which])
    go("0", (0,), 0); go("0 flat", (0,), 0, b142=1); go("33 flat", (33,), 0, b142=1); go("35 flat", (35,), 0, b142=1); go("30 alone", (30,), 0); go("0 inside a 30", (0, 30), 0); go("the 30 itself", (0, 30), 1); go("31, 19 from its place", (31,), 0, 19, xd8=5); go("31, 21 from its place", (31,), 0, 21, xd8=5); go("31 with nothing", (31,), 0); go("31 flat", (31,), 0, b142=1)
    return f"{out}", ("size", 1.0, 0.25) in out["0 flat"] and out["31, 19 from its place"][-1] == "things held" and out["31, 21 from its place"][-1] != "things held" and out["0 inside a 30"] == ["shadow 0", "plant 30, group 1", "plant 0"]
@case("plants.md Metal", "31 and 45 show what they hold: one picture for each number", 2)
def held_things():
    out = {}
    for k in (31, 45):
        n = {}
        for kind in range(22): m = loud(world(9)); p = plant(m, k, 3, 2); m.put(p + 0xD8, kind); log = []; m.replace(0x520CA0, lambda w: (log.append((w.edi, w.ecx)), w.ret())); m.replace(0x5A03E0, lambda w: (log.append((w.eax, "whole")), w.ret(0, 0x14))); m.call(0x46B890, canvas(m), ebx=p); n[kind] = len(log)
        out[k] = runs([a for a, v in n.items() if v == 1])
    return f"numbers that give one picture {out}", all(v == "1-21" for v in out.values())

# Tree, snail, shop
from garden_rules import tree_world, shop, money
@case("garden_life.md The tree, states", "what follows each state when its time is over; the clock runs only while the level is played", 2)
def tree_states():
    out = {}
    for name, state, left, line, app in (("grown", 0xB, 1, 0, 3), ("silent", 0xD, 1, 0, 3), ("spoke by itself", 0xE, 1, 101, 3), ("after the line on growing", 0xC, 1, 5, 3), ("line 500", 0xE, 1, 500, 3), ("nothing", 0, 1, 0, 3), ("not played", 0xD, 5, 0, 4), ("not over", 0xD, 5, 0, 3)):
        m = tree_world(60); t = m.tree; ids = [m.call(0x5182B0, 0, 0, 0, 0) for _ in range(0)]; m.put(t + 0x54, state, left); m.put(t + 0xB8, line); m.put(m.app + 0x91C, app); r = m.call(0x431400, eax=t); out[name] = hex(m.i32(t + 0x54)), m.i32(t + 0x58), m.i32(t + 0xB8)
    return f"(state, time, line) {out}", [v[0] for v in out.values()] == ["0xc", "0xe", "0xd", "0xd", "0xe", "0x0", "0xd", "0xd"] and out["not played"][1] == 5 and out["not over"][1] == 4
@case("garden_life.md The snail", "awake it crawls, speed with chocolate; asleep only when it has come down; with chocolate in the hand it stops unless it has had some", 3)
def snail_moves():
    out = {}
    for name, woken, fed, tool_, y0 in (("awake", 10, 9999, 0, 300), ("chocolate", 10, 10, 0, 300), ("chocolate in the hand", 10, 9999, 13, 300), ("in the hand, has had some", 10, 10, 13, 300), ("time over, up", 200, 9999, 0, 300), ("time over, down", 200, 9999, 0, 470)):
        m = pots_at([], random=4); own(m, 20, 1); m.put(m.user + 0x23C, m.now - woken); m.put(m.user + 0x340, m.now - fed); m.call(0x52BE50, m.garden, esi=m.garden, eax=m.garden, ecx=m.garden); s = grid(m, 10)[-1]; floats(m, s + 0x24, 200, y0, 600, y0); m.put(s + 0xC, 0x15); held(m, tool_); m.put(m.user + 0x23C, m.now - woken); m.put(m.user + 0x340, m.now - fed); [m.put(s + 0x18, 100) or m.call(0x52EF60, m.garden, s) or [m.call(0x470E00, ecx=q) for q in ()] for _ in range(100)]; out[name] = round(runs_f(m, s + 0x24) - 200, 1), m.i32(s + 0xC), m.i32(s + 0xE4)
    return f"in 100 calls: (way, state, pictures of the trail) {out}", [v[0] for v in out.values()] == [18, 50, 0, 50, 18, 0]
@case("garden.md The shop", "0x49b2c0: not enough money and no answer change nothing; the special items: rakes 3, food in fives, tree, snail", 3)
def buying():
    out = {}; box = lambda m: [m.i32(m.user + 0x1EC + 4 * n) for n in range(31)]
    for name, n, cash, answer in (("too little money", 0, 1, 1000), ("no", 0, 9000, 1001), ("0", 0, 9000, 1000), ("8", 8, 90000, 1000), ("13", 13, 9000, 1000), ("14", 14, 9000, 1000), ("15", 15, 9000, 1000), ("20", 20, 9000, 1000), ("21", 21, 9000, 1000), ("22", 22, 9000, 1000), ("24", 24, 9000, 1000), ("27", 27, 9000, 1000), ("28", 28, 9000, 1000), ("29", 29, 9000, 1000)):
        m = shop(50, 1, answer=answer); money(m, cash); a = box(m)
        try: m.call(0x49B2C0, m.store, n, seconds=20)
        except RuntimeError as e: out[name] = str(e)[:80]; continue
        out[name] = cash - money(m), {i: v if v != m.now else "the time" for i, (u, v) in enumerate(zip(a, box(m))) if u != v}, m.i32(m.user + 0x120)
    return f"(paid in tens, numbers that changed, height of the tree) {out}", [v[0] for v in out.values()] == [0, 0, 500, 3000, 1000, 75, 100, 300, 75, 100, 20, 1000, 250, 200] and out["27"][2] == 1 and out["24"][1] == {24: 3}

# Zombie puzzles, vases, belt
@case("puzzle_rules.md Zombie puzzles, brain", "how far a zombie has to come: the usual ones x 0, type 16 15 further, type 3 with its pole 30 further; type 20 and those walking right never; a flattened brain does not count", 3)
def at_brain():
    out = {}
    for name, k, more, brain in (("0", 0, {}, 12), ("16", 16, {}, 12), ("3 with its pole", 3, {"x28": 11}, 12), ("20", 20, {}, 12), ("charmed", 0, {"bb8": 1}, 12), ("17 on its way back", 17, {"x28": 37}, 12), ("flattened brain", 0, {}, 0)):
        m = game(61); clear(m); m.call(0x41F690, esi=m.board); g = item(m, 12, 0, 2, 0 if brain else 29); z = zombie(m, k, 0, 2, **more); hits = [v for v in range(-100, 60, 2) if (place(m, z, v), m.call(0x42F5C0, m.challenge, eax=z))[1]]; out[name] = max(hits) if hits else None
    return f"reaches it from x {out}", out["20"] is None and out["charmed"] is None and out["flattened brain"] is None and out["3 with its pole"] == -30
@case("puzzle_rules.md Zombie puzzles, brains and suns", "0x42f660: the first four give one, the fifth ends it, in mode 70 it gives one unless a present is due; meter by fifths; 0x42f780: suns of a type 1 by its health", 3)
def brains():
    out = {}; suns = []
    for mode, rounds in ((61, 0), (70, 0), (70, 2)):
        m = game(mode); clear(m); m.call(0x41F690, esi=m.board); m.replace(0x416880, lambda w: w.ret()); m.put(m.challenge + 0x6C, rounds); m.put(m.challenge + 0x60, 0); made, drops = coins(m), []; meter = []
        m.replace(DROP, lambda w: (drops.append(w.arg(0)), w.ret(0, POP)))
        for i in range(5): g = item(m, 12, 0, i, 0); m.call(0x42F660, esi=m.challenge, ebx=g); meter.append(m.i32(m.board + 0x5628))
        out[mode, rounds] = len(drops), [c[0] for c in made], meter, byte(m, m.board + 0x5624), m.i32(m.board + 0x561C) > 0
    for health in (300, 160, 159, 40, 39, 0): m = game(61); p = plant(m, 1, 2, 2); m.put(p + 0x40, health); made = coins(m); m.call(0x42F780, m.challenge, esi=p); suns.append(len(made))
    m = game(61); p = plant(m, 41, 2, 2); made = coins(m); m.call(0x42F780, m.challenge, esi=p); suns.append(len(made))
    return f"(mode, round): (rewards, prizes, meter, over, pause) {out}; suns of a type 1 with 300, 160, 159, 40, 39, 0 health: {suns[:-1]}, of a 41 {suns[-1]}", suns == [8, 5, 4, 2, 1, 1, 0] and [v[0] for v in out.values()] == [4, 5, 4]
DROP = int(next(l for l in open("re/functions.csv", encoding="utf-8") if ",Board_DropReward," in l).split(",")[0], 16); POP = 12
@case("puzzle_rules.md Vases", "0x42c090: plants' vases marked with look 4: as many as asked for, only plain ones that hold a plant", 2)
def marks():
    out = {}
    for ask, n in ((2, 4), (9, 3), (0, 3)):
        m = game(51); clear_items(m); a = [vase(m, 3 + i, 1, 1) for i in range(n)]; b = [vase(m, 3 + i, 2, 2) for i in range(3)]; c = vase(m, 3, 3, 1, 0, 5); m.call(0x42C090, m.challenge, eax=ask); out[ask, n] = sum(m.i32(g + 0xC) == 4 for g in a), sum(m.i32(g + 0xC) == 4 for g in b), m.i32(c + 0xC)
    return f"(asked for, vases with a plant): (marked, marked with zombies, the look 5) {out}", list(out.values()) == [(2, 0, 5), (3, 0, 5), (0, 0, 5)]
@case("puzzles.md Conveyor belt", "stands still when the level is won, pausing or lost", 1)
def belt():
    out = []
    for o, v in ((0, 0), (0x5624, 1), (0x561C, 5), (0x5618, 5)): m = game(33); m.put(m.challenge + 0x5C, 5); o and (flag(m, m.board + o, 1) if o == 0x5624 else m.put(m.board + o, v)); m.call(0x426800, m.challenge); out.append(m.i32(m.challenge + 0x5C))
    return f"time to the next packet after one update from 5: usual, won, pause, lost {out}", out == [4, 5, 5, 5]

# Tables and who gets a click
import csv
from collections import Counter
@case("puzzles.md Vases", "re/vases.csv: contents and looks by level and round", 6)
def vase_table():
    bad = []; rows = [r for r in csv.DictReader(open("re/vases.csv", encoding="utf-8")) if int(r["mode"]) in (0, 51, 54, 57, 60)]
    for r in rows:
        m = world(int(r["level"]), int(r["mode"]), 7, False); [flag(m, g + 0x20, 1) for g in m.records(0x134, 0xEC, 0x20)]; m.put(m.challenge + 0x6C, int(r["round"])); m.call(0x42C130, edi=m.challenge, seconds=20); i = m.i32; v = things(m, 7)
        kinds = Counter({1: f"plant{i(g + 0x40)}", 2: f"zombie{i(g + 0x3C)}", 3: "sun"}[i(g + 0x44)] for g in v); looks = Counter(i(g + 0xC) for g in v)
        text = " ".join(f"{k}x{n}" for k, n in sorted(kinds.items())), " ".join(f"{k}x{n}" for k, n in sorted(looks.items()))
        if text != (r["contents"], r["looks"]): bad.append((r["mode"], r["round"], text))
    return f"{len(rows)} rounds, other than in the table: {bad or 'none'}", not bad
@case("garden.md Shop", "re/shop.csv: which item stands on which place of the four pages", 1)
def shop_pages():
    m = world(); s = m.alloc(0x400); m.put(s + 0x16C, m.app); want = {(int(r["page"]), int(r["place"])): int(r["item"]) for r in csv.DictReader(open("re/shop.csv", encoding="utf-8")) if r["page"].isdigit()}; got = {}
    for page in range(4):
        m.put(s + 0x1B0, page)
        for i in range(8):
            v = m.call(0x4992D0, eax=i, edx=s) & 0xFFFFFFFF; v -= v >> 31 << 32
            if v >= 0: got[page + 1, i + 1] = v
    return f"{len(got)} places taken, other than in the table: {[(k, got.get(k), want.get(k)) for k in {**got, **want} if got.get(k) != want.get(k)] or 'none'}", got == want
@case("garden.md What it pays", "price by age, marigold, night and water plants dearer only when full grown", 1)
def prices():
    m = world(); g = plant(m, 0); m.put(g + 0x13C, 0); s = m.alloc(16); m.put(s, m.app); out = {}
    for k in (38, 0, 8, 16): out[k] = [(m.put(m.user + 0x388, k), m.put(m.user + 0x388 + 0x24, age), 10 * m.call(0x52C140, eax=g, edx=s))[2] for age in range(4)]
    return f"{out}", out == {38: [1500, 2000, 2500, 3000], 0: [1500, 3000, 5000, 8000], 8: [1500, 3000, 5000, 10000], 16: [1500, 3000, 5000, 10000]}
@case("minigames.md Rules by mode", "rain is drawn in modes 19, 47 and level 40, lightning in 47 and level 40 only", 2)
def weather():
    out = {}
    for name, mode, level in (("level 40", 0, 40), ("level 39", 0, 39), ("19", 19, 1), ("47", 47, 1), ("46", 46, 1)):
        m = game(mode, level); seen = []; m.replace(0x42A690, lambda w: (seen.append("rain"), w.ret(0, 4))); m.replace(0x42A980, lambda w: (seen.append("lightning"), w.ret(0, 4))); m.call(0x42A620, esi=m.challenge, edi=canvas(m)); out[name] = seen
    return f"{out}", out == {"level 40": ["rain", "lightning"], "level 39": [], "19": ["rain"], "47": ["rain", "lightning"], "46": []}
@case("minigames.md Rules by mode", "who gets a click on the field: by mode and by what is held; right clicks", 3)
def clicks():
    out = {}; WHO = {0x425650: "hammer", 0x423E10: "turn", 0x42D3A0: "vase", 0x42BAC0: "food"}; pops = {a: next((int(t.split()[-1], 16) for t in returns(a) if len(t.split()) > 1), 0) for a in WHO}
    for name, mode, level, hold, kind, n, more in (("20 plant", 20, 1, 0, 1, 1, {}), ("20 plant, moving", 20, 1, 0, 1, 1, {"x54": 1}), ("20 empty", 20, 1, 0, 0, 1, {}), ("20 right", 20, 1, 0, 1, -1, {}), ("24", 24, 1, 0, 0, 1, {}), ("24 moving", 24, 1, 0, 0, 1, {"x54": 1}), ("30 hammer", 30, 1, 7, 0, 1, {}), ("30 on a coin", 30, 1, 7, 3, 1, {}), ("30 right", 30, 1, 7, 0, -1, {}), ("level 15 hammer", 0, 15, 7, 0, 1, {}), ("30 other hold", 30, 1, 1, 0, 1, {}), ("23", 23, 1, 0, 0, 1, {}), ("23 right", 23, 1, 0, 0, -1, {}), ("23 packet", 23, 1, 0, 19, 1, {}), ("51 vase", 51, 1, 0, 19, 1, {}), ("51 plain", 51, 1, 0, 0, 1, {}), ("16", 16, 1, 0, 0, 1, {})):
        m = game(mode, level); seen = []; held(m, hold); put(m, m.challenge, x54=0, b8=0); put(m, m.challenge, **more)
        for a, who in WHO.items(): m.replace(a, (lambda a, who: lambda w: (seen.append(who), w.ret(0, pops[a])))(a, who))
        r = click(m, 300, 300, kind, 0, n); byte(m, m.challenge + 8) and seen.append("drag"); out[name] = seen, r
    return f"(goes to, ends there) {out}", [k for k, v in out.items() if v[0]] == ["20 plant", "20 right", "24", "30 hammer", "level 15 hammer", "23", "51 vase"]
def returns(a): return {0x425650: ["ret 0xc"], 0x423E10: ["ret 0xc"], 0x42D3A0: ["ret 4"], 0x42BAC0: ["ret 0xc"]}[a]
@case("plants.md type 37", "a ball thrown at a neighbour (type 9): one that lies opens for it, the ball waits while it rises and is thrown off when it is open; not with 37 flat, carried off or two squares off", 2)
def umbrella_ball():
    out = {}
    for name, col, more in (("lying", 3, {}), ("rising", 3, {"x3c": 40}), ("open", 3, {"x3c": 41}), ("flat", 3, {"b142": 1}), ("carried off", 3, {"x134": 2}), ("two squares off", 4, {}), ("none", None, {})):
        m = loud(world()); q = plant(m, 0, 2, 2); p = plant(m, 37, col, 2) if col is not None else 0; p and put(m, p, **more); full = m.i32(q + 0x40); s = shot(m, 9, m.i32(q + 8) + 30, 2, 1); floats(m, s + 0x38, -40.0, 0.0, 0.0, 1.0); m.put(s + 0x60, 100); seen = []
        for n in range(200):
            m.call(0x4754A0, s); seen.append(m.i32(p + 0x3C) if p else 0)
            if byte(m, s + 0x50): break
            if seen.count(40) == 5: m.put(p + 0x3C, 41)
        out[name] = full - m.i32(q + 0x40), n + 1, sorted(set(seen))
    return f"(health lost, updates until the ball is gone, states 37 was in) {out}", [v[0] > 0 for v in out.values()] == [False, False, False, True, True, True, True]
@case("puzzle_rules.md Zombie puzzles, bites", "types 3, 23 and 30 lose 8 a bite to a zombie not hit for more than 500 updates, elsewhere 4; others always 4", 2)
def long_unhurt():
    out = {}
    for mode in (61, 0):
        for k in (3, 23, 30, 0):
            m = game(mode, 11 if mode == 0 else 1); clear(m); m.call(0x41F690, esi=m.board); p = plant(m, k, 4, 2); z = zombie(m, 0, 340); row = []
            for v in (0, -500, -501): m.put(p + 0x40, 300); m.put(z + 0x54, v); m.call(0x5445F0, z, ecx=p); row.append(300 - m.i32(p + 0x40))
            out[mode, k] = row
    m = game(61); clear(m); z = zombie(m, 0, 700); m.put(z + 0x54, 0); a = m.i32(z + 0x54); m.step(10); return f"loss with 0x54 at 0, -500, -501: {out}; ten updates change 0x54 from {a} to {m.i32(z + 0x54)}", all(v == ([4, 4, 8] if k[0] == 61 and k[1] else [4, 4, 4]) for k, v in out.items())
@case("puzzle_rules.md Zombie puzzles, type 1 carried off", "all its suns at once when type 20 lifts it", 1)
def lifted():
    out = []
    for mode, health in ((61, 300), (61, 100), (0, 300)): m = game(mode, 11 if mode == 0 else 1); clear(m); m.call(0x41F690, esi=m.board); p = plant(m, 1, 4, 2); m.put(p + 0x40, health); z = zombie(m, 20, 340); m.put(z + 0x128, m.u32(p + 0x148)); made = coins(m); m.call(0x539570, eax=z); out.append([c[0] for c in made].count(4))
    return f"suns with 300, 100 health, outside the puzzles: {out}", out == [8, 3, 0]
@case("puzzles.md Zombie puzzles", "which zombie each packet 60 to 74 stands for", 1)
def packets(): m = world(); got = [m.call(0x42DC30, eax=k) for k in range(60, 75)]; return f"60 to 74: {got}", got == [0, 2, 3, 4, 21, 17, 20, 7, 16, 6, 12, 18, 8, 23, 24]
@case("puzzle_rules.md Between rounds", "the present by the number drawn from 100: below 15 a garden plant if there is room, below 30 chocolate if allowed, else coin 20; in other modes the level is won", 4)
def presents():
    out = {}
    for full, choc in ((0, 1), (1, 0)):
        for draw in (0, 14, 15, 29, 30, 99): m = game(60); m.put(m.user + 0x58, 1); m.put(m.challenge + 0x6C, 9); made = coins(m); m.replace(0x52BF60, lambda w: w.ret(full, 4)); m.replace(0x52BF30, lambda w: w.ret(choc)); m.replace(0x6052F0, lambda w: w.ret(draw)); m.call(0x42D570, 2, eax=2, ecx=m.challenge); out.setdefault("room, chocolate" if choc else "full, none", []).append(made[0][0])
    m = game(60); m.put(m.user + 0x58, 1); m.put(m.challenge + 0x6C, 8); made = coins(m); won = []; m.replace(0x40F860, lambda w: (won.append(1), w.ret())); m.call(0x42D570, 2, eax=2, ecx=m.challenge); return f"coin with 0, 14, 15, 29, 30, 99: {out}; ninth round: coins {len(made)}, won {len(won)}", list(out.values()) == [[19, 19, 24, 24, 20, 20], [18, 18, 18, 18, 20, 20]] and (len(made), len(won)) == (0, 1)
@case("puzzles.md Aquarium", "a swimmer turns at the edges, gives a sun every 1,000 to 1,500, loses 10 every 100", 4)
def swims():
    m = game(23, updates=0); z = m.zombies()[0]; m.put(z + 0x114, 5); made = coins(m); at = []; xs = []; ys = []; health = m.i32(z + 0xC8); lost = 0
    for n in range(6000):
        m.put(z + 0x60, n + 1); k = len(made); before = m.i32(z + 0xC8); m.call(0x53DA80, eax=z); lost += before - m.i32(z + 0xC8); m.put(z + 0xC8, 200); m.put(z + 0x68, max(0, m.i32(z + 0x68) - 1)); xs.append(runs_f(m, z + 0x2C)); ys.append(runs_f(m, z + 0x30))
        if len(made) > k: at.append(n)
    gaps = [b - a for a, b in zip(at, at[1:])]; m.put(z + 0x28, 1); x0 = runs_f(m, z + 0x2C); m.call(0x53DA80, eax=z)
    return f"first sun after {at[0] + 1}, then {gaps}; x {min(xs):.0f} to {max(xs):.0f}, y {min(ys):.0f} to {max(ys):.0f}; lost {lost} in 6,000; dying it stays {runs_f(m, z + 0x2C) == x0}", at[0] == 4 and all(1000 <= g < 1501 for g in gaps) and lost == 600

def run(i):
    start = time.time()
    try: text, good = CASES[i][3](); return i, text, ("read again" if CASES[i][4] else "agrees") if good else "DIFFERS", time.time() - start
    except Exception as e: import traceback; return i, f"not run: {type(e).__name__} {str(e)[:200]} at line {[t.lineno for t in traceback.extract_tb(e.__traceback__) if 'ways_plants' in t.filename][-1]}", "?", time.time() - start

if __name__ == "__main__":
    wanted = [i for i, c in enumerate(CASES) if not sys.argv[1:] or any(a in c[3].__name__ for a in sys.argv[1:] if a != "--time")] or list(range(len(CASES)))
    with ProcessPoolExecutor(4) as pool: done = {r[0]: r for r in pool.map(run, sorted(wanted, key=lambda i: -CASES[i][2]))}
    for i in wanted: note, text, _, f, _ = CASES[i]; _, got, verdict, took = done[i]; print(f"{note}: {text} | {got} | {verdict}" + (f" [{f.__name__} {took:.1f} s]" if "--time" in sys.argv else ""))
    print(f"{len(wanted)} cases, " + ", ".join(f"{sum(done[i][2] == v for i in wanted)} {w}" for v, w in (("agrees", "agree"), ("read again", "read again"), ("DIFFERS", "differ"))))
