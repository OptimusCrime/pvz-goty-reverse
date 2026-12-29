#!/usr/bin/env python3
"""Claims about zombies, plants, shots, waves, sounds and small functions that had only been read from the code, each run in the emulator,
together with the situations that could switch the rule off (other modes, water, states, shields, charmed or headless ones, a level that is ending).
One line per claim: note and claim in our own words | what was measured | agrees / DIFFERS / read again.
"read again": the note leaves the point open, the expected value was read from the code, so the run confirms only that reading.

  python tools/audit_units.py [part of a check's name ...] [--time]
"""
import struct, sys, time
from concurrent.futures import ProcessPoolExecutor
from animation_rules import st0
from audit_fight import ALL, flag, gone, plant, shot, world, zombie
from audit_framework import table
from framework_rules import f64, machine
from more_rules import floats, items, runs
from zombie_rules import byte, place, x
CLAIMS = []
def claim(note, text, weight=1, again=False): return lambda f: CLAIMS.append((note, text, weight, f, again)) or f
def yes(v): return v & 255 != 0
def tick(m, z): m.call(0x53F850, eax=z)

# Zombies
@claim("zombies.md Losing parts, last line", "shield and head item change their look below two thirds and below one third")
def z_looks():
    m = world(); z = zombie(m, 0, 500); out = {}
    for name, f, now, full in (("head item", 0x542130, 0xD0, 0xD4), ("shield", 0x5421E0, 0xDC, 0xE0)): m.put(z + full, 370); v = [(m.put(z + now, h), m.call(f, eax=z))[1] for h in range(371)]; out[name] = [max(h for h in range(371) if v[h] == s) for s in (1, 2)]
    return f"of 370, highest health with the second and third look: {out}", all(v == [245, 122] for v in out.values())
@claim("zombies.md Effects, 0xb0", "projectile type 12 holds for 400, also through a shield; not without a head, in the leap, nor types that cannot be frozen", 2)
def z_hold():
    m = world(); held = []; times = set()
    for k in ALL: z = zombie(m, k, 500); m.call(0x476030, ecx=shot(m, 12, 540), eax=z); t = m.i32(z + 0xB0); held += [k] if t else []; t and times.add(t); [flag(m, a + 0xEC, 1) for a in m.zombies()]; m.call(0x41F690, esi=m.board)
    more = {}
    for name, k, extra in (("without a head", 0, {"bba": 0}), ("16 without its balloon", 16, {"x28": 75}), ("under water", 11, {"x28": 59, "bbd": 1}), ("in its leap", 3, {"x28": 12})): w = world(); z = zombie(w, k, 500, **extra); w.call(0x5471B0, eax=z); more[name] = w.i32(z + 0xB0)
    return f"held for {sorted(times)}: types {runs(held)}; {more}", held == [k for k in ALL if k not in (12, 13, 16, 17, 18, 20, 25)] and list(more.values()) == [0, 400, 400, 0]
@claim("plants.md type 36", "the zombie that bites it changes rows after 170, one without a wry face after 21", 4)
def z_garlic():
    out = {}
    for k in (0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 15, 21, 24, 33, 11, 14):
        wet = k in (11, 14); m = world(22 if wet else 9); wet and plant(m, 16); plant(m, 36); z = zombie(m, k, 330, **({"x28": 13} if k == 3 else {"x28": 59, "bbd": 1} if k == 11 else {"x28": 55, "bbd": 1} if k == 14 else {})); n = 0
        while not byte(m, z + 0xBF) and n < 500: m.step(); n += 1
        row = m.i32(z + 0x1C); n = 0
        while byte(m, z + 0xBF) and m.i32(z + 0x1C) == row and n < 300: m.step(); n += 1
        out[k] = n if m.i32(z + 0x1C) != row else "none"
    by = {}; [by.setdefault(v, []).append(k) for k, v in out.items()]
    return f"updates from the first bite to the new row, by type: { {v: runs(k) for v, k in by.items()} }", {v: sorted(k) for v, k in by.items()} == {170: [0, 1, 2, 3, 4, 5, 6, 8, 9, 10, 33], 21: [7, 11, 14, 15, 21, 24]}
@claim("plants.md type 36", "the new row is a neighbour that exists and has the same ground (the note names no choice)", 3, True)
def z_garlic_rows():
    out = {}
    for level, mode, rows in ((9, 0, (0, 2, 4)), (22, 0, (1, 2, 4)), (1, 0, (2,)), (3, 0, (1, 2))):
        for row in rows:
            m = world(level, mode); got = set()
            for _ in range(12): z = zombie(m, 0, 500, row); m.put(z + 0x1C, row); flag(m, z + 0xBF, 1); m.put(z + 0xC0, 169); m.call(0x540090, eax=z); got.add(m.i32(z + 0x1C))
            out[level, row] = sorted(got)
    return f"from (level, row) to: {out}", out == {(9, 0): [1], (9, 2): [1, 3], (9, 4): [3], (22, 1): [0], (22, 2): [3], (22, 4): [5], (1, 2): [2], (3, 1): [2], (3, 2): [1, 3]}
