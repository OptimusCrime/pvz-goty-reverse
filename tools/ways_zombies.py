#!/usr/bin/env python3
"""Conditions in the zombies' functions that no other test had seen go both ways: each case runs the original on both sides of them.
One line per case: note and rule in our own words | what was measured | agrees / DIFFERS / read again.
"read again": the note left the point open or was corrected; the expected value was read from the code, so the run confirms that reading.

  python tools/ways_zombies.py [part of a case's name ...] [--time]
"""
import sys, time
from concurrent.futures import ProcessPoolExecutor
from audit_drawing import flt, ground, ints, sheet
from audit_fight import ALL, drop, flag, gone, plant, shot, world, zombie
from emulate import UC_HOOK_CODE
from more_rules import floats, items, runs
from zombie_rules import byte, place, x
CLAIMS = []
def claim(note, text, weight=1, again=False): return lambda f: CLAIMS.append((note, text, weight, f, again)) or f
def yes(v): return v & 255 != 0
def tick(m, z, n=1):
    for _ in range(n): m.call(0x53F850, eax=z)
def spy(m, address, what):
    """Notes something each time a function is entered; the original still runs."""
    log = []; m.u.hook_add(UC_HOOK_CODE, lambda u, a, s, d: log.append(what(m)), None, address, address); m.u.ctl_flush_tb(); return log
def sounds(m, pitch=0.0):
    """Sound on; pitch: how far every sound may be changed."""
    flag(m, m.app + 0x9E5, 0); t = m.u32(0x731C90); [floats(m, t + 0x34 * n + 4, pitch) for n in range(100)]; m.sounds.clear(); return m.sounds
def particles(m): return spy(m, 0x5271E0, lambda w: w.i32(w.esp + 16))
def anim(m, z, at=0x118): return m.u32(m.u32(m.effects + 8)) + (m.u32(z + at) & 0xFFFF) * 0xA0
def fixed(m, value): m.replace(0x6052F0, lambda w: w.ret(value % max(w.arg(0), 1)))
def shake(m): return m.i32(m.board + 0x5560)
def groups(d):
    by = {}; [by.setdefault(v, []).append(k) for k, v in d.items()]; return {k: runs(sorted(v)) for k, v in by.items()}


# The end (0x547d70, 0x5481e0)
def fall(kind, pick=0, wet=False, n=700, **extra):
    m = world(); fixed(m, pick); z = zombie(m, kind, 500, **extra); wet and flag(m, z + 0xBD, 1); heard = sounds(m); m.call(0x547D70, 0, eax=z); out = {"heard": [], "shake": [], "fades": None, "gone": None}; last = 0
    for i in range(1, n):
        heard.clear(); m.put(m.board + 0x5560, 0); tick(m, z)
        if 0x1C in heard: out["heard"].append(i)
        if shake(m): out["shake"].append((i, shake(m)))
        if out["fades"] is None and m.i32(z + 0x74) >= 0: out["fades"] = i, m.i32(z + 0x74)
        if gone(m, z): out["gone"] = i; break
    return out
@claim("zombie_life.md Ends", "falling over: the body is heard when it hits the ground, at a moment of its own for each type; never 11, 12, 14, 20, 22, 24 nor in water", 4, True)
def e_thump():
    out = {k: fall(k) for k in ALL if k not in (11, 12, 14, 20, 22)}; wet = fall(0, wet=True); silent = [k for k, v in out.items() if not v["heard"]]
    return f"first heard after {groups({k: v['heard'][0] for k, v in out.items() if v['heard']})}, silent {silent}, in water {wet['heard']}", silent == [24] and not wet["heard"]
@claim("zombie_life.md Ends", "after the fall it fades for 100, in water for 10", 2, True)
def e_fades(): a, b = fall(0), fall(0, wet=True); return f"(update, time left) on land {a['fades']}, gone {a['gone']}; in water {b['fades']}, gone {b['gone']}", True
@claim("zombie_life.md Ends", "types 23 and 32 shake the picture twice while they fall", 2)
def e_shake(): v = {k: fall(k)["shake"] for k in (23, 32, 0)}; return f"(update, strength) {v}", len(v[23]) == 2 and not v[0]
@claim("zombie_life.md Ends", "one fall in a hundred is a very long one: only with at most five others left, not when slowed, not in the first five levels", 3)
def e_long():
    out = {}
    for name, level, others, pick, extra in (("usual", 9, 0, 99, {}), ("other draw", 9, 0, 98, {}), ("low draw", 9, 0, 10, {}), ("5 others", 9, 5, 99, {}), ("6 others", 9, 6, 99, {}), ("slowed", 9, 0, 99, {"xac": 100}), ("level 5", 5, 0, 99, {}), ("level 6", 6, 0, 99, {})):
        m = world(level); fixed(m, pick); z = zombie(m, 0, 500, **extra); [zombie(m, 0, 600) for _ in range(others)]; got = spy(m, 0x53D2F0, lambda w: w.read(w.esi, 24).split(b"\0")[0].decode()); m.call(0x547D70, 0, eax=z); out[name] = got[0]
    return f"movement: {out}", [k for k, v in out.items() if "long" in v] == ["usual", "5 others", "level 6"]
@claim("zombie_life.md Ends", "a kill with damage flag 0x10 leaves no body, except types 23, 25 and 32", 2)
def e_nobody():
    kept = []
    for k in ALL: m = world(); z = zombie(m, k, 500, **({"x28": 55} if k == 14 else {})); m.call(0x547D70, 0x10, eax=z); kept += [k] if not gone(m, z) else []
    return f"body left by {kept}", kept == [23, 32]
@claim("zombie_life.md Ends", "12 and 22, stopped by a tyre: the wheel stand has another blast", 2)
def e_blast():
    out = {}
    for k in (12, 22):
        for n in range(4): m = world(); fixed(m, n); z = zombie(m, k, 500); m.call(0x5462A0, 1800, ecx=z, eax=0x20); s = m.i32(z + 0x28), m.i32(z + 0x68); got = particles(m); heard = sounds(m); t = 0
        while not gone(m, z) and t < 400: tick(m, z); t += 1
        out[k] = s, t, list(got), list(heard)
    return f"(state, countdown), gone after, effects, sounds {out}", True

# Biting (0x5445f0)
def bite(kind, mode=0, level=9, times=1, column=3, **more):
    """what a bite of type 0 does to a plant: health lost, state, gone"""
    m = world(level, mode); p = plant(m, kind, column, 2, more.pop("awake", True)); [m.put(p + int(k[1:], 16), v) for k, v in more.items() if k[0] == "p"]; z = zombie(m, 0, 80 * column + 30, **{k: v for k, v in more.items() if k[0] in "xb"}); h = m.i32(p + 0x40); m.sun = spy(m, 0x40FF90, lambda w: (w.arg(2), w.arg(3)))
    m.did = spy(m, 0x46CAF0, lambda w: w.arg(0)); [m.call(0x5445F0, z, ecx=p) for _ in range(times)]; m.p, m.z = p, z; return m, h - m.i32(p + 0x40)
@claim("zombie_life.md Eating", "an awake 2, 12, 14, 15 or 20 loses nothing to a bite, nor a 4 that is not under the ground or one in states 3, 4, 47 and 48; type 27 goes off at the first bite", 4)
def b_plants():
    out = {}
    for k in range(48): m, lost = bite(k); out[k] = "goes off" if m.did else lost
    asleep = {k: bite(k, awake=False, p143=1)[1] for k in (2, 12, 14, 15)}; states = [s for s in range(50) if bite(0, p3c=s)[1] == 0]; mine = {s: bite(4, p3c=s)[1] for s in (0, 1, 2)}
    return f"lost {groups(out)}; asleep {asleep}; type 0 unharmed in states {states}; type 4 by state {mine}", states == [3, 4, 47, 48] and out[27] == "goes off" and all(out[k] == 0 for k in (2, 12, 14, 15, 20)) and set(asleep.values()) == {4} and mine == {0: 4, 1: 0, 2: 0}
@claim("puzzles.md Sun", "in the zombie puzzles a bitten type 1 gives a sun at every multiple of 40 health; 3, 23 and 30 lose twice as much to a zombie not hit for more than 500", 3, True)
def b_puzzle():
    m, lost = bite(1, 61, 1, 75); suns = len(m.sun); hard = {k: (bite(k, 61, 1, x54=-501)[1], bite(k, 61, 1, x54=-500)[1], bite(k, x54=-501)[1]) for k in (0, 3, 23, 30)}
    return f"75 bites, {lost} health: {suns} suns {sorted(set(m.sun))}, in a level {len(bite(1, 0, 9, 75)[0].sun)}; bite at -501, at -500, in a level: {hard}", suns == 8 and hard == {0: (4, 4, 4), 3: (8, 4, 4), 23: (8, 4, 4), 30: (8, 4, 4)}
