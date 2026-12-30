"""Bench for triangles drawn without 3D (framework/triangles/fill_*.cpp): grounds of every layout, small pictures, and triangles of a few pixels, some of them far outside.

Small triangles keep a case fast. Colours cover both sides of what the drawers ask for: up to 8 nothing is drawn, from 240 on a pixel counts as solid."""
import struct

PREFIX = "game/fill_"
COLUMNS, ROWS = 32, 24
SIDE = 8  # of a picture
ADDS = 0x731C86
FAR = (0x7FFF0001, 0x7FFFFFFF, 0x7FFF8000)  # rounded up to the next row these come out negative
one = lambda v: int(v * 65536) & 0xFFFFFFFF

def constants_checked(lines):
    """Ways of the drawers that can not happen: the lower and the upper part each ask twice on which side the long side is."""
    out = {}
    for i, y in enumerate(lines[:-1]):
        if y.mnemonic == "jge" and int(y.op_str, 16) in (at := {z.address: z for z in lines}) and at[int(y.op_str, 16)].mnemonic == "jle":
            z = at[int(y.op_str, 16)]; out[f"{z.address:#x}->{int(z.op_str, 16):#x}"] = "the middle corner lies beside the long side: the drawer has left already where they are equal"
    return out

class Grounds:
    def __init__(self, b):
        import random
        self.b, self.m = b, b.m; m = b.m; rng = random.Random(5); b.fixed = getattr(b, "fixed", set())
        self.corners = m.alloc(0x60); self.tint = m.alloc(0x10); self.records = []
        room = m.alloc(4 * COLUMNS * (ROWS + 16)); m.write(room, rng.randbytes(4 * COLUMNS * (ROWS + 16))); self.ground = room + 4 * COLUMNS * 8
        for i in range(0, COLUMNS * (ROWS + 16), 3): m.write(room + 4 * i + 3, bytes([rng.choice((0, 0, 255, 255, 128))]))  # clear and solid ground
        for alphas in ((0, 3, 8, 9, 60, 120, 200, 239, 240, 255), (255,), (4, 8, 9, 12, 30), (230, 239, 240, 245, 255)):
            pixels = m.alloc(4 * SIDE * (SIDE + 8)); m.write(pixels, rng.randbytes(4 * SIDE * (SIDE + 8)))
            for i in range(SIDE * (SIDE + 8)): m.write(pixels + 4 * i + 3, bytes([rng.choice(alphas)]))
            record = m.alloc(0x20); m.put(record, pixels + 4 * SIDE * 4, 13, SIDE - 1 << 16, SIDE - 1 << 16, SIDE, SIDE * SIDE, SIDE); self.records.append(record)
        self.list = m.alloc(20 * 8); self.cut = m.alloc(0x110); self.shape = m.alloc(0x20); self.clip = m.alloc(0x10); self.colour = m.alloc(0x10); self.spare = m.alloc(0x20); table = m.alloc(0x90); self.pictures = []
        for record in self.records:  # the same as pictures of the framework, which only note what they are asked
            picture = m.alloc(0x80); m.put(picture, table); m.put(picture + 0x24, SIDE, SIDE); m.put(picture + 0x38, m.u32(record)); self.pictures.append(picture)
        for at, word in ((0x68, "commit"), (0x7C, "bits")): m.put(table + at, self.stub(lambda x, word=word: (b.outside.append(f"{word} of {x.ecx:#x}"), x.ret(x.u32(x.ecx + 0x38)))))
        b.fixed |= {table + at for at in range(0, 0x90, 4)}; m.call(0x51EE30)
        b.places |= {"Corner*": [self.list], "Corner**": [self.shape], "MemoryPicture*": self.pictures, "Colour*": [self.colour], "Rect*": [self.clip], "TriangleDrawer": [0x4B4720]}
        b.places |= {"FillCorner*": [self.corners], "FillPicture*": self.records, "FillTint*": [self.tint], "void*": [self.ground]}
    def stub(self, act): code = self.m.alloc(16); self.m.replace(code, act); self.b.silent = getattr(self.b, "silent", set()) | {self.m.stand_ins[code]}; return code
    def list_case(self, pokes, rng, name, give):
        """Cutting, choosing and handing over: corners as the program has them, some of them outside of the clip."""
        some = lambda *v: rng.choice(v); word = lambda v: struct.unpack("<I", struct.pack("<f", v))[0]
        x, y, w, h = some(0, 3), some(0, 2), some(8, 14, 20), some(6, 12, 16); [pokes.__setitem__((self.clip + 4 * i, 4), v) for i, v in enumerate((x, y, w, h))]
        near = lambda first, size: some(float(first), float(first + size - 1), rng.uniform(first, first + size), rng.uniform(first, first + size), rng.uniform(first - 6, first + size + 6))
        for i in range(8):
            for at, v in zip(range(0, 16, 4), (near(x, w), near(y, h), rng.uniform(0, .99), rng.uniform(0, .99))): pokes[self.list + 20 * i + at, 4] = word(v)
            pokes[self.list + 20 * i + 16, 4] = rng.getrandbits(32) | some(0, 0xFF000000)
        if rng.random() < .15: at, far = some((0, -30.0), (0, 60.0), (4, -30.0), (4, 60.0)); pokes.update({(self.list + 20 * i + at, 4): word(far) for i in range(3)})  # all of it outside
        white = [255] * 4; other = [rng.randrange(1, 256) for _ in range(4)]; mixed = [some(255, v) for v in other]
        for i, v in enumerate(some(white, white, other, mixed)): pokes[self.colour + 4 * i, 4] = v
        n = some(3, 3, 4, 0); [pokes.__setitem__((self.shape + 4 * i, 4), self.list + 20 * i if i < n else 0) for i in range(6)]
        if name == "Software_ClipTriangle": pokes[self.shape + 8, 4] = self.list + 40; pokes[self.shape + 4, 4] = self.list + 20; pokes[self.shape, 4] = self.list
        give("in", self.shape); give("triangle", self.shape); give("out", self.spare if "Cut" in name else self.cut); give("from", self.list); give("to", self.list + 20)
        if name == "Software_DrawTriangles": give("corners", self.list)
        give("at", word(some(float(x), float(x + w - 1), rng.uniform(0, 20)))); [give(k, word(float(v))) for k, v in (("left", x), ("right", x + w - 1), ("top", y), ("bottom", y + h - 1))]
        give("count", some(0, 2, 3, 4, 6, 8)); picture = rng.choice(self.pictures) if rng.random() < .9 else 0; give("picture", picture if "Draw" in name else self.records[0]); give("clip", self.clip); give("colour", self.colour)
        for at in (0x51, 0x52): pokes[(picture or self.pictures[0]) + at, 1] = int(rng.random() < .3)
        layout = some(0x8888, 0x888, 0x565, 0x555); give("layout", layout if name != "AddTriangleDrawer" or rng.random() < .8 else some(0, 0x444, 0x9999, 0x900)); give("pitch", COLUMNS * (4 if layout & 0x800 else 2)); give("tint", self.tint); give("drawer", rng.getrandbits(24)); give("surface", self.ground)
        if name == "Software_PickDrawer": give("triangle", self.corners); give("textured", int(rng.random() < .8)); rng.random() < .1 and give("layout", some(0x9999, 0x900, 0x444))
    def case(self, pokes, rng, name, exact, give, args):
        pokes.clear()
        if not name.startswith("DrawTriangle"): self.list_case(pokes, rng, name, give)
        if not name.startswith(("DrawTriangle", "Software_Pick")): pokes[ADDS, 1] = int(rng.random() < .3); return
        some = lambda *v: rng.choice(v)
        give("corners" if name != "Software_PickDrawer" else "triangle", self.corners); give("surface", self.ground); give("picture", rng.choice(self.records)); give("whole" if name != "Software_PickDrawer" else "tint", self.tint); give("pitch", some(4 * COLUMNS, 2 * COLUMNS))
        pokes[ADDS, 1] = int(rng.random() < .3); share = rng.choice((1, 8, 65536)); size = some(2, 5, 9, 9); left, top = rng.uniform(0, 12), rng.uniform(0, 12)
        place = lambda base: one(round((base + rng.uniform(0, size)) * share) / share)
        xs, ys = [place(left) for _ in range(3)], [place(top) for _ in range(3)]
        if rng.random() < .15: i = rng.randrange(3); ys[i] = ys[i - 1]
        if rng.random() < .05: xs = [xs[0]] * 3
        if rng.random() < .15:  # so far down that the rows count backwards
            for i in rng.sample(range(3), some(1, 2)): ys[i] = some(*FAR)
        strong = some(0, .3, .9, 1.0)
        for i in range(3):
            colour = lambda: one(some(0, 255, 255, rng.uniform(0, 255)))
            alpha = one(rng.uniform(255 * strong, 255) if strong < 1 else 255)
            reach = lambda: one(rng.uniform(0, SIDE - .01) if rng.random() < .8 else rng.uniform(-1, SIDE + 1.5))
            for at, v in zip(range(0, 0x20, 4), (xs[i], ys[i], alpha, colour(), colour(), colour(), reach(), reach())): pokes[self.corners + 0x20 * i + at, 4] = v
        for i in range(4): pokes[self.tint + 4 * i, 4] = some(256, 255, rng.randrange(257), rng.randrange(200, 257)) if i else some(256, 256, 255, 245, rng.randrange(257))
