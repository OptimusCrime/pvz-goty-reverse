#!/usr/bin/env python3
"""States of single plants and zombies in the emulator: when each begins and what its countdown is, for those the long tables leave out.

  python tools/state_rules.py
"""
import struct
from concurrent.futures import ProcessPoolExecutor

def world(level):
    from world import World
    m = World(level=level, random=1); m.put(m.board + 0x55B4, 1 << 30); return m
def at(m, z, x): m.write(z + 0x2C, struct.pack("<f", float(x))); m.put(z + 8, x)

def follow(m, state, count, gone, steps, more=lambda: ""):
    old, out = None, []
    for n in range(steps):
        if m.read(gone, 1)[0]: out.append(f"{n} gone"); break
        s = m.i32(state)
        if s != old: out.append(f"{n} {s} ({m.i32(count)}){more()}"); old = s
        m.step()
    return "; ".join(out)

def plant(job):
    level, kind, enemy, steps = job; m = world(level); p = m.add_plant(3, 2, kind)
    if enemy: at(m, m.add_zombie(enemy[0], 2), enemy[1])
    return follow(m, p + 0x3C, p + 0x54, p + 0x141, steps)

def zombie(job):
    level, kind, x, what, steps = job; m = world(level); row = 2; z = m.add_zombie(kind, row); at(m, z, x)
    if what == "plant": m.add_plant(3, row, 3)
    if what == "magnet": m.add_plant(5, row, 31)
    if what == "half": m.put(z + 0xC8, m.i32(z + 0xC8) // 2 - 10)
    return follow(m, z + 0x28, z + 0x68, z + 0xEC, steps, lambda: f" x {m.f32(z + 0x2C):.0f}")

def child(job):
    """The zombie another one brings: states of the first of them."""
    level, kind, x, what, steps = job; m = world(level); z = m.add_zombie(kind, 2); at(m, z, x)
    if what == "half": m.put(z + 0xC8, m.i32(z + 0xC8) // 2 - 10)
    for n in range(steps):
        m.step(); new = [b for b in m.zombies() if b != z]
        if new: b = new[0]; return f"after {n + 1}: type {m.i32(b + 0x24)}: " + follow(m, b + 0x28, b + 0x68, b + 0xEC, 400, lambda: f" x {m.f32(b + 0x2C):.0f} height {m.f32(b + 0x84):.0f}")
    return "none came"

CASES = [("plant (level, type, zombie type and x)", plant, [(12, 9, None, 12300), (9, 4, None, 1800), (22, 19, (0, 330), 500), (9, 21, (0, 300), 260), (9, 46, (0, 300), 260), (9, 17, (0, 330), 400), (9, 6, (0, 330), 4500), (9, 6, (23, 360), 200), (42, 47, None, 800), (42, 33, None, 200), (22, 16, None, 200), (12, 31, (4, 420), 1700)]),
         ("zombie (level, type, x, with)", zombie, [(12, 17, 560, "magnet", 900), (9, 8, 640, "", 1200), (22, 14, 760, "", 2500), (22, 14, 760, "plant", 2500), (9, 23, 600, "half", 700), (9, 23, 405, "half", 20), (9, 23, 395, "half", 20), (22, 11, 760, "", 5000)]),
         ("brought by (level, type, x)", child, [(9, 8, 640, "", 1200), (9, 23, 600, "half", 700)])]

def run(job):
    i, arg = job
    try: return job, CASES[i][1](arg)
    except Exception as e: return job, "not run: " + str(e)[:110]

if __name__ == "__main__":
    with ProcessPoolExecutor(4) as pool:
        for (i, arg), text in pool.map(run, [(i, a) for i, c in enumerate(CASES) for a in c[2]]): print(f"{CASES[i][0]} {arg[:-1]}: {text}")
