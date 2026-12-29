#!/usr/bin/env python3
"""Particle systems of our own run in the emulator where a condition of the code could go another way than the tests so far: shapes of emitters, moving,
loops, going over between emitters, choice of the frame, and what is handed on for drawing. One line per claim: note and claim in our own words | what was
measured | agrees / DIFFERS / read again ("read again": the note left it open, the expected value was read from the code).

  python tools/ways_effects.py [part of a check's name ...]
"""
import sys
from concurrent.futures import ProcessPoolExecutor
from animation_rules import track
CLAIMS = []
def claim(note, text, again=False): return lambda f: CLAIMS.append((note, text, f, again)) or f

def plain():
    from world import World
    m = World(); m.put(0x7AACA8, 255, 255, 255, 255); return m  # white, as set at the start of the program
def keys(v): return v if isinstance(v, list) else [(0, v, v, 1, 1)]
def system(m, *emitters, at=(100.0, 200.0)):
    """A system of our own, made by the original. Each emitter: a dictionary with kind, flags, name, over (OnDuration), frames, picture, animated, fields, own fields, and tracks by offset."""
    size = 0x164; d = m.alloc(size * len(emitters)); empty = m.text("")
    for i, e in enumerate(emitters):
        b = d + size * i; m.put(b, e.get("picture", 0)); m.put(b + 0xC, e.get("frames", 1), e.get("animated", 0), e.get("flags", 0), e.get("kind", 1), m.text(e["name"]) if "name" in e else empty, m.text(e["over"]) if "over" in e else empty)
        for k in (0xAC, 0xB4, 0xBC, 0xC4, 0xCC, 0xE4, 0xEC, 0xF4, 0xFC, 0x104, 0x11C, 0x124): m.put(b + k, m.u32(track(m, [(0, 1, 1, 0, 1)])), 1)  # as the loader does for what is not given
        for k, v in e.items():
            if k[0] == "x": h = track(m, keys(v)); m.put(b + int(k[1:], 16), m.u32(h), len(keys(v)))
        for at_, list_ in ((0xD4, e.get("fields", ())), (0xDC, e.get("own", ()))):
            if list_:
                a = m.alloc(20 * len(list_)); m.put(b + at_, a, len(list_))
                for n, (kind, x, y) in enumerate(list_): m.put(a + 20 * n, kind, m.u32(track(m, keys(x))), len(keys(x)), m.u32(track(m, keys(y))), len(keys(y)))
    kinds = m.alloc(16); m.put(kinds, d, len(emitters)); m.put(0x731C9C, kinds)
    return m.call(0x5271E0, *at, 0, 0, esi=m.u32(m.effects)) & 0xFFFFFFFF
def chain(m, first, pool, size):
    out = []
    while first: out.append(m.u32(m.u32(m.effects) + pool) + size * (m.u32(first) & 0xFFFF)); first = m.u32(first + 4)
    return out
def emitters(m, s): return chain(m, m.u32(s + 0xC), 0x1C, 0xB0)
def particles(m, e): return chain(m, m.u32(e + 8), 0x38, 0xA0)
def step(m, s, n=1): [m.call(0x525AF0, s) for _ in range(n)]
def place(m, p): return tuple(round(m.f32(p + o), 2) for o in (0x20, 0x24))
def speed(m, p): return tuple(round(m.f32(p + o), 2) for o in (0x18, 0x1C))
def flag(m, a): return m.read(a, 1)[0]
def counts(m, s): return [m.i32(e + 0x10) for e in emitters(m, s)]
def look(m, p): o = m.alloc(0x40); m.call(0x525E10, p, o); return {n: round(m.f32(o + a), 3) for n, a in (("red", 8), ("green", 0xC), ("blue", 0x10), ("alpha", 0x14), ("size", 0x18), ("stretch", 0x1C), ("angle", 0x20), ("x", 0x24), ("y", 0x28))}
BURST = dict(x34=0, x3C=1, x44=-1, x4C=1, x94=100, x24=100)

