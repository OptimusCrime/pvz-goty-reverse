"""Bench for the drawing of the framework (game/graphics_*.cpp, font_*, direct3d_*, directdraw_*): canvases, pictures and fonts made by hand.
Pictures and fonts are stand-ins that note what they are asked, with the rectangles and colours behind the addresses; nothing is drawn."""
import struct
from survey import IMG
from brief import offset
from emuwidgets import checks as asserts

PREFIXES = ("game/graphics_", "game/font_", "game/direct3d_", "game/directdraw_")
AREA = (0x561EA0, 0x5BD100), (0x5C8330, 0x5C9800), (0x5F6B40, 0x5F6D90)
f32 = lambda v: struct.unpack("<I", struct.pack("<f", v))[0]
f64 = lambda v: struct.unpack("<II", struct.pack("<d", v))
# What a picture is asked, by place in its table: p an address or number as it is, r a rectangle, c a colour, m a matrix, d two words, b a byte
PICTURE = {0: "p", 4: "ppccpppb", 8: "rcp", 0xC: "rcp", 0x10: "r", 0x14: "ddddcp", 0x18: "ddddcp", 0x1C: "ppcp", 0x20: "ppppppppp", 0x24: "ppprcp", 0x28: "ppprrcp", 0x2C: "ppprrcpdpp", 0x30: "prrrcpb", 0x34: "pppmrcprb", 0x38: "ppprcpppb", 0x3C: "ppprcp", 0x40: "prrrcpb"}
SIZES = {"r": 16, "c": 16, "m": 36}

def checks(lines):
    """Ways the compiler has left that nothing can take."""
    out = asserts(lines); text = [f"{y.mnemonic} {y.op_str}" for y in lines]; way = lambda y: f"{y.address:#x}->{int(y.op_str, 16):#x}"
    for i, y in enumerate(lines):
        if y.mnemonic == "je" and i > 2 and text[i - 1].startswith("cmp e") and text[i - 2].startswith("lea e") and text[i - 3].startswith("lea e") and "[ebp" in text[i - 2] and "[ebp" in text[i - 3]: out[way(y)] = "the addresses of two variables of its own are never the same"
        if y.mnemonic == "je" and i > 1 and text[i - 1].startswith("and e") and text[i - 1].endswith(", 1") and text[i - 2].endswith(", 1") and text[i - 2].startswith("mov e"): out[way(y)] = "the compiler's constant: 1 and 1"
        if y.mnemonic == "jne" and i and text[i - 1].startswith("xor") and len(set(lines[i - 1].op_str.split(", "))) == 1: out[way(y)] = "the compiler's constant: register set to 0 right before"
        if y.mnemonic == "call" and y.op_str == "0x69fd92":  # call new, then a look whether there is memory
            for k in range(i + 1, min(i + 10, len(lines))):
                if lines[k].mnemonic == "je": out[way(lines[k])] = "new ends the program when there is no memory left; it never gives nothing"; break
                if lines[k].mnemonic == "call": break
    return out

