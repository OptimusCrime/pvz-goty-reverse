#!/usr/bin/env python3
"""Input and drawing on the board and in the garden: what the hand, the preview, the row of tools, mowers, craters, coins and shots look like, and the
conditions of clicks and lessons that no other tool had seen go both ways. One line per claim: note, sentence | what was measured | agrees / DIFFERS.
Pictures are named by the program's own list and only written down, not painted.

  python tools/ways_play.py [part of a claim's name ...] [--time]
"""
import sys, time
from concurrent.futures import ProcessPoolExecutor
import scene, world
from unicorn.x86_const import UC_X86_REG_FP0, UC_X86_REG_FPSW
from brief import ROWS
from more_rules import floats, runs
from ways_board import Play, Garden, Stop, at, byte, button, grid, listen, pops, words
from zombie_rules import place
CLAIMS = []
def claim(note, text, weight=1): return lambda f: CLAIMS.append((note, text, weight, f)) or f
ADDRESS = {r["name"]: a for a, r in ROWS.items()}
def real(make, *a, **k):
    """The same level with the program's own pictures and fonts (tools/scene.py)."""
    plain = world.World; world.World = scene.Scene
    try: return make(*a, **k)
    finally: world.World = plain
class Ink:
    """What a drawing function asks for, in order: (function, picture or thing, numbers ...); colour and tinting as they stand at that moment."""
    def __init__(k, p):
        k.p, m = p, p.m; k.m, k.log, k.colour, k.tint = m, [], None, 0; k.g = m.alloc(0x100); m.put(k.g + 0x10, 1.0, 1.0); m.put(k.g + 0x28, 800, 600)
        k.who = {m.u32(v): n[6:] for n, v in scene.VARIABLE.items() if n.startswith("IMAGE_") and m.u32(v)}
        def colour(x): k.colour = tuple(x.i32(x.arg(0) + 4 * i) for i in range(4)); x.ret(0, 4)
        m.replace(ADDRESS["Graphics_SetColor"], colour); m.replace(ADDRESS["Graphics_SetColorizeImages"], lambda x: (setattr(k, "tint", x.arg(0) & 255), x.ret(0, 4)))
    def name(k, a): return k.who.get(a, hex(a))
    def on(k, name, what, value=0):
        a = ADDRESS[name]; n = pops(a); k.m.replace(a, lambda x: (k.log.append((name.split("_")[-1], *what(x))), x.ret(value, n)))
    def shade(k): return (k.colour if k.tint else None,)
    def images(k):
        k.on("Graphics_DrawImage", lambda x: (k.name(x.arg(0)), x.i32(x.esp + 8), x.i32(x.esp + 12)) + k.shade())
    def take(k): out, k.log = k.log, []; return out
def st0(m):
    """The number a function has returned on top of the floating stack, wherever that top stands."""
    mant, e = m.u.reg_read(UC_X86_REG_FP0 + (m.u.reg_read(UC_X86_REG_FPSW) >> 11 & 7)); return mant / 2 ** 63 * 2 ** ((e & 0x7FFF) - 16383) * (-1 if e & 0x8000 else 1) if mant else 0.0
