"""Bench for the drawing of the framework (game/graphics_*.cpp, font_*, direct3d_*, directdraw_*): canvases, pictures and fonts made by hand.
Pictures and fonts are stand-ins that note what they are asked, with the rectangles and colours behind the addresses; nothing is drawn."""
import random
import struct
from unicorn import UC_HOOK_CODE
from survey import IMG
from brief import offset
from emuwidgets import checks as asserts
import emushared, emusurfaces, emutester

PREFIXES = ("game/graphics_", "game/font_", "game/direct3d_", "game/directdraw_")
AREA = (0x561EA0, 0x5BD100), (0x5C8330, 0x5C9800), (0x5F6B40, 0x5F6D90)
f32 = lambda v: struct.unpack("<I", struct.pack("<f", v))[0]
f64 = lambda v: struct.unpack("<II", struct.pack("<d", v))
# What a picture is asked, by place in its table: p an address or number as it is, r a rectangle, c a colour, m a matrix, d two words, b a byte
PICTURE = {0: "p", 4: "ppccpppb", 8: "rcp", 0xC: "rcp", 0x10: "r", 0x14: "ddddcp", 0x18: "ddddcp", 0x1C: "ppcp", 0x20: "ppppppppp", 0x24: "ppprcp", 0x28: "ppprrcp", 0x2C: "ppprrcpdpp", 0x30: "prrrcpb", 0x34: "pppmrcprb", 0x38: "ppprcpppb", 0x3C: "ppprcp", 0x40: "prrrcpb"}
SIZES = {"r": 16, "c": 16, "m": 36}

