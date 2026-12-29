#!/usr/bin/env python3
"""Rules of the framework (widgets, pictures, sounds, texts), run in the emulator with small records made here; no level is needed.

  python tools/framework_rules.py
"""
import math, random, struct
from concurrent.futures import ProcessPoolExecutor
WIDGET, MANAGER, WIDGET_TABLE = 0x54FFA0, 0x54E2C0, 0x6FBFF4
OPEN, READ, SEEK, CLOSE = 0x627EF0, 0x6280A0, 0x628010, 0x627FB0  # the sounds' own way to files
ADD, FRONT, BACK, BEHIND, BEFORE = 0x54BD50, 0x54C940, 0x54CB40, 0x54CD00, 0x54CF20

def machine():
    from emulate import Machine
    m = Machine(); m.replace(0x69FD92, lambda x: x.ret(x.alloc(max(x.arg(0), 1)))); return m  # the second "new"
def string(m, text):
    a = m.alloc(0x1C); d = text.encode("latin1"); m.put(a + 0x14, len(d), max(15, len(d)))
    if len(d) > 15: m.put(a + 4, m.text(text))
    else: m.write(a + 4, d + b"\0")
    return a
def told(m, a): n, room = m.u32(a + 0x14), m.u32(a + 0x18); return m.read(m.u32(a + 4) if room > 15 else a + 4, n).decode("latin1")
def f64(m, a): return struct.unpack("<d", m.read(a, 8))[0]
def halves(v): return struct.unpack("<2I", struct.pack("<d", v))
def real(m, a, v): m.write(a, struct.pack("<d", v))
def st0(m):  # the result of a function that returns a number with a fraction
    from unicorn.x86_const import UC_X86_REG_ST0
    mant, exp = m.u.reg_read(UC_X86_REG_ST0); return 0.0 if not mant else (-1 if exp >> 15 else 1) * mant / (1 << 63) * 2.0 ** ((exp & 0x7FFF) - 16383)

class Widgets:
    """A manager and plain widgets; what the program tells a widget is written down."""
    SLOTS = {42: ("wants focus?", 0), 45: ("focus", 0), 46: ("no focus", 0), 47: ("letter", 1), 48: ("key", 1), 49: ("key up", 1), 50: ("in", 0), 51: ("out", 0), 52: ("move", 2), 54: ("down", 3), 56: ("up", 3), 58: ("drag", 2), 22: ("update", 0)}
    def __init__(self):
        self.m = m = machine(); app = m.alloc(0x900); self.log = []; self.names = {}; self.want = set(); self.act = {}
        self.mgr = m.alloc(0x300); m.call(MANAGER, app, ecx=self.mgr); m.call(0x54EF60, self.rect(0, 0, 800, 600), self.rect(0, 0, 800, 600), ecx=self.mgr)
        self.table = m.alloc(0x200); m.write(self.table, m.read(WIDGET_TABLE, 0x118))
        for slot, (name, args) in self.SLOTS.items():
            at = 0x0EFF0800 + 8 * slot; m.put(self.table + 4 * slot, at); m.replace(at, lambda x, s=slot, n=name, k=args: self.hear(x, s, n, k))
    def rect(self, *v): a = self.m.alloc(16); self.m.put(a, *v); return a
    def hear(self, x, slot, name, args):
        w = self.names[x.ecx]
        if slot != 42: self.log.append(f"{w} {name}" + (" (" + ", ".join(str(x.i32(x.esp + 4 + 4 * i)) for i in range(args)) + ")" if args else ""))
        if (slot, w) in self.act: self.act[slot, w]()
        x.ret(int(w in self.want), 4 * args)
    def make(self, name, x=0, y=0, w=10, h=10, layer=0, parent=None):
        m = self.m; a = m.alloc(0xA0); m.call(WIDGET, ecx=a); m.put(a, self.table); m.put(a + 0x40, x, y, w, h); m.put(a + 0x60, layer); self.names[a] = name
        m.call(ADD, a, ecx=parent or self.mgr); return a
    def order(self, parent=None):
        m = self.m; head = m.u32((parent or self.mgr) + 0x18); at = m.u32(head); out = ""
        while at != head: out += self.names[m.u32(at + 8)]; at = m.u32(at)
        return out
    def said(self): out = "; ".join(self.log) or "nothing"; self.log.clear(); return out

