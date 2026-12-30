"""Bench for the copies of the library's strings, arrays, lists and maps (framework/containers/container_*.cpp): small filled ones of every kind of record.

A test here is made by its own loop, not by the one of emutest.py: containers have no level around them, and random numbers written over their links only break them. Every argument
is built from its type and its name in our declaration. Compared are the same things: result, memory, stack, registers the original keeps, and the order of every
block asked for and given back. An error of the library (a text too long, a place that belongs elsewhere) ends the run of both; that both end so, and with
what in memory, is compared too: such ways count as seen.
"""
import collections, os, random, re, struct, time
from unicorn import UC_HOOK_CODE
from survey import IMG
import emulists, emusmall, emutrees
from brief import CALLS, MD, ROWS, offset

PREFIX = "game/container_"
SIZES = {"Byte": 1, "char16_t": 2, "int": 4, "Address": 4, "double": 8, "Overlay": 8, "TexturePiece": 12, "Colour": 16, "AwardEntry": 24, "String": 28}  # the records of the arrays
VECTORS = {"Byte": "Byte", "Letter": "char16_t", "Int": "int", "Address": "Address", "Double": "double", "Overlay": "Overlay", "Piece": "TexturePiece", "Colour": "Colour", "Entry": "AwardEntry", "String": "String"}
PLACES = {("StringVector" if k == "String" else k) + "Place": t for k, t in VECTORS.items()}
WORDS = {"double": 2, "String": 7, "WideString": 7, "TextPlace": 2, "WidePlace": 2, "Overlay": 2, "TexturePiece": 3, "Colour": 4, **dict.fromkeys(PLACES, 2), **emutrees.WORDS, **emulists.WORDS, **emusmall.WORDS}  # what an argument that is no address takes on the stack
SECONDS = float(os.environ.get("PVZRE_SECONDS", 40)); STOP = 0x0EFF0000
ERRORS = {0x68EA67: "too long", 0x68EA9F: "place wrong", 0x6A05B2: "place invalid", 0x6A7576: "thrown"}
PIECE = re.compile(r"^(String_40aa23|FunctionEnd|FunctionCatch|\w+_InsertPart|String_(GrowCatch|ReallocateEnd|GrowFailed)|WideString_Grow(Catch|Failed)|Strings_(InsertCatch|FillFailed|MoveFailed)|Vector_447940|TextList_NodeFailed|Vector24_GrowFailed)")
LOW = 0x200000  # room below the program, where a stack may lie in the game
R32 = ("eax", "ebx", "ecx", "edx", "esi", "edi", "ebp")

ORDER = sorted(ROWS); NEXT = dict(zip(ORDER, ORDER[1:]))
def whole(address):
    """All instructions that can be reached from a function's start, also in its pieces behind; the paths of the error handling are not reached."""
    end = NEXT[address]
    while PIECE.match(ROWS[end]["name"]): end = NEXT[end]
    seen, todo = {}, [address]
    while todo:
        a = todo.pop()
        while address <= a < end and a not in seen:
            y = next(MD.disasm(IMG[offset(a):offset(a) + 16], a), None)
            if y is None: break
            seen[a] = y
            if y.mnemonic[0] == "j" and y.op_str.startswith("0x"): todo.append(int(y.op_str, 16))
            if y.mnemonic in ("jmp", "ret", "int3"): break
            a += y.size
    return [seen[a] for a in sorted(seen)]
JUMPS = lambda y: y.mnemonic[0] == "j" and y.mnemonic != "jmp"

