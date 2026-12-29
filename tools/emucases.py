"""Level states that single functions about zombies, plants and shots ask for and that chance (tools/emutest.py) hardly ever makes. Each one can come up in play.

CASES: function -> what sets one up. Only states are set up here, on both sides the same; nothing is left out of the comparison.
"""
import struct
CASES = {}
def case(*names, chance=.4):
    def keep(f): [CASES.setdefault(n, []).append((chance, f)) for n in names]; return f
    return keep

class Case:
    """One case under construction: the arguments by name, the records, and what is written over them."""
    def __init__(self, b, pokes, rng, spec, stack, regs):
        self.b, self.m, self.pokes, self.rng, self.args = b, b.m, pokes, rng, {arg: (place, kind) for place, (kind, arg) in zip(spec[2], spec[4])}; self.stack, self.regs = stack, regs
        mine = [self.get(a) for a, (_, kind) in self.args.items() if kind.endswith("*")]; of = lambda kind: next((x for x in mine if x in b.places[kind]), 0)
        self.plant, self.zombie, self.shot = of("Plant*"), of("Zombie*"), of("Projectile*"); self.board, self.app = self.m.board, self.m.app
        self.plants, self.zombies, self.items = b.places["Plant*"], b.places["Zombie*"], b.places["GridItem*"]
    def get(self, arg): place = self.args[arg][0]; return self.stack[int(place[1:])] if place.startswith("s") else self.regs[place]
    def give(self, arg, v):
        place = self.args[arg][0]
        if place.startswith("s"): self.stack[int(place[1:])] = v & 0xFFFFFFFF
        else: self.regs[place] = v & 0xFFFFFFFF
    def now(self, at): return self.pokes.get((at, 4), self.m.u32(at)) & 0xFFFFFFFF
    def put(self, at, *values):
        for i, v in enumerate(values): self.pokes[at + 4 * i, 4] = struct.unpack("<I", struct.pack("<f", v))[0] if isinstance(v, float) else v & 0xFFFFFFFF
    def byte(self, at, v): self.pokes[at, 1] = int(v)
    def pick(self, *values): return self.rng.choice(values)
    def yes(self, chance): return self.rng.random() < chance
    def animation(self, id_at): return self.m.u32(self.m.u32(self.m.u32(self.app + 0x940) + 8)) + 0xA0 * (self.now(id_at) & 0xFFFF)
    def over(self, id_at, loops=1): self.put(self.animation(id_at) + 0x5C, loops)
    def moment(self, id_at, t):
        """The animation passes t in this update."""
        a = self.animation(id_at); self.put(a + 4, float(min(1, t + .004)), ); self.put(a + 0x94, float(max(0, t - .004)))
    def mode(self, mode, level=None): self.put(self.app + 0x918, mode); level is not None and self.put(self.m.user + 0x50, level)
    def move(self, at, x=None, y=None, row=None):
        """A zombie or shot to a place, in whole numbers and in fractions."""
        fx, fy = (0x2C, 0x30) if at in self.zombies else (0x30, 0x34)
        if x is not None: self.put(at + 8, int(x)); self.put(at + fx, float(x))
        if y is not None: self.put(at + 12, int(y)); self.put(at + fy, float(y))
        if row is not None: self.put(at + 0x1C, row)
    def beside(self, plant=0):
        """Another plant on the square of this one."""
        plant = plant or self.plant; other = self.rng.choice([p for p in self.plants if p != plant]); self.put(other + 0x1C, self.now(plant + 0x1C)); self.put(other + 0x28, self.now(plant + 0x28)); self.put(other + 0x134, 0); [self.byte(other + n, 0) for n in (0x141, 0x142)]; return other
    def alive(self, n):
        """So many enemies count as living, the one under test among them."""
        for i, z in enumerate(sorted(self.zombies, key=lambda z: z != self.zombie)): self.byte(z + 0xBA, i < n); self.byte(z + 0xEC, 0); self.byte(z + 0xB8, 0); self.put(z + 0x6C, 0); z != self.zombie and self.put(z + 0x28, 0)
    def at_brain(self, z):
        """Right before a brain that is whole or eaten."""
        self.put(z + 0x24, self.now(z + 0x24) if self.now(z + 0x24) != 20 else 0); self.move(z, self.rng.randrange(-60, 20)); self.byte(z + 0xB8, 0); g = self.rng.choice(self.items); self.put(g + 8, 12, self.pick(0, 0, 0, 29), 0, self.now(z + 0x1C)); self.put(self.app + 0x918, self.rng.randrange(61, 71))
    def pitches(self): self.byte(self.app + 0x9E5, 0); self.pokes.update({(self.m.u32(0x731C90) + 4 + 0x34 * n, 4): v for n in range(0x70) for v in [struct.unpack("<I", struct.pack("<f", self.rng.choice((0, 10))))[0]]})  # sounds that vary

