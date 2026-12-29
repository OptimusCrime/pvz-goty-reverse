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

def sled(mode):
    from world import World
    m = World(mode=mode, random=1); m.begin(); z = None; old = {}; said = []
    for n in range(9000):
        m.step(26 if z is None else 1)
        for a in m.zombies():
            if m.i32(a + 0x24) != 13: continue
            z = z or a; s = m.i32(a + 0x28); team = [z] + [b for b in m.zombies() if m.u32(b + 0xF0) and m.i32(b + 0x24) == 13]
            if old.get(a) != s and a == z: said.append((n, s, m.i32(z + 0x68), f"x {x(m, z):.0f}", "items " + " ".join(str(m.i32(b + 0xD0)) for b in team)))
            old[a] = s
        if z and old[z] == 0: break
    first = said[0][0]; return "(update, state, countdown) of the first: " + "; ".join(f"{n - first} {s} {t} {w} {i}" for n, s, t, w, i in said)

def headless(kind):
    m = world(level=25 if kind < 0 else 9); z = m.add_zombie(19 if kind < 0 else kind, 2); full = m.i32(z + 0xCC); m.put(z + 0xC8, full // 4); m.write(z + 0xBA, b"\0"); drops = Counter(); last = full // 4
    for n in range(300):
        m.step(); h = m.i32(z + 0xC8); last != h and drops.update([last - h]); last = h
        if m.i32(z + 0x28) == 1 or byte(m, z + 0xEC): break
    return f"full health {full}, points at a time {dict(drops)} in {n + 1} updates"
def shot(job):
    kind, flags = job; m = world(level=10); z = m.add_zombie(kind, 2); place(m, z, 700); m.call(0x5462A0, 5000, ecx=z, eax=flags); n = 0
    while not byte(m, z + 0xEC) and n < 1000: m.step(); n += 1
    return f"gone after {n}"
def ladder(speed):
    import struct; m = world(level=9); p = m.add_plant(3, 2, 3); z = m.add_zombie(0, 2); m.call(0x40C420, 3, eax=m.board, edi=2); place(m, z, 285); m.put(z + 0x64, 6); m.write(z + 0x34, struct.pack("<f", speed)); m.write(z + 0x84, struct.pack("<f", 20)); a = x(m, z); m.step(20)
    return f"height {m.i32(z + 0x64)}, up {struct.unpack('<f', m.read(z + 0x84, 4))[0]:.0f}, x {a} -> {x(m, z)}"
def meter(behind):
    m = world(level=9); m.put(m.board + 0x5594, 10); m.put(m.board + 0x55B8, 1 << 30); m.put(m.board + 0x5628, 0); m.step(1000); end = m.i32(m.board + 0x5628)
    m.put(m.board + 0x5628, end - behind); m.step(40); return f"{end - behind} -> {m.i32(m.board + 0x5628)} in 40 updates, goes to {end}"
def boss(job):
    level, mode = job; from world import World
    m = World(level=level, mode=mode, random=3); m.begin(); [m.put(m.add_plant(c, r, 3) + 0x40, 1 << 30) for c in (5, 6) for r in range(5)]; z = next(a for a in m.zombies() if m.i32(a + 0x24) == 25); seen = []; state = None
    for n in range(1, 16001):
        if n == 1000: m.put(z + 0xC8, m.i32(z + 0xCC) * 7 // 10)  # stage 1 from here
        m.step(); s = m.i32(z + 0x28)
        if s != state and s in (81, 82, 85): seen.append(f"{n}: {s}, stomp counter {m.i32(z + 0x138)}, van or bungees {m.i32(z + 0x134)}")
        state = s; n % 200 or [m.write(a + 0xEC, b"\1") for a in m.zombies() if m.i32(a + 0x24) not in (20, 25)]  # nobody gets through
    before = set(m.coins()); m.write(z + 0xBA, b"\0"); [m.write(a + 0xEC, b"\1") for a in m.zombies() if a != z]; m.call(0x544900, z)
    return "; ".join(seen) + f" | reward {[m.i32(c + 0x58) for c in m.coins() if c not in before]}"

CASES = [("biting", biting, [0, 1]), ("type 12 eaten", turned, [0]), ("jump (type, plant)", jump, [(3, 3), (3, 23), (18, 3), (18, 23)]), ("type 20 with so many of type 1", bungee, [0, 1, 2, 4]),
         ("type 20 beside a type 37", umbrella, [0, 1]), ("burnt", fire, [0, 4, 7, 12, 16, 17, 22, 23, 32]), ("mown", mower, [0, 3, 12, 14, 16, 17, 19, 20, 22, 23, 24, 32]), ("dance group", dancers, ["one slowed", "one frozen"]),
         ("no head (-1: type 19 in level 25)", headless, [0, 2, 19, 23, -1]), ("machine shot (type, damage flags)", shot, [(12, 0), (12, 0x20), (22, 0), (22, 0x20)]), ("climbing at speed", ladder, [0.2, 0.7]),
         ("type 13, mode", sled, [28]), ("meter, pixels behind", meter, [4, 60]), ("type 25 from stage 1 on (level, mode)", boss, [(50, 0), (50, 35)])]

def run(job):
    i, arg = job
    try: return job, CASES[i][1](arg)
    except Exception as e: return job, "not run: " + str(e)[:110]

if __name__ == "__main__":
    with ProcessPoolExecutor(4) as pool:
        for (i, arg), text in pool.map(run, [(i, a) for i, c in enumerate(CASES) for a in c[2]]): print(f"{CASES[i][0]} {arg}: {text}")
