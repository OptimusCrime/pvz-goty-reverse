#!/usr/bin/env python3
"""For tools/emutest.py: states of the board, its things and the boss that made-up numbers hardly ever hit, one function at a time.

Nothing here is needed for a case to be right: every state is one the running game has, too. The comparison itself stays in emutest.py.
"""
import struct

def f32(v): return struct.unpack("<I", struct.pack("<f", v))[0]
class Scene:
    """What a hint works with: the level, the numbers written into it for this case, the arguments by their names."""
    def __init__(self, b, pokes, places, args, regs, stack, exact, rng):
        self.b, self.m, self.pokes, self.places, self.args, self.regs, self.stack, self.exact, self.rng = b, b.m, pokes, places, args, regs, stack, exact, rng
        m = b.m; self.board, self.app, self.user = m.board, m.app, m.user; self.garden = m.garden; self.hand = m.u32(m.board + 0x150); self.challenge = m.u32(m.board + 0x178); self.bank = m.u32(m.board + 0x15C)
        self.keys = m.u32(m.app + 0x320); self.plants, self.zombies, self.items, self.coins = (b.places[k] for k in ("Plant*", "Zombie*", "GridItem*", "Coin*"))
    def chance(self, p): return self.rng.random() < p
    def give(self, name, v):
        for place, (_, arg) in zip(self.places, self.args):
            if arg.split("/")[0].strip() == name:
                if place.startswith("s"): self.stack[int(place[1:])] = v & 0xFFFFFFFF
                else: self.regs[place] = v & 0xFFFFFFFF
    def arg(self, name):
        for place, (_, arg) in zip(self.places, self.args):
            if arg.split("/")[0].strip() == name: return self.stack[int(place[1:])] if place.startswith("s") else self.regs[place]
    def set(self, record, fields, size=4):
        for at, v in fields.items(): self.pokes.pop((record + at, 1), 0); self.pokes[record + at, size] = f32(v) if isinstance(v, float) else v & ((1 << 8 * size) - 1)
    def now(self, at): return self.pokes.get((at, 4), self.m.u32(at))
    def mode(self, *modes): self.pokes[self.app + 0x918, 4] = self.rng.choice(modes)
    def level(self, *levels): self.pokes[self.app + 0x918, 4] = 0; self.pokes[self.board + 0x5568, 4] = self.pokes[self.user + 0x50, 4] = self.rng.choice(levels)

    # whole states
    def fresh(self):
        """The level as it was, with other random numbers: nothing left of what this case wrote before."""
        m = self.m; self.pokes.clear(); i = m.u32(0x7E2E00 + 0x9C0); self.pokes.update({(0x7E2E00 + 4 * n, 4): self.rng.getrandbits(32) for n in range(i, min(i + 12, 624))}); self.voices(); g = self.b.places["Message*"][0] if "Message*" in self.b.places else 0
        if m.u32(self.app + 0x950) == 0: self.set(self.app, {0x950: self.b.places["Hit*"][0] + 0x900})  # what the online service would count
        if g and m.u32(g) == 0: self.set(g, {0: self.app})
    def voices(self):
        """The desk gives only the first sounds their numbers: every sound has one."""
        m = self.m; table = m.u32(0x731C90)
        if self.rng.random() < .5: v = self.rng.choice((0.0, 5.0)); self.set(table, {0x34 * i + 4: v for i in range(112)})  # how far the pitch may vary
        if not getattr(self.b, "desk", None): return
        d = self.b.desk; self.pokes[d.which, 4] = self.rng.choice((0, 0, 0x12, 0x25)); self.pokes[d.answers["app dialog?"], 4] = d.dialog if self.rng.random() < .1 else 0
        one = m.u32(table + 8); self.pokes.update({(table + 0x34 * i + 8, 4): one for i in range(6, 112) if m.u32(table + 0x34 * i + 8) == 0 and one})
    def turn(self, choices):
        """One after the other instead of by chance: where many are needed each."""
        n = self.b.turns = getattr(self.b, "turns", -1) + 1; return choices[n % len(choices)]
    def known_text(self, name, words):
        """The table of texts, empty in the emulated level, holds this one."""
        m = self.m
        at = self.b.places["Hit*"][0] + 0xC00; node, key, wide, end = at, at + 0x60, at + 0xA0, at + 0x120; name = m.read(name + 1, 40).split(b"]")[0]; self.set(end, {0: node, 4: node, 8: node, 0x44: 0x0101}); self.set(self.app + 0x694, {0x18: end})
        self.set(node, {0: end, 4: end, 8: end, 0x44: 1, 0x10: key, 0x20: len(name), 0x24: 31, 0x3C: len(words), 0x40: 63, 0x2C: wide}); self.pokes.update({(key + i, 1): v for i, v in enumerate(name + b"\0")}); self.pokes.update({(wide + 2 * i, 2): ord(v) for i, v in enumerate(words + "\0")})
    def windows(self):
        """The list of the program's windows holds one with all its functions, and the level lies in a window."""
        if getattr(self.b, "desk", None): m = self.m; first = m.u32(m.u32(self.app + 0x358)); self.set(first, {8: self.b.desk.dialog}); self.set(self.board, {0x20: self.rng.choice((0, self.b.desk.dialog))})
    def message(self):
        """The line of advice: letters that fly in or not, still shown for some time or not."""
        g = self.b.places["Message*"][0]; self.set(self.board, {0x158: g}); self.set(g, {0x290: self.rng.choice((-1, 5, 5, 5)), 0x88: self.rng.choice((0, 50, 100, 300)), 0x294: self.rng.choice((100, 0))})
    def square(self, c, r, type):
        """What may stand on a square: ground, pot or leaf, cover, bean, plant, things that lie there."""
        rng = self.rng; bases = {40: 7, 41: 1, 42: 10, 43: 16, 44: 39, 45: 31, 46: 21, 47: 34}; plants = list(self.plants); rng.shuffle(plants); on = []
        for q in plants:
            if self.m.u32(q + 0x28) == c: self.set(q, {0x28: (c + 4) % 9})
        if rng.random() < .55: on.append(rng.choice((16, 33, 33, 16)))
        if rng.random() < .3: on.append(30)
        if rng.random() < .15: on.append(35)
        if rng.random() < .6: on.append(rng.choice((bases.get(type, 0), bases.get(type, 0), bases.get(type, 0), type, 3, 23, 47, 43, 0, 48)))
        for k, q in zip(on, plants): self.plant_at(c, r, k, q, alone=False); self.set(q, {0x40: rng.choice((100, 100, 4000)), 0x44: 4000, 0x134: rng.choice((0,) * 8 + (1,)), 0x138: 0}); self.pokes[q + 0x143, 1] = rng.randrange(2); self.set(q, {0x130: rng.choice((0, 0, 5))}); self.copies(q) if rng.random() < .12 else None
        self.set(self.user, {0x1EC + 4 * 29: rng.choice((0, 1, 1))}); self.set(self.board, {0x180 + 24 * c + 4 * i: rng.choice((1, 1, 1, 1, 3, 3, 0, 2)) for i in range(6)}); scene = rng.choice((0, 1, 2, 2, 3, 4, 5)); self.set(self.board, {0x5564: scene} | {0x5F0 + 4 * i: 2 if i in (2, 3) and scene in (2, 3) else 1 for i in range(6)})
        if scene in (2, 3) and r in (2, 3): self.set(self.board, {0x180 + 24 * c + 4 * r: 3})
        if type == 47 and on and on[-1] == 34 and rng.random() < .7:
            q = plants[len(on)]; self.plant_at(min(8, c + 1), r, 34, q, alone=False)
        for i, g in enumerate(self.items): self.set(g, {8: rng.choice((1, 2, 7, 3)), 0x10: c if rng.random() < .07 else (c + 3) % 9, 0x14: r})
        self.set(self.board, {0x63C + 4 * i: rng.choice((0,) * 8 + (500,)) for i in range(6)}); self.set(self.board, {0x624 + 4 * i: rng.choice((800, 200)) for i in range(6)})
    TYPES = (0, 3, 23, 16, 16, 19, 33, 33, 30, 30, 30, 35, 35, 11, 11, 21, 46, 24, 4, 40, 41, 42, 43, 43, 43, 44, 45, 47, 47, 47, 48, 60, 62, 66, 74, 1, 1, 9, 35, 35, 30, 30, 3, 23, 43, 47)
    PLANTING = (0,) * 12 + (43, 43, 16, 33, 17, 21, 22, 24, 25, 49, 50, 61, 66, 70, 27, 30, 31)
    def answer(self, name, v): self.pokes[self.b.desk.answers[name], 4] = v
    def calm(self, mode=0):
        """A level that goes on, with nothing under the pointer: no button, packet, shovel, coin or window."""
        s = self; s.set(s.board, {0x5618: -1, 0x561C: 0, 0x5760: 0, 0x576C: 0}); s.set(s.board, {0x17C: 0, 0x5614: 0, 0x5624: 0, 0x5609: 0}, 1); s.set(s.app, {0x918: mode, 0x91C: 3, 0x964: 0, 0x970: -1})
        s.pokes[s.m.u32(s.board + 0x160) + 0x20, 1] = 0; s.set(s.board, {0x164: 0, 0x100: 0, 0x5564: 0}); s.set(s.bank, {0x24: 0}); s.set(s.hand, {0x30: 0, 0x28: -1})
        if mode == 0 and s.now(s.user + 0x50) == 35: s.level(12)
    def start_button(self, pointed=1, disabled=0, hidden=0):
        """The button that only some modes have."""
        at = self.b.places["Hit*"][0] + 0x800; self.set(self.board, {0x164: at}); self.set(at, {0x20: pointed, 0x22: disabled, 0x105: hidden}, 1); return at
    def plant_at(self, column, row, kind=None, p=None, state=None, alone=True):
        """One plant on a square, the others (alone) elsewhere."""
        rng = self.rng; p = p or rng.choice(self.plants)
        self.set(p, {0x28: column, 0x1C: row, 8: 40 + 80 * column, 12: 80 + 100 * row, 0x134: 0} | ({0x24: kind} if kind is not None else {}) | ({0x3C: state} if state is not None else {})); self.set(p, {0x141: 0, 0x142: 0}, 1)
        if alone:
            for q in self.plants:
                if q != p and self.now(q + 0x28) == column and self.now(q + 0x1C) == row: self.set(q, {0x28: (column + 4) % 9})
        return p
    def point(self, x, y, arguments=True):
        """The pointer is there, and the arguments say the same."""
        self.set(self.keys, {0x108: x + self.m.i32(self.board + 0x40), 0x10C: y + self.m.i32(self.board + 0x44)}); self.pokes[self.keys + 0x104, 1] = 1
        if arguments: self.give("x", x); self.give("y", y)
    def garden_square(self):
        """One of the places for a pot in a garden that is chosen here: what stands there, where to point."""
        scene = self.rng.choice((6, 7, 7, 8)); table, n = {6: (0x725320, 8), 7: (0x725120, 32), 8: (0x7253A0, 8)}[scene]; at = table + 16 * self.rng.randrange(n); self.set(self.board, {0x5564: scene}); self.point(self.m.i32(at) + self.rng.randrange(1, 79), self.m.i32(at + 4) + self.rng.randrange(1, 84)); return self.m.u32(at + 8), self.m.u32(at + 12)
    def copies(self, p):
        """This plant as an imitater that has not changed yet."""
        kind = self.now(p + 0x24)
        if kind < 48: self.set(p, {0x24: 48, 0x138: kind})
    def on_square(self, column, row): self.point(40 + 80 * column + self.rng.randrange(8, 72), 80 + 100 * row + self.rng.randrange(10, 90))