def more(b, pokes, rng, spec, stack, regs):
    b.testing = spec[0]
    if rng.random() < .1: Case(b, pokes, rng, spec, stack, regs).pitches()  # sound on, every other one of varying pitch
    for chance, f in CASES.get(spec[0], ()):
        if rng.random() < chance: f(Case(b, pokes, rng, spec, stack, regs))
    if rng.random() < .06:  # those on the main menu and in the almanac live without a board
        c = Case(b, pokes, rng, spec, stack, regs)
        if c.zombie or c.plant: c.put((c.zombie or c.plant) + 4, 0); c.zombie and c.put(c.zombie + 0x6C, c.pick(-3, -3, -2, 0))

@case("Plant_UpdateSquash")
def squash(c): c.put(c.plant + 0x80, c.rng.randrange(-100, 800)); c.put(c.plant + 0x3C, c.pick(4, 5, 6)); c.put(c.plant + 0x54, c.pick(0, 1, 5))
@case("Plant_IsUpgradeOver")
def cannon(c):  # corn on two squares side by side, with or without a pot under one of them
    p = c.plant; c.give("type", 47); c.put(p + 0x24, 34); c.put(p + 0x1C, 1); c.put(p + 0x28, 3); others = c.rng.sample([x for x in c.plants if x != p], len(c.plants) - 1)
    for x in others: c.put(x + 0x1C, 4)
    c.put(others[0] + 0x24, 34); c.put(others[0] + 0x1C, 1); c.put(others[0] + 0x28, 4); [c.byte(x + n, 0) for x in (p, others[0]) for n in (0x141, 0x142)]; [c.put(x + 0x134, 0) for x in (p, others[0])]
@case("Plant_UpdateBuried")
def buried(c): c.put(c.plant + 0x24, 4); c.put(c.plant + 0x3C, c.pick(15, 15, 16)); c.over(c.plant + 0x94); c.put(c.plant + 0xA8, c.pick(c.m.u32(c.rng.choice(c.b.places["Animation*"]) + 0x9C), 0))
@case("Plant_UpdateTangleKelp")
def pulls(c):
    z = c.m.u32(c.rng.choice(c.zombies) + 0x164); c.put(c.plant + 0x3C, 0x22); c.put(c.plant + 0x54, c.pick(50, 50, 20)); c.put(c.plant + 0x12C, c.pick(z, 0, z ^ 0x10000, z | 0xFFFF))
@case("Zombie_CanBeTarget")
def diver(c): z = c.zombie; c.put(z + 0x24, 11); c.put(z + 0x28, 0); c.put(z + 0x64, 0); c.byte(z + 0xBD, 1); c.byte(z + 0x51, 0); [c.byte(z + n, 0) for n in (0xEC, 0xB8)]; c.move(z, 300)
@case("Plant_UpdateTorchwood")
def through_torch(c): s = c.rng.choice(c.b.places["Projectile*"]); c.put(s + 0x5C, c.pick(0, 1)); c.move(s, c.now(c.plant + 8) + 20, c.now(c.plant + 12) + 10, c.now(c.plant + 0x1C)); c.put(s + 0x88, 0); c.byte(s + 0x50, 0)
@case("Plant_UpdateColour", "Plant_Draw")
def fertilised(c):  # the pointer holds a plant that is moved
    hand = c.m.u32(c.board + 0x150); q = c.rng.choice(c.plants); c.put(hand + 0x30, 3); c.put(hand + 0x38, c.m.u32(q + 0x148) ^ c.pick(0, 0, 0, 0x10000))
    if c.yes(.8): c.put(c.plant + 0x1C, c.now(q + 0x1C)); c.put(c.plant + 0x28, c.now(q + 0x28) + c.pick(0, 0, 1))
