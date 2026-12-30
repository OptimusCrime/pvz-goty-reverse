"""Bench for the readers and writers of picture files (framework/misc/resource_png, _jpeg, _jpeg2000): the libraries are stand-ins that note what they are asked, give a small made-up picture and sometimes break off,
as the real ones do: by going back to the place their record holds."""
import struct

J2K = {b"_J2K_getVersion@0": 0, b"_J2K_Unlock@4": 1, b"_J2K_OpenCustom@8": 2, b"_J2K_OpenFile@4": 1, b"_J2K_Close@4": 1, b"_J2K_GetInfo@16": 4, b"_J2K_GetResolutionDimensions@16": 4, b"_J2K_Decode@20": 5, b"_J2K_getLastError@0": 0, b"_J2K_getErrorStr@4": 1}
FIRST_J2K = 20  # which of its functions is missing, counted on from the other libraries'
STAY = 0x40     # bytes of a place to come back to

class PictureLibraries:
    """Part of the bench Misc."""
    def libraries(self):
        m = self.m; self.breaks = m.alloc(4); self.wide = m.alloc(4); self.high = m.alloc(4); self.parts = m.alloc(4); self.png = m.alloc(0x80); self.png_file(); self.jpeg_file(); self.jpeg2000()
    def goes_back(self, x, place):
        """As the C library does it; 1 is the answer the second time."""
        ebp, ebx, edi, esi, esp, eip = (x.u32(place + 4 * i) for i in range(6)); self.note("breaks off"); x.set(ebp=ebp, ebx=ebx, edi=edi, esi=esi, esp=esp + 4, eip=eip, eax=1)
    def asked(self, at, name, count, act=lambda x: 0, back=None):
        """A function of a library: noted with its numbers; the picture's record is the first, its place to come back to is told by back."""
        def called(x):
            self.note(f"{name} {[self.shown(x.arg(i)) for i in range(count)]}")
            if back:
                n = x.u32(self.breaks); x.put(self.breaks, n - 1)
                if n == 0: return self.goes_back(x, back(x))
            x.ret(act(x) or 0)
        self.quiet(at, called)
    def png_file(self):
        m = self.m; png = self.png; back = lambda x: png; info = m.alloc(4); self.b.places["Png*"] = [png]; self.b.fixed |= {png + 0x54}; asked = self.asked; m.put(png + 0x54, self.open)
        made = lambda what: lambda x: what if self.bit() or self.bit() else 0
        def ends(x): self.note(f"png ends {x.u32(x.arg(0)):#x} {x.arg(1) and x.u32(x.arg(1)):#x}"); x.write(png, bytes(STAY)); x.put(x.arg(0), 0); x.arg(1) and x.put(x.arg(1), 0); x.ret(0)
        def header(x): [x.put(x.arg(i), v) for i, v in ((2, x.u32(self.wide)), (3, x.u32(self.high)), (4, 8), (5, 2), (6, 0))]
        def row(x): x.write(x.u32(x.arg(1)), bytes((7 * i + x.u32(self.breaks)) & 255 for i in range(4 * x.u32(self.wide))))
        named = lambda x: (self.note(f"{self.letters(x, x.arg(0))} {[x.arg(i) for i in (1, 2, 3)]}"), made(png)(x))[1]; asked(0x650DD0, "png reader", 0, named); asked(0x648740, "png writer", 0, named); asked(0x653860, "png reads by", 3); asked(0x653670, "png info", 1, made(info)); self.quiet(0x6520C0, ends); self.quiet(0x648D20, ends)
        for at, name, count in ((0x650FA0, "png reads info", 2), (0x6493A0, "png as colours", 1), (0x656830, "png fills", 3), (0x6493C0, "png grey", 1), (0x656810, "png blue first", 1), (0x651C90, "png read", 2), (0x6537D0, "png into file", 2), (0x652620, "png header", 9), (0x652910, "png dots", 5), (0x648150, "png writes info", 2), (0x6485C0, "png written", 2)): asked(at, name, count, back=back)
        asked(0x648020, "png header?", 2, header, back); asked(0x651B80, "png row", 1, row, back); asked(0x648850, "png writes row", 1, lambda x: self.note(f"{x.read(x.u32(x.arg(1)), 4 * x.u32(self.file_pictures[0] + 4))} {x.arg(2)}"), back)
        asked(0x652990, "png bits", 2, lambda x: self.note(f"{x.read(x.arg(2), 3)} {x.read(x.arg(2) + 4, 1)}"), back); self.quiet(0x657EC0, lambda x: (self.note(f"png error {x.arg(0):#x} {self.letters(x, x.arg(1))}"), x.ret(0)))
    def jpeg_file(self):
        m = self.m; back = lambda x: x.u32(x.arg(0)) + 0x84; asked = self.asked; room = m.alloc(4); m.put(room, m.alloc(0x100)); memory = m.alloc(12)
        m.put(memory, self.stub(lambda x: (self.note(f"jpeg room {x.arg(1)} {x.arg(2)}"), x.ret(x.alloc(x.arg(2))))), 0, self.stub(lambda x: (self.note(f"jpeg rows {x.arg(1)} {x.arg(2)} {x.arg(3)}"), x.ret(room))))
        def usual(x): x.put(x.arg(0) + 8, 0x1234); return x.arg(0)
        def made(x): x.put(x.arg(0) + 4, memory); x.put(x.arg(0) + 0x18, 0)
        def starts(x): x.put(x.arg(0) + 0x5C, x.u32(self.wide), x.u32(self.high)); x.put(x.arg(0) + 0x68, x.u32(self.parts)); x.put(x.arg(0) + 0x78, 0); return 1
        def row(x): n = x.u32(x.arg(0) + 0x78); x.put(x.arg(0) + 0x78, n + 1); x.write(x.u32(x.arg(1)), bytes((50 * n + 3 * i) & 255 for i in range(3 * x.u32(self.wide)))); return 1
        asked(0x6586C0, "jpeg errors", 1, usual); asked(0x653A40, "jpeg ends", 1); asked(0x652D80, "jpeg reader", 3, made); asked(0x6531E0, "jpeg header", 2, back=back); asked(0x650A40, "jpeg starts", 1, starts, back); asked(0x650CE0, "jpeg row", 1, row, back); asked(0x6533C0, "jpeg read", 1, back=back)
        parts = m.alloc(0x30); tables = [m.alloc(0x84) for _ in range(2)]
        def writes(x): x.write(x.arg(0) + 4, bytes(0x164)); x.put(x.arg(0) + 4, memory); x.put(x.arg(0) + 0x14, 100); x.put(x.arg(0) + 0x44, parts); x.put(parts + 8, 2, 2)
        def begins(x): j = x.arg(0); self.note(f"{struct.unpack('<4I', x.read(j + 0x1C, 16))} {x.read(j + 0xB2, 1)} {x.read(parts, 16)} {[x.read(x.u32(j + 0x48 + 4 * i), 0x81) for i in (0, 1)]}")
        asked(0x6538D0, "jpeg writer", 3, writes); asked(0x657460, "jpeg usual", 1, back=back); asked(0x6576C0, "jpeg colours", 2, back=back); asked(0x658400, "jpeg into", 2, back=back); asked(0x657CD0, "jpeg writes", 2, begins, back); asked(0x653B00, "jpeg written", 1, back=back)
        asked(0x657D90, "jpeg writes row", 1, lambda x: self.note(f"{x.read(x.u32(x.arg(1)), 3 * x.u32(self.file_pictures[0] + 4))} {x.arg(2)}"), back); asked(0x658240, "jpeg new table", 1, lambda x: x.alloc(0x84))
        self.quiet(0x6A6DC0, lambda x: (self.note(f"goes back to {x.arg(0):#x} {x.arg(1)}"), x.ret(0)))
        errors = m.alloc(0xC4); m.put(errors + 8, self.stub(lambda x: (self.note(f"jpeg tells {x.arg(0):#x}"), x.ret(0)))); reader = m.alloc(0x1B0); m.put(reader, errors); self.b.places |= {"JpegReader*": [reader], "JpegWriter*": [reader], "JpegStep*": [self.content]}; m.put(errors, self.stub(lambda x: (self.note(f"jpeg stops {x.arg(0):#x}"), x.ret(0)))); self.writer, self.tables = reader, tables; self.b.fixed |= {reader, errors + 8}
    def jpeg2000(self):
        others = self.find_function; self.j2k = []; names = list(J2K)
        def act(name, x):
            size = lambda at: x.put(at, x.u32(self.wide)) or x.put(x.arg(3 if "Dimensions" in name else 2), x.u32(self.high))
            if "Version" in name: return 0x120000 - (not (self.bit() or self.bit()))
            if "Unlock" in name: self.note(f"{self.letters(x, x.arg(0))}")
            if "OpenCustom" in name: self.note(f"{x.arg(0):#x} {[hex(x.u32(x.arg(1) + 4 * i)) for i in range(3)]}"); return 0x88 * bool(self.bit() or self.bit())
            if "Info" in name: size(x.arg(1)); x.put(x.arg(3), 4)
            if "Dimensions" in name: self.note(f"{x.arg(1)}"); size(x.arg(2)); return 0
            if "Decode" in name: n = x.u32(x.arg(2)); self.note(f"{n} {self.letters(x, x.arg(3))} {x.u32(x.arg(4))}"); x.write(x.u32(x.arg(1)), bytes(i * 5 & 255 for i in range(n)))
            if "LastError" in name: return 5
            if "ErrorStr" in name: self.note(f"{x.arg(0)}"); return self.content
            return int(not (self.bit() or self.bit()))
        for name, count in J2K.items(): self.j2k.append(self.stub(lambda x, name=name.decode(), count=count: (self.note(name), x.ret(act(name, x), 4 * count))))
        self.find_function = lambda x: (0 if names.index(self.letters(x, x.arg(1))) == x.u32(self.missing) - FIRST_J2K else self.j2k[names.index(self.letters(x, x.arg(1)))]) if self.letters(x, x.arg(1)) in J2K else others(x)
    def library_case(self, short):
        rng, give, pokes = self.rng, self.give, self.pokes; choose = rng.choice; w, h = choose(((3, 2), (0, 0), (1, 4), (5, 1), (2, 0)))
        pokes[self.wide, 4] = w; pokes[self.high, 4] = h; pokes[self.parts, 4] = choose((1, 3)); pokes[self.breaks, 4] = choose((99, 99, rng.randrange(16)))
        if short == "WritePng": p = self.file_pictures[0]; give("picture", p); give("dotsPerInch", choose((0, 0, 72, 300, 96)))
        if short == "WriteJpeg": give("picture", self.file_pictures[0]); give("quality", choose((0, 40, 50, 51, 80, 95, 100, rng.randrange(-5, 120))))
        if short == "SetJpegQuality":
            which = choose((0, 0, 1, 1, 3, -1, 4)); give("which", which); give("quality", choose((0, 40, 50, 51, 80, 95, 100, 105, -3, rng.randrange(100)))); pokes[self.writer + 0x14, 4] = choose((100, 100, 100, 101))
            for i in range(-1, 5): pokes[self.writer + 0x48 + 4 * i, 4] = choose((0, self.tables[0]))
            self.bytes_at(pokes, self.content, bytes(choose((0, 1, 255, rng.randrange(256))) for _ in range(12 * 64)))
        if short == "PngReadCallback": give("to", self.content + 0x4000); give("count", choose((5, 100))); pokes[self.length, 4] = 50
        if short == "ReadJpeg2000":
            pokes[0x722446, 1] = choose((0, 0, 1, 1, 1)); pokes[0x731D9C, 4] = choose((0, *[0x70] * 9)); pokes[self.missing, 4] = choose((99, 99, 99, FIRST_J2K + rng.randrange(len(J2K)))); pokes[0x722B65, 1] = rng.randrange(2); self.text(pokes, 0x7E39DC, b"some words")
            for i, f in enumerate(self.j2k): pokes[0x7E3ECC + 4 * i, 4] = f
