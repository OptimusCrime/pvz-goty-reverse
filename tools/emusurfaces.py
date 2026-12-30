"""Part of the bench for the drawing (emugraphics.py): the window and the screen while DirectDraw starts and while the finished picture is shown.
The screen's ray, the clock and the counts of what fails lie in memory of their own, so that both runs of a case see the same."""
import struct

DRAW = {0x10: 4, 0x28: 1, 0x3C: 2, 0x40: 2, 0x54: 4, 0x58: 3}; SURFACE = {0x2C: 3, 0x30: 3, 0x70: 2}; CLIPPER = {8: 1, 0x20: 3}
WAYS = 0x731CC0, 0x731CC4  # where the program keeps the two functions that start DirectDraw
BLANK = 0x88760219         # the ray goes back to the top

def prepare(d):
    m, note = d.m, d.note; names = ("skips", "code", "describes", "frequency", "ray", "step", "clock", "tick", "width", "height", "right", "bottom", "still"); block = m.alloc(4 * len(names))
    d.at = {n: block + 4 * i for i, n in enumerate(names)}; at = d.at; m.put(at["code"], 0x887601C2); d.clipper = d.thing("clipper"); d.more = [d.thing("surface") for _ in range(7)]; words = lambda x, n: [d.shown(x.arg(i)) for i in range(n)]
    def slot(address, name, n, act=lambda x: 1, more=lambda x: ""): m.put(address, d.stub(lambda x: (note(f"{name} {words(x, n)} {more(x)}"), x.ret(act(x) & 0xFFFFFFFF, 4 * n))[1]))
    four = lambda i: lambda x: str(struct.unpack("<4i", x.read(x.arg(i), 16)))
    def inside(x): x.put(x.arg(1), 0, 0, x.u32(at["right"]), x.u32(at["bottom"])); return 1
    def frame(x): x.put(x.arg(0), *(v + e for v, e in zip(struct.unpack("<4i", x.read(x.arg(0), 16)), (-3, -22, 3, 3)) if True) if min(struct.unpack("<4i", x.read(x.arg(0), 16))) >= 22 else struct.unpack("<4I", x.read(x.arg(0), 16))); return 1
    slot(0x6D52D8, "inside of", 1 + 1, inside); slot(0x6D52C0, "measure", 1, lambda x: x.u32(at["height" if x.arg(0) else "width"])); slot(0x6D52DC, "about", 2, lambda x: (x.put(x.arg(1) + 0x24, 0x12340000, 0x567), 1)[1])
    slot(0x6D52C4, "with frame", 4, frame, four(0)); slot(0x6D52BC, "move", 6)
    def tells(x): words = x.read(x.arg(0), 120).split(b"\0")[0]; note(f"tells {words} {[x.arg(i + 1) for i in range(2 if b'Hack' in words else 4)]}"); x.ret(0)
    d.quiet(0x605240, tells)
    m.put(0x6D508C, d.stub(lambda x: (x.put(at["clock"], x.u32(at["clock"]) + x.u32(at["tick"])), x.ret(x.u32(at["clock"])))[1]))
    def offset(x): a = x.arg(0); x.put(a, *(v + x.arg(1 + i % 2) & 0xFFFFFFFF for i, v in enumerate(struct.unpack("<4I", x.read(a, 16))))); x.ret(1, 12)
    m.put(0x6D52CC, d.stub(offset))
    def starts(x, n): fails = x.u32(d.failing) == 0x201; note(f"starts {n}"); fails or x.put(x.arg(1), d.direct_draw); x.ret(0x887601C2 if fails else 0, n * 4)
    d.starters = [d.stub(lambda x, n=n: starts(x, n)) for n in (3, 4)]
    d.quiet(m.u32(m.u32(m.app) + 0x160), lambda x: (note("the card was tested"), x.ret(0))[1])