@case("Plant_Draw", chance=.2)
def held(c): c.put(c.plant + 0x24, 31); [c.put(c.plant + 0xD8 + 20 * i, 0 if n else c.pick(0, 1)) for i in range(5) for n in (i,)]
@case("Plant_AnimateShootingHead", chance=.25)
def heads(c):
    kind, left = c.pick((43, 19), (43, 19), (27, 1), (47, 1)); p = c.plant; c.put(p + 0x24, kind); c.put(p + 0x90, left); c.put(p + 0x3C, 32 if kind == 27 else c.pick(0, 1)); c.over(p + 0x94, c.pick(0, 1)); c.put(p + 0x98, 0) if kind != 43 else None; c.put(p + 0x9C, 0); c.put(p + 0xA0, 0); c.put(c.app + 0x918, c.pick(0, 0, 60, 65)); c.yes(.3) and [c.byte(z + 0xEC, 1) for z in c.zombies]
    for z in c.rng.sample(c.zombies, 3): c.move(z, c.now(p + 8) + 100, None, c.now(p + 0x1C)); c.put(z + 0x24, 0); c.put(z + 0x28, 0); c.put(z + 0x64, 0); c.byte(z + 0xBA, 1); c.byte(z + 0xB8, 0)
@case("Plant_StartAction", chance=.2)
def starts(c): c.put(c.plant + 0x24, c.pick(0, 7, 40, 40, 5, 28, 52, 43)); c.put(c.plant + 0x3C, c.pick(0, 0x20))
@case("Plant_Initialise", chance=.5)
def planted(c):
    c.give("type", c.pick(50, 50, 3, 16, 27, 25, 25, *range(53), 1, 13, 42, 38)); c.yes(.5) and c.byte(c.plant + 0x144, c.yes(.5)); c.yes(.1) and c.put(c.app + 0x918, 43)
    if c.yes(.5): c.mode(c.pick(17, 33, 0, 39, 39), 5)
    if c.yes(.3): c.put(c.board + 0x5564, c.pick(1, 3, 5, 0))
    if c.yes(.3): p = c.rng.choice([x for x in c.plants if x != c.plant]); c.give("column", c.now(p + 0x28)); c.give("row", c.now(p + 0x1C)); c.put(p + 0x24, 33); c.put(p + 0x134, 0); [c.byte(p + n, 0) for n in (0x141, 0x142)]  # into a pot
@case("Zombie_CanEatPlant", chance=.08)
def covered(c):  # a pumpkin around the plant; the zombie that jumps asks for it too
    p, z = c.get("plant"), c.zombie; q = c.beside(p); c.put(q + 0x24, 30); c.put(p + 0x24, c.pick(1, 5, 0, 33)); c.give("why", c.pick(0, 2)); c.put(z + 0x24, 0); c.put(z + 0x28, 0); c.put(z + 0x64, 0); c.mode(0, 7); [c.byte(p + n, 0) for n in (0x141, 0x142)]; c.put(p + 0x134, 0)
@case("Zombie_CanEatPlant", chance=.04)
def around_spikes(c):  # the pumpkin itself is asked about, with a plant inside that this zombie passes by
    p, z = c.get("plant"), c.zombie; q = c.beside(p); c.put(p + 0x24, 30); c.put(q + 0x24, c.pick(21, 46, 19)); c.give("why", c.pick(2, 2, 0)); c.put(z + 0x24, 0); c.put(z + 0x28, 0); c.put(z + 0x64, 0); c.mode(0, 7); c.put(p + 0x134, 0); [c.byte(x + n, 0) for x in (p, q) for n in (0x141, 0x142)]
@case("Zombie_CanEatPlant", chance=.02)
def on_a_mine(c): p, z = c.get("plant"), c.zombie; c.put(p + 0x24, 4); c.put(p + 0x3C, c.pick(0, 1, 2)); c.put(p + 0x134, 0); [c.byte(p + n, 0) for n in (0x141, 0x142)]; c.put(z + 0x28, 32); c.give("why", c.pick(0, 2)); c.mode(0, 7)
@case("Zombie_CanEatPlant", chance=.03)
def ladder(c): p, z = c.get("plant"), c.zombie; c.put(p + 0x24, c.pick(3, 23, 30, 1)); c.put(p + 0x134, 0); [c.byte(p + n, 0) for n in (0x141, 0x142)]; c.put(z + 0x28, c.pick(76, 77)); c.give("why", c.pick(0, 3, 3)); c.mode(0, 7)
@case("Plant_UpdateShooting")
def shoots(c): c.put(c.plant + 0x24, c.pick(7, 52, 28, 26, 43, 0)); c.put(c.plant + 0x58, c.pick(0x19, 0x19, 0x32, 1) + c.pick(0, 1)); c.put(c.plant + 0x48, 100); c.put(c.plant + 0x3C, c.pick(0, 0x20, 0x1E))
@case("Plant_UpdateRolling")
def rolls(c):  # a nut that has met something, in every row
    c.mode(c.pick(17, 33, 39)); p = c.plant; row = c.pick(0, 1, 2, 4, 4); c.put(p + 0x24, c.pick(3, 49, 50)); c.put(p + 0x1C, row); c.put(p + 0x3C, c.pick(0, 0x1C, 0x1D)); c.put(p + 0x28, 3); c.put(p + 8, 300); c.put(p + 12, c.m.call(0x4202F0, eax=row, ebx=c.board, ecx=3) + c.pick(-2, 0, 0, 2)); c.b.restore()
    if c.yes(.7): z = c.rng.choice(c.zombies); c.move(z, 300, c.now(p + 12) - 20, row); c.put(z + 0x28, 0); c.put(z + 0x24, c.pick(0, 2)); c.put(z + 0x64, 0)
