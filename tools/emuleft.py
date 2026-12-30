#!/usr/bin/env python3
"""For tools/emutest.py: small stand-ins for what is left of the program: the archive the music is read from, the clock."""
import struct
from emuhints import hint
from emulate import REPLACED
from unicorn.x86_const import UC_X86_REG_EDX

SOURCES = ("game/app_music_files", "game/app_names_days", "game/app_passed_on", "game/board_test_view")
CODES = 0x6A0FA1, 0x6A102F, 0x6A1671, 0x6A1893, 0x6A134B  # open, close, seek, tell, read, of the C library
class Left:
    def __init__(self, b):
        m = b.m; self.answer = m.alloc(0x40); self.archive = m.alloc(4); self.table = m.alloc(0x40); self.codes = [REPLACED + 0x3C00 + 16 * i for i in range(9)]; m.put(self.archive, self.table)  # not in the level: what is written there is put back
        for at, code in zip((4, 8, 0xC, 0x10, 0x14), self.codes): m.put(self.table + at, code)
        self.text = m.alloc(0x1C); self.far = m.alloc(0x100); self.dialog = m.alloc(0x200); self.field = m.alloc(0x100); m.put(self.dialog + 0x194, self.field); self.cell = m.alloc(4); m.put(self.cell, self.archive)
        b.places |= {"Named": [self.dialog]}
        def system(words, name, value):
            def act(x): b.outside.append(f"{name} {[x.read(x.arg(i), 80).split(bytes(1))[0] if i in (1, 2) else x.arg(i) for i in range(words)]}"); x.ret(value, 4 * words)
            at = m.alloc(16); m.replace(at, act); return at
        if not getattr(b, "asks", False): m.put(0x6D53DC, system(0, "active window", 0x4321)); m.put(0x6D52A4, system(4, "message", 1))
        # A numbered piece of music has a gap after its number that nobody fills: the original copies there what an earlier text left on the stack. It is emptied, then the original goes on.
        self.no_gap = m.alloc(0x20); code = bytes.fromhex("8B442408 C7400400000000") + m.read(0x461C50, 6); m.write(self.no_gap, code + b"\xE9" + (0x461C56 - (self.no_gap + len(code) + 5) & 0xFFFFFFFF).to_bytes(4, "little"))
def begin(b, put, say):
    m = b.m; c = b.left; answer = lambda x, i: x.u32(c.answer + 4 * i); near = lambda v: "stack" if 0x0F000000 <= v < 0x0F100000 else hex(v); letters = lambda x, a: x.read(a, 60).split(b"\0")[0]
    put(0x461C50, lambda x: None); m.actions.pop(m.stand_ins[0x461C50]); m.stand_ins[0x461C50] = c.no_gap; m.u.mem_write(0x461C50, b"\xE9" + struct.pack("<i", c.no_gap - 0x461C55))
    def noted(name, words, cells):  # the archive's own takes its arguments off the stack, the library's leaves them there
        def act(x, archive): say(name, archive, *[letters(x, x.arg(i)) if i in cells else hex(x.arg(i)) for i in range(words)]); x.ret(answer(x, 1 + ORDER.index(name)), 4 * words if archive else 0)
        return act
    ORDER = ("open", "close", "seek", "tell", "read")
    for name, words, cells, code, plain in zip(ORDER, (2, 1, 3, 1, 4), ((0, 1), (), (), (), ()), c.codes, CODES):
        act = noted(name, words, cells); m.actions[code] = lambda x, act=act: act(x, True); put(plain, lambda x, act=act: act(x, False))
    for i, (name, words) in enumerate((("module", 6), ("module, old", 5), ("stream", 5), ("attribute", 3))):
        m.actions[c.codes[5 + i]] = lambda x, name=name, words=words, i=i: (say(name, *[hex(x.arg(k)) for k in range(words)]), x.ret(answer(x, 6 + i), 4 * words))[1]
    def now(x): x.u.reg_write(UC_X86_REG_EDX, 0); x.ret(answer(x, 10), 0)
    put(0x6A209A, now)
    put(0x6A211F, lambda x: (say("time", x.read(x.arg(1), 8).hex()), x.put(x.arg(0), 1, 2, 3, 4, 5, answer(x, 11), 6, answer(x, 12), 0), x.ret(0, 0))[2])

    put(0x5DDDA0, lambda x: (say("resource error", hex(x.arg(0))), x.ret(0, 4))[1])
    if b.testing != "Board_DrawDebugText": return
    def words(x, at): return x.read(x.u32(at + 4) if x.u32(at + 0x18) >= 16 else at + 4, x.u32(at + 0x14))
    def formatted(x):  # as the library's printf does it
        import re
        pattern = x.read(x.arg(1), 100).split(b"\0")[0]; at = [x.esp + 12]
        def value(found):
            kind = found[0][-1:]; a = at[0]; at[0] += 8 if kind == b"f" else 4
            if kind == b"%": at[0] = a; return b"%"
            if kind == b"s": return x.read(x.u32(a), 40).split(b"\0")[0]
            return (found[0].decode() % (struct.unpack("<d", x.read(a, 8))[0] if kind == b"f" else x.i32(a))).encode()
        t = re.sub(rb"%[-0-9.]*[dsf%]", value, pattern); to = x.arg(0); far = c.far; say("made", t); len(t) > 15 and x.put(to + 4, far); x.write(far if len(t) > 15 else to + 4, t + b"\0"); x.put(to + 0x14, len(t), 255 if len(t) > 15 else 15); x.ret(to, 0)
    put(0x607010, formatted); put(0x59EA50, lambda x: (say("font", hex(x.arg(0))), x.ret(0, 4))[1]); put(0x59EA70, lambda x: (say("colour", x.read(x.arg(0), 16).hex()), x.ret(0, 4))[1])
    put(0x5A0E10, lambda x: (say("lines", words(x, x.arg(0)), *[x.arg(i) for i in range(1, 7)]), x.ret(0, 28))[1])
    put(0x69FD0A, lambda x: x.ret(0, 0))

