#!/usr/bin/env python3
"""Our functions (src/pvzre, build/x86/bin/Release/pvzre.dll) against the original's, both in the emulator, on the same emulated level.

  python tools/emutest.py [part of a name or file ...] [--cases 400] [--seed 1] [--show]

Every case starts from the same level. The arguments are made up from our declaration (a Plant* is one of the level's plants, a row a small number ...);
what the function reads of the level is overwritten with numbers that its own code compares with, so the cases find their way into every branch.
Then the original and ours run, and must agree in: the result, every byte of the level and of the program's data, the stack, and every register the
original leaves alone (its callers may count on it). A case the original itself can not stand is no case. A function passes without a difference and
with every condition seen both ways, or with the open ones listed in re/unreachable.csv. Exit code 0 if all pass. Results: re/verified.csv.
"""
import collections, csv, pathlib, random, re, struct, sys, time
from concurrent.futures import ProcessPoolExecutor
import pefile
from unicorn import UC_HOOK_CODE, UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE
from unicorn.x86_const import UC_X86_REG_EIP, UC_X86_REG_FP0, UC_X86_REG_FPSW
from brief import MD, IMG, ROWS, offset
from survey import ROOT
DLL, SOURCES = ROOT / "build/x86/bin/Release/pvzre.dll", ROOT / "src/pvzre"
AT = 0x30000000  # where our DLL lies in the emulator
REGISTERS = ("eax", "ebx", "ecx", "edx", "esi", "edi", "ebp")
LINE = re.compile(r"^REPLACE\((0x[0-9A-Fa-f]+), (\d+), (\w+), ([\w, ]+)\)", re.M)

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
        self.places = {"Board*": [m.board], "App*": [m.app], "Player*": [m.user], "Challenge*": [m.u32(m.board + 0x178)], "Plant*": m.plants(), "Zombie*": m.zombies(), "Projectile*": self.fill(0xE0, 0x94), "Coin*": self.fill(0xFC, 0xD8), "Mower*": self.fill(0x118, 0x48), "GridItem*": self.fill(0x134, 0xEC)}
        self.scratch = m.alloc(0x100); self.low, self.end = self.heap(), m.top + 0x10000; m.top = self.end; self.pages = set(); self.read = {}
        self.base = {p: m.read(p << 12, 4096) for a, n in ((0x71F000, 0xC8000), (self.low, self.end - self.low)) for p in range(a >> 12, (a + n + 4095) >> 12)}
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
    def run(self, at, stack, regs, pops):
        """(result, registers, differences) of one run, or the reason why it did not finish."""
        m = self.m; m.u.reg_write(UC_X86_REG_FPSW, 0)
        try: m.call(at, *stack, limit=300_000, **regs)
        except RuntimeError as e: self.restore(); return None, str(e)
        top = (m.u.reg_read(UC_X86_REG_FPSW) >> 11) & 7; st0 = m.u.reg_read(UC_X86_REG_FP0) if top else None
        return {"eax": m.eax & 0xFFFFFFFF, "st0": st0, "regs": {r: getattr(m, r) & 0xFFFFFFFF for r in REGISTERS}, "esp": m.esp, "memory": self.restore()}, None