@case("Plant_AnimateShootingHead", chance=.1)
def leaping(c): c.put(c.plant + 0x24, 17); c.put(c.plant + 0x3C, c.pick(5, 6, 7, 3))
@case("Projectile_CheckGround")
def low(c): c.put(c.shot + 0x5C, c.pick(0, 1, 4, 6, 7, 8, 11)); c.put(c.shot + 0x58, c.pick(0, 0, 6, 9)); y = float(c.now(c.shot + 12) & 0x3FF); c.put(c.shot + 0x34, y); c.put(c.shot + 0x4C, y + c.pick(20, 25, 60, 100)); c.byte(c.shot + 0x70, c.yes(.5))
@case("Projectile_MoveThrown", "Projectile_CheckHit", chance=.2)
def bright(c): [c.put(p + 0xB8, c.pick(0, 25, 26, 200)) for p in c.plants]; c.pitches(); "CheckHit" in c.b.testing and c.put(c.shot + 0x5C, 13)
@case("Projectile_FindPlant", chance=.15)
def only_pots(c): p = c.rng.choice(c.plants); [c.put(q + 0x24, c.pick(33, 16)) for q in c.plants]; c.move(c.shot, c.now(p + 8) + 40, c.now(p + 12) + 30, c.now(p + 0x1C))
@case("Plant_FindTarget", chance=.15)
def on_a_rope(c):
    p = c.plant; c.put(p + 0x24, c.pick(4, 6)); c.mode(0, 5)
    for z in c.zombies: c.put(z + 0x24, c.pick(20, 20, 3)); c.put(z + 0x28, c.pick(0, 6, 7)); c.put(z + 0x64, 0); c.byte(z + 0xBA, 1); c.move(z, c.now(p + 8) + c.rng.randrange(-40, 60), c.now(p + 12), c.get("row")); c.put(z + 0x80, c.now(p + 0x28) + c.pick(0, 0, 1))
@case("Zombie_BungeePickTarget", "Zombie_UpdateSquashHead", chance=.1)
def gardens(c): c.mode(43); c.put(c.board + 0x5564, c.pick(6, 7, 8))
@case("Zombie_BungeeLiftPlant", chance=.3)
def cattail(c):  # what it lifts stands inside a pumpkin
    z = c.zombie; p = c.rng.choice(c.plants); c.put(z + 0x128, c.m.u32(p + 0x148)); c.put(p + 0x24, 43); c.put(z + 0x80, c.now(p + 0x28)); c.put(z + 0x1C, c.now(p + 0x1C)); q = c.beside(p); c.put(q + 0x24, c.pick(30, 30, 16))
@case("Zombie_UpdateDancer", "Zombie_UpdateAnimation", "Zombie_SummonBackupDancer", "Zombie_SpeedNow", "Zombie_UpdateWalk", chance=.4)
def dances(c):
    z = c.zombie; c.put(c.app + 0x958, c.pick(12 * 20, 12 * 20 + 19, 11 * 20, c.rng.randrange(460))); c.put(z + 0xB0, 0, 0); c.put(z + 0x6C, 0); c.byte(z + 0x51, 0); c.byte(z + 0xBA, c.yes(.8))
    if "Dancer" in c.b.testing: c.put(z + 0x24, 8); c.put(z + 0x114, c.pick(0, 1, 1, 2)); c.put(z + 0x28, c.pick(0x28, 0x29, 0x2A, 0x2B, 0x2C, 0x2D)); c.move(z, c.pick(500, 699, 720))
