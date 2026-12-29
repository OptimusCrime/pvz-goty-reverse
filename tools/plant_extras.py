#!/usr/bin/env python3
"""Plants that act on something other than a plain walking zombie, each with what it needs, in the emulator.

  python tools/plant_extras.py [magnet|garlic|kelp|torch|umbrella|gold|cannon|chomper ...]
"""
import sys, time
from concurrent.futures import ProcessPoolExecutor

def world(level=11, seed=1, **more):
    from world import World
    m = World(level=level, random=seed, **more); m.put(m.board + 0x55B4, 1 << 30); return m
def zombie(m, kind, row, x, health=None):
    z = m.add_zombie(kind, row); m.put(z + 0x2C, float(x))
    if health: m.put(z + 0xC8, health, health)
    return z

def magnet(job):
    """The farthest place at which the item is taken, by row, then how long until the next."""
    kind = job; out = []; m = world(scene=1); p = m.add_plant(2, 2, 31); m.step(2); zs = {}
    for row in (2, 3, 4, 0):
        for eating in (0, 1):
            z = zombie(m, kind, row, 300); m.write(z + 0x51, bytes([eating])); kept = m.read(z, 0x168); plant = m.read(p, 0x14C); hits = []
            for x in range(-60, 800, 5):
                m.write(z, kept); m.write(p, plant); m.put(p + 0x3C, 1); m.put(z + 0x2C, float(x)); m.put(z + 8, x); m.call(0x468150, p)
                if m.i32(p + 0x3C) == 26: hits.append(x)
            m.write(p, plant); m.write(z, kept); m.write(z + 0xEC, b"\1"); m.step(1)
            out.append(f"row {row - 2:+}{' biting' if eating else ''}: {f'{hits[0]} to {hits[-1]}' if hits else 'never'}")
    m = world(scene=1); p = m.add_plant(2, 2, 31); z = zombie(m, kind, 2, 300); began = None; after = None; states = []
    for n in range(1, 1700):
        m.step(); s = m.i32(p + 0x3C)
        if not states or states[-1][1] != s: states.append((n, s))
        if m.read(z + 0xEC, 1)[0] or m.f32(z + 0x2C) < 250: m.put(z + 0x2C, 300.0)
        if len(states) > 3 and states[-1][1] == 1: break
    return f"magnet, zombie {kind}: taken at x {', '.join(out)} (plant at x {m.i32(p + 8)}); states {states[:5]}"
def garlic(seed):
    m = world(scene=0, level=9, seed=seed); p = m.add_plant(2, 2, 36); z = zombie(m, 0, 2, m.i32(p + 8) + 30, 100000); log = []; last = (2, m.i32(p + 0x40), 0)
    for n in range(1, 700):
        m.step(); now = (m.i32(z + 0x1C), m.i32(p + 0x40), m.read(z + 0x51, 1)[0])
        if now[0] != last[0] or now[2] != last[2]: log.append(f"{n}: row {now[0]}, plant {now[1]}, bites {now[2]}, counter {m.i32(z + 0xC0)}")
        last = now
    return "garlic: " + "; ".join(log[:7])
def kelp(kind):
    m = world(level=22); p = m.add_plant(3, 2, 19); z = zombie(m, kind, 2, 450, 5000); start = None
    for n in range(1, 1500):
        m.step()
        if start is None and m.i32(p + 0x3C) == 0x22: start = (n, round(m.f32(z + 0x2C)))
        if m.read(p + 0x141, 1)[0] or m.read(z + 0xEC, 1)[0]: return f"kelp at x {m.i32(p + 8)}, zombie {kind}: grabs at update {start}, both gone at {n}: plant {m.read(p + 0x141, 1)[0]}, zombie of 5,000 health {m.read(z + 0xEC, 1)[0]}"
    return f"kelp, zombie {kind}: nothing, zombie ends at {m.f32(z + 0x2C):.0f}"
def torch(kind):
    m = world(scene=0, level=9); m.add_plant(1, 2, kind); m.add_plant(3, 2, 22); z = zombie(m, 0, 2, 600, 100000); y = zombie(m, 0, 2, 640, 100000); kinds = {}; hits = []; last = [100000, 100000]
    for n in range(1, 900):
        m.step()
        for a in m.projectiles(): kinds.setdefault(m.u32(a + 0x90), []).append(m.i32(a + 0x5C))
        for i, q in enumerate((z, y)):
            h = m.i32(q + 0xC8)
            if h != last[i]: hits.append((n, "first" if i == 0 else "second", last[i] - h)); last[i] = h
            m.put(q + 0x2C, 600.0 + 40 * i)
    return f"torch before type {kind}: projectile types {sorted({tuple(dict.fromkeys(k)) for k in kinds.values()})}, hits {hits[:6]}"
