#!/usr/bin/env python3
"""The board's own functions (clicks, hand, tool tips, end of a level, reward, lessons), each run in the emulator with the situations that
make its conditions come out both ways. One line per case: note and claim in our own words | what was measured | agrees / DIFFERS / read again.
"read again": the note left the point open when the case was made, the expected value was read from the code.

  python tools/ways_board.py [part of a case's name ...] [--time]
"""
import sys, time
from concurrent.futures import ProcessPoolExecutor
from audit_framework import table
from more_rules import floats, items, runs
from zombie_rules import byte, place
CASES = []
def case(note, text, weight=1, again=False): return lambda f: CASES.append((note, text, weight, f, again)) or f
def pops(a):
    """How many bytes of arguments the original function removes itself: from its returns (data behind the code can look like a plain one)."""
    from brief import IMG, MD, ROWS, offset
    n = [i.op_str for i in MD.disasm(IMG[offset(a):offset(a) + int(ROWS[a]["size"])], a) if i.mnemonic == "ret"]; return max([int(s or "0", 16) for s in n], default=0)
def listen(m, log, names, value=0):
    """Functions that are only written down when called."""
    for a, t in names.items(): m.replace(a, lambda w, t=t, k=pops(a): (t and log.append(t), w.ret(value, k)))
def yes(v): return v & 255 != 0
def at(column, row): return 80 + 80 * column, 130 + 100 * row
class Play:
    """A level with its board known to the application, packets ready, sound calls and advice recorded."""
    def __init__(p, level=9, mode=0, sun=5000, begin=False, state=3, **k):
        from world import World
        p.m = m = World(level=level, mode=mode, **k); p.b = b = m.board; m.put(m.app + 0x868, b); p.mouse = m.alloc(0x200); m.put(m.app + 0x320, p.mouse); m.write(p.mouse + 0x104, b"\1")
        begin and m.begin(); p.ch = m.u32(b + 0x178); p.hand = m.u32(b + 0x150); p.bank = m.u32(b + 0x15C); p.intro = m.u32(b + 0x174); m.put(b + 0x5578, sun); m.put(b + 0x55B4, 1 << 30); m.put(m.app + 0x91C, state); m.put(p.bank + 0x10, 446, 87)
        for i in range(10): m.put(p.packet(i) + 0x24, 0, 0); m.write(p.packet(i) + 0x48, b"\1\0")
    def packet(p, i): return p.bank + 0x28 + 80 * i
    def set(p, i, kind, copy=-1): m = p.m; m.put(p.bank + 0x24, max(i + 1, m.i32(p.bank + 0x24))); m.call(0x4981D0, esi=p.packet(i), edi=kind, edx=copy); m.put(p.packet(i) + 0x24, 0, 0); m.write(p.packet(i) + 0x48, b"\1\0")
    def take(p, i=0): p.m.sounds.clear(); p.m.call(0x496C30, p.packet(i))
    def hold(p, kind, i=0): p.set(i, kind); p.take(i)
    def grab(p, how, kind=-1): p.m.put(p.hand + 0x28, kind, -1, how)
    def click(p, x, y, n=1): p.m.sounds.clear(); p.m.call(0x415430, x, y, n, ecx=p.b, seconds=20)
    def on(p, column, row, n=1): p.m.call(0x413250, p.b, *at(column, row), ecx=n)
    held = property(lambda p: p.m.i32(p.hand + 0x30)); advice = property(lambda p: p.m.i32(p.b + 0x5604)); lesson = property(lambda p: p.m.i32(p.b + 0x559C)); sun = property(lambda p: p.m.i32(p.b + 0x5578))
    def flag(p, a, v=1): p.m.write(a, bytes([v]))
    def grid(p, kind, column, row): m = p.m; g = m.call(0x40E820 if kind == 1 else 0x40EB40, column, row, eax=p.b) & 0xFFFFFFFF; return g
    def there(p): m = p.m; return sorted((m.i32(a + 0x24), m.i32(a + 0x28), m.i32(a + 0x1C)) for a in m.plants())
    def under(p, x, y): m = p.m; o = m.alloc(8); m.call(0x414C40, p.b, x, y, o); return m.i32(o + 4)

def grid(p, kind, column, row): m = p.m; g = m.call(0x421DC0, esi=p.b + 0x134) & 0xFFFFFFFF; m.put(g + 8, kind); m.put(g + 0x10, column, row); return g

# The hand: planting
@case("playing.md Planting", "types 11 and 35 look 15 lower, 21 and 46 15 higher")
def h_shift():
    p = Play(); m = p.m; out = {}
    for k in (0, 11, 35, 21, 46): rows = [m.call(0x41FED0, 200, y, eax=k, esi=p.b) for y in range(80, 580)]; cols = [m.call(0x41FE80, x, eax=k, ecx=p.b, edx=200) for x in range(40, 700)]; out[k] = (80 + rows.index(1), 40 + cols.index(1))
    return f"first y of the second row, first x of the second column: {out}", out == {0: (180, 120), 11: (165, 120), 35: (165, 120), 21: (195, 120), 46: (195, 120)}
@case("playing.md Planting", "type 35 takes the row whose plant sleeps, up to 30 below or 50 above the pointer", 1)
def h_wake():
    p = Play(1, 0); q = Play(9); m = q.m; out = {}
    for name, awake in (("asleep", 0), ("awake", 1)): s = m.add_plant(3, 2, 8); q.flag(s + 0x143, 1 - awake); got = [y for y in range(80, 560) if m.call(0x41FED0, 300, y, eax=35, esi=q.b) == 2]; out[name] = runs(got); q.flag(s + 0x141); m.call(0x41F690, esi=q.b)
    return f"y that count as row 2 (280 to 379): {out}", out == {"asleep": "235-414", "awake": "265-364"}
WHY = {5: "2", 6: "3 for 16", 7: "3 for 19", 8: "3 for 24", 9: "4", 10: "6", 11: "5", 12: "9", 13: "10", 14: "10 on water", 15: "11", 16: "12", 23: "7", 24: "8 for 40", 25: "8 for 44", 26: "8 for 41", 27: "8 for 46", 28: "8 for 47", 29: "8 for 45", 30: "8 for 42", 31: "8 for 43", 61: "13"}
def refused(level, kind, mode=0, setup=None, column=3, row=2):
    p = Play(level, mode); setup and setup(p); p.grab(1, kind); p.m.put(p.hand + 0x24, 0); p.on(column, row); a = p.advice; held = p.held; p.m.put(p.b + 0x5604, 77); p.on(column, row); return WHY.get(a, max(a, 0)), held == 1, p.advice == 77
@case("rules.md May this plant go here", "each refusal from 2 to 13 has its own advice, answer 1 none; the packet stays in hand and the advice comes once", 3)
def h_refusals():
    water = lambda *k: lambda p: [p.m.add_plant(3, 2, x) for x in k]; jobs = [(9, 11), (22, 16, 0, None, 3, 0), (22, 19, 0, None, 3, 0), (22, 24, 0, None, 3, 0), (22, 4), (22, 4, 0, water(16)), (1, 3, 17, None, 5), (41, 0), (42, 0), (22, 0), (42, 21, 0, water(33)), (9, 35, 0, water(0)), (9, 0, 0, lambda p: grid(p, 1, 3, 2)), (9, 0, 0, lambda p: grid(p, 2, 3, 2)), (22, 16, 0, lambda p: grid(p, 2, 3, 2)), (9, 0, 0, water(0))] + [(9, k) for k in range(40, 48)]
    got = [refused(*j) for j in jobs]; want = ["2", "3 for 16", "3 for 19", "3 for 24", "10 on water", "4", "7", "5", "5", "11", "12", "13", "9", "10", "10 on water", 0] + [f"8 for {k}" for k in range(40, 48)]
    return f"advice stands for the answers {[g[0] for g in got]}; stays in hand {all(g[1] for g in got)}; said once {all(g[2] for g in got)}", [g[0] for g in got] == want and all(g[1] and g[2] for g in got)
@case("playing.md Clicks", "a packet goes back by the right button, outside the lawn, and in the hammer levels wherever it may not stand; a square that is taken keeps it in hand", 2)
def h_back():
    out = {}
    for name, level, spot, n, there in (("right button", 9, (3, 2), -1, 0), ("above the lawn", 9, (3, -1), 1, 0), ("left of the lawn", 9, (-1, 2), 1, 0), ("taken", 9, (3, 2), 1, 1), ("taken, hammer level", 15, (5, 2), 1, 1)):
        p = Play(level); there and p.m.add_plant(*spot, 0); p.hold(0); p.on(*spot, n); out[name] = (p.held, byte(p.m, p.packet(0) + 0x48))
    return f"(in hand, packet ready): {out}", list(out.values()) == [(0, 1)] * 3 + [(1, 0), (7, 1)]
@case("playing.md Planting", "42 on a sleeping 10 takes over its waking time, on an awake one it is awake; 3, 23 and 30 replace a damaged one; 47 takes both 34; 43 takes the 16", 2)
def h_over():
    out = {}
    def go(level, new, *old, asleep=None, health=None):
        p = Play(level); m = p.m; m.put(m.user + 0x260, 1); a = [m.add_plant(c, 2, k) for c, k in old]; row = 2
        if asleep is not None: p.flag(a[0] + 0x143, asleep > 0); m.put(a[0] + 0x130, asleep)
        if health: m.put(a[-1] + 0x40, health)
        p.grab(1, new); m.put(p.hand + 0x24, 0); p.on(3, row); left = [q for q in m.plants() if not byte(m, q + 0x141)]; return sorted(m.i32(q + 0x24) for q in left), [(m.i32(q + 0x130), byte(m, q + 0x143)) for q in left if m.i32(q + 0x24) == 42]
    out["42 asleep"] = go(1, 42, (3, 10), asleep=77); out["42 awake"] = go(1, 42, (3, 10), asleep=0); out["3"] = go(9, 3, (3, 3), health=1000)[0]; out["3 whole"] = go(9, 3, (3, 3))[0]; out["23"] = go(9, 23, (3, 23), health=1000)[0]; out["30"] = go(9, 30, (3, 0), (3, 30), health=1000)[0]; out["47"] = go(9, 47, (3, 34), (4, 34))[0]; out["43"] = go(22, 43, (3, 16))[0]
    return f"{out}", out == {"42 asleep": ([42], [(77, 1)]), "42 awake": ([42], [(0, 0)]), "3": [3], "3 whole": [3], "23": [23], "30": [0, 30], "47": [47], "43": [43]}
@case("playing.md Planting", "paid when planted; nothing on a belt or for a packet that lay on the lawn, and that packet is gone afterwards", 2)
def h_pays():
    out = {}
    for name, level, how in (("bank", 9, 1), ("belt", 10, 1), ("lying", 9, 2)):
        p = Play(level, sun=500); m = p.m; c = 0; p.set(0, 0); p.grab(how, 0); m.put(p.hand + 0x24, 0)
        if how == 2: c = m.call(0x40FF90, 300, 200, 16, 3, ecx=p.b) & 0xFFFFFFFF; m.put(p.hand + 0x34, m.i32(c + 0xD0))
        n = m.i32(p.bank + 0x24); p.on(3, 2); out[name] = (500 - p.sun, len(p.there()), byte(m, c + 0x38) if c else None)
    return f"(sun paid, plants, lying one gone): {out}", out == {"bank": (100, 1, None), "belt": (0, 1, None), "lying": (0, 1, 1)}
@case("playing.md Planting", "mode 27 fills every row of the column where it can stand, 3 and 23 and 30 also over damaged ones there", 2)
def h_columns():
    out = {}
    for name, new, old in (("0, row 1 taken", 0, 3), ("3 over a damaged 3", 3, 3), ("30 over a damaged 30", 30, 30)):
        p = Play(1, 27); m = p.m; m.put(m.user + 0x260, 1); [m.add_plant(3, r, 33) for r in range(5) if m.i32(p.b + 0x5564) in (4, 5)]; q = m.add_plant(3, 1, old); m.put(q + 0x40, 1000 if name != "0, row 1 taken" else 4000); p.grab(1, new); m.put(p.hand + 0x24, 0); p.on(3, 2); out[name] = {r: [m.i32(a + 0x40) for a in m.plants() if m.i32(a + 0x24) == new and m.i32(a + 0x1C) == r and not byte(m, a + 0x141)] for r in range(6)}
    return f"health of the type in each row: {out}", list(out["0, row 1 taken"].values()) == [[300], [], [300], [300], [300], []] and all(all(len(v) == 1 and v[0] > 3000 for v in [x for r, x in o.items() if r < 5]) for o in list(out.values())[1:])
@case("tutorial.md", "planting leads 2 to 3 (4 with a second plant), 6 to 7 or back to 5 and with three to 8, 10 to 11 or 9 and with three to 12; 1, 9 and 41 count", 2)
def l_planting():
    out = {}
    for state, new, there, ready in ((2, 0, (), 0), (2, 0, (0,), 0), (6, 1, (), 0), (6, 1, (), 1), (6, 1, (1,), 0), (6, 0, (1, 1), 0), (6, 1, (1, 9), 0), (6, 1, (41, 9), 0), (10, 1, (), 0), (10, 1, (1,), 1), (10, 1, (1, 9), 0)):
        p = Play(9); m = p.m; [m.add_plant(6, r, k) for r, k in enumerate(there)]; p.set(0, 5); p.set(1, 1); m.write(p.packet(1) + 0x48, bytes([ready, 0])); p.grab(1, new); m.put(p.hand + 0x24, 0); m.put(p.b + 0x559C, state); p.on(3, 2); out[state, new, there, ready] = p.lesson
    return f"(state, planted, there, second packet ready): {out}", list(out.values()) == [3, 4, 7, 5, 7, 7, 8, 8, 11, 9, 12]
@case("tutorial.md", "taking the packet: 1 to 2; 5 to 6 and 9 to 10 with type 1, to 7 and 11 with another; 28 and 29 to 30; others stay", 2)
def l_taking():
    out = {}
    for state, kind in ((1, 0), (5, 1), (5, 0), (9, 1), (9, 0), (28, 0), (29, 0), (3, 0)): p = Play(9); p.set(0, kind); p.m.put(p.b + 0x559C, state); p.take(); out[state, kind] = p.lesson
    return f"(state, type): {out}", list(out.values()) == [2, 6, 7, 10, 11, 30, 30, 3]
@case("tutorial.md", "putting back: 2 to 1, 6 and 7 to 5 (7 if the packet is not ready), 10 and 11 to 9 (11), 16 to 15", 2)
def l_back():
    out = {}
    for state, ready in ((2, 1), (6, 1), (6, 0), (7, 1), (10, 1), (10, 0), (11, 1), (16, 1), (3, 1)): p = Play(9); p.set(1, 1); p.m.write(p.packet(1) + 0x48, bytes([ready, 0])); p.m.put(p.b + 0x559C, state); p.m.call(0x415840, edi=p.b); out[state, ready] = p.lesson
    return f"(state, second packet ready): {out}", list(out.values()) == [1, 5, 7, 5, 9, 11, 9, 15, 3]
@case("playing.md Clicks, packet", "refused with a buzzer: not ready, too little sun (the number blinks 70, but not on a belt), an upgrade without its plant, each with a line of its own in level 1 or per type", 3)
def c_refused():
    out = {}
    def go(name, level=9, kind=0, sun=500, ready=1, mode=0, plants=(), open_=0, copy=-1):
        p = Play(level, mode); m = p.m; [m.add_plant(*q) for q in plants]; p.set(0, kind, copy); m.put(p.b + 0x5578, sun); m.put(p.b + 0x5604, -1); p.flag(p.b + 0x55C0, open_); p.flag(p.packet(0) + 0x48, ready); p.take(); out[name] = (p.held, m.i32(p.b + 0x5590), p.advice)
    go("ready", 9); go("not ready", 9, ready=0); go("not ready, level 1", 1, ready=0, open_=1); go("poor", 9, sun=50); go("poor, level 1", 1, sun=50, open_=1); go("poor, belt", 10, sun=0); [go(k, 9, k) for k in range(40, 48)]; go("copied 41", 9, 48, copy=41); go("41 over 1", 9, 41, plants=[(3, 2, 1)]); go("47 over one 34", 9, 47, plants=[(3, 2, 34)]); go("47 over two 34", 9, 47, plants=[(3, 2, 34), (4, 2, 34)]); go("43 on dry land", 9, 43)
    want = {"ready": (1, 0, -1), "not ready": (0, 0, -1), "not ready, level 1": (0, 0, 3), "poor": (0, 70, -1), "poor, level 1": (0, 70, 4), "poor, belt": (1, 0, -1), 40: (0, 0, 32), 41: (0, 0, 34), 42: (0, 0, 38), 43: (0, 0, 39), 44: (0, 0, 33), 45: (0, 0, 37), 46: (0, 0, 35), 47: (0, 0, 36), "copied 41": (0, 0, 34), "41 over 1": (1, 0, -1), "47 over one 34": (0, 0, 36), "47 over two 34": (1, 0, -1), "43 on dry land": (0, 0, 39)}
    return f"(in hand, blinks, advice): {out}", out == want
