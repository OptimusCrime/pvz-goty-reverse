#!/usr/bin/env python3
"""For tools/emutest.py: a level with particle systems, emitters, particles and trails at work, for the files game/particle_*, game/effect_* and game/trail_*.
The kinds are made up here (none of the game's own), the systems by the original's functions. case() pokes what decides: flags, shapes, ages, who goes over to whom. Nothing here changes what is compared.
"""
import struct
from animation_rules import track
from emudefinitions import clock, noted_memory
f32 = lambda v: struct.unpack("<I", struct.pack("<f", v))[0]
PREFIXES = ("game/particle_", "game/effect_", "game/trail_", "game/effects_make")
SYSTEM, EMITTER, PARTICLE, TRAIL, KIND = 0x2C, 0xB0, 0xA0, 0xEC, 0x164
TRACKS = (0x24, 0x2C, 0x34, 0x3C, 0x44, 0x4C, 0x54, 0x5C, 0x64, 0x6C, 0x74, 0x7C, 0x84, 0x8C, 0x94, 0x9C, 0xA4, 0xAC, 0xB4, 0xBC, 0xC4, 0xCC, 0xE4, 0xEC, 0xF4, 0xFC, 0x104, 0x10C, 0x114, 0x11C, 0x124, 0x12C, 0x134, 0x13C, 0x144, 0x14C, 0x154, 0x15C)
WHITE = (0xAC, 0xB4, 0xBC, 0xC4, 0xCC, 0xE4, 0xEC, 0xF4, 0xFC, 0x104, 0x11C, 0x124)  # 1 where the file says nothing
LIMITS = (0x3C, 0x44)  # -1 there
FLAGS = (1, 2, 4, 8, 0x10, 0x20, 0x40, 0x80, 0x100, 0x200)

