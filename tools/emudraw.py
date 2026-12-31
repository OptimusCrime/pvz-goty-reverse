#!/usr/bin/env python3
"""For tools/emutest.py: what the drawing functions (src/pvzre/game/draw_*.cpp) need: pictures, a font and a target of our own, stand-ins that note
what reaches the framework (which picture, where, with which matrix, colour, mode and state of the page), and the states single functions ask for.

The stand-ins are there only while such a function is tested. Nothing here changes what is compared; what is noted is compared like every other call outside.
"""
import random
import struct
import emuboard
from emulate import REPLACED
f32 = lambda v: struct.unpack("<I", struct.pack("<f", v))[0]
SLOTS = REPLACED + 0x3000  # of the emulator's region for stand-ins the end, which nobody else reaches
STATES = {}  # name of a function -> what makes its states
LONG = ("Text_DrawWithTransform",)  # a text of more letters than it has places for
def state(*names): return lambda f: (STATES.update({n: f for n in names}), f)[1]

def prepare(b):
    """Things made once, with the level: a target with its table, pictures, one with cells, an atlas, a font, room for lists."""
    m = b.m; page = b.places["Graphics*"][0]; b.drawing = d = type("Drawing", (), {})(); room = m.alloc(0x3000)
    d.table = room; d.target = room + 0x100; d.pictures = [room + 0x200 + 0x60 * i for i in range(4)]; d.rows = room + 0x800; d.flags = room + 0x7C0; d.atlas = room + 0x400; d.matrix = room + 0x780; d.words = room + 0x500
    m.put(d.table + 0x34, 0x59CE30); m.put(d.target, d.table); m.put(m.u32(page + 4), d.table); m.put(d.target + 0x6C, d.target + 0x40); m.put(d.target + 0x40 + 0x30, 0x6F0000); m.put(m.u32(page + 4) + 0x6C - 0x40, 0)
    for i, p in enumerate(d.pictures): m.put(p + 0x24, 80 * (i + 1), 60 + i, 1); m.put(p + 0x30, (1, 4, 12, 3)[i], (1, 1, 2, 8)[i])
    d.page = page; d.many = m.alloc(0x500); d.files = m.alloc(12 * 200)
    d.font = m.alloc(0x60); m.put(d.font, 0x6FDF4C, 19, 5); d.fonts = m.alloc(8); m.put(d.fonts, d.font, m.u32(0x72EDE4))   # another font than the one all variables hold
    letters = m.alloc(0x40); m.write(letters, b"FONT\0\0\0\0RED\0\0\0\0\0JOIN\0\0\0\0PLAIN\0\0\0"); d.marks = m.alloc(0x80)  # marks: a font, a colour with other distances, line ends as blanks, everything as it was
    m.put(d.marks, letters, d.fonts, 0, 0, 0, 0, 0, 0, letters + 8, 0, 200, 10, 20, 255, 7, 0, letters + 16, d.fonts + 4, 0, 0, 0, 0, -3, 1, letters + 24, 0, 9, 9, 9, 99, 0, 0)
    # the pool's pictures, and a graphics card that is only asked what lies beyond the edges of a picture
    d.water = m.alloc(0x40); device = m.alloc(4); table = m.alloc(0x98); beyond = m.alloc(16); m.put(d.water + 0x20, device); m.put(device, table); m.put(table + 0x94, beyond)
    m.replace(beyond, lambda x: (b.outside.append(f"beyond the edges {x.arg(0):#x} {x.arg(1)} {x.arg(2)} {x.arg(3)}"), x.ret(7, 16))[1])
    d.base = [m.alloc(0x40) for _ in range(6)]; [m.put(a + 0x24, 700 + 5 * i, 250 + i, 1, 1, 1) for i, a in enumerate(d.base)]
    d.long = m.alloc(0x800); d.rect = m.alloc(0x40); d.mark = m.alloc(0x40)
    # a font with layers: a ring of nodes, each with its layer; shapes of letters with the distances to the next
    d.layered = m.alloc(0x60); d.data = m.alloc(0x100); d.ring = m.alloc(0x40); d.nodes = [m.alloc(0x40) for _ in range(3)]; d.layers = [m.alloc(0x110) for _ in range(3)]; d.shapes = [m.alloc(0x40) for _ in range(4)]; d.kerns = m.alloc(0x20); d.ends = m.alloc(0x20); d.rects = m.alloc(0x40)
    m.put(d.layered, 0x6FDF4C); m.put(d.layered + 0x14, d.data); m.put(d.layered + 0x4C, d.ring); m.put(d.kerns, d.kerns, d.kerns, d.kerns, 0, -2); m.put(d.rects, 0, 0, 11, 13, 5, 7, 9, 21, 16, 0, 8, 30)
    for i, n in enumerate(d.nodes): m.put(d.ring if i == 0 else d.nodes[i - 1], n); m.put(n, d.ring, 0, 0, d.layers[i], d.pictures[i])
    for i, s in enumerate(d.shapes): m.put(s + 0x18, s + 0x18, 0, 0, 0, 0, 0, d.ends); m.put(s + 0x10, i - 1, 2 * i, ); m.put(s + 0x38, 6 + 3 * i, (0, 5, -200, 200)[i])
    # one part of an animation in different looks: frames that are all alike, more than any animation has
    d.atlas = m.alloc(0x510); [m.put(d.atlas + 20 * i, 3 * i, 5, 10 + i, 12, p) for i, p in enumerate(d.pictures)]; m.put(d.atlas + 0x500, 4, d.pictures[2]); d.looks = []; text = m.alloc(0x10); m.write(text, b"some\0")
    for shown, alpha, what, font, words in ((0.0, 1.0, d.pictures[1], 0, 0), (2.0, .5, 2, 0, 0), (1.0, 1.0, 1, 0, 0), (0.0, .75, 0, d.font, text), (0.0, 1.0, 0, 0, 0), (-1.0, 1.0, 3, 0, 0), (5.0, 0.0, d.pictures[2], 0, 0), (6.0, 1.0, d.pictures[3], d.font, text), (0.0, 1.0, 0, d.font, 0x6EB2E8), (0.0, 1.5, 0, 0, 0)):
        at = m.alloc(0x2C * 400); d.looks.append(at); m.write(at, struct.pack("<8f3I", 3.0, -4.5, 0.0, 10.0, 1.0, .8, shown, alpha, what, font, words or 0x6EB2E8) * 400)
    # the light on the pool: noise, the page it is made on, the picture the noise comes from
    d.pool = m.alloc(0x120); light, noise, source, bits = d.pool + 0x20, m.alloc(0x10000), d.pool + 0xA0, m.alloc(0x40000); seed = random.Random(3)
    m.write(noise, bytes(seed.choice((0, 90, 128, 150, 200, 255, seed.randrange(256))) for _ in range(0x10000))); m.write(bits, seed.randbytes(0x40000)); m.put(d.pool, noise, light, m.app, 0); m.put(light + 0x38, m.alloc(0x8010)); m.put(source + 0x38, bits); d.made = m.alloc(0x19000)

