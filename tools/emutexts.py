"""For tools/emutest.py: the game's texts, its ways to the archive and typed words. A list of texts made up in memory, an archive and a disk that hold it, a map with two entries.
begin() and end() put the stand-ins in place for one test; what is kept of the file lies in emulated memory, so that every run starts alike."""
import struct
from emulate import REPLACED
from emuhints import hint
SLOTS = REPLACED + 0x3800
SOURCES = ("game/app_texts", "game/app_archive", "game/app_typed", "game/error_names", "game/shared_cache", "game/app_window")
VIEWS = (0x731C40, 0x731C58, 0x731CA8)
ROOM = 0x400

def prepare(b):
    m = b.m; b.texts = t = type("Texts", (), {})()
    t.content, t.words, t.copy = (m.alloc(ROOM) for _ in range(3)); t.length, t.place, t.kind, t.found, t.at, t.lack, t.number = (m.alloc(4) for _ in range(7)); t.view = m.alloc(4); t.other = m.alloc(4); t.archive = m.alloc(4); t.table = m.alloc(0x40); t.file = m.alloc(0x10); t.marks = m.alloc(0x20); t.typed = m.alloc(0x40)
    for at in range(0, 0x18, 4): m.put(t.table + at, SLOTS + 0x400 + 4 * at)  # stays: the level is put back to this after every run
    m.put(t.view, t.archive); m.put(t.archive, t.table); m.put(t.file + 8, 0x7700); t.nodes = [m.alloc(0x48) for _ in range(2)]
    for n, word in zip(t.nodes, ("a text", "a longer text of the list")):
        wide = word.encode("utf-16le") + b"\0\0"; room = m.alloc(0x80)
        if len(word) > 7: m.write(room, wide); m.put(n + 0x2C, room)
        else: m.write(n + 0x2C, wide)
        m.put(n + 0x3C, len(word), max(7, len(word)))
    t.table_of_marks = m.alloc(0x60); t.mark_names = [m.text(w) for w in ("SHORT", "NORMAL", "FLAVOR")]
    t.app_table, t.resources = m.alloc(0x200), m.alloc(0x100); m.write(t.app_table, m.read(m.u32(m.app), 0x1B0)); m.put(t.resources, t.resources + 0x80); t.own_slots = {}
    for k, (table, place) in enumerate(((t.app_table, 0x120), (t.app_table, 0x134), (t.app_table, 0x16C), (t.app_table, 0x1AC), (t.resources + 0x80, 0x38))): m.put(table + place, SLOTS + 0x500 + 16 * k); t.own_slots[k] = SLOTS + 0x500 + 16 * k
    t.memory = m.alloc(0x800); t.cache = m.alloc(0x50); t.entry_nodes = [m.alloc(0x18) for _ in range(4)]; t.pointer = m.alloc(4)
    t.names = [m.alloc(0x1C) for _ in range(9)]
    for a, word in zip(t.names, (b"[NAME]", b"[A_LONGER_NAME_OF_A_TEXT]", b"NAME", b"[]", b"[A", b"[A]", b"", b"A LONGER WORD THAN FIFTEEN", b"sukhbir")):
        if len(word) > 15: room = m.alloc(0x40); m.write(room, word); m.put(a + 4, room)
        else: m.write(a + 4, word.ljust(16, b"\0"))
        m.put(a + 0x14, len(word), max(15, len(word)))

