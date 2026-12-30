#!/usr/bin/env python3
"""For tools/emutest.py: players' files and saved levels. outfit(bench) gives the desk a disk, a cloud, buffers and a list of players, all made up;
the hints below set the states. What is written is noted with its length and checksum, so files must come out byte for byte the same.
A thrown error is caught where the tables of the function that catches it say, the original's or ours; the end of the program ends the case.
"""
import struct, zlib
from emuhints import hint, SETTER
from emulate import STOP, STACK, STACK_SIZE, IMPORTS
from brief import IMG, offset
PREFIXES = ("game/save_",)  # files of ours that need all this
FEW = {"SyncPicture_NumberOf": 100, "SavedLevel_Sync": 60, "SavedLevel_Load": 60, "SavedLevel_Save": 60, "SavedLevel_Upload": 60, "PlayerList_Load": 150, "Player_DeleteFiles": 150, "Player_SaveToCloud": 60, "GameApp_ReadRegistry": 120, "App_KeepCloudUsers": 60, "Player_MakeReadyPlayers": 150}  # cases of functions that go through a whole level, all pictures or all players
LONG = tuple(FEW)
AREA = ((0x445EF0, 0x447F20), (0x46E8B0, 0x474710), (0x48E100, 0x4912D0), (0x498440, 0x498920))
END = STACK + STACK_SIZE - 0x1000 + 4  # where a function without arguments leaves the stack
digest = lambda data: f"{len(data)} bytes {zlib.crc32(data):08x} {data[:12].hex()}"

CHECK = 0x6A05B2  # the library's answer to wrong use of a list; the program ends there
def checks(lines):
    """Ways into the library's checks of its own places in maps, and what lies only behind them: {way: reason}."""
    at = {y.address: i for i, y in enumerate(lines)}; is_check = lambda y: y.mnemonic in ("call", "jmp") and y.op_str == hex(CHECK); jump = lambda y: y.mnemonic.startswith("j"); out = {}
    def leads(a):
        """Does this way go straight into the check?"""
        i = at.get(a)
        while i is not None and i < len(lines) and not is_check(lines[i]):
            if lines[i].mnemonic in ("call", "ret") or jump(lines[i]): return False
            i += 1
        return i is not None and i < len(lines)
    if not any(map(is_check, lines)): return out
    ways = {y.address: (int(y.op_str, 16), y.address + y.size) for y in lines if jump(y) and y.mnemonic != "jmp" and y.op_str.startswith("0x")}
    seen, todo = set(), [lines[0].address]
    while todo:  # everything that is reached without going through a check
        a = todo.pop()
        while a in at and a not in seen:
            seen.add(a); y = lines[at[a]]
            if is_check(y) or y.mnemonic == "ret": break
            if y.mnemonic == "jmp":
                if not y.op_str.startswith("0x"): break
                a = int(y.op_str, 16); continue
            if a in ways: todo += [t for t in ways[a] if not leads(t)]; break
            a += y.size
    for a, targets in ways.items():
        for t in targets:
            if leads(t): out[f"{a:#x}->{t:#x}"] = "the library's check of a place in its own map (one of another map, or behind the end); it ends in the stop of the program"
            elif a not in seen: out[f"{a:#x}->{t:#x}"] = "only behind the library's check, which ends in the stop of the program"
    return out

