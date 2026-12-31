#!/usr/bin/env python3
"""Does the C library of the program of its own (src/pvzre/framework/library_own.cpp) give what the original's gives? The original's in the emulator, ours on this computer (src/library_check), the same questions for both.

  python tools/check_library.py [number of questions of each kind] [seed]     for the program of its own (docs/own_program.md); `python tools/build.py library_check` first
  python tools/check_library.py files     every number in the text files of the user's main.pak, read by both; prints only how many

`fmod` and `sqrt` are not asked: both are exact by definition. Curves are compared as double and, because most of the game keeps them so, as float.
"""
import collections, math, os, pathlib, random, re, struct, subprocess, sys
from decimal import Decimal, ROUND_HALF_UP, getcontext
from emulate import Machine
from unicorn.x86_const import UC_X86_REG_FP0, UC_X86_REG_FPSW, UC_X86_REG_MXCSR
ROOT = pathlib.Path(__file__).resolve().parent.parent
PROGRAM = ROOT / "build" / os.environ.get("PVZRE_BUILD", "x86") / "bin/Release/library_check.exe"
HAS_SSE2, THREAD_BLOCK = 0x7E507C, (0x6AC36F, 0x6AC2F6)   # set at the start on every computer of today; what the library keeps for each thread
DECODE, REAL_NUMBERS = 0x6AC0E6, 0x6AA391
FIRST_LOCALE, FIRST_LETTERS = 0x7205D8, 0x7203F8  # pointers to the settings a thread begins with
# On the x87 stack like the compiler hands them over: the game mostly calls these ways in.
CURVES = {"sin": 0x6A4610, "cos": 0x6A2BE0, "log10": 0x6A6CB0}
TWO = {"pow": 0x6A6A20, "atan2": 0x6A2B8A}
LETTERS = {"isalpha": 0x6A07BB, "isdigit": 0x6A093A, "isalnum": 0x6A0AC3, "isspace": 0x6A0A3F, "iswspace": 0x6A65F8, "toupper": 0x6A2514, "tolower": 0x6A2987}
PRINT, SCAN, NUMBER, SEED, NEXT, COMPARE, COMPARE_START = 0x6A154C, 0x6A0B5D, 0x6A0E1B, 0x6A20EB, 0x6A20FD, 0x6A0DB3, 0x6A1BC6
getcontext().prec = 1100  # every double can be written out

bits = lambda v: struct.unpack("<Q", struct.pack("<d", v))[0]
number = lambda b: struct.unpack("<d", struct.pack("<Q", b))[0]
codes = lambda t: t.encode("latin1").hex() or "-"
as_float = lambda b: struct.pack("<f", number(b)) if abs(number(b)) < 3e38 else b
signed = lambda v: v - (1 << 32) if v >> 31 else v

class Original:
    def __init__(self):
        self.m = m = Machine(); m.put(HAS_SSE2, 1); m.u.reg_write(UC_X86_REG_MXCSR, 0x1F80); thread = m.alloc(0x240); self.thread = thread
        m.put(thread + 0x14, 1); m.put(thread + 0x68, m.u32(FIRST_LETTERS), m.u32(FIRST_LOCALE), 1); [m.replace(way, lambda x: x.ret(thread)) for way in THREAD_BLOCK]
        m.replace(DECODE, lambda x: x.ret(x.u32(x.esp + 4))); m.call(REAL_NUMBERS)  # its pointers to the printing of real numbers, kept as they are
        self.numbers, self.room, self.texts = m.alloc(16), m.alloc(512), [m.alloc(512) for _ in range(2)]; self.ways = {}
    def text(self, i, t): self.m.write(self.texts[i], t.encode("latin1") + b"\0"); return self.texts[i]
    def curve(self, at, *values):
        """Puts the numbers on the unit, calls, and stores the result."""
        m = self.m
        if at not in self.ways:
            code = b"".join(b"\xDD\x05" + struct.pack("<I", self.numbers + 8 * i) for i in range(len(values))); w = self.ways[at] = m.alloc(64)
            m.write(w, code + b"\xE8" + struct.pack("<i", at - (w + len(code) + 5)) + b"\xDD\x1D" + struct.pack("<I", self.numbers) + b"\xC3")
        for i, v in enumerate(values): m.put(self.numbers + 8 * i, bits(v) & 0xFFFFFFFF, bits(v) >> 32)
        m.call(self.ways[at]); return m.u32(self.numbers) | m.u32(self.numbers + 4) << 32
    def answer(self, name, *args):
        m = self.m
        if name in CURVES: return f"{self.curve(CURVES[name], *args):x}"
        if name in TWO: return f"{self.curve(TWO[name], *args):x}"
        if name in LETTERS: r = m.call(LETTERS[name], args[0]); return str(int(r != 0) if name.startswith("is") else r)
        if name == "atoi": return str(m.call(NUMBER, self.text(0, args[0])))
        if name in ("stricmp", "strnicmp"): r = m.call(COMPARE if name == "stricmp" else COMPARE_START, self.text(0, args[0]), self.text(1, args[1]), *args[2:]); return str((r > 0) - (r < 0))
        if name == "rand": m.call(SEED, args[0]); return " ".join(str(m.call(NEXT)) for _ in range(5))
        if name.startswith("print"):
            v = args[1]; stack = (v & 0xFFFFFFFF,) if name == "printwhole" else (bits(v) & 0xFFFFFFFF, bits(v) >> 32) if name == "printreal" else (self.text(1, v),)
            m.call(PRINT, self.room, self.text(0, args[0]), *stack); return m.read(self.room, 512).split(b"\0")[0].hex() or "-"
        if name.startswith("scan"):
            m.put(self.numbers, 0, 0); r = m.call(SCAN, self.text(0, args[0]), self.text(1, args[1]), self.numbers); v = m.u32(self.numbers) | m.u32(self.numbers + 4) << 32; return f"{r} {v:x}"
        raise KeyError(name)

