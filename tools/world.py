#!/usr/bin/env python3
"""An emulated level: application, board, pools, effect system and real animations, for running original functions.

The board is built by the original's own constructor and level start. The application object is only filled in where they read it.
Pictures, fonts, buttons and sounds are absent: the functions that load or play them are replaced by empty ones.
"""
import struct
import emulate
from emulate import Machine
from pak import entries
from reanim import MISSING, decode
from survey import u32, IMG, offset
from check_waves import seed
FILES = {n.lower(): b for n, b, _ in entries() if n.lower().startswith("compiled\\reanim\\")}
CACHE = {}
def c_text(p): o = offset(p); return IMG[o:IMG.index(b"\0", o)].decode("latin1")
def animation(kind):
    if kind not in CACHE:
        name = c_text(u32(0x728A08 + 12 * kind + 4)).lower().replace("/", "\\"); CACHE[kind] = decode(FILES[f"compiled\\{name}.compiled"])
    return CACHE[kind]

class World(Machine):
    def __init__(self, level=1, rounds=0, mode=0, scene=None, random=5489):
        super().__init__(); m = self
        m.replace(0x69FD92, lambda x: x.ret(x.alloc(max(x.arg(0), 1))))
        m.app, m.user = m.alloc(0xA18), m.alloc(0x6500)
        m.put(0x731C50, m.app); m.put(0x731CDC, m.app); m.put(m.app + 0x918, mode); m.put(m.app + 0x94C, m.user); m.put(m.app + 0x91C, 3)
        m.put(m.user + 0x50, level); m.put(m.user + 0x58, rounds)
        m.effects = m.alloc(16); m.put(m.app + 0x940, m.effects); m.call(0x4499F0, eax=m.effects)
        m.sounds, m.particles, m.messages = [], [], []
        m.replace(0x607010, lambda x: (x.put(x.arg(0) + 0x14, 0, 15), x.write(x.arg(0) + 4, b"\0"), x.ret(x.arg(0))))  # formatted text: empty
        m.put(m.app + 0x884, m.alloc(0x4000)); m.put(0x731C90, m.alloc(0x4000)); m.write(m.app + 0x9E5, b"\1")  # 0x9e5: sound off
        m.reanims = m.alloc(0x90 * 16); m.put(0x731C78, m.reanims); m.put(0x731C74, 0x90); m.put(0x731C7C, 0x90); m.put(0x731C80, 0x728A08); m.loaded = set()
        m.replace(0x47B660, lambda x: (x.load(x.arg(0)), x.ret()))
        m.replace(0x5237C0, lambda x: (x.sounds.append(x.eax), x.ret(0, 4)))
        m.put(m.app, 0x6F19E0); m.replace(0x45BB90, lambda x: (x.sounds.append(hex(x.arg(0))), x.ret(0, 4)))  # play a sample
        m.lost = 0; m.replace(0x4168F0, lambda x: (setattr(x, 'lost', x.lost + 1), x.ret(0, 8)))  # a zombie got through: ends the level
        m.replace(0x5E0480, lambda x: x.ret(0, 4)); m.replace(0x44C830, lambda x: x.ret()); m.replace(0x5A1300, lambda x: x.ret(80)); m.replace(0x5A1320, lambda x: x.ret(80))  # mouse pointer, buttons, size of a picture's cell
        m.replace(0x461910, lambda x: x.ret())  # choice of music
        m.replace(0x45F410, lambda x: x.ret(0, 4))  # letters of a message, placed by the widths of a font
        seed(m, random); vt, stub = m.alloc(0x400), m.alloc(0x400)
        for i in range(64): m.put(vt + 4 * i, stub + 16 * i); m.replace(stub + 16 * i, lambda x, i=i: x.ret(0, {3: 16, 4: 4}.get(i, 0)))
        def empty(x): x.write(x.esi, bytes(0x140)); x.put(x.esi, vt); x.ret(x.esi, 4)
        m.replace(0x44C0E0, empty); m.replace(0x5BAEA0, lambda x: x.ret(x.ecx, 0x14)); m.replace(0x5215C0, lambda x: x.ret(1))  # buttons, fonts, loading pictures
        end = m.alloc(0x60); m.put(end, end, end, end); m.write(end + 0x44, b"\1\1"); m.write(end + 0x14, b"\0\1\0\0")
        for at, head in ((0x694, 0x18), (0x324, 0x18), (0x344, 0x14)): m.put(m.app + at, end); m.put(m.app + at + head, end)  # empty tables: texts, open dialogs
        m.put(m.app + 0x95C, m.alloc(0x60)); m.board = b = m.alloc(0x57D8); m.garden = m.alloc(0x100); m.put(m.garden, m.app, b); m.put(m.app + 0x93C, m.garden)
        m.call(0x40B060, b, ecx=m.app); parent = m.alloc(0x100); m.put(parent, vt); m.put(b + 0x20, parent)
        m.call(0x40E3F0, b)  # Board_StartLevel: scene, rows, graves, allowed zombies, waves, sun
        if scene is not None: m.put(b + 0x5564, scene)
    def load(m, kind):
        """What the loader does: missing values take the previous frame's, the first frame starts from fixed ones."""
        if kind in m.loaded: return
        m.loaded.add(kind); fps, tracks = animation(kind); empty = m.text(""); table = m.alloc(12 * len(tracks))
        for i, (name, frames) in enumerate(tracks):
            now = [0.0, 0.0, 0.0, 0.0, 1.0, 1.0, 0.0, 1.0]; blob = bytearray()
            for values, texts in frames:
                now = [p if v == MISSING else v for v, p in zip(values, now)]; blob += struct.pack("<8fIII", *now, 0, 0, empty)
            at = m.alloc(len(blob) + 4); m.write(at, bytes(blob)); m.put(table + 12 * i, m.text(name), at, len(frames))
        m.put(m.reanims + 16 * kind, table, len(tracks), float(fps), 1)  # 1: the picture atlas counts as built
    def records(m, head, size, gone, id_at=None):
        block, used = m.u32(m.board + head), m.u32(m.board + head + 4)
        return [a for a in (block + size * i for i in range(used)) if m.u32(a + (id_at or size - 4)) >> 16 and not m.read(a + gone, 1)[0]]
    def zombies(m): return m.records(0xA8, 0x168, 0xEC)
    def plants(m): return m.records(0xC4, 0x14C, 0x141)
    def projectiles(m): return m.records(0xE0, 0x94, 0x50)
    def coins(m): return m.records(0xFC, 0xD8, 0x38, 0xD0)
    def add_zombie(m, kind, row=0, wave=0): return m.call(0x411290, kind, row, eax=m.board, ebx=wave) & 0xFFFFFFFF
    def add_plant(m, column, row, kind, copies=-1): return m.call(0x4102A0, column, row, kind, copies, eax=m.board) & 0xFFFFFFFF
    def begin(m):
        """What the intro and the start of play add: the last enemy (0x42aa60) in level 50 and mode 35, mowers, preset plants and graves (0x43ec40), then the mode's own set-up (0x40f250)."""
        if m.u32(m.app + 0x918) == 35 or m.u32(m.app + 0x918) == 0 and m.u32(m.board + 0x5568) == 50: m.call(0x42AA60, eax=m.u32(m.board + 0x178))
        m.call(0x43EC40, esi=m.u32(m.board + 0x174)); m.call(0x40F250, eax=m.board, seconds=20)
    def step(m, n=1, watch=False):
        """n complete updates in the order of the program (0x4577a0): free finished records, Board_Update, free finished effects.
        The loop runs inside the emulator. With watch it ends early when the wave countdown does anything but go down by one or stand still. Returns the updates done."""
        if not hasattr(m, "loop"):
            m.loop = a = m.alloc(0x80); m.left, m.watch, m.before = a + 0x70, a + 0x74, a + 0x78; code = b""; p = lambda v: struct.pack("<I", v & 0xFFFFFFFF)
            go = lambda to: b"\xe8" + p(to - (a + len(code) + 5))
            code += b"\xa1" + p(m.board + 0x55B4) + b"\xa3" + p(m.before)
            code += b"\xbe" + p(m.board); code += go(0x41F690)
            code += b"\xb9" + p(m.board); code += go(0x419190)
            code += b"\x68" + p(m.effects); code += go(0x449D40)
            end = len(code) + 6 + 2 + 7 + 2 + 5 + 9 + 9
            code += b"\xff\x0d" + p(m.left); code += bytes((0x74, end - len(code) - 2))
            code += b"\x80\x3d" + p(m.watch) + b"\0"; code += bytes((0x74, 256 - len(code) - 2))
            code += b"\xa1" + p(m.before)
            for change in (b"\x48", b"\x40"): code += change + b"\x3b\x05" + p(m.board + 0x55B4); code += bytes((0x74, 256 - len(code) - 2))
            assert len(code) == end
            m.write(a, code + b"\xc3")
        m.put(m.left, n, int(watch)); m.call(m.loop, limit=n * 20_000_000, seconds=60 if n > 25 else 0)  # starting a time limit costs about 15 ms
        return n - m.i32(m.left)
