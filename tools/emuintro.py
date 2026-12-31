#!/usr/bin/env python3
"""For tools/emutest.py: states that the introduction of a level, the neighbour, the lessons, the shop and the choice of plants ask for. Same rules as in
emuhints.py: only what a case starts from is set here, nothing of what is compared.
"""
import csv, struct
from inventory import ROOT
from emuhints import hint, of, f32
LONG = ("Upsell_ScenePool", "Upsell_ScenePool2", "Upsell_SceneFog", "Upsell_SceneRoof")
PREFIXES = ("game/intro_", "game/dave_", "game/tutorial_", "game/store_", "game/choice_", "game/menu_")  # files that need the desk
MINUS = lambda v: v & 0xFFFFFFFF
LINES = (106, 107, 2406, 2407, 3200, 404, 405, 406, 2410, 2411, 1502, 1503, 1552, 1553, 2300, 11)

TIMES = [0x6D2890 + 16 * i for i in range(17)] + [0x6D29A0, 0x6D29F0] + [0x6D2A00 + 16 * i for i in range(17)]  # the program's own start sets the times of the introduction with these
def prepare(b):
    """Once, before the level is remembered: the times of the introduction, the service that keeps achievements, the list of the award screen."""
    m, d = b.m, b.desk; d.took = m.alloc(4); m.put(d.took, 0); code = m.alloc(16); m.write(code, b"\xDB\x05" + struct.pack("<I", d.took) + b"\xC3")  # how long something took
    m.stand_ins[0x5FCD70] = code; m.u.mem_write(0x5FCD70, b"\xE9" + struct.pack("<i", code - 0x5FCD70 - 5))
    for f in TIMES: m.call(f)
    image, font = m.alloc(0x60), m.alloc(0x60); m.put(image + 0x24, 60, 87, 1, 1); m.put(font, 0x6FDF4C)  # pictures and letters that the level by itself does not load: only their sizes are asked for
    for r in csv.DictReader(open(ROOT / "analysis/variables.csv", encoding="utf-8")):
        at = int(r["variable"], 16); m.u32(at) or m.put(at, image) if r["name"].startswith("IMAGE") else m.u32(at) or m.put(at, font) if r["name"].startswith("FONT") else None
    # a second question in one call gets an answer of its own: a second dialog with the first one's parts
    second = d.thing("second dialog", 0x6F1D38, 0x300); m.write(second + 4, m.read(d.dialog + 4, 0x2FC)); d.slot(m.u32(second) + 0x12C, "second dialog waits", 4, "second dialog"); m.put(d.answers["second dialog"], 1000)
    asks = m.actions[m.stand_ins[m.u32(d.asking)]]; cell = d.answers["ask with words"]; count = m.alloc(4); m.put(count, 0)
    def asked(x):
        before = x.u32(count); x.put(count, before + 1)
        if not before: return asks(x)
        x.put(cell, second); asks(x); x.put(cell, d.dialog)
    m.replace(m.u32(d.asking), asked)
    service = m.alloc(8); table = m.alloc(0x80); m.put(service, table); d.slot(table + 0x1C, "service: reached", 4, "any"); d.slot(table + 0x28, "service: store", 0, "any"); give = d.gives = m.alloc(4); code = m.alloc(16)
    def reached(x): t = m.read(x.arg(0), 40); b.outside.append(f"service: is it reached {t[:t.index(0)]}"); x.write(x.arg(1), bytes([x.u32(give) >> (len(t[:t.index(0)]) % 8) & 1])); x.ret(1, 8)
    m.put(table + 0x18, code); m.replace(code, reached); d.service = service; code = m.alloc(16); m.put(0x6D5484, code); m.replace(code, lambda x: x.ret(x.u32(d.has_service), 0)); d.has_service = m.alloc(4)
    d.shown = m.alloc(24 * 4); m.put(d.award + 0xCC, d.shown, d.shown + 24 * 4, d.shown + 24 * 4)
    d.replace(0x4605A0, "load music", 8, "ecx"); prepare_texts(b); prepare_menu(b)
