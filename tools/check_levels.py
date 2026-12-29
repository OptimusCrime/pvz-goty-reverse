#!/usr/bin/env python3
"""Play every adventure level to its last wave in the emulator and compare the wave timing with re/waves.md.

  python tools/check_levels.py [alive|killed] [levels]
Two runs per level: nobody harms the zombies (they are taken off at x < 300 so that the level is not lost),
and every zombie loses all health 100 updates after it appears, so that waves come early.

When the countdown should stand still (levels 1, 35 and 50) the check is that it does. Level 15 has its own wave timing, only counted here.
"""
import sys, time
from concurrent.futures import ProcessPoolExecutor, as_completed

STILL = (1, 35, 50)  # nothing planted yet in the tutorial; vases; the last level

def run(job):
    level, kill = job; began = time.time(); from world import World
    m = World(level=level, random=1000 + level); m.begin(); b = m.board; waves = m.i32(b + 0x557C); starts = []; bad = []; seen = {}; pause = None; early = 0
    big = lambda w: level != 1 and ((w + 1) % 10 == 0 or (waves < 10 and w == waves - 1)); still = 0
    try:
        n = 0; last = m.i32(b + 0x55B4)
        while m.i32(b + 0x5594) < waves and n < 200000:
            done = m.step(50 - n % 50, watch=True); n += done; before = m.i32(m.before); w = m.i32(b + 0x5594); left = m.i32(b + 0x55B4)
            still = still + done if left == before and not m.i32(b + 0x55BC) else 0
            if still > 1500:
                if level not in STILL: bad.append(f"countdown stands still at {left}, wave {w}, after {n} updates")
                break
            if w != len(starts):
                starts.append(n); want = (4500, 4500) if big(w) and level != 5 else (750, 750) if level == 25 else (2500, 3099)
                if w < waves and level != 15 and not want[0] <= m.i32(b + 0x55B8) <= want[1]: bad.append(f"wave {w}: next after {m.i32(b+0x55B8)}, expected {want}")
            elif left == 200 and before > 201: early += 1; passed = m.i32(b + 0x55B8) - before; bad += [f"wave {w}: cut short after {passed}"] if passed < 400 else []
            if left == before and m.i32(b + 0x55BC) == 750: pause = n
            if n % 50 == 0:
                for z in m.zombies():
                    k = m.u32(z + 0x164); seen.setdefault(k, n)
                    if kill and n - seen[k] >= 100 or m.f32(z + 0x2C) < 300: m.write(z + 0xEC, b"\1")
    except Exception as e: bad.append(f"after {n} updates, wave {len(starts)}: {str(e)[:200]}")
    if level in STILL:
        if starts: bad.append("waves came")
    elif len(starts) < waves and not bad: bad.append(f"only {len(starts)} of {waves} waves after {n}")
    return level, kill, waves, n, early, len(seen), m.lost, bad, time.time() - began

if __name__ == "__main__":
    total = 0; kinds = (0, 1)
    args = sys.argv[1:]
    if args[:1] in (["alive"], ["killed"]): kinds = (int(args.pop(0) == "killed"),)
    levels = [int(a) for a in args] or list(range(1, 51)); jobs = sorted(((l, k) for l in levels for k in kinds), key=lambda j: (j[1], -((j[0] - 1) % 10)))
    with ProcessPoolExecutor(min(14, len(jobs))) as pool:
        for f in as_completed([pool.submit(run, j) for j in jobs]):
            level, kill, waves, n, early, zombies, lost, bad, took = f.result(); total += bool(bad)
            print(f"{'DIFF' if bad else 'ok  '} level {level}{' killed' if kill else ''}: {waves} waves, {n} updates, {early} early, {zombies} zombies, lost {lost}, {took:.0f} s", *bad[:3], sep="\n   ", flush=True)
    print("PASS" if not total else f"{total} runs DIFFERENT"); sys.exit(bool(total))
