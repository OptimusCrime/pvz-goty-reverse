"""Bench for the framework's texts, files, lists of resources and program (framework/misc, framework/app): texts, an archive packed here, files, buffers and parsers made by hand.
Windows and the library's files are stand-ins that note what they are asked and give made-up answers; no file of this computer is touched, no text of the game is in here."""
import random, re, struct
from capstone import CS_ARCH_X86, CS_MODE_32, Cs
from unicorn import UC_HOOK_CODE
from emuwidgets import checks as asserts
from emulate import IMPORTS
from survey import IMG, offset
from emuresources import Resources
from emuprogram import ProgramParts
from emutapewindows import TapeDialogs
from emupicturelibs import PictureLibraries

PREFIXES = ("game/text_", "game/file_", "game/pack_", "game/parse_", "game/resource_", "game/program_")
OWN = ((0x5CAD40, 0x5F7000), (0x5FB3C0, 0x5FD9D0), (0x6052A0, 0x607E40), (0x60A110, 0x613B70), (0x625A70, 0x626480), (0x627E60, 0x628140), (0x631D30, 0x637CE0), (0x63BF50, 0x63CEC0), (0x63F850, 0x641180), (0x645070, 0x646140))
SLOT = {n: a for a, n in IMPORTS.items()}
SECRET = 0xF7
def pack(files, magic=0xBAC04AC0, version=0):
    head = struct.pack("<II", magic, version) + b"".join(b"\0" + bytes([len(n)]) + n + struct.pack("<IQ", len(d), 77 + i) for i, (n, d) in enumerate(files)) + b"\x80"
    return bytes(b ^ SECRET for b in head + b"".join(d for _, d in files))
FILES = [(b"one.txt", b"0123456789"), (b"dir\\two.txt", b"line\r\nnext\rx\n\nlast"), (b"dir\\sub\\three.dat", bytes(range(200, 256)) * 3), (b"zero", b""), (b"a name longer than fifteen.txt", b"q")]

def checks(lines):
    """Ways into the library's own checks and the compiler's constants."""
    out = asserts(lines)
    for i, y in enumerate(lines):
        before = lines[i - 1] if i else None
        if y.mnemonic in ("jne", "je") and before is not None and before.mnemonic == "xor" and len(set(before.op_str.split(", "))) == 1:
            to = int(y.op_str, 16) if y.mnemonic == "jne" else y.address + y.size
            out[f"{y.address:#x}->{to:#x}"] = "the compiler's constant: register set to 0 right before"
        near = lines[max(0, i - 6):i]; other = int(y.op_str, 16) if y.mnemonic in ("je", "jns") else 0
        if y.mnemonic == "je" and any(z.mnemonic == "call" and z.op_str == "0x69fd92" for z in near) and before.mnemonic in ("cmp", "test"): out[f"{y.address:#x}->{other:#x}"] = "new room is always given: without any left the library ends the program"
        if y.mnemonic == "je" and [(z.mnemonic, z.op_str) for z in near[-2:]] == [("mov", "eax, 1"), ("and", "eax, 1")]: out[f"{y.address:#x}->{other:#x}"] = "the compiler's constant: 1"
        if y.mnemonic == "jns" and before.mnemonic == "and" and before.op_str.endswith("0x80000007") and 0x63BF50 <= y.address < 0x63CEC0: out[f"{y.address:#x}->{y.address + y.size:#x}"] = "places in a buffer are never negative"
        if y.mnemonic == "jbe" and i + 1 < len(lines) and lines[i + 1].mnemonic == "call" and lines[i + 1].op_str == "0x6a05b2": out[f"{y.address:#x}->{y.address + y.size:#x}"] = "the library's check of a place in a text or row; it ends in the stop of the program"
    return out

