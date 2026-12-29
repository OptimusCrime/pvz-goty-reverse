#!/usr/bin/env python3
"""The program's clock run in the emulator against a clock of our own (each picture and each update takes the time we say), and other parts of its life that
had only been read. One line per claim: note and claim in our own words | what was measured | agrees / DIFFERS / read again.

  python tools/ways_app.py [part of a check's name ...]
"""
import struct, sys
from concurrent.futures import ProcessPoolExecutor
from emulate import IMPORTS
from framework_rules import machine, string, told
CLAIMS = []
def claim(note, text, again=False): return lambda f: CLAIMS.append((note, text, f, again)) or f
def slot(name): return next(a for a, n in IMPORTS.items() if n == name)
def f64(m, a): return struct.unpack("<d", m.read(a, 8))[0]
def d64(m, a, v): m.write(a, struct.pack("<d", v))

def cstring(m, a): return m.read(a, 300).split(b"\0")[0].decode("latin1")

class Clock:
    """The loop's object with a table of its own functions; time only passes in pictures, updates and waiting."""
    def __init__(self, picture=0, update=0, vsync=0, refresh=60, speed=1.0, step=10):
        self.now, self.updates, self.pictures, self.waits, self.log = 1000.0, 0, 0, 0, []; m = self.m = machine(); a = self.a = m.alloc(0x700); t = m.alloc(0x200); m.put(a, t); self.picture = picture
        m.put(a + 0x4B4, step); d64(m, a + 0x4F0, speed); m.put(a + 0x4E8, 3); m.put(a + 0x650, refresh); m.write(a + 0x654, bytes([vsync])); m.write(a + 0x56B, b"\1")
        base = 0x0EFF0800
        for i in range(128): m.put(t + 4 * i, base + 16 * i)
        def slot9(x): self.updates += 1; self.now += update; self.log.append("u"); x.ret(1)
        def draw(x):
            self.pictures += 1; self.now += self.picture; self.log.append("P")
            if vsync and not x.read(a + 0x655, 1)[0]: self.now = (int(self.now * refresh / 1000 + 1e-6) + 1) * 1000 / refresh
            x.write(a + 0x4B9, b"\0\0"); x.ret(0)
        m.replace(base + 16 * 9, slot9); m.replace(base + 16 * 10, lambda x: x.ret(0, 4)); m.replace(base + 16 * 0x5B, draw); m.replace(0x5DC7F0, lambda x: x.ret(0)); m.replace(0x5D8AA0, lambda x: x.ret(0))
        m.put(t + 4 * 7, 0x5DCA10); m.import_(slot("PeekMessageA"), lambda x: x.ret(0, 20)); m.replace(0x5D9E70, lambda x: x.ret(0, 4))
        def sleep(x): self.waits += 1; self.now += max(1, x.arg(0)); x.ret(0, 4)
        m.import_(slot("Sleep"), sleep)
        for n in ("timeGetTime", "GetTickCount"): m.import_(slot(n), lambda x: x.ret(int(self.now)))
    def pass_(self): return self.m.call(0x5DD270, 0, ecx=self.a) & 255
    def go(self, ms):
        end = self.now + ms; before = self.updates, self.pictures; n = 0
        while self.now < end:
            at = self.now; self.pass_(); self.now += .02; n = n + 1 if self.now < at + .03 else 0
            if n > 2000: raise RuntimeError(f"time stands still: state {self.m.i32(self.a + 0x4E8)}, {self.updates} updates, {self.pictures} pictures")
        return self.updates - before[0], self.pictures - before[1]

@claim("app_life.md Main loop", "100 updates a second and at most one picture for each; when pictures are late nine updates at most before the next, so the game itself gets slower only when a picture takes more than 90 ms", True)
def clock():
    out = {}
    for ms in (0, 5, 25, 60, 89, 100, 200): c = Clock(ms); c.go(500); out[ms] = c.go(2000)
    return f"(updates, pictures) in two seconds by the ms a picture takes {out}", all(abs(out[ms][0] - 200) <= 9 for ms in (0, 5, 25, 60, 89)) and out[100] == (180, 20) and out[200] == (90, 10) and out[0][1] == out[5][1] == out[0][0]
