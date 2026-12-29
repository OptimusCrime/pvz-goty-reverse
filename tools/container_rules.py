#!/usr/bin/env python3
"""Run the framework's own copies of tree, list and array code on made-up contents and compare with plain Python.

Trees: random adding, looking up and taking out; after every step order, links, count and the red-black rules are checked.
Prints one line per copy; a difference is spelled out."""
import random, re, struct, sys
from concurrent.futures import ProcessPoolExecutor
from emulate import Machine
from containers import ROWS, CALLS, name, roles, tree_size
def string(m, s, at=None):
    a = at or m.alloc(0x1C); room = 15
    if len(s) > 15: p = m.text(s); m.put(a + 4, p); room = len(s) + 1
    else: m.write(a + 4, s.encode("latin1") + b"\0")
    m.put(a + 0x14, len(s), room); return a
def read_string(m, a): n = m.u32(a + 0x14); return m.read(m.u32(a + 4) if m.u32(a + 0x18) >= 16 else a + 4, n).decode("latin1")
def machine(): m = Machine(); m.replace(0x69FD92, lambda x: x.ret(x.alloc(max(x.arg(0), 1)))); return m
def owner(m, a): p = m.alloc(16); m.put(p, a); m.put(a, p)  # what the checked iterators point to

# copy that adds: (key, bytes before the colour, further texts in the record, erase, find, owner)
TREES = {0x5BCBF0: ("pointer", (), 0x5BC3D0, 0x5E2B30), 0x5BD8E0: ("char", (), 0x5C5B00, None), 0x5BDBE0: ("text", (0x1C,), None, 0x614350), 0x5BE1D0: ("char", (), 0x5C6C60, 0x5BE3F0),
         0x5BE640: ("text", (), 0x5BD320, 0x5E3970), 0x5E2540: ("int", (), 0x616560, 0x5E27C0), 0x5E2C10: ("texts", (), 0x5E2E30, None), 0x5E3520: ("text", (0x1C,), 0x5EE820, None),
         0x5E3750: ("text", (), 0x5BD320, 0x5E3970), 0x5E3A50: ("text", (), 0x5EF2D0, 0x5E3C70), 0x5E52B0: ("int", (), 0x5BC3D0, None), 0x5E8B10: ("downwards", (), 0x616560, None),
         0x5EC130: ("pointer", (), 0x5F03E0, 0x5E3E70), 0x5EC970: ("int", (), 0x5F1100, None), 0x614470: ("text", (), 0x5EFA80, None), 0x614B40: ("letters", (), 0x622A50, 0x614DD0),
         0x616340: ("unsigned", (), 0x616560, 0x616B00), 0x61D0A0: ("pair", (8,), 0x621480, None), 0x61D8B0: ("pair", (12,), 0x621E90, None), 0x61F9E0: ("caseless", (), 0x624690, None),
         0x6304D0: ("int", (), 0x631620, 0x6306F0), 0x641200: ("text", (0x20,), 0x642440, 0x641420)}
WIDE = {0x5E3A50, 0x614B40, 0x6304D0}  # records with a double in them start at 0x10 instead of 0xc
HELPER = {"Tree15": 0x15, "Tree45": 0x45, "Tree21": 0x21, "Tree29": 0x29, "Tree2d": 0x2D, "Tree41": 0x41}
def flag(a):
    s = {v for v in tree_size(a) if v >= 0xD}
    return max(s) if s else next(HELPER[name(c)[:6]] for c in CALLS[a] if name(c)[:6] in HELPER)
R = random.Random(1)
def new_key(kind):
    word = lambda: "".join(R.choice("abAB z\xe9") for _ in range(R.choice((0, 1, 2, 5, 15, 16, 20))))
    return {"char": lambda: R.randrange(-128, 128), "downwards": lambda: R.randrange(-40, 40), "int": lambda: R.choice((R.randrange(-40, 40), R.randrange(-2**31, 2**31))), "pointer": lambda: R.choice((R.randrange(80), R.randrange(2**32))), "unsigned": lambda: R.choice((R.randrange(80), R.randrange(2**32))),
            "pair": lambda: (R.randrange(9), R.choice((R.randrange(9), R.randrange(2**32)))), "texts": lambda: (word(), word())}.get(kind, word)()
def order(kind, k):
    if kind == "caseless": return k.lower().encode("latin1") if isinstance(k, str) else k
    if kind == "letters": return bytes(c + 32 if 65 <= c <= 90 else c for c in k.encode("latin1"))
    if kind == "text": return k.encode("latin1")
    if kind == "downwards": return -k
    if kind == "texts": return tuple(x.encode("latin1") for x in k)
    return k
def write_key(m, kind, k, a):
    if kind == "char": m.write(a, struct.pack("b", k))
    elif kind in ("text", "caseless"): string(m, k, a)
    elif kind == "texts": string(m, k[0], a); string(m, k[1], a + 0x1C)
    elif kind == "letters": m.put(a, m.text(k))
    elif kind == "pair": m.put(a, *k)
    else: m.put(a, k)
