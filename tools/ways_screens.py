#!/usr/bin/env python3
"""What screens, dialogs, introductions, plant choice and shop decide, each condition tried both ways in the emulator with the original's code.
One line per case: note and claim in our own words | what was measured | agrees / DIFFERS / read again.
"read again": the notes leave the point open, the expected value was read from the code, so the run confirms only that reading.

  python tools/ways_screens.py [part of a check's name ...] [--time]
"""
import struct, sys, time
from concurrent.futures import ProcessPoolExecutor
from audit_fight import flag, plant, zombie
from audit_framework import byte
from framework_rules import machine, string, told
from more_rules import runs
CLAIMS = []; POPS = {}
def claim(note, text, weight=1, again=False): return lambda f: CLAIMS.append((note, text, weight, f, again)) or f
def yes(v): return v & 255 != 0
def f32(m, a): return round(m.f32(a), 3)
def world(level=9, mode=0, rounds=0, seed=1):
    """A level with the constants of the introduction set and a list in which calls are noted."""
    from intro import SETTERS
    from world import World
    m = World(level=level, mode=mode, rounds=rounds, random=seed); [m.call(f) for f in SETTERS + [0x6D2A70 + 16 * i for i in range(5)]]; m.log = []; m.intro = m.u32(m.board + 0x174); m.challenge = m.u32(m.board + 0x178); return m
def pops(address):
    """How many bytes of arguments the original's function takes off the stack."""
    from calls import MD, ROWS
    from survey import IMG, offset
    if address not in POPS: POPS[address] = max([int(i.op_str or "0", 16) if i.op_str.startswith("0x") else int(i.op_str or 0) for i in MD.disasm(IMG[offset(address):offset(address) + int(ROWS[address]["size"])], address) if i.mnemonic == "ret"])
    return POPS[address]
def note(m, address, name="", value=0, pop=None):
    """Replace a function by one that notes its name (or what name(m) gives; empty: nothing) and returns the value."""
    pop = pops(address) if pop is None else pop
    m.replace(address, lambda x: (name and x.log.append(name(x) if callable(name) else name), x.ret(value(x) if callable(value) else value, pop)))
