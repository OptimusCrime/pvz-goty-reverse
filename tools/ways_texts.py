#!/usr/bin/env python3
"""Messages over the lawn, texts and their marks, the text file, and the list of players, run in the emulator with a font and files of our own: conditions that no other test made go both ways.
One line per case: note, claim in our own words | what was measured | agrees / DIFFERS / read again (expected value read from the code).

  python tools/ways_texts.py [part of a case's name ...]
"""
import struct, sys
from concurrent.futures import ProcessPoolExecutor
from audit_drawing import flt, ground, ints, letters, quiet
from audit_fight import flag, world
from audit_framework import table
from framework_rules import machine, string, told
CLAIMS = []
def claim(note, text, again=False): return lambda f: CLAIMS.append((note, text, f, again)) or f

def message(level=9, mode=0):
    m = world(level, mode); m.note = m.u32(m.board + 0x158); f = letters(m, lambda x: 10 * len(told(x, x.arg(0)))); m.put(0x72F2EC, f); m.put(0x72EF94, f); return m
def show(m, style, text="abc"): m.call(0x45F230, ecx=style, edx=string(m, text), esi=m.note)
def now(m): return m.i32(m.note + 0x8C), m.i32(m.note + 0x88), m.read(m.note + 4, 20).split(b"\0")[0].decode()
def pass_(m, n): [m.call(0x45F6D0, ecx=m.note) for _ in range(n)]
def fly(m, letters_=3):
    """As if a text of style 15 were flying: letters without animations."""
    m.put(m.note + 0x290, 0x60); m.put(m.note + 0x294, letters_ + 100); m.put(m.note + 0x90, *[0] * 100)

@claim("text.md Styles", "updates each style stays: 500 for 1, 3, 4, 7, 9, 10, 13; 1,500 for 6, 11, 12, 17; 250 for 14, 18; 750 for 15, 16; 10,000 for 2, 5, 8")
def times():
    m = message(); out = {}
    for s in range(1, 19): m.put(m.note + 0x88, 0); show(m, s); out.setdefault(now(m)[1], []).append(s)
    return f"{out}", out == {500: [1, 3, 4, 7, 9, 10, 13], 10000: [2, 5, 8], 1500: [6, 11, 12, 17], 250: [14, 18], 750: [15, 16]}
@claim("text.md Messages", "one at a time, a new one takes the place of the old; 10,000 is not counted down; nothing counts while the game is paused")
def replaced():
    m = message(); show(m, 2, "long"); pass_(m, 30); a = now(m); show(m, 1, "new"); pass_(m, 30); b = now(m); flag(m, m.board + 0x17C, 1); pass_(m, 30); c = now(m); flag(m, m.board + 0x17C, 0); pass_(m, 470); d = now(m)
    return f"(style, updates left, text) {a}, {b}, paused {c}, at the end {d}", (a, b, c, d) == ((2, 10000, "long"), (1, 470, "new"), (1, 470, "new"), (0, 0, "new"))
@claim("text.md Style 15", "a message that comes while letters fly waits; the flying one is cut to letters + 201 updates, never made longer; of two that wait the later one is shown")
def waits():
    out = []
    for left in (700, 60):
        m = message(); show(m, 15, "fly"); fly(m); m.put(m.note + 0x88, left); show(m, 1, "first"); a = now(m); show(m, 9, "second"); b = now(m); n = 0
        while now(m)[2] == "fly" and n < 999: pass_(m, 1); n += 1
        out.append((a, b, n, now(m), m.i32(m.note + 0x318)))
    return f"with 700 and 60 left: (after the first, after the second, updates until it comes, then, still waiting) {out}", out == [((15, 204, "fly"), (15, 204, "fly"), 204, (9, 500, "second"), 0), ((15, 60, "fly"), (15, 60, "fly"), 60, (9, 500, "second"), 0)]
