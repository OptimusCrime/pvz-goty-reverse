#!/usr/bin/env python3
"""Zombies that do more than bite: their projectiles, blows, throws and ice against a few plants, in the emulator.

  python tools/zombie_attacks.py [type ...]
"""
import sys, time
from concurrent.futures import ProcessPoolExecutor

def run(job):
    kind, seed, how = job; from world import World
    try:
        m = World(level=9, random=seed); m.put(m.board + 0x55B4, 1 << 30); log = []; row = 2
        plants = {}
        for c, r in ((1, 2), (3, 2), (5, 2), (3, 1), (3, 3)):
            p = m.add_plant(c, r, 3); m.put(p + 0x40, 100000, 100000); plants[c, r] = p
        z = m.add_zombie(kind, row); full = m.i32(z + 0xC8)
        if how == "hurt": m.put(z + 0xC8, full // 2 - 100)
        seen = {m.u32(z + 0x164)}; shots = set(); h = {k: 100000 for k in plants}; state = None; hits = {}; ice = None
        for n in range(1, 6001):
            m.step()
            s = m.i32(z + 0x28); gone = m.read(z + 0xEC, 1)[0]
            if s != state and not gone: log.append(f"{n}: state {s} at {m.f32(z + 0x2C):.0f}"); state = s
            if n % 5 == 0:
                for q in m.zombies():
                    i = m.u32(q + 0x164)
                    if i not in seen: seen.add(i); log.append(f"{n}: new zombie {m.i32(q + 0x24)} row {m.i32(q + 0x1C)} at {m.f32(q + 0x2C):.0f}, state {m.i32(q + 0x28)}")
                for a in m.projectiles():
                    i = m.u32(a + 0x90)
                    if i not in shots:
                        shots.add(i)
                        if len(shots) < 9: log.append(f"{n}: projectile {m.i32(a + 0x5C)} moves {m.i32(a + 0x58)} from {m.f32(a + 0x30):.0f}")
            for k, p in plants.items():
                if m.read(p + 0x141, 1)[0] or m.read(p + 0x142, 1)[0]:  # gone, or squashed (gone 500 later)
                    if h[k]: log.append(f"{n}: plant {k} {'gone' if m.read(p + 0x141, 1)[0] else 'squashed'}, zombie at {m.f32(z + 0x2C):.0f}"); h[k] = 0
                    continue
                v = m.i32(p + 0x40)
                if v != h[k]:
                    d = h[k] - v; hits[k, d] = hits.get((k, d), 0) + 1
                    if hits[k, d] <= 2: log.append(f"{n}: plant {k} loses {d}")
                    h[k] = v
            if gone: log.append(f"{n}: zombie gone"); break
            if m.lost: log.append(f"{n}: through"); break
        return f"type {kind} {how}, start {seed}, health {full}: " + "; ".join(log[:34]) + f" | hits {hits}, shots {len(shots)}, ice edge {m.i32(m.board + 0x624 + 8)} timer {m.i32(m.board + 0x63C + 8)}"
    except Exception as e: return f"type {kind}: {str(e)[:300]}"
JOBS = [(12, 1, ""), (22, 1, ""), (23, 1, ""), (23, 1, "hurt"), (23, 2, "hurt"), (32, 1, "hurt"), (24, 1, ""), (15, 1, ""), (15, 2, ""), (26, 1, ""), (28, 1, ""), (29, 1, ""), (30, 1, ""), (17, 1, "")]
if __name__ == "__main__":
    began = time.time(); only = [int(a) for a in sys.argv[1:]]
    with ProcessPoolExecutor(12) as pool:
        for line in pool.map(run, [j for j in JOBS if not only or j[0] in only]): print(line, flush=True)
    print(f"{time.time() - began:.0f} s")