def layers(_):
    w = Widgets(); out = []
    for n, layer in (("a", 0), ("b", 1), ("c", 0), ("d", 2), ("e", 1), ("f", 0)): w.make(n, layer=layer)
    find = {n: a for a, n in w.names.items()}; out.append("a0 b1 c0 d2 e1 f0 put in: " + w.order())
    for text, fn, args in (("a to the front", FRONT, "a"), ("d to the back", BACK, "d"), ("e to the back", BACK, "e"), ("f behind b", BEHIND, "fb"), ("b in front of e", BEFORE, "be"), ("c in front of d", BEFORE, "cd")):
        w.m.call(fn, *(find[x] for x in args), ecx=w.mgr); out.append(f"{text}: {w.order()}")
    return ", ".join(out)
def mouse(_):
    w = Widgets(); m = w.m; g = w.mgr; out = []; a = w.make("A", 100, 100, 50, 50); b = w.make("B", 120, 100, 50, 50); c = w.make("C", 5, 5, 10, 10, parent=b); w.want = {"A"}; w.said()
    def do(text, fn, *args): m.call(fn, *args, ecx=g); out.append(f"{text}: {w.said()}")
    move, down, up = 0x54FB90, 0x54F9D0, 0x54F8C0
    do("to 110 110", move, 110, 110); do("to 130 130 (both)", move, 130, 130); do("to 126 106 (child of B)", move, 126, 106)
    do("back to A", move, 105, 110); do("left down", down, 105, 110, 1); do("over to B", move, 160, 140); do("right down there", down, 160, 140, -1); do("left up", up, 160, 140, 1); do("right up", up, 160, 140, -1)
    do("letter", 0x54FE20, 120); do("Tab letter", 0x54FE20, 9); do("key 17 down", 0x54FEB0, 17); do("Tab letter with 17 held", 0x54FE20, 9); do("Tab up with 17 held", 0x54FF20, 9); do("the program loses the focus", 0x54F0E0)
    return "; ".join(f"[{x}]" for x in out)
def modal(_):
    w = Widgets(); m = w.m; g = w.mgr; out = []; a = w.make("A", 0, 0, 90, 90); b = w.make("B", 20, 20, 20, 20); w.make("C", 60, 60, 20, 20); w.make("D", 2, 2, 5, 5, parent=b); w.want = {"A", "B"}
    def turn(): m.call(0x54f640, ecx=g); out.append("one update: " + w.said().replace(" update", ""))
    def at(x, y): v = m.call(0x54E6E0, x, y, *spot, ecx=g); return w.names.get(v & 0xFFFFFFFF, "none")
    spot = m.alloc(4), m.alloc(4); m.call(0x54EFE0, a, ecx=g); w.said(); turn(); out.append("found at 5 5, 23 23, 65 65: " + " ".join(at(*p) for p in ((5, 5), (23, 23), (65, 65))))
    m.call(0x54EE30, b, ecx=g); out.append("B made modal: " + w.said()); out.append("found: " + " ".join(at(*p) for p in ((5, 5), (23, 23), (65, 65)))); turn()
    m.call(0x54EE60, b, ecx=g); out.append("B no longer modal: " + w.said()); out.append("found: " + at(5, 5)); return "; ".join(out)
def slider(_):
    m = machine(); s = m.alloc(0x120); table = m.alloc(0x180); m.write(table, m.read(0x6FC5E4, 92 * 4)); m.put(s, table); m.put(s + 0x48, 6, 100); out = []; told_ = []
    listener, vt = m.alloc(8), m.alloc(16); m.put(listener, vt); m.put(vt, 0x0EFF0800); m.put(s + 0xFC, listener); m.replace(0x0EFF0800, lambda x: (told_.append(f64(x, x.esp + 8)), x.ret(0, 12)))
    for slot, args in ((17, 0), (31, 1), (37, 1)): at = 0x5AFE10 + 8 * slot; m.put(table + 4 * slot, at); m.replace(at, lambda x, n=args: x.ret(0, 4 * n))
    kid = m.alloc(0x100); m.put(kid, table); m.put(s + 0xA4, kid, kid); m.put(s + 0xD4, 10)
    for top, page in ((100, 50), (100, 10), (1000, 20), (40, 50)):
        real(m, s + 0xC0, top); real(m, s + 0xC8, page); row = []
        for v in (-5, 0, 0.25 * top, top):
            m.call(0x552C10, *halves(v), ecx=s); row.append(f"{v:g}->{f64(m, s + 0xB8):g} at {m.call(0x553020, ecx=s)}")
        out.append(f"range {top}, page {page}: track {m.call(0x552F00, ecx=s)}, thumb {m.call(0x552FA0, ecx=s)}; " + ", ".join(row))
    return " | ".join(out)