HINTS = {}
# These make whole enemies: each case takes the emulator more than the usual number of steps.
LONG = ("Board_AddZombie", "Board_SpawnFromAir", "Board_SpawnFromWater", "Board_SpawnHidden", "Board_SpawnBungees", "Board_StartWave", "Board_UpdateWaves", "Board_UpdateLevel", "Board_Update", "Board_BeginPlay", "Board_PlanWaves", "Board_StartLevel")
def hint(*names):
    def keep(f): HINTS.update({n: f for n in names}); return f
    return keep

@hint("Board_AddGraves")
def add_graves(s):
    s.give("column", s.rng.randrange(9)); s.give("amount", s.rng.randrange(-1, 4))  # with more than there is room for the original never ends
    s.pokes.pop((s.board + 0x134 + 0xC, 4), 0)


@hint("Board_ToolUnlocked", "Board_FirstTool")
def tools(s):
    s.mode(43, 43, 43, 50); few = s.chance(.5)
    for at in (0x224, 0x228, 0x22C, 0x230, 0x234, 0x238, 0x250, 0x254, 0x258): s.pokes[s.user + at, 4] = s.rng.choice((0, 0, 0, 1) if few else (1, 1, 1, 1, 1, 0) if s.chance(.3) else (1,))
    s.pokes[s.user + 0x58, 4] = 1; s.give("tool", s.rng.choice((15, 15, *range(5, 17))))
@hint("Board_FireCannon")
def cannon(s): s.give("button", s.rng.choice((1, 1, 1, 0, -1))); s.give("x", 400); s.give("y", s.rng.choice((300, 300, 300, 79, 80))); s.set(s.board, {0x576C: s.rng.choice((0, 0, 5, 5)), 0x5770: 400 + s.rng.randrange(-120, 120), 0x5774: 300 + s.rng.randrange(-40, 40)}); s.set(s.hand, {0x30: s.rng.choice((8, 8, 8, 4)), 0x40: s.m.u32(s.rng.choice(s.plants) + 0x148)})
@hint("Board_ClickWithShovel")
def dig(s):
    if s.chance(.3): return
    s.calm(s.rng.choice((0, 0, 0, 33, 1))); c, r = s.rng.randrange(9), s.rng.randrange(5); kind = s.rng.choice((0, 43, 43, 3, 11)); p = s.plant_at(c, r, kind); s.on_square(c, r); s.give("tool", s.rng.choice((6, 6, 6, 9))); s.give("button", 1); s.set(s.hand, {0x30: 6})
    if s.chance(.5) and kind == 43: q = s.rng.choice([q for q in s.plants if q != p]); s.plant_at(c, r, 16, q, alone=False); s.set(s.board, {0x5564: 2})
    if s.chance(.35) and kind == 43: q = s.rng.choice([q for q in s.plants if q != p]); s.plant_at(c, r, 30, q, alone=False); s.point(40 + 80 * c + 40, 80 + 100 * r + s.rng.randrange(8, 30))
    if s.chance(.2): c, r = s.rng.choice(((9, r), (c, 6))); s.plant_at(c, r, 43, p); s.on_square(c, r)
    s.set(s.board, {0x559C: s.rng.choice((0, 15, 16, 17, 16))})
    if s.chance(.2): s.set(s.board, {0xC8: s.plants.index(p) + 1}); [s.set(q, {0x24: 1}) for q in s.plants]
    if s.chance(.2): [s.pokes.__setitem__((q + 0x141, 1), 1) for q in s.plants if q != p]
@hint("Board_MouseUp")
def mouse_up(s):
    if s.chance(.3): return
    s.fresh()
    s.pokes[s.board + 0x168, 1] = 0; s.give("button", s.rng.choice((1, 1, 1, 0, -1)))
    if s.chance(.3):  # the menu button
        s.calm(s.rng.choice((0, 0, 43, 50, 71, 20))); a = s.m.u32(s.board + 0x160); s.set(a, {0x20: 1, 0x22: 0, 0x105: 0}, 1); s.set(s.board, {0x559C: s.rng.choice((0, 27))}); return
    if s.chance(.3): s.calm(20); s.set(s.challenge, {0x54: 0}); s.set(s.challenge, {8: 1}, 1); s.set(s.challenge, {0xC: 100, 0x10: 100, 0x60: 0}); s.set(s.b.places["Message*"][0], {0x88: 0}); return
    s.calm(s.rng.choice((43, 50, 31, 71, 0))); s.start_button(*s.rng.choice(((1, 0, 0),) * 6 + ((0, 0, 0), (1, 1, 0), (1, 0, 1))))
    if s.chance(.15): s.pokes[s.board + 0x17C, 1] = 1
@hint("Board_MouseDown")
def mouse_down(s):
    if s.chance(.2): return
    s.fresh()
    s.give("button", s.rng.choice((1, 1, 1, 0, -1))); way = s.rng.choice((*range(8), 4, 4)); c, r = s.rng.randrange(9), s.rng.randrange(5)
    s.calm(0)
    if way == 7: s.pokes[s.board + 0x5609, 1] = 1; s.point(s.rng.randrange(400, 700), s.rng.randrange(5, 60)); return
    if way == 0:
        s.calm(s.rng.choice((43, 50, 31, 71, 0))); s.start_button(*s.rng.choice(((1, 0, 0),) * 6 + ((0, 0, 0), (1, 1, 0), (1, 0, 1)))); s.pokes[s.board + 0x17C, 1] = int(s.chance(.15))
    elif way == 1: s.set(s.m.u32(s.board + 0x160), {0x20: 1, 0x22: 0, 0x105: 0}, 1)
    elif way == 2: over_coin(s); s.set(s.rng.choice(s.coins) + 4, {0: s.rng.choice((0, s.board))}) if s.chance(.3) else None
    elif way == 3: over_packet(s); s.pokes[s.board + 0x17C, 1] = int(s.chance(.3))
    elif way == 4: garden_tools(s)
    elif way == 5: s.plant_at(c, r, 47, state=s.rng.choice((36, 37, 35))); s.on_square(c, r)
    else: s.pokes[s.app + 0x915, 1] = 1; s.set(s.board, {0x561C: 50} | {0x63C + 4 * i: s.rng.choice((0, 1, 2, 3, 90)) for i in range(6)})
    if way != 6: s.pokes[s.app + 0x915, 1] = 0
def over_coin(s):
    """A coin or two under the pointer."""
    n = len(s.coins); s.set(s.board, {0x100: n}); [s.set(c, {0: s.app, 4: s.board, 0x10: 40, 0x14: 40}) for c in s.coins]
    for c in s.coins: s.set(c, {0x24: s.rng.uniform(100, 600), 0x28: s.rng.uniform(150, 450), 0x58: s.rng.choice((1, 2, 3, 4, 5, 6)), 0x5C: 0, 0x54: 0, 0x20: s.rng.randrange(1000), 0x44: 1.0}); s.set(c, {0x38: 0, 0x50: 0}, 1)
    c = s.rng.choice(s.coins); x, y = (struct.unpack("<f", struct.pack("<I", s.now(c + at)))[0] for at in (0x24, 0x28)); s.point(int(x) + s.rng.randrange(5, 40), int(y) + s.rng.randrange(5, 40))
    if s.chance(.5): d = s.rng.choice(s.coins); s.set(d, {0x24: x, 0x28: y})
def over_packet(s):
    """A packet under the pointer."""
    i = s.rng.randrange(6); p = s.bank + 0x28 + 0x50 * i; s.set(s.bank, {0x24: 6, 0x10: 600}); s.set(p, {0x34: s.rng.randrange(48)}); s.set(p, {0x48: 1, 0x18: 1}, 1); s.pokes[s.bank + 0x18, 1] = 1
    s.point(s.m.i32(s.bank + 8) + s.m.i32(p + 8) + 20, s.m.i32(s.bank + 12) + s.m.i32(p + 12) + 25)
def garden_tools(s):
    """The tools of the garden or the tree under the pointer, all of them bought."""
    s.calm(s.rng.choice((43, 43, 50))); s.pokes.update({(s.user + at, 4): 1000 + s.rng.randrange(3) for at in range(0x220, 0x260, 4)}); s.set(s.board, {0x5564: s.rng.choice((6, 7, 8))}); s.pokes[s.user + 0x58, 4] = 1; s.set(s.challenge, {0x54: 0}); s.pokes[s.board + 0x5609, 1] = 0
    s.point(s.rng.choice((30 + 70 * s.rng.randrange(9) + 30, 600)), s.rng.randrange(10, 60))
@hint("Board_KeyDown")
def key_down(s):
    if s.chance(.5): return
    if s.chance(.5): s.calm(s.rng.choice((51, 55, 60, 0))); s.level(35) if s.now(s.app + 0x918) == 0 else None; s.set(s.board, {0x561C: 50}); s.set(s.app, {0x964: s.rng.choice((0, 3, 3, 3)), 0x970: s.rng.choice((-1, 100))}); s.give("key", s.rng.choice((32, 13, 27, 50)))
    else: s.calm(s.rng.choice((0, 2, 43))); s.give("key", s.rng.choice((32, 32, 27, 13))); s.pokes[s.board + 0x17C, 1] = int(s.chance(.4)); s.set(s.app, {0x91C: s.rng.choice((3, 3, 2)), 0x874: 0}); s.answer("app dialogs", 0)