# address -> registers, words on the stack, bytes it takes off, which value is the page (None: none), {value: bytes it points to}, result (None: eax stays)
NOTED = {
    0x59CE30: (("ecx",), 9, 36, None, {4: 36, 5: 16, 6: 16, 8: 16}, None),            # the target's own: a picture through a matrix
    0x56D6D0: (("ecx",), 10, 40, None, {3: 16, 5: 16, 6: 36}, 1),                     # the same by the graphics card
    0x5210D0: (("edi",), 0, 0, None, {}, None),
}
def some_text(x, at): return x.read(x.u32(at + 4) if x.u32(at + 0x18) > 15 else at + 4, x.u32(at + 0x14))
TRACK = {
    0x44A8A0: (("esi",), 1, 4, 1, {}, None), 0x44A9C0: (("eax", "edi"), 6, 24, 2, {0: 16, 4: 36, 5: 16, 7: 16}, None),                     # pieces of one picture collected
    0x44BA30: (("eax",), 1, 0, None, {}, lambda x: x.b.drawing.pictures[x.eax % 3 + 1]),                                                 # another colour
}
LETTERS = {0x5201C0: (("edx",), 4, 0, 1, {0: some_text, 3: 36, 4: 16}, None)}
PARTS = {0x435560: (("ebx",), 1, 4, 1, {}, None), 0x476570: (("ecx",), 1, 4, 1, {}, None), 0x542D60: (("edi", "ebx"), 0, 0, 1, {}, None), 0x548C40: (("eax",), 1, 4, 1, {}, None), 0x46BEE0: ((), 2, 8, 1, {}, None), 0x530A00: (("ecx", "eax", "edi"), 0, 0, 2, {}, None),
    0x46B890: (("ebx",), 1, 4, 1, {}, None), 0x43D170: (("ebx",), 1, 4, 1, {}, None), 0x476900: (("eax",), 1, 4, 1, {}, None), 0x54B4A0: (("edi", "ebx"), 1, 4, 1, {}, None), 0x5416B0: (("edi",), 1, 4, 1, {}, None), 0x526AE0: (("edi", "ebx"), 0, 0, 1, {}, None),
    0x47ADF0: (("edi", "esi"), 0, 0, 1, {}, None), 0x4195D0: (("ecx", "eax"), 1, 4, 2, {}, None), 0x41E300: (("edi",), 1, 4, 1, {}, None), 0x41DFF0: ((), 2, 8, 1, {}, None), 0x42A620: (("esi", "edi"), 0, 0, 1, {}, None), 0x41D920: (("eax",), 1, 4, 0, {}, None),
    0x419720: (("ebx",), 1, 4, 1, {}, None), 0x41B310: (("eax", "ecx"), 0, 0, 1, {}, None), 0x41DB50: (("edi",), 1, 4, 0, {}, None), 0x45EC90: (("edx", "ecx"), 0, 0, 1, {}, None), 0x41D720: (("eax", "ebx"), 0, 0, 1, {}, None), 0x451D10: (("eax",), 1, 4, 0, {}, None), 0x451C40: (("ecx", "eax"), 0, 0, 1, {}, None)}
