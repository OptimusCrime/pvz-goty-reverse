#!/usr/bin/env python3
"""Every copy of the framework's "take out of a map" and "put into a map at a place" run on random red-black trees of our own and compared with a sorted list.

  python tools/tree_rules.py [address ...]
A record: left 0, up 4, right 8, value, colour (0 red) one byte before the mark of the end record. Map: end record at 0x18, count at 0x1c.
"""
import random, re, sys
from concurrent.futures import ProcessPoolExecutor
from brief import IMG, MD, ROWS, by_copy, offset
from framework_rules import machine
by_copy()

def code(f): return list(MD.disasm(IMG[offset(f):offset(f) + int(ROWS[f]["size"])], f))
def mark(f, near=3):
    """Offset of the end mark in a record: from the first test of it, or from the small function that is asked for its place (add eax, offset; ret); if the
    function has neither, from those it calls."""
    below = []
    for i in code(f):
        if i.mnemonic == "movsx" and (h := re.search(r"byte ptr \[e.. \+ (0x[0-9a-f]+|\d+)\]", i.op_str)) and int(h[1], 0) > 12: return int(h[1], 0)
        if i.mnemonic == "call" and i.op_str.startswith("0x") and (g := int(i.op_str, 16)) in ROWS:
            two = code(g)[:2]
            if len(two) == 2 and two[1].mnemonic == "ret" and two[0].mnemonic == "add" and two[0].op_str.startswith("eax, ") and int(two[0].op_str[5:], 0) > 12: return int(two[0].op_str[5:], 0)
            if re.match(r"(Map|Tree)", ROWS[g]["name"]): below.append(g)
    return next((v for g in below if near and (v := mark(g, near - 1))), None)
def fresh(x):
    m = machine()
    def record(k): a = k.alloc(x + 0x40); k.write(a, bytes(x + 0x40)); k.put(a, k.arg(0), k.arg(1), k.arg(2)); k.write(a + x - 1, bytes([k.arg(4) & 255, 0])); k.ret(a, 0x14)
    for a in (0x5C42F0, 0x624F80): m.replace(a, record)  # two kinds of values hold a map or list of their own: the record is made here
    m.replace(0x5A2150, lambda x: x.ret(0))
    for a in (0x5BDB10, 0x5BDDE0): m.replace(a, lambda x: x.ret(x.ecx, 4))
    return m  # what a letter's record holds is freed elsewhere
class Tree:
    def __init__(self, m, x, r, height):
        self.m, self.x, self.order = m, x, []; self.a = m.alloc(0x40); self.end = self.node(1, 1)
        def grow(h, red):
            if h == 0 and (red or r.random() < .5): return self.end
            if h and (red or r.random() < .55): colour, below = 1, h - 1
            else: colour, below = 0, h
            left = grow(below, not colour); n = self.node(colour, 0); self.order.append(n); right = grow(below, not colour); m.put(n, left, 0, right)
            for c in (left, right): c != self.end and m.put(c + 4, n)
            return n
        root = grow(height, True); m.put(self.end + 4, root); root != self.end and m.put(root + 4, self.end); self.ends(); m.put(self.a + 0x18, self.end, len(self.order))
    def node(self, colour, end): a = self.m.alloc(self.x + 0x40); self.m.write(a, bytes(self.x + 0x40)); self.m.write(a + self.x - 1, bytes([colour, end])); return a
    def ends(self): o = self.order or [self.end]; self.m.put(self.end, o[0]); self.m.put(self.end + 8, o[-1])
    def wrong(self):
        """What is not as it should be: order, links, colours, first and last, count."""
        m, x, got = self.m, self.x, []; bad = []; sys.setrecursionlimit(5000)
        def walk(n, up, red):
            if n == self.end: return 0
            colour = m.read(n + x - 1, 1)[0]
            if m.u32(n + 4) != up: bad.append("link up")
            if red and not colour: bad.append("two red")
            a = walk(m.u32(n), n, not colour); got.append(n); b = walk(m.u32(n + 8), n, not colour)
            if a != b: bad.append("heights")
            return a + colour
        root = m.u32(self.end + 4); walk(root, self.end, False)
        if root != self.end and not m.read(root + x - 1, 1)[0]: bad.append("root red")
        if got != self.order: bad.append("order")
        o = self.order or [self.end]
        if (m.u32(self.end), m.u32(self.end + 8)) != (o[0], o[-1]): bad.append("first or last")
        if m.u32(self.a + 0x1C) != len(self.order): bad.append("count")
        return bad
def erase(f):
    r = random.Random(f); x = mark(f); done = 0
    for round_ in range(14):
        m = fresh(x); t = Tree(m, x, r, r.randint(0, 3)); out = m.alloc(16)
        while t.order:
            i = r.randrange(len(t.order)); n = t.order.pop(i); after = t.order[i] if i < len(t.order) else t.end
            m.call(f, out, t.a, n, ecx=t.a); done += 1; bad = t.wrong()
            if m.u32(out + 4) != after: bad.append("answer")
            if bad: return f, "erase", done, bad
    return f, "erase", done, []
def insert(f):
    r = random.Random(f); x = mark(f) + 1; done = 0  # it asks for the colour, one byte before the mark
    for round_ in range(10):
        m = fresh(x); t = Tree(m, x, r, r.randint(0, 3)); out, value = m.alloc(16), m.alloc(0x400); m.write(value, bytes(0x400))
        for _ in range(14):
            if t.order:
                places = [(n, s) for n in t.order for s in (0, 1) if m.u32(n + (0 if s else 8)) == t.end]; n, left = r.choice(places); i = t.order.index(n) + (0 if left else 1)
            else: n, left, i = t.end, 1, 0
            m.call(f, out, left, n, value, ecx=t.a); new = m.u32(out + 4); t.order.insert(i, new); done += 1; bad = t.wrong()
            if bad: return f, "insert", done, bad
    return f, "insert", done, []
def one(f):
    kind = insert if "Insert" in ROWS[f]["name"] else erase
    try: return kind(f)
    except Exception as e: return f, kind.__name__, 0, [f"{type(e).__name__} {str(e)[:150]}"]
if __name__ == "__main__":
    wanted = [int(a, 16) for a in sys.argv[1:]] or [f for f, r in ROWS.items() if re.match(r"Map_(Erase|Insert)_", r["name"])]; total = {}
    with ProcessPoolExecutor(8) as pool: done = list(pool.map(one, wanted))
    for f, kind, n, bad in done:
        if bad: print(f"{f:#x} {ROWS[f]['name']}: after {n}: {'; '.join(bad)}")
        a = total.setdefault(kind, [0, 0, 0]); a[0] += 1; a[1] += not bad; a[2] += n
    for kind, (all_, good, n) in total.items(): print(f"{kind}: {good} of {all_} copies right in {n} steps: order, links, colours, heights, first and last, count" + (" and the record that follows" if kind == "erase" else ""))
    print("PASS" if all(not d[3] for d in done) else "DIFFERENT")