@hint("Board_DrawIce")
def ice(s): s.fresh(); at = s.b.places["Hit*"][0] + 0xB00; s.set(s.board, {}); s.set(0x72F3A0, {0: at}); s.set(at, {0x24: 100, 0x28: 100}); s.set(s.board, {0x624 + 4 * i: s.rng.choice((787 - s.rng.randrange(1, 7) * s.rng.choice((90, 97, 98, 99, 100, 101, 102, 128, 80)), s.rng.randrange(50, 787))) for i in range(6)} | {0x63C + 4 * i: 500 for i in range(6)}); s.give("row", s.rng.randrange(5))
@hint("Board_PickTool")
def pick_tool(s): s.give("tool", s.rng.choice((*range(5, 15), 10, 14, 14))); s.calm(s.rng.choice((43, 50, 0))); s.pokes.update({(s.user + at, 4): s.rng.choice((1000, 1001, 0)) for at in range(0x220, 0x260, 4)}); s.set(s.challenge, {0x54: s.rng.choice((0, 0, 1, 12))}); s.set(s.board, {0x559C: s.rng.choice((0, 15, 22))})
@hint("Board_HitTest", "Board_UpdatePointer")
def hit_test(s):
    if s.chance(.15): return
    way = s.rng.choice((*range(9), 2, 3, 9, 9, 10, 11)); c, r = s.rng.randrange(9), s.rng.randrange(5); s.fresh(); s.calm(0); s.set(s.board, {0x5630: 0}); s.set(s.app, {0x874: 0}); s.set(s.hand, {0x30: s.rng.choice((0, 0, 7, 8, 1))})
    if way == 0: s.start_button(*s.rng.choice(((1, 0, 0),) * 6 + ((0, 0, 0), (1, 1, 0), (1, 0, 1)))); s.pokes[s.board + 0x17C, 1] = int(s.chance(.15))
    elif way == 1: s.set(s.m.u32(s.board + 0x160), dict(zip((0x20, 0x22, 0x105), s.rng.choice(((1, 0, 0),) * 6 + ((1, 1, 0), (1, 0, 1))))), 1); s.pokes[s.board + 0x17C, 1] = int(s.chance(.15))
    elif way == 2: over_coin(s)
    elif way == 3: over_packet(s)
    elif way == 4: garden_tools(s)
    elif way == 5: s.plant_at(c, r, s.rng.choice((47, 47, 0, 3)), state=s.rng.choice((36, 37, 35, 38, 39))); s.on_square(c, r); s.set(s.app, {0x918: s.rng.choice((0, 20, 20, 24))}); s.set(s.board, {0x561C: s.rng.choice((0, 50))})
    elif way == 6: vases(s, c, r)
    elif way == 7: s.set(s.app, {0x918: 23}); s.set(s.app, {0x868: s.board}); s.set(s.challenge, {0x54: int(s.chance(.2))}); s.point(s.rng.randrange(560, 760), s.rng.randrange(0, 90)); s.pokes[s.board + 0x5624, 1] = int(s.chance(.2)); s.set(s.board, {0x100: 0})
    elif way == 9:  # the snail
        s.calm(43); s.set(s.board, {0x5564: 6, 0x100: 0}); g = s.rng.choice(s.items); [s.set(q, {8: 7}) for q in s.items]; s.set(g, {8: s.rng.choice((10, 10, 10, 7)), 0xC: s.rng.choice((23, 23, 22)), 0x24: 300.0, 0x28: 300.0}); s.point(s.rng.randrange(280, 400), s.rng.randrange(290, 390)); s.set(s.hand, {0x30: s.rng.choice((0, 0, 13, 13))}); s.set(s.user, {0x340: s.rng.choice((0, 0, 0x7FFFFFF0, 0x7FFFFFF0))})
    elif way == 10:
        s.calm(50); s.set(s.board, {0x100: 0, 0x5564: 8}); s.set(s.user, {0x58 + 200: 20}); s.point(s.rng.randrange(200, 500), s.rng.randrange(100, 400)); s.set(s.hand, {0x30: s.rng.choice((17, 17, 0))})
        if s.chance(.5): garden_tools(s); s.set(s.app, {0x918: 50}); s.set(s.challenge, {0x54: s.rng.choice((0, 0, 0xB))}); [s.set(g, {8: 9 if s.chance(.1) else 7}) for g in s.items]; s.set(s.hand, {0x30: 0}); s.set(s.board, {0x100: 0})
    elif way == 11: s.mode(18, 18, 0); s.set(s.app, {0x868: s.board}); s.set(s.board, {0x100: 0}); s.set(s.challenge, {0x54: int(s.chance(.2))}); s.point(s.m.i32(s.bank + 8) + 0x1D9 + s.rng.randrange(-20, 60), s.m.i32(s.bank + 12) + s.rng.randrange(0, 90)); s.pokes[s.board + 0x5624, 1] = int(s.chance(.2)); s.set(s.board, {0x5618: s.rng.choice((-1, -1, -1, 5))})
    else: s.pokes[s.board + 0x5609, 1] = 1; s.point(s.rng.randrange(400, 700), s.rng.randrange(5, 60)); s.pokes[s.board + 0x17C, 1] = int(s.chance(.15))
def vases(s, c, r):
    """A vase on the square under the pointer, in a level of vases."""
    s.set(s.app, {0x918: s.rng.choice((51, 55, 60))}); s.set(s.challenge, {0x54: s.rng.choice((0, 0, 0, 9))}); s.set(s.board, {0x138: 4}); [s.set(q, {0x28: 0}) for q in s.plants]
    if c == 0: c = 5
    for g in s.items: s.set(g, {8: 7, 0x10: s.rng.randrange(9), 0x14: s.rng.randrange(5)})
    s.set(s.rng.choice(s.items), {0x10: c, 0x14: r}); s.on_square(c, r); s.set(s.hand, {0x30: s.rng.choice((0, 0, 0, 7))}); s.set(s.app, {0x91C: s.rng.choice((3, 3, 3, 2))})
    if s.chance(.15): s.set(s.board, {0x561C: 40}); s.set(s.app, {0x964: 3})
@hint("Board_PlantAt", "Board_HighlightPlant", "Board_TopPlantAt")
def plant_under_pointer(s):
    if s.chance(.15): return
    c, r = s.rng.randrange(9), s.rng.randrange(5); mode = s.rng.choice((0, 0, 0, 43, 43, 20, 33, 33)); s.fresh(); s.calm(mode); s.set(s.app, {0x868: s.board}); c, r = s.rng.choice(((c, r),) * 6 + ((9, r), (c, 6))); s.set(s.board, {0x559C: s.rng.choice((0, 15, 16, 17))}); s.set(s.app, {0x874: 0}); kind = s.rng.choice((0, 16, 33, 11, 35, 30, 3)); p = s.plant_at(c, r, kind); s.on_square(c, r); s.set(s.hand, {0x30: s.rng.choice((0, 0, 6, 7, 8, 9, 9, 13, 13))})
    others = [q for q in s.plants if q != p]
    if s.chance(.5): s.plant_at(c, r, s.rng.choice((16, 33, 30, 35, 0)), others[0], alone=False)
    if s.chance(.3): s.plant_at(c, r, 30, others[1], alone=False)
    if mode == 33 and s.chance(.5): s.set(s.user, {0x220: 1}); s.set(s.hand, {0x30: 9}); s.set(s.board, {0x559C: s.rng.choice((15, 16, 17))})
    if mode == 43:
        s.set(s.board, {0x5564: s.rng.choice((6, 7, 8))}); s.set(s.user, {0x37C: 4, 0x240 - 0x240 + 0x220: 1}); s.set(s.user, {0x210 + 4 * i: s.rng.choice((0, 1, 1001)) for i in range(20)})
        for i, q in enumerate(s.plants): s.set(q, {0x13C: i % 4})
        for i in range(4): t = s.user + 0x388 + 0x58 * i; s.set(t, {0x18: s.rng.choice((0, 0, 0x5E000000)), 0x1C: 0, 0x24: s.rng.choice((0, 1, 2, 3)), 0x28: 0, 0x2C: s.rng.choice((3, 4)), 0x30: s.rng.choice((0, 3))})
        if s.chance(.6):  # a pot really under the pointer, or a little beside it
            c, r = s.garden_square(); s.plant_at(c, r, s.rng.choice((0, 11, 11, 3, 16, 33)), p); s.plant_at(c, r, s.rng.choice((30, 33, 16, 35, 35)), others[0], alone=False) if s.chance(.4) else None; dx, dy = s.rng.choice(((0, 0), (0, 0), (30, 20))); s.point(s.now(s.keys + 0x108) - s.m.i32(s.board + 0x40) + dx, s.now(s.keys + 0x10C) - s.m.i32(s.board + 0x44) + dy)
            if s.chance(.25): s.set(p, {0x28: (c + 4) % 8})
            for i in range(4): s.set(s.user + 0x388 + 0x58 * i, {0x24: s.rng.choice((3, 3, 2)), 0x38: 0, 0x3C: s.rng.choice((0x100, 0x100, 0)), 0x48: 0, 0x4C: 0})
        elif s.chance(.4): s.plant_at(max(0, c - 1), r, 0, others[2]); s.point(40 + 80 * c + s.rng.randrange(0, 29), 80 + 100 * r + s.rng.randrange(20, 90))
@hint("Board_UpdateMouse")
def update_mouse(s):
    if s.chance(.15): return
    c, r = s.rng.randrange(9), s.rng.randrange(5)
    s.fresh()
    if s.chance(.3): s.calm(51); s.set(s.app, {0x874: 0}); vases(s, c, r); return
    s.calm(s.rng.choice((0, 0, 0, 0, 1, 33, 43))); s.set(s.app, {0x874: 0}); held = s.rng.choice((35, 35, 3, 23, 30, 30, 0)); s.set(s.user, {0x1EC + 4 * 29: 1}); s.set(s.app, {0x868: s.board}); s.set(s.board, {0x180 + 24 * c + 4 * i: 1 for i in range(6)}); p = s.plant_at(c, r, held if held != 35 else s.rng.choice((8, 0))); s.on_square(c, r); s.set(s.board, {0x5564: s.rng.choice((0, 0, 1, 2))}); s.set(s.hand, {0x30: s.rng.choice((1, 1, 1, 1, 6, 9, 16, 17)), 0x28: held, 0x2C: -1})
    s.set(s.user, {0x37C: 4, 0x38C: s.rng.choice((2, 0)), 0x38C + 0x58: 0, 0x38C + 0xB0: 0, 0x38C + 0x108: 0}); s.set(p, {0x40: s.rng.choice((100, 4000)), 0x44: 4000}); s.pokes[p + 0x143, 1] = int(s.chance(.8))
    if held == 30 and s.chance(.3): s.copies(p)
    if s.chance(.15): s.point(s.rng.randrange(-30, 900), s.rng.randrange(-30, 700))
    if s.now(s.app + 0x918) == 33: s.set(s.board, {0x559C: s.rng.choice((0, 15, 16, 17))})
    if s.now(s.app + 0x918) == 43: s.set(s.board, {0x5564: s.rng.choice((6, 7, 8))}); g = s.rng.choice(s.items); s.set(g, {8: 10, 0xC: s.rng.choice((22, 23)), 0x24: 300.0, 0x28: 300.0}); s.point(330, 330)

@hint("Board_AddZombie")
def add_zombie(s):
    s.fresh(); s.give("type", s.rng.choice((19, 19, 13, 13, 0, 2, 5, 25, s.rng.randrange(26)))); s.give("row", s.rng.randrange(5)); s.give("wave", s.rng.choice((0, 3, 3, -2, -3, -1)))
    if s.chance(.5): s.level(40, 40, 40, 10)
    elif s.chance(.3): s.mode(1, 11, 26)
    if s.chance(.1): s.set(s.board, {0xB0: s.m.u32(s.board + 0xB8) + 1})