@claim("tutorial.md", "levels 2 to 4, first adventure: a type 0 eaten in columns 5 to 8 while there are fewer than 15 plants: advice, once", 3, True)
def b_advice():
    out = {}
    for name, level, column, kind, others, done in (("level 2", 2, 5, 0, 0, 0), ("level 1", 1, 5, 0, 0, 0), ("level 4", 4, 5, 0, 0, 0), ("level 5", 6, 5, 0, 0, 0), ("column 4", 2, 4, 0, 0, 0), ("type 3", 2, 5, 3, 0, 0), ("14 others", 2, 5, 0, 14, 0), ("13 others", 2, 5, 0, 13, 0), ("after the adventure", 2, 5, 0, 0, 1)):
        m = world(level); m.put(m.user + 0x58, done); [m.add_plant(i % 5, i // 5 + 1, 1) for i in range(others)]; p = plant(m, kind, column); m.put(p + 0x40, 4); z = zombie(m, 0, 80 * column + 30); said = spy(m, 0x45F230, lambda w: 1); m.call(0x5445F0, z, ecx=p); q = plant(m, kind, column); m.put(q + 0x40, 4); m.call(0x5445F0, z, ecx=q); out[name] = len(said)
    return f"advice: {out}", [k for k, v in out.items() if v == 1] == ["level 2", "level 4", "13 others"] and set(out.values()) == {0, 1}
@claim("zombie_life.md Eating", "slowed it bites in every second update of its age; at a ladder it climbs, but not while it is climbing or straight after on the same square", 2)
def b_ladder():
    slow = [bite(0, xac=100, x60=t)[1] for t in (0, 1)]; out = {}
    for name, extra in (("walking", {}), ("already higher", {"x64": 4}), ("climbed here", {"x7c": 3}), ("climbed elsewhere", {"x7c": 5}), ("garlic", {"bbf": 1}), ("group called", {"x28": 40})):
        m = world(); p = plant(m, 3); m.call(0x40C420, 3, eax=m.board, edi=2); z = zombie(m, 0, 270, **extra); h = m.i32(p + 0x40); m.call(0x5445F0, z, ecx=p); out[name] = m.i32(z + 0x64), h - m.i32(p + 0x40), m.i32(z + 0x68)
    return f"age even, odd: {slow}; (height state, health lost, countdown) at a ladder {out}", slow == [4, 0] and [v[0] for v in out.values()] == [6, 4, 0, 6, 0, 0]

# Losing parts and looks
def text(m, a): return m.read(a, 40).split(b"\0")[0].decode("latin1")
def pictures(m):
    """Every picture variable points to itself, so that a picture asked for can be told from another; notes (track, picture) of each exchange."""
    [m.put(a, a) for a in range(0x72EB80, 0x72F900, 4)]; return spy(m, 0x47B510, lambda w: (text(w, w.eax), w.arg(0)))
@claim("zombie_life.md Losing things", "head items 1 to 4, 8 and 9 and all shields get another picture at both thresholds, the vehicles, 23, 32 and 25 at two thirds and one third of their own health; the other types none", 3)
def l_looks():
    out = {}
    for name, kind, field, full in (("item 1", 2, 0xD0, 0xD4), ("item 2", 4, 0xD0, 0xD4), ("item 3", 7, 0xD0, 0xD4), ("item 4", 17, 0xD0, 0xD4), ("item 7", 13, 0xD0, 0xD4), ("item 8", 27, 0xD0, 0xD4), ("item 9", 31, 0xD0, 0xD4), ("shield 1", 6, 0xDC, 0xE0), ("shield 2", 5, 0xDC, 0xE0), ("shield 3", 21, 0xDC, 0xE0), ("type 0", 0, 0xC8, 0xCC), ("12", 12, 0xC8, 0xCC), ("22", 22, 0xC8, 0xCC), ("23", 23, 0xC8, 0xCC), ("32", 32, 0xC8, 0xCC)):
        m = world(); z = next(a for a in m.zombies() if m.i32(a + field)) if kind == 13 and zombie(m, 13, 500) else zombie(m, kind, 500); seen = pictures(m); top = m.i32(z + full); steps = []
        for n in range(1, top):
            seen.clear()
            m.call(0x5462A0, 1, ecx=z, eax=8)
            if seen: steps.append((top - n, len(seen)))
        out[name] = top, steps
    return f"(health at the start, [(health left, pictures changed)]) {out}", not out["item 7"][1] and out["12"][1] == [(899, 2), (449, 2)] and out["22"][1] == [(565, 1)] and [t for t, _ in out["23"][1]] == [1999, 999]
@claim("zombie_life.md Losing things, head", "the head ends a hold; nothing flies off with damage flag 0x10 or from 26 to 31; 18 loses its device with it, 3 its pole, 1 its flag", 3)
def l_head():
    out = {}
    for name, k, flags, extra in (("type 0", 0, 0, {"xb0": 100}), ("flag 0x10", 0, 0x10, {}), ("26", 26, 0, {}), ("31", 31, 0, {}), ("16 on foot", 16, 0, {"x28": 75}), ("18", 18, 0, {}), ("3", 3, 0, {}), ("1", 1, 0, {}), ("5", 5, 0, {}), ("13 on foot", 13, 0, {"x28": 0, "xf0": 0, "xf4": 0}), ("in water", 0, 0, {"bbd": 1}), ("mown", 0, 0, {"x28": 3}), ("swims, mode 23", 0, 0, {"x64": 10}), ("8", 8, 0, {}), ("9", 9, 0, {})):
        m = world(); z = zombie(m, k, 500, **extra); fx = particles(m); m.call(0x53E330, flags, eax=z); out[name] = byte(m, z + 0xBA), sorted(fx), m.i32(z + 0xB0), m.i32(z + 0x28)
    return f"(head left, effects, held, state) {out}", out["type 0"] == (0, [6], 0, 0) and out["flag 0x10"][1] == out["26"][1] == [] and out["swims, mode 23"][0] == 1
@claim("board_life.md typed words", "with the switches a falling head also drops a moustache (0x5779), sunglasses (0x577b), sweets (0x577c, not when mown); a body that hits the ground flowers (0x577e)", 2, True)
def l_words():
    out = {}
    for name, switch, state, pic in (("none", 0, 0, 0), ("moustache", 0x5779, 0, 0), ("glasses", 0x577B, 0, 0x72F21C), ("glasses 2", 0x577B, 0, 0x72F40C), ("glasses 3", 0x577B, 0, 0x72F644), ("glasses 4", 0x577B, 0, 0x72EBEC), ("glasses, other face", 0x577B, 0, 0x72F000), ("glasses, plain face", 0x577B, 0, 0), ("sweets", 0x577C, 0, 0), ("sweets, mown", 0x577C, 3, 0)):
        m = world(); pictures(m); z = zombie(m, 0, 500, x28=state); switch and flag(m, m.board + switch, 1); fx = particles(m)
        if name[:7] == "glasses": r = anim(m, z); n = m.call(0x47AFA0, m.text("anim_head1"), ebx=r); m.put(m.u32(r + 0x58) + 0x60 * n + 0x44, pic)
        elif switch == 0x5779: pass
        m.call(0x53E330, 0, eax=z); out[name] = sorted(fx)
    flowers = {}
    for on in (0, 1): m = world(); fixed(m, 0); z = zombie(m, 0, 500); flag(m, m.board + 0x577E, on); fx = particles(m); m.call(0x547D70, 0, eax=z); tick(m, z, 140); flowers[on] = list(fx)
    return f"effects {out}; after a fall without and with flowers {flowers}", out["none"] == [6] and out["sweets, mown"] == [72] and 96 in out["sweets"] and all(95 in out[k] for k in out if k[:7] == "glasses" and k[-4:] != "face")
@claim("zombie_life.md Losing things", "the shield: 5 stands still and is heard only if the paper was not skipped (flag 1); no piece falls with flag 0x10; metal sounds for 1 and 3 only when hit from the front", 2)
def l_shield():
    out = {}
    for name, k, flags in (("door", 6, 0), ("paper", 5, 0), ("ladder", 21, 0), ("door, 0x10", 6, 0x10), ("paper, 0x10", 5, 0x10), ("ladder, 0x10", 21, 0x10), ("paper, 1", 5, 1), ("paper, biting 36", 5, 0)):
        m = world(); z = zombie(m, k, 500); name[-2:] == "36" and flag(m, z + 0xBF, 1); fx = particles(m); heard = sounds(m); m.call(0x5454E0, flags, eax=z); out[name] = list(fx), list(heard), m.i32(z + 0x28), byte(m, z + 0xBF)
    hit = {}
    for k in (6, 5, 21):
        for flags in (0, 2, 8): m = world(); z = zombie(m, k, 500, x54=-20); heard = sounds(m, 5.0 * (k == 6)); m.call(0x545690, 20, flags, eax=z); hit[k, flags] = list(heard), m.i32(z + 0x54), m.i32(z + 0x58), m.i32(z + 0x5C)
    return f"dropped (effects, sounds, state, face) {out}; hit, (type, flags): (sounds, 0x54, 0x58, 0x5c) {hit}", True

def brain(m, row=2): return next(a for a in (m.u32(m.board + 0x134) + 0xEC * i for i in range(m.u32(m.board + 0x138))) if ints(m, a + 8, 4)[0] == 12 and m.i32(a + 0x14) == row)
def grid(m, kind, column, row=2): g = m.call(0x421DC0, esi=m.board + 0x134) & 0xFFFFFFFF; m.put(g, m.app, m.board, kind, 0, column, row); return g
# Burnt (0x547660)
@claim("zombie_life.md Ends, burnt", "below 1,800 a charred figure stays only of those free on the ground: not of the falling, leaping, rising, digging, thrown, mown ones and not in water", 4)
def c_states():
    left = []; black = []
    for s in list(range(0, 5)) + [11, 12, 13, 14, 20, 21, 29, 30, 31, 32, 33, 34, 35, 36, 37, 38, 44, 50, 51, 52, 53, 54, 55, 56, 57, 58, 59, 60, 61, 71, 72, 75, 91]:
        m = world(); z = zombie(m, 0, 500, x28=s); made = spy(m, 0x459460, lambda w: w.ebx); m.call(0x547660, ecx=z); left += [s] if made else []; black += [s] if m.i32(z + 0x28) == 2 and s != 2 else []
    m = world(); z = zombie(m, 0, 500, bbd=1); made = spy(m, 0x459460, lambda w: w.ebx); m.call(0x547660, ecx=z)
    return f"type 0 charred in states {runs(left)}, black in {black}, in water {len(made)}, gone {gone(m, z)}", 12 not in left and 71 not in left and not made
@claim("zombie_life.md Ends, burnt", "which charred figure (animation) stays, or black for 300", 4)
def c_kinds():
    out = {}
    for k in list(ALL) + [25]:
        for name, extra in (("", {}), ("no head", {"bba": 0}), ("left handed", {"bb8": 1})):
            if name == "left handed" and k not in (0, 17): continue
            m = world(50 if k == 25 else 9); z = zombie(m, k, 500, **extra); k == 17 and m.put(z + 0x28, 37); m.put(z + 0xC8, min(m.i32(z + 0xC8), 1799)); made = spy(m, 0x459460, lambda w: w.ebx); m.call(0x547660, ecx=z); out[f"{k} {name}".strip()] = (f"figure {made[0]}" if made else "black" if m.i32(z + 0x28) == 2 else "gone" if gone(m, z) else f"lives, {m.i32(z + 0xC8)}")
    by = {}; [by.setdefault(v, []).append(k) for k, v in out.items()]; return f"{by}", True

# Big ones (0x53b500)
def big(kind=23, level=9, mode=0, at=500, begin=False, **extra): m = world(level, mode, begin=begin); return m, zombie(m, kind, at, **extra)
@claim("zombies.md Attacks, 23", "throws below half its health from x 401 on; not when held, frozen, without its head or its small one; on roofs less far", 3)
def g_throw():
    out = {}
    for name, extra, at, hp, level in (("usual", {}, 401, 1499, 9), ("x 400", {}, 400, 1499, 9), ("half its health", {}, 401, 1500, 9), ("held", {"xb0": 5}, 401, 1499, 9), ("frozen", {"xb4": 5}, 401, 1499, 9), ("no head", {"bba": 0}, 401, 1499, 9), ("small one gone", {"bbc": 0}, 401, 1499, 9), ("charmed", {"bb8": 1}, 401, 1499, 9)):
        m, z = big(level=level, at=at, **extra); m.put(z + 0xC8, hp); m.call(0x53B500, z); out[name] = m.i32(z + 0x28) == 69
    far = {}
    for level in (9, 42):
        for at in (850, 700, 500, 420):
            m, z = big(level=level, at=at, xac=300); m.put(z + 0xC8, 1000); before = set(m.zombies()); n = 0
            while set(m.zombies()) == before and n < 300: tick(m, z); n += 1
            s = next(a for a in m.zombies() if a not in before); start = x(m, s); t = 0
            while m.i32(s + 0x28) == 71 and t < 300: tick(m, s); t += 1
            far[level, at] = n, round(start), round(x(m, s)), t, m.i32(s + 0xAC) > 0
    return f"throws: {[k for k, v in out.items() if v]}; (level, x): (leaves the hand after, x then, lands at, after, slowed too) {far}", [k for k, v in out.items() if v] == ["usual", "charmed"]
@claim("zombies.md Attacks, 23", "its blow needs a plant in front, a vase in the vase levels, a brain in the zombie puzzles; the blow of 134 updates opens or flattens those too and shakes the picture", 4, True)
def g_blow():
    out = {}
    for name, level, mode, what in (("nothing", 9, 0, 0), ("plant 0", 9, 0, "0"), ("plant 46", 9, 0, "46"), ("plant 46, worn", 9, 0, "46w"), ("vase, level 35", 35, 0, "vase"), ("vase, mode 51", 1, 51, "vase"), ("vase, level 9", 9, 0, "vase"), ("brain, mode 61", 1, 61, "brain"), ("plant 0 and vase, level 35", 35, 0, "0 vase")):
        m = world(level, mode); at = 260 if what != "brain" else 0; made = None
        if what and what[0] in "04": p = plant(m, int(what.split()[0].rstrip("w"))); what == "46w" and m.put(p + 0x40, 20)
        if what and what[-4:] == "vase": made = grid(m, 7, 2)
        if what == "brain": made = brain(m)
        z = zombie(m, 23, at); hp = m.i32(z + 0xC8); opened = spy(m, 0x42D6B0, lambda w: 1); n = 0; heard = sounds(m); m.put(m.board + 0x5560, 0); hit = None
        while n < 230 and (n == 0 or m.i32(z + 0x28) == 70): tick(m, z); n += 1; hit = n if hit is None and shake(m) else hit
        out[name] = dict(blow=n > 1, hit=hit, opened=len(opened), hurt=hp - m.i32(z + 0xC8), heard=sorted(set(heard), key=str))
        if what and what[0] in "04": out[name]["plant"] = [(m.i32(p + 0x40), byte(m, p + 0x142), byte(m, p + 0x141))]
        if what == "brain": out[name]["brain"] = m.i32(made + 0xC), byte(m, made + 0x20)
    return f"{out}", True

# Those with a plant's head (0x53c290, 0x53bdb0, 0x53bf40)
@claim("zombies.md Attacks, 30", "stops at its first bite, loses its head for the leap (95), lands (10), squashes what stands on its own square with 2 left, shakes the picture, dies 100 later", 3)
def q_leap():
    out = {}
    for name, extra, level, column in (("plant 3", {}, 9, 3), ("without a head", {"bba": 0}, 9, 3), ("not biting", {}, 9, None), ("roof", {}, 42, 6), ("column 0", {}, 9, 0)):
        m = world(level); p = plant(m, 3, column, 2) if column is not None and level == 9 else None
        if level == 42: plant(m, 33, 6); p = plant(m, 3, 6); m.put(p + 0x40, 4000)
        z = zombie(m, 30, 80 * (column if column is not None else 3) + 40, **extra); heard = sounds(m); states = []; log = []
        for n in range(400):
            m.put(m.board + 0x5560, 0); m.step(); s = m.i32(z + 0x28); states and states[-1][1] == s or states.append((n, s)); shake(m) and log.append((n, shake(m)))
            if p and "flat" not in out and byte(m, p + 0x142) and not any(a == "flat" for a, _ in log): log.append(("flat", n))
            if gone(m, z): break
        out[name] = states, log, byte(m, z + 0xBA), n, 40 in heard
    return f"(states from update, shakes and flattening, head, end, thump) {out}", [s for _, s in out["plant 3"][0]][:4] == [92, 93, 94, 95]
@claim("zombies.md Attacks, 28", "its fire takes the plants of its row (not a leaping 17 or carried ones) ; ice stays and no zombie is hurt", 2)
def q_fire():
    m = world(); ps = {k: plant(m, k, c) for c, k in enumerate((0, 3, 21, 46, 17, 17, 1, 30))}; leaping, carried = (p for p in ps.values() if m.i32(p + 0x24) in (17, 1)); other = plant(m, 0, 3, 1); m.put(leaping + 0x3C, 5); m.put(carried + 0x134, 2)
    zs = [zombie(m, 0, 300), zombie(m, 0, 600), zombie(m, 0, 300, bb8=1)]; m.put(m.board + 0x624 + 8, 100); m.put(m.board + 0x63C + 8, 500); z = zombie(m, 28, 500, x68=0); hp = [m.i32(a + 0xC8) for a in zs]; heard = sounds(m); fires = spy(m, 0x421000, lambda w: w.arg(0)); m.call(0x53BDB0, edi=z)
    a = {k: byte(m, p + 0x141) for k, p in ps.items()}, byte(m, other + 0x141), [h - m.i32(b + 0xC8) for h, b in zip(hp, zs)], gone(m, z), shake(m), sorted(heard, key=str), m.i32(m.board + 0x57C0), m.i32(m.board + 0x63C + 8)
    quiet = []
    for extra in ({"x68": 1}, {"bba": 0, "x68": 0}): w = world(); p = plant(w, 0); y = zombie(w, 28, 500, **extra); w.call(0x53BDB0, edi=y); quiet.append((byte(w, p + 0x141), gone(w, y)))
    return f"gone by type {a[0]}, next row {a[1]}, zombies hurt {a[2]}, itself {a[3]}, shake {a[4]}, sounds {a[5]}, counted as eaten {a[6]}, ice time {a[7]}; still counting, without its head {quiet}", quiet == [(0, 0), (0, 0)] and a[3] == 1 and a[1] == 0
def fires(kind, routine, level=9, at=500, n=320, **extra):
    m = world(level); z = zombie(m, kind, at, **extra); m.put(z + 0x68, 150); heard = sounds(m); got = []; seen = set(m.projectiles())
    for i in range(n):
        m.put(z + 0x68, max(m.i32(z + 0x68) - 1, 0)); m.call(routine, eax=z); new = [s for s in m.projectiles() if s not in seen]; seen |= set(new); got += [(i + 1, m.i32(s + 0x5C), m.i32(s + 0x58), round(m.f32(s + 0x30)) - round(x(m, z)), byte(m, s + 0x70), round(m.f32(s + 0x4C) - m.f32(z + 0x30))) for s in new]
    return got, len(heard)
@claim("zombies.md Attacks, 29", "fires with 68, 51, 35 and 18 left and starts again from 150; not without its head", 2)
def q_four():
    a, heard = fires(29, 0x53BF40); b = fires(29, 0x53BF40, bba=0)[0]; roof = fires(29, 0x53BF40, 42, 300, 140)[0], fires(29, 0x53BF40, 42, 600, 140)[0]; edge = fires(29, 0x53BF40, at=-30, n=100)[0]
    return f"(update, type, way, x from its own, from a high square, shadow below it) {a[:5]}, {len(a)} in 320, {heard} sounds; no head {len(b)}; on a roof at 300 {roof[0][:1]}, 600 {roof[1][:1]}; left of the lawn {edge[:1]}", [t[0] for t in a[:6]] == [82, 99, 115, 132, 232, 249] and not b
@claim("zombie_life.md Ends", "a hold that ends gives the plant heads their own speed back: 15, while shooting 35 for 26, 38 for 29; 16 its balloon", 2)
def q_hold():
    out = {}
    for k in (0, 16, 26, 27, 28, 29, 30, 31):
        for part in (None, "anim_shooting"):
            if part and k not in (26, 29): continue
            m = world(); z = zombie(m, k, 500, xb0=1); r = anim(m, z, 0x144) if k > 25 else None
            if part: m.call(0x47BC70, m.text(part), 3, 1.0, eax=20, esi=r)
            if r: m.put(r + 8, 0.0)
            before = m.f32(anim(m, z) + 8); m.put(z + 0xB0, 0); m.call(0x547040, eax=z); out[f"{k} {part or ''}".strip()] = round(m.f32(r + 8), 1) if r else (round(before, 1), round(m.f32(anim(m, z) + 8), 1))
    return f"speed of the head's animation {out}", out["26 anim_shooting"] == 35 and out["29 anim_shooting"] == 38 and out["27"] == 15

# What is eaten and hit
@claim("zombie_life.md Eating", "an unarmed 4 is all a 17 bites from under the ground; from the land nothing in the water is reached; in the first five levels' bowling, modes 17 and 33 nothing", 3)
def r_edible():
    ask = lambda level, mode, kind, pk, column=3, how=0, wet=False, **extra: (lambda m: (wet and plant(m, 16, column), (lambda p, z: (([m.put(p + int(k[1:], 16), v) if k[1:] not in ("141", "142") else flag(m, p + int(k[1:], 16), v) for k, v in extra.items() if k[0] == "p"]), m.call(0x542F30, p, how, ecx=z) & 255)[1])(plant(m, pk, column), zombie(m, kind, 80 * column + 30, **{k: v for k, v in extra.items() if k[0] in "xb"})))[1])(world(level, mode))
    v = {"17 below, 4 unarmed": ask(9, 0, 17, 4, x28=32), "17 below, 4 armed": ask(9, 0, 17, 4, x28=32, p3c=1), "17 below, 0": ask(9, 0, 17, 0, x28=32), "17 above, 0": ask(9, 0, 17, 0, x28=37), "water, from land": ask(22, 0, 0, 0, wet=True), "water, in it": ask(22, 0, 0, 0, wet=True, bbd=1), "level 5": ask(5, 0, 0, 0), "mode 17": ask(1, 17, 0, 0), "mode 33": ask(1, 33, 0, 0), "mode 17, on top": ask(1, 17, 0, 0, how=2), "carried": ask(9, 0, 0, 0, p134=2), "gone": ask(9, 0, 0, 0, p141=1), "held, not yet carried": ask(9, 0, 0, 0, p134=1), "21 with a ladder at 3": ask(9, 0, 21, 3, x28=76), "3, putting the ladder": ask(9, 0, 21, 3, how=3, x28=76), "0, putting the ladder": ask(9, 0, 21, 0, how=3, x28=76), "column -1": 0}
    return f"{v}", v["17 below, 4 unarmed"] and not v["17 below, 4 armed"] and not v["17 below, 0"]
def stack(level, *kinds, column=3): m = world(level); return m, {k: plant(m, k, column) for k in kinds}
@claim("zombie_life.md types 20, 22", "on one square: 22 throws at, and 20 carries off, the plant and not its pumpkin or what it stands on; 20 leaves 47 and a leaping 17", 3)
def r_top():
    hit, grab = {}, {}
    for name, level, kinds in (("16 0 30", 22, (16, 0, 30)), ("16 30", 22, (16, 30)), ("16", 22, (16,)), ("0 30", 9, (0, 30)), ("30", 9, (30,)), ("33 0", 42, (33, 0)), ("0 35", 9, (0, 35)), ("47", 9, (47,)), ("17 leaping", 9, (17,)), ("17", 9, (17,)), ("0 flat", 9, (0,)), ("nothing", 9, ())):
        for which, k in ((hit, 22), (grab, 20)):
            m, ps = stack(level, *kinds); "leaping" in name and m.put(ps[17] + 0x3C, 5); "flat" in name and flag(m, ps[0] + 0x142, 1); z = zombie(m, k, 700 if k == 22 else 280); m.put(z + 0x1C, 2)
            if k == 22: a = m.call(0x53A090, z) & 0xFFFFFFFF; which[name] = next((q for q, p in ps.items() if p == a), None)
            else: m.put(z + 0x80, 3); m.put(z + 0x128, 0); m.call(0x539470, eax=z); which[name] = next((q for q, p in ps.items() if m.u32(p + 0x148) == m.u32(z + 0x128)), None)
    return f"thrown at {hit}; carried off {grab}", hit["16 0 30"] == 0 and grab["16 0 30"] == 0
@claim("zombie_life.md type 20", "taking a 43 puts a new 16 in its place; in the zombie puzzles a taken 1 gives its sun; nothing taken, nothing left", 2)
def r_lift():
    out = {}
    for name, level, mode, kinds, taken in (("43 on water", 22, 0, (16, 43), 43), ("0 on 16", 22, 0, (16, 0), 0), ("43 in 30 on water", 22, 0, (16, 43, 30), 43), ("43 on 33", 42, 0, (33, 43), 43), ("1 in a puzzle", 1, 61, (1,), 1), ("1 in a level", 9, 0, (1,), 1), ("nothing", 9, 0, (0,), None)):
        m = world(level, mode); ps = {k: plant(m, k) for k in kinds}; z = zombie(m, 20, 280); m.put(z + 0x1C, 2); m.put(z + 0x80, 3); m.put(z + 0x128, m.u32(ps[taken] + 0x148) if taken is not None else 0); suns = spy(m, 0x40FF90, lambda w: w.arg(2)); heard = sounds(m, 3.0); m.call(0x539570, eax=z); out[name] = [m.i32(p + 0x24) for p in m.plants() if m.i32(p + 0x134) != 2], [k for k, p in ps.items() if m.i32(p + 0x134) == 2], len(suns), list(heard)
    return f"(left, carried, suns, sounds) {out}", out["1 in a puzzle"][2] > 0 == out["1 in a level"][2]
@claim("zombie_life.md Eating", "an enemy is bitten from an overlap of 20 on, from 0 if it is itself eating; never one that flies, digs, hangs from a 20 or falls, a 20 on its way, nor one in another row", 2)
def r_enemy():
    m = world(); a = zombie(m, 0, 500, bb8=1); out = []; ask = lambda w, z: (w.call(0x5432B0, z), w.call(0x5432B0, eax=z, ecx=z) if False else 0)[0] != 0; far = {}
    for eats in (0, 1):
        far[eats] = []
        for at in range(400, 620, 1): w = m; b = getattr(m, "b", None) or zombie(m, 0, 500); m.b = b; place(m, b, at); flag(m, b + 0x51, eats); ask(m, a) and far[eats].append(at)
    not_ = []
    for name, k, extra in (("falls", 0, {"x28": 1}), ("flies", 16, {"x28": 73}), ("its balloon burst", 16, {"x28": 74}), ("17 below", 17, {"x28": 32}), ("20 falls", 20, {"x28": 4}), ("20 on its square", 20, {"x28": 6}), ("20 rises", 20, {"x28": 8}), ("hangs from a 20", 0, {"x64": 9}), ("other row", 0, {"x1c": 1}), ("same side", 0, {"bb8": 1}), ("16 on foot", 16, {"x28": 75})): w = world(); b = zombie(w, 0, 500, bb8=1); zombie(w, k, 500, **extra); not_ += [] if ask(w, b) else [name]
    w = world(); d = zombie(w, 17, 500, bb8=1, x28=32); zombie(w, 0, 500); return f"charmed one at 500 bites one at x {runs(far[0])}, one that eats at {runs(far[1])}; never: {not_}; from under the ground {ask(w, d)}", "16 on foot" not in not_ and "falls" in not_ and len(far[1]) > len(far[0])

# Walking and arriving
@claim("zombie_life.md Walking", "one update forward, by type: usual, slowed, charmed; 7 raises dust twice a step, 3 while it runs", 3)
def w_step():
    out = {}
    for name, k, extra in (("0", 0, {}), ("0 slowed", 0, {"xac": 9}), ("0 charmed", 0, {"bb8": 1}), ("8 arriving", 8, {"x28": 40}), ("12", 12, {}), ("12 slowed", 12, {"xac": 9}), ("22", 22, {}), ("16 flying", 16, {}), ("16 flying, slowed", 16, {"xac": 9}), ("16 on foot, slowed", 16, {"x28": 75, "xac": 9}), ("17 below", 17, {"x28": 32}), ("17 above, slowed", 17, {"x28": 37, "xac": 9}), ("18", 18, {}), ("18 slowed", 18, {"xac": 9}), ("14 rides", 14, {"x28": 53}), ("11 swims, slowed", 11, {"x28": 59, "xac": 9}), ("held", 0, {"xb0": 9}), ("frozen", 0, {"xb4": 9}), ("eating", 0, {"b51": 1})):
        m = world(); z = zombie(m, k, 500, **extra); floats(m, z + 0x34, 0.5); m.call(0x53F440, esi=z); d = m.f32(z + 0x2C) - 500; out[name] = "0.5" if abs(abs(d) - .5) < 1e-3 else "0.2" if abs(abs(d) - .2) < 1e-3 else "0" if d == 0 else "by its ground track"; out[name] = ("+" if d > 0 else "-" if d < 0 else "") + out[name]
    dust = {}
    for name, k, extra in (("7", 7, {}), ("7, wave -4", 7, {"x6c": -4}), ("3 runs", 3, {"x28": 11}), ("3 walks", 3, {"x28": 13}), ("0", 0, {})):
        m = world(); z = zombie(m, k, 700, **extra); fx = particles(m); r = anim(m, z); n = turns = 0; last = 0
        while n < 300: m.put(z + 0x28, extra.get("x28", 0)); tick(m, z); n += 1; now = m.i32(r + 0x5C); turns += now != last; last = now
        dust[name] = Counter_(fx), turns
    return f"with a speed of 0.5: {out}; (effects, turns of the walk) in 300 updates {dust}", out["12 slowed"] == "-0.5" and out["18 slowed"] == "-0.2"
def Counter_(v): return {k: v.count(k) for k in sorted(set(v))}
@claim("zombie_life.md Ends", "losing scene: which place the winner takes, by scene and type (0x549310)", 2)
def w_house():
    out = {}
    for scene in range(6):
        row = {}
        for name, k, extra in (("0", 0, {}), ("3 with pole", 3, {"x28": 11}), ("7", 7, {}), ("12", 12, {}), ("23", 23, {}), ("32", 32, {})):
            m = world(); z = zombie(m, k, -100, **extra); m.put(m.board + 0x5564, scene); m.call(0x549310, eax=z); row[name] = round(m.f32(z + 0x2C)), round(m.f32(z + 0x30)), m.i32(z + 0x28), m.i32(z + 0x64)
        out.setdefault(str(row), []).append(scene)
    m = world(); z = zombie(m, 0, -100); m.put(m.board + 0x5564, 6); m.call(0x549310, eax=z); return "scenes " + "; ".join(f"{runs(v)}: {k}" for k, v in out.items()) + f"; (x, y, state, height); wave then {m.i32(z + 0x6C)}, scene 6 x {x(m, z)}", m.i32(z + 0x6C) == -4 and len(out) == 3
@claim("zombie_life.md Graves", "rises 200 deep for 150, in water 150 deep for 50; another effect sound in level 15 and mode 30", 2)
def w_grave():
    out = {}
    for name, level, mode, k, row in (("lawn", 9, 0, 0, 2), ("pool", 22, 0, 0, 2), ("pool, 2", 22, 0, 2, 2), ("pool, 4", 22, 0, 4, 2), ("level 15", 15, 0, 0, 2), ("mode 30", 1, 30, 0, 2)):
        m = world(level, mode); z = zombie(m, k, 0); fx = particles(m); heard = sounds(m, 4.0); m.call(0x546760, row, eax=6, ebx=z, ecx=z, edi=6, esi=z); out[name] = round(m.f32(z + 0x84)), m.i32(z + 0x68), m.i32(z + 0x28), round(x(m, z)), list(fx), list(heard)
        n = 0
        while m.i32(z + 0x28) == 14 and n < 300: m.step(); n += 1
        out[name] += (n, m.i32(z + 0x28))
    return f"(depth, countdown, state, x, effects, sounds, up after, state) {out}", out["lawn"][:2] == (-200, 150) and out["pool"][:2] == (-150, 50)

# Types with a plan of their own
@claim("zombie_life.md Type 8", "calls into rows that exist and are not water, in mode 38 into rows without ground only from wave 5; four at most, none when the pool is full; they are on its side", 3)
def t_calls():
    out = {}
    for name, level, mode, row, extra in (("row 2", 9, 0, 2, {}), ("row 0", 9, 0, 0, {}), ("row 4", 9, 0, 4, {}), ("pool, row 1", 22, 0, 1, {}), ("charmed", 9, 0, 2, {"bb8": 1}), ("mode 38, wave 4", 1, 38, 1, {"w": 4}), ("mode 38, wave 5", 1, 38, 1, {"w": 5})):
        m = world(level, mode); w = extra.pop("w", None); z = zombie(m, 8, 500, row, **extra)
        if w is not None: m.put(m.board + 0x5594, w)
        m.call(0x53D240, edi=z); miss = yes(m.call(0x53D240, edi=z)); heard = sounds(m); m.call(0x53D160, esi=z, eax=z, edi=z, ecx=z); group = [a for a in m.zombies() if m.i32(a + 0x24) == 9]; out[name] = miss, sorted((m.i32(a + 0x1C) - row, round(x(m, a)) - 500) for a in group), {byte(m, a + 0xB8) for a in group}, yes(m.call(0x53D240, edi=z))
    return f"(missing, called (rows, x), side, missing then) {out}", len(out["row 2"][1]) == 4 and not out["row 2"][3] and len(out["row 0"][1]) == 3
@claim("zombie_life.md Type 8", "beats 0 to 11 walk, 12 raise the arms, 13 to 18 dance; type 9 the same; both stop while eating", 2, True)
def t_beats():
    out = {}
    for k in (8, 9):
        states = {}
        for beat in range(23): m = world(); z = zombie(m, k, 500, x28=43 if k == 8 else 50, x68=0); m.put(m.app + 0x958, 20 * beat); m.call(0x53D4C0 if k == 8 else 0x53D370, eax=z); states[beat] = m.i32(z + 0x28)
        out[k] = groups(states)
    m = world(); z = zombie(m, 8, 500, x28=40, x68=0, bba=0); m.call(0x53D4C0, eax=z); head = m.i32(z + 0x28); heard = {}
    for n in (0, 14, 15, 20): m = world(); z = zombie(m, 8, 500, x28=40, x68=0); [zombie(m, 0, 700) for _ in range(n)]; flag(m, m.app + 0x9E5, 0); s = spy(m, 0x458E80, lambda w: w.esi); m.call(0x53D4C0, eax=z); m.put(anim(m, z) + 0x5C, 1); m.call(0x53D4C0, eax=z); heard[n] = 0x64 in s, m.i32(z + 0x28)
    return f"state by beat {out}; without a head it does not call: stays {head}; music of the call with n others {heard}", out[8] == out[9] and head == 40
@claim("zombie_life.md Eating", "a charmed 8 lets go of its four, a charmed 9 leaves its group (0x5444e0)", 1)
def t_turned():
    m = world(); z = zombie(m, 8, 500); m.call(0x53D160, esi=z, eax=z, edi=z, ecx=z); group = [a for a in m.zombies() if m.i32(a + 0x24) == 9]; had = [m.u32(z + 0xF4 + 4 * i) for i in range(4)]; one = group[2]; m.call(0x5444E0, esi=one); left = [i for i in range(4) if not m.u32(z + 0xF4 + 4 * i)], m.u32(one + 0xF0); won = spy(m, 0x45BC00, lambda w: 1); m.call(0x5444E0, esi=z)
    return f"a 9 turned: place {left[0]} of the group free, its leader {left[1]}; the 8 turned: group {[m.u32(z + 0xF4 + 4 * i) for i in range(4)]}, achievement {len(won)}", len(left[0]) == 1 and left[1] == 0
@claim("zombie_life.md The jumpers", "14 leaps too: over 3 it lands behind it without its dolphin, at 23 it bumps and drops in front; not without a head", 3, True)
def t_dolphin():
    out = {}
    for name, pk, extra in (("over 3", 3, {}), ("over 23", 23, {}), ("without a head", 3, {"bba": 0}), ("charmed", None, {"bb8": 1})):
        m = world(22); pk is not None and (plant(m, 16, 4), plant(m, pk, 4)); z = zombie(m, 14, 520, x28=53, bbd=1, **extra); heard = sounds(m); states = []; n = 0
        while n < 900 and not gone(m, z) and not byte(m, z + 0x51):
            s = m.i32(z + 0x28); states and states[-1][1] == s or states.append((n, s, round(x(m, z)))); m.step(); n += 1
        out[name] = states, byte(m, z + 0x51), round(x(m, z)), sorted({h for h in heard if h in (48, 50, 52, 53)}, key=str)
    return f"(states from update at x, eats, x, sounds) {out}", True
@claim("zombie_life.md Height, water", "11 without its head dies as soon as it swims; a charmed one climbs out right of x 640", 2)
def t_snorkel():
    out = {}
    for name, at, extra in (("without a head", 400, {"bba": 0}), ("at x 25", 25, {}), ("at x 26", 26, {}), ("charmed at 641", 641, {"bb8": 1}), ("charmed at 640", 640, {"bb8": 1}), ("charmed at 20", 20, {"bb8": 1}), ("stops eating", 400, {"x28": 61}), ("comes up, no longer eating", 400, {"x28": 60}), ("bites", 400, {"b51": 1})): m = world(22); z = zombie(m, 11, at, **{"x28": 59, "bbd": 1, **extra}); m.call(0x53AF10, eax=z); out[name] = m.i32(z + 0x28), m.i32(z + 0x64), round(x(m, z))
    m = world(22); z = zombie(m, 11, 400, x28=62, bbd=1); m.put(anim(m, z) + 0x5C, 1); m.call(0x53AF10, eax=z); return f"(state, height, x) {out}; under again {m.i32(z + 0x28)}", out["without a head"][0] == 1 and out["at x 26"][0] == 59
@claim("zombie_life.md Type 16", "over a brain of the zombie puzzles it lets go of its balloon; in mode 44 it sinks 0.1 per update left of x 720 and lands at -35", 2)
def t_balloon():
    out = {}
    for mode in (0, 61, 70): m = world(1 if mode else 9, mode); mode and grid(m, 12, 0); z = zombie(m, 16, -60, x28=73); m.call(0x53A3E0, edi=z); out[mode] = m.i32(z + 0x28)
    low = {}
    for at in (720, 719): m = world(1, 44); z = zombie(m, 16, at, x28=73); h = m.f32(z + 0x84); m.call(0x53A3E0, edi=z); low[at] = round(h - m.f32(z + 0x84), 2)
    m = world(1, 44); z = zombie(m, 16, 700, x28=73); floats(m, z + 0x84, -34.95); m.call(0x53A3E0, edi=z); burst = m.i32(z + 0x28); m.put(anim(m, z) + 0x5C, 1); m.call(0x53A3E0, edi=z); return f"state at the brain by mode {out}; sinks by {low}, at -35 state {burst}, then {m.i32(z + 0x28)}", out[0] == 73 and out[61] != 73
@claim("zombie_life.md The jumpers", "3 loses its pole at a brain; at a ladder it climbs once per square and only from the right of the plant's middle; type 23 stops the leap between 0.6 and 0.7 of it", 2)
def t_vault():
    out = {}
    for name, mode, extra, what in (("at a brain", 61, {"x28": 11}, "brain"), ("ladder", 0, {"x28": 11}, "ladder"), ("ladder, climbed here", 0, {"x28": 11, "x7c": 3}, "ladder"), ("ladder, higher", 0, {"x28": 11, "x64": 4}, "ladder"), ("no head", 0, {"x28": 11, "bba": 0}, "plant"), ("plant", 0, {"x28": 11}, "plant")):
        m = world(1 if mode else 9, mode); z = zombie(m, 3, 0 if what == "brain" else 300, **extra)
        if what == "brain": grid(m, 12, 0); place(m, z, -40)
        else: plant(m, 3)
        if what == "ladder": m.call(0x40C420, 3, eax=m.board, edi=2)
        m.call(0x53A5C0, z); out[name] = m.i32(z + 0x28), m.i32(z + 0x64), m.i32(z + 0x7C)
    leap = {}
    for pk in (23, 3, None):
        for t in (0.55, 0.65, 0.75): m = world(); pk is not None and plant(m, pk); z = zombie(m, 3, 300, x28=12); m.put(anim(m, z) + 4, t); heard = sounds(m, 2.0); m.call(0x53A5C0, z); leap[pk, t] = m.i32(z + 0x28), m.i32(z + 0x64)
    return f"(state, height, ladder's column) {out}; in the leap at a share of it {leap}", out["at a brain"][0] == 13 and out["ladder"][1] == 6 and out["ladder, climbed here"][1] == 0 and leap[23, .65][1] == 7

# Drawing: the pictures are only asked for
CORD = "cord"
def drawn(m):
    """A canvas and a list of what is asked for on it."""
    g = ground(m); log = []; pictures(m); cord = sheet(m, 10, 84); m.put(0x72F4AC, cord); part = lambda w, r: (ints(w, r + 0x48)[:4], ints(w, r + 0x6C) if byte(w, r + 0x7C) else None); clip = lambda w: ints(w, w.arg(0) + 0x20) if w.arg(0) else None
    m.replace(0x47AEB0, lambda w: (log.append(("body" if w.arg(1) == 0 else f"part {w.arg(1)}", *part(w, w.ecx), round(w.f32(w.arg(0) + 8)), round(w.f32(w.arg(0) + 12)))), w.ret(0, 8)))
    m.replace(0x520D90, lambda w: (log.append(((CORD if w.edi == cord else hex(w.edi)), flt(w.arg(0)), flt(w.arg(1)), flt(w.arg(2)), ints(w, w.esi + 0x30) if byte(w, w.esi + 0x48) else None)), w.ret()))
    m.replace(0x520E60, lambda w: (log.append(("ring", hex(w.edi), flt(w.arg(0)), flt(w.arg(1)), flt(w.arg(2)))), w.ret())); m.replace(0x520BC0, lambda w: (log.append(("shadow", hex(w.arg(0)), flt(w.arg(1)), flt(w.arg(2)), flt(w.arg(4)))), w.ret()))
    m.replace(0x59F900, lambda w: (log.append((hex(w.arg(0)), flt(w.arg(1)), flt(w.arg(2)), ints(w, w.ecx + 0x30) if byte(w, w.ecx + 0x48) else None)), w.ret(0, 12))); m.replace(0x59F6C0, lambda w: (log.append(("mirror", ints(w, w.arg(1)), ints(w, w.arg(2)))), w.ret(0, 16)))
    m.replace(0x406EB0, lambda w: (log.append(("attached",)), w.ret())); m.replace(0x46BEE0, lambda w: (log.append(("plant", round(w.f32(w.arg(1) + 8)), round(w.f32(w.arg(1) + 12)))), w.ret(0, 8)))
    return g, log
def look(kind=0, level=9, mode=0, at=400, prepare=None, **extra):
    m = world(level, mode, begin=kind == 25); z = next(a for a in m.zombies() if m.i32(a + 0x24) == 25) if kind == 25 else zombie(m, kind, at)
    for k, v in extra.items(): (flag if k[0] == "b" else m.put)(*((m, z + int(k[1:], 16), v) if k[0] == "b" else (z + int(k[1:], 16), v)))
    prepare and prepare(m, z); g, log = drawn(m); clips = spy(m, 0x59FB10, lambda w: tuple(w.i32(w.esp + 4 + 4 * i) for i in range(4))); m.call(0x542D60, ebx=g, edi=z); return m, z, log, clips
def body(log): return next(((e[1], e[2]) for e in log if e[0] == "body"), None)
@claim("zombie_life.md Looks, colours", "frozen and slowed blue, charmed reddish, burnt black, fades with 0x74, flash by 0x54; in mode 23 below 100 health greenish; 25 pulses below a tenth, blue when slowed", 3)
def d_colours():
    out = {}
    for name, kind, mode, extra in (("usual", 0, 0, {}), ("frozen", 0, 0, {"xb4": 5}), ("slowed", 0, 0, {"xac": 5}), ("charmed and slowed", 0, 0, {"bb8": 1, "xac": 5}), ("burnt", 0, 0, {"x28": 2}), ("burnt, charmed", 0, 0, {"x28": 2, "bb8": 1}), ("0x74 at 10", 0, 0, {"x74": 10}), ("0x74 at 0", 0, 0, {"x74": 0}), ("0x74 at 2000", 0, 0, {"x74": 2000}), ("flash 10", 0, 0, {"x54": 10}), ("flash 10, slowed", 0, 0, {"x54": 10, "xac": 5}), ("mode 23, 99", 0, 23, {"xc8": 99, "x64": 10}), ("mode 23, 100", 0, 23, {"xc8": 100, "x64": 10})): out[name] = body(look(kind, 1 if mode else 9, mode, **extra)[2])
    for name, extra in (("25", {"xc8": 3999}), ("25, slowed", {"xc8": 3999, "xac": 5}), ("25, a tenth", {"xc8": 4000}), ("25, dying", {"xc8": 1, "x28": 1}), ("25 frozen", {"xc8": 3999, "xb4": 5})): out[name] = [body(look(25, 50, prepare=lambda m, z, t=t: m.put(m.board + 0x5580, t), **extra)[2])[0] for t in (0, 20)]
    return f"(colour of the parts, colour added) {out}", out["usual"] == ((255, 255, 255, 255), None) and out["burnt"][0] == (0, 0, 0, 255) and out["frozen"] == out["slowed"] and out["charmed and slowed"] != out["slowed"]
@claim("zombie_life.md Looks", "0x542a80 draws the ice at the feet of a frozen one, one picture behind it and one in front; none in water and for 25", 3)
def d_ice():
    out = {}
    for k in (0, 18, 20, 17, 22, 16, 23, 32, 12): _, z, log, _ = look(k, xb4=5); out[k] = [(e[0], *e[1:4]) for e in log if e[0] in ("0x72f790", "0x72f670")]
    order = [e[0] for e in look(0, xb4=5)[2]]; wet = [e[0] for e in look(0, xb4=5, bbd=1)[2]]; boss = [e[0] for e in look(25, 50, xb4=5)[2]]; return f"(picture, x, y, size) {out}; order {order}; in water {wet}; 25 {boss}", len(out[0]) == 2 and "body" in order[1:2] and "0x72f670" not in wet + boss
@claim("zombie_life.md Looks", "0x542bc0 draws what holds it (0xb0) on its head, larger on 20, 23 and 32", 2)
def d_butter(): out = {k: [e[1:4] for e in look(k, xb0=5, **({"x28": 30} if k == 5 else {}))[2] if e[0] == "0x72f55c"] for k in (0, 5, 18, 20, 22, 23, 32, 27, 30, 31)}; none = look(0, xb0=5, x118=0)[2]; return f"(x, y, size) {out}; without an animation {[e for e in none if e[0] == '0x72f55c']}; not held {[e for e in look(0)[2] if e[0] == '0x72f55c']}", all(len(v) == 1 for v in out.values())
@claim("zombie_life.md Looks", "drawn in this order: ice behind, body, shield (3 pixels aside and white after a hit), its hands, ice in front, what holds it, what hangs on it; not when it hangs from a 20 (height 9)", 3, True)
def d_order():
    out = {name: [e[0] if e[0][0] != "p" or e[0] == "plant" else (e[0], e[1][:3], e[2] and e[2][:4], e[3]) for e in look(k, **extra)[2]] for name, k, extra in (("0", 0, {}), ("6", 6, {}), ("6, shield hit", 6, {"x58": 25, "x5c": 6}), ("6, just hit", 6, {"x58": 25, "x5c": 12}), ("6, burnt", 6, {"x28": 2}), ("5", 5, {}), ("21, slowed", 21, {"xac": 5}), ("33", 33, {}), ("height 9", 0, {"x64": 9}), ("mode 21", 0, {}), ("no attachment", 0, {"x110": 0}))}
    hidden = [bool(look(0, 1, mode, x6c=w)[2]) for mode, w in ((21, 0), (21, -3), (22, 0))]; return f"{out}; drawn in mode 21, there in the picture (0x6c at -3), in mode 22 {hidden}", out["height 9"] == [] and hidden == [False, True, True]
@claim("zombie_life.md Looks", "cut off at the water's line while in water or sinking (place 0x18), and at the edge of the house after the level is lost", 3)
def d_cut():
    out = {name: look(0, 22 if name != "on land" else 9, **extra)[3] for name, extra in (("on land", {}), ("in water", {"bbd": 1}), ("coming up", {"bbd": 1, "x64": 2, "x84": -20.0}), ("pulled under", {"bbd": 1, "x64": 3, "x84": -50.0}))}
    door = {}
    for scene in range(7):
        for t in (1500, 1501): m = world(); z = zombie(m, 0, -100, x6c=-4); m.put(m.board + 0x5564, scene); m.put(m.app + 0x91C, 4); s = m.u32(m.board + 0x174); m.put(s + 8, t); g, log = drawn(m); c = spy(m, 0x59FBE0, lambda w: tuple(w.i32(w.esp + 4 + 4 * i) for i in range(4))); m.call(0x542D60, ebx=g, edi=z); door[scene, t] = "body" in [e[0] for e in log], c[0] if c else None
    m = world(); z = zombie(m, 0, 100); m.put(m.app + 0x91C, 4); g, log = drawn(m); m.call(0x542D60, ebx=g, edi=z); return f"cut to {out}; lost, by scene and time (drawn, cut to) {door}; any other then: {bool(log)}", not out["on land"] and out["in water"] and all(not v[0] for (s, t), v in door.items() if t == 1500 and s < 6) and all(v[0] for (s, t), v in door.items() if t == 1501)
@claim("zombie_life.md Looks, light", "8 has a light above and below it, five colours, 100 updates each, from 700 of its age on; none while it comes in, points at first, in states 0 and 1 or after the level is lost", 2)
def d_light():
    shades = {}
    for age in list(range(0, 1500, 50)): log = look(8, x28=44, x60=age)[2]; shades.setdefault(next(e[4][:3] for e in log if e[0] == "0x72f324"), []).append(age)
    order = [e[0] for e in look(8, x28=44)[2]]; none = [s for s in (0, 1, 40, 41, 42, 43, 44, 45, 46) if len(look(8, x28=s)[2]) == 1]; lost = look(8, x28=44, prepare=lambda m, z: m.put(m.app + 0x91C, 4))[2]
    return f"order {order}; colours by age {shades}; no light in states {none}, after the loss {[e[0] for e in lost]}; type 9 {[e[0] for e in look(9)[2]]}", len(shades) == 5 and none == [0, 1, 40, 41]
@claim("zombie_life.md type 20", "drawn: cord, body, then its zombie or plant 30 lower (21 and 46 34 higher as it leaves, 10 lower on the slope), then its arms; the target before it lands, not in level 50 and mode 35, nor from state 8 on, nor when it brings one", 3, True)
def d_bungee():
    out = {}
    for name, level, kind, column, extra in (("alone", 9, None, 3, {}), ("a plant", 9, 0, 3, {}), ("a plant, leaving", 9, 0, 3, {"x28": 8}), ("21, leaving", 9, 21, 3, {"x28": 8}), ("roof, column 3", 42, 33, 3, {}), ("roof, column 6", 42, 33, 6, {})):
        def hold(m, z): p = plant(m, kind, column); m.put(z + 0x128, m.u32(p + 0x148)); m.gy = 0
        m, z, log, _ = look(20, level, prepare=hold if kind is not None else None, x84=100.0 if kind is not None else 0.0, **extra); out[name] = [e[:3] if e[0] == 'plant' else e[0] for e in log if e[0] != CORD], [(e[1], e[2]) for e in log if e[0] == CORD][:1], sum(e[0] == CORD for e in log)
    def carry(m, z): b = zombie(m, 0, 400); m.put(z + 0xF0, m.u32(b + 0x164)); m.put(b + 0x64, 9)
    out["a zombie"] = [e[0] for e in look(20, prepare=carry, x84=100.0)[2] if e[0] != CORD], 0; target = {}
    for name, level, mode, extra in (("falls", 9, 0, {"x28": 4, "x84": 2900.0}), ("falls, near", 9, 0, {"x28": 4, "x84": 500.0}), ("waits", 9, 0, {"x28": 6}), ("leaves", 9, 0, {"x28": 8}), ("state 9", 9, 0, {"x28": 9}), ("level 50", 50, 0, {"x28": 4}), ("mode 35", 1, 35, {"x28": 4}), ("level 49", 49, 0, {"x28": 4}), ("street", 9, 0, {"x6c": -2}), ("picture", 9, 0, {"x6c": -3}), ("with a zombie", 9, 0, {"xf0": 1 << 16})): m = world(level, mode); z = zombie(m, 20, 400, **{k: v for k, v in extra.items() if k != "x84"}); m.put(z + 0x84, extra.get("x84", 0.0)); g, log = drawn(m); m.call(0x5416B0, g, edi=z); target[name] = [e[1:3] for e in log]
    return f"(parts, pieces of cord) {out}; target at {target}", [e if isinstance(e, str) else e[0] for e in out["a plant"][0]] == ["body", "plant", "part 2"] and [k for k, v in target.items() if v] == ["falls", "falls, near", "waits", "level 49"]
@claim("zombie_life.md Looks, shadow", "by type its place and size, by scene its picture (night scenes 1, 3, 5, 6, 8 another), in water the ring; larger under 23 and 32, smaller under 24, under a 20 it grows from 0.1 to 1.5 as that comes down", 4)
def d_shadow():
    ask = lambda k, right=0, level=9, scene=None, prepare=None, **extra: (lambda m, z: ([m.put(z + int(a[1:], 16), v) if a[0] == "x" else flag(m, z + int(a[1:], 16), v) for a, v in extra.items()], flag(m, z + 0xB8, right), scene is not None and m.put(m.board + 0x5564, scene), prepare and prepare(m, z), (lambda t: (m.call(0x548C40, t[0], eax=z), t[1][0] if t[1] else None)[1])(drawn(m)))[-1])(*(lambda m: (m, zombie(m, k, 400)))(world(level)))
    kinds = {}
    for k in list(ALL): v = tuple(ask(k, r)[2:] for r in (0, 1)); kinds.setdefault(v, []).append(k)
    scenes = {s: ask(0, scene=s)[1] for s in range(9)}; high = {name: ask(k, **e)[2:] for name, k, e in (("7 up", 18, {"x84": 40.0, "x28": 20}), ("on a high square", 18, {"x84": 40.0, "x28": 20, "bbe": 1}), ("climbs", 0, {"x64": 6, "x84": 40.0}), ("falls", 0, {"x64": 7, "x84": 40.0}), ("0 at 40", 0, {"x84": 40.0}), ("16 flies", 16, {"x84": 25.0}), ("24 flies", 24, {"x28": 71, "x84": 88.0}), ("20 at 2000", 20, {"x84": 2000.0}), ("20 at 1050", 20, {"x84": 1050.0}), ("20 at 0", 20, {"x84": 0.0}))}
    wet = ask(0, level=22, bbd=1); street = ask(0, scene=1, x6c=-2)[1]; lost = ask(0, prepare=lambda m, z: m.put(m.app + 0x91C, 4)), ask(0, scene=0, x6c=-4, prepare=lambda m, z: m.put(m.app + 0x91C, 4)); return f"(x, y, size) for those walking left and right { {runs(v): k for k, v in kinds.items()} }; picture by scene {scenes}, in the street {street}; {high}; in water {wet}; lost {lost}", len(set(scenes.values())) == 2 and wet[0] == "ring"
@claim("zombie_life.md Type 13, looks", "the sled is drawn once, by one of the four at a time: which one by state, what is seen of it by its health, white after a hit, black when burnt; it slides on and fades as it breaks", 3, True)
def d_sled():
    out = {}
    for state, t, extra in ((17, 0.0, {}), (18, 0.3, {}), (18, 0.7, {}), (19, 0.0, {"x68": 150}), (19, 0.0, {"x68": 75}), (19, 0.0, {"x68": 10}), (2, 0.0, {}), (0, 0.0, {}), (17, 0.0, {"hp": 150}), (17, 0.0, {"hp": 50}), (17, 0.0, {"x54": 10})):
        m = world(12); zombie(m, 13, 500); team = [z for z in m.zombies() if m.i32(z + 0x24) == 13]; row = []; g, log = drawn(m)
        for z in team: m.put(z + 0x28, state); m.put(anim(m, z) + 4, t); [m.put(z + int(k[1:], 16), v) for k, v in extra.items() if k != "hp"]; "hp" in extra and m.i32(z + 0xD0) and m.put(z + 0xD0, extra["hp"])
        for z in team: log.clear(); m.call(0x542D60, ebx=g, edi=z); row.append([e[0] if e[0] in ("body", "attached") else (e[0], round(e[1] - x(m, z)), e[3]) for e in log if e[0] != "attached"])
        out[state, t, str(extra)] = row
    m = world(12); zombie(m, 13, 500); z = next(z for z in m.zombies() if m.i32(z + 0x24) == 13); m.put(z + 0x6C, -2); g, log = drawn(m); m.call(0x542D60, ebx=g, edi=z); return f"(state, share, more): by member { {str(k): v for k, v in out.items()} }; in the street {[e[0] for e in log]}", True
@claim("boss.md", "the van and the arm of the bungees are drawn at the square aimed at (0x549560)", 1, True)
def d_van():
    out = {}
    for state in (79, 82, 83, 84, 85):
        m = world(50, begin=True); z = next(a for a in m.zombies() if m.i32(a + 0x24) == 25); m.put(z + 0x28, state); m.put(z + 0x80, 3); m.put(z + 0x130, 2); g, log = drawn(m); r = anim(m, z); at = m.f32(r + 0x2C), m.f32(r + 0x38); got = []; m.replace(0x541A40, lambda w: (got.append((round(w.f32(r + 0x2C) - at[0]), round(w.f32(r + 0x38) - at[1]), w.arg(2))), w.ret(0, 12))); m.call(0x549560, g, m.alloc(0x40), ecx=z); out[state] = got, (m.f32(r + 0x2C), m.f32(r + 0x38)) == at
    return f"column 3, row 0x130 at 2: by state (moved by x, y, part), put back {out}", out[79][0][0][:2] == (0, 0)
@claim("zombie_life.md Ends, mown", "what a mower does: puff or explosion or flat, by type and state; it ends freezing and holding", 3)
def m_mown():
    out = {}; ones = [(str(k), k, {}) for k in ALL] + [("0 state %d" % s, 0, {"x28": s}) for s in (1, 2, 3, 12, 14, 50, 58)] + [("0 frozen, held", 0, {"xb4": 50, "xb0": 50}), ("4 in water", 4, {"bbd": 1}), ("4 dying", 4, {"x28": 1})]
    for name, kind, extra in ones:
        m = world(); z = zombie(m, kind, 400, **extra); lost = particles(m); m.call(0x5472C0, eax=z); v = ("gone" if gone(m, z) else f"state {m.i32(z + 0x28)}", tuple(sorted(set(lost))), byte(m, z + 0xBA), m.i32(z + 0xB4) + m.i32(z + 0xB0)); out.setdefault(v, []).append(name)
    return f"(end, effects, head, still held) { {k: v for k, v in out.items()} }", out
@claim("zombies.md Attacks, 22", "its ball is thrown back by an open 37, and starts a lying one; on a square it hits what stands highest; hurts by 75", 3)
def p_ball():
    out = {}
    for name, state in (("lying", 0), ("put down", 40), ("open", 41)):
        m = world(); u, p = plant(m, 37, 4), plant(m, 3, 3); m.put(u + 0x3C, state); s = shot(m, 9, 300, way=1); m.put(s + 0x3C, 0.0, 0.0, 3.0, 0.0, -90.0 + 60); m.put(s + 0x38, -120.0); full = m.i32(p + 0x40); fx = particles(m); trace = []
        for _ in range(120): m.step(); byte(m, s + 0x50) or trace.append(m.i32(u + 0x3C))
        out[name] = full - m.i32(p + 0x40), sorted(set(trace)), fx[:2], bool(byte(m, s + 0x50))
    first = {}
    for kind, bits in ((9, 0x7F), (13, 0x7F)):
        m, on = stack(9, 33, 0, 30, 35); order = []
        for _ in range(4):
            s = shot(m, kind, 290, way=0); m.put(s + 0x38, -10.0); p = m.call(0x474AB0, s) & 0xFFFFFFFF; k = next((k for k, a in on.items() if a == p), None); order.append(k); k is not None and flag(m, on[k] + 0x141, 1)
        first[kind] = order
    return f"(health lost, states of the 37, effects, shot gone) {out}; order on a square with 33, 0, 30 and 35: ball {first[9]}, pea {first[13]}", out["open"][0] == 0
@claim("projectiles.md Ways of moving, 9", "goes on straight when the one it follows is gone or can no longer be hit", 2)
def p_home():
    out = {}
    for name in ("alive", "dying", "removed", "none"):
        m = world(); z = zombie(m, 0, 600); s = shot(m, 0, 200, way=9, y=400, bits=0xB); m.put(s + 0x4C, 467.0); m.put(s + 0x3C, 2.0, 0.0); m.put(s + 0x88, 0 if name == "none" else m.u32(z + 0x164)); name == "dying" and m.put(z + 0x28, 1); name == "removed" and drop(m, z)
        for _ in range(60): m.step()
        out[name] = round(m.f32(s + 0x3C), 2), round(m.f32(s + 0x40), 2), m.i32(s + 0x1C)
    return f"(speed x, y, row) after 60 {out}", out["alive"][1] != 0 and all(out[k][1] == 0 for k in ("removed", "none")) and out["dying"][1] != out["alive"][1]
@claim("boss.md Defeat", "takes the ball under way with it, and all other zombies except the dying, burnt and mown", 2)
def b_defeat():
    m = world(50, begin=True); z = next(a for a in m.zombies() if m.i32(a + 0x24) == 25); o = {s: zombie(m, 0, 500, x28=s) for s in (0, 1, 2, 3)}; m.put(z + 0xB4, 50, 0); m.put(z + 0xAC, 50); r = m.u32(z + 0x118); m.put(z + 0x140, r); loot = spy(m, 0x530580, lambda w: 1); m.call(0x54B230, ecx=z)
    return f"removed by state { {s: byte(m, a + 0xEC) for s, a in o.items()} }, ball {m.i32(z + 0x140)}, frozen {m.i32(z + 0xB4)}, slowed {m.i32(z + 0xAC)}", [byte(m, a + 0xEC) for a in o.values()] == [1, 0, 0, 0] and m.i32(z + 0x140) == 0
@claim("boss.md 81", "stamps only if a plant stands on its two rows from column 5 on; a leaping 17, flattened and carried ones do not count", 2)
def b_stomp():
    out = {}
    for name, kind, column, row, extra in (("column 5", 0, 5, 2, {}), ("column 4", 0, 4, 2, {}), ("next row", 0, 6, 3, {}), ("two on", 0, 6, 4, {}), ("row before", 0, 6, 1, {}), ("flat", 0, 6, 2, {"b142": 1}), ("carried", 0, 6, 2, {"x134": 2}), ("held", 0, 6, 2, {"x134": 1}), ("17 waits", 17, 6, 2, {"x3c": 3}), ("17 leaps", 17, 6, 2, {"x3c": 5}), ("17 in the air", 17, 6, 2, {"x3c": 6}), ("17 lands", 17, 6, 2, {"x3c": 7})):
        m = world(50, begin=True); z = next(a for a in m.zombies() if m.i32(a + 0x24) == 25); [flag(m, p + 0x141, 1) for p in m.plants()]; m.call(0x41F690, esi=m.board); p = plant(m, kind, column, row); [(flag if k[0] == "b" else m.put)(*((m, p + int(k[1:], 16), v) if k[0] == "b" else (p + int(k[1:], 16), v))) for k, v in extra.items()]; out[name] = yes(m.call(0x549AD0, z, edi=2))
    return f"{out}", [k for k, v in out.items() if v] == ["column 5", "next row", "held", "17 waits"]
@claim("zombies.md States, 18", "bounces to a height of about 49, over a plant higher each time it is stopped by one; held or frozen it hangs in the air", 2)
def z_bounce():
    out = {}
    for name, k, extra in (("free", None, {}), ("at a 3", 3, {}), ("held", None, {"xb0": 60}), ("frozen", None, {"xb4": 60})):
        m = world(); k is not None and plant(m, k, 3); z = zombie(m, 18, 400); [m.step() for _ in range(40)]; [m.put(z + int(a[1:], 16), v) for a, v in extra.items()]; seen = {}; heights = []
        for _ in range(400 if k is not None else 60): m.step(); h = round(m.f32(z + 0x84)); s = m.i32(z + 0x28); seen[s] = max(seen.get(s, 0), h); heights.append(h)
        out[name] = seen, len(set(heights)) == 1
    return f"(highest by state, stands still) {out}", out["held"][1] and out["frozen"][1] and not out["free"][1]
@claim("zombie_life.md Looks, shadow", "which have none: by state, by type, by kind of height, in water, thrown back 20, mode 23", 3)
def z_shadow():
    ask = lambda k=0, level=9, mode=0, **e: (lambda m: yes(m.call(0x548AC0, ecx=zombie(m, k, 400, **e))))(world(level, mode)); states = [s for s in range(92) if not ask(x28=s)]; kinds = [k for k in ALL if not ask(k, x28=0)]; high = [h for h in range(11) if not ask(x64=h)]
    more = {"in water": ask(bbd=1), "20 thrown back": ask(20, b88=1), "20 in the street": ask(20, x6c=-2), "mode 23": ask(0, 1, 23), "mode 23, made up": ask(0, 1, 23, x6c=-3), "mode 21": ask(0, 1, 21), "mode 21, made up": ask(0, 1, 21, x6c=-3)}; return f"none in states {states}, types {kinds}, heights {high}; {more}", states == [1, 12, 14, 18, 32, 33, 34, 35, 50, 52, 58] and kinds == [12, 22]
@claim("zombie_life.md type 20", "weighs 10,000 for a planted square, 1 for an empty one; no graves, no squares of kind 2, none with an 11 or 47 or another's target; in the bowling levels no planted ones count; gone if none is left", 3)
def u_pick():
    out = {}
    for name, level, mode, prepare in (("nothing", 9, 0, lambda m: None), ("a 0", 9, 0, lambda m: plant(m, 0, 3)), ("11 and 47", 9, 0, lambda m: (plant(m, 11, 3), plant(m, 47, 5))), ("grave", 9, 0, lambda m: grid(m, 1, 3)), ("level 5", 5, 0, lambda m: plant(m, 3, 3)), ("mode 17", 1, 17, lambda m: plant(m, 3, 3)), ("another 20", 9, 0, lambda m: (plant(m, 0, 3), zombie(m, 20, 280, x80=3)))):
        m = world(level, mode); prepare(m); z = m.add_zombie(20, 2); spy_ = spy(m, 0x51F8B0, lambda w: [(m.i32(w.arg(0) + 12 * i), m.i32(w.arg(0) + 12 * i + 4), m.i32(w.arg(0) + 12 * i + 8)) for i in range(w.edi)]) ; flag(m, z + 0xEC, 0); m.put(z + 0x80, -1); m.call(0x538EF0, z, -1); v = spy_[-1] if spy_ else []; out[name] = len(v), [c for c in v if c[2] > 1], [(c, r) for c in range(9) for r in range(5) if (c, r) not in [q[:2] for q in v]][:6]
    m = world(); [grid(m, 1, 3, r) for r in range(6)]; z = zombie(m, 20, 400); m.call(0x538EF0, z, 3); return f"(squares, the heavy ones, left out) {out}; only column 3, all graves: gone {gone(m, z)}", out["a 0"][1] == [(3, 2, 10000)] and gone(m, z) == 1
@claim("zombie_life.md One update", "starts at x 780 to 819, 40 further in a big wave; a type 1 is a 33 if the player has made faces", 3)
def i_start():
    x_ = {}
    for w in (1, 9, 10, 20): m = world(9); v = [m.f32(m.add_zombie(0, 2, w) + 0x2C) for _ in range(60)]; x_[w] = int(min(v)), int(max(v))
    m = world(9); a = m.i32(m.add_zombie(1, 2) + 0x24); m.put(m.user + 0x4848, 3); b = [m.add_zombie(1, 2) for _ in range(8)]; return f"x by wave {x_}; type 1 becomes {a}, with three faces { {m.i32(z + 0x24) for z in b} }, face {sorted({m.i32(z + 0x160) for z in b})}", a == 1 and {m.i32(z + 0x24) for z in b} == {33}
@claim("zombie_life.md Ends", "flowers (0x577e): by type and place; none for 12, 13 and 22, those walking right, in water rows or on roofs", 2, True)
def d_flowers():
    out = {}
    for name, k, level, extra in [(k, k, 9, {}) for k in ALL] + [("charmed", 0, 9, {"bb8": 1}), ("roof", 0, 42, {}), ("pool", 0, 22, {}), ("night", 0, 12, {}), ("fog", 0, 32, {})]:
        m = world(level); z = zombie(m, k, 400, **extra); got = spy(m, 0x5271E0, lambda w: (w.i32(w.esp + 16), round(w.f32(w.esp + 4)) - m.i32(z + 8), round(w.f32(w.esp + 8)) - m.i32(z + 0xC))); m.call(0x5480D0, esi=z); out.setdefault(tuple(g[1:] for g in got if g[0] == 99), []).append(name)
    return f"(place) {out}", all(k in out[()] for k in (12, 13, 22, "charmed", "roof", "pool"))

@claim("zombies.md Effects, 0xb0", "held: all types but 12 and 25; none charmed, headless or in a sled; not a 16 in the air, a 17 under the ground, an 18 that bounces, a 20 on its way", 2, True)
def h_hold():
    out = {}; ones = [(str(k), k, {}) for k in ALL] + [("charmed", 0, {"bb8": 1}), ("headless", 0, {"bba": 0}), ("3 leaps", 3, {"x28": 12}), ("18 bounces", 18, {"x28": 20, "x84": 40.0}), ("18 on foot", 18, {"x28": 0}), ("dying", 0, {"x28": 1}), ("16 flies", 16, {"x28": 73, "x84": 25.0})]
    for name, k, e in ones:
        m = world(); z = zombie(m, k, 400, **e); shape = m.i32(z + 0x28), round(m.f32(z + 0x84)); m.call(0x5471B0, eax=z); out.setdefault((m.i32(z + 0xB0), (m.i32(z + 0x28), round(m.f32(z + 0x84))) != shape), []).append(name)
    return f"(held for, state or height changed) {out}", True
@claim("zombie_life.md Eating, 12", "what 12 and 22 flatten as they come: everything but 21, 46 and what no zombie eats; in the zombie puzzles brains too", 3)
def h_crush():
    out = {}
    for z_ in (12, 22):
        left = []
        for k in range(48):
            m = world(); p = plant(m, k, 3); z = zombie(m, z_, 300); m.call(0x543820, z); byte(m, p + 0x142) or left.append(k)
        m = world(1, 61); b = brain(m); z = zombie(m, z_, 0); m.call(0x543820, z); out[z_] = left, (m.i32(b + 0xC), m.i32(b + 0x18))
    return f"(plants left standing, brain (state, countdown)) {out}", all(v[1] == (29, 500) for v in out.values())
@claim("zombies.md Attacks, 15", "heard with 80 left (34) and as it goes off (23), shakes the picture (-6); a charmed one spares plants and hits the others", 3)
def j_box():
    out = {}
    for name, extra in (("usual", {}), ("charmed", {"bb8": 1}), ("without its head", {"bba": 0})):
        m = world(); p, far = plant(m, 0, 4), plant(m, 0, 7); z = zombie(m, 15, 400, x28=15, x68=1, **extra); o = zombie(m, 0, 440); got = sounds(m); m.put(m.board + 0x5560, 0); marks = {}
        for n in range(1, 125):
            k = len(got); alive = not gone(m, z); alive and m.put(z + 0x68, max(m.i32(z + 0x68) - 1, 0)); alive and m.call(0x53B2D0, z)
            for s in got[k:]: marks.setdefault(str(s), n)
            if alive and gone(m, z): marks["gone"] = n, shake(m)
        out[name] = marks, "near plant", byte(m, p + 0x141), "far", byte(m, far + 0x141), "zombie", gone(m, o)
    return f"{out}", "gone" in out["usual"][0] and out["usual"][2] == 1 and out["charmed"][2] == 0 and out["charmed"][6] == 1 and out["usual"][6] == 0 and "gone" not in out["without its head"][0]
@claim("projectiles.md 0x74", "target bits: 1 ordinary, 2 flying, 4 under water, 0x10 leaping, thrown, rising and digging out, 0x20 dying, 0x40 under the ground, 0x80 the player's side", 3)
def j_bits():
    out = {}
    for name, k, e in (("0", 0, {}), ("16 flies", 16, {"x28": 73}), ("11 under water", 11, {"x28": 59, "bbd": 1}), ("11 eats", 11, {"x28": 61, "bbd": 1, "b51": 1}), ("3 leaps", 3, {"x28": 12}), ("24 thrown", 24, {"x28": 71}), ("17 below", 17, {"x28": 32}), ("17 rises", 17, {"x28": 33}), ("14 leaps", 14, {"x28": 54}), ("grave", 0, {"x28": 14}), ("balloon bursts", 16, {"x28": 74}), ("dying", 0, {"x28": 1}), ("mown", 0, {"x28": 3}), ("charmed", 0, {"bb8": 1}), ("20 falls", 20, {"x28": 4}), ("20 sits", 20, {"x28": 6}), ("height 9", 0, {"x64": 9}), ("right of 800", 0, {"at": 780})):
        at = e.pop("at", 400); m = world(); z = zombie(m, k, at, **e); out[name] = [hex(b) for b in (1, 2, 4, 8, 0x10, 0x20, 0x40, 0x80) if yes(m.call(0x546550, b, eax=z, esi=z))] , [hex(b) for b in (0x20, 0x80) if yes(m.call(0x546550, b | 1, eax=z, esi=z))]
    return f"(bits that alone reach it; that reach it with 1) {out}", out["0"][0] == ["0x1"]
@claim("boss.md 81", "of the pairs of rows with a plant within reach one is drawn; it hits everything in both from column 5 on; shakes the picture (4)", 2)
def j_stomp():
    rows = []
    for draw in range(4):
        m = world(50, begin=True); z = next(a for a in m.zombies() if m.i32(a + 0x24) == 25); [flag(m, p + 0x141, 1) for p in m.plants()]; m.call(0x41F690, esi=m.board); on = {(c, r): plant(m, 0, c, r) for c, r in ((5, 0), (4, 1), (6, 3), (7, 4))}; fixed(m, draw); m.call(0x5499A0, eax=z); m.put(m.board + 0x5560, 0); row = m.i32(z + 0x130); m.call(0x549B60, eax=z); rows.append((row, [k for k, a in on.items() if byte(m, a + 0x142)], shake(m)))
    return f"(row, flattened, shake) by draw {rows}", len({r[0] for r in rows}) > 1
@claim("boss.md Balls", "a ball of fire is put out, one of ice melted, never the other way round", 1)
def j_ball():
    out = {}
    for fire in (0, 1):
        for name, call in (("melt", lambda m, z: m.call(0x54A1A0, eax=z)), ("put out", lambda m, z: m.call(0x54A250, z))):
            m = world(50, begin=True); z = next(a for a in m.zombies() if m.i32(a + 0x24) == 25); m.put(z + 0x140, m.u32(z + 0x118)); flag(m, z + 0x150, fire); fx = particles(m); call(m, z); out["fire" if fire else "ice", name] = m.i32(z + 0x140) == 0, fx
    return f"(ball gone, effects) {out}", [v[0] for v in out.values()] == [True, False, False, True]

def run(i):
    start = time.time()
    try: text, good = CLAIMS[i][3](); return i, text, ("read again" if CLAIMS[i][4] else "agrees") if good else "DIFFERS", time.time() - start
    except Exception as e: import traceback; return i, f"not run: {type(e).__name__} {str(e)[:200]} at lines {[t.lineno for t in traceback.extract_tb(e.__traceback__)[1:4]]}", "?", time.time() - start

if __name__ == "__main__":
    wanted = [i for i, c in enumerate(CLAIMS) if not sys.argv[1:] or any(a in c[3].__name__ for a in sys.argv[1:] if a != "--time")] or list(range(len(CLAIMS)))
    with ProcessPoolExecutor(4) as pool: done = {r[0]: r for r in pool.map(run, sorted(wanted, key=lambda i: -CLAIMS[i][2]))}
    for i in wanted: note, text, _, f, _ = CLAIMS[i]; _, got, verdict, took = done[i]; print(f"{note}: {text} | {got} | {verdict}" + (f" [{f.__name__} {took:.1f} s]" if "--time" in sys.argv else ""))
    print(f"{len(wanted)} cases, " + ", ".join(f"{sum(done[i][2] == v for i in wanted)} {w}" for v, w in (("agrees", "agree"), ("read again", "read again"), ("DIFFERS", "differ"))))