@claim("text.md Taking away", "only the message with the number asked for goes, or any with -1; flying letters are let out instead: letters + 201 left at most")
def away():
    out = {}
    for name, asked, flying, left in (("its number", 7, 0, 400), ("another", 8, 0, 400), ("any", -1, 0, 400), ("flying", 7, 1, 400), ("flying, nearly out", 7, 1, 50)):
        m = message(); show(m, 15 if flying else 1); flying and fly(m); m.put(m.note + 0x88, left); m.put(m.board + 0x5604, 7); m.call(0x40FF30, eax=asked, esi=m.board); out[name] = (now(m)[1], m.i32(m.board + 0x5604))
    return f"(updates left, number kept) {out}", out == {"its number": (0, -1), "another": (400, 7), "any": (0, -1), "flying": (204, -1), "flying, nearly out": (50, -1)}
def drawn(style, left=400, level=9, mode=0, round_=0, clock=0):
    m = message(level, mode); show(m, style); m.put(m.note + 0x290, -1); m.put(m.note + 0x88, left); m.put(m.board + 0x5580, clock); m.put(m.challenge + 0x6C, round_); g, log = ground(m), []
    m.replace(0x59EA70, lambda x: x.ret(0, 4)); m.replace(0x59EAC0, lambda x: x.ret(0, 4))
    def box(x): log.append(("band", *ints(x, x.arg(0)))); x.ret(0, 4)
    def text(x): log.append(("text", *ints(x, x.ebx))); x.ret()
    m.replace(FILL, box); m.replace(0x5287C0, text); m.replace(0x520040, lambda x: (log.append(("flags", x.i32(x.esp + 8), x.i32(x.esp + 12))), x.ret())); m.replace(0x45B360, lambda x: x.ret(x.arg(0), 8)); quiet(m, (0x401AE0, 0), (0x521A30, 0), (0x405F00, 4)); m.replace(0x405A10, lambda x: (x.write(x.ecx, x.read(string(x, "n"), 0x1C)), x.ret(x.ecx, 12))); m.call(0x45FC00, m.note, g); return log
from brief import ROWS
FILL = next(a for a, r in ROWS.items() if r["name"] == "Graphics_FillRectOf")
@claim("text.md Styles", "bands: 1, 2 at 400, 110 high; 3 to 5, 9 to 11, 18 at 476, 100 high; 6 to 8 at 527, 55 high; 12, 13 at 300, 110 high; 17 at 514, 55 high; none for 14, 15, 16")
def bands():
    out = {}
    for s in range(1, 19): out.setdefault(next((v[2:5:2] for v in drawn(s) if v[0] == "band"), None), []).append(s)
    return f"(top, height): {out}", out == {(400, 110): [1, 2], (476, 100): [3, 4, 5, 9, 10, 11, 18], (527, 55): [6, 7, 8], (300, 110): [12, 13], None: [14, 15, 16], (514, 55): [17]}
@claim("text.md Styles", "14: in survival also the number of flags, but only from the second round on")
def flags():
    out = {n: sum(v[0] == "flags" for v in drawn(s, 200, 9, mode, r)) for n, s, mode, r in (("survival, round 1", 14, 1, 0), ("round 2", 14, 1, 1), ("adventure", 14, 0, 1), ("mode 16", 14, 16, 1), ("another style", 13, 1, 1))}
    return f"{out}", out == {"survival, round 1": 0, "round 2": 1, "adventure": 0, "mode 16": 0, "another style": 0}

