#!/usr/bin/env python3
"""Run the archive reader (0x63f900 on) and the buffer (0x63c200 on) on made-up data and compare with plain Python.

The archive is packed here; Windows' file functions are stand-ins that hand out its bytes. Differences are spelled out."""
import random, struct
from container_rules import machine, read_string, string
from emulate import IMPORTS
ADD, OPEN, CLOSE, SEEK, TELL, READ, CHAR, BACK, LINE, END, FIRST, NEXT = 0x63FA40, 0x6404E0, 0x6406E0, 0x640720, 0x640810, 0x640840, 0x640930, 0x6409B0, 0x640A10, 0x640AF0, 0x640F00, 0x641080
R = random.Random(7); SLOT = {n: a for a, n in IMPORTS.items()}
def pack(files, magic=0xBAC04AC0, version=0):
    head = struct.pack("<II", magic, version) + b"".join(b"\0" + bytes([len(n)]) + n.encode() + struct.pack("<IQ", len(d), 77 + i) for i, (n, d) in enumerate(files)) + b"\x80"
    return bytes(b ^ 0xF7 for b in head + b"".join(d for _, d in files))
class Archive:
    def __init__(self, *archives):
        self.m = m = machine(); self.disk = []; self.p = m.alloc(0x40); at = {}
        def windows(name, count, action): m.import_(SLOT[name], lambda x: x.ret(action(x), 4 * count))
        def create(x): data = at[x.read(x.arg(0), 40).split(b"\0")[0].decode()]; a = x.alloc(len(data) + 1); x.write(a, data); self.now = a, len(data); return 5
        windows("CreateFileA", 7, create); windows("GetFileSize", 2, lambda x: self.now[1]); windows("CreateFileMappingA", 6, lambda x: 6); windows("MapViewOfFile", 5, lambda x: self.now[0] if x.arg(0) == 6 else m.shared); windows("CloseHandle", 1, lambda x: 1)
        windows("FindFirstFileA", 2, lambda x: self.disk.append("first") or -1); windows("FindNextFileA", 2, lambda x: self.disk.append("next") or 0)
        m.shared = m.alloc(16); m.replace(0x63F870, lambda x: (x.put(0x731FB0, x.shared), x.ret(0)))  # the memory shared with other parts of the process
        m.replace(0x6A677B, lambda x: (x.write(x.arg(0), b"C:\\Game\0"), x.ret(x.arg(0)))); m.replace(0x6A0FA1, lambda x: (self.disk.append(x.read(x.arg(0), 40).split(b"\0")[0].decode()), x.ret(0)))
        m.call(0x63F900, ecx=self.p); self.added = []
        for i, a in enumerate(archives): at[f"p{i}.pak"] = a; self.added.append(m.call(ADD, string(m, f"p{i}.pak"), ecx=self.p) & 255)
    def open(self, name, mode="rb"): return self.m.call(OPEN, self.m.text(name), self.m.text(mode), ecx=self.p)
    def read(self, f, size, count): b = self.m.alloc(size * count + 1); n = self.m.call(READ, b, size, count, f, ecx=self.p); return n, self.m.read(b, size * count)
    def whole(self, name): f = self.open(name); return f and self.read(f, 1, 4096)[1][:self.m.u32(self.m.u32(f) + 0x2C)]