@claim("app_life.md Main loop", "while loading (0x56b clear) no such limit: updates go first")
def loading():
    out = {}
    for done in (1, 0): c = Clock(100); c.m.write(c.a + 0x56B, bytes([done])); c.go(500); out[done] = c.go(2000)
    return f"pictures of 100 ms, (updates, pictures) in two seconds by the flag {out}", out[1] == (180, 20) and out[0][0] >= 195
@claim("app_life.md Main loop", "a long halt counts for 200 ms: twenty updates are made up, no more; after 0x5cd4c0 none")
def halt():
    out = {}
    for name, ms, forget in (("100 ms", 100, 0), ("5 s", 5000, 0), ("5 s, account cleared", 5000, 1)):
        c = Clock(0); c.go(300); c.now += ms
        if forget: c.m.call(0x5CD4C0, 0, ecx=c.a)
        out[name] = c.go(100)[0]
    return f"updates in the 100 ms after a halt {out}, ten without one", [abs(v - w) <= 1 for v, w in zip(out.values(), (20, 30, 10))] == [True] * 3
@claim("app_life.md Main loop", "counting by refresh of the screen (0x654, never set): one update at least for each picture, what is missed is not made up", True)
def refresh():
    out = {}
    for hz, ms in ((60, 0), (100, 0), (60, 40)): c = Clock(ms, vsync=1, refresh=hz); c.go(500); out[hz, ms] = c.go(2000)
    return f"(updates, pictures) in two seconds by (refresh, ms a picture takes) {out}", abs(out[60, 0][0] - 200) <= 2 and abs(out[100, 0][0] - 200) <= 2 and out[60, 40][0] < 80

def folder(m, names):
    """A folder of files answered through the program's own searches; what gets deleted is returned."""
    gone, left = [], []
    def give(x, data): x.write(data + 0x2C, left.pop(0).encode() + b"\0")
    def first(x):
        left[:] = [n for n in names if n not in gone]
        if not left: return x.ret(0xFFFFFFFF, 8)
        give(x, x.arg(1)); x.ret(0x77, 8)
    def following(x):
        if not left: return x.ret(0, 8)
        give(x, x.arg(1)); x.ret(1, 8)
    def scan(x):  # sscanf with one number in the pattern
        import re; pattern = re.escape(cstring(x, x.arg(1)).split("%d")[0]); hit = re.match(pattern + r"\s*([+-]?\d+)", cstring(x, x.arg(0)))
        if hit: x.put(x.arg(2), int(hit[1]))
        x.ret(1 if hit else 0)
    m.replace(0x607010, lambda x: (x.write(x.arg(0), x.read(string(x, cstring(x, x.arg(1)).replace("%d", str(x.arg(2)))), 0x1C)), x.ret(x.arg(0)))[1])
    m.replace(0x6A0B5D, scan); m.import_(0x6D5114, first); m.import_(0x6D5124, following); m.import_(0x6D5120, lambda x: x.ret(1, 4))
    m.import_(0x6D5134, lambda x: gone.append(cstring(x, x.arg(0)).split("\\")[-1]) or x.ret(1, 4)); return gone
@claim("app_life.md Command line", "parts are separated by blanks outside quotation marks and by a closing mark; after = comes the value", True)
def split():
    out = {}
    for text in ("-a", "-a -b", "-a=1 -b=two", '-a="x y" -b', '"-a b"', '-a="x"-b', "-a=1=2", "  -a   -b "):
        m = machine(); a, t, got = m.alloc(0x700), m.alloc(0x200), []; m.put(a, t); m.put(t + 0xB4, 0x0EFF0800)
        m.replace(0x0EFF0800, lambda x: got.append((told(x, x.arg(0)), told(x, x.arg(1)))) or x.ret(0, 8)); m.call(0x5DE470, string(m, text), ecx=a); out[text] = got
    want = {"-a": [("-a", "")], "-a -b": [("-a", ""), ("-b", "")], "-a=1 -b=two": [("-a", "1"), ("-b", "two")], '-a="x y" -b': [("-a", "x y"), ("-b", "")], '"-a b"': [("-a b", "")], '-a="x"-b': [("-a", "x"), ("-b", "")],
            "-a=1=2": [("-a", "12")], "  -a   -b ": [("-a", ""), ("-b", "")]}
    return f"option and value handed on {out}", out == want
