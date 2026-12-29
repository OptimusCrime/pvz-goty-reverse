#!/usr/bin/env python3
"""Which plants Dave chooses for the player in later adventures: runs the original's choice (0x492690) for every level. Writes re/daves_picks.csv.

  python tools/daves_picks.py [seeds per level, default 200]
Share of the runs in which a plant is among the three, per level; and whether the same level seed gives the same three again.
"""
import csv, sys
from collections import Counter
from concurrent.futures import ProcessPoolExecutor
from inventory import RE
from world import World
N = int(sys.argv[1]) if len(sys.argv) > 1 else 200
def one(level):
    m = World(level=level, rounds=1); s = m.alloc(0xD58); m.put(s + 0xD28, m.app, m.board)
    allowed = [k for k in range(33) if m.read(m.board + 0x54D4 + k, 1)[0]]
    def pick(seed):
        for i in range(49): m.put(s + 0xBC + 60 * i + 0x20, i, 3, 0); m.write(s + 0xBC + 60 * i + 0x38, b"\0")
        m.put(s + 0xD3C, 0); m.put(m.board + 0x5634, seed); m.call(0x492690, s, limit=2_000_000)
        return tuple(i for i in range(49) if m.read(s + 0xBC + 60 * i + 0x38, 1)[0])
    runs = [pick(1000 + 7 * i) for i in range(N)]; c = Counter(k for r in runs for k in r)
    return level, m.u32(m.board + 0x5564), allowed, all(len(r) == 3 for r in runs), runs[:5] == [pick(1000 + 7 * i) for i in range(5)], c
def main():
    with ProcessPoolExecutor(14) as pool: out = list(pool.map(one, range(1, 51)))
    with open(RE / "daves_picks.csv", "w", newline="", encoding="utf-8") as f:
        w = csv.writer(f, lineterminator="\n"); w.writerow(["level", "scene", "possible", "never"] )
        for level, scene, allowed, three, same, c in out: w.writerow([level, scene, " ".join(map(str, sorted(c))), " ".join(str(k) for k in range(49) if k not in c)])
    print("always three:", all(o[3] for o in out), "| same seed, same three:", all(o[4] for o in out))
    for level, scene, allowed, *_ , c in out:
        if level in (1, 11, 21, 31, 41, 25, 35, 45, 48): print(level, scene, "min/max share", min(c.values()) / N, max(c.values()) / N, "expected", round(3 / len(c), 3), "never", [k for k in range(40) if k not in c])
if __name__ == "__main__": main()
