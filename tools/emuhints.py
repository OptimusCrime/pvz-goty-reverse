#!/usr/bin/env python3
"""For tools/emutest.py: states a function needs and that made-up numbers hardly ever make. One function here for one there (or for several), called for every case
before it runs: pokes[address, size] = value writes into the level, give(argument, value) sets an argument by its name. Nothing here changes what is compared.
"""
import struct
f32 = lambda v: struct.unpack("<I", struct.pack("<f", v))[0]
HINTS = {}
def hint(*names): return lambda f: (HINTS.update({n: f for n in names}), f)[1]
def of(b, kind, mine): return next((x for x in mine if x in b.places[kind]), 0)
def body(m, at):
    """The animation that a record names at this place."""
    return m.u32(m.u32(m.u32(m.app + 0x940) + 8)) + 0xA0 * (m.u32(at) & 0xFFFF)
SETTER = 0x59EB00  # one of the original's that writes its argument into its object (at 0x48): as a virtual function of a made-up thing it shows that it was called

@hint("Reanim_FreeAllDefinitions")
def few(b, pokes, mine, give, rng, exact): pokes[0x731C74, 4] = rng.choice((0, 1, 2, 3, 5, 9))  # all 144 take the emulator millions of steps
@hint("Reanim_FreeDefinition")
def atlas(b, pokes, mine, give, rng, exact):
    data = of(b, "AnimationData*", mine); at = b.m.u32(data + 0xC); s = b.scratch
    if at and rng.random() < .5: pokes.update({(at + 0x504, 4): s + 0x80, (s + 0x80, 4): s + 0xA0, (s + 0xA0, 4): SETTER})
    if at and rng.random() < .3: pokes[at + 0x504, 4] = 0
@hint("Reanim_Initialise")
def no_room(b, pokes, mine, give, rng, exact):
    data = of(b, "AnimationData*", mine); tracks = b.m.u32(data + 4)
    if rng.random() < .3 and tracks: pokes[b.m.call(0x521950, edi=0x60 * tracks), 4] = 0  # nothing left of the memory for tracks of this number
@hint("Reanim_Update")
def ends(b, pokes, mine, give, rng, exact):
    m = b.m; a = of(b, "Animation*", mine)
    if rng.random() < .5: pokes.update({(a + 0x14, 1): 0, (a + 0x10, 4): rng.randrange(6), (a + 4, 4): f32(rng.choice((0, .5, 1, 1.5, 2.5, 3.5, -1.5, -.5))), (a + 8, 4): f32(rng.choice((12, -12, 0)))})
    if rng.random() < .3: data = m.u32(a + 0xC); pokes[m.u32(data) + 12 * rng.randrange(m.u32(data + 4)), 4] = 0x6F2F80  # a part that carries another animation
@hint("FloatTrack_Value")
def courses(b, pokes, mine, give, rng, exact):
    """Tracks have the nodes they have, and courses there are: else the original goes on with what lies on its stack."""
    t = of(b, "FloatTrack*", mine); now = lambda at: pokes.get((at, 4), b.m.u32(at)); nodes = now(t)
    count = {0x20: 5, 0x5C: 2}.get(nodes - b.places["FloatTrack*"][0], 0)
    if now(t + 4) > count: pokes[t + 4, 4] = rng.randrange(count + 1)
    for i in range(count):
        for at in (nodes + 20 * i + 12, nodes + 20 * i + 16):
            if now(at) == 8 or now(at) > 13: pokes[at, 4] = rng.choice((0, 1, 2, 3, 4, 5, 6, 7, 9, 10, 11, 12, 13))

@hint("Message_LayOut", "Message_Update")
def letters(b, pokes, mine, give, rng, exact):
    m = b.m; g = b.places["Message*"][0]; kind = rng.choice([m.u32(a) for a in b.places["Animation*"][:6]])
    words = rng.choice((b"", b"a", b"plain", b"one\ntwo", b"a\n\nbcd\n", b"a longer line than fifteen\nb", b"\n")); [pokes.__setitem__((g + 4 + i, 1), c) for i, c in enumerate(words + b"\0")]
    pokes[g + 0x290, 4] = kind; pokes[g + 0x8C, 4] = rng.randrange(1, 19)
    if rng.random() < .2: pokes[m.u32(0x731C78) + 16 * kind + 8, 4] = f32(-12)  # its file has it play backwards