def questions(n, rng):
    """What the game asks: angles, loudness, half tones, distances; the patterns of our sources (`Library_Print...`, `Library_Scan...`)."""
    angle = lambda: rng.choice((rng.uniform(-7, 7), rng.uniform(-400, 400), struct.unpack("<f", struct.pack("<f", rng.uniform(-7, 7)))[0], rng.randrange(-720, 720) * math.pi / 180))
    for v in (0.0, 1.0, -1.0, math.pi, math.pi / 2, 1e-300, 1e10, 1e22): yield "sin", v; yield "cos", v
    for _ in range(n):
        yield "sin", angle(); yield "cos", angle(); yield "log10", rng.choice((rng.random(), rng.randrange(101) / 100)) * 9 + 1
        yield "pow", 1.0594630943592953, rng.choice((float(rng.randrange(-48, 49)), rng.uniform(-24, 24))); yield "atan2", rng.uniform(-600, 600), rng.uniform(-800, 800)
    for name in LETTERS: yield from ((name, c) for c in range(-1, 256))
    word = lambda: "".join(rng.choice("abcXYZ_[`@{ 019\\.") for _ in range(rng.randrange(8)))
    whole = lambda: rng.choice((rng.randrange(-1000, 1000), rng.randrange(-2**31, 2**31), 0, 2**31 - 1, -2**31))
    real = lambda: rng.choice((rng.uniform(-1000, 1000), rng.uniform(-1, 1), rng.randrange(-5000, 5000) / 100, 10 ** rng.uniform(-12, 12), 0.0, 0.125, 2.5, 0.005))
    written = lambda: rng.choice((f"{real():.{rng.randrange(9)}f}", f"{real():.6e}", f"{real()!r}", str(whole()), "." + str(rng.randrange(1000)), "-.5", "+3", "1.", "", "x", "1e", "1e+", "1.5abc", "  7.25", "0x10", "inf", "nan", "1,5"))
    for _ in range(n):
        a, b = word(), word(); b = rng.choice((b, a.swapcase(), a + b)); yield "stricmp", a, b; yield "strnicmp", a, b, rng.randrange(9); yield "rand", rng.getrandbits(32)
        yield "atoi", rng.choice((str(whole()), " 12", "+7", "-", "", "12ab", "0012", "x1", "99999999999", "-99999999999", "\t5")); yield "printwhole", rng.choice(("%d", "%02d", "%u", "%x", "%d.png")), whole()
        yield "printreal", rng.choice(("%.2f", "%g", "%f", "%.0f", "%.3f")), real(); yield "printword", "3D-Mode: %s", word()
        yield "scanwhole", rng.choice((str(whole()), "c12", "f3", " 5", "", "x", "-", "ff", "7F", "0x1f")), rng.choice(("%d", "c%d", "f%d", "%x")); t = written(); yield "scanfloat", t, "%f"; yield "scandouble", t, "%lf"