CARD = ("D3DInterface_", "DDInterface_", "D3DTest", "TextureData_", "VertexList_")
LONG = ("ImageFont_DrawStringEx", *(n for n in emutester.OURS if "Test" in n[10:] or n.endswith(("_Init", "BackPicture"))))  # a text of more letters than a font can keep
FEW = {"D3DTester_" + n: 40 if n == "TestAll" else 80 for n in ("TestAll", "TestAlpha", "TestAdditive", "TestAlphaAdditive", "TestModulated", "TestClip")}  # they paint and compare whole pictures
WIDE = ("FontData_HandleCommand",)  # so many commands that it gets four times as long
# Objects of DirectX by kind: place in the table -> words taken off, the object's own address among them
DEVICE = {0: 3, 8: 1, 0xC: 2, 0x10: 3, 0x14: 1, 0x18: 1, 0x20: 3, 0x28: 7, 0x34: 2, 0x50: 3, 0x64: 6, 0x8C: 3, 0x94: 4}; SURFACE = {0: 3, 8: 1, 0x14: 6, 0x44: 2, 0x58: 2, 0x64: 5, 0x68: 2, 0x7C: 2, 0x80: 2}
DRAW = {0: 3, 8: 1, 0x14: 5, 0x18: 4, 0x50: 3}; DIRECT3D = {0: 3, 8: 1, 0x10: 4, 0x18: 4}; PALETTE = {8: 1, 0x10: 5}; DRAW |= emusurfaces.DRAW | {4: 1, 0x5C: 4, 0x6C: 3}; SURFACE |= emusurfaces.SURFACE
FONTS = ("ImageFont_", "FontData_", "SysFont_", "FontLayer_", "ActiveFontLayer_", "CharData_")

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
        self.make_fonts(); self.make_card(); b.fixed |= {a for x, y in self.kept for a in range(x, y, 4)}
        for c in self.cards:  # who is whose neighbour in the set of pictures, and the marks beside that: a tree with others can not be
            nodes = [m.u32(c + 0x58)]
            for n in nodes: nodes += [k for k in (m.u32(n), m.u32(n + 4), m.u32(n + 8)) if k not in nodes]
            b.fixed |= {n + at for n in nodes for at in (0, 4, 8, 0x10, 0x11)}
    def make_fonts(self):
        """Fonts of pictures, made by the original's own functions: layers with letters, pairs and tags; what they draw in their size is made too."""
        b, m = self.b, self.m; begin = m.top; name = lambda t: self.string(t)
        self.extra = {0x50: "", 0x54: "", 0x68: "", 0x78: "pp", 0x7C: "", 0x80: "bb", 0x88: ""}; self.made = self.functions({**PICTURE, **self.extra}); self.bits = m.alloc(0x8000)
        def picture(x): a = x.ecx; x.put(a, self.made); x.put(a + 0x20, 15); x.put(a + 0x30, 1, 1); x.ret(a, 4)
        self.quiet(0x5ABE60, picture); self.quiet(0x5E0850, lambda x: (self.note(f"copy of {x.arg(0):#x}"), x.ret(self.images[1], 4))[1])
        self.fonts2, self.datas, self.layers, self.shapes, self.actives, answer = [], [], [], [], [], m.alloc(0x40)
        for number in range(3):
            f = m.alloc(0x68); m.write(f, bytes(0x68)); m.call(0x5A7970, ecx=f); data = m.u32(f + 0x14); m.write(data + 0x88, b"\1"); m.put(data + 0x90, m.app); m.put(data + 0x94, 12); m.put(f + 0x18, 12); m.write(f + 0x34, bytes(2)); m.write(f + 0x60, bytes(1))
            for tag in ("ONE", "WORD")[:number]: m.call(0x529630, name(tag), ebx=f + 0x1C)
            for a, z in (b"wW", b"dt"): p = m.alloc(4); m.write(p, bytes((a, z))); m.call(0x5BE1D0, answer, p, ecx=data + 0x98)
            for k in range(3):
                fresh = m.alloc(0x110); m.call(0x5A1B30, data, ecx=fresh); m.call(0x5C1300, m.u32(data + 0xB8), m.u32(data + 0xCC), fresh, ecx=data + 0xB8); layer = m.u32(m.u32(data + 0xCC) + 4) + 8
                for tags, at in ((((), ("ONE",), ("WORD", "ONE"))[k], 0x40), (((), ("WORD",), ("A",))[k], 0x58)): [m.call(0x529630, name(t), ebx=layer + at) for t in tags]
                for i, c in enumerate(b"aWit rd"[:7 - k]):
                    shape = m.call(0x5A1FE0, c, ecx=layer); m.put(shape, 9 * i, 0, 9 if i != 5 else 0, 12); m.put(shape + 0x10, i % 3 - 1, k and i % 2, ); m.put(shape + 0x38, 7 + i, (0, 5, -200, 200)[i % 4]); self.shapes.append(shape)
                    for other in (b"aW", b"i", b"")[i % 3]: p = m.alloc(8); m.put(p, other, other % 5 - 3); m.call(0x5BD8E0, answer, p, ecx=shape + 0x18)
                p = m.alloc(0x20); m.write(p, m.read(name(("A", "END", "IT ")[k]), 0x1C)); m.put(p + 0x1C, layer); m.call(0x5BE640, answer, p, ecx=data + 0xD4); m.put(layer + 0xB4, self.images[k]); self.layers.append(layer)
            element = m.alloc(0x28); m.call(0x60FB10, name("some value"), ecx=element); p = m.alloc(0x20); m.write(p, m.read(name("WORD"), 0x1C)); m.put(p + 0x1C, element); m.call(0x5BE640, answer, p, ecx=data + 0x68)
            p = m.alloc(0x20); m.write(p, m.read(name("EMPTY"), 0x1C)); m.put(p + 0x1C, 0); m.call(0x5BE640, answer, p, ecx=data + 0x68)
            m.call(0x5A7F10, ecx=f); m.write(f + 0x35, b"\1"); node = m.u32(m.u32(f + 0x4C))
            while node != m.u32(f + 0x4C): self.actives.append(node + 8); node = m.u32(node)
            self.fonts2.append(f); self.datas.append(data)
        self.many = m.alloc(1500); m.write(self.many, b"aWit" * 375); self.tags = [name(t) for t in ("one", "ONE", "Word", "WORD", "none")]; self.rooms2 = [m.alloc(0x130) for _ in range(4)]; self.places = [m.alloc(0x1C) for _ in range(2)]; self.elements = [m.alloc(0x28) for _ in range(3)]
        for a in self.places: m.call(0x55E3F0, ecx=a)
        self.make_descriptions(); self.make_windows(); self.cache = emushared.Shared(self); self.cache.fonts(self.fonts2)
        self.kept = [(begin, m.top)]; places = b.places; m.write(self.rooms2[0], bytes(0x130))
        places |= {"ImageFont*": self.fonts2, "FontData*": self.datas, "FontLayer*": self.layers, "CharData*": self.shapes, "NamedChar*": [a - 4 for a in self.shapes], "ActiveFontLayer*": self.actives, "RectList*": self.places, "Element*": self.elements, "FontLayer**": self.numbers,
                   "CharMap*": [a + 0x70 for a in self.layers], "PlaceMap*": [a + 0x10 for a in self.actives], "LetterMap*": [a + 0x98 for a in self.datas], "LayerMap*": [a + 0xD4 for a in self.datas]}
    def make_descriptions(self):
        """Lines of a font's description, read by the original's own parser: for each command some that are right and some that are not. Its files are only noted."""
        m = self.m; u32 = lambda a: struct.unpack("<I", IMG[offset(a):offset(a) + 4])[0]
        layer = ("a", "a", "End", "a", "nothing", "(a)"); number = ("5", "12", "-3", "0x7F", "0", "1", "x", "(1)"); words = ("(b, C)", "('one')", "()", "7", "(b, (c))"); letters = ("('a', 'W', 'i')", "(a, W, i)", "('a', 'no', 'i')", "('a', 'W')", "(t)", "()", "nothing"); numbers = ("(5, 6, 7)", "(4, 0, -2)", "(9)", "()", "x", "(1, 2)")
        places = ("((0, 0, 3, 4), (5, 0, 4, 4), (9, 0, 2, 2))", "((0, 0, 3, 4), ('p', 'q'), (9, 0, 2, 2))", "((0, 0, 3, 4), (5, 0, 4), (9, 0, 2, 2))", "((-1, 0, 3, 4), (5, 0, 4, 4), (9, 0, 2, 2))", "((0, -1, 3, 4), (5, 0, 4, 4), (9, 0, 2, 2))", "((0, 0, 3, 4), (5, 0, 4000, 4), (9, 0, 2, 2))", "((0, 0, 3, 4000), (5, 0, 4, 4), (9, 0, 2, 2))", "((1, 2, 3, 4))", "(x, y, z)", "x"); points = ("((1, 2), (3, 4), (-5, 6))", "((1, 2), ('p', 'q'), (5, 6))", "((1, 2), (3, 4, 5), (5, 6))", "((1, 2), (3, 4, 5), (x, y))", "((3, 4))", "x"); colours = ("(0.5, 1, 0.25, 1)", "(1, 1, 1, 1)", "0x80FF4020", "-1", "x", "(1, 1, 1, 1, 'x')")
        shapes = ((0x6FD9A8, (("new", "word", "Empty", "'q'", "5", "(a)"), ("5", "word", "empty", "(1, word)", "(1, 2)", "(1, (word, 3))", "(1, nothing)"))), (0x6FD9B0, (("row", "word", "empty", "(a)"), ("(1, 2, 3, 4)", "(1, 2, 3, 4)", "(1, 2)", "x"), ("(3, 4, 5)", "()", "x"))), (0x6FD9C8, (number,)), (0x6FD9DC, (letters, letters)),
                  (0x6FD9E8, (("fresh", "a", "END", "(a)"),)), (0x6FDA0C, (("fresh", "a", "(a)"), layer)), (0x6FDA1C, (layer, words)), (0x6FDA30, (layer, words)), (0x6FDA44, (layer, number, number)), (0x6FDA78, (layer, ("picture", "'a folder/picture'", "word", "(1, 2)"))), (0x6FDAAC, (layer, number)), (0x6FDAC0, (layer, colours)), (0x6FDAD4, (layer, colours)),
                  *((a, (layer, number)) for a in (0x6FDA54, 0x6FDA68, 0x6FDAE8, 0x6FDAF8, 0x6FDB10, 0x6FDB50, 0x6FDBD4, 0x6FDC0C)), (0x6FDB2C, (layer, ("(1, 2)", "(-3, 4)", "(1)", "x"))), (0x6FDB3C, (layer, letters, numbers)), (0x6FDB60, (layer, letters, places)), (0x6FDBA8, (layer, letters, points)), (0x6FDBBC, (layer, ("('aW', 'Wi', 'it')", "('aW', 'x', 'it')", "()", "x"), numbers)),
                  (0x6FDBE8, (layer, letters, numbers)), (0x6FDBFC, (layer, letters, letters)), (0x6FD990, (layer,)))  # the last one is no command
        def read(line):
            wide = m.alloc(0x1C); room = m.alloc(2 * len(line) + 2); m.write(room, line.encode("utf-16le") + b"\0\0"); m.put(wide + 4, room); m.put(wide + 0x14, len(line), len(line) + 8); made = m.alloc(0x20); m.call(0x60FD10, ecx=made); m.call(0x611800, wide, made, 0, 0, ecx=self.datas[0]); self.lines[made] = line; return made
        self.commands, self.lines, self.turn = [], {}, 0
        for at, kinds in shapes:
            word = IMG[offset(at):IMG.index(b"\0", offset(at))].decode().replace(" ", ""); rows = [[k[0] for k in kinds]] + [[k[0] if i != n else v for i, k in enumerate(kinds)] for n, kind in enumerate(kinds) for v in dict.fromkeys(kind) if v != kind[0]]
            self.commands += ([read(" ".join((word, *row))) for row in rows] + [read(word)])
        self.values = [m.u32(m.u32(read(f"x {c}") + 0x14) + 4) for c in colours]
        self.file = m.alloc(0x20); table = m.alloc(0x120); self.program = m.alloc(0x20); m.put(self.program, table); m.put(table + 0x10C, self.stub(self.find_picture)); [m.put(d + 0x90, self.program) for d in self.datas]
        m.put(0x6D52A4, self.stub(lambda x: (self.note(f"box {x.read(x.arg(1), 60).split(bytes(1))[0]} {x.arg(2):#x}"), x.ret(1, 16))[1])); note = lambda text: self.note(text)
        self.quiet(0x611E40, lambda x: (note(f"reads {self.text(x.arg(0))}"), x.ret(1, 4))[1]); self.quiet(0x6A0FA1, lambda x: (note("opens"), x.ret(x.u32(self.file)))[1]); self.quiet(0x6A102F, lambda x: (note("closes"), x.ret(0))[1]); self.quiet(0x6A4B8F, lambda x: x.ret(int(x.u32(self.file + 4) >= x.u32(self.file + 8))))
        def scan(x):
            if x.arg(1) == 0x6FDC6C: x.put(x.arg(2), 4); x.put(x.arg(3), 14); x.ret(2); return
            n = x.u32(self.file + 4); x.put(self.file + 4, n + 1); letter = b"aWq\xe4B\0"[n % 6]; x.write(x.arg(2), bytes((letter, 0))); x.put(x.arg(3), 5 + n); x.ret(2)
        self.quiet(0x6A4B6F, scan)
        # the three bytes between a letter and its number hold what the stack held before: the same for both
        m.u.hook_add(UC_HOOK_CODE, lambda u, at, size, data: getattr(m, "containers_alone", False) or m.u.mem_write(m.arg(1) + 1, bytes(3)), None, 0x5BD8E0, 0x5BD8E0)
    def make_windows(self):
        """What a font of Windows asks it: noted, with the texts and records behind the addresses."""
        m = self.m; note = self.note; words = lambda x, n: [self.shown(x.arg(i)) for i in range(n)]
        def add(slot, name, n, result, more=lambda x: ""): m.put(slot, self.stub(lambda x: (note(f"{name} {words(x, n)} {more(x)}"), x.ret(result(x) & 0xFFFFFFFF if callable(result) else result, 4 * n))[1]))
        letters = lambda at: lambda x: x.read(x.arg(at), 40).split(bytes(1))[0]; add(0x6D52D0, "tools", 1, 0x111); add(0x6D52C8, "tools back", 2, 1); add(0x6D505C, "ability", 2, 120); add(0x6D50D8, "share", 3, lambda x: x.i32(x.esp + 4) * x.arg(1) // x.arg(2)); add(0x6D5058, "font", 14, 0x222, letters(13)); add(0x6D5040, "choose", 2, lambda x: 0x333 + x.arg(1)); add(0x6D503C, "delete", 1, 1)
        add(0x6D5028, "sizes", 2, 1, lambda x: x.put(x.arg(1), *range(17, 31))); add(0x6D5030, "record", 3, 0x3C, lambda x: x.put(x.arg(2), *range(40, 55))); add(0x6D5060, "font like", 1, 0x444, lambda x: x.read(x.arg(0), 0x3C).hex()); add(0x6D52D4, "text", 6, 14, lambda x: (letters(1)(x), x.put(x.arg(3), 1, 2, 60 + x.arg(2), 20))[0])
        self.system = [m.alloc(0x20) for _ in range(2)]; [m.put(f, 0x6FDE8C, 9, 2, 14, 3, 0x555, m.app, i) for i, f in enumerate(self.system)]; self.b.places["SysFont*"] = self.system; self.sections = [m.alloc(4 * 60 * 40) for _ in range(2)]; self.widgets = m.alloc(0x80); empty = m.alloc(0x20); m.call(0x5BF3F0, empty, empty, ecx=empty); self.no_images = struct.unpack("<8I", m.read(empty, 0x20))
        add(0x6D5020, "tools like", 1, 0x7654); add(0x6D5050, "tools gone", 1, 1); add(0x6D5024, "ground", 2, 1); add(0x6D504C, "colour", 2, 0); add(0x6D5038, "writes", 5, 1, letters(3)); add(0x6D502C, "only in", 5, 1); add(0x6D5034, "stock", 1, lambda x: 0x900 + x.arg(0)); add(0x6D52E0, "fills", 3, 1, lambda x: x.read(x.arg(1), 16).hex())
        def section(x): n = x.u32(self.sections[1] + 9596) & 1; x.put(self.sections[1] + 9596, 1 - n); note(f"section {words(x, 3)} {x.read(x.arg(1), 40).hex()}"); x.put(x.arg(3), self.sections[n]); x.ret(0x660 + n, 24)
        m.put(0x6D5054, self.stub(section)); self.quiet(0x573890, lambda x: x.ret(x.u32(x.ecx + 0x70))); self.quiet(0x573530, lambda x: (note(f"only the surface of {x.ecx:#x}"), x.ret(0))[1])
        table = m.alloc(0x80); self.b.fixed |= {table + 0x1C}; m.write(table, m.read(0x6FDE8C, 0x40)); m.put(table + 0x1C, self.stub(lambda x: (note(f"how wide {self.text(x.arg(0))}"), x.ret(4 * x.u32(x.arg(0) + 0x14) % 60, 4))[1])); [m.put(f, table) for f in self.system]; self.b.places["App*"] = [m.app]
    def find_picture(self, x):
        kind, new = x.u32(self.program + 4), x.u32(self.program + 8); self.note(f"looks for {self.text(x.arg(1))} {self.text(x.arg(2))} {x.read(x.u32(0x731CDC) + 0x574, 1)}"); out = x.arg(0); x.put(out, self.shared[0] if kind == 1 else 0, self.images[0] if kind == 2 else 0); x.write(out + 8, bytes(1)); x.write(x.arg(3), bytes((new,))); x.ret(out, 16)
    def make_card(self):
        """The graphics card: objects that note their calls, pictures in one texture and in several, corners and triangles."""
        b, m = self.b, self.m; begin = m.top; kinds = {"device": DEVICE, "surface": SURFACE, "draw": DRAW, "direct3D": DIRECT3D, "palette": PALETTE, "clipper": emusurfaces.CLIPPER}; self.failing = m.alloc(4); self.locked = m.alloc(0x10010); self.ability = m.alloc(0x20); self.tables = {}
        for kind, places in kinds.items():
            table = self.tables[kind] = m.alloc(0x100)
            for at, words in places.items(): m.put(table + at, self.stub(lambda x, kind=kind, at=at, words=words: self.directx(x, kind, at, words)))
        thing = lambda kind: (lambda a: (m.put(a, self.tables[kind]), a)[1])(m.alloc(8)); self.device, self.direct_draw, self.direct3d, self.palette, self.surface = (thing(k) for k in ("device", "draw", "direct3D", "palette", "surface")); self.thing = thing
        m.write(self.locked, random.Random(5).randbytes(0x10000)); m.write(self.bits, random.Random(6).randbytes(0x8000)); self.colours256 = m.alloc(0x400); m.write(self.colours256, random.Random(7).randbytes(0x400)); self.pixels, self.textures = [], []
        for a, v in ((0x730F00, 1024), (0x731308, 1024), (0x731310, 1), (0x73130C, 1), (0x730F04, 8), (0x731314, 15)): m.put(a, v)
        for number, (w, h) in enumerate(((20, 12), (64, 64), (90, 30), (70, 100), (30, 7), (33, 65))):
            p = m.alloc(0x100); m.write(p, bytes(0x100)); m.put(p, self.made); m.put(p + 0x20, 15); m.put(p + 0x24, w, h, 1, 1); m.put(p + 0x38, self.bits, number); m.put(p + 0x48, 0, 0); self.pixels.append(p)
            if number == 4: continue  # has no textures yet
            side = 64 if number in (2, 3, 5) else 1024; m.put(0x730F00, side); m.put(0x731308, side)  # those lie in several textures
            t = m.alloc(0x4C); m.call(0x569C40, ecx=t); m.call(0x569EA0, p, ecx=t); first, behind = m.u32(t + 0xC), m.u32(t + 0x10); [m.put(a, thing("surface")) for a in range(first, behind, 12)]; m.put(t + 0x1C, w, h); m.put(t + 0x34, number); m.put(t + 0x44, 1, 0); m.put(p + 0x40, t); self.textures.append(t)
        self.cards, answer = [], m.alloc(0x40)
        for number in range(2):
            c = m.alloc(0x7C); m.call(0x568030, ecx=c); m.put(c + 0x10, self.direct_draw, self.surface, self.surface, self.direct3d, self.device); self.cards.append(c)
            for p in self.pixels:
                if m.u32(p + 0x40): m.put(answer + 0x20, p); m.call(0x5BCBF0, answer, answer + 0x20, ecx=c + 0x40)
            if number: node, end = m.alloc(0x2C), m.u32(c + 0x74); m.put(node, end, end); m.put(end, node, node); m.put(c + 0x78, 1); self.kept_matrix = node + 8
        add = lambda slot, name, words, result: m.put(slot, self.stub(lambda x: (self.note(f"{name} {[self.shown(x.arg(i)) for i in range(words)]}"), x.ret(result(x), 4 * words))[1]))
        add(0x6D50C8, "finds", 2, lambda x: x.arg(1) + 5); add(0x6D514C, "makes a guard", 1, lambda x: 0); add(0x6D5158, "drops a guard", 1, lambda x: 0)
        self.side = m.alloc(0xD64); m.call(0x561EA0, m.app, ecx=self.side); m.put(self.side + 0x30, self.cards[0]); self.screen = m.alloc(16); self.whole = self.functions({0: "p", 0x80: "pp", 0x94: "rc", 0xC4: "p"}); self.pages = [m.alloc(0xEC) for _ in range(4)]; [m.put(a, self.whole) for a in self.pages]
        for p in self.pixels[:4]: m.put(answer + 0x20, p); m.call(0x5BCBF0, answer, answer + 0x20, ecx=self.side + 0xCF0)
        def page(x): self.note(f"picture for the screen {x.arg(0):#x}"); x.write(x.ecx, bytes(0xEC)); x.put(x.ecx, self.whole); x.ret(x.ecx, 4)
        def tested(x): self.note(f"tests the card {x.arg(0):#x} {x.arg(1):#x}"); wrong = x.u32(self.ability); x.put(x.ecx + 0x78 + 0x14, 0 if wrong & 0x80 else 3); x.put(x.ecx + 0x94 + 0x14, 0 if wrong & 0x100 else 3); x.write(x.ecx + 0xBA, bytes((x.u32(self.ability + 0x14) == 7,))); x.ret(1, 8)
        self.quiet(0x571BD0, page); self.quiet(0x571AD0, tested)
        self.quiet(0x566780, lambda x: (self.note(f"pointer {x.arg(0):#x} {x.arg(1) & 255}"), x.ret(0, 8))[1]); self.quiet(0x566F60, lambda x: (self.note(f"pointer moves {x.arg(0):#x} {x.arg(1) & 255} {x.i32(x.esp + 12)} {x.i32(x.esp + 16)}"), x.ret(0, 16))[1])
        m.put(self.side + 0x5C, self.direct_draw); m.put(self.side + 0x68, self.surface); m.put(self.side + 0xCE0, 0x1234); m.put(m.app + 0x3A0, self.side); m.put(0x731CDC, m.app)
        self.polygon = m.alloc(8 * 110); m.put(self.polygon, *(i * 7 % 90 for i in range(220)))
        self.lists = [m.alloc(0xC8C) for _ in range(3)]; self.outer = m.alloc(0x20 * 200); [m.put(a + 0xC80, a, 0, 100) for a in self.lists]; m.put(self.lists[2] + 0xC80, self.outer, 0, 200); self.triangles = m.alloc(0x3C * 110); self.formats = [m.alloc(0x20) for _ in range(6)]
        for a, row in zip(self.formats, ((0x41, 32, 0xFF0000, 0xFF00, 0xFF, 0xFF000000), (0x41, 16, 0xF00, 0xF0, 0xF, 0xF000), (0x40, 16, 0xF800, 0x7E0, 0x1F, 0), (0x60, 8, 0, 0, 0, 0), (0x400, 16, 0, 0, 0, 0), (0x41, 16, 1, 2, 3, 4))): m.put(a, 0x20, row[0], 0, *row[1:])
        m.put(0x6D52D8, self.stub(lambda x: (self.note(f"inside of {x.arg(0):#x}"), x.put(x.arg(1), 0, 0, 800, 600), x.ret(1, 8))[2])); m.put(0x6D52E4, self.stub(lambda x: (self.note(f"on the screen {x.arg(0):#x}"), x.put(x.arg(1), x.u32(x.arg(1)) + 30, x.u32(x.arg(1) + 4) + 50), x.ret(1, 8))[2]))
        self.quiet(0x5D2300, lambda x: (self.note(f"setting {self.text(x.arg(0))} {self.text(x.arg(1))}"), x.ret(1, 8))[1]); self.quiet(0x602EA0, lambda x: self.error_name(x))
        self.kept.append((begin, m.top)); corners = [a + 0x20 * i for a in self.lists[:2] for i in range(4)]; self.matrices = self.numbers[:3]
        b.places |= {"D3DInterface*": self.cards, "PixelImage*": self.pixels, "TextureData*": self.textures, "ImageSet*": [c + 0x40 for c in self.cards], "VertexList*": self.lists, "Vertex*": corners, "Triangle*": [self.triangles], "DDInterface*": [self.side], "SurfacePixels*": self.formats, "Point*": self.numbers, "Byte*": [self.locked]}
        self.quiet(0x566500, lambda x: (self.note(f"put back {x.arg(0):#x} {x.arg(1) & 255}"), x.ret(0, 8))[1]); emusurfaces.prepare(self)
        self.rooms3 = m.alloc(0xD64); self.tries = [m.alloc(0x10) for _ in range(2)]; self.tried = m.alloc(4 * 24 * 14); [m.put(a, 0x6FDEC0, self.tried, w, 14) for a, w in zip(self.tries, (24, 11))]; self.testers = [m.alloc(0xC0) for _ in range(2)]; [m.call(0x56F040, ecx=t) for t in self.testers]; self.described = m.alloc(0x7C); m.put(0x6D5008, self.stub(lambda x: (self.note(f"closes {x.arg(0):#x}"), x.ret(0, 4))[1]))
        b.places |= {"TestImage*": self.tries, "Tester*": self.testers, "SurfaceDescription*": [self.described]}; emutester.prepare(self); emutester.newer_ready(self); self.kept[-1] = (begin, m.top)
    def test_case(self, name, give, put, rng):
        """Small pictures of the card's test: nearly the colour that is expected, stripes, or anything; what the card gave back in several orders of colours."""
        m = self.m; full = lambda: rng.getrandbits(32); plain = rng.choice((0xFF804020, 0xFFFFFFFF, 0xFF000000)); kind = rng.randrange(4)
        for i in range(24 * 14): put(self.tried + 4 * i, (plain, plain if rng.random() < .97 else plain ^ 0x030201, full(), 0xFF000000 | (0xFFFFFF if i & 1 else 0))[kind])
        masks = rng.choice(((0xFF0000, 0xFF00, 0xFF), (0xFF, 0xFF00, 0xFF0000), (0xF800, 0x7E0, 0x1F), (0x7C00, 0x3E0, 0x1F), (0xFF000000, 0xFF0000, 0xFF00), (1, 0, 0))); put(self.described + 0x10, rng.choice((0x60, 0x80))); put(self.described + 0x24, self.locked); put(self.described + 0x58, *masks)
        for t in self.testers: [put(t + at, rng.choice((0, v))) for at, v in ((4, self.direct_draw), (8, self.surface), (0xC, self.direct3d), (0x10, self.device), (0x14, self.surface), (0x18, self.surface), (0x1C, 0x4321))]; put(t + 0x6C, self.tried, 24, 14)
        x, y = rng.randrange(6), rng.randrange(5); give("x", x); give("y", y); give("left", x); give("top", y); give("device", self.device); give("colour", plain); size = lambda most: rng.choice((0, 1, 4, most, most + 6)) if "LoadTexture" in name else rng.randrange(0, most - 5); give("width", size(11)); give("height", size(12)); give("texture", self.surface); give("expected", rng.choice((plain, plain, plain ^ 0x808080))); give("wrong", self.numbers[0]); give("formats", self.numbers[0])
        if "DrawTile" in name: put(0x731CC8, rng.choice((0, 0x100))); give("x", f32(x * 7.3)) if name.endswith("Tile") else None; give("y", f32(y * 5.1)) if name.endswith("Tile") else None; give("left", 0); give("top", 0); put(self.testers[0] + 0x94 + 0x14, 0)
        if "ErrorText" in name: [put(t + at, rng.choice((0, 0, 5))) for t in self.testers for at in (0x8C, 0xA8)]
        if "LoadTexture" in name: put(self.failing, 0); give("x", rng.choice((x, 23))); give("y", rng.choice((y, 14, 15))); 
        if name.endswith(("Image_Construct", "Image_ConstructSized", "Tester_Construct")): give(self.first, self.rooms2[1])
        if "Image_C" in name: give("width", rng.choice((-1, 0, 3, 8))); give("height", rng.choice((-1, 0, 3, 8)))
    def side_case(self, name, give, put, byte, rng):
        """The window's surfaces, there or not yet; the screen's order of colours; what the program wants of the card."""
        m, s = self.m, self.side; some = lambda at, v, share=.6: put(s + at, v if rng.random() < share else 0)
        put(self.screen, *rng.choice(((32, 0xFF0000, 0xFF00, 0xFF), (32, 0xFF0000, 0xFF00, 0xFF), (16, 0xF800, 0x7E0, 0x1F), (32, 0xFF, 0xFF00, 0xFF0000), (24, 0xFF0000, 0xFF00, 0xFF), (8, 0, 0, 0), (16, 0x7E0, 0xF800, 0x1F))))
        some(0x58, self.direct_draw); some(0x5C, self.direct_draw); some(0x60, self.surface); some(0x64, self.surface); some(0x68, self.surface); some(0x34, self.testers[0]) if "Destruct" in name or "Delete" in name or rng.random() < .3 else put(s + 0x34, 0); [some(0x6C + 4 * i, self.surface) for i in range(4)]; [some(at, page) for at, page in zip((0xCE8, 0xCEC, 0xD40, 0xD44), self.pages)]; [some(at, self.surface) for at in (0xD38, 0xD3C)]
        if name not in ("DDInterface_CleanUp", "DDInterface_Destruct", "DDInterface_Delete"): put(s + 0x58, self.direct_draw); put(s + 0x60, self.surface)
        else: put(s + 0x30, self.cards[0])
        [byte(s + at, rng.random() < .5) for at in (0x38, 0x54, 0xCDC, 0xCE4, 0xD10, 0xD34)]; [byte(m.app + at, rng.random() < .5) for at in (0x667, 0x668)]; put(m.app + 0x66C, 5, 6); put(s + 0xD30, rng.choice((0, self.pages[0]))); [put(s + at, 0) for at in (0xD0, 0xD4, 0xD8)]
        w, h = rng.choice(((800, 600), (800, 300), (400, 600), (400, 300), (100, 75), (90, 40), (30, 20), (1024, 768))); give("width", w); give("height", h); put(s + 0x7C, 800, 600); put(self.failing, rng.choice((0, 0, 0, 0, 0x19, 0x19, 0x65, 1)))
        give("wanted", self.described); put(self.described, 0x7C, *(rng.getrandbits(32) for _ in range(30))); give("surface", rng.choice((self.surface, self.surface, 0)) if name == "DDInterface_ClearSurface" else self.numbers[0]); give("outer", 0); give("what", 0x6FD0A0); give("answer", rng.choice((0, 1, -5, 0x887601C2))); give("result", rng.randrange(9)); give("window", 0x77); give("inVideo", rng.randrange(2)); give("image", rng.choice((0, self.pages[0])) if "Cursor" in name else rng.choice(self.pixels)); give("x", rng.randrange(-20, 900)); give("y", rng.randrange(-20, 700)); give("app", m.app); give("text", self.rooms2[1])
        if name.endswith(("RestoreCursorArea", "DrawCursor", "MoveCursor")):
            for at in (0xD28, 0xD20): put(s + at, rng.choice((400, 5, 795, rng.randrange(-40, 840))), rng.choice((300, 5, 590, rng.randrange(-40, 640))))
            [put(s + at, v if rng.random() < .95 else 0) for at, v in ((0xD30, rng.choice(self.images)), (0x60, self.surface), (0xD38, self.surface), (0xD3C, self.surface))]; put(s + 0xCE8, self.images[0]); put(s + 0xD40, *self.images[1:3]); put(s + 0xD18, rng.choice((64, 33, 20)), rng.choice((64, 33, 20))); put(s + 0x68, rng.choice((self.surface, 0))); put(s + 0xB0, 0, 0, w, h); put(s + 0xA0, 800, 600)
            give("surface", self.surface); give("onScreen", rng.randrange(2)); give("x", rng.choice((400, 410, 380, 5, 790, rng.randrange(-40, 840)))); give("y", rng.choice((300, 290, 320, 5, 590, rng.randrange(-40, 640)))); put(self.failing, rng.choice((0, 0, 0x15)))
            if rng.random() < .05: put(s + 0xD28, 400, 300); put(s + 0xD18, 64, 64); give("x", 464); give("y", 310)  # they touch
        if name == "DDInterface_Construct": give("drawing", self.rooms3)
        if name in ("DDInterface_Init", "DDInterface_Redraw"): emusurfaces.case(self, name, give, put, byte, rng)
        if name == "DDInterface_FreeImageSet": give("images", s + 0xCF0)
    def error_name(self, x): a = x.arg(0); x.put(a, 0, *struct.unpack("<4I", b"a failure".ljust(16, b"\0")), 9, 15); x.ret(a)
    def directx(self, x, kind, at, words):
        """A call into DirectX: noted with what its addresses point to. One of them fails, if the case says so."""
        args = [x.arg(i) for i in range(1, words)]; fails = self.fails(x, at + 1); more = ""; shown = [self.shown(a) for a in args]
        if kind == "device" and at == 0x64: more = x.read(args[2], min(args[3], 400) * 32).hex()
        if kind == "device" and at == 0x34: more = x.read(args[0], 24).hex()
        if kind == "device" and at == 0xC and not fails: x.write(args[0] + 0x5C, x.read(self.ability, 4)); x.write(args[0] + 0x7C, x.read(self.ability + 4, 24))
        if kind == "draw" and at in (0x5C, 0x6C): emutester.tells(self, x, at, args, fails)
        if kind == "device" and at == 0x10 and args[1]: self.note(f"formats {args[0]:#x}"); x.put(args[1], x.u32(self.ability + 0x1C) & 7)
        if kind == "device" and at == 0x10: x.put(0x731314, x.u32(0x731314) | x.u32(self.ability + 0x1C))
        if kind == "surface" and at == 0x64 and not fails: x.put(args[1] + 0x10, 0x100 + 4 * (x.u32(self.failing) & 3)); x.put(args[1] + 0x24, self.locked); x.put(args[1] + 8, 12, 30); x.put(args[1] + 0x54, 16 + 16 * (at + x.u32(self.failing) & 1)); args[2] == 1 and self.b.testing in emutester.OURS and emutester.drawn(self, x, args[1])
        if kind == "surface" and at == 0x14: more = " ".join(x.read(args[i], n).hex() for i, n in ((0, 16), (2, 16), (4, 100)))
        if kind == "surface" and at == 0x58: more = x.read(args[0], 8).hex(); x.put(args[0] + 8, 600, 800); x.write(args[0] + 0x54, x.read(self.screen, 16)); left = x.u32(self.at["describes"]); left and x.put(self.at["describes"], left - 1); left == 1 and x.put(args[0] + 0x54, 24)
        if kind == "draw" and at == 0x18: more = x.read(args[0], x.u32(args[0])).hex(); not fails and x.put(args[1], self.surface)
        if kind == "draw" and at == 0x14: more = x.read(args[1], 0x400).hex(); not fails and x.put(args[2], self.palette)
        if kind == "surface" and at == 0x44 and not fails: x.put(args[0], 0x6789)
        if kind == "palette" and at == 0x10: x.write(args[3], x.read(self.colours256, 0x400))
        if at == 0: x.put(args[1], self.direct_draw if args[0] == 0x6FCEAC else self.direct3d if kind == "draw" else self.surface)
        if kind == "direct3D" and at == 0x10: x.put(args[2], self.device)
        other = emusurfaces.answers(self, x, kind, at, args, fails); self.note(f"{kind} {self.shown(x.arg(0))} {at:#x} {shown} {more}"); x.ret(x.u32(self.at["code"]) if fails else other or 0, 4 * words)
    def fails(self, x, call):
        """The call that fails in this case does so from a certain time on."""
        if x.u32(self.failing) != call: return False
        left = x.u32(self.at["skips"]); left and x.put(self.at["skips"], left - 1); return not left
    def card_case(self, pokes, rng, name, give, put, near):
        """What the card can and says, what lies in the pictures' textures, corners in and around a rectangle."""
        if name.startswith("D3DTest"): put(self.failing, 0); self.test_case(name, give, put, rng); return emutester.case(self, name, give, put, rng) if name in emutester.OURS else None
        m = self.m; byte = lambda a, v: pokes.update({(a, 1): int(v)}); real = lambda: rng.choice((0.0, 1.0, .5, rng.uniform(-1, 2))); far = lambda: rng.choice((rng.uniform(-60, 200), float(rng.randrange(-20, 90)))); colour = lambda: rng.choice((0, 0xFFFFFFFF, 0xFF804020, rng.getrandbits(32)))
        put(self.failing, rng.choice((0, 0, 0, 0, 0, 0, 1, 0xD, 0x11, 0x15, 0x19, 0x21, 0x65, 0x65, 0x81, 0x8D))); put(self.ability, rng.choice((0x80, 0x100, 0, 0x180)), *(rng.choice(((1, 1, 1024, 1024), (0, 0, 2048, 4096), (8, 8, 0, 0), (1, 1, 256, 256)))), rng.choice((0, 7)), rng.choice((0, 1, 8)), rng.randrange(16))
        put(0x731314, rng.choice((15, 7, rng.randrange(16)))); byte(0x731C87, rng.randrange(2)); byte(0x7E3E80, rng.random() < .8)
        limits = rng.choice(((1024, 1024, 1, 1, 8), (1024, 1024, 1, 1, 8), (256, 128, 1, 1, 1), (64, 64, 64, 64, 1), (1024, 1024, 16, 8, 2))); put(0x730F00, limits[0]); put(0x731308, limits[1]); put(0x731310, limits[2]); put(0x73130C, limits[3]); put(0x730F04, limits[4])
        byte(m.app + 0x540, rng.random() < .08)
        for c in self.cards:
            byte(c + 0x3C, rng.random() < .5); put(c + 4, 0x77); put(c + 8, rng.choice((640, 800)), rng.choice((480, 600)))
            if name in ("D3DInterface_CleanUp", "D3DInterface_Destruct", "D3DInterface_Delete"): rng.random() < .3 and put(self.pixels[0] + 0x40, 0); [put(c + at, rng.choice((0, v))) for at, v in ((0x14, self.surface), (0x18, self.surface), (0x1C, self.direct3d), (0x20, self.device))]
        put(self.side + 0x7C, 800, 600); byte(self.side + 0xCE4, rng.randrange(2))
        for i, p in enumerate(self.pixels):
            t = m.u32(p + 0x40); put(p + 0x3C, i if rng.random() < .8 else 40); put(p + 0x44, rng.choice((0, 0, 0, 1, 2, 4, 8, 12))); by_number = rng.random() < .3; put(p + 0x48, self.colours256 if by_number else 0, self.bits if by_number else 0); [byte(p + at, rng.random() < .4) for at in (0x51, 0x52, 0x54)]
            if t: put(t + 0x44, rng.choice((1, 1, 1, 2, 4, 8, 0)), 0); put(t + 0x18, rng.choice((0, 0, self.palette))); put(t + 0x38, rng.randrange(9999)); name.endswith("CreateTextures") and rng.random() < .15 and put(t + 0x20, 5)
            if t: pieces = m.u32(t + 0xC); rng.random() < .2 and name.startswith("TextureData_") and put(pieces, 0)
        for a in self.lists: put(a + 0xC84, rng.choice((0, 1, 2, 3, 3, 3, 4, 4, 5, 7, 100 if a != self.lists[2] else 150) if "Clip" not in name else (0, 1, 2, 3, 3, 4, 5, 6)))
        if "PixelFormat" in name and rng.random() < .6:  # one word another
            for a in self.formats: put(a + rng.choice((4, 0xC, 0x10, 0x14, 0x18, 0x1C)), rng.choice((0, 5, 8, 32)))
        flat = rng.random() < .3; shades = [colour() for _ in range(2)]
        for a in (*self.lists[:2], self.outer):
            for i in range(8): put(a + 32 * i, *((real(), real()) if rng.random() < .1 else (far(), far())), real(), 1.0, rng.choice(shades), rng.choice((0, 0, 9)), real(), real())
        low = rng.choice((0, 0, -.4)); small = rng.random() < .5; edge = rng.choice((1.0, 1.0, 2.5))
        for i in range(12): put(self.triangles + 20 * i, far(), far(), rng.choice((0.0, 1.0, rng.uniform(low, edge))), rng.choice((0.0, 1.0, rng.uniform(low, edge))), rng.choice((0, 0, colour())))
        turned = rng.random() < .5
        for a in (*self.matrices, self.kept_matrix): put(a, *((rng.uniform(.5, 2), rng.uniform(-1, 1), far(), rng.uniform(-1, 1), rng.uniform(.5, 2), far(), 0.0, 0.0, 1.0) if turned else (1.0, 0.0, float(near() // 8), 0.0, 1.0, float(near() // 8), 0.0, 0.0, 1.0)))
        if name == "D3DInterface_FillPoly": [put(self.polygon, *(near() for _ in range(16)))]
        if name.startswith("DDInterface_"): return self.side_case(name, give, put, byte, rng)
        image = rng.choice(self.pixels); give("image", image); w, h = pokes.get((image + 0x24, 4), m.u32(image + 0x24)), m.u32(image + 0x28); part, clip = self.rects[0], self.rects[1]; data = m.u32(image + 0x40) or self.textures[0]; owner = next(p for p in self.pixels if m.u32(p + 0x40) == data); w, h = m.u32(owner + 0x24), m.u32(owner + 0x28); x, y = rng.choice((0, 0, rng.randrange(w))), rng.choice((0, 0, rng.randrange(h)))
        put(part, x, y, rng.choice((w - x, w - x, rng.randrange(w - x + 1))), rng.choice((h - y, h - y, rng.randrange(h - y + 1)))); put(clip, rng.randrange(-10, 60), rng.randrange(-10, 60), rng.randrange(0, 120), rng.randrange(0, 90))
        give("part", part); give("clip", rng.choice((0, clip, clip)) if "ClipP" not in name and name != "D3DInterface_DrawPolyClipped" else clip); give("rect", self.rects[2]); give("matrix", rng.choice(self.matrices)); give("data", data); give("points", self.polygon)
        for word, value in (("device", self.device), ("directDraw", self.direct_draw), ("texture", rng.choice((self.surface, self.surface, self.surface, 0))), ("palette", self.palette)): give(word, value)
        give("what", 0x6FD398); give("answer", rng.choice((0, 1, -5, 0x887601C2))); give("format", rng.choice((1, 2, 4, 8, 8, 3, 0))); give("coordinate", rng.choice((0, 1, 2, 3, 4, 3, 4, 5))); give("shape", rng.choice((4, 4, 6, 6, 5))); give("limit", f32(rng.choice((0.0, 1.0, far(), far())))); give("share", f32(rng.random())); give("angle", 0)
        give("switches", rng.choice((0, 0, 1, 2))); give("room", rng.choice((50, 100, 120, 170, 260))); give("value", rng.choice((-1, 0, 1, 2, 3, 63, 64, 65, 900)))
        if "TextureSize" in name: give("width", self.numbers[0]); give("height", self.numbers[1]); [put(a, rng.choice((1, 3, 60, 64, 65, 100, 130, 200, 300, 520, 800, 1000, 1500))) for a in self.numbers]; return
        if "GetTexture" in name: give("x", x); give("y", y); [give(n, a) for n, a in zip(("width", "height", "left", "top", "right", "bottom"), self.numbers)]; put(self.numbers[0], w - x + rng.choice((0, 0, 300))); put(self.numbers[1], h - y + rng.choice((0, 0, 300))); return
        if name.startswith("D3DInterface_Copy"): give("x", x := rng.randrange(8)); give("y", y := rng.randrange(6)); give("width", rng.choice((0, 5, 20, 12, 64))); give("height", rng.choice((0, 1, 5, 12, 30))); return
        give("width", rng.choice((16, 64))); give("height", rng.choice((16, 64))); give("count", rng.choice((0, 1, 1, 2, 3, 4, 2, 3, 4, 1, 110)) if "Triangles" in name else 110 if name == "D3DInterface_FillPoly" and rng.random() < .05 else rng.randrange(0, 7))
        if "Triangles" in name and rng.random() < .05: give("count", 110); give("clip", clip); put(clip, -1000, -1000, 5000, 5000)  # more than go to the card at once, all of them inside
        if name.startswith("VertexList_") and rng.random() < .5: give("list", self.lists[0])
        for word in ("x", "y", "middleX", "middleY"): give(word, near() if name == "D3DInterface_FillPoly" else f32(rng.choice((0.0, 0.0, far()))))
        if name == "D3DInterface_Construct" or name.endswith("_Construct"): give(self.first, self.rooms2[1])
        if name == "VertexList_ConstructCopy": give("list", self.lists[1]); give("from", self.lists[rng.choice((0, 2))])
        if "ClipPoints" in name or "ClipAgainst" in name: give("from", self.lists[0]); give("to", self.lists[1])
        if name in ("D3DInterface_ClipPoints", "D3DInterface_DrawPolyClipped", "D3DInterface_ClipTriangle") and rng.random() < .1: give("from", self.lists[2]); give("vertices", self.lists[2]); put(clip, -100, rng.choice((-100, -100, 5000)), 400, 400); put(self.lists[2] + 0xC84, 150)
        if "ClipEdge" in name: give("list", self.lists[2]); give("from", self.lists[0]); give("to", self.lists[0] + 32)
    def string(self, text): a = self.m.alloc(0x1C); data = text.encode(); self.m.put(a, 0); self.m.write(a + 4, data.ljust(16, b"\0")); self.m.put(a + 0x14, len(data), 15); return a
    def font_case(self, pokes, rng, name, give, put, near):
        """Sizes, tags and heights of the fonts of pictures."""
        for f, data in zip(self.fonts2, self.datas):
            put(f + 0x18, rng.choice((12, 12, 12, 10, 18, 24))); put(f + 0x58, *f64(rng.choice((1.0, 1.0, 1.0, .5, 2.0, rng.uniform(.3, 2))))); put(data + 0x94, rng.randrange(8, 20)); put(data + 0x8C, rng.choice((1, 1, 2, 3))); put(data + 0x48, rng.randrange(90))
            pokes[f + 0x34, 1] = int(rng.random() < .2); pokes[f + 0x35, 1] = int(rng.random() < .85); pokes[f + 0x60, 1] = int(rng.random() < .4); pokes[data + 0x88, 1] = int(rng.random() < .9)
        for l in self.layers:
            put(l + 0xD8, rng.choice((-1, -1, 0, 1)), near() // 8, near() // 8, rng.randrange(-2, 3), rng.choice((-1, -1, 0, 11)), rng.choice((-1, -1, -1, 12, 20)), rng.choice((0, 12, 12, 10, 24)), rng.randrange(-3, 20), rng.randrange(-3, 6), rng.choice((0, 14, 18, -4)), rng.randrange(-4, 20), rng.randrange(-3, 5), rng.choice((0, 1, 2, -300)))
            put(l + 0x90, *(rng.choice((255, 255, 128, 0)) for _ in range(4)), *(rng.choice((0, 0, 0, 90, -5)) for _ in range(4))); pokes[l + 0x10C, 1] = rng.randrange(2); put(l + 0xB4, rng.choice((*self.images, *self.images, 0)))
        even = rng.random() < .5
        for s in self.shapes: put(s + 0x14, 0 if even else rng.randrange(-3, 5)); put(s + 0xC, rng.choice((12, 12, 12, 0))); put(s + 0x38, rng.randrange(-3, 15))
        for e in self.elements: t = rng.choice(self.texts); put(e, 0, 0, *(pokes.get((t + 4 * i, 4), 0) for i in range(7)), 0); pokes[e + 4, 1] = int(rng.random() < .2)
        for a in self.numbers: put(a, rng.randrange(-5, 60))
        give("letter", rng.choice(b"aWit wdrz")); give("before", rng.choice((0, *b"aWitwd"))); give("places", rng.choice((0, *self.places))); give("width", rng.choice((0, self.numbers[1]))) if name == "ImageFont_DrawStringEx" else None; give("text", rng.choice(self.texts)); give("pointSize", rng.randrange(6, 30)); give("tag", rng.choice((*self.tags, *self.texts)))
        if "Construct" in name: give(self.first, self.rooms2[1])
        if name in ("ActiveFontLayer_ConstructCopy", "ActiveFontLayer_Destruct", "ActiveFontLayer_Delete"):
            for a in self.actives: pokes[a + 0xC, 1] = rng.randrange(2); put(a + 8, rng.choice((0, *self.images[:3])))
        if name.startswith("SysFont_"): give("name", rng.choice(self.texts)); give("points", rng.randrange(5, 40)); return self.write_case(pokes, rng, give, put) if name == "SysFont_DrawString" else None
        give("name", rng.choice((*self.tags, self.tags[3], *self.texts)))
        if name == "ImageFont_DrawStringEx" and rng.random() < .015:  # more letters than there is room for
            put(self.texts[0], 0, self.many, 0, 0, 0, 1500, 1600); give("text", self.texts[0]); give("places", 0)
        put(self.file, rng.choice((0, 0x1234, 0x1234, 0x1234)), 0, rng.choice((0, 2, 5, 9)))
        if name == "FontData_HandleCommand": self.turn += 1; give("list", self.commands[self.turn % len(self.commands)]); put(self.program + 4, rng.randrange(3), rng.randrange(2))
        if name.startswith("FontData_Load"): [pokes.update({(d + 0x88, 1): int(rng.random() < .1)}) for d in self.datas]; give("file", rng.choice(self.texts)); give("picture", rng.choice(self.images))
        if name in emushared.FONT: self.cache.case(pokes, rng, give); put(0x731CDC, self.cache.program)
        if name == "FontData_Error":
            for d in self.datas: n = rng.choice((0, 2, 5)); put(d + 0x48, rng.randrange(90)); put(d + 0x50, *struct.unpack("<4I", "a line!".encode("utf-16le").ljust(16, b"\0")), n, 7)
        if name == "FontData_GetColorFromElement" and rng.random() < .7: give("element", rng.choice(self.values))
    def write_case(self, pokes, rng, give, put):
        """Text in a font of Windows: into a surface, or as a picture from how it looks on white and on black."""
        m = self.m; put(m.app + 0x320, self.widgets); put(m.app + 0x46C, *self.no_images); put(self.widgets + 0x70, rng.choice(self.images)); put(self.failing, rng.choice((0, 0, 0, 0x45))); put(self.sections[1] + 9596, 0); pokes[self.side + 0x38, 1] = rng.randrange(2); pokes[self.cards[0] + 0x3C, 1] = rng.randrange(2)
        for i in self.images: put(i + 0x70, rng.choice((self.surface, self.surface, 0))); put(i + 0x7C, rng.choice((0, 0, 1, -1)))
        for f in self.system: put(f + 0xC, rng.choice((0, 3, 14, 20))); pokes[f + 0x1C, 1] = rng.randrange(2); pokes[f + 0x1D, 1] = rng.randrange(2)
        if rng.random() < .1: [put(g + 4, 0x7AAC70) for g in self.canvases]  # the picture that is none
        for i in range(1300):
            kind = rng.randrange(4); shade = [rng.randrange(256) for _ in range(3)]; cover = [rng.randrange(1, 256) for _ in range(3)] if kind else [0] * 3; mix = lambda ground: sum((s * c // 255 + ground * (255 - c) // 255) << 8 * k for k, (s, c) in enumerate(zip(shade, cover))); put(self.sections[0] + 4 * i, 0x102030 if kind == 1 else mix(255)); put(self.sections[1] + 4 * i, 0x102030 if kind == 1 else mix(0))
        put(self.sections[0], 0xFFFFFF); put(self.sections[1], 0x808080)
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
        self.note(f"picture {x.ecx:#x} {at:#x} {out}")
        if at == 0x78: x.put(x.ecx + 0x24, x.arg(0), x.arg(1))
        if at == 0x7C: return x.ret(self.bits)
        x.ret(x.u32(self.answer), 4 * i)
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
        if name.startswith(FONTS): self.first = args[0][1]; self.font_case(pokes, rng, name, give, put, near)
        for word in ("x", "y"): give(word, f32(part()) if {n: k for k, n in args}.get(word) == "float" else near())
        if name.startswith("DirectX8_"): return emutester.newer(self, give, put, rng)
        if name.startswith(FONTS): return
        if name.startswith(CARD): self.first = args[0][1]; return self.card_case(pokes, rng, name, give, put, near)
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
