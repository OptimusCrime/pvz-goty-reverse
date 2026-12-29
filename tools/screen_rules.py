#!/usr/bin/env python3
"""Single rules of the plant choice and the award screen, run in the emulator with the original's code.

  python tools/screen_rules.py
"""
from concurrent.futures import ProcessPoolExecutor
SIXTH_ROW, PLACE, WARNINGS, UPGRADE, FILL, ASK, LOCKED, IS_NOTE = 0x492940, 0x492B10, 0x493C70, 0x493A90, 0x495370, 0x455530, 0x492D20, 0x408570
SHOP = {40: 0x1EC, 41: 0x1F0, 42: 0x1F4, 43: 0x1F8, 44: 0x1FC, 45: 0x200, 46: 0x204, 47: 0x208, 48: 0x20C}

def chooser(**k):
    from world import World
    m = World(**k); s = m.alloc(0xD58); m.put(s + 0xD28, m.app, m.board)
    for i in range(49): m.put(s + 0xBC + 60 * i + 0x20, i, 3)
    return m, s
def sixth_row(_):
    m, s = chooser(level=20); shown = lambda: m.call(SIXTH_ROW, edi=s) & 0xFF; out = [f"none owned {shown()}"]
    for kind, at in SHOP.items(): m.put(m.user + at, 1); out.append(f"{kind}: {shown()}"); m.put(m.user + at, 0)
    m.put(m.user + 0x58, 1); return ", ".join(out) + f", adventure finished {shown()}"
def places(rounds):
    m, s = chooser(level=20, rounds=rounds); at = m.alloc(8); out = []
    for kind in (0, 7, 8, 39, 47): m.call(PLACE, at + 4, eax=s, ecx=kind, ebx=at); out.append(f"{kind}: {m.i32(at)},{m.i32(at + 4)}")
    return "  ".join(out)
def warnings(job):
    level, mode, rounds, chosen, answer = job; m, s = chooser(level=level, mode=mode, rounds=rounds); asked = []; started = []
    for i in chosen: m.put(s + 0xBC + 60 * i + 0x24, 1)
    def ask(x): t = x.arg(3); asked.append(bytes(x.read(t, 60)).split(b"\0")[0].decode().replace("[SEED_CHOOSER_", "").replace("_WARNING]", "").lower()); x.ret(answer, 0x1C)
    m.replace(ASK, ask); m.replace(FILL, lambda x: (started.append(1), x.ret(0, 4))); pairs = []
    m.replace(UPGRADE, lambda x: (pairs.append((x.arg(1), x.ecx)), x.ret(1, 8)))
    m.call(WARNINGS, esi=s); return f"asked {asked}, starts {bool(started)}" + (f", upgrades looked at {pairs}" if job == WARN[0] else "")
def notes(_):
    m, s = chooser(); a = m.alloc(0xDC); m.put(a + 0xB0, m.app); out = []
    for level in range(1, 51):
        m.put(m.user + 0x50, level)
        if m.call(IS_NOTE, ecx=a) & 0xFF: out.append(level)
    return f"levels with a letter instead of a present {out}"
def locked(_):
    m, s = chooser(); out = {}
    for trial in (0, 1): m.write(m.app + 0x9E4, bytes([trial])); out[trial] = [k for k in range(49) if m.call(LOCKED, eax=s, edi=k) & 0xFF]
    return f"by app 0x9e4: {out}"

WARN = [(8, 0, 0, (), 1000), (41, 0, 0, (1,), 1000), (11, 0, 0, (), 1000), (11, 0, 1, (), 1000), (15, 0, 1, (), 1000), (21, 0, 0, (1,), 1000), (22, 0, 0, (1,), 1000), (22, 0, 1, (1, 24), 1000), (41, 0, 1, (41,), 1000), (41, 0, 1, (1, 33), 1000),
        (33, 0, 1, (1, 16), 1000), (33, 0, 1, (1, 16, 27), 1000), (22, 0, 1, (), 1001), (1, 22, 1, (1,), 1000), (1, 36, 1, (1,), 1000), (1, 40, 1, (1, 3, 29), 1000), (1, 31, 1, (), 1000)]
CASES = [("sixth row shown", sixth_row, [0]), ("places by adventures finished", places, [0, 1]), ("start with (level, mode, adventures, chosen, answer)", warnings, WARN), ("award", notes, [0]), ("locked types", locked, [0])]
def run(job):
    i, k = job; name, rule, args = CASES[i]
    try: return f"{name} {args[k]}: {rule(args[k])}"
    except Exception as e: return f"{name} {args[k]}: not run: {str(e)[:120]}"
if __name__ == "__main__":
    with ProcessPoolExecutor(4) as pool:
        for line in pool.map(run, [(i, k) for i, c in enumerate(CASES) for k in range(len(c[2]))]): print(line)