def outfit(b):
    b.null = False
    m, d = b.m, b.desk; d.written = {}; d.save_cells = cells = {}
    note = lambda *w: b.outside.append(" ".join(map(str, w)))
    for at in [a for a in m.stand_ins if any(low <= a < high for low, high in AREA)]: m.write(at, IMG[offset(at):offset(at) + 5]); m.stand_ins[-at] = m.stand_ins.pop(at)  # what is under test here is the original's own again
    m.u.ctl_flush_tb()
    def cell(name, value=0): cells[name] = a = m.alloc(4); m.put(a, value); return a
    def text(at): n = m.u32(at + 0x14); return m.read(m.u32(at + 4) if m.u32(at + 0x18) >= 16 else at + 4, min(n, 400))
    def make(at, t): room = 15 if len(t) < 16 else len(t) | 15; a = at + 4 if room == 15 else m.alloc(room + 1); room > 15 and m.put(at + 4, a); m.write(a, t + b"\0"); m.put(at + 0x14, len(t), room)
    d.make_text = make
    # a buffer: whole bytes only, as the game uses it
    def store(x, data):
        f = x.ecx; bits = x.u32(f + 0x1C); old = d.written.get(f, b"") if bits else b""; d.written[f] = old + data; note("puts into the buffer", digest(data)); x.put(f + 0x1C, bits + 8 * len(data))
    def fetch(x, n):
        f = x.ecx; bits = x.u32(f + 0x20); x.put(f + 0x20, bits + 8 * n); return x.read(x.u32(f + 0x10) + bits // 8, n)
    def length(x): return (x.u32(x.ecx + 0x1C) + 7) // 8
    def written(x, f): return d.written.get(f, b"") if x.u32(f + 0x1C) else b""
    def data(x):
        if x.u32(x.ecx + 0x10): return x.ret(x.u32(x.ecx + 0x10))
        w = written(x, x.ecx); a = x.alloc(len(w) + 1); x.write(a, w); x.ret(a)
    quiet = {0x63C700: lambda x: (store(x, x.read(x.arg(0), 0) + struct.pack("<I", x.arg(0))), x.ret(None, 4)), 0x63C840: lambda x: (store(x, x.read(x.arg(0), x.arg(1))), setattr(b, "null", b.null or x.arg(0) < 0x1000 and x.arg(1) > 0), x.ret(None, 8)),
             0x63CC10: lambda x: x.ret(struct.unpack("<I", fetch(x, 4))[0]), 0x63CDF0: lambda x: (x.write(x.arg(0), fetch(x, x.arg(1))), x.ret(None, 8)), 0x63CE80: lambda x: x.ret(length(x)), 0x63CE30: data}
    # the disk
    d.disk = m.alloc(0x60000); size = cell("size"); there = cell("there", 1); good = cell("written", 1); wrong = cell("wrong", 0xFFFFFFFF); tall = cell("longer"); level = cell("level")  # is it the level that is read?
    d.last = b""
    def read_file(x):
        note("reads", text(x.arg(0)), x.arg(2))
        if x.u32(there): f = x.arg(1); n = x.u32(size); at = d.level_at if x.u32(level) else d.disk; x.put(f + 0x10, at, at + n, at + n); x.put(f + 0x1C, 8 * n, 0)
        x.ret(x.u32(there), 12)
    def write_bytes(x): d.last = x.read(x.arg(1), x.arg(2)); note("writes", text(x.arg(0)), digest(d.last)); x.ret(1, 12)
    def back(x):
        w = bytearray(d.last[:x.arg(2)]); i = x.u32(wrong)
        if i < len(w): w[i] ^= 1
        note("read back", x.arg(1), x.arg(2)); x.write(x.arg(0), bytes(w)); x.ret(len(w))
    def cloud(x): note("to the cloud", text(x.arg(0)), digest(x.read(x.arg(2), x.u32(x.arg(1))))); x.ret(0, 12)
    acts = {0x5D3760: read_file, 0x5D3730: lambda x: (note("writes", text(x.arg(0)), digest(written(x, x.arg(1)))), x.ret(x.u32(good), 8)), 0x5D3390: write_bytes,
            0x498440: cloud, 0x498620: lambda x: (note("from the cloud", text(x.edi)), x.ret(0, 4)), 0x458A40: lambda x: (note("asks for the cloud"), x.ret(0)),
            0x458C00: lambda x: (note("which to keep"), x.write(m.app + 0xA14, bytes([x.u32(cells["keeps"])])), x.ret(0, 4)), 0x470B40: lambda x: (note("achievements"), x.ret(0, 4)),
            0x606B90: lambda x: (note("folder", text(x.arg(0))), x.ret(1)), 0x606B20: lambda x: (note("is there", text(x.arg(0))), x.ret(x.u32(cells["exists"]))), 0x5D3FC0: lambda x: (note("erases", text(x.arg(0))), x.ret(1, 4)),
            0x6A0FA1: lambda x: (note("opens"), x.ret(x.u32(cells["opens"]))), 0x6A102F: lambda x: (note("closes"), x.ret(0)), 0x6A1671: lambda x: (note("seeks", x.arg(1), x.arg(2)), x.ret(0)),
            0x6A1893: lambda x: x.ret(len(d.last) + x.u32(tall)), 0x6A134B: back, 0x6A14CA: lambda x: (note("puts", digest(x.read(x.arg(0), x.arg(1) * x.arg(2)))), x.ret(x.arg(2))),
            0x523630: lambda x: (note("error", x.arg(0), x.arg(1)), x.ret(0)), 0x6A2083: lambda x: (note("at the end", hex(x.arg(0))), x.ret(0))}
    for name, value in (("keeps", 0), ("exists", 1), ("opens", 0x1234), ("storage", 0), ("files", 3), ("window", 0x77), ("cloud has", 1)): cell(name, value)
    steam = m.alloc(16); table = m.alloc(0x40); m.put(steam, table); m.put(cells["storage"], 0); d.steam = steam; code = [m.alloc(16) for _ in range(4)]
    m.put(table + 0xC, code[0]); m.put(table + 0x10, code[1]); m.put(table + 0x18, code[2])
    acts |= {code[0]: lambda x: (note("in the cloud?"), x.ret(x.u32(cells["cloud has"]), 4)), code[1]: lambda x: (note("files?"), x.ret(x.u32(cells["files"]))), code[2]: lambda x: (note("room?"), x.put(x.arg(0), 1000), x.put(x.arg(1), 900), x.ret(1, 8))}
    slot = lambda name: next(a for a, n in IMPORTS.items() if n == name)
    for name, act in (("SteamRemoteStorage", lambda x: (note("storage"), x.ret(x.u32(cells["storage"])))), ("MessageBoxA", lambda x: (note("message", *(hex(x.arg(i)) for i in range(4))), x.ret(1, 16))), ("GetActiveWindow", lambda x: (note("active window"), x.ret(0x99)))):
        at = m.alloc(16); m.put(slot(name), at); acts[at] = act
    first = m.read(0, 4)
    def end(x): x.write(0, first); [x.set(**{r: 0}) for r in ("eax", "ebx", "ecx", "edx", "esi", "edi", "ebp")]; x.set(esp=END, eip=STOP)
    acts[0x6A1EC4] = lambda x: (note("the end", x.arg(0)), end(x))
    # a thrown error: fs:[0] leads from frame to frame, each names its tables (states, tries, who catches)
    after = m.alloc(16); m.replace(after, lambda x: (x.put(x.ebp - 4, d.state), x.set(esp=x.u32(x.ebp - 0x10), eip=x.eax))); b.silent.add(m.stand_ins[after]); d.state = 0
    def thrown(x):
        note("throws"); at = x.u32(0)
        while at not in (0, 0xFFFFFFFF):
            handler, state, ebp = x.u32(at + 4), x.i32(at + 8), at + 0xC; thunk = x.read(handler, 64); i = thunk.find(b"\xb8")
            while i >= 0 and thunk[i + 5] != 0xE9: i = thunk.find(b"\xb8", i + 1)
            info = struct.unpack_from("<I", thunk, i + 1)[0] if i >= 0 else 0
            if info and x.u32(info) >> 4 == 0x1993052:
                tries = x.u32(info + 12); table = x.u32(info + 16)
                for low, high, top, count, catches in (struct.unpack("<5i", x.read(table + 20 * n, 20)) for n in range(tries)):
                    if low <= state <= high:
                        x.put(0, at); setattr(d, "state", low - 1 if low else 0xFFFFFFFF); x.set(ebp=ebp, esp=x.u32(ebp - 0x10) - 0x40); x.put(x.esp, after); x.set(eip=x.u32(catches + 12)); return
            at = x.u32(at)
        note("not caught"); end(x)
    acts[0x6A7576] = thrown
    for at, act in quiet.items(): m.replace(at, act); b.silent.add(m.stand_ins[at])
    for at, act in acts.items(): m.replace(at, act)
    for at in (0x6A134B, 0x470120): b.silent.discard(m.stand_ins.get(at))
    # pictures: each one another, and the map from picture to number made once
    for i in range(0x36F):
        at = m.u32(0x725990 + 4 * i)
        if m.u32(at) == 0: m.put(at, at)
    m.write(0x731C84, b"\1"); m.call(0x48E100, 0, limit=60_000_000)
    # files: one written by the original itself, of this level
    d.files = [m.alloc(0x40) for _ in range(2)]; d.name = m.alloc(0x1C); make(d.name, b"level"); d.short = m.alloc(0x1C); make(d.short, b""); kept = b.silent
    grab = []; act = m.actions[m.stand_ins[0x5D3730]]; m.replace(0x5D3730, lambda x: (grab.append(written(x, x.arg(1))), x.ret(1, 8)))
    m.write(m.app + 0xA14, b"\1"); m.call(0x4906F0, m.board, d.name, limit=60_000_000); d.level_file = grab[0]; m.replace(0x5D3730, act); d.level_at = m.alloc(len(d.level_file) + 0x100); m.write(d.level_at, d.level_file)
    m.write(m.app + 0xA14, b"\0"); b.outside.clear()
    b.places |= {"SavedFile*": d.files, "EffectList*": [b.places["Particles*"][0] + 0xC]}
    # a reader, a writer, and what holds one of them
    d.memory = m.alloc(0x40000); d.reader = m.alloc(0x20); d.writer = m.alloc(0x20); d.sync = m.alloc(0x80); m.put(d.reader, 0x6EE4F4); m.put(d.writer, 0x6EE538); m.put(d.sync, 0x6EE530)
    b.places |= {"DataReader*": [d.reader], "DataWriter*": [d.writer], "PlayerFile*": [d.sync]}
    others = [m.alloc(0x6500) for _ in range(2)]; d.others = others
    for i, p in enumerate(others): m.write(p, bytes((7 * k + i) & 255 for k in range(0x6488))); make(p, (b"Other", b"One with a long name")[i])
    b.places["Player*"] = [m.user, *others]; m.put(m.user + 0x20, 4)
    # the list of players
    d.players = m.alloc(0x2C); real = {a: m.read(a, 5) for a in (0x470430,) if a in m.stand_ins}; m.call(0x471BF0, d.players)
    for n in (b"Dora", b"anna", b"Carl", b"bob", b"Eve with a long name", b"Fred"): make(d.name, n); m.call(0x473040, d.name, edi=d.players, limit=20_000_000)
    make(d.name, b"level"); m.put(m.app + 0x948, d.players); b.places["PlayerList*"] = [d.players]
    d.player_names = [m.alloc(0x1C) for _ in range(7)]
    for a, n in zip(d.player_names, (b"anna", b"ANNA", b"dora", b"Zed", b"", b"Eve with a long name", b"A new one with a long name")): make(a, n)
    b.outside.clear()

def reading(b, pokes, rng, f, data, damage=.4):
    """A buffer to be read, holding these bytes; sometimes cut short."""
    d = b.desk; at = d.disk if len(data) < 0x4000 else d.level_at
    if at == d.disk:
        for i in range(0, len(data), 4): w = data[i:i + 4]; pokes[at + i, len(w)] = int.from_bytes(w, "little")
    n = len(data) if rng.random() > damage else rng.randrange(len(data) + 1); pokes.update({(f + 0x10, 4): at, (f + 0x14, 4): at + n, (f + 0x18, 4): at + n, (f + 0x1C, 4): 8 * n, (f + 0x20, 4): 0, (f + 0x28, 1): 0, (f + 0x29, 1): 1})
def writing(b, pokes, f): pokes.update({(f + 0x1C, 4): 0, (f + 0x20, 4): 0, (f + 0x28, 1): 0, (f + 0x29, 1): 0})
word = lambda *v: struct.pack(f"<{len(v)}I", *(x & 0xFFFFFFFF for x in v))
def one_buffer(b, pokes, rng, give, data, damage=.3):
    f = b.desk.files[0]; give("file", f)
    if rng.random() < .3: writing(b, pokes, f)
    else: reading(b, pokes, rng, f, data, damage); pokes[f + 0x28, 1] = int(rng.random() < .1)

@hint("SyncBytes")
def some_bytes(b, pokes, mine, give, rng, exact):
    n = rng.choice((0, 4, 12, 40)); give("count", n); give("bytes", b.scratch + 0x40); one_buffer(b, pokes, rng, give, word(n + rng.choice((0, 0, 0, 1))) + bytes(range(n)))
@hint("SyncAnimationKind", "SyncParticleType", "SyncTrailType", "SyncPicture")
def one_kind(b, pokes, mine, give, rng, exact):
    m = b.m; name = "picture" if any(x == 0x36F for x in exact) else "data"; at = b.scratch + 0x40; give(name, at); one_buffer(b, pokes, rng, give, word(rng.choice((-1, 0, 1, 5, 0x36F, 0x90, 0x6A, 0x69, 0x8F, 1000, -2))))
    if name == "picture" and not pokes[b.desk.files[0] + 0x29, 1] == 0: pokes[b.desk.disk, 4] = rng.choice((0, 5, 0x36E, 0x36F))
    n = rng.randrange(6); pokes[at, 4] = rng.choice((0, m.u32(0x731C78) + 16 * n, m.u32(0x731C9C) + 8 * n, m.u32(0x731CB4), m.u32(m.u32(0x725990 + 4 * n)), 12345))
@hint("SyncIdList")
def id_list(b, pokes, mine, give, rng, exact):
    d = b.desk; m = b.m; l = b.scratch + 0x40; links = m.u32(m.u32(m.app + 0x940)) + 0x54; give("list", l); give("links", links); n = rng.randrange(4); a = b.scratch + 0x80
    one_buffer(b, pokes, rng, give, word(n) + b"".join(word(4, 0x10000 + i) for i in range(n)), .4); pokes.update({(l, 4): a if n else 0, (l + 4, 4): 0, (l + 8, 4): n, (l + 12, 4): links}); [pokes.update({(a + 12 * i, 4): 0x20000 + i, (a + 12 * i + 4, 4): a + 12 * i + 12 if i + 1 < n else 0}) for i in range(n)]
def system_of(b, pokes, rng):
    """A particle system of a made-up kind with two emitters and some particles."""
    m = b.m; pools = m.u32(m.u32(m.app + 0x940)); s = b.places["Particles*"][0]; at = b.scratch; kinds = m.u32(0x731C9C); emitters = m.u32(pools + 0x1C); n = rng.randrange(3)
    pokes.update({(kinds + 8 * 24 + 4, 4): 2, (kinds + 8 * 24, 4): b.desk.disk + 0x10000, (kinds + 4, 4): 2, (kinds, 4): b.desk.disk + 0x10000, (s + 4, 4): kinds + 8 * 24, (s + 8, 4): pools, (s + 0xC, 4): at + 0x20 if n else 0, (s + 0x14, 4): n, (s + 0x18, 4): pools + 0x68})
    for i in range(2): e = emitters + 0xB0 * i; pokes.update({(at + 0x20 + 12 * i, 4): 0x50000 | i, (at + 0x24 + 12 * i, 4): at + 0x2C if i + 1 < n else 0, (e, 4): b.desk.disk + 0x10000 + 0x164 * i, (e + 4, 4): s, (e + 8, 4): at + 0x60 if i else 0, (e + 0x10, 4): i, (e + 0x54, 4): rng.choice((0, m.u32(m.u32(0x725990 + 4 * 7)))), (at + 0x60, 4): 0x60003, (at + 0x64, 4): 0})
    return s, emitters, pools
def emitter_file(rng): n = rng.randrange(3); return word(rng.randrange(2), rng.choice((0x36F, 3)), n) + b"".join(word(4, 0x60000 + i) for i in range(n))
@hint("SyncEmitter")
def emitter(b, pokes, mine, give, rng, exact): s, e, _ = system_of(b, pokes, rng); give("emitter", e + 0xB0 * rng.randrange(2)); give("system", s); one_buffer(b, pokes, rng, give, emitter_file(rng))
@hint("SyncParticleSystem")
def particles(b, pokes, mine, give, rng, exact): s, _, _ = system_of(b, pokes, rng); give("system", s); n = rng.randrange(3); one_buffer(b, pokes, rng, give, word(24, n) + b"".join(word(4, 0x50000 + i) for i in range(n)) + emitter_file(rng) + emitter_file(rng))
@hint("SyncAnimation")
def animation(b, pokes, mine, give, rng, exact):
    m = b.m; a = rng.choice(b.places["Animation*"]); give("animation", a); data = m.u32(a + 0xC); kind = (data - m.u32(0x731C78)) // 16; n = m.u32(data + 4); size = 0x60 * n
    one_buffer(b, pokes, rng, give, word(kind, size) + m.read(m.u32(a + 0x58), size) + word(*(rng.choice((0x36F, 0x36F, 9)) for _ in range(n))), .3)
    if rng.random() < .1: pokes[data + 4, 4] = 0
    if rng.random() < .3: pokes[m.call(0x521950, edi=size), 4] = 0  # its pool of tracks is full
@hint("SyncZombiePool", "SyncPlantPool", "SyncProjectilePool", "SyncCoinPool", "SyncLawnMowerPool", "SavedLevel_SyncSystems", "SavedLevel_SyncEmitters", "SavedLevel_SyncPool_a0", "SyncPool_ec", "SavedLevel_SyncAttachments")
def pool(b, pokes, mine, give, rng, exact):
    sizes = {0x490950: 0x168}; m = b.m; effects = m.u32(m.app + 0x940); size, at = rng.choice(((0, m.board + 0xA8),)); which = rng.choice((0xA8, 0xC4, 0xE0, 0xFC, 0x118, 0x134)); give("pool", m.board + which); one_buffer(b, pokes, rng, give, word(7, rng.randrange(3), 2) + word(0x2C) + bytes(range(256)) * 4, .5)
    if rng.random() < .3: f = b.desk.files[0]; n = rng.choice((0, 3, 4, 7, 8, 11, 12, 15, 16)); pokes[f + 0x1C, 4] = 8 * n
def level_file(b, pokes, rng, f=None):
    """The level saved by the original, whole or damaged in one place."""
    d = b.desk; data = d.level_file; n = len(data); r = rng.random()
    if r < .25: n = rng.choice((rng.randrange(n), n - 4, n - 1, 0, 10, 16))
    elif r < .5: at = rng.choice((4, 8, 12, 0, 16, n - 4, 20 + 0x565C + 12)); pokes[d.level_at + at, 4] = rng.choice((0, 1, 99))
    return n
@hint("SavedLevel_Sync")
def whole_level(b, pokes, mine, give, rng, exact):
    d = b.desk; f = d.files[0]; give("file", f); n = level_file(b, pokes, rng)
    if rng.random() < .4: writing(b, pokes, f)
    else: pokes.update({(f + 0x10, 4): d.level_at, (f + 0x14, 4): d.level_at + n, (f + 0x18, 4): d.level_at + n, (f + 0x1C, 4): 8 * n, (f + 0x20, 4): 128, (f + 0x28, 1): 0, (f + 0x29, 1): 1})
    lists(b, pokes, rng)
def lists(b, pokes, rng):
    m = b.m; e = m.u32(m.app + 0x940); s = m.u32(e)
    for head, size, at in ((s, 0x2C, 0x28), (m.u32(e + 8), 0xA0, 0x9C), (m.u32(e + 4), 0xEC, 0xE8)):  # some or all of them gone
        n = m.u32(head + 4); gone = rng.choice((0, 0, 1, 2, n))
        for i in range(n):
            if n - i <= gone or gone and rng.random() < .2: pokes[m.u32(head) + size * i + at, 4] = i
    for head in (s, m.u32(e + 4), m.board + 0xC4, m.board + 0xE0, m.board + 0xFC, m.board + 0x118, m.board + 0x134):
        if rng.random() < .15: pokes[head + 4, 4] = 0
@hint("SavedLevel_FixPointers")
def fixing(b, pokes, mine, give, rng, exact): lists(b, pokes, rng); m = b.m; pokes.update({(m.board + 0xAC, 4): 0} if rng.random() < .15 else {})
def cloudy(b, pokes, rng):
    c = b.desk.save_cells; m = b.m; pokes[c["storage"], 4] = rng.choice((0, b.desk.steam, b.desk.steam)); pokes[c["files"], 4] = rng.choice((0, 3, 3)); pokes[m.app + 0xA14, 1] = rng.choice((0, 0, 1)); pokes[c["exists"], 4] = rng.randrange(2); pokes[c["cloud has"], 4] = rng.randrange(2); pokes[c["keeps"], 4] = rng.randrange(2)
@hint("SavedLevel_Load", "SavedLevel_Save", "SavedLevel_Upload")
def through_disk(b, pokes, mine, give, rng, exact):
    d = b.desk; m = b.m; c = d.save_cells; give("name", d.name); give("inCloud", d.name); cloudy(b, pokes, rng); pokes[c["there"], 4] = int(rng.random() < .9); pokes[c["written"], 4] = rng.randrange(2); n = level_file(b, pokes, rng)
    pokes[c["level"], 4] = 1; pokes[m.user + 0x20, 4] = rng.choice((4, 123456789)); pokes[c["size"], 4] = n; pokes[0x731C50, 4] = m.app; pokes[0x731CDC, 4] = m.app
    pokes[m.app + 0x918, 4] = rng.choice((0, 0, 1)); pokes[m.user + 0x50, 4] = rng.choice((m.u32(m.board + 0x5568),) * 3 + (3,)); pokes[m.app + 0x94C, 4] = m.user
@hint("SyncPicture_NumberOf")
def numbers(b, pokes, mine, give, rng, exact):
    m = b.m; give("picture", rng.choice((m.u32(m.u32(0x725990 + 4 * rng.randrange(0x36F))), 12345, 0)))
    pokes[0x731C84, 1] = 0; many = rng.random()  # made anew: 879 pictures, about a second in the emulator
    if many < .1: pokes[0x731C84, 1] = 1
    if many < .03: pokes[0x7E4F58, 1] = 0; pokes[0x731C84, 1] = 1
@hint("SyncPictureMap_LowerBound")
def bound(b, pokes, mine, give, rng, exact): m = b.m; at = b.scratch + 0x40; give("picture", at); pokes[at, 4] = rng.choice((m.u32(m.u32(0x725990 + 4 * rng.randrange(0x36F))) + rng.choice((0, 1)), 0, 0x7FFFFFFF)); pokes.update({(m.u32(0x7E3F0C) + 4, 4): m.u32(0x7E3F0C)} if rng.random() < .1 else {})
@hint("SyncPictureTree_RotateLeft", "SyncPictureTree_RotateRight")
def turn(b, pokes, mine, give, rng, exact):
    m = b.m; head = m.u32(0x7E3F0C); n = m.u32(head + 4); path = [n]
    while not m.read(n + 0x15, 1)[0]: n = m.u32(n + rng.choice((0, 8))); path.append(n)
    give("node", rng.choice(path[:-2] + path[:1]))
