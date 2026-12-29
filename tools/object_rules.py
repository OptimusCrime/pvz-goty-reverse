#!/usr/bin/env python3
"""Rules of the loose objects: coins after they are picked up, rakes, craters, light on vases, mowers, shots that come down. Run in the emulator.

  python tools/object_rules.py
"""
import struct
from concurrent.futures import ProcessPoolExecutor
from world import World
from zombie_rules import byte, place, world, x
COLLECT, ADD_ITEM = 0x435DC0, 0x421DC0

def item(m, kind, col, row): g = m.call(ADD_ITEM, esi=m.board + 0x134) & 0xFFFFFFFF; m.put(g + 8, kind); m.put(g + 0x10, col, row); return g
def picked(arg):
    kind, cx, cy = arg; m = world(); m.put(m.user + 0x54, 0); m.put(m.board + 0x5578, 0); c = m.call(0x40FF90, cx, cy, kind, 0, ecx=m.board) & 0xFFFFFFFF; m.call(COLLECT, ecx=c); n = 0; sizes = []
    while not byte(m, c + 0x38) and n < 900:
        m.step(); n += 1
        if n % 20 == 0: sizes.append(f"{m.f32(c + 0x24):.0f},{m.f32(c + 0x28):.0f}x{m.f32(c + 0x34):.2f}")
    return f"gone after {n}, sun {m.i32(m.board + 0x5578)}, money {m.i32(m.user + 0x54)}; every 20: {' '.join(sizes[:8])}"
def rake(kind):
    m = world(level=5); m.put(m.user + 0x24C, 1); m.call(0x40EE20, eax=m.board); r = [g for g in m.records(0x134, 0xEC, 0x20) if m.u32(g + 8) == 11]
    if not r: return "no rake made"
    r = r[0]; row = m.i32(r + 0x14); z = m.add_zombie(kind, row); place(m, z, m.f32(r + 0x24) + 90); n = 0; hit = None
    while not byte(m, r + 0x20) and n < 3000:
        m.step(); n += 1
        if hit is None and (m.i32(z + 0xC8) <= 0 or byte(m, z + 0xEC)): hit = n
    return f"at column {m.i32(r + 0x10)} row {row}, zombie down after {hit}, rake gone after {n}, tries left {m.i32(m.user + 0x24C)}"
def crater(_):
    m = world(); g = item(m, 2, 3, 2); m.put(g + 0x18, 18000); m.step(500); return f"after 500 updates {m.i32(g + 0x18)}"
def light(col):
    m = world(); p = m.add_plant(3, 2, 25); g = item(m, 7, col, 2); m.step(60); a = m.i32(g + 0x4C); m.call(0x46DE50, p); m.step(30); return f"light after 60: {a}, 30 after the plant went: {m.i32(g + 0x4C)}"
def grave(_):
    m = world(level=12); g = item(m, 1, 5, 2); m.put(g + 0x18, 0); m.write(m.board + 0x5DC, b"\1"); m.step(40); a = m.i32(g + 0x18); m.step(100); return f"after 40: {a}, after 140: {m.i32(g + 0x18)}"
def defeat(state):
    """The last enemy is dealt 50,000 in a given state."""
    m = World(level=50, random=1); m.begin(); z = next(a for a in m.zombies() if m.i32(a + 0x24) == 25); n = 0
    while m.i32(z + 0x28) != state and n < 20000: m.step(5); n += 5
    m.call(0x5462A0, 50000, ecx=z, eax=0); out = [f"others {len(m.zombies()) - 1}"]; last = None
    for i in range(500):
        now = m.i32(z + 0x28), m.i32(z + 0xC8), len(m.zombies()) - 1, byte(m, z + 0xEC)
        if now != last: out.append(f"{5 * i}: state {now[0]} health {now[1]} others {now[2]}{' gone' if now[3] else ''}"); last = now
        if now[3]: break
        m.step(5)
    return f"from update {n}: " + "; ".join(out[:14])
def burst(arg):
    """What comes out of a level prize: types of the new coins, and the prize's way to the middle."""
    kind, mode, level = arg; m = World(level=level, mode=mode); m.put(m.board + 0x55B4, 1 << 30); m.replace(0x40F860, lambda w: w.ret()); c = m.call(0x40FF90, 100, 400, kind, 0, ecx=m.board) & 0xFFFFFFFF
    old = set(m.coins()); m.call(COLLECT, ecx=c); new = [m.i32(a + 0x58) for a in m.coins() if a not in old]; way = []
    if (mode, level) == (0, 6):
        for n in range(1, 401):
            m.step()
            if n in (87, 175, 262, 350, 400): way.append(f"{n}: {m.f32(c + 0x24):.0f},{m.f32(c + 0x28):.0f}x{m.f32(c + 0x34):.2f}")
    return f"new coins of type {new} {' '.join(way)}"
def floats(m, a, **v):
    for k, n in v.items(): m.write(a + int(k[1:], 16), struct.pack("<f", n))