def texts(_):
    m = machine(); out = []; to = m.alloc(0x1C)
    def whole(fn, t):
        a = m.alloc(4); s = string(m, t); ok = m.call(fn, *struct.unpack("<7I", m.read(s, 28)), a) & 255; return m.i32(a) if ok else "refused"
    def fraction(t): a = m.alloc(8); s = string(m, t); ok = m.call(0x6060F0, *struct.unpack("<7I", m.read(s, 28)), a) & 255; return f64(m, a) if ok else "refused"
    out.append("whole " + ", ".join(f"{t!r} {whole(0x605D30, t)}" for t in ("42", "-7", "0x1F", "-0x10", "+3", " 5", "", "-", "0x", "x9", "5x", "4294967297")))
    out.append("fraction " + ", ".join(f"{t!r} {fraction(t)}" for t in ("1.5", "-.25", "3.", "1e3", "")))
    def made(fn, t): a = m.alloc(0x1C); m.call(fn, a, string(m, t)); return told(m, a)
    return "; ".join(out)

def lines(_):
    m = machine(); rng = random.Random(3); g = m.alloc(0x60); m.put(g + 0x20, 10, 20, 100, 50); p = [m.alloc(8) for _ in range(4)]; kept = off = 0; worst = 0
    for _ in range(400):
        v = [rng.uniform(-60, 200) for _ in range(4)]
        for a, x in zip(p, v): real(m, a, x)
        ok = m.call(0x59EDE0, *p, ecx=g) & 255; r = [f64(m, a) for a in p]; x0, y0, x1, y1 = v; dx, dy = x1 - x0, y1 - y0; lo, hi = 0.0, 1.0
        for d, s, l, h in ((dx, x0, 10, 109), (dy, y0, 20, 69)): t = sorted(((l - s) / d, (h - s) / d)); lo, hi = max(lo, t[0]), min(hi, t[1])
        if lo > hi: off += ok; continue
        kept += ok; ends = sorted(((x0 + t * dx, y0 + t * dy) for t in (lo, hi))); worst = max(worst, max(abs(a - b) for e, f in zip(sorted((tuple(r[:2]), tuple(r[2:]))), ends) for a, b in zip(e, f)))
    return f"clip 10 20 100 50, 400 lines: {kept} kept, differ from our own cut to 109 and 69 by at most {worst:.1e}; kept though outside: {off}"
def stretch(_):
    m = machine(); src, clip, dest, s, d = (m.alloc(32) for _ in range(5)); out = []; m.put(src, 0, 0, 40, 20); m.put(clip, 0, 0, 100, 100)
    for name, fn in (("plain", 0x5B31B0), ("mirrored", 0x5B3330)):
        for x, w in ((80, 40), (-10, 40), (80, 80), (120, 10)):
            m.put(dest, x, 10, w, 20); ok = m.call(fn, src, clip, dest, s, d, ecx=0) & 255
            out.append(f"{name} at {x} wide {w}: " + (f"{f64(m, s + 16):g} columns from {f64(m, s):g} on {m.i32(d)} to {m.i32(d) + m.i32(d + 8)}" if ok else "nothing"))
    return "; ".join(out)
def frames(_):
    m = machine(); out = []
    for kind, cells, first, last in ((0, 4, 0, 0), (2, 4, 0, 0), (2, 4, 30, 50), (2, 1, 0, 0), (1, 5, 0, 7)):
        a = m.alloc(0x40); m.call(0x5A1340, ecx=a); m.put(a, kind, 10); m.call(0x5A1460, cells, first, last, ecx=a); lists = [[m.i32(p) for p in range(m.u32(a + at + 0xC), m.u32(a + at + 0x10), 4)] for at in (0xC, 0x24)]
        out.append(f"kind {kind}, {cells} cells, first {first} last {last}: {m.i32(a + 8)} frames, times {lists[0]}, cells {lists[1]}, in all {m.i32(a + 0x3C)}")
    return "; ".join(out)