ONLY = {0x47A310: TRACK | LETTERS, 0x45F920: LETTERS, 0x45FC00: LETTERS, 0x495D30: LETTERS, 0x4959B0: {0x44BA30: TRACK[0x44BA30]}, 0x4526D0: {0x495D30: ((), 9, 0, 0, {}, None), 0x4780C0: (("ecx", "ebx", "eax"), 2, 8, 0, {}, None), 0x47ADF0: (("esi",), 0, 0, 0, {}, None)}, 0x419D50: PARTS, 0x41E590: {0x419D50: ((), 2, 8, 1, {}, None)}}  # more for single functions: what they only hand on
def begin(b, address):
    """The stand-ins for one test; the function under test itself is never one."""
    m = b.m; d = b.drawing; d.there = {}
    def put(at, action):
        if at == address: return
        slot = SLOTS + 16 * len(d.there); d.there[at] = bytes(m.u.mem_read(at, 5)), m.stand_ins.get(at); m.stand_ins[at] = slot; m.of[slot] = at; m.actions[slot] = action; m.u.mem_write(at, b"\xe9" + struct.pack("<i", slot - at - 5))
    def noting(at, registers, words, pop, page, inside, result):
        def noted(x):
            values = [getattr(x, r) & 0xFFFFFFFF for r in registers] + [x.arg(i) for i in range(words)]
            if page is not None: values[page] = x.read(values[page] + 8, 0x42).hex()
            for i, n in inside.items(): values[i] = (str(n(x, values[i])) if callable(n) else x.read(values[i], n).hex()) if values[i] else 0
            b.outside.append(f"{at:#x} {values} {x.read(0x731C86, 1).hex()}"); x.ret(result(x) if callable(result) else result, pop)
        return noted
    m.b = b
    for at, row in (NOTED | ONLY.get(address, {})).items(): put(at, noting(at, *row))
    put(0x571DE0, lambda x: x.ret(x.u32(d.flags)))
    put(0x5A9460, lambda x: x.ret(4 + (x.arg(0) & 3) + (x.arg(1) & 1), 8)); put(0x5AA720, lambda x: x.ret(0)); put(0x5A9340, lambda x: x.ret(x.arg(0) & 0xFF ^ 1, 4)); put(0x5A1FE0, lambda x: x.ret(d.shapes[x.arg(0) & 3], 4))
    put(0x521C90, lambda x: (x.put(x.arg(0), x.edi, d.kerns if x.read(x.arg(1), 1)[0] & 4 else d.ends), x.ret(x.arg(0), 8))[1]); put(0x521D20, lambda x: x.ret(d.rects + 16 * (x.read(x.arg(0), 1)[0] % 3), 8))
    if address == 0x470F40: put(0x5ABDC0, lambda x: (b.outside.append(f"construct {x.ecx:#x}"), x.ret(x.ecx))); put(0x69FD92, lambda x: x.ret(d.made)); put(0x68EAD7, lambda x: x.ret(d.made + (0x100 if x.arg(0) == 0x8004 else 0x8200)))
    if address == 0x4712B0:
        note = b.outside.append
        put(0x567F30, lambda x: (note(f"result {x.arg(0)} {x.arg(1):#x}"), x.ret(0))[1]); put(0x471170, lambda x: (note(f"light {x.eax:#x}"), x.ret(0))[1])
        put(0x59FA30, lambda x: (note(f"triangles {x.arg(0):#x} {x.read(x.arg(1), 60 * x.arg(2)).hex()} {x.read(x.ecx + 8, 0x42).hex()}"), x.ret(0, 12))[1])
    places = {}
    def written(x, at, w, place=0):  # a text made by the original: a long one lies elsewhere
        to = at + 4 if len(w) < 16 else d.long + 0x200 + 0x40 * place; x.write(to, w + b"\0"); x.put(at + 0x14, len(w), 15 if len(w) < 16 else 47)
        if len(w) > 15: x.put(at + 4, to)
        x.ret(at)
    def number(x): w = (b"12", b"", b"12345", b"a longer result than usual")[x.u32(d.flags + 0x3C) % 4]; b.outside.append(f"number {x.read(x.arg(1), 32).split(bytes(1))[0]} {x.arg(2) if x.arg(2) < 0x10000 else 0}"); written(x, x.arg(0), w)
    def translated(x): name = x.read(x.ecx, 24).split(bytes(1))[0]; b.outside.append(f"translated {name}"); places.setdefault(name, 1 + len(places)); written(x, x.esi, name[:9] if x.u32(d.flags + 0x40) & 1 else b"words that are longer " + name[:8], places[name] % 20)
    if address in (0x41A9C0, 0x41B3C0, 0x41BBB0): put(0x527D50, translated)
    if address == 0x41E590: put(m.u32(m.u32(m.app) + 0x124), lambda x: (b.outside.append(f"dialog {x.arg(0)}"), x.ret(int(x.arg(0) == x.u32(d.flags + 0x3C)), 4))[1])
    if address in (0x45FC00, 0x495D30, 0x41A9C0, 0x41B3C0, 0x41BBB0): put(0x607010, number)
    put(0x5A9780, lambda x: x.ret(4 + (x.arg(0) & 3), 4))
    m.u.ctl_flush_tb()