@claim("zombie_life.md Looks, last line", "no shadow while jumping, rising, dying, in water, under ground, for 12, 22 and 25, and in mode 23; but 18 bouncing, 24 in flight, burnt and mown ones have one", 3)
def z_shadow():
    out = {}; m = world(); has = lambda w, z: yes(w.call(0x548AC0, ecx=z))
    for name, k, extra in (("walking", 0, {}), ("3 leaps", 3, {"x28": 12}), ("14 leaps", 14, {"x28": 54, "bbd": 1}), ("18 bounces", 18, {"x28": 20}), ("18 bounces over", 18, {"x28": 27}), ("24 flies", 24, {"x28": 71}), ("16 flies", 16, {"x28": 73}), ("rises from a grave", 0, {"x28": 14}), ("9 rises", 9, {"x28": 50}), ("falls over", 0, {"x28": 1}), ("burnt black", 0, {"x28": 2}), ("mown", 0, {"x28": 3}), ("in water", 0, {"bbd": 1}), ("17 under ground", 17, {"x28": 32}), ("12", 12, {}), ("22", 22, {}), ("23", 23, {})): out[name] = has(m, zombie(m, k, 500, **extra))
    w = world(1, 23); out["mode 23"] = has(w, zombie(w, 0, 500)); seen = [k for k, v in out.items() if v]
    return f"a shadow: {', '.join(seen)}; none: {', '.join(k for k, v in out.items() if not v)}", seen == ["walking", "18 bounces", "18 bounces over", "24 flies", "16 flies", "burnt black", "mown", "23"]
@claim("zombie_life.md Walking", "to the right walk charmed ones, 17 after it has come up, 19 on its way out")
def z_right():
    m = world(); ask = lambda k, **e: yes(m.call(0x5408D0, ecx=zombie(m, k, 500, **e))); a = [s for s in (32, 33, 34, 35, 36, 37, 38) if ask(17, x28=s)]; b = ask(0), ask(0, bb8=1), ask(19), ask(19, x28=91, bbc=0), ask(19, x28=91, bbc=0, bb8=1)
    return f"17 in states {a} of 32 to 38; type 0, charmed, 19 at first, 19 leaving, the same charmed: {b}", a == [33, 36, 37] and b == (False, True, False, True, True)
@claim("zombies.md Attacks, type 15", "goes off at the end of its fuse, not without its head")
def z_box():
    out = {}
    for name, extra in (("usual", {}), ("charmed", {"bb8": 1}), ("without a head", {"bba": 0}), ("held", {"xb0": 50})):
        m = world(); z = zombie(m, 15, 500, x28=15, x68=1, **extra); m.put(z + 0xC8, 270); m.step(3); out[name] = m.i32(z + 0x28)
    return f"state three updates later (16 = goes off): {out}", out == {"usual": 16, "charmed": 16, "without a head": 15, "held": 15}
@claim("zombie_life.md Type 19", "turns and leaves when its own countdown ends, not charmed or without a head")
def z_turn():
    out = {}
    for name, extra in (("usual", {}), ("charmed", {"bb8": 1}), ("without a head", {"bba": 0}), ("eating", {"b51": 1}), ("counting", {"x68": 1})): m = world(); z = zombie(m, 19, 500, x28=0); m.put(z + 0x68, 0); [(flag if k[0] == "b" else m.put)(*((m, z + int(k[1:], 16), v) if k[0] == "b" else (z + int(k[1:], 16), v))) for k, v in extra.items()]; m.call(0x53F2E0, eax=z); out[name] = m.i32(z + 0x28) == 91
    return f"turns: {out}", out == {"usual": True, "charmed": False, "without a head": False, "eating": True, "counting": False}
@claim("zombie_life.md Type 8", "lost ones are called again at beat 12, unless it has lost its head, eats, is frozen or past x 700", 2)
def z_calls():
    out = {}
    for name, at, beat, extra in (("usual", 500, 12, {}), ("beat 11", 500, 11, {}), ("x 699", 699, 12, {}), ("x 701", 701, 12, {}), ("without a head", 500, 12, {"bba": 0}), ("eating", 500, 12, {"b51": 1}), ("frozen", 500, 12, {"xb4": 50}), ("charmed", 500, 12, {"bb8": 1})): m = world(); z = zombie(m, 8, at, x28=44, **extra); m.put(z + 0x114, 1); m.put(m.app + 0x958, 20 * beat); m.call(0x53D4C0, eax=z); out[name] = m.i32(z + 0x28) == 42
    return f"calls: {out}", out == {"usual": True, "beat 11": False, "x 699": True, "x 701": False, "without a head": False, "eating": False, "frozen": False, "charmed": True}