def alpha(_):
    m = machine(); out = []; image = m.alloc(0xA0)
    for name, px in (("all solid", [0xFF112233] * 4), ("one clear", [0xFF112233] * 3 + [0x112233]), ("one half", [0xFF112233] * 3 + [0x80112233]), ("both", [0, 0x80112233, 0xFF112233, 1 << 24]), ("no pixels", None)):
        at = m.alloc(16); m.put(image + 0x24, 2, 2); m.put(image + 0x38, at if px else 0); m.put(at, *(px or [0])); m.write(image + 0x64, b"\1"); m.call(0x5AF4F0, ecx=image); out.append(f"{name}: clear {m.read(image + 0x51, 1)[0]}, part {m.read(image + 0x52, 1)[0]}")
    return "; ".join(out)
def test3d(_):
    m = machine(); edge = max(d for d in range(256) if m.call(0x56EDA0, 0x808080, 0x808080 + d if d < 128 else 0x8080FF) <= 0x300); wrong = 0; rng = random.Random(4)
    for _ in range(200): a, b = rng.getrandbits(24), rng.getrandbits(24); wrong += m.call(0x56EDA0, a, b) != sum(((a >> s & 255) - (b >> s & 255)) ** 2 for s in (0, 8, 16))
    out = [f"distance is the sum of squares, wrong in {wrong} of 200; one colour may be off by {edge}"]
    for fn, name, masks, size in ((0x5C84F0, "0x5c84f0", (0xFF0000, 0xFF00, 0xFF), 4), (0x5C86A0, "0x5c86a0", (0xF800, 0x7E0, 0x1F), 2)):
        got, sur, desc = m.alloc(0x20), m.alloc(64), m.alloc(0x80); px = m.alloc(64); m.put(got + 4, px, 2, 1); m.write(sur, (0x12345678 if size == 4 else 0xF81F).to_bytes(size, "little") + (0x00ABCDEF if size == 4 else 0x07E0).to_bytes(size, "little"))
        m.put(desc + 0x10, 32); m.put(desc + 0x24, sur); m.put(desc + 0x58, *masks); m.call(fn, got, desc, 0); out.append(f"{name} takes {size} bytes a pixel: {m.u32(px):08x} {m.u32(px + 4):08x}")
    return "; ".join(out)
def loudness(_):
    m = machine(); out = []; man = m.alloc(0x30A0); it = m.alloc(0x40); buf, vt = m.alloc(4), m.alloc(0x60); m.put(buf, vt); got = []
    for slot in (15, 17): at = 0x0EFF0800 + 8 * slot; m.put(vt + 4 * slot, at); m.replace(at, lambda x: (got.append(x.i32(x.esp + 8)), x.ret(0, 8)))
    out.append("volume to hundredths of a decibel " + ", ".join(f"{v:g} {m.call(0x628680, *halves(v), ecx=man)}" for v in (1, .85, .55, .5, .25, .1, .05, .04, .02, 0)))
    m.put(it + 4, man); m.put(it + 0xC, buf); m.put(it + 0x30, 44100)
    for a, b, c in ((1, 1, 1), (.55, 1, 1), (.55, .5, 1), (.55, .5, .5), (.2, .2, .2)): real(m, man + 0x3088, a); real(m, it + 0x18, b); real(m, it + 0x28, c); m.call(0x62B630, ecx=it)
    out.append(f"program x own x list: {got}"); got.clear()
    for n in (0, 12, -12, 1, 40, -120): m.call(0x62B8B0, *halves(n), ecx=it)
    out.append(f"pitch 0, 12, -12, 1, 40, -120 from 44100: {got}"); return "; ".join(out)
