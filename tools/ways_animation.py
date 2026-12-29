#!/usr/bin/env python3
"""Drawing of animations without an atlas, texts, whole screens, trails, and what is handed down to everything that hangs on something, run in the emulator
with animations of our own. One line per claim: note and claim in our own words | what was measured | agrees / DIFFERS / read again.

  python tools/ways_animation.py [part of a check's name ...]
"""
import sys
from concurrent.futures import ProcessPoolExecutor
from animation_rules import hung, matrix, track
from framework_rules import told
from ways_effects import BURST, emitters, plain, system
CLAIMS = []
def claim(note, text, again=False): return lambda f: CLAIMS.append((note, text, f, again)) or f
def ints(m, a, n=4): return tuple(m.i32(a + 4 * i) for i in range(n))
def flag(m, a, v=1): m.write(a, bytes([v]))
UNIT = [0., 0., 0., 0., 1., 1., 0., 1.]

def stage(frame=UNIT, name="part", picture=(20, 30, 1), font=0, text="", kind=0):
    """An animation of one track without an atlas and a canvas; every picture, text and fill handed on is noted."""
    m = plain(); m.seen = []; a, rec = hung(m, [frame]); m.put(a, kind); t = m.u32(m.u32(a + 0xC)); m.put(t, m.text(name)); f = m.u32(t + 4); pic = 0
    if picture: w, h, columns = picture; pic = m.alloc(0x100); m.put(pic + 0x24, w * columns, h); m.put(pic + 0x2C, 1, columns)
    m.put(f + 0x20, pic, font, m.text(text)); m.put(rec + 0x4C, 255, 255, 255, 255); g = m.alloc(0x100); m.put(g + 0x10, 1.0, 1.0); m.put(g + 0x20, 10, 20, 300, 200); m.put(g + 0x30, 9, 9, 9, 9)
    m.replace(0x5A1320, lambda x: x.ret(x.i32(x.ecx + 0x24) // x.i32(x.ecx + 0x30))); m.replace(0x5A1300, lambda x: x.ret(x.i32(x.ecx + 0x28) // x.i32(x.ecx + 0x2C)))
    m.replace(0x44BA30, lambda x: (x.put(x.arg(0) + 0x60, x.eax), x.ret(x.arg(0)))); m.replace(0x44A8A0, lambda x: x.ret(0, 4)); m.replace(0x5E0E00, lambda x: x.ret(1))
    def middle(x, p): a = matrix(x, p); return round(a[0][2], 2), round(a[1][2], 2)
    m.replace(0x47A0E0, lambda x: (x.seen.append(dict(own=x.arg(0) == pic, filter=x.i32(x.arg(0) + 0x60), clip=ints(x, x.arg(1)), colour=ints(x, x.arg(2)), mode=x.arg(3), part=ints(x, x.ecx), at=middle(x, x.edx))), x.ret(0, 16)))
    m.replace(0x5201C0, lambda x: (x.seen.append(("text", told(x, x.edx), ints(x, x.arg(3)), middle(x, x.arg(2)), "mode", x.i32(x.arg(0) + 0x44))), x.ret(0)))
    m.replace(0x59EB80, lambda x: (x.seen.append(("fill", tuple(x.i32(x.esp + 4 + 4 * k) for k in range(4)), ints(x, x.ecx + 0x30))), x.ret(0, 16))); return m, a, rec, g
def draw(m, a, g): m.seen.clear(); m.call(0x47AEB0, g, 0, ecx=a); return list(m.seen)

@claim("animation.md Drawing", "without an atlas the same three passes: plain, added, all-white copy; 0x5f does not stop the added one here; the filter only for the plain one", True)
def passes():
    m, a, rec, g = stage(); m.put(a + 0x48, 128, 255, 255, 200); m.put(a + 0x6C, 10, 20, 30, 100); flag(m, a + 0x7C); m.put(a + 0x80, 1, 2, 3, 40); flag(m, a + 0x90); flag(m, rec + 0x5F); out = draw(m, a, g); m, a, rec, g = stage(); m.put(a + 0x98, 1); one = draw(m, a, g)
    return f"three passes {[(d['mode'], d['colour'], d['filter']) for d in out]}, with a filter {[(d['mode'], d['filter']) for d in one]}", [(d["mode"], d["colour"]) for d in out] == [(0, (128, 255, 255, 200)), (1, (10, 20, 30, 78)), (0, (1, 2, 3, 31))] and out[2]["filter"] == 2 and one[0]["filter"] == 1
@claim("animation.md Drawing", "the cell is f, counted round the columns; f rounded; below 0 nothing")
def cell():
    out = {}
    for f in (-1., -.4, 0., 1., 2.6, 3., 4., 9.): r = draw(*(lambda m, a, rec, g: (m, a, g))(*stage([0., 0., 0., 0., 1., 1., f, 1.], picture=(20, 30, 4)))); out[f] = r[0]["part"][0] // 20 if r else None
    return f"four columns: column by f {out}", out == {-1.: None, -.4: 0, 0.: 0, 1.: 1, 2.6: 3, 3.: 3, 4.: 0, 9.: 1}
@claim("animation.md Track record", "0x5c: clip of 800 x 600 instead of the canvas's")
def clip():
    out = []
    for v in (0, 1): m, a, rec, g = stage(); flag(m, rec + 0x5C, v); out.append(draw(m, a, g)[0]["clip"])
    return f"{out}", out == [(10, 20, 300, 200), (0, 0, 800, 600)]
@claim("animation.md Drawing", "a replacement picture is centred where the picture of the frame would be; a frame without a picture gets none")
def replaced():
    out = {}
    for name, pic in (("frame with a picture", (20, 30, 1)), ("without", None)):
        m, a, rec, g = stage(picture=pic); new = m.alloc(0x100); m.put(new + 0x24, 60, 50, 1, 1); m.put(new + 0x2C, 1, 1); before = draw(m, a, g); m.put(rec + 0x44, new); after = draw(m, a, g); out[name] = [[(d["part"], d["at"]) for d in v] for v in (before, after)]
    return f"(part, middle) before and after {out}", out["without"] == [[], []] and [v[0] for v in out["frame with a picture"]] == [((0, 0, 20, 30), (9.5, 14.5)), ((0, 0, 60, 50), (9.5, 14.5))]
@claim("animation.md Drawing", "no picture but a font and a text: centred, plain and added, no white copy; the mode of the canvas is put back", True)
def words():
    out = {}
    for name, text in (("text", "abc"), ("empty text", "")):
        m, a, rec, g = stage(picture=None, font=1, text=text); font, table = m.alloc(0x20), m.alloc(0x40); at = 0x0EFF0800; m.put(font, table, 12); m.put(table + 0x1C, at); m.replace(at, lambda x: x.ret(30, 4)); m.put(m.u32(m.u32(m.u32(a + 0xC)) + 4) + 0x24, font)
        m.put(a + 0x6C, 10, 20, 30, 100); flag(m, a + 0x7C); m.put(a + 0x80, 1, 2, 3, 40); flag(m, a + 0x90); out[name] = draw(m, a, g), m.i32(g + 0x44)
    return f"width 30, height above the line 12: {out}", [d[:4] for d in out["text"][0]] == [("text", "abc", (255,) * 4, (-15.5, 11.5)), ("text", "abc", (10, 20, 30, 100), (-15.5, 11.5))] and out["empty text"][0] == [] and out["text"][1] == 0
@claim("animation.md Drawing", "neither: a track named fullscreen, in any case, fills 800 x 600 with its colour, wherever the canvas is moved to; another name nothing")
def whole():
    out = {}
    for name in ("fullscreen", "FullScreen", "screen"): m, a, rec, g = stage([5., 6., 0., 0., 1., 1., 0., .5], name=name, picture=None); m.put(g + 8, 30.0, 40.0); m.put(a + 0x48, 100, 50, 0, 255); out[name] = draw(m, a, g), ints(m, g + 0x30)
    return f"(what, colour of the canvas after it) {out}", out["fullscreen"] == out["FullScreen"] == ([("fill", (-30, -40, 800, 600), (100, 50, 0, 128))], (9, 9, 9, 9)) and out["screen"][0] == []
@claim("animation.md Attachments", "drawn after its track, those marked 0x2c only if the track itself was drawn", True)
def drawn():
    out = {}
    for shown in (0., -1.):
        m, a, rec, g = stage([0., 0., 0., 0., 1., 1., shown, 1.]); b, _ = hung(m, [UNIT]); c, _ = hung(m, [UNIT]); names = {b: "plain", c: "marked"}
        for x, n in ((b, 0), (c, 1)): m.call(0x407050, 2, m.u32(x + 0x9C), 0.0, 0.0, ebx=rec + 0x40)
        hold = m.u32(m.u32(m.effects + 0xC)) + 0x30C * (m.u32(rec + 0x40) & 0xFFFF); flag(m, hold + 0x30 + 0x2C); m.replace(0x47ADF0, lambda x: (x.seen.append(names.get(x.edi)), x.ret(0))); out["drawn" if shown == 0 else "hidden"] = [d if isinstance(d, str) else "track" for d in draw(m, a, g)]
    return f"{out}", out == {"drawn": ["track", "plain", "marked"], "hidden": ["plain"]}

# What hangs on something
def pool(m, n): return m.u32(m.u32(0x731C48) + 4 * n)
def trail(m, points, limit=20, **curves):
    """A trail of our own in its pool; curves by offset in the definition."""
    d = m.alloc(0x40); t = m.u32(pool(m, 1)) + 0xEC * 5; m.write(t, bytes(0xEC)); m.put(d, 7777, limit, 0.0, 0)
    for k in (0x10, 0x18, 0x20, 0x28, 0x30): m.put(d + k, m.u32(track(m, curves.get(f"x{k:x}", [(0, 1, 1, 0, 1)]))), len(curves.get(f"x{k:x}", [0])))
    for i, (x, y) in enumerate(points): m.put(t + 8 * i, float(x), float(y))
    m.put(t + 0xA0, len(points)); m.put(t + 0xB0, 101); m.put(t + 0xB4, d); m.put(t + 0xD8, 255, 255, 255, 255); m.put(t + 0xE8, 0x70005); m.put(pool(m, 1) + 8, 1024) if m.i32(pool(m, 1) + 8) < 6 else None; return t
def crowd(m):
    """One attachment holding each kind, the last another attachment with an animation in it."""
    out, inner = m.alloc(4), m.alloc(4); s = system(m, dict(BURST, x9C=0), dict(name="FadeOut", x2C=6)); t = trail(m, [(0, 0), (10, 0)]); a, _ = hung(m, [UNIT]); b, _ = hung(m, [UNIT])
    m.call(0x407050, 2, m.u32(b + 0x9C), 1.0, 2.0, ebx=inner)
    for kind, number in ((0, m.u32(s + 0x28)), (1, m.u32(t + 0xE8)), (2, m.u32(a + 0x9C)), (3, m.u32(inner))): m.call(0x407050, kind, number, 10.0, 20.0, ebx=out)
    return m.u32(pool(m, 3)) + 0x30C * (m.u32(out) & 0xFFFF), dict(particles=emitters(m, s)[0], trail=t, animation=a, inner=b, system=s)
def vector(m, *v): a = m.alloc(4 * len(v)); m.put(a, *v); return a
@claim("animation.md Attachments", "a place reaches everything: systems move, a trail gets a new point, animations the place, those inside another attachment both shifts")
def places():
    m = plain(); h, c = crowd(m); m.call(0x406130, vector(m, 100.0, 200.0), ecx=h); xy = lambda a, x, y: (round(m.f32(a + x), 2), round(m.f32(a + y), 2)); t = c["trail"]; n = m.i32(t + 0xA0)
    out = dict(particles=xy(c["particles"], 0x1C, 0x20), trail=(n, xy(t, 8 * n - 8, 8 * n - 4)), animation=xy(c["animation"], 0x2C, 0x38), inner=xy(c["inner"], 0x2C, 0x38)); return f"place 100, 200, each hung on at 10, 20, the inner one 1, 2 further: {out}", out == dict(particles=(110, 220), trail=(3, (110, 220)), animation=(110, 220), inner=(111, 222))
@claim("animation.md Attachments", "a matrix: systems and animations take the place or all of it, a trail takes it as a shift of the whole band")
def matrices():
    m = plain(); h, c = crowd(m); m.call(0x4066A0, vector(m, 2.0, 0.0, 100.0, 0.0, 2.0, 200.0, 0.0, 0.0, 1.0), ecx=h); xy = lambda a, x, y: (round(m.f32(a + x), 2), round(m.f32(a + y), 2)); t = c["trail"]
    out = dict(particles=xy(c["particles"], 0x1C, 0x20), trail=(m.i32(t + 0xA0), xy(t, 0xCC, 0xD0)), animation=(xy(c["animation"], 0x2C, 0x38), m.f32(c["animation"] + 0x24)), inner=xy(c["inner"], 0x2C, 0x38)); return f"twice as large at 100, 200: {out}", out == dict(particles=(120, 240), trail=(2, (120, 240)), animation=((120, 240), 2), inner=(122, 244))
@claim("animation.md Attachments", "size and colours reach systems and animations, through attachments in attachments too, never a trail; a system gets the added pass but no added or overlay colour", True)
def paints():
    m = plain(); h, c = crowd(m); red, add, over = (vector(m, *v) for v in ((9, 8, 7, 6), (1, 2, 3, 4), (5, 6, 7, 8))); band = m.read(c["trail"], 0xE8)
    m.call(0x406570, 3.0, ecx=h); m.call(0x4063C0, red, 1, add, 1, over, ecx=h); out = dict(system=(m.f32(c["particles"] + 0x50), ints(m, c["particles"] + 0x3C), m.read(c["particles"] + 0x4C, 1)[0]))
    for n in ("animation", "inner"): a = c[n]; out[n] = m.f32(a + 0x24), m.f32(a + 0x34), ints(m, a + 0x48), ints(m, a + 0x6C), ints(m, a + 0x80), m.read(a + 0x7C, 1)[0], m.read(a + 0x90, 1)[0]
    whole = (3, 3, (9, 8, 7, 6), (1, 2, 3, 4), (5, 6, 7, 8), 1, 1); return f"{out}, trail unchanged {m.read(c['trail'], 0xE8) == band}", out == dict(system=(3, (9, 8, 7, 6), 1), animation=whole, inner=whole) and m.read(c["trail"], 0xE8) == band
@claim("animation.md Attachments", "ended with the owner: all end; let go: all lose the mark and live on; the attachment itself is gone both times")
def ends():
    out = {}
    for name, f in (("ended", 0x406AE0), ("let go", 0x4069A0)):
        m = plain(); h, c = crowd(m); m.call(f, ecx=h); out[name] = {"attachment": m.read(h + 0x304, 1)[0], "system": tuple(m.read(c["system"] + 0x1C, 2)), "trail": (m.read(c["trail"] + 0xA4, 1)[0], m.read(c["trail"] + 0xD4, 1)[0]), **{n: (m.read(c[n] + 0x14, 1)[0], m.read(c[n] + 0x64, 1)[0]) for n in ("animation", "inner")}}
    return f"(gone, attached) {out}", all(v[0] == 1 for k, v in out["ended"].items() if k != "attachment") and all(v == (0, 0) for k, v in out["let go"].items() if k != "attachment") and out["ended"]["attachment"] == out["let go"]["attachment"] == 1
@claim("animation.md Attachments", "what has ended is taken out at the next update, the rest move up; an attachment inside only once its pool has dropped it; when nothing is left the attachment is gone; FadeOut reaches only the systems", True)
def cleaned():
    m = plain(); h, c = crowd(m); kinds = lambda: [m.i32(h + 0x30 * i + 4) for i in range(m.i32(h + 0x300))]; v = [kinds()]; n = len(emitters(m, c["system"])); m.call(0x406650, ebx=h); faded = len(emitters(m, c["system"])) - n
    for name, at in (("system", 0x1C), ("animation", 0x14), ("trail", 0xA4)): flag(m, c[name] + at); m.call(0x405FB0, ecx=h); v.append(kinds())
    flag(m, c["inner"] + 0x14); m.call(0x405FB0, ecx=h); v.append(kinds()); gone = [m.read(h + 0x304, 1)[0]]; drop(m); m.call(0x405FB0, ecx=h); v.append(kinds()); gone.append(m.read(h + 0x304, 1)[0])
    return f"kinds in it after system, animation, trail and the inner animation have ended, the pools cleared and one more update: {v}, gone after the last two {gone}, emitters added by FadeOut {faded}", v == [[0, 1, 2, 3], [1, 2, 3], [1, 3], [3], [3], []] and gone == [0, 1] and faded == 1
def drop(m): e = m.u32(0x731C48); m.call(0x449D40, e, eax=e, ecx=e, edi=e, esi=e, ebx=e)
def band(m, t):
    m.seen = []; m.replace(0x59FA30, lambda x: (x.seen.append((x.arg(0), x.arg(2), [(round(x.f32(x.arg(1) + 20 * i), 2), round(x.f32(x.arg(1) + 20 * i + 4), 2), round(x.f32(x.arg(1) + 20 * i + 8), 2), round(x.f32(x.arg(1) + 20 * i + 12), 2), x.u32(x.arg(1) + 20 * i + 16) >> 24) for i in range(3 * x.arg(2))])), x.ret(0, 12)))
    m.call(0x52A600, m.alloc(0x100), edi=t); return m.seen
@claim("particles.md Trail", "two triangles for each piece, width and alpha by the place in the length: 0 the newest, 1 the oldest; picture once over the whole; shifted as a whole")
def bands():
    m = plain(); t = trail(m, [(0, 0), (100, 0), (200, 0)], x10=[(0, 1, 1, 0, 1)], x18=[(0, 10, 10, 1, 1), (1, 20, 20, 1, 1)], x20=[(0, 1, 1, 1, 1)], x28=[(0, 1, 1, 1, 1), (1, 0, 0, 1, 1)], x30=[(0, 1, 1, 1, 1)]); m.put(t + 0xCC, 5.0, 7.0); out = band(m, t); return f"three places 0, 100, 200 on a line, half width 10 at the newest and 20 at the oldest, alpha 1 to 0, shifted by 5, 7: picture {out[0][0]}, {out[0][1]} triangles (x, y, u, v, alpha) {out[0][2]}", out[0][:2] == (7777, 4) and sorted(set(out[0][2])) == [(5, -13, 1, 0, 0), (5, 27, 1, 1, 0), (105, -8, .5, 0, 128), (105, 22, .5, 1, 128), (205, -3, 0, 0, 255), (205, 17, 0, 1, 255)]
@claim("particles.md Trail", "fewer than two places or gone: nothing; at a corner the edge follows the bisector; where the way turns straight back the band has no width there", True)
def corners():
    out = {}
    for name, points in (("one place", [(0, 0)]), ("corner", [(0, 0), (100, 0), (100, 100)]), ("back", [(0, 0), (100, 0), (50, 0)])): m = plain(); r = band(m, trail(m, points, x18=[(0, 10, 10, 1, 1)], x20=[(0, 1, 1, 1, 1)], x28=[(0, 1, 1, 1, 1)], x30=[(0, 1, 1, 1, 1)])); out[name] = sorted({v[:2] for v in r[0][2]}) if r else None
    return f"half width 10, corners of the band {out}", out["one place"] is None and out["corner"][2:5] == [(90, 100), (92.93, 7.07), (107.07, -7.07)] and out["back"][4:] == [(90, 0), (110, 0)]

def run(i):
    try: text, good = CLAIMS[i][2](); return text, ("read again" if CLAIMS[i][3] else "agrees") if good else "DIFFERS"
    except Exception as e: import traceback; return f"not run: {type(e).__name__} {str(e)[:200]} at line {traceback.extract_tb(e.__traceback__)[1].lineno}", "?"
if __name__ == "__main__":
    wanted = [i for i, c in enumerate(CLAIMS) if not sys.argv[1:] or any(a in c[2].__name__ for a in sys.argv[1:])]
    with ProcessPoolExecutor(6) as pool: done = list(pool.map(run, wanted))
    for i, (got, verdict) in zip(wanted, done): print(f"{CLAIMS[i][0]}: {CLAIMS[i][1]} | {got} | {verdict}")
    print(f"{len(wanted)} claims, " + ", ".join(f"{sum(v == w for _, v in done)} {t}" for w, t in (("agrees", "agree"), ("read again", "read again"), ("DIFFERS", "differ"))))