def night_guests(s):
    """Graves that are up, or the pool, or the roof."""
    s.fresh(); s.set(s.board, {0x5630: int(s.chance(.1)), 0x5594: s.rng.randrange(12), 0x5564: s.rng.choice((1, 2, 3, 4, 5)), 0x557C: 20}); s.level(9, 21, 22, 23, 24, 25, 31, 32, 33, 34, 35, 41, 42, 45); s.set(s.board, {0x54EC: 0x01010101, 0x54F0: 0x01010101})
    for g in s.items: s.set(g, {8: s.rng.choice((1, 1, 1, 3)), 0x18: s.rng.choice((99, 100, 100)), 0x10: s.rng.randrange(4, 9), 0x14: s.rng.randrange(5)})
    if s.chance(.12): s.set(s.board, {0xB0: s.m.u32(s.board + 0xB8) + s.rng.randrange(1, 4)})
    if s.chance(.1): s.set(s.board, {0xB0: s.m.u32(s.board + 0xB8) + 3})
@hint("Board_SpawnFromWater", "Board_SpawnFromAir")
def hidden(s): night_guests(s)
@hint("Board_SpawnHidden")
def hidden_all(s):
    night_guests(s)
    if s.chance(.6): s.set(s.board, {0x5564: s.rng.choice((1, 1, 0))}); s.set(s.app, {0x918: s.rng.choice((45, 45, 0, 16, 32))}); s.set(s.board, {0x5594: s.rng.choice((3, 10, 18))})
@hint("Board_SpawnBungees")
def bungees(s):
    night_guests(s); s.give("type", s.rng.choice((0, 2, 4, 25, 13))); at = s.arg("squares")
@hint("Board_StartWave")
def start_wave(s):
    s.fresh(); wave = s.rng.randrange(20); s.set(s.board, {0x557C: s.rng.choice((wave + 1, 20)), 0x5594: wave, 0x5598: 0}); n = s.rng.choice((0, 1, 2, 3)); plan = s.board + 0x6CC + 200 * wave; kinds = s.rng.choice(((0, 2, 4), (20, 12, 0, 13), (13,), (13,), (25, 0))); s.set(s.app, {0x868: s.board}); way = s.turn(range(7))
    if way == 0: s.set(s.app, {0x868: 0})
    if way in (1, 2):  # a full wave of fifty, with or without the squares of the bungee level; no room for more, so it takes no time
        s.mode(48 if way == 1 else 0); s.set(s.board, {0xB0: s.m.u32(s.board + 0xB8) + 1, 0x63C: 0}); s.set(plan, {4 * i: s.rng.choice((12, 20)) for i in range(50)}); return
    if way == 4: s.mode(20, 24, 1, 11); s.set(s.board, {0x557C: wave + 1}); s.set(plan, {0: -1}); return  # the last wave where the waves go on, or do not
    if way == 3: s.mode(0); s.set(plan, {0: 13, 4: -1}); s.set(s.board, {0x63C + 4 * i: 100 for i in range(6)} | {0x624 + 4 * i: s.rng.choice((200, 200, 750)) for i in range(6)}); return  # a team of bobsleighs, with ice or not
    if s.chance(.5): (s.mode(48, 48, 48, 34, 1, 11, 16, 17, 30, 13) if s.chance(.7) else s.level(45))
    s.set(plan, {4 * i: s.rng.choice(kinds) for i in range(n)} | {4 * n: -1})
    if s.chance(.15): s.set(s.board, {0xB0: s.m.u32(s.board + 0xB8) + 1}); s.set(plan, {4 * i: 13 if s.chance(.5) else 0 for i in range(50)})  # no room for more: a full wave takes no time
    s.set(s.board, {0x63C + 4 * i: 0 for i in range(6)} if s.chance(.6) else {0x63C: 100})
@hint("Board_SetAllowedZombies")
def allowed(s): s.fresh(); s.set(s.app, {0x868: s.rng.choice((0, s.board))}); s.mode(0, 0, 17, 33, 30); s.level(5, 5, 15, 9) if s.now(s.app + 0x918) == 0 else None; s.set(s.user, {0x58: s.rng.choice((0, 0, 1))}); s.give("level", s.rng.randrange(1, 51))
@hint("Board_UpdateWaves")
def update_waves(s):
    s.fresh(); s.calm(0); way = s.rng.randrange(5); waves = 20; done = s.rng.choice((9, 19, 3, 0, 20, 8, 8)); s.set(s.board, {0x557C: waves, 0x5594: done, 0x5598: done, 0x559C: 0, 0x55BC: 0, 0x558C: s.rng.choice((0, 0, 1, 2)), 0x5768: s.rng.choice((0, 0, 1, 2)), 0x55A8: 0}); s.level(9, 10, 19, 20)
    s.set(s.app, {0x918: s.turn((0, 1, 25, 11, 0, 13, 17, 27, 25, 31, 0, 33, 22, 31, 9, 61))}); s.set(s.challenge, {0x54: s.rng.choice((0, 10))}); s.set(s.challenge, {0x6C: s.rng.choice((0, 1, 4))}); s.set(s.board + 0x6CC + 200 * done if done < 20 else s.board + 0x6CC, {0: s.rng.choice((-1, -1, 0)), 4: -1})
    if way < 2: music = s.m.u32(s.app + 0x95C); s.set(s.board, {0x55BC: s.rng.choice((726, 401, 701, 401, 701, 1, 500))}); s.set(music, {8: s.rng.choice((1, 2, 2, 3, 4, 5, 6))}); 
    elif way == 2: s.set(s.board, {0x5594: waves, 0x55B4: s.rng.choice((1, 1, 2)), 0x55B8: 5500}); s.set(s.app, {0x918: s.rng.choice((1, 11, 13, 31, 0))})
    else: s.set(s.board, {0x55B4: s.rng.choice((1, 1, 1, 6, 6, 300)), 0x55B8: 2500, 0x55AC: s.rng.choice((0, 100000)), 0x5594: s.rng.choice((done, 19))}); s.set(s.board + 0x6CC + 200 * 19, {0: -1})
    for at, tune in ((0x95C, 0),): s.set(s.m.u32(s.app + at), {0x28: 0, 0x34: 0})
@hint("Board_PlanWaves")
def plan_waves(s):
    s.fresh(); s.set(s.board, {0x54EC + 4 * i: 0x01010101 for i in range(8)}); s.pokes[s.board + 0x54EC + 25, 1] = 0
    mode, level = s.turn([(k, 0) for k in (16, 41, 45, 44, 26, 21, 31, 47, 46, 48, 49, 34, 17, 33, 25, 27, 29, 30, 37, 6, 11, 43, 50, 2, 20, 24, 32, 38, 60)] + [(0, k) for k in (1, 2, 5, 10, 15, 20, 21, 25, 30, 35, 40, 45, 50)] + [(-1, k) for k in (5, 5, 10, 20, 30, 40)]); s.set(s.user, {0x58: s.rng.choice((1, 2)) if mode < 0 else s.rng.choice((0, 0, 1))}); s.level(level) if level else s.mode(mode); s.set(s.challenge, {0x6C: s.rng.choice((0, 1, 5, 20))}); s.set(s.app, {0x868: s.rng.choice((s.board, s.board, s.board, 0))}); s.pokes[s.app + 0x9AC, 1] = s.rng.randrange(2)
    if s.chance(.1): s.level(1, 2, 40, 40, 5, 5, 10, 15, 15, 20, 25, 25, 30, 35, 40, 50, 50, *range(1, 51)); s.set(s.user, {0x58: s.rng.choice((0, 0, 1, 2))})
    if s.chance(.05): s.set(s.board, {0x5568: s.rng.choice((0, 51))})
    if s.chance(.12): s.level(40); s.set(s.app, {0x868: s.board}); s.set(s.user, {0x58: s.rng.choice((1, 2, 2))}); s.pokes[s.app + 0x9AC, 1] = s.rng.randrange(2)  # the yeti's level, met before or not
@hint("Board_WaveSounds")
def wave_sounds(s): s.fresh(); wave = s.rng.choice((9, 19, 0, 8)); s.set(s.app, {0x868: s.rng.choice((s.board, s.board, 0))}); s.set(s.board, {0x5594: wave, 0x557C: s.rng.choice((wave + 1, wave + 1, 20))}); s.set(s.challenge, {0x6C: s.rng.choice((0, 5, 30))}); s.level(15, 15, 9) if s.chance(.4) else s.mode(30, 30, 30, 1, 5, 11, 31, 20)
@hint("GridItem_DrawGrave")
def eaten_grave(s):
    """A grave and the plant that eats it: at its beginning, half way, at its end."""
    s.fresh(); s.calm(0); g = s.arg("item"); c, r = s.rng.randrange(9), s.rng.randrange(5); s.set(g, {8: 1, 0x10: c, 0x14: r, 0x18: 100}); s.set(s.app, {0x868: s.board}); p = s.plant_at(c, r, 11, state=9); s.set(p, {0x54: s.rng.choice((400, 401, 0, 0, 200, 1))})
@hint("GridItem_DrawSnail")
def pointed_snail(s): s.fresh(); g = s.arg("item"); s.set(g, {8: 10, 0x34: s.m.u32(s.rng.choice(s.b.places["Animation*"]) + 0x9C), 0xE4: s.rng.choice((0, 0, 1, 3)), 0x24: 300.0, 0x28: 300.0}); s.pokes[g + 0x48, 1] = s.rng.randrange(2)
@hint("Board_UpdateLevel")
def update_level(s):
    s.fresh(); s.calm(0); s.set(s.board, {0x5564: s.rng.choice((3, 3, 3, 2, 0)), 0x5E8: s.rng.choice((0.0, 100.0, 330.0, 2000.0)), 0x5EC: s.rng.choice((1, 100, 199, 200, 210, 400, 1999, 2000, 2100, 3000, 3990)), 0x5580: s.rng.choice((0, 0, 50)), 0x5630: s.rng.choice((0, 1, 1, 2)), 0x55B4: 3000, 0x55B8: 3000})
    p = s.rng.choice(s.b.places["Particles*"]); s.set(s.board, {0x5638: s.m.u32(p + 0x28) ^ s.rng.choice((0, 0, 0x10000, 0xFFFF)) if s.chance(.8) else 0}); s.pokes[p + 0x24, 1] = 1
    s.level(1, 2, 2, 2, 31, 33, 40); s.mode(47, 21) if s.chance(.15) else None; s.set(s.user, {0x58: s.rng.choice((0, 0, 0, 1))}); s.set(s.app, {0x91C: s.rng.choice((3, 3, 2))})
    if s.chance(.25): s.set(s.app, {0x918: s.rng.choice((71, 72, 1, 43)), 0x91C: s.rng.choice((2, 3))}); s.pokes[s.m.u32(s.board + 0x174) + 0x40, 1] = s.rng.randrange(2)
    g = s.b.places["Message*"][0]; s.set(g, {0x290: s.rng.choice((-1, 5, 5)), 0x88: s.rng.choice((0, 50, 100, 200, 300)), 0x294: 100})
