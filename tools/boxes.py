#!/usr/bin/env python3
"""Rectangles and walking times of every zombie type, rectangle and reach of every plant type. Writes re/zombie_walk.csv and re/plant_boxes.csv.

  python tools/boxes.py
Rectangles are given as x, y, width, height from the record's own place (0x8, 0xc). Zombies walk over an empty lawn until they get through.
"""
import csv, sys, time
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path
RE = Path(__file__).resolve().parents[1] / "re"; WET = (11, 14)

def rect(m, function, record, **regs):
    at = m.alloc(16); m.call(function, **{k: (at if v == "out" else v) for k, v in regs.items()}); x, y, w, h = (m.i32(at + 4 * i) for i in range(4)); return x - m.i32(record + 8), y - m.i32(record + 12), w, h
def walk(job):
    kind, seed, slow = job; from world import World
    try:
        wet = kind in WET; m = World(level=22 if wet else 9, random=seed); m.put(m.board + 0x55B4, 1 << 30)
        for i in range(m.u32(m.board + 0x11C)): m.write(m.u32(m.board + 0x118) + 0x48 * i + 0x30, b"\1")
        z = m.add_zombie(kind, 2); start = m.f32(z + 0x2C); m.step(1); hit = rect(m, 0x546B80, z, ebx=z, edi="out"); bite = rect(m, 0x546C10, z, ebx=z, edi="out"); at = {}; end = ""; gone = ""
        if slow and kind not in (8, 11, 12, 13, 14, 20, 23, 32): m.put(z + 0x2C, 620.0)  # those have something to do on the way in
        for n in range(50, 3001 if kind == 17 else 9501, 50):
            if slow:
                m.put(z + 0xAC, 1000)
                if n % 100 == 50: m.call(0x543AC0, esi=z)
            m.step(50); x = m.f32(z + 0x2C)
            if m.read(z + 0xEC, 1)[0]: gone = n; break
            for mark in (700, 600, 200): 
                if x <= mark: at.setdefault(mark, (n, x))
            if m.lost: end = n; break
            if slow and 200 in at: break
        v = (at[600][1] - at[200][1]) / (at[200][0] - at[600][0]) * 100 if 200 in at and at[200][0] > at[600][0] else None
        return kind, slow, start, v, end, gone, hit, bite
    except Exception as e: return kind, slow, 0, None, "", str(e)[:120], (), ()
def plants(kind):
    from world import World
    m = World(level=11, scene=1); p = m.add_plant(3, 2, kind); m.step(1); hit = rect(m, 0x46E460, p, ecx=p, eax="out", edx="out", esi=p, edi="out")
    at = m.alloc(16); m.call(0x46E500, 0, ecx=p, eax=at); r = [m.i32(at + 4 * i) for i in range(4)]
    return kind, *hit, r[0] - m.i32(p + 8), r[1] - m.i32(p + 12), r[2], r[3]
def main():
    began = time.time(); kinds = [k for k in range(34) if k not in (25,)]
    with ProcessPoolExecutor(14) as pool:
        runs = pool.map(walk, [(k, s, slow) for k in kinds for slow, seeds in ((0, (1, 2, 3, 4)), (1, (1, 2, 3, 4))) for s in seeds], chunksize=1); boxes = list(pool.map(plants, range(53))); found = {}
        for r in runs: found.setdefault(r[0], []).append(r)
    span = lambda v, f="{:.0f}": "" if not v else f.format(min(v)) if f.format(min(v)) == f.format(max(v)) else f"{f.format(min(v))} to {f.format(max(v))}"
    with (RE / "zombie_walk.csv").open("w", newline="", encoding="utf-8") as f:
        w = csv.writer(f, lineterminator="\n"); w.writerow("type,starts_at_x,pixels_per_100_updates,the_same_slowed,gets_through_after,gone_by_itself_after,hit_box,bite_box".split(","))
        for k, l in found.items():
            a = [r for r in l if not r[1]]; b = [r for r in l if r[1]]
            row = [k, span([r[2] for r in a]), span([r[3] for r in a if r[3] is not None], "{:.1f}"), span([r[3] for r in b if r[3] is not None], "{:.1f}"), span([r[4] for r in a if r[4]]), span([r[5] for r in a if r[5] and not isinstance(r[5], str)]) or next((r[5] for r in a if isinstance(r[5], str) and r[5]), ""), " ".join(map(str, a[0][6])), " ".join(map(str, a[0][7]))]; w.writerow(row); print(*row, sep=" | ")
    with (RE / "plant_boxes.csv").open("w", newline="", encoding="utf-8") as f:
        w = csv.writer(f, lineterminator="\n"); w.writerow("type,x,y,width,height,reach_x,reach_y,reach_width,reach_height".split(",")); w.writerows(boxes)
    print(*boxes[:8], sep="\n"); print(f"{time.time() - began:.0f} s")
if __name__ == "__main__": main()
