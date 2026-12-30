#!/usr/bin/env python3
"""For tools/emutest.py: what the functions about rectangles, packed and recoloured pictures, triangles, effects, title and credits need.

prepare() makes their records once with the level; begin() and end() put stand-ins for the framework in place for one test: each notes what reaches it.
HINTS, joined to tools/emuhints.py's, sets the states single functions ask for. Nothing here changes what is compared.
"""
import struct
from emulate import REPLACED
from emuhints import HINTS, f32, hint, of
SLOTS = REPLACED + 0x3000
DESKS = ("game/app_dialogs", "game/app_buttons", "game/screen_title")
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
    b.places |= {"PixelImage*": c.pictures, "AnimationAtlas*": [c.atlas], "AtlasEntry*": [c.order[0] + 20 * i for i in range(8)], "AtlasMiddle*": [c.result], "Corner*": [c.corners + 20 * i for i in range(3)], "Triangles*": [c.batch], "Effects*": [m.effects]}

def begin(b, address, source):
    """The stand-ins for one test; the function under test itself is never one."""
    m = b.m; c = b.credits; c.there = {}
    if not source.startswith((*PREFIXES, *DESKS, "game/animation_attacher")): return
    def put(at, action):
        if at == address: return
        slot = SLOTS + 16 * len(c.there); c.there[at] = bytes(m.u.mem_read(at, 5)), m.stand_ins.get(at); m.stand_ins[at] = slot; m.of[slot] = at; m.actions[slot] = action; m.u.mem_write(at, b"\xe9" + struct.pack("<i", slot - at - 5))
    say = lambda *w: b.outside.append(" ".join(map(str, w)))
    if source.startswith("game/animation_attacher"):  # the library's own reading and writing of letters
        letters = lambda x, a: x.read(a, 120).split(b"\0")[0]
        def written(x): t = letters(x, x.arg(1)).replace(b"%s", letters(x, x.arg(2))); to = x.arg(0); far = c.lists + 0x200; x.write(far if len(t) > 15 else to + 4, t + b"\0"); len(t) > 15 and x.put(to + 4, far); x.put(to + 0x14, len(t), max(15, len(t))); x.ret(to, 0)
        def number(x):
            try: x.write(x.arg(2), struct.pack("<f", float(letters(x, x.arg(0))))); x.ret(1, 0)
            except ValueError: x.ret(0, 0)
        def same(x): a, z = letters(x, x.arg(0)).lower(), letters(x, x.arg(1)).lower(); x.ret(((a > z) - (a < z)) & 0xFFFFFFFF, 0)
        put(0x607010, written); put(0x6A0B5D, number); put(0x6A0DB3, same); m.u.ctl_flush_tb(); return
    if source.startswith(DESKS): players(b, put, say); m.u.ctl_flush_tb(); return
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
    put(0x463940, lambda x: (say("name dialog", hex(x.arg(1)), x.arg(2) & 1), x.ret(b.desk.dialog, 12))[1]); put(0x463D20, lambda x: (say("name", hex(x.arg(0))), make(x, x.arg(1), answer(x, 2)), x.ret(x.arg(1), 8))[2])
    put(0x52B650, lambda x: (say("chosen", hex(x.ecx)), make(x, x.esi, answer(x, 3) + 4), x.ret(x.esi, 0))[2]); put(0x473040, lambda x: (say("new player", hex(x.edi), words(x, x.arg(0))), x.ret(answer(x, 4), 4))[1])
    put(0x472E20, lambda x: (say("by name", hex(x.arg(0)), words(x, x.arg(1))), x.ret(answer(x, 5), 8))[1]); put(0x472800, lambda x: (say("list saved", hex(x.arg(0))), x.ret(1, 4))[1]); put(0x470430, lambda x: (say("player saved", hex(x.arg(0))), x.ret(1, 4))[1])
    put(0x472B00, lambda x: (say("deleted", hex(x.ebx), words(x, x.eax)), x.ret(1, 0))[1]); put(0x472B50, lambda x: (say("renamed", hex(x.edx), words(x, x.ecx), words(x, x.arg(0))), x.ret(answer(x, 6), 4))[1])
    put(0x471D30, lambda x: (say("first", hex(x.esi)), x.ret(answer(x, 7), 0))[1]); put(0x52B6B0, lambda x: (say("row gone", hex(x.edi)), x.ret(0, 0))[1]); put(0x44EB90, lambda x: (say("menu", hex(x.ecx), x.arg(0) & 1), x.ret(0, 4))[1])
    if b.testing == "GameApp_ButtonReleased":  # what each button starts is proven by itself
        for at, name, take, reg in ((0x454630, "main menu", 0, "ecx"), (0x456700, "options", 0, "esi"), (0x41F4D0, "sun", 0, "eax"), (0x40C110, "save", 4, None), (0x454BF0, "leave", 0, "eax"), (0x4559A0, "select", 4, "edi"), (0x455B30, "new", 4, "ecx"), (0x456010, "delete", 8, None), (0x456330, "rename", 4, "edi"),
                                    (0x456560, "back", 0, "edi"), (0x4565A0, "again", 0, "ecx"), (0x4550E0, "face", 0, "esi"), (0x455120, "read", 0, "esi"), (0x455160, "cloud", 0, "ebx"), (0x433990, "jump", 4, None), (0x460E10, "music", 0, "esi"), (0x4541D0, "start", 8, "esi")):
            put(at, lambda x, name=name, take=take, reg=reg: (say(name, reg and hex(getattr(x, reg)), [x.arg(i) & (0xFFFFFFFF if i == 0 and take == 8 or name in ("save", "jump") else 0xFF) for i in range(take // 4)]), x.ret(answer(x, 6), take))[1])
@hint("App_FinishUserDialog", "App_DeleteUser", "App_RenameUser", "App_AskDeleteUser", "App_ShowRenameUserDialog", "GameApp_ButtonReleased", "App_AskQuit", "App_ShowCreateUserDialog", "App_AskCloudUpload")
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
