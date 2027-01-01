#!/usr/bin/env python3
"""For tools/emutest.py: states of the garden and of the special modes that a single function needs and that chance hardly ever makes.

hint() is called last for a case of a function of game/garden_*.cpp or game/mode_*.cpp. It only sets fields to what they are in the game; nothing here
changes what is compared.
"""
import re, struct
LONG = ("Beghouled_Update", "Beghouled_NewBoard", "Challenge_InitLevel", "Challenge_PlacePuzzlePlants")  # they take the emulator more steps than others
NOW = 0x01D00000 * 2 ** 32 // 10 ** 7 - 11644473600  # the clock of the emulator, in seconds since 1970
f32 = lambda v: struct.unpack("<I", struct.pack("<f", v))[0]
WATER, FOOD, SPRAY, MUSIC = 1, 2, 3, 4
class Case:
    """A case to work on: plain names for the places in the level."""
    def __init__(self, b, pokes, args, give, rng):
        m = self.m = b.m; self.b, self.pokes, self.args, self.give, self.rng = b, pokes, args, give, rng
        self.board, self.app, self.user, self.garden = m.board, m.app, m.user, m.garden; self.challenge = b.places["Challenge*"][0]
        self.hand, self.message, self.bank, self.intro = (b.places[k][0] for k in ("Hand*", "Message*", "Bank*", "Intro*")); self.plants, self.zombies, self.items, self.coins = (b.places[k] for k in ("Plant*", "Zombie*", "GridItem*", "Coin*"))
        self.desk = getattr(b, "desk", None)
    def put(self, at, *values):
        for i, v in enumerate(values): self.pokes[at + 4 * i, 4] = f32(v) if isinstance(v, float) else v & 0xFFFFFFFF
    def byte(self, at, v): self.pokes[at, 1] = v
    def now(self, at): return self.pokes.get((at, 4), self.m.u32(at))
    def chance(self, p): return self.rng.random() < p
    def one(self, *x): return self.rng.choice(x)
    def mode(self, *modes): self.put(self.app + 0x918, self.one(*modes))
    def answer(self, name, *values): self.put(self.desk.answers[name], self.one(*values))
    def plays(self): self.byte(self.board + 0x5624, 0); self.put(self.board + 0x561C, 0); self.put(self.board + 0x5618, -1)  # not won, no next round, not fading
    def draw(self, *values):  # the next random numbers, as they lie in the generator before it mixes them
        i = self.m.u32(0x7E2E00 + 0x9C0); [self.put(0x7E2E00 + 4 * (i + k), v) for k, v in enumerate(values) if i + k < 624]
    def animation(self, ident): return self.m.u32(self.m.u32(self.m.u32(self.app + 0x940) + 8)) + 0xA0 * (ident & 0xFFFF)
    def alive(self, item, kind):
        """A thing on the lawn of this kind, with an animation of its own."""
        a = self.one(*self.b.places["Animation*"]); self.put(item + 8, kind); self.put(item + 0x34, self.m.u32(a + 0x9C)); self.byte(item + 0x20, 0); return a
    def pot(self, i): return self.user + 0x388 + 0x58 * i
    def wants(self, i, need):
        """Player's pot i asks for this."""
        p = self.pot(i); self.put(self.user + 0x37C, 4); self.put(p, self.one(1, 38, 3)); self.put(p + 4, 0); self.put(p + 0x24, 3 if need > FOOD else 1); self.put(p + 0x28, 0 if need == WATER else 5, 5, need if need > FOOD else 0)
        for at, ago in ((0x18, 1000), (0x38, 40000000), (0x40, 40000000), (0x48, 40000000)): self.put(p + at, NOW - ago, 0)
    def in_garden(self, shown=None):
        """The garden's own mode, one of its three scenes, plants in pots of the player's on its places."""
        shown = self.one(0, 1, 3) if shown is None else shown; self.mode(43); self.put(self.garden + 8, shown); self.put(self.board + 0x5564, {0: 7, 1: 6, 3: 8}[shown]); self.plays()
    def place(self, plant, column, row=0): self.put(plant + 0x28, column); self.put(plant + 0x1C, row); self.byte(plant + 0x141, 0); self.byte(plant + 0x142, 0); self.byte(plant + 0x144, 1)

def pools_whole(c):
    """The lists of effects, plants and so on stay lists: their blocks, sizes and next free places are not made up."""
    effects = c.m.u32(c.app + 0x940); heads = [c.m.u32(effects + 4 * i) for i in range(4)] + [c.board + at for at in (0xA8, 0xC4, 0xE0, 0xFC, 0x118, 0x134)]
    whole = {h + at for h in heads for at in ((0, 4, 8, 0xC, 0x14) if h < c.board or h > c.board + 0x200 else (0, 0xC))} | {c.app + 0x940, c.garden, c.challenge, c.challenge + 4, *(effects + 4 * i for i in range(4))}
    table = c.m.u32(c.app); whole |= {c.app, *range(table, table + 0x1B8, 4), *(x + at for kind in ("Plant*", "Zombie*", "GridItem*", "Coin*", "Projectile*", "Mower*") for x in c.b.places[kind] for at in (0, 4))}  # nor the program's own functions
    for k in [k for k in c.pokes if k[0] in whole]: del c.pokes[k]