def lines(text, width=100, top=60, align=0, draw=1, all_=False, whole=False, clipped=(0, 0, 800, 600)):
    """Every letter 10 wide, lines 20 apart, box from x 50: what is drawn as (x, y, text) and the height it gives back."""
    m = machine(); m.call(0x6D2D40); m.put(0x723ACC, 0x72CB48); m.put(0x7254D0, 12); got = []; f = letters(m, lambda x: 10 * len(told(x, x.arg(0))), ascent=0, height=20); t = m.u32(f)
    def new(slot, action): at = m.alloc(16); m.put(t + 4 * slot, at); m.replace(at, action)
    new(1, lambda x: x.ret(12)); new(2, lambda x: x.ret(0)); new(9, lambda x: x.ret(10, 8))
    new(10, lambda x: (got.append((x.i32(x.esp + 8), x.i32(x.esp + 12), told(x, x.arg(3)))), x.ret(0, 24)))
    g = ground(m); m.put(g + 0x20, *clipped); box = m.alloc(16); m.put(box, 50, top, width, 100); fp = m.alloc(4); m.put(fp, f); s = string(m, text)
    if whole: h = m.call(0x5287C0, g, f, align, int(all_), ecx=color(m), edx=s, ebx=box)
    else: h = m.call(0x5282D0, g, s, box, f, align, draw, int(all_), 1, 2, 3, 255)
    return got, h
def color(m): c = m.alloc(16); m.put(c, 1, 2, 3, 255); return c

def entries(text):
    """What the reader puts into its list for a file of our own, and its answer."""
    m = machine(); got = []; m.put(0x731CDC, m.alloc(0x1000))
    def keep(x): got.append((told(x, x.arg(0)), wide(x, x.arg(1)))); x.ret(0, 8)
    m.replace(0x5DE050, keep); r = m.call(0x527810, m.text(text)) & 255; return got, r
def wide(m, a): n, room = m.u32(a + 0x14), m.u32(a + 0x18); return m.read(m.u32(a + 4) if room > 7 else a + 4, 2 * n).decode("utf-16le")
L = lambda y, t, x=50: (x, y, t)
@claim("text.md Lines", "broken at the last space that fits, that space is dropped; a word longer than the box is cut; a line break at the end counts as a line; an unclosed brace is only left out")
def breaks():
    out = {t: lines(t) for t in ("aaa bbb ccc ddd", "aaaaaaaaaaaaaaa", "aaa  bbb   cccc", "aa\nbb\n\ncc", "aa\n", "aa{open")}
    return f"box 100 wide, letters 10, lines 20: {out}", list(out.values()) == [([L(72, "aaa bbb"), L(92, "ccc ddd")], 52), ([L(72, "a" * 10), L(92, "a" * 5)], 52), ([L(72, "aaa  bbb  "), L(92, "cccc")], 52), ([L(72, "aa"), L(92, "bb"), L(112, ""), L(132, "cc")], 92), ([L(72, "aa")], 52), ([L(72, "aaopen")], 32)]
@claim("text.md Marks", "9 less line distance from SHORTLINE on, until the next mark that sets another; FLAVOR: line ends count as spaces, several blanks as one; the word must only begin like the mark, in capitals; an unknown one does nothing")
def marks():
    out = {t: lines(t) for t in ("a{SHORTLINE}b\nc\nd", "a{SHORTLINE}b\nc{NORMAL}\nd", "a{FLAVOR}b\nc  d\n\ne", "a{SHORTLINEX}b\nc", "a{shortline}b\nc", "a{NOSUCH}b\nc")}
    return f"{out}", [[(y, t) for _, y, t in v[0]] for v in out.values()] == [[(72, "a"), (72, "b"), (83, "c"), (94, "d")], [(72, "a"), (72, "b"), (83, "c"), (83, ""), (103, "d")], [(72, "a"), (72, "b c d e")], [(72, "a"), (72, "b"), (83, "c")], [(72, "a"), (72, "b"), (92, "c")], [(72, "a"), (72, "b"), (92, "c")]]
@claim("text.md Lines", "each line left, right or in the middle, the whole can be centred in height: 0 as it is, 1 right, 2 middle, 3 to 5 the same and centred in height")
def places():
    out = [lines("aaaa", align=a, whole=True)[0][0][:2] for a in range(7)]
    return f"40 wide in a box of 100 x 100 at (50, 60), place by number 0 to 6: {out}", out == [(50, 72), (110, 72), (80, 72), (50, 106), (110, 106), (80, 106), (50, 72)]
