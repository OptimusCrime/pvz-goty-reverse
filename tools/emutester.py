"""Part of the bench for the drawing (emugraphics.py): the test of the graphics card. The registry, files with names of cards, the driver's file, and errors that are thrown:
they are caught where the tables of the function that catches them say, the original's or ours."""
import os
import pathlib
import struct
import pefile
from survey import ROOT
from emulate import STOP
from emusave import END

NAMES = {0x6FD4B8: "Version", 0x6FD4C0: "MinVidMemory", 0x6FD4D0: "RecVidMemory", 0x6FD4E0: "DisplayGUID", 0x6FD4EC: "FailureReason", 0x6FD4FC: "Warning"}
CARDS = (b"NVIDIA GeForce 7300", b"ATI Radeon X300", b"ati rage", b"Some other card", b"")
LINES = (b"geforce 7300\n", b"  \n", b"  radeon \n", b"nothing like it\n", b"\n", b"other card")
OURS = tuple("D3DTester_" + n for n in ("ReadResults", "WriteResults", "IsCardListed", "CheckCardLists", "TestOrReadResults", "Init", "TestAll", "TestAlpha", "TestAdditive", "TestAlphaAdditive", "TestModulated", "TestClip", "ReadBackPicture", "CheckResult"))

def prepare(d):
    m, note = d.m, d.note; names = ("fails", "version", "least", "wanted", "length", "card0", "card1", "card2", "card3", "error", "notice", "line", "lines", "files", "installed", "memory", "bits", "file", "year", "times", "folder", "starter", "takes"); block = m.alloc(4 * len(names))
    d.test = {n: block + 4 * i for i, n in enumerate(names)}; t = d.test; words = lambda x, n: [d.shown(x.arg(i)) for i in range(n)]; letters = lambda x, a: x.read(a, 300).split(b"\0")[0]
    def slot(address, name, n, act, more=lambda x: ""): m.put(address, d.stub(lambda x: (note(f"{name} {words(x, n)} {more(x)}"), x.ret(act(x) & 0xFFFFFFFF, 4 * n))[1]))
    def query(x):
        name = NAMES[x.arg(1)]; which = list(NAMES.values()).index(name)
        if x.u32(t["fails"]) == which + 1: return 2
        if x.arg(4):
            if which == 3: x.write(x.arg(4), x.read(t["card0"], 16)); x.put(x.arg(5), x.u32(t["length"]))
            elif which > 3: x.write(x.arg(4), (b"", b"a text", b"one that is longer than sixteen letters")[x.u32(t["error" if which == 4 else "notice"])] + b"\0")
            else: x.put(x.arg(4), x.u32(t[("version", "least", "wanted")[which]]))
        return 0
    slot(0x6D5018, "read", 6, query, lambda x: f"{NAMES[x.arg(1)]} {x.arg(5) and x.u32(x.arg(5))} {x.arg(3) and x.u32(x.arg(3))}")
    slot(0x6D5000, "write", 6, lambda x: 0, lambda x: f"{NAMES[x.arg(1)]} {x.read(x.arg(4), x.arg(5)).hex()}")
    def key(x): note(f"key {x.arg(0):#x} {letters(x, x.arg(1))} {letters(x, x.arg(3))} {[x.arg(i) for i in (2, 4, 5, 6, 8)]}"); x.put(x.arg(7), 0x4321); x.ret(0, 36)
    m.put(0x6D5004, d.stub(key))
    was_open = m.actions[m.stand_ins[0x6A0FA1]]; lists = {0x6FD504: 1, 0x6FD510: 2}  # the names of its two files; others open theirs as always
    def opened(x):
        if x.arg(0) not in lists: return was_open(x)
        note(f"opens {letters(x, x.arg(0))} {letters(x, x.arg(1))}"); x.put(t["line"], x.u32(t["lines"]) * (1 + (x.arg(0) == 0x6FD510)) % 7); x.ret(d.list_file if x.u32(t["files"]) & lists[x.arg(0)] else 0)
    d.quiet(0x6A0FA1, opened)
    was = m.actions[m.stand_ins[0x6A4B8F]]; d.quiet(0x6A4B8F, lambda x: x.ret(int(x.u32(t["line"]) >= 6)) if x.arg(0) == d.list_file else was(x))
    def line(x): n = x.u32(t["line"]); x.put(t["line"], n + 1); ends = x.u32(t["takes"]) == n; ends or x.write(x.arg(0), LINES[n % 6] + b"\0"); x.ret(0 if ends else x.arg(0))
    d.quiet(0x6A5047, line)
    d.quiet(0x5BC350, lambda x: (note("asks the newer DirectX"), x.put(x.arg(0), 11, 12, 13, 14) if x.u32(t["installed"]) else None, x.ret(x.u32(t["installed"])))[2])
    was_ability = m.actions[m.stand_ins[m.u32(0x6D505C)]]; m.put(0x6D505C, d.stub(lambda x: (note(f"ability {x.arg(1)}"), x.ret({8: 800, 10: 600, 12: x.u32(t["bits"])}[x.arg(1)], 8))[1] if x.arg(0) == 0x111 and d.b.testing.startswith("D3DTester") else was_ability(x)))
    slot(0x6D50E0, "folder", 2, lambda x: (x.write(x.arg(0), b"C:\\Folder\0"), x.u32(t["folder"]))[1])
    slot(0x6D50D0, "opens", 7, lambda x: x.u32(t["file"]), lambda x: letters(x, x.arg(0))); slot(0x6D50E8, "times", 4, lambda x: (x.put(x.arg(3), 7, 8), x.u32(t["times"]) & 1)[1]); slot(0x6D50DC, "date", 2, lambda x: (x.put(x.arg(1), x.u32(t["year"]) | 0x50000), x.u32(t["times"]) >> 1)[1], lambda x: x.read(x.arg(0), 8).hex()); slot(0x6D50EC, "closes", 1, lambda x: 1)
    find = m.actions[m.stand_ins[m.u32(0x6D50C8)]]; starter = d.stub(lambda x: (note("starts one of its own"), x.put(x.arg(1), d.direct_draw), x.ret(0x887601C2 if x.u32(t["starter"]) == 2 else 0, 16))[2])
    m.put(0x6D50C8, d.stub(lambda x: (note(f"finds {letters(x, x.arg(1))}"), x.ret(starter if x.u32(t["starter"]) else 0, 8))[1] if d.b.testing.startswith("D3DTester") else find(x)))
    for a, name, size in ((0x5CE040, "text", 0), (0x5CE0E0, "flag", 1)): d.quiet(a, lambda x, name=name, size=size: (note(f"keeps {name} {x.read(x.arg(0), 1).hex() if size else d.text(x.arg(0))}"), x.ret(0, 4))[1])
    d.list_file = m.alloc(16); d.canvas = m.alloc(100 * 100 * 4); d.shade = m.alloc(24); d.card_names = [m.alloc(0x20) for _ in CARDS]; [m.write(a, c + b"\0") for a, c in zip(d.card_names, CARDS)]
    thrown(d)

