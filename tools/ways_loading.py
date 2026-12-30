#!/usr/bin/env python3
"""The game's own maps and lists, its start, its loading and what it saves, run in the emulator on made-up files, services and parts. One line per claim.

  python tools/ways_loading.py [part of a check's name ...]
"""
import random, re, struct, sys, zlib
from concurrent.futures import ProcessPoolExecutor
from emulate import IMPORTS
from framework_rules import machine, string, told
CLAIMS = []
def claim(note, text, again=False): return lambda f: CLAIMS.append((note, text, f, again)) or f
def imported(m, name, action): m.import_(next(a for a, n in IMPORTS.items() if n == name), action)

# Maps: random work on them next to a sorted Python list
def stops(m):
    """The library's check for wrong use and its errors end the run here."""
    def wrong(x): x.bad = "wrong use"; x.u.emu_stop()
    def thrown(x): x.bad = "error: " + x.read(x.u32(x.arg(0) + 0x10) if x.u32(x.arg(0) + 0x24) > 15 else x.arg(0) + 0x10, 40).split(b"\0")[0].decode("latin1"); x.u.emu_stop()
    m.replace(0x6A05B2, wrong); m.replace(0x6A7576, thrown)
def outcome(m, *a, **k):
    try: m.call(*a, limit=2_000_000, **k); return "goes on"
    except RuntimeError as e: return str(e).split(": ", 1)[1]
STATIC = 0x7E3EF4
class Map:
    """One kind of map: place of the head mark in a node, of the key, and how the original's copies want their arguments."""
    def __init__(self, m, kind):
        self.m, self.kind = m, kind; self.mark, self.key, self.make, self.keys, self.order = KINDS[kind][:5]; self.fn = KINDS[kind][5]
        self.a = STATIC if kind == "pictures" else m.alloc(0x40)
        if self.make: m.call(self.make, *[self.a] * (self.a != STATIC))
        else:
            p, e = m.alloc(4), m.alloc(self.mark + 8); m.put(p, self.a); m.put(self.a, p); m.put(e, e, e, e); m.write(e + self.mark - 1, b"\1\1"); m.put(self.a + 0x18, e, 0)
        self.head = m.u32(self.a + 0x18); self.nodes = []  # in order: (key, node)
    def owner(self): return self.m.u32(self.a)
    def pair(self, k, v=7):
        m = self.m
        if isinstance(k, str): p = m.alloc(0x6500 if self.kind == "players" else 0x40); m.write(p, m.read(string(m, k), 0x1C)); self.kind == "players" or m.put(p + 0x1C, v); return p
        p = m.alloc(0x40); m.put(p, k); m.put(p + (8 if self.kind == "music" else 4), v); return p
    def rank(self, k): return self.order(k)
    def place(self, k): return next((i for i, (q, _) in enumerate(self.nodes) if not self.rank(q) < self.rank(k)), len(self.nodes))
    def has(self, k): i = self.place(k); return i < len(self.nodes) and self.rank(self.nodes[i][0]) == self.rank(k)
    def node(self, i): return self.nodes[i][1] if 0 <= i < len(self.nodes) else self.head
    def read_key(self, n):
        m, at = self.m, n + self.key; first = self.keys[0]
        return told(m, at) if isinstance(first, str) else m.read(at, 1)[0] - 256 * (m.read(at, 1)[0] > 127) if self.mark == 0x21 or self.kind == "letters" else m.i32(at) if min(self.keys) < 0 else m.u32(at)
    def wrong(self):
        """What is not as in the model: order, keys, links, colours, first and last, count."""
        m, x, bad, got = self.m, self.mark, [], []
        def walk(n, up, red):
            if m.read(n + x, 1)[0]: return 0 if n == self.head else bad.append("lost head") or 0
            c = m.read(n + x - 1, 1)[0]; bad.extend(["link up"] * (m.u32(n + 4) != up) + ["two red"] * (red and not c)); a = walk(m.u32(n), n, not c); got.append(n); b = walk(m.u32(n + 8), n, not c); bad.extend(["heights"] * (a != b)); return a + c
        root = m.u32(self.head + 4); walk(root, self.head, False); bad += ["root red"] * (root != self.head and not m.read(root + x - 1, 1)[0]) + ["order"] * (got != [n for _, n in self.nodes]) + ["count"] * (m.u32(self.a + 0x1C) != len(got))
        bad += ["keys"] * ([self.read_key(n) for n in got] != [k for k, _ in self.nodes]); ends = (got or [self.head])[0], (got or [self.head])[-1]; return bad + ["first or last"] * ((m.u32(self.head), m.u32(self.head + 8)) != ends)
    # the original's functions, by what they do
    def put_in(self, k):
        """find or make; gives (place, new?)"""
        m, f = self.m, self.fn["put"]; out, p = m.alloc(16), self.pair(k); how = f[1]
        if how == "text": n = m.u32(self.a + 0x1C); v = m.call(f[0], p, ecx=self.a) & 0xFFFFFFFF; return v - 0x28, m.u32(self.a + 0x1C) - n  # the framework's own, which gives the value
        if how == "ebx": m.call(f[0], out, p, ebx=self.a)
        elif how == "out in ebx": m.call(f[0], self.a, p, ebx=out)
        elif how == "static": m.call(f[0], out, p)
        elif how == "map first": m.call(f[0], self.a, out, p)
        return m.u32(out + 4), m.read(out + 8, 1)[0]
    def near(self, k, i):
        """put in with a place given as a hint"""
        m, f = self.m, self.fn["near"]; out, p = m.alloc(16), self.pair(k); how = f[1]
        if how == "eax": m.call(f[0], out, p, self.owner(), self.node(i), eax=self.a)
        elif how == "ebx": m.call(f[0], out, p, self.owner(), self.node(i), ebx=self.a)
        elif how == "static": m.call(f[0], p, self.owner(), self.node(i), ebx=out)
        return m.u32(out + 4)
    def value(self, k):
        m, f = self.m, self.fn["value"]; p = self.pair(k)
        return m.call(f[0], p, ebx=self.a) if f[1] == "ebx" else m.call(f[0], eax=p) if f[1] == "static" else m.call(f[0], self.a, p)
    def find(self, k):
        m, f = self.m, self.fn["find"]; out, p = m.alloc(16), self.pair(k)
        if f[1] == "static": m.call(f[0], edi=p, ebx=out)
        else: m.call(f[0], out, p, **{f[1]: self.a})
        return m.u32(out + 4)
    def out(self, n, owner=None):
        m, f = self.m, self.fn["out"]; o = m.alloc(16); a = (o, owner or self.owner(), n); m.call(f[0], *(a if f[1] == "static" else (self.a, *a))); return m.u32(o + 4)
    def range(self, n, k):
        m, f = self.m, self.fn["range"]; o = m.alloc(16); m.call(f[0], o, self.owner(), n, self.owner(), k, eax=self.a); return m.u32(o + 4)
    def step(self, what, n):
        m, f = self.m, self.fn[what]; it = m.alloc(8); m.put(it, self.owner(), n); m.call(f, esi=it); return m.u32(it + 4)
NUMBERS = [0, 1, 2, 5, 9, 0x7FFFFFFF, 0x80000000, 0xFFFFFFFF, 0x1000] + [37 * i for i in range(3, 30)]; SIGNED = [v - (v >> 31 << 32) for v in NUMBERS]; LETTERS = list(range(-128, 128, 9)) + [65, 66, 97, 98]
WORDS = ["", "a", "B", "ab", "Ab", "abc", "zz", "Zoe", "anna", "\xe4", "a name that is longer than fifteen letters", "a name that is longer than fifteen letter"] + [f"w{i * 7 % 40:02}" for i in range(24)]
same = lambda k: k; letters = lambda k: k.encode("latin1"); nocase = lambda k: bytes(c + 32 if 65 <= c <= 90 else c for c in k.encode("latin1"))
UNIQUE = list({nocase(w): w for w in WORDS}.values())
KINDS = {  # end mark, key, makes the empty map, keys, order, functions
 "old number to record": (0x15, 0xC, 0x4468B0, NUMBERS, same, {"put": (0x446680, "ebx"), "near": (0x446920, "eax"), "value": (0x4465D0, "ebx"), "out": (0x447410, ""), "range": (0x447120, "eax"), "next": 0x4477B0, "back": 0x447820}),
 "record to number": (0x15, 0xC, 0x446D30, SIGNED, same, {"put": (0x447240, "ebx"), "near": (0x446DA0, "eax"), "value": (0x446780, "ebx"), "out": (0x447410, ""), "range": (0x447120, "eax")}),
 "changed pictures": (0x15, 0xC, 0x446D30, NUMBERS, same, {"put": (0x44BAE0, "ebx"), "out": (0x447410, "")}),
 "pictures": (0x15, 0xC, 0x48E5B0, SIGNED, same, {"put": (0x48ED40, "static"), "near": (0x48E630, "static"), "value": (0x48E310, "static"), "find": (0x48E3E0, "static"), "out": (0x48F5C0, "static"), "range": (0x48EE30, "eax")}),
 "numbers by name": (0x2D, 0xC, 0x48E4D0, WORDS, letters, {"put": (0x48E860, "map first"), "find": (0x48E250, "esi"), "out": (0x48F120, ""), "range": (0x48E9F0, "eax"), "next": 0x48F550, "back": 0x523330}),
 "resources": (0x2D, 0xC, 0x48E4D0, WORDS, letters, {"put": (0x521F30, "map first"), "find": (0x48E250, "esi")}),
 "attributes": (0x45, 0xC, 0x4490F0, WORDS, letters, {"put": (0x6140E0, "text"), "find": (0x5288E0, "esi"), "out": (0x449310, ""), "range": (0x4491E0, "eax"), "next": 0x449830}),
 "music": (0x41, 0x10, 0, SIGNED, same, {"put": (0x461C50, "out in ebx"), "find": (0x461D50, "edi"), "back": 0x462190}),
 "letters of a font": (0x21, 0xC, 0, LETTERS, same, {"put": (0x522BC0, "out in ebx"), "near": (0x522530, "eax"), "value": (0x521D20, "map first"), "next": 0x523430, "back": 0x5233B0}),
 "loaded groups": (0x29, 0xC, 0, UNIQUE, nocase, {"put": (0x521E00, "out in ebx"), "back": 0x5232B0}),
 "players": (0x64B9, 0x10, 0x473CD0, UNIQUE, nocase, {"put": (0x473490, "map first"), "near": (0x473D50, "ebx"), "out": (0x4735E0, ""), "range": (0x4742E0, "eax"), "next": 0x4744D0, "back": 0x474580})}
def work(kind, seed, steps):
    """Random steps; what each function gives back and how the tree looks after each, against the list."""
    m = machine(); stops(m); r = random.Random(f"{kind} {seed}"); t = Map(m, kind); done = {}; bad = []
    def tally(what, good, detail): done[what] = done.get(what, 0) + 1; good or bad.append(f"{what} {detail}")
    if kind == "players" and seed == 0: steps = min(steps, 60)
    for i in range(steps):
        acts = [a for a in ("put", "near", "value") if a in t.fn] * (3 if i % 40 < 26 else 1) + [a for a in ("out", "find", "next", "back", "range") if a in t.fn] + ["out"] * 4 * ("out" in t.fn and i % 40 >= 26); what = r.choice(acts); k = r.choice(t.keys); at, had = t.place(k), t.has(k)
        if what == "put": n, new = t.put_in(k); tally(what, new == (not had) and (not had or n == t.node(at)), (k, new, had)); had or t.nodes.insert(at, (k, n))
        elif what == "near": hint = r.choice((at, at - 1, at, 0, len(t.nodes), r.randrange(len(t.nodes) + 1))); n = t.near(k, hint); tally(what, not had or n == t.node(at), (k, hint)); had or t.nodes.insert(at, (k, n))
        elif what == "value":
            v = t.value(k); n = v - t.key - 4 if had else m.u32(t.head) if at == 0 else 0
            if not had: n = v - t.key - 4; t.nodes.insert(at, (k, n))
            tally(what, n == t.node(at) and (had or m.u32(v) == 0), (k, had))
        elif what == "find": tally(what, t.find(k) == (t.node(at) if had else t.head), k)
        elif what in ("next", "back"):
            if not t.nodes: continue
            j = r.choice((0, len(t.nodes) - 1, r.randrange(len(t.nodes)))) + (what == "back" and r.random() < .3); tally(what, t.step(what, t.node(j)) == t.node(j + (1 if what == "next" else -1)), j)
        elif what == "out" and t.nodes: j = r.randrange(len(t.nodes)); n = t.nodes.pop(j)[1]; tally(what, t.out(n) == t.node(j), j)
        elif what == "range" and t.nodes and r.random() < .5: a = r.choice((0, r.randrange(len(t.nodes)))); b = min(len(t.nodes), a + r.choice((0, 1, 3, 99))); n = t.range(t.node(a), t.node(b)); del t.nodes[a:b]; tally(what, n == t.node(a), (a, b))
        w = t.wrong(); w and bad.append(f"after {what} {k!r}: {w}")
        if bad: break
    return done, bad
def maps(kinds, rounds=3, steps=170):
    out, bad = {}, []
    for k in kinds:
        total = {}
        for s in range(rounds):
            d, b = work(k, s, steps if k != "players" else 70)
            for a, n in d.items(): total[a] = total.get(a, 0) + n
            bad += [(k, *b)] * bool(b)
        out[k] = total
    return f"steps by kind {out}" + (f"; {bad}" if bad else ""), not bad and all(set(KINDS[k][5]) <= set(v) for k, v in out.items())