@claim("text.md Lines", "a line outside the part that may be drawn on is left out, except the last one and where the caller wants all", True)
def outside():
    out = [[t for _, _, t in lines("aaa bbb ccc ddd", top=y, all_=a)[0]] for y, a in ((575, 0), (700, 0), (700, 1), (-40, 0))]
    return f"box at 575, 700, 700 with all wanted, -40: {out}", out == [["aaa bbb", "ccc ddd"], ["ccc ddd"], ["aaa bbb", "ccc ddd"], ["ccc ddd"]]
@claim("text.md The text file", "blanks cut at both ends, carriage returns dropped, names made capitals; a name twice: the later one counts; empty or blank files are fine")
def reads():
    out = [entries(t) for t in ("[A]\\nx y\\n[B]  two \\r\\nlines \\r\\n\\n[c]z".encode().decode("unicode_escape"), "[A]x\n[A]y", "[ A ]\n[B]x", "", " \n")]
    return f"{out}", out == [([("A", "x y"), ("B", "two \nlines"), ("C", "z")], 1), ([("A", "x"), ("A", "y")], 1), ([("A", ""), ("B", "x")], 1), ([], 1), ([], 1)]
@claim("text.md The text file", "cannot be read: no name, an empty one or one without its end; what came before it stays in the list", True)
def damaged():
    out = {t: entries(t) for t in ("[A]x[", "[A]x[]y", "[A", "words only", "words [A]x")}
    return f"{out}", list(out.values()) == [([("A", "x")], 0), ([("A", "x")], 0), ([], 0), ([], 0), ([("A", "ds"), ("A", "x")], 1)]

# Players
class Stop(Exception): pass
def players(names=()):
    m = machine(); m.put(0x731CDC, m.alloc(0x1000)); u = m.alloc(0x2C); m.call(0x471BF0, u); m.gone = []; m.replace(0x470860, lambda x: (m.gone.append(told(x, x.edi)), x.ret()))
    m.replace(0x470120, lambda x: x.ret(0)); [add(m, u, n) for n in names]; return m, u
def add(m, u, name): return m.call(0x473040, string(m, name), edi=u, limit=50_000_000) & 0xFFFFFFFF
def listed(m, u):
    """The players in their order in memory: (name, use number, file number)."""
    out = []; head = m.u32(u + 0x1C)
    def walk(n):
        if n != head and n: walk(m.u32(n)); out.append((told(m, n + 0x30), m.i32(n + 0x4C), m.i32(n + 0x50))); walk(m.u32(n + 8))
    walk(m.u32(head + 4)); return out
@claim("app_life.md Players", "sorted by name whatever the case; a name that is there already, in any case, is refused; each new one gets the next file and use number")
def new_players():
    m, u = players(("bob", "Ann", "carl")); again = [add(m, u, n) for n in ("ANN", "Bob")]
    return f"(name, use, file) {listed(m, u)}, the same names again: {again}", listed(m, u) == [("Ann", 2, 2), ("bob", 1, 1), ("carl", 3, 3)] and again == [0, 0]
@claim("app_life.md Players", "200 at most: a new one beyond that deletes the one used longest ago with its files")
def too_many():
    m, u = players([f"p{i:03}" for i in range(200)]); a = len(listed(m, u)), list(m.gone); m.put(u + 0x28, 500); add(m, u, "zoe"); b = len(listed(m, u)), list(m.gone)
    return f"after 200: {a}, one more: {b}, its use number {listed(m, u)[-1][1]}", a == (200, []) and b == (200, ["p000"]) and listed(m, u)[-1][1] == 500
@claim("app_life.md Players", "renaming: to another case of the own name yes, to the name of another no; use and file number stay", True)
def rename():
    out = {}
    for old, new in (("bob", "BOB"), ("bob", "dora"), ("bob", "Ann"), ("eve", "x")):
        m, u = players(("bob", "Ann")); r = m.call(0x472B50, string(m, new), ecx=string(m, old), edx=u, limit=50_000_000) & 255; out[old, new] = (r, listed(m, u))
    return f"{out}", list(out.values()) == [(1, [("Ann", 2, 2), ("BOB", 1, 1)]), (1, [("Ann", 2, 2), ("dora", 1, 1)]), (0, [("Ann", 2, 2), ("bob", 1, 1)]), (0, [("Ann", 2, 2), ("bob", 1, 1)])]
