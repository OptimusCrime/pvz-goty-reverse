#!/usr/bin/env python3
"""Audit of claims in the notes that had only been read: each one is stated with the result the note leads one to expect, then run in the emulator.

  python tools/audit_levels.py [part of a note's name or claim]
One line per claim: note, claim, what was measured, "agrees" or "DIFFERS" with what the note says. Notes: levels, board, pickups, modes, puzzles, planting, plant choice, garden, shop, files.
"""
import struct, sys
from collections import Counter
from concurrent.futures import ProcessPoolExecutor
from more_rules import floats, items, make, runs
from zombie_rules import byte, place, x

def box(m, f, **regs): a = m.alloc(16); m.call(f, edi=a, **regs); return [m.i32(a + 4 * i) for i in range(4)]
def gone(m, *lists): [m.write(a + o, b"\1") for l, o in lists for a in l]
def clear(m): gone(m, (m.zombies(), 0xEC), (m.plants(), 0x141), (m.records(0x134, 0xEC, 0x20), 0x20), (m.coins(), 0x38))
def item(m, kind, col, row, state=0): g = m.call(0x421DC0, esi=m.board + 0x134) & 0xFFFFFFFF; m.put(g + 8, kind, state, col, row); return g
def coins_made(m): made = []; m.replace(0x40FF90, lambda w: (made.append((w.arg(2), w.arg(0), w.arg(1))), w.ret(m.spare, 16))); m.spare = m.alloc(0xD8); return made
def weighted(m):
    """The list handed to the weighted draw (0x51F840); the draw itself goes on with the first entry."""
    seen = []; m.replace(0x51F840, lambda w: (seen.append({w.i32(w.arg(0) + 8 * i): w.i32(w.arg(0) + 8 * i + 4) for i in range(w.edi)}), w.ret(w.arg(0)))); return seen
def yes(v): return v & 0xFF != 0

# levels.md
def no_sun():
    m = make(6); made = coins_made(m); none = []
    for mode in range(73): m.put(m.app + 0x918, mode); made.clear(); m.put(m.board + 0x5550, 1); m.call(0x416F60, esi=m.board); made or none.append(mode)
    m.put(m.app + 0x918, 0); levels = []
    for n in (*range(1, 11), *range(21, 31), *range(41, 50)): m.put(m.user + 0x50, n); m.put(m.board + 0x5568, n); made.clear(); m.put(m.board + 0x5550, 1); m.call(0x416F60, esi=m.board); made or levels.append(n)
    return f"modes {runs(none)}; levels {runs(levels)}"
def fog_back():
    m = make(33); out = []; at = m.board + 0x4E0 + 4 * 7 * 8
    for plant in (0, 1):
        if plant: m.add_plant(7, 0, 25)
        for n in (0, 1, 1999, 2000, 4000): m.put(m.board + 0x5E8, 0, n); m.put(at, 100); m.call(0x41DE90, m.board); out.append(m.i32(at) - 100)
    return out
def fog_blown(level):
    m = make(level); m.begin(); p = m.add_plant(1, 1, 27); start = far = 0; half = began = None
    for n in range(1, 4500):
        m.step(); start = max(start, m.i32(m.board + 0x5EC)); began = began or (n if start > 3000 else None); f = m.f32(m.board + 0x5E8)
        if f > far: far, half = f, None
        elif half is None and f <= far / 2: half = n - began
    return f"counter {round(start, -2)}, {far:.0f} pixels, half way back after {round(half, -2) if half else None}"
def fog_columns():
    m = make(33); out = {}
    for n in range(31, 41): m.put(m.board + 0x5568, n); out.setdefault(m.call(0x41FD70, ecx=m.board), []).append(n)
    m.put(m.app + 0x918, 41); a = m.call(0x41FD70, ecx=m.board); m.put(m.app + 0x918, 4); return f"{ {k: runs(v) for k, v in out.items()} }, mode 41 {a}, mode 4 {m.call(0x41FD70, ecx=m.board)}"
def fog_round():
    out = []
    for mode in range(1, 16):
        m = make(1, mode, rounds=1, begin=True); m.put(m.board + 0x5EC, 7)
        for a, pop in ((0x410200, 0), (0x523A60, 4), (0x454B00, 0), (0x43EE90, 4)): m.replace(a, lambda w, pop=pop: w.ret(0, pop))
        m.call(0x40E1C0, m.board, seconds=20)
        if m.i32(m.board + 0x5564) == 3: out.append((mode, m.i32(m.board + 0x5EC)))
    return out
def sleepers():
    m = make(9); out = []
    for k in range(48): p = m.add_plant(3, 2, k); byte(m, p + 0x143) and out.append(k); m.write(p + 0x141, b"\1")
    return runs(out)
def first_wave():
    by = {}
    for level, mode in [(n, 0) for n in (1, 5, 10, 15, 20, 25, 30, 40, 45)] + [(1, k) for k in (16, 17, 20, 21, 24, 25, 26, 27, 28, 30, 33, 34, 41, 46, 47, 48)]:
        m = make(level, mode, rounds=1, begin=True, still=False); by.setdefault(m.i32(m.board + 0x55B4), []).append(f"m{mode}" if mode else f"L{level}")
    return "; ".join(f"{k}: {' '.join(v)}" for k, v in sorted(by.items()))

# board.md, board_life.md
def stands_still():
    m = make(9); z = m.add_zombie(0, 2); m.step(50); m.put(m.board + 0x5760, 1); a = x(m, z), m.i32(m.board + 0x5580); m.step(40); return f"moved {a[0] - x(m, z)}, clock {m.i32(m.board + 0x5580) - a[1]}"
def order():
    from unicorn import UC_HOOK_CODE
    m = make(9); m.begin(); m.add_plant(1, 1, 0); m.add_zombie(0, 2); m.call(0x410BA0, 300, 200, 400000, 1, 0, eax=m.board); m.call(0x40FF90, 300, 300, 1, 0, ecx=m.board); m.step(2); seen = []
    names = {0x421300: "grid items", 0x4211F0: "burning rows", 0x418D70: "level", 0x46A260: "plants", 0x53F850: "zombies", 0x476490: "shots", 0x435290: "coins", 0x45E8F0: "mowers", 0x43D060: "glow", 0x43CA70: "pointer", 0x495880: "packets", 0x40F3F0: "level's end"}
    for a, n in names.items(): m.u.hook_add(UC_HOOK_CODE, lambda u, at, s, d, n=n: n in seen or seen.append(n), None, a, a)
    m.u.ctl_flush_tb(); m.step(); return ", ".join(seen)
def row_weights(job):
    level, mode, wave, last = job; m = make(level, mode, rounds=1 if mode else 0); m.put(m.board + 0x5594, m.i32(m.board + 0x557C) - 1 if wave < 0 else wave); now = m.i32(m.board + 0x5594)
    for r in range(6): m.put(m.board + 0x608 + 4 * r, now - last[r] if last[r] is not None else -12)
    m.replace(0x51FA20, lambda w: w.ret(0)); m.call(0x411130, 0, eax=m.board); return [round(m.f32(m.board + 0x670 + 16 * r), 2) for r in range(6)]
