#!/usr/bin/env python3
"""For tools/emutest.py: the game's own dialogs, its buttons and the screen for faces, on top of the framework's windows of emuwidgets.py.

One object of every kind, made of the framework's empty widget. Their virtual functions, those of the program and of the fonts only note who was called with what.
Every picture and font of the game is an object of its own, so that a wrong one is seen; the cases give them their sizes.
"""
import csv, pathlib, random, re, struct
import emuwidgets, emumake
from brief import MD, IMG, ROWS, offset
from emuwidgets import u32, pops
ROOT = pathlib.Path(__file__).resolve().parent.parent
PREFIXES = ("game/dialog_", "game/face_", *emumake.PREFIXES)
KINDS = {"BaseDialog": (0x6F1D38, 0x50), "DialogCover": (0x6F1E70, 0x46), "ContinueDialog": (0x6EDD78, 0x4E), "GameOverDialog": (0x6F1F88, 0x4E), "NameDialog": (0x6F2510, 0x4E), "CopySeedDialog": (0x6F92A0, 0x4E), "OptionsDialog": (0x6F2388, 0x4C),
         "AvatarTermsDialog": (0x6FAE88, 0x4E), "ZombatarDialog": (0x6FAD08, 0x4E), "ZombatarColours": (0x6FA490, 0x46), "Zombatar": (0x6FABE0, 0x47), "PictureButton": (0x6EE680, 0x4A)}
PARTS = {"DialogListener*": 0xA0, "EditListener*": 0x18C, "SliderListener*": 0x16C, "BoxListener*": 0x170, "TermsBoxListener*": 0x18C, "TermsSliderListener*": 0x190}  # places in a dialog that hear of its buttons, sliders ...
f32 = lambda v: struct.unpack("<I", struct.pack("<f", v))[0]
MEMORY = "new gives memory or throws, never nothing"