def end(b):
    m = b.m; d = b.drawing
    for at, (code, before) in d.there.items():
        m.u.mem_write(at, code); m.stand_ins.pop(at)
        if before is not None: m.stand_ins[at] = before
        body = b.dll.bodies.get(at)
        if body: from emutest import AT; m.u.mem_write(body, bytes(b.dll.image[body - AT:body - AT + 5]))
    d.there = {}; m.u.ctl_flush_tb()
def case(b, pokes, name, places, args, regs, stack, exact, rng, general=()):
    if name in ("Board_DrawSorted", "Hand_Draw", "Board_DrawHeldGardenTool", "Board_Draw", "Message_Draw", "Message_DrawLetters", "Board_DrawProgressMeter", "Board_DrawLevelName", "Board_DrawGardenTools"): [f(rng) for f in general]
    s = emuboard.Scene(b, pokes, places, args, regs, stack, exact, rng); s.d = b.drawing; s.name = name; page(s)
    if name in STATES: STATES[name](s)

def page(s):
    """The page: moved or not, with a colour or not, over or added, smoothed or not, cut off or not."""
    p = s.d.page; r = s.rng
    if s.chance(.6): s.set(p, {8: r.choice((0.0, 12.5, -30.0)), 0xC: r.choice((0.0, 7.0, -3.25)), 0x44: r.randrange(2)}); s.set(p, {0x30: r.randrange(256), 0x34: r.randrange(256), 0x38: r.randrange(256), 0x3C: r.choice((0, 1, 128, 255))}); s.pokes[p + 0x48, 1] = r.randrange(2); s.pokes[p + 0x4B, 1] = r.randrange(2)
    if s.chance(.4): s.set(p, {0x20: r.choice((0, 0, 30)), 0x24: r.choice((0, 0, 20)), 0x28: r.choice((800, 800, 400)), 0x2C: r.choice((600, 600, 300))})
def picture(s): return s.rng.choice(s.d.pictures)
def card(s): s.pokes[0x731CDC, 4] = s.app; s.set(s.app, {0x3A0: s.d.flags}); s.pokes[s.d.flags + 0x38, 1] = s.rng.randrange(2)  # with a graphics card or without

@state("Image_DrawCellPlain", "Image_DrawCellScaledCentre", "Image_DrawCellScaled", "Image_DrawScaled", "Image_DrawScaledCentre", "Image_DrawStretched")
def cells(s): s.give("picture", picture(s)); [s.give(n, f32(s.rng.choice((1.0, .5, -1.0, 1.7, 0.0)))) for n in ("scaleX", "scaleY")]; [s.give(n, s.rng.randrange(5)) for n in ("cell", "column", "row")]
@state("Image_DrawTransformed")
def transformed(s):
    d = s.d; r = s.rng; card(s); p = picture(s); s.give("picture", p); s.set(p, {0x44: r.choice((0, 0x1000, 0x1200, 0x200))}); s.set(d.page, {4: d.target}); s.set(d.flags, {0: r.randrange(2)}); s.give("mode", r.randrange(2))
    s.give("matrix", d.matrix); s.set(d.matrix, {4 * i: r.uniform(-2, 2) for i in range(9)}); s.give("part", d.matrix + 0x24); s.set(d.matrix, {0x24: 0, 0x28: 0, 0x2C: 80, 0x30: 60}); s.give("clip", d.page + 0x20); s.give("colour", d.page + 0x30)
    for at in (0x20, 0x24, 0x28, 0x2C):
        if s.chance(.1): s.set(d.page, {at: 5})
@state("Text_DrawCentred")
def line(s): s.give("font", s.m.u32(0x72F2EC)); s.give("how", s.rng.randrange(4)); s.give("x", s.rng.randrange(800))