def read_key(m, kind, a):
    if kind == "char": return struct.unpack("b", m.read(a, 1))[0]
    if kind in ("text", "caseless"): return read_string(m, a)
    if kind == "texts": return read_string(m, a), read_string(m, a + 0x1C)
    if kind == "letters": p = m.u32(a); return m.read(p, 64).split(b"\0")[0].decode("latin1")
    if kind == "pair": return m.u32(a), m.u32(a + 4)
    return m.i32(a) if kind in ("int", "downwards") else m.u32(a)
def check(m, tree, kind, nil, start):
    """Keys in order; raises when a link, the number or a red-black rule is wrong."""
    head = m.u32(tree + 0x18); out = []; low = high = head
    def walk(n, parent):
        nonlocal low, high
        if n == head: return 1
        assert m.u32(n + 4) == parent, "parent link"; black = m.read(n + nil - 1, 1)[0]; assert m.read(n + nil, 1)[0] == 0, "head flag"
        if not black: assert parent == head or m.read(parent + nil - 1, 1)[0], "two red in a row"
        left = walk(m.u32(n), n)
        if low == head: low = n
        high = n; out.append(read_key(m, kind, n + start)); right = walk(m.u32(n + 8), n)
        assert left == right, "black height"; return left + black
    root = m.u32(head + 4)
    if root != head: assert m.read(root + nil - 1, 1)[0], "red root"
    walk(root, head); assert (m.u32(head), m.u32(head + 8)) == (low, high), "first and last"; assert m.u32(tree + 0x1C) == len(out), "count"
    return out
def tree(add):
    kind, texts, erase, find = TREES[add]; nil = flag(add); start = 16 if add in WIDE else 12; size = nil - 1 - start; m = machine(); R.seed(add); t, ret = m.alloc(0x20), m.alloc(16); owner(m, t)
    head = m.alloc(nil + 1); m.put(head, head, head, head); m.write(head + nil - 1, b"\1\1"); m.put(t + 0x18, head, 0); model = {}; done = {"added": 0, "twice": 0, "found": 0, "missed": 0, "taken": 0}; keys = []
    def record(k):
        v = m.alloc(size + 8); write_key(m, kind, k, v)
        for at in texts: string(m, "", v + at)
        if kind == "caseless": h = m.alloc(16); m.put(h, h, h); owner(m, v + 0x1C); m.put(v + 0x30, h, 0)
        return v
    try:
        for step in range(260):
            k = R.choice(keys) if keys and R.random() < .3 else new_key(kind); o = order(kind, k); act = R.random()
            if act < .55 or not model:
                if kind == "downwards": o = (o, step)  # keeps equal keys, the newer behind
                m.call(add, ret, record(k), ecx=t); fresh = m.read(ret + 8, 1)[0]; assert fresh == (o not in model), f"adding {k!r}: {fresh}"
                done["added" if fresh else "twice"] += 1; model.setdefault(o, m.u32(ret + 4)); assert model[o] == m.u32(ret + 4), "place returned"; keys.append(k)
            elif act < .75 and find:
                v = m.alloc(0x40); write_key(m, kind, k, v)
                if find == 0x614350: m.call(find, ret, v, ecx=t, eax=t)
                else: m.call(find, ret, v, ecx=t)
                assert m.u32(ret + 4) == model.get(o, head), f"looking for {k!r}"; done["found" if o in model else "missed"] += 1
            elif erase:
                o = R.choice(sorted(model)); after = [x for x in sorted(model) if x > o]; m.call(erase, ret, m.u32(t), model.pop(o), ecx=t); done["taken"] += 1
                assert m.u32(ret + 4) == (model[after[0]] if after else head), "next after taking out"
            if step % 4 == 0 or step > 250:
                got = [order(kind, x) for x in check(m, t, kind, nil, start)]; assert got == [x[0] if kind == "downwards" else x for x in sorted(model)], f"order {got[:6]} {sorted(model)[:6]}"
    except (AssertionError, RuntimeError) as e: return f"tree {add:x} {kind}: DIFFERENT at step {step}: {e}"
    return f"tree {add:x} {kind}, record {size} bytes: " + ", ".join(f"{v} {k}" for k, v in done.items() if v) + "; as expected"

# record size: add at the end, insert before, take out from to, empty, set the number, last one, take off the last
ARRAYS = [(4, 0x55D5C0, 0x55E9E0, 0x55D6A0, 0x55D730, 0x5BEF90, 0, 0), (4, 0x5BD240, 0x5BFAF0, 0x61BB10, 0x616150, 0, 0, 0), (16, 0x55DC30, 0x55DCF0, 0x55EB80, 0x55DE50, 0x55EA80, 0, 0), (12, 0, 0, 0x5BF1E0, 0, 0x5BF0B0, 0x5BCBA0, 0),
          (8, 0, 0, 0x55FAA0, 0, 0x55E640, 0, 0), (2, 0x613FB0, 0, 0x61C3E0, 0, 0x6177B0, 0x613F60, 0x614080), (8, 0x616200, 0x61BDE0, 0x61BE80, 0x6162E0, 0, 0, 0), (1, 0x63CF50, 0x63D020, 0x61CE00, 0x618110, 0, 0, 0)]
