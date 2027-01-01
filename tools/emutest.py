#!/usr/bin/env python3
"""Our functions (src/pvzre, build/x86/bin/Release/pvzre.dll) against the original's, both in the emulator, on the same emulated level.

  python tools/emutest.py [part of a name or file ...] [--cases 400] [--seed 1] [--rounds 3] [--show]

Every case starts from the same level. The arguments are made up from our declaration (a Plant* is one of the level's plants, a row a small number ...);
what the function reads of the level is overwritten with numbers that its own code compares with, so the cases find their way into every branch.
Then the original and ours run, and must agree in: the result, every byte of the level and of the program's data, the stack, and every register the
original leaves alone (its callers may count on it). A case the original itself can not stand is no case. A function passes without a difference and
with every condition seen both ways, or with the open ones listed in re/unreachable.csv (what can not happen; cases that go there do not count). Exit code 0 if all pass. Results: re/verified.csv,
written by a run over everything; --note renews there only the functions of this run.
"""
import collections, csv, os, pathlib, random, re, struct, sys, time
from concurrent.futures import ProcessPoolExecutor
import pefile, emulate, emuboard, emudefinitions, emuparticles, emudraw, emudialogs, emumake
from unicorn import *
from unicorn.x86_const import *
from unicorn.x86_const import UC_X86_REG_EIP, UC_X86_REG_FP0, UC_X86_REG_FPSW
from brief import MD, IMG, ROWS, offset
from survey import ROOT
from emugarden import LONG, hint
from emuhints import HINTS
from emunudges import NUDGES, ALWAYS
import emuintro, emuscreens, emucredits, emutexts, emufill, emublit, emusave, emuplayers, emucontainers, emugraphics, emumisc
from emucases import more
DLL, SOURCES = ROOT / "build" / os.environ.get("PVZRE_BUILD", "x86") / "bin/Release/pvzre.dll", pathlib.Path(os.environ.get("PVZRE_SOURCES", ROOT / "src/pvzre"))  # a copy, while others work on the sources
AT = 0x40000000  # where our DLL lies in the emulator
REGISTERS = ("eax", "ebx", "ecx", "edx", "esi", "edi", "ebp")
REGISTER_NUMBERS = {"eax": 0, "ecx": 1, "edx": 2, "ebx": 3, "esi": 6, "edi": 7}
SPECS = {}  # the functions of the sources, once a process has started
FILES = {}  # address -> the file it is in; what a function needs of the tester goes by the beginning of the file's name, whatever folder it is in
KNOW_KIND_33 = ("Challenge_WaveStarted", "Intro_PlaceStreetZombies")  # they ask a wave for the zombie with the player's face; it stands behind the 33 kinds others count
LINE = re.compile(r"^REPLACE(?:_VOID)?\((0x[0-9A-Fa-f]+), (\d+), (\w+), ([\w, ]+)\)", re.M)

def functions():
    """address -> (name, bytes taken off the stack, places, result type, [(type, name)], source file) from the sources."""
    out = {}
    for path in sorted(SOURCES.rglob("*.cpp")):
        s = path.read_text(encoding="utf-8").replace("Real ", "double ")  # src/pvzre/real.h: in 32 bits the same
        for m in LINE.finditer(s):
            address, pops, name, places = int(m[1], 16), int(m[2]), m[3], m[4].replace(" ", "").split(",")
            d = re.search(rf"^((?:const )?[\w:]+\*?) {name}\(([^)]*)\)", s, re.M)
            if not d: raise SystemExit(f"{path.name}: no declaration of {name} at the start of a line")
            args = [(*re.sub(r"\s*/\*.*?\*/", "", a).strip().rsplit(" ", 1), "unnamed")[:2] for a in d[2].split(",") if a.strip()]
            args = [(k, n + (" high" if k == "double" else f" {i}") * (i > 0)) for k, n in args for i in range(emucontainers.WORDS.get(k) or {"Text": 7, "WideText": 7}.get(k.split("::")[-1], 1))]  # a double takes two places on the stack, a whole text seven
            if not args: places = []  # the bridge wants a place even so
            if len(args) != len(places): raise SystemExit(f"{name}: {len(args)} arguments, {len(places)} places")
            out[address] = name, pops, places, d[1], args, "game/" + path.name; FILES[address] = path.relative_to(SOURCES).as_posix()
    return out

class Dll:
    """Our DLL as the loader would lay it out, without starting it."""
    def __init__(self, path=DLL):
        pe = pefile.PE(str(path)); pe.relocate_image(AT); self.image = pe.get_memory_mapped_image(); self.size = (len(self.image) + 0xFFFF) & ~0xFFF
        table = next(e.address for e in pe.DIRECTORY_ENTRY_EXPORT.symbols if e.name == b"pvzre_table"); u32 = lambda a: struct.unpack_from("<I", self.image, a - AT)[0]
        first, last = u32(AT + table), u32(AT + table + 4); self.entries = {u32(a): u32(a + 8) for a in range(first + 12, last, 4) if 0x401000 <= u32(a) < 0x6D5000 and AT <= u32(a + 8) < AT + self.size}
        self.bodies = {}
        for address, entry in self.entries.items():  # our function itself, behind the bridge: pushad, mov ebp, esp, one push per argument, call
            at = entry - AT + 3
            while self.image[at] == 0xFF: at += 3 if self.image[at + 1] == 0x75 else 6
            if self.image[at] == 0xE8: self.bodies[address] = AT + at + 5 + struct.unpack_from("<i", self.image, at + 1)[0]
    # Functions whose answer the emulated level changes below them: a number out of the settings (emumake.py) and the clip of a canvas without a picture, whose size comes from stand-ins.
    # When another function of ours calls them, the original's are run. The program of its own has none to run.
    ANSWERED = (0x5DDF20, 0x59FB10, 0x59FAC0)
    def function_at(self, place):
        """In words, in which of our functions a place of the DLL probably lies."""
        before = [(body, address) for address, body in self.bodies.items() if body <= place]
        return f", behind the start of {max(before)[1]:#x}" if before and place < AT + self.size else ""
    def load(self, m): m.u.mem_map(AT, self.size + 0x8000); m.write(AT, self.image); self.detours = {}; self.spare = AT + self.size
    def stand_ins(self, m, but=()):
        """Where the emulator has something of its own in place of one of the original's functions, ours is not run either when another one of ours calls it:
        it goes to the original's address, as it does as long as that function is not rewritten. Not for the functions under test (but)."""
        for address in (*m.stand_ins, *(a for a in self.ANSWERED if a not in m.stand_ins)):
            if address not in self.bodies or address not in SPECS or "ebp" in SPECS[address][2]: continue  # the way back hangs on ebp
            if address not in self.detours:
                places = SPECS[address][2]; stack = [i for _, i in sorted((int(p[1:]), i) for i, p in enumerate(places) if p.startswith("s"))]; code_ = b"\x55\x8b\xec\x53\x56\x57" + b"".join(b"\xff\x75" + bytes([8 + 4 * i]) for i in reversed(stack))
                for i, p in enumerate(places):
                    if not p.startswith("s"): code_ += b"\x8b" + bytes([0x45 | REGISTER_NUMBERS[p] << 3, 8 + 4 * i])
                m.write(self.spare, code_ + b"\xe8" + struct.pack("<i", address - self.spare - len(code_) - 5) + b"\x8d\x65\xf4\x5f\x5e\x5b\x5d\xc3")
                self.detours[address] = self.spare; self.spare += (len(code_) + 13 + 15) & ~15
            body = self.bodies[address]; now = self.image[body - AT:body - AT + 5] if address in but else b"\xe9" + struct.pack("<i", self.detours[address] - body - 5)
            if m.read(body, 5) != now: m.write(body, now); m.u.ctl_flush_tb()

JOINED = {0x49B050: 0x49B06A}  # the list of functions has a function in two pieces: the second one lies right behind
def code(address):
    """Instructions of one of the original's functions."""
    return list(MD.disasm(IMG[offset(address):offset(address) + int(ROWS[address]["size"]) + (int(ROWS[JOINED[address]]["size"]) if address in JOINED else 0)], address))
def constants(address, depth=1):
    """Numbers the function (and what it calls directly) compares or works with."""
    out = set()
    for y in code(address):
        if y.mnemonic in ("cmp", "sub", "add", "lea", "mov", "test", "push", "or", "and"):
            for n in re.findall(r"(?<![\w])(-?(?:0x[0-9a-f]+|\d+))(?![\w\]])", y.op_str.split("ptr")[-1] if y.mnemonic == "lea" else y.op_str.split(",")[-1]):
                if abs(int(n, 0)) < 0x20000: out.add(int(n, 0))
        if depth and y.mnemonic == "call" and y.op_str.startswith("0x") and int(y.op_str, 16) in ROWS: out |= constants(int(y.op_str, 16), depth - 1)
    return out
def fractions(address):
    """Numbers it loads or compares on the floating point unit."""
    out = {-1.0, 0.0, 1.0}
    for y in code(address):
        m = re.search(r"(dword|qword) ptr \[(0x[0-9a-f]+)\]", y.op_str)
        if y.mnemonic.startswith("f") and m and 0x6D0000 <= int(m[2], 16) < 0x71F000:
            v = struct.unpack("<d" if m[1] == "qword" else "<f", IMG[offset(int(m[2], 16)):offset(int(m[2], 16)) + (8 if m[1] == "qword" else 4)])[0]
            if abs(v) < 1e6: out |= {v, v - 1, v + 1, -v, v * 1.01}
    return sorted(out)
FLOATS = {}
def reads_float(eip):
    """Is this instruction one of the floating point unit's?"""
    if eip not in FLOATS: y = next(MD.disasm(IMG[offset(eip):offset(eip) + 16], eip), None) if 0x401000 <= eip < 0x6D5000 else None; FLOATS[eip] = bool(y and y.mnemonic.startswith("f") and not y.mnemonic.startswith("fi") and "dword" in y.op_str)
    return FLOATS[eip]
JUMPS = lambda y: y.mnemonic.startswith("j") and y.mnemonic != "jmp"

