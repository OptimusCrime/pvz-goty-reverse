#!/usr/bin/env python3
"""Describe small yes/no functions of the original by running them for every type, state, mode or level: re/predicates.csv.

  python tools/predicates.py
The object is guessed from where the function lies (functions of one source file lie together). The object is passed in
every register and as every stack argument, so only functions with one object are described. Fields read are observed; each is
varied on its own over its range with the others left at the starting value, and pairs of type and state together.
"""
import csv, sys
from concurrent.futures import ProcessPoolExecutor
from inventory import RE
from calls import MD, ROWS
from survey import IMG, offset
AREAS = [(0x40A000, 0x422D00, "board"), (0x44F000, 0x45E000, "app"), (0x463C00, 0x46E900, "plant"), (0x474700, 0x477000, "projectile"), (0x530000, 0x54F000, "zombie"), (0x433000, 0x436000, "coin")]
RANGES = {"app": {0x918: range(73), 0x91C: range(8)}, "board": {0x5564: range(10), 0x5568: range(1, 51), 0x559C: range(18)}, "plant": {0x24: range(53), 0x3C: range(52)},
          "zombie": {0x24: range(34), 0x28: range(96)}, "projectile": {0x5C: range(14), 0x58: range(10)}, "coin": {0x58: range(26), 0x5C: range(8)}}
def runs(v):
    out = []
    for x in v:
        if out and x == out[-1][1] + 1: out[-1][1] = x
        else: out.append([x, x])
    return " ".join(f"{a}-{b}" if b > a else str(a) for a, b in out)

def describe(job):
    f, kind = job; from world import World; from unicorn import UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE
    m = World(level=11); m.put(m.board + 0x55B4, 1 << 30)
    objs = {"app": m.app, "board": m.board, "zombie": m.add_zombie(0, 2), "plant": m.add_plant(2, 2, 0), "projectile": m.alloc(0x94), "coin": m.alloc(0xD8)}
    o = objs[kind]; size = {"app": 0xA18, "board": 0x57D8, "zombie": 0x168, "plant": 0x14C, "projectile": 0x94, "coin": 0xD8}[kind]
    if kind in ("projectile", "coin"): m.put(o, m.app, m.board)
    before = m.read(o, size); read, wrote, modes = set(), [], set()
    m.u.hook_add(UC_HOOK_MEM_READ, lambda u, a, ad, n, v, d: read.add(ad - o), None, o, o + size - 1)
    m.u.hook_add(UC_HOOK_MEM_READ, lambda u, a, ad, n, v, d: modes.add(ad - m.app), None, m.app + 0x900, m.app + 0x9FF)
    m.u.hook_add(UC_HOOK_MEM_WRITE, lambda u, a, ad, n, v, d: wrote.append(ad), None, 0x10000000, 0x13FFFFFF)
    def ask(changes=(), mode=0):
        m.write(o, before); m.put(m.app + 0x918, mode)
        for at, v in changes: m.put(o + at, v)
        r = m.call(f, *[o] * 6, limit=20000, eax=o, ecx=o, edx=o, esi=o, edi=o, ebx=o)
        return r & 0xFF
    try:
        base = ask()
        if wrote or not (read or modes) or base > 1: return None
        out = []
        for at, values in RANGES[kind].items():
            if at not in read and not (kind == "app" and at in modes): continue
            r = {v: ask([(at, v)], v if kind == "app" and at == 0x918 else 0) for v in values}
            if any(x > 1 for x in r.values()): return None
            yes = [v for v in values if r[v]]
            if yes and len(yes) < len(r): out.append(f"{at:#x} in {runs(yes)}" if len(yes) <= len(r) / 2 else f"{at:#x} not in {runs([v for v in values if not r[v]])}")
        if kind != "app" and 0x918 in modes:
            r = [k for k in range(73) if ask((), k) != base]
            if r: out.append(f"modes {runs(r)} answer {'yes' if not base else 'no'}")
        if kind == "app" and 0x94C in modes | read:
            def at_level(n, rounds=0): m.put(m.user + 0x50, n); m.put(m.user + 0x58, rounds); x = ask(); m.put(m.user + 0x50, 11); m.put(m.user + 0x58, 0); return x
            for rounds in (0, 1):
                yes = [n for n in range(1, 51) if at_level(n, rounds)]
                if yes: out.append(f"level {runs(yes)}" + (" in later adventures" if rounds else " in the first adventure"))
        for at in sorted(read - {0, 4, *RANGES[kind]}):
            if at % 4 and at + 1 > size: continue
            for v in (0, 1, -1 & 0xFFFFFFFF, 1000):
                if at % 4 == 0 and at + 4 <= size and ask([(at, v)]) != base: out.append(f"{at:#x} = {v if v < 1 << 31 else -1} answers {'yes' if not base else 'no'}")
        return f, kind, "yes" if base else "no", "; ".join(out), " ".join(f"{x:#x}" for x in sorted(read))
    except Exception: return None

if __name__ == "__main__":
    jobs = []
    for a, r in ROWS.items():
        kind = next((k for lo, hi, k in AREAS if lo <= a < hi), None)
        if not kind or not 12 <= int(r["size"]) <= 400: continue
        code = [(i.mnemonic, i.op_str) for i in MD.disasm(IMG[offset(a):offset(a) + int(r["size"])], a)]
        if any((n == "mov" and s in ("al, 1", "al, bl", "al, cl", "al, dl")) or (n.startswith("set") and s == "al") or (n, s) == ("xor", "al, al") for n, s in code): jobs.append((a, kind))
    with ProcessPoolExecutor(14) as pool: rows = [r for r in pool.map(describe, sorted(jobs), chunksize=4) if r]
    with (RE / "predicates.csv").open("w", encoding="utf-8", newline="") as f:
        w = csv.writer(f, lineterminator="\n"); w.writerow(["address", "name", "object", "at_start", "answer_yes_when", "fields_read"])
        for a, k, base, text, read in rows: w.writerow([f"0x{a:08x}", ROWS[a]["name"], k, base, text, read]); print(hex(a), ROWS[a]["name"], k, base, "|", text[:300], "|", read[:80])
    print(len(jobs), "candidates,", len(rows), "described")