def sounds_there(c):
    """At the desk only six sounds have samples; the game has them for all."""
    kinds, number = c.desk.kinds, c.m.u32(c.desk.kinds + 8)
    for k in range(6, 0x70): c.put(kinds + 0x34 * k + 8, number); c.put(kinds + 0x34 * k + 4, c.one(0, 0.0, 10.0))

def garden(c, name):
    rng, put = c.rng, c.put; pots = [0, 1, 2, 3]
    if c.chance(.1): c.byte(c.app + 0x9E5, 0)
    if name == "ZenGarden_CreatePlant":
        c.give("number", c.one(*pots)); [put(c.pot(i) + 0x24, c.one(1, 2, 3)) for i in pots]; [put(c.pot(i), c.one(16, 19, 24, 43, 1)) for i in pots]; c.in_garden(c.one(1, 1, 3, 3, 0)); c.chance(.2) and put(c.app + 0x940, 0)
    elif name == "ZenGarden_PlacePot":
        c.in_garden(0); c.answer("app dialog?", 0, c.desk.dialog)
    elif name == "ZenGarden_LessonPickCan":
        c.in_garden()
        for at in range(0x1EC, 0x1EC + 4 * 30, 4): put(c.user + at, c.one(1, 1001, 1001, 1001))
    elif name in ("ZenGarden_ClickDave", "ZenGarden_Click", "ZenGarden_Update"):
        c.in_garden(); c.answer("app dialog?", 0, 0, c.desk.dialog) if name == "ZenGarden_ClickDave" else c.answer("app dialog?", 0)
        if c.chance(.5): put(c.app + 0x970, c.one(-1, 2102, 2104, 2100))
        if name == "ZenGarden_ClickDave": put(c.desk.question, c.one(0, 0, 0, c.desk.dialog)); put(c.app + 0x970, c.one(2102, 2102, 2104, 2100, 2101, -1)); put(c.user + 0x37C, c.one(0, 0, 3))
        if name == "ZenGarden_Click":
            holds = c.one(0, 3, 14, 14, 3); put(c.hand + 0x30, holds); put(c.user + 0x238, c.one(1, 1, 1, 0)); put(c.user + 0x37C, 4); [put(c.pot(i) + 4, 2 if c.chance(.2) else 0) for i in pots]
            put(c.hand + 0x38, c.one(0, *(c.m.u32(q + 0x148) for q in c.plants[:6]))); c.give("x", c.one(*range(0, 800, 10))); c.give("y", rng.randrange(-10, 90)); c.give("clicks", c.one(1, 1, -1, -2)); c.chance(.1) and c.mode(50); put(c.b.scratch + 4, 0) if c.chance(.3) else None
            for at in range(0x1EC, 0x1EC + 4 * 30, 4): c.chance(.8) and put(c.user + at, c.one(1, 1001))
    elif name == "ZenGarden_PlantNeed":
        i = c.one(*pots); c.give("pot", c.pot(i)); c.wants(i, c.one(SPRAY, MUSIC, WATER)); put(c.pot(i) + 0x18, NOW - c.one(100, 90000, 200000, 40000000), 0)
    elif name == "ZenGarden_SnailThink":
        c.in_garden(); snail = c.args["snail"]; put(snail + 0x2C, *(c.now(snail + at) for at in (0x24, 0x28)))
        for coin in c.coins: c.byte(coin + 0x50, 1)
        if c.chance(.7):
            for coin in c.coins: put(coin + 0x58, c.one(1, 2, 3)); c.byte(coin + 0x38, 0); c.byte(coin + 0x50, 0)
            put(snail + 0x2C, *(c.now(c.one(*c.coins) + at) for at in (0x24, 0x28)))
        for p in c.plants: c.place(p, rng.randrange(8), 0); put(p + 0x24, c.one(35, 30, 33, 1))
    elif name == "ZenGarden_ToolAnimationDone": c.chance(.1) and put(c.app + 0x940, 0)
    elif name == "ZenGarden_UpdateSnail":
        c.in_garden(); snail = c.args["snail"]; body = c.alive(snail, 10); put(snail + 0xC, c.one(*range(0x13, 0x1A))); put(body + 0x5C, rng.randrange(3)); put(body + 8, c.one(12.0, 6.0, 0.0)); put(c.user + 0x340, NOW - c.one(-100, 0, 100, 5000, 90000)); put(c.user + 0x23C, NOW - c.one(-100, 0, 100, 5000, 90000))
        put(snail + 0x24, float(rng.randrange(50, 700)), float(c.one(300, 461, 465, 470))); put(c.hand + 0x30, c.one(0, 13)); y = c.now(snail + 0x28); put(snail + 0x2C, c.one(c.now(snail + 0x24), 0x43480000), c.one(y, y, 0x43480000)); put(snail + 0x18, c.one(0, 1, 50))
        crawler = next((a for a in c.b.places["Animation*"] if c.m.u32(a) == 0x6F), 0) or c.snail
        if crawler: put(snail + 0x34, c.m.u32(crawler + 0x9C)); put(crawler + 0x5C, rng.randrange(3)); put(crawler + 8, c.one(12.0, 6.0, 0.0))
    elif name == "ZenGarden_ToolLands":
        c.in_garden(); need = c.one(WATER, FOOD, SPRAY, MUSIC); i = c.one(*pots); c.wants(i, need); tables = {7: (0x725120, 32), 6: (0x725320, 8), 8: (0x7253A0, 8)}; first, n = tables[c.now(c.board + 0x5564)]; k = rng.randrange(n); x, y, column, row = (c.m.u32(first + 16 * k + 4 * j) for j in range(4))
        c.give("x", x + 30); c.give("y", y + 30); c.give("tool", c.one(13 + need, 13 + need, 18, c.one(14, 15, 16, 17)))
        for p in rng.sample(c.plants, c.one(1, 1, 2, 3)): c.place(p, column, row); put(p + 0x24, c.one(1, 1, 30, 33, 35)); put(p + 0x13C, i)
        if c.chance(.5): put(c.board + 0x559C, 0x1A); put(c.user + 0x224, c.one(1000, 1001)); [put(c.pot(j) + 0x24, c.one(0, 1, 3)) for j in pots if j != i]
    elif name == "ZenGarden_UseTool":
        c.in_garden(); c.give("tool", c.one(9, 10, 11, 12, 13, 13)); c.byte(c.app + 0x9E5, c.one(0, 0, 1)); put(c.user + 0x220, c.one(0, 1))
        put(c.m.u32(0x731C78) + 0x690 + 8, c.one(12.0, -12.0))  # an animation whose file has it play backwards
        for p in c.plants: c.byte(p + 0x145, c.one(0, 0, 0, 1)); put(p + 0x13C, c.one(*pots, -1))
        for g in c.items: put(g + 8, c.one(9, 10)); c.byte(g + 0x48, c.one(0, 1))
    elif name == "TreeOfWisdom_Click":
        c.mode(50); c.give("x", 390); c.give("y", 350); put(c.hand + 0x30, c.one(17, 17, 0)); put(c.user + 0x58 + 200, c.one(1, 5, 60)); c.plays()
    elif name in ("TreeOfWisdom_Grow", "TreeOfWisdom_Update"):
        c.mode(50); put(c.user + 0x58 + 200, c.one(0, 1, 4, 10, 60, 99, 99)); c.answer("achievements", 0)
        if name.endswith("Update"):
            for g in rng.sample(c.items, 2): put(c.alive(g, 9) + 0x5C, c.one(0, 1))
            if c.chance(.1): put(c.app + 0x940, 0)
            if c.chance(.2): (lambda g: (c.alive(g, 9), put(g + 0x34, 0x1234FFFF)))(c.one(*c.items))  # an animation number beyond the list
    elif name == "ZenGarden_UseHeldTool":
        c.in_garden(); c.give("tool", c.one(16, 15, 14, 9)); put(c.user + 0x37C, 4); [put(c.pot(i) + 4, 0) for i in pots]; c.chance(.3) and put(c.pot(1) + 4, 2); p = c.one(*c.plants); put(p + 0x13C, c.one(0, 1, -1)); c.give("x", c.now(p + 8) + 40); c.give("y", c.now(p + 0xC) + 40); put(c.hand + 0x30, 14)
        if c.chance(.15): put(p + 0x24, 11); put(c.app + 0x918, 0); put(c.board + 0x5564, 0)
    elif name == "ZenGarden_SellPlant":
        c.in_garden(); p = c.args["plant"]; i = c.one(*pots); put(c.user + 0x37C, 4); put(p + 0x13C, i); put(p + 0x24, c.one(51, 51, 38, 1, 30, 33, 35)); put(c.pot(i), c.one(38, 38, 1)); c.place(p, rng.randrange(9), rng.randrange(5)); put(c.app + 0x964, c.one(0, 1)); put(p + 0x138, -1); c.chance(.3) and put(c.user + 0x54, c.one(-90000, -5000, 99990))
        if c.chance(.15): put(p + 0x1C, c.one(6, 0)); put(p + 0x28, c.one(9, 0))
        if c.chance(.2): c.mode(17); put(c.board + 0x559C, c.one(15, 16, 17, 0))
        c.byte(c.app + 0x9E5, c.one(0, 1))
        [put(q + 0x13C, c.one(-1, *pots)) for q in c.plants if q != p]
    elif name == "ZenGarden_NextGarden":
        put(c.garden + 8, c.one(0, 1, 3, 0, 1, 3, 0, 1, 3, 2)); c.mode(43); put(c.board + 0x5564, c.one(6, 7, 8, 0)); [put(c.user + at, c.one(0, 1)) for at in (0x234, 0x238, 0x250, 0x258)]; c.byte(c.board + 0x55C0 + 0x41, c.one(0, 1))
        if c.chance(.3): put(c.message + 0x290, 5); put(c.message + 0x294, 50); put(c.message + 0x88, 160)
        if c.now(c.board + 0x5564) == 0: [put(g + 8, 0) for g in c.items]  # no garden: a tool would look for its place in what lies on the stack
    elif name == "ZenGarden_StartLesson": c.in_garden(0); put(c.board + 0x160, c.desk.menu_button, c.desk.buttons[0])  # the two buttons that the lesson hides
    elif name == "ZenGarden_LeaveGarden":
        for k in c.coins: put(k + 0x60, c.m.u32(c.one(*c.b.places["Attachment*"]) + 0x308)); put(k + 0x58, c.one(1, 2, 3, 4, 5, 16)); c.byte(k + 0x38, 0)
    elif name == "ZenGarden_DrawFreeSpots":
        c.in_garden(); first, n = {7: (0x725120, 32), 6: (0x725320, 8), 8: (0x7253A0, 8)}[c.now(c.board + 0x5564)]; put(c.hand + 0x30, 16)
        for p in c.plants: k = rng.randrange(n); c.place(p, c.m.u32(first + 16 * k + 8), c.m.u32(first + 16 * k + 12)); put(p + 0x24, c.one(35, 35, 1, 30, 33))
    elif name == "TreeOfWisdom_Construct": c.mode(50, 43); put(c.user + 0x58 + 200, c.one(0, 1, 2, 7, 50, 51, 300)); put(c.user + 0x25C, c.one(0, 999, 1000, 1005)); put(c.m.u32(0x731C78) + 0x760 + 8, c.one(12.0, -12.0))

