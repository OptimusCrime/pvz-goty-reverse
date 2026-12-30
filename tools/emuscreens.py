#!/usr/bin/env python3
"""For tools/emutest.py: what the drawing of the screens (src/pvzre/game/draw_screen_*.cpp) needs: screens made by hand and the states single functions ask for.

Everything hangs on tools/emudraw.py: its stand-ins that note what is drawn, its STATES for each function. Nothing here changes what is compared; a few more calls are noted.
"""
import emudraw
from emulate import REPLACED
from emudraw import ONLY, f32, state, text

flag = lambda x, v: v & 255
BLEND = {0x59EB60: (("ecx",), 1, 4, 0, {1: flag}, None)}  # smoothed or not: not in what the others note of the page
shape = lambda x, v: x.read(v + 0x24, 0x5C).hex()  # an animation on the stack: where it lies does not count
SHAPES = {0x47AEB0: (("ecx",), 2, 8, 1, {0: shape}, None), 0x47ADF0: (("edi", "esi"), 0, 0, 1, {0: shape}, None)}
CARD = BLEND | SHAPES | {0x4781F0: (("ecx", "ebx"), 0, 0, None, {}, lambda x: x.b.screens.pictures[5]), 0x477150: (("ecx",), 5, 20, 1, {}, None)}  # a new picture would be cleared dot by dot
ONLY[0x477150] = BLEND | SHAPES
for a in (0x4772D0, 0x477510, 0x477850): ONLY[a] = CARD
for a in (0x478050, 0x4780C0, 0x477F00): ONLY[a] = CARD

THINGS = REPLACED + 0x3800
ASKS = (0x492D60, 0x45ABB0, 0x44F020)  # functions that ask for an open dialog

def prepare(b):
    """Room for the screens, made once with the level."""
    m = b.m; b.screens = d = type("Screens", (), {})(); d.cards = m.alloc(0x188); d.cardList = [m.alloc(0x14) for _ in range(6)]; d.cardStore = m.alloc(0x14); d.pictures = [m.alloc(0x60) for _ in range(6)]; d.almanac = m.alloc(0x910)
    d.things = [m.alloc(0x180) for _ in range(8)]; d.pops = {}; d.results = {}; table = m.alloc(0x180)
    def called(i):  # a function of a made-up object, noted with its number and arguments
        def act(x): n = d.pops.get(i, 0); b.outside.append(f"thing {x.ecx:#x} does {i:#x} {[x.arg(k) & d.masks.get(i, 0xFFFFFFFF) for k in range(n)]}"); x.ret(d.results.get(i, lambda x: None)(x), 4 * n)
        return act
    d.masks = {}
    for i in range(0, 0x180, 4): m.put(table + i, THINGS + i); m.actions[THINGS + i] = called(i)
    for a in (*d.things, *d.pictures): m.put(a, table)
    for a in d.pictures: m.put(a + 0x24, 200, 160, 1, 1)
    d.keys = m.alloc(0x200); d.games = m.alloc(0x200); d.buttons = [m.alloc(0x120) for _ in range(76)]; d.colours = m.alloc(0x20); d.tip = m.alloc(0x80); d.menu = m.alloc(0x170); d.award = m.alloc(0xDC); d.parts = m.alloc(0x18 * 4); d.store = m.alloc(0x250); d.list = m.alloc(0xD0); d.titles = m.alloc(0x60); d.imitater = m.alloc(0x194); d.chooser = m.alloc(0xD58)
    dialog = m.u32(m.u32(m.app) + 0x124)
    for a in ASKS: ONLY[a] = ONLY.get(a, BLEND) | {dialog: ((), 1, 4, None, {}, lambda x: int(x.arg(0) == x.u32(b.drawing.flags + 0x3C)))}

def cards(s):
    d = s.b.screens; r = s.rng; m = s.m; s.give("pictures", d.cards); s.give("cards", d.cards); s.give("list", d.cards + 0xD4); s.set(d.cards, {0x184: s.app}); s.set(s.app, {0x3A0: s.d.flags}); s.pokes[s.d.flags + 0x38, 1] = r.randrange(2)
    p = s.d.page; s.set(p, {0x10: r.choice((1.0, 1.0, 1.0, .5)), 0x14: r.choice((1.0, 1.0, .7))})
def backwards(s):
    """The files' animations have rates above 0; what the program does with others is seen this way."""
    t = s.m.u32(0x731C78); [s.set(t + 16 * k, {8: -1.0}) for k in range(s.m.u32(0x731C74)) if s.chance(.3)]
