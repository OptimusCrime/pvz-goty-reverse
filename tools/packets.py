#!/usr/bin/env python3
"""Recharge of the seed packets, run in the emulator: the wait at the start of a level and after planting, for every plant.

  python tools/packets.py
"""
from collections import defaultdict
from concurrent.futures import ProcessPoolExecutor

SET, UPDATE, PLANTED = 0x4981D0, 0x495880, 0x497560
CASES = {"adventure level 9": dict(level=9), "survival, first round": dict(mode=1), "survival, later round": dict(mode=1), "endless, first round": dict(mode=11),
         "mode 17": dict(mode=17), "mode 18": dict(mode=18), "mode 20": dict(mode=20), "mode 24": dict(mode=24), "mode 23": dict(mode=23), "mode 31": dict(mode=31), "mode 51": dict(mode=51), "mode 61": dict(mode=61), "mode 32": dict(mode=32)}

def packet(m): return m.u32(m.board + 0x15C) + 0x28

def wait(m, p, limit=9000):
    """Updates until the packet can be used."""
    n = 0
    while not m.read(p + 0x48, 1)[0]:
        m.call(UPDATE, eax=p); n += 1
        if n > limit: return None
    return n

def run(name):
    from world import World
    m = World(**CASES[name]); p = packet(m); out = {}; m.put(m.board + 0x5580, 0)
    if "later" in name: m.put(m.u32(m.board + 0x178) + 0x6C, 1)  # rounds done
    for kind in range(48):
        m.call(SET, esi=p, edi=kind, edx=0xFFFFFFFF); first = m.i32(p + 0x28), wait(m, p) if kind in (0, 1, 2, 3, 4, 40, 44, 47) else None
        m.put(p + 0x3C, 0); m.write(p + 0x48, b"\0"); m.call(PLANTED, eax=p); out[kind] = first, (m.i32(p + 0x28), wait(m, p) if kind in (0, 1, 2, 3, 4, 40, 44, 47) else None)
    return name, out

if __name__ == "__main__":
    with ProcessPoolExecutor(10) as pool:
        same = defaultdict(list)
        for name, out in pool.map(run, CASES):
            start, after, wrong = defaultdict(list), defaultdict(list), 0
            for k, pair in out.items():
                for (value, counted), group in zip(pair, (start, after)):
                    group[value].append(k); wrong += counted is not None and counted != value + (value > 0)
            same[f"  at the start {dict(start)}\n  after planting {dict(after)}\n  counted waits that differ from value + 1: {wrong}"].append(name)
        for text, names in same.items(): print("; ".join(names)); print(text)