class Bench:
    """A level to work on, put back after every run."""
    def __init__(self, level=33, crowd=False, desk=False, particles=False, widgets=False, dialogs=False, sounds=False, area=None):
        from world import World
        self.m = m = World(level=level); m.begin(); self.dll = Dll(); self.dll.load(m)
        for c, r, k in ((0, 0, 0), (1, 0, 1), (2, 1, 5), (3, 2, 16), (3, 2, 7), (4, 3, 19), (0, 4, 9), (1, 5, 41), (5, 1, 17), (6, 0, 3), (2, 4, 30)): m.add_plant(c, r, k)
        for i, k in enumerate((0, 2, 4, 7, 11, 12, 22, 25)): m.add_zombie(k, i % 6)
        for i, k in enumerate((1, 2, 4, 5, 16)): m.call(0x40CB10, 300 + 40 * i, 200, k, 3, ecx=m.board) if 0 else None
        if crowd:  # for the files about zombies: one of every kind, some beside a plant, one with a ladder on its square
            for i, k in enumerate((8, 16, 3, 14, 17, 18, 20, 21, 23, 24, 13, 5, 6, 1, 15, 19, 26, 28, 29, 30, 27, 9)): m.add_zombie(k, i % 6 if k not in (14, 11) else 2)
        m.step(40); pools = m.board
        self.places = {"Board*": [m.board], "App*": [m.app], "Player*": [m.user], "Garden*": [m.garden], "Challenge*": [m.u32(m.board + 0x178)], "Plant*": m.plants(), "Zombie*": m.zombies(), "Projectile*": self.fill(0xE0, 0x94), "Coin*": self.fill(0xFC, 0xD8), "Mower*": self.fill(0x118, 0x48), "GridItem*": self.fill(0x134, 0xEC)}
        if crowd:
            for i, z in enumerate(self.places["Zombie*"][8:16]): m.put(z + 0x2C, float(60 + 80 * i)); m.put(z + 8, 60 + 80 * i)
            of = {m.u32(z + 0x24): z for z in self.places["Zombie*"]}; ids = [m.u32(of[k] + 0x164) for k in (8, 9, 0, 2)]; m.put(of[9] + 0xF0, ids[0]); m.put(of[8] + 0xF4, *ids[1:], ids[1])  # a group of dancers
            for z in (of[26], of[29]): m.call(0x47BC70, 0x6F29C4, 3, 0, eax=0, esi=m.u32(m.u32(m.u32(m.app + 0x940) + 8)) + 0xA0 * (m.u32(z + 0x144) & 0xFFFF))  # these heads are shooting
            m.put(of[1] + 0x148, m.u32(m.call(0x459460, *struct.unpack("<3I", struct.pack("<2fI", 0, 0, 0)), eax=m.app, ebx=143) + 0x9C))  # a head for a face of the player's
            import csv; [m.put(int(r["variable"], 16), int(r["variable"], 16)) for r in csv.DictReader(open(ROOT / "analysis/variables.csv", encoding="utf-8")) if r["name"].startswith(("IMAGE", "SOUND")) and m.u32(int(r["variable"], 16)) == 0]  # pictures and sounds: each one another
            for i, (g, z) in enumerate(zip(self.places["GridItem*"], self.places["Zombie*"][8:12])): m.put(g + 8, 3); m.put(g + 0x10, i); m.put(g + 0x14, m.u32(z + 0x1C))
        spare = m.alloc(0x1000); rnd = m.alloc(0x1000); m.call(0x5FD530, 1234, ecx=rnd)  # room for results and lists; a generator of its own
        self.places |= {f"Pool<{k}>*": [m.board + at] for k, at in (("Zombie", 0xA8), ("Plant", 0xC4), ("Projectile", 0xE0), ("Coin", 0xFC), ("Mower", 0x118), ("GridItem", 0x134))}
        squares = m.alloc(0x28C); [m.put(squares + 12 * i, 4 + i // 5, i % 5, 10000) for i in range(25)]; m.put(squares + 0x288, 25)
        self.places |= {"Hand*": [m.u32(m.board + 0x150)], "Message*": [m.u32(m.board + 0x158)], "Bank*": [m.u32(m.board + 0x15C)], "Intro*": [m.u32(m.board + 0x174)], "Glow*": [m.u32(m.board + 0x154)], "Packet*": [m.u32(m.board + 0x15C) + 0x28 + 0x50 * i for i in range(6)], "PlantsOn*": [spare], "WavePlan*": [spare], "Hit*": [spare], "Square*": [spare], "Squares*": [squares], "Random*": [rnd]}
        fields = m.alloc(0x400); kinds = random.Random(5)  # match three: a mixed field, one with gaps; room for numbers; the plants of the garden
        for i in range(108): m.put(fields + 4 * i, kinds.choice((0, 3, 5, 8, 29, 31)) if i < 54 or kinds.random() < .8 else -1)
        for i in range(4): m.put(m.user + 0x388 + 0x58 * i, (38, 8, 16, 0)[i], i % 4, i, i % 4); m.put(m.user + 0x388 + 0x58 * i + 0x24, i, 1, 4)
        systems = m.u32(m.u32(m.app + 0x940)); block, used = m.u32(systems), m.u32(systems + 4)  # particle systems without particles, and a text
        for i in range(4): m.write(block + 0x2C * (used + i), bytes(0x2C)); m.put(block + 0x2C * (used + i), (24, 34, 28, 52)[i], 0, systems); m.put(block + 0x2C * (used + i) + 0x28, 0x7000 + i << 16 | used + i)
        m.put(systems + 4, used + 4); m.put(systems + 0xC, used + 4); text = m.alloc(0x1C); m.write(text + 4, b"text"); m.put(text + 0x14, 4, 15)
        self.places |= {"Particles*": [block + 0x2C * (used + i) for i in range(4)], "Text*": [text]}
        def date(x):  # a date from seconds without the time zone of this computer: year and day of the year
            out, t = x.arg(0), x.u32(x.arg(1)) + (x.u32(x.arg(1) + 4) << 32); day = t // 86400 % 2 ** 31; x.put(out, t % 60, t // 60 % 60, t // 3600 % 24, 1, 0, 70 + day // 365, 0, day % 365, 0); x.ret(0)
        m.replace(0x6A211F, date)
        self.places |= {"MatchField*": [fields, fields + 216], "int*": [fields + 0x200, fields + 0x240], "PottedPlant*": [m.user + 0x388 + 0x58 * i for i in range(4)]}
        effects = m.u32(m.app + 0x940); pool = m.u32(effects + 8); block, used = m.u32(pool), m.u32(pool + 4)
        def slots(pool, size, id_at, n):  # new records of a pool of effects, all zero but the id
            block, used = m.u32(pool), m.u32(pool + 4); have = [block + size * (used + i) for i in range(n)]
            for i, a in enumerate(have): m.write(a, bytes(size)); m.put(a + id_at, 0x7100 + i << 16 | used + i)
            m.put(pool + 4, used + n); m.put(pool + 0xC, used + n); m.put(pool + 0x10, m.u32(pool + 0x10) + n); return have
        band = m.alloc(0x40); m.put(band, 0, 20, 1.0, 1); trails = slots(m.u32(effects + 4), 0xEC, 0xE8, 2); groups = slots(m.u32(effects + 12), 0x30C, 0x308, 5)  # one point, everything, one inside another, nothing, a shared one
        for t in trails: m.put(t + 0xB0, 100); m.put(t + 0xB4, band)
        bodies = [a for a in range(block, block + 160 * used, 160) if m.u32(a + 0x9C) >> 16]; ident = lambda a, at: m.u32(a + at); some = [ident(a, 0x9C) for a in bodies]
        def hang(group, *what):
            for i, (kind, n) in enumerate(what): m.put(group + 0x30 * i, n, kind, 1.0, 0.0, 5.0 * i, 0.0, 1.0, -3.0, 0.0, 0.0, 1.0, 0)
            m.put(group + 0x300, len(what))
        hang(groups[0], (2, some[-1])); hang(groups[1], (0, ident(self.places["Particles*"][0], 0x28)), (1, ident(trails[0], 0xE8)), (2, some[-2]), (3, ident(groups[0], 0x308)), (2, some[-3]), (2, 0x12340000)); hang(groups[2], (3, ident(groups[4], 0x308)), (0, 0)); hang(groups[4], (2, some[-4]), (1, ident(trails[1], 0xE8)))
        links = m.alloc(0x40); m.put(links, *(ident(g, 0x308) for g in groups), 0, 0x12340001); data = m.u32(bodies[0] + 0xC); track = m.u32(data); frames = m.u32(track + 4)
        for i, a in enumerate(bodies[:3]): m.put(m.u32(a + 0x58) + 0x40, ident(groups[(0, 2, 1)[i]], 0x308))
        times = m.alloc(0x40); m.put(times, .25, 3, 4, 0.0, 0, 0, .75, 1, 2); nodes = m.alloc(0x100); m.put(nodes, nodes + 0x20, 3, nodes + 0x20, 1, nodes, 0, nodes + 0x5C, 2)
        for i, (t, c, k) in enumerate(((.1, 1, 1), (.4, 2, 5), (.8, 3, 1), (0.0, 7, 0), (1.0, 1, 1))): m.put(nodes + 0x20 + 20 * i, t, 1.0 * i, 3.0 + i, c, k)
        self.places |= {"Attachment*": groups, "std::uint32_t*": [links + 4 * i for i in range(7)], "AnimationFrame*": [frames, frames + 0x2C * 5, m.u32(track + 16)], "AnimationTrack*": [m.u32(bodies[0] + 0x58) + 0x60], "FrameTime*": [times, times + 12, times + 24], "FloatTrack*": [nodes, nodes + 8, nodes + 16, nodes + 24], "Point*": [times], "AnimationData*": [data], "Pool<Animation>*": [pool], "Pool<Attachment>*": [m.u32(effects + 12)], "float*": [m.u32(effects + 8) and bodies[1] + 0x24]}
        self.places["Animation*"] = [block + 160 * i for i in range(used) if m.u32(block + 160 * i + 0x9C) >> 16][:12]; self.ids = [m.u32(a + n) for kind, n in (("Zombie*", 0x164), ("Plant*", 0x148), ("Animation*", 0x9C)) for a in self.places[kind]]
        m.put(0x7E51A4, 1)  # the processor has SSE2: numbers too large for a whole number become 0x80000000, as in the game
        if desk: from emudesk import Desk; self.outside = []; self.silent = set(); self.desk = Desk(self); emuintro.prepare(self)  # window system, screens, sounds and music
        if desk:  # words to type on the lawn, each with the letters typed so far
            self.words = [m.alloc(0x38) for _ in range(10)]; m.put(m.app + 0x9B0, *self.words)
            for i, w in enumerate(self.words): m.write(w + 4, b"word%d" % i); m.put(w + 0x14, 5, 15); m.put(w + 0x30, 0, 15)
        if sounds: from emusound import Sounds; self.outside = []; self.widgets = Sounds(self)
        if widgets: from emuwidgets import Widgets; self.outside = []; self.widgets = Widgets(self)  # windows of the framework
        if not (crowd or desk or particles or widgets or dialogs or sounds or area): emumake.numbers(self)
        if dialogs: import emudialogs; emudialogs.prepare(self)  # the game's own dialogs
        self.area = area
        if area: self.outside = []; area.outfit(self)
        self.loaded = set(m.loaded)  # animations; what a run loads is forgotten with its memory
        self.fixed = getattr(self, "fixed", set()) | {m.u32(effects + 4 * i) + at + 0xC for i in (0, 2, 3) for at in ((0, 0x1C, 0x38) if i == 0 else (0,))}  # next free slot of the effects: a new one must not land on one that is there
        if desk: self.fixed |= {w + at for w in self.words for at in range(0, 0x38, 4)}  # texts stay whole
        self.programs = {}; self.outside = []  # what was called of the parts that are absent in the emulator (pictures, sound, Windows), in order
        for at, act in [(at, act) for at, act in m.actions.items() if at not in getattr(self, "silent", ())]: m.actions[at] = lambda x, at=at, act=act: (self.outside.append(f"{at:#x}"), act(x))[1]
        if particles: emuparticles.prepare(self)
        if crowd: pictures_drawn(self); emuscreens.prepare(self)
        m.u32(m.app + 0x3A0) or m.put(m.app + 0x3A0, m.alloc(0x100))  # the graphics card
        emucredits.prepare(self); emutexts.prepare(self)
        self.scratch = m.alloc(0x100); m.u32(0x731C9C) or m.put(0x731C9C, m.alloc(0x800)); self.low, self.free, self.end = self.heap(), m.top, m.top + 0x60000;  # what a function allocates lies between free and end
        self.pages = set(); self.read = {}
        self.base = {p: m.read(p << 12, 4096) for a, n in ((0, 0x1000), (0x71F000, 0xC8000), (self.low, self.end - self.low)) for p in range(a >> 12, (a + n + 4095) >> 12)}
        def wrote(u, kind, address, size, value, data): self.pages.add(address >> 12); self.pages.add(address + size - 1 >> 12)
        def nothing(u, kind, address, size, value, data):
            if not self.null and u.mem_read(u.reg_read(UC_X86_REG_EIP), 1) != b"\x64": self.null = u.reg_read(UC_X86_REG_EIP)  # address 0 is also the head of the exception list, which only the original keeps (fs:[0])
        self.cpu = m.u.context_save(); self.null = False; m.u.hook_add(UC_HOOK_MEM_WRITE | UC_HOOK_MEM_READ, nothing, begin=0, end=0xFFF)  # the first page is there in the emulator; in the game reading a field of a missing record ends the program
        m.u.hook_add(UC_HOOK_MEM_WRITE, wrote); write = m.write
        def noted(a, data): self.pages.update(range(a >> 12, (a + len(data) + 4095) >> 12)); write(a, data)  # the parts done in Python write past the emulator's eyes
        m.write = noted
    def heap(self): import emulate; return emulate.HEAP
    def fill(self, head, size, n=4):
        """Records of a pool, live ones made by hand where the level has none: all zero but the id."""
        m = self.m; id_at = 0xD0 if size == 0xD8 else size - 4; block = m.u32(m.board + head); used = m.u32(m.board + head + 4); have = [block + size * i for i in range(used) if m.u32(block + size * i + id_at) >> 16]
        for i in range(used, max(used, n)): a = block + size * i; m.write(a, bytes(size)); m.put(a + id_at, 0x7000 + i << 16 | i); m.put(a, m.app, m.board); have.append(a)
        if m.u32(m.board + head + 0xC) == used: m.put(m.board + head + 0xC, max(used, n))  # a new one lands behind them
        m.put(m.board + head + 4, max(used, n)); return have
    def note(self, u, kind, address, size, value, data):
        """What the original reads of the level, by the instruction that reads it."""
        if self.low <= address < self.end and size <= 4: self.read.setdefault(u.reg_read(UC_X86_REG_EIP), {})[address, size] = 1
    def poke(self, address, data): self.pages.add(address >> 12); self.pages.add(address + len(data) - 1 >> 12); self.m.write(address, data)
    def restore(self):
        """Puts back what was written. Returns the differences as {address: byte}."""
        out = {}
        for p in self.pages:
            if p in self.programs:
                if self.m.read(p << 12, 4096) != self.programs[p]: self.m.write(p << 12, self.programs[p]); self.m.u.ctl_flush_tb()
                continue
            x = self.base.get(p)
            if x is None: continue  # the stack
            y = self.m.read(p << 12, 4096)
            if x != y: out.update({(p << 12) + i: v for i, (u, v) in enumerate(zip(x, y)) if u != v}); self.m.write(p << 12, x)
        self.pages.clear(); return out
    def keep_programs(self):
        """The original's code and constants and our DLL as they are for this function: a case that writes there must not spoil the ones after it."""
        self.programs = {}
        for a, n in ((0x401000, 0x31E000), (AT, self.dll.size)): image = bytes(self.m.u.mem_read(a, n)); self.programs.update({a + i >> 12: image[i:i + 4096] for i in range(0, n, 4096)})
    def run(self, at, stack, regs, pops, limit=300_000):
        """(result, registers, differences) of one run, or the reason why it did not finish."""
        m = self.m; m.u.reg_write(UC_X86_REG_FPSW, 0); self.outside.clear(); m.sounds.clear(); m.top = self.free; m.loaded = set(self.loaded)
        import emulate; m.u.mem_write(emulate.STACK + emulate.STACK_SIZE - 0x11000, bytes(0x10000))  # what earlier runs left there would find its way into unused parts of texts
        self.null = False
        try: m.call(at, *stack, limit=limit, **regs)
        except Exception as e: self.restore(); m.u.context_restore(self.cpu); return None, str(e)  # a jump through a null pointer runs whatever lies there, which may set segment registers: every later case would fail
        if self.null: self.restore(); return None, f"goes through a null pointer (at {self.null:#x}{self.dll.function_at(self.null)})"
        if any(0x401000 <= p << 12 < 0x6EA000 for p in self.pages): self.restore(); return None, "writes into the program"
        if any(self.end <= p << 12 < self.low + 0x8000000 for p in self.pages): why = f"writes behind the level, at {max(self.pages) << 12:#x} and the end is {self.end:#x}"; self.restore(); return None, why  # a slot that no pool has: nothing would put that back
        top = (m.u.reg_read(UC_X86_REG_FPSW) >> 11) & 7; st0 = m.u.reg_read(UC_X86_REG_FP0 + top) if top else None  # FP0 is the first place of the unit, not the top of its stack
        return {"eax": m.eax & 0xFFFFFFFF, "st0": st0, "regs": {r: getattr(m, r) & 0xFFFFFFFF for r in REGISTERS}, "esp": m.esp, "outside": list(self.outside) + list(m.sounds), "memory": self.restore()}, None

def pictures_drawn(b):
    """A page to draw on, 800 by 600; what is drawn there is only noted: the picture or animation with its colours, the place, and the state of the page."""
    m = b.m; page = m.alloc(0x80); image = m.alloc(0x40); m.put(image + 0x24, 800, 600, 1, 1); m.call(0x59E6C0, 0, ecx=page); m.put(page + 4, image)
    for a in (0x6D3F40, 0x6D4020): m.call(a)  # colours set when the program starts
    def note(at, registers, words, pop, graphics, rects=(), animation=False, bools=()):
        def drawn(x):
            values = [getattr(x, r) & 0xFFFFFFFF for r in registers] + [x.arg(i) for i in range(words)]
            page = x.read(values[graphics] + 8, 0x42); values[graphics] = page.hex()
            for i in bools: values[i] &= 255  # the rest of the word means nothing
            for i in rects: values[i] = x.read(values[i], 36 if (at, i) == (0x520A40, 3) else 16).hex()
            if animation and values[0]: values.append(x.read(values[0] + 0x24, 0x5C).hex())
            b.outside.append(f"{at:#x} {values}"); x.ret(0, pop)
        m.replace(at, drawn)
    note(0x59F900, ("ecx",), 3, 12, 0); note(0x59F6C0, ("ecx",), 4, 16, 0, (2, 3), bools=(4,)); note(0x520D90, ("edi", "esi"), 4, 0, 1); note(0x520E60, ("edi", "esi"), 4, 0, 1); note(0x520BC0, ("esi",), 6, 0, 0)
    note(0x520A40, ("eax", "ecx", "ebx"), 4, 0, 1, (2, 3, 4, 5)); note(0x477F00, ("eax", "edx"), 4, 16, 2); note(0x520CA0, ("esi",), 7, 0, 0); note(0x5A03E0, ("ecx",), 5, 20, 0)
    note(0x59F180, ("ecx",), 3, 12, 0); note(0x59F2C0, ("ecx",), 4, 16, 0, (4,)); note(0x59F9A0, ("ecx",), 4, 16, 0, (4,)); note(0x59F850, ("ecx",), 3, 12, 0, (2, 3)); note(0x59EB80, ("ecx",), 4, 16, 0); note(0x478050, ("ecx", "ebx", "eax"), 2, 8, 0); note(0x4780C0, ("ecx", "ebx", "eax"), 2, 8, 0); note(0x495D30, (), 9, 0, 0, bools=(7, 8))
    note(0x47AEB0, ("ecx",), 2, 8, 1, animation=True); note(0x46BEE0, (), 2, 8, 1); note(0x406830, ("ecx",), 2, 8, 1)
    import csv; font = m.alloc(0x60); m.put(font, 0x6FDF4C); [m.put(int(r["variable"], 16), font) for r in csv.DictReader(open(ROOT / "analysis/variables.csv", encoding="utf-8")) if r["name"].startswith("FONT") and m.u32(int(r["variable"], 16)) == 0]  # one font for all
    letters = lambda x, a: x.read(x.u32(a + 4) if x.u32(a + 0x18) > 15 else a + 4, x.u32(a + 0x14)); m.replace(0x5A93E0, lambda x: x.ret(7 * x.u32(x.arg(0) + 0x14), 4))
    m.replace(0x5AA240, lambda x: (b.outside.append(f"text {letters(x, x.arg(3))} {x.arg(1)} {x.arg(2)} {x.read(x.arg(4), 16).hex()} {x.read(x.arg(0) + 8, 0x42).hex()}"), x.ret(0, 24))[1])
    [m.replace(a, lambda x: x.ret(x.ecx)) for a in (0x5BCF70, 0x55E470)]  # its list of earlier states holds an address on the stack
    nodes = m.alloc(0x20); m.put(nodes, 0, nodes + 0x10); m.put(nodes + 0x10, 1, 0)
    def started(x):  # a particle system; those for beards and glasses may have two emitters, although no particles are loaded
        a, kind = x.arg(0), x.edx; x.put(a, kind, x.arg(3)); x.put(a + 0x18, x.u32(a + 8) + 0x68); x.put(a + 0x20, x.ecx)
        if kind >= 0x5E and x.u32(b.scratch + 0xF0): x.put(a + 0xC, nodes, nodes + 0x10, 2)
        x.ret(None, 16)
    m.replace(0x524610, started)
    m.replace(0x5A1300, lambda x: x.ret(100)); m.replace(0x5A1320, lambda x: x.ret(80)); b.places["Graphics*"] = [page]; b.places["BodyPlace*"] = [m.alloc(0x20)]; emudraw.prepare(b)
TRACKS = (0x6F2F28, 0x6FB5A8, 0x6F28D4, 0x6FB348, 0x6FB3BC, 0x6EE470, 0x6FBC38, 0x6F29C4, 0x6FB3EC)  # names of parts of animations, in the original's own data (const char*)
SECONDS = float(os.environ.get("PVZRE_SECONDS", 40))  # how long to look for ways not seen yet
SMALL = {"column": range(-1, 10), "row": range(-1, 7), "type": range(-1, 54), "kind": range(-1, 54), "x": range(-60, 860), "y": range(-60, 660), "amount": range(0, 400), "cost": range(0, 400), "wave": range(0, 30), "way": range(0, 2)}
DESKED = ("Plant_Name", "Plant_ToolTipText", "Board_BeginPlay", "Board_UpdateFinish", "Board_UpdatePointer", "Board_UpdateMouse", "Board_HitTest", "Board_ApplyCheatLooks", "Board_Update", "Board_UpdateLevel", "Board_BeginPlay", "Board_StartLevel", "Board_CollectAndCount", "Board_FadeOut", "Board_LevelWon", "Board_NextRound", "Board_MouseUp", "Board_MouseDown", "Board_KeyDown", "Board_ZombieGotThrough", "Board_TypedCheat", "Board_UpdateToolTip",
    "TreeOfWisdom_OpenStore", "ZenGarden_OpenStore", "TreeOfWisdom_Leave", "ZenGarden_NextGarden", "ZenGarden_SellPlant", "ZenGarden_PlacePot", "ZenGarden_Update", "ZenGarden_ClickDave", "ZenGarden_Click", "ZenGarden_LeaveGarden", "TreeOfWisdom_Click",
    "TreeOfWisdom_Grow", "TreeOfWisdom_Update", "Challenge_UpdateSlotMachine", "Challenge_InitLevel", "Challenge_PuzzleDone", "Challenge_Click", "Challenge_Update", "Challenge_ToolTip", "VaseBreaker_ShowShovelAdvice", "VaseBreaker_TalkBetweenRounds",
    "VaseBreaker_OpenVase", "Beghouled_MatchFound", "Beghouled_Update", "Beghouled_ClickUpgrade", "LastStand_UpdateButton", "IZombie_Update", "Squirrel_Uncovered", "Squirrel_Update", "ZenGarden_StartLesson", "TreeOfWisdom_Construct", "Beghouled_NoMovesMessage", "Zombiquarium_Update", "Survival_NextRound", "Challenge_RoundPresent",
    "Coin_Collect", "Coin_UpdateCollected", "Board_AddCoin", "Board_ClickCoins", "SeedPacket_Click", "Board_TrySave", "Board_TryLoad", "Board_LoadScenePictures")  # of the board and the garden, but they open windows
class Area:
    """A part of the sources with a bench of its own, made when its first function is tested. A new one is a row in AREAS, nothing else here.

    outfit(bench) makes what lies around the level; made: the bench's other parts; checks(lines) -> {way: reason} finds ways that can not happen; long: functions that may take
    many instructions; given: the outfit's widgets.case makes up the arguments; hidden: stand-ins hold the others, the function itself is the original's; few: fewer cases for
    slow functions; ends: their end parts are listed on their own in functions.csv; own(bench, address, *runs): is this difference in new memory none?;
    test: a way of testing of its own; longest: even more instructions; wide: so many ways that they get four times as long."""
    def __init__(self, prefixes, outfit, checks=None, long=(), given=True, hidden=True, few=None, ends=False, own=None, test=None, longest=(), wide=(), **made):
        self.prefixes, self.outfit, self.checks, self.long, self.given, self.hidden, self.few, self.ends, self.own, self.test, self.made, self.kept = tuple(prefixes), outfit, checks, long, given, hidden, few or {}, ends, own, test, made, None
        self.longest, self.wide = longest, wide
    def bench(self): self.kept = self.kept or Bench(area=self, **self.made); return self.kept
def worn(kind): return lambda bench: setattr(bench, "widgets", kind(bench))
AREAS = [
    Area([emufill.PREFIX], worn(emufill.Grounds), emufill.constants_checked),  # surfaces and small pictures, for what draws pixel by pixel
    Area([emublit.PREFIX], worn(emublit.Pictures), wide=emublit.MANY_WAYS),  # pictures in memory and on surfaces
    Area(["game/make_app_start", "game/make_app_main"], lambda b: b.dialogs.makes.beginnings(), long=("GameApp_Init", "GameApp_LoadingThread"), widgets=True, dialogs=True),  # the program's start
    Area(emusave.PREFIXES, lambda b: (emusave.outfit(b), emuplayers.prepare(b)), emusave.checks, emusave.LONG, given=False, few=emusave.FEW, ends=True, own=emuplayers.unfilled, desk=True),  # files, the cloud, the list of players
    Area(emudefinitions.PREFIXES, emudefinitions.prepare, long=emudefinitions.LONG, given=False),  # files, tables of fields and the resource manager
    Area(emugraphics.PREFIXES, worn(emugraphics.Drawing), emugraphics.checks, longest=emugraphics.LONG, wide=emugraphics.WIDE, few=emugraphics.FEW),  # pictures, canvases and fonts made by hand
    Area(emumisc.PREFIXES, worn(emumisc.Misc), emumisc.checks, long=("ImageLib_ReadGif",)),  # texts, files, an archive and the program of the framework
    Area([emucontainers.PREFIX], lambda b: None, test=emucontainers.test),  # strings, arrays, lists and maps of their own
]
def area_of(source): return next((a for a in AREAS if source.startswith(a.prefixes)), None)
CROWD = DESK = WIDGETS = DIALOGS = SOUNDS = None
def dialogs():
    """The game's own dialogs, for its files about them."""
    global DIALOGS
    DIALOGS = DIALOGS or Bench(widgets=True, dialogs=True); return DIALOGS
def desk():
    """The level with stand-ins for what lies outside of it, for the files about the program, its screens, players and texts."""
    global DESK
    DESK = DESK or Bench(desk=True); return DESK
def sounds():
    """The level with managers of sounds and music."""
    global SOUNDS
    SOUNDS = SOUNDS or Bench(sounds=True); return SOUNDS
def widgets():
    """Windows of the framework with their widgets, for its own files."""
    global WIDGETS
    WIDGETS = WIDGETS or Bench(widgets=True); return WIDGETS
def crowd():
    """The level with many zombies, made when the first function about them is tested."""
    global CROWD
    CROWD = CROWD or Bench(crowd=True); return CROWD
PARTICLES = None
def particles():
    """The level with particle systems and trails at work."""
    global PARTICLES
    PARTICLES = PARTICLES or Bench(particles=True); return PARTICLES
def zombie_case(b, pokes, mine, reals, exact, rng, pictures=(), parts=()):
    """Values a zombie's own fields really take, another moment of its animation and other random numbers."""
    m = b.m; at = next((x for x in mine if x in b.places["Zombie*"]), 0); f32 = lambda v: struct.unpack("<I", struct.pack("<f", v))[0]
    if at and rng.random() < .6:
        for _ in range(rng.choice((1, 1, 2, 3))):
            field = rng.choice((0x28, 0x28, 0x28, 0x28, 0x64, 0x68, 0x84, 0x2C, 0xC8, 0x6C, 0x60, 0xAC, 0xB4, 0xB0, 0x48, 0x74, 0x12C, 0x1C, 0xC0, 0x11C, 0x118, 0x38))
            if field == 0x11C: pokes[at + field, 4] = f32(rng.choice((.5, .75, 1.0, 1.5)))
            elif field == 0x118:
                if rng.random() < .3: pokes[at + field, 4] = 0  # no animation
            elif field in (0x84, 0x2C):
                v = rng.uniform(-60, 130) if field == 0x84 else rng.uniform(-250, 950); pokes[at + field, 4] = f32(v)
                if field == 0x2C: pokes[at + 8, 4] = int(v) & 0xFFFFFFFF
            else: pokes[at + field, 4] = rng.choice({0x28: range(96), 0x64: range(11), 0x68: (0, 1, 2, 5, 19, 20, 21, 40, 100, 200, 400), 0xC8: (0, 1, 20, 60, 100, 180, 270, 500, 1800, 3000), 0x6C: (0, 1, -2, -3, -4), 0x60: range(64), 0x48: range(-1, 12), 0x74: range(4), 0xC0: (19, 20, 69, 168, 169, 269, 270), 0x38: (23, 41, 47, 83), 0x12C: range(3), 0x1C: range(6)}.get(field, (0, 0, 1, 2, 300))) & 0xFFFFFFFF
    if at and rng.random() < .3: pokes[at + rng.choice((0xBA, 0xBA, 0xBB, 0xBC, 0xBD, 0xBE, 0x51)), 1] = rng.randrange(2)
    if at and rng.random() < .5:
        body = m.u32(m.u32(m.u32(m.app + 0x940) + 8)) + 0xA0 * (m.u32(at + 0x118) & 0xFFFF); v = rng.choice([x for x in reals if 0 < x < 1] or [.5]) if rng.random() < .7 else rng.random()
        pokes[body + 4, 4] = f32(min(1, v + .004)); pokes[body + 0x94, 4] = f32(max(0, v - .004))
    if rng.random() < .3: pokes[m.board + 0x5568, 4] = pokes[m.user + 0x50, 4] = rng.choice((1, 2, 3, 4, 5, 6, 9, 10, 14, 15, 19, 24, 25, 34, 35, 44, 45, 49, 50, 51, rng.randrange(1, 52))); pokes[m.user + 0x58, 4] = rng.choice((0, 0, 1)); pokes[m.board + 0x5594, 4] = rng.choice((0, 30)); pokes[m.board + 0x558C, 4] = 0
    if rng.random() < .1: pokes[m.board + rng.choice((0x5779, 0x577B, 0x577C, 0x577D, 0x577E)), 1] = 1
    if at and rng.random() < .15:  # one of its animations is over, or gone
        i = m.u32(at + rng.choice((0x118, 0x118, 0x144, 0x148, 0x140, 0x154))); a = m.u32(m.u32(m.u32(m.app + 0x940) + 8)) + 0xA0 * (i & 0xFFFF)
        if i: pokes[(a + 0x9C, 4) if rng.random() < .2 else (a + 0x5C, 4)] = rng.choice((0, 1, 1, 1))
    if at and rng.random() < .3:  # another one of its group
        group = [x for x in (m.u32(at + n) for n in (0xF0, 0xF4, 0xF8, 0xFC, 0x100)) if x]
        if group: pokes[m.u32(m.board + 0xA8) + 0x168 * (rng.choice(group) & 0xFFFF) + rng.choice((0xB0, 0xB4, 0x50, 0xAC, 0xEC, 0xB8)), 4] = rng.choice((0, 1, 0x100)); pokes[m.u32(m.board + 0xA8) + 0x168 * (rng.choice(group) & 0xFFFF) + 0x28, 4] = rng.choice([x for x in exact if 0 <= x < 96] or [0])
    small = [x for x in exact if 0 <= x < 2000] or [0]
    if at and m.u32(at + 0x24) == 25 and rng.random() < .8:  # the boss: its ball, rows, times, stages, the three on ropes
        pool = m.u32(m.u32(m.app + 0x940) + 8); live = [i for i in range(m.u32(pool + 4)) if m.u32(m.u32(pool) + 0xA0 * i + 0x9C) >> 16]
        if rng.random() < .6: i = rng.choice(live[-20:]); pokes[at + 0x140, 4] = m.u32(m.u32(pool) + 0xA0 * i + 0x9C); pokes[m.u32(pool) + 0xA0 * i + 0x10, 4] = rng.choice((0, 3)); pokes[m.u32(pool) + 0xA0 * i + 0x5C, 4] = rng.randrange(2); pokes[m.u32(pool) + 0xA0 * i + 0x2C, 4] = f32(rng.uniform(-200, 800))
        pokes[at + 0x14C, 4] = rng.randrange(5); pokes[at + 0x130, 4] = rng.randrange(5); pokes[at + 0x80, 4] = rng.randrange(3); pokes[at + 0x150, 1] = rng.randrange(2); pokes[at + 0x12C, 4] = rng.randrange(4)
        for field in (0x114, 0x134, 0x138, 0x13C):
            if rng.random() < .6: pokes[at + field, 4] = rng.choice((0, 0, 1, 2, 500))
        for field in (0xF4, 0xF8, 0xFC):
            if rng.random() < .4: o = rng.choice(b.places["Zombie*"]); pokes[at + field, 4] = m.u32(o + 0x164); pokes[o + 0xB0, 4] = rng.choice((0, 5)); pokes[o + 0x28, 4] = rng.choice((8, 6, 7))
        if rng.random() < .4: pokes[at + 0x28, 4] = rng.randrange(77, 93)
        if rng.random() < .4: pokes[at + 0x68, 4] = 0
        if rng.random() < .3: pokes[at + 0x60, 4] = rng.choice((100, 3499, 3500, 7999, 8000, 12499, 12500, 20000))
        if rng.random() < .4: p = rng.choice(b.places["Plant*"]); pokes[p + 0x28, 4] = rng.randrange(9); pokes[p + 0x1C, 4] = rng.randrange(5)
        if rng.random() < .3: o = rng.choice(b.places["Mower*"]); pokes[o + 8, 4] = f32(rng.uniform(-50, 800)); pokes[o + 0x14, 4] = rng.randrange(5)
        if rng.random() < .1: pokes[m.u32(m.app + 0x95C) + 8, 4] = rng.choice((-1 & 0xFFFFFFFF, 3))
        if rng.random() < .15: pokes[m.app + 0x91C, 4] = 2
    for place in mine:  # what a player chose for a face: nine colours, nine parts
        if place in b.places["int*"]: pokes.update({(place + 4 * i, 4): rng.choice((-1, 0, 1, 5, 9, 13)) & 0xFFFFFFFF for i in range(18)}); pokes[at + 0x148, 4] = next(m.u32(z + 0x148) for z in b.places["Zombie*"] if m.u32(z + 0x24) == 1)
    for place in mine:  # where its parts are, as Zombie_PlaceEffects says it, cut off somewhere or not
        if place in b.places["BodyPlace*"]: pokes.update({(place + 4 * i, 4): v for i, v in enumerate((3, 9, -4 & 0xFFFFFFFF, f32(rng.choice((0, -20, 12.5))), f32(rng.uniform(-100, 800)), f32(rng.uniform(0, 500)), f32(rng.choice((-200, -200, -100, 10, 60)))))})
    if at and rng.random() < .5: pokes[at + rng.choice((0x68, 0x68, 0x114)), 4] = rng.choice(small)  # times and states this very function asks for
    if at and rng.random() < .4: pokes[at + 0x28, 4] = rng.choice(small)
    if at and rng.random() < .3: field = rng.choice((0x84, 0x2C, 0x34)); v = rng.choice(reals or [0.0]) + rng.choice((-8, -.01, 0, .01, 8)); pokes[at + field, 4] = f32(v); pokes.update({(at + 8, 4): int(v) & 0xFFFFFFFF} if field == 0x2C and abs(v) < 2000 else {})
    if at and rng.random() < .15: pokes[at + 0x154, 4] = i = rng.choice([m.u32(x + 0x9C) for x in b.places["Animation*"]] + [0x1FFFF]); pokes.update({(m.u32(m.u32(m.u32(m.app + 0x940) + 8)) + 0xA0 * (i & 0xFFFF) + 0x5C, 4): rng.randrange(2)} if i != 0x1FFFF else {})  # pressed flat by a mower
    if at and parts and rng.random() < .4:  # its body or what hangs on it plays a part this function asks for
        body = m.u32(m.u32(m.u32(m.app + 0x940) + 8)) + 0xA0 * (m.u32(at + rng.choice((0x118, 0x118, 0x144))) & 0xFFFF); part = rng.choice(parts); key = m.u32(body + 0xC), part
        if key not in b.parts: m.call(0x47B250, b.scratch + 0x80, b.scratch + 0x84, eax=body, edx=part); b.parts[key] = m.u32(b.scratch + 0x80), m.u32(b.scratch + 0x84); b.restore()
        pokes[body + 0x18, 4], pokes[body + 0x1C, 4] = b.parts[key]
    if at and rng.random() < .1: row = m.u32(at + 0x1C); x = rng.randrange(-60, 20); pokes.update({(at + 8, 4): x & 0xFFFFFFFF, (at + 0x2C, 4): f32(x), (m.app + 0x918, 4): rng.randrange(61, 71)}); [pokes.update({(g + 8, 4): 12, (g + 0xC, 4): rng.choice((0, 0, 0, 29)), (g + 0x10, 4): 0, (g + 0x14, 4): (row + i) % 5, (g + 0x4C, 4): rng.choice((0, 1, 4, 24, 25, 26, 40))}) for i, g in enumerate(b.places["GridItem*"])]  # right before a brain
    if at and rng.random() < .3:  # what it wears and holds, close to the next stage or whole
        item, full, left_ = rng.choice(((0xC4, 0xD4, 0xD0), (0xD8, 0xE0, 0xDC))); whole = rng.choice((100, 370, 1100)); pokes[at + item, 4] = rng.choice((1, 2, 3) if item == 0xD8 else (1, 2, 3, 4, 7, 8, 9)); pokes[at + full, 4] = whole
        pokes[at + left_, 4] = max(0, rng.choice((whole // 3, whole * 2 // 3, whole, 20)) + rng.randrange(-2, 25))
    if at and rng.random() < .3: whole = rng.choice((270, 500, 1350, 3000)); pokes[at + 0xCC, 4] = whole; pokes[at + 0xC8, 4] = max(0, rng.choice((whole // 3, whole * 2 // 3, whole)) + rng.randrange(-2, 25))
    if at and pictures and m.u32(at + 0x24) == 22 and rng.random() < .5:  # what its arm shows
        data = m.u32(m.u32(m.u32(m.u32(m.app + 0x940) + 8)) + 0xA0 * (m.u32(at + 0x118) & 0xFFFF) + 0xC); v = m.u32(rng.choice(pictures))
        for t in (m.u32(data) + 0xC * n for n in range(m.u32(data + 4))):
            if m.read(m.u32(t), 21) == b"Zombie_catapult_pole\0": pokes.update({(m.u32(t + 4) + 0x2C * n + 0x20, 4): v for n in range(m.u32(t + 8))})
    if at and rng.random() < .1: few = rng.randrange(1, 10); pokes.update({(o + 0xEC, 1): 1 for i, o in enumerate(b.places["Zombie*"]) if o != at and i > few})  # not many left
    if rng.random() < .1: pokes.update({(m.u32(0x731C90) + 4 + 0x34 * n, 4): f32(rng.choice((0, 10))) for n in range(0x70)})  # sounds that vary
    if at and pictures and rng.random() < .15: body = m.u32(m.u32(m.u32(m.app + 0x940) + 8)) + 0xA0 * (m.u32(at + 0x118) & 0xFFFF); v = m.u32(rng.choice(pictures)); pokes.update({(m.u32(body + 0x58) + 0x60 * n + 0x44, 4): v for n in range(m.u32(m.u32(body + 0xC) + 4))})  # its parts show a picture this function asks for
    if at and m.u32(at + 0x24) in (1, 23, 27) and rng.random() < .3: pokes[at + 0x24, 4] = {1: 33, 23: 32, 27: 31}[m.u32(at + 0x24)]  # the kinds that are not in the level
    if rng.random() < .05: pokes[m.board + 0x5564, 4] = rng.randrange(10)
    if at and rng.random() < .1: pokes[at + 0x110, 4] = m.u32(rng.choice(b.places["Attachment*"]) + 0x308)
    if at and rng.random() < .07:  # food in the fish tank, and it is hungry
        pokes.update({(m.board + 0x5624, 1): 0, (m.board + 0x561C, 4): 0, (m.board + 0x5618, 4): 0xFFFFFFFF, (at + 0xC8, 4): rng.choice((5, 50, 150, 151)), (at + 0x28, 4): 64, (at + 0x60, 4): 100 * rng.randrange(2), (at + 0x64, 4): 10})
        for g in b.places["GridItem*"]: pokes.update({(g + 8, 4): rng.choice((6, 6, 5)), (g + 0x18, 4): rng.choice((0, 14, 15, 40)), (g + 0x24, 4): f32(rng.uniform(0, 700)), (g + 0x28, 4): f32(rng.uniform(80, 500))})
    if at and rng.random() < .1: pokes[at + 0xBF, 1] = 1; pokes[at + 0xC0, 4] = max(0, rng.choice(small) - rng.randrange(2))  # has bitten garlic
    if rng.random() < .1: pokes[m.app + 0x918, 4] = rng.choice([x for x in small if x < 72])
    if rng.random() < .02: pokes[m.board + 0xB8, 4] = m.u32(m.board + 0xB0) - 1  # no room for more enemies
    if at and rng.random() < .06:  # the last enemy of a level or of a round
        level = rng.choice((4, 9, 14, 19, 24, 29, 34, 39, 44, 49, 50)); pokes.update({(o + 0xEC, 1): 1 for o in b.places["Zombie*"] if o != at}); pokes.update({(m.board + 0x5624, 1): 0, (m.board + 0x5614, 1): 0, (m.board + 0x561C, 4): 0, (m.board + 0x5618, 4): 0xFFFFFFFF, (m.board + 0x5594, 4): m.u32(m.board + 0x557C), (at + 0x70, 1): 0, (at + 0xEC, 1): 0,
            (m.app + 0x918, 4): rng.choice((0, 0, 31, 31, 2)), (m.board + 0x5568, 4): level, (m.user + 0x50, 4): level, (m.u32(m.board + 0x178) + 0x6C, 4): rng.randrange(5)})
    giant = at and m.u32(at + 0x24) == 23
    if giant and rng.random() < .3: x = rng.randrange(180, 640); pokes[at + 8, 4] = x; pokes[at + 0x2C, 4] = f32(x)
    if giant and rng.random() < .3: p = rng.choice(b.places["Plant*"]); pokes.update({(at + 0x28, 4): 70, (p + 0x24, 4): 46, (p + 0x40, 4): rng.randrange(1, 25), (p + 0x1C, 4): m.u32(at + 0x1C), (p + 8, 4): max(0, pokes.get((at + 8, 4), m.u32(at + 8)) - rng.randrange(80))})
    if at and rng.random() < (.25 if giant else .07):  # a vase on its square
        x = rng.randrange(60, 600); row = pokes.get((at + 0x1C, 4), m.u32(at + 0x1C)); pokes.update({(at + 8, 4): x, (at + 0x2C, 4): f32(x), (m.app + 0x918, 4): rng.choice((0, *range(51, 61)))}); pokes[m.user + 0x50, 4] = 35
        for i, g in enumerate(b.places["GridItem*"]): pokes.update({(g + 8, 4): 7, (g + 0x10, 4): max(0, x - 40) // 80 + i % 2, (g + 0x14, 4): row, (g + 0xC, 4): 3})
    pokes[b.scratch + 0xF0, 4] = rng.randrange(2)  # with emitters
    if rng.random() < .05: systems = m.u32(m.u32(m.app + 0x940)); pokes[systems + 0x10, 4] = m.u32(systems + 8) - rng.randrange(3)  # no room for more particles
    if at and m.u32(at + 0x24) == 13 and rng.random() < .3: pokes[at + 0xF0, 4] = pokes[at + 0xF4, 4] = 0
    elif at and m.u32(at + 0x24) == 13 and rng.random() < .4:  # the first of its own team
        pokes[at + 0xF0, 4] = 0
        for i, o in enumerate(rng.sample([o for o in b.places["Zombie*"] if o != at], 3)): pokes[at + 0xF4 + 4 * i, 4] = m.u32(o + 0x164); pokes[o + 0xF0, 4] = m.u32(at + 0x164)
        if rng.random() < .5: pokes[at + 0x28, 4] = rng.choice((17, 18, 19)); pokes[at + 0x68, 4] = rng.randrange(2)
    elif at and m.u32(at + 0x24) == 13:  # in the sled of another one, as its first to third
        if rng.random() < .5: o = rng.choice(b.places["Zombie*"]); pokes[at + 0xF0, 4] = m.u32(o + 0x164); pokes[o + 0xF4 + 4 * rng.randrange(3), 4] = m.u32(at + 0x164)
        if rng.random() < .5: pokes[at + 0x28, 4] = rng.choice((17, 18, 18, 19))
    if rng.random() < .3: pokes[m.app + 0x958, 4] = rng.randrange(4000)  # the counter all dancers follow
    if at and rng.random() < .5:  # a plant right before it, on the square it is after, or the one it holds; or a zombie it carries
        p = next((q for q in mine if q in b.places["Plant*"]), 0) or rng.choice(b.places["Plant*"]); row = m.u32(p + 0x1C); x = pokes.get((at + 8, 4), m.u32(at + 8)); plain = {(at + 0x80, 4): m.u32(p + 0x28), (at + 0x1C, 4): row, (at + 0x128, 4): m.u32(p + 0x148)}; pokes.update(plain)
        if rng.random() < .5: pokes[p + 8, 4] = (x + rng.randrange(-60, 100)) & 0xFFFFFFFF
        if rng.random() < .5: pokes[p + 0x24, 4] = rng.choice([x for x in small if x < 49] + [23, 46, 1, 43])
        if rng.random() < .3: pokes[p + 0x3C, 4] = rng.choice((5, 6, 7, 34))
        if rng.random() < .1: pokes[at + 0x7C, 4] = m.u32(p + 0x28)  # it stands on a ladder there
        if rng.random() < .06: pokes[p + 0x24, 4] = rng.choice((14, 15)); pokes[p + 0x143, 1] = rng.randrange(2)
        if rng.random() < .06: pokes[p + 0x24, 4] = rng.choice((21, 46)); q = rng.choice([q for q in b.places["Plant*"] if q != p]); pokes.update({(q + 0x24, 4): 33, (q + 0x1C, 4): row, (q + 0x28, 4): m.u32(p + 0x28), (q + 0x141, 1): 0, (q + 0x142, 1): 0, (q + 0x134, 4): 0})  # in a pot
        if rng.random() < .1: pokes.update({(m.app + 0x918, 4): 0, (m.user + 0x58, 4): 0, (p + 0x24, 4): 0, (p + 0x28, 4): rng.randrange(3, 9), (p + 0x40, 4): rng.randrange(1, 6), (m.user + 0xD4, 4): rng.choice((3, 14, 15)), (m.board + 0x55F9, 1): rng.randrange(2)})  # the last bite in the first adventure
        if rng.random() < .3: pokes.update(rng.choice(({(p + 0x134, 4): rng.randrange(3)}, {(p + 0x141, 1): 1}, {(p + 0x142, 1): 1}, {(p + 0x143, 1): 1}, {(p + 0x143, 1): 0})))
        if rng.random() < .2: pokes[p + 0x40, 4] = rng.choice((1, 4, 100, 300, 1333, 2666, 4000, 8000)); pokes[p + 0x3C, 4] = rng.randrange(20)
        if rng.random() < .3: o = rng.choice(b.places["Zombie*"]); pokes[at + 0xF0, 4] = m.u32(o + 0x164); pokes[p + 0x12C, 4] = m.u32(at + 0x164)
    if rng.random() < .05: pokes[m.app + 0x918, 4] = 33; pokes[m.board + 0x559C, 4] = rng.choice((0, 15, 16, 17))
    if rng.random() < .05: pokes[m.app + 0x9E5, 1] = 1  # no sound
    if rng.random() < .15: pokes[m.app + 0x918, 4] = rng.choice((0, 1, 6, 17, 22, 23, 25, 26, 27, 35, 38, 40, 51, 60, 61, 70))
    if rng.random() < .15: v = rng.choice((1, 3, 4)); pokes.update({(m.board + 0x180 + 4 * n, 4): v for n in range(54)})  # the whole lawn grass, water or raised
    if rng.random() < .6:
        i = m.u32(0x7E2E00 + 0x9C0); pokes.update({(0x7E2E00 + 4 * n, 4): rng.getrandbits(32) for n in range(i, min(i + 6, 624))})
NOW = 0x01D00000 * 2 ** 32 // 10 ** 7 - 11644473600  # the clock of the emulator, in seconds since 1970
def garden_case(b, pokes, mine, rng):
    """Potted plants with the kinds, ages and times that make a difference, plants on the board that stand for them, the tree's height."""
    m = b.m; pots = [m.user + 0x388 + 0x58 * i for i in range(4)]
    if rng.random() < .6: pokes[m.user + 0x37C, 4] = 4
    for p in mine:
        if p in b.places["Plant*"]: pokes[p + 0x13C, 4] = rng.randrange(4)
        if p in b.places["Plant*"] and rng.random() < .5: pokes[p + 0x24, 4] = rng.choice((0, 1, 4, 5, 7, 8, 9, 10, 12, 13, 14, 15, 16, 18, 19, 24, 28, 31, 38, 40, 42, 43, 52))
    for p in b.places["Plant*"]:
        if rng.random() < .2: pokes[p + 0x8C, 4] = m.u32(rng.choice(b.places["Particles*"]) + 0x28)
    for p in pots:
        for at, values in ((0, (0, 1, 8, 9, 10, 12, 13, 14, 15, 16, 19, 24, 31, 38, 42, 43)), (4, (0, 0, 1, 2, 3)), (0x24, (0, 1, 2, 3, 3, 3)), (0x28, range(5)), (0x2C, (3, 4)), (0x30, (0, 3, 4))):
            if rng.random() < .4: pokes[p + at, 4] = rng.choice(values)
        for at in (0x18, 0x38, 0x40, 0x48):
            if rng.random() < .7: t = max(0, NOW - rng.choice((-5, 0, 2, 10, 15, 16, 299, 300, 301, 1500, 3599, 3600, 40000, 90000, 400000, 32000000, NOW))); pokes[p + at, 4] = t; pokes[p + at + 4, 4] = 0
    for at in (0x340, 0x23C):
        if rng.random() < .3: pokes[m.user + at, 4] = NOW - rng.choice((0, 179, 180, 181, 3599, 3600, 5000))
    if rng.random() < .5: mode = rng.choice((43, 43, 50)); pokes[m.app + 0x918, 4] = mode; pokes[m.board + 0x5564, 4] = rng.choice((6, 7, 8)); pokes[m.user + 0x58 + 4 * mode, 4] = rng.choice((0, 1, 2, 4, 5, 6, 7, 11, 12, 49, 50, 51, 99, 100, 101, 499, 500, 999, 1000, 1001))
def mode_case(b, pokes, mine, exact, rng):
    """Other random numbers and modes; the things of the modes on squares with plants; states, times and messages the function asks for."""
    m = b.m; small = [x for x in exact if 0 <= x < 7000] or [0]; plants = b.places["Plant*"]; items = b.places["GridItem*"]; chance = lambda p: rng.random() < p
    if chance(.6): mode = rng.choice([x for x in small if x < 71] or [0]) if chance(.7) else rng.choice([0, 18, 19, 20, 23, 24, 26, 27, 30, 35, 47, 49, 50, 51, 60, 61, 70]); pokes[m.app + 0x918, 4] = mode
    if chance(.2): level = rng.choice((1, 5, 10, 15, 20, 25, 30, 35, 40, 45, 50, 51)); pokes[m.app + 0x918, 4] = 0; pokes[m.board + 0x5568, 4] = pokes[m.user + 0x50, 4] = level; pokes[m.user + 0x58, 4] = rng.choice((0, 0, 1))
    c = b.places["Challenge*"][0]
    if chance(.4): pokes[c + 0x54, 4] = rng.choice([x for x in small if x < 20] or [0])
    if chance(.4): pokes[c + 0x58, 4] = rng.choice(small) + rng.choice((0, 1))
    if chance(.3): pokes[m.board + 0x5604, 4] = rng.choice(small + [0xFFFFFFFF]); g = b.places["Message*"][0]; pokes[g + 0x290, 4] = rng.choice((0, 5, 0xFFFFFFFF)); pokes[g + 0x88, 4] = rng.choice((0, 0, 50, 100, 101, 102, 200))
    if chance(.3): pokes[m.board + 0x5578, 4] = rng.choice((0, 25, 49, 50, 100, 5000))
    if chance(.1): pokes[m.user + 0x1EC, 4] = 1; pokes[m.user + 0x50, 4] = 51
    if chance(.2): pokes.update({(m.board + 0x5624, 1): 0, (m.board + 0x561C, 4): 0, (m.board + 0x5618, 4): 0xFFFFFFFF})  # the level goes on
    if chance(.3): pokes[c + 0x6C, 4] = rng.choice((0, 0, 1, 2, 5, 8, 9, 10, 11, 14, 30))
    if chance(.2): pokes[m.board + 0x5594, 4] = m.u32(m.board + 0x557C) - rng.choice((0, 0, 1, 2)) & 0xFFFFFFFF; pokes[m.board + 0x55B4, 4] = rng.choice([x for x in small if x < 6000] + [0, 1, 2]) + rng.choice((0, 1))
    if chance(.2): pokes[m.board + 0x5578, 4] = rng.choice(small) + rng.choice((-1, 0, 1)) & 0xFFFFFFFF
    if chance(.3):  # a few kinds in all packets
        bank = b.places["Bank*"][0]; n = rng.choice((3, 6, 9, 10)); few = [rng.choice([x for x in small if x < 80] + [0xFFFFFFFF]) for _ in range(rng.choice((1, 2, 3)))]; pokes[bank + 0x24, 4] = n; pokes[bank + 0x64, 4] = rng.choice((0, 0, 5))
        for i in range(n): pokes[bank + 0x28 + 0x50 * i + 0x34, 4] = rng.choice(few)
    first = next((x for x in mine if x in items), 0)
    if first or chance(.4):
        p = rng.choice(plants); at = first or rng.choice(items); types = [x for x in small if x < 14] or [0]
        pokes.update({(at + 0x10, 4): m.u32(p + 0x28), (at + 0x14, 4): m.u32(p + 0x1C)})
        if chance(.6): pokes[at + 8, 4] = rng.choice(types)
        if chance(.6): pokes[at + 12, 4] = rng.choice(types)
        if chance(.4): pokes[at + 0x18, 4] = rng.choice((0, 0, 1, 2) + tuple(small))
        for i in items:  # the others beside it
            if i != at and chance(.3): q = rng.choice(plants); pokes.update({(i + 8, 4): pokes.get((at + 8, 4), m.u32(at + 8)), (i + 12, 4): rng.choice(types), (i + 0x10, 4): m.u32(p + 0x28) + rng.randrange(-1, 2) & 0xFFFFFFFF, (i + 0x14, 4): m.u32(p + 0x1C)})
            elif i != at and chance(.3): q = rng.choice(plants); pokes.update({(i + 8, 4): rng.choice(types), (i + 0x10, 4): m.u32(q + 0x28), (i + 0x14, 4): m.u32(q + 0x1C)})
    if chance(.2):  # a zombie at the left edge and a brain in its row
        z = next((x for x in mine if x in b.places["Zombie*"]), 0) or rng.choice(b.places["Zombie*"]); x = rng.randrange(-60, 60); i = rng.choice(items)
        pokes.update({(z + 8, 4): x & 0xFFFFFFFF, (z + 0x2C, 4): struct.unpack("<I", struct.pack("<f", x))[0], (i + 8, 4): 12, (i + 0x10, 4): 0, (i + 0x14, 4): m.u32(z + 0x1C), (i + 0x18, 4): rng.choice((0, 1, 2, 30))})
    for at in mine:
        if at in b.places["Hit*"]: pokes[at + 4, 4] = rng.choice([x for x in small if x < 22] + [0, 1, 3]); pokes[at, 4] = rng.choice(items)
        if at in b.places["Packet*"] and chance(.6): pokes[at + 0x34, 4] = rng.choice([x for x in small if x < 80] or [0])
    if chance(.3): h = b.places["Hand*"][0]; pokes[h + 0x30, 4] = rng.choice([x for x in small if x < 18] or [0]); pokes[h + 0x28, 4] = rng.choice([x for x in small if x < 75] or [0])
    if rng.random() < .5: i = m.u32(0x7E2E00 + 0x9C0); pokes.update({(0x7E2E00 + 4 * n, 4): rng.getrandbits(32) for n in range(i, min(i + 6, 624))})
    if rng.random() < .1: pokes[m.app + 0x918, 4] = 33; pokes[m.board + 0x559C, 4] = rng.choice((0, 15, 16, 17))
SHOOTERS = (0, 5, 7, 8, 10, 13, 18, 24, 26, 28, 29, 32, 34, 39, 40, 42, 43, 44, 52)  # plants that shoot; for the others the kind of the shot would be whatever lies on the original's stack
def board_case(b, pokes, exact, rng):
    """The pointer over the window, something in the hand, the modes, levels and lessons the board asks for."""
    m = b.m; hand = m.u32(m.board + 0x150); keys = m.u32(m.app + 0x320); small = [x for x in exact if 0 <= x < 80] or [0]
    if rng.random() < .9: pokes[keys + 0x104, 1] = 1
    if rng.random() < .6: pokes[keys + 0x108, 4] = rng.randrange(0, 800); pokes[keys + 0x10C, 4] = rng.randrange(0, 600)
    if rng.random() < .5: pokes[m.app + 0x91C, 4] = 3
    if rng.random() < .3: pokes[m.app + 0x918, 4] = rng.choice((0, 0, rng.choice(small), rng.randrange(72)))
    if rng.random() < .3: pokes[m.board + 0x5568, 4] = pokes[m.user + 0x50, 4] = rng.choice((rng.choice(small), rng.randrange(1, 51)))
    if rng.random() < .3: pokes[hand + 0x30, 4] = rng.randrange(19)
    if rng.random() < .2: pokes[hand + 0x28, 4] = rng.randrange(49)
    if rng.random() < .1: pokes[m.board + 0x5564, 4] = rng.randrange(10)
    if rng.random() < .3: p = rng.choice(b.places["Plant*"]); pokes[p + 0x24, 4] = rng.choice([x for x in small if x < 49] + [16, 30, 33, 35, 43]); pokes[p + 0x28, 4] = rng.randrange(9); pokes[p + 0x1C, 4] = rng.randrange(5)
    if rng.random() < .15: pokes[m.board + rng.choice((0xA8, 0xC4, 0xE0, 0xFC, 0x118, 0x134)) + 4, 4] = 0  # a list without anything in it
    if rng.random() < .3: pokes[m.user + 0x58, 4] = rng.randrange(3)
    if rng.random() < .3: pokes[m.user + 0x1EC + 4 * rng.randrange(30), 4] = rng.choice((0, 1, 1000, 1001))
    if rng.random() < .3: pokes[m.board + 0x559C, 4] = rng.choice((rng.choice(small), rng.randrange(31)))
    now = lambda at: pokes.get((at, 4), m.u32(at))
    if now(m.board + 0x5564) == 3 and now(m.app + 0x918) == 0 and not 31 <= now(m.board + 0x5568) <= 40:  # fog in a level without it: the original takes its first column from whatever lies on the stack
        if rng.random() < .5: pokes[m.board + 0x5564, 4] = rng.choice((0, 1, 2, 4, 5))
        else: pokes[m.board + 0x5568, 4] = pokes[m.user + 0x50, 4] = rng.randrange(31, 41)
def thing_case(b, pokes, mine, reals, exact, rng):
    """Coins, packets, mowers and things on the lawn in states they really have, and the counters and lists of the board."""
    m = b.m; f32 = lambda v: struct.unpack("<I", struct.pack("<f", v))[0]; small = [x for x in exact if 0 <= x < 80] or [0]; some = lambda *usual: rng.choice((rng.choice(small), rng.choice(usual))); now = lambda at: pokes.get((at, 4), m.u32(at))
    def one(kind): return next((x for x in mine if x in b.places[kind]), 0) or rng.choice(b.places[kind])
    def set_(at, values, chance=.3):
        for field, v in values.items():
            if rng.random() < chance: v = v(); pokes[at + field, 4] = f32(v) if isinstance(v, float) else v & 0xFFFFFFFF
    for head in (0xA8, 0xC4, 0xE0, 0xFC, 0x118, 0x134):  # the next free place of a list is a place of it
        if now(m.board + head + 12) > 1024: del pokes[m.board + head + 12, 4]
    if rng.random() < .3: pokes[0x38, 1] = rng.randrange(2)  # with a graphics card or without
    if rng.random() < .6:
        coins = b.places["Coin*"] if rng.random() < .15 else [one("Coin*")]; look = rng.randrange(1, 25)
        for c in coins:
            set_(c, {0x58: lambda: some(look, look, *range(1, 25)), 0x5C: lambda: rng.randrange(7), 0x64: lambda: rng.uniform(0, 60), 0x54: lambda: rng.choice((0, 1, rng.randrange(400), rng.randrange(2000))), 0x4C: lambda: rng.choice((0, 1, 9, 50, rng.randrange(1000))),
                0x24: lambda: rng.uniform(-20, 780), 0x28: lambda: rng.uniform(-60, 560), 0x48: lambda: rng.randrange(60, 560), 0x30: lambda: rng.uniform(-6, 6), 0x34: lambda: rng.uniform(0, 1.2), 0x3C: lambda: rng.choice((0, 1, 15)), 0x68: lambda: rng.randrange(49)})
            if rng.random() < .4: pokes[c + 0x60, 4] = rng.choice((0, 0x71FF03FF, 0x12340000, *[m.u32(x + 0x308) for x in b.places["Attachment*"]]))
            if rng.random() < .3: pokes[c + 0x50, 1] = rng.randrange(2)
            if rng.random() < .2: pokes[c + 0xCA, 1] = rng.randrange(2)
    if rng.random() < .5:
        for p in b.places["Packet*"] if rng.random() < .2 else [one("Packet*")]:
            set_(p, {0x24: lambda: rng.choice((0, 1, 749, 750, 751)), 0x28: lambda: rng.choice((0, 750, 3000, 5000)), 0x34: lambda: some(-1, 48, *range(49)), 0x38: lambda: rng.randrange(-1, 48), 0x3C: lambda: rng.choice((0, 1, 200)), 0x30: lambda: rng.choice((0, 1, 60, 500))})
            if rng.random() < .3: pokes[p + 0x48, 1] = rng.randrange(2); pokes[p + 0x49, 1] = rng.randrange(2)
    if rng.random() < .4:
        g = one("GridItem*"); set_(g, {8: lambda: some(*range(1, 13)), 0xC: lambda: rng.randrange(7), 0x10: lambda: rng.randrange(9), 0x14: lambda: rng.randrange(6), 0x18: lambda: rng.choice((0, 1, 50, 100, rng.randrange(3000))), 0x24: lambda: rng.uniform(-20, 800), 0x28: lambda: rng.uniform(40, 560), 0x4C: lambda: rng.randrange(60)})
    if rng.random() < .3:
        o = one("Mower*"); row = rng.randrange(6); x = rng.randrange(-160, 850); set_(o, {0x2C: lambda: rng.randrange(4), 0x34: lambda: rng.randrange(4), 0x3C: lambda: rng.randrange(4), 0x14: lambda: row, 8: lambda: float(x), 0x20: lambda: rng.choice((0, 1, 20)), 0x24: lambda: rng.choice((0, 1, 50, 100)), 0x38: lambda: rng.uniform(-60, 20)}, .5)
        z = rng.choice(b.places["Zombie*"]); set_(z, {0x1C: lambda: row, 8: lambda: x + rng.randrange(-40, 90), 0x2C: lambda: float(x + rng.randrange(-40, 90))}, .7)
    if rng.random() < .5:  # one kind of zombie, some of them doing something
        for z in rng.sample(b.places["Zombie*"], rng.choice((1, 1, 3))): set_(z, {0x24: lambda: some(*range(33)) % 34, 0x28: lambda: some(0, 1, 2, 3, 15, 16, 17, 20, 32), 0x1C: lambda: rng.randrange(6), 8: lambda: rng.randrange(-60, 850), 12: lambda: rng.randrange(40, 560), 0x6C: lambda: rng.choice((-1, 0, 5)), 0xB8: lambda: 0}, .2)
    board = {0x5550: (0, 1, 2), 0x5554: (0, 1, 50), 0x5578: (0, 49, 50, 8000, 9990), 0x557C: (0, 1, 10, 20), 0x5580: (0, 1, 99, 100, 5000), 0x558C: (0, 1, 2), 0x5590: (0, 1, 5, 15), 0x5594: (0, 1, 9, 10, 20), 0x55A4: (-1, 0, 1), 0x55B4: (0, 1, 2, 5, 200, 201, 400), 0x55BC: (0, 1, 2, 725), 0x55B8: (601, 1000, 2500),
        0x5618: (0, 1, 2, 100, 400), 0x561C: (0, 1, 2, 400), 0x5620: (0, 1, 2), 0x5604: (-1, 0, *range(70)), 0x5760: (0, 1, 2), 0x576C: (0, 1, 2), 0x575C: (0, 1, 2), 0x5630: (0, 1, 2), 0x5558: (0, 1, 2), 0x5EC: (0, 1, 2000), 0x620: (0, 1, 3), 0x5788: (0, 1, 29, 30), 0x55A8: (0, 1, 100, 4000), 0x55B0: (0, 1, 1000), 0x55AC: (0, 1, 600)}
    if rng.random() < .6: set_(m.board, {at: (lambda v=v: some(*v)) for at, v in board.items()}, .12)
    if rng.random() < .3: pokes[m.board + rng.choice((0x17C, 0x5DC, 0x168, 0x5609, 0x5614, 0x5624, 0x5764, 0x5779, 0x577A, 0x577B, 0x577D, 0x577E, 0x577F, 0x5784, 0x5785, 0x5790, 0x5791)), 1] = rng.randrange(2)
    if rng.random() < .2: pokes[m.board + 0x5618, 4] = pokes[m.board + 0x561C, 4] = 0
    if rng.random() < .3: pokes[m.app + 0x868, 1] = rng.randrange(2)
    if rng.random() < .2: pokes[m.app + 0x91C, 4] = rng.randrange(1, 8)
    if rng.random() < .1: pokes[m.app + 0x918, 4] = rng.randrange(72)
    if rng.random() < .2: pokes[m.user + 0x54, 4] = rng.choice((0, 1, 99, 99989, 99999, 100000))
def plant_case(b, pokes, mine, reals, exact, rng, name, stack):
    """Kinds, states and times a plant really has, a zombie near it, shots near what they may hit, another moment of the animation, other random numbers."""
    m = b.m; f32 = lambda v: struct.unpack("<I", struct.pack("<f", v))[0]; animation = lambda i: m.u32(m.u32(m.u32(m.app + 0x940) + 8)) + 0xA0 * (i & 0xFFFF); small = [v for v in exact if 0 <= v < 100] or [0]
    at = next((x for x in mine if x in b.places["Plant*"]), 0); shot = next((x for x in mine if x in b.places["Projectile*"]), 0); near_ = shot or at
    if at and rng.random() < .5:
        for _ in range(rng.choice((1, 2, 3))):
            field = rng.choice((0x24, 0x24, 0x3C, 0x3C, 0x3C, 0x54, 0x40, 0x90, 0x58, 0x50, 0x4C, 0x130, 0x1C, 0x28, 0xB4)); usual = {0x24: range(53), 0x3C: range(50), 0x40: (1, 30, 60, 100, 150, 250, 300, 1000, 2000, 4000), 0x1C: range(6), 0x28: range(9)}.get(field, (0, 1, 2, 3, 5, 20, 25, 50, 100))
            pokes[at + field, 4] = rng.choice(small) if field in (0x24, 0x3C, 0x54, 0x90) and rng.random() < .6 else rng.choice(usual)
    if at and rng.random() < .5:
        body = animation(m.u32(at + rng.choice((0x94, 0x94, 0x94, 0x98)))); v = rng.choice([x for x in reals if 0 < x < 1] or [.5]) if rng.random() < .7 else rng.random()
        pokes[body + 4, 4] = f32(min(1, v + .004)); pokes[body + 0x94, 4] = f32(max(0, v - .004)); pokes[body + 0x5C, 4] = rng.choice((0, 1))
    if shot and rng.random() < .6:
        for _ in range(rng.choice((1, 2, 3))):
            field = rng.choice((0x5C, 0x5C, 0x58, 0x58, 0x60, 0x44, 0x38, 0x40, 0x88, 0x74, 0x1C, 0x3C, 0x48))
            pokes[shot + field, 4] = f32(rng.choice((-750, -100, -8, -1, 0, 1, 8, 30, 90)) * (.01 if field == 0x48 else 1)) if field in (0x44, 0x38, 0x40, 0x3C, 0x48) else rng.choice({0x5C: range(14), 0x58: range(10), 0x60: (0, 1, 19, 20, 21, 59, 60, 100), 0x88: [m.u32(z + 0x164) for z in b.places["Zombie*"]], 0x74: (1, 13, 127, 255), 0x1C: range(6)}[field])
        if rng.random() < .4:
            other = rng.choice(b.places["Plant*"] + b.places["Zombie*"]); x, y = m.u32(other + 8) + rng.randrange(-20, 60) & 0xFFFFFFFF, m.u32(other + 12) + rng.randrange(-20, 60) & 0xFFFFFFFF
            pokes[shot + 8, 4] = x; pokes[shot + 12, 4] = y; pokes[shot + 0x30, 4] = f32(x - (x >> 31 << 32)); pokes[shot + 0x34, 4] = f32(y - (y >> 31 << 32)); pokes[shot + 0x1C, 4] = m.u32(other + 0x1C)
    if near_ and rng.random() < .6:  # zombies in its row and near it
        for z in rng.sample(b.places["Zombie*"], rng.choice((1, 1, 2, 5, len(b.places["Zombie*"])))):
            row = (stack[1] if name == "Plant_FindTarget" else pokes.get((near_ + 0x1C, 4), m.u32(near_ + 0x1C))) + rng.choice((0, 0, 0, 1, -1)) & 0xFFFFFFFF; x = m.u32(near_ + 8) + rng.choice((rng.randrange(-60, 130), rng.randrange(-200, 700))) & 0xFFFFFFFF
            pokes[z + 0x1C, 4] = row; pokes[z + 8, 4] = x; pokes[z + 0x2C, 4] = f32(x - (x >> 31 << 32)); pokes[z + 12, 4] = m.u32(near_ + 12)
            if rng.random() < .3: pokes[z + 0x28, 4] = rng.choice(small + [0, 11, 12, 13, 15, 20, 32, 36, 37, 52, 53, 55, 58, 59, 73, 74])
            if rng.random() < .2: pokes[z + 0x24, 4] = rng.choice(small + [7, 12, 13, 18, 20, 23, 24, 25, 32]) % 34; pokes[z + 0xF4, 4] = rng.choice((0, m.u32(z + 0xF4), m.u32(z + 0x164)))
            if rng.random() < .1: pokes[z + rng.choice((0xBA, 0xBC, 0x51, 0xB8)), 1] = rng.randrange(2)
            if rng.random() < .1: pokes[z + 0xD8, 4] = rng.randrange(4); pokes[z + 0xC4, 4] = rng.randrange(5)
            if at and rng.random() < .2: pokes[z + 0x80, 4] = m.u32(at + 0x28)
            if at and rng.random() < .2: pokes[at + 0x12C, 4] = m.u32(z + 0x164)
    if at and rng.random() < .3:  # what it owns is gone, or another took its place
        for field in rng.sample((0x8C, 0x94, 0x98, 0x9C, 0xA0, 0xA4, 0xA8, 0xAC), 2):
            i = m.u32(rng.choice(b.places["Particles*"]) + 0x28) if field == 0x8C else m.u32(at + field) or rng.choice([m.u32(a + 0x9C) for a in b.places["Animation*"]]); pokes[at + field, 4] = rng.choice((i, i ^ 0x10000, i ^ 0x10000, i | 0xFFFF, 0))
        if rng.random() < .3: i = m.u32(rng.choice(b.places["Zombie*"]) + 0x164); pokes[at + 0x12C, 4] = rng.choice((i, i, i ^ 0x10000, i | 0xFFFF))
    if near_ and rng.random() < .4:  # others on the same square: carriers, covers, beans, anything
        square = [pokes.get((at + n, 4), m.u32(at + n)) for n in (0x1C, 0x28)] if at else [m.u32(shot + 0x1C), max(0, m.u32(shot + 8) - 40) // 80 % 9]
        for p in rng.sample([p for p in b.places["Plant*"] if p not in mine], rng.choice((1, 2, 3))):
            pokes[p + 0x1C, 4], pokes[p + 0x28, 4] = square; pokes[p + 0x24, 4] = rng.choice((33, 16, 30, 35, 3, 37, 22, *small)) % 53; pokes[p + 0x143, 1] = rng.randrange(2)
            if rng.random() < .1: pokes[p + 0x94, 4] = m.u32(p + 0x94) ^ 0x10000
        if rng.random() < .4: g = rng.choice(b.places["GridItem*"]); pokes[g + 8, 4] = rng.choice((1, 2, 3, 3, 3)); pokes[g + 0x14, 4], pokes[g + 0x10, 4] = square
    if rng.random() < .1: pokes[m.board + 0x5564, 4] = rng.randrange(9)
    if rng.random() < .1: pokes[m.board + 0x5638, 4] = m.u32(rng.choice(b.places["Particles*"]) + 0x28) ^ rng.choice((0, 0x10000))
    if name == "Plant_AnimateShootingHead":  # the update in which something happens, the heads ready
        if rng.random() < .7: pokes[at + 0x24, 4] = rng.choice((10, 18, 18, 18, 28, 34, 40, 42, 42, 43, 47)); pokes[at + 0x90, 4] = rng.choice((1, 1, 2, *(v + 1 for v in exact if 0 < v < 210)))
        for n in (0x98, 0x9C, 0xA0):
            if rng.random() < .6: a = rng.choice(b.places["Animation*"]); pokes[at + n, 4] = m.u32(a + 0x9C); pokes[a + 0x10, 4] = rng.choice((0, 3, 3)); pokes[a + 0x5C, 4] = rng.choice((0, 1, 1))
    if name == "Plant_AimThreeRows" and rng.random() < .5: pokes[m.app + 0x918, 4] = 38; pokes[at + 0x1C, 4] = rng.choice((3, 4, 5))
    if name == "Projectile_Splash" and rng.random() < .3: pokes[0x726888 + 12 * (pokes.get((shot + 0x5C, 4), m.u32(shot + 0x5C)) % 14) + 8, 4] = rng.choice((1, 2, 3, 6))  # shots that do little
    if shot and rng.random() < .3:  # something in its way that acts on shots
        p = rng.choice(b.places["Plant*"]); pokes[p + 0x24, 4] = rng.choice((22, 22, 37)); pokes[p + 0x3C, 4] = rng.choice((1, 40, 41)); pokes[shot + 0x1C, 4] = m.u32(p + 0x1C); x, y = m.u32(p + 8) + rng.randrange(30), m.u32(p + 12) + rng.randrange(30)
        pokes[shot + 8, 4] = x; pokes[shot + 12, 4] = y; pokes[shot + 0x30, 4] = f32(x); pokes[shot + 0x34, 4] = f32(y); pokes[shot + 0x5C, 4] = rng.choice((0, 1, 9, 13))
    if at and name == "Plant_IsUpgradeSquare" and rng.random() < .5:  # two of the plants the cannon is built on
        for i, p in enumerate(rng.sample([p for p in b.places["Plant*"] if p != at], 3)): pokes[p + 0x24, 4] = 34; pokes[p + 0x1C, 4] = m.u32(at + 0x1C); pokes[p + 0x28, 4] = m.u32(at + 0x28) + i - 1 & 0xFFFFFFFF
    if name == "Plant_BlinkTimer" and rng.random() < .5: pokes[at + 0x24, 4] = rng.choice((3, 23, 23, 36, 36)); pokes[at + 0x3C, 4] = pokes[at + 0x90, 4] = 0; pokes[0x72F414, 4] = 0x72F414; pokes[0x72EE1C, 4] = 0x72EE1C  # worn pictures of their own
    if name == "Plant_DrawOffset" and rng.random() < .5: p = rng.choice(b.places["Plant*"]); pokes[p + 0x24, 4] = 33; pokes[p + 0x28, 4], pokes[p + 0x1C, 4] = stack[0], stack[1]; pokes[p + 0x142, 1] = rng.randrange(2)
    if name == "Plant_DrawSeedPacketFace": [pokes.update({(at + 0xD8 + 20 * i, 4): rng.randrange(22)}) for i in range(5)]
    if name == "Plant_DrawShadow" and rng.random() < .7: pokes[at + 0x24, 4] = rng.randrange(53); pokes[at + 0x134, 4] = rng.choice((0, 0, 0, 2))
    if name == "Plant_UpdateColour" and rng.random() < .5: pokes[at + 0xB8, 4] = rng.choice((0, 1, 30, 200)); pokes[at + 0x145, 1] = rng.choice((0, 0, 1)); pokes[at + 0xBC, 4] = rng.choice((0, 0, 7, 60)); pokes[at + 0x138, 4] = rng.choice((0, 48)); pokes[at + 0x24, 4] = rng.choice((34, 49, 3))
    if name in ("Plant_UpdateAnimation", "Plant_UpdateColour") and rng.random() < .5: pokes[at + 0x3C, 4] = rng.choice((9, 0)); pokes[at + 0x54, 4] = rng.choice((0, 50, 100, 400, 500)); pokes[at + 0x130, 4] = rng.choice((0, 1, 40, 70, 71, 90))
    if name == "Projectile_DrawShadow" and rng.random() < .5: pokes.update({(m.board + 0x180 + 4 * n, 4): rng.choice((1, 4)) for n in range(54)}); pokes[shot + 0x70, 1] = rng.randrange(2); pokes[shot + 8, 4] = rng.randrange(-50, 120) & 0xFFFFFFFF; pokes[shot + 0x1C, 4] = rng.randrange(6)
    if name == "Plant_Imitate" and rng.random() < .8: pokes[at + 0x138, 4] = rng.choice((*small, 0, 18, 28, *range(48)))
    if name == "Plant_FindTarget" and rng.random() < .5: pokes[at + 0x24, 4] = rng.choice((4, 6, 4, 6, 43, 49))
    if rng.random() < .15: pokes[m.app + 0x918, 4] = 33; pokes[m.board + 0x559C, 4] = rng.choice((0, 15, 16, 17))  # bowling, with the lesson of the shovel or without
    if rng.random() < .15: pokes[m.app + 0x918, 4] = rng.choice(small + [0, 1, 17, 26, 38, 43, 44, 50, 60, 70, 71, 72])
    if rng.random() < .15: v = rng.choice((1, 3, 4)); pokes.update({(m.board + 0x180 + 4 * n, 4): v for n in range(54)})
    if rng.random() < .5: i = m.u32(0x7E2E00 + 0x9C0); pokes.update({(0x7E2E00 + 4 * n, 4): rng.getrandbits(32) for n in range(i, min(i + 6, 624))})
    if at and ("Magnet" in name or "Coin" in name) and rng.random() < .7:  # what it holds, near and far, and its own moment
        for i in range(5):
            if rng.random() < .5: pokes.update({(at + 0xC8 + 20 * i + 4 * n, 4): v for n, v in enumerate((f32(m.u32(at + 8) + 20 + rng.choice((0, 3, 25, 150, 290, 310, 400))), f32(m.u32(at + 12) + 20 + rng.choice((0, 5, 30))), f32(20), f32(20), rng.choice((0, 1, 17, 18, 18, 19, 20))))})
        for c in b.places["Coin*"]:
            if rng.random() < .5: pokes[c + 0x58, 4] = rng.choice((1, 2, 3, 4)); pokes[c + 0x4C, 4] = rng.choice((49, 50, 100, 100)); pokes[c + 0x5C, 4] = rng.choice((0, 0, 0, 5)); pokes[c + 0x24, 4] = f32(rng.uniform(0, 700)); pokes[c + 0x28, 4] = f32(rng.uniform(80, 500))
        if rng.random() < .5: pokes[at + 0x3C, 4] = rng.choice((1, 1, 26, 27)); pokes[at + 0x54, 4] = rng.choice((0, 0, 1, 100))
        if rng.random() < .2: pokes[m.user + 0x28, 4] = pokes[m.user + 0x54, 4] = rng.choice((0, 9990, 99990, 99998))
        if name == "Plant_UpdateGoldMagnet": [pokes.update({(at + 0xD8 + 20 * i, 4): rng.choice((0, 1, 18, 19, 20))}) for i in range(5)]
    if name == "Plant_UpdateMagnet" and rng.random() < .4:
        pokes[at + 0x3C, 4] = rng.choice((1, 1, 26, 27)); pokes[at + 0x54, 4] = 0; pokes[m.app + 0x918, 4] = rng.randrange(60, 72); pokes[animation(m.u32(at + 0x94)) + 0x5C, 4] = 1
        for z in b.places["Zombie*"]: pokes[z + 0xBA, 1] = 1; pokes[z + 0xB8, 1] = 0; pokes[z + 0x64, 4] = 0; pokes[z + 0xEC, 1] = rng.randrange(2)
    if name == "Plant_AimThreeRows" and rng.random() < .3: pokes[m.app + 0x918, 4] = 38; pokes[at + 0x1C, 4] = 5
    if name == "Plant_AnimateShootingHead" and rng.random() < .12: pokes[at + 0x24, 4] = rng.choice((32, 34, 39, 44)); pokes[at + 0x90, 4] = 2; pokes[at + 0x3C, 4] = rng.choice((0, 39))
    if name in ("Plant_UpdateBlink", "Plant_BlinkTimer") and rng.random() < .3: pokes[at + 0x24, 4] = rng.choice((3, 23, 49, 50)); pokes[animation(m.u32(at + 0x94)) + 0xC, 4] = m.u32(0x731C78) + 16 * 5  # the animation of a nut
    if name == "Plant_UpdateChomper" and rng.random() < .3:
        pokes[at + 0x3C, 4] = 10; pokes[at + 0x54, 4] = 0
        for z in b.places["Zombie*"]: kind = rng.choice((23, 25, 25, 32, 0)); pokes[z + 0x24, 4] = kind; pokes[z + 0x28, 4] = 87 if kind == 25 else rng.choice((0, 12))
    if name == "Plant_FindTarget" and rng.random() < .3:
        pokes[at + 0x24, 4] = rng.choice((4, 6, 49, 43))
        for z in b.places["Zombie*"]:
            if rng.random() < .5: pokes[z + 0x28, 4] = rng.choice((0, 12, 73, 74, 37))
            if rng.random() < .3: pokes[z + 0x24, 4] = rng.choice((3, 18, 20, 20)); pokes[z + 0x80, 4] = m.u32(at + 0x28) + rng.choice((0, 0, 1))
    if name == "Projectile_Splash" and rng.random() < .4:  # a crowd in its way
        kind = rng.choice((6, 6, 3, 5)); pokes[shot + 0x5C, 4] = kind; row, x, y = (pokes.get((shot + n, 4), m.u32(shot + n)) for n in (0x1C, 8, 12)); damage = rng.choice((1, 2, 3, 6, 20, 40)); pokes[0x726888 + 12 * kind + 8, 4] = damage
        for z in b.places["Zombie*"]: pokes[z + 0x1C, 4] = row; pokes[z + 8, 4] = x - 40 & 0xFFFFFFFF; pokes[z + 0x2C, 4] = f32((x - (x >> 31 << 32)) - 40); pokes[z + 12, 4] = y - 40 & 0xFFFFFFFF; pokes[z + 0x24, 4] = pokes[z + 0x28, 4] = 0
    if name == "Projectile_MoveThrown" and rng.random() < .2: pokes[shot + 0x5C, 4] = 11; pokes[shot + 0x38, 4] = f32(-750); pokes[shot + 0x80, 4] = f32(rng.randrange(0, 760)); pokes[shot + 0x84, 4] = rng.randrange(6)
    if name == "Projectile_Hit":
        if rng.random() < .3: pokes[shot + 0x5C, 4] = rng.choice((3, 5, 6, 6))
        for z in b.places["Zombie*"]:
            if rng.random() < .3: pokes[z + 0x24, 4] = rng.choice((22, 12, 0)); pokes[z + 0x28, 4] = rng.choice((0, 55, 59))
    if name == "Plant_Draw":
        if rng.random() < .3: pokes[m.u32(m.app + 0x3A0) + 0x38, 1] = 1
        if rng.random() < .4: pokes[at + 0x94, 4] = 0
        if rng.random() < .2: pokes[at + 0x24, 4] = 33; pokes[at + 0x144, 1] = 1; pokes[animation(m.u32(at + 0x94)) + 8, 4] = rng.choice((0, 0, f32(12)))
        if rng.random() < .1: pokes[at + 0x24, 4] = 35; pokes[at + 0x144, 1] = 0
    if name in ("Plant_UpdateColour", "Plant_Draw") and rng.random() < .5:  # a packet at the pointer: an upgrade for the plant, one that fits, one that does not
        hand = m.u32(m.board + 0x150); old, new = rng.choice(((7, 40), (1, 41), (10, 42), (16, 43), (39, 44), (31, 45), (21, 46), (34, 47), (34, 47))); pokes[hand + 0x30, 4] = 1; pokes[hand + 0x28, 4] = new; pokes[at + 0x24, 4] = rng.choice((old, old, 3))
        if rng.random() < .3: q = rng.choice([p for p in b.places["Plant*"] if p != at]); pokes[q + 0x24, 4] = 34; pokes[q + 0x1C, 4] = m.u32(at + 0x1C); pokes[q + 0x28, 4] = m.u32(at + 0x28) + rng.choice((1, -1)) & 0xFFFFFFFF
    if name == "Plant_Initialise" and rng.random() < .4: pokes[m.app + 0x918, 4] = rng.choice((43, 50, 33, 33)); pokes[m.board + 0x5564, 4] = rng.choice((0, 6, 7, 8))
    if at and name in ("Plant_UpdateByType", "Plant_Update") and pokes.get((at + 0x24, 4), m.u32(at + 0x24)) not in SHOOTERS + (47,): pokes[at + 0x48, 4] = pokes[at + 0x90, 4] = 0  # others never shoot
    if name == "Plant_UpdateByType" and rng.random() < .1: pokes[at + 0x24, 4] = 14; pokes[at + 0x143, 1] = 1
    if at and name in ("Plant_StartAction", "Plant_UpdateShooting", "Plant_Fire") and pokes.get((at + 0x24, 4), m.u32(at + 0x24)) not in SHOOTERS + (47,) * (name == "Plant_Fire"): pokes[at + 0x24, 4] = rng.choice(SHOOTERS)
def test(address, spec, cases, seed):
    area = area_of(spec[5])
    if area and area.test: return area.test(area.bench(), address, spec, cases, seed, EXCUSED, REGISTERS)
    name, pops, places, result, args, source = spec; zoo = source.startswith(("game/zombie_", "game/boss_")) and "basics" not in source; program = (source.startswith(("game/app_", "game/player_", "game/screen_", "game/message_", *emuintro.PREFIXES))) or name in DESKED or name == "Board_DrawDebugText"; b = area.bench() if area else dialogs() if source.startswith(emudialogs.PREFIXES) else particles() if source.startswith(emuparticles.PREFIXES) else widgets() if source.startswith("game/widget_") else sounds() if source.startswith("game/sound_") else crowd() if zoo or source.startswith(("game/plant_draw", "game/shot_draw", "game/board_draw", "game/grid_draw", "game/mower_draw", "game/coin_draw", "game/packet_draw", "game/mode_draw", "game/garden_draw", "game/animation_draw", "game/draw_")) or name in ("Plant_DoSpecial", "Projectile_MoveThrown", "Projectile_Splash", "Plant_FindSquashTarget") else desk() if program else BENCH; m = b.m; rng = random.Random(f"{seed} {name}"); RANDOM.seed(f"{seed} {name}"); entry = b.dll.entries.get(address)
    if not entry: return address, dict(name=name, source=source, error="not in the DLL: build it")
    selves = [address] if program or name == "Plant_Draw" or area and area.hidden or source.startswith(("game/draw_", "game/widget_", "game/sound_", *emudialogs.PREFIXES)) else []  # stand-ins for the others, themselves they are the original's
    if source.startswith(("game/animation_draw", "game/mode_draw")): selves += [0x47AEB0, 0x406830]  # ours call their own among themselves
    selves += emumake.INSIDE.get(name, [])
    selves = {a: bytes(m.u.mem_read(a, 5)) for a in selves if a in m.stand_ins}; [m.u.mem_write(a, IMG[offset(a):offset(a) + 5]) for a in selves]
    if source.startswith("game/draw_"): emudraw.begin(b, address)
    b.testing = name; emucredits.begin(b, address, source); emutexts.begin(b, address, source)
    b.dll.stand_ins(m, {address, *selves})
    lines = code(address); jumps = {y.address: (int(y.op_str, 16), y.address + y.size) for y in lines if JUMPS(y)}; seen = collections.Counter(); last = [None, False]
    def step(u, a, size, data):
        if last[0] is not None:
            seen[last[0], a] += 1
            if never and f"{last[0]:#x}->{a:#x}" in never: last[1] = True
        last[0] = a if a in jumps else None
        if last[0]: visited.add(a)
    pictures = sorted({int(n, 16) for y in lines for n in re.findall(r"dword ptr \[(0x72[ef][0-9a-f]{3})\]", y.op_str)})
    parts = sorted({int(n, 16) for y in lines if y.mnemonic in ("mov", "push") for n in re.findall(r"(?<!\[)0x6[ef][0-9a-f]{4}$", y.op_str) if m.read(int(n, 16), 5) == b"anim_"}) if zoo else []; b.parts = {}
    visited = set(); front = {}  # conditions met in this run; cases that led to a condition not seen both ways yet
    b.keep_programs()
    hooks = [m.u.hook_add(UC_HOOK_CODE, step, None, lines[0].address, lines[-1].address)]
    if area and area.ends: hooks += [m.u.hook_add(UC_HOOK_CODE, step, None, t, t) for t in {t for ts in jumps.values() for t in ts} if not lines[0].address <= t <= lines[-1].address]  # end parts that functions.csv lists on their own
    m.u.ctl_flush_tb()
    exact = constants(address); numbers = sorted({v + d for v in exact for d in (-1, 0, 1)} | set(range(-1, 4))) + 4 * sorted(exact); reals = fractions(address); never = {w for n, w in EXCUSED if n == name}; b.read = {}; bad = []; done = skipped = 0; start = time.time()
    wanted = [(a, t) for a, ts in jumps.items() for t in ts if f"{a:#x}->{t:#x}" not in never]; way = lambda: sum(x in seen for x in wanted); pokes_kept = []; ran = stuck = 0; long = name in ("Zombie_Initialise", "Zombie_ApplyZombatar") or name in emuboard.LONG + LONG + emuintro.LONG + emudraw.LONG or source.startswith("game/make_") or area and name in area.long; longest = area and name in area.longest; more_time = 4 if area and name in area.wide else 1; cases = min(cases, area.few.get(name, cases)) if area else cases; lawn = m.u32(m.board + 0xC4) if "mode_match" in source else 0; index = {y.address: i for i, y in enumerate(lines)}
    while ran < cases or (ran < 40 * more_time * cases and way() < len(wanted) and time.time() - start < SECONDS * more_time):
        ran += 1; regs = {r: rng.getrandbits(32) for r in REGISTERS}; stack = {}; pokes = {}
        for place, (kind, arg) in zip(places, args):
            kind = kind.replace("const ", "")
            if kind.endswith("**"): v = b.scratch; pool = b.places.get(kind[:-1], ()); pokes[b.scratch, 4] = rng.choice([0, 0, *pool])
            elif kind == "Rect*" and "Rect*" not in b.places: v = b.scratch
            elif kind == "char*": v = 0 if arg == "maybe" and rng.random() < .2 else rng.choice(TRACKS)
            elif kind.endswith("*") and kind not in b.places: v = b.scratch + 0x20 * places.index(place); v = 0 if arg == "maybe" and rng.random() < .2 else v  # room for a result
            elif kind == "Zombie*" and source.startswith("game/boss_") and rng.random() < .95: v = next(z for z in b.places[kind] if m.u32(z + 0x24) == 25)
            elif kind.endswith("*"): v = rng.choice(b.places[kind]); v = 0 if (arg == "target" or arg.startswith("maybe")) and rng.random() < .2 else v
            elif kind == "float": v = struct.unpack("<I", struct.pack("<f", rng.choice([rng.uniform(-100, 900), rng.choice(reals), float(rng.choice(numbers))])))[0]
            elif kind == "bool": v = rng.randrange(2)
            else: v = rng.choice([rng.choice(numbers), rng.choice(SMALL.get(arg, range(-2, 60)))])
            if place.startswith("s"): stack[int(place[1:])] = v & 0xFFFFFFFF
            else: regs[place] = v & 0xFFFFFFFF
        if pokes_kept and rng.random() < .7:  # go on from a case that found a new way: the same arguments (sometimes one other) and level
            aim = [a for a in front if any((a, t) not in seen for t in jumps[a])] if RANDOM.random() < .5 else []
            old_regs, old_stack, old = RANDOM.choice(front[RANDOM.choice(aim)]) if aim else rng.choice(pokes_kept[-4:] if rng.random() < .5 else pokes_kept); keep = rng.choice(places) if rng.random() < .3 and places else None
            for place in places:
                if place == keep: continue
                if place.startswith("s"): stack[int(place[1:])] = old_stack[int(place[1:])]
                else: regs[place] = old_regs[place]
            pokes = {**pokes, **old}
        readers = list(b.read); mine = [regs[p] if not p.startswith("s") else stack[int(p[1:])] for p, (k, _) in zip(places, args) if k.endswith("*")]
        for eip, (at, size) in [(e, near(b.read[e], mine)) for e in [rng.choice(readers) for _ in range(rng.choice((0, 1, 1, 2, 3, 5)))]] if readers else ():
            if at in b.fixed: continue
            old = int.from_bytes(m.read(at, size), "little")
            if size == 4 and b.low <= old < b.end:  # a pointer stays, or is missing
                if rng.random() < .1: pokes[at, size] = 0
                continue
            if size == 4 and reads_float(eip): pokes[at, size] = struct.unpack("<I", struct.pack("<f", rng.choice(reals)))[0]
            elif size == 4 and rng.random() < .12: pokes[at, size] = rng.choice(b.ids)
            else: pokes[at, size] = rng.choice(numbers) & (1 << 8 * size) - 1 if size > 1 else rng.choice((0, 1))
            if rng.random() < .15:  # the same everywhere this instruction looks (whole lists full, empty, all of a kind)
                for place in list(b.read[eip])[:64]:
                    if place[1] == size: pokes[place] = pokes[at, size]
        if ran > cases and RANDOM.random() < .7:  # after the first round: what is read right before a condition not seen both ways yet, and what it is compared with
            a = RANDOM.choice([a for a, ts in jumps.items() if any((a, t) not in seen for t in ts)] or list(jumps) or [0]); back = lines[max(0, index.get(a, 0) - 8):index.get(a, 0)]
            for y in [y for y in back if y.address in b.read][-RANDOM.choice((1, 2)):]:
                at, size = near(b.read[y.address], mine); old = int.from_bytes(m.read(at, size), "little"); wanted = [int(n, 0) for z in back[-2:] if z.mnemonic in ("cmp", "test") for n in re.findall(r"(?<!\w)-?(?:0x[0-9a-f]+|\d+)$", z.op_str)] or [0, 1]
                if size == 4 and b.low <= old < b.end: pokes[at, size] = 0; continue
                pokes[at, size] = struct.unpack("<I", struct.pack("<f", RANDOM.choice(reals)))[0] if size == 4 and reads_float(y.address) else RANDOM.choice(wanted) + RANDOM.choice((0, 0, 0, 1, -1)) & (1 << 8 * size) - 1
        if lawn:  # match three copies the lawn into a field on its stack: its plants stay on the lawn; often its own mode, a run lying there, or the lesson with the shovel
            if RANDOM.random() < .5: pokes[m.app + 0x918, 4] = RANDOM.choice((20, 24))
            elif RANDOM.random() < .3: pokes[m.app + 0x918, 4] = 33; pokes[m.board + 0x559C, 4] = RANDOM.choice((0, 15, 16, 17))
            if RANDOM.random() < .3: pokes.update({(p + at, 4): v for i, p in enumerate(b.places["Plant*"][:3]) for at, v in ((0x1C, 1), (0x24, 0), (0x28, 2 + i))})
            for at, size in pokes:
                if 0 <= at - lawn < 0x14C * 1024 and (at - lawn) % 0x14C in (0x1C, 0x28): pokes[at, size] %= 6 if (at - lawn) % 0x14C == 0x1C else 9
        if name == "Zombie_Initialise" and rng.random() < .7:  # the kinds there are, on the lawn, only shown, or part of a team
            stack[1] = rng.choice((*range(34), 20, 15, 15, 1, 33)); stack[4] = rng.choice((0, 5, 9, 9, -1, -2, -3)) & 0xFFFFFFFF; stack[3] = rng.choice((0, stack[3])); pokes[m.user + 0x4848, 4] = rng.choice((0, 0, 1, 3))
            if rng.random() < .5: pokes[m.app + 0x918, 4] = rng.choice((0, 23, 17, 27, 60, 65, 51, 61, *[x for x in exact if 0 < x < 72]))
            if stack[1] in (23, 32) and rng.random() < .5: pokes[m.board + 0x5568, 4] = 48
            if stack[1] == 20 and rng.random() < .2: pokes.update({(m.board + 0x180 + 4 * n, 4): 2 for n in range(54)})  # nowhere to land
            if stack[1] == 15 and rng.random() < .5: i = m.u32(0x7E2E00 + 0x9C0); pokes.update({(0x7E2E00 + 4 * n, 4): rng.getrandbits(32) for n in range(i, min(i + 6, 624))})
            if stack[3] and rng.random() < .6: pokes.update({(stack[3] + 0xF4 + 4 * i, 4): m.u32(o + 0x164) for i, o in enumerate(rng.sample(b.places["Zombie*"], rng.randrange(3)))})
        if zoo: zombie_case(b, pokes, mine, reals, exact, rng, pictures, parts)
        if source.startswith(("game/plant_", "game/shot_")) and "basics" not in source: plant_case(b, pokes, mine, reals, exact, rng, name, stack)
        if source.startswith(("game/zombie_", "game/plant_", "game/shot_")): more(b, pokes, rng, spec, stack, regs)
        if source.startswith("game/garden_") and rng.random() < .8: garden_case(b, pokes, mine, rng)
        if source.startswith(("game/garden_", "game/mode_")) and not lawn: mode_case(b, pokes, mine, exact, rng)
        if source.startswith(("game/board_", "game/mower_", "game/packet_", "game/coin_", "game/grid_")): board_case(b, pokes, exact, rng)
        if source.startswith(("game/board_", "game/mower_", "game/packet_", "game/coin_", "game/grid_")) and rng.random() < .8: thing_case(b, pokes, mine, reals, exact, rng)
        if program or area and area.given or source.startswith(("game/widget_", "game/sound_", *emudialogs.PREFIXES)):
            def give(argument, v):
                for place, (kind, arg) in zip(places, args):
                    if arg == argument and not (kind.endswith("*") and 0 < v < 0x10000): (stack.__setitem__(int(place[1:]), v & 0xFFFFFFFF) if place.startswith("s") else regs.__setitem__(place, v & 0xFFFFFFFF))
            if source.startswith(emudialogs.PREFIXES): b.dialogs.case(pokes, rng, name, exact, give, args, source)
            elif not program: b.widgets.case(pokes, rng, name, exact, give, args)
            else: b.desk.case(pokes, rng, name, exact, give)
            if source.startswith(("game/mode_", "game/garden_")) and rng.random() < .5: pokes[b.desk.long, 4] = rng.randrange(2)  # short and long texts
            if name in ("Plant_Name", "Plant_ToolTipText"): give("type", rng.choice((48, 48, rng.randrange(53)))); give("copied", rng.randrange(-1, 53)); pokes[b.desk.long, 4] = rng.randrange(2)  # only the 53 kinds have a name; behind their table lies something else
            if name in ("Board_TypedCheat", "Board_KeyDown") and rng.random() < .8:
                k = rng.randrange(10); pokes[b.words[k] + 0x20, 4] = int.from_bytes(b"word", "little"); pokes[b.words[k] + 0x30, 4] = 4; give("key", rng.choice((48 + k, 48 + k, 48 + k, 13, 27, 32)))
                pokes[m.user + 0x120, 4] = rng.choice((0, 99, 100, 499, 500, 999, 1000)); pokes[m.board + rng.choice((0x5779, 0x577A, 0x577B, 0x577C, 0x577D, 0x577E, 0x577F)), 1] = rng.randrange(2)
        if source.startswith("game/garden_") and pokes.get((m.board + 0x5564, 4)) not in (6, 7, 8): pokes[m.board + 0x5564, 4] = rng.choice((6, 7, 8))  # elsewhere the original reads what lies on its stack
        if source.startswith(("game/garden_", "game/mode_")):  # an animation is never before its start or behind its end; there the original reads other things as frames
            for a in b.places["Animation*"]:
                if not 0 <= struct.unpack("<f", struct.pack("<I", pokes.get((a + 4, 4), 0) & 0xFFFFFFFF))[0] <= 1: del pokes[a + 4, 4]
        if name == "Challenge_DrawRain" and rng.random() < .8: pokes[m.u32(m.app + 0x3A0) + 0x38, 1] = 1  # drawn by the graphics card
        if name == "ZenGarden_SellPlant":
            pokes[m.u32(m.app) + 0x120, 4] = m.u32(b.desk.asking); pokes[b.desk.answers["any"], 4] = rng.choice((1000, 1000, 1000, 1001))
            if rng.random() < .3: pokes[m.user + 0x54, 4] = rng.choice((0, 99000, 99998, 99999, 100000))
            if rng.random() < .3: pokes[m.app + 0x964, 4] = 0
        if source.startswith(("game/board_", "game/grid_", "game/boss_")): emuboard.case(b, pokes, name, places, args, regs, stack, exact, rng)
        if source.startswith("game/draw_"): emudraw.case(b, pokes, name, places, args, regs, stack, exact, rng, (lambda r: board_case(b, pokes, exact, r), lambda r: thing_case(b, pokes, mine, reals, exact, r)))
        if source.startswith(emuparticles.PREFIXES): emuparticles.case(b, pokes, name, places, args, regs, stack, rng)
        if name == "Board_DrawFog": pokes[m.u32(m.app + 0x3A0) + 0x38, 1] = rng.randrange(2)
        if name in HINTS:
            def give(argument, v):
                for place, (_, arg) in zip(places, args):
                    if arg == argument: (stack.__setitem__(int(place[1:]), v & 0xFFFFFFFF) if place.startswith("s") else regs.__setitem__(place, v & 0xFFFFFFFF))
            HINTS[name](b, pokes, mine, give, rng, exact)
        if source.startswith(("game/garden_", "game/mode_")):  # the states single functions ask for: emugarden.py
            hint(b, pokes, source, name, {arg: stack[int(p[1:])] if p.startswith("s") else regs[p] for p, (_, arg) in zip(places, args)}, lambda arg, v: [stack.__setitem__(int(p[1:]), v & 0xFFFFFFFF) if p.startswith("s") else regs.__setitem__(p, v & 0xFFFFFFFF) for p, (_, x) in zip(places, args) if x == arg], rng)
        if name in NUDGES and rng.random() < (.9 if name in ALWAYS else .3):
            def give(argument, v): [stack.__setitem__(int(p[1:]), v & 0xFFFFFFFF) if p.startswith("s") else regs.__setitem__(p, v & 0xFFFFFFFF) for p, (_, arg) in zip(places, args) if arg == argument]
            NUDGES[name](b, pokes, {arg: stack[int(p[1:])] if p.startswith("s") else regs[p] for p, (_, arg) in zip(places, args)}, give, rng)
        if source.startswith(emudefinitions.PREFIXES): b.definitions.case(pokes, name, places, args, regs, stack, pops, rng)
        for at, size in pokes:  # the waves hold only the 33 kinds there are (-1: the end): others count beyond the list of the kinds, onto the way back
            if m.board + 0x6CC <= at < m.board + 0x6CC + 4 * 50 * 100 and size == 4 and 33 + (name in KNOW_KIND_33) <= pokes[at, size] < 0xFFFFFFFF: pokes[at, size] %= 33
        if name == "ZenGarden_SellPlant":  # there are 53 kinds of plants; the name of another one is whatever lies behind the list
            kind = next((stack[int(p[1:])] for p, (_, arg) in zip(places, args) if arg == "plant"), 0) + 0x24
            if (now := pokes.get((kind, 4), 0)) >= 53: pokes[kind, 4] = now % 53
        def put(): [b.poke(at, v.to_bytes(size, "little")) for (at, size), v in pokes.items()]
        words = [stack.get(i, 0) for i in range(max(stack, default=-1) + 1)]; before = way(); last[:] = None, False; visited.clear()
        put(); reads = m.u.hook_add(UC_HOOK_MEM_READ, b.note) if ran < 40 or ran % 16 == 0 else None; want, why = b.run(address, words, regs, pops, 40_000_000 if longest else 5_000_000 if long else 30_000 if stuck > 9 and ran % 4 else 300_000); reads is not None and m.u.hook_del(reads)
        stuck += want is None and "did not finish" in why; long = long or stuck == 10 and not done  # one that often goes round for ever is mostly given up early, one that never ends in time gets more
        if want is None and "PVZRE_WATCH" in os.environ and skipped < 3: print(name, "left out:", why[:600], flush=True)
        if want is None or last[1]: skipped += 1; continue  # it can not stand this, or it can not happen
        for a in visited:
            if any((a, t) not in seen for t in jumps[a]): cases_ = front.setdefault(a, []); cases_.append((dict(regs), dict(stack), dict(pokes))); len(cases_) > 8 and cases_.pop(RANDOM.randrange(8))
        if way() > before: pokes_kept.append((dict(regs), dict(stack), dict(pokes)))
        put(); last[0] = None; ways = dict(seen); got, why = b.run(entry, words, regs, pops, 60_000_000 if longest else 9_000_000 if long else 900_000); seen.clear(); seen.update(ways); done += 1
        mask = {"bool": 0xFF, "std::uint8_t": 0xFF, "void": 0, "float": 0, "double": 0}.get(result, 0xFFFFFFFF); wrong = []
        if got is None: wrong = [f"ours: {why}"]
        else:
            if (want["eax"] ^ got["eax"]) & mask: wrong.append(f"result {want['eax'] & mask:#x}, ours {got['eax'] & mask:#x}")
            if result in ("float", "double") and want["st0"] != got["st0"]: wrong.append(f"result {want['st0']}, ours {got['st0']}")
            if want["esp"] != got["esp"]: wrong.append(f"stack {want['esp'] - got['esp']} apart")
            wrong += [f"{r} not kept" for r in REGISTERS[result not in ("void", "float", "double"):] if want["regs"][r] == regs[r] != got["regs"][r]]
            if want["outside"] != got["outside"]: first = next((i for i, (x, y) in enumerate(zip(want["outside"], got["outside"])) if x != y), min(len(want["outside"]), len(got["outside"]))); wrong.append(f"calls outside, number {first}: {want['outside'][first:first + 3]}, ours {got['outside'][first:first + 3]}")
            if want["memory"] != got["memory"]: at = sorted(a for a in want["memory"].keys() | got["memory"].keys() if want["memory"].get(a) != got["memory"].get(a) and not own_variable(b, a, want["memory"], got["memory"])); at and wrong.append(f"memory at {', '.join(f'{a:#x}' + (f' ({want["memory"].get(a)}/{got["memory"].get(a)})' if "PVZRE_VALUES" in os.environ else '') for a in at[:4 if "PVZRE_VALUES" not in os.environ else 40])}")
        if wrong and "PVZRE_WATCH" in os.environ and not bad:  # who writes there, in the original and in ours
            spot = int(os.environ["PVZRE_WATCH"], 16)
            for who, start_at in (("original", address), ("ours", entry)):
                put(); out = []; h = m.u.hook_add(UC_HOOK_MEM_WRITE, lambda u, _, at, size, v, d: (at <= spot < at + size or spot == 1 and b.end <= at < b.low + 0x8000000) and out.append((hex(u.reg_read(UC_X86_REG_EIP)), hex(at), hex(v & 0xFFFFFFFF), [hex(w) for w in struct.unpack("<24I", m.read(u.reg_read(UC_X86_REG_ESP), 96)) if 0x401000 <= w < 0x6D5000][:7]))); b.run(start_at, words, regs, pops, 5_000_000); m.u.hook_del(h); print(who, *out[-8:], sep="\n   ", flush=True)
        if wrong: bad.append((f"({', '.join(f'{a[1]}={v:#x}' for a, v in zip(args, [stack[int(p[1:])] if p.startswith('s') else regs[p] for p in places]))}) with {{{', '.join(f'{a:#x}: {v:#x}' for (a, _), v in pokes.items())}}}", "; ".join(wrong)))
        if len(bad) >= 5: break
    for hook in hooks: m.u.hook_del(hook)
    [m.u.mem_write(a, x) for a, x in selves.items()]; selves and m.u.ctl_flush_tb(); source.startswith("game/draw_") and emudraw.end(b); emutexts.end(b); emucredits.end(b)
    left = [f"{a:#x}->{t:#x}" for a, ts in jumps.items() for t in ts if (a, t) not in seen]
    return address, dict(name=name, source=source, cases=done, skipped=skipped, bad=bad, ways=2 * len(jumps), left=left, seconds=time.time() - start)
def own_variable(b, a, *runs):
    """New memory where both runs hold an address on the stack: a container among the function's own variables is known there to its helper record, and ours lie elsewhere."""
    word = lambda run: int.from_bytes(bytes(run.get(i, b.base[i >> 12][i & 4095]) for i in range(a & ~3, (a & ~3) + 4)), "little")
    return a >= b.free and (all(0x0F000000 <= word(run) < 0x0F100000 for run in runs) or b.area and b.area.own and b.area.own(b, a, *runs))
def excused():
    path = ROOT / "re/unreachable.csv"
    out = {}
    for r in csv.DictReader(path.read_text(encoding="utf-8").splitlines()):
        if ".." not in r["way"]: out[r["function"], r["way"]] = r["reason"]; continue
        first, last = (int(x, 16) for x in r["way"].split("..")); a = next(a for a, x in ROWS.items() if x["name"] == r["function"])  # every jump from first to last, both ways
        for y in code(a):
            if first <= y.address <= last and JUMPS(y): out.update({(r["function"], f"{y.address:#x}->{t:#x}"): r["reason"] for t in (int(y.op_str, 16), y.address + y.size)})
    from emuwidgets import checks
    import emusound
    out.update(emudialogs.checks(functions(), code)); out.update(emudefinitions.checks(functions(), code)); out.update(emucontainers.checks(functions()))
    for a, spec in functions().items():  # the library's checks in the framework, compiled without optimisation
        if spec[5].startswith("game/widget_"): out.update({(spec[0], w): r for w, r in checks(code(a)).items()})
        if spec[5].startswith(emumisc.PREFIXES): out.update({(spec[0], w): r for w, r in emumisc.checks(code(a)).items()})
        if spec[5].startswith("game/sound_"): out.update({(spec[0], w): r for w, r in emusound.checks(code(a)).items()})
        area = area_of(spec[5])
        if area and area.checks: out.update({(spec[0], w): r for w, r in area.checks(code(a)).items()})
    return out
def near(places, mine):
    """One of the places an instruction has read; preferably in a record that is an argument of this case."""
    places = list(places); own = [p for p in places if any(0 <= p[0] - a < 0x168 for a in mine)] if RANDOM.random() < .7 else []
    return RANDOM.choice(own or places)
RANDOM = random.Random(1)
def ready(): global BENCH, EXCUSED; EXCUSED = excused(); SPECS.update(functions()); BENCH = Bench()
def job(x):
    try: address, r = test(*x)
    except Exception as e: address, r = x[0], {"name": x[1][0], "error": f"the tester broke: {type(e).__name__} {e} at line {e.__traceback__.tb_next.tb_lineno}", "bad": [], "ways": 0, "seconds": 0, "cases": 0, "skipped": 0}  # one broken case does not end the run
    if emulate.WRONG: r["error"] = "; ".join(emulate.WRONG); emulate.WRONG.clear()  # a test with a stand-in unlike the original proves nothing
    return address, r

def main():
    if {"--help", "-h"} & set(sys.argv): print(__doc__); return 0  # not a whole run of hours by mistake
    a = sys.argv[1:]; value = lambda k, d: int(a.pop(a.index(k) + 1)) if k in a else d; cases, seed, rounds = value("--cases", 400), value("--seed", 1), value("--rounds", 0); show = "--show" in a; parts = [x for x in a if not x.startswith("--")]; listed = {n for x in a if x.startswith("--names=") for n in pathlib.Path(x[8:]).read_text().split()}
    all_ = functions(); chosen = {k: v for k, v in all_.items() if v[0] in listed or not parts and not listed or any(p.lower() in v[0].lower() or p in v[5] or p in FILES[k] for p in parts)}; excuses = excused()
    results = {}; start = time.time(); rounds = rounds or (1 if parts or listed else 3); todo = chosen
    with ProcessPoolExecutor(min(int(os.environ.get("PVZRE_JOBS", 10)), max(1, (len(chosen) + 1) // 2)), initializer=ready) as pool:
        for turn in range(rounds):  # a function that agrees but has not shown every way is looked at again with other numbers; the ways seen add up, a difference stays one
            for address, r in pool.map(job, [(k, v, cases, seed + 100 * turn) for k, v in todo.items()]):
                r["left"] = [w for w in r.get("left", ()) if (r["name"], w) not in excuses]; old = results.get(address)
                if old: r["left"] = [w for w in r["left"] if w in old["left"]]; r["cases"] = r.get("cases", 0) + old["cases"]; r["skipped"] = r.get("skipped", 0) + old["skipped"]; r["seconds"] = r.get("seconds", 0) + old["seconds"]
                r["ok"] = not r.get("error") and not r["bad"] and not r["left"] and r["cases"] > 0; results[address] = r; again = not r["ok"] and not r.get("error") and not r["bad"] and turn + 1 < rounds
                if again: continue
                if show or not r["ok"]:
                    print(f"{'ok  ' if r['ok'] else 'FAIL'} {address:#x} {r['name']}: " + (r.get("error") or f"{r['cases']} cases, {r['skipped']} left out, {r['ways'] - len(r['left'])} of {r['ways']} ways, {r['seconds']:.0f} s" + (f"; never {', '.join(r['left'][:6 if 'PVZRE_ALL' not in os.environ else None])}" if r["left"] else "")), flush=True)
                    for case, why in r.get("bad", ())[:2]: print(f"       {why}\n         {case[:300]}")
                    if r.get("bad"): room = ROOT / "analysis/failed_cases"; room.mkdir(exist_ok=True); (room / f"{r['name']}.txt").write_text("\n\n".join(f"{why}\n{case}" for case, why in r["bad"]), encoding="utf-8")  # whole, to try them again
            todo = {k: v for k, v in todo.items() if not results[k]["ok"] and not results[k].get("error") and not results[k]["bad"]}
            if turn + 1 < rounds and todo: print(f"round {turn + 1}: {time.time() - start:.0f} s, {len(todo)} agree but have not shown every way: once more", flush=True)
            if not todo: break
    good = sum(r["ok"] for r in results.values()); print(f"{len(results)} functions, {good} the same as the original, {len(results) - good} not; {sum(r.get('cases', 0) for r in results.values()):,} cases, {time.time() - start:.0f} s")
    if not parts and not listed or "--note" in a:
        path = ROOT / "re/verified.csv"; kept = {int(r["address"], 16): tuple(r.values())[1:] for r in csv.DictReader(path.read_text(encoding="utf-8").splitlines())} if parts or listed else {}
        kept = {k: v for k, v in kept.items() if k in all_} | {k: (r["name"], FILES[k], int(r["ok"]), r.get("ways", 0)) for k, r in results.items()}
        with path.open("w", encoding="utf-8", newline="") as f:
            w = csv.writer(f, lineterminator="\n"); w.writerow(("address", "name", "source", "ok", "ways")); w.writerows((f"{k:#010x}", *v) for k, v in sorted(kept.items()))
    return good != len(results)
if __name__ == "__main__": sys.exit(main())