@case("Zombie_UpdateSquashHead")
def leaps(c): c.put(c.zombie + 0x24, 29); c.put(c.zombie + 0x28, 0)
@case("Zombie_DrawBobsled")
def crash(c):
    for z in c.zombies: c.put(z + 0x28, 19) if c.m.u32(z + 0x24) in (13, 14) else None; c.put(z + 0x68, c.rng.randrange(160)) if c.m.u32(z + 0x24) in (13, 14) else None
@case("Zombie_DrawAnimation", chance=.2)
def lit(c): c.put(c.zombie + 0x54, c.pick(0, 10, 25)); c.put(c.zombie + 0x24, c.pick(13, 13, 0)); c.put(c.zombie + 0xF0, c.pick(0, 0, c.m.u32(c.zombies[-1] + 0x164)))
@case("Zombie_MowDown", "Zombie_Burn", chance=.3)
def dead_already(c): c.put(c.zombie + 0x28, c.pick(2, 0, 0)); c.put(c.zombie + 0x24, c.pick(0, 31, 30, c.now(c.zombie + 0x24))); c.put(c.zombie + 0xC8, 270); c.byte(c.zombie + 0xEC, 0); c.byte(c.zombie + 0xBD, 0)
@case("Zombie_DropFinalReward")
def won_before(c): mode = c.pick(*range(1, 72)); c.mode(mode) if c.yes(.7) else c.put(c.board + 0x5568, c.pick(9, 19, 29, 39, 49, 50)); c.put(c.m.user + 0x58 + 4 * mode, c.pick(1, 5, 10, 10)); c.put(c.board + 0x5594, 0)
@case("Zombie_ShowBite")
def bites(c): c.put(c.zombie + 0x24, c.pick(11, 14, 24, 16)); c.put(c.zombie + 0x28, c.pick(0, 0, 59))
@case("Zombie_UpdateJalapenoHead", chance=.15)
def empty_lawn(c): [c.byte(p + 0x141, 1) for p in c.plants]; c.put(c.zombie + 0x68, 0); c.byte(c.zombie + 0xBA, 1)
@case("Zombie_UpdateNewspaper", chance=.3)
def angry(c):
    c.put(c.zombie + 0x28, 0x1E); c.over(c.zombie + 0x118)
    c.alive(c.pick(9, 10, 11, 30))
@case("Zombie_EatPlant", chance=.6)
def eats(c):
    p, z = c.get("plant"), c.zombie; [c.put(g + 8, 0) for g in c.items if c.yes(.95)]; c.put(z + 0x28, 0); c.byte(z + 0xBF, 0); kind = c.pick(1, 4, 3, 23, 30, 0, 14); c.put(p + 0x24, kind); c.put(p + 0x3C, c.pick(0, 1, 15) if kind == 4 else 0); c.put(p + 0x28, c.pick(3, 5, 7))
    c.put(p + 0x40, c.pick(300, 160, 164, 162, 2, 4, 5, 40, 44, 120)); c.put(z + 0x60, c.pick(0, 2, 3, -3 , -4)); c.put(z + 0xAC, c.pick(0, 0, 20)); c.put(z + 0x54, c.pick(0, -501, -500, -900)); c.mode(c.pick(0, 0, 61, 65, 70), c.pick(2, 3, 4, 5))
    if c.yes(.4): c.mode(0, 3); c.put(c.board + 0x5568, c.pick(2, 3, 4)); c.put(c.m.user + 0x58, 0); c.put(p + 0x24, c.pick(0, 0, 3)); c.put(p + 0x40, 2); c.put(c.board + 0xD4, c.pick(14, 15, 16, 8)); c.put(z + 0xAC, 0)
@case("Zombie_UpdateGargantuar", chance=.6)
def giant(c):
    z = c.zombie; c.put(z + 0x24, c.pick(23, 32)); state = c.pick(0x45, 0x45, 0x46); c.put(z + 0x28, state); c.moment(z + 0x118, .74 if state == 0x45 else .64); c.put(c.board + 0x5564, c.rng.randrange(6)); c.move(z, c.pick(400, 420, 450, 480, 500, 520, 540, 600, 700, 800))
    if state == 0x46: c.mode(c.pick(0, 0, 51, 61, 65), 35); c.yes(.4) and c.at_brain(z)
