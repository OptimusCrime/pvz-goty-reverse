"""Bench for copying pictures pixel by pixel (framework/graphics/blit_*.cpp): pictures in memory from pixels and from numbers of colours, and surfaces of every layout that are ours in place of the card's.

The pictures are small and lie in runs of alike pixels, so that a case is quick and still meets clear, solid and black ones."""
import random, struct

PREFIX = "game/blit_"
INTERFACE = 0x3A0  # of the program
RED_ON_TOP = 0x731CCA
LAYOUTS = ((32, 0xFF0000, 0xFF00, 0xFF), (16, 0xF800, 0x7E0, 0x1F), (16, 0x7C00, 0x3E0, 0x1F), (16, 0xF00, 0xF0, 0xF), (16, 0x1F, 0x7E0, 0xF800), (32, 0xFF, 0xFF00, 0xFF0000))
WIDE, HIGH = 22, 17  # of the grounds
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
        self.b, self.m = b, b.m; m = b.m; self.rng = r = random.Random(7); b.fixed = getattr(b, "fixed", set()); b.silent = getattr(b, "silent", set()); self.answer = m.alloc(4)
        app = m.app; m.write(app + 0x11D, bytes(min(i, 255) for i in range(512))); m.put(0x7AACA8, 255, 255, 255, 255)
        for at in (0x69FD92, 0x68EAD7): self.quiet(at, lambda x: (self.note(f"new {x.arg(0):#x}"), x.ret(x.alloc(max(x.arg(0), 1)))))
        for at in (0x69FD0A, 0x6A00DB): self.quiet(at, lambda x: (self.note(f"free {x.arg(0):#x}"), x.ret(0)))
        for at, what in ((0x5E0C30, "known"), (0x5E0CC0, "forgotten"), (0x5E0DD0, "no 3D"), (0x564F20, "surface known"), (0x564FA0, "surface forgotten")): self.quiet(at, lambda x, what=what: (self.note(f"{what} {x.arg(0):#x} by {x.ecx:#x}"), x.ret(0, 4)))
        self.quiet(0x56CCF0, lambda x: (self.note(f"recover {x.arg(0):#x} by {x.ecx:#x}"), x.ret(x.u32(self.answer) & 1, 4)))
        self.interfaces = [self.interface(k) for k in LAYOUTS]; m.put(app + INTERFACE, self.interfaces[0])
        self.sources = [self.picture(w, h, clear, half, numbered) for w, h in ((14, 11), (9, 8), (1, 6)) for clear, half in ((0, 0), (1, 0), (1, 1)) for numbered in (0, 1)]
        self.long = [self.picture(300, 2, 1, 1, k, 290) for k in (0, 1)]; self.rich = self.picture(20, 15, 1, 1, 0); m.put(m.u32(self.rich + 0x38), *(r.getrandbits(32) for _ in range(300)))
        self.memory = [self.picture(WIDE, HIGH, clear, half, 0, r.choice((3, 9))) for clear, half in ((0, 0), (0, 0), (1, 0), (1, 1), (1, 1))]
        self.surfaces = [self.surface(i) for i in range(len(LAYOUTS))]
        self.part, self.clip, self.colour, self.numbers, self.pixels, self.rows = (m.alloc(n) for n in (0x20, 0x20, 0x20, 0x200, 0x1000, 0x100)); m.write(self.pixels, r.randbytes(0x1000)); m.write(self.numbers, r.randbytes(0x200)); self.empty = m.alloc(0x100); m.call(0x5A1030, ecx=self.empty)  # a picture of the plain kind, without pixels
        self.kept = [m.alloc(0x500) for _ in range(5)]; [m.write(a, r.randbytes(0x500)) for a in self.kept]
        b.places |= {"MemoryPicture*": self.memory + self.sources, "SurfacePicture*": self.surfaces, "Picture*": self.sources, "Rect*": [self.part], "Colour*": [self.colour], "ScreenInterface*": self.interfaces, "void*": [app], "CoveredRow*": [self.rows], "std::uint8_t*": [self.numbers], "std::uint32_t*": [self.pixels]}
    def note(self, text): self.b.outside.append(text)
    def quiet(self, at, act): self.m.replace(at, act); self.b.silent.add(self.m.stand_ins[at])
    def stub(self, act): code = self.m.alloc(16); self.quiet(code, act); return code
    def interface(self, layout):
        m = self.m; bits, *masks = layout; dd = m.alloc(0xD80); m.put(dd + 4, bits, *masks, *map(wide, masks), *map(low, masks), m.app); m.put(dd + 0x30, m.alloc(0x10))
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
        com, table = m.alloc(8), m.alloc(0x90); m.put(com, table); m.put(a + 0x70, com)
        def lock(x): d = x.arg(2); self.note(f"lock {com:#x} {x.arg(3):#x}"); x.put(d + 0x10, pitch); x.put(d + 0x24, at); x.put(d + 0x54, bits, *masks); x.ret(0, 20)
        for slot, fn in ((25, lock), (32, lambda x: (self.note("unlock"), x.ret(0, 8))), (2, lambda x: (self.note("let go"), x.ret(0, 4))), (1, lambda x: (self.note("held"), x.ret(1, 4)))): m.put(table + 4 * slot, self.stub(fn))
        return a
    def case(self, pokes, rng, name, exact, give, args):
        pokes.clear(); some = lambda *v: rng.choice(v); m = self.m; get = m.u32
        for k in [k for k in pokes]: del pokes[k]
        def real(argument, v): low_, high = struct.unpack("<II", struct.pack("<d", v)); give(argument, low_); give(argument + " high", high)
        i = rng.randrange(len(LAYOUTS)); surface = name.startswith("DDImage"); ground = self.surfaces[i] if surface else rng.choice(self.memory); pokes[m.app + INTERFACE, 4] = self.interfaces[i]; pokes[RED_ON_TOP, 1] = LAYOUTS[i][3] < LAYOUTS[i][2] < LAYOUTS[i][1]
        source = rng.choice(self.sources) if rng.random() < .96 else rng.choice(self.long) if name.endswith(("Data", "Bits")) else rng.choice(self.sources); w, h = get(source + 0x24), get(source + 0x28)
        give("ground", ground); give("source", source if rng.random() < .97 else self.empty); give("part", self.part); give("where", self.part); give("clip", self.clip); give("colour", self.colour); give("mode", some(0, 1, 0, 1, 2)); give("app", m.app); give("screen", self.interfaces[i])
        sw, sh = rng.randint(1, w), rng.randint(1, h); sx, sy = rng.randint(0, w - sw), rng.randint(0, h - sh); x, y = rng.randint(0, max(0, WIDE - sw)), rng.randint(0, max(0, HIGH - sh))
        for k, v in enumerate((sx, sy, sw, sh)): pokes[self.part + 4 * k, 4] = v
        give("x", x); give("y", y); grey = some(200, 160, rng.randrange(256)); c = some([255] * 4, [255] * 4, [255, 255, 255, rng.randrange(1, 255)], [grey, grey, grey, 255], [grey, grey, grey, some(0, rng.randrange(1, 256))], [rng.randrange(256) for _ in range(4)], [grey, 100, 100, some(255, 90)], [grey, grey, 100, some(255, 90)])
        for k, v in enumerate(c): pokes[self.colour + 4 * k, 4] = v
        if name == "MemoryImage_Clear": give("ground", rng.choice(self.memory + self.surfaces)); pokes.update({(p + 0x75, 1): some(0, 1) for p in self.surfaces})
        if name.endswith(("FillRect", "ClearRect")):
            for k, v in enumerate((rng.randint(0, 12), rng.randint(0, 9), rng.randint(0, 10), rng.randint(0, 8))): pokes[self.part + 4 * k, 4] = v
        if "ScanLines" in name:
            for k in range(3):
                for j, v in enumerate((rng.randint(2, 9), rng.randint(2, 9), rng.randint(0, 9))): pokes[self.rows + 12 * k + 4 * j, 4] = v
            for k in range(0, 0x100, 4): pokes[self.numbers + k, 4] = some(0, 0xFFFFFFFF, rng.getrandbits(32), 0xFF00FF80)
            give("rows", self.rows); give("count", rng.randint(0, 3)); give("covers", self.numbers); give("coverX", some(0, 1, 2)); give("coverY", some(0, 1, 2)); give("coverWidth", some(12, 14))
        if "Line" in name and "Scan" not in name:
            whole = rng.random() < .6; place = lambda n: float(rng.randint(0, n - 1)) if whole else rng.uniform(0, n - 1); xs, ys = [place(WIDE) for _ in "ab"], [place(HIGH) for _ in "ab"]
            if rng.random() < .15: xs[1] = xs[0]
            if rng.random() < .15: ys[1] = ys[0]
            for argument, v in zip(("startX", "startY", "endX", "endY"), (xs[0], ys[0], xs[1], ys[1])): real(argument, v)
        if any(arg == "picture" for _, arg in args): self.life(pokes, rng, name, give, rng.choice(self.surfaces if name.endswith("_Palletize") and rng.random() < .1 else [ground] if surface or name.endswith("_Palletize") and rng.random() < .1 else self.sources + self.memory + [*self.long, self.rich]))
    def life(self, pokes, rng, name, give, a):
        """A picture on its own: with this or that of what it keeps."""
        m = self.m; some = lambda *v: rng.choice(v); size = m.u32(a + 0x24) * m.u32(a + 0x28); give("picture", self.empty if "Copy" in name else a); give("how", some(0, 1, 2, 3)); give("other", rng.choice(self.sources + self.memory)); give("hasClearPixels", some(0, 1)); give("isPartlyClear", some(0, 1)); give("changesOften", some(0, 1)); give("commits", some(0, 1))
        both = [a] + [self.b.places["MemoryPicture*"][0]] * 0; pokes[self.answer, 4] = some(0, 1)
        for p in {a, *(self.sources + self.memory if "Copy" in name else ())}:
            for at in range(0x50, 0x56): pokes[p + at, 1] = some(0, 0, 1)
            pokes[p + 0x64, 1] = some(0, 1, 1); pokes[p + 0x40, 4] = some(0, 0, self.kept[0]); pokes[p + 0x44, 4] = rng.randrange(8)
            if m.u32(p + 0x24) * m.u32(p + 0x28) <= 0x140:
                if rng.random() < .3: pokes[p + 0x58, 4] = self.kept[1]
                if rng.random() < .3 and "Copy" not in name or "Copy" in name: pokes[p + 0x5C, 4], pokes[p + 0x60, 4] = some(0, self.kept[2]), some(0, self.kept[3])
                if rng.random() < .3: pokes[p + 0x38, 4] = 0; pokes[p + 0x48, 4] = pokes[p + 0x4C, 4] = 0
        for p in self.surfaces: pokes[p + 0x75, 1] = some(0, 0, 0, 1)  # not to be locked
        pokes[m.u32(m.app + INTERFACE) + 0x38, 1] = some(0, 1); pokes[(pokes[m.app + INTERFACE, 4]) + 0x38, 1] = some(0, 1)
        same = rng.random() < .4; give("bits", self.pixels if rng.random() < .85 else pokes.get((a + 0x38, 4), m.u32(a + 0x38))); give("width", m.u32(a + 0x24) if same else rng.randint(0, 14)); give("height", m.u32(a + 0x28) if same else rng.randint(0, 12))
        if name.endswith("SetBits") and size > 0x400: give("width", 3)