class Misc(Resources, ProgramParts, PictureLibraries, TapeDialogs):
    def __init__(self, b):
        self.b, self.m = b, b.m; m = b.m; b.silent = getattr(b, "silent", set()); b.asks = True; b.fixed = getattr(b, "fixed", set())
        for at in [a for a in m.stand_ins if any(low <= a < high for low, high in OWN)]: m.write(at, IMG[offset(at):offset(at) + 5]); m.stand_ins.pop(at)  # these run themselves here
        m.u.ctl_flush_tb(); self.low = m.alloc(0x10); cell = lambda n=4: m.alloc(n)
        self.answer, self.bits, self.count, self.at, self.length, self.gives = (cell() for _ in range(6)); self.missing = cell(); self.content = cell(0x8000); self.interface = cell(8)
        self.texts = [self.record() for _ in range(6)]; self.wides = [self.record() for _ in range(4)]; self.results = [m.alloc(0x40) for _ in range(4)]
        for at, act in ((0x69FD92, lambda x: self.new(x)), (0x68EAD7, lambda x: self.new(x)), (0x69FD0A, lambda x: (self.note(f"free {self.shown(x.arg(0))}"), x.ret(0))), (0x6A00DB, lambda x: (self.note(f"free {self.shown(x.arg(0))}"), x.ret(0)))): self.quiet(at, act)
        def speed(x): v = x.u32(self.gives); x.ret(v); x.set(edx=-(v >> 31) if v != 7 else 1)
        self.quiet(0x5FCBC0, speed)
        self.library(); self.windows(); self.disk(); self.shared(); self.archive(); self.maps(); self.buffers(); self.parsers(); self.resources(); self.programs(); self.libraries(); self.tape_dialogs(); self.neighbours(); self.processor_clock()
        # places for our arguments
        b.places |= {"Text*": self.texts, "WideText*": self.wides}
    # helpers
    def record(self): a = self.m.alloc(0x1C); self.m.put(a + 0x18, 15); setattr(self, "rooms", {**getattr(self, "rooms", {}), a: self.m.alloc(0x400)}); return a
    def note(self, text): self.b.outside.append(text)
    def quiet(self, at, act): self.m.replace(at, act); self.b.silent.add(self.m.stand_ins[at])
    def stub(self, act): code = self.m.alloc(16); self.quiet(code, act); return code
    def shown(self, v): return "stack" if 0x0F000000 <= v < 0x0F100000 else f"{v:#x}"
    def new(self, x): self.note(f"new {x.arg(0):#x}"); x.ret(x.alloc(max(x.arg(0), 1)))
    def processor_clock(self):
        """The processor's own clock and Windows' finer one go on by the same steps for the original and for ours, whenever one is read."""
        m = self.m; self.steps = m.alloc(16); clocks = 0x5FCBC0, 0x5FD060, 0x5FD130, 0x5FD190
        def ticks(u, at, size, data): now = m.u32(self.steps) + 0x1234567 & 0xFFFFFFFF; m.put(self.steps, now); m.set(eax=now, edx=now >> 28)
        def behind(at, letters): return [i.address + i.size for i in Cs(CS_ARCH_X86, CS_MODE_32).disasm(letters, at) if i.mnemonic == "rdtsc"]
        all_places = set()
        for at in clocks:
            places = behind(at, IMG[offset(at):offset(at) + 0x110]); body = self.b.dll.bodies.get(at); places += behind(body, m.read(body, self.length_of(body))) if body else []
            all_places.update(places)
        for p in all_places: m.u.hook_add(UC_HOOK_CODE, ticks, None, p, p)
        self.windows_call("GetCurrentThread", 0, lambda x: 0xFFFFFFFE); self.windows_call("GetThreadPriority", 1, lambda x: self.note(f"priority of {x.arg(0):#x}") or x.u32(self.gives) % 5); self.windows_call("SetThreadPriority", 2, lambda x: self.note(f"priority {x.arg(0):#x} {x.arg(1)}") or 1)
        def moment(x): low = x.u32(self.steps + 4) + 5000; x.put(self.steps + 4, low & 0xFFFFFFFF, x.u32(self.steps + 8) + (low >> 32)); v = x.u32(self.steps + 8) << 32 | x.u32(self.steps + 4); x.put(x.arg(0), v & 0xFFFFFFFF, v >> 32); return 1
        self.windows_call("QueryPerformanceCounter", 1, moment)
        def rate(x): lacks = self.b.testing == "PerfTimer_MeasureCPUSpeed" and x.u32(self.gives) & 1; x.put(x.arg(0), 3_579_545, 0); return 1 - lacks
        self.windows_call("QueryPerformanceFrequency", 1, rate)
    def length_of(self, body):
        """Up to the filling behind one of our functions."""
        letters = self.m.read(body, 0x800); end = letters.find(b"\xcc\xcc"); return end if end > 0 else len(letters)
    def letters(self, x, a, most=300): return x.read(a, most).split(b"\0")[0] if a else None
    def windows_call(self, name, count, act, cdecl=False): self.m.put(SLOT[name], self.stub(lambda x: x.ret(act(x) & 0xFFFFFFFF, 0 if cdecl else 4 * count)))
    def bit(self): return self.m.u32(self.bits) >> len(self.b.outside) % 31 & 1
    def library(self):
        """Functions of the C library that need its own start; letters as in the plain setting."""
        q = self.quiet; low = lambda c: c + 32 if 65 <= c <= 90 else c; up = lambda c: c - 32 if 97 <= c <= 122 else c; order = lambda a, b: ((a > b) - (a < b)) & 0xFFFFFFFF; signed = lambda v: v - (v >> 31 << 32)
        text = lambda x, i, n=400: bytes(map(low, self.letters(x, x.arg(i), n) or b""))
        q(0x6A0DB3, lambda x: x.ret(order(text(x, 0), text(x, 1)))); q(0x6A1BC6, lambda x: x.ret(order(text(x, 0)[:x.arg(2)], text(x, 1)[:x.arg(2)])))
        q(0x6A2514, lambda x: x.ret(up(x.arg(0)))); q(0x6A2987, lambda x: x.ret(low(x.arg(0)))); q(0x6A0A3F, lambda x: x.ret(8 * (signed(x.arg(0)) in (9, 10, 11, 12, 13, 32)))); q(0x6C06F5, lambda x: (x.write(x.arg(0), bytes(map(up, self.letters(x, x.arg(0))))), x.ret(x.arg(0))))
        def printed(pattern, value, x):
            out, i = b"", 0
            for part in re.split(rb"(%\d*[dxs%])", pattern): out += b"%" if part == b"%%" else part if part[:1] != b"%" or len(part) < 2 else part and (self.letters(x, value(i)) if part[-1:] == b"s" else (("%" + part[1:-1].decode() + chr(part[-1])) % (signed(value(i)) if part[-1:] == b"d" else value(i))).encode()); i += part[:1] == b"%" and part != b"%%"
            return out
        q(0x6A154C, lambda x: (lambda t: (x.write(x.arg(0), t + b"\0"), x.ret(len(t))))(printed(self.letters(x, x.arg(1)), lambda i: x.arg(2 + i), x)))
        m = self.m; self.style = m.alloc(4); table = m.alloc(0x40); self.groups = m.alloc(4); m.put(self.style, table); m.put(0x7E384C, self.style); self.b.fixed |= {0x7E384C, self.style}
        self.b.style = table; m.put(table + 8, self.stub(lambda x: x.ret(44))); m.put(table + 0xC, self.stub(lambda x: (lambda t: (x.put(x.arg(0) + 0x14, len(t), 15), x.write(x.arg(0) + 4, t + b"\0"), x.ret(x.arg(0), 4)))(self.letters(x, self.groups, 4))))
        def limited(x): t = printed(self.letters(x, x.arg(2)), lambda i: x.u32(x.arg(3) + 4 * i), x); n = x.arg(1); x.write(x.arg(0), (t + b"\0")[:n] if n < 0x4000 else t[:64]); x.ret(len(t) if len(t) <= n else -1)
        q(0x6A2679, limited)
        def bigger(x): self.note(f"room of {x.arg(1)}"); a = x.alloc(x.arg(1) if x.arg(1) < 0x4000 else 64); x.write(a, x.read(x.arg(0), 64) if x.arg(0) else b""); x.ret(a)
        q(0x6A67C4, bigger); q(0x6A53BD, lambda x: (self.note(f"room gone {x.arg(0):#x}"), x.ret()))
    def version_functions(self):
        """Those of version.dll."""
        def find(x):
            self.note(f"asks {self.letters(x, x.arg(1))}")
            if not self.bit(): return x.ret(0, 16)
            x.put(x.arg(2), x.arg(0)); x.put(x.arg(3), 7); x.ret(1, 16)
        size = lambda x: (self.note(f"size of {self.letters(x, x.arg(0))} {x.arg(1)}"), x.ret(0 if x.u32(self.gives) & 3 == 0 else 24, 8)); read = lambda x: (self.note(f"reads {self.letters(x, x.arg(0))} {x.arg(1)} {x.arg(2)}"), x.write(x.arg(3), b"1.2.0.1073" + bytes(14)), x.ret(1, 16))
        out = {b"GetFileVersionInfoSizeA": self.stub(size), b"GetFileVersionInfoA": self.stub(read), b"VerQueryValueA": self.stub(find)}; self.versions = self.m.alloc(12); self.m.put(self.versions, *out.values()); return out
    def windows(self):
        m = self.m; say = self.note; call = self.windows_call
        def found(x, a): n = x.u32(self.count); x.put(self.count, n - 1); kind = x.u32(self.gives) >> n % 8 * 4 & 15; name = (b".", b"..", b"inner", b"a.txt", b"a long name of a file.txt")[kind % 5] if "OldDemos" not in self.name and "Screenshot" not in self.name else (b"image12.png", b"image3.png", b"other.png", b"image7.png", b"image104.png")[kind % 5] if "OldDemos" not in self.name else (b"12.dmo", b"3.dmo", b"other", b"7.dmo", b"104.dmo")[kind % 5]; x.write(a, struct.pack("<11I", 0x10 if kind % 5 < 3 or kind > 12 else 0x20, *range(11, 21))); x.write(a + 0x2C, name + b"\0")
        def first(x):
            say(f"find {self.letters(x, x.arg(0))}")
            if not x.u32(self.count): return -1
            found(x, x.arg(1)); return 0x77
        def next_(x):
            say(f"next {x.arg(0):#x}")
            if x.arg(0) != 0x77 or not x.u32(self.count) or x.u32(self.count) > 9: return 0
            found(x, x.arg(1)); return 1
        call("FindFirstFileA", 2, first); call("FindNextFileA", 2, next_); call("FindClose", 1, lambda x: say(f"found all {x.arg(0):#x}") or 1)
        call("DeleteFileA", 1, lambda x: say(f"delete {self.letters(x, x.arg(0))}") or self.bit()); call("OutputDebugStringA", 1, lambda x: say(f"says {self.letters(x, x.arg(0))}") or 0)
        call("CreateFileMappingA", 6, lambda x: say(f"mapping {[self.shown(x.arg(i)) for i in range(5)]} {self.letters(x, x.arg(5))}") or (6 if x.u32(self.answer) & 2 or x.arg(5) else 0)); call("CloseHandle", 1, lambda x: say(f"close {x.arg(0):#x}") or 1)
        call("MapViewOfFile", 5, lambda x: say(f"view {[x.arg(i) for i in range(5)]}") or (self.interface if x.arg(1) != 4 else self.packs[x.u32(self.gives) % len(self.packs)][0] if x.u32(self.answer) & 4 else 0))
        call("CreateFileA", 7, lambda x: say(f"open {self.letters(x, x.arg(0))} {[x.arg(i) for i in range(1, 7)]}") or (5 if x.u32(self.answer) & 1 else -1)); call("GetFileSize", 2, lambda x: self.packs[x.u32(self.gives) % len(self.packs)][1])
        call("GetModuleHandleA", 1, lambda x: 0x400000); call("FindResourceA", 3, lambda x: say(f"resource {self.letters(x, x.arg(1))} {self.letters(x, x.arg(2))}") or (8 if x.u32(self.answer) & 2 else 0)); call("SizeofResource", 2, lambda x: self.packs[x.u32(self.gives) % len(self.packs)][1])
        call("LoadResource", 2, lambda x: 9 if x.u32(self.answer) & 4 else 0); call("LockResource", 1, lambda x: self.packs[x.u32(self.gives) % len(self.packs)][0] if x.u32(self.answer) & 8 else 0)
        for name in ("InitializeCriticalSection", "DeleteCriticalSection"): call(name, 1, lambda x, name=name: say(f"{name} {x.arg(0):#x}") or 0)
        def version(x):
            say(f"version {x.u32(x.arg(0)):#x}")
            if not x.u32(self.answer) >> (x.u32(x.arg(0)) == 0x9C) & 1: return 0
            x.put(x.arg(0) + 4, x.u32(self.gives) % 9); x.put(x.arg(0) + 16, x.u32(self.gives) % 3); return 1
        call("GetVersionExA", 1, version)
        def moment(x, value): x.put(x.arg(0), value & 0xFFFFFFFF, value >> 32); return 1
        call("QueryPerformanceCounter", 1, lambda x: moment(x, 5_000_000_000 + x.u32(self.gives) % 1_000_000)); call("QueryPerformanceFrequency", 1, lambda x: moment(x, 3_579_545))
        call("LoadLibraryA", 1, lambda x: say(f"library {self.letters(x, x.arg(0))}") or x.u32(self.answer if self.letters(x, x.arg(0)) not in (b"shfolder.dll", b"PASSWORD.CPL") else self.gives) & 1); call("FreeLibrary", 1, lambda x: say(f"library gone {x.arg(0):#x}") or 1)
        rights = {b"SetFileSecurityA": 3, b"SetSecurityDescriptorDacl": 4, b"InitializeSecurityDescriptor": 2, b"AllocateAndInitializeSid": 11, b"SetEntriesInAclA": 4, b"FreeSid": 1, b"SHGetFolderPathA": 5}; stubs = {b"VerifyScreenSavePwd": self.stub(lambda x: (say(f"password? {x.arg(0):#x}"), x.ret(self.bit(), 4))), **self.version_functions()}
        for k, (name, n) in enumerate(rights.items()):
            def act(x, name=name, n=n, k=k):
                words = [x.arg(i) for i in range(n)]
                if name == b"AllocateAndInitializeSid": say(f"{x.read(words[0], 6)}"); x.put(words[10], 0x5555)
                if name == b"SHGetFolderPathA": x.write(words[4], b"C:\\a desktop with a long name\0"); words[4] = 0
                if name == b"SetEntriesInAclA": say(f"{x.read(words[1], 32)}"); x.put(words[3], 0x6666)
                say(f"{name} {[self.shown(w) for w in words]}"); good = x.u32(self.gives) >> k & 1; x.ret(1 - good if name == b"SetEntriesInAclA" else good, 4 * n)
            stubs[name] = self.stub(act)
        call("GetProcAddress", 2, lambda x: self.find_function(x)); self.find_function = (lambda x: say(f"function {self.letters(x, x.arg(1))}") or (stubs.get(self.letters(x, x.arg(1)), 0) if self.letters(x, x.arg(1)) not in rights or list(rights).index(self.letters(x, x.arg(1))) != x.u32(self.missing) else 0))
        for at, name in ((0x6A6543, "make folder"), (0x6C0512, "remove folder")): self.quiet(at, lambda x, name=name: (say(f"{name} {self.letters(x, x.arg(0))}"), x.ret(-self.bit() & 0xFFFFFFFF)))
        self.quiet(0x6A677B, lambda x: (x.write(x.arg(0), b"C:\\Game\0"), x.ret(x.arg(0))))
    def disk(self):
        """The library's files: one file whose content, length and place lie in memory."""
        say = self.note; q = self.quiet
        def read(x, room, size, count):
            at, n = x.u32(self.at), x.u32(self.length); part = x.read(self.content + at, min(size * count, n - at)) if at < n else b""; x.write(room, part); x.put(self.at, at + len(part)); return len(part) // max(size, 1)
        def seek(x, distance, origin): v = distance - (distance >> 31 << 32); n = x.u32(self.length); x.put(self.at, max(0, min(n, {0: 0, 1: x.u32(self.at), 2: n}.get(origin, 0) + v))); return 0
        def one(x): at = x.u32(self.at); c = x.read(self.content + at, 1)[0] if at < x.u32(self.length) else -1; x.put(self.at, at + (c >= 0)); return c & 0xFFFFFFFF
        def back(x, c): at = x.u32(self.at); c < 256 and at and x.put(self.at, at - 1); return c
        self.does = {"read": read, "seek": seek, "one": one, "back": back}; name = lambda x, i: self.letters(x, x.arg(i))
        q(0x6A0FA1, lambda x: (say(f"disk opens {name(x, 0)} {name(x, 1)}"), x.ret(0x99 if x.u32(self.answer) & 1 else 0))); q(0x6A102F, lambda x: (say(f"disk closes {x.arg(0):#x}"), x.ret(0)))
        q(0x6A134B, lambda x: (say(f"disk reads {x.arg(1)} {x.arg(2)} {x.arg(3):#x}"), x.ret(read(x, x.arg(0), x.arg(1), x.arg(2))))); q(0x6A1671, lambda x: (say(f"disk seeks {[x.arg(i) for i in range(3)]}"), x.ret(seek(x, x.arg(1), x.arg(2)))))
        q(0x6A1893, lambda x: (say(f"disk place {x.arg(0):#x}"), x.ret(x.u32(self.at)))); q(0x6A58FC, lambda x: (say(f"disk letter {x.arg(0):#x}"), x.ret(one(x)))); q(0x6A553C, lambda x: (say(f"disk takes back {x.arg(0):#x} {x.arg(1):#x}"), x.ret(back(x, x.arg(0)))))
        q(0x6A4B8F, lambda x: (say(f"disk ends? {x.arg(0):#x}"), x.ret(int(x.u32(self.at) >= x.u32(self.length))))); q(0x6A5047, lambda x: (say(f"disk line {x.arg(1)} {x.arg(2):#x}"), x.write(x.arg(0), b"line\0"), x.ret(x.arg(0))))
    def shared(self):
        """The interface for archives as the parts of the program find it: every call goes to the same made-up file."""
        m = self.m; say = self.note; does = self.does; self.reader = m.alloc(8); table = m.alloc(0x40); m.put(self.reader, table); m.put(self.interface, self.reader); self.open = m.alloc(16)
        def slot(at, count, act): m.put(table + at, self.stub(lambda x: (say(f"archive {at:#x} {[self.shown(x.arg(i)) for i in range(count)]}"), x.ret(act(x) & 0xFFFFFFFF, 4 * count))))
        m.put(table + 4, self.stub(lambda x: (say(f"archive opens {self.letters(x, x.arg(0))} {self.letters(x, x.arg(1))}"), x.put(self.at, 0), x.ret(self.open if x.u32(self.answer) & 1 else 0, 8))))
        slot(8, 1, lambda x: 0); slot(0xC, 3, lambda x: does["seek"](x, x.arg(1), x.arg(2))); slot(0x10, 1, lambda x: x.u32(self.at)); slot(0x14, 4, lambda x: does["read"](x, x.arg(0), x.arg(1), x.arg(2))); slot(0x18, 1, does["one"]); slot(0x1C, 2, lambda x: does["back"](x, x.arg(0)))
        slot(0x28, 1, lambda x: x.u32(self.at) >= x.u32(self.length))
        self.b.fixed |= {self.interface, self.reader} | {table + i for i in range(0, 0x40, 4)}
    def archive(self):
        m = self.m; self.packs = []
        for data in (pack(FILES), pack([(b"ONE.TXT", b"another"), (b"new", b"n")]), pack(FILES, magic=1), pack(FILES, version=1), pack([])[:-1]): a = m.alloc(len(data) + 0x20); m.write(a, data); self.packs.append((a, len(data)))
        self.real = p = m.alloc(0x40); m.put(self.answer, 15); m.put(self.gives, 0); m.call(0x63F900, ecx=p); name = self.made(b"pack.pak"); assert m.call(0x63FA40, name, ecx=p) & 255
        self.b.outside.clear(); self.found = m.alloc(0x140); self.search = m.alloc(0x3C); self.search_texts = [self.search + 4, self.search + 0x20]
        for a in self.search_texts: self.rooms[a] = m.alloc(0x400)
        entries = []; end = m.u32(p + 0x38)
        def walk(n):
            if n != end: walk(m.u32(n)); entries.append(n + 0x28); walk(m.u32(n + 8))
        walk(m.u32(end + 4)); self.entries = entries; self.packfile = m.alloc(16); self.b.places |= {"PackInterface*": [p], "PackFile*": [self.packfile], "PackSearch*": [self.search], "FoundFile*": [self.found], "PackEntry*": entries, "PackPair*": [e - 0x1C for e in entries]}
    def made(self, letters):
        """A text that stays."""
        m = self.m; a = m.alloc(0x1C); m.put(a + 0x14, len(letters), max(15, len(letters))); at = a + 4
        if len(letters) > 15: at = m.alloc(len(letters) + 1); m.put(a + 4, at)
        m.write(at, letters + b"\0"); return a
    def maps(self):
        """An ordered map from texts to texts, built with the original's own function."""
        nested = {b"name": b"some value", b"other": b"%b% inside", b"a name of twenty letters": b"a value of more than fifteen letters", b"empty": b"", b"b": b"%d", b"zz": b"z", b"Number": b"%name%"}
        self.map = self.tree(nested, lambda at, v: self.put_text(at, v), 0x1C); self.b.places["TextMap*"] = [self.map]
    def put_text(self, at, letters): self.m.write(at, self.m.read(self.made(letters), 0x1C))
    def tree(self, content, put, size, key=0xC, put_key=None, keyed=0, marks=0):
        """A map as the library keeps it: end node, then the names in order, put into a balanced tree by hand."""
        m = self.m; head = m.alloc(0x20); put_key = put_key or self.put_text; keyed = keyed or {0xC: 0x28, 0x10: 0x30}[key]; marks = marks or keyed + size; end = m.alloc(marks + 4); names = sorted(content); m.put(head, head); m.put(head + 0x18, end, len(names)); m.write(end + marks, b"\1\1"); nodes = {}
        def build(low, high, above, black):
            if low >= high: return end
            mid = (low + high) // 2; n = m.alloc(marks + 4); nodes[names[mid]] = n; put_key(n + key, names[mid]); put(n + keyed, content[names[mid]]); m.write(n + marks, bytes([black, 0])); m.put(n + 4, above); m.put(n, build(low, mid, n, 1)); m.put(n + 8, build(mid + 1, high, n, 1)); return n
        top = build(0, len(names), end, 1); ordered = [nodes[n] for n in names]; m.put(end, ordered[0] if ordered else end, top, ordered[-1] if ordered else end); return head
    def buffers(self):
        m = self.m; self.buffer = a = m.alloc(0x40); self.bytes = m.alloc(0x100); m.call(0x63C200, ecx=a); m.call(0x63C880, self.bytes, 40, ecx=a); self.b.places["Buffer*"] = [a]; self.b.fixed |= {a + i for i in range(0, 0x1C, 4)}
        self.parser = a = m.alloc(0x40); m.call(0x612DB0, ecx=a); self.b.places["EncodingParser*"] = [a]; self.b.fixed |= {a + i for i in range(0x24)}; row = [m.alloc(2) for _ in range(3)]; self.b.places["char16_t*"] = [m.alloc(0x20)]
        for i in range(12): m.write(row[0], struct.pack("<H", 0x41 + i)); m.call(0x613A10, row[0], ecx=a)
        self.rnd = m.alloc(0x1000); m.call(0x5FD530, 77, ecx=self.rnd); self.b.places |= {"Random*": [self.rnd], "Md5*": [m.alloc(0x60)], "Stopwatch*": [m.alloc(0x20)], "Ratio*": [m.alloc(8)], "std::uint8_t*": [self.content], "std::uint32_t*": [self.content + 0x40, self.content + 0x100]}
    def parsers(self):
        m = self.m; places = self.b.places; made = lambda t: self.made(t)
        self.xml = m.alloc(0x90); m.call(0x5F4C00, ecx=self.xml); self.own = [self.xml + 0x28, self.xml + 0x44, self.xml + 0x68]
        self.elements = []
        for _ in range(2): e = m.alloc(0xEC); m.call(0x447FF0, e); self.elements.append(e)
        self.long = 0; e = self.elements[1]; data = b'<a x="1" long="a value of more than fifteen" y="2">'; m.write(self.content, data); m.put(self.length, len(data)); m.put(self.at, 0); m.put(self.xml + 4, self.open); m.put(self.xml + 0x20, 0x612F80); m.put(self.interface, self.reader); assert m.call(0x5F5050, e, ecx=self.xml) & 255
        app = self.program = m.alloc(0xA00); lists = self.tree({b"name": b"\0", b"other": b"\0"}, lambda at, v: m.call(0x40A6B0, at), 0x18); m.write(app + 0x714, m.read(lists, 0x20))
        for at, name, n in ((0x5DE050, "text", 2), (0x5DE160, "switch", 2), (0x5DE210, "number", 2), (0x5DE2C0, "real", 3)): self.quiet(at, lambda x, name=name, n=n: (self.note(f"{name} {self.told(x, x.arg(0))} " + (self.told_wide(x, x.arg(1)) if name == "text" else str([x.arg(i) & (255 if name == "switch" else 0xFFFFFFFF) for i in range(1, n)]))), x.ret(1, 4 * n)))
        self.properties = m.alloc(0x30); m.call(0x5FB3C0, app, ecx=self.properties); self.own += [self.properties + 0xC]
        self.strings = []; numbers = []
        for texts in ((), (b"one", b"a text of more than fifteen letters", b"3")): a = m.alloc(0x18); m.call(0x40A6B0, a); [m.call(0x529630, made(t), ebx=a) for t in texts]; self.strings.append(a)
        for _ in range(2): a = m.alloc(0x18); m.call(0x616090, ecx=a); numbers.append(a)
        def single(text, value=0): a = m.alloc(0x28); m.call(0x60FB10, made(text), ecx=a); m.put(a + 0x24, value); return a
        def several(*items):
            a = m.alloc(0x20); m.call(0x60FD10, ecx=a); room = m.alloc(4)
            for i in items: m.put(room, i); m.call(0x5BD240, room, ecx=a + 8)
            return a
        words = [single(w) for w in (b"one", b"'a ''b'' c'", b'"d\\"e"', b"12", b"-7.5", b"unknown", b"a word longer than fifteen", b"list", b"x", b"", b"'", b"+3")]
        inner = several(single(b"5"), single(b"one")); lists = [several(), several(single(b"1"), single(b"22"), single(b"'3'")), several(single(b"ONE"), inner), several(single(b"nothing")), several(single(b"a", single(b"b")), several(several(), single(b"7"))), several(single(b"one"), single(b"4.5")), several(several(single(b"nothing"))), several(single(b""), single(b"2"), single(b'"q"'))]
        plain = m.alloc(8); m.call(0x60FA30, ecx=plain); valued = [single(b"left", words[0]), single(b"right", lists[1])]
        self.command = c = m.alloc(0x90); m.call(0x6101C0, ecx=c); names = self.tree({b"ONE": single(b"'1 one'"), b"LIST": lists[1], b"DEEP": lists[2], b"A": single(b"3"), b"X": lists[0], b"A WORD LONGER THAN FIFTEEN": single(b"long")}, lambda at, v: m.put(at, v), 4); m.write(c + 0x68, m.read(names, 0x20))
        table = m.alloc(0x40); m.write(table, m.read(0x702058, 0x2C)); m.put(table + 0x2C, self.stub(lambda x: (self.note(f"command {self.listed(x, x.arg(0))}"), x.ret(self.bit() | self.bit() << 0, 4)))); m.put(c, table); self.own += [c + 0x2C]; self.command_room = m.alloc(0x800)
        self.texts_in_elements = [e + at for e in self.elements for at in (4, 0x20, 0x3C, 0x58)]
        for a in self.own + self.texts_in_elements: self.rooms[a] = m.alloc(0x400)
        self.singles, self.lists = words + valued, lists; self.b.fixed |= {a + i for a in (self.xml, self.properties, c) for i in range(0, 0x88, 4)}
        places |= {"XmlParser*": [self.xml], "XmlElement*": self.elements, "PropertiesParser*": [self.properties], "Strings*": self.strings, "CommandParser*": [c], "SingleElement*": words + valued, "ListElement*": lists, "DataElement*": words + lists + valued, "Row<int>*": numbers, "Row<double>*": numbers}
    def told(self, x, a): n = x.u32(a + 0x14); return x.read(x.u32(a + 4) if x.u32(a + 0x18) > 15 else a + 4, min(n, 400))
    def told_wide(self, x, a): n = x.u32(a + 0x14); return x.read(x.u32(a + 4) if x.u32(a + 0x18) > 7 else a + 4, min(2 * n, 400)).decode("utf-16-le", "replace")
    def listed(self, x, a): return [self.listed(x, i) for i in struct.unpack(f"<{(x.u32(a + 0x18) - x.u32(a + 0x14)) // 4}I", x.read(x.u32(a + 0x14), x.u32(a + 0x18) - x.u32(a + 0x14)))] if x.read(a + 4, 1)[0] else (self.told(x, a + 8), x.u32(a + 0x24) and self.listed(x, x.u32(a + 0x24)))
    def parser_case(self, names):
        rng, give, pokes, name = self.rng, self.give, self.pokes, self.name; choose = rng.choice; join = lambda some, n: b"".join(choose(some) for _ in range(rng.randrange(n)))
        xml = name.startswith(("XMLParser", "PropertiesParser")); at = self.xml if xml else self.command
        for i, v in ((4, self.open), (0x18, self.m.u32(at + 0x14)), (0x20, 0x612F80)): pokes[at + i, 4] = v
        for i in (0x24, 0x25, 0x26): pokes[at + i, 1] = 0
        if rng.random() < .3: pokes[at + 0x20, 4] = 0x612FD0
        give("flags", rng.randrange(4)); give("inner", rng.randrange(2)); pokes[self.interface, 4] = self.reader
        if "AddAttribute" in name: self.text(pokes, self.texts[1], choose((b"/", b"x", b"long", b"new"))); give("key", self.texts[1]); give("element", choose(self.elements))
        if xml:
            tag = (b"<a>", b"<b>", b"</a>", b"</b>", b"<c/>", b'<d x="1">', b'<d x="1" yy="two words"/>', b"<d x=1/>", b"<d x = 'q' >", b"<e x>", b'<e x y="&lt;">', b'<f long="a value of more than fifteen"/>', b"words", b" and  more ", b"&amp;", b'"in quotes <a>"', b"<!-- a -- b -->", b"<!---->", b"<!-- >", b"<!-- a> ->", b"<!-- a>b-->", b"<? a>b ?>", b"<?>", b"< >", b"<a />", b"<a / >", b'<h x="" y="1">', b"\xc3\xa4", b"<a /b>", b"<a ?b>", b"<a  !-- >", b"\"q", b"<?name rest of it?>", b"<?x?>", b"\n", b"<", b">", b"/", b"?", b"=", b"\x01", b'"', b"<a", b' x="', b"<!--", b"<g/ >", b'<h x="1/"/>', b'<h x=1 y=2 z>', b'<h x=""/>', b'<i a="b=c" d>', b'<i a="b"c="d">', b"<a >", b"<//>", b"-->", b"\xfe", b"\xc3a", b"<\xc3a", b"<k x=1/ >")
            doc = join(tag, 7) if rng.random() < .8 else choose((b"</a>", b"</b>", b'<j x="1" y="2" z="3" >', b"<j x=1 y=2/>", b"<j x/>", b"", b"text", b"text<a>"))
            section = choose((b"", b"a", b"a/b", b"b/a", b"a/a long name of an element"))
            if name.startswith("Properties"):
                value = lambda: choose((b"text", b"12", b"-3", b"1.5", b"yes", b"True", b"1", b"no", b"no", b"off", b"off", b"off", b"FALSE", b"0", b"what", b"", b"<x>", b"<!-- c -->ON", b"<x>", b"<x>", b"<?y?>", b"on", b"a long text of many letters"))
                one = lambda: choose(((lambda k: b"<" + k + b' id="' + choose((b"name", b"other", b"new one", b"")) + b'">' + value() + b"</" + k + b">")(choose((b"String", b"Integer", b"Double", b"Boolean", b"Boolean", b"Other"))), b'<StringArray id="other">' + b"".join(b"<String>" + value() + b"</String>" for _ in range(rng.randrange(3))) + choose((b"</StringArray>", b"<Integer>", b"loose", b"")), b"\n", b"\n", choose((b"loose words", b"<!-- c -->", b"<?x?>", b"<", b"</", b"<String/>"))))
                inside = {"PropertiesParser_ParseSingleElement": value() + choose((b"</String>", b"</String>", b"", b"<b>")), "PropertiesParser_ParseStringArray": b"".join(b"<String>" + value() + b"</String>" for _ in range(rng.randrange(4))) + choose((b"</StringArray>", b"</StringArray>", b"<Integer>", b"<!-- c --></StringArray>", b"loose", b"loose<a>", b"loose</StringArray>", b""))}
                body = b"".join(one() for _ in range(rng.randrange(4))) + choose((b"</Properties>", b"</Properties>", b"")); doc = inside.get(name, body if name == "PropertiesParser_ParseProperties" else choose((b"<Properties>", b"<Properties>", b"<Properties>", b"<Else>", b"text", b"\n", b"<?z?><Properties>")) + body); section = {"PropertiesParser_ParseSingleElement": b"Properties/String", "PropertiesParser_ParseStringArray": b"Properties/StringArray", "PropertiesParser_ParseProperties": b"Properties"}.get(name, b"")
                pokes[self.properties + 4, 4] = self.program; pokes[self.properties + 8, 4] = self.xml; pokes[self.properties + 0x28, 1] = int(rng.random() < .1); self.text(pokes, self.properties + 0xC, self.words_plain())
                if name == "PropertiesParser_ParseBuffer": first = self.m.u32(self.buffer + 0x10); data = b"<Properties><String id='x'>ab</String></Properties>"[:40] if rng.random() < .5 else doc[:40]; self.bytes_at(pokes, first, data.ljust(40, b"\0")); pokes[self.buffer + 0x14, 4] = first + len(data); pokes[self.buffer + 0x1C, 4] = 8 * len(data)
            self.text(pokes, self.xml + 0x68, section); self.text(pokes, self.xml + 0x28, choose((b"", b"", b"file.xml", b"a file with a long name.xml"))); self.text(pokes, self.xml + 0x44, choose((b"", b"an error that was there")))
            pokes[self.xml + 0x60, 4] = rng.randrange(3); pokes[self.xml + 0x64, 1] = int(rng.random() < .1); pokes[self.xml + 0x65, 1] = rng.randrange(2)
        else:
            word = (b"one", b"a", b"'b c'", b'"d', b'"', b"'", b"(", b")", b"(a, b)", b"=", b"x=1", b"y=(1 2)", b" ", b",", b"\t", b"\\", b"\\'", b"12", b"\n", b"()")
            line = join(word, 9) if rng.random() < .7 else choose((b"cmd one two", b"cmd (a (b c)) d=e", b"(a) b", b"cmd x=(1 2) 'q w'", b'cmd "a;b" (', b"", b"a(b)", b"'a\\'b'", b"a )"))
            wide = self.wides[0]; self.text(pokes, wide, line, True); give("line", wide); cell = self.content + 0xE00; pokes[cell, 4] = choose((0, 0, 1)); give("maybeAt", choose((0, cell)))
            doc = b"".join(choose((line + b";", line + b"\n", b"cmd a 'b;c';", b"# a remark; so\n", b"   # inside", b"\n", b"  \t", b"\xc3", b"\r\n", b"cmd2 b;\n", b'a "b\\\\\\\\c" d;', b"Name (1, 2)\n  3\n", b"'a\\'';", b"next", b'"a\\"b";')) for _ in range(rng.randrange(7))); doc = choose((b"", b"", b"", b"\xef\xbb\xbf")) + doc; pokes[self.command + 0x28, 4] = rng.randrange(4); pokes[self.command + 0x48, 4] = rng.randrange(3)
            self.text(pokes, self.command + 0x2C, choose((b"", b"an error that was there"))); self.text_in(pokes, self.command + 0x4C, choose((b"", b"rest", b"a longer rest"))); 
            for arg in ("element", "from", "list", "to"):
                if arg in names and "Row" not in names[arg]: give(arg, choose({"SingleElement*": self.singles, "ListElement*": self.lists}.get(names[arg], self.singles + self.lists)))
            if name.startswith("DescParser_DataTo") and "Vector" not in name and "List" not in name: give("element", choose(self.singles + self.lists[:2]))
            if name in ("DescParser_Unquote", "DescParser_IsImmediate"): self.text(pokes, self.texts[1], choose((b"'a'", b"'a''b'", b"'a\\'b'", b'"x"', b'"x\'y"', b"abc", b"", b"'", b"''", b"'''a'", b"5", b"-", b"+1", b"/", b":", b"9", b'"a\\\\b"'))); give("word", self.texts[1])
            if name == "DescParser_RunCommand": self.text(pokes, self.texts[1], choose((b"one", b"List", b"no", b"X", b"zz", b"", b"a word longer than fifteen"))); give("name", self.texts[1])
        if name != "EncodingParser": doc = doc[:1500]; self.bytes_at(pokes, self.content, doc); pokes[self.length, 4] = len(doc); pokes[self.at, 4] = 0
    def words_plain(self): return self.rng.choice((b"", b"word", b"a text of more than fifteen letters"))
    def text_in(self, pokes, a, letters): self.rooms[a] = self.command_room; self.text(pokes, a, letters, True)
    # contents
    def text(self, pokes, a, letters, wide=False):
        """Pokes that make a text of the record at a."""
        inside = 8 if wide else 16; data = b"".join(struct.pack("<H", c) for c in (*letters, 0)) if wide else bytes(letters) + b"\0"; at = a + 4 if len(letters) < inside else self.rooms[a]; data += bytes(-len(data) % 4)
        for i in range(4): pokes[a + 4 + 4 * i, 4] = 0
        if at != a + 4: pokes[a + 4, 4] = at
        for i in range(0, len(data), 4): pokes[at + i, 4] = struct.unpack_from("<I", data, i)[0]
        pokes[a + 0x14, 4] = len(letters); pokes[a + 0x18, 4] = inside - 1 if len(letters) < inside else 0x3FF >> wide
    def bytes_at(self, pokes, at, data):
        data += bytes(-len(data) % 4)
        for i in range(0, len(data), 4): pokes[at + i, 4] = struct.unpack_from("<I", data, i)[0]
    def case(self, pokes, rng, name, exact, give, args):
        for k in [k for k in pokes if self.low <= k[0] < self.b.free or 0x72DA00 <= k[0] < 0x72DB00]: del pokes[k]
        self.name, self.rng, self.pokes, self.give = name, rng, pokes, give; choose = rng.choice; names = {a: k.replace("const ", "") for k, a in args}; pokes[self.missing, 4] = rng.randrange(12)
        for a, values in ((self.answer, range(16)), (self.count, (0, 0, 1, 2, 5))): pokes[a, 4] = choose(values)
        if rng.random() < .6: pokes[self.answer, 4] = 15
        pokes[self.bits, 4] = choose((0, 0x7FFFFFFF, rng.getrandbits(31), rng.getrandbits(31))); pokes[self.gives, 4] = choose((0xFFFF, rng.getrandbits(31))); pokes[self.at, 4] = 0
        for a in self.texts: self.text(pokes, a, self.words())
        for a in self.wides: self.text(pokes, a, [c if rng.random() < .9 else c + 256 * rng.randrange(256) for c in self.words()], True)
        for arg, kind in names.items():
            if kind in ("Text", "WideText") and " " not in arg: self.by_value(arg, kind == "WideText")
        self.bytes_at(pokes, self.content, self.file()); pokes[self.length, 4] = self.long
        for memory in (0x731CD4, 0x731D00, 0x731D7C, 0x731D94, 0x731DAC): pokes[memory, 4] = choose((6, 6, 0)); pokes[memory + 4 if memory != 0x731DAC else 0x731FB0, 4] = self.interface
        pokes[self.interface, 4] = self.reader if rng.random() < .5 or "XML" in name or "Encoding" in name else 0
        for a in (self.open, self.packfile): pokes[a, 4], pokes[a + 4, 4], pokes[a + 8, 4] = choose((0, *self.entries, *self.entries)), 0, 0x99
        entry = pokes[self.packfile, 4]; size = self.m.u32(entry + 0x2C) if entry else 0; pokes[self.packfile + 4, 4] = choose((0, size, max(0, size - 1), size // 2, rng.randrange(size + 1)))
        self.pack_case(names); self.number_case(names, exact)
        if "Format" in name or "WithThousands" in name: self.give("arguments", self.content + 0x40)
        if "WithThousands" in name: self.give("number", choose((0, 5, 999, 1000, 12345, 1234567, 2**31 - 1, rng.getrandbits(32), -1 & 0xFFFFFFFF, -4000 & 0xFFFFFFFF)))
        if "Format" in name: at = self.content + 0xA00; self.bytes_at(pokes, at, self.words() + b"\0"); give("pattern", at)
        for arg in ("maybeFits", "maybeIsFolder"): arg in names and give(arg, choose((0, self.content + 0xB00, self.content + 0xB00)))
        self.bytes_at(pokes, self.groups, choose((b"\3\0", b"\3\2\0", b"\x7f", b"\0", b"\2", b"\3\2\1")))
        if "FindNoCase" in name:
            t = choose((b"Some Words of it", b"aab", b"", b"xyz")); at = self.content + 0x900; self.bytes_at(pokes, at, t + b"\0"); give("letters", at); part = choose((t[3:6].upper(), b"AB", b"zz", b"", t[-2:], t + b"x", t[-1:] + b"q")); self.bytes_at(pokes, at + 0x80, part + b"\0"); give("wanted", at + 0x80)
        if name.startswith(("XMLParser", "PropertiesParser", "DescParser", "ListData", "SingleData", "DataElement")): self.parser_case(names)
        if name.startswith("ResourceManager"): self.resource_case(names)
        if name.startswith("ImageLib"): self.picture_case(names)
        if name.startswith(("SexyApp", "App_", "Shell")): self.program_case(names)
        hint = getattr(self, "case_" + name, None); hint and hint()
    def case_XmlElement_Destruct(self):
        """Its four texts, short and long."""
        for a in self.texts_in_elements: self.text(self.pokes, a, self.words())
    def by_value(self, arg, wide):
        fake = {}; a = self.wides[3] if wide else self.texts[5]; letters = self.words(); self.text(fake, a, letters, wide); [self.pokes.__setitem__(k, v) for k, v in fake.items()]
        for i in range(7): self.give(arg + (f" {i}" if i else ""), fake.get((a + 4 * i, 4), 0))
    def words(self):
        rng = self.rng; choose = rng.choice; name = self.name; part = lambda *x: b"".join(choose(x) for _ in range(rng.randrange(6)))
        if "ToInteger" in name or "ToDouble" in name: return choose((b"", b"-", b"0x", b"", b"-")) + part(b"0", b"12", b"9", b"aF", b"x", b"X", b"3", b"7", b".", b"5", b"f", b"-", b"G", b"/", b"g", b"@", b"`", b"C", b":") if rng.random() < .6 else choose((b"0x1F", b"0XaC9", b"12345", b"3.25", b"-17.5", b"-1", b"12.x", b"0x", b"7.", b"-0.5", b"0xfg", b"0x9G", b"0x5`"))
        if "DecodeXml" in name: return part(b"&lt;", b"&gt;", b"&amp;", b"&quot;", b"&apos;", b"&nbsp;", b"&cr;", b"&#65;", b"&#x41;", b"&#x3g;", b"&#;", b"&;", b"&what;", b"&", b"a", b"some words", b";", b"&#", b"&#1;")
        if "EncodeUrl" in name: return bytes(choose((*b"\t\n\r %&+?", *b"abc", 200, 8, 64, 63, rng.randrange(1, 256))) for _ in range(rng.randrange(20)))
        if name.startswith("File_") or "Path" in name or "Folder" in name: return choose((b"", b"C:", b"C:\\", b"\\", b"/", b"..\\", b"", b"./")) + part(b"one", b"two\\", b"three/", b"..\\", b"../", b"..", b".", b".\\", b"a.b", b"long name", b"\\", b".txt", b"/")
        if "Trim" in name or "To" in name: return part(b" ", b"\t", b"ab", b"C d", b"\n", b" Z", b"\xe4", b"longer words")
        if "Evaluate" in name: return part(b"%name%", b"%other%", b"%a name of twenty letters%", b"%no%", b"%", b"%%", b"text ", b"%empty%")
        if "Format" in name: return choose((b"plain", b"%d and %d", b"%s", b"%5d|%x", b"%500d", b"%200d", b"100%%", b"%160d", b"%161d", b"%200000d", b"%2000000d"))
        if name.startswith("Key"): return choose((b"A", b"a", b"0", b"[", b"`", b"~", b"!", b"9", b"F1", b"shift", b"LBUTTON", b"RETURN", b"ten letter", b"eleven lett", b"", b"nokey", b"\xe4", bytes([rng.randrange(1, 256)])))
        return choose((b"", b"a", b"word", b"some words", b"a text of more than fifteen letters", bytes(rng.randrange(1, 256) for _ in range(rng.randrange(1, 24)))))
    def file(self):
        rng = self.rng; choose = rng.choice; name = self.name
        if "Utf8" in name or "WideString" in name or "OpenFile" in name or "GetChar" in name:
            letter = lambda: choose((b"a", b"\xc3\xa4", b"\xe2\x82\xac", b"\xf0\x9f\x98\x80", b"\xf8\x88\x80\x80\x80", b"\xfc\x84\x80\x80\x80\x80", b"\xc0\xaf", b"\xe0\x82\x80", b"\xf0\x80\x80\x80", b"\xf8\x80\x80\x80\x80", b"\xed\xa0\x80", b"\xef\xbf\xbf", b"\xef\xbf\xbe", b"\xef\xbb\xbf", b"\x80", b"\xe2\x82", b"\xfe", b"\xc3a", b"z", b"\xe0\xa0\x80", b"\xf0\x90\x80\x80", b"\xf8\x88\x80\x80\x80", b"\xfc\x80\x80\x80\x80\x80", b"\xfd\x80\x80\x80\x80\x80", b"\xf9\x80\x80\x80\x80", b"\xf1\x80\x80\x80", b"\xe1\x80\x80", b"\xee\x80\x80"))
            data = (b"" if "Decode" in name or rng.random() < .3 else choose((b"", b"\xef\xbb\xbf", b"\xff\xfe", b"\xfe\xff", b"\xef\xbb", b"\xef", b"\xff\xff", b"\xfe\xfe", b"\xef\xbb\xbb"))) + b"".join(letter() for _ in range(rng.randrange(6)))
        elif "Utf16" in name: data = b"".join(choose((b"a\0", b"\xff\xfe", b"\xfe\xff", b"\x01\xd8", b"\x01\xdc", b"\xd8\x01", b"\xdc\x01", b"\0b", b"\xff")) for _ in range(rng.randrange(5)))
        else: data = bytes(rng.randrange(256) for _ in range(rng.randrange(140)))
        self.long = len(data); return data
    def pack_case(self, names):
        rng, give, pokes = self.rng, self.give, self.pokes; choose = rng.choice; name = self.name; one = lambda *x: choose(x)
        files = [n for n, _ in FILES]; path = one(b"ONE.TXT", b"C:\\GAME\\one.txt", b"dir/two.txt", b"dir//two.txt", b"dir\\x\\..\\two.txt", b"x\\..\\one.txt", b"none", b"D:\\x", b"", b".\\zero", b"a..b", b"dir\\.x", b"\\..\\..\\q", *files); room = self.content + 0x800; self.bytes_at(pokes, room, path + b"\0"); self.bytes_at(pokes, room + 0x100, one(b"r", b"rb", b"rt", b"w", b"RB") + b"\0")
        for arg, v in (("path", room), ("mode", room + 0x100), ("maybeFile", choose((0, self.packfile))), ("size", rng.randrange(1, 5)), ("count", rng.randrange(0, 9)), ("distance", rng.randrange(-12, 13)), ("origin", rng.randrange(4)), ("letter", rng.randrange(300)), ("letters", rng.randrange(0, 12))):
            if arg in names and names[arg] != "Text*" and not (arg == "letter" and names[arg] == "char16_t*") and names[arg] != "bool": give(arg, v)
        if name.startswith("PakInterface_"):
            pattern = one(b"*", b"*.*", b"dir\\*.*", b"dir\\*.txt", b"*.TXT", b"DIR\\*.TXT", b"DIR\\*", b"DIR\\SUB\\*.DAT", b"nothing", b"Q*", b"O*Y", b"*\\THREE.DAT", b"D*\\THREE.DAT", b"*.DAT", b"ONE*", b"A*"); self.text(pokes, self.search + 0x20, pattern.upper() if name != "PakInterface_FindFirstFile" else pattern)
            self.text(pokes, self.search + 4, one(b"", b"", b"ONE.TXT", b"DIR\\TWO.TXT", b"NOT THERE", b"ZERO", b"A NAME LONGER THAN FIFTEEN.TXT")); pokes[self.search, 4] = one(0xFFFFFFFF, 0xFFFFFFFF, 0x77); self.bytes_at(pokes, room + 0x200, pattern + b"\0"); give("pattern", room + 0x200)
            if "path" in names and names["path"] == "Text*": self.text(pokes, self.texts[0], one(b"pack.pak", b"new.pak", b"a pack with a long name.pak", b"C:\\GAME\\new.pak", b"a/b.pak")); give("path", self.texts[0])
            pokes[self.interface, 4] = one(0, self.reader)
    def number_case(self, names, exact):
        rng, give, pokes = self.rng, self.give, self.pokes; choose = rng.choice; name = self.name
        if name.startswith("Buffer"):
            data = self.file() if "DecodeUtf8" in name or "WideString" in name else bytes(rng.randrange(256) for _ in range(40)); first = self.m.u32(self.buffer + 0x10); self.bytes_at(pokes, first, (data + bytes(40))[:40]); bits = choose((0, 8 * rng.randrange(41), rng.randrange(321))); used = (bits + 7) // 8 if "WideString" not in name else len(data[:40])
            if "Line" in name or "String" in name and "Wide" not in name: self.bytes_at(pokes, first, choose((b"line\r\nmore", b"\x05\0abcde", b"\0\x80abc", b"no end", b"\x20\0" + b"a" * 32)) + bytes(10))
            bits = 8 * used if "WideString" in name else bits; pokes[self.buffer + 0x14, 4] = first + used; pokes[self.buffer + 0x1C, 4] = choose((bits, bits, max(0, bits - 5), bits + 50)); pokes[self.buffer + 0x20, 4] = choose((0, 8, bits, max(0, bits - 3), rng.randrange(bits + 9))); pokes[self.buffer + 0x24, 4] = bits
            give("count", rng.randrange(0, 40)); give("value", rng.getrandbits(32)) if names.get("value") != "bool" else None; give("from", self.content)
            if name == "Buffer_DecodeUtf8Char": self.bytes_at(pokes, self.content, self.file()); pokes[self.content + 0x700, 4] = self.content; give("from", self.content + 0x700); give("left", choose((0, 1, 2, 3, 9, 9, 9)))
        if name.startswith("EncodingParser"):
            a = self.parser; m = self.m; first = m.u32(a + 0x14); self.at_file = choose((0, self.open, self.open, self.open)) if name in ("EncodingParser_AtEnd", "EncodingParser_CloseFile", "EncodingParser_GetChar", "EncodingParser_Destruct", "EncodingParser_Delete") else self.open
            pokes[a + 4, 4] = self.at_file; pokes[a + 0x18, 4] = first + 2 * choose((0, 0, 0, 1, 3)); pokes[a + 0x20, 4] = choose((0x612F80, 0x612FD0, 0x6132B0, 0x613440, 0x613510)); give("encoding", rng.randrange(6)); give("flags", rng.randrange(4)); give("maybeLetter", choose((0, self.b.places["char16_t*"][0], self.b.places["char16_t*"][0], self.b.places["char16_t*"][0])))
            for i in (0x24, 0x25, 0x26): pokes[a + i, 1] = rng.randrange(2)
        if name.startswith("Random"): pokes[self.rnd + 0x9C0, 4] = choose((0, 1, 300, 623, 624)); give("limit", choose((1, 2, 100, 0x7FFFFFFF, rng.getrandbits(31))) if "Float" not in name else struct.unpack("<I", struct.pack("<f", rng.uniform(-5, 100)))[0]); give("seed", choose((0, 1, rng.getrandbits(32)))); pokes[0x731D70, 4] = rng.randrange(3)
        if name == "PerfTimer_GetCPUSpeed": pokes[self.gives, 4] = choose((0, 0x80000000, 5, 7)); pokes[0x731D58, 4] = choose((0, 0, 9)); pokes[0x731D5C, 4] = 0
        if name.startswith("Ratio"): give("over", choose((800, 640, 4, 5, 0, -8, 1366))); give("under", choose((600, 480, 3, 4, 768, 1, 8)))
        if name.startswith("Md5"): a = self.b.places["Md5*"][0]; pokes[a + 0x10, 4] = 8 * choose((0, 1, 40, 55, 56, 60, 63, 64, 0x1FFFFFFF)); pokes[a + 0x14, 4] = 1; [pokes.__setitem__((a + 4 * i, 4), rng.getrandbits(32)) for i in range(4)]; give("count", choose((0, 1, 9, 63, 64, 65, 128, 200, 23)))
        if "PerfTimer" in name: a = self.b.places["Stopwatch*"][0]; pokes[a, 4], pokes[a + 4, 4], pokes[a + 0x10, 1] = 4_000_000_000 - rng.randrange(1000) & 0xFFFFFFFF, 0, rng.randrange(2); pokes[0x731D58, 4], pokes[0x731D5C, 4] = choose(((0, 0), (5, 0), (0, 1), (5, 0x80000000), (0, 0xFFFFFFFF)))
        if "Vista" in name or "9x" in name or name.startswith("AppData"): [pokes.__setitem__((a, 1), rng.randrange(2)) for a in (0x72DA98, 0x72DA99, 0x7E3EC8, 0x7E3EC9)]