DEATHS = {0: (.77, .71, .788), 2: (.77, .71), 10: (.77,), 3: (.68,), 7: (.52,), 5: (.63,), 8: (.76,), 13: (.81,), 15: (.64,), 23: (.86, .89, .98), 32: (.86, .89, .98), 25: (.1, .12, .15, .19, .2, .26, .3, .4, .42, .5, .58, .61, .71, .93, .93, .99)}  # moments of dying at which something happens
@case("Zombie_UpdateDying", chance=.5)
def dying(c):
    z = c.zombie; kind = c.pick(12, 22, 25, 25, 25, *DEATHS); c.put(z + 0x24, kind); c.put(z + 0x28, 1); c.put(z + 0x68, c.pick(1, 1, 1, 2, 0) if kind in (12, 22) else c.pick(0, 1, 5)); c.byte(z + 0xBD, 0)
    if kind in DEATHS: c.moment(z + 0x118, c.pick(*DEATHS[kind])); c.over(z + 0x118, c.pick(0, 0, 1))
    if kind == 25 and c.yes(.3): c.put(z + 0x144, c.pick(0, 0x1FFFF))
    if c.yes(.5): c.pitches()
@case("Zombie_UpdatePoleVaulter")
def vaults(c):  # a ladder at the plant in its way, or a nut that is too high
    z = c.zombie; p = c.rng.choice(c.plants); row = c.now(p + 0x1C); c.put(z + 0x24, 3); c.put(z + 0x28, c.pick(11, 11, 12)); c.put(z + 0x64, 0); c.byte(z + 0xBA, 1); c.move(z, c.now(p + 8) + c.pick(-30, -5, 20, 41, 60), None, row); c.put(p + 0x24, c.pick(23, 23, 0)); c.put(z + 0x7C, c.pick(-1, c.now(p + 0x28)))
    g = c.rng.choice(c.items); c.put(g + 8, c.pick(3, 3, 1)); c.put(g + 0x10, c.now(p + 0x28)); c.put(g + 0x14, row); c.moment(z + 0x118, .7) if c.yes(.5) else None
@case("Zombie_UpdatePoleVaulter", "Zombie_WalkIntoHouse", "Zombie_Bite", chance=.15)
def brains(c): c.at_brain(c.zombie); c.put(c.zombie + 0x28, c.pick(0, 11)); c.byte(c.zombie + 0xBA, 1); c.put(c.zombie + 0x64, 0); [c.put(p + 0x1C, 5 - c.now(c.zombie + 0x1C)) for p in c.plants]
@case("Zombie_UpdateGarlic")
def garlic(c): c.put(c.zombie + 0xC0, c.pick(0x45, 0x45, 0x45, 0x13, 0x14, 0x20, 0xA9, 0x10E)); c.alive(c.pick(0, 1, 5, 6, 10, 11, 30)); c.yes(.4) and c.pitches()
@case("Zombie_UpdateBobsled", "Zombie_UpdateSnorkel", chance=.15)
def at_end(c): c.put(c.animation(c.zombie + 0x118) + 4, 1.0); "Snorkel" in c.b.testing and c.put(c.zombie + 0x28, 0x3A)
@case("Zombie_UpdateSnorkel")
def dives(c): z = c.zombie; c.put(z + 0x24, 11); c.put(z + 0x28, c.pick(0x39, 0x3A, 0x3B, 0x3B)); c.byte(z + 0xB8, c.yes(.6)); c.byte(z + 0xBA, 1); c.move(z, c.pick(10, 20, 25, 26, 300, 641, 700, 710)); c.moment(z + 0x118, c.pick(.8, .5, .3))
@case("Zombie_UpdateDolphinRider")
def rides(c):
    z = c.zombie; p = c.rng.choice(c.plants); c.put(z + 0x24, 14); c.put(z + 0x28, c.pick(0x32, 0x33, 0x33, 0x34, 0x34, 0x35, 0x37, 0x37)); c.byte(z + 0xB8, c.yes(.2)); c.byte(z + 0xBA, 1); c.byte(z + 0x51, 0); c.move(z, c.now(p + 8) + c.pick(-10, 5, 20, 40, 60) if c.yes(.8) else c.pick(5, 10, 300, 681, 710), None, c.now(p + 0x1C)); c.put(z + 0x64, c.pick(0, 0, 2)); c.put(p + 0x24, c.pick(0, 23, 23)); c.moment(z + 0x118, c.pick(.3, .3, .56, .64)); c.yes(.3) and c.pitches()
    [c.put(q + 0x24, 0) for q in c.plants if q != p]