@claim("effects.md A new particle", "BoxPath: once round the box from the top left: down the left side, along the bottom, up the right side, back along the top")
def box_path():
    m = plain(); out = {t: place(m, particles(m, emitters(m, system(m, dict(BURST, kind=2, x6C=[(0, -20, 20, 1, 1)], x74=[(0, -10, 10, 1, 1)], x8C=t, x9C=0)))[0])[0]) for t in (.05, .2, .5, .6, .8, 1)}
    return f"box 40 x 20 round (100, 200), place by EmitterPath: {out}", out == {.05: (80, 196), .2: (84, 210), .5: (120, 210), .6: (120, 198), .8: (104, 190), 1: (80, 190)}
@claim("effects.md A new particle", "CirclePath and CircleEvenSpacing: LaunchAngle is added to the angle on the circle", True)
def circles():
    m = plain(); out = {}
    for t, a in ((0, 0), (.25, 0), (.25, 90), (.5, 45)): p = particles(m, emitters(m, system(m, dict(BURST, kind=3, x54=10, x8C=t, xA4=a, x9C=300)))[0])[0]; out[t, a] = place(m, p), speed(m, p)
    even = {a: [place(m, p) for p in particles(m, emitters(m, system(m, dict(BURST, kind=4, x3C=4, x4C=4, x54=10, xA4=a, x9C=0)))[0])] for a in (0, 90)}
    return f"radius 10, (EmitterPath, LaunchAngle): (place, speed) after one update {out}; four at once by LaunchAngle {even}", out == {(0, 0): ((100, 213), (0, 3)), (.25, 0): ((113, 200), (3, 0)), (.25, 90): ((100, 187), (0, -3)), (.5, 45): ((90.81, 190.81), (-2.12, -2.12))} and even[90] == even[0][-1:] + even[0][:-1]
@claim("effects.md A new particle", "a picture with several frames and no animation: one at random; with either of the animations the first")
def first_frame():
    m = plain(); out = {}
    for name, more in (("several", {}), ("Animated", {"animated": 1}), ("AnimationRate", {"x15C": 100})): out[name] = sorted({m.i32(p + 0x28) for p in particles(m, emitters(m, system(m, dict(BURST, frames=4, x3C=60, x4C=60, **more)))[0])})
    return f"{out}", out == {"several": [0, 1, 2, 3], "Animated": [0], "AnimationRate": [0]}
@claim("particles.md Flags", "moving the system: its particles go along, with flag 5 they stay; new ones start at the new place")
def moving():
    out = {}
    for name, flags in (("without", 0), ("with flag 5", 32)):
        m = plain(); s = system(m, dict(BURST, flags=flags, x9C=0)); p = particles(m, emitters(m, s)[0])[0]; a = place(m, p); m.call(0x526BC0, 150.0, 260.0, edi=s); out[name] = a, place(m, p), tuple(m.f32(emitters(m, s)[0] + o) for o in (0x1C, 0x20))
    return f"(place before, after, emitter) {out}", [v[1] for v in out.values()] == [(150, 260), (100, 200)]
@claim("particles.md Order of an update", "ParticleLoops: at the end of its life a particle begins again and keeps its place; without, it is gone")
def loops():
    out = {}
    for name, flags in (("without", 0), ("with", 16)):
        m = plain(); s = system(m, dict(BURST, flags=flags, x94=4, x9C=100, xA4=90)); e = emitters(m, s)[0]; v = []
        for _ in range(8): ps = particles(m, e); v.append((m.i32(ps[0] + 8), place(m, ps[0])[0]) if ps else None); step(m, s)
        out[name] = v
    return f"(age, x) after each update, life 4, speed 1: {out}", out["without"][4:] == [None] * 4 and [a for a, _ in out["with"]] == [1, 2, 3, 4, 1, 2, 3, 4]
