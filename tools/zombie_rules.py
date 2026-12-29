#!/usr/bin/env python3
"""Single rules about enemies, each run in the emulator on a small set-up.

  python tools/zombie_rules.py
"""
from collections import Counter
from concurrent.futures import ProcessPoolExecutor

def world(level=6, seed=1):
    from world import World
    m = World(level=level, random=seed); m.put(m.board + 0x55B4, 1 << 30); return m
def place(m, z, x): import struct; m.write(z + 0x2C, struct.pack("<f", x)); m.put(z + 8, int(x))
def byte(m, a): return m.read(a, 1)[0]
def x(m, z): import struct; return round(struct.unpack("<f", m.read(z + 0x2C, 4))[0], 1)

def biting(slowed):
    m = world(); p = m.add_plant(3, 2, 3); z = m.add_zombie(0, 2); place(m, z, 270)
    while not byte(m, z + 0x51): m.step()
    if slowed: m.put(z + 0xAC, 5000)
    before = m.i32(p + 0x40); m.step(200); return f"plant lost {before - m.i32(p + 0x40)} health in 200 updates"
def turned(_):
    m = world(); p = m.add_plant(3, 2, 12); m.write(p + 0x143, b"\0"); z = m.add_zombie(0, 2); place(m, z, 300); n = 0
    while not byte(m, z + 0xB8) and n < 1500: m.step(); n += 1
    a = x(m, z); m.step(100); return f"changed sides {byte(m, z + 0xB8)}, plant gone {byte(m, p + 0x141)}, x {a} -> {x(m, z)}"
def jump(job):
    kind, plant = job; m = world(); p = m.add_plant(4, 2, plant); z = m.add_zombie(kind, 2); place(m, z, 520); states = [m.i32(z + 0x28)]; lowest = 999
    for n in range(1200):
        m.step()
        if byte(m, z + 0xEC): break
        if m.i32(z + 0x28) != states[-1]: states.append(m.i32(z + 0x28))
        if byte(m, z + 0x51): break
    return f"states {states}, eats {byte(m, z + 0x51)} at x {x(m, z)}"
def bungee(suns):
    out = Counter()
    for seed in range(12):
        m = world(seed=seed); [m.add_plant(0, r, 1) for r in range(suns)]; m.add_plant(4, 2, 3)
        zs = [m.add_zombie(20, 0) for _ in range(4)]
        for z in zs:
            if byte(m, z + 0xEC): out["gone at once"] += 1
            else:
                c, r = m.i32(z + 0x80), m.i32(z + 0x1C); out["type 1" if c == 0 and r < suns else "type 3" if (c, r) == (4, 2) else "empty square"] += 1
    return dict(out)
def umbrella(there):
    m = world(); p = m.add_plant(4, 2, 0); there and m.add_plant(5, 2, 37); z = m.add_zombie(20, 0); m.put(z + 0x80, 4); m.put(z + 0x1C, 2); place(m, z, 360)
    for n in range(3000):
        m.step()
        if byte(m, z + 0xEC): break
    return f"plant gone {byte(m, p + 0x141)}, it left after {n}"
def fire(kind):
    m = world(); z = m.add_zombie(kind, 2); place(m, z, 500); h = m.i32(z + 0xC8); m.call(0x547660, ecx=z); return f"health {h} -> {m.i32(z + 0xC8)}, state {m.i32(z + 0x28)}, gone {byte(m, z + 0xEC)}"
def mower(kind):
    m = world(); z = m.add_zombie(kind, 2); place(m, z, 500); m.call(0x5472C0, eax=z); return f"state {m.i32(z + 0x28)}, gone {byte(m, z + 0xEC)}"
def dancers(what):
    m = world(); z = m.add_zombie(8, 2); 
    for n in range(1500):
        m.step()
        if sum(m.i32(a + 0x24) == 9 for a in m.zombies()) == 4: break
    m.step(300); group = m.zombies(); one = next(a for a in group if m.i32(a + 0x24) == 9); m.put(one + 0xAC if what == "one slowed" else one + 0xB4, 3000); before = {a: x(m, a) for a in group}; m.step(200)
    return "moved in 200 updates: " + ", ".join(f"type {m.i32(a + 0x24)}{'*' if a == one else ''} {before[a] - x(m, a):.0f}" for a in group)

CASES = [("biting", biting, [0, 1]), ("type 12 eaten", turned, [0]), ("jump (type, plant)", jump, [(3, 3), (3, 23), (18, 3), (18, 23)]), ("type 20 with so many of type 1", bungee, [0, 1, 2, 4]),
         ("type 20 beside a type 37", umbrella, [0, 1]), ("burnt", fire, [0, 4, 7, 12, 16, 17, 22, 23, 32]), ("mown", mower, [0, 3, 12, 17, 22, 23]), ("dance group", dancers, ["one slowed", "one frozen"])]

def run(job):
    i, arg = job
    try: return job, CASES[i][1](arg)
    except Exception as e: return job, "not run: " + str(e)[:110]

if __name__ == "__main__":
    with ProcessPoolExecutor(14) as pool:
        for (i, arg), text in pool.map(run, [(i, a) for i, c in enumerate(CASES) for a in c[2]]): print(f"{CASES[i][0]} {arg}: {text}")
