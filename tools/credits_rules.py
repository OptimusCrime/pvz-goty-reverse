#!/usr/bin/env python3
"""The credits' picture, the storm, rain and a few small board rules, each run in the emulator on a small set-up.

  python tools/credits_rules.py
"""
from concurrent.futures import ProcessPoolExecutor
from world import World
IMAGES = {0x72F3FC: "lawn", 0x72F874: "night", 0x72EB68: "pool", 0x72F0B8: "misty pool", 0x72F2FC: "roof", 0x72EB54: "water", 0x72F7D8: "house", 0x72EF58: "house mask", 0x72EF00: "roof mask", 0x72EBB8: "smoke machine"}

def world(level=6, mode=0): m = World(level=level, mode=mode); m.put(m.board + 0x55B4, 1 << 30); return m
def ranges(values):
    out = []
    for v in values:
        if out and out[-1][1] == v - 1: out[-1][1] = v
        else: out.append([v, v])
    return " ".join(f"{a}-{b}" if b > a else str(a) for a, b in out)
def credits(scene):
    m = world(); s = m.alloc(0x1C00); g = m.alloc(0x100); log = []; seen = {}; names = {}
    for at, name in IMAGES.items(): p = m.alloc(0x40); m.put(p + 0x24, 800, 600); m.put(at, p); names[p] = name
    note = lambda what, pop: lambda x: (log.append(what(x)), x.ret(0, pop))
    m.replace(0x59F180, note(lambda x: names.get(x.arg(0), "?"), 12)); m.replace(0x59F900, note(lambda x: names.get(x.arg(0), "?") + " in a window", 12))
    m.replace(0x4712B0, note(lambda x: "waves", 12)); m.replace(0x4391B0, note(lambda x: "rays", 0)); m.replace(0x47AEB0, note(lambda x: f"group {x.arg(1)}", 8))
    m.replace(0x439470, note(lambda x: f"fog {x.f32(x.esp + 12):.2f}", 12)); m.replace(0x4397D0, note(lambda x: "names", 4))
    for a, pop in ((0x59E6C0, 4), (0x59E8C0, 0), (0x59EA70, 4), (0x59EB60, 4), (0x59EB80, 16), (0x59FAC0, 0), (0x59FBE0, 16)): m.replace(a, lambda x, pop=pop: x.ret(x.ecx, pop))
    m.put(s + 0xA8, m.app); m.put(s + 0x48, 800, 600); m.write(s + 0x108, b"\1"); m.call(0x438FF0, s, eax=scene + 1); m.put(s + 0xAC, scene); m.put(s + 0xDC, 10)
    r = next(a for a in range(m.u32(m.u32(m.effects + 8)), m.u32(m.u32(m.effects + 8)) + 0xA0 * 1024, 0xA0) if m.u32(a + 0x9C) == m.u32(s + 0xB4)); frames = m.i32(m.u32(m.u32(r + 0xC)) + 8); fog = {}
    for f in range(frames):
        log.clear(); m.put(r + 4, (f + 0.5) / (frames - 1)); m.call(0x439920, g, ecx=s)
        for what in dict.fromkeys(log):
            if what.startswith("fog "): fog[f] = what[4:]; what = "fog"
            if not what.startswith("group"): seen.setdefault(what, []).append(f)
    return f"{frames} frames; " + "; ".join(f"{k} {ranges(v)}" for k, v in seen.items()) + ("; strength of the fog " + " ".join(f"{f}:{v}" for f, v in fog.items() if f % 10 == 0 or f == max(fog)) if fog else "")
def cover(_):
    m = world(); s = m.alloc(0x1C00); g = m.alloc(0x100); log = []; m.put(s + 0xAC, 3); m.put(s + 0x48, 800, 600)
    m.replace(0x59EA70, lambda x: (log.append(x.u32(x.arg(0) + 12)), x.ret(0, 4))); m.replace(0x59EB80, lambda x: x.ret(0, 16)); out = []
    for t in (0, 25, 50, 51, 62, 75, 87, 99, 100, 200): log.clear(); m.put(s + 0xB0, t); m.call(0x439760, g, ecx=s); out.append(f"{t}: {log[0] if log else 'none'}")
    return "black over all, of 255, by updates " + ", ".join(out)
