#!/usr/bin/env python3
"""Our functions (src/pvzre, build/x86/bin/Release/pvzre.dll) against the original's, both in the emulator, on the same emulated level.

  python tools/emutest.py [part of a name or file ...] [--cases 400] [--seed 1] [--show]

Every case starts from the same level. The arguments are made up from our declaration (a Plant* is one of the level's plants, a row a small number ...);
what the function reads of the level is overwritten with numbers that its own code compares with, so the cases find their way into every branch.
Then the original and ours run, and must agree in: the result, every byte of the level and of the program's data, the stack, and every register the
original leaves alone (its callers may count on it). A case the original itself can not stand is no case. A function passes without a difference and
with every condition seen both ways, or with the open ones listed in re/unreachable.csv (what can not happen; cases that go there do not count). Exit code 0 if all pass. Results: re/verified.csv.
"""
import collections, csv, os, pathlib, random, re, struct, sys, time
from concurrent.futures import ProcessPoolExecutor
import pefile
from unicorn import UC_HOOK_CODE, UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE
from unicorn.x86_const import UC_X86_REG_EIP, UC_X86_REG_FP0, UC_X86_REG_FPSW
from brief import MD, IMG, ROWS, offset
from survey import ROOT
DLL, SOURCES = ROOT / "build" / os.environ.get("PVZRE_BUILD", "x86") / "bin/Release/pvzre.dll", ROOT / "src/pvzre"
AT = 0x30000000  # where our DLL lies in the emulator
REGISTERS = ("eax", "ebx", "ecx", "edx", "esi", "edi", "ebp")
LINE = re.compile(r"^REPLACE(?:_VOID)?\((0x[0-9A-Fa-f]+), (\d+), (\w+), ([\w, ]+)\)", re.M)

def functions():
    """address -> (name, bytes taken off the stack, places, result type, [(type, name)], source file) from the sources."""
    out = {}
    for path in sorted(SOURCES.rglob("*.cpp")):
        s = path.read_text(encoding="utf-8")
        for m in LINE.finditer(s):
            address, pops, name, places = int(m[1], 16), int(m[2]), m[3], m[4].replace(" ", "").split(",")
            d = re.search(rf"^([\w:]+\*?) {name}\(([^)]*)\)", s, re.M)
            if not d: raise SystemExit(f"{path.name}: no declaration of {name} at the start of a line")
            args = [tuple(re.sub(r"\s*/\*.*?\*/", "", a).strip().rsplit(" ", 1)) for a in d[2].split(",") if a.strip()]
            if len(args) != len(places): raise SystemExit(f"{name}: {len(args)} arguments, {len(places)} places")
            out[address] = name, pops, places, d[1], args, path.relative_to(SOURCES).as_posix()
    return out

class Dll:
    """Our DLL as the loader would lay it out, without starting it."""
    def __init__(self):
        pe = pefile.PE(str(DLL)); pe.relocate_image(AT); self.image = pe.get_memory_mapped_image(); self.size = (len(self.image) + 0xFFFF) & ~0xFFF
        table = next(e.address for e in pe.DIRECTORY_ENTRY_EXPORT.symbols if e.name == b"pvzre_table"); u32 = lambda a: struct.unpack_from("<I", self.image, a - AT)[0]
        first, last = u32(AT + table), u32(AT + table + 4); self.entries = {u32(a): u32(a + 8) for a in range(first + 12, last, 4) if 0x401000 <= u32(a) < 0x6D5000 and AT <= u32(a + 8) < AT + self.size}
    def load(self, m): m.u.mem_map(AT, self.size); m.write(AT, self.image)

