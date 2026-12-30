"""Bench for the sounds and the music of the framework (game/sound_*.cpp): managers, voices and pieces of music made by hand.
DirectSound, the mixer of Windows, BASS and FMOD are only stand-ins that note what they are asked and give made-up answers; nothing is heard."""
import struct
from emuwidgets import checks as asserts
from emusoundfiles import Files

PREFIX = "game/sound_"
MAP_CALLS = {"bass": {0x10: 4, 0x14: 5, 0x18: 0, 0x1C: 0, 0x20: 0, 0x24: 3, 0x34: 2, 0x3C: 1, 0x40: 2, 0x44: 1, 0x48: 4, 0x50: 3, 0x58: 2, 0x5C: 1, 0x90: 1, 0x98: 1, 0xA8: 3, 0xB0: 1},
             "fmod": {0x14: 0, 0x3C: 2, 0x40: 1, 0x44: 2, 0x48: 2, 0x4C: 2, 0x50: 1, 0x64: 1, 0x68: 1, 0x6C: 2, 0x70: 2, 0x74: 2, 0x78: 2, 0x7C: 1}}
BUFFER = {8: 1, 0x20: 2, 0x24: 2, 0x30: 4, 0x34: 2, 0x3C: 2, 0x40: 2, 0x44: 2, 0x48: 1}  # arguments, the buffer itself included
REFUSED = (0x8878000A, 0x88780032, 0x80070057, 0x8007000E, 0x887800AA, 0x80004005, 0x88780001)

def checks(lines):
    out = asserts(lines)
    for i, y in enumerate(lines):
        if y.mnemonic == "jne" and i and lines[i - 1].mnemonic == "xor" and len(set(lines[i - 1].op_str.split(", "))) == 1: out[f"{y.address:#x}->{int(y.op_str, 16):#x}"] = "the compiler's constant: register set to 0 right before"
    return out