@hint("Message_LayOut")
def with_font(b, pokes, mine, give, rng, exact):
    letters(b, pokes, mine, give, rng, exact); d = b.desk
    if not hasattr(d, "font"): return
    pokes[0x72F2EC, 4] = pokes[0x72EF94, 4] = d.font; pokes[d.answers["font"], 4] = rng.choice((0, 7, 20, 333))
@hint("Message_Update")
def laid_out(b, pokes, mine, give, rng, exact):
    m = b.m; g = b.places["Message*"][0]
    if rng.random() < .3: return
    letters(b, pokes, mine, give, rng, exact); time = rng.choice((100, 103, 105)); pokes[g + 0x294, 4] = time; pokes[g + 0x88, 4] = time + rng.choice((-3, 0, 1, 1, 1, 2, 30)); pokes[g + 0x84, 4] = time + 60
    for i in range(20): a = rng.choice(b.places["Animation*"][:6]); pokes[g + 0x90 + 4 * i, 4] = m.u32(a + 0x9C); pokes[a + 8, 4] = f32(rng.choice((12, -12)))
    if rng.random() < .4: pokes[g + 0x290, 4] = 0x60

@hint("Coin_Collect")
def prize(b, pokes, mine, give, rng, exact):
    m = b.m; c = of(b, "Coin*", mine); pokes[b.desk.long, 4] = rng.randrange(2)
    if rng.random() < .2: pokes.update({(c + 0x38, 1): 0, (c + 0x58, 4): rng.choice((17, 19, 25, 26, 27)), (m.user + 0x37C, 4): 40, **{(m.user + 0x388 + 0x58 * i + 4, 4): rng.choice((0, 0, 0, 0, 0, 1)) for i in range(40)}})
    elif rng.random() < .3: pokes.update({(c + 0x58, 4): rng.randrange(8, 25), (m.app + 0x918, 4): rng.choice((60, 70)), (c + 0x38, 1): 0})
    elif rng.random() < .3: level = rng.choice((4, 24, 34, 44, 35, 50)); pokes.update({(c + 0x58, 4): rng.choice((8, 18, rng.randrange(8, 25))), (m.app + 0x918, 4): 0, (m.user + 0x58, 4): 0, (m.user + 0x50, 4): level, (m.board + 0x5568, 4): level, (c + 0x38, 1): 0})
    elif rng.random() < .2: pokes.update({(c + 0x58, 4): rng.choice((18, 22, 20)), (m.app + 0x918, 4): rng.choice((51, 55, 59)), (c + 0x38, 1): 0})
    elif rng.random() < .4:  # a sun that just pays for a packet
        bank = b.places["Bank*"][0]; pokes.update({(c + 0x58, 4): rng.choice((4, 5, 6)), (c + 0x38, 1): 0, (m.app + 0x918, 4): 0, (m.board + 0x5568, 4): 12, (m.user + 0x50, 4): 12, (bank + 0x24, 4): 6, (m.board + 0x5578, 4): rng.choice((75, 90, 100, 105, 120, 150)), (m.board + 0x5564, 4): rng.choice((0, 1, 3))})
        for i in range(6): pokes[bank + 0x28 + 0x50 * i + 0x34, 4] = rng.choice((0, 1, 2, 5))
    elif rng.random() < .3: pokes.update({(c + 0x58, 4): rng.choice((1, 2)), (m.app + 0x918, 4): 0, (m.user + 0x58, 4): 0, (m.user + 0x50, 4): 11, (m.board + 0x5568, 4): 11, (m.board + 0x55C2, 1): rng.randrange(2), (c + 0x38, 1): 0})
