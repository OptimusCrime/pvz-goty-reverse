#!/usr/bin/env python3
"""For tools/emutest.py: windows of the framework to try its widgets on.

Three managers (no dialog open, one, three), each with a tree of widgets, and two branches that belong to none. All were made by the original's own constructors.
Every virtual function of theirs is a stand-in that notes its place in the table, whose it is and its arguments, and answers yes or no as the case wants it,
except the few that only read places. Drawing and the pointer are noted, too.
"""
import re, struct
from brief import MD, IMG, ROWS, offset
u32 = lambda a: struct.unpack("<I", IMG[offset(a):offset(a) + 4])[0]
TABLES = {"Widget": 0x6FBFF4, "Manager": 0x6FC114, "Button": 0x6FC38C, "Slider": 0x6FC8A4, "Check": 0x6FCD8C, "Link": 0x6FCB2C, "Dialog": 0x6FC234, "DialogButton": 0x6FC4B4, "Bar": 0x6FC5E4, "ScrollButton": 0x6FC77C, "List": 0x6FC9CC, "Edit": 0x6FCC54}
SIZES = {"Widget": 0x48, "Manager": 0x20, "Button": 0x4A, "Slider": 0x47, "Check": 0x48, "Link": 0x4A, "Dialog": 0x50, "DialogButton": 0x4A, "Bar": 0x5C, "ScrollButton": 0x4A, "List": 0x50, "Edit": 0x50}  # how many places of the table are looked at
PLAIN = {4, 0x3C, 0x114}  # only read places: the original's own
REAL = {0x10}  # noted, then done by the original: removing goes on until nothing is left
CONTENT = {(0x5C, 0): 9, (0x64, 0): 9, (0x6C, 0): 9, (0x88, 1): 16, (0x8C, 2): 16, (0x100, 1): 16}  # these point to something on the stack: what is there counts
ASSERT = 0x6A05B2  # the library's own check of an iterator failed: the program stops

PROPOSED = {  # ways that can not happen, for re/unreachable.csv
    ("WidgetManager_SetFocus", "0x54f059->0x54f077"): "the focus was set to the new widget right before, and that one is not 0 (0x54f028)",
    ("WidgetContainer_RemoveAll", "0x54bca7->0x54bcbc"): "a child in the list is never 0: the only way into it, 0x54bd50, writes into the child",
}
PROPOSED["Widgets_FindAt", "0x54c325->0x54c327"] = "it answers 0 only behind its loop (0x54c3f2), where it also sets found to 0, so nothing with found set is not seen by the one that called it"
MEMORY = "new gives memory or throws, never nothing"
PROPOSED |= {(n, w): MEMORY for n, ws in (("ButtonWidget_Draw", ("0x559ea1->0x559ede", "0x559f04->0x559f12")), ("DialogButton_Draw", ("0x55ccd6->0x55cd1f", "0x55cd51->0x55cd62")), ("HyperlinkWidget_Draw", ("0x555cc7->0x555d04", "0x555d2a->0x555d38")),
    ("Dialog_EnsureFonts", ("0x55b9b0->0x55b9ec", "0x55ba1b->0x55ba29", "0x55ba54->0x55ba91", "0x55bac0->0x55bace")), ("Widget_WriteNumberFromStrip", ("0x550f8a->0x550f9f",))) for w in ws}
PROPOSED["Dialog_Resize", "0x55c586->0x55c6e7"] = "with the first two buttons and without the third the way before (0x55c44b) was taken"
PROPOSED |= {("Widget_Layout", w): "the value is one bit, from 1 to 0x200000 (0x55110c, 0x551113, 0x55138b), so no value lies between those asked for" for w in ("0x55116f->0x55138b", "0x5511b0->0x5511b6", "0x5511c2->0x5511c8", "0x55120d->0x551213", "0x55121f->0x551225", "0x551254->0x55125a", "0x551266->0x55126c")}
PROPOSED |= {("Widget_Layout", w): "not code: the addresses the jump at 0x55117f goes to, behind the function's ret" for w in ("0x5513c0->0x5513d4", "0x5513c0->0x5513c2")}
PROPOSED["EditWidget_IsPartOfWord", "0x5570e4->0x5570f8"] = "a letter is -128 to 127, so as a number without sign it is below 0x80 or above 0xffffff7f, never 0xc0 to 0xff"
PROPOSED["EditWidget_HiliteWord", "0x55954e->0x559565"] = "the caret was before the end (0x559475) and the loop before only moves it while it is before the last letter (0x5594f4)"
PROPOSED |= {("ScrollbarWidget_Construct", w): MEMORY for w in ("0x552464->0x552495", "0x5524e8->0x55251a")} | {("ListWidget_Sort", w): MEMORY for w in ("0x55432a->0x55436d", "0x554660->0x554677")}
PROPOSED |= {("ScrollbarWidget_Construct", w): "the bar's own address, which the new button is told, is never 0: its fields were written right before" for w in ("0x55246a->0x552479", "0x5524ee->0x5524fe")}
PROPOSED |= {("ScrollbarWidget_Destruct", w): "the same button was not 0 right before, and taking it out (0x54c000) writes nothing into these fields of the bar" for w in ("0x5526e9->0x5526fe", "0x552739->0x55274e")}
PROPOSED["EditWidget_Draw", "0x556b25->0x556b43"] = "the second drawing was drawn on before, so it is there"
PROPOSED["EditWidget_Draw", "0x556515->0x55655e"] = MEMORY; PROPOSED["EditWidget_Draw", "0x556590->0x5565a1"] = "the flag was set with the name of the font (0x55652a), which only a missing block of memory would leave out"
PROPOSED |= {("Dialog_Construct", w): MEMORY for w in ("0x55ae43->0x55ae8c", "0x55aeca->0x55af13", "0x55b17a->0x55b1c6", "0x55b2be->0x55b309")}
PROPOSED |= {("Dialog_Construct", w): "the dialog's own address, which the new button is told, is never 0: its fields were written before" for w in ("0x55ae4c->0x55ae62", "0x55aed3->0x55aee9", "0x55b183->0x55b199", "0x55b2c7->0x55b2dc")}
PROPOSED["EditWidget_FocusCursor", "0x5590b1->0x5590b3"] = "the caret lies before the first letter seen, which is at most 0 here: a caret below 0 can not be, and the loop would never end with it"
def follow(a):
    while IMG[offset(a)] == 0xE9: a = a + 5 + struct.unpack("<i", IMG[offset(a) + 1:offset(a) + 5])[0]
    return a
def pops(a):
    a = follow(a); size = int(ROWS[a]["size"]) if a in ROWS else 64
    return next((int(y.op_str or "0", 0) for y in reversed([y for y in MD.disasm(IMG[offset(a):offset(a) + size], a) if y.mnemonic == "ret"])), 0)
def checks(lines):
    """Ways into the library's checks: {way: reason}."""
    out = {}
    for i, y in enumerate(lines):
        if y.mnemonic == "je" and i > 1 and lines[i - 1].mnemonic == "test" and re.match(r"mov e.., 1$", f"{lines[i - 2].mnemonic} {lines[i - 2].op_str}") and lines[i - 2].op_str[:3] == lines[i - 1].op_str[:3]:
            out[f"{y.address:#x}->{int(y.op_str, 16):#x}"] = "the compiler's constant: register set to 1 right before, then compared with 0"
        if y.mnemonic in ("jne", "jb", "ja", "jae") and i + 1 < len(lines) and lines[i + 1].mnemonic == "call" and lines[i + 1].op_str == hex(ASSERT):
            out[f"{y.address:#x}->{y.address + y.size:#x}"] = "the library's check of its own list or place (address of a member is never 0, index below the length just compared); it ends in the stop of the program"
    return out