WORDS = (b"one two three {RED}four {FONT}five  six", b"a", b"", b"line\nnext line\n", b"averylongwordwithoutanyblank and then", b"{JOIN}one\n two   {PLAIN}x {RED}{FONT}", b"open { mark", b"two \n\n words {JOIN}\n end\n", b"  blank  first", b"{RED}", b"with {other} mark", b"{JOIN}abcdefgh \n\nijklmnop \n x \n  y")
def text(s, at, letters=None):
    """A text by its place: short ones inside the record, longer ones elsewhere."""
    m = s.m; w = letters if letters is not None else s.rng.choice(WORDS); to = at + 4 if len(w) < 16 else s.d.long; s.set(at, {0x14: len(w), 0x18: 15 if len(w) < 16 else 0x3F})
    if to != at + 4: s.set(at, {4: to})
    [s.pokes.__setitem__((to + i, 1), c) for i, c in enumerate(w + b"\0")]
def marks(s): s.set(0x723ACC, {0: s.d.marks}); s.set(0x7254D0, {0: 4})
@state("Text_DrawLine")
def one_line(s):
    d = s.d; r = s.rng; marks(s); text(s, s.arg("text")); s.give("marks", d.mark); s.set(d.mark, {0: 0x6EB2E8, 4: d.fonts + 4 * r.randrange(2), 8: 1, 0xC: 2, 0x10: 3, 0x14: 255, 0x18: 0, 0x1C: r.randrange(2)})
    s.give("how", r.randrange(7)); s.give("draws", r.randrange(2)); s.give("start", r.choice((0, 0, 4))) if s.now(s.arg("text") + 0x14) > 4 else s.give("start", 0); s.give("count", r.choice((-1, -1, 0, 3, 12, 100)))
def wrapped(s):
    r = s.rng; marks(s); text(s, s.arg("text")); s.give("frame", s.d.rect); s.set(s.d.rect, {0: r.choice((0, 40)), 4: r.choice((0, 100, 590, -30)), 8: r.choice((40, 90, 300, 3, 60, -5)), 0xC: r.choice((50, 200))}); s.give("font", s.now(s.d.fonts + 4 * r.randrange(2))); s.give("how", r.randrange(7))
    if s.chance(.5): s.set(s.d.page, {0x24: 0, 0x2C: 600})
@state("Text_DrawLines")
def lines(s):
    wrapped(s); s.give("alpha", 255); s.give("red", 30)
    if s.chance(.1): text(s, s.arg("text"), b"some words" + b" " * 60)  # the line ends among the blanks at the end
@state("Text_DrawWrapped")
def framed(s): wrapped(s); s.give("colour", s.d.page + 0x30)
@state("Text_DrawWithTransform")
def by_letters(s):
    d = s.d; r = s.rng; text(s, s.arg("text"), b"abcx" * 400 if s.chance(.02) else r.choice((b"abc", b"x", b"", b"two words of it", b"dg", b"a longer text than that"))); s.give("font", d.layered); s.pokes[d.data + 0x88, 1] = r.random() < .9; s.give("matrix", d.matrix); s.set(d.matrix, {4 * i: r.uniform(-2, 2) for i in range(9)}); s.give("colour", d.page + 0x30)
    scale = struct.unpack("<2I", struct.pack("<d", r.choice((1.0, 1.0, .5, 1.3)))); s.set(d.layered, {0x18: r.choice((10, 10, 14)), 0x58: scale[0], 0x5C: scale[1]})
    for i, a in enumerate(d.layers):
        s.set(a, {0x90 + 4 * k: r.choice((255, 255, 100, 0, 400)) for k in range(4)} | {0xA0 + 4 * k: r.choice((0, 0, 40)) for k in range(4)} | {0xD8: r.choice((-1, -1, 0, 1)), 0xDC: i, 0xE0: r.choice((0, 3)), 0xE4: r.choice((0, 1)), 0xF0: r.choice((0, 10, 10)), 0xF4: 17, 0x108: r.choice((0, 0, 1, -3, 300, -300)), 0x10C: r.randrange(2)})
        if s.chance(.1): s.set(d.nodes[i], {0x10: 0})
@state("Board_SortDrawList2", "Board_SortDrawList")
def rows(s):
    r = s.rng; n = r.choice((0, 1, 2, 5, 20, 40, 90)) if s.arg("patience") is not None else r.choice((1, 2, 5, 20)); high = r.choice((3, 1000)); s.give("first", s.d.many); s.give("last", s.d.many + 12 * n); s.give("before", 0x419B50); s.give("patience", r.choice((n, n, 0, 1, 2, 7)))
    way = r.choice((0, 0, 0, 1, -1))
    for i in range(n): s.set(s.d.many + 12 * i, {0: i, 4: way * i if way else r.randrange(high), 8: r.randrange(high)})