@hint("Coin_UpdateCollected")
def trophies(b, pokes, mine, give, rng, exact):
    if rng.random() < .15: pokes[b.m.app + 0x918, 4] = 0x2B  # the garden
    m = b.m; c = of(b, "Coin*", mine); pokes[b.desk.long, 4] = rng.randrange(2)
    if rng.random() < .5: pokes.update({(c + 0x58, 4): rng.choice((25, 26, 27)), (c + 0x24, 4): f32(rng.choice((35, 36, 34, 200))), (c + 0x28, 4): f32(rng.choice((487, 480, 490))), (m.board + 0x5600, 1): rng.randrange(2), (m.board + 0x5604, 4): rng.choice((0x40, 0x40, 3)), (b.places["Message*"][0] + 0x88, 4): rng.choice((0, 5))})
    if rng.random() < .3: pokes[c + 0x24, 4] = f32(rng.choice((15, 35, 39, 442, 662))); pokes[c + 0x28, 4] = f32(rng.choice((0, 487, 558, 546)))
    if rng.random() < .1: pokes.update({(c + 0x58, 4): rng.choice((8, 18, 20, 24)), (c + 0x54, 4): rng.choice((0xFFFFFFFF, 0xFFFFFFFE, 0, 349, 399))})  # a prize on its way to the middle, also before its start
@hint("Coin_Initialise")
def kinds_and_ways(b, pokes, mine, give, rng, exact):
    if rng.random() < .7: give("type", rng.randrange(1, 29)); give("way", rng.randrange(7))
@hint("Board_AddCoin", "Board_ClickCoins")
def said(b, pokes, mine, give, rng, exact):
    m = b.m; g = b.places["Message*"][0]; pokes[b.desk.long, 4] = rng.randrange(2); pokes[g + 0x290, 4] = rng.choice((0xFFFFFFFF, 5)); pokes[g + 0x88, 4] = rng.choice((0, 5, 200)); pokes[g + 0x294, 4] = rng.choice((0, 50, 100))

@hint("LawnMower_Initialise")
def mowers(b, pokes, mine, give, rng, exact):
    m = b.m; data = m.u32(0x731C78)
    if rng.random() < .7: row = rng.randrange(5); give("row", row); pokes[m.board + 0x5F0 + 4 * row, 4] = 2; pokes[m.user + 0x244, 4] = 1; pokes[m.board + 0x5564, 4] = rng.choice((2, 3))
    kind = rng.choice((8, 0x58, 0x59))
    if rng.random() < .3: pokes[data + 16 * kind + 8, 4] = f32(-12)
@hint("LawnMower_Update")
def rolling(b, pokes, mine, give, rng, exact):
    m = b.m; o = of(b, "Mower*", mine); z = rng.choice(b.places["Zombie*"])
    if rng.random() < .1: pokes.update({(o + 0x2C, 4): 1, (o + 0x14, 4): 1, (m.app + 0x91C, 4): 3, (z + 0x1C, 4): 1, (z + 0x24, 4): 0, (z + 0x28, 4): 0, (z + 0x64, 4): 3}); return  # pulled under water
    if rng.random() < .2: pokes[o + 0x2C, 4] = 0; pokes[o + 0x24, 4] = rng.choice((98, 99, 100, 0xFFFFFFFF))
    elif rng.random() < .1: pokes[o + 0x2C, 4] = 3; pokes[o + 0x28, 4] = rng.choice((1, 2, 300))
    elif rng.random() < .1: pokes[m.app + 0x91C, 4] = 2; pokes[m.app + 0x918, 4] = rng.choice((0x47, 0x48)); pokes[o + 0x2C, 4] = 1; pokes[b.places['Intro*'][0] + 0x40, 1] = rng.randrange(2)
    elif rng.random() < .5: x = rng.randrange(0, 700); pokes.update({(o + 0x2C, 4): 1, (o + 0x14, 4): 1, (o + 8, 4): f32(x), (z + 0x1C, 4): 1, (z + 8, 4): x - 20 & 0xFFFFFFFF, (z + 0x2C, 4): f32(x - 20), (z + 0x24, 4): rng.choice((20, 20, 0, 16)), (z + 0x28, 4): rng.randrange(9), (z + 0x84, 4): 0, (z + 0xEC, 1): 0, (m.app + 0x91C, 4): 3})