def newer_ready(d):
    """DirectX 8: its library, the function that starts it, its object and what that tells of the card; each of them can be missing."""
    m = d.m; d.lacks = m.alloc(4); say = d.note; letters = lambda x, a: x.read(a, 40).split(b"\0")[0]; table = m.alloc(0x40); thing = m.alloc(8); m.put(thing, table)
    def identify(x): say(f"card {x.arg(1)} {x.arg(2)}"); bad = x.u32(d.lacks) == 4; bad or (x.write(x.arg(3), b"driver.dll\0"), x.write(x.arg(3) + 512, b"a card with a long name\0"), x.put(x.arg(3) + 0x418, 11, 12, 13, 14)); x.ret(0x8876086A if bad else 0, 16)
    m.put(table + 0x14, d.stub(identify)); m.put(table + 8, d.stub(lambda x: (say("object gone"), x.ret(0, 4))[1])); start = d.stub(lambda x: (say(f"starts {x.arg(0)}"), x.ret(0 if x.u32(d.lacks) == 3 else thing, 4))[1])
    newer = {0x6D50CC: (lambda x: (say(f"library {letters(x, x.arg(0))}"), x.ret(0 if x.u32(d.lacks) == 1 else 0x4400, 4))[1]), 0x6D50C8: (lambda x: (say(f"function {x.arg(0):#x} {letters(x, x.arg(1))}"), x.ret(0 if x.u32(d.lacks) == 2 else start, 8))[1]), 0x6D50C0: (lambda x: (say(f"library gone {x.arg(0):#x}"), x.ret(1, 4))[1])}
    for slot, act in newer.items():
        at = m.u32(slot); usual = m.actions[m.stand_ins[at]] if at in m.stand_ins else lambda x, at=at: x._import(x.u, at, 8, None); m.put(slot, d.stub(lambda x, act=act, usual=usual: (act if d.b.testing.startswith("DirectX8_") else usual)(x)))