@hint("Board_LevelWon")
def level_won(s):
    s.fresh(); s.calm(0); g = s.b.places["Message*"][0]; s.set(g, {0x290: s.rng.choice((-1, 5)), 0x88: s.rng.choice((0, 50, 100, 300)), 0x294: 100}); s.set(s.challenge, {0x6C: s.rng.choice((0, 2, 2, 4, 9, 30))}); s.pokes[s.b.desk.long, 4] = s.rng.randrange(2)
    s.level(*range(1, 51), 35, 35, 35, 50) if s.chance(.5) else s.mode(*range(1, 73), *range(51, 72), *(60,) * 9); s.set(s.user, {0x58: s.rng.choice((0, 1))}); s.set(s.board, {0x557C: 20, 0x5594: 20, 0x63C: s.rng.choice((0, 9999)), 0x640: s.rng.choice((0, 9999)), 0x64C: 9999})
    if s.chance(.1):  # one trophy is missing still
        counted = [k for k in range(1, 70) if k not in (11, 12, 13, 14, 15, 60)]; table = [(s.m.u32(0x72A370 + 24 * i), s.m.u32(0x72A370 + 24 * i + 8)) for i in range(72)]; counted = [k for k, kind in table if k in counted and kind in (0, 1, 3)]; missing = s.rng.choice(counted); s.pokes.update({(s.user + 0x58 + 4 * k, 4): 0 if k == missing else 10 for k in counted}); s.pokes[s.app + 0x9E5, 1] = 0
    elif s.chance(.3): wins = 48 - s.rng.randrange(3); modes = [k for k in range(1, 72) if k != s.now(s.app + 0x918)]; s.pokes.update({(s.user + 0x58 + 4 * k, 4): 10 for k in modes[:wins + s.rng.randrange(20)]})
    if s.chance(.2): s.set(s.m.u32(0x731C90), {0x34 * i + 4: 5.0 for i in (59, 100, 101)})
    if s.chance(.15): s.mode(31, 31, 60); s.set(s.challenge, {0x6C: s.rng.choice((4, 4, 2))}); s.pokes[s.b.desk.long, 4] = 0
@hint("Board_UpdateFinish")
def update_finish(s):
    s.fresh(); s.calm(0); s.pokes[s.b.desk.answers["make sound"], 4] = s.rng.choice((0, s.b.desk.playing, s.b.desk.playing)); s.set(s.challenge, {0x6C: s.rng.choice((0, 0, 1, 4, 20))})
    if s.chance(.35): s.set(s.board, {0x561C: s.rng.choice((1, 1, 2, 2, 301, 50))}); s.level(12, 35, 35, 35) if s.chance(.6) else s.mode(1, 11, 15, 16, 31, 51, 55, 59, 60, 70, 43); s.set(s.app, {0x964: s.rng.choice((0, 0, 0, 3))}); return
    s.set(s.board, {0x5618: s.rng.choice((1, 2, 100, 301, 301, 301)), 0x5620: s.rng.choice((0, 1, 1, 2)), 0x5568: s.rng.choice((9, 19, 29, 39, 49, 12, 13))}); s.pokes[s.board + 0x5624, 1] = 1
    if s.chance(.3): s.mode(1, 11, 5, 51, 43)
    for i, o in enumerate(s.b.places["Mower*"]): s.set(o, {0x2C: s.rng.choice((1, 1, 2)), 0x14: i, 8: -20.0, 12: 100.0 * i}); s.pokes[o + 0x30, 1] = 0
    s.set(s.board, {0x11C: s.rng.randrange(5)})
@hint("Board_ZombieGotThrough")
def got_through(s):
    s.fresh(); s.calm(0); s.level(3, 20) if s.chance(.6) else s.mode(1, 5, 11, 15, 23, 31, 31, 60, 61, 70); g = s.b.places["Message*"][0]; s.set(g, {0x290: s.rng.choice((-1, 5, 5)), 0x88: s.rng.choice((0, 50, 100, 300)), 0x294: 100}); s.pokes[s.b.desk.long, 4] = s.rng.randrange(2); s.set(s.board, {0x561C: s.rng.choice((0, 9)), 0x5594: 20, 0x557C: 20, 0x5598: 20}); s.set(s.challenge, {0x6C: s.rng.choice((0, 2, 5))}); s.set(s.user, {0x58 + 4 * i: s.rng.choice((0, 100)) for i in range(1, 16)})
    if s.chance(.6):
        for z in s.rng.sample(s.zombies, 4): x = s.rng.choice((-200, 0, 120, 139, 141, 300)); s.set(z, {0x24: s.rng.choice((23, 23, 32, 0)), 0x28: s.rng.choice((0, 1, 2, 3, 14, 50)), 0x2C: float(x), 8: x})
    if s.chance(.1): s.set(s.app, {0x91C: 4})
@hint("Board_BeginPlay")
def begin_play(s):
    s.fresh(); s.set(s.app, {0x950: s.b.places["Hit*"][0] + 0x900, 0x868: s.board}); s.pokes[s.b.desk.long, 4] = s.rng.randrange(2); s.set(s.board, {0x5564: s.rng.choice((0, 1, 2, 3, 4))}); s.set(s.challenge, {0x6C: s.rng.choice((0, 0, 1, 2, 9, 12, 20))}); s.set(s.board, {0x557C: 20, 0x5594: 20, 0x5598: 20}); s.mode(0, 0, 72, 71, 1, 5, 6, 11, 12, 13, 14, 15, 11, 15, 16, 31, 42, 43, 43, 50)
@hint("Board_DropReward")
def drop_reward(s):
    s.fresh(); s.set(s.board, {0x5594: s.rng.choice((5, 6, 9, 6)), 0x5578: s.rng.choice((50, 200, 201, 350, 351, 500, 501)), 0x5598: s.rng.choice((3, 3, 70, 71)), 0x5564: s.rng.choice((0, 1, 2))}); s.give("times", s.rng.choice((1, 1, 2, 4))); s.set(s.board, {0x100: s.rng.choice((0, 0, 4))}); s.set(s.app, {0x868: s.rng.choice((s.board, s.board, 0))}); s.give("x", 300); s.give("y", 200)
    s.level(22, 22, 36, 36, 11, 11, 15, 15, 15, 30, 9) if s.chance(.6) else s.mode(27, 30, 30, 30, 1, 11, 13, 16); s.set(s.user, {0x58: s.rng.choice((0, 0, 0, 1)), 0x34C: s.rng.choice((0, 0, 1)), 0x350: s.rng.choice((0, 0, 1)), 0x240: s.rng.choice((0, 0, 1, 1, 2, 5)), 0x23C: s.rng.choice((0, 5)), 0x254: s.rng.choice((1000, 1009, 1010, 1011)), 0x37C: s.rng.choice((0, 0, 4))}); s.pokes[s.board + 0x5764, 1] = int(s.chance(.4))
    if s.chance(.3): s.set(s.user, {0x37C: 34, 0x58: 1} | {0x38C + 0x58 * i: 0 for i in range(34)})
    if s.now(s.app + 0x918) == 30 or s.now(s.user + 0x50) == 15: i = s.m.u32(0x7E2E00 + 0x9C0); s.pokes[s.m.u32(0x7E2E00 + 0x9C0) and 0x7E2E00 + 4 * i, 4] = s.rng.getrandbits(32)
    for c in s.coins: s.set(c, {0x58: s.rng.choice((1, 25, 26))})
    if s.chance(.5): table = s.m.u32(0x731C90); s.set(table, {0x34 * i + 4: s.rng.choice((0.0, 10.0)) for i in range(8)}); s.pokes[s.app + 0x9E5, 1] = 0
@hint("Board_PlantsAreChosen", "SeedPacket_HasPlantToUpgrade")
def chosen(s):
    s.fresh(); s.mode(*range(0, 72), 43, 50, 49, 49); s.give("type", s.rng.choice((40, 41, 42, 43, 44, 45, 46, 47, 47, 45, 42)))
    if s.chance(.7): row = s.rng.randrange(5); [s.set(p, {0x24: s.rng.choice((7, 1, 10, 16, 39, 31, 21, 34, 34, 34)), 0x1C: row, 0x28: i}) for i, p in enumerate(s.plants)]
@hint("Board_CheckAchievements")
def achievements(s):
    s.fresh(); s.set(s.board, {0x5564: s.rng.choice((0, 1, 2, 3, 4)), 0x5784: 0, 0x5790: s.rng.choice((0, 0x101)), 0x57A0: 0}); s.level(50, 50, 9, 12) if s.chance(.5) else s.mode(1, 5, 11, 15, 16, 51, 55, 60, 61, 64, 70, 50); s.pokes.update({(s.user + 0x24 + i, 1): int(s.chance(.4)) for i in range(20)}); s.pokes.update({(s.user + 0x646C + i, 1): 1 for i in range(20)} if s.chance(.6) else {}); s.pokes[s.board + 0x5784, 1] = s.rng.randrange(2); s.pokes[s.board + 0x5785, 1] = s.rng.randrange(2)
