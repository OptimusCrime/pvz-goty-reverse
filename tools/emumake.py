"""For tools/emutest.py: how the game's screens are made and ended, on the bench of the dialogs (emudialogs.py).

A screen is made in empty room, with the framework's and the game's own buttons. For the ending there is a block of its own, whose buttons, texts and lists the cases fill in; each may be missing.
"""
from emuhints import hint
SCREENS = ("StoreScreen", "SeedChooser", "ChallengeScreen", "AwardScreen", "AlmanacScreen", "MainMenu", "CreditScreen", "Scrollbar", "ScreenOverlay", "UserDialog")
INSIDE = {"ChallengeScreen_Construct": [0x460E10]}  # what the original has within itself: there the function of its own is no stand-in either
WIDE = {"Board_Construct": 0x200000, "MainMenu_Construct": 0x400000}  # so much room for what is made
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
        table = m.alloc(0x40); self.voices = m.alloc(4); m.put(self.voices, table); [m.put(table + 4 * i, d.slot(f"voices {4 * i:#x}", 4)) for i in range(16)]
        self.message = m.alloc(0x400); m.write(self.message, bytes(0x400))
        # the list of names in the dialog of the players, whose lines are texts of their own, and the players themselves, a tree in which every one stands right of the one before
        self.names = d.w.new("List", 0x200); lines = m.alloc(0x200); m.write(lines, m.read(m.u32(self.names), 0x200)); m.put(self.names, lines)
        def line(x): t = d.texts[1 + x.arg(1) % 4]; d.w.note(f"line {x.arg(1)}"); x.write(x.arg(0), x.read(t, 0x1C)); x.ret(x.arg(0), 8)
        def lines_left(x): d.w.note("lines?"); x.ret(x.u32(d.w.number) % 4, 0)
        added = d.slot("add line", 8, spec="tb"); m.put(lines + 0x120, d.w.stub(line)); m.put(lines + 0x124, added); m.put(lines + 0x13C, d.slot("remove line", 4)); m.put(lines + 0x14C, d.slot("select", 4)); m.put(lines + 0x12C, d.w.stub(lines_left)); b.fixed.add(self.names)
        size = 0x64C0; self.players = m.alloc(0x40); self.player_nodes = m.alloc(size * 11); m.write(self.player_nodes, bytes(size * 11)); proxy = m.alloc(4); m.put(proxy, self.players + 4); last = self.player_nodes + size * 10; m.put(self.players + 4, proxy); m.put(self.players + 0x1C, last, 10); m.write(last + 0x64B9, b"\1")
        for i in range(10): n = self.player_nodes + size * i; m.put(n, last, n - size if i else last, n + size); m.write(n + 0x34, b"Name%d" % i); m.put(n + 0x44, 5, 15)
        d.noted(0x558E10, "key of the field", 4, ("ecx",), "ii"); d.noted(0x5282D0, "lines of a text", 0, (), "itriibbiiii")
        # answers that are fractions come on the unit for them: small functions that load a number and return
        self.fractions = m.alloc(0x40); self.gives = [m.alloc(16) for _ in range(3)]
        for i, take in enumerate((0, 0, 12)): m.write(self.gives[i], b"\xDD\x05" + (self.fractions + 8 * i).to_bytes(4, "little") + (b"\xDC\x44\x24\x08" if take else b"") + b"\xC2" + take.to_bytes(2, "little"))
        m.write(0x5DDF20, b"\xE9" + (self.gives[2] - 0x5DDF25 & 0xFFFFFFFF).to_bytes(4, "little"))  # a number out of the settings
        m.put(d.program + 0xE0, *self.gives[:2]); m.put(d.fonts + 0x40, d.slot("scale of a font", 8))
        self.licence = m.alloc(0x40)  # the licence client itself is not run: only its yes or no
        # the program as a whole: the framework below it and the parts it ends
        for at, name, regs in ((0x637CE0, "make the framework's", ("ecx",)), (0x637FE0, "end the framework's", ("ecx",)), (0x5D4520, "shut down", ("ecx",)), (0x5DC7F0, "delete what waits", ("ecx",)), (0x63E130, "end service", ("ecx",)), (0x453E30, "delete word", ("esi",)), (0x51EE30, "triangles", ()), (0x5245B0, "free particles", ()), (0x52A2E0, "free trails", ()), (0x5219E0, "free pools", ()), (0x44B600, "free filtered", ()), (0x47B910, "free animations", ()), (0x477E30, "free cards", ("eax",)), (0x45C5B0, "clear cards", ("esi",)), (0x453FF0, "remove board", ("edi",))):
            d.noted(at, name, 0, regs, "i" * len(regs))
        d.noted(0x449B50, "end the effects", 4, (), "i"); d.noted(0x40C110, "save board", 4, (), "i"); d.noted(0x470430, "save player", 4, (), "i"); d.noted(0x6A209A, "clock", 0, (), "i")
        m.put(0x6D5074, d.w.stub(lambda x: (d.w.note(f"module {x.arg(0)}"), x.ret(x.u32(d.w.number), 4))[1])); m.put(0x6D52A0, d.w.stub(lambda x: (d.w.note(f"pointer picture {x.arg(0)}, {x.arg(1)}"), x.ret(x.u32(d.w.number), 8))[1])); self.whole = m.alloc(0x40); self.ring = m.alloc(0x60); self.groups = m.alloc(4); own = m.alloc(0x40); m.put(self.groups, own); m.put(own + 0x18, d.slot("free group", 4, spec="t")); self.own = m.alloc(0x200); m.put(self.own + 0x134, d.slot("end dialog", 4))
        end = m.u32(m.app + 0x6AC); self.roles = m.alloc(0x50 * 9)
        for i in range(9): node = self.roles + 0x50 * i; key = f"CREDITS_ROLES{i + 1}".encode(); m.write(node, bytes(0x50)); m.put(node, end, node - 0x50 if i else end, node + 0x50 if i < 8 else end); m.write(node + 0x10, key); m.put(node + 0x20, len(key), 15)
        b.fixed |= {self.block + at for at in (0, 4, 0xC, 0x10, 0x14, 0x18, 0x1C, 0x20, 0x24, 0x78, 0x7C, 0x80)}
        b.places |= {f"{k}*": [self.block] for k in SCREENS}
        n = d.noted; n(0x449CA0, "end effects", 4, (), "i"); n(0x461020, "song", 4, ("esi", "eax", "ecx"), "iiii"); n(0x5215C0, "pictures", 0, ("eax", "edi"), "it", lambda x: 1); n(0x5239D0, "sound number", 4, ("esi",), "ii"); n(0x45BC00, "unlock", 8, ("ecx",), "pii"); n(0x403AE0, "pictures of the pages", 0, ("ecx", "eax"), "ii"); n(0x5DDE30, "yes or no", 8, ("ecx",), "itb", lambda x: 0xABCD00 | d.w.bit()); n(0x00535970, "zombie maker", 4, ("ecx",), "i", lambda x: d.children[11]); n(0x63E300, "bought?", 0, ("ecx",), "i", lambda x: 0xABCD00 | d.w.bit()); n(0x44EB90, "sync player", 4, ("ecx",), "ib")
    def widen(self, size):
        """More room for what a function makes than the bench has."""
        b, first = self.d.b, self.d.b.end; b.end = max(first, b.free + size); b.base |= {p: self.m.read(p << 12, 4096) for p in range(first >> 12, b.end + 4095 >> 12) if p not in b.base}
    def Board_Destruct(self, pokes, rng, give):
        d, m, board = self.d, self.m, self.m.board; pick = lambda *some: rng.choice((0, *some)); give("board", board)
        pokes.update({(board + 0x160, 4): pick(*d.stones), (board + 0x164, 4): pick(*d.stones), (board + 0x16C, 4): pick(d.tip), (board + 0x170, 4): pick(*d.children), (board + 0x174, 4): pick(self.message), (self.message, 4): m.app, (self.message + 0x44, 4): pick(*d.children)})
        [d.text(d.tip + 0x1C * i) for i in range(3)]
        if rng.random() < .3: pokes[board + 0x160, 4] = 0
        for at in (0xA8, 0xC4, 0xE0, 0xFC, 0x118, 0x134, 0x158):
            if rng.random() < .15: pokes[board + at, 4] = 0
    Board_Delete = Board_Destruct
    def case(self, pokes, rng, name, give, names):
        name in WIDE and self.widen(WIDE[name])
        d, m, a = self.d, self.m, self.block; kind = name.split("_")[0]; d.level(pokes, rng); self.program(pokes, rng)
        if name.endswith(("_Destruct", "_Delete")):
            for at in CHILDREN.get(kind, ()): pokes[a + at, 4] = rng.choice((0, *d.children))
        give("how", rng.randrange(4)); special = getattr(self, name, None); special and special(pokes, rng, give)
    def ButtonListener_ButtonPressTwice(self, pokes, rng, give): give("part", self.d.w.listeners["Button"])
    def AlmanacScreen_Construct(self, pokes, rng, give):
        m = self.m; pokes[m.app + 0x868, 4] = rng.choice((0, m.board, m.board)); pokes[m.board + 0x164, 1] = rng.randrange(2)
    def program(self, pokes, rng):
        """What the screens ask the program and the player when they are made."""
        m, user, app, pick = self.m, self.m.user, self.m.app, rng.choice; flags = lambda at, n, share: pokes.update({(at + i, 1): int(rng.random() < share) for i in range(n)})
        pokes.update({(app + 0x94C, 4): pick((0, *[user] * 7)), (app + 0x868, 4): pick((0, m.board, m.board)), (app + 0x918, 4): pick((0, 0, 0, 0, 22, 31, 43, 50, 71, 71, 15, 60)), (app + 0x91C, 4): pick((2, 2, 3, 1)), (app + 0x9E0, 4): pick((0, 1)), (app + 0x998, 4): pick((0, 0, self.block)), (user + 0x50, 4): pick((rng.randrange(1, 51), 5 * rng.randrange(11), 5 * rng.randrange(11), 41, 42, 1)), (user + 0x58, 4): pick((0, 0, 1)), (user + 0x374, 4): pick((0, 1)), (m.board + 0x164, 1): rng.randrange(2)})
        flags(app + 0x915, 1, .5); flags(app + 0x9E4, 1, .5); flags(user + 0x24, 21, pick((0, .2, 1))); flags(user + 0x39, 21, pick((0, .3, 1))); pokes.update({(user + at, 4): pick((0, 1)) for at in range(0x354, 0x364, 4)})
        bank = m.u32(m.board + 0x15C); pokes[bank + 0x24, 4] = pick((0, 1, 6)); music = m.u32(app + 0x95C); pokes.update({(music + 8, 4): pick((6, 7, 8, 1, 2)), (music + 4, 4): pick((0, self.voices, self.voices)), **{(music + at, 4): pick((0xFFFFFFFF, 5)) for at in (0xC, 0x10, 0x14)}})
    def ChallengeScreen_Construct(self, pokes, rng, give): give("page", rng.randrange(4))
    def AwardScreen_Construct(self, pokes, rng, give):
        give("kind", rng.choice((0, 0, 0, 1, 2, 3))); give("achievements", rng.randrange(2)); user, app, way = self.m.user, self.m.app, rng.random()
        if way < .2: give("kind", 0); give("achievements", 0); pokes[app + 0x94C, 4] = user
        if way < .06: pokes.update({(user + 0x58 + 4 * i, 4): 99 for i in range(1, 100)}); pokes[user + 0x58, 4] = 1; pokes[app + 0x918, 4] = 31  # every trophy there is
        elif way < .2: pokes.update({(user + 0x50, 4): rng.choice((24, 25, 25, 26)), (user + 0x58, 4): 0, (app + 0x918, 4): 0, (app + 0x9E4, 1): 0, (app + 0x998, 4): rng.choice((0, 0, self.licence)), (app + 0x9E0, 4): rng.choice((0, 1, 1, 1)), (user + 0x374, 4): rng.choice((0, 1))})
    def ChallengeScreen_Destruct(self, pokes, rng, give): pokes[self.block + 0x1DC, 4] = rng.choice((0, self.d.tip, self.d.tip)); [self.d.text(self.d.tip + 0x1C * i) for i in range(3)]
    def Pointer_Construct(self, pokes, rng, give):
        if rng.random() < .5: pokes.update({(self.m.app + 0x868, 4): self.m.board, (self.m.app + 0x918, 4): 30})
    def CreditScreen_Construct(self, pokes, rng, give):
        """The table of texts holds the names of so many roles; some are a single hyphen."""
        m, end = self.m, self.m.u32(self.m.app + 0x6AC); pokes[self.d.wordy, 4] = rng.randrange(5)
        count = rng.randrange(1, 9); pokes[end + 4, 4] = rng.choice((end, self.roles, self.roles, self.roles)); pokes[self.roles + 0x50 * count + 8, 4] = end; pokes[m.app + 0xD4, 4] = rng.choice((0x3FE00000, 0x3FA00000, 0))
    def CreditScreen_Destruct(self, pokes, rng, give): give("screen", self.block)
    CreditScreen_Delete = CreditScreen_Destruct
    def user_dialog(self, pokes, rng, give):
        d, a = self.d, self.block; d.widget(pokes, rng, a, "UserDialog"); pokes.update({(a + 0x194, 4): self.names, (a + 0x198, 4): d.children[3], (a + 0x19C, 4): d.children[4], (a + 0x1A0, 4): rng.choice((0, 3, 7, 8, 8, 9)), (self.names + 0xFC, 4): rng.choice((0xFFFFFFFF, 0, 1, 5, 9))})
        give("place", a); give("listPart", a + 0x18C); give("editPart", a + 0x190); give("listenerPart", a + 0xA0); give("result", d.texts[0]); give("row", rng.randrange(10)); give("clicks", rng.randrange(1, 3)); give("button", rng.choice((0, 0, 1, 1, 2, 1000)))
    UserDialog_Resize = UserDialog_Removed = UserDialog_SelectedName = UserDialog_RowDeleted = UserDialog_RowClicked = UserDialog_ButtonReleased = UserDialog_TextEntered = user_dialog
    def UserDialog_Construct(self, pokes, rng, give):
        m, d = self.m, self.d; pokes[m.app + 0x948, 4] = self.players; size = 0x64C0; last = self.player_nodes + size * 10; count = rng.randrange(1, 11); pokes[self.player_nodes + size * (count - 1) + 8, 4] = last; pokes[last, 4] = rng.choice((last, self.player_nodes, self.player_nodes))
        k = rng.randrange(count); pokes.update({(m.user + 4, 4): 0x656D614E, (m.user + 8, 4): 0x30 + k, (m.user + 0x14, 4): 5, (m.user + 0x18, 4): 15}); give("place", self.block)
        if rng.random() < .2: pokes.update({(m.user + 4, 4): d.long, (m.user + 0x14, 4): 38, (m.user + 0x18, 4): 47})  # a long one
        give("app", m.app)
    def field(self, pokes, rng, give):
        d = self.d; a = d.w.kinds["Edit*"][0]; give("field", a); pokes.update({(a + 0x14C, 4): d.objects["BaseDialog"], (a + 0x150, 1): rng.random() < .6, (d.objects["BaseDialog"] + 0x158, 4): rng.choice((29, 31, 32))}); give("letter", rng.choice(b"azAZ 5@[`{" )); give("key", rng.choice((0x1B, 0x1B, 0x41, 0xD)))
        give("dialog", d.objects["BaseDialog"])
    EditField_KeyDown = EditField_KeyChar = NameField_Construct = field
    def GameApp_Construct(self, pokes, rng, give): give("app", self.block)
    def GameApp_Destruct(self, pokes, rng, give):
        d, m, a = self.d, self.m, self.block; pick = lambda *some: rng.choice((0, *some)); give("app", a); parts = d.children
        for i, at in enumerate((0x868, 0x86C, 0x870, 0x874, 0x878, 0x87C, 0x880, 0x948, 0x94C)): pokes[a + at, 4] = pick(*parts)
        for i in range(10): pokes[a + 0x9B0 + 4 * i, 4] = pick(self.whole)
        for at in (0x884, 0x95C, 0x950, 0x938, 0x93C, 0x940, 0x944, 0x998): pokes[a + at, 4] = pick(self.message)
        pokes.update({(self.message, 4): self.whole, (self.message + 4, 4): pick(*parts), (a + 0x320, 4): d.manager, (a + 0x56A, 1): rng.random() < .8, (a + 0x365, 1): rng.random() < .2, (a + 0x734, 4): self.groups, (a, 4): self.own})
        for at in (0x8C0, 0x8DC, 0x8F8, 0x974, 0x9F8): long = rng.random() < .3; pokes.update({(a + at + 4, 4): d.long if long else 0x41424344, (a + at + 0x14, 4): 38 if long else 4, (a + at + 0x18, 4): 47 if long else 15})
        for at in (0x888, 0x8A4): n = pick(1, 2); pokes[a + at, 4] = self.whole; pokes[a + at + 0x14, 4] = self.ring; pokes[a + at + 0x18, 4] = n; pokes[self.ring, 4] = self.ring + 0x20 if n else self.ring; pokes[self.ring + 0x20, 4] = self.ring + 0x40 if n > 1 else self.ring; pokes[self.ring + 0x40, 4] = self.ring
    GameApp_Delete = GameApp_Shutdown = GameApp_Destruct
    def GameApp_Init(self, pokes, rng, give):
        """Every part of the start is only noted; what is asked is answered both ways. The table of the program notes the two places it is asked for."""
        d, m, a = self.d, self.m, self.block; share = lambda p: int(rng.random() < p); give("app", a)
        pokes.update({(a, 4): self.own, (a + 0x320, 4): d.manager, (a + 0x734, 4): self.groups, (a + 0x374, 4): 0x1234, (a + 0xC0, 4): 800, (a + 0xC4, 4): 600, (a + 0x915, 1): share(.5), (0x731C50, 4): a, (0x731CDC, 4): a})
        pokes.update({(self.answers + 4 * i, 4): v for i, v in enumerate((share(.4), rng.choice((6, 6, 7)), rng.choice((31, 32, 33, 2)), share(.9), share(.9), share(.5), rng.randrange(100)))})
        if rng.random() < .3: pokes.update({(a + 0x9FC, 4): d.long, (a + 0xA0C, 4): 38, (a + 0xA10, 4): 47})
        else: pokes.update({(a + 0x9FC, 4): 0, (a + 0xA0C, 4): 0, (a + 0xA10, 4): 15})
        pokes[a + 0x86C, 4] = rng.choice((0, d.children[0])); pokes[a + 0x95C, 4] = self.message
        for at in (0x56D, 0x365, 0x954): pokes[a + at, 1] = share(.06)
        late = rng.choice((0, 0, 0, a + 0x56D, a + 0x365, a + 0x954)); early = rng.random() < .3; pokes.update({(self.answers + 0x20, 4): late * early, (self.answers + 0x24, 4): late * (not early)})
    GameApp_LoadingThread = GameApp_Init
    def Game_Main(self, pokes, rng, give):
        """Steam is there or not, the list of resources here, above, in both places or in none."""
        a = self.block; pokes.update({(a, 4): self.own, (a + 0xAC, 4): 0, (a + 0xB0, 4): 15, (0x731C85, 1): 0, (0x731C50, 4): 0}); pokes.update({(self.answers + 4 * i, 4): rng.randrange(2) for i in range(7)})
    def main_program(self):
        """What the program's first function calls: Steam, the making of the app, the question for a file."""
        d, m, n = self.d, self.m, self.d.noted; answer = lambda x, i: x.u32(self.answers + 4 * i); client = m.alloc(4); table = m.alloc(0x60); m.put(client, table); m.put(table + 0x54, d.slot("Steam's warnings go to", 4, spec="i"))
        def ends(x):  # the third step; the app may be gone behind it
            d.w.note("step 3"); x.put(0x731C50, x.ecx * answer(x, 3)); x.ret(0, 0)
        for at, code in ((0xC4, d.slot("step 1", 0)), (0xC0, d.slot("step 2", 0)), (0xA8, d.w.stub(ends)), (0x44, d.slot("delete the app", 4, spec="i"))): m.put(self.own + at, code)
        m.put(0x6D547C, d.w.stub(lambda x: (d.w.note("Steam?"), x.ret(answer(x, 0), 0))[1])); m.put(0x6D5490, d.w.stub(lambda x: (d.w.note("Steam's client"), x.ret(client, 0))[1]))
        n(0x4536D0, "make the app", 4, (), "", lambda x: self.block); n(0x606B20, "is there", 0, (), "ti", lambda x: answer(x, 1 + (x.read(self.letters_at(x, x.arg(0)), 2) == b"..")))
    def letters_at(self, x, text): return x.u32(text + 4) if x.u32(text + 0x18) > 15 else text + 4
    def beginnings(self):
        """The parts the start calls, only noted: other functions need some of them as they are, so the start has a bench of its own."""
        d, m, n = self.d, self.m, self.d.noted; self.answers = m.alloc(0x40); m.write(self.answers, bytes(0x40)); answer = lambda i: lambda x: x.u32(self.answers + 4 * i); self.main_program()
        def path(x): a = x.arg(0); t = (b"C:/here/", b"C:/")[x.u32(self.answers + 24) & 1]; x.write(a, bytes(0x1C)); x.write(a + 4, t); x.put(a + 0x14, len(t), 15); d.w.note("folder of the player"); x.ret(a, 0)
        def closing(x, place=0x20):  # closing in the middle of loading
            at = x.u32(self.answers + place)
            if at: x.write(at, b"\1")
        m.put(0x6D52A4, d.w.stub(lambda x: (d.w.note(f"ask {x.arg(0):x} {x.arg(1):x} {x.arg(2):x} {x.arg(3)}"), x.ret(x.u32(self.answers + 4), 16))[1])); d.b.asks = True; m.put(0x6D5070, d.w.stub(lambda x: (d.w.note(f"start {x.arg(0):x} {x.arg(1)}"), x.ret(x.u32(self.answers + 8), 8))[1]))
        def spoken(x):  # a short word or a long one
            long = x.u32(self.answers + 24) & 1; at = x.alloc(48) if long else 0; long and x.write(at, b"a language of a very long name\0"); x.write(x.esi, bytes(28)); long and x.put(x.esi + 4, at); x.put(x.esi + 0x14, 30 * long, 47 if long else 15)
        m.put(self.own + 0xAC, d.slot("prepare properties", 0)); m.put(self.own + 0x1AC, d.slot("resource error", 4)); n(0x527D50, "translate", 0, ("esi", "ecx"), "ic", lambda x: x.esi, spoken)
        n(0x612510, "cache there?", 0, ("ecx",), "i", answer(0)); n(0x612410, "make cache", 0, ("ecx",), "i"); n(0x612530, "leave cache", 0, ("ecx",), "i"); m.replace(0x605490, path); self.d.b.silent.add(m.stand_ins[0x605490])
        n(0x5DDD30, "read properties", 0, ("ecx",), "i"); n(0x63BA60, "start framework", 0, ("ecx",), "i"); n(0x60D780, "read list", 4, ("ecx",), "it", answer(3)); n(0x5215C0, "group", 0, ("eax", "edi"), "it", answer(4)); n(0x5DDEC0, "setting", 8, ("ecx",), "iti", answer(6))
        n(0x49C1F0, "make title", 8, (), "ii", lambda x: d.children[0]); n(0x460540, "make music", 0, ("eax",), "i", lambda x: x.eax); n(0x523670, "make sound", 0, ("ecx",), "i", lambda x: x.ecx); n(0x4499F0, "make effects", 0, ("eax",), "i"); n(0x6A05C2, "seconds", 0, (), "i")
        n(0x47B7F0, "table of animations", 0); n(0x47B660, "load animation", 0, (), "ii"); n(0x527B00, "texts", 0, ("eax",), "i"); n(0x5DD8A0, "properties", 12, ("ecx",), "itii"); n(0x606290, "locale", 0, (), "t"); n(0x60F380, "count", 4, ("ecx",), "it", answer(6)); n(0x45AF40, "count preload", 0, ("eax",), "i", answer(6))
        n(0x4578F0, "load", 8, ("edi",), "iii", None, closing); n(0x460BF0, "load music", 0, ("ecx",), "i"); n(0x470F40, "pool", 0, ("esi",), "i"); n(0x477D20, "cards", 0, ("edx",), "i"); n(0x52A190, "trails", 0); n(0x524470, "particles", 0, (), "", None, lambda x: closing(x, 0x24)); n(0x45AFE0, "preload", 0, ("ebx",), "i")
        for at in (0x5FCD70,): m.write(at, bytes.fromhex("DB05") + (self.answers + 20).to_bytes(4, "little") + b"\xC3")  # how long something took: nobody reads it
    def OptionsDialog_Construct(self, pokes, rng, give):
        m = self.m; give("place", self.block); give("app", m.app); give("fromMenu", rng.randrange(2)); [self.d.real(self.fractions + 8 * i, rng.choice((0, .3, .65, 1, 1.5, -1))) for i in range(3)]; pokes[m.board + 0x174, 4] = m.u32(m.board + 0x174); pokes[m.app + 0x868, 4] = m.board
        pokes[m.app + 0x918, 4] = rng.choice((0, 0, 0, 42, 43, 50, 1, 15, 16)); pokes[m.app + 0x91C, 4] = rng.choice((2, 2, 3)); pokes[m.app + 0x998, 4] = rng.choice((0, self.licence, self.licence)); pokes[self.licence, 4] = rng.randrange(2); pokes[m.app + 0x9E0, 4] = rng.randrange(1, 3); pokes[m.app + 0x9E4, 1] = rng.random() < .2; pokes[m.user + 0x58, 4] = rng.choice((0, 0, 1)); pokes[m.user + 0x50, 4] = rng.choice((1, 14, 15, 40))
    def ScreenOverlay_Draw(self, pokes, rng, give): pokes[self.block + 0xA0, 4] = self.d.objects["BaseDialog"]; give("g", self.d.w.paper)
    def AchievementsScreen_Destruct(self, pokes, rng, give): give("place", self.block); give("page", self.block); pokes[self.block + 0xA0, 4] = rng.choice((0, self.message)); [pokes.__setitem__((self.message + 4 * i, 4), rng.randrange(50)) for i in range(0x24)]; pokes[self.message, 4] = self.m.app
    AchievementsScreen_Delete = AchievementsScreen_Destruct
