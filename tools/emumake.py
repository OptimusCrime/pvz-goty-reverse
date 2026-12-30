"""For tools/emutest.py: how the game's screens are made and ended, on the bench of the dialogs (emudialogs.py).

A screen is made in empty room, with the framework's and the game's own buttons. For the ending there is a block of its own, whose buttons, texts and lists the cases fill in; each may be missing.
"""
from emuhints import hint
SCREENS = ("StoreScreen", "SeedChooser", "ChallengeScreen", "AwardScreen", "AlmanacScreen", "MainMenu", "CreditScreen", "Scrollbar", "ScreenOverlay", "UserDialog")
PREFIXES = ("game/make_",)
# what the ending of a screen looks at: buttons, stone buttons, texts
CHILDREN = {"StoreScreen": (0x1D4, 0x1D8, 0x1DC, 0x1E0), "SeedChooser": (), "ChallengeScreen": (0xA0, *range(0xA4, 0xA4 + 4 * 74, 4)), "MainMenu": (), "CreditScreen": (0xC0, 0xC4, 0xC8), "UserDialog": (0x194, 0x198, 0x19C)}

def numbers(b):
    """Matrices, places and colours for the small sums (basics_math.cpp)."""
    m = b.m; row = m.alloc(0x100); [m.put(row + 4 * i, float((1, 0, 5, .5, 2, -3, 0, .2, 1)[i % 9])) for i in range(40)]; colours = m.alloc(0x80); [m.put(colours + 16 * i, *v) for i, v in enumerate(((255, 255, 255, 255), (100, 0, 30, 128), (-5, 300, 20, 255), (1, 2, 3, 4)))]
    for kind, places in (("float*", [row, row + 36, row + 72]), ("Spot*", [row, row + 36, row + 72]), ("Colour*", [colours + 16 * i for i in range(5)])): b.places.setdefault(kind, places)

@hint("Hit_AsPlant")
def pointed(b, pokes, mine, give, rng, exact):
    m = b.m; plant = rng.choice(b.places["Plant*"]); give("hit", b.places["Hit*"][0]); pokes[b.places["Hit*"][0], 4] = plant; pokes[plant + 0x24, 4] = rng.choice((11, 11, 3)); pokes[m.app + 0x918, 4] = rng.choice((43, 0))
@hint("ZombiePool_Clear")
def links(b, pokes, mine, give, rng, exact):  # what hung on them is gone already, or still there
    pool = b.m.u32(b.m.effects + 12); there = [i for i in (b.m.u32(b.m.u32(pool) + 0x30C * k + 0x308) for k in range(b.m.u32(pool + 4))) if i >> 16]
    for z in b.places["Zombie*"]:
        if rng.random() < .5: pokes[z + 0x110, 4] = rng.choice((0, 0x12340001, 0x1234FFFF, *there[:2]))
@hint("Board_FreeFinished")
def gone(b, pokes, mine, give, rng, exact):
    for z in b.places["Zombie*"]: pokes[z + 0xEC, 1] = rng.randrange(2); links(b, pokes, mine, give, rng, exact)
@hint("Image_FillEdges")
def edges(b, pokes, mine, give, rng, exact):
    picture = rng.choice(b.credits.pictures); give("picture", picture); pokes[picture, 4] = b.credits.readable; pokes[picture + 0x51, 1] = rng.random() < .8; pokes[b.credits.answer + 0x54, 4] = rng.choice((0, 0x3FF80000))
    if rng.random() < .1: pokes[picture + 0x38, 4] = 0
    if rng.random() < .1: pokes[picture + rng.choice((0x24, 0x28)), 4] = 0

class Makes:
    def __init__(self, d):
        self.d = d; m = self.m = d.m; b = d.b; self.block = m.alloc(0x6000); m.write(self.block, bytes(0x6000)); m.call(0x54FFA0, ecx=self.block); m.put(self.block, d.w.tables["Widget"]); m.put(self.block + 0x20, d.manager, d.parent)
        b.fixed |= {self.block + at for at in (0, 4, 0xC, 0x10, 0x14, 0x18, 0x1C, 0x20, 0x24, 0x78, 0x7C, 0x80)}
        b.places |= {f"{k}*": [self.block] for k in SCREENS}
        n = d.noted; n(0x449CA0, "end effects", 4, (), "i"); n(0x461020, "song", 4, ("esi", "eax", "ecx"), "iiii"); n(0x5215C0, "pictures", 0, ("eax", "edi"), "it", lambda x: 1); n(0x5239D0, "sound number", 4, ("esi",), "ii"); n(0x45BC00, "unlock", 8, ("ecx",), "iii"); n(0x44EB90, "sync player", 4, ("ecx",), "ib")
    def case(self, pokes, rng, name, give, names):
        d, m, a = self.d, self.m, self.block; kind = name.split("_")[0]; d.level(pokes, rng)
        if name.endswith(("_Destruct", "_Delete")):
            for at in CHILDREN.get(kind, ()): pokes[a + at, 4] = rng.choice((0, *d.children))
        give("how", rng.randrange(4)); special = getattr(self, name, None); special and special(pokes, rng, give)
