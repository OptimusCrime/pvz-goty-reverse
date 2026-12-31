"""Part of the benches for pictures (emublit.py) and fonts (emugraphics.py): the memory shared with other games as it is when another program with a window for it runs.
What the cache does is noted; an entry to be read is one that the original has written itself (fonts) or made by hand (pictures)."""
import random, struct

PATHS = (b"images\\a_picture", b"images/deep\\picture", b"some\\images/one", b"alone", b"images\\a_picture.png", b"x.y", b"a.folder/b", b"")
NAMES = (b"", b"NAME", b"A LONGER NAME THAN THAT")
FONT, PICTURE = ("ImageFont_ReadFromCache", "ImageFont_WriteToCache"), ("DDImage_ReadFromCache", "DDImage_WriteToCache")
ROOM = 0x2000

class Shared:
    """bench: the bench's part that has note(), quiet() and stub()."""
    def __init__(self, bench):
        self.d, self.m = bench, bench.m; m, d = self.m, bench; self.on, self.entry_at = m.alloc(4), m.alloc(4); self.room = m.alloc(ROOM)
        self.paths, self.names = [self.text(t) for t in PATHS], [self.text(t) for t in NAMES]; words = lambda a: m.read(m.u32(a + 4) if m.u32(a + 0x18) > 15 else a + 4, m.u32(a + 0x14))
        def reads(x): d.note(f"look for {words(x.arg(0))} {words(x.arg(1))}"); at = x.u32(self.entry_at); at and x.put(x.arg(2), at); at and x.put(x.arg(3), ROOM); x.ret(int(at != 0), 16)
        def writes(x): d.note(f"room for {words(x.arg(0))} {words(x.arg(1))} {x.arg(2)}"); x.ret(self.room if x.u32(self.on) & 2 else 0, 12)
        d.quiet(0x612510, lambda x: x.ret(x.u32(self.on) & 1)); d.quiet(0x612550, reads); d.quiet(0x612940, writes)
        for at, what in ((0x612780, "read"), (0x612AC0, "written"), (0x612BF0, "told")): d.quiet(at, lambda x, what=what: (d.note(f"{what} {x.arg(0):#x}"), x.ret(1, 4))[1])
        d.quiet(0x6128B0, lambda x: (d.note(f"asks {words(x.arg(0))} {words(x.arg(1))} {words(x.arg(2))}"), x.ret(0, 12))[1])
        self.entries = []
    def text(self, letters):
        m = self.m; a = m.alloc(0x1C); m.write(a, bytes(0x1C)); m.put(a + 0x14, len(letters), max(15, len(letters)))
        if len(letters) > 15: room = m.alloc(len(letters) + 1); m.write(room, letters + b"\0"); m.put(a + 4, room)
        else: m.write(a + 4, letters)
        return a
    def fonts(self, fonts):
        """The entries of these fonts, written by the original's own function, and a program that finds their pictures."""
        m = self.m; m.put(self.on, 3)
        for i, f in enumerate(fonts):
            data = m.u32(f + 0x14); m.write(data + 0xF4, m.read(self.paths[(0, 2, 3)[i]], 0x1C)); m.write(data + 0x110, m.read(self.text((b"", b"fonts\\heading", b"a/heading/that is long")[i]), 0x1C))
            m.call(0x5AB190, self.paths[0], self.names[0], ecx=f); entry = m.alloc(ROOM); m.write(entry, m.read(self.room, ROOM)); self.entries.append(entry)
        m.write(self.room, bytes(ROOM)); m.put(self.on, 0); table = m.alloc(0x110); self.program = m.alloc(8); m.put(self.program, table)
        def finds(x): self.d.note(f"picture {m.read(m.u32(x.arg(1) + 4) if m.u32(x.arg(1) + 0x18) > 15 else x.arg(1) + 4, m.u32(x.arg(1) + 0x14))} {m.u32(x.arg(2) + 0x14)} {x.arg(3)}"); x.put(x.arg(0), 0, self.d.images[1], 0); x.ret(x.arg(0), 16)
        m.put(table + 0x10C, self.d.stub(finds))
    def pictures(self):
        m, r = self.m, random.Random(11)
        for wide, high, palette in ((3, 5, 0), (7, 2, 1), (1, 1, 0), (0, 4, 1), (0, 0, 0)):
            data = struct.pack("<iiI", wide, high, r.choice((0, 5, 0x8001, 0xFFFF)) << 16 | palette) + r.randbytes(0x400 + wide * high if palette else 4 * wide * high) + struct.pack("<ii", 3, 2) + bytes(r.randrange(2) for _ in range(7))
            entry = m.alloc(ROOM); m.write(entry, data); self.entries.append(entry)
    def case(self, pokes, rng, give):
        pokes[self.on, 4] = rng.choice((3, 3, 3, 3, 1, 0)); pokes[self.entry_at, 4] = rng.choice((*self.entries, *self.entries, 0)); give("path", rng.choice(self.paths)); give("name", rng.choice(self.names))