SMALL = {"column": range(-1, 10), "row": range(-1, 7), "type": range(-1, 54), "kind": range(-1, 54), "x": range(-60, 860), "y": range(-60, 660), "amount": range(0, 400), "cost": range(0, 400), "wave": range(0, 30)}
def test(address, spec, cases, seed):
    name, pops, places, result, args, source = spec; b = BENCH; m = b.m; rng = random.Random(f"{seed} {name}"); entry = b.dll.entries.get(address)
    if not entry: return address, dict(name=name, source=source, error="not in the DLL: build it")
    lines = code(address); jumps = {y.address: (int(y.op_str, 16), y.address + y.size) for y in lines if JUMPS(y)}; seen = collections.Counter(); last = [None]
    def step(u, a, size, data):
        if last[0] is not None: seen[last[0], a] += 1
        last[0] = a if a in jumps else None
    hook = m.u.hook_add(UC_HOOK_CODE, step, None, lines[0].address, lines[-1].address); m.u.ctl_flush_tb()
    numbers = sorted({v + d for v in constants(address) for d in (-1, 0, 1)} | set(range(-1, 4))); b.read = {}; bad = []; done = skipped = 0; start = time.time()
    way = lambda: sum((a, t) in seen for a, ts in jumps.items() for t in ts); pokes_kept = []; ran = 0
    while ran < cases or (ran < 12 * cases and way() < 2 * len(jumps) and time.time() - start < 40):
        ran += 1; regs = {r: rng.getrandbits(32) for r in REGISTERS}; stack = {}; pokes = {}
        for place, (kind, arg) in zip(places, args):
            kind = kind.replace("const ", "")
            if kind.endswith("**"): v = b.scratch; pool = b.places[kind[:-1]]; pokes[b.scratch, 4] = rng.choice([0, 0, *pool])
            elif kind.endswith("*"): v = rng.choice(b.places[kind]); v = 0 if arg in ("target", "maybe") and rng.random() < .2 else v
            elif kind == "float": v = struct.unpack("<I", struct.pack("<f", rng.choice([rng.uniform(-100, 900), float(rng.choice(numbers))])))[0]
            elif kind == "bool": v = rng.randrange(2)
            else: v = rng.choice([rng.choice(numbers), rng.choice(SMALL.get(arg, range(-2, 60)))])
            if place.startswith("s"): stack[int(place[1:])] = v & 0xFFFFFFFF
            else: regs[place] = v & 0xFFFFFFFF
        if pokes_kept and rng.random() < .6: pokes.update(rng.choice(pokes_kept))
        readers = list(b.read.values())
        for at, size in [rng.choice(list(rng.choice(readers))) for _ in range(rng.choice((0, 1, 1, 2, 3, 5)))] if readers else ():
            old = int.from_bytes(m.read(at, size), "little")
            if size == 4 and b.low <= old < b.end:  # a pointer stays, or is missing
                if rng.random() < .1: pokes[at, size] = 0
                continue
            pokes[at, size] = rng.choice(numbers) & (1 << 8 * size) - 1 if size > 1 else rng.choice((0, 1))
        def put(): [b.poke(at, v.to_bytes(size, "little")) for (at, size), v in pokes.items()]
        words = [stack.get(i, 0) for i in range(max(stack, default=-1) + 1)]; before = way(); last[0] = None
        put(); reads = m.u.hook_add(UC_HOOK_MEM_READ, b.note) if ran < 40 or ran % 16 == 0 else None; want, why = b.run(address, words, regs, pops); reads is not None and m.u.hook_del(reads)
        if want is None: skipped += 1; continue
        if way() > before: pokes_kept.append(dict(pokes))
        put(); last[0] = None; ways = dict(seen); got, why = b.run(entry, words, regs, pops); seen.clear(); seen.update(ways); done += 1
        mask = {"bool": 0xFF, "void": 0, "float": 0, "double": 0}.get(result, 0xFFFFFFFF); wrong = []
        if got is None: wrong = [f"ours: {why}"]
        else:
            if (want["eax"] ^ got["eax"]) & mask: wrong.append(f"result {want['eax'] & mask:#x}, ours {got['eax'] & mask:#x}")
            if result in ("float", "double") and want["st0"] != got["st0"]: wrong.append(f"result {want['st0']}, ours {got['st0']}")
            if want["esp"] != got["esp"]: wrong.append(f"stack {want['esp'] - got['esp']} apart")
            wrong += [f"{r} not kept" for r in REGISTERS[1:] if want["regs"][r] == regs[r] != got["regs"][r]]
            if want["memory"] != got["memory"]: at = sorted(a for a in want["memory"].keys() | got["memory"].keys() if want["memory"].get(a) != got["memory"].get(a)); wrong.append(f"memory at {', '.join(f'{a:#x}' for a in at[:4])}")
        if wrong: bad.append((f"({', '.join(f'{a[1]}={v:#x}' for a, v in zip(args, [stack[int(p[1:])] if p.startswith('s') else regs[p] for p in places]))}) with {{{', '.join(f'{a:#x}: {v:#x}' for (a, _), v in pokes.items())}}}", "; ".join(wrong)))
        if len(bad) >= 5: break
    m.u.hook_del(hook)
    left = [f"{a:#x}->{t:#x}" for a, ts in jumps.items() for t in ts if (a, t) not in seen]
    return address, dict(name=name, source=source, cases=done, skipped=skipped, bad=bad, ways=2 * len(jumps), left=left, seconds=time.time() - start)
def ready(): global BENCH; BENCH = Bench()
def job(x): return test(*x)

def main():
    a = sys.argv[1:]; value = lambda k, d: int(a.pop(a.index(k) + 1)) if k in a else d; cases, seed = value("--cases", 400), value("--seed", 1); show = "--show" in a; parts = [x for x in a if not x.startswith("--")]
    all_ = functions(); chosen = {k: v for k, v in all_.items() if not parts or any(p.lower() in v[0].lower() or p in v[5] for p in parts)}; ROOT_CSV = ROOT / "re/unreachable.csv"
    excused = {(r["function"], r["way"]): r["reason"] for r in csv.DictReader(ROOT_CSV.read_text(encoding="utf-8").splitlines())} if ROOT_CSV.exists() else {}
    results = {}; start = time.time()
    with ProcessPoolExecutor(min(10, max(1, len(chosen) // 2)), initializer=ready) as pool:
        for address, r in pool.map(job, [(k, v, cases, seed) for k, v in chosen.items()]):
            r["left"] = [w for w in r.get("left", ()) if (r["name"], w) not in excused]; r["ok"] = not r.get("error") and not r["bad"] and not r["left"] and r["cases"] > 0; results[address] = r
            if show or not r["ok"]:
                print(f"{'ok  ' if r['ok'] else 'FAIL'} {address:#x} {r['name']}: " + (r.get("error") or f"{r['cases']} cases, {r['skipped']} left out, {r['ways'] - len(r['left'])} of {r['ways']} ways, {r['seconds']:.0f} s" + (f"; never {', '.join(r['left'][:6])}" if r["left"] else "")), flush=True)
                for case, why in r.get("bad", ())[:2]: print(f"       {why}\n         {case[:300]}")
    good = sum(r["ok"] for r in results.values()); print(f"{len(results)} functions, {good} the same as the original, {len(results) - good} not; {sum(r.get('cases', 0) for r in results.values()):,} cases, {time.time() - start:.0f} s")
    if not parts:
        with (ROOT / "re/verified.csv").open("w", encoding="utf-8", newline="") as f:
            w = csv.writer(f, lineterminator="\n"); w.writerow(("address", "name", "source", "ok", "ways")); w.writerows((f"{k:#010x}", r["name"], r["source"], int(r["ok"]), r.get("ways", 0)) for k, r in sorted(results.items()))
    return good != len(results)
if __name__ == "__main__": sys.exit(main())