def code(address):
    """Instructions of one of the original's functions."""
    return list(MD.disasm(IMG[offset(address):offset(address) + int(ROWS[address]["size"])], address))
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
    def __init__(self, level=33):
        from world import World
        self.m = m = World(level=level); m.begin(); self.dll = Dll(); self.dll.load(m)
        for c, r, k in ((0, 0, 0), (1, 0, 1), (2, 1, 5), (3, 2, 16), (3, 2, 7), (4, 3, 19), (0, 4, 9), (1, 5, 41), (5, 1, 17), (6, 0, 3), (2, 4, 30)): m.add_plant(c, r, k)
        for i, k in enumerate((0, 2, 4, 7, 11, 12, 22, 25)): m.add_zombie(k, i % 6)
        for i, k in enumerate((1, 2, 4, 5, 16)): m.call(0x40CB10, 300 + 40 * i, 200, k, 3, ecx=m.board) if 0 else None
        m.step(40); pools = m.board
        self.places = {"Board*": [m.board], "App*": [m.app], "Player*": [m.user], "Garden*": [m.garden], "Challenge*": [m.u32(m.board + 0x178)], "Plant*": m.plants(), "Zombie*": m.zombies(), "Projectile*": self.fill(0xE0, 0x94), "Coin*": self.fill(0xFC, 0xD8), "Mower*": self.fill(0x118, 0x48), "GridItem*": self.fill(0x134, 0xEC)}
        spare = m.alloc(0x1000); rnd = m.alloc(0x1000); m.call(0x5FD530, 1234, ecx=rnd)  # room for results and lists; a generator of its own
        self.places |= {f"Pool<{k}>*": [m.board + at] for k, at in (("Zombie", 0xA8), ("Plant", 0xC4), ("Projectile", 0xE0), ("Coin", 0xFC), ("Mower", 0x118), ("GridItem", 0x134))}
        self.places |= {"Hand*": [m.u32(m.board + 0x150)], "Message*": [m.u32(m.board + 0x158)], "Bank*": [m.u32(m.board + 0x15C)], "Intro*": [m.u32(m.board + 0x174)], "Packet*": [m.u32(m.board + 0x15C) + 0x28 + 0x50 * i for i in range(6)], "PlantsOn*": [spare], "WavePlan*": [spare], "Hit*": [spare], "Square*": [spare], "Random*": [rnd]}
        fields = m.alloc(0x400); kinds = random.Random(5)  # match three: a mixed field, one with gaps; room for numbers; the plants of the garden
        for i in range(108): m.put(fields + 4 * i, kinds.choice((0, 3, 5, 8, 29, 31)) if i < 54 or kinds.random() < .8 else -1)
        for i in range(4): m.put(m.user + 0x388 + 0x58 * i, (38, 8, 16, 0)[i], i % 4, i, i % 4); m.put(m.user + 0x388 + 0x58 * i + 0x24, i, 1, 4)
        self.places |= {"MatchField*": [fields, fields + 216], "int*": [fields + 0x200, fields + 0x240], "PottedPlant*": [m.user + 0x388 + 0x58 * i for i in range(4)]}
        effects = m.u32(m.app + 0x940); pool = m.u32(effects + 8); block, used = m.u32(pool), m.u32(pool + 4)
        self.places["Animation*"] = [block + 160 * i for i in range(used) if m.u32(block + 160 * i + 0x9C) >> 16][:12]; self.ids = [m.u32(a + n) for kind, n in (("Zombie*", 0x164), ("Plant*", 0x148), ("Animation*", 0x9C)) for a in self.places[kind]]
        m.put(0x7E51A4, 1)  # the processor has SSE2: numbers too large for a whole number become 0x80000000, as in the game
        self.outside = []  # what was called of the parts that are absent in the emulator (pictures, sound, Windows), in order
        for at, act in list(m.actions.items()): m.actions[at] = lambda x, at=at, act=act: (self.outside.append(f"{at:#x}"), act(x))[1]
        self.scratch = m.alloc(0x100); self.low, self.free, self.end = self.heap(), m.top, m.top + 0x40000;  # what a function allocates lies between free and end
        self.pages = set(); self.read = {}
        self.base = {p: m.read(p << 12, 4096) for a, n in ((0, 0x1000), (0x71F000, 0xC8000), (self.low, self.end - self.low)) for p in range(a >> 12, (a + n + 4095) >> 12)}
        def wrote(u, kind, address, size, value, data): self.pages.add(address >> 12); self.pages.add(address + size - 1 >> 12)
        m.u.hook_add(UC_HOOK_MEM_WRITE, wrote)
    def heap(self): import emulate; return emulate.HEAP
    def fill(self, head, size, n=4):
        """Records of a pool, live ones made by hand where the level has none: all zero but the id."""
        m = self.m; id_at = 0xD0 if size == 0xD8 else size - 4; block = m.u32(m.board + head); used = m.u32(m.board + head + 4); have = [block + size * i for i in range(used) if m.u32(block + size * i + id_at) >> 16]
        for i in range(used, max(used, n)): a = block + size * i; m.write(a, bytes(size)); m.put(a + id_at, 0x7000 + i << 16 | i); m.put(a, m.app, m.board); have.append(a)
        m.put(m.board + head + 4, max(used, n)); return have
    def note(self, u, kind, address, size, value, data):
        """What the original reads of the level, by the instruction that reads it."""
        if self.low <= address < self.end and size <= 4: self.read.setdefault(u.reg_read(UC_X86_REG_EIP), {})[address, size] = 1
    def poke(self, address, data): self.pages.add(address >> 12); self.pages.add(address + len(data) - 1 >> 12); self.m.write(address, data)
    def restore(self):
        """Puts back what was written. Returns the differences as {address: byte}."""
        out = {}
        for p in self.pages:
            x = self.base.get(p)
            if x is None: continue  # the stack, our own DLL
            y = self.m.read(p << 12, 4096)
            if x != y: out.update({(p << 12) + i: v for i, (u, v) in enumerate(zip(x, y)) if u != v}); self.m.write(p << 12, x)
        self.pages.clear(); return out
    def run(self, at, stack, regs, pops, limit=300_000):
        """(result, registers, differences) of one run, or the reason why it did not finish."""
        m = self.m; m.u.reg_write(UC_X86_REG_FPSW, 0); self.outside.clear(); m.sounds.clear(); m.top = self.free
        try: m.call(at, *stack, limit=limit, **regs)
        except (RuntimeError, MemoryError) as e: self.restore(); return None, str(e)
        top = (m.u.reg_read(UC_X86_REG_FPSW) >> 11) & 7; st0 = m.u.reg_read(UC_X86_REG_FP0) if top else None
        return {"eax": m.eax & 0xFFFFFFFF, "st0": st0, "regs": {r: getattr(m, r) & 0xFFFFFFFF for r in REGISTERS}, "esp": m.esp, "outside": list(self.outside) + list(m.sounds), "memory": self.restore()}, None

