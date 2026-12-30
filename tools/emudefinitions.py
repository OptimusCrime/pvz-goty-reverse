#!/usr/bin/env python3
"""For tools/emutest.py: definitions and the resource list (game/definition_*, game/resource_*).

Files are made up here from the original's own tables of fields (what lies where in a record), so that every kind of record and every way of being wrong comes along; none is the game's.
Archive, zlib, the resource manager and the windows of the system are stand-ins that note who was called with what; also every block of memory taken and given back is noted.
"""
import random, struct, zlib
from emulate import DELETE, FREE, NEW
from survey import IMG, offset, u32
PREFIXES = ("game/definition_", "game/resource_")
LONG = ("Particle_LoadAll", "Resources_LoadGroupByName", "Resources_Load_LoadingImages", "Resources_Load_LoadingSounds", "Resources_Load_Zombatar", "Reanim_PrepareTable")
PARTICLES, TRAIL, ANIMATION = 0x725964, 0x723A24, 0x72687C
WHOLE, FLOAT, TEXT, CHOICE, LIST, CURVE, FLAGS, PICTURE, FONT = 1, 2, 3, 4, 6, 7, 8, 9, 10
NOT_SET = -10000.0
f32 = lambda v: struct.unpack("<I", struct.pack("<f", v))[0]
number = lambda b: int.from_bytes(b, "little")
def letters(p): o = offset(p); return IMG[o:IMG.index(b"\0", o)]

def fields(layout):
    """[(place, type, what belongs to it)] of a kind of record."""
    out, at = [], u32(layout)
    while letters(u32(at)): out.append((u32(at + 4), u32(at + 8), u32(at + 12))); at += 16
    return out
def checksum(layout):
    seen = set(); crc = lambda s, b: zlib.crc32(b, s); word = lambda v: struct.pack("<I", v)
    def table(s, t):
        while u32(t + 4): s = crc(crc(s, letters(u32(t + 4))), word(u32(t))); t += 8
        return s
    def kind(s, l):
        if l in seen: return s
        seen.add(l); s = crc(s, word(u32(l + 4)))
        for at, type_, more in fields(l):
            s = crc(crc(s, word(type_)), word(at)); s = table(s, more) if type_ in (CHOICE, FLAGS) else kind(s, more) if type_ == LIST else s
        return s
    return kind(1, layout)
def layouts():
    """Every kind of record there is."""
    out, todo = [], [PARTICLES, TRAIL, ANIMATION]
    while todo:
        l = todo.pop(0)
        if l not in out: out.append(l); todo += [m for _, t, m in fields(l) if t == LIST]
    return out
WORDS = (b"", b"", b"a", b"some picture", b"exactly fifteen", b"just sixteen now", b"a name of more letters than fit inside")

def made(layout, rng, most=3, plain=False):
    """(the record as it lies in the file, what follows for its fields)."""
    size = u32(layout + 4); head, tail = bytearray(rng.randbytes(size)), b""
    for at, kind, more in fields(layout):
        put = lambda v, n=0: head.__setitem__(slice(at + n, at + n + 4), struct.pack("<I", v & 0xFFFFFFFF))
        if kind == FLOAT: put(f32(rng.choice((NOT_SET, NOT_SET, 0, 1, rng.uniform(-50, 50)))))
        elif kind in (WHOLE, CHOICE, FLAGS): put(rng.randrange(0, 9))
        elif kind in (TEXT, PICTURE, FONT): w = rng.choice(WORDS); tail += struct.pack("<I", len(w)) + w
        elif kind == CURVE: rng.random() < .8 and put(0); n = rng.choice((0, 0, 0, 1, 2, -1 if not plain else 0)); tail += struct.pack("<i", n) + b"".join(struct.pack("<3f2I", i / 2, rng.uniform(-9, 9), rng.uniform(-9, 9), 1, 1) for i in range(n))
        elif kind == LIST: n = rng.randrange(0, most + 1); put(n, 4); tail += many(more, n, rng, max(1, most - 1), plain)
    return bytes(head), tail
