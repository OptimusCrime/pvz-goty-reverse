#!/usr/bin/env python3
"""The original draws a level: board, plants, zombies and texts of the emulated level (tools/world.py), filled by its own software drawing into a picture.
Pictures come from tools/scene_pictures.py (run once), names of variables from tools/pictures.py write. Results go to analysis/scenes/, never to the repository.

  python tools/scene.py <name> [...]      draws scenes by name; without a name: lists them
"""
import csv, pickle, re, struct, sys, time, zlib
import xml.etree.ElementTree as ET
from pathlib import Path
import scene_pictures
from pixel_rules import ADD_PICTURE, ADD_SURFACE, PICTURE, REMOVE_PICTURE, Files, Paper, archive
from framework_rules import told
from pak import entries
from world import World
ROOT = Path(__file__).resolve().parent.parent; OUT = ROOT / "analysis" / "scenes"; PIXELS, ROOM = 0x20000000, 0x18000000; FONTS, FONT_ROOM, KEPT, WHITE = 0x38000000, 0x4000000, ROOT / "analysis" / "scene_fonts.bin", 0x7AACA8
def png(path, w, h, bgra):
    rows = b"".join(b"\0" + bytes(v for x in range(w) for v in bgra[4 * (y * w + x):4 * (y * w + x) + 3][::-1]) for y in range(h))
    part = lambda k, d: struct.pack(">I", len(d)) + k + d + struct.pack(">I", zlib.crc32(k + d)); path.parent.mkdir(parents=True, exist_ok=True)
    path.write_bytes(b"\x89PNG\r\n\x1a\n" + part(b"IHDR", struct.pack(">IIBBBBB", w, h, 8, 2, 0, 0, 0)) + part(b"IDAT", zlib.compress(rows, 6)) + part(b"IEND", b""))
def resources():
    """Name to (kind, path, rows, cols, attributes)."""
    out = {}
    for group in ET.fromstring(next(iter(archive(lambda n, b: n.endswith("resources.xml")).values())).decode("latin1")).iter("Resources"):
        path = start = ""
        for e in group:
            if e.tag == "SetDefaults": path = e.get("path", path).rstrip("/") + "/" if e.get("path") else path; start = e.get("idprefix", start)
            else: out[start + e.get("id")] = e.tag, (e.get("path") if e.get("path")[0] == "!" else path + e.get("path")), int(e.get("rows", 1)), int(e.get("cols", 1)), e.attrib
    return out
COMPILED = {n.lower(): b for n, b, _ in entries() if n.lower().startswith("compiled\\")}; LIST = resources(); VARIABLE = {r["name"]: int(r["variable"], 16) for r in csv.DictReader((ROOT / "analysis" / "variables.csv").open(encoding="utf-8"))}

def put_text(x, to, text):
    s = text.encode("latin1"); n = len(s)
    if n < 16: x.write(to + 4, s + b"\0"); room = 15
    else: a = x.alloc(n + 1); x.write(a, s + b"\0"); x.put(to + 4, a); room = n
    x.put(to + 0x14, n, room); x.ret(to)

