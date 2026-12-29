#!/usr/bin/env python3
"""Start every level and every mode with the original's own code in the emulator and list what it sets up: re/levels.csv.

  python tools/levels.py
Adventure: a player in the first adventure, nothing bought. Modes: a player who has finished it once. Rows: 0 bare, 1 grass, 2 water. Grid items: kind:column,row.
"""
import csv, sys
from concurrent.futures import ProcessPoolExecutor
from inventory import RE
HEAD = ["mode", "level", "scene", "rows", "waves", "first_wave_in", "sun", "seed_slots", "fog", "allowed_zombies", "grid_items", "plants", "zombies", "packets", "note"]

def run(job):
    mode, level = job; from world import World
    m = None
    try:
        m = World(level=level, mode=mode, rounds=1 if mode else 0); m.begin(); note = ""
        b = m.board; i = lambda o: m.i32(b + o); bank = m.u32(b + 0x15C)
        row = [i(0x5564), "".join(str(i(0x5F0 + 4 * r)) for r in range(6)), i(0x557C), i(0x55B4), i(0x5578), m.i32(bank + 0x24), i(0x5EC),
               " ".join(str(t) for t, on in enumerate(m.read(b + 0x54EC, 34)) if on), " ".join(f"{m.i32(a+8)}:{m.i32(a+0x10)},{m.i32(a+0x14)}" for a in m.records(0x134, 0xEC, 0x20)),
               " ".join(f"{m.i32(a+0x24)}:{m.i32(a+0x28)},{m.i32(a+0x1C)}" for a in m.plants()), " ".join(f"{m.i32(a+0x24)}:{m.f32(a+0x2C):.0f},{m.i32(a+0x1C)}" for a in m.zombies()),
               " ".join(str(k) for k in (m.i32(bank + 0x28 + 0x50 * s + 0x34) for s in range(10)) if k >= 0)]
        try: m.step(300)
        except Exception as e: note = "running: " + str(e)[:200]
        return [mode, level, *row, note]
    except Exception as e: return [mode, level] + [""] * 12 + [str(e)[:250]]

if __name__ == "__main__":
    with ProcessPoolExecutor(14) as pool: rows = list(pool.map(run, [(0, l) for l in range(1, 51)] + [(k, 1) for k in range(1, 72)]))
    with (RE / "levels.csv").open("w", encoding="utf-8", newline="") as f: csv.writer(f, lineterminator="\n").writerows([HEAD] + rows)
    bad = [r for r in rows if r[-1]]; print(len(rows), "started,", len(bad), "with a note"); [print(r[0], r[1], r[-1]) for r in bad]