@hint("Board_PlaceRake")
def beside_vases(b, pokes, mine, give, rng, exact):
    m = b.m
    if rng.random() < .5:
        pokes[m.app + 0x918, 4] = rng.choice((51, 52, 55, 60)); pokes[m.user + 0x1EC + 4 * 24, 4] = 3
        for g in b.places["GridItem*"]: pokes[g + 8, 4] = 7; pokes[g + 0x10, 4] = rng.randrange(9); pokes[g + 0x14, 4] = rng.randrange(5); pokes[g + 0x20, 1] = 0
@hint("SeedPacket_Set")
def survival(b, pokes, mine, give, rng, exact):
    m = b.m
    if rng.random() < .3: pokes[m.app + 0x918, 4] = rng.randrange(1, 16); pokes[b.places["Challenge*"][0] + 0x6C, 4] = rng.choice((0, 0, 1)); give("type", rng.randrange(40, 48))

@hint("Player_AddZombatar")
def faces(b, pokes, mine, give, rng, exact): pokes[b.m.user + 0x4848, 4] = rng.choice((0, 1, 98, 99, 100, 101))
def plan(b, pokes, mine, give, rng, exact):
    """The waves name kinds there are: another number would write over what the original keeps on its stack."""
    m = b.m; first = m.board + 0x6CC
    if pokes.get((m.board + 0x557C, 4), 0) > 50: pokes[m.board + 0x557C, 4] = rng.randrange(1, 11)
    few = rng.sample(range(34), rng.randrange(1, 6)) + rng.choice(([], [1, 33, 19, 13, 20], [19, 19, 13, 13]))
    if rng.random() < .7:
        waves = rng.choice((1, 2, 3)); pokes[m.board + 0x557C, 4] = waves; pokes[b.places["Intro*"][0] + 0x35, 1] = 0
        for w in range(waves):
            n = rng.choice((0, 3, 12, 50)); pokes.update({(first + 200 * w + 4 * i, 4): rng.choice(few) if i < n else 0xFFFFFFFF for i in range(50)})
    for (at, size), v in list(pokes.items()):
        if first <= at < first + 200 * 50 and size == 4 and 33 < v < 0xFFFFFFFF: pokes[at, size] = rng.randrange(34)
    if rng.random() < .3: pokes[m.app + 0x918, 4] = rng.choice((0, 0, 25, 28, 31, 35, 47)); pokes[m.user + 0x50, 4] = rng.choice((10, 20, 25, 30, 40, 50))

@hint("Intro_PlaceStreetZombies")
def last_stand(b, pokes, mine, give, rng, exact):
    plan(b, pokes, mine, give, rng, exact); m = b.m
    if rng.random() < .2: pokes[m.app + 0x918, 4] = 31; pokes.update({(m.board + 0x54EC + k, 1): 1 for k in range(33)})
@hint("Sound_Play")
def places_taken(b, pokes, mine, give, rng, exact):
    """What takes a place plays something; the first six kinds are the ones with recordings."""
    d = b.desk; kind = rng.randrange(6); rng.random() < .9 and give("kind", kind)
    for i in range(6):
        for k in range(8):
            at = d.sounds + 0xA4 * i + 0x14 * k
            if pokes.get((at + 4, 4), b.m.u32(at + 4)): pokes[at, 4] = d.playing
    if rng.random() < .5: pokes[d.answers["sound 0x24"] if "sound 0x24" in d.answers else d.answers["any"], 4] = 1; pokes[b.m.app + 0x4E4, 4] = 5000
    if rng.random() < .3: pokes[d.kinds + 0x34 * kind + 0x30, 4] = 16; pokes[d.sounds + 0xA4 * kind + 0xA0, 4] = rng.randrange(-1, 10) & 0xFFFFFFFF; pokes.update({(d.kinds + 0x34 * kind + 8 + 4 * k, 4): b.m.u32(d.kinds + 0x34 * 2 + 8) for k in range(rng.choice((2, 9, 10)))})
