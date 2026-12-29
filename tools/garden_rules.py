#!/usr/bin/env python3
"""Single rules of the garden, the tree and the shop, each run in the emulator with a clock of our own.

  python tools/garden_rules.py [garden|tree|shop]
Results are written up in re/garden_life.md and re/shop.md.
"""
import sys, time
from collections import Counter
from concurrent.futures import ProcessPoolExecutor
from garden import garden, want, state, at, use, DAY, START, WATER, FOOD, CAN
ITEM = 0x1EC; YES = 1000

def item(m, n, *v):
    a = m.user + ITEM + 4 * n
    if v: m.put(a, *v)
    return m.i32(a)
def money(m, *v):
    if v: m.put(m.user + 0x54, *v)
    return m.i32(m.user + 0x54)
def yes(v): return v & 0xFF != 0
def quiet(m, answer=YES):
    """Dialogs answer at once, Dave says nothing, nothing is saved. Dialog: a zeroed object whose every virtual function returns the answer."""
    vt = m.alloc(0x200); d = m.alloc(0x400); b = m.alloc(0x400); m.put(d, vt); m.put(d + 0x17C, b, b); m.asked = []
    def result(x): x.ret(answer, 4)
    at_ = m.alloc(16); m.replace(at_, result); m.put(vt + 0x12C, at_)
    def dialog(x): x.asked.append(x.arg(0)); x.ret(d, 0x18)
    m.replace(0x4557E0, dialog)
    m.said = []; m.replace(0x459C70, lambda x: (x.said.append(x.arg(0)), x.ret(0, 4)))
    for a, pop in ((0x4599D0, 0), (0x459B80, 0), (0x45A780, 4), (0x4595F0, 8), (0x459DB0, 8), (0x470430, 4), (0x498340, 0)): m.replace(a, lambda x, pop=pop: x.ret(0, pop))
    m.replace(0x606380, lambda x: (x.put(x.arg(0) + 0x14, 0, 15), x.write(x.arg(0) + 4, b"\0"), x.ret(x.arg(0))))  # number as text
    m.replace(0x45BC00, lambda x: x.ret(0, 8)); return m
def plant_of(m, i): return [z for z in m.plants() if m.i32(z + 0x13C) == i][0]
def times(m, i=0): return [m.u32(m.pots(i) + o) for o in (0x18, 0x38, 0x40, 0x48)]
def grid(m, kind): block, used = m.u32(m.board + 0x134), m.u32(m.board + 0x138); return [a for a in (block + 0xEC * i for i in range(used)) if m.i32(a + 8) == kind and not m.read(a + 0x20, 1)[0]]
def tool(m, kind, i=0):
    """A tool used on a plant that the pointer has lit, as the click does it."""
    p = plant_of(m, i); m.write(p + 0x145, b"\1"); m.call(0x52D5E0, m.garden, *at(m, i), kind)
def go_on(m): m.call(0x52F790, m.garden); return m.i32(m.garden + 8)

def clock_back():
    m = garden([(0, 0, 1, 1, 1)]); p = m.pots(); m.put(p + 0x18, m.now - 100, 0); m.put(p + 0x40, m.now + 5, 0); m.put(p + 0x48, m.now - 50, 0); m.step(1); return f"one time 5 s ahead of the clock: afterwards {times(m)}"
def wrong_tool():
    out = []
    for name, age, watered in (("thirsty plant", 0, 0), ("plant that wants food", 0, 3)):
        m = garden([(0, 0, 1, 1, age)]); p = m.pots(); m.put(p + 0x28, watered, 3); m.put(p + 0x18, m.now - 60, 0); item(m, 14, 1005); wish = want(m); tool(m, 10); left = item(m, 14) - 1000; n = 0
        while n < 900 and grid(m, 9): m.step(1); n += 1
        out.append(f"{name} ({wish}): food left {left} of 5 at once, tool ends after {n}, then {state(m)}")
    return "; ".join(out)
