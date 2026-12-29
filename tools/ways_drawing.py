#!/usr/bin/env python3
"""Drawing that had only been read, run in the emulator: letters through a matrix against the framework's plain writing with the game's own fonts,
and more. One line per claim.

  python tools/ways_drawing.py [part of a check's name ...]
"""
import re, struct, sys
from concurrent.futures import ProcessPoolExecutor
from framework_rules import string
from pixel_rules import Fonts, SMALL, archive
CLAIMS = []
def claim(note, text, again=False): return lambda f: CLAIMS.append((note, text, f, again)) or f
def both(description, word, colour=(200, 100, 50, 255), size=(32, 32), matrix=(1.0, 0.0, 100.0, 0.0, 1.0, 50.0, 0.0, 0.0, 1.0), sizes=None, scale=None):
    """The pieces of a word: written plainly at 100, 50, and through a matrix (middle of each piece, part, colour, mode)."""
    f = Fonts(); f.size = size; f.sizes = sizes or {}; q = f.q; m = q.m; font = f.load(description); plain, turned = [], []
    if not m.read(m.u32(font + 0x14) + 0x88, 1)[0]: return None
    if scale: m.write(font + 0x58, struct.pack("<d", scale))
    ints = lambda a, n: tuple(m.i32(a + 4 * i) for i in range(n)); g = m.alloc(0x100); m.call(0x59E760, f.model, ecx=g); m.put(g + 0x20, 0, 0, 800, 600)
    def part(x): r = ints(x.arg(3), 4); plain.append((x.arg(1) + r[2] / 2, x.arg(2) + r[3] / 2, *r)); x.ret(0, 16)
    def piece(x): t = x.arg(0); turned.append((x.f32(t + 8), x.f32(t + 20), *ints(x.ebx, 4), ints(x.arg(2), 4), x.arg(3), [round(x.f32(t + 4 * i), 3) for i in (0, 1, 3, 4)])); x.ret(0)
    m.replace(0x59F2C0, part); m.replace(0x520A40, piece); w = m.alloc(4); c = q.ints(*colour)
    m.call(0x5A97B0, g, 100, 50, string(m, word), c, q.ints(0, 0, 800, 600), 0, w, ecx=font, limit=0)
    t = m.alloc(36); m.put(t, *matrix); m.call(0x5201C0, g, font, t, c, edx=string(m, word), limit=0); return plain, turned
@claim("drawing_details.md Letters through a matrix", "without turning each letter lands where plain writing puts it, in the same order")
def small():
    out = {}
    for name, extra in (("two layers", ""), ("upper one below", "LayerSetBaseOrder Over -5;")):
        plain, turned = both((SMALL.replace("(Letters)", "Letters") % extra).encode(), "ABA"); out[name] = plain == [p[:6] for p in turned], len(plain), [p[6:8] for p in turned[:4]]
    return f"same, pieces, colour and mode of the first {out}", all(o[0] for o in out.values())

def one_font(a):
    name, b, sizes = a; known = sorted(set(re.findall(rb"'([A-Za-z0-9,.!?%$ -])'", b))); word = (b"".join(known).decode() or "A")
    word = "".join(c for pair in zip(word, word[::-1]) for c in pair); r = both(b, word, sizes=sizes)
    return name, (None if r is None else (r[0] == [p[:6] for p in r[1]], len(r[0])))
@claim("drawing_details.md Letters through a matrix", "the same for every font of the game")
def all_fonts():
    sizes = {n.split("\\")[-1].rsplit(".", 1)[0].lstrip("_"): struct.unpack(">II", b[16:24]) if b[:4] == b"\x89PNG" else struct.unpack("<HH", b[6:10]) for n, b in archive(lambda n, b: n.startswith("data\\") and (b[:4] == b"\x89PNG" or b[:3] == b"GIF")).items()}
    with ProcessPoolExecutor(5) as pool: got = list(pool.map(one_font, [(n, b, sizes) for n, b in archive(lambda n, b: n.endswith(".txt") and b"CreateLayer" in b).items()]))
    return f"{len(got)} fonts, {sum(bool(g[1] and g[1][0]) for g in got)} alike, {sum(g[1][1] for g in got if g[1])} pieces; others {[g for g in got if not g[1] or not g[1][0]]}", all(g[1] and g[1][0] for g in got)