@state("AlmanacCard_DrawReanim")
def one_moment(s):
    r = s.rng; s.give("kind", r.choice((7, 0x4A, 0x15, 0, 1, 8, 0x59))); s.give("track", r.choice((0, 0x6EDFD8, 0x6F28E8, 0x6F211C))); s.give("variant", r.choice((0, 0, 1, 2, 3, 6)))
@state("AlmanacCard_DrawMower")
def mower(s): s.give("kind", s.rng.randrange(4))
@state("AlmanacCard_DrawPlant")
def plant(s): s.give("type", s.rng.randrange(53)); s.give("copied", 0)
@state("AlmanacCard_DrawZombie")
def zombie(s): s.chance(.3) and backwards(s); s.give("type", s.rng.choice((*range(36), 6, 1, 25, 25, 33, 35)))
@state("AlmanacCard_FindCached", "AlmanacCard_DrawMowerCached", "AlmanacCard_DrawZombieCached", "AlmanacCard_AddCached", "AlmanacCard_FreeAll", "AlmanacCard_Construct477d20")
def kept(s):
    d = s.b.screens; d.pops = {0: 1}; r = s.rng; cards(s); some = lambda: r.choice((0, *d.pictures)); s.set(0x731CDC, {0: s.app}); plant = r.choice((0, 0x17, 0x27, 0x2C, 48, 3)); s.give("plant", plant); s.give("copied", r.choice((0, 0, 1, 2, 7))); s.give("kind", r.randrange(4) if s.arg("kind") is not None else 0)
    s.set(d.cards, {4 * i: some() for i in range(53)}); s.set(d.cards, {0xE4 + 4 * i: some() for i in range(40)})
    n = r.randrange(5); store = r.choice((d.cardStore, d.cardStore, 0)) if n == 0 else d.cardStore
    for i, c in enumerate(d.cardList): s.set(c, {0: r.choice((plant, 3)), 4: r.randrange(1, 4), 8: some(), 0xC: d.cardList[i + 1] if i + 1 < n else 0, 0x10: d.cardList[i - 1] if i else 0} if i < n else {0: d.cardList[i + 1] if i < 5 else 0})
    s.set(d.cardStore, {0: d.cardList[n] if s.chance(.6) or n == 0 else 0, 4: 0, 8: 4, 0xC: n, 0x10: 0x14}); s.set(d.cards + 0xD4, {0: d.cardList[0] if n else 0, 4: d.cardList[n - 1] if n else 0, 8: n, 0xC: store}); s.give("values", s.d.mark); s.set(s.d.mark, {0: 7, 4: 2, 8: s.d.pictures[0]})
@state("CrazyDave_DrawTalk")
def talk(s):
    r = s.rng; m = s.m; line = r.choice((b"", b"Hello", b"{SHAKE}so", b"a {NO_CLICK}", b"{SHAKE}{NO_CLICK} and more of it than that", b"many words without a mark")); text(s, s.app + 0x974, line); s.mode(0, 0, 0x47)
    a = r.choice(s.b.places["Animation*"]); i = m.u32(a + 0x9C); s.set(s.app, {0x960: r.choice((i, i, i, i, 0, i ^ 0x10000, i | 0xFFFF))}); s.chance(.05) and s.set(s.app, {0x940: 0}); s.set(s.d.flags, {0x3C: r.choice((0, 4)), 0x44: r.randrange(0x8000)})
@state("Intro_DrawGardenButton")
def garden(s): s.chance(.3) and backwards(s); i = s.arg("intro"); r = s.rng; s.set(i, {4: s.board, 0x3C: r.choice((0xCF3, 0xCF3, 5)), 0x44: r.choice((0, s.b.screens.things[0]))}); s.b.screens.pops = {0x68: 1}
@state("Intro_DrawPresents")
def presents(s):
    i = s.arg("intro"); r = s.rng; times = (3000, 3000, 3500, 5000, 5000, 5600); [s.set(a, {0: t}) for a, t in zip((0x72CAC4, 0x72CAC8, 0x732110, 0x732114, 0x732118, 0x73211C), times)]; s.set(s.d.flags, {0x48: r.choice((0, 3, 29, 30))})
    s.set(i, {4: s.board, 8: r.choice((r.randrange(6000), r.choice(times) + r.randrange(-1300, 60), 1000 + r.randrange(-3, 1100), r.randrange(3000, 3600), r.randrange(3000, 3600)))}); s.set(s.board, {0x40: r.choice((0, 13)), 0x44: r.choice((0, -7))})

# the almanac
def words(x, at, w):
    """A text made by the original: a long one lies elsewhere."""
    to = at + 4 if len(w) < 16 else x.alloc((len(w) | 15) + 1); x.write(to, w + b"\0"); x.put(at + 0x14, len(w), 15 if len(w) < 16 else len(w) | 15)
    if len(w) > 15: x.put(at + 4, to)