def leaving():
    m = garden([(0, 0, 1, 1, 0)]); m.put(m.pots() + 0x2C, 3); money(m, 0); lying = m.call(0x40FF90, 300, 300, 2, 3, ecx=m.board); taken = m.call(0x40FF90, 400, 300, 3, 3, ecx=m.board); m.write(taken + 0x50, b"\1")
    tool(m, 9); before = state(m); m.call(0x530ED0, ebx=m.garden); return f"gold lying, diamond on its way: money {10 * money(m)}; can under way: {before} -> {state(m)}"
def sell(clicked=YES):
    m = quiet(garden([(0, 0, 1, 1, 3), (8, 1, 0, 0, 1), (38, 0, 2, 1, 1)]), clicked); money(m, 5); m.call(0x52C1D0, m.garden, plant_of(m, 0)); u = m.user
    return f"answer {clicked}: money 50 -> {10 * money(m)}, plants {[m.i32(m.pots(i)) for i in range(m.i32(u + 0x37C))]}, on the board (type, number) {[(m.i32(z + 0x24), m.i32(z + 0x13C)) for z in m.plants() if m.i32(z + 0x13C) >= 0]}"
def where():
    out = []
    for name, place, scene in (("greenhouse", 0, 7), ("mushrooms", 1, 6), ("aquarium", 3, 8)):
        m = garden([], place=place); m.put(m.board + 0x5564, scene); no = [k for k in range(48) if m.call(0x411520, m.board, 1, k, eax=0)]; out.append(f"{name}: not {no if len(no) < 40 else 'all but ' + str([k for k in range(48) if k not in no])}")
    return "; ".join(out)
def barrow():
    m = garden([(0, 0, 1, 1, 0), (16, 0, 2, 1, 1)]); item(m, 19, 1); item(m, 18, 1); item(m, 25, 1); out = []
    m.call(0x52FCD0, eax=plant_of(m, 0), ecx=m.garden); out.append(f"in: place {m.i32(m.pots() + 4)}, wants {want(m)}, plants on the board {len(m.plants())}")
    for _ in range(3):
        g = go_on(m); spot = {1: (120, 460), 3: (120, 200), 0: (80, 90)}[g]; m.call(0x52FB40, m.garden, *spot, ebx=m.garden); out.append(f"garden {g}: put down, place {m.i32(m.pots() + 4)}")
        if m.i32(m.pots() + 4) != 2: m.call(0x52FCD0, eax=plant_of(m, 0), ecx=m.garden)
    return "; ".join(out)
def order():
    out = []
    for owned in ((), (18,), (25,), (18, 25), (27,), (18, 27), (18, 25, 27)):
        m = garden([]); went = []; m.replace(0x453FF0, lambda x: x.ret()); m.replace(0x4541D0, lambda x: (went.append("tree"), x.ret(0, 8)))
        for n in owned: item(m, n, 1)
        for _ in range(4):
            if "tree" not in went: g = go_on(m); "tree" in went or went.append(g)
        out.append(f"{owned}: {went}")
    return "; ".join(out)
def golden():
    m = garden([(0, 0, 3, 1, 0)]); p = m.pots(); x, y = at(m); hit = lambda dx, dy: (m.put(p + 0x28, 0), m.put(p + 0x18, 0, 0), m.call(0x52DD10, m.garden, x + dx, y + dy, CAN), m.i32(p + 0x28))[-1]
    xs = [d for d in range(-120, 121) if hit(d, 0)]; ys = [d for d in range(-120, 121) if hit(0, d)]; return f"waters plants with the pointer {xs[0]} to {xs[-1]} beside and {ys[0]} to {ys[-1]} above or below their middle"
