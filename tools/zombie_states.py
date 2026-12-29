#!/usr/bin/env python3
"""Run each zombie type of the original in the emulator and log how its state and health change.

  python tools/zombie_states.py [type ...]   print the runs
With all types it writes re/zombie_states.csv. Two runs per type in row 2 of level 4 (types 11 and 14: the water row of level 21), waves held back:
  walk    two plants of type 3 (columns 3 and 6) in the way, nothing shoots
  damage  no plants, 20 damage every 60 updates
"""
import csv, sys
from concurrent.futures import ProcessPoolExecutor
from struct import unpack_from
from inventory import RE
HEAD = ["run", "type", "update", "state", "x", "y", "height", "eating", "row", "health", "head", "shield", "extra", "has_head", "has_arm", "plant_col3", "plant_col6", "gone"]

def run(job):
    kind, how = job; from world import World
    m = World(level=21 if kind in (11, 14) else 4); m.put(m.board + 0x55B4, 1 << 30); out, note, n = [], "", 0
    try:
        plants = [m.add_plant(c, 2, 3) for c in (3, 6)] if how == "walk" else []; z = m.add_zombie(kind, 2); last = None
        steps = 6000 if how == "walk" else 4500
        for n in range(steps):
            if how == "damage" and n >= 120 and n % 60 == 0: m.call(0x5462A0, 20, ecx=z, eax=0)
            r = m.read(z, 0x168); byte = r.__getitem__; i32 = lambda o: unpack_from('<i', r, o)[0]; f32 = lambda o: unpack_from('<f', r, o)[0]
            state, eating, gone, x = i32(0x28), byte(0x51), byte(0xEC), f32(0x2C)
            now = (state, eating, gone, i32(0x1C), i32(0xC4), i32(0xD8), byte(0xBA), byte(0xBB))
            if now != last or n + 1 == steps:
                out.append([how, kind, n, state, round(x, 1), round(f32(0x30), 1), round(f32(0x84), 1), eating, i32(0x1C), *(i32(o) for o in (0xC8, 0xD0, 0xDC, 0xE4)), byte(0xBA), byte(0xBB), *([-1 if m.read(p + 0x141, 1)[0] else m.i32(p + 0x40) for p in plants] or ["", ""]), gone]); last = now
            if gone or m.lost: break
            m.step()
    except Exception as e: note = str(e)[:300]
    return job, out, note or ("got through" if m.lost else ""), n

if __name__ == "__main__":
    kinds = [int(a) for a in sys.argv[1:]] or list(range(34)); rows = []
    with ProcessPoolExecutor(14) as pool:
        for (kind, how), out, note, n in pool.map(run, [(k, h) for h in ("walk", "damage") for k in kinds]):
            print(f"-- type {kind} {how}: {n} updates, {len(out)} changes {note}"); rows += out
            if len(kinds) < 34: [print("  ", *r[2:]) for r in out]
    if len(kinds) == 34:
        with (RE / "zombie_states.csv").open("w", encoding="utf-8", newline="") as f: csv.writer(f, lineterminator="\n").writerows([HEAD] + rows)