def storm(state):
    m = world(mode=47); c = m.u32(m.board + 0x178); g = m.alloc(0x100); log = []; out = []
    m.replace(0x59EA70, lambda x: (log.append([x.u32(x.arg(0) + 4 * i) for i in range(4)]), x.ret(0, 4))); m.replace(0x59EB80, lambda x: x.ret(0, 16)); m.replace(0x41D920, lambda x: x.ret(0, 4)); m.replace(0x41D7E0, lambda x: x.ret(0, 4))
    for left in (400, 300, 299, 250, 200, 151, 150, 149, 100, 75, 50, 25, 1):
        dark, white = [], []
        for n in range(40):
            log.clear(); m.put(c + 0x54, state, left); m.put(m.board + 0x5580, 6 * n); m.call(0x42A980, c, eax=g); dark.append(log[0][3]); white.append(log[1][3] if len(log) > 1 else 0)
        out.append(f"{left}: {min(dark)}-{max(dark)}" + (f" white {max(white)}" if max(white) else ""))
    return "darkness of 255 by time left " + ", ".join(out)
def rain(_):
    m = world(mode=47); m.put(m.app + 0x91C, 3); c = m.u32(m.board + 0x178); drops, waits = {}, []; now = []
    def add(x): r = x.alloc(0xA0); now.append((x.ebx, x.f32(x.esp + 4), x.f32(x.esp + 8), r)); x.ret(r, 12)
    m.replace(0x459460, add)
    for n in range(1500):
        now.clear(); m.put(c + 0xB4, 0); m.call(0x430090, edi=c); waits.append(m.i32(c + 0xB4))
        for i, (kind, px, py, r) in enumerate(now): drops.setdefault((i, kind), []).append((px, py, m.f32(r + 0x24), m.i32(r + 0x54)))
    show = lambda v: " ".join(f"{a} {min(q):.{d}f}-{max(q):.{d}f}" for a, q, d in zip(("x", "y", "size", "alpha"), zip(*v), (0, 0, 2, 0)))
    return f"next after {min(waits)}-{max(waits)}; " + "; ".join(f"animation {k[1]}: {show(v)}" for k, v in sorted(drops.items()))
def pots(what):
    level, mode = what; m = world(level, mode=mode); m.begin(); return " ".join(str(sum(m.i32(p + 0x24) == 33 and m.i32(p + 0x28) == c for p in m.plants())) for c in range(9)) + " by column"
def placed(kind):
    m = world(mode=61); c = m.u32(m.board + 0x178); out = []
    for column in (0, 5, 8): m.call(0x42DCE0, kind, column, eax=2, ecx=c); z = m.zombies()[-1]; out.append(f"column {column} x {m.f32(z + 0x2C):.0f} y {m.f32(z + 0x30):.0f}")
    return ", ".join(out)
def way(_):
    m = world(mode=26); m.begin(); c = m.u32(m.board + 0x178); block, used = m.u32(m.board + 0x134), m.u32(m.board + 0x138)
    gates = [(m.i32(a + 8), m.i32(a + 0x10), m.i32(a + 0x14)) for a in (block + 0xEC * i for i in range(used)) if m.i32(a + 8) in (4, 5)]
    return f"(kind, column, row) {gates}; way in columns " + " ".join(f"row {r}: {m.call(0x42B3A0, c, eax=r)}" for r in range(5))

CASES = [("credits scene", credits, [0, 1, 2]), ("scroll of names", cover, [0]), ("storm state", storm, [5, 6, 7, 0]), ("rain", rain, [0]), ("pots at the start (level, mode)", pots, [(41, 0), (42, 0), (43, 0), (50, 0), (1, 27)]), ("zombie packet type", placed, [0, 20]), ("gates", way, [0])]
def run(job):
    i, arg = job
    try: return job, CASES[i][1](arg)
    except Exception as e: return job, "not run: " + str(e)[:110]

if __name__ == "__main__":
    with ProcessPoolExecutor(4) as pool:
        for (i, arg), text in pool.map(run, [(i, a) for i, c in enumerate(CASES) for a in c[2]]): print(f"{CASES[i][0]} {arg}: {text}")