@hint("SeedPacket_Click")
def first_lessons(b, pokes, mine, give, rng, exact):
    """The packet of a level that goes on, clicked too early or too dear; nothing said yet or everything."""
    m = b.m; p = of(b, "Packet*", mine); pokes[b.desk.long, 4] = rng.randrange(2)
    if rng.random() < .1: return
    pokes[m.app + 0x91C, 4] = 3; pokes[p + 0x34, 4] = rng.choice((0, 1, 2, 48, *range(40, 48))); pokes[p + 0x38, 4] = rng.choice((0xFFFFFFFF, *range(40, 48))); pokes[p + 0x48, 1] = int(rng.random() < .7); pokes[m.board + 0x5578, 4] = rng.choice((0, 9990, 9990)); pokes[p + 0x49, 1] = 0
    pokes[m.app + 0x918, 4] = rng.choice((0, 0, 0, 0, 18, 20, 23, 24, 1)); pokes[m.board + 0x559C, 4] = rng.choice((0, 1, 5, 9, 28, 29)); level = rng.choice((1, 1, 9)); pokes[m.user + 0x50, 4] = pokes[m.board + 0x5568, 4] = level; pokes[m.user + 0x58, 4] = 0
    known = rng.choice((0, 1)); pokes.update({(m.board + 0x55C0 + k, 1): int(rng.random() < .2) if not known else rng.randrange(2) for k in range(1, 65)}); pokes[m.board + 0x55C0, 1] = int(rng.random() < .8)
    g = b.places["Message*"][0]; pokes[g + 0x88, 4] = rng.choice((0, 0, 60, 400)); pokes[g + 0x290, 4] = rng.choice((0xFFFFFFFF, 5)); pokes[g + 0x294, 4] = rng.choice((0, 50, 100)); pokes[m.board + 0x5604, 4] = rng.choice((0xFFFFFFFF, *range(3, 5), *range(32, 40)))
    pokes[m.u32(m.board + 0x15C) + 0x24, 4] = 6
@hint("SeedBank_Draw")
def slot_machine(b, pokes, mine, give, rng, exact):
    m = b.m; bank = b.places["Bank*"][0]
    if rng.random() < .3: pokes[m.app + 0x918, 4] = 18; pokes[bank + 0xC, 4] = rng.choice((0, -50, -78, -100, -300, -8000000)) & 0xFFFFFFFF; pokes[m.app + 0x868, 4] = m.board
@hint("Almanac_ZombieKnown")
def first_met(b, pokes, mine, give, rng, exact):
    m = b.m; kind = rng.choice((9, 13, 24, 19, 19, 5)); first = m.u32(0x723B18 + 28 * kind + 12)
    if rng.random() < .7: give("kind", kind); pokes[m.user + 0x50, 4] = first + rng.choice((0, 0, 0, 1, -1)); pokes[m.user + 0x58, 4] = rng.choice((0, 0, 1, 2)); pokes[m.app + 0x9E4, 1] = 0; pokes[m.app + 0x9E0, 4] = 0
@hint("ChallengeScreen_Update")
def heard(b, pokes, mine, give, rng, exact):
    m = b.m; g = b.desk.games
    if rng.random() < .7: pokes.update({(g + 0x1E8, 4): rng.choice((1, 1, 2)), (g + 0x1EC, 4): rng.choice((0, 1, 2)), (m.app + 0x9E5, 1): rng.randrange(2), (b.desk.kinds + 0x117C, 4): f32(rng.choice((0, 1.5)))})