def rake_row():
    m = make(9); g = item(m, 11, 7, 3, 0x1A); return [m.call(0x411130, 0, eax=m.board) for _ in range(1)] + [m.i32(g + 0xC) == 0x1B]
def wave_counts():
    out = []
    for level, mode in ((9, 0), (1, 6), (1, 22), (1, 18)):
        for big in (0, 1):
            m = make(level, mode, rounds=1 if mode else 0); n = m.i32(m.board + 0x557C); w = n - 1 if big else 2; m.put(m.board + 0x5594, w); m.put(m.board + 0x558C, 0); m.put(m.board + 0x562C, 0); m.call(0x416400, edi=m.board); out.append((m.i32(m.board + 0x558C), m.i32(m.board + 0x562C)))
    return out
def frozen_pool(level):
    out = []
    for ice in (0, 100): m = make(level); m.put(m.board + 0x5594, m.i32(m.board + 0x557C) - 1); m.put(m.board + 0x5630, ice); m.call(0x4161F0, edi=m.board); out.append(len(m.zombies()))
    return f"{'some' if out[0] else 'none'} without ice, {out[1]} with it"
def grave_chance():
    m = make(1, 45); clear(m); m.step(); n = Counter()
    for w in (0, 9, 18):
        came = tried = 0
        for _ in range(40):
            for z in m.zombies(): m.write(z + 0xEC, b"\1")
            m.step(); m.put(m.board + 0x5594, w); graves = [a for a in m.records(0x134, 0xEC, 0x20) if m.i32(a + 8) == 1] or [item(m, 1, c, r) for c in range(4, 9) for r in range(5)]
            [m.put(g + 0x18, 100) for g in graves]; m.call(0x4161F0, edi=m.board); came += len(m.zombies()); tried += len(graves)
        n[w] = came / tried
    waves = m.i32(m.board + 0x557C); return f"{waves} waves, within 0.05 of the note: {all(abs(v - (w + 1) / waves) < .05 for w, v in n.items())}"
def grave_places():
    m = make(9); cell = m.board + 4 * (2 + 2 * (3 * 3 + 0x30)); ok = lambda: yes(m.call(0x40C3B0, edi=3, ebx=2, edx=m.board)); old = m.i32(cell); kinds = []
    for k in range(6): m.put(cell, k); ok() and kinds.append(k)
    m.put(cell, old); no = []
    for k in range(1, 13): g = item(m, k, 3, 2); ok() or no.append(k); m.write(g + 0x20, b"\1")
    return f"square kinds {kinds}, not with items {no}"
def cannon():
    out = []
    for level, things in ((9, ((3, 34), (4, 34))), (9, ((3, 34),)), (42, ((3, 33), (3, 34), (4, 33), (4, 34))), (9, ((3, 33), (3, 34), (4, 34))), (9, ((3, 34), (3, 30), (4, 34))), (9, ((2, 34), (3, 34)))):
        m = make(level); clear(m); m.step(); [m.add_plant(c, 2, k) for c, k in things]; out.append(m.call(0x411520, m.board, 3, 47, eax=2))
    return out
def cannon_squares():
    m = make(9); p = m.add_plant(3, 2, 47); a = m.alloc(32); out = []
    for c in range(9):
        m.call(0x410830, c, 2, ebx=a, edx=m.board)
        if m.i32(a + 12) == p: out.append(c)
    return out
def flames():
    m = make(9); m.call(0x421000, 2, ebx=m.board); ids = [m.u32(m.board + 0x563C + 0x30 * 2 + 4 * i) for i in range(12)]; pool = m.u32(m.u32(m.effects + 8)); xs = []
    for i in ids: xs.append([m.f32(pool + 0xA0 * (i & 0xFFFF) + 0x24 + 4 * k) for k in range(6)])
    k = next(k for k in range(6) if xs[11][k] - xs[0][k] > 100); gaps = {round(b[k] - a[k]) for a, b in zip(xs, xs[1:])}; left = []
    for n in range(1, 105):
        m.step(); left.append(sum(m.u32(m.board + 0x563C + 0x30 * 2 + 4 * i) != 0 for i in range(12)))
    return f"{len([i for i in ids if i])} flames, {min(gaps)} to {max(gaps)} apart, all there after 50 updates {left[48] == 12}, gone by 100 {0 in left[:100]}"
def ice_ends():
    m = make(9); a = m.board + 0x624; m.put(a, 500, 500); m.put(a + 0x18, 3, 2); out = []
    for _ in range(3): m.call(0x4175F0, m.board); out.append((m.i32(a), m.i32(a + 4)))
    return out
def meters(value):
    m = make(9); shown = []
    for mode in range(73): m.put(m.app + 0x918, mode); m.put(m.board + 0x5628, value); yes(m.call(0x41A880, edx=m.board)) and shown.append(mode)
    return runs(shown)
def circle():
    m = make(9); r = m.alloc(16); m.put(r, 100, 100, 50, 50); f = lambda px, py, reach: int(yes(m.call(0x420400, reach, eax=r, ecx=px, edx=py))); return [f(*v) for v in ((97, 96, 5), (97, 96, 4), (155, 120, 5), (155, 120, 4), (120, 120, 0), (150, 150, 0))]
def upgrade_packets():
    out = {}; pairs = {40: 7, 41: 1, 42: 10, 43: 16, 44: 39, 45: 31, 46: 21}
    m = make(9); have = lambda k: int(yes(m.call(0x421390, eax=k, edx=m.board))); alone = [k for k in range(40, 48) if have(k)]; wrong = []
    for up, base in pairs.items():
        p = m.add_plant(3, 2, base); got = [k for k in range(40, 48) if have(k)]; got == [up] or wrong.append((base, got)); m.write(p + 0x141, b"\1")
    m.add_plant(3, 2, 16); m.add_plant(3, 2, 0); covered = have(43); a = m.add_plant(5, 1, 34); one = have(47); m.add_plant(6, 1, 34); return f"with none {alone}, wrong {wrong}, 43 with a covered 16 {covered}, 47 with one 34 {one}, with two side by side {have(47)}"
def way_closing():
    m = make(1, 26, begin=True); g = items(m, 4) + items(m, 5); [m.put(a + 0x10, *v) for a, v in zip(g, ((2, 0), (9, 1), (5, 3), (6, 3)))]; way = lambda r: m.call(0x42B3A0, m.challenge, edi=r, eax=r, ecx=m.challenge); a = way(0); m.put(g[0] + 0xC, 2); return a, way(0)
def roof_height():
    m = make(42); out = []
    for px in (440, 400, 200, 40):
        from more_rules import st0
        from unicorn.x86_const import UC_X86_REG_FPSW, UC_X86_REG_FPTAG
        m.u.reg_write(UC_X86_REG_FPSW, 0); m.u.reg_write(UC_X86_REG_FPTAG, 0xFFFF); m.call(0x420270, struct.unpack("<I", struct.pack("<f", px))[0], eax=m.board, ecx=2); out.append(round(st0(m)))
    return [v - out[0] for v in out]

