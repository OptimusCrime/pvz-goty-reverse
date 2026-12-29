#!/usr/bin/env python3
"""Rules of the board as a whole: which row a zombie takes, what rises from graves, heights and places. Run in the emulator.

  python tools/board_rules.py
"""
from collections import Counter
from concurrent.futures import ProcessPoolExecutor
from unicorn.x86_const import UC_X86_REG_FPSW, UC_X86_REG_FPTAG, UC_X86_REG_FP7
from world import World

def st0(m): mant, e = m.u.reg_read(UC_X86_REG_FP7); return mant / 2 ** 63 * 2 ** ((e & 0x7FFF) - 16383) * (-1 if e & 0x8000 else 1) if mant else 0.0
def smooth(_):
    m = World(level=1); bits = lambda f: __import__("struct").unpack("<I", __import__("struct").pack("<f", f))[0]; worst = 0
    for share in (0.05, 0.1, 0.2, 0.25, 0.5, 1):
        for last in range(0, 30, 3):
            for second in range(last, 60, 5):
                m.u.reg_write(UC_X86_REG_FPSW, 0); m.u.reg_write(UC_X86_REG_FPTAG, 0xFFFF); m.call(0x51F930, bits(share), bits(last), bits(second)); mine = share * min(100, max(0.01, 1.5 * share * (last + 1) + 0.25 * share * (second + 1) - 1)); worst = max(worst, abs(st0(m) - mine))
    return f"share x (1.5 share (last+1) + 0.25 share (second+1) - 1), factor kept in 0.01 to 100: largest difference {worst:.6f}"
def rows(level):
    m = World(level=level); m.put(m.board + 0x5594, 6); seq = [m.call(0x411130, 0, eax=m.board) for _ in range(1500)]; run = best = 1
    for a, b in zip(seq, seq[1:]): run = run + 1 if a == b else 1; best = max(best, run)
    return f"{dict(sorted(Counter(seq).items()))}, longest run in one row {best}, same row again {sum(a == b for a, b in zip(seq, seq[1:])) / len(seq):.3f}"
def shovel(plants):
    from clicks import Game
    out = []
    for dx, dy in ((0, 0), (0, -35), (0, 20), (0, 35), (30, 0)) if 30 in plants and 43 not in plants else ((0, 0),):
        g = Game(level=9); m = g.m
        for kind in plants: m.add_plant(3, 2, kind)
        m.call(0x415120, ebx=g.board, edx=5); m.call(0x414570, 1, 6, eax=g.board, edx=320 + dx, ecx=320 + dy); out.append(f"{dx},{dy} from the middle leaves {sorted(m.i32(p + 0x24) for p in m.plants())}")
    return "; ".join(out)
def last_enemy(mode):
    out = []
    for kind in (0, 25):
        m = World(level=11, mode=mode, rounds=1); m.put(m.board + 0x5594, m.i32(m.board + 0x557C)); m.put(m.board + 0x55B4, 0)
        for z in m.zombies(): m.write(z + 0xEC, b"\1")
        z = m.add_zombie(kind, 1); m.write(z + 0xBA, b"\0"); before = set(m.coins()); m.call(0x544900, z); out.append(f"type {kind} leaves {[m.i32(c + 0x58) for c in m.coins() if c not in before]}")
    return "; ".join(out)
def fog(level):
    m = World(level=level); m.begin(); b = m.board; start = m.i32(b + 0x5EC), round(m.f32(b + 0x5E8)); n = same = 0; last = -1
    while same < 5 and n < 400: m.step(1); n += 1; now = sum(m.i32(b + 0x4E0 + 4 * i) for i in range(63)); same = same + 1 if now == last else 0; last = now
    return f"counter {start[0]}, {start[1]} pixels off at the start, full after {n - 5} updates"
def allowed(level, mode=0):
    out = []
    for wave in (0, 6):
        m = World(level=level, mode=mode); m.put(m.board + 0x5594, wave); by = {}
        for kind in range(34): by.setdefault("".join(str(r) if m.call(0x411000, r, kind, esi=m.board) & 255 else "-" for r in range(6)), []).append(kind)
        out.append(f"wave {wave}: " + "; ".join(f"{k} for " + ("all others" if len(v) > 15 else ",".join(map(str, v))) for k, v in by.items()))
    return " | ".join(out)
def allowed_mode(mode): return allowed(11, mode)
def grave_types(level):
    m = World(level=level); return dict(Counter(m.call(0x410CF0, eax=m.board) for _ in range(400)))
def risen(level):
    m = World(level=level); graves = [(m.u32(g + 0x10), m.u32(g + 0x14)) for g in m.records(0x134, 0xEC, 0x20)]; w = m.u32(m.board + 0x557C) - 1; m.put(m.board + 0x5594, w)
    for g in m.records(0x134, 0xEC, 0x20): m.put(g + 0x18, 100)
    m.call(0x4161F0, edi=m.board); return f"{len(graves)} graves {graves}; came: " + ", ".join(f"{m.u32(z + 0x24)} at {m.f32(z + 0x2C):.0f} row {m.u32(z + 0x1C)}" for z in m.zombies())
def places(level):
    m = World(level=level); b = m.board
    return "row tops " + " ".join("/".join(str(m.call(0x4202F0, eax=r, ecx=c, ebx=b)) for c in (0, 4, 8)) for r in range(6)) + "; columns " + " ".join(str(m.call(0x420230, eax=c, ecx=b)) for c in range(9))
def slots(n):
    m = World(level=1); m.put(m.u32(m.board + 0x15C) + 0x24, n); return [m.call(0x41FDC0, eax=m.board, edi=i) for i in range(n)]
def seeds(player):
    out = []
    for level, rounds in ((11, 0), (12, 0), (11, 1)): m = World(level=level, rounds=rounds); m.put(m.user + 0x20, player); m.put(m.board + 0x5634, 0); out.append(m.call(0x40D550, ecx=m.board))
    return f"levels 11, 12, 11 in the second round: {out}"

CASES = [("chance of a row", smooth, [0]), ("rows, 1500 picks, level", rows, [6, 22, 32, 42]), ("rows allowed, level", allowed, [6, 22, 32, 42]), ("rows allowed, mode", allowed_mode, [11, 13]), ("grave types, level", grave_types, [12, 16, 19]), ("last wave from graves or water, level", risen, [12, 19, 22, 32, 42]),
         ("places in level", places, [6, 22, 42]), ("left edge of packets, number of slots", slots, [6, 7, 8, 9, 10]), ("start of the generator for graves, player", seeds, [1, 2]),
         ("shovel on plants", shovel, [(0, 30), (43,), (43, 30), (8, 35)]), ("reward of the last enemy, mode", last_enemy, [35]), ("fog, level", fog, [31, 37])]
def run(job):
    i, arg = job
    try: return f"{CASES[i][0]} {arg}: {CASES[i][1](arg)}"
    except Exception as e: return f"{CASES[i][0]} {arg}: not run: {str(e)[:140]}"

if __name__ == "__main__":
    with ProcessPoolExecutor(4) as pool:
        for text in pool.map(run, [(i, a) for i, c in enumerate(CASES) for a in c[2]]): print(text)
