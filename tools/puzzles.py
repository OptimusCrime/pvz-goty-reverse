#!/usr/bin/env python3
"""What belts, vases and zombie puzzles hold, measured by running the original's own code in the emulator: re/belts.csv, re/vases.csv, re/izombie.csv, re/slots.csv.

  python tools/puzzles.py
Belts: 3,000 packets per level on the board as it starts, the belt emptied after each. Vases and puzzles: five different random starts per level.
"""
import csv, sys
from collections import Counter
from concurrent.futures import ProcessPoolExecutor
from inventory import RE
BELT = 0x4982F0  # moves the packets; empty while counting

def make(mode, level, random=5489, begin=True):
    from world import World
    m = World(level=level, mode=mode, rounds=1 if mode else 0, random=random)
    if begin: m.begin()
    m.challenge = m.u32(m.board + 0x178); m.bank = m.u32(m.board + 0x15C); return m

def fill(m, n):
    for s in range(m.i32(m.bank + 0x24)): m.put(m.bank + 0x5C + 0x50 * s, 1 if s < n else -1)

def belt(job):
    mode, level = job; m = make(mode, level); got = Counter(); wait = []
    if m.i32(m.bank + 0x24) != 10: return None
    m.replace(0x4980E0, lambda x: (got.update([x.arg(0)]), x.ret(0, 4)))
    for n in range(10):
        fill(m, n); m.put(m.challenge + 0x5C, 0); m.call(0x426800, m.challenge); wait.append(m.i32(m.challenge + 0x5C))
    if not got: return None
    got.clear(); fill(m, 0)
    for _ in range(3000): m.put(m.challenge + 0x5C, 0); m.call(0x426800, m.challenge)
    all_ = sum(got.values())
    return [mode, level, " ".join(f"{k}:{100*v/all_:.0f}" for k, v in sorted(got.items(), key=lambda t: -t[1])), " ".join(map(str, wait))]

def vases(job):
    mode, level, round_ = job; seen = []
    for r in range(5):
        m = make(mode, level, random=100 + r, begin=False)
        for a in m.records(0x134, 0xEC, 0x20): m.write(a + 0x20, b"\1")
        m.put(m.challenge + 0x6C, round_); m.call(0x42C130, edi=m.challenge, seconds=20)
        v = [a for a in m.records(0x134, 0xEC, 0x20) if m.i32(a + 8) == 7]; i = m.i32
        name = lambda a: {1: f"plant{i(a+0x40)}", 2: f"zombie{i(a+0x3C)}", 3: "sun"}.get(i(a + 0x44), f"?{i(a+0x44)}")
        seen.append((Counter(map(name, v)), Counter(i(a + 0xC) for a in v), sorted({i(a + 0x10) for a in v})))
    same = all(s[0] == seen[0][0] for s in seen); c, looks, columns = seen[0]
    return [mode, level, round_, sum(c.values()), " ".join(f"{k}x{n}" for k, n in sorted(c.items())), " ".join(f"{k}x{n}" for k, n in sorted(looks.items())), "".join(map(str, columns)), "yes" if same else "no"]

def puzzle(mode):
    seen = []
    for r in range(5):
        m = make(mode, 1, random=100 + r); i = m.i32
        plants = Counter(i(a + 0x24) for a in m.plants()); packets = [i(m.bank + 0x5C + 0x50 * s) for s in range(i(m.bank + 0x24))]
        seen.append((plants, packets, sorted({i(a + 0x28) for a in m.plants()}), i(m.board + 0x5578)))
    plants, packets, columns, sun = seen[0]
    return [mode, sun, " ".join(f"{k}=zombie{m.call(0x42DC30, eax=k)}:{m.call(0x46DFA0, eax=k, edx=-1)}" for k in packets), sum(plants.values()), " ".join(f"{k}x{n}" for k, n in sorted(plants.items())), "".join(map(str, columns)), "yes" if all(s[0] == plants for s in seen) else "no"]

def slots(_):
    """Prizes of every combination, by letting the machine finish on it."""
    icons = (0, 1, 3, 5, 56, 57); rows = []; m = make(18, 1); m.step(200)
    for a, b, c in ((a, b, c) for a in icons for b in icons if b >= a for c in icons if c >= b):
        out = []; m.replace(0x40FF90, lambda x: (out.append(f"coin{x.arg(2)}"), x.ret(x.board, 16)))
        for s, k in enumerate((a, b, c)): m.put(m.bank + 0x5C + 0x50 * s, k); m.put(m.bank + 0x64 + 0x50 * s, 0)
        m.put(m.challenge + 0x54, 4); before = Counter(m.i32(q + 0x24) for q in m.plants()); packets = [m.i32(z + 0x58) for z in m.coins()]
        m.call(0x427370, m.challenge, seconds=5); rows.append([a, b, c, " ".join(f"{k}x{n}" for k, n in Counter(out).items())])
    return rows

if __name__ == "__main__":
    def save(name, head, rows):
        with (RE / name).open("w", encoding="utf-8", newline="") as f: csv.writer(f, lineterminator="\n").writerows([head] + rows)
        print(name, len(rows)); [print("  ", *r, sep=" | ") for r in rows]
    with ProcessPoolExecutor(12) as pool:
        a = pool.map(belt, [(0, l) for l in range(5, 51, 5)] + [(k, 1) for k in range(16, 51)])
        b = pool.map(vases, [(0, 35, r) for r in range(3)] + [(k, 1, 0) for k in range(51, 60)] + [(60, 1, r) for r in (0, 1, 5, 10, 20)])
        c = pool.map(puzzle, range(61, 71))
        d = pool.submit(slots, 0)
        save("belts.csv", ["mode", "level", "kinds_percent", "wait_by_packets_on_belt_0_to_9"], [r for r in a if r])
        save("vases.csv", ["mode", "level", "round", "vases", "contents", "looks", "columns", "same_contents_each_time"], list(b))
        save("izombie.csv", ["mode", "sun", "packets", "plants", "plants_by_type", "columns", "same_plants_each_time"], list(c))
        save("slots.csv", ["icon1", "icon2", "icon3", "prize"], d.result())