# pickups.md
def worth():
    m = make(9); out = {}
    for k in range(1, 28):
        m.put(m.user + 0x54, 0); m.put(m.board + 0x5578, 0); m.call(0x4346F0, eax=m.call(0x40FF90, 300, 300, k, 0, ecx=m.board) & 0xFFFFFFFF); a = m.i32(m.user + 0x54), m.i32(m.board + 0x5578)
        if a != (0, 0): out[k] = a
    m.put(m.user + 0x54, 99990); m.put(m.board + 0x5578, 9980); [m.call(0x4346F0, eax=m.call(0x40FF90, 300, 300, k, 0, ecx=m.board) & 0xFFFFFFFF) for k in (3, 4)]; return f"{out}; at most {m.i32(m.user + 0x54)} and {m.i32(m.board + 0x5578)}"
def mower_kinds():
    out = []
    for level in (9, 22, 42):
        for bought in (0, 1):
            m = make(level); gone(m, (m.records(0x118, 0x48, 0x30), 0x30)); m.put(m.user + 0x244, bought, bought); m.call(0x40F0C0, m.board); out.append("".join(str(m.i32(a + 0x34)) for a in m.records(0x118, 0x48, 0x30)) or "none")
    return " ".join(out)
def mower_at(m, row=2, at=-21.0): m.call(0x40F0C0, m.board); a = next(a for a in m.records(0x118, 0x48, 0x30) if m.i32(a + 0x14) == row); floats(m, a + 8, at); m.put(a + 0x2C, 1); return a
def mower_start():
    out = {}
    for kind in (0, 16, 20, 25, "headless"):
        k = 0 if kind == "headless" else kind; m = make(9); a = mower_at(m); z = m.add_zombie(k, 2); m.put(z + 0x1C, 2); kind == "headless" and m.write(z + 0xBA, b"\0"); hit = None
        for at in range(120, -40, -1):
            place(m, z, at); m.put(a + 0x2C, 1); m.replace(0x45E750, lambda w: (w.actions.__setitem__("hit", 1), w.ret(0, 4))); m.actions.pop("hit", 0); m.call(0x45E8F0, a)
            if "hit" in m.actions: hit = 29 - box(m, 0x546B80, ebx=z)[0]; break
        out[kind] = hit
    return f"starts at an overlap of {out[0]} for type 0, {out[16]} for 16, 20 {out[20]}, 25 {out[25]}, without a head {out['headless']}"
def mower_speed():
    out = []
    for level, bought in ((9, 0), (22, 1)):
        m = make(level); gone(m, (m.records(0x118, 0x48, 0x30), 0x30)); m.put(m.user + 0x244, bought); a = mower_at(m); z = m.add_zombie(0 if level == 9 else 11, 2); place(m, z, -10); m.step(); first = m.i32(a + 0x20); pos = m.f32(a + 8); m.step(30); fast = m.f32(a + 8); m.step(10); fast = (m.f32(a + 8) - fast) / 10
        z = m.add_zombie(0 if level == 9 else 11, 2); place(m, z, m.f32(a + 8) - 10); m.step(); out.append((first + 1, round(fast, 2), m.i32(a + 0x20) + 1))  # the count goes down in the same update
    return out
def mower_spare():
    m = make(9); [m.write(a + 0x30, b"\1") for a in m.records(0x118, 0x48, 0x30)]; m.put(m.board + 0x620, 1); m.put(m.board + 0x5594, 4); a = mower_at(m); z = m.add_zombie(0, 2); place(m, z, -20); m.step(); wave = m.i32(m.board + 0x608 + 8); before = set(m.records(0x118, 0x48, 0x30)); m.step(400); new = [b for b in m.records(0x118, 0x48, 0x30) if b not in before]
    return f"wave stored {wave}; new ones (row, state) {[(m.i32(b + 0x14), m.i32(b + 0x2C)) for b in new]}, left {m.i32(m.board + 0x620)}"

# minigames.md
def goes_on():
    m = make(9); out = []
    for mode in range(73): m.put(m.app + 0x918, mode); yes(m.call(0x458F90, ecx=m.app)) and out.append(mode)
    return runs(out)
def last_wave_again():
    m = make(1, 22, begin=True); n = m.i32(m.board + 0x557C); m.put(m.board + 0x6CC + 200 * (n - 1), 1, 33, 2, 0, 1, -1); m.put(m.board + 0x5594, n); m.call(0x42A350, ecx=m.challenge); return m.i32(m.board + 0x5594) == n - 1, [m.i32(m.board + 0x6CC + 200 * (n - 1) + 4 * i) for i in range(6)]
def prize():
    out = []
    for name, level, mode, rounds, others, own in (("first", 1, 22, 1, 0, 0), ("last missing", 1, 22, 1, 100, 0), ("again", 1, 22, 1, 0, 1), ("first adventure", 35, 0, 0, 0, 0)):
        m = make(level, mode, rounds=rounds); clear(m); m.put(m.user + 0x5C, *([others] * 100)); mode and m.put(m.user + 0x58 + 4 * mode, own); made = coins_made(m); m.replace(0x435DC0, lambda w: w.ret()); zs = [m.add_zombie(4, r) for r in range(3)]; m.call(0x4285B0, m.challenge, ecx=4, eax=2)
        out.append((name, [k for k, *_ in made], all(byte(m, z + 0xEC) or m.i32(z + 0xC8) <= 0 for z in zs)))
    for mode in (61, 23): m = make(1, mode, rounds=1); z = m.add_zombie(0, 2); coins_made(m); took = []; m.replace(0x435DC0, lambda w: (took.append(1), w.ret())); m.call(0x4285B0, m.challenge, ecx=4, eax=2); out.append((f"mode {mode}", len(took), byte(m, z + 0xEC)))
    return out
def may_plant():
    def f(mode, spots): m = make(1, mode, rounds=1); return [m.call(0x4290D0, k, ebx=c, edi=r, ecx=m.challenge) for c, r, k in spots]
    return dict(boss=f(35, ((7, 0, 0), (8, 0, 0))), bowling=f(17, ((2, 0, 3), (3, 0, 3))), picture=f(36, ((4, 1, 30), (6, 1, 30), (5, 1, 16))), other=f(22, ((4, 1, 0), (4, 1, 30))))
def bowled():
    m = make(1, 17, rounds=1); p = m.add_plant(1, 2, 3); made = coins_made(m); out = []; won = []; m.replace(0x421830, lambda w: (won.append(w.arg(0)), w.ret(0, 4)))
    for n in range(7):
        [m.write(z + 0xEC, b"\1") for z in m.zombies()]; m.put(p + 0x1C, 2); m.put(p + 0x3C, 0); m.put(p + 0xC, m.call(0x4202F0, eax=2, ecx=0, ebx=m.board)); m.put(p + 8, 200); z = m.add_zombie(0, 2); place(m, z, 215); made.clear(); m.write(z + 0x70, b"\1"); m.call(0x4690C0, edi=p); out.append("".join(str(k) for k, *_ in made) or "-")
    return f"coins at the hits 1 to 7: {' '.join(out)}; achievement given {len(won)} times: {sorted(set(won))}"
