#!/usr/bin/env python3
"""What the last zombie of a level leaves, run in the emulator for every level and mode, before and after the first win.

  python tools/last_zombie.py          print, grouped
"""
from collections import defaultdict
from concurrent.futures import ProcessPoolExecutor

REWARD = 0x544900

def run(job):
    level, mode, finished = job
    try:
        from world import World
        m = World(level=level, mode=mode, rounds=finished); b = m.board; m.put(b + 0x5594, m.i32(b + 0x557C)); m.put(b + 0x55B4, 0)
        for z in m.zombies(): m.write(z + 0xEC, b"\1")
        z = m.add_zombie(0, 1); m.write(z + 0xBA, b"\0")  # its head is off by then
        before = set(m.coins()); m.call(REWARD, z)
        return job, (tuple(m.i32(c + 0x58) for c in m.coins() if c not in before), m.i32(b + 0x5618), m.i32(b + 0x561C), m.read(b + 0x5624, 1)[0])
    except Exception as e: return job, ("not run: " + str(e)[:60],)

if __name__ == "__main__":
    jobs = [(n, 0, r) for r in (0, 1) for n in range(1, 51)] + [(11, k, 1) for k in range(1, 73)]
    same = defaultdict(list)
    with ProcessPoolExecutor(14) as pool:
        for (level, mode, finished), out in pool.map(run, jobs, chunksize=4): same["mode" if mode else "level, later" if finished else "level, first adventure", out].append(mode or level)
    print("left (coin types), fade out (0x5618), next round (0x561c), reward given (0x5624)")
    for (what, out), names in same.items(): print(what, names, "->", *out)