def prepare(b):
    m = b.m; thread = m.alloc(0x240); m.put(thread + 0x14, 1); m.replace(0x6AC36F, lambda x: x.ret(thread))  # what the C library keeps per thread: the state of its random numbers
    m.put(0x7AACA8, 255, 255, 255, 255); p = b.particles = type("Particles", (), {})()
    line = lambda *v: [(0, v[0], v[-1], 1, 1)]; way = lambda a, z: [(0, a, a, 1, 1), (.4, z, a, 5, 1), (1, z, z, 1, 1)]
    empty, names = m.text(""), [m.text(n) for n in ("first", "Second", "FadeOut", "none")]; p.names = [*names, m.text("SECOND"), m.text("fadeout")]; p.empty = empty
    def kind(at, name, fields=(), own=(), over=None, frames=1, flags=0, shape=1, **values):
        m.put(at + 0xC, frames, 0, flags, shape, names[name], empty if over is None else names[over])
        for k in TRACKS:
            v = values.get(f"x{k:X}"); given = v is not None; v = v or line(1 if k in WHITE else -1 if k in LIMITS else 0); h = track(m, v if given else [(0, v[0][1], v[0][2], 0, 1)]); given or k in WHITE + LIMITS or (0,)
            if given or k in WHITE + LIMITS + (0x94,): m.put(at + k, m.u32(h), len(v))
        for place, rows in ((0xD4, fields), (0xDC, own)):
            if not rows: continue
            a = m.alloc(0x14 * 4); m.put(at + place, a, len(rows))
            for i, (n, x, y) in enumerate(rows): m.put(a + 20 * i, n, m.u32(track(m, x)), len(x), m.u32(track(m, y)), len(y))
    lists = []
    def system(*kinds):
        d = m.alloc(KIND * len(kinds)); [kind(d + KIND * i, **k) for i, k in enumerate(kinds)]; lists.append((d, len(kinds)))
    fade = dict(name=2, x2C=line(5, 9), x9C=line(3))
    system(dict(name=0, x24=line(40, 60), x34=line(30, 90), x44=line(9), x94=line(10, 30), x9C=line(50, 200), xA4=line(0, 360), x5C=line(-5, 5), x54=line(2, 9), fields=[(1, line(.1), line(.2)), (2, line(20), line(50))], shape=0, x10C=way(0, 40), xE4=way(1, .5)), dict(fade))
    system(dict(name=0, x34=line(200), x3C=line(3), x4C=line(12), x94=line(20), x6C=line(-20, 20), x74=line(-9, 9), x7C=line(.5), x84=line(.2), frames=4, fields=[(10, line(50), line(3)), (9, way(2, 5), line(3)), (8, line(0), line(4)), (6, way(0, 30), way(3, 9))], own=[(7, way(0, 50), line(4)), (3, line(1), line(1))], x15C=line(300), x12C=line(.5), x134=line(200)),
           dict(name=1, x24=line(15), x34=line(100), x8C=line(0, 1), x6C=line(-20, 20), x74=line(-9, 9), x94=line(6), shape=2, x9C=line(100), over=2), dict(fade, x94=line(12), x24=line(8), x34=line(50)))
    system(dict(name=0, x24=line(30), x34=line(70), x94=line(9), shape=3, x8C=line(0, 1), x54=line(10), xA4=line(0, 90), x114=line(100), fields=[(3, line(9), line(9)), (4, line(1), line(.5)), (11, line(5), line(2)), (5, line(20), line(30))]), dict(name=1, x4C=line(5), x3C=line(5), shape=4, x94=line(50), x54=line(4), xA4=line(0), flags=0x80))
    system(dict(name=0, x24=line(50), x34=line(100), x94=line(5), over=1, shape=1), dict(name=1, x2C=line(4), x94=line(9)), dict(name=2, x2C=line(5, 9), x24=line(20), x34=line(300)))
    p.data = m.alloc(8 * 0x80); m.put(0x731C9C, p.data); p.kinds = [d + KIND * i for d, n in lists for i in range(n)]
    for i in range(0x80): m.put(p.data + 8 * i, *lists[i % len(lists)])
    p.pools = m.u32(m.effects); new = [m.call(0x5271E0, float(100 + 50 * i), 200.0, 5, i % 4, esi=p.pools) & 0xFFFFFFFF for i in range(9)]
    for i, s in enumerate(new):
        for _ in range((3, 8, 5, 6, 12, 2, 4, 7, 1)[i]): m.call(0x525AF0, s)
    for i in (0, 3, 7, 4): m.call(0x526F00, new[i], eax=names[2])
    for i in (0, 1, 3, 7, 4): m.call(0x525AF0, new[i])
    pool = lambda at, size, id_at: [m.u32(p.pools + at) + size * i for i in range(m.u32(p.pools + at + 4)) if m.u32(m.u32(p.pools + at) + size * i + id_at) >> 16]
    p.systems = new; p.emitters = pool(0x1C, EMITTER, 0xAC); p.particles = pool(0x38, PARTICLE, 0x9C)
    p.trails = b.places["Trail*"] = b.places.get("Trail*") or trails(b); p.fields = [m.u32(k + at) + 20 * i for k in p.kinds for at in (0xD4, 0xDC) for i in range(m.u32(k + at + 4))]
    b.places |= {"Particles*": new, "Emitter*": p.emitters, "Particle*": p.particles, "FieldRow*": p.fields, "EmitterKind*": p.kinds, "ParticlePools*": [p.pools], "SystemKind*": [p.data + 8 * i for i in range(4)], "Effects*": [m.effects], "RowPick*": [m.board + 0x66C], "Pool<Particles>*": [p.pools], "Pool<Emitter>*": [p.pools + 0x1C], "Pool<Particle>*": [p.pools + 0x38], "Pool<Animation>*": [m.u32(m.effects + 8)], "EffectList*": [e + 8 for e in p.emitters] + [s + 0xC for s in p.systems]}
    whole = track(m, [(0, 0, 1, 1, 1)]); p.whole_path = m.u32(whole), 1; wide = track(m, [(0, -30, 40, 1, 1)]); p.wide = m.u32(wide), 1; p.made = [whole, wide]
    p.tracks = [k + at for k in p.kinds for at in TRACKS if m.u32(k + at + 4)]; b.places["FloatTrack*"] = p.tracks
    weights = m.alloc(0x100); [m.put(weights + 8 * i, 7 + i, (3, 0, 10, 5, 1)[i % 5]) for i in range(10)]; grid = m.alloc(0x100); [m.put(grid + 12 * i, i, i % 5, (3, 0, 10, 5, 1)[i % 5]) for i in range(10)]
    colours = m.alloc(0x80); [m.put(colours + 16 * i, *v) for i, v in enumerate(((255, 255, 255, 255), (100, 0, 30, 128), (-5, 300, 20, 255), (1, 2, 3, 4)))]; numbers = m.alloc(0x100); [m.put(numbers + 4 * i, float((1, 0, 5, .5, 2, -3, 0, .2, 1)[i % 9])) for i in range(40)]
    b.places |= {"Weighted*": [weights], "WeightedSquare*": [grid], "Colour*": [colours + 16 * i for i in range(5)], "float*": [numbers, numbers + 36, numbers + 72]}; p.fades = [e for e in p.emitters if m.u32(e + 0x58)]
    p.fixed = {p.pools + at + 0xC for at in (0, 0x1C, 0x38)}; p.links = [m.u32(p.pools + at + 4) for at in (0x54, 0x68)]  # the blocks with the pieces of all lists
    p.trail_tracks = [k + 0x10 + 8 * i for k in {m.u32(t + 0xB4) for t in p.trails} for i in range(5) if m.u32(k + 0x14 + 8 * i)]
    p.field_tracks = sorted({m.u32(k + at) + 20 * i + part for k in p.kinds for at in (0xD4, 0xDC) for i in range(m.u32(k + at + 4)) for part in (4, 12) if m.u32(m.u32(k + at) + 20 * i + part + 4)})
    clock(b); noted_memory(b); drawing(b); p.block, p.chain = m.alloc(0x20), m.alloc(0x20); m.put(p.chain, p.block); p.shapes = m.alloc(0x200); p.pixel_table = m.alloc(0x80); at = m.alloc(16); m.replace(at, lambda x: (b.outside.append("pixels fetched"), x.ret(0))[1]); m.put(p.pixel_table + 0x68, at)