TRACKS = (0x6F2F28, 0x6FB5A8, 0x6F28D4, 0x6FB348, 0x6FB3BC, 0x6EE470, 0x6FBC38, 0x6F29C4, 0x6FB3EC)  # names of parts of animations, in the original's own data (const char*)
SECONDS = float(os.environ.get("PVZRE_SECONDS", 40))  # how long to look for ways not seen yet
SMALL = {"column": range(-1, 10), "row": range(-1, 7), "type": range(-1, 54), "kind": range(-1, 54), "x": range(-60, 860), "y": range(-60, 660), "amount": range(0, 400), "cost": range(0, 400), "wave": range(0, 30)}
def test(address, spec, cases, seed):
    name, pops, places, result, args, source = spec; b = BENCH; m = b.m; rng = random.Random(f"{seed} {name}"); RANDOM.seed(f"{seed} {name}"); entry = b.dll.entries.get(address)
    if not entry: return address, dict(name=name, source=source, error="not in the DLL: build it")
    lines = code(address); jumps = {y.address: (int(y.op_str, 16), y.address + y.size) for y in lines if JUMPS(y)}; seen = collections.Counter(); last = [None, False]
    def step(u, a, size, data):
        if last[0] is not None:
            seen[last[0], a] += 1
            if never and f"{last[0]:#x}->{a:#x}" in never: last[1] = True
        last[0] = a if a in jumps else None
    hook = m.u.hook_add(UC_HOOK_CODE, step, None, lines[0].address, lines[-1].address); m.u.ctl_flush_tb()
    exact = constants(address); numbers = sorted({v + d for v in exact for d in (-1, 0, 1)} | set(range(-1, 4))) + 4 * sorted(exact); reals = fractions(address); never = {w for n, w in EXCUSED if n == name}; b.read = {}; bad = []; done = skipped = 0; start = time.time()
    way = lambda: sum((a, t) in seen for a, ts in jumps.items() for t in ts); pokes_kept = []; ran = stuck = 0
    while ran < cases or (ran < 40 * cases and way() < 2 * len(jumps) and time.time() - start < SECONDS):
        ran += 1; regs = {r: rng.getrandbits(32) for r in REGISTERS}; stack = {}; pokes = {}
        for place, (kind, arg) in zip(places, args):
            kind = kind.replace("const ", "")
            if kind.endswith("**"): v = b.scratch; pool = b.places[kind[:-1]]; pokes[b.scratch, 4] = rng.choice([0, 0, *pool])
            elif kind == "Rect*": v = b.scratch
            elif kind == "char*": v = rng.choice(TRACKS)
            elif kind.endswith("*") and kind not in b.places: v = b.scratch + 0x20 * places.index(place); v = 0 if arg == "maybe" and rng.random() < .2 else v  # room for a result
            elif kind.endswith("*"): v = rng.choice(b.places[kind]); v = 0 if arg in ("target", "maybe") and rng.random() < .2 else v
            elif kind == "float": v = struct.unpack("<I", struct.pack("<f", rng.choice([rng.uniform(-100, 900), rng.choice(reals), float(rng.choice(numbers))])))[0]
            elif kind == "bool": v = rng.randrange(2)
            else: v = rng.choice([rng.choice(numbers), rng.choice(SMALL.get(arg, range(-2, 60)))])
            if place.startswith("s"): stack[int(place[1:])] = v & 0xFFFFFFFF
            else: regs[place] = v & 0xFFFFFFFF
        if pokes_kept and rng.random() < .7:  # go on from a case that found a new way: the same arguments (sometimes one other) and level
            old_regs, old_stack, old = rng.choice(pokes_kept[-4:] if rng.random() < .5 else pokes_kept); keep = rng.choice(places) if rng.random() < .3 and places else None
            for place in places:
                if place == keep: continue
                if place.startswith("s"): stack[int(place[1:])] = old_stack[int(place[1:])]
                else: regs[place] = old_regs[place]
            pokes = {**pokes, **old}
        readers = list(b.read); mine = [regs[p] if not p.startswith("s") else stack[int(p[1:])] for p, (k, _) in zip(places, args) if k.endswith("*")]
        for eip, (at, size) in [(e, near(b.read[e], mine)) for e in [rng.choice(readers) for _ in range(rng.choice((0, 1, 1, 2, 3, 5)))]] if readers else ():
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
        def put(): [b.poke(at, v.to_bytes(size, "little")) for (at, size), v in pokes.items()]
        words = [stack.get(i, 0) for i in range(max(stack, default=-1) + 1)]; before = way(); last[:] = None, False
        put(); reads = m.u.hook_add(UC_HOOK_MEM_READ, b.note) if ran < 40 or ran % 16 == 0 else None; want, why = b.run(address, words, regs, pops, 30_000 if stuck > 9 and ran % 4 else 300_000); reads is not None and m.u.hook_del(reads)
        stuck += want is None and "did not finish" in why  # one that often goes round for ever is mostly given up early
        if want is None or last[1]: skipped += 1; continue  # it can not stand this, or it can not happen
        if way() > before: pokes_kept.append((dict(regs), dict(stack), dict(pokes)))
        put(); last[0] = None; ways = dict(seen); got, why = b.run(entry, words, regs, pops, 900_000); seen.clear(); seen.update(ways); done += 1
        mask = {"bool": 0xFF, "void": 0, "float": 0, "double": 0}.get(result, 0xFFFFFFFF); wrong = []
        if got is None: wrong = [f"ours: {why}"]
        else:
            if (want["eax"] ^ got["eax"]) & mask: wrong.append(f"result {want['eax'] & mask:#x}, ours {got['eax'] & mask:#x}")
            if result in ("float", "double") and want["st0"] != got["st0"]: wrong.append(f"result {want['st0']}, ours {got['st0']}")
            if want["esp"] != got["esp"]: wrong.append(f"stack {want['esp'] - got['esp']} apart")
            wrong += [f"{r} not kept" for r in REGISTERS[result not in ("void", "float", "double"):] if want["regs"][r] == regs[r] != got["regs"][r]]
            if want["outside"] != got["outside"]: wrong.append(f"calls outside {want['outside'][:4]}, ours {got['outside'][:4]}")
            if want["memory"] != got["memory"]: at = sorted(a for a in want["memory"].keys() | got["memory"].keys() if want["memory"].get(a) != got["memory"].get(a)); wrong.append(f"memory at {', '.join(f'{a:#x}' for a in at[:4])}")
        if wrong: bad.append((f"({', '.join(f'{a[1]}={v:#x}' for a, v in zip(args, [stack[int(p[1:])] if p.startswith('s') else regs[p] for p in places]))}) with {{{', '.join(f'{a:#x}: {v:#x}' for (a, _), v in pokes.items())}}}", "; ".join(wrong)))
        if len(bad) >= 5: break
    m.u.hook_del(hook)
    left = [f"{a:#x}->{t:#x}" for a, ts in jumps.items() for t in ts if (a, t) not in seen]
    return address, dict(name=name, source=source, cases=done, skipped=skipped, bad=bad, ways=2 * len(jumps), left=left, seconds=time.time() - start)
