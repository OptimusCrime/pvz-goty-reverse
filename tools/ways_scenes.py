#!/usr/bin/env python3
"""Whole levels drawn by the original in the emulator (tools/scene.py): order, layers and side effects of drawing, against the notes. Needs tools/scene_pictures.py and tools/pictures.py write once.

  python tools/ways_scenes.py [names]
"""
import collections, sys
from concurrent.futures import ProcessPoolExecutor
from unicorn import UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_EDI
from scene import SCENES, street
CLAIMS = []
def claim(note, text, parts, join, again=False):
    """The function is run once for each part, side by side; join makes text and verdict of the answers."""
    def add(f): CLAIMS.append((note, text, f, parts, join)); return f
    return add
POOLS = {"zombie": (0xA8, 0x168), "plant": (0xC4, 0x14C), "shot": (0xE0, 0x94), "coin": (0xFC, 0xD8), "mower": (0x118, 0x48), "item": (0x134, 0xEC)}
def drawn(m, g=None):
    """Draws the board; the list it goes through as (kind, layer, record)."""
    out = []
    def grab(*_): n = m.u.reg_read(UC_X86_REG_EDI); out.append([tuple(m.u32(m.esi - 8 + 12 * i + 4 * j) for j in range(3)) for i in range(n)])
    h = m.u.hook_add(UC_HOOK_CODE, grab, begin=0x41A43A, end=0x41A43A); m.u.ctl_flush_tb(); m.call(0x41E590, g or m.canvas(), ecx=m.board); m.u.hook_del(h); return out[0]
def state(m):
    out = {"board": (m.read(m.board, 0x57D8), 0), "program": (m.read(m.app, 0xA18), 0), "player": (m.read(m.user, 0x6500), 0)}
    for name, (head, size) in POOLS.items(): out[name] = m.read(m.u32(m.board + head), size * m.u32(m.board + head + 4)), size
    return out