@claim("particles.md Order of an update", "OnDuration: at the end of its life the particle goes over to the emitter of that name, whatever its case; an unknown name or one without CrossFadeDuration: it is gone", True)
def on_duration():
    out = {}
    for name, over, fade in (("known", "next", 6), ("other case", "NEXT", 6), ("unknown", "other", 6), ("no CrossFadeDuration", "next", 0)):
        m = plain(); s = system(m, dict(BURST, name="one", over=over, x94=3, x9C=0), dict(BURST, name="next", x3C=0, x4C=0, **({"x2C": fade} if fade else {}))); v = []
        for _ in range(12): v.append(counts(m, s)); step(m, s)
        out[name] = v
    return f"particles in each emitter after each update {out}", out["known"] == out["other case"] and out["known"][3] == [1, 1] and out["unknown"][3] == [0] and not any(out["no CrossFadeDuration"][3])
@claim("particles.md Going over", "an emitter going over makes its new particles by the target's rates, each with a partner; after CrossFadeDuration it ends if none is left then", True)
def fade_system():
    out = {}
    for name, rate, own in (("target without rates", 0, 0), ("target of rate 50", 50, 0), ("target of rate 50 that works for 500 updates", 50, 500)):
        m = plain(); t = dict(name="out", x2C=6, x9C=0, **({"x34": rate, "x3C": -1, "x44": -1} if rate else {}), **({"x24": own} if own else {}))
        s = system(m, dict(x34=100, x3C=-1, x44=-1, x94=20, x9C=0, x24=500), t); step(m, s, 4); fade(m, s, "OUT"); v = []
        while len(v) < 14 and not flag(m, s + 0x1C): step(m, s); v.append(counts(m, s))
        out[name] = v, "ended" if flag(m, s + 0x1C) else "goes on"
    return f"particles of both emitters after each update, CrossFadeDuration 6: {out}", [(len(v), e) for v, e in out.values()] == [(7, "ended"), (7, "ended"), (14, "goes on")] and out["target without rates"][0][:5] == [[5, 5]] * 5
@claim("particles.md Going over", "a full pool of emitters: the system ends instead; an unknown name or a target without CrossFadeDuration: nothing happens")
def fade_not():
    out = {}
    for name, to, x2c, full in (("full", "out", 6, 1), ("unknown", "other", 6, 0), ("no duration", "out", 0, 0)):
        m = plain(); s = system(m, dict(BURST), dict(BURST, name="out", **({"x2C": x2c} if x2c else {}))); before = counts(m, s); fx = m.u32(m.effects); keep = m.i32(fx + 0x2C)
        if full: m.put(fx + 0x2C, m.i32(fx + 0x24))
        fade(m, s, to); out[name] = flag(m, s + 0x1C), len(emitters(m, s)) - len(before)
    return f"(system ended, emitters added) {out}", out == {"full": (1, -1), "unknown": (0, 0), "no duration": (0, 0)}
def fade(m, s, name): m.call(0x526F00, s, eax=m.text(name))

@claim("particles.md Going over", "place, size, stretch and angle run from old to new only if both give them, otherwise the one that does counts; colours count as given on both sides always", True)
def mixed():
    out = {}
    for name, a, b in (("both", {"x11C": 1, "x124": 2, "xE4": 1}, {"x11C": 3, "x124": 4, "xE4": 0}), ("old only", {"x11C": 4, "x124": 2, "xE4": .4}, {}), ("new only", {}, {"x11C": 3, "x124": 4, "xE4": 0})):
        m = plain(); s = system(m, dict(BURST, x9C=0, **a), dict(name="out", x2C=11, x9C=0, x24=50, **b)); fade(m, s, "out"); p = next(q for e in emitters(m, s) for q in particles(m, e) if m.u32(q + 0x34)); v = []
        for _ in range(3): step(m, s, 3); o = look(m, p); v.append((o["size"], o["stretch"], o["red"], o["green"]))
        out[name] = v
    return f"(size, stretch, red, green) three times over the way, CrossFadeDuration 11: {out}", [[v[k][:2] for k in (0, 2)] for v in out.values()] == [[(1.8, 2.8), (3, 4)], [(4, 2)] * 2, [(3, 4)] * 2] and [v[0][2] for v in out.values()] == [153, 163.2, 153]