@claim("app_life.md Command line", "recordings: -recnum takes the next number and deletes only the lowest file when as many as asked (5 if none) are there; -playnum counts back from the newest, 1 the newest itself; what comes last of -play and -record holds")
def demos():
    out = {}
    name = cstring(machine(), 0x702F44)
    for option, value, files in (("-recnum", "", [3, 4, 5]), ("-recnum", "", [3, 4, 5, 6, 7]), ("-recnum", "2", [1, 2, 3, 4, 5, 6]), ("-recnum", "3", []), ("-playnum", "", [3, 4, 5]), ("-playnum", "1", [3, 4, 5]), ("-playnum", "3", [3, 4, 5]), ("-play", "", []), ("-record", "", []), ("-demofile", "x.dmo", []), ("-demofile", "c:\\x.dmo", [])):
        m = machine(); a = m.alloc(0x800); m.put(a, m.alloc(0x200))
        for k in (0x584, 0x5A0): m.write(a + k, m.read(string(m, name if k == 0x584 else ""), 0x1C))
        gone = folder(m, [f"{name}{n}.dmo" for n in files]); m.replace(0x605490, lambda x: (x.write(x.arg(0), x.read(string(x, "here/"), 0x1C)), x.ret(x.arg(0)))[1])
        m.call(0x5DE990, string(m, option), string(m, value), ecx=a); out[option, value, tuple(files)] = told(m, a + 0x5A0), m.read(a + 0x580, 2).hex(), gone
    return f"file, marks for record and play, deleted, by option, value and numbers there {out}", [(v[0].replace(name, "N"), v[1], [g.replace(name, "N") for g in v[2]]) for v in out.values()] == [("here/N6.dmo", "0100", []), ("here/N8.dmo", "0100", ["N3.dmo"]), ("here/N7.dmo", "0100", ["N1.dmo"]), ("here/N1.dmo", "0100", []),
        ("N5.dmo", "0001", []), ("N5.dmo", "0001", []), ("N3.dmo", "0001", []), ("", "0001", []), ("", "0100", []), ("here/x.dmo", "0000", []), ("c:\\x.dmo", "0000", [])]
@claim("app_life.md Command line", "-screensaver, -changedir and -crash: a mark, the folder, a write to address 0; anything else a message and the end")
def others():
    out = {}
    for option in ("-screensaver", "-changedir", "-crash", "-tod", "-PLAY"):
        m = machine(); a, t = m.alloc(0x800), m.alloc(0x200); m.put(a, t); m.put(t + 0x80, 0x0EFF0800); seen = []; m.replace(0x0EFF0800, lambda x: seen.append(told(x, x.arg(0)).endswith(option)) or x.ret(0, 4)); m.replace(0x5D4700, lambda x: seen.append("end") or x.ret(0, 4))
        m.replace(0x5DDFB0, lambda x: (x.write(x.arg(0), x.read(string(x, "said: "), 0x1C)), x.ret(x.arg(0), 12))[1]); m.write(a + 0x98, m.read(string(m, ""), 0x1C)); fault = []
        from unicorn import UC_HOOK_MEM_WRITE; m.u.hook_add(UC_HOOK_MEM_WRITE, lambda u, k, address, size, value, d: size == 1 and fault.append(value), None, 0, 0)
        m.call(0x5DE990, string(m, option), string(m, "sub"), ecx=a)
        out[option] = m.read(a + 0x37C, 1)[0], told(m, a + 0x98), seen, fault
    return f"mark, folder, message names the option and end, written to address 0 {out}", out["-screensaver"] == (1, "", [], []) and out["-changedir"] == (0, "sub", [], []) and out["-crash"][3] == [0x21] and out["-tod"][2] == [True, "end"]