@claim("zombie_life.md One update, 1", "before play and while the level is lost only the street's, the losing scene's and, before play, type 25 move; in modes 71 and 72 all", 4)
def z_before():
    out = {}
    for name, state, mode, kind, wave in (("play", 3, 0, 0, 0), ("before play", 2, 0, 0, 0), ("street, before play", 2, 0, 0, -2), ("losing scene -3, lost", 4, 0, 0, -3), ("losing scene -4, lost", 4, 0, 0, -4), ("lost", 4, 0, 0, 0), ("25, before play", 2, 0, 25, 0), ("25, lost", 4, 0, 25, 0), ("before play, mode 72", 2, 72, 0, 0), ("before play, mode 71", 2, 71, 0, 0)):
        m = world(50 if kind == 25 else 9, mode, begin=kind == 25); z = next(a for a in m.zombies() if m.i32(a + 0x24) == 25) if kind == 25 else zombie(m, kind, 500); m.put(z + 0x6C, wave); m.put(m.app + 0x91C, state); m.put(z + 0x54, 20); m.replace(0x5492C0, lambda w: w.ret()); tick(m, z); out[name] = m.i32(z + 0x54) < 20
    moves = [k for k, v in out.items() if v]; return f"moves: {', '.join(moves)}; not: {', '.join(k for k, v in out.items() if not v)}", moves == ["play", "street, before play", "losing scene -3, lost", "losing scene -4, lost", "25, before play", "before play, mode 72", "before play, mode 71"]
@claim("plant_life.md Shooting, last line", "0x53ef80: where it will be: its speed now, slowed ones 0.4 of it")
def z_ahead():
    out = {}
    for name, extra in (("usual", {}), ("slowed", {"xac": 500}), ("frozen", {"xb4": 500}), ("held", {"xb0": 500}), ("eating", {"b51": 1}), ("charmed", {"bb8": 1})):
        m = world(); z = zombie(m, 4, 500, **extra); floats(m, z + 0x34, .2); go = lambda t: (m.call(0x53EF80, struct.unpack("<I", struct.pack("<f", t))[0], eax=z), st0(m))[1]; out[name] = round(go(100.0) - go(0.0), 1)
    return f"moved in 100 updates at 0.2: {out}", out == {"usual": -20, "slowed": -8, "frozen": 0, "held": 0, "eating": 0, "charmed": 20}

# Plants
@claim("plant_life.md One update", "only while the level is played, and in bowling levels before play and in the introductions of modes 71 and 72", 4)
def p_update():
    out = {}
    for name, level, mode, state in (("play", 9, 0, 3), ("before play", 9, 0, 2), ("lost", 9, 0, 4), ("level 5 before play", 5, 0, 2), ("mode 17 before play", 1, 17, 2), ("mode 33 before play", 1, 33, 2), ("level 5 lost", 5, 0, 4), ("mode 72 before play", 1, 72, 2), ("mode 30 before play", 1, 30, 2)): m = world(level, mode); p = plant(m, 3); m.put(m.app + 0x91C, state); m.put(p + 0xB8, 50); m.call(0x46A260, eax=p); out[name] = m.i32(p + 0xB8) < 50
    on = [k for k, v in out.items() if v]; return f"updated: {', '.join(on)}; not: {', '.join(k for k, v in out.items() if not v)}", on == ["play", "level 5 before play", "mode 17 before play", "mode 33 before play", "mode 72 before play"]
@claim("plant_life.md One update", "not there: flat (0x142), carried off (0x134 at 2), removed (0x141), type 17 in states 5 to 7")
def p_absent():
    m = world(); ask = lambda k, *a: (lambda p: ([(flag if o in (0x141, 0x142, 0x143) else m.put)(*((m, p + o, v) if o in (0x141, 0x142, 0x143) else (p + o, v))) for o, v in a], yes(m.call(0x46A310, eax=p)))[1])(plant(m, k, 1, 1)); v = {"usual": ask(0), "flat": ask(0, (0x142, 1)), "0x134 at 1": ask(0, (0x134, 1)), "at 2": ask(0, (0x134, 2)), "removed": ask(0, (0x141, 1)), "asleep": ask(8, (0x143, 1)), "type 17": [s for s in range(9) if ask(17, (0x3C, s))], "type 0": [s for s in range(9) if ask(0, (0x3C, s))]}
    return f"not there: {v}", list(v.values()) == [False, True, False, True, True, False, [5, 6, 7], []]
@claim("plants.md Timer", "types 7 and 52 act again at 25 left, 43 at 50, 28 both ways at 25")
def p_timer():
    out = {}
    for k in (0, 7, 52, 43, 28, 40):
        m = world(); p = plant(m, k); got = []; m.replace(0x465220, lambda w: (got.append(w.arg(1)), w.ret(0, 8))); v = {}
        for n in range(1, 100): got.clear(); m.put(p + 0x58, n); m.call(0x465BE0, eax=p); got and v.__setitem__(n - 1, list(got))
        out[k] = v
    return f"by type, what is left: weapons {out}", {k: list(v) for k, v in out.items()} == {0: [0], 7: [0, 25], 52: [0, 25], 43: [0, 50], 28: [0, 25], 40: [0]} and out[28] == {0: [1], 25: [0, 1]}