def known(q, ours, theirs):
    """Differences that are understood and that the game never meets: why, or None."""
    name, args = q[0], q[1:]
    if name in ("sin", "cos") and abs(args[0]) > 1e9: return "an angle beyond 1e9"
    if name == "atan2" and as_float(int(ours, 16)) == as_float(int(theirs, 16)): return "last bit of a double; all three places keep a float"
    if name in ("scanfloat", "scandouble"):
        if re.fullmatch(r"nan|inf|0x\w+|.*\de[+-]?", args[0]): return "nan, inf, hexadecimal or an unfinished exponent; not in the game's files"
        if name == "scanfloat" and args[0].lstrip("+-").isdigit() and int(args[0]) >> 24 and abs(int(ours.split()[1], 16) - int(theirs.split()[1], 16)) == 1: return "half way between two floats in a number above 2^24"
    if name == "printreal":  # only in the log and in the report of measurements
        a, b = bytes.fromhex(ours).decode(), bytes.fromhex(theirs).decode()
        if re.sub(r"(e[+-])0(\d\d)$", r"\1\2", a) == b: return "exponent with three digits; only in the log"
        places = re.fullmatch(r"%(?:\.(\d))?f", args[0])
        if places and args[1]:  # the way of the original: to 17 digits first, then to the places asked for, halves always up
            exact = Decimal(args[1]); short = exact.quantize(Decimal(1).scaleb(exact.adjusted() - 16), ROUND_HALF_UP)
            if short.quantize(Decimal(1).scaleb(-int(places[1] or 6)), ROUND_HALF_UP) == Decimal(a): return "rounded to 17 digits first and halves up; only in the log"
    return None

def ask(lines):
    out = subprocess.run([str(PROGRAM)], input="\n".join(lines) + "\n", capture_output=True, text=True, check=True).stdout.splitlines(); assert len(out) == len(lines), "an answer is missing"; return out

def files():
    """Animations, particles, trails and resource lists: whatever begins like a number."""
    import pak
    kinds, words, texts = (".reanim", ".xml", ".trail", ".txt"), set(), 0
    for name, body, _ in pak.entries():
        if name.lower().endswith(kinds): texts += 1; words |= set(re.findall(r"[-+]?\.?\d[\w.+-]*", body.decode("latin1")))
    words = sorted(w for w in words if len(w) < 100); original, wrong = Original(), []
    for kind, pattern in (("scanfloat", "%f"), ("scandouble", "%lf"), ("scanwhole", "%d")):
        out = ask([f"{kind} {codes(w)} {codes(pattern)}" for w in words]); different = [w for w, theirs in zip(words, out) if original.answer(kind, w, pattern) != theirs]
        print(f"{'same  ' if not different else 'differ'} {kind}: {len(words) - len(different):,} of {len(words):,} different numbers in {texts} files"); wrong += different
    for w in wrong[:10]: print("         " + w[:40])
    return bool(wrong)

def main():
    if sys.argv[1:] == ["files"]: return files()
    given = [int(a) for a in sys.argv[1:]]; n = given[0] if given else 1000; rng = random.Random(given[1] if len(given) > 1 else 1); asked = list(questions(n, rng))
    write = lambda v: f"{bits(v):x}" if isinstance(v, float) else codes(v) if isinstance(v, str) else str(v)
    lines = [" ".join((q[0], *((f"{q[1] & 0xFFFFFFFF:x}",) if q[0] == "rand" else (write(q[1]), f"{q[2] & 0xFFFFFFFF:x}") if q[0] == "printwhole" else map(write, q[1:])))) for q in asked]
    out = ask(lines)
    rest = ask(["rest"])[0]; print("errors, going back, memory, date: " + rest)
    original = Original(); count, wrong, reasons, shown = collections.Counter(), collections.Counter(), collections.defaultdict(collections.Counter), collections.defaultdict(list)
    for q, theirs in zip(asked, out):
        ours = original.answer(*q); name = q[0]; count[name] += 1
        if ours == theirs: continue
        why = known(q, ours, theirs)
        if why: reasons[name][why] += 1; continue
        wrong[name] += 1; shown[name].append(f"{q[1:]}: original {ours}, today {theirs}")
    for name in count:
        print(f"{'differ' if wrong[name] else 'same  '} {name}: {count[name] - wrong[name] - sum(reasons[name].values()):,} of {count[name]:,}" + "".join(f"; {n} known: {why}" for why, n in reasons[name].items()))
        for s in shown[name][:6]: print("         " + s[:200])
    return bool(wrong) or rest != "good"
if __name__ == "__main__": sys.exit(main())