def begin(b, address, source):
    m = b.m; t = b.texts; t.there = {}; t.slots = {}; t.used = 0
    if not source.startswith(SOURCES): return
    def code(at, action): slot = SLOTS + 16 * t.used; t.used += 1; m.of[slot] = at; m.actions[slot] = action; return slot
    def put(at, action):
        if at == address: return
        slot = code(at, action); t.there[at] = bytes(m.u.mem_read(at, 5)), m.stand_ins.get(at); m.stand_ins[at] = slot; m.u.mem_write(at, b"\xe9" + struct.pack("<i", slot - at - 5))
    def slot(at, action): t.slots.setdefault(at, bytes(m.u.mem_read(at, 4))); m.u.mem_write(at, struct.pack("<I", code(at, action)))
    note = b.outside.append; letters = lambda x, a: x.read(a, ROOM).split(b"\0")[0].decode("latin1"); word = lambda x, a: x.read(x.u32(a + 4) if x.u32(a + 0x18) > 15 else a + 4, x.u32(a + 0x14)).decode("latin1")
    def give(x, a, said): said = said.encode("latin1"); x.write(t.copy if len(said) > 15 else a + 4, said + b"\0"); len(said) > 15 and x.put(a + 4, t.copy); x.put(a + 0x14, len(said), max(15, len(said)))
    # the file, through the archive with the file's number first or by the library with it last
    def opened(x, what): note(f"{what} {letters(x, x.arg(0))} {letters(x, x.arg(1))}"); return 0 if x.u32(t.lack) & 1 else t.file if what == "open" else 0x7700
    def sought(x): note(f"seek {x.arg(0):#x} {x.arg(1)} {x.arg(2)}"); x.put(t.place, x.arg(1) + (x.u32(t.length) if x.arg(2) == 2 else 0)); return x.u32(t.number)
    def told(x): note(f"tell {x.arg(0):#x}"); return x.u32(t.place)
    def read(x): n = 0 if x.u32(t.lack) & 2 else min(x.arg(1) * x.arg(2), x.u32(t.length), ROOM); note(f"read {x.arg(1)} {x.arg(2)} {x.arg(3):#x}"); n and x.write(x.arg(0), x.read(t.content, n)); return n
    def closed(x): note(f"close {x.arg(0):#x}"); return x.u32(t.number)
    for at, act, n in ((4, lambda x: opened(x, "open"), 2), (8, closed, 1), (0xC, sought, 3), (0x10, told, 1), (0x14, read, 4)): m.actions[SLOTS + 0x400 + 4 * at] = lambda x, act=act, n=n: x.ret(act(x), 4 * n)
    for at, act in ((0x6A0FA1, lambda x: opened(x, "disk open")), (0x6A102F, closed), (0x6A1671, sought), (0x6A1893, told), (0x6A134B, read)): put(at, lambda x, act=act: x.ret(act(x)))
    slot(0x6D5080, lambda x: x.ret(0x1234)); slot(0x6D507C, lambda x: (note(f"shared {[x.arg(i) for i in range(5)]} {letters(x, x.arg(5))}"), x.ret(0x7100, 24))[1]); slot(0x6D5078, lambda x: (note(f"view {[x.arg(i) for i in range(5)]}"), x.ret(t.view if x.u32(t.kind) else t.other, 20))[1])
    slot(0x6D53DC, lambda x: (note("window in front"), x.ret(0x6666))[1]); slot(0x6D52A4, lambda x: (note(f"message {x.arg(0):#x} {letters(x, x.arg(1))} {letters(x, x.arg(2))} {x.arg(3)}"), x.ret(1, 16))[1])
    put(0x607010, lambda x: (give(x, x.arg(0), letters(x, x.arg(1)).replace("%s", letters(x, x.arg(2)))), x.ret(x.arg(0)))[1])
    put(0x6A154C, lambda x: (x.write(x.arg(0), letters(x, x.arg(1)).replace("%d", str(x.arg(2) - (x.arg(2) >> 31 << 32))).replace("%x", f"{x.arg(2):x}").encode() + b"\0"), x.ret(1))[1])
    put(0x5DE050, lambda x: (note(f"text {word(x, x.arg(0))!r} {x.read(x.u32(x.arg(1) + 4) if x.u32(x.arg(1) + 0x18) > 7 else x.arg(1) + 4, 2 * x.u32(x.arg(1) + 0x14))!r}"), x.ret(0, 8))[1])
    def find(x): note(f"find {word(x, x.arg(1))}"); i = x.u32(t.found); x.put(x.arg(0), x.u32(x.esi), x.u32(x.esi + 0x18) if i > 1 else t.nodes[i]); x.ret(x.arg(0), 8)
    put(0x5288E0, find)
    put(0x605BC0, lambda x: (give(x, x.arg(0), x.read(x.u32(x.arg(1) + 4) if x.u32(x.arg(1) + 0x18) > 7 else x.arg(1) + 4, 2 * x.u32(x.arg(1) + 0x14)).decode("utf-16le")), x.ret(x.arg(0)))[1])
    put(0x6A2987, lambda x: x.ret(x.arg(0) + 32 if 65 <= x.arg(0) <= 90 else x.arg(0)))
    if source.startswith("game/shared_cache"):  # memory by name, and the window of another program
        said = lambda name, n, answer: lambda x: (note(f"{name} {[x.arg(i) if not 0x0F000000 <= x.arg(i) < 0x0F100000 else 'stack' for i in range(n)]}"), x.ret(answer(x) & 0xFFFFFFFF, 4 * n))[1]
        named = lambda name, n, at, answer: lambda x: (note(f"{name} {[x.arg(i) for i in range(n) if i != at]} {letters(x, x.arg(at))}"), x.ret(answer(x), 4 * n))[1]
        slot(0x6D53D4, said("told", 4, lambda x: x.u32(t.number))); slot(0x6D512C, lambda x: x.ret(0x1234)); slot(0x6D507C, named("shared", 6, 5, lambda x: 0x7100)); slot(0x6D5078, said("shown", 5, lambda x: t.memory)); slot(0x6D515C, named("opened", 3, 2, lambda x: 0 if x.u32(t.lack) & 1 else 0x7200))
        for at, name, n in ((0x6D5138, "hidden", 1), (0x6D50EC, "closed", 1), (0x6D50E4, "enter", 1), (0x6D50D4, "leave", 1)): slot(at, said(name, n, lambda x: 1))
        slot(0x6D5368, named("message", 1, 0, lambda x: 0xC123))
        for at, name in ((0x6052A0, "make lock"), (0x6052C0, "end lock")): put(at, lambda x, name=name: (note(f"{name} {x.ecx:#x}"), x.ret(x.ecx))[1])
    if source.startswith("game/app_window"):  # Windows' pointers, the browser and the resources are only noted
        def noted(name, regs, n, take, answer=lambda x: 0): return lambda x: (note(f"{name} {[hex(getattr(x, r)) for r in regs]} {[x.arg(i) for i in range(n)]}"), x.ret(answer(x) & 0xFFFFFFFF, take))[1]
        def asked(x): note(f"ask {x.ecx:#x} {x.arg(0)} {x.arg(1)} {word(x, x.arg(2))!r} {word(x, x.arg(3))!r} {word(x, x.arg(4))!r} {x.arg(5)}"); x.ret(0, 24)
        turns = [0]; yes = lambda at: lambda x: x.u32(at) & 1
        def loads(x): turns[0] += 1; note(f"next {x.esi:#x}"); x.write(m.app + (0x365, 0x954, 0x56D, 0x9FF)[x.u32(t.number) & 3], bytes([turns[0] > 2])); x.ret(int(turns[0] < 5))
        for k, act in enumerate((asked, noted("end", ("ecx",), 1, 4), noted("draw", ("ecx",), 0, 0), noted("error", ("ecx",), 1, 4), lambda x: (turns.__setitem__(0, 0), note(f"group {x.ecx:#x} {word(x, x.arg(0))}"), x.ret(0, 4))[2])): m.actions[t.own_slots[k]] = act
        slot(0x6D5074, noted("module", (), 1, 4, lambda x: 0x400000)); slot(0x6D52A0, noted("pointer", (), 2, 8, lambda x: 0x5000 + x.arg(1))); slot(0x6D53D8, noted("set", (), 1, 4))
        put(0x5CE820, noted("failed", ("ecx",), 1, 4)); put(0x5CE880, noted("page", ("ecx",), 1, 8, yes(t.lack))); put(0x5E0240, noted("clipboard", ("ecx",), 1, 4)); put(0x521790, loads); put(0x60A9B0, noted("wrong?", ("ecx",), 0, 0, yes(t.lack))); put(0x47C7D0, lambda x: (note(f"load {x.arg(0):#x} {letters(x, x.arg(1))}"), x.ret(x.u32(t.found) & 1))[1])
        put(0x527D50, lambda x: (give(x, x.esi, letters(x, x.ecx) + " in other words" * (x.u32(t.place) & 1)), x.ret(x.esi))[1]); put(0x607010, lambda x: (note(f"format {letters(x, x.arg(1))} {[x.arg(i) for i in range(2, 9)]}"), give(x, x.arg(0), "formatted" + " and longer than that" * (x.u32(t.place) >> 1 & 1)), x.ret(x.arg(0)))[2])
        for at in (0x5FCC90, 0x5FCD20, 0x5FCD70, 0x60F380): put(at, lambda x, at=at: x.ret(x.ecx, 4 if at == 0x60F380 else 0))  # times and counts nobody uses
        put(0x6C0820, lambda x: x.ret(x.u32(t.place)))
    m.u.ctl_flush_tb()