# Drawing
def picture(m, w=20, h=10, columns=4, rows=2): p = m.alloc(0x100); m.put(p + 0x24, w * columns, h * rows); m.put(p + 0x2C, rows, columns); return p
def canvas(m, d3=1):
    """What the original hands on for each picture: which, cell, colour, mode, middle."""
    g = m.alloc(0x100); m.put(g + 8, 0.0, 0.0); m.put(g + 0x10, 1.0, 1.0); m.put(g + 0x20, 0, 0, 800, 600); m.put(g + 0x30, 0, 0, 0, 255); m.seen = []
    def add(x):
        a = [x.arg(k) for k in range(6)]; x.seen.append(dict(pic=a[1], rect=tuple(x.i32(a[5] + 4 * k) for k in range(4)), colour=tuple(x.i32(a[3] + 4 * k) for k in range(4)), mode=a[4], at=(round(x.f32(a[2] + 8), 2), round(x.f32(a[2] + 20), 2)), size=(round(x.f32(a[2]), 2), round(x.f32(a[2] + 16), 2)))); x.ret(0, POP)
    m.replace(0x44A9C0, add); m.replace(0x44A8A0, lambda x: x.ret(0, 4)); m.replace(0x5E0E00, lambda x: x.ret(d3)); m.replace(0x5A1320, lambda x: x.ret(x.i32(x.ecx + 0x24) // x.i32(x.ecx + 0x30))); m.replace(0x5A1300, lambda x: x.ret(x.i32(x.ecx + 0x28) // x.i32(x.ecx + 0x2C))); m.replace(0x59EB80, lambda x: (x.seen.append(("fill", tuple(x.i32(x.esp + 4 + 4 * k) for k in range(4)))), x.ret(0, 16))); return g
POP = 24
def draw(m, e, g): m.seen.clear(); m.call(0x526B10, g, ecx=e); return list(m.seen)
def shown(more, change=lambda m, s, e, p: None, d3=1, updates=0, **size):
    m = plain(); pic = picture(m, **size); s = system(m, dict(BURST, picture=pic, x9C=0, **more)); g = canvas(m, d3); step(m, s, updates); e = emitters(m, s)[0]; ps = particles(m, e); change(m, s, e, ps[0] if ps else 0); r = draw(m, e, g)
    for d in r: isinstance(d, dict) and d.update(own=d.pop("pic") == pic)
    return r
@claim("particles.md Drawing", "colour cut off at 0 and 255, rounded; with alpha 0 or less nothing is drawn; stretch only the height")
def colours():
    a = shown({"xE4": 3, "xEC": .5, "xF4": -1, "xFC": .2, "x11C": 2, "x124": 3}); b = shown({"xFC": 0}); return f"red 3, green 0.5, blue -1, alpha 0.2, size 2, stretch 3: {a}, alpha 0: {b}", a[0]["colour"] == (255, 128, 0, 51) and a[0]["size"] == (2, 6) and b == []
@claim("particles.md Drawing", "the cell: a set frame, else by AnimationRate, else by age if Animated, else the particle's own; column and row kept inside the picture")
def cells():
    col = lambda r: r[0]["rect"][0] // 20; age = lambda v: (lambda m, s, e, p: m.put(p + 0xC, float(v))); out = {}
    out["Animated, 4 frames, at 0, 0.3, 0.6, 1"] = [col(shown(dict(animated=1, frames=4), age(t))) for t in (0, .3, .6, 1)]
    out["a set frame 3 before that"] = col(shown(dict(animated=1, frames=4), lambda m, s, e, p: m.put(e + 0x60, 3)))
    out["frame 9 of 4 columns"] = col(shown(dict(frames=4), lambda m, s, e, p: m.put(e + 0x60, 9)))
    out["AnimationRate before Animated"] = [col(shown(dict(animated=1, frames=4, x15C=100), lambda m, s, e, p: m.put(p + 0x14, t))) for t in (.3, .8)]
    return f"column {out}", list(out.values()) == [[0, 1, 2, 3], 3, 3, [1, 3]]
@claim("particles.md Fields", "AnimationRate: rounds x 0.01 per update, begins again after the last frame")
def rate():
    out = {}
    for r in (30, 250):
        m = plain(); s = system(m, dict(BURST, frames=4, x15C=r, x9C=0)); p = particles(m, emitters(m, s)[0])[0]; v = []
        for _ in range(5): v.append(round(m.f32(p + 0x14), 2)); step(m, s)
        out[r] = v
    return f"part of the round after each update by rate {out}", out == {30: [.3, .6, .9, .2, .5], 250: [.5, 0, .5, 0, .5]}
@claim("particles.md Fields", "a clip cuts off its share; the rest is not drawn where it was but half the cut further right or down", True)
def clips():
    out = {k: [(d["rect"], d["at"]) for d in shown({k: .5})] for k in ("x13C", "x144", "x14C", "x154")}; out["none"] = [(d["rect"], d["at"]) for d in shown({})]
    return f"cell 20 x 10 at (100, 200), half cut off by field: (part of the picture, its middle) {out}", {k: v[0][1] for k, v in out.items()} == {"x13C": (100, 205), "x144": (100, 200), "x14C": (110, 200), "x154": (100, 200), "none": (100, 200)}
@claim("particles.md Flags", "2: whole pixels; 8: adds; 9: fills the screen with its colour; 10 only without 3D, 11 only with 3D")
def flags():
    out = {f"{n}{' 3D' if d3 else ''}": shown({"flags": 1 << n}, lambda m, s, e, p: m.put(p + 0x20, 100.6, 200.3), d3) for n in (2, 8, 9, 10, 11) for d3 in (0, 1)}
    return f"{out}", [bool(v) for v in out.values()] == [True] * 7 + [False, False, True] and out["2"][0]["at"] == (101, 200) and out["8"][0]["mode"] == 1 and out["9"] == [("fill", (0, 0, 800, 600))]
@claim("particles.md Drawing", "from outside: another picture, a second added pass, colour and size of the emitter")
def outside():
    def other(m, s, e, p): m.call(0x526D80, esi=picture(m, 30, 30, 1, 1), edx=s)
    out = {"other picture": shown({}, other), "second pass": shown({}, lambda m, s, e, p: m.call(0x526D50, esi=s, edx=1)), "size 2": shown({}, lambda m, s, e, p: m.call(0x526DB0, 2.0, edx=s)), "colour": shown({}, lambda m, s, e, p: m.put(e + 0x3C, 100, 50, 0, 200))}
    return f"{out}", not out["other picture"][0]["own"] and [d["mode"] for d in out["second pass"]] == [0, 1] and out["size 2"][0]["size"] == (2, 2) and out["colour"][0]["colour"] == (100, 50, 0, 200)

def run(i):
    try: text, good = CLAIMS[i][2](); return text, ("read again" if CLAIMS[i][3] else "agrees") if good else "DIFFERS"
    except Exception as e: import traceback; return f"not run: {type(e).__name__} {str(e)[:200]} at line {traceback.extract_tb(e.__traceback__)[1].lineno}", "?"
if __name__ == "__main__":
    wanted = [i for i, c in enumerate(CLAIMS) if not sys.argv[1:] or any(a in c[2].__name__ for a in sys.argv[1:])]
    with ProcessPoolExecutor(6) as pool: done = list(pool.map(run, wanted))
    for i, (got, verdict) in zip(wanted, done): print(f"{CLAIMS[i][0]}: {CLAIMS[i][1]} | {got} | {verdict}")
    print(f"{len(wanted)} claims, " + ", ".join(f"{sum(v == w for _, v in done)} {t}" for w, t in (("agrees", "agree"), ("read again", "read again"), ("DIFFERS", "differ"))))