@claim("drawing_details.md Letters through a matrix", "the matrix turns and scales each piece about its own middle; the font's own scale (0x58) goes on top of the places only")
def turned():
    text = (SMALL.replace("(Letters)", "Letters") % "").encode(); base = both(text, "AB")[1]
    quarter = both(text, "AB", matrix=(0.0, -2.0, 100.0, 2.0, 0.0, 50.0, 0.0, 0.0, 1.0))[1]; half = both(text, "AB", scale=0.5)
    want = [(100 - 2 * (y - 50), 50 + 2 * (x - 100)) for x, y, *_ in base]
    return f"middles by a quarter turn at twice the size {[p[:2] for p in quarter]}; scale 0.5: plain {[p[:2] for p in half[0]]}, through the matrix {[p[:2] + tuple(p[8]) for p in half[1]]}", [p[:2] for p in quarter] == want
@claim("drawing_details.md Letters through a matrix", "room for 4,096 pieces; a font that is not ready draws nothing")
def room():
    text = (SMALL.replace("(Letters)", "Letters") % "").encode(); r = both(text, "A" * 2500)
    f = Fonts(); m = f.q.m; f.size = (32, 32); font = f.load(text); m.write(m.u32(font + 0x14) + 0x88, b"\0"); none = []; m.replace(0x520A40, lambda x: none.append(1) or x.ret(0)); g = m.alloc(0x100); t = m.alloc(36); m.call(0x5201C0, g, font, t, f.q.ints(1, 2, 3, 4), edx=string(m, "AB"), limit=0)
    return f"2,500 letters of two layers: plain {len(r[0])}, through a matrix {len(r[1])}; font not ready: {len(none)}", len(r[1]) == 4096 and not none

def watched(m, seen):
    """A canvas whose drawing is only noted: pictures by the address of their pointer, packets, texts, mode and colours."""
    from draw_rules import canvas, flt
    g = canvas(m); back = {}; pictures = [a for a in range(0x72EB00, 0x72F800, 4)]; m.u32(pictures[0])
    for a in pictures: back[0x70000000 + a] = f"{a:#x}"; m.put(a, 0x70000000 + a)
    name = lambda v: back.get(v, hex(v))
    m.replace(0x59F180, lambda x: seen.append((name(x.arg(0)), x.i32(x.esp + 8), x.i32(x.esp + 12))) or x.ret(0, 12))
    m.replace(0x59F2C0, lambda x: seen.append((name(x.arg(0)), x.i32(x.esp + 8), x.i32(x.esp + 12), "part", *(x.i32(x.arg(3) + 4 * i) for i in range(4)))) or x.ret(0, 16))
    m.replace(0x5A03E0, lambda x: seen.append((name(x.arg(0)), x.i32(x.esp + 8), x.i32(x.esp + 12), "cell", x.arg(3), x.arg(4))) or x.ret(0, 20))
    m.replace(0x495D30, lambda x: seen.append(("packet", x.arg(3), flt(x.arg(1)), flt(x.arg(2)))) or x.ret(0)); m.replace(0x5287C0, lambda x: seen.append(("text",)) or x.ret(0)); m.replace(0x520040, lambda x: seen.append(("number", x.ecx)) or x.ret(0))
    m.replace(0x52B8F0, lambda x: seen.append(("pot", flt(x.arg(0)), flt(x.arg(1)))) or x.ret(0, 8)); m.replace(0x59EAC0, lambda x: seen.append(("mode", x.arg(0))) or x.ret(0, 4)); m.replace(0x59EB00, lambda x: x.ret(0, 4))
    m.replace(0x59EA70, lambda x: seen.append(("colour", *(x.i32(x.arg(0) + 4 * i) for i in range(4)))) or x.ret(0, 4)); m.replace(0x405F00, lambda x: x.ret(x.ecx, 4)); return g
@claim("drawing_details.md The shop's places", "places from (422, 206) and (372, 310), 74 apart; what each item draws, from its place", True)
def shop():
    from world import World
    m = World(level=1); seen = []; g = watched(m, seen); screen = m.alloc(0x300); m.put(screen + 0x16C, m.app); m.replace(0x606DE0, lambda x: x.ret(0)); out = {}; places = []
    for place in range(8): seen.clear(); m.call(0x4997A0, screen, 0, ecx=8, edx=place, esi=g); places.append(seen[0][1:3])
    for item in range(31):
        seen.clear(); at = 4; x0, y0 = 4 * 74 + 76, 310
        try: m.call(0x4997A0, screen, 0, ecx=item, edx=at, esi=g); out[item] = [(s[0], s[1] - x0, s[2] - y0) if s[0].startswith("0x") else s for s in seen if s != ("mode", 0)]
        except Exception as e: out[item] = str(e)[:90]
    seen.clear(); m.call(0x4997A0, screen, 1, ecx=8, edx=4, esi=g); lit = list(seen); return f"item 8 by place {places}; by item (picture, x, y) {out}; under the pointer {lit}", places == [(422 + 74 * i, 206) for i in range(4)] + [(372 + 74 * i, 310) for i in range(4)] and lit[:2] == [("mode", 1), ("colour", 255, 255, 255, 96)] and out[9] == []

