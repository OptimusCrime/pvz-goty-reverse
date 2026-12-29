#!/usr/bin/env python3
"""Where each plant may be placed and what a fallen zombie leaves, measured by calling the original's own routines: re/planting.csv, re/drops.csv.

  python tools/rules.py
Planting: the answer of 0x411520 (0 = allowed) for every type in every situation. Drops: 0x420960 for the random numbers 0 to 29,999;
the borders between outcomes are searched, so the chances are exact as long as one outcome fills one unbroken range.
"""
import csv, sys
from concurrent.futures import ProcessPoolExecutor
from inventory import RE
from puzzles import make
# name, level (sets the scene), column, row, what stands or lies there
PLACES = [("grass", 1 + 9, 3, 2, ()), ("night grass", 12, 3, 2, ()), ("water", 22, 3, 2, ()), ("water with 16", 22, 3, 2, (16,)), ("roof", 42, 6, 2, ()), ("roof with 33", 42, 6, 2, (33,)), ("grass with 33", 10, 3, 2, (33,)),
          ("grave", 12, 3, 2, "grave"), ("hole", 12, 3, 2, "hole"), ("ice", 12, 3, 2, "ice"), ("with 0", 10, 3, 2, (0,)), ("with 30", 10, 3, 2, (30,)), ("with 3", 10, 3, 2, (3,)),
          *[(f"with {k}", 22 if k in (16,) else 10, 3, 2, (k,)) for k in (7, 1, 10, 39, 26, 21, 32)], ("with two 34", 10, 3, 2, "pair"), ("asleep 8", 10, 3, 2, (8,))]

def place(job):
    name, level, column, row, there = job; m = make(0, level); b = m.board
    for a in m.plants(): m.write(a + 0x141, b"\1")
    for a in m.records(0x134, 0xEC, 0x20): m.write(a + 0x20, b"\1")
    if there == "grave": grid(m, column, row, 1)
    elif there == "hole": grid(m, column, row, 2)
    elif there == "ice": m.put(b + 0x624 + 4 * row, 100); m.put(b + 0x63C + 4 * row, 3000)
    elif there == "pair": m.add_plant(column, row, 34); m.add_plant(column + 1, row, 34)
    else:
        for k in there: m.add_plant(column, row, k)
    return [name, *[m.call(0x411520, b, column, k, eax=row) for k in range(53)]]

def grid(m, column, row, kind):
    a = m.call(0x421DC0, esi=m.board + 0x134); m.put(a + 8, kind); m.put(a + 0x10, column, row)

SITUATIONS = [("adventure, first time", 12, 0, 0, 0), ("adventure, later", 12, 1, 0, 0), ("adventure, later, chocolate on", 12, 1, 0, 1), ("survival normal (1)", 1, 1, 1, 1), ("survival hard (6)", 1, 1, 6, 1), ("survival endless (13)", 1, 1, 13, 1),
              ("mini game (16)", 1, 1, 16, 1), ("mini game (27)", 1, 1, 27, 1), ("hammer (30), 150 sun", 1, 1, 30, 1), ("hammer (30), 300 sun", 1, 1, 30, 1), ("hammer (30), 400 sun", 1, 1, 30, 1), ("hammer (30), 600 sun", 1, 1, 30, 1)]
def drop(job):
    name, level, rounds, mode, chocolate = job; from world import World
    m = World(level=level, mode=mode, rounds=rounds); m.begin(); b = m.board; out = []
    m.put(m.user + 0x240, 1); m.put(m.user + 0x23C, chocolate); m.put(m.user + 0x254, 1000)
    garden = m.alloc(0x100); m.put(garden, m.app, b); m.put(m.app + 0x93C, garden)
    if "sun" in name: m.put(b + 0x5578, int(name.split()[-2]))
    m.replace(0x6052F0, lambda x: x.ret(x.fixed % x.arg(0))); m.replace(0x40FF90, lambda x: (out.append(x.arg(2)), x.ret(b, 16)))
    rows = []
    for value in (1, 2, 4, 10):
        def at(r): m.fixed = r; out.clear(); m.put(b + 0x5598, 0); m.call(0x420960, 300, 200, value, edi=b); return tuple(out)
        def borders(lo, hi, a, z):
            if hi - lo == 1: return [(hi, z)] if a != z else []
            if a == z and hi - lo <= 8: return []
            mid = (lo + hi) // 2; x = at(mid); return borders(lo, mid, a, x) + borders(mid, hi, x, z)
        first = at(0); cuts = [(0, first), *borders(0, 29999, first, at(29999)), (30000, None)]; chance = {}
        for (s, what), (e, _) in zip(cuts, cuts[1:]):
            if what: chance[what] = chance.get(what, 0) + e - s
        rows.append([name, value, " ".join(f"coin{w[0]}x{len(w)}:{n}" for w, n in chance.items())])
    return rows

def main():
    with ProcessPoolExecutor(12) as pool:
        p, d = pool.map(place, PLACES), pool.map(drop, SITUATIONS); p, d = list(p), [r for rows in d for r in rows]
    for name, head, rows in (("planting", ["place", *range(53)], p), ("drops", ["situation", "zombie value", "of 30000"], d)):
        with open(RE / f"{name}.csv", "w", newline="", encoding="utf-8") as f: csv.writer(f).writerows([head, *rows])
        print(f"re/{name}.csv: {len(rows)} rows")
        for r in rows: print("  ", " ".join(map(str, r)))
if __name__ == "__main__": main()