def prepare_menu(b):
    """The main menu with its movement, clouds, flowers and buttons; the dialogs it opens are only noted."""
    m, d = b.m, b.desk; menu = d.menu = d.thing("menu", 0x6EEC88, 0x170); m.put(menu + 0xA0, d.table("menu buttons", 0x6EEDA0), m.app); d.asked = d.thing("menu button", None, 0x120, {0x88: 8, 0x94: 4}); table = m.u32(d.asked)
    colour = m.alloc(16); m.put(colour, 1, 2, 3, 4); d.slot(table + 0x90, "colour of button", 4, "colour of button"); m.put(d.answers["colour of button"], colour); buttons = d.menu_buttons = {at: d.asked if at == 0xA8 else m.alloc(0x120) for at in range(0xA8, 0xE0, 4)}
    def coloured(x): b.outside.append(f"colour {x.arg(0)} of {x.ecx:#x}: {x.read(x.arg(1), 16).hex()}"); x.ret(0, 8)  # what the colour is, not where it lies
    code = m.alloc(16); m.put(table + 0x88, code); m.replace(code, coloured)
    for at, q in buttons.items(): m.put(q, table); m.put(menu + at, q)
    half = f32(.5); moves = [m.call(0x459460, half, half, 0, eax=m.app, ebx=0x65) for _ in range(12)]; d.menu_moves = moves; ids = [m.u32(a + 0x9C) for a in moves]
    m.put(menu + 0xF4, ids[0]); m.put(menu + 0xF8, *ids[1:7]); m.put(menu + 0x128, *ids[7:10]); m.put(menu + 0x134, ids[10]); m.put(menu + 0x14C, b.places["ToolTip*"][0] if "ToolTip*" in b.places else m.alloc(0x100)); m.put(menu + 0x168, *d.screens[2:4]); m.put(menu + 0x20, d.screens[0])
    for at, name, take, reg in ((0x45AFE0, "load for player", 0, "ebx"), (0x4511A0, "ready players", 0, "ecx"), (0x455A80, "ask name", 0, "edi"), (0x4583F0, "ask to end", 0, "ecx"), (0x454F70, "terms of faces", 0, "esi"), (0x54F810, "look for pointer", 0, "ecx"), (0x5D3EC0, "is the file there", 4, "ecx"), (0x535FF0, "first page of faces", 0, "eax")): d.replace(at, name, take, reg)
    d.loads = m.alloc(12); d.slot(d.loads, "program: 0x16c", 0, "loads"); d.slot(d.loads + 4, "program: closes dialog", 4, "loads")
    dave, *worn = [m.call(0x459460, 0, 0, 0, eax=m.app, ebx=k) for k in (0x5F, 26, 71)]; d.dave = m.u32(dave + 0x9C); tracks = m.u32(dave + 0x58)
    for i, a in enumerate(worn): m.call(0x4070E0, 0, 0, ebx=tracks + 0x60 * i + 0x40, esi=a)
    for at, name in ((0x442100, "pool of opening"), (0x442DB0, "pool of advert"), (0x443800, "fog of advert"), (0x444250, "roof of advert")): d.replace(at, name, 0, "edi")
    for kind in (33, 32, 1, 6, 7, 3, 18): m.call(0x46E750, esi=kind)  # the roof's plants need more pictures than a case has memory for
    old = m.actions[m.stand_ins[0x47B660]]; d.only_notes = m.alloc(4)
    def needs(x):
        if not x.u32(d.only_notes): return old(x)
        b.outside.append(f"needs animation {x.i32(x.esp + 4)}, {x.arg(1)}"); x.ret(0)
    m.replace(0x47B660, needs)
    def zombie(x): z = x.eax; m.put(z, m.app, m.board); x.ret(z)  # the shown lawns ask the new zombie for its lawn
    m.replace(0x536A90, zombie)
    def group(x): t = x.u32(x.edi + 4) if x.u32(x.edi + 0x18) > 15 else x.edi + 4; b.outside.append(f"loads pictures {x.read(t, x.u32(x.edi + 0x14))}"); x.ret(0)
    m.replace(0x5215C0, group)
    d.slot(d.loads + 8, "level: update", 0, "loads")
    d.page = scrolled(b); b.places["MainMenu*"] = [menu]; b.places["MenuButton*"] = list(buttons.values())
def scrolled(b):
    page = b.m.alloc(0xD0); b.m.put(page, *[0] * 52); b.m.put(page + 0xA8, b.m.app); b.places["AchievementsPage*"] = [page]; return page
def in_menu(b, pokes, rng):
    m, d = b.m, b.desk; menu = d.menu; ready(b, pokes, rng); player = m.user; pokes[m.u32(m.app) + 0x16C, 4] = m.u32(d.loads); pokes[m.u32(m.app) + 0x134, 4] = m.u32(d.loads + 4); pokes[m.app + 0x918, 4] = rng.choice((0, 0, 0, 5)); n = rng.choice((1, 1, 2, 14, 15, 24, 25, 35, 45, 45, 50)); pokes[player + 0x50, 4] = n; pokes[menu + 0x144, 4] = rng.choice((n, n, n, 1)); pokes[player + 0x58, 4] = rng.choice((0, 0, 1, 2, 3))
    for at in (0xE4, 0xEC, 0xED, 0xEE, 0xEF, 0x150, 0x151): pokes[menu + at, 1] = int(rng.random() < .3)
    for at in (0x34C, 0x350, 0x364, 0x368, 0x36C, 0x374, 0x37C, 0x381): pokes[player + at, 1 if at == 0x381 else 4] = int(rng.random() < .4)
    pokes[m.app + 0x9E4, 1] = int(rng.random() < .25); pokes[m.app + 0x915, 1] = rng.randrange(2); pokes[0x731C39, 1] = rng.randrange(2); pokes[menu + 0x154, 4] = rng.choice((0, 0, 0, 0, 0, 1, 40, 75)); pokes.update({(menu + 0x158 + 4 * i, 4): v & 0xFFFFFFFF for i, v in enumerate((0, 0, rng.choice((-800, -1600)), rng.choice((0, -600))))})
    pokes[menu + 0xE8, 4] = rng.choice((0, 5, 13, 124, 124, 449, 450, 450, 450)); pokes[menu + 0x140, 4] = rng.choice((0, 0, 1, 2, 3)); pokes[menu + 0x20, 4] = rng.choice((d.screens[0], d.screens[0], 0)); pokes[menu + 0x13C, 4] = rng.choice((1, 1, 5)); pokes[d.answers["app dialog?"], 4] = rng.choice((0, 0, 1))
    pokes[menu + 0x138, 4] = rng.choice((0, m.u32(d.menu_moves[11] + 0x9C), m.u32(d.menu_moves[11] + 0x9C) + 0x10000)); pokes[d.menu_moves[0] + 0x5C, 4] = rng.randrange(2)
    if rng.random() < .5: pokes[menu + 0x140, 4] = 0; pokes[d.menu_moves[0] + 0x5C, 4] = 1
    for i in range(6): pokes[menu + 0x110 + 4 * i, 4] = rng.choice((0, 0, 1, 1, 7)); pokes[d.menu_moves[1 + i] + 0x5C, 4] = rng.randrange(2)
    for q in d.menu_buttons.values(): pokes[q + 0x68, 1] = int(rng.random() < .3); pokes[q + 0x69, 1] = int(rng.random() < .3)
    if rng.random() < .1: pokes[m.app + 0x94C, 4] = 0
    if rng.random() < .3: pokes.update({(player + 0x1EC, 4): 1, **{(player + 0x1EC + 4 * k, 4): 1 for k in range(9)}})
    if rng.random() < .3: pokes.update({(player + 0x58 + 4 * k, 4): 100 for k in range(1, 72)})
    kinds = b.desk.kinds; [pokes.__setitem__((kinds + 0x34 * k + 4, 4), f32(rng.choice((0, 1.5)))) for k in (9, 10, 16, 25, 78, 80)]; keys = m.u32(m.app + 0x320); pokes[keys + 0x108, 4] = rng.choice((49, 50, 90, 134, 135)); pokes[keys + 0x10C, 4] = rng.choice((249, 250, 300, 474, 475)); return menu