class Drawing:
    def __init__(self, b):
        self.b, self.m = b, b.m; m = b.m; b.silent = getattr(b, "silent", set()); b.fixed = getattr(b, "fixed", set())
        for at in [a for a in m.stand_ins if any(x <= a < y for x, y in AREA)]:  # the level has some of its own for this area: here the original's are wanted
            m.write(at, IMG[offset(at):offset(at) + 5]); del m.actions[m.stand_ins.pop(at)]
        for a in (0x6D3F40, 0x6D4020): m.call(a)  # colours set when the program starts
        self.letters = m.alloc(4); self.answer = m.alloc(4)
        self.table = self.functions(PICTURE); self.images = [m.alloc(0x100) for _ in range(5)]
        for a in self.images: m.write(a, bytes(0x100)); m.put(a, self.table); m.put(a + 0x20, 15)
        self.quiet(0x6C0C00, lambda x: x.ret(x.arg(0) if x.arg(0) in self.images[2:] else 0))  # is it a picture of the card's side?
        fonts = {0: ("delete", 4), **{at: ("asked", 0) for at in range(4, 0x1C, 4)}, 0x20: ("letter", 4), 0x24: ("letter", 8)}
        table = m.alloc(0x80); self.fonts = [m.alloc(0x40) for _ in range(3)]
        for a in self.fonts: m.put(a, table, 11, 2, 17, 3)
        def width(x): t = self.text(x.arg(0)); self.note(f"width of {t}"); x.ret(self.wide(t), 4)
        def asked(x, at, pop): self.note(f"font {at:#x}({', '.join(f'{x.arg(i) & 255:#x}' for i in range(pop // 4))})"); x.ret(x.i32(x.ecx + 4 + (at // 4 % 4) * 4) if pop == 0 else self.wide(bytes([x.arg(0) & 255])), pop)
        def write(x): self.note(f"write {self.shown(x.arg(0))} {x.i32(x.esp + 8)} {x.i32(x.esp + 12)} {self.text(x.arg(3))} {x.read(x.arg(4), 16).hex()} {x.read(x.arg(5), 16).hex()}"); x.ret(0, 24)
        for at, (_, pop) in fonts.items(): m.put(table + at, self.stub(lambda x, at=at, pop=pop: asked(x, at, pop)))
        m.put(table + 0x1C, self.stub(width)); m.put(table + 0x28, self.stub(write)); b.fixed |= {table + at for at in range(0, 0x80, 4)}
        self.canvases = []
        for depth in (0, 0, 1, 3):
            g = m.alloc(0x80); m.write(g, bytes(0x80)); m.call(0x59E760, self.images[0], ecx=g); m.put(g + 0x40, self.fonts[0])
            for i in range(depth): m.put(g + 8, 10.0 * i); m.call(0x59E8F0, ecx=g)
            self.canvases.append(g); b.fixed |= {g + 0x5C, g + 0x70, g + 0x74, g}
        self.texts = [m.alloc(0x40) for _ in range(3)]; self.rooms = [m.alloc(0x80) for _ in self.texts]; self.rects = [m.alloc(0x20) for _ in range(4)]; self.colours = [m.alloc(0x10) for _ in range(4)]; self.numbers = [m.alloc(0x40) for _ in range(6)]
        self.animations = [m.alloc(0x40) for _ in range(4)]
        for a, (delays, cells) in zip(self.animations, ((0, 0), (3, 0), (1, 4), (6, 9))):
            m.call(0x5A1340, ecx=a)
            for row, n in ((a + 0xC, delays), (a + 0x24, cells)): n and m.call(0x5BEF90, n, 1, ecx=row)
        self.shared = [m.alloc(8) for _ in range(2)]; self.references = [m.alloc(0x10) for _ in range(3)]
        any_ = {"Image*": self.images, "Graphics*": self.canvases, "GraphicsState*": [g + 4 for g in self.canvases], "Font*": self.fonts, "Text*": self.texts, "Rect*": self.rects, "Colour*": self.colours, "ColourRGB*": self.colours, "int*": self.numbers, "double*": self.numbers, "PointF*": self.numbers, "Matrix3*": self.numbers, "Vector3*": self.numbers, "RectDouble*": self.numbers,
                "AnimInfo*": self.animations, "SharedImage*": self.shared, "SharedImageRef*": self.references, "NativeDisplay*": self.numbers, "FillLine*": self.numbers, "void*": self.numbers}
        b.places |= any_; b.fixed |= {self.table + at for at in range(0, 0x100, 4)} | set(self.images) | set(self.fonts) | {a + at for a in self.texts for at in range(0, 0x1C, 4)} | {a + at for a in self.images for at in range(8, 0x24, 4)}
        b.fixed |= {a + at for a in self.animations for at in (*range(0xC, 0x24, 4), *range(0x24, 0x3C, 4))}
    # stand-ins
    def note(self, text): self.b.outside.append(text)
    def quiet(self, at, act): self.m.replace(at, act); self.b.silent.add(self.m.stand_ins[at])
    def stub(self, act): code = self.m.alloc(16); self.quiet(code, act); return code
    def shown(self, v): return "stack" if 0x0F000000 <= v < 0x0F100000 else f"{v:#x}"
    def text(self, a): m = self.m; n = m.u32(a + 0x14); return m.read(m.u32(a + 4) if m.u32(a + 0x18) > 15 else a + 4, n) if n < 4096 else b"?"
    def wide(self, letters): return sum(4 + c % 5 for c in letters) + self.m.i32(self.letters)
    def functions(self, places):
        """A table whose functions note their arguments."""
        table = self.m.alloc(0x100); [self.m.put(table + at, self.stub(lambda x, at=at, how=how: self.asked(x, at, how))) for at, how in places.items()]; return table
    def asked(self, x, at, how):
        out, i = [], 0
        for k in how:
            v = x.arg(i); i += 1
            if k == "d": out.append(x.read(x.esp + 4 * i, 8).hex()); i += 1
            elif k == "b": out.append(v & 255)
            elif k in SIZES and v: out.append(x.read(v, SIZES[k]).hex())
            else: out.append(self.shown(v))
        self.note(f"picture {x.ecx:#x} {at:#x} {out}"); x.ret(x.u32(self.answer), 4 * i)
    # cases
    def case(self, pokes, rng, name, exact, give, args):
        m = self.m; b = self.b
        for k in [k for k in pokes if k[0] in b.fixed]: del pokes[k]
        near = lambda: rng.choice((0, 0, 1, -1, 5, rng.randrange(-40, 60), rng.randrange(-300, 900)))
        side = lambda: rng.choice((0, 1, 2, 3, 7, rng.randrange(1, 40), rng.randrange(1, 200), 800, -3)); put = lambda at, *values: pokes.update({(at + 4 * i, 4): (f32(v) if isinstance(v, float) else v & 0xFFFFFFFF) for i, v in enumerate(values)})
        part = lambda: rng.choice((0.0, 0.0, .5, 1.0, -1.0, .25, rng.uniform(-20, 40), float(near())))
        for a in self.images: put(a + 0x24, rng.randrange(1, 200) if rng.random() < .8 else 800, rng.randrange(1, 200) if rng.random() < .8 else 600, rng.randrange(1, 6), rng.randrange(1, 6)); put(a + 0x34, rng.choice((0, *self.animations))); put(a + 0x6C, m.app + 0x700, rng.randrange(2))
        put(m.app + 0x738, rng.randrange(2)); put(m.app + 0x768, rng.randrange(2)); put(self.answer, rng.getrandbits(32)); put(self.letters, rng.choice((0, 0, 0, 0, 1, -30)))
        for g in self.canvases:
            put(g + 4, rng.choice(self.images)); put(g + 8, part(), part(), *((1.0, 1.0) if rng.random() < .6 else (rng.choice((1.0, .5, 2.0, rng.uniform(.1, 3))), rng.choice((1.0, .5, 1.3)))), part(), part()); put(g + 0x20, near(), near(), side(), side())
            if rng.random() < .5: put(g + 0x20, -200, -200, 1200, 1100)
            put(g + 0x30, *(rng.randrange(256) for _ in range(3)), rng.choice((255, 255, 0, 128, 1))); put(g + 0x40, rng.choice((*self.fonts, *self.fonts, 0)) if name == "Graphics_DrawString" else rng.choice(self.fonts), rng.randrange(2)); pokes.update({(g + at, 1): rng.randrange(2) for at in range(0x48, 0x4D)}); pokes[g + 0x4A, 1] = int(rng.random() < .8)
        for f in self.fonts: put(f + 4, rng.randrange(20), rng.randrange(5), rng.randrange(25), rng.randrange(-2, 6))
        for r in self.rects: put(r, *((near(), near(), side(), side()) if rng.random() < .3 else (rng.randrange(3), rng.randrange(3), rng.randrange(0, 60), rng.randrange(0, 60)) if rng.random() < .8 else (0, 0, 800, 600)))
        for c in self.colours: put(c, *(rng.choice((0, 255, rng.randrange(256), rng.choice((0, 1, 256)))) for _ in range(4)))
        if rng.random() < .4: other = rng.choice(self.colours); [pokes.update({(c + 4 * i, 4): pokes[other + 4 * i, 4]}) for c in self.colours for i in range(4) if rng.random() < .9]
        reals = name in ("Graphics_ClipLine", "RectDouble_Intersection")
        for a in self.numbers: put(a, *(v for _ in range(8) for v in f64(rng.uniform(-60, 200) if rng.random() < .7 else rng.choice((0.0, 5.0, -4.0, 30.0))))) if reals else put(a, *(part() for _ in range(9))) if name.startswith(("Matrix", "Vector")) else put(a, *(rng.randrange(-5, 60) for _ in range(9)))
        for t, room in zip(self.texts, self.rooms):
            letters = b"".join(rng.choice((b"a", b"W", b"it ", b" ", b"  ", b"word", b"\n", b"^", b"^^", b"^ffAA09^", b"^oldclr^", b"^12", b"^oops!!^", b"^0zZ@Gg^", b"end")) for _ in range(rng.choice((0, 1, 3, 8, 15))))[:100]; words = letters.ljust(104, b"\0"); long = len(letters) > 15 or rng.random() < .2
            put(t, 0, *((room, 0, 0, 0) if long else struct.unpack("<4I", words[:16])), len(letters), 111 if long else 15); long and put(room, *struct.unpack("<26I", words))
        for s in self.shared: put(s, rng.choice(self.images), rng.choice((1, 1, 2, 0)))
        for r in self.references: put(r, rng.choice((0, *self.shared)), rng.choice((0, *self.images))); pokes[r + 8, 1] = rng.randrange(2)
        for a in self.animations: put(a, rng.randrange(4), rng.choice((0, 1, 7, -2)), rng.randrange(-1, 9)); put(a + 0x3C, rng.randrange(50))
        for word in ("x", "y"): give(word, f32(part()) if {n: k for k, n in args}.get(word) == "float" else near())
        for word in ("width", "height"): give(word, side())
        for word in ("x1", "y1", "x2", "y2"): give(word, near()) if name == "Graphics_DrawLine" else None
        for word in ("scaleX", "scaleY", "originX", "originY"): give(word, f32(part()))
        give("column", rng.randrange(-1, 7)); give("row", rng.randrange(-1, 7)); give("cell", rng.randrange(0, 30)); give("mode", rng.randrange(2)); give("how", rng.randrange(4)); give("align", rng.choice((-1, 0, 1, 2))); give("count", rng.randrange(0, 4)); give("packed", rng.getrandbits(32) if rng.random() < .7 else rng.getrandbits(24))
        give("from", rng.choice(self.canvases)) if name == "Graphics_ConstructCopy" else None; give("shared", rng.choice((0, *self.shared))); give("cells", rng.randrange(-1, 9)); give("firstDelay", rng.randrange(-1, 5)); give("lastDelay", rng.randrange(-1, 5)); give("delay", rng.randrange(9)); give("firstColour", rng.choice((-1, 0, 0x123456, -1 << 24))); give("lineHeight", rng.choice((-1, 12, 20)))
        if name == "AnimInfo_SetPerFrameDelay": give("cell", rng.randrange(0, 9))
        if "Text*" in {k.replace("const ", "") for k, _ in args}:
            t = rng.choice(self.texts); size = pokes[t + 0x14, 4]; give("text", t); start = rng.randrange(size + 1) if name.startswith("Graphics_WriteString") else 0; give("from", start); give("length", rng.choice((-1, size, size - start, size + 3, rng.randrange(size + 1)))); give("end", rng.choice((-1, size, rng.randrange(size + 1))))
            if "Wrapped" in name: give("width", rng.choice((10, 30, 60, 120, 400))); give("place", self.rects[0]); put(self.rects[0] + 8, rng.choice((10, 30, 60, 120)))
            for word, room in (("widest", 0), ("lastWidth", 1)): give(word, rng.choice((0, self.numbers[room]))); put(self.numbers[room], rng.choice((0, 0, 20, -500)))
            give("lastColour", rng.choice((0, *self.colours)))