@state("Animation_DrawPicture")
def plain_picture(s):
    d = s.d; r = s.rng; card(s); s.give("picture", picture(s)); s.give("part", d.rect); s.set(d.rect, {0: 80, 4: 0, 8: r.choice((80, 33)), 0xC: 61}); s.give("matrix", d.matrix); s.give("clip", d.rect + 0x10); s.set(d.rect + 0x10, {0: 0, 4: 10, 8: 800, 0xC: 500}); s.give("mode", r.randrange(2))
    s.set(d.matrix, {4 * i: r.choice(v) for i, v in enumerate(((1.0, 1.0, .5, -1.0, 0.0), (0.0,) * 9 + (.3,), (10.0, 20.3), (0.0,) * 9 + (.3,), (1.0, 1.0, .7, -1.0, 0.0), (30.0, 5.25), (0.0,), (0.0,), (1.0,)))})
    s.set(0x7AACA8, {4 * i: 255 for i in range(4)}); white = d.rect + 0x20; s.give("colour", white); s.set(white, {4 * i: r.choice((255,) * 12 + (100,)) for i in range(4)}); a = s.arg("animation"); k = r.randrange(140); s.set(a, {0: k}); s.set(0x731C80, {0: d.files}); s.set(d.files + 12 * k, {8: r.choice((2, 2, 3, 0))})
@state("Animation_DrawTrack", "Reanim_TrackPictureMatrix")
def part(s):
    d = s.d; r = s.rng; m = s.m; card(s); a = s.arg("animation"); data = m.u32(a + 0xC); count = m.u32(data + 4); n = r.randrange(count); s.give("number", n); at = m.u32(data) + 12 * n; look = r.choice(d.looks); s.set(at, {4: look, 0: r.choice((m.u32(at), 0x6EC634, 0x6EC634))}); s.give("out", d.matrix)
    t = m.u32(a + 0x58) + 0x60 * n; s.set(data, {0xC: r.choice((0, d.atlas))}); s.set(t, {0: 0, 0x38: r.choice((0.0, 2.5)), 0x3C: r.choice((0.0, -1.25)), 0x44: r.choice((0, 0, d.pictures[2])), 0x4C: 255, 0x50: 200, 0x54: 90, 0x58: r.choice((255, 100, 0))}); s.set(t, {0x5C: r.random() < .2, 0x5E: r.randrange(2), 0x5F: r.randrange(2)}, 1)
    s.set(a, {4: .3, 0x48: 255, 0x4C: 128, 0x50: 255, 0x54: r.choice((255, 200)), 0x6C: 40, 0x70: 50, 0x74: 60, 0x78: r.choice((255, 70)), 0x80: 1, 0x84: 2, 0x88: 3, 0x8C: r.choice((255, 30)), 0x98: r.choice((-1, -1, 0, 1, 2))}); s.set(a, {0x7C: r.randrange(2), 0x90: r.randrange(2)}, 1)
@state("Hand_Draw")
def held(s):
    s.set(s.hand, {0x30: s.rng.choice((*range(19), 8, 8))}); s.set(s.user, {0x220: s.rng.randrange(2)}); s.set(s.hand, {4: s.board}); p = s.rng.choice(s.b.places["Plant*"]); s.pokes[p + 0x141, 1] = 0
    s.set(s.board, {0x5570: s.now(p + 8) + 40, 0x5574: s.now(p + 12) + 40})
@state("Message_Draw", "Message_DrawLetters", "Board_DrawProgressMeter", "Board_DrawLevelName", "Board_DrawGardenTools")
def message(s):
    r = s.rng; g = s.arg("message"); w = r.choice(WORDS + (b"FLAGS",)) if s.arg("font") is None else r.choice((b"Go", b"Ready", b"a wave")); [s.pokes.__setitem__((g + 4 + i, 1), c) for i, c in enumerate(w + b"\0")]; marks(s); s.give("font", s.d.layered)
    s.set(s.d.flags, {0x3C: r.randrange(4), 0x40: r.randrange(2)}); s.set(g, {0: s.app, 0x84: 500, 0x88: r.choice((0, 5, 5, 300, 300, 300, 480)), 0x8C: r.choice((*range(19), 14, 14, 14, 16)), 0x290: r.choice((-1, -1, -1, 0x60, 0x5F)), 0x294: r.choice((100, 0, 300))}); s.set(s.board, {0x5568 + 0: 5}); s.give("colour", s.d.page + 0x30); s.set(s.d.page, {0x3C: r.choice((255, 255, 100, 0))})
    if s.chance(.5): s.mode(1, 3, 14); s.set(s.challenge, {0x6C: r.choice((0, 1, 3))})
    known = [s.m.u32(a + 0x9C) for a in s.b.places["Animation*"] if s.m.u32(s.m.u32(a + 0xC) + 4) > 2] or [0]; s.set(g, {0x90 + 4 * i: r.choice(known) if r.random() < .97 else 0 for i in range(12)}); s.chance(.03) and s.set(s.app, {0x940: 0})