@claim("app_life.md Players", "no list in the cloud but files: a list is built from them, each named by its number")
def recovered():
    from ways_texts import players, listed, add
    m, u = players(()); app = m.u32(0x731CDC); m.put(app, m.alloc(0x200)); store, t = m.alloc(8), m.alloc(0x40); m.put(store, t); files = ["user7.dat", "game7_1.dat", "user12.dat", "options.dat"]; at, kept, names = 0x0EFF0800, [], []
    for k, act in ((0xC, lambda x: x.ret(int(cstring(x, x.arg(0)) in files), 4)), (0x10, lambda x: x.ret(len(files))), (0x14, lambda x: x.ret(m.text(files[x.arg(0)]), 8)), (0x18, lambda x: x.ret(1, 8))): m.put(t + k, at + 16 * k); m.replace(at + 16 * k, act)
    m.import_(0x6D548C, lambda x: x.ret(store)); m.replace(0x470120, lambda x: names.append(told(x, x.ecx)) or x.ret(1, 4)); m.replace(0x498620, lambda x: x.ret(0, 4)); m.replace(0x5D3760, lambda x: x.ret(0)); m.replace(0x606B20, lambda x: x.ret(0))
    m.replace(0x607010, lambda x: (x.write(x.arg(0), x.read(string(x, cstring(x, x.arg(1)).replace("%d", str(x.arg(2)))), 0x1C)), x.ret(x.arg(0)))[1])
    def save(x): kept.append((listed(x, x.arg(0)), x.u32(x.arg(0) + 0x24), x.u32(x.arg(0) + 0x28))); x.ret(0, 4)
    m.replace(0x4726B0, save); m.call(0x472260, 0, ecx=u, limit=50_000_000); return f"list written, with its counters {kept}, loaded {names}", kept == [([("Recovered 12", 12, 12), ("Recovered 7", 7, 7)], 1, 1)] and names == ["user7.dat", "user12.dat"]

@claim("app_life.md Loading", "animations ahead: ten fixed, then plants, then zombies in order of their types; a click on the title, the end of the program or a closed window ends it after the animation in hand; the count goes up to the planned sum in any case but the last two")
def ahead():
    from world import World
    out = {}
    for name, level, stop in (("new", 1, None), ("level 10", 10, None), ("click before", 10, ("click", 0)), ("click", 10, ("click", 3)), ("closed", 10, (0x954, 3)), ("ended", 10, (0x365, 3)), ("click at a zombie", 10, ("click", 16))):
        m = machine(); app, title, p = m.alloc(0x1000), m.alloc(0x200), m.alloc(0x7000); m.put(app + 0x86C, title); m.put(app + 0x94C, p); m.put(p + 0x50, level); m.put(app + 0x57C, 1000); got = []
        def one(kind, reg):
            def act(x):
                got.append((kind, getattr(x, reg) if reg != "arg" else x.arg(0)))
                if stop and stop[1] and sum(k != "f" for k, _ in got) == stop[1]: x.write((title + 0xC0) if stop[0] == "click" else app + stop[0], b"\1")
                x.ret(0)
            return act
        if stop and stop[1] == 0: m.write(title + 0xC0, b"\1")
        m.replace(0x47B660, one("f", "arg")); m.replace(0x46E750, one("p", "esi")); m.replace(0x54B540, one("z", "eax")); m.call(0x45AFE0, ebx=app)
        out[name] = "".join(k for k, _ in got), [n for k, n in got if k == "z"], (m.i32(app + 0x57C) - 1000) / 68
    full = len(out["level 10"][0]); f = "f" * 10
    good = out["click before"] == ("", [], full) and [out[k][0] for k in ("click", "closed", "ended")] == [f + "ppp"] * 3 and [out[k][2] for k in ("click", "closed", "ended")] == [full, 13, 13] and out["click at a zombie"][2] == full
    return f"kinds in order, zombies, units of 68 counted {out}", good

def run(i):
    try: text, good = CLAIMS[i][2](); return text, ("read again" if CLAIMS[i][3] else "agrees") if good else "DIFFERS"
    except Exception as e: import traceback; return f"not run: {type(e).__name__} {str(e)[:200]} at line {traceback.extract_tb(e.__traceback__)[1].lineno}", "?"
if __name__ == "__main__":
    wanted = [i for i, c in enumerate(CLAIMS) if not sys.argv[1:] or any(a in c[2].__name__ for a in sys.argv[1:])]
    with ProcessPoolExecutor(6) as pool: done = list(pool.map(run, wanted))
    for i, (got, verdict) in zip(wanted, done): print(f"{CLAIMS[i][0]}: {CLAIMS[i][1]} | {got} | {verdict}")
    print(f"{len(wanted)} claims, " + ", ".join(f"{sum(v == w for _, v in done)} {t}" for w, t in (("agrees", "agree"), ("read again", "read again"), ("DIFFERS", "differ"))))
