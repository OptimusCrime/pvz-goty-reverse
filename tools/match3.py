#!/usr/bin/env python3
"""Play the match-three modes (20 and 24) in the emulator: swap or turn plants, log sun, score and refills. Results: re/puzzles.md.

  python tools/match3.py
"""
import time
from collections import Counter
from concurrent.futures import ProcessPoolExecutor

def field(m):
    f = {}
    for p in m.plants(): f[m.i32(p + 0x28), m.i32(p + 0x1C)] = m.i32(p + 0x24)
    return f
def runs(f):
    """Runs of three or more alike: (length, type)."""
    out = []
    for dx, dy in ((1, 0), (0, 1)):
        for (c, r), t in f.items():
            if f.get((c - dx, r - dy)) == t: continue
            n = 1
            while f.get((c + n * dx, r + n * dy)) == t: n += 1
            if n >= 3: out.append((n, t))
    return out
def moves(f, mode):
    for c in range(8):
        for r in range(5):
            if mode == 20:
                for to in ((c + 1, r), (c, r + 1)):
                    if (c, r) in f and to in f:
                        g = dict(f); g[c, r], g[to] = g[to], g[c, r]
                        if q := runs(g): yield (c, r), to, sorted(q, reverse=True)
    if mode == 24:
        for c in range(7):
            for r in range(4):
                if all(q in f for q in ((c, r), (c + 1, r), (c, r + 1), (c + 1, r + 1))):
                    g = dict(f); g[c, r], g[c, r + 1], g[c + 1, r], g[c + 1, r + 1] = f[c, r + 1], f[c + 1, r + 1], f[c, r], f[c + 1, r]
                    if q := runs(g): yield (c, r), None, sorted(q, reverse=True)
def play(job):
    mode, seed, want = job; from puzzles import make
    m = make(mode, 1, random=seed); m.put(m.board + 0x55B4, 1 << 30); ch = m.challenge; log = Counter(); first = field(m); waits = []; m.step(100); swaps = 0
    kinds = sorted(Counter(first.values()).items())
    for _ in range(30):
        f = field(m); best = sorted(moves(f, mode), key=lambda x: abs(x[2][0][0] - want) + len(x[2]))
        if not best: break
        (c, r), to, q = best[0]; score, sun = m.i32(ch + 0x60), 0; seen = {m.u32(a + 0xD0) for a in m.coins()}
        if mode == 20:
            x, y = 40 + 80 * c + 40, 80 + 100 * r + 50; m.write(ch + 8, b"\1"); m.put(ch + 0xC, x, y); m.call(0x4242E0, ch, eax=x + 40 * (to[0] - c), edx=y + 50 * (to[1] - r))
        else: m.call(0x423E10, ch, 40 + 80 * (c + 1), 80 + 100 * (r + 1))
        swaps += 1; n = 0; new = Counter()
        while n < 600:
            m.step(5); n += 5
            for a in m.coins():
                if m.u32(a + 0xD0) not in seen: seen.add(m.u32(a + 0xD0)); new[m.i32(a + 0x58)] += 1
            if m.i32(ch + 0x54) == 0 and len(field(m)) == 40 and n > 60: break
        log[tuple(x[0] for x in q), f"score +{m.i32(ch + 0x60) - score}", f"coins {dict(new)}"] += 1; waits.append(n)
        for a in m.coins(): m.write(a + 0x38, b"\1")
        if m.i32(ch + 0x60) >= 75 or m.lost: break
    return mode, seed, kinds, swaps, m.i32(ch + 0x60), waits[:8], log
if __name__ == "__main__":
    began = time.time(); total = Counter()
    with ProcessPoolExecutor(12) as pool:
        for mode, seed, kinds, swaps, score, waits, log in pool.map(play, [(g, s, w) for g in (20, 24) for s in (1, 2) for w in (3, 4, 5)]):
            print(f"mode {mode} start {seed}: kinds {kinds}, {swaps} swaps, score {score}, waits {waits}"); total += log
    for k, v in sorted(total.items(), key=str): print(v, *k)
    print(f"{time.time() - began:.0f} s")
