#!/usr/bin/env python3
"""Single rules about plants, each run in the emulator on a small set-up.

  python tools/plant_rules.py
"""
from concurrent.futures import ProcessPoolExecutor
from zombie_rules import byte, place, world, x
SQUISH, BLOW, BURN_ROW, SLEEP, REMOVE = 0x468F60, 0x46CA00, 0x46C900, 0x464B70, 0x46DE50

def crushed(kind):
    m = world(); p = m.add_plant(3, 2, kind); kind == 4 and m.put(p + 0x3C, 2); m.write(p + 0x143, b"\0"); z = m.add_zombie(0, 2); place(m, z, 300); m.call(SQUISH, p); gone = byte(m, p + 0x141); left = 0
    while not byte(m, p + 0x141) and left < 900: m.step(); left += 1
    return f"flat {byte(m, p + 0x142)}, went off at once {gone}, record gone after {left}, zombie health {m.i32(z + 0xC8)} state {m.i32(z + 0x28)} gone {byte(m, z + 0xEC)}"
def cars(kind):
    m = world(); p = m.add_plant(3, 2, kind); n = 0; m.write(p + 0x143, b"\0")
    while not byte(m, p + 0x141) and n < 12: z = m.add_zombie(12, 2); place(m, z, 280); m.call(0x465010, p, 0x20); n += 1; m.write(z + 0xEC, b"\1")
    return f"health {m.i32(p + 0x40)}, gone after {n} of type 12"
def fire(_):
    m = world(); p = m.add_plant(0, 2, 20); a = m.add_zombie(0, 2); b = m.add_zombie(0, 3); c = m.add_zombie(23, 2); [place(m, z, 600) for z in (a, b, c)]; m.put(m.board + 0x624 + 8, 500); m.put(m.board + 0x63C + 8, 3000)
    for n in range(140): m.step()
    return f"own row gone {byte(m, a + 0xEC)}, next row gone {byte(m, b + 0xEC)}, type 23 health {m.i32(c + 0xC8)}, ice time {m.i32(m.board + 0x63C + 8)}"
def blow(_):
    m = world(); p = m.add_plant(0, 2, 27); a = m.add_zombie(16, 1); b = m.add_zombie(0, 1); place(m, a, 600); place(m, b, 600); m.call(BLOW, p); m.step(100); return f"type 16 at x {x(m, a)} gone {byte(m, a + 0xEC)}, type 0 at x {x(m, b)}, fog {m.i32(m.board + 0x5EC)}"
def sleeping(level):
    m = world(level); out = []
    for i, k in enumerate((8, 9, 10, 12, 13, 14, 15, 31, 42)): p = m.add_plant(i, 2, k); out.append(f"{k}:{byte(m, p + 0x143)}")
    return "asleep " + " ".join(out)
def shots(kind):
    m = world(); p = m.add_plant(3, 2, kind); m.write(p + 0x143, b"\0"); z = m.add_zombie(23, 2); place(m, z, 700); z = m.add_zombie(23, 2); kind == 28 and place(m, z, 20); m.put(p + 0x58, 1); seen = {}; n = 0
    for n in range(190):
        m.step()
        for s in m.projectiles(): seen.setdefault(m.u32(s + 0x90), (n, m.i32(s + 0x5C), m.i32(s + 0x58)))
    return "shots (update, kind, way of moving) " + str(sorted(seen.values()))

CASES = [("crushed type", crushed, [3, 20, 2, 15, 14, 4]), ("driven over type", cars, [21, 46]), ("type 20", fire, [0]), ("type 27", blow, [0]), ("level", sleeping, [6, 16]), ("one round of type", shots, [0, 7, 40, 28, 18])]
def run(job):
    i, arg = job
    try: return job, CASES[i][1](arg)
    except Exception as e: return job, "not run: " + str(e)[:110]

if __name__ == "__main__":
    with ProcessPoolExecutor(4) as pool:
        for (i, arg), text in pool.map(run, [(i, a) for i, c in enumerate(CASES) for a in c[2]]): print(f"{CASES[i][0]} {arg}: {text}")