def au(_):  # the 256 values of a byte in an .au file, through the original's reader
    m = machine(); man = m.alloc(0x30A0); ds, vt, held = m.alloc(4), m.alloc(0x80), m.alloc(2048); m.put(ds, vt); m.put(man + 0x3094, ds)
    data = struct.pack(">6I", 0x2E736E64, 24, 256, 1, 8000, 1) + bytes(range(256)); at = [0]
    def fread(x): n = x.arg(1) * x.arg(2); part = data[at[0]:at[0] + n]; at[0] += n; x.write(x.arg(0), part); x.ret(len(part) // max(1, x.arg(1)))
    m.replace(OPEN, lambda x: x.ret(1)); m.replace(READ, fread); m.replace(SEEK, lambda x: (at.__setitem__(0, x.arg(1)), x.ret(0))); m.replace(CLOSE, lambda x: x.ret(0))
    for slot, fn in ((3, lambda x: (x.put(x.arg(2), ds), x.ret(0, 16))), (11, lambda x: (x.put(x.arg(3), held), x.put(x.arg(4), 512), x.ret(0, 32))), (19, lambda x: x.ret(0, 20))): code = 0x0EFF0800 + 8 * slot; m.put(vt + 4 * slot, code); m.replace(code, fn)
    ok = m.call(0x629280, 0, string(m, "x"), ecx=man) & 255; r = struct.unpack("<256h", m.read(held, 512))
    def usual(b): b ^= 255; v = ((b & 15) * 8 + 132 << (b >> 4 & 7)) - 132; return -v if b & 128 else v
    share = {b: abs(r[b] - usual(b)) / max(1, abs(usual(b))) for b in range(256)}; bad = [b for b in share if share[b] > .1 and abs(usual(b)) > 100]
    return f"read {ok}; against the usual mu-law table the loud values (above 1000) differ by at most {max(v for b, v in share.items() if b not in bad and abs(usual(b)) > 1000):.1%}, except " + ", ".join(f"byte {b:#x}: {r[b]} for {usual(b)}" for b in bad)
def turned(_):
    m = machine(); a, b, v, r = (m.alloc(0x40) for _ in range(4)); out = [];
    m.put(a, 1.0, 2.0, 3.0, 4.0, 5.0, 6.0, 0.0, 0.0, 1.0); m.put(b, 2.0, 0.0, 10.0, 0.0, 3.0, 20.0, 0.0, 0.0, 1.0); m.call(0x5F6BB0, r, b, ecx=a); mine = [[sum(m.f32(a + 12 * i + 4 * k) * m.f32(b + 12 * k + 4 * j) for k in range(3)) for j in range(3)] for i in range(3)]
    out.append(f"left times right: {[[m.f32(r + 12 * i + 4 * j) for j in range(3)] for i in range(3)] == mine}"); return "; ".join(out)
def marks(_):
    m = machine(); out = []
    def made(fn, t): a = m.alloc(0x1C); m.call(fn, a, string(m, t)); return told(m, a)
    for t in ("a &lt;b&gt; &amp; c", "&#65;&#x42;", "x&cr;y&nbsp;z", "&what;end", "no end & here", "&quot;&apos;"): out.append(f"{t!r} -> {made(0x607500, t)!r}")
    out.append("trim " + repr(made(0x605C80, " \t a b \n"))); out.append("in an address " + repr(made(0x6055A0, "a b&c/d?e=f:%+"))); return "; ".join(out)
def keys(_):
    m = machine(); m.replace(0x6C06F5, lambda x: (x.write(x.arg(0), x.read(x.arg(0), 12).split(b"\0")[0].upper()), x.ret(x.arg(0))))
    return ", ".join(f"{t} {m.call(0x5FD8E0, string(m, t)):#x}" for t in ("a", "Z", "7", "+", "`", "F1", "return", "space", "left", "elevenchars"))

CASES = [("layers", layers, [0]), ("mouse and keys", mouse, [0]), ("modal", modal, [0]), ("slider", slider, [0]), ("lines", lines, [0]), ("stretching", stretch, [0]), ("cells of a picture", frames, [0]), ("alpha", alpha, [0]), ("3D test", test3d, [0]),
         ("matrices", turned, [0]), ("loudness and pitch", loudness, [0]), ("au files", au, [0]), ("texts to numbers", texts, [0]), ("marks in texts", marks, [0]), ("names of keys", keys, [0])]
def run(job):
    i, arg = job
    try: return job, CASES[i][1](arg)
    except Exception as e: return job, "not run: " + str(e)[:160]

if __name__ == "__main__":
    with ProcessPoolExecutor(4) as pool:
        for (i, arg), text in pool.map(run, [(i, a) for i, c in enumerate(CASES) for a in c[2]]): print(f"{CASES[i][0]}: {text}")
