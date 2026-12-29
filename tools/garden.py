#!/usr/bin/env python3
"""Measure the garden (game mode 43) in the emulator with a clock of our own: what plants want, when they grow, what they pay.

  python tools/garden.py [life|happy|places|snail]
Results are written up in re/garden.md. The tool's effect is started where its animation ends (0x52dd10), with place and tool given.
"""
import sys, time
from collections import Counter
from concurrent.futures import ProcessPoolExecutor
WATER, FOOD, SPRAY, MUSIC, CAN = 14, 15, 16, 17, 18
WANT = {0: "nothing", 1: "water", 2: "plant food", 3: "spray", 4: "music"}
DAY = 86400; START = 20000 * DAY + 10 * 3600  # 10:00

def garden(plants, random=1, place=0, now=START):
    """plants: (type, garden, column, row, age) each. The clock stands at m.now; days are cut at m.now // DAY."""
    from world import World
    m = World(mode=43, level=1, random=random); m.now = now
    def clock(x): x.ret(x.now); 
    def clock64(x): x.u.reg_write(EDX, 0); x.ret(x.now)
    from unicorn.x86_const import UC_X86_REG_EDX as EDX
    m.replace(0x6A05C2, clock); m.replace(0x6A209A, clock64)
    def local(x):
        out, t = x.arg(0), x.u32(x.arg(1)); x.put(out + 20, 100 + t // DAY // 365, 0, t // DAY % 365); x.ret(0)
    m.replace(0x6A211F, local)
    m.put(m.user + 0x37C, len(plants)); m.put(m.garden + 8, place)
    for i, (kind, where, column, row, age) in enumerate(plants):
        p = m.user + 0x388 + 0x58 * i; m.put(p, kind, where, column, row); m.put(p + 0x24, age, 0, 3 + i % 3)
    m.pots = lambda i=0: m.user + 0x388 + 0x58 * i
    m.call(0x52BE50, m.garden, esi=m.garden, eax=m.garden, ecx=m.garden)
    return m
def want(m, i=0): return WANT.get(v := m.call(0x52D4A0, m.garden, esi=m.pots(i), eax=m.garden) & 0xFFFFFFFF, v)
def at(m, i=0):
    a = [z for z in m.plants() if m.i32(z + 0x13C) == i][0]; return m.i32(a + 8) + 40, m.i32(a + 0xC) + 40
def use(m, tool, i=0):
    before = set(m.coins()); m.call(0x52DD10, m.garden, *at(m, i), tool)
    return dict(Counter(m.i32(c + 0x58) for c in m.coins() if c not in before))
def state(m, i=0): p = m.pots(i); return f"age {m.i32(p + 0x24)}, watered {m.i32(p + 0x28)} of {m.i32(p + 0x2C)}, need {m.i32(p + 0x30)}"
def price(m, i=0):
    a = [z for z in m.plants() if m.i32(z + 0x13C) == i][0]; return 10 * (m.call(0x52C140, eax=a, edx=m.garden) & 0xFFFFFFFF)
TOOL = {"water": WATER, "plant food": FOOD, "spray": SPRAY, "music": MUSIC}

def life(job):
    """One plant from the pot to full growth and two days after: the wish at every change, and what helping it pays."""
    kind, where = job; m = garden([(kind, where, 1, 1, 0)], random=kind + 1, place=where); out = [f"type {kind}, garden {where}: price {price(m)}"]; last = None; began = m.now
    for _ in range(4000):
        w = want(m)
        if w != last: out.append(f"  {(m.now - began) // 3600:4} h {(m.now - began) % 3600:4} s  {w:10} {state(m)}, price {price(m)}"); last = w
        if w in TOOL: paid = use(m, TOOL[w]); out.append(f"{'':16}{w} given: coins {paid}, {state(m)}"); last = None; m.now += 1; continue
        m.now += 1 if m.now - m.u32(m.pots() + 0x18) < 40 else 600
        if m.now - began > 6 * DAY: break
        if (m.now % DAY) < 600: m.call(0x52D400, m.garden)  # what a visit to the garden does first
    return "\n".join(out)

def happy(job):
    """Coins of a full-grown plant that had its wish some time ago: the routine is run 900 times with its counter at 1."""
    minutes, chocolate = job; m = garden([(0, 0, 1, 1, 3)], random=minutes + 1); p = m.pots(); m.now += 100 * 60; plant = [z for z in m.plants() if m.i32(z + 0x13C) == 0][0]
    m.put(p + 0x38, m.now - 60 * minutes, 0); m.put(p + 0x18, m.now - 60 * minutes - 60, 0); m.put(p + 0x48, m.now * chocolate, 0); waits = []; out = ""
    if minutes == 1: m.put(plant + 0x58, 5000); m.step(1000); out = f"; counter 5000 -> {m.i32(plant + 0x58)} in 1,000 updates"
    for _ in range(900): m.put(plant + 0x58, 1); m.call(0x530800, esi=plant, edi=m.garden, eax=plant); waits.append(m.i32(plant + 0x58))
    n = Counter(m.i32(c + 0x58) for c in m.coins()); return f"{minutes:4} min after its wish{', chocolate' if chocolate else '':11}: next after {min(waits)} to {max(waits)}, mean {sum(waits) / 900:.0f}, coins {dict(sorted(n.items()))}{out}"
def places(where):
    """The first free places of a garden, in the order they are given out."""
    m = garden([], place=where); m.put(m.app + 0x970, -1); out = []; m.put(m.user + 0x1EC + 4 * 0, 0); new = m.alloc(0x58)
    for i in range(33):
        if m.call(0x52BF60, m.garden, eax=m.garden, ecx=m.garden, edx=m.garden, esi=m.garden, edi=m.garden) & 0xFF: break
        m.put(new, 1, 0, 0, 0); m.put(new + 0x2C, 3); m.call(0x52C090, m.garden, edx=new, eax=new, ecx=new); p = m.pots(i); out.append((m.i32(p + 4), m.i32(p + 8), m.i32(p + 12)))
    return where, len(out), out

def snail(job):
    """The snail with a silver coin 300 pixels away: when it falls asleep, how fast it crawls, when the coin is gone."""
    fed_ago, bought_ago, seed = job; m = garden([], random=seed); m.now += 0; u = m.user
    m.put(u + 0x23C, m.now - bought_ago); m.put(u + 0x340, m.now - fed_ago if fed_ago is not None else 0); m.put(u + 0x370, 1); m.put(u + 0x344, 200, 300)
    m.call(0x52BE50, m.garden, esi=m.garden, eax=m.garden, ecx=m.garden)
    block, used = m.u32(m.board + 0x134), m.u32(m.board + 0x138); s = [a for a in (block + 0xEC * i for i in range(used)) if m.i32(a + 8) == 10][-1]
    c = m.call(0x40FF90, 500, 270, 1, 3, ecx=m.board) & 0xFFFFFFFF; path = []; got = None; states = []
    for n in range(0, 6000, 20):
        m.step(20); x, y, st = m.f32(s + 0x24), m.f32(s + 0x28), m.i32(s + 0xC); path.append((x, y))
        if not states or states[-1][1] != st: states.append((n + 20, st))
        if got is None and m.read(c + 0x50, 1)[0]: got = n + 20
    far = sum(((a - c) ** 2 + (b - d) ** 2) ** .5 for (a, b), (c, d) in zip(path, path[1:]))
    return f"chocolate {fed_ago} s ago, brought {bought_ago} s ago: states {states[:8]}, coin taken after {got}, crawled {far:.0f} px in 6,000 updates, ends at {path[-1][0]:.0f},{path[-1][1]:.0f}, money {m.i32(u + 0x54)}"

if __name__ == "__main__":
    began = time.time(); what = sys.argv[1:] or ["life"]
    with ProcessPoolExecutor(8) as pool:
        if "life" in what: print("\n".join(pool.map(life, [(0, 0), (38, 0), (8, 1), (16, 3)])))
        if "happy" in what: print("\n".join(pool.map(happy, [(t, c) for t in (1, 20, 40, 60, 80, 120, 600) for c in (0, 1)])))
        if "snail" in what: print("\n".join(pool.map(snail, [(None, 10, 1), (None, 200, 1), (None, 1000, 1), (10, 1000, 1), (10, 1000, 2), (3500, 9999, 1), (3700, 9999, 1)])))
        if "places" in what:
            for r in pool.map(places, (0,)): print(*r)
    print(f"{time.time() - began:.0f} s")