def text(pokes, at, far, t):
    room = 15 if len(t) < 16 else 255; to = at + 4 if room == 15 else far; pokes[at + 0x14, 4] = len(t); pokes[at + 0x18, 4] = room
    if room > 15: pokes[at + 4, 4] = far
    t = (t + b"\0" * 4)[:len(t) + 4 & ~3]; pokes.update({(to + i, 4): struct.unpack("<I", t[i:i + 4])[0] for i in range(0, min(len(t), 256), 4)})
@hint("Music_LoadFile", "Music_LoadAll", "Music_LoadCredits")
def _(b, pokes, mine, give, rng, exact):
    m = b.m; c = b.left; pick = rng.choice; library = m.u32(0x731D84); output = m.u32(b.desk.music + 4)
    for at, code in ((0x8C, c.codes[5]), (0x88, c.codes[6]), (0x94, c.codes[7]), (0xA8, c.codes[8])): pokes[library + at, 4] = code
    pokes[0x731C58, 4] = 1; pokes[0x731C5C, 4] = c.cell; pokes[c.cell, 4] = pick((0, c.archive, c.archive)); pokes[library + 8, 1] = rng.randrange(2); pokes[output + 0x28, 4] = 0x200
    for i, v in enumerate((pick((0, c.archive)), pick((0, 0x777, 0x777, 0x777)), 0, 0, pick((0, 100, 5000)), 0, pick((0, 0x500, 0x500)), pick((0, 0x501, 0x501)), pick((0, 0x502, 0x502)))): pokes[c.answer + 4 * i, 4] = v
    text(pokes, c.text, c.far, pick((b"plain", b"a.mo3", b"b.OGG", b"c.wav", b"d.mp3", b"sounds\\some.thing.Ogg", b"x.oggs", b"", b".")))
    give("name", c.text); give("music", b.desk.music); give("copy", rng.randrange(1, 6))
    output = m.u32(m.app + 0x3A8); tree = m.u32(output + 0x1C); node = m.u32(tree + 8); top = m.u32(tree + 4); pokes[b.desk.music, 4] = m.app
    for at in (tree, top, m.u32(top), m.u32(top + 8), node): pokes.update({(at + i, 4): m.u32(at + i) for i in (0, 4, 8, 0x10, 0x40)})  # the tree stays one
    for at in (output + 4, output + 0x1C, output + 0x20): pokes[at, 4] = m.u32(at)
    pokes[node + 0x10, 4] = pick((4, 5))
    if "load music" in b.desk.answers: pokes[b.desk.answers["load music"], 4] = pick((0, 1, 1))
    for at, black in ((top, 1), (m.u32(top), 1), (m.u32(top + 8), 1), (node, 0)): pokes[at + 0x40, 1] = black  # as the library colours a tree
@hint("App_ErrorBox")
def _(b, pokes, mine, give, rng, exact): app = b.m.app; pokes[0x731CDC, 4] = rng.choice((0, app, app)); pokes[app + 0x374, 4] = rng.choice((0, 0x1234)); give("words", 0x111); give("heading", 0x222)
@hint("Text_TrimName")
def _(b, pokes, mine, give, rng, exact):
    c = b.left; give("dialog", c.dialog); give("result", c.text); text(pokes, c.field + 0xA4, c.far, b"".join(rng.choice((b" ", b" ", b"a", b"B", b"cde")) for _ in range(rng.choice((0, 1, 2, 5, 12, 30)))))
@hint("Date_DaysSince2000")
def _(b, pokes, mine, give, rng, exact): c = b.left; pokes.update({(c.answer + 40, 4): rng.randrange(1 << 31), (c.answer + 44, 4): rng.randrange(95, 540), (c.answer + 48, 4): rng.randrange(366)})
@hint("Board_DrawDebugText")
def _(b, pokes, mine, give, rng, exact):
    m = b.m; c = b.left; pick = rng.choice; board = m.board; give("board", board); music = b.desk.music; boss = m.u32(board + 0xA8); near = lambda v: pick((v, v, v + 1, v + 2, v - 3, v + 200))
    pokes.update({(board + 0x5610, 4): pick((0, 1, 1, 1, 2, 2, 2, 2, 3, 4, 5)), (board + 0x55B4, 4): rng.randrange(1000), (board + 0x55B8, 4): rng.randrange(1, 2500), (board + 0x55AC, 4): pick((-1, 0, 500, 900)), (board + 0x55B0, 4): pick((500, 501, 502, 4000)), (board + 0x55BC, 4): pick((0, 300)),
                  (board + 0xB8, 4): rng.randrange(30), (music + 8, 4): rng.randrange(8), (music + 0xC, 4): pick((-1, 1, 1, 1)), (music + 0x10, 4): 2, (music + 0x14, 4): 3, (music + 0x24, 4): rng.randrange(5), (music + 0x28, 4): rng.randrange(400), (music + 0x2C, 4): rng.randrange(6), (music + 0x34, 4): 17})
    order, row = rng.randrange(100), rng.randrange(256)
    for at in b.desk.orders.values(): pokes[at, 4] = pick((order, order, order + 1)) | near(row + 4) << 16
    pokes.update({k: v & 0xFFFFFFFF for k, v in pokes.items()})
    if rng.random() < .5: pokes.update({(boss + 0x24, 4): 25, (boss + 0xEC, 1): 0, (boss + 0x114, 4): 77, (boss + 0x134, 4): 5, (boss + 0x138, 4): 6, (boss + 0x13C, 4): 7})