def make(m, at, t): room = 15 if len(t) < 16 else len(t) | 15; a = at + 4 if room == 15 else m.alloc(room + 1); room > 15 and m.put(at + 4, a); m.write(a, t + b"\0"); m.put(at + 0x14, len(t), room)
def prepare_texts(b):
    """Lines of the neighbour with the words in braces that move him; these words are read from the program."""
    m, d = b.m, b.desk
    def word(a): t = m.read(a, 40); return t[:t.index(0)]
    holds, quiet, short, scream, shake, low = (word(a) for a in (0x6F1764, 0x6F1770, 0x6F1790, 0x6F17A0, 0x6F17AC, 0x6F17D0)); shows = [word(a) for a in (0x6F17EC, 0x6F17FC, 0x6F180C, 0x6F1824, 0x6F1838)]
    whole = [b"", holds, holds + short, holds + scream, shake, scream, low, *shows]; d.lines = []
    for w in whole + [q + quiet for q in whole] + [b"", quiet]:
        for n in (3, 22, 23, 40, 51, 52, 90): a = m.alloc(0x1C); make(m, a, (b"some words " * 9)[:n] + w); d.lines.append(a)
    delay, time = word(0x6EE438), word(0x6EE444); d.said = m.alloc(4); own = [b"", delay + b"250}" + time + b"90}", b"a few words " + time + b"-7}", b"a few words " + delay + b" +31}", delay + b"0000000000000000000012}", time + b"0000000000000000000300}", b"two " + delay + b"}", time + b"5}", b"some words that say nothing"]
    old = m.actions[m.stand_ins[0x527B80]]
    def found(x):
        which = x.u32(d.said)
        if not which: return old(x)
        b.outside.append("text: find a line that waits"); make(x, x.arg(0), own[which]); x.ret(x.arg(0), 0)
    m.replace(0x527B80, found)

def ready(b, pokes, rng):
    """What every introduction has: the choice of plants in the window, questions that are answered, a state."""
    m, d = b.m, b.desk; intro = b.places["Intro*"][0]; pokes[d.chooser + 0x24, 4] = m.u32(m.app + 0x320); pokes[m.app + 0x874, 4] = d.chooser
    pokes[m.app + 0x868, 4] = rng.choice((m.board,) * 9 + (0,)); pokes[m.board + 0x164, 4] = pokes[m.board + 0x160, 4] = d.buttons[3]
    pokes[m.u32(m.app) + 0x120, 4] = m.u32(d.asking); pokes[d.answers["any"], 4] = rng.choice((1000, 1000, 1001)); pokes[d.answers["ask"], 4] = rng.choice((1000, 1001)); pokes[d.long, 4] = rng.randrange(2)
    pokes[m.user + 0x54, 4] = rng.choice((0, 100, 750, 8000, 99999, 120000, 200000, 99999 + 75)); pokes[m.user + 0x240, 4] = rng.randrange(5); pokes[m.user + 0x33C, 4] = rng.choice((0, 0, 1, 2)); return intro
def level(b, pokes, rng, modes=(0,)):
    m = b.m; n = rng.choice((1, 2, 3, 4, 5, 10, 11, 12, 13, 14, 15, 16, 18, 20, 21, 24, 25, 31, 35, 40, 41, 45, 50, 9, 33)); pokes[m.board + 0x5568, 4] = pokes[m.user + 0x50, 4] = n; pokes[m.user + 0x58, 4] = rng.choice((0, 0, 1)); pokes[m.app + 0x918, 4] = rng.choice(modes)
    return n
MODES = (0,) * 6 + (1, 5, 13, 17, 19, 21, 23, 25, 30, 31, 33, 35, 43, 45, 46, 47, 48, 49, 50, 51, 60, 61, 70, 71, 72)
def speaks(b, pokes, rng):
    m, d = b.m, b.desk; pokes[m.app + 0x970, 4] = rng.choice((*LINES, 0xFFFFFFFF)); pokes[d.answers["text exists"], 4] = int(rng.random() < .7); pokes[m.app + 0x964, 4] = rng.randrange(7); pokes[m.app + 0x960, 4] = m.u32(rng.choice(b.places["Animation*"][:6]) + 0x9C)
    pokes[d.music + 8, 4] = rng.choice((0xFFFFFFFF, 1, 6, 8))