@case("Zombie_UpdateWalk")
def settles(c): c.put(c.zombie + 0x30, struct.unpack("<f", struct.pack("<I", c.m.u32(c.zombie + 0x30)))[0] + c.pick(-3, -.6, -.3, .3, .6, 3)); c.put(c.zombie + 0x1C, c.m.u32(c.zombie + 0x1C))
@case("Zombie_UpdateAnimation", chance=.3)
def pole(c):
    z = next(x for x in c.zombies if c.m.u32(x + 0x24) == 22); c.give("zombie", z); c.put(z + 0x28, c.pick(0, 1, 0x42)); c.put(z + 0x114, c.pick(0, 0, 5)); c.put(z + 0xCC, 850); c.put(z + 0xC8, c.pick(850, 200, 200)); data = c.m.u32(c.animation(z + 0x118) + 0xC); picture = c.m.u32(c.pick(0x72EC48, 0x72EE94))
    for t in (c.m.u32(data) + 0xC * n for n in range(c.m.u32(data + 4))):
        if c.m.read(c.m.u32(t), 21) == b"Zombie_catapult_pole\0": [c.put(c.m.u32(t + 4) + 0x2C * n + 0x20, picture) for n in range(c.m.u32(t + 8))]
@case("Zombie_Initialise", chance=.6)
def comes(c):  # every kind on the lawn and only shown; a sled's team one after the other; before there is a player
    kind = c.pick(14, 14, 11, 15, 13, 13, 12, 16, 17, 9, 23, 23, 32, 23, 23, 23, 20, 8, 1, 18, 3, 3, 26, 26, 27, 28, 29, 24); c.stack[1] = kind; c.stack[4] = c.pick(0, 3, 3, -2, -3) & 0xFFFFFFFF; c.put(c.app + 0x918, c.pick(0, 0, 0, 33, 17)); c.put(c.board + 0x5568, c.pick(5, 48, 36, 40)); c.put(c.m.user + 0x50, c.pick(5, 25, 25, 36)); c.yes(.1) and c.put(c.app + 0x918, 25); i = c.m.u32(0x7E2E00 + 0x9C0); c.put(0x7E2E00 + 4 * i, *(c.rng.getrandbits(32) for _ in range(min(6, 624 - i))))
    if kind == 13: z = c.rng.choice(c.zombies); c.stack[3] = z; n = c.rng.randrange(4); c.put(z + 0xF4, *(c.m.u32(x + 0x164) if k < n else 0 for k, x in enumerate(c.zombies[:3])))
    if kind == 1: c.put(c.app + 0x94C, 0)
    if kind == 20 and c.yes(.4): [c.put(c.board + 0x180 + 4 * n, 2) for n in range(54)]  # nowhere to land
    if kind in (15, 23, 32) and c.yes(.5):  # the rare throws of the dice: a jack that comes early, the giant with another thing in its hand
        i = c.m.u32(0x7E2E00 + 0x9C0); c.put(0x7E2E00 + 4 * i, *(c.rng.randrange(0, 4) * 0x01000000 for _ in range(min(12, 624 - i)))) if c.yes(.5) else None
    if kind == 24 or c.yes(.1): c.put(c.app + 0x918, c.pick(61, 65, 70))
@case("Zombie_UpdateDolphinRider", chance=.15)
def too_high(c):  # in the middle of its jump there is a tall nut
    z = c.zombie; p = c.rng.choice(c.plants); c.put(z + 0x24, 14); c.put(z + 0x28, 0x34); c.put(z + 0x64, 0); c.byte(z + 0xB8, 0); [c.put(z + n, 0) for n in (0xB0, 0xB4)]; c.move(z, c.now(p + 8) + c.pick(-40, -20, 0, 10, 30, 50), None, c.now(p + 0x1C)); c.moment(z + 0x118, .3); [c.put(q + 0x24, 23) for q in c.plants]; [c.byte(p + n, 0) for n in (0x141, 0x142)]; c.put(p + 0x134, 0)