@case("playing.md Clicks, packet", "no packet is taken before play begins or in the intro; an empty place gives nothing; mode 18 never gives one but points at the handle, in 20, 24 and 23 the click buys at once", 2)
def c_modes():
    out = {}
    for name, state, kind, mode in (("play", 3, 0, 0), ("intro", 2, 0, 0), ("lost", 4, 0, 0), ("mode 18", 3, 0, 18), ("mode 20", 3, 7, 20), ("mode 24", 3, 55, 24), ("mode 23", 3, 58, 23)): p = Play(9, mode, state=state); p.set(0, kind); mode == 18 and p.m.put(p.ch + 0x70, 5); p.take(); out[name] = (p.held, 5000 - p.sun, p.m.i32(p.ch + 0x70) if mode == 18 else 0)
    return f"(in hand, sun paid at once, hint counter of mode 18): {out}", [v[0] for v in out.values()] == [1, 0, 0, 0, 0, 0, 0] and out["mode 18"][2] == 2 and out["mode 23"][1] > 0
@case("playing.md Clicks, shovel", "type 11 cannot be dug up; the right button and a miss put the shovel back; the last plant ends the lesson of level 5", 2)
def c_shovel():
    out = {}
    for name, kind, n, lesson in (("0", 0, 1, 0), ("11", 11, 1, 0), ("0, right button", 0, -1, 0), ("0, lesson", 0, 1, 16)): p = Play(9); lesson or 0; p.m.add_plant(3, 2, kind); p.grab(6); p.m.put(p.b + 0x559C, lesson); p.click(*at(3, 2), n); out[name] = (p.held, len(p.there()) and sum(not byte(p.m, a + 0x141) for a in p.m.plants()), p.lesson)
    return f"(in hand, plants left, lesson): {out}", list(out.values()) == [(0, 0, 0), (0, 1, 0), (0, 1, 0), (0, 0, 18)]

# What is under the pointer, clicks, keys
def button(p, at_, over=1, off=0, hidden=0): m = p.m; b = m.u32(p.b + at_) or m.alloc(0x140); m.put(p.b + at_, b); p.flag(b + 0x20, over); p.flag(b + 0x22, off); p.flag(b + 0x105, hidden); return b
@case("playing.md What is under the pointer", "order: buttons, packet, shovel, things, plant; what is held shuts out packet, things and plant as the note lists; nothing while the board fades out", 3)
def u_order():
    out = {}; p = Play(9); m = p.m; p.set(0, 0); m.add_plant(3, 2, 0); p.flag(p.b + 0x5609); pack, spade, sq = (m.i32(p.bank + 8) + m.i32(p.packet(0) + 8) + 10, m.i32(p.bank + 0xC) + 20), (0, 0), at(3, 2)
    r = m.alloc(16); m.call(0x40E2D0, eax=r, edx=p.b); spade = (m.i32(r) + 10, m.i32(r + 4) + 10); c = m.call(0x40FF90, sq[0] - 30, sq[1] - 30, 4, 3, ecx=p.b) & 0xFFFFFFFF
    for h in range(18): p.grab(h, 0); m.put(p.hand + 0x30, h); out[h] = tuple(p.under(*s) for s in (pack, spade, sq))
    p.grab(0); m.put(c + 0x24, 0.0, 0.0); plant = [h for h in range(18) if (m.put(p.hand + 0x30, h), p.under(*sq))[1] == 1]; p.grab(0); more = []
    b = button(p, 0x160); more.append(p.under(*pack)); button(p, 0x160, 1, 1); more.append(p.under(*pack)); button(p, 0x160, 1, 0, 1); more.append(p.under(*pack)); button(p, 0x160, 0); button(p, 0x164); more.append(p.under(*pack)); button(p, 0x164, 0); m.put(p.b + 0x5618, 5); more.append(p.under(*sq)); m.put(p.b + 0x5618, -1); p.flag(p.b + 0x17C); more.append((p.under(*pack), p.under(*spade)))
    by = {}; [by.setdefault(v, []).append(h) for h, v in out.items()]
    return f"held -> (at the packet, at the shovel, at a coin over a plant): { {runs(h): v for v, h in by.items()} }; with 13 only plants that want it; the plant without the coin with {runs(plant)}; first button {more[:3]}, second {more[3]}, fading {more[4]}, paused {more[5]}", out[0] == (4, 5, 3) and out[7] == (4, 5, 3) and out[8] == (4, 5, 0) and all(v == (0, 0, 1) for h, v in out.items() if h not in (0, 7, 8, 13)) and runs(plant) == "0-6 9-12 14-17" and more == [16, 4, 4, 17, 0, (4, 0)]