def gate_reach():
    m = make(1, 26, begin=True); g = items(m, 4) + items(m, 5); [m.put(a + 0x10, *v) for a, v in zip(g, ((4, 2), (8, 0), (0, 4), (1, 4)))]; one = g[0]; out = []; span = lambda hits: (hits[-1] - hits[0]) / 2
    z = m.add_zombie(0, 2); hits = []
    for at in range(150, 500): place(m, z, at); m.put(z + 0x1C, 2); m.put(z + 0x158, -1); m.call(0x42ABA0, m.challenge, one); m.i32(z + 0x1C) == 2 or hits.append(at)
    out.append(span(hits)); m.write(z + 0xEC, b"\1"); s = m.call(0x410BA0, 300, 300, 400000, 2, 0, eax=m.board) & 0xFFFFFFFF
    for motion in (0, 1):
        hits = []
        for at in range(150, 500): m.put(s + 8, at); floats(m, s + 0x30, at); m.put(s + 0x1C, 2); m.put(s + 0x58, motion); m.put(s + 0x8C, -1); m.call(0x42ABA0, m.challenge, one); m.i32(s + 0x1C) == 2 or hits.append(at)
        out.append(span(hits) if hits else "never")
    a = mower_at(m); hits = []
    for at in range(150, 500): floats(m, a + 8, at); m.put(a + 0x2C, 2); m.put(a + 0x14, 2); m.put(a + 0x40, -1); m.call(0x42ABA0, m.challenge, one); m.i32(a + 0x14) == 2 or hits.append(at)
    return out + [span(hits)]
def blow():
    m = make(1, 30, begin=True); z = m.add_zombie(0, 2); place(m, z, 400); b = box(m, 0x546B80, ebx=z); hits = []
    m.replace(0x5462A0, lambda w: w.ret(0, 4)); state = m.read(z, 0x168); drop = []
    for at in range(300, 560): m.write(z, state); m.call(0x425650, m.challenge, at, b[1] + 60); byte(m, z + 0xEC) and hits.append(at)
    m.write(z, state); a = m.add_zombie(0, 3); place(m, a, 400); m.put(a + 0x20, m.i32(z + 0x20) + 1); m.put(a + 0xC, m.i32(z + 0xC)); floats(m, a + 0x30, m.f32(z + 0x30)); m.call(0x425650, m.challenge, b[0] + 20, b[1] + 60)
    return f"reach {b[0] - hits[0]} left and {hits[-1] - b[0] - b[2]} right of its box, of two the one in front is gone {byte(m, a + 0xEC)}, the other {byte(m, z + 0xEC)}"