@claim("plants.md Producers", "stop once the level is ending; 0xb8 rises for the last 100 updates; in mode 39 types 1 and 38 give two (minigames.md)", 3)
def p_makes():
    out = {}; glow = []
    for name, mode, kind, extra in (("usual", 0, 1, {}), ("won (0x5624)", 0, 1, {0x5624: 1}), ("0x561c", 0, 1, {0x561C: 1}), ("0x5618", 0, 1, {0x5618: 0}), ("mode 61", 61, 1, {}), ("mode 39", 39, 1, {}), ("mode 39, type 9", 39, 9, {}), ("mode 39, type 41", 39, 41, {}), ("mode 39, type 38", 39, 38, {})):
        m = world(9 if not mode else 1, mode); p = plant(m, kind); spare = m.alloc(0xD8); got = []; m.replace(0x40FF90, lambda w: (got.append(w.arg(2)), w.ret(spare, 16))); [m.put(m.board + o, v) for o, v in extra.items()]
        if name == "usual": glow = [(m.put(p + 0xB8, 0), m.put(p + 0x58, n), m.call(0x465D50, edi=p), m.i32(p + 0xB8))[3] for n in (102, 101, 51, 2)]; got.clear()
        m.put(p + 0x58, 1); m.call(0x465D50, edi=p); out[name] = list(got)
    return f"falls (kinds): {out}; 0xb8 with 101, 100, 50 and 1 left {glow}", out["usual"] == [4] and all(out[k] == [] for k in list(out)[1:5]) and glow[:3] == [0, 0, 50] and glow[3] > 97 and [len(v) for k, v in out.items() if k[:7] == "mode 39"] == [2, 1, 2, 2]
def pulled(m, p): got = []; m.replace(0x4679A0, lambda w: (got.append(w.eax), w.ret(0))); m.put(p + 0x3C, 1); m.call(0x468150, p); return len(got) == 1
@claim("plants.md Metal", "types 4, 6, 7, 15, 17, 18 and 21 have some; two rows up or down at most")
def p_metal():
    out = []; rows = []
    for k in ALL: m = world(); p = plant(m, 31); z = zombie(m, k, 420, **({"x28": 15} if k == 15 else {})); out += [k] if pulled(m, p) else []
    for row in range(5): m = world(); p = plant(m, 31, 3, 0); zombie(m, 4, 340, row); rows += [row] if pulled(m, p) else []
    return f"taken from {out}; from row 0 in rows {rows}", out == [4, 6, 7, 15, 17, 18, 21] and rows == [0, 1, 2]
@claim("plants.md Metal", "left alone: charmed ones, without a head, dying, rising, higher or lower than the ground, 15 outside state 15 (the note does not name them)", 1, True)
def p_metal_not():
    out = {}
    for name, k, extra in (("usual", 4, {}), ("charmed", 4, {"bb8": 1}), ("without a head", 4, {"bba": 0}), ("falls", 4, {"x28": 1}), ("rises", 4, {"x28": 14}), ("sinks", 4, {"x64": 1}), ("climbs", 4, {"x64": 6}), ("in water", 4, {"bbd": 1}), ("frozen", 4, {"xb4": 50}), ("15 going off", 15, {"x28": 16}), ("17 without pickaxe", 17, {"bbc": 0})): m = world(); p = plant(m, 31); zombie(m, k, 420, **extra); out[name] = pulled(m, p)
    on = [k for k, v in out.items() if v]; return f"taken: {on}; not: {[k for k, v in out.items() if not v]}", on == ["usual", "in water", "frozen"]
@claim("plants.md Metal", "ladders standing on plants within two squares are taken too", 1)
def p_metal_ladder():
    got = []
    for c in range(9):
        for r in range(5): m = world(); p = plant(m, 31, 4, 2); (c, r) != (4, 2) and plant(m, 3, c, r); m.call(0x40C420, c, eax=m.board, edi=r); m.put(p + 0x3C, 1); m.call(0x468150, p); got += [] if items(m, 3) else [(c, r)]
    m = world(); p = plant(m, 31, 4, 2); m.call(0x40C420, 5, eax=m.board, edi=2); zombie(m, 4, 500); both = pulled(m, p), len(items(m, 3)); return f"from column 4, row 2: columns {sorted({c for c, _ in got})}, rows {sorted({r for _, r in got})}, {len(got)} squares; with a zombie in reach too the zombie first, ladder left {both}", got == [(c, r) for c in range(2, 7) for r in range(5)] and both == (True, 1)
@claim("plant_life.md Asleep", "asleep they do nothing", 2)
def p_asleep():
    out = {}
    for asleep in (0, 1): m = world(); p = plant(m, 8, awake=False); flag(m, p + 0x143, asleep); zombie(m, 0, 360, xb4=9000); m.put(p + 0xB0, 500); m.put(p + 0x58, 90); m.step(60); out[asleep] = 90 - m.i32(p + 0x58), 500 - m.i32(p + 0xB0)
    m = world(); p = plant(m, 8, awake=False); flag(m, p + 0x143, 1); flag(m, p + 0x142, 1); m.put(p + 0x4C, 3); m.step(6); return f"in 60 updates the timer and the time to the next blink move by {out[0]} awake, {out[1]} asleep; a flat sleeping one still goes: {not m.plants()}", out == {0: (60, 60), 1: (0, 0)} and not m.plants()