RIGHT = "random putting in (with and without a hint, right or wrong), looking up, taking out, ranges, next and back: each answer, order, links, colours, first, last and count as in a sorted list"
@claim("containers.md Maps", "saved files and changed pictures: " + RIGHT)
def maps_numbers(): return maps(("old number to record", "record to number", "changed pictures"))
@claim("containers.md Maps", "numbers of pictures for saved levels, music: " + RIGHT)
def maps_static(): return maps(("pictures", "music"))
@claim("containers.md Maps", "numbers by name, resources by name (capitals first), names of loaded groups (case does not count), attributes and texts of the program (put in by the framework's own copy): " + RIGHT)
def maps_texts(): return maps(("numbers by name", "resources", "loaded groups", "attributes"))
@claim("containers.md Maps", "letters of a font (above 127 before all others), players (case does not count): " + RIGHT)
def maps_letters(): return maps(("letters of a font", "players"))
LIMITS = {"old number to record": 8, "record to number": 8, "pictures": 8, "numbers by name": 0x20, "resources": 0x20, "music": 0x30, "letters of a font": 0x14, "loaded groups": 0x1C, "players": 0x64A8}
@claim("containers.md Maps", "wrong use: a place of another map, taking out the end or stepping past it stops the program; one entry more than would fit in 4 GB is an error of its own")
def maps_misuse():
    out, good = {}, True
    for kind, size in LIMITS.items():
        m = machine(); stops(m); t = Map(m, kind); ks = sorted(t.keys, key=t.order)[:3]; got = {}
        for k in ks[:2]: t.nodes.append((k, t.put_in(k)[0]))
        t.nodes.sort(key=lambda n: t.rank(n[0])); other = m.alloc(0x40)
        def tried(name, f, *a):
            try: f(*a); got[name] = "goes on"
            except RuntimeError as e: got[name] = str(e).split(": ", 1)[1]
        tried("end taken out", t.out, t.head) if "out" in t.fn else None; tried("past the end", t.step, "next", t.head) if "next" in t.fn else None; tried("before the first", t.step, "back", t.head if not t.nodes else t.nodes[0][1]) if "back" in t.fn else None
        if "near" in t.fn: own = t.owner; t.owner = lambda: other; tried("hint of another map", t.near, ks[2], 0); t.owner = lambda: 0; tried("no map", t.near, ks[2], 0); t.owner = own
        if "range" in t.fn: own = t.owner; t.owner = lambda: other; tried("range of another", t.range, t.nodes[0][1], t.head); t.owner = own
        most = 0xFFFFFFFF // size - 1; m.put(t.a + 0x1C, most - 1); tried("last that fits", t.put_in, ks[2]); m.put(t.a + 0x1C, most); tried("one more", t.put_in, sorted(t.keys, key=t.order)[5]); out[kind] = got
        good &= all(v == {"end taken out": "error: invalid map/set<T> iterator", "one more": "error: map/set<T> too long", "last that fits": "goes on", "before the first": "goes on"}.get(k, "wrong use") for k, v in got.items())
    return f"{out['players']}; the same for all {len(out)}: {good}" if good else f"{out}", good
@claim("containers.md Maps", "0x521c90 looks a letter up in a map of its own kind (end mark 0x15, one byte as key and one as value), not in that of the letters' data")
def maps_letter_to_letter():
    m = machine(); stops(m); t = Map(m, "changed pictures"); r = random.Random(3); ks = r.sample(range(-128, 128), 40)
    t.mark, t.kind = 0x15, "letters"; t.order = same
    for k in sorted(ks, key=lambda k: k): t.nodes.append((k, 0))
    def grow(a, b, red):  # a tree of our own: halves, the lowest level red
        if a >= b: return t.head
        i = (a + b) // 2; n = m.alloc(0x18); m.write(n, bytes(0x18)); m.write(n + 0xC, struct.pack("<bB", t.nodes[i][0], (t.nodes[i][0] + 7) & 255)); t.nodes[i] = t.nodes[i][0], n; l, h = grow(a, i, 0), grow(i + 1, b, 0); m.put(n, l, t.head, h); m.write(n + 0x14, b"\1\0"); return n
    m.put(t.head + 4, grow(0, len(ks), 0)); good = 0
    for k in range(-128, 128): p, o = m.alloc(4), m.alloc(8); m.write(p, struct.pack("<b", k)); m.call(0x521C90, o, p, edi=t.a); good += m.u32(o + 4) == (dict(t.nodes)[k] if k in ks else t.head)
    return f"{good} of 256 letters as expected, 40 of them in the map", good == 256
@claim("containers.md Maps", "0x446ce0, 0x48e540, 0x47cf50, 0x4462a0, 0x44b5b0, 0x471c90, 0x449160, 0x48e810 give back every node with its long texts, the end record, and the map's own piece of memory where the map itself goes")
def maps_freed():
    out = {}
    for kind, free, how, own in (("old number to record", 0x446CE0, "esi", 0), ("old number to record", 0x4462A0, "", 1), ("record to number", 0x44B5B0, "ecx", 1), ("numbers by name", 0x48E540, "esi", 0), ("numbers by name", 0x47CF50, "", 1), ("players", 0x471C90, "", 1), ("attributes", 0x449160, "esi", 0), ("pictures", 0x48E810, "static", 0)):
        m = machine(); stops(m); t = Map(m, kind); ks = sorted(t.keys, key=t.order)[:9]; [t.nodes.append((k, t.put_in(k)[0])) for k in ks]; gone = []; before = [n for _, n in t.nodes]; piece = t.owner(); long_ = sum(isinstance(k, str) and len(k) > 15 for k in ks)
        m.replace(0x69FD0A, lambda x: (gone.append(x.arg(0)), x.ret(0))); m.call(free, *([] if how else [t.a]), **({how: t.a} if how in ("esi", "ecx") else {})); out[hex(free)] = sorted(set(before + [t.head]) - set(gone)) == [], (piece in gone) == bool(own), len(gone) - len(set(gone)), len(gone) == len(before) + 1 + own + long_, m.u32(t.a + 0x1C)
    return f"(all nodes and the end, own piece as expected, twice, nothing else, count after) {out}", all(v == (True, True, 0, True, 0) for v in out.values())

# Texts and lists
@claim("small_functions.md Texts", "0x522170 replaces n letters from a place by a part of another text or of itself, with room growing as needed; 0x521c80 by all of it; a place behind the end stops")
def texts_replace():
    r = random.Random(1); good = {}; bad = []
    m = machine(); m.replace(0x68EA9F, lambda x: (setattr(x, "bad", "place"), x.u.emu_stop())); m.replace(0x68EA67, lambda x: (setattr(x, "bad", "length"), x.u.emu_stop()))
    for i in range(700):
        a = "".join(r.choice("abcdefgh") for _ in range(r.choice((0, 3, 9, 15, 16, 25, 40)))); own = r.random() < .5; b = a if own else "".join(r.choice("XYZ") for _ in range(r.choice((0, 2, 8, 16, 33)))); s = string(m, a)
        if r.random() < .5 and len(a) > 15: big = m.alloc(80); m.write(big, a.encode() + b"\0"); m.put(s + 4, big); m.put(s + 0x18, 79)
        t = s if own else string(m, b); at, n = r.randint(0, len(a)), r.choice((0, 1, 4, 99)); from_ = r.randint(0, len(b)); count = r.choice((0, 1, 5, 12, -1)); want = a[:at] + (b[from_:] if count < 0 else b[from_:from_ + count]) + a[at + n:]
        m.call(0x522170, s, n, t, from_, esi=at, eax=count); got = told(m, s); kind = "itself" if own else "another"; good[kind] = good.get(kind, 0) + (got == want); got == want or bad.append((a, b if not own else "itself", at, n, from_, count, got, want))
    s, t = string(m, "abc"), string(m, "xy"); wrong = [outcome(m, 0x522170, s, 1, t, f, esi=a, eax=1) for a, f in ((4, 0), (0, 3))]
    return f"right {good} of 700, behind the end {wrong}" + (f" {bad[:3]}" if bad else ""), not bad and wrong == ["place", "place"]
@claim("small_functions.md Texts", "0x528970 serves the text file only: it takes one letter out, the carriage return (0x527700); long texts too, several in a row")
def texts_returns():
    out = {}
    for t in ("a\rb", "\r", "\r\r\rx", "ends\r", "no return", "a long text\r\nof more than\r\nfifteen letters\r\n", ""): m = machine(); s = string(m, t); m.call(0x527700, eax=s); out[t] = told(m, s)
    return f"{out}", all(v == k.replace("\r", "") for k, v in out.items())
@claim("containers.md Texts", "0x52af30, 0x446170 so many of a letter, 0x405980 cut out, 0x45c1b0 erase between two places, 0x461e00 last place of a text at or before one, as Python does it")
def texts_others():
    r = random.Random(2); m = machine(); stops(m); m.replace(0x68EA9F, lambda x: (setattr(x, "bad", "place"), x.u.emu_stop())); count = {}
    for i in range(400):
        a = "".join(r.choice("ab") for _ in range(r.choice((0, 1, 7, 15, 16, 30)))); s = string(m, a); n = r.choice((0, 1, 5, 15, 16, 40)); at = r.randint(0, len(a)); f = r.choice(("set", "append", "cut", "erase", "last")); e = r.randint(at, len(a)); b = "".join(r.choice("ab") for _ in range(r.randint(0, 3)))
        if f == "set": m.call(0x52AF30, n, 0x78, ecx=s); ok = told(m, s) == "x" * n
        elif f == "append": m.call(0x446170, n, 0x78, ecx=s); ok = told(m, s) == a + "x" * n
        elif f == "cut": m.call(0x405980, at, n, ecx=s); ok = told(m, s) == a[:at] + a[at + n:]
        elif f == "erase": d = m.u32(s + 4) if m.u32(s + 0x18) > 15 else s + 4; o = m.alloc(8); m.call(0x45C1B0, o, s, d + at, s, d + e, edi=s); ok = told(m, s) == a[:at] + a[e:]
        else: ok = m.call(0x461E00, m.text(b), len(b), edi=s, ecx=at) == a.rfind(b, 0, at + len(b))
        k = count.setdefault(f, [0, 0]); k[0] += ok; k[1] += 1
        if not ok: return f"{f} {a!r} {b!r} {at} {n} {e}: {told(m, s)!r}", False
    wrong = outcome(m, 0x405980, 4, 1, ecx=string(m, "abc")); return f"right of all {count}; cutting behind the end: {wrong}", wrong == "place"
@claim("containers.md Pools for small pieces", "one entry per size for all owners, blocks of 16 pieces, the next made when none is free; the end gives all blocks back")
def pieces():
    m = machine(); blocks, gone = [], []; m.replace(0x68EAD7, lambda x: (blocks.append(x.arg(0)), x.ret(x.alloc(x.arg(0))))); m.replace(0x6A00DB, lambda x: (gone.append(x.arg(0)), x.ret(0))); a, b = m.alloc(16), m.alloc(16); v = m.alloc(4); want = [], []
    for i in range(50): l, w = ((a, want[0]), (b, want[1]))[i % 3 == 0]; m.put(v, i); front = i % 2; m.call(0x527240 if front else 0x5272C0, v, ebx=l); w.insert(0, i) if front else w.append(i)
    def listed(l):
        n, out, back = m.u32(l), [], 0
        while n: out.append(m.u32(n)); back += m.u32(n + 8) and m.u32(m.u32(n + 8) + 4) != n; last, n = n, m.u32(n + 4)
        return out, back, last == m.u32(l + 4), m.u32(l + 8)
    e = 0x72F900; first = [m.u32(0x731C8C), m.u32(e + 8), m.u32(e + 12), m.u32(e + 16)]; other = m.call(0x521950, edi=0x60) & 0xFFFFFFFF; again = m.call(0x521950, edi=12) & 0xFFFFFFFF; got = listed(a), listed(b); m.call(0x5219E0); return f"entries, pieces a block, used, size {first}; blocks made {blocks}; another size: {other - e:#x}, the first again: {again - e:#x}; at the end {len(gone)} blocks back, {m.u32(0x731C8C)} entries", \
        first == [1, 16, 50, 12] and blocks == [196] * 4 + [16 * 0x60 + 4] and other == e + 0x14 and again == e and len(gone) == 5 and m.u32(0x731C8C) == 0 and got == tuple((w, 0, True, len(w)) for w in want)
@claim("containers.md Lists", "0x446490 empties the two maps and the list of a saved file and puts 0 for 0 into both; its part 0x446f80 takes a stretch out of a list of numbers, it is no map")
def saved_file_maps():
    out = {}
    m = machine(); stops(m); v = m.alloc(0x20); data = m.alloc(80); m.put(data, *range(20)); m.put(v, m.alloc(4)); m.put(m.u32(v), v)
    for a, b in ((3, 7), (0, 20), (5, 5), (19, 20)): m.put(data, *range(20)); m.put(v + 0xC, data, data + 80, data + 80); o = m.alloc(8); r = m.call(0x446F80, m.u32(v), data + 4 * a, m.u32(v), data + 4 * b, esi=v, ebx=o); n = (m.u32(v + 0x10) - data) // 4; out[a, b] = [m.u32(data + 4 * i) for i in range(n)] == [*range(a), *range(b, 20)], m.u32(o + 4) == data + 4 * a
    s = m.alloc(0x80); one, two = Map.__new__(Map), Map.__new__(Map)
    for t, at, kind in ((one, 0x10, "old number to record"), (two, 0x30, "record to number")): t.__init__(m, kind); m.write(s + at, m.read(t.a, 0x20)); t.a = s + at; [t.put_in(k) for k in t.keys[1:9]]
    m.put(s + 0x50, m.alloc(4), 0, 0, data, data + 40, data + 80); m.put(m.u32(s + 0x50), s + 0x50); m.call(0x446490, s); after = [(m.u32(t.a + 0x1C), m.u32(m.u32(t.head) + 0xC), m.u32(m.u32(t.head) + 0x10)) for t in (one, two)]; rest = m.u32(s + 0x60) - m.u32(s + 0x5C)
    return f"stretches (rest right, answer the place behind) {out}; (entries, key, value) {after}, list {rest} bytes, next number {m.u32(s + 0x68)}", all(v == (True, True) for v in out.values()) and after == [(1, 0, 0)] * 2 and rest == 0 and m.u32(s + 0x68) == 1