@case("Zombie_BungeePickTarget", chance=.15)
def beans(c): [c.put(p + 0x24, 35) for p in c.plants if c.yes(.7)]
@case("Plant_Draw", chance=.15)
def pot(c): p = c.plant; c.put(p + 0x24, 33); c.byte(p + 0x144, c.yes(.6)); c.byte(c.m.u32(c.app + 0x3A0) + 0x38, 0); c.put(c.animation(p + 0x94) + 8, 0.0); c.put(c.animation(p + 0x94) + 0x18, c.pick(0, 1, 5))
@case("Plant_FindTarget", chance=.15)
def through_gates(c):
    c.mode(26); p = c.plant; c.put(p + 0x24, c.pick(0, 7, 5, 18))
    for z in c.zombies: c.put(z + 0x24, 0); c.put(z + 0x28, 0); c.put(z + 0x64, 0); c.byte(z + 0xBA, 1); c.move(z, c.rng.randrange(-60, 850), None, c.get("row") + c.pick(0, 0, 1, -1))
    for g in c.items: c.put(g + 8, c.pick(4, 4, 5, 5)); c.put(g + 0x10, c.rng.randrange(9), c.rng.randrange(5))
@case("Plant_MagnetPull", chance=.3)
def eating(c): [c.byte(z + 0x51, c.yes(.5)) for z in c.zombies]
@case("Plant_UpdateByType", chance=.15)
def crumbles(c): c.pitches(); c.put(c.plant + 0x130, 0x3D); c.byte(c.plant + 0x144, 1); c.byte(c.plant + 0x142, 0); c.mode(0, 3)
@case("Plant_UpdateFumeOrGloom")
def puffs(c): c.put(c.plant + 0x24, c.pick(10, 42, 46, 46)); c.put(c.plant + 0x3C, 0x12); c.put(c.plant + 0x54, c.pick(0, 0x46, 0x20, 0x4B, 0x33))
@case("Zombie_DancersMissing", chance=.2)
def all_there(c): c.put(c.zombie + 0xF4, *(c.pick(c.m.u32(x + 0x164), c.m.u32(x + 0x164), 0) if c.yes(.2) else c.m.u32(x + 0x164) for x in c.rng.sample(c.zombies, 4)))
@case("Zombie_IsSlowed")
def leader_slowed(c):  # one of its group is slowed, or its leader
    z = c.zombie; boss = c.rng.choice([x for x in c.zombies if x != z]); c.put(z + 0x24, 9); c.put(z + 0xF0, c.m.u32(boss + 0x164)); c.put(z + 0xAC, 0); c.put(boss + 0xAC, c.pick(0, 1, 300)); c.put(boss + 0xF4, *(c.m.u32(x + 0x164) for x in c.rng.sample(c.zombies, 4)))
@case("Zombie_PlayDeath")
def among_many(c): c.put(c.zombie + 0x24, c.pick(0, 0, 2, 4)); c.put(c.zombie + 0x28, 0); c.put(c.zombie + 0xAC, 0); c.byte(c.zombie + 0xBD, 0); c.alive(c.pick(3, 5, 6, 7, 30)); c.m.u32(c.zombie + 0x118)
@case("Zombie_DamageBody", chance=.25)
def giant_hit(c): z = c.zombie; c.put(z + 0x24, c.pick(12, 22, 25, 23)); c.put(z + 0xCC, 1350); c.put(z + 0xC8, c.pick(900, 905, 910, 450, 455, 460)); c.put(z + 0x28, 0); c.give("damage", c.pick(1, 10, 20, 40)) if "damage" in c.args else None
@case("Zombie_UpdateCatapult", chance=.3)
def throws(c): c.put(c.zombie + 0x24, 22); c.put(c.zombie + 0x114, c.pick(1, 2, 3, 4, 5))
@case("Zombie_UpdateFrame", chance=.08)
def frames(c): c.put(c.zombie + 0x24, c.pick(3, 5, 21, 15, 13, 24, 0))
@case("Zombie_UpdateJackInTheBox")
def pops(c): c.pitches() if c.yes(.7) else None; c.put(c.zombie + 0x24, 15); c.put(c.zombie + 0x28, c.pick(15, 16, 16)); c.put(c.zombie + 0x68, c.pick(1, 0, 80, 40)); c.over(c.zombie + 0x118); c.byte(c.zombie + 0xBA, 1); c.byte(c.zombie + 0xB8, c.yes(.4))
@case("Zombie_UpdateDigger")
def digs(c): c.pitches() if c.yes(.5) else None; c.put(c.zombie + 0x24, 17); c.put(c.zombie + 0x28, c.rng.randrange(32, 38)); c.put(c.zombie + 0x68, c.pick(0, 1, 0x1E, 0x1E, 0x1F, 0x14, 130)); c.byte(c.zombie + 0xBA, 1)