@claim("plant_life.md Once and gone, 35", "wakes what it was put on", 2)
def p_wakes():
    out = {}
    for name, k, asleep in (("asleep", 10, 1), ("awake", 10, 0), ("in a pumpkin", 10, 1)):
        m = world(); p = plant(m, k, awake=False); flag(m, p + 0x143, asleep); name == "in a pumpkin" and plant(m, 30); c = plant(m, 35); m.call(0x46CAF0, c); t = m.i32(p + 0x130); n = 0
        while byte(m, p + 0x143) and n < 200: m.step(); n += 1
        out[name] = t, n
    return f"(counter set, updates until it is awake) {out}", out == {"asleep": (100, 100), "awake": (0, 0), "in a pumpkin": (100, 100)}
@claim("plant_life.md Once and gone, 14, 2, 20", "14: frozen, only slowed or neither, by state and type", 1)
def p_freezes():
    out = {}
    for name, k, extra in (("usual", 0, {}), ("behind a door", 6, {}), ("in water", 0, {"bbd": 1}), ("charmed", 0, {"bb8": 1}), ("16 flying", 16, {}), ("17 under the ground", 17, {"x28": 32}), ("18 bouncing", 18, {}), ("3 in its leap", 3, {"x28": 12}), ("13 in its sled", 13, {}), ("12", 12, {}), ("22", 22, {}), ("20 as it falls", 20, {}), ("15 going off", 15, {"x28": 16})): m = world(); p = plant(m, 14); z = zombie(m, k, 500, **extra); h = m.i32(z + 0xC8); m.call(0x46CAF0, p); out[name] = m.i32(z + 0xB4) > 0, m.i32(z + 0xAC) > 0
    ice, slow = [k for k, v in out.items() if v[0]], [k for k, v in out.items() if v[1] and not v[0]]; return f"frozen: {ice}; only slowed: {slow}; neither: {[k for k, v in out.items() if not any(v)]}", ice == ["usual", "behind a door", "in water", "22"] and slow == ["16 flying", "18 bouncing", "3 in its leap", "20 as it falls", "15 going off"]
@claim("plant_life.md Once and gone, 2, 20", "both leave charmed ones alone but reach flying ones and 17 under the ground (the note does not say)", 2, True)
def p_charmed():
    out = {}
    for k in (2, 20):
        m = world(); p = plant(m, k); z = [zombie(m, 0, 300), zombie(m, 0, 310, bb8=1), zombie(m, 16, 300), zombie(m, 17, 300, x28=32), zombie(m, 0, 300, row=4)]; h = [m.i32(a + 0xC8) for a in z]; m.call(0x46CAF0, p); out[k] = ["frozen" if m.i32(a + 0xB4) else "hit" if gone(m, a) or m.i32(a + 0x28) in (1, 2, 3) or m.i32(a + 0xC8) < b else "-" for a, b in zip(z, h)]
    return f"(ordinary, charmed, flying, under the ground, two rows down) {out}", out[2] == out[20] == ["hit", "-", "hit", "hit", "-"]
@claim("plant_life.md Flattened, 46", "looks worn at 300 and 150 health left, gone after nine")
def p_worn():
    m = world(); p = plant(m, 46); got = []; m.replace(GROUP, lambda w: (got.append(m.i32(p + 0x40)), w.ret(0, 8))); n = 0
    while not byte(m, p + 0x141) and n < 20: m.call(0x464F10, esi=p); n += 1
    first = sorted(set(got), reverse=True); return f"gone after {n}; parts hidden at {got}", n == 9 and first[0] == 300 and got.count(150) == got.count(300) + 1
GROUP = 0x47BA80
@claim("plant_life.md Blinking", "no blink while it acts")
def p_blink():
    out = {}
    for name, k, extra in (("0", 0, {}), ("0 shooting", 0, {0x90: 5}), ("4 armed", 4, {0x3C: 16}), ("4 not yet", 4, {0x3C: 0}), ("26 low", 26, {0x3C: 30}), ("26 rising", 26, {0x3C: 31}), ("26 high", 26, {0x3C: 32}), ("31 at work", 31, {0x3C: 26}), ("31 resting", 31, {0x3C: 27}), ("6 chewing", 6, {0x3C: 13}), ("13 hidden", 13, {0x3C: 21})): m = world(); p = plant(m, k); [m.put(p + o, v) for o, v in extra.items()]; m.put(p + 0xA4, 0); m.call(0x46A650, esi=p); out[name] = m.u32(p + 0xA4) != 0
    on = [k for k, v in out.items() if v]; return f"blinks: {on}; not: {[k for k, v in out.items() if not v]}", on == ["0", "4 armed", "26 low", "13 hidden"]