def new_day():
    out = []
    for name, kind, where_, days in (("day plant, an hour later", 0, 0, 0), ("day plant, next day", 0, 0, 1), ("water plant, next day", 16, 3, 1)):
        m = garden([(kind, where_, 1, 0, 3)], place=where_); p = m.pots(); m.put(p + 0x28, 3, 3, 4); m.put(p + 0x18, START, 0); m.put(p + 0x38, START - 60, 0); m.now += 5000 + days * DAY; m.call(0x52D400, m.garden)
        out.append(f"{name}: {state(m)}, wants {want(m)}, last watering {'now' if m.u32(p + 0x18) == m.now else 'unchanged'}")
    return "; ".join(out)
def midnight():
    m = garden([(0, 0, 1, 1, 3)]); p = m.pots(); out = []
    for name, met, now in (("met 23:30, seen 0:10", 23.5, 24 + 1 / 6), ("met 23:30, seen 0:31", 23.5, 24.52), ("met 0:10, seen 23:50", 0.17, 23.8)):
        d = START - 10 * 3600; m.put(p + 0x38, int(d + met * 3600), 0); m.now = int(d + now * 3600); out.append(f"{name}: content {yes(m.call(0x52D300, p, esi=p))}")
    return "; ".join(out)
def tools():
    out = []
    for name, own in (("nothing", {}), ("food, spray and music", {14: 1005, 15: 1000, 16: 1}), ("all", {14: 1005, 15: 1005, 16: 1, 26: 1002, 17: 1, 19: 1, 18: 1})):
        m = garden([]); m.put(m.user + 0x58, name == "all")
        for k, v in own.items(): item(m, k, v)
        have = [t for t in range(6, 16) if yes(m.call(0x421730, eax=m.board, ecx=t))]; box = m.alloc(16); out.append(f"{name}: " + ", ".join(f"{t} at {(m.call(0x40E360, m.board, t, edi=box), m.i32(box))[1]}" for t in have if t < 14) + (", next garden" if 15 in have else ""))
    return "; ".join(out)
def idle():
    m = garden([]); c = m.u32(m.board + 0x178); n = 0
    while m.i32(c + 0x54) != 8 and n < 4000: m.step(20); n += 20
    return f"tools hidden after {n} updates without the mouse (steps of 20)"
def chocolate():
    out = []
    for name, age, met, fed in (("young", 2, 10, 9999), ("content", 3, 10, 9999), ("content, fed 200 s ago", 3, 10, 200), ("wish open", 3, 2 * DAY, 9999)):
        m = garden([(0, 0, 1, 1, age)]); m.put(m.pots() + 0x38, m.now - met, 0); m.put(m.pots() + 0x48, m.now - fed, 0); out.append(f"{name} {yes(m.call(0x52BED0, eax=plant_of(m, 0), edx=m.garden))}")
    return "takes it: " + ", ".join(out)