def checks(specs):
    """Ways that can not be gone, by the shape of the code around them."""
    out = {}
    for a, spec in specs.items():
        if not spec[5].startswith(PREFIX): continue
        lines = whole(a)
        for i, y in enumerate(lines):
            if not JUMPS(y): continue
            back = lines[max(0, i - 4):i]; to = int(y.op_str, 16); ahead = y.address + y.size
            if back and back[-1].mnemonic == "xor" and len(set(back[-1].op_str.split(", "))) == 1:
                out[spec[0], f"{y.address:#x}->{(to if y.mnemonic == 'jne' else ahead):#x}"] = "the compiler's constant: register set to 0 right before"
            if back and back[-1].mnemonic == "cmp" and len(set(back[-1].op_str.split(", "))) == 1 and y.mnemonic in ("je", "jne"): out[spec[0], f"{y.address:#x}->{(ahead if y.mnemonic == 'je' else to):#x}"] = "the compiler's constant: a register held against itself"
            fixed = lambda z: re.fullmatch(r"(\S+|dword ptr \[ebp - \w+\]), (0x\w+|\d+)", z.op_str) if z.mnemonic == "mov" else None
            if len(back) > 1 and (f := fixed(back[-2])) and (back[-1].mnemonic, back[-1].op_str) in (("test", f"{f[1]}, {f[1]}"), ("cmp", f"{f[1]}, 0")) and y.mnemonic in ("je", "jbe", "jne", "ja"):  # a constant, held against 0
                goes = (int(f[2], 0) == 0) == (y.mnemonic in ("je", "jbe")); out[spec[0], f"{y.address:#x}->{(ahead if goes else to):#x}"] = "the compiler's constant: set right before"
            if back and back[-1].mnemonic in ("test", "cmp") and back[-1].op_str.startswith("eax, e") and any(z.mnemonic == "call" and z.op_str == "0x69fd92" for z in back) and y.mnemonic in ("je", "jne"):
                out[spec[0], f"{y.address:#x}->{(to if y.mnemonic == 'je' else ahead):#x}"] = "asking for memory never answers 0, it ends in an error"
            if len(back) > 1 and back[-2].mnemonic == "xor" and back[-1].mnemonic == "and" and back[-1].op_str.endswith(", 1") and y.mnemonic == "je": out[spec[0], f"{y.address:#x}->{ahead:#x}"] = "the compiler's constant: the record is taken down without its block, which goes right after"
            if any(z.op_str == "0x407270" for z in lines[max(0, i - 5):i]) and back[-1].mnemonic == "cmp" and back[-1].op_str.endswith("], 0") and y.mnemonic == "je": out[spec[0], f"{y.address:#x}->{to:#x}"] = "the address of a part of a new block is never 0"
        fixed_ways = {w for (n, w), why in out.items() if n == spec[0] and why.startswith("the compiler's constant")}
        if fixed_ways:  # what lies only behind such a way
            after = {y.address: ([] if y.mnemonic in ("ret", "int3") else [int(y.op_str, 16)] if y.mnemonic == "jmp" and y.op_str.startswith("0x") else [int(y.op_str, 16), y.address + y.size] if JUMPS(y) else [y.address + y.size]) for y in lines}; met, todo = set(), [a]
            while todo:
                if (at := todo.pop()) not in met and at in after: met.add(at); todo += [t for t in after[at] if f"{at:#x}->{t:#x}" not in fixed_ways]
            out.update({(spec[0], f"{y.address:#x}->{t:#x}"): "only behind a way the compiler's constant closes" for y in lines if JUMPS(y) and y.address not in met for t in after[y.address]})
        jumps = [y for y in lines if JUMPS(y)]; excuse = lambda y, goes, why: out.setdefault((spec[0], f"{y.address:#x}->{(int(y.op_str, 16) if goes else y.address + y.size):#x}"), why); looked = {"Find": 1, "FindOrAdd": 1, "Locate": 1}.get(spec[0].rsplit("_", 1)[-1], 0); seen = collections.Counter()
        for x, y, z in zip(lines, lines[1:], lines[2:]):  # the same container held against 0 again
            if x.mnemonic == "cmp" and x.op_str.endswith("], 0") and y.mnemonic == "jne" and z.mnemonic == "call" and z.op_str == "0x6a05b2":
                if seen[x.op_str] or looked: excuse(y, False, "the same container was looked at right before, and without one the game had ended")
                seen[x.op_str] += 1
        if re.search("_(NewNode|NewRedNode|NewHead)(Again|Third)?$", spec[0]):
            for x, y in zip(lines, lines[1:]):
                if y.mnemonic == "je" and x.mnemonic in ("test", "cmp") and "[" not in x.op_str: excuse(y, True, "neither a new block nor a part of it lies at address 0")
        if spec[0].endswith("_Previous") and (len(jumps) == 10 or len(jumps) == 9): excuse(jumps[-1], False, "the way up from a node never ends at the head itself")
        if lines[min(1, len(lines) - 1)].op_str != "ebp, esp": continue
        if spec[0].endswith(("Map_Previous", "Set_Previous")) and len(jumps) == 8: excuse(jumps[-1], False, "the way up from a node never ends at the head itself")
        if spec[0].endswith(("Map_Erase", "Set_Erase")) and len(jumps) in (33, 34):
            for i in (9, 12): excuse(jumps[i], False, "a node that is alone below another has none below it: the ways down would not be as long")
            for i in (22, 27): excuse(jumps[i], False, "the other side was as long as this one with its black node, so there is a node")
        if spec[0].startswith("RoomOf1_"): excuse(jumps[1], False, "so many bytes always fit")
    return out

