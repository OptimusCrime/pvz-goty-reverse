#!/usr/bin/env python3
"""Run each plant type of the original in the emulator and log what it does.

  python tools/plant_actions.py [type ...]
Level 11 (night, scene 1) so that no type sleeps. The plant stands in column 2, row 2; zombies of type 0
with much health walk in rows 1, 2 and 3, from x 500 ("far", put back at 330) or from x 260, right next to the plant ("near"). Logs new projectiles and coins, changes of
the plant's state and how much health each zombie loses. With all types it writes re/plant_actions.csv.
"""
import csv, sys
from concurrent.futures import ProcessPoolExecutor
from struct import unpack_from
from inventory import RE
HEAD = ["type", "zombie", "update", "what", "detail"]

def run(job):
    kind, how = job; from world import World
    steps = 700 if how == "near" else 3200 if kind in (1, 4, 9, 38, 41, 47) else 1300
    m = World(level=11, scene=1); m.put(m.board + 0x55B4, 1 << 30); out, note, n = [], "", 0
    try:
        zs = [m.add_zombie(0, r) for r in (2, 1, 3)]
        for z in zs: m.put(z + 0x2C, 500.0 if how == 'far' else 260.0); m.put(z + 0xC8, 100000, 100000)
        p = m.add_plant(2, 2, kind); out.append([kind, how, 0, "start", f"health {m.i32(p+0x40)} state {m.i32(p+0x3C)} every {m.i32(p+0x5C)} first {m.i32(p+0x58)} asleep {m.read(p+0x143,1)[0]}"])
        seen = set(); state = m.i32(p + 0x3C); health = [100000] * 3
        for n in range(1, steps):
            m.step()
            for name, records, x, t, more in (("projectile", m.projectiles(), 0x30, 0x5C, 0x1C), ("coin", m.coins(), 0x24, 0x58, 0x5C)):
                for a in records:
                    k = (name, m.u32(a + {"projectile": 0x90, "coin": 0xD0}[name]))
                    if k not in seen: seen.add(k); out.append([kind, how, n, name, f"type {m.i32(a+t)} at {m.f32(a+x):.0f},{m.f32(a+x+4):.0f} " + (f"row {m.i32(a+more)}" if name == "projectile" else f"moves {m.i32(a+more)}")])
            for i, z in enumerate(zs):
                h = m.i32(z + 0xC8)
                if h != health[i]: out.append([kind, how, n, "damage", f"{health[i]-h} to the zombie in row {(2,1,3)[i]} at {m.f32(z+0x2C):.0f}"]); health[i] = h
            s = m.i32(p + 0x3C)
            if s != state: out.append([kind, how, n, "state", f"{state} to {s}, zombie at {m.f32(zs[0]+0x2C):.0f}"]); state = s
            if m.read(p + 0x141, 1)[0]: out.append([kind, how, n, "gone", f"health {m.i32(p+0x40)}"]); break
            for z in zs:
                if how == 'far' and m.f32(z + 0x2C) < 330: m.put(z + 0x2C, 500.0)
    except Exception as e: note = str(e)[:300]
    return job, out, note, n

if __name__ == "__main__":
    kinds = [int(a) for a in sys.argv[1:]] or list(range(53)); rows = []
    with ProcessPoolExecutor(14) as pool:
        for (kind, how), out, note, n in pool.map(run, [(k, h) for k in kinds for h in ('far', 'near')]):
            print(f"-- type {kind} {how}: {n} updates, {len(out)} events {note}"); rows += out
            for r in out if len(kinds) < 53 else out[:6]: print("  ", *r[2:])
    if len(kinds) == 53:
        with (RE / "plant_actions.csv").open("w", encoding="utf-8", newline="") as f: csv.writer(f, lineterminator="\n").writerows([HEAD] + sorted(rows, key=lambda r: (r[0], r[1], r[2], r[3], str(r[4]))))  # same order every time
