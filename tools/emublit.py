"""Bench for copying pictures pixel by pixel (framework/graphics/blit_*.cpp): pictures in memory from pixels and from numbers of colours, and surfaces of every layout that are ours in place of the card's.

The pictures are small and lie in runs of alike pixels, so that a case is quick and still meets clear, solid and black ones."""
import math, random, struct
import emushared

PREFIX = "game/blit_"
INTERFACE = 0x3A0  # of the program
RED_ON_TOP = 0x731CCA
LAYOUTS = ((32, 0xFF0000, 0xFF00, 0xFF), (16, 0xF800, 0x7E0, 0x1F), (16, 0x7C00, 0x3E0, 0x1F), (16, 0xF00, 0xF0, 0xF), (16, 0x1F, 0x7E0, 0xF800), (32, 0xFF, 0xFF00, 0xFF0000))
WIDE, HIGH = 22, 17  # of the grounds
MANY_WAYS = ("DDImage_BltRotated", "MemoryImage_BltRotated")  # a copy for every kind of surface or ground: they get four times as long
low = lambda k: (k & -k).bit_length() - 1
wide = lambda k: bin(k).count("1")
word = lambda v: struct.unpack("<I", struct.pack("<f", v))[0]

def runs(r, n, clear, half, longest=9):
    """Pixels in runs of alike ones."""
    kinds = ["solid", "solid", "black"] + ["clear"] * clear + ["half", "half", "black half"] * half; out = []
    while len(out) < n:
        k = r.choice(kinds); a = 0 if k == "clear" else None if "half" in k else 255
        out += [(r.randrange(1, 255) if a is None else a) << 24 | (0 if "black" in k else r.choice((r.getrandbits(24), 0xFFFFFF, 0x010101))) for _ in range(r.choice((1, 2, 5, longest)))]
    return out[:n]