@claim("plant_life.md The copying plant", "the type in 0x138 takes its place; 4, 12, 16, 17 and 36 have a colour set of their own", 2)
def p_copy():
    out = {}
    for k in (0, 3, 7, 4, 12, 16, 17, 36, 1):
        m = world(22); p = plant(m, 48); m.put(p + 0x138, k); m.call(0x46D010, eax=p); n = [a for a in m.plants() if a != p]; r = m.u32(n[0] + 0x94); a = m.u32(m.u32(m.effects + 8)) + (r & 0xFFFF) * 0xA0; out[k] = m.i32(n[0] + 0x24), m.i32(a + 0x98), byte(m, p + 0x141)
    return f"(type then, colour set, the old one gone) {out}", all(v[0] == k and v[2] for k, v in out.items()) and len({out[k][1] for k in (4, 12, 16, 17, 36)}) == len({out[k][1] for k in (0, 3, 7, 1)}) == 1 and out[4][1] != out[0][1]
@claim("plants.md States, 17", "starts with a zombie of its row 58 left to 99 right of it, further while it eats and for 7 and 24", 2)
def p_jumps():
    out = {}
    for name, k, extra in (("0", 0, {}), ("0 eating", 0, {"b51": 1}), ("7", 7, {}), ("24", 24, {}), ("0 charmed", 0, {"bb8": 1}), ("0 without a head", 0, {"bba": 0}), ("3 in its leap", 3, {"x28": 12})):
        m = world(); p = plant(m, 17); z = zombie(m, k, 0, **extra); got = []
        for d in range(-200, 201): place(m, z, m.i32(p + 8) + d); got += [d] if m.call(0x466B80, p) else []
        out[name] = f"{got[0]} to {got[-1]}" if got else "none"
    return f"distances: {out}", list(out.values()) == ["-58 to 99", "-58 to 139", "-147 to 85", "-118 to 99", "none", "none", "none"]

# Shots
@claim("projectiles.md Reaching the ground", "types 0, 1, 4, 6 and 7 stop at a high square unless they started on one or move in way 6 or 9", 2)
def j_high():
    out = {}
    for name, k, way, began in (*((str(k), k, 0, 0) for k in range(14) if k not in (9, 11)), ("0 begun on one", 0, 0, 1), ("0 to the left (way 6)", 0, 6, 0), ("0 rising (way 3)", 0, 3, 0), ("0 into the next row (way 2)", 0, 2, 0), ("7 in five directions (way 7)", 7, 7, 0), ("8 following (way 9)", 8, 9, 0)):
        m = world(); [m.put(m.board + 0x180 + 4 * i, 4) for i in range(54)]; s = shot(m, k, 400, way=way); flag(m, s + 0x70, began); floats(m, s + 0x4C, m.f32(s + 0x34) + 60); got = []; m.replace(0x476030, lambda w: (got.append(1), w.ret())); m.call(0x4750E0, esi=s); out[name] = bool(got)
    on = [k for k, v in out.items() if v]; return f"stopped, by type: {', '.join(on)}; not: {', '.join(k for k, v in out.items() if not v)}", on == ["0", "1", "4", "6", "7", "0 rising (way 3)", "0 into the next row (way 2)", "7 in five directions (way 7)"]
@claim("projectiles.md Damage flags", "1 when thrown, moving 6 or moving 7 to the left; 2 instead for the splash types; 4 for types 1 and 5", 2)
def j_flags():
    m = world(); z = zombie(m, 0, 400); d = zombie(m, 6, 400); out = {}
    for name, k, way, speed, t in (("0", 0, 0, 3.33, z), ("0 moving 6", 0, 6, -3.33, z), ("7 left", 7, 7, -3.33, z), ("7 right", 7, 7, 3.33, z), ("1", 1, 0, 3.33, z), ("2 thrown", 2, 1, 3.0, z), ("3 thrown", 3, 1, 3.0, z), ("5 thrown", 5, 1, 3.0, z), ("6", 6, 0, 3.33, z), ("6 at a door", 6, 0, 3.33, d), ("6 without a target", 6, 0, 3.33, 0)): s = shot(m, k, 400, way=way); floats(m, s + 0x3C, speed); out[name] = m.call(0x475240, edi=s, eax=t)
    return f"{out}", out == {"0": 0, "0 moving 6": 1, "7 left": 1, "7 right": 0, "1": 4, "2 thrown": 1, "3 thrown": 2, "5 thrown": 6, "6": 2, "6 at a door": 0, "6 without a target": 2}
@claim("projectiles.md Splash reach", "touching boxes in its own row and the rows beside it; type 6 its own only", 1)
def j_splash():
    out = {}
    for k in (3, 6):
        m = world(); s = shot(m, k, 400, bits=13 if k == 3 else 1); ask = lambda z: yes(m.call(0x4752C0, s, eax=z)); rows = [r for r in range(5) if ask(zombie(m, 0, 380, r))]; z = zombie(m, 0, 380); at = [d for d in range(-250, 251, 10) if (place(m, z, 400 + d), ask(z))[1]]; out[k] = rows, (at[0], at[-1]), ask(zombie(m, 0, 380, bb8=1)), ask(zombie(m, 6, 380)), ask(zombie(m, 0, 380, x28=1))
    return f"type: (rows from row 2, x from its place, charmed, behind a door, dying) {out}", out[3][0] == [1, 2, 3] and out[6][0] == [2] and out[3][2:] == (False, True, False) and out[6][2:] == (False, False, False)

