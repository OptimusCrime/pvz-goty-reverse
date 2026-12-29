#!/usr/bin/env python3
"""Rules of the framework's input parts (edit field, list, scroll bar, XML, properties, descriptions, addresses), run in the emulator with small records made here.
Every text in it is made up; there is no network: sockets are stand-ins.

  python tools/input_rules.py
"""
import struct
from concurrent.futures import ProcessPoolExecutor
from framework_rules import f64, halves, machine, real, string, told
CODE = 0x0EFF0800  # spare addresses for stand-ins, as in framework_rules
APP, COPY, PASTE = 0x731CDC, 0x5E0240, 0x5E0380

def table(m, source, slots, base=0, size=100):
    """A copy of a class's table in which some slots lead to stand-ins: {slot: (arguments, action or result)}"""
    t = m.alloc(4 * size + 4)
    if source: m.write(t, m.read(source, 4 * size))
    for slot, (args, act) in slots.items():
        at = CODE + base + 8 * slot; m.put(t + 4 * slot, at)
        m.replace(at, lambda x, n=args, f=act: x.ret(f(x) if callable(f) else f, 4 * n))
    return t
def thing(m, slots, base): a = m.alloc(0x200); m.put(a, table(m, 0, slots, base, 40)); return a
def set_text(m, a, text):
    m.put(a + 0x14, len(text), max(15, len(text)))
    if len(text) > 15: m.put(a + 4, m.text(text))
    else: m.write(a + 4, text.encode("latin1") + b"\0")