def excused():
    path = ROOT / "re/unreachable.csv"
    out = {}
    for r in csv.DictReader(path.read_text(encoding="utf-8").splitlines()):
        if ".." not in r["way"]: out[r["function"], r["way"]] = r["reason"]; continue
        first, last = (int(x, 16) for x in r["way"].split("..")); a = next(a for a, x in ROWS.items() if x["name"] == r["function"])  # every jump from first to last, both ways
        for y in code(a):
            if first <= y.address <= last and JUMPS(y): out.update({(r["function"], f"{y.address:#x}->{t:#x}"): r["reason"] for t in (int(y.op_str, 16), y.address + y.size)})
    return out
def near(places, mine):
    """One of the places an instruction has read; preferably in a record that is an argument of this case."""
    places = list(places); own = [p for p in places if any(0 <= p[0] - a < 0x168 for a in mine)] if RANDOM.random() < .7 else []
    return RANDOM.choice(own or places)
RANDOM = random.Random(1)
def ready(): global BENCH, EXCUSED; EXCUSED = excused(); BENCH = Bench()
def job(x): return test(*x)

def main():
    a = sys.argv[1:]; value = lambda k, d: int(a.pop(a.index(k) + 1)) if k in a else d; cases, seed = value("--cases", 400), value("--seed", 1); show = "--show" in a; parts = [x for x in a if not x.startswith("--")]
    all_ = functions(); chosen = {k: v for k, v in all_.items() if not parts or any(p.lower() in v[0].lower() or p in v[5] for p in parts)}; excuses = excused()
    results = {}; start = time.time()
    with ProcessPoolExecutor(min(int(os.environ.get("PVZRE_JOBS", 10)), max(1, len(chosen) // 2)), initializer=ready) as pool:
        for address, r in pool.map(job, [(k, v, cases, seed) for k, v in chosen.items()]):
            r["left"] = [w for w in r.get("left", ()) if (r["name"], w) not in excuses]; r["ok"] = not r.get("error") and not r["bad"] and not r["left"] and r["cases"] > 0; results[address] = r
            if show or not r["ok"]:
                print(f"{'ok  ' if r['ok'] else 'FAIL'} {address:#x} {r['name']}: " + (r.get("error") or f"{r['cases']} cases, {r['skipped']} left out, {r['ways'] - len(r['left'])} of {r['ways']} ways, {r['seconds']:.0f} s" + (f"; never {', '.join(r['left'][:6])}" if r["left"] else "")), flush=True)
                for case, why in r.get("bad", ())[:2]: print(f"       {why}\n         {case[:300]}")
    good = sum(r["ok"] for r in results.values()); print(f"{len(results)} functions, {good} the same as the original, {len(results) - good} not; {sum(r.get('cases', 0) for r in results.values()):,} cases, {time.time() - start:.0f} s")
    if not parts:
        with (ROOT / "re/verified.csv").open("w", encoding="utf-8", newline="") as f:
            w = csv.writer(f, lineterminator="\n"); w.writerow(("address", "name", "source", "ok", "ways")); w.writerows((f"{k:#010x}", r["name"], r["source"], int(r["ok"]), r.get("ways", 0)) for k, r in sorted(results.items()))
    return good != len(results)
if __name__ == "__main__": sys.exit(main())