def drawing(b):
    """A page and pictures with cells; what reaches the framework is noted. Triangles on the stack are noted by what is in them, not by their address."""
    m = b.m; p = b.particles; note = b.outside.append; page = m.alloc(0x80); target = m.alloc(0x80); m.call(0x59E6C0, 0, ecx=page); m.put(page + 4, target); p.page = page
    p.pictures = [m.alloc(0x60) for _ in range(3)]; [m.put(a + 0x24, 80 * (i + 1), 100, 1, *((1, 1), (4, 12), (8, 2))[i]) for i, a in enumerate(p.pictures)]
    on_stack = lambda a: "own" if 0x0F000000 <= a < 0x0F100000 else hex(a); state = lambda x, a: x.read(a + 8, 0x42).hex()
    m.replace(0x44A8A0, lambda x: (note(f"draw all {on_stack(x.esi)} {x.arg(0):#x} {x.u32(x.esi):#x} {x.u32(x.esi + 0x3C04)}"), x.ret(0, 4))[1])
    m.replace(0x44A9C0, lambda x: (note(f"add {x.eax:#x} {on_stack(x.edi)} {x.arg(0):#x} {x.arg(1):#x} {x.read(x.arg(2), 36).hex()} {x.read(x.arg(3), 16).hex()} {x.arg(4)} {x.read(x.arg(5), 16).hex()}"), x.ret(0, 24))[1])
    m.replace(0x59EB80, lambda x: (note(f"fill {state(x, x.ecx)} {[x.arg(i) for i in range(4)]}"), x.ret(0, 16))[1])
    def corner(x, a): return x.read(a, 20).hex() if x.u32(a + 16) else "nothing"  # of a piece that is left out only the colour is known
    m.replace(0x59FA30, lambda x: (note(f"triangles {state(x, x.ecx)} {x.arg(0):#x} {[corner(x, x.arg(1) + 20 * i) for i in range(3 * x.arg(2))]}"), x.ret(0, 12))[1])
    b.places |= {"Graphics*": [page], "Triangles*": [m.alloc(0x3C10)], "ParticleLook*": [m.alloc(0x40)], "Colour*": b.places["Colour*"], "TrailRecord*": p.trails, "Point*": [m.alloc(0x10)]}; p.card = m.u32(m.app + 0x3A0) or m.alloc(0x100); m.put(m.app + 0x3A0, p.card)