@hint("SeedChooser_UpgradeWarning")
def kinds_with_names(b, pokes, mine, give, rng, exact): give("upgrade", rng.randrange(40, 48)); give("on", rng.randrange(40)); pokes[b.desk.long, 4] = rng.randrange(2)  # behind the 53 names lies something else
@hint("SeedChooser_ButtonReleased")
def full_game(b, pokes, mine, give, rng, exact): pokes[b.desk.store + 0x245, 1] = rng.randrange(2)
@hint("SeedChooser_CheckWarnings")
def second_thoughts(b, pokes, mine, give, rng, exact):
    if rng.random() < .3: b_ = b.m.board; pokes.update({(b_ + 0x6CC + 200 * w, 4): rng.choice((0, 15, 16, 2)) for w in range(20)})
    m = b.m; d = b.desk; pokes[d.answers["ask"], 4] = rng.choice((1000, 1000, 1000, 1001))
    if rng.random() < .3: pokes[m.app + 0x918, 4] = 40; pokes.update({(d.chooser + 0xBC + 60 * k + 0x24, 4): rng.choice((3, 3, 1)) for k in (0x1D, 0x25, 3)})
    if rng.random() < .3: pokes[m.app + 0x918, 4] = rng.choice((0, *[x for x in exact if 0 < x < 72]))