@state("Board_Draw")
def whole_level(s): intro = s.m.u32(s.board + 0x174); r = s.rng; s.pokes[intro + 0x18, 1] = 1; s.set(s.board, {0x57A4: r.choice((0, 50, 900)), 0x57A8: r.choice((0, -20000, 5)), 0x57AC: 4, 0x57B0: r.choice((1000.0, .001))}); s.set(s.d.flags, {0x3C: r.choice((0, 0, 0, 0, 3, 4))})
@state("Board_DrawSorted")
def everything(s):
    r = s.rng; m = s.m; garden = s.chance(.4)
    if garden: s.mode(43); [s.set(p, {0x13C: r.choice((-1, 0, 1)), 0x134: 0}) for p in s.plants]; [s.set(i, {8: r.choice((10, 11, 1))}) for i in s.items]
    for p in s.plants:
        if s.chance(.3): s.set(p, {0x24: r.choice((31, 45)), 0x134: 0, 0x3C: r.choice((0, 25, 26)), 0x1C: 1, 0x28: 2})
    if not garden and s.chance(.4): s.mode(21, 47, 19, 47, 19, 1)
    elif not garden and s.chance(.3): s.level(40, 40, 32)
    s.set(s.board, {0x640: r.choice((0, 0, 90)), 0x5564: r.randrange(6)}); s.set(s.app, {0x91C: r.choice((2, 2, 3, 4))}); s.set(s.board, {0x559C: r.choice((0, 15, 16, 17, 18)), 0x5570 + 0: 5}); intro = m.u32(s.board + 0x174); s.set(intro, {0x20: r.choice((0, 4000)), 8: 100, 4: s.board}); s.set(s.board, {0x5604: r.choice((-1, 0x3E))}); [s.pokes.__setitem__((a + 0x18, 1), r.random() < .8) for k in ("Coin*", "Projectile*", "Glow*", "Plant*", "Zombie*") for a in s.b.places[k]]
@state("GridItem_DrawVase")
def vase(s):
    r = s.rng; v = s.arg("vase"); garden = s.chance(.3); s.mode(43 if garden else 51); s.set(s.board, {0x5564: r.choice((6, 7, 8, 0) if garden else (1, 0))})
    s.set(v, {0: s.app, 4: s.board, 0xC: r.choice((3, 4, 5)), 0x10: r.randrange(9), 0x14: r.randrange(5), 0x3C: r.choice((0, 7, 23, 5)), 0x40: r.randrange(40), 0x44: r.randrange(5), 0x4C: r.choice((0, 20, 60)), 0x50: r.choice((0, 1, 3, 5, 7))}); s.set(v, {0x48: r.randrange(2)}, 1)
@state("Zombie_DrawClipped")
def clipped(s):
    r = s.rng; z = s.arg("zombie"); p = s.arg("place"); s.set(z, {0x28: r.choice((0, 2, 12, 32, 40, 44, 40, 44)), 0x54: r.choice((0, 9)), 0x74: r.choice((-1, 0, 5, 10, 20)), 0xAC: r.choice((0, 0, 50)), 0xB4: r.choice((0, 0, 50))}); s.set(z, {0x51: r.randrange(2), 0xB8: r.random() < .3}, 1)
    s.set(p, {0xC: r.choice((0.0, 5.5)), 0x10: r.uniform(-50, 200), 0x14: r.uniform(-50, 99), 0x18: r.choice((-200.0, 0.0, 30.0, 200.0, -20.0))}); s.set(s.app, {0x958: r.randrange(1000)}); s.set(z, {0xB0: 0, 0x6C: 0}); s.give("frame", r.randrange(6))
TIPS = (b"plain", b"", b"a text that is long enough for some lines of it", b"line\nline two\n", b"  blanks   all  over ", b"averyveryverylongwordwithoutablankinit x")
@state("ToolTip_SplitLines", "ToolTip_CalculateSize", "ToolTip_Draw")
def tip(s):
    r = s.rng; t = s.arg("tip"); text(s, t, r.choice((b"", b"Heading", b"Longer heading", b"A heading of more letters"))); text(s, t + 0x38, r.choice((b"", b"warning now"))); text(s, t + 0x1C, r.choice(TIPS))
    s.set(t, {0x54: r.choice((-30, 100, 790)), 0x58: r.choice((-30, 100, 590)), 0x5C: r.choice((50, 121)), 0x60: r.choice((20, 45)), 0x68: r.choice((0, 40)), 0x6C: 600, 0x70: r.choice((20, 60, 100)), 0x74: r.choice((0, 5, 15, 25))}); s.set(t, {0x64: r.random() < .9, 0x65: r.randrange(2)}, 1)
    s.give("lines", s.d.mark); s.set(s.d.mark + 0x20, {0: s.d.mark}); s.set(s.d.mark, {0: s.d.mark + 0x20, 4: 0, 8: 0, 0xC: 0, 0x10: 0, 0x14: 0})