def pitches(c):  # sound on, every other one of varying pitch
    c.byte(c.app + 0x9E5, 0); at = c.m.u32(0x731C90)
    for n in range(0x70): c.put(at + 4 + 0x34 * n, c.one(0.0, 10.0))
def one_square(c):
    """Several plants on one square: a bean in the air, a pumpkin around, a pot or a leaf below."""
    kinds = c.rng.sample((35, 30, 33, 16, 1, 3), c.one(1, 1, 2, 3)); column, row = c.rng.randrange(8), c.rng.randrange(5); q = c.one(*c.plants); column, row = c.now(q + 0x28) % 9, c.now(q + 0x1C) % 6
    for p, k in zip(c.rng.sample(c.plants, len(kinds)), kinds): c.place(p, column, row); c.put(p + 0x24, k)
    return column, row
def empty_lawn(c):
    for p in c.plants: c.byte(p + 0x141, 1)
    for g in c.items: c.byte(g + 0x20, 1); c.put(g + 8, 0)
def many(c, pool, size, id_at, n, fill):
    """More records than the level has, in the free places behind them."""
    block = c.m.u32(c.board + pool); used = c.m.u32(c.board + pool + 4)
    for i in range(used, n): c.put(block + size * i + id_at, 0x4000 + i << 16 | i); fill(block + size * i)
    if n > used: c.put(c.board + pool + 4, n); c.put(c.board + pool + 0xC, n)