def changed(a, b): return {k: d for k, (x, size) in a.items() if (d := sorted({(i // 4 * 4) % size if size else i // 4 * 4 for i in range(max(len(x), len(b[k][0]))) if x[i:i + 1] != b[k][0][i:i + 1]}))}

ORDER = "board.md What is drawn in which order"
@claim(ORDER, "sorted by layer, things on the same layer by the place of their record in memory", ("day", "graves", "pool", "storm", "boss", "zoo1", "mode51"),
       lambda r: (f"{sum(x[0] for x in r)} things in {len(r)} levels, {sum(x[1] for x in r)} pairs on the same layer", all(x[2] for x in r) and sum(x[1] for x in r) > 50))
def order(s): l = drawn(SCENES[s]()); return len(l), sum(x[1] == y[1] for x, y in zip(l, l[1:])), l == sorted(l, key=lambda e: e[1:])
def together(r):
    out = collections.defaultdict(set); [out[k].add(v) for x in r for k, v in x]; out = {k: sorted(v) for k, v in sorted(out.items())}
    return f"{out}", out == {"ice": [200002], "item 1": [301003], "item 12": [302000], "item 7": [302000], "last enemy": [317002, 337002, 347002, 347003], "mower": [306000], "shadow of a shot": [200003]}
@claim(ORDER, "layers of what stands in the rows, without 10,000 per row (the last enemy with it): item 1 grave, 7 vase, 12 brain", ("day", "graves", "pool", "roof", "boss", "zoo1", "zoo2", "mode51", "mode61", "mode70"), together)
def layers(s):
    m = SCENES[s](); names = {20: "mower", 11: "ice", 22: "last enemy", 19: "shadow of a shot"}
    return [(f"item {m.u32(at + 8)}" if kind == 23 else names[kind], layer if kind == 22 else layer % 10000 + layer // 100000 * 100000) for kind, layer, at in drawn(m) if kind == 23 or kind in names]
@claim(ORDER, "drawing changes nothing of the level but the four counters for the frame rate; drawn again it is the same picture", ("day", "pool", "storm", "boss", "mode43", "mode51", "mode70"),
       lambda r: (f"changed {r[0][0]}, same picture again {[x[1] for x in r]}", all(x == ({"board": ["0x5588", "0x57a4", "0x57a8", "0x57ac"]}, True) for x in r)))
def nothing(s): m = SCENES[s](); g = m.canvas(); a = state(m); drawn(m, g); p = m.seen(); c = changed(a, state(m)); drawn(m, g); return {k: [hex(v) for v in d] for k, d in c.items()}, m.seen() == p
def both(r):
    d = [changed(r[i], r[i + 1]) for i in range(0, len(r), 2)]; return f"after 600 more updates different: {[{k: [hex(x) for x in v] for k, v in x.items()} for x in d]}", all(set(x) <= {"board"} and set(x.get("board", ())) <= {0x5588, 0x57A4, 0x57A8, 0x57AC, 0x57B0} for x in d)
@claim(ORDER, "after one picture in both, a level drawn after every 40th update goes on exactly like one not drawn any more", (("day", 0), ("day", 40), ("pool", 0), ("pool", 40), ("boss", 0), ("boss", 40)), both)
def apart(p):
    m = SCENES[p[0]](); g = m.canvas(); drawn(m, g)
    for _ in range(15):
        m.step(40)
        if p[1]: drawn(m, g)
    return state(m)

@claim("board_life.md The pool", "the lasting effect of the pool by day starts with the first update after the first picture, by night there is none", ("pool", "fog"), lambda r: (f"effect (board 0x5638) after 300 updates without a picture, 1 update after one: by day {r[0]}, by night {r[1]}", r == [(False, True), (False, False)]))
def sparkle(s): m = SCENES[s](); a = m.u32(m.board + 0x5638) > 0; drawn(m); m.step(1); return a, m.u32(m.board + 0x5638) > 0

def view(r):
    move, choice, hold = r[0]; waits = r[1]
    return f"the view moves from {move[0]} to {move[1]} ms by {move[2]}; the choice slides from {choice[0]} to {choice[1]} ms, up by {choice[2]}; the clock stands at {hold}; without a picture after 100 updates it is at {waits}", 1500 <= move[0] <= 1700 and 3300 <= move[1] <= 3500 and move[2] == 600 and 4000 <= choice[0] <= 4050 and 4200 <= choice[1] <= 4250 and hold == 4250 and waits == 0
@claim("intro.md Timetable of a usual level", "level 9 with the real plant choice and widget manager: 0, 1,500 to 3,500 by 600, 4,000 to 4,250, there it stands; the clock begins only after the first picture", (True, False), view)
def timetable(picture):
    m = street(9, 0, picture=picture)(); w = m.u32(m.board + 0x174); s = m.u32(m.app + 0x874); x, y = [], []
    for _ in range(500 if picture else 100): m.call(0x54F640, ecx=m.mgr); t = m.i32(w + 8); x.append((t, m.i32(m.board + 0x40))); y.append((t, m.i32(s + 0x44)))
    if not picture: return x[-1][0]
    span = lambda l: (lambda c: (c[0], c[-1], abs(l[-1][1] - l[0][1])))([b[0] for a, b in zip(l, l[1:]) if a[1] != b[1]])
    return span(x), span(y), x[-1][0]

def run(job):
    i, part = job
    try: return CLAIMS[i][2](part)
    except Exception as e: return f"not run: {part}: {type(e).__name__} {str(e)[:300]}"
def main(processes=10):
    todo = [i for i, c in enumerate(CLAIMS) if not sys.argv[1:] or c[2].__name__ in sys.argv[1:]]; good = 0; jobs = [(i, p) for i in todo for p in CLAIMS[i][3]]
    with ProcessPoolExecutor(processes) as pool: got = dict(zip(jobs, pool.map(run, jobs)))
    for i in todo:
        r = [got[i, p] for p in CLAIMS[i][3]]; bad = [x for x in r if isinstance(x, str)]; text, ok = (bad[0], False) if bad else CLAIMS[i][4](r); good += ok
        print(f"{'agrees' if ok else 'DIFFERS'}: {CLAIMS[i][0]}: {CLAIMS[i][1]}\n    {text}")
    print(f"{good} of {len(todo)} agree"); sys.exit(good != len(todo))
if __name__ == "__main__": main()
