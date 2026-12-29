#!/usr/bin/env python3
"""Measure coins, sun and lawnmowers in the emulator.

  python tools/pickups.py        writes re/pickups.csv
"""
import csv, struct, sys
from concurrent.futures import ProcessPoolExecutor

def fresh(level=4):
    from world import World
    m = World(level=level); m.put(m.board + 0x55B4, 1 << 30); m.put(m.board + 0x5538, 1 << 30); return m
def coin(m, x, y, kind, motion): return m.call(0x40FF90, x, y, kind, motion, ecx=m.board) & 0xFFFFFFFF

def worth(kind):
    """Sun and money before and after the collecting routine 0x4346f0."""
    m = fresh(); player = m.u32(m.app + 0x94C); m.put(m.board + 0x5578, 1000); c = coin(m, 400, 300, kind, 0); money = m.i32(player + 0x54)
    m.call(0x4346F0, eax=c); return ["worth", kind, f"sun {m.i32(m.board + 0x5578) - 1000:+}, money {m.i32(player + 0x54) - money:+}"]

def fall(job):
    """Path of a coin nobody touches."""
    kind, motion = job; m = fresh(); c = coin(m, 400, 100, kind, motion); ident = m.u32(c + 0xD0); n = 0; still = None; last = None; marks = []
    while m.u32(c + 0xD0) == ident and not m.read(c + 0x38, 1)[0] and n < 5000:
        m.step(); n += 1; at = (round(m.f32(c + 0x24), 2), round(m.f32(c + 0x28), 2))
        if at != last: still = n
        if n in (1, 10, 50, 100): marks.append(f"{n}: {at[0]:.0f},{at[1]:.1f}")
        if m.read(c + 0x50, 1)[0]: return ["fall", f"{kind} moving {motion}", f"{' '.join(marks)}; picked up by itself after {n}"]
        last = at
    return ["fall", f"{kind} moving {motion}", f"{' '.join(marks)}; at rest after {still} at {last[0]:.0f},{last[1]:.0f}; " + (f"gone after {n}" if n < 5000 else "still there after 5000")]

def mower(job):
    """Lawnmowers: where they stand, what starts one, how fast it goes, what it does to zombies on its way."""
    level, job_row = job
    m = fresh(level); player = m.u32(m.app + 0x94C); m.put(player + 0x244, 1); m.put(player + 0x248, 1); m.call(0x40F0C0, m.board)  # pool and roof mowers bought
    block, used = m.u32(m.board + 0x118), m.u32(m.board + 0x11C); out = [f"{used} made"]
    w = [block + 0x48 * i for i in range(used)]
    out.append("row/kind/x/state " + " ".join(f"{m.i32(a + 0x14)}/{m.i32(a + 0x34)}/{m.f32(a + 8):.0f}/{m.i32(a + 0x2C)}" for a in w))
    for a in w: m.write(a + 8, struct.pack("<f", -21.0)); m.write(a + 0x31, b"\1")  # where the intro leaves them
    a = w[1] if job_row is None else w[job_row]; row = m.i32(a + 0x14); z = [m.add_zombie(0, row) for _ in range(2)]; m.write(z[0] + 0x2C, struct.pack("<f", 60)); m.write(z[1] + 0x2C, struct.pack("<f", 500)); start = None; xs = []
    for n in range(1, 1500):
        m.step()
        if start is None and m.i32(a + 0x2C) == 2: start = n; out.append(f"starts with the zombie at x {m.f32(z[0] + 0x2C):.0f}")
        if start: xs.append(m.f32(a + 8))
        if m.read(a + 0x30, 1)[0]: break
    if start: out.append(f"speed right after the start {xs[1] - xs[0]:.2f}, later {xs[80] - xs[79]:.2f}; gone after {n - start} at x {xs[-1]:.0f}; zombies left {len(m.zombies())}")
    return ["mower", level, "; ".join(out)]

def job(j):
    try: return j[0](j[1])
    except Exception as e: return [j[0].__name__, j[1], f"stopped: {str(e)[:220]}"]

if __name__ == "__main__":
    jobs = [(worth, k) for k in range(1, 28)] + [(fall, (k, v)) for k, v in [(4, v) for v in range(8)] + [(k, 3) for k in range(1, 28)]] + [(mower, l) for l in ((4, 1), (11, 1), (21, 1), (21, 2), (31, 1), (41, 1))]
    with ProcessPoolExecutor(12) as pool: rows = list(pool.map(job, jobs))
    with open("re/pickups.csv", "w", newline="", encoding="utf-8") as h: w = csv.writer(h, lineterminator="\n"); w.writerow(("kind", "number", "measured")); w.writerows(rows)
    for r in rows: print(*r)
