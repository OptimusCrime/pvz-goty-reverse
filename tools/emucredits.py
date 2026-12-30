#!/usr/bin/env python3
"""For tools/emutest.py: what the functions about rectangles, packed and recoloured pictures, triangles, effects, title and credits need.

prepare() makes their records once with the level; begin() and end() put stand-ins for the framework in place for one test: each notes what reaches it.
HINTS, joined to tools/emuhints.py's, sets the states single functions ask for. Nothing here changes what is compared.
"""
import struct
from emulate import REPLACED
from emuhints import HINTS, f32, hint, of
SLOTS = REPLACED + 0x3000
import emuleft
DESKS = ("game/app_dialogs", "game/app_buttons", "game/screen_title", "game/app_frames", "game/screen_credits", "game/app_music_files", "game/app_names_days", "game/app_passed_on", "game/board_test_view")
PREFIXES = ("game/atlas_", "game/filter_", "game/triangles_")

def prepare(b):
    """Pictures with pixels, atlases, corners of triangles, a canvas, all once with the level."""
    m = b.m; b.credits = c = type("Credits", (), {})(); room = m.alloc(0x4000); seed = __import__("random").Random(7)
    c.pictures = [room + 0x80 * i for i in range(12)]; c.pixels = [m.alloc(4 * 64) for _ in range(12)]
    for i, (p, bits) in enumerate(zip(c.pictures, c.pixels)):
        m.write(p, bytes(0x6C)); m.put(p, 0x6FDDDC); m.put(p + 0x24, 1 + i % 5, 1 + i % 4); m.put(p + 0x2C, 1 + (i == 5), 1 + (i == 7)); m.put(p + 0x38, bits)
        m.put(bits, 0xFF2040A0)  # a colour: before the first one the original takes hue and strength of grey from whatever lies on its stack
        for k in range(1, 64): m.put(bits + 4 * k, seed.choice((0, 0xFFFFFFFF, 0xFF000000, 0xFF808080, 0x7F0000FF, 0x80FF00, 0x40FF0000, seed.getrandbits(32), seed.getrandbits(32))))
    c.atlas = m.alloc(0x510 * 2); c.order = [m.alloc(20 * 160) for _ in range(2)]; c.heap = c.order[0]; c.result = room + 0x700; c.numbers = room + 0x740
    c.data = room + 0x780; c.tracks = room + 0x7A0; c.frames = m.alloc(0x2C * 90); c.corners = room + 0x900; c.lists = room + 0xA00; c.batch = m.alloc(0x3C0C); c.canvas = room + 0x1000; c.target = room + 0x1100; c.table = room + 0x1200; c.screen = room + 0x1300; c.matrix = room + 0x1400
    c.nodes = [room + 0x1500 + 0x20 * i for i in range(16)]; c.answer = room + 0x1800; c.colour = room + 0x1890; c.rects = room + 0x18A0; c.floats = room + 0x1900
    c.made = m.alloc(0x6C); c.bits = m.alloc(4 << 20)
    c.loose = c.answer + 0x60; m.write(c.loose, bytes.fromhex('8B4424088B4C24048B510C3B500C0F9FC0C3'))  # an order that only looks at the height: with it several are the same
    m.write(c.answer + 0x40, b"\xdd\x05" + struct.pack("<I", c.answer + 0x50) + b"\xc3"); m.put(c.answer + 0x54, 0x3FF80000)  # how long something took: 1.5 or nothing
    m.put(c.target, c.table); m.put(c.target + 0x6C, c.screen); m.put(c.screen + 0x30, 0x6F0000); m.put(c.canvas + 4, c.target); m.put(c.matrix, 1.0, 0.0, 100.0, 0.0, 1.0, 100.0, 0.0, 0.0, 1.0)
    code = m.alloc(16); m.put(c.table + 0x38, code)
    m.replace(code, lambda x: (b.outside.append(f"software {[x.arg(i) for i in (0, 1, 2, 5, 6, 7, 8)]} {x.read(x.arg(3), 16).hex()} {x.read(x.arg(4), 16).hex()} {x.read(0x731C86, 1).hex()} {x.read(x.arg(1), 60).hex()}"), x.ret(0, 36))[1])
    told = m.alloc(16); m.put(0x6D53D4, told); m.replace(told, lambda x: (b.outside.append(f"window told {[x.arg(i) for i in range(4)]}"), x.ret(1, 16))[1])
    copy = m.alloc(16); c.copy = room + 0x1A00; m.put(c.copy, c.copy + 16); m.put(c.copy + 16, copy); m.replace(copy, lambda x: (b.outside.append(f"copy goes {x.ecx:#x} {x.arg(0)}"), x.ret(0, 4))[1])
    read = m.alloc(16); c.readable = m.alloc(0x80); m.put(c.readable + 0x68, read); m.replace(read, lambda x: (b.outside.append(f"read back {x.ecx:#x}"), x.ret(0, 0))[1])
    b.places |= {"PixelImage*": c.pictures, "AnimationAtlas*": [c.atlas], "AtlasEntry*": [c.order[0] + 20 * i for i in range(8)], "AtlasMiddle*": [c.result], "Corner*": [c.corners + 20 * i for i in range(3)], "Triangles*": [c.batch], "Effects*": [m.effects]}

    show = c.show = m.alloc(0x1B80); c.parts = [m.alloc(0x200) for _ in range(2)]; c.service = m.alloc(4); table = m.alloc(0x80); c.bar = m.alloc(0x100); c.ray = m.alloc(0x80); c.fontlike = m.alloc(4); m.put(c.service, table); c.said = m.alloc(0x1C * 4)
    def code(act): at = m.alloc(16); m.replace(at, act); return at
    say = lambda *w: b.outside.append(" ".join(map(str, w))); answer = lambda x, i: x.u32(c.answer + 4 * i)
    for at in range(0, 0x80, 4): m.put(table + at, code(lambda x, at=at: (say("service", hex(at)), x.ret(answer(x, 8 + at // 4 % 5), 0))[1]) if at in (0, 4, 0x10) else 0)
    looks = m.alloc(0x100); m.put(looks + 0x44, code(lambda x: (say("to be drawn", hex(x.ecx)), x.ret(0, 0))[1])); m.put(looks + 0x7C, code(lambda x: (say("seen", hex(x.ecx), x.arg(0) & 1), x.ret(0, 4))[1])); m.put(looks, code(lambda x: (say("deleted", hex(x.ecx), x.arg(0)), x.ret(0, 4))[1]))
    for at in (show, *c.parts): m.put(at, looks)
    font = m.alloc(0x80); m.put(c.fontlike, font); words = lambda x, at: x.read(x.u32(at + 4) if x.u32(at + 0x18) >= 16 else at + 4, x.u32(at + 0x14))
    m.put(font + 0x1C, code(lambda x: (say("width", words(x, x.arg(0))), x.ret(answer(x, 7), 4))[1])); m.put(font + 0x28, code(lambda x: (say("written", x.arg(1), x.arg(2), words(x, x.arg(3)), x.read(x.arg(4), 16).hex(), x.read(x.arg(5), 16).hex()), x.ret(0, 24))[1]))
    rays = m.alloc(0x80); m.put(c.ray, rays); m.put(rays + 0x38, code(lambda x: (say("rays", hex(x.arg(0)), x.read(x.arg(1), 120).hex(), x.arg(2), x.read(x.arg(3), 16).hex(), x.read(x.arg(4), 16).hex(), *[x.arg(i) & (0xFF if i == 8 else 0xFFFFFFFF) for i in range(5, 9)]), x.ret(0, 36))[1]))
    c.imports = {0x6D5480: code(lambda x: (say("statistics"), x.ret(answer(x, 13), 0))[1]), 0x6D5484: code(lambda x: (say("achievements"), x.ret(answer(x, 14), 0))[1]), 0x6D5488: code(lambda x: (say("calls run"), x.ret(0, 0))[1]), 0x6D548C: code(lambda x: (say("storage"), x.ret(answer(x, 15), 0))[1]), 0x6D508C: code(lambda x: x.ret(4711, 0)),
                 0x6D5088: code(lambda x: (x.put(x.arg(0), 0x89ABCDEF, 0x12), x.ret(1, 4))[1]), 0x6D5084: code(lambda x: (x.put(x.arg(0), 3579545, 0), x.ret(1, 4))[1])}
    for i, at in enumerate((0x94, 0xA0, 0x11C)): m.put(looks + at, code(lambda x, at=at, n=(1, 4, 1)[i]: (say("start", hex(at), *[x.arg(k) for k in range(n)]), x.ret(0, 4 * n))[1]))
    c.parts_of_scenery = [b"", b"Background", b"Background2", b"Background3", b"Background4"]; c.scenery = m.alloc(0x2C * 5); m.write(c.scenery, bytes(0x2C * 5)); c.stage_data = m.alloc(0x10); c.stage_tracks = m.alloc(12); m.put(c.stage_tracks, 0, 0, 0); m.put(c.stage_data, c.stage_tracks, 1, 0, 0); c.tracks_of_stage = m.alloc(0x60)
    c.loads = m.alloc(16 * 0x90); m.write(c.loads, bytes(16 * 0x90)); c.load_frames = m.alloc(0x2C * 126 * 9); m.write(c.load_frames, bytes(0x2C * 126 * 9)); c.load_tracks = m.alloc(12 * 9); [m.put(c.load_tracks + 12 * t, (0x6EDF2C, 0x6EDF34, 0x6EDF3C, c.lists + 0x300, c.lists + 0x310, c.lists + 0x320, 0x6EDF3C, 0x6EDF2C, 0x6EDF3C)[t], c.load_frames + 0x2C * 126 * t, 0) for t in range(9)]
    for i, t in enumerate((b"Words", b"Words3", b"Wolds")): m.write(c.lists + 0x300 + 16 * i, t + b"\0")
    for i, kind in enumerate((0x79, 0x7A, 0x8A)): m.put(c.loads + 16 * kind, c.load_tracks + 36 * i)
    c.shown_pictures = (0x72F3FC, 0x72F874, 0x72EB68, 0x72F0B8, 0x72F2FC, 0x72EB54, 0x72F7D8, 0x72EF58, 0x72EF00, 0x72EBB8, 0x72F4E4, 0x72F544, 0x72F850, 0x72EFC0, 0x72F2F8, 0x72F6A0, 0x72F5E4, 0x72F574, 0x72EFD0)
    c.even = m.alloc(0x200) + 0xFF & ~0xFF; c.song = m.alloc(0x60)
    b.left = emuleft.Left(b)
    b.places |= {"CreditScreen*": [show], "CreditEntry*": [0x7292A8]}

def begin(b, address, source):
    """The stand-ins for one test; the function under test itself is never one."""
    m = b.m; c = b.credits; c.there = {}
    if not source.startswith((*PREFIXES, *DESKS, "game/animation_attacher")): return
    def put(at, action):
        if at == address: return
        slot = SLOTS + 16 * len(c.there); c.there[at] = bytes(m.u.mem_read(at, 5)), m.stand_ins.get(at); m.stand_ins[at] = slot; m.of[slot] = at; m.actions[slot] = action; m.u.mem_write(at, b"\xe9" + struct.pack("<i", slot - at - 5))
    say = lambda *w: b.outside.append(" ".join(map(str, w)))
    if b.testing == "Image_FillEdges":  # the clock, and the pixels read back from the graphics card
        for at in (0x5FCC90, 0x5FCD20): put(at, lambda x: x.ret(0, 0))
        put(0x5FCD70, lambda x: None); slot = m.stand_ins[0x5FCD70]; m.actions.pop(slot); m.stand_ins[0x5FCD70] = c.answer + 0x40; m.u.mem_write(0x5FCD70, b"\xe9" + struct.pack("<i", c.answer + 0x40 - 0x5FCD70 - 5))
    if source.startswith("game/animation_attacher"):  # the library's own reading and writing of letters
        letters = lambda x, a: x.read(a, 120).split(b"\0")[0]
        def written(x): t = letters(x, x.arg(1)).replace(b"%s", letters(x, x.arg(2))); to = x.arg(0); far = c.lists + 0x200; x.write(far if len(t) > 15 else to + 4, t + b"\0"); len(t) > 15 and x.put(to + 4, far); x.put(to + 0x14, len(t), max(15, len(t))); x.ret(to, 0)
        def number(x):
            try: x.write(x.arg(2), struct.pack("<f", float(letters(x, x.arg(0))))); x.ret(1, 0)
            except ValueError: x.ret(0, 0)
        def same(x): a, z = letters(x, x.arg(0)).lower(), letters(x, x.arg(1)).lower(); x.ret(((a > z) - (a < z)) & 0xFFFFFFFF, 0)
        put(0x607010, written); put(0x6A0B5D, number); put(0x6A0DB3, same); m.u.ctl_flush_tb(); return
    if source.startswith(emuleft.SOURCES): emuleft.begin(b, put, say); m.u.ctl_flush_tb(); return
    if source.startswith(DESKS): (frames if b.testing in FRAMES or source.startswith(("game/app_frames", "game/screen_credits")) else players)(b, put, say); m.u.ctl_flush_tb(); return
    def page(x): x.put(x.ecx + 4, x.arg(0)); say("page on", hex(x.arg(0))); x.ret(x.ecx, 4)
    def drawn(x):
        """The picture's pixels onto the page, as far as both have the same size."""
        target = x.u32(x.ecx + 4); p = x.arg(0); say("draw", hex(target), hex(p), x.arg(1), x.arg(2))
        if x.read(target + 0x24, 8) == x.read(p + 0x24, 8) and x.u32(p + 0x38): x.write(x.u32(target + 0x38), x.read(x.u32(p + 0x38), 4 * x.u32(p + 0x24) * x.u32(p + 0x28)))
        x.ret(0, 12)
    put(0x69FD92, lambda x: x.ret(c.atlas if x.arg(0) == 0x508 else c.made)); put(0x68EAD7, lambda x: (say("pixels", x.arg(0)), x.ret(c.bits))[1])
    put(0x5ABDC0, lambda x: (say("picture made", hex(x.ecx)), x.write(x.ecx, bytes(0x6C)), x.ret(x.ecx, 0))[2])
    put(0x59E760, page); put(0x59E8C0, lambda x: (say("page ends"), x.ret(0))[1]); put(0x59F180, drawn); put(0x5210D0, lambda x: (say("edges", hex(x.edi)), x.ret(0))[1])
    code = c.answer + 0x40
    if address != 0x5FCD70: c.there[0x5FCD70] = bytes(m.u.mem_read(0x5FCD70, 5)), m.stand_ins.get(0x5FCD70); m.stand_ins[0x5FCD70] = SLOTS + 16 * 60; m.u.mem_write(0x5FCD70, b"\xe9" + struct.pack("<i", code - 0x5FCD75))
    put(0x571DE0, lambda x: x.ret(x.u32(c.answer))); put(0x5E0E00, lambda x: x.ret(x.u32(c.answer + 4)))
    put(0x56E240, lambda x: (say("card", hex(x.ecx), [x.arg(i) for i in (0, 1, 3, 4, 5, 6, 8)], x.arg(7), x.read(x.arg(2), 16).hex(), x.read(0x731C86, 1).hex(), x.read(x.arg(0), 60).hex()), x.ret(0, 36))[1])
    put(0x5FCC90, lambda x: (say("timer"), x.ret(x.ecx))[1]); put(0x5FCD20, lambda x: (say("timer starts"), x.ret(0))[1])
    m.u.ctl_flush_tb()
@hint("Attacher_Update", "Attacher_MatchGround")
def attachers(b, pokes, mine, give, rng, exact):
    """An animation one of whose parts asks for another one: files that are loaded, their parts, rates; something hangs there already or not."""
    m = b.m; c = b.credits; letters = lambda a: m.read(a, 80).split(b"\0")[0]; read = lambda a: pokes.get((a, 4), m.u32(a)); files = m.u32(0x731C80); datas = m.u32(0x731C78)
    if not hasattr(c, "loaded"):
        c.words = m.scratch_words = b.credits.lists + 0x100; c.loaded = {k: letters(m.u32(files + 12 * k + 4)).split(b"\\")[-1].split(b".")[0] for k in range(m.u32(0x731C7C)) if m.u32(datas + 16 * k)}
        c.parts = {k: [letters(m.u32(m.u32(datas + 16 * k) + 12 * t)) for t in range(m.u32(datas + 16 * k + 4))] for k in c.loaded}; c.walkers = [k for k, v in c.parts.items() if b"_ground" in v and b"anim_walk" in v]
    a = rng.choice([x for x in b.places["Animation*"] if m.u32(x + 0xC) and m.u32(m.u32(x + 0xC) + 4) and m.u32(x + 0x58)]); data = m.u32(a + 0xC); count = m.u32(data + 4); track = rng.randrange(count); give("animation", a); give("track", track); frames = m.u32(m.u32(data) + 12 * track + 4); total = m.u32(m.u32(data) + 12 * track + 8)
    kind = rng.choice((*c.loaded, *c.walkers * 3)); part = rng.choice([w for w in c.parts[kind] if w.startswith(b"anim_")] or [b""]); part = rng.choice((part, part, b"", b"anim_none", b"anim_none_of_this_name")); rate = rng.choice((b"", b"", b"[12]", b"[6]", b"[0]", b"[-9]", b"[7][hold]", b"[once]"))
    if rng.random() < .15: part = b"anim_walk"; rate = b""
    if kind in c.walkers and rng.random() < .7: part = b"anim_walk"; rate = rng.choice((b"", b"[12]", b"[12]", b"[8]"))
    text = b"attacher__" + rng.choice((c.loaded[kind],) * 8 + (b"Nothing", b"NothingOfThisNameAtAll")) + (b"__" + part if part else b"") + rate; text = rng.choice((text,) * 8 + (b"", b"plain"))
    if rng.random() < .03: pokes[0x731C7C, 4] = 0
    for i, w in enumerate(struct.unpack("<24I", text.ljust(96, b"\0"))): pokes[c.words + 4 * i, 4] = w
    first = rng.randrange(max(1, total)); last = rng.randrange(first, max(first + 1, total)); way = rng.choice((0.0, -3.0, -3.0, -1.0, 2.0))
    if rng.random() < .8: first, last = 0, total - 1
    see = rng.choice((1.0, 1.0, .5, 0.0, 2.0)); pokes.update({(m.u32(a + 0x58) + 0x60 * track + 0x4C + 4 * i, 4): 255 for i in range(4)}); pokes.update({(a + 0x48 + 4 * i, 4): 255 for i in range(4)})
    for i in range(total): f = frames + 0x2C * i; pokes[f + 0x28, 4] = c.words if first <= i <= last else 0; pokes[f + 0x18, 4] = 0; pokes[f + 0x1C, 4] = f32(see); pokes[f, 4] = f32(way * i)
    pokes[a + 8, 4] = f32(rng.choice((12.0, 8.0, 12.0, 0.0, -5.0))); own = m.u32(a + 0x58) + 0x60 * track + 0x40; group = rng.choice(b.places["Attachment*"]); others = [x for x in b.places["Animation*"] if x != a]; other = rng.choice(others)
    if rng.random() < .3: match = [x for x in others if m.u32(x) == kind]; other = rng.choice(match or others)
    pokes[own, 4] = rng.choice((0, m.u32(group + 0x308), m.u32(group + 0x308), m.u32(group + 0x308), 0x12340000)); pokes[group + 4, 4] = rng.choice((2, 2, 2, 1)); pokes[group, 4] = m.u32(other + 0x9C); pokes[group + 0x300, 4] = rng.choice((1, 1, 1, 2, 0))
    if b.testing == "Attacher_MatchGround":
        walkers = [x for x in others if b"_ground" in c.parts.get(m.u32(x), ())]; give("walker", rng.choice(walkers or others)); pokes[group + 0x300, 4] = 1
@hint("Effects_Update", "Effects_FreeFinished", "Effects_FreeAll")
def all_effects(b, pokes, mine, give, rng, exact):
    """Some of each kind are gone, some hang on others; trails at the end of their time, that begin again or not."""
    m = b.m; pools = [m.u32(m.effects + 4 * i) for i in range(4)]; share = rng.choice((0, .2, .5, 1)); kind = b.credits.floats; pokes[kind + 0xC, 4] = rng.randrange(2)
    links = pools[0] + (0x54 if rng.random() < .5 else 0x68); more = b.credits.nodes[0]; first = b.credits.nodes[1]
    if b.testing == "Effects_FreeAll": pokes[links + 4, 4] = first; pokes[first, 4] = more; pokes[more, 4] = 0
    for pool, size, ident, gone, hanging in ((pools[0], 0x2C, 0x28, 0x1C, 0x1D), (pools[1], 0xEC, 0xE8, 0xA4, 0xD4), (pools[2], 0xA0, 0x9C, 0x14, 0x5C), (pools[3], 0x30C, 0x308, 0x304, None)):
        for i in range(m.u32(pool + 4)):
            at = m.u32(pool) + size * i
            if not m.u32(at + ident) >> 16: continue
            pokes[at + gone, 1] = int(rng.random() < share)
            if hanging and b.testing == "Effects_Update": pokes[at + hanging, 1] = rng.choice((0, 1))
            if size == 0xEC: pokes[at + 0xAC, 4] = rng.choice((0, 5, 9, 10)); pokes[at + 0xB0, 4] = 10; pokes[at + 0xB4, 4] = kind
@hint("TitleScreen_Added", "TitleScreen_Removed", "TitleScreen_ButtonPress", "TitleScreen_ButtonReleased", "TitleScreen_MouseDown", "TitleScreen_KeyDown", "CreditScreen_Added", "CreditScreen_Removed", "CreditScreen_KeyDown", "CreditScreen_ButtonPress", "CreditScreen_ButtonReleased")
def screens(b, pokes, mine, give, rng, exact):
    """The screen is one of the desk's things: all functions of its table are noted."""
    m = b.m; screen = b.desk.screens[3]; buttons = b.testing.split("_")[1].startswith("Button"); inside = 0xA0 if "Title" in b.testing else 0; own = screen + inside * buttons; give("title", own); give("screen", own); give("manager", b.desk.screens[2]); give("button", rng.randrange(-1, 4)); give("key", rng.choice((32, 13, 27, 65, 1)))
    pokes.update({(screen + 0xB9, 1): rng.randrange(2), (screen + 0xF9, 1): rng.randrange(2), (screen + 0xDC, 4): m.app, (screen + 0xA8, 4): m.app, (m.app + 0x915, 1): rng.randrange(2), (screen + 0x104, 4): 0x3FE00000, (m.app + 0x87C, 4): rng.choice((0, b.desk.screens[1]))})
    pokes.update({(screen + at, 4): 0x1230 + at for at in (0xC4, 0xC8, 0xA4)})
    if "Title" not in b.testing: pokes[screen + 0xC0, 4] = 0x12F0; pokes[screen + 8, 4] = m.app if buttons else 0
@hint("Credits_UpdateTongue")
def tongue(b, pokes, mine, give, rng, exact):
    m = b.m; a = rng.choice([x for x in b.places["Animation*"] if m.u32(x + 0xC) and m.u32(x + 0x58)]); give("animation", a); give("time", rng.randrange(-5, 9)); pokes[a, 4] = rng.choice((0x7B, 0x7B, 5)); names = m.u32(m.u32(a + 0xC)); pokes[names + 12 * rng.randrange(max(1, m.u32(m.u32(a + 0xC) + 4))), 4] = 0x6EE014
FRAMES = {"App_UpdateFrame": ((0x41F690, "board", 0, "esi"), (0x63BE00, "program", 0, "ecx"), (0x461810, "music", 0, "eax"), (0x449D40, "effects", 4, ""), (0x4575C0, "level done", 0, "eax"), (0x470B40, "from service", 4, "")),
          "App_StartLevelOrLoad": ((0x460E10, "music off", 0, "esi"), (0x454260, "board shown", 0, "ecx"), (0x453FF0, "board gone", 0, "edi"), (0x455040, "continue?", 0, "ebx")),
          "App_PreloadForPlayer": ((0x47B660, "loaded", 8, ""),), "App_FinishJumpDialog": ((0x470430, "player saved", 4, ""),), "TitleScreen_Destruct": ((0x5500C0, "widget gone", 0, "ecx"),), "TitleScreen_Delete": ((0x5500C0, "widget gone", 0, "ecx"), (0x69FD0A, "freed", 0, "")),
          "Credits_Pause": ((0x523A20, "sound off", 0, "edi eax"), (0x461AD0, "music paused", 4, "ebx"), (0x455530, "asked", 28, "", 6), (0x454930, "closed", 0, "esi"), (0x454BF0, "menu", 0, "eax"), (0x461020, "music on", 4, "esi eax ecx")),
          "Credits_PlayScene": ((0x47B470, "freed", 0, "ecx"), (0x47C750, "new", 0, "edi", 5), (0x47B660, "loaded", 8, ""), (0x479A60, "begun", 12, "eax"), (0x47BAD0, "group", 12, ""), (0x459460, "added", 12, "eax ebx", 5)),
          "Credits_StartBlink": ((0x47C6C0, "singer", 4, "ecx", 6), (0x47B610, "blink", 12, "eax ebx", 5), (0x47B300, "part", 4, "ecx"), (0x47AFF0, "attached", 0, "esi eax edx")),
          "Credits_UpdateMusicTime": ((0x449CA0, "all freed", 4, ""), (0x438FF0, "scene", 4, "eax", 5), (0x460EE0, "tune", 16, "ebx")),
          "CreditScreen_Update": ((0x550990, "widget", 0, "ecx"), (0x5E0480, "pointer", 4, "ecx"), (0x4380D0, "step", 4, ""), (0x438FF0, "scene", 4, "eax", 5), (0x460E10, "music off", 0, "esi"), (0x461020, "music on", 4, "esi eax ecx"), (0x5CD4C0, "no late time", 4, "ecx"), (0x43A9C0, "one step", 4, ""), (0x43BDF0, "next scene", 4, "eax edi")),
          "Credits_DrawNames": ((0x59FAC0, "all of it", 0, "ecx"), (0x59FB10, "within", 16, "ecx")), "Credits_MeasureScroll": (),
          "CreditScreen_DrawFadeIn": ((0x59EA70, "colour", 4, "ecx"), (0x59EB80, "filled", 16, "ecx")), "Credits_DrawFog": ((0x59EB00, "coloured", 4, "ecx"), (0x59EA70, "colour", 4, "ecx"), (0x5A03E0, "cloud", 20, "ecx"))}
PAGE = ((0x59EB60, "smooth", 4, "ecx"), (0x59EA70, "colour", 4, "ecx"), (0x59EB80, "filled", 16, "ecx"), (0x59F180, "picture", 12, "ecx"), (0x59F900, "picture there", 12, "ecx"), (0x59E8C0, "page gone", 0, "ecx"), (0x59FBE0, "within", 16, "ecx"), (0x59FAC0, "all of it", 0, "ecx"), (0x59EB00, "coloured", 4, "ecx"), (0x47ADF0, "animation", 0, "edi esi"))
FRAMES |= {"CreditScreen_Draw": (*PAGE, (0x47AEB0, "group of the stage", 8, "ecx"), (0x526AE0, "system", 0, "edi ebx"), (0x4712B0, "water", 12, ""), (0x439470, "fog", 12, ""), (0x4397D0, "names", 4, "edi")),
           "Credits_LoadStep": ((0x460D20, "song", 0, "esi"), (0x47B660, "loaded", 8, ""), (0x4799E0, "packed", 0, "eax esi"), (0x5210D0, "edges", 0, "edi")), "Credits_WarmUpAnimation": ((0x47B660, "loaded", 8, ""), (0x47ADF0, "animation", 0, "edi esi")),
           "TitleScreen_Draw": PAGE, "TitleScreen_Update": ((0x550990, "widget", 0, "ecx"), (0x460B20, "music", 0, "ecx"), (0x5DBFE0, "loading begins", 0, "ecx"), (0x449F40, "effects", 0, "edi"), (0x459460, "added", 12, "eax ebx", 5), (0x457ED0, "to a mode", 4, "eax"), (0x454720, "menu closed", 0, "esi"), (0x454970, "games", 4, "esi"), (0x4541D0, "mode", 8, "esi"), (0x454870, "credits", 0, "esi"))}
FRAMES["Credits_Update"] = ((0x43A6E0, "blinks", 0, "edi"), (0x438FF0, "scene", 4, "eax", 5), (0x479B20, "moves on", 0, "ecx"), (0x449F40, "effects", 0, "edi"), (0x43BD00, "tongue", 8, "ecx"),
                            (0x5237C0, "sound", 4, "ecx eax"), (0x523A20, "sound off", 0, "edi eax"), (0x524840, "ends", 4, ""), (0x526BC0, "placed", 8, "edi"))
UPDATE = {"from": 0x20, "to": 0x24, "share": 0x28, "system": 0x2C, 7: 0x30, 124: 0x34, 138: 0x38}  # answers for Credits_Update, by what is asked, behind two entries of the song
def updated(b, put, say):
    """What the credits' update asks: who sings, in which row a part lies, which words come now."""
    c = b.credits; m = b.m; told = lambda x, k: x.u32(c.song + UPDATE[k])
    def row(x): name = x.read(x.arg(0), 60).split(b"\0")[0]; say("row", hex(x.ebx), name); x.ret(sum(name) % x.u32(x.u32(x.ebx + 0xC) + 4), 4)
    def words(x): x.put(x.ebx, told(x, "from")); x.put(x.edi, told(x, "to")); x.put(x.esi, told(x, "share")); x.ret(0, 0)
    put(0x47AFA0, row); put(0x438F00, words); put(0x47C6C0, lambda x: (say("inside", hex(x.ecx), x.arg(0)), x.ret(told(x, x.arg(0)), 4))[1])
    put(0x5271E0, lambda x: (say("added", hex(x.esi), *[hex(x.arg(i)) for i in range(4)]), x.ret(told(x, "system"), 16))[1])
    put(0x479EE0, lambda x: (say("state", x.arg(0)), x.write(x.eax, struct.pack("<8f", 12.5, 3, 0, 0, 1, 1, 0, 1)), x.ret(0, 4))[2])
def update_cases(b, pokes, rng, stage):
    """A moment close to a frame at which something happens."""
    c = b.credits; m = b.m; pick = rng.choice; show = c.show; f = lambda v: struct.unpack("<I", struct.pack("<f", v))[0]; moving = [a for a in b.places["Animation*"] if m.u32(a + 0xC) and m.u32(a + 0x58) and m.u32(a + 0x9C)]; systems = [p for p in b.places["Particles*"] if m.u32(p + 0x28) >> 16]
    scene = rng.randrange(4); frame = pick(({0: (*range(128, 143, 2), 136.5, 330, 336, 330, 336), 1: (111.5, 115.5, 119.5, 121.5, 123.5, 125.5, 127.5, *(131.5 + 4 * i for i in range(29)), 112, 120, 124, 188, 248, 332.75, 336, 342), 2: (65, 65, 65, *range(111, 124, 2), *range(219, 248, 4), 112, 120, 124, 255), 3: (7,)}[scene]))
    pokes[m.u32(m.u32(stage + 0xC)) + 8, 4] = 400; pokes[stage + 0x94, 4] = f(max(0, frame - rng.random()) / 399); pokes[stage + 4, 4] = f((frame + rng.random()) / 399); pokes[stage + 0x5C, 4] = rng.randrange(3) == 0
    singer, other, bubble = (rng.sample([a for a in moving if a != stage], 3)); system = pick(systems); pokes.update({(a + 8, 4): f(12.0) for a in (stage, singer, other)}); pokes.update({(show + 0xAC, 4): scene, (show + 0xB0, 4): pick((0, 48, 49, 49, 50)), (show + 0xB8, 4): pick((0, m.u32(pick(systems) + 0x28), m.u32(pick(systems) + 0x28), 0x5FFFF, m.u32(pick(systems) + 0x28) + 0x10000)), (m.app + 0x9E5, 1): rng.random() < .3, (show + 0xCC, 1): 1})
    for q in systems: pokes[q, 4] = pick((0, 0, 104, 100))
    if rng.random() < .3: pokes.update({(q + 0x28, 4): 0 for q in systems if q != system and rng.random() < .6})
    for kind in (0x55, 0x33): pokes[m.u32(0x731C90) + 0x34 * kind + 4, 4] = pick((0, f(5.0)))
    for i in (0, 1): e = c.song + 16 * i; pokes.update({(e, 4): f(100 + 3 * i + pick((0, .3, 2))), (e + 4, 4): pick((0, 1, 2, 3, 4, 4, 5, -1)) & 0xFFFFFFFF, (e + 8, 4): 100 + 90 * i, (e + 12, 4): pick((0, 1, 2, 3, 4, 5))})
    for k, v in {"from": pick((c.song,) * 5 + (0,)), "to": pick((c.song + 16,) * 5 + (0,)), "share": f(pick((0.0, .02, .5, .97, 1.0, rng.random()))), "system": system, 7: pick((singer, singer, singer, 0)), 124: other, 138: pick((bubble, bubble, 0))}.items(): pokes[c.song + UPDATE[k], 4] = v
def shown(b, put, say):
    """What the drawing of the credits and of the title asks: pages are really copied, states of the scenery come from the case."""
    c = b.credits; m = b.m; near = lambda v: "stack" if 0x0F000000 <= v < 0x0F100000 else hex(v); name = b.testing; letters = lambda x, a: x.read(a, 60).split(b"\0")[0]; answer = lambda x, i: x.u32(c.answer + 4 * i)
    text = lambda x, at: x.read(x.u32(at + 4) if x.u32(at + 0x18) >= 16 else at + 4, x.u32(at + 0x14))
    def copied(x): x.write(x.ecx, x.read(x.arg(0), 0x7C)); say("page", near(x.ecx), near(x.arg(0))); x.ret(x.ecx, 4)
    put(0x59E6C0, copied); put(0x5215C0, lambda x: (say("pictures", text(x, x.edi)), x.ret(1, 0))[1]); put(0x5DDE30, lambda x: (say("asked", hex(x.ecx), text(x, x.arg(0)), x.arg(1) & 255), x.ret(0xABCD00 | answer(x, 8), 8))[1])
    if name == "Credits_WarmUpAnimation":
        def begun(x): a = x.arg(0); say("begun", near(a), hex(x.eax), x.arg(1), x.arg(2), x.read(a + 4, 4).hex()); x.put(a + 0xC, c.stage_data); answer(x, 8) and x.put(a + 0x58, c.tracks_of_stage); x.ret(0, 12)
        put(0x479A60, begun)
    if name == "CreditScreen_Draw":
        put(0x47AFA0, lambda x: x.ret(c.parts_of_scenery.index(letters(x, x.arg(0))) if letters(x, x.arg(0)) in c.parts_of_scenery else 0, 4))
        put(0x479EE0, lambda x: (x.write(x.eax, x.read(c.scenery + 0x2C * x.ebx, 0x2C)), x.ret(0, 4))[1])
        put(0x439850, lambda x: (say("warmed", x.ecx, hex(x.arg(0))), x.ret(0, 0))[1]); put(0x4391B0, lambda x: (say("rays", hex(x.edi), x.read(x.esp + 4, 12).hex()), x.ret(0, 0))[1])
    if name == "TitleScreen_Draw": put(0x520A40, lambda x: (say("turned", hex(x.eax), hex(x.ecx), x.read(x.ebx, 16).hex(), x.read(x.arg(0), 36).hex(), *[near(x.arg(i)) for i in (1, 2, 3)]), x.ret(0, 0))[1])
    if name == "TitleScreen_Update":
        table = m.u32(m.app); put(m.u32(table + 0x1A8), lambda x: (say("title done"), x.ret(0, 0))[1]); put(m.u32(table + 0xD8), lambda x: (say("played", hex(x.arg(0))), x.ret(0, 4))[1])
        at = m.u32(table + 0x100); put(at, lambda x: None); slot = m.stand_ins[at]; m.actions.pop(slot); m.stand_ins[at] = c.answer + 0x40; m.u.mem_write(at, b"\xe9" + struct.pack("<i", c.answer + 0x40 - at - 5))
def frames(b, put, say):
    """The program's update and the credits: what they call is noted, with the answers that the case sets."""
    c = b.credits; m = b.m; answer = lambda x, i: x.u32(c.answer + 4 * i); name = b.testing; near = lambda v: "stack" if 0x0F000000 <= v < 0x0F100000 else hex(v)
    words = lambda x, at: x.read(x.u32(at + 4) if x.u32(at + 0x18) >= 16 else at + 4, x.u32(at + 0x14)); letters = lambda x, a: x.read(a, 60).split(b"\0")[0]
    def note(at, what, take, regs="", result=None):
        def act(x):
            values = [x.arg(i) for i in range(take // 4)]
            if what in ("group", "part"): values[-1 if what == "part" else 1] = 0; say(letters(x, x.arg(0 if what == "part" else 1)))
            if what == "attached": say(letters(x, x.edx))
            if what == "asked": say(*[letters(x, x.arg(i)) for i in range(2, 6)]); values[2:6] = []
            if what == "colour" and take == 4: say(x.read(x.arg(0), 16).hex()); values = []
            if what in ("music paused", "coloured", "smooth"): values[0] &= 0xFF
            if what == "water": values[2] &= 0xFF; say(x.read(x.arg(1) + 8, 8).hex())
            if what in ("picture", "picture there", "within"): say(x.read(x.ecx + 8, 8).hex())
            say(what, *map(near, values), *[near(getattr(x, r)) for r in regs.split() if not (what == "attached" and r == "edx")]); x.ret(0 if result is None else answer(x, result), 0 if what == "loaded" else take)  # that one leaves its arguments to the caller
        put(at, act)
    c.slots = {at: m.u32(at) for at in c.imports}; [m.put(at, v) for at, v in c.imports.items()]
    for row in FRAMES.get(name, ()):
        note(*row)
    if name in SHOWN: shown(b, put, say); return
    if name == "Credits_Update": updated(b, put, say)
    if name == "App_StartLevelOrLoad":
        def path(x): t = b"C:/a/long/path/of/a/level" if answer(x, 2) & 1 else b"game1_0.dat"; to = c.floats + 0x40 if len(t) > 15 else x.edx + 4; x.write(to, t + b"\0"); len(t) > 15 and x.put(x.edx + 4, to); x.put(x.edx + 0x14, len(t), max(15, len(t))); say("path", x.ecx, x.arg(0)); x.ret(x.edx, 0)
        def cloud(x): t = b"game%d_%d.dat" % (x.arg(2), x.arg(3)); to = c.floats + 0x80 if len(t) > 15 else x.arg(0) + 4; x.write(to, t + b"\0"); len(t) > 15 and x.put(x.arg(0) + 4, to); x.put(x.arg(0) + 0x14, len(t), max(15, len(t))); say("cloud name", letters(x, x.arg(1))); x.ret(x.arg(0), 0)
        put(0x45C970, path); put(0x607010, cloud); put(0x498620, lambda x: (say("from cloud", words(x, x.edi), hex(x.arg(0))), x.ret(0, 4))[1]); put(0x40C2C0, lambda x: (say("load", hex(x.ecx), words(x, x.eax)), x.ret(answer(x, 3) & 1, 0))[1])
        put(0x5D3FC0, lambda x: (say("erased", hex(x.ecx), words(x, x.arg(0))), x.ret(1, 4))[1]); put(0x5D3EC0, lambda x: (say("there?", hex(x.ecx), words(x, x.arg(0))), x.ret(answer(x, 4) & 1, 4))[1]); put(0x69FD0A, lambda x: (say("freed", hex(x.arg(0))), x.ret(0, 0))[1])
    if name == "App_PreloadForPlayer":
        def change(x, kind, what):
            say(what, kind); at = {0: c.bar + 0xC0, 1: m.app + 0x365, 2: m.app + 0x954}.get(answer(x, 2))
            if at and kind == answer(x, 3): b.pages.add(at >> 12); x.write(at, b"\1")
            x.ret(0, 0)
        put(0x45AF40, lambda x: x.ret(answer(x, 4), 0)); put(0x459360, lambda x: (say("has", x.edi), x.ret(answer(x, 5) >> x.edi % 32 & 1, 0))[1]); put(0x459990, lambda x: x.ret(answer(x, 6) & 1, 0)); put(0x46E750, lambda x: change(x, x.esi, "plant")); put(0x54B540, lambda x: change(x, x.eax + 100, "zombie"))
    if name == "App_FinishJumpDialog":
        def read(x):
            import re
            t, pattern = letters(x, x.arg(0)), letters(x, x.arg(1)); found = re.match(pattern.replace(b"%d", rb"\s*([-+]?\d+)"), t); n = 0
            if found is None and b"-" in pattern: found = re.match(pattern.split(b"-")[0].replace(b"%d", rb"\s*([-+]?\d+)"), t)  # the first number is written though the rest does not fit
            for i, v in enumerate(found.groups() if found else ()): x.put(x.arg(2 + i), int(v)); n += 1
            x.ret(n if n or t else 0xFFFFFFFF, 0)
        put(0x6A0B5D, read)
    if name.startswith("Credit"):
        if 0x5FCD70 not in c.there: put(0x5FCD70, lambda x: None); slot = m.stand_ins[0x5FCD70]; m.actions.pop(slot); m.stand_ins[0x5FCD70] = c.answer + 0x40; m.u.mem_write(0x5FCD70, b"\xe9" + struct.pack("<i", c.answer + 0x40 - 0x5FCD70 - 5))
    if "Draw" in name or "Measure" in name:
        def looked(x): t = words(x, x.edx); to = x.edi + 4 if len(t) < 16 else c.floats + 0x40; x.write(to, t + b"\0"); len(t) > 15 and x.put(x.edi + 4, to); x.put(x.edi + 0x14, len(t), max(15, len(t))); x.ret(x.edi, 0)
        put(0x527CA0, looked); put(0x5282D0, lambda x: (say("lines", near(x.arg(0)), words(x, x.arg(1)), x.read(x.arg(2), 16).hex(), hex(x.arg(3)), x.arg(4), x.arg(5) & 255, x.arg(6) & 255, *[x.arg(i) for i in range(7, 11)]), x.ret(answer(x, 6 + x.arg(4)), 0))[1]); put(0x69FD0A, lambda x: (say("freed", hex(x.arg(0))), x.ret(0, 0))[1])
@hint(*FRAMES, "Credits_DrawLeftText", "Credits_DrawRightText", "Credits_DrawLinePair", "Credits_DrawRays", "Credits_FindEntry", "Credits_SetClock")
def frame_cases(b, pokes, mine, give, rng, exact):
    m = b.m; c = b.credits; name = b.testing; r = rng.randrange; f = lambda v: struct.unpack("<I", struct.pack("<f", v))[0]; user = m.user; app = m.app; show = c.show; pick = rng.choice
    pokes.clear(); set_ = lambda i, v: pokes.__setitem__((c.answer + 4 * i, 4), v & 0xFFFFFFFF)
    for i in (13, 14, 15): set_(i, pick((0, c.service, c.service, c.service)))
    for i in (8, 9): set_(i, r(2))
    set_(12, pick((0, 1, 5, -1)))
    if name == "App_UpdateFrame":
        slow = r(2); give("app", app); pokes.update({(app + 0x53E, 1): r(2), (app + 0x53F, 1): r(2), (app + 0x868, 4): pick((0, m.board, m.board)), (0x731C3A, 1): slow, (0x731C3B, 1): r(2), (0x731C54, 4): r(5), (app + 0x56A, 1): r(2), (app + 0x940, 4): pick((0, m.u32(app + 0x940))), (0x731C85, 1): pick((0, 0, 1)), (app + 0x9E8, 1): pick((0, 0, 1)), (app + 0x94C, 4): pick((0, user, user)), (user + 0x6480, 1): r(2)})
    if name == "App_StartLevelOrLoad": give("app", app); [set_(i, r(2)) for i in (2, 3, 4)]; pokes.update({(app + 0xA14, 1): r(2), (user + 0x20, 4): pick((1, 7, 1234567890)), (app + 0x918, 4): r(72), (0x731CDC, 4): app})
    if name == "App_PreloadForPlayer":
        give("app", app); set_(2, r(6)); set_(3, pick((*range(0, 53, 3), *range(100, 134, 3)))); set_(4, pick((0, 340, 680, 2000, 9000))); set_(5, rng.getrandbits(32)); set_(6, r(2)); pokes.update({(app + 0x86C, 4): pick((0, c.bar, c.bar)), (c.bar + 0xC0, 4): pick((0, 0, 0, 1)), (app + 0x57C, 4): pick((0, 100, 5000)), (app + 0x365, 1): r(20) == 0, (app + 0x954, 1): r(20) == 0, (app + 0x94C, 4): pick((0, user, user, user, user)), (user + 0x50, 4): r(1, 51), (user + 0x1EC, 4): r(2)})
    if name == "App_FinishJumpDialog":
        d = b.desk.dialog; row = m.u32(d + 0x194); give("dialog", d); a, z = r(-1, 8), r(-1, 11); n = pick((-3, 0, 1, 5, 71, 72, 73, 99)); t = pick(("c%d" % n, "C%d" % n, f"f{a}-{z}", f"F{a}-{z}", f"f{n}", f"F{n}", f"{a}-{z}", str(n), "", "word", "f", "c")).encode().ljust(16, b"\0"); far = c.floats + 0x100; long = r(4) == 0; t = f"c{n} and more letters than fit".encode() if long else t; long and pokes.update({(far + i, 4): int.from_bytes(t.ljust(40, b"\0")[i:i + 4], "little") for i in range(0, 40, 4)})
        pokes.update({(row + 0xA8 + i, 4): int.from_bytes(t[i:i + 4], "little") for i in range(0, 16, 4)}); pokes.update({(row + 0xB8, 4): len(t.rstrip(b"\0")), (row + 0xBC, 4): 31 if long else 15, (d + 0x190, 4): app, (app + 0x94C, 4): user}); long and pokes.__setitem__((row + 0xA8, 4), far)
    if name in SHOWN: return shown_cases(b, pokes, give, rng)
    if name.startswith("TitleScreen"): give("title", show); pokes[show + 0xA4, 4] = pick((0, c.parts[0])); give("how", r(4))
    if not name.startswith("Credit"): return
    long = "Draw" not in name; stage = pick([a for a in b.places["Animation*"] if m.u32(a + 0xC) and m.u32(a + 0x58) and m.u32(a + 0x9C) and m.i32(m.u32(m.u32(a + 0xC)) + 8) > 2]); give("screen", show); scene = r(4); frames = m.u32(m.u32(m.u32(stage + 0xC)) + 8)
    pokes.update({(show + 0x48, 4): 800, (show + 0x4C, 4): 600, (show + 0xA8, 4): app, (show + 0xAC, 4): scene, (show + 0xB0, 4): pick((0, 50, 51, 75, 99, 100, 200)), (show + 0xB4, 4): m.u32(stage + 0x9C), (show + 0xBC, 4): pick((0, 1, 2, 50)), (show + 0xC0, 4): c.parts[0], (show + 0xC4, 4): c.parts[1], (show + 0xD8, 4): pick((-1, 0, 0, 1, 2, 50)) & 0xFFFFFFFF, (show + 0xDC, 4): pick((0, 1, 1, 1)),
                  (show + 0xF8, 1): r(4) == 0, (show + 0xF9, 1): r(5) == 0, (show + 0x110, 4): f(rng.uniform(-900, 600)), (show + 0x114, 4): pick((50, 400, 900)), (show + 0x118, 4): r(4), **{(q + 0x69, 1): r(3) == 0 for q in c.parts}, **{(q + 0x44, 4): 560 for q in c.parts}, (0x72EF94, 4): c.fontlike, (m.u32(app + 0x95C) + 8, 4): pick((13, 1, -1)) & 0xFFFFFFFF, (m.u32(app + 0x95C) + 0x40, 1): r(2)})
    pokes[stage + 4, 4] = f(pick((0.0, rng.random(), rng.random(), 200 / max(1, frames - 1)))); pokes[stage + 8, 4] = f(pick((7.0, 12.0, 15.0))); given = pick((0.0, 1500.25, rng.uniform(0, 170000), {0: 0, 1: 57142, 2: 112000}.get(scene, 0) + rng.uniform(0, 25000))); low, high = struct.unpack("<II", struct.pack("<d", given)); pokes[c.answer + 0x50, 4] = low; pokes[c.answer + 0x54, 4] = high
    set_(5, stage); set_(6, pick((0, stage)) if name == "Credits_StartBlink" else pick((1000, 1001)) if name == "Credits_Pause" else r(10, 60)); set_(7, r(10, 60)); give("scene", r(5) if name == "Credits_UpdateMusicTime" else scene)
    if name == "Credits_PlayScene": give("scene", r(1, 4)); r(4) == 0 and pokes.__setitem__((show + 0xB4, 4), 0); r(9) == 0 and scene_without(pokes, give, app); r(4) == 0 and pokes.__setitem__((show + 0xB4, 4), pick((0x5FFFF, m.u32(stage + 0x9C) + 0x10000)))
    if name == "Credits_UpdateMusicTime": give("frame", f(pick((0.0, float(pick((60, 64, 124, 128, 144, 188, 216, 240, 248, 272, 304, 320, 340, 368, 400))) + pick((-1, 0, 0, 1)), rng.uniform(0, 420)))))
    if name == "Credits_StartBlink": pokes[m.u32(m.u32(stage + 0xC)) + 8, 4] = pick((800, 1100, frames))
    if name == "Credits_FindEntry": give("from", c.said); give("to", c.said + 4); give("share", c.said + 8); r(3) == 0 and pokes.__setitem__((stage + 4, 4), f(pick((0.0, 1 / frames, 1.0, 900 / frames, -0.1))))
    if name == "Credits_Update": update_cases(b, pokes, rng, stage)
    if name == "Credits_SetClock": give("timer", show + 0xE0); give("milliseconds", r(-10, 200000))
    if name.startswith("Credits_DrawL") or name.startswith("Credits_DrawRight"):
        for i, what in enumerate(("what", "who", "text")): at = c.said + 0x1C * i; t = pick((b"^Head", b"^A heading of many letters", b"Somebody", b"", b"A name longer than fifteen")); far = c.floats + 0x100 + 0x40 * i; to = far if len(t) > 15 else at + 4; pokes.update({(to + k, 4): int.from_bytes(t.ljust(32, b"\0")[k:k + 4], "little") for k in range(0, 32 if to == far else 16, 4)}); (to == far) and pokes.__setitem__((at + 4, 4), far); pokes[at + 0x14, 4] = len(t); pokes[at + 0x18, 4] = 31 if to == far else 15; give(what, at)
    if name in ("Credits_DrawRays", "Credits_DrawFog"): pokes[m.u32(app + 0x3A0) + 0x38, 1] = r(2); pokes[0x731CDC, 4] = app
    if name == "Credits_DrawRays": give("g", c.canvas); pokes[c.canvas + 4, 4] = c.ray; give("angle", f(rng.uniform(-7, 7)))
    if name == "Credits_DrawFog": give("strength", f(rng.random()))
@hint("Zombie_DrawFlag540860")
def _(b, pokes, mine, give, rng, exact):
    if rng.random() < .7: give("place", b.credits.even); pokes.update({(b.credits.even + 4 * i, 4): v & 0xFFFFFFFF for i, v in enumerate((3, 4, 5, 0, 0, 0, rng.choice((0xC3480000, 0x41200000))))})
SHOWN = ("CreditScreen_Draw", "Credits_LoadStep", "Credits_WarmUpAnimation", "TitleScreen_Draw", "TitleScreen_Update")
def shown_cases(b, pokes, give, rng):
    m = b.m; c = b.credits; name = b.testing; pick = rng.choice; f = lambda v: struct.unpack("<I", struct.pack("<f", v))[0]; at = c.show; app = m.app; stage = pick([a for a in b.places["Animation*"] if m.u32(a + 0xC) and m.u32(a + 0x9C)]); give("g", c.canvas); give("screen", at); give("title", at)
    pokes.update({(at + 0x48, 4): pick((800, 801)), (at + 0x4C, 4): pick((600, 601)), (c.answer + 0x20, 4): rng.randrange(2), (0x731CDC, 4): app, (c.canvas + 8, 4): f(pick((0.0, 12.5))), (c.answer + 0x14, 4): stage})
    pokes.update({(p + 0x24 + 4 * i, 4): 40 + 7 * i for p in c.pictures for i in range(2)})
    c.ones = [c.pictures[i] for i in (0, 1, 2)]
    for i, v in enumerate(c.shown_pictures): pokes[v, 4] = c.pictures[i % 12]
    for p in b.places["Particles*"]: pokes[p + 0x1C, 1] = rng.random() < .3; pokes[p + 0x1D, 1] = rng.random() < .3
    if name.startswith("Credit"):
        pokes.update({(at + 0x108, 1): rng.random() < .9, (at + 0xDC, 4): pick((0, 1, 1, 2, 3)), (at + 0xA8, 4): app, (at + 0xAC, 4): pick((0, 1, 1, 1, 2, 2, 3)), (at + 0xB4, 4): m.u32(stage + 0x9C), (at + 0xCC, 1): rng.randrange(2), (at + 0xD0, 4): f(30.5), (at + 0xD4, 4): f(-7.25)})
        whole = pick((401, 401, 397, 390, 383, 371)); unit = struct.unpack("<f", struct.pack("<f", 1 / (whole - 1)))[0]; pokes[stage + 0xC, 4] = c.stage_data; pokes[c.stage_tracks + 8, 4] = whole; now = pick((0, 50, 122, 124, 126, 150, 188, 190, 200, 205, 216, 217.5, 219, 230, 248, 250, 267, 269, 300, 306, 330, 338, 340, 395)); pokes[stage + 4, 4] = f(pick((now / (whole - 1),) * 6 + (189 * unit, 249 * unit))); pokes[stage + 8, 4] = f(pick((7.0, 12.0)))
        for i in range(5):
            s = c.scenery + 0x2C * i; pokes.update({(s, 4): f(rng.uniform(-300, 700)), (s + 4, 4): f(rng.uniform(-300, 500)), (s + 0x18, 4): f(pick((-1.0, 0.0, 0.0, 1.0))), (s + 0x20, 4): pick(c.pictures)})
        give("kind", rng.randrange(0x90))
    if name in ("CreditScreen_Draw", "TitleScreen_Draw") and rng.random() < .15: pool = m.u32(m.u32(app + 0x940) + (8 if name[0] == "T" else 0)); pokes[(m.u32(pool) if name[0] == "C" else pool) + 4, 4] = 0
    if name == "CreditScreen_Draw": pool = m.u32(m.u32(m.u32(app + 0x940))); size = m.u32(m.u32(m.u32(app + 0x940)) + 4); pokes.update({(pool + 0x2C * i + 0x28, 4): 0 for i in range(size) if rng.random() < .5})
    if name in ("Credits_LoadStep", "Credits_WarmUpAnimation"):
        pokes[0x731C78, 4] = c.loads
        few = rng.sample(range(0x90), 5) if rng.random() < .7 else range(0x90)  # one picture serves all, and its edges are filled once
        for i in range(0x90): pokes[c.loads + 16 * i + 12, 4] = pick((0, c.atlas, c.atlas)) if i in few else 0; pokes[c.loads + 16 * i + 4, 4] = pick((0, 1, 3, 3)) if i in (0x79, 0x7A, 0x8A) else 0
        for t in range(9): pokes[c.load_tracks + 12 * t + 8, 4] = pick((0, 3, 126, 126))
        for t in range(0, 9 * 126, 5): pokes[c.load_frames + 0x2C * t + 0x24, 4] = pick((0, 77))
        pokes[c.atlas + 0x504, 4] = c.pictures[0]; pokes[c.pictures[0] + 0x44, 4] = pick((0x1000, 0x1003, 3))
    if name.startswith("Title"):
        whole = pick((314.0, 314.0, 100.0)); state = pick((0, 1, 1, 2, 2, 3, 3, 3, 3, 3)) if "Draw" in name else pick((0, 1, 2, 3, 3, 3, 3, 3, 3)); length = pick((100, 150, 200)); marks = [whole * k for k in (.11, .32, .54, .72, .906)]; speed = pick((.2, 1.0, 5.0, 40.0)); ready = rng.randrange(2)
        now = pick((0.0, whole, rng.uniform(0, whole), pick(marks) - speed / 2, whole * .99, whole + 1)); progress = pick((0.0, 1e-7, .5, .92, 1.0, rng.random())); start = c.parts[0]; low, high = struct.unpack("<II", struct.pack("<d", progress)); pokes[c.answer + 0x50, 4] = low; pokes[c.answer + 0x54, 4] = high
        pokes.update({(at + 0xA4, 4): start, (at + 0xA8, 4): f(now), (at + 0xAC, 4): f(whole), (at + 0xB0, 4): f(speed), (at + 0xB4, 4): f(pick((0.0, .3))), (at + 0xB8, 1): 0, (at + 0xB9, 1): ready, (at + 0xBC, 4): pick((0, 5, 300, 5000)), (at + 0xC0, 4): pick((0, 0, 0, *b"ZMSCUIPRTTTX")),
                      (at + 0xC6, 1): rng.random() < .9, (at + 0xC7, 1): rng.random() < .25, (at + 0xC8, 4): f(pick((0.0, progress, .6))), (at + 0xCC, 4): state, (at + 0xD0, 4): pick((0, 0, 1, 1, 5, 11, 12, 40, 55, 61, 80, length - 10, length - 45, length)), (at + 0xD4, 4): length, (at + 0xD8, 1): rng.randrange(2), (at + 0xD9, 1): rng.random() < .85, (at + 0xDC, 4): app,
                      (app + 0x365, 1): rng.random() < .1, (app + 0x56A, 1): rng.randrange(2), (app + 0x915, 1): rng.random() < .3, (app + 0x94C, 4): pick((0, m.user)), (start + 0x40, 4): 240, (start + 0x44, 4): 534, (start + 0x4C, 4): 50, (start + 0xB8, 4): 0, (start + 0xBC, 4): 15, (start + 0xA8, 4): 0})
def scene_without(pokes, give, app): pokes[app + 0x940, 4] = 0; give("scene", 2)  # only scene 1 asks the effects again
def players(b, put, say):
    """Dialogs and the list of players: a name is made of real letters, everything else only noted, with the answers that the case sets."""
    c = b.credits; answer = lambda x, i: x.u32(c.answer + 4 * i)
    if b.testing.startswith(("TitleScreen", "CreditScreen")):
        put(0x54D270, lambda x: (say("added", hex(x.ecx), hex(x.arg(0))), x.ret(0, 4))[1]); put(0x54D330, lambda x: (say("removed", hex(x.ecx), hex(x.arg(0))), x.ret(0, 4))[1]); put(0x43C210, lambda x: (say("pause", hex(x.arg(0))), x.ret(0, 4))[1])
        put(b.m.u32(b.m.u32(b.m.app) + 0xF0), lambda x: (say("volume", x.arg(0), x.arg(1)), x.ret(0, 8))[1])
        put(0x454BF0, lambda x: (say("leave", hex(x.eax)), x.ret(0, 0))[1]); put(0x454870, lambda x: (say("credits again", hex(x.esi)), x.ret(0, 0))[1])
        return
    def words(x, at): return x.read(x.u32(at + 4) if x.u32(at + 0x18) >= 16 else at + 4, x.u32(at + 0x14))
    def make(x, at, n):
        t = (b"", b"Ann", b"Somebody", b"A name longer than fifteen")[n & 3]; to = at + 4 if len(t) < 16 else c.floats + 0x20 + 0x20 * (n >> 2); x.write(to, t + b"\0"); x.put(at + 0x14, len(t), 15)
        if len(t) > 15: x.put(at + 4, to, *(0,) * 3); x.put(at + 0x18, 31)
    put(0x536040, lambda x: (say("terms dialog", hex(x.arg(1))), x.ret(b.desk.dialog, 8))[1])
    put(0x463940, lambda x: (say("name dialog", hex(x.arg(1)), x.arg(2) & 1), x.ret(b.desk.dialog, 12))[1]); put(0x463D20, lambda x: (say("name", hex(x.arg(0))), make(x, x.arg(1), answer(x, 2)), x.ret(x.arg(1), 8))[2])
    put(0x52B650, lambda x: (say("chosen", hex(x.ecx)), make(x, x.esi, answer(x, 3) + 4), x.ret(x.esi, 0))[2]); put(0x473040, lambda x: (say("new player", hex(x.edi), words(x, x.arg(0))), x.ret(answer(x, 4), 4))[1])
    put(0x472E20, lambda x: (say("by name", hex(x.arg(0)), words(x, x.arg(1))), x.ret(answer(x, 5), 8))[1]); put(0x472800, lambda x: (say("list saved", hex(x.arg(0))), x.ret(1, 4))[1]); put(0x470430, lambda x: (say("player saved", hex(x.arg(0))), x.ret(1, 4))[1])
    put(0x472B00, lambda x: (say("deleted", hex(x.ebx), words(x, x.eax)), x.ret(1, 0))[1]); put(0x472B50, lambda x: (say("renamed", hex(x.edx), words(x, x.ecx), words(x, x.arg(0))), x.ret(answer(x, 6), 4))[1])
    put(0x471D30, lambda x: (say("first", hex(x.esi)), x.ret(answer(x, 7), 0))[1]); put(0x52B6B0, lambda x: (say("row gone", hex(x.edi)), x.ret(0, 0))[1]); put(0x44EB90, lambda x: (say("menu", hex(x.ecx), x.arg(0) & 1), x.ret(0, 4))[1])
    if b.testing == "GameApp_ButtonReleased":  # what each button starts is proven by itself
        for at, name, take, reg in ((0x454630, "main menu", 0, "ecx"), (0x456700, "options", 0, "esi"), (0x41F4D0, "sun", 0, "eax"), (0x40C110, "save", 4, None), (0x454BF0, "leave", 0, "eax"), (0x4559A0, "select", 4, "edi"), (0x455B30, "new", 4, "ecx"), (0x456010, "delete", 8, None), (0x456330, "rename", 4, "edi"),
                                    (0x456560, "back", 0, "edi"), (0x4565A0, "again", 0, "ecx"), (0x4550E0, "face", 0, "esi"), (0x455120, "read", 0, "esi"), (0x455160, "cloud", 0, "ebx"), (0x433990, "jump", 4, None), (0x460E10, "music", 0, "esi"), (0x4541D0, "start", 8, "esi")):
            put(at, lambda x, name=name, take=take, reg=reg: (say(name, reg and hex(getattr(x, reg)), [x.arg(i) & (0xFFFFFFFF if i == 0 and take == 8 or name in ("save", "jump") else 0xFF) for i in range(take // 4)]), x.ret(answer(x, 6), take))[1])
@hint("App_FinishUserDialog", "App_DeleteUser", "App_RenameUser", "App_AskDeleteUser", "App_ShowRenameUserDialog", "GameApp_ButtonReleased", "App_AskQuit", "App_ShowCreateUserDialog", "App_AskCloudUpload", "App_AskLeaveGame", "GameApp_ShowAvatarTermsDialog")
def dialogs(b, pokes, mine, give, rng, exact):
    m = b.m; c = b.credits; d = b.desk; user = m.user; dialog = d.dialog; pokes[d.answers["app dialog?"], 4] = rng.choice((dialog, dialog, dialog, dialog, 0)); pokes[d.which, 4] = rng.choice((0, 0, 0, 29, 32)); give("accepted", rng.choice((0, 1, 1)))
    pokes.update({(c.answer + 4 * i, 4): v for i, v in {2: rng.choice((0, 1, 2, 3)), 3: rng.choice((0, 1, 2, 3)), 4: rng.choice((0, user)), 5: rng.choice((0, user, user)), 6: rng.randrange(2), 7: rng.choice((0, user))}.items()}); pokes[m.app + 0x94C, 4] = rng.choice((user, user, 0)); pokes[m.app + 0x870, 4] = rng.choice((0, d.screens[0]))
    pokes.update({(dialog + 0x48, 4): rng.choice((300, 401, 900)), (dialog + 0x4C, 4): rng.choice((200, 301, 700)), (m.app + 0xA14, 1): 0, (m.app + 0x374, 4): 77}); rows = m.u32(dialog + 0x194); pokes[rows + 0xFC, 4] = rng.randrange(4); pokes[dialog + 0x1A0, 4] = rng.randrange(4); give("name", rng.choice(d.texts))
    pokes[d.answers["ask"], 4] = dialog; made = m.u32(d.answers["new BaseDialog"]); parts = m.u32(dialog + 0x180); pokes.update({(q + 0x17C + 4 * i, 4): v for q in (dialog, made) for i, v in enumerate((parts, m.u32(dialog + 0x184)))}); pokes.update({(q + 0xA4 + 0x18, 4): 15 for q in (parts, m.u32(dialog + 0x184))})
    n = rng.choice((*range(57), 20008, 10008, 30000, 5, 6, 29, 35, 35, 1000)); give("button", rng.choice((2000, 3000, 2000, 3000, 1000, 4000, -3000)) + n)
def end(b):
    m = b.m; c = b.credits
    for at, (code, before) in c.there.items():
        m.u.mem_write(at, code); m.stand_ins.pop(at)
        if before is not None: m.stand_ins[at] = before
        body = b.dll.bodies.get(at)
        if body: from emutest import AT; m.u.mem_write(body, bytes(b.dll.image[body - AT:body - AT + 5]))
    [m.put(at, v) for at, v in getattr(c, "slots", {}).items()]; c.slots = {}
    c.there = {}; m.u.ctl_flush_tb()

@hint("Rect_Contains", "Rect_NearCircle", "Rect_Intersection", "Rect_Overlap", "Rect_OverlapX", "Rect_Copy")
def rectangles(b, pokes, mine, give, rng, exact):
    r = b.credits.rects; give("rect", r); give("a", r); give("b", r + 16); give("shared", r + 32); give("from", r + 16)
    for i in range(2): pokes.update({(r + 16 * i + 4 * k, 4): rng.choice((0, 5, 10, 20, 30, rng.randrange(60))) for k in range(4)})
    give("x", rng.randrange(-20, 90)); give("y", rng.randrange(-20, 90)); give("radius", rng.randrange(40))

def entries(b, pokes, rng, at, count, few=False):
    same = rng.choice((1, 1, 4, 50))  # some pictures are in it twice
    for i in range(count): pokes.update({(at + 20 * i + 4 * k, 4): v for k, v in enumerate((i, 7, rng.randrange(1, 4 if few else 60), rng.randrange(1, 4 if few else 60), i // same))})
def in_order(b, pokes, rng, at, count, heap=False):
    """Entries that are in order already, or a heap, whose first one is the last in order."""
    rows = sorted(((rng.randrange(1, 9), rng.randrange(1, 9)) for _ in range(count)), reverse=not heap)
    for i, (h, w) in enumerate(rows): pokes.update({(at + 20 * i + 4 * k, 4): v for k, v in enumerate((i, 7, w, h, i // 3))})
@hint("Atlas_Sort", "Atlas_SortPartition", "Atlas_SortMedian", "Atlas_SortMakeHeap", "Atlas_SortHeap", "Atlas_SortInsertion", "Atlas_SortSiftUp", "Atlas_SortSiftDown", "Atlas_SortPopHeap", "Atlas_SortSwap", "Atlas_SortMoveBack", "Atlas_Compare")
def sorting(b, pokes, mine, give, rng, exact):
    c = b.credits; n = rng.choice((1, 2, 3, 5, 9, 20, 32, 33, 34, 41, 42, 50, 80, 130)); a = c.order[0]; e = a + 20 * n; (in_order if rng.random() < .3 else entries)(b, pokes, rng, a, n + 1, **({"heap": rng.random() < .5} if 0 else {})); few = rng.random() < .4
    if few: entries(b, pokes, rng, a, n + 1, True)
    elif rng.random() < .4: in_order(b, pokes, rng, a, n + 1, True)
    pick = lambda: a + 20 * rng.randrange(n); give("first", a); give("end", e); give("last", e - 20); give("middle", a + 20 * (n // 2)); give("before", rng.choice((0x4782A0, c.loose))); give("depth", rng.choice((n, n, n, 0, 1, 2, 3, 6))); give("result", c.result); give("a", pick()); give("b", pick()); give("newEnd", e + 20)
    if rng.random() < .2: give("end", a) if b.testing == "Atlas_SortMoveBack" else None
    give("heap", a); give("count", n); give("top", rng.choice((0, 0, 0, 1, n // 2))); give("place", rng.randrange(n)); give("hole", rng.choice((0, 0, rng.randrange(n)))); [give(k, rng.randrange(1, 10)) for k in ("x", "y", "width", "height", "picture")]
    if b.testing == "Atlas_SortPopHeap": give("end", a + 20 * (n - 1)); give("result", a + 20 * (n - 1))
@hint("Atlas_ChooseWidth", "Atlas_Fits", "Atlas_FindPlace", "Atlas_Arrange", "Atlas_Clear", "Atlas_NewPicture")
def packing(b, pokes, mine, give, rng, exact):
    c = b.credits; a = c.atlas; n = rng.choice((0, 1, 2, 5, 12, 40, 63)); size = rng.choice((8, 30, 250, 2100)); entries(b, pokes, rng, a, 64); pokes[a + 0x500, 4] = n; give("entries", a); give("entry", a + 20 * n); give("count", n); give("width", rng.choice((16, 64, 64, 128, 256, 2048))); give("height", c.numbers + 4); give("place", c.rects)
    for i in range(64): pokes.update({(a + 20 * i, 4): rng.randrange(1, 100), (a + 20 * i + 4, 4): rng.randrange(1, 100), (a + 20 * i + 8, 4): rng.randrange(1, size), (a + 20 * i + 12, 4): rng.randrange(1, size)})
    pokes.update({(c.rects + 4 * k, 4): v for k, v in enumerate((rng.randrange(120), rng.randrange(120), rng.randrange(1, 40), rng.randrange(1, 40)))})
    if b.testing == "Atlas_Arrange": give("width", c.numbers)
    if b.testing == "Atlas_NewPicture": give("width", rng.randrange(1, 40)); give("height", rng.randrange(1, 40))
@hint("AnimationAtlas_Build", "Animation_EnsureAtlas")
def atlas_of(b, pokes, mine, give, rng, exact):
    c = b.credits; give("atlas", c.atlas); give("data", c.data); tracks = rng.randrange(4); pokes.update({(c.atlas + 4 * i, 4): 0 for i in range(0x142)}); pokes.update({(c.data, 4): c.tracks, (c.data + 4, 4): tracks, (c.data + 12, 4): rng.choice((0, 0, 0, 0, 5)) if b.testing != "AnimationAtlas_Build" else 0})
    for t in range(3):
        pokes.update({(c.tracks + 12 * t, 4): 0, (c.tracks + 12 * t + 4, 4): c.frames + 0x2C * 30 * t, (c.tracks + 12 * t + 8, 4): rng.choice((0, 3, 12))})
        for i in range(12): pokes[c.frames + 0x2C * (30 * t + i) + 0x20, 4] = rng.choice((0, 7, *c.pictures, *c.pictures))
    for p in c.pictures: pokes.update({(p + 0x24, 4): rng.choice((3, 20, 60, 9, 30, 41, 12, 254, 255)), (p + 0x28, 4): rng.choice((3, 20, 60, 5, 30, 17, 44, 254, 255)), (p + 0x2C, 4): rng.choice((1, 1, 1, 2)), (p + 0x30, 4): rng.choice((1, 1, 1, 2)), (p + 0x38, 4): 0})
    pokes[c.answer + 0x54, 4] = rng.choice((0, 0x3FF80000))
    if b.testing == "Animation_EnsureAtlas": k = rng.randrange(144); give("kind", k); pokes[b.m.u32(0x731C80) + 12 * k + 8, 4] = rng.choice((0, 0, 1, 2))
@hint("Filter_ToHsl", "Filter_FromHsl")
def hues(b, pokes, mine, give, rng, exact):
    c = b.credits; part = lambda: rng.choice((0.0, 1.0, .5, .25, rng.random(), rng.random())); red, green, blue = part(), part(), part()
    if rng.random() < .3: green = red
    if rng.random() < .3: blue = rng.choice((red, green))
    if b.testing == "Filter_ToHsl": give("red", f32(red)); give("green", f32(green)); give("blue", f32(blue)); give("hue", c.floats); give("strength", c.floats + 4); give("lightness", c.floats + 8)
    else: give("hue", f32(rng.choice((-.1, 1.2, rng.random(), rng.random(), rng.random())))); give("strength", f32(part())); give("lightness", f32(part())); give("red", c.floats); give("green", c.floats + 4); give("blue", c.floats + 8)
@hint("Filter_ChangeHsl", "Filter_AllWhite", "Filter_MakeImage", "Filter_GetPicture", "Filter_FreeCopies")
def coloured(b, pokes, mine, give, rng, exact):
    c = b.credits; p = rng.choice(c.pictures); give("picture", p); give("from", p); give("kind", rng.randrange(4) if b.testing == "Filter_MakeImage" else rng.randrange(3)); give("lighter", f32(rng.choice((1.8, 1.2, 1.0, .5, 3.0, -1.0)))); give("stronger", f32(rng.choice((.2, .3, 1.0, 2.0, 5.0))))
    if rng.random() < .1: pokes[p + rng.choice((0x24, 0x28)), 4] = 0
    for kind in range(3):  # each map a search tree over some of the pictures
        at = 0x732640 + 32 * kind; head = c.nodes[5 * kind]; nodes = c.nodes[5 * kind + 1:5 * kind + 5]; keys = sorted(rng.sample(c.pictures, 4)); shape = rng.choice(((), ((0, None, None),), ((1, 0, 2), (0, None, None), (2, None, None)), ((2, 1, 3), (1, 0, None), (0, None, None), (3, None, None)), ((0, None, 2), (2, 1, None), (1, None, None)), ((0, None, 1), (1, None, 2), (2, None, 3), (3, None, None)), ((3, 0, None), (0, None, 1), (1, None, 2), (2, None, None)))); parent = {}
        for n, left, right in shape:
            for k in (left, right):
                if k is not None: parent[k] = nodes[n]
        for n, left, right in shape: q = nodes[n]; pokes.update({(q, 4): head if left is None else nodes[left], (q + 4, 4): parent.get(n, head), (q + 8, 4): head if right is None else nodes[right], (q + 12, 4): keys[n], (q + 16, 4): rng.choice((c.copy, c.copy, 0)) if b.testing == "Filter_FreeCopies" else c.pictures[n], (q + 20, 1): 1, (q + 21, 1): 0})
        used = [n for n, _, _ in shape]; pokes.update({(head, 4): nodes[min(used)] if used else head, (head + 4, 4): nodes[shape[0][0]] if used else head, (head + 8, 4): nodes[max(used)] if used else head, (head + 20, 1): 1, (head + 21, 1): 1, (at, 4): at, (at + 0x18, 4): head, (at + 0x1C, 4): len(used)})

def corner(rng, near=(100, 100)): return [rng.choice((rng.uniform(-60, 60), rng.uniform(-150, 900), 0.0)) + near[0], rng.choice((rng.uniform(-60, 60), rng.uniform(-150, 900), 0.0)) + near[1], rng.random(), rng.random(), rng.getrandbits(32)]
@hint("Triangles_CutAtX", "Triangles_CutAtY", "Triangles_ClipLeft", "Triangles_ClipRight", "Triangles_ClipTop", "Triangles_ClipBottom", "Triangles_ClipAll")
def corners(b, pokes, mine, give, rng, exact):
    c = b.credits; n = rng.choice((3, 3, 4, 5, 0))
    for i in range(6): pokes.update({(c.corners + 20 * i + 4 * k, 4): f32(v) if isinstance(v, float) else v for k, v in enumerate(corner(rng))})
    pokes.update({(c.lists + 4 * i, 4): c.corners + 20 * i if i < n else 0 for i in range(8)}); pokes[0x731C4C, 4] = rng.randrange(5); give("in", c.lists); give("out", c.lists + 0x80); give("at", f32(rng.choice((100.0, 80.0, 130.0, 500.0)))); give("a", c.corners); give("b", c.corners + 20)
    if b.testing.startswith("Triangles_Cut"): give("out", c.corners + 40)
    give("triangle", c.corners); left, top = rng.uniform(-100, 200), rng.uniform(-100, 200); give("left", f32(left)); give("top", f32(top)); give("right", f32(left + rng.choice((10, 100, 800)))); give("bottom", f32(top + rng.choice((10, 100, 600))))
@hint("Triangles_DrawAll", "Triangles_AddPicture")
def batches(b, pokes, mine, give, rng, exact):
    c = b.credits; p = rng.choice(c.pictures); t = c.batch; give("triangles", t); give("g", c.canvas); give("picture", p); mode = rng.randrange(2); give("mode", mode); pokes.update({(t, 4): rng.choice((p, p, p, c.pictures[0], 0)), (t + 0x3C04, 4): rng.choice((0, 1, 2, 100, 252, 253, 254, 255, 256)), (t + 0x3C08, 4): rng.choice((mode, mode, 1 - mode))})
    pokes.update({(c.answer, 4): rng.randrange(2), (c.answer + 4, 4): rng.randrange(2), (c.canvas + 0x4B, 1): rng.randrange(2), (p + 0x44, 4): rng.choice((0, 0x1000, 0x1200, 0x200))}); give("matrix", c.matrix); give("part", c.rects); give("clip", c.rects + 16); give("colour", c.colour)
    pokes.update({(c.rects + 4 * k, 4): v for k, v in enumerate((rng.randrange(20), rng.randrange(20), rng.randrange(1, 90), rng.randrange(1, 90), *rng.choice(((0, 0, 800, 600), (0, 0, 800, 600), (0, 0, 800, 500), (0, 0, 700, 600), (0, 10, 800, 600), (10, 0, 800, 600), (80, 70, 60, 70), *((100 - rng.randrange(60), 100 - rng.randrange(60), rng.randrange(20, 120), rng.randrange(20, 120)) for _ in range(5))))))}); pokes.update({(c.colour + 4 * k, 4): rng.randrange(256) for k in range(4)})
    turn = rng.choice((0.0, 0.0, .5, 1.0, rng.uniform(-1, 1), rng.uniform(-1, 1))); pokes.update({(c.matrix + 4 * k, 4): f32(v) for k, v in enumerate((rng.choice((1.0, 1.0, -1.0, .5)), turn, rng.choice((100.0, 100.0, 0.0, 780.0, 140.0, 90.0)), rng.choice((-turn, turn)), rng.choice((1.0, 1.0, -1.0, .5)), rng.choice((100.0, 100.0, 0.0, 590.0, 140.0, 80.0)), 0.0, 0.0, 1.0))})
