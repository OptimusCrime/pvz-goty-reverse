#!/usr/bin/env python3
"""Rules of the loose objects: coins after they are picked up, rakes, craters, light on vases, mowers in water. Run in the emulator.

  python tools/object_rules.py
"""
from concurrent.futures import ProcessPoolExecutor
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
    from world import World
    m = World(level=50, random=1); m.begin(); z = next(a for a in m.zombies() if m.i32(a + 0x24) == 25); n = 0
    while m.i32(z + 0x28) != state and n < 20000: m.step(5); n += 5
    m.call(0x5462A0, 50000, ecx=z, eax=0); out = [f"others {len(m.zombies()) - 1}"]; last = None
    for i in range(500):
        now = m.i32(z + 0x28), m.i32(z + 0xC8), len(m.zombies()) - 1, byte(m, z + 0xEC)
        if now != last: out.append(f"{5 * i}: state {now[0]} health {now[1]} others {now[2]}{' gone' if now[3] else ''}"); last = now
        if now[3]: break
        m.step(5)
    return f"from update {n}: " + "; ".join(out[:14])

CASES = [("picked up (type, x, y)", picked, [(4, 400, 300), (4, 700, 500), (5, 400, 300), (6, 400, 300), (1, 400, 300), (3, 700, 100)]), ("rake, zombie type", rake, [0, 4, 3]), ("crater", crater, [0]), ("vase next to a type 25, column", light, [4, 5]), ("grave", grave, [0]), ("last enemy dealt 50,000 in state", defeat, [87, 79, 80])]
def run(job):
    i, arg = job
    try: return f"{CASES[i][0]} {arg}: {CASES[i][1](arg)}"
    except Exception as e: return f"{CASES[i][0]} {arg}: not run: {str(e)[:140]}"

if __name__ == "__main__":
    with ProcessPoolExecutor(8) as pool:
        for text in pool.map(run, [(i, a) for i, c in enumerate(CASES) for a in c[2]]): print(text)
