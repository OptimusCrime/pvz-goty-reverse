"""Bench for the list of pictures, sounds and fonts (framework/misc/resource_*): a list read by the original from a document made up here, and stand-ins for pictures, sounds and fonts."""
import struct

LIST = b"""<ResourceManifest><Resources id="First"><SetDefaults path="art\\" idprefix="IMAGE_"/><Image id="ONE" path="one"/><Image path="two" cols="4" rows="2" anim="loop"/><Image id="MADE" path="!program"/><Image id="LAST" path="a longer path to a picture" alphaimage="x"/></Resources>
<Resources id="Second"><SetDefaults path="sounds" idprefix="SOUND_"/><Sound id="ONE" path="one" volume="0.5"/><Sound id="TWO" path="two" pan="5"/><Sound id="MADE" path="!program"/></Resources>
<Resources id="A longer name of a group"><SetDefaults path="" idprefix="FONT_"/><Font id="ONE" path="one.txt" tags="a b"/><Font id="TWO" path="!sys:Arial" size="12"/><Font id="MADE" path="!program"/><Image id="P" path="p"/></Resources><Resources id="Empty"></Resources></ResourceManifest>"""
KINDS = {"Image": 0x134, "Sound": 0x98, "Font": 0xCC}

class Resources:
    """Part of the bench Misc."""
    def resources(self):
        m, b = self.m, self.b; signed = lambda v: v - (v >> 31 << 32)
        def number(t, base=10):
            t = t.strip(b" \t\r\n"); n = 1 if t[:1] in (b"-", b"+") else 0
            while n < len(t) and t[n:n + 1] in (b"0123456789abcdefABCDEF" if base == 16 else b"0123456789"): n += 1
            return t[:n] if t[:n] not in (b"", b"-", b"+") else None
        def scan(x):
            t, pattern = self.letters(x, x.arg(0)), self.letters(x, x.arg(1))
            if pattern == b"%lf":
                n = max((i for i in range(len(t) + 1) if self.is_real(t[:i])), default=0)
                if n: x.write(x.arg(2), struct.pack("<d", float(t[:n])))
                return x.ret(int(n > 0))
            start = pattern.split(b"%")[0]; t = t[len(start):] if t.startswith(start) else b""  # the letters before the number must be there
            n = number(t, 16 if pattern == b"%x" else 10)
            if n is not None: x.put(x.arg(2), int(n, 16 if pattern == b"%x" else 10))
            x.ret(int(n is not None))
        self.quiet(0x6A0B5D, scan); self.quiet(0x6A0E1B, lambda x: x.ret(int(number(self.letters(x, x.arg(0))) or 0) & 0xFFFFFFFF))
        def word(x):  # strtok
            if x.arg(0): self.rest = x.arg(0)
            between = self.letters(x, x.arg(1)); at = self.rest; t = self.letters(x, at, 0x400) if at else b""; n = len(t) - len(t.lstrip(between)); t = t[n:]
            if not t: self.rest = 0; return x.ret(0)
            end = min((t.index(c) for c in between if c in t), default=len(t)); at += n; self.rest = at + end + 1 if end < len(t) else 0; x.write(at + end, b"\0"); x.ret(at)
        self.quiet(0x6A5C25, word)
        # the program: only what the list asks of it
        self.host = m.alloc(0xA00); table = m.alloc(0x200); m.put(self.host, table); device = self.device = m.alloc(0xE00); self.is3d = device + 0x38; m.put(self.host + 0x3A0, device); say = self.note; told = self.told
        def stub(count, act, table=table, at=0): m.put(table + at, self.stub(lambda x: x.ret(act(x) & 0xFFFFFFFF, 4 * count)))
        self.stub_at = stub; shown = lambda x, i: f"{told(x, x.arg(i))}"
        self.pictures = [self.fake_picture(8, 4), self.fake_picture(4, 4), self.fake_picture(8, 6)]; self.shareds = [m.alloc(8) for _ in range(3)]
        for s, p in zip(self.shareds, self.pictures): m.put(s, p, 1)
        self.fonts = [self.fake_font() for _ in range(2)]; files = m.alloc(8); m.put(files, self.stub(lambda x: (say(f"file picture gone {x.arg(0)}"), x.ret(0, 4)))); self.file_pictures = []
        for w, h in ((8, 4), (4, 2), (2, 2), (8, 6), (4, 4)): f = m.alloc(16); room = m.alloc(4 * w * h); m.put(f, files, w, h, room); [m.put(room + 4 * i, 0x01010101 * (i + 3)) for i in range(w * h)]; self.file_pictures.append(f)
        choose = lambda x, some, i: some[x.u32(self.gives) >> i & 7] if (x.u32(self.gives) >> i & 7) < len(some) else 0
        def shared(x, name, n, new=None):
            say(f"{name} {shown(x, 1)} {shown(x, 2)} {x.u32(0x7230DC):#x} {x.read(self.host + 0x574, 1)} " + str([x.arg(i) for i in range(3, n) if new is None])); s = choose(x, self.shareds, 3)
            if new: x.write(x.arg(new), bytes([x.u32(self.gives) >> 7 & 1]))
            x.put(x.arg(0), s, 0); x.write(x.arg(0) + 8, b"\0"); s and x.put(s + 4, x.u32(s + 4) + 1); return x.arg(0)
        stub(5, lambda x: shared(x, "shares", 5), at=0x108); stub(4, lambda x: shared(x, "shared", 4, 3), at=0x10C); stub(2, lambda x: say(f"reads {shown(x, 0)} {x.arg(1)}") or choose(x, self.pictures, 3), at=0x104)
        sounds = self.sounds = m.alloc(4); voice = m.alloc(0x80); m.put(sounds, voice); m.put(self.host + 0x514, sounds)
        stub(2, lambda x: say(f"sound {x.arg(0)} {shown(x, 1)}") or x.u32(self.gives) >> 8 & 1, voice, 0xC); stub(1, lambda x: say(f"sound gone {x.arg(0)}") or 0, voice, 0x10); stub(3, lambda x: say(f"volume {[x.arg(i) for i in range(3)]}") or 0, voice, 0x18); stub(2, lambda x: say(f"pan {x.arg(0)} {x.arg(1)}") or 0, voice, 0x1C)
        stub(0, lambda x: (x.u32(self.gives) >> 9 & 15) - (4 if x.u32(self.gives) >> 13 & 1 else 0), voice, 0x40)
        q = self.quiet
        q(0x6370E0, lambda x: (say(f"finds {shown(x, 0)} {x.arg(1) & 255}"), x.ret(choose(x, self.file_pictures, 0))))
        q(0x59D9B0, lambda x: (say(f"kept picture {shown(x, 0)} {shown(x, 1)}"), x.ret(self.pictures[0] if not x.u32(self.gives) >> 14 & 3 else 0))); q(0x5AA750, lambda x: (say(f"kept font {shown(x, 0)} {shown(x, 1)}"), x.ret(self.fonts[0] if not x.u32(self.gives) >> 14 & 3 else 0)))
        def font(x, note, n): say(note); x.write(x.ecx, x.read(self.fonts[1], 0x18)); x.ret(x.ecx, 4 * n)
        q(0x5BAEA0, lambda x: font(x, f"windows font {shown(x, 0)} {x.arg(1)} {[x.arg(i) & 255 for i in (2, 3, 4)]}", 5)); q(0x5A7AA0, lambda x: font(x, f"font {x.arg(0):#x} {shown(x, 1)}", 2)); q(0x5A7D20, lambda x: font(x, f"old font {x.arg(0):#x} {shown(x, 1)}", 2))
        q(0x6C0C00, lambda x: (say(f"cast {[x.arg(i) for i in range(1, 5)]}"), x.ret(x.arg(0) if x.u32(self.gives) >> 16 & 3 else 0)))
        self.picture_files()
        # the manager with its list
        a = self.manager = m.alloc(0x140); m.put(0x731CDC, self.host); m.call(0x60A2E0, self.host, ecx=a); self.manager_table = m.alloc(0x40); m.write(self.manager_table, m.read(0x701F84, 0x3C)); self.loads = m.alloc(0x40); m.write(self.loads, m.read(0x701F84, 0x3C))
        for at, n, name in ((0, 3, "common"), (4, 1, "sound"), (8, 1, "picture"), (0xC, 1, "font"), (0x10, 1, "defaults"), (0x1C, 2, "frees"), (0x20, 1, "loads picture"), (0x24, 1, "loads font"), (0x28, 1, "loads sound"), (0x34, 1, "loaded")): m.put(self.loads + at, self.stub(lambda x, name=name, n=n: (say(f"{name} {[self.shown(x.arg(i)) for i in range(n)]}"), x.ret(self.bit(), 4 * n))))
        m.write(self.content, LIST); m.put(self.length, len(LIST)); m.put(self.at, 0); m.put(self.answer, 15); m.put(self.interface, self.reader)
        assert m.call(0x60D780, self.made(b"list.xml"), ecx=a) & 255, m.read(a + 0x88, 0x1C); m.put(a, self.manager_table)
        self.records = {k: [] for k in ("pictures", "sounds", "fonts")}
        for k, at in (("pictures", 0x24), ("sounds", 0x44), ("fonts", 0x64)): self.walk(m.u32(a + at + 0x18), lambda n, k=k: self.records[k].append(m.u32(n + 0x28)), 0x2D)
        self.group_lists = [m.call(0x615EF0, self.made(g), ecx=a + 0x104) & 0xFFFFFFFF for g in (b"First", b"Second", b"A longer name of a group", b"Empty")]; m.call(0x60F1F0, self.made(b"Empty"), ecx=a)
        self.free_records = {}
        for k, size, make, table in (("Image", 0x134, 0x51F580, 0x702004), ("Sound", 0x98, 0x51F660, 0x702010), ("Font", 0xCC, None, 0)):
            r = m.alloc(size); m.call(make, r) if make else m.call(0x60A110, ecx=r); table and m.put(r, table); self.free_records[k] = r
        for r in [r for rs in self.records.values() for r in rs] + list(self.free_records.values()):
            for at in (8, 0x24, 0x40): self.rooms[r + at] = m.alloc(0x400)
            for at in {0x134: (0x8C, 0xA8, 0xC4), 0xCC: (0x88, 0xA4)}.get(next((s for k, s in (("pictures", 0x134), ("fonts", 0xCC)) if r in self.records[k]), {self.free_records["Image"]: 0x134, self.free_records["Font"]: 0xCC}.get(r)), ()): self.rooms[r + at] = m.alloc(0x400)
        for at in (0x88, 0xAC, 0xC8, 0xE4): self.rooms[a + at] = m.alloc(0x400)
        self.tags = [self.element(t) for t in self.element_texts()]; every = [r for rs in self.records.values() for r in rs]
        b.places |= {"ResourceManager*": [a], "PictureResource*": self.records["pictures"], "SoundResource*": self.records["sounds"], "FontResource*": self.records["fonts"], "Resource*": every, "ResourceMap*": [a + 0x24, a + 0x44, a + 0x64], "MemoryPicture*": self.pictures, "PictureRef*": [m.alloc(12)]}
        b.fixed |= {a, a + 0xA8} | {t + i for t in (self.host, table, voice, sounds, self.manager_table) for i in range(0, 0x20, 4)}
        b.outside.clear()
    def is_real(self, t):
        try: float(t); return t.strip() == t and b"_" not in t and t[:1] not in b"nNiI"
        except ValueError: return False
    def walk(self, end, act, mark):
        m = self.m
        def down(n):
            if n != end: down(m.u32(n)); act(n); down(m.u32(n + 8))
        down(m.u32(end + 4))
    def fake_picture(self, w, h):
        m = self.m; p = m.alloc(0x100); table = m.alloc(0x100); m.put(p, table); room = m.alloc(4 * w * h); m.put(p + 0x24, w, h, 1, 1, 0, room); [m.put(room + 4 * i, 0x80402010 + i) for i in range(w * h)]; say = self.note
        def act(at, n, texts=False): m.put(table + at, self.stub(lambda x: (say(f"picture {x.ecx:#x} {at:#x} " + str([self.told(x, x.arg(i)) if texts else x.arg(i) for i in range(n)])), x.ret(1, 4 * n))))
        for at, n in ((0, 1), (0x50, 0), (0x64, 0), (0x68, 0), (0x88, 0)): act(at, n)
        act(0xC8, 2, True); self.b.fixed |= {p, p + 0x24, p + 0x28, p + 0x38}; return p
    def fake_font(self):
        m = self.m; f = m.alloc(0x68); table = m.alloc(0x80); data = m.alloc(0x100); self.font_data = getattr(self, "font_data", []) + [data]; m.put(f, table); m.put(f + 0x14, data); say = self.note
        for at, n, texts in ((0, 1, 0), (0x2C, 0, 0), (0x48, 1, 1), (0x58, 0, 0), (0x5C, 2, 1)): m.put(table + at, self.stub(lambda x, at=at, n=n, texts=texts: (say(f"font {at:#x} {[self.told(x, x.arg(i)) if texts else x.arg(i) for i in range(n)]}"), x.ret(self.fonts[1] if at == 0x2C else 1, 4 * n))))
        self.b.fixed |= {f}; return f
    def element(self, letters):
        """The original reads a tag."""
        m = self.m; e = m.alloc(0xEC); m.call(0x447FF0, e); m.write(self.content, letters + b"\0"); m.put(self.length, len(letters)); m.put(self.at, 0); m.put(self.xml + 4, self.open); m.write(self.xml + 0x24, b"\0\0\0"); m.write(self.xml + 0x64, b"\0"); m.put(self.xml + 0x18, m.u32(self.xml + 0x14)); assert m.call(0x5F5050, e, ecx=self.xml) & 255, letters; return letters, e
    def element_texts(self):
        extra = [b"", b'anim="none"', b'anim="once" framedelay="7" cols="3"', b'anim="pingpong" rows="5" begindelay="9" enddelay="20"', b'anim="Loop" cols="4" perframedelay="1,2,3,4"', b'anim="loop" cols="2" framemap="0,1,1,0"', b'anim="else"', b'nopal="1" a4r4g4b4="1" ddsurface="1"', b'nobits="1" a8r8g8b8="1"', b'nobits3d="1" minsubdivide="1"', b'nobits2d="1" noalpha="1"', b'alphaimage="b" alphagrid="c"', b'alphacolor="FF00" variant="v"', b'alphacolor="q" rows="2" cols="6"']
        out = [b'<Image id="NEW" path="new" ' + e + b">" for e in extra] + [b'<Image path="a folder/file.gif">', b'<Image id="ONE" path="again" rows="3">', b'<Image id="x">', b'<Image id="P" path="!program">', b'<Image id="P" path="!else">']
        out += [b'<Sound id="NEW" path="new" ' + e + b">" for e in (b"", b'volume="0.25"', b'volume="loud" pan="left"', b'pan="-3"')] + [b'<Sound id="ONE" path="again" pan="2">', b"<Sound>"]
        out += [b'<Font id="NEW" path="' + e + b">" for e in (b'new"', b'new" image="i" tags="t u"', b'!sys:Name"', b'!sys:Name" size="0"', b'!sys:Name" size="-3"', b'!sys:Name" size="12"', b'!sys:Name" size="9" bold="1" underline="1"', b'!sys:Name" size="9" italic="1" shadow="1"', b'!syx:Name"')] + [b'<Font id="ONE" path="!sys:Again" size="8">', b"<Font>"]
        return out + [b"<SetDefaults>", b'<SetDefaults path="a/">', b'<SetDefaults path="b" idprefix="X_">', b'<SetDefaults idprefix="A longer start of names_">']
    def picture_files(self):
        m = self.m; say = self.note; choose = lambda x, i: self.file_pictures[x.u32(self.gives) >> i & 3] if x.u32(self.gives) >> i + 2 & 3 == 0 else 0
        for i, (at, name) in enumerate(((0x632340, "tga"), (0x636770, "jpg"), (0x632590, "gif"), (0x636CD0, "jp2"), (0x6320F0, "png"))): self.quiet(at, lambda x, i=i, name=name: (say(f"reads {name} {self.told(x, x.arg(0))}"), x.ret(choose(x, 4 * i + 2 * (b"_" in self.letters(x, x.u32(x.arg(0) + 4) if x.u32(x.arg(0) + 24) > 15 else x.arg(0) + 4))))))
        self.jpeg = j = m.alloc(0x40); errors = self.jpeg_errors = m.alloc(0x20); rooms = m.alloc(8); self.jpeg_source = s = m.alloc(0x28); m.put(j, errors, rooms); m.put(errors, self.stub(lambda x: (say("jpeg stops"), x.ret(0))), self.stub(lambda x: (say(f"jpeg warns {x.arg(1)}"), x.ret(0)))); m.put(rooms, self.stub(lambda x: (say(f"jpeg room {x.arg(1)} {x.arg(2)}"), x.ret(x.alloc(x.arg(2)))))); m.put(s + 0x20, m.alloc(0x1000))
        for a in (0x7E39F8, 0x7E39C0, 0x7E39DC): m.put(a, 0, 0, 0, 0, 0, 0, 15); self.rooms[a] = m.alloc(0x400)
        self.b.places |= {"FilePicture*": self.file_pictures, "JpegBase*": [j]}; self.b.fixed |= {j, j + 4, errors, errors + 4, rooms, s + 0x20}
    def picture_case(self, names):
        rng, give, pokes = self.rng, self.give, self.pokes; choose = rng.choice; short = self.name.split("_")[1]; path = self.texts[0]; self.text(pokes, path, choose((b"one.gif", b"art\\two", b"a/b.c/three", b"a longer path\\picture.png", b"x.JPG", b"dir.x\\y", b"", b"q.tga", b"r.j2k", b"s.jp2", b"t.bmp", b"a/u.gif", b"a\\b/v"))); give("path", path) if names.get("path") == "Text*" else None
        pokes[0x722447, 1] = int(rng.random() < .8); pokes[0x7230DC, 4] = choose((0xFFFFFF, 0x102030)); pokes[self.interface, 4] = self.reader; pokes[self.answer, 4] = choose((15, 15, 15, 0)); pokes[self.gives, 4] = rng.getrandbits(32); pokes[0x722446, 1] = 0; pokes[0x731D9C, 4] = choose((0, 0x70)); pokes[0x731FB0, 4] = self.interface
        for f in self.file_pictures: give("picture", f) if short in ("DestructImage", "DeleteImage") else None
        if short == "ConstructImage": give("picture", self.content + 0x100)
        give("flags", rng.randrange(2)); data = None
        if short == "ReadTga": w, h = rng.randrange(5), rng.randrange(5); data = struct.pack("<BBBHHBHHHHBB", 0, 0, 2, 0, 0, 0, 0, 0, w, h, choose((32, 32, 32, 24)), choose((40, 40, 40, 8))) + bytes(rng.randrange(256) for _ in range(4 * w * h))
        if short == "ReadGif": data = self.gif()
        self.library_case(short)
        if short == "ReadGifBlock": data = bytes([choose((0, 3, 9))]) + bytes(range(20)); give("to", self.content + 0x4000)
        if short.startswith("Jpeg"):
            data = choose((b"", bytes(range(50)), bytes(50) * 100)); s = self.jpeg_source; pokes[self.jpeg + 0x18, 4] = s if short != "JpegSetSource" else choose((0, s)); pokes[s + 0x1C, 4] = self.open; pokes[s + 0x24, 1] = rng.randrange(2); pokes[s, 4] = self.content + 0x5000; pokes[s + 4, 4] = choose((0, 7, 100)); give("count", choose((0, -3, 5, 7, 40, 200))); give("file", self.open)
        for k in ("file",): k in names and give(k, self.open)
        if short.startswith("J2K"): give("room", self.content + 0x4000); give("count", 5); give("to", 3)
        if data is not None: self.bytes_at(pokes, self.content, data + b"\0"); pokes[self.length, 4] = len(data)
        pokes[self.at, 4] = 0
    def gif(self):
        """A small file as the format wants it, sometimes damaged."""
        rng = self.rng; choose = rng.choice; big = rng.random() < .05; depth = choose((1, 2, 3, 4)) if not big else 7; w, h = (78, 70) if big else (0 if rng.random() < .05 else rng.randrange(1, 9), 0 if rng.random() < .05 else rng.randrange(1, 18)); colors = lambda n: bytes(rng.randrange(256) for _ in range(3 << n))
        shared, own = rng.random() < .7, rng.random() < .5; out = choose((b"GIF89a", b"GIF89a", b"GIF87a", b"GIF88a")) + struct.pack("<HHBBB", w, h, 0x80 * shared | depth - 1, 0, 0) + (colors(depth) if shared else b""); block = lambda d: bytes([len(d)]) + d
        for _ in range(rng.randrange(3)): out += b"!" + choose((b"\xf9" + block(bytes([choose((0, 1, 9)), 5, 0, rng.randrange(1 << depth)])), b"\xfe" + block(b"a remark") + block(b"and more"), b"\xfe", b"\xff" + block(b"NETSCAPE2.0") + block(b"\1\2\3"), b"\xff" + block(b"ELSEWHERE1.0") + block(b"\1\2\3"), b"\xff", b"\x01" + block(b"some") , b"\x01")) + b"\0"
        if rng.random() < .1: return out + choose((b";", b"", b"??;"))
        if big:  # a table that fills up
            first = choose((11, 11, 12)); count = 2100 if first == 11 else 8; w, h = 60, 40; value = sum((rng.randrange(1 << depth) if i else 1 << first) << i * (first + 1) for i in range(count)); data = value.to_bytes(count * (first + 1) // 8 + 1, "little")
            return out[:6] + struct.pack("<HHBBB", w, h, 0x80 | depth - 1, 0, 0) + colors(depth) + b"," + struct.pack("<HHHHBB", 0, 0, w, h, 0, first) + b"".join(block(data[i:i + 255]) for i in range(0, len(data), 255)) + b"\0;"
        bits = max(depth, 2); clear = 1 << bits; points = [rng.randrange(1 << depth) if big or rng.random() < .5 else 0 for _ in range(w * h)]; codes = []; table = {}; size = bits + 1; following = clear + 2; value = count = 0
        def send(code): nonlocal value, count; value |= code << count; count += size
        send(clear); row = ()
        for i, p in enumerate(points):
            if len(row) == 0: row = (p,); continue
            if row + (p,) in table or len(row) == 0: row += (p,); continue
            send(table[row] if len(row) > 1 else row[0]); table[row + (p,)] = following; following += 1
            if following > 1 << size and size < 12: size += 1
            row = (p,)
            if not big and rng.random() < .05: send(row[0]); send(clear); table, size, following, row = {}, bits + 1, clear + 2, ()
        if row: send(table[row] if len(row) > 1 else row[0])
        send(clear + 1); data = value.to_bytes((count + 7) // 8, "little"); data = bytearray(data)
        if data and rng.random() < .15: data[rng.randrange(len(data))] = rng.randrange(256)
        cut = choose((255, 255, 40)); body = b"".join(block(bytes(data[i:i + cut])) for i in range(0, len(data), cut)) + b"\0"
        if rng.random() < .1: body = body[:len(body) // 2]
        return out + b"," + struct.pack("<HHHHB", 0, 0, w, h, 0x80 * own | 0x40 * (rng.random() < .4) | depth - 1) + (colors(depth) if own else b"") + bytes([bits]) + body + b";"
    def resource_case(self, names):
        rng, give, pokes, name, m = self.rng, self.give, self.pokes, self.name, self.m; choose = rng.choice; short = name.split("_")[1]; a = self.manager; text = lambda at, *some: self.text(pokes, at, choose(some))
        pokes[0x731CDC, 4] = self.host; pokes[self.host + 0x574, 1] = rng.randrange(2); pokes[self.is3d, 1] = rng.randrange(2); pokes[self.gives, 4] = rng.getrandbits(32); pokes[self.interface, 4] = self.reader; pokes[self.xml + 4, 4] = self.open
        real = short in ("ParseList",) or short.startswith(("Parse", "DoParse")) and rng.random() < .6 or short in ("ParseImage", "ParseSound", "ParseFont") or short.startswith("Load") and rng.random() < .3
        for i in range(0, 0x3C, 4): pokes[self.manager_table + i, 4] = m.u32(self.loads + i) if not real else m.u32(0x701F84 + i)
        if short in ("LoadImage", "LoadFont", "LoadSound"): pokes[self.manager_table + 0x34, 4] = m.u32(self.loads + 0x34)
        if short == "DeleteResources": pokes[self.manager_table + 0x1C, 4] = m.u32(self.loads + 0x1C)
        pokes[a + 0xA4, 1] = int(rng.random() < .12); pokes[a + 0xA8, 4] = self.host; text(a + 0x88, b"", b"a fault that was there before"); text(a + 0xAC, b"First", b"", b"New group"); text(a + 0xC8, b"", b"art/"); text(a + 0xE4, b"", b"IMAGE_", b"SOUND_", b"FONT_")
        for i in (0x100, 0x101, 0x102): pokes[a + i, 1] = rng.randrange(2)
        group = choose(self.group_lists); pokes[a + 0x124, 4] = group if short != "LoadNext" else choose((0, group, group, group, group)); at = m.u32(m.u32(group + 0x14))
        for _ in range(choose((0, 0, 1, 2))): at = at if at == m.u32(group + 0x14) else m.u32(at)
        pokes[a + 0x128, 4], pokes[a + 0x12C, 4] = m.u32(group), at
        for p in self.records["pictures"] + [self.free_records["Image"]]:
            pokes[p + 0x80, 4] = choose((0, *self.shareds)); pokes[p + 0x84, 4] = choose((0, 0, 0, self.pictures[1])); pokes[p + 0x88, 1] = int(pokes[p + 0x84, 4] and rng.random() < .8)
            for i in range(0xE0, 0xE7): pokes[p + i, 1] = rng.randrange(2)
            pokes[p + 0xE8, 4], pokes[p + 0xEC, 4] = choose(((1, 1), (1, 2), (2, 2), (2, 4))); pokes[p + 0xF0, 4] = rng.getrandbits(24); pokes[p + 0xF4, 4] = choose((0, 0, 3)); text(p + 0x8C, b"", b"alpha"); text(p + 0xA8, b"", b"grid")
        for p in self.records["sounds"] + [self.free_records["Sound"]]: pokes[p + 0x80, 4] = choose((-1 & 0xFFFFFFFF, 0, 3)); pokes[p + 0x88, 4], pokes[p + 0x8C, 4] = choose(((0, 0xBFF00000), (0, 0), (0, 0x3FE00000))); pokes[p + 0x90, 4] = choose((0, 4, -7 & 0xFFFFFFFF))
        for p in self.records["fonts"] + [self.free_records["Font"]]:
            pokes[p + 0x80, 4] = choose((0, *self.fonts)); pokes[p + 0x84, 4] = choose((0, self.pictures[1])); pokes[p + 0xC8, 4] = rng.randrange(1, 30); text(p + 0x88, b"", b"", b"picture"); text(p + 0xA4, b"", b"one", b" a, b", b"tag  more\ttags", b"long tag of many letters, "); text(p + 0x40, b"one.txt", b"!ref:FONT_ONE", b"!ref:FONT_MADE", b"!ref:NONE", b"!re", b"!ref")
            for i in range(0xC0, 0xC5): pokes[p + i, 1] = rng.randrange(2)
        for p in [r for rs in self.records.values() for r in rs]: pokes[p + 0x7C, 1] = int(rng.random() < .25)
        for d in self.font_data: pokes[d + 0x88, 1] = int(rng.random() < .8)
        for f in self.fonts: pokes[f + 0x14, 4] = choose((0, self.font_data[0], self.font_data[0], self.font_data[1]))
        for p in self.pictures:
            for i in (0x52, 0x54, 0x55, 0x78): pokes[p + i, 1] = rng.randrange(2)
            pokes[p + 0x44, 4] = rng.randrange(16); pokes[p + 0x70, 4] = choose((0, 1))
        for s in self.shareds: pokes[s + 4, 4] = choose((1, 2))
        words = self.texts[1]; text(words, b"First", b"Second", b"", b"Empty", b"A longer name of a group", b"New group")
        if "id" in names: text(words, b"IMAGE_ONE", b"IMAGE_two", b"IMAGE_MADE", b"FONT_ONE", b"FONT_TWO", b"FONT_MADE", b"SOUND_ONE", b"none", b"FONT_P"); give("id", words)
        for k in ("group", "path"): names.get(k) == "Text*" and give(k, words)
        if short == "ReadIntegerList": text(words, b"", b"1", b"1,2,3", b"-4, 5,,6,", b"x,7"); give("text", words); give("numbers", self.b.places["Row<int>*"][0])
        if "element" in names:
            tag = {"ParseImage": b"<Image", "ParseSound": b"<Sound", "ParseFont": b"<Font", "ParseSetDefaults": b"<SetDefaults"}.get(short, b""); some = [e for t, e in self.tags if t.startswith(tag)]; give("element", choose(some))
        if short == "ParseCommonResource": k = choose(("Image", "Sound", "Font")); give("resource", self.free_records[k]); give("map", a + {"Image": 0x24, "Sound": 0x44, "Font": 0x64}[k]); some = [e for t, e in self.tags if t.startswith(b"<" + k.encode())]; give("element", choose(some))
        if short in ("LoadAlphaImage", "LoadAlphaGrid"): give("picture", choose(self.pictures))
        if short == "ReplaceImage": give("picture", choose((0, self.pictures[0])))
        if short.startswith("Delete") and "flags" in names: give("flags", rng.randrange(2))
        if short in ("DeleteSoundRes", "DeleteFontRes", "ConstructFontRes"):
            k = "Sound" if "Sound" in short else "Font"; give("sound" if k == "Sound" else "font", self.free_records[k])
        if short == "Construct": give("program", self.host); give("manager", self.content)
        if short == "FreeSet60a4a0": give("map", a + 0x24)
        if short == "FreeMap60a500": give("groups", a + 0x104)
        inside = lambda: b"".join(choose((*(t[:-1] + b"/>" for t, _ in self.tags), b'<Image id="A" path="a"/>', b'<Sound id="B" path="b"/>', b'<Font id="C" path="c"/>', b'<Image id="D" path="d">', b'<Font id="E" path="e">', b'<Sound id="F" path="f">', b"<SetDefaults>", b"<Else/>", b"words", b"<!-- c -->", b"<?c d?>")) for _ in range(choose((0, 1, 1, 2, 3))))
        groups = lambda: b"".join(choose((b'<Resources id="Next">', b'<Resources id="Next">', b"<Resources>", b"<Else>", b"text", b"")) + inside() + choose((b"</Resources>", b"</Resources>", b"</Resources>", b"")) for _ in range(rng.randrange(3)))
        if short.startswith(("Parse", "DoParse", "Fail")):
            doc = {"ParseResources": lambda: inside() + choose((b"</Resources>", b"</Resources>", b"")), "DoParseResources": lambda: groups() + choose((b"</ResourceManifest>", b""))}.get(short, lambda: choose((b"", b"<!-- c -->", b"words")) + choose((b"<ResourceManifest>", b"<ResourceManifest>", b"<ResourceManifest>", b"<Else>", b"")) + groups() + b"</ResourceManifest>")()
            self.bytes_at(pokes, self.content, doc[:1500]); pokes[self.length, 4] = len(doc[:1500]); pokes[self.at, 4] = 0; pokes[a + 0x84, 4] = self.xml if short != "Fail" else choose((0, self.xml, self.xml)); pokes[self.xml + 0x18, 4] = m.u32(self.xml + 0x14); pokes[self.xml + 0x20, 4] = 0x612F80
            for i in (0x24, 0x25, 0x26): pokes[self.xml + i, 1] = 0
            text(self.xml + 0x28, b"", b"list.xml"); text(self.xml + 0x44, b"", b"a fault of the reader"); text(self.xml + 0x68, {"ParseResources": b"ResourceManifest/Resources", "DoParseResources": b"ResourceManifest"}.get(short, b"")); pokes[self.xml + 0x60, 4] = choose((0, 1, 40)); pokes[self.xml + 0x64, 1] = int(rng.random() < .1); pokes[self.xml + 0x65, 1] = 0