@hint("SeedChooser_UpdatePointer")
def not_now(b, pokes, mine, give, rng, exact):
    m = b.m; s = b.desk.chooser
    if rng.random() < .5: k = rng.choice((1, 9, 0, 8, 35, 41, 16)); pokes.update({(m.app + 0x918, 4): 31, (s + 0xD48, 4): 40 + 53 * (k % 8), (s + 0xD4C, 4): 150 + 73 * (k // 8), (s + 0x65, 1): 1, (s + 0xD50, 4): 0, (s + 0xBC + 60 * k + 0x24, 4): 3, (s + 0xBC + 60 * k + 0x38, 1): 0}); pokes[m.user + 0x50, 4] = 51; pokes[m.user + 0x58, 4] = 1
@hint("StoreScreen_MouseDown")
def on_goods(b, pokes, mine, give, rng, exact):
    m = b.m; s = b.desk.store
    if rng.random() < .1: return
    place = rng.randrange(8); give("x", 76 + 74 * place + (346 if place < 4 else 0) + rng.choice((0, 5, 30, 49, 50, -1))); give("y", (206 if place < 4 else 310) + rng.choice((0, 5, 30, 86, 87, -1)))
    pokes.update({(s + 0x1A4, 1): 0, (s + 0x180, 4): 200, (s + 0x248, 1): 0, (s + 0x1B8, 4): 0, (s + 0x1CD, 1): 0, (s + 0x1B0, 4): rng.randrange(4)}); pokes[b.desk.answers["ask"], 4] = rng.choice((1000, 1001))
    pokes[m.user + 0x50, 4] = rng.choice((25, 35, 50)); pokes[m.user + 0x58, 4] = rng.choice((0, 1, 1, 2)); pokes[m.app + 0x9E4, 1] = rng.choice((0, 0, 1)); pokes.update({(m.user + 0x1EC + 4 * i, 4): rng.choice((0, 0, 0, 1)) for i in range(30)})
@hint("AwardScreen_Leave")
def after_credits(b, pokes, mine, give, rng, exact):
    m = b.m; pokes[m.app + 0x9E4, 1] = rng.choice((0, 0, 1)); pokes[m.app + 0x9E0, 4] = rng.randrange(2); pokes[m.app + 0x998, 4] = 0; pokes[m.user + 0x374, 4] = rng.randrange(2)
    if rng.random() < .5: pokes[b.desk.award + 0xB8, 4] = rng.randrange(5); pokes[m.app + 0x918, 4] = 0; pokes[m.user + 0x50, 4] = rng.choice((1, 1, 51, 50)); pokes[m.user + 0x58, 4] = rng.choice((1, 1, 0, 2))
@hint("LawnMower_Remove")
def without_animation(b, pokes, mine, give, rng, exact):
    if rng.random() < .3: pokes[of(b, "Mower*", mine) + 0x1C, 4] = 0
@hint("SeedPacket_DrawInBank")
def turning(b, pokes, mine, give, rng, exact):
    if rng.random() < .3: p = of(b, "Packet*", mine); pokes[p + 0x3C, 4] = 5; pokes[p + 0x44, 4] = f32(rng.choice((-.5, .3)))
@hint("App_SelectUser")
def somebody(b, pokes, mine, give, rng, exact):
    m = b.m; d = b.desk; pokes[d.answers["player by name"], 4] = rng.choice((0, m.user, m.user)); pokes[d.answers["app dialog?"], 4] = rng.choice((0, d.dialog, d.dialog, d.dialog))
    if rng.random() < .3: pokes[m.app + 0x870, 4] = 0

@hint("Attachment_EndParticlesOfKind")
def of_this_kind(b, pokes, mine, give, rng, exact):
    kind = rng.randrange(8); give("kind", kind); [pokes.__setitem__((p + 4, 4), b.m.u32(0x731C9C) + 8 * rng.choice((kind, kind, 3))) for p in b.places["Particles*"]]

@hint("ZenGarden_PlacePottedPlant")
def from_the_barrow(b, pokes, mine, give, rng, exact):
    m = b.m; pots = [m.user + 0x388 + 0x58 * i for i in range(4)]
    if rng.random() < .3: pokes[m.user + 0x37C, 4] = len(pots); [pokes.__setitem__((p + 4, 4), 0) for p in pots]; pokes[rng.choice(pots) + 4, 4] = 2; [pokes.__setitem__((p, 4), rng.choice((0x10, 0x13, 0x18, 0x2B, 1))) for p in pots]; pokes[m.u32(m.app + 0x93C) + 8, 4] = 3  # a water plant, in the water garden
@hint("ZenGarden_MovePlant")
def effect_that_was_never(b, pokes, mine, give, rng, exact):
    p = of(b, "Plant*", mine)
    if p and rng.random() < .1: pokes[p + 0x8C, 4] = 0x1FFF0 | rng.randrange(8)  # its number lies behind the last effect there is
@hint("SeedBank_Construct", "SeedBank_Refresh")
def bank_picture(b, pokes, mine, give, rng, exact):
    """The bank measures its picture, which the emulator does not load."""
    pokes[0x72F618, 4] = b.scratch + 0x40; pokes[b.scratch + 0x64, 4] = rng.choice((446, 600)); pokes[b.scratch + 0x68, 4] = 87
@hint("PlantImage_Draw")
def much_larger(b, pokes, mine, give, rng, exact):
    """The mode with large plants makes only three kinds larger."""
    if rng.random() < .1: pokes[b.m.app + 0x918, 4] = 0x27; give("type", rng.choice((1, 3, 0x26, 0))); give("copied", 0xFFFFFFFF)
@hint("Zombie_Initialise")
def throws_of_the_dice(b, pokes, mine, give, rng, exact):
    """On the lawn a jack goes off early once in twenty times, a giant carries one of three things, and a sled's team may have any number already."""
    if rng.random() > .35: return
    m = b.m
    if rng.random() < .3:
        leader, *team = b.places["Zombie*"][:4]; give("type", 13); give("parent", leader); pokes.update({(leader + 0xF4 + 4 * i, 4): m.u32(z + 0x164) for i, z in enumerate(team[:rng.randrange(4)])}); return
    if rng.random() < .4: give("type", rng.randrange(33)); give("wave", rng.choice((0xFFFFFFFE, 0xFFFFFFFD))); return  # one that only stands there to be seen
    at = 0x7E2E00 + 0x9C0; i = pokes.get((at, 4), m.u32(at)); give("type", rng.choice((15, 15, 23, 32))); give("wave", 0); give("parent", 0); pokes[m.app + 0x918, 4] = 0; pokes[m.board + 0x5568, 4] = 5
    pokes.update({(0x7E2E00 + 4 * n, 4): rng.getrandbits(32) for n in range(i, min(i + 12, 624))})