def f_(x, i): return round(x.f32(x.esp + 4 + 4 * i), 2)
def plant_images(k): k.on("PlantImage_Draw", lambda x: (x.i32(x.esp + 8), f_(x, 2), f_(x, 3)) + k.shade())
def pots(k): k.on("ZenGarden_DrawPottedPlant", lambda x: ((x.arg(4) - x.user - 0x388) // 88, f_(x, 2), f_(x, 3), f_(x, 5), x.arg(6) & 255) + k.shade())
def owned(m, **n):
    """Bought numbers of the player: item 13 golden can, 14 food, 15 spray, 16 music, 17 glove, 18 mushroom garden, 19 wheelbarrow, 20 snail, 25 aquarium, 26 chocolate, 27 tree, 28 its food."""
    items_ = dict(gold=13, food=14, spray=15, music=16, glove=17, mushrooms=18, barrow=19, snail=20, aquarium=25, chocolate=26, tree=27, treefood=28); [m.put(m.user + 0x1EC + 4 * items_[i], v) for i, v in n.items()]

# What is in hand
@claim("playing.md What the hand looks like", "every tool is one picture at a fixed place beside the pointer; the golden can has its ring; the wheelbarrow carries its plant smaller the older it is, a sprout as small as a grown one", 2)
def hand_tools():
    p = real(Garden, [(0, 2, 0, 0, 1)]); m = p.m; k = Ink(p); k.images(); pots(k); out = {}
    def go(name, held): p.grab(held); m.call(0x43CB10, k.g, eax=p.hand); out[name] = [e[1:4] if e[0] == "DrawImage" else e[2:6] for e in k.take()]
    [go(t, t) for t in (6, 9, 10, 11, 12, 13, 14, 15, 17)]; owned(m, gold=1); go("golden", 9)
    for age in range(4): m.put(m.pots() + 0x24, age); go(f"16, age {age}", 16)
    m.put(m.pots() + 4, 0); go("16, empty", 16); go("nothing", 0)
    want = {6: [("SHOVEL", 10, -30)], 9: [("WATERINGCAN", -3, 12)], 10: [("FERTILIZER", -15, 0)], 11: [("BUG_SPRAY", -9, -1)], 12: [("PHONOGRAPH", -17, 10)], 13: [("CHOCOLATE", -2, -8)], 14: [("ZEN_GARDENGLOVE", -17, 15)], 15: [("ZEN_MONEYSIGN", -17, -10)], 17: [("TREEFOOD", -15, 0)], "golden": [("ZEN_GOLDTOOLRETICLE", -62, -37), ("WATERINGCANGOLD", -3, 12)],
            **{f"16, age {a}": [("ZEN_WHEELBARROW", -20, -23), v] for a, v in enumerate(((21, -15, .4, 1), (10, -35, .6, 1), (15, -25, .5, 1), (21, -15, .4, 1)))}, "16, empty": [("ZEN_WHEELBARROW", -20, -30)], "nothing": []}
    return f"(picture, x, y beside the pointer) or (x, y, size, with pot): {out}", out == want
@claim("playing.md What the hand looks like", "a garden plant is drawn with its pot 22 left and 38 above, in the mushroom garden and the aquarium without one 10 left and above", 2)
def hand_plant():
    out = {}
    for spot in (7, 6, 8):
        p = real(Garden, [(16, 0, 1, 1, 3), (16, 2, 0, 0, 1)]); m = p.m; k = Ink(p); pots(k); m.put(p.b + 0x5564, spot); z = next(q for q in m.plants() if m.i32(q + 0x13C) == 0)
        for held in (3, 5): p.grab(held, 16); m.put(p.hand + 0x38, m.u32(z + 0x148)); m.call(0x43CB10, k.g, eax=p.hand); out[spot, held] = k.take()[0][1:6]
    return f"(scene, held): (plant of the player, x, y, size, pot) {out}", out == {(s, h): (n, *(((-22, -38) if s == 7 else (-10, -10))), 1, int(s == 7)) for s in (7, 6, 8) for h, n in ((3, 0), (5, 1))}
@claim("playing.md What the hand looks like", "a packet's plant is drawn 10 left and 25 above, moved by the height its type has on open ground (0x46b470), 11 and 35 30 lower still, in the zombie puzzles 65 left and 70 higher; held 2 as 1; the hammer is an animation; the cannon's ring only where nothing else is under the pointer and from y 80 on", 2)
def hand_packet():
    out = {}; height = {}
    for name, mode, kinds in (("plant", 0, (0, 1, 11, 35, 48)), ("puzzle", 61, (60, 1))):
        p = real(Play, 9, mode); m = p.m; k = Ink(p); plant_images(k)
        for kind in kinds:
            m.call(0x46B470, 0xFFFFFFFF, 0xFFFFFFFF, eax=0, esi=kind, edi=p.b); height[name, kind] = st0(m)
            for held in (1, 2): p.grab(held, kind); m.call(0x43CB10, k.g, eax=p.hand); out[name, kind, held] = k.take()[0][1:4]
    p = real(Play, 9); m = p.m; k = Ink(p); k.on("Graphics_DrawImageCel", lambda x: (k.name(x.arg(0)), x.i32(x.esp + 8), x.i32(x.esp + 12))); k.on("Reanim_DrawAll", lambda x: ("animation",)); p.set(0, 0); aim = {}
    for name, x, y in (("lawn", 300, 300), ("y 80", 700, 80), ("y 79", 700, 79), ("packet", m.i32(p.bank + 8) + m.i32(p.packet(0) + 8) + 10, m.i32(p.bank + 0xC) + 20)): p.grab(8); m.put(p.b + 0x5570, x, y); m.call(0x43CB10, k.g, eax=p.hand); aim[name] = [e[1:] for e in k.take()]
    p.grab(7); m.call(0x43CB10, k.g, eax=p.hand); aim["hammer"] = [e[1:] for e in k.take()]
    ring = [("COBCANNON_TARGET", -11, 7)]
    return f"(kind, x, y) {out}, height of the type {height}; aiming {aim}", all(out["plant", q, h] == (q, -10, height["plant", q] - 25 + (30 if q in (11, 35) else 0)) for q in (0, 1, 11, 35, 48) for h in (1, 2)) and out["puzzle", 60, 1] == (60, -65, -95) == out["puzzle", 60, 2] and aim == {"lawn": ring, "y 80": ring, "y 79": [], "packet": [], "hammer": [("animation",)]}
@claim("playing.md What the hand looks like, preview", "a clear copy (alpha 100) stands on the square where the plant would go, only where it may stand; mode 27 shows one in every free row, 85 apart (here in pots, so 5 higher); in play only and with the pointer in the window", 3)
def hand_preview():
    out = {}
    def go(name, level=9, mode=0, held=1, kind=0, spot=(3, 2), there=(), state=3, inside=1):
        p = real(Play, level, mode, state=state); m = p.m; k = Ink(p); plant_images(k); mode == 27 and [m.add_plant(3, r, 33) for r in range(5)]; [m.add_plant(*t) for t in there]; p.grab(held, kind); m.put(p.mouse + 0x108, *at(*spot)); p.flag(p.mouse + 0x104, inside); h = m.u32(p.b + 0x154); m.call(0x43D060, edi=h); shown = byte(m, h + 0x18); k.take()
        if shown: m.call(0x43D170, k.g, ebx=h)
        out[name] = (m.i32(h + 8), m.i32(h + 0xC)) if shown else None, k.take()
    go("free"); go("taken", there=((3, 2, 0),)); go("nothing in hand", held=0, kind=-1); go("shovel", held=6, kind=-1); go("above the lawn", spot=(3, -1)); go("left of it", spot=(-1, 2)); go("right of it", spot=(10, 2)); go("before play", state=2); go("outside", inside=0); go("mode 27", mode=27, level=1, there=((3, 0, 0),)); go("a zombie", mode=61, kind=60, spot=(7, 2)); go("mode 27, last row", mode=27, level=1, spot=(3, 4), there=((3, 1, 0), (3, 2, 0)))
    clear = (255, 255, 255, 100); drawn = {n: [(e[1], e[2], e[3], e[4] == clear) for e in v[1]] for n, v in out.items()}
    return f"(place, copies as (kind, x, y beside it, clear)): { {n: (out[n][0], drawn[n]) for n in out} }", [n for n, v in out.items() if v[0]] == ["free", "right of it", "mode 27", "a zombie", "mode 27, last row"] and out["free"][0] == (280, 280) and drawn["free"] == [(0, 0, 0, True)] and out["right of it"][0][0] == 680 and [e[2] + 5 for e in drawn["mode 27"]] == [0, -85, 85, 170] and [e[2] + 5 for e in drawn["mode 27, last row"]] == [0, -340, -85] and drawn["a zombie"][0][3] and out["a zombie"][0][0] == 600
@claim("playing.md What the hand looks like, preview", "with a garden plant or the loaded wheelbarrow the plant itself is the copy, with its pot only in the greenhouse; an empty wheelbarrow shows none", 3)
def hand_garden_preview():
    out = {}
    for name, held, load, spot, target in (("glove", 3, 1, 7, (4, 1)), ("glove, taken", 3, 1, 7, (2, 1)), ("wheelbarrow", 16, 1, 7, (4, 1)), ("wheelbarrow, empty", 16, 0, 7, (4, 1)), ("wheelbarrow in hand 5", 5, 1, 7, (4, 1)), ("wheelbarrow, mushrooms", 16, 1, 6, (4, 0)), ("wheelbarrow, aquarium", 16, 1, 8, (4, 0))):
        p = real(Garden, [(0, 0, 1, 1, 3), (3, 0, 2, 1, 3)] + [(16, 2, 0, 0, 1)] * load, place={7: 0, 6: 1, 8: 3}[spot]); m = p.m; k = Ink(p); pots(k); m.put(p.b + 0x5564, spot); p.grab(held, 16 if held != 3 else 0); m.put(p.hand + 0x38, m.u32(m.plants()[1] + 0x148) if held == 3 else 0); g = {7: 0x725120, 6: 0x725320, 8: 0x7253A0}[spot]
        col, row = target; r = next(g + 16 * i for i in range(32) if (m.i32(g + 16 * i + 8), m.i32(g + 16 * i + 12)) == target); m.put(p.mouse + 0x108, m.i32(r) + 40, m.i32(r + 4) + 40); p.flag(p.mouse + 0x104); h = m.u32(p.b + 0x154); m.call(0x43D060, edi=h); shown = byte(m, h + 0x18); shown and m.call(0x43D170, k.g, ebx=h); out[name] = [e[1:6] + (e[6] == (255, 255, 255, 100),) for e in k.take()] if shown else None
    return f"(plant of the player, x, y, size, pot, clear) or none: {out}", out == {"glove": [(0, 0, 0, 1, 1, True)], "glove, taken": None, "wheelbarrow": [(2, 0, 0, 1, 1, True)], "wheelbarrow, empty": None, "wheelbarrow in hand 5": [(2, 0, 0, 1, 1, True)], "wheelbarrow, mushrooms": [(2, 0, 0, 1, 0, True)], "wheelbarrow, aquarium": [(2, 0, 0, 1, 0, True)]}

# What lights up under the pointer
@claim("playing.md Plants that light up", "the golden can lights every plant in its reach, thirsty or not, any other tool one; in the garden the pot too; a type 11 only in the garden; the loaded wheelbarrow none", 2)
def lit():
    out = {}
    def garden(name, held, gold, plants, who=0):
        p = Garden(plants); m = p.m; owned(m, gold=gold); p.grab(held); z = next(q for q in m.plants() if m.i32(q + 0x13C) == who); m.put(p.mouse + 0x108, m.i32(z + 8) + 40, m.i32(z + 0xC) + 40); m.call(0x411FA0, eax=p.b); out[name] = sorted((m.i32(q + 0x24), m.i32(q + 0x28), m.i32(q + 0x1C)) for q in m.plants() if byte(m, q + 0x145))
    near = [(0, 0, 2, 1, 1), (1, 0, 3, 1, 1), (3, 0, 6, 1, 1)]
    garden("can", 9, 0, near); garden("golden can", 9, 1, near); garden("food", 10, 1, near); garden("type 11", 10, 0, [(11, 0, 2, 1, 1)]); garden("loaded barrow", 16, 0, near + [(5, 2, 0, 0, 1)]); garden("empty barrow", 16, 0, near); garden("empty hand", 0, 0, near)
    for name, level, kind, held in (("lawn, shovel", 9, 0, 6), ("lawn, type 11", 9, 11, 6), ("lawn, empty hand", 9, 0, 0)): p = Play(level); m = p.m; m.add_plant(3, 2, kind); p.grab(held); m.put(p.mouse + 0x108, *at(3, 2)); m.call(0x411FA0, eax=p.b); out[name] = [m.i32(q + 0x24) for q in m.plants() if byte(m, q + 0x145)]
    return f"(type, column, row) of those lit; 33 is the pot: {out}", [[e[0] if isinstance(e, tuple) else e for e in v] for v in out.values()] == [[0, 33], [0, 1, 33, 33], [0, 33], [11, 33], [], [0, 33], [], [0], [], []]
# Tools of the garden and what stands on the lawn
def white(k): k.on("Text_DrawCentred", lambda x: (words(x, x.edx),))
@claim("garden_life.md The row of tools, drawn", "a frame each with its picture, the number left under food, spray, chocolate and tree food; none left: darker (96 for food, 128 for spray and chocolate); the one in hand leaves its frame empty; the sign and the arrow as owned", 3)
def bar():
    out = {}
    def go(name, held=0, rounds=0, lesson=-1, clock=0, hide=None, no_arrow=0, plants=((0, 0, 1, 1, 1),), **own):
        p = real(Garden, list(plants)); m = p.m; k = Ink(p); k.images(); white(k); pots(k); owned(m, **own); m.put(m.user + 0x58, rounds); p.grab(held); m.put(p.b + 0x559C, lesson); m.put(p.b + 0x5580, clock); p.flag(m.u32(p.b + 0x160) + 0x105, no_arrow)
        if hide is not None: m.put(p.ch + 0x54, 8, hide)
        m.call(0x41BBB0, p.b, k.g); out[name] = [e[1:] for e in k.take()]
    every = dict(gold=1, food=1003, spray=1001, music=1, glove=1, barrow=1, chocolate=1002, mushrooms=1); none = {**every, "food": 1000, "spray": 1000, "chocolate": 1000}
    go("new"); go("all", rounds=1, **every); go("none left", rounds=1, **none); [go(f"held {h}", h, 1, **every) for h in (9, 10, 14, 3, 5, 15)]; go("hidden arrow", no_arrow=1, **every)
    for left in (0, 25, 50): go(f"idle, {left}", hide=left)
    go("lesson 26", lesson=26, clock=0, food=1005); go("lesson 26, later", lesson=26, clock=37, food=1005)
    pic = {n: [(e[0], *e[1:3]) for e in v if e[0] != "SHOVELBANK" and len(e) > 1] for n, v in out.items()}; frames = {n: [e[1:3] for e in v if e[0] == "SHOVELBANK"] for n, v in out.items()}; tint = {n: {e[0]: e[3][:3] for e in v if len(e) == 4 and e[3]} for n, v in out.items()}; left = {n: [e[0] for e in v if len(e) == 1] for n, v in out.items()}
    ok = pic["all"] == [("WATERINGCANGOLD", -2, -6), ("FERTILIZER", 64, -7), ("BUG_SPRAY", 140, -1), ("PHONOGRAPH", 212, 2), ("CHOCOLATE", 286, 4), ("ZEN_GARDENGLOVE", 344, -4), ("ZEN_MONEYSIGN", 415, -4), ("ZEN_WHEELBARROW", 483, -3), ("ZEN_NEXTGARDEN", 566, 0)] and frames["all"] == [(70 * i, 0) for i in range(8)] and left["all"] == ["x3", "x1", "x2"] and left["none left"] == ["x0"] * 3 and tint["none left"] == {"FERTILIZER": (96,) * 3, "BUG_SPRAY": (128,) * 3, "CHOCOLATE": (128,) * 3} and not tint["all"]
    gone = {h: [e[0] for e in pic["all"] if e[0] not in [q[0] for q in pic[f"held {h}"]]] for h in (9, 10, 14, 3, 5, 15)}
    ok = ok and gone == {9: ["WATERINGCANGOLD"], 10: ["FERTILIZER"], 14: ["ZEN_GARDENGLOVE"], 3: ["ZEN_GARDENGLOVE"], 5: ["ZEN_GARDENGLOVE"], 15: ["ZEN_MONEYSIGN"]} and [frames[f"idle, {n}"][0][1] for n in (50, 25, 0)] == [0, -36, -72] and "ZEN_NEXTGARDEN" not in [e[0] for e in pic["hidden arrow"]] and pic["new"] == [("WATERINGCAN", 28, -6)] and tint["lesson 26"] != tint["lesson 26, later"]
    return f"with everything {pic['all']}, numbers {left['all']}; none left {tint['none left']}, {left['none left']}; at the start {pic['new']}; what is missing with it in hand {gone}; frames idle, updates left 50, 25, 0 at y {[frames[f'idle, {n}'][0][1] for n in (50, 25, 0)]}; food in lesson 26 at two moments {tint['lesson 26']}, {tint['lesson 26, later']}", ok
@claim("garden_life.md The row of tools, drawn", "the wheelbarrow in the row shows its plant, 0.6 at age 1, 0.5 at age 2, else 0.4; not while that plant is in hand; loaded it stands 7 lower than empty except while the row slides away", 2)
def bar_barrow():
    out = {}
    for name, age, held, slide in (("empty", None, 0, 0), ("age 0", 0, 0, 0), ("age 1", 1, 0, 0), ("age 2", 2, 0, 0), ("age 3", 3, 0, 0), ("in hand", 3, 5, 0), ("held 16", 3, 16, 0), ("sliding", 3, 0, 1)):
        p = real(Garden, [] if age is None else [(0, 2, 0, 0, age)]); m = p.m; k = Ink(p); k.images(); pots(k); owned(m, barrow=1); p.grab(held, 0); slide and m.put(p.ch + 0x54, 8, 50); m.call(0x41BBB0, p.b, k.g); out[name] = [e[1:4] if e[0] == "DrawImage" else e[2:5] for e in k.take() if e[1] in (0, "ZEN_WHEELBARROW")]
    return f"(picture or plant's x, y, size): {out}", out == {"empty": [("ZEN_WHEELBARROW", 93, -3)], "in hand": [("ZEN_WHEELBARROW", 93, -3)], "held 16": [], "age 0": [("ZEN_WHEELBARROW", 93, 4), (134, 12, .4)], "age 1": [("ZEN_WHEELBARROW", 93, 4), (123, -8, .6)], "age 2": [("ZEN_WHEELBARROW", 93, 4), (128, 2, .5)], "age 3": [("ZEN_WHEELBARROW", 93, 4), (134, 12, .4)], "sliding": [("ZEN_WHEELBARROW", 93, -3), (134, 12, .4)]}
@claim("garden_life.md The row of tools, drawn, tree", "its food in the row is dark with none left and also while one is being given; the arrow back stands at 566", 2)
def bar_tree():
    out = {}
    for name, left, busy in (("five", 1005, 0), ("none", 1000, 0), ("not bought yet", 0, 0), ("being fed", 1005, 1)):
        p = real(Play, 9); m = p.m; m.put(m.app + 0x918, 50); k = Ink(p); k.images(); white(k); owned(m, treefood=left); p.flag(m.u32(p.b + 0x160) + 0x105, 0) if m.u32(p.b + 0x160) else m.put(p.b + 0x160, m.alloc(0x140)); m.replace(ADDRESS["TreeOfWisdom_CanFeed"], lambda x: x.ret(1 - busy)); m.call(0x41BBB0, p.b, k.g); out[name] = [e[1:] for e in k.take()]
    dark = (96, 96, 96, 255); return f"{out}", {n: (v[1][3], v[2][0]) for n, v in out.items()} == {"five": (None, "x5"), "none": (dark, "x0"), "not bought yet": (dark, "x0"), "being fed": (dark, "x5")} and all(v[1][0] == "TREEFOOD" and v[3][:2] == ("ZEN_NEXTGARDEN", 566) for v in out.values())
@claim("garden_life.md Places, look of a pot", "sizes 0.5, 0.75, 1 by age, the sprout full size; turned round when it faces left; pots of water plants have a picture of their own; colours: sprout 15 (not a marigold), in the aquarium 17 for 19 and 24, 18 for 9, else its own", 2)
def pot():
    p = real(Garden, [(0, 0, 1, 1, 3)]); m = p.m; k = Ink(p); q = m.alloc(0x58); out = {}
    k.on("PlantImage_Draw", lambda x: (x.i32(x.esp + 8), round(x.f32(x.arg(0) + 0x10), 3), round(x.f32(x.arg(0) + 0x14), 3), x.ecx - (x.ecx >> 31 << 32), f_(x, 2), f_(x, 3)))
    def go(name, kind, age, where=0, colour=0, turned=0, with_pot=1, size=1.0): m.put(q, kind, where, 1, 1, turned); m.put(q + 0x20, colour, age); m.call(0x52B920, m.garden, k.g, 100.0, 200.0, q, size, with_pot); out[name] = [e[1:5] for e in k.take()]
    [go(f"age {a}", 0, a) for a in range(4)]; go("marigold sprout", 38, 0, colour=5); go("marigold", 38, 3, colour=5); go("turned", 0, 3, turned=1); go("turned, age 1", 0, 1, turned=1); [go(f"type {t}", t, 3) for t in (16, 19, 24, 43, 9)]; [go(f"type {t}, aquarium", t, 3, 3, with_pot=0) for t in (16, 19, 24)]; go("no pot", 0, 3, with_pot=0); go("0.7", 0, 3, size=.7)
    plant = {n: v[-1] for n, v in out.items()}; pots_ = {n: v[0][0:2] + v[0][3:] for n, v in out.items() if len(v) == 2}
    return f"plant (type, across, down, colour): {plant}; pots (type, size, picture): { {n: pots_[n] for n in ('age 0', 'age 3', 'type 16', 'type 19', 'type 24', 'type 43', '0.7')} }", [plant[f"age {a}"][:3] for a in range(4)] == [(51, 1, 1), (0, .5, .5), (0, .75, .75), (0, 1, 1)] and plant["age 0"][3] == 15 and plant["marigold sprout"] == (51, 1, 1, 0) and plant["marigold"][3] == 5 and plant["turned"][1:3] == (-1, 1) and plant["turned, age 1"][1:3] == (-.5, .5) and [plant[f"type {t}"][3] for t in (19, 24, 9)] == [0, 0, 18] and [plant[f"type {t}, aquarium"][3] for t in (16, 19, 24)] == [0, 17, 17] and [pots_[f"type {t}"][2] for t in (16, 19, 24, 43)] == [14] * 4 and pots_["age 0"] == (33, 1, 13) and len(out["no pot"]) == 1 and abs(plant["0.7"][1] - .7) < .001
@claim("objects_life.md Mowers, look", "ordinary ones stand still as one picture, moving ones, flat ones and those for water in the dive are animations; a shadow for all but the last two, another picture by night, 1.2 times as high on the roof; the water one is cut off while it goes down or up; the typed word puts another picture for the ordinary one", 2)
def mower():
    out = {}
    def go(name, level=9, kind=0, state=1, dive=0, trick=0, seen=1, low=0.0):
        p = real(Play, level); m = p.m; k = Ink(p); w = m.alloc(0x48); m.put(w, m.app, p.b); floats(m, w + 8, 100.0, 300.0); m.put(w + 0x2C, state); m.put(w + 0x34, kind); floats(m, w + 0x38, low); m.put(w + 0x3C, dive); p.flag(w + 0x31, seen); p.flag(p.b + 0x577A, trick)
        k.on("Image_DrawCellScaledCentre", lambda x: (k.name(x.arg(0)), f_(x, 1), f_(x, 2), f_(x, 5))); k.on("AlmanacCard_DrawMowerCached", lambda x: ("picture", x.eax)); k.on("Reanim_DrawAll", lambda x: ("animation",)); k.on("Graphics_SetClipRect", lambda x: ("cut", x.i32(x.esp + 16)))
        m.call(0x45EC90, ecx=k.g, edx=w); out[name] = [e[1:] for e in k.take()]
    go("day"); go("night", 13); go("hidden", seen=0); go("moving", state=2); go("flat", state=3); go("typed word", trick=1); go("typed word, moving", state=2, trick=1); go("water, typed word", 22, 1, trick=1); go("water", 22, 1); [go(f"water, dive {d}", 22, 1, 2, d, low=20.0) for d in (1, 2, 3)]; go("roof", 42, 2); go("roof, moving", 42, 2, 2); go("roof, night", 50, 2)
    s = lambda n, x, y, high=1: (("PLANTSHADOW", "PLANTSHADOW2")[n], x, y, high); an = ("animation",)
    want = {"day": [s(0, 93, 347), ("picture", 0)], "night": [s(1, 93, 347), ("picture", 0)], "hidden": [], "moving": [s(0, 93, 347), an], "flat": [an], "typed word": [s(0, 93, 347), ("picture", 3)], "typed word, moving": [s(0, 93, 347), an], "water, typed word": [s(0, 76, 339), ("picture", 1)], "water": [s(0, 76, 339), ("picture", 1)], "water, dive 1": [("cut", 152), an], "water, dive 2": [an], "water, dive 3": [("cut", 152), an], "roof": [s(0, 84, 311, 1.2), ("picture", 2)], "roof, moving": [s(0, 84, 347, 1.2), an], "roof, night": [s(1, 84, 311, 1.2), ("picture", 2)]}
    return f"(shadow, x, y, height) or what is drawn, a mower at 100, 300: {out}", out == want
@claim("objects_life.md Fixed items, crater", "pictures by ground: day, night, water by day and by night, roof, there another from column 5 on; half filled it shows the second cell; on water it goes 2 up and down in 200 updates", 2)
def crater():
    out = {}; moves = {}
    for name, level, col, water in (("day", 9, 3, 0), ("night", 13, 3, 0), ("pool", 22, 3, 1), ("pool at night", 32, 3, 1), ("roof", 42, 3, 0), ("roof, column 5", 42, 5, 0), ("last level", 50, 3, 0)):
        p = real(Play, level); m = p.m; k = Ink(p); k.on("Image_DrawCellPlain", lambda x: (k.name(x.esi), f_(x, 1), f_(x, 2), x.i32(x.esp + 16))); c = grid(p, 2, col, 2); s = []
        for left in (18000, 9000, 8999, 25, 24, 0): m.put(c + 0x18, left); m.call(0x452450, c, k.g); e = k.take()[0]; s.append((e[1], e[4]))
        out[name] = s; m.put(c + 0x18, 18000); moves[name] = []
        for t in (0, 50, 100, 150): m.put(p.b + 0x5580, t); m.call(0x452450, c, k.g); moves[name].append(k.take()[0][3])
    return f"(picture, cell) at 18,000, 9,000, 8,999, 25, 24, 0 left: {out}; y over 200 updates {moves}", {n: [v[0][0], v[2]] for n, v in out.items()} == {"day": ["CRATER", ("CRATER_FADING", 0)], "night": ["CRATER", ("CRATER_FADING", 1)], "pool": ["CRATER_WATER_DAY", ("CRATER_WATER_DAY", 1)], "pool at night": ["CRATER_WATER_NIGHT", ("CRATER_WATER_NIGHT", 1)], "roof": ["CRATER_ROOF_LEFT", ("CRATER_ROOF_LEFT", 1)], "roof, column 5": ["CRATER_ROOF_CENTER", ("CRATER_ROOF_CENTER", 1)], "last level": ["CRATER_ROOF_LEFT", ("CRATER_ROOF_LEFT", 1)]} and all(v[1][0] == v[0][0] and v[1][1] == v[0][1] for v in out.values()) and all((len(set(v)) > 1) == ("pool" in n) for n, v in moves.items()) and {round(abs(y - 290), 2) for y in moves["pool"]} == {1.41}
# Things lying about, shots, plants as pictures
@claim("objects_life.md Coins, what is drawn", "each type's picture, its place beside the thing and size; the glow behind 3, 17, 23, 24 and a taken 19; sun and diamond are only their animation; presents open when taken; 17 and 19 then show the plant at 0.7", 3)
def coin():
    p = real(Play, 9); m = p.m; k = Ink(p); out = {}; m.begin()
    k.on("Image_DrawCellScaledCentre", lambda x: (k.name(x.arg(0)), f_(x, 1) - 300, f_(x, 2) - 300, x.edi if x.arg(3) > 9 else x.i32(x.esp + 16), f_(x, 4))); k.on("Attachment_DrawAll", lambda x: ("animation",)); k.on("Image_DrawScaledCentre", lambda x: ("shine", f_(x, 0) - 300, f_(x, 1) - 300)); k.on("SeedPacket_Draw", lambda x: ("packet", f_(x, 1) - 300, f_(x, 2) - 300)); k.on("ZenGarden_DrawPottedPlant", lambda x: ("plant", f_(x, 2) - 300, f_(x, 3) - 300, f_(x, 5)))
    for kind in range(1, 28):
        c = m.call(0x40FF90, 300, 300, kind, 3, ecx=p.b) & 0xFFFFFFFF; row = []; k.images(); k.take()
        for taken in (0, 1): p.flag(c + 0x50, taken); m.call(0x435560, k.g, ebx=c); row.append([(e[1], *e[2:]) if e[0] != "DrawImage" else ("glow", e[2] - 300, e[3] - 300) for e in k.take() if not (e[0] == "DrawImage" and e[1] != "AWARDPICKUPGLOW")])
        out[kind] = row[0] if row[0] == row[1] else row
    glow = {n: next((e[1:] for e in (v[1] if n == 19 else v if isinstance(v[0], tuple) else v[0]) if e[0] == "glow"), None) for n, v in out.items()}
    one = {8: ("TROPHY_HI_RES", .5), 9: ("SHOVEL_HI_RES", .5), 10: ("ALMANAC", 1), 11: ("CARKEYS", 1), 12: ("SCARY_POT", 1), 13: ("WATERINGCAN", 1), 14: ("TACO", 1), 15: ("ZOMBIE_NOTE_SMALL", 1), 18: ("MONEYBAG_HI_RES", .5), 20: ("MONEYBAG_HI_RES", .5), 21: ("SUNFLOWER_TROPHY", .6), 22: ("SUNFLOWER_TROPHY", .6)}
    ok = all([e[0] for e in out[n][:2]] == ["animation", "shine"] for n in (1, 2)) and {n: v for n, v in glow.items() if v} == {3: (-71, -81), 17: (-50, -64), 19: (-50, -64), 23: (-56, -50), 24: (-56, -50)} and all(out[n] == [("animation",)] for n in (4, 5, 6)) and all((out[n][0][0], out[n][0][4]) == v for n, v in one.items()) and all([e[-1][0] for e in out[n]] == ["PRESENT", "PRESENTOPEN"] for n in (25, 26, 27)) and all(out[n][0][-1][0] == "PRESENT" and out[n][1][-1] == ("plant", 10, -20, .7) for n in (17, 19))
    return f"beside the thing's own place, before and after it is taken: {out}", ok
@claim("objects_life.md Shots, look", "a picture for each kind, 6 is only an animation; straight ones going left are mirrored, but not once they are turned; sizes 9 1.1, 10 0.95, 11 0.9, 12 0.8; 4 grows from 0.3 to 1 in 30 updates", 2)
def shot():
    p = real(Play, 9); m = p.m; k = Ink(p); s = m.alloc(0x100); out = {}
    k.on("Graphics_DrawImageMirrorStretched", lambda x: (k.name(x.arg(0)), "mirrored" if x.arg(3) & 255 else "plain")); mat = []; f = ADDRESS["Matrix_FromScaleAngle"]
    m.replace(f, lambda x: (mat.append(tuple(round(v, 2) for v in (x.f32(x.esp + 4 + 4 * i) for i in range(5)))), x.ret(0, pops(f)))); k.on("Image_DrawTransformed", lambda x: (k.name(x.eax), "size", mat[-1][3]))
    def go(kind, way=0, turn=0.0, age=0): m.put(s, m.app, p.b, 300, 300); floats(m, s + 0x30, 300.0, 300.0, -40.0); m.put(s + 0x58, way, kind, age); floats(m, s + 0x68, turn); m.call(0x476570, k.g, ecx=s); return [e[1:] for e in k.take()]
    for kind in range(14): out[kind] = go(kind)
    left = {n: go(n, 4) for n in (0, 7, 9)}; turned = {n: go(n, 4, 1.0) for n in (0, 9)}; puff = {a: (go(4, 0, 0.0, a)[0] + (1.0,))[2] for a in (0, 15, 30, 90)}
    return f"{out}; going left {left}, turned as well {turned}; kind 4 by age {puff}", out[6] == [] and [out[n][0][2] for n in (9, 10, 11, 12)] == [1.1, .95, .9, .8] and [v[0][1] for v in left.values()] == ["mirrored", "mirrored", "size"] and turned[0] == [("PROJECTILEPEA", "size", 1.0)] and puff == {0: .3, 15: .65, 30: 1.0, 90: 1.0} and out[13] == out[0] and [out[n][0][1] for n in (0, 1, 2, 3, 5, 7, 8)] == ["plain"] * 7
@claim("objects_life.md A plant as a picture (0x46c4d0)", "48 looks like what it copies in another colour (16 for 4, 12, 16, 17 and 36, else 1), 19 in colour 17 where none is given; in mode 39 types 1, 3 and 38 are 1.5 times as large, 20 left and 40 higher; 52 turned round; 50 a nut at 1.4; zombie packets show the zombie, 72 at 0.8", 2)
def plant_picture():
    out = {}
    for mode in (0, 39):
        p = real(Play, 9, mode); m = p.m; k = Ink(p); g = k.g; size = lambda x, a: (round(x.f32(a + 0x10), 2), round(x.f32(a + 0x14), 2)); k.on("AlmanacCard_FindCached", lambda x: ("plant", x.arg(3) if x.arg(3) < 99 else x.arg(0), f_(x, 1), f_(x, 2), *size(x, x.arg(0)), x.edx)); k.on("AlmanacCard_DrawZombieCached", lambda x: ("zombie", x.eax, f_(x, 0), f_(x, 1), *size(x, x.ecx))); k.on("Image_DrawScaled", lambda x: (k.name(x.edi), f_(x, 0), f_(x, 1), f_(x, 2)))
        for kind, copy, colour in ((0, -1, 0), (1, -1, 0), (3, -1, 0), (38, -1, 5), (19, -1, 0), (19, -1, 3), (48, 0, 0), (48, 3, 0), (48, 4, 0), (48, 12, 0), (48, 16, 0), (48, 17, 0), (48, 36, 0), (48, -1, 0), (50, -1, 0), (52, -1, 0), (60, -1, 0), (72, -1, 0)): m.call(0x46C4D0, k.g, kind, 100.0, 200.0, ecx=colour, edx=copy & 0xFFFFFFFF); out[mode, kind, copy, colour] = k.take()[0][1:]
    a, b = [{n[1:]: v for n, v in out.items() if n[0] == q} for q in (0, 39)]
    return f"(mode, type, copied, colour given): (what, which, x, y, across, down, colour) {out}", [a[48, c, 0][1::5] for c in (0, 3, 4, 12, 16, 17, 36)] == [(c, 16 if c in (4, 12, 16, 17, 36) else 1) for c in (0, 3, 4, 12, 16, 17, 36)] and a[19, -1, 0][6] == 17 and a[19, -1, 3][6] == 3 and a[52, -1, 0][2:5] == (180, 200, -1) and a[50, -1, 0] == ("REANIM_WALLNUT_BODY", 47, 144, 1.4) and a[72, -1, 0][2:6] == (120, 240, .8, .8) and a[60, -1, 0][0] == "zombie" and [n for n in a if a[n] != b[n]] == [(1, -1, 0), (3, -1, 0), (38, -1, 5), (48, 3, 0)] and b[1, -1, 0][2:6] == (80, 160, 1.5, 1.5)
@claim("board_life.md Round the lawn, test frames", "view 4: each plant green, its reach red where that is less than 800 wide, and pink that of its second weapon, which differs for 28 alone; zombies green with a red bite, not those dying; mowers red, 50 x 80; of the shots only kind 11; the other views none", 2)
def frames():
    p = real(Play, 9); m = p.m; k = Ink(p); out = {}; m.begin(); z = [m.add_zombie(0, r) for r in (0, 1)]; m.put(z[1] + 0x28, 2); green, red, pink = (0, 255, 0), (255, 0, 0), (255, 0, 128)
    k.on("Graphics_DrawRectOf", lambda x: (k.colour[:3], tuple(x.i32(x.arg(0) + 4 * i) for i in range(4))))
    def go(view=4): m.put(p.b + 0x5610, view); m.call(0x41D330, p.b, k.g); return [e[1:] for e in k.take()]
    base = go(); none = [len(go(v)) for v in range(4)]; q = m.add_plant(3, 2, 0); odd = {}; reach = {}
    for t in range(53):
        m.put(q + 0x24, t); new = [e for e in go() if e not in base]; r, own = [[b for c, b in new if c == w] for w in (red, pink)]; reach[t] = r[0][2] if r else None
        if r != own or [c for c, b in new].count(green) != 1: odd[t] = r, own
    now = go(); shots = {}
    for kind in (0, 11): m.call(0x410BA0, 200, 200, 400000, 2, kind, eax=p.b); shots[kind] = len(go()) - len(now)
    return f"views 0 to 3: {none}; without plants {base}; width of the reach by type, none from 800 on {reach}; types where the two reaches differ (red, pink): {odd}; more frames with a shot of the kind {shots}", none == [0] * 4 and odd == {28: ([], [(0, 280, 296, 80)])} and [c for c, b in base].count(green) == 1 and [b[2:] for c, b in base if c == red].count((50, 80)) == 5 and shots == {0: 0, 11: 1} and all(reach[t] is None or reach[t] < 800 for t in reach)
# Clicks and what follows them
@claim("garden_life.md The row of tools, drawn, clicks", "every click sends the slide-away clock back to 3,000 and brings the row back; the right button taps the glass of the aquarium, with an empty hand on nothing; the left button never; the glove on the wheelbarrow does nothing in mode 50", 2)
def garden_click():
    out = {}
    def go(name, code=0, held=0, x=300, y=300, n=1, where=0, mode=43, idle=8, plants=((0, 2, 0, 0, 3),)):
        p = real(Garden, list(plants)); m = p.m; owned(m, barrow=1); m.put(m.app + 0x918, mode); m.put(m.app + 0x970, -1); m.put(m.garden + 8, where); p.grab(held); m.put(p.ch + 0x54, idle, 7); o = m.alloc(8); m.put(o + 4, code); m.sounds.clear()
        r = m.call(0x5302A0, m.garden, x, y, n, ecx=o, seconds=20) & 255; out[name] = r, m.i32(p.hand + 0x30), m.i32(p.ch + 0x54), m.i32(p.ch + 0x58), len(m.sounds)
    go("lawn"); go("row in place", idle=0); go("glass, right button", where=3, n=-1); go("glass, left button", where=3); go("other garden, right button", n=-1); go("glass, can in hand", where=3, n=-1, held=9); go("glass, on something", code=3, where=3, n=-1)
    p = real(Garden, []); m = p.m; m.put(m.garden + 8, 3); m.put(p.b + 0x5564, 8); m.put(m.app + 0x970, -1)
    for n in (1, -1): p.click(700, 580, n); out[f"whole click on the board, {n}"] = 0, 0, 0, 3000, len(m.sounds)
    go("glove on the loaded barrow", held=14, x=135, y=30); go("the same in mode 50", held=14, x=135, y=30, mode=50)
    return f"(taken, in hand after, state, clock, sounds): {out}", all(v[3] == 3000 and v[2] == 0 for v in out.values()) and [n for n, v in out.items() if v[4]] == ["glass, right button", "whole click on the board, -1"] and [n for n, v in out.items() if v[1] == 5] == ["glove on the loaded barrow"]
@claim("playing.md Clicks, planting", "sounds and earth: 7 with earth 0x15, in water 0x34 with 0x16, 35 the sound alone, greenhouse 0x5c alone, aquarium 0x34 alone, mushroom garden as on the lawn; 16 lies 15 lower, 33 30 lower", 2)
def effects():
    out = {}
    def go(name, level=9, kind=0, row=2, scene_=None, mode=0):
        p = Play(level, mode); m = p.m; q = m.alloc(0x200) if kind is not None else 0; q and m.put(q + 0x24, kind); scene_ and m.put(p.b + 0x5564, scene_); p.flag(m.app + 0x9E5, 0); log = []
        for f in ("Sound_Play", "Effects_AddParticles"): m.replace(ADDRESS[f], lambda x, f=f: (log.append(("sound", x.eax) if f == "Sound_Play" else (x.arg(3), x.f32(x.esp + 4), x.f32(x.esp + 8))), x.ret(0, pops(ADDRESS[f]))))
        m.call(0x4102E0, q, eax=row, ecx=3, edx=p.b); out[name] = log
    go("lawn"); go("nothing given", kind=None); go("water", 22, 16); go("type 33", kind=33); go("type 35", kind=35); go("greenhouse", scene_=7); go("mushroom garden", scene_=6); go("aquarium", scene_=8)
    return f"(sound) and (particles, x, y) in column 3, row 2: {out}", out == {"lawn": [("sound", 7), (0x15, 321, 354)], "nothing given": [("sound", 7), (0x15, 321, 354)], "water": [("sound", 0x34), (0x16, 321, 80 + 85 * 2 + 74 + 15)], "type 33": [("sound", 7), (0x15, 321, 384)], "type 35": [("sound", 7)], "greenhouse": [("sound", 0x5C)], "mushroom garden": [("sound", 7), (0x15, 321, 354)], "aquarium": [("sound", 0x34)]}
@claim("playing.md The hand, put back", "putting back takes the advice 5 to 11, 23 to 26 and 28 off the screen, no other, and sets the lesson a step back", 1)
def put_back():
    gone = []; steps = {}; p = Play(9); m = p.m; f = ADDRESS["Board_ClearAdvice"]; hits = []; m.replace(f, lambda x: (hits.append(1), x.ret(0, pops(f)))); text = m.u32(p.b + 0x158)
    for n in range(45): hits.clear(); m.put(p.b + 0x5604, n); m.put(text + 0x88, 100); m.call(0x415840, edi=p.b); hits and gone.append(n)
    m.put(p.b + 0x5604, 5); m.put(text + 0x88, 0); hits.clear(); m.call(0x415840, edi=p.b); quiet = not hits
    for ready in (1, 0):
        for state in range(1, 18):
            p = Play(1); m = p.m; p.set(0, 0); p.set(1, 1); p.flag(p.packet(1) + 0x48, ready); m.put(p.b + 0x559C, state); m.call(0x415840, edi=p.b, seconds=20); new = m.i32(p.b + 0x559C)
            if new != state: steps[state, ready] = new
    return f"advice cleared {gone}, none if no text is up {quiet}; lesson (before, second packet ready): after {steps}", gone == [5, 6, 7, 8, 9, 10, 11, 23, 24, 25, 26, 28] and quiet and steps == {(2, 1): 1, (6, 1): 5, (7, 1): 5, (10, 1): 9, (11, 1): 9, (16, 1): 15, (2, 0): 1, (6, 0): 7, (10, 0): 11, (16, 0): 15}
@claim("tutorial.md The first level, sun", "the first sun clicked in the first level brings a text for 10,000 updates, once; later levels and later rounds none; the right button and a sun already taken do nothing", 1)
def sun_text():
    out = {}
    for name, level, again, n, taken, kept in (("first", 1, 0, 1, 0, 0), ("second", 1, 1, 1, 0, 0), ("level 2", 2, 0, 1, 0, 0), ("second round", 1, 0, 1, 0, 1), ("right button", 1, 0, -1, 0, 0), ("taken", 1, 0, 1, 1, 0)):
        p = Play(level); m = p.m; m.put(m.user + 0x58, kept); text = m.u32(p.b + 0x158); c = m.call(0x40FF90, 300, 300, 4, 0, ecx=p.b) & 0xFFFFFFFF; p.flag(p.b + 0x55C1, again); p.flag(c + 0x50, taken); m.put(text + 0x88, 0); m.call(0x436950, n, ecx=c, seconds=20); out[name] = byte(m, c + 0x50), m.i32(text + 0x88), byte(m, p.b + 0x55C1), m.i32(p.b + 0x5604)
    return f"(sun taken, time of the text, marked, advice) {out}", out["first"] == (1, 10000, 1, 1) and [out[n][:3] for n in ("second", "level 2", "second round", "right button", "taken")] == [(1, 0, 1), (1, 0, 0), (1, 0, 0), (0, 0, 0), (1, 0, 0)]
@claim("playing.md What is under the pointer, shovel", "its place moves with the packets: 456 up to 6, then 516, 532, 568, from 10 on 609; modes 18 and 49 always 600; 70 x 72", 1)
def shovel_place():
    out = {}
    for mode in (0, 18, 49):
        p = Play(9, mode); m = p.m; o = m.alloc(16)
        for n in range(1, 11): m.put(p.bank + 0x24, n); m.call(0x40E2D0, eax=o, edx=p.b); out[mode, n] = tuple(m.i32(o + 4 * i) for i in range(4))
    x = {k: v[0] for k, v in out.items()}; return f"x by mode and packets {x}, rest {set(v[1:] for v in out.values())}", [x[0, n] for n in range(1, 11)] == [456] * 6 + [516, 532, 568, 609] and {x[q, n] for q in (18, 49) for n in range(1, 11)} == {600} and set(v[1:] for v in out.values()) == {(0, 70, 72)}
@claim("playing.md Clicks, planting", "a garden plant that may not stand at the spot goes back to its place and the hand is empty", 1)
def garden_refused():
    out = {}
    for name, target in (("on the other plant", 1), ("beside all places", None)):
        p = real(Garden, [(0, 0, 1, 1, 3), (3, 0, 3, 2, 3)]); m = p.m; m.put(p.b + 0x5564, 6); m.put(m.app + 0x970, -1); own = {m.i32(q + 0x13C): q for q in m.plants() if m.i32(q + 0x13C) >= 0}; p.grab(3, 0); m.put(p.hand + 0x38, m.u32(own[0] + 0x148)); x, y = (m.i32(own[target] + 8) + 40, m.i32(own[target] + 12) + 40) if target else (790, 20)
        m.call(0x413250, p.b, x, y, ecx=1, seconds=20); out[name] = m.i32(p.hand + 0x30), [(m.i32(m.pots(i) + 8), m.i32(m.pots(i) + 12)) for i in (0, 1)]
    return f"(in hand, places of the two) {out}", set(map(str, out.values())) == {str((0, [(1, 1), (3, 2)]))}
@claim("playing.md Clicks, planting", "in the picture modes 22, 36 and 40 a wrong plant stays in hand and advice 10 comes, once; a wrong plant in the aquarium goes back with a message that has no number and comes every time; app 0x934 makes planting free, the packet waits all the same", 2)
def planting_rest():
    out = {}; ok = []
    for mode in (22, 36, 40):
        p = Play(9, mode); m = p.m; want = {(c, r): m.call(0x428560, ecx=p.ch, edx=c, eax=r) for r in range(5) for c in range(9)}; spot = next(k for k, v in want.items() if v > 0); held = 0
        wrong = next(t for t in (3, 1) if t != want[spot]); p.set(0, wrong); p.grab(1, wrong); m.put(p.hand + 0x24, 0);
        p.on(*spot); first = m.i32(p.b + 0x5604); held = m.i32(p.hand + 0x30); m.put(p.b + 0x5604, 77); p.on(*spot); again = m.i32(p.b + 0x5604); p.grab(1, want[spot]); p.on(*spot); out[mode] = first, held, again, p.there(), want[spot]; ok.append((first, held, again) == (10, 1, 77) and len(p.there()) == 1)
    p = real(Garden, [(16, 3, 1, 1, 3)], place=3); m = p.m; m.put(p.b + 0x5564, 8); text = m.u32(p.b + 0x158); own = next(q for q in m.plants() if m.i32(q + 0x13C) >= 0); tries = []; free_spot = next((m.i32(a) + 40, m.i32(a + 4) + 40) for a in range(0x7253A0, 0x7253A0 + 128, 16) if (m.i32(a + 8), m.i32(a + 12)) != (1, 1))
    for _ in range(2): p.grab(3, 0); m.put(p.hand + 0x38, m.u32(own + 0x148)); m.put(text + 0x88, 0); m.put(p.b + 0x5604, 77); m.call(0x413250, p.b, *free_spot, ecx=1, seconds=20); tries.append((m.i32(p.hand + 0x30), m.i32(text + 0x88), m.i32(p.b + 0x5604)))
    pay = {}
    for free in (0, 1): p = Play(9, sun=500); m = p.m; p.flag(m.app + 0x934, free); p.hold(0); p.on(3, 2); pay[free] = m.i32(p.b + 0x5578), byte(m, p.packet(0) + 0x49), len(p.there())
    return f"mode: (advice, in hand, advice the second time, type, column and row of the right one after planting, wanted type) {out}; wrong plant in the aquarium twice (in hand, time of the text, advice) {tries}; free or not (sun, packet waits, plants) {pay}", all(ok) and all(t[0] == 0 and t[1] > 0 and t[2] == -1 for t in tries) and pay == {0: (400, 1, 1), 1: (500, 1, 1)}
@claim("objects_life.md Fixed items, crater", "scenes 1, 3, 5, 6 and 8 have the night pictures on water, 1, 3, 6 and 8 on grass; the roof has the same by night", 1)
def crater_ground():
    out = {}
    for ground in range(9):
        p = real(Play, 9); m = p.m; k = Ink(p); k.on("Image_DrawCellPlain", lambda x: (k.name(x.esi), x.i32(x.esp + 16))); m.put(p.b + 0x5564, ground); got = []
        for water in (0, 1): c = grid(p, 2, 3, 2); m.put(p.b + 4 * (2 + 2 * (3 * 3 + 0x30)), 3 if water else 1); m.put(c + 0x18, 18000); m.call(0x452450, c, k.g); got.append(k.take()[0][1:])
        out[ground] = got
    return f"(on grass, on water) by scene {out}", all((v[0][1] == 1) == (n in (1, 3, 6, 8)) and (v[1][0] == "CRATER_WATER_NIGHT") == (n in (1, 3, 5, 6, 8)) and (v[0][0] == "CRATER_ROOF_LEFT") == (n in (4, 5)) for n, v in out.items())
def run(i):
    start = time.time()
    try: text, good = CLAIMS[i][3](); return i, text, "agrees" if good else "DIFFERS", time.time() - start
    except Exception as e: import traceback; return i, f"not run: {type(e).__name__} {str(e)[:260]} at line {[t.lineno for t in traceback.extract_tb(e.__traceback__) if 'ways_play' in t.filename]}", "?", time.time() - start
if __name__ == "__main__":
    wanted = [i for i, c in enumerate(CLAIMS) if not (names := [a for a in sys.argv[1:] if a != "--time"]) or any(a in c[3].__name__ for a in names)]
    with ProcessPoolExecutor(5) as pool: done = {r[0]: r for r in pool.map(run, sorted(wanted, key=lambda i: -CLAIMS[i][2]))}
    for i in wanted: note, text, _, f = CLAIMS[i]; _, got, verdict, took = done[i]; print(f"{note}: {text} | {got} | {verdict}" + (f" [{f.__name__} {took:.1f} s]" if "--time" in sys.argv else ""))
    print(f"{len(wanted)} claims, " + ", ".join(f"{sum(done[i][2] == v for i in wanted)} {w}" for v, w in (("agrees", "agree"), ("DIFFERS", "differ"), ("?", "not run"))))