def end(b):
    m = b.m; t = b.texts
    for at, (before, stand_in) in t.there.items(): m.u.mem_write(at, before); m.stand_ins.pop(at) if stand_in is None else m.stand_ins.__setitem__(at, stand_in)
    for at, before in t.slots.items(): m.u.mem_write(at, before)
    if t.there: m.u.ctl_flush_tb()

def entry(rng):
    name = rng.choice(("NAME", "a name", " BLANK ", "A_LONGER_NAME_THAN_THAT", "", "  ", " " * 20)); text = rng.choice(("text", "\r\nsome lines\r\nand more of them\r\n", "", " blanks ", "a text without an end of line, and long"))
    return f"[{name}]" + ("\r\n" + text + "\r\n" if rng.random() < .8 else "")

@hint("Pak_Interface", "Pak_FileOpen447f90", "Pak_Interface4603a0", "Pak_FileOpen460410", "Pak_CloseFile", "Pak_Seek", "Pak_Tell", "Pak_Read", "Pak_Interface527510", "Pak_FileOpen527580", "Text_ReadName", "Text_ReadValue", "Text_ReadEntries", "Text_LoadFile", "Text_LoadListOrStop", "Text_Find", "Text_Exists", "Text_ApplyMark", "Input_AddKey", "Input_AddWord", "Input_ConstructWord", "Input_DeleteWord")
def files(b, pokes, mine, give, rng, exact):
    m = b.m; t = b.texts
    for k in [k for k in pokes if t.content <= k[0] < t.names[-1] + 0x20]: del pokes[k]
    def put(at, data): pokes[at, len(data)] = int.from_bytes(data, "little")
    text = "".join(entry(rng) for _ in range(rng.randrange(4))) + rng.choice(("", "", "\r\n", "[open", "left over")); text = rng.choice((text, text, text, "", " \t\r\n", "before " + text)); data = text.encode()
    pokes[t.kind, 4] = rng.randrange(2); pokes[t.lack, 4] = rng.choice((0, 0, 0, 1, 2)); pokes[t.length, 4] = len(data); put(t.content, data + b"\0" * 8); pokes[t.place, 4] = 0; pokes[t.number, 4] = rng.randrange(100); pokes[t.found, 4] = rng.randrange(3); pokes[t.at, 4] = t.content
    for v in VIEWS: ready = rng.random() < .7; pokes[v, 4] = 0x7100 if ready else 0; pokes[v + 4, 4] = rng.choice((t.view, t.other)) if ready else 0
    put(t.words, rng.choice((b"strings.txt", b"a longer name of a file.txt", b"SHORT", b"NORMAL", b"KEYWORD", b"FLAVORx", b"unknown")) + b"\0"); give("at", t.at); give("file", t.file); give("room", t.copy); give("letters", t.content)
    ours = {"Text_ReadName": ("name", t.typed), "Text_ReadValue": ("text", t.typed), "Text_Find": ("result", t.typed)}; texts = {"Text_Find": "name", "Text_Exists": "name", "Input_AddWord": "word", "Input_ConstructWord": "word"}
    for word in ("name", "word"): give(word, t.words)
    if b.testing in texts: give(texts[b.testing], rng.choice(t.names))
    if b.testing in ours: give(*ours[b.testing])
    give("now", t.marks); give("typed", t.typed); give("letter", rng.choice(b"aZ mQ0;")); give("keys", t.typed); give("count", rng.randrange(60)); give("from", rng.choice((0, 2)))
    for at in (t.typed, t.typed + 0x1C): word = rng.choice((b"", b"ABC", b"0123456789ABCDE")); put(at + 4, word + b"\0"); pokes[at + 0x14, 4] = len(word); pokes[at + 0x18, 4] = 15
    for at in (t.typed, t.typed + 0x1C):
        if b.testing == "Input_DeleteWord" and rng.random() < .4: pokes[at + 4, 4] = t.copy; pokes[at + 0x18, 4] = rng.choice((16, 31))
    pokes[0x723ACC, 4] = t.table_of_marks; pokes[0x7254D0, 4] = rng.randrange(4)
    for i, mark in enumerate(t.mark_names):
        colour = rng.choice(((0, 0, 0, 0), (0, 0, 0, 255), (1, 0, 0, 0), (0, 2, 0, 0), (0, 0, 3, 0), (10, 20, 30, 40)))
        for k, v in enumerate((mark, rng.choice((0, 0x1234)), *colour, rng.randrange(20), rng.randrange(8))): pokes[t.table_of_marks + 0x20 * i + 4 * k, 4] = v
    if b.testing == "Text_LoadListOrStop" and rng.random() < .3: pokes[0x731CDC, 4] = 0
    elif rng.random() < .3: pokes[m.u32(0x731CDC) + 0x374, 4] = rng.choice((0, 0x5555))