def answers(d, x, kind, at, args, fails):
    """What the new functions give back; the answer if it is not the usual one."""
    where = d.at
    if kind == "draw" and at == 0x10 and not fails: x.put(args[1], d.clipper)
    if kind == "draw" and at == 0x3C: x.put(args[0], x.u32(where["frequency"]))
    if kind == "surface" and at == 0x30: d.note(f"which {x.u32(args[0])}"); fails or x.put(args[1], d.more[0])
    if kind == "draw" and at == 0x40:
        ray = (x.u32(where["ray"]) + x.u32(where["step"])) % 900; x.put(where["ray"], ray)
        if ray > 700: return BLANK
        x.put(args[0], ray)
    return None

def case(d, name, give, put, byte, rng):
    """Sizes of screen, window and picture, where the ray is, and one call that fails, the first time or later."""
    m, s, at = d.m, d.side, d.at; again = lambda *v: rng.choice(v)
    put(at["skips"], again(0, 0, 1, 2, 3)); put(at["code"], again(0x887601C2, 0x887601C2, 0x88760091)); put(at["describes"], again(0, 0, 0, 0, 5)); put(at["frequency"], again(0, 59, 60, 75, 100, 101, 144)); put(at["ray"], rng.randrange(900)); put(at["step"], again(1, 7, 40, 200, 450)); put(at["clock"], 5000); put(at["tick"], again(1, 5, 30, 200))
    wide, high = again((800, 600), (1024, 768), (1280, 720), (1920, 1080), (640, 480), (800, 480), (720, 600), (1408, 1024)); put(at["width"], wide); put(at["height"], high if rng.random() < .8 else 200); put(at["right"], *again((800, 600), (800, 600), (800, 500), (400, 300), (900, 600)))
    put(m.app + 0xC0, *again((800, 600), (800, 600), (640, 480), (800, 480))); put(m.app + 0xC8, again(16, 32)); put(m.app + 0x68C, *again((4, 3), (4, 5), (16, 9), (16, 10))); [byte(m.app + a, rng.random() < share) for a, share in ((0x39C, .3), (0x39D, .7), (0x655, .5), (0x664, .7), (0x665, .2), (0x674, .5), (0x688, .7))]
    if name == "DDInterface_Init":
        put(d.failing, again(0, 0, 0, 0, 1, 0x11, 0x19, 0x19, 0x21, 0x31, 0x3D, 0x51, 0x55, 0x201)); put(WAYS[0], d.starters[0]); put(WAYS[1], again(0, d.starters[1])); give("inWindow", rng.randrange(2)); put(s + 0x38, 0); byte(s + 0x38, rng.random() < .6); byte(s + 0x9C, rng.randrange(2)); put(s + 0xD18, 64, 64); put(s + 0x58, 0) if rng.random() < .5 else None
        [put(s + 4 + 4 * i, rng.randrange(1, 9)) for i in range(10)]
        if rng.random() < .1: put(d.failing, 0x11); put(at["skips"], 1); put(at["describes"], 0); byte(s + 0x38, 1)  # the clipper is made, the device not
    else:
        put(d.failing, again(0, 0, 0, 0x15, 0x2D, 0x41, 0x59)); [put(s + a, v) for a, v in zip((0x60, 0x64, 0x68), d.more)]; steps = rng.randrange(5); [put(s + 0x6C + 4 * i, d.more[3 + i] if i < steps else 0) for i in range(4)]; byte(s + 0xCDC, rng.random() < .95); byte(s + 0x9C, rng.randrange(2)); put(s + 0xCC, rng.randrange(5)); put(s + 0xCEC, d.pages[1]); put(s + 0xCE8, d.pages[0])
        put(s + 0x7C, 800, 600); put(s + 0xA0, *again((800, 600), (1280, 720), (1280, 720))); put(s + 0xB0, *again((0, 0, 800, 600), (100, 0, 900, 700), (0, 0, 400, 300), (-40, 0, 1400, 720))); put(0x7E2CC8 + 0x14, again(0, 0, 0, 4)); give("part", again(0, d.rects[0])); put(d.rects[0], 10, 20, 300, 200)
        byte(s + 0xCE4, rng.random() < .7); byte(s + 0xD10, rng.random() < .25)