def stream(m, data): at = m.alloc(len(data) + 1); m.write(at, data); r = m.alloc(0x20); m.put(r + 8, at); m.put(r + 0xC, len(data)); s = m.alloc(0x20); m.put(s + 4, r); return s
@claim("user_file.md users.dat", "any other version than 14: the list stays as it was, no stop; the next numbers are the highest found plus one")
def list_file():
    entry = lambda name, use, file: struct.pack("<H", len(name)) + name + struct.pack("<ii", use, file); out = {}
    for version in (14, 13, 15):
        m, u = players(("old",)); m.call(0x471E30, u, stream(m, struct.pack("<iH", version, 2) + entry(b"Ann", 7, 3) + entry(b"bob", 4, 9)), limit=50_000_000); out[version] = (listed(m, u), m.i32(u + 0x24), m.i32(u + 0x28))
    return f"(players, next file, next use) by version {out}", out == {14: ([("Ann", 7, 3), ("bob", 4, 9)], 10, 8), 13: ([("old", 1, 1)], 2, 2), 15: ([("old", 1, 1)], 2, 2)}
@claim("user_file.md userN.dat", "under 0x334 bytes or another version than 12: a message, then the program ends")
def bad_file():
    out = {}
    for name, version, size in (("0x333 bytes", 12, 0x333), ("0x334 bytes", 12, 0x334), ("version 11", 11, 0x400), ("version 13", 13, 0x400)):
        m, _ = players(); p = m.alloc(0x6500); m.put(p + 0x18, 15); got = []; from emulate import IMPORTS
        m.import_(next(a for a, n in IMPORTS.items() if n == "MessageBoxA"), lambda x: (got.append("message"), x.ret(1, 16))); m.import_(next(a for a, n in IMPORTS.items() if n == "GetActiveWindow"), lambda x: x.ret(0))
        def end(x): got.append("end"); x.u.emu_stop(); x.bad = "ended"
        m.replace(0x6A1EC4, end); m.replace(0x446000, lambda x: (x.write(x.edx, x.read(x.u32(x.eax + 8), x.edi)), x.put(x.eax + 8, x.u32(x.eax + 8) + x.edi), x.ret()))
        try: m.call(0x46E930, p, short(m, version, size), limit=50_000_000); got.append("read")
        except RuntimeError as e: "ended" in str(e) or got.append(str(e)[:80])
        out[name] = got
    return f"{out}", list(out.values()) == [["message", "end"], ["read"], ["message", "end"], ["message", "end"]]
def short(m, version, size):
    """A stream that says it has so many bytes; behind them the memory is empty, so that reading on finds noughts."""
    s = stream(m, struct.pack("<i", version) + bytes(5000)); m.put(m.u32(s + 4) + 0xC, size); return s

def run(i):
    try: text, good = CLAIMS[i][2](); return text, ("read again" if CLAIMS[i][3] else "agrees") if good else "DIFFERS"
    except Exception as e: return f"not run: {type(e).__name__} {str(e)[:200]}", "?"
if __name__ == "__main__":
    wanted = [i for i, c in enumerate(CLAIMS) if not sys.argv[1:] or any(a in c[2].__name__ for a in sys.argv[1:])]
    with ProcessPoolExecutor(4) as pool: done = list(pool.map(run, wanted))
    for i, (got, verdict) in zip(wanted, done): print(f"{CLAIMS[i][0]}: {CLAIMS[i][1]} | {got} | {verdict}")
    print(f"{len(wanted)} claims, " + ", ".join(f"{sum(v == w for _, v in done)} {t}" for w, t in (("agrees", "agree"), ("read again", "read again"), ("DIFFERS", "differ"))))