class Containers:
    """Stand-ins and room, on a level of its own."""
    def __init__(self, b):
        self.b, self.m = b, b.m; m = b.m; self.arena = m.top; m.top += 0x20000; b.free = m.top; b.end = b.free + 0x40000
        for p in range(b.low >> 12, b.end + 4095 >> 12): b.base.setdefault(p, m.read(p << 12, 4096))
        m.u.mem_map(LOW, 0x4000); b.base.update({LOW + i >> 12: bytes(4096) for i in range(0, 0x4000, 4096)})
        self.head = m.read(0, 4)
        for a, text in ERRORS.items(): m.replace(a, lambda x, text=text: self.stop(text))
        def new(x):
            n = x.arg(0)
            if n > 0x20000: self.stop(f"no memory for {n:#x}")
            else: b.outside.append(f"new {n:#x}"); x.ret(x.alloc(max(n, 1)))
        for a in (0x69FD92, 0x68EAD7): m.replace(a, new)
        for a in (0x69FD0A, 0x6A00DB): m.replace(a, lambda x: (b.outside.append(f"free {x.arg(0):#x}"), x.ret(0)))
        emulists.stand_ins(m, b.outside.append)
    def stop(self, text):
        """The library ends here with an error: so does the run."""
        x = self.m; self.b.outside.append(text); x.write(0, self.head); x.set(**{r: 0 for r in R32}); x.set(esp=0x0F0FE000, eip=STOP)