def full():
    m = garden([(0, 0, i % 8, i // 8, 1) for i in range(32)]); count = lambda: yes(m.call(0x52BF60, 0, esi=m.garden)); out = [f"32 in the greenhouse {count()}"]
    for place in (1, 2, 3): m.put(m.pots(0) + 4, place); out.append(f"one of them at place {place} {count()}")
    return "; ".join(out)
def water_gap():
    out = []
    for name, lesson in (("ordinary", 0), ("in the lesson", 24)):
        gaps = Counter()
        for r in range(1, 6):
            m = garden([(0, 0, 1, 1, 0)], random=r); p = m.pots()
            for _ in range(12):
                m.put(p + 0x28, 0, 5); m.put(p + 0x18, 0, 0); m.put(m.board + 0x559C, lesson); use(m, WATER); n = 0
                while want(m) != "water" and n < 40: m.now += 1; n += 1
                gaps[n] += 1; m.now += 100
        out.append(f"{name} {min(gaps)} to {max(gaps)} s")
    return "thirsty again after: " + ", ".join(out)
def snail_clock():
    m = garden([]); m.put(m.user + ITEM + 80, m.now + 10); m.put(m.user + 0x340, m.now - 5000); m.put(m.user + 0x370, 1); m.call(0x52BE50, m.garden, esi=m.garden, eax=m.garden, ecx=m.garden); m.step(1); return f"woken 10 s ahead of the clock: woken {item(m, 20)}, chocolate {m.i32(m.user + 0x340)}"

def tree_world(height):
    from world import World
    m = World(mode=50, level=1, random=7); t = m.tree = m.alloc(0x100); m.put(t, m.app, m.board); m.put(m.user + 0x120, height); return m
def tree_says(height):
    m = tree_world(height); t = m.tree; m.call(0x4312C0, ecx=t); first = m.i32(t + 0xB8), m.i32(t + 0x54), m.i32(t + 0x58); said, again = Counter(), Counter()
    for _ in range(3000): m.call(0x431210, esi=t); said[m.i32(t + 0xB8)] += 1
    wait = m.i32(t + 0x58)
    for _ in range(3000): m.call(0x431340, edi=t); again[m.i32(t + 0xB8)] += 1
    group = Counter(); [group.update({k // 100 * 100: v}) for k, v in said.items()]; low = [k for k in again if k < 100]; high = {k: v for k, v in again.items() if k >= 100}
    return f"height {height}: after growing {first}; now and then (wait {wait}) {dict(sorted((k, round(v / 30)) for k, v in group.items()))} %; repeats {min(low)} to {max(low)}, special {high} of 3,000"
def tree_place(_):
    out = []
    for h in (1, 6, 11, 12):
        m = tree_world(h); r = m.alloc(16); on = lambda x, y: yes(m.call(0x431770, x, eax=m.tree, ebx=r, edi=y)); xs = [x for x in range(0, 800, 5) if on(x, 400)]; ys = [y for y in range(0, 600, 5) if on(350, y)]; out.append(f"{h}: x {xs[0]} to {xs[-1]}, y {ys[0]} to {ys[-1]}")
    return "food may be dropped at height " + "; ".join(out)

def shop(level=1, rounds=0, answer=YES, **k):
    m = quiet(garden([], **k), answer); s = m.store = m.alloc(0x300); m.put(s + 0x16C, m.app); m.put(m.user + 0x50, level); m.put(m.user + 0x58, rounds); m.put(s + 0x1D0, 38, 0, 0, 0); m.write(s + 0x1A4, b"\0")
    m.put(m.app + 0x868, 0); m.put(m.garden + 4, 0); m.put(m.app + 0x874, 0); return m
def pages():
    out = []; last = None
    for level, rounds in [(n, 0) for n in range(1, 51)] + [(1, 1)]:
        m = shop(level, rounds) if last is None else m; m.put(m.user + 0x50, level); m.put(m.user + 0x58, rounds); p = [i + 1 for i in range(4) if yes(m.call(0x49AFD0, ebx=i, edi=m.store))]
        if p != last: out.append(f"level {level}{', adventure finished' * rounds}: {p}"); last = p
    return "pages " + "; ".join(out)
def buy():
    out = []
    for n in (0, 9, 10, 13, 14, 15, 20, 21, 24, 27, 28, 29):
        m = shop(1, 1); money(m, 9000); m.call(0x49B2C0, m.store, n); out.append(f"{n}: paid {10 * (9000 - money(m))}, record {'the time' if item(m, n) == m.now else item(m, n)}" + (f", plants {m.i32(m.user + 0x37C)}" if n == 10 else "") + (f", tree {m.i32(m.user + 0x120)}, food {item(m, 28)}" if n == 27 else "") + (f", Dave's line {m.said}" if m.said else ""))
    m = shop(1, 1); steps = []
    for _ in range(4): money(m, 9000); m.call(0x49B2C0, m.store, 21); steps.append(10 * (9000 - money(m)))
    out.append(f"slots one after the other {steps}"); m = shop(1, 1); money(m, 9000); m.call(0x49B2C0, m.store, 9); one = money(m); m.call(0x49B2C0, m.store, 9); out.append(f"9 again: paid {10 * (one - money(m))}, record {item(m, 9)}, sold out {yes(m.call(0x499530, edi=9, ebx=m.store))}"); m = shop(1, 1); money(m, 499); m.call(0x49B2C0, m.store, 0); out.append(f"0 with 4,990: paid {10 * (499 - money(m))}, dialog {m.asked}")
    m = shop(1, 1, answer=1001); money(m, 9000); m.call(0x49B2C0, m.store, 0); out.append(f"0, answer no: paid {10 * (9000 - money(m))}")
    return "; ".join(out)
def limits():
    out = []; m = shop(1, 1); money(m, 9000); full = lambda n: yes(m.call(0x499530, edi=n, ebx=m.store))
    for n, values in ((14, (0, 1010, 1015, 1016)), (15, (1015, 1016)), (28, (1009, 1010)), (21, (3, 4)), (24, (1,)), (20, (1,))): out.append(f"{n} " + " ".join(f"{v}:{full(n)}" for v in values if item(m, n, v) is not None))
    once = {n: full(n) for n in (0, 9, 13, 16, 17, 18, 19, 20, 22, 23, 24, 25, 27, 29) if item(m, n, 1)}; out.append(f"owned once and still sold {[n for n in once if not once[n]]}")
    out.append(f"marigold {full(10)}"); m.put(m.user + 0x37C, 32); out.append(f"with 32 plants {full(10)}")
    for place in (1, 2, 3): m.put(m.pots(0) + 4, place); out.append(f"one of them at place {place} {full(10)}")
    m.put(m.user + 0x37C, 0); m.call(0x49B2C0, m.store, 10); out.append(f"just bought {full(10)}, the next one {full(11)}"); m.now += DAY; out.append(f"next day {full(10)}")
    return "sold out: " + "; ".join(out)
def offered():
    """Items that are not drawn at all (0x499630) and those drawn with "coming soon" (0x4994A0)."""
    out = []
    for level, done in ((1, 0), (35, 0), (41, 0), (45, 0), (1, 1)):
        m = shop(level, done); f = lambda a: [n for n in range(30) if n not in (9, 26) and yes(m.call(a, eax=n, ecx=m.store))]; out.append(f"level {level}, adventure finished {done}: not drawn {f(0x499630)}, coming soon {f(0x4994A0)}")
    item(m, 18, 1); item(m, 27, 1); out.append(f"with items 18 and 27: coming soon {f(0x4994A0)}"); item(m, 28, 1005); out.append(f"after the first visit to the tree: coming soon {f(0x4994A0)}"); return "; ".join(out)
def all_plants():
    m = shop(1, 1); money(m, 9000); m.put(m.user + 0x50, 50); [item(m, n, 1) for n in range(8)]; m.call(0x49B2C0, m.store, 8); return f"the last of the nine plants bought: line {m.said}, waits for a click {m.read(m.store + 0x1A4, 1)[0]}, then shows an offer {m.read(m.store + 0x248, 1)[0]}"

GARDEN = [clock_back, wrong_tool, leaving, sell, (sell, 1001), where, barrow, order, golden, new_day, midnight, tools, idle, chocolate, full, water_gap, snail_clock]; TREE = [(tree_says, h) for h in (1, 3, 8, 30, 50, 100, 500, 1000, 1001)] + [(tree_place, 0)]; SHOP = [pages, offered, buy, limits, all_plants]
def run(job):
    f, args = (job[0], job[1:]) if isinstance(job, tuple) else (job, ())
    try: return f"{f.__name__}: {f(*args)}"
    except Exception as e: return f"{f.__name__}{args}: not run: {type(e).__name__} {str(e)[:160]}"

if __name__ == "__main__":
    began = time.time(); what = sys.argv[1:] or ["garden", "tree", "shop"]
    with ProcessPoolExecutor(4) as pool:
        for text in pool.map(run, [j for w in what for j in {"garden": GARDEN, "tree": TREE, "shop": SHOP}[w]]): print(text)
    print(f"{time.time() - began:.0f} s")