@state("SeedPacket_Draw", "SeedPacket_DrawPlant")
def packet(s):
    r = s.rng; p = s.d.page; scale = r.choice((1.0, 1.0, .5, 1.5, 2.0)); s.set(p, {0x10: scale, 0x14: scale if s.chance(.8) else .75}); s.give("type", r.choice((*range(76), 48, 48, 48))); s.give("copied", r.choice((-1, *range(48)))); s.give("notReady", f32(r.choice((0.0, 0.0, .3, 1.0)))); s.give("brightness", r.choice((255, 255, 100)))
    s.give("size", f32(r.choice((.5, .4)))); s.set(s.d.flags, {0x3C: r.randrange(4), 0x40: r.randrange(2)}); s.pokes[0x731C50, 4] = s.app; s.pokes[0x731CDC, 4] = s.app; s.mode(39, 0, 13, 14, 60); s.chance(.1) and s.set(s.app, {0x868: 0}); s.set(s.app, {0x3A0: s.d.flags})
@state("Board_DrawProgressMeter", "Board_DrawLevelName", "Board_DrawGardenTools")
def of_board(s):
    r = s.rng; name = r.choice((0, 0, 0, 1, 14, 16, 60, 70, 18, 20, 23, 24, 31, 35, 49, 51, 60, 61, 70, 43, 50)); s.mode(name); s.set(s.d.flags, {0x3C: r.randrange(4), 0x40: r.randrange(2)}); w = r.choice((10, 20, 30, 40, 5)); s.set(s.app, {0x91C: 3}); s.chance(.1) and s.set(s.app, {0x868: 0})
    s.set(s.board, {0x557C: w, 0x5594: r.choice((0, 5, 10, 15, 20, 40)), 0x562C: r.choice((0, 30, 100)), 0x5628: r.choice((0, 77, 150)), 0x5578: r.choice((-10, 0, 500, 1500, 3000)), 0x561C: r.choice((0, 0, 9)), 0x559C: r.choice((0, 26)), 0x5568: r.choice((1, 25, 50))}); s.set(s.user, {0x50: s.now(s.board + 0x5568)})
    s.set(s.challenge, {0x54: r.choice((0, 0, 8)), 0x58: r.choice((0, 20, 50)), 0x60: r.randrange(60), 0x6C: r.choice((0, 1, 3)), 0: s.app, 4: s.board})
    if name in (43, 50): s.set(s.hand, {0x30: r.choice((*range(19), 3, 5, 5, 5, 5, 5))}); s.set(s.user, {0x1EC + 4 * i: r.choice((1000, 1005, 1, 0)) for i in range(10, 30)}); s.set(s.board, {0x5564: 6}); s.pokes[s.m.u32(s.board + 0x160) + 0x105, 1] = r.randrange(2)
@state("PoolEffect_Load", "PoolEffect_Sample", "PoolEffect_MakeCaustics")
def pool(s):
    d = s.d; m = s.m; r = s.rng
    s.give("effect", d.pool); s.set(d.pool, {0xC: r.choice((0, 1, 500, 40000, 70000, 0x7FFF))}); s.set(0x72EEC8, {0: d.pool + 0xA0}); s.pokes[0x731CDC, 4] = s.app; s.give("x", r.getrandbits(32)); s.give("y", r.getrandbits(32))
@state("PoolEffect_Draw")
def water(s):
    d = s.d; m = s.m; r = s.rng
    s.set(d.page, {0x20: r.choice((0, 0, 100)), 0x24: r.choice((0, 0, 330)), 0x28: r.choice((800, 400)), 0x2C: r.choice((600, 150))})
    s.set(m.u32(d.page + 4), {0x6C: d.water}); s.set(d.water, {0x30: d.water}); s.give("effect", d.pool); s.give("g", d.page); s.set(d.pool, {8: s.app, 0xC: r.choice((0, 1, 500, 40000, r.randrange(100000)))}); s.set(s.app, {0x3A0: s.d.flags}); s.pokes[s.d.flags + 0x38, 1] = r.random() < .8
    for at, a in zip((0x72EB54, 0x72F198, 0x72F1CC, 0x72EF68, 0x72F244, 0x72F6D8), d.base): s.set(at, {0: a})
@state("Board_DrawHeldGardenTool")
def all_tools(s): s.chance(.5) and (s.mode(43), s.set(s.user, {i: 1005 for i in range(0x220, 0x260, 4)}))