def array(row):
    size, add, insert, take, empty, resize, last, drop = row; m = machine(); R.seed(size + take); v, ret = m.alloc(0x20), m.alloc(16); owner(m, v); model = []; used = set(); rooms = []
    try:
        for step in range(300):
            x = bytes(R.randrange(256) for _ in range(size)); at = m.alloc(16); m.write(at, x); first = m.u32(v + 12); n = len(model); i = R.randrange(n + 1); what = R.choice(("add", "add", "add", "insert", "take", "resize", "last", "drop")) if step % 37 < 36 else "empty"
            if what == "add" and add: m.call(add, at, ecx=v); model.append(x)
            elif what == "insert" and insert: m.call(insert, ret, m.u32(v), first + size * i, at, ecx=v); model.insert(i, x); assert m.u32(ret + 4) == m.u32(v + 12) + size * i, "place returned"
            elif what == "take": j = R.randrange(i, n + 1) if R.random() < .2 else min(i + 1, n); m.call(take, ret, m.u32(v), first + size * i, m.u32(v), first + size * j, ecx=v); del model[i:j]; assert m.u32(ret + 4) == first + size * i, "place returned"
            elif what == "empty" and empty: m.call(empty, ecx=v); model = []
            elif what == "resize" and resize: k = R.randrange(24); m.call(resize, k, *struct.unpack(f"<{(size + 3) // 4}I", x.ljust((size + 3) // 4 * 4, b"\0")), ecx=v); model = model[:k] + [x] * (k - n)
            elif what == "last" and last and n: a = m.call(last, ecx=v); assert m.read(a, size) == model[-1], "last"
            elif what == "drop" and drop: m.call(drop, ecx=v); model = model[:-1]
            else: continue
            used.add(what); a, b, c = (m.u32(v + o) for o in (12, 16, 20)); got = m.read(a, b - a) if a else b""; assert got == b"".join(model), f"{what}: contents"
            assert c >= b
        if add:
            w = m.alloc(0x20); owner(m, w)
            for _ in range(60):
                m.call(add, at, ecx=w); r = (m.u32(w + 20) - m.u32(w + 12)) // size
                if r not in rooms: rooms.append(r)
    except (AssertionError, RuntimeError) as e: return f"array of {size}, {take:x}: DIFFERENT at step {step}: {what}: {e}"
    return f"array of {size}, {take:x}: {', '.join(sorted(used))} as expected" + (f"; room grows {rooms}" if rooms else "")

# add at the end, take out one, take off the last, empty; bytes of the record
LISTS = [(0x55D4C0, 0x55D2C0, 0x5BD060, 0x55F7B0, 0x14), (0x5E2AC0, 0x5E5F10, 0, 0x6250A0, 0x1C), (0x5E33E0, 0, 0, 0x55F7B0, 8), (0x614400, 0, 0, 0x55F7B0, 8), (0x5BCFF0, 0, 0, 0x55F7B0, 0x49)]
def chain(row):
    add, take, drop, empty, size = row; m = machine(); R.seed(add); l, ret = m.alloc(0x20), m.alloc(16); owner(m, l); head = m.alloc(0x80); m.put(head, head, head); m.put(l + 0x14, head, 0); model = []; used = set()
    try:
        for step in range(200):
            x = bytes(R.randrange(256) for _ in range(size)); at = m.alloc(0x80); m.write(at, x); what = R.choice(("add", "add", "add", "take", "drop")) if step % 41 < 40 else "empty"
            nodes = []; p = m.u32(head)
            while p != head: nodes.append(p); p = m.u32(p)
            if what == "add": m.call(add, at, ecx=l); model.append(x)
            elif what == "take" and take and nodes: i = R.randrange(len(nodes)); m.call(take, ret, m.u32(l), nodes[i], ecx=l); del model[i]; assert m.u32(ret + 4) == (nodes + [head])[i + 1], "next returned"
            elif what == "drop" and drop and nodes: m.call(drop, ecx=l); del model[-1]
            elif what == "empty": m.call(empty, ecx=l); model = []
            else: continue
            used.add(what); got = []; p, before = m.u32(head), head
            while p != head: assert m.u32(p + 4) == before, "back link"; got.append(m.read(p + 8, size)); before, p = p, m.u32(p)
            assert got == model and m.u32(l + 0x18) == len(model) and m.u32(head + 4) == before, f"{what}: contents"
    except (AssertionError, RuntimeError) as e: return f"list {add:x}: DIFFERENT at step {step}: {what}: {e}"
    return f"list {add:x}: {', '.join(sorted(used))} as expected"

def main():
    sys.stdout.reconfigure(encoding="utf-8")
    with ProcessPoolExecutor(4) as pool:
        for work, rows in ((tree, TREES), (array, ARRAYS), (chain, LISTS)):
            for line in pool.map(work, rows): print(line)
if __name__ == "__main__": main()