def shapes(b, pokes, name, give, rng):
    """Matrices, four corners, a small picture with visible and invisible pixels, colours."""
    m, p = b.m, b.particles; a, c, r = p.shapes, p.shapes + 0x40, p.shapes + 0x80; real = lambda: f32(rng.choice((0, 1, -1, rng.uniform(-3, 3), rng.uniform(-200, 200))))
    if name.startswith("Matrix_"): give("result", rng.choice((r, a))); give("m", a); give("a", a); give("b", c); pokes.update({(x + 4 * i, 4): real() for x in (a, c) for i in range(9)})
    if name in ("Matrix_FromScaleAngle", "Math_Floor"): give("matrix", r); [give(k, real()) for k in ("x", "y", "scaleX", "scaleY", "value")]; give("angle", f32(rng.uniform(-7, 7)))
    if name == "PointF_Clear": give("point", a)
    if name == "CharRect_Set": give("entry", r); give("place", a); give("character", c); pokes.update({(a + 4 * i, 4): rng.getrandbits(32) for i in range(5)})
    if name.startswith("Point_"):
        give("corners", a); give("point", c); w = rng.uniform(5, 50); lean = rng.uniform(-9, 9); [pokes.__setitem__((a + 4 * i, 4), f32(v)) for i, v in enumerate((lean, 0, w + lean, 1, w, w, 0, w))]; pokes[c, 4], pokes[c + 4, 4] = f32(rng.choice((0, w, rng.uniform(-9, w + 9)))), f32(rng.choice((0, w, rng.uniform(-9, w + 9))))
    if name.startswith("Image_"):
        pokes[b.clock, 4] = f32(rng.choice((0, 25))); w, h = (rng.randrange(name == "Image_AverageNeighbours", 5) for _ in range(2)); x, y = rng.randrange(max(w, 1)), rng.randrange(max(h, 1)); pixels = p.shapes + 0x100; bright = rng.random() < .2; give("picture", a); give("pixel", pixels + 4 * (y * w + x)); give("x", x); give("y", y)
        pokes.update({(a + 0x24, 4): w, (a + 0x28, 4): h, (a, 4): p.pixel_table, (a + 0x38, 4): rng.choice((0, pixels, pixels, pixels)), (a + 0x3C, 4): 7, (a + 0x51, 1): rng.randrange(4) > 0}); pokes.update({(pixels + 4 * i, 4): rng.choice((0, rng.getrandbits(24), rng.getrandbits(32), 0xFFFFFFFF if bright else 0x80102030)) for i in range(w * h)})
    if name.startswith(("Colour_", "Color_")):
        give("result", r); give("b", c) if name != "Color_Multiply" else (give("a", rng.choice((-9, 0, 255, 255, 300, 100))), give("b", rng.choice((-9, 0, 255, 300, 80)))); name != "Color_Multiply" and give("a", a); pokes.update({(x + 4 * i, 4): rng.choice((0, 255, 100, 200, -300, 400)) & 0xFFFFFFFF for x in (a, c) for i in range(4)})

def trails(b):
    m = b.m; pool = m.u32(m.effects + 4); block, used = m.u32(pool), m.u32(pool + 4); line = lambda a, z: m.u32(track(m, [(0, a, a, 1, 1), (1, z, z, 1, 1)])); out = []
    kind = m.alloc(0x40); m.put(kind, 0, 8, 1.0, 1); [m.put(kind + 0x18 + 8 * i, line(*v), 2) for i, v in enumerate(((9, 1), (1, 1), (1, 0), (1, .5)))]
    for t in range(max(0, used - 2), used):
        a = block + TRAIL * t; out.append(a); n = 5 + t % 2; [m.put(a + 8 * i, 100.0 + 9 * i, 50.0 + 5 * (i % 3) * i) for i in range(n)]; m.put(a + 0xA0, n); m.put(a + 0xB4, kind); m.put(a + 0xB8, .3, .6, .1, .9)
    return out