class Sounds:
    def __init__(self, b):
        self.b, self.m = b, b.m; m = b.m; b.silent = getattr(b, "silent", set()); b.fixed = getattr(b, "fixed", set()); self.answer = m.alloc(4); self.bits = m.alloc(4); self.change = m.alloc(4); self.state = m.alloc(4); self.clock = m.alloc(4); self.number = m.alloc(4); self.none = m.alloc(4)
        self.buffers = [m.alloc(8) for _ in range(6)]; table = m.alloc(0x60); [m.put(a, table) for a in self.buffers]
        for at, n in BUFFER.items(): m.put(table + at, self.stub(lambda x, at=at, n=n: self.buffer(x, at, n)))
        self.device = m.alloc(8); table = m.alloc(0x40); m.put(self.device, table)
        m.put(table + 8, self.stub(lambda x: (self.note("device gone"), x.ret(0, 4)))); m.put(table + 0x18, self.stub(lambda x: (self.note(f"device shared {x.arg(1):#x} {x.arg(2)}"), x.ret(0, 12)))); m.put(table + 0x14, self.stub(self.copy))
        table = m.alloc(0x40)
        for at, pop in ((0, 4), (4, 0), (8, 8), (0xC, 4), (0x20, 0), (0x24, 0), (0x28, 0)): m.put(table + at, self.stub(lambda x, at=at, pop=pop: self.voice(x, at, pop)))
        self.voices = [m.alloc(0x40) for _ in range(34)]; [m.put(v, table) for v in self.voices]; self.manager = g = m.alloc(0x30A0); m.write(g, bytes(0x30A0)); [m.put(v + 4, g) for v in self.voices]
        for i in range(256): m.put(g + 0x404 + 0x1C * i + 0x14, 0, 15)
        for i in (0, 3, 255): room = m.alloc(0x20); m.write(room, b"a long name of a sound"); m.put(g + 0x404 + 0x1C * i + 4, room); m.put(g + 0x404 + 0x1C * i + 0x14, 22, 31)
        self.players = []; self.nodes = {}; table = m.alloc(0x40); [m.put(table + at, self.stub(lambda x, at=at, pop=pop: (self.note(f"player {at:#x} {x.arg(0) if pop else ''}"), x.ret(0, pop)))) for at, pop in ((0xC, 4), (0x18, 0))]
        for count in (0, 1, 3, 7):
            p = m.alloc(0x40); proxy = m.alloc(8); m.put(proxy, p + 4); m.put(p, table, proxy); head = m.alloc(0x48); nodes = [m.alloc(0x48) for _ in range(count)]; m.put(p + 4 + 0x18, head, count)
            def grow(part, up):  # a tree with all branches of the same length
                if not part: return head
                mid = len(part) // 2; n = part[mid]; m.put(n, grow(part[:mid], n), up, grow(part[mid + 1:], n), 0, 10 * nodes.index(n) - 10); m.write(n + 0x40, b"\1\0"); return n
            root = grow(nodes, head); m.put(head, nodes[0] if nodes else head, root, nodes[-1] if nodes else head); m.write(head + 0x40, b"\1\1"); self.players.append(p); self.nodes[p] = nodes
            b.fixed |= {proxy, p, p + 4, p + 0x1C, p + 0x20, *(n + at for n in (*nodes, head) for at in (0, 4, 8, 0x10, 0x40, 0x41, *range(0x20, 0x38, 4)))}
        self.libraries = {}
        for word, slot in (("bass", 0x731D84), ("fmod", 0x731D8C)):
            l = self.libraries[word] = m.alloc(0x100); m.put(slot, l); table = m.alloc(8); m.put(l, table); m.put(l + 4, 0x7000); m.put(table, self.stub(lambda x, word=word: (self.note(f"delete {word} {x.arg(0)}"), x.ret(0, 4))))
            for at, n in MAP_CALLS[word].items(): m.put(l + at, self.stub(lambda x, word=word, at=at, n=n: self.library(x, word, at, n)))
            b.fixed |= {l + at for at in range(0, 0x100, 4) if at != 8} | {table}
        def slot(at, name, count, value): m.put(at, self.stub(lambda x: (self.note(f"{name}({', '.join(self.shown(x.arg(i)) for i in range(count))})"), x.ret(value(x) & 0xFFFFFFFF, 4 * count))))
        def counted(by):
            def act(x): x.put(x.arg(0), x.u32(x.arg(0)) + by); return x.u32(x.arg(0))
            return act
        slot(0x6D508C, "clock", 0, lambda x: x.u32(self.clock)); slot(0x6D52A4, "message", 4, lambda x: 1); slot(0x6D50C0, "unload", 1, lambda x: 1); slot(0x6D5164, "one more", 1, counted(1)); slot(0x6D50C4, "one less", 1, counted(-1))
        def opened(x): x.put(x.arg(0), 0x4D4D); self.note(f"mixer {[x.arg(i) for i in range(1, 5)]}"); x.ret(0, 20)
        def line(x): p = x.arg(1); self.note(f"mixer line {x.arg(0):#x} {x.u32(p):#x} {x.u32(p + 0x18):#x} {x.arg(2)}"); x.put(p + 0xC, x.u32(self.number) + 0x100); x.ret(0, 12)
        def controls(x): p = x.arg(1); self.note(f"mixer controls {x.arg(0):#x} {[hex(x.u32(p + at)) for at in (0, 4, 8, 16)]} {x.arg(2)}"); x.put(x.u32(p + 20) + 4, x.u32(self.number) + 0x200); x.ret(0, 12)
        def details(x, write=False):
            p = x.arg(1); self.note(f"mixer {'write' if write else 'read'} {x.arg(0):#x} {[hex(x.u32(p + at)) for at in range(0, 20, 4)]} {hex(x.u32(x.u32(p + 20))) if write else ''} {x.arg(2)}")
            if not write: x.put(x.u32(p + 20), x.u32(self.state))
            x.ret(0, 12)
        m.put(0x6D5410, self.stub(opened)); m.put(0x6D541C, self.stub(line)); m.put(0x6D5414, self.stub(controls)); m.put(0x6D5418, self.stub(details)); m.put(0x6D542C, self.stub(lambda x: details(x, True)))
        slot(0x6D5428, "mixer abilities", 3, lambda x: 0); slot(0x6D5420, "mixer closed", 1, lambda x: 0)
        for at in (0x69FD92, 0x68EAD7): self.quiet(at, lambda x: (self.note(f"new {x.arg(0):#x}"), x.ret(x.alloc(max(x.arg(0), 1)))))
        for at in (0x69FD0A, 0x6A00DB): self.quiet(at, lambda x: (self.note(f"free {self.shown(x.arg(0))}"), x.ret(0)))
        def load(x, word="bass", size=0xD4): self.note(f"load {x.arg(0):#x}"); x.write(x.ecx, x.read(self.libraries[word], size)); x.put(x.ecx + 4, x.u32(self.answer) & 1); x.ret(x.ecx, 4)
        self.quiet(0x62BAB0, load); self.quiet(0x62DC90, lambda x: load(x, "fmod", 0x80)); self.quiet(0x6A1EC4, lambda x: (self.note(f"end {x.arg(0)}"), x.ret(0)))
        slot(0x6D50D0, "open", 7, lambda x: -1 if x.u32(self.answer) else 0x77); slot(0x6D50EC, "close", 1, lambda x: 1)
        def written(x): self.note(f"times {x.arg(0):#x} {x.arg(1)} {x.arg(2)}"); x.put(x.arg(3), x.u32(self.number), 7); x.ret(1, 16)
        m.put(0x6D50E8, self.stub(written)); table = m.alloc(0x40); m.put(g, table); m.put(table + 0xC, self.stub(lambda x: (lambda bit: (self.note(f"load into {x.arg(0)} {x.arg(1):#x}"), x.ret(0xABCD00 | bit, 8)))(self.bit())))
        self.names = [m.alloc(0x1C) for _ in range(3)]
        for a, word in zip(self.names, (b"a long name of a sound", b"short", b"")):
            room = m.alloc(0x20); m.write(room, word); m.put(a + 0x14, len(word), 31 if len(word) > 15 else 15); m.put(a + 4, room) if len(word) > 15 else m.write(a + 4, word)
        b.places["Text*"] = self.names; b.fixed |= {a + at for a in self.names for at in range(0, 0x1C, 4)} | {g + 0x404 + at for at in range(0, 0x1C00, 4)}
        self.archive = m.alloc(8); inner = m.alloc(8); table = m.alloc(0x40); m.put(0x731D80, self.archive); m.put(self.archive, inner); m.put(inner, table)
        for at, n in ((0xC, 3), (0x10, 1), (0x14, 4), (0x28, 1)): m.put(table + at, self.stub(lambda x, at=at, n=n: (self.note(f"archive {at:#x} {[hex(x.arg(i)) for i in range(n)]} of {x.ecx:#x}"), x.ret(x.u32(self.number), 4 * n))))
        self.quiet(0x627E60, lambda x: x.ret(x.u32(self.answer) & 1))
        for at, n in ((0x6A1671, 3), (0x6A1893, 1), (0x6A134B, 4), (0x6A4B8F, 1)): self.quiet(at, lambda x, at=at, n=n: (self.note(f"disk {at:#x} {[hex(x.arg(i)) for i in range(n)]}"), x.ret(x.u32(self.number))))
        self.file = m.alloc(0x10); b.places |= {"SoundManager*": [g], "Voice*": self.voices, "BassPlayer*": self.players, "FmodPlayer*": self.players, "MusicPlayer*": self.players, "PieceTree*": [p + 4 for p in self.players], "MusicLibrary*": list(self.libraries.values()), "SoundFile*": [self.file], "Piece*": [m.alloc(0x30)]}
        b.fixed |= {g + at for at in (0, 0x2004, 0x3094, 0x3088, 0x308C, *range(4, 0x2004, 4), *range(0x2408, 0x2C08, 4), *range(0x3008, 0x3088, 4))} | {v + at for v in self.voices for at in (0, 4, 8, 0xC, 0x18, 0x1C, 0x28, 0x2C)} | set(self.buffers) | {self.device, self.archive, inner, 0x731D80, 0x731D84, 0x731D8C}
        tables = {m.u32(a) for a in (*self.buffers, self.device, self.voices[0], g, self.players[0], inner, *self.libraries.values())}
        b.fixed |= {t + at for t in tables for at in range(0, 0x60, 4)}  # the lists of functions stay whole
        self.files = Files(self)
    # stand-ins
    def note(self, text): self.b.outside.append(text)
    def quiet(self, at, act): self.m.replace(at, act); self.b.silent.add(self.m.stand_ins[at])
    def stub(self, act): code = self.m.alloc(16); self.quiet(code, act); return code
    def shown(self, v): return "stack" if 0x0F000000 <= v < 0x0F100000 else f"{v:#x}"
    def bit(self): return self.m.u32(self.bits) >> len(self.b.outside) % 31 & 1
    def buffer(self, x, at, n):
        self.note(f"buffer {at:#x}({', '.join(self.shown(x.arg(i)) for i in range(n))})"); bit = self.bit()
        if at == 0x20: x.put(x.arg(1), 22050 + x.u32(self.number))
        if at == 0x24: x.put(x.arg(1), x.u32(self.state))
        if at == 0x48 and x.u32(self.change) & 1: [x.put(v + 0xC, self.buffers[5]) for v in self.voices if x.u32(v + 0xC) == x.arg(0)]  # it has another one now
        x.ret(x.u32(self.answer) if at in (0x24, 0x30) else 0, 4 * n)
    def copy(self, x):
        self.note(f"copy of {x.arg(1):#x}"); answer = x.u32(self.answer); x.put(x.arg(2), 0 if answer and x.u32(self.none) else self.buffers[4]); x.ret(answer, 12)
    def voice(self, x, at, pop):
        who = x.ecx; self.note(f"voice {at:#x}({', '.join(hex(x.arg(i)) for i in range(pop // 4))}) of {who:#x}"); bit = self.bit(); change = x.u32(self.change)
        if at in (0x20, 0x28) and change & 1 and bit:  # its place is empty meanwhile, or another one is there
            for i in range(32):
                if x.u32(self.manager + 0x3008 + 4 * i) == who: x.put(self.manager + 0x3008 + 4 * i, 0 if at == 0x28 else self.voices[33])
        if at == 0x20: x.write(who + 0x10, b"\0"); change & 2 and x.put(who + 0xC, 0)
        if at == 4: x.write(who + 0x12, b"\1")
        x.ret(0xABCD00 | bit, pop)
    def library(self, x, word, at, n):
        self.note(f"{word} {at:#x}({', '.join(self.shown(x.arg(i)) for i in range(n))})"); bit = self.bit(); change = x.u32(self.change)
        if change & 1 and bit:  # the pieces change in the meantime
            for node in self.nodes[self.player]: x.put(node + 0x18, x.u32(node + 0x18) ^ 0x30 if x.u32(node + 0x18) else 0x55)
        if change & 2 and bit and word == "bass": x.write(self.libraries[word] + 8, bytes([x.read(self.libraries[word] + 8, 1)[0] ^ 1]))
        x.ret(x.u32(self.state) + bit & 3 if at == 0x5C else 0xABCD00 | bit, 4 * n)
    def case(self, pokes, rng, name, exact, give, args):
        m = self.m; b = self.b; g = self.manager; names = {a: k for k, a in args}
        for k in [k for k in pokes if k[0] in b.fixed or k[0] in range(0x731D80, 0x731D94)]: del pokes[k]
        def real(at, v): low, high = struct.unpack("<II", struct.pack("<d", v)); pokes[at, 4], pokes[at + 4, 4] = low, high
        def argument(arg, v): low, high = struct.unpack("<II", struct.pack("<d", v)); give(arg, low); give(arg + " high", high)
        share = lambda: rng.choice((0.0, 0.0, 1.0, .5, .015, .01, .02, .85, rng.random(), rng.random() * 2, -.1))
        for a in (self.bits, self.number): pokes[a, 4] = rng.getrandbits(31) if a == self.bits else rng.randrange(1000)
        pokes[self.answer, 4] = rng.choice((0, 0, 0, 1, *REFUSED)); pokes[self.change, 4] = rng.randrange(4); pokes[self.none, 4] = int(rng.random() < .8); pokes[self.state, 4] = rng.choice((0, 1, 2, 3, 3, 65535, 0x80000001)); now = pokes[self.clock, 4] = rng.choice((0, 500, 5000, 0xFFFFFFFF))
        pokes[g + 0x3090, 4] = now - rng.choice((0, 999, 1000, 1001, 5000, -3)) & 0xFFFFFFFF; pokes[g + 0x3094, 4] = self.device if rng.random() < .8 else 0; pokes[g + 0x2004, 4] = rng.choice((0, self.buffers[3])); pokes[g + 0x3098, 1] = rng.randrange(2); real(g + 0x3088, share())
        full = rng.random(); some = rng.random()
        for i in range(32): pokes[g + 0x3008 + 4 * i, 4] = self.voices[i] if rng.random() < full else 0
        if rng.random() < .3: pokes.update({(g + 0x3008 + 4 * i, 4): v for i, v in enumerate(self.voices[:32])}); pokes[self.bits, 4] = rng.choice((0, 0, pokes[self.bits, 4]))
        if rng.random() < .5: [pokes.__setitem__((g + 0x404 + 0x1C * i + 0x14, 4), 0) for i in (0, 3, 255)[:rng.randrange(4)]]
        many = [i for i in range(256) if rng.random() < some] if rng.random() < .7 else list(range(256)) if rng.random() < .7 else []; many = set(many)
        for i in many: pokes[g + 4 + 4 * i, 4] = self.buffers[i % 4]
        for v in self.voices:
            pokes[v + 0xC, 4] = rng.choice((0, *self.buffers[:3])); pokes[v + 8, 4] = 0; pokes[v + 0x14, 4] = rng.randrange(-500, 500) & 0xFFFFFFFF; pokes[v + 0x20, 4] = rng.randrange(-500, 500) & 0xFFFFFFFF; pokes[v + 0x30, 4] = rng.choice((44100, 22050, 8000, 0, 0xFFFFFFFF, 150)); real(v + 0x18, share()); real(v + 0x28, share())
            for at in (0x10, 0x11, 0x12): pokes[v + at, 1] = int(rng.random() < (.3 if at == 0x12 else .7))
        sound = rng.choice((0, 3, 255, 255, 256, 257, -1, rng.randrange(256))); sound = sound & 255 if name == "DSoundManager_ReleaseSound" else sound; give("sound", sound)
        if 0 <= sound < 256: real(g + 0x2408 + 8 * sound, share()); pokes[g + 0x2C08 + 4 * sound, 4] = rng.randrange(-900, 900) & 0xFFFFFFFF
        self.player = rng.choice((*self.players, *self.players[2:])); nodes = self.nodes[self.player]; give("player", self.player); give("pieces", self.player + 4)
        give("number", 10 * rng.randrange(max(1, len(nodes))) - 10 + rng.choice((0, 0, 0, 0, 5, 200, -100))); give("place", rng.choice((-1, 0, 1, 7, 0x12345, -5))); real(self.player + 0x28, share()) if "Fmod" in name or name.startswith("FMod") else pokes.__setitem__((self.player + 0x24, 4), rng.choice((40, 100, 0)))
        if name.startswith("FMod"): pokes[self.player + 0x30, 4], pokes[self.player + 0x34, 4] = rng.choice((100, 255, 64)), rng.choice((100, 255, 64))
        for i, n in enumerate(nodes):
            what = rng.randrange(4); pokes[n + 0x18, 4] = 0x100 + i if what & 1 or not what and rng.random() < .7 else 0; pokes[n + 0x1C, 4] = 0x200 + i if what & 2 else 0; real(n + 0x20, share()); real(n + 0x28, rng.choice((0.0, .1, -.1, .5, -.5, -2.0, 2.0))); real(n + 0x30, share()); pokes[n + 0x38, 1] = rng.randrange(2); pokes[n + 0x39, 1] = rng.randrange(2)
        for l in self.libraries.values(): pokes[l + 8, 1] = rng.randrange(2); pokes[l + 4, 4] = rng.choice((0, 0x7000))
        for at in (0x731D88, 0x731D90): pokes[at, 4] = rng.choice((0, 1, 1, 2))
        for word, at in (("bass", 0x731D84), ("fmod", 0x731D8C)):
            pokes[at, 4] = self.libraries[word] if rng.random() < .5 or "Reference" not in name else 0
        give("bass", self.libraries["bass"]); give("fmod", self.libraries["fmod"]); give("how", rng.randrange(4)); give("source", rng.choice((0, *self.buffers[:4]))); argument("volume", share()); argument("step", share()); argument("highest", share()); argument("amplify", share()); argument("halfTones", rng.choice((0.0, 12.0, -12.0, 1.0, .5, 40.0, -120.0, rng.uniform(-30, 30))))
        if "Voice*" in names.values() and "Construct" not in name: give("voice", rng.choice(self.voices[:32]))
        self.files.case(pokes, rng, name, give)