def newer(d, give, put, rng):
    put(d.lacks, rng.randrange(6)); give("number", d.numbers[0]); give("driver", d.texts[0]); give("card", d.texts[1]); put(0x731CCC, rng.choice((0, 0x99))); put(0x731CD0, 0)

def thrown(d):
    """fs:[0] leads from frame to frame, each names its tables (states, tries, who catches)."""
    m = d.m; after = m.alloc(16); kept = {}; first = m.read(0, 4)
    d.quiet(after, lambda x: (x.put(x.ebp - 4, kept["state"]), x.set(esp=x.u32(x.ebp - 0x10), eip=x.eax)))
    def fly(x, error):
        d.note("throws"); at = x.u32(0)
        while at not in (0, 0xFFFFFFFF):
            handler, state, ebp = x.u32(at + 4), x.i32(at + 8), at + 0xC; thunk = x.read(handler, 64); i = thunk.find(b"\xb8")
            while i >= 0 and thunk[i + 5] != 0xE9: i = thunk.find(b"\xb8", i + 1)
            info = struct.unpack_from("<I", thunk, i + 1)[0] if i >= 0 else 0
            if info and x.u32(info) >> 4 == 0x1993052:
                for low, high, top, count, catches in (struct.unpack("<5i", x.read(x.u32(info + 16) + 20 * n, 20)) for n in range(x.u32(info + 12))):
                    if low <= state <= high:
                        place = x.i32(catches + 8); place and x.put(ebp + place & 0xFFFFFFFF, error); x.put(0, at); kept["state"] = low - 1 & 0xFFFFFFFF; x.set(ebp=ebp, esp=x.esp - 0x100); x.put(x.esp, after); x.set(eip=x.u32(catches + 12)); return
            at = x.u32(at)
        d.note(f"not caught {d.text(error + 0xC if x.u32(error) == 0x6FDEC8 else error)}"); x.write(0, first); [x.set(**{r: 0}) for r in ("eax", "ebx", "ecx", "edx", "esi", "edi", "ebp")]; x.set(esp=END, eip=STOP)
    d.quiet(0x6A7576, lambda x: fly(x, x.arg(0)))
    pe = pefile.PE(str(ROOT / "build" / os.environ.get("PVZRE_BUILD", "x86") / "bin/Release/pvzre.dll")); slot = next(i.address for e in pe.DIRECTORY_ENTRY_IMPORT for i in e.imports if i.name == b"RaiseException") - pe.OPTIONAL_HEADER.ImageBase + 0x40000000; m.put(slot, d.stub(lambda x: fly(x, x.u32(x.arg(3) + 4))))

def tells(d, x, at, args, fails):
    """The card's memory, or its names and numbers."""
    if at == 0x5C: d.note(f"memory of {x.read(args[0], 16).hex()}"); fails or x.put(args[1], x.u32(d.test["memory"]))
    elif not fails: x.write(args[0], b"driver.dll\0"); x.write(args[0] + 512, b"Radeon 9700\0"); x.put(args[0] + 0x418, 11, 12, 13, 14)

def drawn(d, x, surface):
    """What the card has drawn, as the tests look for it: a plain colour, one with a pixel a little or far off, or stripes."""
    shade, kind, bits, _, spoilt, count = struct.unpack("<6I", x.read(d.shade, 24)); x.put(d.shade + 20, count + 1)
    if spoilt and count + 1 != spoilt: shade, kind, bits = (0x7F007F, 0x808080, 0x808080, 0x7F007F, 0)[count % 5], 3 * (count % 5 == 4), 32  # the tests one after the other: the others go well
    wide = bits != 16; off = {1: 0x040404, 2: 0x707070}.get(kind, 0)
    rows = [[(0xFFFFFF if i & 1 else 0) if kind == 3 else shade ^ (off if i == j == 5 else 0) for i in range(100)] for j in range(100)]; x.put(surface + 0x54, bits, *((0xFF0000, 0xFF00, 0xFF) if wide else (0xF800, 0x7E0, 0x1F)))
    x.write(d.locked, b"".join(struct.pack("<100I", *r) if wide else struct.pack("<100H", *(p >> 8 & 0xF800 | p >> 5 & 0x7E0 | p >> 3 & 0x1F for p in r)).ljust(400, b"\0") for r in rows)); x.put(surface + 0x10, 400)