COURSES = {*range(14)} - {8}  # for 8 and beyond 13 the original reads what lies on its stack
def case(b, pokes, name, places, args, regs, stack, rng):
    """Another state of the systems; arguments that belong together."""
    m, p = b.m, b.particles; chance = lambda x: rng.random() < x; now = lambda a: pokes.get((a, 4), m.u32(a))
    def give(argument, v):
        for place, (_, arg) in zip(places, args):
            if arg == argument: (stack.__setitem__(int(place[1:]), v & 0xFFFFFFFF) if place.startswith("s") else regs.__setitem__(place, v & 0xFFFFFFFF))
    def have(argument): return next((stack[int(q[1:])] if q.startswith("s") else regs[q] for q, (_, arg) in zip(places, args) if arg == argument), 0)
    for at in list(pokes):  # what holds the lists together stays
        a = at[0]
        if any(l <= a < l + 0x3010 for l in p.links) or any(e + 4 <= a < e + 0x18 for e in p.emitters) or any(s + 4 <= a < s + 0x1C for s in p.systems) or any(q <= a < q + 4 or q + 0x9C <= a < q + 0xA0 for q in p.particles) or a in p.fixed: del pokes[at]
    particle = have("particle") or rng.choice(p.particles); emitter = m.u32(particle)
    if have("particle") and have("emitter"): give("emitter", emitter)
    elif have("emitter"): emitter = have("emitter")
    if have("particle") and have("from"): give("from", emitter); emitter in p.fades and chance(.8) and give("to", m.u32(p.pools + 0x1C) + EMITTER * (m.u32(emitter + 0x58) & 0xFFFF))
    if have("from") and have("to") and have("from") == have("to"): give("to", next(e for e in p.emitters if e != have("from")))
    kind = m.u32(emitter)
    if name in ("Particle_FindEmitter", "Particle_FadeToNamed", "Particles_CrossFadeSystem", "ParticleSystem_SetColour"):
        for arg in ("name", "maybe"): (arg != "maybe" or have("maybe")) and give(arg, rng.choice(p.names))
    if have("system") and name.startswith(("Particles_Cross",)) and chance(.6): give("name", p.names[rng.choice((2, 5))])
    if have("system") and chance(.8): e = m.u32(p.pools + 0x1C) + EMITTER * (m.u32(m.u32(have("system") + 0xC)) & 0xFFFF) if m.u32(have("system") + 0xC) else emitter; kind = m.u32(e)
    if have("number") and name.endswith("ApplyField"): give("number", rng.randrange(4))
    if have("kind") and name in ("Effects_AddParticles", "ParticleSystem_Construct"): give("kind", rng.randrange(4))
    if name == "Emitter_Start": give("system", m.u32(emitter + 4))
    if name == "Emitter_SpawnParticle": n = rng.randrange(1, 9); give("count", n); give("number", rng.randrange(n))
    if have("x") and name in ("ParticleSystem_SetPosition", "Emitter_SetPosition") or name == "Emitter_SetPosition" and chance(.5):
        x, y = m.f32(emitter + 0x1C), m.f32(emitter + 0x20); give("x", f32(x + rng.choice((0, 0, 5, -3)))); give("y", f32(y + rng.choice((0, 0, 5, -3))))
    if chance(.1) and have("system"): pokes[have("system") + 0x24, 1] = 1
    if chance(.1) and have("system"): pokes.update({(have("system") + at, 4): 0 for at in (0xC, 0x10, 0x14)})  # none left
    for owner in ("emitter", "from"):
        if chance(.1) and have(owner) and not have("particle"): pokes.update({(have(owner) + at, 4): 0 for at in (8, 0xC, 0x10)})
    # ages and times
    for q in {particle, rng.choice(p.particles)}:
        if chance(.5): d = rng.choice((1, 2, 5, 30)) if chance(.2) else now(q + 4); pokes[q + 4, 4] = d; pokes[q + 8, 4] = max(0, rng.choice((0, d - 1, d, d + 1, d // 2)))
        if chance(.3): pokes[q + 0x10, 4] = f32(rng.choice((-1, 0, .3, .9)))
        if chance(.2): pokes[q + 0x38, 4] = rng.choice((0, 0, 1, 7, 0xFFFFFFFF))
        if chance(.2): pokes[q + 0x34, 4] = rng.choice((0, m.u32(rng.choice(p.particles) + 0x9C), 0x12340001, 0xFFFF0400))
        if chance(.2): pokes[q + 0x14, 4] = f32(rng.uniform(0, .99))
        if chance(.3): pokes.update({(q + at, 4): f32(rng.uniform(-9, 9)) for at in (0x18, 0x1C, 0x30)})
        if chance(.3): pokes.update({(q + 0x20, 4): f32(rng.uniform(0, 500)), (q + 0x24, 4): f32(rng.uniform(0, 500))})
        if chance(.05): pokes[q + 0x20, 4] = m.u32(emitter + 0x1C); pokes[q + 0x24, 4] = m.u32(emitter + 0x20)
        if pokes.get((q + 0x34, 4)) == m.u32(q + 0x9C): pokes[q + 0x34, 4] = 0
    for e in {emitter, rng.choice(p.emitters)}:
        if chance(.4): d = now(e + 0x2C); pokes[e + 0x28, 4] = max(0, rng.choice((0, d - 2, d - 1, d, d // 2)))
        if chance(.2): pokes[e + 0x5C, 4] = rng.choice((0, 0, 1, 2, 9))
        if chance(.2): pokes[e + 0x58, 4] = rng.choice((0, 0, m.u32(rng.choice(p.emitters) + 0xAC), 0x12340001, 0xFFFF0400))
        if pokes.get((e + 0x58, 4)) == m.u32(e + 0xAC): pokes[e + 0x58, 4] = 0
        if chance(.1): pokes[e + 0x38, 1] = rng.randrange(2)
        if chance(.2) and now(e + 0x58) & 0xFFFF < 0x400: pokes[m.u32(p.pools + 0x1C) + EMITTER * (now(e + 0x58) & 0xFFFF) + 0x38, 1] = 1  # what it goes over to is over itself
        if chance(.2): pokes[e + 0x24, 4] = rng.choice((0, 4, 5, 12, 13))
        if chance(.3): pokes[e + 0x18, 4] = f32(rng.uniform(0, .999))
        if chance(.2): pokes[e + 0x34, 4] = f32(rng.choice((-1, 0, .5)))
        if chance(.2): pokes[e + 0x50, 4] = f32(rng.choice((1, 1, .5, 2)))
        if chance(.3): pokes.update({(e + 0x3C + 4 * i, 4): rng.choice((1, 255, 0, 100)) for i in range(4)})
        if chance(.2): pokes[e + 0x60, 4] = rng.choice((0xFFFFFFFF, 0, 2, 30))
    # its kind
    for k in {kind, rng.choice(p.kinds)} | ({m.u32(have("to"))} if have("to") else set()):
        if chance(.5): pokes[k + 0x14, 4] = sum(f for f in FLAGS if chance(.25)) | rng.choice((0, 0, 0, 0x400, 0x800))
        if chance(.4): pokes[k + 0x18, 4] = rng.randrange(5)
        if chance(.2): pokes[k + 0x20, 4] = rng.choice((*p.names, p.empty))
        for at in [rng.choice(TRACKS) for _ in range(rng.choice((0, 1, 2, 4)))]:
            how = rng.random(); t = rng.choice(p.tracks)
            if how < .4: pokes[k + at, 4], pokes[k + at + 4, 4] = m.u32(t), m.u32(t + 4)  # as another value has it
            elif how < .7: pokes[k + at, 4], pokes[k + at + 4, 4] = 0, 0
            elif now(k + at + 4): pokes[now(k + at) + 0xC, 4] = rng.choice((0, 1, 1))
        if chance(.15): pokes[k + 0x15C, 4], pokes[k + 0x160, 4] = m.u32(rng.choice(p.tracks)), 1
        for at in (0x24, 0x2C, 0x4C, 0x94, 0x15C):  # what asks whether a value is given at all: a node that says no, and times of nothing
            nodes = now(k + at) if now(k + at + 4) else 0
            if nodes and chance(.2): pokes[nodes + 0xC, 4] = 0
            elif nodes and chance(.2): pokes[nodes + 4, 4] = pokes[nodes + 8, 4] = 0
        if chance(.7 if name == "Emitter_SpawnParticle" else .3): pokes[k + 0x18, 4] = rng.choice((2, 3, 4, 4)); pokes[k + 0x8C, 4], pokes[k + 0x90, 4] = p.whole_path  # anywhere on the way round
        if chance(.2): pokes[k + 0x10, 4] = rng.randrange(2); pokes[k + 0xC, 4] = rng.choice((1, 4))
    if name == "Emitter_SpawnParticle" and chance(.3):  # somewhere on the edge of a box
        pokes[kind + 0x18, 4] = 2; pokes[emitter + 0x74, 4] = f32(rng.random()); [pokes.update({(kind + at, 4): t[0], (kind + at + 4, 4): t[1]}) for at, t in ((0x6C, p.wide), (0x74, p.wide), (0x8C, p.whole_path))]
    if name == "Emitter_SpawnParticle" and chance(.1): t = rng.choice([t for t in p.tracks if m.u32(t + 4) > 1]); pokes[kind + 0xA4, 4], pokes[kind + 0xA8, 4] = m.u32(t), m.u32(t + 4); pokes[kind + 0x18, 4] = 0  # its direction changes with time
    if name == "Particle_ValuesNow" and now(particle + 0x34) & 0xFFFF < 0x400:  # the one whose place it takes says nothing about some colours
        e = m.u32(m.u32(p.pools + 0x38) + PARTICLE * (now(particle + 0x34) & 0xFFFF)); k = m.u32(e)
        if k in p.kinds: pokes.update({(e + 0x3C + 4 * i, 4): 1 for i in range(4) if chance(.7)}); pokes.update({(k + at + n, 4): 0 for at in (0xAC, 0xB4, 0xBC, 0xC4, 0xE4, 0xEC, 0xF4, 0xFC) if chance(.4) for n in (0, 4)})
        for which in {k, kind} & {*p.kinds}: pokes.update({(which + at + n, 4): p.whole_path[n // 4] if given else 0 for at in (0x10C, 0x114, 0x11C, 0x124) if chance(.5) for given in (chance(.5),) for n in (0, 4)})
    if "Draw" in name:
        for k in {kind, rng.choice(p.kinds)}:
            if chance(.8): pokes[k, 4] = rng.choice((0, *p.pictures))
            if chance(.5): pokes[k + 4, 4] = rng.choice((0, 1, 3, 7, 20)); pokes[k + 8, 4] = rng.choice((0, 0, 1, 5))
        if chance(.3): pokes[emitter + 0x54, 4] = rng.choice(p.pictures)
        if chance(.3): pokes[emitter + 0x4C, 1] = rng.randrange(2)
        if chance(.5): pokes[p.card + 0x38, 1] = rng.randrange(2)
        if chance(.5): pokes.update({(p.page + 8, 4): f32(rng.choice((0, 12.5, -30))), (p.page + 0xC, 4): f32(rng.choice((0, 7, -3.25))), (p.page + 0x44, 4): rng.randrange(2)})
    if name.endswith("_ApplyField"):
        row = have("field"); pokes[row, 4] = rng.randrange(1, 13); t, u = rng.choice(p.tracks), rng.choice(p.tracks); pokes.update({(row + 4, 4): m.u32(t), (row + 8, 4): m.u32(t + 4), (row + 12, 4): m.u32(u), (row + 16, 4): m.u32(u + 4)}); give("time", f32(rng.choice((0, .2, .5, 1, rng.random()))))
    if name.startswith("Particle_TrackValue"): give("time", f32(rng.choice((-1, 0, .3, 1, 2)))); give("chance", f32(rng.random()))
    for k in p.kinds:  # five shapes; for any other the original reads what lies on its stack
        if pokes.get((k + 0x18, 4), 0) > 4: pokes[k + 0x18, 4] %= 5
    for at, size in list(pokes):  # there are fourteen courses, and tracks have as many nodes as they have
        if size == 4 and any(m.u32(t) <= at < m.u32(t) + 20 * m.u32(t + 4) and (at - m.u32(t)) % 20 in (12, 16) for t in p.tracks + p.trail_tracks + p.field_tracks + p.made) and pokes[at, 4] not in COURSES: pokes[at, 4] = 1
        elif size == 4 and any((at - k) in [x + 4 for x in TRACKS] for k in p.kinds) and pokes[at, 4] > 3: del pokes[at, 4]
        elif size == 4 and any(at - k in (0xD8, 0xE0) for k in p.kinds) and pokes[at, 4] > m.u32(at): pokes[at, 4] = m.u32(at)
        elif size == 4 and any(at - s in (4,) for s in [p.data + 8 * i for i in range(4)]): pokes[at, 4] = rng.randrange(m.u32(at) + 1)
    for at in list(pokes):  # what followed a number that is no address
        try: m.u32(at[0])
        except Exception: del pokes[at]
    if name.startswith("List_Add"):  # the first or the last piece, a store with room or without, one still to be made
        l = have("list"); store = m.u32(l + 0xC); chance(.3) and pokes.update({(l, 4): 0, (l + 4, 4): 0, (l + 8, 4): 0}); chance(.3) and pokes.update({(l + 0xC, 4): 0, (0x731C8C, 4): 0}); chance(.3) and pokes.__setitem__((store, 4), 0)
    if name == "Effects_AddReanim": a = have("pool"); chance(.5) and pokes.__setitem__((a + 0xC, 4), m.u32(a + 4)); chance(.3) and pokes.__setitem__((a + 0x14, 4), rng.choice((0xFFFF, 0xFFFE, 5)))
    # pools nearly or quite full
    if chance(.15): at = p.pools + rng.choice((0, 0x1C, 0x38)); pokes[at + 0x10, 4] = m.u32(at + 8) - rng.choice((0, 0, 1, 2)) if chance(.6) else rng.choice((900, 901))
    if "Row_" in name: pokes.update({(m.board + 0x66C + 16 * i + at, 4): f32(rng.choice(v)) for i in range(6) if chance(.7) for at, v in ((4, (0, 0, 1, 1, 1e-7, 30)), (8, (0, 1, 5, 40, 2000)), (12, (0, 3, 9, 60)))}); give("row", rng.randrange(6))
    if name == "WeightedRow_Smooth": give("weight", f32(rng.choice((0, 1e-7, .1, .3, .5, 1, .01)))); give("since", f32(rng.choice((0, 1, 5, 30, 900)))); give("sinceBefore", f32(rng.choice((0, 2, 9, 60, 3000))))
    if name.startswith("WeightedPick"): give("count", rng.choice((1, 2, 3, 5, 9, 10))); wide = 12 if name.endswith("Grid") else 8; pokes.update({(have("list") + wide * i + wide - 4, 4): rng.choice((0, 1, 7, 100)) or i == 0 for i in range(10)})
    if name.startswith(("Matrix_", "Point", "Math_", "CharRect_", "Image_", "Colour_", "Color_")): shapes(b, pokes, name, give, rng)
    if name == "Colour_Flash": give("period", rng.choice((2, 75, 100, 3))); give("now", rng.randrange(0, 5000))
    for t in p.trails:
        if chance(.3): pokes[t + 0xA0, 4] = rng.choice((0, 1, 2, 3, 6, 8, 20))
        if chance(.2): pokes[t + 0xE4, 4] = rng.choice((255, 400, 2000))
        if chance(.2): n = 8 * rng.randrange(4); pokes[t + n + 8, 4], pokes[t + n + 12, 4] = now(t + n), now(t + n + 4)  # twice the same place
        if chance(.3): d = rng.choice((0, 5, 100)); pokes[t + 0xAC, 4] = max(0, d + rng.choice((-2, -1, 0))); pokes[t + 0xB0, 4] = d
        if chance(.3): k = m.u32(t + 0xB4); pokes[k + 4, 4] = rng.choice((0, 1, 2, 3, 6, 8, 19, 20, 21, 40)); pokes[k + 0xC, 4] = rng.randrange(2); pokes[k + 8, 4] = f32(rng.choice((0, 1, 5, 1000, -1)))
    if name in ("Effects_Destruct", "Particles_FreeAllSystems", "Particles_FreePools"):  # everything as it is, some of it never made
        none = chance(.5); pokes.clear(); none and pokes.__setitem__((p.pools, 4), 0)  # systems hold on to their emitters and particles
        if name == "Effects_Destruct": pokes.update({(m.u32(m.effects + 4 * i) + 4, 4): 0 for i in (2, 3)})  # nothing hangs on anything any more when the game ends
        [pokes.__setitem__((a, 4), 0) for a in (*((p.pools, p.pools + 0x1C, p.pools + 0x38) if none else ()), *(m.u32(m.effects + 4 * i) for i in (1, 2, 3)), *(m.effects + 4 * i for i in range(4) if name == "Effects_Destruct"), p.pools + 0x58, p.pools + 0x6C) if chance(.2)]
        for at in (0x58, 0x6C):
            if chance(.3): pokes[m.u32(p.pools + at), 4] = p.block
    if name == "Pools_FreeAll" or name == "BlockPool_OfSize": n = rng.randrange(4); pokes.clear(); pokes[0x731C8C, 4] = n; pokes.update({(0x72F900 + 20 * i + at, 4): v for i in range(n) for at, v in ((0, p.block), (4, rng.choice((0, p.block, p.chain))), (8, 16), (12, 3), (16, 12 * i + 12))}); give("size", rng.choice((12, 24, 36, 48)))
    if chance(.4) and pokes:
        i = m.u32(0x7E2E00 + 0x9C0); pokes.update({(0x7E2E00 + 4 * n, 4): rng.getrandbits(32) for n in range(i, min(i + 30, 624))})