# Functions on their own: all they call is replaced and written down
from brief import CALLS, IMG, MD, ROWS, offset
def pops(f):
    """Bytes of arguments the function itself takes off the stack."""
    return next((int(i.op_str, 0) if i.op_str else 0 for i in reversed(list(MD.disasm(IMG[offset(f):offset(f) + int(ROWS[f]["size"])], f))) if i.mnemonic == "ret"), 0)
def alone(m, f, log, keep=(), answers={}, silent=()):
    """Everything f calls writes its name down and gives an answer (0 if none is named); texts and the library stay."""
    for c in dict.fromkeys(CALLS[f]):
        name = ROWS.get(c, {}).get("name", "")
        if c in keep or name.startswith(("String_", "Crt_", "sub_")) or not name: continue
        def act(x, c=c, name=name):
            v = answers.get(c, 0); v = v(x) if callable(v) else v
            if c not in silent: log.append(name)
            x.ret(v, pops(c))
        m.replace(c, act)
SPACE = 0x0EFF0800
def thing(m, name, log, slots, size=0x200, room=[0]):
    """An object of ours whose virtual functions write themselves down; slots: number -> (word, bytes of arguments[, answer])"""
    a, t = m.alloc(size), m.alloc(0x200); m.put(a, t)
    for k, (word, args, *more) in slots.items():
        at = m.alloc(16); m.put(t + 4 * k, at)
        def act(x, word=word, args=args, more=more): log.append(f"{name} {word}".strip()); v = more[0] if more else 0; x.ret(v(x) if callable(v) else v, args)
        m.replace(at, act)
    return a
def short(log):
    """Runs of the same word as one, with their number."""
    out = []
    for v in log:
        if out and out[-1][0] == v: out[-1][1] += 1
        else: out.append([v, 1])
    return [v if n == 1 else f"{v} x{n}" for v, n in out]
def text_at(m, s): return m.read(s, 60).split(b"\0")[0].decode("latin1")

@claim("startup.md WinMain", "Steam's start, then the object, folder of resources.xml (here, else the parent's, else here all the same) kept at 0x98, then Init, Start, Shutdown, delete; without Steam a message, no callback, and all goes on; the three pointers at 0x725970")
def main():
    out = {}
    for name, steam, files in (("usual", 1, ("properties\\resources.xml",)), ("no Steam", 0, ("properties\\resources.xml",)), ("in the parent", 1, ("..\\properties\\resources.xml",)), ("nowhere", 1, ())):
        m = machine(); log = []; app = thing(m, "", log, {49: ("init", 0), 48: ("start", 0), 42: ("shutdown", 0), 17: ("delete", 4)}, 0xA18); m.write(app + 0x98, m.read(string(m, "?"), 0x1C)); tool = thing(m, "", log, {21: ("callback", 4)})
        m.import_(0x6D547C, lambda x: (log.append("Steam"), x.ret(steam))); m.import_(0x6D5490, lambda x: x.ret(tool)); m.import_(0x6D52A4, lambda x: (log.append("message"), x.ret(1, 16)))
        m.replace(0x4536D0, lambda x: (log.append("made"), x.ret(app, pops(0x4536D0)))); m.replace(0x606B20, lambda x: x.ret(int(told(x, x.arg(0)) in files), pops(0x606B20))); m.call(0x4534F0, 0, 0, 0, 0)
        out[name] = log, told(m, app + 0x98), m.read(0x731C85, 1)[0], [hex(m.u32(0x725970 + 4 * i)) for i in range(3)], m.u32(0x731C88)
    rest = ["made", "init", "start", "shutdown", "delete"]
    return f"{out}", all(v[3] == ["0x45b9c0", "0x4534a0", "0x4534c0"] and v[4] == 0x47C7D0 for v in out.values()) and {k: v[:3] for k, v in out.items()} == {"usual": (["Steam", "callback"] + rest, ".", 1), "no Steam": (["Steam", "message"] + rest, ".", 0), "in the parent": (["Steam", "callback"] + rest, "..", 1), "nowhere": (["Steam", "callback"] + rest, ".", 1)}
def init(listed=1, group=1, dev=0, cache=0, yes=0, there=1):
    m = machine(); log, numbers = [], {}; app = thing(m, "", log, {43: ("licence step", 0), 107: ("error of the list", 4)}, 0xA18); m.put(0x731C50, app); m.put(0x731CDC, app); m.write(app + 0x915, bytes([dev])); manager = thing(m, "widgets:", log, {3: ("add", 4), 8: ("focus", 4)}, 0x400); m.put(app + 0x320, manager); m.put(app + 0xC0, 800, 600); title = thing(m, "title", log, {40: ("placed", 16)}); m.put(app + 0x734, m.alloc(0x200)); m.write(app + 0x9F8, m.read(string(m, "-"), 0x1C))
    def number(x): n = told(x, x.arg(0)); numbers[n] = x.i32(x.esp + 8); log.append(n); x.ret(x.i32(x.esp + 8), 8)
    def word(x): log.append("word"); x.ret(x.esi, pops(0x52ACE0))
    alone(m, 0x456950, log, (0x446170,), {0x49C1F0: title, 0x60D780: listed, 0x5215C0: group, 0x612510: cache, 0x47B660: 0}, (0x5FCC90, 0x5FCD20)); m.replace(0x5DDEC0, number); m.replace(0x52ACE0, word); m.replace(0x605490, lambda x: (x.write(x.arg(0), x.read(string(x, "data\\"), 0x1C)), x.ret(x.arg(0)))); m.replace(0x47B660, lambda x: (log.append(f"animation {x.arg(0)}, ahead {x.arg(1)}"), x.ret(1, pops(0x47B660)))); m.replace(0x6A05C2, lambda x: x.ret(77))
    m.import_(0x6D52A4, lambda x: (log.append("asks"), x.ret(6 if yes else 7, 16))); m.import_(0x6D5070, lambda x: (log.append("starts the cache"), x.ret(40, 8))); m.replace(0x460540, lambda x: (log.append("Music_Construct"), x.ret(x.eax))); m.call(0x456950, ecx=app, limit=50_000_000); return m, app, log, numbers
@claim("app_life.md Start", "order: properties, framework, save folder, resource list, group Init, three numbers (0, 0, 60 if missing), title put on, music, 110 places for sounds, effects, ten words, table of animations, and the first two animations; an unreadable list ends it with an error, a group that fails without one")
def started():
    m, app, log, numbers = init(); got = short(log); folder = told(m, app + 0x9F8); a = short(init(listed=0)[2]), short(init(group=0)[2])
    want = ["licence step", "SharedCache_IsConnected x2", "SexyAppBase_ReadProperties", "SexyApp_Init", "ResourceManager_ParseList", "Pictures_LoadGroup", "MaxExecutions", "MaxPlays", "MaxTime", "TitleScreen_Construct", "title placed", "widgets: add", "widgets: focus", "Music_Construct", "Sound_Construct x110", "Effects_Construct", "Input_AddKey x2", "word x9", "Reanim_PrepareTable", "animation 0, ahead 1", "animation 1, ahead 1"]
    return f"{got}; save folder {folder}, numbers if missing {numbers}; list unreadable: goes to {a[0][-1]}; group fails: ends after {a[1][-1]}", got == want and folder == "data\\userdata/" and numbers == {"MaxExecutions": 0, "MaxPlays": 0, "MaxTime": 60} and a == (want[:5] + ["error of the list"], want[:6]) and [m.u32(app + 0x928 + 4 * i) for i in range(3)] == [0, 0, 60]
@claim("app_life.md Start", "the shared cache of the framework: only the developer switch 0x915 makes the program ask whether to start it; without the switch one that runs is let go of again", True)
def cache():
    out = {f"switch {d}, runs {c}, yes {y}": [v for v in short(init(dev=d, cache=c, yes=y)[2]) if "ache" in v or v == "asks"] for d in (0, 1) for c in (0, 1) for y in (0, 1)}
    return f"{out}", all(("asks" in v) == ("switch 1, runs 0" in k) and any("Disconnect" in w for w in v) == ("switch 0, runs 1" in k) and any("starts" in w for w in v) == (k == "switch 1, runs 0, yes 1") for k, v in out.items())

def thread(stop=None, bar=1):
    """The loading thread with parts of ours; stop: (word after which a mark is set, mark)."""
    m = machine(); log = []; app = m.alloc(0x1000); m.put(0x731CDC, app); title = m.alloc(0x200); m.put(app + 0x86C, title); m.put(app + 0x734, m.alloc(0x200)); m.put(app + 0x95C, m.alloc(0x60)); counts = {"LoadingFonts": 18, "LoadingImages": 367, "LoadingSounds": 165}
    def did(word, answer=0):
        def act(x):
            w = word(x) if callable(word) else word; log.append(w)
            if stop and stop[0] in w: x.write(app + stop[1], b"\1")
            if w == "layout": log.append(f"bar shown: {x.read(title + 0xD9, 1)[0]}")
            x.ret(answer)
        return act
    def tell(a, word, answer=0):
        act = did(word, answer); m.replace(a, lambda x: (act(x), x.set(esp=x.esp + pops(a)))[0])
    for c in (0x5FCC90, 0x5FCD20): m.replace(c, lambda x, c=c: x.ret(0, pops(c)))
    m.replace(0x5FCD70, lambda x: x.ret(0)); m.replace(0x6C0820, lambda x: x.ret(0)); m.replace(0x60F380, lambda x: x.ret(counts[told(x, x.arg(0))], 4))
    tell(0x5215C0, lambda x: f"group {told(x, x.edi)}", bar); tell(0x527B00, lambda x: "texts " + text_at(x, x.eax).split("\\")[-1]); tell(0x5DD8A0, "layout", 1); tell(0x606290, "number style"); m.replace(0x527D50, lambda x: (x.write(x.esi, x.read(string(x, "C"), 0x1C)), x.ret(x.esi)))
    tell(0x4578F0, lambda x: f"group {text_at(x, x.arg(0))}, {x.arg(1)} each"); tell(0x460BF0, "music"); tell(0x470F40, "pool"); tell(0x477D20, "cards"); tell(0x52A190, "trails"); tell(0x524470, "particles"); tell(0x45AFE0, "animations"); m.replace(0x45AF40, lambda x: x.ret(14 * 68))
    m.call(0x457AA0, ecx=app, limit=50_000_000); return m, app, title, log
@claim("app_life.md Loading thread", "order of the steps, the whole sum of progress made before the pictures; the three marks are looked at before the music and before the sounds only: once the music has begun, trails, particles and animations follow in any case")
def loading():
    m, app, title, log = thread(); total = m.u32(app + 0x578); names = ["group LoaderBar", "texts LawnStrings.txt", "texts ZombatarTOS.txt", "layout", "bar shown: 0", "number style", "group LoadingImages, 9 each", "group LoadingFonts, 54 each", "music", "pool", "cards", "trails", "particles", "animations", "group LoadingSounds, 54 each"]; want = 9 * 367 + 54 * 18 + 54 * 165 + 636 + 7000 + 14 * 68
    stops_ = {(after, hex(mark)): thread((after, mark))[3][-1] for after, mark in (("LoadingImages", 0x56D), ("LoadingFonts", 0x954), ("LoadingFonts", 0x365), ("music", 0x954), ("trails", 0x56D), ("animations", 0x365), ("animations", 0x954))}; none = thread(bar=0)[3]
    return f"{log}, sum {total}, the title's bar mark after {m.read(title + 0xD9, 1)[0]}; last step when a mark is set after: {stops_}; first group fails: {none}", log == names and total == want and m.read(title + 0xD9, 1) == b"\1" and list(stops_.values()) == [names[7]] * 3 + ["animations"] * 4 and none == ["group LoaderBar"]

def resources():
    """The manager with the archive's whole list; loading a thing sets its mark and writes its name down."""
    import ways_lists; from ways_lists import parse, records, zero; from pixel_rules import archive; own = ways_lists.library
    def library(m): own(m); m.replace(0x6A0DB3, lambda x: (lambda a, b: x.ret((a > b) - (a < b)))(*(zero(x, x.arg(i)).lower() for i in (0, 1))))  # with the order, which the map of the groups needs
    ways_lists.library = library
    text = next(iter(archive(lambda n, b: n.endswith("resources.xml")).values())).decode("latin1"); m, o, answer = parse(text); m.list = text; app = m.alloc(0xA18); m.put(app + 0x734, o); m.put(0x731CDC, app); m.put(app, m.alloc(0x200)); m.put(0x731C88, 0x47C7D0); log = []
    kinds = {v[0]: (k[0], k[1], v[1]) for k, v in records(m, o).items()}; m.fail = set()
    def load(x):
        r = x.arg(0); kind, name, group = kinds[r]; log.append(name)
        if name in m.fail: x.write(o + 0xA4, b"\1"); return x.ret(0, 4)
        x.put(r + 0x80, 5 if kind != "Image" else pic); x.ret(1, 4)
    pic = m.pic = m.alloc(16); m.pic_image = m.alloc(0x100); m.put(pic, m.pic_image, 1)
    for a in (0x60DFE0, 0x60E870, 0x60E690): m.replace(a, load)
    for a in (0x5FCC90, 0x5FCD20): m.replace(a, lambda x: x.ret(0))
    m.replace(0x5FCD70, lambda x: x.ret(0)); m.replace(0x6C0820, lambda x: x.ret(0)); m.import_(0x6D508C, lambda x: x.ret(0)); return m, o, app, log, kinds