@hint("Intro_UpdateLawn")
def clock(b, pokes, mine, give, rng, exact):
    m = b.m; intro = ready(b, pokes, rng); level(b, pokes, rng, MODES); extra = rng.choice((0, 0, 2500, 2500, 6500)); parts = [rng.choice((0, v)) for v in (2000, 1000, 1830, 1400, 4000)] + [extra, rng.choice((0, 550))]
    for i, v in enumerate(parts): pokes[intro + 0xC + 4 * i, 4] = v
    late = sum(parts[i] for i in (0, 1, 3, 4, 6)) + extra; at = lambda a: m.u32(a); grown = parts[0] + parts[1] + extra
    points = [at(a) + extra for a in range(0x7320A0, 0x7320E8, 4)] + [extra + 1500, extra + 3500, extra + 2500, 2000, at(0x732098), at(0x7320A0), extra + at(0x7320DC) + parts[6], late + at(0x7320DC), late + at(0x7320DC) - 2000, parts[0] + at(0x7320D4) + extra, grown + at(0x7320E4), extra + at(0x7320B4) + parts[4] + parts[3] + parts[1] + parts[0] - at(0x7320A4) + at(0x7320C0)] + [at(0x732124 + 4 * k) + grown for k in range(6)]
    pokes[intro + 8, 4] = max(0, rng.choice(points) + rng.choice((0, 0, 0, 0, -10, 10, 100))); pokes[intro + 0x28, 4] = rng.choice((0xFFFFFFFF, 201, 201)); pokes[m.board + 0x5EC, 4] = rng.choice((0, 1, 150, 200, 201, 2000)); pokes[m.app + 0x91C, 4] = 2; pokes[intro + 0x36, 1] = 1
    pokes[b.desk.music + 8, 4] = rng.choice((0xFFFFFFFF, 6)); pokes[b.places["Challenge*"][0] + 0x6C, 4] = rng.randrange(2)
    for w in b.places["Mower*"]: pokes[w + 0x14, 4] = rng.randrange(6); pokes[w + 0x30, 1] = int(rng.random() < .1)
    if rng.random() < .25: pokes[m.app + 0x918, 4], pokes[m.board + 0x5568, 4], pokes[m.user + 0x50, 4] = rng.choice(((71, 1, 1), (0, 50, 50), (0, 50, 50), (3, 1, 1))); pokes[m.app + 0x868, 4] = m.board; pokes[m.app + 0x91C, 4] = rng.choice((2, 3)); pokes[b.places["Challenge*"][0] + 0x6C, 4] = 1
    if rng.random() < .1: pokes[m.app + 0x918, 4] = 71; pokes[intro + 8, 4] = m.u32(0x72CABC)
@hint("Intro_Finish")
def skipped(b, pokes, mine, give, rng, exact):
    m = b.m; intro = ready(b, pokes, rng); level(b, pokes, rng, MODES); speaks(b, pokes, rng); extra = rng.choice((0, 2500)); pokes[intro + 0x20, 4] = extra; pokes[intro + 8, 4] = extra + rng.choice((0, 100, 3490, 3500, 4250, 4500, 4510, 7000)); pokes[intro + 0x28, 4] = rng.choice((0xFFFFFFFF, 201, 2400)); pokes[b.desk.answers["text exists"], 4] = 0
    g = b.places["Message*"][0]; pokes[g + 0x8C, 4] = rng.choice((14, 14, 3)); pokes[g + 0x290, 4] = rng.choice((0xFFFFFFFF, 5)); pokes[g + 0x88, 4] = rng.choice((0, 50, 300)); pokes[g + 0x294, 4] = rng.choice((0, 60)); pokes[m.board + 0x5EC, 4] = rng.choice((0, 0, 9)); pokes[m.board + 0x559C, 4] = rng.choice((0, 22)); pokes[intro + 0x35, 1] = pokes[intro + 0x36, 1] = 1
    if rng.random() < .1: pokes[m.board + 0x5568, 4] = 5; pokes.update({(q + 0x141, 1): 1 for q in b.places["Plant*"]})
@hint("Intro_Finished", "Intro_MouseDown", "Intro_KeyDown")
def next_line(b, pokes, mine, give, rng, exact):
    m = b.m; intro = ready(b, pokes, rng); level(b, pokes, rng, MODES); speaks(b, pokes, rng); pokes[m.app + 0x91C, 4] = rng.choice((2, 2, 2, 3)); extra = rng.choice((0, 2500, 2500, 2500)); pokes[intro + 0x20, 4] = extra; pokes[intro + 8, 4] = extra + rng.choice((0, 100, 2000, 3490, 3500)); pokes[intro + 0x35, 1] = pokes[intro + 0x36, 1] = 1
    pokes[m.app + 0x915, 1] = rng.randrange(2); pokes[intro + 0x38, 4] = rng.choice((0, 1, 2, 90)); give("key", rng.choice((13, 27, 32, 32, 65))); pokes[b.desk.music + 0x40, 1] = rng.randrange(2); pokes[b.desk.music + 0x41, 1] = 0
    if rng.random() < .3: pokes[m.app + 0x918, 4] = rng.choice((0, 0, 71, 72)); pokes[m.app + 0x970, 4] = rng.choice((107, 2407)); give("skipping", rng.randrange(2)); pokes[b.desk.music + 8, 4] = rng.choice((0xFFFFFFFF, 6))
@hint("Intro_Start")
def beginnings(b, pokes, mine, give, rng, exact):
    m = b.m; intro = ready(b, pokes, rng); level(b, pokes, rng, MODES); pokes[m.app + 0x91C, 4] = rng.choice((2, 2, 3)); pokes[intro + 0x28, 4] = rng.choice((0xFFFFFFFF,) * 5 + (7,)); pokes[intro + 0x20, 4] = rng.choice((0, 0, 0, 100)); pokes[m.board + 0x5780, 4] = rng.randrange(5); pokes[b.places["Challenge*"][0] + 0x6C, 4] = rng.choice((0, 1))
    pokes[m.board + 0x5564, 4] = rng.choice((0, 1, 1, 2, 3, 3, 4, 5, 6)); pokes[b.desk.music + 8, 4] = rng.choice((0xFFFFFFFF, 3, 6, 7, 8)); pokes[m.user + 0x124, 4] = rng.randrange(2); pokes[m.user + 0x25C, 4] = rng.choice((0, 999, 1000, 1001)); g = b.places["Message*"][0]; pokes[g + 0x290, 4] = rng.choice((0xFFFFFFFF, 5)); pokes[g + 0x88, 4] = rng.choice((0, 50, 300)); pokes[g + 0x294, 4] = rng.choice((0, 60))
    if rng.random() < .1: pokes[m.app + 0x94C, 4] = 0
