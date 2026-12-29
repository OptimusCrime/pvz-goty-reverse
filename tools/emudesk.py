#!/usr/bin/env python3
"""For tools/emutest.py: what the functions about the program, its screens, players and sounds need besides a level.

Objects that lie outside the level (window system, dialogs, a sound that plays, the part that plays music) are stand-ins: every virtual function of theirs
notes its name and arguments, takes as much off the stack as the original's and answers with a number that the cases set. So the order of the calls and
what is handed over is compared, too.
"""
import re, struct
from brief import MD, IMG, ROWS, offset
u32 = lambda a: struct.unpack("<I", IMG[offset(a):offset(a) + 4])[0]

def shown(v): return "stack" if 0x0F000000 <= v < 0x0F100000 else f"{v:#x}"  # a function's own variables lie elsewhere in ours
def pops(address):
    """Bytes that a function takes off the stack."""
    if address in ROWS: lines = MD.disasm(IMG[offset(address):offset(address) + int(ROWS[address]["size"])], address); return max([int(y.op_str or "0", 0) for y in lines if y.mnemonic == "ret"] or [0])
    return 0
BYTES = {("sound 0x1c", 0), ("music 0x8", 2), ("app window mode", 0), ("app window mode", 1), ("app window mode", 2), ("window mode", 0), ("window mode", 1), ("window mode", 2), ("part 0 0x118", 0), ("part 0 0x118", 1), ("button 0x94", 0), ("new AwardScreen", 3), ("new OptionsDialog", 2), ("bar 0x7c", 0), ("bar 0x94", 0), ("start zombie", 2), ("sync player", 0)}  # a truth value: only its byte is set
class Desk:
    def __init__(self, b):
        self.b, self.m = b, b.m; self.answers = {}; self.shared = {}; m = b.m; self.question = m.alloc(4);  # is dialog 0x2F open, while the others are not
        places = b.places; self.originals = {}; self.board_of_app = m.board
        # the program: its own table of functions, but dialogs and deleting are stand-ins
        real = m.u32(m.app); table = m.alloc(0x200); m.write(table, IMG[offset(real):offset(real) + 0x1B8]); m.put(m.app, table)
        dialog = self.thing("dialog", 0x6F1D38, 0x300); parts = [self.thing(f"part {i}", 0x6F1BB0, 0x300) for i in range(3)]; m.put(dialog + 0x180, parts[0], parts[1]); m.put(dialog + 0x194, parts[2])
        for at, name, take in ((0x88, "delete later", 4), (0x124, "dialog?", 4), (0x134, "close dialog", 4), (0x13C, "dialogs", 0), (0x12C, "add dialog", 8), (0xA8, "shut down", 0), (0x110, "window mode", 12)): self.slot(table + at, name, take, "app " + name)
        self.font = m.alloc(8); table = m.alloc(0x40); m.put(self.font, table)  # letters as wide as the case says
        for at, take in ((0x18, 0), (0x1C, 4), (0x20, 4)): self.slot(table + at, f"font {at:#x}", take, "font")
        m.replace(m.u32(table + 0x1C), lambda x: (b.outside.append("width of a line"), x.ret(x.u32(self.answers["font"]) * x.u32(x.arg(0) + 0x14), 4)))
        self.asking = m.alloc(4); self.slot(self.asking, "ask with words", 24, "ask with words"); m.put(self.answers["ask with words"], dialog)  # only put into the table for ZenGarden_SellPlant
        self.dialog = dialog; window = self.thing("window", 0x6FC114, 0x200); m.put(m.app + 0x320, window); m.put(m.app + 0xD0, 0, 0x3FF00000, 0, 0x3FF00000)
        screens = [self.thing(f"screen {i}", 0x6FBFF4, 0x400) for i in range(4)]; m.put(screens[0] + 0x168, screens[1]); m.put(screens[1] + 0x19C, screens[2])
        self.screens = screens; m.put(m.app + 0x870, screens[0]); m.put(m.app + 0x878, *screens[1:4])
        self.replace(0x45C300, "clear list", 0, "esi"); self.replace(0x535760, "delete face", 0, "edi"); self.replace(0x470430, "save player", 4); self.replace(0x5CD4C0, "no late time", 4)
        # what builds or takes down whole screens and levels, and the framework's own: only noted
        for at, name, take, reg in ((0x40E3F0, "start level", 4, None), (0x40F250, "begin play", 0, "eax"), (0x43EE90, "start intro", 4, None), (0x43DB80, "load step", 4, None), (0x43FD50, "lawn of intro", 4, None), (0x440990, "lost", 4, None), (0x445190, "advert", 4, None), (0x4458E0, "opening", 0, "eax"), (0x40BED0, "leave board", 0, "esi"),
                                    (0x455330, "pause dialog", 4, None), (0x5DD410, "update once", 0, "ecx"), (0x5DD5A0, "loop", 0, "ecx"), (0x5D9A80, "debug key", 4, None), (0x5DC200, "screen mode", 12, None), (0x63AB80, "argument", 8, None),
                                    (0x5E0480, "pointer", 4, None), (0x44C830, "mouse on button", 0, "esi"), (0x455530, "ask", 28, None), (0x44CA60, "words of button", 4, None), (0x550990, "widget", 0, "ecx")): self.replace(at, name, take, reg)
        # texts: names in brackets and braces are put in by a stand-in that works on real letters
        def text(at): n = m.u32(at + 0x14); a = m.u32(at + 4) if m.u32(at + 0x18) >= 16 else at + 4; return m.read(a, n)
        def make(at, t): room = 15 if len(t) < 16 else len(t) | 15; a = at + 4 if room == 15 else m.alloc(room + 1); room > 15 and m.put(at + 4, a); m.write(a, t + b"\0"); m.put(at + 0x14, len(t), room)
        def letters(a): t = m.read(a, 200); return t[:t.index(b"\0")]
        note = lambda *w: b.outside.append("text: " + " | ".join(map(str, w)))
        def fill(x):
            pattern = letters(x.arg(1)); values, i = [], 2
            for kind in re.findall(rb"%[-0-9.]*[a-z]", pattern): v = x.arg(i); i += 1; values.append(letters(v) if kind == b"%s" else v - (v >> 31 << 32))
            make(x.arg(0), pattern % tuple(values)); note(pattern, values); x.ret(x.arg(0), 0)
        def found(x): t = text(x.ecx); note("find", t); make(x.arg(0), b"<" + t[:12] + b">" + b"." * 20 * x.u32(self.long)); x.ret(x.arg(0), 0)
        def money(x): note("money", x.arg(1)); make(x.arg(0), b"$" + str(10 * x.arg(1)).encode() + b"0" * 20 * x.u32(self.long)); x.ret(x.arg(0), 8)
        def chosen(x): note("chosen name"); make(x.esi, b"Some" + b"body" * 5 * x.u32(self.long)); x.ret(x.esi, 0)
        self.long = m.alloc(4); cell = self.answers["text exists"] = m.alloc(4)
        def exists(x): note("exists", text(x.edx)); x.ret(x.u32(cell), 0)
        def thousands(x): v = x.i32(x.esp + 8); note("thousands", v); make(x.arg(0), f"{v:,}".encode()); x.ret(x.arg(0), 0)
        for at, act in ((0x607010, fill), (0x527B80, found), (0x606380, thousands), (0x45B6F0, money), (0x527E40, exists), (0x52B650, chosen)): m.replace(at, act); b.silent.add(m.stand_ins[at])
        self.words = [m.alloc(0x1C) for _ in range(6)]; make(m.user, b"Somebody")
        for a, t in zip(self.words, (b"", b"a {MOUTH_BIG_SMILE}", b"{MOUTH_SMALL_SMILE} b", b"{MOUTH_BIG_OH}", b"{MOUTH_SMALL_OH}{SHAKE}", b"plain")): make(a, t)
        for i in (0x5F, 0x6A, 0x44, 0x75, 0x76, *(m.u32(0x726978 + 36 * k + 8) for k in range(40, 49))): m.call(0x47B660, i, 1)
        # the choice of plants, before its first update
        s = self.chooser = m.alloc(0xD58); m.put(s + 0xD28, m.app, m.board); m.put(s, self.table("choice", 0x6F9180)); m.put(m.app + 0x874, s)
        for i in range(49): m.put(s + 0xBC + 60 * i, 22 + 53 * (i % 8), 128 + 73 * (i // 8), 0, 0, 0, 0, 0, 0, i, 4 if i == 48 else 3, 0, 0, 0, -1, 0)
        for i, k in enumerate((1, 8, 16, 33)): m.put(s + 0xBC + 60 * k + 0x24, 1, i)
        m.put(s + 0xD3C, 4); m.write(s + 0x65, b"\1"); buttons = [m.alloc(0x120) for _ in range(7)]; m.put(s + 0xA0, *buttons); self.buttons = buttons; tip = m.alloc(0x100); m.put(s + 0xD40, tip)
        for i, q in enumerate(buttons): m.put(q + 0x10, 60 * i, 545, 100, 30)
        # sounds: some places taken; music with three copies
        sounds = m.u32(m.app + 0x884); m.write(sounds, bytes(0x4000)); kinds = m.u32(0x731C90); m.put(0x731C94, 6); playing = self.thing("sound", None, 0x40, {0: 4, 4: 0, 8: 0, 0xC: 8, 0x10: 8, 0x14: 8, 0x18: 4, 0x1C: 8, 0x20: 0, 0x24: 0, 0x28: 0, 0x2C: 0})
        self.herd = [m.add_zombie(0, i % 5, 500 + 20 * i) for i in range(12)]
        self.replace(0x63E300, "licence", 0, quiet=True); self.licence = m.alloc(0x40)  # the licence client itself is not run: only its yes or no
        for i in range(6): m.put(kinds + 0x34 * i, i, (0.0, 2.0, 0.0, 5.0, 0.0, 1.0)[i]); m.put(kinds + 0x34 * i + 0x30, (0, 16, 1, 2, 4, 24)[i]); m.put(sounds + 0xA4 * i + 0x14 * i, playing, 1, 0, 0); m.put(sounds + 0xA4 * i + 0xA0, -1)
        music = m.u32(m.app + 0x95C); m.put(music, m.app, self.thing("music", None, 0x40, {0: 4, 4: 8, 8: 12, 0xC: 4, 0x10: 4, 0x14: 0, 0x18: 0, 0x1C: 0, 0x20: 20, 0x24: 8, 0x28: 4, 0x2C: 4, 0x30: 0, 0x34: 8, 0x38: 12}), 1, 1, 2, 3)
        m.put(music + 0x18, -1); output = m.u32(music + 4); m.put(m.app + 0x3A8, output)
        # the files of the score, a search tree by number: 1 to 3, and 4 a recording; under the output's own fields
        end, *files = [m.alloc(0x48) for _ in range(5)]; proxy = m.alloc(4); m.put(proxy, output + 4); m.put(output + 4, proxy); m.put(output + 0x1C, end, 4); m.write(end + 0x40, b"\1\1"); m.put(end, files[0], files[1], files[3])
        for i, f in enumerate(files): m.put(f, end, files[1], end, 0, i + 1, 0, 0 if i == 3 else 0x100 + i, 0x200 if i == 3 else 0, 0, 0x3FE00000, 0, 0, 0, 0x3FE80000)
        m.put(files[1], files[0], end, files[2]); m.put(files[2] + 8, files[3]); m.put(files[3] + 4, files[2])
        library = m.alloc(0x200); m.put(0x731D84, library); self.orders = {0x100 + i: m.alloc(4) for i in range(3)} | {0x200: m.alloc(4)}
        for at, take in {0x3C: 4, 0x40: 8, 0x48: 16, 0x50: 12, 0x54: 4, 0x58: 8, 0xA4: 8, 0xA8: 12}.items(): self.slot(library + at, f"library {at:#x}", take, "library")
        code = m.alloc(16); m.put(library + 0xB0, code); m.replace(code, lambda x: x.ret(x.u32(self.orders.get(x.arg(0), self.orders[0x100])), 4))
        # the sounds are the original's own here, what they give to the system is noted
        for at in (0x5237C0, 0x45BB90, 0x461910, 0x45F410): m.write(at, IMG[offset(at):offset(at) + 5])
        m.u.ctl_flush_tb(); self.replace(0x5E0890, "sample", 4); self.playing = playing; self.sounds = sounds; self.kinds = kinds; self.music = music; number = m.alloc(16); m.put(number, 31, 32, 33)
        for i in range(6): m.put(kinds + 0x34 * i + 8, *[number + 4 * (k % 3) if k < (1, 3, 10, 2, 4, 2)[i] else 0 for k in range(10)])
        for i in range(6, 110): m.put(kinds + 0x34 * i + 8, number)  # every other kind has one recording: without any the original divides by 0
        out = m.alloc(16); table = m.alloc(0x40); m.put(out, table); self.slot(table + 0x20, "make sound", 4, "make sound"); m.put(self.answers["make sound"], playing); m.put(m.app + 0x514, out); m.write(m.app + 0x9E5, b"\0")
        self.buffer = m.alloc(16); table = m.alloc(0x40); m.put(self.buffer, table); self.slot(table + 0x34, "go to", 8, "any"); code = m.alloc(16); m.put(table + 0x10, code); m.replace(code, lambda x: (x.put(x.arg(1), 777), x.ret(0, 12)))
        places |= {"SoundPlace*": [sounds, sounds + 0xA4 + 0x14]}
        places |= {"SeedChooser*": [s], "Music*": [music], "SoundVoices*": [sounds], "Dialog*": [dialog]}
        for name, size, app, table_ in (("StoreScreen*", 0x1E0, 0x16C, 0x6FAD08), ("ChallengeScreen*", 0x1F0, 0x1D8, 0x6EEC88), ("AwardScreen*", 0xE0, 0xB0, 0x6EDCF8 if False else 0x6ED9F0)):
            a = m.alloc(size); m.put(a, self.table(name[:-1], table_)); m.put(a + app, m.app); places[name] = [a]
        store, games, award = (places[n][0] for n in ("StoreScreen*", "ChallengeScreen*", "AwardScreen*")); self.store, self.games, self.award = store, games, award
        self.menu_button = self.thing("menu button", None, 0x120, {0x10: 4})
        for i in range(4): m.put(store + 0x170 + 4 * i, self.thing("button", None, 0x120, {0x94: 4}))
        m.put(games + 0xA4, *[0xB0000 + i for i in range(77)]); m.put(award + 0xA0, *buttons[:3]); m.write(store + 0x228, m.read(m.board + 0xFC, 0x1C)); m.put(store + 0x1C8, -1); places |= {"StoreButtons*": [store + 0xA0], "ChallengeButtons*": [games + 0xA0]}
        self.replace(0x54D270, "joins window", 4, "ecx"); self.replace(0x54D330, "leaves window", 4, "ecx"); self.replace(0x5CE530, "framework closes dialog", 4, "ecx"); self.replace(0x49A650, "over the shop", 4); self.replace(0x435560, "draw coin", 4, "ebx"); self.replace(0x530DB0, "lesson in garden", 0, "ecx"); self.replace(0x5D3FC0, "erase file", 4, "ecx"); self.replace(0x454400, "level or saved", 4)
        # screens and dialogs are not built: their constructors give what is here already
        slider = self.thing("slider", 0x6FBFF4, 0x200); almanac = self.thing("almanac", 0x6EB4F8, 0x910); m.put(almanac + 0x1A4, slider); m.put(almanac + 0x48, 700, 500); m.put(store + 0x48, 800, 600); board = self.thing("new board", 0x6ECC60, 0x57D8); m.put(board + 0x160, buttons[3]); m.put(board + 0xA4, m.app); self.new_board = board
        places |= {"AlmanacScreen*": [almanac]}; sliders = [self.thing("bar", None, 0x120, {0x7C: 4, 0x94: 4, 0xA0: 16, 0x124: 8, 0x44: 0}) for _ in range(4)]; listener = self.thing("listener", None, 0x20, {0: 12}); picture = m.alloc(0x60); m.put(picture + 0x48, 24); places["AlmanacSlider*"] = sliders
        ends = [self.thing("bar", None, 0x120, {0x7C: 4, 0x94: 4, 0xA0: 16, 0x124: 8, 0x44: 0}) for _ in range(2)]; [m.put(q + 0x48, 24, 24) for q in ends]
        for i, q in enumerate(sliders): m.put(q + 0x48, 300 + i, 200 + i); m.put(q + 0xA4, *((0, 0) if i == 0 else ends)); m.write(q + 0xD0, bytes([i & 1])); m.put(q + 0xD4, 8 if i == 2 else 0); m.put(q + 0xB0, 5 + i, 0, 0.0, 0x40240000, 0.0, 0x40590000, 0.0, 0x40340000); m.put(q + 0xFC, listener); m.write(q + 0x64, b"\1"); m.write(q + 0xAC, bytes([i >> 1]))
        m.put(almanac + 0x1A4, sliders[1]); m.put(almanac + 0x190, m.app, *buttons[:4]); m.write(almanac + 0x65, b"\1"); m.put(almanac + 0x81C, 500, 300, 200, 150); self.almanac = almanac; self.bars = sliders; pool = m.alloc(16); m.put(m.app + 0x938, pool); pictured, enemy = m.alloc(0x14C), m.alloc(0x164)
        for at, name, take, reg, what in ((0x46A260, "update plant", 0, "eax", 0), (0x53F850, "update zombie", 0, "eax", 0), (0x536A90, "new zombie", 0, None, enemy), (0x536B00, "start zombie", 20, "eax", 0), (0x46DE50, "remove plant", 4, None, 0), (0x544FB0, "remove zombie", 0, "ecx", 0), (0x546410, "free zombie", 0, "esi", 0), (0x463E60, None, 0, None, 0),
                                          (0x433590, "tip of games", 0, "ecx", 0), (0x49B2C0, "buy", 8, None, 0), (0x45B550, "report", 0, "eax", 0), (0x45F410, "lay out letters", 4, None, 0), (0x44EB90, "sync player", 4, "ecx", 0), (0x472E20, "player by name", 8, None, m.user)):
            if name: self.replace(at, name, take, reg); m.put(self.answers[name], what)
        self.new_plant, self.new_zombie = pictured, enemy
        made = self.made = self.thing("made", 0x6F1D38, 0x300); m.put(made + 0x48, 401, 300)
        for at, name, take, reg, what in ((0x498920, "StoreScreen", 8, None, store), (0x491B50, "SeedChooser", 4, "edi", s), (0x40B060, "Board", 4, "ecx", board), (0x4378B0, "CreditScreen", 4, "ecx", made), (0x431870, "ChallengeScreen", 12, None, games), (0x407290, "AwardScreen", 16, None, award), (0x44D1F0, "MainMenu", 8, None, made), (0x436E40, "ContinueDialog", 4, "ecx", made),
                                          (0x52AFC0, "UserDialog", 8, None, made), (0x462290, "OptionsDialog", 12, None, made), (0x45CB20, "BaseDialog", 28, "ecx", made), (0x401B20, "AlmanacScreen", 8, None, almanac)): self.replace(at, "new " + name, take, reg if name != "SeedChooser" else None); m.put(self.answers["new " + name], what)
        for at, name, take, reg in ((0x45D360, "dialog leaves", 4, "ecx"), (0x432460, "lay out", 4, None), (0x60E550, "forget picture", 4, "ecx"), (0x41F200, "achievements", 4, None), (0x40E1C0, "next round", 4, None), (0x416820, "save record", 0, "eax"), (0x550750, "resize", 16, "ecx"), (0x528E00, "size of tip", 0, "ecx"), (0x605490, None, 0, None)): name and self.replace(at, name, take, reg)
        m.replace(0x605490, lambda x: (make(x.arg(0), b"C:/dat/" + b"a" * 20 * x.u32(self.long)), x.ret(x.arg(0), 0))); b.silent.add(m.stand_ins[0x605490]); m.put(0x72ED7C, picture); m.put(picture + 0x24, 423, 498)
        read = lambda x, a: x.read(x.u32(a + 4) if x.u32(a + 0x18) > 15 else a + 4, x.u32(a + 0x14)); self.saved_level = m.alloc(4)
        for at, word, where, value in ((0x606B90, "make folders", 0, lambda x: 1), (0x4906F0, "save level", 1, lambda x: 1), (0x4905D0, "load level", 1, lambda x: x.u32(self.saved_level))):  # files, with the name they are given
            m.replace(at, lambda x, word=word, where=where, value=value: (b.outside.append(f"{word} {read(x, x.arg(where))}"), x.ret(value(x))))
        for at in (0x5FCC90, 0x5FCD20): self.replace(at, f"timer {at:#x}", 0, quiet=True)
        self.texts = [m.alloc(0x1C) for _ in range(8)]; self.names = [m.alloc(0x40) for _ in range(8)]; wide = (b"[NAME]", b"[A]", b"[]", b"plain {COUNT} and more letters", b"", b"a\rb\r\rc {COUNT}", b"(NO)", b"[A_NAME_THAT_IS_LONG]"); places |= {"Text*": self.texts}
        for a, n, t in zip(self.texts, self.names, wide): make(a, t); m.write(n, t + b"\0")
        self.word = m.alloc(0x10); m.write(self.word, b"{COUNT}\0"); faces = [m.alloc(72) for _ in range(2)]; [m.put(f, *range(i, i + 18)) for i, f in enumerate(faces)]; places["ZombieFace*"] = faces; places.setdefault("ToolTip*", []).append(tip); [m.put(tip + k + 0x18, 15) for k in (0, 0x1C, 0x38)]
        head, first = m.alloc(0x10), m.alloc(0x10); boxes = [self.thing(f"box {i}", None, 0x200, {0: 0}) for i in range(1)]; m.put(head, first, first); m.put(first, head, head, boxes[0]); lists = m.alloc(8); m.put(lists, m.app + 0x344); m.put(m.app + 0x344, lists); m.put(m.app + 0x358, head); self.box = boxes[0]
    def slot(self, at, name, take, answer):
        """One stand-in, its address written to at."""
        m = self.m; code = m.alloc(16); m.put(at, code); cell = self.answers.setdefault(answer, self.m.alloc(4))
        of = lambda x: "" if name.startswith("library") or name == "go to" else f" of {x.ecx:#x}"
        which = self.which = getattr(self, "which", None) or m.alloc(4)  # 0: any dialog is shown when the answer says so, else only this one
        def act(x): self.b.outside.append(f"{name}({', '.join(f'{shown(x.arg(i) & (255 if (name, i) in BYTES else 0xFFFFFFFF))}' for i in range(take // 4))}){of(x)}"); x.ret((x.u32(cell) if name != "dialog?" or x.u32(which) in (0, x.arg(0)) else 0) or ("dialog?" in name and x.arg(0) == 0x2F and x.u32(self.question)), take)
        m.replace(code, act)
    def replace(self, address, name, take, register=None, quiet=False):
        """A function of the original that is only noted."""
        cell = self.answers.setdefault(name, self.m.alloc(4))
        def act(x): quiet or self.b.outside.append(f"{name}({', '.join(f'{shown(x.arg(i) & (255 if (name, i) in BYTES else 0xFFFFFFFF))}' for i in range(take // 4))}{shown(getattr(x, register)) if register else ''})"); x.ret(x.u32(cell), take)
        def gone(x): at = x.ecx + 0xEC; self.b.pages.add(at >> 12); self.m.write(at, b"\1"); act(x)  # as the original does (0x5450E2): it is asked again right after
        self.m.replace(address, gone if name == "remove zombie" else act)
        if quiet: self.b.silent.add(self.m.stand_ins[address])
    def table(self, name, like, known=None):
        """A table of stand-ins: like the original's at this address, or of known places."""
        known = known or {4 * i: pops(u32(like + 4 * i)) for i in range(76) if 0x401000 <= u32(like + 4 * i) < 0x6D5000}; t = self.m.alloc(0x200)
        for at, take in known.items():
            own = any(n == f"{name} {at:#x}" for n, _ in BYTES); key = (f"{name} {at:#x}" if own else f"virtual {at:#x}", take)  # stand-ins are few: the same one for all objects, it notes whose it is
            if key not in self.shared: self.slot(t + at, *key, "any"); self.shared[key] = self.m.u32(t + at)
            self.m.put(t + at, self.shared[key])
        return t
    def thing(self, name, like, size, known=None): a = self.m.alloc(size); self.m.put(a, self.table(name, like, known)); return a
    def case(self, pokes, rng, name="", exact=(), give=None):
        """Other answers, players and modes. give(argument, value) sets an argument by its name."""
        m = self.m; exact = list(exact); small = [x for x in exact if 0 <= x < 73] or [0]
        if rng.random() < .1: pokes[m.app + 0x918, 4] = rng.choice(small)
        if rng.random() < .1: pokes[m.user + 0x50, 4] = pokes[m.board + 0x5568, 4] = rng.choice([x for x in small if 0 < x < 52] or [1])
        if rng.random() < .3: pokes[m.board + 0x5564, 4] = rng.randrange(6)
        if rng.random() < .1: pokes[m.app + 0x91C, 4] = rng.choice((2, 3, 4))
        if rng.random() < .02: pokes[m.app + 0x94C, 4] = 0
        if rng.random() < .1: pokes[m.user + 0x374, 4] = 1; pokes[m.user + 0x58, 4] = 0; pokes[m.user + 0x50, 4] = rng.choice((5, 14, 20, 24, 30))
        if rng.random() < .1: a = rng.choice(self.b.places["Animation*"]); pokes[a + 0x9C, 4] = m.u32(a + 0x9C) + 0x10000
        if give and name in ("Music_Play", "Tune_Start", "Tune_BeginOrder", "Tune_Handle"):
            if rng.random() < .8: give("tune", rng.choice(range(1, 14))); give("copy", rng.choice((1, 2, 3, 4))); give("file", rng.choice((1, 2, 3, 4)))
            if rng.random() < .5: give("order", -1); give("place", -1)
        if name == "Music_UpdateBurst": pokes.update({(z + 0xEC, 1): 1 for z in self.herd[rng.choice((0, 1, 6, 12, 99)):]}); pokes[self.music + 0x28, 4] = rng.choice((0, 1, 2, 100, 101, 102, 400)); pokes[self.music + 0x34, 4] = rng.choice((0, 1, 2, 100, 101, 400)); pokes[self.music + 0x18, 4] = rng.choice((0xFFFFFFFF, 1, 2, 0))
        if name == "Music_UpdateBurst" and rng.random() < .2: pokes[self.music + 0x18, 4] = 0xFFFFFFFF; pokes[self.music + 0x28, 4] = 0
        if name == "Music_UpdateBurst" and rng.random() < .3: pokes[self.music + 8, 4] = 2; pokes[self.music + 0x2C, 4] = 1; pokes[self.music + 0x30, 4] = 7; [pokes.__setitem__((cell, 4), rng.choice((8, 9, 253 << 16 | 8, 7))) for cell in self.orders.values()]
        if name == "Sound_Play" and rng.random() < .5:
            for i in range(6): pokes[self.sounds + 0xA4 * i + 0xA0, 4] = rng.randrange(4); pokes.update({(self.sounds + 0xA4 * i + 0x14 * k + 4, 4): rng.choice((0, 1, 1, 1)) for k in range(8)})
        if name == "SeedChooser_CheckWarnings" and rng.random() < .3:
            pokes[m.app + 0x918, 4] = rng.choice((1, 3, 4, 11, 15)); pokes[m.app + 0x91C, 4] = 2; pokes[m.u32(m.board + 0x178) + 0x6C, 4] = 1; pokes[m.board + 0x5564, 4] = rng.choice((0, 2, 3)); pokes.update({(self.chooser + 0xBC + 60 * k + 0x24, 4): 3 for k in (1, 8, 9, 16, 19, 24, 41) if rng.random() < .9})
        if name.startswith("SeedChooser"):
            for k in {x for x in exact if 0 <= x < 49}:
                if rng.random() < .3: pokes[self.chooser + 0xBC + 60 * k + 0x24, 4] = 1
            if rng.random() < .4: pokes[self.chooser + 0xD50, 4] = 1; pokes[self.chooser + 0xD54, 4] = rng.choice((1, 99, 100, 101, 249, 250, 251, 349, 350))
            if rng.random() < .6 and exact: give("letter", rng.choice(exact) & 0xFF)
            if rng.random() < .5: pokes[self.chooser + 0xD48, 4] = 30 + 53 * rng.randrange(8); pokes[self.chooser + 0xD4C, 4] = 140 + 73 * rng.randrange(6)
            if rng.random() < .3: k = rng.randrange(48); pokes[self.chooser + 0xBC + 60 * k + 0x24, 4] = 1; pokes[self.chooser + 0xBC + 60 * k + 0x38, 1] = rng.randrange(2); pokes[self.chooser + 0xD48, 4] = 30 + 53 * (k % 8); pokes[self.chooser + 0xD4C, 4] = 140 + 73 * (k // 8)
            if rng.random() < .3: k = rng.randrange(49); pokes[self.chooser + 0xBC + 60 * k + 0x2C, 1] = 1; pokes[self.chooser + 0xBC + 60 * k + 0x30, 4] = 99; pokes[self.chooser + 0xBC + 60 * k + 0x24, 4] = 1
            if rng.random() < .1: pokes[self.chooser + 0xBC + 60 * 48 + 0x24, 4] = 3
            if rng.random() < .3: c = self.chooser + 0xBC; pokes.update({(c + 60 * 33 + 0x24, 4): 3, (c + 60 * 48 + 0x24, 4): 1, (c + 60 * 48 + 0x28, 4): 3, (c + 60 * 48 + 0x2C, 1): 1, (c + 60 * 48 + 0x34, 4): rng.choice((0xFFFFFFFF, 3, 20)), (m.user + 0x20C, 4): 1})
            if name == "SeedChooser_FillRandom" and rng.random() < .5: pokes[m.user + 0x58, 4] = 1; pokes.update({(m.user + 0x1EC + 4 * i, 4): 1 for i in range(9)}); pokes.update({(0x7E2E00 + 4 * (n % 624), 4): rng.getrandbits(32) for i in (m.u32(0x7E2E00 + 0x9C0),) for n in range(i, i + 20)})
            if rng.random() < .3: pokes[self.chooser + 0xD3C, 4] = m.u32(m.u32(m.board + 0x15C) + 0x24)
            if rng.random() < .3: pokes[m.app + 0x918, 4] = 0; pokes[m.board + 0x5568, 4] = rng.choice((11, 11, 21, 41)); pokes[m.user + 0x58, 4] = rng.choice((0, 0, 1))
            if rng.random() < .3: pokes[m.user + 0x50, 4] = rng.choice((5, 10, 48, 49, 50, 51)); pokes[m.user + 0x58, 4] = 0
        if rng.random() < .3: pokes[m.app + 0x35C, 4] = rng.choice((0, 1, 1, 2)); pokes[self.box + 0x158, 4] = rng.choice((0, 28, 49, 50, 3))
        if name.startswith(("Text_", "Achievements_", "Level_", "ToolTip_", "Tutorial_", "Player_Add", "Message_", "AlmanacS", "GameApp_", "App_")) and give:
            give("letters", rng.choice(self.names)); give("one", rng.choice(self.names)); give("many", rng.choice(self.names)); give("name", self.word if name.startswith("Text_Repl") else rng.choice((*self.names, 0))); give("in", rng.choice(self.texts)); give("by", rng.choice(self.texts)); give("text", rng.choice(self.texts)); give("count", rng.choice((1, 1, 2, 77))); give("row", rng.randrange(20)); give("level", rng.randrange(-3, 75)); name == "Player_AddZombatar" or give("player", rng.randrange(9))
            for at, size, values in ((0x4848, 4, (0, 1, 99, 100)), (0x54, 4, (0, 5)), (0x374, 4, (0, 1))): pokes[m.user + at, size] = rng.choice(values)
            pokes[m.app + 0x340, 4] = rng.choice((0, 0, 1)); pokes[m.board + 0x5614, 1] = rng.choice((0, 1, 1, 1)); pokes[m.board + 0x17C, 1] = rng.choice((0, 0, 1)); pokes[self.answers["framework closes dialog"], 4] = rng.randrange(2); pokes[self.answers["achievements"], 4] = rng.randrange(2); pokes[self.answers["level or saved"], 4] = rng.randrange(2)
            if name in ("App_CheckLevelDone", "App_AfterLevelDone") and rng.random() < .8:
                mode = rng.choice((0, 0, 0, 0, 0xFFFFFFFF, 1, 3, 5, 6, 10, 11, 15, 16, 17, 30, 51, 53, 54, 60, 61, 63, 64, 70)); pokes[m.app + 0x918, 4] = mode; pokes[m.board + 0x5568, 4] = rng.choice((1, 9, 19, 29, 34, 39, 49, 50, 50, 51, 7)); pokes[m.user + 0x58, 4] = rng.choice((0, 0, 1, 2))
                if rng.random() < .5: wins = rng.randrange(20); pokes.update({(m.user + 0x58 + 4 * k, 4): 10 for k in range(1, 72) if rng.randrange(20) < wins and k != mode})
                if rng.random() < .3: pokes.update({(m.user + 0x58 + 4 * k, 4): 10 for k in range(1, 9)}); pokes[m.app + 0x918, 4] = rng.choice((9, 10)); pokes[m.user + 0x58, 4] = 1
            if name == "Message_Font": pokes[self.b.places["Message*"][0] + 0x8C, 4] = rng.choice((0, 1, 15, 16, 17, 18, 19))
            if name == "Message_Clear": pokes.update({(self.b.places["Message*"][0] + 0x90 + 4 * k, 4): m.u32(rng.choice(self.b.places["Animation*"]) + 0x9C) for k in range(3)}); pokes[m.app + 0x940, 4] = rng.choice((0, m.effects, m.effects))
            if name == "Tutorial_ShowArrow" and "Particles*" in self.b.places: pokes[m.board + 0x55A0, 4] = m.u32(rng.choice(self.b.places["Particles*"]) + 0x28) + rng.choice((0, 0, 0x10000)) if rng.random() < .8 else 0
        if name.startswith("Almanac"):
            a = self.almanac; pokes[a + 0x1A8, 4] = rng.randrange(3); pokes[a + 0x65, 1] = rng.choice((0, 1, 1, 1)); pokes[a + 0x1BC, 4] = rng.choice((*range(49), 23, 47, 33, 35, 11)); pokes[a + 0x1C0, 4] = rng.randrange(26); give("page", rng.randrange(4)); give("kind", rng.choice((*range(28), 19, 19, 9, 13, 24))); k = rng.randrange(49); x, y = rng.choice(((k % 8 * 52 + 30, k // 8 * 78 + 100), (k % 5 * 85 + 30, k // 5 * 80 + 90), (25, 30), (200, 490), (550, 350), (rng.randrange(800), rng.randrange(600))))
            give("x", x); give("y", y); keys = m.u32(m.app + 0x320); pokes[keys + 0x108, 4] = x; pokes[keys + 0x10C, 4] = y; give("turned", rng.choice((-1, 0, 1, 120))); pokes[m.app + 0x9E4, 1] = rng.choice((0, 0, 1)); pokes[m.user + 0x58, 4] = rng.choice((0, 0, 1, 1, 2, 3)); pokes[m.user + 0x1EC, 4] = rng.randrange(2); row = 0x723B18 + 28 * rng.randrange(26) + 12; pokes[m.user + 0x50, 4] = rng.choice((m.u32(row), rng.randrange(1, 51), 48, 49)); pokes.update({(0x72EB18 + k, 1): rng.randrange(2) for k in range(26)})
            if rng.random() < .6: pokes[a + 0x1C4, 4] = rng.choice((0, self.new_plant)); pokes[a + 0x1C8, 4] = rng.choice((0, self.new_zombie)); pokes[a + 0x1CC, 4] = rng.choice((0, self.new_zombie)); pokes[a + 0x1D0, 4] = rng.choice((0, self.new_zombie))
            if rng.random() < .05: pokes.update({(a + 0x1CC + 4 * k, 4): self.new_zombie for k in range(400)})
            for q in self.buttons[:4]:
                for at in (0x20, 0x22, 0x105): pokes[q + at, 1] = int(rng.random() < (.3 if at == 0x20 else .15))
            bar = rng.choice(self.bars); give("slider", bar); ends = [m.u32(self.bars[1] + 0xA4), m.u32(self.bars[1] + 0xA8)]; pokes[bar + 0xAC, 1] = rng.randrange(2); pokes[bar + 0xD4, 4] = rng.choice((0, 0, 9)); pokes[self.bars[1] + 0x64, 1] = rng.choice((0, 1, 1)); hang = rng.choice(((0, 0), ends, ends, (ends[0], 0), (0, ends[1])))
            if name != "AlmanacSlider_Resize" or not m.read(bar + 0xD0, 1)[0]: lying = rng.randrange(2) if name != "AlmanacSlider_Resize" else 0; pokes[bar + 0xD0, 1] = lying; pokes[bar + 0xA4, 4], pokes[bar + 0xA8, 4] = hang if not (name == "AlmanacSlider_ClampValue" and 0 in hang and any(hang)) or rng.random() < .1 else ends
            for at in (0xB8, 0xC0, 0xC8): pokes[bar + at + 4, 4] = rng.choice((0, 0xC0000000, 0x40240000, 0x40590000, 0x40340000, 0x40490000))
        if name.startswith(("AwardScreen", "ChallengeScreen")):
            pokes[m.app + 0x915, 1] = rng.randrange(2); pokes[self.answers["app dialog?"], 4] = rng.choice((0, 0, 0, self.dialog)); give("button", rng.choice((99, 100, 100, 199, 200, 235, 271, 272, 299, 300, 303, 304))); give("row", rng.choice((*range(72), *range(10, 15)))); give("clicks", rng.choice((1, 1, 1, 2)))
            for q in self.buttons[:3]:
                for at in (0x20, 0x22, 0x105): pokes[q + at, 1] = int(rng.random() < (.7 if at == 0x20 else .15))
            if rng.random() < .8: pokes[m.app + 0x918, 4] = rng.choice((0, 0, 0, 0, 1, 15, 16, 30, 51, 60, 70, 71)); pokes[m.user + 0x50, 4] = rng.choice((1, 1, 15, 25, 25, 35, 42, 45, 3, 10, 20, 30, 40, 50)); pokes[m.user + 0x58, 4] = rng.choice((0, 0, 1)); pokes[m.app + 0x9E4, 1] = rng.choice((0, 1)); pokes[self.store + 0x246, 1] = rng.choice((0, 0, 1)); pokes[m.user + 0x374, 4] = rng.randrange(2)
            if name.startswith("ChallengeScreen") and rng.random() < .8: wins = rng.randrange(20); pokes.update({(m.user + 0x58 + 4 * k, 4): 10 for k in range(1, 72) if rng.randrange(20) < wins}); pokes[m.app + 0x918, 4] = rng.choice((0, 71)); pokes[m.app + 0x91C, 4] = rng.choice((2, 3))
        if name.startswith(("Store", "AwardScreen", "ChallengeScreen", "CrazyDave")):
            if not name.startswith("ChallengeScreen"): give("button", rng.choice(exact or [0]) if rng.random() < .5 else rng.randrange(98, 105))
            give("letter", rng.choice((*(exact or [0]), 65)) & 0xFF); give("item", rng.randrange(-1, 31)); give("place", rng.randrange(9)); give("page", rng.randrange(4)); give("game", rng.randrange(72)); s = self.store
            if rng.random() < .7: pokes[m.user + 0x50, 4] = rng.choice((10, 20, 30, 34, 35, 40, 41, 42, 45, 49, 50)); pokes[m.user + 0x58, 4] = rng.choice((0, 0, 1))
            if rng.random() < .8: pokes[m.app + 0x964, 4] = rng.randrange(7); pokes[m.app + 0x970, 4] = rng.choice([x - d for x in exact if 300 < x < 4000 for d in (0, 0, 1)] + [303, 301, 0xFFFFFFFF, 2601, 602, 3100])
            for at, size, values in ((0x1A4, 1, (0, 1)), (0x248, 1, (0, 1)), (0x1CC, 1, (0, 0, 0, 1)), (0x1CD, 1, (0, 0, 0, 0, 1)), (0x244, 1, (0, 1)), (0x247, 1, (0, 1)), (0x1B0, 4, range(4)), (0x1B8, 4, (0, 0, 1, 2, 35, 36, 37)), (0x1A0, 4, (0, 0, 1, 2)), (0x1A8, 4, (0, 1, 2)), (0x1AC, 4, (2015, 2016, 2017, 2018, 0)), (0x1C8, 4, (0xFFFFFFFF, 0xFFFFFFFF, 301)), (0x180, 4, (5, 118, 119, 120, 121))):
                if rng.random() < .5: pokes[s + at, size] = rng.choice(values)
            for at, size, values in ((0x1E0, 4, range(4)), (0x1E4, 1, (0, 0, 0, 1))):
                if rng.random() < .5: pokes[self.games + at, size] = rng.choice(values)
            for at, size, values in ((0xB8, 4, range(5)), (0xAC, 1, (0, 1)), (0xAD, 1, (0, 1))):
                if rng.random() < .5: pokes[self.award + at, size] = rng.choice(values)
            if name == "StoreScreen_Update" and rng.random() < .4: pokes.update({(s + 0x1A0, 4): 1, (s + 0x1A4, 1): 0, (s + 0x1B8, 4): 0, (s + 0x1C8, 4): 0xFFFFFFFF, (s + 0x1CD, 1): 0, (m.app + 0x964, 4): 3})
            if name == "Store_NextLine" and rng.random() < .3: pokes[m.app + 0x970, 4] = rng.choice((901, 1001)); pokes[self.answers["text exists"], 4] = 1; pokes[s + 0x1A4, 1] = 1; pokes[m.user + 0x54, 4] = rng.choice((-200 & 0xFFFFFFFF, -100 & 0xFFFFFFFF, -90 & 0xFFFFFFFF))
            words = rng.choice(self.words); pokes.update({(m.app + 0x974 + i, 4): m.u32(words + i) for i in range(4, 0x1C, 4)})
            if rng.random() < .1: pokes[m.app + 0x940, 4] = 0
            if rng.random() < .1: pokes.update({(m.user + 0x388 + 0x58 * i + 4, 4): 0 for i in range(40)}); pokes[m.user + 0x37C, 4] = 40
            if rng.random() < .3: a = m.u32(m.app + 0x960) or 0; lids = rng.choice(self.b.places["Animation*"]); pokes[m.app + 0x96C, 4] = m.u32(lids + 0x9C); pokes[lids + 0x5C, 4] = rng.randrange(2)
            if rng.random() < .3: pokes[m.app + 0x968, 4] = rng.choice((0, 1, 2))
            if rng.random() < .3: pokes[0x726978 + 36 * rng.choice((40, 41, *range(40, 49))) + 8, 4] = 0xFFFFFFFF
            for kind in (95, 96, 97):
                if rng.random() < .3: pokes[self.sounds + 0xA4 * kind, 4] = self.playing; pokes[self.sounds + 0xA4 * kind + 4, 4] = 1
            if rng.random() < .2: pokes[m.app + 0x918, 4] = 0; pokes[m.user + 0x50, 4] = 40; pokes[m.app + 0x91C, 4] = 2
            if rng.random() < .3: pokes[m.user + 0x1EC + 4 * rng.randrange(30), 4] = rng.choice((0, 1, 1000, 1009, 1010, 1011, 1015, 1016))
            if rng.random() < .3: pokes[m.user + 0x54, 4] = rng.choice((0, 99990, 99900, 99899, -200 & 0xFFFFFFFF, -200 & 0xFFFFFFFF, -100 & 0xFFFFFFFF))
        if name.startswith("Intro"):
            intro = m.u32(m.board + 0x174); give("column", rng.choice((0, 1, 2, 3, 4, 4, -1) if name == "Intro_AddStreetZombie" else range(5))); give("row", rng.randrange(5))
            if rng.random() < .8: give("kind", rng.choice([x for x in small if x < 34] + [3, 10, 12, 13, 16, 20, 23, 32]))
            if name == "Intro_StreetPlace" and rng.random() < .3: give("kind", 20); pokes[m.app + 0x918, 4] = 0; pokes[m.user + 0x50, 4] = 45
            if name == "Intro_Update":
                for at in (0x34, 0x35, 0x36): pokes[intro + at, 1] = int(rng.random() < .7)
                pokes[m.app + 0x91C, 4] = rng.choice((2, 2, 2, 2, 2, 4, 3)); pokes[m.board + 0x17C, 1] = int(rng.random() < .1); pokes[intro + 0x48, 1] = int(rng.random() < .03); pokes[m.board + 0x5588, 4] = int(rng.random() < .9); pokes[m.app + 0x970, 4] = rng.choice((0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 301)); pokes[intro + 0x2C, 1] = int(rng.random() < .15)
                if rng.random() < .2: pokes[m.board + 0x559C, 4] = rng.choice((15, 16, 17))
                end = m.u32(0x7320F8); pokes[intro + 0x20, 4] = extra = rng.choice((0, 0, 2500)); pokes[intro + 8, 4] = rng.choice((0, 100, extra + m.u32(0x7320A8) - 10, extra + m.u32(0x7320A8) - 10, extra + m.u32(0x72CAB8), extra + m.u32(0x72CAB8) - 10, extra + end - 20, extra + end - 10, extra + end)) & 0xFFFFFFFF
        if rng.random() < .5: pokes[self.answers["app dialog?"], 4] = rng.choice((0, self.dialog))
        if rng.random() < .5: pokes[self.answers["any"], 4] = rng.choice((0, 1))
        if rng.random() < .4: pokes[self.answers["app dialogs"], 4] = rng.choice((0, 0, 1))
        if rng.random() < .3: pokes[self.answers["licence"], 4] = rng.choice((0, 1)); pokes[m.app + 0x998, 4] = rng.choice((0, self.licence, self.licence))
        if rng.random() < .3: pokes[m.app + 0x9E4, 1] = rng.randrange(2); pokes[m.app + 0x9E0, 4] = rng.choice((0, 1))
        if rng.random() < .05: pokes[0x731C50, 4] = 0
        if rng.random() < .3: pokes[self.answers["text exists"], 4] = rng.choice((0, 1, 1))
        if rng.random() < .3: pokes[self.long, 4] = 1
        if rng.random() < .3: pokes[self.answers["ask"], 4] = rng.choice((1000, 1000, 1001))
        if rng.random() < .3:
            for _ in range(rng.choice((1, 2, 4, 9))): pokes[self.chooser + 0xBC + 60 * rng.randrange(49) + 0x24, 4] = rng.randrange(5)
        if rng.random() < .2: pokes[self.chooser + 0xD54, 4] = rng.choice((0, 39, 40, 98, 99, 100, 101, 249, 250, 251, 310, 349, 350))
        for q in self.buttons:
            if rng.random() < .2: pokes[q + 0x20, 1] = 1
            if rng.random() < .05: pokes[q + 0x22, 1] = 1
            if rng.random() < .05: pokes[q + 0x105, 1] = 1
        if rng.random() < .2:
            for i in range(9): pokes[m.user + 0x1EC + 4 * i, 4] = int(rng.random() < .3)
        if rng.random() < .05: pokes[0x731C94, 4] = 0
        if rng.random() < .1: pokes[m.app + 0xD8, 4] = 0; pokes[m.app + 0xDC, 4] = 0
        if rng.random() < .3: pokes[m.user + 0x50, 4] = rng.randrange(1, 52)
        if rng.random() < .3: pokes[m.user + 0x58, 4] = rng.choice((0, 1, 2))
        if rng.random() < .4: pokes[m.app + 0x918, 4] = rng.choice((0, 0, rng.randrange(0, 73)))
        if rng.random() < .1: pokes[self.answers["make sound"], 4] = 0
        for cell in self.orders.values():
            if rng.random() < .5: pokes[cell, 4] = rng.choice((0, 64, 125, 126, 127, 128, 129, 130, 252, 253)) << 16 | rng.choice((0, 0, 1, 2, 3))
        if rng.random() < .3: pokes[self.playing + 0xC, 4] = self.buffer
        if rng.random() < .3:
            kind = rng.randrange(6)
            for i in range(8): pokes[self.sounds + 0xA4 * kind + 0x14 * i, 4] = self.playing; pokes[self.sounds + 0xA4 * kind + 0x14 * i + 4, 4] = rng.choice((0, 1, 2)) if rng.random() < .5 else 1; pokes[self.sounds + 0xA4 * kind + 0x14 * i + 8, 1] = rng.randrange(2)
        if rng.random() < .5: pokes[self.music + 8, 4] = rng.choice((-1, 1, 2, 3, 4, 5, 13)) & 0xFFFFFFFF; pokes[self.music + 0x24, 4] = rng.randrange(4); pokes[self.music + 0x2C, 4] = rng.randrange(5)
        if rng.random() < .3: pokes[self.music + 0xC, 4] = rng.choice((1, 4))
        if rng.random() < .2: pokes[m.board + 0x5618, 4] = 0xFFFFFFFF