LETTERS = {"NoCase": "abAB \xe9", "ToUpper": "azAZ\xe9 {`", "ToLower": "azAZ\xe9 [@", "Trim": "  \tab", "ToInteger": "0123456789", "ToDouble": "0123456789", "ReplaceChars": "ab\r"}
class Case:
    """One case under construction: what is in memory before the run, and what was made so far, by type."""
    def __init__(self, bench, rng, name):
        self.bench, self.rng, self.name, self.at, self.low, self.memory, self.made = bench, rng, name, bench.arena, LOW, [], collections.defaultdict(list)
        self.letters = next((v for k, v in LETTERS.items() if k in name), rng.choice(("ab", "ab", "abc\xe9", "aB\x80\xff")))
    # memory
    def room(self, n, low=False):
        n = n + 31 & ~15
        if low: a = self.low; self.low += n
        else: a = self.at; self.at += n
        return a
    def put(self, a, *words): self.memory.append((a, struct.pack(f"<{len(words)}I", *(w & 0xFFFFFFFF for w in words)))); return a
    def bytes(self, a, data): self.memory.append((a, bytes(data))); return a
    def junk(self, n, low=False): return self.bytes(self.room(n, low), self.rng.randbytes(n))
    def yes(self, chance): return self.rng.random() < chance
    def of(self, kind): return self.rng.choice(self.made[kind]) if self.made[kind] else 0
    # texts
    def word(self, wide=False):
        r = self.rng; n = r.choice((0, 1, 2, 3, 5, 7, 8, 9, 14, 15, 16, 17, 20, 30, 40))
        if "ToInteger" in self.name or "ToDouble" in self.name:
            s = r.choice(("", "", "", "-", "0x", "-0x", "0X", "1x")) + "".join(r.choice(r.choice(("0123456789", "0123456789", "0123456789abcdefABCDEF.", "/:@G`gxX.-"))) for _ in range(r.choice((0, 1, 1, 2, 4, 9))))
            if self.yes(.3): s = r.choice(("0x", "0X", "-1.", "3.", "12")) + "".join(r.choice("0123456789abcdefABCDEF" if self.yes(.6) else "0123456789") for _ in range(r.randrange(6)))
        else: s = "".join(r.choice(self.letters) for _ in range(n))
        if wide: s = "".join(chr(r.randrange(0x100, 0x10000)) if self.yes(.05) else c for c in s)
        return s
    def encode(self, s, wide): return struct.pack(f"<{len(s)}H", *map(ord, s)) if wide else s.encode("latin1")
    def string(self, wide=False, at=None, text=None):
        """A filled text, short or long, with more room than it needs or not."""
        r = self.rng; s = self.word(wide) if text is None else text; size = 2 if wide else 1; inside = 16 // size; a = at or self.room(0x1C, self.yes(.2)); room = r.choice((0, 0, inside, inside + 7, 48))
        self.bytes(a, r.randbytes(0x14)); data = self.encode(s, wide)
        if len(s) >= inside or room >= inside:
            capacity = max(len(s), room, inside); block = self.room((capacity + 1) * size, self.yes(.1)); self.bytes(block, r.randbytes((capacity + 1) * size)); self.bytes(block, data + bytes(size)); self.put(a + 4, block)
        else: capacity = inside - 1; block = a + 4; self.bytes(a + 4, data + bytes(size))
        length = len(s)
        if self.yes(.06) and re.search("_(Append|Insert|Add|Assign|Replace)", self.name) and not re.search("(Map|Set|List)_", self.name): length = r.choice((0xFFFFFFFF, 0xFFFFFFF9, 0xFFFFFFFE))  # as long as a text can get, for the errors
        if self.yes(.2) and re.search("_(Reallocate|Grow)$", self.name): capacity = r.choice((0xC0000000, 0xFFFFFFFE, 0x7FFFFFFE, 0x60000000))
        self.put(a + 0x14, length, capacity); self.made["WideString*" if wide else "String*"].append(a); self.info = getattr(self, "info", {}); self.info[a] = (block, len(s), size); return a
    def words(self, a, n):
        """What will lie there."""
        data = bytearray(n * 4)
        for at, d in self.memory:
            for i, x in enumerate(d):
                if 0 <= at + i - a < len(data): data[at + i - a] = x
        return list(struct.unpack(f"<{n}I", data))
    def place(self, wide, arg):
        """A place in one of the texts, now and then a wrong one."""
        r = self.rng; kind = "WideString*" if wide else "String*"
        if self.yes(.03): return 0, 0
        if not self.made[kind]: self.string(wide)
        text = self.made[kind][0] if arg not in ("first", "behind") or "Transform" in self.name else self.made[kind][-1]
        if arg == "first" and "ReplaceBy" in self.name: text = self.string(wide)
        block, n, size = self.info[text]; before = getattr(self, "spot", {}).get(text, 0); i = r.randrange(before, n + 1) if arg in ("to", "behind") else r.randrange(n + 1); self.spot = {**getattr(self, "spot", {}), text: i}; at = block + size * i
        if self.yes(.04): at = 0
        if self.yes(.05): at = r.choice((block - 1, block + size * (n + 1), block + 100))
        if self.yes(.05): text = 0xFFFFFFFC
        elif self.yes(.03): text = 0
        elif self.yes(.03): text = self.string(wide)
        return text, at
    # arrays
    def number(self): return self.rng.choice((0, 1, 2, 3, 4, 6, 9))
    def record(self, kind, at):
        """One record of this kind; the numbers are such that a double is one."""
        if kind == "String": return self.string(at=at)
        return self.bytes(at, struct.pack("<d", self.rng.uniform(-9, 9)) if kind == "double" else self.rng.randbytes(SIZES[kind]))
    def run(self, kind, n, spare=0):
        """So many records one behind the other, room for others at both ends."""
        size = SIZES[kind]; a = self.room((n + spare + 12) * size) + 5 * size & ~15; self.bytes(a - 4 * size, self.rng.randbytes((n + spare + 9) * size)); [self.record(kind, a + i * size) for i in range(n)]; return a
    def vector(self, kind, full=None):
        r = self.rng; n = self.number(); spare = r.choice((0, 0, 1, 2, 5)); a = self.room(0x18); proxy = self.put(self.room(4), a); size = SIZES[kind]
        first = self.run(kind, n, spare) if n + spare or self.yes(.3) else 0; behind, room = first + n * size, first + (n + spare) * size
        if self.yes(.1) and re.search("_(Begin|End|MakePlace)$|(Entry|String)Vector_(AddLast|InsertOne)", self.name): behind = first - size
        if kind == "Byte" and self.yes(.05) and "Insert" in self.name and first: room = first + 0xC0000000; self.huge = 0xFFFFFFFF - n * self.yes(.7)
        if self.yes(.04): proxy = 0  # as it is where no memory was left for it
        self.put(a, proxy, r.getrandbits(32), r.getrandbits(32), first, behind, room); self.made["Vector " + kind].append(a); self.vectors = {**getattr(self, "vectors", {}), a: (proxy, first, n, size)}; return a
    def vector_place(self, kind, arg):
        """A place in the array under test; wrong ones where the original looks before it writes."""
        r = self.rng; proxy, first, n, size = self.vectors[self.made["Vector " + kind][0]]; low = getattr(self, "from_", 0); i = r.randrange(low, n + 1)
        if "EraseOne" in self.name: i = r.randrange(n) if n and self.yes(.9) else -1
        self.from_ = i if arg in ("from", "first") else 0; at = first + i * size
        if re.search("Erase$|EraseRange|MakePlace", self.name) and self.yes(.1): at = r.choice((first - size, first + (n + 1) * size))
        if "InsertOne" in self.name and self.yes(.1) or self.name == "AddressVector_EraseRange" and self.yes(.1): proxy = r.choice((0, first))
        return proxy, at
    def vector_argument(self, kind, arg):
        """For arrays and runs of records; nothing if it is something else."""
        r = self.rng; name = self.name; of = VECTORS.get(re.sub("(Vector|Range).*", "", name)); size = SIZES.get(of)
        if kind.endswith("Vector*"):
            if "Construct" in name and arg == "vector": return [self.junk(0x18)]
            if arg == "other" and self.yes(.1) and self.made["Vector " + of]: return [self.made["Vector " + of][0]]
            a = self.vector(of); return [0 if re.search("MakePlace|EraseRange|(Int|String)Vector_(Begin|End)$", name) and self.yes(.05) else a]
        if kind[:-1] in PLACES and kind[-1] == "*": return [self.junk(8)]
        if kind in PLACES:
            if not self.made["Vector " + of]: self.vector(of)
            return list(self.vector_place(of, arg))
        if of is None: return None
        if kind == of + "*" and arg == "record": return [self.vector_place(of, arg)[1]]
        if kind == of + "*" and arg == "value":
            if self.made["Vector " + of] and self.yes(.3) and (v := self.vectors[self.made["Vector " + of][0]])[2]: return [v[1] + v[3] * r.randrange(v[2])]
            return [self.record(of, self.room(size))]
        if arg in ("first", "from"): self.many = self.number(); self.start = self.run(of, self.many); return [self.start]
        if arg == "behind" or arg == "to" and "InsertRange" in name: return [self.start + size * self.many if not getattr(self, "huge", 0) else self.start + self.huge]
        if arg == "to": return [self.junk(size * 12)] if not hasattr(self, "start") else [self.start - size * r.choice((1, 2, 4)) if self.yes(.4) else self.run(of, self.many)]
        if arg == "toBehind": return [self.start + size * (self.many + r.choice((0, 1, 2, 4))) if self.yes(.4) else self.run(of, self.many) + size * self.many]
        if arg == "room":
            if self.yes(.1) and size > 8 or self.yes(.1) and of == "Overlay": self.alone = True
            if getattr(self, "alone", False) and not re.search("String(Range|Vector)_Move", name):
                if "Fill" not in name: self.many = 1; self.start = self.run(of, 1)
                return [0]
            if name == "StringRange_Move" and self.yes(.1): return [self.start]
            return [self.junk(size * 12)]
        if arg == "count" and "Range" in name: return [1 if getattr(self, "alone", False) else self.number()]
        if arg == "index": return [r.randrange(self.vectors[self.made["Vector " + of][0]][2] + 2)]
        if arg == "count":
            if getattr(self, "huge", 0): return [self.huge]
            return [r.choice((0xFFFFFFFF, 0xFFFFFFFF // size, 0xFFFFFFFF // size + 1, 0x7FFFFFFF)) if self.yes(.08) else self.number()]
        if kind == of and arg == "value": return self.words(self.record(of, self.room(size)), WORDS.get(of, 1))
        return None
    # an argument by type and name: its words
    def argument(self, kind, arg):
        r = self.rng
        if (made := emusmall.argument(self, re.sub(r"\s*const\s*(\*?)", r"\1", kind) if "const*" in kind else kind.replace("const ", ""), arg, PLACES)) is not None: return made
        kind = kind.replace("const ", ""); wide = kind.startswith(("Wide", "char16_t"))
        if kind == "void*" or arg == "void*": return [self.junk(8)]
        if arg == "isLeft": self.left_side = r.randrange(2); return [self.left_side | r.getrandbits(24) << 8]
        for makes in (emutrees, emulists):
            if (made := makes.argument(self, re.sub(r"\s*const\s*", "", kind), arg)): return made
        if re.match(r"[A-Z]\w*?(Vector|Range)_", self.name) and (made := self.vector_argument(re.sub(r"\s*const\s*", "", kind), arg)): return made
        if kind in ("String", "WideString"): a = self.string(wide); return self.words(a, 7)
        if kind in ("TextPlace", "WidePlace"): return self.place(wide, arg)
        if kind in ("String*", "WideString*"):
            if arg == "result" or arg == "text" and "Construct" in self.name or arg == "text" and re.search("_(Copy|FromC|Copy40aee0)$", self.name): return [self.junk(0x1C, self.yes(.2))]
            if arg == "text" and "MakePlace" in self.name: return [self.made[kind][0] if self.made[kind] and self.yes(.9) else 0]
            if arg == "other" and self.made[kind] and self.yes(.6 if "Replace" in self.name else .25): return [self.made[kind][0]]
            return [self.string(wide)]
        if kind in ("TextPlace*", "WidePlace*"):
            if arg == "result" or "MakePlace" in self.name or re.search("_(Begin|End)$", self.name): return [self.junk(8)]
            return [self.put(self.room(8), *self.place(wide, "to" if arg == "other" else arg))]
        if kind in ("char*", "char16_t*"):
            size = 2 if wide else 1; texts = self.made["WideString*" if wide else "String*"]
            if self.name in ("Memory_MoveSafe", "Memory_CopySafe", "WideMemory_CopySafe", "WideChar_Assign"): return [self.junk(0x80)]
            if arg == "letter" and "MakePlace" in self.name and not texts: self.string(wide)
            if arg == "letter" and "MakePlace" in self.name and self.yes(.7) and texts: block, n, size = self.info[texts[0]] if texts else (0, 0, 1); return [block + size * r.randrange(-1, n + 3)]
            if self.yes(.06) and re.search("PointsInside|MakePlace|(Assign|Append|Insert)Letters", self.name): self.length = 0; return [0]
            if arg == "behind": a = self.last; return [a + size * r.randrange(self.length + 1)]
            if texts and self.yes(.35) and arg != "wanted":
                block, n, size = self.info[texts[0]]; a = r.choice((block, block + size * r.randrange(n + 1), block - 4 * size)); self.last, self.length = a, n; self.length = max(0, block + size * n - a) // size
                return [a]
            s = self.word(wide).replace("\0", ""); a = self.room(len(s) * size + size, self.yes(.3)); self.bytes(a, self.encode(s, wide) + bytes(size)); self.last, self.length = a, len(s); return [a]
        if kind == "TextBehind16Bytes*": a = self.room(0x2C); self.string(at=a + 0x10); return [a]
        if kind == "NamedText*":
            if arg == "record": return [self.junk(0x38)]
            a = self.room(0x38); self.string(at=a); self.string(True, at=a + 0x1C); return [a]
        if kind in ("char", "char16_t"): return [r.choice(self.encode(self.letters, False)) | r.getrandbits(24) << 8 if not wide else ord(r.choice(self.letters)) | r.getrandbits(16) << 16]
        if kind == "LetterChange": return [r.choice((0x6A2514, 0x6A2987))]
        if kind in ("bool*", "int*", "double*"): return [0 if arg.startswith("maybe") and self.yes(.3) else self.junk(8)]
        if kind == "bool": return [r.randrange(2) | r.getrandbits(24) << 8]
        if self.name.startswith(("Memory_", "WideMemory_", "Bytes_")): return [r.choice((0, 1, 2, 3, 4, 5, 6, 7, 8, 12, 17))]
        sizes = [n for _, n, _ in getattr(self, "info", {}).values()] + [getattr(self, "length", 0)] or [0]
        if arg == "count" and re.search("Find(One|None)Of", self.name): return [r.randrange(self.length + 1)]
        if arg == "kept": return [r.randrange(sizes[0] + 1)]
        if arg == "more": return [r.choice((1, 1, 2, 5, 0xFFFFFFFF))]
        if arg == "count" and "AllocateLetters" in self.name or "AllocateWide" in self.name: return [r.choice((0, 1, 5, 100, 0x7FFFFFFF, 0x80000000, 0xFFFFFFFF))]
        if self.yes(.5): return [max(0, r.choice(sizes) + r.choice((0, 0, 0, -1, 1, -2, -5)))]
        return [r.choice((0, 0, 1, 1, 2, 3, 7, 8, 15, 16, 17, 20, 23, 24, 31, 48, 0xFFFFFFFF, 0xFFFFFFFE, 0x7FFFFFFF, 0x7FFFFFFE)) if self.yes(.8) else -r.randrange(6)]

def build(bench, rng, name, places, args):
    """Memory, stack and registers of one case."""
    c = Case(bench, rng, name); regs = {r: rng.getrandbits(32) for r in R32}; stack = {}; left = 0; words = []
    for kind, arg in args:
        if left: left -= 1; continue
        words += (w := c.argument(kind, arg)); left = len(w) - 1
    for place, v in zip(places, words): (stack.__setitem__(int(place[1:]), v & 0xFFFFFFFF) if place[0] == "s" else regs.__setitem__(place, v & 0xFFFFFFFF))
    if name.startswith("PictureNumbers") and not getattr(c, "trees", None): emutrees.Tree(c, "IntMap")
    if hasattr(c, "again"): words[0] = c.again; stack.update({int(places[0][1:]): c.again} if places[0][0] == "s" else {}); regs.update({places[0]: c.again} if places[0] in regs else {})  # another tree was needed
    return c, regs, [stack.get(i, 0) for i in range(max(stack, default=-1) + 1)], words

def test(b, address, spec, cases, seed, excused, registers):
    name, pops, places, result, args, source = spec; b.containers = bench = getattr(b, "containers", None) or Containers(b); m = b.m; rng = random.Random(f"{seed} {address}"); entry = b.dll.entries.get(address)
    if not entry: return address, dict(name=name, source=source, error="not in the DLL: build it")
    lines = whole(address); jumps = {y.address: (int(y.op_str, 16), y.address + y.size) for y in lines if JUMPS(y)}; seen = set(); last = [None]; b.dll.stand_ins(m, {address})
    never = {w for n, w in excused if n == name}
    def step(u, a, size, data):
        if last[0] is not None: seen.add((last[0], a))
        last[0] = a if a in jumps else None
    m.containers_alone = True  # what other benches change on the way into a container would change the original only
    b.keep_programs(); hook = m.u.hook_add(UC_HOOK_CODE, step, None, lines[0].address, lines[-1].address); m.u.ctl_flush_tb(); bad = []; done = skipped = ran = 0; why_not = collections.Counter(); start = time.time()
    left = lambda: [w for a, ts in jumps.items() for t in ts if (a, t) not in seen and (w := f"{a:#x}->{t:#x}") not in never]
    while ran < cases or done < cases and time.time() - start < SECONDS or left() and time.time() - start < SECONDS:
        ran += 1; c, regs, stack, words = build(bench, rng, name, places, args)
        def put(): [b.poke(a, d) for a, d in c.memory]
        put(); last[0] = None; want, why = b.run(address, stack, regs, pops)
        if want is None: skipped += 1; why_not[why.split(",")[0]] += 1; continue
        put(); last[0] = None; ways = set(seen); got, why = b.run(entry, stack, regs, pops, 900_000); seen.clear(); seen.update(ways); done += 1
        mask = {"bool": 0xFF, "void": 0, "double": 0}.get(result, 0xFFFFFFFF); wrong = []
        if got is None: wrong = [f"ours: {why}"]
        else:
            if (want["eax"] ^ got["eax"]) & mask: wrong.append(f"result {want['eax'] & mask:#x}, ours {got['eax'] & mask:#x}")
            if want["esp"] != got["esp"]: wrong.append(f"stack {want['esp'] - got['esp']} apart")
            wrong += [f"{r} not kept" for r in registers[result not in ("void", "double"):] if want["regs"][r] == regs[r] != got["regs"][r]]
            if want["outside"] != got["outside"]: wrong.append(f"calls outside {want['outside'][-6:]}, ours {got['outside'][-6:]}")
            if want["memory"] != got["memory"] and (at := [a for a in sorted(want["memory"].keys() | got["memory"].keys()) if want["memory"].get(a) != got["memory"].get(a) and not own_stack(b, a, want["memory"], got["memory"])]): wrong.append(f"memory at {', '.join(f'{a:#x}' for a in at[:4])}")
        if wrong: bad.append((f"({', '.join(f'{a[1]}={v:#x}' for a, v in zip(args, words))}) memory {[(hex(a), d.hex()) for a, d in c.memory][:8]}", "; ".join(wrong)))
        if len(bad) >= 5: break
    m.containers_alone = False; m.u.hook_del(hook); out = dict(name=name, source=source, cases=done, skipped=skipped, bad=bad, ways=2 * len(jumps), left=[f"{a:#x}->{t:#x}" for a, ts in jumps.items() for t in ts if (a, t) not in seen], seconds=time.time() - start)
    if not done: out["error"] = f"no case the original can stand: {why_not.most_common(3)}"
    return address, out
def own_stack(b, a, *runs):
    """Blocks that belong to a container among the function's own variables hold its address, and ours lies elsewhere."""
    word = lambda run: int.from_bytes(bytes(run.get(i, b.base[i >> 12][i & 4095]) for i in range(a & ~3, (a & ~3) + 4)), "little")
    return a >= b.free and all(0x0F000000 <= word(run) < 0x0F100000 for run in runs)