def rain():
    m = make(1, 19, rounds=1); made = coins_made(m); shares = []; waits = []; xs = []; kinds = set()
    for pads in (0, 18):
        clear(m); m.step(); [m.add_plant(i % 9, i // 9 + 1, 16) for i in range(pads)]; got = Counter()
        for _ in range(1500): made.clear(); m.put(m.spare + 0x68, -1); m.put(m.challenge + 0x58, 1); m.call(0x426FE0, ebx=m.challenge); got[m.i32(m.spare + 0x68)] += 1; waits.append(m.i32(m.challenge + 0x58)); xs.append(made[0][1])
        shares.append(got[16] / 1500); kinds |= set(got)
    bad = sorted(kinds & {1, 9, 35, 37, 48, *range(40, 48)}); return f"waits {min(waits) // 10 * 10} to {(max(waits) + 9) // 10 * 10}, x {min(xs) // 10 * 10} to {(max(xs) + 9) // 10 * 10}, type 16 {'about 30 %' if .27 < shares[0] < .38 else shares[0]} with none and {'under 6 %' if shares[1] < .06 else shares[1]} with 18, forbidden ones {bad}"
def storm(rider):
    m = make(1, 47, rounds=1, begin=True); rider and m.add_zombie(19, 2); seen = []; kinds = set()
    for _ in range(1500): m.put(m.challenge + 0x58, 1); m.put(m.challenge + 0x54, 0); m.call(0x4271D0, edi=m.challenge); seen.append(m.i32(m.challenge + 0x58)); kinds.add(m.i32(m.challenge + 0x54))
    short = sum(v <= 550 for v in seen) / 1500; return f"{min(seen) // 10 * 10} to {(max(seen) + 9) // 10 * 10}, kinds {sorted(kinds)}, up to 550 in {round(short, 1)}"

# puzzles.md, puzzle_rules.md
def belt_weights():
    m = make(1, 21, rounds=1, begin=True); seen = weighted(m); out = []
    def ask(*kinds, last=-1): seen.clear(); [m.put(m.bank + 0x5C + 0x50 * s, kinds[s] if s < len(kinds) else -1) for s in range(10)]; m.put(m.challenge + 0x68, last); m.put(m.challenge + 0x5C, 0); m.call(0x426800, m.challenge); return seen[-1]
    base = ask()[3]; out += [ask(3, 3)[3] == base, ask(3, 3, 3)[3], ask(3, 3, 3, 3)[3], ask(last=3)[3] == base // 2]; m = make(5, begin=True); seen = weighted(m); two = ask(); return out + [ask(3, 3, 3, 3, last=3) == two]
def belt_graves():
    m = make(10 + 10, begin=True); clear(m); m.step(); seen = weighted(m); out = []
    def ask(on_belt=0): seen.clear(); [m.put(m.bank + 0x5C + 0x50 * s, 11 if s < on_belt else -1) for s in range(10)]; m.put(m.challenge + 0x68, -1); m.put(m.challenge + 0x5C, 0); m.call(0x426800, m.challenge); return seen[-1].get(11)
    [item(m, 1, 4 + i, 1) for i in range(2)]; a = ask(); b = ask(1); c = ask(2); m.add_plant(1, 1, 11); return a > 0, b > 0, c, ask(1)
def belt_boss():
    m = make(50, begin=True); [m.write(p + 0x141, b"\1") for p in m.plants()]; m.step(); seen = weighted(m)
    def ask(): seen.clear(); [m.put(m.bank + 0x5C + 0x50 * s, -1) for s in range(10)]; m.put(m.challenge + 0x68, -1); m.put(m.challenge + 0x5C, 0); m.call(0x426800, m.challenge); return seen[-1]
    n = 0; rows = []
    for want in (0, 2, 3, 5, 6):
        while n < want: m.add_plant(n % 9, n // 9 + 1, 33); n += 1
        w = ask(); rows.append((w[32], w[39], w[34]))
    z = next(a for a in m.zombies() if m.i32(a + 0x24) == 25); m.put(z + 0x28, 85); return rows, ask()[33]
def third_reel():
    m = make(1, 18, rounds=1, begin=True); seen = weighted(m); p = m.bank + 0x28; [m.put(m.bank + 0x68 + 0x50 * s, k) for s, k in ((0, 1), (1, 57))]
    f = lambda slot: (seen.clear(), m.call(0x4956C0, p + 0x50 * slot), seen[-1])[-1]; a, b = f(1), f(2); [m.add_plant(i, 2, 0) for i in range(5)]; return [a[k] for k in (0, 1, 3, 5, 56, 57)], [b[k] for k in (0, 1, 3, 5, 56, 57)], f(1)[0]
def vases_opened():
    m = make(1, 51, rounds=1, begin=True); clear(m); m.step(); [m.put(item(m, 7, c, r, 3) + 0x44, 3) for c in range(9) for r in range(5)]; m.call(0x42D9A0, m.challenge, eax=80 + 100 * 2 + 50, ecx=40 + 80 * 4 + 40); left = {(m.i32(g + 0x10), m.i32(g + 0x14)) for g in items(m, 7)}; return sorted({c for c in range(9) for r in range(5) if (c, r) not in left}), sorted({r for c in range(9) for r in range(5) if (c, r) not in left}), 45 - len(left)
def suns_held():
    m = make(1, 61, rounds=1); clear(m); p = m.add_plant(1, 2, 1); made = coins_made(m); out = []
    for h in (300, 280, 279, 40, 39, 1): made.clear(); m.put(p + 0x40, h); m.call(0x42F780, m.challenge, esi=p); out.append(len(made))
    p2 = m.add_plant(2, 2, 0); made.clear(); m.call(0x42F780, m.challenge, esi=p2); return out + [len(made)]
def suns_bitten():
    m = make(1, 61, rounds=1, begin=True); [m.write(p + 0x141, b"\1") for p in m.plants()]; m.step(); p = m.add_plant(2, 2, 1); z = m.add_zombie(0, 2); place(m, z, 230); out = []; n = 0
    while not byte(m, p + 0x141) and n < 6000:
        c = len(m.coins()); h = m.i32(p + 0x40); m.step(); n += 1
        if len(m.coins()) > c: out.append(m.i32(p + 0x40))
    return len(out), out
def record_kept():
    out = []
    for mode in (60, 70, 61):
        for done, old in ((4, 4), (4, 5), (4, 6)): m = make(1, mode, rounds=1); m.replace(0x470430, lambda w: w.ret(0, 4)); m.put(m.challenge + 0x6C, done); m.put(m.user + 0x58 + 4 * mode, old); m.call(0x416880, edx=m.board); out.append(m.i32(m.user + 0x58 + 4 * mode))
    return out
def hunger():
    m = make(1, 23, rounds=1, begin=True); z = m.zombies()[0]; a = m.i32(z + 0xC8); n = len(m.zombies()); m.step(1000); b = m.i32(z + 0xC8); m.step(999); c = m.i32(z + 0xC8); m.step(); d = m.i32(z + 0xC8); early = m.lost; m.step(600); return f"{n} swim, health {a}, {a - b} less after 1,000, {c} at 1,999, {d} at 2,000; lost {int(early > 0)} then, {int(m.lost > 0)} once they have sunk"

# rules.md
def quarter():
    out = {}
    for name, level, mode in (("21", 1, 21), ("25", 1, 25), ("level 25", 25, 0), ("37", 1, 37), ("23", 1, 23), ("61", 1, 61)):
        m = make(level, mode, rounds=1); n = [0]; m.replace(0x420960, lambda w: (n.__setitem__(0, n[0] + 1), w.ret(0, 12))); z = m.add_zombie(0, 2); place(m, z, 400)
        for _ in range(800): m.write(z + 0x70, b"\0"); m.call(0x544C20, eax=z)
        out[name] = round(n[0] / 800 * 20) / 20
    return ", ".join(f"{k}: {'a quarter' if .15 < v < .35 else v}" for k, v in out.items())
def drops_when_lost():
    m = make(9 + 5); z = m.add_zombie(0, 2); place(m, z, 400); m.replace(0x549310, lambda w: w.ret()); n = []; m.replace(0x420960, lambda w: (n.append(1), w.ret(0, 12))); out = []
    from more_rules import original, quiet
    original(m, 0x4168F0); quiet(m, (0x440940, 0), (0x470430, 0)); last = m.add_zombie(0, 1); place(m, last, -101)
    m.call(0x544C20, eax=z); out.append(len(n)); m.write(z + 0x70, b"\0"); m.call(0x4168F0, m.board, last, seconds=20); m.write(z + 0x70, b"\0"); m.call(0x544C20, eax=z); lost = len(n) - out[0]; m.write(z + 0x70, b"\0"); m.write(m.board + 0x5624, b"\1"); before = len(n); m.call(0x544C20, eax=z); return f"while playing {out[0]}, once lost {lost}, once the prize has come {len(n) - before}"
def after_seventy():
    out = []
    for fallen in (70, 71): m = make(14, rounds=1); made = coins_made(m); m.replace(0x6052F0, lambda x: x.ret(2000 % x.arg(0))); m.put(m.board + 0x5598, fallen); m.call(0x420960, 300, 200, 1, edi=m.board); out.append(len(made))
    return out
def notes_found():
    out = []
    for level in (22, 36):
        for wave in (5, 6): m = make(level); made = coins_made(m); m.replace(0x6052F0, lambda x: x.ret(29999 % x.arg(0))); m.put(m.board + 0x5594, wave); m.call(0x420960, 300, 200, 1, edi=m.board); out.append([k for k, *_ in made])
        m.put(m.user + 0x34C, 1, 1); made.clear(); m.call(0x420960, 300, 200, 1, edi=m.board); out.append([k for k, *_ in made])
    return out
def leader_coins():
    m = make(31, rounds=1); made = coins_made(m); m.put(m.board + 0x5598, 90); z = m.add_zombie(19, 2); m.call(0x544C20, eax=z); return [k for k, *_ in made]
def free_upgrades():
    out = []
    for level, mode, flag in ((9, 0, 1), (9, 0, 0), (1, 37, 1), (1, 37, 0)): m = make(level, mode, rounds=1); m.put(m.app + 0x934, flag); out.append(m.call(0x411520, m.board, 3, 40, eax=2))
    return out
def copied_wait():
    m = make(9); p = m.bank + 0x28; out = []
    for kind in (0, 3, 2): m.call(0x4981D0, esi=p, edi=48, edx=kind); a = m.i32(p + 0x28); m.call(0x497560, eax=p); out.append((a, m.i32(p + 0x28)))
    return out
def sleeping_only():
    m = make(9); out = []
    for kind, state in ((8, None), (0, None), (8, 1)): p = m.add_plant(3, 2, kind); state and m.put(p + 0x130, 50); out.append(m.call(0x411520, m.board, 3, 35, eax=2)); m.write(p + 0x141, b"\1")
    p = m.add_plant(3, 2, 8); m.add_plant(3, 2, 35); return out + [m.call(0x411520, m.board, 3, 35, eax=2)]

# seed_choice.md, garden, shop
def forbidden(): m = make(9); return [k for k in range(49) if yes(m.call(0x492D00, eax=k))]
def chocolate_falls():
    m = make(9); g = m.garden; out = []
    for snail, stock in ((0, 1000), (1, 1009), (1, 1010)): m.put(m.user + 0x23C, snail); m.put(m.user + 0x254, stock); out.append(int(yes(m.call(0x52BF30, eax=g))))
    return out
def tools_hide():
    from garden import garden
    m = garden([(0, 0, 1, 1, 0)]); c = m.u32(m.board + 0x178); n = 0
    while m.i32(c + 0x54) != 8 and n < 4000: m.step(); n += 1
    return n
def points_at():
    from garden_rules import shop
    m = shop(1, 1); s = m.store; mouse = m.alloc(0x200); m.put(m.app + 0x320, mouse); m.replace(0x459C70, lambda x: (m.said.append(x.arg(0)), x.ret(0, 4))); buttons = m.alloc(0x200); m.put(s + 0x170, buttons, buttons, buttons); m.put(s + 0x40, 0, 0); out = {}; m.put(s + 0x180, 120)
    slots = [0]; m.put(m.user + 0x120, 5)
    def look(page, i):
        m.put(s + 0x1B0, page); m.put(mouse + 0x108, (422 if i < 4 else 372) + 74 * (i % 4) + 25, (206 if i < 4 else 310) + 40); m.put(m.app + 0x970, -1); m.said.clear(); m.call(0x49A650, s); return m.i32(s + 0x1B4), m.said[:1]
    for page in range(4):
        for i in range(8): n, said = look(page, i); said and n >= 0 and out.__setitem__(n, said[0])
    for owned in range(5): m.put(m.user + 0x240, owned); slots.append(look(0, 0)[1])
    m.put(s + 0x180, 119); early = look(0, 0)[1]; return f"items {runs([k for k in out if k < 10 and out[k] == 2000 + k])} say 2000 + item, marigolds {sorted({out.get(k) for k in (10, 11, 12)}, key=str)}, seed slot {[a[0] if a else None for a in slots[1:]]}, the others {min(v for k, v in out.items() if k > 12 and k != 21)} to {max(v for k, v in out.items() if k > 12 and k != 21)}, before 120 updates {early}"
def talk_ends():
    from garden_rules import shop, money
    out = []
    for line in (902, 1002, 603, 303, 606, 2601):
        m = shop(1, 1); s = m.store; b = m.alloc(0x200); vt = m.alloc(0x200); noop = m.alloc(16); m.replace(noop, lambda w: w.ret(0, 4)); [m.put(vt + 4 * i, noop) for i in range(64)]; m.put(b, vt); m.put(s + 0x170, b, b, b); m.write(s + 0x1A4, b"\1"); money(m, 5); m.put(m.user + 0x36C, 1); m.put(m.app + 0x970, 0)
        m.put(m.app, vt); m.replace(0x459550, lambda w, line=line: (w.put(m.app + 0x970, line), w.ret(1))); pool = m.alloc(0x40); block = m.alloc(0xD8 * 8); m.replace(0x421C40, lambda w: w.ret(block)); fell = []; m.replace(0x433C90, lambda w: (fell.append(1), w.ret(0, 12))); 
        m.call(0x49BBC0, s); out.append((line, 10 * (money(m) - 5), byte(m, s + 0x1BC), m.i32(m.user + 0x36C), len(fell)))
    return out
def idle_lines():
    from garden_rules import shop
    out = []
    for done in (0, 1):
        m = shop(1, done); s = m.store; seen = []; waits = []; music = m.alloc(0x60); m.put(music + 8, 7); m.put(m.app + 0x95C, music); m.put(s + 0x228, 0, 0); m.put(m.app + 0x964, 1); m.put(s + 0x1C8, -1); m.put(s + 0x1AC, -1)
        m.replace(0x49A620, lambda w: (seen.append(w.i32(s + 0x1AC)), w.ret(0, 8)))
        for a, pop in ((0x45A8F0, 0), (0x49A650, 4), (0x535450, 0)): m.replace(a, lambda w, pop=pop: w.ret(0, pop))
        vt = m.alloc(0x200); noop = m.alloc(16); m.replace(noop, lambda w: w.ret()); [m.put(vt + 4 * i, noop) for i in range(128)]; m.put(s, vt)
        for _ in range(1500): m.put(s + 0x1A8, 1); m.put(s + 0x1A0, 0); m.put(m.app + 0x964, 2); m.call(0x49AAD0, ecx=s); waits.append(m.i32(s + 0x1A8))
        c = Counter(seen); out.append((sorted(c), any(a == b for a, b in zip(seen, seen[1:])), "rare" if 0 < c[2018] < 200 else c[2018], (min(waits) // 10 * 10, (max(waits) + 9) // 10 * 10)))
    return out

# user_file.md, saved_level.md
def capture(m, out):
    """Stand-ins for writing and reading a whole file."""
    def store(w): b = w.arg(1); out.append(w.read(w.u32(b + 0x10), (w.i32(b + 0x1C) + 7) // 8)); w.ret(1, 8)
    def fetch(w): b = w.arg(1); a = w.alloc(len(out[-1]) + 16); w.write(a, out[-1]); w.put(b + 0x10, a, a + len(out[-1]), a + len(out[-1])); w.put(b + 0x1C, 8 * len(out[-1]), 0, 0); w.ret(1, 12)
    m.replace(0x5D3730, store); m.replace(0x5D3760, fetch); m.write(m.app + 0xA14, b"\1")
def saved(_=0):
    out = {}; m = make(9); files = []; capture(m, files); m.add_plant(1, 1, 0); m.add_zombie(0, 2); m.step(50); m.call(0x4906F0, m.board, m.alloc(32), limit=400_000_000); data = files[0]
    def load(data, level=9, player=9, mode=0):
        w = make(level, mode); files[:] = [data]; capture(w, files); [w.load(k) for k in m.loaded]; w.put(w.user + 0x50, player); w.put(w.board + 0xA8 + 0x14, 4321)
        try: ok = yes(w.call(0x4905D0, w.board, w.alloc(32), limit=400_000_000))
        except RuntimeError: ok = "stops"
        return ok, w.u32(w.board + 0xA8 + 0x14)
    out["as saved"], number = load(data); out["other build"] = load(data[:12] + b"\1\2\3\4" + data[16:])[0]; out["other version"] = load(data[:8] + b"\3" + data[9:])[0]
    out["no end mark"] = load(data[:-4] + bytes(4))[0]; out["cut off before it"] = load(data[:-4])[0]; out["player at another level"] = load(data, player=10)[0]; return out, number == 4321
def player_list():
    out = []
    for version in (14, 13):
        m = make(9); data = struct.pack("<IH", version, 2) + b"".join(struct.pack("<H", len(n)) + n + struct.pack("<II", *v) for n, v in ((b"one", (7, 2)), (b"two", (3, 9)))); at = m.alloc(len(data) + 8); m.write(at, data)
        reader, ctx, book = m.alloc(0x20), m.alloc(0x20), m.alloc(0x40); m.put(reader, 0, 0, at, len(data), 0); m.put(ctx, 0, reader, 0, 0); m.call(0x471BF0, book); m.call(0x471E30, book, ctx); out.append((m.i32(book + 0x20), m.i32(book + 0x24), m.i32(book + 0x28)))
    return out

L, B, BL, BS, P, M, Z, V, R, S, G, GL, H, U, F = "levels board board_life board_small_parts pickups minigames puzzles puzzle_rules rules seed_choice garden garden_life shop user_file saved_level".split()
# note, claim in our words, what the note leads one to expect, function, argument (None: without)
CASES = [
 (L, "no falling sun on belts and in modes 19, 23, 31, 42, 43, 49 to 72; by day in the adventure only the belt levels", "modes 17 19 21 23 25-27 31 33 35 42-43 46-72; levels 5 10 25 30 45", no_sun, None),
 (L, "fog on a square comes back by 3, 1, 20 as the counter is 0, below 2,000, from 2,000; a type 25 takes 6, 2, 40", [3, 1, 1, 20, 20, -3, -1, -1, -20, -20], fog_back, None),
 (L, "type 27 in level 31: counter about 4,000, drift 585, half way back after about 2,600", "counter 4000, 585 pixels, half way back after 2600", fog_blown, 31),
 (L, "type 27 in level 37: drift 745", "counter 4000, 745 pixels, half way back after 2600", fog_blown, 37),
 (L, "first column with fog", "{6: '31', 5: '32-36', 4: '37-40'}, mode 41 6, mode 4 5", fog_columns, None),
 (L, "in fog survival the counter is 2,000 after a round", [(4, 2000), (9, 2000), (14, 2000)], fog_round, None),
 (L, "asleep by day", "8-10 12-15 24 31 42", sleepers, None),
 (L, "first wave: 200, 100, 2,400, 4,500, 5,500, else 1,800", "100: L10 L20 L30; 200: L5 L15 L25 L40 L45 m17 m20 m21 m24 m25 m26 m30 m33 m47 m48; 1800: L1 m16 m46; 2400: m27; 4500: m28 m41; 5500: m34", first_wave, None),
 (B, "the level stands still while 0x5760 is above 0", "moved 0.0, clock 0", stands_still, None),
 (B, "order of one update", "grid items, burning rows, level, plants, zombies, shots, coins, mowers, glow, pointer, packets, level's end", order, None),
 (BL, "row weight 0.01 with its mower used this wave or the one before, 0.5 two waves after", [.01, .01, .5, 1, 1, 0], row_weights, (9, 0, 6, (0, 1, 2, 3, None, None))),
 (BL, "no such loss once the last wave is out in modes whose waves go on (22)", [1, 1, 1, 1, 1, 0], row_weights, (1, 22, -1, (0, 1, 2, 3, None, None))),
 (BL, "mode 21 leaves out row 5 in wave index 3", [1, 1, 0, 0, 1, 0], row_weights, (1, 21, 3, (None,) * 6)),
 (BL, "mode 21 opens row 5 in wave index 4", [1, 1, 0, 0, 1, 1], row_weights, (1, 21, 4, (None,) * 6)),
 (BL, "a waiting rake takes the first zombie of its row", [3, True], rake_row, None),
 (BL, "last wave: count 200; big wave: flag 100; no count in modes 22 and 18 (level 9, modes 6, 22, 18; ordinary and last)", [(0, 0), (200, 100), (0, 0), (200, 100), (0, 0), (0, 100), (0, 0), (0, 100)], wave_counts, None),
 (BL, "nothing comes from the pool while it is frozen", "some without ice, 0 with it", frozen_pool, 22),
 (BL, "nothing comes from the sky while 0x5630 is above 0", "some without ice, 0 with it", frozen_pool, 42),
 (BL, "mode 45: chance per grave (wave + 1) / waves", "20 waves, within 0.05 of the note: True", grave_chance, None),
 (BL, "a grave may stand on kinds 1 and 4, not with grave, crater, ladder", "square kinds [1, 4], not with items [1, 2, 3]", grave_places, None),
 (BL, "type 47: two 34 side by side, both or neither in pots, none with a shell (pair, one, both in pots, one in a pot, shell, clicked on the right one)", [0, 8, 0, 8, 8, 8], cannon, None),
 (BL, "type 47 counts on both its squares", [3, 4], cannon_squares, None),
 (BL, "burning row: 12 flames 68 apart, all for 50 updates, gone within 50 more", "12 flames, 68 to 68 apart, all there after 50 updates True, gone by 100 True", flames, None),
 (BL, "ice: when its time is up the edge is 800 again (rows with 3 and 2 updates left)", [(500, 500), (500, 800), (800, 800)], ice_ends, None),
 (BL, "meter already before the first wave, modes", "18 20 24 35 49 61-70", meters, 0),
 (BL, "later no meter only in 22, 36, 40, 71, 72, garden, tree and vases", "0-21 23-35 37-39 41-42 44-49 61-70", meters, 5),
 (BL, "feet on the roof: a quarter of the way left of 440", [0, 10, 60, 100], roof_height, None),
 (BS, "circle and rectangle: touching counts, corners by distance", [1, 0, 1, 0, 1, 1], circle, None),
 (BS, "upgrade packets need their plant; 43 a free one, 47 two side by side", "with none [], wrong [], 43 with a covered 16 0, 47 with one 34 0, with two side by side 1", upgrade_packets, None),
 (BS, "a closing gate does not count for the way (before, after)", (17, 10), way_closing, None),
 (P, "worth of coins; money and sun have a highest value", "{1: (1, 0), 2: (5, 0), 3: (100, 0), 4: (0, 25), 5: (0, 15), 6: (0, 50)}; at most 99999 and 9990", worth, None),
 (P, "kinds of mowers without and with the two bought ones, in level 9, 22, 42", "00000 00000 000000 001100 none 22222", mower_kinds, None),
 (P, "touching starts a mower, type 16 needs more than 20 pixels; types 20, 25 and headless ones do not", "starts at an overlap of 1 for type 0, 21 for 16, 20 None, 25 None, without a head None", mower_start, None),
 (P, "slow for 25 after the start and 50 after a later hit, 3.33 or 2.5 a step", [(25, 3.33, 50), (25, 2.5, 50)], mower_speed, None),
 (P, "the wave is stored per row; a mower in reserve comes in for a used one", "wave stored 4; new ones (row, state) [(2, 1)], left 0", mower_spare, None),
 (M, "modes whose waves go on", "18 20 22 24 35-36 40 71-72", goes_on, None),
 (M, "the last wave comes again, types 1 and 33 as 0", (True, [0, 0, 2, 0, 0, -1]), last_wave_again, None),
 (M, "prize 8, 22 for the last one missing, 18 later, 7 in the first adventure; zombies fall, not in the zombie puzzles nor in 23, there it is picked up at once", [("first", [8], True), ("last missing", [22], True), ("again", [18], True), ("first adventure", [7], True), ("mode 61", 0, 0), ("mode 23", 1, 0)], prize, None),
 (M, "no planting from column 8 in 35, from 3 in bowling, on the eyes of 36; 6 for the wrong plant, 30 is free", dict(boss=[0, 1], bowling=[0, 7], picture=[1, 1, 0], other=[6, 0]), may_plant, None),
 (M, "rolling type 3: one to three coins at hits 2 to 4, a type 2 from the 5th on, achievement 8", "coins at the hits 1 to 7: - 1 11 111 2 2 2; achievement given 3 times: [8]", bowled, None),
 (M, "gates reach 45, 40 (shots that fly straight only), 20 pixels", [45, 40, "never", 20], gate_reach, None),
 (M, "a blow reaches 45 pixels and takes the front-most", "reach 45 left and 45 right of its box, of two the one in front is gone 1, the other 0", blow, None),
 (Z, "falling packets: every 500 + random(500), x 100 + random(550), never 1, 9, 35, 37, 48 or upgrades; type 16 30 % to 1 %", "waits 500 to 1000, x 100 to 650, type 16 about 30 % with none and under 6 % with 18, forbidden ones []", rain, None),
 (Z, "lightning after 450 + random(101) or, as often, 450 + random(451)", "450 to 900, kinds [5, 6, 7], up to 550 in 0.6", storm, 0),
 (Z, "with a type 19 after 350 + random(101)", "350 to 450, kinds [5, 6, 7], up to 550 in 1.0", storm, 1),
 (Z, "belt: three on it weigh 5, four 1, the last kind half; not with two kinds", [True, 5, 1, True, True], belt_weights, None),
 (Z, "type 11 only while there are more graves than such plants and packets", (True, True, 0, 0), belt_graves, None),
 (Z, "last enemy: 32, 39, 34 a fifth up to two free pots, a third up to five; 33 weighs 500 in state 85", ([(2, 2, 1), (2, 2, 1), (3, 3, 1), (3, 3, 1), (10, 10, 5)], 500), belt_boss, None),
 (Z, "reels: 100 each, type 0 200 to 100 with five, 57 30; third one half as much again for a kind shown, not 57", ([200, 100, 100, 100, 100, 30], [200, 150, 100, 100, 100, 30], 100), third_reel, None),
 (Z, "a type 1 gives one sun each time its health falls below a multiple of 40, eight altogether", (8, [276, 236, 196, 156, 116, 76, 36, 0]), suns_bitten, None),
 (Z, "aquarium: two of health 200, 10 less every 100, none left after 2,000", "2 swim, health 200, 100 less after 1,000, 10 at 1,999, 0 at 2,000; lost 0 then, 1 once they have sunk", hunger, None),
 (V, "an explosion of type 15 opens vases one square round it", ([3, 4, 5], [1, 2, 3], 9), vases_opened, None),
 (V, "a squashed type 1 pays health / 40 + 1 suns (300, 280, 279, 40, 39, 1), others none", [8, 8, 7, 2, 1, 1, 0], suns_held, None),
 (V, "record rounds + 1 in 60 and 70, only if higher", [5, 5, 6, 5, 5, 6, 4, 5, 6], record_kept, None),
 (R, "one zombie in four leaves anything in mode 25 and level 25, not 21; none in 23 and the zombie puzzles", "21: 1.0, 25: a quarter, level 25: a quarter, 37: 1.0, 23: 0.0, 61: 0.0", quarter, None),
 (R, "nothing falls once the prize has come; a lost level is not asked", "while playing 1, once lost 1, once the prize has come 0", drops_when_lost, None),
 (R, "no money after 70", [1, 0], after_seventy, None),
 (R, "levels 22 and 36: coin 25, 26 from the first zombie after wave 5, once", [[], [25], [], [], [26], []], notes_found, None),
 (R, "type 19 leaves four coins of type 3, also after 70", [3, 3, 3, 3], leader_coins, None),
 (R, "with app 0x934 set no plant is asked for below an upgrade (adventure with, without; mode with, without)", [0, 8, 0, 8], free_upgrades, None),
 (R, "type 48 waits as long as what it copies (0, 3, 2)", [(0, 750), (2000, 3000), (3500, 5000)], copied_wait, None),
 (R, "type 35 needs a sleeping plant, not waking (13); with a 35 there: 1", [0, 13, 13, 1], sleeping_only, None),
 (S, "mode 31 forbids", [1, 8, 9, 24, 41], forbidden, None),
 (GL, "chocolate falls only with a snail and fewer than ten", [0, 1, 0], chocolate_falls, None),
 (GL, "garden tools hidden after 3,000 updates without the pointer", 3000, tools_hide, None),
 (H, "lines when pointing at things (2,034 belongs to item 30, trial version only)", "items 0-8 say 2000 + item, marigolds [2010], seed slot [2011, 2012, 2013, 2014, 2014], the others 2019 to 2033, before 120 updates []", points_at, None),
 (H, "lines 902, 1002 give 1,000; 603 clears the mark and drops a bag; 303, 606, 2601 open the trunk (line, money, open, mark, bags)", [(902, 1000, 0, 1, 0), (1002, 1000, 0, 1, 0), (603, 0, 0, 0, 1), (303, 0, 1, 1, 0), (606, 0, 1, 1, 0), (2601, 0, 1, 1, 0)], talk_ends, None),
 (H, "idle lines 2015 to 2018, never twice running, the fourth rare and only later; next after 500 to 1,000", [([2015, 2016, 2017], False, 0, (500, 1000)), ([2015, 2016, 2017, 2018], False, "rare", (500, 1000))], idle_lines, None),
 (U, "player list: next numbers are the highest found plus one; another version leaves it empty (players, next id, next use)", [(2, 10, 8), (0, 1, 1)], player_list, None),
 (F, "refused: other build or version, no end mark, player at another level; id counters are not stored", ({"as saved": True, "other build": False, "other version": False, "no end mark": False, "cut off before it": False, "player at another level": False}, True), saved, None),
]
SLOW = (saved, rain, first_wave, fog_blown, fog_round, hunger, suns_bitten, gate_reach, idle_lines, grave_chance, tools_hide, mower_spare, sleepers, storm, quarter, prize)
def run(i):
    note, claim, expected, f, arg = CASES[i]
    try: got = f() if arg is None else f(arg)
    except Exception as e: return i, f"{note}: {claim}: could not be measured, {type(e).__name__} {str(e)[:200]}"
    return i, f"{note}: {claim}: {got}: " + ("agrees" if got == expected else f"DIFFERS, the note says {expected}")

if __name__ == "__main__":
    jobs = [i for i, c in enumerate(CASES) if len(sys.argv) < 2 or any(a in c[0] or a in c[3].__name__ for a in sys.argv[1:])]
    with ProcessPoolExecutor(4) as pool:
        started = {i: pool.submit(run, i) for i in sorted(jobs, key=lambda i: SLOW.index(CASES[i][3]) if CASES[i][3] in SLOW else 99)}; texts = [started[i].result()[1] for i in jobs]
    print(*texts, sep="\n"); print(f"{len(jobs)} claims, {sum(t.endswith(': agrees') for t in texts)} agree")