class Pictures:
    def __init__(self, b):
        self.b, self.m = b, b.m; m = b.m; self.rng = r = random.Random(7); b.fixed = getattr(b, "fixed", set()); b.silent = getattr(b, "silent", set()); self.answer = m.alloc(32)
        app = m.app; m.write(app + 0x11D, bytes(min(i, 255) for i in range(512))); m.put(0x7AACA8, 255, 255, 255, 255)
        for at in (0x69FD92, 0x68EAD7): self.quiet(at, lambda x: (self.note(f"new {x.arg(0):#x}"), x.ret(x.alloc(max(x.arg(0), 1)))))
        for at in (0x69FD0A, 0x6A00DB): self.quiet(at, lambda x: (self.note(f"free {x.arg(0):#x}"), x.ret(0)))
        for at, what in ((0x5E0C30, "known"), (0x5E0CC0, "forgotten"), (0x5E0DD0, "no 3D"), (0x564F20, "surface known"), (0x564FA0, "surface forgotten")): self.quiet(at, lambda x, what=what: (self.note(f"{what} {self.known(x.arg(0))} by {x.ecx:#x}"), x.ret(0, 4)))
        self.quiet(0x56CCF0, lambda x: (self.note(f"recover {x.arg(0):#x} by {x.ecx:#x}"), x.ret(x.u32(self.answer) & 1, 4)))
        for at, pops in ((0x56D360, 28), (0x56D440, 28), (0x56D4E0, 28), (0x56D540, 32), (0x56D630, 44), (0x56D6D0, 40), (0x56DBB0, 12), (0x56DF70, 28), (0x56D940, 40), (0x56E240, 36)): self.quiet(at, lambda x, at=at, pops=pops: (self.note(f"3D {at:#x} by {x.ecx:#x} {[self.shown(x, x.arg(i), i, at) for i in range(pops // 4)]}"), x.ret(0, pops)))
        self.coms = {}
        def created(x):
            to = x.arg(1); made = x.u32(self.answer + 16) & 1; self.note(f"surface asked by {x.ecx:#x} {x.read(x.arg(0), 0x7C).hex()} {x.arg(2):#x}")
            if made: x.put(to, self.coms[to - 0x70])
            x.ret(0 if made else 0x8876017C, 12)
        self.quiet(0x562600, created); self.contents = self.special()
        self.interfaces = [self.interface(k) for k in LAYOUTS]; m.put(app + INTERFACE, self.interfaces[0])
        self.sources = [self.picture(w, h, clear, half, numbered) for w, h in ((14, 11), (9, 8), (1, 6)) for clear, half in ((0, 0), (1, 0), (1, 1)) for numbered in (0, 1)]
        self.long = [self.picture(300, 2, 1, 1, k, 290) for k in (0, 1)]; self.rich = self.picture(20, 15, 1, 1, 0); m.put(m.u32(self.rich + 0x38), *(r.getrandbits(32) for _ in range(300)))
        self.memory = [self.picture(WIDE, HIGH, clear, half, 0, r.choice((3, 9))) for clear, half in ((0, 0), (0, 0), (1, 0), (1, 1), (1, 1))]
        self.pitches, self.firsts = {}, {}; self.surfaces = [self.surface(i) for i in range(len(LAYOUTS))]
        self.part, self.clip, self.colour, self.numbers, self.pixels, self.rows = (m.alloc(n) for n in (0x20, 0x20, 0x20, 0x200, 0x1000, 0x100)); m.write(self.pixels, r.randbytes(0x1000)); m.write(self.numbers, r.randbytes(0x200)); self.boxes = m.alloc(0x100); self.matrix, self.corners = m.alloc(0x40), m.alloc(0x100); self.empty = m.alloc(0x100); m.call(0x5A1030, ecx=self.empty)  # a picture of the plain kind, without pixels
        self.shared = emushared.Shared(self); self.shared.pictures()
        self.many = m.alloc(0xE00); self.kept = [m.alloc(0x500) for _ in range(5)]; [m.write(a, r.randbytes(0x500)) for a in self.kept]
        b.places |= {"MemoryPicture*": self.memory + self.sources, "SurfacePicture*": self.surfaces, "Picture*": self.sources, "RectDouble*": [self.boxes + 64], "Matrix3*": [self.matrix], "CornerTriangle*": [self.corners], "Rect*": [self.part], "Colour*": [self.colour], "ScreenInterface*": self.interfaces, "void*": [app], "CoveredRow*": [self.rows], "std::uint8_t*": [self.numbers], "std::uint32_t*": [self.pixels]}
    def shown(self, x, v, i, at):
        """An argument of the card's; the flags in the last place are only bytes."""
        return "stack " + x.read(v, 16).hex() if 0x0F000000 <= v < 0x0F100000 else hex(v & 255 if at in (0x56D360, 0x56D440, 0x56D4E0) and i == 6 else v)
    def known(self, v): return "on the stack" if 0x0F000000 <= v < 0x0F100000 else hex(v)
    def note(self, text): self.b.outside.append(text)
    def quiet(self, at, act): self.m.replace(at, act); self.b.silent.add(self.m.stand_ins[at])
    def stub(self, act): code = self.m.alloc(16); self.quiet(code, act); return code
    def interface(self, layout):
        m = self.m; bits, *masks = layout; dd = m.alloc(0xD80); m.put(dd + 4, bits, *masks, *map(wide, masks), *map(low, masks), m.app); m.put(dd + 0x30, m.alloc(0x100))
        com, table = m.alloc(8), m.alloc(0x90); m.put(com, table); m.put(dd + 0x60, com)  # the screen, asked for its layout
        def described(x): self.note(f"screen described {x.read(x.arg(1), 0x6C).hex()}"); x.put(x.arg(1) + 0x54, x.u32(self.answer + 20) or bits); x.ret(0x80004001 if x.u32(self.answer) & 2 and x.u32(self.answer + 16) & 2 else 0, 8)
        m.put(table + 0x58, self.stub(described))
        for i, k in enumerate(masks):
            top = (1 << wide(k)) - 1; table = m.alloc(4 * (2 * top + 2)); m.put(table, *(min(v, top) for v in range(2 * top + 2))); m.put(dd + 0xD0 + 4 * i, table)
            m.put(dd + 0xDC + 0x400 * i, *(v * k // 255 & k for v in range(256)))
        return dd
    def picture(self, w, h, clear, half, numbered, longest=9):
        m = self.m; a = m.alloc(0xA0); m.call(0x5ABDC0, ecx=a); m.put(a + 0x24, w, h); m.write(a + 0x51, bytes((clear, half)))
        if numbered: p, t = m.alloc(1024), m.alloc(w * h); m.put(p, *runs(self.rng, 256, clear, half)); m.write(t, bytes(min(255, self.rng.randrange(256) if i % 3 else 7) for i in range(w * h)) if longest < 99 else b"\7" * w * h); m.put(a + 0x48, p, t)
        else: p = m.alloc(4 * (w * h + 1)); m.put(p, *runs(self.rng, w * h, clear, half, longest), 0x4BEEFADE); m.put(a + 0x38, p)
        return a
    def surface(self, i):
        """A picture on a surface; rows have a few bytes to spare."""
        m = self.m; bits, *masks = LAYOUTS[i]; n = bits // 8; pitch = WIDE * n + 8; dd = self.interfaces[i]; m.put(m.app + INTERFACE, dd); a = m.alloc(0x100); m.call(0x571C80, dd, ecx=a); m.put(m.app + INTERFACE, self.interfaces[0]); m.put(a + 0x24, WIDE, HIGH)
        room = m.alloc(pitch * (HIGH + 4)); at = room + 2 * pitch; m.write(room, b"".join(self.rng.choice((0, (1 << bits) - 1, self.rng.getrandbits(bits), self.rng.getrandbits(bits))).to_bytes(n, "little") for _ in range(pitch * (HIGH + 4) // n)))
        com, table = m.alloc(8), m.alloc(0x90); m.put(com, table); m.put(a + 0x70, com); self.coms[a] = com
        self.pitches[a], self.firsts[a] = pitch, at
        def lock(x): d = x.arg(2); self.note(f"lock {com:#x} {x.arg(3):#x}"); x.put(d + 0x10, x.u32(self.answer + 8) * n or pitch); x.put(d + 0x24, 0 if x.u32(self.answer + 24) else at); x.put(d + 0x54, x.u32(self.answer + 4) or bits, *(k ^ (0x20 if x.u32(self.answer + 12) >> j & 1 else 0) for j, k in enumerate(masks))); x.ret(x.u32(self.answer) >> 1 & 1, 20)
        def blt(x): self.note(f"copied {x.read(x.arg(1), 16).hex()} {x.arg(2):#x} {x.read(x.arg(3), 16).hex()} {x.arg(4):#x} {x.read(x.arg(5), 100).hex()}"); x.ret(0, 24)
        def described(x): self.note(f"described {x.read(x.arg(1), 0x6C).hex()}"); x.put(x.arg(1) + 8, HIGH, WIDE); x.ret(0, 8)
        def key(x): self.note(f"key {x.arg(1)} {x.read(x.arg(2), 8).hex()}"); x.ret(0, 12)
        for slot, fn in ((5, blt), (22, described), (29, key), (25, lock), (32, lambda x: (self.note("unlock"), x.ret(0, 8))), (2, lambda x: (self.note("let go"), x.ret(0, 4))), (1, lambda x: (self.note("held"), x.ret(1, 4)))): m.put(table + 4 * slot, self.stub(fn))
        return a
    def case(self, pokes, rng, name, exact, give, args):
        pokes.clear(); some = lambda *v: rng.choice(v); m = self.m; get = m.u32
        for k in [k for k in pokes]: del pokes[k]
        def real(argument, v): low_, high = struct.unpack("<II", struct.pack("<d", v)); give(argument, low_); give(argument + " high", high)
        i = rng.randrange(len(LAYOUTS)); surface = name.startswith(("DDImage", "Image_")); ground = self.surfaces[i] if surface else rng.choice(self.memory); pokes[m.app + INTERFACE, 4] = self.interfaces[i]; pokes[RED_ON_TOP, 1] = LAYOUTS[i][3] < LAYOUTS[i][2] < LAYOUTS[i][1]
        self.states(pokes, rng, name, ground, surface, i)
        source = rng.choice(self.surfaces) if surface and rng.random() < (.6 if name == 'DDImage_Blt' else .3 if name == 'DDImage_StretchBlt' else .12) else rng.choice(self.sources) if rng.random() < .96 else rng.choice(self.long) if name.endswith(("Data", "Bits")) else rng.choice(self.sources); w, h = get(source + 0x24), get(source + 0x28)
        if source in self.surfaces: pokes[source + 0x53, 1] = some(0, 1); rng.random() < .3 and pokes.__setitem__((source + 0x70, 4), 0)
        give("ground", ground); give("source", source if rng.random() < .97 else self.empty); give("part", self.part); give("where", self.part); give("clip", self.clip); give("colour", self.colour); give("mode", some(0, 1, 0, 1, 2)); give("app", m.app); give("screen", self.interfaces[i])
        sw, sh = rng.randint(1, w), rng.randint(1, h); sx, sy = rng.randint(0, w - sw), rng.randint(0, h - sh); x, y = rng.randint(0, max(0, WIDE - sw)), rng.randint(0, max(0, HIGH - sh))
        for k, v in enumerate((sx, sy, sw, sh)): pokes[self.part + 4 * k, 4] = v
        give("x", x); give("y", y); grey = some(200, 160, rng.randrange(256)); c = some([255] * 4, [255] * 4, [255, 255, 255, rng.randrange(1, 255)], [grey, grey, grey, 255], [grey, grey, grey, some(0, rng.randrange(1, 256))], [rng.randrange(256) for _ in range(4)], [grey, 100, 100, some(255, 90)], [grey, grey, 100, some(255, 90)])
        for k, v in enumerate(c): pokes[self.colour + 4 * k, 4] = v
        pokes[self.answer + 24, 4] = 0
        if name == "MemoryImage_Clear": give("ground", rng.choice(self.memory + self.surfaces)); pokes.update({(p + 0x75, 1): some(0, 1) for p in self.surfaces})
        if name.endswith(("FillRect", "ClearRect")):
            for k, v in enumerate((rng.randint(0, 12), rng.randint(0, 9), rng.randint(0, 10), rng.randint(0, 8))): pokes[self.part + 4 * k, 4] = v
        if "ScanLines" in name:
            for k in range(3):
                for j, v in enumerate((rng.randint(2, 9), rng.randint(2, 9), rng.randint(0, 9))): pokes[self.rows + 12 * k + 4 * j, 4] = v
            for k in range(0, 0x100, 4): pokes[self.numbers + k, 4] = some(0, 0xFFFFFFFF, rng.getrandbits(32), 0xFF00FF80)
            give("rows", self.rows); give("count", rng.randint(0, 3)); give("covers", self.numbers); give("coverX", some(0, 1, 2)); give("coverY", some(0, 1, 2)); give("coverWidth", some(12, 14))
        if "Line" in name and "Scan" not in name:
            whole = rng.random() < .6; place = lambda n: float(rng.randint(0, n - 1)) if whole else rng.uniform(0, n - .01); xs, ys = [place(WIDE) for _ in "ab"], [place(HIGH) for _ in "ab"]
            if rng.random() < .15: xs[1] = xs[0]
            if rng.random() < .15: ys[1] = ys[0]
            if rng.random() < .3 and "AA" in name: xs[1] = xs[0] + rng.uniform(1.1, 3) * rng.choice((1, -1)) if 4 < xs[0] < WIDE - 5 else xs[1]; xs, ys = ([min(v + WIDE - .5 - max(xs), WIDE - .5) for v in xs], ys) if rng.random() < .4 else (xs, [min(v + HIGH - .5 - max(ys), HIGH - .5) for v in ys])  # to the last column or row, where one half is missing
            for argument, v in zip(("startX", "startY", "endX", "endY"), (xs[0], ys[0], xs[1], ys[1])): real(argument, v)
        if "Stretch" in name: self.simple = "FastStretch" in name or "SlowStretch" in name; self.stretched(pokes, rng, give, w, h)
        if any(k in name for k in ("Rotated", "Matrix", "Triangles", "RectDouble", "_BltF")): self.turned(pokes, rng, name, give, real, ground, w, h)
        if any(arg in ("picture", "image") for _, arg in args): self.life(pokes, rng, name, give, rng.choice(self.surfaces if name.endswith("_Palletize") and rng.random() < .1 else [ground] if surface or name.endswith("_Palletize") and rng.random() < .1 else self.sources + self.memory + [*self.long, self.rich]))
        if name in emushared.PICTURE: self.shared.case(pokes, rng, give); pokes[ground + 0x34, 4] = some(0, self.boxes); give("picture", ground)
        if name == "Palette_Quantize":
            w, h = some((0, 5), (1, 1), (9, 9), (20, 15), (1, 300)); give("bits", self.many); give("width", w); give("height", h); give("numbers", self.many + 0x800); give("colours", self.many + 0xA00); few = some(3, 40, 1 << 30)
            for k in range(300): pokes[self.many + 4 * k, 4] = rng.randrange(few) * 0x01010103 & 0xFFFFFFFF
        if name == "DDImage_GenerateSurface": give("picture", ground); self.made(pokes, rng, ground)
    def stretched(self, pokes, rng, give, w, h):
        """A part of the picture, to any size, mostly a bit outside of the clip."""
        size = lambda n: rng.choice((n, rng.randint(1, 20), rng.randint(1, 20))); sx, sy = rng.randrange(w), rng.randrange(h); part = sx, sy, rng.randint(1, w - sx), rng.randint(1, h - sy); where = rng.randint(-3, 8), rng.randint(-3, 7), size(part[2]), size(part[3])
        clip = rng.choice(((0, 0, WIDE, HIGH), (0, 0, WIDE, HIGH), (3, 2, 9, 9), (0, 0, 1, 1))); given = [part[0] + rng.choice((0, .25, .5)), part[1] + rng.choice((0, .5, .75)), part[2] - rng.choice((0, .5)), part[3] - rng.choice((0, .5))]
        if self.simple and rng.random() < .25: given[rng.randrange(2)] = rng.choice((-1.25, -.5, w + 1., h + 1.))
        for at, r in ((self.boxes, part), (self.boxes + 16, where), (self.boxes + 32, clip), (self.boxes + 48, (rng.randint(0, 5), rng.randint(0, 5), rng.randint(1, 16), rng.randint(1, 12)))):
            for k, v in enumerate(r): pokes[at + 4 * k, 4] = v & 0xFFFFFFFF
        for k, v in enumerate(given):
            for j, half in enumerate(struct.unpack("<II", struct.pack("<d", v))): pokes[self.boxes + 64 + 8 * k + 4 * j, 4] = half
        give("where", self.boxes + 16); give("clip", self.boxes + 32); give("seenPart", self.boxes + 0x80); give("seenWhere", self.boxes + 0xA0); give("part", self.boxes)
        if pokes[self.answer, 4]: give("isFast", 1)  # smoothed without anything to draw on, the original goes through a null pointer as soon as a pixel shows
        if self.simple: give("part", self.boxes + 64); give("where", self.boxes + 48)
    def special(self):
        """Pixels for the search of a colour that no solid pixel has: 16 or 32 alike but for the blue, with or without a clear one."""
        out = []
        for step in (1, 8):
            for n in (3, 16, 32, 40):
                for first in ([0], [0x00123456], [0x80000000], [], [0, 0x40000001 * step]): p = self.m.alloc(4 * WIDE * HIGH); own = first + [0xFF000000 | k * step for k in range(n)]; self.m.put(p, *(own + own[-1:] * (WIDE * HIGH - len(own)))); out.append(p)
        return out
    def made(self, pokes, rng, a):
        """A surface to be made, for this or that picture."""
        some = lambda *v: rng.choice(v); get = self.m.u32
        if rng.random() < .95: pokes[a + 0x70, 4] = 0
        pokes[a + 0x48, 4] = pokes[a + 0x4C, 4] = 0; pokes[a + 0x51, 1], pokes[a + 0x52, 1], pokes[a + 0x77, 1] = some(0, 1, 1, 1), int(rng.random() < .08), some(0, 1, 1); pokes[a + 0x38, 4] = some(0, *[get(p + 0x38) for p in self.memory], *rng.sample(self.contents, 8))
        if rng.random() < .1: pokes[a + 0x48, 4], pokes[a + 0x4C, 4] = [get(self.sources[1] + k) for k in (0x48, 0x4C)]
        pokes[self.answer + 24, 4] = int(rng.random() < .06)
    def turned(self, pokes, rng, name, give, real, ground, w, h):
        """Turned by this or that angle, through a matrix, as triangles; often over an edge of the clip."""
        some, get = rng.choice, self.m.u32; angle = some((0., .5 * math.pi, math.pi, -.5 * math.pi, .5, 2.2, -1.3, 4., 1e-6, rng.uniform(-4, 4))); sx, sy = rng.randrange(w), rng.randrange(h); part = some(((0, 0, w, h), (sx, sy, rng.randint(1, w - sx), rng.randint(1, h - sy)))); x, y = rng.randint(-20, 60) / 4, rng.randint(-20, 50) / 4
        clip = some(((0, 0, WIDE, HIGH), (0, 0, WIDE, HIGH), (0, 0, WIDE, HIGH), (7, 5, 9, 7), (10, 0, WIDE - 10, HIGH), (0, 0, 8, HIGH), (0, 9, WIDE, HIGH - 9), (0, 0, WIDE, 6)))
        for at, r in ((self.boxes, part), (self.boxes + 32, clip)):
            for k, v in enumerate(r): pokes[at + 4 * k, 4] = v
        if name == "DDImage_BltRotated" and rng.random() < .8:  # the many copies need many cases: straight to the drawing on the surface
            for p in (0x74, 0x75, 0x79, 0x52, 0x51): pokes[ground + p, 1] = 0
            pokes[ground + 0x7C, 4] = pokes[self.answer, 4] = 0; dd = pokes[self.m.app + INTERFACE, 4]; pokes[dd + 0x38, 1] = pokes[dd + 0x68, 4] = 0; give("mode", some((0, 0, 0, 1)))
            if some((0, 1)): pokes.update({(self.colour + 4 * k, 4): 255 for k in range(4)})
        give("part", self.boxes); give("clip", self.boxes + 32); give("bounds", self.boxes + 0x80); give("shared", self.boxes + 0xA0); give("a", self.boxes + 64); give("b", self.boxes + 96)
        real("angle", angle); [give(k, word(float(v))) for k, v in (("x", x), ("y", y), ("centreX", some((part[2] / 2, part[2] / 2, 1.25, 0))), ("centreY", some((part[3] / 2, part[3] / 2, 6.5, 0))))]
        for k in range(8):
            for j, half in enumerate(struct.unpack("<II", struct.pack("<d", some((0, 1.5, 3, 5, 9.25, rng.uniform(-6, 12)))))): pokes[self.boxes + 64 + 8 * k + 4 * j, 4] = half
        if "Matrix" in name:
            size, co, si = some((1, 1.5, .6)), math.cos(angle), math.sin(angle)
            for k, v in enumerate((co * size, si * size, 0, -si * size, co * size, 0, 0, 0, 1)): pokes[self.matrix + 4 * k, 4] = word(v)
            give("matrix", self.matrix)
        if "Triangles" in name:
            for k in range(6):
                for j, v in enumerate((word(rng.uniform(-3, WIDE + 2)), word(rng.uniform(-3, HIGH + 2)), word(rng.random()), word(rng.random()), some((0, 0, 0xFFFFFFFF, rng.getrandbits(32))))): pokes[self.corners + 20 * k + 4 * j, 4] = v
            give("triangles", self.corners); give("count", some((0, 1, 2, 2)))
        if name == "DDImage_BltF" and rng.random() < .15: give(*some((("x", word(float(clip[0] + clip[2]))), ("y", word(float(clip[1] + clip[3]))))))  # it only touches the clip
        if "Bounds" in name: pokes[self.numbers, 4], pokes[self.numbers + 4, 4] = word(x), word(y); give("x", self.numbers); give("y", self.numbers + 4)
        if "Helper" in name: a = some(self.memory); give("surface", get(a + 0x38)); give("pitch", 4 * WIDE); give("layout", some((0x8888, 0x888)))
        for p in self.memory: pokes.update({(p + at, 1): some((0, 1)) for at in (0x50, 0x51, 0x52)} if some((0, 1)) else {(p + 0x50, 1): 1, (p + 0x51, 1): 0, (p + 0x52, 1): 0})
        give("isSmooth", some((0, 1)))
    def states(self, pokes, rng, name, ground, surface, i):
        """Marks of the surfaces: mostly such as let the drawing begin."""
        some = lambda *v: rng.choice(v); dd = self.interfaces[i]; pokes[self.answer, 4] = 2 * (rng.random() < (.4 if name in ('DDImage_Blt', 'DDImage_StretchBlt') else .14)); pokes[self.answer + 4, 4] = 24 * (rng.random() < .07); pokes[dd + 0x38, 1] = int(rng.random() < (.6 if name == "DDImage_Blt" else .3)); pokes[dd + 0x68, 4] = some(0, 0, *[self.m.u32(ground + 0x70)] * (4 if name == "DDImage_Blt" else 1)) if surface else 0; pokes[self.m.u32(dd + 0x30) + 0x78, 4] = some(0, 1); pokes[dd + 0xD40, 4], pokes[dd + 0xD44, 4] = some(0, 0, ground), some(0, 0, ground)
        pokes[self.answer + 8, 4] = WIDE * (name.endswith('LineAA') and rng.random() < .6)  # rows without bytes to spare
        pokes[self.answer + 16, 4] = some(1, 1, 3, 0) if name == 'DDImage_SetColorKey' else some(1, 1, 1, 0) if name == 'DDImage_GenerateSurface' else some(0, 1); pokes[self.answer + 20, 4] = some(0, 0, 24, 8)
        pokes[self.answer + 12, 4] = some(0, 0, 0, 2, 4) if any(k in name for k in ('Matrix', 'Triangles')) else 0  # a green or blue that no card has
        for p in self.surfaces:
            for at, share in ((0x74, .1), (0x75, .04), (0x76, .4), (0x77, .5), (0x78, .3), (0x79, .1), (0x51, .3), (0x52, .1), (0x53, .1)): pokes[p + at, 1] = int(rng.random() < share)
            bits, *masks = LAYOUTS[self.surfaces.index(p)]; pokes[p + 0x7C, 4] = some(0, 0, 0, 1) if name not in ('DDImage_Blt', 'DDImage_StretchBlt') else some(0, 1); pokes[p + 0x90, 4], pokes[p + 0xA4, 4] = pokes[self.answer + 8, 4] * bits // 8 or self.pitches[p], self.firsts[p]
            for k, v in enumerate((pokes[self.answer + 4, 4] or bits, *masks)): pokes[p + 0xD4 + 4 * k, 4] = v
        for p in self.sources: pokes[p + 0x53, 1] = int(rng.random() < .35)
    def life(self, pokes, rng, name, give, a):
        """A picture on its own: with this or that of what it keeps."""
        m = self.m; some = lambda *v: rng.choice(v); size = m.u32(a + 0x24) * m.u32(a + 0x28); give("surface", m.u32(rng.choice(self.surfaces) + 0x70)); give("image", a if rng.random() < .8 else self.empty); give("isInCardMemory", some(0, 1)); give("picture", self.empty if "Copy" in name else a); give("how", some(0, 1, 2, 3)); give("other", rng.choice(self.sources + self.memory)); give("hasClearPixels", some(0, 1)); give("isPartlyClear", some(0, 1)); give("changesOften", some(0, 1)); give("commits", some(0, 1))
        both = [a] + [self.b.places["MemoryPicture*"][0]] * 0; pokes[self.answer, 4] = some(0, 1, 2)
        for p in {a, *(self.surfaces if name.startswith("DDImage") else ()), *(self.sources + self.memory if "Copy" in name else ())}:
            for at in range(0x50, 0x56): pokes[p + at, 1] = some(0, 0, 1)
            pokes[p + 0x64, 1] = some(0, 1, 1); pokes[p + 0x40, 4] = some(0, 0, self.kept[0]) if p not in self.surfaces or rng.random() < .2 else 0; pokes[p + 0x44, 4] = rng.randrange(8)
            if m.u32(p + 0x24) * m.u32(p + 0x28) <= 0x140:
                if rng.random() < .3: pokes[p + 0x58, 4] = self.kept[1]
                if rng.random() < .3 and "Copy" not in name or "Copy" in name: pokes[p + 0x5C, 4], pokes[p + 0x60, 4] = some(0, self.kept[2]), some(0, self.kept[3])
                if rng.random() < .3: pokes[p + 0x38, 4] = 0; pokes[p + 0x48, 4] = pokes[p + 0x4C, 4] = 0
        for p in self.surfaces:
            if rng.random() < .3: pokes[p + 0x38, 4] = self.kept[4]
            if rng.random() < .3: pokes[p + 0x48, 4] = self.kept[4]
        for p in self.surfaces: pokes[p + 0x75, 1] = some(0, 0, 0, 1); rng.random() < .3 and pokes.__setitem__((p + 0x70, 4), 0)  # not to be locked, without a surface
        pokes[m.u32(m.app + INTERFACE) + 0x38, 1] = some(0, 1); pokes[(pokes[m.app + INTERFACE, 4]) + 0x38, 1] = some(0, 1)
        same = rng.random() < .4; give("bits", self.pixels if rng.random() < .85 else pokes.get((a + 0x38, 4), m.u32(a + 0x38))); give("width", m.u32(a + 0x24) if same else rng.randint(0, 14)); give("height", m.u32(a + 0x28) if same else rng.randint(0, 12))
        if name.endswith("SetBits") and size > 0x400: give("width", 3)