@case("playing.md Things lying about", "the box is 15 larger on each side for the usual sun and in hammer levels, there 30 more below; 20 higher for 17, 19, 25 to 27; lying packets only with an empty hand or a hammer level's", 3)
def u_coins():
    out = {}
    for level, kinds in ((9, (3, 4, 5, 16, 17, 19, 25, 26, 27)), (15, (3, 4))):
        p = Play(level); m = p.m; o = m.alloc(8)
        for k in kinds:
            c = m.call(0x40FF90, 300, 300, k, 3, ecx=p.b) & 0xFFFFFFFF; w, h, x, y = m.i32(c + 0x10), m.i32(c + 0x14), int(m.f32(c + 0x24)), int(m.f32(c + 0x28)); hit = lambda X, Y: yes(m.call(0x436B70, X, Y, o, edx=c)); xs = [v for v in range(x - 60, x + w + 90) if hit(v, y + h // 2)]; ys = [v for v in range(y - 60, y + h + 90) if hit(x + w // 2, v)]
            out[level, k] = (x - xs[0], xs[-1] - x - w + 1, y - ys[0], ys[-1] - y - h + 1); p.flag(c + 0x38); m.call(0x41F690, esi=p.b)
    held = []
    for level, h in ((9, 0), (9, 7), (15, 7), (9, 1)): p = Play(level); m = p.m; c = m.call(0x40FF90, 300, 300, 16, 3, ecx=p.b) & 0xFFFFFFFF; p.grab(h); held.append(yes(m.call(0x436B70, 310, 310, m.alloc(8), edx=c)))
    return f"larger by (left, right, top, bottom): {out}; packet with an empty hand, with the hammer in level 9 and 15, with a packet: {held}", out[9, 3] == (0, 0, 0, 0) == out[9, 5] and out[9, 4] == (15, 15, 15, 15) and all(out[9, k] == (0, 0, 20, -20) for k in (17, 19, 25, 26, 27)) and out[15, 3] == (15, 15, 15, 45) and held == [True, False, True, False]
@case("playing.md Clicks, lawn", "a click is worked off by the first that fits: held cannon, thing, held tool, held packet, packet, tool, loaded cannon; packets and tools are taken with the right button too", 3)
def c_order():
    out = {}; names = {0x413190: "fires", 0x436950: "thing", 0x414570: "held tool", 0x413250: "plants", 0x496C30: "packet", 0x415120: "tool", 0x46C7E0: "aims"}
    def go(name, held=0, hit=0, n=1, paused=0, off=0, state=3, dialog=0):
        p = Play(9, state=state); m = p.m; log = []; what = m.alloc(0x160); m.put(what + 4, p.b); p.grab(held)
        listen(m, log, names)
        def under(w): o = w.arg(3); w.put(o, what, hit); w.ret(int(hit > 0), 16)
        m.replace(0x414C40, under); p.flag(p.b + 0x17C, paused); m.put(p.b + 0x5760, off); m.replace(0x494C60, lambda w: (log.append("street"), w.ret())); m.replace(0x441370, lambda w: (log.append("intro"), w.ret(0, 8))); m.replace(0x440E90, lambda w: (log.append("after the loss"), w.ret())); m.put(m.app + 0x874, m.alloc(0x200)) if state == 2 else 0
        m.replace(0x411A30, lambda w: w.ret()); p.click(300, 300, n); out[name] = "+".join(log) or "nothing"
    go("empty"); go("aim, empty", 8); go("aim, packet", 8, 4); go("thing", 0, 3); go("thing, right", 0, 3, -1); go("shovel, thing", 6, 3); go("shovel, plant", 6, 1); go("tree food", 17, 0); go("packet held", 1, 4); go("lying one held", 2, 1); go("packet", 0, 4); go("packet, right", 0, 4, -1); go("packet, paused", 0, 4, 1, 1); go("shovel's place", 0, 5); go("shovel's place, right", 0, 5, -1); go("tree food's place", 0, 14); go("plant", 0, 1); go("plant, right", 0, 1, -1); go("held back by 0x5760", 0, 4, off=1); go("street", 0, 4, state=2); go("lost", 0, 4, state=4)
    return f"{out}", list(out.values()) == ["nothing", "fires", "packet", "thing", "nothing", "thing", "held tool", "held tool", "plants", "plants", "packet", "packet", "nothing", "tool", "tool", "tool", "aims", "nothing", "nothing", "street+intro", "after the loss"]
@case("playing.md Clicks", "buttons work on release: options, in the garden and at the tree back to the menu, second button the shop; mode 31 starts its waves in 10; not if the board could not take the press, not by the right button", 3)
def c_buttons():
    out = {}; names = {0x550B00: "", 0x454E10: "options", 0x454BF0: "menu", 0x530BF0: "shop", 0x431650: "tree's shop", 0x453FF0: "board off", 0x4541D0: "adventure", 0x40FF30: ""}
    def go(name, mode=0, which=0x160, n=1, blocked=0, dialog=0, lesson=0, **k):
        p = Play(9 if mode < 43 else 1, mode if mode not in (43, 50) else 0); m = p.m; m.put(m.app + 0x918, mode); log = []; m.put(p.b + 0x559C, lesson); m.put(p.b + 0x160, m.alloc(0x140)); button(p, which, **k); listen(m, log, names); m.replace(0x411A30, lambda w: w.ret())
        p.flag(p.b + 0x168, blocked); m.call(0x415A50, 700, 20, n, ecx=p.b); out[name] = "+".join(log) or "nothing"; return p
    go("level"); go("level, right", n=-1); go("level, press refused", blocked=1); go("level, button off", off=1); go("level, hidden", hidden=1); go("not over it", over=0); go("garden", 43); go("tree", 50); go("garden's second", 43, 0x164); go("tree's second", 50, 0x164); go("lesson 27", 43, lesson=27); p = go("mode 31's second", 31, 0x164); s = (p.m.i32(p.ch + 0x54), p.m.i32(p.b + 0x55B4), byte(p.m, p.m.u32(p.b + 0x164) + 0x105)); go("level's second", 0, 0x164)
    return f"{out}; mode 31: state {s[0]}, wave in {s[1]}, button hidden {s[2]}", list(out.values()) == ["options", "nothing", "nothing", "nothing", "nothing", "nothing", "menu", "menu", "shop", "tree's shop", "board off+adventure", "nothing", "nothing"] and s == (10, 10, 1)
@case("playing.md Keys", "space pauses, escape puts back or opens the options, not after a loss; space and enter talk in garden, tree and between vase rounds; before play the intro has the keys", 3)
def c_keys():
    out = {}; names = {0x454E10: "options", 0x5301D0: "talk", 0x425950: "next vases", 0x4417F0: "intro", 0x410200: "put back", 0x41EA90: "", 0x455330: "pause"}
    def go(name, key, mode=0, level=9, state=3, held=0, between=0, line=5, dave=1, paused=0):
        p = Play(level, mode if mode < 43 or mode > 50 else 0, state=state); m = p.m; m.put(m.app + 0x918, mode); log = []; listen(m, log, names); m.replace(0x454080, lambda w: w.ret(1 - paused)); p.grab(held); m.put(p.b + 0x561C, between); m.put(m.app + 0x964, dave); m.put(m.app + 0x970, line); dave and between == 0 and m.put(m.app + 0x964, 0)
        m.call(0x41F0C0, key, ecx=p.b); out[name] = "+".join(log) or "nothing"
    go("space", 32); go("space, may not", 32, paused=1); go("enter", 13); go("escape", 27); go("escape, packet held", 27, held=1); go("escape, lost", 27, state=4); go("before play", 32, state=2); go("garden, space", 32, 43); go("garden, enter", 13, 43); go("garden, state 2", 13, 43, state=2); go("tree, enter", 13, 50); go("garden, escape", 27, 43); go("vases, he talks", 13, 60, between=100); go("vases, he is silent", 13, 60, between=100, line=-1); go("vases, no neighbour", 13, 60, between=100, dave=0); go("vases, a round runs", 13, 60); go("level 35", 32, 0, 35, between=100); go("letter", 65)
    return f"{out}", out["space"] == "pause" and out["enter"] == "nothing" and out["escape"] == "options" and out["escape, packet held"] == "put back" and out["escape, lost"] == "nothing" and out["before play"] == "intro" and [out[k] for k in ("garden, space", "garden, enter", "garden, state 2", "tree, enter")] == ["talk"] * 4 and out["vases, he talks"] == out["level 35"] == "next vases" and out["vases, he is silent"] == out["vases, no neighbour"] == out["vases, a round runs"] == out["letter"] == "nothing" and out["garden, escape"] == "options"
@case("playing.md Clicks, cannon", "the second click fires; within 30 updates only from 100 pixels away; above y 80 and by the right button it is dropped", 2)
def c_cannon():
    out = {}
    for name, x, y, n, wait in (("same spot at once", 300, 300, 1, 0), ("99 away", 399, 300, 1, 0), ("100 away", 400, 300, 1, 0), ("same spot after 29", 300, 300, 1, 29), ("after 30", 300, 300, 1, 30), ("y 79", 500, 79, 1, 0), ("y 80", 500, 80, 1, 0), ("right button", 500, 300, -1, 0)):
        p = Play(9); m = p.m; q = m.add_plant(1, 2, 47); fired = []; m.replace(0x46D1F0, lambda w: (fired.append(1), w.ret(0, 8))); m.put(q + 0x3C, 37); m.call(0x46C7E0, 300, 300, esi=q); held = p.held; wait and m.step(wait); m.call(0x413190, x, y, n, eax=p.b); out[name] = "fires" if fired else "dropped" if p.held == 0 else "still aims"
    p = Play(9); q = p.m.add_plant(1, 2, 47); p.m.put(q + 0x3C, 35); p.m.call(0x46C7E0, 300, 300, esi=q); out["not loaded"] = f"hand {p.held}"
    return f"{out}", list(out.values()) == ["still aims", "still aims", "fires", "still aims", "fires", "dropped", "fires", "dropped", "hand 0"]
@case("playing.md Clicks", "a thing lying about is picked up in play only, not while paused, not by the right button, not twice; in level 1 the first time it has a line of its own", 1)
def c_things():
    out = {}
    for name, level, n, state, paused, twice in (("level 9", 9, 1, 3, 0, 0), ("right button", 9, -1, 3, 0, 0), ("paused", 9, 1, 3, 1, 0), ("lost", 9, 1, 4, 0, 0), ("twice", 9, 1, 3, 0, 1), ("level 1", 1, 1, 3, 0, 0)):
        p = Play(level, state=state); m = p.m; p.flag(p.b + 0x17C, paused); c = m.call(0x40FF90, 300, 300, 4, 3, ecx=p.b) & 0xFFFFFFFF; m.put(p.b + 0x5604, -1); before = 0; twice and m.call(0x436950, n, ecx=c); p.flag(c + 0x50, twice); hits = []; m.replace(0x435DC0, lambda w: (hits.append(1), w.ret())); m.call(0x436950, n, ecx=c); out[name] = (len(hits), p.advice)
    return f"(picked up, advice): {out}", list(out.values()) == [(1, -1), (0, -1), (0, -1), (0, -1), (0, -1), (1, 1)]
@case("playing.md What is under the pointer, plant", "the plant itself, else pot or pad; of a shell without a plant only the lower part, a pot or pad in it not at all; nothing with the hammer or while aiming", 1)
def u_plant():
    out = {}
    def go(name, level, plants, y, x=320, held=0): p = Play(level); m = p.m; [m.add_plant(3, 2, k) for k in plants]; p.grab(held); o = m.alloc(8); hit = yes(m.call(0x414980, x, y, o, esi=p.b)); out[name] = m.i32(m.u32(o) + 0x24) if hit else None
    go("plant on a pad", 22, (16, 0), 290); go("pad", 22, (16,), 290); go("pad in a shell, upper part", 22, (16, 30), 275); go("pad in a shell, lower part", 22, (16, 30), 290); go("plant in a shell, middle", 9, (0, 30), 330); go("plant in a shell, lower part", 9, (0, 30), 360); go("shell alone, upper part", 9, (30,), 300); go("35 on an 8, at the upper edge", 9, (8, 35), 275); go("35, 25 to the side", 9, (8, 35), 285, 345); go("hammer", 9, (0,), 330, 320, 7); go("cannon's aim", 9, (0,), 330, 320, 8)
    return f"{out}", list(out.values()) == [0, 16, None, 30, 0, 30, None, 35, 8, None, None]
@case("playing.md The hand", "tools 5 to 14 put 6 and 9 to 17 in hand; fertiliser, spray, chocolate and tree food only with some left (player's number above 1,000), else a buzzer; none while paused or before play, except in the lesson of level 5", 1)
def h_tools():
    out = {}; more = []
    for left in (1000, 1001):
        row = []
        for tool in range(5, 15): p = Play(1); m = p.m; [m.put(m.user + o, left) for o in (0x224, 0x228, 0x254, 0x25C)]; m.replace(0x431820, lambda w: w.ret(1)); m.call(0x415120, ebx=p.b, edx=tool); row.append(p.held)
        out[left - 1000] = row
    for state, lesson, paused in ((2, 0, 0), (2, 15, 0), (2, 17, 0), (3, 0, 1), (3, 22, 0)): p = Play(5, state=state); p.m.put(p.b + 0x559C, lesson); p.flag(p.b + 0x17C, paused); p.m.call(0x415120, ebx=p.b, edx=6 if lesson == 22 else 5); more.append((p.held, p.lesson))
    return f"in hand for tools 5 to 14 with none left and with one: {out}; (state, lesson, paused) before play, in the lesson 15 and 17, paused, can in lesson 22: (hand, lesson) {more}", out == {0: [6, 9, 0, 0, 12, 0, 14, 15, 16, 0], 1: [6, 9, 10, 11, 12, 13, 14, 15, 16, 17]} and more == [(0, 0), (6, 16), (6, 17), (0, 0), (9, 23)]
@case("playing.md Keys, pausing", "stops sounds and music, not before play; shows the money for 1,000 updates if there is some; going on starts them again", 1)
def k_pause():
    out = {}
    for name, state, money, was, on in (("pause", 3, 5, 0, 1), ("no money", 3, 0, 0, 1), ("before play", 2, 5, 0, 1), ("go on", 3, 5, 1, 0), ("again", 3, 5, 1, 1)):
        p = Play(9, state=state); m = p.m; log = []; m.put(m.user + 0x54, money); p.flag(p.b + 0x17C, was); m.put(p.b + 0x560C, 0); u = m.u32(m.app + 0x95C); p.flag(u + 0x40, was); m.put(u + 8, 3); from_ = {}; from brief import ROWS
        listen(m, log, {a: r["name"] for a, r in ROWS.items() if r["name"] in ("Sound_PauseAll", "Music_Pause", "Music_Play")}); m.call(0x415CE0, on, ecx=p.b, eax=on, edx=on); out[name] = (byte(m, p.b + 0x17C), m.i32(p.b + 0x560C), log)
    return f"(paused, money shown, calls): {out}", [v[:2] for v in out.values()] == [(1, 1000), (1, 0), (1, 1000), (0, 0), (1, 0)] and [len(v[2]) for v in out.values()] == [2, 2, 0, 2, 0]
def pointer(p, code, what=0):
    m = p.m; got = []; m.replace(0x5E0480, lambda w: (got.append(w.arg(0)), w.ret(0, 4)))
    def under(w): o = w.arg(3); w.put(o, what, code); w.ret(int(code > 0), 16)
    m.replace(0x414C40, under); m.call(0x411A30, ecx=p.b, edi=p.b, eax=p.b, esi=p.b, ebx=p.b); return got[-1] if got else None
@case("playing.md What is under the pointer", "it is a hand over whatever takes a click: packets only when one may be taken, plants only a loaded cannon; the hammer has its own over the lawn", 1)
def u_pointer():
    p = Play(9); m = p.m; what = m.alloc(0x160); m.put(what + 4, p.b); p.set(0, 0); out = {}
    for name, held, at_ in (("empty hand", 0, what), ("hammer", 7, what)): p.grab(held); out[name] = {}; [out[name].setdefault(pointer(p, c, at_), []).append(c) for c in range(22) if c != 4]
    p.grab(0); more = [pointer(p, 4, p.packet(0))]; p.flag(p.packet(0) + 0x48, 0); more.append(pointer(p, 4, p.packet(0))); m.put(what + 0x3C, 37); more.append(pointer(p, 1, what)); p.grab(6); more.append(pointer(p, 1, what)); p.grab(0); more.append((m.put(p.b + 0x5618, 3), pointer(p, 3, what))[1]); m.put(p.b + 0x5618, -1); p.flag(p.b + 0x17C); more.append(pointer(p, 3, what)); m2 = Play(1, 20).m; q = Play(1, 20); q.m.replace(0x416F30, lambda w: w.ret(0)); more.append(pointer(q, 1, q.m.alloc(0x160)))
    return f"pointer by what is under it, { {n: {k: runs(v) for k, v in o.items()} for n, o in out.items()} }; packet ready, not ready, loaded cannon, with the shovel, fading, paused, plant in mode 20: {more}", {k: runs(v) for k, v in out["empty hand"].items()} == {0: "0-1", 1: "2-3 5-21"} and {k: runs(v) for k, v in out["hammer"].items()} == {11: "0 19", 0: "1", 1: "2-3 5-18 20-21"} and more == [1, 0, 1, 0, 0, 0, 2]
@case("playing.md The hand", "with 35 in hand a sleeping plant lights up where it may be woken, with 3, 23 and 30 one of the same type that may be replaced; with a tool the plant it would take", 2)
def u_lit():
    out = {}
    def go(name, held, new, kind, health=None, asleep=0):
        p = Play(1 if new == 35 else 9); m = p.m; m.put(m.user + 0x260, 1); q = m.add_plant(3, 2, kind); p.flag(q + 0x143, asleep); health and m.put(q + 0x40, health); p.grab(held, new); m.put(p.mouse + 0x108, *at(3, 2)); m.call(0x411FA0, eax=p.b, edi=p.b, ecx=p.b, esi=p.b); out[name] = byte(m, q + 0x145)
    go("35, asleep", 1, 35, 8, asleep=1); go("35, awake", 1, 35, 8); go("3, damaged", 1, 3, 3, 1000); go("3, whole", 1, 3, 3); go("3 over a damaged 23", 1, 3, 23, 1000); go("23, damaged", 1, 23, 23, 1000); go("30, damaged", 1, 30, 30, 1000); go("30, whole", 1, 30, 30); go("0", 1, 0, 0); go("shovel", 6, -1, 0); go("shovel over 11", 6, -1, 11); go("empty hand", 0, -1, 0)
    return f"{out}", [k for k, v in out.items() if v] == ["35, asleep", "3, damaged", "23, damaged", "30, damaged", "shovel"]

# Tool tips
WORDS = {0x6EC14C: "free", 0x6EC164: "no hole", 0x6EC17C: "bought", 0x6EC1A0: "loading", 0x6EC1B4: "sun", 0x6EC1C8: "needs 7", 0x6EC1DC: "needs 39", 0x6EC1F4: "needs 1", 0x6EC20C: "needs 21", 0x6EC224: "needs two 34", 0x6EC23C: "needs 31", 0x6EC254: "needs 10", 0x6EC26C: "needs 16", 0x6EB2E8: "", 0x6EBE28: "shovel", 0x6EBE3C: "next garden", 0x6EBE54: "can", 0x6EBE6C: "fertiliser", 0x6EBE84: "spray", 0x6EBE98: "record player", 0x6EBEB0: "chocolate", 0x6EBEC4: "glove", 0x6EBED4: "sale", 0x6EBEEC: "wheelbarrow", 0x6EBF04: "tree food", 0x6EBE18: "click to look", 0x6EBF20: "up 7", 0x6EBF48: "up 10", 0x6EBF70: "up 23", 0x6EBF94: "shuffle", 0x6EBFB0: "fill hole", 0x6EBFCC: "sun prize", 0x6EBFE8: "diamond prize", 0x6EC008: "11", 0x6EC028: "trophy", 0x6ECEE4: "handle"}
WORDS.update({a: f"enemy {i}" for i, a in enumerate((0x6EC048, 0x6EC054, 0x6EC068, 0x6EC080, 0x6EC094, 0x6EC0A4, 0x6EC0B4, 0x6EC0C4, 0x6EC0D8, 0x6EC0EC, 0x6EC104, 0x6EC110, 0x6EC120, 0x6EC134, 0x6EC144))})
def tips(p, what=0, code=0, x=300, y=300, real=False):
    """Runs the tool tip with the pointer on something; returns (visible, body, red line) in our own words."""
    from world import c_text
    m = p.m; known = {c_text(a): w for a, w in WORDS.items()}; said = {"body": "", "red": ""}; m.write(m.app + 0x53E, b"\1"); m.put(p.mouse + 0x108, x, y); tip = m.u32(p.b + 0x16C)
    def keep(part):
        def f(w): s = w.edx; t = w.u32(s + 4) if w.u32(s + 0x18) >= 16 else s + 4; k = w.read(t, 48).split(b"\0")[0].decode("latin1"); said[part] = known.get(k, "a name"); w.ret(0, KEEP)
        return f
    m.replace(0x528FE0, keep("body")); m.replace(0x529060, keep("head")); m.replace(0x5290E0, keep("red")); m.replace(0x528E00, lambda w: w.ret())
    def under(w): o = w.arg(3); w.put(o, what, code); w.ret(int(code > 0), 16)
    real or m.replace(0x414C40, under); p.flag(tip + 0x64, 9); m.call(0x4123F0, p.b); return byte(m, tip + 0x64), said["body"], said["red"]
KEEP = 0
@case("board_life.md Tool tips", "packets: the red line is the first that holds of loading, sun (not on a belt), missing plant; machine mode and zombie packets have texts of their own; the match modes say when it is bought or no hole is there", 3)
def t_packets():
    out = {}
    def go(name, kind, level=9, mode=0, sun=5000, ready=1, copy=-1, plants=(), free=0):
        p = Play(level, mode, sun=sun); m = p.m; m.put(0x731C50, m.app); [m.add_plant(*q) for q in plants]; p.set(0, kind, copy); p.flag(p.packet(0) + 0x48, ready); p.flag(m.app + 0x934, free); out[name] = tips(p, p.packet(0), 4)[1:]
    go("0", 0); go("0, loading and poor", 0, sun=0, ready=0); go("0, poor", 0, sun=50); go("0, belt", 0, 10, sun=0); go("41, poor", 41, sun=0); [go(k, k) for k in range(40, 48)]; go("copied 41", 48, copy=41); go("41 over 1", 41, plants=[(3, 2, 1)]); go("0, free switch", 0, sun=0, ready=0, free=1)
    go("mode 18, sun", 0x38, 1, 18); go("mode 18, diamond", 0x39, 1, 18); go("mode 18, 0", 0, 1, 18, sun=0); go("mode 23, 58", 58, 1, 23); go("mode 23, 59, poor", 59, 1, 23, sun=0); [go(f"mode 61, {k}", k, 1, 61) for k in range(60, 75)]
    for k in (7, 10, 23, 54, 55): go(f"mode 20, {k}", k, 1, 20)
    go("mode 24, 7 bought", 7, 1, 24, ready=0); go("mode 20, 55 no hole", 55, 1, 20, ready=0)
    want = {"0": "", "0, loading and poor": "loading", "0, poor": "sun", "0, belt": "", "41, poor": "sun", 40: "needs 7", 41: "needs 1", 42: "needs 10", 43: "needs 16", 44: "needs 39", 45: "needs 31", 46: "needs 21", 47: "needs two 34", "copied 41": "needs 1", "41 over 1": "", "0, free switch": "free", "mode 18, 0": "", "mode 23, 59, poor": "sun", "mode 24, 7 bought": "bought", "mode 20, 55 no hole": "no hole"}
    return "red lines " + str({k: out[k][1] for k in want}) + "; texts of their own " + str({k: v[0] for k, v in out.items() if v[0] != "a name"}), all(out[k][1] == v for k, v in want.items()) and [out[f"mode 61, {k}"][0] for k in range(60, 75)] == [f"enemy {i}" for i in range(15)] and all(out[f"mode 20, {k}"][0] == w for k, w in ((7, "up 7"), (10, "up 10"), (23, "up 23"), (54, "shuffle"), (55, "fill hole")))
@case("board_life.md Tool tips", "every tool has one; none with something in hand, while paused, after a loss, with the pointer outside, while the level stands still or fades; with the hammer or while aiming packets still have theirs", 3)
def t_tools():
    p = Play(9); names = [tips(p, 0, c)[1] for c in range(5, 16)]; out = {}; p.set(0, 0)
    for name, how in (("packet", lambda p: 0), ("packet in hand", lambda p: p.grab(1, 0)), ("hammer", lambda p: p.grab(7)), ("aim", lambda p: p.grab(8)), ("paused", lambda p: p.flag(p.b + 0x17C)), ("lost", lambda p: p.m.put(p.m.app + 0x91C, 4)), ("outside", lambda p: p.flag(p.mouse + 0x104, 0)), ("0x5760", lambda p: p.m.put(p.b + 0x5760, 1)), ("fading", lambda p: p.m.put(p.b + 0x5618, 5)), ("he talks", lambda p: p.m.put(p.m.app + 0x964, 1))): q = Play(9); q.set(0, 0); how(q); out[name] = tips(q, q.packet(0), 4)[0]
    empty = tips(p, 0, 0)[0], tips(p, 0, 3)[0]; return f"5 to 15: {names}; shown: {out}; over nothing and over a coin {empty}", names == ["shovel", "can", "fertiliser", "spray", "record player", "chocolate", "glove", "sale", "wheelbarrow", "tree food", "next garden"] and [k for k, v in out.items() if v] == ["packet", "hammer", "aim"] and empty == (0, 0)
@case("board_life.md Tool tips", "while plants are chosen: the zombies on the street have name and, with the almanac, an invitation to click (not type 32); not over the bank or the buttons of the choice, nor when the street is not open for looking", 2)
def t_street():
    out = {}
    def go(name, kind=0, almanac=1, open_=1, over=0, bank=0, wave=-2):
        p = Play(9, state=2); m = p.m; z = m.add_zombie(kind, 2); place(m, z, 600); m.put(z + 0x6C, wave); ch = m.alloc(0x200); m.put(m.app + 0x874, ch); bs = [m.alloc(0x140) for _ in range(3)]; m.put(ch + 0xA8, bs[0], bs[1]); m.put(ch + 0xB8, bs[2]); p.flag(p.intro + 0x2C, open_)
        m.replace(0x44CA20, lambda w: w.ret()); usable = [r for r in (0,)]; m.replace(USABLE, lambda w: w.ret(over)); m.replace(0x4980B0, lambda w: w.ret(bank, pops(0x4980B0))); m.replace(ALMANAC, lambda w: w.ret(almanac)); m.replace(0x411C70, lambda w: w.ret(z, pops(0x411C70))); out[name] = tips(p)[:2]
    from brief import ROWS; USABLE = next(a for a, r in ROWS.items() if r["name"] == "Button_IsUsable"); ALMANAC = next(a for a, r in ROWS.items() if r["name"] == "App_KnowsAlmanac")
    go("zombie"); go("no almanac", almanac=0); go("type 32", 32); go("type 20", 20); go("street closed", open_=0); go("over a button", over=1); go("over the bank", bank=1); go("a zombie of a wave", wave=0)
    return f"(shown, line below the name): {out}", list(out.values()) == [(1, "click to look"), (1, ""), (1, ""), (1, "click to look"), (0, ""), (0, ""), (0, ""), (0, "")]
@case("board_life.md, zombie under the pointer", "the one drawn lowest; not those dying, nor in the choice of plants types 26 to 31", 1)
def t_zombie():
    p = Play(9); m = p.m; a = zs = m.add_zombie(0, 1); b = m.add_zombie(0, 2); [place(m, z, 400) for z in (a, b)]; m.put(b + 0xC, m.i32(a + 0xC) + 40); r = m.alloc(16); find = lambda x, y: m.call(0x411C70, p.b, x, y, eax=x, edx=p.b, ecx=y) & 0xFFFFFFFF; both = [y for y in range(0, 600, 5) if find(450, y)]; mid = both[len(both) // 2]; first = [find(450, y) == b for y in both]
    dying = []
    for s in (1, 2, 3): m.put(b + 0x28, s); dying.append(any(find(450, y) == b for y in both))
    m.put(b + 0x28, 0); m.put(m.app + 0x91C, 2); kinds = [k for k in range(33) if (m.put(b + 0x24, k), any(find(450, y) == b for y in both))[1]]; return f"where both boxes meet the lower one is taken: {first[-1] and not first[0]}; dying ones {dying}; types in the choice {runs(kinds)}", first[-1] and not first[0] and not any(dying) and runs(kinds) == "0-25 32"

# The end of a level
GOES = {"Challenge_ClearForNextRound": "clear", "Challenge_PlaceVases": "vases", "Challenge_PlacePuzzlePlants": "plants", "Board_TrySave": "save", "CrazyDave_Enter": "he comes", "CrazyDave_Say": "he speaks", "Survival_NextRound": "next round", "Challenge_SaveRecord": "record", "Music_Stop": "music off"}
def address(name): from brief import ROWS; return next(a for a, r in ROWS.items() if r["name"] == name)
def ends(p, log): listen(p.m, log, {address(n): t for n, t in GOES.items()}); p.m.replace(0x5237C0, lambda w: (log.append(f"sound {w.eax}") if w.eax in (0x65, 0x3B) else 0, w.ret(0, 4)))
@case("level_end.md After the reward is picked up", "fades 600, in the five levels 500; with rounds left 500 to the next one, record or save and music as the mode has it; mode 31 four times; picked up when not playing: over at once", 3)
def e_won():
    out = {}
    def go(name, level=6, mode=0, done=0, state=3, sound=0, trophies=0, rounds=0):
        p = Play(level, mode, state=state, rounds=rounds); m = p.m; log = []; ends(p, log); m.put(p.ch + 0x6C, done); [m.put(p.b + 0x63C + 4 * i, 900) for i in range(6)]; m.put(p.b + 0x561C, 0); m.put(m.app + 0x950, m.alloc(4)); m.write(m.app + 0x9E5, bytes([1 - sound])); left = [trophies]; m.replace(address("App_CountTrophies"), lambda w: (left.append(0), w.ret(left.pop(0), pops(address("App_CountTrophies"))))); p.grab(1, 0); m.put(p.hand + 0x24, 0); m.put(p.b + 0x5618, -1)
        m.call(0x40F860, ecx=p.b); out[name] = (m.i32(p.b + 0x5618), m.i32(p.b + 0x561C), byte(m, p.b + 0x5614), p.held, m.i32(p.b + 0x5620), "+".join(log), m.i32(p.b + 0x63C))
    for lv in (6, 9, 19, 29, 39, 49): go(f"level {lv}", lv)
    go("level 11", 11); go("level 50, sounds on", 50, sound=1); go("level 6, sounds on", 6, sound=1); go("mode 16, all but one trophy", 1, 16, sound=1, trophies=47); go("no longer playing", 6, state=4)
    for mode, dones in ((1, (0, 1, 2, 3, 4)), (6, (3, 4)), (11, (9,)), (31, (0, 3, 4)), (60, (0,)), (51, (0, 1)), (70, (0,)), (61, (0,))): [go(f"mode {mode}, {d} rounds done", 1, mode, d) for d in dones]
    [go(f"level 35, {d} rounds done", 35, 0, d) for d in (0, 1, 2)]
    want = {**{f"level {n}": (600, 0, 0, 0, 200 if n > 10 else 0, "music off", 900) for n in (6, 11)}, **{f"level {n}": (500, 0, 0, 0, 200 if n > 10 else 0, "music off", 900) for n in (9, 19, 29, 39, 49)}, "level 50, sounds on": (600, 0, 0, 0, 200, "music off+sound 101", 900), "level 6, sounds on": (600, 0, 0, 0, 0, "music off+sound 59", 900), "mode 16, all but one trophy": (600, 0, 0, 0, 200, "music off+sound 101", 900), "no longer playing": (-1, 0, 1, 0, 0, "", 900)}
    last = [k for k, v in out.items() if k.startswith(("mode", "level 35")) and v[0] == 600]; more = {k: v for k, v in out.items() if v[1] == 500}
    return f"(0x5618, 0x561c, over, in hand, first mower in, calls, ice left): { {k: out[k] for k in want} }; also 600: {last}; 500 to the next round: { {k: (v[3], v[5], v[6]) for k, v in more.items()} }", all(out[k] == v for k, v in want.items()) and last == ["mode 16, all but one trophy", "mode 1, 4 rounds done", "mode 6, 4 rounds done", "mode 31, 4 rounds done", "mode 51, 0 rounds done", "mode 51, 1 rounds done", "mode 61, 0 rounds done", "level 35, 2 rounds done"] and all(v[3] == 1 and v[4] == 0 for v in more.values()) and {k: v[5] for k, v in more.items() if v[5]} == {"mode 31, 0 rounds done": "next round", "mode 31, 3 rounds done": "next round", "mode 60, 0 rounds done": "record", "mode 70, 0 rounds done": "record"} and all((v[6] == 500) == k.startswith(("mode 1,", "mode 6,", "mode 11,")) for k, v in more.items())
@case("level_end.md With rounds left", "0x561c counts down; level 35 at 300: he comes, the field is cleared, the count jumps to 100 and stands still while he speaks; survival saves at 1; at 0 vases, puzzle plants, the lawn of mode 31 or the end", 3)
def e_count():
    out = {}
    def go(name, level=6, mode=0, done=0, count=2, talks=0):
        p = Play(level, mode); m = p.m; log = []; ends(p, log); m.put(p.ch + 0x6C, done); m.put(p.b + 0x561C, count); m.put(p.b + 0x5618, -1); m.put(m.app + 0x964, talks); m.call(0x40F3F0, p.b); out[name] = (m.i32(p.b + 0x561C), "+".join(log), byte(m, p.b + 0x5614))
    go("mode 1 at 3", 1, 1, count=3); go("mode 1 at 2", 1, 1); go("mode 1 at 1", 1, 1, count=1); go("mode 60 at 2", 1, 60); go("mode 60 at 1", 1, 60, count=1); go("mode 60, he speaks", 1, 60, count=1, talks=1); go("mode 51 at 1", 1, 51, count=1); go("mode 70 at 1", 1, 70, count=1); go("mode 31 at 1", 1, 31, count=1); [go(f"level 35 at 301, {d} rounds done", 35, 0, d, 301) for d in (0, 1)]; go("level 35 at 300", 35, count=300); go("level 35 at 1", 35, count=1); go("level 35, he speaks", 35, count=50, talks=1)
    want = {"mode 1 at 3": (2, "", 0), "mode 1 at 2": (1, "save", 0), "mode 1 at 1": (0, "", 1), "mode 60 at 2": (1, "", 0), "mode 60 at 1": (0, "clear+vases", 0), "mode 60, he speaks": (1, "", 0), "mode 51 at 1": (0, "", 1), "mode 70 at 1": (0, "clear+plants", 0), "mode 31 at 1": (0, "", 0), "level 35 at 301, 0 rounds done": (100, "he comes+he speaks+clear", 0), "level 35 at 301, 1 rounds done": (100, "he comes+he speaks+clear", 0), "level 35 at 300": (299, "", 0), "level 35 at 1": (0, "", 0), "level 35, he speaks": (50, "", 0)}
    return f"(count, calls, over): {out}", out == want
@case("level_end.md After the reward is picked up, 3 to 4", "from 200 on, then every 40, a mower leaves a coin of type 2; the sound at 300 not in the five levels, nor between rounds; not in levels 1 to 10 the first time; at 0 over", 2)
def e_fade():
    out = {}
    for name, level, mode, rounds in (("level 11", 11, 0, 0), ("level 6", 6, 0, 0), ("level 6, later", 6, 0, 1), ("level 19", 19, 0, 0), ("mode 16", 1, 16, 0), ("mode 1, 0 rounds done", 1, 1, 0)):
        p = Play(level, mode, begin=True, rounds=rounds); m = p.m; m.put(p.b + 0x5618, 600); m.put(p.b + 0x5620, 200); n = 0; at_ = []; bell = []; coins = len(m.coins()); m.sounds.clear(); man = m.alloc(8); m.put(man, table(m, {8: (1, lambda w: 0)})); m.put(m.app + 0x514, man); mowers = len(m.records(0x118, 0x48, 0x30))
        sound = hex(m.u32(0x72F170))
        while not byte(m, p.b + 0x5614) and n < 700: m.call(0x40F3F0, p.b); n += 1; k = len(m.coins()); at_ += [n] if k != coins else []; coins = k; bell += [n] if sound in m.sounds else []; m.sounds.clear()
        out[name] = (n, mowers, at_, bell)
    good = lambda v, bells=[300]: v[0] == 600 and v[2] == [200 + 40 * i for i in range(v[1])] and v[3] == bells
    return f"(updates, mowers, coins at, sound at): {out}", good(out["level 11"]) and out["level 6"][2] == [] and good(out["level 6, later"]) and good(out["level 19"], []) and good(out["mode 16"]) and out["mode 1, 0 rounds done"][2:] == ([], [])

# What a fallen enemy leaves
def drop(level=12, mode=0, roll=0, value=1, wave=10, fallen=0, rounds=0, sun=100, given=0, money=0, slots=1, choc=1, have=1000, full=0, taco=0, twice=0, lying=0, taken=0, begin=False):
    p = Play(level, mode, begin=begin, sun=sun, rounds=rounds); m = p.m; b = p.b; m.put(m.user + 0x240, slots); m.put(m.user + 0x23C, choc); m.put(m.user + 0x254, have); m.put(m.user + 0x54, money); m.put(b + 0x5594, wave); m.put(b + 0x5598, fallen); p.flag(b + 0x5764, given); m.put(m.user + 0x34C, taco, taco); m.put(m.user + 0x37C, 32 * full)
    c = lying and m.call(0x40FF90, 300, 300, lying, 3, ecx=b) & 0xFFFFFFFF; c and p.flag(c + 0x50, taken); got = []; m.replace(0x6052F0, lambda x: x.ret(roll)); m.replace(0x40FF90, lambda x: (got.append(x.arg(2)), x.ret(b, 16))); m.call(0x420960, 300, 200, value, edi=b); return "+".join(map(str, got)) or "-"
@case("rules.md What a fallen zombie leaves", "borders of the chances per point; garden plants not in the first adventure or a full garden; chocolate only bought and below ten; coin 3 needs a slot bought", 2)
def r_chances():
    row = lambda rolls, **k: "".join({"17": "p", "23": "c", "3": "3", "2": "2", "1": "1", "-": "-"}[drop(roll=r, **k)] for r in rolls); out = {"later adventure": row((23, 24, 95, 96, 109, 110, 345, 346, 2595, 2596), rounds=1), "first adventure": row((0, 13, 14, 249, 250, 2499, 2500), choc=0), "survival": row((11, 12, 47, 48), level=1, mode=1, rounds=1), "endless": row((2, 3, 11, 12), level=1, mode=13, rounds=1), "garden full": row((0, 71), rounds=1, full=1), "ten chocolates": row((24,), rounds=1, have=1010), "nine": row((24,), rounds=1, have=1009), "no slot": row((0,), choc=0, slots=0), "10 points": row((139, 140, 24999, 25000), choc=0, value=10)}
    return f"p plant, c chocolate, digits coins: {out}", out == {"later adventure": "pcc33222211-"[:0] + out["later adventure"], "first adventure": "3322" + "11-", "survival": "pcc3", "endless": "pcc3", "garden full": "cc", "ten chocolates": "3", "nine": "c", "no slot": "2", "10 points": "321-"} or False
@case("rules.md What a fallen zombie leaves", "after 70 only notes and hammer suns; bowling levels no money but plants and chocolate; hammer suns by the sun there is: 2,500, 1,200, 600, 300 more per point; mode 27 five times rarer", 3)
def r_special():
    out = {}
    out["70, 71 fallen"] = [drop(fallen=n, roll=300) for n in (70, 71)]; out["bowling 5, 17, 33, 16"] = [drop(5, roll=300), drop(1, 17, roll=300, rounds=1), drop(1, 33, roll=300, rounds=1), drop(1, 16, roll=300, rounds=1)]; out["bowling, plant and chocolate"] = [drop(1, 17, roll=r, rounds=1) for r in (0, 12)]
    out["mode 27"] = [drop(1, 27, roll=r, rounds=1) for r in (2, 3)]
    def last(sun, value=1):
        lo, hi = 0, 29999
        while hi - lo > 1: mid = (lo + hi) // 2; lo, hi = (mid, hi) if (mid < 2500 * value or drop(15, roll=mid, sun=sun, value=value, fallen=71) == "4+4+4") else (lo, mid)
        return lo + 1 - 2500 * value
    out["hammer, suns by sun"] = {s: last(s) for s in (0, 200, 201, 350, 351, 500, 501)}; out["mode 30"] = drop(1, 30, roll=2600, fallen=71, rounds=1); out["hammer below 2,500"] = drop(15, roll=2499, fallen=0)
    return f"{out}", out["70, 71 fallen"] == ["1", "-"] and out["bowling 5, 17, 33, 16"] == ["-", "-", "-", "1"]
@case("rules.md What a fallen zombie leaves", "levels 22 and 36 the first time: coin 25 and 26 from the sixth wave on, once; level 11: something certain from wave 6 until anything has come, money only while what is owned, on its way to the counter (not what lies there) and due for the mowers stays below 750, 5,000, 20,000 or 80,000 (0 to 3 slots bought)", 3)
def r_first():
    out = {"level 22": [drop(22, roll=29999, **k) for k in ({}, {"wave": 5}, {"wave": 6}, {"taco": 1}, {"rounds": 1}, {"lying": 25})], "level 36": [drop(36, roll=29999, **k) for k in ({}, {"wave": 5}, {"wave": 6}, {"taco": 1}, {"rounds": 1}, {"lying": 26})], "level 11": [drop(11, roll=29999, slots=0, **k) for k in ({}, {"wave": 5}, {"wave": 6}, {"given": 1}, {"rounds": 1}, {"fallen": 71})]}
    def limit(slots, **k):
        lo, hi = -1, 9999
        while hi - lo > 1: mid = (lo + hi) // 2; lo, hi = (lo, mid) if drop(11, roll=2000, slots=slots, money=mid, **k) == "-" else (mid, hi)
        return 10 * hi
    out["level 11, a coin of 10 is held back from this money on, by slots bought"] = v = {s: limit(s) for s in range(4)}; out["with a coin of 50 lying there"] = limit(0, lying=2); out["with one on its way to the counter"] = w = limit(0, lying=2, taken=1); out["with five mowers"] = z = limit(0, begin=True); return f"{out}", out["level 22"] == ["25", "-", "25", "-", "-", "-"] and out["level 36"] == ["26", "-", "26", "-", "-", "-"] and out["level 11"] == ["1", "-", "1", "-", "-", "-"] and (*v.values(), w, z) == (740, 4990, 19990, 79990, 690, 490) and out["with a coin of 50 lying there"] == 740
class Garden(Play):
    """The same for the garden (mode 43)."""
    def __init__(p, plants, place=0, **k):
        from garden import garden
        p.m = m = garden(plants, place=place, **k); p.b = b = m.board; m.put(m.app + 0x868, b); p.mouse = m.alloc(0x200); m.put(m.app + 0x320, p.mouse); p.ch = m.u32(b + 0x178); p.hand = m.u32(b + 0x150); p.bank = m.u32(b + 0x15C); p.intro = m.u32(b + 0x174); m.put(m.app + 0x91C, 3)
@case("playing.md What is under the pointer", "in the garden: tools the player has (16 kinds of place), the snail with chocolate only if it has had none for an hour, with an empty hand only while it sleeps; an arrow at x 564 once another garden is there", 2)
def u_garden():
    p = Garden([(0, 0, 1, 1, 0)]); m = p.m; row = lambda: "".join("-" if not (c := p.under(x, 30)) else chr(97 + c) for x in range(10, 700, 35)); out = {"bare": row()}; [m.put(m.user + o, 1) for o in (0x224, 0x228, 0x22C, 0x254, 0x238, 0x230, 0x234)]; out["all"] = row(); p.grab(9); out["can in hand"] = row(); p.grab(0)
    g = grid(p, 10, 0, 0); floats(m, g + 0x24, 400.0, 400.0); snail = {}
    for held, ate, state in ((0, 99999, 23), (0, 99999, 19), (13, 99999, 19), (13, 3601, 19), (13, 3600, 19), (13, 3599, 23), (9, 99999, 23)): p.grab(held); m.put(m.user + 0x340, m.now - ate); m.put(g + 0xC, state); snail[held, ate, state] = p.under(430, 430)
    p.grab(0); m.put(g + 0xC, 23); xs = [x for x in range(300, 600) if p.under(x, 430) == 20]; ys = [y for y in range(300, 600) if p.under(430, y) == 20]
    return f"tools by letter (a = 0) along the top: {out}; snail (held, seconds since its chocolate, state): {snail}; its box x {runs(xs)}, y {runs(ys)} for a place at 400, 400", list(snail.values()) == [20, 0, 20, 20, 20, 0, 0]
@case("playing.md What is under the pointer, plant", "in the garden the can takes the plant under the pointer if it is thirsty, else a thirsty one 30 left and 20 up of it", 2)
def u_can():
    p = Garden([(0, 0, 2, 2, 0), (1, 0, 3, 2, 0)]); m = p.m; o = m.alloc(8); a, b = [next(q for q in m.plants() if m.i32(q + 0x13C) == k) for k in (0, 1)]; ax, ay = m.i32(a + 8) + 40, m.i32(a + 0xC) + 40; bx = m.i32(b + 8) + 40; name = {a: "left", b: "right", 0: "none"}; out = {}
    for held in (0, 9):
        for dry in ((a, b), (a,), (b,), ()): p.grab(held); m.replace(0x52CD50, lambda w: w.ret(int(w.eax in dry), pops(0x52CD50))); s = []; [s.append(name[m.u32(o)]) for x in range(ax, bx + 70, 10) if (m.put(o, 0, 0), m.call(0x414980, x, ay, o, esi=p.b))]; out[held, "+".join(name[d] for d in dry) or "none dry"] = {n: s.count(n) for n in ("left", "right", "none")}
    return f"places 10 apart from one to the next plant that hit each, (held, dry ones): {out}", out[0, "left"] == out[0, "none dry"] and out[9, "left"]["left"] > out[0, "left"]["left"]
@case("playing.md Clicks, buttons", "a press on a button makes its sound only, the right button does not; the arrow leads to the next garden, at the tree back", 2)
def c_press():
    out = {}
    def go(name, mode, which=0, n=1, hit=0, held=0):
        p = Play(9); m = p.m; log = []; m.put(m.app + 0x918, mode); listen(m, log, {address("ZenGarden_NextGarden"): "next garden", address("TreeOfWisdom_Leave"): "leaves", 0x411A30: "", 0x414570: "held tool", 0x415120: "tool"}); m.replace(address("Challenge_Click"), lambda w: w.ret(0, pops(address("Challenge_Click")))); m.replace(0x414C40, lambda w: (w.put(w.arg(3), 0, hit), w.ret(int(hit > 0), 16))); which and button(p, which); p.grab(held); p.click(700, 10, n); out[name] = "+".join(log + ["sound"] * len(m.sounds)) or "nothing"
    go("menu", 0, 0x160); go("menu, right", 0, 0x160, -1); [go(f"second, mode {k}", k, 0x164) for k in (0, 31, 43, 50, 71)]; go("second, right, mode 43", 43, 0x164, -1); go("arrow in the garden", 43, hit=15); go("arrow at the tree", 50, hit=15); [go(f"tool {k} in hand", 43, held=k) for k in range(9, 18)]; [go(f"tool {k}", 43, hit=k) for k in range(6, 15)]
    return f"{out}", [out[k] for k in ("menu", "menu, right", "second, mode 0", "second, mode 31", "second, mode 43", "second, mode 50", "second, right, mode 43", "arrow in the garden", "arrow at the tree")] == ["sound", "nothing", "nothing", "sound", "sound", "sound", "nothing", "next garden+sound", "leaves+sound"] and all(out[f"tool {k} in hand"] == "held tool" for k in range(9, 18)) and all(out[f"tool {k}"] == "tool" for k in range(6, 15))
@case("playing.md Clicks, last line", "with the developer switch a click between two rounds cuts the pause and the ice to 2 updates; not in the vase levels", 1)
def c_switch():
    out = {}
    for name, mode, on, count in (("on", 1, 1, 400), ("off", 1, 0, 400), ("mode 60", 60, 1, 400), ("no pause", 1, 1, 0)): p = Play(1, mode); m = p.m; m.put(p.b + 0x561C, count); m.put(p.b + 0x63C, 900, 0, 1, 900, 5, 2); p.flag(m.app + 0x915, on); p.click(400, 580); out[name] = (m.i32(p.b + 0x561C), [m.i32(p.b + 0x63C + 4 * i) for i in range(6)])
    return f"(pause, ice per row): {out}", out == {"on": (2, [2, 0, 1, 2, 2, 2]), "off": (400, [900, 0, 1, 900, 5, 2]), "mode 60": (400, [900, 0, 1, 900, 5, 2]), "no pause": (0, [900, 0, 1, 900, 5, 2])}
@case("tutorial.md and text.md", "while a message flies in or out the text of a lesson waits, and the flying one is cut to 101 updates more than 0x294", 3)
def l_waits():
    out = {}
    for state in range(1, 19):
        for full in (0, 1):
            p = Play(9); m = p.m; full and m.add_plant(3, 2, 0); a = m.u32(p.b + 0x158); m.put(a + 0x290, 0, 50); m.put(a + 0x88, 900); m.put(a + 0x318, -1); m.put(p.b + 0x5594, 1); m.call(0x418160, p.b, state); out[state, full] = (m.i32(a + 0x318), m.i32(a + 0x88))
    say = {k: v for k, v in out.items() if v != (-1, 900)}; cut = {v[1] for v in say.values()}; q = Play(9); q.m.put(q.b + 0x5594, 0); q.m.call(0x418160, q.b, 8)
    return f"states whose text waits (style): { {k: v[0] for k, v in say.items()} }; time left of the flying one with 50 there: {sorted(cut)}; first wave after state 8 in {q.m.i32(q.b + 0x55B4)}", {k[0] for k in say} == {1, 2, 3, 4, 13, 15, 16, 17, 18} and 151 in cut

# The board: what comes, what goes
@case("level_end.md The last zombie's reward", "what each level and mode leaves, also level 50 later, the last missing trophy and trophies already won; ten coins and the next round in mode 31", 3)
def e_reward():
    out = {}
    def go(name, level=1, mode=0, rounds=0, done=0, kind=0, won=0, missing=5, count=0, wave=0, other=0, last=1, given=0, ending=-1, pause=0, over=0, vases=1):
        p = Play(level, mode, rounds=rounds); m = p.m; z = m.add_zombie(kind, 2); place(m, z, 500); p.flag(z + 0xBA, 0); other and place(m, m.add_zombie(0, 1), 600); m.put(p.ch + 0x6C, done); m.put(p.b + 0x5594, m.i32(p.b + 0x557C) - (not last)); m.put(p.b + 0x55B4, count); m.put(z + 0x6C, wave); p.flag(p.b + 0x5624, given); p.flag(p.b + 0x5614, over); m.put(p.b + 0x5618, ending); m.put(p.b + 0x561C, pause); got = []; m.replace(address("App_ModeWon"), lambda w: w.ret(won, pops(address("App_ModeWon")))); m.replace(address("App_TrophiesMissing"), lambda w: w.ret(missing, pops(address("App_TrophiesMissing")))); m.replace(address("VaseBreaker_AllDone"), lambda w: w.ret(vases, pops(address("VaseBreaker_AllDone"))))
        m.replace(0x40FF90, lambda w: (got.append(w.arg(2)), w.ret(p.b, 16))); m.replace(0x40F860, lambda w: (got.append("round"), w.ret())); m.replace(address("Challenge_RoundPresent"), lambda w: (got.append("present"), w.ret(0, pops(address("Challenge_RoundPresent"))))); m.call(0x544900, z); out[name] = "+".join(map(str, dict.fromkeys(got))) + (f" x{len(got) - 1}" if len(got) > 2 else "") or "-"
    for lv in (1, 4, 9, 14, 19, 24, 29, 34, 39, 44, 49): go(f"level {lv}", lv)
    for lv in (1, 4, 9, 49): go(f"level {lv}, later", lv, rounds=1)
    go("level 50, type 25", 50, kind=25); go("level 50 later, type 25", 50, kind=25, rounds=1); go("level 50, type 0", 50)
    go("mode 16", 1, 16); go("mode 16 won before", 1, 16, won=1); go("mode 16, last trophy", 1, 16, missing=1); go("mode 1, 3 rounds", 1, 1, done=3); go("mode 1, 4 rounds", 1, 1, done=4); go("mode 31, 3 rounds", 1, 31, done=3); go("mode 31, 4 rounds", 1, 31, done=4); go("mode 35, type 0", 1, 35); go("mode 35, type 25", 1, 35, kind=25); go("mode 18", 1, 18)
    go("mode 51", 1, 51); go("mode 60", 1, 60); go("mode 60, vases left", 1, 60, vases=0); go("level 35, 1 round", 35, done=1); go("level 35, 2 rounds", 35, done=2)
    go("level 15", 15); go("level 15, countdown runs", 15, count=1); go("waves left", 6, last=0); go("another enemy", 6, other=1); go("one of the street", 6, wave=-2); go("made up", 6, wave=-3); go("given", 6, given=1); go("fades", 6, ending=0); go("pause", 6, pause=1); go("over", 6, over=1)
    want = {"level 1": "7", "level 4": "9", "level 9": "15", "level 14": "10", "level 19": "15", "level 24": "11", "level 29": "15", "level 34": "14", "level 39": "15", "level 44": "13", "level 49": "15", "level 1, later": "18", "level 4, later": "18", "level 9, later": "15", "level 49, later": "15", "level 50, type 25": "21", "level 50 later, type 25": "18", "level 50, type 0": "-", "mode 16": "8", "mode 16 won before": "18", "mode 16, last trophy": "22", "mode 1, 3 rounds": "round", "mode 1, 4 rounds": "8", "mode 31, 3 rounds": "round+4 x10", "mode 31, 4 rounds": "8", "mode 35, type 0": "-", "mode 35, type 25": "8", "mode 18": "-", "mode 51": "8", "mode 60": "present", "mode 60, vases left": "-", "level 35, 1 round": "present", "level 35, 2 rounds": "7", "level 15": "7", "level 15, countdown runs": "-"}
    return f"{out}", all(out[k] == v for k, v in want.items()) and all(v == "-" for k, v in out.items() if k not in want)
@case("level_end.md A lost level", "modes 23, 31, 60, 70 and zombie puzzles show their message at once, all others walk into the house; the record of flags; a second one changes nothing", 2)
def e_lost():
    from survey import IMG, offset
    out = {}
    for mode, done, best in ((0, 0, 0), (1, 3, 1), (1, 3, 9), (15, 3, 1), (16, 0, 0), (23, 0, 0), (31, 2, 0), (60, 0, 0), (59, 0, 0), (70, 0, 0), (61, 0, 0)):
        p = Play(9, mode); m = p.m; m.write(0x4168F0, IMG[offset(0x4168F0):offset(0x4168F0) + 8]); m.u.ctl_flush_tb(); z = m.add_zombie(0, 2); place(m, z, -101); log = []; listen(m, log, {address("Zombie_WalkIntoHouse"): "walk", address("Intro_StartLosing"): "", address("GameOverDialog_Construct"): "message", address("Player_Save"): "saved", address("Board_ReleaseZombies"): "", address("App_AddReanim"): "", address("Reanim_SetPart"): "", address("Reanim_TrackNumber"): ""}, value=(rec := m.alloc(0x400))); m.put(rec + 0x58, m.alloc(0x400)); track = address("Reanim_TrackNumber"); m.replace(track, lambda w: w.ret(0, pops(track))); vt = m.u32(m.app); m.put(p.ch + 0x6C, done); mode and m.put(m.user + 0x58 + 4 * mode, best); m.put(p.b + 0x5594, 12); own = m.alloc(0x300); m.write(own, m.read(vt, 0x300)); m.put(m.app, own); stub = m.alloc(16); m.replace(stub, lambda w: w.ret(0, 16)); m.put(own + 0x12C, stub)
        m.call(0x4168F0, p.b, z, seconds=20); again = len(log); m.i32(m.app + 0x91C) == 4 and m.call(0x4168F0, p.b, z, seconds=20); out[mode, done, best] = ("+".join(log), m.i32(m.app + 0x91C), m.i32(m.user + 0x58 + 4 * mode) if 0 < mode < 16 else 0)
    return f"(mode, rounds done, record): (what follows, state, record): {out}", all(("walk" in v[0], v[1]) == ((True, 4) if k[0] in (0, 1, 15, 16, 59) else (False, 3)) for k, v in out.items()) and out[1, 3, 9][2] == 9 and out[1, 3, 1][2] > 1
@case("board_life.md Starting a wave", "pool: two in levels 21, 22, 31, 32, three elsewhere; roof: two in 41 and 42, else three; nothing from pool or sky while the pool is frozen, nothing at all in modes 16 and 32", 2)
def b_hidden():
    out = {}
    for level, mode, frozen in [(n, 0, 0) for n in (*range(21, 26), *range(31, 36), *range(41, 46))] + [(1, 3, 0), (1, 5, 0), (1, 16, 0), (1, 32, 0), (22, 0, 100), (42, 0, 100)]:
        p = Play(level, mode); m = p.m; m.put(p.b + 0x5630, frozen); m.put(p.b + 0x5594, 5); m.call(0x4161F0, edi=p.b); zs = m.zombies(); scene = m.i32(p.b + 0x5564); out[level, mode, frozen] = (scene, len([z for z in zs if m.i32(z + 0x24) != 20]) if scene < 4 else len([z for z in zs if m.i32(z + 0x24) == 20]))
    return f"(level, mode, frozen): (scene, how many): {out}", all(out[n, 0, 0][1] == 2 for n in (21, 22, 31, 32, 41, 42)) and all(out[n, 0, 0][1] == 3 for n in (23, 24, 25, 33, 34, 43, 44, 45)) and out[1, 3, 0][1] == out[1, 5, 0][1] == 3 and all(out[k][1] == 0 for k in ((1, 16, 0), (1, 32, 0), (22, 0, 100), (42, 0, 100)))
@case("board_life.md Graves", "new graves in hammer levels keep off plants as long as a free square is left; what is planted there goes; no more than squares", 2)
def b_graves():
    out = {}
    for name, free, n in (("nine, half planted", 15, 9), ("sixteen, half planted", 15, 16), ("forty", 30, 40)):
        p = Play(15); m = p.m; [m.put(g + 8, 99) for g in items(m, 1)]; [m.add_plant(c, r, 0) for c in range(3, 9) for r in range(5) if (c + r) % 2 and free == 15]; before = len(m.plants()); m.call(0x429920, p.ch, n); g = items(m, 1); left = [q for q in m.plants() if not byte(m, q + 0x141)]; out[name] = (len(g), before - len(left), len({(m.i32(a + 0x10), m.i32(a + 0x14)) for a in g}))
    return f"(graves, plants gone, squares): {out}", out == {"nine, half planted": (9, 0, 9), "sixteen, half planted": (16, 1, 16), "forty": (30, 0, 30)}
@case("board_life.md Round the lawn, meter", "before the first wave only in modes 18, 20, 24, 35, 49, the zombie puzzles and level 50; later in all but 22, 36, 40, 71, 72, garden, tree, vases", 2)
def b_meter():
    early, late = [], []; p = Play(6); m = p.m
    for mode in range(0, 73): m.put(m.app + 0x918, mode); [(m.put(p.b + 0x5628, v), yes(m.call(0x41A880, edx=p.b)) and to.append(mode)) for v, to in ((0, early), (10, late))]
    m.put(m.app + 0x918, 0); m.put(m.user + 0x50, 50); m.put(p.b + 0x5628, 0); boss = yes(m.call(0x41A880, edx=p.b)); return f"early {runs(early)}, level 50 {boss}; later not in {runs([k for k in range(73) if k not in late])}", early == [18, 20, 24, 35, 49, *range(61, 71)] and boss and [k for k in range(73) if k not in late] == [22, 36, 40, 43, 50, *range(51, 61), 71, 72]
@case("board_life.md, big ones", "counted: types 23 and 32 with a head, not dying, not of the street", 1)
def b_big():
    p = Play(9); m = p.m; out = {}
    for name, kind, how in (("23", 23, {}), ("32", 32, {}), ("0", 0, {}), ("no head", 23, {"bba": 0}), ("gone", 23, {"bec": 1}), ("dying", 23, {"x28": 1}), ("burnt", 23, {"x28": 2}), ("mown", 23, {"x28": 3}), ("street", 23, {"x6c": -2}), ("made up", 23, {"x6c": -3})):
        p = Play(9); m = p.m; z = m.add_zombie(kind, 2); [(p.flag if k[0] == "b" else m.put)(z + int(k[1:], 16), v) for k, v in how.items()]; out[name] = m.call(0x40BF60, ebx=p.b)
    return f"{out}", [k for k, v in out.items() if v] == ["23", "32"]
@case("board_life.md, end of a round", "zombies on the player's side past x 720 are taken off before the choice of plants", 1)
def b_walked():
    out = {}
    for name, x_, charmed, state in (("719", 719, 1, 0), ("721", 721, 1, 0), ("721, enemy", 721, 0, 0), ("721, dying", 721, 1, 1)): p = Play(9); m = p.m; z = m.add_zombie(0, 2); place(m, z, x_); p.flag(z + 0xB8, charmed); m.put(z + 0x28, state); m.call(0x411400, edi=p.b); out[name] = byte(m, z + 0xEC)
    return f"taken off: {out}", list(out.values()) == [0, 1, 0, 0]
@case("saved_level.md, when", "saved while playing, not in modes 42, 43, 50, 71, 72; once the picture fades the coins and mowers are counted instead", 1)
def b_save():
    out = {}; names = {address("SavedLevel_Save"): "saved", address("Board_CollectAndCount"): "counted", address("Survival_SaveRecord"): "record", address("Music_Pause"): "", address("File_MakeFolders"): "", address("SexyAppBase_ForgetLateTime"): "", address("AppData_GetFolder"): "", address("App_SavedLevelName"): "", address("String_Concat"): "", 0x69FD0A: ""}
    for mode, state, end in [(k, 3, -1) for k in (0, 1, 42, 43, 50, 60, 71, 72)] + [(0, 2, -1), (0, 4, -1), (0, 3, 5)]: p = Play(9); m = p.m; m.put(m.app + 0x918, mode); m.put(m.app + 0x91C, state); m.put(p.b + 0x5618, end); log = []; listen(m, log, names); m.call(0x40C110, p.b, seconds=5); out[mode, state, end] = "+".join(log) or "nothing"
    return f"(mode, state, fade): {out}", [k for k, v in out.items() if "saved" in v] == [(0, 3, -1), (1, 3, -1), (60, 3, -1)] and out[0, 3, 5] == "counted"

# Things lying about
def lying(p, kind, way=0, x=300, y=300): return p.m.call(0x40FF90, x, y, kind, way, ecx=p.b) & 0xFFFFFFFF
@case("objects_life.md A coin that was picked up", "a prize ends the level and money bursts out as listed: 8 one of type 3, 18 five of type 2, 22 five of type 3, level 50 three of type 3, vases 8 five and 18 two of type 2; modes 60 and 70 instead 20 one and 18 five, all presents there lead to the next round", 3)
def o_prizes():
    def go(kind, level=9, mode=0, rounds=0):
        p = Play(level, mode, rounds=rounds); m = p.m; c = lying(p, kind); got, over = [], []; m.replace(address("Coin_FanOut"), lambda w: (got.append((w.arg(1), w.arg(0))), w.ret(0, pops(address("Coin_FanOut"))))); m.replace(0x40F860, lambda w: (over.append(1), w.ret())); m.call(0x435DC0, ecx=c); return ("+".join(f"{n} of {k}" for n, k in got) or "none") + (", ends" if over else "")
    out = {}
    for k in range(7, 28): out[k] = go(k)
    more = {"level 4": go(9, 4), "level 24": go(11, 24), "level 50": go(21, 50), "level 50 later": go(18, 50, rounds=1), "mode 16": go(8, 1, 16), "last trophy": go(22, 1, 16), **{f"mode {m}, type {k}": go(k, 1, m) for m in (51, 60, 70) for k in (8, 18, 20, 24, 19, 17)}}
    return f"by type in level 9: {out}; {more}", out[8] == "1 of 3, ends" and out[20] == "none, ends" and out[18] == "5 of 2, ends" and out[22] == "5 of 3, ends" and more["level 50"] == more["level 50 later"] == "3 of 3, ends" and more["mode 51, type 8"] == "5 of 2, ends" and more["mode 51, type 18"] == "2 of 2, ends" and more["mode 60, type 20"] == more["mode 70, type 20"] == "1 of 3, ends" and more["mode 60, type 18"] == more["mode 70, type 18"] == "5 of 2, ends" and more["mode 60, type 24"] == more["mode 70, type 19"] == "none, ends"
@case("objects_life.md A coin that was picked up", "sun goes to 15, 0; money to 39, 558, with the shop open to 662, 546, in the garden or with the neighbour there to 442, 558; 25 to 27 to 35, 487 with a message, kept until it is gone; 16 into the hand", 3)
def o_goals():
    def go(kind, mode=0, shop=0, dave=0):
        p = Play(9, mode); m = p.m; c = lying(p, kind); own = m.alloc(0x300); m.write(own, m.read(m.u32(m.app), 0x300)); m.put(m.app, own); stub = m.alloc(16); m.replace(stub, lambda w: w.ret(shop, 4)); m.put(own + 0x124, stub); m.put(m.app + 0x964, dave); m.call(0x435DC0, ecx=c); m.put(m.app + 0x91C, 3); last = None; n = 0
        while n < 400 and not byte(m, c + 0x38): last = m.floats(c + 0x24, 2) if hasattr(m, "floats") else [m.f32(c + 0x24), m.f32(c + 0x28)]; m.call(0x434BD0, ecx=c); n += 1
        return tuple(round(v) for v in last), n, [k for k, o in ((25, 0x34C), (26, 0x350), (27, 0x364)) if m.i32(m.user + o)], p.advice if p.advice > 0 else 0
    out = {"sun": go(4), "money": go(1), "money, shop": go(2, shop=1), "money, garden": go(3, 43), "money, neighbour": go(1, dave=1), **{f"type {k}": go(k) for k in (25, 26, 27)}}
    p = Play(9); m = p.m; c = lying(p, 16); m.put(c + 0x68, 6); m.call(0x435DC0, ecx=c); hand = (p.held, m.i32(p.hand + 0x28)); near = lambda k, x, y: abs(out[k][0][0] - x) < 14 and abs(out[k][0][1] - y) < 14
    return f"(last place, updates, player's marks, message): {out}; type 16: hand {hand}", near("sun", 15, 0) and near("money", 39, 558) and near("money, shop", 662, 546) and near("money, garden", 442, 558) and near("money, neighbour", 442, 558) and all(near(f"type {k}", 35, 487) and out[f"type {k}"][2] == [k] for k in (25, 26, 27)) and hand == (2, 6)
@case("objects_life.md A coin that was picked up, 17 and 23", "with 32 plants in the first garden only a message; the first chocolate starts the player's number at 1,001, each later one adds one", 2)
def o_garden():
    out = {}
    for n in (0, 31, 32): p = Play(9, rounds=1); m = p.m; m.put(m.user + 0x37C, n); [m.put(m.user + 0x380 + 0x58 * i + 0xC, 0) for i in range(n)]; c = lying(p, 17); placed = []; m.replace(address("ZenGarden_PlacePot"), lambda w: (placed.append(1), w.ret(0, pops(address("ZenGarden_PlacePot"))))); m.call(0x435DC0, ecx=c); out[f"{n} plants"] = (len(placed), m.i32(p.b + 0x57D0))
    for n in (0, 999, 1000, 1001, 1005): p = Play(9, rounds=1); m = p.m; m.put(m.user + 0x254, n); m.messages.clear(); m.call(0x435DC0, ecx=lying(p, 23)); out[f"chocolate {n}"] = (m.i32(m.user + 0x254), m.i32(p.b + 0x57D4))
    return f"plants: (put in the garden, found in this level); chocolate by the number before: (number after, found): {out}", out["31 plants"] == (1, 1) and out["32 plants"] == (0, 0) and [out[f"chocolate {n}"][0] for n in (0, 999, 1000, 1001, 1005)] == [1001, 1001, 1001, 1002, 1006]
@case("objects_life.md A coin that was picked up, level 11", "the first money of types 1 and 2 shows a hint, once, only in the first adventure", 1)
def o_hint():
    out = {}
    for name, level, rounds, kinds in (("1", 11, 0, (1,)), ("2", 11, 0, (2, 1)), ("3", 11, 0, (3,)), ("level 12", 12, 0, (1,)), ("later", 11, 1, (1,))): p = Play(level, rounds=rounds); m = p.m; s = []; [(m.put(p.b + 0x5604, -1), m.call(0x435DC0, ecx=lying(p, k)), s.append(p.advice)) for k in kinds]; out[name] = s
    return f"message number: {out}", out == {"1": [2], "2": [2, -1], "3": [-1], "level 12": [-1], "later": [-1]}
@case("objects_life.md Lying", "things move and age in states 3 and 5 only, but in modes 71 and 72 also in others", 1)
def o_still():
    out = {}
    for mode in (0, 16, 71, 72):
        for state in (2, 3, 4, 5): p = Play(9); m = p.m; c = lying(p, 4, 0, 300, 100); m.put(m.app + 0x918, mode); m.put(m.app + 0x91C, state); y = m.u32(c + 0x28); [m.call(0x435290, eax=c) for _ in range(3)]; out[mode, state] = int(m.u32(c + 0x28) != y)
    return f"moves in (mode, state): {[k for k, v in out.items() if v]}", [k for k, v in out.items() if v and k[0] < 71] == [(0, 3), (0, 5), (16, 3), (16, 5)] and out[71, 2] and out[72, 4]
@case("pickups.md Coins, garden plants", "the kind of a garden plant goes by the scene, one of eight (roof six), any in the endless levels, modes 60 and 70 and other scenes", 3)
def o_kinds():
    out = {}
    for name, level, mode in (("day", 9, 0), ("night", 12, 0), ("pool", 22, 0), ("fog", 32, 0), ("roof", 42, 0), ("roof, night", 50, 0), ("mode 11", 1, 11), ("mode 60", 1, 60), ("mode 70", 1, 70)):
        p = Play(level, mode, rounds=1); m = p.m; s = set(); [s.add(m.i32(lying(p, 17, 7) + 0x70)) for _ in range(160)]; out[name] = sorted(s)
    return "; ".join(f"{k}: {len(v)} kinds {runs(v)}" for k, v in out.items()), [len(out[k]) for k in ("day", "night", "pool", "fog", "roof")] == [8, 8, 8, 8, 6] and all(len(out[k]) > 25 for k in ("roof, night", "mode 11", "mode 60", "mode 70"))
@case("pickups.md Ways of moving", "types 7 to 16 rest 30 higher; 21 and 22 start 100 higher and rest at y 400 at most; way 3 rests between y 80 and 521", 1)
def o_rest():
    p = Play(9); m = p.m; rest = lambda k, w, y: sorted({m.i32(lying(p, k, w, 300, y) + 0x48) for _ in range(25)}); out = {(k, w, y): (min(r), max(r)) for k, w, y in ((4, 3, 0), (4, 3, 300), (4, 3, 590), (2, 2, 300), (8, 3, 300), (15, 3, 300), (18, 3, 300), (21, 3, 300), (22, 3, 590), (22, 3, 480)) for r in [rest(k, w, y)]}
    return f"(type, way, y): lowest and highest y of rest {out}", out[4, 3, 0][0] == 80 and out[4, 3, 590] == (521, 521) and out[8, 3, 300][0] == out[4, 3, 300][0] - 30 and out[22, 3, 590] == (400, 400) and out[21, 3, 300][1] <= 265
@case("objects_life.md Shots, sound", "kinds 10, 12, 6 beside the one hit, 3 and 5 have one of their own; helmet 2 rings instead of the splat, 1, 3 and 4 besides it", 2)
def o_sound():
    p = Play(9); m = p.m; z = m.add_zombie(0, 2); s = m.alloc(0x100); m.write(s, m.read(z, 8)); p.flag(m.app + 0x9E5, 0); out = {}
    for kind in range(14):
        for helmet in range(6): m.put(s + 0x5C, kind); m.put(z + 0xC4, helmet); m.sounds.clear(); m.call(0x475D60, z, eax=s); out[kind, helmet] = tuple(m.sounds)
    rows = {k: [out[k, h] for h in range(6)] for k in range(14)}; plain = [k for k in range(14) if rows[k] == rows[0]]
    return f"kinds {plain} by helmet 0 to 5: {rows[0]}; others: { {k: v for k, v in rows.items() if k not in plain} }", {k: rows[k][0] for k in (3, 5, 10, 12)} == {3: (62,), 5: (62,), 10: (32,), 12: (43,)} and rows[0][0] == (1,) and rows[0][2] == (46,) and rows[0][1] == rows[0][3] == rows[0][4] == (58, 1)
@case("rules.md Achievements, last line", "0x5784 notes types 0, 5, 7, 18, 28, 40; 0x5785 32, 34, 39, 44; 0x5791 those that sleep by day, 0x5790 starts at 1 and is cleared by all others but 35; 48 counts as what it copies; 0x57a0 the most of 1 and 9 together", 2)
def r_notes():
    p = Play(9, rounds=1); m = p.m; out = {o: [] for o in (0x5784, 0x5785, 0x5790, 0x5791)}
    def put(kind, copy=-1):
        got = []; [p.flag(p.b + o, o == 0x5790) for o in out]; a = m.call(0x4105A0, p.b, 3, kind, copy, eax=2) & 0xFFFFFFFF; got = [o for o in out if byte(m, p.b + o) != (o == 0x5790)]; m.call(address("Plant_Remove"), a) if pops(address("Plant_Remove")) else m.write(a + 0x141, b"\1"); return got
    for k in range(48): [out[o].append(k) for o in put(k)]
    copies = {k: [hex(o) for o in put(48, k)] for k in (0, 8, 32)}; q = Play(9); [q.m.call(0x4105A0, q.b, c, k, -1, eax=2) for c, k in enumerate((1, 9, 1, 0, 9))]; most = q.m.i32(q.b + 0x57A0)
    return "; ".join(f"{o:#x}: {runs(v)}" for o, v in out.items()) + f"; as copies {copies}; two of 1 and two of 9: {most}", out[0x5784] == [0, 5, 7, 18, 28, 40] and out[0x5785] == [32, 34, 39, 44] and out[0x5791] == [8, 9, 10, 12, 13, 14, 15, 24, 31, 42] and out[0x5790] == [k for k in range(48) if k not in out[0x5791] and k != 35] and most == 4
@case("board_life.md Looks by typed words", "the tree's words before its height only say so, in play only; dancing changes at once the walk of types 0, 2 and 4 that are not held fast, dying or of the street", 2)
def b_words():
    out = {}
    def word(p, n): m = p.m; base = m.app + 0x9B0; [m.put(base + 4 * i, 0x1000 + i) for i in range(10)]; m.replace(0x52AE10, lambda w: w.ret(int(w.arg(0) == 0x1000 + n), 8)); m.put(p.b + 0x5604, 7); m.sounds.clear(); m.call(0x41EA90, edx=p.b, ecx=65); return [o for o in range(0x5779, 0x5780) if byte(m, p.b + o)]
    for tree in (99, 100, 499, 500, 999, 1000):
        for state in (3, 2): p = Play(9, state=state); p.m.put(p.m.user + 0x120, tree); out[tree, state] = {n: ("on" if on else "says so" if p.advice == -1 else "nothing") for n in (6, 7, 8) for on in [word(p, n)]}
    p = Play(9); m = p.m; m.put(m.user + 0x120, 1000); kinds = {}
    for name, kind, how in (*((str(k), k, None) for k in range(0, 8)), ("0 frozen", 0, (0xB4, 100)), ("0 dying", 0, (0x28, 1)), ("0 of the street", 0, (0x6C, -2))): q = Play(9); n = q.m; z = n.add_zombie(kind, 2); how and n.put(z + how[0], how[1]); hits = []; f = address("Zombie_ChooseWalkAnimation"); n.replace(f, lambda w: (hits.append(1), w.ret(0, pops(f)))); n.call(0x41E890, q.b, ebx=1); kinds[name] = len(hits)
    return f"(tree, state): {out}; new walk at once: {[k for k, v in kinds.items() if v]}", out[99, 3] == {6: "says so", 7: "says so", 8: "says so"} and out[1000, 3] == {6: "on", 7: "on", 8: "on"} and out[500, 3] == {6: "says so", 7: "on", 8: "on"} and out[100, 2] == {6: "nothing", 7: "nothing", 8: "on"} and [k for k, v in kinds.items() if v][:3] == ["0", "2", "4"]

# Drawing, with the calls that draw replaced by ones that are written down
class Canvas:
    """What a drawing function asks for: (name of the call, its numbers)."""
    def __init__(c, p, *drop):
        m = p.m; c.m, c.log, c.names = m, [], {}; c.g = g = m.alloc(0x100); m.put(g + 0x10, 1.0, 1.0); m.put(g + 0x28, 800, 600); m.put(g + 0x30, 255, 255, 255, 255); c.colour = (255,) * 4
        font = m.alloc(0x40); m.put(font, table(m, {k: (n, v) for k, n, v in ((1, 0, 12), (2, 0, 12), (3, 0, 20), (4, 0, 20), (5, 0, 20), (6, 0, 20), (7, 1, 100), (8, 1, 7), (10, 6, 0))})); m.replace(0x59E6C0, lambda w: (w.write(w.ecx, w.read(w.arg(0), 0x60)), w.ret(w.ecx, 4))); m.replace(0x59E8C0, lambda w: w.ret())
        for a in (0x72F1C8, 0x72EF94, 0x72F1D0): m.put(a, font)
        for name in drop: m.replace(address(name), lambda w, k=pops(address(name)): w.ret(0, k))
        def colour(w): c.colour = tuple(w.i32(w.arg(0) + 4 * i) for i in range(4)); w.ret(0, 4)
        m.replace(0x59EA70, colour)
    def picture(c, slot, name, w=40, h=40, columns=1, rows=1): m = c.m; a = m.alloc(0x80); m.put(a + 0x24, w, h, rows, columns); m.put(slot, a); c.names[a] = name; return a
    def watch(c, name, what, value=0): a = address(name); k = pops(a); c.m.replace(a, lambda w: (c.log.append((name.split("_")[-1], *what(w))), w.ret(value, k)))
def words(m, a): n, room = m.u32(a + 0x14), m.u32(a + 0x18); return m.read(a + 4 if room < 16 else m.u32(a + 4), n).decode("latin1")
@case("board_life.md Round the lawn, fade", "alpha 0 to 255 within the last 200 updates; black in the five levels, white elsewhere; in survival only after the last round", 2)
def d_fade():
    out = {}
    for name, level, mode, rounds in (("6", 6, 0, 0), ("9", 9, 0, 0), ("19", 19, 0, 0), ("29", 29, 0, 0), ("39", 39, 0, 0), ("49", 49, 0, 0), ("mode 16", 1, 16, 0), ("mode 1, round 2", 1, 1, 1), ("mode 1, over", 1, 1, 5)):
        p = Play(level, mode); c = Canvas(p); m = p.m; c.watch("Graphics_FillRect", lambda w: tuple(w.i32(w.esp + 4 + 4 * i) for i in range(4))); m.put(p.ch + 0x6C, rounds); s = []
        for left in (-1, 600, 200, 100, 0): c.log.clear(); m.put(p.b + 0x5618, left); m.call(0x41D720, eax=p.b, ebx=c.g); s.append(c.colour if c.log else None)
        out[name] = [v if v is None else (v[0], v[3]) for v in s]
    return f"(brightness, alpha) at -1, 600, 200, 100 and 0 left: {out}", out["6"] == out["mode 16"] == out["mode 1, over"] == [None, (255, 0), (255, 0), (255, 128), (255, 255)] and all(out[k][1:] == [(0, 0), (0, 0), (0, 128), (0, 255)] for k in ("9", "19", "29", "39", "49")) and out["mode 1, round 2"] == [None] * 5
@case("board.md Drawing", "the fixed layers; fog and storm where they belong; packets over the choice while plants are chosen; house front when lost, lower on roofs; ice per row", 3)
def d_layers():
    kinds = {8: "preview", 11: "ice", 12: "meter", 13: "fog", 14: "storm", 15: "packets", 16: "background", 17: "house", 18: "money", 21: "fade"}
    def go(level=9, mode=0, state=3, still=0, ice=0, advice=-1):
        p = Play(level, mode, state=state); m = p.m; got = []; m.put(p.b + 0x5760, still); m.put(p.b + 0x63C + 4 * 2, ice); m.put(p.b + 0x5604, advice); m.put(p.intro + 8, 0); k = pops(0x422480)
        def sort(w): a, z = w.arg(0), w.arg(1); [got.append((w.i32(q), w.i32(q + 4))) for q in range(a, z, 12)]; raise Stop
        m.replace(0x422480, sort)
        try: m.call(0x419D50, p.b, m.alloc(0x100))
        except Exception as e:
            if not got: raise
        return {kinds[a]: b for a, b in got if a in kinds and a != 8}
    out = {"level 9": go(), "fog, 32": go(32), "level 40": go(40), "mode 21": go(1, 21), "mode 47": go(1, 47), "mode 19": go(1, 19), "lost": go(state=4), "lost, 42": go(42, state=4), "chosen": go(6, state=2), "chosen, advice 62": go(6, state=2, advice=62), "stands still": go(still=5), "ice": go(ice=9)}
    base = {"background": 100000, "packets": 100001, "money": 600000, "meter": 700000, "fade": 900000}
    return f"{out}", out["level 9"] == base and out["fog, 32"] == {**base, "fog": 500000} and out["level 40"] == {**base, "storm": 500003} and out["mode 47"].get("storm") == 500003 and "fog" not in out["mode 47"] and out["lost"] == {**base, "house": 331002} and out["lost, 42"] == {**base, "house": 301004} and out["chosen"]["packets"] == out["stands still"]["packets"] == 800000 and out["ice"].get("ice") == 220002
class Stop(Exception): pass
@case("tutorial.md, a plant eaten", "levels 2 to 4 of the first adventure: a type 0 eaten in columns 5 to 8 with fewer than 15 plants gives a piece of advice, once a level", 2)
def l_eaten():
    out = {}
    def go(name, level=3, rounds=0, kind=0, column=5, others=0, twice=False):
        p = Play(level, rounds=rounds); m = p.m; [m.add_plant(k % 5, 2, 1) for k in range(others)]; s = []
        for _ in range(1 + twice): a = m.add_plant(column, 2, kind); z = m.add_zombie(0, 2); m.put(a + 0x40, 4); m.put(p.b + 0x5604, -1); m.call(0x5445F0, z, ecx=a); s.append((byte(m, a + 0x141), p.advice))
        out[name] = s
    [go(f"level {k}", k) for k in (1, 2, 3, 4, 5)]; go("later", rounds=1); go("type 1", kind=1); go("column 4", column=4); go("column 8", column=8); go("14 plants", others=13); go("15 plants", others=14); go("two", twice=True)
    said = [k for k, v in out.items() if v[0][1] == 57]
    return f"(gone, message number): {out}", said == ["level 2", "level 3", "level 4", "column 8", "14 plants", "two"] and all(g for v in out.values() for g, _ in v) and out["two"][1][1] == -1
@case("board_life.md Looks by typed words, heads", "a falling head drops the moustache (effect 94), the glasses (95, only from the four known faces) and sweets (96, not when mown)", 2)
def b_heads():
    faces = (0x72F21C, 0x72F40C, 0x72F644, 0x72EBEC); out = {}
    def go(name, on=(), state=0, face=0, track=1):
        p = Play(9); m = p.m; z = m.add_zombie(0, 2); place(m, z, 500); [p.flag(p.b + o) for o in on]; m.put(z + 0x28, state); [m.put(a, m.alloc(0x80)) for a in faces]; got = []; m.replace(address("App_AddParticles"), lambda w: (got.append(w.eax), w.ret(0, pops(address("App_AddParticles"))))); m.replace(address("Reanim_TrackPicture"), lambda w: w.ret(w.u32(faces[face]) if face < 4 else 0x1234, pops(address("Reanim_TrackPicture")))); m.replace(address("Reanim_HasTrack"), lambda w: w.ret(track, pops(address("Reanim_HasTrack")))); m.call(0x53E330, z and 0, eax=z); out[name] = [v for v in got if v in (94, 95, 96)]
    go("none"); go("moustache", (0x5779,)); go("moustache, no such track", (0x5779,), track=0); [go(f"glasses, face {k}", (0x577B,), face=k) for k in range(5)]; go("sweets", (0x577C,)); go("sweets, mown", (0x577C,), state=3); go("all", (0x5779, 0x577B, 0x577C))
    return f"effects 94 to 96: {out}", list(out.values()) == [[], [94], [], [95], [95], [95], [95], [], [96], [], [94, 95, 96]]
@case("board.md Drawing", "things are drawn in the order of their layers, not when out of sight (0x18), and the canvas is moved back after each", 2)
def d_order():
    names = {"Plant_Draw": "plant", "Zombie_Draw": "zombie", "Zombie_DrawShadow": "shadow", "Coin_Draw": "coin", "LawnMower_Draw": "mower", "GridItem_Draw": "item", "Board_DrawIce": "ice", "Zombie_DrawBungeeTarget": "target", "Board_DrawScenery": "ground", "Board_DrawFrontLayer": "", "Board_DrawMoney": "money", "Board_DrawTop": "top", "Board_DrawFadeOut": "fade", "Board_DrawPlantPreview": "", "ParticleSystem_Draw": "", "Reanim_DrawAll": "", "Projectile_Draw": "", "Projectile_DrawShadow": ""}; out = {}
    for seen in (1, 0):
        p = Play(9); m = p.m; log = []; g = m.alloc(0x100); listen(m, log, {address(k): v for k, v in names.items()}); a = m.add_plant(3, 2, 0); z = m.add_zombie(0, 2); place(m, z, 500); q = m.add_zombie(20, 1); c = lying(p, 4); m.put(p.b + 0x63C + 4 * 4, 100); G = grid(p, 1, 6, 2); m.put(G + 0x1C, 321000); [p.flag(t + 0x18, seen) for t in (a, z, q, c)]; m.call(0x419D50, p.b, g); out[seen] = log, (m.f32(g + 8), m.f32(g + 12))
    s = out[1][0]; return f"in sight {s}; out of sight {out[0][0]}; canvas afterwards {out[1][1]}", s.index("ground") < s.index("ice") < s.index("item") < s.index("plant") < len(s) - 1 - s[::-1].index("zombie") < s.index("money") < s.index("top") < s.index("fade") and all(t in s and t not in out[0][0] for t in ("plant", "zombie", "coin")) and out[1][1] == (0.0, 0.0)
@case("board_life.md Round the lawn, meter", "frame at 600, 575, filled from the right; counts out of 75 matches, 7, 2,000 and 1,000 sun, five brains, sun kept between 0 and that; else a flag for every full set of waves, up by 14 while 0x562c runs down", 3)
def d_meter():
    out = {}; bar_at = []
    def go(name, level=1, mode=0, meter=75, count=0, sun=0, now=0, rise=0):
        p = Play(level, mode, rounds=1); m = p.m; c = Canvas(p, "Text_DrawCentred"); c.picture(0x72EF18, "meter", 158, 52, 1, 2); flags = []; f = []; bar = []; c.picture(0x72F128, "flag", 60, 20, 3); m.put(p.b + 0x5628, meter); m.put(p.ch + 0x60, count); m.put(p.b + 0x5578, sun); m.put(p.b + 0x562C, rise); m.put(p.b + 0x5594, now)
        a, b, t, f_ = (address(n) for n in ("Graphics_DrawImageCelAt", "Graphics_DrawImagePartStretched", "Text_Translate", "Text_Format")); m.replace(address("Graphics_DrawImageCel"), lambda w: (bar_at.append((w.i32(w.esp + 8), w.i32(w.esp + 12))), w.ret(0, pops(address("Graphics_DrawImageCel"))))); m.replace(a, lambda w: (flags.append([w.i32(w.esp + 4 + 4 * i) for i in range(5)]), w.ret(0, pops(a)))); m.replace(b, lambda w: (bar.append([w.i32(w.esp + 4 + 4 * i) for i in range(4)]), w.ret(0, pops(b))))
        m.replace(f_, lambda w: (f.append([w.i32(w.esp + 4 + 4 * i) for i in range(5)]), m.write(w.arg(0), b"\0" * 28), w.put(w.arg(0) + 0x18, 15), w.ret(w.arg(0)))); m.call(0x41A9C0, p.b, c.g, seconds=20); out[name] = [v[2:4] for v in f if 0 <= v[3] <= 2000] or [v[1:4] for v in flags]
    go("level 9, wave 10", 9, now=10, rise=50); go("mode 20", 1, 20, count=12); go("mode 49", 1, 49, count=3); go("mode 18", 1, 18, sun=2500); go("mode 18, 1", 1, 18, sun=1); go("mode 23", 1, 23, sun=-1); go("mode 61", 1, 61, count=2); go("level 9, wave 20", 9, now=20, rise=100)
    return f"(done, goal) or (x, y, part) of poles, flags and mark: {out}; frame at {bar_at[0]}", bar_at[0] == (600, 575) and [out[k] for k in ("mode 20", "mode 49", "mode 18", "mode 18, 1", "mode 23", "mode 61")] == [[[12, 75]], [[3, 7]], [[2000, 2000]], [[1, 2000]], [[0, 1000]], [[2, 5]]] and [v[1] for v in out["level 9, wave 10"] if v[2] == 2] == [565, 572, 572] and [v[1] for v in out["level 9, wave 20"] if v[2] == 2] == [558, 572, 572]
@case("objects_life.md, drawing", "a packet on the lawn blinks in its last 300: half of every 60 updates at alpha 192; in the hand 128, else full", 1)
def d_packet():
    out = {}
    for lain, taken in ((0, 0), (451, 0), (480, 0), (509, 0), (510, 0), (539, 0), (540, 0), (570, 0), (100, 1)):
        p = Play(9); m = p.m; c = Canvas(p); a = lying(p, 16, 7); m.put(a + 0x54, lain); p.flag(a + 0x50, taken); got = []; f = address("SeedPacket_Draw"); m.replace(f, lambda w: (got.append([w.i32(w.esp + 4 + 4 * i) for i in range(10)]), w.ret(0, pops(f)))); [m.replace(address(n), lambda w, k=pops(address(n)): w.ret(w.ecx, k)) for n in ("Graphics_SetColorizeImages",)]; m.call(0x435560, c.g, ebx=a, seconds=10); out[lain, taken] = [v for g in got for v in g if v in (255, 192, 128)]
    return f"(lain, taken): alpha {out}", [v[0] for v in out.values()] == [255, 255, 192, 192, 255, 255, 192, 255, 128]
@case("objects_life.md Fixed items, crater", "half filled below 9,000 (another cell or picture), fades from 25 on; pictures of its own by night, on water and on the roof, there one more from column 5 on; on water it rocks", 2)
def d_crater():
    pics = {0x72F894: "lawn", 0x72F1F8: "water, night", 0x72F578: "water", 0x72F3EC: "roof left", 0x72F888: "roof right", 0x72EBFC: "half filled"}; out = {}
    for name, level, column, row, left in (("day", 9, 4, 2, 18000), ("day", 9, 4, 2, 8999), ("day", 9, 4, 2, 12), ("night", 12, 4, 1, 18000), ("night", 12, 4, 1, 8999), ("pool", 22, 4, 2, 18000), ("pool", 22, 4, 2, 8999), ("pool, land", 22, 4, 0, 18000), ("fog", 32, 4, 2, 9000), ("roof", 42, 4, 2, 9000), ("roof", 42, 5, 2, 9000), ("roof", 42, 5, 2, 8999)):
        p = Play(level); m = p.m; c = Canvas(p); [c.picture(a, n) for a, n in pics.items()]; g = grid(p, 2, column, row); m.put(g + 0x18, left); got = []; f = address("Image_DrawCellPlain"); m.replace(f, lambda w: (got.append((next((c.names[v] for v in (w.edi, w.esi, w.eax, w.ebx) if v in c.names), "?"), [w.i32(w.esp + 4 + 4 * i) for i in range(4)][2:])), w.ret(0, pops(f)))); [m.replace(address(n), lambda w, k=pops(address(n)): w.ret(w.ecx, k)) for n in ("Graphics_SetColorizeImages",)]; m.call(0x452450, g, c.g, seconds=10); out[name, column, left] = (got[0][0], c.colour[3])
    return f"(where, column, time left): (picture, alpha) {out}", out["day", 4, 18000] == ("lawn", 255) and out["day", 4, 8999] == ("half filled", 255) and out["day", 4, 12][1] in (122, 123) and out["night", 4, 18000][0] == "lawn" and out["pool", 4, 18000][0] == "water" and out["pool, land", 4, 18000][0] == "lawn" and out["fog", 4, 9000][0] == "water, night" and out["roof", 4, 9000][0] == "roof left" and out["roof", 5, 9000][0] == "roof right"
@case("board_small_parts.md Match three", "a run is taken from its first square to the last of the same type, across and down, empty squares of the copy ending it; the next plant above falls into a gap, never into a hole; the message about no move goes when things move", 2)
def m_runs():
    def field(plants):
        p = Play(1, 20); m = p.m; [m.write(a + 0x141, b"\1") for a in m.plants()]; f = m.alloc(4 * 60); m.put(f, *[-1] * 54); [(m.add_plant(c, r, k), m.put(f + 4 * (6 * c + r), k)) for c, r, k in plants]; return p, f
    left = lambda p: sorted((p.m.i32(a + 0x28), p.m.i32(a + 0x1C), p.m.i32(a + 0x24)) for a in p.m.plants() if not byte(p.m, a + 0x141)); out = {}
    row = [(c, 2, 0) for c in (1, 2, 3, 4)] + [(5, 2, 1), (0, 2, 0), (7, 2, 0)]; p, f = field(row); p.m.call(0x4245D0, p.ch, 2, ecx=1, eax=f); out["across"] = left(p)
    col = [(3, r, 0) for r in (1, 2, 3)] + [(3, 4, 1), (3, 0, 0), (4, 2, 0)]; p, f = field(col); p.m.call(0x4246E0, p.ch, f, esi=3, eax=1); out["down"] = left(p)
    p, f = field([(3, r, 0) for r in range(5)]); p.m.call(0x4246E0, p.ch, f, esi=3, eax=3); out["down to the edge"] = left(p)
    p, f = field([(8, 2, 0), (7, 2, 0)]); p.m.call(0x4245D0, p.ch, 2, ecx=7, eax=f); out["across to the edge"] = left(p)
    for name, hole in (("falls", 0), ("hole", 1)): p, f = field([(3, 0, 7), (3, 1, 0)]); p.flag(p.ch + 0x14 + 6 * 3 + 4, hole); p.m.put(p.b + 0x5604, 59); p.m.call(0x4247E0, p.ch, 3, 4, f); out[name] = (left(p), p.advice, p.m.i32(p.ch + 0x54), p.m.i32(f + 4 * 22), p.m.i32(f + 4 * 19))
    return f"left (column, row, type), then message, state, copy below and above: {out}", out["across"] == [(0, 2, 0), (5, 2, 1), (7, 2, 0)] and out["down"] == [(3, 0, 0), (3, 4, 1), (4, 2, 0)] and out["down to the edge"] == [(3, 0, 0), (3, 1, 0), (3, 2, 0)] and out["across to the edge"] == [] and out["falls"] == ([(3, 0, 7), (3, 4, 0)], -1, 2, 0, -1) and out["hole"][:2] == ([(3, 0, 7), (3, 1, 0)], 59)
@case("board_small_parts.md Vases, talk", "between rounds a click or key brings the next line, only while he is there with a line and the pause runs; lines 2702 and 2801 place the new vases", 1)
def m_talk():
    out = {}
    for name, level, mode, pause, there, line, more in (("2702", 1, 60, 50, 1, 2702, 1), ("2801", 35, 0, 50, 1, 2801, 1), ("2700", 1, 60, 50, 1, 2700, 1), ("last line", 1, 60, 50, 1, 2702, 0), ("no pause", 1, 60, 0, 1, 2702, 1), ("he is gone", 1, 60, 50, 0, 2702, 1), ("no line", 1, 60, 50, 1, -1, 1), ("level 9", 9, 0, 50, 1, 2702, 1), ("mode 61", 1, 61, 50, 1, 2702, 1)):
        p = Play(level, mode); m = p.m; log = []; f = address("CrazyDave_NextLine"); m.replace(f, lambda w: (log.append("next"), w.ret(more, pops(f)))); listen(m, log, {address("Challenge_PlaceVases"): "vases"}); m.put(p.b + 0x561C, pause); m.put(m.app + 0x964, there); m.put(m.app + 0x970, line); m.replace(0x459B80, lambda w: w.ret()); m.call(0x425950, eax=p.ch, seconds=10); out[name] = "+".join(log) or "nothing"
    return f"{out}", out["2702"] == out["2801"] == "next+vases" and out["2700"] == out["last line"] == "next" and [k for k, v in out.items() if v == "nothing"] == ["no pause", "he is gone", "no line", "level 9", "mode 61"]
@case("pickups.md Lawnmowers", "a zombie of the row starts it, not type 20, 25 or one without a head; running it hits those without a head too, and 20 while it is down (states 6 and 7); the kind for water takes its zombie away at once, the others mow it down; both may leave something", 2)
def p_mower():
    out = {}
    def go(name, kind=0, state=1, mower=0, x=10, head=1, row=2, end=0):
        p = Play(9, begin=True); m = p.m; w = next(a for a in m.records(0x118, 0x48, 0x30) if m.i32(a + 0x14) == 2); z = m.add_zombie(kind, row); m.put(z + 0x1C, row); place(m, z, x); p.flag(z + 0xBA, head); m.put(z + 0x28, end); log = []; listen(m, log, {address("Zombie_MowDown"): "mown", address("Zombie_Remove"): "taken", address("Zombie_DropLoot"): "leaves", address("Reanim_PlayTrack"): "", address("Reanim_SetTrackRange"): "", address("LawnMower_UpdatePool"): ""})
        m.put(w + 0x2C, state); m.put(w + 0x34, mower); m.put(w + 8, 0.0); m.call(0x45E8F0, w); out[name] = ("+".join(log) or "nothing", m.i32(w + 0x2C), m.i32(w + 0x20))
    go("0"); go("other row", row=1); go("20", 20, end=6); go("20 above, running", 20, state=2, end=5); go("25", 25); go("no head", head=0); go("no head, running", head=0, state=2); go("20, running", 20, state=2, end=6); go("in state 3", end=3, state=2); go("water", mower=1); go("water, running", mower=1, state=2)
    return f"(what happens, state, slow for): {out}", out["0"][:2] == ("mown", 2) and all(out[k][:2] == ("nothing", 1) for k in ("other row", "20", "25", "no head")) and out["no head, running"][0] == out["20, running"][0] == "mown" and out["in state 3"][0] == out["20 above, running"][0] == "nothing" and out["water"][0] == out["water, running"][0] == "taken+leaves"
@case("objects_life.md Fixed items, vase", "lit up it shows what is in it: a packet, a zombie or so many suns; the front is then drawn at alpha 255 down to 58; a brighter copy on top while the pointer is on it", 2)
def d_vase():
    out = {}
    for name, what, light, over in (("dark", 1, 0, 0), ("packet", 1, 50, 0), ("zombie", 2, 50, 0), ("three suns", 3, 50, 0), ("half", 1, 25, 0), ("pointer", 1, 0, 1)):
        p = Play(35); m = p.m; c = Canvas(p); c.picture(0x72F810, "vase", 80, 100, 3, 2); c.picture(0x72EDB0, "shadow"); g = grid(p, 7, 5, 2); m.put(g + 0xC, 3); m.put(g + 0x44, what); m.put(g + 0x3C, 0); m.put(g + 0x40, 0); m.put(g + 0x50, 3); m.put(g + 0x4C, light); p.flag(g + 0x48, over); log = []; listen(m, log, {address("SeedPacket_Draw"): "packet", address("AlmanacCard_DrawZombieCached"): "zombie", address("Reanim_DrawAll"): "sun", address("Image_DrawCellScaledCentre"): "", address("Reanim_LoadAndInitialise"): "", address("Reanim_Free"): "", address("Graphics_SetColorizeImages"): "", address("Graphics_SetDrawMode"): ""}); f = address("Graphics_DrawImageCelAt"); m.replace(f, lambda w: (log.append(f"vase {c.colour[3]}"), w.ret(0, pops(f)))); m.call(0x4526D0, g, c.g, seconds=10); out[name] = log
    return f"{out}", out["dark"] == ["vase 255"] and out["packet"] == ["vase 255", "packet", "vase 58"] and out["zombie"] == ["vase 255", "zombie", "vase 58"] and out["three suns"].count("sun") == 3 and len(out["pointer"]) == 2
def pictures(p, slots, *still):
    """Every picture asked for in the slots given: (name, x, y, width drawn if only a part)."""
    m = p.m; c = Canvas(p); c.got = []; [c.picture(a, n, w, h) for a, n, w, h in slots]
    whole, part = address("Graphics_DrawImage"), address("Graphics_DrawImagePart"); m.replace(whole, lambda w: (c.got.append((c.names.get(w.arg(0), "?"), w.i32(w.esp + 8), w.i32(w.esp + 12))), w.ret(0, pops(whole)))); m.replace(part, lambda w: (c.got.append((c.names.get(w.arg(0), "?"), w.i32(w.esp + 8), w.i32(w.esp + 12), "width", w.i32(w.arg(3) + 8))), w.ret(0, pops(part))))
    listen(m, [], {address(n): "" for n in ("Graphics_SetColorizeImages", *still)}); return c
def begin(p):
    """0x556c after the first part of the intro's start, up to its question for the night."""
    m = p.m; w, b, nothing = m.alloc(0x200), m.alloc(0x200), table(m, {8: (1, 0), 41: (1, 0)}); m.put(m.app + 0x874, w); m.put(w, nothing); m.put(w + 0xB4, b); m.put(p.mouse, nothing); m.u32(p.b + 0x160) or m.put(p.b + 0x160, m.alloc(0x200)); m.replace(address("Image_GetHeight"), lambda x: x.ret(87)); hit = []
    def night(x): hit.append(1); raise Stop
    m.put(p.b + 0x556C, -1); m.replace(address("Board_IsPlainNight"), night)
    try: m.call(address("Intro_Start"), p.intro, seconds=20)
    except Exception:
        if not hit: raise
    m.replace(address("Board_IsPlainNight"), lambda x: x.ret(0)); return m.i32(p.b + 0x556C)
@case("board_life.md Round the lawn, ground", "the grass is rolled out in levels 1, 2 and 4 of the first adventure; level 3 and mode 38 have three rows of it from the start, all others the picture of the scene", 2)
def d_ground():
    slots = [(0x72ED8C, "bare", 1400, 600), (0x72F5DC, "one row", 770, 120), (0x72EC9C, "three rows", 770, 360), (0x72F3FC, "day", 1400, 600), (0x72F874, "night", 1400, 600)]; out = {}
    for name, level, mode, rounds in (("1", 1, 0, 0), ("2", 2, 0, 0), ("3", 3, 0, 0), ("4", 4, 0, 0), ("5", 5, 0, 0), ("2 later", 2, 0, 1), ("mode 38", 1, 38, 0), ("12", 12, 0, 0)):
        p = Play(level, mode, rounds=rounds); m = p.m; first = begin(p); c = pictures(p, slots, "Challenge_DrawBackdrop", "Board_DrawDoorway", "PoolEffect_Draw"); s = []
        for v in (0, 500, 1000): c.got.clear(); m.put(p.b + 0x556C, v); m.put(p.b + 0x559C, -1); m.call(0x419720, c.g, ebx=p.b, seconds=10); s.append([g[0] + (f" {g[4]}" if len(g) > 3 else "") for g in c.got])
        out[name] = first, s
    return f"level: 0x556c at the start of the intro, pictures at 0, 500 and 1,000 of it: {out}", [k for k, v in out.items() if v[0] == 0] == ["1", "2", "4"] and {v[0] for v in out.values()} == {0, 1000} and out["mode 38"][1] == out["3"][1] == out["2"][1] and out["5"][1] == [["day"]] * 3
@case("board_life.md Round the lawn, top", "while the level stands still all is veiled in light grey (200, alpha 210) and the hand is not drawn; meter and name only in play, at the tree always", 2)
def d_top():
    names = {address(n): t for n, t in (("Board_DrawModeButton", "fog"), ("Board_DrawProgressMeter", "meter"), ("Board_DrawLevelName", "name"), ("Button_Draw", "button"), ("Intro_DrawGardenButton", ""), ("Intro_DrawPresents", ""), ("CrazyDave_DrawTalk", "neighbour"), ("Message_Draw", "message"), ("Board_DrawBackground", "hand"), ("ToolTip_Draw", "tip"), ("Board_DrawDebugText", ""), ("Board_DrawTestFrames", ""), ("Board_ShowsVaseNext", ""))}; out = {}
    for name, level, mode, state, still in (("play", 9, 0, 3, 0), ("still", 9, 0, 3, 5), ("choice", 9, 0, 2, 0), ("lost", 9, 0, 4, 0), ("fog", 32, 0, 3, 0), ("level 40", 40, 0, 3, 0), ("mode 31", 1, 31, 3, 0), ("tree", 9, 50, 2, 0), ("garden", 9, 43, 3, 0)):
        p = Play(level); m = p.m; m.put(m.app + 0x918, mode); m.put(m.app + 0x91C, state); c = Canvas(p); log = []; listen(m, log, names); f = address("Graphics_FillRect"); m.replace(f, lambda w: (log.append(f"veil {c.colour}"), w.ret(0, pops(f)))); button(p, 0x164); m.put(p.b + 0x5760, still); p.flag(p.hand + 0x18, 1); m.call(0x41E300, c.g, edi=p.b, seconds=10); out[name] = log
    return f"{out}", "veil (200, 200, 200, 210)" in out["still"] and "hand" not in out["still"] and "hand" in out["play"] and "name" in out["play"] and not {"meter", "name"} & {*out["choice"], *out["lost"]} and "name" in out["tree"] and "button" in out["mode 31"] and "button" not in out["play"]
@case("board_small_parts.md Mode 20 and 24, holes", "a picture for every hole; in mode 24 the turning mark at the corner between the four, a turn in 1,000 updates, not over things lying about", 2)
def d_holes():
    out = {}
    for name, mode, col, thing, tick in (("20", 20, 2, 0, 0), ("24", 24, 2, 0, 0), ("24, a quarter later", 24, 2, 0, 250), ("24, none", 24, -1, 0, 0), ("24, coin", 24, 2, 3, 0)):
        p = Play(1, mode); m = p.m; ch = m.u32(p.b + 0x178); c = Canvas(p); c.picture(0x72F710, "mark", 80, 80); c.picture(0x72F894, "hole"); log = []; hole, hit, turn, mark = map(address, ("Graphics_DrawImageCelAt", "Board_HitTest", "Matrix_FromScaleAngle", "Image_DrawTransformed"))
        for i in range(54): p.flag(ch + 0x14 + i, 0)
        [p.flag(ch + 0x14 + x * 6 + y, 1) for x, y in ((0, 0), (3, 2), (8, 4))]; m.put(ch + 0xA8, col); m.put(ch + 0xAC, 1); m.put(p.b + 0x5580, tick)
        m.replace(hole, lambda w: (log.append("hole"), w.ret(0, pops(hole)))); m.replace(turn, lambda w: (log.append(("angle", round(w.f32(w.esp + 4), 2), round(w.f32(w.esp + 8), 2), round(w.f32(w.esp + 12), 2))), w.ret(0, pops(turn)))); m.replace(mark, lambda w: (log.append("mark"), w.ret(0, pops(mark))))
        def test(w): m.put(w.arg(3) + 4, thing); w.ret(1, pops(hit))
        m.replace(hit, test); m.call(0x428B30, ch, c.g, seconds=10); out[name] = log
    return f"{out}", all(v.count("hole") == 3 for v in out.values()) and [k for k, v in out.items() if "mark" in v] == ["24", "24, a quarter later"]
@case("board_life.md Round the lawn, name", "its right edge is at 780, with a meter at 593; it counts flags in modes 1, 15 and 31, the streak in 60 and 70 (one more in the pause between rounds), nothing while there are none", 2)
def d_name():
    out = {}
    for name, mode, meter, done, streak, pause in (("level", 0, 0, 0, 0, 0), ("level, meter", 0, 1, 0, 0, 0), ("1, none", 1, 0, 0, 0, 0), ("1, 3", 1, 1, 3, 0, 0), ("15, 3", 15, 1, 3, 0, 0), ("31, 3", 31, 1, 3, 0, 0), ("20", 20, 1, 3, 4, 0), ("60, none", 60, 1, 0, 0, 0), ("60, pause", 60, 1, 0, 0, 100), ("60, 4", 60, 1, 0, 4, 0), ("70, 4", 70, 1, 0, 4, 0), ("61", 61, 1, 3, 4, 0)):
        p = Play(9); m = p.m; c = Canvas(p); font = m.alloc(0x80); at_, log = [], []; m.put(0x72EF94, font); m.put(font, table(m, {7: (1, 100), 10: (6, lambda w: at_.append((w.arg(1) + 100, w.arg(2))) or 0)}))
        for f, t in (("Text_FormatCount", "flags"), ("Text_ReplaceNumber", "streak")): m.u.hook_add(4, lambda uc, a, n, u, t=t: log.append(t), begin=address(f), end=address(f))
        m.put(m.app + 0x918, mode); m.put(p.b + 0x561C, pause); m.put(m.u32(p.b + 0x178) + 0x6C, streak); m.replace(address("Board_FlagsDone"), lambda w: w.ret(done)); m.replace(address("Board_HasMeter"), lambda w: w.ret(meter)); m.call(0x41B3C0, p.b, c.g, seconds=10); out[name] = at_[0][0], "".join(log[:1])
    return f"(right edge, what is counted): {out}", {k: v[1] for k, v in out.items() if v[1]} == {"1, 3": "flags", "15, 3": "flags", "31, 3": "flags", "60, pause": "streak", "60, 4": "streak", "70, 4": "streak"} and all(v[0] == (780 if k in ("level", "1, none") else 593) for k, v in out.items())
@case("objects_life.md Shots, shadow", "none under kind 4; kind 11 three times as wide, 2, 3, 5, 10 and 12 1.6, 6 1.4, 1 1.3; a lobbed one's grows smaller with its height, 200 in 200 + height; 30 lower for a shot from raised ground over flat, 30 higher the other way", 2)
def d_shadow():
    p = Play(9); m = p.m; c = Canvas(p); c.picture(0x72F824, "shadow", 48, 30); f = address("Image_DrawCellScaled"); s = m.alloc(0x100)
    def go(kind, started=0, here=0, lobbed=0, high=50.0):
        got = []; m.replace(f, lambda w: (got.append((round(w.f32(w.esp + 8), 1), round(w.f32(w.esp + 12), 1), round(w.f32(w.esp + 24), 2))), w.ret(0, pops(f)))); m.put(s, m.app, p.b, 200, 230); m.put(s + 0x1C, 1); m.put(s + 0x30, 200.0, 230.0, -high); m.put(s + 0x4C, 300.0); m.put(s + 0x58, lobbed, kind); p.flag(s + 0x70, started); m.put(p.b + 0x180, *[4 if here else 1] * 54); m.call(0x476900, c.g, eax=s, seconds=10); return got[0] if got else None
    kinds = {k: go(k) for k in range(14)}; ground = {(a, b): go(0, a, b)[1] for a in (0, 1) for b in (0, 1)}; high = {h: go(0, lobbed=1, high=h)[2] for h in (0.0, 50.0, 200.0)}
    return f"kind: x beside, y, size {kinds}; (from raised, over raised): y {ground}; lobbed, height: size {high}", kinds[4] is None and {k: v[2] for k, v in kinds.items() if v} == {0: 1, 1: 1.3, 2: 1.6, 3: 1.6, 5: 1.6, 6: 1.4, 7: 1, 8: 1, 9: 1, 10: 1.6, 11: 3, 12: 1.6, 13: 1} and ground[1, 0] - ground[0, 0] == 30 == ground[0, 0] - ground[0, 1] and ground[1, 1] == ground[0, 0] and high == {0.0: 1, 50.0: 0.8, 200.0: 0.5}
@case("objects_life.md Fixed items, snail", "of its trail only every second place is drawn, from alpha 60 for the newest down to 16; it lights up under the pointer", 2)
def d_snail():
    p = Play(9); m = p.m; c = Canvas(p); s = m.alloc(0x200); out = {}; a = m.alloc(0x100); e = m.u32(m.u32(m.u32(m.app + 0x940) + 8)); keep = m.read(e, 0xA0); f, tint, on = address("Reanim_DrawAll"), address("Graphics_SetColorizeImages"), []
    for name, n, over in (("no trail", 0, 0), ("one", 1, 0), ("two", 2, 0), ("twelve", 12, 0), ("pointer", 0, 1)):
        log = []; m.write(e, keep); p.flag(e + 0x7C, 0); m.put(s, m.app, p.b, 10); m.put(s + 0x34, 0); m.put(s + 0xE4, n); p.flag(s + 0x48, over); m.put(s + 0x24, 100.0, 100.0)
        for i in range(12): m.put(s + 0x54 + 12 * i, 100.0 - i, 100.0, 0.0)
        on[:] = [0]; m.replace(tint, lambda w: (on.append(w.arg(0) & 255), w.ret(0, pops(tint)))); m.replace(f, lambda w: (log.append("bright" if m.read(e + 0x7C, 1)[0] else c.colour[3] if on[-1] else "plain"), w.ret(0, pops(f)))); m.call(0x452280, s, eax=c.g, seconds=10); out[name] = log
    return f"alpha of what is drawn, itself last: {out}", len(out["twelve"]) == 7 and out["no trail"] == out["one"] == ["plain"] and out["pointer"] == ["bright"] and out["two"] == [60, "plain"] and out["twelve"][0] == 16
@case("objects_life.md Fixed items, grave", "drawn only once it has begun to rise; the more it has risen the more of the stone shows; a type 11 at work (state 9) takes the stone down, 10 to 40 pixels over 400, the earth before it stays", 2)
def d_grave():
    p = Play(9); m = p.m; c = Canvas(p); c.picture(0x72EC24, "stone", 86, 91, 5, 5); out = {}; seen = []; names = ("Graphics_DrawImagePart", "Graphics_DrawImage", "Graphics_DrawImageCel")
    for n in names: f = address(n); m.replace(f, lambda w, f=f: (seen.append([w.i32(w.esp + 8), w.i32(w.esp + 12), *[w.i32(w.arg(3) + 4 * i) for i in range(4)]]), w.ret(0, pops(f))))
    g = grid(p, 1, 6, 2)
    for name, up, left in (("0", 0, None), ("30", 30, None), ("100", 100, None), ("dug, 400 left", 100, 400), ("200 left", 100, 200), ("0 left", 100, 0)):
        seen.clear(); m.put(g + 0x18, up)
        if left is not None: q = m.add_plant(6, 2, 11); m.put(q + 0x3C, 9); m.put(q + 0x54, left)
        m.call(0x451F90, g, c.g, seconds=10); out[name] = [list(s) for s in seen]
    return f"(x, y, then the part of the picture: x, y, width, height), stone and earth: {out}", out["0"] == [] and [out[k][0][5] for k in out if out[k]] == [-14, 80, 70, 55, 40] and all(out[k][1] == out["100"][1] for k in out if "left" in k)
def run(i):
    start = time.time()
    try: text, good = CASES[i][3](); return i, text, ("read again" if CASES[i][4] else "agrees") if good else "DIFFERS", time.time() - start
    except Exception as e: import traceback; return i, f"not run: {type(e).__name__} {str(e)[:260]} at line {[t.lineno for t in traceback.extract_tb(e.__traceback__) if 'ways_board' in t.filename]}", "?", time.time() - start

if __name__ == "__main__":
    wanted = [i for i, c in enumerate(CASES) if not sys.argv[1:] or any(a in c[3].__name__ for a in sys.argv[1:] if a != "--time")] or list(range(len(CASES)))
    with ProcessPoolExecutor(4) as pool: done = {r[0]: r for r in pool.map(run, sorted(wanted, key=lambda i: -CASES[i][2]))}
    for i in wanted: note, text, _, f, _ = CASES[i]; _, got, verdict, took = done[i]; print(f"{note}: {text} | {got} | {verdict}" + (f" [{f.__name__} {took:.1f} s]" if "--time" in sys.argv else ""))
    print(f"{len(wanted)} cases, " + ", ".join(f"{sum(done[i][2] == v for i in wanted)} {w}" for v, w in (("agrees", "agree"), ("read again", "read again"), ("DIFFERS", "differ"))))