class Widgets:
    def __init__(self, b):
        self.b, self.m = b, b.m; m = b.m; b.silent = getattr(b, "silent", set()); self.labels = {}; self.bits = m.alloc(4); self.change = m.alloc(4); self.shared = {}; self.number = m.alloc(4); self.palette = m.alloc(0x80); m.put(self.palette, *range(1, 33))
        self.tables = {k: self.table(k) for k in TABLES}; self.kind = {}; self.papers(); app = m.app
        self.managers, self.trees, self.all = [], [], []
        for modals in (0, 1, 3):
            g = m.alloc(0x240); m.write(g, bytes(0x240)); m.call(0x54E2C0, app, ecx=g); tree = [self.new("Widget") for _ in range(9)]
            for w, layer in zip(tree, (0, 0, 0, 1, 2, 0, 0, 1, 0)): m.put(w + 0x60, layer)
            for parent, kids in ((g, tree[:5]), (tree[1], tree[5:8]), (tree[6], tree[8:])):
                for k in kids: self.hang(parent, k, g)
            head = m.u32(g + 0xC8 + 0x14)
            for i in range(modals):
                n = m.alloc(28); last = m.u32(head + 4); m.put(n, head, last, tree[3 + i % 2], tree[i] if i else 0, tree[2 + i], 0, 0x30 * (i & 1)); m.put(last, n); m.put(head + 4, n); m.put(g + 0xC8 + 0x18, i + 1)
            m.put(g + 0xE4, 0, 0, 800, 600, 0, 0, 800, 600); overlays = m.alloc(0x40); m.put(overlays, tree[0], 1, tree[1], 2, tree[2], 1, 0, 3); m.put(g + 0x80 + 0xC, overlays, overlays + 32, overlays + 64)
            m.put(g + 0x68, self.paper); m.put(g, self.tables["Manager"]); self.kind[g] = "Manager"; self.managers.append(g); self.trees.append(tree); self.all += tree
        alone = [self.new("Widget") for _ in range(4)]; self.hang(alone[0], alone[1], 0); self.hang(alone[0], alone[2], 0); self.trees.append(alone); self.all += alone
        for i, w in enumerate(self.all):  # places that touch, some colours
            m.put(w + 0x40, 20 * (i % 4), 15 * (i % 3), 60 + 10 * (i % 3), 50); colours = m.alloc(0x40); m.put(colours, *range(i, i + 16)); m.put(w + 0x6C + 0xC, colours, colours + 16 * (i % 4), colours + 0x40)
            if i % 7 == 6: m.put(w + 0x6C + 0xC, 0, 0, 0)
        self.kinds = {}
        for word, kind in (("ButtonWidget*", "Button"), ("DialogButton*", "DialogButton"), ("Hyperlink*", "Link"), ("Slider*", "Slider"), ("Checkbox*", "Check"), ("Dialog*", "Dialog"), ("Scrollbar*", "Bar"), ("List*", "List"), ("Scrollbutton*", "ScrollButton"), ("Edit*", "Edit")):
            self.kinds[word] = [self.new(kind) for g in self.managers]
            for g, w in zip(self.managers, self.kinds[word]): m.put(w + 0x20, g); colours = m.alloc(0x60); m.put(colours, *range(7, 31)); m.put(w + 0x78, colours, colours + 0x60, colours + 0x60)
        for w in self.kinds["Dialog*"]:
            for at in (0xBC, 0xD8, 0xF4): m.put(w + at + 0x18, 15)
        self.listeners = {}
        for word, take in (("Button", (8, 4, 4, 4, 4, 4, 12)), ("Slider", (12,)), ("Check", (8,)), ("Dialog", (8, 8)), ("List", (12, 4, 12)), ("Edit", (8, 8, 8, 8))):
            t = m.alloc(0x40); l = m.alloc(8); m.put(l, t); self.listeners[word] = l
            for i, size in enumerate(take):
                def tell(x, i=i, size=size, word=word): bit = self.bit(); self.note(f"{word} listener {4 * i:#x}({', '.join(hex(x.arg(k)) for k in range(size // 4))})"); x.ret(0xABCD00 | bit, size)
                m.put(t + 4 * i, self.stub(tell))
        t = m.alloc(0x200); self.program = m.alloc(0x400); m.put(self.program + 0x320, self.managers[1]); m.put(self.program, t)
        def loop(x): bit = self.bit(); self.note(f"program 0x17c({x.arg(0)})"); x.ret(0xABCD00 | bit, 4)
        m.put(t + 0x17C, self.stub(loop)); m.put(t + 0x134, self.stub(lambda x: (self.note(f"program 0x134({x.arg(0):#x})"), x.ret(1, 4))))
        self.lines = []
        for w in self.kinds["List*"]:
            texts, colours = m.alloc(0x1C * 8), m.alloc(0x80); m.put(w + 0xC0, texts, texts, texts + 0x1C * 8); m.put(w + 0xD8, colours, colours, colours + 0x80); m.put(colours, *range(40, 72)); m.put(w + 0xA0, m.u32(self.listeners["Slider"])); self.lines.append((texts, colours))
            for i in range(8): m.put(texts + 0x1C * i + 0x18, 15)
            for at in (0xB4, 0xCC): back = m.alloc(4); m.put(back, w + at); m.put(w + at, back)
        self.rings = []
        for w, count in zip(self.kinds["Edit*"], (0, 1, 3)):  # the ring of fonts a text has to fit in
            back, head = m.alloc(4), m.alloc(16); m.put(back, w + 0xE0); m.put(w + 0xE0, back); ring = [head, *(m.alloc(16) for _ in range(count))]; m.put(w + 0xF4, head, count); self.rings.append(ring[1:])
            for i, n in enumerate(ring): m.put(n, ring[(i + 1) % len(ring)], ring[i - 1], 0, 0)
        self.pictures = [m.alloc(0x100) + 0x10 for _ in range(4)]; b.places |= {k: v for k, v in self.kinds.items()} | {"DialogListener*": [w + 0xA0 for w in self.kinds["Dialog*"]], "BarListener*": [w + 0xA0 for w in self.kinds["Scrollbar*"]], "ListListener*": [w + 0xA0 for w in self.kinds["List*"]], "Picture*": self.pictures}; b.fixed = set(getattr(b, "fixed", ()))
        for w in (*self.all, *self.managers, *(w for l in self.kinds.values() for w in l)):
            for a in (w + 0x18, w + 0x1C, *range(w + 4, w + 0x18, 4), *((w + 0x78, w + 0x7C, w + 0x80) if w not in self.managers else (w + 0x8C, w + 0x90, w + 0x94, w + 0x6C, w + 0x68, w + 0xDC, w + 0xE0))): b.fixed.add(a)
            for head in (m.u32(w + 0x18), *((m.u32(w + 0xDC),) if w in self.managers else ())):
                b.fixed |= {head, head + 4, head + 8}; n = m.u32(head)
                while n != head: b.fixed |= {n, n + 4, n + 8}; n = m.u32(n)
        b.fixed |= {w + at for w in self.kinds["List*"] for at in (0xB4, 0xC0, 0xC8, 0xCC, 0xD8, 0xE0)} | {w + at for w in self.kinds["Edit*"] for at in (0xE0, 0xF4, 0xF8)} | {m.u32(w + at) for w in self.kinds["Edit*"] for at in (0xE0, 0xF4)} | {m.u32(w + 0xF4) + 4 for w in self.kinds["Edit*"]} | {n + at for ring in self.rings for n in ring for at in (0, 4)}
        b.fixed |= {m.u32(w + at) for w in self.kinds["List*"] for at in (0xB4, 0xCC)} | {m.u32(w + 0x6C) for w in self.kind if self.kind[w] != "Manager"} | {m.u32(w + 4) for w in self.kind} | {w + 0x6C for w in self.kind if self.kind[w] != "Manager"} | {g + at for g in self.managers for at in (0x80, 0xC8)} | {m.u32(g + at) for g in self.managers for at in (0x80, 0xC8)}
        b.fixed |= {w for w in self.kind} | {t + 4 * i for t in (*self.tables.values(), self.papertable, self.font, m.u32(self.font), self.program, m.u32(self.program), self.canvas, m.u32(self.canvas), *self.listeners.values(), *(m.u32(l) for l in self.listeners.values())) for i in range(0x60)} - {self.width, self.height, self.bits, self.change, self.number}
        b.places |= {"Widget*": self.all + self.managers, "WidgetManager*": self.managers}
        self.room = m.alloc(0x400); r = self.room; b.places |= {"RoundFlags*": [r], "KeptFlags*": [r + 0x20], "FlagChange*": [r + 0x40], "ChainPlace<Widget*>*": [r + 0x60], "Colour*": [r + 0x80], "ColourRGB*": [r + 0x80], "Graphics*": [self.paper], "Shift*": [r + 0x180], "Rect*": [r + 0x1A0, r + 0x1C0], "bool*": [r + 0x1E0], "int*": [r + 0x1F0, r + 0x200]}
    def new(self, kind, size=0x200): m = self.m; w = m.alloc(size); m.write(w, bytes(size)); m.call(0x54FFA0, ecx=w); m.put(w, self.tables[kind]); self.kind[w] = kind; return w
    def hang(self, parent, child, manager):
        m = self.m; head = m.u32(parent + 0x18); last = m.u32(head + 4); n = m.alloc(12); m.put(n, head, last, child); m.put(last, n); m.put(head + 4, n); m.put(parent + 0x1C, m.u32(parent + 0x1C) + 1); m.put(child + 0x24, parent); m.put(child + 0x20, manager)
    def children(self, parent, out=None):
        m = self.m; head = m.u32(parent + 0x18); n = m.u32(head); out = []
        while n != head: out.append((n, m.u32(n + 8))); n = m.u32(n)
        return out, head
    # stand-ins
    def shown(self, v): return self.labels.get(v, "stack") if 0x0F000000 <= v < 0x0F100000 else f"{v:#x}"
    def note(self, text): self.b.outside.append(text)
    def bit(self): return self.m.u32(self.bits) >> len(self.b.outside) % 31 & 1
    def stub(self, act): m = self.m; code = m.alloc(16); m.replace(code, act); self.b.silent.add(m.stand_ins[code]); return code
    def table(self, kind):
        m = self.m; t = m.alloc(0x200)
        for i in range(SIZES[kind]):
            a = u32(TABLES[kind] + 4 * i)
            if not 0x401000 <= a < 0x6D5000: continue
            if 4 * i in PLAIN: m.put(t + 4 * i, a); continue
            key = (4 * i, a if 4 * i in REAL else 0, pops(a))
            if key not in self.shared:
                def act(x, at=4 * i, take=key[2], real=key[1]):
                    words = [x.arg(k) for k in range(take // 4)]; shown = [x.read(v, CONTENT[at, k]).hex() if (at, k) in CONTENT else self.shown(v) for k, v in enumerate(words)]; bit = self.bit(); who = x.ecx
                    self.note(f"slot {at:#x}({', '.join(shown)}) of {who:#x}")
                    if at in (0x5C, 0x64) and x.u32(self.change) & bit and x.u32(who + 0x24): p = x.u32(who + 0x24); x.put(p + 0x30, x.u32(x.u32(p + 0x30))); x.write(p + 0x28, b"\1")  # the child was taken away meanwhile
                    if at in (0x5C, 0x64) and x.u32(self.change) & bit << 1 and x.u32(who + 0x24): p = x.u32(who + 0x24); x.put(p + 0x20, self.managers[(self.managers.index(x.u32(p + 0x20)) + 1) % 3 if x.u32(p + 0x20) in self.managers else 0])  # its parent belongs to another manager now: does the one that called ask again?
                    if x.u32(self.change) & bit << 2: self.disturb(x, at, who)
                    if at == 0xE8 and x.u32(self.change) & bit and x.u32(who + 0x20): x.put(x.u32(who + 0x20) + 0xA4, 0)  # it went away while it was pulled
                    if at == 0x118 and self.kind.get(who) == "List": x.write(words[0], x.read(self.lines[self.kinds["List*"].index(who)][0] + 0x1C * (words[1] & 7), 0x1C)); return x.ret(words[0], take)  # the key a line is sorted by: its text
                    if at == 0x90: return x.ret(self.palette + 16 * (words[0] & 7), take)
                    if at == 0x16C: return x.ret(x.u32(self.number) % 4 - 1 & 0xFFFFFFFF, take)
                    if at in (0x158, 0x15C, 0x160): return x.ret(x.u32(self.number) * 4 + 50 if at == 0x158 else x.u32(self.number) // 2 * bit if at == 0x15C else x.u32(self.number) + 3, take)
                    if at == 0x8C: x.write(words[0], x.read(words[2], 16)); return x.ret(words[0], take)
                    if real: x.set(eip=real)
                    else: x.ret(0xABCD00 | bit if at in (8, 0x24, 0xA8, 0xF0, 0x110, 0x120, 0x128) else x.u32(self.number), take)
                self.shared[key] = self.stub(act)
            m.put(t + 4 * i, self.shared[key])
        return t
    def disturb(self, x, at, who):
        """What a widget may do in its turn: does the one that called read its fields again where the original does?"""
        if at in (0x44, 0x110) and x.u32(who + 0x20) in self.managers: x.put(who + 0x20, self.managers[(self.managers.index(x.u32(who + 0x20)) + 1) % 3])  # it hangs in another manager
        if at in (0xB4, 0xB8):  # the last of the modal ones comes to the front
            for g in self.managers:
                head = x.u32(g + 0xDC); last, first = x.u32(head + 4), x.u32(head)
                if last != first: before = x.u32(last + 4); x.put(before, head); x.put(head + 4, before); x.put(last, first, head); x.put(first + 4, last); x.put(head, last)
        if at == 0x7C:
            for bar in self.kinds["Scrollbar*"]: x.put(bar + 0xA4, x.u32(bar + 0xA8), x.u32(bar + 0xA4))
        if at == 0x128 and x.u32(who + 0xB8): x.put(who + 0xB8, x.u32(who + 0xB8) - 1)
        if at in (0x8C, 0x90, 0x118, 0x120, 0xF8, 0x100, 0x158): x.put(who + 0x48, x.u32(who + 0x48) + 3, x.u32(who + 0x4C) + 2)
    def papers(self):
        m = self.m; paper = self.paper = m.alloc(0xA0); m.write(paper, bytes(0xA0)); font = self.font = m.alloc(0x40); fonts = m.alloc(0x40); m.put(font, fonts); m.put(paper + 0x40, font); letters = lambda x, a: x.read(x.u32(a + 4) if x.u32(a + 0x18) > 15 else a + 4, min(x.u32(a + 0x14), 200))
        def font_slot(at, name, take, value):
            def act(x): self.note(f"font {name}({', '.join(self.shown(x.arg(i)) if at != 0x1C else repr(letters(x, x.arg(i))) for i in range(take // 4))})"); x.ret(value(x), take)
            m.put(fonts + at, self.stub(act))
        font_slot(0, "delete", 4, lambda x: 0); font_slot(4, "ascent", 0, lambda x: 13); font_slot(8, "below", 0, lambda x: 4); font_slot(0xC, "above", 0, lambda x: 3); font_slot(0x10, "height", 0, lambda x: 19); font_slot(0x18, "line", 0, lambda x: 21); font_slot(0x1C, "width", 4, lambda x: 0 if letters(x, x.arg(0)) == b"z" else 7 * x.u32(x.arg(0) + 0x14)); font_slot(0x20, "letter", 4, lambda x: x.arg(0) % 5); font_slot(0x2C, "copy", 0, lambda x: self.font)
        def quiet(at, act): m.replace(at, act); self.b.silent.add(m.stand_ins[at])
        def copy(x): self.labels[x.ecx] = f"copy {len(self.b.outside)}"; self.note(f"copy of {self.shown(x.arg(0))}"); x.write(x.ecx, x.read(x.arg(0), 0x78)); x.ret(x.ecx, 4)
        def clipboard(x): self.note("clipboard"); x.write(x.arg(0), x.read(self.room + 0x2C0, 0x1C)); x.ret(x.arg(0), 4)
        quiet(0x5E0240, lambda x: (self.note(f"to the clipboard {letters(x, x.arg(0))!r}"), x.ret(0, 4))); quiet(0x5E0380, clipboard)
        for at, call, count in ((0x6D52A8, "place", 2), (0x6D52AC, "create", 4), (0x6D52B0, "destroy", 0), (0x6D52B4, "show", 1), (0x6D52B8, "hide", 1)):  # the caret of Windows
            m.put(at, self.stub(lambda x, call=call, count=count: (self.note(f"caret {call}({', '.join(hex(x.arg(i)) for i in range(count))})"), x.ret(1, 4 * count))))
        def named(x): self.note(f"text {letters(x, x.arg(1))} of {x.ecx:#x}, else {x.arg(2):#x}"); x.write(x.arg(0), x.read(self.room + 0x2C0, 0x1C)); x.ret(x.arg(0), 12)
        quiet(0x5DDFB0, named)
        def new(x): a = x.alloc(0x80); self.note(f"new paper from {self.shown(x.ecx)}"); x.write(a, x.read(x.ecx, 0x78)); x.put(a, self.papertable); x.ret(a)
        self.papertable = m.alloc(16); m.put(self.papertable, self.stub(lambda x: (self.note(f"delete paper({x.arg(0)}) {x.ecx:#x}"), x.ret(0, 4))))
        quiet(0x59E6C0, copy); quiet(0x59E9B0, new)
        for at in (0x69FD92, 0x68EAD7): quiet(at, lambda x: (self.note(f"new {x.arg(0):#x}"), x.ret(x.alloc(max(x.arg(0), 1)))))
        for at in (0x69FD0A, 0x6A00DB): quiet(at, lambda x: (self.note(f"free {self.shown(x.arg(0))}"), x.ret(0)))
        def drawn(at, name, spec, value=lambda x: 0):
            def act(x):
                what = [f"{x.arg(i):#x}" if s == "i" else str(x.arg(i) & 255) if s == "b" else x.read(x.arg(i), 16).hex() if s == "r" and x.arg(i) else repr(letters(x, x.arg(i))) if s == "t" else self.shown(x.arg(i)) for i, s in enumerate(spec)]
                self.note(f"{name}({', '.join(what)}) on {self.shown(x.ecx)} {x.read(x.ecx + 0x30, 0x1D).hex() if name in ('write', 'string', 'wrapped', 'height') else ''}"); x.ret(value(x), 4 * len(spec))
            quiet(at, act)
        for at, name, spec, value in ((0x59E8C0, "end", "", 0), (0x59E8F0, "push", "", 0), (0x59E970, "pop", "", 0), (0x59EB40, "fast", "b", 0), (0x59EB60, "smooth", "b", 0), (0x59FBE0, "cut", "iiii", 0), (0x59FC90, "move", "ii", 0), (0x59EA70, "colour", "r", 0), (0x59EA50, "font", "i", 0), (0x59EB00, "coloured", "b", 0), (0x59F130, "write", "tii", 0),
            (0x5A0470, "string", "tiiiibiii", 77), (0x5A08F0, "wrapped", "rtiipipp", 78), (0x5A0E90, "height", "itii", 79), (0x59F180, "picture", "iii", 0), (0x59F2C0, "part", "iiir", 0), (0x59EB80, "fill", "iiii", 0), (0x59EC40, "frame", "iiii", 0), (0x59EC10, "fillrect", "r", 0), (0x5A03A0, "cell", "iiii", 0), (0x59F080, "line", "iiii", 0), (0x59FD00, "box", "ri", 0), (0x59FD40, "boxpart", "rri", 0), (0x5E0480, "pointer", "i", 0)): drawn(at, name, spec, lambda x, v=value: v)
        def system(x): self.note(f"system font({', '.join(repr(letters(x, x.arg(i))) if i == 1 else self.shown(x.arg(i)) if i == 0 else str(x.arg(i) & 255 if i > 2 else x.arg(i)) for i in range(7))})"); x.put(x.ecx, fonts); x.ret(x.ecx, 28)
        def fresh(x): self.labels[x.ecx] = f"fresh {len(self.b.outside)}"; self.note(f"fresh paper({x.arg(0):#x})"); x.write(x.ecx, bytes(0x78)); x.ret(x.ecx, 4)
        kinds = m.alloc(0x200); self.canvas = m.alloc(0x40); m.put(self.canvas, kinds); self.card = m.alloc(4); self.cast = m.alloc(4); self.b.silent |= set()
        m.put(kinds + 0xBC, self.stub(lambda x: (lambda bit: (self.note("picture lock"), x.ret(0xABCD00 | bit)))(self.bit()))); m.put(kinds + 0xC0, self.stub(lambda x: (self.note("picture unlock"), x.ret(0))))
        def kind_of(x): self.note(f"kind({', '.join(hex(x.arg(i)) for i in range(5))})"); x.ret(x.arg(0) if x.u32(self.cast) else 0)
        quiet(0x6C0C00, kind_of); quiet(0x5E0E00, lambda x: (self.note(f"by card? {x.ecx:#x}"), x.ret(0xABCD00 | x.u32(self.card) & 1)))
        quiet(0x5BAF20, system); quiet(0x59E760, fresh)
        self.width, self.height = m.alloc(4), m.alloc(4); quiet(0x5A12C0, lambda x: x.ret(x.u32(self.width) + (x.ecx >> 8 & 7))); quiet(0x5A12E0, lambda x: x.ret(x.u32(self.height) + (x.ecx >> 8 & 7)))
    def case(self, pokes, rng, name, exact, give, args):
        m = self.m; names = {a: k for k, a in args}; which = rng.randrange(4); tree = self.trees[which]; g = self.managers[which] if which < 3 else 0; some = lambda *more: rng.choice((0, *more, *tree)); self.labels.clear()
        for k in [k for k in pokes if k[0] in self.b.fixed]: del pokes[k]
        def flag(at, chance=.5): pokes[at, 1] = int(rng.random() < chance)
        pokes[self.bits, 4] = rng.getrandbits(31); pokes[self.change, 4] = rng.randrange(8); pokes[self.number, 4] = rng.randrange(50); pokes[self.width, 4] = rng.randrange(3, 40); pokes[self.height, 4] = rng.randrange(3, 40)
        if "manager" in names: which = rng.randrange(3); tree = self.trees[which]; g = self.managers[which]; give("manager", g)
        parents = [w for w in (*tree, g) if w and self.children(w)[0]]; own = rng.choice(parents) if rng.random() < .8 else rng.choice(tree); kids, head = self.children(own); near_ = [w for _, w in kids] or tree
        if "container" in names: give("container", own); [give(k, rng.choice(near_) if rng.random() < .8 else rng.choice(self.all)) for k in ("child", "widget", "one", "other")]
        elif "widget" in names: give("widget", rng.choice(tree) if name.startswith('Widget_') or "manager" in names or not g or rng.random() < .8 else g); give("other", rng.choice(tree))
        r = self.room; n = rng.choice([head, *(n for n, _ in kids)]); pokes[r + 0x60, 4] = m.u32(own + 4); pokes[r + 0x64, 4] = n; pokes[own + 0x2C, 4] = m.u32(own + 4); pokes[own + 0x30, 4] = rng.choice([head, *(n for n, _ in kids)]); flag(own + 0x28)
        for i in range(2): pokes[r + 4 * i, 4] = pokes[r + 0x24 + 4 * i, 4] = rng.randrange(64)
        pokes[r + 0x20, 4] = r; flag(r + 8); pokes[r + 0x40, 4] = rng.choice((0, 0, 8)); pokes[r + 0x44, 4] = rng.choice((0, 0x10, 0x20, 0x30)); [pokes.__setitem__((r + 0x80 + 4 * i, 4), rng.randrange(256)) for i in range(24)]
        for w in tree:
            if rng.random() < .6: pokes[w + 0x60, 4] = rng.choice((0, 0, 1, 2)) if w not in near_ or rng.random() < .3 else m.u32(w + 0x60)
            for at, chance in ((0x64, .8), (0x65, .8), (0x66, .2), (0x3C, .4), (0x50, .3), (0x6A, .2), (0x51, .5), (0x94, .3), (0x95, .4), (0x68, .3), (0x69, .5)): flag(w + at, chance)
            pokes[w + 0x40, 4] = rng.randrange(-5, 60) & 0xFFFFFFFF; pokes[w + 0x44, 4] = rng.randrange(-5, 60) & 0xFFFFFFFF; pokes[w + 0x48, 4] = rng.randrange(1, 120); pokes[w + 0x4C, 4] = rng.randrange(1, 120); pokes[w + 0x54, 4] = rng.choice((0, 0, 0, 7, 0x10)); pokes[w + 0x58, 4] = rng.choice((0, 0, 0, 1, 2, 4, 8, 0x10)); pokes[w + 0x5C, 4] = rng.randrange(4)
            if rng.random() < .3: pokes[w + 0x98, 4], pokes[w + 0x9C, 4] = some(), some()
        if g:
            pokes[g + 0x220, 4] = rng.choice((0x3D, 0x3D, 0x3F, 0x2D)); pokes[g + 0xB0, 4] = rng.choice((0, 2)); pokes[g + 0xB4, 4] = rng.choice((0, 1, 0x10)); pokes[g + 0xB8, 4] = rng.choice((0, 2)); pokes[g + 0xBC, 4] = rng.choice((0, 1, 0x10, 0x20, 0x30, 0x30)); pokes[g + 0x98, 4] = rng.choice((0, 1, 2, 3)); pokes[g + 0x38, 4] = rng.randrange(3); pokes[g + 0x34, 4] = rng.randrange(3)
            for at in (0x7C, 0xA0, 0xA4, 0xA8, 0xAC, 0x64): pokes[g + at, 4] = some()
            if rng.random() < .3: pokes[g + 0xA8, 4] = pokes[g + 0xA4, 4]
            for at in (0x9C, 0x104, 0x3C, 0x12D, 0x12C): flag(g + at)
            pokes[g + 0x110, 4] = rng.randrange(8); pokes[g + 0x114, 4] = rng.randrange(8); x, y = rng.randrange(-5, 130), rng.randrange(-5, 130); pokes[g + 0x108, 4] = x & 0xFFFFFFFF; pokes[g + 0x10C, 4] = y & 0xFFFFFFFF
            if rng.random() < .8:
                if rng.random() < .8: x, y = rng.randrange(-5, 130), rng.randrange(-5, 130)
                give("x", x); give("y", y)
            for i, at in enumerate((0xE4, 0xE8, 0xEC, 0xF0, 0xF4, 0xF8, 0xFC, 0x100)): pokes[g + at, 4] = rng.choice((0, 7, 800, 640, 600)) if i % 4 > 1 else rng.randrange(20)
            if rng.random() < .4: pokes[g + 0x7C, 4] = 0
            head = m.u32(g + 0xC8 + 0x14); n = m.u32(head)
            while n != head:
                for at in (0xC, 0x10): pokes[n + at, 4] = some()
                n = m.u32(n)
            if name == "WidgetManager_PopModal" and rng.random() < .8: n = m.u32(head + 4); give("widget", m.u32(n + 8))
            if "widget" in names and "manager" in names and rng.random() < .6: w = rng.choice(tree); give("widget", w); [pokes.__setitem__((g + at, 4), w) for at in (0xA0, 0xA4, 0xA8, 0xAC) if rng.random() < .5]
            overlays = m.u32(g + 0x8C)
            for i in range(4): pokes[overlays + 8 * i, 4] = some(); pokes[overlays + 8 * i + 4, 4] = rng.randrange(5)
            give("upTo", rng.randrange(6))
            pokes[g + 0x70, 4] = rng.choice((0, self.canvas)); pokes[g + 0x20, 4] = g
        pokes[self.card, 4] = rng.randrange(2); pokes[self.cast, 4] = rng.randrange(2)
        flag(self.paper + 0x4C); give("clicks", rng.choice((-2, -1, 0, 1, 2, 3, 3))); give("buttons", rng.randrange(8)); give("letter", rng.choice((9, 9, 65, 200))); give("key", rng.choice((9, 9, 65, -1, 0, 254, 255, 256))); give("index", rng.randrange(6)); give("count", rng.randrange(6)); give("maybeX", 0); give("maybeY", 0)
        if g and rng.random() < .4:  # one widget alone under the mouse, or a branch
            w = rng.choice(tree); x, y = (rng.choice((3, 40)) for _ in "xy"); give("x", x); give("y", y); pokes[g + 0x220, 4] = 0x3D
            for v in tree: pokes[v + 0x64, 1] = 0
            v = w
            while v and v != g: pokes.update({(v + 0x64, 1): 1, (v + 0x65, 1): 1 if rng.random() < .8 else 0, (v + 0x66, 1): int(rng.random() < .1), (v + 0x40, 4): 0, (v + 0x44, 4): 0, (v + 0x48, 4): 90, (v + 0x4C, 4): 90, (v + 0x54, 4): 0, (v + 0x58, 4): 0}); v = m.u32(v + 0x24)
            pokes[g + 0x108, 4] = rng.choice((x, 41)); pokes[g + 0x10C, 4] = rng.choice((y, 42)); [pokes.__setitem__((g + at, 4), rng.choice((w, w, 0, rng.choice(tree)))) for at in (0xA4, 0xA8)]
        pokes[0x7E4F28, 4] = rng.randrange(2); pokes[0x7E4F18, 4] = rng.randrange(3)
        if name == "Widget_Resize":
            for i, k in enumerate(("x", "y", "width", "height")):
                w = rng.choice(tree) if not i else w; i or give("widget", w)
                if rng.random() < .8: give(k, pokes[w + 0x40 + 4 * i, 4])
        if name == "WidgetManager_SetFocus" and rng.random() < .3: give("widget", 0)
        if "place" in names or "canvas" in names: [pokes.__setitem__((a + 4 * i, 4), rng.randrange(900)) for a in self.b.places["Rect*"] for i in range(4)]
        if "insideX" in names: give("insideX", rng.choice((0, r + 0x1F0))); give("insideY", rng.choice((0, r + 0x200)))
        pokes[0x731CDC, 4] = self.program; pokes[0x722B6E, 1] = rng.randrange(2); flag(self.paper + 0x4A)
        self.kind_case(pokes, rng, name, give, names, flag)
    def kind_case(self, pokes, rng, name, give, names, flag):
        m = self.m; spoken = next((a for a in names if names[a] in self.b.places and (names[a] in self.kinds or names[a] in ("DialogListener*", "BarListener*", "ListListener*"))), None)
        arg = spoken and {"ButtonWidget*": "button", "DialogButton*": "button", "Hyperlink*": "link", "Slider*": "slider", "Checkbox*": "box", "Dialog*": "dialog", "DialogListener*": "listenerPart", "Scrollbar*": "bar", "BarListener*": "barPart", "List*": "list", "Scrollbutton*": "button", "Edit*": "edit", "ListListener*": "listPart"}[names[spoken]]; _ = next((a for a in ("button", "link", "slider", "box", "dialog", "listenerPart") if names.get(a, "int").endswith("*")), None)
        real = lambda at, v: pokes.update({(at + 4 * i, 4): n for i, n in enumerate(struct.unpack("<2I", struct.pack("<d", v)))})
        def text(at): n = rng.choice((0, 1, 5, 9)); pokes[at + 0x14, 4] = n; pokes[at + 0x18, 4] = 15; [pokes.__setitem__((at + 4 + 4 * i, 4), 0x41424344 + i) for i in range(3)]
        pokes[self.width, 4] = rng.randrange(9, 40); pokes[self.height, 4] = rng.randrange(9, 40)
        if name.endswith("_Delete"): give("how", rng.randrange(4))
        if name == "ListWidget_SortCleanUp":  # an array of texts with their number in front
            give("how", rng.randrange(4)); block = self.room + 0x300; pokes[block, 4] = rng.randrange(4); give("text", block + 4)
            for i in range(4): text(block + 4 + 0x1C * i); rng.random() < .4 and pokes.update({(block + 8 + 0x1C * i, 4): self.room + 0x3A0, (block + 4 + 0x1C * i + 0x18, 4): 31})
            return
        if not arg:
            if name == "Widget_Layout": give("flags", rng.getrandbits(22) if rng.random() < .5 else 1 << rng.randrange(22) | 1 << rng.randrange(22))
            if name in ("Widget_WriteNumberFromStrip", "Widget_GetDigitCount"): give("number", rng.choice((0, 9, 10, 99, 100, 5307, rng.randrange(10 ** 6)))); give("digits", rng.choice(self.pictures))
            if name == "Widget_WriteCenteredLineShadow": give("shadow", self.room + 0x180); [pokes.__setitem__((self.room + 0x180 + 4 * i, 4), rng.randrange(-3, 4) & 0xFFFFFFFF) for i in range(2)]
            if "text" in names: give("text", self.room + 0x240); text(self.room + 0x240)
            return
        word = names[spoken]; which = rng.randrange(3); w = self.kinds["Dialog*" if arg == "listenerPart" else "Scrollbar*" if arg == "barPart" else "List*" if arg == "listPart" else word][which]; give(spoken, w + 0xA0 if arg.endswith("Part") else w); g = self.managers[which]; picture = lambda p=.6: rng.choice(self.pictures) if rng.random() < p else 0
        for k in [k for k in pokes if w <= k[0] < w + 0x200]: del pokes[k]
        pokes[w + 0x40, 4] = rng.randrange(-20, 700) & 0xFFFFFFFF; pokes[w + 0x44, 4] = rng.randrange(-20, 500) & 0xFFFFFFFF; W, H = rng.randrange(50, 400), rng.randrange(50, 300); pokes[w + 0x48, 4] = W; pokes[w + 0x4C, 4] = H; pokes[w + 0x20, 4] = g
        for at in (0x64, 0x66, 0x68, 0x69): flag(w + at)
        pokes[g + 0x48, 4] = rng.choice((800, 300)); pokes[g + 0x4C, 4] = rng.choice((600, 200)); flag(g + 0x9C); x, y = rng.randrange(-30, W + 30), rng.randrange(-30, H + 30); give("x", x); give("y", y); [pokes.__setitem__((w + 0x24, 4), 0) for _ in "p"]
        give("picture", picture()); give("font", self.font); give("part", self.room + 0x1A0); pokes[self.room + 0x1A8, 4] = rng.choice((0, 0, 20))
        if arg in ("button", "link"):
            pokes[w + 0xA0, 4] = rng.randrange(2000); text(w + 0xA4); pokes[w + 0xC0, 4] = rng.randrange(-1, 3) & 0xFFFFFFFF; pokes[w + 0xC4, 4] = rng.choice((0, self.font, self.font)); pokes[w + 0x11C, 4] = self.listeners["Button"]; bare = rng.random() < .3
            for i in range(4): pokes[w + 0xC8 + 4 * i, 4] = 0 if bare and i in (0, 2) else picture(); [pokes.__setitem__((w + 0xD8 + 16 * i + 4 * k, 4), rng.randrange(40)) for k in range(4)]; rng.random() < .6 and pokes.__setitem__((w + 0xE0 + 16 * i, 4), 0)
            if rng.random() < .2: pokes[w + 0x114, 4] = 0
            flag(w + 0x118, .3); flag(w + 0x119, .1); flag(w + 0x11A, .3); real(w + 0x120, rng.choice((0, 0, 1, .5, .25, .9, .05))); real(w + 0x128, rng.choice((0, 0, .1, .3))); real(w + 0x130, rng.choice((0, 0, .1, .3)))
            colours = m.u32(w + 0x78); [pokes.__setitem__((colours + 16 + 4 * i, 4), 7 + i + (rng.random() < .15)) for i in range(4)]
            if word == "Scrollbutton*":
                pokes[w + 0xA0, 4] = rng.randrange(3); flag(w + 0x138); pokes[w + 0x13C, 4] = rng.randrange(5); [pokes.__setitem__((p + 0x30, 4), rng.randrange(1, 5)) for p in self.pictures]
                if rng.random() < .4: pokes[w + 0xC8, 4] = pokes[w + 0xD0, 4] = 0
            if word == "DialogButton*": pokes[w + 0x138, 4] = picture(.85); [pokes.__setitem__((w + 0x13C + 4 * i, 4), rng.randrange(9)) for i in range(4)]
            if word == "Hyperlink*": [pokes.__setitem__((w + 0x138 + 4 * i, 4), rng.randrange(255)) for i in range(8)]; pokes[w + 0x158, 4] = rng.randrange(4); pokes[w + 0x15C, 4] = rng.randrange(-2, 5) & 0xFFFFFFFF
        if name == "Dialog_Construct":
            for i, k in enumerate(("header", "lines", "footer")): give(k, self.room + 0x240 + 0x1C * i); text(self.room + 0x240 + 0x1C * i)
            text(self.room + 0x2C0); give("kind", rng.randrange(6)); give("maybeButtons", picture()); [pokes.__setitem__((p + 0x28, 4), rng.randrange(60)) for p in self.pictures]
            if rng.random() < .2: pokes[0x731CDC, 4] = 0
            return
        if arg == "slider":
            v = rng.choice((0, 1, .5, .3, rng.random())); pokes[w + 0xA0, 4] = self.listeners["Slider"]; real(w + 0xA8, v); pokes[w + 0xB0, 4] = rng.randrange(99); pokes[w + 0xB4, 4] = picture(.8); pokes[w + 0xB8, 4] = rng.choice(self.pictures) if name != "Slider_Draw" else picture(.8); flag(w + 0xBC, .7); flag(w + 0xC8); lying = pokes[w + 0xC8, 1]; long = W if lying else H
            thumb = pokes[w + 0xB8, 4]; own = (pokes[self.width, 4] if lying else pokes[self.height, 4]) + (thumb >> 8 & 7); start = int((long - own) * v); at = rng.choice((start, start - 1, start + own, start + own - 1, start + 3, rng.randrange(long))); give("x" if lying else "y", at); grip = rng.randrange(9); pokes[w + 0xC0, 4] = pokes[w + 0xC4, 4] = grip
            if name == "Slider_MouseDrag" and rng.random() < .7: v = rng.choice((0, 1, .5)); real(w + 0xA8, v); give("x" if lying else "y", grip + (int(long - own) if v == 1 else 0 if v == 0 else (long - own) // 2) + rng.choice((0, 0, 0, -40, 40)))
            low, high = struct.unpack("<2I", struct.pack("<d", rng.choice((-1, 0, .3, 1, 1.5)))); give("lowWord", low); give("highWord", high)
        if arg == "box":
            pokes[w + 0xA0, 4] = rng.choice((0, self.listeners["Check"])); pokes[w + 0xA4, 4] = rng.randrange(99); flag(w + 0xA8); pokes[w + 0xAC, 4] = picture(.5); pokes[w + 0xB0, 4] = picture(.5); [pokes.__setitem__((w + 0xB4 + 4 * i, 4), rng.randrange(1, 200)) for i in range(20)]
            if rng.random() < .6: pokes[w + 0xBC, 4] = 0
        if arg in ("dialog", "listenerPart"):
            pokes[w + 0xA4, 4] = self.listeners["Dialog"]; pokes[w + 0xA8, 4] = picture(); how = rng.randrange(8) if rng.random() < .5 else rng.choice((1, 3, 7))
            for i, button in enumerate(self.kinds["DialogButton*"]): pokes[w + 0xAC + 4 * i, 4] = button if how >> i & 1 else 0; pokes[button + 0x40, 4] = rng.randrange(400); pokes[button + 0x44, 4] = rng.randrange(400)
            for at in (0xBC, 0xD8, 0xF4): text(w + at)
            pokes[w + 0x110, 4] = rng.randrange(6); pokes[w + 0x114, 4] = rng.choice((0, self.font, self.font)); pokes[w + 0x118, 4] = rng.choice((0, self.font, self.font)); [pokes.__setitem__((w + at, 4), rng.randrange(40)) for at in range(0x11C, 0x14C, 4)]; flag(w + 0x14C, .8); pokes[w + 0x150, 4] = rng.randrange(-5, W + 5) & 0xFFFFFFFF; pokes[w + 0x154, 4] = rng.randrange(-5, H + 5) & 0xFFFFFFFF
            pokes[w + 0x158, 4] = rng.randrange(60); flag(w + 0x15C); pokes[w + 0x160, 4] = rng.choice((0x7FFFFFFF, 0x7FFFFFFF, 1000)); pokes[w + 0x164, 4] = rng.randrange(20); pokes[w + 0x168, 4] = rng.randrange(20); give("clicks", rng.randrange(-1, 3)); give("button", rng.choice((999, 1000, 1001, 1002))); give("index", rng.randrange(6)); give("colour", self.room + 0x80); give("manager", g)
            if name == "Dialog_MouseDrag": give("x", rng.randrange(-900, 900)); give("y", rng.randrange(-900, 900))
            if name == "Dialog_WaitForResult" and rng.random() < .2: pokes[w + 0x20, 4] = 0
        if arg in ("bar", "barPart"):
            for i, button in enumerate((self.kinds["ButtonWidget*"][which], self.kinds["DialogButton*"][which])): pokes[w + 0xA4 + 4 * i, 4] = button; pokes[button + 0x48, 4] = rng.randrange(5, 30); name == "ScrollbarWidget_Destruct" and rng.random() < .4 and pokes.__setitem__((w + 0xA4 + 4 * i, 4), 0)
            flag(w + 0xAC); pokes[w + 0xB0, 4] = rng.randrange(99); most, page = rng.choice(((10, 3), (100, 7.5), (5, 8), (4, 4), (1000, 1), (0, 0))); real(w + 0xC0, most); real(w + 0xC8, page); real(w + 0xB8, rng.choice((0, most - page, most - page - 1, most, -1, rng.uniform(0, 10)))); flag(w + 0xD0); pokes[w + 0xD4, 4] = rng.choice((0, 0, 12, 20)); flag(w + 0xD8)
            for at in (0xDC, 0xE0, 0xE4, 0xF4, 0xF8): pokes[w + at, 4] = rng.randrange(120)
            pokes[w + 0xE8, 4] = rng.randrange(4); pokes[w + 0xEC, 4] = rng.choice((0, 5, 23, 24, 25)); pokes[w + 0xF0, 4] = rng.choice((0, 5, 23, 24, 25)); pokes[w + 0xFC, 4] = self.listeners["Slider"]; [pokes.__setitem__((w + at, 4), picture(.5)) for at in (0x100, 0x104, 0x108)]; low, high = struct.unpack("<2I", struct.pack("<d", rng.choice((-1, 0, .3, 1, 7.5)))); give("lowWord", low); give("highWord", high); give("button", rng.randrange(2)); give("x", rng.randrange(120)); give("y", rng.randrange(120))
        if arg in ("list", "listPart"):
            lists = self.kinds["List*"]; count = rng.randrange(9); joined = rng.random() < .6; bar = self.kinds["Scrollbar*"][which]; real(bar + 0xB8, rng.choice((0, 3, 7.5)))
            for i, l in enumerate(lists):
                texts, colours = self.lines[i]; pokes[l + 0xC4, 4] = texts + 0x1C * count; pokes[l + 0xDC, 4] = colours + 16 * count; pokes[l + 0x104, 4] = lists[i - 1] if joined and i else 0; pokes[l + 0x108, 4] = lists[i + 1] if joined and i < 2 else 0; pokes[l + 0x100, 4] = rng.choice((0, self.listeners["List"], self.listeners["List"])); pokes[l + 0xA4, 4] = 70 + i; [pokes.__setitem__((l + at, 4), rng.randrange(-1, 5) & 0xFFFFFFFF) for at in (0xF8, 0xFC)]
                for k in range(8): n = rng.choice((0, 3, 8)); t = texts + 0x1C * k; pokes[t + 4, 4] = 0x41424344 + rng.randrange(3); pokes[t + 8, 4] = 0x45464748; pokes[t + 4 + n, 1] = 0; pokes[t + 0x14, 4] = n; pokes[t + 0x18, 4] = 15
            colours = m.u32(w + 0x78); pokes[w + 0x7C, 4] = colours + 16 * rng.choice((5, 6)); pokes[w + 0xA8, 4] = self.font; pokes[w + 0xAC, 4] = rng.choice((0, bar, bar)); pokes[w + 0xB0, 4] = rng.randrange(3); real(w + 0xE8, rng.choice((0, 0, 1, 2.5, 4))); real(w + 0xF0, rng.choice((1, 3.4, 9))); pokes[w + 0x114, 4] = rng.choice((0xFFFFFFFF, 12, 30)); [flag(w + at) for at in (0x10C, 0x10D, 0x118, 0x119)]
            own = pokes[w + 0x114, 4]; tall = rng.choice((10, 19 + 8, 20, 60, 200)); pokes[w + 0x4C, 4] = tall; give("height", rng.choice((10, 27, 28, 20, 38, 39, 100))); give("index", rng.randrange(-1, 9)); give("line", rng.randrange(-1, 6)); give("tells", rng.randrange(2)); give("y", rng.randrange(-20, 150)); give("way", rng.randrange(-1, 2)); give("colour", self.room + 0x80)
            text(self.room + 0x240); k = rng.randrange(8); [pokes.__setitem__((self.room + 0x240 + at, 4), pokes[self.lines[which][0] + 0x1C * k + at, 4]) for at in (4, 8, 0x14, 0x18)]; give("text", self.lines[which][0] + 0x1C * k if rng.random() < .7 else self.room + 0x240)
            low, high = struct.unpack("<2I", struct.pack("<d", rng.choice((0, 1, 7.5)))); give("lowWord", low); give("highWord", high)
            if name in ("ListWidget_GetStringAt", "ListWidget_SetLine", "ListWidget_GetSortKey", "ListWidget_RemoveLine"): give("line", rng.randrange(count) if count else 0); give("result", self.room + 0x280)
            if name == "ListWidget_RemoveLine" and (not count or rng.random() < .2): give("line", -1)
            for l in lists: pokes[l + 0x110, 4] = rng.choice((0, 3, 7, 9, 20))
            if "maybeFont" in names: give("maybeFont", rng.choice((0, self.font)))
        if arg == "edit":
            text(w + 0xA4); pokes[w + 0xD4, 4] = 0; pokes[w + 0xD8, 4] = 15; pokes[w + 0x120, 1] = rng.choice((0, 0x2A))
            pokes[w + 0xA0, 4] = rng.randrange(90); pokes[w + 0xFC, 4] = self.listeners["Edit"]; pokes[w + 0x104, 4] = rng.randrange(6); pokes[w + 0x108, 4] = rng.randrange(-1, 6) & 0xFFFFFFFF; flag(w + 0x102); pokes[m.u32(w + 0x78) + 0xC, 4] = rng.choice((255, 255, 100)); give("clicks", rng.randrange(0, 4)); give("key", rng.choice((9, 0x40, 0x41, 0x59, 0x5A, 0x5B, rng.randrange(255)))); give("letter", rng.choice((0x2F, 0x30, 0x39, 0x3A, 0x40, 0x41, 0x5A, 0x5B, 0x5F, 0x60, 0x61, 0x7A, 0x7B, 0xC0, 0xFF, 0x80)))
            pokes[w + 0x118, 4] = rng.choice((0xFFFFFFFF, 5)); pokes[w + 0x11C, 4] = rng.choice((0xFFFFFFFF, 0, 6, 20, 40, 100)); pokes[w + 0xDC, 4] = rng.choice((0, self.font, self.font)); pokes[w + 0x114, 4] = rng.choice((0, 1, 3, 9)); pokes[w + 0x138, 4] = 0; pokes[w + 0x13C, 4] = 15; give("font", self.font); give("maybeWidthFont", rng.choice((0, self.font))); give("text", self.room + 0x240); text(self.room + 0x240)
            if name in ("EditWidget_GetCharAt", "EditWidget_FocusCursor", "EditWidget_EnforceMaxPixels", "EditWidget_SetFont") and rng.random() < .9: pokes[w + 0xDC, 4] = self.font
            if name == "EditWidget_FocusCursor":
                if rng.random() < .5: pokes[w + 0xB8, 4] = 14
                pokes[w + 0x48, 4] = rng.choice((0, 8, 9, 20, 22, 23, 40, 80, 200)); pokes[w + 0x104, 4] = rng.randrange(pokes[w + 0xB8, 4] + 1); pokes[w + 0x114, 4] = rng.randrange(pokes[w + 0xB8, 4] + 1) if rng.random() < .7 else rng.randrange(30)
            if name == "EditWidget_Draw":
                n = pokes[w + 0xB8, 4]; pokes[w + 0x104, 4] = rng.randrange(n + 1); pokes[w + 0x108, 4] = rng.randrange(-1, n + 1) & 0xFFFFFFFF; pokes[w + 0x114, 4] = rng.randrange(n + 1); pokes[w + 0x48, 4] = rng.choice((9, 20, 40, 100)); [flag(w + at) for at in (0x67, 0x100, 0x101)]
            if name in ("EditWidget_UpdateCaretPos", "EditWidget_GotFocus", "EditWidget_LostFocus", "EditWidget_Update"):
                pokes[w + 0x40, 4] = rng.randrange(-30, 130) & 0xFFFFFFFF; pokes[w + 0x44, 4] = rng.randrange(-30, 130) & 0xFFFFFFFF; flag(m.app + 0x39E); pokes[m.app + 0xC0, 4] = pokes[m.app + 0xC4, 4] = 100; flag(w + 0x67, .8); flag(w + 0x100); pokes[w + 0x110, 4] = 40; pokes[w + 0x10C, 4] = rng.choice((0, 38, 39, 40, 41))
                if rng.random() < .2 and "Focus" in name: pokes[w + 0x20, 4] = 0
            if name == "EditWidget_ProcessKey":
                n = pokes[w + 0xB8, 4]; pokes[w + 0x104, 4] = rng.randrange(n + 1); pokes[w + 0x108, 4] = rng.randrange(-1, n + 1) & 0xFFFFFFFF if rng.random() < .6 else 0xFFFFFFFF; flag(g + 0x12C); flag(g + 0x12D); pokes[w + 0xDC, 4] = self.font; flag(self.program + 0xF5); flag(w + 0x100)
                text(w + 0x124); pokes[w + 0x140, 4] = rng.randrange(6); pokes[w + 0x144, 4] = rng.randrange(-1, 6) & 0xFFFFFFFF; at = pokes[w + 0x104, 4]; pokes[w + 0x148, 4] = rng.choice((0xFFFFFFFF, at, at - 1 & 0xFFFFFFFF, 7)); pokes[w + 0x118, 4] = rng.choice((0xFFFFFFFF, 0xFFFFFFFF, 5, 12))
                text(self.room + 0x2C0); rng.random() < .5 and pokes.__setitem__((self.room + 0x2C0 + 4 + rng.randrange(8), 1), rng.choice((10, 13, 0xE4, 0x37)))
                special = rng.random() < .35; give("letter", rng.choice((3, 0x16, 0x16, 0x18, 0x1A)) if special else rng.choice((0, 0x1F, 0x20, 0x41, 0x7A, 0x7F, 0x80, 0xE4))); give("key", rng.choice((0, 0, 0, 0, 0x10, 0x11, 8, 8, 0xD, 0x23, 0x24, 0x25, 0x25, 0x26, 0x27, 0x27, 0x28, 0x2E, 0x2E, 0x2D)))
            if name == "EditWidget_GetCharAt": give("x", rng.randrange(-3, 80)); pokes[w + 0x114, 4] = rng.randrange(pokes[w + 0xB8, 4] + 1)
            for n in self.rings[which]: pokes[n + 8, 4] = self.font if name == "EditWidget_EnforceMaxPixels" else rng.choice((0, self.font, self.font)); pokes[n + 12, 4] = rng.choice((0xFFFFFFFF, 0, 10, 30, 60))