@hint("Board_KillInRadius")
def radius(s):
    s.fresh(); r = s.rng.randrange(5); s.give("row", r); x, y = s.rng.randrange(100, 700), 80 + 100 * r + 50; s.give("x", x); s.give("y", y); s.give("radius", s.rng.choice((60, 115, 90))); s.give("rows", s.rng.choice((0, 1, 1, 2))); s.give("burn", s.rng.randrange(2)); s.give("flags", 127)
    for g in s.items: s.set(g, {8: 3, 0x10: min(8, max(0, (x - 40) // 80 + s.rng.randrange(-4, 5))), 0x14: s.rng.randrange(5)})
    for z in s.rng.sample(s.zombies, 4): zx = x - 40 + s.rng.randrange(-60, 60); s.set(z, {0x24: (kind := s.rng.choice((25, 25, 0, 2))), 0x28: s.rng.choice((0x57, 0x58, 0x59)) if kind == 25 else s.rng.choice((0, 0, 0, 1, 2, 3)), 0x118: s.m.u32(s.rng.choice(s.b.places["Animation*"]) + 0x9C), 0x64: 0, 0x1C: s.rng.randrange(5), 8: zx, 0x2C: float(zx), 12: y - 60, 0x30: float(y - 60)})
@hint("Board_PlantsAt")
def pots(s):
    s.fresh(); c, r = s.rng.randrange(9), s.rng.randrange(5); s.give("column", c); s.give("row", r); [s.set(p, {0x24: k, 0x28: c, 0x1C: r}) for p, k in zip(s.rng.sample(s.plants, 4), (33, 16, 30, 35))]
@hint("Board_AddPlantWithEffects")
def mushrooms(s): s.fresh(); s.set(s.app, {0x868: s.board}); s.give("type", s.rng.choice((44, 42, 42, 35, 35, 8, 9, 10, 14, 15, 18, 28, 34, 39, 31, 32, 40, 24, 16, 0, 3, 48, 33, 5, 7, 11, 1, 2))); s.give("copied", s.rng.choice((-1, 0, 8))); s.give("column", s.rng.randrange(9)); s.give("row", s.rng.randrange(5)); s.pokes[s.board + 0x5790, 1] = s.rng.randrange(2); s.pokes[s.board + 0x5791, 1] = 0; s.set(s.board, {0x5790: s.rng.choice((0, 0, 1, 256, 257))}, 2) if s.chance(.5) else None; s.set(s.board, {0x5564: s.rng.randrange(5)})
@hint("Board_UpdateIceTrails")
def ice_trails(s):
    s.fresh(); one = lambda: s.m.u32(s.rng.choice(s.b.places["Particles*"]) + 0x28)
    s.set(s.board, {0x63C + 4 * i: s.rng.choice((0, 1, 1, 2, 500)) for i in range(6)}); s.set(s.board, {0x654 + 4 * i: s.rng.choice((0, one(), one())) for i in range(6)}); s.set(s.board, {0x624 + 4 * i: s.rng.choice((800, 200, 500)) for i in range(6)})
@hint("Board_BurnRow")
def burn_row(s): s.fresh(); r = s.rng.randrange(5); s.give("row", r); s.set(s.board + 0x563C + 48 * r, {4 * i: s.m.u32(s.rng.choice(s.b.places["Animation*"]) + 0x9C) for i in range(12) if s.chance(.1)})
@hint("Board_RowUnderTool")
def row_under(s):
    s.fresh(); s.calm(s.rng.choice((0, 0, 0, 33, 43))); s.set(s.app, {0x868: s.board}); s.set(s.board, {0x559C: s.rng.choice((0, 15, 16))}); c, r = s.rng.randrange(9), s.rng.randrange(5); s.give("type", s.rng.choice((35, 35, 35, 35, 11, 21, 46))); s.point(40 + 80 * c + 40, 80 + 100 * r + s.rng.randrange(-10, 110))
    for row in {r, max(0, r - 1), min(4, r + 1)}: p = s.plant_at(c, row, s.rng.choice((8, 9, 10)), s.plants[row]); s.pokes[p + 0x143, 1] = s.rng.randrange(2)
@hint("Board_UpdateHeldPacketGlow")
def glow(s):
    s.fresh(); c, r, t = may_plant(s); s.calm(s.rng.choice((0, 0, 43, 43))); s.set(s.app, {0x868: s.board}); s.on_square(max(0, min(8, c)), max(0, min(4, r)))
    if s.chance(.5): s.square(max(0, min(8, c)), max(0, min(4, r)), t)
    if s.chance(.6): [s.set(p, {0x28: (c + 3) % 9}) for p in s.plants]; s.set(s.board, {0x138: 0}); s.set(s.board, {0x5564: 0}); s.set(s.board, {0x180 + 24 * k + 4 * i: 1 for k in range(9) for i in range(6)}); t = s.rng.choice((0, 3, 1, 40))
    s.set(s.hand, {0x30: s.rng.choice((1, 1, 1, 16, 16, 16, 0)), 0x28: t, 0x2C: -1}); s.set(s.user, {0x37C: 4, 0x38C: 0, 0x390: 0}); s.set(s.user, {0x38C + 0x58 * i: s.rng.choice((2, 0)) if i == 0 else 0 for i in range(4)})
    if s.now(s.app + 0x918) == 43: s.set(s.board, {0x5564: s.rng.choice((6, 7, 8))}); s.set(s.garden, {8: s.rng.choice((0, 0, 3))}); s.point(s.rng.randrange(0, 800), s.rng.randrange(60, 600))
@hint("Board_PickRow", "Board_RowAllowed")
def rows(s):
    s.fresh(); s.mode(0, 0, 0, 38, 38, 38, 31, 26, 21, 12, 13); kind = s.rng.choice((0, 0, 2, 11, 11, 12, 13, 13, 14, 8, 23, 32)); s.give("type", kind); s.give("kind", kind); s.give("row", s.rng.randrange(6)); s.set(s.board, {0x5F0 + 4 * i: s.rng.choice((0, 1, 1, 2, 2, 3)) for i in range(6)}); wave = s.rng.choice((2, 3, 4, 5, 6, 9)); s.set(s.board, {0x5594: wave, 0x557C: 20, 0x63C: s.rng.choice((0, 50))}); s.set(s.board, {0x608 + 4 * i: wave - s.rng.choice((1, 2, 2, 3, 9)) for i in range(6)}); s.set(s.challenge, {0x6C: s.rng.choice((0, 0, 1))})
@hint("Board_PrepareWaves")
def prepare(s): s.fresh(); s.level(2, 2, 1, 12, 9); s.set(s.user, {0x58: s.rng.choice((0, 0, 1))})
@hint("Zombie_UpdateType25")
def boss(s):
    """Each thing the boss does, at the moment something of it happens."""
    s.fresh(); z = s.arg("zombie") or s.arg("boss"); a = s.rng.choice(s.b.places["Animation*"]); other = s.rng.choice([q for q in s.b.places["Animation*"] if q != a]); state, times = s.rng.choice(((0x4E, (.5,)), (0x4F, (.5,)), (0x4F, (.5,)), (0x4F, (.5,)), (0x50, (.6,)), (0x51, (.5, .55)), (0x52, (.4,)), (0x53, (.5,)), (0x54, (.5,)), (0x55, (.65,)), (0x56, (.37, .55)), (0x56, (.37, .55)), (0x57, (.5,)), (0x58, (.5,)), (0x59, (.37, .42)), (0x5A, (.23, .48, .8)))); t = s.rng.choice(times)
    s.set(a, {4: t + .01, 0x94: t - .01, 8: 12.0, 0x5C: s.rng.choice((0, 0, 1))}); s.set(a, {0x60: s.m.u32(s.app + 0x940) and s.m.u32(s.m.u32(s.app + 0x940) + 8)}); s.set(z, {0: s.app, 4: s.board, 0x24: 25, 0x28: state, 0x118: s.m.u32(a + 0x9C), 0x144: s.m.u32(other + 0x9C), 0xB4: 0, 0x68: s.rng.choice((0, 0, 0, 5)), 0xC8: s.rng.choice((4000, 9000, 25000, 1)), 0xCC: 40000}); s.set(z, {0x114: s.rng.choice((0, 0, 1, 5)), 0x134: s.rng.choice((0, 1, 5)), 0x138: s.rng.choice((0, 1, 5, 5)), 0x13C: s.rng.choice((0, 1, 5)), 0x130: s.rng.choice((0, 1, 2)), 0x12C: s.rng.randrange(3)})
    if state == 0x4F and s.chance(.4): s.set(z, {0x134: 5, 0x138: 5, 0x13C: 5, 0x68: 0, 0xC8: 40000, 0x12C: 0})
    s.set(s.app, {0x91C: 3 if s.chance(.8) else 2, 0x918: s.rng.choice((0, 0, 31, 62))}); s.set(s.m.u32(0x731C90), {0x34 * i + 4: s.rng.choice((0.0, 5.0)) for i in (39, 40, 41)}); s.pokes[s.app + 0x9E5, 1] = int(s.chance(.1))
@hint("GridItem_DrawBrain", "GridItem_DrawCrater")
def drawn_things(s): s.fresh(); g = s.arg("item") or s.arg("brain") or s.arg("crater"); s.set(g, {0x4C: s.rng.choice((-5, 0, 10, 40)), 0x18: s.rng.choice((0, 5, 25, 100, 9000)), 0x10: s.rng.randrange(9), 0x14: s.rng.randrange(6)}); s.set(s.board, {0x5564: s.rng.randrange(6)})
@hint("Board_FreeFinished")
def finished(s): s.fresh(); [s.set(z, {0x110: s.m.u32(s.rng.choice(s.b.places["Attachment*"]) + 0x308), 0x24: s.rng.choice((0, 2))}) or s.pokes.__setitem__((z + 0xEC, 1), 1) for z in s.rng.sample(s.zombies, 2)]; [s.set(p, {0x7C: s.m.u32(s.rng.choice(s.b.places["Attachment*"]) + 0x308)}) or s.pokes.__setitem__((p + 0x50, 1), 1) for p in s.b.places["Projectile*"][:2]]
@hint("Board_SetScene")
def scene(s): s.fresh(); s.set(s.app, {0x868: s.rng.choice((s.board, s.board, 0))}); s.mode(*range(0, 74)); s.set(s.board, {0x5564: 6}); s.level(*range(1, 51), 15, 15, 15, 11, 12) if s.chance(.5) else None; s.set(s.user, {0x58: s.rng.choice((0, 0, 1))})
@hint("Board_StartLevel")
def start_level(s):
    s.fresh(); s.set(s.board, {0x5564: 6}); s.set(s.app, {0x868: s.rng.choice((s.board, s.board, s.board, s.board, 0))}); s.set(s.user, {0x58: s.rng.choice((0, 0, 1))}); mode, level = s.turn([(k, 0) for k in (*range(61, 71), 18, 20, 21, 23, 24, 30, 31, 41, 42, 43, 47, 50, 73)] + [(0, k) for k in (1, 5, 10, 12, 15, 31, 32, 35, 37, 38, 40, 41, 50)] + [(-1, 0)] * 8)
    s.level(level) if level else s.mode(mode) if mode > 0 else s.mode(*range(0, 73))
@hint("Boss_Defeated")
def beaten(s): s.fresh(); [s.set(z, {0x28: s.rng.choice((0, 1, 2, 3))}) for z in s.zombies if s.m.u32(z + 0x24) != 25]; s.set(s.arg("boss"), {0x6C: s.rng.choice((0, 0, 0, -2, -3)), 0xB4: s.rng.choice((0, 5)), 0xAC: s.rng.choice((0, 5))}); s.set(s.arg("boss"), {0x140: s.m.u32(s.rng.choice(s.b.places["Animation*"]) + 0x9C) ^ s.rng.choice((0, 0x10000, 0xFFFF))}) if s.chance(.6) else None
@hint("GridItem_UpdateRake")
def rake(s):
    s.fresh(); g = s.arg("rake"); a = s.rng.choice(s.b.places["Animation*"]); s.set(g, {8: 11, 0xC: s.rng.choice((26, 27, 26, 27, 28, 28, 28)), 0x10: 3, 0x14: s.rng.randrange(5), 0: s.app, 4: s.board, 0x34: s.m.u32(a + 0x9C), 0x18: s.rng.choice((0, 1, 50))}); t = s.rng.choice((.8, .8, .5)); s.set(a, {4: t + .01, 0x94: t - .01, 8: 12.0, 0x1C: 10}); s.set(s.m.u32(0x731C90), {0x34 * i + 4: 5.0 for i in range(46, 50)}) if s.chance(.5) else None
    for z in s.rng.sample(s.zombies, 4): x = 40 + 80 * 3 + s.rng.randrange(-60, 60); s.set(z, {0x1C: s.now(g + 0x14), 8: x, 0x2C: float(x), 0x28: 0})
@hint("GridItem_UpdateVaseLight")
def light(s): s.fresh(); g = s.arg("vase"); s.pokes[s.app + 0x915, 1] = 1; s.pokes[s.m.u32(s.app + 0x320) + 0x12C, 1] = int(s.chance(.8)); s.set(g, {0x4C: s.rng.choice((0, 49, 50, 51))}); s.pokes[g + 0x48, 1] = s.rng.randrange(2)
@hint("GridItem_Draw")
def with_particles(s): s.fresh(); g = s.arg("item"); s.set(g, {8: s.rng.choice((1, 2, 3, 7, 11, 12)), 0x38: s.m.u32(s.rng.choice(s.b.places["Particles*"]) + 0x28), 0x34: s.m.u32(s.rng.choice(s.b.places["Animation*"]) + 0x9C) if s.chance(.5) else 0})
@hint("Board_CheatDance", "Board_FindPlantNearPointer")
def beans(s):
    s.fresh(); c, r = s.rng.randrange(9), s.rng.randrange(5); s.calm(); p = s.plant_at(c, r, s.rng.choice((35, 35, 30)), alone=False); s.point(40 + 80 * c + 40 + s.rng.randrange(-30, 30), 80 + 100 * r + s.rng.randrange(-20, 60)); s.give("on", s.rng.randrange(2))
@hint("Board_CanPlantAt")
def may_plant(s):
    if s.chance(.2): return special_square(s)
    s.fresh(); s.calm(s.rng.choice(s.PLANTING)); t = s.rng.choice(s.TYPES); c, r = s.rng.choice((-1, 9, *range(9), *range(9))), s.rng.choice((-1, 6, *range(6), *range(6), *range(6))); s.give("column", c); s.give("row", r); s.give("type", t); s.set(s.app, {0x868: s.board})
    s.square(max(0, min(8, c)), max(0, min(5, r)), t); s.set(s.board, {0x138: 0}) if s.chance(.6) else None; s.pokes[s.app + 0x934, 1] = int(s.chance(.2)); s.set(s.garden, {8: s.rng.choice((0, 3))})
    if s.now(s.app + 0x918) == 0: s.level(s.rng.choice((5, 12, 12, 12, 50)))
    return max(0, min(8, c)), max(0, min(5, r)), t
def special_square(s):
    """The few squares on which only one thing decides."""
    s.fresh(); c, r = s.rng.randrange(8), s.rng.randrange(5); bare(s, c, r); p, q = s.rng.sample(s.plants, 2); way = s.turn(range(11)); hurt = {0x40: 100, 0x44: 4000}; bungee = {0x134: s.rng.choice((1, 1, 0))}; water = {0x180 + 24 * c + 4 * r: 3}
    if way == 0: t = 33; s.plant_at(c, r, 30, p)
    elif way == 1: t = 30; s.plant_at(c, r, 43, p); s.set(s.board, water)
    elif way == 2: t = 43; s.plant_at(c, r, 16, p); s.set(p, bungee); s.set(s.board, water)
    elif way == 3: t = s.rng.choice((40, 41, 42, 44, 45, 46)); s.plant_at(c, r, {40: 7, 41: 1, 42: 10, 44: 39, 45: 31, 46: 21}[t], p); s.set(p, bungee)
    elif way == 4: t = s.rng.choice((3, 23, 30)); s.plant_at(c, r, t, p); s.set(p, hurt | bungee)
    elif way == 5: t = 43; s.set(s.board, water); s.pokes[s.app + 0x934, 1] = 1
    elif way == 6: t = 47; s.pokes[s.app + 0x934, 1] = 1; s.plant_at(c, r, 34, p) if s.chance(.5) else None; s.plant_at(c + 1, r, 0, q) if s.chance(.3) else None  # the cannon where anything may be planted
    elif way == 9: t = 30; s.plant_at(c, r, 47, p)
    elif way == 10: t = 4; s.plant_at(c, r, 16, p); s.set(s.board, water)
    elif way == 7: t = 30; s.plant_at(c, r, 30, p); s.set(p, hurt); s.copies(p)
    else: t = s.rng.choice((16, 4, 0)); s.set(s.app, {0x918: 43}); s.set(s.garden, {8: s.rng.choice((3, 3, 0))}); s.set(s.board, {0x5564: s.rng.choice((6, 7, 8))})
    s.give("column", c); s.give("row", r); s.give("type", t); return c, r, t
@hint("Board_ClickWithPlant")
def click_with_plant(s):
    c, r, t = may_plant(s); t = t if t < 49 else 0; mode = s.rng.choice((0, 0, 0, 0, 0, 0, 27, 27, 33, 17, 21, 22, 43, 30, 62)); s.set(s.app, {0x918: mode}); s.message()
    if s.chance(.5):  # it can stand there: what it grows out of is there, or itself half eaten
        t = s.rng.choice((40, 41, 42, 42, 43, 44, 45, 46, 47, 47, 3, 23, 30, 0, 1)); base = {40: 7, 41: 1, 42: 10, 44: 39, 45: 31, 46: 21, 47: 34, 3: 3, 23: 23, 30: 30, 43: 16}.get(t); mode = s.rng.choice((0, 0, 27, 27, 27, 21)); s.set(s.app, {0x918: mode}); c = min(c, 7); s.pokes[s.app + 0x934, 1] = 0
        for q in s.plants: s.set(q, {0x28: 8})
        for g in s.items: s.set(g, {8: 7, 0x10: 8})
        for i in range(6): s.set(s.board, {0x180 + 24 * c + 4 * i: 1, 0x5F0 + 4 * i: 1, 0x63C + 4 * i: 0})
        s.set(s.board, {0x5564: 0, 0x138: 0}); s.set(s.user, {0x1EC + 4 * 29: 1, 0x50: 12}); s.level(12) if mode == 0 else None; plants = s.rng.sample(s.plants, 5); rows = [r, r, (r + 1) % 5, r, r] if t != 47 else [r, r, (r + 1) % 5, r, r]
        if t == 43: s.set(s.board, {0x5564: 2}); s.set(s.board, {0x5F8: 2, 0x5FC: 2}); r = s.rng.choice((2, 3)); s.set(s.board, {0x180 + 24 * c + 8: 3, 0x180 + 24 * c + 12: 3}); rows = [r] * 5
        if base is not None: s.plant_at(c, rows[0], base, plants[0], alone=False); s.plant_at(c, rows[2], base, plants[2], alone=False) if t in (3, 23, 30) else None
        if t == 47: s.plant_at(c + 1, r, 34, plants[1], alone=False)
        for q in plants: s.set(q, {0x40: 100, 0x44: 4000, 0x130: s.rng.choice((0, 30))}); s.pokes[q + 0x143, 1] = s.rng.randrange(2)
    s.set(s.hand, {0x30: s.rng.choice((1, 1, 1, 1, 2, 2, 3, 5)), 0x28: t, 0x2C: -1 if t != 48 else s.rng.randrange(8), 0x24: s.rng.randrange(6), 0x38: s.m.u32(s.rng.choice(s.plants) + 0x148)}); s.on_square(c, r); s.give("button", s.rng.choice((1, 1, 1, 1, 1, 1, -1, 0))); s.set(s.bank, {0x24: 6}); [s.set(s.bank + 0x28 + 0x50 * i, {0x34: t if i != 1 else 1}) for i in range(6)]
    s.pokes.update({(s.board + 0x55C0 + i, 1): int(shown) for shown in (s.chance(.4),) for i in range(68)}); s.set(s.board, {0x559C: s.rng.choice((0, 0, 0, 2, 6, 6, 10, 10)), 0x5578: s.rng.choice((9000, 9000, 50))})
    if s.chance(.12): s.level(41, 41, 45); s.set(s.board, {0x5564: 4}); s.set(s.user, {0x58: 0})
    if mode == 43: s.set(s.garden, {8: s.rng.choice((3, 3, 0))}); [s.set(p, {0x28: (c + 3) % 9}) for p in s.plants]; s.set(s.board, {0x138: 0})
    if s.now(s.board + 0x559C): [s.set(p, {0x24: s.rng.choice((1, 1, 0))}) for p in s.rng.sample(s.plants, s.rng.randrange(6))]; s.set(s.hand, {0x28: 1}); s.set(s.board, {0xD4: s.rng.choice((1, 2, 9))})
    way = s.rng.random()
    if way < .4: refused(s)
    elif way < .6: lessons(s)
    elif way < .7: woken(s)
    elif way < .78: s.give("button", -1); s.set(s.m.u32(0x731C90), {0x1D8: s.rng.choice((5.0, 5.0, 0.0))}); s.pokes[s.app + 0x9E5, 1] = 0
def bare(s, c, r):
    """A square with nothing on it, in a level that goes on."""
    s.calm(0); s.level(12); s.set(s.user, {0x58: 0, 0x1EC + 4 * 29: 1}); s.set(s.app, {0x868: s.board}); s.pokes[s.app + 0x934, 1] = 0; [s.set(q, {0x28: (c + 4) % 9, 0x134: 0, 0x138: -1}) for q in s.plants]; [s.set(g, {8: 7, 0x10: (c + 4) % 9}) for g in s.items]
    s.set(s.board, {0x138: 4, 0x5564: 0, 0x559C: 0, 0x5578: 9000} | {0x180 + 24 * c + 4 * i: 1 for i in range(6)} | {0x5F0 + 4 * i: 1 for i in range(6)} | {0x63C + 4 * i: 0 for i in range(6)}); s.on_square(c, r); s.give("button", 1)
def refused(s):
    """Every reason for which a plant may not stand somewhere, with the advice for it told before or not."""
    c, r = s.rng.randrange(9), s.rng.randrange(4); bare(s, c, r); why, t = s.turn([(2, 11), *((k, t) for t in (16, 19, 24) for k in (3, 1)), (4, 4), (7, 0), *((8, t) for t in range(40, 48)), (6, 0), (5, 0), (9, 0), (10, 0), (10, 1), (11, 0), (11, 4), (12, 0), (13, 0), (14, 0), (14, 1), (14, 2)]); p, q = s.rng.sample(s.plants, 2); s.pokes.update({(s.board + 0x55C0 + i, 1): int(shown) for shown in (s.chance(.5),) for i in range(68)})
    if why == 1: s.set(s.board, {0x180 + 24 * c + 4 * r: 3, 0x5564: 2}); s.plant_at(c, r, 0, p)
    elif why == 4: s.plant_at(c, r, 16, p); s.set(s.board, {0x180 + 24 * c + 4 * r: 3})
    elif why == 5: s.set(s.board, {0x5564: 4}); s.level(41, 45, 42); s.set(s.user, {0x58: s.rng.randrange(2)})
    elif why == 6: s.mode(36, 40, 22); t = s.rng.choice((1, 2, 5))
    elif why == 14:  # a level of nuts, with the lesson about the shovel or not: covers, and the cannon over two of its plants
        c = s.rng.randrange(0, 2); s.mode(33, 17); s.set(s.board, {0x559C: s.rng.choice((0, 15, 16))}); t = (30, 47, s.rng.choice((30, 47, 0)))[t]; s.on_square(c, r); s.set(s.board, {0x559C: 0}) if t == 47 and s.chance(.5) else None; s.pokes[s.app + 0x934, 1] = s.rng.randrange(2)
        if t == 47: s.plant_at(c, r, 34, p); s.plant_at(c + 1, r, 34, q); s.pokes[s.app + 0x934, 1] = int(s.now(s.board + 0x559C) == 0)
        elif s.chance(.6): s.plant_at(c, r, 30, p); s.set(p, {0x40: 100, 0x44: 4000})
    elif why == 7: c = s.rng.randrange(3, 9); s.mode(17, 33); t = 3; s.on_square(c, r)
    elif why == 9: s.set(s.items[0], {8: 1, 0x10: c, 0x14: r})
    elif why == 10: s.set(s.items[0], {8: 2, 0x10: c, 0x14: r}); s.set(s.board, {0x180 + 24 * c + 4 * r: 3 if t else 1, 0x5564: 2}); t = 0
    elif why == 11: s.set(s.board, {0x180 + 24 * c + 4 * r: 3, 0x5564: 2})
    elif why == 12: t = s.rng.choice((21, 46)); s.set(s.board, {0x180 + 24 * c + 4 * r: 3, 0x5564: 2}) if s.chance(.5) else s.plant_at(c, r, 33, p)
    elif why == 13: t = 35
    if s.now(s.board + 0x5564) == 2: s.on_square(c, r)
    s.set(s.hand, {0x30: s.rng.choice((1, 1, 1, 2, 3)), 0x28: t, 0x2C: -1})
def woken(s):
    """A plant of the day grows out of one that sleeps or does not."""
    c, r = s.rng.randrange(9), s.rng.randrange(5); bare(s, c, r); way = s.turn(range(4))
    if way == 1: s.set(s.board, {0x180 + 24 * c + 4 * r: 3, 0x5564: 2}); s.on_square(c, r); s.pokes[s.app + 0x934, 1] = 1; s.set(s.hand, {0x30: 1, 0x28: 43, 0x2C: -1, 0x24: 0}); return  # a cat-tail on bare water
    if way == 2:  # in the level of columns: covers, worn down in every row
        kind = s.rng.choice((30, 30, 3, 23, 23)); s.set(s.app, {0x918: 27}); s.set(s.hand, {0x30: 1, 0x28: kind, 0x2C: -1, 0x24: 0})
        for row, q in enumerate(s.plants[:5]): s.plant_at(c, row, kind, q, alone=False); s.set(q, {0x40: 100, 0x44: 4000})
        return
    p = s.plant_at(c, r, 10); s.pokes[p + 0x143, 1] = s.rng.randrange(2); s.set(p, {0x130: s.rng.choice((0, 30))}); s.set(s.hand, {0x30: 1, 0x28: 42, 0x2C: -1, 0x24: 0})
def lessons(s):
    """The lessons about sunflowers and about the lawn, with one, two or three of them standing."""
    c, r = s.rng.randrange(9), s.rng.randrange(5); bare(s, c, r); lesson = s.turn((2, 6, 6, 10, 10, 6, 10)); n = {2: 0, 6: 1, 10: 2}[lesson] if s.chance(.8) else s.rng.randrange(4); s.message(); s.known_text(0x6EC540 if lesson == 6 else 0x6EC55C, s.rng.choice(("Short", "Rather longer than that is"))); s.set(s.bank + 0x78, {0x34: 1, 0x24: 0}); [s.set(q, {0x24: 1 if i < n else 0}) for i, q in enumerate(s.plants)]; s.set(s.board, {0x559C: lesson}); s.set(s.hand, {0x30: 1, 0x28: s.rng.choice((1, 1, 1, 1, 1, 0)), 0x2C: -1, 0x24: 0}); s.level(1, 2, 2); s.pokes[s.board + 0x55FC, 1] = int(s.chance(.4)); s.pokes.update({(s.b.desk.long, 4): s.rng.randrange(2)} if getattr(s.b, "desk", None) else {})
    if lesson == 2: s.set(s.board, {0xD4: s.rng.choice((0, 0, 1, 9))}); [s.pokes.__setitem__((q + 0x141, 1), 1) for q in s.plants]
@hint("Board_TypedCheat")
def typed(s): s.message()
@hint("Board_UpdateToolTip")
def tool_tip(s):
    hit_test(s) if s.chance(.3) else s.fresh() or garden_tools(s) if s.chance(.35) else over_packet_calm(s); s.set(s.app, {0x868: s.board, 0x91C: 3}); s.pokes[s.keys + 0x104, 1] = 1; s.pokes[s.board + 0x17C, 1] = 0; s.set(s.board, {0x5760: 0}); s.answer("app dialogs", 0)
    if s.now(s.app + 0x918) not in (20, 24): [s.set(s.bank + 0x28 + 0x50 * i, {0x34: 0}) for i in range(10) if 49 <= s.now(s.bank + 0x5C + 0x50 * i) < 56 or s.now(s.bank + 0x5C + 0x50 * i) > 74]
    s.pokes[s.app + 0x53E, 1] = 1; s.set(s.board, {0x16C: s.m.u32(s.board + 0x16C)})
    if s.chance(.25):  # the plants are being chosen
        s.set(s.app, {0x91C: 2, 0x874: s.b.desk.chooser}); z = s.rng.choice(s.zombies); [s.set(o, {0x2C: 2000.0, 8: 2000}) for o in s.zombies if o != z]; [s.pokes.__setitem__((s.m.u32(s.b.desk.chooser + at) + 0x20, 1), 0) for at in (0xA8, 0xAC, 0xB8)]; [s.pokes.__setitem__((s.m.u32(s.b.desk.chooser + at) + 0x105, 1), s.rng.randrange(2)) for at in (0xA8, 0xAC, 0xB8)]; s.set(z, {8: 500, 12: 200, 0x2C: 500.0, 0x30: 200.0, 0x6C: s.rng.choice((-2, -2, -2, 0)), 0x24: s.rng.choice((0, 20, 2, 32)), 0x28: 0}); intro = s.m.u32(s.board + 0x174); s.pokes[intro + 0x2C, 1] = 1; x, y = 500, 200; s.point(x + 50, y + 60)
        for at in (0xA8, 0xAC, 0xB8):  # a button of the chooser under the pointer
            if s.chance(.12): s.set(s.m.u32(s.b.desk.chooser + at), {0x20: 1, 0x22: 0, 0x105: 0}, 1)
        s.level(5, 12, 40, 49); s.set(s.user, {0x58: s.rng.choice((0, 0, 1))})
        if s.chance(.2): s.set(s.bank, {0x10: 600, 0x14: 90}); s.point(s.m.i32(s.bank + 8) + 20 - s.m.i32(s.board + 0x40), s.m.i32(s.bank + 12) + 20 - s.m.i32(s.board + 0x44))
        if s.chance(.3): x = s.rng.choice((10, 60)); s.set(z, {8: x, 0x2C: float(x)}); s.point(x + 50, y + 60)
    if s.chance(.15): s.rng.choice((lambda: s.set(s.app, {0x91C: 4}), lambda: s.pokes.__setitem__((s.app + 0x53E, 1), 0), lambda: s.set(s.board, {0x5760: 5}), lambda: s.answer("app dialogs", 1), lambda: s.pokes.__setitem__((s.m.u32(s.board + 0x174) + 0x2C, 1), 0)))()
def over_packet_calm(s):
    s.fresh(); s.calm(s.rng.choice((0, 0, 0, 0, 20, 24, 18, 11, 27, 38))); over_packet(s); p = [s.bank + 0x28 + 0x50 * i for i in range(6)]; t = s.rng.choice((0, 3, 40, 41, 42, 43, 44, 45, 46, 47, 40, 41, 42, 43, 44, 45, 46, 47, 48, *range(56, 75), *range(56, 75))); t = s.rng.choice((7, 10, 23, 54, 55, 0)) if s.now(s.app + 0x918) in (20, 24) else t; s.set(s.hand, {0x30: 0})
    [s.set(q, {0x34: t, 0x38: s.rng.choice((-1, 40, 44, 0)) if t == 48 else -1}) or s.pokes.__setitem__((q + 0x48, 1), int(s.chance(.8))) for q in p]; s.set(s.board, {0x5578: s.rng.choice((9000, 9000, 9000, 0))}); s.pokes[s.app + 0x934, 1] = int(s.chance(.1))
    if s.chance(.25): s.level(10, 20, 30, 12); s.set(s.board, {0x5578: 0}); [s.pokes.__setitem__((q + 0x48, 1), 1) for q in p]
    if t >= 40 and t < 48 and s.chance(.3): [s.set(q, {0x24: 0}) for q in s.plants]; [s.pokes.__setitem__((q + 0x48, 1), 1) for q in p]; s.set(s.board, {0x5578: 9000})
    elif t >= 40 and t < 48 and s.chance(.4): [s.set(q, {0x24: {40: 7, 41: 1, 42: 10, 43: 16, 44: 39, 45: 31, 46: 21, 47: 34}[t], 0x1C: 1, 0x28: i % 9}) for i, q in enumerate(s.plants)]; [s.pokes.__setitem__((q + 0x48, 1), 1) for q in p]; s.set(s.board, {0x5578: 9000})
@hint("Board_ApplyCheatLooks")
def dialogs(s): s.fresh(); s.windows()
@hint("Board_Update")
def update_all(s):
    s.fresh(); s.windows(); s.calm(s.rng.choice((0, 0, 0, 1, 43, 51, 71))); s.set(s.board, {0x5564: s.rng.choice((0, 2, 2, 3)) if s.now(s.app + 0x918) != 43 else 6, 0x5630: 0, 0x55B4: 3000, 0x55B8: 3000, 0x5558: s.rng.choice((0, 1, 5)), 0x576C: s.rng.choice((0, 5)), 0x5590: s.rng.choice((0, 5)), 0x560C: s.rng.choice((0, 5)), 0x5760: s.rng.choice((0, 0, 0, 5)), 0x5638: s.rng.choice((0, 5)), 0x5588: s.rng.choice((0, 5)), 0x561C: s.rng.choice((0, 0, 50)), 0x55A8: 0}); s.pokes[s.board + 0x17C, 1] = int(s.chance(.15))
    if s.now(s.app + 0x918) in (51, 0): s.level(35) if s.chance(.3) else None; s.set(s.app, {0x964: s.rng.choice((0, 0, 3))})
    s.pokes[s.m.u32(s.board + 0x160) + 0x105, 1] = s.rng.randrange(2); s.set(s.app, {0x91C: s.rng.choice((3, 3, 3, 4, 2))})
    if s.chance(.12): s.set(s.app, {0x918: 1, 0x91C: 2}); s.set(s.challenge, {0x6C: 2}); s.set(s.board, {0x5760: 0}); s.pokes[s.board + 0x17C, 1] = 0
    if s.chance(.3): s.start_button(0, 0, 0)
@hint("Board_DrawPlantPreview")
def preview(s):
    if s.chance(.2): s.set(s.hand, {0x30: 1, 0x28: 0x49, 0x2C: -1})
@hint("Board_DrawTop")
def vase_next(s):
    if s.chance(.5): s.set(s.app, {0x868: s.board, 0x918: s.rng.choice((51, 55, 60)), 0x91C: 3, 0x964: s.rng.choice((3, 3, 0))}); s.set(s.board, {0x561C: 50})
@hint("Board_PlantingEffects")
def nobody_planted(s): s.give("plant", 0) if s.chance(.1) else None
def case(b, pokes, name, places, args, regs, stack, exact, rng):
    if name in HINTS and (rng.random() < .65 or name == "Board_UpdateToolTip"): HINTS[name](Scene(b, pokes, places, args, regs, stack, exact, rng))