def table(m, pops, tag="", size=0x400):
    """Our own table of virtual functions, by offset: (bytes of arguments, result or action). The others do nothing."""
    t, code = m.alloc(size), m.alloc(16 * len(pops) + 16); m.write(code, b"\x31\xc0\xc3"); m.put(t, *[code] * (size // 4))
    for i, (at, (pop, act)) in enumerate(pops.items(), 1): m.put(t + at, code + 16 * i); m.replace(code + 16 * i, lambda x, p=pop, a=act: x.ret(a(x) if callable(a) else a, p))
    return t
def args(x, n, start=0): return tuple(x.i32(x.esp + 4 + 4 * (start + i)) for i in range(n))

# Plant choice
BUTTONS = {100: 0xA0, 101: 0xB0, 102: 0xA4, 103: 0xAC, 104: 0xB4, 105: 0xA8, 106: 0xB8}
def chooser(level=9, mode=0, rounds=0, before=lambda m: None):
    """The original's own screen, on the board; its buttons are stand-ins that keep number and place."""
    m = world(level, mode, rounds); m.put(m.app + 0xC0, 800); m.put(m.app + 0xC4, 600)
    def place(x): x.put(x.ecx + 0x10, *args(x, 4)); x.put(x.ecx + 0x40, *args(x, 4)); return 0
    vt = table(m, {8: (4, 0), 0xC: (16, place), 0x10: (4, 0)}, "button")
    def button(x): b = x.esi; x.write(b, bytes(0x140)); x.put(b, vt); x.put(b + 8, x.arg(0)); x.ret(b, 4)
    m.replace(0x44C0E0, button); pic = m.alloc(0x80); m.put(pic + 0x24, 34, 35, 1, 1); m.put(0x72EDE0, pic); m.put(0x72EF38, pic); m.put(m.app + 0x91C, 2); before(m)
    s = m.chooser = m.alloc(0xD58); m.call(0x491B50, s); m.put(m.app + 0x874, s); flag(m, s + 0x65, 1); return m, s
def rec(s, kind): return s + 0xBC + 60 * kind
def states(m, s): return {k: m.i32(rec(s, k) + 0x24) for k in range(49) if m.i32(rec(s, k) + 0x24) != 3}
def bank(m, *kinds):
    """Packets in the bank: 80 bytes each from 0x28 on, type at 0x34, recharge count at 0x24, recharging at 0x49."""
    b = m.u32(m.board + 0x15C); m.put(b + 0x24, len(kinds))
    for i, k in enumerate(kinds): m.put(b + 0x28 + 80 * i + 0x34, k)
    return b
@claim("seed_choice.md Buttons", "places, and when each is shown", 3)
def c_buttons():
    out = {}; later = lambda m: (m.put(m.challenge + 0x6C, 1), bank(m, 0, 1, 2, 3, 4, 5))
    for name, level, mode, rounds, before in (("level 14", 14, 0, 0, None), ("level 15", 15, 0, 0, None), ("level 24", 24, 0, 0, None), ("level 25", 25, 0, 0, None), ("player 0x374", 14, 0, 0, lambda m: m.put(m.user + 0x374, 1)), ("later adventure", 9, 0, 1, None), ("cheat flag", 14, 0, 0, lambda m: flag(m, m.app + 0x915, 1)), ("type 48 owned", 14, 0, 0, lambda m: m.put(m.user + 0x20C, 1)), ("survival, first round", 14, 1, 0, None), ("survival, later round", 14, 15, 0, later), ("later round, playing", 14, 1, 0, lambda m: (later(m), m.put(m.app + 0x91C, 3))), ("mode 16", 14, 16, 0, later)):
        m, s = chooser(level, mode, rounds, before or (lambda m: None)); out[name] = [n for n, o in BUTTONS.items() if not byte(m, m.u32(s + o) + 0x105)]; places = {n: tuple(m.i32(m.u32(s + o) + 0x10 + 4 * i) for i in range(4)) for n, o in BUTTONS.items()}
    return f"shown {out}; places {places}", list(out.values()) == [[100, 104], [100, 103, 104], [100, 103, 104], [100, 103, 104, 105], [100, 104, 105], [100, 103, 104, 105], [100, 101, 104], [100, 104, 106], [100, 104], [100, 102, 104], [100, 104], [100, 104]] and [places[n][:2] for n in sorted(places)] == [(154, 545), (332, 546), (22, 561), (560, 572), (681, -10), (680, 572), (464, 515)]
def still(m, s):
    """What an update of the screen needs around it: pointer manager, no tooltip, no pointer picture."""
    mgr = m.alloc(0x200); m.put(m.app + 0x320, mgr); m.put(mgr, table(m, {0x20: (4, 0), 0x2C: (4, 0)})); m.put(s + 0x24, mgr); m.put(s + 0x20, m.u32(m.board + 0x20)); note(m, 0x4936E0); note(m, 0x5237C0, lambda x: f"sound {x.eax}"); note(m, 0x45BB90, lambda x: "buzzer" if x.arg(0) == x.u32(0x72F8F0) else "click"); quiet_music(m); m.put(0x72F8F0, 77); m.put(0x72F65C, 78)
    return mgr
def at(m, s, kind): r = rec(s, kind); return m.i32(r) + 5, m.i32(r + 4) + 5
def press(m, s, kind): m.log = []; m.call(0x494DC0, *at(m, s, kind), 1, ecx=s); return m.log
def step(m, s, n=1): [m.call(0x493830, ecx=s) for _ in range(n)]
@claim("seed_choice.md Packets", "up in 25 updates, back in 25, the others move up in 15; a full bank takes none; a click settles what flies", 3)
def c_flight():
    m, s = chooser(20); still(m, s); b = bank(m, *[-1] * 3); out = {}; r = lambda k: m.i32(rec(s, k) + 0x24); grey = lambda: byte(m, m.u32(s + 0xA0) + 0x22)
    def fly(k):
        n = 0
        while m.i32(s + 0xD38) and n < 99: step(m, s); n += 1; k is not None and got.append((n, r(k)))
        return n
    got = []; press(m, s, 0); out["up"] = fly(0), r(0), grey(); press(m, s, 1); press(m, s, 2); out["second settled by the third click"] = r(1); fly(None); out["full"] = m.i32(s + 0xD3C), grey(); press(m, s, 3); out["fourth"] = r(3)
    press(m, s, 0); got = []; n = 0; moved = {}
    while m.i32(s + 0xD38) and n < 99:
        step(m, s); n += 1
        for k in (0, 1, 2): r(k) in (1, 3) and moved.setdefault(k, n)
    out["back, and the others"] = moved; out["slots"] = [m.i32(rec(s, k) + 0x28) for k in (1, 2)], grey(); return f"{out}", list(out.values()) == [(25, 1, 1), 1, (3, 0), 3, {0: 25, 1: 15, 2: 15}, ([0, 1], 1)]
@claim("seed_choice.md Packets", "Dave's own are not given back: buzzer, red line for 70 updates; mode 31 refuses 1, 8, 9, 24, 41 without a sound; types locked in the trial ask", 3)
def c_refused():
    out = {}; m, s = chooser(20, 0, 1); still(m, s); mine = [k for k in range(49) if byte(m, rec(s, k) + 0x38)]; log = press(m, s, mine[0]); out["Dave's"] = len(mine), log, m.i32(m.u32(s + 0xD40) + 0x74); step(m, s, 69); out["left after 69"] = m.i32(m.u32(s + 0xD40) + 0x74); step(m, s, 2); out["after 71"] = m.i32(m.u32(s + 0xD40) + 0x74)
    m, s = chooser(20, 31, 1); [m.put(m.user + 0x1EC + 4 * i, 1) for i in range(9)]; still(m, s); no = []
    for k in range(48):
        log = press(m, s, k); 
        if m.i32(rec(s, k) + 0x24) == 3: no.append((k, tuple(log)))
        else: step(m, s, 26); press(m, s, k); step(m, s, 26)
    out["mode 31"] = no; m, s = chooser(25, 0, 0); still(m, s); flag(m, m.app + 0x9E4, 1); asked = []; note(m, 0x455530, lambda x: asked.append(1) or "asks", 1001); note(m, 0x454BF0, "menu"); out["trial"] = [k for k in range(20) if (n := len(asked), press(m, s, k), step(m, s, 26), len(asked) > n)[3]]
    return f"{out}", out["Dave's"] == (3, ["buzzer"], 70) and out["left after 69"] == 1 and out["after 71"] == 0 and out["mode 31"] == [(k, ()) for k in (1, 8, 9, 24, 41)] and out["trial"] == [17, 18]

@claim("intro.md Choosing plants", "in later adventures three by Dave, fixed by player and level; the list of those he never takes, by scene", 6)
def c_dave():
    out = {}; good = True; upgrades = set(range(40, 49)); never = {"day": {8, 9, 10, 12, 13, 14, 15, 24, 31, 42, 11, 25, 27, 33, 16, 19, 43, 37}, "night": {25, 27, 33, 16, 19, 24, 43, 35, 37}, "pool": {8, 9, 10, 12, 13, 14, 15, 24, 31, 42, 11, 25, 27, 33, 37}, "fog": {11, 33, 35, 37}, "roof": {8, 9, 10, 12, 13, 14, 15, 24, 31, 42, 11, 25, 27, 16, 19, 43, 21, 46, 22, 37}}
    for name, level in (("day", 8), ("night", 12), ("pool", 22), ("fog", 32), ("roof", 42)):
        m, s = chooser(level, 0, 1); m.write(m.board + 0x54EC, bytes(34)); got = set(); n = 0; same = set()
        for player in range(140):
            for k in range(49): m.put(rec(s, k) + 0x24, 4 if k == 48 else 3); flag(m, rec(s, k) + 0x38, 0)
            m.put(s + 0xD3C, 0); m.put(m.user + 0x20, player // 2 * 7); m.call(0x492690, s); now = tuple(k for k in range(49) if byte(m, rec(s, k) + 0x38)); same.add(len(now)); n += player % 2 and now == last; last = now; got |= set(now)
        out[name] = f"never {runs(sorted(set(range(48)) - got - upgrades))}"; good &= set(range(48)) - got == never[name] | set(range(40, 48)) and n == 70 and same == {3}
    extra = {}
    for kind in (16, 20, 22):
        m, s = chooser(8, 0, 1); m.write(m.board + 0x54EC, bytes(34)); flag(m, m.board + 0x54EC + kind, 1); got = set()
        for player in range(120): [(m.put(rec(s, k) + 0x24, 4 if k == 48 else 3), flag(m, rec(s, k) + 0x38, 0)) for k in range(49)]; m.put(m.user + 0x20, player * 7); m.call(0x492690, s); got |= {k for k in range(49) if byte(m, rec(s, k) + 0x38)}
        extra[kind] = sorted(got & {27, 37})
    return f"three each time, the same for the same player; {out}; by day, when a type comes: {extra}", good and extra == {16: [27], 20: [37], 22: [37]}
@claim("intro.md Choosing plants", "the random button fills the free slots with any owned plant, except 48, also those that do not suit, and starts at once", 3)
def c_random():
    out = {}
    for name, level, mode, rounds in (("night-only ones by day", 8, 0, 1), ("mode 31", 9, 31, 1), ("level 20, first adventure", 20, 0, 0)):
        got = set(); counts = set(); starts = 0
        for seed in range(14):
            m, s = chooser(level, mode, rounds); seed or [m.put(m.user + 0x1EC + 4 * i, 1) for i in range(9)]; [m.put(m.user + 0x1EC + 4 * i, 1) for i in range(9) if rounds]; still(m, s); bank(m, *[-1] * 10); note(m, 0x495370, "starts", 0, 4); from_seed(m, seed); taken = m.i32(s + 0xD3C); m.call(0x494020, s); got |= {k for k in range(49) if m.i32(rec(s, k) + 0x24) == 1}; counts.add((m.i32(s + 0xD3C), len([k for k in range(49) if m.i32(rec(s, k) + 0x24) == 1]))); starts += m.log.count("starts")
        out[name] = (sorted(counts), starts, runs(sorted(got)))
    return f"(chosen, in the bank), starts in 14, types {out}", all(v[0] == [(10, 10)] and v[1] == 14 and "48" not in v[2] for v in out.values()) and "8" in out["mode 31"][2]
def from_seed(m, n): from check_waves import seed; seed(m, 1000 + n)
@claim("seed_choice.md Packets", "start hands the packets over in the order of the slots with what is left of their recharge, else ready; the choice closes and the clock goes on", 2)
def c_handover():
    m, s = chooser(9, 1, 1, lambda m: (m.put(m.challenge + 0x6C, 1), bank(m, 2, 5, 48), m.put(m.u32(m.board + 0x15C) + 0x28 + 0x24, 400), flag(m, m.u32(m.board + 0x15C) + 0x28 + 0x49, 1), m.put(m.u32(m.board + 0x15C) + 0x28 + 80 + 0x24, 7))); still(m, s); [m.put(m.user + 0x1EC + 4 * i, 1) for i in range(9)]; b = m.u32(m.board + 0x15C); m.put(b + 0x24, 4)
    for i, (k, copied) in enumerate(((5, -1), (2, -1), (48, 3), (0, -1))): m.put(rec(s, k) + 0x24, 1, i); m.put(rec(s, k) + 0x34, copied)
    m.put(m.intro + 0x20, 100); m.call(0x495370, s); q = [b + 0x28 + 80 * i for i in range(4)]; v = [(m.i32(p + 0x34), m.i32(p + 0x38), byte(m, p + 0x49), byte(m, p + 0x48), m.i32(p + 0x24), m.i32(p + 0x28)) for p in q]
    return f"type 2 had 400 behind it, type 5 was ready; (type, copied, recharging, ready, count, full time) {v}; choice works {byte(m, s + 0x65)}, clock {m.i32(m.intro + 8) - 100}", [x[:2] for x in v] == [(5, -1), (2, -1), (48, 3), (0, -1)] and [x[2] for x in v] == [0, 1, 0, 0] and v[1][4] == 400 and not byte(m, s + 0x65)
@claim("seed_choice.md Buttons", "with fewer plants known than slots start and random do nothing; nothing works while a packet flies or the lawn is looked at", 3)
def c_released():
    out = {}
    def go(n, level=30, slots=6, before=lambda m, s: None):
        m, s = chooser(level); still(m, s); bank(m, *[-1] * slots); m.put(m.app + 0x948, 0); note(m, 0x493C70, "asks"); note(m, 0x494020, "random"); note(m, 0x454E10, "options"); shop = m.alloc(0x300); vt = table(m, {0x12C: (4, 0)}); m.put(shop, vt); note(m, 0x454A80, "shop", shop); note(m, 0x454EC0, "almanac", shop); note(m, 0x44CA60); note(m, 0x453FF0, "board off"); note(m, 0x4541D0, lambda x: f"mode {x.arg(0)}"); before(m, s); m.shop = shop
        m.call(0x494220, n, ecx=s); return m.log, m.i32(s + 0xD50)
    out["usual"] = {n: go(n) for n in range(100, 107)}; out["level 3, 6 slots"] = [go(n, 3) for n in (100, 101)]; out["in flight"] = [go(n, before=lambda m, s: m.put(s + 0xD38, 1)) for n in (100, 104)]; out["at the lawn"] = go(100, before=lambda m, s: m.put(s + 0xD50, 1)); out["not there"] = go(100, before=lambda m, s: flag(m, s + 0x65, 0)); out["shop, to the tree"] = go(105, before=lambda m, s: m.replace(0x454A80, lambda x: (flag(x, x.u32(x.esp) and m.alloc(4), 0), x.log.append("shop"), x.ret(tree(m))))) 
    return f"{out}", out["usual"][100] == (["asks"], 0) and out["level 3, 6 slots"] == [([], 0)] * 2 and out["in flight"] == [([], 0)] * 2
def tree(m): a = m.alloc(0x300); m.put(a, table(m, {0x12C: (4, 0)})); flag(m, a + 0x245, 1); return a
@claim("seed_choice.md Looking at the lawn", "out in 100, waits at 250, back in 100; Space, Enter, Esc and a click between 101 and 250 on the timer end it", 3)
def c_lawn():
    m, s = chooser(9, 1, 1); still(m, s); m.put(m.board + 0x40, -220); m.put(s + 0x44, 0); note(m, 0x527CA0); m.put(s + 0xD50, 1); seen = {}; words = m.u32(m.board + 0x158);
    for t in range(1, 400): m.call(0x4932D0, s); seen[t] = (m.i32(s + 0xD54), m.i32(m.board + 0x40), m.i32(s + 0x44))
    early = {}
    for t in (100, 101, 250, 251):
        for name, f in (("click", lambda: m.call(0x494DC0, 5, 5, 1, ecx=s)), ("Space", lambda: m.call(0x495500, 32, ecx=s)), ("Enter", lambda: m.call(0x495500, 13, ecx=s)), ("Esc", lambda: m.call(0x495500, 27, ecx=s)), ("a", lambda: m.call(0x495500, 97, ecx=s))): m.put(s + 0xD54, t); f(); early.setdefault(name, []).append(m.i32(s + 0xD54))
    m.put(s + 0xD54, 251); n = 0
    while m.i32(s + 0xD50) and n < 300: m.call(0x4932D0, s); n += 1; seen[1000 + n] = (m.i32(s + 0xD54), m.i32(m.board + 0x40), m.i32(s + 0x44))
    show = {t: seen[t] for t in (1, 20, 40, 50, 100, 101, 250, 399, 1001, 1050, 1060, 1099, 1100)}
    return f"(timer, x of the lawn, y of the choice) {show}; from 100, 101, 250, 251: {early}", early == {k: [100, 251, 251, 251] if k != "a" else [100, 101, 250, 251] for k in early} and n == 100
def mouse(level=30, mode=0, rounds=0, *own):
    """The screen with its own reactions to the mouse noted instead of carried out."""
    m, s = chooser(level, mode, rounds); still(m, s); bank(m, *[-1] * 6); m.put(m.app, table(m, {0xD8: (4, lambda x: x.log.append("sound") or 0), 0x12C: (8, lambda x: x.log.append("opens") or 0), 0x134: (4, lambda x: x.log.append("closes") or 1), 0x13C: (0, lambda x: m.open)})); m.open = 0; note(m, 0x494220, lambda x: f"does {x.arg(0)}"); card = m.alloc(0x400); m.put(card, table(m, {0x12C: (4, 0)})); note(m, 0x454EC0, lambda x: f"card {x.ebx}", card); return m, s
def press_at(m, s, x, y, clicks=1): m.log = []; m.call(0x494DC0, x, y, clicks, ecx=s); return m.log
@claim("seed_choice.md Buttons", "on pressing: random and lawn act, the copying plant unless the bank is full; the others on letting go, left button only; grey and hidden ones not", 3)
def c_mouse():
    m, s = mouse(); down = {}; up = {}; off = {}; note(m, 0x69FD92, "", lambda x: box, 0); note(m, 0x4912D0, "copy dialog", lambda x: box); box = m.alloc(0x300); m.put(box, table(m, {0xA0: (16, 0)})); [flag(m, m.u32(s + o) + 0x105, 0) for o in BUTTONS.values()]
    [m.put(m.u32(s + o) + 0x20, 0) for o in BUTTONS.values()]
    for n, o in BUTTONS.items():
        b = m.u32(s + o); flag(m, b + 0x20, 1); flag(m, b + 0x22, 0); down[n] = press_at(m, s, 5, 5); m.log = []; m.call(0x494C90, 5, 5, 1, ecx=s); up[n] = m.log; m.log = []; m.call(0x494C90, 5, 5, -1, ecx=s); other = m.log
        flag(m, b + 0x22, 1); grey = press_at(m, s, 5, 5); m.call(0x494C90, 5, 5, 1, ecx=s); flag(m, b + 0x22, 0); flag(m, b + 0x105, 1); hid = press_at(m, s, 5, 5); m.call(0x494C90, 5, 5, 1, ecx=s); flag(m, b + 0x105, 0); off[n] = other + grey + hid; flag(m, b + 0x20, 0)
    m.put(s + 0xD3C, 6); b = m.u32(s + 0xB8); flag(m, b + 0x20, 1); full = press_at(m, s, 5, 5)
    return f"pressed {down}; let go {up}; other button, grey, hidden {off}; copying with a full bank {full}", down[101] == ["sound", "does 101"] and down[102] == ["sound", "does 102"] and [n for n in up if up[n]] == [100, 103, 104, 105] and not any(off.values()) and full == [] and "copy dialog" in down[106]
@claim("seed_choice.md Looking at the lawn", "a click on an enemy in the street opens its card: from level 15 or later adventures, not type 32, not over the bank, not over the almanac's or the shop's button", 2)
def c_enemy():
    out = {}
    for name, level, rounds, kind, street, button, x, y in (("level 14", 14, 0, 0, -2, 0, 700, 300), ("level 15", 15, 0, 0, -2, 0, 700, 300), ("level 14 again", 14, 1, 4, -2, 0, 700, 300), ("type 32", 30, 0, 32, -2, 0, 700, 300), ("not of the street", 30, 0, 0, 0, 0, 700, 300), ("over the almanac", 30, 0, 0, -2, 0xAC, 700, 300), ("over the shop", 30, 0, 0, -2, 0xA8, 700, 300), ("over the bank", 30, 0, 0, -2, 0, 200, 40)):
        m, s = mouse(level, 0, rounds); z = m.alloc(0x200); m.put(z + 0x6C, street & 0xFFFFFFFF); m.put(z + 0x24, kind); note(m, 0x411C70, "", z); b = m.u32(m.board + 0x15C); m.put(b + 8, 10, 0, 500, 87); [m.put(m.u32(s + o) + 0x20, 0) for o in BUTTONS.values()]; button and flag(m, m.u32(s + button) + 0x20, 1); out[name] = press_at(m, s, x, y)
    return f"{out}", [k for k, v in out.items() if any("card" in x for x in v)] == ["level 15", "level 14 again"]
def words(m):
    """Texts by their name: what the tooltip gets, without the game's texts."""
    for a, n in ((0x405F00, 1), (0x46E0A0, 2), (0x46E320, 1)): note(m, a, "", 0)
    m.replace(0x405F00, lambda x: (x.log.append(string_at(x, x.arg(0))), x.ret(0, 4))); note(m, 0x528FE0); note(m, 0x529060); note(m, 0x5290E0); note(m, 0x401AE0)
def string_at(m, a): return m.read(a, 40).split(b"\0")[0].decode("latin1").strip("[]")
@claim("seed_choice.md Packets", "red line of the tooltip, the first that fits; hidden while a dialog is open, the pointer is outside or the program in the background", 3)
def c_tooltip():
    out = {}
    def tip(name, level, mode, rounds, kind, before=lambda m, s: None):
        m, s = mouse(level, mode, rounds); words(m); [m.put(m.user + 0x1EC + 4 * i, 1) for i in range(9)] if rounds else None; [m.put(m.u32(s + o) + 0x20, 0) for o in BUTTONS.values()]; x, y = at(m, s, kind); m.put(s + 0xD48, x, y); g = m.u32(m.app + 0x320); flag(m, g + 0x104, 1); flag(m, m.app + 0x53E, 1); m.put(s + 0xD44, -1); flag(m, m.u32(s + 0xD40) + 0x64, 0); before(m, s); m.log = []; m.call(0x4947B0, s); out[name] = [x for x in m.log if x] or ["none"], byte(m, m.u32(s + 0xD40) + 0x64), m.i32(m.u32(s + 0xD40) + 0x54), m.i32(m.u32(s + 0xD40) + 0x58)
    trial = lambda m, s: flag(m, m.app + 0x9E4, 1); chosen = lambda k: lambda m, s: (m.put(rec(s, k) + 0x24, 1), m.put(rec(s, k) + 0x28, 0), flag(m, rec(s, k) + 0x38, 1), m.put(s + 0xD48, m.i32(rec(s, k)) + 5, m.i32(rec(s, k) + 4) + 5))
    for a in (("fits", 30, 0, 0, 2), ("mode 31, 8", 9, 31, 1, 8), ("mode 31, 2", 9, 31, 1, 2), ("trial, 17", 30, 0, 0, 17, trial), ("trial, 8 by day", 30, 0, 0, 8, trial), ("Dave's 8", 9, 0, 1, 8, chosen(8)), ("8 by day", 9, 0, 1, 8), ("16 by day", 9, 0, 1, 16), ("dialog open", 30, 0, 0, 2, lambda m, s: setattr(m, "open", 1)), ("pointer outside", 30, 0, 0, 2, lambda m, s: flag(m, m.u32(m.app + 0x320) + 0x104, 0)), ("in the background", 30, 0, 0, 2, lambda m, s: flag(m, m.app + 0x53E, 0)), ("at the lawn", 30, 0, 0, 2, lambda m, s: m.put(s + 0xD50, 1)), ("beside the packets", 30, 0, 0, 2, lambda m, s: m.put(s + 0xD48, 1, 1)), ("same as before", 30, 0, 0, 2, lambda m, s: m.put(s + 0xD44, 2))): tip(*a)
    line = {k: v[0][0] for k, v in out.items()}; shown = [k for k, v in out.items() if v[1]]
    kinds = {}; [kinds.setdefault(v, []).append(k) for k, v in line.items()]; groups = list(kinds.values())
    m, s = mouse(9, 0, 1); words(m); g = m.u32(m.app + 0x320); flag(m, g + 0x104, 1); flag(m, m.app + 0x53E, 1); flag(m, m.u32(s + 0xB8) + 0x20, 1); m.log = []; m.put(m.u32(s + 0xB8) + 0x22, 0); flag(m, m.u32(s + 0xB8) + 0x105, 0); m.call(0x4947B0, s); own = byte(m, m.u32(s + 0xD40) + 0x64)
    return f"which red line (numbered, 0 none): { {k: list(kinds).index(v) for k, v in line.items()} }; shown {shown}; over the copying plant {own}", shown == [k for k in line if k not in ("dialog open", "pointer outside", "in the background", "at the lawn", "beside the packets", "same as before")] and line["Dave's 8"] != line["8 by day"] != line["16 by day"] != line["fits"] and line["trial, 8 by day"] == line["8 by day"] and own == 1
@claim("seed_choice.md The copying plant", "types 0 to 39 that are owned, eight across, 51 x 71 apart; a click copies and closes; mode 31 refuses the same five; beside them the dialog is dragged", 3)
def c_copy():
    m, s = mouse(30, 31, 1); d = m.alloc(0x300); m.put(d + 0x16C, m.app); m.put(d + 0x48, 500, 600); m.put(d + 0x158, 49); note(m, 0x550A80, "drags"); note(m, 0x494690, "flies"); out = {}; no = []; [m.put(m.user + 0x1EC + 4 * i, 1) for i in range(9)]; [m.put(m.user + 0x1EC, 0)]
    b = m.u32(s + 0xB8); m.put(b + 0x10, 464, 515); m.put(m.app + 0x918, 0); found = {}
    for k in range(40):
        x, y = 250 - 210 + 51 * (k % 8), 114 + 71 * (k // 8); found[k] = [m.call(0x491500, x + dx, y + dy, ebx=d) & 0xFFFFFFFF for dx, dy in ((0, 0), (49, 69), (50, 0), (0, 70), (-1, 0))]
    owned = [k for k, v in found.items() if v[0] == k == v[1]]; edge = [k for k in owned if k in found[k][2:]]
    for mode in (0, 31):
        m.put(m.app + 0x918, mode); hit = []
        for k in owned: m.put(rec(s, 48) + 0x24, 4); m.put(rec(s, 48) + 0x34, -1); m.log = []; m.call(0x491A40, 40 + 51 * (k % 8) + 5, 114 + 71 * (k // 8) + 5, 1, ecx=d); m.i32(rec(s, 48) + 0x34) == k and "closes" in m.log and hit.append(k)
        out[mode] = runs(hit), runs([k for k in owned if k not in hit])
    m.log = []; m.call(0x491A40, 5, 5, 1, ecx=d); beside = m.log; at48 = m.i32(rec(s, 48)), m.i32(rec(s, 48) + 4)
    return f"found {runs(owned)}, beyond the edge {edge}; mode: copied, refused {out}; beside {beside}; starts at {at48}", runs(owned) == "0-39" and edge == [] and out == {0: ("0-39", "none"), 31: ("0 2-7 10-23 25-39", "1 8-9 24")} and beside == ["drags"] and at48 == (464, 515)
MUSIC = {0x460E10: lambda x: "music off", 0x461020: lambda x: f"tune {x.i32(x.esp + 0) and x.eax}", 0x4618F0: lambda x: f"tune {x.edi}", 0x461910: lambda x: "tune of the level"}
def quiet_music(m): [note(m, a, f) for a, f in MUSIC.items()]
def start(level=9, mode=0, rounds=0, before=lambda m: None, street=False):
    """The introduction after its first step, with the real plant choice."""
    m, s = chooser(level, mode, rounds, before); w = m.intro; quiet_music(m); mgr = m.alloc(0x200); m.put(m.app + 0x320, mgr); m.put(mgr, table(m, {0x20: (4, 0), 0x2C: (4, 0)})); m.put(s + 0x24, mgr); m.put(s + 0x20, m.u32(m.board + 0x20)); note(m, 0x43DB80)
    note(m, 0x5271E0, "particles")
    note(m, 0x4595F0, lambda x: f"line {x.arg(0) if x.arg(0) < 9999 else x.arg(1)}"); note(m, 0x459DB0)
    if not street: note(m, 0x43E690)
    m.put(m.app + 0x970, -1); note(m, 0x454320, "play"); m.call(0x43EE90, w); return m, s
@claim("intro.md Who stands in the street", "no place: the top one of the last column; the first column with a pool, its top on a roof; 16 in the last column in fog; 3, 12, 13, 23 and 32 the first column, in the second the top, with a pool all of it", 2, True)
def i_places():
    out = {}; everything = {(c, r) for c in range(5) for r in range(5)}
    for name, level in (("lawn", 9), ("pool", 22), ("fog", 32), ("roof", 42)):
        m = world(level); w = m.alloc(16); m.put(w, m.app, m.board); grid = m.alloc(25); no = {}
        for k in range(34): a = frozenset((c, r) for c, r in everything if not m.call(0x43D910, grid, edi=k, esi=c, ebx=r, ecx=w) & 255); no.setdefault(a, []).append(k)
        out[name] = {runs(v): sorted(a) for a, v in no.items()}
    top = lambda name, k: next(set(v) for a, v in out[name].items() if k in [int(x) for p in a.split() for x in range(int(p.split("-")[0]), int(p.split("-")[-1]) + 1)]); col = lambda *cs: {(c, r) for c in cs for r in range(5)}
    good = top("lawn", 0) == {(4, 0)} and top("pool", 0) == col(0) | {(4, 0)} == top("fog", 0) and top("roof", 0) == {(0, 0), (4, 0)} and top("fog", 16) == col(0, 4) and top("pool", 16) == top("pool", 0) and all(top("lawn", k) == col(0) | {(1, 0), (4, 0)} == top("roof", k) and top("pool", k) == col(0, 1) | {(4, 0)} for k in (3, 13)) and all(top(n, 12) == everything - {(4, r) for r in range(1, 5)} for n in out)
    text = {n: {k: " ".join(f"{c}{r}" for c, r in v) for k, v in d.items()} for n, d in out.items()}; return f"places (column, row) refused by type {text}", good
@claim("intro.md Who stands in the street", "every type of the waves except 1, 19 and 33; how many in all; 20 once, three in level 45, none in level 50", 6)
def i_street():
    out = {}; miss = {}; storm = {}
    for level, mode in [(n, 0) for n in range(1, 51)] + [(9, 28), (9, 31), (9, 47), (9, 48), (9, 35), (9, 25)]:
        m = world(level, mode); m.log = []; m.put(m.app + 0x91C, 2); m.call(0x43E690, m.intro); kinds = [m.i32(z + 0x24) for z in m.zombies()]; waves = {m.i32(m.board + 0x6B4 + 200 * w + 4 * i) for w in range(m.i32(m.board + 0x557C)) for i in range(50)}; name = f"mode {mode}" if mode else level
        first = m.board + 0x6CC; waves = set()
        for w in range(m.i32(m.board + 0x557C)):
            for i in range(50):
                k = m.i32(first + 200 * w + 4 * i)
                if k == -1: break
                waves.add(k)
        gone = sorted(waves - set(kinds)); gone and miss.setdefault(tuple(gone), []).append(name); more = sorted(set(kinds) - waves); storm.setdefault(tuple(more), []).append(name); out[name] = (len(kinds), kinds.count(20), kinds.count(13)); m.put(m.app + 0x91C, 3)
    size = {}; [size.setdefault(v[0], []).append(k) for k, v in out.items() if isinstance(v, tuple)]
    return f"how many: {dict(sorted(size.items()))}; in the waves but not in the street {miss}; in the street but not in the waves {storm}; three of type 20 in {[k for k, v in out.items() if isinstance(v, tuple) and v[1] == 3]}", [k for k, v in out.items() if v[1] == 3] == [45, "mode 48"] and all(v[1] < 2 for k, v in out.items() if k not in (45, "mode 48")) and [k for k in range(1, 51) if out[k][0] > 13] == [10, 20, 25, 30, 40] and out[1][0] == 5 and out[50][0] == 0
@claim("intro.md Timetable", "the shovel is there from the start of play, except in ... (the notes do not say)", 2, True)
def i_shovel():
    out = {}
    for name, rounds in (("first adventure", 0), ("later", 1)):
        m = world(9, 0, rounds); no = []
        for n in range(1, 51): m.put(m.user + 0x50, n); m.put(m.board + 0x5568, n); flag(m, m.board + 0x5609, 0); m.call(0x4406C0, edx=m.intro); no += [] if byte(m, m.board + 0x5609) else [n]
        out[name] = no
    no = []
    for mode in range(1, 73): m.put(m.app + 0x918, mode); flag(m, m.board + 0x5609, 0); m.call(0x4406C0, edx=m.intro); no += [] if byte(m, m.board + 0x5609) else [mode]
    return f"none in levels {out}, modes {runs(no)}", out == {"first adventure": [1, 2, 3, 4, 5, 15], "later": [5, 15]} and runs(no) == "17 20 23-24 30 33 43 50 61-70"
@claim("intro.md Timetable", "which levels and modes have no starting words, a new lawn, graves, fog, the last enemy, Dave with which line", 4)
def i_plan():
    m, s = start(9); w = m.intro; note(m, 0x4599D0); names = ("new lawn", "graves", "words", "fog", "last enemy", "Dave", "line"); offs = (0xC, 0x10, 0x14, 0x18, 0x1C, 0x20, 0x28); res = {}
    def plan(level, mode, rounds): m.put(m.user + 0x50, level); m.put(m.board + 0x5568, level); m.put(m.app + 0x918, mode); m.put(m.user + 0x58, rounds); m.put(m.app + 0x970, -1); [m.put(w + a, 0) for a in offs]; m.put(w + 0x28, -1); m.put(m.app + 0x964, 0); m.put(m.board + 0x5564, scenes[mode, level] if (mode, level) in scenes else scenes.setdefault((mode, level), world(level, mode, rounds).i32(m.board + 0x5564))); m.call(0x43EE90, w); return {n: m.i32(w + a) for n, a in zip(names, offs)}
    scenes = {}; jobs = [("level", n, 0, 0) for n in range(1, 51)] + [("later", n, 0, 1) for n in range(1, 51)] + [("mode", 9, n, 1) for n in range(1, 73) if n != 71]; plans = {j: plan(*j[1:]) for j in jobs}
    of = lambda kind, f: runs([j[1] if kind != "mode" else j[2] for j in jobs if j[0] == kind and f(plans[j])])
    for kind in ("level", "later", "mode"): res[kind] = {"no words": of(kind, lambda p: not p["words"]), **{n: of(kind, lambda p: p[n]) for n in names[:2] + names[3:5]}, "lines": {(j[1] if kind != "mode" else j[2]): p["line"] for j, p in plans.items() if j[0] == kind and p["line"] != -1}}
    offers = {}
    for slots, refused in ((0, 0), (1, 0), (0, 2), (2, 0)): m.put(m.user + 0x54, 9000); m.put(m.user + 0x240, slots); m.put(m.user + 0x33C, refused); offers[slots, refused] = runs([n for n in range(1, 51) if plan(n, 0, 0)["line"] in (1501, 1551)])
    m.put(m.user + 0x33C, 0); m.put(m.user + 0x240, 0); poor = {}
    for have in (74, 75): m.put(m.user + 0x54, have); poor[have * 10] = plan(13, 0, 0)["line"]
    return f"{res}; a slot offered (bought, refusals) {offers}, at 13 with money {poor}", res["level"]["no words"] == "1-2 5 15 35" and res["later"]["no words"] == "5 15 35" and res["mode"]["no words"] == "17 23 30-31 33 46 49-70" and res["level"]["new lawn"] == "1-2 4" and res["later"]["new lawn"] == "none" and res["level"]["graves"] == "11-14 16-20" and offers == {(0, 0): "13-14 16-19 22-24", (1, 0): "16-19 22-24", (0, 2): "none", (2, 0): "none"}
def go(m, s, talk=1, before=lambda t: None):
    """The whole introduction, update by update: what changes when, on its own clock. Choosing and listening end by themselves."""
    w = m.intro; m.put(m.board + 0x5588, 1); m.log = []; m.put(0x72ECC8, 79); m.put(0x72F618, m.alloc(0x80)); note(m, 0x45BB90, lambda x: "words" if x.arg(0) == 79 else "click"); note(m, 0x5237C0, lambda x: f"sound {x.eax}"); note(m, 0x452C80, "earth"); note(m, 0x42AA60, "last enemy"); ev = {}; stood = n = 0; old = None
    mow = [m.u32(m.board + 0x118) + 0x48 * i for i in range(6)]; m.put(m.app + 0x95C, m.alloc(0x100)); m.put(m.u32(m.app + 0x95C) + 8, 1)
    while "play" not in m.log and n < 4000:
        t = m.i32(w + 8); n += 1; m.log.clear(); m.call(0x440780, eax=w); now = m.i32(w + 8); [ev.setdefault(x, now) for x in m.log]; stood = stood + 1 if now == t else 0
        if stood == 3 and now: ev.setdefault("stands", []).append(now); (m.put(m.app + 0x970, -1), m.call(0x459B80, eax=m.app)) if m.i32(m.app + 0x970) != -1 else m.call(0x495370, s)
        v = {"lawn": m.i32(m.board + 0x40), "choice": m.i32(s + 0x44), "bank": m.i32(m.u32(m.board + 0x15C) + 0xC), "new lawn": m.i32(m.board + 0x556C), "fog": m.i32(m.board + 0x5EC), "graves": byte(m, m.board + 0x5DC), "shovel": byte(m, m.board + 0x5609), "flash": m.i32(m.challenge + 0x54), "music fades": m.i32(m.u32(m.app + 0x95C) + 0x48), "Dave": m.i32(m.app + 0x964)}; v.update({f"mower {m.i32(a + 0x14)}": round(m.f32(a + 8)) for a in mow if m.u32(a + 0x44) >> 16 and byte(m, a + 0x31)})
        for k, x in v.items():
            if old and old.get(k) != x: e = ev.setdefault(k, [now, now, old.get(k), x]); e[1] = now; e[3] = x
        old = v
    return ev
@claim("intro.md Timetable", "a usual level, a new lawn, a night, fog, the last enemy, no street", 7)
def i_times():
    out = {}
    for name, level, mode, rounds in (("level 9", 9, 0, 0), ("level 1", 1, 0, 0), ("level 2", 2, 0, 0), ("level 4", 4, 0, 0), ("level 14", 14, 0, 0), ("level 32", 32, 0, 0), ("level 50", 50, 0, 0), ("level 5", 5, 0, 0), ("level 40", 40, 0, 0), ("level 1 again", 1, 0, 1), ("mode 18", 9, 18, 0)):
        m, s = start(level, mode, rounds); e = go(m, s); mow = [v[:2] for k, v in e.items() if k.startswith("mower")]; out[name] = {k: tuple(v[:2]) if isinstance(v, list) and len(v) == 4 and v[0] != v[1] else v if isinstance(v, int) else v[0] for k, v in e.items() if not k.startswith("mower") and k != "stands"}; mow and out[name].update({"mowers": (len(mow), mow[0][0], max(v[1] for v in mow))})
    end = {k: v["play"] for k, v in out.items()}; return f"(first, last change) {out}", end == {"level 9": 8380, "level 1": 8550, "level 2": 8550, "level 4": 10380, "level 14": 9380, "level 32": 9780, "level 50": 18880, "level 5": 9050, "level 40": 10880, "level 1 again": 10880, "mode 18": 8380} and [k for k, v in out.items() if "words" not in v] == ["level 1", "level 2", "level 5"]

def talk(key, line, nxt=True, level=9, mode=0, answer=1000, slots=0, cheat=0, clock=100, first=0, dave=1000):
    """One key (or None: a click, "skip": the skipping itself, "bare": the same function without its flag) while Dave says a line; what it sets off."""
    m = world(level, mode, 0); w = m.intro; m.put(m.user + 0x50, level); m.put(m.app + 0x91C, 2); m.put(w + 0x20, dave); m.put(w + 8, clock); m.put(w + 0x28, line); m.put(m.app + 0x970, line); m.put(m.user + 0x240, slots); m.put(m.user + 0x54, 9000); flag(m, m.app + 0x915, cheat); m.log = []; quiet_music(m); mus = m.alloc(0x100); m.put(m.app + 0x95C, mus)
    box = m.alloc(0x100); m.put(box, table(m, {0x12C: (4, answer)})); m.put(m.app, table(m, {0xD8: (4, lambda x: x.log.append("sound") or 0), 0x120: (24, lambda x: x.log.append(f"dialog {x.arg(0)}") or box)}))
    for a, name in ((0x42BFC0, "lawn full of nuts"), (0x43FC30, "graves"), (0x4541B0, "saved"), (0x498340, ""), (0x521AF0, ""), (0x405F00, ""), (0x401AE0, ""), (0x45B6F0, ""), (0x47BC70, "grabs"), (0x43F950, "skips"), (0x459D60, "quiet"), (0x461AD0, ""), (0x454BF0, "menu"), (0x454930, "")): note(m, a, name)
    note(m, 0x418160, lambda x: f"lesson {x.arg(1)}"); note(m, 0x459C70, lambda x: f"line {x.arg(0)}"); m.replace(0x459B80, lambda x: (x.log.append("leaves"), x.put(m.app + 0x970, -1), x.ret()))
    m.replace(0x459550, lambda x: (nxt and x.put(m.app + 0x970, line + 1), x.log.append("next") if nxt else None, x.ret(int(nxt)))); note(m, 0x455530, "asks", answer)
    if key in ("skip", "bare"): m.call(0x440ED0, w, int(key == "skip"))
    elif key is None: m.call(0x441370, w)
    else: m.call(0x4417F0, w, key)
    m.w = w; return m, tuple(m.log)
@claim("intro.md Dave", "a click, Space and Enter go on; what some lines set off on coming up; Esc and the others nothing without the cheat flag", 4, True)
def i_clicks():
    good = True; out = {}
    for name, key in (("click", None), ("Space", 32), ("Enter", 13)):
        r = {}
        for line in (106, 404, 405, 2405, 2406, 2407, 2410, 700): m, log = talk(key, line, True); r[line] = [x for x in log if x != "next"] + (["red line"] if byte(m, m.challenge + 0x64) else []) + (["graves shown"] if byte(m, m.board + 0x5DC) else [])
        r["2406 itself"] = talk(key, 2406)[1]; m, log = talk(key, 3200, False, mode=50); r["3200 ends"] = log, m.i32(m.user + 0x25C); r["ends, level 50"] = talk(key, 2305, False, 50)[1]; r["ends, choice"] = talk(key, 205, False, 9)[1]; r["ends, belt"] = talk(key, 205, False, 10)[1]
        out[name] = r
    other = {k: talk(k, 205)[1] for k in (27, 65)}; cheat = {k: talk(k, 205, cheat=1, clock=9000)[1] for k in (27, 32, 13, 65)}; cheat["click"] = talk(None, 205, cheat=1, clock=9000)[1]; plain = [talk(k, 205, clock=9000)[1] for k in (27, 32, 13, None)]
    return f"{out['click']}; the same for the keys: {out['click'] == out['Space'] == out['Enter']}; Esc and A {other}; after Dave, with the cheat flag {cheat}, without {plain}", out["click"] == out["Space"] == out["Enter"] and [k for k, v in out["click"].items() if v and isinstance(k, int)] == [106, 404, 405, 2406, 2410] and not any(other.values()) and not any(plain) and all(v == (("skips",) if k != 65 else ()) for k, v in cheat.items())
@claim("intro.md Dave", "the offer of a slot: yes pays and thanks, no counts a refusal; the price by the slots owned; skipping asks nothing", 3, True)
def i_offer():
    out = {}
    for key in (None, 32, "skip"):
        for line in (1502, 1552):
            for answer in (1000, 1001):
                for slots in (0, 1, 2, 3): m, log = talk(key, line, True, 13, 0, answer, slots); out[key, line, answer, slots] = [x for x in log if x != "next"], 9000 - m.i32(m.user + 0x54), m.i32(m.user + 0x240) - slots, m.i32(m.user + 0x33C)
    same = all(out[None, *k[1:]] == v for k, v in out.items() if k[0] == 32); price = [out[None, 1502, 1000, n][1] * 10 for n in range(4)]; short = {k[1:3]: v[0] for k, v in out.items() if k[0] is None and not k[3]}
    return f"{short}; price by slots bought {price}; refusals counted {out[None, 1502, 1001, 0][3]}; key as click: {same}; skipped {out['skip', 1502, 1000, 0]}", same and price == [750, 5000, 20000, 80000] and all(v[2:] == ((1, 0) if k[2] == 1000 else (0, 1)) for k, v in out.items() if k[0] != "skip") and all(v == ([], 0, 0, 0) for k, v in out.items() if k[0] == "skip")
@claim("intro.md A lost level", "what happens when; after 11,000, or before with the cheat flag, it ends", 3)
def i_lost():
    out = {}
    for mode in (0, 1, 15, 16, 35):
        m = world(9, mode); w = m.intro; quiet_music(m); m.log = []; m.put(m.app, table(m, {0xD8: (4, lambda x: x.log.append("sound") or 0), 0x12C: (8, lambda x: x.log.append("dialog") or 0)})); note(m, 0x5237C0, lambda x: f"sound {x.eax}"); note(m, 0x460E10, "music stops"); note(m, 0x416720, "zombies let go"); btn = m.alloc(0x200); m.put(m.board + 0x160, btn); flag(m, m.board + 0x5609, 1); note(m, 0x47B660); fx = m.alloc(0x400); m.put(fx + 0x58, fx + 0x200); m.put(fx + 0x9C, 0); note(m, 0x47C750, "picture", fx); note(m, 0x479A60); note(m, 0x47AFA0); note(m, 0x47B250, lambda x: "screen" if x.edx == 0x6EC640 else "comes")
        dl = m.alloc(0x20); m.put(m.u32(m.app + 0x940) + 8, dl); m.put(dl, fx); note(m, 0x45DDF0, lambda x: f"lost dialog"); note(m, 0x45B360, "rounds"); note(m, 0x521A30); note(m, 0x405F00); note(m, 0x405DD0)
        m.call(0x440940, ebx=w); ev = {}; ev[0] = m.log, byte(m, btn + 0x105), byte(m, m.board + 0x5609); m.log = []; views = []
        for t in range(0, 11200, 10):
            m.put(w + 8, t); m.log = []; m.call(0x440990, w); m.log and ev.setdefault(t, m.log); views.append((t, m.i32(m.board + 0x40), m.f32(fx + 0x234)))
        moved = [v[0] for a, v in zip(views, views[1:]) if a[1] != v[1]]; pic = [(v[0], v[2]) for a, v in zip(views, views[1:]) if a[2] != v[2]]; out[mode] = ev, (moved[0], moved[-1], views[0][1], views[-1][1]), pic
        note(m, 0x453FF0, "board off"); note(m, 0x4545E0, "new level"); ends = {}
        for t, cheat in ((10990, 0), (11000, 0), (10990, 1)): m.log = []; m.put(w + 8, t); flag(m, m.app + 0x915, cheat); ends[t, cheat] = lost(m, w)
        out[mode] += (ends,)
    v = out[0]; return f"adventure {v[0]}; view moves (first, last, from, to) {v[1]}, track shown and hidden {v[2]}; ends (time, cheat flag) {v[3]}; mode 1 {out[1][0][11000]}, mode 16 {out[16][0][11000]}", all("rounds" in out[k][0][11000] for k in (1, 15)) and not any("rounds" in out[k][0][11000] for k in (0, 16, 35)) and v[1][2:] == (0, 220) and all(not o[3][10990, 0] and o[3][11000, 0] and o[3][10990, 1] for o in out.values())
def lost(m, w):
    try: m.call(0x440E90, eax=w)
    except RuntimeError: m.log.append("list or start")
    return m.log

# Shop
TODAY = 0x45CA20
def store(level=1, rounds=1, trial=0, mode=9):
    m = world(level, 0, 0); m.put(m.user + 0x50, level); m.put(m.user + 0x58, rounds); s = m.store = m.alloc(0x300); m.put(s, table(m, {})); m.put(s + 0x16C, m.app); flag(m, m.app + 0x9E4, trial); m.put(m.app + 0x964, 3); m.put(m.app + 0x970, -1); m.put(s + 0x1A8, 99999, -1); m.put(s + 0x1B4, -1); m.put(s + 0x1C8, -1); m.put(s + 0x180, 200); m.mgr = m.alloc(0x200); m.put(m.app + 0x320, m.mgr); m.log = []; quiet_music(m); m.put(m.app + 0x95C, m.alloc(0x100)); m.put(m.u32(m.app + 0x95C) + 8, 7); m.voice = 0
    m.put(m.app, table(m, {0xD8: (4, lambda x: x.log.append("sound") or 0)})); vt = table(m, {0x94: (4, 0)}); m.b = [m.alloc(0x140) for _ in range(3)]; [m.put(b, vt) for b in m.b]; m.put(s + 0x170, *m.b); m.put(s + 0x228, m.alloc(0xD8 * 200))
    note(m, 0x459C70, lambda x: (x.put(m.app + 0x970, x.arg(0)), f"line {x.arg(0)}")[1]); note(m, 0x45A8F0); note(m, 0x5E0480, lambda x: f"hand {x.arg(0)}"); note(m, 0x523CF0, "", lambda x: m.voice); note(m, 0x45A780, lambda x: (x.put(m.app + 0x970, -1), "quiet")[1]); note(m, 0x470430, "saved"); note(m, 0x433C90, "bag"); note(m, 0x49B2C0, lambda x: f"buys {x.arg(1)}"); note(m, 0x455530, "asks", 1001); note(m, 0x550990); note(m, TODAY, "", 100); return m, s
def spot(i): return (422 + 74 * i, 206) if i < 4 else (372 + 74 * (i - 4), 310)
def aim(m, x, y): m.put(m.mgr + 0x108, x, y); m.log = []; m.put(m.app + 0x970, -1); m.call(0x49A650, m.store); return m.log, m.i32(m.store + 0x1B4)
@claim("shop.md The shopkeeper's talk", "pointing: item and line; the seed slot by how many are owned; nothing in the first 120 updates, while a line waits or the trunk moves; the hand only over what can be bought", 3)
def s_lines():
    m, s = store(); line = {}; hand = {}; box = {}
    for page in range(4):
        m.put(s + 0x1B0, page)
        for i in range(8):
            x, y = spot(i); log, item = aim(m, x + 5, y + 5)
            if item < 0: continue
            line[item] = log[0]; hand[item] = log[-1]; e = [aim(m, x + dx, y + dy)[1] for dx, dy in ((0, 0), (49, 86), (-1, 0), (50, 0), (0, -1), (0, 87))]; box[tuple(v == item for v in e)] = box.get(tuple(v == item for v in e), 0) + 1
    want = {**{i: f"line {2000 + i}" for i in range(9)}, **{i: "line 2010" for i in (10, 11, 12)}}; slots = {}; m.put(s + 0x1B0, next(p for p in range(4) for i in range(8) if m.call(0x4992D0, eax=i, edx=(m.put(s + 0x1B0, p), s)[1]) == 21)); k = next(i for i in range(8) if m.call(0x4992D0, eax=i, edx=s) == 21); x, y = spot(k)
    for n in range(5): m.put(m.user + 0x240, n); slots[n] = aim(m, x, y)
    m.put(m.user + 0x240, 0); shut = {}
    for name, a, v, size in (("119 updates", 0x180, 119, 4), ("line waits", 0x1A4, 1, 1), ("talks on", 0x248, 1, 1), ("trunk moves", 0x1B8, 1, 4), ("dialog", 0x1CD, 1, 1)): old = m.read(s + a, 4); m.write(s + a, v.to_bytes(size, "little")); shut[name] = aim(m, x, y); m.write(s + a, old)
    m.put(s + 0x180, 120); shut["120 updates"] = aim(m, x, y)[1]; m.put(s + 0x180, 200); m.put(m.app + 0x970, 2011); m.log = []; m.put(m.mgr + 0x108, x, y); m.call(0x49A650, s); again = m.log
    return f"{line}; hand {hand}; corners inside, just outside {box}; slots {slots}; {shut}; the line he is saying already: {again}", all(line.get(k, v) == v for k, v in want.items()) and [v[0][0] for v in slots.values()] == [f"line {n}" for n in (2011, 2012, 2013, 2014, 2014)] and all(shut[k][1] == -1 for k in list(shut)[:5]) and shut["120 updates"] == 21 and list(box) == [(True, True, False, False, False, False)]
@claim("shop.md The shopkeeper's talk", "stays 100 updates after the pointer has left and until the voice has ended; by himself first after the wait, then 500 to 1,000, never the same twice, the fourth only after an adventure", 3)
def s_idle():
    m, s = store(); m.put(s + 0x1B0, 0); m.put(m.mgr + 0x108, *spot(0)); m.call(0x49AAD0, ecx=s); m.put(m.mgr + 0x108, 0, 0); m.log = []; n = 0
    while "quiet" not in m.log and n < 300: m.call(0x49AAD0, ecx=s); n += 1; m.voice = int(20 < n < 150)
    m2, t = store(); m2.put(t + 0x1B0, 0); m2.put(m2.mgr + 0x108, *spot(0)); m2.call(0x49AAD0, ecx=t); m2.put(m2.mgr + 0x108, 0, 0); m2.log = []; k = 0
    while "quiet" not in m2.log and k < 300: m2.call(0x49AAD0, ecx=t); k += 1
    seen = {}
    for rounds in (0, 1):
        m, s = store(1, rounds); c = {}; waits = []; twice = 0; last = None
        for _ in range(400):
            m.put(s + 0x1A0, 0); m.put(s + 0x1A8, 1); m.log = []; m.call(0x49AAD0, ecx=s); l = [x for x in m.log if x.startswith("line")][0]; c[l] = c.get(l, 0) + 1; waits.append(m.i32(s + 0x1A8)); twice += l == last; last = l
        seen[rounds] = dict(sorted(c.items())), min(waits), max(waits), twice
    return f"quiet after {k}, with a voice until update 150 after {n}; in 400 {seen}", 99 <= k <= 101 and n > 150 and all(v[1] >= 500 and v[2] <= 1000 and v[3] == 0 for v in seen.values()) and len(seen[0][0]) == 3 and len(seen[1][0]) == 4
@claim("shop.md The shopkeeper's talk", "clicked through: lines 303, 606, 2601 and 3100 open the trunk, 603 clears player 0x36c and drops the bag, 902 and 1002 give 1,000; at the end the buttons come back, the arrows from level 42", 3)
def s_next():
    out = {}
    for line, more in ((302, 1), (605, 1), (2600, 1), (3100, 1), (3100, 0), (602, 1), (901, 1), (1001, 1), (700, 1), (700, 0)):
        m, s = store(35, 0); m.put(m.user + 0x54, 50); m.put(m.user + 0x36C, 1); flag(m, s + 0x1A4, 1); m.put(m.app + 0x970, line); m.replace(0x459550, lambda x: (more and x.put(m.app + 0x970, line + 1), x.ret(more))); m.log = []; m.call(0x49BBC0, s); out[line, more] = m.log, m.i32(s + 0x1B8), byte(m, s + 0x1BC), byte(m, s + 0x1A4), m.i32(m.user + 0x36C), m.i32(m.user + 0x54), [byte(m, b + 0x65) for b in m.b]
    ends = {}
    for level, rounds, trial in ((41, 0, 0), (42, 0, 0), (1, 1, 0), (42, 0, 1)):
        m, s = store(level, rounds, trial); flag(m, s + 0x1A4, 1); m.put(m.app + 0x970, 700); note(m, 0x459550, "", 0); m.call(0x49BBC0, s); ends[level, rounds, trial] = [byte(m, b + 0x65) for b in m.b], m.i32(s + 0x1A8)
    m, s = store(); m.put(m.app + 0x970, 700); note(m, 0x459550, "next", 0); m.log = []; m.call(0x49BBC0, s); idle = m.log; flag(m, s + 0x1A4, 1); keys = {}
    for k in (32, 13, 27, 97): flag(m, s + 0x1A4, 1); m.log = []; m.call(0x49B170, k, ecx=s); keys[k] = "next" in m.log
    opens = {k[0] for k, v in out.items() if v[1] == 150}; return f"(what happens, trunk moves, is open, waits, 0x36c, money, buttons on) {out}; at the end, level, adventures, trial {ends}; nothing to click through {idle}; keys {keys}", opens == {302, 605, 2600, 3100} and out[602, 1][4] == 0 and "bag" in out[602, 1][0] and out[901, 1][5] == out[1001, 1][5] == 150 and ends[41, 0, 0][0] == [1, 0, 0] and ends[42, 0, 0][0] == [1, 1, 1] == ends[1, 1, 0][0] and keys == {32: True, 13: True, 27: False, 97: False}
@claim("shop.md Pages", "a click buys what is shown; not in the first 120 updates, while the trunk moves or he goes on talking; what is sold out or coming soon is not", 3)
def s_click():
    m, s = store(); out = {}; m.put(m.user + 0x258, 0); tries = lambda: [(m.log.clear(), m.call(0x49BE60, *spot(i), 1, ecx=s), list(m.log))[2] for i in range(8)]
    for p in range(4): m.put(s + 0x1B0, p); out[p + 1] = [(v or ["-"])[0] for v in tries()]
    m.put(s + 0x1B0, 0); shut = {}
    for name, a, v, size in (("119 updates", 0x180, 119, 4), ("talks on", 0x248, 1, 1), ("trunk moves", 0x1B8, 1, 4), ("dialog", 0x1CD, 1, 1)): old = m.read(s + a, 4); m.write(s + a, v.to_bytes(size, "little")); shut[name] = sum(map(len, tries())); m.write(s + a, old)
    turn = {}
    for level, rounds in ((42, 0), (45, 0), (1, 1)):
        m, s = store(level, rounds); r = []
        for number in (102, 102, 102, 102, 101, 101): r.append(page(m, s, number))
        turn[level, rounds] = r
    return f"{out}; {shut}; pages by on, on, on, on, back, back {turn}", not any(shut.values()) and out[1][0] == "buys 21" and out[4][2] == out[4][5] == "-" and turn[1, 1] == [1, 2, 3, 0, 3, 2] and turn[42, 0] == [1, 0, 1, 0, 1, 0]
def page(m, s, number): m.log = []; m.call(0x49B050, number, ecx=s + 0xA0); return m.i32(s + 0x1B0)

# Screens
@claim("screens.md After a won level", "what the player's record gets, and whether the award screen comes", 5, True)
def w_after():
    out = {}
    for name, mode, level, rounds, won, count, goal in (("level 9", 0, 9, 0, 0, 0, 0), ("level 34", 0, 34, 0, 0, 0, 0), ("level 34 later", 0, 34, 1, 0, 0, 0), ("level 50", 0, 50, 0, 0, 0, 0), ("level 50 later", 0, 50, 1, 0, 0, 0), ("survival, rounds left", 1, 9, 1, 0, 3, 0), *((f"survival, {n} trophies", 1, 9, 1, 0, n, 1) for n in (7, 8, 9, 10)), ("survival, won before", 1, 9, 1, 1, 3, 1), ("survival, first adventure", 1, 9, 0, 0, 3, 1), ("mini-game", 18, 9, 1, 0, 17, 1), ("mini-game, 18 trophies", 18, 9, 1, 0, 18, 1), ("mini-game, first adventure", 18, 9, 0, 0, 3, 1), ("mini-game again", 18, 9, 1, 1, 3, 1), ("vases", 51, 9, 1, 0, 1, 1), ("vases again", 51, 9, 1, 1, 1, 1), ("zombie puzzle", 61, 9, 1, 0, 1, 1), ("mode 52, first adventure", 52, 9, 0, 0, 1, 1), ("mode 53, first adventure", 53, 9, 0, 0, 1, 1), ("mode 63, first adventure", 63, 9, 0, 0, 1, 1), ("mode 53 later", 53, 9, 1, 0, 1, 1)):
        m = world(9, mode, 0); m.put(m.user + 0x50, level); m.put(m.user + 0x58, rounds); m.put(m.board + 0x5568, level); m.put(m.app + 0x868, m.board); m.log = []; note(m, 0x459940, "", won); note(m, 0x45B460, "", count); note(m, 0x416E10, "", goal); note(m, 0x416820, "record"); note(m, 0x470430, "saved"); mark = (0x354, 0x358, 0x35C, 0x360, 0x368, 0x36C); [m.put(m.user + a, 0) for a in mark]; before = m.i32(m.user + 0x58 + 4 * mode)
        r = m.call(0x4573E0, eax=m.app) & 255; out[name] = r, [hex(a)[2:] for a in mark if m.i32(m.user + a)], m.i32(m.user + 0x50), m.i32(m.user + 0x58 + 4 * mode) - before, m.log
    return f"(award screen, marks set, level, wins or adventures added) {out}", [k for k, v in out.items() if v[1] == ["360"]] == ["survival, 7 trophies", "survival, 10 trophies"] and [k for k, v in out.items() if v[1] == ["354"]] == ["mini-game"] and out["level 34"][1] == ["36c"] and out["level 50"][1] == ["368"] and out["mode 53, first adventure"][0] == out["mode 63, first adventure"][0] == 0
@claim("screens.md What opens when", "modes 11 to 15: 10 trophies of survival; the trial shuts all but the first of each list", 3, True)
def w_locks():
    from unlocks import MODES
    m = world(); scr = m.alloc(0x1FC); m.put(scr + 0x1D8, m.app); out = {}
    def shut(rounds, wins=(), trial=0): m.put(m.user + 0x58, rounds); flag(m, m.app + 0x9E4, trial); [m.put(m.user + 0x58 + 4 * k, 0) for k in range(1, 73)]; [m.put(m.user + 0x58 + 4 * k, 10 if 6 <= k <= 10 else 5 if k <= 5 else 1) for k in wins]; return {x[0]: v for i, x in enumerate(MODES) if (v := m.call(0x4325E0, limit=200000, eax=i, edi=scr) & 0xFFFFFFFF)}
    group = lambda d: "; ".join(f"{a}: {runs(sorted(k for k in d if d[k] == a))}" for a in sorted(set(d.values())))
    for name, a in (("first adventure", (0,)), ("first adventure, 3 of all won", (0, (1, 2, 3, 16, 17, 18, 51, 52, 53, 61, 62, 63))), ("later", (1,)), ("later, 7 survival trophies", (1, range(1, 8))), ("8", (1, range(1, 9))), ("9", (1, range(1, 10))), ("10", (1, range(1, 11))), ("trial", (0, (), 1)), ("trial, later", (1, (), 1)), ("trial, 3 won", (0, (1, 2, 3, 16, 17, 18, 51, 52, 53, 61, 62, 63), 1))): out[name] = group(shut(*a))
    m.put(scr + 0x1E4, 1); flag(m, scr + 0x1E4, 1); out["screen 0x1e4 set"] = group(shut(0)); m.put(m.app + 0x918, 71); flag(m, scr + 0x1E4, 0)
    for state in (2, 3): m.put(m.app + 0x91C, state); out[f"mode 71, state {state}"] = group(shut(0))
    return f"answer: modes {out}", "11-15" in out["9"] and "11-15" not in out["10"] and out["screen 0x1e4 set"] == ""

LESSON, NEWDAY = 0x530DB0, 0x52D400
def menu(level=30, rounds=0):
    """The main menu's object with stand-ins for its buttons and for the screens it opens."""
    m = world(9); m.put(m.user + 0x50, level); m.put(m.user + 0x58, rounds); s = m.menu = m.alloc(0x200); m.put(s, table(m, {0xA4: (8, 0), 0x44: (0, 0)})); m.put(s + 0xA4, m.app); quiet_music(m); m.answer = 1001; m.open = 0
    m.put(m.app, table(m, {0xD8: (4, lambda x: x.log.append("sound") or 0), 0x12C: (8, 0), 0x124: (4, lambda x: m.open), 0x134: (4, lambda x: x.log.append(f"closes {x.arg(0)}") or 1), 0x120: (24, lambda x: x.log.append(f"dialog {x.arg(0)}") or 0), 0x16C: (0, 0)})); vt = table(m, {0x94: (4, 0), 0x88: (8, 0)}); m.sc = m.alloc(0x300); m.put(m.sc, table(m, {0x12C: (4, 0)}))
    for a in range(0xA8, 0xE4, 4): b = m.alloc(0x140); m.put(b, vt); m.put(s + a, b)
    for a, n in ((0x454720, "menu off"), (0x453FF0, "board off"), (0x4545E0, "new level"), (0x454630, "menu"), (0x454E10, "options"), (0x4558F0, "players"), (0x454F70, "terms"), (0x4583F0, "asks to quit"), (0x451A90, "to the picture maker"), (0x451AE0, "slides 114"), (0x451B20, "back"), (0x451A60, "slides"), (0x454830, "award off"), (0x454A40, "list off"), (0x454BF0, "leaves"), (0x51D940, "lesson")): a in KNOWN(m) and note(m, a, n)
    for a, n in ((0x454A80, "shop"), (0x454EC0, "almanac")): note(m, a, n, m.sc)
    note(m, 0x454970, lambda x: f"list {x.arg(0)}"); note(m, 0x454760, lambda x: f"award {x.arg(0)}"); note(m, 0x4541D0, lambda x: f"mode {x.arg(0)}{' anew' if not x.arg(1) & 255 else ''}"); note(m, 0x455530, "asks", lambda x: m.answer); return m, s
def KNOWN(m): from calls import ROWS; return ROWS
@claim("screens.md How the screens follow each other", "what each button of the main menu does; the three lists only say so while they are closed; none works while the menu slides to the picture maker", 3)
def w_menu():
    out = {}; shut = {}
    def go(n, before=lambda m, s: None, **k): m, s = menu(**k); note(m, LESSON, "lesson"); before(m, s); m.call(0x450EE0, n, ecx=s + 0xA0); return m.log
    out = {n: go(n) for n in range(101, 115)}
    for n, a in ((101, 0xEC), (102, 0xED), (110, 0xEE)): shut[n] = go(n, lambda m, s: flag(m, s + a, 1))
    more = {"101 while it slides": go(101, lambda m, s: m.put(s + 0x154, 5)), "107, on to the tree": go(107, lambda m, s: flag(m, m.sc + 0x245, 1)), "109 at 45 without a plant": go(109, level=45), "109 with one": go(109, lambda m, s: m.put(m.user + 0x37C, 1), level=45), "111 after the terms": go(111, lambda m, s: flag(m, m.user + 0x381, 1))}
    return f"{out}; closed {shut}; {more}", out[101][-1] == "list 1" and out[102][-1] == "list 3" and out[110][-1] == "list 0" and all(v == ["asks"] for v in shut.values()) and more["101 while it slides"] == [] and "mode 50" in " ".join(more["107, on to the tree"]) and more["109 at 45 without a plant"][-1] == "lesson" and "lesson" not in more["109 with one"]
@claim("screens.md How the screens follow each other", "the lists are closed until their mark is set, open after the adventure; in the trial 1 only", 2)
def w_marks():
    out = {}
    for name, level, rounds, marks, trial in (("nothing", 30, 0, (), 0), ("0x34c", 30, 0, (0x34C,), 0), ("0x350", 30, 0, (0x350,), 0), ("0x364", 30, 0, (0x364,), 0), ("adventure finished", 30, 1, (), 0), ("trial, all marks", 30, 0, (0x34C, 0x350, 0x364), 1), ("trial, finished", 30, 1, (), 1), ("level 1", 1, 0, (), 0)):
        m, s = menu(level, rounds); [m.put(m.user + a, 0) for a in (0x34C, 0x350, 0x364)]; [m.put(m.user + a, 1) for a in marks]; flag(m, m.app + 0x9E4, trial); note(m, 0x44E6F0); note(m, 0x44EB50, "leaves"); note(m, 0x44EED0); m.put(s + 0x140, 1); m.call(0x44EB90, 0, ecx=s); out[name] = [n for n, a in ((101, 0xEC), (102, 0xED), (110, 0xEE)) if not byte(m, s + a)], bool(byte(m, s + 0xEF)), byte(m, s + 0x150)
    return f"(open lists, stone says start, trophy) {out}", [v[0] for v in out.values()] == [[], [101], [102], [110], [101, 102, 110], [101], [101], []] and [k for k, v in out.items() if v[1]] == ["level 1"] and [k for k, v in out.items() if v[2]] == ["adventure finished"]
@claim("screens.md How the screens follow each other", "adventure: 450 updates, then the tutorial mode, the shop at 35, the garden at 45, else the level; the trial from level 25 asks first", 3)
def w_adventure():
    out = {}
    def go(level, rounds=0, saved=0, before=lambda m, s: None):
        m, s = menu(level, rounds); note(m, 0x454370, "", saved); note(m, LESSON, "lesson"); note(m, 0x49C0E0, lambda x: f"line {x.arg(0)}"); [note(m, a) for a in (0x44F780, 0x51D9A0) if a in KNOWN(m)]; note(m, NEWDAY); m.put(s + 0x144, level); before(m, s); flag(m, s + 0xE4, 1); n = 0; m.put(s + 0x140, 9); animated(m, s)
        while not any(x.split()[0] in ("mode", "shop", "lesson") for x in m.log) and n < 600: n += 1; tick(m, s)
        return n, [x for x in m.log if x not in ("sound",)]
    out = {"level 1, new": go(1), "level 1, saved": go(1, 0, 1), "level 1 again": go(1, 1), "level 34": go(34), "level 35": go(35), "level 35, mark 0x36c": go(35, 0, 0, lambda m, s: m.put(m.user + 0x36C, 1)), "level 35 again": go(35, 1, 0, lambda m, s: m.put(m.user + 0x36C, 1)), "level 45": go(45), "level 45 with a plant": go(45, 0, 0, lambda m, s: m.put(m.user + 0x37C, 1)), "level 45 again": go(45, 1)}
    last = {k: v[1][-1] for k, v in out.items()}; return f"{out}", all(v[0] == 451 for v in out.values()) and last["level 1, new"] == "mode 72 anew" and last["level 1, saved"] == last["level 1 again"] == last["level 35"] == last["level 45 again"] == "mode 0" and "shop" in out["level 35, mark 0x36c"][1] and last["level 45"] == "lesson"
ANIMATION = (0x479B20, 0x47AFA0, 0x479EE0, 0x47BA80, 0x47B250, 0x47B390, 0x47BC70, 0x450360, 0x525AF0, 0x54F810, 0x550990, 0x47B660, 0x479A60)
def animated(m, s):
    """Eight empty animations for the menu's places, so that its update runs through."""
    a, t = m.alloc(0xA0 * 8), m.alloc(0x400); [m.put(a + 0xA0 * i + 0xC, t + 0x300) or m.put(a + 0xA0 * i + 0x58, t) for i in range(8)]; m.put(m.u32(m.app + 0x940) + 8, m.alloc(0x20)); m.put(m.u32(m.u32(m.app + 0x940) + 8), a); [note(m, f) for f in ANIMATION]; return a
def tick(m, s):
    try: m.call(0x44F950, ecx=s)
    except RuntimeError as e: (any(x.split()[0] in ("mode", "shop", "lesson") for x in m.log)) or m.log.append("lesson " + str(e)[:100])
@claim("screens.md After a won level", "a lost level: back by the kind of the mode, or again", 2)
def w_lost():
    out = {}
    for mode in (0, 1, 15, 16, 50, 51, 60, 61, 70, 71):
        for n in (1, 1000, 7): m, s = menu(); d = m.alloc(0x200); m.put(d + 0x16C, m.app); m.put(m.app + 0x918, mode); m.call(0x45E0A0, n, ecx=d + 0xA0); out[mode, n] = [x for x in m.log if x != "board off"]
    return f"(mode, button) { {k: v for k, v in out.items() if k[1] != 7} }", all(out[k, 1][-1] == v for k, v in {0: "menu", 1: "list 0", 15: "list 0", 16: "list 1", 50: "list 1", 51: "list 3", 60: "list 3", 61: "list 3", 70: "list 3", 71: "list 1"}.items()) and all("new level" in v for k, v in out.items() if k[1] == 1000) and not any(v for k, v in out.items() if k[1] == 7)

APPLY, SELECT, RENAME, DELETE, FIELD, RESTART, FACE, READ, JUMP, SAVE, SUN, CLOUD, LOOP, ERASE, SAVED, TRANSLATE, PART = 0x456700, 0x4559A0, 0x456330, 0x456010, 0x456560, 0x4565A0, 0x4550E0, 0x455120, 0x433990, 0x40C110, 0x41F4D0, 0x455160, 0x545250, 0x5D3FC0, 0x45C970, 0x527D50, 0x405A10
# Dialogs
def answers(m):
    """The application's answers: every function they lead to only notes its name."""
    for a, n in ((APPLY, "options taken over"), (SELECT, ""), (RENAME, ""), (DELETE, ""), (FIELD, "cursor back"), (RESTART, "restart"), (FACE, "face deleted"), (READ, "read"), (SAVE, "saved"), (SUN, "sun"), (CLOUD, "to the cloud"), (0x455B30, "")): n and note(m, a, n)
    note(m, JUMP, "jump", 1)
    note(m, DELETE, lambda x: f"deleted {x.arg(1) & 255}"); note(m, 0x460E10)
    for a, n in ((SELECT, "player chosen"), (RENAME, "renamed"), (0x455B30, "new player")): note(m, a, lambda x, n=n: f"{n} {x.arg(0) & 255}")
@claim("dialogs.md Numbers", "what an answer that arrives at 0x458590 sets off, by number, yes and no", 2)
def d_answers():
    out = {}; m, s = menu(); answers(m); m.put(m.app, table(m, {0x134: (4, lambda x: x.log.append(f"closes {x.arg(0)}") or 1), 0x124: (4, lambda x: m.open), 0xA8: (0, lambda x: x.log.append("ends the program") or 0), 0xD8: (4, 0), 0x120: (24, 0), 0x12C: (8, 0)}));
    m.import_(0x6D53D4, lambda x: (x.log.append("window told to close"), x.ret(1, 16)))
    for no in (0, 1):
        for n in (*range(0, 58), 20008 if not no else 10008):
            m.log = []; m.open = 1; m.put(m.app + 0x9A8, 0); flag(m, m.app + 0xA14, 0); m.call(0x458590, 1000 * (2 + no) + n, ecx=m.app); v = tuple(m.log) + ((f"0x9a8 = {m.i32(m.app + 0x9A8)}",) if m.i32(m.app + 0x9A8) else ()) + (("0xa14 set",) if byte(m, m.app + 0xA14) else ())
            v != (f"closes {n}",) and out.setdefault(n, {}).__setitem__("no" if no else "yes", v)
    return f"those that do more than close themselves: {out}", out[13]["yes"] == ("closes 13", "window told to close") and out[22]["yes"][0] == "closes 22" and "0x9a8 = 4" in out[22]["yes"] and "saved" in out[22]["yes"] and out[20]["yes"] == ("closes 20", "sun") and out[5]["no"] == ("closes 5", "ends the program") and "0xa14 set" in out[56]["no"] and "0x9a8 = 6" in out[35]["yes"] and out[0]["yes"] == ("closes 0", "menu")
@claim("dialogs.md A saved level", "go on: the file goes unless the countdown is at 1, the zombies' loops start, rain in the storms; anew: asks; cancel: menu or list of the mode", 2)
def d_saved():
    out = {}
    def go(n, mode=0, level=9, count=0, round=0, off=0):
        m, s = menu(level); m.put(m.app + 0x918, mode); m.put(m.app + 0x868, m.board); d = m.alloc(0x200); m.put(d + 0x16C, m.app); m.put(d + 0x158, 37); m.put(m.board + 0x561C, count); m.put(m.board + 0x5568, level); m.put(m.challenge + 0x6C, round); flag(m, m.app + 0x9E5, off); z = [m.add_zombie(0, 2), m.add_zombie(4, 1)]; flag(m, z[0] + 0x104, 1); note(m, LOOP, "loop"); note(m, ERASE, "file erased"); note(m, SAVED); note(m, 0x5237C0, lambda x: f"sound {x.eax}")
        for a in (0x405F00, 0x401AE0, 0x69FD0A, TRANSLATE, PART): note(m, a, pop=0 if a == 0x69FD0A else None)
        box = m.alloc(0x200); m.put(box + 0x17C, m.alloc(0x200), m.alloc(0x200)); m.put(m.u32(m.app) + 0x120, 0); m.put(m.app, table(m, {0x120: (24, lambda x: x.log.append(f"dialog {x.arg(0)}") or box), 0x134: (4, lambda x: x.log.append(f"closes {x.arg(0)}") or 1)})); m.log = []; m.call(0x437460, n, ecx=d + 0xA0)
        return m.log, *((m.i32(m.challenge + 0x6C), m.i32(m.board + 0x561C)) if round else ())
    out = {"go on": go(0), "countdown 1": go(0, count=1), "level 40": go(0, level=40), "mode 19": go(0, 19), "mode 47": go(0, 47), "level 40, sound off": go(0, level=40, off=1), "level 35, one round, 100": go(0, 0, 35, 100, 1), "level 35, one round, 99": go(0, 0, 35, 99, 1), "level 35, two rounds, 100": go(0, 0, 35, 100, 2), "mode 51, one round, 100": go(0, 51, 35, 100, 1), "anew": go(1), "anew, mode 20": go(1, 20), **{f"cancel, mode {n}": go(1000, n) for n in (0, 1, 15, 16, 51, 61)}}
    ends = {k: v[0][-1] for k, v in out.items() if k.startswith("cancel")}; return f"{out}", "file erased" in out["go on"][0] and "file erased" not in out["countdown 1"][0] and all("sound 49" in out[k][0] for k in ("level 40", "mode 19", "mode 47")) and "sound 49" not in out["go on"][0] + out["level 40, sound off"][0] and out["level 35, one round, 100"][1:] == (0, 500) and out["level 35, one round, 99"][1:] == (1, 99) and out["mode 51, one round, 100"][1:] == (1, 100) and "dialog 39" in out["anew"][0] and list(ends.values()) == ["menu", "list 0", "list 0", "list 1", "list 3", "list 3"]
def original(m, address):
    """Give a function that the emulated level replaces its own code back."""
    from survey import IMG, offset
    m.write(address, IMG[offset(address):offset(address) + 5]); m.u.ctl_flush_tb()
@claim("dialogs.md Buttons", "over, and pressed while the mouse button is down, also when it went down beside it; nothing while a dialog is open that the button does not belong to", 1)
def d_button():
    m = world(); original(m, 0x44C830); m.log = []; m.open = 0; b = m.alloc(0x140); g = m.alloc(0x200); own = m.alloc(0x100); m.put(m.app + 0x320, g); m.put(m.app, table(m, {0x13C: (0, lambda x: m.open)})); m.put(b + 8, m.app, 0, 100, 50, 80, 30); out = {}
    def go(x, y, down): m.put(g + 0x108, x, y, down); m.call(0x44C830, esi=b); return byte(m, b + 0x20), byte(m, b + 0x21)
    out["over"] = go(100, 50, 0), go(179, 79, 0); out["beside"] = go(180, 50, 0), go(99, 50, 0), go(100, 49, 0), go(100, 80, 0); out["pressed on it"] = go(120, 60, 0), go(120, 60, 1), go(300, 60, 1), go(120, 60, 1); out["let go"] = go(120, 60, 0); out["pressed beside, moved on it"] = go(300, 60, 0), go(300, 60, 1), go(120, 60, 1); go(300, 60, 0); go(120, 60, 0)
    m.open = 1; out["dialog open, no focus"] = go(120, 60, 1); m.put(g + 0xA0, own); out["dialog open"] = go(120, 60, 1); m.put(b + 0xC, own); out["the button's own dialog"] = go(120, 60, 0), go(120, 60, 1); return f"(over, pressed) {out}", out["over"] == ((1, 0), (1, 0)) and out["beside"] == ((0, 0),) * 4 and out["dialog open"] == (0, 0) and out["the button's own dialog"] == ((1, 0), (1, 1)) and out["pressed on it"][1:] == ((1, 1), (0, 1), (1, 1))

WHERE = {0x463D20: lambda x: x.arg(pops(0x463D20) // 4 - 1)}
COLOUR, NUMBER_OF, DIALOG, SETCOLOR, GETINT, TRIM, PICKED, NEW, KEEP, BYNAME, FIRST, REMOVE, ROWGONE, TONAME, COMPARE = 0x567D90, 0x521AF0, 0x55AC00, 0x55B690, 0x5DDF20, 0x463D20, 0x52B650, 0x473040, 0x472800, 0x472E20, 0x471D30, 0x472B00, 0x52B6B0, 0x472B50, 0x43C890
def texts(m):
    for a in (0x405F00, 0x401AE0, 0x405DD0, TRANSLATE, PART, COLOUR, NUMBER_OF): note(m, a)
    note(m, 0x69FD0A, pop=0)
@claim("dialogs.md Options", "which buttons are missing, by where it was opened, mode, level and state", 2)
def d_options():
    def go(menu_=0, mode=0, level=20, rounds=0, state=3, more=0, trial=0):
        m = world(9, mode); m.put(m.app + 0x918, mode); m.put(m.app + 0x868, m.board); m.put(m.app + 0x91C, state); m.put(m.user + 0x50, level); m.put(m.user + 0x58, rounds); m.put(m.challenge + 0x6C, more); flag(m, m.app + 0x9E4, trial); d = m.alloc(0x400); m.log = []; hidden = []; texts(m); vt = table(m, {0x7C: (4, lambda x: hidden.append(x.ecx) or 0), 0x88: (8, 0), 0x118: (8, 0), 0x11C: (4, 0)})
        def make(x): b = m.alloc(0x200); m.put(b, vt); return b
        note(m, DIALOG); note(m, SETCOLOR); [note(m, a, "", make) for a in (0x44CB30, 0x44D130, 0x551420, 0x45C8F0)]; note(m, 0x69FD92, "", lambda x: m.alloc(0x200), 0); note(m, 0x44CA60, lambda x: "text"); m.put(0x72ED50, m.alloc(0x100)); m.put(m.u32(0x72ED50), table(m, {0x40: (8, 0)})); m.put(m.app, table(m, {0xE0: (0, 0), 0xE4: (0, 0)})); m.put(0x731CDC, m.app); m.replace(GETINT, lambda x: x.ret(0, pops(GETINT)))
        m.call(0x462290, d, m.app, menu_); return [n for n, a in (("almanac", 0x188), ("menu", 0x18C), ("restart", 0x190)) if m.u32(d + a) not in hidden], len([x for x in m.log if x == "text"])
    out = {"playing": go(), "playing, level 14": go(level=14), "level 1 again": go(level=1, rounds=1), "before play": go(state=2), "survival, before play": go(0, 1, state=2), "survival, before a later round": go(0, 1, state=2, more=1), "mode 16, before play": go(0, 16, state=2, more=1), **{f"mode {n}": go(0, n) for n in (42, 43, 50)}, "from the menu": go(1), "from the menu, finished": go(1, rounds=1), "from the menu, finished, trial": go(1, rounds=1, trial=1)}
    has = {k: v[0] for k, v in out.items()}; return f"there: {has}", has["playing"] == ["almanac", "menu", "restart"] == has["level 1 again"] and has["playing, level 14"] == ["menu", "restart"] and has["before play"] == ["menu"] == has["survival, before play"] == has["mode 16, before play"] and has["survival, before a later round"] == ["menu", "restart"] and has["mode 42"] == ["almanac", "menu"] and has["mode 43"] == has["mode 50"] == ["menu"] == has["from the menu, finished"] and has["from the menu"] == [] == has["from the menu, finished, trial"]
@claim("dialogs.md Players", "new: empty, in use, or taken; no way out without a player; rename: an empty name does nothing; delete: the next chosen one, else the first, else a new one", 2)
def d_users():
    out = {}
    def go(what, name="x", have=1, yes=1, taken=0, open_=1, same=1, left=1):
        m, s = menu(); u = m.u32(m.app + 0x94C); m.put(m.app + 0x94C, u if have else 0); m.put(m.app + 0x870, m.menu); d = m.alloc(0x300); f = m.alloc(0x200); m.put(f, table(m, {0x128: (8, 0)})); m.put(d + 0x194, f); texts(m); m.put(m.app, table(m, {0x124: (4, lambda x: d if open_ else 0), 0x134: (4, lambda x: x.log.append(f"closes {x.arg(0)}") or 1), 0x120: (24, lambda x: x.log.append(f"dialog {x.arg(0)}") or 0)})); mgr = m.alloc(0x100); m.put(mgr, table(m, {0x28: (0, 0), 0x20: (4, 0)})); m.put(m.app + 0x320, mgr)
        def text(x, at): x.write(at, bytes(0x1C)); x.put(at + 0x18, 15); x.put(at + 0x14, len(name)); x.write(at + 4, name.encode()); return at
        m.replace(TRIM, lambda x: x.ret(text(x, WHERE[TRIM](x)), pops(TRIM))); m.replace(PICKED, lambda x: x.ret(text(x, x.esi), pops(PICKED)))
        note(m, NEW, "", 0 if taken else 12345); note(m, KEEP, "list saved"); note(m, 0x470430, "saved"); note(m, 0x44EB90, "menu again"); note(m, 0x455A80, "asks for a new one"); note(m, BYNAME, "", lambda x: {2: 777}.get(left, 0) if what == "delete" else u); note(m, FIRST, "", 888 if left else 0); note(m, REMOVE, "removed", 1); note(m, ROWGONE); note(m, TONAME, "", 0 if taken else 1); note(m, COMPARE, "", 0 if same else 1)
        m.log = []; what == "new" and m.call(0x455B30, yes, ecx=m.app); what == "rename" and m.call(0x456330, yes, edi=m.app); what == "delete" and m.call(0x456010, m.app, yes); return m.log, {u: "as before", 0: "none"}.get(m.u32(m.app + 0x94C), m.u32(m.app + 0x94C))
    out = {"new": go("new"), "new, empty": go("new", ""), "new, taken": go("new", taken=1), "new, no": go("new", yes=0), "new, no, no player": go("new", yes=0, have=0), "new, empty, no player": go("new", "", have=0), "rename": go("rename"), "rename, empty": go("rename", ""), "rename, taken": go("rename", taken=1), "rename, no": go("rename", yes=0), "delete, no": go("delete", yes=0), "delete another": go("delete", same=0), "delete the present, a next one": go("delete", left=2), "no next one": go("delete"), "nobody left": go("delete", left=0)}
    return f"{out}", "dialog 33" in out["new, empty"][0] and "dialog 33" in out["new, taken"][0] and out["new"][1] == 12345 and out["new, no"][0] == ["closes 30"] and out["new, no, no player"][0] == ["dialog 33"] == out["new, empty, no player"][0] and out["rename, empty"][0] == [] and out["rename, taken"][0] == ["dialog 34"] and "removed" not in out["delete, no"][0] and out["delete another"][1] == "as before" and out["delete the present, a next one"][1] == 777 and out["no next one"][1] == 888 and out["nobody left"][1] == "none" and "asks for a new one" in out["nobody left"][0]

GROUP, ATTACH, HANG, CLEARHAND, SETPIC, ONTO, SETPART = 0x458E80, 0x407050, 0x4070E0, 0x459CE0, 0x47B510, 0x47AFF0, 0x47B300
def dave(mode=9, state=3):
    """Dave's figure with an empty animation; moves, sounds and what he holds are noted, texts are ours."""
    m = world(9, mode); m.put(m.app + 0x918, mode); t = m.fig = m.alloc(0xA0 * 2); tracks = m.alloc(0x800); names = m.alloc(0x40); label = m.alloc(32); m.write(label, b"Dave_mouths\0"); m.put(names, label); lst = m.alloc(8); m.put(lst, names, 1)
    for i in range(2): m.put(t + 0xA0 * i + 0x58, tracks); m.put(t + 0xA0 * i + 0xC, lst); m.put(t + 0xA0 * i + 0x9C, (1 << 16) + i)
    m.tracks = tracks; box = m.alloc(0x20); m.put(box, t, 0, 2, 0); m.put(m.u32(m.app + 0x940) + 8, box); m.put(m.app + 0x960, (1 << 16)); m.put(m.app + 0x964, state); m.put(m.app + 0x978, *[0] * 6); m.put(m.app + 0x974 + 0x18, 15); m.log = []; say = lambda m, a: m.read(a, 24).split(b"\0")[0].decode()
    for a in (0x47B390, 0x47AFA0, 0x479B20, 0x47BA80): note(m, a)
    original(m, 0x459DB0); note(m, 0x47B250, lambda x: say(x, x.edx)); note(m, 0x47BC70, lambda x: say(x, x.arg(0))); note(m, 0x5237C0, lambda x: f"sound {x.eax}"); note(m, GROUP, lambda x: f"sound {x.esi}"); arm = m.alloc(0x200); note(m, 0x459460, lambda x: f"holds {x.ebx}", arm); note(m, ATTACH, "", arm); note(m, HANG, "", arm); note(m, CLEARHAND, "hand empty"); note(m, 0x459D60, "quiet"); note(m, 0x523A20, ""); note(m, SETPIC, lambda x: "picture"); note(m, ONTO); note(m, SETPART); return m
def text_at(m, words): a = m.alloc(0x40); b = m.alloc(len(words) + 1); m.write(b, words.encode()); m.put(a + 4, b); m.put(a + 0x14, len(words), max(15, len(words) + 16)); len(words) < 16 and m.write(a + 4, (words + "\0").encode()); len(words) < 16 and m.put(a + 0x18, 15); return a
@claim("intro.md Dave", "words in braces and the length of the line choose movement, sound and what he holds; below 23 letters short, below 52 middle, else long", 3)
def v_talk():
    out = {}; good = True
    def go(words, state=3, off=0): m = dave(9, state); flag(m, m.app + 0x9E5, off); m.log = []; m.call(0x459DB0, m.app, text_at(m, words)); return [x for x in m.log if x != "quiet"], m.i32(m.app + 0x964)
    size = {n: go("a" * n) for n in (1, 22, 23, 51, 52, 90)}; braces = go("{SHAKES}" + "a" * 22)
    out = {w: go("{" + w + "}" + "a" * 60) for w in ("HANDING", "SHAKE", "SCREAM", "SCREAM2", "SHOW_WALLNUT", "SHOW_HAMMER", "SHOW_FERTILIZER", "SHOW_TREE_FOOD", "SHOW_MONEYBAG", "NO_SOUND")}; both = {w: go("{HANDING}{" + w + "}" + "a" * 60) for w in ("SHORT_SOUND", "SCREAM", "NO_SOUND")}; no = {w: go("{NO_SOUND}{" + w + "}aa") for w in ("SHAKE", "SCREAM", "SHOW_WALLNUT", "SHOW_MONEYBAG")}
    held = go("a" * 9, 6), go("{HANDING}" + "a" * 9, 6); off = {w: go("{" + w + "}aa", 3, 1)[0] for w in ("SHAKE", "SCREAM", "HANDING", "SHOW_WALLNUT")}
    return f"by letters {size}; braces do not count {braces}; {out}; with the first {both}; silent {no}; held something before {held}; sound switched off {off}", [size[n][0][-1] for n in (1, 22, 23, 51, 52, 90)] == ["sound 95"] * 2 + ["sound 96"] * 2 + ["sound 97"] * 2 and braces[0][-1] == "sound 95" and held[0][0][0] == "hand empty" and "hand empty" not in held[1][0]
@claim("intro.md Dave", "states: comes in, talks, hands over, leaves; he blinks after 400 to 800 updates standing or talking", 1)
def v_update():
    out = {}; waits = []; m = dave(); m.replace(0x459B10, lambda x: (x.log.append("gone"), x.ret()))
    for state in range(1, 7):
        for done in (0, 1): m.put(m.app + 0x964, state); m.put(m.app + 0x968, 5000); m.put(m.fig + 0x5C, done); m.log = []; m.call(0x45A8F0, edi=m.app); out[state, done] = m.log, m.i32(m.app + 0x964)
    m.put(m.fig + 0x5C, 0)
    for state in range(1, 7):
        for _ in range(30): m.put(m.app + 0x964, state); m.put(m.app + 0x968, 1); m.log = []; m.call(0x45A8F0, edi=m.app); state > 2 and waits.append(m.i32(m.app + 0x968))
        out[state, "blink"] = "holds 95" in m.log
    return f"(state, movement over): done, state after {out}; next blink {min(waits)} to {max(waits)}", [out[s, 1][1] for s in range(1, 7)] == [3, 2, 3, 3, 6, 6] and [out[s, "blink"] for s in range(1, 7)] == [False, False, True, True, True, True] and "gone" in out[2, 1][0] and 400 <= min(waits) and max(waits) <= 800

REANIM, INIT, ENSURE, FORMAT, EXISTS, BOARD, LOAD, CONTINUE, ALMANAC = 0x47C750, 0x479A60, 0x47B660, 0x607010, 0x5D3EC0, 0x454260, 0x40C2C0, 0x455040, 0x454EC0
@claim("screens.md How the screens follow each other", "adventure in the trial once it is finished or at level 25: a question; yes starts again at level 24 and drops the saved level", 1, True)
def g_adventure():
    def go(level, rounds, trial, answer=1000):
        m, s = menu(level, rounds); flag(m, m.app + 0x9E4, trial); m.put(s + 0x144, level); m.answer = answer; texts(m); [note(m, a) for a in (SAVED, REANIM, INIT, ENSURE)]; r = m.alloc(0xA0); empty = m.alloc(16); m.put(r + 0xC, empty); note(m, REANIM, "", r); note(m, ERASE, "file gone"); note(m, 0x5237C0); m.replace(0x455530, lambda x: (x.log.append(f"asks {x.arg(1)}"), x.ret(m.answer, pops(0x455530)))); m.log = []; m.call(0x450B90, s); return [x for x in m.log if x != "sound"], m.i32(m.user + 0x50), m.i32(m.user + 0x58), m.u32(s + 0xE4) & 255
    out = {"bought, level 25": go(25, 0, 0), "trial, 24": go(24, 0, 1), "trial, 25, yes": go(25, 0, 1), "trial, 25, no": go(25, 0, 1, 1001), "trial, later adventure": go(3, 1, 1)}
    return f"(done, level, adventures finished, starts) {out}", True
@claim("screens.md How the screens follow each other", "a level that was left: the saved file is read, then erased when it came from the cloud; damaged: the board goes and the level starts anew", 1, True)
def g_load():
    def go(file=1, good=1): m, s = menu(); texts(m); note(m, SAVED); note(m, FORMAT); note(m, EXISTS, "", file); note(m, BOARD, "board"); m.replace(LOAD, lambda x: (x.log.append("read"), x.ret(good, pops(LOAD)))); note(m, ERASE, "file gone"); note(m, CONTINUE, "asks to go on"); m.log = []; r = yes(m.call(0x454400, m.app)); return m.log, r
    out = {"no file": go(0), "file": go(), "damaged": go(good=0)}; return f"(done, result) {out}", "asks to go on" in out["file"][0] and not out["no file"][1] and not out["damaged"][1]
@claim("dialogs.md Options", "the buttons: almanac, menu (the game's end in the menu's own), restart asks by the kind of the mode and starts it again", 2)
def g_options():
    def go(n, mode=0, state=3, from_menu=0, board=1, answer=1000, rounds=0):
        m, s = menu(); d = m.alloc(0x300); L = d + 0xA0; m.put(m.app + 0x918, mode); m.put(m.app + 0x91C, state); m.put(m.app + 0x868, m.board if board else 0); m.put(m.challenge + 0x6C, rounds); m.put(L + 0xD4, m.app); flag(m, L + 0xF8, from_menu); box = m.alloc(0x300); m.put(box, table(m, {0x12C: (4, answer)})); m.put(box + 0x17C, m.alloc(0x200), m.alloc(0x200)); words = []
        m.replace(0x405DD0, lambda x: (words.append(string_at(x, x.arg(0))), x.ret(0, pops(0x405DD0)))); [note(m, a) for a in (0x405F00, 0x401AE0, TRANSLATE, PART, 0x55CAE0)]; note(m, 0x69FD0A, pop=0); vt = m.u32(m.app); m.replace(m.u32(vt + 0x120), lambda x: (x.log.append(f"dialog {x.arg(0)}"), x.ret(box, 24)))
        for a, t in ((ALMANAC, "almanac"), (APPLY, "taken over"), (0x454720, "menu off"), (0x454760, "award"), (0x454C40, "asks to leave"), (0x454BF0, "leaves"), (0x523B80, "sounds stop")): note(m, a, t, m.sc)
        m.log = []; m.call(0x463620, n, ecx=L); return [x for x in m.log if x != "sound"] + [w.split("_")[1].lower() for w in words if "HEADER" in w], m.i32(m.app + 0x9A8)
    out = {"almanac": go(0), "menu, playing": go(1), "menu, before play": go(1, state=2), "menu, before a later round": go(1, 1, 2, rounds=1), "menu, no board": go(1, board=0), "credits, from the menu": go(1, from_menu=1, board=0), "restart, no board": go(2, board=0), "other": go(3), "no": go(2, answer=1001), **{f"restart {n}": go(2, n) for n in (0, 1, 16, 51, 61)}}
    return f"(done, app 0x9a8) {out}", out["restart 0"][1] == 3 and "asks to leave" in out["menu, playing"][0] and "leaves" in out["menu, before play"][0]
@claim("dialogs.md Options", "boxes: a window or 3D that the machine can not have brings a dialog and the box goes back; a slow card only a warning", 1, True)
def g_boxes():
    def go(n, on, forced=0, able=1, good=1):
        m, s = menu(); d = m.alloc(0x300); L = d + 0x170; m.put(L + 4, m.app); flag(m, m.app + 0x36A, forced); [m.put(d + a, m.alloc(0x100)) for a in (0x180, 0x184)]; [m.put(m.u32(d + a), table(m, {0x118: (8, lambda x, a=a: x.log.append(f"box {x.arg(0) & 255}") or 0)})) for a in (0x180, 0x184)]; note(m, 0x5E0E20, "", able); note(m, 0x5E0E70, "", good); texts(m); m.log = []; m.call(0x4632E0, n, on, ecx=L); return [x for x in m.log if x != "sound"]
    out = {"full screen on": go(6, 1), "off": go(6, 0), "off, only full screen": go(6, 0, 1), "3D off": go(7, 0), "3D on": go(7, 1), "not able": go(7, 1, able=0), "slow": go(7, 1, good=0)}
    return f"{out}", out["off"] == out["3D on"] == out["3D off"] == [] and "box 1" in out["off, only full screen"] and "box 0" in out["not able"] and out["slow"] == ["dialog 16"]
@claim("screens_detail.md Lists of modes", "the words at a closed mode under the pointer, by list and reason", 2, True)
def g_reason():
    from unlocks import MODES
    first = (*range(1, 6), 16, 17, 18, 51, 52, 53, 61, 62, 63)
    def go(rounds=0, trial=0, wins=(), dialog=0, away=0):
        m = world(); scr = m.alloc(0x260); tip = m.alloc(0x80); mgr = m.alloc(0x200); m.put(scr + 0x1D8, m.app, tip); m.put(m.user + 0x58, rounds); flag(m, m.app + 0x9E4, trial); [m.put(m.user + 0x58 + 4 * k, 10 if 6 <= k <= 10 else 5 if k <= 5 else 1) for k in wins]; m.put(m.app + 0x320, mgr); m.put(mgr + 0x108, 120, 60); flag(m, mgr + 0x104, 1 - away); flag(m, m.app + 0x53E, 1 - dialog); said = []; keys = []; out = {}
        for k in range(len(MODES)): keys.append(m.alloc(0x100)); m.put(scr + 0xB8 + 4 * k, keys[k]); flag(m, keys[k] + 0x66, 1); m.put(keys[k] + 0x40, 100, 50, 80, 30)
        texts(m); m.replace(0x405F00, lambda x: (said.append(string_at(x, x.arg(0)).replace("_TOOLTIP", "").lower()), x.ret(0, 4))); note(m, 0x528FE0)
        for i, x in enumerate(MODES):
            said.clear(); flag(m, keys[i] + 0x64, 1); m.put(scr + 0x1E0, x[2]); m.call(0x433590, ecx=scr); flag(m, keys[i] + 0x64, 0)
            if m.u32(tip + 0x64) & 255: out.setdefault(said[0], []).append(x[0])
        return {k: runs(v) for k, v in out.items()}
    out = {"first adventure": go(), "first ones won": go(wins=first), "later": go(1), "later, first ones won": go(1, wins=first), "9 of survival won": go(1, wins=range(1, 10)), "later, more won": go(1, wins=(*range(1, 11), *range(16, 25), *range(51, 56), *range(61, 66))), "trial": go(0, 1), "trial, won": go(1, 1, first), "pointer outside": go(1, away=1), "dialog": go(1, dialog=1)}
    return f"words: modes {out}", out["pointer outside"] == out["dialog"] == {}
@claim("music.md Sounds", "sound 100 at the call of type 8's four: with 15 or fewer zombies on the board that count, only at the first call; the four come in any case", 1)
def g_dancer():
    def go(count, state=41): m = world(9); z = m.alloc(0x200); m.put(z, m.app, m.board); r = m.alloc(0xA0); box = m.alloc(32); m.put(box, r, 0, 1, 0); m.put(m.u32(m.app + 0x940) + 8, box); m.put(z + 0x118, 0); m.put(z + 0x24, 8); m.put(z + 0x28, state); flag(m, z + 0xBA, 1); m.put(r + 0x5C, 1); note(m, 0x40C050, "", count); note(m, GROUP, lambda x: f"sound {x.esi}"); note(m, 0x53D160, "four"); m.log = []; m.call(0x53D4C0, edi=z, eax=z, esi=z, ecx=z); return m.log
    out = {n: go(n) for n in (1, 15, 16, 40)}; out["a later call"] = go(1, 42); return f"{out}", out["a later call"] == ["four"] and out[1] == out[15] == ["sound 100", "four"] and out[16] == out[40] == ["four"]

ENTER, FREE, BOSS, READY, CHOSEN, NAME, WARN = 0x4599D0, 0x459B10, 0x42AA60, 0x4406C0, 0x495330, 0x46E0A0, 0x4939C0
@claim("intro.md Timetable", "all the rest at once: with plants to choose first to the choice, else to the end: enemies, starting words, the last enemy, the bank in place", 2, True)
def f_skip():
    def go(level=9, mode=0, rounds=0, clock=None, line=-1):
        m, s = start(level, mode, rounds); w = m.intro; [note(m, a, n) for a, n in ((ENTER, "Dave in"), (FREE, "Dave gone"), (BOSS, "last enemy"), (READY, "starting words"), (0x461910, "music"), (0x4541B0, "saved"))]; m.replace(0x440ED0, lambda x: (x.log.append("next line"), x.put(m.app + 0x970, x.i32(m.app + 0x970) + 1 if x.i32(m.app + 0x970) < line + 1 else -1), x.ret(0, 8))); clock is not None and m.put(w + 8, clock); m.put(w + 0x28, line); m.put(m.app + 0x964, 0); m.put(m.challenge + 0x58, 7); m.log = []; m.call(0x43F950, w); a = m.i32(w + 8); b = m.log; m.log = []; m.call(0x43F950, w); return a, b, m.i32(w + 8), m.log, m.i32(m.challenge + 0x58), m.i32(m.u32(m.board + 0x15C) + 8)
    out = {"level 9": go(), "level 3, nothing to choose": go(3), "level 9, line 5": go(9, line=5), "level 40": go(40), "level 50": go(50), "mode 35": go(1, 35), "mode 19": go(1, 19), "mode 16": go(1, 16), "level 9, plants chosen": go(9, clock=5000)}
    return f"(clock, done, clock and done the second time, flash state, bank) {out}", True
@claim("intro.md Choosing plants", "an upgrade chosen without the plant it stands on: asked, except in survival", 1)
def f_upgrade():
    def go(mode=0, base=0, up=1, answer=1): m, s = chooser(30, mode); m.put(m.app + 0x918, mode); m.replace(CHOSEN, lambda x: x.ret(up if (x.edi & 0xFF) == 40 else base, pops(CHOSEN))); texts(m); note(m, NAME); m.replace(0x521A30, lambda x: x.ret(0, pops(0x521A30))); note(m, WARN, "asks", answer); m.log = []; r = yes(m.call(0x493A90, s, 40, ecx=7)); return m.log, r
    out = {"without": go(), "without, no": go(answer=0), "with it": go(base=1), "not chosen": go(up=0), "survival": go(1), "mode 16": go(16)}; return f"(asked, goes on) {out}", out["without"] == (["asks"], True) and out["without, no"] == (["asks"], False) and out["with it"] == out["not chosen"] == out["survival"] == ([], True) and out["mode 16"][0] == ["asks"]
@claim("data_details.md Pointer", "the pointer by app 0x510: Windows' own by number, 11 and 12 none", 1)
def f_pointer():
    def go(kind, *on, busy=0): m = world(); m.put(m.app + 0x510, kind); m.put(m.app + 0x518, 1001, 1002); flag(m, m.app + 0x364, 0); flag(m, m.app + 0x53C, 1); m.put(m.app + 0x41C, busy); [flag(m, m.app + a, 1 - m.u32(m.app + a) & 1) for a in on]; got = []; m.import_(0x6D53D8, lambda x: (got.append(x.arg(0)), x.ret(0, 4))); m.import_(0x6D52A0, lambda x: x.ret(x.arg(1), 8)); m.import_(0x6D5074, lambda x: x.ret(400, 4)); m.call(0x45B1F0, ecx=m.app); return got[0] if got else "left alone"
    out = {k: go(k) for k in range(14)}; on = {"0x364": go(1, 0x364), "0x53c": go(1, 0x53C), "0x41c": go(1, busy=1)}; return f"{out}; set {on}", [out[k] for k in (1, 2, 11, 12)] == [1001, 1002, 0, 0] and out[13] == 0x7F00

GROUPS, UNLOCK, KEEPUSER, WIDGETSTEP, CURSOR, FREEALL, SCENE, TUNE = 0x5215C0, 0x45BC00, 0x470430, 0x550990, 0x5E0480, 0x449CA0, 0x438FF0, 0x460EE0
def award(level=9, mode=0, rounds=0, kind=0, fresh=(), trial=0, seen=0, tune=8, won=()):
    """The award screen built by the original; its buttons are stand-ins that keep place and label."""
    m = world(9); m.put(m.app + 0x918, mode); m.put(m.user + 0x50, level); m.put(m.user + 0x58, rounds); m.put(m.user + 0x374, seen); flag(m, m.app + 0x9E4, trial); flag(m, m.app + 0x9E5, 0); quiet_music(m); texts(m); m.label = ""; m.labels = {}; music = m.alloc(0x100); m.put(m.app + 0x95C, music); m.put(music + 8, tune); s = m.award = m.alloc(0x200); m.put(m.app, table(m, {0x13C: (0, 0)})); [flag(m, m.user + 0x24 + a, 1) for a in fresh]; [flag(m, m.user + 0x39 + a, 0) for a in range(21)]; m.said = []
    def letters(x): m.label = string_at(x, x.arg(0)); x.ret(0, pops(0x405DD0))
    def letter(x): m.label = string_at(x, x.arg(0)); x.ret(0, 4)
    m.replace(0x405DD0, letters); m.replace(0x405F00, letter); note(m, GROUPS, lambda x: m.said.append(m.label)); note(m, 0x54FFA0); note(m, UNLOCK, "earned"); note(m, 0x5239D0, lambda x: f"sound {x.esi}"); note(m, KEEPUSER, "saved"); note(m, 0x461020, "music")
    def place(x): x.put(x.ecx + 0x10, *args(x, 4)); return 0
    vt = table(m, {8: (4, 0), 0xC: (16, place), 0x10: (4, lambda x: m.labels.__setitem__(x.ecx, m.label) or 0)})
    def button(x): b = x.esi; x.write(b, bytes(0x140)); x.put(b, vt); x.put(b + 8, x.arg(0)); x.ret(b, 4)
    m.replace(0x44C0E0, button); m.log = []; m.call(0x407290, s, m.app, kind, 1 if fresh else 0); return m, s
def shown(m, s): return [(m.labels.get(b, "next").replace("_BUTTON", "").lower(), m.i32(b + 0x10), m.i32(b + 0x14)) for b in (m.u32(s + a) for a in (0xA0, 0xA4, 0xA8)) if not m.u32(b + 0x104) >> 8 & 255]
@claim("screens_detail.md Award", "which buttons with which words, by the level now reached; letters 20 lower, music off and sound 86, the others tune 8; the menu button from level 4 on", 3)
def t_award():
    def go(**k): m, s = award(**k); return shown(m, s), [x for x in m.log if x not in (None, "earned")], m.log.count("earned"), len(m.said)
    out = {**{f"level {n}": go(level=n) for n in (3, 4, 10, 15, 20, 25, 30, 35, 40, 45, 50)}, "1 after the adventure": go(level=1, rounds=1), "level 3 later": go(level=3, rounds=1), "trial, 25": go(level=25, trial=1), "trial, 25, seen": go(level=25, trial=1, seen=1), "mode 16": go(mode=16), "before the credits": go(kind=1), "help": go(kind=2), "other tune": go(tune=2)}
    return f"(buttons with place, done, achievements given, groups of pictures) {out}", all((out[f"level {n}"][1] == ["music off", "sound 86"]) == (n % 10 == 0) for n in (3, 4, 10, 15, 20, 25, 30, 35, 40, 45, 50)) and len(out["level 3"][0]) == 1 and len(out["level 4"][0]) == 2 and out["1 after the adventure"][2] == 1
@claim("screens_detail.md Award", "new achievements: n-th from 150 + 100 n on, 100 updates, then the button; each once", 2)
def t_new():
    m, s = award(fresh=(0, 3, 7)); first = shown(m, s); entries = lambda: [m.i32(m.u32(s + 0xCC) + 24 * i + 0x14) for i in range(3)]; ys = {0: entries()}; end = None; m.replace(0x44C830, lambda x: x.ret());
    m.put(s, table(m, {0x44: (0, 0)})); m.replace(WIDGETSTEP, lambda x: x.ret()); m.replace(CURSOR, lambda x: x.ret(0, 4))
    for n in range(1, 600):
        m.call(0x409DC0, ecx=s)
        if n in (149, 150, 200, 249, 250, 350, 450): ys[n] = entries()
        if end is None and shown(m, s) != first: end = n
    keep = [m.u32(m.user + 0x39 + a) & 255 for a in (0, 1, 3, 7)]; count = (m.i32(s + 0xD0) - m.i32(s + 0xCC)) // 24; m2, s2 = award(); return f"y by update {ys}; the button at {end}: {shown(m, s)}, at first {first}; {count} shown, marks {keep}; none new: {m2.u32(s2 + 0xD8) & 255}", count == 3 and keep == [1, 0, 1, 1] and end is not None
@claim("screens_detail.md Credits", "a jump to a scene sets the song to its start: 0, 57,142, 112,000 ms", 1)
def t_seek():
    def go(scene, at=0.0):
        import struct
        m = world(); s = m.alloc(0x200); r = m.alloc(0xA0); d = m.alloc(16); t = m.alloc(16); m.put(r + 0xC, d); m.put(d, t); m.put(t + 8, 1001); [m.put(s + a, b) for a, b in ((0xC0, m.alloc(0x100)), (0xC4, m.alloc(0x100)), (0xA8, m.app))]; [m.put(m.u32(s + a), table(m, {0x7C: (4, 0)})) for a in (0xC0, 0xC4)]; note(m, FREEALL); note(m, SCENE, lambda x: f"scene {x.eax}", r); got = []; m.replace(TUNE, lambda x: (got.append((x.ebx, [x.i32(x.esp + 4 + 4 * i) for i in range(1)])), x.ret(0, pops(TUNE))))
        m.import_(0x6D5088, lambda x: (x.put(x.arg(0), 0, 0), x.ret(1, 4))); m.import_(0x6D5084, lambda x: (x.put(x.arg(0), 1000, 0), x.ret(1, 4))); m.call(0x43BDF0, struct.unpack("<I", struct.pack("<f", at))[0], eax=s, edi=scene); return m.i32(s + 0xE0), m.log
    out = {n: go(n) for n in range(4)}; return f"(clock set back by, scene) {out}", [abs(out[n][0]) for n in range(3)] == [0, 57142, 112000]

COPY, BLEND, UNCOPY, SETFONT, COLORIZE, SETCOLOR2, IMAGE, PACKET, CENTRED, CHOOSING, DRAWTEXT, STRING = 0x59E6C0, 0x59EB60, 0x59E8C0, 0x59EA50, 0x59EB00, 0x59EA70, 0x59F180, 0x495D30, 0x520040, 0x43F930, 0x44BF50, 0x59F130
def paper(m):
    """A picture surface on which nothing is drawn: what is asked for is noted."""
    g = m.alloc(0x100); m.put(g + 0x10, 1.0, 1.0); m.put(g + 0x28, 800, 600)
    for a in (COPY, BLEND, UNCOPY, SETFONT, COLORIZE, SETCOLOR2): note(m, a)
    return g
@claim("seed_choice.md Packets", "drawing: outlines for what is not owned, grey 115 for what is not allowed or not advised, Dave's as he chose; empty slots as outlines; hidden behind the dialogs 3 and 4 and before the choice", 2)
def q_choice():
    import struct
    flt = lambda v: round(struct.unpack("<f", struct.pack("<I", v & 0xFFFFFFFF))[0])
    def go(level=9, mode=0, rounds=0, own=None, dialog=None, there=1, trial=0):
        m, s = chooser(level, mode, rounds); flag(m, m.app + 0x9E4, trial); own is not None and [m.put(m.user + 0x1EC + 4 * k, v) for k, v in own]; g = paper(m); texts(m); pics = {}; packs = []; note(m, IMAGE, lambda x: pics.__setitem__(x.eax, pics.get(x.eax, 0) + 1)); m.replace(PACKET, lambda x: (packs.append(([x.arg(i) for i in range(9)], x.ecx)), x.ret(0, pops(PACKET)))); note(m, CENTRED); note(m, 0x44C3B0); note(m, 0x529160)
        vt = m.u32(m.app); m.put(m.app, table(m, {0x124: (4, lambda x: 1 if x.arg(0) == dialog else 0)})); flag(m, m.intro + 0x34, there); m.replace(0x40F180, lambda x: x.ret(1)) if mode == 0 else None; m.put(0x72ED04, 77); m.call(0x492D60, g, ecx=s)
        return packs, pics.get(77, 0), sum(pics.values())
    out = {}; a = go(); out["first packet's arguments"] = a[0][0][0] if a[0] else None
    for n, k in {"level 9": {}, "level 9, dialog 3": dict(dialog=3), "dialog 4": dict(dialog=4), "intro 0x34 clear": dict(there=0), "level 41, later": dict(level=41, rounds=1), "trial, 17 owned": dict(level=30, trial=1), "level 30, later": dict(level=30, rounds=1), "mode 31": dict(mode=31, level=1, rounds=1)}.items():
        r = go(**k); greys = {}
        for p, _ in r[0]: greys.setdefault((p[5], p[6]), []).append(p[3])
        out[n] = {k: runs(v) for k, v in greys.items()}, r[1]
    return f"{out}", out["level 9, dialog 3"][0] == {} == out["dialog 4"][0]
@claim("dialogs.md Buttons", "which of its pictures a button shows: up, over, pressed, off; the text 1 lower when pressed; hidden: none", 2)
def q_button():
    def go(on=(), over=0.0, kind=0, pics=(0xAC, 0xB0, 0xB4, 0xB8, 0xC0), align=0):
        import struct
        m = world(); g = paper(m); b = m.alloc(0x200); got = []; m.put(b, table(m, {4: (20, lambda x: got.append((x.arg(1), x.arg(3), x.arg(4))) or 0)})); font = m.alloc(0x40); m.put(font, table(m, {0x1C: (4, 40), 4: (0, 12)})); m.put(b + 0xA8, font); m.put(b + 0xA4, align); m.put(b + 0x10, 100, 50, 80, 30); [m.put(b + a, a) for a in pics]; [flag(m, b + a, 1) for a in on]; m.write(b + 0x110, struct.pack("<d", over)); m.replace(DRAWTEXT, lambda x: (got.append(("stone", x.arg(4) & 255, x.arg(5) & 255)), x.ret(0, pops(DRAWTEXT)))) if pops(DRAWTEXT) else note(m, DRAWTEXT, lambda x: got.append("stone")); m.replace(STRING, lambda x: (got.append(("text", *args(x, pops(STRING) // 4)[1:3])), x.ret(0, pops(STRING)))); m.call(0x44C3B0, ecx=g, esi=b); return got
    out = {n: go(**k) for n, k in {"up": {}, "over": dict(on=(0x20,)), "pressed": dict(on=(0x20, 0x21)), "pressed, pointer beside": dict(on=(0x21,)), "off": dict(on=(0x22,)), "off, over": dict(on=(0x22, 0x20, 0x21)), "off, no picture for it": dict(on=(0x22,), pics=(0xAC,)), "over, no picture": dict(on=(0x20,), pics=(0xAC,)), "pressed, no picture": dict(on=(0x20, 0x21), pics=(0xAC,)), "hidden": dict(on=(0x105,)), "always down (0x104)": dict(on=(0x104,)), "0x107": dict(on=(0x107,)), "half over": dict(over=0.5), "stone": dict(on=(0x128,)), "text left": dict(align=-1), "right": dict(align=1)}.items()}
    return f"{out}", out["hidden"] == [] and [out[n][0][0] for n in ("up", "over", "pressed", "off", "0x107")] == [0xAC, 0xB0, 0xB4, 0xB8, 0xC0]

STARTBLINK, REANIM_STEP, TRACK, STATE, INSIDE, FIND, ENDPART, GOAL, USABLE = 0x43A6E0, 0x479B20, 0x47AFA0, 0x479EE0, 0x47C6C0, 0x438F00, 0x524840, 0x416E10, 0x44C810
@claim("credits_and_board_details.md Credits", "what the frames of the three scenes set off: burst of light, sounds, and when the next scene begins", 3, True)
def u_cues():
    import struct
    flt = lambda v: struct.unpack("<f", struct.pack("<I", v))[0]
    def go(scene, hit=None, over=0, muted=0):
        m = world(); s = m.alloc(0x200); r = m.fig = m.alloc(0xA0); d = m.alloc(16); t = m.alloc(16); m.put(r + 0xC, d); m.put(d, t); m.put(t + 8, 1001); m.put(r + 0x58, m.alloc(0x2000)); m.put(r + 0x5C, over); box = m.alloc(16); m.put(box, r, 0, 1, 0); m.put(m.u32(m.app + 0x940) + 8, box); m.put(s + 0xA8, m.app); m.put(s + 0xAC, scene); flag(m, m.app + 0x9E5, muted); p = m.alloc(0x40); m.put(p + 0x28, 0x10001); parts = m.alloc(0x20); m.put(parts, m.alloc(0x400), 0, 1); m.put(m.u32(m.app + 0x940), parts)
        [m.put(s + a, m.alloc(0x100)) for a in (0xC0, 0xC4)]; [m.put(m.u32(s + a), table(m, {0x7C: (4, lambda x: x.log.append("buttons") or 0)})) for a in (0xC0, 0xC4)]; asked = []
        for a in (STARTBLINK, REANIM_STEP, 0x449F40, 0x43BD00, TRACK, STATE, 0x51FF00): note(m, a)
        note(m, INSIDE); note(m, SCENE, lambda x: f"scene {x.eax}", r); m.replace(FIND, lambda x: x.ret(0, pops(FIND))); note(m, 0x5237C0, lambda x: f"sound {x.eax}"); note(m, 0x523A20, lambda x: f"sound {x.eax} off"); note(m, ENDPART, "particles off"); note(m, SETPIC)
        def passed(x): f = round(flt(x.arg(0)) * 1000, 2); asked.append(f); x.ret(1 if hit is not None and abs(f - hit) < 0.01 else 0, 4)
        m.replace(0x47BBF0, passed); note(m, 0x5271E0, lambda x: f"particles {x.arg(3)}", p); m.log = []; m.call(0x43A9C0, s); return m.log, asked, m.i32(s + 0xAC)
    out = {}
    for scene in range(3):
        base = go(scene); seen = {}
        for f in sorted(set(base[1])):
            for x in go(scene, f)[0]:
                if x not in base[0]: seen.setdefault(x, []).append(f"{f:g}")
        out[scene] = {k: " ".join(v) for k, v in seen.items()}
    end = {n: go(n, over=1)[2] for n in range(4)}; return f"scene: what: frames {out}; muted {go(0, 330, muted=1)[0]}; when a scene's animation is over {end}", end == {0: 1, 1: 2, 2: 3, 3: 3}
@claim("screens.md After a won level", "where the way goes after a won level, in every kind of mode", 2)
def u_done():
    def go(mode=0, level=9, rounds=0, first=1, new=0, goal=1, won=1):
        m, s = menu(); m.put(m.app + 0x918, mode); m.put(m.app + 0x868, m.board); flag(m, m.board + 0x5614, won); m.put(m.board + 0x5568, level); m.put(m.user + 0x58, rounds); note(m, 0x41F200, "", new); note(m, 0x4573E0, "", first); note(m, GOAL, "", goal); note(m, 0x40E1C0, "next round"); note(m, 0x454BB0); note(m, 0x454760, lambda x: f"award {x.arg(0)} {x.arg(1) & 255}"); m.log = []; m.call(0x4575C0, eax=m.app); return [x for x in m.log if x not in ("board off", "sound")]
    out = {"first adventure 9": go(), "50, first time": go(level=50, rounds=1), "later 10": go(level=10, rounds=1), "later 19": go(level=19, rounds=1), "29": go(level=29, rounds=1), "39": go(level=39, rounds=1), "49": go(level=49, rounds=1), "later 50": go(level=50, rounds=2), "later 10, achievement": go(level=10, rounds=1, new=1), "survival, more rounds": go(1, goal=0), "first win": go(1, rounds=1), "first win, adventure not finished": go(1), "again": go(1, rounds=1, first=0), "game, first win": go(16, rounds=1), "game, not finished": go(16), "game again": go(16, first=0, rounds=1), "game again, achievement": go(16, first=0, rounds=1, new=1), "puzzle first": go(51), "puzzle again": go(51, first=0), "not won": go(won=0)}
    return f"(award kind, with achievements page) {out}", out["not won"] == [] and out["survival, more rounds"] == ["next round"] and out["later 10"] == ["mode 0 anew"] and out["game, not finished"] == ["list 1"] and out["puzzle first"] == ["award 0 0"]
@claim("seed_choice.md Buttons", "the pointer is a hand over a plant that can be taken and over the buttons, not over Dave's, over the five of mode 31, during states 15 to 17 of the lesson and mode 71", 2)
def u_hand():
    def go(kind=-1, mode=0, place=3, dave=0, dialog=0, lesson=0, button=None, off=0, away=0):
        m, s = chooser(9, mode); m.put(m.app + 0x918, mode); m.log = []; m.put(m.app, table(m, {0x13C: (0, dialog)})); note(m, 0x4943F0, "", kind & 0xFFFFFFFF); m.put(m.board + 0x559C, lesson); note(m, CURSOR, lambda x: x.arg(0)); b = m.u32(s + button) if button else 0; m.replace(USABLE, lambda x: x.ret(1 if x.eax == b and b else 0)); flag(m, s + 0x65, 1 - off); m.put(s + 0xD50, away)
        if kind >= 0: m.put(rec(s, kind) + 0x24, place); flag(m, rec(s, kind) + 0x38, dave)
        m.log = []; m.call(0x4936E0, eax=s); return m.log[-1] if m.log else None
    out = {"nothing": go(), "a plant": go(2), "in the bank": go(2, place=1), "Dave's": go(2, place=1, dave=1), "dialog": go(2, dialog=1), "lesson": [go(2, lesson=n) for n in (14, 15, 16, 17, 18)], "mode 71": go(2, 71), "mode 31": {k: go(k, 31) for k in (1, 2, 8, 9, 24, 41)}, "off": go(2, off=1), "looks at the lawn": go(2, away=1), "buttons": [go(button=a) for a in (0xA0, 0xA4, 0xA8, 0xAC, 0xB0, 0xB4, 0xB8)]}
    def copying(kind, mode=0): m, s = chooser(9, mode); m.put(m.app + 0x918, mode); d = m.alloc(0x200); m.put(d + 0x16C, m.app); mgr = m.alloc(0x200); m.put(m.app + 0x320, mgr); note(m, 0x491500, "", kind & 0xFFFFFFFF); note(m, CURSOR, lambda x: x.arg(0)); m.log = []; m.call(0x4915A0, eax=d); return m.log[-1] if m.log else None
    out["copying dialog"] = copying(-1), copying(1), copying(1, 31), copying(2, 31), [copying(k, 31) for k in (8, 9, 24, 41)]; return f"(1 hand, 0 arrow) {out}", out["a plant"] == 1 and out["Dave's"] == 0 and out["buttons"] == [1] * 7 and out["mode 31"] == {1: 0, 2: 1, 8: 0, 9: 0, 24: 0, 41: 0}

HANDLE, ITEMAT, SYNCCOL, PLANTAT, ZOMBIEAT, PLANTSTEP, ZOMBIESTEP, DAVEDRAW, ONPAGE, SLOTDRAW, LOOKUP, MONEYTEXT = 0x460E80, 0x533CE0, 0x533E90, 0x4052F0, 0x405540, 0x46A260, 0x53F850, 0x45ABB0, 0x4992D0, 0x499CE0, 0x527CA0, 0x45B6F0
@claim("music.md Tunes", "start position and copies of every tune, and which of them can be heard at first; a given position goes to the first copy, none to the others", 1)
def x_tunes():
    import struct
    def go(tune, at=-1, second=-1, off=0, none=0):
        m = world(); mus = m.alloc(0x100); m.put(mus, m.app); flag(m, mus + 0x41, off); original(m, 0x461020); got = []; bass = m.alloc(0x200); m.put(0x731D84, bass); note(m, HANDLE); f = m.alloc(16); m.write(f, b"\x31\xc0\xc2\x0c\0"); [m.put(bass + a, f) for a in range(0, 0x100, 4)]; m.replace(TUNE, lambda x: (got.append((x.ebx, x.arg(1) & 0x7FFFFFFF, struct.unpack("<d", x.read(x.esp + 12, 8))[0])), x.ret(0, pops(TUNE)))); m.call(0x461020, second & 0xFFFFFFFF, eax=tune, esi=mus, ecx=at & 0xFFFFFFFF); return got
    out = {t: go(t) for t in range(1, 14)}; given = go(2, 7, 9); return f"(copy, start, loudness) {out}; night with 7 and 9 given {given}; switched off {go(1, off=1)}", [out[t][0][1] for t in range(1, 14)] == [0, 0x30, 0x5E, 0x7D, 0xB8, 0x7A, 0x98, 0xDD, 0xB1, 0xA6, 0xD4, 0x9E, 0] and [c[1] for c in out[2]] == [0x30, 0x5C] and go(1, off=1) == []
@claim("almanac.md Made-up faces", "a click in the picture maker, by step; deleting a saved one asks (54), only when one is shown", 1, True)
def x_faces():
    buttons = {a: f"{a:x}" for a in range(0xA4, 0xEC, 4)}
    def go(step, over=(), saved=0, item=-1, filled=1):
        m = world(); s = m.alloc(0x1000); m.put(s, table(m, {0x118: (4, lambda x: x.log.append(x.arg(0)) or 0)})); m.put(s + 0xA0, m.app); m.put(s + 0xF5C, step); flag(m, s + 0xF6F, saved); box = m.alloc(0x300); m.put(box + 0x17C, m.alloc(0x200), m.alloc(0x200)); m.put(m.app, table(m, {0x120: (24, lambda x: x.log.append(f"dialog {x.arg(0)}") or box)})); texts(m)
        for a in buttons: b = m.alloc(0x140); m.put(s + a, b); flag(m, b + 0x20, a in over)
        note(m, ITEMAT, "", item & 0xFFFFFFFF); note(m, SYNCCOL); m.put(s + 0x104 + 28 * max(item, 0), filled); m.put(s + 0xF10, 3); m.put(s + 0xF38 + 12, 55); m.log = []; m.call(0x533300, 10, 10, 1, ecx=s); return m.log, m.i32(s + 0xF38 + 12)
    out = {step: {n: go(step, (a,))[0] for a, n in buttons.items() if go(step, (a,))[0]} for step in (0, 1, 3, 4)}; return f"step: button: number {out}; delete: {go(4, saved=1)[0]}, nothing shown {go(4)[0]}; a part: {go(0, item=5)[1]}, the clearing one {go(0, item=5, filled=0)[1]}, beside {go(0)[1]}", go(4, saved=1)[0] == ["dialog 54"] and go(4)[0] == [] and go(0, item=5)[1] == 5 and go(0, item=5, filled=0)[1] == -1
@claim("almanac.md Almanac", "each update: plant, zombie and what else is shown move on, up to the first empty place; hand over a place in use and over the buttons", 1)
def x_almanac():
    def go(plant=-1, zombie=-1, over=None, off=0x20, shown=0):
        m = world(); s = m.alloc(0x900); m.put(s, table(m, {0x44: (0, 0)})); m.put(s + 0x190, m.app); m.put(m.app + 0x320, m.alloc(0x200)); note(m, 0x44C830); note(m, PLANTAT, "", plant & 0xFFFFFFFF); note(m, ZOMBIEAT, "", zombie & 0xFFFFFFFF); note(m, CURSOR, lambda x: f"pointer {x.arg(0)}"); note(m, PLANTSTEP, "plant"); note(m, ZOMBIESTEP, "zombie")
        for a in (0x194, 0x198, 0x19C, 0x1A0): b = m.alloc(0x140); m.put(s + a, b); a == over and (flag(m, b + 0x20, 1), off != 0x20 and flag(m, b + off, 1))
        shown and m.put(s + 0x1C4, 1, 1, 1, 0, 1); m.log = []; m.call(0x403C50, ecx=s); return m.log
    out = {"nothing": go(), "a plant": go(2), "a zombie": go(zombie=2), **{f"button {a:x}": go(over=a) for a in (0x194, 0x198, 0x19C, 0x1A0)}, "off": go(over=0x194, off=0x22), "hidden": go(over=0x194, off=0x105), "records": go(shown=1)}; return f"{out}", out["nothing"] == ["pointer 0"] == out["off"] == out["hidden"] and out["a plant"] == ["pointer 1"] == out["a zombie"] == out["button 1a0"] and out["records"] == ["plant", "zombie", "zombie", "pointer 0"]
@claim("shop.md Pages", "the background is the night one at levels 11 to 20, 31 to 40 and 50; shut trunk: no items", 1)
def x_store():
    def go(level, shut=0, opening=0):
        m, s = menu(); m.put(m.user + 0x50, level); s = m.alloc(0x400); m.put(s + 0x16C, m.app); m.put(s + 0x1B8, opening); flag(m, s + 0x1BC, 1 - shut); b = m.alloc(0x100); m.put(s + 0x174, b); flag(m, b + 0x66, 1); g = paper(m); texts(m); pics = []; [m.put(a, a) for a in (0x72F89C, 0x72F3B0, 0x72F1D8, 0x72EE54, 0x72F444, 0x72EF84, 0x72F094, 0x72F224, 0x72F70C)]; font = m.alloc(0x40); m.put(font, table(m, {0x1C: (4, 40), 0x28: (24, 0)})); m.put(0x72EDE4, font); m.put(0x72F440, font)
        m.replace(IMAGE, lambda x: (pics.append(x.ecx if 0x72EC00 < x.ecx < 0x72FFFF else x.eax if 0x72EC00 < x.eax < 0x72FFFF else x.edx if 0x72EC00 < x.edx < 0x72FFFF else x.arg(0)), x.ret(0, pops(IMAGE)))); note(m, DAVEDRAW); note(m, ONPAGE, "", lambda x: x.eax); m.replace(SLOTDRAW, lambda x: (x.log.append("item"), x.ret(0, pops(SLOTDRAW)))); note(m, STRING); note(m, LOOKUP); note(m, MONEYTEXT, "", lambda x: x.eax); note(m, NUMBER_OF); m.log = []; m.call(0x49A030, g, ecx=s); return pics, m.log.count("item")
    first = {n: go(n) for n in (1, 10, 11, 20, 21, 30, 31, 40, 41, 49, 50)}; night = [n for n in first if first[n][0] != first[1][0]]; return f"others than by day at {night}; items when open {first[1][1]}, shut {go(1, shut=1)[1]}, while it moves {go(1, opening=5)[1]}; pictures shut {len(go(1, shut=1)[0])}, open {len(first[1][0])}, by night {len(first[11][0])}", night == [11, 20, 31, 40, 50] and go(1, shut=1)[1] == 0 and first[1][1] == 8
RELOAD, LOADER, TOMODE, ROLL, PUSH = 0x460B20, 0x5DBFE0, 0x457ED0, 0x454870, 0x529630
def title(partner=0, key=0, name=1, cheat=0, player=1):
    """The title with stand-ins for its button and for the loading; m.done is the share that is loaded."""
    import struct
    m, s = menu(); s = m.title = m.alloc(0x100); m.done = 0.0; m.put(s, table(m, {0x44: (0, 0)})); m.put(s + 0xDC, m.app); b = m.alloc(0x200); m.put(s + 0xA4, b); f = m.alloc(0x40); m.put(b + 0x40, 240, 650, 314, 50); m.bar = b
    def place(x): x.put(x.ecx + 0x40, *args(x, 4)); return 0
    m.put(b, table(m, {0xA0: (16, place), 0x11C: (4, 0), 0x94: (4, 0), 0x7C: (4, lambda x: x.log.append("waits for a click") or 0)})); flag(m, s + 0xD8, partner); flag(m, s + 0xC6, 1); flag(m, s + 0xC7, 1); flag(m, s + 0xD9, 1); m.put(s + 0xC0, key); m.write(s + 0xAC, struct.pack("<f", 314.0)); flag(m, m.app + 0x915, cheat); player or m.put(m.app + 0x94C, 0)
    code = m.alloc(16); value = m.share = m.alloc(4); m.write(code, b"\xd9\x05" + struct.pack("<I", value) + b"\xc3"); vt = m.u32(m.app); m.put(vt + 0x100, code); m.put(vt + 0x1A8, m.u32(vt)); texts(m)
    for a, n in ((WIDGETSTEP, ""), (RELOAD, ""), (LOADER, "loading starts"), (0x449F40, ""), (0x454970, lambda x: f"list {x.arg(0)}"), (TOMODE, lambda x: f"mode {x.arg(0)}"), (ROLL, "credits")): note(m, a, n)
    note(m, 0x459460, lambda x: "sprout", m.alloc(0xA0)); m.log = []; return m, s
@claim("screens_detail.md Title", "logos 200, or 150 and 200 with the partner's; a key ends them; then the bar comes up in 100; five sprouts on its way", 2)
def y_title():
    import struct
    def go(partner=0, key_at=None):
        m, s = title(partner); last = 0; seen = []
        for n in range(1, 700):
            if n == key_at: m.put(s + 0xC0, 32)
            m.call(0x49CB20, ecx=s); now = m.i32(s + 0xCC)
            if now != last: seen.append((n, now, m.i32(s + 0xD0))); last = now
        return seen, m.i32(m.bar + 0x44)
    out = {"alone": go(), "with a partner": go(1), "key at 50": go(1, 50)}
    m, s = title(); m.put(s + 0xCC, 3); m.put(s + 0xD0, 0); m.put(s + 0xBC, 400); m.write(m.share, struct.pack("<f", 0.5)); m.call(0x49CB20, ecx=s); m.write(m.share, struct.pack("<f", 1.0)); at = []
    for n in range(4000):
        m.log = []; m.call(0x49CB20, ecx=s); m.log.count("sprout") and at.append(round(m.f32(s + 0xA8) / 314, 2))
    full = round(m.f32(s + 0xA8) / 314, 2); flag(m, m.app + 0x56A, 1); m.call(0x49CB20, ecx=s); return f"(update, state, its time) and y of the bar {out}; sprouts at {at} of the bar, which waits at {full}", [x[1] for x in out["alone"][0]] == [1, 3] and [x[1] for x in out["with a partner"][0]] == [1, 2, 3] and at == [0.11, 0.32, 0.54, 0.72, 0.91]
@claim("screens_detail.md Title", "loaded: with the key pressed while loading to where it leads, only on its own with the cheat flag and a player, else it waits for a click", 1)
def y_keys():
    def go(key, **k): m, s = title(key=key, **k); m.put(s + 0xCC, 3); flag(m, m.app + 0x56A, 1); m.log = []; m.call(0x49CB20, ecx=s); return [x for x in m.log if x not in ("sprout", "sound", "loading starts", "menu off")]
    out = {chr(k): go(k) for k in b"MSCPUIRZTA"}; out["none"] = go(0); out["none, flag"] = go(0, cheat=1); out["none, flag, no player"] = go(0, cheat=1, player=0); out["T, flag"] = go(ord("T"), cheat=1); kept = []
    for cheat, player in ((0, 1), (1, 1), (1, 0)): m, s = title(cheat=cheat, player=player); m.call(0x49D500, 77, ecx=s); kept.append(m.i32(s + 0xC0))
    return f"{out}; a key while loading is kept without the flag, with it, without a player: {kept}", kept == [0, 77, 0] and out["none"] == ["waits for a click"] == out["none, flag, no player"] and out["Z"] == ["mode 43"] and out["R"] == ["credits"] and out["S"] == ["list 0"]
@claim("dialogs.md Tooltips", "the text is broken at blanks and line ends only when it is wider than the wrap width", 1, True)
def y_split():
    def go(words, width, each=10): m = world(); tip = m.alloc(0x80); t = string(m, words); m.write(tip + 0x1C, m.read(t, 0x1C)); m.put(tip + 0x70, width); font = m.alloc(16); m.put(font, table(m, {0x20: (4, each)})); m.put(0x72EF74, font); lines = []; m.replace(PUSH, lambda x: (lines.append(told(x, x.arg(0) if 0x10000 < x.arg(0) else x.ecx)), x.ret(0, pops(PUSH)))); out = m.alloc(0x20); m.call(0x528C10, tip, out); return lines
    out = {"wide": go("aa bb cc", 1000), "50": go("aa bb cc", 50), "20": go("aa bb cc", 20), "long word": go("aaaaaaaa b", 30), "line end": go("aa\nbb cc", 1000), "blanks": go("aa    bb", 20), "nothing": go("", 100)}; return f"{out}", out["nothing"] == []
ORDER = 0x62DB90
@claim("music.md Drums that follow the fight", "a pause stops the copies that play and keeps the place of the first and, by night, of the drums; going on starts from there; the song of the credits keeps its place in bytes", 1, True)
def z_pause():
    def go(tune, stream=0, paused=0):
        m = world(); mus = m.alloc(0x100); m.put(mus, m.app); original(m, 0x461AD0); face = m.alloc(0x40); m.put(face, table(m, {0xC: (4, lambda x: x.log.append(f"stops {x.arg(0)}") or 0)})); m.put(mus + 4, face); two = tune == 2; m.put(mus + 8, tune, 4 if tune == 13 else 1, 2 if 1 <= tune <= 5 else -1, 3 if tune in (1, 3, 4, 5) else -1); flag(m, mus + 0x40, paused); m.put(mus + 0x38, 111, 222); val = m.alloc(0x20); m.put(val + 12, stream); note(m, 0x461D50); note(m, 0x4739F0, "", val); m.put(m.app + 0x3A8, m.alloc(0x80)); bass = m.alloc(0x100); m.put(0x731D84, bass); m.put(bass + 0x54, m.u32(table(m, {0: (4, 9999)}))); m.replace(ORDER, lambda x: x.ret((8 << 16 | 5), pops(ORDER))); note(m, 0x461020, lambda x: f"plays tune {x.eax} from {x.ecx} and {x.arg(0)}")
        m.log = []; m.call(0x461AD0, 1, ebx=mus); a = m.log, hex(m.u32(mus + 0x38)), hex(m.u32(mus + 0x3C)), m.u32(mus + 0x40) & 255; m.log = []; m.call(0x461AD0, 0, ebx=mus); return a, m.log
    out = {"day": go(1), "night": go(2), "shop": go(7), "none": go(-1), "credits": go(13, stream=5)}; return f"(done, place kept, drums' place, paused), going on: {out}", out["none"][0][0] == [] and len(out["day"][0][0]) == 3 and len(out["night"][0][0]) == 2 and out["credits"][0][1] == hex(9999)
@claim("almanac.md Made-up faces", "drawn: background, head in the skin's colour, then the parts from the lowest order up; a part with a second picture has it coloured below the first or above", 1, True)
def z_parts():
    base = {1: 0x7249F0, 2: 0x724540, 3: 0x724BD0, 4: 0x724180, 5: 0x723F00, 6: 0x724770, 7: 0x724E28, 8: 0x725058}
    def go(second, **more):
        m = world(); g = paper(m); at = m.alloc(8); a = m.alloc(0x60); m.put(a, *[0xFFFFFFFF] * 18); got = []; note(m, 0x5A12C0, "", 40); note(m, 0x5A12E0, "", 40); now = ["plain"]
        def picture(v): p = m.alloc(4); m.put(p, v); return p
        def draw(x): v = next((v for v in (x.arg(0), x.eax, x.ecx, x.edx) if 60000 < v < 60300), 0) - 60000; got.append(("head" if v < 0 else f"{v % 100}" + (" lines" if v > 100 else "")) + (" coloured" if now[0] else "")); x.ret(0, pops(IMAGE))
        m.replace(COLORIZE, lambda x: (now.__setitem__(0, x.arg(0) & 255), x.ret(0, pops(COLORIZE)))); now[0] = 0; m.replace(IMAGE, draw)
        for c, b in base.items(): m.put(b, picture(60000 + c), picture(60100 + c) if second else 0); m.put(b + 0x18, 4 if c in (6, 8) else 1); m.put(a + 4 * c, 5); m.put(a + 36 + 4 * c, 0)
        m.put(a, 3); m.call(0x534AC0, g, a, at, at); return got
    one, two = go(0), go(1); return f"(choice, all of place 0; 6 and 8 without a colour) one picture {one}; two {two}", one == ["8", "head coloured", "head", *[f"{c}" + ("" if c == 6 else " coloured") for c in (1, 2, 3, 4, 5, 6, 7)]]
FREED, PAGES, MAKE, PICTURES, PICB, PICKPAGE, PLAY = 0x523710, 0x432430, 0x559A90, 0x5215C0, 0x44D130, 0x432140, 0x461020
@claim("music.md Sounds", "a pause halts only kinds with flag 4 and keeps the place; going on plays them from there, repeating with flag 1; a new volume reaches only kinds with flag 8", 1)
def z_sounds():
    import struct
    m = world(); face = m.alloc(0x20 * 104 + 64); com = table(m, {0x10: (12, lambda x: (x.put(x.arg(1), 4321), 0)[1]), 0x34: (8, lambda x: x.log.append(("from", x.arg(1))) or 0)}); own = table(m, {0x20: (0, lambda x: x.log.append(("halt", (x.ecx - face) // 32)) or 0), 0x1C: (8, lambda x: x.log.append(("play", (x.ecx - face) // 32, x.arg(0) & 255)) or 0), 0x14: (8, lambda x: x.log.append(("volume", (x.ecx - face) // 32, round(struct.unpack("<d", x.read(x.esp + 4, 8))[0], 2))) or 0)})
    buf = m.alloc(8); m.put(buf, com); sounds = m.alloc(0xA4 * 104 + 64); note(m, FREED); n = m.i32(0x731C94); rows = m.u32(0x731C90)
    if n != 104: m.put(0x731C94, 104); m.put(0x731C90, 0x727198)
    rows = m.u32(0x731C90); flags = {k: m.i32(rows + 0x34 * k + 0x30) for k in range(104)}; m.put(0x731CDC, m.app); m.write(m.app + 0xD0, struct.pack("<dd", 0.3, 0.6))
    for k in range(104): m.put(face + 32 * k, own); m.put(face + 32 * k + 12, buf); m.put(sounds + 0xA4 * k, face + 32 * k, 1)
    m.log = []; m.call(0x523A60, 1, eax=sounds); halted = [x[1] for x in m.log]; m.log = []; m.call(0x523A60, 0, eax=sounds); on = [x[1:] for x in m.log if x[0] == "play"]; froms = {x[1] for x in m.log if x[0] == "from"}; m.log = []; m.call(0x523A60, 0, eax=sounds); twice = m.log
    m.log = []; m.call(0x523C30, eax=sounds); vol = m.log; m.write(m.app + 0xD8, struct.pack("<d", 0.0)); m.log = []; m.call(0x523C30, eax=sounds)
    return f"halted {halted}; go on (kind, repeats) {on} from {froms}; asked again {twice}; volume 0.3 of 0.6 {vol}, of 0 {m.log}", halted == [14, 33, 49, 54, 100] == [k for k in flags if flags[k] & 4] and froms == {4321} and [k for k, r in on if r] == [14, 33, 49] and twice == [] and [x[1] for x in vol] == [59]
@claim("screens_detail.md Lists of modes", "places of the 72 buttons by page, the page buttons, tune 6 unless a level is being introduced, the four marks", 2)
def z_pages():
    def go(page, can, tune=7, mode=0, state=1, marks=()):
        m, s = menu(); s = m.alloc(0x400); note(m, PAGES, "", can); texts(m); vt = table(m, {0xA0: (16, lambda x: x.put(x.ecx + 0x40, *args(x, 4)) or 0), 0x11C: (4, 0)})
        def button(x): b = x.ecx; x.write(b, bytes(0x138)); x.put(b, vt); c = x.alloc(0x200); x.put(b + 0x78, c, c + 0x60); x.write(b + 0x64, b"\1"); x.ret(b, pops(MAKE))
        m.replace(MAKE, button); note(m, PICTURES); back = m.alloc(0x200); m.put(back, vt); c = m.alloc(0x100); m.put(back + 0x78, c, c + 0x60); note(m, PICB, "", back); note(m, PICKPAGE, lambda x: f"mark on page {x.ebx} {x.arg(0) & 255 if x.ebx == 3 else ''}".strip()); mus = m.u32(m.app + 0x95C); m.put(mus + 4, 0); m.put(mus + 8, tune); m.put(m.app + 0x918, mode); m.put(m.app + 0x91C, state); note(m, PLAY, lambda x: f"tune {x.eax}"); [m.put(m.user + a, 1) for a in marks]
        m.log = []; m.call(0x431870, s, m.app, page); right = 0; shown = 0
        for i in range(72):
            b = m.u32(s + 0xB8 + 4 * i); row = 0x72A378 + 24 * i; p, r, c = (m.i32(row + 4 * k) for k in range(3))
            if b: right += args_at(m, b + 0x40) == (38 + 155 * c, 125 + 145 * r if p == 0 else 93 + 119 * r, 104, 115); shown += byte(m, b + 0x64)
        return [300 + i for i in range(4) if byte(m, m.u32(s + 0xA8 + 4 * i) + 0x64)], right, shown, m.log, [hex(a) for a in marks if m.i32(m.user + a)]
    out = {(p, c): go(p, c) for p in range(4) for c in (0, 1)}; more = {"tune 6 on": go(0, 0, 6), "mode 71 introduced": go(0, 0, 7, 71, 2), "mode 71 played": go(0, 0, 7, 71, 3)}
    marks = {(p, *map(hex, a)): go(p, 0, 6, marks=a)[3:] for p, a in ((0, (0x360,)), (1, (0x354,)), (3, (0x358,)), (3, (0x35C,)), (3, (0x358, 0x35C)), (2, (0x354,)), (0, (0x354, 0x358)))}
    return f"(page, may change): (page buttons, places right, buttons shown, done, marks left) {out}; {more}; marks {marks}", all(v[0] == ([301, 302] if c else []) for (p, c), v in out.items()) and len({v[1] for v in out.values()}) == 1 and more["tune 6 on"][3] == [] == more["mode 71 introduced"][3] and more["mode 71 played"][3] == ["tune 6"]
def args_at(m, a): return tuple(m.i32(a + 4 * i) for i in range(4))
ENABLE, ARRIVES, STOPM, COIN = 0x49C020, 0x49A9A0, 0x460E10, 0x435290
@claim("shop.md The shopkeeper's talk", "the trunk's movement, the music, the entry of Dave, the waiting first line, the coins", 2)
def z_trunk():
    m, s = store(); note(m, ENABLE, lambda x: "buttons on"); out = {}
    for n in (50, 150):
        for b in m.b: m.put(b + 0x40, 300, 400)
        m.put(s + 0x1B8, n); m.put(m.app + 0x970, -1); m.log = []; ys = []; xs = set()
        while m.i32(s + 0x1B8) and len(ys) < 200: m.call(0x49AAD0, ecx=s); ys.append(m.i32(m.b[0] + 0x44) - 400); xs.add(m.i32(m.b[0] + 0x40)); same = len({m.i32(b + 0x44) for b in m.b}) == 1
        last = max(i for i, y in enumerate(ys, 1) if y); out[n] = len(ys), last, sorted(set(ys)), xs, same, ys[-1], [x for x in m.log if "buttons" in x]
    m.put(s + 0x1B8, 1); flag(m, s + 0x1A4, 1); m.log = []; m.call(0x49AAD0, ecx=s); waits = "buttons on" in m.log; flag(m, s + 0x1A4, 0)
    m, s = store(); note(m, ARRIVES, "Dave comes"); note(m, STOPM, "music stops"); note(m, PLAY, lambda x: f"tune {x.eax}"); m.put(m.u32(m.app + 0x95C) + 8, 8); r = []
    for dave, seen, dialog in ((0, 0, 0), (0, 1, 0), (0, 1, 1), (1, 1, 0), (2, 1, 0), (3, 1, 0)): m.put(m.app + 0x964, dave); flag(m, s + 0x244, seen); flag(m, s + 0x1CD, dialog); before = m.i32(s + 0x180); m.log = []; m.put(m.u32(m.app + 0x95C) + 8, 8 if dave == 3 else 7); m.call(0x49AAD0, ecx=s); r.append(((dave, seen, dialog), [x for x in m.log if x in ("Dave comes", "music stops") or x[:4] == "tune"], m.i32(s + 0x180) - before))
    m, s = store(); m.put(s + 0x1C8, 301); m.put(s + 0x1B8, 2); w = []
    for _ in range(4): m.log = []; m.call(0x49AAD0, ecx=s); w.append([x for x in m.log if x[:4] == "line"])
    note(m, COIN, lambda x: "coin"); c = m.u32(s + 0x228); m.put(s + 0x22C, 3); [m.put(c + 0xD8 * i + 0xD0, v) for i, v in enumerate((0x10001, 2, 0x20003))]; flag(m, c + 0xD8 * 2 + 0x38, 1); m.log = []; m.call(0x49AAD0, ecx=s); coins = m.log.count("coin")
    return f"(updates, last off its place, offsets, x, all three alike, at the end, buttons) {out}; while a line waits the buttons come on: {waits}; (Dave, drawn once, dialog) {r}; first line after the movement {w}; coins alive 1 of 3, updated {coins}", out[50][0] == 50 and out[150][0] == 150 and not waits and r[1][1] == ["Dave comes"] and r[0][1] == [] == r[2][1] and w[0] == [] == w[1] and w[2] == ["line 301"] and coins == 1
@claim("intro.md Dave", "the third copy of his lines' effects, for skipping: with the flag no lesson, no question, no scream; without it like a click", 2)
def z_skip():
    def go(line, nxt, level, flag_, mode=0):
        m, log = talk("skip" if flag_ else "bare", line, nxt, level, mode); mus = m.u32(m.app + 0x95C)
        return [x for x in log if x != "next"] + (["red line"] if byte(m, m.challenge + 0x64) else []) + (["graves shown"] if byte(m, m.board + 0x5DC) else []) + ([f"fades in {m.i32(mus + 0x44)}"] if m.i32(mus + 0x44) else [])
    out = {}
    for line, nxt, level, mode in ((106, 1, 9, 0), (404, 1, 9, 0), (405, 1, 9, 0), (2406, 1, 9, 0), (2407, 1, 9, 0), (2410, 1, 9, 0), (1502, 1, 9, 0), (700, 1, 9, 0), (700, 0, 50, 0), (700, 0, 9, 50), (700, 0, 10, 0), (700, 0, 9, 0), (700, 0, 9, 71), (3200, 0, 9, 50)): out[line, nxt, level, mode] = go(line, nxt, level, 1, mode), go(line, nxt, level, 0, mode)
    return f"(line, another follows, level, mode): (skipped, not) {out}", all(v[0] == v[1] for k, v in out.items() if k[0] not in (2406, 1502) and k[2] != 50) and out[1502, 1, 9, 0][0] == [] and out[1502, 1, 9, 0][1] and "sound" in out[700, 0, 50, 0][1] and "sound" not in out[700, 0, 50, 0][0]
SCALED, CARDPIC, WRAPPED, CLIPOF, ZDRAW, ZSHADOW, PDRAW, POOLDRAW, PACK, CLIPRECT, NOCLIP, IS3D, COLOUR4, LINES = 0x520D90, 0x477850, 0x5287C0, 0x59FC60, 0x542D60, 0x548C40, 0x46BEE0, 0x4712B0, 0x495D30, 0x59FB10, 0x59FAC0, 0x5E0E00, 0x555BA0, 0x5282D0
@claim("almanac.md Almanac", "the drawn index: a window per known zombie, an empty frame for the others; type 19 as a silhouette and without a figure on its card until level 40 of the second adventure; the ground", 2, True)
def z_index():
    pics = {0x72F250: "frame", 0x72F1A0: "window", 0x72F230: "imitater", 0x72F868: "lit", 0x72F4A4: "day", 0x72F040: "ice", 0x72F2D8: "night", 0x72F658: "pool", 0x72EE44: "night pool", 0x72F350: "roof"}
    def screen(level, rounds):
        m = world(); m.put(m.user + 0x50, level); m.put(m.user + 0x58, rounds); s = m.alloc(0xA00); m.put(s + 0x190, m.app); m.put(m.app + 0x320, m.alloc(0x200)); m.put(s + 0x1A4, m.alloc(0x200)); m.g = paper(m); texts(m); m.got = []; font = m.alloc(0x40); m.put(font, table(m, {0x1C: (4, 40), 0x28: (24, 0)}))
        for a in (0x72F760, 0x72F830, 0x72F440, 0x72F6FC, 0x72F138): m.put(a, font)
        for a in pics: m.put(a, a)
        m.replace(IMAGE, lambda x: (m.got.append(next((pics[v] for v in (x.arg(0), x.eax, x.ecx, x.edx) if v in pics), "?")), x.ret(0, pops(IMAGE))))
        for a in (LOOKUP, WRAPPED, CLIPOF, CLIPRECT, NOCLIP, POOLDRAW, LINES): note(m, a)
        note(m, CARDPIC, lambda x: ("card", x.ecx), 1); note(m, SCALED); note(m, ZDRAW, "figure"); note(m, ZSHADOW, "shadow"); note(m, PDRAW, "plant"); note(m, IS3D, "", 0); note(m, COLOUR4, lambda x: tuple(args(x, 4))); m.log = []; return m, s
    def zombies(level, rounds, kind=0):
        m, s = screen(level, rounds); z = m.alloc(0x200); m.put(z + 0x24, kind); m.put(s + 0x1C8, z); note(m, ZOMBIEAT, "", 0xFFFFFFFF); m.put(m.u32(m.app + 0x944) + 0xF4, *[0] * 40); m.call(0x4046D0, s, m.g); return m.got.count("window"), m.got.count("frame"), (0, 0, 0, 64) in m.log, [x for x in m.log if x in ("figure", "shadow")], [x for x in m.got if x in ("day", "ice")], [x[1] for x in m.log if x[0] == "card"]
    grid = {(l, r): zombies(l, r)[:3] for l, r in ((1, 0), (20, 0), (40, 0), (41, 0), (50, 0), (1, 1), (39, 1), (40, 1), (1, 2))}; kinds = zombies(1, 2)[5]; card = {k: zombies(1, 2, k)[3:5] for k in range(26)}; yeti = {(l, r): zombies(l, r, 19)[3] for l, r in ((41, 0), (39, 1), (40, 1), (1, 2))}
    def plants(kind, level=50, rounds=1, at=-1):
        m, s = screen(level, rounds); m.put(s + 0x1BC, kind); p = m.alloc(0x200); m.put(s + 0x1C4, p); note(m, PLANTAT, "", at & 0xFFFFFFFF); packs = []; m.replace(PACK, lambda x: (packs.append(1), x.ret(0, pops(PACK)))); m.call(0x403F90, s, m.g); return len(packs), [x for x in m.got if x != "?"], m.log.count("plant")
    ground = {}
    for k in range(48): ground.setdefault(plants(k)[1][-1], []).append(k)
    return f"(level, adventures): (windows, frames, silhouette) {grid}; card pictures {kinds}; no shadow for {[k for k, v in card.items() if v[0] == ['figure']]}, no figure {[k for k, v in card.items() if not v[0]]}; ice for {[k for k, v in card.items() if v[1] == ['ice']]}; figure of type 19 {yeti}; plants (packets, pictures, figure) at level 5 {plants(0, 5, 0)}, pointed at {plants(0, at=0)}, at 48 {plants(0, at=48)}; ground {ground}", not any(v[2] for k, v in grid.items() if k not in ((41, 0), (50, 0), (1, 1), (39, 1)))
BASE, LAYOUT, MAKELIST, MAKEBUTTON, NEXTNODE = 0x45CB20, 0x45D0C0, 0x553D20, 0x44CB30, 0x4744D0
@claim("dialogs.md Players", "the list: the present player first, the others in the order of the map, then the line for a new one with at most seven players", 1, True)
def z_players():
    def go(names, present):
        m, s = menu(); texts(m); d = m.alloc(0x300); lines = []; note(m, BASE); note(m, LAYOUT); font = m.alloc(0x40); row = table(m, {0x84: (8, 0), 0x124: (8, lambda x: lines.append(told(x, x.arg(0))) or 0), 0x14C: (4, lambda x: x.log.append(f"chosen {x.arg(0)}") or 0)}); m.replace(MAKELIST, lambda x: (x.put(x.ecx, row), x.ret(x.ecx, pops(MAKELIST)))); note(m, MAKEBUTTON, "", m.alloc(0x200)); m.replace(TRANSLATE, lambda x: (x.write(x.esi, x.read(string(x, "NEW"), 0x1C)), x.ret(x.esi, pops(TRANSLATE))))
        user = m.alloc(0x1000); present and m.write(user, m.read(string(m, present), 0x1C)); m.put(m.app + 0x94C, user if present else 0); mgr = m.alloc(0x40); m.put(m.app + 0x948, mgr); head = m.alloc(0x80); nodes = [m.alloc(0x80) for _ in names] + [head]
        for n, a in zip(names, nodes): m.write(a + 0x30, m.read(string(m, n), 0x1C))
        m.put(head, nodes[0]); proxy = m.alloc(4); m.put(proxy, mgr + 4); m.put(mgr + 4, proxy); m.put(mgr + 4 + 0x18, head); after = dict(zip(nodes, nodes[1:])); m.replace(NEXTNODE, lambda x: (x.put(x.esi + 4, after[x.u32(x.esi + 4)]), x.ret(0))); m.log = []
        m.call(0x52AFC0, d, m.app); return lines, m.i32(d + 0x1A0), [x for x in m.log if x[:6] == "chosen"]
    n = "abcdefgh"; out = {"none": go("", None), "abc, b present": go("abc", "b"), "abc, none present": go("abc", None), "seven": go(n[:7], "g"), "eight": go(n, "h")}; return f"(lines, players counted, chosen) {out}", out["abc, b present"][0] == ["b", "a", "c", "NEW"] and out["seven"][0][-1] == "NEW" and "NEW" not in out["eight"][0]
SETSTEP, NEWFACE, SYNC, OPEN, KEEPFACE, SLIDE = 0x534690, 0x5349D0, 0x533E90, 0x533790, 0x470A90, 0x451AE0
@claim("almanac.md Made-up faces", "the picture maker's buttons: pages, steps, the saved ones, and what of it a step allows", 2, True)
def z_maker():
    def go(number, step=0, page=1, pages=2, shown=0, saved=3):
        m = world(); s = m.alloc(0x1000); m.put(s + 0xA0, m.app); [m.put(s + a, m.alloc(0x200)) for a in range(0xA4, 0xF0, 4)]; m.put(s + 0xF0, page, pages); m.put(s + 0xF5C, step, 0, shown); m.put(m.user + 0x4848, saved); m.put(m.app + 0x870, 1); note(m, SETSTEP, lambda x: f"step {x.i32(s + 0xF5C)}"); note(m, NEWFACE, "new face"); note(m, SYNC); note(m, OPEN, lambda x: f"page of {x.i32(s + 0xF10)}: {x.i32(s + 0xFC)}"); note(m, KEEPFACE, "saved"); note(m, SLIDE, "to the menu"); m.log = []; m.call(0x532F30, number, ecx=s)
        off = [n for n, a in (("next page", 0xA8), ("page before", 0xA4), ("next face", 0xDC), ("face before", 0xE0)) if byte(m, m.u32(s + a) + 0x22)]; return m.log, m.i32(s + 0xF0), m.i32(s + 0xF64), off
    out = {n: go(n)[0] for n in range(1002, 1018)}; pages = {(n, p): go(n, page=p, pages=3)[1::2] for n in (1000, 1001) for p in (1, 2, 3)}; faces = {(n, f): go(n, 4, shown=f)[2:] for n in (1004, 1005, 1006) for f in (0, 1, 2)}; done = {st: go(1003, st)[0] for st in range(5)}
    return f"by number {out}; pages (number, on page): (page, off) {pages}; saved faces (number, shown): {faces}; finished by step {done}", done[0] == ["step 1"] and done[3] == ["saved", "step 4"]
TYPED, KIND, PLAYS, ACHIEVE, T1000, T500, T100, GROUPOF, NEWPLANT, NEWZOMBIE, SETVOL, PLAYERS, UP, KEEPCLOUD = 0x52AE10, 0x458E80, 0x5237C0, 0x45BC00, 0x45BB30, 0x45BB50, 0x45BB70, 0x47BAD0, 0x4027E0, 0x4035A0, 0x523BF0, 0x472260, 0x455160, 0x455260
@claim("screens_detail.md Main menu", "eight typed words: which look each switches, on and off again, sound 78 or others, the trees they need", 2)
def z_words():
    m, s = menu(); note(m, TYPED, "", lambda x: int(m.word == len(m.asked) or m.asked.append(1) is not None and False)); note(m, KIND, lambda x: f"sound {x.esi}"); note(m, PLAYS, lambda x: f"sound {x.eax}"); note(m, ACHIEVE, "achievement")
    def go(word, height=0, times=1, quiet=0):
        [m.write(m.app + a, b"\0") for a in range(0x9D8, 0x9DF)]; flag(m, m.app + 0x9E5, quiet); m.put(m.user + 0x1EC + 4 * 25, 0); m.log = []; m.word = word
        for a in (T1000, T500, T100): note(m, a, "", lambda x, a=a: int(height >= {T1000: 1000, T500: 500, T100: 100}[a]))
        for _ in range(times): m.asked = []; m.call(0x450430, 65, ecx=s)
        return [hex(a) for a in range(0x9D8, 0x9DF) if byte(m, m.app + a)], m.log
    m.put(0x72F8F0, 77); names = {m.i32(a): n for a, n in ((0x72F8F0, "buzzer"),)}; out = {n: (go(n), go(n, 1000), go(n, 1000, 2)[0]) for n in range(10)}
    return f"(by word: without a tree, with one, typed twice) {out}; sound off {go(0, quiet=1), go(1, quiet=1), go(3, quiet=1)}", all(not v[2] for v in out.values()) and sum(len(v[1][0]) for v in out.values()) >= 8
@claim("screens_detail.md Main menu", "shown: almanac from level 15, store from 25 or after mode 71, garden from 45 except in the trial, after an adventure all; other changes of the picture", 2)
def z_shown():
    def go(level, rounds=0, seen=0, trial=0, player=1, marks=(), force=0):
        m, s = menu(level, rounds); m.put(m.user + 0x374, seen); flag(m, m.app + 0x9E4, trial); player or m.put(m.app + 0x94C, 0); flag(m, s + 0x151, force); r = m.alloc(0xA0); t = m.alloc(0x60 * 8); m.put(r + 0x58, t); box = m.alloc(8); m.put(m.app + 0x940, box); m.put(box + 8, m.alloc(4)); m.put(m.u32(box + 8), r); m.put(s + 0xF4, 0); colours = {}; white = m.alloc(16); note(m, GROUPOF, "group"); note(m, TRACK, "", 0)
        vt = table(m, {0x88: (8, lambda x: colours.__setitem__(x.ecx, x.i32(x.arg(1)) if x.arg(1) != 0x7AACA8 else "white") or 0), 0x90: (4, white)}); [m.put(m.u32(s + a), vt) for a in range(0xA8, 0xE4, 4)]
        for a in (0x72F8C0, 0x72F814, 0x72F75C, 0x72EE98): m.put(a, a)
        [flag(m, s + a, 1) for a in marks]; m.call(0x44E6F0, esi=s); b = lambda a: m.u32(s + a)
        return "".join(l if byte(m, b(a) + 0x64) and not byte(m, b(a) + 0x66) else "-" for l, a in (("a", 0xD0), ("s", 0xCC), ("g", 0xD4), ("o", 0xC0))), {hex(a): colours.get(b(a)) for a in (0xAC, 0xB0, 0xD8)}, {0x72F8C0: "start", 0x72F814: "adventure"}[m.u32(b(0xA8) + 0xC8)], {0: "none", 0x72F75C: "almanac", 0x72EE98: "key"}.get(m.u32(t + 0x44))
    out = {l: go(l)[::3] for l in (1, 14, 15, 24, 25, 44, 45, 50)}; more = {"second adventure": go(1, 1)[0], "mode 71 seen": go(1, seen=1)[0], "trial": go(50, trial=1)[0], "no player": go(50, player=0)[0], "forced (0x151)": go(1, force=1)[0]}; marks = {hex(a): go(50, marks=(a,))[1:3] for a in (0xEC, 0xED, 0xEE, 0xEF)}
    return f"(almanac, store, garden, options; shadow) {out}; {more}; marks {marks}", [v[0] for v in out.values()] == ["---o", "---o", "a--o", "a--o", "as-o", "as-o", "asgo", "asgo"] and more["second adventure"] == "asgo" and more["mode 71 seen"] == "-s-o" and more["trial"][2] == "-"
@claim("almanac.md Almanac", "a click: a tap for the buttons, a stone for the closing one; another plant or zombie gets a new picture, the same one nothing", 1, True)
def z_card():
    def go(plant=-1, zombie=-1, over=None, off=0):
        m = world(); s = m.alloc(0x900); m.put(s + 0x190, m.app); m.put(m.app, table(m, {0xD8: (4, lambda x: x.log.append("tap" if x.arg(0) == 1 else "stone") or 0)})); m.put(0x72F65C, 1); m.put(0x72F258, 2); m.put(s + 0x1BC, 5, 6); note(m, PLANTAT, "", plant & 0xFFFFFFFF); note(m, ZOMBIEAT, "", zombie & 0xFFFFFFFF); note(m, NEWPLANT, "plant"); note(m, NEWZOMBIE, "zombie")
        for a in (0x194, 0x198, 0x19C, 0x1A0): b = m.alloc(0x140); m.put(s + a, b); a == over and (flag(m, b + 0x20, 1), off and flag(m, b + off, 1))
        m.log = []; m.call(0x4056A0, 10, 10, 1, ecx=s); return m.log
    out = {"nothing": go(), "another plant": go(plant=3), "the same plant": go(plant=5), "another zombie": go(zombie=3), "the same zombie": go(zombie=6), **{hex(a): go(over=a) for a in (0x194, 0x198, 0x19C, 0x1A0)}, "off": go(over=0x198, off=0x22), "hidden": go(over=0x1A0, off=0x105)}
    return f"{out}", out["another plant"] == ["plant", "tap"] and out["another zombie"] == ["zombie", "tap"] and not any(out[k] for k in ("nothing", "the same plant", "the same zombie", "off", "hidden"))
@claim("music.md Sounds", "a sound: ten recordings at most, eight places, not again within ten updates unless it repeats, kinds with flag 2 only once and counted, never the same recording twice in a row with flag 16", 3)
def z_plays():
    m = world(); original(m, 0x5237C0); original(m, 0x523780); m.put(0x731C94, 104); m.put(0x731C90, 0x727198); rows = 0x727198; face = m.alloc(16); m.put(face, table(m, {0x10: (8, lambda x: x.log.append("pitch") or 0), 0x1C: (8, lambda x: x.log.append(("repeats" if x.arg(0) & 255 else "once")) or 0), 0x14: (8, 0)})); mgr = m.alloc(16); m.put(mgr, table(m, {0x20: (4, lambda x: (x.log.append(x.arg(0)), m.there and face)[1])})); m.put(0x731CDC, m.app); m.put(m.app + 0x514, mgr); note(m, FREED); note(m, SETVOL, "volume"); m.there = 1; sounds = m.alloc(0xA4 * 104)
    def fresh(): m.write(sounds, bytes(0xA4 * 104))
    def play(kind, pitch=0.0): m.log = []; m.call(0x5237C0, pitch, eax=kind, ecx=sounds); return list(m.log)

    [m.put(a, a) for k in range(104) for i in range(10) if (a := m.u32(rows + 52 * k + 8 + 4 * i))]; listed = lambda k: len([1 for i in range(10) if m.u32(rows + 52 * k + 8 + 4 * i)])
    fresh(); m.put(m.app + 0x4E4, 1000); a = play(12); m.put(m.app + 0x4E4, 1009); b = play(12); m.put(m.app + 0x4E4, 1010); c = play(12); n = 2
    for i in range(12): m.put(m.app + 0x4E4, 1020 + 10 * i); n += bool(play(12))
    fresh(); once = [bool(play(14)), bool(play(14))], m.i32(sounds + 0xA4 * 14 + 4); fresh(); m.put(m.app + 0x4E4, 2000); k3 = [bool(play(49)), bool(play(49))]
    twice = {}
    for k in (95, 12):
        last = None; same = 0
        for i in range(60): m.write(sounds + 0xA4 * k, bytes(0xA0)); r = play(k); same += r[0] == last; last = r[0]
        twice[k] = same
    fresh(); m.there = 0; none = play(12), m.i32(sounds + 0xA4 * 12 + 4); m.there = 1; fresh(); vol = {k for k in range(104) if "volume" in play(k)}; fresh(); rep = {k for k in range(104) if "repeats" in play(k)}; fresh(); p = "pitch" in play(3, 2.0), "pitch" in play(4, 0.0)
    return f"at 1000 {bool(a)}, 1009 {bool(b)}, 1010 {bool(c)}; places taken at last {n}; kind 14 twice {once}; kind 49 twice in one update {k3}; the same recording twice in a row, of 60: {twice} with {listed(95)} and {listed(12)} recordings; not to be had: {len(none[0])} asked, places taken {none[1]}; volume {vol}, repeats {rep}; pitch only when asked {p}", bool(a) and b == [] and bool(c) and n == 8 and once[1] == 2 and k3 == [True, True] and twice[95] == 0 < twice[12] and vol == {59} and rep == {14, 33, 49}
@claim("dialogs.md Numbers", "57: the first button takes the files from disk, the second the cloud's; the third neither, and it is asked again no more", 1, True)
def z_cloud():
    def go(answer): m, s = menu(); texts(m); box = m.alloc(0x200); m.put(box, table(m, {0x12C: (4, answer)})); m.put(m.app, table(m, {0x120: (24, lambda x: x.log.append(f"dialog {x.arg(0)}") or box)})); flag(m, m.app + 0xA14, 0); note(m, PLAYERS, lambda x: f"list from disk {x.arg(0)}", pop=4); note(m, UP, "to the cloud"); note(m, KEEPCLOUD, "cloud kept"); m.log = []; m.call(0x458C00, m.app); return m.log, byte(m, m.app + 0xA14)
    out = {n: go(n) for n in (1000, 1001, 1002, 1003)}; return f"{out}", out[1000][0][-1] == "to the cloud" and out[1001][0][-1] == "cloud kept" and out[1002] == (["dialog 57"], 1)
@claim("screens_detail.md Main menu", "the player's sign: opening, waiting for a player, falling, done; the message after the first finished adventure; clouds, grass and the slide to the side", 2)
def z_sign():
    def fresh(player=1, trophy=0, first=0):
        m, s = menu(); r = animated(m, s); note(m, 0x44F780); note(m, NEWDAY); note(m, 0x44EB50, "leaves"); note(m, 0x4541B0, "saved"); note(m, 0x455530, lambda x: f"asks {x.arg(0) if x.arg(0) < 99 else x.eax if x.eax < 99 else '?'}", 1); note(m, 0x455A80, "asks for a name"); note(m, 0x47BC70, "sign falls"); m.write(0x731C39, b"\0"); player or m.put(m.app + 0x94C, 0); flag(m, s + 0x150, trophy); m.put(m.user + 0x368, first); [m.put(s + 0xF8 + 4 * i, i + 1) for i in range(6)]; m.put(s + 0x134, 7); m.put(s + 0x13C, 9999); m.put(s + 0x140, 0); return m, s, r
    def sign(playing, **k):
        m, s, r = fresh(**k); m.log = []; out = []
        for over in playing: m.put(r + 0x5C, over); tick(m, s); out.append(m.i32(s + 0x140))
        return out, [x for x in m.log if x in ("leaves", "saved", "asks for a name", "sign falls") or x[:4] == "asks"], [byte(m, m.u32(s + a) + 0x65) for a in (0xA8, 0xCC, 0xC4)]
    out = {"player": sign((0, 0, 1, 0, 0, 1)), "no player": sign((0, 1, 0), player=0), "trophy, message": sign((0, 1), trophy=1, first=1)}
    m, s, r = fresh(player=0); m.put(s + 0x140, 1); m.open = 5; tick(m, s); held = m.i32(s + 0x140); m.open = 0; tick(m, s); freed = m.i32(s + 0x140)
    m, s, r = fresh(); m.put(s + 0x140, 3); [m.put(s + 0x110 + 4 * i, 3) for i in range(6)]; [m.put(r + 0xA0 * (i + 1) + 0x5C, 1) for i in range(6)]; seen = set(); waits = []; started = 0
    for _ in range(3): tick(m, s)
    started = [m.i32(r + 0xA0 * (i + 1) + 0x5C) for i in range(6)]; speed = m.f32(r + 0xA0 + 8)
    for _ in range(40):
        for i in range(6): m.put(r + 0xA0 * (i + 1) + 0x5C, 1); m.put(s + 0x110 + 4 * i, 0)
        tick(m, s); waits += [m.i32(s + 0x110 + 4 * i) for i in range(6)]
    grass = []; rate = []
    for _ in range(80): m.put(s + 0x13C, 1); tick(m, s); grass.append(m.i32(s + 0x13C)); rate.append(m.f32(r + 0xA0 * 7 + 8))
    m, s, r = fresh(); m.put(s + 0x140, 3); path = []; m.put(s + 0x154, 75, 0, 0, -800, 0)
    m.put(s, table(m, {0xA4: (8, lambda x: path.append(x.i32(x.esp + 4)) or 0), 0x44: (0, 0)}))
    for _ in range(80): tick(m, s)
    return f"(sign's state, done, buttons on) {out}; dialog open {held}, closed {freed}; clouds started after 3 {started} at speed {speed}, next pause {min(waits)} to {max(waits)}; grass again after {min(grass)} to {max(grass)}, speed {round(min(rate), 1)} to {round(max(rate), 1)}; slide in {len(path)}: {path[:2]} to {path[-2:]}", out["player"][0] == [0, 0, 2, 2, 2, 3] and out["no player"][1] == ["asks for a name", "sign falls"] and held == 1 and freed == 2 and "saved" in out["trophy, message"][1] and len(path) == 75 and path[-1] == -800 and min(waits) >= 2000 and max(waits) <= 4000 and min(grass) >= 200 and max(grass) <= 400
HEADFONT, LINEFONT, DIALOGCOLOUR, RGBSET, RESIZE, COVER = 0x55B890, 0x55B8F0, 0x55B690, 0x5503D0, 0x55C400, 0x45DBD0
@claim("dialogs.md The common part", "the kinds: which buttons with which numbers; their places in dialogs of any width", 2, True)
def z_frame():
    def make(kind):
        m, s = menu(); d = m.alloc(0x300); texts(m); made = []; got = []; vt = table(m, {0xA0: (16, lambda x: got.append(args(x, 4)) or 0)})
        for a in (0x405F00, LOOKUP, DIALOG, HEADFONT, LINEFONT, DIALOGCOLOUR, RGBSET, CURSOR, COLOUR4): note(m, a)
        for a, v in ((COLOUR, 0), (COLOUR4, 0), (COVER, m.alloc(0x100))): note(m, a, "", v or m.alloc(16))
        def button(x): b = m.alloc(0x200); m.put(b, vt); made.append(x.arg(0) if x.arg(0) in (1000, 1001) else x.arg(1) if x.arg(1) in (1000, 1001) else x.arg(2)); x.ret(b, pops(MAKEBUTTON))
        m.replace(MAKEBUTTON, button); note(m, LAYOUT, lambda x: args(x, 3)); m.log = []; m.call(0x45CB20, d, m.app, 7, 1, 0, 0, kind, ecx=0, edi=0); m.wide = [x for x in m.log if isinstance(x, tuple)]; return m, d, made, got
    all_ = {k: make(k) for k in range(5)}; kinds = {k: v[2] for k, v in all_.items()}; wide = {k: v[0].wide for k, v in all_.items()}; places = {}
    for k in (1, 3, 4):
        for w in (300, 400, 500):
            m, d, made, got = make(k); note(m, RESIZE, "", 0)
            for a, w_, h in ((0x72ECA8, 36, 46), (0x72F590, 46, 46), (0x72EC4C, 35, 46)): i = m.alloc(0x40); m.put(i + 0x24, w_, h); m.put(a, i)
            m.put(d + 0x48, w, 250); m.put(d + 0x128, 60, 0, 0, 0); m.put(d + 0x138, 36, 35, 46, 36); c = m.u32(d + 0x174); m.put(c + 0xA4, 0); got.clear(); m.call(0x45D5B0, 0, 0, w, 250, ecx=d); places[k, w] = list(got)
    return f"numbers by kind {kinds}; asked of the layout {wide}; (x, y, width, height) by kind and width {places}", kinds == {0: [], 1: [1000, 1001], 2: [1000, 1001], 3: [1000, 1001, 1001], 4: [1000]}
STRETCH, LINEAR, FILL, PAGE, NEWONES, COUNT, EVERY, NEWPACKET, BIGTROPHY = 0x59F790, 0x59EB60, 0x59EB80, 0x4085D0, 0x4089C0, 0x45B460, 0x45B510, 0x408790, 0x520BC0
@claim("screens_detail.md Award", "what the screen shows: by the level now reached a thing, a letter or the new plant; in the other modes a trophy and a text by the number of trophies; gold with all", 2)
def z_award():
    things = {0x72EDC0: "shovel", 0x72F5E0: "almanac", 0x72F5F0: "keys", 0x72F0C0: "store", 0x72ECD8: "watering can", 0x72EB4C: "trophy", 0x72EE50: "letter 1", 0x72EBB4: "letter 2", 0x72F1FC: "letter 3", 0x72ECC4: "letter 4", 0x72ECAC: "letter 5", 0x72EE4C: "help", 0x72F470: "credits letter"}
    grounds = {0x72F3FC: "day", 0x72F874: "night", 0x72F234: "boss"}
    def go(level=1, rounds=0, mode=0, kind=0, count=0, every=0, page=0):
        m, s = menu(level, rounds); s = m.alloc(0x200); m.put(m.app + 0x918, mode); m.put(s + 0xB0, m.app); m.put(s + 0xB8, kind); flag(m, s + 0xD8, page); g = paper(m); texts(m); seen = []; words = []
        for a in list(things) + list(grounds): i = m.alloc(0x40); m.put(i + 0x24, 100, 100); m.put(a, i)
        back = {m.u32(a): n for a, n in {**things, **grounds}.items()}; draw = lambda pop: lambda x: (seen.append(next((back[v] for v in (x.arg(0), x.eax, x.ecx, x.edx) if v in back), "?")), x.ret(0, pop)); m.replace(IMAGE, draw(pops(IMAGE))); m.replace(STRETCH, draw(pops(STRETCH))); m.replace(0x405F00, lambda x: (words.append(x.arg(0)), x.ret(x.ecx, pops(0x405F00)))); font = m.alloc(0x40); m.put(font, table(m, {0x1C: (4, 40), 0x28: (24, 0)})); m.put(0x72F760, font)
        for a in (LINEAR, FILL, CENTRED): note(m, a)
        shade = []; m.replace(COLOUR4, lambda x: (shade.append(args(x, 3)), x.ret(ink, pops(COLOUR4)))); ink = m.alloc(16)
        note(m, PAGE, "page"); note(m, NEWONES, "achievements"); note(m, COUNT, "", count); note(m, EVERY, "", every); note(m, NEWPACKET, "new plant"); note(m, 0x44C3B0); note(m, BIGTROPHY, "sunflower"); m.log = []; m.call(0x408FA0, g, ecx=s); return [x for x in seen if x != "?"] + [x for x in m.log if x != "page"] + [{(0, 0, 0): "from black", (255, 255, 255): "from white"}[shade[-1]]], words[:1]
    levels = {l: go(l)[0] for l in (2, 5, 10, 15, 20, 25, 30, 35, 40, 45, 50)}; levels["1 later"] = go(1, 1)[0]; levels["5 later"] = go(5, 1)[0]
    kinds = {"before the credits": go(kind=1)[0], "help": go(kind=2)[0], "achievements": go(page=1)[0]}; word = {(mo, c): go(9, 1, mo, count=c) for mo, c in ((1, 7), (1, 8), (1, 9), (1, 10), (16, 17), (16, 18), (16, 19), (51, 3), (61, 3))}; group = {}
    for k, v in word.items(): group.setdefault(v[1][0], []).append(k)
    return f"{levels}; {kinds}; (mode, trophies) with the same text {list(group.values())}, all with {set(map(tuple, (v[0] for v in word.values())))}; all trophies {go(9, 1, 16, every=1)[0]}", levels[5] == ["shovel", "from white"] and levels[10] == ["day", "letter 1", "from black"] and levels[50][1] == "letter 5" and [(1, 7)] in group.values() and [(1, 8), (1, 9)] in group.values() and [(16, 17)] in group.values()
CELAT, LOCKED, WON, FORMATCOUNT, TOSTRING = 0x5A03E0, 0x4325E0, 0x459940, 0x45B360, 0x405ED0
@claim("screens_detail.md Lists of modes", "a button's picture: empty frame, lock, trophy, flags, longest streak; the one that is being unlocked; brightness", 2, True)
def z_game():
    names = {0x72F108: "frame lit", 0x72ECDC: "frame", 0x72F4C8: "trophy", 0x72F31C: "empty", 0x72EF98: "lock open", 0x72F374: "lock", 0x72F49C: "survival picture", 0x72F1A4: "game picture"}
    def go(index, record=0, won=0, lock=0, dark=0, shown=1, over=0, page=1, unlocking=None, left=0):
        m, s = menu(); s = m.alloc(0x400); m.put(s + 0x1D8, m.app); m.put(s + 0x1E0, page); m.put(s + 0x1F0, 0xFFFFFFFF); b = m.alloc(0x200); m.put(s + 0xB8 + 4 * index, b); m.write(b + 0x64, bytes([shown])); flag(m, b + 0x66, dark); flag(m, b + 0x69, over); m.put(m.user + 0x5C + 4 * index, record); g = paper(m); seen = []; ink = []; fade = []; m.replace(COLOUR4, lambda x: (fade.append(x.arg(3)), x.ret(x.ecx, pops(COLOUR4))))
        if unlocking: m.put(s + 0x1E8, unlocking, left, index)
        for a in names: m.put(a, a)
        def draw(pop): return lambda x: (seen.append(next((names[v] for v in (x.eax, x.edi, x.edx, x.ecx, x.arg(0), x.arg(1)) if v in names), "?")), x.ret(0, pop))
        for a in (IMAGE, SCALED, CELAT): m.replace(a, draw(pops(a)))
        note(m, LOCKED, "", lock); note(m, WON, "", won); texts(m); m.replace(COLOUR, lambda x: (ink.append(args(x, 3)), x.ret(x.ecx, pops(COLOUR)))); short = lambda x: (x.write(x.esi, x.read(string(x, "ab"), 0x1C)), x.ret(x.esi, pops(TRANSLATE))); m.replace(TRANSLATE, short); note(m, CENTRED, "words"); note(m, WRAPPED, "streak"); note(m, FORMATCOUNT, "flags", lambda x: 0); note(m, TOSTRING); m.log = []; m.call(0x432650, s, g, index); return seen, sorted(set(x for x in m.log if x != "words")), ink[:1], fade[-1] if fade else None
    rows = {}
    for i in range(72): rows.setdefault(m_mode(i), i)
    out = {"open": go(rows[16]), "won": go(rows[16], 1, 1), "played, not won": go(rows[16], 1), "survival, flags": go(rows[1], 3, page=0), "survival, won": go(rows[1], 5, 1, page=0), "endless vases": go(rows[60], 4), "endless zombies": go(rows[70], 4), "endless, none": go(rows[60]), "next to open": go(rows[17], lock=1, dark=1), "later ones": go(rows[17], lock=2, dark=1), "pointed at": go(rows[16], over=1), "other page": go(rows[16], shown=0), "shaking": go(rows[17], unlocking=1, left=50), "lock open": go(rows[17], unlocking=2, left=50)}; bright = {n: (lambda v: (v[2][0][0], v[3]))(go(rows[17], unlocking=2, left=n)) for n in (50, 40, 30, 25, 20, 10, 0)}
    return f"(pictures, texts, first colour, lock's strength) {out}; (picture, lock) by updates left {bright}", bright[25] == (255, 255) and bright[50][0] == 92 and out["other page"][0] == [] and out["later ones"][0] == ["empty"] and out["next to open"][0][-1] == "lock" and out["won"][0][-1] == "trophy" and "flags" in out["survival, flags"][1] and "streak" in out["endless vases"][1] and out["lock open"][0][-1] == "lock open" and out["shaking"][0][-1] == "lock"
def m_mode(i): from survey import IMG, offset; return struct.unpack("<i", IMG[offset(0x72A370 + 24 * i):offset(0x72A370 + 24 * i) + 4])[0]
MOUSE = 0x44C830
@claim("almanac.md Made-up faces", "the picture maker: both slides last 180 updates; the button that finishes goes from one place to the other; what each step switches off; 100 faces are the end; places of a page", 2, True)
def z_steps():
    ALL = range(0xA4, 0xEC, 4)
    def fresh(step=0, saved=3, shown=0):
        m = world(); s = m.alloc(0x1000); mgr = m.alloc(16); moved = []; m.put(s, table(m, {0xC: (4, lambda x: x.log.append("colours on") or 0), 0x10: (4, lambda x: x.log.append("colours off") or 0), 0x118: (4, lambda x: x.log.append(x.arg(0)) or 0)})); m.put(s + 0xA0, m.app); vt = table(m, {0xC: (16, lambda x: moved.append(args(x, 2)) or 0), 0x58: (0, 0)})
        for a in (*ALL, 0xEC): b = m.alloc(0x200); m.put(s + a, b); m.put(b, vt)
        for a in (0x72EEE0, 0x72F044): i = m.alloc(0x40); m.put(i + 0x24, 60, 50, 1, 1); m.put(a, i)
        note(m, MOUSE); note(m, SYNC); m.put(s + 0xF5C, step, 180, shown); m.put(m.user + 0x4848, saved); m.moved = moved; m.log = []; return m, s
    slides = {}
    for step in (1, 2):
        m, s = fresh(step); note(m, SETSTEP); n = 0
        while m.i32(s + 0xF5C) == step and n < 400: m.call(0x532530, ecx=s); n += 1
        slides[step] = n, m.i32(s + 0xF5C), m.moved[0], m.moved[-1]
    off = {}
    for step, saved, shown in ((0, 3, 0), (1, 3, 0), (2, 3, 0), (3, 3, 0), (4, 100, 0), (4, 0, 0), (4, 1, 0), (4, 3, 0), (4, 3, 1), (4, 3, 2)):
        m, s = fresh(step, saved, shown); m.call(0x534690, eax=step, esi=s); off[step, saved, shown] = [hex(a) for a in ALL if byte(m, m.u32(s + a) + 0x22)], [x for x in m.log if isinstance(x, str)]
    m, s = fresh(); names = {}
    for step in (0, 3, 4):
        for a in ALL:
            m, s = fresh(step); [m.write(m.u32(s + b) + 0x20, b"\1\0\0" if b == a else b"\0\0\0") for b in ALL]; note(m, ITEMAT, "", 0xFFFFFFFF); m.call(0x533300, 0, 0, 0, ecx=s); r = [x for x in m.log if isinstance(x, int)]
            if r: names.setdefault(step, {})[hex(a)] = r[0]
    return f"slides (updates, then step, first and last place) {slides}; (step, saved, shown): off {off}; buttons by step {names}", [v[:2] for v in slides.values()] == [(180, 3), (180, 0)]
THIRSTY, DRAWALL, MOVEG, CELL, HAVE, DRAWWORDS = 0x52CCF0, 0x47ADF0, 0x59FC90, 0x520960, 0x559D70, 0x59F130
@claim("screens_detail.md Main menu", "level on the stone: area and number, in the trial 3-4 from level 25 on; silver trophy, gold with 48; the bubble only with a thirsty plant and the garden open", 2)
def z_stone():
    def go(level, rounds=0, trial=0, start=0, thirsty=0, garden=1, trophy=0, count=0, player=1, over=0):
        m, s = menu(level, rounds); r = animated(m, s); m.put(s + 0x144, level); flag(m, m.app + 0x9E4, trial); flag(m, s + 0xEF, start); m.write(m.u32(s + 0xD4) + 0x64, bytes([garden])); flag(m, s + 0x150, trophy); flag(m, m.u32(s + 0xA8) + 0x68, over); player or m.put(m.app + 0x94C, 0); c = m.alloc(0x200); m.put(m.u32(s + 0xA8) + 0x78, c, c + 0x60); g = paper(m); texts(m); cells = []
        note(m, THIRSTY, "", thirsty); note(m, COUNT, "", lambda x: count if x.arg(0) == 0 else 0); m.put(0x72F84C, 1); flag(m, m.app + 0x11C, 0); [note(m, a) for a in (LINEAR, CLIPRECT, NOCLIP, DRAWALL, MOVEG)]; note(m, IMAGE, "picture"); f = lambda v: round(struct.unpack("<f", struct.pack("<I", v & 0xFFFFFFFF))[0])
        m.replace(CELL, lambda x: (cells.append((x.arg(3), f(x.arg(1)) + 10000, f(x.arg(2)) + 10000)), x.ret(0, pops(CELL)))); m.log = []; m.call(0x44F070, g, ecx=s); return cells, m.log.count("picture")
    out = {l: [c[0] for c in go(l)[0]] for l in (1, 9, 10, 11, 20, 24, 25, 50)}; trial = {(l, r): [c[0] for c in go(l, r, 1)[0]] for l, r in ((24, 0), (25, 0), (1, 1))}
    trophy = {c: go(9, 1, trophy=1, count=c)[0][-1] for c in (47, 48)}; bubble = {(t, g): go(9, thirsty=t, garden=g)[1] for t in (0, 1) for g in (0, 1)}
    return f"cells by level {out}, trial {trial}; places {go(9)[0]}, of 10 {go(10)[0]}, pressed {go(9, over=1)[0]}; before the first level {go(1, start=1)[0]}; no player {go(9, player=0)}; trophy by number {trophy}; bubble (thirsty, garden) {bubble}", list(bubble.values()) == [0, 0, 0, 2] and trial[24, 0] == [3, 4] == trial[25, 0] == trial[1, 1]
@claim("dialogs.md The common part", "a picture button: pressed, under the pointer, off, fading in, and what is taken when a picture is missing", 1, True)
def z_picture():
    def go(over=0, down=0, off=0, turned=0, fade=0.0, have=(1, 2, 3, 4), hidden=0):
        m = world(); b = m.alloc(0x200); g = paper(m); drawn = []; m.put(b, table(m, {0x118: (20, lambda x: drawn.append(next((v for v in args(x, 5) if v in (1, 2, 3, 4)), None)) or 0)})); font = m.alloc(0x40); m.put(font, table(m, {0x1C: (4, 40), 4: (0, 12)})); m.put(b + 0xC4, font); c = m.alloc(0x100); m.put(b + 0x78, c, c + 0x60); m.put(b + 0x40, 0, 0, 100, 40); m.put(b + 0x154, 1, 1)
        for a, v in ((0x69, over), (0x68, down), (0x66, off), (0x118, turned), (0x119, hidden)): flag(m, b + a, v)
        m.write(b + 0x120, struct.pack("<d", fade)); [m.put(b + a, n if n in have else 0) for n, a in ((1, 0xC8), (2, 0xCC), (3, 0xD0), (4, 0xD4))]; note(m, HAVE, "", lambda x: int(x.eax != 0 if x.eax < 9 else 1)); words = []; m.replace(DRAWWORDS, lambda x: (words.append(args(x, 3)[1:]), x.ret(0, pops(DRAWWORDS)))); m.call(0x44CCA0, g, ecx=b); return drawn, words
    out = {"plain": go(), "pointer": go(over=1), "pressed": go(1, 1), "held, pointer gone": go(0, 1), "off": go(1, 1, 1), "turned round": go(turned=1), "half faded": go(fade=0.5), "fully faded": go(fade=1.0), "pressed, no such picture": go(1, 1, have=(1, 2)), "pressed, only one": go(1, 1, have=(1,)), "off, no such picture": go(0, 0, 1, have=(1,)), "pointer, only one": go(1, have=(1,)), "hidden": go(hidden=1)}
    return f"1 plain, 2 lit, 3 pressed, 4 off; (pictures, place of the words) {out}", out["plain"][0] == [1] and out["pointer"][0] == [2] and out["pressed"][0] == [3] and out["off"][0] == [4] and out["half faded"][0] == [1, 2] and out["hidden"] == ([], [])
@claim("almanac.md Made-up faces", "a page: 18 places in six columns and three rows, 17 parts and one that clears, on the last page behind the last part; none for the background; pictures made to fit", 1)
def z_page():
    tables = {1: (0x7249F0, 12), 2: (0x724540, 14), 3: (0x724BD0, 15), 4: (0x724180, 24), 5: (0x723F00, 16), 6: (0x724770, 16), 7: (0x724E28, 14), 8: (0x725058, 5)}
    def go(choice, size=(30, 20)):
        rows, n = tables[choice]; m = world(); s = m.alloc(0x1000); count = m.alloc(4); m.put(count, n); m.put(s + 0x48, 800); m.put(s + 0xF8, 5); m.put(s + 0xF04, 4); m.put(s + 0xF10, choice); note(m, SYNC); bg = m.alloc(0x40); m.put(bg + 0x24, 60, 50, 1, 1); m.put(0x72F044, bg); pic = m.alloc(0x40); m.put(pic + 0x24, *size, 1, 1); hold = m.alloc(4); m.put(hold, pic); [m.put(rows + 40 * i, hold) for i in range(n)]
        m.call(0x533790, rows, eax=count, esi=s); total = m.i32(s + 0xFC); out = [(m.i32(s + 0x104 + 28 * i) != 0, *(m.i32(s + 0x108 + 28 * i + 4 * j) for j in range(6))) for i in range(total)]; return total, out, m.i32(s + 0xF4), m.i32(s + 0xF0)
    r = {c: go(c) for c in tables}; clears = {c: [i for i, p in enumerate(v[1]) if not p[0]] for c, v in r.items()}; xs = sorted({p[1] for p in r[4][1]}); ys = sorted({p[2] for p in r[4][1]}); fit = {z: go(3, z)[1][0][3:] for z in ((30, 20), (100, 20), (20, 100), (100, 100), (200, 100))}
    return f"by choice (places, pages) {({c: (v[0], v[2]) for c, v in r.items()})}; those that clear {clears}; columns {xs}, rows {ys}; (offset, size) of pictures of a size in 60 x 50 with 4 free {fit}", len(xs) == 6 and len(ys) == 3 and clears[8] == [] and clears[4] == [17, 25] and r[4][2] == 2 and clears[1] == [12]
@claim("screens_detail.md Credits", "the entry for a moment of the song: the frame of the scene, from 0, 402 and 787 on; before the first and after the last", 1, True)
def z_entry():
    m = world(); s = m.alloc(0x200); m.put(s + 0xA8, m.app); r = m.alloc(0xA0); box = m.alloc(8); m.put(m.u32(m.app + 0x940) + 8, box); m.put(box, r); t = m.alloc(16); track = m.alloc(16); m.put(r + 0xC, t); m.put(t, track); m.put(track + 8, 401); here, next_, share = m.alloc(4), m.alloc(4), m.alloc(4)
    def go(scene, at): m.put(s + 0xAC, scene); m.put(s + 0xB4, 0); m.write(r + 4, struct.pack("<f", at)); m.call(0x438F00, ecx=s, edi=next_, ebx=here, esi=share); row = lambda v: (v - 0x7292A8) // 16 if v else None; return row(m.u32(here)), row(m.u32(next_)), f32(m, share)
    out = {(scene, at): go(scene, at) for scene in (0, 1, 2, 3) for at in (0.0, 0.5, 1.0)}; frames = [m.f32(0x7292A8 + 16 * i) for i in range(268)]
    wanted = lambda scene, at: (lambda f: next((i - 1 for i, v in enumerate(frames) if v > f), 267))({0: 401 * at + 1, 1: 401 * at + 399, 2: 401 * at + 784}[scene]); return f"(scene, share of it): (entry, next, share of the way) {out}; entries from frame {frames[0]} to {frames[-1]}", out[0, 0.0][0] is None and out[3, 0.5] == (None, None, 0.0) and out[1, 0.5][0] == wanted(1, 0.5) and out[2, 0.5][0] == wanted(2, 0.5) and frames == sorted(frames)
HANDLE, ORDER, BURST, STOPTUNE, LEAVE, CLOSELIST, STARTMODE, LAYLIST, LEAVEAWARD, NEXTPAGE, CLOSEAWARD, MAINMENU, SETBODY = 0x460E80, 0x62DB90, 0x461410, 0x460E10, 0x454BF0, 0x454A40, 0x4541D0, 0x432460, 0x40A310, 0x40A1E0, 0x454830, 0x454630, 0x528FE0
@claim("music.md Drums", "a drum copy against the first: tempo 155 changed by one or two by the distance in rows, not from 129 rows on; not while the board is paused; fading down to a stop", 1, True)
def z_step():
    m = world(); music = m.alloc(0x80); bass = m.alloc(0x200); face = m.alloc(0x400); m.put(0x731D84, bass); rows = {}; out = {}; m.put(bass + 0xA8, m.alloc(16)); code = m.u32(bass + 0xA8); m.write(code, b"\xc3"); got = []; m.replace(code, lambda x: (got.append(args(x, 3)), x.ret(0, 12)))
    m.put(music, m.app); m.put(music + 4, face); vol = []; m.put(face, table(m, {0x38: (12, lambda x: vol.append(round(struct.unpack("<d", x.read(x.esp + 8, 8))[0], 2)) or 0)})); m.put(music + 0x1C, 155); m.replace(HANDLE, lambda x: x.ret(500, pops(HANDLE))); turn = [0]
    def order(x): turn[0] += 1; return rows[turn[0] % 2] << 16 | 7
    note(m, ORDER, "", order)
    for d in (0, 1, 2, 3, 128, 129, -1, -2, -3, -128, -129): turn[0] = 0; rows.update({1: 300, 0: 300 + d}); got.clear(); m.call(0x461360, 5, eax=music, edx=4); out[d] = got[0][2] if got else None
    kept = {}; seen = []; m.replace(BURST, lambda x: (seen.append("burst"), x.ret(0, pops(BURST)))); m.replace(0x461360, lambda x: (seen.append(x.arg(0)), x.ret(0, 4)))
    for name, board, paused, tune, copies in (("playing", 1, 0, 1, (5, 6)), ("paused", 1, 1, 1, (5, 6)), ("no board", 0, 0, 1, (5, 6)), ("one copy", 1, 0, 1, (5, -1)), ("no copy", 1, 0, 1, (-1, -1)), ("no tune", 1, 0, -1, (5, 6))): seen.clear(); m.put(m.app + 0x868, m.board if board else 0); flag(m, m.board + 0x17C, paused); m.put(music + 0xC, tune, *copies); m.put(music + 0x44, 0, 0); m.call(0x461810, eax=music); kept[name] = seen[:]
    note(m, STOPTUNE, "stop"); m.log = []; m.put(music + 0x44, 4, 4); left = 0
    while m.i32(music + 0x44) and left < 20: m.call(0x461810, eax=music); left += 1
    return f"rows ahead of the first: value set {out}; each update {kept}; fading over 4 updates: volumes {vol}, then {m.log}", out[0] == 155 and out[128] == 153 and out[129] is None and out[-3] == 157 and kept["paused"] == [] and vol == [0.75, 0.5, 0.25] and m.log == ["stop"]
@claim("screens_detail.md Lists of modes", "buttons: 100 takes the list away and goes to the menu, 200 to 271 modes 1 to 72, 300 to 303 pages", 1, True)
def z_numbers():
    out = {}
    for number, open_ in ((99, 1), (100, 1), (100, 0), (199, 1), (200, 1), (271, 1), (272, 1), (299, 1), (300, 1), (303, 1), (304, 1)):
        m = world(); s = m.alloc(0x400); m.put(s + 0x138, m.app); w = m.alloc(16); m.put(w, table(m, {})); m.put(m.app + 0x880, w if open_ else 0); mgr = m.alloc(16); m.put(m.app + 0x320, mgr); m.put(mgr, table(m, {0x10: (4, lambda x: x.log.append("taken off") or 0)})); m.put(m.app, table(m, {0x88: (4, lambda x: x.log.append("deleted later") or 0)}))
        note(m, LEAVE, "menu"); note(m, CLOSELIST, "list closed"); note(m, STARTMODE, lambda x: f"mode {next(v for v in (x.ecx, x.ebx, x.eax) if 0 < v < 100)} {args(x, 1)}"); note(m, LAYLIST, "laid out"); m.put(s + 0x140, 77); m.log = []; m.call(0x4334F0, number, ecx=s); out[number, open_] = m.log[:], m.i32(s + 0x140)
    return f"(button, list open): what is done, page {out}", out[99, 1] == ([], 77) and out[303, 1][1] == 3 and out[304, 1] == ([], 77)
@claim("screens_detail.md Award", "letting go of the mouse button: next level, next page and menu, only the first mouse button, only buttons that are pointed at, on and shown; which two go together", 1, True)
def z_letgo():
    def go(which, count=1, over=1, off=0, hidden=0):
        m = world(); s = m.alloc(0x200); m.put(s + 0xB0, m.app)
        for a in (0xA0, 0xA4, 0xA8): b = m.alloc(0x200); m.put(s + a, b); m.write(b + 0x20, bytes([over and a in which, 0, off])); flag(m, b + 0x105, hidden)
        note(m, LEAVEAWARD, "on"); note(m, NEXTPAGE, "page"); note(m, CLOSEAWARD, "closed"); note(m, MAINMENU, "menu"); m.log = []; m.call(0x40A620, 1, 1, count, ecx=s); return m.log
    out = {"next": go([0xA0]), "page": go([0xA8]), "menu": go([0xA4]), "right button": go([0xA0], -1), "double": go([0xA0], 2), "off": go([0xA0, 0xA4, 0xA8], off=1), "hidden": go([0xA0, 0xA4, 0xA8], hidden=1), "beside": go([], over=0)}
    return f"{out}", out["next"] == ["on"] and out["menu"] == ["closed", "menu"] and out["off"] == out["hidden"] == out["beside"] == []
@claim("screens_detail.md Main menu", "the trophy's tooltip: where, silver or gold, places, none while dialog 48 is open or before a finished adventure", 1, True)
def z_tip():
    def go(x0=60, y0=300, rounds=1, every=0, dialog=0, shown=1, player=1, blink=0):
        m, s = menu(9, rounds); tip = m.alloc(0x100); m.put(s + 0x14C, tip); m.put(tip + 0x74, blink); flag(m, tip + 0x64, 1); flag(m, s + 0x150, shown); mgr = m.alloc(0x200); m.put(m.app + 0x320, mgr); m.put(mgr + 0x108, x0, y0); player or m.put(m.app + 0x94C, 0)
        old = table(m, {0x124: (4, dialog)}); m.put(m.app, old); note(m, EVERY, "", every); note(m, FORMATCOUNT, "gold"); note(m, SETBODY, "text"); m.log = []; m.call(0x44F780, s); return byte(m, tip + 0x64), m.log, m.i32(tip + 0x54), m.i32(tip + 0x58), m.i32(tip + 0x74)
    out = {"silver": go(), "gold": go(every=1), "no trophy": go(shown=0, blink=5), "before the adventure's end": go(rounds=0, blink=5), "no player": go(player=0), "dialog 48": go(dialog=1, blink=5)}; edge = {p: go(*p)[0] for p in ((49, 300), (50, 300), (134, 300), (135, 300), (60, 249), (60, 250), (60, 474), (60, 475))}
    return f"(shown, text, x, y, blinks left) {out}; at {edge}", list(edge.values()) == [0, 1, 1, 0, 0, 1, 1, 0] and out["silver"][2:4] == (20, 495) and out["gold"][2:4] == (32, 510)
FRAME, SPLIT, VECTOR, WORDS, DURATION, UPDATE, LOADSTEP, PLAYSCENE, PLAYTUNE, FORGET, TIMER, SETTIME, WIDGET, CURSOR, NAME, WORDSOF, SCALE = 0x59EC40, 0x528C10, 0x40A6B0, 0x59F130, 0x5FCD70, 0x43A9C0, 0x4380D0, 0x438FF0, 0x461020, 0x5CD4C0, 0x5FCD20, 0x43BDF0, 0x550990, 0x5E0480, 0x46E0A0, 0x46E320, 0x59FCC0
@claim("dialogs.md Tooltips", "place: centred, kept right of the left limit, within 800 and above the lower limit, on moved surfaces too; the warning black for 10 of every 20 updates", 1, True)
def z_tipdraw():
    def go(x0, y0, w=100, h=40, centred=0, left=0, low=600, moved=(0, 0), warn=0, blink=0, shown=1):
        m = world(); t = m.alloc(0x100); g = paper(m); m.write(g + 8, struct.pack("<2f", *moved)); m.put(t + 0x54, x0, y0, w, h); flag(m, t + 0x64, shown); flag(m, t + 0x65, centred); m.put(t + 0x68, left, low); m.put(t + 0x14, 0, 15); m.put(t + 0x4C, warn, 15); m.put(t + 0x74, blink); font = m.alloc(0x40); m.put(font, table(m, {0x1C: (4, 40), 4: (0, 12)})); m.put(0x72ECF0, font); m.put(0x72EF74, font)
        box = []; ink = []; hold = m.alloc(16); m.replace(FILL, lambda x: (box.append(args(x, 4)), x.ret(0, pops(FILL)))); note(m, FRAME); note(m, SPLIT); m.replace(VECTOR, lambda x: (x.put(x.arg(0), 0, 0, 0, 0, 0, 0), x.ret(x.arg(0), pops(VECTOR)))); note(m, WORDS); texts(m); m.replace(COLOUR, lambda x: (ink.append(args(x, 3)), x.ret(hold, pops(COLOUR)))); m.call(0x529160, t, ebx=g); return (box or [None])[0], ink
    out = {"plain": go(200, 100), "centred": go(200, 100, centred=1), "left of the limit": go(20, 100, left=50), "past the right": go(750, 100), "above": go(200, -5), "below": go(200, 590), "lower limit 300": go(200, 290, low=300), "moved surface": go(-50, -30, moved=(10, 20)), "moved, right": go(700, 590, moved=(10, 20)), "hidden": go(200, 100, shown=0)}
    warn = {b: go(200, 100, warn=5, blink=b)[1] for b in (0, 1, 9, 10, 19, 20, 29, 30)}
    return f"(x, y, width, height) {({k: v[0] for k, v in out.items()})}; warning by updates left {warn}", out["plain"][0] == (200, 100, 100, 40) and out["centred"][0] == (150, 100, 100, 40) and out["left of the limit"][0][0] == 50 and out["past the right"][0][0] == 700 and out["above"][0][1] == 0 and out["below"][0][1] == 560 and out["hidden"][0] is None and [len(v) for v in warn.values()] == [1, 2, 2, 1, 1, 2, 2, 1]
@claim("screens_detail.md Credits", "each step: as many updates as the clock is ahead, more than 10 s behind the next scene; one at a time with the names and while 0xf8 is set; the names start again below; nothing while paused", 1, True)
def z_clock():
    def go(count=5, scene=2, ahead=0.0, asleep=0, open_=1, hold=0, y=0.0, tall=300, share=0.5, over=0, tune=13):
        m = world(); s = m.alloc(0x200); m.put(s, table(m, {0x44: (0, 0)})); m.put(s + 0xA8, m.app); m.put(s + 0xD8, count); m.put(s + 0xDC, open_); flag(m, s + 0xF9, hold); flag(m, s + 0xF8, asleep); m.put(s + 0xAC, scene); b = m.alloc(0x200); m.put(s + 0xC0, b, b); flag(m, b + 0x69, over); m.put(b + 0x44, 554); r = m.alloc(0xA0); box = m.alloc(8); m.put(m.u32(m.app + 0x940) + 8, box); m.put(box, r); t = m.alloc(16); track = m.alloc(16); m.put(r + 0xC, t); m.put(t, track); m.put(track + 8, 401); m.put(s + 0xB4, 0); m.write(r + 4, struct.pack("<2f", share, 12.0)); music = m.alloc(0x40); m.put(m.app + 0x95C, music); m.put(music + 8, tune)
        at = {1: 57142, 2: 112000}.get(scene, 0) + share * 401 / 12 * 1000; m.write(s + 0x110, struct.pack("<f", y)); m.put(s + 0x114, tall); m.now = at + ahead
        code = m.alloc(32); cell = m.alloc(8); m.write(cell, struct.pack("<d", m.now)); m.write(DURATION, b"\xdd\x05" + struct.pack("<I", cell) + b"\xc3")
        for a, n in ((UPDATE, "update"), (LOADSTEP, "loads"), (PLAYSCENE, "scene"), (STOPTUNE, "stops"), (PLAYTUNE, "tune"), (FORGET, ""), (TIMER, "clock"), (SETTIME, lambda x: f"next scene {x.edi}"), (WIDGET, ""), (CURSOR, "pointer")): note(m, a, n)
        m.log = []; m.call(0x43A7C0, ecx=s); return [(k, m.log.count(k)) for k in dict.fromkeys(m.log)], m.f32(s + 0x110)
    clock = {a: go(ahead=a)[0] for a in (-50.0, 0.0, 4.0, 6.0, 25.0, 100.0, 9990.0, 10050.0)}; out = {"first step": go(0), "first step, other tune": go(0, tune=5), "first scene": go(scene=1, ahead=100.0), "scene 0": go(scene=0, ahead=100.0), "all at once off": go(asleep=1, ahead=100.0), "names": go(scene=3, y=10.0), "names at the end": go(scene=3, y=-420.25), "names just before": go(scene=3, y=-419.5), "nothing to play": go(open_=0), "held": go(hold=1), "held, over a button": go(over=1)}
    return f"updates by ms ahead {clock}; (done, place of the names) {out}", out["names"][1] == 9.75 and out["names at the end"][1] == 504.0 and out["nothing to play"][0][-1][0] == "pointer"
@claim("screens.md After a won level", "the plant of a level: eight in ten levels, up to number 40; the award shows that of the level before, double size", 1)
def z_plants():
    m = world(); given = {l: m.call(0x4592E0, eax=l) for l in range(1, 61)}; shown = {}
    for level in (2, 3, 4, 5, 6, 10, 11, 12, 15, 16, 21, 31, 41, 49, 51):
        m, s = menu(level); s = m.alloc(0x200); m.put(s + 0xB0, m.app); g = paper(m); texts(m); got = []; m.replace(NAME, lambda x: (got.append(x.ecx), x.ret(0, pops(NAME)))); note(m, 0x495D30, "packet"); note(m, 0x4085D0, "page"); note(m, WORDSOF, "words"); note(m, SCALE, "scale"); m.log = []; m.call(0x408790, g, ecx=s); shown[level] = got[0], tuple(m.log)
    return f"by level {given}; shown at the level reached {({k: v[0] for k, v in shown.items()})}, asked for {set(v[1] for v in shown.values())}", all(shown[l][0] == given[l - 1] for l in shown) and given[50] == 40 == given[60]
FIRSTREANIM, TEXTLINES, LEFTTEXT, RIGHTTEXT, GRAPHICS, NOGRAPHICS, PAUSE, RELEASE, ASKDIALOG, CLOSECREDITS, SETCLOCK = 0x406F90, 0x5282D0, 0x43C4E0, 0x43C5A0, 0x59E760, 0x59E8C0, 0x461AD0, 0x523A20, 0x455530, 0x454930, 0x43BDA0
@claim("credits_and_board_details.md Credits", "tongues: only those on a track whose number leaves 1 by four stay, through everything attached, only in animation 123", 1)
def z_tongue():
    m = world(); names = {n: string(m, n) for n in ("anim_tongue", "other")}
    def anim(kind, tracks, child=None):
        r = m.alloc(0xA0); t = m.alloc(16); rows = m.alloc(12 * 8); inst = m.alloc(0x60 * 8); m.put(r, kind); m.put(r + 0xC, t); m.put(t, rows, len(tracks)); m.put(r + 0x58, inst)
        for i, n in enumerate(tracks): p = m.alloc(16); m.write(p, n.encode() + b"\0"); m.put(rows + 12 * i, p); m.put(inst + 0x60 * i + 0x48, 5); m.put(inst + 0x60 * i + 0x40, child if child and i == child_at else 0)
        return r, inst
    def go(kind, number): r, inst = anim(kind, ["other", "anim_tongue"]); m.replace(FIRSTREANIM, lambda x: x.ret(0, pops(FIRSTREANIM))); m.call(0x43BD00, r, number); return [m.i32(inst + 0x60 * i + 0x48) for i in range(2)]
    child_at = -1; out = {n: go(123, n) for n in range(8)}; other = go(122, 0); child_at = 1; got = []
    for at in (1, 2): child, inside = anim(123, ["anim_tongue"]); child_at = at; r, inst = anim(5, ["other"] * 3, child); m.replace(FIRSTREANIM, lambda x: x.ret(m.u32(x.eax), pops(FIRSTREANIM))); m.call(0x43BD00, r, 0); got.append(m.i32(inside + 0x48))
    return f"(another part, the tongue) by number of the track {out}, in animation 122 {other}; hung on track 1 and 2 of another {got}", all(v == [5, 5 if n % 4 == 1 else -1] for n, v in out.items()) and other == [5, 5] and got == [5, -1]
@claim("credits_and_board_details.md Credits", "the scroll's lines: a heading centred without the right text, else both, the taller counts, each 8 closer", 1)
def z_lines():
    m = world(); g = paper(m); texts(m); places = []; tall = {}; font = m.alloc(0x40); m.put(font, table(m, {0x1C: (4, 100), 0x28: (24, lambda x: places.append(args(x, 6)[1:3]) or 0)})); m.put(0x72EF94, font); m.replace(TEXTLINES, lambda x: (x.ret(tall.get("n", 0), pops(TEXTLINES)))); m.write(g + 0x20, bytes(8))
    left, right = {}, {}
    def cell(v): p = m.alloc(0x1C); m.write(p + 4, v.encode() + b"\0"); m.put(p + 0x14, len(v), 15); return p
    out = {}; note(m, LEFTTEXT, "", lambda x: hl[0]); note(m, RIGHTTEXT, "", lambda x: hl[1])
    for name, text, hl in (("heading", "^a", (90, 90)), ("left taller", "a", (50, 20)), ("right taller", "a", (20, 50)), ("same", "a", (30, 30))): places.clear(); out[name] = m.call(0x43C660, g, 200, edx=cell(text), ebx=1000, eax=cell("b")) - 1000, places[:]
    s = m.alloc(0x2000); m.put(s + 0x118, 3); note(m, GRAPHICS); note(m, NOGRAPHICS); note(m, CLIPRECT); starts = []; m.replace(0x43C660, lambda x: (starts.append(x.ebx), x.ret(x.ebx + 40, pops(0x43C660)))); total = m.call(0x43C430, s)
    return f"height taken {({k: v[0] for k, v in out.items()})}, words placed {out['heading'][1]}; three lines of 40 begin at {starts}, in all {total}", {k: v[0] for k, v in out.items()} == {"heading": 29, "left taller": 50, "right taller": 50, "same": 30} and starts == [0, 32, 64]
@claim("screens_detail.md Credits", "pausing: once, sound and clock; menu leaves, else the song goes on from its place unless it was never stopped", 1, True)
def z_creditpause():
    def go(answer=1000, already=0, stopped=1, tune=13):
        m = world(); s = m.alloc(0x200); m.put(s + 0xA8, m.app); flag(m, s + 0xF9, already); music = m.alloc(0x80); m.put(m.app + 0x95C, music); m.put(music + 8, tune); m.put(music + 0x38, 111, 222); m.put(m.app, table(m, {0xD8: (4, lambda x: x.log.append("pause sound") or 0)})); m.write(DURATION, b"\xd9\xee\xc3")
        m.replace(PAUSE, lambda x: (x.log.append("music off"), flag(m, music + 0x40, stopped), x.ret(0, pops(PAUSE)))); note(m, RELEASE, lambda x: f"sound {x.eax} off"); note(m, ASKDIALOG, lambda x: "asks " + str([v for v in args(x, 7) if 0 < v < 100]), answer); note(m, CLOSECREDITS, "closed"); note(m, LEAVE, "menu"); note(m, PLAYTUNE, lambda x: f"music on from {x.ecx if x.ecx in (111, 222) else x.arg(0)}, {x.arg(0)}"); note(m, SETCLOCK, "clock"); m.log = []; m.call(0x43C210, s); return m.log, byte(m, s + 0xF9)
    out = {"goes on": go(), "menu": go(1001), "already paused": go(already=1), "music was off": go(stopped=0), "no tune": go(tune=-1)}
    return f"{out}", out["already paused"][0] == [] and "menu" in out["menu"][0] and "menu" not in out["goes on"][0]
TOCREDITS, LESSON, SHOPLINE, LETTERS, MAKEBUTTON, LAYOUT, FREEDONE, NEWDIALOG = 0x454870, 0x530DB0, 0x49C0E0, 0x405DD0, 0x44CB30, 0x45D0C0, 0x523710, 0x45CB20
@claim("screens.md How the screens follow each other", "what follows the award's next button: by kind, mode and level; the store at 25, 35 and 42, the almanac at 15; what the trial does at 25; nothing while dialog 4 is open", 2, True)
def z_onward():
    def go(level=9, rounds=0, mode=0, kind=0, dialog=0, trial=0, gone=0, seen=0):
        m, s = menu(level, rounds); s = m.alloc(0x200); m.put(s + 0xB0, m.app); m.put(s + 0xB8, kind); m.put(m.app + 0x918, mode); m.put(m.app, table(m, {0x124: (4, dialog)})); flag(m, m.app + 0x9E4, trial); m.put(m.user + 0x374, seen); shop = m.alloc(0x300); flag(m, shop + 0x246, gone); m.put(shop, table(m, {0x12C: (4, lambda x: x.log.append("waits") or 0)})); m.put(m.app + 0x868, m.board); b = m.alloc(0x200); m.put(m.board + 0x160, b)
        for a, n in ((CLOSEAWARD, "closed"), (TOCREDITS, "credits"), (MAINMENU, "menu"), (LESSON, "garden lesson")): note(m, a, n)
        note(m, 0x454970, lambda x: f"list {x.arg(0)}"); note(m, 0x454760, lambda x: f"award {x.arg(0)}"); note(m, 0x4541D0, lambda x: f"mode {x.arg(0)}"); note(m, 0x454A80, "store", shop); note(m, 0x454EC0, "almanac", shop); note(m, SHOPLINE, lambda x: f"line {x.arg(0)}"); m.log = []; m.call(0x40A310, s); return [x for x in m.log if x != "closed"], m.i32(m.user + 0x374), byte(m, b + 0x105)
    level = {n: go(n)[0] for n in (2, 15, 25, 35, 42, 45, 50)}; level.update({"1 later": go(1, 1)[0], "1 first": go(1)[0], "25, left by menu": go(25, gone=1)[0], "35, left by menu": go(35, gone=1)[0]})
    trial = {"25": go(25, trial=1), "25 again": go(25, trial=1, seen=1), "25, left by menu": go(25, trial=1, gone=1)}; mode = {n: go(9, 1, n)[0] for n in (1, 15, 16, 50, 51, 60, 61, 70)}; kind = {k: go(kind=k)[0] for k in (1, 2, 3)}
    return f"by level {level}; trial (done, player 0x374, menu button hidden) {trial}; by mode {mode}; by kind {kind}; dialog 4 open {go(dialog=1)[0]}", kind[1] == ["credits"] and kind[2] == ["menu"] and level[2] == ["mode 0"] and go(dialog=1)[0] == [] and trial["25"][1] == 1
@claim("screens_detail.md Award", "after new achievements: only those, the next level; else the award's own buttons; after the last level the letter before the credits", 1, True)
def z_after_new():
    def go(kind=0, level=9, rounds=0, mode=0, next_=1, menu_=1):
        m, s = menu(level, rounds); s = m.alloc(0x200); m.put(s + 0xB0, m.app); m.put(s + 0xB8, kind); m.put(m.app + 0x918, mode); m.put(m.app + 0x878, 0); m.put(s, table(m, {0xA0: (16, 0)})); m.put(m.app + 0xC0, 800, 600); flag(m, s + 0xD8, 1); m.write(s + 0xAC, bytes([next_, menu_]))
        for a in (0xA0, 0xA4, 0xA8): m.put(s + a, m.alloc(0x200))
        note(m, 0x4541D0, lambda x: f"mode {x.arg(0)}"); note(m, CLOSEAWARD, "closed"); note(m, 0x454760, lambda x: f"award {x.arg(0)}"); m.log = []; m.call(0x40A1E0, edi=s); return m.log, byte(m, s + 0xD8), [byte(m, m.u32(s + a) + 0x105) for a in (0xA0, 0xA4, 0xA8)]
    out = {"only achievements": go(3), "a present": go(), "without a menu button": go(menu_=0), "adventure done": go(level=1, rounds=1), "level 1 first": go(level=1), "another mode": go(level=1, rounds=1, mode=5)}
    return f"(done, page of achievements, next, menu, page button hidden) {out}", out["only achievements"][0] == ["mode 0"] and out["a present"] == ([], 0, [0, 0, 1])
@claim("dialogs.md A saved level", "the buttons: go on, and start anew or a new game by adventure or other mode", 1)
def z_continue():
    def go(mode):
        m = world(9, mode); d = m.alloc(0x400); m.put(m.app + 0x918, mode); texts(m); made = []; note(m, NEWDIALOG); note(m, LETTERS, ""); note(m, MAKEBUTTON, "", lambda x: (made.append(next((v for v in args(x, 3) if v in (0, 1)), None)), m.alloc(0x40))[1]); note(m, LAYOUT); m.call(0x436E40, d, m.app, ecx=m.app); return len(made), byte(m, d + 0x188), m.u32(d + 0x18C) != 0 and m.u32(d + 0x190) != 0
    out = {mode: go(mode) for mode in (0, 1, 60)}; return f"by mode (buttons made, large frame, both kept) {out}", all(v == (2, 1, True) for v in out.values())
@claim("music.md", "all sounds stopped: those that play in the eight places of each", 1, True)
def z_silence():
    m = world(); s = m.alloc(0xA4 * 110); m.put(0x731C94, 104); v = m.alloc(16); m.put(v, table(m, {4: (0, lambda x: x.log.append("stopped") or 0)})); note(m, FREEDONE); m.log = []
    for row in (0, 5, 103, 104):
        for place in (0, 7): m.put(s + 0xA4 * row + 0x14 * place, v, 1); flag(m, s + 0xA4 * row + 0x14 * place + 8, place == 7 or row == 5)
    m.call(0x523B80, eax=s); left = [(row, place) for row in (0, 5, 103, 104) for place in (0, 7) if m.u32(s + 0xA4 * row + 0x14 * place)]
    return f"stopped {m.log.count('stopped')}; left (sound, place; those of row 0 and 103 in place 0 are not marked as playing, 104 is past the end) {left}", m.log.count("stopped") == 4 and left == [(0, 0), (103, 0), (104, 0), (104, 7)]
SHOWPAGE, CLOSEBOOK, LETTERS, FROMC, LINES, FORMAT, TRANSLATE, REPLACE, LOOKUP, COPYPAPER, CLIPOF, READABLE, SAVEPLAYER, TOMAKER, MOUSEOVER, SETSTEP, PARTOF, HIDETRACKS, HASTRACK, SHOWTRACK, TRACKOF = 0x403AE0, 0x456790, 0x405DD0, 0x405F00, 0x5282D0, 0x607010, 0x527D50, 0x521A30, 0x527CA0, 0x59E6C0, 0x59FC60, 0x4054C0, 0x470430, 0x451A90, 0x44C830, 0x534690, 0x533DC0, 0x534DE0, 0x47B340, 0x47BA80, 0x47AFA0
def picked(m, s, places, which, off=0, hidden=0):
    """Buttons of our own at these places; only the one named is pointed at."""
    for a in places: b = m.alloc(0x200); m.put(s + a, b); m.write(b + 0x20, bytes([a == which, 0, off])); flag(m, b + 0x105, hidden)
@claim("almanac.md Almanac", "letting go: plants, zombies, close, back to the entrance; the wheel moves the text by 5, only over it and with a slider", 1)
def z_book():
    def go(which, off=0, hidden=0): m = world(); s = m.alloc(0xA00); m.put(s + 0x190, m.app); picked(m, s, (0x194, 0x198, 0x19C, 0x1A0), which, off, hidden); note(m, SHOWPAGE, lambda x: f"page {x.eax}"); note(m, CLOSEBOOK, "closed"); m.log = []; m.call(0x4055E0, 1, 1, 1, ecx=s); return m.log
    out = {n: go(a) for n, a in (("close", 0x194), ("index", 0x198), ("plants", 0x19C), ("zombies", 0x1A0))}; none = [go(0), go(0x194, 1), go(0x194, 0, 1), go(0x1A0, 1), go(0x198, 0, 1), go(0x19C, 1)]
    def wheel(turn, x0=500, y0=300, shown=1):
        m = world(); s = m.alloc(0xA00); m.put(s + 0x190, m.app); mgr = m.alloc(0x200); m.put(m.app + 0x320, mgr); m.put(mgr + 0x108, x0, y0); w = m.alloc(0x100); m.put(s + 0x1A4, w); flag(m, w + 0x64, shown); m.write(w + 0xB8, struct.pack("<d", 40.0)); got = []; m.put(w, table(m, {0x124: (8, lambda x: got.append(struct.unpack("<d", x.read(x.esp + 4, 8))[0]) or 0)})); m.put(s + 0x81C, 485, 309, 258, 230); m.call(0x4057D0, turn, ecx=s); return got
    turns = {t: wheel(t, 500, 320) for t in (1, 3, -1, 0)}; edge = {p: bool(wheel(1, *p)) for p in ((484, 320), (485, 320), (742, 320), (743, 320), (500, 308), (500, 309), (500, 538), (500, 539))}
    return f"{out}, off or hidden {none}; wheel, from 40 {turns}, without slider {wheel(1, 500, 320, 0)}; at {edge}", not any(none) and {t: turns[t] for t in (1, -1, 0)} == {1: [35.0], -1: [45.0], 0: []} and list(edge.values()) == [False, True, True, False] * 2
@claim("almanac.md Almanac", "the zombie's card: own or general text, own or general name; when the slider comes; the plant's recharge as a word, none and no cost for type 48", 2, True)
def z_cards():
    def common(m, s, tall):
        m.put(s + 0x190, m.app); g = paper(m); texts(m); words = []; w = m.alloc(0x100); m.put(w, table(m, {0x124: (8, 0), 0x80: (8, 0), 0x7C: (4, lambda x: words.append(f"slider {x.arg(0) & 255}") or 0), 0x144: (16, 0), 0x120: (8, 0)})); m.put(s + 0x1A4, w); font = m.alloc(0x40); m.put(font, table(m, {0x1C: (4, lambda x: wide[0]), 0x10: (0, 12)})); m.put(0x72F440, font); wide = [40]; m.wide = wide
        read = lambda a: x if (x := bytes(m.read(a, 60)).split(b"\0")[0].decode("latin1")).startswith("[") else ""; m.replace(LETTERS, lambda x: (read(x.arg(0)) and words.append(read(x.arg(0))), x.ret(x.ecx, pops(LETTERS)))); m.replace(FROMC, lambda x: (read(x.arg(0)) and words.append(read(x.arg(0))), x.ret(x.ecx, pops(FROMC)))); m.replace(LINES, lambda x: x.ret(tall, pops(LINES)))
        for a in (FORMAT, TRANSLATE, REPLACE, LOOKUP, COPYPAPER, CLIPOF, NOGRAPHICS, NAME): note(m, a)
        return g, words
    short = {"[NOT_ENCOUNTERED_YET_DESCRIPTION]": "general text", "[NOT_ENCOUNTERED_YET]": "general name", "[WAIT_TIME_SHORT]": "short", "[WAIT_TIME_LONG]": "long", "[WAIT_TIME_VERY_LONG]": "very long", "[COST]": "cost", "[WAIT_TIME]": "recharge"}; clean = lambda w: [short.get(x, x) for x in w if x in short or x.startswith("slider")]
    def zombie_(kind, readable=1, level=30, rounds=0, player=1, tall=20): m = world(); s = m.alloc(0xA00); g, words = common(m, s, tall); m.put(s + 0x1C0, kind); m.put(m.user + 0x50, level); m.put(m.user + 0x58, rounds); player or m.put(m.app + 0x94C, 0); note(m, READABLE, "", readable); m.call(0x403610, g, edi=s); return clean(words)
    def plant_(kind, tall=20, wide=40): m = world(); s = m.alloc(0xA00); g, words = common(m, s, tall); m.wide[0] = wide; m.put(s + 0x1BC, kind); m.call(0x402930, s, g); return clean(words), byte(m, s + 0x8FC)
    names = {(l, r): "general name" in zombie_(19, 1, l, r) for l, r in ((39, 0), (40, 0), (41, 0), (1, 1), (39, 1), (40, 1), (1, 2))}; tall = {t: zombie_(0, tall=t)[-1] for t in (79, 80, 81, 150)}; recharge = {}
    for k in range(48): recharge.setdefault(tuple(plant_(k)[0][:-1]), []).append(k)
    data = {k: m0.i32(0x72698C + 36 * k) for m0 in (world(),) for k in range(48)}; last = {w: plant_(1, wide=w)[1] for w in (134, 135)}
    return f"zombie readable {zombie_(0)}, not {zombie_(0, 0)}; general name for 19 at (level, adventures) {names}; slider by height of the text {tall}; plants {({k: runs(v) for k, v in recharge.items()})}, type 48 {plant_(48)}; cost and recharge side by side by width {last}", zombie_(0) == ["slider 0"] and all(("short" in k) == (data[p] == 750) and ("long" in k) == (data[p] == 3000) for k, v in recharge.items() for p in v)
@claim("dialogs.md Picture maker's terms", "the two buttons, accepting without the box, the arrow's pulse by 3", 1, True)
def z_terms():
    def go(which, ticked=1, open_=1, direct=0):
        m = world(); d = m.alloc(0x300); m.put(d + 0xA0, table(m, {8: (4, lambda x: x.log.append(f"button {x.arg(0)}") or 0)})); m.put(d + 0xF4, m.app); box = m.alloc(16); m.put(box, table(m, {0x11C: (0, ticked)})); m.put(d + 0xF8, box); m.put(m.app, table(m, {0x124: (4, open_), 0x134: (4, lambda x: x.log.append(f"closes {x.arg(0)}") or 0)})); picked(m, d, (0x19C, 0x1A0), which); note(m, SAVEPLAYER, "saved"); note(m, TOMAKER, "slides"); m.log = []
        m.call(0x536900, direct, ecx=d) if direct else m.call(0x5369D0, 1, 1, 1, ecx=d); return m.log, m.user and byte(m, m.user + 0x381), byte(m, d + 0x104)
    m = world(); d = m.alloc(0x300); picked(m, d, (0x19C, 0x1A0), 0); note(m, MOUSEOVER); run = []; flag(m, d + 0x1A4, 1); flag(m, d + 0x1A5, 1); [(m.call(0x536860, ecx=d), run.append(m.i32(d + 0x1A8))) for _ in range(200)]; flag(m, d + 0x1A4, 0); m.call(0x536860, ecx=d); still_ = m.i32(d + 0x1A8) == run[-1]
    out = {"over accept": go(0x19C)[0], "over back": go(0x1A0)[0], "accept": go(0, direct=501), "without the box": go(0, 0, direct=501), "back": go(0, direct=502), "back, closed": go(0, open_=0, direct=502), "other": go(0, direct=500)}
    return f"(done, accepted, arrow starts) {out}; strength of the arrow up to {max(run)} after {run.index(max(run)) + 1}, down to {min(run[90:])} after {run.index(min(run[90:]), 90) + 1}, still when off {still_}", max(run) == 255 and still_ and out["without the box"] == ([], 0, 1)
@claim("almanac.md Made-up faces", "a deleted face: the later ones move up; which is shown then; none left: choosing again", 1, True)
def z_delete():
    def go(count, shown):
        m = world(); s = m.alloc(0x1000); m.put(s + 0xA0, m.app); m.put(m.user + 0x4848, count); [m.put(m.user + 0x484C + 72 * i, 100 + i) for i in range(count)]; m.put(s + 0xF64, shown); note(m, SETSTEP, lambda x: f"step {x.eax}"); m.log = []; m.call(0x535760, edi=s); n = m.i32(m.user + 0x4848); return [m.i32(m.user + 0x484C + 72 * i) - 100 for i in range(max(n, 0))], m.i32(s + 0xF64), m.log
    out = {(c, k): go(c, k) for c, k in ((3, 0), (3, 1), (3, 2), (1, 0), (2, 1), (2, 5))}; return f"(faces, shown): (left, shown then, steps) {out}", out[3, 1][0] == [0, 2] and out[3, 0][0] == [1, 2]
@claim("almanac.md Made-up faces", "on the zombie: choices 2 to 7 only, each part's track shown and coloured, its lines with it if there are any", 1)
def z_dress():
    def go(line, colour):
        m = world(); z = m.alloc(0x200); face = m.alloc(72); [m.put(face + 4 * i, colour) for i in range(9)]; anim = m.alloc(0xA0); inst = m.alloc(0x60 * 16); m.put(anim + 0x58, inst); pool = m.alloc(0x20); m.put(m.u32(m.app + 0x940) + 8, pool); m.put(pool, anim); m.put(z + 0x148, 0); part = m.alloc(0x28); track = m.alloc(16); m.write(track, b"part\0"); m.put(part + 0x20, track, 0); asked = []; shown = []; m.replace(PARTOF, lambda x: (asked.append(x.i32(x.eax)), x.ret(part if x.i32(x.eax) != 5 else 0, pops(PARTOF))))
        note(m, HIDETRACKS); note(m, HASTRACK, "", line); m.replace(SHOWTRACK, lambda x: (shown.append(1), x.ret(0, pops(SHOWTRACK)))); note(m, TRACKOF, "", 3); m.call(0x5353A0, face, ecx=z, edx=m.app); return asked, len(shown), [m.i32(inst + 0x60 * 3 + 0x4C + 4 * i) for i in range(4)] == [m.i32((0x7AAB88 if colour == -1 else 0x7AA898 + 16 * colour) + 4 * i) for i in range(4)]
    out = {(l, c): go(l, c) for l in (0, 1) for c in (-1, 0, 47)}; return f"(lines, colour): (choices asked for, tracks shown with none for choice 5, right colour) {out}", all(v[0] == [2, 3, 4, 5, 6, 7] and v[1] == (10 if k[0] else 5) and v[2] for k, v in out.items())
BOOLEAN, EMPTY4, NEWPLAYER, SELECTUSER, DEPRESS, SELECTED, ASKDELETE, TORENAME = 0x5DDE30, 0x62FD00, 0x455A80, 0x4559A0, 0x55CAE0, 0x52B650, 0x455E90, 0x456250
@claim("screens_detail.md Title", "the logos: which first, fades in and out, both at the change; nothing but black before the pictures are there", 1, True)
def z_logos():
    def go(state, left=100, long=200, first=0, ended=0, ready=1):
        m = world(); s = m.alloc(0x200); m.put(s + 0xCC, state); m.put(s + 0xD0, left, long); flag(m, s + 0xD8, ended); flag(m, s + 0xD9, ready); flag(m, s + 0xC7, 1); m.put(s + 0x48, 800, 600); g = paper(m); texts(m); names = {}; seen = []; strong = []; m.log = []
        for n, a in (("maker", 0x72F850), ("partner", 0x72F544), ("title", 0x72EFC0)): i = m.alloc(0x40); m.put(i + 0x24, 200, 100); m.put(a, i); names[i] = n
        m.put(0x731CDC, m.app); note(m, BOOLEAN, "", first); note(m, EMPTY4); note(m, FROMC); note(m, LETTERS); note(m, LINEAR); note(m, FILL, "black"); m.replace(COLOUR4, lambda x: (strong.append(x.arg(3)), x.ret(x.ecx, pops(COLOUR4)))); m.replace(IMAGE, lambda x: (seen.append(next((names[v] for v in (x.arg(0), x.eax, x.ecx, x.edx) if v in names), "?")), x.ret(0, pops(IMAGE)))); m.call(0x49C460, g, ecx=s); return seen, strong, m.log.count("black")
    out = {"first": go(1), "first, partner's option": go(1, first=1), "second": go(2, left=10), "second, option": go(2, left=10, first=1), "change": go(2, 190), "change, option": go(2, 190, first=1), "loading, no pictures": go(3, ready=0), "loading": go(3), "start": go(0)}; fade = {n: go(1, n)[1] for n in (200, 175, 151, 150, 100, 50, 25, 0)}; fade2 = {n: go(2, n)[1] for n in (200, 183, 166, 165, 35, 18, 0)}; end = {n: go(1, n, ended=1)[1] for n in (100, 25)}
    return f"(pictures, strength, black) {out}; strength of the first by updates left {fade}, when a second follows {end}; of the second {fade2}", out["first"][0] == ["maker"] and out["loading, no pictures"] == ([], [], 1) and out["loading"][0] == ["title"]
@claim("dialogs.md Players", "a click on a name chooses it, two clicks take it, on the last line a new one; delete and rename only with a name chosen", 1, True)
def z_rows():
    def go(row, clicks, new=3): m = world(); d = m.alloc(0x300); lst = m.alloc(0x200); m.put(lst, table(m, {0x14C: (4, lambda x: x.log.append(f"chosen {x.arg(0)}") or 0)})); s = d + 0x18C; m.put(s + 8, lst); m.put(s + 0x14, new); m.put(s - 0x20, m.app); note(m, NEWPLAYER, "new"); note(m, SELECTUSER, "taken"); m.log = []; m.call(0x52B780, 0, row, clicks, ecx=s); return m.log
    def press(number, name): m = world(); d = m.alloc(0x300); s = d + 0xA0; m.put(s + 0xCC, m.app); note(m, DEPRESS, "answer"); m.put(s - 0x68, 5); m.put(s + 0xD0, 0); m.replace(SELECTED, lambda x: (x.put(x.esi + 0x14, name, 15), x.ret(x.esi, pops(SELECTED)))); note(m, ASKDELETE, "asks to delete"); note(m, TORENAME, "rename"); texts(m); m.log = []; m.call(0x52B7C0, number, ecx=s); return m.log
    rows = {(r, c): go(r, c) for r, c in ((0, 1), (0, 2), (2, 1), (3, 1), (3, 2))}; keys = {(n, l): press(n, l) for n in (0, 1, 1000) for l in (0, 4)}
    return f"(row, clicks), row 3 the last line {rows}; (button, letters of the chosen name) {keys}", rows[0, 1] == ["chosen 0"] and rows[0, 2] == ["chosen 0", "taken"] and rows[3, 1] == ["new"] and keys[1, 4] == ["answer", "asks to delete"] and keys[0, 0] == ["answer"]
@claim("dialogs.md The common part", "the frame: corners, whole tiles between, the tall foot, the heading's picture; the body in the middle when it is centred; without a frame nothing", 1, True)
def z_drawn():
    tiles = {0x72EFB8: "TL", 0x72F1C4: "T", 0x72EDB4: "TR", 0x72F4CC: "L", 0x72F3D8: "M", 0x72F708: "R", 0x72F3F8: "BL", 0x72F748: "B", 0x72F2C0: "BR", 0x72EFBC: "BL tall", 0x72ED4C: "B tall", 0x72F6DC: "BR tall", 0x72EED4: "head"}
    def go(width, height, tall=0, centred=0, bare=0):
        m = world(); d = m.alloc(0x400); g = paper(m); back = {}
        for a, n in tiles.items(): i = m.alloc(0x40); m.put(i + 0x24, 100, 90 if "B" not in n else 80); m.put(a, i); back[i] = n
        body = []; m.put(d, table(m, {0xF8: (12, 0), 0x100: (20, lambda x: body.append(m.i32(x.arg(1) + 4)) or 0), 0x104: (16, 30)})); m.write(d + 0x178, bytes([not bare])); flag(m, d + 0x188, tall); flag(m, d + 0x189, centred); m.put(d + 0x48, width, height); font = m.alloc(0x40); m.put(font, table(m, {4: (0, 12), 8: (0, 2), 0x10: (0, 14), 0x18: (0, 12)})); m.put(d + 0x114, font, font); c = m.alloc(0x200); m.put(d + 0x78, c, c + 0x60); seen = []; m.replace(IMAGE, lambda x: (seen.append(back.get(x.arg(0), "?")), x.ret(0, pops(IMAGE)))); m.call(0x45D840, g, ecx=d); return {n: seen.count(n) for n in dict.fromkeys(seen)}, body
    out = {"500 x 400": go(500, 400), "599": go(599, 400), "600": go(600, 400), "tall foot": go(500, 400, 1), "no frame": go(500, 400, bare=1), "centred": go(500, 400, centred=1), "centred, tall": go(500, 400, 1, 1)}
    return f"(pictures and how often, y of the text) {out}", out["500 x 400"][0]["T"] == 3 and out["600"][0]["T"] == 4 and out["599"][0]["T"] == 3 and "BL tall" in out["tall foot"][0] and out["no frame"][0] == {}
BUFFER, NOBUFFER, READBUFFER, LENGTH, DATA, WRITECLOUD, BYTES, IS3D, DRAWPLANT, SCALED = 0x63C200, 0x63C260, 0x5D3760, 0x63CE80, 0x63CE30, 0x498440, 0x48F9B0, 0x5E0E00, 0x477510, 0x520D90
@claim("data_details.md Move to the cloud", "a saved level goes up only with the right mark, version 2 and this build's number", 1)
def z_upload():
    def go(there=1, mark=0xFEEDDEAD, version=2, build=77):
        m = world(); m.put(0x731CDC, m.app); m.put(0x7327D0, 77); note(m, BUFFER, "", lambda x: x.ecx); note(m, NOBUFFER); note(m, READBUFFER, "", there); note(m, LENGTH, "", 500); note(m, DATA, "", 0); note(m, WRITECLOUD, "sent", 1); m.replace(BYTES, lambda x: (x.put(x.ebx, mark, version, build), x.ret(1, pops(BYTES)))); m.log = []; name = m.alloc(0x40); m.call(0x490890, name, name, ecx=name, eax=name, edx=name, esi=name, edi=name); return m.log
    out = {"right": go(), "no file": go(0), "other mark": go(mark=1), "version 1": go(version=1), "version 3": go(version=3), "other build": go(build=78)}
    return f"{out}", [k for k, v in out.items() if v] == ["right"]
@claim("almanac.md Almanac", "a card's picture of a plant is drawn once and kept, by kind and, for a second kind, by both", 1)
def z_kept():
    m = world(); keep = m.alloc(0x400); m.put(keep + 0x184, m.app); g = paper(m); note(m, IS3D, "", 1); drawn = []; places = []; m.replace(DRAWPLANT, lambda x: (drawn.append((x.ecx, x.arg(0))), x.ret(m.alloc(0x40), pops(DRAWPLANT)))); m.replace(SCALED, lambda x: (places.append(tuple(round(m.f32(x.esp + 4 + 4 * i)) for i in range(2))), x.ret(0, pops(SCALED)))); n = {}
    for kind, second in ((3, 0), (3, 0), (4, 0), (3, 0), (3, 1), (3, 1), (3, 2), (5, 1), (23, 0), (39, 0), (44, 0), (23, 0)): m.call(0x477F00, g, 100.0, 200.0, kind, eax=keep, edx=second)
    return f"drawn (kind, second) {drawn}; put at {places}", drawn == [(3, 0), (4, 0), (3, 1), (3, 2), (5, 1), (23, 0), (39, 0), (44, 0)]
PARTIMAGE, DIMMED, WRAPWORDS, NAMEOF, TEXTOF, LOADFILE = 0x59F850, 0x567D40, 0x5A08F0, 0x45BEC0, 0x45BF60, 0x4605A0
@claim("screens_detail.md Achievements", "icons and names in two columns 57 apart, what is not earned at 32 of 255; the hole of 70 pieces and what hangs in it", 1)
def z_hole():
    def go(earned, player=1, over=(0, 0)):
        m = world(); s = m.alloc(0x200); m.put(s + 0xA8, m.app); mgr = m.alloc(0x200); m.put(s + 0x20, mgr); m.put(mgr + 0x108, *over); m.put(s + 0x4C, 17000); m.write(m.user + 0x24, bytes([i in earned for i in range(21)])); player or m.put(m.app + 0x94C, 0); g = paper(m); texts(m); names = {}; seen = {}; icons = []; words = []; dim = []
        for n, a in (("ground", 0x72F15C), ("tile", 0x72EE3C), ("bookworm", 0x72F508), ("bejeweled", 0x72F640), ("chuzzle", 0x72F59C), ("peggle", 0x72EDF8), ("pipe", 0x72ED88), ("zuma", 0x72EF9C), ("bottom", 0x72F33C), ("back lit", 0x72F3A8), ("icons", 0x72F130)): i = m.alloc(0x40); m.put(i + 0x24, 800, 600); m.put(a, i); names[i] = n
        m.replace(IMAGE, lambda x: (seen.setdefault(names.get(x.arg(0), "button"), []).append(x.i32(x.esp + 12)), x.ret(0, pops(IMAGE)))); m.replace(PARTIMAGE, lambda x: (icons.append(1), x.ret(0, pops(PARTIMAGE)))); m.replace(DIMMED, lambda x: (dim.append((len(icons), x.arg(1) & 255)), x.ret(x.ecx, pops(DIMMED)))); m.replace(WORDS, lambda x: (words.append(args(x, 3)[1:]), x.ret(0, pops(WORDS)))); note(m, WRAPWORDS); note(m, NAMEOF); note(m, TEXTOF); m.call(0x401160, g, ecx=s); return seen, icons, dim, words
    seen, icons, dim, words = go({0, 5, 20}); deep = {k: v[0] if len(v) == 1 else (len(v), v[0], v[1] - v[0]) for k, v in seen.items()}; none = len(go(set(), 0)[2])
    m = world(); x0, y0, w, h = (m.i32(0x72C970 + 4 * i) for i in range(4)); lit = {p: "back lit" in go(set(), 1, p)[0] for p in ((x0, y0), (x0 - 1, y0), (x0, y0 - 1), (x0 + w - 1, y0 + h - 1), (x0 + w, y0), (x0, y0 + h))}
    return f"depth of the pictures {deep}; {len(icons)} icons, dimmed {[n for n, _ in dim]} at {sorted({v for _, v in dim})}; without a player {none}; names at {words[:4]} to {words[-1]}; back lit {lit}", len(icons) == 21 and [n for n, _ in dim] == [n for n in range(21) if n not in (0, 5, 20)] and {v for _, v in dim} == {32} and none == 21 and deep["tile"] == (70, 600, 225) and list(lit.values()) == [True, False, False, True, False, False]
@claim("music.md", "the title's start reads the score; without it silence for good; tune 7 unless it plays already", 1, True)
def z_again():
    def go(loaded, tune): m = world(); music = m.alloc(0x80); m.put(music + 8, tune); bass = m.alloc(0x200); m.put(0x731D84, bass); code = m.alloc(16); m.write(code, b"\xc3"); m.replace(code, lambda x: (x.log.append(f"set {args(x, 3)[1:]}"), x.ret(0, 12))); m.put(bass + 0xA8, code); texts(m); note(m, LETTERS); note(m, LOADFILE, "read", loaded); note(m, HANDLE, "", 5); note(m, STOPTUNE, "stop"); note(m, PLAYTUNE, lambda x: f"tune {x.eax}"); m.log = []; m.call(0x460B20, ecx=music); return m.log, byte(m, music + 0x41)
    out = {(l, t): go(l, t) for l in (0, 1) for t in (7, 1)}; return f"(score read, tune before): (done, silent) {out}", out[0, 7][1] == 1 and out[1, 7][1] == 0
@claim("screens_detail.md Credits", "Space, Enter and Esc pause, others and while paused nothing", 1)
def z_creditkeys():
    m = world(); s = m.alloc(0x200); note(m, 0x43C210, "pause")
    def go(key, paused=0): flag(m, s + 0xF9, paused); m.log = []; m.call(0x43C320, key, ecx=s); return m.log
    out = {k: go(k) for k in range(256)}; return f"keys {[k for k, v in out.items() if v]}, paused already {go(32, 1)}", [k for k, v in out.items() if v] == [13, 27, 32] and go(32, 1) == []
@claim("screens_detail.md Achievements", "scrolling: 435 by key, 231 by the button, which turns round each time; it ends at the top and the bottom; back slides the menu", 1)
def z_scroll():
    def screen(y0=600, going=0, speed=0):
        m = world(); s = m.alloc(0x200); m.put(s + 0xA8, m.app); m.put(m.app + 0xC4, 600); m.put(s + 0x44, y0); m.put(s + 0x4C, 17000); m.put(s + 0xAC, going, speed, 1, 30, 0, 700, 450, 60, 60); menu_ = m.alloc(0x200); mgr = m.alloc(16); m.put(mgr, table(m, {0x20: (4, lambda x: x.log.append("focus") or 0)})); m.put(m.app + 0x870, menu_); m.put(menu_ + 0x20, mgr); m.put(menu_ + 0x40, 0, -600); m.menu = menu_; m.put(0x72C970, 120, 35, 130, 80); m.log = []; return m, s
    def run(m, s):
        a = m.i32(s + 0x44); n = 0
        while m.i32(s + 0xB0) > 0 and n < 99: m.call(0x401940, ecx=s); n += 1
        return m.i32(s + 0x44) - a, n, m.i32(0x72C974) - 35
    out = {}
    for name, key, y0 in (("Down", 40, 600), ("Up at the top", 38, 600), ("Up", 38, -3000), ("another key", 65, -3000), ("Down at the bottom", 40, -15600)): m, s = screen(y0); m.call(0x401900, key, ecx=s); out[name] = run(m, s)
    m, s = screen(-3000); twice = []
    for _ in range(2): m.call(0x4017C0, 710, m.i32(s + 0xC4) - m.i32(s + 0x44) + 5, 1, ecx=s); twice.append(run(m, s)[0])
    m, s = screen(0); m.call(0x4017C0, 130, 50, 1, ecx=s); back = [m.i32(m.menu + 0x154 + 4 * i) for i in range(5)], m.log
    return f"(way, updates, way of the back button) {out}; the button twice {twice}; back: updates, from, to {back}", out["Down"][0] == -435 and out["Up"][0] == 435 and out["Up at the top"][0] == 0 and out["another key"][1] == 0 and twice == [-231, 231] and back[0][0] == 75
def run(i):
    start = time.time()
    try: text, good = CLAIMS[i][3](); return i, text, ("read again" if CLAIMS[i][4] else "agrees") if good else "DIFFERS", time.time() - start
    except Exception as e: import traceback; return i, f"not run: {type(e).__name__} {str(e)[:300]} at line {[t.lineno for t in traceback.extract_tb(e.__traceback__) if 'ways_screens' in t.filename][1:]}", "?", time.time() - start

if __name__ == "__main__":
    wanted = [i for i, c in enumerate(CLAIMS) if not sys.argv[1:] or any(a in c[3].__name__ for a in sys.argv[1:] if a != "--time")] or list(range(len(CLAIMS)))
    with ProcessPoolExecutor(4) as pool: done = {r[0]: r for r in pool.map(run, sorted(wanted, key=lambda i: -CLAIMS[i][2]))}
    for i in wanted: name, text, _, f, _ = CLAIMS[i]; _, got, verdict, took = done[i]; print(f"{name}: {text} | {got} | {verdict}" + (f" [{f.__name__} {took:.1f} s]" if "--time" in sys.argv else ""))
    print(f"{len(wanted)} claims, " + ", ".join(f"{sum(done[i][2] == v for i in wanted)} {w}" for v, w in (("agrees", "agree"), ("read again", "read again"), ("DIFFERS", "differ"))))
