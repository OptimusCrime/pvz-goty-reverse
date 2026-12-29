#!/usr/bin/env python3
"""An emulated level: application, board, pools, effect system and real animations, for running original functions.

Built by the original's own constructors where they need no window; the rest is set as re/ describes.
Pictures and sounds are absent: drawing, sound and message functions are replaced by empty ones.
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
    def __init__(self, level=1, rounds=0, mode=0, scene=0, random=5489):
        super().__init__(); m = self
        m.replace(0x69FD92, lambda x: x.ret(x.alloc(max(x.arg(0), 1))))
        m.app, m.user, m.board = m.alloc(0xA18), m.alloc(0x6500), m.alloc(0x57D8)
        m.put(0x731C50, m.app); m.put(0x731CDC, m.app); m.put(m.app + 0x918, mode); m.put(m.app + 0x94C, m.user); m.put(m.app + 0x868, m.board); m.put(m.app + 0x91C, 3)
        m.put(m.user + 0x50, level); m.put(m.user + 0x58, rounds)
        m.effects = m.alloc(16); m.put(m.app + 0x940, m.effects); m.call(0x4499F0, eax=m.effects)
        m.sounds, m.particles, m.messages = [], [], []
        m.put(m.app + 0x884, m.alloc(0x4000)); m.put(0x731C90, m.alloc(0x4000)); m.write(m.app + 0x9E5, b"\1")  # 0x9e5: sound off
        m.reanims = m.alloc(0x90 * 16); m.put(0x731C78, m.reanims); m.put(0x731C74, 0x90); m.put(0x731C7C, 0x90); m.put(0x731C80, 0x728A08); m.loaded = set()
        m.replace(0x47B660, lambda x: (x.load(x.arg(0)), x.ret()))
        m.replace(0x5237C0, lambda x: (x.sounds.append(x.eax), x.ret(0, 4)))
        m.put(m.app, 0x6F19E0); m.replace(0x45BB90, lambda x: (x.sounds.append(hex(x.arg(0))), x.ret(0, 4)))  # play a sample
        m.lost = 0; m.replace(0x4168F0, lambda x: (setattr(x, 'lost', x.lost + 1), x.ret(0, 8)))  # a zombie got through: ends the level
        seed(m, random); b = m.board
        m.put(b, 0x6ECC60); m.put(b + 0xA4, m.app); m.put(b + 0x5564, scene); m.put(b + 0x5568, level)
        for head, size, room, first in ((0xA8, 0x168, 1024, 1), (0xC4, 0x14C, 1024, 2), (0xE0, 0x94, 1024, 3), (0xFC, 0xD8, 1024, 4), (0x118, 0x48, 32, 5), (0x134, 0xEC, 128, 6)):
            m.put(b + head, m.alloc(size * room), 0, room, 0, 0, first)
        for at, size in ((0x150, 0x4C), (0x154, 0x2C), (0x158, 0x400), (0x15C, 0x350), (0x16C, 0x100), (0x170, 0x100), (0x174, 0x4C), (0x178, 0x100)):
            p = m.alloc(size); m.put(b + at, p); m.put(p, m.app, b)
        m.call(0x40DF70, edi=b, edx=level); m.call(0x40C7D0, edi=b)  # allowed zombies and the waves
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
    def step(m, n=1):
        """One update of a level as Board_Update does it: the level, then the effect system."""
        for _ in range(n): m.call(0x418D70, ecx=m.board); m.call(0x449F40, edi=m.effects)