def umbrella(column):
    m = world(scene=4, level=41); u = m.add_plant(0, 2, 33); u = m.add_plant(1, 2, 33) if False else u
    for c in range(1, 6): m.add_plant(c, 2, 33)
    target = m.add_plant(2, 2, 3); q = m.add_plant(column, 2, 37); z = zombie(m, 20, 2, 0); m.put(z + 0x80, 2); m.f = 0; y0 = m.i32(target + 0x40); log = []; last = None
    for n in range(1, 1500):
        m.step(); s = (m.i32(z + 0x28), m.i32(q + 0x3C))
        if s != last: log.append((n, *s)); last = s
        if m.read(z + 0xEC, 1)[0]: log.append((n, "zombie gone")); break
        if m.read(target + 0x141, 1)[0]: log.append((n, "plant gone")); break
    return f"umbrella in column {column}, bungee over column {m.i32(z + 0x80)}: (update, zombie state, umbrella state) {log}"
def gold(count):
    m = world(scene=1); p = m.add_plant(4, 2, 45); got = []; coins = [m.call(0x40FF90, 100 + 90 * i, 150 + 50 * (i % 5), 1 + i % 3, 3, ecx=m.board) & 0xFFFFFFFF for i in range(count)]; money = m.i32(m.user + 0x54); states = []
    for n in range(1, 1600):
        m.step(); v = m.i32(m.user + 0x54); s = m.i32(p + 0x3C)
        if v != money: got.append((n, v - money)); money = v
        if not states or states[-1][1] != s: states.append((n, s))
    return f"gold magnet, {count} coins lying: money {got}, states {states[:8]}, coins left {len(m.coins())}"
def cannon(seed):
    m = world(scene=0, level=9, seed=seed); p = m.add_plant(1, 2, 47); states = []; zs = [zombie(m, 0, r, x, 100000) for r in range(5) for x in (300, 400, 440, 480, 520, 560, 600, 700)]; fired = 0; out = []
    at = [(m.i32(z + 0x1C), m.f32(z + 0x2C)) for z in zs]
    for n in range(1, 1500):
        m.step(); s = m.i32(p + 0x3C)
        for z, (r, x) in zip(zs, at): m.put(z + 0x2C, x)
        if not states or states[-1][1] != s: states.append((n, s))
        if s == 37 and not fired: fired = n; m.call(0x46D1F0, 500, 330, eax=p)
        hit = [(r, int(x), 100000 - m.i32(z + 0xC8)) for z, (r, x) in zip(zs, at) if m.i32(z + 0xC8) < 100000]
        if hit: out = hit; break
    return f"cannon: states {states}, fired at {fired}, hits at {n}: {out}"
def chomper(kind):
    m = world(scene=0, level=9); p = m.add_plant(2, 2, 6); z = zombie(m, kind, 2, 420); states = []; h = m.i32(z + 0xC8)
    for n in range(1, 6500):
        m.step(); s = m.i32(p + 0x3C)
        if not states or states[-1][1] != s: states.append((n, s, m.i32(p + 0x54), round(m.f32(z + 0x2C)) if not m.read(z + 0xEC, 1)[0] else "eaten"))
        if m.read(p + 0x141, 1)[0]: states.append((n, "plant gone")); break
        if len(states) > 3 and s == 1: break
    return f"chomper, zombie {kind}: (update, state, counter, zombie x) {states}, health {h} to {m.i32(z + 0xC8)}"
JOBS = {"magnet": (magnet, (4, 6, 7, 15, 17, 18, 21, 0)), "garlic": (garlic, (1, 2, 3)), "kelp": (kelp, (0, 11, 14)), "torch": (torch, (0, 5, 7, 40)), "umbrella": (umbrella, (1, 3, 4)), "gold": (gold, (3, 7)), "cannon": (cannon, (1, 2)), "chomper": (chomper, (0, 4, 23, 12))}
def job(j): 
    try: return JOBS[j[0]][0](j[1])
    except Exception as e: return f"{j}: {str(e)[:200]}"

if __name__ == "__main__":
    began = time.time(); names = sys.argv[1:] or list(JOBS)
    with ProcessPoolExecutor(10) as pool:
        for line in pool.map(job, [(n, a) for n in names for a in JOBS[n][1]]): print(line, flush=True)
    print(f"{time.time() - began:.0f} s")