def lobbed(arg):
    """One update of a thrown shot of type 2 touching a zombie: hits by age, rising or falling, height."""
    age, up, height = arg; m = world(level=6); z = m.add_zombie(0, 2); place(m, z, 300); s = m.call(0x410BA0, 310, int(m.f32(z + 0x30)) + 40, 400000, 2, 2, eax=m.board) & 0xFFFFFFFF
    m.put(s + 0x58, 1); m.put(s + 0x74, 0xD); m.put(s + 0x60, age); floats(m, s, x3c=0, x44=up, x38=height, x48=0); m.step(); return "hit" if m.i32(z + 0xC8) < 270 else "no hit"
def falling(_):
    """Type 11 on its way down at x 400, row 2."""
    m = world(level=6); at = [(2, 400), (1, 400), (3, 400), (2, 520), (2, 620), (4, 400)]; zs = [m.add_zombie(23, r) for r, _ in at]; n = 0
    for z, (_, c) in zip(zs, at): place(m, z, c)
    s = m.call(0x410BA0, 400, 300, 400000, 2, 11, eax=m.board) & 0xFFFFFFFF; m.put(s + 0x58, 1); m.put(s + 0x74, 0x7F); m.put(s + 0x84, 2); floats(m, s, x3c=0, x44=-8, x80=360)
    while s in m.projectiles() and not byte(m, s + 0x50) and n < 400: m.step(); n += 1
    return "lost by (row, x): " + ", ".join(f"{a}: {3000 - m.i32(z + 0xC8)}" for a, z in zip(at, zs))
def mower(arg):
    """A running mower of a kind in row 2 (water in level 21), with a zombie in a state."""
    level, kind, state = arg; m = world(level=level); m.call(0x40F0C0, m.board); z = m.add_zombie(0, 2); place(m, z, 300); m.put(z + 0x28, state); a = next(a for a in m.records(0x118, 0x48, 0x30) if m.i32(a + 0x14) == 2)
    m.put(a + 0x34, kind); m.put(a + 0x2C, 2); far = n = 0; hit = 'not '
    while not byte(m, a + 0x30) and n < 600: m.step(); n += 1; far = max(far, m.f32(a + 8)); hit = '' if m.i32(a + 0x20) > 25 else hit
    return f"gone after {n} at x {far:.0f}, zombie {hit}hit"
def rake_place(level):
    """Rows and columns of the rake in twelve tries."""
    seen = set()
    for i in range(12): m = world(level=level, seed=i); m.put(m.user + 0x24C, 1); m.call(0x40EE20, eax=m.board); seen |= {(m.i32(g + 0x10), m.i32(g + 0x14)) for g in m.records(0x134, 0xEC, 0x20) if m.u32(g + 8) == 11}
    return f"(column, row) {sorted(seen)}"
def rake_three(_):
    m = world(level=6); m.put(m.user + 0x24C, 1); m.call(0x40EE20, eax=m.board); r = next(g for g in m.records(0x134, 0xEC, 0x20) if m.u32(g + 8) == 11); zs = [m.add_zombie(0, m.i32(r + 0x14)) for _ in range(3)]
    for z in zs: place(m, z, m.f32(r + 0x24) + 60)
    m.step(400); return f"three at one spot, gone {[byte(m, z + 0xEC) or int(m.i32(z + 0xC8) <= 0) for z in zs]}"

CASES = [("picked up (type, x, y)", picked, [(4, 400, 300), (4, 700, 500), (5, 400, 300), (6, 400, 300), (1, 400, 300), (3, 700, 100)]), ("rake, zombie type", rake, [0, 4, 3]), ("crater", crater, [0]), ("vase next to a type 25, column", light, [4, 5]), ("grave", grave, [0]), ("last enemy dealt 50,000 in state", defeat, [87, 79, 80]), ("prize (type, mode, level)", burst, [(8, 0, 6), (18, 0, 6), (22, 0, 6), (8, 0, 50), (8, 51, 1), (18, 51, 1), (20, 60, 1)]),
         ("thrown (age, up speed, height)", lobbed, [(0, -3, 0), (0, -3, -60), (30, -3, 0), (30, .5, 0), (30, .5, -60)]), ("type 11", falling, [0]), ("mower (level, kind, zombie state)", mower, [(6, 0, 0), (6, 0, 3), (21, 0, 0), (21, 1, 0)]),
         ("rake in level", rake_place, [2, 6, 21]), ("rake", rake_three, [0])]
def run(job):
    i, arg = job
    try: return f"{CASES[i][0]} {arg}: {CASES[i][1](arg)}"
    except Exception as e: return f"{CASES[i][0]} {arg}: not run: {str(e)[:140]}"

if __name__ == "__main__":
    with ProcessPoolExecutor(4) as pool:
        for text in pool.map(run, [(i, a) for i, c in enumerate(CASES) for a in c[2]]): print(text)