@claim("drawing_details.md The bank", "background, belt, packets, sun: what is drawn in which situation; before play it does not follow the board", True)
def bank():
    from world import World
    out = {}
    for name, level, mode, app, state, sun, red, slide, screen in (("play", 6, 0, 3, None, 150, 0, 0, None), ("play, board moved", 6, 0, 3, None, 150, 0, 40, None), ("before play, moved", 6, 0, 2, 0, 150, 0, 40, 1), ("choosing", 6, 0, 2, 0, 150, 0, 0, 0), ("chosen", 6, 0, 2, 0, 150, 0, 0, 1),
            ("belt", 10, 0, 3, None, 150, 0, 0, None), ("belt, count 27", 10, 0, 3, None, 150, 27, 0, None), ("mode 18", 6, 18, 3, None, 150, 0, 0, None), ("sun below 0", 6, 0, 3, None, -5, 0, 0, None), ("sun too low", 6, 0, 3, None, 5, 45, 0, None), ("other half", 6, 0, 3, None, 5, 35, 0, None)):
        m = World(level=level, mode=mode); seen = []; g = watched(m, seen); b = m.u32(m.board + 0x15C); m.put(m.app + 0x91C, app); m.put(m.board + 0x40, slide, 0); m.put(m.board + 0x5578, sun); m.put(g + 8, 0.0, 0.0)
        from draw_rules import flt
        if red and level == 10: m.put(b + 0x34C, red)
        elif red: m.put(m.board + 0x5590, red)
        sheet = m.alloc(0xA0); m.put(sheet + 0x24, 522, 87); m.put(0x72F618, sheet); m.replace(0x4968B0, lambda x: seen.append(("packet", flt(x.u32(g + 8)))) or x.ret(0, 8)); m.replace(0x59FB10, lambda x: seen.append(("cut", *(x.i32(x.esp + 4 + 4 * i) for i in range(4)))) or x.ret(0, 16)); m.replace(0x59FAC0, lambda x: x.ret(0))
        font, table = m.alloc(0x60), m.alloc(0x40); m.put(0x72EDE4, font); m.put(font, table); at = 0x0EFF0800; m.put(table + 0x1C, at); m.put(table + 0x28, at + 32); m.replace(at, lambda x: x.ret(30, 4))
        def write(x): seen.append(("sun", x.i32(x.esp + 8), x.i32(x.esp + 12), x.i32(x.arg(4)))); x.ret(0, 24)
        m.replace(at + 32, write); m.replace(0x607010, lambda x: (x.write(x.arg(0), x.read(string(x, str(x.i32(x.esp + 12))), 0x1C)), seen.append(("number", x.i32(x.esp + 12))), x.ret(x.arg(0)))[2]); m.replace(0x5A12E0, lambda x: x.ret(87))
        if screen is not None: c = m.alloc(0x100); m.put(c, m.app); m.write(c + 0x34, bytes([screen])); m.put(m.board + 0x174, c)
        m.call(0x497CD0, b, esi=g)
        out[name] = [(s[0].replace(hex(sheet), "bank"), *s[1:]) for s in seen if s[0] not in ("mode", "colour")]
    xs = lambda n: [s[1] for s in out[n] if s[0] == "packet"]
    good = not out["choosing"] and out["chosen"] == out["play"] == out["play, board moved"] and xs("before play, moved") == [x - 40 for x in xs("play")] and out["sun below 0"][-2] == ("number", 0) and (out["sun too low"][-1][3], out["other half"][-1][3]) == (255, 0) and out["belt"][-1] == ("cut", 90, 0, 501, 600)
    return f"{out}", good

def run(i):
    try: text, good = CLAIMS[i][2](); return text, ("read again" if CLAIMS[i][3] else "agrees") if good else "DIFFERS"
    except Exception as e: import traceback; return f"not run: {type(e).__name__} {str(e)[:200]} at line {traceback.extract_tb(e.__traceback__)[1].lineno}", "?"
if __name__ == "__main__":
    wanted = [i for i, c in enumerate(CLAIMS) if not sys.argv[1:] or any(a in c[2].__name__ for a in sys.argv[1:])]
    with ProcessPoolExecutor(6) as pool: done = list(pool.map(run, wanted))
    for i, (got, verdict) in zip(wanted, done): print(f"{CLAIMS[i][0]}: {CLAIMS[i][1]} | {got} | {verdict}")
    print(f"{len(wanted)} claims, " + ", ".join(f"{sum(v == w for _, v in done)} {t}" for w, t in (("agrees", "agree"), ("read again", "read again"), ("DIFFERS", "differ"))))