# Waves and sounds
def waves(m, **more): m.replace(0x416400, lambda w: w.ret()); m.call(0x4171F0, ecx=m.board); return m.i32(m.board + 0x55B4), m.i32(m.board + 0x55BC)
@claim("waves.md Running", "with 5 left before a big wave the message appears and the pause of 750 begins; not while the level is ending", 2)
def w_pause():
    out = {}
    for name, level, mode, done, extra in (("tenth wave", 9, 0, 9, {}), ("ninth wave", 9, 0, 8, {}), ("tenth, won", 9, 0, 9, {0x5624: 1}), ("tenth, mode 17", 1, 17, 9, {}), ("tenth, mode 31", 1, 31, 9, {}), ("tenth, mode 31, not started", 1, 31, 9, {})):
        m = world(level, mode); m.put(m.board + 0x557C, 20); m.put(m.board + 0x5594, done); m.put(m.board + 0x55B4, 6); m.put(m.board + 0x55AC, 0); [m.put(m.board + o, v) for o, v in extra.items()]; m.put(m.challenge + 0x54, 10 if name == "tenth, mode 31" else 0); out[name] = waves(m)
    m = world(); m.put(m.board + 0x557C, 20); m.put(m.board + 0x5594, 9); m.put(m.board + 0x55B4, 5); m.put(m.board + 0x55BC, 1); started = []; m.replace(0x416400, lambda w: (started.append(1), w.ret())); m.call(0x4171F0, ecx=m.board); return f"(countdown from 6, pause) {out}; when the pause ends the wave starts: {bool(started)}", out == {"tenth wave": (5, 750), "ninth wave": (5, 0), "tenth, won": (6, 0), "tenth, mode 17": (5, 750), "tenth, mode 31": (5, 750), "tenth, mode 31, not started": (6, 0)} and started == [1]
@claim("waves.md Running", "once more than 400 have passed and the wave's health is at or below the threshold, the rest is cut to 200", 1)
def w_early():
    out = {}
    for name, passed, hp, left in (("401 passed", 401, 1000, 2000), ("400 passed", 400, 1000, 2000), ("1 above", 401, 1001, 2000), ("150 left", 900, 0, 150), ("201 left", 900, 0, 201)): m = world(); m.put(m.board + 0x557C, 20); m.put(m.board + 0x5594, 3); m.put(m.board + 0x55B4, left + 1, left + passed); m.put(m.board + 0x55AC, 1000); m.replace(0x416350, lambda w, hp=hp: w.ret(hp, 4)); out[name] = waves(m)[0]
    return f"left then: {out}", out == {"401 passed": 200, "400 passed": 2000, "1 above": 2000, "150 left": 150, "201 left": 200}
@claim("music.md Drums, 0", "ten zombies or more on the board start the drums, without charmed, headless and dying ones", 2)
def u_ten():
    out = {}
    for name, n, extra in (("10", 10, {}), ("9", 9, {}), ("10, one charmed", 10, {"bb8": 1}), ("10, one without a head", 10, {"bba": 0}), ("10, one dying", 10, {"x28": 1})):
        m = world(); [zombie(m, 0, 500, i % 5, **(extra if i == 0 else {})) for i in range(n)]; music = m.alloc(0x60); m.put(music, m.app); m.put(music + 8, 1); m.replace(0x62DB90, lambda w: w.ret(0, 4)); t = m.alloc(8); m.put(music + 4, t); m.put(t, table(m, {14: (3, 0)})); m.call(0x461410, esi=music); out[name] = m.i32(music + 0x24)
    return f"state after an update: {out}", out == {"10": 1, "9": 0, "10, one charmed": 0, "10, one without a head": 0, "10, one dying": 0}
@claim("music.md Fading out", "0x44 counts down from 0x48, volume in proportion, then all stops; goes on while the game is paused")
def u_fade():
    m = world(); music = m.alloc(0x60); t = m.alloc(8); got = []; m.put(music, m.app, t, 7, 1, -1, -1); m.put(t, table(m, {14: (3, lambda w: (got.append(round(f64(w, w.esp + 8), 2)), 0)[1]), 3: (1, lambda w: (got.append("stop"), 0)[1])})); m.put(music + 0x44, 4, 4); m.replace(0x461410, lambda w: w.ret()); flag(m, m.board + 0x17C, 1); [m.call(0x461810, eax=music) for _ in range(5)]; return f"from 4, paused: {got}, tune then {m.i32(music + 8)}", got == [.75, .5, .25, "stop"] and m.i32(music + 8) == -1
def loud(m, flags):
    app, kinds, places, man = m.alloc(0x900), m.alloc(0x100), m.alloc(0x200), m.alloc(8); m.put(0x731CDC, app); m.put(0x731C90, kinds); m.put(0x731C94, 1); m.put(kinds + 8, m.alloc(4)); m.put(kinds + 0x30, flags); m.log = []; m.on = 1
    slots = table(m, {1: (0, lambda w: (m.log.append("ends"), 0)[1]), 4: (2, 0), 7: (2, lambda w: (m.log.append("starts"), 1)[1]), 9: (0, lambda w: m.on), 5: (2, 0)}); m.put(app + 0x514, man); m.put(man, table(m, {8: (1, lambda w: (lambda s: (m.put(s, slots), s)[1])(m.alloc(16)))}))
    return app, places