class Scene(World):
    def __init__(m, *a, **k):
        m.grids, m.pictures, m.absent, m.fonts, m.next, m.area, m.model = {}, {}, set(), {}, PIXELS, None, 0; super().__init__(*a, **k)
    def alloc(m, n):
        if m.area is None: return super().alloc(n)
        a = m.area; m.area += n + 0x1F & ~0xF; return a
    REAL = {0x44C830, 0x5A1300, 0x5A1320, 0x44C0E0, 0x45F410, 0x47B660}  # what World leaves out and pictures and fonts make possible: sizes of cells, buttons, letters of messages, loading animations
    def replace(m, a, f):
        if a not in m.REAL: super().replace(a, f)
    def call(m, address, *stack, **more):
        if address == 0x4499F0: m.start()  # the first call of World
        if address == 0x40B060: m.prepare()  # before the board is made
        if "limit" not in more: more.setdefault("seconds", 30)  # building an atlas takes long
        return super().call(address, *stack, **more)
    def start(m):
        """The start-up functions of the program's own variables: colours, lists, maps, tables (293 of them)."""
        m.failed = []; super().replace(0x6A2083, lambda x: x.ret(0))  # what to do at the end of the program: not wanted
        for i in range(293):
            at = m.u32(0x6D549C + 4 * i)
            try: super().call(at)
            except RuntimeError as e: m.failed.append((hex(at), str(e)[:90]))
    def prepare(m):
        """What World leaves out: sizes of pictures, pictures, fonts, texts with numbers."""
        m.u.mem_map(PIXELS, ROOM); card = m.alloc(0x100); m.put(m.app + 0x3A0, card); m.write(m.app + 0x11D, bytes(min(i, 255) for i in range(512)));
        for a in (ADD_PICTURE, REMOVE_PICTURE, ADD_SURFACE): m.replace(a, lambda x: x.ret(0, 4))
        m.call(0x51EE30, limit=0); m.model = m.alloc(0xA0); m.call(PICTURE, ecx=m.model); m.replace(0x5B04F0, m.bits); m.replace(0x607010, m.formatted)
        give = m.u32(0x6F19E0 + 0x10C); m.replace(give, m.give); m.files = Files(m, archive(lambda n, b: n.startswith("data\\") and n.endswith(".txt"))); m.replace(0x6065E0, lambda x: x.ret(x.arg(0)))
        m.put(m.app + 0x944, m.alloc(0x188)); super().call(0x477D20, edx=m.u32(m.app + 0x944))  # plants kept as pictures for packets
        for name, (kind, path, rows, cols, more) in LIST.items():
            if kind == "Image":
                if "alphagrid" in more: m.grids[path.lower().replace("/", "\\")] = path.lower().replace("/", "\\").rpartition("\\")[0] + "\\" + more["alphagrid"].lower()
                m.put(VARIABLE[name], m.picture(path, rows, cols))
        m.u.mem_map(FONTS, FONT_ROOM); m.all_fonts()
        def rand(x): x.dice = x.dice * 214013 + 2531011 & 0xFFFFFFFF; x.ret(x.dice >> 16 & 0x7FFF)
        def scan(x):
            want, n = x.read(x.arg(1), 8).split(b"\0")[0], re.match(rb"\s*[-+]?[\d.]+", x.read(x.arg(0), 32).split(b"\0")[0])
            if want not in (b"%f", b"%d"): raise RuntimeError(f"scans {want}")
            n and x.write(x.arg(2), struct.pack("<f", float(n[0])) if want == b"%f" else struct.pack("<i", int(float(n[0])))); x.ret(int(bool(n)))
        m.replace(0x6A0B5D, scan); m.dice = 1; m.replace(0x6A20EB, lambda x: (setattr(x, "dice", x.arg(0)), x.ret())); m.replace(0x6A20FD, rand)  # the C library's own, which wants a thread
        m.definitions(); return m
    def picture(m, path, rows=1, cols=1):
        """A picture of the framework's own kind; its pixels come when they are first asked for."""
        key = path.lower().replace("/", "\\")
        if key not in m.pictures:
            p = scene_pictures.place(key)
            if not p.exists(): m.absent.add(key); return 0
            with p.open("rb") as f: w, h, clear, half = struct.unpack("<IIBB", f.read(10))
            a = m.alloc(0xA0); m.write(a, m.read(m.model, 0xA0)); m.put(a + 0x24, w, h, rows, cols); clear, half = (1, 1) if key in m.grids else (clear, half); m.write(a + 0x50, bytes((1, clear, half))); m.pictures[key] = a
        return m.pictures[key]
    def bits(m, x):
        a = x.ecx; at = x.u32(a + 0x38)
        if not at:
            key = next((k for k, v in m.pictures.items() if v == a), None); n = 4 * x.u32(a + 0x24) * x.u32(a + 0x28); at = m.next; m.next += n + 32 & ~15
            if key:
                px = bytearray(scene_pictures.get(key)[4])
                if key in m.grids: px[3::4] = scene_pictures.get(m.grids[key])[4][0::4]  # another picture's blue is its alpha (0x60da20), here always one cell
                x.write(at, bytes(px))
            x.put(at + n, 0x4BEEFADE); x.put(a + 0x38, at)
        x.ret(at)
    def give(m, x):
        """The program's search for a picture by its path: a counted reference, 0 if there is none."""
        im = m.picture(told(x, x.arg(1))); s = x.alloc(8); x.put(s, im, 1000); x.put(x.arg(0), s if im else 0, 0); x.arg(3) and x.write(x.arg(3), b"\0"); x.ret(x.arg(0), 16)
    def font(m, path):
        from framework_rules import string
        key = path.lower().replace("/", "\\")
        if key not in m.fonts: a = m.fonts[key] = m.alloc(0x80); m.call(0x5A7AA0, m.app, string(m, key), ecx=a, limit=0)
        return m.fonts[key]
    def all_fonts(m):
        """All fonts of the list, read by the original once and then kept as one piece of memory at a fixed place."""
        want = {name: path.lower().replace("/", "\\") for name, (kind, path, *_) in LIST.items() if kind == "Font"}
        if KEPT.exists():
            app, size, block, m.fonts, more, texts = pickle.loads(zlib.decompress(KEPT.read_bytes()))
            if app == m.app: m.write(FONTS, block); m.pictures.update(more); m.write(m.app + 0x694, texts)
            else: m.fonts = {}
        if not m.fonts:
            m.area = FONTS; before = dict(m.pictures); m.pictures = {}; low = m.next; m.next = FONTS + FONT_ROOM // 2; [m.font(p) for p in dict.fromkeys(want.values())]; m.texts()
            size = m.next - FONTS; m.area, m.next = None, low; more, m.pictures = m.pictures, {**before, **m.pictures}; KEPT.write_bytes(zlib.compress(pickle.dumps((m.app, size, m.read(FONTS, size), m.fonts, more, m.read(m.app + 0x694, 0x20))), 1))
        for name, path in want.items(): m.put(VARIABLE[name], m.fonts[path])
    def texts(m):
        """The game's own list of texts, read by the original into its map."""
        end = m.alloc(0x60); m.put(end, end, end, end); m.write(end + 0x44, b"\1\1"); at = m.app + 0x694; m.put(at, end); m.put(at + 0x18, end, 0)
        m.call(0x527810, m.text(next(iter(archive(lambda n, b: n.endswith("lawnstrings.txt")).values())).replace(b"\r", b"").decode("latin1")), limit=0, seconds=0)
    def named(m, name):
        """A picture as animations name it: from the list, else by its letters in reanim\\ or images\\."""
        if name in LIST: return m.picture(*LIST[name][1:4])
        for cut, folder in ((13, "reanim\\"), (13, "images\\"), (6, "particles\\"), (6, "")):
            if scene_pictures.place(folder + name[cut:]).exists(): return m.picture(folder + name[cut:])
        m.absent.add(name); return 0
    def definitions(m):
        """The compiled animations, particles and trails are read by the original out of the archive, which is ours: open, close, seek, tell, read."""
        files = {}; vt, com, at, stub = m.alloc(0x40), m.alloc(8), m.alloc(8), m.alloc(0x100); m.put(com, vt); m.put(at, com); m.put(0x731C40, 1, at)
        def begin(x):
            name = x.read(x.arg(0), 260).split(b"\0")[0].decode("latin1").replace("/", "\\").lower(); h = x.alloc(16) if name in COMPILED else 0
            if h: files[h] = [COMPILED[name], 0]
            x.ret(h, 8)
        def seek(x): f = files[x.arg(0)]; f[1] = x.arg(1) + (0, f[1], len(f[0]))[x.arg(2)]; x.ret(0, 12)
        def read(x): f = files[x.arg(3)]; d = f[0][f[1]:f[1] + x.arg(1) * x.arg(2)]; x.write(x.arg(0), d); f[1] += len(d); x.ret(len(d) // max(1, x.arg(1)), 16)
        for slot, f in ((1, begin), (2, lambda x: x.ret(0, 4)), (3, seek), (4, lambda x: x.ret(files[x.arg(0)][1], 4)), (5, read)): m.put(vt + 4 * slot, stub + 16 * slot); m.replace(stub + 16 * slot, f)
        def by_name(x, find): n = told(x, x.esp + 8); x.put(x.arg(0), find(n) if n else 0); x.ret(1)
        m.replace(0x4481C0, lambda x: by_name(x, m.named)); m.replace(0x448550, lambda x: by_name(x, lambda n: m.font(LIST[n][1]) if n in LIST else 0)); m.call(0x524470); m.call(0x52A190)
    def formatted(m, x):
        """Text with numbers and texts put in, as the C library would."""
        put_text(x, x.arg(0), m.filled(x.arg(1), x.esp + 12))
    def filled(x, form, first):
        zero = lambda a: x.read(a, 400).split(b"\0")[0].decode("latin1"); at = [first]
        def one(h):
            if h[0] == "%%": return "%"
            if h[0][-1] in "fg": at[0] += 8; return h[0] % struct.unpack("<d", x.read(at[0] - 8, 8))
            v = x.u32(at[0]); at[0] += 4; return zero(v) if h[0][-1] == "s" else chr(v & 255) if h[0][-1] == "c" else h[0].replace("u", "d") % (v if h[0][-1] in "uxX" else v - (v >> 31 << 32))
        return re.sub(r"%[-0-9.]*[a-zA-Z%]", one, zero(form))
    def canvas(m, w=800, h=600, screen=True):
        """An empty picture and a drawing object on it: the screen without 3D (a surface of 32 bits, ours) or a plain picture in memory."""
        if screen:
            q = Paper.__new__(Paper); q.m, q.app = m, m.app; a, read = q.surface(w, h, [0] * (w * h), 32); m.seen = lambda: (w, h, struct.pack(f"<{w * h}I", *read()))
        else:
            a = m.alloc(0xA0); m.write(a, m.read(m.model, 0xA0)); m.put(a + 0x24, w, h); at = m.next; m.next += 4 * w * h + 32 & ~15; m.write(at, b"\0\0\0\xff" * (w * h)); m.put(at + 4 * w * h, 0x4BEEFADE); m.put(a + 0x38, at); m.write(a + 0x50, b"\1\0\0"); m.seen = lambda: (w, h, m.read(at, 4 * w * h))
        g = m.alloc(0x100); m.call(0x59E760, a, ecx=g); return g
    def draw(m, screen=True): m.call(0x41E590, m.canvas(screen=screen), ecx=m.board, seconds=30); return m.seen()
DRY = ((0, 0, 1), (0, 1, 0), (1, 1, 3), (0, 2, 5), (2, 2, 2), (1, 3, 7), (3, 4, 4), (0, 4, 22), (4, 1, 17), (5, 2, 9), (6, 0, 6), (2, 0, 8), (2, 3, 12), (3, 3, 30))
class Log:
    """What is drawn, in order: (how, name of the picture or text, x, y) as the drawing functions of the framework and the triangles get it."""
    PLAIN = {0x59F180: 1, 0x59F2C0: 1, 0x59F560: 1, 0x59F790: 1, 0x59F900: 1, 0x59F9A0: 1, 0x59F850: 1}
    def __init__(self, m):
        from unicorn import UC_HOOK_CODE
        self.m, self.list, self.names = m, [], {}; self.who = {v: k for k, v in m.pictures.items()}
        self.hooks = [m.u.hook_add(UC_HOOK_CODE, lambda u, at, s, d: self.add(at), begin=a, end=a) for a in (0x59F180, 0x59F2C0, 0x59F560, 0x59F6C0, 0x59F790, 0x59F850, 0x59F900, 0x59F9A0, 0x59EB80, 0x44A9C0, 0x5A0A50)]; m.u.ctl_flush_tb()
    def add(self, at): m = self.m; self.list.append((at, [m.u32(m.esp + 4 * i) for i in range(8)], m.eax, m.ecx))
    def stop(self): [self.m.u.hook_del(h) for h in self.hooks]
def lawn(m, plants, zombies, steps=300):
    for c, r, k in plants:
        m.add_plant(c, r, k)
    for r, k in zombies: m.add_zombie(k, r)
    m.step(steps); return m
def level(n, plants=DRY, zombies=((0, 0), (1, 2), (2, 4), (3, 3), (4, 6)), steps=300):
    def make(): m = Scene(level=n); m.begin(); return lawn(m, plants, zombies, steps)
    return make
def mode(n, steps=300, plants=(), zombies=()):
    def make(): m = Scene(level=12, mode=n); m.begin(); return lawn(m, plants, zombies, steps)
    return make
WET = tuple((c, r, 16) for r in (2, 3) for c in range(4)) + ((0, 2, 0), (1, 2, 1), (4, 2, 24), (5, 3, 19), (0, 0, 1), (1, 1, 5), (2, 4, 10), (3, 5, 23))
ROOF = tuple((c, r, 33) for r in range(5) for c in range(4)) + ((0, 0, 32), (1, 1, 34), (0, 2, 39), (2, 3, 1), (3, 4, 30))
def zoo(kinds, level, steps=60, extra=0):
    """One zombie of each kind, spread over the lawn."""
    def make():
        m = Scene(level=level); m.begin()
        for i, k in enumerate(kinds):
            z = m.add_zombie(k, i % 5); x = 140 + 170 * (i // 5) + 60 * (i % 2); m.put(z + 8, x); m.put(z + 0x2C, float(x))
        m.step(steps); return m
    return make
def beds(kinds, level):
    def make(): m = Scene(level=level); m.begin(); [m.add_plant(i % 9, i // 9, k) for i, k in enumerate(kinds)]; m.step(40); return m
    return make
def effects(kinds, steps, level=13):
    """One system of particles of each kind, spread over the lawn."""
    def make():
        m = Scene(level=level); m.begin()
        for i, k in enumerate(kinds): m.call(0x4594B0, 100.0 + 110 * (i % 7), 150.0 + 100 * (i // 7), ecx=400000, eax=k, edx=m.app)
        m.step(steps); return m
    return make
SCENES = {**{f"effects{i // 28}": effects(range(i, min(106, i + 28)), 25) for i in range(0, 106, 28)}, "zoo1": zoo(range(0, 20), 13), "zoo2": zoo((*range(20, 25), *range(26, 33)), 13), "beds1": beds(range(0, 45), 6), "beds2": beds((45, 46, 47, 16, 24, 19), 6), "day": level(6), "first": level(1, ((0, 2, 0),), ((2, 0),)), "bowling": level(5, ()), "belt": level(10, ()), "night": level(13), "graves": level(17, zombies=((0, 7), (1, 8), (2, 5), (3, 1), (4, 0))),
    "pool": level(23, WET, ((0, 0), (2, 11), (3, 0), (4, 12), (5, 13))), "fog": level(33, WET, ((0, 15), (2, 14), (1, 16), (4, 17), (5, 18))), "storm": level(40, ()), "roof": level(43, ROOF, ((0, 20), (1, 21), (2, 22), (3, 2), (4, 23))), "boss": level(50, ROOF, (), 900),
    **{f"mode{n}": mode(n) for n in (*range(16, 36), 43, 50, 51, 55, 60, 61, 65, 70)}}
class Waiting(Exception):
    """A dialog waits for an answer nobody planned."""
class Screens(Scene):
    """A program with a real widget manager, so that the original can show its other screens."""
    def widgets(m):
        rect = lambda *v: (lambda a: (m.put(a, *v), a)[1])(m.alloc(16)); m.mgr = m.alloc(0x300); m.call(0x54E2C0, m.app, ecx=m.mgr); m.call(0x54EF60, rect(0, 0, 800, 600), rect(0, 0, 800, 600), ecx=m.mgr); m.put(m.app + 0x320, m.mgr); m.put(m.app + 0xC0, 800, 600)
        for a, pop in ((0x4618F0, 0), (0x461020, 4), (0x461810, 0), (0x460E10, 0)): m.replace(a, lambda x, p=pop: x.ret(0, p))  # music
        m.write(0x5DDF20, b"\xDD\x44\x24\x08\xC2\x0C\0"); m.write(0x5DDE30, b"\x0F\xB6\x44\x24\x08\xC2\x08\0"); m.replace(0x5DBFE0, lambda x: x.ret()); m.clock = 0  # settings: the caller's own default; time: goes on with the updates
        def ticks(x): x.write(x.arg(0), struct.pack("<Q", x.clock)); x.ret(1, 4)
        def rate(x): x.write(x.arg(0), struct.pack("<Q", 1000)); x.ret(1, 4)
        m.import_(0x6D5088, ticks); m.import_(0x6D5084, rate); m.u.ctl_flush_tb()
        for a, pop in ((0x460D20, 0), (0x460EE0, 16), (0x460B20, 0)): m.replace(a, lambda x, p=pop: x.ret(0, p))  # tunes of the credits, reloading
        def printed(x): t = m.filled(x.arg(1), x.esp + 12).encode("latin1"); x.write(x.arg(0), t + b"\0"); x.ret(len(t))
        m.replace(0x6A154C, printed); m.import_(0x6D548C, lambda x: x.ret(0)); m.erased = []; m.files = {}  # no cloud; files of players only in here
        name = lambda x, a: x.read(a + 4 if x.u32(a + 0x18) < 16 else x.u32(a + 4), 300).split(b"\0")[0].decode("latin1")
        m.replace(0x5D3EC0, lambda x: x.ret(int(name(x, x.arg(0)) in m.files), 4)); m.replace(0x5D3FC0, lambda x: (m.erased.append(name(x, x.arg(0))), m.files.pop(name(x, x.arg(0)), 0), x.ret(1, 4))); m.replace(0x40C2C0, lambda x: x.ret(0))
        m.replace(0x606380, lambda x: put_text(x, x.arg(0), f"{x.i32(x.esp + 8):,}"))  # a number with commas, else by the C++ library's own rules for a country
        n = m.alloc(16); m.call(0x61BF70, n, n + 4, ecx=m.app + 0x324); m.call(0x61BA00, ecx=m.app + 0x344)  # open dialogs by number, and in order
        m.import_(0x6D508C, lambda x: x.ret(x.clock));
        jump = lambda at, to: b"\xe9" + struct.pack("<i", to - at - 5); m.write(0X63BE00, b"\x8b\x89\x20\3\0\0" + jump(0X63BE06, 0x54F640))  # one round of the widgets, without the window
        m.frame = m.alloc(16); m.write(m.frame, b"\xb9" + struct.pack("<I", m.app) + jump(m.frame + 5, 0x4577A0))  # the program's own update
        m.put(m.app + 4, 0x6F1B90)  # the program as listener of its dialogs
        m.replace(0x5D5660, lambda x: x.ret(0))  # drawing to the window: ours is drawn when asked for
        m.plan = []; m.paper = m.canvas(); m.turn = r = m.alloc(0x80); hook, code = m.alloc(0x10), m.alloc(0x40); p = lambda v: struct.pack("<I", v & 0xFFFFFFFF)
        body = b"\x56\xe8" + p(hook - code - 6) + b"\x8b\x35" + p(r + 8) + b"\x85\xf6\x74\x0a\xff\x34\xb5" + p(r + 8) + b"\x4e\xeb\xf2\x8b\x0d" + p(r + 4) + b"\xff\x15" + p(r) + b"\x5e\xb8\1\0\0\0\xc2\4\0"
        m.write(code, body); m.write(0x5DD270, b"\xe9" + p(code - 0x5DD275)); m.replace(hook, lambda x: (m.next_turn(), x.ret())); m.u.ctl_flush_tb()
        return m
    def next_turn(m):
        """One round of the loop a dialog waits in (0x5dd270): the next step of the plan. Without a plan nobody answers: Waiting."""
        if not m.plan: raise Waiting()
        do = m.plan.pop(0); m.clock += 10; do[0] == 0x54F1E0 and m.dirty(); m.put(m.turn, do[0], m.mgr, len(do) - 1, *do[1:])
    def pressed(m, x, y, after=30): return [(0x54FB90, x, y), (m.frame,), (0x54F9D0, x, y, 1), (m.frame,), (0x54F8C0, x, y, 1), (m.frame,), (0x54F1E0,), *[(m.frame,)] * after]  # one picture, for what waits for the first
    def click(m, *places, after=30):
        """The mouse of the player: move, button down, button up, some updates. A dialog that waits for its answer gets the clicks that are left."""
        m.plan = [d for x, y in places for d in m.pressed(x, y, after)]
        return m.follow()
    def follow(m):
        while m.plan: do = m.plan.pop(0); m.clock += 10; do[0] == 0x54F1E0 and m.dirty(); m.call(do[0], *do[1:], ecx=m.mgr, seconds=20)
        return m
    def go(m, updates):
        for _ in range(updates): m.clock += 10; m.call(m.frame, seconds=20)
        return m
    def players(m, *names):
        """A list of players made by the original's own functions; the saved files are left out."""
        book, s = m.alloc(0x40), m.alloc(0x20); m.replace(0x470860, lambda x: x.ret()); m.call(0x471BF0, book); m.put(m.app + 0x948, book); m.u.ctl_flush_tb()
        for i, n in enumerate(names): put_text(m, s, n); entry = m.call(0x473300, s, ecx=book + 4); put_text(m, entry, n); m.put(entry + 0x20, i + 1)
        put_text(m, m.user, names[0]); m.put(m.user + 0x20, 1)  # the first one plays
        return book
    def draw(m, screen=True):
        """As the program does it: every widget of the manager that is marked, onto its picture."""
        g = m.canvas(screen=screen); m.dirty(g); m.call(0x54F1E0, ecx=m.mgr); return m.seen()
    def dirty(m, g=None):
        m.put(m.mgr + 0x70, m.u32((g or m.paper) + 4)); head = m.u32(m.mgr + 4 + 0x14); at = m.u32(head)
        while at != head: m.write(m.u32(at + 8) + 0x3C, b"\1"); at = m.u32(at)
def shown(address, *stack, level=30, before=None, updates=0, **regs):
    def make():
        m = Screens(level=level).widgets(); before and before(m); m.call(address, *stack, **{k: m.app if v == "app" else v for k, v in regs.items()}); return m.go(updates)
    return make
def street(level, steps, mode=0, picture=True):
    """The board with its introduction as the program runs it: plant choice shown, everything updated by the widget manager."""
    def make():
        m = Screens(level=level, mode=mode).widgets(); m.put(m.app + 0x868, m.board); m.put(m.app + 0x91C, 2); vt = lambda slot: m.u32(m.u32(m.mgr) + slot)
        m.call(m.u32(m.u32(m.board) + 0xA0), 0, 0, 800, 600, ecx=m.board); m.call(vt(0xC), m.board, ecx=m.mgr); m.call(0x454B00, esi=m.app); m.call(0x43EE90, m.u32(m.board + 0x174)); m.put(m.app + 0x970, -1); picture and m.draw()  # nobody talks; the clock waits for the first picture
        return m.go(steps)
    return make
def rich(m): m.put(m.user + 0x54, 5000, 1)  # money in tens, adventures finished
SCENES.update({"almanac": shown(0x454EC0, ebx=-1, edi="app", before=rich, updates=150), "almanac plant": shown(0x454EC0, ebx=3, edi="app", before=rich, updates=150), "shop": shown(0x454A80, edi="app", before=rich, updates=150), "award": shown(0x454760, 0, 0, esi="app", before=rich, updates=150), "modes": shown(0x454970, 0, esi="app", before=rich, updates=150), "puzzles": shown(0x454970, 2, esi="app", before=rich, updates=150), **{f"street{n}": street(9, n) for n in (100, 250, 380, 430)}, "street sods": street(2, 720), "street graves": street(11, 800), "street fog": street(31, 420), "street pool": street(28, 380), "street roof": street(48, 380)})
ALL = dict(ecx="app", esi="app", edi="app", eax="app", ebx="app")
def three(m): rich(m); m.players("Ann", "Bob", "Cid")
def after(start, then, updates):
    """A screen, then something done to it, then more updates."""
    def make(): m = start(); then(m); return m.go(updates)
    return make
def film(scene, updates):
    """The credits, begun at one of their scenes; the first update comes after the first picture and loads everything."""
    def then(m): m.draw(); m.go(2); scene and m.call(0x43BDF0, 0, eax=m.u32(m.app + 0x87C), edi=scene, seconds=20)
    return after(shown(0x454870, before=rich, **ALL), then, updates)
def title(updates):
    """The title; the loading thread is not started."""
    def make():
        m = Screens(level=1).widgets(); t = m.alloc(0xE0); m.call(0x49C1F0, t, m.app); m.put(m.app + 0x86C, t); m.call(m.u32(m.u32(t) + 0xA0), 0, 0, 800, 600, ecx=t); m.call(m.u32(m.u32(m.mgr) + 0xC), t, ecx=m.mgr); m.draw(); m.put(t + 0xD8, 0x0100); return m.go(updates)  # the pictures of the bar are there
    return make
def maker(m): m.call(0x451A90, esi=m.u32(m.app + 0x870))
SCENES.update({"menu": shown(0x454630, before=rich, updates=250, **ALL), "options": shown(0x454E10, 1, before=rich, updates=5, **ALL), "terms": shown(0x454F70, before=rich, updates=5, **ALL),
               "players": shown(0x4558F0, before=three, updates=5, **ALL), "new player": shown(0x455A80, before=rich, updates=5, **ALL), "go on": shown(0x455040, before=rich, updates=5, **ALL),
               "film0": film(0, 1700), "film1": film(1, 400), "film2": film(2, 400), "film3": film(3, 500), "maker": after(shown(0x454630, before=rich, updates=250, **ALL), maker, 120), "title": title(100), "title bar": title(330)})
def draw(name):
    try:
        t = time.time(); m = SCENES[name](); w, h, px = m.draw(); png(OUT / f"{name}.png", w, h, px)
        return name, w, h, px, f"{time.time() - t:.1f} s, {m.next - PIXELS >> 20} MB of pixels, absent {sorted(m.absent)[:4]}"
    except Exception as e: return name, 0, 0, b"", f"stopped: {type(e).__name__} {str(e)[:260]}"
def sheet(path, got, across=3):
    """Pictures at half size side by side."""
    got = [g for g in got if g[1]]; W, H = 400 * across, 300 * -(-len(got) // across); out = bytearray(4 * W * H)
    for i, (_, w, h, px, _) in enumerate(got):
        for y in range(300): row = memoryview(px[8 * y * w:8 * y * w + 4 * w]).cast("I")[::2].tobytes(); at = 4 * ((i // across * 300 + y) * W + i % across * 400); out[at:at + 1600] = row
    png(path, W, H, bytes(out))
if __name__ == "__main__":
    from concurrent.futures import ProcessPoolExecutor
    names = list(SCENES) if sys.argv[1:] == ["all"] else sys.argv[1:]
    if not names: print(*SCENES)
    with ProcessPoolExecutor(10) as pool: got = list(pool.map(draw, names))
    for g in got: print(f"{g[0]}: {g[4]}")
    for i in range(0, len(got), 9): sheet(OUT / f"sheet{i // 9 + 1}.png", got[i:i + 9])