class Dialogs:
    def __init__(self, b):
        self.b, self.m, self.w = b, b.m, b.widgets; self.name = ""; m, w = self.m, self.w; m.put(0x731CDC, m.app); self.pictures_of = {}
        self.objects = {}; self.tables = {}; real = set(emuwidgets.REAL); emuwidgets.REAL.clear()  # here also removing is only noted
        for kind, (table, size) in KINDS.items(): emuwidgets.TABLES[kind] = table; emuwidgets.SIZES[kind] = size; self.tables[kind] = w.table(kind); a = self.objects[kind] = m.alloc(0x1000); m.write(a, bytes(0x1000)); m.call(0x54FFA0, ecx=a); m.put(a, self.tables[kind])
        emuwidgets.REAL |= real
        self.parent = m.alloc(0x200); m.write(self.parent, bytes(0x200)); m.call(0x54FFA0, ecx=self.parent); m.put(self.parent, w.tables["Widget"])
        g = self.manager = w.managers[0]; m.put(m.app + 0x320, g); hearing = m.u32(w.listeners["Button"]); lines = m.alloc(0x100); m.put(lines, *range(10, 38)); self.colours = lines
        for a in self.objects.values(): m.put(a + 0x20, g, self.parent); m.put(a + 0xA0, hearing); m.put(a + 0x78, lines, lines + 0x70, lines + 0x70)
        self.children = [w.new("DialogButton") for _ in range(12)]
        for i, a in enumerate(self.children): m.put(a + 0x20, g); m.put(a + 0xA0, 1000 + i)
        self.boxes = [w.new("Check") for _ in range(2)]; self.sliders = [w.new("Slider") for _ in range(2)]
        # stone buttons
        t = m.alloc(0x20); m.put(t, *(self.slot(f"stone {i * 4:#x}", pops(u32(0x6EE668 + 4 * i))) for i in range(6))); self.stones = [m.alloc(0x140) for _ in range(18)]
        for i, a in enumerate(self.stones): m.write(a, bytes(0x140)); m.put(a, t); m.put(a + 8, m.app); m.put(a + 0xA0, 15)
        # the program: every function of its table noted
        real = m.u32(m.app); t = self.program = m.alloc(0x200); self.asked = self.objects["BaseDialog"]
        for i in range(0x1C0 // 4):
            a = m.u32(real + 4 * i)
            if 0x401000 <= a < 0x6D5000: m.put(t + 4 * i, self.app_slot(4 * i, pops(a)))
        m.put(m.app, t)
        # pictures, fonts and sounds
        self.fonts = self.font_table(); self.sizes = {}
        for r in csv.DictReader(open(ROOT / "analysis/variables.csv", encoding="utf-8")):
            at = int(r["variable"], 16)
            if r["name"].startswith("SOUND"): m.put(at, at)
            elif r["name"].startswith("FONT"): f = m.alloc(0x40); m.put(f, self.fonts); m.put(at, f); b.fixed.add(at)
            else: p = m.alloc(0x40); m.put(p + 0x24, 30, 20, 1, 1); m.put(at, p); self.sizes[at] = p; b.fixed.add(at)
        self.room = m.alloc(0x2000); m.write(self.room, bytes(0x2000)); self.texts = [m.alloc(0x1C) for _ in range(5)]
        for a in self.texts: m.put(a + 0x18, 15)
        self.tip = m.alloc(0x78); m.write(self.tip, bytes(0x78)); [m.put(self.tip + 0x1C * i + 0x18, 15) for i in range(3)]; self.chooser = m.alloc(0xD58); m.write(self.chooser, bytes(0xD58)); m.put(self.chooser + 0xD28, m.app, m.board); m.put(self.chooser + 0xB8, self.stones[7]); m.put(m.app + 0x874, self.chooser); m.put(0x731C50, m.app); [m.put(self.chooser + 0xBC + 60 * i + 0x20, i, 3) for i in range(49)]
        self.long = m.alloc(0x40); m.write(self.long, b"a text of more letters than fit inside"); self.noted_functions()
        for at in (0x44C0E0, 0x44C830): m.write(at, IMG[offset(at):offset(at) + 5])  # the buttons are the original's own here
        m.u.ctl_flush_tb()
        b.fixed |= {a + 4 * i for a in (*self.tables.values(), self.program, t, self.fonts) for i in range(0x80)} | {a + at for a in self.objects.values() for at in (0, 4, 0xC, 0x10, 0x14, 0x18, 0x1C, 0x20, 0x24, 0x78, 0x7C, 0x80)} | {a + at for a in self.stones for at in (0, 8)} | {m.app, m.app + 0x320, m.app + 0x940, 0x731CDC, 0x731C50, m.app + 0x874, m.app + 0x94C, self.chooser + 0xD28, self.chooser + 0xD2C, self.chooser + 0xB8}
        b.fixed |= {self.tip + 4 * i for i in range(21)}
        b.fixed |= {a + 4 * i for a in self.texts for i in range(7)}
        for p in self.sizes.values(): b.fixed |= {p + 0x24, p + 0x28}
        for a in self.children: b.fixed |= {a + at for at in (0, 0x18, 0x20)}
        b.places |= {f"{k}*": [a] for k, a in self.objects.items()} | {"Button*": self.stones, "StoneButton*": self.stones, "void*": [self.room], "Text*": self.texts, "Dialog*": [self.objects["BaseDialog"]], "Graphics*": [w.paper], "WidgetManager*": [g], "App*": [m.app], "DialogButton*": self.children, "Spot*": [self.room + 0x1800]}
        self.makes = emumake.Makes(self)
    # stand-ins
    def slot(self, name, take, value=None, spec=None):
        def act(x): self.w.note(f"{name}({', '.join(self.says(x, x.arg(i), (spec or '')[i:i + 1]) for i in range(take // 4))}) of {self.w.shown(x.ecx)}"); x.ret(value(x) if value else x.u32(self.w.number), take)
        return self.w.stub(act)
    def says(self, x, v, how):
        if how == "t" and v: return repr(x.read(x.u32(v + 4) if x.u32(v + 0x18) > 15 else v + 4, min(x.u32(v + 0x14), 200)))
        if how == "b": return str(v & 255)
        if how == "r" and v: return x.read(v, 16).hex()
        if how == "p" and v: return str(x.i32(v))
        if how == "f" and v: return x.read(v, 72).hex()
        if how == "c" and v: return repr(x.read(v, 40).split(b"\0")[0])
        return self.w.shown(v)
    def app_slot(self, at, take):
        def ask(x): return self.asked if at == 0x120 or not self.name.startswith('Avatar') or x.u32(self.w.bits) & 2 else 0
        return self.slot(f"app {at:#x}", take, ask if at in (0x120, 0x124) else (lambda x: x.u32(self.w.bits) & 1) if at == 0x13C else None, {0x120: "ibttti", 0xF0: "ii", 0xF4: "ii"}.get(at))
    def font_table(self):
        t = self.m.alloc(0x80); width = lambda x: 7 * x.u32(x.arg(0) + 0x14)
        for at, take, value in ((0, 4, lambda x: 0), (4, 0, lambda x: 13), (8, 0, lambda x: 4), (0xC, 0, lambda x: 3), (0x10, 0, lambda x: 19), (0x14, 0, lambda x: 2), (0x18, 0, lambda x: 21), (0x1C, 4, width), (0x20, 4, width), (0x24, 8, lambda x: 7), (0x28, 24, lambda x: 0), (0x2C, 0, lambda x: x.ecx)): self.m.put(t + at, self.slot(f"font {at:#x}", take, value, {0x1C: "t", 0x20: "t", 0x24: "bb", 0x28: "iiitrr"}.get(at)))
        return t
    def noted(self, at, name, take, regs=(), spec="", value=None, more=None):
        """A function that is only noted: its registers and stack arguments as spec says them."""
        def act(x):
            values = [getattr(x, r) for r in regs] + [x.arg(i) for i in range(len(spec) - len(regs))]
            self.w.note(f"{name}({', '.join(self.says(x, v & 0xFFFFFFFF, s) for v, s in zip(values, spec))})"); more and more(x); x.ret(value(x) if value else x.u32(self.w.number), take)
        self.m.replace(at, act); self.b.silent.add(self.m.stand_ins[at])
    def noted_functions(self):
        flag = lambda x: 0xABCD00 | self.w.bit()
        def found(x):  # a text by its name, short or long
            t = x.read(x.u32(x.ecx + 4) if x.u32(x.ecx + 0x18) > 15 else x.ecx + 4, min(x.u32(x.ecx + 0x14), 200)); self.w.note(f"find {t}"); t = b"<" + t[:10] + b">" + b"." * 20 * x.u32(self.wordy); a = x.arg(0); at = a + 4
            if x.u32(self.wordy) > 1: t = (b"-", b"", b"x")[x.u32(self.wordy) - 2]
            if len(t) > 15: at = x.alloc(48); x.put(a + 4, at)
            x.write(at, t + b"\0"); x.put(a + 0x14, len(t), 15 if len(t) < 16 else 47); x.ret(a, 0)
        def folder(x):
            t = b"desk" + b"/top" * 5 * x.u32(self.wordy); a = x.arg(0); at = a + 4
            if len(t) > 15: at = x.alloc(48); x.put(a + 4, at)
            x.write(at, t + b"\0"); x.put(a + 0x14, len(t), 15 if len(t) < 16 else 47); self.w.note(f"desktop of {self.w.shown(x.ecx)}"); x.ret(a, 4)
        image = self.m.alloc(0x100)  # a picture made in memory: only its pixels and its end are asked for
        for i in range(0, 0x100, 4): self.m.put(image + i, self.w.stub(lambda x, i=i: (self.w.note(f"picture {i:#x} {x.read(x.ecx + 0x24, 8).hex()}"), x.ret(x.u32(x.ecx + 0x38), 4 if i == 0 else 0))))
        def picture(x): x.write(x.ecx, bytes(0x6C)); x.put(x.ecx, image); x.ret(x.ecx)
        self.m.replace(0x005abdc0, picture); self.b.silent.add(self.m.stand_ins[0x005abdc0])
        self.wordy = self.m.alloc(4); self.m.replace(0x5E1970, folder); self.b.silent.add(self.m.stand_ins[0x5E1970]); self.m.replace(0x527B80, found); self.b.silent.add(self.m.stand_ins[0x527B80])
        self.m.call(0x47B660, 0x1E, 1)  # the animation of the cover
        self.noted(0x55C240, "added", 4, ("ecx",), "ii"); self.noted(0x55C2D0, "removed", 4, ("ecx",), "ii")
        self.noted(0x491500, "plant at", 8, ("ebx",), "iii", lambda x: x.u32(self.w.number) % 45 - 1 & 0xFFFFFFFF); self.noted(0x491800, "tip", 0, ("edi",), "i"); self.noted(0x4915A0, "pointer", 0, ("eax",), "i"); self.noted(0x495D30, "packet", 0, (), "iiiiiiibb"); self.noted(0x529160, "draw tip", 4, ("ebx",), "ii")
        self.noted(0x453FF0, "remove board", 0, ("edi",), "i"); self.noted(0x4545E0, "new level", 0, ("eax",), "i"); self.noted(0x454970, "games", 4, ("esi",), "ii"); self.noted(0x454630, "main menu", 0, ("ecx",), "i"); self.noted(0x5D3FC0, "erase", 4, ("ecx",), "it")
        self.noted(0x5237C0, "sound", 4, ("ecx", "eax"), "iii"); self.noted(0x523A60, "pause sounds", 4, ("eax",), "ib"); self.noted(0x461AD0, "pause music", 4, ("ebx",), "ib"); self.noted(0x545250, "loop", 0, ("esi",), "i"); self.noted(0x605310, "random", 0, (), "i"); self.noted(0x494690, "take packet", 4, ("eax",), "ii"); self.noted(0x494D40, "copy button", 0, ("edi",), "i")
        self.noted(0x454EC0, "almanac", 0, ("edi", "ebx"), "ii", lambda x: self.asked); self.noted(0x456700, "options", 0, ("esi",), "i"); self.noted(0x454720, "close menu", 0, ("esi",), "i"); self.noted(0x454760, "award", 8, ("esi",), "iib"); self.noted(0x454BF0, "leave", 0, ("eax",), "i"); self.noted(0x454C40, "ask to leave", 0, ("ecx",), "i")
        self.noted(0x5E0E20, "card?", 0, ("ecx",), "i", flag); self.noted(0x5E0E70, "good card?", 0, ("ecx",), "i", flag); self.noted(0x523C30, "volumes", 0, ("eax",), "i"); self.noted(0x523B80, "stop sounds", 0, ("eax",), "i"); self.noted(0x460E10, "stop music", 0, ("esi",), "i"); self.noted(0x4541D0, "start", 8, ("esi",), "iib")
        self.noted(0x5287C0, "wrapped", 0, ("edx", "ebx", "ecx"), "trriiib")
        self.noted(0x45DCB0, "cover animation", 12, (), "iii"); self.noted(0x5E0480, "cursor", 4, ("ecx",), "ii"); self.noted(0x451A90, "slide", 0, ("esi",), "i"); self.noted(0x470430, "save", 4, (), "i")
        self.noted(0x41EA90, "typed", 0, ("edx", "ecx"), "ii"); self.noted(0x59EAC0, "mode", 4, ("ecx",), "ii"); self.noted(0x47ADF0, "animation", 0, ("edi", "esi"), "ii")
        self.noted(0x59F790, "stretched", 20, ("ecx",), "riiiii"); [self.m.put(0x7AA898 + 16 * i, 40 + i, 90 + i, 140 + i, 200) for i in range(48)]; self.m.put(0x7AACA8, 255, 254, 253, 252)
        def formatted(x):  # a pattern with its texts and numbers put in; one without places gets the first two numbers behind it
            word = lambda at: x.read(at, 200).split(b"\0")[0]; t = word(x.arg(1)); found = re.findall(rb"%[-0-9.]*[a-z]", t); a = x.arg(0)
            for i, f in enumerate(found): t = t.replace(f, word(x.arg(2 + i)) if f.endswith(b"s") else str(x.arg(2 + i)).encode(), 1)
            if not found and self.name.startswith("UserDialog"): t += word(x.arg(2))  # one name is all it is given
            elif not found: t += b"%d%d" % (x.arg(2), x.arg(3))
            at = a + 4
            if len(t) > 15: at = x.alloc(len(t) + 1); x.put(a + 4, at)
            x.write(at, t + b"\0"); x.put(a + 0x14, len(t), 15 if len(t) < 16 else len(t)); x.ret(a, 0)
        self.m.replace(0x607010, formatted); self.b.silent.add(self.m.stand_ins[0x607010])
        self.own_sizes = self.m.alloc(4)  # is every picture as large as the case says, or are all much the same?
        for at, field, same in ((0x5A12C0, 0x24, self.w.width), (0x5A12E0, 0x28, self.w.height)):
            self.m.replace(at, lambda x, field=field, same=same: x.ret(x.u32(x.ecx + field) if x.u32(self.own_sizes) else x.u32(same) + (x.ecx >> 8 & 7))); self.b.silent.add(self.m.stand_ins[at])
        # around the screen for faces: the zombie beside it, the picture of a face and its file
        self.noted(0x534AC0, "face", 16, (), "rfpp"); self.noted(0x535540, "save picture", 0, ("ecx",), "i"); self.noted(0x5316A0, "make screen", 4, ("ecx",), "ii", lambda x: x.arg(0)); self.noted(0x5215C0, "load", 0, ("eax", "edi"), "it"); self.noted(0x451AE0, "slide right", 0, ("eax",), "i")
        self.noted(0x536B00, "new zombie", 20, ("eax",), "iiibii"); self.noted(0x5353A0, "give face", 0, ("ecx", "edx"), "iif"); self.noted(0x542D60, "draw zombie", 0, ("edi", "ebx"), "ir"); self.noted(0x53F850, "zombie", 0, ("eax",), "i"); self.noted(0x546410, "end zombie", 0, ("esi",), "i")
        self.noted(0x631FD0, "image", 0, ("ecx",), "i"); self.noted(0x632040, "image ends", 0, ("ecx",), "i"); self.noted(0x633640, "write", 0, (), "tri")
    def case(self, pokes, rng, name, exact, give, args, source=""):
        self.making = source.startswith(emumake.PREFIXES) or name.startswith(("UserDialog", "EditField", "NameField", "OptionsDialog_Construct"))
        m, w = self.m, self.w; names = {a: k.replace("const ", "") for k, a in args}; mine = {}
        for k in [k for k in pokes if k[0] in self.b.fixed]: del pokes[k]
        w.labels.clear(); self.name = name
        def flag(at, chance=.5): pokes[at, 1] = int(rng.random() < chance)
        def text(at):
            n = rng.choice((0, 0, 5, 9, 38)); pokes[at + 0x14, 4] = n; pokes[at + 0x18, 4] = 15 if n < 16 else 47
            if n > 15: pokes[at + 4, 4] = self.long
            else: [pokes.__setitem__((at + 4 + 4 * i, 4), v) for i, v in enumerate((0x41424344, 0x45464748, 0x494A4B4C))]; pokes[at + 4 + n, 1] = 0
        def real(at, v): pokes.update({(at + 4 * i, 4): n for i, n in enumerate(struct.unpack("<2I", struct.pack("<d", v)))})
        def place(at, x=(-20, 300), y=(-20, 300), width=(20, 400), height=(20, 300)): [pokes.__setitem__((at + 4 * i, 4), rng.randrange(*r) & 0xFFFFFFFF) for i, r in enumerate((x, y, width, height))]
        self.flag, self.text, self.real, self.place = flag, text, real, place
        pokes[w.bits, 4] = rng.getrandbits(31); pokes[w.change, 4] = 0; pokes[w.number, 4] = rng.choice((rng.randrange(50), rng.randrange(200), 1000, 1001)); pokes[w.width, 4] = rng.randrange(3, 40); pokes[w.height, 4] = rng.randrange(3, 40); pokes[w.card, 4] = rng.randrange(2)
        for t in self.texts: text(t)
        pokes[self.wordy, 4] = rng.randrange(2); pokes[self.own_sizes, 4] = int(name.startswith(("Zombatar_", "ZombatarDialog_")) and name not in ("Zombatar_ItemAt", "Zombatar_MouseMove", "Zombatar_MouseUp"))
        for i in range(0x18, 0x40, 4): pokes.pop((w.paper + i, 4), 0)
        pokes[w.paper + 8, 4] = f32(rng.randrange(-90, 90) / 2); pokes[w.paper + 12, 4] = f32(rng.randrange(-90, 90) / 2)
        used = self.pictures_of.get(name)
        if used is None: a = next(a for a, r in ROWS.items() if r["name"] == name); used = self.pictures_of[name] = sorted({int(n, 16) for y in MD.disasm(IMG[offset(a):offset(a) + int(ROWS[a]["size"])], a) for n in re.findall(r"0x72[ef][0-9a-f]{3}", y.op_str)} & set(self.sizes))
        for at in used:
            for i in (0x24, 0x28): pokes[self.sizes[at] + i, 4] = rng.randrange(1, 40) if rng.random() < .97 else 0
        for a in self.children: place(a + 0x40)
        place(self.parent + 0x40); g = self.manager; pokes[g + 0x108, 4] = rng.randrange(-20, 500) & 0xFFFFFFFF; pokes[g + 0x10C, 4] = rng.randrange(-20, 400) & 0xFFFFFFFF; pokes[g + 0x110, 4] = rng.randrange(8); pokes[g + 0xA0, 4] = rng.choice((0, self.parent, self.children[0])); pokes[g + 0x6C, 4] = m.app
        for kind, a in self.objects.items():
            word = f"{kind}*"; wanted = word in names.values() or name.startswith(kind.replace("BaseDialog", "Dialog")) or name.startswith("BaseDialog") and kind == "BaseDialog" or kind == "BaseDialog"
            if wanted: self.widget(pokes, rng, a, kind); mine[kind] = a
        for q in self.stones: self.stone(pokes, rng, q)
        kind = next((k for k in sorted(KINDS, key=len, reverse=True) if name.startswith(k + "_")), "BaseDialog"); self.kind = kind
        for argument, word in names.items():
            if word in PARTS: give(argument, self.objects[kind] + PARTS[word])
            elif word == "Dialog*": give(argument, self.objects[kind])
        for argument, low, high in (("x", -60, 860), ("y", -60, 660), ("width", 20, 500), ("height", 20, 400)): give(argument, rng.randrange(low, high))
        give("id", rng.randrange(1000, 1020)); give("key", rng.choice((0x20, 0xD, 0x59, 0x79, 0x1B, 0x6E, 0x4E, rng.randrange(256)))); give("listener", w.listeners["Button"]); give("button", rng.choice((1000, 1001, 1002, rng.randrange(12)))); give("pair", self.room); give("place", self.room)
        for argument in ("up", "picture", "over", "down"): names.get(argument) == "Picture*" and give(argument, rng.choice(list(self.sizes.values())))
        for i in range(4): pokes[self.sizes_of(rng) + 0x24, 4] = rng.randrange(1, 60)
        if names.get("font") == "void*": give("font", rng.choice((0, m.u32(0x72F830))))
        special = getattr(self, name, None); special and special(pokes, rng, give)
        if self.making: self.makes.case(pokes, rng, name, give, names)
    def sizes_of(self, rng): return rng.choice(list(self.sizes.values()))
    def widget(self, pokes, rng, a, kind):
        name_is = self.name.split("_")[-1]
        m, w, flag = self.m, self.w, self.flag; self.place(a + 0x40, width=(60, 700), height=(60, 600))
        for at, chance in ((0x64, .8), (0x65, .8), (0x66, .2), (0x68, .4), (0x69, .5), (0x50, .5)): flag(a + at, chance)
        pokes[a + 0x38, 4] = n = rng.randrange(1, 200)
        if kind == "PictureButton":
            pokes[a + 0xA0, 4] = rng.randrange(2000); self.text(a + 0xA4); pokes[a + 0xC0, 4] = rng.randrange(-1, 3) & 0xFFFFFFFF; pokes[a + 0xC4, 4] = rng.choice((0, *[m.u32(0x72F830)] * 3)); pokes[a + 0x11C, 4] = w.listeners["Button"]
            for i in range(4): pokes[a + 0xC8 + 4 * i, 4] = rng.choice((0, self.sizes_of(rng))); pokes[a + 0xE0 + 16 * i, 4] = rng.choice((0, 0, 20))
            flag(a + 0x118, .3); flag(a + 0x119, .1); self.real(a + 0x120, rng.choice((0, 0, 1, .5, .25, .9))); [pokes.__setitem__((a + at, 4), rng.randrange(-5, 9) & 0xFFFFFFFF) for at in (0x13C, 0x140, 0x144, 0x148, 0x154, 0x158, 0x15C, 0x160)]; pokes[a + 0x150, 4] = rng.choice((0, m.u32(0x72EC38))); flag(a + 0x164)
            for i, v in enumerate((0, 0, 90, 5, 95, 60, 4, 70)): pokes[a + 0x168 + 4 * i, 4] = f32(v)
            return
        if kind == "DialogCover": pokes[a + 0xA0, 4] = m.app; pokes[a + 0xA4, 4] = rng.choice((0, *[rng.choice(self.b.places["Animation*"])] * 2)); pokes[a + 0xA8, 4] = self.objects["BaseDialog"]; pokes[a + 0xAC, 4] = f32(rng.randrange(-9, 90) / 2); pokes[a + 0xB0, 4] = f32(rng.randrange(-90, 90) / 2); return
        if kind == "ZombatarColours":
            kind = rng.choice((0, 1, 2, 2, 3, 4, 5, -1)); count, first = {0: (12, 0), 1: (18, 12), 2: (18, 30)}.get(kind, (0, -1))
            for at, v in ((0xA0, m.app), (0xA4, 9), (0xA8, 4), (0xAC, count), (0xB0, rng.randrange(300)), (0xB4, rng.randrange(300)), (0xB8, 23), (0xBC, 32), (0xC0, 64), (0xC4, 128), (0xC8, 255), (0xCC, first), (0xD0, rng.randrange(-1, 49)), (0xD4, rng.randrange(-1, 49)), (0xD8, kind)): pokes[a + at, 4] = v & 0xFFFFFFFF
            flag(a + 0xDC); flag(a + 0xDD); pokes[a + 0x24, 4] = rng.choice((0, self.parent)); return
        if kind == "Zombatar":
            pokes[a + 0xA0, 4] = m.app; pokes[a + 0xEC, 4] = self.objects["ZombatarColours"]; self.widget(pokes, rng, self.objects["ZombatarColours"], "ZombatarColours"); items = rng.choice((0, 5, 17, 24)); on = rng.choice((0, 12, 12, 18)); page = rng.randrange(1, 3)
            there = lambda v: v if name_is != "Destruct" or rng.random() < .8 else 0
            for i, at in enumerate((0xD4, 0xA4, 0xA8, 0xD0, 0xD8, 0xDC, 0xE0, 0xE4, 0xE8)): pokes[a + at, 4] = there(self.stones[9 + i])
            pokes[a + 0xEC, 4] = there(pokes[a + 0xEC, 4]); pokes[a + 0xF8, 4] = rng.choice((-4, -4, 0, 3)) & 0xFFFFFFFF; pokes[a + 0xF60, 4] = rng.choice((1, 1, 2, 90, 180)); flag(a + 0xF6D); flag(a + 0xF6E, .2); pokes[m.app + 0xC4, 4] = 600
            for i in range(24): part = rng.randrange(9 * 8) % 14; pokes[a + 0x104 + 28 * i, 4] = 0 if rng.random() < .2 else rng.choice((0x723F00, 0x724180, 0x724770, 0x724E28)) + 40 * part; [pokes.__setitem__((a + 0x110 + 28 * i + 4 * k, 4), rng.randrange(1, 40)) for k in range(4)]
            for i in range(4 * 18): pokes[m.user + 0x484C + 4 * i, 4] = rng.choice((-1, 0, 3, 11)) & 0xFFFFFFFF
            for i in range(9): pokes[a + 0xAC + 4 * i, 4] = there(self.stones[i]); pokes[self.stones[i] + 0x10, 4] = 40 * i; pokes[self.stones[i] + 0x14, 4] = 7 * i; pokes[a + 0xF14 + 4 * i, 4] = rng.randrange(-1, 48) & 0xFFFFFFFF; pokes[a + 0xF38 + 4 * i, 4] = rng.choice((-1, 0, 3, 11, 16, 17, 18, 20)) & 0xFFFFFFFF
            for at, v in ((0xF0, page), (0xF4, rng.choice((1, 2, 2))), (0xFC, items), (0x100, on), (0xF04, rng.randrange(4)), (0xF08, -1), (0xF0C, -1), (0xF10, rng.choice((-1, *range(10)))), (0xF5C, rng.choice((0, 0, 1, 2, 3, 4, 4, 5))), (0xF64, rng.randrange(3)), (0xF70, 100), (0xF74, 200), (0xF78, 80), (0xF7C, 40)): pokes[a + at, 4] = v & 0xFFFFFFFF
            for i in range(50): pokes[a + 0x108 + 28 * i, 4] = 20 + 50 * (i % 6); pokes[a + 0x10C + 28 * i, 4] = 100 + 40 * (i % 18 // 6)
            if name_is in ("DrawControls", "Draw"): pokes[a + 0xF10, 4] = rng.choice((0, 1, 1, 2, 4, 5)); pokes[a + 0xF08, 4] = rng.randrange(-1, 12) & 0xFFFFFFFF; pokes[a + 0xF38 + 4 * pokes[a + 0xF10, 4], 4] = rng.choice((-1, 0, 1, 2, 12, 18)) & 0xFFFFFFFF
            flag(a + 0xF6C); flag(a + 0xF6F); pokes[self.m.user + 0x4848, 4] = rng.randrange(4); pokes[m.user + 0x380, 1] = int(rng.random() < .3); pokes[m.app + 0x870, 4] = self.room; pokes[m.app + 0x94C, 4] = rng.choice((0, m.user, m.user, m.user)); return
        pokes[a + 0xA4, 4] = w.listeners["Dialog"]; how = rng.choice((0, 1, 1, 3, 3, 7, 7, rng.randrange(8)))
        for at in (0xBC, 0xD8, 0xF4): self.text(a + at)
        for at in (0xAC, 0xB0, 0xB4): pokes[a + at, 4] = 0
        pokes[a + 0x114, 4] = m.u32(0x72F760); pokes[a + 0x118, 4] = m.u32(0x72ED08); [pokes.__setitem__((a + at, 4), rng.randrange(40)) for at in range(0x11C, 0x14C, 4)]; flag(a + 0x14C, .8); pokes[a + 0x150, 4] = rng.randrange(90); pokes[a + 0x154, 4] = rng.randrange(90)
        pokes[a + 0x158, 4] = rng.choice((3, 19, 19, rng.randrange(60))); pokes[a + 0x160, 4] = 0x7FFFFFFF; pokes[a + 0x16C, 4] = m.app; pokes[a + 0x170, 4] = rng.choice((n, n + 1, n - 1, 0xFFFFFFFF)); pokes[a + 0x174, 4] = self.objects["DialogCover"] if name_is != "Destruct" or rng.random() < .8 else 0; flag(a + 0x178, .9); flag(a + 0x188); flag(a + 0x189)
        if kind in ("ContinueDialog", "GameOverDialog", "NameDialog"):
            for i in range(2): pokes[a + 0x18C + 4 * i, 4] = self.children[5 + i] if rng.random() < .8 else 0
        if kind in ("ContinueDialog", "CopySeedDialog"): how = how | 3
        if kind == "NameDialog": pokes[a + 0x190, 4] = m.app; pokes[a + 0x194, 4] = rng.choice((0, self.children[7], self.children[7]))
        if kind == "CopySeedDialog": pokes[a + 0x18C, 4] = rng.choice((0, self.tip, self.tip)); pokes[a + 0x190, 4] = rng.randrange(-1, 40) & 0xFFFFFFFF
        if kind == "AvatarTermsDialog":
            pokes[a + 0x194, 4] = m.app; there = [v if name_is != "Destruct" or rng.random() < .8 else 0 for v in (self.boxes[0], self.stones[3], self.stones[4], self.sliders[0])]; pokes[a + 0x198, 4], pokes[a + 0x19C, 4], pokes[a + 0x1A0, 4], pokes[a + 0x1AC, 4] = there
            flag(a + 0x1A4, .8); flag(a + 0x1A5); pokes[a + 0x1A8, 4] = rng.choice((0, 2, 3, 4, 100, 251, 252, 253, 255)); [flag(self.stones[k] + at, p) for k in (3, 4) for at, p in ((0x20, .7), (0x22, .2), (0x105, .2))]; pokes[m.app + 0x870, 4] = self.room
        if kind == "ZombatarDialog":
            there = lambda v: v if name_is not in ("Destruct", "Draw", "Update", "Removed") or rng.random() < .7 else 0; pokes[a + 0x18C, 4] = m.app; z = rng.choice(self.b.places["Zombie*"]); pokes[a + 0x190, 4] = there(z); pokes[a + 0x194, 4] = rng.randrange(200); pokes[a + 0x198, 4] = rng.randrange(400); pokes[a + 0x19C, 4] = there(self.objects["Zombatar"]) if name_is != "Update" else self.objects["Zombatar"]
            pokes[z + 8, 4] = rng.randrange(-60, 800) & 0xFFFFFFFF; pokes[z + 12, 4] = rng.randrange(-60, 600) & 0xFFFFFFFF; self.widget(pokes, rng, self.objects["Zombatar"], "Zombatar")
        if kind == "OptionsDialog":
            pokes[a + 0x174, 4] = m.app; flag(a + 0x198); [pokes.__setitem__((a + 0x1A0 + 4 * i, 4), rng.randrange(20)) for i in range(4)]
            for i, at in enumerate((0x178, 0x17C, 0x180, 0x184, 0x188, 0x18C, 0x190, 0x194)): pokes[a + at, 4] = (*self.sliders, *self.boxes, *self.children[4:8])[i] if name_is != "Destruct" or rng.random() < .8 else 0
            flag(self.sliders[1] + 0xBC); return
        for i in range(3): pokes[a + 0x17C + 4 * i, 4] = self.children[i] if how >> i & 1 else 0
    def stone(self, pokes, rng, q):
        m, flag = self.m, self.flag; self.place(q + 0x10); pokes[q + 0xC, 4] = rng.choice((0, self.parent)); held = rng.random() < .5
        for at, chance in ((0x20, .7), (0x21, .4), (0x22, .2), (0x104, .2), (0x105, .1), (0x107, .3), (0x108, .5), (0x128, .3)): flag(q + at, chance)
        for i in range(24): pokes[q + 0x24 + 4 * i, 4] = i
        self.text(q + 0x88); pokes[q + 0xA4, 4] = rng.randrange(3); pokes[q + 0xA8, 4] = rng.choice((0, *[m.u32(0x72F830)] * 2))
        for i in range(4): pokes[q + 0xAC + 4 * i, 4] = rng.choice((0, self.sizes_of(rng))); pokes[q + 0xCC + 16 * i, 4] = rng.choice((0, 0, 20))
        for at in (0xBC, 0xC0): pokes[q + at, 4] = rng.choice((0, self.sizes_of(rng)))
        self.real(q + 0x110, rng.choice((0, 0, 1, .5, .25, .9))); self.real(q + 0x118, rng.choice((0, .1, .3))); self.real(q + 0x120, rng.choice((0, .1, .3)))
        for at in (0x12C, 0x130): pokes[q + at, 4] = rng.randrange(-5, 20) & 0xFFFFFFFF
        if held: x, y = (self.m.i32(self.parent + 0x40 + 4 * i) if False else 0 for i in "xy")
    # single functions
    def Button_UpdateMouse(self, pokes, rng, give):
        g = self.manager; q = rng.choice(self.stones); give("record", q); inside = rng.random() < .6; own = pokes[q + 0xC, 4]
        for i in range(2): pokes[g + 0x108 + 4 * i, 4] = (pokes[q + 0x10 + 4 * i, 4] + (pokes[self.parent + 0x40 + 4 * i, 4] if own else 0) + (rng.choice((0, 3, pokes[q + 0x18 + 4 * i, 4] - 1)) if inside else rng.choice((-1, pokes[q + 0x18 + 4 * i, 4], 5)))) & 0xFFFFFFFF
        if rng.random() < .6: pokes[self.w.bits, 4] = pokes[self.w.bits, 4] & ~1
    def Dialog_LayOut(self, pokes, rng, give):
        a = self.objects["BaseDialog"]; give("moreWidth", rng.randrange(60)); give("moreHeight", rng.randrange(-40, 40))
        if rng.random() < .5: [pokes.__setitem__((a + at, 4), rng.randrange(4)) for at in range(0x120, 0x14C, 4)]; pokes[a + 0xD0, 4] = 0
        if rng.random() < .4:
            size = lambda at, i: pokes.get((self.sizes[at] + i, 4), 0); low = size(0x72EFB8, 0x28) + size(0x72EFBC if pokes[a + 0x188, 1] else 0x72F3F8, 0x28); wide = sum(size(at, 0x24) for at in (0x72EFB8, 0x72F1C4, 0x72EDB4)); pokes[a + 0xD0, 4] = pokes[a + 0x108, 4] = 0
            give("moreHeight", low - 8 - pokes[a + 0x124, 4] - sum(pokes[a + at, 4] for at in (0x12C, 0x134, 0x13C, 0x144)) + rng.choice((0, 0, -1))); give("moreWidth", wide - sum(pokes[a + at, 4] for at in (0x128, 0x130, 0x138, 0x140)))
    def colour_place(self, pokes, rng, give, to):
        a = self.objects["ZombatarColours"]; wide, high = pokes[self.w.width, 4] + 4, pokes[self.w.height, 4] + 4; px = pokes[self.parent + 0x40, 4] if to and pokes[a + 0x24, 4] else 0; py = pokes[self.parent + 0x44, 4] if to and pokes[a + 0x24, 4] else 0
        x, y = 23 + rng.randrange(10) * wide + rng.randrange(-3, wide + 2) + px, 32 + rng.randrange(3) * high + rng.randrange(-3, high + 2) + py; places = [self.room + 0x10, self.room + 0x20]
        if to: give("x", x); give("y", y)
        else: give("x", places[0]); give("y", places[1])
        pokes[places[0], 4] = x & 0xFFFFFFFF; pokes[places[1], 4] = y & 0xFFFFFFFF
    def ZombatarColours_ColourAt(self, pokes, rng, give): self.colour_place(pokes, rng, give, False)
    def ZombatarColours_MouseMove(self, pokes, rng, give): pokes[self.objects["ZombatarColours"] + 0x24, 4] = 0; self.colour_place(pokes, rng, give, True)
    def ZombatarColours_MouseUp(self, pokes, rng, give): self.colour_place(pokes, rng, give, True)
    def BaseDialog_Removed(self, pokes, rng, give): a = self.objects["BaseDialog"]; self.widget(pokes, rng, a, "BaseDialog"); give("place", a)
    def AvatarTermsDialog_ButtonReleased(self, pokes, rng, give): give("button", rng.choice((501, 501, 502, 503)))
    def AvatarTermsDialog_BoxChecked(self, pokes, rng, give): give("box", rng.choice((500, 500, 501)))
    AvatarTermsDialog_BoxCheckedThunk = AvatarTermsDialog_BoxChecked
    def item_place(self, pokes, rng, give, there):
        i = rng.randrange(18); x, y = 20 + 50 * (i % 6) + rng.randrange(-4, 45), 100 + 40 * (i // 6) + rng.randrange(-4, 35)
        if rng.random() < .3 and there: x, y = rng.choice((99, 100, 150, 179, 180)), rng.choice((199, 200, 220, 239, 240))
        give("x", x if there else self.room + 0x10); give("y", y if there else self.room + 0x20); pokes[self.room + 0x10, 4] = x; pokes[self.room + 0x20, 4] = y
    def Zombatar_ItemAt(self, pokes, rng, give): self.item_place(pokes, rng, give, False)
    def Zombatar_MouseMove(self, pokes, rng, give):
        self.item_place(pokes, rng, give, True)
        if rng.random() < .4: pokes[self.objects["Zombatar"] + 0xF5C, 4] = 4; give("x", rng.choice((99, 100, 179, 180))); give("y", rng.choice((199, 200, 239, 240)))  # at the edges of the name
    def Zombatar_ChosenPart(self, pokes, rng, give):
        give("face", self.room + 0x100); give("choice", self.room + 0x10); pokes[self.room + 0x10, 4] = rng.randrange(-1, 11) & 0xFFFFFFFF
        for i in range(24): pokes[self.room + 0x100 + 4 * i, 4] = rng.choice((-1, 0, 3, 16, 17, 18, 34, 40)) & 0xFFFFFFFF
    def Zombatar_SyncColours(self, pokes, rng, give): pokes[self.objects["Zombatar"] + 0xF10, 4] = rng.randrange(9)
    def Zombatar_DeleteShown(self, pokes, rng, give): give("faces", self.objects["Zombatar"]); self.widget(pokes, rng, self.objects["Zombatar"], "Zombatar")
    def Zombatar_SetStep(self, pokes, rng, give): give("step", rng.randrange(6)); pokes[self.m.user + 0x4848, 4] = rng.choice((0, 1, 2, 3, 3, 99, 100, 101))
    def Zombatar_ShowFirstPage(self, pokes, rng, give): a = self.objects["ZombatarDialog"]; self.widget(pokes, rng, a, "ZombatarDialog"); give("faces", a)
    def Zombatar_MakeZombie(self, pokes, rng, give): self.widget(pokes, rng, self.objects["ZombatarDialog"], "ZombatarDialog"); give("dialog", self.objects["ZombatarDialog"])
    def Zombatar_ButtonReleased(self, pokes, rng, give): give("button", rng.randrange(999, 1020)); a = self.objects["Zombatar"]; pokes[a + 0xF0, 4] = rng.randrange(1, 5); pokes[a + 0xF4, 4] = rng.randrange(1, 5); pokes[self.m.app + 0x94C, 4] = self.m.user; pokes[self.m.user + 0x4848, 4] = rng.randrange(1, 5); pokes[a + 0xF5C, 4] = rng.choice((0, 0, 1, 3, 3, 4))
    def Zombatar_OpenPage(self, pokes, rng, give):
        """Pieces of our own: placed in every corner, with pictures of all sizes."""
        a = self.objects["Zombatar"]; parts = self.room + 0x100; give("count", self.room + 0x40); give("parts", rng.choice((0, *[parts] * 9))); pokes[self.room + 0x40, 4] = rng.choice((0, -3, 5, 12, 16, 17, 18, 24, 40, 60)) & 0xFFFFFFFF; pokes[a + 0xF10, 4] = rng.randrange(9); pokes[a + 0xF04, 4] = rng.choice((0, 2, 9))
        frame = self.sizes[0x72F044]; pokes[frame + 0x24, 4] = rng.randrange(20, 60); pokes[frame + 0x28, 4] = rng.randrange(20, 60); pictures = [k for k in list(self.sizes)[:24] if k != 0x72F044]
        for at in pictures: pokes[self.sizes[at] + 0x24, 4] = rng.randrange(1, 90); pokes[self.sizes[at] + 0x28, 4] = rng.randrange(1, 90)
        for i in range(66): [pokes.__setitem__((parts + 40 * i + 4 * k, 4), v) for k, v in enumerate((rng.choice(pictures), 0, 3, 4, 5, 6, rng.randrange(5), rng.choice((0, 32, 2, 4, 8, 16, 20, 10)), 0, i))]
    def Zombatar_MouseUp(self, pokes, rng, give):
        self.item_place(pokes, rng, give, True); hit = rng.choice(self.stones)
        a = self.objects["Zombatar"]; pokes[a + 0xF5C, 4] = rng.choice((0, 0, 0, 0, 1, 3, 4, 4)); self.widget_flags(pokes, rng, hit)
    def widget_flags(self, pokes, rng, hit):
        for q in self.stones: pokes[q + 0x20, 1] = int(rng.random() < (.95 if q == hit else .05)); pokes[q + 0x22, 1] = int(rng.random() < .2); pokes[q + 0x105, 1] = int(rng.random() < .2)
    def Zombatar_DrawParts(self, pokes, rng, give):
        give("face", self.room + 0x100); give("x", self.room + 0x10); give("y", self.room + 0x14); pokes[self.room + 0x10, 4] = rng.randrange(300); pokes[self.room + 0x14, 4] = rng.randrange(300)
        for i in range(9): pokes[self.room + 0x100 + 4 * i, 4] = rng.randrange(-1, 48) & 0xFFFFFFFF; pokes[self.room + 0x124 + 4 * i, 4] = rng.choice((-1, 0, 3, 4) if i == 8 else (-1, 0, 3, 4, 7, 11)) & 0xFFFFFFFF
    def lawnless(self, pokes, rng): pokes[self.m.app + 0x868, 4] = 0 if rng.random() < .3 else self.m.board
    def BaseDialog_KeyDown(self, pokes, rng, give): self.lawnless(pokes, rng)
    def OptionsDialog_KeyDown(self, pokes, rng, give): self.lawnless(pokes, rng)
    def OptionsDialog_ButtonReleased(self, pokes, rng, give):
        self.level(pokes, rng); self.lawnless(pokes, rng); give("button", rng.choice((0, 1, 1, 2, 2, 3, 1000))); m = self.m; pokes[m.board + 0x174, 4] = rng.choice((0, m.u32(m.board + 0x174), m.u32(m.board + 0x174))); pokes[m.app + 0x91C, 4] = rng.choice((2, 3))
        if rng.random() < .5: pokes[self.w.number, 4] = 1000
    def OptionsDialog_BoxChecked(self, pokes, rng, give): give("box", rng.choice((6, 7, 7, 8))); pokes[self.m.app + 0x36A, 1] = rng.randrange(2)
    def OptionsDialog_SliderMoved(self, pokes, rng, give): give("slider", rng.choice((4, 5, 5, 6))); low, high = struct.unpack("<2I", struct.pack("<d", rng.choice((0, 1, .5, rng.random())))); give("value", low); give("value high", high)
    def OptionsDialog_Resize(self, pokes, rng, give): pokes[self.m.app + 0x918, 4] = rng.choice((0, 43, 50))
    def PictureButton_IsPointVisible(self, pokes, rng, give): give("x", rng.randrange(-20, 120)); give("y", rng.randrange(-20, 100))
    def BaseDialog_Construct(self, pokes, rng, give): give("buttons", rng.randrange(6)); give("number", rng.randrange(60)); [give(k, t) for k, t in zip(("heading", "words", "foot"), self.texts)]

    def level(self, pokes, rng):
        m = self.m; pokes[m.app + 0x918, 4] = rng.choice((0, 0, 0, 1, 15, 16, 19, 31, 31, 47, 50, 51, 60, 61, 70, 71)); pokes[m.user + 0x50, 4] = rng.choice((40, 35, 1)); pokes[m.app + 0x9E5, 1] = rng.randrange(2); pokes[m.app + 0x91C, 4] = rng.randrange(4); pokes[m.board + 0x17C, 1] = rng.randrange(2); pokes[m.user + 0x54, 4] = rng.choice((0, 5))
        pokes[m.board + 0x561C, 4] = rng.choice((0, 1, 100, 100, 500)); pokes[m.u32(m.board + 0x178) + 0x6C, 4] = rng.randrange(3)
    def ContinueDialog_ButtonReleased(self, pokes, rng, give):
        self.text(0x7E3988)  # the folder of the saved levels
        self.level(pokes, rng); give("button", rng.choice((0, 0, 1, 2, 1000)))
        if rng.random() < .4: pokes[self.m.app + 0x918, 4] = 0; pokes[self.m.user + 0x50, 4] = 35; give("button", 0); pokes[self.m.board + 0x561C, 4] = 100
    def ContinueDialog_RestartSounds(self, pokes, rng, give): self.level(pokes, rng); pokes[self.m.u32(0x731C90) + 0x9F8, 4] = f32(rng.choice((0, 0, 5))); self.lawnless(pokes, rng); pokes[self.m.app + 0x918, 4] = rng.choice((0, 0, 0x13, 0x2F, 5))
    def GameOverDialog_ButtonReleased(self, pokes, rng, give): self.level(pokes, rng); give("button", rng.choice((1, 1, 1000, 1001)))
    def GameOverDialog_Construct(self, pokes, rng, give): self.level(pokes, rng); give("words", rng.choice(self.texts))
    def ContinueDialog_Construct(self, pokes, rng, give): self.level(pokes, rng)
    def PauseDialog_Show(self, pokes, rng, give): self.level(pokes, rng); pokes[self.asked + 0x48, 4] = rng.choice((499, 500, 300))
    def CopySeedDialog_Draw(self, pokes, rng, give):
        self.level(pokes, rng); pokes[self.m.user + 0x50, 4] = rng.randrange(1, 51); pokes[self.m.user + 0x58, 4] = rng.randrange(3); pokes[self.m.user + 0x1EC, 4] = rng.randrange(2); pokes[self.chooser + 0xBC + 60 * 35 + 0x24, 4] = rng.randrange(4); pokes[self.m.board + 0x554C, 4] = rng.randrange(6)
    def CopySeedDialog_MouseDown(self, pokes, rng, give): self.level(pokes, rng); pokes[self.w.number, 4] = rng.choice((0, 2, 9, 10, 24, 24, 25, 25, 42, rng.randrange(45)))

def prepare(b): b.dialogs = Dialogs(b)
def checks(functions, code):
    """Ways that can not happen, by function: the library's checks and memory that is always there."""
    out = {}
    for a, spec in functions.items():
        if not spec[5].startswith(PREFIXES): continue
        lines = code(a); out.update({(spec[0], w): r for w, r in emuwidgets.checks(lines).items()})
        for i, y in enumerate(lines):  # call new; (add esp, 4); some movs; test or cmp eax with 0; je
            if y.mnemonic == "call" and y.op_str == "0x69fd92":
                for k in range(i + 1, min(i + 10, len(lines))):
                    if lines[k].mnemonic == "je": out[spec[0], f"{lines[k].address:#x}->{int(lines[k].op_str, 16):#x}"] = MEMORY; break
                    if lines[k].mnemonic == "call": break
    return out
