#!/usr/bin/env python3
"""Clicks with a packet or the shovel in hand, run in the emulator: what happens to hand, sun, packet and lawn.

  python tools/clicks.py
"""
from concurrent.futures import ProcessPoolExecutor

CLICK_PACKET, PUT_BACK, CLICK_LAWN, PICK_TOOL, CLICK_TOOL = 0x496C30, 0x410200, 0x413250, 0x415120, 0x414570
def spot(column, row): return 40 + 80 * column + 40, 80 + 100 * row + 50

class Game:
    def __init__(self, level=9, sun=300, **k):
        from world import World
        m = self.m = World(level=level, **k); self.board = m.board; self.bank = m.u32(m.board + 0x15C); self.hand = m.u32(m.board + 0x150)
        m.put(m.board + 0x5578, sun)
        for i in range(m.i32(self.bank + 0x24)): p = self.packet(i); m.put(p + 0x24, 0, 0); m.write(p + 0x48, b"\1\0")
    def packet(self, i): return self.bank + 0x28 + 80 * i
    def set(self, i, kind): self.m.call(0x4981D0, esi=self.packet(i), edi=kind, edx=0xFFFFFFFF); self.m.put(self.packet(i) + 0x24, 0, 0); self.m.write(self.packet(i) + 0x48, b"\1\0")
    def take(self, i): self.m.call(CLICK_PACKET, self.packet(i))
    def plant(self, column, row, clicks=1): self.m.call(CLICK_LAWN, self.board, *spot(column, row), ecx=clicks & 0xFFFFFFFF)
    def shovel(self, column, row, clicks=1):
        self.m.call(PICK_TOOL, ebx=self.board, edx=5); held = self.m.i32(self.hand + 0x30)
        self.m.call(CLICK_TOOL, clicks & 0xFFFFFFFF, 6, eax=self.board, edx=spot(column, row)[0], ecx=spot(column, row)[1]); return held
    def state(self):
        m, p = self.m, self.packet(0)
        return (m.i32(self.hand + 0x30), m.i32(self.board + 0x5578), m.read(p + 0x48, 1)[0], m.i32(p + 0x28), sorted((m.i32(a + 0x24), m.i32(a + 0x28), m.i32(a + 0x1C)) for a in m.plants()))

def case(name):
    try:
        g = Game(sun=80 if name == "not enough sun" else 300); g.set(0, 40 if name == "upgrade without its plant" else 0)
        if name == "square taken": g.m.add_plant(3, 2, 3)
        if name == "upgrade on its plant": g.set(0, 40); g.m.add_plant(3, 2, 7)
        if "shovel" in name:
            g.m.add_plant(3, 2, 0); g.m.add_plant(3, 2, 30) if "pumpkin" in name else None
            return name, [g.state(), ("tool in hand", g.shovel(5 if "empty" in name else 3, 2, -1 if "right" in name else 1)), g.state()]
        g.take(0); taken = g.state()
        if name == "put back": g.m.call(PUT_BACK, eax=g.board)
        elif name != "not enough sun": g.plant(3, 2, -1 if name == "right button" else 1)
        return name, [taken, g.state()]
    except Exception as e: return name, [f"not run: {str(e)[:90]}"]

if __name__ == "__main__":
    print("hand, sun, packet ready, packet's wait, plants (type, column, row)")
    names = ["plant", "put back", "right button", "square taken", "not enough sun", "upgrade without its plant", "upgrade on its plant", "shovel", "shovel, right button", "shovel, empty square", "shovel, pumpkin"]
    with ProcessPoolExecutor(11) as pool:
        for name, steps in pool.map(case, names):
            print(name); [print("   ", s) for s in steps]