def near_gate(c, thing, gate):
    x = 80 * c.now(gate + 0x10); c.put(thing + 0x1C, c.now(gate + 0x14)); return x

def modes(c, name):
    rng, put, byte, one = c.rng, c.put, c.byte, c.one; ch = c.challenge
    if c.chance(.08): c.mode(43); put(c.board + 0x5564, one(6, 7, 7, 8, 0))
    if c.chance(.15): put(c.message + 0x290, 5); put(c.message + 0x294, 50); put(c.message + 0x88, one(150, 151, 152, 20))
    if c.chance(.1): pitches(c)
    if c.chance(.05): put(c.app + 0x868, 0)
    if c.chance(.3): one_square(c)
    if c.chance(.05): [byte(z + 0xEC, 1) for z in c.zombies]
    if c.chance(.3): return
    if name == "Zombiquarium_Update": c.chance(.5) and (byte(c.board + 0x55F1, one(0, 1)), put(c.challenge + 0x58, 0), c.plays()); c.mode(23)
    elif name == "Challenge_UpdateConveyor":
        if c.chance(.1): put(c.app + 0x868, 0)
        if c.chance(.5):
            c.mode(0); put(c.user + 0x50, 50); put(c.board + 0x5568, 50); [(c.place(p, i % 9, i % 5), put(p + 0x24, 33)) for i, p in enumerate(rng.sample(c.plants, one(0, 3, 4, 6, 8)))]
    elif name == "IZombie_StopPlant": [put(c.args["plant"] + at, c.m.u32(one(*c.b.places["Animation*"]) + 0x9C) if c.chance(.7) else one(0, 0xFFFF)) for at in (0x94, 0x98, 0x9C, 0xA0, 0xA4)]; c.chance(.1) and put(c.app + 0x940, 0)
    elif name in ("Challenge_PlacePlantAtRandom", "Challenge_PlacePuzzlePlants"):
        c.mode(*range(61, 71)); put(ch + 0x6C, one(0, 0, 1, 2, 3, 5, 9, 14, 20, 30)); c.chance(.7) and empty_lawn(c); put(c.board + 0x5564, one(0, 1, 1))
        if name.endswith("Random"): c.give("type", one(3, 0x16, 1, 5)); c.give("row", one(-1, 0, 3, 4)); c.give("count", rng.randrange(4))
        else:
            c.draw(*(rng.getrandbits(32) for _ in range(40))); put(c.board + 0x5564, one(0, 0, 6, 7, 8)); mode = one(43, 61, 61, 62, 63, 63, *range(64, 70), 70, 70, 70, 70); c.mode(mode)
            if mode == 70: put(ch + 0x6C, one(-9, -3, 0, 1, 2, 5, 9, 10, 10, 10, 11, 12, 14, 20, 30, -9 + 30))
            if mode < 70 and c.chance(.7):  # a plant already where the puzzle wants one of its own
                for q, (i, j) in zip(rng.sample(c.plants, 7), rng.sample([(i, j) for i in (2, 3) for j in range(5)] + [(j, i) for i in (2, 3) for j in (0, 4)], 7)): c.place(q, i, j); byte(q + 0x141, 0); put(q + 0x24, 1)
    elif name == "IZombie_SunForPlant": p = c.args["plant"]; put(p + 0x24, 1); put(p + 0x40, one(300, 4, 0, -4, -40, -80))
    elif name == "Zombiquarium_ClickPacket":
        put(c.board + 0x5578, 5000); put(c.message + 0x290, one(-1, 5)); c.chance(.3) and put(c.args.get("packet", c.bank + 0x28) + 0x34, 0x3A)
        if c.chance(.2): many(c, 0xA8, 0x168, 0x164, 110, lambda z: (byte(z + 0xEC, 0), byte(z + 0xBA, 1), put(z + 0x28, 0)))
    elif name == "Challenge_Click":
        put(c.app + 0x91C, 3); hit = c.args["hit"]; put(ch + 0x54, one(0, 0, 0, 1)); what = rng.randrange(5); c.plays()
        if what == 0: c.mode(*range(51, 61)); put(c.board + 0x561C, one(5, 0)); put(c.app + 0x964, 1); put(c.app + 0x970, one(-1, 2702))
        elif what == 1: c.mode(20); put(hit + 4, 1); byte(c.board + 0x5624, one(0, 0, 1)); put(c.board + 0x561C, one(0, 0, 5)); put(c.board + 0x5618, one(-1, -1, 0, 7))
        elif what == 2: c.mode(18); put(hit + 4, 18); put(c.hand + 0x30, one(0, 0, 1)); put(c.board + 0x5578, one(0, 25, 500)); put(ch + 0x74, c.m.u32(one(*c.b.places["Animation*"]) + 0x9C))
        elif what == 3: c.mode(30); put(hit + 4, 0); put(c.hand + 0x30, one(7, 7, 0)); c.give("clicks", one(1, 1, -1))
        else: c.mode(23); put(hit + 4, one(0, 0, 1)); c.give("clicks", one(1, -1, -2))
        if c.desk: c.answer("app dialog?", 0)
    elif name == "Challenge_DrawPictureHints": c.mode(22, 36, 40)
    elif name in ("Challenge_CheckPicture", "Challenge_MayPlant"):
        k = one(22, 36, 40); c.mode(k); c.plays(); byte(c.board + 0x5624, one(0, 0, 0, 1)); at = {36: 0x72AA30, 40: 0x72AB08, 22: 0x72ABE0}[k]; wanted = [(i % 9, i // 9, c.m.u32(at + 4 * i)) for i in range(54) if c.m.u32(at + 4 * i) != 0xFFFFFFFF]
        if name.endswith("Plant"): column, row, kind = one(*wanted); c.give("column", column); c.give("row", row); c.give("type", one(16, 30, kind, 1))
        for p, (column, row, kind) in zip(c.plants, wanted[:len(c.plants) - 1] + [(8, 5, 1)]): c.place(p, column, row); put(p + 0x24, kind)
        if c.chance(.2): put(c.one(*c.plants) + 0x24, 1)
        if c.chance(.1) and name.endswith("Plant"): c.mode(36, 40); c.give("column", one(4, 6)); c.give("row", 1); c.give("type", 16)
        if c.chance(.1) and name.endswith("Picture"): put(c.app + 0x868, 0)
    elif name == "Beghouled_DrawCells":
        c.mode(24); put(ch + 0xA8, one(2, 0)); put(ch + 0xAC, one(1, 0)); put(c.app + 0x91C, 3); c.plays(); keys = c.m.u32(c.app + 0x320); i = rng.randrange(3); q = c.bank + 0x28 + 0x50 * i
        k = one(*c.coins); put(k + 0x58, one(1, 4)); byte(k + 0x38, 0); byte(k + 0x50, 0); put(k + 8, 200, 200, 40, 40); put(k + 0x24, 200.0, 200.0); put(keys + 0x108, 215, 215)
    elif name == "Challenge_DrawSlotMachine": put(c.app + 0x91C, one(3, 4))
    elif name == "Portal_MakeOne": put(c.args["gate"] + 0x34, one(0, 0xFFFF, *(c.m.u32(a + 0x9C) for a in c.b.places["Animation*"]))); put(c.args["gate"] + 0x38, one(0xFFFF, *(c.m.u32(p + 0x28) for p in c.b.places["Particles*"])))
    elif name in ("Portal_MoveThings", "Portal_Update"):
        gates = rng.sample(c.items, 2); [(put(g + 8, 4), put(g + 0xC, 0), byte(g + 0x20, 0), put(g + 0x10, one(2, 5, 7)), put(g + 0x14, one(0, 1, 3))) for g in gates]
        if name.endswith("Things"): c.give("gate", gates[0])
        elif c.chance(.4): c.plays(); put(ch + 0x58, one(0, 1)); put(c.board + 0x5604, one(0x2B, 0x2B, 5)); put(c.message + 0x290, one(-1, 5)); put(ch + 0x58, one(0, 1, 501, 501)); byte(c.board + 0x5624, one(0, 0, 1))
        for w in c.b.places["Mower*"]: put(w + 0x2C, 2); byte(w + 0x30, 0); put(w + 0x14, c.now(gates[0] + 0x14)); put(w + 8, float(80 * c.now(gates[0] + 0x10) - 20 + rng.randrange(-30, 30))); put(w + 0x40, -1)
        if c.chance(.2): put(gates[1] + 8, 5)
        if c.chance(.1): [byte(w + 0x30, 1) for w in c.b.places["Mower*"]]
        if c.chance(.1) and name == "Portal_Update": [byte(g + 0x20, 1) for g in c.items]; put(ch + 0x58, 900)
        x = 80 * c.now(gates[0] + 0x10); row = c.now(gates[0] + 0x14)
        for z in c.zombies[:3]: put(z + 0x1C, row); put(z + 8, x + rng.randrange(-60, 40)); byte(z + 0xB8, one(0, 1))
        for s in c.b.places["Projectile*"][:3]: put(s + 0x1C, row); put(s + 8, x + rng.randrange(0, 80)); put(s + 0x58, 0); put(s + 0x88, one(-1, 0))
    elif name == "Challenge_UpdateHammerZombies":
        if c.chance(.3): many(c, 0x134, 0xEC, 0xE8, 12, lambda g: (put(g, c.app, c.board, 1, 0, rng.randrange(9), rng.randrange(5)), byte(g + 0x20, 0)))
        if c.chance(.3): put(c.board + 0x5594, one(3, 0)); put(c.board + 0x55B4, 101)
        if c.chance(.1): put(c.board + 0xA8 + 0x10, 1024)  # no room for another zombie
        for g in c.items: put(g + 8, 1); put(g + 0x10, rng.randrange(10)); put(g + 0x14, rng.randrange(7)); byte(g + 0x20, 0)
        if c.chance(.6): w = c.m.u32(c.board + 0x557C); put(c.board + 0x5594, one(w, w - 1, 3, 11)); put(c.board + 0x55B4, one(1, 1, 101, 6, 2, 301)); put(ch + 0x58, one(1, 1, 2))
    elif name.startswith("Squirrel_") and "animal" in c.args:
        a = c.args["animal"]; column, row = one_square(c); put(a + 0xC, one(6, 6, 13, 7)); put(a + 8, 8); put(a + 0x10, one(column, column, 9, -1)); put(a + 0x14, one(row, row, 6, -1)); put(a + 0x18, one(0, 1, 5))
        if name == "Squirrel_Uncovered": put(a + 0x10, max(0, min(8, column + one(-1, 1)))); put(a + 0x14, row); c.chance(.3) and c.mode(43)
        if c.desk: c.answer("achievements", 0)
    elif name == "Challenge_SetAllowedZombies":
        c.mode(0); put(c.user + 0x50, one(15, 25, 35, 5)); put(c.user + 0x58, one(1, 2, 3)); c.chance(.15) and put(c.app + 0x868, 0)
    elif name == "Challenge_HoldsWaves": c.mode(49, 0, 27, 31); put(c.app + 0x868, 0)
    elif name in ("Beghouled_RemoveRunAcross", "Beghouled_RemoveRunDown"):
        if c.chance(.3): c.mode(0); put(c.user + 0x50, 5)
        for i, p in enumerate(rng.sample(c.plants, 5)): c.place(p, *((c.args["column"] + i % 3, c.args["row"]) if "Across" in name else (c.args["column"], c.args["row"] + i % 3))); put(p + 0x24, one(30, 33, 35, 1, 16))
    elif name == "Beghouled_FlashHint": c.give("otherColumn", c.args["column"]); c.give("otherRow", c.args["row"]); c.give("oneColumn", c.args["column"] + 1); c.give("oneRow", c.args["row"])
    elif name in ("Beghouled_DragPlant", "Challenge_MouseMove"):
        if c.chance(.2): c.mode(33, 17); put(c.board + 0x559C, one(0, 15, 16, 17))
        if name == "Beghouled_DragPlant" and c.chance(.4):  # three of a kind once the dragged one is in its neighbour's place, pumpkins and pots too
            column, row = rng.randrange(6), rng.randrange(1, 4); k = one(30, 33, 0, 5); a, u, d, n = rng.sample(c.plants, 4); c.mode(20); put(ch + 0xC, column * 80 + 80); put(ch + 0x10, row * 100 + 130); c.give("x", column * 80 + 130); c.give("y", row * 100 + 130)
            for q, (i, j), kind in ((a, (0, 0), k), (u, (1, -1), k), (d, (1, 1), k), (n, (1, 0), one(30, 33, 3))): c.place(q, column + i, row + j); put(q + 0x24, kind)
            for q in c.plants:
                if q not in (a, u, d, n): byte(q + 0x141, 1)
            return
        x, y = c.now(ch + 0xC), c.now(ch + 0x10); put(ch + 0xC, 45 + 80 * (x % 8)); put(ch + 0x10, 90 + 100 * (y % 5))  # a drag starts on a plant
    elif name == "Beghouled_ClickUpgrade":
        q = c.args["packet"]; c.mode(20); put(c.board + 0x5578, 9000); put(q + 0x34, one(7, 10, 0x17, 0x37, 0x36)); [byte(ch + at, one(0, 0, 1)) for at in (0x4A, 0x4B, 0x4C)]; put(ch + 0x54, one(0, 0, 1, 2)); byte(q + 0x48, 1)
        for p in c.plants: put(p + 0x24, one(0, 8, 3, 5)); c.place(p, c.now(p + 0x28) % 8, c.now(p + 0x1C) % 5)
        if c.chance(.15): [byte(p + 0x141, 1) for p in c.plants]
        [byte(ch + 0x14 + i, one(0, 0, 0, 1)) for i in range(54)] if c.chance(.4) else None
    elif name == "Beghouled_Update":
        c.chance(.5) and byte(c.board + 0x55D6, one(0, 1)); c.mode(24, 24, 20); put(ch + 0x54, one(0, 0, 1, 2, 3)); put(ch + 0x58, one(0, 1, 2)); put(c.board + 0x5578, 5000); c.plays(); c.chance(.5) and [byte(ch + 0x14 + i, one(0, 0, 0, 1)) for i in range(54)]; keys = c.m.u32(c.app + 0x320); put(keys + 0x108, rng.randrange(80, 720), rng.randrange(120, 520))
        if c.chance(.15): [byte(ch + 0x14 + i, 1) for i in range(54)]; put(ch + 0x54, one(1, 2))  # nothing but craters: no new plants
        elif c.chance(.4):
            put(ch + 0x54, 0); column, row = rng.randrange(6), rng.randrange(4); put(keys + 0x108, 40 + 80 * column + 80, 80 + 100 * row + 100)
            for i, p in enumerate(rng.sample(c.plants, 4)): c.place(p, column + i % 2, row + i // 2); put(p + 0x24, one(0, 3, 5, 8))
    elif name == "Beghouled_MatchFound": byte(c.board + 0x55EF, one(0, 1)); byte(c.board + 0x55D4, one(0, 0, 1)); c.chance(.2) and byte(ch + 0x14 + rng.randrange(54), 1); put(ch + 0x60, one(0, 74, 73, 72)); c.give("length", one(3, 4, 5))
    elif name == "Challenge_ClearForNextRound":
        for k in c.coins: put(k + 0x58, one(1, 2, 3, 4, 5, 6, 0x11, 0x17, 0x19, 0x1A, 0x1B, 16, 7)); put(k + 0x5C, one(5, 0, 2)); byte(k + 0x38, 0); put(k + 0x60, one(0, 0x1234FFFF, c.m.u32(one(*c.b.places["Attachment*"]) + 0x308)))
        if c.chance(.15): [byte(p + 0x141, 1) for p in c.plants]; [byte(g + 0x20, 1) for g in c.items]
        if c.chance(.1): [byte(k + 0x38, 1) for k in c.coins]
        if c.chance(.1): [byte(z + 0xEC, 1) for z in c.zombies]
    elif name == "Challenge_PuzzleDone":
        c.plays(); byte(c.board + 0x5624, one(0, 0, 0, 0, 1)); put(c.board + 0x561C, one(0, 0, 0, 0, 5)); put(c.board + 0x5618, one(-1, -1, -1, -1, 5)); [put(z + 0x28, one(0, 1, 2, 3)) for z in c.zombies]; c.mode(0, 43, 51, 55, 20); put(c.user + 0x58, one(1, 0, 2)); [put(c.user + 0x58 + 4 * k, one(0, 1, 9)) for k in (51, 55, 20)]
        if c.chance(.2): [byte(z + 0xEC, 1) for z in c.zombies]
    elif name == "Challenge_UpdateRainingSeeds":
        c.plays(); put(ch + 0x58, 1); put(c.user + 0x58, one(1, 1, 0)); put(c.user + 0x50, one(50, 51, 12)); [put(c.user + 0x1EC + 4 * i, 1) for i in range(9)]; c.draw(*(rng.getrandbits(32) for _ in range(60)))
    elif name == "Challenge_WaveStarted":
        if c.chance(.4):
            c.mode(*range(11, 16)); w = c.m.u32(c.board + 0x557C); put(c.board + 0x5594, w); n = one(50, 50, 7); return [put(c.board + 0x6CC + 200 * (w - 1) + 4 * i, one(0, 1, 0x21, 2) if i < n else -1) for i in range(50)]
        if c.chance(.15): return c.mode(45)
        c.mode(*range(1, 12)); put(c.board + 0x5564, 1); put(c.board + 0x5594, c.m.u32(c.board + 0x557C) - 1); many(c, 0x134, 0xEC, 0xE8, 14, lambda g: (put(g, c.app, c.board, 1, 0, rng.randrange(9), rng.randrange(5)), byte(g + 0x20, 0)))
    elif name == "Challenge_Update":
        put(ch + 0x74, one(0, 0xFFFF, *3 * [c.m.u32(a + 0x9C) for a in c.b.places["Animation*"]])); [byte(a + 0x64, one(0, 1)) for a in c.b.places["Animation*"]]; c.chance(.1) and put(c.app + 0x940, 0)
        put(0x72F618, c.b.scratch + 0x80); put(c.b.scratch + 0x80 + 0x28, 87)  # the picture of the bank is as high as the game's
        if c.chance(.3): c.mode(42); put(c.app + 0x91C, 3); byte(c.board + 0x17C, 0); put(c.board + 0x5580, one(3000, 3000, 2999)); c.chance(.5) and pitches(c)
        elif c.chance(.5): c.mode(30, 55); put(c.app + 0x91C, 3); put(c.bank + 0xC, one(-90, -40, -1, -2, -500)); put(c.board + 0x5578, one(0, 0, 50)); c.chance(.5) and [byte(k + 0x38, 1) for k in c.coins]
    elif name == "VaseBreaker_OpenVase": put(c.args["vase"] + 0x44, one(1, 2, 3, 3, 0)); put(c.args["vase"] + 0x50, one(0, 1, 3))
    elif name == "Survival_NextRound":
        for p in c.plants: put(p + 0x3C, one(13, 35, 26, 27, 0)); put(p + 0x54, one(100, 199, 200, 201, 900))
    elif name == "LastStand_UpdateButton":
        c.mode(31); put(c.board + 0x561C, 0); put(ch + 0x54, one(0, 0, 10)); byte(c.m.u32(c.board + 0x164) + 0x105, one(1, 1, 0)); put(ch + 0x6C, one(0, 1))
    elif name == "Challenge_Start": c.mode(28, 35, 0); put(c.user + 0x50, 40); pitches(c)
    elif name == "Challenge_PicturePlantPlaced":
        k = one(22, 36, 40); c.mode(k); at = {36: 0x72AA30, 40: 0x72AB08, 22: 0x72ABE0}[k]; i, kind = one(*((i, c.m.u32(at + 4 * i)) for i in range(54) if c.m.u32(at + 4 * i) != 0xFFFFFFFF)); byte(c.app + 0x9E5, one(0, 0, 1))
        for p in c.plants: c.place(p, i % 9, i // 9); put(p + 0x24, one(kind, kind, kind, 1))
    elif name == "Beghouled_CheckBoard":
        if c.chance(.4):  # one turn of four plants makes three of a kind, whichever way round
            c.mode(24, 24, 20); k, l = rng.sample((0, 1, 5, 7, 10), 2); row = rng.randrange(3); put(ch + 0x54, 0)
            for q, (i, j, kind) in zip(c.plants, ((0, 0, k), (1, 0, k), (2, 0, l), (3, 0, k), (2, 1, k), (3, 1, l))): c.place(q, i, row + j); put(q + 0x24, kind)
            for q in c.plants[6:]: byte(q + 0x141, 1)
    elif name == "Challenge_InitLevel":
        c.mode(*one((31,), (31,), (20, 24), (0,), range(1, 16), (21, 25, 34, 36, 40, 22, 18), range(61, 71), range(1, 71))); c.chance(.5) and (put(c.message + 0x290, one(5, 5, -1)), put(c.message + 0x88, one(150, 151, 0, 200)), put(c.message + 0x294, 50)); put(c.user + 0x50, one(5, 10, 20, 30, 25, 35, 40, 45, 15)); put(ch + 0x6C, one(0, 0, 1)); [byte(c.board + at, one(0, 1)) for at in (0x55FF, 0x55F2)]; c.chance(.8) and put(c.app + 0x868, c.board)
        if c.now(c.app + 0x918) in (20, 24): empty_lawn(c)  # as at the start of a level; with a run on the lawn no kind would do, and the original takes what lies on its stack
    elif name == "Challenge_ToolTip":
        c.mode(18); put(c.app + 0x91C, 3); c.plays(); put(ch + 0x54, one(0, 0, 0, 4)); put(c.hand + 0x30, 0); put(c.board + 0x5578, one(0, 25, 500)); c.give("x", c.now(c.bank + 8) + 473 + 20); c.give("y", c.now(c.bank + 0xC) + 20)
    elif name == "Challenge_UpdateSlotMachine":
        put(ch + 0x54, one(4, 4, 0)); put(c.board + 0x5578, one(100, 1900, 2000)); a = one(0, 0x38, 0x39, 5); b = one(a, 0x38, 0x39, 5, 6); put(ch + 0x74, c.m.u32(one(*c.b.places["Animation*"]) + 0x9C)); c.plays(); c.chance(.1) and put(c.board + 0x561C, 5); c.chance(.08) and put(c.board + 0x5618, one(0, 5))
        for i, k in enumerate(rng.sample((a, b, one(a, b, 7)), 3)): put(c.bank + 0x28 + 0x50 * i + 0x34, k); put(c.bank + 0x28 + 0x50 * i + 0x40, 0)
        [byte(c.board + 0x55C0 + n, one(0, 0, 1)) for n in (0x2C, 0x2F, 0x37)]; put(c.message + 0x88, one(0, 0, 5, 160)); put(c.message + 0x290, one(5, -1)); put(c.message + 0x294, 50)

def hint(b, pokes, source, name, args, give, rng):
    """args: the case's arguments by name; give(name, value) sets one."""
    c = Case(b, pokes, args, give, rng); c.snail = 0
    if c.desk: sounds_there(c)
    pools_whole(c)
    if source.startswith("game/garden_") and rng.random() < .7: garden(c, name)
    if source.startswith("game/mode_"): modes(c, name)