@hint("Intro_UpdateZombiesWon")
def lost(b, pokes, mine, give, rng, exact):
    m = b.m; intro = ready(b, pokes, rng); level(b, pokes, rng, (0, 1, 7, 15, 16, 20)); at = m.u32;  pokes[intro + 8, 4] = rng.choice((0, 1490, 1500, 1510, 3500, 3510, at(0x7320FC) - 900, at(0x7320FC) - 400, at(0x7320FC), at(0x7320FC), *(at(a) for a in (0x732100, 0x732104, 0x732108, 0x73210C, 0x73210C, 0x73210C)))); pokes[m.app + 0x9E5, 1] = rng.randrange(2)
    pokes[b.desk.kinds + 0x34 * 5 + 4, 4] = f32(rng.choice((0, 1.5))); pokes[b.desk.kinds + 0x34 * 85 + 4, 4] = f32(rng.choice((0, 1.5)))
    a = rng.choice(b.places["Animation*"][:6]); pokes[intro + 0x30, 4] = m.u32(a + 0x9C); pokes[a + 8, 4] = f32(rng.choice((12, -12, 0)))
@hint("Tutorial_SetState", "Tutorial_Update")
def lessons(b, pokes, mine, give, rng, exact):
    m = b.m; level(b, pokes, rng, (0, 0, 0, 18)); state = rng.randrange(20); give("state", state); pokes[m.board + 0x559C, 4] = state; pokes[m.board + 0x55A4, 4] = rng.choice((0, 1, 1, 2, 0xFFFFFFFF)); pokes[m.board + 0xD4, 4] = rng.choice((0, 3)); pokes[m.board + 0x5594, 4] = rng.choice((0, 0, 5, 6)); pokes[m.board + 0x55B4, 4] = rng.choice((750, 751)); pokes[b.desk.long, 4] = rng.randrange(2)
    pokes[m.board + 0x55C0 + 40, 1] = rng.randrange(2); pokes[m.board + 0x55C0 + 60, 1] = rng.randrange(2); pokes[m.board + 0x5604, 4] = rng.choice((40, 60, 0xFFFFFFFF)); g = b.places["Message*"][0]; pokes[g + 0x290, 4] = rng.choice((0xFFFFFFFF, 0xFFFFFFFF, 5)); pokes[g + 0x88, 4] = rng.choice((0, 50, 300)); pokes[g + 0x294, 4] = rng.choice((0, 60))
    if rng.random() < .5:
        p = b.places["Packet*"][1]; pokes.update({(m.app + 0x918, 4): 0, (m.user + 0x58, 4): 0, (m.board + 0x5568, 4): rng.choice((3, 4, 6, 7)), (m.board + 0x559C, 4): 0, (m.board + 0x5594, 4): rng.choice((5, 6)), (0x731C38, 1): int(rng.random() < .2), (m.app + 0x91C, 4): 3, (p + 0x34, 4): 1, (p + 0x38, 4): 0xFFFFFFFF, (p + 0x48, 1): 1, (p + 0x49, 1): 0, (m.board + 0x5578, 4): 9990})
        few = rng.random() < .7; pokes.update({(q + 0x24, 4): 3 if few else 1 for q in b.places["Plant*"]})
    if rng.random() < .3: pokes[g + 0x290, 4] = 5; pokes[g + 0x88, 4] = 300; pokes[g + 0x294, 4] = 0
@hint("CrazyDave_UpdateTalk")
def talks(b, pokes, mine, give, rng, exact):
    m = b.m; ready(b, pokes, rng); speaks(b, pokes, rng); give("words", rng.choice(b.desk.lines)); [pokes.__setitem__((b.desk.kinds + 0x34 * k + 4, 4), f32(rng.choice((0, 1.5)))) for k in (95, 96, 97, 98, 102, 103)]
@hint("Dave_LineDelay", "Dave_LineTime")
def line_times(b, pokes, mine, give, rng, exact):
    ready(b, pokes, rng); pokes[b.desk.answers["text exists"], 4] = 1; pokes[b.desk.said, 4] = rng.randrange(9)
def service(b, pokes, rng):
    d = b.desk; pokes[0x731C85, 1] = int(rng.random() < .8); pokes[b.m.app + 0x9E8, 1] = int(rng.random() < .8); pokes[d.has_service, 4] = rng.choice((0, d.service, d.service)); pokes[d.gives, 4] = rng.randrange(256)
    for i in range(21): pokes[b.m.user + 0x24 + i, 1] = int(rng.random() < .3)
@hint("Achievements_Unlock")
def achieved(b, pokes, mine, give, rng, exact): ready(b, pokes, rng); service(b, pokes, rng); g = b.places["Message*"][0]; pokes[g + 0x290, 4] = rng.choice((0xFFFFFFFF, 5)); pokes[g + 0x88, 4] = rng.choice((0, 50, 300)); pokes[g + 0x294, 4] = rng.choice((0, 60))
@hint("Achievements_TakeFromService")
def taken(b, pokes, mine, give, rng, exact):
    m = b.m; ready(b, pokes, rng); service(b, pokes, rng); pokes[0x731CDC, 4] = m.app; give("player", m.user); worst = rng.choice((*range(16, 36), 0, 0, 0, 0, 0, 0))
    for k in range(1, 72): pokes[m.user + 0x58 + 4 * k, 4] = rng.choice((0, 0xFFFFFFFF, 4, 9)) if k == worst else 10
    if rng.random() < .1: pokes[m.app + 0x94C, 4] = 0