def files(m, content):
    """The parsers' own way to files, answered from memory."""
    at = [0]
    def read(x): n = x.arg(1) * x.arg(2); part = content[at[0]:at[0] + n]; at[0] += len(part); x.write(x.arg(0), part); x.ret(len(part) // max(1, x.arg(1)))
    def seek(x): at[0] = {0: 0, 1: at[0], 2: len(content)}[x.arg(2)] + x.i32(x.esp + 8); x.ret(0)
    def one(x): c = content[at[0]] if at[0] < len(content) else -1; at[0] += c >= 0; x.ret(c)
    def back(x): at[0] -= x.i32(x.esp + 4) >= 0; x.ret(0)
    for a, f in ((0x5F4920, lambda x: x.ret(1)), (0x5F49E0, lambda x: x.ret(0)), (0x5F4A40, seek), (0x5F4A90, lambda x: x.ret(at[0])), (0x5F4AD0, read), (0x5F4B30, one), (0x5F4B70, back), (0x5F4BC0, lambda x: x.ret(int(at[0] >= len(content))))): m.replace(a, f)

class Edit:
    """One edit field. Letters are 8 wide, w 12, # has no width; the listener refuses x."""
    def __init__(self, text="", limit=-1, pixels=-1):
        self.m = m = machine(); app = m.alloc(0x900); m.put(APP, app); m.write(app + 0xF5, b"\1"); self.held = ""; self.said = []; self.refuse = None
        wide = lambda t: sum({"w": 12, "#": 0}.get(c, 8) for c in t)
        font = thing(m, {7: (1, lambda x: wide(told(x, x.arg(0)))), 8: (1, lambda x: wide(chr(x.arg(0) & 255)))}, 0)
        ear = thing(m, {0: (2, lambda x: self.said.append("Enter") or 0), 1: (2, 1), 2: (2, lambda x: int(x.arg(1) & 255 != 120)), 3: (2, lambda x: int(told(x, x.arg(1)) != self.refuse))}, 0x200)
        self.mgr = m.alloc(0x220); m.put(self.mgr + 0x6C, app); self.e = e = m.alloc(0x180); m.call(0x555EB0, 7, ear, ecx=e)
        m.put(e, table(m, m.u32(e), {17: (0, 0)}, 0x400)); m.put(e + 0x20, self.mgr); m.put(e + 0x40, 0, 0, 88, 20); m.put(e + 0xDC, font); m.put(e + 0x118, limit, pixels)
        m.replace(COPY, lambda x: (setattr(self, "held", told(x, x.arg(0))), x.ret(0, 4)))
        m.replace(PASTE, lambda x: (set_text(x, x.arg(0), self.held), x.ret(x.arg(0), 4)))
        if text: m.call(0x556290, string(m, text), 1, ecx=e)
    def type(self, text):
        for c in text: self.m.call(0x558E80, ord(c), ecx=self.e)
        return self
    def key(self, *keys, shift=False, ctrl=False):
        m = self.m; m.write(self.mgr + 0x12C, bytes((shift, ctrl)))
        for k in keys: m.call(0x557110, *((0, k) if k in (3, 22, 24, 26) else (k, 0)), ecx=self.e)
        m.write(self.mgr + 0x12C, b"\0\0"); return self
    def at(self, n): self.m.put(self.e + 0x104, n, -1); return self
    def show(self):
        m = self.m; t = told(m, self.e + 0xA4); n, s = m.i32(self.e + 0x104), m.i32(self.e + 0x108)
        for i, c in sorted([(n, "|")] + ([(s, "^")] if s >= 0 else []), reverse=True): t = t[:i] + c + t[i:]
        return ascii(t)[1:-1]
LEFT, UP, RIGHT, DOWN, HOME, END, BACK, DELETE, ENTER = 37, 38, 39, 40, 36, 35, 8, 46, 13

def editing(_):
    out = []; do = lambda name, e: out.append(f"{name}: {e.show()}")
    do("text set by the program", Edit("abc")); do("then a letter", Edit("abc").type("Q")); do("typed, x refused, # without width", Edit().type("axb#c")); do("letters 0x1f 0x7f 0x80 0xe9", Edit().type("\x1f\x7f\x80\xe9"))
    e = Edit("abcd").at(2); do("letter in the middle", e.type("Q")); do("back", e.key(BACK)); do("delete", e.key(DELETE)); do("home, back", e.key(HOME, BACK)); do("end, delete, right", e.key(END, DELETE, RIGHT)); do("up, down", e.key(UP, DOWN))
    e = Edit("abcdef").at(1); do("shift right twice", e.key(RIGHT, RIGHT, shift=True)); do("then left", e.key(LEFT))
    e = Edit("abcdef").at(1).key(RIGHT, RIGHT, shift=True); do("then right", e.key(RIGHT)); e = Edit("abcdef").at(1).key(RIGHT, RIGHT, shift=True); do("then a letter", e.type("Q"))
    e = Edit("abcdef").at(1).key(RIGHT, RIGHT, shift=True); do("then delete", e.key(DELETE)); e = Edit("abcdef").at(3); do("shift end", e.key(END, shift=True)); do("then home", e.key(HOME)); return "; ".join(out)
def words(_):
    out = []; e = Edit("one two_2, (three)").at(0); m = e.m; row = [e.show()]
    for _ in range(5): row.append(e.key(RIGHT, ctrl=True).show())
    out.append("ctrl right: " + " ".join(f"[{x}]" for x in row)); row = [e.key(END).show()]
    for _ in range(5): row.append(e.key(LEFT, ctrl=True).show())
    out.append("ctrl left: " + " ".join(f"[{x}]" for x in row))
    for n in (1, 3, 5): e.at(n); m.call(0x559450, ecx=e.e); out.append(f"word at {n}: [{e.show()}]")
    out.append("letters of a word below 128: " + "".join(chr(c) for c in range(128) if m.call(0x557090, c, ecx=e.e) & 255)); out.append(f"letters of a word from 128 on: {sum(m.call(0x557090, c, ecx=e.e) & 255 for c in range(128, 256))}"); return "; ".join(out)
def clipboard(_):
    out = []; e = Edit("abcdef").at(1).key(RIGHT, RIGHT, shift=True); e.key(3); out.append(f"copy: {e.show()} holds {e.held!r}"); e.key(24); out.append(f"cut: {e.show()}"); e.key(END).key(22); out.append(f"paste: {e.show()}")
    e.key(3); out.append(f"copy of nothing leaves {e.held!r}"); e.held = "1x2#3\nnext"; e.key(22); out.append(f"paste '1x2#3', line break, 'next': {e.show()}")
    e = Edit("abc").at(3).type("de"); e.key(26); out.append(f"typed de, undo: {e.show()}"); e.key(26); out.append(f"undo again: {e.show()}"); e.type("f").key(BACK, BACK).key(26); out.append(f"f, back twice, undo: {e.show()}")
    e = Edit("secret"); e.m.write(e.e + 0x120, b"*"); e.at(0).key(END, shift=True).key(3); out.append(f"copy from a field with stars holds {e.held!r}"); return "; ".join(out)
def limits(_):
    out = []; e = Edit("abcde", limit=5).at(2); out.append(f"limit 5, letter in the middle: {e.type('Q').show()}"); out.append(f"at the end: {e.key(END).type('Z').show()}"); e = Edit("ab", limit=5).at(2); e.held = "123456"; out.append(f"paste of six: {e.key(22).show()}")
    e = Edit("abcd", pixels=40).at(4); out.append(f"40 pixels, letters of 8: {e.type('efg').show()}"); e = Edit("abc", pixels=40).at(3); out.append(f"wide ones of 12: {e.type('www').show()}")
    e = Edit("abc").at(3); e.refuse = "abcd"; out.append(f"whole text refused: {e.type('d').show()}"); e = Edit(); e.type("ab").key(ENTER); out.append(f"Enter: {e.said} {e.show()}")
    e = Edit("abcdefghijklmnop"); m = e.m; m.call(0x559020, 1, ecx=e.e); out.append(f"16 letters of 8 in 88 pixels, cursor at the end: shown from {m.i32(e.e + 0x114)}"); m.put(e.e + 0x114, 0)
    out.append("mouse at 0, 8, 9, 16, 17, 25, 200: cursor " + " ".join(str(m.call(0x558EC0, x, 5, ecx=e.e)) for x in (0, 8, 9, 16, 17, 25, 200))); return "; ".join(out)

def lists(_):
    m = machine(); m.put(APP, m.alloc(0x900)); out = []
    def make(ordered=(), plain=()):
        font = thing(m, {4: (0, 10), 7: (1, 20)}, 0); ear = thing(m, {2: (3, 0)}, 0x200); a = m.alloc(0x180); m.call(0x553D20, 9, 0, ear, ecx=a)
        m.put(a, table(m, m.u32(a), {17: (0, 0)}, 0x400)); m.put(a + 0xA8, font); m.put(a + 0x114, 10); m.put(a + 0x48, 100, 48)
        for t in plain: m.call(0x554820, string(m, t), 0, ecx=a)
        for t in ordered: m.call(0x554820, string(m, t), 1, ecx=a)
        return a
    def show(a): b, e = m.u32(a + 0xB4 + 0xC), m.u32(a + 0xB4 + 0x10); return " ".join(told(m, i) for i in range(b, e, 28))
    names = ("pear", "Fig", "apple", "10", "9", "Kiwi"); out.append("added in order: " + show(make(ordered=names))); a = make(plain=names); m.call(0x554270, 1, ecx=a); up = show(a); m.call(0x554270, 0, ecx=a); out.append(f"sorted 1: {up}; sorted 0: {show(a)}")
    a = make(plain=names); m.put(a + 0x110, 4); m.call(0x554270, 1, ecx=a); t = m.alloc(0x1C); m.call(0x553FF0, t, 0, ecx=a); out.append(f"sorted 1 with keys filled to 4: {show(a)}, first key {told(m, t)}")
    m.put(a + 0x20, thing(m, {}, 0x600)); m.put(m.u32(a + 0x20) + 0x6C, m.alloc(0x900)); m.replace(0x5E0480, lambda x: x.ret(0, 4)); row = []
    for y in (3, 4, 13, 14, 43, 44, 63, 64): m.call(0x555860, 20, y, ecx=a); row.append(f"{y}: {m.i32(a + 0xF8)}")
    out.append("line under the pointer at height " + ", ".join(row)); return "; ".join(out)
def scroll(_):
    m = machine(); m.put(APP, m.alloc(0x900)); heard = []; ear = thing(m, {0: (3, lambda x: heard.append(f64(x, x.esp + 8)) or 0)}, 0x200); a = m.alloc(0x180); m.call(0x5523D0, 5, ear, ecx=a); m.put(a, table(m, m.u32(a), {17: (0, 0)}, 0x400)); out = []
    m.put(a + 0x40, 0, 0, 20, 240); m.call(0x552B90, *halves(100.0), ecx=a); m.call(0x552BD0, *halves(10.0), ecx=a); value = lambda: f64(m, a + 0xB8)
    def changes(times, step):
        row = []
        for i in range(1, times + 1):
            old = value(); step()
            if value() != old: row.append(f"{i}:{value():g}")
        return " ".join(row)
    out.append(f"bar of 240 with lines 100, page 10: thumb {m.call(0x552FA0, ecx=a)} of {m.call(0x552F00, ecx=a)}"); m.call(0x553710, 1, ecx=a + 0xA0); out.append(f"button down: {value():g}"); out.append("held, update and value: " + changes(28, lambda: m.call(0x553790, 1, ecx=a + 0xA0)))
    m.call(0x552C10, *halves(0.0), ecx=a); m.call(0x553A90, 5, 150, 1, 1, ecx=a); out.append(f"press at 150: {value():g}"); out.append("held: " + changes(80, lambda: m.call(0x553850, ecx=a)) + f", state {m.i32(a + 0xE8)}"); m.call(0x553BE0, 5, 150, 1, 1, ecx=a)
    m.call(0x552C10, *halves(0.0), ecx=a); at = m.call(0x553020, ecx=a) + 3; m.call(0x553A90, 5, at, 1, 1, ecx=a); row = []
    for y in (at + 20, at + 90, 500, -50): m.call(0x553C30, 5, y, ecx=a); row.append(f"{value():.2f}")
    out.append("thumb pulled by 20, 90, far down, far up: " + " ".join(row)); return "; ".join(out)
def slider(_):
    m = machine(); m.put(APP, m.alloc(0x900)); heard = []; ear = thing(m, {0: (3, lambda x: heard.append(round(f64(x, x.esp + 8), 3)) or 0)}, 0x200); a = m.alloc(0x180); m.call(0x551420, 0, m.alloc(0x40), 3, ear, ecx=a); m.replace(0x5E0480, lambda x: x.ret(0, 4)); out = []
    image = m.u32(a + 0xB8); m.put(image + 0x24, 20, 10); m.put(a, table(m, m.u32(a), {17: (0, 0), 19: (0, 0)}, 0x400)); m.put(a + 0x20, m.alloc(0x220)); m.put(m.u32(a + 0x20) + 0x6C, m.alloc(0x900)); m.put(a + 0x40, 0, 0, 120, 10); v = lambda: f"{f64(m, a + 0xA8):.3f}"
    m.call(0x551A30, 60, 5, 1, 1, ecx=a); out.append(f"width 120, thumb 20: press at 60 gives {v()}, told {heard}"); heard.clear(); m.call(0x551A30, 55, 5, 1, 1, ecx=a); row = []
    for x in (65, 65, 300, -9): m.call(0x551C90, x, 5, ecx=a); row.append(v())
    out.append(f"thumb taken at 55, pulled to 65, 65, 300, -9: {' '.join(row)}, told {heard}"); return "; ".join(out)

def places(_):
    m = machine(); out = []; got = []; note = lambda x: got.append(tuple(x.i32(x.esp + 4 + 4 * i) for i in range(4))) or 0
    w = thing(m, {40: (4, note)}, 0); other = m.alloc(0x200); m.put(other + 0x40, 100, 50, 60, 20)
    for flags in (0x100, 0x200, 0x400, 0x800, 0x1000, 0x2000, 0x4000, 0x8000, 0x10000, 0x20000, 0x40000, 0x80000, 0x100000, 0x200000, 1, 2, 0x10, 0x20, 0x40, 0x80, 0x1003, 0x300000): m.put(w + 0x40, 7, 8, 30, 10); m.call(0x551090, flags, other, 1, 2, 3, 4, ecx=w); out.append(f"{flags:x} {got.pop()}")
    return "widget at 7 8 of 30 by 10 beside one at 100 50 of 60 by 20, numbers 1 2 3 4: " + "; ".join(out)
def dialogs(_):
    m = machine(); out = []; got = []; rect = lambda x: tuple(x.i32(x.esp + 4 + 4 * i) for i in range(4)); d = m.alloc(0x200); g = m.alloc(0x220); m.put(g + 0x48, 800, 600)
    m.replace(0x550750, lambda x: (x.put(x.ecx + 0x40, *rect(x)), x.ret(0, 16))); buttons = [thing(m, {40: (4, lambda x: (x.put(x.ecx + 0x40, *rect(x)), got.append(rect(x)))[0] or 0)}, 0x200) for _ in range(3)]
    m.put(d, table(m, 0, {41: (2, lambda x: got.append((x.i32(x.esp + 4), x.i32(x.esp + 8))) or 0)}, 0x400)); m.put(d + 0x20, g); m.put(d + 0x124, 24); m.put(d + 0x128, 24, 24, 24, 24); m.put(d + 0x164, 8, 0)
    for n in (1, 2, 3): m.put(d + 0xAC, *(buttons[:n] + [0] * (3 - n))); got.clear(); m.call(0x55C400, 100, 100, 400, 200, ecx=d); out.append(f"{n} buttons in a dialog at 100 100 of 400 by 200: {got}")
    m.write(d + 0x14C, b"\1"); got.clear()
    for x, y in ((60, 60), (-500, -500), (2000, 2000)): m.put(d + 0x40, 100, 100, 400, 200); m.put(d + 0x150, 50, 50); m.call(0x55C7F0, x, y, ecx=d); out.append(f"pulled to {x} {y}: {got.pop()} held at {m.i32(d + 0x150)} {m.i32(d + 0x154)}")
    return "; ".join(out)

XML = (("plain", '<A><B id="x" n=5>one   two</B></A>'), ("own end", '<A><B id="x"/><C/></A>'), ("end with blank", '<A ></A >'), ("comment", "<A><!-- <x> -->t</A>"), ("instruction", "<?xml version='1'?><A/>"), ("signs", '<A n="a&amp;b">&lt;c&gt; &quot;</A>'), ("quoted sign", '<A n="a>b">"x<y"</A>'), ("single quotes", "<A n='a b'></A>"), ("twice", '<A n="1" n="2"/>'), ("lines", "<A>\n one\n\n two \n</A>"),
       ("wrong end", "<A>\n<B></A>"), ("end too many", "</A>"), ("left open", "<A><B></B>"), ("cut off", "<A><B"), ("> in text", "<A>a > b</A>"), ("< in a tag", "<A <B>"), ("odd sign", "<A>\x01</A>"))
def wide(m, text):
    a = m.alloc(0x1C); d = text.encode("utf-16le"); m.put(a + 0x14, len(text), max(7, len(text)))
    if len(text) > 7: b = m.alloc(len(d) + 2); m.write(b, d); m.put(a + 4, b)
    else: m.write(a + 4, d)
    return a
def attributes(m, e):
    out = []; head = m.u32(e + 0x74 + 0x18)
    def walk(n):
        if n != head and n: walk(m.u32(n)); out.append(f"{told(m, n + 12)}={told(m, n + 40)}"); walk(m.u32(n + 8))
    walk(m.u32(head + 4)); return ",".join(out)
def xml(i):
    name, text = XML[i]; m = machine(); p = m.alloc(0x100); m.call(0x5F4C00, ecx=p); m.call(0x613870, wide(m, text), ecx=p); m.call(0x5F4D00, ecx=p); out = []
    for _ in range(12):
        e = m.alloc(0x100); m.call(0x447FF0, e, ecx=e)
        if not m.call(0x5F5050, e, ecx=p) & 255: break
        kind = {1: "start", 2: "end", 3: "text", 4: "instruction", 5: "comment"}[m.u32(e)]; said = told(m, e + 0x20); more = attributes(m, e)
        out.append(kind + " " + ascii(said if kind != "comment" else told(m, e + 0x58))[1:-1] + (f" [{more}]" if more else "") + (f" ({told(m, e + 4)})" if told(m, e + 4) else ""))
    return f"{name}: " + "; ".join(out) + (f"; error in line {m.i32(p + 0x60)}" if m.read(p + 0x64, 1)[0] else "; end")

def property_file(rows, top="Properties"): return f"<{top}>" + "\n".join(f'<{k} id="{n}">{v}</{k}>' for k, n, v in rows) + f"</{top}>"
FILES = (("all kinds", property_file((("String", "s", "a  b"), ("Integer", "i", "-12"), ("Integer", "h", "0x1F"), ("Double", "d", "1.5"), ("Boolean", "b", "Yes")))),
         ("words", property_file([("Boolean", w, w) for w in "1 on true yes TRUE On 0 off false no NO".split()])), ("bad word", property_file((("Boolean", "a", "1"), ("Boolean", "b", "maybe")))), ("bad number", property_file((("Integer", "a", "7"), ("Integer", "b", "7x"), ("Integer", "c", "8")))), ("number with a fraction", property_file((("Integer", "a", "1.5"),))),
         ("empty number", property_file((("Integer", "a", ""),))), ("no id", "<Properties><String>x</String></Properties>"), ("other kind", property_file((("Colour", "a", "1"),))), ("other top", property_file((("Integer", "a", "1"),), "Things")), ("loose text", "<Properties>x</Properties>"), ("inner part", "<Properties><String id='a'>x<i>y</i></String></Properties>"), ("top twice", "<Properties/><Properties><Integer id='z'>3</Integer></Properties>"))
def zero(x, a): return x.read(a, 200).split(b"\0")[0].decode("latin1")
def formatted(x):  # the runtime library's own printing, for whole numbers and texts only
    at = x.arg(3); out = ""; parts = zero(x, x.arg(2)).replace("%s", "\0s").replace("%d", "\0d").split("\0")
    for i, part in enumerate(parts): out += part if not i else (zero(x, x.u32(at + 4 * i - 4)) if part[0] == "s" else str(x.i32(at + 4 * i - 4))) + part[1:]
    x.write(x.arg(0), out.encode("latin1") + b"\0"); x.ret(len(out))
def properties(i):
    name, text = FILES[i]; m = machine(); app = m.alloc(0x900); m.put(APP, app); out = []; p = m.alloc(0x40); m.call(0x5FB3C0, app, ecx=p); hold = wide(m, text)
    def wide_at(x, a): n = x.u32(a + 0x14); return x.read(x.u32(a + 4) if x.u32(a + 0x18) > 7 else a + 4, 2 * n).decode("utf-16le")
    m.replace(0x6A2679, formatted); m.replace(0x63C2A0, lambda x: (x.write(x.arg(0), x.read(hold, 28)), x.ret(x.arg(0), 4)))  # the buffer's text, handed over ready
    m.replace(0x5DE050, lambda x: (out.append(f"{told(x, x.arg(0))}={wide_at(x, x.arg(1))!r}"), x.ret(0, 8))); m.replace(0x5DE160, lambda x: (out.append(f"{told(x, x.arg(0))}={bool(x.arg(1) & 255)}"), x.ret(0, 8)))
    m.replace(0x5DE210, lambda x: (out.append(f"{told(x, x.arg(0))}={x.i32(x.esp + 8)}"), x.ret(0, 8))); m.replace(0x5DE2C0, lambda x: (out.append(f"{told(x, x.arg(0))}={f64(x, x.esp + 8):g}"), x.ret(0, 12)))
    ok = m.call(0x5FCAB0, m.alloc(0x40), ecx=p) & 255; error = told(m, p + 0xC); line = error.split("Line ")[-1].split()[0] if "Line " in error else "-"
    return f"{name}: {' '.join(out) or 'nothing'}; " + ("fine" if ok else f"refused, error in line {line}")

DESC = (("commands", b"one 1 'two  words', three;\ntwo (a, b (c d)) x=5;"), ("quotes", b"q 'it''s' \"a;b\" 'x\\'y' a\\,b;"), ("comments", b"# note; note\nx 1 # 2\n3;\n  # more;\ny;"), ("value of a list", b"p size=(1 2) = 3;"), ("no semicolon at the end", b"x 1; y 2"), ("list first", b"(a) b; c;"), ("open list", b"x (a b;\n c;"), ("closed too often", b"x a);y;"), ("two lists", b"x (a)(b);"), ("list right after a word", b"x a(b);"), ("open quote", b"x 'a;\ny;"), ("empty commands", b";;x;;"))
def descriptions(i):
    name, content = DESC[i]; m = machine(); files(m, content); p = m.alloc(0x100); m.call(0x6101C0, ecx=p)
    m.put(p, table(m, m.u32(p), {11: (1, lambda x: seen.append(raw(x, x.arg(0))) or 1)}, 0x400, 16)); seen = []
    def raw(x, e):
        if x.read(e + 4, 1)[0]: return "(" + " ".join(raw(x, x.u32(k)) for k in range(x.u32(e + 0x14), x.u32(e + 0x18), 4)) + ")"
        v = x.u32(e + 0x24); return "[" + told(x, e + 8) + "]" + ("=" + raw(x, v) if v else "")
    ok = m.call(0x611E40, string(m, "made.txt"), ecx=p) & 255; return f"{name}: " + " ".join(seen) + ("; fine" if ok else "; refused")
def texts(_):
    m = machine(); p = m.alloc(0x100); m.call(0x6101C0, ecx=p); out = []
    for t in ("'it''s'", '"a\\"b"', "'a\\\\b'", "plain", "''"): a = m.alloc(0x1C); m.call(0x610520, a, string(m, t), ecx=p); out.append(f"{t} is {told(m, a)}")
    out.append("needs no name: " + " ".join(f"{t}:{m.call(0x610490, string(m, t), ecx=p) & 255}" for t in ("12", "-3", "1.5", "+1", "'a'", "a1", "_a", ".5"))); return "; ".join(out)
def encodings(_):
    out = []
    for name, d in (("plain", b"a\xe9b"), ("UTF-8 with its mark", b"\xef\xbb\xbfa\xc3\xa9\xe2\x82\xacb"), ("UTF-16 low byte first", b"\xff\xfea\0\xac\x20"), ("UTF-16 high byte first", b"\xfe\xff\0a\x20\xac"), ("UTF-8 cut off", b"\xef\xbb\xbfa\xc3"), ("UTF-8 too long form", b"\xef\xbb\xbf\xc0\xafb"), ("UTF-8 surrogate", b"\xef\xbb\xbf\xed\xa0\x80b"), ("UTF-8 above 0xffff", b"\xef\xbb\xbf\xf0\x9f\x98\x80b"), ("UTF-16 pair", b"\xff\xfe\x3d\xd8\x00\xdeb\0")):
        m = machine(); files(m, d); p = m.alloc(0x100); m.call(0x612DB0, ecx=p); m.call(0x613610, string(m, "made.txt"), ecx=p); row = []
        for _ in range(6):
            c = m.alloc(4); r = m.call(m.u32(m.u32(p) + 24), c, ecx=p)
            if r: row.append({1: "illegal", 2: "end"}.get(r, str(r))); break
            row.append(f"{m.u32(c) & 0xFFFF:x}")
        out.append(f"{name}: {' '.join(row)}")
    return "; ".join(out)
def addresses(_):
    m = machine(); m.replace(0x6017D0, lambda x: x.ret(0)); out = []
    for t in ("http://made.example/a/b.txt", "made.example", "made.example:81/x", "http://made.example:8080", "https://made.example/x", "made.example/x?to=http://other/"):
        h = m.alloc(0x200); m.call(0x601100, string(m, t), ecx=h); out.append(f"{t} is {told(m, h + 0x7C) or '-'} {told(m, h + 0x98)} {m.u32(h + 0xB4)} {told(m, h + 0xB8)}")
    for base, rel in (("http://made.example/a/b.txt", "c.txt"), ("http://made.example/a/b.txt", "/c.txt"), ("http://made.example/a/b.txt", "http://other/x"), ("http://made.example/a/b.txt", "https://other/x"), ("http://made.example", "c.txt"), ("http://made.example", "/c.txt"), ("made.example", "c.txt")):
        a = m.alloc(0x1C); m.call(0x600060, a, string(m, base), string(m, rel), ecx=0); out.append(f"{base} + {rel} = {told(m, a)}")
    return "; ".join(out)
def paths(_):
    m = machine(); out = []
    for rel, base in (("b.txt", "c:\\a"), ("..\\b.txt", "c:\\a\\d\\"), ("../../b", "/x/y/z"), (".\\b", "c:\\a"), ("\\b", "c:\\a\\d"), ("e:\\b", "c:\\a"), ("..\\..\\..\\b", "c:\\a"), ("a/b", "c:\\x"), ("..", "c:\\a\\d"), ("b\\..\\c", "c:\\a")): a = m.alloc(0x1C); m.call(0x625A70, a, string(m, rel), string(m, base)); out.append(f"{rel} from {base} = {told(m, a)}")
    for t in ("c:\\a\\b.txt", "a/b.c/d", "b.txt", "a\\", "a.b.txt"):
        a, b, c, d = (m.alloc(0x1C) for _ in range(4)); s = string(m, t); m.call(0x626270, a, s, 0); m.call(0x626270, b, s, 1); m.call(0x626390, c, s, 0); m.call(0x626390, d, s, 1); out.append(f"{t}: name {told(m, a) or '-'} or {told(m, b) or '-'}, folder {told(m, c) or '-'} or {told(m, d) or '-'}")
    return "; ".join(out)
CASES = [("editing", editing, [0]), ("words", words, [0]), ("clipboard", clipboard, [0]), ("limits", limits, [0]), ("lists", lists, [0]), ("scroll bar", scroll, [0]), ("slider", slider, [0]), ("places", places, [0]), ("dialogs", dialogs, [0]), ("xml", xml, range(len(XML))), ("properties", properties, range(len(FILES))), ("description", descriptions, range(len(DESC))), ("texts in descriptions", texts, [0]), ("encodings", encodings, [0]), ("addresses", addresses, [0]), ("paths", paths, [0])]
def run(job):
    i, arg = job
    try: return job, CASES[i][1](arg)
    except Exception as e: return job, "not run: " + repr(e)[:300]

if __name__ == "__main__":
    with ProcessPoolExecutor(4) as pool:
        for (i, arg), text in pool.map(run, [(i, a) for i, c in enumerate(CASES) for a in c[2]]): print(f"{CASES[i][0]}: {text}")