def group_run(m, o, name): return m.call(0x5215C0, edi=string(m, name), eax=o, limit=0) & 255
@claim("resources.md Loading", "0x5215c0: everything of the group in the order of the list, then its generated function; asked again nothing; the end of the program (0x365) stops it in between without a message; a failure ends the program after the message")
def group_whole():
    import ways_lists
    m, o, app, log, kinds = resources(); errors = []; m.replace(0x5DDDA0, lambda x: (errors.append(x.arg(0) & 255), x.ret(0, 4))); name = "LoadingFonts"; mine = [k[1] for k, v in ways_lists.ours(m.list).items() if v[0] == name]
    first = group_run(m, o, name); got = list(log); log.clear(); again = group_run(m, o, name), list(log)
    m, o, app, log, kinds = resources(); errors2 = []; m.replace(0x5DDDA0, lambda x: (errors2.append(x.arg(0) & 255), x.ret(0, 4))); m.fail = {mine[3]}; bad = group_run(m, o, name), len(log); log.clear(); m.fail = set(); later = group_run(m, o, name), len(log)
    m2, o2, app2, log2, _ = resources(); m2.replace(0x5DDDA0, lambda x: (errors2.append("ended"), x.ret(0, 4)))
    def end(x): log2.append("one"); x.put(x.arg(0) + 0x80, 5); len(log2) == 4 and x.write(app2 + 0x365, b"\1"); x.ret(1, 4)
    m2.replace(0x60E870, end); ended = group_run(m2, o2, name), len(log2); fresh = resources(); fresh[0].put(0x731C88, 0); no = group_run(fresh[0], fresh[1], name); unknown = resources(); u = []; unknown[0].replace(0x5DDDA0, lambda x: (u.append(1), x.ret(0, 4))); un = group_run(unknown[0], unknown[1], "Nothing")
    return f"{len(got)} of {len(mine)} fonts, answer {first}; again {again}; fourth fails: (answer, loaded) {bad}, asked again {later}, messages {errors2}; ended after four {ended}; without the generated functions {no}; unknown group {un}, messages {len(u)}", \
        first == 1 and got == mine and again == (1, []) and bad == (0, 4) and later == (1, len(mine) - 3) and errors2 == [1] and ended == (0, 4) and no == 1 and (un, len(u)) == (0, 1) and not errors
@claim("resources.md Loading", "0x521790 goes past what is loaded already (picture, sound, font each by its own mark) and past entries marked 0x7c; 0x4578f0 counts only what it fetched itself; 0x954 or 0x365 set stops it and nothing follows; 0x56d stops it too, but the generated function is asked all the same, and what is missing gives the message")
def group_steps():
    out = {}
    for case in ("all", "some there", "a failure", "generated refuses", "window closed", "stopped", "ended"):
        m, o, app, log, kinds = resources(); group = {"some there": "LoadingImages"}.get(case, "LoadingSounds"); mine = [(r, k) for r, k in kinds.items() if k[2] == group]; errors = []; f = m.alloc(16); m.put(m.u32(app) + 0x1AC, f); m.replace(f, lambda x: (errors.append(1), x.ret(0, 4)))
        for i, (r, k) in enumerate(mine):
            if case == "some there" and i % 2: m.put(r + 0x80, 9 if k[0] != "Image" else m.pic)
            elif case == "some there" and i % 10 == 0: m.write(r + 0x7C, b"\1")
        if case == "a failure": m.fail = {mine[5][1][1]}
        if case == "some there": m.replace(0x47C7D0, lambda x: x.ret(1))  # it would miss the marked ones
        if case in ("generated refuses", "stopped"): m.replace(0x47C7D0, lambda x: x.ret(0))
        if case in ("window closed", "stopped", "ended"): m.write(app + {"window closed": 0x954, "stopped": 0x56D, "ended": 0x365}[case], b"\1")
        m.call(0x4578F0, m.text(group), 9, edi=app, limit=0); out[case] = len(mine), len(log), m.u32(app + 0x57C), len(errors), m.read(app + 0x56D, 1)[0], hex(m.u32(m.pic_image + 0x44))
    n = out["some there"][0]; s = out["all"][0]; left = sum(i % 2 == 0 and i % 10 != 0 for i in range(n)); return f"(in the group, fetched, progress, errors, stopped after, picture's own mark) {out}", \
        out["all"][:5] == (s, s, 9 * s, 0, 0) and out["some there"][:5] == (n, left, 9 * left, 0, 0) and out["a failure"][2:5] == (9 * out["a failure"][1] - 9, 1, 1) and out["generated refuses"][1:5] == (s, 9 * s, 1, 1) and [out[k][1:5] for k in ("window closed", "stopped", "ended")] == [(0, 0, 0, 0), (0, 0, 1, 1), (0, 0, 0, 0)] and out["some there"][5] == "0x1000"

def one_update(board=0, player=1, moving=1, fast=0, half=0, keys=(0, 0), steam=1, services=(1, 1), ready=(1, 1), known=0, taken=0, times=1):
    m = machine(); log = []; app = thing(m, "", log, {}, 0xA18); m.put(app + 0x95C, m.alloc(0x60)); m.put(app + 0x940, m.alloc(16)); m.write(app + 0x56A, bytes([moving])); m.write(app + 0x53E, bytes(keys)); m.write(app + 0x9E8, bytes([known])); m.write(0x731C3A, bytes([half, fast])); m.write(0x731C85, bytes([steam])); m.import_(0x6D508C, lambda x: x.ret(4321))
    b = m.alloc(0x57F0) if board else 0; m.put(app + 0x868, b); p = m.alloc(0x7000) if player else 0; m.put(app + 0x94C, p); p and m.write(p + 0x6480, bytes([taken])); alone(m, 0x4577A0, log)
    who = thing(m, "", log, {1: ("signed in?", 0, ready[0])}); what = thing(m, "", log, {0: ("ask for achievements", 0, ready[1])}); m.import_(0x6D5480, lambda x: x.ret(who * services[0])); m.import_(0x6D5484, lambda x: x.ret(what * services[1])); m.import_(0x6D5488, lambda x: (log.append("callbacks"), x.ret(0)))
    for _ in range(times): m.call(0x4577A0, ecx=app)
    return log, m.u32(app + 0x958), m.read(app + 0x9E8, 1)[0], [m.u32(b + k) for k in (0x57A4, 0x57A8, 0x5588, 0x57AC)] if b else []
@claim("app_life.md One update", "order of the parts; board's and effects' tidying only with a board and with the program running; slow (0x731c3a) one of four, fast (0x731c3b) twenty, slow wins; a window without focus (0x53e) or minimised (0x53f) starts the board's count of pictures afresh", True)
def update():
    usual = ["Board_FreeFinished", "SexyApp_UpdateFrames", "Music_Update", "Effects_FreeFinished", "App_CheckLevelDone", "signed in?", "ask for achievements", "callbacks", "Achievements_TakeFromService"]; got = one_update(board=1, keys=(1, 0)); a = one_update(moving=0, known=1, taken=1); n = lambda **k: sum(v == "SexyApp_UpdateFrames" for v in one_update(steam=0, player=0, **k)[0])
    speed = n(), n(half=1), n(half=1, times=4), n(half=1, times=11), n(fast=1), n(half=1, fast=1, times=4); clocks = [one_update(board=1, keys=k)[3] for k in ((1, 0), (0, 0), (1, 1))]
    return f"{got[0]}; standing, no board, achievements known and taken: {a[0]}; updates usual, slow 1, 4, 11 calls, fast, both 4 calls: {speed}; clocks {clocks}", got[0] == usual and got[1] == 1 and a[0] == ["SexyApp_UpdateFrames", "Music_Update", "App_CheckLevelDone", "callbacks"] and speed == (1, 0, 1, 2, 20, 1) and clocks == [[0] * 4, [4321, 4321, 1, 1], [4321, 4321, 1, 1]]
@claim("app_life.md One update", "Steam's achievements are asked for in every update until the service has taken the request; without one of the two services that counts as done; not signed in, not even the callbacks run")
def service():
    f = lambda **k: (lambda r: ([v for v in r[0] if v in ("signed in?", "ask for achievements", "callbacks")], r[2]))(one_update(**k)); a, b, c = "signed in?", "ask for achievements", "callbacks"
    out = {"done": f(), "refused": f(ready=(1, 0), times=2), "not signed in": f(ready=(0, 1)), "no user service": f(services=(0, 1)), "no achievements": f(services=(1, 0)), "known": f(known=1), "no Steam": f(steam=0)}
    return f"{out}", out == {"done": ([a, b, c], 1), "refused": ([a, b, c] * 2, 0), "not signed in": ([a], 0), "no user service": ([], 1), "no achievements": ([], 1), "known": ([c], 1), "no Steam": ([], 0)}

def ending(f, board=1, player=1, there=1, marks=(1, 0), parts=1):
    m = machine(); log = []; app = thing(m, "", log, {77: ("dialog", 4)}, 0xA18); m.write(app + 0x56A, bytes([marks[0]])); m.write(app + 0x365, bytes([marks[1]])); names = {0x868: "board", 0x86C: "title", 0x870: "menu", 0x874: "choice", 0x878: "award", 0x87C: "credits", 0x880: "modes", 0x948: "players"}
    b = {k: thing(m, v, log, {0: ("deleted", 4)}, 0x5800) for k, v in names.items() if parts and k != 0x868 or board and k == 0x868}; [m.put(app + k, v) for k, v in b.items()]; m.put(app + 0x94C, m.alloc(0x7000) * player); m.put(app + 0x320, thing(m, "", log, {4: ("off", 4)}, 0x200)); at = m.u32(m.u32(m.u32(app + 0x320)) + 16)
    m.replace(at, lambda x: (log.append(next((f"{n} off" for k, n in names.items() if b.get(k) == x.arg(0)), "?")), x.ret(0, 4))); m.put(app + 0x734, thing(m, "resources", log, {6: ("emptied", 4)}))
    for k in (0x9F8, 0x974, 0x8F8, 0x8DC, 0x8C0): m.write(app + k, m.read(string(m, "a text of more than fifteen"), 0x1C))
    for k in (0x888, 0x8A4): m.put(app + k, m.alloc(4)); m.put(app + k + 0x14, m.alloc(0x40))
    freed = []; m.replace(0x69FD0A, lambda x: (freed.append(x.arg(0)), x.ret(0))); m.replace(0x6A00DB, lambda x: (freed.append(x.arg(0)), x.ret(0))); own = {}
    if parts:
        for k, n in ((0x884, 0x4678), (0x95C, 0x4C), (0x950, 0x40), (0x938, 0x20), (0x93C, 0x20), (0x940, 0x20), (0x944, 0x200)): own[k] = m.alloc(n); m.put(app + k, own[k])
        for k in range(0x9B0, 0x9D8, 4): m.put(app + k, m.alloc(0x40))
    alone(m, f, log); state = []; m.replace(0x40C110, lambda x: (log.append("board saved"), state.append(x.u32(app + 0x9A8)), x.ret(0, pops(0x40C110)))); m.replace(0x470430, lambda x: (log.append("player saved"), x.ret(0, pops(0x470430)))); m.call(f, ecx=app)
    return short(log), state, {hex(k): v in freed for k, v in own.items()}, m, app
CLOSED = ["Effects_Destruct", "AlmanacCard_FreeAll", "CardList_Clear", "Filter_FreeCopies", "Particle_FreeAllDefinitions", "Reanim_FreeAllDefinitions", "Trail_FreeAll", "Pools_FreeAll", "SexyAppBase_ShutDown"]
@claim("app_life.md End", "0x453e80: while the program has not begun to run (0x56a) only the mark 0x56d, when the end was begun already (0x365) nothing; else 59 dialogs closed, the level saved with state 5, then the player, then effects, garden, cards, definitions, pools, framework; what is not there is left out")
def shut():
    full = ending(0x453E80); no = ending(0x453E80, player=0); bare = ending(0x453E80, board=0, parts=0); early = ending(0x453E80, marks=(0, 0)); late = ending(0x453E80, marks=(1, 1)); head = ["dialog x59", "board saved", "App_RemoveBoard", "player saved", "SexyAppBase_ProcessSafeDeleteList"]
    mark = [r[3].read(r[4] + 0x56D, 1)[0] for r in (early, late, full)]; empty = [full[3].u32(full[4] + k) for k in (0x938, 0x93C, 0x940, 0x944)]
    return f"{full[0]}, state {full[1]}; without player {no[0][:4]}; nothing there {bare[0]}; early {early[0]}, late {late[0]}, marks {mark}", full[0] == head + CLOSED and full[1] == [5] and no[0] == head[:3] + head[4:] + CLOSED and bare[0] == ["dialog x59", head[4]] + CLOSED[3:] and early[0] == late[0] == [] and mark == [1, 0, 0] and empty == [0] * 4 and [full[2][k] for k in ("0x938", "0x93c", "0x940", "0x944")] == [True] * 4
@claim("app_life.md End", "the destructor 0x453a30: a level still there is saved after the player and goes first, then title, sounds, music, ten words, menu, mode list, plant choice, award, credits, players, all resources, texts; without a level the player is not saved here")
def destroyed():
    full = ending(0x453A30); no = ending(0x453A30, player=0); less = ending(0x453A30, board=0); bare = ending(0x453A30, board=0, parts=0); gone = lambda *w: [v for n in w for v in (f"{n} off", f"{n} deleted")]; rest = gone("title") + ["Input_DeleteWord x10"] + gone("menu", "modes", "choice", "award", "credits") + ["players deleted"]; tail = ["resources emptied", "AddressList_ClearThird x2", "SexyApp_Destruct"]; texts = [told(full[3], full[4] + k) for k in (0x9F8, 0x974, 0x8F8, 0x8DC, 0x8C0)]
    return f"{full[0]}, state {full[1]}, texts after {texts}; without a level {less[0][:2]}; nothing there {bare[0]}", full[0] == ["player saved", "board saved"] + gone("board") + rest + tail and no[0] == full[0][1:] and less[0] == rest + tail and bare[0] == tail and texts == [""] * 5 and [full[2][k] for k in ("0x884", "0x95c", "0x950")] == [True] * 3