@hint("Music_Reload")
def again(b, pokes, mine, give, rng, exact): give("music", b.desk.music); pokes[b.desk.answers["load music"], 4] = rng.randrange(2); pokes[b.desk.music + 8, 4] = rng.choice((7, 7, 1)); pokes[b.desk.music + 0x40, 1] = 0; pokes[b.desk.music + 0x41, 1] = 0
@hint("AwardScreen_Update")
def rises(b, pokes, mine, give, rng, exact):
    d = b.desk; a = d.award; pokes[a + 0xD8, 1] = int(rng.random() < .7); now = rng.choice((0, 40, 90, 130, 200)); pokes[a + 0xBC, 4] = now; pokes[a + 0xB4, 4] = rng.choice((0, 1, 9)); n = rng.randrange(1, 5); pokes[a + 0xD0, 4] = d.shown + 24 * n; pokes[a + 0xD4, 4] = d.shown + 24 * n
    for i in range(4): pokes.update({(d.shown + 24 * i + 4 * k, 4): v for k, v in enumerate((i, 30 * i, 30 * i + 40, 100 + 50 * i, 600, 600))})
    pokes[d.answers["app dialog?"], 4] = rng.choice((0, 0, 0, 1))
@hint("Store_BuyItem")
def buys(b, pokes, mine, give, rng, exact):
    m = b.m; ready(b, pokes, rng); give("store", b.desk.store); give("item", rng.choice((*range(31), 8, 9, 10, 15, 20, 21, 24, 27, 28, 29))); pokes[m.user + 0x54, 4] = rng.choice((0, 700, 8000, 9000, 99999, 120000, 200000)); pokes[m.app + 0x918, 4] = rng.choice((0, 43, 50)); pokes[m.app + 0x874, 4] = rng.choice((0, b.desk.chooser)); some = rng.choice((1, .9))
    for i in range(30): pokes[m.user + 0x1EC + 4 * i, 4] = int(rng.random() < some)
    for i in (14, 15, 28): pokes[m.user + 0x1EC + 4 * i, 4] = rng.choice((0, 999, 1000, 1007))
    pokes[m.user + 0x1EC + 84, 4] = rng.randrange(4); pokes[m.user + 0x50, 4] = 50; pokes[m.user + 0x58, 4] = 1
    for i in range(21): pokes[m.user + 0x24 + i, 1] = 0
@hint("Store_PointerOver")
def points(b, pokes, mine, give, rng, exact):
    m = b.m; s = b.desk.store; give("store", s); place = rng.randrange(8); keys = m.u32(m.app + 0x320); pokes[m.app + 0x970, 4] = rng.choice((2010, 2000, 2020, 0xFFFFFFFF)); pokes[s + 0x1B0, 4] = rng.randrange(4)
    pokes[keys + 0x108, 4] = m.u32(s + 0x40) + 76 + 74 * place + (346 if place < 4 else 0) + rng.choice((0, 25, 49, 25, 50, -1)); pokes[keys + 0x10C, 4] = m.u32(s + 0x44) + (206 if place < 4 else 310) + rng.choice((0, 40, 86, 87, -1))
    if rng.random() < .85: pokes.update({(s + 0x180, 4): 120, (s + 0x1A4, 1): 0, (s + 0x248, 1): 0, (s + 0x1B8, 4): 0, (s + 0x1CD, 1): 0})
    pokes[s + 0x1CC, 1] = rng.choice((0, 1)); pokes[m.user + 0x1EC + 84, 4] = rng.randrange(5); pokes[m.user + 0x58, 4] = rng.choice((0, 1, 1)); pokes[m.user + 0x50, 4] = 50; pokes[m.app + 0x9E4, 1] = rng.choice((0, 0, 1))
    for i in range(4): pokes[m.u32(s + 0x170 + 4 * i) + 0x69, 1] = int(rng.random() < .15)