def found(x): name = emudraw.some_text(x, x.ecx); words(x, x.arg(0), name[:9] + b"." * x.u32(x.b.drawing.flags + 0x48)); return x.arg(0)
def chars(x, at): w = x.read(at, 80); return w[:w.index(b"\0")]
def formatted(x):  # printf of the program's own library asks Windows; texts and numbers are all that is asked for here
    w = chars(x, x.arg(1)); n = 2
    while (i := w.find(b"%")) >= 0: w = w[:i] + (chars(x, x.arg(n)) if w[i + 1:i + 2] == b"s" else str(x.arg(n)).encode()) .replace(b"%", b"") + w[i + 2:]; n += 1
    words(x, x.arg(0), w); return x.arg(0)
FORMAT = {0x607010: ((), 2, 0, None, {0: lambda x, v: 0, 1: chars}, formatted)}
WIDE = {0x527CA0: (("edx",), 0, 0, None, {0: emudraw.some_text}, lambda x: (words(x, x.edi, (emudraw.some_text(x, x.edx) + b"." * (40 if x.u32(x.b.drawing.flags + 0x48) == 30 else 0))[:9 + x.u32(x.b.drawing.flags + 0x48)]), x.edi)[1]), 0x5A93E0: ((), 1, 4, None, {0: emudraw.some_text}, lambda x: x.u32(x.b.drawing.flags + 0x4C) * x.u32(x.arg(0) + 0x14))}
TEXTS = FORMAT | {0x5282D0: ((), 11, 0, 0, {1: emudraw.some_text, 2: 16, 5: flag, 6: flag}, lambda x: x.u32(x.b.drawing.flags + 0x44)), 0x527B80: (("ecx",), 1, 0, None, {0: emudraw.some_text, 1: lambda x, v: 0}, found)}
BUTTON = {0x44C3B0: (("esi", "ecx"), 0, 0, 1, {}, None)}
FIGURES = {0x477850: (("ecx",), 0, 0, None, {}, lambda x: x.b.screens.pictures[4]), 0x548C40: (("eax",), 1, 4, 1, {}, None), 0x542D60: (("edi", "ebx"), 0, 0, 1, {}, None), 0x4712B0: ((), 3, 12, 1, {2: flag}, None)}
for a in (0x403DA0, 0x403F90, 0x4046D0): ONLY[a] = BLEND | TEXTS | FIGURES | {0x63E300: (("ecx",), 0, 0, None, {}, lambda x: x.u32(x.b.drawing.flags + 0x44) == 20)}  # whether a trial is over: only its answer counts
def named(x): words(x, x.esi, x.b.screens.name); return x.esi
for a in (0x402930, 0x403610): ONLY[a] = BLEND | TEXTS | WIDE | {0x527D50: (("ecx",), 0, 0, None, {0: lambda x, v: x.read(v, 40).split(b"\0")[0]}, named)}
ONLY[0x4051A0] = BLEND | BUTTON | FIGURES | {0x403DA0: ((), 2, 8, 1, {}, None), 0x403F90: ((), 2, 8, 1, {}, None), 0x4046D0: ((), 2, 8, 1, {}, None), 0x402930: ((), 2, 8, 1, {}, None), 0x403610: (("edi",), 1, 4, 1, {}, None)}
@state("Almanac_DrawIndex", "Almanac_DrawPlants", "Almanac_DrawZombies", "Almanac_DrawPlantCard", "Almanac_DrawZombieCard", "AlmanacScreen_Draw")
def almanac(s):
    d = s.b.screens; r = s.rng; m = s.m; a = d.almanac; s.give("almanac", a); s.set(s.d.flags, {0x44: r.choice((20, 100, 300)), 0x48: r.choice((0, 3, 29, 30)), 0x3C: 0, 0x4C: r.choice((1, 3, 5, 7))}); d.pops = {0x124: 2, 0x7C: 1, 0x80: 2, 0x144: 4, 0x120: 2}; d.masks = {0x7C: 255}; slider = d.things[0]
    d.name = r.choice((b"short", b"a longer text than sixteen")); page = r.randrange(4); s.set(a, {0x190: s.app, 0x194: d.things[1], 0x198: d.things[2], 0x19C: d.things[3], 0x1A0: d.things[4], 0x1A4: slider, 0x1A8: page, 0x1BC: r.choice((*range(49), 16, 19, 43, 24, 33, 48, 0)), 0x1C0: r.choice((*range(26), 19, 19, 19))}); s.set(a, {0x65: 1, 0x904: r.randrange(2)}, 1)
    n = r.randrange(4); z = r.choice(s.zombies); s.set(a, {0x1C4: r.choice((0, r.choice(s.plants))), 0x1C8: z if s.name in ("Almanac_DrawZombies",) else r.choice((0, z))}); s.set(a, {0x1CC + 4 * i: r.choice(s.zombies) if i < n else 0 for i in range(5)}); s.chance(.02) and s.set(a, {0x1CC + 4 * i: z for i in range(400)}); s.set(z, {0x24: r.choice((*range(26), 19, 19))}); s.set(slider, {0xB8: 0, 0xBC: r.choice((0, 0x40490000))})
    s.set(a, {0x84C: r.choice((0.0, -12.5)), 0x850: r.choice((100, 500)), 0x8FC: r.randrange(2), 0x900: r.choice((0, 5))}); s.set(a, {0x80C + 4 * i: r.randrange(50, 500) for i in range(16)}); [text(s, a + 0x854 + 0x1C * i, r.choice((b"", b"a few", b"[A_NAME]", b"short words"))) for i in range(6)]
    s.keys = d.keys; s.set(s.app, {0x3A0: s.d.flags, 0x944: d.cards, 0x320: d.keys}); s.pokes[s.d.flags + 0x38, 1] = r.randrange(2); s.set(d.cards, {0xF4 + 4 * i: d.pictures[i % 6] for i in range(36)}); s.chance(.1) and s.set(d.cards, {0xF4 + 4 * r.choice((0, 2, 35, 7)): 0})
    [s.set(0x72CB48 + 0x20 * i, {0x1C: r.choice((0, 2, 2, 1))}) for i in range(12) if s.chance(.3)]
    level = m.u32(0x723D38); s.set(s.user, {0x58: r.choice((0, 0, 1, 1, 2)), 0x50: r.choice((1, 10, 50, level - 1, level, level + 1)), 0x1EC: r.randrange(2)}); s.set(s.app, {0x9E0: r.choice((0, 0, 0, 1)), 0x998: d.things[0] if s.name == "Almanac_DrawZombies" and r.random() < .3 else 0}); s.pokes[s.app + 0x9E4, 1] = r.random() < .1
    if s.chance(.6): i = r.randrange(48); s.set(s.keys, {0x108: i % 8 * 52 + 40, 0x10C: i // 8 * 78 + 100} if s.name == "Almanac_DrawPlants" else {0x108: i % 5 * 85 + 40, 0x10C: i // 5 * 80 + 100})
    if s.chance(.2): s.set(s.keys, {0x108: 30, 0x10C: 30})

# the choice of games, the main menu
for a in (0x432650, 0x432EA0): ONLY[a] = BLEND | {0x527D50: (("ecx",), 0, 0, None, {}, named), 0x45B360: (("edi", "ecx"), 2, 8, None, {2: lambda x, v: 0}, lambda x: (words(x, x.arg(0), x.b.screens.name), x.arg(0))[1])} | TEXTS
ONLY[0x432EA0] = ONLY[0x432EA0] | {0x432650: ((), 3, 12, 1, {}, None), 0x529160: (("ebx",), 1, 4, 0, {}, None)}
ONLY[0x433590] = BLEND | {0x528FE0: (("esi", "edx"), 0, 0, None, {1: emudraw.some_text}, None)}
@state("ChallengeScreen_Draw", "ChallengeScreen_DrawButton", "ChallengeScreen_LayOutButtons", "ChallengeScreen_UpdateToolTip")
def games(s):
    d = s.b.screens; r = s.rng; m = s.m; a = d.games; s.give("screen", a); row = r.randrange(72) if s.chance(.5) else r.choice([i for i in range(72) if m.u32(0x72A370 + 24 * i) in (11, 12, 13, 14, 15, 54, 60, 64, 70)]); s.give("row", row); s.set(s.d.flags, {0x44: 30, 0x48: r.choice((0, 9, 30))}); page = r.randrange(4); page = m.u32(0x72A378 + 24 * row) if s.chance(.8) else page; d.name = r.choice((b"short", b"a bcdefghijklmn", b"exactly 13 or", b"A longer name of a game", b"Onewordthatislong", b"First ofmanyletters", b"Muchlongerfirst word"))
    s.set(a, {0xA8 + 4 * i: b for i, b in enumerate(d.buttons[72:])}); s.set(a, {0xB8 + 4 * i: b for i, b in enumerate(d.buttons[:72])}); [s.set(b, {0x78: d.colours, 0x7C: d.colours + 16}) for b in d.buttons[72:]]
    s.set(a, {0x1D8: s.app, 0x1DC: d.tip, 0x1E0: page, 0x1E8: r.randrange(3), 0x1EC: r.randrange(60), 0x1F0: r.choice((-1 & 0xFFFFFFFF, row)), 0x1F4: r.choice((0.0, 1.5)), 0x1F8: r.choice((0.0, -1.25))}); s.set(a, {0x1E4: r.randrange(2)}, 1)
    s.set(s.app, {0x320: d.keys, 0x998: 0, 0x9E0: r.choice((0, 0, 1))}); s.set(s.app, {0x53E: r.random() < .9}, 1); s.set(d.keys, {0x104: r.random() < .9}, 1); wins = r.randrange(4)
    s.set(s.user, {0x58: r.choice((0, 0, 1, 2)), 0x50: r.choice((1, 20, 50))}); s.set(s.user, {0x5C + 4 * i: r.choice((0, 1, 5, 20)) if r.randrange(3) < wins else 0 for i in range(72)})
    for i, b in enumerate(d.buttons[:72]): s.set(b, {0x40: 40 + i % 5 * 150, 0x44: 90 + i // 5 % 4 * 120, 0x48: 104, 0x4C: 115}); s.set(b, {0x64: m.u32(0x72A378 + 24 * i) == page or r.random() < .02 or i == row and s.chance(.9), 0x66: r.randrange(2) or i == row and r.random() < .5, 0x68: r.randrange(2), 0x69: r.randrange(2)}, 1)
    s.set(d.keys, {0x108: 40 + row % 5 * 150 + r.choice((-1, 0, 50, 50, 50, 104, 105)), 0x10C: 90 + row // 5 % 4 * 120 + r.choice((-1, 0, 50, 50, 50, 115, 116))})
for a in (0x44F020,): ONLY[a] = ONLY.get(a, BLEND) | {0x451640: ((), 2, 8, 1, {}, None), 0x451A00: (("esi",), 0, 0, 0, {}, None)}
@state("MainMenu_Draw")
def main_menu(s): a = s.b.screens.menu; s.give("menu", a); s.set(a, {0xA4: s.app}); s.set(s.d.flags, {0x3C: s.rng.choice((0, 3, 4))})

# the window of the imitater
HINT = {a: (("esi", "edx"), 0, 0, None, {1: emudraw.some_text}, None) for a in (0x528FE0, 0x529060, 0x5290E0)}
ONLY[0x491800] = BLEND | HINT | {0x492CC0: (("esi",), 1, 4, None, {}, lambda x: x.u32(x.b.drawing.flags + 0x44))}
for a in (0x4915A0,): ONLY[a] = BLEND | {0x5E0480: (("ecx",), 1, 4, None, {}, None)}
@state("ImitaterScreen_PlantAt", "ImitaterScreen_Pointer", "ImitaterScreen_SlotPlace", "ImitaterScreen_UpdateToolTip")
def imitater(s):
    d = s.b.screens; r = s.rng; a = d.imitater; s.give("screen", a); plant = r.choice((*range(40), 1, 9, 24, 8)); left = r.choice((0, 120)); width = r.choice((500, 431)); s.give("plant", plant); x = left + plant % 8 * 51 + width // 2 - 210 + r.choice((-1, 0, 20, 49, 50)); y = plant // 8 * 71 + 114 + r.choice((-1, 0, 20, 69, 70))
    s.set(a, {0x40: left, 0x44: 0, 0x48: width, 0x16C: s.app, 0x18C: d.tip, 0x190: r.choice((-1 & 0xFFFFFFFF, plant, 5))}); s.name == "ImitaterScreen_SlotPlace" or (s.give("x", x), s.give("y", y)); s.set(d.tip, {0x5C: r.choice((90, 151))}); s.mode(0, 31, 31); s.set(d.chooser, {0xD28: s.app}); s.set(s.d.flags, {0x44: r.randrange(4)})
    s.set(s.app, {0x320: d.keys, 0x874: d.chooser, 0x998: 0, 0x9E0: r.choice((0, 0, 1))}); s.set(s.app, {0x53E: r.random() < .9}, 1); s.set(d.keys, {0x104: r.random() < .9}, 1); s.set(d.keys, {0x108: x, 0x10C: y}); s.set(s.user, {0x58: r.randrange(2), 0x50: r.choice((1, 20, 50)), 0x1EC: r.randrange(2)})
ONLY[0x4459F0] = BLEND | {0x527CA0: WIDE[0x527CA0]}
ONLY[0x445780] = ONLY.get(0x445780, BLEND) | SHAPES | BUTTON
ONLY[0x45ABB0] = ONLY.get(0x45ABB0, BLEND) | {0x6A20FD: ((), 0, 0, None, {}, lambda x: x.u32(x.b.drawing.flags + 0x44))}

# awards, achievements, the shop
told = lambda x: (words(x, x.edi, x.b.screens.name + str(x.arg(0)).encode()), x.edi)[1]
AWARDS = BLEND | TEXTS | {0x527CA0: WIDE[0x527CA0], 0x527D50: (("ecx",), 0, 0, None, {0: chars}, named), 0x45BEC0: ((), 1, 4, None, {}, told), 0x45BF60: ((), 1, 4, None, {}, told), 0x45B6F0: ((), 2, 8, None, {0: lambda x, v: 0}, lambda x: (words(x, x.arg(0), x.b.screens.name), x.arg(0))[1]), 0x59F130: (("ecx",), 3, 12, 0, {1: emudraw.some_text}, None), 0x5A08F0: (("ecx",), 8, 32, 0, {1: 16, 2: emudraw.some_text}, 5)}
for a in (0x401160, 0x4085D0, 0x408790, 0x4089C0): ONLY[a] = AWARDS
ONLY[0x408790] = AWARDS | {0x63E300: ((), 0, 0, None, {}, lambda x: x.u32(x.b.drawing.flags + 0x44) & 1), 0x59FCC0: (("ecx",), 4, 16, 0, {}, None)}
ONLY[0x4997A0] = AWARDS | {0x52B8F0: (("edx", "ecx", "eax"), 2, 8, 1, {}, None)}
ONLY[0x499CE0] = AWARDS | {0x4997A0: (("ecx", "edx", "esi"), 2, 8, 2, {4: flag}, None)}
ONLY[0x49A030] = AWARDS | {0x499CE0: ((), 4, 16, 1, {}, None), 0x45ABB0: (("ecx",), 1, 4, 1, {}, None)}
@state("AchievementsScreen_Draw", "AwardScreen_DrawPage", "AwardScreen_DrawNewPlant", "AwardScreen_DrawAchievements")
def awards(s):
    d = s.b.screens; r = s.rng; d.name = r.choice((b"short", b"a longer text than sixteen")); s.set(s.d.flags, {0x44: r.choice((2, 101)), 0x48: r.choice((0, 3, 29, 30))}); s.give("screen", d.list if s.name == "AchievementsScreen_Draw" else d.award)
    s.set(d.award, {0x48: 800, 0x4C: 600, 0xB0: s.app}); n = r.randrange(4); s.set(d.award, {0xCC: d.parts, 0xD0: d.parts + 0x18 * n}); [s.set(d.parts + 0x18 * i, {0: r.randrange(21), 0x14: r.randrange(-50, 600)}) for i in range(4)]
    s.set(s.user, {0x50: r.randrange(1, 60)}); s.set(s.user, {0x24 + i: r.randrange(2) for i in range(21)}, 1); s.set(s.app, {0x320: d.keys, 0x9E0: r.randrange(2), 0x998: r.choice((0, d.things[0]))}); s.set(s.app, {0x9E4: r.random() < .3}, 1)
    s.set(d.list, {0x20: d.keys, 0x4C: r.choice((600, 12000)), 0xA8: s.app, 0xBC: r.randrange(2), 0xC0: 700, 0xC4: 450, 0xC8: 80, 0xCC: 90}); s.set(0x72F3A8, {0: r.choice((0, s.m.u32(0x72F15C)))}); at = [s.m.i32(0x72C970 + 4 * i) for i in range(4)] if s.chance(.5) else [700, 450, 80, 90]
    s.set(d.keys, {0x108: at[0] + r.choice((-1, 0, 5, 5, 5, at[2] - 1, at[2])), 0x10C: at[1] + r.choice((-1, 0, 5, 5, 5, at[3] - 1, at[3]))})
    for i, n in enumerate(("title", "name", "words")): t = d.titles + 0x20 * i; s.give(n, t); text(s, t, r.choice((b"", b"some words", b"more words than fit inside")))
@state("Store_DrawItem", "Store_DrawSlot", "StoreScreen_Draw")
def shop(s):
    d = s.b.screens; r = s.rng; a = d.store; s.give("store", a); d.name = r.choice((b"short", b"a longer text than sixteen")); item = r.choice((*range(31), 1, 21)); s.give("item", item); s.give("place", r.randrange(8)); s.set(s.d.flags, {0x44: r.choice((2, 101)), 0x48: r.choice((0, 3, 29, 30))})
    s.set(a, {0x16C: s.app, 0x174: d.buttons[0], 0x180: r.randrange(130), 0x1B0: r.randrange(4), 0x1B4: r.choice((item, 3, -1 & 0xFFFFFFFF)), 0x1B8: r.choice((0, 0, 4)), 0x1C0: r.choice((0, 2)), 0x1C4: r.choice((0, -3))}); s.set(a, {0x1BC: r.random() < .7, 0x1CC: r.randrange(2)}, 1); s.set(d.buttons[0], {0x66: r.random() < .3}, 1)
    s.set(s.app, {0x320: d.keys, 0x9E0: r.randrange(2), 0x998: 0}); s.set(s.user, {0x50: r.choice((1, 10, 11, 20, 21, 25, 30, 31, 40, 41, 45, 50)), 0x54: r.choice((0, 7, 500, 99999)), 0x58: r.randrange(3)}); s.set(s.user, {0x1EC + 4 * i: r.choice((0, 0, 1, 3)) for i in range(30)}); s.mode(0, 43, 50)
ONLY[0x408FA0] = AWARDS | BUTTON | {0x59F790: (("ecx",), 5, 20, 0, {}, None), 0x4085D0: (("ecx",), 3, 12, 0, {1: emudraw.some_text, 2: emudraw.some_text, 3: emudraw.some_text}, None), 0x408790: (("ecx",), 1, 4, 1, {}, None), 0x4089C0: ((), 2, 8, 1, {}, None), 0x63E300: ((), 0, 0, None, {}, lambda x: x.u32(x.b.drawing.flags + 0x44) & 1)}
@state("AwardScreen_Draw")
def award(s):
    d = s.b.screens; r = s.rng; d.name = b"short"; s.give("screen", d.award); level = r.choice((1, 1, 2, 5, 10, 15, 20, 25, 30, 35, 40, 45, 50, 7)); trophies = r.random() < .3
    s.mode(*r.choice(((0,), (0,), range(1, 16), range(16, 51), range(51, 61), range(61, 71)))); s.set(d.award, {0xA0: d.buttons[0], 0xA4: d.buttons[1], 0xA8: d.buttons[2], 0xB0: s.app, 0xB4: r.randrange(200), 0xB8: r.choice((0, 0, 0, 0, 1, 2))}); s.set(d.award, {0xD8: r.random() < .1}, 1)
    s.set(s.user, {0x50: level, 0x58: 1 if trophies else r.randrange(2)}); few = r.choice((0, .5, .8, 1)); s.set(s.user, {0x58 + 4 * i: 10 if trophies or r.random() < few else 0 for i in range(1, 100)})
ONLY[0x492D60] = BLEND | TEXTS | BUTTON | {0x527CA0: WIDE[0x527CA0], 0x63E300: ((), 0, 0, None, {}, lambda x: x.u32(x.b.drawing.flags + 0x44) & 1), 0x529160: (("ebx",), 1, 4, 0, {}, None)}
@state("SeedChooser_Draw")
def seeds(s):
    d = s.b.screens; r = s.rng; a = d.chooser; b = s.board; s.give("chooser", a); s.set(s.d.flags, {0x44: r.randrange(4), 0x48: r.choice((0, 3)), 0x3C: r.choice((0, 0, 0, 0, 0, 0, 3, 4))}); s.mode(0, 0, 31, 31, 43); d.pops = {0x124: 1}; s.set(s.app, {0x91C: r.choice((2, 2, 2, 3))})
    s.set(a, {0x40: r.choice((0, -30)), 0x44: r.choice((0, 9)), 0xD28: s.app, 0xD2C: b, 0xD40: d.tip} | {0xA0 + 4 * i: d.buttons[i] for i in range(7)}); s.set(s.app, {0x998: r.choice((0, d.things[0])), 0x9E0: r.choice((0, 0, 1))}); s.set(s.app, {0x9E4: r.random() < .1}, 1)
    s.set(s.user, {0x50: r.choice((3, 12, 35, 50)), 0x58: r.randrange(3)}); s.set(s.user, {0x1EC + 4 * i: r.randrange(2) for i in range(12)}); intro = s.m.u32(b + 0x174); s.set(intro, {0x2C: r.randrange(2), 0x34: r.random() < .8}, 1)
    for i in range(49): s.set(a + 0xBC + 0x3C * i, {0: r.randrange(400), 4: r.randrange(500), 0x20: i, 0x24: r.choice((0, 1, 2, 3, 3, 3, 4)), 0x28: r.randrange(9), 0x34: -1 & 0xFFFFFFFF})
def shown(s):
    """The animations of the level that are there, by id."""
    m = s.m; pool = m.u32(m.u32(s.app + 0x940) + 8); return [i for i in (m.u32(m.u32(pool) + 0xA0 * k + 0x9C) for k in range(min(m.u32(pool + 4), 64))) if i >> 16]
TURNED = {0x5201C0: (("edx",), 4, 0, 1, {0: emudraw.some_text, 3: 36, 4: 16}, None)}  # a text through a matrix
ONLY[0x4307A0] = BLEND | TEXTS | SHAPES | TURNED | {0x527CA0: WIDE[0x527CA0]}
@state("TreeOfWisdom_Draw")
def tree(s):
    r = s.rng; b = s.board; s.mode(50); a = s.m.u32(b + 0x160); s.give("challenge", a); s.give("tree", a); s.set(a, {0: s.app, 4: b, 0x54: r.choice((0, 11, 11, 12, 14)), 0x58: r.choice((0, 19, 20, 21, 30, 31, 40, 54, 55, 60, 90)), 0x74: r.choice(shown(s)), 0xB8: r.randrange(40)} | {0x78 + 4 * i: r.choice(shown(s)) for i in range(6)})
    s.set(s.user, {0x58 + 4 * 50: r.choice((0, 6, 7, 11, 12, 17, 18, 49, 50, 51, 300))}); s.set(s.d.flags, {0x44: r.choice((20, 100)), 0x48: r.choice((0, 3, 29))}); s.set(s.app, {0x320: s.b.screens.keys}); s.set(s.b.screens.keys, {0x108: r.choice((400, 10)), 0x10C: r.choice((300, 10))}); s.set(s.m.u32(b + 0x150), {0x30: r.choice((17, 17, 0, 6))})
ONLY[0x44F070] = BLEND | TEXTS | SHAPES | {0x63E300: ((), 0, 0, None, {}, lambda x: x.u32(x.b.drawing.flags + 0x44) & 1), 0x59FC90: (("ecx",), 2, 8, 0, {}, None), 0x529160: (("ebx",), 1, 4, 0, {}, None), 0x526AE0: (("edi", "ebx"), 0, 0, 1, {}, None)}
@state("MainMenu_DrawOverlay")
def overlay(s):
    d = s.b.screens; r = s.rng; a = d.menu; full = r.random() < .5; s.give("menu", a); s.set(s.d.flags, {0x44: r.randrange(4)})
    s.set(a, {0x40: r.choice((0, -800)), 0xA4: s.app, 0xA8: d.buttons[0], 0xD4: d.buttons[1], 0xF0: r.choice((0, 1 << 16, 5)), 0xF4: r.choice(shown(s)), 0x134: r.choice(shown(s)), 0x138: r.choice((0, *shown(s)[:3], 7, 0x7FFFF)), 0x144: r.choice((1, 3, 9, 10, 13, 20, 24, 25, 33, 35, 40, 43, 50, 51, 65)), 0x14C: d.tip} | {0x128 + 4 * i: r.choice(shown(s)) for i in range(3)})
    s.set(s.m.u32(s.m.u32(s.app + 0x940)), {0: d.parts, 8: 2}); s.set(d.parts, {0x28: r.choice((1, 1, 2)) << 16})
    s.set(a, {0xEF: r.random() < .2, 0x150: r.random() < .7}, 1); s.set(d.buttons[0], {0x68: r.randrange(2), 0x69: r.randrange(2)}, 1); s.set(d.buttons[0], {0x78: s.d.long, 0x7C: s.d.long + 0x60}); s.set(d.buttons[1], {0x40: 300, 0x44: 400}); s.set(d.buttons[1], {0x64: r.randrange(2)}, 1)
    s.set(s.app, {0x11C: r.randrange(2)}, 1); s.set(0x731C39, {0: r.randrange(2)}, 1); s.set(s.app, {0x998: r.choice((0, d.things[0])), 0x9E0: r.randrange(2)}); s.set(s.app, {0x9E4: r.random() < .3}, 1); s.set(s.user, {0x50: r.choice((1, 20))}); s.set(s.user, {0x58 + 4 * i: 10 if full or r.random() < .5 else 0 for i in range(100)}); s.set(s.user, {0x58: r.randrange(3)})
ONLY[0x451640] = ONLY.get(0x451640, {}) | BLEND | TEXTS | SHAPES | TURNED | {0x59FC90: (("ecx",), 2, 8, 0, {}, None)}
@state("GameSelector_DrawSign")
def sign(s):
    d = s.b.screens; r = s.rng; a = d.menu; s.give("menu", a)
    s.set(a, {0x40: r.choice((0, -800)), 0x44: r.choice((0, 7)), 0xA4: s.app, 0xB4: d.buttons[0], 0xB8: d.buttons[1], 0xBC: d.buttons[2], 0xF4: r.choice(shown(s)), 0x140: r.choice((0, 0, 1, 2, 3))} | {0xF8 + 4 * i: r.choice(shown(s)) for i in range(6)})
    for i in range(3): s.set(d.buttons[i], {0x40: r.randrange(-50, 500), 0x44: r.randrange(500), 0xC8: d.pictures[i], 0x15C: r.randrange(-9, 9), 0x160: r.randrange(-9, 9)})
    text(s, s.user, r.choice((b"", b"Someone", b"Someone with a long name")))