def many(layout, n, rng, most=2, plain=False):
    """The records of a list with what follows for each; a list of nothing says only its size."""
    parts = [made(layout, rng, most, plain) for _ in range(n)]; return struct.pack("<I", u32(layout + 4)) + b"".join(h for h, _ in parts) + b"".join(t for _, t in parts)
def packed(layout, rng, fault="", most=3):
    """A whole file, or one with something wrong."""
    head, tail = made(layout, rng, most); body = struct.pack("<I", checksum(layout) + (fault == "checksum")) + head + tail
    if fault == "too much": body += b"\0"
    if fault == "too small": body = body[:4 + len(head) - 1]
    if fault == "list": body = body[:4] + head + b"\1\0\0\0" * 40
    out = struct.pack("<II", 0xDEADFED4 + (fault == "mark"), len(body)) + zlib.compress(body); return out[:rng.randrange(8)] if fault == "no head" else out

POOLS = (0xB000, 0x2C000, 0x28000, 0x3B000, 0xC3000)  # the room for effects of each kind
def noted_memory(b):
    """Every block taken and given back; the large ones, which nobody writes to here, lie apart."""
    def taken(x):
        b.outside.append(f"new {x.arg(0):#x}"); x.ret(0x20000000 + 0x200000 * len(b.outside) if x.arg(0) in POOLS else x.alloc(max(x.arg(0), 1)))
    shown = lambda a: "own" if 0x0F000000 <= a < 0x0F100000 else hex(a)
    for at in (NEW, 0x69FD92): b.m.replace(at, taken)
    for at in (DELETE, FREE): b.m.replace(at, lambda x, at=at: (b.outside.append(f"free {at:#x} {shown(x.arg(0))}"), x.ret(0))[1])

def clock(b):
    """How long something took: only for a line in a log. b.clock holds it."""
    b.clock = b.m.alloc(4); b.m.write(0x5FCD70, b"\xd9\x05" + struct.pack("<I", b.clock) + b"\xc3")
    for at in (0x5FCC90, 0x5FCD20): b.m.replace(at, lambda x: x.ret(x.ecx))

