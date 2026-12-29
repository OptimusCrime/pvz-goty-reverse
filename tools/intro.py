#!/usr/bin/env python3
"""How long the introduction of each level and mode lasts and what it contains: re/intro.csv.

  python tools/intro.py
Runs the original's constants (0x6d2890 to 0x6d2a60) and Intro_Start (0x43ee90) and reads the intro's record. Times in milliseconds
as the intro counts them, 10 per update, without the time spent choosing plants or listening. Dave's line is a number only.
"""
import csv
from concurrent.futures import ProcessPoolExecutor
from inventory import RE
from unicorn import UC_HOOK_CODE
from world import World
SETTERS = [0x6D2890 + 16 * i for i in range(17)] + [0x6D29A0, 0x6D29F0] + [0x6D2A00 + 16 * i for i in range(7)]
def one(job):
    mode, level, rounds = job
    try:
        m = World(level=level, rounds=rounds, mode=mode)
        for f in SETTERS: m.call(f)
        intro = m.u32(m.board + 0x174); vt, stub = m.alloc(0x400), m.alloc(0x1000)
        pops = {0x20: 4, 0xA4: 8, 0x10: 4, 0x24: 4, 0x28: 4}
        for i in range(256): m.put(vt + 4 * i if 4 * i < 0x400 else vt, stub + 16 * i); m.replace(stub + 16 * i, lambda x, i=i: x.ret(0, pops.get(4 * i, 0)))
        for at in (0x874, 0x320):
            o = m.alloc(0x1000); m.put(o, vt); m.put(m.app + at, o)
            if at == 0x874: m.put(o + 0xB4, m.alloc(0x200))
        for at in (0x15C, 0x160, 0x164):
            if not m.u32(m.board + at): m.put(m.board + at, m.alloc(0x400))
        saved = m.u32(m.board); m.put(m.board, vt)
        m.replace(0x5A12E0, lambda x: x.ret(80)); m.replace(0x43F950, lambda x: (setattr(x, "skipped", True), x.ret(0, 4))); m.replace(0x43DB80, lambda x: x.ret(0, 4)); m.replace(0x43EC40, lambda x: x.ret())
        m.put(m.app + 0x91C, 2); done = []
        m.u.hook_add(UC_HOOK_CODE, lambda u, a, size, d: (done.append(a), u.emu_stop()), None, 0x43F638, 0x43F638)  # all times are set here; what follows makes the name text
        try: m.call(0x43EE90, intro, limit=3_000_000)
        except Exception:
            if not done: raise
        m.put(m.board, saved)
        f = [m.i32(intro + o) for o in (0x0C, 0x10, 0x14, 0x18, 0x1C, 0x20, 0x24)]
        if getattr(m, "skipped", False): return [mode, level, rounds, 0, 0, "", *[0] * 7, 0]
        base = m.u32(0x7320F8); street = m.call(0x43ECF0, eax=intro) & 255; chooser = m.call(0x40F180, edi=m.board) & 255
        return [mode, level, rounds, int(not street), chooser, m.i32(intro + 0x28) if m.i32(intro + 0x28) > 0 else "", *f, base + sum(f)]
    except Exception as e: return [mode, level, rounds, "", "", "", *[""] * 7, f"not run: {str(e)[:60]}"]
def main():
    jobs = [(0, n, r) for r in (0, 1) for n in range(1, 51)] + [(k, 11, 1) for k in range(1, 73)]
    with ProcessPoolExecutor(14) as pool: rows = list(pool.map(one, jobs))
    with open(RE / "intro.csv", "w", newline="", encoding="utf-8") as f:
        w = csv.writer(f, lineterminator="\n"); w.writerow("mode level finished_adventures street seed_choice daves_line sod graves ready_text fog last_enemy dave lawn_first total".split()); w.writerows(rows)
    print(len(rows), "introductions;", sum("not run" in str(r[-1]) for r in rows), "not run")
if __name__ == "__main__": main()