def reading():
    files = [(n, bytes(R.randrange(256) for _ in range(R.choice((0, 1, 9, 300))))) for n in ("a.txt", "dir\\b.txt", "dir\\sub\\c.dat", "Empty.x")]; files[1] = "dir\\b.txt", b"0123456789"
    w = Archive(pack(files)); m = w.m; same = sum(w.whole(n) == d for n, d in files); ways = [bool(w.open(n)) for n in ("DIR/B.TXT", "dir//b.txt", "c:\\game\\dir\\b.txt", "x\\..\\dir\\b.txt")]
    print(f"archive: {same} of {len(files)} files come out whole; found as DIR/B.TXT, dir//b.txt, c:\\game\\dir\\b.txt, x\\..\\dir\\b.txt: {ways}; mode w: {bool(w.open('a.txt', 'w'))}, rt: {bool(w.open('a.txt', 'rt'))}, asked of the disk: {len(w.disk)} times")
    f = w.open("dir\\b.txt"); wrong = 0
    for _ in range(2000):
        at = m.u32(f + 4); how = R.randrange(5); n = R.randrange(-12, 13)
        if how < 3:
            left = {0: n, 1: at + n, 2: 10 - n}[how]; m.call(SEEK, f, n, how, ecx=w.p); wrong += m.call(TELL, f, ecx=w.p) != max(0, min(10, left))
        elif how == 3:
            size, count = R.randrange(1, 5), R.randrange(5); got, b = w.read(f, size, count); k = min(size * count, 10 - at); wrong += (got, b[:k], m.u32(f + 4)) != (k // size, b"0123456789"[at:at + k], at + k)
        else: wrong += (m.call(END, f, ecx=w.p) & 255) != (at >= 10)
    print(f"read and seek: 2000 steps, {wrong} differ; from the end the distance counts backwards (3 gives 7), always kept inside the file")
    text = b"one\r\ntwo\rx\n\nlast"; w = Archive(pack([("t", text)])); m = w.m; f = w.open("t"); lines = []
    while True:
        b = m.alloc(64); m.write(b, b"#" * 40)
        if not m.call(LINE, b, 30, f, ecx=w.p): break
        lines.append(m.read(b, 40).split(b"\0")[0])
    f = w.open("t"); letters = []
    while (c := m.call(CHAR, f, ecx=w.p)) != -1: letters.append(c)
    f = w.open("t"); b = m.alloc(64); m.write(b, b"#" * 40); m.call(LINE, b, 3, f, ecx=w.p); three = m.read(b, 5)
    f = w.open("t"); m.call(CHAR, f, ecx=w.p); m.call(CHAR, f, ecx=w.p); m.call(BACK, 0x7A, f, ecx=w.p); back = m.call(CHAR, f, ecx=w.p)
    print(f"lines: {lines}; letter by letter without 0d: {bytes(letters) == text.replace(bytes([13]), b'')}; room 3 writes {three}, the closing 0 is the fourth; put back z after two letters, next is {chr(back)!r}")

def names():
    m = Archive().m
    def normal(s): a = m.alloc(300); m.call(0x640340, m.text(s), a); return m.read(a, 300).split(b"\0")[0].decode()
    cases = ("a/b\\c", "a//b", "C:\\GAME\\x", "D:\\x", "one\\two\\..\\three", "one\\..\\two", "..\\one", ".\\one", "one\\.\\two", "a.b\\c..d")
    print("names: " + ", ".join(f"{c} -> {normal(c)}" for c in cases))

def finding():
    w = Archive(pack([("a.txt", b"1"), ("dir\\b.txt", b"22"), ("dir\\c.dat", b"333"), ("dir\\sub\\d.txt", b"4444"), ("zz", b"")])); m = w.m; out = []
    for pattern in ("*.*", "dir\\*.*", "dir\\*.txt", "*.txt", "dir\\*", "dir\\b.txt", "d*b.txt"):
        d = m.alloc(0x140); h = m.call(FIRST, m.text(pattern), d, ecx=w.p); hits = []; w.disk.clear()
        while h not in (0, -1) and len(hits) < 20:
            hits.append(m.read(d + 0x2C, 40).split(b"\0")[0].decode() + ("/" if m.u32(d) & 16 else "") + f" {m.u32(d + 0x20)}")
            if not m.call(NEXT, h, d, ecx=w.p): break
        out.append(f"{pattern}: {', '.join(hits) or 'nothing'}{'; then the disk' if hits and w.disk else ''}")
    print("search (name, / = marked as folder, size): " + " | ".join(out))

def several():
    good = pack([("a", b"old"), ("b", b"b")]); w = Archive(good, pack([("A", b"new!")])); m = w.m; own = w.open("p0.pak"); r = m.u32(own)
    print(f"two archives: a is {w.whole('a')}, b is {w.whole('b')}; the archive's own entry: starts at {m.u32(r + 0x28)} with size {m.u32(r + 0x2C)} of {len(good)}")
    print("refused: " + ", ".join(f"{n} {Archive(pack([('a', b'x')], **k)).added[0]}" for n, k in (("as it should be", {}), ("other first number", {"magic": 1}), ("version 1", {"version": 1}))) + " (1 = taken)")

class Buffer:
    def __init__(self): self.m = machine(); self.b = self.m.alloc(0x40); self.m.call(0x63C200, ecx=self.b)
    def do(self, f, *a): return self.m.call(f, *a, ecx=self.b)
    def data(self): a, e = self.m.u32(self.b + 0x10), self.m.u32(self.b + 0x14); return self.m.read(a, e - a)
    def text(self, f): a = self.m.alloc(0x1C); self.do(f, a); return read_string(self.m, a)
def buffer():
    wrong = kinds = 0
    for _ in range(40):
        b = Buffer(); m = b.m; bits = []; plan = []
        def add(v, n): bits.extend(v >> i & 1 for i in range(n))
        for _ in range(R.randrange(1, 12)):
            k = R.choice(("byte", "bits", "short", "long", "bool", "text")); v = R.randrange(-2**31, 2**31); n = R.randrange(1, 33)
            if k == "byte": v &= 255; b.do(0x63C480, v); add(v, 8)
            elif k == "bits": b.do(0x63C5B0, v, n); add(v, n)
            elif k == "short": v = (v & 0xFFFF) - 0x8000; b.do(0x63C6D0, v); add(v, 16)
            elif k == "long": b.do(0x63C700, v); add(v, 32)
            elif k == "bool": v &= 1; b.do(0x63C6B0, v); add(v, 8)
            else: v = "".join(R.choice("ab\0\xff") for _ in range(R.randrange(20))); b.do(0x63C750, string(m, v)); add(len(v), 16); [add(ord(c), 8) for c in v]
            plan.append((k, v, n))
        bits += [0] * (-len(bits) % 8); wrong += b.data() != bytes(sum(bits[i + j] << j for j in range(8)) for i in range(0, len(bits), 8)); kinds += len(plan)
        for k, v, n in plan:
            if k == "byte": wrong += b.do(0x63C900) & 255 != v
            elif k == "bits": s = R.randrange(2); got = b.do(0x63CA80, n, s) & 0xFFFFFFFF; low = v & (1 << n) - 1; wrong += got != ((low - (1 << n) if s and low >> (n - 1) else low) & 0xFFFFFFFF)
            elif k == "short": wrong += (b.do(0x63CBD0) & 0xFFFF) != v & 0xFFFF
            elif k == "long": wrong += b.do(0x63CC10) != v
            elif k == "bool": wrong += b.do(0x63CBB0) & 255 != v
            else: wrong += b.text(0x63CC70) != v
    print(f"buffer: 40 mixes of {kinds} values in any order, lowest bit first, bytes also across bit borders: {wrong} differ")
    b = Buffer(); a = b.m.text("abc"); b.do(0x63C880, a, 3); first = b.do(0x63C900) & 255; b.do(0x63C880, b.m.text("xyz"), 3); then = b.do(0x63C900) & 255; rest = [b.do(0x63C900) & 255 for _ in range(3)]
    print(f"new contents: read {chr(first)}, then other contents given, next letter {chr(then)}: the place stays; behind the end {rest[1:]}, place {b.m.u32(b.b + 0x20)} of {b.m.u32(b.b + 0x1C)}")
    b = Buffer(); [b.do(0x63C7B0, string(b.m, t)) for t in ("one", "", "a\rb")]; print(f"lines: written {b.data()}, read {[b.text(0x63CD30) for _ in range(4)]}")
    out = []
    for name, raw in (("plain", "a\u00e9\u20ac".encode()), ("mark in front", b"\xef\xbb\xbfab"), ("above ffff", "a\U0001f600b".encode()), ("too long a form", b"a\xc0\xafb"), ("half a letter at the end", b"ab\xe2\x82"), ("half of a pair", b"a\xed\xa0\x80b"), ("lone second byte", b"a\x80b"), ("ffff", b"a\xef\xbf\xbfb")):
        b = Buffer(); a = b.m.alloc(len(raw) + 1); b.m.write(a, raw); b.do(0x63C880, a, len(raw)); t = b.m.alloc(0x1C); b.do(0x63C2A0, t); n = b.m.u32(t + 0x14); p = b.m.u32(t + 4) if b.m.u32(t + 0x18) >= 8 else t + 4
        out.append(f"{name} {[hex(x)[2:] for x in struct.unpack(f'<{n}H', b.m.read(p, 2 * n))]}")
    print("as wide text: " + "; ".join(out))

if __name__ == "__main__":
    for part in (reading, names, finding, several, buffer): part()