ERRORS = [int(x, 16) for x in __import__("re").findall(r"\{(0x[0-9A-F]{8}), ", (__import__("pathlib").Path(__file__).parent.parent / "src/pvzre/framework/misc/error_names.cpp").read_text())]
@hint("DirectX_GetErrorName")
def errors(b, pokes, mine, give, rng, exact):
    t = b.texts; give("name", t.typed); give("answer", rng.choice((0x88760208, 0x80004002, rng.choice(ERRORS), rng.choice(ERRORS), rng.choice(ERRORS) + rng.choice((0, 0, 0, 0, 1, -1)), rng.choice((0x88760000, 0x88780000)) + rng.randrange(0x900), rng.choice(list(exact) or [0]), rng.getrandbits(32))) & 0xFFFFFFFF)

@hint("SharedCache_Construct", "SharedCache_FreeAtExit", "SharedCache_IsConnected", "SharedCache_Disconnect", "SharedCache_OpenRead", "SharedCache_CloseRead", "SharedCache_OpenWrite", "SharedCache_CloseWrite", "SharedCache_SendRequest", "SharedCache_Announce", "SharedCache_WriteBytes", "SharedCache_ReadBytes", "SharedCache_WriteString", "SharedCache_ReadString")
def cache(b, pokes, mine, give, rng, exact):
    t = b.texts; entries = [t.memory + 0x304 + 0x40 * i for i in range(3)]; head, *nodes = t.entry_nodes
    for k in [k for k in pokes if t.content <= k[0] < t.names[-1] + 0x20]: del pokes[k]
    def words(at, *values): [pokes.__setitem__((at + 4 * i, 4), v) for i, v in enumerate(values)]
    count = rng.choice((0, 1, 3)); some = nodes[:count]; pokes[t.number, 4] = rng.choice((0, 5, 0xFFFFFFFF)); pokes[t.lack, 4] = rng.randrange(2)
    pokes[t.cache + 0x1C, 4] = 0x3333; pokes[t.cache + 0x28, 4] = rng.choice((0, 0xC123, 0xC123, 0xC123)); pokes[t.cache + 0x2C + 0x18, 4] = head; pokes[t.cache + 0x2C + 0x1C, 4] = count; pokes[t.cache + 0x2C, 4] = t.pointer; pokes[t.pointer, 4] = t.cache + 0x2C
    root = some[count // 2] if some else head; words(head, some[0] if some else head, root, some[-1] if some else head, 0, 0, 0x101)
    for i, n in enumerate(some): words(n, some[0] if n is root and count == 3 else head, head if n is root else root, some[2] if n is root and count == 3 else head, entries[i], 0x7000 + i, 1)
    give("cache", t.cache); give("name", rng.choice(t.names)); give("kind", rng.choice(t.names)); give("words", rng.choice(t.names)); give("size", rng.randrange(0x100)); give("entry", rng.choice(entries)); give("length", rng.randrange(0x40)); give("from", t.content); give("to", t.copy)
    pokes[t.at, 4] = t.memory; give("at", t.at)
    if b.testing == "SharedCache_ReadString": pokes[t.memory, 4] = rng.choice((0, 5, 15, 16, 40)); give("text", t.typed); pokes[t.typed + 0x14, 4] = 0; pokes[t.typed + 0x18, 4] = 15
    if b.testing == "SharedCache_WriteString": give("text", rng.choice(t.names))
    if b.testing == "SharedCache_OpenRead": give("entry", t.view + 0 if False else t.found); give("size", t.kind)

@hint("GameApp_UpdatePointer", "GameApp_OpenBrowser", "GameApp_ShowOpeningBrowser", "App_LoadGroupWithProgress")
def window(b, pokes, mine, give, rng, exact):
    t = b.texts; app = b.m.app; pokes.clear(); pokes[app, 4] = t.app_table; pokes[app + 0x734, 4] = t.resources; pokes[0x731CDC, 4] = app; give("app", app); give("page", rng.choice(t.names)); group = rng.choice(t.names[:2]); give("group", b.m.u32(group + 4) if b.m.u32(group + 0x18) > 15 else group + 4); pokes[t.place, 4] = rng.randrange(4); give("step", rng.randrange(100)); give("ends", rng.randrange(2))
    pokes.update({(app + 0x364, 1): rng.random() < .1, (app + 0x53C, 1): rng.random() < .9, (app + 0x41C, 4): rng.choice((0, 0, 0, 0x4444)), (app + 0x510, 4): rng.randrange(15), (app + 0x518, 4): 0x1001, (app + 0x51C, 4): 0x1002})
    pokes.update({(app + 0x365, 1): rng.random() < .1, (app + 0x954, 1): rng.random() < .1, (app + 0x56D, 1): rng.random() < .1, (t.number, 4): rng.randrange(4), (t.lack, 4): rng.randrange(2), (t.found, 4): rng.randrange(2)})
