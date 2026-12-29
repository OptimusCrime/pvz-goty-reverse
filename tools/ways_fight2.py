#!/usr/bin/env python3
"""Second round of conditions that no other test had seen go both ways (tools/coverage.py): fonts, lines, small pictures, input parts,
animations, particles, trails, puzzles and mini-games, each run in the emulator on both sides with small inputs made here.
One line per case: note and rule in our own words | what was measured | agrees / DIFFERS / read again.
"read again": the note left the point open or was corrected; the expected value was read from the code, so the run confirms that reading.

  python tools/ways_fight2.py [part of a case's name ...] [--time]
"""
import random, struct, sys, time
from concurrent.futures import ProcessPoolExecutor
from framework_rules import halves, machine, string, told
CASES = []
LOAD, TRANSFORMED = 0x448DA0, 0x520A40
def case(note, text, weight=1, again=False): return lambda f: CASES.append((note, text, weight, f, again)) or f

# Pixels and picture files
@case("framework_pixels.md On surfaces", "lines on a surface of 16 or 32 bits, in all directions, half clear or solid, over or added: the points of the usual stepping, the usual sums", 6, True)
def surface_lines():
    from pixel_rules import Paper, argb, bits_as, noise, shown, step
    r = random.Random(11); out = {}; good = True; n = 14; ways = [(2, 3, 11, 6), (11, 6, 2, 3), (2, 9, 11, 5), (11, 5, 2, 9), (3, 1, 6, 12), (6, 12, 3, 1), (9, 1, 5, 12), (5, 12, 9, 1), (1, 1, 9, 9), (9, 1, 1, 9), (2, 5, 11, 5), (5, 11, 5, 2), (4, 4, 4, 4)]
    for bits in (16, 32):
        for mode in (0, 1):
            for alpha in (255, 120):
                worst = 0; same = 0
                for way in ways:
                    q = Paper(); ground = [bits_as(p, bits) for p in noise(r, n * n, 0)]; colour = (250, 40, 130, alpha); a, seen = q.surface(n, n, ground, bits); q.do(a, 5, *(w for v in way for w in halves(v)), q.ints(*colour), mode); g = seen(); points = step(*way)
                    for i, (old, new) in enumerate(zip(ground, g)):
                        if (i % n, i // n) not in points: worst = max(worst, 999 * (old != new)); continue
                        k = alpha / 255; want = [min(255, y + c * k) if mode else y * (1 - k) + c * k for c, y in zip(colour, shown(old, bits))]; worst = max(worst, max(abs(u - v) for u, v in zip(want, shown(new, bits))))
                    same += {(i % n, i // n) for i, (u, v) in enumerate(zip(ground, g)) if u != v} <= points
                out[f"{bits} bits {'added' if mode else 'over'} {alpha}"] = same, round(worst, 1); good &= same == len(ways) and worst < (18 if bits == 16 else 4)
    return f"{len(ways)} lines each: (all inside our stepping, colours off by at most) {out}", good
@case("framework_pixels.md On surfaces", "lines with ends between the pixels touch no pixel outside the box of their rounded ends; with the picture's switch 0x75 or without a surface nothing is drawn", 4, True)
def fraction_lines():
    from pixel_rules import Paper
    r = random.Random(12); n = 16; out = {}; good = True
    for mode in (0, 1):
        outside = drawn = 0
        for _ in range(60):
            v = [r.uniform(2, n - 3) for _ in range(4)]; q = Paper(); a, seen = q.surface(n, n, [0] * n * n, r.choice((16, 32))); q.do(a, 5, *(w for x in v for w in halves(x)), q.ints(255, 255, 255, 200), mode); lit = [(i % n, i // n) for i, p in enumerate(seen()) if p]; drawn += bool(lit)
            outside += any(not (min(v[0], v[2]) - 1 <= x <= max(v[0], v[2]) + 1 and min(v[1], v[3]) - 1 <= y <= max(v[1], v[3]) + 1) for x, y in lit)
        q = Paper(); a, seen = q.surface(n, n, [0] * n * n, 32); q.m.write(a + 0x75, b"\1"); q.do(a, 5, *(w for x in (1, 1, 9, 4) for w in halves(x)), q.ints(255, 255, 255, 255), mode); out["added" if mode else "over"] = drawn, outside, sum(map(bool, seen())); good &= (drawn, outside) == (60, 0)
    return f"(of 60 drawn, with a pixel outside, pixels with the switch) {out}", good
@case("framework_pixels.md In memory", "stretching a picture that was reduced to 256 colours gives the same as from its 32 bits, smaller and larger; a rectangle that reaches outside is cut, made smaller a part of the picture too, one wholly outside draws nothing", 5, True)
def few_colours():
    from pixel_rules import Paper, WHITE, argb
    r = random.Random(13); out = {}; good = True
    for w, h, rect, *part in ((16, 16, (0, 0, 8, 8)), (16, 16, (1, 2, 5, 7)), (16, 12, (0, 0, 16, 12)), (8, 8, (0, 0, 16, 16)), (8, 8, (0, 0, 21, 13)), (8, 8, (-3, -2, 16, 16)), (16, 16, (-2, -3, 9, 9)), (8, 8, (10, 12, 18, 18)), (8, 8, (40, 0, 8, 8)), (8, 8, (0, 0, 0, 5)), (16, 16, (0, 0, 5, 5), 2, 1, 9, 8), (16, 16, (0, 0, 6, 6), -2, -1, 12, 12), (16, 16, (0, 0, 6, 6), 6, 6, 12, 12), (8, 8, (0, 0, 9, 14), 0, 1, 6, 7), (8, 8, (0, 0, 9, 14), 2, 1, 6, 7)):
        part = part or (0, 0, w, h); some = [r.getrandbits(24) | 0xFF000000 for _ in range(9)] + [0, 0x80FF8040]; px = [r.choice(some) for _ in range(w * h)]; got = []; q = Paper()
        for few in (0, 1):
            s = q.picture(w, h, px, True); ok = q.m.call(0x5BAD50, ecx=s, limit=0) & 255 if few else 1; a = q.picture(24, 24, [0xFF102030] * 576); q.do(a, 12, s, q.ints(*rect), q.ints(*part), q.ints(0, 0, 24, 24), WHITE, 0, 0); got.append(q.pixels(a)); good &= ok == 1 and q.m.u32(q.m.u32(a + 0x38) + 4 * 576) == 0x4BEEFADE
        off = max(max(abs(u - v) for u, v in zip(argb(x), argb(y))) for x, y in zip(*got)); lit = [(i % 24, i // 24) for i, p in enumerate(got[0]) if p != 0xFF102030]; out[w, h, rect, *part] = off, len(lit); good &= off <= 1 and all(rect[0] <= x < rect[0] + rect[2] and rect[1] <= y < rect[1] + rect[3] for x, y in lit)
    return f"(picture, rectangle, part of the picture): (off by at most, pixels touched) {out}", good and out[8, 8, (40, 0, 8, 8), 0, 0, 8, 8][1] == out[8, 8, (0, 0, 0, 5), 0, 0, 8, 8][1] == 0
def lzw(values, small, often=None, anew=True):
    """Our own packing for a GIF: often = numbers between two clear codes, without any joining; else the full table, begun anew when it is full or kept."""
    clear = 1 << small; bits = have = 0; out = bytearray(); wide = small + 1
    def give(code):
        nonlocal bits, have
        bits |= code << have; have += wide
        while have > 7: out.append(bits & 255); bits >>= 8; have -= 8
    give(clear); table = {bytes((i,)): i for i in range(clear)}; word = b""; top = clear + 2; count = 0
    for v in values:
        if often:
            if count == often: give(clear); count = 0
            give(v); count += 1; continue
        if word + bytes((v,)) in table: word += bytes((v,)); continue
        give(table[word])
        if top < 4096: table[word + bytes((v,))] = top; wide += top == 1 << wide and wide < 12; top += 1
        elif anew: give(clear); table = {bytes((i,)): i for i in range(clear)}; top = clear + 2; wide = small + 1
        word = bytes((v,))
    if word: give(table[word])
    give(clear + 1); out.append(bits & 255); return bytes([small]) + b"".join(bytes([len(p)]) + p for p in (out[i:i + 255] for i in range(0, len(out), 255))) + b"\0"
def small_gif(w, h, values, small=3, whole=True, own=False, lace=False, before=b"", clear=None, sign=b"GIF89a", often=None, size=None, anew=True):
    pal = lambda k: bytes((37 * i + k) % 256 for i in range(3 << small)); rows = [*range(0, h, 8), *range(4, h, 8), *range(2, h, 4), *range(1, h, 2)] if lace else range(h); data = [v for y in rows for v in values[y * w:y * w + w]]
    b = sign + struct.pack("<HHBBB", w, h, (0x80 if whole else 0) | small - 1, 0, 0) + (pal(1) if whole else b"") + before
    if clear is not None: b += bytes((0x21, 0xF9, 4, 1, 0, 0, clear, 0))
    return b + b"\x2c" + struct.pack("<HHHHB", 0, 0, *(size or (w, h)), (0x80 if own else 0) | (0x40 if lace else 0) | small - 1) + (pal(99) if own else b"") + lzw(data, small, often, anew) + b"\x3b"
@case("framework_fonts.md Picture files", "GIF: both signs, palette of the file or of the picture, clear colour, rows in four passes, remarks and other blocks skipped, clear codes all right; a picture of 2 to 4 rows in four passes loses rows, and one whose full table is kept instead of begun anew is wrong from there on; other files, an end before the picture or a picture without a size give nothing", 5, True)
def gifs():
    from pixel_rules import Reader, gif, pack
    q = Reader(); r = random.Random(14); out = {}; w, h = 13, 11; v = [r.randrange(8) for _ in range(w * h)]; big = [r.randrange(8) for _ in range(120 * 120)]; block = lambda kind, *parts: bytes((0x21, kind)) + b"".join(bytes([len(p)]) + p for p in parts) + b"\0"
    right = {"plain": {}, "GIF87a": dict(sign=b"GIF87a"), "palette of the picture": dict(own=True), "no palette of the file": dict(own=True, whole=False), "clear colour": dict(clear=3), "four passes": dict(lace=True), "remark": dict(before=block(0xFE, b"abc", b"de")), "empty remark": dict(before=block(0xFE)), "block of a program": dict(before=block(0xFF, b"NETSCAPE2.0", b"\1\0\0")), "another block": dict(before=block(0x01, b"xyz")), "control without clear": dict(before=block(0xF9, b"\0\0\0\2")), "often cleared": dict(often=3), "a byte between": dict(before=b"\0")}
    for name, more in right.items():
        b = small_gif(w, h, v, **more); mine = gif(b.replace(b"\0\x2c", b"\x2c", 1) if name == "a byte between" else b); g = q.read(q.GIF, b); out[name] = "none" if g is None else g == (w, h, mine[3])
    b = small_gif(120, 120, big); g = q.read(q.GIF, b); out["table filled and begun anew"] = g[2] == gif(b)[3]
    lost = {}
    for lace_h in range(1, 9): b = small_gif(4, lace_h, [1, 2, 3, 4] * lace_h, lace=True); g = Reader().read(q.GIF, b)[2]; own = gif(b)[3]; lost[lace_h] = [y for y in range(lace_h) if g[4 * y:4 * y + 4] != own[4 * y:4 * y + 4]]
    b = small_gif(120, 120, big, anew=False); g = Reader().read(q.GIF, b)[2]; own = gif(b)[3]; kept = next((i for i, (x, y) in enumerate(zip(g, own)) if x != y), None)
    nothing = {"another sign": q.read(q.GIF, small_gif(w, h, v, sign=b"GIF90a")), "end at once": q.read(q.GIF, small_gif(w, h, v)[:13 + 24] + b"\x3b"), "file ends there": q.read(q.GIF, small_gif(w, h, v)[:13 + 24]), "no width": q.read(q.GIF, small_gif(w, h, v, size=(0, 5))), "no height": q.read(q.GIF, small_gif(w, h, v, size=(5, 0))), "no palette at all": q.read(q.GIF, small_gif(w, h, v, whole=False))}
    return f"equal to our reading {out}; rows missing in four passes by height {lost}; a full table that is kept: right up to pixel {kept} of {len(own)}; nothing given for {[k for k, g in nothing.items() if g is None]}", all(x is True for x in out.values()) and list(nothing.values())[:5] == [None] * 5 and [h_ for h_ in lost if lost[h_]] == [2, 3, 4] and kept is not None and kept > 9000

# Fonts
@case("framework_fonts.md The description file of a font", "what is an error and what is not: number and kind of values, lists of unequal length, layers and pictures that are missing or there twice, letters of more than one sign; a name stands for a text or a list, never for a single number", 5, True)
def font_errors():
    from pixel_rules import Fonts
    wrong = ["Define A;", "Define A 1 2;", "Define (A) 1;", "Define 'A' 1;", "CreateHorzSpanRectList R (0,0,5) (3,4);", "CreateHorzSpanRectList R (0,0,5,6);", "CreateHorzSpanRectList R (0,0,5,6) (3,x);", "SetDefaultPointSize;", "SetDefaultPointSize x;", "SetCharMap ('a','b') ('A');", "SetCharMap ('ab') ('A');", "SetCharMap ('a');", "CreateLayer One;", "CreateLayer;", "CreateLayerFrom Two Three;", "CreateLayerFrom One One;", "CreateLayerFrom Two;", "LayerRequireTags One;", "LayerRequireTags Two ('x');", "LayerExcludeTags One;", "LayerExcludeTags One 5;", "LayerPointRange One 5;", "LayerPointRange One a 5;", "LayerSetPointSize One x;", "LayerSetHeight One x;", "LayerSetDrawMode One 2;", "LayerSetDrawMode One -1;", "LayerSetDrawMode One;", "LayerSetColorMult One;", "LayerSetOffset One (1);", "LayerSetOffset One 5;", "LayerSetCharWidths One ('a','b') (1);", "LayerSetCharWidths One ('ab') (1);", "LayerSetCharOffsets One ('a','b') ((1,1));", "LayerSetCharOffsets One ('a') ((1));", "LayerSetKerningPairs One ('ab','cd') (1);", "LayerSetKerningPairs One ('abc') (1);", "LayerSetImageMap One ('a') ((0,0,99,5));", "CreateLayer Two; LayerSetImageMap Two ('a') ((0,0,1,1));", "LayerSetAscent One;", "LayerSetSpacing One x;", "LayerSetBaseOrder One;", "LayerSetCharOrders One ('a','b') (1);", "LayerSetExInfo One 5;", "LayerSetAlphaCorrection One;", "Define A 5; LayerSetHeight One A;", "Define A 9; SetDefaultPointSize A;", "LayerSetExInfo One ('a','b') ('c');", "Nothing One;"]
    right = ["Define A 1; Define A 2;", "Define A ('a','b'); Define B A; LayerSetCharWidths One B (3,4);", "Define A 'x'; LayerSetImage One A;", "layersetheight one 5;", "CreateHorzSpanRectList R (0,0,5,6) (3,4); LayerSetImageMap One ('a','b') R;", "SetDefaultPointSize 9;", "SetCharMap ('a','b') ('A','B');", "CreateLayer Two;", "CreateLayerFrom Two One;", "LayerRequireTags One ('x');", "LayerExcludeTags One ('x','y');", "LayerPointRange One 0 99;", "LayerSetPointSize One 9;", "LayerSetDrawMode One 0;", "LayerSetDrawMode One 1;", "LayerSetOffset One (1,2);", "LayerSetCharOffsets One ('a') ((1,2));", "LayerSetCharOrders One ('a') (1);", "LayerSetExInfo One ('a','b') ('c','d');", "LayerSetAlphaCorrection One 5;", "LayerSetAscentPadding One 2;", "LayerSetLineSpacingOffset One 2;", "LayerSetSpacing One 2;", "LayerSetBaseOrder One -3;"]
    bad = []; odd = []
    for kind, lines in (("wrong", wrong), ("right", right)):
        for extra in lines:
            f = Fonts(); f.size = (32, 32); f.q.m.replace(0x607010, lambda x: (x.write(x.arg(0), x.read(string(x, str(x.i32(x.esp + 12))), 28)), x.ret(x.arg(0))))
            try: font = f.load(f"CreateLayer One; LayerSetImage One 'x'; {extra}".encode()); m = f.q.m; loaded = m.read(m.u32(font + 0x14) + 0x88, 1)[0]; ok = loaded == 1 and not f.errors
            except Exception as e: ok = f"stopped {str(e)[:60]}"
            if ok is not (kind == "right"): odd.append((kind, extra, ok))
    return f"{len(wrong)} refused, {len(right)} taken, others than expected {odd}", not odd

# Input parts
@case("framework_input.md Edit field", "with the mark made backwards, cursor before its other end, copying, cutting, pasting, a letter, back and delete work on the same part; but copying takes as many letters from its start as the number of its end, so too many unless it starts at 0; Shift with an arrow back to the start takes the mark away", 4, True)
def backward_mark():
    from input_rules import BACK, DELETE, Edit, LEFT, RIGHT
    marked = lambda: Edit("abcdef").at(4).key(LEFT, LEFT, shift=True); out = {"marked": marked().show()}
    e = marked().key(3); out["copied"] = e.held; e = marked().key(24); out["cut"] = e.show(), e.held; e = marked(); e.held = "XY"; out["pasted over"] = e.key(22).show(); out["letter"] = marked().type("Q").show(); out["back"] = marked().key(BACK).show(); out["delete"] = marked().key(DELETE).show(); out["back to the start"] = marked().key(RIGHT, RIGHT, shift=True).show()
    e = Edit("abcdef").at(2); e.held = "old"; e.key(24); out["cut of nothing"] = e.show(), e.held; e = Edit("abc").at(3).key(26); out["undo of the text set"] = e.show(); e = marked(); e.key(16).key(17); out["Shift and Ctrl alone"] = e.show()
    return f"{out}", out == {"marked": "ab|cd^ef", "copied": "cdef", "cut": ("ab|ef", "cdef"), "pasted over": "abXY|ef", "letter": "abQ|ef", "back": "ab|ef", "delete": "ab|ef", "back to the start": "abcd|ef", "cut of nothing": ("ab|cdef", "old"), "undo of the text set": "|", "Shift and Ctrl alone": "ab|cd^ef"}
def button(**fields):
    """A button of 60 x 30 whose letters are 40 wide; what it draws is written down. Fields by offset."""
    m = machine(); m.put(0x731CDC, m.alloc(0x900)); b = m.alloc(0x180); t = m.alloc(0x200); m.put(b, t); m.put(t + 0x118, 0x0EFF0F00); log = []; m.put(b + 0x40, 0, 0, 60, 30)
    font, ft = m.alloc(0x20), m.alloc(0x40); m.put(font, ft); m.put(ft + 4, 0x0EFF0E00); m.put(ft + 0x1C, 0x0EFF0E10); m.replace(0x0EFF0E00, lambda x: x.ret(12)); m.replace(0x0EFF0E10, lambda x: x.ret(40, 4)); m.write(b + 0xA4, m.read(string(m, "text"), 28)); m.put(b + 0xC4, font)
    colours = m.alloc(16 * 6); [m.put(colours + 16 * i, i, 0, 0, 255) for i in range(6)]; m.put(b + 0x6C + 4, 0, 0, 0); at = m.u32(0) if False else 0
    for k in (0x6C, 0x70, 0x74, 0x78): m.put(b + k, 0)
    m.replace(0x433930, lambda x: x.ret(colours + 16 * x.edi)); m.replace(0x59EA70, lambda x: (log.append(("colour", x.i32(x.arg(0)), x.i32(x.arg(0) + 12))), x.ret(0, 4))); m.replace(0x59EA50, lambda x: x.ret(0, 4)); m.replace(0x59EB00, lambda x: x.ret(0, 4)); m.replace(0x59EB80, lambda x: (log.append(("box", *(x.i32(x.esp + 4 + 4 * i) for i in range(4)))), x.ret(0, 16))); m.replace(0x59F130, lambda x: (log.append(("text", x.i32(x.esp + 8), x.i32(x.esp + 12))), x.ret(0, 12)))
    pictures = {}; m.replace(0x0EFF0F00, lambda x: (log.append((pictures.get(x.arg(1), x.arg(1)), x.arg(2) - b, x.i32(x.esp + 16), x.i32(x.esp + 20))), x.ret(0, 20))); m.replace(0x5BAF20, lambda x: (log.append(("font", told(x, x.arg(1)), x.arg(2))), x.ret(font, 32)))
    for k, v in fields.items():
        o = int(k[1:], 16)
        if isinstance(v, str): p = m.alloc(0x40); pictures[p] = v; m.put(b + o, p)
        elif isinstance(v, float): m.write(b + o, struct.pack("<d", v))
        elif o in (0xC0, 0xC4): m.put(b + o, v)
        else: m.write(b + o, bytes([v]))
    m.call(0x559E20, m.alloc(0x100), ecx=b); return log
@case("framework_input.md Buttons, boxes, windows", "a button without pictures: background colour 5, light and dark edges changed over when it is pressed, the text 1, 1 further then, colour 1 under the mouse; the label in the middle, right or left; switched off it never looks pressed; 0x118 turns the look round, 0x11a leaves box and edges out, 0x119 everything", 2, True)
def plain_button():
    colours = lambda log: [e[1] for e in log if e[0] == "colour"]; words = lambda log: [e[1:] for e in log if e[0] == "text"]
    out = {name: (colours(l), len([e for e in l if e[0] == "box"]), words(l)) for name, l in dict(up=button(), over=button(x69=1), pressed=button(x68=1, x69=1), away=button(x68=1), off=button(x68=1, x69=1, x66=1), turned=button(x118=1), both=button(x118=1, x68=1, x69=1), right=button(xc0=1), left=button(xc0=2), bare=button(x11a=1), bare_pressed=button(x11a=1, x68=1, x69=1), hidden=button(x119=1)).items()}; made = [e for e in button(xc4=0) if e[0] == "font"]
    y = (30 + 12 - 12 // 6 - 1) // 2; up = [5, 3, 2, 4, 0], 7, [(10, y)]; down = [5, 2, 3, 4, 1], 7, [(11, y + 1)]
    return f"(colours in turn, boxes, text at) {out}, without a font {made}", out == dict(up=up, over=([5, 3, 2, 4, 1], 7, [(10, y)]), pressed=down, away=up, off=([5, 3, 2, 4, 1], 7, [(10, y)]), turned=([5, 2, 3, 4, 0], 7, [(11, y + 1)]), both=([5, 3, 2, 4, 1], 7, [(10, y)]), right=([5, 3, 2, 4, 0], 7, [(20, y)]), left=([5, 3, 2, 4, 0], 7, [(0, y)]), bare=([0], 0, [(10, y)]), bare_pressed=([1], 0, [(11, y + 1)]), hidden=([], 0, [])) and made == [("font", "Arial Unicode MS", 10)]
@case("framework_input.md Buttons, boxes, windows", "a button with pictures: switched off its own one; while the light comes the normal one and over it the bright one by share, at full only the bright one; else bright if over or held, else normal; pressed the pressed one in place, or the bright or the normal one 1, 1 further", 2, True)
def picture_button():
    p = dict(xc8="normal", xcc="bright", xd0="pressed", xd4="off"); down = dict(x68=1, x69=1); seen = lambda log: [(e[0], *e[2:]) if e[0] != "colour" else e[1:] for e in log if e[0] in p.values() or e[0] == "colour" and e[1] == 255]; less = lambda *names: {k: v for k, v in p.items() if v not in names}
    out = dict(normal=button(**p), over=button(**p, x69=1), held=button(**p, x68=1), no_bright=button(**less("bright"), x69=1), off=button(**p, x66=1), off_none=button(**less("off"), x66=1), coming=button(**p, x120=0.5), full=button(**p, x120=1.0), coming_alone=button(**less("normal"), x120=0.5), pressed=button(**p, **down), by_bright=button(**less("pressed"), **down), by_normal=button(**less("pressed", "bright"), **down)); out = {k: seen(v) for k, v in out.items()}
    return f"{out}", out == dict(normal=[("normal", 0, 0)], over=[("bright", 0, 0)], held=[("bright", 0, 0)], no_bright=[("normal", 0, 0)], off=[("off", 0, 0)], off_none=[("normal", 0, 0)], coming=[("normal", 0, 0), (255, 127), ("bright", 0, 0)], full=[(255, 255), ("bright", 0, 0)], coming_alone=[(255, 127), ("bright", 0, 0)], pressed=[("pressed", 0, 0)], by_bright=[("bright", 1, 1)], by_normal=[("normal", 1, 1)])
@case("containers.md Texts", "putting a part of another text, or of itself, in place of a part does what Python's own cutting does, for short and long texts; counts are cut to what is there", 3)
def replaced_part():
    m = machine(); r = random.Random(15); wrong = []; base = m.top; ran = 0
    for i in range(500):
        m.top = base; a = "".join(r.choice("abcdefgh") for _ in range(r.choice((0, 3, 12, 15, 16, 30)))); own = i % 2; b = a if own else "".join(r.choice("STUVWXYZ") for _ in range(r.choice((0, 2, 15, 16, 25)))); at, n, at2, n2 = r.randint(0, len(a)), r.choice((0, 1, 5, 14, 99)), r.randint(0, len(b)), r.choice((0, 1, 5, 14, 99)); t = string(m, a); s = t if own else string(m, b); want = a[:at] + b[at2:at2 + n2] + a[at + n:]
        m.call(0x522170, t, n, s, at2, esi=at, eax=n2); got = told(m, t); ran += 1
        if got != want or m.u32(t + 0x18) < len(want): wrong.append((a, at, n, b, at2, n2, got))
    return f"{ran} replacements, half of them with itself, not as Python's: {wrong[:2]}", not wrong

# Animations and what hangs on them
UNIT = [0., 0., 0., 0., 1., 1., 0., 1.]
def body(m, **tracks):
    """An animation of our own in the pool with named tracks, each a list of frames."""
    from animation_rules import hung
    a, _ = hung(m, next(iter(tracks.values()))); t = m.alloc(12 * len(tracks)); d = m.alloc(16); rec = m.alloc(0x60 * len(tracks)); m.put(d, t, len(tracks), 12.0, 0); m.put(a + 0xC, d); m.put(a + 0x58, rec)
    for i, (name, frames) in enumerate(tracks.items()):
        at = m.alloc(0x2C * len(frames)); [m.put(at + 0x2C * k, *map(float, f), 0, 0, m.text("")) for k, f in enumerate(frames)]; m.put(t + 12 * i, m.text(name), at, len(frames)); m.write(rec + 0x60 * i + 0x5D, b"\1")
    return a, rec
def seen(*flags, **more): return [[more.get("x", 0.) * i, 0., 0., 0., 1., 1., float(f), 1.] for i, f in enumerate(flags)]
@case("animation.md The parts", "what the file leaves out is taken from the frame before, each value by itself; the first starts at 0, 0, 0, 0, 1, 1, 0, 1; picture, font and text too; a file that cannot be read stays as it is", 1, True)
def left_out():
    m = machine(); no = -10000.0; empty = m.text(""); word = m.text("word"); d = m.alloc(16); t = m.alloc(12); at = m.alloc(0x2C * 4); out = {}
    for ok in (1, 0):
        m.replace(LOAD, lambda x: x.ret(ok)); m.put(d, t, 1, 12.0, 0); m.put(t, m.text("part"), at, 4)
        for i, (values, rest) in enumerate((([no] * 8, (0, 0, empty)), ([5., no, 7., no, 2., no, -1., no], (77, 0, word)), ([no, 6., no, 8., no, 3., no, .5], (0, 88, empty)), ([no] * 8, (99, 0, empty)))): m.put(at + 0x2C * i, *values, *rest)
        m.call(0x479540, d, eax=m.text("x")); out[ok] = [([m.f32(at + 0x2C * i + 4 * k) for k in range(8)], m.u32(at + 0x2C * i + 0x20), m.u32(at + 0x2C * i + 0x24), told_text(m, m.u32(at + 0x2C * i + 0x28))) for i in range(4)]
    return f"four frames, values, picture, font, text {out[1]}, not readable: first frame still {out[0][0][0][:2]}", out[1] == [(UNIT, 0, 0, ""), ([5, 0, 7, 0, 2, 1, -1, 1], 77, 0, "word"), ([5, 6, 7, 8, 2, 3, -1, .5], 77, 88, "word"), ([5, 6, 7, 8, 2, 3, -1, .5], 99, 88, "word")] and out[0][0][0] == [no] * 8
def told_text(m, a): return m.read(a, 40).split(b"\0")[0].decode("latin1")
@case("animation.md Time", "a part reaches from the first to the last frame of its marker with f at least 0, frames below 0 between them included; without such a frame it is frame 0 alone; an animation without tracks has none", 1, True)
def parts():
    from ways_effects import plain
    m = plain(); a, _ = body(m, one=seen(-1, 0, 0, -1), gap=seen(-1, 0, -1, 2), none=seen(-1, -1, -1, -1), whole=seen(0, 0, 0, 0), small=seen(-.2, -1, .4, -1)); out = {}; f, n = m.alloc(4), m.alloc(4)
    def ask(name): m.call(0x47B250, f, n, eax=a, edx=m.text(name)); return m.i32(f), m.i32(n)
    for name in ("one", "GAP", "none", "whole", "small", "not there"): out[name] = ask(name)
    out["number of GAP, not there"] = m.call(0x47AFA0, m.text("GAP"), ebx=a), m.call(0x47AFA0, m.text("not there"), ebx=a), m.call(0x47B340, m.text("GAP"), ebx=a) & 255, m.call(0x47B340, m.text("not there"), ebx=a) & 255; m.put(m.u32(a + 0xC) + 4, 0); out["no tracks"] = ask("one")
    return f"(first frame, number) {out}", out == {"one": (1, 2), "GAP": (1, 3), "none": (0, 1), "whole": (0, 4), "small": (2, 1), "not there": (1, 2), "number of GAP, not there": (1, 0, 1, 0), "no tracks": (0, 0)}
@case("animation.md Time", "playing a part: place at its start, or 0.9999999 when it runs backwards, loop kind, count 0, rate only if it is not 0, mixing only if asked; changing to a part by 0x47b300 keeps rate, loop kind and count", 1, True)
def play_part():
    from ways_effects import plain
    out = {}
    for name, before, rate, mix in (("forward", 12., 20., 0), ("rate 0", 15., 0., 0), ("backwards", 12., -9., 7), ("rate 0, was backwards", -5., 0., 7), ("only changed", 12., None, 0), ("only changed, backwards", -4., None, 0)):
        m = plain(); a, rec = body(m, one=seen(0, 0, -1, -1), two=seen(-1, -1, 0, 0)); m.put(a + 4, .1); m.put(a + 8, before); m.put(a + 0x10, 1); m.put(a + 0x5C, 3); m.put(a + 0x94, .3)
        if rate is None: m.call(0x47B300, m.text("two"), ecx=a)
        else: m.call(0x47BC70, m.text("two"), 3, rate, esi=a, eax=mix)
        out[name] = round(m.f32(a + 4), 7), m.f32(a + 8), m.i32(a + 0x10), m.i32(a + 0x5C), m.f32(a + 0x94), (m.i32(a + 0x18), m.i32(a + 0x1C)), [m.i32(rec + 0x60 * i) for i in (0, 1)]
    return f"(place, rate, loop kind, count, last place, range, mixing of both tracks) {out}", out == {"forward": (0, 20, 3, 0, -1, (2, 2), [0, 0]), "rate 0": (0, 15, 3, 0, -1, (2, 2), [0, 0]), "backwards": (.9999999, -9, 3, 0, -1, (2, 2), [7, 0]), "rate 0, was backwards": (.9999999, -5, 3, 0, -1, (2, 2), [7, 0]), "only changed": (0, 12, 1, 3, -1, (2, 2), [0, 0]), "only changed, backwards": (.9999999, -4, 1, 3, -1, (2, 2), [0, 0])}
@case("animation.md Pose of a track, Drawing", "0x47b530 lets the pose stay until the hidden frame is reached for one track or, without a name, for all; 0x47ba20 shows the track anim_glow and hides all others; the feet: change of x of _ground x 0.01 x rate", 1, True)
def small_ones():
    from ways_effects import plain
    from animation_rules import st0
    m = plain(); tracks = dict(one=seen(0, 0), Anim_Glow=seen(0, 0), _ground=seen(0, 0, x=30.)); a, rec = body(m, **tracks); marks = lambda o: [m.read(rec + 0x60 * i + o, 1)[0] for i in range(3)]; out = {}
    m.call(0x47B530, ecx=a, eax=m.text("ANIM_GLOW")); out["one"] = marks(0x5D); m.call(0x47B530, ecx=a, eax=0); out["all"] = marks(0x5D); m.call(0x47BA20, a); out["groups"] = [m.i32(rec + 0x60 * i + 0x48) for i in range(3)]; m.put(a + 8, 20.); m.put(a + 4, .5); m.call(0x47B970, eax=a); out["feet"] = round(st0(m), 3); return f"{out}", out == {"one": [1, 0, 1], "all": [0, 0, 0], "groups": [-1, 0, -1], "feet": 6.0}
@case("animation.md Attachments", "ids that are empty, too large or of something gone, and kinds that do not exist, are passed over by all nine functions, and what is still there is reached; with nothing in it nothing happens", 5, True)
def stale():
    from ways_animation import crowd, ints, vector
    from ways_effects import plain
    calls = {"place": lambda m, h: m.call(0x406130, vector(m, 100., 200.), ecx=h), "matrix": lambda m, h: m.call(0x4066A0, vector(m, 2., 0., 100., 0., 2., 200., 0., 0., 1.), ecx=h), "colour": lambda m, h: m.call(0x4062B0, vector(m, 9, 8, 7, 6), ecx=h), "colours": lambda m, h: m.call(0x4063C0, vector(m, 9, 8, 7, 6), 1, vector(m, 1, 2, 3, 4), 1, vector(m, 5, 6, 7, 8), ecx=h), "scale": lambda m, h: m.call(0x406570, 3., ecx=h), "let go": lambda m, h: m.call(0x4069A0, ecx=h), "ended": lambda m, h: m.call(0x406AE0, ecx=h), "faded out": lambda m, h: m.call(0x406650, ebx=h), "drawn": lambda m, h: m.call(0x406830, m.alloc(0x100), 0, ecx=h)}
    good = True; out = {}
    def quiet(m):
        m.drawn = []
        for a, pop in ((0x47ADF0, 0), (0x52A600, 4), (0x526AE0, 0)): m.replace(a, lambda x, a=a, pop=pop: (x.drawn.append(hex(a)), x.ret(0, pop)))
    for name, f in calls.items():
        row = []
        for spoil in ("empty", "too large", "gone", "no such kind", "nothing in it"):
            m = plain(); h, c = crowd(m); quiet(m); n = m.i32(h + 0x300)
            for i in range(n):
                at = h + 0x30 * i
                if spoil == "empty": m.put(at, 0)
                elif spoil == "too large": m.put(at, 0x5FFFF)
                elif spoil == "gone": m.put(at, m.u32(at) + 0x10000)
                elif spoil == "no such kind": m.put(at + 4, 9)
            if spoil == "nothing in it": m.put(h + 0x300, 0)
            state = lambda: [m.read(c[k], size) for k, size in (("particles", 0xB0), ("trail", 0xEC), ("animation", 0xA0), ("inner", 0xA0), ("system", 0x2C))]; before = state(); f(m, h); row.append(state() == before and not m.drawn)
        m = plain(); h, c = crowd(m); quiet(m); before = [m.read(c[k], 0x2C) + m.read(c[k] + 0x2C, 0x6C) for k in ("particles", "trail", "animation", "inner")]; f(m, h); row.append(len(m.drawn) if name == "drawn" else sum(x != m.read(c[k], 0x98) for x, k in zip(before, ("particles", "trail", "animation", "inner")))); out[name] = row; good &= all(row[:5])
    return f"(untouched with ids empty, too large, gone, kind 9, none; number reached when all is right) {out}", good and all(v[5] > 0 for k, v in out.items() if k not in ("let go", "ended", "faded out"))
@case("animation.md Attachments", "0x406d90 ends animations of kind 115 only, and only through a right number; a new thing on an empty, wrong or ended attachment makes a new one, on a living one it is the next place", 2, True)
def kind_115():
    from ways_animation import crowd, pool
    from ways_effects import plain
    from animation_rules import hung
    out = {}
    for spoil in ("right", "empty", "too large", "gone", "inner gone"):
        m = plain(); hold = m.alloc(4); made = [hung(m, [UNIT])[0] for _ in range(3)]
        for a, kind in zip(made, (115, 114, 115)): m.put(a, kind); m.call(0x407050, 2, m.u32(a + 0x9C), 0., 0., ebx=hold)
        h = m.u32(pool(m, 3)) + 0x30C * (m.u32(hold) & 0xFFFF); right = m.u32(hold)
        if spoil == "inner gone": m.put(h, 0x5FFFF); m.put(h + 0x60, m.u32(h + 0x60) + 0x10000)
        m.put(hold, {"empty": 0, "too large": 0x5FFFF, "gone": right + 0x10000}.get(spoil, right)); m.call(0x406D90, eax=hold); out[spoil] = [m.read(a + 0x14, 1)[0] for a in made]
    new = {}
    for spoil in ("living", "empty", "too large", "wrong number", "ended"):
        m = plain(); hold = m.alloc(4); m.call(0x407050, 2, 5, 1., 2., ebx=hold); old = m.u32(hold); h = m.u32(pool(m, 3)) + 0x30C * (old & 0xFFFF); m.put(hold, {"empty": 0, "too large": 0x5FFFF, "wrong number": old + 0x10000}.get(spoil, old)); spoil == "ended" and m.write(h + 0x304, b"\1")
        m.call(0x407050, 2, 6, 3., 4., ebx=hold); h2 = m.u32(pool(m, 3)) + 0x30C * (m.u32(hold) & 0xFFFF); n = m.i32(h2 + 0x300); new[spoil] = m.u32(hold) != old, n, (m.u32(h2 + 0x30 * n - 0x30), m.f32(h2 + 0x30 * n - 0x30 + 0x10), m.f32(h2 + 0x30 * n - 0x30 + 0x1C))
    return f"kinds 115, 114, 115 ended {out}; (another attachment, things in it, the last) {new}", out == {"right": [1, 0, 1], **{k: [0, 0, 0] for k in ("empty", "too large", "gone", "inner gone")}} and new == {"living": (False, 2, (6, 3, 4)), **{k: (True, 1, (6, 3, 4)) for k in ("empty", "too large", "wrong number", "ended")}}
@case("animation.md The parts", "without 3D the pictures of kinds with flag 2 are copied, or stretched if larger or smaller, if they are upright, not mirrored and white; otherwise, or with 3D, drawn as triangles; clip and mode of the canvas are put back", 2, True)
def copied():
    from ways_effects import plain
    out = {}; I = (1., 0., 50., 0., 1., 60.); white = (255,) * 4
    for name, flags, d3, t, colour in (("whole", 2, 0, I, white), ("larger", 2, 0, (2., 0., 50., 0., 3., 60.), white), ("one way larger", 2, 0, (1., 0., 50., 0., 3., 60.), white), ("3D", 2, 1, I, white), ("no flag", 1, 0, I, white), ("tilted", 2, 0, (1., .5, 50., 0., 1., 60.), white), ("tilted the other way", 2, 0, (1., 0., 50., .5, 1., 60.), white), ("mirrored", 2, 0, (-1., 0., 50., 0., 1., 60.), white), ("upside down", 2, 0, (1., 0., 50., 0., -1., 60.), white), ("coloured", 2, 0, I, (255, 200, 255, 255))):
        m = plain(); log = []; m.replace(0x5E0E00, lambda x: x.ret(d3)); table = m.alloc(24); m.put(table + 12, 1, 0, flags); m.put(0x731C80, table); a = m.alloc(0xA0); m.put(a, 1); g = m.alloc(0x100); m.put(g + 4, m.alloc(0x100)); m.put(m.u32(g + 4) + 0x24, 800, 600); m.put(g + 0x20, 1, 2, 3, 4); m.put(g + 0x44, 1); at = m.alloc(36); m.put(at, *t, 0., 0., 1.); part = m.alloc(16); m.put(part, 0, 0, 20, 10); clip = m.alloc(16); m.put(clip, 5, 6, 70, 80); c = m.alloc(16); m.put(c, *colour)
        r = lambda x, p: tuple(x.i32(p + 4 * i) for i in range(4)); m.replace(0x59F2C0, lambda x: (log.append(("copied", x.i32(x.esp + 8), x.i32(x.esp + 12), r(x, x.arg(3)), r(x, g + 0x20), x.i32(g + 0x44))), x.ret(0, 16))); m.replace(0x59F850, lambda x: (log.append(("stretched", r(x, x.arg(1)), r(x, x.arg(2)), r(x, g + 0x20), x.i32(g + 0x44))), x.ret(0, 12))); m.replace(TRANSFORMED, lambda x: (log.append(("triangles",)), x.ret(0)))
        m.call(0x47A0E0, m.alloc(0x40), clip, c, 0, eax=a, ecx=part, edx=at, esi=g); out[name] = *log, r(m, g + 0x20), m.i32(g + 0x44)
    kind = {k: v[0][0] for k, v in out.items()}
    return f"{out}", kind == {k: {"whole": "copied", "larger": "stretched", "one way larger": "stretched"}.get(k, "triangles") for k in kind} and all(v[1:] == ((1, 2, 3, 4), 1) for v in out.values()) and out["whole"][0][1:3] == (40, 55) and out["larger"][0][1] == (30, 45, 40, 30) and out["whole"][0][4] == (5, 6, 70, 80)

# Particles
@case("particles.md Drawing", "a row or column beyond the picture's last is the last; with flag 2 the place is rounded to whole pixels, half away from 0 also left of and above the screen; no picture of its own nor of the one it comes from: nothing", 2, True)
def rows_and_places():
    from ways_effects import shown
    out = {f"row {r}, column {c}": shown(dict(frames=1), lambda m, s, e, p: m.put(m.u32(e) + 4, c, r))[0]["rect"] for r, c in ((0, 0), (1, 3), (5, 2), (0, 9))}
    def at(x, y): return shown(dict(flags=4), lambda m, s, e, p: m.put(p + 0x20, x, y))[0]["at"]
    for v in ((10.4, 20.6), (-10.4, -20.6), (-3.5, 7.5)): out[f"place {v}"] = at(*v)
    out["no picture"] = shown({}, lambda m, s, e, p: m.put(m.u32(e), 0)); return f"pictures of 20 x 10, 4 columns, 2 rows: {out}", [out[k][:2] for k in list(out)[:4]] == [(0, 0), (60, 10), (40, 10), (60, 0)] and out["no picture"] == []
@case("particles.md Going over", "an emitter that is already going over does not start again, but a second order adds another emitter of the target, which has nothing to do; those of the target itself are left; a CrossFadeDuration below 1 counts as 1", 2, True)
def fade_twice():
    from ways_effects import BURST, emitters, fade, plain, system
    out = {}
    for name, length in (("6", 6), ("0.4", .4), ("none", 0)):
        m = plain(); s = system(m, dict(BURST, x9C=0), dict(name="out", **({"x2C": length} if length else {}))); fade(m, s, "out"); e = emitters(m, s); n = len(e); counters = [m.i32(q + 0x5C) for q in e]; fade(m, s, "out"); again = emitters(m, s); out[name] = n, counters, len(again), [m.i32(q + 0x5C) for q in again]
    return f"CrossFadeDuration: (emitters, updates left of each, the same after a second order) {out}", out == {"6": (2, [6, 0], 3, [6, 0, 0]), "0.4": (2, [1, 0], 3, [1, 0, 0]), "none": (2, [0, 0], 2, [0, 0])}

# Plants, puzzles, modes
def top(m):
    """The number on top of the calculator, left there."""
    from unicorn.x86_const import UC_X86_REG_FPSW, UC_X86_REG_FP0
    low, high = m.u.reg_read(UC_X86_REG_FP0 + (m.u.reg_read(UC_X86_REG_FPSW) >> 11 & 7)); e = high & 0x7FFF; return (-1 if high >> 15 else 1) * low * 2. ** (e - 16383 - 63) if e else 0.
@case("plant_life.md Shooting", "the throwing types aim at where the middle of the zombie will be in 50 updates, less 30; 60 less for a zombie in state 53 and for a type 18 with its item, 40 less in state 59; at a type 25 the square of column 8; at least 40 far; nobody there: x 700; way / 120 in each update, up with height / 120 - 7", 4, True)
def aims():
    from audit_fight import plant, world, zombie
    out = {}; good = True
    for name, kind, at, more, less in (("usual", 0, 500, {}, 30), ("state 53", 0, 500, dict(x28=53), 90), ("type 18", 18, 500, dict(bbc=1), 90), ("type 18 without it", 18, 500, dict(bbc=0), 30), ("state 59", 14, 500, dict(x28=59), 70), ("near", 0, 130, {}, None), ("type 25", 25, 500, {}, 30), ("nobody", None, 0, {}, None)):
        for thrower in (32, 44):
            m = world(9); p = plant(m, thrower, 1, 2); z = zombie(m, kind, at, 2, **more) if kind is not None else 0; asked = []; m.u.hook_add(4, lambda u, a, size, d: asked.append(top(m)), None, 0x46D8FD, 0x46D8FD); m.u.ctl_flush_tb(); old = set(m.projectiles()); m.call(0x46D2A0, p, z, 2, 0); q = (set(m.projectiles()) - old).pop(); start = m.i32(q + 8), m.i32(q + 0xC); way = m.f32(q + 0x3C) * 120, (m.f32(q + 0x44) + 7) * 120
            want = 700 - start[0] if not z else 40 if name == "near" else asked[0] - start[0] - less; out[f"{name}, by {thrower}"] = round(way[0] - (0 if not z or name == "near" else asked[0] - start[0]), 1), round(way[1], 1), m.i32(q + 0x58), round(m.f32(q + 0x48), 3); good &= abs(max(40, want) - way[0]) < .6 and m.i32(q + 0x58) == 1
    return f"(way less the place in 50 updates, height, kind of flight, gravity) {out}", good
@case("plant_life.md Its place", "removing a plant ends its effects; a number that is empty, too large or of something gone is passed over", 2, True)
def plant_effects():
    from audit_fight import plant, world
    out = {}; good = True
    for spoil in ("right", "empty", "too large", "gone"):
        m = world(9); p = plant(m, 0, 3, 2); fx = m.u32(m.effects + 8); made = [m.call(0x47C750, edi=fx) & 0xFFFFFFFF for _ in range(7)]; dust = m.call(0x527340, edx=m.u32(m.effects)) & 0xFFFFFFFF; [m.put(a + 0x58, 0) for a in made]; ended = []; m.replace(FREE_ANIMATION, lambda x: (ended.append(x.ecx), x.ret())); m.replace(END_SYSTEM, lambda x: (ended.append(x.arg(0)), x.ret(0, 4)))
        spoiled = lambda n: {"right": n, "empty": 0, "too large": 0xFFFF | n & 0xFFFF0000, "gone": n + 0x10000}[spoil]; m.put(p + 0x8C, spoiled(m.u32(dust + 0x28))); [m.put(p + o, spoiled(m.u32(a + 0x9C))) for o, a in zip(range(0x94, 0xB0, 4), made)]; m.call(0x468DB0, eax=p); out[spoil] = len(ended); good &= sorted(ended) == (sorted(made + [dust]) if spoil == "right" else [])
    return f"of seven animations and a particle system ended {out}", good
FREE_ANIMATION, END_SYSTEM = 0x47B470, 0x524840
@case("minigames.md How a mode works", "the start of each mode (0x423280): message or its style, updates to the first wave where the mode sets them, wait of the belt, state and timer; messages only once and, in modes 1 to 15 and 31, only before the first round; without a board nothing of the levels", 8, True)
def begins():
    from audit_fight import world
    from ways_fight import spy
    from zombie_rules import byte
    out = {}; second = {}; flags = {}; belt = {}
    def start(m, level, board=1):
        said = []; m.replace(0x45F230, lambda q: (said.append((q.ecx, q.i32(m.board + 0x5604))), q.ret())); m.put(m.board + 0x55B4, 77, 77); m.put(m.challenge + 0x54, 0, 0, 0); m.put(m.u32(m.board + 0x158) + 0x88, 0); m.put(m.app + 0x868, m.board if board else 0); m.put(m.u32(m.board + 0x158) + 0x8C, 0)
        m.call(0x423280, m.challenge); msg = m.u32(m.board + 0x158); flying = m.i32(msg + 0x8C); return [q[0] for q in said] or ([flying] if flying else []), m.i32(m.board + 0x55B4), m.i32(m.board + 0x55B8), m.i32(m.challenge + 0x5C), (m.i32(m.challenge + 0x54), m.i32(m.challenge + 0x58))
    names = [(f"mode {k}", k, 1) for k in (1, 5, 6, 10, 11, 15, 17, 18, 20, 21, 22, 23, 24, 25, 26, 27, 28, 31, 33, 34, 36, 40, 41, 46, 47, 48)] + [(f"level {n}", 0, n) for n in (4, 5, 10, 15, 20, 25, 30, 40, 45)]
    for name, mode, level in names:
        m = world(level, mode); m.write(m.board + 0x55EC, bytes(24)); told = spy(m, 0x521af0, lambda q: q.i32(q.esp + 12)); out[name] = start(m, level); lies = m.i32(m.u32(m.board + 0x15C) + 0x5C); told and flags.update({name: told[0]}); belt.update({name: lies}) if name in ("mode 17", "mode 33", "level 5", "level 10") else None
        if mode in (1, 11, 23, 31): second[name] = start(m, level)[0]; m.write(m.board + 0x55EC, bytes(24)); m.put(m.challenge + 0x6C, 1); second[name + ", second round"] = start(m, level)[0]
    m = world(5, 0); out["level 5 without a board"] = start(m, 5, 0); usual = ([], 77, 77, 0, (0, 0)); want = {n: usual for n, *_ in names}; want["level 5 without a board"] = usual
    for k in (1, 5, 6, 10, 11, 15): want[f"mode {k}"] = ([7], *usual[1:])
    for k in (22, 36, 40): want[f"mode {k}"] = ([7], *usual[1:])
    for k in (20, 24): want[f"mode {k}"] = ([7], 200, 200, 0, (2, 100))
    for n in ("mode 17", "mode 33", "level 5"): want[n] = ([], 200, 200, 400, (0, 0))
    for n in ("mode 21", "mode 25", "mode 48", "level 25", "level 45"): want[n] = ([], 200, 200, 200, (0, 0))
    for n in ("mode 47", "level 40"): want[n] = ([], 200, 200, 200, (5, 400))
    for n in ("level 10", "level 20", "level 30"): want[n] = ([], 100, 100, 200, (0, 0))
    want["mode 26"] = ([], 200, 200, 200, (0, 9000)); want["mode 18"] = ([16], *usual[1:]); want["level 15"] = ([], 200, 200, 0, (0, 0)); want["mode 23"] = ([9], *usual[1:]); want["mode 31"] = ([13], *usual[1:]); want["mode 27"] = ([], 2400, 77, 0, (0, 0)); want["mode 28"] = want["mode 41"] = ([], 4500, 77, 0, (0, 0)); want["mode 34"] = ([], 5500, 77, 0, (0, 0)); wrong = {n: (out[n], want[n]) for n in out if out[n] != want[n]}
    return f"(style of the message, first wave, kept beside it, wait of the belt, (state, timer)) {out}; the same again {second}; flags named {flags}; first on the belt {belt}; others than read {wrong}", not wrong and flags == {"mode 1": 5, "mode 5": 5, "mode 6": 10, "mode 10": 10, "mode 31": 5} and belt == {"mode 17": 3, "mode 33": 3, "level 5": 3, "level 10": -1} and second == {"mode 1": [], "mode 1, second round": [], "mode 11": [], "mode 11, second round": [], "mode 23": [], "mode 23, second round": [9], "mode 31": [], "mode 31, second round": []}
@case("puzzles.md Aquarium", "a click in the water buys food: three pieces at most, other things on the board do not count; the edges x 80 to 720 and y 90 to 430; with 4 sun nothing", 2, True)
def food():
    from ways_plants import clear_items, game, item, sun, things
    out = {}
    for name, have, pieces, others, at in (("two pieces", 50, 2, 0, (300, 200)), ("three", 50, 3, 0, (300, 200)), ("two and three other things", 50, 2, 3, (300, 200)), ("4 sun", 4, 0, 0, (300, 200)), ("5 sun", 5, 0, 0, (300, 200)), ("x 79", 50, 0, 0, (79, 200)), ("x 80, y 90", 50, 0, 0, (80, 90)), ("x 720, y 430", 50, 0, 0, (720, 430)), ("x 721", 50, 0, 0, (721, 200)), ("y 89", 50, 0, 0, (300, 89)), ("y 431", 50, 0, 0, (300, 431))):
        m = game(23); clear_items(m); [item(m, 6, 0, 0) for _ in range(pieces)]; [item(m, 1, i, 0) for i in range(others)]; sun(m, have); m.call(0x42BAC0, m.challenge, *at); out[name] = len(things(m, 6)) - pieces, have - sun(m)
    return f"(pieces more, paid) {out}", [k for k, v in out.items() if v == (1, 5)] == ["two pieces", "two and three other things", "5 sun", "x 80, y 90", "x 720, y 430"] and set(out.values()) == {(1, 5), (0, 0)}
@case("minigames.md Slot machine", "the message from 1,900 sun comes once; the hint to pull again only while the reels stand, no message is up and the level goes on; a prize is given even if the level is over", 4, True)
def slot_end():
    from audit_fight import flag
    from ways_plants import coins, game, sun
    out = {}
    for name, off, v in (("usual", 0, 0), ("over", 0x5624, 1), ("ending", 0x561C, 5), ("won", 0x5618, 0), ("message up", None, 9)):
        m = game(18); sun(m, 500); made = coins(m); hint = []; m.replace(0x40fe90, lambda q: (hint.append(q.ebx), q.ret())); m.write(m.board + 0x55EC, b"\1"); line = m.u32(m.board + 0x158) + 0x88; m.put(line, v if off is None else 0); off and (flag(m, m.board + off, v) if off == 0x5624 else m.put(m.board + off, v)); row = []
        for turning in (0, 4): m.put(m.challenge + 0x54, turning); m.put(m.bank + 0x64, 0); hint.clear(); [m.put(m.bank + 0x5C + 0x50 * i, 0) for i in range(3)]; m.call(0x427370, m.challenge); row += [list(hint)]
        out[name] = row[0], row[1], len(made), m.i32(m.challenge + 0x54)
    said = []; m = game(18); m.write(m.board + 0x55EC, bytes(24)); m.replace(0x45F230, lambda q: (said.append(q.ecx), q.ret()))
    for have in (1899, 1900, 1950): sun(m, have); m.put(m.u32(m.board + 0x158) + 0x88, 100); m.call(0x427370, m.challenge); out[f"{have} sun"] = len(said)
    return f"(hint while the reels stand, while they stop, packets of three alike, state) and messages {out}", [v[0] for v in list(out.values())[:5]] == [[0x37], [], [], [], []] and all(v[1:] == ([], 3, 0) for v in list(out.values())[:5]) and [out[f"{n} sun"] for n in (1899, 1900, 1950)] == [0, 1, 1]
@case("board_small_parts.md Plants on packets", "a type 48 shows the type it stands for through a filter, one kind for 4, 12, 16, 17 and 36, the other for the rest; 13 types come ready made at a size up to 1, larger ones and all others from the animation", 2, True)
def packet_plants():
    from draw_rules import canvas, world
    out = {}; m = world(9); g = canvas(m); log = []; m.replace(0x44BA30, lambda x: (log.append(("filter", x.eax)), x.ret(4242))); m.replace(0x520CA0, lambda x: (log.append(("cell", x.arg(3))), x.ret(0))); m.replace(DRAW_CACHED, lambda x: (log.append(("animation", x.edi)), x.ret(0, CACHED_POP)))
    def ask(kind, stands=-1, size=1.0): log.clear(); m.put(g + 0x10, size, size); m.call(0x4959B0, 10., 20., kind, ebx=stands & 0xFFFFFFFF, ecx=g); return [e[0] for e in log], [e[1] for e in log if e[0] == "filter"], [e[1] for e in log if e[0] == "cell"]
    ready = [k for k in range(48) if "cell" in ask(k)[0]]; out["ready made at 1"] = ready; out["cells"] = [ask(k)[2][0] for k in (4, 6, 12, 23, 27, 30, 41, 47, 32, 34, 39, 44, 46)]; out["at 0.5"] = [k for k in range(48) if "cell" in ask(k, size=.5)[0]]; out["at 1.5"] = [k for k in range(48) if "cell" in ask(k, size=1.5)[0]]
    kinds = {k: ask(48, k)[1] for k in range(48)}; out["filter by type"] = {f: [k for k, v in kinds.items() if v == [f]] for f in sorted({v[0] for v in kinds.values() if v})}; out["48 alone"] = ask(48)
    return f"{out}", ready == out["at 0.5"] == [4, 6, 12, 23, 27, 30, 32, 34, 39, 41, 44, 46, 47] and out["cells"] == [*range(13)] and out["at 1.5"] == [] and out["filter by type"][1] == [4, 12, 16, 17, 36] and len(kinds) == sum(map(len, out["filter by type"].values())) and out["48 alone"][1] == []
DRAW_CACHED, CACHED_POP = 0x46c4d0, 0

@case("framework_fonts.md Layers in use", "a layer counts if the point size lies in its range (an upper end of -1 is none), all its required tags are there and none of its excluded ones; tags in any case of letters; chosen anew after each change; a scale of 2 doubles the widths", 1, True)
def layers():
    from pixel_rules import Fonts
    f = Fonts(); f.size = (32, 32); m = f.q.m; line = "CreateLayer {0}; LayerSetImage {0} 'x'; LayerSetAscent {0} 8; LayerSetCharWidths {0} ('A') ({1}); LayerSetImageMap {0} ('A') ((0,0,6,8)); "
    font = f.load((line.format("Base", 2) + line.format("Sized", 13) + "LayerPointRange Sized 5 10; " + line.format("Open", 7) + "LayerPointRange Open 20 -1; " + line.format("Without", 9) + "LayerExcludeTags Without ('x','y'); LayerPointRange Without 0 15; " + line.format("With", 11) + "LayerRequireTags With ('x','z'); LayerPointRange With 0 15; SetDefaultPointSize 12;").encode()); out = {}
    width = lambda: m.call(0x5A9460, 65, 0, ecx=font, limit=0); tag = lambda t, add=1: m.call(0x5AA380 if add else 0x5AA430, string(m, t), ecx=font); size = lambda n: m.call(0x5AA300, n, ecx=font)
    for name, change in (("12", lambda: None), ("5", lambda: size(5)), ("10", lambda: size(10)), ("11", lambda: size(11)), ("4", lambda: size(4)), ("tag X", lambda: tag("X")), ("tags x, z", lambda: tag("z")), ("tags x, y, z", lambda: tag("Y")), ("x and z gone", lambda: (tag("x", 0), tag("Z", 0))), ("none", lambda: tag("y", 0)), ("20", lambda: size(20)), ("99", lambda: size(99)), ("99, twice as large", lambda: m.call(0x5AA320, *halves(2.), ecx=font))): change(); out[name] = width()
    return f"widths 2 always, 13 from 5 to 10, 7 from 20 on, 9 without x and y, 11 with x and z: point size or tags: widest {out}", list(out.values()) == [9, 13, 13, 9, 9, 2, 11, 11, 2, 9, 7, 7, 14]
@case("particles.md Going over", "what counts as given: a colour by the emitter's curve, the particle's or an emitter's colour that is not 1 (so 255 always, only a set 1 not); the angle by a spin curve or flags 1 and 2; the place by radius, shift or box of the emitter", 3, True)
def given():
    from ways_effects import BURST, emitters, fade, look, particles, plain, step, system
    out = {}
    def go(a, b, change=lambda m, es: None):
        m = plain(); s = system(m, dict(BURST, x9C=0, **a), dict(name="out", x2C=11, x9C=0, x24=50, **b)); fade(m, s, "out"); p = next(q for e in emitters(m, s) for q in particles(m, e) if m.u32(q + 0x34)); step(m, s, 5); change(m, emitters(m, s)); o = m.alloc(0x40); m.call(0x525E10, p, o); return list(m.read(o, 8)), look(m, p)
    def one(m, es): [m.put(e + 0x3C, 1, 1, 1, 1) for e in es]
    def bare(m, es):
        for e in es:
            for o in (0xB0, 0xB8, 0xC0, 0xC8, 0xE8, 0xF0, 0xF8, 0x100, 0x120, 0x128): m.put(m.u32(e) + o, 0)
    out["usual"] = go({}, {})[0]; out["set to 1"] = go({}, {}, one)[0]; out["no curves at all"] = go({}, {}, lambda m, es: (one(m, es), bare(m, es)))[0]; out["shift"] = go(dict(x5C=30), {})[0]; out["box, radius"] = go(dict(x6C=30), dict(x54=5))[0]; out["shift down"] = go({}, dict(x64=5))[0]; out["box down"] = go({}, dict(x74=5))[0]; out["flag 1"] = go(dict(flags=1), {})[0]; out["flag 2"] = go({}, dict(flags=2))[0]; out["spin"] = go(dict(x10C=50), {})[0]; out["angle"] = go({}, dict(x114=50))[0]; out["red of the system"] = go(dict(xAC=.5), {}, one)[0]; out["size"] = go(dict(x11C=2), {})[0]
    usual = [1, 1, 1, 1, 0, 0, 0, 0]; place = usual[:7] + [1]; angle = usual[:6] + [1, 0]; return f"after going over, given (red, green, blue, alpha, size, stretch, angle, place): {out}", out == {"usual": usual, "set to 1": [0] * 8, "no curves at all": [0] * 8, "shift": place, "box, radius": place, "shift down": place, "box down": place, "flag 1": angle, "flag 2": angle, "spin": angle, "angle": angle, "red of the system": [1] + [0] * 7, "size": usual[:4] + [1, 0, 0, 0]}
@case("particles.md Trail", "alpha is kept between 0 and 255; a piece at the oldest end without a direction (two places on one spot) is not worked out but counted all the same, so its two triangles go out with whatever lay in memory and colour 0; a trail that is gone draws nothing", 1, True)
def trail_ends():
    from ways_animation import band, flag, trail
    from ways_effects import plain
    out = {}
    for name, points, alpha, over in (("alpha 3", [(0, 0), (100, 0)], 3, 0), ("alpha -1", [(0, 0), (100, 0)], -1, 0), ("alpha 0.5", [(0, 0), (100, 0)], .5, 0), ("same spot first", [(0, 0), (0, 0), (100, 0)], 1, 0), ("all on one spot", [(5, 5)] * 3, 1, 0), ("gone", [(0, 0), (100, 0)], 1, 1)):
        m = plain(); t = trail(m, points, x18=[(0, 10, 10, 1, 1)], x20=[(0, 1, 1, 1, 1)], x28=[(0, alpha, alpha, 1, 1)], x30=[(0, 1, 1, 1, 1)]); over and flag(m, t + 0xA4); r = band(m, t); out[name] = (r[0][1], sorted({v[4] for v in r[0][2] if any(v)}), sum(v[4] == 0 for v in r[0][2])) if r else None
    return f"(triangles handed on, alpha, corners of colour 0) {out}", [out[k][1] for k in ("alpha 3", "alpha -1", "alpha 0.5")] == [[255], [0], [128]] and out["same spot first"][::2] == (4, 6) and out["all on one spot"][::2] == (4, 12) and out["gone"] is None

def run(i):
    start = time.time()
    try: text, good = CASES[i][3](); return i, text, ("read again" if CASES[i][4] else "agrees") if good else "DIFFERS", time.time() - start
    except Exception as e: import traceback; return i, f"not run: {type(e).__name__} {str(e)[:300]} at lines {[t.lineno for t in traceback.extract_tb(e.__traceback__) if 'ways_fight2' in t.filename][1:]}", "?", time.time() - start

if __name__ == "__main__":
    wanted = [i for i, c in enumerate(CASES) if not sys.argv[1:] or any(a in c[3].__name__ for a in sys.argv[1:] if a != "--time")] or list(range(len(CASES)))
    with ProcessPoolExecutor(5) as pool: done = {r[0]: r for r in pool.map(run, sorted(wanted, key=lambda i: -CASES[i][2]))}
    for i in wanted: note, text, _, f, _ = CASES[i]; _, got, verdict, took = done[i]; print(f"{note}: {text} | {got} | {verdict}" + (f" [{f.__name__} {took:.1f} s]" if "--time" in sys.argv else ""))
    print(f"{len(wanted)} cases, " + ", ".join(f"{sum(done[i][2] == v for i in wanted)} {w}" for v, w in (("agrees", "agree"), ("read again", "read again"), ("DIFFERS", "differ"), ("?", "without an answer"))))
    sys.exit(any(done[i][2] in ("DIFFERS", "?") for i in wanted))