@hint("SeedChooser_MouseDown")
def clicks(b, pokes, mine, give, rng, exact):
    m, d = b.m, b.desk; ready(b, pokes, rng); c = d.chooser; give("chooser", c); pokes[c + 0xD50, 4] = int(rng.random() < .15); pokes[c + 0xD54, 4] = rng.choice((100, 101, 250, 251)); pokes[m.app + 0x918, 4] = rng.choice((0, 0, 31, 31)); k = rng.choice((*range(49), 1, 9, 41, 1, 9, 41)); give("x", 30 + 53 * (k % 8)); give("y", 140 + 73 * (k // 8)); pokes[c + 0xBC + 60 * k + 0x24, 4] = rng.choice((1, 3))
    for q in d.buttons: pokes[q + 0x20, 1] = int(rng.random() < .05)
    if rng.random() < .4:
        z = rng.choice(b.places["Zombie*"]); pokes[z + 0x6C, 4] = rng.choice((0xFFFFFFFE, 0xFFFFFFFE, 1)); pokes[z + 0x24, 4] = rng.choice((0, 2, 32)); pokes[m.user + 0x50, 4] = 20; pokes[m.app + 0x918, 4] = 0; give("x", rng.randrange(300, 800, 5)); give("y", rng.randrange(120, 560, 5)); pokes[m.board + 0x30, 4] = pokes[m.board + 0x34, 4] = 0
    if rng.random() < .2: pokes[m.app + 0x918, 4] = rng.choice((31, 31, 31, 0)); k = rng.choice((41, 24, 9)); give("x", 45 + 53 * (k % 8)); give("y", 160 + 73 * (k // 8)); pokes[c + 0xBC + 60 * k + 0x24, 4] = 3; pokes[c + 0xD50, 4] = 0; pokes[c + 0xD54, 4] = 250
    if rng.random() < .2: give("x", rng.randrange(80, 540, 9)); give("y", rng.randrange(0, 90, 7))
    give("clicks", rng.choice((1, 1, 2, 3, -1, -2)))
@hint("SeedChooser_UpdateToolTip")
def tips(b, pokes, mine, give, rng, exact):
    m, d = b.m, b.desk; c = d.chooser; give("chooser", c); pokes[c + 0xD50, 4] = pokes[c + 0xD38, 4] = 0; keys = m.u32(m.app + 0x320); pokes[keys + 0x104, 1] = pokes[m.app + 0x53E, 1] = 1; pokes[d.answers["app dialog?"], 4] = 0; k = rng.randrange(49); pokes[c + 0xBC + 60 * k + 0x24, 4] = rng.choice((1, 3))
    pokes[c + 0xD48, 4] = 30 + 53 * (k % 8); pokes[c + 0xD4C, 4] = 140 + 73 * (k // 8); pokes[m.board + 0x554C, 4] = rng.randrange(6); pokes[c + 0xD44, 4] = rng.choice((0xFFFFFFFF, k)); pokes[m.app + 0x918, 4] = rng.choice((0, 0, 31, 12)); pokes[m.app + 0x9E4, 1] = rng.choice((0, 0, 1))
    for q in d.buttons: pokes[q + 0x20, 1] = int(rng.random() < .05)
    pokes[d.chooser + 0x65, 1] = int(rng.random() < .9); pokes[d.buttons[6] + 0x20, 1] = int(rng.random() < .15); pokes[m.board + 0x40, 4] = 0; pokes[c + 0xBC + 60 * k + 0x28, 4] = rng.choice((0, 6, 7))
    if rng.random() < .1: pokes[rng.choice((c + 0xD50, c + 0xD38)), 4] = 1
    if rng.random() < .1: pokes[m.app + 0x53E, 1] = 0
    pokes[c + 0xBC + 60 * 48 + 0x24, 4] = 1; pokes[c + 0xBC + 60 * 48 + 0x34, 4] = rng.choice((0xFFFFFFFF, 3)); pokes[c + 0xBC + 60 * 48 + 0x28, 4] = rng.randrange(7)
    if rng.random() < .3: pokes[c + 0xD48, 4] = 85 + 53 * rng.randrange(7) ; pokes[c + 0xD4C, 4] = 30
MENU = "Update KeyDown KeyChar MouseDown ButtonEnter ButtonPressTwice ButtonReleased Added TrackOffset".split(); SELECTOR = "PlaceButtons AddLeaves SyncPlayer SyncTrophies ShowTrophyToolTip StartAdventure NoGardenYet StartSlide SlideZombatar SlideRight SlideBack".split()
@hint(*("MainMenu_" + n for n in MENU), *("GameSelector_" + n for n in SELECTOR))
def at_menu(b, pokes, mine, give, rng, exact):
    m = b.m; menu = in_menu(b, pokes, rng); give("menu", menu); give("screen", menu); give("listener", menu + 0xA0); give("button", rng.randrange(99, 116)); give("manager", b.desk.screens[0]); give("letter", rng.choice((117, 117, 117, 65))); give("changed", rng.randrange(2)); give("track", rng.choice((0x6EE934, 0x6EEB6C, 0x6EEB78, 0x6EEA68, 0x6EEAD8)))
    k = rng.randrange(10); pokes[b.words[k] + 0x20, 4] = int.from_bytes(b"word", "little"); pokes[b.words[k] + 0x30, 4] = 4; give("key", rng.choice((48 + k, 48 + k, 48 + k, 13))); pokes[m.user + 0x120, 4] = rng.choice((0, 100, 500, 1000)); pokes[m.app + 0x94C, 4] = m.user if exact and rng.random() < .5 else pokes.get((m.app + 0x94C, 4), m.user)
    fx, fy = rng.choice(((1565, 483), (1463, 455), (1501, 439))); give("x", fx + rng.choice((0, 5, 15, 40))); give("y", fy + rng.choice((0, 5, 15, 40))); [pokes.__setitem__((a + 8, 4), f32(rng.choice((0, 0, 24)))) for a in b.desk.menu_moves[7:10]]
    block = m.u32(m.u32(m.u32(m.app + 0x940))); slot = rng.randrange(5); pokes[menu + 0xF0, 4] = m.u32(block + 0x2C * slot + 0x28) if rng.random() < .5 else rng.choice((0, 0x50001))
    if rng.random() < .2: pokes[m.user + 0x54, 4] = 0xFFF00000
    if rng.random() < .1: pokes[menu + 0xE4, 1] = 1; pokes[menu + 0xE8, 4] = 460; pokes[menu + 0x144, 4] = 0; pokes[m.app + 0x918, 4] = 0; pokes[m.user + 0x58, 4] = 0; pokes[m.app + 0x94C, 4] = m.user
@hint("MainMenu_TrackOffset")
def on_track(b, pokes, mine, give, rng, exact):
    q = rng.choice(list(b.desk.menu_buttons.values())); give("menu", in_menu(b, pokes, rng)); give("button", q); give("track", rng.choice((0x6EE934, 0x6EEB6C, 0x6EEB78, 0x6EEA68, 0x6EEAD8))); give("x", f32(rng.choice((800, 824, 1294)))); give("y", f32(rng.choice((0, 10, 434))))
@hint(*("AchievementsScreen_" + n for n in "MouseDown MouseUp MouseWheel KeyDown Update".split()))
def scrolls(b, pokes, mine, give, rng, exact):
    m = b.m; page = b.desk.page; give("page", page); in_menu(b, pokes, rng); pokes[m.app + 0x94C, 4] = m.user; pokes[m.app + 0x870, 4] = b.desk.menu; pokes[b.desk.menu + 0x20, 4] = b.desk.screens[0]; pokes[page + 0x40, 4] = 0; y = rng.choice((0, 100, 600, 595, 590, 0xFFFFFF00, -10000 & MINUS(-1), -11000 & MINUS(-1))); pokes[page + 0x44, 4] = y
    pokes.update({(page + 0x4C, 4): 12000, (page + 0xAC, 4): rng.choice((1, 0xFFFFFFFF)), (page + 0xB0, 4): rng.choice((0, 0, 1, 1, 2, 22, 30, 31)), (page + 0xB4, 4): 1, (page + 0xB8, 4): 30, (page + 0xBC, 4): rng.randrange(2), (m.app + 0xC4, 4): 600})
    for at in (page + 0xC0, 0x72C970): pokes.update({(at, 4): 100, (at + 4, 4): 200, (at + 8, 4): 50, (at + 12, 4): 60})
    give("x", rng.choice((99, 100, 120, 149, 150))); give("y", (rng.choice((199, 200, 230, 259, 260)) - (y if rng.random() < .7 else 0)) & 0xFFFFFFFF); give("turned", rng.choice((0, 1, 0xFFFFFFFF))); give("key", rng.choice((38, 40, 13)))
@hint("Intro_UpdateUpsell", "Upsell_UpdateOpening", "Upsell_ShowModeScreen")
def advert(b, pokes, mine, give, rng, exact):
    m, d = b.m, b.desk; intro = ready(b, pokes, rng); give("intro", intro); speaks(b, pokes, rng); pokes[m.app + 0x868, 4] = m.board; pokes[m.app + 0x960, 4] = d.dave; pokes[intro + 0x28, 4] = 3300; pokes[intro + 0x3C, 4] = rng.choice((0xFFFFFFFF, 3300, 3304, 3305, 3306, 3307, 3308, 3310, 3311, 3312, 3313, 3314, 3315, 3316, 3317)); pokes[intro + 0x38, 4] = rng.choice((0, 0, 1, 1, 1, 50, 91))
    pokes[m.app + 0x970, 4] = rng.choice((0xFFFFFFFF, 0xFFFFFFFF, 3305)); pokes[m.app + 0x964, 4] = rng.choice((3, 3, 4, 0, 1)); pokes[d.said, 4] = rng.randrange(9); pokes[intro + 0x44, 4] = 0; pokes[m.board + 0x164, 4] = d.buttons[2]; pokes[m.board + 0x174, 4] = intro
    pokes[intro + 8, 4] = max(0, rng.choice((10, *(m.u32(a) + e for a in (0x72CAC8, 0x732110, 0x732114, 0x732118, 0x732120) for e in (0, -5, 5)), m.u32(0x732118) - 200))); pokes[m.app + 0x918, 4] = rng.choice((71, 72)); pokes[d.music + 8, 4] = rng.choice((0xFFFFFFFF, 6, 10))
    for q in d.buttons[2:4]: pokes[q + 0x20, 1] = rng.randrange(2)
@hint("Intro_LoadStep")
def loads(b, pokes, mine, give, rng, exact):
    m = b.m; intro = ready(b, pokes, rng); give("intro", intro); pokes[m.board + 0xA4, 4] = m.app; pokes[intro, 4] = m.app; pokes[m.board + 0x174, 4] = intro; pokes[m.app + 0x94C, 4] = m.user; level(b, pokes, rng, (0, 0, 0, 0, 5, 19, 26, 30, 43, 47, 50, 51, 60, 71, 72, 71, 72)); pokes[m.board + 0x5564, 4] = rng.randrange(6); pokes[intro + 0xC, 4] = rng.choice((0, 2000)); pokes[intro + 0x28, 4] = rng.choice((0xFFFFFFFF, 201)); pokes[intro + 0x34, 1] = int(rng.random() < .1); pokes[intro + 0x40, 1] = rng.randrange(2)
    pokes[m.board + 0x557C, 4] = rng.choice((0, 1, 3, 10)); pokes[m.user + 0x1EC, 4] = rng.randrange(2); pokes[m.user + 0x24C, 4] = rng.randrange(2); pokes[m.board + 0x5568, 4] = rng.choice((pokes[m.board + 0x5568, 4],) * 3 + (51,))
    pokes[b.desk.took, 4] = rng.choice((0, 250))  # loading takes some time
    pokes[intro + 0x35, 1] = 1; pokes[b.desk.only_notes, 4] = 1  # the street is full already
    pokes.update({(a, 4): MINUS(-1) for a in (0x723B18 + 28 * k + 4 for k in range(34)) if rng.random() < .1}); pokes.update({(0x726980 + 36 * k, 4): MINUS(-1) for k in range(53) if rng.random() < .1})
    if rng.random() < .5: pokes.update({(m.board + 0x6CC + 200 * w + 4 * i, 4): rng.randrange(26) if w else (0xFFFFFFFF if i == 3 else 2) for w in range(3) for i in range(50)})
    if rng.random() < .1: pokes[m.app + 0x94C, 4] = 0
@hint("Upsell_ScenePool", "Upsell_ScenePool2", "Upsell_SceneFog", "Upsell_SceneRoof")
def shown_lawns(b, pokes, mine, give, rng, exact):
    m = b.m; intro = b.places["Intro*"][0]; give("intro", intro); pokes[m.u32(m.board) + 0x58, 4] = m.u32(b.desk.loads + 8); pokes[0x7E2E00 + 0x9C0, 4] = rng.randrange(400); pokes[m.board + 0xB0, 4] = 1024; pokes[m.board + 0xB8, 4] = 200; pokes[intro + 0x44, 4] = 0; pokes[intro, 4] = m.app; pokes[intro + 4, 4] = m.board; pokes[m.board + 0xA4, 4] = m.app; pokes[m.app + 0x918, 4] = rng.choice((71, 72)); pokes[m.app + 0x868, 4] = m.board; pokes[m.app + 0x94C, 4] = m.user