def text(put, a, words): put(a, 0, *struct.unpack("<4I", words[:15].ljust(16, b"\0")), len(words[:15]), 15)

def case(d, name, give, put, rng):
    """What an earlier test left, which cards the lists name, what the card can; one call fails now and then."""
    m, t = d.m, d.test; again = lambda *v: rng.choice(v); byte = lambda a, v: put(a, (m.u32(a) & 0xFFFFFF00) | v)
    good = rng.random() < .6; put(t["fails"], 0 if good or rng.random() < .5 else rng.randrange(1, 7)); put(t["version"], 2 if good else again(2, 2, 2, 1)); put(t["least"], 5 if good else again(5, 5, 5, 6)); put(t["wanted"], 9 if good else again(9, 9, 9, 8)); put(t["length"], 16 if good else again(16, 16, 12)); put(t["card0"], 11, 12, 13, 14 if good else again(14, 14, 15)); put(t["error"], again(0, 0, 1, 2)); put(t["notice"], again(0, 1, 2))
    put(t["lines"], rng.randrange(7)); put(t["line"], rng.randrange(7)); put(d.ability + 0x1C, again(1, 2, 4, 7, 3, 7)); put(t["files"], again(0, 0, 1, 2, 3)); put(t["takes"], again(9, 9, 9, 3)); put(t["installed"], rng.randrange(2)); put(t["memory"], again(3 << 20, 6 << 20, 20 << 20, 64 << 20)); put(t["bits"], again(16, 32)); put(t["file"], again(0x6160, 0x6160, 0xFFFFFFFF)); put(t["year"], again(1999, 2001, 2002, 2005)); put(t["times"], again(0, 1, 2, 3, 3, 3)); put(t["folder"], again(0, 9, 9)); put(t["starter"], again(0, 1, 1, 1, 2)); put(d.at["skips"], again(0, 0, 0, 1, 2, 5)); put(d.at["code"], 0x887601C2); put(d.at["describes"], 0)
    for tester in d.testers:
        put(tester + 0xB0, 5, 9); put(tester + 0x20, 11, 12, 13, 14); put(tester + 0xBC, again(0, 1999, 2002, 2005)); put(tester + 0xB8, again(0, 1, 1, 1) | again(0, 1) << 8); put(tester + 0x1C, again(0, 0x4321, 0x4321, 0x4321))
        text(put, tester + 0x30, again(b"driver.dll", b"C:\\driver.dll", b"a/driver.dll")); text(put, tester + 0x4C, again(*CARDS))
        for at in (0x78, 0x94): text(put, tester + at, again(b"", b"some words"))
        if name.startswith("D3DTester_Test") or name.endswith("BackPicture"): put(tester + 8, d.surface); put(tester + 0xC, d.surface, d.surface, d.direct3d, d.device); put(tester + 4, d.direct_draw)
        side = 62 if name.endswith(("Clip", "TestAll")) else 12; put(tester + 0x68 + 4, d.canvas, side, side)  # small, for time
    put(m.app + 0x580, again(0, 0, 0, 0x100)); give("card", d.card_names[rng.randrange(len(CARDS))]); give("file", d.list_file); give("window", 0x77); give("directDraw", again(d.direct_draw, d.direct_draw, 0)); give("answer", again(0, 5, -5, 0x887601C2)); give("what", 0x6FD71C)
    if rng.random() < .4: put(d.failing, again(1, 0x15, 0x19, 0x1D, 0x29, 0x51, 0x11, 0x5D, 0x65, 0x6D, 0x81, 0x8D, 0x95))
    shade = again(0x7F007F, 0x808080, 0x7F007F, 0x808080, 0x102030); put(d.shade, shade, again(0, 0, 0, 1, 2), again(32, 32, 32, 16, 24, 8), again(0, 1, 2, 3, 3), rng.randrange(1, 7) if name.endswith(("TestAll", "OrReadResults")) and rng.random() < .8 else 0, 0)