class Definitions:
    def __init__(self, b):
        self.b, self.m = b, b.m; m = b.m; m.put(0x731CDC, m.app); self.kinds = layouts(); rng = random.Random(3); self.file = None; self.short = False; self.found = 9; self.fonts = self.listed = True
        self.room = m.alloc(0x6000); self.record = m.alloc(0x2000); self.cell = m.alloc(0x40); self.texts = [self.text(w) for w in WORDS]; self.names = [m.text(w.decode()) for w in WORDS]
        self.group_names = self.groups(); noted_memory(b); self.files(); self.manager_(); self.windows()
        self.ready = {}; self.nothing = m.alloc(0x20); m.put(self.nothing + 0x10, m.text("")); m.put(self.nothing + 8, 0); one = self.nothing; m.put(one, one + 0x10, 0)  # a table of no names, and a kind of record without fields
        for l in self.kinds:  # records as the original has read them
            self.ready[l] = []
            for _ in range(5):
                head, tail = made(l, rng, 2, True); at = m.alloc(len(head)); m.write(at, head); m.write(self.room, tail); m.put(self.cell, self.room)
                if not m.call(0x448880, self.cell, l, at) & 255: raise SystemExit("a made up record can not be read")
                self.ready[l].append(at)
        self.pictures = [m.call(0x51F580, m.alloc(0x134)) & 0xFFFFFFFF for _ in range(4)]
        for i, a in enumerate(self.pictures):
            for k, at in enumerate((0x8, 0x24, 0x40, 0x8C, 0xA8, 0xC4)): m.write(a + at, m.read(self.texts[(i * 3 + k) % len(self.texts)], 0x1C))
            m.put(a + 0x80, self.counted if i % 2 else 0, 0, 0); [m.put(a + 0xF4 + 12 + 12 * k, m.alloc(0x20), 0, 0) for k in range(4) if (i >> k % 2) & 1]
        self.wish = m.alloc(0x40); self.frame = m.alloc(0x2C); self.keep = m.alloc(0x40); b.places.update({"Text*": self.texts, "void*": self.images, "char*": self.names, "Stream": [self.room]})
        self.kind_table = m.alloc(16 * 144); m.put(0x731C7C, 144); m.put(0x731C80, 0x728A08); self.animations = m.u32(0x731C78) or m.alloc(16 * 144)
        self.yes = m.alloc(16); m.write(self.yes, b"\xb0\x01\xc3"); self.no = m.alloc(16); m.write(self.no, b"\x30\xc0\xc3")
    def note(self, *words): self.b.outside.append(" ".join(map(str, words)))
    def text(self, w):
        a = self.m.alloc(0x1C); self.m.put(a + 0x14, len(w), max(15, len(w)))
        if len(w) < 16: self.m.write(a + 4, w + b"\0")
        else: self.m.put(a + 4, self.m.text(w.decode()))
        return a
    def words(self, a): m = self.m; return m.read(m.u32(a + 4) if m.u32(a + 0x18) > 15 else a + 4, m.u32(a + 0x14))
    def slot(self, action): at = self.m.alloc(16); self.m.replace(at, action); return at
    def files(self):
        m = self.m; handle = m.alloc(0x10); self.own = own = m.alloc(0x10); m.put(handle + 8, own); self.place = 0; self.interface = m.alloc(4); say = self.note
        def opened(x): say("open", x.read(x.eax, 70).split(b"\0")[0]); self.place = 0; x.ret(0 if self.file is None else handle)
        def seek(x, pop): say("seek", hex(x.arg(0)), x.arg(1), x.arg(2)); self.place = x.arg(1) + (len(self.file) if x.arg(2) == 2 else 0); x.ret(0, pop)
        def tell(x, pop): say("tell", hex(x.arg(0))); x.ret(self.place, pop)
        def read(x, pop):
            n = x.arg(1) * x.arg(2); say("read", x.arg(1), n, hex(x.arg(3))); piece = self.file[self.place:self.place + n - self.short]; x.write(x.arg(0), piece); x.ret(len(piece), pop)
        def close(x, pop): say("close", hex(x.arg(0))); x.ret(0, pop)
        m.replace(0x447F90, opened); m.replace(0x447F20, lambda x: x.ret(x.u32(self.interface)))
        for at, act in ((0x6A1671, seek), (0x6A1893, tell), (0x6A134B, read), (0x6A102F, close)): m.replace(at, lambda x, act=act: act(x, 0))
        table = m.alloc(0x40); [m.put(table + at, self.slot(lambda x, act=act, pop=pop: act(x, pop))) for at, act, pop in ((0xC, seek, 12), (0x10, tell, 4), (0x14, read, 16), (8, close, 4))]
        thing, holder = m.alloc(4), m.alloc(4); m.put(thing, table); m.put(holder, thing); m.put(0x731C44, holder)
        m.replace(0x637A60, lambda x: x.ret(zlib.crc32(x.read(x.arg(1), x.arg(2)), x.arg(0)) if x.arg(1) else 0))
        def unpacked(x):
            try: out = zlib.decompress(x.read(x.arg(2), x.arg(3)))
            except zlib.error: say("not packed"); return x.ret(-3 & 0xFFFFFFFF)
            say("unpacked", x.u32(x.arg(1)), x.arg(3)); x.write(x.arg(0), out[:x.u32(x.arg(1))]); x.put(x.arg(1), len(out)); x.ret(0)
        m.replace(0x637C10, unpacked)
    def manager_(self):
        m = self.m; say = self.note; self.counted = m.alloc(8); self.images = [m.alloc(0x60) for _ in range(3)]; m.put(self.counted, self.images[0], 5); g = self.manager = m.alloc(0x140); m.put(m.app + 0x734, g); table = m.alloc(0x80); m.put(g, table); self.count = m.alloc(8)
        def give(x, at, there): x.put(at, self.counted if there else 0, 0, 0); return at
        def listed(x): say("list", self.words(x.arg(1))); x.ret(give(x, x.arg(0), self.listed), 8)
        def from_file(x):
            say("file", self.words(x.arg(1)), self.words(x.arg(2)), x.arg(3)); n = sum(o.startswith("file ") for o in self.b.outside); a = x.arg(0); x.put(a, 0, self.images[1] if n == self.found else 0, 0); x.ret(a, 16)
        def font(x): say("font", self.words(x.arg(0))); x.ret(0x1234 if self.fonts else 0, 4)
        vtable = m.u32(m.app); own = m.alloc(0x200); m.write(own, m.read(vtable, 0x200)); m.put(own + 0x10C, self.slot(from_file)); m.put(m.app, own)
        m.replace(0x60E570, listed); m.replace(0x60EF40, font); m.replace(0x5BC080, lambda x: (say("let go", hex(x.u32(x.ecx)), hex(x.u32(x.ecx + 4))), x.ret(0))[1])
        m.replace(0x521F30, lambda x: (say("entered", hex(x.arg(0)), self.words(x.arg(2)), hex(x.u32(x.arg(2) + 0x1C))), x.ret(x.arg(1), 12))[1])
        m.replace(0x521E00, lambda x: (say("kept", hex(x.arg(0)), self.words(x.arg(1))), x.ret(x.ebx, 8))[1])
        self.loaded = self.error = 0; self.ends = self.stops = 99
        m.replace(0x60A750, lambda x: (say("loaded?", self.words(x.arg(0))), x.ret(self.loaded, 4))[1]); m.replace(0x60A9B0, lambda x: x.ret(self.error)); m.replace(0x5DDDA0, lambda x: (say("error", hex(x.ecx), x.arg(0) & 255), x.ret(0, 4))[1])
        clock(self.b)
        def following(x):  # fetches one entry
            say("fetch"); n = self.b.outside.count("fetch")
            if n == self.ends: x.write(m.app + 0x365, b"\1")
            if n != self.stops and n % 2: x.put(x.u32(x.u32(g + 0x12C) + 8) + 0x80, self.counted)
            if n != self.stops: x.put(g + 0x12C, x.u32(x.u32(g + 0x12C)))
            x.ret(n != self.stops)
        def asked(kind):
            def one(x):
                name = self.words(x.arg(kind == "picture")); say(kind, name); v = zlib.crc32(name) & 0xFFFFF0
                if kind == "picture": x.put(x.arg(0), 0, v, 0); v = x.arg(0)
                x.ret(v, 8 if kind == "picture" else 4)
            return one
        for at, act in ((0x30, following), (0x38, lambda x: (say("begin", self.words(x.arg(0))), x.ret(0, 4))[1]), (0x40, asked("picture")), (0x44, asked("sound")), (0x48, asked("font"))): m.put(table + at, self.slot(act))
        self.assign = self.slot(lambda x: (say("assign", hex(x.arg(0)), x.read(x.arg(1), 60).split(b"\0")[0]), x.ret(self.assigns))[1]); self.assigns = 1
        # a group: pictures, sounds and fonts, there and not there
        self.nodes = [m.alloc(0xC) for _ in range(9)]; self.records = [m.alloc(0x134) for _ in range(8)]; self.end = self.nodes[-1]; group = m.alloc(0x20); proxy = m.alloc(4); m.put(proxy, group); m.put(group, proxy); m.put(group + 0x14, self.end); m.put(g + 0x124, group, proxy)
        for i, n in enumerate(self.nodes): m.put(n, self.nodes[(i + 1) % 9], self.nodes[i - 1], self.records[i] if i < 8 else 0)
        for i, r in enumerate(self.records): m.write(r, bytes(0x134)); m.put(r + 4, i % 3); m.write(r + 0x40, m.read(self.texts[i % 7], 0x1C))
    def windows(self):
        m = self.m; say = self.note
        def ended(x):  # the program ends here: nothing after it counts, so both runs are brought to the same place
            say("the end", x.arg(0)); stack, regs, pops = self.back; from emulate import STACK, STACK_SIZE, STOP; x.write(0, self.b.base[0][:4])  # the head of the exception list
            x.set(**regs); x.set(eax=0, esp=STACK + STACK_SIZE - 0x1000 + 4 + pops, eip=STOP)
        m.replace(0x6A1EC4, ended); m.import_(0x6D53DC, lambda x: x.ret(0x777)); m.import_(0x6D52A4, lambda x: (say("window", hex(x.arg(0)), x.read(x.arg(1), 80).split(b"\0")[0], x.read(x.arg(2), 9), x.arg(3)), x.ret(1, 16))[1])
        m.replace(0x607010, lambda x: (x.put(x.arg(0) + 0x14, 0, 15), x.write(x.arg(0), x.read(self.message(x.read(x.arg(2), 60).split(b"\0")[0]), 0x1C)), x.ret(x.arg(0)))[2])
        def scanned(x):
            import re; t = x.read(x.arg(0), 40).split(b"\0")[0]; v = re.match(rb"\s*[-+]?(\d+\.?\d*|\.\d+)", t); v and x.write(x.arg(2), struct.pack("<f", float(v[0]))); x.ret(1 if v else 0 if t else 0xFFFFFFFF)
        m.replace(0x6A0B5D, scanned)
    def message(self, w): return self.texts[-1] if len(w) > 20 else self.texts[2]  # long and short, by the length of the path

    def case(self, pokes, name, places, args, regs, stack, pops, rng):
        """Everything that decides, made anew for each case."""
        m = self.m; chance = lambda p: rng.random() < p; pokes.clear(); self.back = stack, regs, pops
        def give(argument, v):
            for place, (_, arg) in zip(places, args):
                if arg == argument: (stack.__setitem__(int(place[1:]), v & 0xFFFFFFFF) if place.startswith("s") else regs.__setitem__(place, v & 0xFFFFFFFF))
        write = lambda at, data: data and pokes.__setitem__((at, len(data)), number(data)); word = lambda at, *v: [pokes.__setitem__((at + 4 * i, 4), x & 0xFFFFFFFF) for i, x in enumerate(v)]
        def text(argument, a):
            for i in range(7): give(f"{argument} {i}", m.u32(a + 4 * i))
        self.fonts, self.listed, self.found = chance(.8), chance(.7), rng.choice((1, 1, 2, 3, 4, 9)); self.short = False; self.file = None; word(self.interface, rng.randrange(2)); word(m.app + 0x374, rng.choice((0, 0x88))); pokes[m.app + 0x365, 1] = 0; word(self.counted, rng.choice((0, *self.images[:2])))
        layout = rng.choice(self.kinds) if chance(.95) or name not in ("Compiled_ReadFields", "Compiled_Checksum", "Definition_Free") else self.nothing; give("layout", layout); give("stream", self.cell); word(self.cell, self.room); give("record", self.record); write(self.record, rng.randbytes(0x170)); a_text = rng.choice(self.texts); give("path", a_text); give("name", a_text); text("name", a_text)
        def stream(data): write(self.room, data[:0x5F00] + b"\0" * 4)
        def file(l, faults=.35, most=2):
            fault = rng.choice(("missing", "short", "checksum", "too much", "too small", "list", "mark", "no head")) if chance(faults) else ""; self.short = fault == "short"; self.file = None if fault == "missing" else packed(l, rng, fault, most)
        if name == "Compiled_ReadList": n = rng.randrange(4); give("list", self.record); word(self.record, 0, n); data = many(layout, n, rng); stream(data if chance(.85) else b"\7" + data[1:])
        elif name == "Compiled_ReadCurve": give("track", self.record); n = rng.choice((0, 1, 3, -1)); stream(struct.pack("<i", n) + rng.randbytes(60))
        elif name in ("Compiled_ReadText", "Compiled_ReadPicture", "Compiled_ReadFont"): w = rng.choice(WORDS); w = w[:3] + b"\0" + w[3:] if chance(.1) else w; [give(k, self.record) for k in ("text", "picture", "font")]; stream(struct.pack("<I", len(w)) + w + b"more")
        elif name == "Compiled_ReadFields": head, tail = made(layout, rng, 2) if layout != self.nothing else (bytes(8), b""); write(self.record, head); stream(tail)
        elif name == "Compiled_ChecksumTable": give("table", self.nothing if chance(.1) else rng.choice([more for l in self.kinds for _, t, more in fields(l) if t in (CHOICE, FLAGS)]))
        elif name == "Compiled_Checksum":
            seen = self.keep; give("seen", seen); one = self.keep + 0x20; word(seen, 0, 0, 0, 0, 0, 0); word(seen, *((one, one, 1, 0) if chance(.3) else (0, 0, 0, 0))); word(one, rng.choice((layout, layout, 5)), 0, 0)
        elif name == "Compiled_Inflate": give("packed", self.room); give("size", self.cell); data = packed(layout, rng, rng.choice(("", "", "mark")), 1); data = data if chance(.8) else data[:12] + b"\5\5" + data[14:]; stream(data); give("packedSize", len(data))
        elif name == "Compiled_ReadFile": file(layout)
        elif name == "Compiled_FileName": give("result", self.record)
        elif name == "Definition_Load": file(layout, .3); chance(.1) and word(0x731CDC, 0)
        elif name in ("Definition_LoadImage", "Definition_LoadFont"): give("picture", self.record); give("font", self.record)
        elif name == "App_ErrorBox": give("words", self.names[3]); give("heading", self.names[2]); chance(.2) and word(0x731CDC, 0)
        elif name == "Definition_Free": give("record", rng.choice(self.ready.get(layout) or [self.record]))
        elif name == "Definition_DefaultCurve": give("track", self.record); word(self.record, rng.choice((0, 0, self.room)), rng.randrange(3)); give("value", f32(rng.choice((0, 0, 1, -1, 100))))
        elif name.startswith("Definition_Init"): give("maybe", rng.choice((0, self.record, self.record)))
        elif name == "Trail_ConstructDefinition": give("kind", self.record)
        elif name == "Particle_LoadDefinition": file(PARTICLES, .15, 3); give("name", self.names[rng.choice((2, 6))]); chance(.3) and word(0x731CDC, 0); give("system", self.record)
        elif name == "Trail_Load": file(TRAIL, .15); give("name", self.names[rng.choice((2, 6))]); give("kind", self.record)
        elif name == "Reanim_LoadDefinition": file(ANIMATION, 0, 4); give("data", self.record); give("name", self.texts[2])
        elif name == "Particle_LoadAll": file(PARTICLES, 0, 1)
        elif name == "Trail_LoadAll": file(TRAIL, 0)
        elif name == "Particle_FreeAllDefinitions": n = rng.randrange(3); at = self.record; write(at, b"".join(m.read(a, 8) for a in self.ready[PARTICLES][:n]) or b"\0"); word(0x731C98, n, at, 106, 0x7286B8)
        elif name == "Trail_FreeAll": n = rng.randrange(3); at = self.record; write(at, b"".join(m.read(a, 0x38) for a in self.ready[TRAIL][:n]) or b"\0"); word(0x731CB0, n, at if n or chance(.5) else 0, 1, 0x7290C8)
        elif name == "Reanim_EnsureLoaded":
            file(ANIMATION, 0); kind = rng.randrange(144); give("kind", kind); word(0x731C78, self.animations); word(0x731C80, 0x728A08); word(self.animations + 16 * kind, *((self.room, 1) if chance(.2) else (0, 0)), f32(12), 0); pokes[m.app + 0x365, 1] = chance(.2); word(0x725974, self.yes if chance(.3) else self.no); word(0x725978, self.no); word(self.b.clock, f32(rng.choice((0, 25))))
        elif name == "Animation_ParseAttacher":
            give("frame", self.frame); give("wish", self.wish); parts = ["attacher", "__", "__", "file", "anim_walk", "a long name of a movement", "[", "]", "[12]", "[hold]", "[once]", "[.5]", "[other]", "[]", "[7", "[more letters than fit]"]
            w = "attacher" + rng.choice(("", "__file", "__file__track", "__file__a track of many letters")) + "".join(rng.choice(parts[8:]) for _ in range(rng.randrange(4))) if chance(.7) else "".join(rng.choice(parts) for _ in range(rng.randrange(6)))
            write(self.room, w.encode() + b"\0"); word(self.frame + 0x18, f32(rng.choice((0, 0, 0, -1)))); word(self.frame + 0x28, self.room); write(self.wish, m.read(rng.choice(self.texts), 0x1C) + m.read(rng.choice(self.texts), 0x1C) + rng.randbytes(8))
        elif name == "AttacherWish_Destruct": give("wish", self.wish); write(self.wish, m.read(rng.choice(self.texts), 0x1C) + m.read(rng.choice(self.texts), 0x1C))
        elif name.startswith(("ResourceRecord_", "PictureRecord_")):
            if name.endswith("_Construct"): give("record", self.record)
            else:
                a = rng.choice(self.pictures); give("record", a); give("how", rng.randrange(4))
                for at in (0x8, 0x24, 0x40, 0x8C, 0xA8, 0xC4): write(a + at, m.read(rng.choice(self.texts), 0x1C))
        elif name == "Picture_FreeAnimData": give("cells", rng.choice(self.pictures) + 0xF4)
        elif name == "Resources_EnterPicture": give("manager", self.manager); give("picture", self.keep); word(self.keep, rng.choice((0, self.counted)), self.images[1], 0)
        elif name in ("Pictures_LoadNext", "Pictures_LoadGroup"):
            give("manager", self.manager); give("group", a_text); self.ends, self.stops = rng.choice((99, 99, 1, 2)), rng.choice((99, 99, 1, 2, 5)); self.loaded, self.error, self.assigns = chance(.15), chance(.15), int(chance(.85)); pokes[m.app + 0x365, 1] = chance(.1); word(0x731C88, self.assign if chance(.8) else 0); word(self.b.clock, f32(rng.choice((0, 25))))
            word(self.manager + 0x12C, rng.choice(self.nodes)); there = rng.choice((0, .5, .9, 1))
            for r in self.records:
                kind = m.u32(r + 4) if chance(.97) else 3; word(r + 4, kind); pokes[r + 0x7C, 1] = chance(.1); on = chance(there); word(r + 0x80, -1 if kind == 1 and not on else 0 if not on else self.counted if kind == 0 else 7, 0, 0); pokes[r + 0xE1, 1] = 1
        elif name.startswith("Resources_Load"):
            give("manager", self.manager); give("unnamed", self.manager); pokes[0x731C84, 1] = 0
            if name == "Resources_LoadGroupByName": give("group", rng.choice(self.group_names))
    def groups(self):
        """The names the original compares with, some that differ from each at one place or another, and others."""
        from emutest import code
        known = [int(y.op_str.split(", ")[1], 16) for y in code(0x47C7D0) if y.mnemonic == "mov" and y.op_str.startswith("ecx, 0x6")]
        words = [letters(p).decode() for p in known]
        return known + self.names[:3] + [self.m.text(w[:n] + "?") for w in words for n in (1, len(w) // 2 | 1, len(w))]

def checks(functions, code):
    """The generated functions of the groups free each name if it is a long one, and every name is always the same."""
    out = {}; name = b""
    for y in code(0x47C7D0):  # letters are compared two by two: whether a name ends with the first or the second of them is given by its length
        if y.mnemonic == "mov" and y.op_str.startswith("ecx, 0x6"): name = letters(int(y.op_str.split(", ")[1], 16))
        if y.mnemonic == "je" and len(name) % 2: out["Resources_LoadGroupByName", f"{y.address:#x}->{int(y.op_str, 16):#x}"] = "the name has an odd number of letters"
        if y.mnemonic == "jne" and int(y.op_str, 16) < y.address and len(name) % 2 == 0: out["Resources_LoadGroupByName", f"{y.address:#x}->{y.address + y.size:#x}"] = "the name has an even number of letters"
    for a, spec in functions.items():
        if not spec[0].startswith("Resources_Load_"): continue
        name = b""
        for y in code(a):
            if y.mnemonic == "push" and y.op_str.startswith("0x") and 0x6D6000 <= int(y.op_str, 16) < 0x71F000: name = letters(int(y.op_str, 16))
            if y.mnemonic == "jb": out[spec[0], f"{y.address:#x}->{int(y.op_str, 16) if len(name) > 15 else y.address + y.size:#x}"] = "the name is always the same one: a long one is freed, a short one never"
    return out
def dress(b): b.definitions = Definitions(b)
def prepare(b):
    """Its stand-ins write down themselves what is worth it."""
    before = dict(b.m.actions); dress(b); b.silent = getattr(b, "silent", set()) | {at for at, act in b.m.actions.items() if before.get(at) is not act}