# Files of the program and what is made of them
def archive_in(m, files, at=0x731C40):
    """The archive's interface as the loaders see it (0x731c40 definitions, 0x731c58 music and texts), over files of ours: small name -> bytes; m.opened tells the names asked for."""
    handles, code, table, com, cell = {}, m.alloc(0x100), m.alloc(0x40), m.alloc(8), m.alloc(8); m.put(com, table); m.put(cell, com); m.put(at, 1, cell); m.opened, m.closed = [], 0
    def begin(x):
        name = text_at(x, x.arg(0)).replace("/", "\\").lower(); m.opened.append(name); h = x.alloc(16) if name in files else 0
        if h: handles[h] = [files[name], 0]
        x.ret(h, 8)
    def end(x): m.closed += 1; x.ret(0, 4)
    def seek(x): f = handles[x.arg(0)]; f[1] = x.arg(1) + (0, f[1], len(f[0]))[x.arg(2)]; x.ret(0, 12)
    def read(x): f = handles[x.arg(3)]; d = f[0][f[1]:f[1] + x.arg(1) * x.arg(2)][:getattr(m, "short_read", 1 << 30)]; x.write(x.arg(0), d); f[1] += len(d); x.ret(len(d) // max(1, x.arg(1)), 16)
    for slot, f in ((1, begin), (2, end), (3, seek), (4, lambda x: x.ret(handles[x.arg(0)][1], 4)), (5, read)): m.put(table + 4 * slot, code + 16 * slot); m.replace(code + 16 * slot, f)
def blocks(m):
    """Memory taken and given back, by the two functions the loaders use."""
    held, wrong = {}, []
    def take(x): n = x.arg(0); a = x.alloc(n + 16); held[a] = n; x.ret(a)
    def back(x): a = x.arg(0); a and (held.pop(a, None) is None and wrong.append(a)); x.ret(0)
    for a in (0x68EAD7, 0x69FD92): m.replace(a, take)
    for a in (0x6A00DB, 0x69FD0A): m.replace(a, back)
    return held, wrong
def loader(files):
    """A machine whose archive holds these files, with its memory counted; no pictures: their loader only gives its name's text back."""
    m = machine(); [m.replace(a, lambda x: x.ret(0)) for a in (0x5FCC90, 0x5FCD20, 0x5FCD70, 0x6C0820)]; archive_in(m, files); m.held, m.wrong = blocks(m)
    def picture(x): x.put(x.arg(0), 0); x.u32(x.esp + 0x20) > 15 and m.held.pop(x.u32(x.esp + 0xC), None); x.ret(1)
    m.replace(0x4481C0, picture); return m
TRAILKIND, PARTICLES, ANIMATION = 0x723A24, 0x725964, 0x72687C
def compiled(kind):
    from scene import COMPILED
    word = {TRAILKIND: "zombie_trail", PARTICLES: "award.xml"}[kind] if kind != TRAILKIND else "trail"
    name = next(n for n in COMPILED if (n.endswith(".trail.compiled") if kind == TRAILKIND else word in n)); return name, COMPILED[name]
def packed(raw, says=None): return struct.pack("<II", 0xDEADFED4, len(raw) if says is None else says) + zlib.compress(raw)
@claim("data_details.md Compiled files", "refused: no such file, fewer than 8 bytes, another beginning, not all of it read, shorter than record and number, another number, another size of a list's records, one byte too many; the file is closed and its memory given back each time")
def damaged():
    out, bad = {}, []
    for kind in (TRAILKIND, PARTICLES):
        name, blob = compiled(kind); raw = zlib.decompress(blob[8:]); m0 = machine(); size = m0.u32(kind + 4); cases = {"whole": blob, "packed by us": packed(raw), "missing": None, "7 bytes": blob[:7], "nothing": b"", "other beginning": b"\0" + blob[1:], "number and part of the record": packed(raw[:size + 3]), "other number": packed(bytes([raw[0] ^ 1]) + raw[1:]), "one more": packed(raw + b"\0"), "half read": blob}
        if kind == PARTICLES: cases["other size of records"] = packed(raw[:4 + size] + struct.pack("<I", struct.unpack_from("<I", raw, 4 + size)[0] + 4) + raw[8 + size:])
        for case, data in cases.items():
            m = loader({} if data is None else {name: data}); held = m.held; path = string(m, name)
            if case == "half read": m.short_read = len(blob) // 2
            r = m.alloc(0x100); got = m.call(0x448B10, kind, r, eax=path, limit=0) & 255; out.setdefault(case, []).append(got); m.call(0x5219E0); (m.closed == (data is not None)) or bad.append((case, "not closed")); (got or not held or case in ("one more", "other size of records")) or bad.append((case, len(held)))
    return f"answer (trail, particles) {out}" + (f" {bad}" if bad else ""), not bad and all(set(v) == ({1} if k in ("whole", "packed by us") else {0}) for k, v in out.items())
@claim("data_details.md Compiled files", "0x448ff0 gives back every list, curve and text of a record and nothing twice; the empty text and an empty list are no memory of their own")
def freed():
    from scene import COMPILED
    out = [0, 0, 0]; bad = []
    m = loader(COMPILED); held, wrong = m.held, m.wrong
    for name in COMPILED:
        kind = TRAILKIND if name.endswith(".trail.compiled") else PARTICLES if "particles" in name else 0
        if not kind: continue
        r = m.alloc(0x100); ok = m.call(0x448B10, kind, r, eax=string(m, name), limit=0) & 255; m.call(0x5219E0); n = len(held); m.call(0x448FF0, kind, r, limit=0); out[0] += ok; out[1] += n; out[2] += len(held); held.clear(); wrong and bad.append((name, len(wrong))); wrong.clear()
    return f"{out[0]} files read, {out[1]} blocks taken, {out[2]} kept after freeing; given back twice or not theirs: {bad}", out[0] == 107 and out[1] > 1000 and out[2] == 0 and not bad
@claim("data_details.md Compiled files", "0x448da0: a refused file gives a message and the end of the program; the lists of particles (106, progress 6 each) and trails (1) have messages of their own (two for each particle file) and would go on, were a refusal ever to come back; 0x52a060 and 0x448f90 put in one key with the usual value where a curve is missing")
def refused():
    m = loader({}); said, end = [], []; m.import_(0x6D52A4, lambda x: (said.append(x.arg(3)), x.ret(1, 16))); m.import_(0x6D53DC, lambda x: x.ret(0)); m.replace(0x401410, lambda x: x.ret(0)); m.replace(0x6A1EC4, lambda x: (end.append(x.arg(0)), x.u.emu_stop()))
    from brief import CALLS; fmt = [c for c in CALLS[0x448DA0] if ROWS.get(c, {}).get("name") == "Text_Format"][0]; m.replace(fmt, lambda x: (x.write(x.arg(0), x.read(string(x, "said"), 0x1C)), x.ret(x.arg(0)))); app = m.alloc(0x1000); m.put(0x731CDC, app); m.put(app + 0x374, 9)
    try: m.call(0x448DA0, string(m, "particles\\none.xml"), TRAILKIND, m.alloc(0x100), limit=0)
    except Exception: pass
    one = len(said), end[:]; said.clear(); m.replace(0x448DA0, lambda x: x.ret(0)); m.replace(0x6A154C, lambda x: x.ret(1)); m.call(0x524470, limit=0); two = len(said), m.u32(app + 0x57C); said.clear(); m.call(0x52A190, limit=0); three = len(said)
    m.replace(0x448DA0, lambda x: x.ret(1)); r = m.alloc(0x40); had = m.alloc(20); m.put(r + 0x20, had, 1); m.call(0x52A060, m.text("x"), edi=r, ecx=m.text("x")); keys = {k: struct.unpack("<fffII", m.read(m.u32(r + k), 20)) for k in (0x10, 0x18, 0x28, 0x30)}
    return f"one file: messages and end {one}; particles: messages, progress {two}; trails: messages {three}; curves (time, from, to, course, spread) {keys}, one already there kept: {m.u32(r + 0x20) == had}", one == (1, [0]) and two == (212, 636) and three == 1 and keys == {0x10: (0, 100, 100, 0, 1)} | {k: (0, 1, 1, 0, 1) for k in (0x18, 0x28, 0x30)} and m.u32(r + 0x20) == had
@claim("animation.md What is read", "0x479540: a value missing in a frame (-10000; picture or font none, text empty) is that of the frame before, at a track's start 0, sizes and opacity 1; 0x479720 gives all of it back, a text shared by many frames once", True)
def animations():
    from scene import COMPILED
    names = sorted((n for n in COMPILED if "reanim" in n), key=lambda n: len(COMPILED[n]))[::9][:12]; m = loader(COMPILED); seen = {}; frames = same_ = wrong_free = left = 0
    def picture(x): n = told(x, x.esp + 8); x.put(x.arg(0), seen.setdefault(n, 0x70000 + 16 * len(seen)) if n else 0); x.u32(x.esp + 0x20) > 15 and m.held.pop(x.u32(x.esp + 0xC), None); x.ret(1)
    m.replace(0x4481C0, picture); m.replace(0x448550, picture)
    def tracks(r):
        for i in range(m.u32(r + 4)): t = m.u32(r) + 12 * i; n = m.u32(t + 8); d = m.read(m.u32(t + 4), 0x2C * n); yield [struct.unpack_from("<8f3I", d, 0x2C * j) for j in range(n)]
    for n in names:
        a, b = m.alloc(0x20), m.alloc(0x20); m.call(0x448B10, ANIMATION, a, eax=string(m, n), limit=0); short_ = n[len("compiled\\"):-len(".compiled")]; before = len(m.held); m.call(0x5219E0)
        if not m.call(0x479540, b, eax=string(m, short_), limit=0, seconds=60) & 255: return f"{short_} not read", False
        for raw, got in zip(tracks(a), tracks(b)):
            now = [0, 0, 0, 0, 1, 1, 0, 1, 0, 0, ""]
            for f, g in zip(raw, got):
                for i, v in enumerate(f[:8]): now[i] = now[i] if v == -10000 else v
                for i in (8, 9): now[i] = f[i] or now[i]
                now[10] = text_at(m, f[10]) or now[10]; frames += 1; same_ += tuple(now[:10]) == g[:10] and text_at(m, g[10]) == now[10]
        m.call(0x479720, ebx=a, limit=0); m.call(0x479720, ebx=b, limit=0); m.call(0x5219E0); left += len(m.held); wrong_free += len(m.wrong); m.held.clear(); m.wrong.clear()
    return f"{len(names)} animations, {same_} of {frames} frames as reckoned; pieces kept after freeing {left}, given back twice {wrong_free}", same_ == frames > 1000 and left == wrong_free == 0
def ensure(there=0, ahead=0, end=0, closed=0, loads=1):
    m = machine(); [m.replace(a, lambda x: x.ret(0)) for a in (0x5FCC90, 0x5FCD20, 0x5FCD70, 0x6C0820)]; log = []; app = m.alloc(0x1000); m.put(0x731CDC, app); m.put(app + 0x374, 5); m.write(app + 0x365, bytes([end])); table = m.alloc(0x100); m.put(0x731C78, table); m.put(0x731C80, 0x728A08); m.put(table + 0x30, 7 * there)
    for slot, word, v in ((0x725974, "closed?", closed), (0x725978, "second question", 1)): at = m.alloc(16); m.put(slot, at); m.replace(at, lambda x, word=word, v=v: (log.append(word), x.ret(v)))
    m.replace(0x479540, lambda x: (log.append("read " + told(x, x.eax)), x.ret(loads))); m.replace(0x6A154C, lambda x: x.ret(1)); m.import_(0x6D52A4, lambda x: (log.append("message"), x.ret(1, 16))); m.call(0x47B660, 3, ahead); return log
@claim("animation.md When it is read", "0x47b660: there already: nothing; ahead of time not once the program ends (0x365) or the window is closed (0x725974 asks 0x954); when needed at once only 0x725978 is asked, whose answer counts for nothing; a file that fails gives a message and goes on")
def ensured():
    out = {str(k): ensure(**k) for k in ({}, {"there": 1}, {"ahead": 1}, {"ahead": 1, "end": 1}, {"ahead": 1, "closed": 1}, {"end": 1, "closed": 1}, {"loads": 0})}; name = "read reanim\\FinalWave.reanim"; q = "second question"; return f"{out}", list(out.values()) == [[q, name], [], ["closed?", name], [], ["closed?"], [q, name], [q, name, "message"]]
@claim("effects.md The four pools", "0x449b50 ends every effect still alive, gives back the lists of all four pools and their records, and clears the pointer 0x731c48", True)
def pools_gone():
    from world import World
    m = World(level=1); e = m.effects; pool = [m.u32(e + 4 * i) for i in range(4)]; before = m.u32(0x731C48); got = []
    for a in (0x6A00DB, 0x69FD0A): m.replace(a, lambda x: (got.append(x.arg(0)), x.ret(0)))
    m.call(0x449B50, e, limit=0); return f"pointer {before:#x} then {m.u32(0x731C48)}; the four then {[m.u32(e + 4 * i) for i in range(4)]}; pools given back {[p in got for p in pool]}, twice {len(got) - len(set(got))}", before == e and m.u32(0x731C48) == 0 and [m.u32(e + 4 * i) for i in range(4)] == [0] * 4 and all(p in got for p in pool) and len(got) == len(set(got))
def music(m, files, new=1, plays=1):
    """The two music classes with a library of ours: m.did lists what it was asked for."""
    archive_in(m, files, 0x731C58); m.did = did = []; app, a, face, bass, code = m.alloc(0x1000), m.alloc(0x60), m.alloc(0x100), m.alloc(0x100), m.alloc(0x200); m.put(0x731CDC, app); m.put(app + 0x3A8, face); m.put(a, app, face); t = Map(m, "music"); m.write(face + 4, m.read(t.a, 0x20)); t.a = face + 4; m.put(0x731D84, bass); m.write(bass + 8, bytes([new])); m.put(face + 0x28, 0x77)
    vt = m.alloc(0x40); m.put(face, vt)
    def slot(k, word, args, answer=0, at=bass): f = code + 16 * (k // 4 % 32) if at == bass else code + 0x1F0; m.put(at + k, f); m.replace(f, lambda x: (did.append((word, *(x.arg(i) & (255 if (word, i) == ("play stream", 2) else 0xFFFFFFFF) for i in range(args)))), x.ret(answer, 4 * args)))
    slot(0x88, "module (old)", 5, 0x51 * plays); slot(0x8C, "module", 6, 0x52 * plays); slot(0x94, "stream", 5, 0x53 * plays); slot(0xA8, "attribute", 3); slot(0x3C, "stop", 1); slot(0x48, "volume", 4); slot(0x58, "flags", 2); slot(0x50, "place", 3); slot(0x40, "play", 2); slot(8, "play stream", 3, at=vt); return app, a, t
@claim("music.md Files", "0x4605a0 by the end of the name, case aside: wav, ogg, mp3 as a stream, whose bytes are kept for as long as it plays (0x731c60), all others as a module, whose bytes go back at once; a missing file or one the library refuses: 0 and no entry")
def music_file():
    out = {}; good = True
    for name in ("a.mo3", "a.OGG", "b.wav", "x.y.Mp3", "none", "old.xm", "a.oggx"):
        for there, plays in ((1, 1), (1, 0), (0, 1)):
            m = machine(); app, a, t = music(m, {name.lower(): b"some bytes"} if there else {}, new=name != "old.xm", plays=plays); held, wrong = blocks(m); got = m.call(0x4605A0, a, 3, ecx=string(m, name)) & 255; e = t.find(3); stream = name.lower().endswith((".ogg", ".wav", ".mp3")); kept = 10 in held.values(); row = (m.u32(e + 0x18), m.u32(e + 0x1C)) if e != t.head else None
            word = m.did[0][0] if m.did else None; want = there and plays; out[name, there, plays] = got, word, row, kept; handle = 0x53 if stream else 0x51 if name == "old.xm" else 0x52
            good &= (got, row, kept, m.closed) == (int(bool(want)), ((0, handle) if stream else (handle, 0)) if want else None, bool(want and stream), there) and word == (None if not there else "stream" if stream else "module (old)" if name == "old.xm" else "module") and (not kept or m.u32(0x731C60 + 12) in held)
    return f"(answer, asked for, (module, stream), bytes kept) {({k: v for k, v in out.items() if k[1:] == (1, 1)})}; refused or missing {sorted({v for k, v in out.items() if k[1:] != (1, 1)}, key=str)}", good
@claim("music.md Files", "0x460bf0 loads the score a second time and the cymbals; a failure of either turns the music off (0x41) and the other is tried all the same; the bar moves 3,500 for each. 0x460d20 loads the credits' tune once")
def music_all():
    out = {}; score, hats, credits_ = "sounds\\mainmusic.mo3", "sounds\\mainmusic_hihats.mo3", "sounds\\zombiesonyourlawn.ogg"
    for name, files in (("both", (score, hats)), ("no score", (hats,)), ("no cymbals", (score,))):
        m = machine(); app, a, t = music(m, {f: b"x" for f in files}); m.call(0x460BF0, ecx=a); out[name] = [k for k in (1, 2, 3, 4) if t.find(k) != t.head], m.read(a + 0x41, 1)[0], m.u32(app + 0x57C), sum(v[0] == "attribute" for v in m.did)
    for name, files in (("credits", (credits_,)), ("no credits", ())):
        m = machine(); app, a, t = music(m, {f: b"x" for f in files}); m.call(0x460D20, esi=a); m.call(0x460D20, esi=a); out[name] = [k for k in (1, 2, 3, 4) if t.find(k) != t.head], m.read(a + 0x41, 1)[0], len(m.opened), sum(v[0] == "attribute" for v in m.did)
    return f"(tunes there, off, progress or files opened, settings) {out}", out == {"both": ([2, 3], 0, 7000, 2), "no score": ([3], 1, 7000, 1), "no cymbals": ([2], 1, 7000, 1), "credits": ([4], 0, 1, 1), "no credits": ([], 1, 2, 0)}
@claim("music.md Files", "0x460ee0 starts a loaded copy at a place: a module is stopped, set to its order and volume and played; a stream goes to the class's own start, repeated only for the credits' tune; one not loaded: nothing")
def music_start():
    out = {}
    for n, row in ((2, (0x61, 0)), (4, (0, 0x62)), (3, (0, 0x63)), (1, None)):
        m = machine(); app, a, t = music(m, {}); m.replace(0x4609A0, lambda x: (m.did.append(("channels", x.eax)), x.ret(0, 4)))
        if row: e, _ = t.put_in(n); m.put(e + 0x18, *row); m.write(e + 0x30, struct.pack("<d", 0.5))
        m.call(0x460EE0, a, 7, *struct.unpack("<2I", struct.pack("<d", 0.8)), ebx=n); out[n] = m.did[:]
    return f"{out}", out == {2: [("stop", 0x61), ("channels", 2), ("volume", 0x61, 0xFFFFFFFF, 40, 0xFFFFFF9B), ("flags", 0x61, 0x8204), ("place", 0x61, 0x80000007, 0), ("play", 0x61, 0)], 4: [("play stream", 4, 7, 1)], 3: [("play stream", 3, 7, 0)], 1: []}

@claim("text.md Reading the file", "0x5279c0: a missing file is a failure, an empty one is not; nothing readable is a failure too; closed each time; 0x527b00 gives a message for a failure and goes on")
def text_file():
    out = {}
    for name, data, cut in (("entries", b"[ONE]\r\nfirst\r\n[TWO]\r\nsecond\r\n", 1 << 30), ("empty", b"", 1 << 30), ("missing", None, 0), ("unreadable", b"[ONE]\r\nx", 0)):
        m = machine(); archive_in(m, {} if data is None else {"t.txt": data}, 0x731CA8); m.short_read = cut; got = []; m.replace(0x527840, lambda x: x.ret(0)); reader = [c for c in CALLS[0x5279C0] if ROWS.get(c, {}).get("name") == "Text_ReadEntries"][0]; m.replace(reader, lambda x: (got.append(x), x.ret(1))); said = []; m.import_(0x6D52A4, lambda x: (said.append(1), x.ret(1, 16))); m.import_(0x6D53DC, lambda x: x.ret(0)); fmt = [c for c in CALLS[0x527B00] if ROWS.get(c, {}).get("name") == "Text_Format"][0]; m.replace(fmt, lambda x: (x.write(x.arg(0), x.read(string(x, "said"), 0x1C)), x.ret(x.arg(0))))
        a = m.call(0x5279C0, eax=m.text("t.txt")) & 255; shut_ = m.closed; m.call(0x527B00, eax=m.text("t.txt")); out[name] = a, shut_, len(got) // 2, len(said)
    return f"(answer, closed, read, messages) {out}", out == {"entries": (1, 1, 1, 0), "empty": (1, 1, 0, 0), "missing": (0, 0, 0, 1), "unreadable": (0, 1, 0, 1)}
@claim("text.md Reading the file", "0x527e40: whether [NAME] has an entry; anything without the opening bracket or shorter than three letters has none; the last letter is dropped unseen")
def text_there():
    m = machine(); stops(m); app = m.alloc(0x1000); m.put(0x731CDC, app); t = Map(m, "attributes"); m.write(app + 0x694, m.read(t.a, 0x20)); t.a = app + 0x694; [t.put_in(k) for k in ("ONE", "a name that is longer than fifteen letters")]
    out = {s: m.call(0x527E40, edx=string(m, s)) & 255 for s in ("[ONE]", "[ONE", "[ONE)", "ONE]", "[TWO]", "[]", "[one]", "", "[a name that is longer than fifteen letters]", "[x]")}
    return f"{out}", out == {"[ONE]": 1, "[ONE": 0, "[ONE)": 1, "ONE]": 0, "[TWO]": 0, "[]": 0, "[one]": 0, "": 0, "[a name that is longer than fifteen letters]": 1, "[x]": 0}
@claim("app_life.md Start", "the player of the last time by name (CurUser), only if loading the list has not set one already; no such name or none kept: the most recent one; written back with the player's file, without a player not at all")
def registry():
    out = {}
    for name, already, kept, known in (("last time", 0, "Ann", 1), ("gone since", 0, "Ann", 0), ("nothing kept", 0, None, 1), ("set while loading", 1, "Ann", 1)):
        m = machine(); app = m.alloc(0x1000); m.put(app + 0x948, 0x123400); log = []
        m.replace(0x472260, lambda x: (log.append(f"list, flag {x.arg(0)}"), already and x.put(app + 0x94C, 77), x.ret(1, 4))); m.replace(0x5D2DB0, lambda x: (log.append("asks for " + told(x, x.arg(0))), kept and x.write(x.arg(1), x.read(string(x, kept), 0x1C)), x.ret(int(kept is not None), 8))); m.replace(0x472E20, lambda x: (log.append("by name"), x.ret(88 * known, pops(0x472E20)))); m.replace(0x471D30, lambda x: (log.append("first"), x.ret(99)))
        m.call(0x457FF0, ecx=app); out[name] = log, m.u32(app + 0x94C)
    for player in (1, 0):
        m = machine(); app = m.alloc(0x1000); log = []; p = m.alloc(0x7000); m.write(p, m.read(string(m, "Ann"), 0x1C)); m.put(app + 0x94C, p * player)
        m.replace(0x5D2300, lambda x: (log.append(f"{told(x, x.arg(0))} = {told(x, x.arg(1))}"), x.ret(1, 8))); m.replace(0x470430, lambda x: (log.append("player saved"), x.ret(0, pops(0x470430)))); m.replace(0x6395C0, lambda x: (log.append("the rest"), x.ret(0))); m.call(0x4540F0, ecx=app); out[f"written, player {player}"] = log
    a, q = "list, flag 0", "asks for CurUser"; return f"{out}", out == {"last time": ([a, q, "by name"], 88), "gone since": ([a, q, "by name", "first"], 99), "nothing kept": ([a, q, "first"], 99), "set while loading": ([a], 77), "written, player 1": ["CurUser = Ann", "player saved", "the rest"], "written, player 0": ["the rest"]}
@claim("app_life.md Small ones", "0x45b9c0, the state in words for a crash report: before the program, by state 0, 1, 5, 7, 6; without a level its own word; in the adventure the level's name, from the second round on with F before it; in a mode the mode's name of the table", True)
def words():
    out = {}
    from world import World
    m = World(level=14); m.put(0x731C50, m.app); formats(m)
    def says(): o = m.alloc(0x20); m.call(0x45B9C0, o); return told(m, o)
    for state in (0, 1, 5, 7, 6): m.put(m.app + 0x91C, state); out[state] = says()
    m.put(m.app + 0x91C, 3); out["first round"] = says(); m.put(m.user + 0x58, 1); out["second"] = says(); m.put(m.app + 0x918, 16); out["mode 16"] = says(); table = text_at(m, m.u32(0x72A36C + 24 * 16)); m.put(m.app + 0x868, 0); out["no level"] = says(); m.put(0x731C50, 0); out["no program"] = says()
    return f"{len(set(out.values()))} different answers of {len(out)}; first round {out['first round']}, second {out['second']}, mode as in the table {out['mode 16'] == table}", len(set(out.values())) == len(out) and out["second"] == "F" + out["first round"] == "F2-4" and out["mode 16"] == table != ""
def jump(text):
    m = machine(); app, d, p = m.alloc(0x1000), m.alloc(0x200), m.alloc(0x7000); m.put(d + 0x190, app, m.alloc(0x200)); m.write(m.u32(d + 0x194) + 0xA4, m.read(string(m, text), 0x1C)); m.put(app + 0x94C, p); m.put(app + 0x918, 5); log = []; m.put(app, m.alloc(0x200)); f = m.alloc(16); m.put(m.u32(app) + 0x120, f); m.replace(f, lambda x: (log.append("asks again"), x.ret(0, 24))); m.replace(0x470430, lambda x: (log.append("saved"), x.ret(0, pops(0x470430))))
    def scan(x):
        form = text_at(x, x.arg(1)); s = text_at(x, x.arg(0)); n = 0
        for part in re.findall(r"%d|.", form):
            g = re.match(r"\s*[-+]?\d+", s) if part == "%d" else re.match(re.escape(part), s)
            if not g: break
            if part == "%d": x.put(x.arg(2 + n), int(g[0])); n += 1
            s = s[g.end():]
        x.ret(n)
    m.replace(0x6A0B5D, scan); got = m.call(0x433990, d) & 255; return got, m.i32(app + 0x918), m.i32(p + 0x50), m.i32(p + 0x58), log
@claim("app_life.md Dead", "the jump dialog 0x433990: number or area-level (ten to an area), f or F before it for the second round, c or C and a number for a mode, held between 0 and 72; nothing sensible: asked again. A mode is not saved, a level is")
def jumps():
    got = {t: jump(t) for t in ("12", "3-4", "f7", "F2-1", "c16", "C99", "c-3", "", "0", "word", "2-", "1-15")}; y = lambda l, r: (1, 0, l, r, ["saved"]); no = (0, 5, 0, 0, ["asks again"]); c = lambda n: (1, n, 0, 0, [])
    return f"(answer, mode, level, rounds, done) {got}", got == {"12": y(12, 0), "3-4": y(24, 0), "f7": y(7, 1), "F2-1": y(11, 1), "c16": c(16), "C99": c(72), "c-3": c(0), "0": no, "word": no, "": no, "2-": y(2, 0), "1-15": y(15, 0)}
# The cloud, achievements, saved levels
def cloud_of(m, files, takes=1):
    """Steam's place for files, ours: small name -> bytes; nothing if files is None."""
    if files is None: return m.import_(0x6D548C, lambda x: x.ret(0))
    store, t, code = m.alloc(8), m.alloc(0x40), m.alloc(0x100); m.put(store, t); m.import_(0x6D548C, lambda x: x.ret(store)); n = lambda x: text_at(x, x.arg(0)); m.asked = []
    def read(x): d = files[n(x)][:x.arg(2)]; m.asked.append(n(x)); x.write(x.arg(1), d); x.ret(len(d), 12)
    def write(x): takes and files.__setitem__(n(x), x.read(x.arg(1), x.arg(2))); x.ret(takes, 12)
    for k, f in ((0, write), (4, lambda x: x.ret(len(files.get(n(x), b"")), 4)), (8, read), (12, lambda x: x.ret(int(n(x) in files), 4)), (16, lambda x: x.ret(len(files))), (20, lambda x: x.ret(x.text(list(files)[x.arg(0)]), 8)), (24, lambda x: (x.put(x.arg(0), 1000), x.put(x.arg(1), 600), x.ret(1, 8))[-1])): m.put(t + k, code + 16 * (k // 4)); m.replace(code + 16 * (k // 4), f)
LONGNAME = "a_name_longer_than_fifteen_letters.dat"
def called(f, name): return next(c for c in CALLS[f] if ROWS.get(c, {}).get("name") == name)
@claim("user_file.md Damaged files", "0x498620 puts a file of the cloud into the save folder; no service, no such file or an empty one: 0 and nothing written")
def cloud_read():
    out = []
    for name, files, new in (("user1.dat", {"user1.dat": b"abc"}, 1), ("user1.dat", {"user1.dat": b"abc"}, 0), (LONGNAME, {LONGNAME: b"abcd"}, 1), ("user1.dat", {}, 1), ("user1.dat", {"user1.dat": b""}, 1), ("user1.dat", None, 1)):
        m = machine(); cloud_of(m, files); m.put(0x731CDC, m.alloc(0x1000)); where = m.alloc(0x40); m.write(where + 0x10, m.read(string(m, "C:/data/"), 0x1C)); disk = []; m.replace(0x5D3390, lambda x: (disk.append((told(x, x.arg(0)), x.read(x.arg(1), x.arg(2)))), x.ret(1, 12)))
        m.replace(0x6053F0, lambda x: x.ret(new)); out.append((m.call(0x498620, where, edi=string(m, name), limit=50_000_000) & 255, disk))
    return f"{out}", out == [(1, [("C:/data/user1.dat", b"abc")])] * 2 + [(1, [("C:/data/" + LONGNAME, b"abcd")])] + [(0, [])] * 3
def service_run(earned, wins, player=1, there=1, known=1, steam=1, record=0):
    m = machine(); app, p, seen = m.alloc(0x1000), m.alloc(0x7000), []; m.put(0x731CDC, app); m.write(0x731C85, bytes([steam])); m.write(app + 0x9E8, bytes([known])); m.put(app + 0x94C, p * player); t = m.alloc(0x40); s = m.alloc(8); m.put(s, t); f = m.alloc(16); m.put(t + 0x18, f)
    def ask(x): seen.append(text_at(x, x.arg(0))); len(seen) - 1 in earned and x.write(x.arg(1), b"\1"); x.ret(1, 8)
    m.replace(f, ask); m.import_(0x6D5484, lambda x: x.ret(s * there)); [m.put(p + 0x5C + 4 * (k - 1), v) for k, v in wins.items()]; m.write(p + 0x24 + 2, bytes([record])); given = []; m.replace(called(0x470B40, "Achievements_Unlock"), lambda x: (given.append(x.u32(x.ecx + 0) if x.ecx else -1), x.ret(1, pops(called(0x470B40, "Achievements_Unlock"))))); m.call(0x470B40, p, limit=50_000_000)
    return [i for i in range(21) if m.read(p + 0x24 + i, 1) == b"\1"], [i for i in range(21) if m.read(p + 0x39 + i, 1) == b"\1"], len(set(seen)), len(given), m.read(p + 0x6480, 1)[0]
@claim("data_details.md Before a level", "Steam's achievements: what the record lacks is entered as earned and as shown, what it has stays as it is; number 16 only with all twenty modes of the table's first page won, and those are 16 to 35, so the code's other limits for survival (five and ten flags) never count; without Steam or before the request is through nothing, not even the mark")
def achievements():
    m = machine(); page = [m.u32(0x72A4D8 + 0x18 * i) for i in range(20)]; every = {k: 1 for k in page}; out = {"some": service_run((2, 5, 20), {}, record=1), "all won": service_run((), every), "no player yet": service_run((3,), every, player=0), "not asked for": service_run((3,), every, known=0), "no Steam": service_run((3,), every, steam=0), "no service": service_run((3,), every, there=0)}
    less = {k: service_run((), every | {k: 0})[3] for k in page}; return f"modes {page[0]} to {page[-1]}; (earned, shown, names asked, 16 given, mark) {out}; one mode one short: {sorted(set(less.values()))}", out == {"some": ([2, 5, 20], [5, 20], 21, 0, 1), "all won": ([], [], 21, 1, 1), "no player yet": ([3], [3], 21, 0, 1), "not asked for": ([], [], 0, 0, 0), "no Steam": ([], [], 0, 0, 0), "no service": ([], [], 0, 1, 1)} and set(less.values()) == {0} and page == [*range(16, 36)]

def formats(m):
    """Texts with numbers and texts put in, ours."""
    def act(x):
        n = [1]
        def one(g): n[0] += 1; v = x.arg(n[0]); return text_at(x, v) if g[0] == "%s" else str(v - (v >> 31 << 32))
        x.write(x.arg(0), x.read(string(x, re.sub("%[ds]", one, text_at(x, x.arg(1)))), 0x1C)); x.ret(x.arg(0))
    m.replace(0x607010, act)
def list_machine(names, files, local, off):
    from ways_texts import players; from ways_user import disk
    m, u = players(names); app = m.u32(0x731CDC); m.write(app + 0xA14, bytes([off])); cloud_of(m, files); formats(m); m.log = log = []
    m.replace(0x606B90, lambda x: (log.append("folder"), x.ret(0))); m.replace(0x605490, lambda x: (x.write(x.arg(0), x.read(string(x, "C:/data/"), 0x1C)), x.ret(x.arg(0)))); m.replace(0x5D3390, lambda x: (log.append("disk " + told(x, x.arg(0)).split("/data/")[-1]), setattr(m, "last", x.read(x.arg(1), x.arg(2))), x.ret(1, 12))[-1])
    m.replace(0x606B20, lambda x: x.ret(int(local is not None), pops(0x606B20))); m.replace(0x458A40, lambda x: (log.append("asks to move up"), x.ret(0, pops(0x458A40)))); m.replace(0x458C00, lambda x: (log.append("asks which to keep"), x.ret(0, pops(0x458C00)))); m.replace(0x498620, lambda x: (log.append("cloud read"), x.ret(int(bool(files) and told(x, x.edi) in files), 4)))
    disk(m, lambda: local() if callable(local) else local or b"", there=lambda: int(local is not None)); return m, u
@claim("user_file.md users.dat", "the list goes to the cloud if that holds a file already and 0xa14 is 0, with a copy in userdata_backup, else to the disk, with the question whether to move up; what is written reads back as the same list")
def list_saved():
    from ways_texts import listed, stream
    out, good = {}, True
    for case, files, off in (("cloud", {"x": b"1"}, 0), ("cloud empty", {}, 0), ("cloud off", {"x": b"1"}, 1), ("no cloud", None, 0), ("no cloud, off", None, 1)):
        m, u = list_machine(("Ann", "bob", "a name of more than fifteen"), files, None, off); m.call(0x472800, u, limit=100_000_000); data = files["users.dat"] if case == "cloud" else m.last; same_copy = m.last == data; m2, u2 = list_machine((), None, None, 1); m2.call(0x471E30, u2, stream(m2, data), limit=50_000_000); out[case] = [v for v in m.log if v != "folder"]; good &= listed(m2, u2) == listed(m, u) and same_copy and len(listed(m, u)) == 3
    return f"{out}, read back the same: {good}", good and out == {"cloud": ["disk userdata_backup/users.dat"], "cloud empty": ["disk userdata/users.dat", "asks to move up"], "cloud off": ["disk userdata/users.dat"], "no cloud": ["disk userdata/users.dat", "asks to move up"], "no cloud, off": ["disk userdata/users.dat"]}
@claim("user_file.md users.dat", "0x472260 without its flag: with files in the cloud a list on the disk leads to the question which to keep, which also turns the cloud off (0xa14 = 1), so that the list is read from the disk; alone in the cloud it is put on the disk, read and erased there; no file: the list stays as it is; with the flag no question")
def list_loaded():
    from ways_texts import listed
    entry = lambda name, use, file: struct.pack("<H", len(name)) + name + struct.pack("<ii", use, file); data = struct.pack("<iH", 14, 2) + entry(b"Ann", 7, 3) + entry(b"bob", 4, 9); out = {}
    for case, files, local, off, flag in (("cloud only", {"users.dat": data}, None, 0, 0), ("cloud and disk", {"users.dat": data}, data, 0, 0), ("both, cloud off", {"users.dat": data}, data, 1, 0), ("disk only", {}, data, 0, 0), ("no service", None, data, 0, 0), ("nothing", None, None, 0, 0), ("with the flag", {"users.dat": data}, data, 0, 1)):
        m, u = list_machine(("old",), files, local, off); there = {"x": local is not None}; at = m.alloc(200); m.write(at, data)
        def cloud(x): m.log.append("cloud read"); there["x"] = True; x.ret(int(bool(files) and told(x, x.edi) in files), 4)
        m.replace(0x498620, cloud); m.replace(0x5D3760, lambda x: (m.log.append("read"), x.ret(int(there["x"]), 12))); m.replace(0x63CE80, lambda x: x.ret(len(data))); m.replace(0x63CE30, lambda x: x.ret(at)); imported(m, "DeleteFileA", lambda x: (m.log.append("erases it"), x.ret(1, 4)))
        m.replace(0x458C00, lambda x: (m.log.append("asks which to keep"), x.write(m.u32(0x731CDC) + 0xA14, b"\1"), x.ret(0, pops(0x458C00))))  # as the original's own does first of all
        m.call(0x472260, flag, ecx=u, limit=100_000_000); out[case] = m.log, [n for n, *_ in listed(m, u)]
    new, ask, read, cl = ["Ann", "bob"], "asks which to keep", "read", ["cloud read", "read", "erases it"]; return f"{out}", out == {"cloud only": (cl, new), "cloud and disk": ([ask, read], new), "both, cloud off": ([ask, read], new), "disk only": ([read], new), "no service": ([read], new), "nothing": ([read], ["old"]), "with the flag": ([read], new)}
@claim("user_file.md users.dat", "0x470cd0 moves a player up: the record, then the 74 names a saved level can have, then the files on the disk go")
def moved_up():
    from world import World
    from ways_user import filled, written, disk
    m = World(level=1); filled(m, m.user, 9, 1, 1); plain = written(m, m.user); files = {"x": b"1"}; cloud_of(m, files); m.put(0x731CDC, m.app); formats(m); m.write(m.app + 0xA14, b"\0"); m.replace(0x606B90, lambda x: x.ret(0)); m.replace(0x605490, lambda x: (x.write(x.arg(0), x.read(string(x, "C:/data/"), 0x1C)), x.ret(x.arg(0)))); m.replace(0x5D3390, lambda x: x.ret(1, 12)); levels, gone = [], []
    m.replace(0x490890, lambda x: (levels.append((told(x, x.arg(0)), told(x, x.arg(1)))), x.ret(1, pops(0x490890)))); m.replace(0x470860, lambda x: (gone.append(1), x.ret(0))); m.call(0x470CD0, ecx=m.user, limit=100_000_000)
    return f"{len(files['user3.dat']) if 'user3.dat' in files else files.keys()} bytes, the same as on the disk {files.get('user3.dat') == plain}; levels {len(levels)}: {levels[:1]} {levels[-1:]}; files gone {len(gone)}", files.get("user3.dat") == plain and levels == [(f"C:/data/userdata\\game3_{i}.dat", f"game3_{i}.dat") for i in range(74)] and len(gone) == 1
def buffer(m, reading, data=b""):
    """The original's own buffer of bytes, with the two marks of a saved level behind it: damaged (0x28), reading (0x29)."""
    b = m.alloc(0x40); m.call(0x63C200, ecx=b); data and m.call(0x63C880, bytes_at(m, data), len(data), ecx=b); m.write(b + 0x28, bytes([0, reading])); return b
def bytes_at(m, data): a = m.alloc(len(data) + 4); m.write(a, data); return a
def held_by(m, b): m.replace(0x523660, lambda x: x.ret()); n = m.call(0x63CE80, ecx=b); return m.read(m.call(0x63CE30, ecx=b) & 0xFFFFFFFF, n) if n else b""
@claim("saved_level.md Pointers", "kinds of particle systems (106) and trails (1) and pictures (879) are kept as their number in the table, none as -1 (picture 879); a kind out of range leaves the place as it was (a picture's number is not checked, read); at the end of the data the first of the table is put in and the mark for damage set (0x28)")
def kept_kinds():
    out = {}; good = True
    m = machine(); parts, trails = m.alloc(8 * 106), m.alloc(0x38); m.put(0x731C9C, parts); m.put(0x731CB4, trails); pictures = [m.alloc(4) for _ in range(879)]; values = [0x600000 + 16 * i for i in range(879)]; [m.put(p, v) for p, v in zip(pictures, values)]; m.put(0x725990, *pictures); m.write(0x731C84, b"\1"); stops(m); m.replace(0x6A2083, lambda x: x.ret(0))
    for name, f, regs, table, none in (("particles", 0x48FAF0, lambda b, p: {"esi": b, "eax": p}, [parts + 8 * i for i in range(106)], -1), ("trails", 0x48FB90, lambda b, p: {"esi": b, "edi": p}, [trails], -1), ("pictures", 0x48FC30, lambda b, p: {"esi": b, "edi": p}, values, 879)):
        place = m.alloc(8); right = 0
        for i in sorted({0, 1, 50, len(table) - 1} & set(range(len(table)))) + [None]:
            m.put(place, table[i] if i is not None else 0); b = buffer(m, 0); m.call(f, **regs(b, place), limit=50_000_000); d = held_by(m, b); m.put(place, 0x99); r = buffer(m, 1, d); m.call(f, **regs(r, place), limit=50_000_000); right += struct.unpack("<i", d[:4])[0] == (i if i is not None else none) and m.u32(place) == (table[i] if i is not None else 0) and m.read(r + 0x28, 1) == b"\0"
        m.put(place, 0x99); r = buffer(m, 1, struct.pack("<i", len(table) + 5)) if name != "pictures" else None; r and m.call(f, **regs(r, place)); wide = m.u32(place) == 0x99
        m.put(place, 0x99); r = buffer(m, 1, b"ab"); m.call(f, **regs(r, place)); end = m.u32(place) == table[0], m.read(r + 0x28, 1)[0]; m.put(place, 0x4242); b = buffer(m, 0); m.call(f, **regs(b, place), limit=50_000_000); other = struct.unpack("<i", held_by(m, b)[:4])[0]
        out[name] = right, wide, end, other; good &= wide and end == (True, 1) and other == none
    return f"(written and read right, out of range left alone, data at an end, an unknown one is written as) {out}", good and [v[0] for v in out.values()] == [5, 2, 5]
@claim("saved_level.md Pointers", "0x48fcd0: a list of identities is its number, then for each its size (4) and itself, in order; read, it is made anew whatever was in it; damaged data give an empty one")
def kept_lists():
    m = machine(); stops(m); a, b = m.alloc(16), m.alloc(16); v = m.alloc(4); out = {}; m.put(a + 0xC, 0); values = [0x10001, 0x20005, 7, 0xFFFF0000]
    for w in values: m.put(v, w); m.call(0x5272C0, v, ebx=a)
    def listed(l): n, r = m.u32(l), []; [r.append(m.u32(n)) or (n := m.u32(n + 4)) for _ in range(9) if n]; return r, m.u32(l + 8)
    for name, l in (("four", a), ("empty", m.alloc(16))): w = buffer(m, 0); m.call(0x48FCD0, l, ecx=w); d = held_by(m, w); m.put(b, 1, 2, 3); m.call(0x48FCD0, b, ecx=buffer(m, 1, d)); out[name] = struct.unpack(f"<{len(d) // 4}I", d), listed(b)
    r = buffer(m, 1, b"x"); m.call(0x48FCD0, b, ecx=r); return f"{out}; damaged {listed(b)}, mark {m.read(r + 0x28, 1)[0]}", out == {"four": ((4, *(w for v in values for w in (4, v))), (values, 4)), "empty": ((0,), ([], 0))} and listed(b) == ([], 0) and m.read(r + 0x28, 1) == b"\1"
@claim("containers.md Maps", "copies of pictures by kind (0x732640): made once per picture and kind and found again; 0x44b600 deletes every copy and empties the three maps, which can be used again")
def copies():
    m = machine(); stops(m); made, gone = [], []
    for i in range(3): t = Map(m, "changed pictures"); m.write(0x732640 + 0x20 * i, m.read(t.a, 0x20))
    def copy(x): o = thing(x, "copy", gone, {0: (f"{len(made)} deleted", 4)}); made.append(o); x.ret(o, pops(0x44B8C0))
    m.replace(0x44B8C0, copy); pictures = [m.alloc(0x40) for _ in range(5)]; got = {(k, p): m.call(0x44BA30, p, eax=k) & 0xFFFFFFFF for k in range(3) for p in pictures}; again = {(k, p): m.call(0x44BA30, p, eax=k) & 0xFFFFFFFF for k in range(3) for p in pictures}; n = len(made); m.call(0x44B600); left = [m.u32(0x732640 + 0x20 * i + 0x1C) for i in range(3)]; m.call(0x44BA30, pictures[0], eax=1)
    return f"made {n}, asked again the same {again == got}; deleted {len(gone)} ({len(set(gone))} different), entries left {left}, then made again {len(made) - n}", n == 15 and again == got and len(gone) == len(set(gone)) == 15 and left == [0] * 3 and len(made) == 16
@claim("app_life.md Saving", "0x416820: in modes 1 to 15 only, and only a higher number of rounds than before, goes into the record, which is then saved")
def rounds():
    out = {}
    for mode, before, now in ((0, 0, 9), (1, 3, 4), (1, 4, 4), (15, 0, 1), (15, 5, 1), (16, 0, 9)):
        m = machine(); app, b, p = m.alloc(0x1000), m.alloc(0x5800), m.alloc(0x7000); m.put(b + 0xA4, app); m.put(app + 0x918, mode); m.put(app + 0x94C, p); m.put(p + 0x58 + 4 * mode, before); saved = []; m.replace(0x416760, lambda x: x.ret(now)); m.replace(0x470430, lambda x: (saved.append(1), x.ret(0, pops(0x470430)))); m.call(0x416820, eax=b); out[mode, before, now] = m.u32(p + 0x58 + 4 * mode), len(saved)
    return f"(mode, before, now): (record, saved) {out}", all(v == ((k[2], 1) if 1 <= k[0] <= 15 and k[2] > k[1] else (k[1], 0)) for k, v in out.items())
@claim("app_life.md Pause", "0x4568d0 closes a dialog: when it was the last, the keys go to the board, else to the menu; the board goes on if nothing holds it any more; one that is not there: 0 and nothing else")
def closed():
    out = {}
    for name, there, more, board, menu, holds in (("last over the board", 1, 0, 1, 1, 0), ("another still open", 1, 1, 1, 0, 1), ("last over the menu", 1, 0, 0, 1, 0), ("over nothing", 1, 0, 0, 0, 0), ("not there", 0, 0, 1, 1, 0)):
        m = machine(); log = []; app = m.alloc(0x1000); w = thing(m, "", log, {}); at = m.alloc(16); m.put(m.u32(w) + 0x20, at); m.put(app + 0x320, w); m.put(app + 0x340, more); b, s = m.alloc(0x5800), m.alloc(0x100); m.put(app + 0x868, b * board); m.put(app + 0x870, s * menu); m.replace(at, lambda x: (log.append("keys to " + {b: "board", s: "menu"}[x.arg(0)]), x.ret(0, 4)))
        m.replace(0x5CE530, lambda x: x.ret(there, 4)); m.replace(0x4567C0, lambda x: x.ret(holds, pops(0x4567C0))); m.replace(0x415CE0, lambda x: (log.append("goes on"), x.ret(0, pops(0x415CE0)))); out[name] = m.call(0x4568D0, 3, ecx=app) & 255, log
    return f"{out}", out == {"last over the board": (1, ["keys to board", "goes on"]), "another still open": (1, []), "last over the menu": (1, ["keys to menu"]), "over nothing": (1, []), "not there": (0, [])}
@claim("app_life.md Pause", "0x4567c0: a dialog holds the board, except a single one of number 28, 49 or 50, and any with a level of mode 43 or 50; none open holds nothing")
def holds():
    def one(numbers, board=1, mode=0, plain=0):
        m = machine(); stops(m); app = m.alloc(0x1000); l = app + 0x344; end = m.alloc(16); m.put(l, m.alloc(4)); m.put(m.u32(l), l); m.put(end, end, end); m.put(l + 0x14, end, len(numbers)); at = end
        for n in numbers: d, e = m.alloc(0x200), m.alloc(16); m.put(d + 0x158, n); m.put(e, end, at, d); m.put(at, e); m.put(end + 4, e); at = e
        m.put(app + 0x868, m.alloc(8) * board); m.put(app + 0x918, mode); return m.call(0x4567C0, ebx=app) & 255
    out = {n: one((n,)) for n in (0, 1, 27, 28, 29, 49, 50, 51)}; more = {"none": one(()), "28 and 1": one((28, 1)), "49 and 50": one((49, 50)), "mode 43": one((1,), mode=43), "mode 50, two": one((1, 2), mode=50), "mode 43 without a level": one((1,), board=0, mode=43), "mode 42": one((1,), mode=42)}
    return f"single {out}; {more}", out == {n: int(n not in (28, 49, 50)) for n in out} and more == {"none": 0, "28 and 1": 1, "49 and 50": 1, "mode 43": 0, "mode 50, two": 0, "mode 43 without a level": 1, "mode 42": 1}
@claim("saved_level.md Header", "0x4906f0: 0xfeeddead, 2 and the date of the program in front; to the cloud if it holds a file and 0xa14 is 0, else to the disk with the question of moving up; the disk refuses: 0 and no question")
def level_saved():
    out = {}
    for case, files, off, works in (("cloud", {"x": b"1"}, 0, 1), ("cloud empty", {}, 0, 1), ("cloud off", {"x": b"1"}, 1, 1), ("no cloud", None, 0, 1), ("disk refuses", None, 0, 0)):
        m = machine(); app, b, p = m.alloc(0x1000), m.alloc(0x5800), m.alloc(0x100); m.put(b + 0xA4, app); m.put(app + 0x918, 12); m.put(app + 0x94C, p); m.put(p + 0x20, 3); m.write(app + 0xA14, bytes([off])); m.put(0x731CDC, app); m.put(0x7327D0, 0x12345678); cloud_of(m, files); formats(m); log = []
        m.replace(0x48FFD0, lambda x: x.ret(0, pops(0x48FFD0))); m.replace(0x498440, lambda x: (log.append((told(x, x.arg(0)), x.read(x.arg(2), x.u32(x.arg(1))))), x.ret(1, 12))); m.replace(0x5D3730, lambda x: (log.append("disk " + told(x, x.arg(0))), x.ret(works, pops(0x5D3730)))); m.replace(0x458A40, lambda x: (log.append("asks to move up"), x.ret(0, pops(0x458A40))))
        out[case] = m.call(0x4906F0, b, string(m, "here.dat"), limit=50_000_000) & 255, log
    head = struct.pack("<4I", 12, 0xFEEDDEAD, 2, 0x12345678); d = "disk here.dat"; q = "asks to move up"
    return f"{out}", out == {"cloud": (1, [("game3_12.dat", head)]), "cloud empty": (1, [d, q]), "cloud off": (1, [d]), "no cloud": (1, [d, q]), "disk refuses": (0, [d])}
@claim("drawing.md Atlas", "the sorting 0x478840 puts any number of pictures in order, tall ones first, then wide ones, none lost: up to 32 by inserting, more by parts, by a heap when it may split no more")
def sorting():
    r = random.Random(4); out = {}
    for n, splits, most in ((0, 9, 99), (1, 9, 99), (32, 32, 9), (33, 33, 99), (60, 60, 4), (400, 400, 999), (400, 400, 6), (300, 1, 99), (90, 0, 99), (90, 0, 3), (200, 200, 1), (200, 200, -1), (200, 200, -2)):
        m = machine(); a = m.alloc(20 * n + 20); sizes = [(r.randint(1, max(most, 1)), r.randint(1, max(most, 1))) if most > 0 else (5, i if most == -1 else n - i) for i in range(n)]; [m.put(a + 20 * i, i, 0, w, h, 7000 + i) for i, (w, h) in enumerate(sizes)]
        m.call(0x478840, a, a + 20 * n, splits, 0x4782A0, limit=30_000_000); got = [tuple(m.u32(a + 20 * i + 4 * k) for k in (0, 2, 3, 4)) for i in range(n)]
        out[n, splits, most] = [(h, w) for _, w, h, _ in got] == sorted(((h, w) for w, h in sizes), reverse=True) and sorted(got) == [(i, w, h, 7000 + i) for i, (w, h) in enumerate(sizes)]
    return f"(number, splits, sizes up to): right {out}", all(out.values())

def run(i):
    try: got, good = CLAIMS[i][2](); return got, ("read again" if CLAIMS[i][3] else "agrees") if good else "DIFFERS"
    except Exception as e: import traceback; return f"not run: {type(e).__name__} {str(e)[:300]} at line {[f.lineno for f in traceback.extract_tb(e.__traceback__)]}", "?"
if __name__ == "__main__":
    wanted = [i for i, c in enumerate(CLAIMS) if not sys.argv[1:] or any(a in c[2].__name__ for a in sys.argv[1:])]
    with ProcessPoolExecutor(5) as pool: done = list(pool.map(run, wanted))
    for i, (got, verdict) in zip(wanted, done): print(f"{CLAIMS[i][0]}: {CLAIMS[i][1]} | {got} | {verdict}")
    print(f"{len(wanted)} claims, " + ", ".join(f"{sum(v == w for _, v in done)} {t}" for w, t in (("agrees", "agree"), ("read again", "read again"), ("DIFFERS", "differ"))))
