#!/usr/bin/env python3
"""Measure projectiles in the emulator: how each way of moving goes, what each type does to a zombie, what each plant fires.

  python tools/projectiles.py        writes re/projectiles.csv
"""
import csv, sys
from concurrent.futures import ProcessPoolExecutor

def fresh(level=11):
    from world import World
    m = World(level=level); m.put(m.board + 0x55B4, 1 << 30); return m
def fire(m, x, y, row, kind, move=None):
    p = m.call(0x410BA0, x, y, 400000, row, kind, eax=m.board) & 0xFFFFFFFF
    if move is not None: m.put(p + 0x58, move)
    return p
def f(m, a): return round(m.f32(a), 2)

def path(move):
    """Free flight of type 0 from (300, 200): speed per update early and late, the row at the end, and when it goes."""
    import struct
    m = fresh(); p = fire(m, 300, 200, 2, 0, move); ident = m.u32(p + 0x90); put = lambda o, v: m.write(p + o, struct.pack("<f", v))
    if move == 1: put(0x3C, 3); put(0x44, -7); put(0x48, 0.115)
    if move == 2: put(0x40, 2)
    if move in (7, 9): put(0x3C, 3); put(0x40, 1)
    if move == 8: put(0x44, -5)
    out = []; last = (f(m, p + 0x30), f(m, p + 0x34), f(m, p + 0x38)); row = 2; n = 0
    while m.u32(p + 0x90) == ident and not m.read(p + 0x50, 1)[0] and n < 1500:
        m.step(); n += 1; now = (f(m, p + 0x30), f(m, p + 0x34), f(m, p + 0x38)); row = m.i32(p + 0x1C)
        if n in (1, 50, 70): out.append("/".join(f"{a - b:+.2f}" for a, b in zip(now, last)))
        last = now
    return ["way of moving", move, "", f"x/y/height per update at 1, 50, 70: {' '.join(out)}; gone after {n} at x {last[0]:.0f}, row {row}"]

def hit(kind):
    """What a type does to three zombies: a plain one, one with a head item in reach of a splash, one with a shield."""
    m = fresh(); z = [m.add_zombie(k, 2) for k in (0, 2, 6)]; import struct
    fields = (("health", 0xC8), ("head item", 0xD0), ("shield", 0xDC), ("slowed", 0xAC), ("frozen", 0xB4), ("held", 0xB0)); out = []
    for i, a in enumerate(z):
        for b in z: m.write(b + 0x2C, struct.pack("<f", 700 if b != a else 400))
        m.step(); before = [[m.i32(b + o) for _, o in fields] for b in z]; p = fire(m, 380, int(m.f32(a + 0x30)) + 40, 2, 0 if kind is None else kind); m.put(p + 0x74, 0 if kind is None else 0xD); ident = m.u32(p + 0x90); n = 0
        while m.u32(p + 0x90) == ident and not m.read(p + 0x50, 1)[0] and n < 300: m.step(); n += 1
        after = [m.i32(a + o) for _, o in fields]
        out.append(f"{('plain', 'cone', 'door')[i]}: " + (", ".join(f"{name} {v - w:+}" for (name, _), v, w in zip(fields, after, before[i]) if v != w) or "nothing"))
        for b in z:
            for o in (0xAC, 0xB0, 0xB4): m.put(b + o, 0)
    return ["type", "none (aimed at nothing)" if kind is None else kind, "", "; ".join(out)]

NEAR = (8, 13, 24)  # short reach
def plant(kind):
    """The projectiles a plant fires at a zombie in its row and one that flies."""
    m = fresh(4 if kind != 40 else 11); seen = {}; z = m.add_zombie(0, 2); y = m.add_zombie(0, 1); a = m.add_plant(1, 2, kind); import struct
    for _ in range(700):
        m.step()
        m.write(a + 0x143, b"\0")  # awake
        for b in (z, y):
            m.put(b + 0xC8, 5000)
            if kind in NEAR: m.write(b + 0x2C, struct.pack("<f", 330))
        for p in m.projectiles():
            if m.i32(p + 0x60) <= 1: seen.setdefault((m.i32(p + 0x5C), m.i32(p + 0x58), m.u32(p + 0x74)), f"{f(m, p + 0x3C):+}/{f(m, p + 0x40):+}/{f(m, p + 0x44):+}/{f(m, p + 0x48):+}")
    return ["plant", kind, len(seen), "; ".join(f"type {k[0]} moving {k[1]} targets {k[2]:#x} speed {v}" for k, v in sorted(seen.items()))]

def job(j):
    try: return j[0](j[1])
    except Exception as e: return [j[0].__name__, j[1], "", f"stopped: {str(e)[:150]}"]

if __name__ == "__main__":
    shooters = [0, 5, 7, 8, 10, 13, 18, 24, 26, 28, 29, 32, 34, 39, 40, 42, 43, 44, 47]
    jobs = [(path, k) for k in range(10)] + [(hit, k) for k in (None, *range(14))] + [(plant, k) for k in shooters]
    with ProcessPoolExecutor(6) as pool: rows = list(pool.map(job, jobs))
    with open("re/projectiles.csv", "w", newline="", encoding="utf-8") as h: w = csv.writer(h, lineterminator="\n"); w.writerow(("kind", "number", "different", "measured")); w.writerows(rows)
    for r in rows: print(*r)