@claim("music.md Sounds", "eight places to play at once, a ninth is dropped; a free one is used again when a sound is over")
def u_eight():
    m = machine(); app, places = loud(m, 0); [(m.put(app + 0x4E4, 100 + 20 * i), m.call(0x5237C0, 0, eax=0, ecx=places)) for i in range(10)]; n = m.log.count("starts"); m.on = 0; m.put(app + 0x4E4, 900); m.call(0x5237C0, 0, eax=0, ecx=places); return f"ten asked for 20 updates apart: {n} start; when all are over {m.log.count('ends')} end and the next starts: {m.log.count('starts') - n}", n == 8 and m.log.count("ends") == 8 and m.log.count("starts") == 9
@claim("music.md Flag 2", "one at a time, uses are counted: it ends with the last release")
def u_uses():
    m = machine(); app, places = loud(m, 2); [(m.put(app + 0x4E4, 100 + 20 * i), m.call(0x5237C0, 0, eax=0, ecx=places)) for i in range(3)]; uses = m.i32(places + 4); ends = [(m.call(0x523A20, eax=0, ecx=places, edi=places), m.log.count("ends"))[1] for _ in range(3)]; return f"asked for three times: {m.log.count('starts')} start, {uses} uses; ended after each release {ends}", m.log.count("starts") == 1 and uses == 3 and ends == [0, 0, 1]

# Small functions
@claim("small_functions.md 0x407010", "gives an attachment back only if something hangs on it")
def s_used(): m = world(); m.call(0x459460, 1.0, 2.0, 0, eax=m.app, ebx=4); fx = m.u32(m.effects + 8); r = next(a for a in range(m.u32(fx), m.u32(fx) + 0xA0 * 1024, 0xA0) if m.u32(a + 0x9C) >> 16); h = m.alloc(4); m.call(0x407050, 3, m.u32(r + 0x9C), 0.0, 0.0, ebx=h); a = m.call(0x407010, ecx=h) & 0xFFFFFFFF; n = a and m.i32(a + 0x300); a and m.put(a + 0x300, 0); b = m.call(0x407010, ecx=h); m.put(h, 0); return f"with {n} on it: {bool(a)}, with none: {bool(b)}, for no number: {bool(m.call(0x407010, ecx=h))}", bool(a) and not b
@claim("small_functions.md 0x4534a0, 0x4534c0", "asked to close (app 0x954), player 0x334 set; no without application or player")
def s_asked(): m = machine(); app, user = m.alloc(0xA00), m.alloc(0x400); m.put(0x731C50, 0); f = lambda: (yes(m.call(0x4534A0)), yes(m.call(0x4534C0))); v = [f()]; m.put(0x731C50, app); flag(m, app + 0x954, 1); v.append(f()); m.put(app + 0x94C, user); m.put(user + 0x334, 1); v.append(f()); return f"no application {v[0]}, no player {v[1]}, both {v[2]}", v == [(False, False), (True, False), (True, True)]
@claim("small_functions.md 0x49afa0", "in the shop no sound of a pressed button for the arrows (101, 102)")
def s_arrows(): m = machine(); s, app = m.alloc(0x200), m.alloc(8); got = []; m.put(s + 0xCC, app); m.put(app, table(m, {54: (1, lambda w: (got.append(1), 0)[1])})); return f"sound for {(v := [n for n in range(99, 105) if (got.clear(), m.call(0x49AFA0, n, ecx=s), len(got))[2]])} of 99 to 104", v == [99, 100, 103, 104]

def run(i):
    start = time.time()
    try: text, good = CLAIMS[i][3](); return i, text, ("read again" if CLAIMS[i][4] else "agrees") if good else "DIFFERS", time.time() - start
    except Exception as e: import traceback; return i, f"not run: {type(e).__name__} {str(e)[:160]} at line {traceback.extract_tb(e.__traceback__)[1].lineno}", "?", time.time() - start

if __name__ == "__main__":
    wanted = [i for i, c in enumerate(CLAIMS) if not sys.argv[1:] or any(a in c[3].__name__ for a in sys.argv[1:] if a != "--time")] or list(range(len(CLAIMS)))
    with ProcessPoolExecutor(4) as pool: done = {r[0]: r for r in pool.map(run, sorted(wanted, key=lambda i: -CLAIMS[i][2]))}
    for i in wanted: note, text, _, f, _ = CLAIMS[i]; _, got, verdict, took = done[i]; print(f"{note}: {text} | {got} | {verdict}" + (f" [{f.__name__} {took:.1f} s]" if "--time" in sys.argv else ""))
    print(f"{len(wanted)} claims, " + ", ".join(f"{sum(done[i][2] == v for i in wanted)} {w}" for v, w in (("agrees", "agree"), ("read again", "read again"), ("DIFFERS", "differ"))))
